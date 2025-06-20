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
 *  File Name           :  rcuconfig.c
 *  Author              :  Devendhiran Subbaiah
 *  Originated          :
 *
 *************************************************************************************/
/* General Includes */
#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"

/* Remote_qset Client interface */
#include "rqs_api.h"

/* Internal includes */
#include "appenglog.h"
#include "appevent.h"
#include "rcuconfig.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_RCUCONFIG_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/***************************Global and static variables ************************/
static RQS_API_RESPONSE_CB  f_rcu_config_handler = NULL;

/***************** local structure and enumaration declaration ****************/

typedef struct _RCU_CONFIG_RESPONSE_PAYLOAD
{
    RQS_API_HANDLE      request_handle;
    RQS_API_RESPONSE    response;
} RCU_CONFIG_RESPONSE_PAYLOAD;

/***************** local static function declaration **************************/
static void RCUConfigResponseCb(_in_ RQS_API_HANDLE     request_handle,
                                _in_ RQS_API_RESPONSE   *response);

/************************** External functions ********************************/
void ENGAPIRCUConfigRegisterResponseHandler(_in_ RQS_API_RESPONSE_CB handler)
{
    EPGE_ENTRY_DBG(("ENGAPIRCUConfigRegisterResponseHandler"));

    EPGE_DBG(("ENGAPIRCUConfigRegisterResponseHandler: handler[%p]", handler));
    f_rcu_config_handler = handler;

    EPGE_EXIT_DBG(("ENGAPIRCUConfigRegisterResponseHandler"));
}

