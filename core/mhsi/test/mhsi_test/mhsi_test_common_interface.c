/*****************************************************************************
 *  File name : mhsi_test_common_interface.c
 *  Purpose   : This file contains common functions related suites
 *              and testcases.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <string.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemalarm.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemstring.h"

/* mhsi */
#include "apimhsi.h"
#include "mhsi_log.h"
#include "mhsi_internal.h"

/* C-Init */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mhsi_test */
#include "mhsi_test_internal.h"

/*****************/
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"
#include "semaphore.h"
#define EXPECTED_EVENT_NAME "Dharm"

extern uint8_t g_schedule_info_complete_count;
extern uint8_t g_complete_notification_count_init;
extern bool g_event_name_matched;
sem_t  mhsi_cunit_semaphore;
extern sem_t mhsi_cunit_sem;

bool g_segment_timed_out = false;
bool g_schedule_failed    = false;


void Test_TakeActionOnScheduleFailed(void);
MHSI_CUNIT_STATUS Test_MHSIAssignConnCfg(void);
void Test_TakeActionOnScheduleFailed(void);
MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfg_Relative(void);
MHSI_CUNIT_STATUS Relative_TestcaseCfg(void);
MHSI_CUNIT_STATUS ConfigAcquisition_TestcaseCfg(TEST_MHSI_OPEN_MODULE_BY_NAME open_module_by_name);
MHSI_CUNIT_STATUS RootedClient_TestcaseCfg(TEST_MHSI_OPEN_MODULE_BY_NAME open_module_by_name);
MHSI_API_STATUS MHSI_Test_CreateMemPool(void);
MHSI_API_STATUS MHSI_Test_DestroyMemPool(void);
void* MHSI_Test_MemMalloc(uint32_t size);
void MHSI_Test_MemFree(void *ptr);
MHSI_CUNIT_STATUS Test_MHSISuspendResumeCfg(void);



static MEMMAN_API_MemoryPoolHandle* f_mhsi_test_mem_pool;

MHSI_API_STATE_CHANGE_CALLBACK  mhsi_test_state_change_callback = NULL;


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIStateChangeCallback
 *
 * Brief         : This is a function pointer to be registered with MHSI to
 *                  update the state of MHSI to middleware. Based on the current
 *                  state action will be taken. and semaphore will be release
 *                  here for synchronization on successfull operation.
 *
 * Param[in]     : mhsi_api_state - This is MHSI_API_STATE, for the successfull
 *                  operations semaphore will be released.
 * Post          : MHSI Component state will be changed appropriately.
 *------------------------------------------------------------------------------------
 */
void Test_MHSIStateChangeCallback(MHSI_API_STATE mhsi_api_state)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIStateChangeCallback"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("mhsi_api_state:[%d]", mhsi_api_state));


    switch(mhsi_api_state)
    {
        case MHSI_API_STATE_STOPPED:
        {
            MHSI_CUNIT_LOG_INFO(("MHSI_API_STATE_STOPPED"));

            /* Calling MHSI_API_UnRegisterScheduleInfoListener() after MHSI is stopped*/
            Test_TakeActionOnStoppedNotification();
        }
            break;

        case MHSI_API_STATE_SUSPENDED:
        {
            MHSI_CUNIT_LOG_INFO(("MHSI_API_STATE_SUSPENDED"));
        }
            break;

        case MHSI_API_STATE_RUNNING:
        {
            MHSI_CUNIT_LOG_INFO(("MHSI_API_STATE_RUNNING"));
        }
            break;

        default:
        {
            MHSI_CUNIT_LOG_INFO(("default case"));
        }
            break;
    }

    if (NULL != mhsi_test_state_change_callback)
    {
        mhsi_test_state_change_callback(mhsi_api_state);
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIScheduleInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */
void Test_MHSIScheduleInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIScheduleInfoListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));

            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));

                /* Incrementing the complete notification count */
                g_schedule_info_complete_count++;

                if(g_schedule_info_complete_count == g_complete_notification_count_init)
                {
                    /* Calling MHSI_API_Stop() after we get complete notification */
                    Test_TakeActionOnCompleteNotification();
                }
                sem_post (&mhsi_cunit_semaphore);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            g_segment_timed_out = true;
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));

            Test_TakeActionOnScheduleFailed();
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_END"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIServiceAcquisitionListener
 *
 * Brief         : the service acquisition info listener, listener will be called when the
 *                  service DB is getting changed.
 *------------------------------------------------------------------------------------*/
void Test_MHSIServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIServiceAcquisitionListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(service_acquisition_notification)
    {
        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_START"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_UPDATED"));
            MHSI_CUNIT_LOG_INFO(("Version Number: 0x%x", svc_acquisition_info->version_number));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_FAILED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_DELETED"));
            break;

        case MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SERVICE_ACQUISITION_NOTIFICATION_TIME_OUT"));
            break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
            break;
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
}

