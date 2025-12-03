/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iris-sdk
*  Task/Module Name    : iris-wrapper-evo\test
*  File Name           : iris-impl-testsuite-nwm.c
*  Author              :
*  Originated          :
*  Description         : This test suite tests the evolution implementation of
*                        iris-mpl-nwm network monitor interface
*
******************************************************************************/

/* standard C library includes */

/* Internal headerfile added for logging purpose */

/* Interface of implementation under test */
#include "iris-mpl-nwm.h"
#include "iris-mpl-nwm-impl.h"
#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static uint32_t f_irisi_impl_nwm_test_cb_rcvd_count = 0U;

/*@brief state variable to store current status of network connection*/
static IRIS_MPL_NWM_NW_STATUS f_irisi_impl_nwm_test_conn_status = IRIS_MPL_NWM_NW_STATUS_UNKNOWN;

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/**
 * @brief Connection update callback to receive connection uodates
 */
static void irisi_impl_test_nwm_ConnUpdateCallback(uint32_t client_id,
                                                IRIS_MPL_NWM_USER_TAG user_tag,
                                                IRIS_MPL_NWM_NW_STATUS conn_status)
{
    TEST_LOG_INFO("Connection Update CB Received: client_id[0x%x] user_tag[0x%x] conn_status[%u]",
                                                client_id,
                                                user_tag,
                                                conn_status);

    /*Set connection status*/
    f_irisi_impl_nwm_test_conn_status = conn_status;

    /*Increment cb received count*/
    f_irisi_impl_nwm_test_cb_rcvd_count++;
}

/* ========================================================================= */
/*                          TEST ENTRY FUNCTIONS                             */
/* ========================================================================= */
/**
 * @brief Suite03_Test01: DAI-MPL-NWM init and term Validation
 */
static void IRIS_MPL_NWM_T01_Init_Term(void)
{
    IRIS_IMPL_STATUS status;

    TEST_LOG_MIL("===================================================");
    TEST_LOG_MIL("========== IRIS_MPL_NWM_T01_Init_Term ==========");
    TEST_LOG_MIL("===================================================");

    TEST_LOG_MIL("Initialising NWM Mpl Interface 1st time..");
    status = IRIS_MPL_NWM_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    TEST_LOG_INFO("Initialising NWM Mpl Interface 2nd time..");
    status = IRIS_MPL_NWM_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    TEST_LOG_INFO("Terminating NWM Mpl Interface 1st time..");
    status = IRIS_MPL_NWM_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    TEST_LOG_INFO("Terminating NWM Mpl Interface 2nd time..");
    status = IRIS_MPL_NWM_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
}

/**
 * @brief Suite03_Test01: DAI-MPL-NWM negative test cases and error scenarios
 */
