/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif
#include "impexp_common.h"
#include "xdevman_xtv.h"
#include "impexp.h"
#include "fsm.h"
#include <string.h> /* for memcpy */
#include "xporting.h"
#include "xmwinit.h" /* for XTVServicesMWSendMsg() */
#include "pvr.h"
#include "deviceman.h"
#include "index_converter.h"
#include "index_converter_common.h"
#include "ctm_common.h"
#include "tdate.h"
#include "meta_pdl_prj.h"
#include "meta_pdl.h"
#include "event.h"
#include "impexp_version.h"
#include "performance.h"
#include "record.h"
#include "xdevman_xtv.h"
#ifdef XTVSER_FEATURE_PDL_DOWNLOAD_IN_RECORD_LED
#include "xutils.h"
#include "xt_t048.h"
#endif
#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 
#include "impexp_monitor.h"
#endif
#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif /*XTVSER_FEATURE_PMON_ON*/
#ifdef XTVSER_FEATURE_HDD_EXTENDER
#include "ehddmgr.h"
#endif /*XTVSER_FEATURE_HDD_EXTENDER*/	


#include "ndstypes.h"
#include "ibip_api.h"

/*******************************************************************************
*
*
*
*
*

*
*

*
***/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_VAR(IMPEXP)
XDEBUG_DEFINE_FILE(__FILE__, IMPEXP)

static const char *IMPEXP_VersionString  = XTVSER_VERSION_STRING("IMPEXP", IMPEXP_VERSION);

#ifdef USE_OSAL_INTERFACE_API
OSAL_MUTEX impexp_mutex;
#else

/* allow the same task to lock more than once */
typedef struct _IMPEXP_SYNC_DATA
{
	/* Semaphore variables */
	void	*sem_handle;

	/* when this is true, a task that tries to reenter the LIVE will succeed */
	XBOOL	allow_task_reentrance;

	/* it is set to 0, because currently xporting.h defines that task id cannot be 0. */
	XULONG	current_task_id;

	/* number of times that the IMPEXP was entered (it can enter more than one time if
	it is the same task and allow_task_reentrance is set to true) */
	int		num_entrees;
} IMPEXP_SYNC_DATA;
static IMPEXP_SYNC_DATA	sync_data;
#endif



#define IMPEXP_MAX_SESSIONS (1)
#define IMPEXP_ILLEGAL_SESSION_ENTRY (0xFFFFFFFF)
#define IMPEXP_ILLEGAL_NOTIFICATION_COUNT (0xFFFFFFFF)
#define CREATE_SESSION_HANDLE(entry,progId) (( (entry) << 16) | (0xFFFF&(progId)))
#define GET_SESSION_HANDLE_ENTRY(handle) ((handle)>>16)

#ifdef XTVSER_PDL_VGV_SUPPORT
#define IMPEXP_STREAMABLE_MASK     (0x01)
#define IMPEXP_SIDELOADABLE_MASK   (0x02)
#endif

typedef enum _IMPEXP_CALLBACK_TYPE
{
	E_IMPEXP_CALLBACK_TYPE_DEFAULT = 0,
	E_IMPEXP_CALLBACK_TYPE_START_PP,
	E_IMPEXP_CALLBACK_TYPE_STOP_PP,
	E_IMPEXP_CALLBACK_TYPE_STOP_MD,
	E_IMPEXP_CALLBACK_TYPE_STOP_CONT,
	E_IMPEXP_CALLBACK_TYPE_LAST
} IMPEXP_CALLBACK_TYPE;

typedef struct _CTM_DATA
{
	CTM_SESSION_HANDLE sessionHandle;
	XI64 contentFileSize;
} CTM_DATA;

typedef struct _SESSION_ENTRY
{
	IMPEXP_HANDLE handle;
	XPROGRAM_ID progId;
	XHANDLE	fsmMd;
	XHANDLE fsmCont;
	XSTATUS lastStatus;
	CTM_DATA ctmData;
	IMPEXP_SESSION_CALLBACK callBackTable[E_IMPEXP_CALLBACK_TYPE_LAST];
	void* tags[E_IMPEXP_CALLBACK_TYPE_LAST];
	XCONNECTION xconnection;
	XTIME startTime;
	XUCHAR pasUrl[INDEX_CONVERTER_URL_MAX_LENGTH];
	XCDATA OECMData;
	XULONG icHandle;
}SESSION_ENTRY;



typedef enum IMPEXP_MD_INPUT_ {
    E_IMPEXP_MD_INPUT_NONE = 0,
	E_IMPEXP_MD_INPUT_IMPORTING,
	E_IMPEXP_MD_INPUT_IMPORT_DONE,
	E_IMPEXP_MD_INPUT_POST_PROCESSING,
	E_IMPEXP_MD_INPUT_POST_PROCESSING_DONE,
	E_IMPEXP_MD_INPUT_POST_PROCESSING_ABORTED,
	E_IMPEXP_MD_INPUT_STOP,
	E_IMPEXP_MD_INPUT_STOP_PP,
	E_IMPEXP_MD_INPUT_STOPPED,
	E_IMPEXP_MD_INPUT_POST_PROCESSING_ERROR,
	E_IMPEXP_MD_INPUT_LAST
} IMPEXP_MD_INPUT;

typedef enum IMPEXP_CONT_INPUT_ {
    E_IMPEXP_CONT_INPUT_NONE = 0,
	E_IMPEXP_CONT_INPUT_IMPORTING,
	E_IMPEXP_CONT_INPUT_IMPORT_DONE,
	E_IMPEXP_CONT_INPUT_COMPLETE,
    E_IMPEXP_CONT_INPUT_STOP,
	E_IMPEXP_CONT_INPUT_STOPPED,
	E_IMPEXP_CONT_INPUT_LAST
} IMPEXP_CONT_INPUT;

PRVFUNC void ImpexpActionIgnore(_in_out_ SESSION_ENTRY *session);

