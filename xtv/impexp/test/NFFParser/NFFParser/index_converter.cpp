#include "stdafx.h"

#include "index_converter_common.h"
#include "index_converter.h"
#include "index_parser.h"
#include "pmt_parser.h"
#include "mdi_logic.h"
#include "meta_pdl.h"
#include "impexp_verifier.h"
#include "xtvfsapi.h"
#include "xporting.h"
#include <string.h> /* for memcpy */

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_INDEX_CONVERTER_FILE_ID, "INDEX_CONVERTER");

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

PRVFUNC char* ICType2strState(INDEX_CONVERTER_STATE state)
{

	XDEBUG_DEFINE_FUNC_INFO("ICType2strState");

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
		case E_INDEX_CONVERTER_STATE_ABORTING: return "E_INDEX_CONVERTER_STATE_ABORTING";

		default:
			XDEBUG_ERR1_1("unknown state:%d", state);
			XDEBUG_ASSERT_ZERO("INDEX_CONVERTER_STATE unknown");
			break;
	}
	return "unknown";
}

PKGFUNC char* ICType2strMsgType(INDEX_CONVERTER_MESSAGE_TYPE msgType)
{

XDEBUG_DEFINE_FUNC_INFO("ICType2strMsgType");

	switch (msgType) {

		case E_INDEX_CONVERTER_MESSAGE_TYPE_START: return "E_INDEX_CONVERTER_MESSAGE_TYPE_START";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE: return "E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED: return "E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY: return "E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT: return "E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT";
		case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_FAILED: return "E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_FAILED";

		default:
			XDEBUG_ERR1_1("unknown msgType:%d", msgType);
			XDEBUG_ASSERT_ZERO("INDEX_CONVERTER_MESSAGE_TYPE unknown");
			break;
	}
	return "unknown";
}

PUBFUNC char* ICType2strCBEvent(INDEX_CONVERTER_CALLBACK_EVENT event)
{

XDEBUG_DEFINE_FUNC_INFO("ICType2strCBEvent");

	switch (event) {

		case E_INDEX_CONVERTER_CALLBACK_EVENT_DONE: return "E_INDEX_CONVERTER_CALLBACK_EVENT_DONE";
		case E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED: return "E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED";
		case E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR: return "E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR";

		default:
			XDEBUG_ERR1_1("unknown CB event:%d", event);
			XDEBUG_ASSERT_ZERO("INDEX_CONVERTER_CALLBACK_EVENT unknown");
			break;
	}
	return "unknown";
}

#define INDEX_CONVERTER_IS_WAIT_STATE(state) (( \
	(state)==E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE) || \
	((state)==E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE))


#define INDEX_CONVERTER_BUFFER_SIZE (64*1024)
#define INDEX_CONVERTER_MAX_ECMS (10)

#define INDEX_CONVERTER_FIXED_DATA_MAX_LENGTH (1024)

/* bit manipulation macros */
#define IC_BIT_IS_SET(mask,n) (((mask)>>(n)) & 1U)
#define IC_BIT_SET(mask,n) ((mask) |= (1U<<(n)))
#define IC_BIT_CLEAR(mask,n) ((mask) &= (~(1U<<(n))))
#define IC_BIT_CLEAR_ALL(mask) ((mask) ^= (mask))

/* tasks defines */
#define IC_TASK_PRIORITY			X_NDS_OS_PRIORITY_81
#define IC_TASK_STACK_SIZE			8000
#define IC_TASK_QUEUE_LENGTH		100
#define IC_X_NDS_OS_INVALID_TASK_HANDLE (0) /* this should be in the os glue */

/* these defines are from ISO/IEC 138-1: 2000 (E), Table 2-29, Stream type assignment */
#define IC_STREAM_TYPE_ITU_U_REC_H_262 (0x02)
#define IC_STREAM_TYPE_ISO_IEC_11172_AUDIO (0x03)
#define IC_STREAM_TYPE_ISO_IEC_13818_3_AUDIO (0x04)
#define IC_STREAM_TYPE_ISO_IEC_13818_7_AUDIO_WITH_ADTS_TRANSPORT_SYNTAX (0x0F)
#define IC_STREAM_TYPE_DVB_AVC_HD_REF_SVC (0x1B)

#define IC_IS_VIDEO_STREAM_TYPE(type) ( ((type)==IC_STREAM_TYPE_ITU_U_REC_H_262) || \
										((type)==IC_STREAM_TYPE_DVB_AVC_HD_REF_SVC) )

#define INDEX_CONVERTER_ILLEGAL_PID (0xFFFF)

typedef struct _INDEX_CONVERTER_ES_PIDS {
	XUSHORT esPid;
	XUSHORT ecmPid;
} INDEX_CONVERTER_ES_PIDS;

typedef struct _INDEX_CONVERTER_PIDS {
	XUSHORT uniqueEcmPids[INDEX_CONVERTER_MAX_ECMS];
	int uniqueEcmPidsLength;
    INDEX_CONVERTER_ES_PIDS esPids[INDEX_CONVERTER_MAX_ECMS];
	int esPidsLength;
} INDEX_CONVERTER_PIDS;

typedef enum _IC_INIT_BIT {
	IC_INIT_BIT_FS,
	IC_INIT_BIT_MDI,
	IC_INIT_BIT_MDI_LOGIC,
	IC_INIT_BIT_CA_COMPONENTS,
	IC_INIT_BIT_VERIFIER,
	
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
	XULONG currentIndex;
	INDEX_PARSER_INDEX oneIndex;
	XUCHAR vpmtBuff[INDEX_PARSER_PMT_MAX_LENGTH];
	XUSHORT vpmtLength;
	XUCHAR wrapRecmBuff[INDEX_PARSER_XECM_MAX_LENGTH];
	XUSHORT wrapRecmLength;
	META_PDL_PECM_DATA pecmData;
	xtvfsFile fileHandle;
	INDEX_PARSER_CONTEXT parserContext;
	char buff[INDEX_CONVERTER_BUFFER_SIZE];
	MDI_LOGIC_CONTEXT mdiLogicContext;
	META_CONTEXT mdiContext;
	XBOOL indexTypesIsFirst[META_PDL_EVENT_TYPE_LAST];
	IMPEXP_VER_SESSION_ID impexpVerSession;
	PMT_PARSER_PMT lastPmt;
	INDEX_CONVERTER_PIDS pids;
	XULONG initBits;
    
} INDEX_CONVERTER_SESSION;

INDEX_CONVERTER_SESSION theSession;
int xtvfsContext;
static XBOOL IndexConverterIsInitialized = XFALSE;
static unsigned long IndexConverterTask = IC_X_NDS_OS_INVALID_TASK_HANDLE;
static void *IndexConverterSemaphore;

