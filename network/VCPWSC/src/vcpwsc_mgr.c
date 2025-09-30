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
*  Task/Module Name  : vcpwsc(voice command parsing web server client)
*  File Name         : vcpwsc_mgr.c
*  Author            : Vasundhara Kamat
*  Originated        :
*
*  Description       : Defines all the vcpwsc mgr interfaces
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

/* General includes */
#include "type.h"

/* CiscoSafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include <safe_lib.h>
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

/* Intermodule includes */
#include "memman.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemitc_api.h"
#include "http_api_async.h"

/* Intramodule includes */
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_http.h"
#include "vcpwsc_cfg.h"
#include "vcpwsc_mem.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define VCPWSC_DBG(params) //printf("vcpwsc_mgr.c %d> ", __LINE__); printf params; printf("\n");

/*Defines*/
#define VCPWSC_API_VERSION_1_0    "v1"
#define VCPWSC_API_VERSION_2_0    "v2"

/*VCPWS server address */
static UBYTE f_vcpws_server_address[VCPWS_SERVER_NAME_MAX_LEN];

/*VCPWS server info*/
VCPWSC_SERVER_INFO g_vcpwsc_server_address_info = {f_vcpws_server_address,0};


/* static defines and declarations */
/* VCPWSC Session object pool */
static VCPWSC_SESSION f_vcpwsc_session_list[VCPWSC_MAX_NUM_REQUESTS];

static VCPWSC_API_STATUS GetFreeVcpwscSession(_out_ VCPWSC_SESSION **vcpwsc_session);

BOOLEAN VCPWSC_IsVcpwsServerAddressSet(void)
{
    BOOLEAN server_addr_set = FALSE;

    server_addr_set = strnlen_s((const char*)f_vcpws_server_address,(size_t)VCPWS_SERVER_NAME_MAX_LEN) ? TRUE:FALSE;

    return server_addr_set;
}

UBYTE* VCPWSC_GetServerUrl(void)
{
    return f_vcpws_server_address;
}


UBYTE* VCPWSC_GetApiVersionString(_in_ VCPWSC_API_VERSION_ID api_version_id)
{
    UBYTE *api_version = NULL;

    switch(api_version_id)
    {
        case VCPWSC_API_VERSION_ID_1_0:
            {
                api_version = (UBYTE*)VCPWSC_API_VERSION_1_0;
                break;
            }

        case VCPWSC_API_VERSION_ID_2_0:
            {
                api_version = (UBYTE*)VCPWSC_API_VERSION_2_0;
                break;
            }
        default:
            break;
    }
    return api_version;
}

static VCPWSC_API_STATUS GetFreeVcpwscSession(_out_ VCPWSC_SESSION **vcpwsc_session)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    UBYTE obj_list_indx = 0;

    if(NULL != vcpwsc_session)
    {
        for (obj_list_indx = 0; obj_list_indx < VCPWSC_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if(FALSE == f_vcpwsc_session_list[obj_list_indx].in_use)
            {
                f_vcpwsc_session_list[obj_list_indx].in_use = TRUE;
                *vcpwsc_session = &f_vcpwsc_session_list[obj_list_indx];
                status = VCPWSC_API_STATUS_OK;
                break;
            }
        }
    }
    else
    {
        status = VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    VCPWSC_DBG(("GetFreeVcpwscSession: status: %d session: 0x%x", status, *vcpwsc_session));

    return status;
}

void VCPWSC_SessionInit(void)
{
    UBYTE obj_list_indx = 0;

    VCPWSC_DBG(("VCPWSC_SessionInit: Entry"));

    for (obj_list_indx = 0; obj_list_indx < VCPWSC_MAX_NUM_REQUESTS; obj_list_indx++)
    {
        if(EOK != memset_s((VCPWSC_REQUEST_INFO*)&f_vcpwsc_session_list[obj_list_indx].request_info, \
                           (rsize_t)sizeof(VCPWSC_REQUEST_INFO),0,(rsize_t)sizeof(VCPWSC_REQUEST_INFO)))
        {
            VCPWSC_DBG(("VCPWSC_SessionInit: memset_s() failed"));
        }
        f_vcpwsc_session_list[obj_list_indx].request_handle = VCPWSC_API_HANDLE_INVALID;
        f_vcpwsc_session_list[obj_list_indx].in_use = FALSE;
        f_vcpwsc_session_list[obj_list_indx].http_handle = VCPWSC_SESSION_INVALID_HANDLE;
        f_vcpwsc_session_list[obj_list_indx].http_header_list = NULL;
        f_vcpwsc_session_list[obj_list_indx].response_cb = NULL;
        f_vcpwsc_session_list[obj_list_indx].cancel_requested = FALSE;
    }
    VCPWSC_DBG(("VCPWSC_SessionInit: Exit"));
}


