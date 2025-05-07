/*******************************************************************************
 *	File name : mhsi_test_suite_evt_extract_ex.c
 *	Purpose	  : This file contains test cases related to event information
 *              extraction using generic API.
 *
 ******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

     /* CMCF Includes */
#include "system_common.h"
#include "diag_log.h"
#include "systemstring.h"

#include "apimhsi.h"
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_test_internal.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_log.h"
#include "mhsi_cc_iftoqc.h"
#include "dbengine_api.h"
#include "mhsi_qc_internal.h"

     /* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "semaphore.h"

     /* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"


#define TEST_MHSI_SVC_NUM_FILES                 (13U)
#define TEST_MHSI_SVC_SRC_FILE_PATH             ("/NDS/test/upc_db/series/")
#define TEST_MHSI_SVC_DIR_DB_PATH               ("/NDS/test/upc_db/series/directory.db")
#define TEST_MHSI_SVC_DEFAULT_DEPTH             (168U)
#define TEST_MHSI_SVC_NUM_SEG_IN_DIR_DB         (4U)
#define TEST_MHSI_SVC_SVC_ID                    (102U)
#define TEST_MHSI_SVC_TS_ID                     (65501U)
#define TEST_MHSI_SVC_NET_ID                    (1U)

#define TEST_MHSI_SVC_RAM_SIZE_DEFAULT          (302032U) /* Just enough to hold one segment */
#define TEST_MHSI_SVC_RAM_PATH                  ("/NDS/MHSI/")

#define TEST_MHSI_SVC_HDD_SIZE_DEFAULT          (1185000)
#define TEST_MHSI_SVC_HDD_PATH                  ("/NDS/etc/")
#define TEST_MHSI_SVC_MAX_SEG                   (0xFFU)

#define TEST_MHSI_SVC_APPLICATION_PID           (141U)
#define TEST_MHSI_SVC_NUM_SERVICES              (3U)
#define TEST_MHSI_SVC_MAX_RESULTS_REQD          (3U)
#define TEST_MHSI_SVC_NUM_PB_PARAMS             (1U)

static sem_t           mhsi_cunit_semaphore;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_service_status;


static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_SVC_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_SVC_RAM_PATH,
      TEST_MHSI_SVC_MAX_SEG
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_dual_memory =
{
    1U,
    &f_mhsi_dual_storage[0]
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_dual_path =
{
    TEST_MHSI_SVC_APPLICATION_PID,
    TEST_MHSI_SVC_DEFAULT_DEPTH,
    TEST_MHSI_SVC_DEFAULT_DEPTH,
    &f_mhsi_dual_memory
};


static MHSI_API_SERVICE_REF service_reference[] =
{
    {
        106U,
        65501U,
        1U
    },
    {
        107U,
        65501U,
        1U
    },
    {
        304U,
        65501U,
        1U
    }
};


/* ========================================================================== *
 *                           *** LOCAL FUNCTIONS ***                          */
static MHSI_CUNIT_STATUS Test_MHSI_OpenModuleByName(void);
static void TEST_example_GetSeriesInfoByEventRef( void );

/*------------------------------------------------------------------------------------
 * Function Name : Test_MHSISeriesInfoListener
 *
 * Brief         : the schedule info listener, listener will be called when the
 *                  schedule info is getting changed.
 *------------------------------------------------------------------------------------
 */

static int TEST_WaitForResponse(sem_t      *p_sem,
                                int         timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_WaitForResponse"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (clock_gettime(CLOCK_REALTIME, &ts) != 0)
    {
        MHSI_CUNIT_LOG_ERR(("clock_gettime() FAILED"));
    }
    else
    {
        ts.tv_sec += timeout;
        if (sem_timedwait(p_sem, &ts) == 0)
        {
            rv = 0;
        }
        else
        {
            MHSI_CUNIT_LOG_ERR(("sem_timedwait() FAILED"));
        }
    }
    MHSI_CUNIT_LOG_FN_EXIT(rv);

    return rv;
}

static void Test_MHSISeriesInfoListener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                    MHSI_API_SCHEDULE_INFO* schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSISeriesInfoListener"));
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
            f_test_mhsi_service_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            sem_post (&mhsi_cunit_semaphore);

            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));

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

static TEST_MHSI_START_PARAMS  f_mhsi_dual_path_params =
{
    Test_MHSISeriesInfoListener,
    &f_mhsi_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_MHSISvcServiceAcquisitionListener
};


static MHSI_CUNIT_STATUS Test_MHSI_OpenModuleByName(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_OpenModuleByName"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = 17;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path,TEST_MHSI_SVC_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00037.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 37;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00019.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 19;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00037.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 37;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00019.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 19;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00029.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 29;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00007.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00007.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00004.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 4;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"binxml-service-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment2.db-v00011.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 11;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00015.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 15;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"eng-strings-segment3.db-v00007.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"events-segment3.db-v00011.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 11;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"eng-strings-segment4.db-v00007.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 7;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"events-segment4.db-v00013.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 13;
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

    MHSI_CUNIT_LOG_FN_EXIT(0U);
    return(status);
}


