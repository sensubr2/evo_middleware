/******************************************************************************
*           Copyright (c) 2014       : CVTIPL                                 *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Planner                                     *
*  Task/Module Name    :  Personal planner manager (PPM)                      *
*  File Name           :  ppm_requestor.c                                     *
*  Author              :  Ashwin N                                            *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module provides unified interfaces for planner *
                          management                                          *
*                      :                                                      *
******************************************************************************/
#include <stdint.h>
#include <string.h>
#include <stdbool.h>        /* For bool data type in apippm.h */
    
    /* System common headers */
#include "xtvtypes.h"
#include "ucos.h"
    
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
    
    /* Middleware specific headers includes */
#include "apitype.h"
#include "apisvm.h"
#include "apiinit.h"
#include "api_cmm.h"
#include "locator.h"
    
    /* PPM includes */
#include "apippm.h"
    
    /* AppEngine includes */
#include "appbase.h"
#include "appevent.h"
    
#include "ppm.h"
#include "ppm_requestor.h"
#include "appenglog.h"

#define SESSION_DESTROY_PARAM_SIZE (2)

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)        EPGE_PPM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static void CreateSessionRequestInfo(PPM_REQUEST_INFO *ppm_request_info,
                                     PPM_API_SESSION_CONTROL_DATA *session_control,
                                     PPM_API_SESSION_STOP_OPTION stop_option);
/********************************************************************************/

PPM_STATUS PPM_REQUESTOR_Execute_SessionDestroy(PPM_API_SESSION_STOP_OPTION stop_option)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_REQUEST_INFO ppm_request_info = {0};
    PPM_API_PARAMETER param_array[SESSION_DESTROY_PARAM_SIZE] = {{0}};
    PPM_API_SESSION_CONTROL_DATA session_control = {0};

    EPGE_ENTRY_DBG(("PPM_REQUESTOR_Execute_SessionDestroy"));

    ppm_request_info.no_of_params = SESSION_DESTROY_PARAM_SIZE;
    ppm_request_info.config_params = param_array;

    CreateSessionRequestInfo(&ppm_request_info, &session_control, stop_option);

    ppm_status = PPM_REQUESTOR_Execute(PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                                       &ppm_request_info, &request_handle);

    EPGE_DBG(("PPM_REQUESTOR_Execute_SessionDestroy : ppm_status = [%d]", ppm_status));
    EPGE_EXIT_DBG(("PPM_REQUESTOR_Execute_SessionDestroy"));

    return (ppm_status);
}

PPM_STATUS PPM_REQUESTOR_Execute(_in_ PPM_API_REQUEST_OPERATION_TYPE request_type,
    _in_ PPM_REQUEST_INFO *ppm_request_info, _out_ PPM_API_REQUEST_HANDLE *request_handle)
{
    PPM_STATUS ppm_status = PPM_STATUS_NOT_OK;

    EPGE_ENTRY_DBG(("PPM_REQUESTOR_Execute"));

    do
    {
        if ((NULL == ppm_request_info) || (NULL == request_handle))
        {
            EPGE_ERROR_DBG(("PPM_REQUESTOR_Execute : Invalid params"));
            break;
        }
        if (PPM_STATUS_OK != ENGAPIPPMCreateRequest(request_type, ppm_request_info, request_handle))
        {
            EPGE_ERROR_DBG(("PPM_REQUESTOR_Execute : ENGAPIPPMCreateRequest FAILED"));
            break;
        }
        if (PPM_STATUS_OK != ENGAPIPPMExecuteRequest(*request_handle))
        {
            EPGE_ERROR_DBG(("PPM_REQUESTOR_Execute : ENGAPIPPMExecuteRequest FAILED"));
            break;
        }
        ppm_status = PPM_STATUS_OK;
    }while (0);

    EPGE_DBG(("PPM_REQUESTOR_Execute : ppm_status = [%d]", ppm_status));
    EPGE_EXIT_DBG(("PPM_REQUESTOR_Execute"));

    return (ppm_status);
}

/*************************Static functions********************************/
static void CreateSessionRequestInfo(PPM_REQUEST_INFO *ppm_request_info,
                                     PPM_API_SESSION_CONTROL_DATA *session_control,
                                     PPM_API_SESSION_STOP_OPTION stop_option)
{
    ppm_request_info->config_params[0].item_indx = 0;
    ppm_request_info->config_params[0].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    ppm_request_info->config_params[0].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    
    session_control->operation_type = PPM_API_SESSION_CONTROL_TYPE_DESTROY_ALL_TRANSFER_SESSIONS;
    session_control->data.stop_option = stop_option;
    ppm_request_info->config_params[1].item_indx = 0;
    ppm_request_info->config_params[1].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
    ppm_request_info->config_params[1].params.session_control = session_control;
}

