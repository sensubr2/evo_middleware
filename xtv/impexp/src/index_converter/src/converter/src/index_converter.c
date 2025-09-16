/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
 =================================================================================
  \Purpose: 

 =================================================================================
  VSS file:         $Workfile: impexp_verifier.h $  $Revision: $
  VSS last change:    $Author: dmalki $              $Date: 27/05/07 16:00 $    $Modtime:  $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#include "xdebug_ng.h"

/* project include files */
#include "index_converter_common.h"
#include "index_converter.h"
#include "index_parser.h"
#include "mdi_logic.h"
#include "meta_pdi.h"    
#include "meta_pdl_prj.h"
#include "meta_srv.h"
#include "impexp_verifier.h"
#include "xtvfsapi.h"
#include "xporting.h"
#include <string.h> /* for memcpy */

#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif /*XTVSER_FEATURE_PMON_ON*/

#ifdef SAM_API_SUPPORT
#include "sam.h"
#endif

#ifndef XTVSER_FEATURE_PDL	/*For BDL=on PDL=off China DTH project*/
XDEBUG_DEFINE_VAR(IMPEXP)
#endif
XDEBUG_DEFINE_FILE(__FILE__, IMPEXP)

typedef enum _INDEX_CONVERTER_STATE {
	E_INDEX_CONVERTER_STATE_UNDEFINED = 0,
	E_INDEX_CONVERTER_STATE_START = 1,
	E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE,
	E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE,
	E_INDEX_CONVERTER_STATE_INDEX_LOOP_START,
	E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE,
	E_INDEX_CONVERTER_STATE_RECM2PECM_DONE,
	E_INDEX_CONVERTER_STATE_INDEX_LOOP_END,
	E_INDEX_CONVERTER_STATE_END,
	E_INDEX_CONVERTER_STATE_ENDED,
	E_INDEX_CONVERTER_STATE_ABORTING,

	E_INDEX_CONVERTER_STATE_LAST
} INDEX_CONVERTER_STATE;

#define INDEX_CONVERTER_IS_WAIT_STATE(state) (( \
	(state)==E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE) || \
	((state)==E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE))

#ifdef SAM_API_SUPPORT
#define IMPEXP_SAM_CLIENT_ID (1)
#endif
#define INDEX_CONVERTER_BUFFER_SIZE (64*1024)
#define INDEX_CONVERTER_MAX_ECMS (10)
#define INDEX_CONVERTER_MAX_ES_PIDS (12)

#define INDEX_CONVERTER_FIXED_DATA_MAX_LENGTH (1024)



#define INDEX_CONVERTER_HANDLE_ILLEGAL (0xFFFFFFFF)

/* bit manipulation macros */
#define IC_BIT_IS_SET(mask,n) (((mask)>>(n)) & 1U)
#define IC_BIT_SET(mask,n) ((mask) |= (1U<<(n)))
#define IC_BIT_CLEAR(mask,n) ((mask) &= (~(1U<<(n))))
#define IC_BIT_CLEAR_ALL(mask) ((mask) ^= (mask))

/* tasks defines */
#define IC_TASK_PRIORITY			X_NDS_OS_PRIORITY_101 /*task priority changed from 81 to 101 (MSCQ1128495)*/
#define IC_TASK_STACK_SIZE			(28 * 1024)
#define IC_TASK_QUEUE_LENGTH		150     /*CQ 1942194 Index Converter Task hang issue doesn't 
                                            appear when queue length is 120. Increasing from 100 to 150.*/
#define IC_X_NDS_OS_INVALID_TASK_HANDLE (0) /* this should be in the os glue */

#define INDEX_CONVERTER_ILLEGAL_PID (0xFFFF)


typedef struct _INDEX_CONVERTER_ES_PIDS {
	XUSHORT esPid;
	XUSHORT ecmPid;
} INDEX_CONVERTER_ES_PIDS;

typedef struct _INDEX_CONVERTER_PIDS {
	XUSHORT uniqueEcmPids[INDEX_CONVERTER_MAX_ECMS];
	int uniqueEcmPidsLength;
    INDEX_CONVERTER_ES_PIDS esPids[INDEX_CONVERTER_MAX_ES_PIDS];
	int esPidsLength;
} INDEX_CONVERTER_PIDS;

typedef enum _IC_INIT_BIT {
	IC_INIT_BIT_FS,
	IC_INIT_BIT_MDI,
	IC_INIT_BIT_MDI_LOGIC,
	IC_INIT_BIT_VERIFIER,
    IC_INIT_BIT_MDI_PECM,
	IC_INIT_BIT_MDI_PREPARE,


	IC_INIT_BIT_LAST
} IC_INIT_BIT;



typedef struct _INDEX_CONVERTER_SESSION {
	INDEX_CONVERTER_FS_INFO fsInfo;
	INDEX_CONVERTER_VERIFIER_INFO verifierInfo;
	INDEX_CONVERTER_MD_INFO mdInfo;
	INDEX_CONVERTER_CALLBACK callback;
	void* tag;
	INDEX_CONVERTER_STATE state;
	XULONG numIndices;
	XULONG endTime;
	XUSHORT packetSize;
	XULONG currentIndex;
	INDEX_PARSER_INDEX oneIndex;
	XUCHAR lastPmt[INDEX_PARSER_PMT_MAX_LENGTH];
	XUSHORT lastPmtLength;
	char sessionActive; /* CQ 1303188 -Added to handle the case where ABORT is called for a session already ended due to session STOP */
	char reserved; /* RajavelS - CQ480001 - Added to make vpmtBuff address word alighned in Foxtel PDL. 
					 	* otherwise it is results in crash in OTV PMT2VPMT conversion API */
	XUCHAR vpmtBuff[INDEX_PARSER_VPMT_MAX_LENGTH];
	XUSHORT vpmtLength;
	XUCHAR wrapRecmBuff[INDEX_PARSER_XECM_MAX_LENGTH];
	XUSHORT wrapRecmLength;
	META_PDL_PECM_DATA pecmData;
	xtvfsFile fileHandle;
	INDEX_PARSER_CONTEXT parserContext;
	char buff[INDEX_CONVERTER_BUFFER_SIZE];
	MDI_LOGIC_CONTEXT mdiLogicContext;
	META_CONTEXT mdiContext;
	META_SESSION mdiSession;
	XBOOL indexTypesIsFirst[META_PDL_EVENT_TYPE_LAST];
	IMPEXP_VER_SESSION_ID impexpVerSession;
	XULONG initBits;
	INDEX_CONVERTER_PIDS pids;
	XBOOL hasEndOfMedia;
	INDEX_CONVERTER_SESSION_HANDLE IC_SessionHandle;
} INDEX_CONVERTER_SESSION;

INDEX_CONVERTER_SESSION theSession[INDEX_CONVERTER_MAX_SESSIONS];

int xtvfsContext;
static XBOOL IndexConverterIsInitialized = XFALSE;
static unsigned long IndexConverterTask = IC_X_NDS_OS_INVALID_TASK_HANDLE;
static void *IndexConverterSemaphore = XNULL;// initialised

