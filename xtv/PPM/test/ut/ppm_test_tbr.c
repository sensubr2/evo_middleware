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

/* API includes */
#include "apippm.h"

#include "Basic.h"

#define VALIDATE_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE != (hndl))

static PPM_API_CLIENT_HANDLE g_client_handle = PPM_API_INVALID_HANDLE;

static PPM_API_REQUEST_HANDLE g_execution_response_book_tbr_local_request_handle =
    PPM_API_INVALID_HANDLE;

static PPM_API_STATUS
execution_response_book_tbr_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_tbr_check_dest_identifier(PPM_API_REQUEST_HANDLE request_handle,
                                                  void *user_tag,
                                                  PPM_API_STATUS status,
                                                  PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_API_STATUS
execution_response_book_series_local_invalid_status_clbk(
                                            PPM_API_REQUEST_HANDLE request_handle,
                                            void *user_tag,
                                            PPM_API_STATUS status,
                                            PPM_API_RESPONSE_EXTRA_INFO *extra_info);

#ifdef ENABLE_NPVR_SUPPORT
PPM_API_REQUEST_HANDLE g_execution_response_BookForRecord_nPVR_TBR_request_handle =
    PPM_API_INVALID_HANDLE;

PPM_API_REQUEST_HANDLE g_execution_response_update_nPVR_TBR_request_handle =
    PPM_API_INVALID_HANDLE;

PPM_API_REQUEST_HANDLE g_execution_response_cancel_nPVR_TBR_request_handle =
    PPM_API_INVALID_HANDLE;

static uint8_t f_ppm_test_tbr_content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
#endif /* ENABLE_NPVR_SUPPORT */

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_ppm_test_tbr_suit(void)
{
    int retVal = 0;
    PPM_Init();
    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("PPM_TEST_TBR", &g_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_ppm_test_tbr_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(g_client_handle))
        retVal = 1;

    return retVal;
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_BookForOnceManualRecord_Local(void)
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
                               execution_response_book_tbr_local_clbk);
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

    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_BookForOnceManualRecord_check_dest_identifier(void)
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
                               execution_response_book_tbr_check_dest_identifier);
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

    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_BookForRecurringManualRecord_Local(void)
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
    tbr_info.time_freq_info.week_days_mask = 0x01;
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
                               execution_response_book_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_BookForRecurringManualRecord_check_dest_identifier(void)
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
    tbr_info.time_freq_info.week_days_mask = 0x01;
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
                               execution_response_book_tbr_check_dest_identifier);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