RQS_API_STATUS ENGAPIRCUConfigStart(
                    _in_ RQS_API_START_REQUEST      *request_info,
                    _out_ RQS_API_HANDLE            *request_handle,
                    _out_ RQS_API_EXTENDED_ERROR    *ext_error)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigStart"));

    if ((NULL == request_info) || (NULL == request_handle) || (NULL == ext_error))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigStart: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigStart: device_type[%d] edid_length[%d] "
        "remote_dev_id[%d%d%d%d%d%d%d%d]", request_info->device_type,
        request_info->edid_length,
        request_info->remote_dev_id[0], request_info->remote_dev_id[1],
        request_info->remote_dev_id[2],request_info->remote_dev_id[3],
        request_info->remote_dev_id[4],request_info->remote_dev_id[5],
        request_info->remote_dev_id[6],request_info->remote_dev_id[7]));

    rqs_status = RQS_API_Start(request_info,
                    RCUConfigResponseCb, request_handle, ext_error);
    EPGE_DBG(("ENGAPIRCUConfigStart: RQS_API_Start: rqs_status[%d] "
            "request_handle[%d] error_source[%d] error_id[%d]", rqs_status,
            *request_handle, ext_error->error_source, ext_error->error_id));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigStart"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigStop(
                    _in_ RQS_API_HANDLE          request_handle,
                    _out_ RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigStop"));

    if ((RQS_API_HANDLE_INVALID == request_handle) || (NULL == ext_error))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigStop: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigStop: request_handle[%d]", request_handle));

    rqs_status = RQS_API_Stop(request_handle, ext_error);
    EPGE_DBG(("ENGAPIRCUConfigStop: RQS_API_Stop: status[%d] error_source[%d] "
        "error_id[%d]", rqs_status, ext_error->error_source, ext_error->error_id));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigStop"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigRestore(
                    _in_ RQS_API_HANDLE request_handle,
                    _out_ BOOLEAN       *restore_initiated)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigRestore"));

    if ((RQS_API_HANDLE_INVALID == request_handle) || (NULL == restore_initiated))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigRestore: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigRestore: request_handle[%d]", request_handle));

    rqs_status = RQS_API_DoRestore(request_handle, restore_initiated);
    EPGE_DBG(("ENGAPIRCUConfigRestore: RQS_API_DoRestore: status[%d] "
        "restore_initiated[%d]", rqs_status, *restore_initiated));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigRestore"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigGetDeviceList(
                    _in_ RQS_API_HANDLE                 request_handle,
                    _in_ RQS_API_DEVICE_LIST_REQUEST    *req_info,
                    _out_ RQS_API_DEVICE_LIST_RESPONSE  *device_list)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigGetDeviceList"));

    if ((RQS_API_HANDLE_INVALID == request_handle) || (NULL == req_info)
            || (NULL == device_list))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigGetDeviceList: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigGetDeviceList: request_handle[%d] offset[%d] "
        "count[%d]", request_handle, req_info->offset, req_info->count));

    rqs_status = RQS_API_GetDeviceList(request_handle, req_info, device_list);
    EPGE_DBG(("ENGAPIRCUConfigGetDeviceList: RQS_API_GetDeviceList: status[%d] "
        "num_device_available[%d]", rqs_status, device_list->count));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigGetDeviceList"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigSelectDevice(
                    _in_ RQS_API_HANDLE         request_handle,
                    _in_ RQS_API_DEVICE_INFO    *device_info)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigSelectDevice"));

    if ((RQS_API_HANDLE_INVALID == request_handle) || (NULL == device_info))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigSelectDevice: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigSelectDevice: request_handle[%d] device_type[%d] "
        "identifier[%d] name[%s]", request_handle, device_info->device_type,
        device_info->identifier, device_info->name));

    rqs_status = RQS_API_SelectDevice(request_handle, device_info);
    EPGE_DBG(("ENGAPIRCUConfigSelectDevice: RQS_API_SelectDevice: status[%d]",
            rqs_status));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigSelectDevice"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigPrepareBrandList(
                    _in_ RQS_API_HANDLE                         request_handle,
                    _in_ RQS_API_PREPARE_BRAND_LIST             *req_info,
                    _out_ RQS_API_PREPARE_BRAND_LIST_RESPONSE   *response)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigPrepareBrandList"));

    if ((RQS_API_HANDLE_INVALID == request_handle) || (NULL == req_info)
            || (NULL == response))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigPrepareBrandList: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigPrepareBrandList: request_handle[%d] "
        "brand_list_type[%d] filter_str[%s]", request_handle,
        req_info->brand_list_type, req_info->filter_str));

    rqs_status = RQS_API_PrepareBrandList(request_handle, req_info, response);
    EPGE_DBG(("ENGAPIRCUConfigPrepareBrandList: RQS_API_PrepareBrandList: "
        "status[%d] num_brand_available[%d]", rqs_status, response->count));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigPrepareBrandList"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigGetBrandList(
                    _in_ RQS_API_HANDLE                 request_handle,
                    _in_ RQS_API_BRAND_LIST_REQUEST     *req_info,
                    _out_ RQS_API_BRAND_LIST_RESPONSE   *brand_list)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigGetBrandList"));

    if ((RQS_API_HANDLE_INVALID == request_handle) || (NULL == req_info)
            || (NULL == brand_list))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigGetBrandList: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigGetBrandList: request_handle[%d] "
        "brand_list_type[%d] offset[%d] count[%d]", request_handle,
        req_info->brand_list_type, req_info->offset, req_info->count));

    rqs_status = RQS_API_GetBrandList(request_handle, req_info, brand_list);
    EPGE_DBG(("ENGAPIRCUConfigGetBrandList: RQS_API_GetBrandList: status[%d] "
        "num_brand_available[%d]", rqs_status, brand_list->count));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigGetBrandList"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigSelectBrand(
                    _in_ RQS_API_HANDLE          request_handle,
                    _in_ RQS_API_BRAND_LIST_TYPE brand_list_type,
                    _in_ RQS_API_BRAND_INFO      *brand_info)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigSelectBrand"));

    if ((RQS_API_HANDLE_INVALID == request_handle) || (NULL == brand_info))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigSelectBrand: null input param"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigSelectBrand: request_handle[%d] brand_list_type[%d] "
        "identifier[%d] name[%s]", request_handle, brand_list_type,
        brand_info->identifier, brand_info->name));

    rqs_status = RQS_API_SelectBrand(request_handle, brand_list_type, brand_info);
    EPGE_DBG(("ENGAPIRCUConfigSelectBrand: RQS_API_SelectBrand: status[%d]",
            rqs_status));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigSelectBrand"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigConfirmWakeup(_in_ RQS_API_HANDLE request_handle)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigConfirmWakeup"));

    if (RQS_API_HANDLE_INVALID == request_handle)
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigConfirmWakeup: invalid handle"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigConfirmWakeup: request_handle[%d]", request_handle));

    rqs_status = RQS_API_ConfirmWakeup(request_handle);
    EPGE_DBG(("ENGAPIRCUConfigConfirmWakeup: RQS_API_ConfirmWakeup: status[%d]",
            rqs_status));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigConfirmWakeup"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigUpdateValidationResult(
                    _in_ RQS_API_HANDLE             request_handle,
                    _in_ RQS_API_VALIDATION_RESULT  result)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIRCUConfigUpdateValidationResult"));

    if (RQS_API_HANDLE_INVALID == request_handle)
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigUpdateValidationResult: invalid handle"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPIRCUConfigUpdateValidationResult: request_handle[%d]",
        request_handle));

    rqs_status = RQS_API_UpdateValidationResult(request_handle, result);
    EPGE_DBG(("ENGAPIRCUConfigUpdateValidationResult: "
        "RQS_API_UpdateValidationResult: status[%d]", rqs_status));

    EPGE_EXIT_DBG(("ENGAPIRCUConfigUpdateValidationResult"));
    return rqs_status;
}

