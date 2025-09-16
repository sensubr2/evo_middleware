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
#include "apievent.h"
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

static PPM_API_CLIENT_HANDLE g_ppm_pdl_client_handle = PPM_API_INVALID_HANDLE;

/*---------------------------------------------------------------------------*/
/* suit init */
static int init_ppm_test_pdl_suit(void)
{
    int retVal = 0;

    PPM_Init();

    if (PPM_API_STATUS_OK !=
        PPM_API_RegisterClient("PPM_TEST_PDL", &g_ppm_pdl_client_handle))
    {
        retVal = 1;
    }

    printf("PPM PDL test suit init status : [%d]\n", retVal);

    return retVal;
}

/*---------------------------------------------------------------------------*/
/* suit cleanup */
static int cleanup_ppm_test_pdl_suit(void)
{
    int retVal = 0;

    if (PPM_API_STATUS_OK != PPM_API_UnRegisterClient(g_ppm_pdl_client_handle))
    {
        retVal = 1;
    }
    else
    {
        /* Unregister client is successfull */
        g_ppm_pdl_client_handle = PPM_API_INVALID_HANDLE;
    }

    return retVal;
}

static unsigned char g_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
static uint32_t g_identifier = 0;
static uint32_t g_data1 = 0;
static uint32_t g_data2 = 0;
static PPM_API_SESSION_NOTIFICATION_REASON  g_session_reason = 0;
static PPM_API_SESSION_TYPE g_session_type = 0;


PPM_API_STATUS this_suit_ppm_notification_listener(PPM_API_NOTIFICATION_PAYLOAD  *payload)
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

void test_ppm_pdl_msp_init(void)
{
    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK, PPM_LocalAgent_MSPInit());

    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK,
                    PPM_API_RegisterNotificationListener(g_ppm_pdl_client_handle,
                                                         this_suit_ppm_notification_listener))
}

extern void MSP_Mock_Notification(MSP_NOTIFY_REASON reason);

void test_ppm_pdl_msp_notifications(void)
{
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
}

void test_ppm_pdl_msp_create_session(void)
{
    PPM_INT_PARAMS int_params = { 0 };
    XPROGRAM_ID xprogram_id = 99;
    PPM_COMMON_REQUEST_PARAMS common_params = { 0 };
    PPM_API_SESSION_CONFIG session_config = { 0 };

    int_params.req_params.add = &common_params;
    common_params.session_config = &session_config;

    int_params.target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
    int_params.request_type = PPM_API_REQUEST_OPERATION_TYPE_ADD;

    session_config.session_type = PPM_API_SESSION_TYPE_DOWNLOAD;
    session_config.cfg.download.start_type = PPM_API_SESSION_START_TYPE_IMMEDIATE;
    session_config.cfg.download.queue_option = PPM_API_SESSION_QUEUE_OPTION_ADD_TO_TOP;
    session_config.cfg.download.config_info = PPM_API_RESERVE_DISK_ON_START_FLAG;

    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK,
                    PPM_LocalAgent_MSPCreateSession(&int_params, xprogram_id));
}

void test_ppm_pdl_msp_uninit(void)
{
    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK, PPM_LocalAgent_MSPTerminate());
}

void test_ppm_cd_events(void)
{
    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK,
                    PPM_API_PostExtEvent(EV_UMS_SRS_ACTION_REQUEST, NULL, 0));

    CU_ASSERT_EQUAL(PPM_INT_STATUS_OK,
                    PPM_API_PostExtEvent(EV_UMS_CDS_ACTION_REQUEST, NULL, 0));
}

/*---------------------------------------------------------------------------*/
static CU_TestInfo ppm_pdl_tests[] = {
    {"[PPM : PDL tests]  : Test MSP init]",
     test_ppm_pdl_msp_init},
    {"[PPM : PDL tests]  : Test MSP notifications]",
     test_ppm_pdl_msp_notifications},
    {"[PPM : PDL tests]  : Test MSP create session]",
     test_ppm_pdl_msp_create_session},
    {"[PPM : PDL tests]  : Test MSP Uninitialize]",
     test_ppm_pdl_msp_uninit},
#ifdef FEATURE_UPNP_MEDIASERVER
    {"[PPM : CD tests]  : Test CD events", test_ppm_cd_events},
#endif
    CU_TEST_INFO_NULL
};

CU_SuiteInfo *get_ppm_pdl_tests(void)
{
    static CU_SuiteInfo this_suit_info =
        { "[PPM_PDL_Tests]", init_ppm_test_pdl_suit,
        cleanup_ppm_test_pdl_suit, ppm_pdl_tests
    };
    return &this_suit_info;
}