PRVFUNC XSTATUS IndexConverterControl(void);
PRVFUNC void IndexConverterDebug(void);
PRVFUNC XSTATUS IndexConverterInitFile(void);
PRVFUNC XSTATUS IndexConverterInitParserContext(void);
PRVFUNC XSTATUS IndexConverterCloseFile(void);
PRVFUNC XSTATUS IndexConverterResetFile(void);
PRVFUNC XSTATUS IndexConverterReadOneBuffer(void);
PRVFUNC XSTATUS IndexConverterParseHeader(INDEX_PARSER_HEADER *header);
PRVFUNC XSTATUS IndexConverterParseIndex(INDEX_PARSER_INDEX *index);
PRVFUNC XSTATUS IndexConverterInitMdiLogic(void);
PRVFUNC XSTATUS IndexConverterCloseMdiLogic(void);
PRVFUNC XSTATUS IndexConverterCheckMdiLogic(META_PDL_EVENT *metaEvent);
PRVFUNC void IndexConverterConvertIndexPayload(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *index);
PRVFUNC void IndexConverterConvertIndex(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *index);
PRVFUNC META_PDL_EVENT_TYPE IndexConverterConvertIndexType(INDEX_PARSER_IE_TYPE parserType);
PRVFUNC void IndexConverterInitMetaEvent(META_PDL_EVENT *metaEvent);
PRVFUNC XSTATUS IndexConverterHandleHeader(void);
PRVFUNC XSTATUS IndexConverterHandleFirstPmt(void);
PRVFUNC void IndexConverterGetEcmPidFromDescriptorLoop(PMT_PARSER_DESCRIPTOR *descriptorLoop,
                                                       int descriptorCount,
													   XUSHORT *ecmPid);
PRVFUNC void IndexConverterInitSession(void);
PRVFUNC XSTATUS IndexConverterInitMdi(void);
PRVFUNC XSTATUS IndexConverterPushToMdi(META_PDL_EVENT *metaEvent);
PRVFUNC XSTATUS IndexConverterCloseMdi(void);
PRVFUNC XSTATUS IndexConverterGetEncodingTypeEvent(META_PDL_EVENT* metaEvent, XUCHAR streamType, XUSHORT esPid);
PRVFUNC XSTATUS IndexConverterInitVerifier(void);
PRVFUNC void IndexConverterImpexpVerCb (IMPEXP_VER_SESSION_ID   session_id,
                                            const IMPEXP_VERIFIER_PECM_DATA*  pecm_data,
                                            void*                   client_info,
                                            XSTATUS                 status);
PRVFUNC XSTATUS IndexConverterCloseVerifier(void);
PRVFUNC XSTATUS IndexConverterHandleFixedData(void);
PRVFUNC XSTATUS IndexConverterHandleXecm(void);
PRVFUNC XSTATUS IndexConverterPmt2Vpmt(void);
PRVFUNC XSTATUS IndexConverterInitOsResources(void);
PRVFUNC XSTATUS IndexConverterLogicStatusToXstatus(MDI_LOGIC_STATUS mdiLogicStat);
PRVFUNC XSTATUS IndexConverterMdiStatusToXstatus(META_STATUS mdiStat);
PRVFUNC XSTATUS IndexConverterXtvfsStatusToXstatus(XTVFSSTATUS xtvfsStat);
PRVFUNC XSTATUS IndexConverterOsStatusToXstatus(int osStat);
PRVFUNC void IndexConverterInformAndClose(INDEX_CONVERTER_CALLBACK_EVENT event, XSTATUS eventStat);
PRVFUNC XSTATUS IndexConverterLock(void);
PRVFUNC XSTATUS IndexConverterUnLock(void);
PRVFUNC XBOOL IndexConverterIsClearContent(void);
PRVFUNC XSTATUS IndexConverterHandleEncodingType(void);
PRVFUNC XSTATUS IndexConverterHandleRemoveCaComponents(void);
PRVFUNC XSTATUS IndexConverterHandleAddCaComponents(void);
PRVFUNC XSTATUS IndexConverterDeleteMDFiles(void);
PRVFUNC XSTATUS IndexConverterCloseExternalSessions(void);
PRVFUNC void IndexConverterCloseExternalSessionsForced(void);
PRVFUNC XSTATUS IndexConverterWrapRecm(void);
PRVFUNC void IndexConverterHandleError(XSTATUS errorStat);
PRVFUNC void MEM2STR_Convert(XUCHAR* inBuff, int inBuffSize, XUCHAR* outBuff, int* outBuffSize, char delimiter);

PUBFUNC XSTATUS INDEX_CONVERTER_Abort() {

	XDEBUG_DEFINE_FUNC_INFO("INDEX_CONVERTER_Abort");
	
	XSTATUS stat = X_OK;

	INDEX_CONVERTER_MESSAGE msg;
	msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT;
	stat = IndexConverterSendMessage(&msg);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS INDEX_CONVERTER_Convert(INDEX_CONVERTER_FS_INFO fsInfo,
										INDEX_CONVERTER_VERIFIER_INFO verifierInfo,
										INDEX_CONVERTER_MD_INFO mdInfo,
										INDEX_CONVERTER_CALLBACK callback,
										void* tag)
{
	XDEBUG_DEFINE_FUNC_INFO("INDEX_CONVERTER_Convert");

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	
	if (IndexConverterIsInitialized == XFALSE) {
		stat = E_INDEX_CONVERTER_ERROR_MODULE_UNINIT;
		XERR_OK_AB(stat);
	}

	stat = lockStat = IndexConverterLock();
	XERR_OK_AB(lockStat);

	theSession.fsInfo = fsInfo;
	theSession.mdInfo = mdInfo;
	theSession.callback = callback;
	if (callback == XNULL) {
		XDEBUG_WARN1_0("No callback was defined");
	}
	theSession.tag = tag;
	theSession.verifierInfo = verifierInfo;
	
	INDEX_CONVERTER_MESSAGE msg;
	msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_START;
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
		XDEBUG_ERR1_1("Failed. stat:0x%x",stat);
	}
	return stat;
}

PRVFUNC void IndexConverterInitSession() {
	
	int i = 0;
	
	IC_BIT_CLEAR_ALL(theSession.initBits);
	theSession.currentIndex = 0;
	theSession.numIndices = 0;
	theSession.state = E_INDEX_CONVERTER_STATE_START;

	for (i=0; i<META_PDL_EVENT_TYPE_LAST; i++) {
		theSession.indexTypesIsFirst[i] = XTRUE;
	}
}
	

PRVFUNC void IndexConverterDebug() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterDebug");

	XDEBUG_TRACE1_5("state:%s, initBits:0x%x, initialized:%d, curr. idx:%u, tot. idx:%u",
		ICType2strState(theSession.state), theSession.initBits, IndexConverterIsInitialized,
		theSession.currentIndex, theSession.numIndices);
}

