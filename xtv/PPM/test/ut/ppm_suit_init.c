/*
 * =====================================================================================
 *
 *       Filename:  ppm_suit_init.c
 *
 *    Description:
 *
 *        Version:  1.0
 *        Created:  02/08/2013 05:47:54 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  Shrinivas Kamath M
 *   Organization:  NDS
 *
 * =====================================================================================
 */

#include <stdio.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
#include "urcm.h"
#endif
/* General includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "Basic.h"

/* API includes */
#include "apippm.h"

/*  API includes */
#include "apitype.h"
#include "locator.h"
#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_event.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_task.h"
#include "ppm_util.h"
#include "ppm_param.h"
#include "ppm_agents.h"

#define VALIDATE_INVALID_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE == (hndl))

#define VALIDATE_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE != (hndl))

extern LPS_XTVNotificationFun xtvCb;
extern LPS_NotifyLPSEventFun lpsCb;

#if EPGE_MAX_LOCATOR_URI_LENGTH < 70
#define EPGE_MAX_LOCATOR_URI_LENGTH 96
#endif

#ifdef ENABLE_NPVR_SUPPORT

static uint8_t f_ppm_test_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

PPM_API_REQUEST_HANDLE g_execution_response_BookForReminder_nPVR_request_handle =
    PPM_API_INVALID_HANDLE;

PPM_API_REQUEST_HANDLE g_execution_response_update_nPVR_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_BookForReminder_nPVR_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info);
#endif /* ENABLE_NPVR_SUPPORT */

static PPM_API_CLIENT_HANDLE g_client_handle = PPM_API_INVALID_HANDLE;

/*---------------------------------------------------------------------------*/
int init_ppm_init_test_suite(void)
{
    /* presently do nothing */
    printf("\ninit_ppm_init_test_suite\n");
    return 0;
}

/*---------------------------------------------------------------------------*/
int clean_ppm_init_test_suite(void)
{
    /* presently do nothing */
    printf("\nclean_ppm_init_test_suite\n");
    PPM_API_UnRegisterClient(g_client_handle);
    return 0;
}

/*---------------------------------------------------------------------------*/
void test_ppm_init(void)
{
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;

    printf("\nHello from PPM\n");

    CU_ASSERT(PPM_API_STATUS_OK == PPM_Init());
}

/*---------------------------------------------------------------------------*/
void test_PPM_LocalAgentTerminate(void)
{
    PPM_INT_STATUS status = PPM_INT_STATUS_NOT_OK;

    printf("\nHello World..\n");
    status = PPM_LocalAgent_Terminate();

    CU_ASSERT(NULL == xtvCb);
    CU_ASSERT(NULL == lpsCb);
    CU_ASSERT(PPM_INT_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_register_agent_functions_failure_cases(void)
{
    PPM_INT_STATUS status = PPM_INT_STATUS_NOT_OK;

    status = PPM_Agent_RegisterBaseInterfaces(PPM_AGENT_LOCAL_MASK - 1, NULL);
    CU_ASSERT(PPM_INT_STATUS_INVALID_PARAMETER == status);

    status = PPM_Agent_RegisterBaseInterfaces(PPM_AGENT_MRDVR_MASK + 1, NULL);
    CU_ASSERT(PPM_INT_STATUS_INVALID_PARAMETER == status);

    status =
        PPM_Agent_RegisterBaseInterfaces(PPM_AGENT_LOCAL_MASK, NULL);
    CU_ASSERT(PPM_INT_STATUS_INVALID_PARAMETER == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_client_registration(void)
{
    PPM_API_CLIENT_HANDLE client_handle = PPM_API_INVALID_HANDLE;
    PPM_API_CLIENT_HANDLE temp_client_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;

    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER ==
              PPM_API_RegisterClient("PPM_TEST_SUIT", NULL));
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER ==
              PPM_API_RegisterClient(NULL, &client_handle));

    ppm_status = PPM_API_RegisterClient("PPM_TEST_SUIT", &client_handle);
    CU_ASSERT(PPM_API_STATUS_OK == ppm_status);
    CU_ASSERT(PPM_API_INVALID_HANDLE != client_handle);
    g_client_handle = client_handle;

    /* TODO : refactor below test cases, new test func should be better */

    /* try to initialize with same client name       */
    /* This test case is curently failing  - PENDING */
    CU_ASSERT(PPM_API_STATUS_OK !=
              PPM_API_RegisterClient("PPM_TEST_SUIT", &temp_client_handle));

    // CU_ASSERT(PPM_API_STATUS_OK !=
    //           PPM_API_RegisterClient("PPM_TEST_SUIT2", &temp_client_handle));
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_unregisterclient_failure_cases(void)
{
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;

    ppm_status = PPM_API_UnRegisterClient(PPM_API_INVALID_HANDLE);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == ppm_status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_unregisterclient_pass_cases(void)
{
    PPM_API_CLIENT_HANDLE client_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS ppm_status = PPM_API_STATUS_NOT_OK;

    ppm_status = PPM_API_RegisterClient("PPM_TEST_SUIT_TEMP", &client_handle);
    CU_ASSERT(PPM_API_STATUS_OK == ppm_status);
    CU_ASSERT(PPM_API_INVALID_HANDLE != client_handle);

    /* unregister client */
    ppm_status = PPM_API_UnRegisterClient(client_handle);
    CU_ASSERT(PPM_API_STATUS_OK == ppm_status);
}


/*---------------------------------------------------------------------------*/
void test_create_request_failure_cases(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;

    /* 1. Try creating a request with invalid client handle - Expect FAILURE */
    status =
        PPM_API_CreateRequest(PPM_API_INVALID_HANDLE,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);
    /* Verify FAILURE */
    CU_ASSERT(PPM_API_STATUS_INVALID_HANDLE == status);
    VALIDATE_INVALID_HANDLE(request_handle);

    /* 2. Try creating a request with invalid operation     - Expect FAILURE */
    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_START,
                              &request_handle);
    /* Verify FAILURE */
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    VALIDATE_INVALID_HANDLE(request_handle);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_END,
                              &request_handle);
    /* Verify FAILURE */
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    VALIDATE_INVALID_HANDLE(request_handle);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_END + 1,
                              &request_handle);
    /* Verify FAILURE */
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    VALIDATE_INVALID_HANDLE(request_handle);


    /* 3. Try creating a request with NULL request hndl     - Expect FAILURE */
    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD, NULL);
    /* Verify FAILURE */
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
    VALIDATE_INVALID_HANDLE(request_handle);
}