VCPWSC_API_STATUS VCPWSC_SessionGetObjByReqHandle(_in_ VCPWSC_API_HANDLE request_handle, _out_ VCPWSC_SESSION **session_obj)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    UBYTE obj_list_indx = 0;

    VCPWSC_DBG(("VCPWSC_SessionGetObjByReqHandle: Entry"));

    if(NULL != session_obj)
    {
        for (obj_list_indx = 0; obj_list_indx < VCPWSC_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if ((TRUE == f_vcpwsc_session_list[obj_list_indx].in_use) && (f_vcpwsc_session_list[obj_list_indx].request_handle == request_handle))
            {
                *session_obj = &f_vcpwsc_session_list[obj_list_indx];
                VCPWSC_DBG(( "VCPWSC_SessionGetObjByReqHandle: Got Session Obj request_handle[%d]",request_handle));
                status  = VCPWSC_API_STATUS_OK;
                break;
            }
        }
    }

    VCPWSC_DBG(( "VCPWSC_SessionGetObjByReqHandle: status[%d] request_handle[%d]",status,request_handle));
    VCPWSC_DBG(("VCPWSC_SessionGetObjByReqHandle: Exit"));

    return status;
}

VCPWSC_API_STATUS VCPWSC_SessionGetObjByHttpHandle(_in_ HTTP_API_Handle_t *http_handle, _out_ VCPWSC_SESSION **session_obj)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    UBYTE obj_list_indx = 0;

    VCPWSC_DBG(("VCPWSC_SessionGetObjByHttpHandle: Entry"));

    if( NULL != session_obj )
    {
        for (obj_list_indx = 0; obj_list_indx < VCPWSC_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if ((TRUE == f_vcpwsc_session_list[obj_list_indx].in_use) && (f_vcpwsc_session_list[obj_list_indx].http_handle == http_handle))
            {
                *session_obj = &f_vcpwsc_session_list[obj_list_indx];
                VCPWSC_DBG(( "VCPWSC_SessionGetObjByHttpHandle: Got Session Obj http_handle[0x%x]", http_handle));
                status  = VCPWSC_API_STATUS_OK;
                break;
            }
        }
    }

    VCPWSC_DBG(("VCPWSC_SessionGetObjByHttpHandle: status[%d] http_handle[%d]", status,http_handle));
    VCPWSC_DBG(("VCPWSC_SessionGetObjByHttpHandle: Exit"));

    return status;
}

void VCPWSC_SessionReleaseObj(_in_ VCPWSC_SESSION *session_obj)
{
    UBYTE obj_list_indx = 0;

    VCPWSC_DBG(("VCPWSC_SessionReleaseObj: Entry"));

    if(NULL != session_obj)
    {
        for (obj_list_indx = 0; obj_list_indx < VCPWSC_MAX_NUM_REQUESTS; obj_list_indx++)
        {
            if (session_obj->request_handle == f_vcpwsc_session_list[obj_list_indx].request_handle)
            {
                VCPWSC_DBG(("VCPWSC_SessionReleaseObj:VCPWSC session Released req handle [%ld]",session_obj->request_handle));
                session_obj->request_handle = VCPWSC_API_HANDLE_INVALID;
                session_obj->in_use = FALSE;
                session_obj->http_handle = VCPWSC_SESSION_INVALID_HANDLE;
                session_obj->http_header_list = NULL;
                session_obj->response_cb = NULL;
                session_obj->cancel_requested = FALSE;
                if(EOK != memset_s((VCPWSC_REQUEST_INFO*)&session_obj->request_info,(rsize_t)sizeof(VCPWSC_REQUEST_INFO),0,(rsize_t)sizeof(VCPWSC_REQUEST_INFO)))
                {
                    VCPWSC_DBG(("VCPWSC_SessionReleaseObj: memset_s() failed"));
                }
                VCPWSC_DBG(("VCPWSC_SessionReleaseObj: released session_obj: 0x%x", session_obj));
                break;
            }
        }
    }

    VCPWSC_DBG(("VCPWSC_SessionReleaseObj: Exit"));
}

