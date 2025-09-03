	
/*
    Copyright (c) NDS Limited 2007
 
    P R O P R I E T A R Y  & C O N F I D E N T I A L
 
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>

#include "meta_srv.h"
#include "meta_rpl.h"
#include "xporting.h"
#include "meta_bdl.h"
#include "xdebug_ng.h"
#include "xt_t048.h"
#include "cnpmon.h"
#include "cnpmon_version.h"
#include "xtv_version.h"
#include "xi64api.h"
#include "xtvfsapi.h"

#ifdef HDI_SYS
#include "xpvr_bdl_types.h" 
#include "xpvr_ms_bdl.h"
#include "chunk_stat.h"
#endif /*HDI_SYS*/

XDEBUG_DEFINE_VAR(CNPMON)
XDEBUG_DEFINE_FILE(__FILE__,CNPMON)	

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define  MAX_CONTEXTS 2
#define INVALID_CONTENT_ID 0
#define CNP_SIZE 188 /* in bytes. cnp is one packet */
#define MAX_FILE_PATH_NAME 25 /* should be enough for recording directory name and file name */
#define PACKET_SIZE 188 /* in bytes */

#ifdef HDI_SYS
/* parsed CNP data. use only in HDI */
typedef struct _CNP
{
    XI64                                cnp_packet_number;
    XUSHORT                             chunk_id;
    XULONG                              content_id;
    XULONG                              chunk_size; /* in bytes. including CNP size */
    XULONG                              cnp_offset; /* cnp offset in packets */
    XUSHORT                             total_num_chunks;
    XULONG                              crc32;
} CNP;
#endif /*HDI_SYS*/

/*all the necessary connections for BDL the recording*/
typedef struct CNPMON_XconContext {
	XCONNECTION     xConnectionHandle;
	META_CONTEXT    mdiContextHandle; /* use only in CDI,use for start/stop record notifications */
	META_EXT_RASP_HANDLE raspConHandle;
	CNPMON_HANDLE   cnpmonHandle;
#ifdef HDI_SYS
	CHUNKSTAT_HANDLE  chunkStatHandle; 
	XPVR_BDL_HANDLE xpvrHandle; 
	CNP				lastCnpArrived; /* last CNP arrived from rasp */
	XULONG          lastWrittenOffset; /* last write offset in the recording file.offset in packets */
	long			chunkAlignmentSize; /* chunk alignment in bytes */
	char		    file_name[MAX_FILE_PATH_NAME];
	XULONG			content_id; /* only 1 content id per recording (1 CE in TE)*/
#endif /*HDI_SYS*/
} CNPMON_XconContext;


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static CNPMON_XconContext XconContext[MAX_CONTEXTS];

static CNP_MON_EVENT_LISTENER CnpEventListenerCb = NULL;
static CNPMON_START_MONITOR CnpStartMonitorCb = NULL;
static CNPMON_STOP_MONITOR CnpStopMonitorCb = NULL;
static SKIP_RECORD_REQUEST skipRecordCb = NULL;

/* Semaphore for global variables */
static void    *CnpmonSemaphore;

static CNPMON_INIT_STATUS	InitStat = E_CNPMON_INIT_STATUS_NOT_INITIALIZED;

static const char *CNPMON_VersionString = XTVSER_VERSION_STRING_F("CNPMON", CNPMON_VERSION, "");

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/

PRVFUNC void    raspFreeListnerCb(META_EXT_RASP_HANDLE rasp_handle, META_EXT_RASP_USER_COOKIE cookie);
PRVFUNC void    startRecordNotifyCb(META_CONTEXT contextHandle);
PRVFUNC void    stopRecordNotifyCb(META_CONTEXT contextHandle);
PRVFUNC void    errorRecordNotifyCb(META_CONTEXT contextHandle,
									META_ERROR_TYPE errorType, 
									META_STATUS errorStatus, 
									META_PACKET_NUM packetNumber,
									META_TIME time);

PRVFUNC void    releaseContext(XUSHORT i);
PRVFUNC XLONG   requestSem(void);
PRVFUNC XLONG   releaseSem(void);
PRVFUNC META_EXT_RASP_PID getCnpPid(XCONNECTION xcon);
PRVFUNC META_STATUS getXconType(XCONNECTION xcon, XCON_TYPE  *xconType);
PRVFUNC void cnpEventListnerCb (META_EXT_RASP_HANDLE			raspHandle,
								META_EXT_RASP_EVENT_TYPE		raspEventType,
								META_EXT_RASP_EVENT_INFO		raspEventInfo,
								META_EXT_RASP_USER_COOKIE	cookie);

#ifdef HDI_SYS
PRVFUNC META_STATUS configRaspCb(
	XCONNECTION							xconHandle,
	META_EXT_RASP_HANDLE				raspHandle,
	META_PACKET_NUM						recordInitilPkt,
	META_TIME                           recordInitilTime,
	XULONG								maxPidsArraySize,
	META_EXT_RASP_EVENT_CONF			*aRequestedRaspEvents,
	XULONG								*pPidsActualArraySize,
	META_EXT_RASP_EVENT_LISTENER		*pRaspEventListener,
	META_EXT_RASP_FREE_LISTENER			*pRaspFreeListener, 
	META_EXT_RASP_USER_COOKIE			*pCookie);

PRVFUNC void CeUpdateFunc(XPVR_BDL_HANDLE     handle,
			XULONG              cid,
			void*               p_user_data,
			XPVR_BDL_UPDATE_CE  update_operation,
			XI64                *file_size,
			XUCHAR              *file_name);

PRVFUNC void XpvrSessionNfyFunc (XPVR_BDL_HANDLE    handle,
			XBOOL              is_opened,
			void*              p_user_data,
		    XPVR_BDL_STATUS    status);

PRVFUNC void raspEventListnerCb(META_EXT_RASP_HANDLE			rasp_handle,
								META_EXT_RASP_EVENT_TYPE		rasp_event_type,
								META_EXT_RASP_EVENT_INFO		rasp_event_info,
								META_EXT_RASP_USER_COOKIE	cookie);

PRVFUNC XSTATUS ParseCNP(const XUCHAR *packet, CNP *cnp);
PRVFUNC XSTATUS HandleCNP(XUSHORT i, const CNP *cur_cnp);
PRVFUNC XSTATUS GetDirName(const char  *path,char dir[]);
PRVFUNC void getAlignedOffset(XULONG *offset, XULONG alignmentSize);
PRVFUNC XSTATUS skipRecord(XUSHORT i,XULONG *last_written_offset,XULONG *bytesWritten);
PRVFUNC XULONG XI64Low(const XI64 *value);
PRVFUNC XLONG XI64Hi(const XI64 *value);
#endif /*HDI_SYS*/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
CNPMON_STATUS CNPMON_Init(void)
{
	XDEBUG_DEFINE_FUNC(CNPMON_Init)

	XUSHORT         i;
	XSTATUS         xStatus;

	/*not reentrance*/
	if(InitStat != E_CNPMON_INIT_STATUS_NOT_INITIALIZED)
		return CNPMON_STATUS_OK;

	InitStat = E_CNPMON_INIT_STATUS_INITIALIZING;

	xStatus = XDEBUG_REGISTER(CNPMON,XTRUE,NORMAL_DEBUG,CNPMON_VersionString,NULL);
	XERR_AB((xStatus != XSTATUS_IN_USE) && (xStatus != XSTATUS_NOT_AVAILABLE));

	XDEBUG_LOW_REPORT_0(XDEBUG_LEVEL_LOW_REPORT, "CNPMON_Init is called");

	/* Init the xconnection contexts */
	for (i = 0; i < MAX_CONTEXTS; i++) {
		releaseContext(i);
	}

	if (X_NDS_OS_CreateSemaphore(&CnpmonSemaphore, 1) != X_NDS_OS_STATUS_OK) {
		XDEBUG_FATAL_0(0u, "Init failed");
		XERR_RAISE(InitStat,E_CNPMON_INIT_STATUS_NOT_INITIALIZED);
	}

	/* in order to communicate MDI in HDI systems */
	XERR_AB(MetaSrvRegXConnTypeNotify(getXconType) == META_SUCCESS);

#ifdef HDI_SYS
	XERR_AB(META_EXT_RASP_RegisterConfigListener(configRaspCb) == META_SUCCESS);
#endif /*HDI_SYS*/

	InitStat = E_CNPMON_INIT_STATUS_INITIALIZED;

	return (CNPMON_STATUS_OK);

XDEBUG_EXIT_POINT
	return CNPMON_STATUS_ERROR;
}

