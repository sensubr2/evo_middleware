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
 *       File Name    : test_sched_booking.c
 *       Author       : ShrinivasK,
 *       Created      : 10/20/2014 02:44:06 PM
 *       Originated   :
 *       Description  :
 *
 **************************************************************************************/
#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>

/* API includes */
#include "apitype.h"
#include "apicagen.h"
#include "apippm.h"
#include "locator.h"

#include "ppm_helper.h"

#include "Basic.h"

static PPM_API_CLIENT_HANDLE f_client_handle = PPM_API_INVALID_HANDLE;
static PPM_API_REQUEST_HANDLE f_response_request_handle = PPM_API_INVALID_HANDLE;

void test_ppm_la_init(void);
void test_ppm_la_terminate(void);

/*---------------------------------------------------------------------------*/
static int init_test_sched_booking_suit(void)
{
    int retVal = 0;
    PPM_Init();
    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("PPM_EMD_SCHED_TEST", &f_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_test_sched_booking_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(f_client_handle))
        retVal = 1;

    return retVal;
}

void test_ppm_la_init(void)
{
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;

    printf("\nHello from PPM\n");

    CU_ASSERT(PPM_API_STATUS_OK != PPM_LocalAgent_Initialise());
}

static PPM_API_STATUS
response_book_reminder_local(PPM_API_REQUEST_HANDLE request_handle,
                                              void *user_tag,
                                              PPM_API_STATUS status,
                                              PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    f_response_request_handle = request_handle;
}

void test_ppm_la_reminder_booking(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[6] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[] = "How I Met Your Mother";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    PPM_HELPER_PARAMS helper_params = {0};

    xloc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    xloc.loc.evt_ref.event_id = 121;
    xloc.loc.evt_ref.service_id = 22;
    xloc.loc.evt_ref.transport_stream_id = 1;
    xloc.loc.evt_ref.original_network_id = 7;

    xloc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, ci));

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    event_name.pString = name;
    event_name.string_len = strlen(name);
    dvb_event_info.event_name = &event_name;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION;
    params[2].params.dvb_event_info = &dvb_event_info;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[3].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[4].params.is_autotune = false;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[5].params.content_identifier = ci;

    helper_params.ppm_params = params;
    helper_params.count = 6;
    helper_params.operation_type = PPM_API_REQUEST_OPERATION_TYPE_ADD;
    helper_params.client_handle = f_client_handle;
    helper_params.response_clbk = response_book_reminder_local;
    helper_params.tag = 1234;

    status = PPM_HELPER_Execute(&helper_params, &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(100);

    CU_ASSERT(f_response_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_la_terminate(void)
{
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;

    printf("\Terminal local agent\n");

    CU_ASSERT(PPM_API_STATUS_OK == PPM_LocalAgent_Terminate());
}

/* Always NULL should be there at the end to findout end of the node */
static CU_TestInfo this_suite_tests[] = {
    {"[PPM : Basic] : test callback registration", test_ppm_la_terminate},
    {"[PPM : Basic] : test reminder boking", test_ppm_la_reminder_booking},
    {"[PPM : Basic] : test callback deregistration", test_ppm_la_terminate},
    NULL
};
CU_SuiteInfo *get_ppm_schedbook_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[PPM_Series_Tests]", init_test_sched_booking_suit, cleanup_test_sched_booking_suit, this_suite_tests };
    return &this_suit_info;
}