VCPWSC_API_STATUS VCPWSC_SetServerInfo(_in_ PL_VCPWSC_TASK_MSG *msg)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_OK;
    VCPWSC_SERVER_INFO *vcpwsc_server_info = &g_vcpwsc_server_address_info;
    UBYTE *vcpws_server_location = NULL;
    LONG indicator = 0;
    errno_t safec_err = EINVAL;

    VCPWSC_DBG(("VCPWSC_SetServerInfo: Entry"));

    if((NULL == msg) || (NULL == msg->payload))
    {
        VCPWSC_DBG(("VCPWSC_SetServerInfo: invalid msg"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    vcpws_server_location = (UBYTE*)msg->payload;

    safec_err = strcmp_s((const char*)vcpws_server_location,
                        (rsize_t)VCPWS_SERVER_NAME_MAX_LEN,
                        (const char*)vcpwsc_server_info->server_address,
                        (int*)&indicator);
    if(EOK != safec_err)
    {
        VCPWSC_DBG(("VCPWSC_SetServerInfo: strcmp_s() failed, safec_err: %d", safec_err));
        status = VCPWSC_API_STATUS_NOT_OK;
    }

    if((EOK == safec_err) && (0 != indicator))
    {
        /* VCPWS server address/properties is changed */
        snprintf((char*)vcpwsc_server_info->server_address,VCPWS_SERVER_NAME_MAX_LEN,
                 (char*)vcpws_server_location);
        /* configuring timeout from config. file */
        vcpwsc_server_info->timeout = (UBYTE)g_vcpwsc_configurations.request_timeout;

        VCPWSC_DBG(("VCPWSC_SetServerInfo: vcpwsc_server_address is changed to : %s", vcpwsc_server_info->server_address));
    }
    VCPWSC_FREE(vcpws_server_location);

    VCPWSC_DBG(("VCPWSC_SetServerInfo: status: %d", status));
    VCPWSC_DBG(("VCPWSC_SetServerInfo: Exit"));

    return status;
}

VCPWSC_API_STATUS VCPWSC_SendRequest(_in_ PL_VCPWSC_TASK_MSG *msg)
{
    VCPWSC_API_STATUS           status = VCPWSC_API_STATUS_NOT_OK;
    PL_VCPWSC_SEND_REQUEST_MSG *pl_send_request = NULL;
    VCPWSC_REQUEST_INFO        *request_info = NULL;
    VCPWSC_SESSION             *vcpwsc_session = NULL;
    ULONG                       param_type_mask = 0;

    VCPWSC_DBG(("VCPWSC_SendRequest: Entry"));

    if((NULL == msg) || (NULL == msg->payload))
    {
        VCPWSC_DBG(("VCPWSC_SendRequest: invalid msg"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    pl_send_request = (PL_VCPWSC_SEND_REQUEST_MSG*)msg->payload;
    request_info = (VCPWSC_REQUEST_INFO*)pl_send_request->request_info;

    status = GetFreeVcpwscSession(&vcpwsc_session);
    if(VCPWSC_API_STATUS_OK != status)
    {
        VCPWSC_DBG(("VCPWSC_SendRequest: GetFreeVcpwscSession() Failed"));
        return VCPWSC_API_STATUS_NOT_OK;
    }

    /* appengine/client may not pass api version id and its VCPWSC's reponsibility to use default if not passed */
    vcpwsc_session->request_info.api_version_id = (VCPWSC_API_VERSION_ID)g_vcpwsc_configurations.api_version_id;

    vcpwsc_session->request_handle = pl_send_request->request_handle;
    vcpwsc_session->response_cb = pl_send_request->response_clbk;

    param_type_mask = pl_send_request->param_type_mask;

    /* overriding config. file api version id value, when appengine/client started providing it */
    if(param_type_mask & (1U << VCPWSC_API_PARAM_TYPE_API_VERSION_ID))
    {
        vcpwsc_session->request_info.api_version_id = request_info->api_version_id;
    }

    if(param_type_mask & (1U << VCPWSC_API_PARAM_TYPE_STB_ID))
    {
        vcpwsc_session->request_info.stb_id = request_info->stb_id;
    }

    if(param_type_mask & (1U << VCPWSC_API_PARAM_TYPE_STB_CATALOG_ID))
    {
        vcpwsc_session->request_info.stb_catalog_id = request_info->stb_catalog_id;
    }

    if(param_type_mask & (1U << VCPWSC_API_PARAM_TYPE_STB_REGION_ID))
    {
        vcpwsc_session->request_info.stb_region_id  = request_info->stb_region_id;
    }

    if(param_type_mask & (1U << VCPWSC_API_PARAM_TYPE_LANGUAGE))
    {
        if(EOK != memcpy_s((void*)vcpwsc_session->request_info.language,
                           (rsize_t)VCPWSC_LANGUAGE_CODE_LEN,
                           (const void*)request_info->language,
                           (rsize_t)VCPWSC_LANGUAGE_CODE_LEN))
        {
            VCPWSC_DBG(("VCPWSC_SendRequest: memcpy_s() failed"));
            status = VCPWSC_API_STATUS_NOT_OK;
        }
    }

    if((VCPWSC_API_STATUS_OK == status)&&(param_type_mask & (1U << VCPWSC_API_PARAM_TYPE_VOICE_COMMAND_TEXT)))
    {
        if(EOK != strcpy_s((char*)vcpwsc_session->request_info.voice_command_text,(rsize_t)VOICE_COMMAND_TEXT_MAX_LEN,(const char*)request_info->voice_command_text))
        {
            VCPWSC_DBG(("VCPWSC_SendRequest: strcpy_s() failed"));
            status = VCPWSC_API_STATUS_NOT_OK;
        }
    }

    VCPWSC_DBG(("VCPWSC_SendRequest: api_version_id[%d] stb_id[%lu] stb_catalog_id[%u] stb_region_id[%u] voice_command_text[%s] language[%s] param_type_mask[0x%x] request_handle[%d]", \
                 vcpwsc_session->request_info.api_version_id, vcpwsc_session->request_info.stb_id,
                 vcpwsc_session->request_info.stb_catalog_id, vcpwsc_session->request_info.stb_region_id,
                 vcpwsc_session->request_info.voice_command_text,
                 vcpwsc_session->request_info.language, param_type_mask, pl_send_request->request_handle));

    if(VCPWSC_API_STATUS_OK == status)
    {
        status = VCPWSC_SendHTTPRequest(vcpwsc_session->request_handle);
    }

    VCPWSC_FREE(pl_send_request->request_info);
    VCPWSC_FREE(pl_send_request);

    VCPWSC_DBG(("VCPWSC_SendRequest: status: %d", status));
    VCPWSC_DBG(("VCPWSC_SendRequest: Exit"));

    return status;
}

VCPWSC_API_STATUS VCPWSC_CancelRequest(_in_ PL_VCPWSC_TASK_MSG *msg)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_HANDLE_INVALID;
    VCPWSC_SESSION *vcpwsc_sesion = NULL;

    VCPWSC_DBG(("VCPWSC_CancelRequest: Entry"));

    if(NULL == msg)
    {
        VCPWSC_DBG(("VCPWSC_SendRequest: invalid msg"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    request_handle = (VCPWSC_API_HANDLE)msg->payload;

    if(VCPWSC_API_STATUS_OK != VCPWSC_SessionGetObjByReqHandle(request_handle, &vcpwsc_sesion))
    {
        VCPWSC_DBG(("VCPWSC_CancelRequest: Invalid input request_handle[%x] ", request_handle));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    vcpwsc_sesion->cancel_requested = TRUE;

    status = VCPWSC_CancelHTTPRequest(vcpwsc_sesion->http_handle);

    VCPWSC_DBG(("VCPWSC_CancelRequest: status[%d]", status));
    VCPWSC_DBG(("VCPWSC_CancelRequest: Exit"));

    return status;
}

VCPWSC_API_STATUS VCPWSC_DestroyRequest(_in_ PL_VCPWSC_TASK_MSG *msg)
{
    VCPWSC_API_STATUS status = VCPWSC_API_STATUS_NOT_OK;
    VCPWSC_API_HANDLE request_handle = VCPWSC_API_HANDLE_INVALID;
    VCPWSC_SESSION *vcpwsc_sesion = NULL;

    VCPWSC_DBG(("VCPWSC_DestroyRequest: Entry"));

    if(NULL == msg)
    {
        VCPWSC_DBG(("VCPWSC_SendRequest: invalid msg"));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }

    request_handle = (VCPWSC_API_HANDLE)msg->payload;

    status = VCPWSC_SessionGetObjByReqHandle(request_handle, &vcpwsc_sesion);
    if(VCPWSC_API_STATUS_OK != status)
    {
        VCPWSC_DBG(("VCPWSC_DestroyRequest: Invalid input request_handle[%x] ", request_handle));
        return VCPWSC_API_STATUS_INVALID_PARAMETER;
    }
    status = VCPWSC_DestroyHTTPRequest(vcpwsc_sesion->http_handle);
    VCPWSC_SessionReleaseObj(vcpwsc_sesion);

    VCPWSC_DBG(("VCPWSC_DestroyRequest: status[%d]", status));
    VCPWSC_DBG(("VCPWSC_DestroyRequest: Exit"));

    return status;
}

#ifdef GCC_X86_BUILD

void VCPWSC_SetSessionStatusByReqReqHandle(_in_ VCPWSC_API_HANDLE request_handle , _in_ BOOLEAN session_status)
{
    USHORT i;
    for(i = 0; i < VCPWSC_MAX_NUM_REQUESTS; i++)
    {
        if((f_vcpwsc_session_list[i].request_handle == request_handle))
        {
            f_vcpwsc_session_list[i].in_use = session_status;
        }
    }
}

#endif