/*===========================================================================*/
CNPMON_STATUS CNPMON_Term(void)
{
	return (CNPMON_STATUS_OK);
}
/*===========================================================================*/
CNPMON_STATUS CNPMON_RegCnpEventNotify(CNP_MON_EVENT_LISTENER cnpEventListenerCbFn)
{
	XDEBUG_DEFINE_FUNC(CNPMON_RegCnpEventNotify)

	XERR_AB(cnpEventListenerCbFn != NULL);

	XDEBUG_LOW_REPORT_1(0u, "cnpEventListenerCbFn =%u", cnpEventListenerCbFn);

	CnpEventListenerCb = cnpEventListenerCbFn;

	return (CNPMON_STATUS_OK);

XDEBUG_EXIT_POINT
	return CNPMON_STATUS_ERROR;
}

/*===========================================================================*/

CNPMON_STATUS CNPMON_RegCnpStartMonitoringNotify(CNPMON_START_MONITOR cnpStartNotifyCbFn)
{
	XDEBUG_DEFINE_FUNC(CNPMON_RegCnpStartMonitoringNotify)

	XERR_AB(cnpStartNotifyCbFn != NULL);

	XDEBUG_LOW_REPORT_1(0u, "cnpStartNotifyCbFn =%u", cnpStartNotifyCbFn);

	CnpStartMonitorCb = cnpStartNotifyCbFn;

	return (CNPMON_STATUS_OK);

XDEBUG_EXIT_POINT
	return CNPMON_STATUS_ERROR;
}

/*===========================================================================*/

CNPMON_STATUS CNPMON_RegCnpStopMonitoringNotify(CNPMON_STOP_MONITOR cnpStopNotifyCbFn)
{
	XDEBUG_DEFINE_FUNC(CNPMON_RegCnpStopMonitoringNotify)

	XERR_AB(cnpStopNotifyCbFn != NULL);

	XDEBUG_LOW_REPORT_1(0u, "cnpStopNotifyCbFn =%u", cnpStopNotifyCbFn);

	CnpStopMonitorCb = cnpStopNotifyCbFn;

	return (CNPMON_STATUS_OK);

XDEBUG_EXIT_POINT
	return CNPMON_STATUS_ERROR;
}

/*===========================================================================*/
CNPMON_STATUS CNPMON_StartMonitoring(XCONNECTION xcon, CNPMON_HANDLE * handle)
{
	XDEBUG_DEFINE_FUNC(CNPMON_StartMonitoring)

	META_STATUS     metaStat;
	META_CONTEXT    metaConHandle;
	META_EXT_RASP_HANDLE raspHandle;
	XUSHORT         i;
	META_EXT_RASP_USER_COOKIE cookie;
	META_EXT_RASP_PID CnpPid;

	*handle = CNPMON_NULL_HANDLE;

	/*debug */

	XDEBUG_MILESTONE_1(0u, "CNPMON_StartMonitoring called with (xcon=%u)", xcon);

	XERR_AB(InitStat == E_CNPMON_INIT_STATUS_INITIALIZED);

	XERR_AB((CnpPid = getCnpPid(xcon)) != META_EXT_RASP_INVALID_PID);

	XERR_AB(CnpEventListenerCb != NULL); 

	
	XERR_AB(requestSem() == X_NDS_OS_STATUS_OK);

	/*looking for the xcon */
	for (i = 0; i < MAX_CONTEXTS; i++) {
		if (XconContext[i].xConnectionHandle == xcon) {
			*handle = i + 1;
			XconContext[i].cnpmonHandle = *handle;
			break;
		}
	}

	XERR_AB(releaseSem() == X_NDS_OS_STATUS_OK);

	/* xcon does not exists */
	if(i == MAX_CONTEXTS){
		/* a patch until core will implement the call for CNPMON_StartConnection */
		if (CNPMON_StartConnection(xcon,XCON_TYPE_LOCAL_BDL_RECORD,NULL) != CNPMON_STATUS_OK) {
			return (CNPMON_STATUS_ERROR);
		}
		else
		{
			return(CNPMON_StartMonitoring(xcon,handle));
		}
		/* XDEBUG_ERROR_1(0u,"Xcon %u does not exists",xcon);
		  return (CNPMON_STATUS_ERROR); */
	}
	
	/*start a BDL recording session,which configure RASP via MDI */
	if ((metaStat = MetaBdlOpenSession(xcon,
		                               startRecordNotifyCb, 
		                               stopRecordNotifyCb,
									   errorRecordNotifyCb,
									   &metaConHandle)) != META_SUCCESS) {
		XDEBUG_FATAL_1(0u, "MetaBdlOpenSession failed. (status=%d)", metaStat);
		return (CNPMON_STATUS_ERROR);
	}

	XconContext[i].mdiContextHandle = metaConHandle;

	/* the cookie hold the xcon,which go back to the caller in CNP event notification CB */
	cookie = (META_EXT_RASP_USER_COOKIE) xcon;

	metaStat = META_EXT_RASP_RegisterRaspListeners(xcon, cnpEventListnerCb, raspFreeListnerCb, cookie, &raspHandle);

	if (metaStat != META_SUCCESS) {
		XDEBUG_FATAL_1(0u, "META_EXT_RASP_RegisterRaspListeners failed. (status=%d)", metaStat);
		/*free all resources */
		MetaBdlCloseSession(metaConHandle);
		releaseContext(i);
		return (CNPMON_STATUS_ERROR);
	}

	XconContext[i].raspConHandle = raspHandle;

	metaStat = META_EXT_RASP_AddRaspEvent(raspHandle, 
		                                  CnpPid,
										  META_EXT_RASP_EVENT_TYPE_RASP,
										  META_EXT_RASP_PAYLOAD_UNIT_START_INDICATOR,	
									      0 /*payload_mask */ );

	if (metaStat != META_SUCCESS) {

		XDEBUG_FATAL_1(0u, "META_EXT_RASP_AddRaspEvent failed. (status=%d)", metaStat);

		/*free all resources */
		META_EXT_RASP_UnRegisterRaspListeners(raspHandle);
		MetaBdlCloseSession(metaConHandle);
		releaseContext(i);
		return (CNPMON_STATUS_ERROR);
	}

	XDEBUG_MILESTONE_4(0u, "CNPMON_StartMonitoring successful" 
		               " (xcon=%u,metaHandle=%u extRaspHandle=0x%#x,CnpmonHandle=%u)",
		               xcon, metaConHandle, raspHandle, *handle);

	return (CNPMON_STATUS_OK);

XDEBUG_EXIT_POINT
	return CNPMON_STATUS_ERROR;
}

