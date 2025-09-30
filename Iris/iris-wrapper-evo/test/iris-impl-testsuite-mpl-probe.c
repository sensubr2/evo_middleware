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
*  Project Name        :  IRIS-IMPL
*  Task/Module Name    :  test
*  File Name           :  iris-mpl-testsuite-mpl-probe.c
*  Author              :
*  Originated          :
*  Description         :
*
******************************************************************************/

#include "iris-mpl-infra-probe-impl.h"
#include "iris-impl-test-suite.h"

/* ========================================================================= */
/*                      STATIC and GLOBAL VARIABLES                          */
/* ========================================================================= */
static bool f_iris_impl_test_probe_cb_rcvd = false;

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_TEST_PROBE_MAX_SER             3

#define IRIS_IMPL_TEST_PROBE_RESET_DATA()\
{\
    f_iris_impl_test_probe_cb_rcvd = false;\
}

/*@brief Probe to print Live Tune Info - Replica of DAI_PROBE_LIVE_TUNE_INFO() Macro*/
#define MPL_PROBE_LIVE_TUNE_INFO(onid, tsid, sid, srv_check_enabled, service_type, sat_frontend, mode)\
{\
    TEST_LOG_MIL("@MPL_PROBE@ Live tune [onid=%05u, tsid=%05u, sid=%05u] [%s Service] mode[%s] satFrontEnd[%s] daiSrvCheck[%s]",\
                                        onid, tsid, sid,\
                                        (service_type ? "DAI Enabled " : "DAI Disabled"),\
                                        (mode == E_IRIS_MPL_PROBE_LIVE_OPERATION_MODE_SOFTWARE ? "SW" :\
                                         mode == E_IRIS_MPL_PROBE_LIVE_OPERATION_MODE_HARDWARE ? "HW" :\
                                         mode == E_IRIS_MPL_PROBE_LIVE_OPERATION_MODE_HYBRID ? "HYD" : "NONE"),\
                                        (sat_frontend ? "Enabled" : "Disabled"),\
                                        (srv_check_enabled ? "Enabled" : "Disabled"));\
}

/*@brief Probe to print D1 DES Start - Replica of DAI_PROBE_D1_DES_START() Macro*/
#define MPL_PROBE_D1_DES_START(is_cache_data_in_probe, updates_rcvd, scd_srv_cnt)\
{\
    TEST_LOG_MIL("@MPL_PROBE@ *** SCD Service Details Start ***");\
    TEST_LOG_MIL("@MPL_PROBE@ Table[NIT] Descriptor[0xD1] - Service count[%u] Updates received[%u]", scd_srv_cnt, updates_rcvd);\
    TEST_LOG_MIL("@MPL_PROBE@ |=======================|");\
    TEST_LOG_MIL("@MPL_PROBE@ |%-3s %-5s %-5s %-5s  |","#","ONID", "TSID", "SRVID");\
    TEST_LOG_MIL("@MPL_PROBE@ |=======================|");\
}

/*@brief Probe to print D1 DES Info - Replica of DAI_PROBE_D1_DES_INFO() Macro*/
#define MPL_PROBE_D1_DES_INFO(is_cache_data_in_probe, indx, onid, tsid, service_id)\
{\
    TEST_LOG_MIL("@MPL_PROBE@ |%-3u %-5u %-5u %-5u  |", indx, onid, tsid, service_id);\
}