/*---------------------------------------------------------------------------*/
void test_create_request_pass_cases(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;

    status = PPM_API_CreateRequest(g_client_handle,
                                   PPM_API_REQUEST_OPERATION_TYPE_ADD,
                                   &request_handle);
    /* Check results */
    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Immidiately destroy the request              */
    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_destroy_request_failure_cases(void)
{
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;

    status = PPM_API_DestroyRequest(PPM_API_INVALID_HANDLE);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_setparameters_failure_cases(void)
{
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;

    /* All args invalid */
    status = PPM_API_SetParameters(PPM_API_INVALID_HANDLE, 0, NULL);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    /* valid request handle, but invalid params */
    status = PPM_API_SetParameters(g_client_handle, 0, NULL);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    /* valid request handle & params count, but invalid params */
    status = PPM_API_SetParameters(PPM_API_INVALID_HANDLE, 5, NULL);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_setparameters_pass_cases(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 2, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
static PPM_API_STATUS
test_ppm_api_execute_request_failure_cases_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                                void *user_tag,
                                                PPM_API_STATUS status,
                                                PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    /* do nothing */
}

void test_ppm_api_execute_request_failure_cases(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status = PPM_API_ExecuteRequest(PPM_API_INVALID_HANDLE, NULL, NULL);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    status =
        PPM_API_ExecuteRequest(request_handle, NULL,
                               test_ppm_api_execute_request_failure_cases_clbk);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
PPM_API_REQUEST_HANDLE g_execution_response_destroy_immediate =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_destroy_immediate_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                          void *user_tag,
                                          PPM_API_STATUS status,
                                          PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    /* On request destroy, response is not expected */
    CU_ASSERT(0);
}

void test_ppm_api_execute_request_response_destroy_immediate(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[6] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[] = "How I Met Your Mother";
    LOCATOR loc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    loc.loc_type = LOCATOR_TYPE_DVB_EVENT;

    loc.loc.evt_ref.event_id = 121;
    loc.loc.evt_ref.service_id = 122;
    loc.loc.evt_ref.transport_stream_id = 123;
    loc.loc.evt_ref.original_network_id = 124;
    loc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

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

    status = PPM_API_SetParameters(request_handle, 5, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_destroy_immediate_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* This destry should not be successfull */
    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}


/*---------------------------------------------------------------------------*/
PPM_API_REQUEST_HANDLE g_execution_response_BookForReminder_Local_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_BookForReminder_Local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                              void *user_tag,
                                              PPM_API_STATUS status,
                                              PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_BookForReminder_Local_request_handle = request_handle;
}

void test_ppm_api_execute_request_BookForReminder_Local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[6] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[] = "How I Met Your Mother";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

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

    status = PPM_API_SetParameters(request_handle, 6, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_Local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

/* Increased the time to wait to make sure the request is processed and
     async responses are handled */
    OSTimeDly(100);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(100);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForReminder_DVBEventInfo(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[6] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[9] = "abcd1234";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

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

#if 0
    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_NOT_OK == status);

    params[2].params.dvb_event_info = &dvb_event_info;
    status = PPM_API_SetParameters(request_handle, 1, &params[2]);
    CU_ASSERT(PPM_API_STATUS_NOT_OK == status);
#endif
    event_name.pString = name;
    event_name.string_len = 8;
    dvb_event_info.event_name = &event_name;
    dvb_event_info.ext_event_desc = &event_name;
    dvb_event_info.ext_event_info = &event_name;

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

    status = PPM_API_SetParameters(request_handle, 6, params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_Local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);
    /* Wait for processing time */
    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForContentDownload_IPEventInfo(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[9] = { 0 };
    PPM_API_IP_EVENT_INFO ip_event_info = { 0 };
    PPM_API_SESSION_CONFIG session_config = {0};
    PPM_API_STRING string = { 0 };
    uint8_t name[9] = "abcd1234";
    PPM_API_PURCHASE_INFO purchase_info = { 0 };
    PPM_API_PURCHASE_AUXILIARY_DATA aux_info = {0};
    PPM_API_STRING price = { 0 };
    PPM_API_STRING ex_purchase_data = { 0 };
    uint8_t price_array[9] = "12345678";
    uint8_t ex_purchase_array[9] = "abcdefgh";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    xloc.loc_type = LOCATOR_TYPE_IP_EVENT;
    xloc.loc.ip_evt_loc.catalogue_id = 121;
    xloc.loc.ip_evt_loc.programme_id = 22;
    xloc.loc.ip_evt_loc.group_programme_id = 1;

    xloc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, ci));

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_DOWNLOAD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    params[2].params.ip_event_info = &ip_event_info;
    string.pString = name;
    string.string_len = 8;

    ip_event_info.event_name = &string;
    ip_event_info.event_synopsis = &string;
    ip_event_info.oecm_url = &string;
    ip_event_info.url = &string;
    ip_event_info.asset_id = &string;
    ip_event_info.fecm = &string;
    ip_event_info.epg_info_data = &string;
    ip_event_info.ext_event_info = &string;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[3].params.booking_strategy = PPM_API_BOOKING_STRATEGY_ON_DEMAND;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[4].params.is_autotune = false;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[5].params.content_identifier = ci;

    session_config.session_type = PPM_API_SESSION_TYPE_DOWNLOAD;
    session_config.cfg.download.config_info = PPM_API_RESERVE_DISK_ON_START_FLAG;
    session_config.cfg.download.queue_option = PPM_API_SESSION_QUEUE_OPTION_ADD_TO_TOP;
    session_config.cfg.download.start_time = 101;
    session_config.cfg.download.start_type = PPM_API_SESSION_START_TYPE_IMMEDIATE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION;
    params[6].params.session_config = &session_config;

    params[7].parameter_type = PPM_API_PARAMETER_TYPE_PURCHASE_INFO;
    params[7].params.purchase_info = &purchase_info;
    price.pString = price_array;
    price.string_len = strlen(price_array);
    purchase_info.price_array = price;
    purchase_info.ca_service_id = 1;
    purchase_info.entitlement_status = 2;
    purchase_info.entitlement_type = 3;
    purchase_info.expiration_date = 4;
    ex_purchase_data.pString = ex_purchase_array;
    ex_purchase_data.string_len = strlen(ex_purchase_array);
    purchase_info.ex_purchase_data = ex_purchase_data;
    purchase_info.final_expiration_date = 5;
    purchase_info.nvram_slot_number  =6;
    purchase_info.ppv_type = PPM_API_PPV_TYPE_TPPV;
    purchase_info.purchase_date  =8;
    purchase_info.purchase_slot_number = 9;
    purchase_info.reported = true;
    purchase_info.viewed = true;

    aux_info.action_type = PPM_API_PURCHASE_ACTION_TYPE_HEADEND;
    aux_info.offer_id = 1008;
    params[8].item_indx = 0;
    params[8].parameter_type = PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA;
    params[8].params.aux_data = &aux_info;

    status = PPM_API_SetParameters(request_handle, 9, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_Local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForReminder_FolderID(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[6] = { 0 };
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif
    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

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

    params[2].parameter_type = PPM_API_PARAMETER_TYPE_FOLDER_ID;
    params[2].params.folder_id = 1;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[3].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[4].params.is_autotune = false;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[5].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 6, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_Local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForReminder_ServiceInfo(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[7] = { 0 };
    PPM_API_SERVICE_INFO service_info = { 0 };
    PPM_API_STRING string = { 0 };
    uint8_t name[9] = "abcd1234";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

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

    params[2].parameter_type = PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION;
    status = PPM_API_SetParameters(request_handle, 3, &params);

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[3].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    string.pString = name;
    string.string_len = 8;
    service_info.service_name = &string;
    params[2].params.service_info = &service_info;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[4].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[5].params.is_autotune = false;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[6].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 7, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_Local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForReminder_PPVData(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[7] = { 0 };
    PPM_API_PURCHASE_INFO purchase_info = { 0 };
    PPM_API_PURCHASE_AUXILIARY_DATA aux_info = {0};
    PPM_API_STRING price = { 0 };
    PPM_API_STRING ex_purchase_data = { 0 };
    uint8_t price_array[9] = "12345678";
    uint8_t ex_purchase_array[9] = "abcdefgh";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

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

    params[2].parameter_type = PPM_API_PARAMETER_TYPE_PURCHASE_INFO;
    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    params[2].params.purchase_info = &purchase_info;
    price.pString = price_array;
    price.string_len = strlen(price_array);
    purchase_info.price_array = price;
    purchase_info.ca_service_id = 1;
    purchase_info.entitlement_status = 2;
    purchase_info.entitlement_type = 3;
    purchase_info.expiration_date = 4;
    ex_purchase_data.pString = ex_purchase_array;
    ex_purchase_data.string_len = strlen(ex_purchase_array);
    purchase_info.ex_purchase_data = ex_purchase_data;
    purchase_info.final_expiration_date = 5;
    purchase_info.nvram_slot_number  =6;
    purchase_info.ppv_type = PPM_API_PPV_TYPE_TPPV;
    purchase_info.purchase_date  =8;
    purchase_info.purchase_slot_number = 9;
    purchase_info.reported = true;
    purchase_info.viewed = true;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[3].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[4].params.content_identifier = ci;


    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[5].params.is_autotune = false;

    aux_info.action_type = PPM_API_PURCHASE_ACTION_TYPE_HEADEND;
    aux_info.offer_id = 1008;
    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA;
    params[6].params.aux_data = &aux_info;

    status = PPM_API_SetParameters(request_handle, 7, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_Local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
PPM_API_REQUEST_HANDLE
    g_execution_response_BookForReminder_Advanced_Local_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_BookForReminder_Advanced_Local_clbk(PPM_API_REQUEST_HANDLE
                                                       request_handle,
                                                       void *user_tag,
                                                       PPM_API_STATUS status,
                                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_BookForReminder_Advanced_Local_request_handle =
        request_handle;
}

void test_ppm_api_execute_request_BookForReminder_Advanced_Local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    xloc.loc.evt_ref.event_id = 121;
    xloc.loc.evt_ref.service_id = 22;
    xloc.loc.evt_ref.transport_stream_id = 1;
    xloc.loc.evt_ref.original_network_id = 7;

    xloc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, ci));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[0].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[0].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[0].params.is_autotune = false;
    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_Advanced_Local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Advanced_Local_request_handle
              == request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
PPM_API_REQUEST_HANDLE g_execution_response_cancel_reminder_local_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_cancel_reminder_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                              void *user_tag,
                                              PPM_API_STATUS status,
                                              PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_cancel_reminder_local_request_handle = request_handle;
}

void test_ppm_api_execute_request_cancel_reminder_local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = { 0 };
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 121;
    xloc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, ci));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Delete LOCAL booking - 1 */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

#if 0
    /* Delete NW booking - 2 */
    params[0].item_indx = 1;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[1].item_indx = 1;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_AUTO;

    params[2].item_indx = 1;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = ci_one;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Delete LOCAL booking - 3 */
    params[0].item_indx = 2;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[1].item_indx = 2;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 2;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = ci_one;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);
#endif

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_cancel_reminder_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_cancel_reminder_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_cancel_reminder_with_dvblocator(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = { 0 };
    LOCATOR loc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    loc.loc.evt_ref.event_id = 121;
    loc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Delete LOCAL booking - 1 */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_cancel_reminder_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_cancel_reminder_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
PPM_API_REQUEST_HANDLE g_execution_response_update_booking_local_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_update_booking_local_clbk(
                                             PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_update_booking_local_request_handle = request_handle;
}

void test_ppm_api_execute_request_update_booking_local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[4] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR xloc = { 0 };
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Update LOCAL booking - 1 */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.update_type =
        PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[3].params.lock = true;

    status = PPM_API_SetParameters(request_handle, 4, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_update_booking_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_update_record_to_remind(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[4] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR loc = { 0 };
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    loc.loc.evt_ref.event_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Update LOCAL booking - 1 */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.update_type =
        PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[3].params.lock = true;

    status = PPM_API_SetParameters(request_handle, 4, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_update_booking_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_update_booking_with_dvblocator(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[4] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR loc = { 0 };
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    loc.loc.evt_ref.event_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Update LOCAL booking - 1 */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.update_type =
        PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[3].params.lock = true;

    status = PPM_API_SetParameters(request_handle, 4, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_update_booking_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

static PPM_API_STATUS
execution_response_BookForReminder_check_dest_locator(
                                PPM_API_REQUEST_HANDLE request_handle,
                                void *user_tag,
                                PPM_API_STATUS status,
                                PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    CU_ASSERT(extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
    g_execution_response_BookForReminder_Advanced_Local_request_handle =
        request_handle;
}

void test_ppm_api_execute_request_BookForReminder_check_destination_locator(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    xloc.loc.evt_ref.event_id = 121;
    xloc.loc.evt_ref.service_id = 22;
    xloc.loc.evt_ref.transport_stream_id = 1;
    xloc.loc.evt_ref.original_network_id = 7;

    xloc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, ci));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[0].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[0].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[0].params.is_autotune = false;
    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_check_dest_locator);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_BookForReminder_Advanced_Local_request_handle
              == request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

static PPM_API_STATUS
execution_response_CancelReminder_check_dest_locator(
                                PPM_API_REQUEST_HANDLE request_handle,
                                void *user_tag,
                                PPM_API_STATUS status,
                                PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    CU_ASSERT(extra_info == NULL);
    g_execution_response_cancel_reminder_local_request_handle =
        request_handle;
}

void test_ppm_api_cancel_reminder_local_check_destination_locator(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = { 0 };
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };      // content identifier
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 121;
    xloc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, ci));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Delete LOCAL booking - 1 */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_CancelReminder_check_dest_locator);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_cancel_reminder_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

static PPM_API_STATUS
execution_response_update_booking_check_extra_info(
                                             PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    CU_ASSERT(extra_info == NULL);
    g_execution_response_update_booking_local_request_handle = request_handle;
}

void test_ppm_api_update_booking_local_check_extra_info(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[4] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR xloc = { 0 };
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* Update LOCAL booking - 1 */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.update_type =
        PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[3].params.lock = true;

    status = PPM_API_SetParameters(request_handle, 4, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_update_booking_check_extra_info);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.conflict_mask = URCM_CONFLICT_MASK_START;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}


static PPM_API_STATUS
execution_response_update_purchase_info(
                                             PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1111);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_update_booking_local_request_handle = request_handle;
}

void test_ppm_api_update_purchase_info(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR xloc = { 0 };
    PPM_API_PURCHASE_INFO purchase_info = { 0 };
    PPM_API_STRING price = { 0 };
    PPM_API_STRING ex_purchase_data = { 0 };
    uint8_t price_array[9] = "12345678";
    uint8_t ex_purchase_array[9] = "abcdefgh";

    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].parameter_type = PPM_API_PARAMETER_TYPE_PURCHASE_INFO;
    params[0].item_indx = 0;
    params[0].params.purchase_info = &purchase_info;
    price.pString = price_array;
    price.string_len = strlen(price_array);
    purchase_info.price_array = price;
    purchase_info.ca_service_id = 1;
    purchase_info.entitlement_status = 2;
    purchase_info.entitlement_type = 3;
    purchase_info.expiration_date = 4;
    ex_purchase_data.pString = ex_purchase_array;
    ex_purchase_data.string_len = strlen(ex_purchase_array);
    purchase_info.ex_purchase_data = ex_purchase_data;
    purchase_info.final_expiration_date = 5;
    purchase_info.nvram_slot_number  =6;
    purchase_info.ppv_type = PPM_API_PPV_TYPE_TPPV;
    purchase_info.purchase_date  =8;
    purchase_info.purchase_slot_number = 9;
    purchase_info.reported = true;
    purchase_info.viewed = true;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1111,
                               execution_response_update_purchase_info);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

static PPM_API_STATUS
execution_response_update_purchase_aux_data(
                                             PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1111);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_update_booking_local_request_handle = request_handle;
}

void test_ppm_api_update_purchase_aux_data(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR xloc = { 0 };
    PPM_API_PURCHASE_AUXILIARY_DATA aux_info = {0};
    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    aux_info.action_type = PPM_API_PURCHASE_ACTION_TYPE_HEADEND;
    aux_info.offer_id = 1008;
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA;
    params[0].params.aux_data = &aux_info;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1111,
                               execution_response_update_purchase_info);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

static PPM_API_STATUS
execution_response_update_reminder_auto_tune_accepted(
                                             PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1113);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_update_booking_local_request_handle = request_handle;
}