/*===========================================================================*/
CNPMON_STATUS CNPMON_StopMonitoring(CNPMON_HANDLE handle)
{
	XDEBUG_DEFINE_FUNC(CNPMON_StopMonitoring)

	CNPMON_STATUS   status = CNPMON_STATUS_OK;
	XUSHORT         i;
	META_STATUS     metaStat;

	XDEBUG_MILESTONE_1(0u, "CNPMON_StopMonitoring called with (handle=%u)", handle);

	for (i = 0; i < MAX_CONTEXTS; i++) {
		if (XconContext[i].cnpmonHandle == handle) {
			break;
		}
	}

	/*the context exists */
	if (i < MAX_CONTEXTS) {

		if ((metaStat = META_EXT_RASP_UnRegisterRaspListeners(XconContext[i].raspConHandle)) != META_SUCCESS) {
			XDEBUG_ERROR_1(0u, "META_EXT_RASP_UnRegisterRaspListeners failed. (status=%d)", metaStat);
			status = CNPMON_STATUS_ERROR;
		}

		if ((metaStat = MetaBdlCloseSession(XconContext[i].mdiContextHandle)) != META_SUCCESS) {
			XDEBUG_ERROR_1(0u, "MetaBdlCloseSession failed. (status=%d)", metaStat);
			status = CNPMON_STATUS_ERROR;
		}

	} else {
		XDEBUG_ERROR_1(0u, "The received handle does not exists(handle=%u)", handle);
		status = CNPMON_STATUS_ERROR;
	}

	if (status == CNPMON_STATUS_OK) {
		XDEBUG_MILESTONE_1(0u, "CNPMON_StoptMonitoring successful for handle=%u", handle);
	}

	return (status);
}


/*===========================================================================*/
CNPMON_STATUS CNPMON_StartConnection(XCONNECTION xcon, XCON_TYPE type, XUCHAR *file_name)
{
	XDEBUG_DEFINE_FUNC(CNPMON_StartConnection)

	CNPMON_STATUS   status = CNPMON_STATUS_OK;
	XUSHORT         i;
#ifdef HDI_SYS
	char			recordingPath[MAX_FILE_PATH_NAME]; 
#endif /*HDI_SYS*/

	XDEBUG_MILESTONE_2(0u, "xcon=%u, type=%d", xcon,(int)type);

	XERR_AB(InitStat == E_CNPMON_INIT_STATUS_INITIALIZED);

	/* saving only BDL connections */
	if(type != XCON_TYPE_LOCAL_BDL_RECORD)
		return (status);

	XERR_AB(requestSem() == X_NDS_OS_STATUS_OK);

	/*saving the new context */
	for (i = 0; i < MAX_CONTEXTS; i++) {
		/*free spot */
		if (XconContext[i].xConnectionHandle == XCONNECTION_INVALID) {
			XconContext[i].xConnectionHandle = xcon;
			break;
		}
	}

	XERR_AB(releaseSem() == X_NDS_OS_STATUS_OK);
	
	/*contexts array is full */
	if (i == MAX_CONTEXTS) {
		XDEBUG_ERROR_0(0u, "Start connection failed.too many open contexts");
		status = CNPMON_STATUS_IN_USE;
		XERR_GO(status == CNPMON_STATUS_OK);
	}

#ifdef HDI_SYS

	XERR_AB(file_name != NULL);
	XERR_AB(GetDirName((char *)file_name,recordingPath) == XSTATUS_OK);
	/* open chunk stat */
	XERR_AB(CHUNKSTAT_OpenSession(recordingPath, 
							&XconContext[i].chunkStatHandle,
							XTRUE)== CHUNKSTAT_STATUS_OK);

	/* Open BDL session with XPVR. in CDI,this is done by the MS */
	XERR_GO (XPVR_BDL_MS_OpenSession(xcon,
							 XpvrSessionNfyFunc,
							 CeUpdateFunc,
							 (void *)xcon) == XPVR_BDL_STATUS_OK);
							 
	strncpy(XconContext[i].file_name,(char *)file_name,MAX_FILE_PATH_NAME);
							 	 
#endif /*HDI_SYS*/

	return (status);

XDEBUG_EXIT_POINT
	XDEBUG_ERROR_0(0u, "CNPMON_StartConnection failed");
	return CNPMON_STATUS_ERROR;

}

/*===========================================================================*/
CNPMON_STATUS         CNPMON_StopConnection(XCONNECTION xcon)
{
	XDEBUG_DEFINE_FUNC(CNPMON_StopConnection)

#ifdef HDI_SYS
    XUSHORT i;
#endif /*HDI_SYS*/

	XDEBUG_MILESTONE_1(0u, "xcon=%u",xcon);

	/* For CDI - not implemented yet. need to make sure that stopItem is called before */

#ifdef HDI_SYS
	XERR_AB(requestSem() == X_NDS_OS_STATUS_OK);
	for (i = 0; i < MAX_CONTEXTS; i++) 
	{
		if (XconContext[i].xConnectionHandle == xcon)
		{
			break;
		}
	}
	XERR_AB(releaseSem() == X_NDS_OS_STATUS_OK);
	
	/*verify that context exists */
	XERR_GO(i < MAX_CONTEXTS);

	/* Close BDL session with XPVR and CHUNKSTAT. in CDI,this is done by the MS */
	XERR_AB(CHUNKSTAT_CloseSession(XconContext[i].chunkStatHandle) == CHUNKSTAT_STATUS_OK);
	XERR_AB(XPVR_BDL_MS_CloseSession(XconContext[i].xpvrHandle) == XPVR_BDL_STATUS_OK);

	return CNPMON_STATUS_OK;

XDEBUG_EXIT_POINT
	XDEBUG_ERROR_0(0u, "CNPMON_StopConnection failed");
	return CNPMON_STATUS_ERROR;

#endif /*HDI_SYS*/

	return CNPMON_STATUS_OK;
}

/*===========================================================================*/
CNPMON_STATUS         CNPMON_GetConnectionType(XCONNECTION xcon, XCON_TYPE *type)
{
	XDEBUG_DEFINE_FUNC(CNPMON_GetConnectionType)

	CNPMON_STATUS   status = CNPMON_STATUS_OK;

	XDEBUG_LOW_REPORT_1(0u,"xcon=%u", xcon);
    getXconType(xcon, type);

	return (status);

}

/*===========================================================================*/
CNPMON_STATUS         CNPMON_GetCnpPid(XCONNECTION xcon, XUSHORT *cnp_pid)
{
	XDEBUG_DEFINE_FUNC(CNPMON_GetCnpPid)

	CNPMON_STATUS   status = CNPMON_STATUS_OK;
	XUSHORT         i;

	XDEBUG_MILESTONE_1(0u,"xcon=%u", xcon);

	/* looking for xcon */
	for (i = 0; i < MAX_CONTEXTS; i++) {
		if (XconContext[i].xConnectionHandle == xcon) {
			*cnp_pid = (XUSHORT)getCnpPid(xcon);
			break;
		}
	}
	/*the context does not exists */
	if (i == MAX_CONTEXTS) {
		XDEBUG_ERROR_1(0u, "The received xcon does not exists(xcon=%u)", xcon);
		*cnp_pid = (XUSHORT)META_EXT_RASP_INVALID_PID;
		status = CNPMON_STATUS_ERROR;
	}

	return (status);

}