PRVFUNC XSTATUS IndexConverterControl(XUSHORT sessionIndex);
PRVFUNC void IndexConverterDebug();
PRVFUNC XSTATUS IndexConverterInitFile(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterInitParserContext(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterCloseFile(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterResetFile(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterReadOneBuffer(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterParseHeader(INDEX_PARSER_HEADER *header,XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterParseIndex(INDEX_PARSER_INDEX *parser_index,XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterInitMdiLogic(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterCloseMdiLogic(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterCheckMdiLogic(META_PDL_EVENT *metaEvent,XUSHORT sessionIndex);
PRVFUNC void IndexConverterConvertIndexPayload(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *parser_index,XUSHORT sessionIndex);
PRVFUNC void IndexConverterConvertIndex(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *parser_index,XUSHORT sessionIndex);
PRVFUNC META_PDL_EVENT_TYPE IndexConverterConvertIndexType(INDEX_PARSER_IE_TYPE parserType,XUSHORT sessionIndex);
PRVFUNC void IndexConverterInitMetaEvent(META_PDL_EVENT *metaEvent);
PRVFUNC XSTATUS IndexConverterHandleHeader(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterGetPids(META_PDL_PREPARE_INFO *pPrepareInfo,XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterHandleFirstPmt(XUSHORT sessionIndex);
PRVFUNC void IndexConverterInitSession(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterInitMdi(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterInitMdiPecm(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterPushToMdi(META_PDL_EVENT *metaEvent,XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterCloseMdi(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterWrapUpMdi(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterCloseMdiPecm(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterInitVerifier(XUSHORT sessionIndex);
PRVFUNC void IndexConverterMdiPecmCb(
							META_SESSION			sessionHandle,
							META_STATUS				status,
							META_USER_COOKIE	    cookie,
							META_REQUEST_TYPE		requestType,
							XULONG					requestParamsLen,
							void				   *pRequestParams,
							XULONG					additionalDescriptorsLen,
							XUCHAR				   *pAdditionalDescriptors);
PRVFUNC XSTATUS IndexConverterCloseVerifier(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterHandleFixedData(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterHandleXecm(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterPmt2Vpmt(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterInitOsResources(void);
PRVFUNC XSTATUS IndexConverterLogicStatusToXstatus(MDI_LOGIC_STATUS mdiLogicStat);
PRVFUNC XSTATUS IndexConverterMdiStatusToXstatus(META_STATUS mdiStat);
PRVFUNC XSTATUS IndexConverterXtvfsStatusToXstatus(XTVFSSTATUS xtvfsStat);
PRVFUNC XSTATUS IndexConverterOsStatusToXstatus(int osStat);
PRVFUNC void IndexConverterInformAndClose(INDEX_CONVERTER_CALLBACK_EVENT event, XSTATUS eventStat,
													XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterLock(void);
PRVFUNC XSTATUS IndexConverterUnLock(void);
PRVFUNC XBOOL IndexConverterIsClearContent(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterHandleAddCaComponents(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterCloseExternalSessions(XUSHORT sessionIndex);
PRVFUNC void IndexConverterCloseExternalSessionsForced(XUSHORT sessionIndex);
PRVFUNC XSTATUS IndexConverterHandleLastTimePacket(XUSHORT sessionIndex);
PRVFUNC void IndexConverterWrapRecm(XUSHORT sessionIndex);
PRVFUNC void IndexConverterHandleError(XSTATUS errorStat,XUSHORT sessionIndex);
#ifdef DEBUG
PRVFUNC void MEM2STR_Convert(XUCHAR* inBuff, int inBuffSize, XUCHAR* outBuff, int* outBuffSize, char delimiter);
#endif
PKGFUNC char* ICType2strState(INDEX_CONVERTER_STATE state);
PRVFUNC  XULONG     IndexConverterMakeHash(XUCHAR *data, int length);
PRVFUNC void IndexConverterInitInternal(XUSHORT sessionIndex);

PRVFUNC XUSHORT ICSearchForHandle(INDEX_CONVERTER_SESSION_HANDLE handle);
PRVFUNC XUSHORT ICAllocateSession(void);

/*===========================================================================*/
PUBFUNC XSTATUS INDEX_CONVERTER_Abort(XULONG icHandle) {

	XDEBUG_DEFINE_FUNC(INDEX_CONVERTER_Abort)
	XSTATUS stat = X_OK;
	INDEX_CONVERTER_MESSAGE msg;

	XDEBUG_APIENTER_0(0u, "(void)");
	XDEBUG_HIGH_REPORT_1(0u, "icHandle = %lu", icHandle);
	msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT;
	msg.payload1 = icHandle;
	stat = IndexConverterSendMessage(&msg);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS INDEX_CONVERTER_Convert(INDEX_CONVERTER_FS_INFO fsInfo,
										INDEX_CONVERTER_VERIFIER_INFO verifierInfo,
										INDEX_CONVERTER_MD_INFO mdInfo,
										INDEX_CONVERTER_CALLBACK callback,
										void* tag,
										XULONG* icHandle)
{

	XDEBUG_DEFINE_FUNC(INDEX_CONVERTER_Convert)
	INDEX_CONVERTER_MESSAGE msg;
	XSTATUS	stat = X_OK;
	XSTATUS	lockStat = X_ERROR;


	XUSHORT sessionIndex;
	XDEBUG_APIENTER_1(0u, "(INDEX_CONVERTER_FS_INFO:[indexFilePath:%s], INDEX_CONVERTER_VERIFIER_INFO:[-], INDEX_CONVERTER_MD_INFO:[-], INDEX_CONVERTER_CALLBACK:-, void*:-)", fsInfo.indexFilePath);
	if (IndexConverterIsInitialized == XFALSE) {
		stat = E_INDEX_CONVERTER_ERROR_MODULE_UNINIT;
		XERR_OK_AB(stat);
	}

	stat = lockStat = IndexConverterLock();
	XERR_OK_AB(lockStat);

	sessionIndex=ICAllocateSession();
	XERR_AB(sessionIndex!= INDEX_CONVERTER_MAX_SESSIONS);
	

	theSession[sessionIndex].fsInfo = fsInfo;
	theSession[sessionIndex].mdInfo = mdInfo;
	theSession[sessionIndex].callback = callback;
	if (callback == XNULL) {
		XDEBUG_WARNING_0(0u, "No callback was defined");
	}
	theSession[sessionIndex].tag = tag;
	theSession[sessionIndex].verifierInfo = verifierInfo;

	
	msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_START;
	msg.payload1 =(XULONG) theSession[sessionIndex].IC_SessionHandle;
	*icHandle = msg.payload1;
	stat = IndexConverterSendMessage(&msg);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = IndexConverterUnLock();
		if (stat == X_OK) {
			stat = lockStat;
		}
	}

	if (stat != X_OK) {
		XDEBUG_ERROR_1(0u, "Failed. stat:0x%x",stat);
	}
	
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PRVFUNC void IndexConverterInitSession(XUSHORT sessionIndex) 
{
	XDEBUG_DEFINE_FUNC(IndexConverterInitSession)
	int i = 0;


	IC_BIT_CLEAR_ALL(theSession[sessionIndex].initBits);
	theSession[sessionIndex].currentIndex = 0;
	theSession[sessionIndex].numIndices = 0;
	theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_START;

	for (i=0; i<META_PDL_EVENT_TYPE_LAST; i++) {
		theSession[sessionIndex].indexTypesIsFirst[i] = XTRUE;
	}
}


PRVFUNC void IndexConverterDebug() {

	XDEBUG_DEFINE_FUNC(IndexConverterDebug)
	XUSHORT sessionIndex=0;
	for(sessionIndex=0;sessionIndex<INDEX_CONVERTER_MAX_SESSIONS;sessionIndex++)
	{
	XDEBUG_LOW_REPORT_6(0u, "session index %d,state:%s, initBits:0x%x, initialized:%d, curr. idx:%u, tot. idx:%u",
		sessionIndex,ICType2strState(theSession[sessionIndex].state), theSession[sessionIndex].initBits, IndexConverterIsInitialized,
		theSession[sessionIndex].currentIndex, theSession[sessionIndex].numIndices);
	}
}

PRVFUNC XSTATUS IndexConverterControl(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterControl)

	XSTATUS stat = X_OK;
	META_PDL_EVENT metaEvent;
	int isP=XFALSE;
	int isB=XFALSE;
	int isVideo=XFALSE;
	int isPcr=XFALSE;

#ifdef XTVSER_FEATURE_PMON_ON
	/*PMON*/
       /* These variables are unused presently hence commented them
	int countFrame = 0;
	int countPcr = 0;
	int countXecm = 0;
	int countSp = 0;*/
	XI64 indexFileSize;
	XULONG indexFileSizeKb = 0;
	XLONG high = 0;	
#endif

	XERR_AB(sessionIndex!= INDEX_CONVERTER_MAX_SESSIONS);
	
	while ((theSession[sessionIndex].state != E_INDEX_CONVERTER_STATE_UNDEFINED) &&
		(!(INDEX_CONVERTER_IS_WAIT_STATE(theSession[sessionIndex].state)) ) )
	{

		switch (theSession[sessionIndex].state) {

            case E_INDEX_CONVERTER_STATE_START:

#ifdef XTVSER_FEATURE_PMON_ON
				PMON_PERF_IMPORT_PARSE_START(9999);
#endif
				IndexConverterInitInternal(sessionIndex);

				stat = IndexConverterInitFile(sessionIndex);
				XERR_OK_GO(stat);

				stat = IndexConverterInitParserContext(sessionIndex);
				XERR_OK_GO(stat);

				stat = IndexConverterInitMdi(sessionIndex);
				XERR_OK_GO(stat);

				stat = IndexConverterInitMdiPecm(sessionIndex);
				XERR_OK_GO(stat);

				stat = IndexConverterInitMdiLogic(sessionIndex);
				XERR_OK_GO(stat);
#ifdef XTVSER_FEATURE_PMON_ON
				PMON_PERF_DWNLD_ECM_START(9999);
#endif
				stat = IndexConverterInitVerifier(sessionIndex);
                XERR_OK_GO(stat);
				theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE;

                break;

			case E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE:

				/* first parse PMT in order to send the MDI the CA components */
				stat = IndexConverterHandleFirstPmt(sessionIndex);
				XERR_OK_GO(stat);

				/* Reset file and parser because Pmt search might have move along the file */
				stat = IndexConverterResetFile(sessionIndex);
				XERR_OK_GO(stat);

				stat = IndexConverterInitParserContext(sessionIndex);
				XERR_OK_GO(stat);

				stat = IndexConverterHandleFixedData(sessionIndex);
				XERR_OK_GO(stat);

				stat = IndexConverterHandleHeader(sessionIndex);
				XERR_OK_GO(stat);

				theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_INDEX_LOOP_START;
                break;

            case E_INDEX_CONVERTER_STATE_INDEX_LOOP_START:

				stat = IndexConverterParseIndex(&(theSession[sessionIndex].oneIndex),sessionIndex);
				XERR_OK_GO(stat);

				if (theSession[sessionIndex].oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_PMT) {
                    stat = IndexConverterPmt2Vpmt(sessionIndex);
					XERR_OK_GO(stat);
				}

				if (theSession[sessionIndex].oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_XECM) {
					// PLOG 
#ifdef XTVSER_FEATURE_PMON_ON
					PMON_PERF_IMPORT_PARSE_ECM(0);
#endif	
					stat = IndexConverterHandleXecm(sessionIndex);
					XERR_OK_GO(stat);
					theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE;
				} else {
					theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_RECM2PECM_DONE;
				}
				break;

			case E_INDEX_CONVERTER_STATE_RECM2PECM_DONE:

                isPcr = (theSession[sessionIndex].oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_PCR);
				isVideo = (theSession[sessionIndex].oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_VIDEO);
				if (isVideo) {
					isP = (theSession[sessionIndex].oneIndex.iePayload.video.type) & (0x20);
					isB = (theSession[sessionIndex].oneIndex.iePayload.video.type) & (0x10);
				}

				if ((isPcr) || (((isVideo && (isP || isB)))))
				{
					;
				}
				else
				{
					/* send to MDI only supported types */
					if (INDEX_CONVERTER_IS_TYPE_SUPPORTED(theSession[sessionIndex].oneIndex.ieType)) {
				    IndexConverterConvertIndex(&metaEvent, &(theSession[sessionIndex].oneIndex),sessionIndex);

                    stat = IndexConverterCheckMdiLogic(&metaEvent,sessionIndex);
				    XERR_OK_GO(stat); /* if check failed, goto error */

					stat = IndexConverterPushToMdi(&metaEvent,sessionIndex);
					XERR_OK_GO(stat);
                }
				}
				theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_INDEX_LOOP_END;
				break;

			case E_INDEX_CONVERTER_STATE_INDEX_LOOP_END:

				(theSession[sessionIndex].currentIndex)++;

				if (theSession[sessionIndex].currentIndex < theSession[sessionIndex].numIndices) {
					theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_INDEX_LOOP_START;
				} else {
					theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_END;
				}
				break;

			case E_INDEX_CONVERTER_STATE_END:

				stat = IndexConverterHandleLastTimePacket(sessionIndex);
				XERR_OK_GO(stat);
#ifdef XTVSER_FEATURE_PMON_ON
				/* PMON: before closing the file*/
#ifdef SAM_API_SUPPORT
                                SAM_GetSize(IMPEXP_SAM_CLIENT_ID,theSession[sessionIndex].fileHandle, &indexFileSize);
#else
				XTVFS_GetSize(theSession[sessionIndex].fileHandle, &indexFileSize);
#endif
				XI64ShiftR(&indexFileSize, &indexFileSize, 10);
				XI64GetLong(&indexFileSize, &high, &indexFileSizeKb);
                                                     PMON_PERF_REPORT_POST_INFO1(9999, indexFileSizeKb, theSession[sessionIndex].numIndices)
#endif
#ifdef XTVSER_PDL_VGV_SUPPORT
                if((theSession[sessionIndex].reserved) != XTRUE){
#endif
				    stat = IndexConverterCloseExternalSessions(sessionIndex);
				    XERR_OK_GO(stat);
#ifdef XTVSER_FEATURE_PMON_ON				
				    /* PMON	*/
				    /* These variables are not being assigned value hence commented presently*/
				    /*PMON_PERF_REPORT_POST_INFO3(9999, countPcr, countXecm, countSp, countFrame)*/
				    PMON_PERF_IMPORT_PARSE_END(9999)		
#endif
				    IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_DONE, X_OK,sessionIndex);
#ifdef XTVSER_PDL_VGV_SUPPORT
                }
#endif
				break;

			default:
				XDEBUG_ASSERT_ZERO("Index Converter state undefined");
				stat = X_ERROR;
				XERR_OK_AB(stat);
				break;
		}
	}

	XDEBUG_EXIT_POINT;

	/* handle case of an error */
	if (stat != X_OK) {
        IndexConverterHandleError(stat,sessionIndex);
	}

	return stat;
}

/* disregard errors during the stop operation */
PRVFUNC void IndexConverterHandleError(XSTATUS errorStat,XUSHORT sessionIndex) {

	XSTATUS stat = X_OK;

	IndexConverterCloseExternalSessionsForced(sessionIndex);
	stat = IndexConverterDeleteMDFiles(theSession[sessionIndex].mdInfo.mdFileDirectory);
	IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR, errorStat,sessionIndex);
}

PRVFUNC void IndexConverterCloseExternalSessionsForced(XUSHORT sessionIndex) {

 	XDEBUG_DEFINE_FUNC(IndexConverterCloseExternalSessionsForced)

 	XSTATUS stat = X_OK;

	/* close all session and don't check for error statuses */
    if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_VERIFIER)) {
		stat = IndexConverterCloseVerifier(sessionIndex);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_VERIFIER);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_LOGIC)) {
		stat = IndexConverterCloseMdiLogic(sessionIndex);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_LOGIC);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PECM)) {
		stat = IndexConverterCloseMdiPecm(sessionIndex);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PECM);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PREPARE)) {
		stat = IndexConverterWrapUpMdi(sessionIndex);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PREPARE);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI)) {
		stat = IndexConverterCloseMdi(sessionIndex);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_FS)) {
		stat = IndexConverterCloseFile(sessionIndex);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_FS);
	}
}

PRVFUNC XSTATUS IndexConverterHandleLastTimePacket(XUSHORT sessionIndex) {

    XDEBUG_DEFINE_FUNC(IndexConverterHandleLastTimePacket)

	XSTATUS stat = X_OK;
	META_PDL_EVENT metaEvent;
	XI64 packetSize64;
	XI64 one64;

	/* if ENDOFMEDIA event found no need for this patch */
	if (theSession[sessionIndex].hasEndOfMedia == XFALSE)
	{
	IndexConverterInitMetaEvent(&metaEvent);

	metaEvent.type = META_PDL_EVENT_TYPE_TIME_BASED;
	XI64SetLong(&(metaEvent.timeOffset), 0, theSession[sessionIndex].endTime);

	XI64SetLong(&packetSize64, 0, (XULONG)theSession[sessionIndex].packetSize);
	XI64Div(&(metaEvent.packet), &(theSession[sessionIndex].mdInfo.streamFileSize), &packetSize64);
	XI64SetLong(&one64, 0, 1);
	XI64Sub(&(metaEvent.packet), &(metaEvent.packet), &one64);

	XDEBUG_LOW_REPORT_1(0u, "Last time based packet:%s", XI64ToChar(&(metaEvent.packet)));
	XDEBUG_LOW_REPORT_1(0u, "Last time based time:%s", XI64ToChar(&(metaEvent.timeOffset)));

	stat = IndexConverterCheckMdiLogic(&metaEvent,sessionIndex);
	XERR_OK_GO(stat);

	stat = IndexConverterPushToMdi(&metaEvent,sessionIndex);
	XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterCloseExternalSessions(XUSHORT sessionIndex) {

 	XDEBUG_DEFINE_FUNC(IndexConverterCloseExternalSessions)

 	XSTATUS stat = X_OK;

    if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_VERIFIER)) {
	stat = IndexConverterCloseVerifier(sessionIndex);
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_VERIFIER);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_LOGIC)) {
	stat = IndexConverterCloseMdiLogic(sessionIndex);
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_LOGIC);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PECM)) {
		stat = IndexConverterCloseMdiPecm(sessionIndex);
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PECM);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PREPARE)) {
		stat = IndexConverterWrapUpMdi(sessionIndex);
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PREPARE);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI)) {
	stat = IndexConverterCloseMdi(sessionIndex);
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI);
	}

	if (IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_FS)) {
		stat = IndexConverterCloseFile(sessionIndex);
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession[sessionIndex].initBits, IC_INIT_BIT_FS);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterPmt2Vpmt(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterPmt2Vpmt)

	XSTATUS stat = X_OK;

	XCDATA pmt;
	XDATA vpmt;

	pmt.data = theSession[sessionIndex].oneIndex.iePayload.pmt.pmtDataByte;
	pmt.length = theSession[sessionIndex].oneIndex.ieLength;

	vpmt.data = theSession[sessionIndex].vpmtBuff;
	vpmt.length = INDEX_PARSER_VPMT_MAX_LENGTH;

	stat = XMW_CreateVirtualPMT (&pmt, &vpmt);
	XERR_OK_GO(stat);

	theSession[sessionIndex].vpmtLength = vpmt.length;

	XDEBUG_LOW_REPORT_0(0u, "PMT");
	MEM2STR_PrintBuffer((XUCHAR*)pmt.data, pmt.length);

	XDEBUG_LOW_REPORT_0(0u, "VPMT");
	MEM2STR_PrintBuffer(vpmt.data, vpmt.length);

	XDEBUG_EXIT_POINT;
	return stat;
}

/* this functions takes the Recm from the NFF, truncates the header, and adds a header
needed by the verifier */
PRVFUNC void IndexConverterWrapRecm(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterWrapRecm)

	XUCHAR* origRecm;
	XUCHAR* destRecm;
	XBOOL isExtraZero = XTRUE;

	origRecm = theSession[sessionIndex].oneIndex.iePayload.xecm.xecmDataByte;
	destRecm = theSession[sessionIndex].wrapRecmBuff;

	/* this part is the header that the verfier requests: (quote from Mikael Grumbach)
	Here is the format of the RECM header that the verifier expect:
	01             version format (should be 01 at the moment)
	00 10        length of the packet
	00 00        packet header bytes (usually zero)
	08            packet opcode (should be 08 for RECM)
	0C            RECM length
	+
	12 bytes of the RECM itself */
	destRecm[0] = 0x01;
	destRecm[1] = 0x00;
	destRecm[2] = 0x10;
	destRecm[3] = 0x00;
	destRecm[4] = 0x00;
	destRecm[5] = 0x08;
	destRecm[6] = 0x0c;

	/* according to the Synamedia format (quoted by Gareth Bowen) the recm look like this:
	 It is described in most detail in the Synamedia Stream Format document.
	 The MPEG TS packet header is 4 bytes long. Then there is a one byte pointer field
	 (I don't need to go into too much detail here suffice to say that it will be set to zero).
	 The RECM section starts after the pointer field beginning 80 70 1x or 81 70 1x and then
	 followed by (00) 00 08 0C (the extra "00" depends on XTVe configuration ... if there is
	 an extra 00, x = 1 otherwise x = 0). The actual RECM value is then the 12 bytes following
	 0C. So, depending on your config, there will be either 11 or 12 bytes before the actual
	 RECM value itself (the default should be 4 + 1 + 3 + 4 = 12). */
	/* Originally, Yonatan insisted that we provide all of these bytes ahead of the RECM
	value but I believe that the GD-T138 spec has been changed recently so that only the
	section itself is specified (i.e. starting at 80 70 or 81 70). The latest version of XTVe
	should start at the beginning of the section. */

	 isExtraZero = ((origRecm[2] & 0x0F) == 0x01) ? XTRUE : XFALSE;
	 if (isExtraZero == XTRUE) {
		 memcpy((void*)(&destRecm[7]), (void*)(&origRecm[7]), 12);

	 } else {
		 memcpy((void*)(&destRecm[7]), (void*)(&origRecm[6]), 12);
	 }
	 theSession[sessionIndex].wrapRecmLength = 19;


	XDEBUG_LOW_REPORT_0(0u, "RECM");
	MEM2STR_PrintBuffer(origRecm, theSession[sessionIndex].oneIndex.iePayload.xecm.xecmDataLength);

	XDEBUG_LOW_REPORT_0(0u, "Wrapped RECM");
	MEM2STR_PrintBuffer(destRecm, theSession[sessionIndex].wrapRecmLength);
}