/*------------------------------------------------------------------------------------
 * Function Name : Suite1_TestcaseInitCfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Suite1_TestcaseInitCfg()
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite1_TestcaseInitCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do
    {
        status = Test_MHSIInitCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIInitCfg, --ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICreateClientCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateClientCfg, --ERR-- status:[0x%x]", status));
            break;
        }
    }while(false);

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Suite1_TestcaseTermCfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Suite1_TestcaseTermCfg(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite1_TestcaseTermCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do
    {
        status = Test_MHSITermCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSITermCfg, --ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroyClientCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroyClientCfg, --ERR-- status:[0x%x]", status));
            break;
        }
    }while(false);

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIInitCfg
 *
 * Brief         : This function configures the mhc mock APIs for Init.
 *
 * Param[in]     :
 *
 * Post          : mch mock Init APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSIInitCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_INIT_CFG_PARAMS init_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIInitCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    init_params.ret_val = MHC_API_STATUS_OK;
    init_params.tc_listener = NULL; /* currently not used */

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_INIT_CFG, &init_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSITermCfg
 *
 * Brief         : This function configures the mhc mock APIs for Init.
 *
 * Param[in]     :
 *
 * Post          : mch mock Init APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSITermCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_TERM_CFG_PARAMS init_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSITermCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    init_params.ret_val = MHC_API_STATUS_OK;
    init_params.tc_listener = NULL; /* currently not used */

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_TERM_CFG, &init_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSICreateClientCfg
 *
 * Brief         : This function configures the mhc mock APIs for CreateClient.
 *
 * Param[in]     :
 *
 * Post          : mch mock CreateClient APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSICreateClientCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_CLIENT_CREATECLIENT_CFG_PARAMS create_client_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSICreateClientCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    create_client_params.num_ret_args = 1;
    create_client_params.tc_listener = NULL; /* currently not used */

    create_client_params.cc_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    strcpy((char *)create_client_params.cc_ret_cfg[0].app_name, (char *)"MHSI");
    create_client_params.cc_ret_cfg[0].num_ev_args = 1;

    create_client_params.cc_ret_cfg[0].cc_ev_cfg[0].event_id = MHC_API_EVENT_CLIENT_APPLICATION_FOUND;
    create_client_params.cc_ret_cfg[0].cc_ev_cfg[0].delay_in_ms = 0;
    create_client_params.cc_ret_cfg[0].cc_ev_cfg[0].client_handle = 0;
    create_client_params.cc_ret_cfg[0].cc_ev_cfg[0].payload = NULL;
    create_client_params.cc_ret_cfg[0].cc_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_CLIENT_CREATECLEINT_CFG, &create_client_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIDestroyClientCfg
 *
 * Brief         : This function configures the mhc mock APIs for CreateClient.
 *
 * Param[in]     :
 *
 * Post          : mch mock CreateClient APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSIDestroyClientCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG_PARAMS destroy_client_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIDestroyClientCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    destroy_client_params.num_ev_args = 1;
    destroy_client_params.tc_listener = NULL; /* currently not used */

    destroy_client_params.dc_ev_cfg[0].ret_val = MHC_API_STATUS_OK;

    destroy_client_params.dc_ev_cfg[0].event_id = MHC_API_EVENT_CLIENT_DESTROY_REQUEST_STATUS;
    destroy_client_params.dc_ev_cfg[0].delay_in_ms = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_CLIENT_DESTROYCLIENT_CFG, &destroy_client_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIRunLevelRequestAndInit
 *
 * Brief         : This function sets the Run Level of MHSI and Initialises MHSI.
 *
 * Param[in]     : NONE
 *
 * Post          : MHSI will be initialised
 *------------------------------------------------------------------------------------
*/
MHSI_API_STATUS Test_MHSIRunLevelRequestAndInit()
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIRunLevelRequestAndInit"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
    {
        TEST_FAIL(("SYSTEMUTIL_THR_Init  failed"));
    }

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetProcessName("MW_Process", 10U))
    {
        TEST_FAIL(("SYSTEMUTIL_THR_SetProcessName  failed"));
    }

    /* Initialize the MHSI Run Levels */
    mhsi_status = MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_INITIALISE, 0);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RunLevelRequest, init, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(NULL);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_UNINTIALIZED);

    mhsi_status = MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_PREPARE, 0);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RunLevelRequest, prepare, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(NULL);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_UNINTIALIZED);

    mhsi_status = MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_ACTIVE, 0);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RunLevelRequest, active, mhsi_status:[0x%x]", mhsi_status));

    /* Initialize the MHSI component */
    mhsi_status = MHSI_API_Init(Test_MHSIStateChangeCallback);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Init, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIRunLevelShutdown
 *
 * Brief         : This function sets the Run Level of MHSI and Initialises MHSI.
 *
 * Param[in]     : NONE
 *
 * Post          : MHSI will be initialised
 *------------------------------------------------------------------------------------