/****************Functions Internal To AppEngine ******************************/
STATUS RCUCONFIG_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    RCU_CONFIG_RESPONSE_PAYLOAD *response_payload = NULL;

    EPGE_DBG(("RCUCONFIG_EventHandler: event[%d] payload[%p]", event, payload));

    if (NULL == payload)
    {
        EPGE_ERROR_DBG(("RCUCONFIG_EventHandler: NULL payload received"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }

    switch (event)
    {
        case AP_EV_MISC_RCU_CONFIG_RESPONSE_CB:
        {
            if (NULL != f_rcu_config_handler)
            {
                response_payload = (RCU_CONFIG_RESPONSE_PAYLOAD *)payload;

                f_rcu_config_handler(response_payload->request_handle,
                        &response_payload->response);
                EPGE_DBG(("RCUCONFIG_EventHandler: Notified"));
            }
        }
            break;

        default:
        {
            EPGE_ERROR_DBG(("RCUCONFIG_EventHandler: event[%d] not handled", event));
        }
            break;
    }
    return OK;
}

static void RCUConfigResponseCb(_in_ RQS_API_HANDLE     request_handle,
                                _in_ RQS_API_RESPONSE   *response)
{
    RCU_CONFIG_RESPONSE_PAYLOAD payload = {0};

    if (NULL == response)
    {
        EPGE_ERROR_DBG(("RCUConfigResponseCb: NULL response"));
        return;
    }

    EPGE_DBG(("RCUConfigResponseCb: request_handle[%d] event[%d]",
        request_handle, response->event));

    payload.request_handle = request_handle;
    payload.response = *response;

    if (OK != APISendSelfEvent(AP_EV_MISC_RCU_CONFIG_RESPONSE_CB,
                &payload, sizeof(RCU_CONFIG_RESPONSE_PAYLOAD)))
    {
        EPGE_ERROR_DBG(("RCUConfigResponseCb: failed to self-post response event"));
    }
}

RQS_API_STATUS ENGAPIRCUConfigGetVendorInfo(
                    _in_ UBYTE                   *vendor_info,
                    _out_ RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;
    EPGE_ENTRY_DBG(("ENGAPIRCUConfigGetVendorInfo"));
    if (NULL == vendor_info || (NULL == ext_error))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigGetVendorInfo: invalid handle"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }
    rqs_status = RQS_API_GetVendorInfo(vendor_info, ext_error);
    EPGE_DBG(("ENGAPIRCUConfigGetVendorInfo: RQS_API_GetVendorInfo: status[%d]",
            rqs_status));
    EPGE_DBG(("ENGAPIRCUConfigGetVendorInfo: vendor_info[%s]", vendor_info));
    EPGE_EXIT_DBG(("ENGAPIRCUConfigGetVendorInfo"));
    return rqs_status;
}
RQS_API_STATUS ENGAPIRCUConfigTriggerDiagInfoFetch(
                    _in_ UBYTE                   *remote_dev_id,
                    _out_ RQS_API_EXTENDED_ERROR *ext_error)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;
    EPGE_ENTRY_DBG(("ENGAPIRCUConfigTriggerDiagInfoFetch"));
    if (NULL == remote_dev_id || (NULL == ext_error))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigTriggerDiagInfoFetch: invalid remote id"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }
    rqs_status = RQS_API_TriggerDiagInfoFetch(remote_dev_id, ext_error);
    EPGE_DBG(("ENGAPIRCUConfigTriggerDiagInfoFetch: RQS_API_TriggerDiagInfoFetch: status[%d]",
            rqs_status));
    EPGE_EXIT_DBG(("ENGAPIRCUConfigTriggerDiagInfoFetch"));
    return rqs_status;
}
RQS_API_STATUS ENGAPIRCUConfigGetDiagInfo(
                    _in_ UBYTE                      *remote_dev_id,
                    _in_ RQS_API_DIAG_INFO          *diag_info,
                    _out_ RQS_API_EXTENDED_ERROR    *ext_error)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;
    EPGE_ENTRY_DBG(("ENGAPIRCUConfigGetDiagInfo"));
    if (NULL == remote_dev_id || NULL == diag_info || (NULL == ext_error))
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigGetDiagInfo: invalid diag_info"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }
    rqs_status = RQS_API_GetDiagInfo(remote_dev_id, diag_info, ext_error);
    EPGE_DBG(("ENGAPIRCUConfigGetDiagInfo: RQS_API_GetDiagInfo: status[%d]",
            rqs_status));
    EPGE_DBG(("ENGAPIRCUConfigGetDiagInfo: diag_info->amp_codeset[%s] 
                diag_info->amp_codeset[%s] diag_info->amp_codeset[%s]",
                diag_info->amp_codeset, diag_info->tv_codeset, diag_info->vol_lock_info));
    EPGE_EXIT_DBG(("ENGAPIRCUConfigGetDiagInfo"));
    return rqs_status;
}

RQS_API_STATUS ENGAPIRCUConfigReset(
                    _out_ RQS_API_EXTENDED_ERROR    *ext_error)
{
    RQS_API_STATUS  rqs_status = RQS_API_STATUS_NOT_OK;
    EPGE_ENTRY_DBG(("ENGAPIRCUConfigReset"));
    if (NULL == ext_error)
    {
        EPGE_ERROR_DBG(("ENGAPIRCUConfigReset: invalid ext_error"));
        return RQS_API_STATUS_INVALID_PARAMETER;
    }
    rqs_status = RQS_API_Reset(ext_error);
    EPGE_DBG(("ENGAPIRCUConfigReset: RQS_API_GetDiagInfo: status[%d]",
            rqs_status));
    EPGE_EXIT_DBG(("ENGAPIRCUConfigReset"));
    return rqs_status;
}