void test_ppm_api_execute_request_cancel_single_tbr(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE;
    params[0].params.cancellation_type = PPM_API_CANCELLATION_TYPE_DELETE_ITEM;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 67;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cont_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_cancel_recurring_tbr(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = "GCL:seriesid://726~signupid://3";
    CU_GROUP_CONTENT_REF cont_ref = {0};
    unsigned long signup_id = 0;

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

    signup_id = 15;
    cont_ref.signup_id = &signup_id;
//    CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_GROUP,
//        (void*)(&cont_ref), cont_id, sizeof(CU_GROUP_CONTENT_REF));

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cont_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_cancel_recurring_tbr_xtvloc(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = "PEL:PVR://7";
    CU_GROUP_CONTENT_REF cont_ref = {0};
    unsigned long signup_id = 0;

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

    signup_id = 15;
    cont_ref.signup_id = &signup_id;
//    CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, CU_CONTENT_TYPE_GROUP,
//        (void*)(&cont_ref), cont_id, sizeof(CU_GROUP_CONTENT_REF));

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cont_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);

    /* Validate response is received */
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_update_tbr_collection_title(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = "GCL:seriesid://726~signupid://4";
    PPM_API_STRING collection_title = {0};
    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_COLLECTION_TITLE;
    params[0].params.collection_title.pString = "New Collection";
    params[0].params.collection_title.string_len = strlen("New Collection");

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
                               execution_response_book_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_update_tbr_max_collection_events(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = "GCL:seriesid://726~signupid://5";

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS;
    params[0].params.max_collection_events = 54;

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
                               execution_response_book_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_update_tbr_last_viewed_position(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[3] = {{0}};
    LOCATOR loc = {0};
    unsigned char cont_id[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION;
    params[0].params.last_viewed_position = 446;

    params[1].item_indx = 0;
    params[1].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    params[1].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 75;
    LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, cont_id);
    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[2].params.content_identifier = cont_id;

    status = PPM_API_SetParameters(request_handle, 3, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 4321,
                               execution_response_book_tbr_local_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_execution_response_book_tbr_local_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_tbr_local_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                       void *user_tag,
                                       PPM_API_STATUS status,
                                       PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_book_tbr_local_request_handle = request_handle;
}

/*------------------------------------------------------------------------*/
static PPM_API_STATUS
execution_response_book_tbr_check_dest_identifier(PPM_API_REQUEST_HANDLE request_handle,
                                                  void *user_tag,
                                                  PPM_API_STATUS status,
                                                  PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    CU_ASSERT(extra_info->type == PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER);
    printf("\n execution_response_book_tbr_check_dest_identifier :dest identifier : %s\n",
        extra_info->info.dest_identifier);
    g_execution_response_book_tbr_local_request_handle = request_handle;
}

#ifdef ENABLE_NPVR_SUPPORT
/*---------------------------------------------------------------------------*/

static PPM_API_STATUS
execution_response_BookForRecord_nPVR_TBR_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_BookForRecord_nPVR_TBR_request_handle = request_handle;

    memset(f_ppm_test_tbr_content_id, 0x0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    if((NULL != extra_info) &&
       (PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER == extra_info->type) &&
       (NULL != extra_info->info.dest_identifier))
    {
        memcpy(f_ppm_test_tbr_content_id, extra_info->info.dest_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    }
    else
    {
        memcpy(f_ppm_test_tbr_content_id, "PEP:dummyuri", strlen("PEP:dummyuri"));
    }
}

static PPM_API_STATUS
execution_response_Update_nPVR_TBR_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_update_nPVR_TBR_request_handle = request_handle;
}

static PPM_API_STATUS
execution_response_cancel_nPVR_TBR_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                             void *user_tag,
                                             PPM_API_STATUS status,
                                             PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT(user_tag == 1234);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_execution_response_cancel_nPVR_TBR_request_handle = request_handle;
}

void test_ppm_api_execute_request_BookForRecord_nPVR_TBR(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = { 0 };
    PPM_API_TBR_INFO tbr_info = {0};
    PPM_API_STRING title_string;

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

    title_string.pString = "Service_1";
    title_string.string_len = strlen("Service_1");

    tbr_info.duration = 3600;
    tbr_info.start_date_time = 1378191913;
    tbr_info.time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
    tbr_info.title = &title_string;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
    params[2].params.tbr_info = &tbr_info;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[3].params.keep = false;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[4].params.content_identifier = "LSL:DVB://123.456.789";

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[5].params.content_identifier = PPM_API_BOOKING_STRATEGY_TIMEBASE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[6].params.ignore_conflict = false;

    params[7].item_indx = 0;
    params[7].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[7].params.lock = true;

    status = PPM_API_SetParameters(request_handle, 8, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForRecord_nPVR_TBR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForRecord_nPVR_TBR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_UpdateRecord_nPVR_TBR(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = { 0 };
    PPM_API_TBR_INFO tbr_info = {0};
    PPM_API_STRING title_string;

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

    title_string.pString = "Service_1";
    title_string.string_len = strlen("Service_1");

    tbr_info.duration = 3600;
    tbr_info.start_date_time = 1378191913;
    tbr_info.time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
    tbr_info.title = &title_string;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
    params[2].params.tbr_info = &tbr_info;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[3].params.keep = false;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[4].params.content_identifier = "LSL:DVB://123.456.789";

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[5].params.content_identifier = PPM_API_BOOKING_STRATEGY_TIMEBASE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[6].params.ignore_conflict = false;

    params[7].item_indx = 0;
    params[7].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[7].params.lock = false;

    status = PPM_API_SetParameters(request_handle, 8, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForRecord_nPVR_TBR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForRecord_nPVR_TBR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_tbr_content_id;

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
                               execution_response_Update_nPVR_TBR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_TBR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_tbr_content_id;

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
                               execution_response_Update_nPVR_TBR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_TBR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_UPDATE,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_tbr_content_id;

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
                               execution_response_Update_nPVR_TBR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_update_nPVR_TBR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_api_execute_request_cancelRecord_nPVR_TBR(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER params[8] = { 0 };
    PPM_API_TBR_INFO tbr_info = {0};
    PPM_API_STRING title_string;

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

    title_string.pString = "Service_1";
    title_string.string_len = strlen("Service_1");

    tbr_info.duration = 3600;
    tbr_info.start_date_time = 1378191913;
    tbr_info.time_freq_info.time_frequency_type = PPM_API_TBR_FREQUENCY_TYPE_DAILY;
    tbr_info.title = &title_string;

    params[2].item_indx = 0;
    params[2].parameter_type = PPM_API_PARAMETER_TYPE_TBR_INFO;
    params[2].params.tbr_info = &tbr_info;

    params[3].item_indx = 0;
    params[3].parameter_type = PPM_API_PARAMETER_TYPE_KEEP_OPTION;
    params[3].params.keep = false;

    params[4].item_indx = 0;
    params[4].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[4].params.content_identifier = "LSL:DVB://123.456.789";

    params[5].item_indx = 0;
    params[5].parameter_type = PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY;
    params[5].params.content_identifier = PPM_API_BOOKING_STRATEGY_TIMEBASE;

    params[6].item_indx = 0;
    params[6].parameter_type = PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT;
    params[6].params.ignore_conflict = false;

    params[7].item_indx = 0;
    params[7].parameter_type = PPM_API_PARAMETER_TYPE_LOCK_OPTION;
    params[7].params.lock = false;

    status = PPM_API_SetParameters(request_handle, 8, &params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, 1234,
                               execution_response_BookForRecord_nPVR_TBR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_BookForRecord_nPVR_TBR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_CreateRequest(g_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_CANCEL,
                              &request_handle);

    params[0].item_indx = 0;
    params[0].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    params[0].params.content_identifier = f_ppm_test_tbr_content_id;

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
                               execution_response_cancel_nPVR_TBR_clbk);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(300);
    CU_ASSERT(g_execution_response_cancel_nPVR_TBR_request_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}
#endif /* ENABLE_NPVR_SUPPORT */

/*---------------------------------------------------------------------------*/
static CU_TestInfo ppm_test_tbr[] = {
    {"[PPM : TBR tests]  : Test for once manual record]",
     test_ppm_api_execute_request_BookForOnceManualRecord_Local},
    {"[PPM : TBR tests]  : Test for once manual record for dest identifier]",
     test_ppm_api_execute_request_BookForOnceManualRecord_check_dest_identifier},
    {"[PPM : TBR tests]  : Test for recurring manual record]",
     test_ppm_api_execute_request_BookForRecurringManualRecord_Local},
    {"[PPM : TBR tests]  : Test for recurring manual record for dest identifier]",
     test_ppm_api_execute_request_BookForRecurringManualRecord_check_dest_identifier},
     {"[PPM : TBR tests]  : Test for cancel single tbr event]",
     test_ppm_api_execute_request_cancel_single_tbr},
    {"[PPM : TBR tests]  : Test for cancel recurring tbr]",
    test_ppm_api_execute_request_cancel_recurring_tbr},
    {"[PPM : TBR tests]  : Test for update tbr collection title]",
     test_ppm_api_execute_request_update_tbr_collection_title},
    {"[PPM : TBR tests]  : Test for update max collection events]",
     test_ppm_api_execute_request_update_tbr_max_collection_events},
    {"[PPM : TBR tests]  : Test for update last viewed position]",
     test_ppm_api_execute_request_update_tbr_last_viewed_position},
    {"[PPM : TBR tests]  : Test TBR delete with XTV Loc",
     test_ppm_api_execute_request_cancel_recurring_tbr_xtvloc},
#ifdef ENABLE_NPVR_SUPPORT
    {"[PPM : TBR tests] : test_ppm_api_execute_request_BookForRecord_nPVR_TBR", 
     test_ppm_api_execute_request_BookForRecord_nPVR_TBR},
    {"[PPM : TBR tests] : test_ppm_api_execute_request_UpdateRecord_nPVR_TBR", 
     test_ppm_api_execute_request_UpdateRecord_nPVR_TBR},
    {"[PPM : TBR tests] : test_ppm_api_execute_request_cancelRecord_nPVR_TBR", 
     test_ppm_api_execute_request_cancelRecord_nPVR_TBR},
#endif /* ENABLE_NPVR_SUPPORT */
    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_ppm_tbr_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[PPM_TBR_Tests]", init_ppm_test_tbr_suit,
        cleanup_ppm_test_tbr_suit, ppm_test_tbr
    };
    return &this_suit_info;
}