static MHSI_API_STATUS Test_MHSI_SchInfoListConfigStart(TEST_MHSI_START_PARAMS *params)
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_SchInfoListConfigAndStart"));
    MHSI_CUNIT_LOG_FN_ENTRY();


    /* Register for schedule info listener(for Service type) */
    MHSI_CUNIT_LOG_INFO(("calling MHSI_API_RegisterScheduleInfoListener()"));
    mhsi_status = MHSI_API_RegisterScheduleInfoListener(
                                        params->schedule_info_listener,
                                        MHSI_API_SCHEDULE_INFO_TYPE_EVENT);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterScheduleInfoListener, for Event, mhsi_status:[0x%x]",
                                        mhsi_status));

    /* Set Acquisition params. */
    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_PID;
    acquisition_config_info.config_param_info.pid = params->acqu_config->pid;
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


static void Test_mhsi_ConfigAcqu_StartMHSI(TEST_MHSI_START_PARAMS               *start_params,
                                           TEST_MHSI_OPEN_MODULE_BY_NAME        open_module_by_name,
                                           MHSI_API_SCHEDULE_INFO_NOTIFICATION  expected_status)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("SuiteQuery_TestCase_GetEventInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    mhsi_cunit_status = ConfigAcquisition_TestcaseCfg(open_module_by_name);
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener, configure acquisition parameters and Do MHSI Satrt */
        mhsi_status = Test_MHSI_SchInfoListConfigStart(start_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Test_MHSI_SchInfoListConfigAndStart, mhsi_status:[0x%x]", mhsi_status));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("ConfigAcquisition_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    TEST_WaitForResponse(&mhsi_cunit_semaphore,
                         120);

    TEST_ASSERT_EQUAL(f_test_mhsi_service_status, expected_status);
}


static void SeriesInfo_TestCase_Init(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("SeriesInfo_TestCase_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_Test_BB_RemoveSvcBinxmlSupport(0U,
                                        (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_dual_path_params,
                                   Test_MHSI_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    (void)sleep(10);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void SeriesInfo_TestCase_Term( void )
{
    MHSI_API_STATUS mhsi_status = MHSI_API_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("ServiceInfo_TestCase_Term"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Stop the MHSI component */
	MHSI_CUNIT_LOG_INFO(("calling MHSI_API_Stop()"));
	mhsi_status = MHSI_API_Stop();
	TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
	MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

	/* delay added after MHSI_API_Stop() so that enough time to cancel all the
	* request given to collect the files
	*/
	sleep(30); /* 30sec delay */

    MHSI_Test_BB_RestoreSvcBinxmlSupport();
}

static void Test_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties[5U];
    uint32_t ii;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 3U; ii++)
    {
        service_properties[ii].lcn = 0U;
        params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;
        service_properties[ii].service_genre = 0U;

        service_properties[ii].props.num_params = 1U;
        service_properties[ii].props.params = &params;

        service_properties[ii].service_reference.network_id = service_reference[ii].network_id;
        service_properties[ii].service_reference.ts_id = service_reference[ii].ts_id;
        service_properties[ii].service_reference.service_id = service_reference[ii].service_id;

        MHSI_API_AddToServiceLineUp(1U,&service_properties[ii]);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

#define TEST_EXAMPLE_MAX_IN_PARAM_BAGS  (10)
#define TEST_EXAMPLE_MAX_RESULTS_REQD   (10)
#define TEST_EXAMPLE_EVENTS_COUNT       (1)

/******************************************************************************/
static void TEST_example_GetSeriesInfoByEventRef( void )
/******************************************************************************/
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[TEST_EXAMPLE_MAX_IN_PARAM_BAGS];
    MHSI_API_EVENT_RESULT event_results[TEST_EXAMPLE_MAX_RESULTS_REQD];
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_S_EVENT_EVENT_REF;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[0].element.string_data.string_type = MHSI_API_STRING_TYPE_PLAINSTRING;
    in_param_bag[0].element.string_data.string_element.plain_string.string = (uint8_t*)"ContentInstance/107_107000576_1344470100000";
    in_param_bag[0].element.string_data.string_element.plain_string.string_length = strlen((char*)in_param_bag[0].element.string_data.string_element.plain_string.string);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 1u;
    input_event.num_of_results = TEST_EXAMPLE_EVENTS_COUNT;

    input_event.request_fields  = MHSI_API_EVENT_REQUEST_FIELDS_BASIC_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_TITLE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_SYNOPSIS;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PARENTAL_RATING;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_RECORD_REPLAY;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_PURCHASE_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_GROUP_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_AUDIO_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SUBTITLE_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_FLAGS;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_COPY_CONTROL_TYPE;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_EVENT_REF;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CONTENT_REF;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_CA_INFO;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_IPPV_PRODUCT_ID;
    input_event.request_fields |= MHSI_API_EVENT_REQUEST_FIELDS_SERIES_INFO;

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value);
    input_event.memory_size = TEST_EXAMPLE_MAX_RESULTS_REQD * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             TEST_EXAMPLE_EVENTS_COUNT);

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
}


/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_ConfigAcqu,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_SeriesInfo(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {
        { "[SeriesInfo]Init MHSI ",               SeriesInfo_TestCase_Init},

        { "[SeriesInfo]Add Service lineup",       Test_AddServiceLineup},
        { "[SeriesInfo]Normal case",              TEST_example_GetSeriesInfoByEventRef},

        { "[SeriesInfo]Term MHSI ",               SeriesInfo_TestCase_Term},

        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_SeriesInfo", SuiteCommonInitFunc, SuiteCommonCleanUpFunc, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_SeriesInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


