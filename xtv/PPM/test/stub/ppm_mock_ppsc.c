/*****************************************************************************
 *  Copyright (c) 2013  : CISCO
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Test
 *  File Name           : ppm_mock_ppsc.c
 *  Author              : Dilip Kumar
 *  Originated          :
 *
 *  Description         : PPM PPSC Mock API Interfaces implementation
 *
 ******************************************************************************/

#include <stdint.h>
#include <string.h>

#include "memman.h"
#include "diag_log.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"

#include "ppsc_api.h"

static PPSC_API_REQUEST_TYPE f_ppsc_mock_request_type = PPSC_API_REQUEST_TYPE_START;
static PPSC_API_REQUEST_HANDLE f_ppsc_mock_hdl = 0;

PPSC_API_STATUS PPSC_API_Init()
{
    SYSTEMLOCATOR_Init();
    SYSTEMSTRING_Init();

    return PPSC_API_STATUS_OK;
}

PPSC_API_STATUS PPSC_API_Terminate()
{
    return PPSC_API_STATUS_OK;
}

PPSC_API_STATUS PPSC_API_SetConfigInfo(PPSC_API_CONFIG_INFO *config_info)
{
    return PPSC_API_STATUS_OK;
}

PPSC_API_STATUS PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE request_type,PPSC_API_REQUEST_HANDLE *request_handle)
{
    ++f_ppsc_mock_hdl;

    f_ppsc_mock_request_type = request_type;

    *request_handle = f_ppsc_mock_hdl;

    return PPSC_API_STATUS_OK;
}

PPSC_API_STATUS PPSC_API_SetRequestParameters(PPSC_API_REQUEST_HANDLE request_handle,PPSC_API_REQUEST_PARAMETERS *request_params)
{
    return PPSC_API_STATUS_OK;
}

PPSC_API_STATUS PPSC_API_PerformRequest(PPSC_API_REQUEST_HANDLE request_handle,PPSC_TAG user_tag,
                                         PPSC_API_RESPONSE_LISTENER listener)
{
    PPSC_API_RESPONSE response;
    PPSC_API_CONTENT_IDENTIFIER ppsc_locator;

    printf(" PPSC_API_PerformRequest request_handle 0x%x", request_handle);

    response.request_handle = f_ppsc_mock_hdl;
    response.request_type = f_ppsc_mock_request_type;
    response.user_data = user_tag;
    response.status = PPSC_API_STATUS_OK;
    response.response_info.locator = NULL;

    if(PPSC_API_REQUEST_TYPE_ADD_BOOKING == f_ppsc_mock_request_type)
    {
        ppsc_locator.identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI;
        ppsc_locator.identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;

        (void)SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                        SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                        &(ppsc_locator.identifier.locator));

        printf(" PPSC_API_PerformRequest loc hdl 0x%x", ppsc_locator.identifier.locator);

        (void)SYSTEMLOCATOR_SetStringProperty(ppsc_locator.identifier.locator,
                                              SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                              "dummyuri");

        response.response_info.locator = &ppsc_locator;
    }

    listener(&response);

    return PPSC_API_STATUS_OK;
}

PPSC_API_STATUS PPSC_API_DestroyRequest(PPSC_API_REQUEST_HANDLE request_handle)
{
    f_ppsc_mock_request_type = PPSC_API_REQUEST_TYPE_START;

    return PPSC_API_STATUS_OK;
}


