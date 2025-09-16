/*****************************************************************************\
Copyright (C) 2007  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
\Implementation Details: C function implementation of CTM APIs
\*****************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */

/* project include files */
#include "ctm_ft_xdebug.h"
#include "ctm_common.h"
#include "ctm_control.h"
#include "ctm_listener.h"
#include "HandleBasedStoragePool.h"
#include "CTMSessionParamBag.hpp"
#include "CTMTransferParamBag.hpp"
#include "CTMListenersParamBag.hpp"
#include "CTMTask.hpp"
#include "CTM.hpp"
#include "CTMListenerAdapter.hpp"

/******************************************************************************\
  \Definitions
\******************************************************************************/
XDEBUG_DEFINE_VAR(CTM_FT)

XDEBUG_DEFINE_FILE("ctm_int.cpp", CTM_FT)

/* redefine file name to ensure it doesn't contain path */
#ifdef _FILE_NAME_
#undef _FILE_NAME_
#endif /* _FILE_NAME_ */

#define _FILE_NAME_ "ctm_int"

/* version string definitions */
#define CTN_FT_COMPONENT_STR    "CTM_FT"
#define VERSION_MAJOR		"3"
#define VERSION_MINOR		"22x"

/* In XTV6 main stream the branch id is 0. Branch id should be hard coded for each different project*/
#define CTM_FT_VERSION_STR VERSION_MAJOR".4."VERSION_MINOR

using namespace CTM_NS;
using namespace NDS_NS;

#ifndef _MSC_VER
#pragma instantiate StoragePool<CTMSessionParamBag, 1>
#pragma instantiate StoragePool<CTMTransferParamBag, 1>
#pragma instantiate StoragePool<CTMListenerRequestParamBag, CTM_STATE_LISTENERS_TABLE_SIZE+CTM_PROGRESS_LISTENERS_TABLE_SIZE>
#pragma instantiate HandleBasedStoragePool<CTMSessionParamBag, 1>
#pragma instantiate HandleBasedStoragePool<CTMTransferParamBag, 1>
#pragma instantiate HandleBasedStoragePool<CTMListenerRequestParamBag, CTM_STATE_LISTENERS_TABLE_SIZE+CTM_PROGRESS_LISTENERS_TABLE_SIZE>
#endif

/* TBD: fix this macro */
#define HANDLE_TO_SESSION(handle, session) \
    CTMSession* session = (CTM::getInstance()->getSessionByHandle(handle)); \
    if (!session) return CTM_ERR_INVALID_HANDLE



/******************************************************************************\
  \Constants
\******************************************************************************/

/* CTM interface */
static const unsigned long CTM_TASK_STACK_SIZE = 20480;
/* version string for WHAT.COM */

#ifdef XTVSER_CONFIG_PROJECT_FOXTEL
static const int CTM_TASK_NDS_PRIORITY = X_NDS_OS_PRIORITY_45;
#else
static const int CTM_TASK_NDS_PRIORITY = X_NDS_OS_PRIORITY_87;
#endif

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

/******************************************************************************\
  \Variables
\******************************************************************************/
#ifdef __cplusplus
extern "C" {
#endif

/* version string for WHAT.COM */
char *CTM_FT_VersionString = XTVSER_VERSION_STRING(CTN_FT_COMPONENT_STR, CTM_FT_VERSION_STR);

#ifdef __cplusplus
}
#endif

static HandleBasedStoragePool<CTMSessionParamBag, 1> sessionPBagPool("CTMSessionParamBag");
static HandleBasedStoragePool<CTMTransferParamBag, 1> transferPBagPool("CTMTransferParamBag");
static HandleBasedStoragePool<CTMListenerRequestParamBag, CTM_STATE_LISTENERS_TABLE_SIZE+CTM_PROGRESS_LISTENERS_TABLE_SIZE> listenerPBagPool("CTMListenerParamBag");