PRVFUNC XULONG IndexConverterMakeHash(XUCHAR *data, int length)
{
	int i;
	XULONG hash_res;
	XUSHORT part1, part2;

	hash_res = 0;
	for(i = 0; i < length; i++)
	{
		part1 = data[i];
		part1 = part1 * part1 * part1 * (i+1);
		part2 = data[i];
		part2 = part2 * part2 * (256-i);
		hash_res += (((XULONG)part1) << 16) | (XULONG)part2;
	}
	return hash_res;
}

PRVFUNC XSTATUS IndexConverterHandleXecm(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterHandleXecm)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;
	META_XECM_DATA recmData;
	META_PDL_POL_VAL polarity;
	XUCHAR sessionIdDesc[SESSION_ID_DESCRIPTOR_SIZE];
	unsigned int sessionIdDescLength = 0;
    XULONG indexInfo;

	memset(&recmData, 0, sizeof(recmData));

	recmData.requestId = theSession[sessionIndex].currentIndex;
	recmData.ecmPid = theSession[sessionIndex].oneIndex.iePid;

	IndexConverterWrapRecm(sessionIndex);

	recmData.controlPacketLength = (int)theSession[sessionIndex].wrapRecmLength;
	recmData.pControlPacket = (char*)theSession[sessionIndex].wrapRecmBuff;

	polarity = (META_PDL_POL_VAL)theSession[sessionIndex].oneIndex.iePayload.xecm.xecmPolarity;
	switch (polarity) {
		case META_PDL_POL_VAL_ODD:
			recmData.ecmPolarity = META_SRV_POL_ODD;
			break;
		case META_PDL_POL_VAL_EVEN:
			recmData.ecmPolarity = META_SRV_POL_EVEN;
			break;
		default:
			/* might happend in case of META_PDL_POL_VAL_CLEAR which means that we have clear with ecms */
			XDEBUG_ASSERT_ZERO("Polarity value not supported");
			stat = X_ERROR;
			XERR_OK_AB(stat);
			break;
	}

	recmData.tagLength = sizeof(theSession[sessionIndex].oneIndex.ieTransportRef);
	ConvertNumToMsbString(&(theSession[sessionIndex].oneIndex.ieTransportRef), (XUCHAR*)recmData.tag, recmData.tagLength);

	/* need uneeque index info per Recm. use A. Roz. code */
	indexInfo = IndexConverterMakeHash((XUCHAR*)recmData.pControlPacket, recmData.controlPacketLength);
 	recmData.indexInfoLength = sizeof(indexInfo);
	ConvertNumToMsbString(&indexInfo, (XUCHAR*)recmData.indexInfo, recmData.indexInfoLength);

	memset(sessionIdDesc, 0, SESSION_ID_DESCRIPTOR_SIZE);
    stat = BuildSessionIdDescriptor(sessionIdDesc, theSession[sessionIndex].impexpVerSession, &sessionIdDescLength);
	XERR_OK_GO(stat);

	metaStat = MetaSrvControlFunction (theSession[sessionIndex].mdiSession,
									   META_REQ_CONVERT_CP,
									   sizeof(recmData),
									   (void*)(&recmData),
									   (XULONG)sessionIdDescLength,
									   sessionIdDesc);

	XDEBUG_LOW_REPORT_5(0u, "MetaSrvControlFunction called. stat:%d, mdi Session:%d, request id:%u, ecm pid:0x%x, control packet len:%d, control packet->",
					metaStat, theSession[sessionIndex].mdiSession, recmData.requestId, recmData.ecmPid, recmData.controlPacketLength);
	MEM2STR_PrintBuffer((XUCHAR*)recmData.pControlPacket, recmData.controlPacketLength);
	XDEBUG_LOW_REPORT_2(0u, "polarity:%s, tag len:%d, tag->", 
				   (recmData.ecmPolarity == META_SRV_POL_ODD) ? "META_SRV_POL_ODD" :
				   (recmData.ecmPolarity == META_SRV_POL_EVEN) ? "META_SRV_POL_EVEN" : "Undefined Polarity",
				   recmData.tagLength);
    MEM2STR_PrintBuffer((XUCHAR*)recmData.tag, recmData.tagLength);
	XDEBUG_LOW_REPORT_1(0u, "index info len:%d, index info->", recmData.indexInfoLength);
	MEM2STR_PrintBuffer((XUCHAR*)recmData.indexInfo, recmData.indexInfoLength);
	XDEBUG_LOW_REPORT_1(0u, "session id len:%d, session id->", sessionIdDescLength);
	MEM2STR_PrintBuffer(sessionIdDesc, sessionIdDescLength);

	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterHandleFixedData(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterHandleFixedData)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;
	XI64 xi64Zero;

	XI64SetLong(&xi64Zero, 0, 0);

	metaStat =  MetaPdlStoreInitialIndexingData(theSession[sessionIndex].mdiContext,
												xi64Zero,
												xi64Zero,
												META_PDL_PMT_FORMAT_DVB,
                                                (int)theSession[sessionIndex].lastPmtLength,
												(void*)theSession[sessionIndex].lastPmt);
	XDEBUG_LOW_REPORT_2(0u, "MetaPdlStoreInitialIndexingData called. context:%u, stat:%u, PMT->", theSession[sessionIndex].mdiContext, metaStat);
	MEM2STR_PrintBuffer(theSession[sessionIndex].lastPmt, theSession[sessionIndex].lastPmtLength);

	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterCloseVerifier(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterCloseVerifier)

	XSTATUS stat = X_OK;

	stat = IMPEXP_VERIFIER_ReleaseSession(theSession[sessionIndex].impexpVerSession);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterInitVerifier(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterInitVerifier)

	XSTATUS stat = X_OK;
	SESSION_DATA_CONFIG config;

	config.purchase_data.data = theSession[sessionIndex].verifierInfo.fecm;
	config.purchase_data.length = theSession[sessionIndex].verifierInfo.fecmLength;
	config.asset_id.data = theSession[sessionIndex].verifierInfo.assetId;
	config.asset_id.length = theSession[sessionIndex].verifierInfo.assetIdLength;
	config.is_clear = IndexConverterIsClearContent(sessionIndex);
	config.url_and_port = (XCHAR*)theSession[sessionIndex].verifierInfo.url;
	config.OECMdata.data = theSession[sessionIndex].verifierInfo.OECMData.data;
	config.OECMdata.length = theSession[sessionIndex].verifierInfo.OECMData.length;
	config.oecm_type = theSession[sessionIndex].verifierInfo.oecm_type;

	stat = IMPEXP_VERIFIER_StartNewSession(config,
										   &(theSession[sessionIndex].impexpVerSession),
										   theSession[sessionIndex].verifierInfo.xconnection,
                                           (void *)&theSession[sessionIndex].IC_SessionHandle);

	XERR_OK_GO(stat);

	IC_BIT_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_VERIFIER);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterPushToMdi(META_PDL_EVENT *metaEvent,XUSHORT sessionIndex)
{
	XDEBUG_DEFINE_FUNC(IndexConverterPushToMdi)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;

	XDEBUG_ASSERT(metaEvent->type < META_PDL_EVENT_TYPE_LAST);

	metaStat = MetaPdlStoreEventData(theSession[sessionIndex].mdiContext,
								  theSession[sessionIndex].indexTypesIsFirst[metaEvent->type],
								  metaEvent);
    stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	/* mark this event type as not first */
	theSession[sessionIndex].indexTypesIsFirst[metaEvent->type] = XFALSE;

	XDEBUG_EXIT_POINT;
	return stat;

}

