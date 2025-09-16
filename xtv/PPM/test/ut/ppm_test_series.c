#include "type.h"
#include "device.h"
#include "xtv1_037.h"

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

/* API includes */
#include "apippm.h"

#include "Basic.h"

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

#define VALIDATE_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE != (hndl))

static PPM_API_CLIENT_HANDLE g_client_handle = PPM_API_INVALID_HANDLE;

PPM_API_REQUEST_HANDLE g_execution_response_book_series_local_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_book_series_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                        void *user_tag,
                                        PPM_API_STATUS status,
                                        PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_series_check_dest_identifier(
                                            PPM_API_REQUEST_HANDLE request_handle,
                                            void *user_tag,
                                            PPM_API_STATUS status,
                                            PPM_API_RESPONSE_EXTRA_INFO *extra_info);

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_ppm_test_series_suit(void)
{
    int retVal = 0;
    PPM_Init();
    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("PPM_TEST_SERIES", &g_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_ppm_test_series_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(g_client_handle))
        retVal = 1;

    return retVal;
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_BookForSeries_Local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[7] = {{0}};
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
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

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
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[5].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[6].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 7, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_series_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_series_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_BookForSeries_check_dest_identifier(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[7] = {{0}};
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
    params[0].params.booking_type = PPM_API_BOOKING_TYPE_RECORD;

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
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[5].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[6].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 7, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_series_check_dest_identifier);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_series_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*------------------------------------------------------------------------*/
void test_ppm_api_execute_request_RecordToSeries_Local(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    unsigned char *content_id = "PEL:PVR://7";

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = content_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_series_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_series_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*------------------------------------------------------------------------*/
void test_ppm_api_execute_request_RecordToSeries_with_dvblocator(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    char content_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR loc = { 0 };

    loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    loc.loc.evt_ref.event_id = 132;
    loc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, content_id));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = content_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_series_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_series_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*------------------------------------------------------------------------*/
void test_ppm_api_execute_request_RemindToSeries_with_dvblocator(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    char content_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR loc = { 0 };

    loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    loc.loc.evt_ref.event_id = 132;
    loc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, content_id));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE;
    params[0].params.booking_type = PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = content_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_series_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_series_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_cancel_series(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = "GCL:seriesid://723~signupid://2";

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cont_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_series_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_series_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_cancel_series_with_dvblocator(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    char content_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = { 0 };
    LOCATOR loc = { 0 };

    loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
    loc.loc.evt_ref.event_id = 132;
    loc.origin_type = ORIGIN_TYPE_LOCAL;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, content_id));

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_SERIES;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = content_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_series_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_series_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_series_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                    void *user_tag,
                                    PPM_API_STATUS status,
                                    PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_book_series_local_request_handle = request_handle;
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_series_check_dest_identifier(PPM_API_REQUEST_HANDLE request_handle,
                                            void *user_tag,
                                            PPM_API_STATUS status,
                                            PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    CU_ASSERT(extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
    printf("\n execution_response_book_series_check_dest_identifier :dest identifier : %s\n",
        extra_info->info.dest_identifier);
    g_execution_response_book_series_local_request_handle = request_handle;
}

/*---------------------------------------------------------------------------*/
static CU_TestInfo ppm_test_series[] = {
    {"[PPM : Series tests]  : Test for book series event]",
     test_ppm_api_execute_request_BookForSeries_Local},
    {"[PPM : Series tests]  : Test for book series event and check for dest identifier]",
     test_ppm_api_execute_request_BookForSeries_check_dest_identifier},
    {"[PPM : Series tests]  : Test for update record to series]",
     test_ppm_api_execute_request_RecordToSeries_Local},
    {"[PPM : Series tests]  : Test for update record to series with dvb locator]",
     test_ppm_api_execute_request_RecordToSeries_with_dvblocator},
    {"[PPM : Series tests]  : Test for update remind to series with dvb locator]",
     test_ppm_api_execute_request_RemindToSeries_with_dvblocator},
    {"[PPM : Series tests]  : Test for cancel series]",
     test_ppm_api_execute_request_cancel_series},
    {"[PPM : Series tests]  : Test for cancel series with dvblocator]",
     test_ppm_api_execute_request_cancel_series_with_dvblocator},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_ppm_series_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[PPM_Series_Tests]", init_ppm_test_series_suit,
        cleanup_ppm_test_series_suit, ppm_test_series
    };
    return &this_suit_info;
}