PRVFUNC XSTATUS IndexConverterControl() {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterControl");
	
	XSTATUS stat = X_OK;
	META_PDL_EVENT metaEvent;
	int isP;
	int isB;
	int isVideo;
	int isPcr;

	while ((theSession.state != E_INDEX_CONVERTER_STATE_UNDEFINED) &&
		(!(INDEX_CONVERTER_IS_WAIT_STATE(theSession.state)) ) )	
	{

		switch (theSession.state) {

            case E_INDEX_CONVERTER_STATE_START:
				
				stat = IndexConverterInitFile();
				XERR_OK_GO(stat);

				stat = IndexConverterInitParserContext();
				XERR_OK_GO(stat);

				stat = IndexConverterInitMdi();
				XERR_OK_GO(stat);

				stat = IndexConverterInitMdiLogic();
				XERR_OK_GO(stat);
                			
				stat = IndexConverterInitVerifier();
                XERR_OK_GO(stat);				
				theSession.state = E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE;

                break;

			case E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE:

				/* first parse PMT in order to send the MDI the CA components */
				stat = IndexConverterHandleFirstPmt();
				XERR_OK_GO(stat);

				/* Reset file and parser because Pmt search might have move along the file */
				stat = IndexConverterResetFile();
				XERR_OK_GO(stat);

				stat = IndexConverterInitParserContext();
				XERR_OK_GO(stat);

				stat = IndexConverterHandleFixedData();
				XERR_OK_GO(stat);

				stat = IndexConverterHandleHeader();
				XERR_OK_GO(stat);

				theSession.state = E_INDEX_CONVERTER_STATE_INDEX_LOOP_START;
                break;

            case E_INDEX_CONVERTER_STATE_INDEX_LOOP_START:

				stat = IndexConverterParseIndex(&(theSession.oneIndex));
				XERR_OK_GO(stat);

				if (theSession.oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_PMT) {
                    stat = IndexConverterPmt2Vpmt();
					XERR_OK_GO(stat);
				}

				if (theSession.oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_XECM) {
					stat = IndexConverterHandleXecm();
					XERR_OK_GO(stat);
					theSession.state = E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE;
				} else {
					theSession.state = E_INDEX_CONVERTER_STATE_RECM2PECM_DONE;			
				}
				break;
			
			case E_INDEX_CONVERTER_STATE_RECM2PECM_DONE:

                isPcr = (theSession.oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_PCR);
				isVideo = (theSession.oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_VIDEO);
				if (isVideo) {
					isP = (theSession.oneIndex.iePayload.video.type) & (0x20);
					isB = (theSession.oneIndex.iePayload.video.type) & (0x10);
				}
				
				if ((isPcr) || (((isVideo && (isP || isB)))))
				{
					;
				}
				else
				{
				    IndexConverterConvertIndex(&metaEvent, &(theSession.oneIndex));
		
                    stat = IndexConverterCheckMdiLogic(&metaEvent);
				    XERR_OK_GO(stat); /* if check failed, goto error */

					stat = IndexConverterPushToMdi(&metaEvent);
					XERR_OK_GO(stat);
                }
				theSession.state = E_INDEX_CONVERTER_STATE_INDEX_LOOP_END;
				break;

			case E_INDEX_CONVERTER_STATE_INDEX_LOOP_END:

				(theSession.currentIndex)++;
			
				if (theSession.currentIndex < theSession.numIndices) {
					theSession.state = E_INDEX_CONVERTER_STATE_INDEX_LOOP_START;
				} else {
					theSession.state = E_INDEX_CONVERTER_STATE_END;
				}
				break;
			
			case E_INDEX_CONVERTER_STATE_END:

				stat = IndexConverterCloseExternalSessions();
				XERR_OK_GO(stat);

				IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_DONE, X_OK);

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
        IndexConverterHandleError(stat);				
	}

	return stat;
}

/* disregard errors during the stop operation */
PRVFUNC void IndexConverterHandleError(XSTATUS errorStat) {

	XSTATUS stat = X_OK;

	IndexConverterCloseExternalSessionsForced();
	stat = IndexConverterDeleteMDFiles();
	IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR, errorStat);
}

PRVFUNC void IndexConverterCloseExternalSessionsForced() {

 	XDEBUG_DEFINE_FUNC_INFO("IndexConverterCloseExternalSessionsForced");
	
 	XSTATUS stat = X_OK;
    
	/* close all session and don't check for error statuses */
    if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_VERIFIER)) {
		stat = IndexConverterCloseVerifier();
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_VERIFIER);
	}

	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_MDI_LOGIC)) {
		stat = IndexConverterCloseMdiLogic();
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_MDI_LOGIC);
	}
                
	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_CA_COMPONENTS)) {
		stat = IndexConverterHandleRemoveCaComponents();
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_CA_COMPONENTS);
	}

	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_MDI)) {
		stat = IndexConverterCloseMdi();
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_MDI);
	}

	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_FS)) {
		stat = IndexConverterCloseFile();
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_FS);
	}
}

PRVFUNC XSTATUS IndexConverterCloseExternalSessions() {

 	XDEBUG_DEFINE_FUNC_INFO("IndexConverterCloseExternalSessions");
	
	XSTATUS stat = X_OK;
  
    if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_VERIFIER)) {
        stat = IndexConverterCloseVerifier();
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_VERIFIER);
	}

	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_MDI_LOGIC)) {
		stat = IndexConverterCloseMdiLogic();
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_MDI_LOGIC);
	}
                
	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_CA_COMPONENTS)) {
		stat = IndexConverterHandleRemoveCaComponents();
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_CA_COMPONENTS);
	}
                
	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_MDI)) {
		stat = IndexConverterCloseMdi();
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_MDI);
	}

	if (IC_BIT_IS_SET(theSession.initBits, IC_INIT_BIT_FS)) {
		stat = IndexConverterCloseFile();
		XERR_OK_GO(stat);
		IC_BIT_CLEAR(theSession.initBits, IC_INIT_BIT_FS);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterPmt2Vpmt() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterPmt2Vpmt");

	XSTATUS stat = X_OK;

	XCDATA pmt;
	XDATA vpmt;
    
	pmt.data = theSession.oneIndex.iePayload.pmt.pmtDataByte;
	pmt.length = theSession.oneIndex.ieLength;

	vpmt.data = theSession.vpmtBuff;
	vpmt.length = INDEX_PARSER_PMT_MAX_LENGTH;

	stat = XMW_CreateVirtualPMT (&pmt, &vpmt);
	XERR_OK_GO(stat);

	theSession.vpmtLength = vpmt.length;

	XDEBUG_TRACE1_0("PMT");
	MEM2STR_PrintBuffer((XUCHAR*)pmt.data, pmt.length);

	XDEBUG_TRACE1_0("VPMT");
	MEM2STR_PrintBuffer(vpmt.data, vpmt.length);

	XDEBUG_EXIT_POINT;
	return stat;
}

/* this functions takes the Recm from the NFF, truncates the header, and adds a header
needed by the verifier */
PRVFUNC XSTATUS IndexConverterWrapRecm() {
    
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterWrapRecm");

	XSTATUS stat = X_OK;
	XUCHAR* origRecm;
	XUCHAR* destRecm;
	XBOOL isExtraZero = XTRUE;

	origRecm = theSession.oneIndex.iePayload.xecm.xecmDataByte;
	destRecm = theSession.wrapRecmBuff;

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
	 theSession.wrapRecmLength = 19;

	 
	XDEBUG_TRACE1_0("RECM");
	MEM2STR_PrintBuffer(origRecm, theSession.oneIndex.iePayload.xecm.xecmDataLength);

	XDEBUG_TRACE1_0("Wrapped RECM");
	MEM2STR_PrintBuffer(destRecm, theSession.wrapRecmLength);

	 return stat;
}