PRVFUNC void ImpexpMdActionImporting(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionImportDone(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionPostProcessing(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionDone(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionStop(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionStopped(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionStopPP(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionStoppedPP(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionFsmCallback(void *data, FSM_ENTRY *entry);
PRVFUNC void ImpexpMdActionPPImmediateDone(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpMdActionPpError(_in_out_ SESSION_ENTRY *session);

PRVFUNC void ImpexpContActionImporting(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpContActionImportDone(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpContActionImportComplete(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpContActionStop(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpContActionStopped(_in_out_ SESSION_ENTRY *session);
PRVFUNC void ImpexpContActionFsmCallback(void *data, FSM_ENTRY *entry);

PRVFUNC XSTATUS ImpexpValidateHandle(IMPEXP_HANDLE handle);
PRVFUNC XSTATUS ImpexpGetSessionFromHandle(IMPEXP_HANDLE handle, SESSION_ENTRY **session);
PRVFUNC void ImpexpClearSessionEntry(SESSION_ENTRY *session);

PRVFUNC XSTATUS ImpexpLock(void);
PRVFUNC XSTATUS ImpexpUnLock(void);

PRVFUNC XSTATUS ImpexpCreateNewSessionEntry(_in_ XPROGRAM_ID progId, _out_  IMPEXP_HANDLE * handle, 
											_in_ IMPEXP_SESSION_CALLBACK callBack, _in_ void* tag);
PRVFUNC int ImpexpFindFreeSessionEntry(void);
PRVFUNC int ImpexpGetSessionCount(void);

PRVFUNC XSTATUS ImpexpInitCatalogView(void);
PRVFUNC XSTATUS ImpexpInitLock(void);

PRVFUNC XSTATUS ImpexpsetPersistentState(SESSION_ENTRY *session);
PRVFUNC XSTATUS ImpexpGetPersistentMdState(SESSION_ENTRY *session, IMPEXP_MD_STATE *oldState);
PRVFUNC XSTATUS ImpexpSetPersistentMdState(SESSION_ENTRY *session, IMPEXP_MD_STATE newState);
PRVFUNC XSTATUS ImpexpGetPersistentContState(SESSION_ENTRY *session, IMPEXP_CONT_STATE *oldState);
PRVFUNC XSTATUS ImpexpSetPersistentContState(SESSION_ENTRY *session, IMPEXP_CONT_STATE newState);

PRVFUNC XSTATUS ImpexpFsmInput( _in_ SESSION_ENTRY* session, _in_ XHANDLE fsm_h, _in_ XUSHORT input);

PRVFUNC XSTATUS ImpexpGetIndexObjectFilePath(XPROGRAM_ID progId, XCHAR* path);
PRVFUNC XSTATUS ImpexpGetContentFilePath(XPROGRAM_ID progId, XCHAR* path);
PRVFUNC void    ImpexpIndexConverterCb (_in_ void* tag, _in_ INDEX_CONVERTER_CALLBACK_EVENT event, _in_ XSTATUS icStat);

PRVFUNC XSTATUS ImpexpHandleMsgPpDone(XMSG *msg);
PRVFUNC XSTATUS ImpexpHandleMsgPpAborted(XMSG *msg);
PRVFUNC XSTATUS ImpexpHandleMsgContStop(XMSG *msg);
PRVFUNC XSTATUS ImpexpHandleMsgMdStop(XMSG *msg);
PRVFUNC XSTATUS ImpexpHandleMsgPpError(XMSG *msg);

PRVFUNC XSTATUS ImepxpGetDirectoryPath(XPROGRAM_ID progId, XCHAR* path);

PRVFUNC void ImpexpFindHandle(_in_ XPROGRAM_ID progId, _out_ IMPEXP_HANDLE *handle);
PRVFUNC void ImpexpCallCallback(SESSION_ENTRY *session, IMPEXP_CALLBACK_TYPE type, IMPEXP_SESSION_CALLBACK_EVENT event, XSTATUS stat);
PRVFUNC XSTATUS ImpexpDeleteIndexFile(_in_ XPROGRAM_ID  progId);
PRVFUNC XSTATUS ImpexpPowerFailureRecovery(void);
PRVFUNC XBOOL ImpexpPowerFailureRecoveryFilter(XPROGHANDLE prog_handle);
PRVFUNC XSTATUS ImpexpFindById(_in_ XCATHANDLE cat_handle,
                               _out_ XPROGHANDLE *pProg_handle,
                               _in_  XPROGRAM_ID    id);

PRVFUNC XSTATUS IMPEXP_DevicePowerNeed(XBOOL need);

PRVFUNC XSTATUS ImpexpCloseCatalogView(void);
PRVFUNC XSTATUS ImpexpFullPvrInit(void);
PRVFUNC XSTATUS ImpexpFullPvrTerm(void);

PRVFUNC void ImpexpXDevmanCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									 XDEVMAN_STATE_TYPE eStateType,
									 XUSHORT oldState,
									 XUSHORT newState,
									 XULONG nData);


static FSM_ENTRY ImpexpMdFsmEntries[] =
{
	E(  E_IMPEXP_MD_STATE_INIT,					/* state */
		E_IMPEXP_MD_INPUT_IMPORTING,				/* input */
		E_IMPEXP_MD_STATE_IMPORTING,				/* new state */
		(FSM_ACTION)ImpexpMdActionImporting ),	/* action */

	E(  E_IMPEXP_MD_STATE_IMPORTING,				/* state */
		E_IMPEXP_MD_INPUT_IMPORT_DONE,				/* input */
		E_IMPEXP_MD_STATE_IMPORT_DONE,				/* new state */
		(FSM_ACTION)ImpexpMdActionImportDone ),		/* action */

	E(  E_IMPEXP_MD_STATE_IMPORT_DONE,				/* state */
		E_IMPEXP_MD_INPUT_POST_PROCESSING,				/* input */
		E_IMPEXP_MD_STATE_POST_PROCESSING,				/* new state */
		(FSM_ACTION)ImpexpMdActionPostProcessing ),		/* action */

	E(  E_IMPEXP_MD_STATE_DONE,				/* state */
		E_IMPEXP_MD_INPUT_POST_PROCESSING,				/* input */
		E_IMPEXP_MD_STATE_DONE,				/* new state */
		(FSM_ACTION)ImpexpMdActionPPImmediateDone ),		/* action */

	E(  E_IMPEXP_MD_STATE_POST_PROCESSING,				/* state */
		E_IMPEXP_MD_INPUT_POST_PROCESSING_DONE,				/* input */
		E_IMPEXP_MD_STATE_DONE,				/* new state */
		(FSM_ACTION)ImpexpMdActionDone ),		/* action */

	E(  E_IMPEXP_MD_STATE_DONE,				/* state */
		E_IMPEXP_MD_INPUT_POST_PROCESSING_DONE,				/* input */
		E_IMPEXP_MD_STATE_DONE,				/* new state */
		(FSM_ACTION)ImpexpMdActionDone ),		/* action */

	E(  E_IMPEXP_MD_STATE_IMPORTING,				/* state */
		E_IMPEXP_MD_INPUT_STOP,				/* input */
		E_IMPEXP_MD_STATE_STOPPING,				/* new state */
		(FSM_ACTION)ImpexpMdActionStop),		/* action */

	E(  E_IMPEXP_MD_STATE_STOPPING,				/* state */
		E_IMPEXP_MD_INPUT_STOPPED,				/* input */
		E_IMPEXP_MD_STATE_INIT,				/* new state */
		(FSM_ACTION)ImpexpMdActionStopped),		/* action */

	E(  E_IMPEXP_MD_STATE_POST_PROCESSING,				/* state */
		E_IMPEXP_MD_INPUT_STOP_PP,				/* input */
		E_IMPEXP_MD_STATE_STOPPING_PP,				/* new state */
		(FSM_ACTION)ImpexpMdActionStopPP),		/* action */

	E(  E_IMPEXP_MD_STATE_STOPPING_PP,				/* state */
		E_IMPEXP_MD_INPUT_POST_PROCESSING_ABORTED,	/* input */
		E_IMPEXP_MD_STATE_INIT,				/* new state */
		(FSM_ACTION)ImpexpMdActionStoppedPP),		/* action */

	E(  E_IMPEXP_MD_STATE_STOPPING_PP,				/* state */
		E_IMPEXP_MD_INPUT_POST_PROCESSING_DONE,	/* input */
		E_IMPEXP_MD_STATE_STOPPING_PP,				/* new state */
		(FSM_ACTION)ImpexpActionIgnore),		/* action */

	E(  E_IMPEXP_MD_STATE_POST_PROCESSING,				/* state */
		E_IMPEXP_MD_INPUT_POST_PROCESSING_ERROR,				/* input */
		E_IMPEXP_MD_STATE_IMPORT_DONE,				/* new state */
		(FSM_ACTION)ImpexpMdActionPpError)		/* action */


};

static FSM_ENTRY ImpexpContFsmEntries[] =
{
	E(  E_IMPEXP_CONT_STATE_INIT,					/* state */
		E_IMPEXP_CONT_INPUT_IMPORTING,				/* input */
		E_IMPEXP_CONT_STATE_IMPORTING,				/* new state */
		(FSM_ACTION)ImpexpContActionImporting ),	/* action */

	E(  E_IMPEXP_CONT_STATE_STOPPED,					/* state */
		E_IMPEXP_CONT_INPUT_IMPORTING,				/* input */
		E_IMPEXP_CONT_STATE_IMPORTING,				/* new state */
		(FSM_ACTION)ImpexpContActionImporting ),	/* action */

	E(  E_IMPEXP_CONT_STATE_IMPORTING,				/* state */
		E_IMPEXP_CONT_INPUT_IMPORT_DONE,				/* input */
		E_IMPEXP_CONT_STATE_IMPORT_DONE,				/* new state */
		(FSM_ACTION)ImpexpContActionImportDone ),		/* action */

	E(  E_IMPEXP_CONT_STATE_IMPORT_DONE,				/* state */
		E_IMPEXP_CONT_INPUT_COMPLETE,				/* input */
		E_IMPEXP_CONT_STATE_IMPORT_COMPLETE,				/* new state */
		(FSM_ACTION)ImpexpContActionImportComplete ),		/* action */

	E(  E_IMPEXP_CONT_STATE_IMPORTING,				/* state */
		E_IMPEXP_CONT_INPUT_STOP,				/* input */
		E_IMPEXP_CONT_STATE_STOPPING,				/* new state */
		(FSM_ACTION)ImpexpContActionStop),		/* action */

	E(  E_IMPEXP_CONT_STATE_STOPPING,				/* state */
		E_IMPEXP_CONT_INPUT_STOPPED,				/* input */
		E_IMPEXP_CONT_STATE_STOPPED,				/* new state */
		(FSM_ACTION)ImpexpContActionStopped)		/* action */


};
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

static SESSION_ENTRY Sessions[IMPEXP_MAX_SESSIONS];
static XCATHANDLE ImpexpCatHandle;
static XDEVMAN_USER_HANDLE DevManClient = XDEVMAN_ILLEGAL_HANDLE;
static XBOOL isDiskSuspended = XFALSE;

static XBOOL	isInitialized = XFALSE;
static XBOOL	isDisabled = XTRUE;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PKGFUNC void ImpexpDebug(void) {

	XDEBUG_DEFINE_FUNC(ImpexpDebug)

	int i;
	XUSHORT mdState;
	XUSHORT contState;

	XDEBUG_LOW_REPORT_0(0u, "--- IMPEXP Sessions ---");

	for (i=0; i<IMPEXP_MAX_SESSIONS; i++) {
		if (Sessions[i].handle != IMPEXP_HANDLE_ILLEGAL ) {
			FSM_GetState(Sessions[i].fsmMd,&mdState);
			FSM_GetState(Sessions[i].fsmCont,&contState);

			XDEBUG_LOW_REPORT_6(0u, "Entry:%d, Handle:0x%x, ProgId:%u, MdState:%s, ContState:%s, lastStat:0x%x"
				,i,Sessions[i].handle, Sessions[i].progId,
				IEType2strMdState(mdState), IEType2strContState(contState) ,Sessions[i].lastStatus);
			XDEBUG_LOW_REPORT_1(0u, "Final file size:%s",XI64ToChar(&(Sessions[i].ctmData.contentFileSize)));
			XDEBUG_LOW_REPORT_1(0u, "CTM Session handle:%u",Sessions[i].ctmData.sessionHandle);
		}
		else {
			XDEBUG_LOW_REPORT_1(0u, "Entry %d is empty",i);
		}
		XDEBUG_LOW_REPORT_0(0u, "--- --------------- ---");
	}
}

PRVFUNC void ImpexpMdActionFsmCallback(void *data, FSM_ENTRY *entry) {
	/* Y.A. WARNING: if you use the callback make sure it works with recursive action calls
	XDEBUG_DEFINE_FUNC(ImpexpMdActionFsmCallback)

	SESSION_ENTRY *session;
    session = (SESSION_ENTRY*)data;
    session->lastStatus = ImpexpSetPersistentMdState(session, entry->new_state);
	*/
}

PRVFUNC void ImpexpContActionFsmCallback(void *data, FSM_ENTRY *entry) {
	/* Y.A. WARNING: if you use the callback make sure it works with recursive action calls
	XDEBUG_DEFINE_FUNC(ImpexpContActionFsmCallback)

	SESSION_ENTRY *session;
    session = (SESSION_ENTRY*)data;
    session->lastStatus = ImpexpSetPersistentContState(session, entry->new_state);
	*/
}

PRVFUNC XSTATUS ImpexpsetPersistentState(SESSION_ENTRY *session) {

	XDEBUG_DEFINE_FUNC(ImpexpsetPersistentState)

	XSTATUS stat = X_OK;
	XUSHORT state = 0;
#ifdef XTVSER_FEATURE_PDL_DOWNLOAD_IN_RECORD_LED
	XBOOL mode;
	XUCHAR type= XUTILS_IMPEX_CALL; 
#endif

    stat = FSM_GetState(session->fsmMd,&state);
	XERR_OK_GO(stat);

	stat = ImpexpSetPersistentMdState(session, (IMPEXP_MD_STATE)state);
	XERR_OK_GO(stat);

	stat = FSM_GetState(session->fsmCont,&state);
	XERR_OK_GO(stat);

	stat = ImpexpSetPersistentContState(session, (IMPEXP_CONT_STATE)state);
	XERR_OK_GO(stat);

#ifdef XTVSER_FEATURE_PDL_DOWNLOAD_IN_RECORD_LED
	if(state== E_IMPEXP_CONT_STATE_IMPORTING)
	{
		mode = XTRUE;
		XUTIL_SetRecordLED(type, mode);
	}else
	{
		mode = XFALSE;
		XUTIL_SetRecordLED(type, mode);
	}
#endif

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpSetPersistentMdState(SESSION_ENTRY *session, IMPEXP_MD_STATE newState) {

	XDEBUG_DEFINE_FUNC(ImpexpSetPersistentMdState)

	XSTATUS stat = X_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IMPEXP_STATE_MD, newState);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpSetPersistentContState(SESSION_ENTRY *session, IMPEXP_CONT_STATE newState) {

	XDEBUG_DEFINE_FUNC(ImpexpSetPersistentContState)

	XSTATUS stat = X_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IMPEXP_STATE_CONT, newState);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}


PRVFUNC XSTATUS ImpexpGetPersistentMdState(SESSION_ENTRY *session, IMPEXP_MD_STATE *oldState) {

	XDEBUG_DEFINE_FUNC(ImpexpGetPersistentMdState)

	XSTATUS stat = X_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    XUCHAR stateChar;

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_GetPropChar(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IMPEXP_STATE_MD, &stateChar);
	XERR_OK_GO(stat);
	*oldState = (IMPEXP_MD_STATE)stateChar;
	XDEBUG_ASSERT(*oldState < E_IMPEXP_MD_STATE_LAST);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpGetPersistentContState(SESSION_ENTRY *session, IMPEXP_CONT_STATE *oldState) {

	XDEBUG_DEFINE_FUNC(ImpexpGetPersistentContState)

	XSTATUS stat = X_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    XUCHAR stateChar;

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_GetPropChar(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IMPEXP_STATE_CONT, &stateChar);
	XERR_OK_GO(stat);
	*oldState = (IMPEXP_CONT_STATE)stateChar;
	XDEBUG_ASSERT(*oldState < E_IMPEXP_CONT_STATE_LAST);

    XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void ImpexpActionIgnore(_in_out_ SESSION_ENTRY *session) {

	XDEBUG_DEFINE_FUNC(ImpexpActionIgnore)

	XDEBUG_LOW_REPORT_0(0u, "Last transition ignored");
}

PRVFUNC void ImpexpMdActionPPImmediateDone(_in_out_ SESSION_ENTRY *session) {

XDEBUG_DEFINE_FUNC(ImpexpMdActionPPImmediateDone)
	XMSG msg;

	msg.XCLASS = IMPEXP_MSG_CLASS;
	msg.XTYPE = E_IMPEXP_MSG_TYPE_PP_DONE;
	msg.IMPEXP_MSG_HANDLE = (IMPEXP_HANDLE)session->handle;
	msg.IMPEXP_MSG_STATUS = X_OK;

	session->lastStatus = IMPEXP_SendMessage(&msg);
	XERR_OK_AB_PRINT(session->lastStatus);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpMdActionImporting(_in_out_ SESSION_ENTRY *session) {
	
       XDEBUG_DEFINE_FUNC(ImpexpMdActionImporting)
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	
	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(session->lastStatus);

	/*    content file size is updated here(earlier stage) instead of updating it in ImpexpContActionImporting, 
	        in order to make it available later to fetch the property if there is error in between download(meta or content), 
	        MSP start the session newly, IMPEXP can fetch the content size, set final download file size property here  CQ870640*/
	session->lastStatus = XCATALOG_SetPropXI64(ImpexpCatHandle,progHandle,
		E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &(session->ctmData.contentFileSize));
	XERR_OK_GO(session->lastStatus);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpContActionImporting(_in_out_ SESSION_ENTRY *session) {
	
	XDEBUG_DEFINE_FUNC(ImpexpContActionImporting)
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;

	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, E_XCONTENT_STATUS_PARTIAL);
	XERR_OK_GO(session->lastStatus);

    /* get the current time for download elapsed time calculations */
	session->lastStatus = TDATE_GetCurrent (&(session->startTime));
	if (session->lastStatus == XSTATUS_NOT_AVAILABLE) {
        XDEBUG_WARNING_0(0u, "No time available, try to connect the stream cable");
		session->startTime.time = 0;
		session->lastStatus = X_OK;
	}
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_START_TIME, session->startTime.time);
	XERR_OK_GO(session->lastStatus);
	

	XDEBUG_LOW_REPORT_2(0u, "Handle:%u, Download start time:%u", session->handle, session->startTime.time);

	/* note that this call has to be after setting the final download size prop */
	session->lastStatus = PVR_ContentTransferStarted(session->progId);
	XERR_OK_GO(session->lastStatus);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpMdActionImportDone(_in_out_ SESSION_ENTRY *session) {
	
	XDEBUG_DEFINE_FUNC(ImpexpMdActionImportDone)
	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpMdActionPostProcessing(_in_out_ SESSION_ENTRY *session) {
	
	XDEBUG_DEFINE_FUNC(ImpexpMdActionPostProcessing)
	INDEX_CONVERTER_FS_INFO fsInfo;
	INDEX_CONVERTER_VERIFIER_INFO verifierInfo;
    INDEX_CONVERTER_MD_INFO mdInfo;
	XDATA fecm;
	XDATA assetId;
	XULONG assetIdLengthUlong = 0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	
	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpGetIndexObjectFilePath(session->progId, fsInfo.indexFilePath);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImepxpGetDirectoryPath(session->progId, mdInfo.mdFileDirectory);
	XERR_OK_GO(session->lastStatus);

	XI64Set(&(mdInfo.streamFileSize), &(session->ctmData.contentFileSize));

	verifierInfo.xconnection = session->xconnection;

	/* get verifeir info from the catalog */
	session->lastStatus = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(session->lastStatus);

	/* get is fecm valid */
	session->lastStatus = XCATALOG_GetPropBool(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &(verifierInfo.isFecmValid));
	XERR_OK_GO(session->lastStatus);

	/* get fecm */
	fecm.data = (XUCHAR*)verifierInfo.fecm;
	fecm.length = INDEX_CONVERTER_FECM_MAX_LENGTH;

	session->lastStatus = XCATALOG_GetPropData (ImpexpCatHandle, progHandle, E_XCATALOG_PROP_PURCHASE_PACKETS, &fecm);
	XERR_OK_GO(session->lastStatus);

	verifierInfo.fecmLength = fecm.length;

	/* get asset id */
	assetId.data = (XUCHAR*)verifierInfo.assetId;
	assetId.length = INDEX_CONVERTER_ASSET_ID_MAX_LENGTH;

	session->lastStatus = XCATALOG_GetPropData (ImpexpCatHandle, progHandle, E_XCATALOG_PROP_XTV_S_ASSET_ID, &assetId);
	XERR_OK_GO(session->lastStatus);

	//YA: because catalog doesn't return the data size in xdata there is a seperate prop
	session->lastStatus = XCATALOG_GetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH, &assetIdLengthUlong);
	XERR_OK_GO(session->lastStatus);
	verifierInfo.assetIdLength = (XUSHORT)assetIdLengthUlong;
	
    verifierInfo.oecm_type = NDS_IPTV_PDL;

	


	/* get url. This will be an empy string if no url is required to be passed to the verifier */
	strcpy((char*)verifierInfo.url, (const char *)session->pasUrl);

	verifierInfo.OECMData.data = session->OECMData.data;
	verifierInfo.OECMData.length = session->OECMData.length; 
	
	XDEBUG_LOW_REPORT_1(0u, "Index file path:%s", fsInfo.indexFilePath);
	XDEBUG_LOW_REPORT_1(0u, "Md file directory:%s", mdInfo.mdFileDirectory);
	XDEBUG_LOW_REPORT_1(0u, "Content stream size:%s", XI64ToChar(&(mdInfo.streamFileSize)));
	XDEBUG_LOW_REPORT_1(0u, "URL:%s", verifierInfo.url);
	XDEBUG_LOW_REPORT_1(0u, "AssetId:%s", verifierInfo.assetId); /* asset Id is actually a null terminated string */
	XDEBUG_LOW_REPORT_0(0u, "FECM");
	XDEBUG_LOW_REPORT_1(0u, "OECM Size = %u", verifierInfo.OECMData.length );
	XDEBUG_LOW_REPORT_1(0u, "OECM type = %lu", verifierInfo.oecm_type );
	MEM2STR_PrintBuffer(verifierInfo.fecm, verifierInfo.fecmLength);
	
	/* convert the file */
	session->lastStatus = INDEX_CONVERTER_Convert(fsInfo, verifierInfo, mdInfo, ImpexpIndexConverterCb, (void*)session->handle, (XULONG*)&session->icHandle);
	XERR_OK_GO(session->lastStatus);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpIndexConverterCb (_in_ void* tag, _in_ INDEX_CONVERTER_CALLBACK_EVENT event, _in_ XSTATUS icStat) {

	XSTATUS stat = X_OK;
	XMSG msg;

	XDEBUG_DEFINE_FUNC(ImpexpIndexConverterCb)

	XDEBUG_LOW_REPORT_2(0u, "Event:%s, icstat:0x%x", ICType2strCBEvent(event), icStat);

	switch (event) {

		case E_INDEX_CONVERTER_CALLBACK_EVENT_DONE:

			msg.XCLASS = IMPEXP_MSG_CLASS;
			msg.XTYPE = E_IMPEXP_MSG_TYPE_PP_DONE;
			msg.IMPEXP_MSG_HANDLE = (IMPEXP_HANDLE)tag;
			msg.IMPEXP_MSG_STATUS = (XLONG)icStat;

			stat = IMPEXP_SendMessage(&msg);
			XERR_OK_AB_PRINT(stat);
			break;

		case E_INDEX_CONVERTER_CALLBACK_EVENT_ABORTED:

			XERR_OK_AB_PRINT(icStat); /* we don't handle errors during stop, we want to catch them in debug */

			msg.XCLASS = IMPEXP_MSG_CLASS;
			msg.XTYPE = E_IMPEXP_MSG_TYPE_PP_ABORTED;
			msg.IMPEXP_MSG_HANDLE = (IMPEXP_HANDLE)tag;
			msg.IMPEXP_MSG_STATUS = (XLONG)icStat;

			stat = IMPEXP_SendMessage(&msg);
			XERR_OK_AB_PRINT(stat);
			break;

		case E_INDEX_CONVERTER_CALLBACK_EVENT_ERROR:

			msg.XCLASS = IMPEXP_MSG_CLASS;
			msg.XTYPE = E_IMPEXP_MSG_TYPE_PP_ERROR;
			msg.IMPEXP_MSG_HANDLE = (IMPEXP_HANDLE)tag;
			msg.IMPEXP_MSG_STATUS = (XLONG)icStat;

			stat = IMPEXP_SendMessage(&msg);
			XERR_OK_AB_PRINT(stat);
			break;


          
		default:
			XDEBUG_ASSERT_ZERO("Index Converter event undefined");
	}

	XDEBUG_EXIT_POINT;
}

PUBFUNC void Impexp_StoreUCCSInfo(_in_ void* tag, _in_ XULONG payload)
{
#ifdef XTVSER_PDL_VGV_SUPPORT
    XSTATUS  stat = XSTATUS_ERROR;
    XPROGRAM_ID progId = XPROGRAM_ID_ILLEGAL;
    XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
    XULONG temppayload = payload;
    XULONG prop_val = (-1);
    
	XDEBUG_DEFINE_FUNC(Impexp_StoreUCCSInfo)

    IMPEXP_GetProgramID((IMPEXP_HANDLE)tag, &progId);

    if(progId != XPROGRAM_ID_ILLEGAL)
    {
        ImpexpFindById(ImpexpCatHandle, &progHandle, progId);
    }
    if(progHandle != XPROGHANDLE_ILLEGAL)
    {
#if 0
        //printf("UCCS: setting is_streamable = %d and is_sideloadable = %d\n", (temppayload & IMPEXP_STREAMABLE_MASK), (payload & IMPEXP_SIDELOADABLE_MASK));
        XCATALOG_SetPropNumber(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_IS_STREAMABLE, (temppayload & IMPEXP_STREAMABLE_MASK));
        XCATALOG_SetPropNumber(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_IS_SIDELOADABLE, (payload & IMPEXP_SIDELOADABLE_MASK));
        
#else
        /*reset to false*/
        stat = XCATALOG_SetPropBool(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IS_STREAMABLE,XFALSE);

        if(stat==X_OK)
        {
            stat = XCATALOG_SetPropBool(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IS_SIDELOADABLE,XFALSE);
        }

        if(stat==X_OK)
        {            
            if((temppayload & 0x00000003)== 0x00000001)
            {
                stat = XCATALOG_SetPropBool(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IS_STREAMABLE,XTRUE);
            }
            else if((temppayload & 0x00000003)== 0x00000002)
            {
                stat = XCATALOG_SetPropBool(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IS_STREAMABLE,XTRUE);

                if(stat==X_OK)
                {
                    stat = XCATALOG_SetPropBool(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_IS_SIDELOADABLE,XTRUE);
                }
            }
        }
#endif
    }   
#endif
}

PRVFUNC void ImpexpMdActionDone(_in_out_ SESSION_ENTRY *session) {

	XDEBUG_DEFINE_FUNC(ImpexpMdActionDone)
	
             session->lastStatus = ImpexpDeleteIndexFile(session->progId);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);
	
	ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_START_PP,
		       		 E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE, X_OK);

	XDEBUG_EXIT_POINT;

	if (session->lastStatus != X_OK) {
		XDEBUG_ERROR_1(0u, "E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE called with status:%u", session->lastStatus);
		ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_START_PP,
		       		 E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE, session->lastStatus);
	}
}

PRVFUNC XSTATUS ImpexpNotifyPVRStop(SESSION_ENTRY *session) {

	XDEBUG_DEFINE_FUNC(ImpexpNotifyPVRStop)

	XSTATUS stat = X_OK;
	XTIME currentTime = XTIME_ZERO;
	XLONG elapsedTime = 0;
	XULONG previousElapsedTime = 0;
	XULONG newElapsedTime = 0;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;

	stat = TDATE_GetCurrent (&currentTime);
	if (stat == XSTATUS_NOT_AVAILABLE) {
        XDEBUG_WARNING_0(0u, "No time available, try to connect the stream cable");
		currentTime.time = 0;
		stat = X_OK;
	}
	XERR_OK_GO(stat);

    elapsedTime = TDATE_Diff(currentTime, session->startTime);
	if (elapsedTime < 0) {
		XDEBUG_ERROR_1(0u, "elapsed Time negitive:%d",elapsedTime);
		elapsedTime = 0;
	}

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_END_TIME, currentTime.time);
	XERR_OK_GO(stat);

	/* add this elapsed time to the previous elapsed time in E_XCATALOG_PROP_CIMP_DURATION*/
	stat = XCATALOG_GetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_CIMP_DURATION, &previousElapsedTime);
	XERR_OK_GO(stat);

    newElapsedTime = previousElapsedTime + (XULONG)elapsedTime;

	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_CIMP_DURATION, newElapsedTime);
	XERR_OK_GO(stat);

	XDEBUG_LOW_REPORT_5(0u, "Handle:%u, current time:%u, prev elapsed time:%u , elapsed time:%d [Sec], new elapsed time:%u",
		session->handle, currentTime.time, previousElapsedTime, elapsedTime, newElapsedTime);

	stat = PVR_ContentTransferStopped(session->progId);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

PRVFUNC void ImpexpContActionImportDone(_in_out_ SESSION_ENTRY *session) {
	
	
	XDEBUG_DEFINE_FUNC(ImpexpContActionImportDone)	
	XI64 origSize;
	XI64 currentSize;
	XCHAR filePath[IMPEXP_MAX_FILE_PATH_LENGTH];

	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpNotifyPVRStop(session);
	XERR_OK_GO(session->lastStatus);

	/* if all bytes have arrived, goto complete state */
	XI64Set(&origSize, &(session->ctmData.contentFileSize));

	session->lastStatus = ImpexpGetContentFilePath(session->progId, filePath);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = IMPEXP_GetFileSizeBytes(filePath, &currentSize);
	XERR_OK_GO(session->lastStatus);

	XDEBUG_LOW_REPORT_1(0u, "original size:%s",XI64ToChar(&origSize));
	XDEBUG_LOW_REPORT_1(0u, "current size:%s",XI64ToChar(&currentSize));

	/* CQ241863: need to go to complete in any case
	if (XI64GE(&currentSize,&origSize) == XTRUE)
	*/
	{

	session->lastStatus = ImpexpFsmInput (session, session -> fsmCont, E_IMPEXP_CONT_INPUT_COMPLETE);
	XERR_OK_GO(session->lastStatus);

		/* if current size passed original file size: print warning */
		if (XI64Equal(&currentSize,&origSize) == XFALSE) {
			/* you shouldn't use XI64ToChar more than once in a line */
			XDEBUG_WARNING_2(0u, "Import progId:%d current:%s is more than the original size",
				session->progId, XI64ToChar(&currentSize));
			XDEBUG_WARNING_1(0u, "original size:%s",XI64ToChar(&origSize));
		}
	}

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpContActionImportComplete(_in_out_ SESSION_ENTRY *session) {
	
	
	XDEBUG_DEFINE_FUNC(ImpexpContActionImportComplete)	
	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

    	session->lastStatus = PVR_ContentTransferComplete(session->progId);
	XERR_OK_GO(session->lastStatus);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpContActionStop(_in_out_ SESSION_ENTRY *session)
{
	XDEBUG_DEFINE_FUNC(ImpexpContActionStop)

	
	XSTATUS stat = X_OK;
	XMSG msg;

	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	msg.XCLASS = IMPEXP_MSG_CLASS;
	msg.XTYPE = E_IMPEXP_MSG_TYPE_CONT_STOP;
	msg.IMPEXP_MSG_HANDLE = session->handle;

	stat = IMPEXP_SendMessage(&msg);
	XERR_OK_AB_PRINT(stat);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpContActionStopped(_in_out_ SESSION_ENTRY *session)
{
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	
	
	XDEBUG_DEFINE_FUNC(ImpexpContActionStopped)	
	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpNotifyPVRStop(session);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED);
	XERR_OK_GO(session->lastStatus);

	ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_STOP_CONT,
					   E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED, X_OK);

	XDEBUG_EXIT_POINT;

	if (session->lastStatus != X_OK) {
		XDEBUG_ERROR_1(0u, "E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED called with status:%u", session->lastStatus);
		ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_STOP_CONT,
					   E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED, session->lastStatus);
	}
}

PRVFUNC void ImpexpMdActionStop(_in_out_ SESSION_ENTRY *session)
{
	XDEBUG_DEFINE_FUNC(ImpexpMdActionStop)

	
	XSTATUS stat = X_OK;
	XMSG msg;

	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	msg.XCLASS = IMPEXP_MSG_CLASS;
	msg.XTYPE = E_IMPEXP_MSG_TYPE_MD_STOP;
	msg.IMPEXP_MSG_HANDLE = session->handle;

	stat = IMPEXP_SendMessage(&msg);
	XERR_OK_AB_PRINT(stat);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpMdActionStopPP(_in_out_ SESSION_ENTRY *session)
{
	XDEBUG_DEFINE_FUNC(ImpexpMdActionStopPP)

	
	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = INDEX_CONVERTER_Abort(session->icHandle);
	XERR_OK_GO(session->lastStatus);

	XDEBUG_EXIT_POINT;
}

PRVFUNC void ImpexpMdActionStopped(_in_out_ SESSION_ENTRY *session)
{
	XDEBUG_DEFINE_FUNC(ImpexpMdActionStopped)

	
	session->lastStatus = ImpexpDeleteIndexFile(session->progId);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_STOP_MD,
					   E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED, X_OK);

	XDEBUG_EXIT_POINT;

	if (session->lastStatus != X_OK) {
		XDEBUG_ERROR_1(0u, "E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED called with status:%u", session->lastStatus);
		ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_STOP_MD,
					   E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED, session->lastStatus);
	}
}

PRVFUNC XSTATUS ImpexpDeleteIndexFile(_in_ XPROGRAM_ID  progId)
{
	XDEBUG_DEFINE_FUNC(ImpexpDeleteIndexFile)

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
    INDEX_CONVERTER_FS_INFO fsInfo;

	stat = ImpexpGetIndexObjectFilePath(progId, fsInfo.indexFilePath);
	XERR_OK_GO(stat);

	xtvfsStat = XTVFS_Delete((char*)fsInfo.indexFilePath);
	/* if file doesn't exist: this is not an error, suspend could happen before there is a file */
	if (xtvfsStat == XTVFS_E_NOENT) {
		xtvfsStat = XTVFS_SUCCEED;
	}
	if (xtvfsStat != XTVFS_SUCCEED) {
		stat = X_ERROR;
		XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC void ImpexpMdActionStoppedPP(_in_out_ SESSION_ENTRY *session)
{
	XDEBUG_DEFINE_FUNC(ImpexpMdActionStoppedPP)

	
	session->lastStatus = ImpexpDeleteIndexFile(session->progId);
	XERR_OK_GO(session->lastStatus);

	session->lastStatus = ImpexpsetPersistentState(session);
	XERR_OK_GO(session->lastStatus);

	ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_STOP_PP,
					   E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED, X_OK);

	XDEBUG_EXIT_POINT;

	if (session->lastStatus != X_OK) {
		XDEBUG_ERROR_1(0u, "E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED called with status:%u", session->lastStatus);
		ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_STOP_PP,
					   E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED, session->lastStatus);
	}
}

PRVFUNC void ImpexpMdActionPpError(_in_out_ SESSION_ENTRY *session)
{
	XDEBUG_DEFINE_FUNC(ImpexpMdActionPpError)

	XSTATUS ppError = X_OK;

	/* the last status contains the PP returned error */
	ppError = session->lastStatus;

	session->lastStatus = ImpexpsetPersistentState(session);
	session->lastStatus = X_OK; /* don't check error, we want to call callback in every case */

	ImpexpCallCallback(session, E_IMPEXP_CALLBACK_TYPE_START_PP,
					   E_IMPEXP_SESSION_CALLBACK_EVENT_PP_ERROR, ppError);

	XDEBUG_ERROR_2(0u, "IMPEXP returned error:0x%x, handle:0x%x", ppError, session->handle);

}

PRVFUNC void ImpexpCallCallback(SESSION_ENTRY *session, IMPEXP_CALLBACK_TYPE type, IMPEXP_SESSION_CALLBACK_EVENT event, XSTATUS stat)
{

	XDEBUG_DEFINE_FUNC(ImpexpCallCallback)

	XDEBUG_LOW_REPORT_2(0u, "Event:%s, Status:%d", IEType2strCbEvent(event), stat);

	if (session->callBackTable[type] != IMPEXP_SESSION_CALLBACK_ILLEGAL) {
		session->callBackTable[type] (session->handle, event, stat, session->tags[type]);
	} else if (session->callBackTable[E_IMPEXP_CALLBACK_TYPE_DEFAULT] != IMPEXP_SESSION_CALLBACK_ILLEGAL) {
        session->callBackTable[E_IMPEXP_CALLBACK_TYPE_DEFAULT] (session->handle, event, stat, session->tags[E_IMPEXP_CALLBACK_TYPE_DEFAULT]);
	}
}

PRVFUNC XSTATUS ImpexpInitCatalogView() {
	
	
	XDEBUG_DEFINE_FUNC(ImpexpInitCatalogView)	
	XSTATUS stat = X_OK;

	stat = XCATALOG_Open (&ImpexpCatHandle, (XUCHAR*)"IMPEXP");
	XERR_OK_AB_PRINT(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpCloseCatalogView() {

	XDEBUG_DEFINE_FUNC(ImpexpCloseCatalogView)

	XSTATUS stat = X_OK;

	if (ImpexpCatHandle != XCATHANDLE_ILLEGAL) {
		stat = XCATALOG_Close (ImpexpCatHandle);
		XERR_OK_AB_PRINT(stat);
	}
        XDEBUG_EXIT_POINT;
	return stat;
}

PUBFUNC XSTATUS IMPEXP_Init() {

	XDEBUG_DEFINE_FUNC(IMPEXP_Init)

	
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR; /* should be initialized to X_ERROR in case lockStat = ImpexpLock() won't be called */
	FSM_INIT	initMd; /* FSM initialization structure */
	FSM_INIT	initCont; /* FSM initialization structure */
    int num = 0;

	#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
		stat = XDEBUG_REGISTER(IMPEXP, XFALSE, NORMAL_DEBUG, IMPEXP_VersionString, XDEBUG_UNIT_TEST_NONE);
	#else
		stat = XDEBUG_REGISTER(IMPEXP, XTRUE, NORMAL_DEBUG, IMPEXP_VersionString, XDEBUG_UNIT_TEST_NONE);
	#endif
	if (stat != XSTATUS_OK)
	{
		XDEBUG_WARNING_1(0u, "BGTASK_Init: XDEBUG_REGISTER failed (status = %d)", stat);
	}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	sync_data.sem_handle = XNULL;
	sync_data.allow_task_reentrance = XTRUE;
	sync_data.current_task_id = 0xFFFF;
	sync_data.num_entrees = 0;
#endif


	XDEBUG_APIENTER_0(0u, "(void)");
	stat = ImpexpInitLock();
	XERR_OK_AB_PRINT(stat);

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	XDEBUG_LOW_REPORT_0(0u, "testing TRACE LEVEL 1 debug");
	XDEBUG_HIGH_REPORT_0(0u, "testing TRACE LEVEL 2 debug");
	
	

	/* init data structor */
	memset( Sessions, 0, sizeof(SESSION_ENTRY) * IMPEXP_MAX_SESSIONS );

	for( num = 0; num < IMPEXP_MAX_SESSIONS; num++ )
	{
  		/* create an associated finite state machine per item */
  		memset( &initMd, 0, sizeof(FSM_INIT) );
		memset( &initCont, 0, sizeof(FSM_INIT) );

  		initMd.num_entries  = XELEMENTS(ImpexpMdFsmEntries);
  		initMd.entries      = ImpexpMdFsmEntries;
  		initMd.data		  = (void *)(&(Sessions[ num ]));

		initCont.num_entries  = XELEMENTS(ImpexpContFsmEntries);
  		initCont.entries      = ImpexpContFsmEntries;
  		initCont.data		  = (void *)(&(Sessions[ num ]));

        /* name for TRACE. max 19 chars! see init.name declaration */
		sprintf( (char *)initMd.name, "IMPEXP_MD(%3d)0x%03X", num, (unsigned int)initMd.data );
		sprintf( (char *)initCont.name, "IMPEXP_CT(%3d)0x%03X", num, (unsigned int)initCont.data);

		/* FSM callback. TRACE (if it is necessary) and check errors */
		initMd.callback = ImpexpMdActionFsmCallback;
		initCont.callback = ImpexpContActionFsmCallback;

  		Sessions[ num ].fsmMd = FSM_Init( &initMd );
		Sessions[ num ].fsmCont = FSM_Init( &initCont );

		ImpexpClearSessionEntry(&Sessions[num]);

	}

	/* task creation must be done at boot time */
	stat = INDEX_CONVERTER_Init();
	XERR_OK_AB_PRINT(stat);

#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 
	stat=IMPEXPMONITOR_Init();
	XERR_OK_AB_PRINT(stat);
#endif/*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/
	ImpexpDebug();

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PUBFUNC XSTATUS IMPEXP_EnterMode(
	_in_	XSYSTEM_MODE_BITMASK	mode,
	_in_	XSYSTEM_MODE_ACTION 	action,
	_in_	XINIT_CHANGE_MODE_CALLBACK cb,
	_in_	XULONG tag) {

	XDEBUG_DEFINE_FUNC(IMPEXP_EnterMode)

	XSTATUS stat = X_OK;

	switch (mode) {
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_PREPARE) {
				isDisabled = XTRUE;
				if (isInitialized) {
					stat = ImpexpFullPvrTerm();
					isInitialized = XFALSE;
				}
			}
			break;
		case SYSTEM_MODE_FULL_PVR:
			if (action == E_XMODE_ACTION_PREPARE) {
				isDiskSuspended = XFALSE;
				/* register as a client of XDEVMAN */
				if (DevManClient == XDEVMAN_ILLEGAL_HANDLE) {
					stat = XDEVMAN_AddDevicesNativeUser ((XCHAR *)"IMPEXP", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,
														 ImpexpXDevmanCallback, 0, &DevManClient);
					XERR_OK_AB_PRINT(stat);
				}
			}
			else if (action == E_XMODE_ACTION_RUN) {
				if (!isInitialized) {
					/* init PVR mode */
					stat = ImpexpFullPvrInit();
					if(stat== X_OK)
					{
					#ifdef XTVSER_FEATURE_HDD_EXTENDER
						stat = eHDDMGR_Init();
					#endif	
					}
					isInitialized = XTRUE;
				}
				isDisabled = XFALSE;
			}
			break;
	}

	XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}

PUBFUNC XSTATUS IMPEXP_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag) {

	XDEBUG_DEFINE_FUNC(IMPEXP_StopDeviceActivity)

	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_Term() {
		
	XDEBUG_DEFINE_FUNC(IMPEXP_Term)
	XSTATUS stat = X_OK;
	
	XDEBUG_APIENTER_0(0u, "(void)");
	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	
	/*XDEBUG_EXIT_POINT;*/
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpFullPvrInit() {

	XDEBUG_DEFINE_FUNC(ImpexpFullPvrInit)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR; /* should be initialized to X_ERROR in case lockStat = ImpexpLock() won't be called */

	stat = ImpexpInitLock();
	XERR_OK_AB_PRINT(stat);

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	/*We will need the disk for the following code*/
	stat = IMPEXP_DevicePowerNeed(XTRUE);
	XERR_OK_AB_PRINT(stat);
	stat = ImpexpInitCatalogView();
	XERR_OK_AB_PRINT(stat);

	/* Handle power failure recovery*/
	stat = ImpexpPowerFailureRecovery();
	XERR_OK_AB_PRINT(stat);

	/*End of initialization so disk is not needed*/
	 stat = IMPEXP_DevicePowerNeed(XFALSE);
	 XERR_OK_AB_PRINT(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpFullPvrTerm() {

	XDEBUG_DEFINE_FUNC(ImpexpFullPvrTerm)
	XSTATUS stat = X_OK;
    int i = 0;

	XSTATUS lockStat = X_ERROR; /* should be initialized to X_ERROR in case lockStat = ImpexpLock() won't be called */

	stat = ImpexpInitLock();
	XERR_OK_AB_PRINT(stat);

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);


	stat = INDEX_CONVERTER_Term();

	stat = ImpexpCloseCatalogView();

/* CQ 1918672 - Intermittently, Box Crash during USB safe removal*/
	for (i=0; i<IMPEXP_MAX_SESSIONS; i++) {
		if (Sessions[i].handle != IMPEXP_HANDLE_ILLEGAL ) {		
			ImpexpClearSessionEntry(&Sessions[i]);
		}
	}

    if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) {
		stat = XDEVMAN_RemoveDevicesUser (DevManClient, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL );
		XERR_OK_AB_PRINT(stat);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
		DevManClient = XDEVMAN_ILLEGAL_HANDLE;
#endif
	
	}
	XDEBUG_EXIT_POINT;
	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}
/*===========================================================================*/

PRVFUNC int ImpexpFindFreeSessionEntry() {

	XDEBUG_DEFINE_FUNC(ImpexpFindFreeSessionEntry)

	int i;
	int ret = IMPEXP_ILLEGAL_SESSION_ENTRY;

	for (i=0; i<IMPEXP_MAX_SESSIONS; i++) {
		if (Sessions[i].handle == IMPEXP_HANDLE_ILLEGAL ) {
			ret = i;
			break;
		}
    }
	return ret;
}

PRVFUNC int ImpexpGetSessionCount(void) 
{
	XDEBUG_DEFINE_FUNC(ImpexpGetSessionCount)

	int i;
	int ret = 0;

	for (i=0; i<IMPEXP_MAX_SESSIONS; i++) {
		if (Sessions[i].handle != IMPEXP_HANDLE_ILLEGAL ) {		
			ret++;
		}
	}
	return ret;
}

PRVFUNC XSTATUS ImpexpCreateNewSessionEntry(_in_ XPROGRAM_ID progId, _out_  IMPEXP_HANDLE * handle,
											_in_ IMPEXP_SESSION_CALLBACK callBack, _in_ void* tag) {

	XDEBUG_DEFINE_FUNC(ImpexpCreateNewSessionEntry)

	
	XSTATUS stat = X_OK;
	int newEntry = IMPEXP_ILLEGAL_SESSION_ENTRY;
	IMPEXP_MD_STATE mdStateFromCatalog;
	IMPEXP_CONT_STATE contStateFromCatalog;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	int i;

	/* 2 sessions on the same prog id are not allowed */
	for (i=0; i<IMPEXP_MAX_SESSIONS; i++) {
		if (Sessions[i].handle != IMPEXP_HANDLE_ILLEGAL ) {
			if (Sessions[i].progId == progId) {
				stat = IMPEXP_ERR_DUPLICATE_PROG_ID;
				XERR_OK_GO(stat);
			}
		}
	}

	newEntry = ImpexpFindFreeSessionEntry();
	if (newEntry == IMPEXP_ILLEGAL_SESSION_ENTRY) {
		stat = IMPEXP_ERR_OUT_OF_HANDLES;
		XERR_OK_GO(stat);
	}

	*handle = CREATE_SESSION_HANDLE(newEntry,progId);

	Sessions[newEntry].handle = *handle;
	Sessions[newEntry].progId = progId;
	Sessions[newEntry].callBackTable[E_IMPEXP_CALLBACK_TYPE_DEFAULT] = callBack;
	Sessions[newEntry].tags[E_IMPEXP_CALLBACK_TYPE_DEFAULT] = tag;
	/*The following line is an indicator to impexp verfier for not passing any PAS descriptor*/
	Sessions[newEntry].pasUrl[0]='\0';

	/* Reset the OECM data field to NULL */
	Sessions[newEntry].OECMData.data = NULL;
	Sessions[newEntry].OECMData.length = 0;
	
	stat = ImpexpGetPersistentMdState(&Sessions[newEntry], &mdStateFromCatalog);
	XERR_OK_GO(stat);

	FSM_SetState(Sessions[newEntry].fsmMd, mdStateFromCatalog);

	stat = ImpexpGetPersistentContState(&Sessions[newEntry], &contStateFromCatalog);
	XERR_OK_GO(stat);

	FSM_SetState(Sessions[newEntry].fsmCont, contStateFromCatalog);

	/*updating the impexp session content file size, incase of error in between download, MSP start the session newly
	    if the metadata import is done, IMPEXP needs to fetch the content size  CQ870640 */
	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_GetPropXI64(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES, &(Sessions[newEntry].ctmData.contentFileSize));
	XERR_GO(stat == XSTATUS_OK);

	Sessions[newEntry].ctmData.sessionHandle = CTM_SESSION_HANDLE_ILLEGAL;
	
	XDEBUG_EXIT_POINT;
	
	XDEBUG_LOW_REPORT_2(0u, "file size:%s, stat:0x%x",XI64ToChar(&(Sessions[i].ctmData.contentFileSize)), stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpInitLock()
{
	XDEBUG_DEFINE_FUNC(ImpexpInitLock)

	
	XSTATUS stat = X_OK;
#ifdef USE_OSAL_INTERFACE_API

    if(OSAL_STATUS_OK != OSAL_CreateMutex(&impexp_mutex, XNULL))
    {
        stat = X_ERROR;
    }
#else
    int portingStatus;

#ifndef XTVSER_FEATURE_SAFE_REMOVAL

	sync_data.sem_handle = XNULL;
#endif
	sync_data.allow_task_reentrance = XTRUE;
	sync_data.current_task_id = 0xFFFF;
	sync_data.num_entrees = 0;
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	if (sync_data.sem_handle  == XNULL )
	{
#endif
#ifndef SEM_DEBUG
	portingStatus = X_NDS_OS_CreateSemaphore ( &sync_data.sem_handle, 1 );
#else
	portingStatus = X_NDS_OS_CreateSemaphore ( &sync_data.sem_handle, 1, "IMPEXP_Sem" );
#endif

	
	if (portingStatus != X_NDS_OS_STATUS_OK)
	{
		stat = X_ERROR;
	}
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
	}
#endif
#endif
	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);

	return stat;
}

/* allow the same task to lock more than once */
PRVFUNC XSTATUS ImpexpLock(void) {
	

	XDEBUG_DEFINE_FUNC(ImpexpLock)

	XSTATUS stat = X_OK;

#ifdef USE_OSAL_INTERFACE_API
    if(OSAL_STATUS_OK != OSAL_LOCK_MUTEX(impexp_mutex))
    {
        stat = X_ERROR;
    }
#else
	int portingStatus;

	if( sync_data.current_task_id == X_NDS_OS_Get_Task_Handle() )
	{
		XDEBUG_ASSERT( sync_data.allow_task_reentrance );
		XDEBUG_ASSERT( sync_data.num_entrees > 0 );
	}
	else
	{
		portingStatus = X_NDS_OS_RequestSemaphore( sync_data.sem_handle );
		if (portingStatus != X_NDS_OS_STATUS_OK)
		{
			stat = X_ERROR;
			XERR_OK_AB_PRINT(stat);
		}
		sync_data.current_task_id = X_NDS_OS_Get_Task_Handle();
	}
	sync_data.num_entrees++;
#endif
	XDEBUG_EXIT_POINT;
	return stat;
}

/* allow the same task to lock more than once */
PRVFUNC XSTATUS ImpexpUnLock(void) {

	XDEBUG_DEFINE_FUNC(ImpexpUnLock)

	XSTATUS stat = X_OK;
  
#ifdef USE_OSAL_INTERFACE_API
    if(OSAL_STATUS_OK != OSAL_UNLOCK_MUTEX(impexp_mutex))
    {
        stat = X_ERROR;
    }
#else
   	int portingStatus;
	XDEBUG_ASSERT( sync_data.num_entrees > 0 );
	sync_data.num_entrees--;
	if(sync_data.num_entrees == 0)
	{
		/* that is currently the definition of illegal task in xporting.h */
		sync_data.current_task_id = 0;
		portingStatus = X_NDS_OS_ReleaseSemaphore(sync_data.sem_handle);
		if (portingStatus != X_NDS_OS_STATUS_OK)
		{
			stat = X_ERROR;
			XERR_OK_AB_PRINT(stat);
		}
	}
#endif
	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_SessionStart(_in_ XPROGRAM_ID progId,
									_in_ IMPEXP_SESSION_CALLBACK callBack, _in_ void* tag,
									_out_  IMPEXP_HANDLE * handle ) {

	XDEBUG_DEFINE_FUNC(IMPEXP_SessionStart)

	
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	SESSION_ENTRY *session;

#ifdef XTVSER_FEATURE_PMON_ON 
	//plog
	XBOOL isEncripted = XFALSE;
	XUCHAR 	url[XCATALOG_MAX_CONTENT_SRC_URL_LEN];	
#endif


	XDEBUG_APIENTER_1(0u,"(XPROGRAM_ID:%d, IMPEXP_SESSION_CALLBACK:-, void*:-)", progId);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);
			
	stat = IMPEXP_DevicePowerNeed(XTRUE);

	stat = ImpexpCreateNewSessionEntry(progId, handle, callBack, tag);
	XERR_OK_GO(stat);

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD);
	XERR_OK_GO(stat);

	stat = PVR_CreateTransferDirectory(progId);
	if (stat == XSTATUS_ALREADY_EXIST) { /* in case of resume: file exists, this is not an error */
		stat = X_OK;
	}
	XERR_OK_GO(stat);

#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY /*DvrLite Modifications*/
        stat = PVR_SetPlayability(ImpexpCatHandle, progId);
  	 XERR_OK_GO(stat);
#endif	/* XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY */

	ImpexpDebug();

	XDEBUG_EXIT_POINT;

	/* if there was an error, make sure that the session is cleared if it was already opened */
	if (stat != X_OK) {
		if (ImpexpGetSessionFromHandle(*handle, &session) == X_OK) {
			ImpexpClearSessionEntry (session);
			ImpexpDebug();
		}

		stat = IMPEXP_DevicePowerNeed(XFALSE);	
	}

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

#ifdef XTVSER_FEATURE_PMON_ON
	PERFORMANCE_IMPORT_SESSION_START(progId);

	stat = XCATALOG_GetPropBool(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &(isEncripted));
	stat = XCATALOG_GetPropString (ImpexpCatHandle,progHandle, E_XCATALOG_PROP_CONTENT_SRC_URL, url);
	PERFORMANCE_DOWNLOAD_INFO(progId, isEncripted, url);
#endif

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(IMPEXP_HANDLE*:%d)", stat, *handle);

	return stat;
}

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

PUBFUNC XSTATUS IMPEXP_AssignDisklabel(_in_  XRCM_JOB_HANDLE  job,
                                                     _in_ XPROGRAM_ID progId ){

XDEBUG_DEFINE_FUNC(IMPEXP_AssignDisklabel)

XSTATUS stat = X_OK;

stat = PVR_AssignDiskLabel(job,progId);

XERR_OK_GO(stat);

XDEBUG_EXIT_POINT;
return stat;

}

#endif

PRVFUNC void ImpexpClearSessionEntry(SESSION_ENTRY *session) {

	XDEBUG_DEFINE_FUNC(ImpexpClearSessionEntry)

	int i = 0;

	session->handle = IMPEXP_HANDLE_ILLEGAL ;
	session->progId = XPROGRAM_ID_ILLEGAL;
	FSM_SetState(session->fsmMd, E_IMPEXP_MD_STATE_INIT );
	FSM_SetState(session->fsmCont, E_IMPEXP_CONT_STATE_INIT );
	session->lastStatus = X_OK;
	for (i=0; i<E_IMPEXP_CALLBACK_TYPE_LAST; i++) {
        session->callBackTable[i] = IMPEXP_SESSION_CALLBACK_ILLEGAL;
	}
	session->xconnection = XCONNECTION_INVALID;

	session->ctmData.sessionHandle = CTM_SESSION_HANDLE_ILLEGAL;
	XI64SetLong(&(session->ctmData.contentFileSize),0,0);

	session->startTime.milli = 0;
	session->startTime.time = 0;
}


PRVFUNC XSTATUS ImpexpGetSessionFromHandle(IMPEXP_HANDLE handle, SESSION_ENTRY **session) {

	XDEBUG_DEFINE_FUNC(ImpexpGetSessionFromHandle)
	XSTATUS stat = X_OK;

	stat = ImpexpValidateHandle(handle);
	XERR_OK_GO(stat);

	*session = &(Sessions[GET_SESSION_HANDLE_ENTRY(handle)]);

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpValidateHandle(IMPEXP_HANDLE handle) {

	XDEBUG_DEFINE_FUNC(ImpexpValidateHandle)

	XSTATUS stat = X_OK;

	if ((handle == IMPEXP_HANDLE_ILLEGAL )
		|| (GET_SESSION_HANDLE_ENTRY(handle) >= IMPEXP_MAX_SESSIONS)
		|| (Sessions[GET_SESSION_HANDLE_ENTRY(handle)].handle != handle)) {
			stat = IMPEXP_ERR_INVALID_HANDLE;
			XERR_OK_GO(stat);
	}

	XDEBUG_EXIT_POINT;
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_SessionSetPASUrl (_in_ IMPEXP_HANDLE handle, _in_ XUCHAR * PASUrl)
{

	XDEBUG_DEFINE_FUNC(IMPEXP_SessionSetPASUrl)
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d, XUCHAR*:-)", handle);
	if(!PASUrl || (strlen((const char *)PASUrl) > INDEX_CONVERTER_URL_MAX_LENGTH)|| handle == IMPEXP_HANDLE_ILLEGAL )
	{
		stat = XSTATUS_PARAM_ERROR;
		return stat;
	}

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	if(stat == X_OK && lockStat == X_OK)
	{
		strcpy((char *)session->pasUrl, (const char *)PASUrl);
	}


	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PUBFUNC XSTATUS IMPEXP_SessionSetOECMInfo ( _in_ IMPEXP_HANDLE handle, _in_ XCDATA *pData)
{
	XDEBUG_DEFINE_FUNC(IMPEXP_SessionSetOECMInfo)
	
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	if ( (handle == IMPEXP_HANDLE_ILLEGAL) || (pData == NULL) ||\
		(pData->data == NULL) || (pData->length == 0) )
	{
		stat = XSTATUS_PARAM_ERROR;
		return stat;
	}

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	if(stat == X_OK && lockStat == X_OK)
	{
		session->OECMData.data = pData->data;
		session->OECMData.length = pData->length;
	}

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_SessionEnd(_in_ IMPEXP_HANDLE handle) {

	XDEBUG_DEFINE_FUNC(IMPEXP_SessionEnd)

	
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	XTIME currentTime = XTIME_ZERO;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = TDATE_GetCurrent (&currentTime);
	if (stat == XSTATUS_NOT_AVAILABLE) {
        XDEBUG_WARNING_0(0u,"No time available, try to connect the stream cable");
		currentTime.time = 0;
		stat = X_OK;
	}
	XERR_OK_GO(stat);
		
	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	//plog
#ifdef XTVSER_FEATURE_PMON_ON
	PERFORMANCE_IMPORT_SESSION_END(session->progId);
	PERFORMANCE_DOWNLOAD_CONTENT_INFO(session->progId, session->ctmData.contentFileSize );
#endif
	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(stat);

	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_END_TIME, currentTime.time);
	XERR_OK_GO(stat);

	ImpexpClearSessionEntry(session);
	ImpexpDebug();

	XDEBUG_EXIT_POINT;

	/* if there was an error, make sure that the session is cleared */
	if (stat != X_OK) {
		if (ImpexpGetSessionFromHandle(handle,&session) == X_OK) {
			ImpexpClearSessionEntry (session);
			XDEBUG_ERROR_1(0u, "session closed with error. stat:%u", stat);			
			ImpexpDebug();
		}
	}

	stat = IMPEXP_DevicePowerNeed(XFALSE);

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpFsmInput( _in_ SESSION_ENTRY* session, _in_ XHANDLE fsm_h, _in_ XUSHORT input) {

	XDEBUG_DEFINE_FUNC(ImpexpFsmInput)
	XSTATUS stat = X_OK;

	stat = FSM_Input(fsm_h,input);
	XERR_OK_GO(stat);

	stat = session->lastStatus;
	session->lastStatus = X_OK;
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	ImpexpDebug();
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_MD_StartingImport(_in_ IMPEXP_HANDLE handle,
										 _in_ XI64 contentFileSize) {

	XDEBUG_DEFINE_FUNC(IMPEXP_MD_StartingImport)
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_3(0u,"(IMPEXP_HANDLE:%d, XI64:[0x%x, 0x%x])", handle, contentFileSize.DontUseIt[0], contentFileSize.DontUseIt[1]);
	lockStat = ImpexpLock();
	XERR_OK_GO(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	XI64Set(&(session->ctmData.contentFileSize),&contentFileSize);

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_IMPORTING);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_CONT_StartingImport(_in_ IMPEXP_HANDLE handle,
										   _in_ CTM_SESSION_HANDLE ctmHandle,
										   _in_ XI64 contentFileSize)
{

	XDEBUG_DEFINE_FUNC(IMPEXP_CONT_StartingImport)
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_4(0u,"(IMPEXP_HANDLE:%d, CTM_SESSION_HANDLE:%d, XI64:[0x%x, 0x%x])", handle, ctmHandle, contentFileSize.DontUseIt[0], contentFileSize.DontUseIt[1]);

	lockStat = ImpexpLock();
	XERR_OK_GO(lockStat);


	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

       if(!(XI64Equal(&(session->ctmData.contentFileSize), &contentFileSize)))  {
             XDEBUG_ERROR_2(0u, "content file size mismatch from catalog to TOC, catalog value:%s, TOC value:%s\n", 
			 	                 XI64ToChar(&(session->ctmData.contentFileSize)), XI64ToChar(&contentFileSize));
       }
	XI64Set(&(session->ctmData.contentFileSize),&contentFileSize);
	session->ctmData.sessionHandle = ctmHandle;

	stat = ImpexpFsmInput (session, session -> fsmCont, E_IMPEXP_CONT_INPUT_IMPORTING);
	XERR_OK_GO(stat);

#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 
	stat=IMPEXPMONITOR_DownloadStarted(handle);
	XERR_OK_GO(stat);
#endif/*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	
#ifdef XTVSER_FEATURE_PMON_ON
	/*PMON*/
	PMON_PERF_CONTENT_START(session->progId)
#endif
	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_MD_FinishedImport(_in_ IMPEXP_HANDLE handle) {

	XDEBUG_DEFINE_FUNC(IMPEXP_MD_FinishedImport)
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_IMPORT_DONE);
	XERR_OK_GO(stat);


	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_CONT_FinishedImport(_in_ IMPEXP_HANDLE handle) {

	XDEBUG_DEFINE_FUNC(IMPEXP_CONT_FinishedImport)
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 
	IMPEXPMONITOR_DownloadStop(handle);
#endif /*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/
		
	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = ImpexpFsmInput (session, session -> fsmCont, E_IMPEXP_CONT_INPUT_IMPORT_DONE);
	XERR_OK_GO(stat);


	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	//plog
#ifdef XTVSER_FEATURE_PMON_ON

   	PMON_PERF_DOWNLOAD_INFO(progId, isEncripted, url);	
#endif
	
	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_MD_GetDownloadInfo(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_MD_INFO * info)
{

	XDEBUG_DEFINE_FUNC(IMPEXP_MD_GetDownloadInfo)
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;	
	
	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);	

	stat = ImpexpGetIndexObjectFilePath(session->progId,info->fullPath);
	XDEBUG_LOW_REPORT_2(0u, "handle:0x%x, path:%s",handle,info->fullPath);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(IMPEXP_MD_INFO*:[fullPath:%s])", stat, info->fullPath);
	return stat;
}

PRVFUNC XSTATUS ImepxpGetDirectoryPath(XPROGRAM_ID progId, XCHAR* path) {

	XDEBUG_DEFINE_FUNC(ImepxpGetDirectoryPath)

	
	XSTATUS stat = X_OK;
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
	XUCHAR directory[IMPEXP_MAX_FILE_PATH_LENGTH];
#endif
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;


	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, progId);
	XERR_OK_GO(stat);



#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK

    stat = XCATALOG_GetPropString(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_FULL_FILE_PATH,(XUCHAR *)path);
    XERR_OK_GO(stat);

#else
	stat = CATALOG_GetProgramFileName(ImpexpCatHandle, progHandle, directory);
	XERR_OK_GO(stat);
	sprintf((char*)path,"A:\\%s",directory);
#endif

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpGetIndexObjectFilePath(XPROGRAM_ID progId, XCHAR* path) {

	XDEBUG_DEFINE_FUNC(ImpexpGetIndexObjectFilePath)

	
	XSTATUS stat = X_OK;

	stat = ImepxpGetDirectoryPath(progId, path);
	XERR_OK_GO(stat);

    strcat((char*)path, "\\indexobj.nff");

	XDEBUG_EXIT_POINT;
	return stat;
}

PRVFUNC XSTATUS ImpexpGetContentFilePath(XPROGRAM_ID progId, XCHAR* path) {

	XDEBUG_DEFINE_FUNC(ImpexpGetContentFilePath)

	XSTATUS stat = X_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	XUCHAR directory[IMPEXP_MAX_FILE_PATH_LENGTH];

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, progId);
	XERR_OK_GO(stat);       

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK                
        stat = XCATALOG_GetPropString(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_FULL_FILE_PATH,(XUCHAR *)directory);
        XERR_OK_GO(stat);                
#else
        stat = CATALOG_GetProgramFileName(ImpexpCatHandle, progHandle, directory);
        XERR_OK_GO(stat);
#endif

	sprintf((char*)path,"%s\\%s.str",directory,directory);

#ifdef XTVSER_CONFIG_MW_NDS_CORE
	sprintf((char*)path,"%s\\stream.str",directory);
#endif

	XDEBUG_EXIT_POINT;
	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_CONT_GetDownloadInfo(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_CONT_INFO * info)
{

	XDEBUG_DEFINE_FUNC(IMPEXP_CONT_GetDownloadInfo)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d)", handle);
	stat = ImpexpGetContentFilePath(session->progId, info->fullPath);
	XERR_OK_GO(stat);

	stat = IMPEXP_GetFileSizeBytes(info->fullPath, &(info->appendPoint));
	XERR_OK_GO(stat);

	XDEBUG_LOW_REPORT_3(0u, "handle:0x%x, path:%s, append:%s", handle, info->fullPath, XI64ToChar(&(info->appendPoint)));

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_4(0u, "(XSTATUS:%d) _out_:(IMPEXP_CONT_INFO*:[fullPath:%s, appendPoint:[:0x%x, 0x%x]])", stat, info->fullPath, info->appendPoint.DontUseIt[0], info->appendPoint.DontUseIt[1]);
	return stat;
}

/*PRVFUNC*/PUBFUNC XSTATUS IMPEXP_GetFileSizeBytes(XCHAR *filePath, XI64 *size) {

	XDEBUG_DEFINE_FUNC(IMPEXP_GetFileSizeBytes)

	XSTATUS stat = X_OK;
	XTVFSSTATUS xtvfsStat = XTVFS_SUCCEED;
	XTVFSFileStatus fileInfo;

	memset (&fileInfo, 0, sizeof (fileInfo));
    xtvfsStat = XTVFS_stat((char*)filePath, &fileInfo);

	/* if file doesn't exist: this is not an error, download might have not started */
	if ((xtvfsStat == XTVFS_E_NOENT || xtvfsStat == XTVFS_ERROR)) {
		xtvfsStat = XTVFS_SUCCEED;
		memset (&fileInfo, 0, sizeof (fileInfo));
	}
	if (xtvfsStat != XTVFS_SUCCEED) {
		stat = X_ERROR;
	}
	XERR_OK_GO(stat);

	XI64Set(size, &(fileInfo.st_size));

	XDEBUG_EXIT_POINT;
	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_MD_GetState(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_MD_STATE * state) {

	XDEBUG_DEFINE_FUNC(IMPEXP_MD_GetState)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	XUSHORT stateUshort;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = FSM_GetState(session->fsmMd,&stateUshort);
	*state = (IMPEXP_MD_STATE)stateUshort;
	XDEBUG_HIGH_REPORT_1(0u, "MD state Ushort:%d",stateUshort);
	XDEBUG_HIGH_REPORT_1(0u, "MD state:%d",*state);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(IMPEXP_MD_STATE*:%d)", stat, *state);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_CONT_GetState(_in_ IMPEXP_HANDLE handle, _out_ IMPEXP_CONT_STATE * state) {

	XDEBUG_DEFINE_FUNC(IMPEXP_CONT_GetState)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	XUSHORT stateUshort;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = FSM_GetState(session->fsmCont,&stateUshort);
	*state = (IMPEXP_CONT_STATE)stateUshort;
	XDEBUG_HIGH_REPORT_1(0u, "Cont state Ushort:%d",stateUshort);
	XDEBUG_HIGH_REPORT_1(0u, "Cont state:%d",*state);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(IMPEXP_CONT_STATE*:%d)", stat, *state);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_NewProgram(_in_ XPROGRAM_ID progId) {

	XDEBUG_DEFINE_FUNC(IMPEXP_NewProgram)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;

	XDEBUG_APIENTER_1(0u,"(XPROGRAM_ID:%d)", progId);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, progId);
	XERR_OK_GO(stat);

	/*** FUTURE: Set props needed to be set by IMPEXP at booking */

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_ReceiveMessage (_in_ XMSG *msg) {

	XDEBUG_DEFINE_FUNC(IMPEXP_ReceiveMessage)
	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_4(0u,"(XMSG:[msg_class:%d, type:%d, info:[l[0]:0x%x, l[1]:0x%x]])", msg->msg_class, msg->type, msg->info.l[0], msg->info.l[1]);
	XDEBUG_LOW_REPORT_1(0u, "msg type:%s", IEType2strMsgType(msg->XTYPE));

	/* Dispatch message to internal handling functions, according to type. */
	switch (msg->XTYPE) {

	case E_IMPEXP_MSG_TYPE_PP_DONE:
		stat = ImpexpHandleMsgPpDone(msg);
		XERR_OK_GO(stat);
        break;

	case E_IMPEXP_MSG_TYPE_PP_ABORTED:
		stat = ImpexpHandleMsgPpAborted(msg);
		XERR_OK_GO(stat);
        break;

	case E_IMPEXP_MSG_TYPE_CONT_STOP:
        stat = ImpexpHandleMsgContStop(msg);
		XERR_OK_GO(stat);
        break;

	case E_IMPEXP_MSG_TYPE_MD_STOP:
        stat = ImpexpHandleMsgMdStop(msg);
		XERR_OK_GO(stat);
        break;

	case E_IMPEXP_MSG_TYPE_PP_ERROR:
        stat = ImpexpHandleMsgPpError(msg);
		XERR_OK_GO(stat);
        break;
#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON	
	case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STARTED:
	case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_PROGRESS:
	case E_IMPEXP_MSG_TYPE_MONITOR_REGISTER:
	case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STOPPED:
	case E_IMPEXP_MSG_TYPE_MONITOR_UNREGISTER:
		stat=IMPEXPMONITOR_ReceiveMessage(msg);
		XERR_OK_GO(stat);
	break;
#endif /*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/	
	default:
		XDEBUG_ASSERT_ZERO("IMPEXP: unsupported message");
		stat = X_ERROR;
		XERR_OK_GO(stat);
		break;
	}

	XDEBUG_EXIT_POINT;
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpHandleMsgContStop(XMSG *msg) {

	XDEBUG_DEFINE_FUNC(ImpexpHandleMsgContStop)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	IMPEXP_HANDLE handle;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	handle = (IMPEXP_HANDLE)msg->IMPEXP_MSG_HANDLE;

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	/* currently nothing to do for content stop */

	stat = ImpexpFsmInput (session, session -> fsmCont, E_IMPEXP_CONT_INPUT_STOPPED);
	XERR_OK_AB_PRINT(stat); /* we don't handle errors during stop, we want to catch them in debug */

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpHandleMsgMdStop(XMSG *msg) {

	XDEBUG_DEFINE_FUNC(ImpexpHandleMsgMdStop)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	IMPEXP_HANDLE handle;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	handle = (IMPEXP_HANDLE)msg->IMPEXP_MSG_HANDLE;

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_STOPPED);
	XERR_OK_AB_PRINT(stat); /* we don't handle errors during stop, we want to catch them in debug */

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpHandleMsgPpDone(XMSG *msg) {

	XDEBUG_DEFINE_FUNC(ImpexpHandleMsgPpDone)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	IMPEXP_HANDLE handle;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	handle = (IMPEXP_HANDLE)msg->IMPEXP_MSG_HANDLE;

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_POST_PROCESSING_DONE);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpHandleMsgPpAborted(XMSG *msg) {

	XDEBUG_DEFINE_FUNC(ImpexpHandleMsgPpAborted)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	IMPEXP_HANDLE handle;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	handle = (IMPEXP_HANDLE)msg->IMPEXP_MSG_HANDLE;

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_POST_PROCESSING_ABORTED);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}

PRVFUNC XSTATUS ImpexpHandleMsgPpError(XMSG *msg) {

	XDEBUG_DEFINE_FUNC(ImpexpHandleMsgPpError)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	IMPEXP_HANDLE handle;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	handle = (IMPEXP_HANDLE)msg->IMPEXP_MSG_HANDLE;

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	/* save the error to be passed back to MSP */
	session->lastStatus = (XSTATUS)msg->IMPEXP_MSG_STATUS;

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_POST_PROCESSING_ERROR);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}

PKGFUNC XSTATUS IMPEXP_SendMessage (XMSG *msg) {

	XDEBUG_DEFINE_FUNC(IMPEXP_SendMessage)

    XSTATUS stat = X_OK;

    stat = XTVServicesMWSendMsg (msg);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_MD_StartPostProcessing(_in_ IMPEXP_HANDLE handle,
											  _in_ IMPEXP_SESSION_CALLBACK callBack,
											  _in_ void* tag,
											  _in_ XCONNECTION xconnection)
{
	XDEBUG_DEFINE_FUNC(IMPEXP_MD_StartPostProcessing)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_2(0u,"(IMPEXP_HANDLE:%d, IMPEXP_SESSION_CALLBACK:-, void*:-, XCONNECTION:%d)", handle, xconnection);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	session->xconnection = xconnection;

	session->callBackTable[E_IMPEXP_CALLBACK_TYPE_START_PP] = callBack;
	session->tags[E_IMPEXP_CALLBACK_TYPE_START_PP] = tag;

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_POST_PROCESSING);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_GetProgressHandle(_in_ XPROGRAM_ID progId,
										 _out_ CTM_SESSION_HANDLE *ctmHandle)
{

	XDEBUG_DEFINE_FUNC(IMPEXP_GetProgressHandle)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;
	IMPEXP_HANDLE handle;

	XDEBUG_APIENTER_1(0u,"(XPROGRAM_ID:%d)", progId);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	ImpexpFindHandle(progId, &handle);
	stat = ImpexpGetSessionFromHandle(handle,&session);
	if (stat == IMPEXP_ERR_INVALID_HANDLE) {
		stat = IMPEXP_ERR_NO_PROGRESS_HANDLE;
	}
	XERR_OK_GO(stat);

	if (session->ctmData.sessionHandle == CTM_SESSION_HANDLE_ILLEGAL) {
		stat = IMPEXP_ERR_NO_PROGRESS_HANDLE;
		XERR_OK_GO(stat);
	}

	/* if good CTM handle found: return it */
	*ctmHandle = session->ctmData.sessionHandle;
	XDEBUG_LOW_REPORT_2(0u, "progId:%u, ctmHandle:%u", progId, *ctmHandle);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d) _out_:(CTM_SESSION_HANDLE*:%d)", stat, *ctmHandle);
	return stat;
}

PRVFUNC void ImpexpFindHandle(_in_ XPROGRAM_ID progId, _out_ IMPEXP_HANDLE *handle) {

	int i;
	*handle = IMPEXP_HANDLE_ILLEGAL ;

	for (i=0; i<IMPEXP_MAX_SESSIONS; i++) {
		if ((Sessions[i].handle != IMPEXP_HANDLE_ILLEGAL ) &&
			(Sessions[i].progId == progId)) {
                *handle = Sessions[i].handle;
				break;
		}
	}
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_CONT_Stop(_in_ IMPEXP_HANDLE handle,
							     _in_ IMPEXP_SESSION_CALLBACK callBack,
							     _in_ void* tag)
{
	XDEBUG_DEFINE_FUNC(IMPEXP_CONT_Stop)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d, IMPEXP_SESSION_CALLBACK:-, void*:-)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 
	IMPEXPMONITOR_DownloadStop(handle);
#endif /*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/
		
	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	session->callBackTable[E_IMPEXP_CALLBACK_TYPE_STOP_CONT] = callBack;
	session->tags[E_IMPEXP_CALLBACK_TYPE_STOP_CONT] = tag;

	stat = ImpexpFsmInput (session, session -> fsmCont, E_IMPEXP_CONT_INPUT_STOP);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PUBFUNC XSTATUS IMPEXP_CONT_Suspended(_in_ IMPEXP_HANDLE handle)
{

	XDEBUG_DEFINE_FUNC(IMPEXP_CONT_Fail)

    XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	SESSION_ENTRY *session;
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	session->lastStatus = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(session->lastStatus);
	
	XDEBUG_LOW_REPORT_2(0u, "IMPEXP_HANDLE:%d, progId:%d\n", handle, session->progId);
	session->lastStatus = XCATALOG_SetPropNumber(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED);
	XERR_OK_GO(session->lastStatus);	

	XDEBUG_EXIT_POINT;
	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}
	
	XDEBUG_LOW_REPORT_1(0u, "stat:0x%x",stat);
	
	return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_MD_Stop(_in_ IMPEXP_HANDLE handle,
						       _in_ IMPEXP_SESSION_CALLBACK callBack,
						       _in_ void* tag)
{
	XDEBUG_DEFINE_FUNC(IMPEXP_MD_Stop)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d, IMPEXP_SESSION_CALLBACK:-, void*:-)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	session->callBackTable[E_IMPEXP_CALLBACK_TYPE_STOP_MD] = callBack;
	session->tags[E_IMPEXP_CALLBACK_TYPE_STOP_MD] = tag;

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_STOP);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_MD_StopPostProcessing(_in_ IMPEXP_HANDLE handle,
											 _in_ IMPEXP_SESSION_CALLBACK callBack,
											 _in_ void* tag)
{
	XDEBUG_DEFINE_FUNC(IMPEXP_MD_StopPostProcessing)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_1(0u,"(IMPEXP_HANDLE:%d, IMPEXP_SESSION_CALLBACK:-, void*:-)", handle);
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	session->callBackTable[E_IMPEXP_CALLBACK_TYPE_STOP_PP] = callBack;
	session->tags[E_IMPEXP_CALLBACK_TYPE_STOP_PP] = tag;

	stat = ImpexpFsmInput (session, session -> fsmMd, E_IMPEXP_MD_INPUT_STOP_PP);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC char* IEType2strCbEvent(IMPEXP_CALLBACK_EVENT event)
{
	XDEBUG_DEFINE_FUNC(IEType2strCbEvent)

	switch (event) {
		case E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE: return "E_IMPEXP_SESSION_CALLBACK_EVENT_PP_DONE";
		case E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED: return "E_IMPEXP_SESSION_CALLBACK_EVENT_PP_STOPPED";
		case E_IMPEXP_SESSION_CALLBACK_EVENT_PP_ERROR: return "E_IMPEXP_SESSION_CALLBACK_EVENT_PP_ERROR";
		case E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED: return "E_IMPEXP_SESSION_CALLBACK_EVENT_MD_STOPPED";
		case E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED: return "E_IMPEXP_SESSION_CALLBACK_EVENT_CONT_STOPPED";

		default:
			XDEBUG_ERROR_1(0u, "unknown event:%d", event);
			XDEBUG_ASSERT_ZERO("E_IMPEXP_SESSION_CALLBACK_EVENT unknown");
			break;
	}
	return "unknown";
}


PKGFUNC char* IEType2strMsgType(E_IMPEXP_MSG_TYPE type)
{
	XDEBUG_DEFINE_FUNC(IEType2strMsgType)

	switch (type) {
		case E_IMPEXP_MSG_TYPE_PP_DONE: return "E_IMPEXP_MSG_TYPE_PP_DONE";
		case E_IMPEXP_MSG_TYPE_PP_ABORTED: return "E_IMPEXP_MSG_TYPE_PP_ABORTED";
		case E_IMPEXP_MSG_TYPE_CONT_STOP: return "E_IMPEXP_MSG_TYPE_CONT_STOP";
		case E_IMPEXP_MSG_TYPE_MD_STOP: return "E_IMPEXP_MSG_TYPE_MD_STOP";
		case E_IMPEXP_MSG_TYPE_PP_ERROR: return "E_IMPEXP_MSG_TYPE_PP_ERROR";
#ifdef XTVSER_CONFIG_IMPEXP_MONITOR_ON 
		case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STARTED: return "E_IMPEXP_MONITOR_MSG_TYPE_DOWNLOAD_STARTED";
		case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_PROGRESS: return "E_IMPEXP_MONITOR_MSG_TYPE_DOWNLOAD_PROGRESS";
		case E_IMPEXP_MSG_TYPE_MONITOR_DOWNLOAD_STOPPED: return "E_IMPEXP_MONITOR_MSG_TYPE_DOWNLOAD_STOPPED";
		case E_IMPEXP_MSG_TYPE_MONITOR_UNREGISTER: return "E_IMPEXP_MONITOR_MSG_TYPE_MONITOR_UNREGISTER";
		case E_IMPEXP_MSG_TYPE_MONITOR_REGISTER: return "E_IMPEXP_MONITOR_MSG_TYPE_MONITOR_REGISTER";
#endif /*XTVSER_CONFIG_IMPEXP_MONITOR_ON*/
		default:
			XDEBUG_ERROR_1(0u, "unknown type:%d", type);
			XDEBUG_ASSERT_ZERO("E_IMPEXP_MSG_TYPE unknown");
			break;
	}
	return "unknown";
}

/*===========================================================================*/
PUBFUNC char* IEType2strMdState(IMPEXP_MD_STATE state)
{
	XDEBUG_DEFINE_FUNC(IEType2strMdState)

	switch (state) {
		case E_IMPEXP_MD_STATE_INIT: return "E_IMPEXP_MD_STATE_INIT";
		case E_IMPEXP_MD_STATE_IMPORTING: return "E_IMPEXP_MD_STATE_IMPORTING";
		case E_IMPEXP_MD_STATE_IMPORT_DONE: return "E_IMPEXP_MD_STATE_IMPORT_DONE";
		case E_IMPEXP_MD_STATE_POST_PROCESSING: return "E_IMPEXP_MD_STATE_POST_PROCESSING";
		case E_IMPEXP_MD_STATE_STOPPING: return "E_IMPEXP_MD_STATE_STOPPING";
		case E_IMPEXP_MD_STATE_STOPPING_PP: return "E_IMPEXP_MD_STATE_STOPPING_PP";
		case E_IMPEXP_MD_STATE_DONE: return "E_IMPEXP_MD_STATE_DONE";

		default:
			XDEBUG_ERROR_1(0u, "unknown state:%d", state);
			XDEBUG_ASSERT_ZERO("IMPEXP_MD_STATE unknown");
			break;
	}
	return "unknown";
}


/*===========================================================================*/
PUBFUNC char* IEType2strContState(IMPEXP_CONT_STATE state)
{
	XDEBUG_DEFINE_FUNC(IEType2strContState)

	switch (state) {
		case E_IMPEXP_CONT_STATE_INIT: return "E_IMPEXP_CONT_STATE_INIT";
		case E_IMPEXP_CONT_STATE_IMPORTING: return "E_IMPEXP_CONT_STATE_IMPORTING";
		case E_IMPEXP_CONT_STATE_STOPPING: return "E_IMPEXP_CONT_STATE_STOPPING";
		case E_IMPEXP_CONT_STATE_STOPPED: return "E_IMPEXP_CONT_STATE_STOPPED";
		case E_IMPEXP_CONT_STATE_IMPORT_DONE: return "E_IMPEXP_CONT_STATE_IMPORT_DONE";
		case E_IMPEXP_CONT_STATE_IMPORT_COMPLETE: return "E_IMPEXP_CONT_STATE_IMPORT_COMPLETE";

		default:
			XDEBUG_ERROR_1(0u, "unknown state:%d", state);
			XDEBUG_ASSERT_ZERO("IMPEXP_CONT_STATE unknown");
			break;
	}
	return "unknown";
}


/*===========================================================================*/
PUBFUNC XSTATUS IMPEXP_JobTransfer (_in_ IMPEXP_HANDLE handle,
									_in_ XRCM_JOB_HANDLE job,
									_in_ XRECORD_REASON reason,
									_in_ XDOWNLOAD_COMPLETION_STATUS completion)

{
	XDEBUG_DEFINE_FUNC(IMPEXP_JobTransfer)

	XSTATUS stat = X_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	XSTATUS lockStat = X_ERROR;
	XUSHORT stateUshort;
	IMPEXP_MD_STATE mdState;
	IMPEXP_CONT_STATE contState;
	SESSION_ENTRY *session;

	XDEBUG_APIENTER_4(0u,"(IMPEXP_HANDLE:%d, XRCM_JOB_HANDLE:%d, XRECORD_REASON:%d, XDOWNLOAD_COMPLETION_STATUS:%d)", handle, job, reason, completion);
	XDEBUG_LOW_REPORT_4(0u, "handle:0x%x, rcm job:%u, completion:%u, reason:%u",handle, job, completion, reason);

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle, session->progId);
	XERR_OK_GO(stat);

	/* set download status to ENDED */
	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDED);
	XERR_OK_GO(stat);

	/* set Content Partial Status to FULL if complete */
	stat = FSM_GetState(session->fsmMd,&stateUshort);
	mdState = (IMPEXP_MD_STATE)stateUshort;
	XERR_OK_GO(stat);

	stat = FSM_GetState(session->fsmCont,&stateUshort);
	contState = (IMPEXP_CONT_STATE)stateUshort;
	XERR_OK_GO(stat);

	if ((mdState == E_IMPEXP_MD_STATE_DONE) && (contState == E_IMPEXP_CONT_STATE_IMPORT_COMPLETE)) {
		stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, E_XCONTENT_STATUS_ALL);
		XERR_OK_GO(stat);
	}

	/* set reason prop */
	stat = XCATALOG_SetPropNumber(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_RECORD_REASON, reason);
	XERR_OK_GO(stat);

	/* set completion prop */
    stat = XCATALOG_SetPropNumber(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, completion);
	XERR_OK_GO(stat);

	/* set is failed prop */
	stat = XCATALOG_SetPropBool(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_IS_FAILED,
					I2XBOOL(reason != E_XREC_ERR_REASON_OK) );
	XERR_OK_GO(stat);

	/* cancel XQUOTA pre-reservation */
	stat = XCATALOG_SetPropBool(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_IS_QUOTA_RESERVED, XFALSE);
	XERR_OK_GO(stat);

	/* call PVR job ownership */
	stat = PVR_TransferJobOwnership(session->progId, job);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS IMPEXP_JobTransferByProgId (_in_ XPROGRAM_ID progId,
									_in_ XRCM_JOB_HANDLE job,
									_in_ XRECORD_REASON reason,
									_in_ XDOWNLOAD_COMPLETION_STATUS completion)
 /*!<
  \Description: Called by MSP in order to transfer the RCM job for download booking failed events. 
	IMPEXP will then transfer the job to the PVR on the same context.
  \Parameters:
  	progId - The booked program unique id supplied by the PCAT.
	job - The RCM job for conflict handling that will be passed on the PVR.
	reason - The reason if the download failed, to be set in the Catalog.
	completion - NORMAL if all is well, to be set in the Catalog.
  \Returns:	
  	X_OK - If all went well.
	Other #XSTATUS value if an error occurred.
 ----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC("IMPEXP_JobTransferByProgId")

	XSTATUS stat = X_OK;
	XPROGHANDLE progHandle = XPROGHANDLE_ILLEGAL;
	XSTATUS lockStat = X_ERROR;	

	XDEBUG_LOW_REPORT_4(0u,"progId:%ld, rcm job:%u, completion:%u, reason:%u",progId, job, completion, reason);

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);	

	stat = ImpexpFindById(ImpexpCatHandle, &progHandle,progId);
	XERR_OK_GO(stat);

	/* set download status to ENDED */
	stat = XCATALOG_SetPropNumber(ImpexpCatHandle,progHandle,E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_ENDED);
	XERR_OK_GO(stat);

	/* set reason prop */
	stat = XCATALOG_SetPropNumber(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_RECORD_REASON, reason);
	XERR_OK_GO(stat);

	/* set completion prop */
	stat = XCATALOG_SetPropNumber(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS, completion);
	XERR_OK_GO(stat);

	/* set is failed prop */
	stat = XCATALOG_SetPropBool(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_IS_FAILED,
				I2XBOOL(reason != E_XREC_ERR_REASON_OK) );
	XERR_OK_GO(stat);

	/* cancel XQUOTA pre-reservation */
	stat = XCATALOG_SetPropBool(ImpexpCatHandle, progHandle, E_XCATALOG_PROP_IS_QUOTA_RESERVED, XFALSE);
	XERR_OK_GO(stat);

	/* call PVR job ownership */
	stat = PVR_TransferJobOwnership(progId, job);
	XERR_OK_GO(stat);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS ImpexpPowerFailureRecovery(void)
/*!<
  \Description: Power failure recovery.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ImpexpPowerFailureRecovery)

	XSTATUS      stat          = X_OK;
	XSTATUS      lockStat      = X_ERROR;
	XSTATUS      handle_stat   = X_ERROR;
	XULONG       item          = 0;
	XULONG       cat_size      = 0;
	XULONG       download_stat = 0;
	META_STATUS  metaStat      = META_SUCCESS;
	XPROGHANDLE  prog_handle   = XPROGHANDLE_ILLEGAL;
	XPROGRAM_ID  prog_id       = XPROGRAM_ID_ILLEGAL;
	XUCHAR       cMDstate      = E_IMPEXP_MD_STATE_INIT;
	XUCHAR       cCONTstate    = E_IMPEXP_CONT_STATE_INIT;
	INDEX_CONVERTER_MD_INFO  MD_Info;
	XULONG 	 size_KB 	   = 0;
	

	
#ifdef XTVSER_FEATURE_PDL_CONVERT_DURATION_MILLISECS
			XBOOL isConversionRequired=XFALSE ;
			XBOOL is_pdlEvent=XFALSE ;
			XBOOL record_durationConversionDone = XFALSE ;
			XULONG pdlAssetDuration = 0;
			XUSHORT total_pdl_entries = 0;
			XUSHORT converted_pdl_entries = 0;

	#define MAX_PDL_ASSET_DURATION_FOR_CONVERSION (0xffffffff/0x3e8)
			/* Maximum duration value in secs which can be converted to milli secs inorder to avoid 32 bit overflow
			0x3e8:1000(decimal)
			*/
		   stat = XSETUP_GetPDLConversionRequired(&isConversionRequired);
#endif
	XDEBUG_LOW_REPORT_0(0u, "Start power failure recovery for PDL items");

	if(stat == X_OK) {
		lockStat = ImpexpLock();
		stat = lockStat;
	}
	if(stat == X_OK) {
		stat = XCATALOG_GetNumItems(ImpexpCatHandle, &cat_size);
		if(stat != X_OK) {
			XDEBUG_ERROR_1(0u, "XCATALOG_GetNumItems failed, stat:%d", stat);
			cat_size = 0;
		}
	}

	for(item= 0; item< cat_size; item++) {

		/* Ignore the previous status, try to handle the next-item */
		stat = X_OK;

		if (stat == X_OK) {
			handle_stat = XCATALOG_GetItem(ImpexpCatHandle, &prog_handle, item);
			stat = handle_stat;
		}
		if (stat == X_OK){
			stat = XCATALOG_GetPropNumber(ImpexpCatHandle, prog_handle,
							E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, &download_stat);
		}

		
#ifdef XTVSER_FEATURE_PDL_CONVERT_DURATION_MILLISECS
						if((stat == XSTATUS_OK) && (isConversionRequired == XTRUE))
						{
						  stat = XCATALOG_GetPropBool(ImpexpCatHandle, prog_handle, E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,&is_pdlEvent);
						  if((stat == XSTATUS_OK) && (is_pdlEvent == XTRUE))
						  {
						   total_pdl_entries++;
						   if((stat == XSTATUS_OK)&&
						   	((download_stat == E_XDOWNLOAD_BOOKING_STATUS_TO_DOWNLOAD)||
						   	 (download_stat == E_XDOWNLOAD_BOOKING_STATUS_STARTING_DOWNLOAD)||
 						   	 (download_stat == E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING)||
						   	 (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD)||
						   	 (download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDED)||
 						   	 (download_stat == E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED)
						   	)
						   	)
						   {
						    stat = XCATALOG_GetPropBool(ImpexpCatHandle, prog_handle, E_XCATALOG_PROP_PDL_DURATION_CONVERTED,&record_durationConversionDone); 
							if((stat == XSTATUS_OK)&& (record_durationConversionDone == XFALSE))
							{
							  stat = XCATALOG_GetPropNumber(ImpexpCatHandle, prog_handle, E_XCATALOG_PROP_DURATION, &(pdlAssetDuration));
							  if((stat == XSTATUS_OK)&&(pdlAssetDuration <= MAX_PDL_ASSET_DURATION_FOR_CONVERSION) )/* to avaoid the duration value overflow */
							  {
								pdlAssetDuration = pdlAssetDuration * 1000 ; /* converted Asset duration to Millisecs */
							  }
							  stat = XCATALOG_SetPropNumber(ImpexpCatHandle, prog_handle, E_XCATALOG_PROP_DURATION, pdlAssetDuration);
		
							  if(stat == XSTATUS_OK) 
							  {
								stat = XCATALOG_SetPropBool(ImpexpCatHandle, prog_handle, E_XCATALOG_PROP_PDL_DURATION_CONVERTED,XTRUE); 
									converted_pdl_entries++ ;
								  XDEBUG_LOW_REPORT_4(0u,"Prog Handle[%d]Converted Duration[%d]stat[%d]PDL ConvEntrs[%d]",prog_handle,pdlAssetDuration,stat,converted_pdl_entries);
								  
							   }
							 }   /* record_durationConversionDone == false */
							 else
							 {
							   if(stat == XSTATUS_OK) 
							   {
							    converted_pdl_entries++ ;
								/* The particular entry was converted in previous attempt/bootup*/
							   }
							 
							 }
							}/* */
						  } /* if PDL event*/
						  
						}
#endif
		/* Filter OUT non-PDL, failed etc events */
		if((stat != X_OK) || (ImpexpPowerFailureRecoveryFilter(prog_handle) == XFALSE)){

			/* Free the program handle */
			if (handle_stat == X_OK) {
				XCATALOG_FreeProgramHandle(ImpexpCatHandle, prog_handle);
			}
			continue;
		}

		if (stat == X_OK) {
			stat = XCATALOG_GetPropChar(ImpexpCatHandle, prog_handle,
							E_XCATALOG_PROP_IMPEXP_STATE_MD, &cMDstate);
		}
		if (stat == X_OK) {
			stat = XCATALOG_GetPropChar(ImpexpCatHandle, prog_handle,
							E_XCATALOG_PROP_IMPEXP_STATE_CONT, &cCONTstate);
		}
		if(stat == X_OK) {
			stat = XCATALOG_GetProgramId(ImpexpCatHandle, prog_handle, &prog_id);
		}

		XDEBUG_LOW_REPORT_3(0u, "Get States, prog_handle:%d, MD_state:%u, CONT_state:%u", prog_handle, cMDstate, cCONTstate);

		/*  */
		if((stat == X_OK) &&
		   ((cMDstate != E_IMPEXP_MD_STATE_DONE) && (cMDstate != E_IMPEXP_MD_STATE_INIT)))
		{
			/* Delete the index file */
			if(stat == X_OK) {
				XDEBUG_LOW_REPORT_1(0u, "Calling function ImpexpDeleteIndexFile, prog_id:%d", prog_id);
				stat = ImpexpDeleteIndexFile(prog_id);
			}

			/* Delete the MDI Files */
			if((stat == X_OK) &&
			   ((cMDstate == E_IMPEXP_MD_INPUT_POST_PROCESSING) || (cMDstate == E_IMPEXP_MD_STATE_STOPPING_PP)))
			{
				stat = ImepxpGetDirectoryPath(prog_id, MD_Info.mdFileDirectory);

				if(stat == X_OK) {
					XDEBUG_LOW_REPORT_1(0u, "Calling function MetaPdlDeleteFiles, prog_id:%d", prog_id);
					metaStat = MetaPdlDeleteFiles((META_FILE_DIR)MD_Info.mdFileDirectory);
					if (metaStat != META_SUCCESS) {
						XDEBUG_WARNING_1(0u, "MetaPdlDeleteFiles failed, metaStat=%d, "
                                        "Ignore the status since MDI returns error on non existing files", metaStat);
					}
				}
			}

			/* Set the MDI status to Init */
			if(stat == X_OK) {
				stat = XCATALOG_SetPropNumber(ImpexpCatHandle, prog_handle,
                                               E_XCATALOG_PROP_IMPEXP_STATE_MD, E_IMPEXP_MD_STATE_INIT);
			}
		}

		XDEBUG_LOW_REPORT_1(0u, "Finish handle MDI download, prog_handle:%d" ,prog_handle);

		/* Change the status to suspend for the following event:
		* 1) Event is currently downloading.
		* 2) Event is ending downloading process.
		*/
		if((stat == X_OK) &&
		   ((download_stat == E_XDOWNLOAD_BOOKING_STATUS_DOWNLOADING) ||
			(download_stat == E_XDOWNLOAD_BOOKING_STATUS_ENDING_DOWNLOAD))){

			stat = XCATALOG_SetPropNumber(ImpexpCatHandle, prog_handle,
						E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS, E_XDOWNLOAD_BOOKING_STATUS_SUSPENDED);

			if (stat == X_OK) {
				stat = XCATALOG_SetPropNumber(ImpexpCatHandle, prog_handle,
						E_XCATALOG_PROP_IMPEXP_STATE_CONT, E_IMPEXP_CONT_STATE_STOPPED);
			}
			XDEBUG_LOW_REPORT_2(0u, "Power failure occurred during the content download, "
				            "Set booking_status to suspend, prog_handle:%d, stat=%d", prog_handle, stat);
		}

		
		/* Set Program Size */
		if(stat == X_OK) {
			stat = CATALOG_GetProgramSizeInKB (ImpexpCatHandle, prog_handle, &size_KB) ;
		}
		if(stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (ImpexpCatHandle, prog_handle,
				E_XCATALOG_PROP_PROGRAM_SIZE_KB, size_KB, XTRUE) ;
		}

		
		XDEBUG_LOW_REPORT_3(0u, "Power failure occurred during the content download, "
						"Set booking_status to suspend, prog_handle:%d, size_kb = %d, stat=%d", prog_handle, size_KB, stat);

		/* set is failed prop */
		if(stat != X_OK){
			XDEBUG_WARNING_2(0u, "Set event is_failed to true, prog_handle:%d, stat=%d ", prog_handle, stat);
			stat = XCATALOG_SetPropBool(ImpexpCatHandle, prog_handle, E_XCATALOG_PROP_IS_FAILED, XTRUE);
		}

		/* Free the program handle */
		if (handle_stat == X_OK) {
			XCATALOG_FreeProgramHandle(ImpexpCatHandle, prog_handle);
		}
	}
#ifdef XTVSER_FEATURE_PDL_CONVERT_DURATION_MILLISECS
			if((isConversionRequired == XTRUE) && (converted_pdl_entries >= total_pdl_entries))
			{
				stat=XSETUP_SetPDLDurartionConversionDone();
				XDEBUG_LOW_REPORT_3(0u, "PDL Duration conversion COMPLETED stat[%d] converted_pdl_entries[%d] total_pdl_entries[%d] ",stat,converted_pdl_entries,total_pdl_entries);

			}
#endif 

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}

	return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL ImpexpPowerFailureRecoveryFilter(XPROGHANDLE prog_handle)
/*!<
  \Description: Filter IN/OUT event.
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ImpexpPowerFailureRecoveryFilter)

	XSTATUS  stat      = X_OK;
	XSTATUS  lockStat  = X_ERROR;
	XBOOL    filter_in = XFALSE;
	XBOOL    stragedy_cimp = XFALSE;

	

	if(stat == X_OK) {
		lockStat = ImpexpLock();
		stat = lockStat;
	}
	/* TBD */
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool (ImpexpCatHandle, prog_handle,
						E_XCATALOG_PROP_STRATEGY_CIMP, &stragedy_cimp);
	}

	/* Filter OUT event, as follows:
	* 1) Non-PDL event - (CIMP).
	* 2) Recorded event. (Job transfer called).
	* 3) Event failed.
	* 4) Previous to the power failure, event stopped by the MSP component.
	Note: 'To be deleted' event and 'temporary' event already cleaned by function CATALOG_DeleteCleanup.
	*/
	if ((stat != X_OK)||
		(stragedy_cimp == XFALSE)||
		(EVENT_IsRecorded(ImpexpCatHandle,prog_handle) == XTRUE)||
		(EVENT_IsFailed(ImpexpCatHandle,prog_handle)   == XTRUE)){

		filter_in = XFALSE;
	}
	else{
		filter_in = XTRUE;
	}

	if (lockStat == X_OK) {
		stat = ImpexpUnLock();
	}

	XDEBUG_LOW_REPORT_4(0u, "Recovery filter - prog_handle:%d, stragedy_cimp:%d, filter_in:%d, status=%d", prog_handle, stragedy_cimp, filter_in, stat);

	return filter_in;
}


/* map XCATALOG_WARN_DIDNT_FIND_BY_ID to IMPEXP_ERR_INVALID_PROG_ID */
PRVFUNC XSTATUS ImpexpFindById(_in_ XCATHANDLE cat_handle,
                               _out_ XPROGHANDLE *pProg_handle,
                               _in_  XPROGRAM_ID    id)
{
	XSTATUS stat = X_OK;

	stat = XCATALOG_FindById(cat_handle, pProg_handle, id);
	if (stat == XCATALOG_WARN_DIDNT_FIND_BY_ID) {
		stat = IMPEXP_ERR_INVALID_PROG_ID;
	}
    return stat;
}

PRVFUNC void ImpexpXDevmanCallback	(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
									 XDEVMAN_STATE_TYPE eStateType,
									 XUSHORT oldState,
									 XUSHORT newState,
									 XULONG nData)
{
	XDEBUG_DEFINE_FUNC(ImpexpXDevmanCallback)

	if(eStateType == XDEVMAN_STATE_TYPE_DISK_SUSPEND)
	{
		isDiskSuspended = XTRUE;

		DEVICEMAN_CommandStatusCallback(DevManClient, oldState, E_COMMAND_STATUS_SUCCESS);
	}

#ifdef XTVSER_ENABLE_PASSIVE_STANDBY_SUSPEND
	if(eStateType == XDEVMAN_STATE_TYPE_RELEASE_DISK)
	{
		isDiskSuspended = XTRUE;

		DEVICEMAN_CommandStatusCallback(DevManClient, oldState, E_COMMAND_STATUS_SUCCESS);
	}
#endif
}


/*TODO: In the future we will need to add here support for a certain disk as we don't want to turn on all the devices*/
PRVFUNC XSTATUS IMPEXP_DevicePowerNeed(XBOOL need)
{
	XDEBUG_DEFINE_FUNC(IMPEXP_DevicePowerNeed)
	XSTATUS stat = XSTATUS_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	XDEVMAN_LOGICAL_DEVICE_INFO deviceInfo;
	int i;

	if(isDiskSuspended == XTRUE)
	{
		return stat;
	}

	if(need==XTRUE)/*request the disk*/
	{	
		if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) 
		{
			stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
	
			if (stat == X_OK) {
				for(i = 0; i < existingDiskCount; i++) {
					stat = XDEVMAN_GetDeviceInfo(existingDisks[i], &deviceInfo);
					if(deviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) {
						stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_SHARE);
                    if(stat != XSTATUS_OK)
                    {
                        XDEBUG_WARNING_3(0u,"XDEVMAN_SetDeviceNeed fail client:%d, device_handle:%d, status:%d", DevManClient,existingDisks[i],stat);
                        continue;
                    }
					stat = XDEVMAN_WaitForDeviceIsReadyForUser(DevManClient,existingDisks[i],XDEVMAN_TIMEOUT_INFINITE);
                    if(stat != XSTATUS_OK)
                    {
                        XDEBUG_WARNING_3(0u,"XDEVMAN_WaitForDeviceIsReadyForUser fail client:%d, device_handle:%d, status:%d", DevManClient,existingDisks[i],stat);
                        continue;
                    }
					}
				}
			}
		}
       	XERR_OK_GO(stat);

	       XERR_OK_AB_PRINT(stat);
    } 
    else /*free the disk*/
    {
        /*free the disk only when there is no open sessions*/

        if(0 == ImpexpGetSessionCount())
        {
        
		if (DevManClient != XDEVMAN_ILLEGAL_HANDLE) 
		{
			stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
	
			if (stat == X_OK) {
				for(i = 0; i < existingDiskCount; i++) {
					stat = XDEVMAN_SetDeviceNeed(DevManClient,existingDisks[i],XDEVMAN_DEVICE_NEED_NONE);
				}
			}
		}
            XERR_OK_GO(stat);
        }
    }
	
	XDEBUG_EXIT_POINT;

	return stat;
}

PUBFUNC XBOOL IMPEXP_IsRegisteredFileDownloading(_in_ char * filename,_out_ CTM_SESSION_HANDLE* session_handle )
{
	XDEBUG_DEFINE_FUNC(IMPEXP_IsRegisteredFileDownloading)
	
	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	int i,isDiff;			
	char filepath[IMPEXP_MAX_FILE_PATH_LENGTH];
	XBOOL isdownloading=XFALSE;
	XUSHORT contState;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);
	
	for (i=0;i<IMPEXP_MAX_SESSIONS;i++)
	{
		if (Sessions[i].handle != IMPEXP_HANDLE_ILLEGAL ) 
		{			
			stat=ImpexpGetContentFilePath(Sessions[i].progId, (XCHAR *)filepath);
			XDEBUG_LOW_REPORT_2(0u, "stat %d filepath=%s\n",stat,filepath);

			if(stat !=X_OK){
				XDEBUG_LOW_REPORT_1(0u, "stat:0x%x",stat);
				continue;
			}
			
			isDiff=XSTRING_stricmp((XUCHAR *)filename, (XUCHAR *)filepath);			
			XDEBUG_LOW_REPORT_1(0u, "find %d \n",isDiff);
			
			if(isDiff == 0)
			{
				stat = FSM_GetState(Sessions[i].fsmCont,&contState);
				XDEBUG_LOW_REPORT_1(0u, "stat %d \n",stat);

				if(stat !=X_OK){
					XDEBUG_LOW_REPORT_1(0u, "stat:0x%x",stat);
					continue;
				}
				
				if (contState == E_IMPEXP_CONT_STATE_IMPORTING)
				{
					*session_handle=Sessions[i].ctmData.sessionHandle;
					isdownloading=XTRUE;
					break;
				}
			}
		}
		else 
			XDEBUG_LOW_REPORT_1(0u, "Entry %d is empty\n",i);
	}
	
	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}
	
	XDEBUG_LOW_REPORT_2(0u, "End. stat:0x%x ret=%d\n",stat,isdownloading);	
	return isdownloading;
}


PUBFUNC XSTATUS IMPEXP_GetProgramID( _in_ IMPEXP_HANDLE handle ,_out_ XPROGRAM_ID *progId)
{
	XDEBUG_DEFINE_FUNC(IMPEXP_GetProgramI)
	
	XSTATUS stat = X_OK;	
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;	
	
	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);		

	stat = ImpexpGetSessionFromHandle(handle,&session);
	if (stat == IMPEXP_ERR_INVALID_HANDLE) {
		stat = IMPEXP_ERR_NO_PROGRESS_HANDLE;
	}
	XERR_OK_GO(stat);

	if (session->progId== XPROGRAM_ID_ILLEGAL) {
		stat = IMPEXP_ERR_INVALID_PROG_ID;
		XERR_OK_GO(stat);
	}

	/* if good CTM handle found: return it */
	*progId = session->progId;

	XDEBUG_LOW_REPORT_2(0u, "Impexp handle:%u, progId:%u", handle, *progId);

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}
	
	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;

}

/* PUBLIC FUNCTION TEMPLATE */
/*
PUBFUNC XSTATUS AAAAAA(IMPEXP_HANDLE handle) {

	XDEBUG_DEFINE_FUNC(AAAAAA)

	XSTATUS stat = X_OK;
	XSTATUS lockStat = X_ERROR;
	SESSION_ENTRY *session;

	lockStat = ImpexpLock();
	XERR_OK_AB_PRINT(lockStat);

	stat = ImpexpGetSessionFromHandle(handle,&session);
	XERR_OK_GO(stat);
	// DO WHAT YOU HAVE TO DO

	//change state machine (1 or 2) if needed

	XDEBUG_EXIT_POINT;

	if (lockStat == X_OK) {
		lockStat = ImpexpUnLock();
	}
	if (stat == X_OK) {
		stat = lockStat;
	}
	
	XDEBUG_LOW_REPORT_1(0u, "End. stat:0x%x",stat);
	return stat;
}
*/