static XBOOL	isInitialized = XFALSE;
static XBOOL	disableDownload = XFALSE;

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  ctm_control.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
XSTATUS CTM_Run(void) {
	XDEBUG_DEFINE_FUNC(CTM_Run)
	XDEBUG_HIGH_REPORT_1(XDEBUG_LABU_MSG_FLAG, "CTM_FT VERSION %s", CTM_FT_VERSION_STR);
	CTMTask* task = CTMTask::getInstance();
	CHECK_STATUS_AND_RETURN(!task->init(), XSTATUS_ERROR);
	CHECK_STATUS_AND_RETURN(!task->run(CTM_TASK_NDS_PRIORITY, CTM_TASK_STACK_SIZE), XSTATUS_ERROR);

	#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
		XDEBUG_REGISTER(CTM_FT, XFALSE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_API), CTM_FT_VersionString, XDEBUG_UNIT_TEST_NONE);
	#else
		XDEBUG_REGISTER(CTM_FT, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_API), CTM_FT_VersionString, XDEBUG_UNIT_TEST_NONE);
	#endif
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTM_Shutdown(void){
	XDEBUG_DEFINE_FUNC(CTM_Shutdown)
	CTMTask* task = CTMTask::getInstance();
	CHECK_STATUS_AND_RETURN(!task->shutdown(), XSTATUS_ERROR);
	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTM_Init(void) {
	XDEBUG_DEFINE_FUNC(CTM_Init)

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTM_EnterMode(
	_in_	XSYSTEM_MODE_BITMASK	mode,
	_in_	XSYSTEM_MODE_ACTION 	action,
	_in_	XINIT_CHANGE_MODE_CALLBACK cb, 
	_in_	XULONG tag) {

	XDEBUG_DEFINE_FUNC(CTM_EnterMode)

	XSTATUS stat = XSTATUS_OK;

	switch (mode) {
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_PREPARE) {
				disableDownload = XTRUE;
			}
			break;
		case SYSTEM_MODE_FULL_PVR:
			if (action == E_XMODE_ACTION_PREPARE) {
				if (!isInitialized) {
					stat = CTM_Run();
					isInitialized = XTRUE;
				}
				disableDownload = XFALSE;
			}
			break;
		default:
			break;
	}

	return stat;
}

/*===========================================================================*/
XSTATUS CTM_StopDeviceActivity(
	_in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
	_in_	XSTOP_DEVICE_REASON				reason,
	_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
	_in_	XULONG							compTag) 
{
	XDEBUG_DEFINE_FUNC(CTM_StopDeviceActivity)

	return XSTATUS_OK;
}

/*===========================================================================*/
XSTATUS CTM_SessionParamsCreate(CTM_SESSION_PARAMS_HANDLE *pSessionParams)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionParamsCreate)
	XSTATUS stat = XSTATUS_OK;
	CTMSessionParamBag* v;
	*pSessionParams = sessionPBagPool.allocate(&v);
	if (STORAGE_POOL_HANDLE_ILLEGAL == *pSessionParams)
	{
		stat = CTM_ERR_CANT_ALLOCATE;
	}
	return stat;
}

/*===========================================================================*/
XSTATUS CTM_SessionParamsDestroy(CTM_SESSION_PARAMS_HANDLE sessionParams)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionParamsDestroy)
	XSTATUS stat = XSTATUS_OK;
	bool res;
	res = sessionPBagPool.release(sessionParams);
	if (false == res)
	{
		stat = CTM_ERR_INVALID_HANDLE;
	}
	return stat;
}

/*===========================================================================*/
XSTATUS CTM_SessionParamsSetImpExpHandle(CTM_SESSION_PARAMS_HANDLE sessionParams,
										 IMPEXP_HANDLE impexpSession)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionParamsSetImpExpHandle)
	XSTATUS stat = XSTATUS_OK;
	CTMSessionParamBag* pParamBag;

	bool res = sessionPBagPool.get(sessionParams, &pParamBag);
	if (false == res)
	{
		stat = CTM_ERR_INVALID_HANDLE;
	}
	if (XSTATUS_OK == stat)
	{
		res = pParamBag->setImpExpHandle(impexpSession);
		if (false == res)
		{
			stat = CTM_ERR_INVALID_PARAMS;
		}
	}
	return stat;
}

/*===========================================================================*/
XSTATUS CTM_SessionParamsSetTransferRequestUrl(CTM_SESSION_PARAMS_HANDLE sessionParams,
											   char const *pUrl)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionParamsSetTransferRequestUrl)
	XSTATUS stat = XSTATUS_OK;
	CTMSessionParamBag* pParamBag;

	bool res = sessionPBagPool.get(sessionParams, &pParamBag);
	if (false == res)
	{
		stat = CTM_ERR_INVALID_HANDLE;
	}
	if (XSTATUS_OK == stat)
	{
		res = pParamBag->setUrl(pUrl);
		if (false == res)
		{
			stat = CTM_ERR_INVALID_PARAMS;
		}
	}

	return stat;
}