test_ppm_api_update_reminder_auto_tune_accepted(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[4] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR xloc = { 0 };
    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[0].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[1].params.content_identifier = cident;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[2].params.is_autotune = true;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED;
    params[3].params.is_reminder_accepted = true;


    status = PPM_API_SetParameters(request_handle, 4, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1113,
                               execution_response_update_reminder_auto_tune_accepted);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}


static PPM_API_STATUS
execution_response_update_push_to_pdl(
                                      PPM_API_REQUEST_HANDLE request_handle,
                                      void *user_tag,
                                      PPM_API_STATUS status,
                                      PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1113);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    CU_ASSERT(NULL != extra_info);
    g_execution_response_update_booking_local_request_handle = request_handle;
}

void test_ppm_api_update_push_to_pdl_with_ip_info(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[4] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR xloc = { 0 };
    PPM_API_IP_EVENT_INFO ip_info = {0};
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
        URCM_TARGET_CONFLICT_STATUS targets = {0};
        URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.update_type = PPM_API_BOOKING_UPDATE_TYPE_XPUSH_TO_PDL;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    ip_info.catalog_id = 1;
    ip_info.program_id = 2;
    ip_info.group_program_id = 3;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION;
    params[3].params.ip_event_info = &ip_info;

    status = PPM_API_SetParameters(request_handle, 4, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1113,
                               execution_response_update_push_to_pdl);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
        response.req_status = URCM_STATUS_OK;
        response.user_tag = request_handle;
        targets.target_status = URCM_STATUS_OK;
        targets.conflict_mask = URCM_CONFLICT_MASK_START;
        PPM_Mock_ConflictCallback(&response,
                                  &targets,
                                  1);

        OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_update_push_to_pdl_without_ip_info(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = { 0 };
    char cident[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR xloc = { 0 };
    PPM_API_IP_EVENT_INFO ip_info = {0};
#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
        URCM_TARGET_CONFLICT_STATUS targets = {0};
        URCM_RESPONSE response = {0};
#endif

    xloc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    xloc.loc.xtv_prog_id = 132;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&xloc, cident));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.update_type = PPM_API_BOOKING_UPDATE_TYPE_XPUSH_TO_PDL;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cident;

    ip_info.catalog_id = 1;
    ip_info.program_id = 2;
    ip_info.group_program_id = 3;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1113,
                               execution_response_update_push_to_pdl);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