PRVFUNC XSTATUS IndexConverterHandleXecm() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterHandleXecm");

	XSTATUS stat = X_OK;
	IMPEXP_VERIFIER_RECM_DATA recmData;
	META_PDL_POL_VAL polarity;

	recmData.request_id = theSession.currentIndex;
	recmData.ecm_pid = theSession.oneIndex.iePid;
	XI64Set(&(recmData.packet_number),&(theSession.oneIndex.ieTransportRef));
	
	stat = IndexConverterWrapRecm();
	XERR_OK_GO(stat);
	
	recmData.recm_data.data = theSession.wrapRecmBuff;
	recmData.recm_data.length = theSession.wrapRecmLength;

	polarity = (META_PDL_POL_VAL)theSession.oneIndex.iePayload.xecm.xecmPolarity;
	switch (polarity) {
		case META_PDL_POL_VAL_CLEAR:
			recmData.ecm_polarity = IMPEXP_VER_EVEN; /*should be undefined!*/
			break;
		case META_PDL_POL_VAL_ODD:
			recmData.ecm_polarity = IMPEXP_VER_ODD;
			break;
		case META_PDL_POL_VAL_EVEN:
			recmData.ecm_polarity = IMPEXP_VER_EVEN;
			break;
		default:
			XDEBUG_ASSERT_ZERO("Polarity value not supported");
	}

	stat = IMPEXP_VERIFIER_RECM_2_PECM(theSession.impexpVerSession, &recmData);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterHandleFixedData() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterHandleFixedData");

	XSTATUS stat = X_OK;
	
	META_PDL_EVENT metaEvent;
	
	/* send MDI the fixed data event */
	IndexConverterInitMetaEvent(&metaEvent);
	metaEvent.type = META_PDL_EVENT_TYPE_FIXED_DATA;

	stat = IMPEXP_VERIFIER_RecordGetFixedData(theSession.impexpVerSession,
                                              theSession.verifierInfo.xconnection,
                                              (XUCHAR*)metaEvent.data.fixedData.payload,
											  &(metaEvent.data.fixedData.payloadLength));
	XERR_OK_GO(stat);

	stat = IndexConverterPushToMdi(&metaEvent);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterCloseVerifier() {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterCloseVerifier");

	XSTATUS stat = X_OK;
	
	stat = IMPEXP_VERIFIER_ReleaseSession(theSession.impexpVerSession);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void IndexConverterImpexpVerCb (IMPEXP_VER_SESSION_ID   session_id,
                                            const IMPEXP_VERIFIER_PECM_DATA*  pecm_data,
                                            void*                   client_info,
                                            XSTATUS                 status)

{
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterImpexpVerCb");

	XSTATUS stat = X_OK;
	INDEX_CONVERTER_MESSAGE msg;

	XDEBUG_ASSERT(session_id == theSession.impexpVerSession);
	XDEBUG_ASSERT(pecm_data->request_id == theSession.currentIndex);
	
	memcpy(theSession.pecmData.payload, pecm_data->control_packet, pecm_data->control_packet_length);
	theSession.pecmData.payloadLength = pecm_data->control_packet_length;

	XDEBUG_TRACE1_0("PECM");
	MEM2STR_PrintBuffer((XUCHAR*)theSession.pecmData.payload, theSession.pecmData.payloadLength);

	memcpy(theSession.pecmData.indexInfo, pecm_data->index_info, pecm_data->index_info_length);
	theSession.pecmData.indexInfoLength = pecm_data->index_info_length;

	memcpy(theSession.pecmData.tag, pecm_data->tag, pecm_data->tag_length);
	theSession.pecmData.tagLength = pecm_data->tag_length;

	msg.type = E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY;
	msg.payload1 = (XULONG)status;
    stat = IndexConverterSendMessage(&msg);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
}

PRVFUNC XSTATUS IndexConverterInitVerifier() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterInitVerifier");

	XSTATUS stat = X_OK;
	SESSION_DATA_CONFIG config;

	config.purchase_data.data = theSession.verifierInfo.fecm;
	config.purchase_data.length = theSession.verifierInfo.fecmLength;
	config.asset_id.data = theSession.verifierInfo.assetId;
	config.asset_id.length = theSession.verifierInfo.assetIdLength;
	config.is_clear = IndexConverterIsClearContent();
	config.url_and_port = (XCHAR*)theSession.verifierInfo.url;
	
    stat = IMPEXP_VERIFIER_StartNewSession(config,
										   &(theSession.impexpVerSession),
										   theSession.verifierInfo.xconnection,
										   IndexConverterImpexpVerCb,
                                           XNULL);
	XERR_OK_GO(stat);

	IC_BIT_SET(theSession.initBits, IC_INIT_BIT_VERIFIER);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterPushToMdi(META_PDL_EVENT *metaEvent)
{
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterPushToMdi");

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;
    
	XDEBUG_ASSERT(metaEvent->type < META_PDL_EVENT_TYPE_LAST);
	
	metaStat = MetaPdlStoreEventData(theSession.mdiContext,
								  theSession.indexTypesIsFirst[metaEvent->type],
								  metaEvent);
    stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	/* mark this event type as not first */
	theSession.indexTypesIsFirst[metaEvent->type] = XFALSE;

	XDEBUG_EXIT_POINT;
	return stat;

}

PRVFUNC XSTATUS IndexConverterInitMdi() {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterInitMdi");

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;
    
	/* this line give a warning. Mdi API requires that a pointer is casted to a long */
	metaStat = MetaPdlOpenSession((META_FILE_DIR)theSession.mdInfo.mdFileDirectory , &(theSession.mdiContext));
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	IC_BIT_SET(theSession.initBits, IC_INIT_BIT_MDI);

	XDEBUG_EXIT_POINT;
	return stat;
}


PRVFUNC XSTATUS IndexConverterCloseMdi() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterCloseMdi");

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;
    
	metaStat = MetaPdlCloseSession(theSession.mdiContext);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterReadOneBuffer() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterReadOneBuffer");

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	int bytesRead = 0;

	xtvfsStat = XTVFS_ReadEx(		
				theSession.fileHandle,
				(char*)theSession.buff,	
				INDEX_CONVERTER_BUFFER_SIZE,
				&bytesRead
				);
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	XDEBUG_ASSERT(bytesRead >= 0);
	theSession.parserContext.gen.buffSize = (XULONG)bytesRead;
	theSession.parserContext.gen.offset = 0;

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterInitParserContext() {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterInitParserContext");

	XSTATUS stat = X_OK;
	
	theSession.parserContext.gen.buff = theSession.buff;
	theSession.parserContext.gen.offset = 0;
	theSession.parserContext.gen.partialNumBytes = 0;
	theSession.parserContext.gen.buffSize = 0;
	theSession.parserContext.state = INDEX_PARSER_STATE_START;

	return stat;
}
PRVFUNC XSTATUS IndexConverterInitFile() {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterInitFile");
	
	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	XI64 dummy;

	xtvfsStat = XTVFS_OpenEx(						
				(char*)theSession.fsInfo.indexFilePath,
				XFS_MODE_READ,
				&dummy,
				&(theSession.fileHandle),
				xtvfsContext
				);
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	IC_BIT_SET(theSession.initBits, IC_INIT_BIT_FS);

	XDEBUG_EXIT_POINT;
	return stat;
}
	
PRVFUNC XSTATUS IndexConverterCloseFile() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterCloseFile");

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;

	xtvfsStat = XTVFS_Close(theSession.fileHandle);	
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterResetFile() {

	XDEBUG_DEFINE_FUNC_INFO ("IndexConverterResetFile");

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	XI64 offset;
	XI64 newOffset;

	XI64SetLong(&offset,0,0);

	xtvfsStat = XTVFS_Seek(
				theSession.fileHandle,
				&offset,
				XFS_SEEK_MODE_SET,
				&newOffset);
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	XDEBUG_ASSERT(XI64Equal0(&newOffset));

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void IndexConverterInformAndClose(INDEX_CONVERTER_CALLBACK_EVENT event, XSTATUS eventStat) {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterInformAndClose");

	XDEBUG_TRACE1_2("event:%s status:0x%x",ICType2strCBEvent(event), eventStat);
	IndexConverterDebug();
	
	if (theSession.callback != XNULL) {
		theSession.callback(theSession.tag, event, eventStat);
	} else {
		XDEBUG_WARN1_0("No callback was defined");
	}

	/* clear the session */
	theSession.state  = E_INDEX_CONVERTER_STATE_UNDEFINED;
	
}

PRVFUNC XSTATUS IndexConverterParseHeader(INDEX_PARSER_HEADER *header) {
 
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterParseHeader");

	XSTATUS stat = X_OK;
	
	do {
		stat = INDEX_PARSER_GetHeader(header, &(theSession.parserContext));
		
		if (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF) {
			stat = IndexConverterReadOneBuffer();
			XERR_OK_GO(stat);
		}
		XERR_OK_GO(stat);

	} while (INDEX_PARSER_STATE_IS_PARTIAL(theSession.parserContext.state));

	theSession.parserContext.gen.partialNumBytes = 0;
	
	XDEBUG_EXIT_POINT;
	return stat;
}

/* this should move to a utils file */
#define MEM2STR_ONE_LETTER(c) (c<10 ? c+48 : c+55)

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


PKGFUNC void MEM2STR_PrintBuffer(XUCHAR* inBuff, int inBuffSize) {

#ifdef DEBUG
	XDEBUG_DEFINE_FUNC_INFO("MEM2STR_PrintBuffer");

	XUCHAR buff[(3*MEM2STR_BATCH_SIZE)+1];
	int i = 0;
	int outBuffSize;
	int tailSize;

	for (i=0; i<(inBuffSize / MEM2STR_BATCH_SIZE)+1; i++) {
		
		tailSize = (i<(inBuffSize / MEM2STR_BATCH_SIZE)) ? MEM2STR_BATCH_SIZE :
				(inBuffSize % MEM2STR_BATCH_SIZE);

		MEM2STR_Convert(inBuff+(i*MEM2STR_BATCH_SIZE),
			tailSize, (XUCHAR*)buff, &outBuffSize, '-');

		XDEBUG_TRACE1_1("%s\n", buff);
	}

#endif /* DEBUG */
}

PRVFUNC void IndexConverterPrintIndex(INDEX_PARSER_INDEX *index) {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterPrintIndex");

#ifdef DEBUG
	if (
/*		(index->ieType == E_INDEX_PARSER_IE_TYPE_TIMEMARKER) || */
		(index->ieType == E_INDEX_PARSER_IE_TYPE_PMT) ||
		(index->ieType == E_INDEX_PARSER_IE_TYPE_XECM) ||
/*		(index->ieType == E_INDEX_PARSER_IE_TYPE_PCR) || */
/*		(index->ieType == E_INDEX_PARSER_IE_TYPE_TIMECODE) || */
/*		(index->ieType == E_INDEX_PARSER_IE_TYPE_VIDEO) || */
/*		(index->ieType == E_INDEX_PARSER_IE_TYPE_SP) || */
	   0) {
           
          XDEBUG_TRACE1_4("Type:%s, ieTime:%u, iePid:%u, ieLength:%u", IPType2strType(index->ieType),
              	index->ieTime, index->iePid, index->ieLength);
		  XDEBUG_TRACE1_3("Packet:%s, High:%u, Low:%u", XI64ToChar(&(index->ieTransportRef)), 
			  index->refHigh, index->refLow);

		  MEM2STR_PrintBuffer((XUCHAR*)&(index->iePayload), index->ieLength);
	   }
#endif /* DEBUG */
}

PRVFUNC XSTATUS IndexConverterParseIndex(INDEX_PARSER_INDEX *index) {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterParseIndex");
 
	XSTATUS stat = X_OK;
	
	do {
		stat = INDEX_PARSER_GetNextEvent(index, &(theSession.parserContext));
		
		if (stat == E_INDEX_CONVERTER_ERROR_PARSER_OUT_OF_BUFF) {
			stat = IndexConverterReadOneBuffer();
			XERR_OK_GO(stat);
		} 
		XERR_OK_GO(stat);

	} while (INDEX_PARSER_STATE_IS_PARTIAL(theSession.parserContext.state));

	theSession.parserContext.gen.partialNumBytes = 0;
	
	IndexConverterPrintIndex(index);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterInitMdiLogic () {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterInitMdiLogic");

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;

	mdiLogicStat = MdiLogicOpenPdlSession(&(theSession.mdiLogicContext));
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_GO(stat);

    IC_BIT_SET(theSession.initBits, IC_INIT_BIT_MDI_LOGIC);
	
	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterCloseMdiLogic() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterCloseMdiLogic");

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;
	MDI_LOGIC_STATUS mdiLogicFilesStat = MDI_LOGIC_SUCCESS;

	mdiLogicStat = MdiLogicClosePdlSession(theSession.mdiLogicContext,&mdiLogicFilesStat);
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_GO(stat);
	stat = IndexConverterLogicStatusToXstatus(mdiLogicFilesStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterCheckMdiLogic(META_PDL_EVENT *metaEvent) {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterCheckMdiLogic");

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;

	mdiLogicStat = MdiLogicCheckPdlEventData(theSession.mdiLogicContext,metaEvent);
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC META_PDL_EVENT_TYPE IndexConverterConvertIndexType(INDEX_PARSER_IE_TYPE parserType)
{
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

		default:
			XDEBUG_ASSERT_ZERO("Index parser event type undefined");
        }
	return ret;
}

PRVFUNC void IndexConverterConvertIndex(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *index) {
	
	metaEvent->type = IndexConverterConvertIndexType(theSession.oneIndex.ieType);
	XI64SetLong(&(metaEvent->packet), (XLONG)theSession.oneIndex.refHigh, theSession.oneIndex.refLow);
	XI64SetLong(&(metaEvent->time), 0, theSession.oneIndex.ieTime);
	metaEvent->pid = index->iePid;
	IndexConverterConvertIndexPayload(metaEvent, index);
}

PRVFUNC void IndexConverterInitMetaEvent(META_PDL_EVENT *metaEvent) {
	metaEvent->type = META_PDL_EVENT_TYPE_LAST;
	XI64SetLong(&(metaEvent->time), 0, 0);
	XI64SetLong(&(metaEvent->packet), 0, 0);
	metaEvent->pid = INDEX_CONVERTER_ILLEGAL_PID;
}

PRVFUNC void IndexConverterConvertIndexPayload(META_PDL_EVENT *metaEvent, INDEX_PARSER_INDEX *index)
{
	switch (index->ieType) {
        
		case E_INDEX_PARSER_IE_TYPE_TIMEMARKER:
			/* no payload */
			break;

        case E_INDEX_PARSER_IE_TYPE_PMT:
			memcpy(metaEvent->data.pmtData.payload, theSession.vpmtBuff, theSession.vpmtLength);
			metaEvent->data.pmtData.payloadLength = theSession.vpmtLength;
			break;

        case E_INDEX_PARSER_IE_TYPE_XECM:
			metaEvent->data.pecmData = theSession.pecmData;
			metaEvent->data.pecmData.polarity = (META_PDL_POL_VAL)index->iePayload.xecm.xecmPolarity;
			break;

		case E_INDEX_PARSER_IE_TYPE_PCR:
			metaEvent->data.pcrData.discontinuity = index->iePayload.pcr.pcrDiscontinuity;
			XI64Set(&(metaEvent->data.pcrData.value), &(index->iePayload.pcr.pcrValue));
			break;

		case E_INDEX_PARSER_IE_TYPE_TIMECODE:
			metaEvent->data.timecodeData.dropFrameFlag = index->iePayload.timecode.dropFrameFlag;
			metaEvent->data.timecodeData.hours = index->iePayload.timecode.timecodeHours;
			metaEvent->data.timecodeData.minutes = index->iePayload.timecode.timecodeMinutes;
			metaEvent->data.timecodeData.pictures = index->iePayload.timecode.timecodePictures;
			metaEvent->data.timecodeData.seconds = index->iePayload.timecode.timecodeSeconds;
			break;

		case E_INDEX_PARSER_IE_TYPE_VIDEO:
			metaEvent->data.frameData.typeBitmask = index->iePayload.video.type;
			metaEvent->data.frameData.length = index->iePayload.video.frameLength;
			break;
			 
		case E_INDEX_PARSER_IE_TYPE_SP:
            metaEvent->data.scramble_polarity_data.polarity = (META_PDL_POL_VAL)index->iePayload.sp.type;			
			break;

		default:
			XDEBUG_ASSERT_ZERO("Index parser event type undefined");
        }
}

PRVFUNC XSTATUS IndexConverterHandleHeader() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterHandleHeader");

	XSTATUS stat = X_OK;
	INDEX_PARSER_HEADER header;
	META_PDL_EVENT metaEvent;

	stat = IndexConverterParseHeader(&header);
	XERR_OK_GO(stat);
	
	theSession.numIndices = header.indexLoopCount; 
    
	/* send MDI the transport type */
	IndexConverterInitMetaEvent(&metaEvent);
	metaEvent.type = META_PDL_EVENT_TYPE_TRANS_TYPE;
	metaEvent.data.tTypeData.type = header.transportType;

	stat = IndexConverterPushToMdi(&metaEvent);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterGetPids(PMT_PARSER_PMT *pmt) {

	XSTATUS stat = X_OK;
	XUSHORT defaultEcm = INDEX_CONVERTER_ILLEGAL_PID;
	XUSHORT oneEcmPid = INDEX_CONVERTER_ILLEGAL_PID;
	XBOOL ecmPidFound = XFALSE;
	int i = 0;
	int j = 0;

	/* init pids struct */
	theSession.pids.esPidsLength = 0;
	theSession.pids.uniqueEcmPidsLength = 0;
	for (i = 0; i<INDEX_CONVERTER_MAX_ECMS; i++) {
		theSession.pids.esPids[i].esPid = INDEX_CONVERTER_ILLEGAL_PID;
		theSession.pids.esPids[i].ecmPid = INDEX_CONVERTER_ILLEGAL_PID;
	}

	/* look for an ecm pid (ca) descriptor is the outer Pmt loop */
	IndexConverterGetEcmPidFromDescriptorLoop(pmt->descriptors,
											  pmt->descriptorCount,
											  &defaultEcm);
	
	/* get pids for each elementry stream */
	theSession.pids.esPidsLength = pmt->ComponentCount;
	for (i = 0; i<pmt->ComponentCount; i++) {
		theSession.pids.esPids[i].esPid = pmt->components[i].elementryPid;
		if (defaultEcm != INDEX_CONVERTER_ILLEGAL_PID) {
			theSession.pids.esPids[i].ecmPid = defaultEcm;
		} else {
			IndexConverterGetEcmPidFromDescriptorLoop(pmt->components[i].descriptors,
												  pmt->components[i].descriptorCount,
												  &theSession.pids.esPids[i].ecmPid);
		}
	}
 
	/* go through the ecm pids array to create the unique array in the trivial way*/
	for (i = 0; i<theSession.pids.esPidsLength; i++) {
        oneEcmPid = theSession.pids.esPids[i].ecmPid;
		ecmPidFound = XFALSE;
		for (j = 0; j<theSession.pids.uniqueEcmPidsLength; j++) {
			if (theSession.pids.uniqueEcmPids[j] == oneEcmPid) {
				ecmPidFound = XTRUE;
				break;
			}
		}
		if (ecmPidFound == XFALSE) {
            theSession.pids.uniqueEcmPids[theSession.pids.uniqueEcmPidsLength] = oneEcmPid;
			(theSession.pids.uniqueEcmPidsLength)++;
		}
	}

	/* in case of clear content, don't need to call mdi for ca components */
	if (IndexConverterIsClearContent() == XTRUE) {
		theSession.pids.esPidsLength = 0;
        theSession.pids.uniqueEcmPidsLength = 0;
	}

	return stat;
}

PRVFUNC XSTATUS IndexConverterHandleEncodingType() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterHandleEncodingType");

	int j = 0;
	META_PDL_EVENT metaEvent;
	XSTATUS stat = X_OK;

	/* in both cases, clear and scrambled, send encoding types to the MDI */
	/* Requirement: if there's a video encoding type send it. if not, send the audio one. */
	if (theSession.lastPmt.ComponentCount <= 0) {
        stat = X_ERROR;
		XERR_OK_AB(stat);
	}

	for (j=0; j<theSession.lastPmt.ComponentCount; j++) {
		stat = IndexConverterGetEncodingTypeEvent(&metaEvent,
											      theSession.lastPmt.components[j].streamType,
											      theSession.lastPmt.components[j].elementryPid);
        XERR_OK_GO(stat);
		if (IC_IS_VIDEO_STREAM_TYPE(theSession.lastPmt.components[j].streamType)) {
			break;
		}
	}

	stat = IndexConverterPushToMdi(&metaEvent);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}
	

PRVFUNC XSTATUS IndexConverterHandleFirstPmt() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterHandleFirstPmt");

	XSTATUS stat = X_OK;
	XULONG i = 0;
	XBOOL foundPmt = XFALSE;
	PMT_PARSER_CONTEXT pmtContext;
	INDEX_PARSER_HEADER header;
		
	stat = IndexConverterParseHeader(&header);
	XERR_OK_GO(stat);

	/* look for the first PMT. It is not prommised that it's in the begining of the loop */
	for (i=0; i<header.indexLoopCount; i++) {
		
		stat = IndexConverterParseIndex(&(theSession.oneIndex));
		XERR_OK_GO(stat);

		if (theSession.oneIndex.ieType == E_INDEX_PARSER_IE_TYPE_PMT) {
			foundPmt = XTRUE;
			break;
		}
	}

	if (foundPmt == XFALSE) {
		stat = X_ERROR;
        XDEBUG_ASSERT_ZERO("No PMT index found in NFF");
	}

    pmtContext.gen.buff = (char*)theSession.oneIndex.iePayload.pmt.pmtDataByte;
	pmtContext.gen.buffSize = theSession.oneIndex.ieLength;
    pmtContext.gen.offset = 0;
	pmtContext.gen.partialNumBytes = 0;
	pmtContext.state = PMT_PARSER_STATE_START;

	stat = PMT_PARSER_GetPmt (&(theSession.lastPmt), &pmtContext);
	XERR_OK_GO(stat);
	
	stat = IndexConverterGetPids(&(theSession.lastPmt));
	XERR_OK_GO(stat);

	stat = IndexConverterHandleAddCaComponents();
	XERR_OK_GO(stat);

   	stat = IndexConverterHandleEncodingType();
	XERR_OK_GO(stat);
	
    XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterGetEncodingTypeEvent(META_PDL_EVENT* metaEvent, XUCHAR streamType, XUSHORT esPid) {

	XSTATUS stat = X_OK;

	IndexConverterInitMetaEvent(metaEvent);
	metaEvent->type = META_PDL_EVENT_TYPE_ENCOD_TYPE;
	metaEvent->pid = esPid;

	switch (streamType) {

		case IC_STREAM_TYPE_ITU_U_REC_H_262:
			metaEvent->data.eTypeData.type = META_PDL_ENC_TYPE_VIDEO_MPEG2;				
			break;

		case IC_STREAM_TYPE_DVB_AVC_HD_REF_SVC:
			metaEvent->data.eTypeData.type = META_PDL_ENC_TYPE_VIDEO_AVC;				
			break;
			
		case IC_STREAM_TYPE_ISO_IEC_11172_AUDIO:
		case IC_STREAM_TYPE_ISO_IEC_13818_3_AUDIO:
		case IC_STREAM_TYPE_ISO_IEC_13818_7_AUDIO_WITH_ADTS_TRANSPORT_SYNTAX:
			metaEvent->data.eTypeData.type = META_PDL_ENC_TYPE_AUDIO;
			break;

		default:
			stat = X_ERROR;
			XDEBUG_ASSERT_ZERO("stream type not supported (maybe mpg4?)");

	}

	return stat;
}

PRVFUNC XSTATUS IndexConverterHandleAddCaComponents()
{
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterHandleAddCaComponents");

	XSTATUS stat = X_OK;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;
	META_STATUS metaStat = META_SUCCESS;
	int i = 0;

	for (i=0; i<theSession.pids.uniqueEcmPidsLength; i++) {
		mdiLogicStat = MdiLogicAddCaComp(theSession.mdiLogicContext,theSession.pids.uniqueEcmPids[i]);
		stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
		XERR_OK_GO(stat);

		metaStat = MetaPdlAddCaComp(theSession.mdiContext,theSession.pids.uniqueEcmPids[i]);
		stat = IndexConverterMdiStatusToXstatus(metaStat);
		XERR_OK_GO(stat);
	}

	for (i=0; i<theSession.pids.esPidsLength; i++) {
		mdiLogicStat = MdiLogicAddStreamComp(theSession.mdiLogicContext,
											 theSession.pids.esPids[i].esPid,
											 theSession.pids.esPids[i].ecmPid);
        stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
        XERR_OK_GO(stat);

		metaStat = MetaPdlAddStreamComp(theSession.mdiContext,
						   	     	    theSession.pids.esPids[i].esPid,
								    	theSession.pids.esPids[i].ecmPid);
        stat = IndexConverterMdiStatusToXstatus(metaStat);
        XERR_OK_GO(stat);
	}

	IC_BIT_SET(theSession.initBits, IC_INIT_BIT_CA_COMPONENTS);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC XSTATUS IndexConverterHandleRemoveCaComponents()
{
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterHandleRemoveCaComponents");

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;
	int i = 0;

	for (i=0; i<theSession.pids.esPidsLength; i++) {
		metaStat = MetaPdlRemoveStreamComp(theSession.mdiContext,
						   	               theSession.pids.esPids[i].esPid,
								           theSession.pids.esPids[i].ecmPid);
        stat = IndexConverterMdiStatusToXstatus(metaStat);
        XERR_OK_GO(stat);
	}

	for (i=0; i<theSession.pids.uniqueEcmPidsLength; i++) {
		metaStat = MetaPdlRemoveCaComp(theSession.mdiContext,theSession.pids.uniqueEcmPids[i]);
		stat = IndexConverterMdiStatusToXstatus(metaStat);
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC void IndexConverterGetEcmPidFromDescriptorLoop(PMT_PARSER_DESCRIPTOR *descriptorLoop,
                                                       int descriptorCount,
													   XUSHORT *ecmPid)
{
	int i = 0;
	*ecmPid = INDEX_CONVERTER_ILLEGAL_PID;

	for (i=0; i<descriptorCount; i++) {
		if (descriptorLoop[i].descriptorTag == (XUCHAR)E_PMT_PARSER_DESCRIPTOR_TAGS_CA) {
			*ecmPid = descriptorLoop[i].payload.ca.caPid;
			break;
		}
	}
}

PUBFUNC XSTATUS INDEX_CONVERTER_Init() {

	XDEBUG_DEFINE_FUNC_INFO("INDEX_CONVERTER_Init");

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	MDI_LOGIC_STATUS mdiLogicStat = MDI_LOGIC_SUCCESS;

	IndexConverterIsInitialized = XFALSE;

	stat = IndexConverterInitOsResources();
	XERR_OK_AB(stat);

    xtvfsStat = XTVFS_OpenContext(&xtvfsContext);	
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_AB(stat);

    mdiLogicStat = MdiLogicInit();
	stat = IndexConverterLogicStatusToXstatus(mdiLogicStat);
	XERR_OK_AB(stat);

	stat = IMPEXP_VERIFIER_Init();
	XERR_OK_AB(stat);

	/* If all inits succeeded */
	IndexConverterIsInitialized = XTRUE;

	XDEBUG_EXIT_POINT;

	if (stat != X_OK) {
		XDEBUG_ERR1_1("Failed. stat:0x%x",stat);
	}

	return stat;
}

PKGFUNC XSTATUS IndexConverterSendMessage(INDEX_CONVERTER_MESSAGE *msg) {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterSendMessage");

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;

	if (IndexConverterTask != IC_X_NDS_OS_INVALID_TASK_HANDLE) {
        osStat = X_NDS_OS_Send_MessageEx (IndexConverterTask, (void*)msg, sizeof(INDEX_CONVERTER_MESSAGE));
		stat = IndexConverterOsStatusToXstatus(osStat);
		XERR_OK_GO(stat);
	} else {
		XDEBUG_WARN1_1("Unexpected message. type:%d",msg->type);
	}
	
	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterRecieveMessage(INDEX_CONVERTER_MESSAGE *msg) {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterRecieveMessage");
	
	XSTATUS stat = X_OK;
			
	XDEBUG_TRACE1_1("msg:%s", ICType2strMsgType(msg->type));
	IndexConverterDebug();

	/* if there was an _ABORT API call, disregard the msg and abort */
	if (theSession.state == E_INDEX_CONVERTER_STATE_ABORTING) {

		IndexConverterCloseExternalSessionsForced();
		stat = IndexConverterDeleteMDFiles();
		IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED, stat);
		stat = X_OK; /* don't want to handle errors if aborted */
	
	} else {

		switch (msg->type) {

			case E_INDEX_CONVERTER_MESSAGE_TYPE_START:
				IndexConverterInitSession();
				IndexConverterControl();
				break;

			case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_DONE:
				XDEBUG_ASSERT(theSession.state == E_INDEX_CONVERTER_STATE_WAIT_VERIFIER_INIT_DONE);
				theSession.state = E_INDEX_CONVERTER_STATE_VERIFIER_INIT_DONE;
				IndexConverterControl();
				break;

			case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_READY:
				XDEBUG_ASSERT(theSession.state == E_INDEX_CONVERTER_STATE_WAIT_RECM2PECM_DONE);
				theSession.state = E_INDEX_CONVERTER_STATE_RECM2PECM_DONE;
				IndexConverterControl();
				break;

		case E_INDEX_CONVERTER_MESSAGE_TYPE_VERIFIER_INIT_FAILED:
		case E_INDEX_CONVERTER_MESSAGE_TYPE_PECM_FAILED:
			stat = (XSTATUS)msg->payload2;
			XDEBUG_ASSERT(stat != X_OK);
			XERR_OK_GO(stat);
			break;

			case E_INDEX_CONVERTER_MESSAGE_TYPE_ABORT:

				/* if IC is waiting for a message wait for it, and then abort */		
				if (theSession.state != E_INDEX_CONVERTER_STATE_UNDEFINED) {
					theSession.state = E_INDEX_CONVERTER_STATE_ABORTING;
			
				/* if IC finished working or never started abort right away */
				} else {
			
					stat = IndexConverterDeleteMDFiles(); 
					IndexConverterInformAndClose(E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED, stat);
					stat = X_OK; /* don't want to handle errors if aborted */
				}				
				break;

			default:
				XDEBUG_ASSERT_ZERO("Index Converter message type undefined");
		}
	}
	
	XDEBUG_EXIT_POINT;

	if (stat != X_OK) {
		IndexConverterHandleError(stat);
	}

	XDEBUG_TRACE1_2("After msg:%s, stat:%u", ICType2strMsgType(msg->type), stat);
	IndexConverterDebug();
	
	return stat;
}

PRVFUNC XSTATUS IndexConverterDeleteMDFiles() {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterDeleteMDFiles");

	XSTATUS stat = X_OK;
	META_STATUS metaStat = META_SUCCESS;
	
	metaStat = MetaPdlDeleteFiles((META_FILE_DIR)theSession.mdInfo.mdFileDirectory);
	stat = IndexConverterMdiStatusToXstatus(metaStat);
	stat = X_OK; /* ignore stat since MDI returns error on non existing files */
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PKGFUNC void IndexConverterMain(void *dummy) {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterMain");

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

PRVFUNC XSTATUS IndexConverterInitOsResources() {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterInitOsResources");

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

	osStat = X_NDS_OS_CreateSemaphore(&IndexConverterSemaphore, 1); /* 1=not locked */
    stat = IndexConverterOsStatusToXstatus(osStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS INDEX_CONVERTER_Term() {

	XDEBUG_DEFINE_FUNC_INFO("INDEX_CONVERTER_Term");

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;

	xtvfsStat = XTVFS_CloseContext(xtvfsContext);	
	stat = IndexConverterXtvfsStatusToXstatus(xtvfsStat);
	XERR_OK_GO(stat);

	//TBD kill task
	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterLogicStatusToXstatus(MDI_LOGIC_STATUS mdiLogicStat) {

	XSTATUS stat = X_OK;

	if (mdiLogicStat != MDI_LOGIC_SUCCESS) {
		stat = E_INDEX_CONVERTER_ERROR_MDI_LOGIC;
	}
	return stat;
}

PRVFUNC XSTATUS IndexConverterMdiStatusToXstatus(META_STATUS mdiStat) {

	XSTATUS stat = X_OK;

	if (mdiStat != META_SUCCESS) {
		stat = E_INDEX_CONVERTER_ERROR_MDI;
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

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterOsStatusToXstatus");
	
	XSTATUS stat = X_OK;

	if (osStat != X_NDS_OS_STATUS_OK) {
		stat = E_INDEX_CONVERTER_ERROR_OS;
		XERR_OK_AB(stat);
	}
	
	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterLock(void) {
	
	XDEBUG_DEFINE_FUNC_INFO("IndexConverterLock");

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;
	
	osStat = X_NDS_OS_RequestSemaphore(IndexConverterSemaphore);
	stat = IndexConverterOsStatusToXstatus(osStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS IndexConverterUnLock(void) {

	XDEBUG_DEFINE_FUNC_INFO("IndexConverterUnLock");

	XSTATUS stat = X_OK;
	int osStat = X_NDS_OS_STATUS_OK;
	
	osStat = X_NDS_OS_ReleaseSemaphore(IndexConverterSemaphore);
	stat = IndexConverterOsStatusToXstatus(osStat);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XBOOL IndexConverterIsClearContent(void) {
	/* currently the clear is defined by the catalog prop isFecm valid, */
	/* it may come from the NFF in the future */
	return (theSession.verifierInfo.isFecmValid == XTRUE) ? XFALSE : XTRUE ;
}

