/*
 * =====================================================================================
 *
 *       Filename:  ppm_test_pdl.c
 *
 *    Description:  PDL / MSP unit tests
 *
 *        Version:  1.0
 *        Created:  02/05/2014 02:42:49 PM
 *       Revision:  none
 *       Compiler:  gcc
 *
 *         Author:  shrinivas k,
 *   Organization:
 *
 * =====================================================================================
 */
#include <string.h>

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

#define MW_CORE
/* MSP Headers */
#include "mspif.h"

/* API includes */
#include "apippm.h"

#include "ppm_internal.h"

#include "Basic.h"

#define VALIDATE_INVALID_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE == (hndl))

#define VALIDATE_HANDLE(hndl)   \
    CU_ASSERT(PPM_API_INVALID_HANDLE != (hndl))

static PPM_API_CLIENT_HANDLE g_ppm_session_control_client_handle = PPM_API_INVALID_HANDLE;

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_ppm_test_session_control_suit(void)
{
    int retVal = 0;

    PPM_Init();

    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("PPM_TEST_SESSION_CONTROL",
                               &g_ppm_session_control_client_handle))
    {
        retVal = 1;
    }

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_ppm_test_session_control_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(g_ppm_session_control_client_handle))
    {
        retVal = 1;
    }
    else
    {
        /* Unregister client is successfull */
        g_ppm_session_control_client_handle = PPM_API_INVALID_HANDLE;
    }

    return retVal;
}

static unsigned char g_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
static uint32_t g_identifier = 0;
static uint32_t g_data1 = 0;
static uint32_t g_data2 = 0;
static PPM_API_SESSION_NOTIFICATION_REASON  g_session_reason = 0;
static PPM_API_SESSION_TYPE g_session_type = 0;

static PPM_API_STATUS this_suit_ppm_notification_listener(PPM_API_NOTIFICATION_PAYLOAD  *payload)
{
    if (PPM_API_NOTIFICATION_TYPE_SESSION_STATUS == payload->type)
    {
        strcpy(g_content_identifier, payload->payload.session_payload.content_identifier);
        g_identifier = payload->payload.session_payload.identifier;
        g_session_type = payload->payload.session_payload.session_type;
        g_session_reason = payload->payload.session_payload.reason;
        g_data1 = payload->payload.session_payload.data.data1;
        g_data2 = payload->payload.session_payload.data.data2;
    }
}

void test_ppm_session_control_init(void)
{
    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK, PPM_LocalAgent_MSPInit());

    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK,
                    PPM_API_RegisterNotificationListener(g_ppm_session_control_client_handle,
                                                         this_suit_ppm_notification_listener))
}

extern void MSP_Mock_Notification(MSP_NOTIFY_REASON reason);

void test_ppm_session_control_notifications(void)
{
#if 0
    LOCATOR xloc = { 0 };

    MSP_Mock_Notification(E_MSP_NOTIFY_SESSION_STARTED);

    CU_ASSERT_EQUAL(g_identifier, 1);
    CU_ASSERT_EQUAL(g_session_reason, PPM_API_SESSION_STATUS_STARTED);
    CU_ASSERT_EQUAL(g_data1, 1);
    CU_ASSERT_EQUAL(g_session_type, PPM_API_SESSION_TYPE_DOWNLOAD);
    printf("content identifier = [%s]\n", g_content_identifier);

    MSP_Mock_Notification(E_MSP_NOTIFY_SESSION_STOPPED);

    CU_ASSERT_EQUAL(g_identifier, 1);
    CU_ASSERT_EQUAL(g_session_reason, PPM_API_SESSION_STATUS_STOPPED);
    CU_ASSERT_EQUAL(g_data1, PPM_API_SESSION_ERROR_INVALID_URL);
    CU_ASSERT_EQUAL(g_session_type, PPM_API_SESSION_TYPE_DOWNLOAD);
    printf("content identifier = [%s]\n", g_content_identifier);

    MSP_Mock_Notification(E_MSP_NOTIFY_SESSION_PROGRESS);

    CU_ASSERT_EQUAL(g_identifier, 1);
    CU_ASSERT_EQUAL(g_session_reason, PPM_API_SESSION_STATUS_PROGRESS);
    CU_ASSERT_EQUAL(g_data1, 19);
    CU_ASSERT_EQUAL(g_data2, 65);
    CU_ASSERT_EQUAL(g_session_type, PPM_API_SESSION_TYPE_DOWNLOAD);
#endif
}