#ifdef FEATURE_UNIFIED_CONFLICT_HANDLING
        response.req_status = URCM_STATUS_OK;
        response.user_tag = request_handle;
        targets.target_status = URCM_STATUS_OK;
        targets.conflict_mask = URCM_CONFLICT_MASK_START;
        PPM_Mock_ConflictCallback(&response,
                                  &targets,
                                  1);

        OSTimeDly(10);
#endif

    CU_ASSERT(g_execution_response_update_booking_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}


/*---------------------------------------------------------------------------*/
extern void notiftXtvEventsToLPS(void);
extern int lpsCbCalled;

void test_xtv_cb(void)
{
    OSTimeDly(10);

    lpsCbCalled = 0;
    notiftXtvEventsToLPS();
    OSTimeDly(10);
    CU_ASSERT(1 == lpsCbCalled);
}

/*---------------------------------------------------------------------------*/
extern void trigger_xtv_record_start_event(void);
uint8_t b_ppm_test_suit_record_start_listener = 0;
PPM_API_STATUS ppm_test_suit_record_start_listener(PPM_API_NOTIFICATION_PAYLOAD  *payload)
{
    CU_ASSERT(!strcmp(payload->payload.rec_payload.content_identifier, "PEL:PVR://156"));
    CU_ASSERT(PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED ==
              payload->payload.rec_payload.rec_notification_type);
    b_ppm_test_suit_record_start_listener = 1;
}