*/
MHSI_API_STATUS Test_MHSIRunLevelShutdown(void)
{
    MHSI_API_STATUS     mhsi_status = MHSI_API_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIRunLevelShutdown"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* InitiTerminate the MHSI component */
    mhsi_status = MHSI_API_Term();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Term, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_RunLevelRequest(MHSI_API_RUN_LEVEL_SHUTDOWN, 0);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RunLevelRequest, shutdown, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);
}



/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSICreateSessionCfg
 *
 * Brief         : This function configures the mhc mock APIs for Create Session.
 *
 * Param[in]     :
 *
 * Post          : mch mock Create Session APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSICreateSessionCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS   create_session_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSICreateSessionCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    create_session_params.num_ret_args = 1;
    create_session_params.tc_listener = NULL; /* currently not used */

    create_session_params.cs_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    create_session_params.cs_ret_cfg[0].num_ev_args = 1;

    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].event_id = MHC_API_EVENT_SESSION_AC_ACQUIRED;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].delay_in_ms = 5;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].session_handle = 0;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].payload = NULL;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_CREATESESSION_CFG, &create_session_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSI_RootedClient_CreateSessionCfg
 *
 * Brief         : This function configures the mhc mock APIs for Create Session.
 *
 * Param[in]     :
 *
 * Post          : mch mock Create Session APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSI_RootedClient_CreateSessionCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_CREATESESSION_CFG_PARAMS   create_session_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_RootedClient_CreateSessionCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    create_session_params.num_ret_args = 2;
    create_session_params.tc_listener = NULL; /* currently not used */

    create_session_params.cs_ret_cfg[0].ret_val = MHC_API_STATUS_APPLICATION_NOT_FOUND;
    create_session_params.cs_ret_cfg[0].num_ev_args = 1;

    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].event_id = MHC_API_EVENT_SESSION_SUSPENDED;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].delay_in_ms = 2000;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].session_handle = 0;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].payload = NULL;
    create_session_params.cs_ret_cfg[0].cs_ev_cfg[0].payload_length = 0;

    create_session_params.cs_ret_cfg[1].ret_val = MHC_API_STATUS_OK;
    create_session_params.cs_ret_cfg[1].num_ev_args = 2;

    create_session_params.cs_ret_cfg[1].cs_ev_cfg[0].event_id = MHC_API_EVENT_CLIENT_APPLICATION_FOUND;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[0].delay_in_ms = 2000;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[0].session_handle = 0;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[0].payload = NULL;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[0].payload_length = 0;

    create_session_params.cs_ret_cfg[1].cs_ev_cfg[1].event_id = MHC_API_EVENT_SESSION_AC_ACQUIRED;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[1].delay_in_ms = 2000;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[1].session_handle = 0;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[1].payload = NULL;
    create_session_params.cs_ret_cfg[1].cs_ev_cfg[1].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_CREATESESSION_CFG, &create_session_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);

    return(status);
}


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIOpenModuleByNameCfg
 *
 * Brief         : This function configures the mhc mock APIs for OpenModuleByName for
 *                 S2_TC7 for which the db files have to be fetched is different.
 *
 * Param[in]     :
 *
 * Post          : mch mock OpenModuleByName APIs will be configured.
 *------------------------------------------------------------------------------------
*/

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfg()
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = 10;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/test/upc_db/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00005.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 5;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-group-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;



    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}




/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIDeleteModuleCfg
 *
 * Brief         : This function configures the mhc mock APIs for DeleteModule.
 *
 * Param[in]     :
 *
 * Post          : mch mock DeleteModule APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSIDeleteModuleCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_DM_PARAMS   delete_mod_param;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIDeleteModuleCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    delete_mod_param.num_ret_args = 1;
    delete_mod_param.event_id = MHC_API_EVENT_MODULE_DELETE_REQUEST_STATUS;
    delete_mod_param.delay_in_ms = 5;
    delete_mod_param.tc_listener = NULL; /* currently not used */

    delete_mod_param.dm_ret_cfg[0].ret_val = MHC_API_STATUS_OK;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_DELETEMODULE_CFG, &delete_mod_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIDestroySessionCfg
 *
 * Brief         : This function configures the mhc mock APIs for DestroySession.
 *
 * Param[in]     :
 *
 * Post          : mch mock DestroySession APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSIDestroySessionCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_DESTROYSESSION_CFG_PARAMS destroy_session_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIDestroySessionCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    destroy_session_params.num_ev_args = 1;
    destroy_session_params.tc_listener = NULL; /* currently not used */

    destroy_session_params.ds_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
    destroy_session_params.ds_ev_cfg[0].event_id = MHC_API_EVENT_SESSION_DESTROY_REQUEST_STATUS;
    destroy_session_params.ds_ev_cfg[0].delay_in_ms = 5;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_DESTROYSESSION_CFG, &destroy_session_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSICloseModuleCfg
 *
 * Brief         :
 *
 * Param[in]     :
 *
 * Post          :
 *------------------------------------------------------------------------------------
 */
