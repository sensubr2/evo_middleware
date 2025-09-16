#include "impexp.h"
#include "rcm.h"
#include "ctm_control.h"
#include "ctm_listener.h"

PUBFUNC XSTATUS RCM_AddClient(
	_in_	RCM_CLIENT			*p_client,
	_out_	RCM_CLIENT_HANDLE	*p_handle)
{
	return 0;
}


#if 0
PUBFUNC XSTATUS RCM_CreateJob(
					_in_		JOB_PARAMS			*p_params,
					_in_		RCM_CLIENT_HANDLE	client_handle,
					_out_		XRCM_JOB_HANDLE		*p_handle)
{
	static int handleValue = 1;

	*p_handle = handleValue++;

	return XSTATUS_OK;
}

PUBFUNC XSTATUS RCM_AssignJobResources(
			_in_	XRCM_JOB_HANDLE						job,
			_out_	RCM_RESOURCE_USES_ASSIGNMENT_SET	*p_assignment,
			_out_	RCM_ASSIGNMENT_REQUEST_STATUS		*p_result,
			_out_	RCM_JOB_FAIL_REASON_INFO			*p_info)
{
	return XSTATUS_OK;
}

PUBFUNC XSTATUS	RCM_EndBatchUpdate(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle)
{
	return XSTATUS_OK;
}


PUBFUNC XSTATUS	RCM_UpdateJob(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle,
					_in_		XRCM_JOB_HANDLE				job,
					_in_		RCM_JOB_UPDATE_INFO			*p_info)
{
	return XSTATUS_OK;
}


PUBFUNC XSTATUS	RCM_BeginBatchUpdate(
					_out_		RCM_BATCH_UPDATE_HANDLE		*p_handle)
{
	return XSTATUS_OK;
}

PUBFUNC XSTATUS IMPEXP_SessionStart(_in_ XPROGRAM_ID progId,
									_in_ IMPEXP_SESSION_CALLBACK callBack, _in_ void* tag,
									_out_  IMPEXP_HANDLE * handle )
{
	*handle = 1;
	
	return XSTATUS_OK;
}


XSTATUS IMPEXP_NewProgram(_in_ XPROGRAM_ID progId)
{
	return XSTATUS_OK;
}

XSTATUS IMPEXP_MD_StartPostProcessing(_in_ IMPEXP_HANDLE handle, 
											  _in_ IMPEXP_SESSION_CALLBACK callBack,
											  _in_ void* tag,
											  _in_ XCONNECTION xconnection)
{
	
	return XSTATUS_OK;
}

int FLM_Run(int priority, unsigned long stackSize)
{
	return XSTATUS_OK;
}

XSTATUS CTM_Run()
{
	return XSTATUS_OK;
}

XSTATUS CTM_SessionParamsCreate(CTM_SESSION_PARAMS_HANDLE *pSessionParams)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_SessionParamsDestroy(CTM_SESSION_PARAMS_HANDLE sessionParams)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_SessionParamsSetImpExpHandle(CTM_SESSION_PARAMS_HANDLE sessionParams,
		IMPEXP_HANDLE impexpSession)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_SessionParamsSetTransferRequestUrl(CTM_SESSION_PARAMS_HANDLE sessionParams,
		char const *pUrl)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_SessionCreate(CTM_SESSION_PARAMS_HANDLE sessionParams,
        CTM_SESSION_HANDLE *pSession)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_SessionClose (CTM_SESSION_HANDLE session)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_TransferParamsCreate (CTM_TRANSFER_PARAMS_HANDLE *pTransferParams)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_TransferParamsDestroy(CTM_TRANSFER_PARAMS_HANDLE transferParams)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_SessionTransferStart(CTM_SESSION_HANDLE session, CTM_CONTENT_TYPE type, CTM_TRANSFER_PARAMS_HANDLE transferParams,
		CTM_TRANSFER_HANDLE *pTransfer)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_AttachProgressListener(CTM_TRANSFER_HANDLE transfer,
											CTM_LISTENER_PROGRESS_NOTIFY progress_listener,
											CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											CTM_LISTENER_HANDLE *pListener_handle)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_AttachStateListener(CTM_SESSION_HANDLE session,
											CTM_LISTENER_STATE_NOTIFY state_listener,
											CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											CTM_LISTENER_HANDLE *pListener_handle)
{
	;
	*pListener_handle = 1;
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_Detach(CTM_LISTENER_HANDLE listenerHandle)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_RequestParamsCreate(CTM_LISTENER_REQUEST_PARAMS_HANDLE *pBag)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_RequestParamsDestroy(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_RequestParamsSetByteThreshold(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
											  XULONG byte_threshold)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_RequestParamsSetMaxDuration(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
												XDURATION max_duration)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_RequestParamsSetMinDuration(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
												XDURATION min_duration)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_RequestParamsSetUserData(CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
										 XULONG user_data)
{
	

	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetCurrByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pCurr_byte_count)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetPrevByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pPrev_byte_count)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetCurrTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pCurr_time_stamp)
{
	
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetPrevTimeStamp(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XDURATION *pPrev_time_stamp)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetFileByteCount(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
									  XI64 *pFile_byte_count)
{

	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetUserData(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 XULONG *pUser_data)
{
	

	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetErrorCode(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 CTM_TRANSFER_ERROR *pError_code)
{
	
	return XSTATUS_OK;
}

XSTATUS CTM_LISTENER_GetSession(CTM_LISTENER_NOTIFY_PARAMS_HANDLE handle,
								 CTM_SESSION_HANDLE *pSession)
{
	
	return XSTATUS_OK;
}
#endif