void test_record_event_notification(void)
{
    lpsCbCalled = 0;
    b_ppm_test_suit_record_start_listener = 0;
    PPM_API_RegisterNotificationListener(g_client_handle,
                                      ppm_test_suit_record_start_listener);
    trigger_xtv_record_start_event();
    OSTimeDly(10);
    CU_ASSERT(1 == lpsCbCalled);
    CU_ASSERT(1 == b_ppm_test_suit_record_start_listener);
}

/*---------------------------------------------------------------------------*/
extern void trigger_xtv_reminder_autotune_event(void);
uint8_t b_ppm_test_suit_autotune_reminder_listener = 0;
PPM_API_STATUS ppm_test_suit_autotune_reminder_listener(PPM_API_NOTIFICATION_PAYLOAD  *payload)
{
    CU_ASSERT(!strcmp(payload->payload.rem_payload.content_identifier, "PEL:PVR://155"));
    CU_ASSERT(PPM_API_REMINDER_NOTIFICATION_TYPE_TUNE == payload->payload.rem_payload.rem_notification_type);
    b_ppm_test_suit_autotune_reminder_listener = 1;
}

void test_reminder_event_notification(void)
{
    lpsCbCalled = 0;
    b_ppm_test_suit_autotune_reminder_listener = 0;
    PPM_API_RegisterNotificationListener(g_client_handle,
                                     ppm_test_suit_autotune_reminder_listener);
    trigger_xtv_reminder_autotune_event();
    OSTimeDly(10);
    CU_ASSERT(1 == lpsCbCalled);
    CU_ASSERT(1 == b_ppm_test_suit_autotune_reminder_listener);
}

/*---------------------------------------------------------------------------*/
extern void new_xtv_planner_item_delete_event(void);
uint8_t b_ppm_test_suit_planner_item_delete_listener = 0;
PPM_API_STATUS ppm_test_suit_planner_item_delete_listener(PPM_API_NOTIFICATION_PAYLOAD *payload)
{
    CU_ASSERT(!strcmp(payload->payload.update_payload.content_identifier, "PEL:PVR://157"));
    CU_ASSERT(PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED ==
              payload->payload.update_payload.event_notification_info->event_notification_type);
    CU_ASSERT(PPM_API_BOOKING_TYPE_RECORD ==
              payload->payload.update_payload.event_notification_info->data.booking_type.type);
    b_ppm_test_suit_planner_item_delete_listener = 1;
}

void test_planner_item_delete_notification(void)
{
    lpsCbCalled = 0;
    b_ppm_test_suit_planner_item_delete_listener = 0;
    CU_ASSERT(PPM_API_STATUS_OK ==
              PPM_API_RegisterNotificationListener(g_client_handle,
                                             ppm_test_suit_planner_item_delete_listener));
    new_xtv_planner_item_delete_event();
    OSTimeDly(10);
    CU_ASSERT(1 == lpsCbCalled);
    CU_ASSERT(1 == b_ppm_test_suit_planner_item_delete_listener);
}

/*---------------------------------------------------------------------------*/
extern void trigger_xtv_planner_item_add_event(void);
uint8_t b_ppm_test_suit_planner_item_add_listener = 0;
PPM_API_STATUS ppm_test_suit_planner_item_add_listener(
                                    PPM_API_NOTIFICATION_PAYLOAD  *payload)
{
    CU_ASSERT(!strcmp(payload->payload.update_payload.content_identifier, "PEL:PVR://158"));
    CU_ASSERT(PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED ==
              payload->payload.update_payload.event_notification_info->event_notification_type);
    CU_ASSERT(PPM_API_BOOKING_TYPE_REMIND ==
              payload->payload.update_payload.event_notification_info->data.booking_type.type);
    b_ppm_test_suit_planner_item_add_listener = 1;
}

void test_planner_item_add_notification(void)
{
    lpsCbCalled = 0;
    b_ppm_test_suit_planner_item_add_listener = 0;
    CU_ASSERT(PPM_API_STATUS_OK ==
              PPM_API_RegisterNotificationListener(g_client_handle,
                                             ppm_test_suit_planner_item_add_listener));
    trigger_xtv_planner_item_add_event();
    OSTimeDly(10);
    CU_ASSERT(1 == lpsCbCalled);
    CU_ASSERT(1 == b_ppm_test_suit_planner_item_add_listener);
}

