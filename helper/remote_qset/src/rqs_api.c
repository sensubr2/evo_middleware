/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      : remote_qset
*  Task/Module Name  : remote_qset(remote quickset)
*  File Name         : rqs_api.c
*  Author            : Vasundhara Kamat
*
*  Description       : API's for remote quickset feature
*
******************************************************************************
/* Includes */
/* Standard includes */
#include <stdio.h>

/* General includes */
#include "type.h"

/* Intermodule includes */
#include "system_common.h"
#include "systemutil_thread.h"

/* Intramodule includes */
#include "rqs_api.h"
#include "rqs_service.hpp"

#ifdef ENABLE_RQS_DBG
#define RQS_DBG(params) printf("rqs_api.c %d> ", __LINE__); printf params; printf("\n");
#else
#define RQS_DBG(params)
#endif

#define RQS_PROXY_PRIORITY   (236)
#define RQS_PROXY_STACK_SIZE (2048 * 4)
#define RQS_PROXY_THREAD_NAME "RQS_PROXY"
#define SYSTEMUTIL_THR_RQS_PROXY_INITIALIZER_VALUE {RQS_PROXY_PRIORITY, RQS_PROXY_STACK_SIZE, NULL, 0}

/******************************************************************************
 * Function: RQS_Proxy_Thread
 ******************************************************************************/
/*!
 *
 * \brief       RQS Proxy task
 *
 * \param[in]   void *payload
 *
 * \param[out]  void *
 *
 * \return      None
 ******************************************************************************/
void *RQS_Proxy_Thread(void *payload)
{
   /* CQ  : CSCvm45858
    * If QS proxy initialization happens before the QS adaptor
    * initialization(in rfapp) , the signals notified from rfapp is not recieved
    * The delay is added according this analysis.But in standalone sample code
    * if proxy init happens before the adaptor init no issues seen.So further anaysis
    * required on this. Temporary fix is included till we conclude on that analysis
    * */

   OSTimeDly(500);
   RQSProxyInit();
}

/******************************************************************************
 * Function: RQS_API_Init
 ******************************************************************************/
/*!
 *
 * \brief       Creates the RQS proxy thread
 *
 * \param[in]   None
 *
 * \param[out]  None
 *
 * \return      None
 ******************************************************************************/
void RQS_API_Init(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;
    SYSTEM_STATUS util_thr_status = SYSTEM_STATUS_NOT_OK;
    SYSTEMUTIL_THR_Thread_t rqs_thread_hdl = SYSTEMUTIL_THR_RQS_PROXY_INITIALIZER_VALUE;

    RQS_DBG(("RQS_API_Init: Entry"));

    util_thr_status = SYSTEMUTIL_THR_Create(&rqs_thread_hdl,
                                            RQS_PROXY_THREAD_NAME,
                                            RQS_Proxy_Thread,
                                            NULL,
                                            NULL);

    if(SYSTEM_STATUS_IS_OK(util_thr_status))
    {
        status = SYSTEM_STATUS_OK;
    }
    RQS_DBG(("RQS_API_Init: Exit status %x", status));
}

/******************************************************************************
 * Function: RQS_API_Start
 ******************************************************************************/
/*!
 *
 * \brief       This API is to start remote device configuration
 *
 * \param[in]   RQS_API_REQUEST *request_info - remote quickset params like
 *              device address, device type, edid
 * \param[in]   RQS_API_RESPONSE_CB response_cbk - response callback
 * \param[out]  RQS_API_HANDLE *request_handle
 * \param[out]  RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return      RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_Start(RQS_API_START_REQUEST *request_info,
                             RQS_API_RESPONSE_CB response_cbk,
                             RQS_API_HANDLE *request_handle,
                             RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_Start: Entry"));

    if((request_info != NULL) &&(response_cbk != NULL) &&
        (request_handle != NULL) && (ext_error != NULL))
    {
        status = RQSServiceStart(request_info, response_cbk,
                                 request_handle, ext_error);
    }
    RQS_DBG(("RQS_API_Start: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_Stop
 ******************************************************************************/
/*!
 *
 * \brief      This API is to stop remote device configuration
 *
 * \param[in]  RQS_API_HANDLE request_handle - request handle
 * \param[out] RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return     RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_Stop(RQS_API_HANDLE request_handle,
                            RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_Stop: Entry"));

    if((ext_error != NULL) && (request_handle != RQS_API_HANDLE_INVALID))
    {
        status = RQSServiceStop(request_handle, ext_error);
    }

    RQS_DBG(("RQS_API_Stop: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_DoRestore
 ******************************************************************************/
