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
*  Description         :  Quickset manager related headers.
*
******************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/
#ifndef __QS_MGR_H__
#define __QS_MGR_H__

#ifdef __cplusplus
extern "C"{
#endif

/*QS related information structure*/
extern QS_INFO f_qs_info;

/*prototypes*/

/*****************************************************************************
* Function Name :   QS_MGR_Init
* Description   :   API to Initialize the quickset.
* Parameters    :   QS_STRING db_path - Path of the DB.
*                   QS_DB_MODE session_mode - Session mode to be used
*                   QS_LOCALE_INFO *qs_locale - Region to be used
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_SUCCESS - Success
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_FAILED - Other failures
*****************************************************************************/
QS_API_STATUS QS_MGR_Init(_in_ QS_STRING db_path, _in_ QS_DB_MODE session_mode, _in_ QS_LOCALE_INFO *qs_locale, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_RegisterCbk
* Description   :   API to Register the notification callback functionality.
* Parameters    :   QS_SIGNAL_CBK signal_cbk - Signal Callback method.
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_SUCCESS - Success
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_FAILED - Other failures
*****************************************************************************/
QS_API_STATUS QS_MGR_RegisterCbk(_in_ QS_SIGNAL_CBK signal_cbk, _in_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_Start
* Description   :   API to start the quickset library.
* Parameters    :   QS_STRING db_path - Path of the database.
*                   QS_SESSION_MODE session_mode - Mode of the session
*                   QS_LOCALE_INFO qs_region - Region for which the db is created
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_SUCCESS - Success
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_FAILED - Other failures
*****************************************************************************/
QS_API_STATUS QS_MGR_Start(_in_ QS_STRING db_path, _in_ QS_DB_MODE session_mode, _in_ QS_LOCALE_INFO *qs_locale, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_Stop
* Description   :   API to stop the quickset library.
* Parameters    :   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_Stop(_out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_CreateSession
* Description   :   API to create the quickset session.
* Parameters    :   QS_SESSION_PARAM *session_param - Pointer to the session parameter
*                   QS_SESSION_HANDLE *session_handle - Out session handle
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_CreateSession(_in_ QS_SESSION_PARAM *session_param, _out_ QS_SESSION_HANDLE *session_handle, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_DestroySession
* Description   :   API to destroy the session.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_DestroySession(_in_ QS_SESSION_HANDLE session_handle, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_DoAutoDiscovery
* Description   :   API to do the auto discovery.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_DoAutoDiscovery(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_MGR_GetDeviceInfo
* Description   :   API to get the device information based on the start offset and request count.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_UINT32 start_offset - Start offset, starts from 0
*                   QS_UINT32 request_count - Request count, minimum 1
*                   QS_DEVICE_INFO *device_info - Device Info, memory should be released by the caller.
*                   QS_UINT32 *device_info_len - Length of the array.
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_GetDeviceInfo(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_UINT32 start_offset,
                                _in_ QS_UINT32 request_count, _out_ QS_DEVICE_INFO *device_info,
                                _out_ QS_UINT32 *device_info_len);

/*****************************************************************************
* Function Name :   QS_MGR_AddDevice
* Description   :   API to destroy the session.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_DEVICE_INFO *device_info - device info
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_AddDevice(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_DEVICE_INFO *device_info);

/*****************************************************************************
* Function Name :   QS_MGR_NotifyCBCodesetBinary
* Description   :   API to notify ir codeset binary.
* Parameters    :   QS_PAYLOAD_IR_CB ir_cb_codeset - payload of ir callback
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_NotifyCBCodesetBinary(_in_ QS_PAYLOAD_IR_CB *ir_cb_codeset);

/*****************************************************************************
* Function Name :   QS_MGR_RAPINotifyCBDataReceived
* Description   :   API to notify RAPI callback from remote.
* Parameters    :   QS_RAPI_DATA *rapi_data - RAPI data
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_RAPINotifyCBDataReceived(_in_ QS_RAPI_DATA *rapi_data);

/*****************************************************************************
* Function Name :   QS_MGR_WakeupConfirmed
* Description   :   API to intimate remote is wakedup.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle of quickset
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_WakeupConfirmed(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_MGR_DoManualDiscovery
* Description   :   API to do the manual discovery.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_DoManualDiscovery(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_MGR_NotifySignalCbk
* Description   :   API to notify the signal received from the quickset to the application.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_SIGNAL_TYPE type - Signal type
*                   QS_SIGNAL_PAYLOAD *payload - Signal payload
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_NotifySignalCbk(QS_SESSION_HANDLE session_handle, QS_SIGNAL_TYPE type, QS_SIGNAL_PAYLOAD *payload);

/*****************************************************************************
* Function Name :   QS_MGR_PrepareBrandInfo
* Description   :   API to prepare the brand info.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_BRAND_LIST_TYPE brand_type - The type could be either Popular or other brand
*                   QS_STRING filter_string - Filter string used for preparation
*                   QS_UINT32 *total_brand_count - Total brand count for the given filter string.
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_PrepareBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                            _in_ QS_BRAND_LIST_TYPE brand_type,
                                            _in_ QS_STRING filter_string,
                                            _out_ QS_UINT32 *total_brand_count);

/*****************************************************************************
* Function Name :   QS_MGR_GetBrandInfo
* Description   :   API to get the brand information.
*                   This API should be called only after QS_MGR_PrepareBrandInfo.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_BRAND_LIST_TYPE brand_type - The type could be either Popular or other brand
*                   QS_UINT32 start_offset - Start index from where the details to be fetched.
*                   QS_UINT32 request_count - No of items required, if the requested is
*                                            not available, copy the available items.
*                   QS_BRAND_INFO *brand_info - Copied brand information
*                   QS_UINT32 *total_brand_count - Total brand count copied.
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_GetBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                            _in_ QS_BRAND_LIST_TYPE brand_type,
                                            _in_ QS_UINT32 start_offset,
                                            _in_ QS_UINT32 request_count,
                                            _out_ QS_BRAND_INFO *brand_info,
                                            _out_ QS_UINT32 *total_brand_count);

/*****************************************************************************
* Function Name :   QS_MGR_SelectBrandInfo
* Description   :   API to select the brand information.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_BRAND_LIST_TYPE brand_type - The type could be either Popular or other brand
*                   QS_BRAND_INFO *brand_info - Brand information.
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_SelectBrandInfo(_in_ QS_SESSION_HANDLE session_handle,
                                            _in_ QS_BRAND_LIST_TYPE brand_type,
                                            _in_ QS_BRAND_INFO *brand_info);

/*****************************************************************************
* Function Name :   QS_MGR_Restore
* Description   :   API to restore the remote properties.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_BOOL *restore_status - The restore is required or not.
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_Restore(_in_ QS_SESSION_HANDLE session_handle,
                                            _out_ QS_BOOL *restore_status);

/*****************************************************************************
* Function Name :   QS_MGR_ManualKeyValidation
* Description   :   API for key validation in manual mode.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_ManualKeyValidation(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_MGR_ReportKeyValidationResult
* Description   :   API to report key validation result to quickset.
* Parameters    :   QS_SESSION_HANDLE session_handle - session handle
*                   QS_BOOL validation_result - key Validation true or false
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_ReportKeyValidationResult(_in_ QS_SESSION_HANDLE session_handle, _in_ QS_BOOL validation_result);

QS_API_STATUS QS_MGR_GetVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING qs_version, _out_ QS_UINT32 *ext_status);

QS_API_STATUS QS_MGR_GetDBVersion(_in_ QS_DB_MODE mode, _in_ QS_UINT32 version_len, _out_ QS_STRING db_version, _out_ QS_UINT32 *ext_status);

QS_API_STATUS QS_MGR_GetVendorInfo(_out_ QS_STRING info_str, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_TriggerDiagnosticInfo
* Description   :   API to trigger remote to get diagnostic information.
* Parameters    :   QS_INT8 *deviceID - device Mac address
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_TriggerDiagnosticInfo(_in_ QS_INT8 *deviceID, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_GetDiagnosticInfo
* Description   :   API to get diagnostic information.
* Parameters    :   QS_INT8 *deviceID - device Mac address
*                   QS_DIAGNOSTIC_DATA *diag_info - pointer to diagnostic information
*                   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_GetDiagnosticInfo(_in_ QS_INT8 *deviceID, _in_ QS_DIAGNOSTIC_DATA *diag_info, _out_ QS_UINT32 *ext_status);

/*****************************************************************************
* Function Name :   QS_MGR_HandleTimerExpiry
* Description   :   API to handle timer expiry.
* Parameters    :   QS_SESSION_HANDLE session_handle
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_HandleTimerExpiry(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_MGR_HandleWakeupTimerExpiry
* Description   :   API to handle Wakeup timer expiry.
* Parameters    :   QS_SESSION_HANDLE session_handle
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INVALID_PARAMETER - Invalid Param
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_HandleWakeupTimerExpiry(_in_ QS_SESSION_HANDLE session_handle);

/*****************************************************************************
* Function Name :   QS_MGR_Reset
* Description   :   API to reset the quickset library.
* Parameters    :   QS_UINT32 *ext_status - OUT UEI status, if API_STATUS is QS_API_STATUS_INTERNAL_FAILURE
* Changes       :
* Returns       :   QS_API_STATUS_FAILED - Library not initialized and other failures
*                   QS_API_STATUS_INTERNAL_FAILURE - UEI failure
*                   QS_API_STATUS_SUCCESS - Success
*****************************************************************************/
QS_API_STATUS QS_MGR_Reset(_out_ QS_UINT32 *ext_status);

#ifdef __cplusplus
}
#endif

#endif /* __QS_MGR_H__ */