/*---------------------------------------------------------------------------*/
/* PPM_API_SetParam testing
 * I know it is bad to write tests for internal API's - so will try to prevent
 * however in this case I have to use some internal API's like
 * - PPM_PARAM_GetTotalItems
 */

void test_ppm_api_set_params_uni_indexed_failure_cases(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };
    PPM_REQUEST_SESSION *request_session = NULL;
    unsigned char ci_one[EPGE_MAX_LOCATOR_URI_LENGTH + 3] =
        { "BOOKING ONE" };
    uint32_t indexes = 0;

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* NULL content identifier */
    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = NULL;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 2, &params);
    CU_ASSERT(PPM_API_STATUS_INVALID_PARAMETER == status);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_set_params_uni_indexed_pass_cases(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };
    PPM_REQUEST_SESSION *request_session = NULL;
    unsigned char ci_one[EPGE_MAX_LOCATOR_URI_LENGTH + 3] =
        { "BOOKING ONE" };
    unsigned char ci_two[EPGE_MAX_LOCATOR_URI_LENGTH + 3] =
        { "BOOKING TWO" };
    unsigned char ci_thr[EPGE_MAX_LOCATOR_URI_LENGTH + 3] =
        { "BOOKING THR" };
    uint32_t indexes = 0;

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = ci_one;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 2, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 1;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = ci_two;


    params[1].item_indx = 1;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 2, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 2;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = ci_thr;


    params[1].item_indx = 2;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 2, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status = PPM_GetRequestSession(request_handle, &request_session);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    indexes = PPM_PARAM_GetTotalItems(request_session->int_param_list);
    CU_ASSERT(3U == indexes);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

#ifdef ENABLE_NPVR_SUPPORT

/*---------------------------------------------------------------------------*/

static PPM_API_STATUS
execution_response_BookForReminder_nPVR_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_BookForReminder_nPVR_request_handle = request_handle;

    memset(f_ppm_test_content_id, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    if((NULL != extra_info) &&
       (PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == extra_info->type) &&
       (NULL != extra_info->info.dest_identifier))
    {
        memcpy(f_ppm_test_content_id, extra_info->info.dest_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }
    else
    {
        memcpy(f_ppm_test_content_id, "PEP:dummyuri", strlen("PEP:dummyuri"));
    }
}

static PPM_API_STATUS
execution_response_Update_nPVR_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_update_nPVR_request_handle = request_handle;
}