/* CTM session interface */
/*===========================================================================*/
/* TBD: use handle based storage here - see ctm_glue.cpp */
XSTATUS CTM_SessionCreate(CTM_SESSION_PARAMS_HANDLE sessionParams,
						  CTM_SESSION_HANDLE *pSession)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionCreate)
	XSTATUS stat = XSTATUS_OK;
	CTMSessionParamBag* pParamBag = 0;
	CTMTransferRequest *requestObj = 0;
	CTMSession* sessionObj = 0;

	*pSession = CTM_SESSION_HANDLE_ILLEGAL;

	bool res = sessionPBagPool.get(sessionParams, &pParamBag);
	if (false == res)
	{
		stat = CTM_ERR_INVALID_HANDLE;
	}
	if (XSTATUS_OK == stat)
	{
		res = pParamBag->isBagComplete();
		if (false == res)
		{
			stat = CTM_ERR_INVALID_PARAMS;
		}
	}

	if (XSTATUS_OK != stat) {
		return stat;
	}
	else
	{
		stat = CTMTransferRequestFactory::getInstance()->createRequestFromUrl (
											pParamBag->getUrl(), &requestObj);
	}
	if (!requestObj) return XSTATUS_ERROR;
	stat = CTM::getInstance()->createSession(pParamBag->getImpExpHandle(),
					0x1234, requestObj,(CTMSession**)&sessionObj);
	if (XSTATUS_OK == stat)
	{
		*pSession = CTM::getInstance()->getHandleBySession(sessionObj);
	}
	return stat;
}


/*===========================================================================*/
XSTATUS CTM_SessionClose(CTM_SESSION_HANDLE session)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionClose)
	HANDLE_TO_SESSION(session, obj);
	XSTATUS st = obj->close();
	return st;
}

/*===========================================================================*/
XSTATUS CTM_TransferParamsCreate(CTM_TRANSFER_PARAMS_HANDLE *pTransferParams)
{
	XDEBUG_DEFINE_FUNC(CTM_TransferParamsCreate)
	XSTATUS stat = XSTATUS_OK;
	CTMTransferParamBag* v;
	*pTransferParams = transferPBagPool.allocate(&v);
	if (STORAGE_POOL_HANDLE_ILLEGAL == *pTransferParams)
	{
		stat = CTM_ERR_CANT_ALLOCATE;
	}
	return stat;
}

/*===========================================================================*/
XSTATUS CTM_TransferParamsDestroy(CTM_TRANSFER_PARAMS_HANDLE transferParams)
{
	XDEBUG_DEFINE_FUNC(CTM_TransferParamsDestroy)
	XSTATUS stat = XSTATUS_OK;
	bool res;
	res = transferPBagPool.release(transferParams);
	if (false == res)
	{
		stat = CTM_ERR_INVALID_HANDLE;
	}
	return stat;
}

/*===========================================================================*/
XSTATUS CTM_SessionTransferStart(CTM_SESSION_HANDLE session, CTM_CONTENT_TYPE type,
								 CTM_TRANSFER_PARAMS_HANDLE transferParams,
								CTM_TRANSFER_HANDLE *pTransfer)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionTransferStart)
	XSTATUS stat = XSTATUS_OK;
	if (disableDownload) {
		/* On live mode - downloads are disabled */
		stat = CTM_ERR_NOT_IMPLEMENTED;
	}
	else {
		HANDLE_TO_SESSION(session, obj);
		*pTransfer = session; /* very ugly implementation - use the session handle as a transfer handle, until I fix this. */
		stat = obj->download(type);
	}
	return stat;
}

/*===========================================================================*/
XSTATUS CTM_TransferStop(CTM_TRANSFER_HANDLE transfer)
{
	XDEBUG_DEFINE_FUNC(CTM_TransferStop)
	XSTATUS stat = XSTATUS_OK;
    HANDLE_TO_SESSION(transfer, obj);
	stat = obj->stop();
	return stat;
}