PRVFUNC XSTATUS IndexConverterInitMdi(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterInitMdi)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;

	/* this line give a warning. Mdi API requires that a pointer is casted to a long */
	metaStat = MetaPdlOpenSession((META_FILE_DIR)theSession[sessionIndex].mdInfo.mdFileDirectory,
								  (META_PDL_CON_ID)theSession[sessionIndex].verifierInfo.xconnection,
                                  &(theSession[sessionIndex].mdiContext));

	XDEBUG_LOW_REPORT_4(0u, "MetaPdlOpenSession called. directory:%s, xconnection:%u, mdi context:%u, stat:%d",
					theSession[sessionIndex].mdInfo.mdFileDirectory, theSession[sessionIndex].verifierInfo.xconnection, theSession[sessionIndex].mdiContext, metaStat);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	IC_BIT_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void IndexConverterMdiPecmCb(
							META_SESSION			sessionHandle,
							META_STATUS				status,
							META_USER_COOKIE	cookie,
							META_REQUEST_TYPE		requestType,
							XULONG					requestParamsLen,
							void				   *pRequestParams,
							XULONG					additionalDescriptorsLen,
							XUCHAR				   *pAdditionalDescriptors)
{
	XDEBUG_DEFINE_FUNC(IndexConverterMdiPecmCb)

	XSTATUS stat = X_OK;
	META_XECM_DATA *pecmData;
	INDEX_CONVERTER_MESSAGE msg;
	XUSHORT sessionIndex;
	
	for(sessionIndex=0;sessionIndex<INDEX_CONVERTER_MAX_SESSIONS; sessionIndex++)
	{
	  if(theSession[sessionIndex].mdiSession == sessionHandle)
	  {
		break ;	
	  }
	}
	XERR_GO(sessionIndex!=INDEX_CONVERTER_MAX_SESSIONS);
			
	/* make sanity checks */
	if(!(sessionHandle == theSession[sessionIndex].mdiSession)) {
		stat = IMPEXP_VER_GET_PECM_PAYLOAD;
		XERR_OK_AB(stat);
	}
	if(!(requestType == META_REQ_CONVERTED_CP)) {
		stat = IMPEXP_VER_GET_PECM_PAYLOAD;
		XERR_OK_AB(stat);
	}
	if(!(pRequestParams != XNULL)) {
		stat = IMPEXP_VER_GET_PECM_PAYLOAD;
		XERR_OK_AB(stat);
	}
	if (!(requestParamsLen == sizeof(META_XECM_DATA))) {
		stat = IMPEXP_VER_GET_PECM_PAYLOAD;
		XERR_OK_AB(stat);
	}

	/* get struct from void* */
	pecmData = (META_XECM_DATA*)pRequestParams;

	if (!(pecmData->requestId == theSession[sessionIndex].currentIndex)) {
		stat = IMPEXP_VER_GET_PECM_PAYLOAD;
		XERR_OK_AB(stat);
	}

	/* if all is well: copy buffers to local pecm struct */
	memcpy(theSession[sessionIndex].pecmData.payload, pecmData->pControlPacket, pecmData->controlPacketLength);
	theSession[sessionIndex].pecmData.payloadLength = pecmData->controlPacketLength;

    memcpy(theSession[sessionIndex].pecmData.indexInfo, pecmData->indexInfo, pecmData->indexInfoLength);
	theSession[sessionIndex].pecmData.indexInfoLength = pecmData->indexInfoLength;

	memcpy(theSession[sessionIndex].pecmData.tag, pecmData->tag, pecmData->tagLength);
	theSession[sessionIndex].pecmData.tagLength = pecmData->tagLength;

	XDEBUG_LOW_REPORT_0(0u, "control packet->");
	MEM2STR_PrintBuffer((XUCHAR*)pecmData->pControlPacket, pecmData->controlPacketLength);

	XDEBUG_LOW_REPORT_0(0u, "index info->");
	MEM2STR_PrintBuffer((XUCHAR*)pecmData->indexInfo, pecmData->indexInfoLength);

	XDEBUG_LOW_REPORT_0(0u, "tag->");
	MEM2STR_PrintBuffer((XUCHAR*)pecmData->tag, pecmData->tagLength);

	/* see if PECM cb called with a bad status and convert it to XSTATUS */
	stat = IndexConverterMdiStatusToXstatus(status);
	XERR_OK_GO(stat);

	/* send msg in case of no error */
	msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY;
	msg.payload1 = theSession[sessionIndex].IC_SessionHandle;
    stat = IndexConverterSendMessage(&msg);
	XDEBUG_ASSERT(stat == X_OK);

	XDEBUG_EXIT_POINT;

	if (stat != X_OK) {
		/* send msg in case of error */
		msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_FAILED;
		msg.payload1 = theSession[sessionIndex].IC_SessionHandle;
		msg.payload2 = (XULONG)stat;

		stat = IndexConverterSendMessage(&msg);
		XDEBUG_ASSERT(stat == X_OK);
	}
}

PRVFUNC XSTATUS IndexConverterInitMdiPecm(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterInitMdiPecm)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;

	metaStat = MetaSrvOpenSession(&(theSession[sessionIndex].mdiSession));

	XDEBUG_LOW_REPORT_2(0u, "MetaSrvOpenSession called. mdi session:%u, stat:%d", theSession[sessionIndex].mdiSession, metaStat);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	IC_BIT_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PECM);

	/* make sure that mdi context is valid */
	XDEBUG_ASSERT(IC_BIT_IS_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI));

	metaStat = MetaSrvBindPdlSession(theSession[sessionIndex].mdiSession, theSession[sessionIndex].mdiContext);

	XDEBUG_LOW_REPORT_3(0u, "MetaSrvBindPdlSession called. mdi session:%u, mdi context:%u, stat:%d", theSession[sessionIndex].mdiSession, theSession[sessionIndex].mdiContext, metaStat);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

    metaStat = MetaSrvRegControlFunctionNotify(theSession[sessionIndex].mdiSession,
											   IndexConverterMdiPecmCb,
											   (META_USER_COOKIE)0); /* the cookie has now use in one session design */

	XDEBUG_LOW_REPORT_2(0u, "MetaSrvRegControlFunctionNotify called. mdi session:%u, stat:%d", theSession[sessionIndex].mdiSession, metaStat);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterWrapUpMdi(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterWrapUpMdi)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;

	metaStat = MetaPdlProjWrapUp(theSession[sessionIndex].mdiContext);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterCloseMdi(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterCloseMdi)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;

	metaStat = MetaPdlCloseSession(theSession[sessionIndex].mdiContext);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterCloseMdiPecm(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterCloseMdiPecm)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;

	metaStat = MetaSrvCloseSession(theSession[sessionIndex].mdiSession);
	XDEBUG_LOW_REPORT_2(0u, "MetaSrvCloseSession called. mdi session:%u, stat:%d", theSession[sessionIndex].mdiSession, metaStat);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterReadOneBuffer(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterReadOneBuffer)

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	int bytesRead = 0;

#ifdef SAM_API_SUPPORT
        xtvfsStat = SAM_Read(
                                IMPEXP_SAM_CLIENT_ID,
				theSession[sessionIndex].fileHandle,
				(char*)theSession[sessionIndex].buff,
				INDEX_CONVERTER_BUFFER_SIZE,
				&bytesRead
				);
#else
	xtvfsStat = XTVFS_ReadEx(
				theSession[sessionIndex].fileHandle,
				(char*)theSession[sessionIndex].buff,
				INDEX_CONVERTER_BUFFER_SIZE,
				&bytesRead
				);