MHSI_CUNIT_STATUS Test_MHSICloseModuleCfg()
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_CM_PARAMS close_module_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSICloseModuleCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    close_module_params.num_ret_args = 1;
    close_module_params.event_id = MHC_API_EVENT_MODULE_CLOSE_REQUEST_STATUS;
    close_module_params.delay_in_ms = 5;
    close_module_params.tc_listener = NULL; /* currently not used */

    close_module_params.cm_ret_cfg[0].ret_val = MHC_API_STATUS_OK;

    mock_mhc_status = MOCK_MHC_ConfigureApis(   MOCK_MHC_API_MODULE_CLOSEMODULE_CFG,
                                                &close_module_params,
                                                0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}

MHSI_CUNIT_STATUS Test_MHSISuspendResumeCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS suspend_params;
    MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS resume_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSISuspendResumeCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    suspend_params.num_ev_args = 1U;
    suspend_params.tc_listener = NULL;

    suspend_params.ss_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
    suspend_params.ss_ev_cfg[0].event_id = MHC_API_EVENT_SESSION_SUSPEND_REQUEST_STATUS;
    suspend_params.ss_ev_cfg[0].delay_in_ms = 5000U;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG, &suspend_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    resume_params.num_ev_args = 1U;
    resume_params.tc_listener = NULL;

    resume_params.rs_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
    resume_params.rs_ev_cfg[0].event_id = MHC_API_EVENT_SESSION_RESUME_REQUEST_STATUS;
    resume_params.rs_ev_cfg[0].delay_in_ms = 5000U;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_RESUMESESSION_CFG, &resume_params, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }
    MHSI_CUNIT_LOG_FN_EXIT(0);
    return status;
}


/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSISchInfoListDefaultConfigAndStart
 *
 * Brief         : This function registers the schedule info listener, set default schedule storage
 *                 configuration and Starts MHSI file acquisition.
 *
 * Param[in]     : preferred_si_language (to fetch the corresponding string db file (if present))
 *
 * Post          : MHSI state will be Running and File aquisition will start.
 *------------------------------------------------------------------------------------
*/
MHSI_API_STATUS Test_MHSISchInfoListDefaultConfigAndStart(const char* preferred_si_language)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    /* 
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;
    
    MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO schedule_depth_info;
    MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO schedule_acqu_info; 
    */

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSISchInfoListDefaultConfigAndStart"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    sem_init (&mhsi_cunit_semaphore,0,0);


    /* Register for schedule info listener(for Event type) */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_RegisterScheduleInfoListener()"));
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                        Test_MHSIScheduleInfoListener,
                                        MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleInfoListener, for Event, mhsi_status:[0x%x]",
                                        mhsi_status));
/*
    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = &schedule_acqu_info;

    schedule_acqu_info.num_of_schedule_config = 1U;
    schedule_acqu_info.schedule_depth_info = &schedule_depth_info;

    schedule_depth_info.storage_path = "/NDS/MHSI";
    schedule_depth_info.storage_size = 20971520U;
    schedule_depth_info.mhsi_storage_type = MHSI_API_STORAGE_TYPE_RAM;
    schedule_depth_info.mhsi_storage_file_system = MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE;

    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
*/
    /* Start the MHSI component */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Start()"));
    mhsi_status = MHSI_API_Start(preferred_si_language, MHSI_CUNIT_TEMP_XCONNECTION);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);
}


MHSI_API_STATUS Test_MHSI_SchInfoListConfigAndStart(TEST_MHSI_START_PARAMS *params)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_SchInfoListConfigAndStart"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Register for schedule info listener(for Event type) */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_RegisterScheduleInfoListener()"));
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                        params->schedule_info_listener,
                                        MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleInfoListener, for Event, mhsi_status:[0x%x]",
                                        mhsi_status));

    /* Register for service acquisition listener */
    if(NULL != params->svc_acquisition_listener)
    {
        MHSI_CUNIT_LOG_INFO(("calling MHSI_API_RegisterServiceAcquisitionListener()"));
        mhsi_status = MHSI_API_RegisterServiceAcquisitionListener(params->svc_acquisition_listener);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterServiceAcquisitionListener, for Event, mhsi_status:[0x%x]",
                                            mhsi_status));
    }

    /* Set Acquisition params. */
    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_PID;
    acquisition_config_info.config_param_info.pid = params->acqu_config->pid;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = params->acqu_config->min_depth_hours;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS;
    acquisition_config_info.config_param_info.max_schedule_depth_hours = params->acqu_config->max_depth_hours;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));


    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = params->acqu_config->sched_acqu_info;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_ConfigureAcquisitionInfo, mhsi_status:[0x%x]", mhsi_status));

    /* Start the MHSI component */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Start()"));
    mhsi_status = MHSI_API_Start(params->preferred_si_language, MHSI_CUNIT_TEMP_XCONNECTION);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Start, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Common_Testcase_Cfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Common_TestcaseCfg()
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Common_TestcaseCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }


        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }
    }while(false);

    MHSI_CUNIT_LOG_INFO(("status:[0x%x]", status));
    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}