/*----------------------------------------------------------------------------*\
  ctm_listener.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
XSTATUS CTM_LISTENER_AttachProgressListener(CTM_TRANSFER_HANDLE transfer,
											CTM_LISTENER_PROGRESS_NOTIFY progress_listener,
											CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											CTM_LISTENER_HANDLE *pListener_handle)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_AttachProgressListener)
	*pListener_handle = CTM_LISTENER_HANDLE_ILLEGAL;
	XSTATUS stat = XSTATUS_OK;
	CTMListenerRequestParamBag* pParamBag;

	if (!listenerPBagPool.get(bag, &pParamBag))
		return CTM_ERR_INVALID_HANDLE;

	//Add a listener object to pool of progress listeners (synchronously)
	CTMProgressListenerImp *listener_obj = 0;
	CTM_SESSION_HANDLE sessionHandle = transfer; //currently, the transfer handle equals the session handle (refer to CTM_SessionTransferStart)
	HANDLE_TO_SESSION(sessionHandle, obj);
	stat = CTMProgressListenerAdapter::getInstance()->addListener(progress_listener, sessionHandle, transfer, pParamBag, &listener_obj);

	if (stat == XSTATUS_OK) {
		*pListener_handle = CTMProgressListenerAdapter::getInstance()->getHandleByListener(listener_obj);
		//add a progress listener inside the session (asynchronously)
		stat = obj->addProgressListener(*pListener_handle);
	}

	return stat;	
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_AttachStateListener(CTM_SESSION_HANDLE session,
											CTM_LISTENER_STATE_NOTIFY state_listener,
											CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											CTM_LISTENER_HANDLE *pListener_handle)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_AttachStateListener)
	*pListener_handle = CTM_LISTENER_HANDLE_ILLEGAL;
	XSTATUS stat = XSTATUS_OK;
	CTMListenerRequestParamBag* pParamBag;

	if (!listenerPBagPool.get(bag, &pParamBag))
		return CTM_ERR_INVALID_HANDLE;

	//Add a listener object to pool of state listeners (synchronously)
	CTMStateListenerImp *listener_obj = 0;
    HANDLE_TO_SESSION(session, obj);
	stat = CTMStateListenerAdapter::getInstance()->addListener(state_listener, session, pParamBag, &listener_obj);

	if (stat == XSTATUS_OK) {
		*pListener_handle = CTMStateListenerAdapter::getInstance()->getHandleByListener(listener_obj);
		//add a state listener inside the session (asynchronously)
		stat = obj->addStateListener(*pListener_handle);
	}

	return stat;	
}

/*===========================================================================*/
PUBFUNC XSTATUS CTM_LISTENER_Detach(CTM_LISTENER_HANDLE listenerHandle)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_Detach)
	XSTATUS stat = XSTATUS_OK;
	//find the listener-object - either in the state-listeners pool or in the progress-listeners pool
	//Note that the handle is unique (includes pull-id in its high-order bytes).
	CTMListener* pListener;
	CTM_SESSION_HANDLE session;
	pListener = CTMStateListenerAdapter::getInstance()->getListenerByHandle(listenerHandle);
	if (pListener) {
		//this is a state-listener
		CTMStateListenerImp* pStateListener = (CTMStateListenerImp*)pListener;
		pStateListener->getSessionHandle(session);
		HANDLE_TO_SESSION(session,obj);
		stat = obj->removeStateListener(listenerHandle);
	}
	else {
		pListener = CTMProgressListenerAdapter::getInstance()->getListenerByHandle(listenerHandle);
		if (pListener) {
			//This is a progress-listener
			CTMProgressListenerImp* pProgressListener = (CTMProgressListenerImp*)pListener;
			pProgressListener->getSessionHandle(session);
			HANDLE_TO_SESSION(session,obj);
			stat = obj->removeProgressListener(listenerHandle);
		}
		else {
			return CTM_ERR_INVALID_HANDLE;
		}
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CTM_LISTENER_RequestParamsCreate(CTM_LISTENER_REQUEST_PARAMS_HANDLE *pBag)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_RequestParamsCreate)
	CTMListenerRequestParamBag* v;
	*pBag = listenerPBagPool.allocate(&v);
	if (STORAGE_POOL_HANDLE_ILLEGAL == *pBag)
	{
		return CTM_ERR_CANT_ALLOCATE;
	}
	v->init();
	return XSTATUS_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CTM_LISTENER_RequestParamsDestroy(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_RequestParamsDestroy)
	if (listenerPBagPool.release(bag))
		return XSTATUS_OK;
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
PUBFUNC XSTATUS CTM_LISTENER_RequestParamsSetByteThreshold(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											  XULONG byte_threshold)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_RequestParamsSetByteThreshold)
	CTMListenerRequestParamBag* pParamBag;
	if (listenerPBagPool.get(bag, &pParamBag)) {
		pParamBag->setByteThreshold(byte_threshold);
		return XSTATUS_OK;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
PUBFUNC XSTATUS CTM_LISTENER_RequestParamsSetMaxDuration(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
												XDURATION max_duration)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_RequestParamsSetMaxDuration)
	CTMListenerRequestParamBag* pParamBag;
	if (listenerPBagPool.get(bag, &pParamBag)) {
		pParamBag->setMaxDuration(max_duration);
		return XSTATUS_OK;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
PUBFUNC XSTATUS CTM_LISTENER_RequestParamsSetMinDuration(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
												XDURATION min_duration)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_RequestParamsSetMinDuration)
	CTMListenerRequestParamBag* pParamBag;
	if (listenerPBagPool.get(bag, &pParamBag)) {
		pParamBag->setMinDuration(min_duration);
		return XSTATUS_OK;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
PUBFUNC XSTATUS CTM_LISTENER_RequestParamsSetUserData(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
										 XULONG user_data)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_RequestParamsSetUserData)
	CTMListenerRequestParamBag* pParamBag;
	if (listenerPBagPool.get(bag, &pParamBag)) {
		pParamBag->setUserData(user_data);
		return XSTATUS_OK;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetCurrByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pCurr_byte_count)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetCurrByteCount)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getCurrByteCount(*pCurr_byte_count))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetPrevByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pPrev_byte_count)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetPrevByteCount)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getPrevByteCount(*pPrev_byte_count))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetCurrTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pCurr_time_stamp)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetCurrTimeStamp)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getCurrTimeStamp(*pCurr_time_stamp))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetPrevTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pPrev_time_stamp)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetPrevTimeStamp)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getPrevTimeStamp(*pPrev_time_stamp))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetFileByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pFile_byte_count)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetFileByteCount)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getFileByteCount(*pFile_byte_count))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetUserData(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 XULONG *pUser_data)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetUserData)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getUserData(*pUser_data))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetErrorCode(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 CTM_TRANSFER_ERROR *pError_code)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetErrorCode)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getErrorCode(*pError_code))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetExtendedInfo(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									 CTM_NFY_EXT_INFO_TYPE	infoType,
									 CTM_NFY_EXT_INFO_VAL	*pExtendedInfo)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetExtendedInfo)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getExtendedInfo(infoType, *pExtendedInfo))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_LISTENER_GetSession(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 CTM_SESSION_HANDLE *pSession)
{
	XDEBUG_DEFINE_FUNC(CTM_LISTENER_GetSession)
	CTMListenerNotifyParamBag* pNotifyBag;
	if (notifyPBagPool.get(handle,&pNotifyBag)) {
		if (pNotifyBag->getSessionHandle(*pSession))
			return XSTATUS_OK;
		else
			return CTM_ERR_INVALID_PARAMS;
	}
	else
		return CTM_ERR_INVALID_HANDLE;
}

/*===========================================================================*/
XSTATUS CTM_SessionFindTransferByType(CTM_SESSION_HANDLE session, CTM_CONTENT_TYPE type, CTM_TRANSFER_HANDLE *pTransfer_array,
											int transfer_array_size, int *pActual_transfer_num)
{
	XDEBUG_DEFINE_FUNC(CTM_SessionFindTransferByType)
	//currently, ugly implementation - according to CTM_SessionTransferStart implementation

	//just check session validity
	HANDLE_TO_SESSION(session, obj);

	//check user's array size
	if (transfer_array_size > 0) {
		*pTransfer_array = session;
		*pActual_transfer_num = 1;
		return XSTATUS_OK;
	}
	else
		return CTM_ERR_INVALID_PARAMS;
}
