/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for RCU Config Module
 *  File Name           :  rcuconfig.h
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
#ifndef _RCUCONFIG_H_
#define _RCUCONFIG_H_

/***************** Macros *****************************************************/

/***************** local structure and enumaration declaration ****************/

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigRegisterResponseHandler
 * Description   :   Function to register for the response callback.
 * Parameters    :   RQS_API_RESPONSE_CB handler - listener method.
 *
 * Returns       :   None
 *
 *****************************************************************************/
void ENGAPIRCUConfigRegisterResponseHandler(_in_ RQS_API_RESPONSE_CB handler);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigStart
 * Description   :   Function to start the RCU configuration.
 * Parameters    :   RQS_API_START_REQUEST *request_info
 *                   RQS_API_HANDLE *request_handle
 *                   RQS_API_EXTENDED_ERROR *ext_error
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if configuration started successfully.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if request sent is failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigStart(
                    _in_ RQS_API_START_REQUEST     *request_info,
                    _out_ RQS_API_HANDLE            *request_handle,
                    _out_ RQS_API_EXTENDED_ERROR    *ext_error);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigStop
 * Description   :   Function to stop the RCU configuration.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   RQS_API_EXTENDED_ERROR *ext_error
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if configuration stopped successfully.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if stop request is failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigStop(
                    _in_ RQS_API_HANDLE          request_handle,
                    _out_ RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigRestore
 * Description   :   Function to restore the RCU configuration.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   BOOLEAN *restore_initiated
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if configuration restore request triggered successfully.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if restore is failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigRestore(
                    _in_ RQS_API_HANDLE request_handle,
                    _out_ BOOLEAN       *restore_initiated);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigGetDeviceList
 * Description   :   Function to get the RCU configuration device list available.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   RQS_API_DEVICE_LIST_REQUEST    *req_info
 *                   RQS_API_DEVICE_LIST_RESPONSE  *device_list
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if successfully retrieved the device.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if retrieval is failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigGetDeviceList(
                    _in_ RQS_API_HANDLE                 request_handle,
                    _in_ RQS_API_DEVICE_LIST_REQUEST    *req_info,
                    _out_ RQS_API_DEVICE_LIST_RESPONSE  *device_list);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigSelectDevice
 * Description   :   Function to select the device for RCU configuration.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   RQS_API_DEVICE_INFO    *device_info
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if RCU configuration for the device selected successfully.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if device selection failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigSelectDevice(
                    _in_ RQS_API_HANDLE         request_handle,
                    _in_ RQS_API_DEVICE_INFO    *device_info);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigPrepareBrandList
 * Description   :   Function to prepare the brand list with filter string.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   RQS_API_PREPARE_BRAND_LIST          *req_info,
 *                   RQS_API_PREPARE_BRAND_LIST_RESPONSE *response
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if successfully prepared the brand list.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if prepare is failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigPrepareBrandList(
                    _in_ RQS_API_HANDLE                         request_handle,
                    _in_ RQS_API_PREPARE_BRAND_LIST             *req_info,
                    _out_ RQS_API_PREPARE_BRAND_LIST_RESPONSE   *response);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigGetBrandList
 * Description   :   Function to get the RCU configuration brands available.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   RQS_API_BRAND_LIST_REQUEST   *req_info
 *                   RQS_API_BRAND_LIST_RESPONSE  *brand_list
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if successfully retrieved the device.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if retrieval is failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigGetBrandList(
                    _in_ RQS_API_HANDLE                 request_handle,
                    _in_ RQS_API_BRAND_LIST_REQUEST     *req_info,
                    _out_ RQS_API_BRAND_LIST_RESPONSE   *brand_list);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigSelectBrand
 * Description   :   Function to select the brand for RCU configuration.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   RQS_API_BRAND_LIST_TYPE    brand_list_type
 *                   RQS_API_BRAND_INFO         *brand_info
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if RCU configuration for the brand selected successfully.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if brand selection failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigSelectBrand(
                    _in_ RQS_API_HANDLE             request_handle,
                    _in_ RQS_API_BRAND_LIST_TYPE    brand_list_type,
                    _in_ RQS_API_BRAND_INFO         *brand_info);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigConfirmWakeup
 * Description   :   Function to specify the Remote wakeup confirmation.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if remote wakeup is accepted.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if remote wakeup not accepted.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigConfirmWakeup(_in_ RQS_API_HANDLE request_handle);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigUpdateValidationResult
 * Description   :   Function to update the key validation result.
 * Parameters    :   RQS_API_HANDLE *request_handle
 *                   RQS_API_VALIDATION_RESULT  result
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if key validation result updated successfully.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if validation result update failed.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigUpdateValidationResult(
                    _in_ RQS_API_HANDLE             request_handle,
                    _in_ RQS_API_VALIDATION_RESULT  result);

/*****************************************************************************
*
* Function Name :   RCUCONFIG_EventHandler
* Description   :   Function to handle self events posted by this module.
*
* Parameters    :   _in_ ULONG event - rcu config command event type.
*                   _in_ payload  - payload
*
* Returns       :   STATUS - OK if start is successfully.
*                            NOT_OK if fails
*****************************************************************************/
STATUS RCUCONFIG_EventHandler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigGetVendorInfo
 * Description   :   Function to get the vendor information from remote.
 * Parameters    :   UBYTE *vendor_info
 *                   RQS_API_EXTENDED_ERROR *ext_error
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if Get the vendor information.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if not fetched vendor information.
 *
 *****************************************************************************/

RQS_API_STATUS ENGAPIRCUConfigGetVendorInfo(_in_ UBYTE *vendor_info, _out_ RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigTriggerDiagInfoFetch
 * Description   :   Function to trigger the diagnostics information from the Remote.
 * Parameters    :   UBYTE *remote_dev_id
 *                   RQS_API_EXTENDED_ERROR *ext_error
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if triggered the diagnostics information from the Remote.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if remote failed to trigger.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigTriggerDiagInfoFetch(_in_ UBYTE *remote_dev_id, _out_ RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigRQS_API_GetDiagInfo
 * Description   :   ENGAPIRCUConfigTriggerDiagInfoFetch() should be called and wait for min 2 sec before calling this function to get the diagnostics information
 * Parameters    :   UBYTE *remote_dev_id
 *                   RQS_API_DIAG_INFO *diag_info
 *                   RQS_API_EXTENDED_ERROR *ext_error
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if successfully received diagnostics information from the remote.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if failed to get the diagnostics information.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigRQS_API_GetDiagInfo(_in_ UBYTE *remote_dev_id,_in_ RQS_API_DIAG_INFO *diag_info, _out_ RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 *
 * Function Name :   ENGAPIRCUConfigReset
 * Description   :   Function to reset the quickset.
 * Parameters    :   RQS_API_EXTENDED_ERROR *ext_error
 *
 * Returns       :   RQS_API_STATUS -
 *                      RQS_API_STATUS_OK
 *                          if successfully reset the remote properties.
 *                      RQS_API_STATUS_INVALID_PARAMETER if invalid params passed.
 *                      RQS_API_STATUS_NOT_OK or others if failed to reset.
 *
 *****************************************************************************/
RQS_API_STATUS ENGAPIRCUConfigReset(_out_ RQS_API_EXTENDED_ERROR    *ext_error);

#endif /* _RCUCONFIG_H_ */

