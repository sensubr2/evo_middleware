#include "type.h"
#include "device.h"
#include "xtv1_037.h"

#include "urcm.h"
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

#define VALIDATE_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE != (hndl))

static PPM_API_CLIENT_HANDLE f_client_handle = PPM_API_INVALID_HANDLE;

PPM_API_REQUEST_HANDLE g_execution_response_book_local_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_book_once_tbr_local_clbk(
                                                PPM_API_REQUEST_HANDLE request_handle,
                                                void *user_tag,
                                                PPM_API_STATUS status,
                                                PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_recurrence_tbr_local_clbk(
                                                PPM_API_REQUEST_HANDLE request_handle,
                                                void *user_tag,
                                                PPM_API_STATUS status,
                                                PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_reminder_local_clbk(
                                                PPM_API_REQUEST_HANDLE request_handle,
                                                void *user_tag,
                                                PPM_API_STATUS status,
                                                PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_record_local_clbk(
                                                PPM_API_REQUEST_HANDLE request_handle,
                                                void *user_tag,
                                                PPM_API_STATUS status,
                                                PPM_API_RESPONSE_EXTRA_INFO *extra_info);

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_ppm_test_booking_conflict_suit(void)
{
    int retVal = 0;
    PPM_Init();
    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("PPM_TEST_BOOKING_CONFLICT", &f_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_ppm_test_booking_conflict_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(f_client_handle))
        retVal = 1;

    return retVal;
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_test_tbr_once_booking_conflict_positive(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    PPM_API_TBR_INFO tbr_info = {0};
    PPM_API_STRING title = {0};
    PPM_API_SERVICE_INFO service_info = {0};
    PPM_API_STRING ser_name = {0};
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
    URCM_TARGET target = {0};

    status =
        PPM_API_CreateRequest(f_client_handle,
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

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[2].params.booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[3].params.is_autotune = false;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[4].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;

    loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    loc.loc.srv_ref.service_id = 1;
    loc.loc.srv_ref.transport_stream_id  = 2;
    loc.loc.srv_ref.original_network_id = 3;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[5].params.content_identifier = cont_id;

    tbr_info.duration = 100;
    tbr_info.expiry_date_time = 1000;
    tbr_info.start_date_time = 10;
    title.pString = "Service_1";
    title.string_len = strlen("Service_1");
    tbr_info.title = &title;
    tbr_info.time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
    tbr_info.time_freq_info.week_days_mask = 0x11;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
    params[6].params.tbr_info = &tbr_info;

    service_info.channel_number = 344;
    service_info.is_radio_service = true;
    service_info.resolution_type = PPM_API_STREAM_DEFINITION_TYPE_SD_VIDEO;
    ser_name.pString = "Cricket_service";
    ser_name.string_len = strlen("Cricket_service");
    service_info.service_name = &ser_name;
    service_info.service_type = 8;
    params[7].item_indx = 0;
    params[7].parameter_type = PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION;
    params[7].params.service_info  = &service_info;

    status = PPM_API_SetParameters(request_handle, 8, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_once_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(10);

    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.target = &target;
    targets.target->target_type = URCM_TARGET_TYPE_LOCAL_PVR;
    targets.conflict_mask = URCM_CONFLICT_MASK_DISK_PREDICTED;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_test_tbr_recurrence_booking_conflict(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
    PPM_API_TBR_INFO tbr_info = {0};
    PPM_API_STRING title = {0};
    PPM_API_SERVICE_INFO service_info = {0};
    PPM_API_STRING ser_name = {0};

    status =
        PPM_API_CreateRequest(f_client_handle,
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

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[2].params.booking_strategy = PPM_API_BOOKING_STRATEGY_TIMEBASE;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION;
    params[3].params.is_autotune = false;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE;
    params[4].params.booking_recurrence = PPM_API_BOOKING_RECURRENCE_MULTIPLE;

    loc.loc_type = LOCATOR_TYPE_DVB_SERVICE;
    loc.loc.srv_ref.service_id = 1;
    loc.loc.srv_ref.transport_stream_id  = 2;
    loc.loc.srv_ref.original_network_id = 3;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[5].params.content_identifier = cont_id;

    tbr_info.duration = 100;
    tbr_info.expiry_date_time = 1000;
    tbr_info.start_date_time = 10;
    title.pString = "Service_1";
    title.string_len = strlen("Service_1");
    tbr_info.title = &title;
    tbr_info.time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
    tbr_info.time_freq_info.week_days_mask = 0x11;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
    params[6].params.tbr_info = &tbr_info;

    service_info.channel_number = 344;
    service_info.is_radio_service = true;
    service_info.resolution_type = PPM_API_STREAM_DEFINITION_TYPE_SD_VIDEO;
    ser_name.pString = "Cricket_service";
    ser_name.string_len = strlen("Cricket_service");
    service_info.service_name = &ser_name;
    service_info.service_type = 8;
    params[7].item_indx = 0;
    params[7].parameter_type = PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION;
    params[7].params.service_info  = &service_info;

    status = PPM_API_SetParameters(request_handle, 8, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_recurrence_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_test_reminder_booking_conflict(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[6] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[] = "How I Met Your Mother";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
    URCM_TARGET target = {0};

    status =
        PPM_API_CreateRequest(f_client_handle,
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
                               execution_response_book_reminder_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(10);

    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.target = &target;
    targets.target->target_type = URCM_TARGET_TYPE_LOCAL_PVR;
    targets.conflict_mask = URCM_CONFLICT_MASK_TUNER_PREDICTED;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_test_record_booking_conflict(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[5] = { 0 };
    PPM_API_DVB_EVENT_INFO dvb_event_info = { 0 };
    PPM_API_STRING event_name = { 0 };
    uint8_t name[] = "How I Met Your Father";
    LOCATOR xloc = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier
    URCM_TARGET_CONFLICT_STATUS targets = {0};
    URCM_RESPONSE response = {0};
    URCM_TARGET target = {0};

    status =
        PPM_API_CreateRequest(f_client_handle,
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
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[4].params.content_identifier = ci;

    status = PPM_API_SetParameters(request_handle, 5, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_book_record_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    OSTimeDly(10);

    response.req_status = URCM_STATUS_OK;
    response.user_tag = request_handle;
    targets.target_status = URCM_STATUS_OK;
    targets.target = &target;
    targets.target->target_type = URCM_TARGET_TYPE_LOCAL_PVR;
    targets.conflict_mask = URCM_CONFLICT_MASK_DISK_PREDICTED;
    PPM_Mock_ConflictCallback(&response,
                              &targets,
                              1);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_once_tbr_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT);
    CU_ASSERT(extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK);
    CU_ASSERT(extra_info->info.conflict_mask == URCM_CONFLICT_MASK_DISK_PREDICTED);
    g_execution_response_book_local_request_handle = request_handle;
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_recurrence_tbr_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_REQUEST_STATUS_OK);
    CU_ASSERT(extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
    g_execution_response_book_local_request_handle = request_handle;
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_reminder_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT);
    CU_ASSERT(extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK);
    CU_ASSERT(extra_info->info.conflict_mask == URCM_CONFLICT_MASK_TUNER_PREDICTED);
    g_execution_response_book_local_request_handle = request_handle;
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_record_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_REQUEST_STATUS_RESOURCE_CONFLICT);
    CU_ASSERT(extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_CONFLICT_MASK);
    CU_ASSERT(extra_info->info.conflict_mask == URCM_CONFLICT_MASK_DISK_PREDICTED);
    g_execution_response_book_local_request_handle = request_handle;
}

/*---------------------------------------------------------------------------*/
static CU_TestInfo ppm_test_booking_conflict[] = {
    {"[PPM : booking conflict tests]  : Test for tbr once conflict]",
     test_ppm_api_test_tbr_once_booking_conflict_positive},
    {"[PPM : booking conflict tests]  : Test for tbr recurrence conflict]",
     test_ppm_api_test_tbr_recurrence_booking_conflict},
    {"[PPM : booking conflict tests]  : Test for reminder conflict]",
     test_ppm_api_test_reminder_booking_conflict},
    {"[PPM : booking conflict tests]  : Test for record conflict]",
     test_ppm_api_test_record_booking_conflict},
    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_ppm_booking_conflict_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[PPM_Booking_Conflict_Tests]", init_ppm_test_booking_conflict_suit,
        cleanup_ppm_test_booking_conflict_suit, ppm_test_booking_conflict
    };
    return &this_suit_info;
}