/*===========================================================================*/
CNPMON_STATUS         CNPMON_RegSkipRecordRequest(SKIP_RECORD_REQUEST skipRecordCbFn)
{
	XDEBUG_DEFINE_FUNC(CNPMON_RegSkipRecordRequest)

	XERR_AB(skipRecordCbFn != NULL);

	XDEBUG_LOW_REPORT_1(0u, "skipRecordCbFn =%u", skipRecordCbFn);
	skipRecordCb = skipRecordCbFn;

	return CNPMON_STATUS_OK;

XDEBUG_EXIT_POINT
	return CNPMON_STATUS_ERROR;
}


/*****************************************************************************\
  \Local Functions bodies
\*****************************************************************************/

/******************************************************************************
 *
 * raspFreeListnerCb -- rasp event free listners callback function
 *
 *  This function is called by the meta_ext_rasp when recording was stopped and
 *  and the RASP was closed.
 * 	
 *
 ******************************************************************************/
PRVFUNC void raspFreeListnerCb(META_EXT_RASP_HANDLE raspHandle, META_EXT_RASP_USER_COOKIE cookie)
{
	XDEBUG_DEFINE_FUNC(raspFreeListnerCb)
	XDEBUG_MILESTONE_1(0u, "raspFreeListnerCb called with (extRaspHandle=0x%#x)", raspHandle);
}

/******************************************************************************
 *
 * cnpEventListnerCb -- rasp event  listners callback function
 *
 *  This function is called by the meta_ext_rasp when a new cnp arrived in CDI system
 * 	
 *
 ******************************************************************************/
PRVFUNC void cnpEventListnerCb (META_EXT_RASP_HANDLE			raspHandle,
								META_EXT_RASP_EVENT_TYPE		raspEventType,
								META_EXT_RASP_EVENT_INFO		raspEventInfo,
								META_EXT_RASP_USER_COOKIE	cookie)
{
	XDEBUG_DEFINE_FUNC(cnpEventListnerCb)

	XDEBUG_MILESTONE_3(0u,"Got CNP event: CNP packet = (%ld,%lu), xcon=%u",
		XI64Hi(&raspEventInfo.packetNumber),
		XI64Low(&raspEventInfo.packetNumber),
		(uint32_t)cookie);

	if(CnpEventListenerCb != NULL)
	{
		CnpEventListenerCb((uint32_t)cookie,raspEventInfo.packetNumber);

	}
}

/******************************************************************************
 *
 * releaseContext -- release context with received index 
 *
 * INPUTS
 *	   i        context index
 *
 ******************************************************************************/
PRVFUNC void releaseContext(XUSHORT i)
{
	if (i >= MAX_CONTEXTS)
		return;

	XconContext[i].xConnectionHandle = XCONNECTION_INVALID;
	XconContext[i].mdiContextHandle = CNPMON_NULL_HANDLE;
	XconContext[i].raspConHandle = CNPMON_NULL_HANDLE;
	XconContext[i].cnpmonHandle = CNPMON_NULL_HANDLE;

#ifdef HDI_SYS
	XconContext[i].chunkStatHandle = CHUNKSTAT_NULL_HANDLE;
	XconContext[i].chunkAlignmentSize = 0;
	XconContext[i].lastWrittenOffset =0;
	XconContext[i].lastCnpArrived.content_id = INVALID_CONTENT_ID;
	XconContext[i].xpvrHandle = XPVR_BDL_HANDLE_INVALID;
	XconContext[i].content_id = INVALID_CONTENT_ID;
	strcpy(XconContext[i].file_name,"");
#endif /* HDI_SYS */
}

/******************************************************************************
 *
 * startRecordNotifyCb -- start record callback function
 *
 * This function called by the MDI when BDL start recording session is done.
 *
 * INPUTS
 *		contextHandle			metadata handle 
 *
 *
 ******************************************************************************/
PRVFUNC void startRecordNotifyCb(META_CONTEXT contextHandle)
{
	XDEBUG_DEFINE_FUNC(startRecordNotifyCb)

	XUSHORT         i;
	CNPMON_HANDLE   handle = CNPMON_NULL_HANDLE;

	XDEBUG_LOW_REPORT_1(0u, "startRecordNotifyCb called for meta context=%u", contextHandle);

	/* no notification is needed */
	if (CnpStartMonitorCb == NULL) {
		return;
	}

	for (i = 0; i < MAX_CONTEXTS; i++) {
		if (XconContext[i].mdiContextHandle == contextHandle) {
			handle = XconContext[i].cnpmonHandle;
			break;
		}
	}

	XDEBUG_ASSERT(handle != CNPMON_NULL_HANDLE);

	if (handle != CNPMON_NULL_HANDLE)
	{
		(*CnpStartMonitorCb) (handle,XconContext[i].xConnectionHandle);
	}

}

/******************************************************************************
 *
 * stopRecordNotifyCb -- stop record callback function
 *
 * This function called by the MDI when BDL stop recording session is done.
 *
 * INPUTS
 *		contextHandle			metadata handle 
 *
 *
 ******************************************************************************/
PRVFUNC void stopRecordNotifyCb(META_CONTEXT contextHandle)
{
	XDEBUG_DEFINE_FUNC(stopRecordNotifyCb)

	XUSHORT         i;
	CNPMON_HANDLE   handle = CNPMON_NULL_HANDLE;

	XDEBUG_LOW_REPORT_1(0u, "stopRecordNotifyCb called for meta context=%u", contextHandle);

	/*no notification is needed */
	if (CnpStopMonitorCb == NULL) {
		return;
	}

	for (i = 0; i < MAX_CONTEXTS; i++) {
		if (XconContext[i].mdiContextHandle == contextHandle) {
			handle = XconContext[i].cnpmonHandle;
			break;
		}
	}

	XDEBUG_ASSERT(handle != CNPMON_NULL_HANDLE);

	if (handle != CNPMON_NULL_HANDLE)
	{
		(*CnpStopMonitorCb) (handle,XconContext[i].xConnectionHandle);
	}

	XDEBUG_ASSERT(requestSem() == X_NDS_OS_STATUS_OK); 
	releaseContext(i);
	XDEBUG_ASSERT(releaseSem() == X_NDS_OS_STATUS_OK);
}

/******************************************************************************
 *
 * errorRecordNotifyCb -- error record callback function
 *
 * This function called by the MDI when an error occur during BDL recording session.
 *
 * INPUTS
 *		contextHandle		A handle for a metadata context
 *      errorType			A type indicating the nature of the error	
 *      errorStatus			A value indicating the specific error that
 *									occurred	
 *      packetNumber		The packet number at which the error
 *									occured if known	
 *      time				The time at which the error occured if
 *									known
 *
 *
 ******************************************************************************/
PRVFUNC void errorRecordNotifyCb(META_CONTEXT contextHandle, 
								 META_ERROR_TYPE errorType,
								 META_STATUS errorStatus,
								 META_PACKET_NUM packetNumber,
								 META_TIME time)
{
	XDEBUG_DEFINE_FUNC(errorRecordNotifyCb)
	XDEBUG_ERROR_2(0u, "errorRecordNotifyCb (errorType=%d errorStatus=%d)", errorType, errorStatus);

	XDEBUG_ASSERT_ZERO("error CB received!");
}

