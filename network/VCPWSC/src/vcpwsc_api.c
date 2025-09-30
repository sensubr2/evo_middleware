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
*  Project Name      :
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_api.c
*  Author            : vasundhara kamat
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

/*Includes*/
/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Intermodule includes */
#include "http_api_async.h"
#include "memman.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"

#include "vcpwsc_init.h"
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_mem.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define VCPWSC_DBG(params) //printf("vcpwsc_api.c %d> ", __LINE__); printf params; printf("\n");

static void GenerateVCPWSCRequestHandle(_out_ ULONG *request_handle);
static VCPWSC_API_STATUS ValidateVcpwscRequestInfo(_in_ VCPWSC_API_REQUEST_INFO *request_info);


/*******************************************************************************
 *  Function Name : VCPWSC_API_SetServerLocation
 *  Description   : To set vcpws server location(url).
 *
 *  Parameters    : [in] vcpwsc server url
 *  Changes       :
 *  Returns       : VCPWSC_API_STATUS
 ******************************************************************************/
VCPWSC_API_STATUS VCPWSC_API_SetServerLocation(_in_ const UBYTE *vcpwsc_server_url)
{
    VCPWSC_API_STATUS ret_status = VCPWSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS     sys_status = SYSTEM_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG pl_msg = {0};
    UBYTE *vcpws_url = NULL;
    ULONG url_length = 0;

    VCPWSC_DBG(("VCPWSC_API_SetServerLocation: Entry"));

    if(NULL == vcpwsc_server_url)
    {
        VCPWSC_DBG(("VCPWSC_API_SetServerLocation: vcpwsc_server_url is NULL"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    url_length = (ULONG)strnlen_s((char*)vcpwsc_server_url, VCPWS_SERVER_NAME_MAX_LEN);
    if(0 >= url_length)
    {
        VCPWSC_DBG(("VCPWSC_API_SetServerLocation: vcpwsc_server_url is empty"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    vcpws_url = (UBYTE*)VCPWSC_MALLOC(url_length+1);/* +1 to hold '\0' termination */
    if(NULL == vcpws_url)
    {
        VCPWSC_DBG(("VCPWSC_API_SetServerLocation: vcpwsc url memory alloc. failed"));
        return VCPWSC_API_STATUS_MEMORY_UNAVAILABLE;
    }

    if(EOK != strcpy_s((char*)vcpws_url,(rsize_t)VCPWS_SERVER_NAME_MAX_LEN,(const char*)vcpwsc_server_url))
    {
        VCPWSC_FREE(vcpws_url);
        VCPWSC_DBG(("VCPWSC_API_SetServerLocation: strcpy_s() failed"));
        return VCPWSC_API_STATUS_NOT_OK;
    }

    pl_msg.event = VCPWSC_EV_SET_SERVER_INFO;
    pl_msg.payload = (void*)vcpws_url;

    sys_status = VCPWSC_PostEvent(&pl_msg);
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        ret_status = VCPWSC_API_STATUS_OK;
    }
    else
    {
        ret_status = VCPWSC_API_STATUS_NOT_OK;
        VCPWSC_DBG(("VCPWSC_API_SetServerLocation: VCPWSC_PostEvent() failed, sys_status: %d", sys_status));
        VCPWSC_FREE(vcpws_url);
    }

    VCPWSC_DBG(("VCPWSC_API_SetServerLocation: ret_status[%d] vcpwsc_server_url[%s]", ret_status, vcpwsc_server_url));

    VCPWSC_DBG(("VCPWSC_API_SetServerLocation: Exit"));

    return ret_status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_API_SendRequest
 *  Description   : To send request to the server.
 *
 *  Parameters    : [in]  request info
 *                  [in]  response callback
 *                  [out] request handle
 *  Changes       :
 *  Returns       : VCPWSC_API_STATUS
 ******************************************************************************/
VCPWSC_API_STATUS VCPWSC_API_SendRequest(_in_  VCPWSC_API_REQUEST_INFO  *request,
                                         _in_  VCPWSC_API_RESPONSE_CB   response_cbk,
                                         _out_ VCPWSC_API_HANDLE        *request_handle)
{
    VCPWSC_API_STATUS            ret_status = VCPWSC_API_STATUS_OK;
    SYSTEM_STATUS                sys_status = SYSTEM_STATUS_NOT_OK;
    PL_VCPWSC_SEND_REQUEST_MSG  *send_request = NULL;
    VCPWSC_API_REQUEST_PARAM    *api_request_param = NULL;
    VCPWSC_REQUEST_INFO         *request_info = NULL;
    PL_VCPWSC_TASK_MSG           pl_msg = {0};
    ULONG                        param_type_mask = 0U;
    ULONG                        param_idx = 0U;

    VCPWSC_DBG(("VCPWSC_API_SendRequest: Entry"));

    if((NULL == request) || (NULL == response_cbk) || (NULL == request_handle))
    {
        VCPWSC_DBG(("VCPWSC_API_SendRequest: request[0x%x] response_cbk[0x%x] request_handle[0x%x]", request, response_cbk, request_handle));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    /* validating request info passed further proceeding */
    if(VCPWSC_API_STATUS_OK != ValidateVcpwscRequestInfo(request))
    {
        VCPWSC_DBG(("VCPWSC_API_SendRequest: invalid request info parameter"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    api_request_param = request->param;

    send_request = (PL_VCPWSC_SEND_REQUEST_MSG *)VCPWSC_MALLOC(sizeof(PL_VCPWSC_SEND_REQUEST_MSG));
    if(NULL == send_request)
    {
        *request_handle = VCPWSC_API_HANDLE_INVALID;
        VCPWSC_DBG(("VCPWSC_API_SendRequest: failed to get memory for send_request. ret_status[%d]", ret_status));
        return VCPWSC_API_STATUS_MEMORY_UNAVAILABLE;
    }

    request_info = (VCPWSC_REQUEST_INFO*)VCPWSC_MALLOC(sizeof(VCPWSC_REQUEST_INFO));
    if(NULL == request_info)
    {
        VCPWSC_FREE(send_request);
        *request_handle = VCPWSC_API_HANDLE_INVALID;
        VCPWSC_DBG(("VCPWSC_API_SendRequest: failed to get memory for request_info. ret_status[%d]", ret_status));
        return VCPWSC_API_STATUS_MEMORY_UNAVAILABLE;
    }

    memset_s((void*)request_info,(rsize_t)sizeof(VCPWSC_REQUEST_INFO),0,(rsize_t)sizeof(VCPWSC_REQUEST_INFO));

    for(param_idx = 0; (param_idx < request->num_params)&&(VCPWSC_API_STATUS_OK == ret_status); param_idx++)
    {
        switch(api_request_param[param_idx].param_type)
        {
            case VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT:
            {
                if(EOK != strcpy_s((char*)request_info->voice_command_text,               \
                                   (rsize_t)VOICE_COMMAND_TEXT_MAX_LEN,                   \
                                   (const char*)api_request_param[param_idx].param_data))
                {
                    VCPWSC_DBG(("VCPWSC_API_SendRequest: strcpy_s() failed."));
                    ret_status = VCPWSC_API_STATUS_NOT_OK;
                }
                param_type_mask |= (1U << VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT);
            }
                break;
            case VCPWSC_API_PARAM_TYPE_API_VERSION_ID:
            {
                request_info->api_version_id = (VCPWSC_API_VERSION_ID)api_request_param[param_idx].param_data;
                param_type_mask |= (1U << VCPWSC_API_PARAM_TYPE_API_VERSION_ID);
            }
                break;
            case VCPWSC_API_PARAM_TYPE_STB_ID:
            {
                request_info->stb_id = (ULONG)api_request_param[param_idx].param_data;
                param_type_mask |= (1U << VCPWSC_API_PARAM_TYPE_STB_ID);
            }
                break;
            case VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID:
            {
                request_info->stb_catalog_id = (ULONG)api_request_param[param_idx].param_data;
                param_type_mask |= (1U << VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID);
            }
                break;
            case VCPWSC_API_PARAM_TYPE_STB_REGION_ID:
            {
                request_info->stb_region_id = (ULONG)api_request_param[param_idx].param_data;
                param_type_mask |= (1U << VCPWSC_API_PARAM_TYPE_STB_REGION_ID);
            }
                break;
            case VCPWSC_API_PARAM_TYPE_LANGUAGE:
            {
                if(EOK != memcpy_s((void*)&request_info->language[0],
                                   (rsize_t)VCPWSC_LANGUAGE_CODE_LEN,
                                   (const void*)api_request_param[param_idx].param_data,
                                   (rsize_t)VCPWSC_LANGUAGE_CODE_LEN))
                {
                    VCPWSC_DBG(("VCPWSC_API_SendRequest: memcpy_s() failed for param type: %d", api_request_param[param_idx].param_type));
                    ret_status = VCPWSC_API_STATUS_NOT_OK;
                }
                param_type_mask |= (1U << VCPWSC_API_PARAM_TYPE_LANGUAGE);
            }
                break;
            case VCPWSC_API_PARAM_TYPE_INVALID:
            default:
            {
                /* added this case just to supress warning */
                VCPWSC_DBG(("VCPWSC_API_SendRequest: request param type invalid"));
                ret_status = VCPWSC_API_STATUS_NOT_OK;
            }
                break;
        }
    }

    if((VCPWSC_API_STATUS_OK == ret_status) && (param_idx == request->num_params) && (0U != param_type_mask))
    {
        GenerateVCPWSCRequestHandle(request_handle);
        send_request->request_handle  = *request_handle;
        send_request->request_info    = request_info;
        send_request->response_clbk   = response_cbk;
        send_request->param_type_mask = param_type_mask;

        VCPWSC_DBG(("VCPWSC_API_SendRequest: api_version_id[%d] stb_id[%lu] stb_catalog_id[%d] stb_region_id[%d] voice_command_text[%s] language[%c%c%c] param_type_mask[%d] request_handle[%d]", \
                     request_info->api_version_id, request_info->stb_id,
                     request_info->stb_catalog_id, request_info->stb_region_id,
                     request_info->voice_command_text, request_info->language[0],
                     request_info->language[1], request_info->language[2],
                     param_type_mask, send_request->request_handle));

        pl_msg.event = VCPWSC_EV_SEND_REQUEST;
        pl_msg.payload = (void*)send_request;

        sys_status = VCPWSC_PostEvent(&pl_msg);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            ret_status = VCPWSC_API_STATUS_OK;
        }
        else
        {
            ret_status = VCPWSC_API_STATUS_NOT_OK;
            VCPWSC_DBG(("VCPWSC_API_SendRequest: VCPWSC_PostEvent() failed, sys_status: %d", sys_status));
        }
    }

    if((VCPWSC_API_STATUS_OK != ret_status) || (param_idx != request->num_params) || (0U == param_type_mask))
    {
        VCPWSC_FREE(request_info);
        VCPWSC_FREE(send_request);
        *request_handle = VCPWSC_API_HANDLE_INVALID;
    }
    VCPWSC_DBG(("VCPWSC_API_SendRequest: ret_status[%d] *request_handle: %d", ret_status, *request_handle));

    VCPWSC_DBG(("VCPWSC_API_SendRequest: Exit"));

    return ret_status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_API_CancelRequest
 *  Description   : To cancel the request which was sent.
 *
 *  Parameters    : [in] request handle
 *  Changes       :
 *  Returns       : VCPWSC_API_STATUS
 ******************************************************************************/
VCPWSC_API_STATUS VCPWSC_API_CancelRequest(_in_ VCPWSC_API_HANDLE request_handle)
{
    VCPWSC_API_STATUS     ret_status = VCPWSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS         sys_status = SYSTEM_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG    pl_msg = {0};

    VCPWSC_DBG(("VCPWSC_API_CancelRequest: Entry"));

    if(VCPWSC_API_HANDLE_INVALID == request_handle)
    {
        VCPWSC_DBG(("VCPWSC_API_CancelRequest: invalid request handle"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    pl_msg.event = VCPWSC_EV_CANCEL_REQUEST;
    pl_msg.payload = (void*)request_handle;

    sys_status = VCPWSC_PostEvent(&pl_msg);
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        ret_status = VCPWSC_API_STATUS_OK;
    }
    else
    {
        VCPWSC_DBG(("VCPWSC_API_CancelRequest: VCPWSC_PostEvent() failed, sys_status: %d", sys_status));
        ret_status = VCPWSC_API_STATUS_NOT_OK;
    }

    VCPWSC_DBG(("VCPWSC_API_CancelRequest: ret_status[%d] request_handle[%d]", ret_status, request_handle));
    VCPWSC_DBG(("VCPWSC_API_CancelRequest: Exit"));

    return ret_status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_API_DestroyRequest
 *  Description   : To destroy the request upon receiving request.
 *
 *  Parameters    : [in] request handle
 *  Changes       :
 *  Returns       : VCPWSC_API_STATUS
 ******************************************************************************/
VCPWSC_API_STATUS VCPWSC_API_DestroyRequest(_in_ VCPWSC_API_HANDLE request_handle)
{
    VCPWSC_API_STATUS ret_status = VCPWSC_API_STATUS_NOT_OK;
    SYSTEM_STATUS     sys_status = SYSTEM_STATUS_NOT_OK;
    PL_VCPWSC_TASK_MSG pl_msg = {0};

    VCPWSC_DBG(("VCPWSC_API_DestroyRequest: Entry"));

    if(VCPWSC_API_HANDLE_INVALID == request_handle)
    {
        VCPWSC_DBG(("VCPWSC_API_DestroyRequest: invalid request handle"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    pl_msg.event = VCPWSC_EV_DESTROY_REQUEST;
    pl_msg.payload = (void*)request_handle;

    sys_status = VCPWSC_PostEvent(&pl_msg);
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        ret_status = VCPWSC_API_STATUS_OK;
    }
    else
    {
        VCPWSC_DBG(("VCPWSC_API_DestroyRequest: VCPWSC_PostEvent() failed, sys_status: %d", sys_status));
        ret_status = VCPWSC_API_STATUS_NOT_OK;
    }

    VCPWSC_DBG(("VCPWSC_API_DestroyRequest: ret_status[%d] request_handle[%d]", ret_status, request_handle));
    VCPWSC_DBG(("VCPWSC_API_DestroyRequest: Exit"));

    return ret_status;
}

/*******************************************************************************
 *  Function Name : GenerateVCPWSCRequestHandle
 *  Description   : This API is to generate unique handle
 *  Parameters    : [out] VCPWSC_API_HANDLE *request_handle - pointer to the request handle of vcpwsc request
 *
 *  Returns       : Nothing
 ******************************************************************************/
static void GenerateVCPWSCRequestHandle(_out_ VCPWSC_API_HANDLE *request_handle)
{
    static ULONG rqst_hndl = VCPWSC_API_HANDLE_INVALID;

    if (VCPWSC_API_HANDLE_INVALID == rqst_hndl)
    {
        rqst_hndl = 1;
    }
    *request_handle = rqst_hndl++;

    VCPWSC_DBG(("GenerateVCPWSCRequestHandle: *request_handle: %d", *request_handle));
}

/*******************************************************************************
 *  Function Name : ValidateVcpwscRequestInfo
 *  Description   : This API is to validate api request info
 *  Parameters    : [in] VCPWSC_API_REQUEST_INFO *request_info
 *
 *  Returns       : VCPWSC_API_STATUS
 ******************************************************************************/
static VCPWSC_API_STATUS ValidateVcpwscRequestInfo(_in_ VCPWSC_API_REQUEST_INFO *request_info)
{
    UBYTE param_idx = 0;
    BOOLEAN is_request_invalid = FALSE;
    UBYTE *language_code = NULL;

    if((NULL == request_info->param) || (0 >= request_info->num_params))
    {
        is_request_invalid = TRUE;
    }

    for(param_idx=0; (param_idx < request_info->num_params)&&(FALSE == is_request_invalid); param_idx++)
    {
        switch(request_info->param[param_idx].param_type)
        {
            case VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT:
            {
                if((NULL == (char*)request_info->param[param_idx].param_data) || \
                   (!strnlen_s((const char*)request_info->param[param_idx].param_data,VOICE_COMMAND_TEXT_MAX_LEN)))
                {
                    is_request_invalid = TRUE;
                    VCPWSC_DBG(("ValidateVcpwscRequestInfo: request param command text is empty"));
                }
            }
                break;
            case VCPWSC_API_PARAM_TYPE_API_VERSION_ID:
            {
                if((VCPWSC_API_VERSION_ID_INVALID >= (VCPWSC_API_VERSION_ID)request_info->param[param_idx].param_data) || \
                   (VCPWSC_API_VERSION_ID_MAX <= (VCPWSC_API_VERSION_ID)request_info->param[param_idx].param_data))
                {
                    is_request_invalid = TRUE;
                    VCPWSC_DBG(("ValidateVcpwscRequestInfo: request param API version id invalid"));
                }
            }
                break;
            case VCPWSC_API_PARAM_TYPE_STB_ID:
            {
                if(0 == (ULONG)request_info->param[param_idx].param_data)/* TBD on invalid STB ID's */
                {
                    is_request_invalid = TRUE;
                    VCPWSC_DBG(("ValidateVcpwscRequestInfo: request param STB id invalid"));
                }
            }
                break;
            case VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID:
            {
                if(0 == (ULONG)request_info->param[param_idx].param_data)/* TBD on invalid catalog ID's */
                {
                    is_request_invalid = TRUE;
                    VCPWSC_DBG(("ValidateVcpwscRequestInfo: request param STB catalog id invalid"));
                }
            }
                break;
            case VCPWSC_API_PARAM_TYPE_STB_REGION_ID:
            {
                /* Region id will not be validated */
                is_request_invalid = FALSE;
            }
                break;
            case VCPWSC_API_PARAM_TYPE_LANGUAGE:
            {
                language_code = (UBYTE*)request_info->param[param_idx].param_data;
                if((NULL == language_code) || ('0' == language_code[0]) || ('0' == language_code[1]) || ('0' == language_code[2]))
                {
                    is_request_invalid = TRUE;
                    VCPWSC_DBG(("ValidateVcpwscRequestInfo: request param language invalid"));
                }
            }
                break;
            case VCPWSC_API_PARAM_TYPE_INVALID:
            default:
            {
                is_request_invalid = TRUE;
                VCPWSC_DBG(("ValidateVcpwscRequestInfo: request param type invalid"));
            }
                break;
        }
    }

    return (((is_request_invalid == FALSE)&&(param_idx == request_info->num_params)) ? VCPWSC_API_STATUS_OK : VCPWSC_API_STATUS_NOT_OK);
}

