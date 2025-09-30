/****************************************************
 *  apippm.c
 *  Created on: 07-Jul-2014 3:22:54 PM
 *  Implementation of the Class apippm
 *  Original author: shrinivask
 ****************************************************/

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

#include "type.h"

#include "apippm.h"
#include "ppm_helper.h"

PPM_API_STATUS PPM_Init()
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_Init()
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_Terminate()
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_RegisterClient(const char *client_name,
                                      PPM_API_CLIENT_HANDLE *client_handle)
{
    *client_handle = 0xF00D;
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_UnRegisterClient(PPM_API_CLIENT_HANDLE client_handle)
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_CreateRequest(PPM_API_CLIENT_HANDLE client_handle,
                                     PPM_API_REQUEST_OPERATION_TYPE request_operation_type,
                                     PPM_API_REQUEST_HANDLE * request_handle)
{
    *request_handle = 999;
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_SetParameters(PPM_API_REQUEST_HANDLE request_handle,
                                     uint32_t no_of_params,
                                     PPM_API_PARAMETER * params)
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_ExecuteRequest(PPM_API_REQUEST_HANDLE request_handle,
                                      PPM_API_USER_TAG user_tag,
                                      PPM_API_EXECUTION_RESPONSE_LISTENER exe_listener)
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_DestroyRequest(PPM_API_REQUEST_HANDLE request_handle)
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_API_RegisterNotificationListener(PPM_API_CLIENT_HANDLE client_handle,
                                                    PPM_API_NOTIFICATION_LISTENER ppm_listener)
{
    return PPM_API_STATUS_OK;
}

PPM_API_STATUS PPM_HELPER_Execute(
                                PPM_HELPER_PARAMS              *ppm_helper_params,
                                PPM_API_REQUEST_HANDLE         *request_handle)
{
    PPM_API_RESPONSE_EXTRA_INFO extra_info = {0};

    ppm_helper_params->response_clbk(
            0xEE, ppm_helper_params->tag, PPM_API_REQUEST_STATUS_OK, &extra_info);
    return PPM_API_STATUS_OK;
}