static void IRIS_MPL_NWM_T02_Verify_Errors(void)
{
    IRIS_IMPL_STATUS status;
    IRIS_MPL_STATUS mpl_status;
    uint16_t c_idx;
    IRIS_MPL_NWM_CLIENT_H client_handle[IRIS_MPL_NWM_MAX_NUM_CLIENTS+1];
    IRIS_MPL_NWM_CLIENT_H l_clnt_handle;
    IRIS_IMPL_STATUS check_status;

    TEST_LOG_MIL("=======================================================");
    TEST_LOG_MIL("========== IRIS_MPL_NWM_T02_Verify_Errors ==========");
    TEST_LOG_MIL("=======================================================");

    /*Terminate before init and expect error*/
    TEST_LOG_MIL("Terminating NWM Mpl Interface without init..");
    status = IRIS_MPL_NWM_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_FAILED);

    /*Register client before init and expect not initialized status*/
    TEST_LOG_MIL("Register client before init and expect not initialized status..");
    mpl_status = IRIS_MPL_NWM_RegisterNwUpdateListener(10, 0, NULL, NULL);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_NOT_READY);

    /*Un Register client before init and expect not initialized status*/
    TEST_LOG_MIL("UnRegister client before init and expect not initialized status..");
    mpl_status = IRIS_MPL_NWM_UnRegisterNwUpdateListener(10);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_NOT_READY);

    /*Initialize MPL Layer*/
    TEST_LOG_MIL("Initializing NWM Mpl Interface..");
    status = IRIS_MPL_NWM_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    /*Register client with NULL cb and expect Inavalid parameter*/
    TEST_LOG_INFO("Register client with NULL cb and expect Inavalid parameter..");
    mpl_status = IRIS_MPL_NWM_RegisterNwUpdateListener(10, 0, NULL, NULL);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_INVALID_PARAM);

    /*Register client with NULL client_handle and expect Inavalid parameter*/
    TEST_LOG_INFO("Register client with NULL cb and expect Inavalid parameter..");
    mpl_status = IRIS_MPL_NWM_RegisterNwUpdateListener(10, 0, irisi_impl_test_nwm_ConnUpdateCallback, NULL);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_INVALID_PARAM);

    /*Unregister Invalid Client and expect invalid param error*/
    TEST_LOG_MIL("Unregister Invalid Client and expect invalid param error..");
    mpl_status = IRIS_MPL_NWM_UnRegisterNwUpdateListener(IRIS_MPL_NWM_ILLEGAL_HANDLE);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_INVALID_PARAM);

    /*Unregister unknown Client and expect error*/
    TEST_LOG_MIL("Unregister unknown Client and expect error..");
    mpl_status = IRIS_MPL_NWM_UnRegisterNwUpdateListener(100);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_FAILURE);

    /*Register Max number of clients and expect list full status*/
    for(c_idx = 0U; c_idx <= IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        /*Manipulate expected status*/
        check_status = (c_idx == IRIS_MPL_NWM_MAX_NUM_CLIENTS) ? IRIS_MPL_STATUS_INTERNAL_ERROR : IRIS_MPL_STATUS_OK;

        TEST_LOG_INFO("Registering client[0x%x] check_status[%u]", c_idx, check_status);
        mpl_status = IRIS_MPL_NWM_RegisterNwUpdateListener(c_idx, 0, irisi_impl_test_nwm_ConnUpdateCallback, &client_handle[c_idx]);
        CU_ASSERT_EQUAL(check_status, mpl_status);
    }

    /*Register with same client_id and expect Error*/
    TEST_LOG_INFO("Register with same client_id and expect Error..");
    mpl_status = IRIS_MPL_NWM_RegisterNwUpdateListener(0, 0, irisi_impl_test_nwm_ConnUpdateCallback, &l_clnt_handle);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_FAILURE);

    /*Unregister all clients*/
    for(c_idx = 0U; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        TEST_LOG_INFO("Unregistering client[0x%x]..", client_handle[c_idx]);
        mpl_status = IRIS_MPL_NWM_UnRegisterNwUpdateListener(client_handle[c_idx]);
        CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_OK);
    }

    /*Get Network stats by passing null and expect error*/
    TEST_LOG_INFO("Get Network stats by passing null and expect error..");
    status = IRIS_MPL_NWM_GetNetworkStats(NULL);
    CU_ASSERT_EQUAL(status, IRIS_MPL_STATUS_INVALID_PARAM);

    /*Terminate MPL Layer*/
    TEST_LOG_MIL("Terminating NWM Mpl Interface..");
    status = IRIS_MPL_NWM_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
}

/**
 * @brief Suite08_Test03: DAI-MPL-NWM Verify Functionality
 */
static void IRIS_MPL_NWM_T03_Functional(void)
{
    IRIS_IMPL_STATUS status;
    IRIS_MPL_STATUS mpl_status;
    IRIS_MPL_NWM_CLIENT_H client_handle;
    IRIS_MPL_NWM_STATS network_stats;

    TEST_LOG_MIL("====================================================");
    TEST_LOG_MIL("========== IRIS_MPL_NWM_T03_Functional ==========");
    TEST_LOG_MIL("====================================================");

    /*Initialize MPL Layer*/
    TEST_LOG_MIL("Initializing NWM Mpl Interface..");
    status = IRIS_MPL_NWM_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    /*Set variables before register*/
    f_irisi_impl_nwm_test_conn_status = IRIS_MPL_NWM_NW_STATUS_UNKNOWN;
    f_irisi_impl_nwm_test_cb_rcvd_count = 0U;

    /*Register listener*/
    TEST_LOG_INFO("Registering client[0x0]..");
    mpl_status = IRIS_MPL_NWM_RegisterNwUpdateListener(0, 0, irisi_impl_test_nwm_ConnUpdateCallback, &client_handle);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_OK);

    /*Check notification received - verify connection type as connected*/
    TEST_LOG_INFO("Check notification received - verify connection type as connected..");
    CU_ASSERT_EQUAL(f_irisi_impl_nwm_test_conn_status, IRIS_MPL_NWM_NW_STATUS_CONNECTED);
    CU_ASSERT_EQUAL(f_irisi_impl_nwm_test_cb_rcvd_count, 1);

    /*UnRegister listener*/
    TEST_LOG_INFO("UnRegistering client[0x0]..");
    mpl_status = IRIS_MPL_NWM_UnRegisterNwUpdateListener(client_handle);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_OK);

    /*Reset variables before register*/
    f_irisi_impl_nwm_test_conn_status = IRIS_MPL_NWM_NW_STATUS_UNKNOWN;
    f_irisi_impl_nwm_test_cb_rcvd_count = 0U;

    /*Get Network Stats*/
    TEST_LOG_INFO("Get Network stats..");
    mpl_status = IRIS_MPL_NWM_GetNetworkStats(&network_stats);
    CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_OK);
    TEST_LOG_INFO("Network Stats: if_type[%u] conn_status[%u] is_ip_acq[%u] ip_add[%s] mac_add[%s] dev_type[%u] ip_status[%u]",
                                            network_stats.nw_interface_type,
                                            network_stats.nw_conn_status,
                                            network_stats.is_ip_acquired,
                                            network_stats.ip_address,
                                            network_stats.mac_address,
                                            network_stats.nw_device_type,
                                            network_stats.nw_ip_status);

    /*Terminate MPL Layer*/
    TEST_LOG_INFO("Terminating NWM Mpl Interface..");
    status = IRIS_MPL_NWM_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
}