#endif
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	XDEBUG_ASSERT(bytesRead >= 0);
	theSession[sessionIndex].parserContext.gen.buffSize = (XULONG)bytesRead;
	theSession[sessionIndex].parserContext.gen.offset = 0;

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterInitParserContext(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterInitParserContext)

	XSTATUS stat = X_OK;

	theSession[sessionIndex].parserContext.gen.buff = theSession[sessionIndex].buff;
	theSession[sessionIndex].parserContext.gen.offset = 0;
	theSession[sessionIndex].parserContext.gen.partialNumBytes = 0;
	theSession[sessionIndex].parserContext.gen.buffSize = 0;
	theSession[sessionIndex].parserContext.state = INDEX_PARSER_STATE_START;

	return stat;
}
PRVFUNC XSTATUS IndexConverterInitFile( XUSHORT sessionIndex) 
{

	XDEBUG_DEFINE_FUNC(IndexConverterInitFile)

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	XI64 dummy;

	
	XERR_AB(sessionIndex!= INDEX_CONVERTER_MAX_SESSIONS);

#ifdef SAM_API_SUPPORT
	xtvfsStat = SAM_Open(
                                IMPEXP_SAM_CLIENT_ID,
				(char*)theSession[sessionIndex].fsInfo.indexFilePath,
				SAM_MODE_READ,
				&dummy,
				&(theSession[sessionIndex].fileHandle)
				);
#else
	xtvfsStat = XTVFS_OpenEx(
				(char*)theSession[sessionIndex].fsInfo.indexFilePath,
				XFS_MODE_READ,
				&dummy,
				&(theSession[sessionIndex].fileHandle),
				xtvfsContext
				);
#endif
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	IC_BIT_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_FS);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterCloseFile(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterCloseFile)

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;

#ifdef SAM_API_SUPPORT
        xtvfsStat = SAM_Close(IMPEXP_SAM_CLIENT_ID,theSession[sessionIndex].fileHandle);
#else
	xtvfsStat = XTVFS_Close(theSession[sessionIndex].fileHandle);
#endif
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterResetFile(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterResetFile)

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	XI64 offset;
	XI64 newOffset;

	XI64SetLong(&offset,0,0);

#ifdef SAM_API_SUPPORT
        xtvfsStat = SAM_Seek(
                                IMPEXP_SAM_CLIENT_ID,
				theSession[sessionIndex].fileHandle,
				&offset,
				SAM_SEEK_MODE_SET,
				&newOffset);
#else
	xtvfsStat = XTVFS_Seek(
				theSession[sessionIndex].fileHandle,
				&offset,
				XFS_SEEK_MODE_SET,
				&newOffset);
#endif
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	XDEBUG_ASSERT(XI64Equal0(&newOffset));

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void IndexConverterInformAndClose(INDEX_CONVERTER_CALLBACK_EVENT event, XSTATUS eventStat,XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterInformAndClose)

	XDEBUG_LOW_REPORT_2(0u, "event:%s status:0x%x",ICType2strCBEvent(event), eventStat);
	IndexConverterDebug();

	/*NA@NDS CQ637292 Map the E_INDEX_CONVERTER_ERROR_MDI_LOGIC to XSTATUS_IP_IMPORT_BAD_FILE*/
	/* CQ871374 converting impexp internal error codes to Xstatus error codes*/
       if(event == E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR)  {
	   	switch(eventStat) {
			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC: 
		              eventStat = XSTATUS_IP_ERR_INTERNAL ;
				break;
				
			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC_WRONG_EVENT : 
		              eventStat = XSTATUS_FILE_ERR_METADATA_WRONG_EVENT;
				break;

			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC_WRONG_PACKET : 
		              eventStat = XSTATUS_FILE_ERR_METADATA_WRONG_PACKET;
				break;				

			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC_WRONG_TIME  : 
		              eventStat = XSTATUS_FILE_ERR_METADATA_WRONG_TIME;
				break;				

			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC_OUT_OF_ORDER : 
		              eventStat = XSTATUS_FILE_ERR_METADATA_OUT_OF_ORDER;
				break;		

			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC_MISSING_EVENT : 
		              eventStat = XSTATUS_FILE_ERR_METADATA_MISSING_EVENT;
				break;				

			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC_UNEXPECTED_EVENT : 
		              eventStat = XSTATUS_FILE_ERR_METADATA_UNEXPECTED_EVENT;
				break;					

			case E_INDEX_CONVERTER_ERROR_MDI_LOGIC_INVALID_PARAM  : 
		              eventStat = XSTATUS_FILE_ERR_METADATA_INVALID_PARAM;
				break;					
				
			case E_INDEX_CONVERTER_ERROR_XTVFS:
		              eventStat = XSTATUS_IP_ERR_FILE_ERROR;
				break;		
				
			default:
				break;
	   	}
       }
	
	if (theSession[sessionIndex].callback != XNULL) {
		theSession[sessionIndex].callback(theSession[sessionIndex].tag, event, eventStat);
	} else {
		XDEBUG_WARNING_0(0u, "No callback was defined");
	}

	/* clear the session */
	theSession[sessionIndex].state  = E_INDEX_CONVERTER_STATE_UNDEFINED;
	theSession[sessionIndex].IC_SessionHandle = INDEX_CONVERTER_HANDLE_ILLEGAL;
	theSession[sessionIndex].sessionActive = XFALSE;
#ifdef XTVSER_PDL_VGV_SUPPORT
    theSession[sessionIndex].reserved = XTRUE;
#endif

}

PUBFUNC void IndexConverterInform(XULONG payload, XUSHORT sessionIndex) {
#ifdef XTVSER_PDL_VGV_SUPPORT
	XDEBUG_DEFINE_FUNC(IndexConverterInform)

	IndexConverterDebug();

    Impexp_StoreUCCSInfo(theSession[sessionIndex].tag, payload);
    
#endif
}


PRVFUNC XSTATUS IndexConverterParseHeader(INDEX_PARSER_HEADER *header,XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterParseHeader)

	XSTATUS stat = X_OK;

	do {
		stat = INDEX_PARSER_GetHeader(header, &(theSession[sessionIndex].parserContext));

		if (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF) {
			stat = IndexConverterReadOneBuffer(sessionIndex);
			XERR_OK_GO(stat);
		}
		XERR_OK_GO(stat);

	} while (INDEX_PARSER_STATE_IS_PARTIAL(theSession[sessionIndex].parserContext.state));

	theSession[sessionIndex].parserContext.gen.partialNumBytes = 0;

	XDEBUG_EXIT_POINT;
	return stat;
}

/* this should move to a utils file */
#define MEM2STR_ONE_LETTER(c) (c<10 ? c+48 : c+55)

#ifdef DEBUG
PRVFUNC void MEM2STR_Convert(XUCHAR* inBuff, int inBuffSize, XUCHAR* outBuff, int* outBuffSize, char delimiter) {
	int i;
	XUCHAR c;

	for (i=0; i<inBuffSize; i++) {
		c = inBuff[i];
		c >>= 4;
		outBuff[i*3] = MEM2STR_ONE_LETTER(c);
		c = (inBuff[i] & 0x0F);
		outBuff[(i*3)+1] = MEM2STR_ONE_LETTER(c);
		outBuff[(i*3)+2] = delimiter;
	}
	outBuff[(i*3)] = '\0';
	*outBuffSize = (i*3)+1;
}
#endif /* DEBUG */


PKGFUNC void MEM2STR_PrintBuffer(XUCHAR* inBuff, int inBuffSize) {

#ifdef DEBUG
	XDEBUG_DEFINE_FUNC(MEM2STR_PrintBuffer)

	XUCHAR buff[(3*MEM2STR_BATCH_SIZE)+1];
	int i = 0;
	int outBuffSize;
	int tailSize;

	for (i=0; i<(inBuffSize / MEM2STR_BATCH_SIZE)+1; i++) {

		tailSize = (i<(inBuffSize / MEM2STR_BATCH_SIZE)) ? MEM2STR_BATCH_SIZE :
				(inBuffSize % MEM2STR_BATCH_SIZE);

		MEM2STR_Convert(inBuff+(i*MEM2STR_BATCH_SIZE),
			tailSize, (XUCHAR*)buff, &outBuffSize, '-');

		XDEBUG_LOW_REPORT_1(0u, "%s\n", buff);
	}

#endif /* DEBUG */
}

PRVFUNC void IndexConverterPrintIndex(INDEX_PARSER_INDEX *parser_index) {

	XDEBUG_DEFINE_FUNC(IndexConverterPrintIndex)

#ifdef DEBUG
	if (
/*		(parser_index->ieType == E_INDEX_PARSER_IE_TYPE_TIMEMARKER) || */
		(parser_index->ieType == E_INDEX_PARSER_IE_TYPE_PMT) ||
		(parser_index->ieType == E_INDEX_PARSER_IE_TYPE_XECM) ||
/*		(parser_index->ieType == E_INDEX_PARSER_IE_TYPE_PCR) || */
/*		(parser_index->ieType == E_INDEX_PARSER_IE_TYPE_TIMECODE) || */
/*		(parser_index->ieType == E_INDEX_PARSER_IE_TYPE_VIDEO) || */
/*		(parser_index->ieType == E_INDEX_PARSER_IE_TYPE_SP) || */
	   0) {

          XDEBUG_LOW_REPORT_4(0u, "Type:%s, ieTime:%u, iePid:%u, ieLength:%u", IPType2strType(parser_index->ieType),
              	parser_index->ieTime, parser_index->iePid, parser_index->ieLength);
		  XDEBUG_LOW_REPORT_3(0u, "Packet:%s, High:%u, Low:%u", XI64ToChar(&(parser_index->ieTransportRef)), 
			  parser_index->refHigh, parser_index->refLow);

		  MEM2STR_PrintBuffer((XUCHAR*)&(parser_index->iePayload), parser_index->ieLength);
	   }
#endif /* DEBUG */
}

PRVFUNC XSTATUS IndexConverterParseIndex(INDEX_PARSER_INDEX *parser_index,XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterParseIndex)

	XSTATUS stat = X_OK;

	do {
		stat = INDEX_PARSER_GetNextEvent(parser_index, &(theSession[sessionIndex].parserContext));

		if (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF) {
			stat = IndexConverterReadOneBuffer(sessionIndex);
			XERR_OK_GO(stat);
		}
		XERR_OK_GO(stat);

	} while (INDEX_PARSER_STATE_IS_PARTIAL(theSession[sessionIndex].parserContext.state));

	theSession[sessionIndex].parserContext.gen.partialNumBytes = 0;

	IndexConverterPrintIndex(parser_index);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void IndexConverterInitInternal(XUSHORT sessionIndex)
{
	theSession[sessionIndex].hasEndOfMedia = XFALSE;
}