/*@brief Probe to print D1 DES End - Replica of DAI_PROBE_D1_DES_END() Macro*/
#define MPL_PROBE_D1_DES_END(is_cache_data_in_probe)\
{\
    TEST_LOG_MIL("@MPL_PROBE@ |-----------------------|");\
    TEST_LOG_MIL("@MPL_PROBE@ *** SCD Service Details End ***");\
}

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */
static void iris_impl_test_PrintD1Data(IRIS_MPL_PROBE_D1_INFO p_d1_info)
{
    uint16_t idx;

    MPL_PROBE_D1_DES_START(true, p_d1_info.updates_rcvd, p_d1_info.scd_srv_cnt);

    if((p_d1_info.scd_srv_cnt > 0) && (p_d1_info.ser_ref_list != NULL))
    {
        for(idx = 0; idx < p_d1_info.scd_srv_cnt; idx++)
        {
            MPL_PROBE_D1_DES_INFO(TRUE, idx+1,
                                  p_d1_info.ser_ref_list[idx].original_network_id,
                                  p_d1_info.ser_ref_list[idx].transport_stream_id,
                                  p_d1_info.ser_ref_list[idx].service_id);
        }
    }

    MPL_PROBE_D1_DES_END(TRUE);

}

static void iris_impl_test_PrintProbeData(IRIS_MPL_PROBE_EVENT event, IRIS_MPL_PROBE_DATA* probe_data)
{
    switch(event)
    {
        case E_IRIS_MPL_PROBE_EVENT_D1:
            iris_impl_test_PrintD1Data(probe_data->d1_info);
            break;

        case E_IRIS_MPL_PROBE_EVENT_LIVE_TUNE:
            MPL_PROBE_LIVE_TUNE_INFO(probe_data->live_tune_info.onid,
                                     probe_data->live_tune_info.tsid,
                                     probe_data->live_tune_info.serid,
                                     probe_data->live_tune_info.issrvcheckenabled,
                                     probe_data->live_tune_info.is_service_in_cwt,
                                     probe_data->live_tune_info.issatfrontend,
                                     probe_data->live_tune_info.opermode);
            break;

        default:
            TEST_LOG_ERROR("@MPL_PROBE@ Event Not Handled[%u]", event);
            break;
    }
}

static void iris_impl_test_ProbeDataListener(IRIS_MPL_PROBE_EVENT event, IRIS_MPL_PROBE_DATA* probe_data)
{
    /*Set callback rcvd to true for verification*/
    f_iris_impl_test_probe_cb_rcvd = true;

    if((IRIS_MPL_PROBE_IS_EVENT_VALID(event)) && (probe_data != NULL))
    {
        iris_impl_test_PrintProbeData(event, probe_data);
    }
    else
    {
        TEST_LOG_INFO("@MPL_PROBE@ Invalid Params: event[%u] probe_data[%p]", event, probe_data);
    }
}

static void IRIS_IMPL_TEST_01_VerifyListener(void)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_FAILURE;
    IRIS_MPL_PROBE_DATA probe_data = {{0}};

    TEST_LOG_START();
    IRIS_IMPL_TEST_PROBE_RESET_DATA();

    /*Notify Listener before register and verify cb is not rcvd*/
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_D1, &probe_data);
    CU_ASSERT_EQUAL(f_iris_impl_test_probe_cb_rcvd, false);

    /*Set Valid Listener and Verify Status*/
    mpl_stat = IRIS_MPL_PROBE_SetProbeMsgListener(iris_impl_test_ProbeDataListener);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /*Notify Listener with unknown event and verify cb is not rcvd*/
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_UNKNOWN, &probe_data);
    CU_ASSERT_EQUAL(f_iris_impl_test_probe_cb_rcvd, false);

    /*Notify Listener with Null Data and verify cb is not rcvd*/
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_D1, NULL);
    CU_ASSERT_EQUAL(f_iris_impl_test_probe_cb_rcvd, false);

    /*Notify Listener with Proper Data and verify cb is rcvd*/
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_D1, &probe_data);
    CU_ASSERT_EQUAL(f_iris_impl_test_probe_cb_rcvd, true);
    IRIS_IMPL_TEST_PROBE_RESET_DATA();

    /*Notify Listener with Proper Tune Data and verify cb is rcvd*/
    IRIS_MPL_PROBE_NOTIFY_DATA(E_IRIS_MPL_PROBE_EVENT_LIVE_TUNE, &probe_data);
    CU_ASSERT_EQUAL(f_iris_impl_test_probe_cb_rcvd, true);

    /*Reset Probe Data Listener*/
    mpl_stat = IRIS_MPL_PROBE_SetProbeMsgListener(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_PROBE_RESET_DATA();
    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_02_VerifyGetProbeData(void)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_FAILURE;
    IRIS_MPL_PROBE_DATA probe_data = {{0}};

    TEST_LOG_START();
    IRIS_IMPL_TEST_PROBE_RESET_DATA();

    /*Get Probe Data for unknown event and verify Invalid Param Status*/
    mpl_stat = IRIS_MPL_PROBE_GetProbeData(E_IRIS_MPL_PROBE_EVENT_UNKNOWN, &probe_data);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    /*Get Probe Data with NULL and verify Invalid Param Status*/
    mpl_stat = IRIS_MPL_PROBE_GetProbeData(E_IRIS_MPL_PROBE_EVENT_LIVE_STREAM_INFO, NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    /*Get Probe Data for not handled event and verify Invalid Param Status*/
    mpl_stat = IRIS_MPL_PROBE_GetProbeData(E_IRIS_MPL_PROBE_EVENT_D1, &probe_data);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_INVALID_PARAM);

    /*Get Probe Data and Verify Data*/
    mpl_stat = IRIS_MPL_PROBE_GetProbeData(E_IRIS_MPL_PROBE_EVENT_LIVE_STREAM_INFO, &probe_data);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_PROBE_RESET_DATA();
    TEST_LOG_END();
}