/*!
 *
 * \brief      This API is to restore remote device configuration. This shall be
 *             called prior to stopping remote device configuration
 * \param[in]  RQS_API_HANDLE request_handle - request handle
 * \param[out] BOOLEAN *restore_initiated - true if initiated else false
 *
 * \return     RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_DoRestore(RQS_API_HANDLE request_handle,
                                 BOOLEAN *restore_initiated)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_DoRestore: Entry"));

    if((restore_initiated != NULL) && (request_handle != RQS_API_HANDLE_INVALID))
    {
        status = RQSDoRestore(request_handle, restore_initiated);
    }

    RQS_DBG(("RQS_API_DoRestore: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_GetDeviceList
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get remote configuration device list. This shall
 *                  be called on RQS_API_EV_SELECT_DEVICE notification
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_LIST_REQUEST *req_info - request info
 * \param[out]      RQS_API_DEVICE_LIST_RESPONSE *device_list 
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_GetDeviceList(RQS_API_HANDLE request_handle,
                                     RQS_API_DEVICE_LIST_REQUEST *req_info,
                                     RQS_API_DEVICE_LIST_RESPONSE *device_list)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_GetDeviceList: Entry"));

    if((req_info != NULL) && (device_list != NULL) &&
       (device_list->device_list != NULL) &&
       (request_handle != RQS_API_HANDLE_INVALID))
    {
        status = RQSGetDeviceList(request_handle, req_info, device_list);
    }

    RQS_DBG(("RQS_API_GetDeviceList: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_SelectDevice
 ******************************************************************************/
/*!
 *
 * \brief           This API is to select device from list of devices
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_DEVICE_INFO *device - device info to be added
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_SelectDevice(RQS_API_HANDLE request_handle,
                                    RQS_API_DEVICE_INFO *device)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_SelectDevice: Entry"));

    if((device != NULL) && (request_handle != RQS_API_HANDLE_INVALID))
    {
        status = RQSSelectDevice(request_handle, device);
    }

    RQS_DBG(("RQS_API_SelectDevice: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_PrepareBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This API is to prepare brand list. This should be called
 *                  on RQS_API_EV_SELECT_BRAND notification
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_PREPARE_BRAND_LIST *req_info -request info like filter
 *                  string, type of brand
 * \param[out]      RQS_API_PREPARE_BRAND_LIST_RESPONSE *response
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_PrepareBrandList(RQS_API_HANDLE request_handle,
                                        RQS_API_PREPARE_BRAND_LIST *req_info,
                                        RQS_API_PREPARE_BRAND_LIST_RESPONSE *response)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_PrepareBrandList: Entry"));

    if((req_info != NULL) && (request_handle != RQS_API_HANDLE_INVALID)
        && (response != NULL))
    {
        status = RQSPrepareBrandList(request_handle, req_info, response);
    }

    RQS_DBG(("RQS_API_PrepareBrandList: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_GetBrandList
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get brand list. This should be called
 *                  after brand list count is available
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_REQUEST *req_info - req info
 * \param[out]      RQS_API_BRAND_LIST_RESPONSE *brand_list - brand list
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_GetBrandList(RQS_API_HANDLE request_handle,
                                    RQS_API_BRAND_LIST_REQUEST *req_info,
                                    RQS_API_BRAND_LIST_RESPONSE *brand_list)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_GetBrandList: Entry"));

    if((req_info != NULL) && (request_handle != RQS_API_HANDLE_INVALID)
        && (brand_list != NULL) && (brand_list->brand_list != NULL))
    {
        status = RQSGetBrandList(request_handle, req_info, brand_list);
    }

    RQS_DBG(("RQS_API_GetBrandList: exit status %x", status));

    return (status);
}

/******************************************************************************
* Function: RQS_API_SelectBrand
 ******************************************************************************/
/*!
 *
 * \brief           This API is to select brand. This should be called
 *                  after brand list is available
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_BRAND_LIST_TYPE brand_list_type - list type
 * \param[in]       RQS_API_BRAND_INFO *brand - brand info to be set
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_SelectBrand(RQS_API_HANDLE request_handle,
                                   RQS_API_BRAND_LIST_TYPE brand_list_type,
                                   RQS_API_BRAND_INFO *brand)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_SelectBrand: Entry"));

    if((brand != NULL) && (request_handle != RQS_API_HANDLE_INVALID)
        && (brand_list_type != RQS_API_BRAND_LIST_TYPE_INVALID))
    {
        status = RQSSelectBrand(request_handle, brand_list_type, brand);
    }

    RQS_DBG(("RQS_API_SelectBrand: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_ConfirmWakeup
 ******************************************************************************/