/******************************************************************************
 *
 * getXconType -- callback function which also use for internal use, in order to know 
 *                 the xcon type.
 *
 * This function called by the MDI, in order to know if the recieved connection
 * is BDL connection, or regular connection.
 *
 * INPUTS
 *	   xcon - XTV Connection handle, identifying the source and
 *            destination of the recording
 *
 *
 * OUTPUTS   
 *		xconType - type of the recieved xcon. 
 *		           XCON_TYPE_LOCAL_BDL_RECORD - for BDL record
 *	               XCON_TYPE_LOCAL_RECORD - for non BDL record
 *
 ******************************************************************************/
PRVFUNC META_STATUS getXconType(XCONNECTION xcon, XCON_TYPE  *xconType)
{
	XDEBUG_DEFINE_FUNC(getXconType)

	XUSHORT i;

	/* looking for xcon */
	for (i = 0; i < MAX_CONTEXTS; i++) {
		if (XconContext[i].xConnectionHandle == xcon && xcon!= XCONNECTION_INVALID ) {
			*xconType = XCON_TYPE_LOCAL_BDL_RECORD;
			break;
		}
	}
	/*the context does not exists - this is a regular recording */
	if (i == MAX_CONTEXTS) {
		*xconType = XCON_TYPE_LOCAL_RECORD; 
	}

	XDEBUG_LOW_REPORT_1(0u,"type=%u", *xconType);
	return META_SUCCESS;
}

/******************************************************************************
 *
 * requestSem -- requesting cnpmon semaphore
 *
 *
 ******************************************************************************/
PRVFUNC XLONG requestSem(void)
{
	XDEBUG_DEFINE_FUNC(requestSem)

	XLONG           stat;

	if ((stat = X_NDS_OS_RequestSemaphore(CnpmonSemaphore)) != X_NDS_OS_STATUS_OK) {
		XDEBUG_ERROR_0(0u, "Request semaphore failed");
	}

	return (stat);

}

/******************************************************************************
 *
 * releaseSem -- releasing cnpmon semaphore
 *
 *
 ******************************************************************************/
PRVFUNC XLONG releaseSem(void)
{
	XDEBUG_DEFINE_FUNC(releaseSem)

	XLONG           stat;

	if ((stat = X_NDS_OS_ReleaseSemaphore(CnpmonSemaphore)) != X_NDS_OS_STATUS_OK) {
		XDEBUG_ERROR_0(0u, "Release semaphore failed");
	}

	return (stat);
}

/******************************************************************************
 *
 * getCnpPid -- get CNP Pid from core
 *
 *  INPUTS
 *		xcon - xconnection handle for the recording
 *
 *  RETURN
 *		CNP pid if successful
 *		META_EXT_RASP_INVALID_PID otherwise
 *
 ******************************************************************************/
PRVFUNC META_EXT_RASP_PID getCnpPid(XCONNECTION xcon)
{
	XDEBUG_DEFINE_FUNC(getCnpPid)

	XSTATUS				        xStatus;
	MW_STREAM_COMPONENT_REF		component_ref;
	XBOOL						is_running;
	XSTREAM_COMPONENT_INFO      componentInfo;
	XCONNECTION                 mwXcon; 

	component_ref.stream_type = MW_XSTREAM_CNP_T; 
	component_ref.stream_subtype = 0;

	if((xStatus = XMW_CONN_GetFromTag (xcon, &mwXcon)) != X_OK) {
		XDEBUG_ERROR_2(0u, "XMW_CONN_GetFromTag (xcon=%u) returned stat %u!",xcon,xStatus);
		return META_EXT_RASP_INVALID_PID;
	}

	if((xStatus=XMW_CONN_GetStreamComponentInfo (mwXcon,&component_ref,&is_running,&componentInfo)) != X_OK) {
		XDEBUG_ERROR_2(0u, "XMW_CONN_GetStreamComponentInfo (xcon=%u) returned %u!",xcon,xStatus);
		return META_EXT_RASP_INVALID_PID;
	}

	if (is_running == XTRUE) {
		XDEBUG_MILESTONE_1(0u,"CNP Pid is 0x%x",componentInfo.pid);
		return ((META_EXT_RASP_PID)(componentInfo.pid)); 
	}
	else {
		return META_EXT_RASP_INVALID_PID;
	}
}

#ifdef HDI_SYS
/******************************************************************************
 *
 * configRaspCb -- callback function.
 * This function is called by the MDI in order to config rasp to the BDL 
 * recording.
 *
 ******************************************************************************/
PRVFUNC META_STATUS configRaspCb(
	XCONNECTION							xconHandle,
	META_EXT_RASP_HANDLE				raspHandle,
	META_PACKET_NUM						recordInitilPkt,
	META_TIME                           recordInitilTime,
	XULONG								maxPidsArraySize,
	META_EXT_RASP_EVENT_CONF			*aRequestedRaspEvents,
	XULONG								*pPidsActualArraySize,
	META_EXT_RASP_EVENT_LISTENER		*pRaspEventListener,
	META_EXT_RASP_FREE_LISTENER			*pRaspFreeListener, 
	META_EXT_RASP_USER_COOKIE			*pCookie)
{

	XDEBUG_DEFINE_FUNC(configRaspCb)

	XCON_TYPE xconType;
	META_STATUS status = META_FAILURE;
	META_EXT_RASP_PID pid;
	XUSHORT i;

	XDEBUG_MILESTONE_2(0u,"xcon=%u, raspHandle=%u",xconHandle,raspHandle);

	getXconType(xconHandle,&xconType);

	/* if the recording is not BDL,no need to config and register rasp via MDI */
	if (xconType != XCON_TYPE_LOCAL_BDL_RECORD)
	{
		XDEBUG_LOW_REPORT_1(0u,"No need to register Rasp events, xconType=%u",xconType);
		/* reset all out parameters */
		aRequestedRaspEvents = NULL;
		*pPidsActualArraySize = 0;
		pRaspEventListener = NULL;
		pRaspFreeListener = NULL;
		pCookie = NULL;
	}	
	else 
	{
		/* error accured when trying to get cnp pid from core */
		if ((pid = getCnpPid(xconHandle)) == META_EXT_RASP_INVALID_PID || maxPidsArraySize < 1 )
		{
			XDEBUG_ERROR_2(0u,"Error: cnp_pid= %u array size= %u",pid,maxPidsArraySize);
			XERR_GO(XFALSE);
		}
 
		aRequestedRaspEvents[0].pid = pid;
		aRequestedRaspEvents[0].raspEventType = META_EXT_RASP_EVENT_TYPE_RASP;
		aRequestedRaspEvents[0].raspEventMask = META_EXT_RASP_PAYLOAD_UNIT_START_INDICATOR;
		aRequestedRaspEvents[0].payloadMask = META_EXT_RASP_PAYLOAD_UNIT_START_INDICATOR; 
		*pPidsActualArraySize = 1;
		*pRaspEventListener = raspEventListnerCb; 
        *pRaspFreeListener = raspFreeListnerCb;
		*pCookie = 0; /* no data */

		/* looking for xcon */
		for (i = 0; i < MAX_CONTEXTS; i++)
		{
			if (XconContext[i].xConnectionHandle == xconHandle)
			{
				XconContext[i].raspConHandle = raspHandle;
				break;
			}
		}

		XERR_GO(i<MAX_CONTEXTS);
	}

	status = META_SUCCESS;

XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"status= %u",status);
	return status;

}