MHSI_CUNIT_STATUS Test_TakeActionOnCompleteNotification()
{

    MHSI_API_STATUS                 mhsi_status = MHSI_API_STATUS_OK;
    MHSI_CUNIT_STATUS               status = MHSI_CUNIT_STATUS_NOT_OK;
    MHSI_API_EVENT_INFO*                event_info = NULL;
    MHSI_API_EVENT_INPUT_DATE_TIME  event_input_date;
    MHSI_API_EVENT_INPUT_CRITERIA   event_input_criteria;
    MHSI_API_EVENT_OUTPUT           event_output_event;
    int                             event_name_match_result;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_TakeActionOnCompleteNotification"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    event_info = MOCK_MHC_MemMalloc(sizeof(MHSI_API_EVENT_INFO));
    if(NULL != event_info)
    {
        mhsi_status = Test_MHSIGetEventInformationInput(&event_input_date, &event_input_criteria);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);


        event_output_event.elem.event_info = event_info;

        /* Retrieves event information based on the given input criteria */
        mhsi_status = MHSI_API_GetEventInformation(&event_input_criteria, &event_output_event);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("MHSI_API_GetEventInformation, mhsi_status:[0x%x]\n", mhsi_status));
        MHSI_CUNIT_LOG_INFO(("Event Name [%s]\n", event_output_event.elem.event_info->event_name));

        event_name_match_result = strcmp(event_output_event.elem.event_info->event_name,EXPECTED_EVENT_NAME);

        if(event_name_match_result == 0)
        {
            g_event_name_matched = true;
        }
    }
    MOCK_MHC_MemFree(event_info);



    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Stop()"));
    mhsi_status = MHSI_API_Stop();
    MHSI_CUNIT_LOG_INFO(("Status : [%d]\n", mhsi_status));

    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        status = MHSI_CUNIT_STATUS_OK;
    }

    MHSI_CUNIT_LOG_INFO(("status:[0x%x]", status));
    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}


MHSI_CUNIT_STATUS Test_TakeActionOnStoppedNotification()
{

    MHSI_API_STATUS         mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS       status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_TakeActionOnStoppedNotification"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Unregister the schedule info listener */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_UnRegisterScheduleInfoListener()"));
    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(Test_MHSIScheduleInfoListener);

    if(mhsi_status == MHSI_API_STATUS_OK)
    {
        status = MHSI_CUNIT_STATUS_OK;
    }

    MHSI_CUNIT_LOG_INFO(("status:[0x%x]", status));
    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);

}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIGetEventInformationInput
 *
 * Brief         : This function sets the input details which is required by
 *                 MHSI_API_GetEventInformation().
 *
 * Param[in]     : MHSI_API_EVENT_INPUT_DATE_TIME - structure in which the event details has to
 *                                    be filled up.
 *                 MHSI_API_EVENT_INPUT_CRITERIA - the type of event request has to be set.
 *
 * Post          : MHSI_API_EVENT_INPUT_DATE_TIME and MHSI_API_EVENT_INPUT_CRITERIA
 *                 will be filled with input details
 *------------------------------------------------------------------------------------
*/
MHSI_API_STATUS Test_MHSIGetEventInformationInput(MHSI_API_EVENT_INPUT_DATE_TIME *event_input_date,
                                                MHSI_API_EVENT_INPUT_CRITERIA *event_input_criteria)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIGetEventInformationInput"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    event_input_date->num_of_events = 1;
    event_input_date->start_date_time = 1297177200; /* 8Feb2011, 3PM to 3:30PM*/
    event_input_date->service_ref.network_id = 172;
    event_input_date->service_ref.service_id = 302;
    event_input_date->service_ref.ts_id = 10;

    event_input_criteria->request_type = MHSI_API_EVENT_REQUEST_BY_DATE_TIME;
    event_input_criteria->criteria.event_date_time = event_input_date;

    MHSI_CUNIT_LOG_FN_EXIT(mhsi_status);

    return(mhsi_status);

}

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC2(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC2"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/S2TC27_DB2_Files/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00118.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 118;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_TIMED_OUT;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"events-segment0.db-v00091.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 91;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"eng-strings-segment2.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"events-segment2.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"eng-strings-segment3.db-v00052.zlib");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 52;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"events-segment3.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment4.db-v00060.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 60;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment4.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment5.db-v00058.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 58;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment5.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment6.db-v00086.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 86;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment6.db-v00084.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 84;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"group.db-v00115.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 115;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return(status);
}

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC1(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    /*open_mod_byname_param.tc_listener = Test_MHSIOpenModuleByNameCfgSuiteMissingTC2();*/
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/S2TC27_DB2_Files/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00118.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 118;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"events-segment0.db-v00091.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 91;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_TIMED_OUT;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"eng-strings-segment2.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"events-segment2.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"eng-strings-segment3.db-v00052.zlib");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 52;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"events-segment3.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment4.db-v00060.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 60;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment4.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment5.db-v00058.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 58;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment5.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment6.db-v00086.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 86;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment6.db-v00084.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 84;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"group.db-v00115.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 115;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return(status);
}

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC3(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC3"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/S2TC27_DB2_Files/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00118.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 118;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"events-segment0.db-v00091.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 91;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"eng-strings-segment2.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"events-segment2.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_TIMED_OUT;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"eng-strings-segment3.db-v00052.zlib");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 52;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"events-segment3.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment4.db-v00060.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 60;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment4.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment5.db-v00058.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 58;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment5.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment6.db-v00086.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 86;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment6.db-v00084.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 84;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"group.db-v00115.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 115;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return(status);
}

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC4(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC3"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/S2TC27_DB2_Files/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00118.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 118;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"events-segment0.db-v00091.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 91;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"eng-strings-segment2.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_TIMED_OUT;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"events-segment2.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"eng-strings-segment3.db-v00052.zlib");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 52;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"events-segment3.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment4.db-v00060.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 60;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment4.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment5.db-v00058.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 58;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment5.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment6.db-v00086.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 86;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment6.db-v00084.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 84;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"group.db-v00115.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 115;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return(status);
}


MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC5(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC5"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/S2TC27_DB2_Files/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00118.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 118;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"events-segment0.db-v00091.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 91;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"eng-strings-segment2.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"events-segment2.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"eng-strings-segment3.db-v00052.zlib");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 52;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"events-segment3.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment4.db-v00060.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 60;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment4.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment5.db-v00058.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 58;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment5.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment6.db-v00086.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 86;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment6.db-v00084.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 84;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_TIMED_OUT;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"group.db-v00115.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 115;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return(status);
}


MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC6(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC5"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/S2TC27_DB2_Files/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00118.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 118;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"events-segment0.db-v00091.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 91;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"eng-strings-segment2.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"events-segment2.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"eng-strings-segment3.db-v00052.zlib");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 52;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"events-segment3.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment4.db-v00060.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 60;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment4.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment5.db-v00058.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 58;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment5.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment6.db-v00086.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 86;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_TIMED_OUT;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment6.db-v00084.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 84;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"group.db-v00115.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 115;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return(status);
}

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfgSuiteMissingTC7(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC7"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/S2TC27_DB2_Files/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00118.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 118;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"events-segment0.db-v00091.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 91;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"eng-strings-segment2.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"events-segment2.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"eng-strings-segment3.db-v00052.zlib");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 52;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"events-segment3.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment4.db-v00060.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 60;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"events-segment4.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"eng-strings-segment5.db-v00058.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 58;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment5.db-v00014.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 14;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment6.db-v00086.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 86;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment6.db-v00084.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 84;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"group.db-v00115.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 115;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_TIMED_OUT;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = 0;


    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    return(status);
}


MHSI_CUNIT_STATUS SuiteMissingSegments_FirstSegmentCfg_TC1(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_FirstSegmentCfg_TC1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfgSuiteMissingTC1();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC1, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIAssignConnCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIAssignConnCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }
    }while(false);

    return status;
}

MHSI_CUNIT_STATUS SuiteMissingSegments_FirstSegmentCfg_TC2(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_FirstSegmentCfg_TC2"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfgSuiteMissingTC2();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC2, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIAssignConnCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIAssignConnCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }
    }while(false);

    return status;
}

MHSI_CUNIT_STATUS SuiteMissingSegments_ThirdSegmentCfg_TC1(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_ThirdSegmentCfg_TC1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfgSuiteMissingTC3();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC2, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIAssignConnCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIAssignConnCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }
    }while(false);

    return status;
}

MHSI_CUNIT_STATUS SuiteMissingSegments_ThirdSegmentCfg_TC2(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_ThirdSegmentCfg_TC2"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfgSuiteMissingTC4();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC4, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIAssignConnCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIAssignConnCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }
    }while(false);

    return status;
}


MHSI_CUNIT_STATUS SuiteMissingSegments_LastSegmentCfg_TC1(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_LastSegmentCfg_TC1"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfgSuiteMissingTC5();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC4, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIAssignConnCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIAssignConnCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }
    }while(false);

    return status;
}

MHSI_CUNIT_STATUS SuiteMissingSegments_LastSegmentCfg_TC2(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_LastSegmentCfg_TC2"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfgSuiteMissingTC6();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC6, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIAssignConnCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIAssignConnCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }
    }while(false);

    return status;
}