/*!
 *
 * \brief           This API is to confirm wakeup of device. This shall
 *                  be called on RQS_API_EV_WAKEUP_DEVICE notification.
 *
 * \param[in]       RQS_API_HANDLE request_handle - request handle
 *
 * \return          RQS_API_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_ConfirmWakeup(RQS_API_HANDLE request_handle)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_ConfirmWakeup: Entry"));

    if(request_handle != RQS_API_HANDLE_INVALID)
    {
        status = RQSConfirmWakeup(request_handle);
    }

    RQS_DBG(("RQS_API_ConfirmWakeup: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_UpdateValidationResult
 ******************************************************************************/
/*!
 *
 * \brief           This API is to confirm if the validation was successfull/failure.
 *                  This shall be called on RQS_API_EV_PERFORM_VALIDATION notification.
 *
 * \param[in]       RQS_API_API_HANDLE request_handle - request handle
 * \param[in]       RQS_API_VALIDATION_RESULT result
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_UpdateValidationResult(RQS_API_HANDLE request_handle,
                                              RQS_API_VALIDATION_RESULT result)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_UpdateValidationResult: Entry"));

    if((request_handle != RQS_API_HANDLE_INVALID) &&
        (result != RQS_API_VALIDATION_RESULT_UNDEF))
    {
        status = RQSUpdateValidationResult(request_handle, result);
    }

    RQS_DBG(("RQS_API_UpdateValidationResult: exit status %x", status));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_GetVendorInfo
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get vendor info string
 *
 * \param[out]      UBYTE *vendor_info - vendor info string of RQS_API_VENDOR_INFO_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_GetVendorInfo(UBYTE *vendor_info,
                                     RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_GetVendorInfo: Entry"));

    if((vendor_info != NULL) && (ext_error != NULL))
    {
        status = RQSGetVendorInfo(vendor_info, ext_error);
    }

    RQS_DBG(("RQS_API_GetVendorInfo: exit status %x", status));

    return (status);

}

/******************************************************************************
 * Function: RQS_API_TriggerDiagInfoFetch
 ******************************************************************************/
/*!
 *
 * \brief           This API is to trigger diagnostic information fetch
 * \param[in]       UBYTE *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_TriggerDiagInfoFetch(UBYTE *remote_dev_id,
                                            RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_TriggerDiagInfoFetch: Entry"));

    if((remote_dev_id != NULL) && (ext_error != NULL))
    {
        status = RQSTriggerDiagInfoFetch(remote_dev_id, ext_error);
    }

    RQS_DBG(("RQS_API_TriggerDiagInfoFetch: exit status %x error id %x", status, ext_error->error_id));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_GetDiagInfo
 ******************************************************************************/
/*!
 *
 * \brief           This API is to get diagnostic information like codeset, volume lock
 * \param[in]       UBYTE *remote_dev_id - remote device ID of RQS_API_DEVICE_ID_LENGTH_MAX
 *       [out]      RQS_API_DIAG_INFO *diag_info - diagnostic information data
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error - extended error info
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_GetDiagInfo(UBYTE *remote_dev_id,
                                   RQS_API_DIAG_INFO *diag_info,
                                   RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_GetDiagInfo: Entry"));

    if((remote_dev_id != NULL) && (diag_info != NULL) && (ext_error != NULL))
    {
        status = RQSGetDiagInfo(remote_dev_id, diag_info, ext_error);
    }

    RQS_DBG(("RQS_API_GetDiagInfo: exit status %x error id %x", status, ext_error->error_id));

    return (status);
}

/******************************************************************************
 * Function: RQS_API_Reset
 ******************************************************************************/
/*!
 *
 * \brief           This API is to reset quickset
 *
 * \param[out]      RQS_API_EXTENDED_ERROR *ext_error
 *
 * \return          RQS_API_STATUS
 ******************************************************************************/
RQS_API_STATUS RQS_API_Reset(RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS status = RQS_API_STATUS_INVALID_PARAMETER;

    RQS_DBG(("RQS_API_QSReset: Entry"));

    if(ext_error != NULL)
    {
        status = RQSReset(ext_error);
    }

    RQS_DBG(("RQS_API_QSReset: exit status %x", status));

    return (status);
}