/******************************************************************************
 *
 * raspEventListnerCb -- callback function for getting CNP in HDI system.
 *
 * 
 *
 ******************************************************************************/
PRVFUNC void raspEventListnerCb(META_EXT_RASP_HANDLE			rasp_handle,
								META_EXT_RASP_EVENT_TYPE		rasp_event_type,
								META_EXT_RASP_EVENT_INFO		rasp_event_info,
								META_EXT_RASP_USER_COOKIE	cookie)
{
	XDEBUG_DEFINE_FUNC(raspEventListnerCb)

	XUSHORT i;
	CNP cur_cnp;
	XTVFSFileStatus fileInfo;
	XSTATUS status = XSTATUS_ERROR;;

	XDEBUG_LOW_REPORT_3(0u,"CNP arrived: CNP packet = (%ld,%lu), rasp_handle=%u",
		XI64Hi(&rasp_event_info.packetNumber),
		XI64Low(&rasp_event_info.packetNumber),
		rasp_handle);

	cur_cnp.content_id = INVALID_CONTENT_ID;
	XERR_AB(requestSem() == X_NDS_OS_STATUS_OK); /* the context may be closed by core */

	/* looking for rasp handle */
	for (i = 0; i < MAX_CONTEXTS; i++)
	{
		if (XconContext[i].raspConHandle == rasp_handle)
		{
				break;
		}
	}

	/* validation check */
	XERR_AB(i<MAX_CONTEXTS);
	XERR_AB(rasp_event_type == META_EXT_RASP_EVENT_TYPE_RASP);
	XERR_AB(rasp_event_info.payloadLength == CNP_SIZE);
	XERR_GO(XconContext[i].chunkStatHandle != CHUNKSTAT_NULL_HANDLE);
	XERR_AB(skipRecordCb != NULL);
	XERR_GO(XconContext[i].content_id != INVALID_CONTENT_ID);

	/* parse cnp */
	XERR_AB(ParseCNP(rasp_event_info.pPacketPayload,&cur_cnp) == XSTATUS_OK);
	if (XconContext[i].lastCnpArrived.content_id != INVALID_CONTENT_ID)
	{
	     XERR_AB(XconContext[i].lastCnpArrived.content_id == cur_cnp.content_id); /* only one CE per TE */
	}

	if (XconContext[i].chunkAlignmentSize == 0)
	{
	 	/* saving cluster size for this recording */ 
		XERR_GO(XTVFS_stat(XconContext[i].file_name,&fileInfo ) == XTVFS_SUCCEED);
		/* chunk size needs to be aligned to size of 2 cluster  */
		XconContext[i].chunkAlignmentSize = fileInfo.st_blksize *2;
		XDEBUG_LOW_REPORT_1(0u, "chunk alignment size =%u", XconContext[i].chunkAlignmentSize);
	}
	/* verify chunk size alignment */
	XERR_AB((cur_cnp.chunk_size % XconContext[i].chunkAlignmentSize) == 0); 

	/* saving cnp packet number */
	XI64Set(&cur_cnp.cnp_packet_number,&rasp_event_info.packetNumber);
	
	/* handle CNP */
	XERR_GO(HandleCNP(i,&cur_cnp) == XSTATUS_OK);

	status = XSTATUS_OK;; /* no error */

XDEBUG_EXIT_POINT
	if(status != XSTATUS_OK && i<MAX_CONTEXTS)
	{
		/* report error to xpvr */
		if(XconContext[i].content_id != INVALID_CONTENT_ID && XconContext[i].xpvrHandle!=XPVR_BDL_HANDLE_INVALID)
		{
			XPVR_BDL_MS_NotifyCeStatus(
					XconContext[i].xpvrHandle,
					XconContext[i].content_id, 
					XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR);

			XconContext[i].content_id = INVALID_CONTENT_ID; /* ignoring the next CNP's */
			XDEBUG_ERROR_0(0u,"ERROR in current CNP, ignoring the next CNP's");
		}
	}
	XERR_AB(releaseSem() == X_NDS_OS_STATUS_OK);
	return;

}

/******************************************************************************
 *
 * XpvrSessionNfyFunc -- This callback function is called by XPVR, to inform that the 
 *						 session with cnpmon is opened/closed.
 *						 This callback is called as a results of the asynchronous calls to
 * 						 XPVR_BDL_MS_OpenSession/XPVR_BDL_MS_CloseSession
 *
 *  INPUTS
 *		handle -      XPVR-CNPMON handle
 *      is_opened -   XTRUE - if the session is opened
 *					  XFALSE - if the session is closed
 *		p_user_data - user data which pass in XPVR_BDL_MS_OpenSession call.
 *		status -      XPVR_BDL_STATUS_OK - if successful to open/close, otherwise if not.
 *		
 ******************************************************************************/
PRVFUNC void XpvrSessionNfyFunc (XPVR_BDL_HANDLE    handle,
			XBOOL              is_opened,
			void*              p_user_data,
		    XPVR_BDL_STATUS    status)
{
	XDEBUG_DEFINE_FUNC(XpvrSessionNfyFunc)

	XUSHORT i;
	XCONNECTION xcon = (XCONNECTION)p_user_data;

	XERR_AB(status == XPVR_BDL_STATUS_OK);

	/* looking for xcon */
	for (i = 0; i < MAX_CONTEXTS; i++)
	{
		if (XconContext[i].xConnectionHandle == xcon)
		{
			break;
		}
	}

	XERR_AB(i<MAX_CONTEXTS); /* xcon does not exists */

	/* XPVR session is now open */
	if (is_opened == XTRUE)
	{
		XconContext[i].xpvrHandle = handle;
		XDEBUG_MILESTONE_2(0u,"XPVR handle for xcon=%d is %d",xcon,handle);
		
	}
	else /* XPVR session closed. closing cnpmon context */
	{
		XERR_AB(requestSem() == X_NDS_OS_STATUS_OK); /* the context may be used in order to parse cnp */
		XDEBUG_MILESTONE_1(0u,"CNPMON context for xcon %d is closed",xcon);
		releaseContext(i);
		XERR_AB(releaseSem() == X_NDS_OS_STATUS_OK);
	}

XDEBUG_EXIT_POINT
	return;

}

/******************************************************************************
 *
 * CeUpdateFunc -- This function is a callback function called by the XPVR
 *				   in order to update CE information of current CE recording.
 *				   In CDI - this function is implemented by MS, in HDI it is 
 *				   implemented by cnpmon, but just for keeping XPVR one code base.
 *                 In HDI, no use is done in the XPVR ce information.
 *				   
 *  INPUTS
 *		cid -              CE content ID. 
 *		p_user_data -      user data which pass in XPVR_BDL_MS_OpenSession call.
 *		update_operation -  XPVR_BDL_UPDATE_CE_ADD - for adding CE
 *							XPVR_BDL_UPDATE_CE_REMOVE - for removing CE
 *		file_size -			file size, in case of adding CE
 *							NULL, in case of removing CE
 *		file_name -			recording file name, in case of adding CE
 *							NULL, in case of removing CE
 *
 ******************************************************************************/