/**
 * @brief Suite08_Test04: DAI-MPL-NWM Verify Max Clients Notifications
 */
static void IRIS_MPL_NWM_T04_MaxClients(void)
{
    IRIS_IMPL_STATUS status;
    IRIS_MPL_STATUS mpl_status;
    IRIS_MPL_NWM_CLIENT_H client_handle[IRIS_MPL_NWM_MAX_NUM_CLIENTS];
    uint16_t c_idx;

    TEST_LOG_MIL("====================================================");
    TEST_LOG_MIL("========== IRIS_MPL_NWM_T04_MaxClients ==========");
    TEST_LOG_MIL("====================================================");

    /*Initialize MPL Layer*/
    TEST_LOG_MIL("Initializing NWM Mpl Interface..");
    status = IRIS_MPL_NWM_Init();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);

    /*Set variables before register*/
    f_irisi_impl_nwm_test_conn_status = IRIS_MPL_NWM_NW_STATUS_UNKNOWN;
    f_irisi_impl_nwm_test_cb_rcvd_count = 0U;

    /*Register max clients*/
    for(c_idx = 0U; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        TEST_LOG_INFO("Registering client[0x%x]..", c_idx);
        mpl_status = IRIS_MPL_NWM_RegisterNwUpdateListener(c_idx, 0, irisi_impl_test_nwm_ConnUpdateCallback, &client_handle[c_idx]);
        CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_OK);
    }

    /*Check notification received for all clients - verify connection type as connected*/
    TEST_LOG_INFO("Check notification received for all clients - verify connection type as connected..");
    CU_ASSERT_EQUAL(f_irisi_impl_nwm_test_conn_status, IRIS_MPL_NWM_NW_STATUS_CONNECTED);
    CU_ASSERT_EQUAL(f_irisi_impl_nwm_test_cb_rcvd_count, IRIS_MPL_NWM_MAX_NUM_CLIENTS);

    /*UnRegister all clients*/
    for(c_idx = 0U; c_idx < IRIS_MPL_NWM_MAX_NUM_CLIENTS; c_idx++)
    {
        TEST_LOG_INFO("UnRegistering client[0x%x]..", client_handle[c_idx]);
        mpl_status = IRIS_MPL_NWM_UnRegisterNwUpdateListener(client_handle[c_idx]);
        CU_ASSERT_EQUAL(mpl_status, IRIS_MPL_STATUS_OK);
    }

    /*Reset variables before register*/
    f_irisi_impl_nwm_test_conn_status = IRIS_MPL_NWM_NW_STATUS_UNKNOWN;
    f_irisi_impl_nwm_test_cb_rcvd_count = 0U;

    /*Terminate MPL Layer*/
    TEST_LOG_MIL("Terminating NWM Mpl Interface..");
    status = IRIS_MPL_NWM_Term();
    CU_ASSERT_EQUAL(status, IRIS_IMPL_STATUS_OK);
}

/* Function to add all Tests */
CU_ErrorCode IRIS_IMPL_testsuite_nwm(CU_SuiteInfo *p_suite_info, const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(IRIS_MPL_NWM_T01_Init_Term),
            IRIS_MPL_NWM_T01_Init_Term
        },

        {
            STRINGIZER(IRIS_MPL_NWM_T02_Verify_Errors),
            IRIS_MPL_NWM_T02_Verify_Errors
        },

        {
            STRINGIZER(IRIS_MPL_NWM_T03_Functional),
            IRIS_MPL_NWM_T03_Functional
        },

        {
            STRINGIZER(IRIS_MPL_NWM_T04_MaxClients),
            IRIS_MPL_NWM_T04_MaxClients
        },


    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                            pTestNameFilter,
                                            suite_tests, ARRAY_SIZE(suite_tests));
}