void test_ppm_register_npvr_agent_functions_failure_cases(void)
{
    PPM_INT_STATUS status = PPM_INT_STATUS_NOT_OK;

    status = PPM_Agent_RegisterBaseInterfaces(PPM_AGENT_NPVR_MASK, NULL);
    CU_ASSERT(PPM_INT_STATUS_INVALID_PARAMETER == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_setparameters_npvr_pass_cases(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    status = PPM_API_SetParameters(request_handle, 2, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForRecord_nPVR_cont_id(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[7] = { 0 };

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[2].params.lock = false;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[3].params.keep = false;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[4].params.content_identifier = "LEC:programid://12183~programid://12183~";

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[5].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[6].params.ignore_conflict = false;

    status = PPM_API_SetParameters(request_handle, 7, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForRecord_nPVR_cont_id_recurr(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = { 0 };

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[2].params.lock = false;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[3].params.keep = false;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[4].params.content_identifier = "LEC:programid://12183~programid://12183~";

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[5].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[6].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;

    params[7].item_indx = 0;
    params[7].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[7].params.ignore_conflict = false;

    status = PPM_API_SetParameters(request_handle, 8, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForReminder_DVBEventInfo_nPVR(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[5] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[9] = "abcd1234";

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

#if 0
    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_NOT_OK == status);

    params[2].params.dvb_event_info = &dvb_event_info;
    status = PPM_API_SetParameters(request_handle, 1, &params[2]);
    CU_ASSERT(PPM_API_STATUS_NOT_OK == status);
#endif
    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = "LEL:DVB://864.123.456.789";

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[3].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[4].params.is_autotune = false;

    status = PPM_API_SetParameters(request_handle, 5, params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForReminder_Advanced_NPVR(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[2] = { 0 };

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[0].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[0].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[0].params.is_autotune = false;
    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = "LEL:DVB://864.123.456.789";
    status = PPM_API_SetParameters(request_handle, 1, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle
              == request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_BookForReminder_nPVR(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[5] = { 0 };

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[1].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[3].params.content_identifier = "LEL:DVB://864.123.456.789";

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[4].params.is_autotune = false;

    status = PPM_API_SetParameters(request_handle, 5, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_updateRecord_nPVR_cont_id(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[7] = { 0 };

    memset(f_ppm_test_content_id, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[2].params.lock = true;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[3].params.content_identifier = "LEC:programid://12190~programid://12190~";

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[4].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[5].params.ignore_conflict = false;

    status = PPM_API_SetParameters(request_handle, 6, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[1].params.keep = true;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[1].params.lock = true;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION;
    params[1].params.last_viewed_position = 10000;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_UpdateRecord_nPVR_cont_id_recurr(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = { 0 };

    memset(f_ppm_test_content_id, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[2].params.keep = false;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[3].params.content_identifier = "LEC:programid://12183~programid://12183~";

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[4].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[5].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[6].params.ignore_conflict = false;

    status = PPM_API_SetParameters(request_handle, 7, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[1].params.keep = true;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[1].params.lock = true;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION;
    params[1].params.last_viewed_position = 10000;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_cancelReminder_DVBEventInfo_nPVR(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[5] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[9] = "abcd1234";

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_REMIND;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = "LEL:DVB://864.123.456.789";

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[3].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[4].params.is_autotune = false;

    status = PPM_API_SetParameters(request_handle, 5, params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[1].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_cancelRecord_nPVR_cont_id(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[7] = { 0 };

    memset(f_ppm_test_content_id, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[2].params.lock = true;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[3].params.content_identifier = "LEC:programid://12190~programid://12190~";

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[4].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[5].params.ignore_conflict = false;

    status = PPM_API_SetParameters(request_handle, 6, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[1].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_CancelRecord_nPVR_cont_id_recurr(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = { 0 };

    memset(f_ppm_test_content_id, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_ADD,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[2].params.keep = false;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[3].params.content_identifier = "LEC:programid://12183~programid://12183~";

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[4].params.booking_strategy = PPM_API_BOOKING_STRATEGY_SCHEDULE;

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[5].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[6].params.ignore_conflict = false;

    status = PPM_API_SetParameters(request_handle, 7, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForReminder_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForReminder_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_content_id;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[1].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[2].params.target_type = PPM_API_TARGET_TYPE_NPVR;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_Update_nPVR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

#endif /* ENABLE_NPVR_SUPPORT */

static CU_TestInfo ppm_test_basic[] = {
    {"[PPM : Basic] : test callback registration", test_ppm_init},
    {"[PPM : Basic] : test xtv event callbacks", test_xtv_cb},
    {"[PPM : Basic] : test_ppm_client_registration", test_ppm_client_registration},
    {"[PPM : Basic] : test_ppm_register_agent_functions_failure_cases", test_ppm_register_agent_functions_failure_cases},
    {"[PPM : Basic] : test_ppm_api_unregisterclient_failure_cases", test_ppm_api_unregisterclient_failure_cases},
    {"[PPM : Basic] : test_ppm_api_unregisterclient_pass_cases", test_ppm_api_unregisterclient_pass_cases},
    {"[PPM : Basic] : test_create_request_failure_cases", test_create_request_failure_cases},
    {"[PPM : Basic] : test_create_request_pass_cases", test_create_request_pass_cases},
    {"[PPM : Basic] : test_destroy_request_failure_cases", test_destroy_request_failure_cases},
    {"[PPM : Basic] : test_ppm_api_setparameters_failure_cases", test_ppm_api_setparameters_failure_cases},
    {"[PPM : Basic] : test_ppm_api_setparameters_pass_cases", test_ppm_api_setparameters_pass_cases},
    {"[PPM : Basic] : test_ppm_api_execute_request_failure_cases", test_ppm_api_execute_request_failure_cases},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_Local", test_ppm_api_execute_request_BookForReminder_Local},
    //{"[PPM : Basic] : test_ppm_api_execute_request_response_destroy_immediate", test_ppm_api_execute_request_response_destroy_immediate},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_DVBEventInfo", test_ppm_api_execute_request_BookForReminder_DVBEventInfo},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForContentDownload_IPEventInfo", test_ppm_api_execute_request_BookForContentDownload_IPEventInfo},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_FolderID", test_ppm_api_execute_request_BookForReminder_FolderID},
    //{"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_ServiceInfo", test_ppm_api_execute_request_BookForReminder_ServiceInfo},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_PPVData", test_ppm_api_execute_request_BookForReminder_PPVData},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_Advanced_Local", test_ppm_api_execute_request_BookForReminder_Advanced_Local},
    {"[PPM : Basic] : test_ppm_api_update_purchase_info", test_ppm_api_update_purchase_info},
    //{"[PPM : Basic] : test_ppm_api_update_purchase_aux_data", test_ppm_api_update_purchase_aux_data},
    {"[PPM : Basic] : test_ppm_api_update_reminder_auto_tune_accepted", test_ppm_api_update_reminder_auto_tune_accepted},
    {"[PPM : Basic] : test_record_event_notification", test_record_event_notification},
    {"[PPM : Basic] : test_reminder_event_notification", test_reminder_event_notification},
    {"[PPM : Basic] : test_planner_item_add_notification", test_planner_item_add_notification},
    {"[PPM : Basic] : test_planner_item_delete_notification", test_planner_item_delete_notification},
    {"[PPM : Basic] : test_ppm_api_set_params_uni_indexed_failure_cases", test_ppm_api_set_params_uni_indexed_failure_cases},
    {"[PPM : Basic] : test_ppm_api_set_params_uni_indexed_pass_cases", test_ppm_api_set_params_uni_indexed_pass_cases},
    {"[PPM : Basic] : test_ppm_api_execute_request_cancel_reminder_local", test_ppm_api_execute_request_cancel_reminder_local},
    {"[PPM : Basic] : test_ppm_api_execute_request_cancel_reminder_with_dvblocator", test_ppm_api_execute_request_cancel_reminder_with_dvblocator},
    {"[PPM : Basic] : test_ppm_api_execute_request_update_booking_local", test_ppm_api_execute_request_update_booking_local},
    {"[PPM : Basic] : test_ppm_api_execute_request_update_record_to_remind", test_ppm_api_execute_request_update_record_to_remind},
    {"[PPM : Basic] : test_ppm_api_execute_request_update_booking_with_dvblocator", test_ppm_api_execute_request_update_booking_with_dvblocator},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_check_destination_locator", test_ppm_api_execute_request_BookForReminder_check_destination_locator},
    {"[PPM : Basic] : test_ppm_api_cancel_reminder_local_check_destination_locator", test_ppm_api_cancel_reminder_local_check_destination_locator},
    {"[PPM : Basic] : test_ppm_api_update_booking_local_check_extra_info", test_ppm_api_update_booking_local_check_extra_info},
    {"[PPM : Basic] : test_ppm_api_update_push_to_pdl_with_ip_info",test_ppm_api_update_push_to_pdl_with_ip_info},
    {"[PPM : Basic] : test_ppm_api_update_push_to_pdl_without_ip_info",test_ppm_api_update_push_to_pdl_without_ip_info},
    //{"[PPM : Basic] : test_PPM_LocalAgentTerminate", test_PPM_LocalAgentTerminate},
#ifdef ENABLE_NPVR_SUPPORT
    {"[PPM : Basic] : test_ppm_api_setparameters_npvr_pass_cases", test_ppm_api_setparameters_npvr_pass_cases},
    {"[PPM : Basic] : test_ppm_register_npvr_agent_functions_failure_cases", test_ppm_register_npvr_agent_functions_failure_cases},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForRecord_nPVR_cont_id", test_ppm_api_execute_request_BookForRecord_nPVR_cont_id},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_DVBEventInfo_nPVR", test_ppm_api_execute_request_BookForReminder_DVBEventInfo_nPVR},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_Advanced_NPVR", test_ppm_api_execute_request_BookForReminder_Advanced_NPVR},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForRecord_nPVR_cont_id_recurr", test_ppm_api_execute_request_BookForRecord_nPVR_cont_id_recurr},
    {"[PPM : Basic] : test_ppm_api_execute_request_BookForReminder_nPVR", test_ppm_api_execute_request_BookForReminder_nPVR},
    {"[PPM : Basic] : test_ppm_api_execute_request_updateRecord_nPVR_cont_id", test_ppm_api_execute_request_updateRecord_nPVR_cont_id},
    {"[PPM : Basic] : test_ppm_api_execute_request_UpdateRecord_nPVR_cont_id_recurr", test_ppm_api_execute_request_UpdateRecord_nPVR_cont_id_recurr},
    {"[PPM : Basic] : test_ppm_api_execute_request_cancelReminder_DVBEventInfo_nPVR", test_ppm_api_execute_request_cancelReminder_DVBEventInfo_nPVR},
    {"[PPM : Basic] : test_ppm_api_execute_request_cancelRecord_nPVR_cont_id", test_ppm_api_execute_request_cancelRecord_nPVR_cont_id},
    {"[PPM : Basic] : test_ppm_api_execute_request_CancelRecord_nPVR_cont_id_recurr", test_ppm_api_execute_request_CancelRecord_nPVR_cont_id_recurr},
#endif /* ENABLE_NPVR_SUPPORT */
    CU_TEST_INFO_NULL
};

CU_SuiteInfo * get_ppm_api_tests(void)
{
    static CU_SuiteInfo this_suit_info = {"[PPM : Basic]", init_ppm_init_test_suite, clean_ppm_init_test_suite, ppm_test_basic };
    return &this_suit_info;
}
#if 0
/*---------------------------------------------------------------------------*/
int main(void)
{
    CU_pSuite pSuite = NULL;
    int number_tests_failed = 0;

    /*  initialize the CUnit test registry */
    if (CUE_SUCCESS != CU_initialize_registry())
        return CU_get_error();

    OSInit();

    pSuite =
        CU_add_suite("ppm_init_test_suite", init_ppm_init_test_suite,
                     clean_ppm_init_test_suite);

    if ((NULL ==
         CU_add_test(pSuite, "test callback registration", test_ppm_init))
        || (NULL ==
            CU_add_test(pSuite, "test xtv event callbacks",
                        test_xtv_cb))
        || (NULL ==
            CU_add_test(pSuite, "test_ppm_client_registration",
                        test_ppm_client_registration))
#if 1
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_register_agent_functions_failure_cases",
                        test_ppm_register_agent_functions_failure_cases))
        || (NULL ==
            CU_add_test(pSuite, "test_ppm_api_unregisterclient_failure_cases",
                        test_ppm_api_unregisterclient_failure_cases))
        || (NULL ==
            CU_add_test(pSuite, "test_ppm_api_unregisterclient_pass_cases",
                        test_ppm_api_unregisterclient_pass_cases))
        || (NULL ==
            CU_add_test(pSuite, "test_create_request_failure_cases",
                        test_create_request_failure_cases))
        || (NULL ==
            CU_add_test(pSuite, "test_create_request_pass_cases",
                        test_create_request_pass_cases))
        || (NULL ==
            CU_add_test(pSuite, "test_destroy_request_failure_cases",
                        test_destroy_request_failure_cases))
        || (NULL ==
            CU_add_test(pSuite, "test_ppm_api_setparameters_failure_cases",
                        test_ppm_api_setparameters_failure_cases))
        || (NULL ==
            CU_add_test(pSuite, "test_ppm_api_setparameters_pass_cases",
                        test_ppm_api_setparameters_pass_cases))

        || (NULL ==
            CU_add_test(pSuite, "test_ppm_api_execute_request_failure_cases",
                        test_ppm_api_execute_request_failure_cases))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForReminder_Local",
                        test_ppm_api_execute_request_BookForReminder_Local))

        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForReminder_DVBEventInfo",
                        test_ppm_api_execute_request_BookForReminder_DVBEventInfo))
#endif
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForContentDownload_IPEventInfo",
                        test_ppm_api_execute_request_BookForContentDownload_IPEventInfo))
#if 1
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForReminder_FolderID",
                        test_ppm_api_execute_request_BookForReminder_FolderID))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForReminder_ServiceInfo",
                        test_ppm_api_execute_request_BookForReminder_ServiceInfo))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForReminder_PPVData",
                        test_ppm_api_execute_request_BookForReminder_PPVData))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForReminder_Advanced_Local",
                        test_ppm_api_execute_request_BookForReminder_Advanced_Local))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_BookForReminder_nPVR",
                        test_ppm_api_execute_request_BookForReminder_nPVR))
#endif
#if 1
        || (NULL ==
            CU_add_test(pSuite,
                        "test_record_event_notification",
                        test_record_event_notification))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_reminder_event_notification",
                        test_reminder_event_notification))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_planner_item_add_notification",
                        test_planner_item_add_notification))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_planner_item_delete_notification",
                        test_planner_item_delete_notification))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_set_params_uni_indexed_failure_cases",
                        test_ppm_api_set_params_uni_indexed_failure_cases))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_set_params_uni_indexed_pass_cases",
                        test_ppm_api_set_params_uni_indexed_pass_cases))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_cancel_reminder_local",
                        test_ppm_api_execute_request_cancel_reminder_local))
        || (NULL ==
            CU_add_test(pSuite,
                        "test_ppm_api_execute_request_update_booking_local",
                        test_ppm_api_execute_request_update_booking_local))
#endif
        || (NULL ==
            CU_add_test(pSuite, "test xtv agent terminate",
                        test_PPM_LocalAgentTerminate)))
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();


    /* Run all tests using the automated interface */
    //CU_automated_run_tests();
    CU_list_tests_to_file();
    number_tests_failed = (int) CU_get_number_of_tests_failed();
    printf("************************************************************\n");
    printf("******************** %d TEST(S) FAILED *********************\n", number_tests_failed);
    printf("************************************************************\n");
    CU_basic_show_failures(CU_get_failure_list());

    printf("\n");
    printf("\n");

    CU_cleanup_registry();
    return CU_get_error();
}
#endif