PRVFUNC void CeUpdateFunc(XPVR_BDL_HANDLE     handle,
			XULONG              cid,
			void*               p_user_data,
			XPVR_BDL_UPDATE_CE  update_operation,
			XI64                *file_size,
			XUCHAR              *file_name)
{
	XDEBUG_DEFINE_FUNC(CeUpdateFunc)

	XUSHORT i;

	for (i = 0; i < MAX_CONTEXTS; i++)
	{
		if (XconContext[i].xpvrHandle == handle)
		{
			break;
		}
	}

	XERR_AB(i<MAX_CONTEXTS);

	switch (update_operation)
	{
	case XPVR_BDL_UPDATE_CE_ADD:
		XERR_AB((file_size != NULL) && (file_name != NULL));

		/* saving CID */
		XconContext[i].content_id = cid;

		XDEBUG_MILESTONE_4(0u,"Adding CE information. cid=%d, file name=%s file_size=(%ld,%lu)",
			cid,
			file_name,
			XI64Hi(file_size),
			XI64Low(file_size));

		XERR_AB(XPVR_BDL_MS_NotifyCeStatus(
				handle,
				cid, 
				XPVR_BDL_CE_AV_CONTENT_STATUS_STARTED) == XPVR_BDL_STATUS_OK);
		break;
	
	case XPVR_BDL_UPDATE_CE_REMOVE:
		XconContext[i].content_id = INVALID_CONTENT_ID;
		XDEBUG_MILESTONE_1(0u,"Removnig CE information. cid = %d",cid);
		XERR_AB(XPVR_BDL_MS_NotifyCeStatus(
				handle,
				cid, 
				XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED) == XPVR_BDL_STATUS_OK);
		break;

	default:
		XDEBUG_ASSERT_ZERO("Invalid update operation");
	}

	return;

XDEBUG_EXIT_POINT
	XPVR_BDL_MS_NotifyCeStatus(
				handle,
				cid, 
				XPVR_BDL_CE_AV_CONTENT_STATUS_ERROR);
    return;
	 
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS ParseCNP(const XUCHAR *packet, CNP *cnp)
/*!<
  \Description: Parses a TS packet and extracts the CNP data from within
  \Parameters:
  \- packet: pointer to 188 bytes containing the packet
  \- cnp   : cnp struct
  \Temporal Properties: Synchronous, Immediate
  \Returns: MS_STATUS_OK if ok, other if error
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(ParseCNP)

    XSTATUS status = XSTATUS_ERROR;
    const XUCHAR * p;
    XULONG offset_low;
    XULONG offset_high;
	XI64 cnp_offset64;
	XI64 packet_size64;

    p = packet;

    /* Skip TS header */
    p += 4;

    XERR_AB(*p++ == 0x00u);  /* Pointer */
    XERR_AB(*p++ == 0x9Fu);  /* Table ID */
    XERR_AB(*p++ == 0xF0u);  /* No high byte for length */
    XERR_AB(*p++ == 33u);    /* Fixed Length TBD */

    cnp->chunk_id = (*p << 8u) + *(p+1); /* Chunk ID */
    p += 2;

    *p++; /* Version Number */

    XERR_AB(*p++ == 0x00u);  /* Section Number */
    XERR_AB(*p++ == 0x00u);  /* Last Section Number */
    XERR_AB(*p++ == 0x01u);  /* Chunk type #1 (only one defined */

    p += 3; /* Section ID */

    XERR_AB(*p++ == 0x00u);  /* Section Number Ext (part 1) */
    XERR_AB(*p++ == 0x00u);  /* Section Number Ext (part 2) */

    cnp->content_id = (*p << 24u) + (*(p+1) << 16u) + (*(p+2) << 8u) + *(p+3);
	XERR_AB(cnp->content_id != INVALID_CONTENT_ID);
    p += 4;

    /* Chunk Size */ 
    cnp->chunk_size = (*p << 24u) + (*(p+1) << 16u) + (*(p+2) << 8u) + *(p+3);
    p += 4;

    /* Chunk Offset High */
    offset_high =(*p << 24u) + (*(p+1) << 16u) + (*(p+2) << 8u) + *(p+3);
    p += 4;

    /* Chunk Offset Low */
    offset_low = (*p << 24u) + (*(p+1) << 16u) + (*(p+2) << 8u) + *(p+3);
    p += 4;

    XI64SetLong(&(cnp_offset64), offset_high, offset_low);

    cnp->total_num_chunks = (*p << 8u) + *(p+1); /* Number of chunks */
    p += 2;

    cnp->crc32 = (*p << 24u) + (*(p+1) << 16u) + (*(p+2) << 8u) + *(p+3);
    p += 4;

	/* No errors in CNP */
	status = XSTATUS_OK;

	XDEBUG_MILESTONE_6(0u,"CNP arrived and parsed."
			        "(cid = %u, chunk id = %u\ncnp offset =(%ld,%lu) chunk size = %u, total num chunk = %u)",
				    cnp->content_id,
				    cnp->chunk_id,
				    XI64Hi(&cnp_offset64),
				    XI64Low(&cnp_offset64),
					cnp->chunk_size,
				    cnp->total_num_chunks);			     

	if(cnp->chunk_size != 0) /* not last chunk */
	{
		cnp->chunk_size +=CNP_SIZE; /* chunk size does not include cnp size */
	}
	if(cnp->chunk_id == 0) /* first chunk has 2 CNP's */
	{
		cnp->chunk_size +=CNP_SIZE; 
	}

	/* saving offset in packets */
	XI64SetLong(&packet_size64,0,PACKET_SIZE);
	XI64Div(&cnp_offset64,&cnp_offset64,&packet_size64);
	cnp->cnp_offset = XI64Low(&cnp_offset64);

XDEBUG_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS HandleCNP(XUSHORT i, const CNP *cur_cnp)
{
	XDEBUG_DEFINE_FUNC(HandleCNP)

	XULONG last_written_offset;
	XI64 packet_diff;
	XULONG chunk_offset;
	XULONG bytes_arrived_for_chunk;

	last_written_offset = 0;
	bytes_arrived_for_chunk = 0;

	/* first CNP arrived */
	if(XconContext[i].lastCnpArrived.content_id == INVALID_CONTENT_ID)
	{
		XERR_AB(CHUNKSTAT_SetNumChunks(XconContext[i].chunkStatHandle,cur_cnp->total_num_chunks)== CHUNKSTAT_STATUS_OK);

		/* missed the first broadcasted cnp, out of alignment case */
		if(cur_cnp->chunk_id != 0)
		{
			XDEBUG_LOW_REPORT_1(0u,"first chunk arrived with id %u, calling skip record",cur_cnp->chunk_id);
			XERR_GO(skipRecord(i,&last_written_offset,&bytes_arrived_for_chunk) == XSTATUS_OK);
		}
	}
	/* check if old chunk acquired */
	else
	{
		if (cur_cnp->chunk_id == XconContext[i].lastCnpArrived.chunk_id +1)
		{
			/* bytes arrived =  ( prev cnp packet number - cur cnp packe number ) * packet size */
			XI64Sub(&packet_diff,
				&cur_cnp->cnp_packet_number,
				&XconContext[i].lastCnpArrived.cnp_packet_number);

			bytes_arrived_for_chunk = XI64Low(&packet_diff) * PACKET_SIZE;
			/* first chunk includes also the first CNP */
			if(XconContext[i].lastCnpArrived.chunk_id == 0)
			{
			  bytes_arrived_for_chunk += PACKET_SIZE;
			}

			/* full chunk arrived */
			if (bytes_arrived_for_chunk == XconContext[i].lastCnpArrived.chunk_size)
			{
				XERR_AB(CHUNKSTAT_SetChunkStatus(XconContext[i].chunkStatHandle, 
								XconContext[i].lastCnpArrived.chunk_id,
								E_CHUNKSTAT_STATE_RECORDED_COMPLETE)== CHUNKSTAT_STATUS_OK);

				XDEBUG_LOW_REPORT_1(0u,"Chunk No %u is complete",XconContext[i].lastCnpArrived.chunk_id);
			}
			else /* packet lost */
			{
				XDEBUG_WARNING_3(0u,"Chunk No %u is not full!!! (bytes arrived = %u, chunk_size =%u)"
					"calling skip record",
					XconContext[i].lastCnpArrived.chunk_id,
					bytes_arrived_for_chunk,
					XconContext[i].lastCnpArrived.chunk_size);

				XERR_GO(skipRecord(i,&last_written_offset,&bytes_arrived_for_chunk) == XSTATUS_OK);
			}
			/* saving actual size*/
			XERR_AB(CHUNKSTAT_SetActualChunkSize(XconContext[i].chunkStatHandle,
									XconContext[i].lastCnpArrived.chunk_id,
									bytes_arrived_for_chunk)== CHUNKSTAT_STATUS_OK);
		} 
		else /* chunk is not contiguous to the previous chunk. cnp lost */
		{
			XDEBUG_WARNING_2(0u,"Chunks Lost: Chunk No %u is not contiguous to the previous chunk %u"
				   " caling skip record",
					cur_cnp->chunk_id,
					XconContext[i].lastCnpArrived.chunk_id);

			XERR_GO(skipRecord(i,&last_written_offset,&bytes_arrived_for_chunk) == XSTATUS_OK);
		}

		/* saving chunk info */
		XERR_AB(CHUNKSTAT_SetExpectedChunkSize(XconContext[i].chunkStatHandle,
									XconContext[i].lastCnpArrived.chunk_id,
									XconContext[i].lastCnpArrived.chunk_size)== CHUNKSTAT_STATUS_OK);
        
		/* chunk offset = cnp offset + cnp size */
		if(XconContext[i].lastCnpArrived.chunk_id != 0)
		{
			chunk_offset = XconContext[i].lastCnpArrived.cnp_offset + 1;
			
		}	

		XERR_AB(CHUNKSTAT_SetExpectedOffset(XconContext[i].chunkStatHandle,
									XconContext[i].lastCnpArrived.chunk_id,
									chunk_offset)== CHUNKSTAT_STATUS_OK);

		
		XERR_AB(CHUNKSTAT_SetActualOffset(XconContext[i].chunkStatHandle,
									XconContext[i].lastCnpArrived.chunk_id,
									XconContext[i].lastWrittenOffset)== CHUNKSTAT_STATUS_OK);
	}

	/* saving current offset on the disk */
	XconContext[i].lastWrittenOffset = XconContext[i].lastWrittenOffset + (bytes_arrived_for_chunk/PACKET_SIZE);
	
	/* skip record was called - out of alignment case */
	if(last_written_offset!=0) 
	{	
		/*saving latest offset on the disk according to last_written_offset + alignment for 2 clusters */
		getAlignedOffset(&XconContext[i].lastWrittenOffset,XconContext[i].chunkAlignmentSize/PACKET_SIZE);
	}

	/* End of content */
	if (cur_cnp->chunk_size == 0)
	{
		XDEBUG_LOW_REPORT_0(0u,"Last CNP arrived. End of content");
	
		XERR_AB(XPVR_BDL_MS_NotifyCeStatus(
				XconContext[i].xpvrHandle,
				cur_cnp->content_id, 
				XPVR_BDL_CE_AV_CONTENT_STATUS_COMPLETED) == XPVR_BDL_STATUS_OK);
	}

	memcpy(&XconContext[i].lastCnpArrived,cur_cnp,sizeof(CNP));

	return XSTATUS_OK; /* no error */

XDEBUG_EXIT_POINT
    return XSTATUS_ERROR; /* error accrued */

}

/*===========================================================================*/
PRVFUNC XSTATUS GetDirName(const char  *path,char        dir[])
{
    XDEBUG_DEFINE_FUNC(GetDirName)
    XSTATUS status = XSTATUS_OK;
    int i;

    /* if assert fails filename path is too long */
    XDEBUG_ASSERT(strlen(path) < MAX_FILE_PATH_NAME);
    
    strncpy(dir, path,MAX_FILE_PATH_NAME);

    /* find index of first path separator from the end */
    for (i = strlen(dir); (dir[i] != '\\') && (i != 0); i--) 
    {
	; 
    }

    if (i == 0)
    {
	/* note that we are NOT asserting here, as it is possible that
	   path does not contain directory. leave decision to caller */
	XDEBUG_ERROR_1(0u,"Separator was not found in given path %s; "
		       "Check separator", path);
	status = XSTATUS_ERROR;
    }
    
    /* set '\0' instead of the last path separator */
    dir[i] = 0;
    
    return status;
}

/*===========================================================================*/
PRVFUNC void getAlignedOffset(XULONG *offset, XULONG alignmentSize)
{
	/* offset is aligned */
	if( *offset%alignmentSize == 0)
	{
		return;
	}

	*offset = *offset - (*offset%alignmentSize) + alignmentSize;
}

/*===========================================================================*/
PRVFUNC XSTATUS skipRecord(XUSHORT i,XULONG *last_written_offset,XULONG *bytesWritten)
{
	 XDEBUG_DEFINE_FUNC(skipRecord)

	XULONG last_buffered_offset;
	XULONG packet_diff;

	XERR_GO((skipRecordCb(XconContext[i].xConnectionHandle,last_written_offset,&last_buffered_offset)) == XSTATUS_OK);

	XDEBUG_LOW_REPORT_2(0u,"skip record returned: last_written_offset= %u packets, last_buffered_offset= %u packets",
			*last_written_offset,
			last_buffered_offset);
	
	if(XconContext[i].lastCnpArrived.content_id != INVALID_CONTENT_ID)
	{
		
		XERR_AB(*last_written_offset>= XI64Low(&XconContext[i].lastCnpArrived.cnp_packet_number));
		/* bytes written =  ( last written offset packet number - prev cnp packet number) * packet size */
		packet_diff = *last_written_offset - XI64Low(&XconContext[i].lastCnpArrived.cnp_packet_number);

		*bytesWritten = packet_diff * PACKET_SIZE;
		/*last written offset = last written packet number + 1 */
		if(!XI64Equal0(&XconContext[i].lastCnpArrived.cnp_packet_number)) 
		{
			*bytesWritten -= PACKET_SIZE;

		}
	}
	else /* first CNP */
	{
			*bytesWritten = *last_written_offset * PACKET_SIZE;
	}

	XDEBUG_LOW_REPORT_1(0u,"bytes written from last cnp = %u)",*bytesWritten);

	return XSTATUS_OK;

XDEBUG_EXIT_POINT
    return XSTATUS_ERROR;	
}

/*===========================================================================*/
PRVFUNC XULONG XI64Low(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return low;
}

/*===========================================================================*/
PRVFUNC XLONG XI64Hi(const XI64 *value)
{
    XULONG low;
    XLONG high;
    XI64GetLong(value, &high, &low);
    return high;
}
#endif /* HDI_SYS */

/* EOF */