PRVFUNC XSTATUS IndexConverterInitMdiLogic(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterInitMdiLogic)

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;

	mdiLogicStat = MdiLogicOpenPdlSession(&(theSession[sessionIndex].mdiLogicContext));
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_GO(stat);

    IC_BIT_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_LOGIC);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterCloseMdiLogic(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterCloseMdiLogic)

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;
	MDI_LOGIC_STATUS mdiLogicFilesStat = MDI_LOGIC_SUCCESS;

	mdiLogicStat = MdiLogicClosePdlSession(theSession[sessionIndex].mdiLogicContext,&mdiLogicFilesStat);
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_GO(stat);
	stat = IndexConverterLogicStatusToXstatus(mdiLogicFilesStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterCheckMdiLogic(META_PDL_EVENT *metaEvent,XUSHORT sessionIndex ) {

	XDEBUG_DEFINE_FUNC(IndexConverterCheckMdiLogic)

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;

	mdiLogicStat = MdiLogicCheckPdlEventData(theSession[sessionIndex].mdiLogicContext,metaEvent);
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC META_PDL_EVENT_TYPE IndexConverterConvertIndexType(INDEX_PARSER_IE_TYPE parserType,XUSHORT sessionIndex)
{
	XDEBUG_DEFINE_FUNC(IndexConverterConvertIndexType)

	META_PDL_EVENT_TYPE ret = META_PDL_EVENT_TYPE_LAST;

	switch (parserType) {

		case E_INDEX_PARSER_IE_TYPE_TIMEMARKER:
			ret = META_PDL_EVENT_TYPE_TIME_BASED;
			break;

        case E_INDEX_PARSER_IE_TYPE_PMT:
			ret = META_PDL_EVENT_TYPE_VPMT;
			break;

        case E_INDEX_PARSER_IE_TYPE_XECM:
			ret = META_PDL_EVENT_TYPE_PECM;
			break;

		case E_INDEX_PARSER_IE_TYPE_PCR:
			ret = META_PDL_EVENT_TYPE_PCR;
			break;

		case E_INDEX_PARSER_IE_TYPE_TIMECODE:
			ret = META_PDL_EVENT_TYPE_TIMECODE;
			break;

		case E_INDEX_PARSER_IE_TYPE_VIDEO:
			ret = META_PDL_EVENT_TYPE_FRAME;
			break;

		case E_INDEX_PARSER_IE_TYPE_SP:
			ret = META_PDL_EVENT_TYPE_SP;
			break;

		case E_INDEX_PARSER_IE_TYPE_ENDOFMEDIA:
#ifdef XTVSER_FEATURE_PMON_ON
			XDEBUG_ASSERT(theSession[sessionIndex].hasEndOfMedia == XFALSE);
#endif
			theSession[sessionIndex].hasEndOfMedia = XTRUE;
			ret = META_PDL_EVENT_TYPE_TIME_BASED;
			break;

		default:
			XDEBUG_ASSERT_ZERO("Index parser event type undefined");
        }
	return ret;
}

PRVFUNC void IndexConverterConvertIndex(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *parser_index,XUSHORT sessionIndex) {

	metaEvent->type = IndexConverterConvertIndexType(theSession[sessionIndex].oneIndex.ieType,sessionIndex);
	XI64SetLong(&(metaEvent->packet), (XLONG)theSession[sessionIndex].oneIndex.refHigh, theSession[sessionIndex].oneIndex.refLow);
	XI64SetLong(&(metaEvent->timeOffset), 0, theSession[sessionIndex].oneIndex.ieTime);
	metaEvent->pid = parser_index->iePid;
	IndexConverterConvertIndexPayload(metaEvent, parser_index,sessionIndex);
}

PRVFUNC void IndexConverterInitMetaEvent(META_PDL_EVENT *metaEvent) {
	metaEvent->type = META_PDL_EVENT_TYPE_LAST;
	XI64SetLong(&(metaEvent->timeOffset), 0, 0);
	XI64SetLong(&(metaEvent->packet), 0, 0);
	metaEvent->pid = INDEX_CONVERTER_ILLEGAL_PID;
}

PRVFUNC void IndexConverterConvertIndexPayload(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *parser_index,XUSHORT sessionIndex)
{
	XDEBUG_DEFINE_FUNC(IndexConverterConvertIndexPayload)

	switch (parser_index->ieType) {

		case E_INDEX_PARSER_IE_TYPE_ENDOFMEDIA:
		case E_INDEX_PARSER_IE_TYPE_TIMEMARKER:
			/* no payload */
			break;

        case E_INDEX_PARSER_IE_TYPE_PMT:
			metaEvent->data.pmtData.pPayload = (char *) theSession[sessionIndex].vpmtBuff;
			metaEvent->data.pmtData.payloadLength = theSession[sessionIndex].vpmtLength;
			break;

        case E_INDEX_PARSER_IE_TYPE_XECM:
			metaEvent->data.pecmData = theSession[sessionIndex].pecmData;
			metaEvent->data.pecmData.polarity = (META_PDL_POL_VAL)parser_index->iePayload.xecm.xecmPolarity;
			break;

		case E_INDEX_PARSER_IE_TYPE_PCR:
			metaEvent->data.pcrData.discontinuity = parser_index->iePayload.pcr.pcrDiscontinuity;
			XI64Set(&(metaEvent->data.pcrData.value), &(parser_index->iePayload.pcr.pcrValue));
			break;

		case E_INDEX_PARSER_IE_TYPE_TIMECODE:
			metaEvent->data.timecodeData.dropFrameFlag = parser_index->iePayload.timecode.dropFrameFlag;
			metaEvent->data.timecodeData.hours = parser_index->iePayload.timecode.timecodeHours;
			metaEvent->data.timecodeData.minutes = parser_index->iePayload.timecode.timecodeMinutes;
			metaEvent->data.timecodeData.pictures = parser_index->iePayload.timecode.timecodePictures;
			metaEvent->data.timecodeData.seconds = parser_index->iePayload.timecode.timecodeSeconds;
			break;

		case E_INDEX_PARSER_IE_TYPE_VIDEO:
			metaEvent->data.frameData.typeBitmask = parser_index->iePayload.video.type;
			metaEvent->data.frameData.length = parser_index->iePayload.video.frameLength;
			break;

		case E_INDEX_PARSER_IE_TYPE_SP:
            metaEvent->data.scramble_polarity_data.polarity = (META_PDL_POL_VAL)parser_index->iePayload.sp.type;
			break;

		default:
			XDEBUG_ASSERT_ZERO("Index parser event type undefined");
        }
}

PRVFUNC XSTATUS IndexConverterHandleHeader(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterHandleHeader)

	XSTATUS stat = X_OK;
	INDEX_PARSER_HEADER header;
	META_PDL_EVENT metaEvent;

	stat = IndexConverterParseHeader(&header,sessionIndex);
	XERR_OK_GO(stat);

	theSession[sessionIndex].numIndices = header.indexLoopCount;
	theSession[sessionIndex].endTime = header.endTime;
	theSession[sessionIndex].packetSize = header.packetSize;

	/* send MDI the transport type */
	IndexConverterInitMetaEvent(&metaEvent);
	metaEvent.type = META_PDL_EVENT_TYPE_TRANS_TYPE;
	metaEvent.data.tTypeData.type = header.transportType;

	stat = IndexConverterPushToMdi(&metaEvent,sessionIndex);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterGetPids(META_PDL_PREPARE_INFO *pPrepareInfo,XUSHORT sessionIndex) {

	XUSHORT oneEcmPid = INDEX_CONVERTER_ILLEGAL_PID;
	XBOOL ecmPidFound = XFALSE;
	int i = 0;
	int j = 0;
	XSTATUS stat = X_OK;

	/* init pid pairs struct */
	theSession[sessionIndex].pids.esPidsLength = pPrepareInfo->pidInfoArrSize;
	for (i = 0; i<INDEX_CONVERTER_MAX_ES_PIDS; i++) {
		if (i < pPrepareInfo->pidInfoArrSize)
		{
			theSession[sessionIndex].pids.esPids[i].esPid = pPrepareInfo->pPidInfoArr[i].esPid;
			theSession[sessionIndex].pids.esPids[i].ecmPid = pPrepareInfo->pPidInfoArr[i].ecmPid;
		}
		else
		{
			theSession[sessionIndex].pids.esPids[i].esPid = INDEX_CONVERTER_ILLEGAL_PID;
			theSession[sessionIndex].pids.esPids[i].ecmPid = INDEX_CONVERTER_ILLEGAL_PID;
		}
	}

	/* init uniqueEcmPids struct */
	theSession[sessionIndex].pids.uniqueEcmPidsLength = 0;
	for (i = 0; i<INDEX_CONVERTER_MAX_ECMS; i++) {
		theSession[sessionIndex].pids.uniqueEcmPids[i] = INDEX_CONVERTER_ILLEGAL_PID;
	}



	/* go through the ecm pids array to create the unique array in the trivial way*/
	for (i = 0; i<theSession[sessionIndex].pids.esPidsLength; i++) {
        oneEcmPid = theSession[sessionIndex].pids.esPids[i].ecmPid;
		if (oneEcmPid != INDEX_CONVERTER_ILLEGAL_PID) {
		ecmPidFound = XFALSE;
		for (j = 0; j<theSession[sessionIndex].pids.uniqueEcmPidsLength; j++) {
			if (theSession[sessionIndex].pids.uniqueEcmPids[j] == oneEcmPid) {
				ecmPidFound = XTRUE;
				break;
			}
		}
		if (ecmPidFound == XFALSE) {
            theSession[sessionIndex].pids.uniqueEcmPids[theSession[sessionIndex].pids.uniqueEcmPidsLength] = oneEcmPid;
			(theSession[sessionIndex].pids.uniqueEcmPidsLength)++;
		}
	}
	}

	/* in case of clear content, don't need to call mdi for ca components */
	/* if no ecms, assume content is clear - now using same logic used in MDI component */
	if (theSession[sessionIndex].pids.uniqueEcmPidsLength == 0) {
		theSession[sessionIndex].pids.esPidsLength = 0;
	}

	/* make sure that MDI and NFF are in sync regarding clearness */
	if(IndexConverterIsClearContent(sessionIndex) != (theSession[sessionIndex].pids.uniqueEcmPidsLength == 0))
	{
	   stat = XSTATUS_IP_ERR_CA_SCRAMBLING_INFO ;	
	   XDEBUG_ASSERT_ZERO("OIG and NFF info for ECM are not matching");
	}
	return stat;

}

PRVFUNC XSTATUS IndexConverterHandleFirstPmt(XUSHORT sessionIndex) {

	XDEBUG_DEFINE_FUNC(IndexConverterHandleFirstPmt)

	XSTATUS stat = X_OK;
	XULONG i = 0;
	XBOOL foundPmt = XFALSE;
	INDEX_PARSER_HEADER header;
	META_STATUS metaStat = META_SUCCESS;
	META_PDL_PID_INFO	   pidInfoArr[META_PDL_MAX_PID_NUM_PER_SESSION];
	META_PDL_PREPARE_INFO  prepareInfo;

	stat = IndexConverterParseHeader(&header,sessionIndex);
	XERR_OK_GO(stat);

	/* look for the first PMT. It is not prommised that it's in the begining of the loop */
	for (i=0; i<header.indexLoopCount; i++) {

		stat = IndexConverterParseIndex(&(theSession[sessionIndex].oneIndex),sessionIndex);
		XERR_OK_GO(stat);

		if (theSession[sessionIndex].oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_PMT) {
			foundPmt = XTRUE;
			break;
		}
	}

	if (foundPmt == XFALSE) {
		stat = X_ERROR;
        XDEBUG_ASSERT_ZERO("No PMT index found in NFF");
	}

	/* send PMT to MDI and retrieve es/ecm pid info */
	theSession[sessionIndex].lastPmtLength = theSession[sessionIndex].oneIndex.ieLength;
	memcpy(theSession[sessionIndex].lastPmt, theSession[sessionIndex].oneIndex.iePayload.pmt.pmtDataByte, theSession[sessionIndex].lastPmtLength);
	prepareInfo.pidInfoArrSize = META_PDL_MAX_PID_NUM_PER_SESSION;
	prepareInfo.pPidInfoArr = (META_PDL_PID_INFO *) &pidInfoArr;
	metaStat = MetaPdlPrepare(theSession[sessionIndex].mdiContext,
						      META_PDL_PMT_FORMAT_DVB,
							  (int)theSession[sessionIndex].lastPmtLength,
							  (void*)theSession[sessionIndex].lastPmt,
							  &prepareInfo);

	XDEBUG_LOW_REPORT_2(0u, "MetaPdlPrepare called. context:%u, stat:%u, PMT->", theSession[sessionIndex].mdiContext, metaStat);
	MEM2STR_PrintBuffer(theSession[sessionIndex].lastPmt, theSession[sessionIndex].lastPmtLength);

		stat = IndexConverterMdiStatusToXstatus(metaStat);
		XERR_OK_GO(stat);

	IC_BIT_SET(theSession[sessionIndex].initBits, IC_INIT_BIT_MDI_PREPARE);

	stat = IndexConverterGetPids(&prepareInfo,sessionIndex);
	XERR_OK_GO(stat);

	stat = IndexConverterHandleAddCaComponents(sessionIndex);
	XERR_OK_GO(stat);

    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterHandleAddCaComponents(XUSHORT sessionIndex)
{
	XDEBUG_DEFINE_FUNC(IndexConverterHandleAddCaComponents)

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;
	int i = 0;

	/* Note: This function now only handles adding CA/Stream components to MDI Logic;
	   The actual adding of CA/Stream components to Verifier now handled by MDI itelf */

	for (i=0; i<theSession[sessionIndex].pids.uniqueEcmPidsLength; i++) {
		mdiLogicStat = MdiLogicAddCaComp(theSession[sessionIndex].mdiLogicContext,theSession[sessionIndex].pids.uniqueEcmPids[i]);
		stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
		XERR_OK_GO(stat);
	}

	for (i=0; i<theSession[sessionIndex].pids.esPidsLength; i++) {
		mdiLogicStat = MdiLogicAddStreamComp(theSession[sessionIndex].mdiLogicContext,
											 theSession[sessionIndex].pids.esPids[i].esPid,
											 theSession[sessionIndex].pids.esPids[i].ecmPid);
        stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
        XERR_OK_GO(stat);
	}

    XDEBUG_EXIT_POINT;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS INDEX_CONVERTER_Init() {

	XDEBUG_DEFINE_FUNC(INDEX_CONVERTER_Init)
	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;
	int i = 0;

	XDEBUG_APIENTER_0(0u, "(void)");
	IndexConverterIsInitialized = XFALSE;

	for (i = 0; i < INDEX_CONVERTER_MAX_SESSIONS; i++)
	{
		theSession[i].IC_SessionHandle = INDEX_CONVERTER_HANDLE_ILLEGAL;
		theSession[i].sessionActive = XFALSE;
#ifdef XTVSER_PDL_VGV_SUPPORT
        theSession[i].reserved = XFALSE;
#endif
	}

	stat = IndexConverterInitOsResources();
	XERR_OK_AB(stat);

#ifndef XTVSER_DISABLE_XTVFS
    xtvfsStat = XTVFS_OpenContext(&xtvfsContext);
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_AB(stat);
#endif    

	mdiLogicStat = MdiLogicInit();
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_AB(stat);

	stat = IMPEXP_VERIFIER_Init();
	XERR_OK_AB(stat);

	/* If all inits succeeded */
	IndexConverterIsInitialized = XTRUE;

	XDEBUG_EXIT_POINT;

	if (stat != X_OK) {
		XDEBUG_ERROR_1(0u, "Failed. stat:0x%x",stat);
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PKGFUNC XSTATUS IndexConverterSendMessage(INDEX_CONVERTER_MESSAGE *msg) {

	XDEBUG_DEFINE_FUNC(IndexConverterSendMessage)

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;

	if (IndexConverterTask != IC_X_NDS_OS_INVALID_TASK_HANDLE) {
        osStat = X_NDS_OS_Send_MessageEx (IndexConverterTask, (void*)msg, sizeof(INDEX_CONVERTER_MESSAGE));
		stat = IndexConverterOsStatusToXstatus(osStat);
		XERR_OK_GO(stat);
	} else {
		XDEBUG_WARNING_1(0u, "Unexpected message. type:%d",msg->type);
	}

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterRecieveMessage(INDEX_CONVERTER_MESSAGE *msg) {

	XDEBUG_DEFINE_FUNC(IndexConverterRecieveMessage)

	XSTATUS stat = X_OK;
	INDEX_CONVERTER_SESSION_HANDLE sessionhandle;
	XUSHORT sessionIndex = INDEX_CONVERTER_MAX_SESSIONS;

	XDEBUG_LOW_REPORT_1(0u, "msg:%s", ICType2strMsgType(msg->type));
	IndexConverterDebug();

	/* if there was an _ABORT API call, disregard the msg and abort */
	sessionhandle =(INDEX_CONVERTER_SESSION_HANDLE)msg->payload1;
	if((theSession[sessionhandle].sessionActive == XFALSE) && (msg->type == E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT))
	{
		XDEBUG_LOW_REPORT_0(0u, "Abort called for inactive session");	
		stat = IndexConverterDeleteMDFiles(theSession[sessionhandle].mdInfo.mdFileDirectory);
		IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED, stat,sessionhandle); /* MSP waiting for callback*/
		stat = X_OK; /* don't want to handle errors if aborted */
	}
#ifdef XTVSER_PDL_VGV_SUPPORT
    else if(XTRUE == (theSession[sessionhandle].reserved)&&(msg->type != E_INDEX_CONVERTER_MESSAGE_TYPE_START))
    {
        if(E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY == theSession[sessionhandle].state){
				theSession[sessionhandle].state = E_INDEX_CONVERTER_STATE_RECM2PECM_DONE;
				IndexConverterControl(sessionhandle);
        }
        else{
            /*set to OK and do nothing*/
    		stat = X_OK;
        }
	}
#endif
	else
	{
		sessionIndex=ICSearchForHandle(sessionhandle);
		XDEBUG_LOW_REPORT_2(0u, "sessionIndex = %d, theSession[sessionIndex].state = %d", sessionIndex, theSession[sessionIndex].state);
		if(sessionIndex < INDEX_CONVERTER_MAX_SESSIONS)
		{
			if (theSession[sessionIndex].state == E_INDEX_CONVERTER_STATE_ABORTING) {

				IndexConverterCloseExternalSessionsForced(sessionIndex);
				stat = IndexConverterDeleteMDFiles(theSession[sessionIndex].mdInfo.mdFileDirectory);
				IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED, stat,sessionIndex);
				stat = X_OK; /* don't want to handle errors if aborted */

			} else {

			switch (msg->type) {

			case E_INDEX_CONVERTER_MESSAGE_TYPE_START:
#ifdef XTVSER_PDL_VGV_SUPPORT	        				
                theSession[sessionhandle].reserved = XFALSE; /*reset here*/            
#endif
				IndexConverterInitSession(sessionIndex);
				IndexConverterControl(sessionIndex);
				break;

			case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE:
#ifdef XTVSER_PDL_VGV_SUPPORT
                if(theSession[sessionIndex].state == E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE)
                {
				    theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE;
#ifdef XTVSER_FEATURE_PMON_ON
				PMON_PERF_DWNLD_ECM_END(9999);
#endif
				    IndexConverterControl(sessionIndex);
                }
#else 				
				XDEBUG_ASSERT(theSession[sessionIndex].state == E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE);
				theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE;
#ifdef XTVSER_FEATURE_PMON_ON
				PMON_PERF_DWNLD_ECM_END(9999);
#endif
				IndexConverterControl(sessionIndex);
#endif
				break;

			case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY:
				
				XDEBUG_ASSERT(theSession[sessionIndex].state == E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE);
				theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_RECM2PECM_DONE;

#ifdef XTVSER_FEATURE_PMON_ON
				PMON_PERF_IMPORT_PARSE_ECM_DONE(0);
#endif
				IndexConverterControl(sessionIndex);
				break;

			case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED:
			case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_FAILED:
				stat = (XSTATUS)msg->payload2;
					XDEBUG_ASSERT(stat != X_OK); /* make sure there was an error status */
				XERR_OK_GO(stat);
				break;

			case E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT:

				/* if IC is waiting for a message wait for it, and then abort */
				if (theSession[sessionIndex].state != E_INDEX_CONVERTER_STATE_UNDEFINED) {
					theSession[sessionIndex].state = E_INDEX_CONVERTER_STATE_ABORTING;

				/* if IC finished working or never started abort right away */
				} else {

					stat = IndexConverterDeleteMDFiles(theSession[sessionIndex].mdInfo.mdFileDirectory);
						IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED, stat,sessionIndex);
						stat = X_OK; /* don't want to handle errors if aborted */
				}
				break;

			default:
				XDEBUG_ASSERT_ZERO("Index Converter message type undefined");
		}
		}		
		}
		else
		{
			XDEBUG_ASSERT_ZERO("Illegal Session Index !!!!");
		}
	}
	XDEBUG_EXIT_POINT;

	if (stat != X_OK) {
		if(sessionIndex < INDEX_CONVERTER_MAX_SESSIONS )
		{
		 IndexConverterHandleError(stat,sessionIndex);
		}
		else
		{
		  XDEBUG_LOW_REPORT_0(0u, "Illegal Session Index !!!!");	 
		}
	}

	XDEBUG_LOW_REPORT_3(0u, "After msg:%s, SessionIndex %d stat:%u", ICType2strMsgType(msg->type),sessionIndex,stat);
	IndexConverterDebug();

	return stat;
}

PUBFUNC XSTATUS IndexConverterDeleteMDFiles(XCHAR * dirPath) {

	XDEBUG_DEFINE_FUNC(IndexConverterDeleteMDFiles)

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;

	metaStat = MetaPdlDeleteFiles((META_FILE_DIR)dirPath);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	stat = X_OK; /* ignore stat since MDI returns error on non existing files */
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PKGFUNC void IndexConverterMain(void *dummy) {

	XDEBUG_DEFINE_FUNC(IndexConverterMain)

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;
	INDEX_CONVERTER_MESSAGE msg;

	/* Wait till the task queue is ready */
    while (IndexConverterTask == IC_X_NDS_OS_INVALID_TASK_HANDLE)
    {
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec ()/2);
	}

	while (XTRUE) {

		osStat = X_NDS_OS_Get_MessageEx(IndexConverterTask, (void*)&msg, sizeof(INDEX_CONVERTER_MESSAGE));
        stat = IndexConverterOsStatusToXstatus(osStat);
		XDEBUG_ASSERT(stat == X_OK);

        IndexConverterRecieveMessage(&msg);
	}
}

PRVFUNC XSTATUS IndexConverterInitOsResources(void) {

	XDEBUG_DEFINE_FUNC(IndexConverterInitOsResources)

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;
	unsigned long tempTaskHandle = IC_X_NDS_OS_INVALID_TASK_HANDLE;

	osStat =  X_NDS_OS_CreateProcess ("IndexConverter",
									IndexConverterMain,
									IC_TASK_PRIORITY,
									IC_TASK_STACK_SIZE,
									IC_TASK_QUEUE_LENGTH,
									sizeof(INDEX_CONVERTER_MESSAGE),
									&tempTaskHandle);
	stat = IndexConverterOsStatusToXstatus(osStat);
	XERR_OK_GO(stat);

	/* set task handle only if create process succeeded */
	IndexConverterTask = tempTaskHandle;

        // changed this.  not sure if this is repeatedly
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        if (IndexConverterSemaphore == XNULL)
	{
#endif
	osStat = X_NDS_OS_CreateSemaphore(&IndexConverterSemaphore, 1); /* 1=not locked */
    stat = IndexConverterOsStatusToXstatus(osStat);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        }
#endif
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS INDEX_CONVERTER_Term() {

	XDEBUG_DEFINE_FUNC(INDEX_CONVERTER_Term)
	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;

	XDEBUG_APIENTER_0(0u, "(void)");
#ifndef XTVSER_DISABLE_XTVFS
	xtvfsStat = XTVFS_CloseContext(xtvfsContext);
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);
#endif    

	//TBD kill task
	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PRVFUNC XSTATUS IndexConverterLogicStatusToXstatus(MDI_LOGIC_STATUS mdiLogicStat) {

	XSTATUS stat = X_OK;

       switch(mdiLogicStat) {

	   	case MDI_LOGIC_SUCCESS :
			stat = X_OK;
			break;
			
	   	case MDI_LOGIC_WRONG_EVENT :
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC_WRONG_EVENT;
			break;
			
		case MDI_LOGIC_WRONG_PACKET :
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC_WRONG_PACKET ;
			break;
			
		case MDI_LOGIC_WRONG_TIME :
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC_WRONG_TIME;
			break;
			
		case MDI_LOGIC_OUT_OF_ORDER  :
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC_OUT_OF_ORDER;
			break;
			
		case MDI_LOGIC_MISSING_EVENT  :
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC_MISSING_EVENT;
			break;
			
		case MDI_LOGIC_UNEXPECTED_EVENT :	
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC_UNEXPECTED_EVENT;
			break;			
		case MDI_LOGIC_INVALID_PARAM  :
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC_INVALID_PARAM;
			break;
			
		default:
			stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC;
			break;
       }

	return stat;
}

PRVFUNC XSTATUS IndexConverterMdiStatusToXstatus(META_STATUS mdiStat) {

	XDEBUG_DEFINE_FUNC(IndexConverterMdiStatusToXstatus)

	XSTATUS stat = X_OK;

	switch (mdiStat) {

		case META_IN_PROGRESS:
			stat = X_OK;
			break;

		case META_CP_CONVERTED:
			stat = X_OK;
			break;

		case META_FAIL_CP_NOT_FOUND: /* 25: CAMETA_PACKET_NOT_FOUND */
			stat = XSTATUS_IP_ERR_CA_CONTENT_ERROR;
			break;

		case META_FAIL_INVALID_PARAM: /*27 CAMETA_INVALID_PARAM  */
			stat = XSTATUS_IP_ERR_INTERNAL;
			break;

		case META_FAIL_NOT_ENOUGH_SPACE: /*28 CAMETA_NOT_ENOUGH_SPACE  */
			stat = XSTATUS_IP_ERR_INTERNAL;
			break;

		case META_FAIL_UNRECOG_REQ_TYPE: /* 29 CAMETA_UNRECOG_REQ_TYPE. */
			stat = XSTATUS_IP_ERR_INTERNAL;
			break;

		case META_FAIL_CONVERT_UNAVAIL: /* 31 CAMETA_CONVERT_UNAVAIL  */
			stat = XSTATUS_IP_ERR_SMARTCARD_ERROR;
			break;

		case META_FAIL_BAD_CP: /* 32 CAMETA_BAD_PACKET */
			stat = XSTATUS_IP_ERR_CA_CONTENT_ERROR;
			break;

		case META_FAIL_CP_UNCHANGED: /* 33 CAMETA_CP_UNCHANGED - */
			stat = XSTATUS_IP_ERR_CA_CONTENT_ERROR;
			break;

		case META_FAIL_INVALID_INPUT_FORMAT:/* CAMETA_RECM_NOT_FOUND */
			stat = XSTATUS_IP_ERR_INTERNAL; /* according to Grumbach. M. */
			break;

			
		default:

	if (mdiStat != META_SUCCESS) {
		stat = E_INDEX_CONVERTER_ERROR_MDI;
			} else {
				stat = X_OK;
			}
			break;
	}

	if (stat != X_OK) {
		XDEBUG_ERROR_4(0u, "Mdi error:(%d)%s stat:(%d)%s", mdiStat,
			mdiStat == META_FAIL_CP_NOT_FOUND ? "META_FAIL_CP_NOT_FOUND" :
			mdiStat == META_FAIL_INVALID_PARAM ? "META_FAIL_INVALID_PARAM" :
			mdiStat == META_FAIL_NOT_ENOUGH_SPACE ? "META_FAIL_NOT_ENOUGH_SPACE" :
			mdiStat == META_FAIL_UNRECOG_REQ_TYPE ? "META_FAIL_UNRECOG_REQ_TYPE" :
			mdiStat == META_FAIL_CONVERT_UNAVAIL ? "META_FAIL_CONVERT_UNAVAIL" :
			mdiStat == META_FAIL_BAD_CP ? "META_FAIL_BAD_CP" :
			mdiStat == META_FAIL_CP_UNCHANGED ? "META_FAIL_CP_UNCHANGED" :
			mdiStat == META_FAIL_INVALID_INPUT_FORMAT ? "META_FAIL_INVALID_INPUT_FORMAT" :
			"mdi stat unknown",
			stat,
			stat == XSTATUS_IP_ERR_CONTENT_NOT_FOUND ? "XSTATUS_IP_ERR_CONTENT_NOT_FOUND" :
			stat == XSTATUS_IP_ERR_INTERNAL ? "XSTATUS_IP_ERR_INTERNAL" :
			stat == XSTATUS_IP_ERR_SMARTCARD_ERROR ? "XSTATUS_IP_ERR_SMARTCARD_ERROR" :
			stat == XSTATUS_IP_ERR_CA_CONTENT_ERROR ? "XSTATUS_IP_ERR_CA_CONTENT_ERROR" :
			stat == E_INDEX_CONVERTER_ERROR_MDI ? "E_INDEX_CONVERTER_ERROR_MDI" :
			"ip stat unknown");
	}

	return stat;
}

PRVFUNC XSTATUS IndexConverterXtvfsStatusToXstatus(XTVFSSTATUS xtvfsStat) {

	XSTATUS stat = X_OK;

	if (xtvfsStat != XTVFS_SUCCEED) {
		stat = E_INDEX_CONVERTER_ERROR_XTVFS;
	}
	return stat;
}

PRVFUNC XSTATUS IndexConverterOsStatusToXstatus(int osStat) {

	XDEBUG_DEFINE_FUNC(IndexConverterOsStatusToXstatus)

	XSTATUS stat = X_OK;

	if (osStat != X_NDS_OS_STATUS_OK) {
		stat = E_INDEX_CONVERTER_ERROR_OS;
		XERR_OK_AB(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterLock(void) {

	XDEBUG_DEFINE_FUNC(IndexConverterLock)

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;

	osStat = X_NDS_OS_RequestSemaphore(IndexConverterSemaphore);
	stat = IndexConverterOsStatusToXstatus(osStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterUnLock(void) {

	XDEBUG_DEFINE_FUNC(IndexConverterUnLock)

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;

	osStat = X_NDS_OS_ReleaseSemaphore(IndexConverterSemaphore);
	stat = IndexConverterOsStatusToXstatus(osStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XBOOL IndexConverterIsClearContent(XUSHORT sessionIndex) {
	/* currently the clear is defined by the catalog prop isFecm valid, */
	/* it may come from the NFF in the future */
	return (theSession[sessionIndex].verifierInfo.isFecmValid == XTRUE) ? XFALSE : XTRUE ;
}

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)

PKGFUNC char* ICType2strState(INDEX_CONVERTER_STATE state)
{

	XDEBUG_DEFINE_FUNC(ICType2strState)

	switch (state) {

		case E_INDEX_CONVERTER_STATE_UNDEFINED: return "E_INDEX_CONVERTER_STATE_UNDEFINED";
		case E_INDEX_CONVERTER_STATE_START: return "E_INDEX_CONVERTER_STATE_START";
		case E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE: return "E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE";
		case E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE: return "E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE";
		case E_INDEX_CONVERTER_STATE_INDEX_LOOP_START: return "E_INDEX_CONVERTER_STATE_INDEX_LOOP_START";
		case E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE: return "E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE";
		case E_INDEX_CONVERTER_STATE_RECM2PECM_DONE: return "E_INDEX_CONVERTER_STATE_RECM2PECM_DONE";
		case E_INDEX_CONVERTER_STATE_INDEX_LOOP_END: return "E_INDEX_CONVERTER_STATE_INDEX_LOOP_END";
		case E_INDEX_CONVERTER_STATE_END: return "E_INDEX_CONVERTER_STATE_END";
        case E_INDEX_CONVERTER_STATE_ENDED: return "E_INDEX_CONVERTER_STATE_ENDED";
		case E_INDEX_CONVERTER_STATE_ABORTING: return "E_INDEX_CONVERTER_STATE_ABORTING";

		default:
			XDEBUG_ERROR_1(0u, "unknown state:%d", state);
			XDEBUG_ASSERT_ZERO("INDEX_CONVERTER_STATE unknown");
			break;
	}
	return "unknown";
}

PKGFUNC char* ICType2strMsgType(INDEX_CONVERTER_MESSAGE_TYPE msgType)
{

XDEBUG_DEFINE_FUNC(ICType2strMsgType)

	switch (msgType) {

		case E_INDEX_CONVERTER_MESSAGE_TYPE_START: return "E_INDEX_CONVERTER_MESSAGE_TYPE_START";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE: return "E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED: return "E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY: return "E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT: return "E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_FAILED: return "E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_FAILED";

		default:
			XDEBUG_ERROR_1(0u, "unknown msgType:%d", msgType);
			XDEBUG_ASSERT_ZERO("INDEX_CONVERTER_MESSAGE_TYPE unknown");
			break;
	}
	return "unknown";
}

/*===========================================================================*/
PUBFUNC char* ICType2strCBEvent(INDEX_CONVERTER_CALLBACK_EVENT event)
{

XDEBUG_DEFINE_FUNC(ICType2strCBEvent)

	switch (event) {

		case E_INDEX_CONVERTER_CALLBACK_EVENT_DONE: return "E_INDEX_CONVERTER_CALLBACK_EVENT_DONE";
		case E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED: return "E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED";
		case E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR: return "E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR";

		default:
			XDEBUG_ERROR_1(0u, "unknown CB event:%d", event);
			XDEBUG_ASSERT_ZERO("INDEX_CONVERTER_CALLBACK_EVENT unknown");
			break;
	}
	return "unknown";
}

#endif


PRVFUNC XUSHORT ICSearchForHandle(INDEX_CONVERTER_SESSION_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(ICSearchForHandle)

	XUSHORT i;

	for (i = 0; i < INDEX_CONVERTER_MAX_SESSIONS; i++)
	{
		if ( theSession[i].IC_SessionHandle == handle)
		{
				return(i);
		}
	}

	XDEBUG_ASSERT_ZERO("handle does not exists");
	
	return INDEX_CONVERTER_MAX_SESSIONS;

}

PRVFUNC XUSHORT ICAllocateSession(void)
{
	XDEBUG_DEFINE_FUNC(ICAllocateSession)  
	XUSHORT i;

	for (i = 0; i < INDEX_CONVERTER_MAX_SESSIONS; i++)
	{
		if ( theSession[i].IC_SessionHandle == INDEX_CONVERTER_HANDLE_ILLEGAL)
		{
			theSession[i].IC_SessionHandle = i ;
			theSession[i].sessionActive = XTRUE;
			return(i);
		}
	}
	return(INDEX_CONVERTER_MAX_SESSIONS);
	
}


