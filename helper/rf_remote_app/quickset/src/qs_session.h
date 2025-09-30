/*****************************************************************************
*  Copyright(c) 2018  : Cisco Video Technologies Pvt :Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Video Technologies Pvt Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  RFRemoteApp
*  Task/Module Name    :  quickset
*  File Name           :  qs.h
*  Author              :  Uvaraja Pandian
*
*  Description         :
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef __QS_SESSION_H__
#define __QS_SESSION_H__

#ifdef __cplusplus
extern "C"{
#endif
/*prototypes*/
/*****************************************************************************
* Function Name :   QSESSION_Init
* Description   :   API init quickset library
* Parameters    :   None
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
void QSESSION_Init(void);

/*****************************************************************************
* Function Name :   QSESSION_GetSessionInfo
* Description   :   API to get session.information
* Parameters    :   QS_SESSION_HANDLE session_handle
*               :   QS_SESSION *qs_session - returned session structure
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_GetSessionInfo(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_SESSION **qs_session);

/*****************************************************************************
* Function Name :   QSESSION_GetActiveSessionHandle
* Description   :   API to active session.handle
* Parameters    :   QS_SESSION_HANDLE session_handle
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_GetActiveSessionHandle(_in_ QS_SESSION_HANDLE *session_handle);

/*****************************************************************************
* Function Name :   QSESSION_Create
* Description   :   API to create quickset session.
* Parameters    :   QS_SESSION_PARAM session_param
*               :   QS_CONTROLLER_TYPE *contrlr_type - controller type is Auto or manual
*               :   QS_SESSION_HANDLE *session_handle - session handle of quickset
*               :   QS_UINT32 *ext_status - extension status value
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_Create(_in_ QS_SESSION_PARAM *session_param, _out_ QS_CONTROLLER_TYPE *contrlr_type,
                                _out_ QS_SESSION_HANDLE *session_handle, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QSESSION_Destroy
* Description   :   API to get device information.
* Parameters    :   QS_SESSION_HANDLE session_handle
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_Destroy(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QSESSION_DoAutoDiscovery
* Description   :   API to do Autoscan discovery.
* Parameters    :   QS_SESSION qs_session
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_DoAutoDiscovery(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   QSESSION_GetDeviceInfo
* Description   :   API to get device information.
* Parameters    :   QS_SESSION qs_session
*               :   QS_UINT32 start_offset - starting offset
*               :   QS_UINT32 request_count - no of request count
*               :   QS_DEVICE_INFO *device_info - Pointer to device information structure
*               :   QS_UINT32 *device_info_len - length if deivce information
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_GetDeviceInfo(_in_ QS_SESSION *qs_session, _in_ QS_UINT32 start_offset,
                                _in_ QS_UINT32 request_count, _out_ QS_DEVICE_INFO *device_info,
                                _out_ QS_UINT32 *device_info_len);

/*****************************************************************************
* Function Name :   QSESSION_AddDevice
* Description   :   API add device into list.
* Parameters    :   QS_SESSION qs_session
*               :   QS_DEVICE_INFO *device_info - device information structure
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_AddDevice(_in_ QS_SESSION *qs_session,
                                        _in_ QS_DEVICE_INFO *device_info);

/*****************************************************************************
* Function Name :   QSESSION_DownloadCodesetBinary
* Description   :   API donload remote codeset to remote remote.
* Parameters    :   QS_SESSION qs_session
*               :   QS_PAYLOAD_IR_CB *ir_cb_codeset - payload of IR callback structure
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_DownloadCodesetBinary(_in_ QS_SESSION *qs_session,_in_ QS_PAYLOAD_IR_CB *ir_cb_codeset);

/*****************************************************************************
* Function Name :   QSESSION_RAPINotifyCBDataReceived
* Description   :   API recieve RAPI callback from remote.
* Parameters    :   QS_SESSION qs_session
*               :   QS_RAPI_DATA *rapi_data - RAPI data structure
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_RAPINotifyCBDataReceived(_in_ QS_SESSION *qs_session, QS_RAPI_DATA *rapi_data);

/*****************************************************************************
* Function Name :   QSESSION_WakeupConfirmed
* Description   :   API to confirm wakeup confired.
* Parameters    :   QS_SESSION qs_session
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_WakeupConfirmed(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   QSESSION_SelectBrandInfo
* Description   :   API to prepare brand information list.
* Parameters    :   QS_SESSION qs_session
*                   QS_BRAND_LIST_TYPE brand_list_type - whether it is popular or others
*                   QS_STRING filter_str - filter string
*                   QS_UINT32 *total_brand_count - returned brand counts
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_PrepareBrandInfo(_in_ QS_SESSION *qs_session, _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                            _in_ QS_STRING filter_str, _out_ QS_UINT32 *total_brand_count);

/*****************************************************************************
* Function Name :   QSESSION_SelectBrandInfo
* Description   :   API to select brand information.
* Parameters    :   QS_SESSION qs_session
*                   QS_BRAND_LIST_TYPE brand_list_type - whether it is popular or others
*                   QS_BRAND_INFO *brand_info - list of brand names
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_SelectBrandInfo(_in_ QS_SESSION *qs_session,
                                        _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                        _in_ QS_BRAND_INFO *brand_info);

/*****************************************************************************
* Function Name :   QSESSION_GetBrandInfo
* Description   :   API for Manual discovery.
* Parameters    :   QS_SESSION qs_session
*                   QS_BRAND_LIST_TYPE brand_list_type - whether it is popular or others
*                   QS_UINT32 start_offset - starting offset to fetch list
*                   QS_UINT32 req_count - list count
*                   QS_BRAND_INFO *brand_info - list of brand names
*                   QS_UINT32 *total_brand_count - returned brand counts
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_GetBrandInfo(_in_ QS_SESSION *qs_session,
                                        _in_ QS_BRAND_LIST_TYPE brand_list_type,
                                        _in_ QS_UINT32 start_offset,
                                        _in_ QS_UINT32 req_count,
                                        _out_ QS_BRAND_INFO *brand_info,
                                        _out_ QS_UINT32 *total_brand_count);

/*****************************************************************************
* Function Name :   QSESSION_DoManualDiscovery
* Description   :   API for Manual discovery.
* Parameters    :   QS_SESSION qs_session
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_DoManualDiscovery(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   QSESSION_ManualKeyValidation
* Description   :   API for Manual key validation.
* Parameters    :   QS_SESSION qs_session
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_ManualKeyValidation(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   QSESSION_ReportKeyValidationResult
* Description   :   API to Report key validation result.
* Parameters    :   QS_SESSION qs_session
*                   QS_BOOL result - result is TRUE or FALSE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_ReportKeyValidationResult(_in_ QS_SESSION *qs_session, _in_ QS_BOOL result);

/*****************************************************************************
* Function Name :   QSESSION_DoRemoteRestore
* Description   :   API to restore.
* Parameters    :   QS_SESSION qs_session
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_DoRemoteRestore(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   QSESSION_TriggerDiagnosticInfo
* Description   :   API to trigget to get diagnostic information.
* Parameters    :   QS_INT8 *deviceID - device mac address
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_TriggerDiagnosticInfo(_in_ QS_INT8 *deviceID);

/*****************************************************************************
* Function Name :   QSESSION_RAPINotifyDiagnosticInfo
* Description   :   API to notify with diagnostic information.
* Parameters    :   QS_RAPI_DATA *rapi_data - RAPI data structure
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_RAPINotifyDiagnosticInfo(_in_ QS_RAPI_DATA *rapi_data);

/*****************************************************************************
* Function Name :   QSESSION_GetDiagnosticInfo
* Description   :   API to get diagnostic information.
* Parameters    :   QS_INT8 *deviceID - device Mac address
*                   QS_DIAGNOSTIC_DATA *diag_info - pointer to diagnostic information
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_GetDiagnosticInfo(_in_ QS_INT8 *deviceID, _in_ QS_DIAGNOSTIC_DATA *diag_info);

/*****************************************************************************
* Function Name :   QSESSION_HandleTimerExpiry
* Description   :   API to handle timer expiry.
* Parameters    :   QS_SESSION qs_session
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_HandleTimerExpiry(_in_ QS_SESSION *qs_session);

/*****************************************************************************
* Function Name :   QSESSION_HandleWakeupTimerExpiry
* Description   :   API to handle Wakeup timer expiry.
* Parameters    :   QS_SESSION qs_session
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QSESSION_HandleWakeupTimerExpiry(_in_ QS_SESSION *qs_session);

#ifdef __cplusplus
}
#endif

#endif /* __QS_SESSION_H__ */