/*---------------------------------------------------------------------------*/
static PPM_API_REQUEST_HANDLE g_response_sc_start_req_handle = PPM_API_INVALID_HANDLE;
static PPM_API_STATUS
ppm_response_session_control_pdl_resume_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                    void *user_tag,
                                    PPM_API_STATUS status,
                                    PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT((int)user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_response_sc_start_req_handle = request_handle;

    return (PPM_API_STATUS_OK);
}

void test_ppm_session_control_pdl_resume(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_params[7] = {{0}};
    uint32_t ii = 0;
    LOCATOR loc = { 0 };
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_ppm_session_control_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* item idex is 0 by default */
    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    ppm_params[ii].params.content_identifier = ci;
    ii++;

    session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_START;
    session_control.data.start_option = PPM_API_SESSION_START_OPTION_START_NOW;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
    ppm_params[ii].params.session_control = &session_control;
    ii++;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    ppm_params[ii].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    ii++;

    CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

    status = PPM_API_SetParameters(request_handle, ii, ppm_params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, (void *)4321,
                               ppm_response_session_control_pdl_resume_clbk);

    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_response_sc_start_req_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
static PPM_API_REQUEST_HANDLE g_response_sc_pause_req_handle = PPM_API_INVALID_HANDLE;
static PPM_API_STATUS
ppm_response_session_control_pdl_pause_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                    void *user_tag,
                                    PPM_API_STATUS status,
                                    PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT((int)user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_response_sc_pause_req_handle = request_handle;

    return (PPM_API_STATUS_OK);
}

void test_ppm_session_control_pdl_pause(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_params[7] = {{0}};
    uint32_t ii = 0;
    LOCATOR loc = { 0 };
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_ppm_session_control_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* item idex is 0 by default */
    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    ppm_params[ii].params.content_identifier = ci;
    ii++;

    session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_SUSPEND;
    session_control.data.start_option = PPM_API_SESSION_SUSPEND_REASON_STOPPED_BY_USER;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
    ppm_params[ii].params.session_control = &session_control;
    ii++;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    ppm_params[ii].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    ii++;

    CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

    status = PPM_API_SetParameters(request_handle, ii, ppm_params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, (void *)4321,
                               ppm_response_session_control_pdl_pause_clbk);

    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_response_sc_pause_req_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

void test_ppm_session_control_pdl_pause_credit_insufficient(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_params[7] = {{0}};
    uint32_t ii = 0;
    LOCATOR loc = { 0 };
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_ppm_session_control_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* item idex is 0 by default */
    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    ppm_params[ii].params.content_identifier = ci;
    ii++;

    session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_SUSPEND;
    session_control.data.start_option = PPM_API_SESSION_SUSPEND_REASON_INSUFFICIENT_CREDIT;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
    ppm_params[ii].params.session_control = &session_control;
    ii++;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    ppm_params[ii].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    ii++;

    CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

    status = PPM_API_SetParameters(request_handle, ii, ppm_params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, (void *)4321,
                               ppm_response_session_control_pdl_pause_clbk);

    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_response_sc_pause_req_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
static PPM_API_REQUEST_HANDLE g_response_sc_destroy_req_handle = PPM_API_INVALID_HANDLE;
static PPM_API_STATUS
ppm_response_session_control_pdl_destroy_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                    void *user_tag,
                                    PPM_API_STATUS status,
                                    PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT((int)user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_response_sc_destroy_req_handle = request_handle;

    return (PPM_API_STATUS_OK);
}

void test_ppm_session_control_pdl_destroy(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_params[7] = {{0}};
    uint32_t ii = 0;
    LOCATOR loc = { 0 };
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_ppm_session_control_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* item idex is 0 by default */
    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER;
    ppm_params[ii].params.content_identifier = ci;
    ii++;

    session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_STOP;
    session_control.data.start_option = PPM_API_SESSION_STOP_OPTION_NORMAL;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
    ppm_params[ii].params.session_control = &session_control;
    ii++;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    ppm_params[ii].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    ii++;

    CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

    status = PPM_API_SetParameters(request_handle, ii, ppm_params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, (void *)4321,
                               ppm_response_session_control_pdl_destroy_clbk);

    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_response_sc_destroy_req_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
static PPM_API_REQUEST_HANDLE g_response_sc_enable_all_req_handle = PPM_API_INVALID_HANDLE;
static PPM_API_STATUS
ppm_response_session_control_enable_all_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                    void *user_tag,
                                    PPM_API_STATUS status,
                                    PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT((int)user_tag == 4321);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_response_sc_enable_all_req_handle = request_handle;

    return (PPM_API_STATUS_OK);
}

void test_ppm_session_control_enable_all(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_params[7] = {{0}};
    uint32_t ii = 0;
    LOCATOR loc = { 0 };
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_ppm_session_control_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);


    session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_ENABLE_ALL;

    /* item idex is 0 by default */
    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
    ppm_params[ii].params.session_control = &session_control;
    ii++;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    ppm_params[ii].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    ii++;

    CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

    status = PPM_API_SetParameters(request_handle, ii, ppm_params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, (void *)4321,
                               ppm_response_session_control_enable_all_clbk);

    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_response_sc_enable_all_req_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
static PPM_API_REQUEST_HANDLE g_response_sc_disable_all_req_handle = PPM_API_INVALID_HANDLE;
static PPM_API_STATUS
ppm_response_session_control_disable_all_clbk(PPM_API_REQUEST_HANDLE request_handle,
                                    void *user_tag,
                                    PPM_API_STATUS status,
                                    PPM_API_RESPONSE_EXTRA_INFO *extra_info)
{
    CU_ASSERT((int)user_tag == 1965);
    CU_ASSERT(request_handle != PPM_API_INVALID_HANDLE);
    CU_ASSERT(status == PPM_API_STATUS_OK);
    g_response_sc_disable_all_req_handle = request_handle;

    return (PPM_API_STATUS_OK);
}

void test_ppm_session_control_disable_all(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_params[7] = {{0}};
    uint32_t ii = 0;
    LOCATOR loc = { 0 };
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };
    char ci[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };       // content identifier

    loc.loc_type = LOCATOR_TYPE_XTV_EVENT;
    loc.loc.xtv_prog_id = 1;

    CU_ASSERT(OK == LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, ci));

    status =
        PPM_API_CreateRequest(g_ppm_session_control_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* item idex is 0 by default */
    session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_DISABLE_ALL;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
    ppm_params[ii].params.session_control = &session_control;
    ii++;

    ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_TARGET_TYPE;
    ppm_params[ii].params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    ii++;

    CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

    status = PPM_API_SetParameters(request_handle, ii, ppm_params);
    CU_ASSERT(PPM_API_STATUS_OK == status);

    status =
        PPM_API_ExecuteRequest(request_handle, (void *)1965,
                               ppm_response_session_control_disable_all_clbk);

    CU_ASSERT(PPM_API_STATUS_OK == status);

    /* Wait for processing time */
    OSTimeDly(10);
    CU_ASSERT(g_response_sc_disable_all_req_handle ==
              request_handle);

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
/* INVALID REQUESTS */
void test_ppm_session_control_param_range_check(void)
{
    PPM_API_REQUEST_HANDLE request_handle = PPM_API_INVALID_HANDLE;
    PPM_API_STATUS status = PPM_API_STATUS_NOT_OK;
    PPM_API_PARAMETER ppm_params[7] = {{0}};
    uint32_t ii = 0;
    PPM_API_SESSION_CONTROL_DATA session_control = { 0 };

    status =
        PPM_API_CreateRequest(g_ppm_session_control_client_handle,
                              PPM_API_REQUEST_OPERATION_TYPE_SESSION_CONTROL,
                              &request_handle);

    CU_ASSERT(PPM_API_STATUS_OK == status);
    VALIDATE_HANDLE(request_handle);

    /* 01. NULL PPM_API_SESSION_CONTROL */
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_NONE;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = NULL;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 02. Invalid PPM_API_SESSION_CONTROL_TYPE LL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_NONE;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 03. Invalid PPM_API_SESSION_CONTROL_TYPE UL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_LAST;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 04. Invalid PPM_API_SESSION_START_OPTION LL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_START;
        session_control.data.start_option = PPM_API_SESSION_START_OPTION_NONE;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 05. Invalid PPM_API_SESSION_START_OPTION UL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_START;
        session_control.data.start_option = PPM_API_SESSION_START_OPTION_LAST;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 06. Invalid PPM_API_SESSION_PAUSE_OPTION LL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_SUSPEND;
        session_control.data.start_option = PPM_API_SESSION_SUSPEND_REASON_UNKNOWN - 1;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 07. Invalid PPM_API_SESSION_PAUSE_OPTION UL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_SUSPEND;
        session_control.data.start_option = PPM_API_SESSION_SUSPEND_REASON_LAST;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 08. Invalid PPM_API_SESSION_STOP_OPTION LL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_STOP;
        session_control.data.start_option = PPM_API_SESSION_STOP_OPTION_START;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    /* 09. Invalid PPM_API_SESSION_STOP_OPTION UL*/
    {
        memset (ppm_params, 0x00, sizeof(ppm_params));
        ii = 0;

        session_control.operation_type = PPM_API_SESSION_CONTROL_TYPE_STOP;
        session_control.data.start_option = PPM_API_SESSION_STOP_OPTION_END;

        /* item idex is 0 by default */
        ppm_params[ii].parameter_type = PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA;
        ppm_params[ii].params.session_control = &session_control;
        ii++;

        CU_ASSERT(ii < (sizeof(ppm_params)/ sizeof(ppm_params[0])));

        status = PPM_API_SetParameters(request_handle, ii, ppm_params);
        CU_ASSERT_FATAL(PPM_API_STATUS_INVALID_PARAMETER == status);
    }

    status = PPM_API_DestroyRequest(request_handle);
    CU_ASSERT(PPM_API_STATUS_OK == status);
}

/*---------------------------------------------------------------------------*/
static CU_TestInfo ppm_session_control_tests[] = {
    {"[PPM : SC tests]  : Test MSP notifications]",
     test_ppm_session_control_notifications},
    {"[PPM : SC tests]  : Test MSP resume session]",
     test_ppm_session_control_pdl_resume},
    {"[PPM : SC tests]  : Test MSP pause session]",
     test_ppm_session_control_pdl_pause},
    {"[PPM : SC tests]  : Test MSP pause session credit insufficient]",
     test_ppm_session_control_pdl_pause_credit_insufficient},
    {"[PPM : SC tests]  : Test MSP destroy session]",
     test_ppm_session_control_pdl_destroy},
    {"[PPM : SC tests]  : Test MSP enable all sessions]",
     test_ppm_session_control_enable_all},
    {"[PPM : SC tests]  : Test MSP disable all sessions]",
     test_ppm_session_control_disable_all},
    {"[PPM : SC tests]  : Test SC param range check]",
     test_ppm_session_control_param_range_check},

    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_ppm_session_control_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[PPM_Session_Control_Tests]", init_ppm_test_session_control_suit,
        cleanup_ppm_test_session_control_suit, ppm_session_control_tests
    };
    return &this_suit_info;
}