static void IRIS_IMPL_TEST_03_NotifyProbeData(void)
{
    IRIS_MPL_STATUS mpl_stat = IRIS_MPL_STATUS_FAILURE;
    IRIS_MPL_SERVICE_REF ser_list[IRIS_IMPL_TEST_PROBE_MAX_SER] = {
                                                                    {614,14,2048},
                                                                    {617,17,2048},
                                                                    {620,20,2048}
                                                                 };

    TEST_LOG_START();
    IRIS_IMPL_TEST_PROBE_RESET_DATA();

    /*Set Valid Listener and Verify Status*/
    mpl_stat = IRIS_MPL_PROBE_SetProbeMsgListener(iris_impl_test_ProbeDataListener);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    /*Notify D1 Probe Data*/
    {
        IRIS_MPL_PROBE_D1_DATA(0, 0, NULL);
        IRIS_MPL_PROBE_D1_DATA(1, 3, ser_list);
    }

    /*Notify Live Tune Probe Data*/
    {
        IRIS_MPL_PROBE_LIVE_TUNE_DATA(2048, 12, 621, true, true, true, E_IRIS_MPL_PROBE_LIVE_OPERATION_MODE_SOFTWARE,true);
        IRIS_MPL_PROBE_LIVE_TUNE_DATA(2049, 13, 623, false, false, false, E_IRIS_MPL_PROBE_LIVE_OPERATION_MODE_HARDWARE,false);
    }

    /*Reset Probe Data Listener*/
    mpl_stat = IRIS_MPL_PROBE_SetProbeMsgListener(NULL);
    CU_ASSERT_EQUAL(mpl_stat, IRIS_MPL_STATUS_OK);

    IRIS_IMPL_TEST_PROBE_RESET_DATA();
    TEST_LOG_END();
}

/* Function to add all Tests */
CU_ErrorCode IRIS_IMPL_Suite_IrisMplProbe(CU_SuiteInfo *p_suite_info, const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        {
            STRINGIZER(IRIS_IMPL_TEST_01_VerifyListener),
            IRIS_IMPL_TEST_01_VerifyListener
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_02_VerifyGetProbeData),
            IRIS_IMPL_TEST_02_VerifyGetProbeData
        },

        {
            STRINGIZER(IRIS_IMPL_TEST_03_NotifyProbeData),
            IRIS_IMPL_TEST_03_NotifyProbeData
        },

    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                            pTestNameFilter,
                                            suite_tests, ARRAY_SIZE(suite_tests));
}