MHSI_CUNIT_STATUS SuiteMissingSegments_GroupDBCfg(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteMissingSegments_GroupDBCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfgSuiteMissingTC7();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfgSuiteMissingTC7, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIAssignConnCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIAssignConnCfg, ---ERR--- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, ---ERR--- status:[0x%x]", status));
            break;
        }
    }while(false);

    return status;
}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIAssignConnCfg
 *
 * Brief         : This function configures the mhc mock APIs for AssignConn.
 *
 * Param[in]     :
 *
 * Post          : mch mock AssignConn APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Test_MHSIAssignConnCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_ASSIGNCONN_CFG_PARAMS      sess_assi_conn_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIAssignConnCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    sess_assi_conn_params.ret_val = MHC_API_STATUS_OK;
    sess_assi_conn_params.tc_listener = NULL; /* currently not used */

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_SESSION_ASSIGNCONN_CFG, &sess_assi_conn_params, 0);
    MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
    if(mock_mhc_status != MOCK_MHC_STATUS_NOT_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }

    return(status);

}

void Test_TakeActionOnScheduleFailed(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_TakeActionOnScheduleFailed"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    g_schedule_failed = true;
    MHSI_CUNIT_LOG_INFO(("Posting the semaphore"));
    sem_post(&mhsi_cunit_sem);

}

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSIOpenModuleByNameCfg_Relative
 *
 * Brief         : This function configures the mhc mock APIs for OpenModuleByName for
 *                 Relative Search tests which require different db files.
 *
 * Param[in]     :
 *
 * Post          : mch mock OpenModuleByName APIs will be configured.
 *------------------------------------------------------------------------------------
*/

MHSI_CUNIT_STATUS Test_MHSIOpenModuleByNameCfg_Relative(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSIOpenModuleByNameCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = 10;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,"/NDS/test/upc_db/relative/");

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00005.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 5;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-group-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;



    open_mod_byname_param.ombn_ret_cfg[0].ret_val = MHC_API_STATUS_OK;
    open_mod_byname_param.ombn_ret_cfg[0].num_ev_args = 1;

    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].delay_in_ms = 5;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload = NULL;
    open_mod_byname_param.ombn_ret_cfg[0].ombn_ev_cfg[0].payload_length = 0;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_OPENMODULE_BYNAME_CFG, &open_mod_byname_param, 0);
    if(mock_mhc_status == MOCK_MHC_STATUS_OK)
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, mock_mhc_status:[0x%x]", mock_mhc_status));
        status = MHSI_CUNIT_STATUS_OK;
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("MOCK_MHC_ConfigureApis, --ERR-- mock_mhc_status:[0x%x]", mock_mhc_status));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Relative_TestcaseCfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS Relative_TestcaseCfg(void)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Relative_TestcaseCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIOpenModuleByNameCfg_Relative();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }


        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }
    }while(false);

    MHSI_CUNIT_LOG_INFO(("status:[0x%x]", status));
    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}

/*------------------------------------------------------------------------------------
 * Function Name : Relative_TestcaseCfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS ConfigAcquisition_TestcaseCfg(TEST_MHSI_OPEN_MODULE_BY_NAME open_module_by_name)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("ConfigAcquisition_TestcaseCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    do{
        status = Test_MHSI_RootedClient_CreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSI_RootedClient_CreateSessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = open_module_by_name();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }


        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSISuspendResumeCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSISuspendResumeCfg, -- ERR-- status:[0x%x]", status));
            break;
        }
    }while(false);

    MHSI_CUNIT_LOG_INFO(("status:[0x%x]", status));
    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}


/*------------------------------------------------------------------------------------
 * Function Name : RootedClient_TestcaseCfg
 *
 * Brief         : This function configures the mhc mock APIs.
 *
 * Param[in]     :
 *
 * Post          : mch mock APIs will be configured.
 *------------------------------------------------------------------------------------
*/
MHSI_CUNIT_STATUS RootedClient_TestcaseCfg(TEST_MHSI_OPEN_MODULE_BY_NAME open_module_by_name)
{
    MHSI_CUNIT_STATUS status = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("RootedClient_TestcaseCfg"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    do{
        status = Test_MHSICreateSessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICreateSessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = open_module_by_name();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIOpenModuleByNameCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSICloseModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSICloseModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }


        status = Test_MHSIDeleteModuleCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDeleteModuleCfg, -- ERR-- status:[0x%x]", status));
            break;
        }

        status = Test_MHSIDestroySessionCfg();
        if(status != MHSI_CUNIT_STATUS_OK)
        {
            MHSI_CUNIT_LOG_INFO(("Test_MHSIDestroySessionCfg, -- ERR-- status:[0x%x]", status));
            break;
        }
    }while(false);

    MHSI_CUNIT_LOG_INFO(("status:[0x%x]", status));
    MHSI_CUNIT_LOG_FN_EXIT(status);

    return(status);
}


