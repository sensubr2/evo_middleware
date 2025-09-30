/*****************************************************************************
*  Copyright (c) 2018  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : remote_qset
*  Task/Module Name    : remote_qset
*  File Name           : rqs_service.hpp
*  Author              : vasundhara kamat
*  Description         : Declares the services for remote quickset
*
******************************************************************************/
#ifndef _RQS_SERVICE_H_
#define _RQS_SERVICE_H_

#ifdef __cplusplus
extern "C"{
#endif

/******************************************************************************
 * Function: RQSProxyInit
 ******************************************************************************/
/*!
 *
 * \brief       This API is to init QS proxy
 *
 * \param[in]   None
 *
 * \param[out]  None
 *
 * \return      None
 ******************************************************************************/
void RQSProxyInit(void);

/******************************************************************************
 * Function: RQSServiceStart
 ******************************************************************************/
/*!
 *
 * \brief       This interface is to invoke DBUS service for creating session
 *              with RF4CEAPP quickset
 * \param[in]   RQS_API_REQUEST *request_info - remote quickset params like
 *              device address, device type, edid
 * \param[in]   RQS_API_RESPONSE_CB response_cbk - response callback
 * \param[out]  RQS_API_HANDLE *request_handle
 * \param[out]  RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return      RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSServiceStart(RQS_API_START_REQUEST *request_info,
                               RQS_API_RESPONSE_CB response_cbk,
                               RQS_API_HANDLE *request_handle,
                               RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQSServiceStop
 ******************************************************************************/
/*!
 *
 * \brief       This interface is to invoke DBUS service for destroying session
 *              with RF4CEAPP quickset
 * \param[in]   RQS_API_HANDLE request_handle
 * \param[out]  RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return      RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSServiceStop(RQS_API_HANDLE request_handle,
                             RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQSDoRestore
 ******************************************************************************/
/*!
 *
 * \brief      This interface is to invoke DBUS service for restoring remote
 *             configuration with RF4CEAPP quickset
 * \param[in]  RQS_API_HANDLE request_handle - request handle
 * \param[out] BOOLEAN *restore_initiated - true if initiated else false
 *
 * \return     RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSDoRestore(RQS_API_HANDLE request_handle,
                            BOOLEAN *restore_initiated);

/******************************************************************************
 * Function: RQSGetDeviceList
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for fetching the
 *                  device list from RF4CEAPP quickset
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_LIST_REQUEST *req_info - request info
 * \param[out]      RQS_API_DEVICE_LIST_RESPONSE *device_list
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetDeviceList(RQS_API_HANDLE request_handle,
                                RQS_API_DEVICE_LIST_REQUEST *req_info,
                                RQS_API_DEVICE_LIST_RESPONSE *device_list);

/******************************************************************************
 * Function: RQSSelectDevice
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for selecting
 *                  device from RF4CEAPP quickset
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_INFO *device - device info to be added
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSSelectDevice(RQS_API_HANDLE request_handle,
                               RQS_API_DEVICE_INFO *device);

/******************************************************************************
 * Function: RQSPrepareBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for preparing brand
 *                  list with RF4CEAPP quickset
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_PREPARE_BRAND_LIST *req_info -request info like filter
 *                  string, type of brand
 * \param[out]      RQS_API_PREPARE_BRAND_LIST_RESPONSE *response
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSPrepareBrandList(RQS_API_HANDLE request_handle,
                                   RQS_API_PREPARE_BRAND_LIST *req_info,
                                   RQS_API_PREPARE_BRAND_LIST_RESPONSE *response);

/******************************************************************************
 * Function: RQSGetBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for getting brand
 *                  list with RF4CEAPP quickset
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_REQUEST *req_info - req info
 * \param[out]      RQS_API_BRAND_LIST_RESPONSE *brand_list - brand list
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetBrandList(RQS_API_HANDLE request_handle,
                               RQS_API_BRAND_LIST_REQUEST *req_info,
                               RQS_API_BRAND_LIST_RESPONSE *brand_list);

/******************************************************************************
* Function: RQSSelectBrand
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for selecting brand
 *                  with RF4CEAPP quickset
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_TYPE brand_list_type - list type
 * \param[in]       RQS_API_BRAND_INFO *brand - brand info to be set
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSSelectBrand(RQS_API_HANDLE request_handle,
                              RQS_API_BRAND_LIST_TYPE brand_list_type,
                              RQS_API_BRAND_INFO *brand);

/******************************************************************************
 * Function: RQSConfirmWakeup
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for wakeup confirm
 *                  with RF4CEAPP quickset
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 *
 * \return          RQS_API_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSConfirmWakeup(RQS_API_HANDLE request_handle);

/******************************************************************************
 * Function: RQSUpdateValidationResult
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for sending the
 *                  validation result to RF4CEAPP quickset
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_VALIDATION_RESULT result
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSUpdateValidationResult(RQS_API_HANDLE request_handle,
                                         RQS_API_VALIDATION_RESULT result);

/******************************************************************************
 * Function: RQSGetVendorInfo
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for getting the
 *                  vendor info from RF4CEAPP quickset
 * \param[out]      UBYTE *vendor_info - vendor info string of RQS_API_VENDOR_INFO_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetVendorInfo(UBYTE *vendor_info,
                                RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQSTriggerDiagInfoFetch
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for triggering
 *                  diagnostic information fetch to RF4CEAPP quickset
 * \param[in]       UBYTE- *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSTriggerDiagInfoFetch(UBYTE *remote_dev_id,
                                       RQS_API_EXTENDED_ERROR *ext_error);

/******************************************************************************
 * Function: RQSGetDiagInfo
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for getting
 *                  RF4CEAPP quickset diagnostic information like codeset, volume lock
 * \param[in]       UBYTE *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 *       [out]      RQS_API_DIAG_INFO *diag_info - diagnostic information data
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error - extended error info
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSGetDiagInfo(UBYTE *remote_dev_id,
                              RQS_API_DIAG_INFO *diag_info,
                              RQS_API_EXTENDED_ERROR *ext_error);


/******************************************************************************
 * Function: RQSReset
 ******************************************************************************/
/*!
 *
 * \brief           This interface is to invoke DBUS service for reset the paired devices
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQSReset(RQS_API_EXTENDED_ERROR *ext_error);

#ifdef __cplusplus
}
#endif

#endif /*_RQS_SERVICE_H_*/
