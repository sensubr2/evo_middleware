/******************************************************************************
 *  Copyright (c) 2014  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name : PPM
 *       File Name    : ppm_helper.c
 *       Author       : Shrinivas Kamath M,
 *       Created      : 07/14/2014 02:13:56 PM
 *       Originated   :
 *       Description  : PPM helper to create and execute simple request
 *
 **************************************************************************************/

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

     /* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemitc_api.h"
#include "systemitc_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemalarm.h"

     /* API includes */
#include "apitype.h"

/* API includes */
#include "apippm.h"
#include "ppm_helper.h"

#include "ppm_log.h"

PPM_API_STATUS PPM_HELPER_Execute(
                                PPM_HELPER_PARAMS              *ppm_helper_params,
                                PPM_API_REQUEST_HANDLE         *request_handle)
{
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;
    PPM_API_REQUEST_HANDLE handle = PPM_API_INVALID_HANDLE;
    uint32_t req_indx = 0U;

    PPM_DECLARE_FUNCTION(("PPM_HELPER_Execute"));
    PPM_LOG_FN_ENTRY();

    do {
        /* 01. Create request */
        ppm_status =
            PPM_API_CreateRequest(ppm_helper_params->client_handle,
                                  ppm_helper_params->operation_type, &handle);

        if (PPM_API_STATUS_OK != ppm_status)
        {
            PPM_LOG_INFO(("Error creating ppm request ppm_status = [%d]",
                           ppm_status));
            break;
        }

        if(ppm_helper_params->request_count > 0)
        {
            PPM_LOG_INFO(("Setting parameters for multi requsts===count[%d]",
                ppm_helper_params->request_count));
            for (req_indx = 0; (req_indx < ppm_helper_params->request_count && ppm_status == PPM_API_STATUS_OK); 
                 req_indx++)
            {
                PPM_LOG_INFO(("=====Request idx [%d] and params count[%d]",
                    req_indx, ppm_helper_params->multi_request_params[req_indx].count));
                /* 02. Set params */
                ppm_status =
                    PPM_API_SetParameters(handle, ppm_helper_params->multi_request_params[req_indx].count,
                                          ppm_helper_params->multi_request_params[req_indx].ppm_params);
            }
        }
        else
        {
            /* 02. Set params */
            ppm_status =
                PPM_API_SetParameters(handle, ppm_helper_params->count,
                                      ppm_helper_params->ppm_params);
        }

        if (PPM_API_STATUS_OK != ppm_status)
        {
            PPM_LOG_INFO(("Error setting ppm request params ppm_status = [%d]",
                           ppm_status));
            break;
        }

        if (NULL == ppm_helper_params->tag)
        {
            /* if tag is not provided, use request handle as tag */
            ppm_helper_params->tag = (void *)handle;
        }

        /* 03. Execute request */
        ppm_status =
            PPM_API_ExecuteRequest(handle, ppm_helper_params->tag,
                                   ppm_helper_params->response_clbk);

        if (PPM_API_STATUS_OK != ppm_status)
        {
            PPM_LOG_INFO(("Error executing ppm request ppm_status = [%d]",
                           ppm_status));
            break;
        }

        *request_handle = handle;
    } while( false );

    if (PPM_API_STATUS_OK != ppm_status)
    {
        if (handle != PPM_API_INVALID_HANDLE)
        {
            PPM_API_DestroyRequest(handle);
        }
    }

    PPM_LOG_FN_EXIT(ppm_status);
    return ppm_status;
}