/*****************************************************************************
 *  Function Name : MHSI_Test_CreateMemPool
 *****************************************************************************/
 /*!
 *  \brief          Creates Mem pool to be used for MHSI Test.
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_Test_CreateMemPool(void)
{
    SYSTEM_STATUS       memman_status;
    MHSI_API_STATUS     return_status = MHSI_API_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_OK;
    uint8_t             pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
    uint32_t            pool_name_len = (uint32_t)MEMMAN_API_MAX_POOL_NAME_LEN;
    uint32_t            pool_size;
    SYSTEMCONFIG_HANDLE config_handle;
    bool                flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_Test_CreateMemPool");
    MHSI_LOG_FN_ENTRY();

    sys_status = SYSTEMCONFIG_OpenFile(
                                       MHSI_TEST_CONFIG_FILE,
                                       &config_handle);
    if (sys_status != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to open mhsi_test config file sta 0x%X", sys_status));
        return_status = MHSI_API_STATUS_NOT_OK;
    }
    else
    {
        do
        {
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetStringValue(config_handle,
                                                    MHSI_TEST_MEMORY_POOL_SECTION_NAME,
                                                    MHSI_TEST_MEMORY_POOL_NAME,
                                                    &pool_name_len,
                                                    (char*)pool_name))
            {
                MHSI_LOG_FATAL(("Failed to get config string MHSI_TEST_MEMORY_POOL_NAME"));
                return_status = MHSI_API_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHSI_TEST_MEMORY_POOL_SECTION_NAME,
                                                     MHSI_TEST_MEMORY_POOL_SIZE,
                                                     &pool_size))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MHSI_TEST_MEMORY_POOL_SIZE"));
                pool_size = 20000U;
            }

            memman_status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&f_mhsi_test_mem_pool,
                                                                   (char*)pool_name,
                                                                   NULL,
                                                                   pool_size);

            if(memman_status != MEMMAN_API_STATUS_OK)
            {
                MHSI_LOG_FATAL(("Failed to create Memory Pool status 0x%X", memman_status));
                return_status = MHSI_API_STATUS_NOT_OK;
            }
        }while(flag);

        sys_status = SYSTEMCONFIG_CloseFile(config_handle);
    }

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}

/*****************************************************************************
 *  Function Name : MHSI_Test_DestroyMemPool
 *****************************************************************************/
 /*!
 *  \brief          This interface will destroy the memory pool
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_Test_DestroyMemPool(void)
{
    SYSTEM_STATUS       memman_status;
    MHSI_API_STATUS     return_status = MHSI_API_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_Test_DestroyMemPool");
    MHSI_LOG_FN_ENTRY();

    if ( NULL != f_mhsi_test_mem_pool )
    {
        memman_status = MEMMAN_API_MemoryPoolDestroyP(f_mhsi_test_mem_pool);

        if(memman_status != MEMMAN_API_STATUS_OK)
        {
            MHSI_LOG_FATAL(("Failed to destory Test Memory Pool status 0x%X", memman_status));
            return_status = MHSI_API_STATUS_NOT_OK;
        }
        else
        {
            f_mhsi_test_mem_pool = NULL;
        }
    }

    MHSI_LOG_FN_EXIT(return_status);
    return (return_status);
}

#if 1
/******************************************************************************
*  Function Name : MHSI_Test_MemMalloc
*****************************************************************************/
/*!
*  \brief          alloc function
*
*  \param[in]      size - memory size requested
*
*  \return         returns the pointer to the memory block.
*
*****************************************************************************/
void* MHSI_Test_MemMalloc(uint32_t size)
{
/*lint -e(550)*/
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;
    void *ptr;

    MHSI_DECLARE_FUNCTION("MHSI_Test_MemMalloc");
    MHSI_LOG_FN_ENTRY();

    ptr = MEMMAN_API_AllocStaticP(f_mhsi_test_mem_pool,size);
    if(NULL == ptr)
    {
        status = MHSI_API_STATUS_NOT_OK;
        MHSI_LOG_FATAL(("MEMMAN_API_AllocStaticP Failed"));
    }

    MHSI_LOG_FN_EXIT(status);
    return (void *)ptr;
/*lint -save -e(550)*/
}


/******************************************************************************
*  Function Name : MHSI_Test_MemFree
*****************************************************************************/
/*!
*  \brief          free function
*
*  \param[in]      ptr - pointer to the memory
*
*  \return         None.
*
*****************************************************************************/
void MHSI_Test_MemFree(void *ptr)
{
/*lint -e(550)*/
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;
    SYSTEM_STATUS sys_status;

    MHSI_DECLARE_FUNCTION("MHSI_Test_MemFree");
    MHSI_LOG_FN_ENTRY();

    sys_status = MEMMAN_API_FreeStaticP(f_mhsi_test_mem_pool,ptr);
    if ( MEMMAN_API_STATUS_OK != sys_status )
    {
        status = MHSI_API_STATUS_NOT_OK;
        MHSI_LOG_FATAL(("MEMMAN_API_FreeStaticP Failed"));
    }

    MHSI_LOG_FN_EXIT(status);
/*lint -save -e(550)*/
}

#endif

