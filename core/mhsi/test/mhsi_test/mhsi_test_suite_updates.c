/*****************************************************************************
 *	File name : mhsi_test_suite_def.c
 *	Purpose	  : This file contains suite definitions.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <semaphore.h>
#include <time.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "diag_log.h"
#include "systemstring.h"

/* mhsi */
/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_depth_decider.h"
#include "mhsi_log.h"

/* C-Unit */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

/* mock */
#include "mhc_mock_internal.h"
#include "mhc_mock_config.h"

/* mhsi test */
#include "mhsi_test_internal.h"


/******************************** macros **********************************/

#define TEST_WaitForSem(a,b)   TEST_WaitForSem_D(#a, a, b)

#define TEST_WAIT_FOR_DISK_REQUEST() do{ \
                                      MHSI_CUNIT_LOG_INFO(("Waiting for disk requested notification"));\
                                      TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);\
                                      }while(0);\

#define TEST_WAIT_FOR_ALL_SEGMENTS()  do{ \
                                      MHSI_CUNIT_LOG_INFO(("Waiting for %d segments request notification",f_test_mhsi_expected_file));\
                                      TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);\
                                      MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification")); \
                                      (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);\
                                      Test_PostSem(&f_test_mhsi_unblock_callback);\
                                      }while(0);\


#define TEST_WAIT_FOR_DISK_FINISHED() do{ \
                                      MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));\
                                      TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);\
                                      }while(0);\


#define TEST_WAIT_FOR_SCHED_COMPLETE() do{ \
                                       MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));\
                                       TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);\
                                       MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));\
                                       TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);\
                                       }while(0);


#define TEST_WAIT_FOR_EXTENDED_INFO()  do{ \
                                       MHSI_CUNIT_LOG_INFO(("Waiting for extended info notification"));\
                                       TEST_WaitForSem(&f_test_mhsi_extended_info,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);\
                                       MHSI_CUNIT_LOG_INFO(("Received extended info notification"));\
                                       }while(0);


#define TEST_WAIT_FOR_END_OF_ACQU()    do{ \
                                       TEST_WAIT_FOR_ALL_SEGMENTS();\
                                       TEST_WAIT_FOR_DISK_FINISHED();\
                                       TEST_WAIT_FOR_SCHED_COMPLETE();\
                                       }while(0);

#define SECS_IN_HOUR                                    (3600U)

/* These group of defines depend upon the repository of DBs used.
   Any change to the file list also needs change in the function Test_mhsi_Partition_OpenModuleByName */
#define TEST_MHSI_UPDATES_NUM_FILES                 (24U)
#define TEST_MHSI_DAY_1_SRC_FILE_PATH               ("/NDS/test/upc_db/partition/db/1/")
#define TEST_MHSI_DAY_2_SRC_FILE_PATH               ("/NDS/test/upc_db/partition/db/2/")
#define TEST_MHSI_DAY_3_SRC_FILE_PATH               ("/NDS/test/upc_db/partition/db/3/")
#define TEST_MHSI_DAY_NOMEM_SRC_FILE_PATH           ("/NDS/test/upc_db/partition/db/NoMem/")
#define TEST_MHSI_DAY_NOMEMHDD_SRC_FILE_PATH        ("/NDS/test/upc_db/partition/db/NoMemHDD/")
#define TEST_MHSI_DAY_3_DIR_DB_PATH                 ("/NDS/test/upc_db/partition/db/3/directory.db")
#define TEST_MHSI_DAY_2_DIR_DB_PATH                 ("/NDS/test/upc_db/partition/db/2/directory.db")
#define TEST_MHSI_DAY_1_DIR_DB_PATH                 ("/NDS/test/upc_db/partition/db/1/directory.db")
#define TEST_MHSI_DAY_NOMEM_DIR_DB_PATH             ("/NDS/test/upc_db/partition/db/NoMem/directory.db")
#define TEST_MHSI_DAY_NOMEMHDD_DIR_DB_PATH          ("/NDS/test/upc_db/partition/db/NoMemHDD/directory.db")
#define TEST_MHSI_UPDATES_DEFAULT_DEPTH             (168U)
#define TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB         (7U)
#define TEST_MHSI_UPDATES_NUM_SEG_IN_DEFAULT_DEPTH  (7U)
#define TEST_MHSI_DAY_1_DIR_DB_START_TIME           (1330041600U)
#define TEST_MHSI_DAY_2_DIR_DB_START_TIME           (1330128000U)
#define TEST_MHSI_DAY_3_DIR_DB_START_TIME           (1330214400U)
#define TEST_MHSI_UPDATES_SVC_ID                    (26933U)
#define TEST_MHSI_UPDATES_TS_ID                     (1U)
#define TEST_MHSI_UPDATES_NET_ID                    (1U)

#define TEST_MHSI_UPDATES_LESSER_DEPTH              (TEST_MHSI_UPDATES_DEFAULT_DEPTH/3U)
#define TEST_MHSI_UPDATES_MIN_DEPTH                 (24U)
#define TEST_MHSI_UPDATES_SEG_FIRST_HALF_START      (0U)
#define TEST_MHSI_UPDATES_SEG_FIRST_HALF_END        (((TEST_MHSI_UPDATES_NUM_SEG_IN_DEFAULT_DEPTH + 1U) / 2U) - 1U)
#define TEST_MHSI_UPDATES_SEG_SEC_HALF_START        ((TEST_MHSI_UPDATES_NUM_SEG_IN_DEFAULT_DEPTH + 1U) / 2U)
#define TEST_MHSI_UPDATES_SEG_SEC_HALF_END          (TEST_MHSI_UPDATES_NUM_SEG_IN_DEFAULT_DEPTH - 1U)

#define TEST_MHSI_UPDATES_APPLICATION_PID           (141U)

#define TEST_MHSI_UPDATES_MAX_SEG                   (0xFFU)
#define TEST_MHSI_UPDATES_MAX_RAM_SEG               (0x01U)

#define TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT      (20971U)
#define TEST_MHSI_CONFIG_ACQU_RAM_PATH              ("/NDS/MHSI/")

#define TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT      (20971U)
#define TEST_MHSI_UPDATES_ACQU_HDD_PATH              ("/NDS/etc/")

#define TEST_MHSI_UPDATES_RAM_SIZE_MISCONFIG        (50U)
#define TEST_MHSI_UPDATES_RAM_SIZE_JUST_ONE_SEG     (200U)

#define TEST_MHSI_UPDATES_RAM_SIZE_INADQUATE        (TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT/2U)
#define TEST_MHSI_UPDATES_HDD_SIZE_INADQUATE        (TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT/2U)

#define TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT        (200U)
#define TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT         (50U)
#define TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP         (5U)
#define TEST_MHSI_UPDATES_ARBITRARY_SLEEP           (2U)

#define TEST_MHSI_CONFIG_ACQU_BUFFER_FACTOR         (2U)
#define TEST_MHSI_CONFIG_ACQU_SEARCH_DB_SIZE        (20480U)
#define TEST_MHSI_CONFIG_ACQU_MEMORY_BUFFER         (2048U)

#define TEST_MHSI_CONFIG_ACQU_BYTES_TO_KB           (1024U)

#define TEST_MHSI_UPDATES_DIR_DB_HANDLE             (0x100U)

#define TEST_MHSI_UPDATES_FILE_OBMN_DELAY           (200U)

#define TEST_MHSI_UPDATES_OBMN_BLOCK_DELAY          (20U)


/********** Defines for specific test cases, enable them if needed *********
#define MHSI_TEST_PARTITION_DISK_DOWN_BEFORE_FTC
#define MHSI_TEST_PARTITION_DISK_DOWN_DURING_FTC
#define MHSI_TEST_PARTITION_DISK_DOWN_DURING_FIRST_SEGMENT_FTC
#define MHSI_TEST_PARTITION_MULTIPLE_TIME_DISK_DOWN_DURING_FTC
#define MHSI_TEST_PARTITION_UPDATE_SUCCESS_WITH_FILES_DELETE
#define MHSI_TEST_PARTITION_UPDATE_INTERRUPTED
#define MHSI_TEST_PARTITION_UPDATE_NO_DISK
#define MHSI_TEST_PARTITION_NO_MEMORY_FOR_UPDATE
#define MHSI_TEST_PARTITION_NO_MEMORY_IN_HDD_FOR_UPDATE
#define MHSI_TEST_PARTITION_SECOND_MEMORY_DURING_PARTITION_DOWN
#define MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_IN_FTC
#define MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_INTERRUPTED
#define MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_SINGLE_PARTITION

*****************************************************************************/


/******************************** typedefs **********************************/

typedef enum TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_TYPE
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_START         = 0,
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_AFTER_DEPTH   = 1,
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH  = 2,
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE      = 3,
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_LAST          = 4,
} TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_TYPE;

typedef struct TEST_MHSI_CONFIG_ACQU_CRIT_SEG_RANGE
{
    uint32_t seg_start;
    uint32_t seg_end;
} TEST_MHSI_CONFIG_ACQU_CRIT_SEG_RANGE;

typedef struct TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_TYPE type;
    union
    {
        uint32_t    depth;
        TEST_MHSI_CONFIG_ACQU_CRIT_SEG_RANGE seg_range;
    }param;
} TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA;

/**************************** file global variables ************************/

static sem_t           f_test_mhsi_updates_complete;
static sem_t           f_test_mhsi_extended_info;
static sem_t           f_test_mhsi_config_disk_req_sem;
static sem_t           f_test_mhsi_expected_num_files;
static sem_t           f_test_mhsi_dir_db_requested_sem;
static sem_t           f_test_mhsi_unblock_callback;

static uint32_t        f_sems_waited_in_test = 0U;
static uint32_t        f_sems_posted_in_test = 0U;

static char           *f_test_mhsi_updates_src_path = TEST_MHSI_DAY_1_SRC_FILE_PATH;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_updates_status;
static bool             f_test_mhsi_update_now = false;
static uint32_t                              f_test_mhsi_num_updated_files = 0U;
static uint32_t                              f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;
static TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA *f_test_mhsi_updates_dbinfo_criteria;
static MHSI_QC_DIRECTORY_DB_INFO             *f_test_mhsi_updates_dbinfo;
static MHSI_QC_DIRECTORY_DB_INFO             f_test_mhsi_updates_prev_dbinfo;
static bool                                  f_test_mhsi_updates_dbinfo_found = false;
static bool                                  f_test_mhsi_updates_need_disk_finished_sem = false;
static bool                                  f_test_wait_for_extended_info = false;
static uint32_t                              f_test_mhsi_updates_depth_till_now = 0U;
static uint32_t                              f_test_mhsi_updates_dbinfo_tot_seg_size = 0U;
static uint32_t                              f_test_mhsi_updates_dbinfo_max_dcmp_size = 0U;
static uint32_t                              f_test_mhsi_updates_dbinfo_max_com_size = 0U;
static uint32_t                              f_test_mhsi_config_partition_index = 1U;

static MHSI_API_SERVICE_REF f_test_mhsi_updates_service_ref =
{
    TEST_MHSI_UPDATES_SVC_ID,
    TEST_MHSI_UPDATES_TS_ID,
    TEST_MHSI_UPDATES_NET_ID
};

/****************************** prototypes *************************************/
static void Test_mhsi_Partition_SchedInfoLIstener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                                   MHSI_API_SCHEDULE_INFO*             schedule_info);

/*************************** sched depth info ***********************************/

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_updates_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
      TEST_MHSI_UPDATES_MAX_RAM_SEG
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_UPDATES_ACQU_HDD_PATH,
      TEST_MHSI_UPDATES_MAX_SEG
    }
};

/*************************** sched acqu info ***********************************/

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_updates_dual_memory =
{
    2U,
    &f_mhsi_test_updates_dual_storage[0]
};

/*************************** Test acqu config ***********************************/

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_updates_dual_path =
{
    TEST_MHSI_UPDATES_APPLICATION_PID,
    TEST_MHSI_UPDATES_DEFAULT_DEPTH,
    TEST_MHSI_UPDATES_MIN_DEPTH,
    &f_mhsi_test_updates_dual_memory
};

/*************************** Test acqu params ***********************************/

static TEST_MHSI_START_PARAMS f_mhsi_test_updates_params_dual =
{
    Test_mhsi_Partition_SchedInfoLIstener,
    &f_mhsi_test_updates_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    NULL,
};


/*********************************************************************************
 *                            Private Functions                                  *
 *********************************************************************************/

static int TEST_WaitForSem_D(char *      sem_name,
                           sem_t      *p_sem,
                           int         timeout)
{
    struct timespec ts;
    int             rv = -1;

    MHSI_CUNIT_LOG_DECLARE_FN(("TEST_WaitForSem"));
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
            f_sems_waited_in_test++;
            rv = 0;
            MHSI_CUNIT_LOG_INFO(("waited for %s", sem_name));
        }
        else
        {
            MHSI_CUNIT_LOG_ERR(("sem_timedwait() FAILED for %s", sem_name));
            TEST_ASSERT_EQUAL(0, 1);
        }
    }
    MHSI_CUNIT_LOG_FN_EXIT(rv);

    return rv;
}

static void Test_PostSem(sem_t *semaphore_to_post)
{
    (void)sem_post(semaphore_to_post);
    f_sems_posted_in_test++;
}

static void Test_ResetSemCounters(void)
{
    bool failed = true;
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_ResetSemCounters"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_sems_posted_in_test = 0U;
    f_sems_waited_in_test = 0U;


    if (0 != sem_init(&f_test_mhsi_updates_complete, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_updates_complete"));
    }
    else if (0 != sem_init(&f_test_mhsi_extended_info, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_extended_info"));
    }
    else if (0 != sem_init(&f_test_mhsi_config_disk_req_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_config_disk_req_sem"));
    }
    else if (0 != sem_init(&f_test_mhsi_expected_num_files, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_expected_num_files"));
    }
    else if (0 != sem_init(&f_test_mhsi_dir_db_requested_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_dir_db_requested_sem"));
    }
    else if (0 != sem_init(&f_test_mhsi_unblock_callback, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED for f_test_mhsi_unblock_callback"));
    }
    else
    {
        failed = false;
    }

    TEST_ASSERT_EQUAL(failed, false);
}

static void Test_CheckSemCount(void)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_CheckSemCount"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    TEST_ASSERT_EQUAL(f_sems_posted_in_test,f_sems_waited_in_test);

    (void)sem_destroy(&f_test_mhsi_updates_complete);
    (void)sem_destroy(&f_test_mhsi_extended_info);
    (void)sem_destroy(&f_test_mhsi_config_disk_req_sem);
    (void)sem_destroy(&f_test_mhsi_expected_num_files);
    (void)sem_destroy(&f_test_mhsi_dir_db_requested_sem);
    (void)sem_destroy(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_mhsi_Partition_MonitorModuleListener(void * arg, uint32_t num_args)
{
    bool *update = (bool *) arg;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_MonitorModuleListener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_INFO(("Asking permission to trigger update"));

    *update = false;

    if(true == f_test_mhsi_update_now)
    {
        *update = true;
        f_test_mhsi_update_now = false;
        f_test_mhsi_num_updated_files = 0U;

        MHSI_CUNIT_LOG_INFO(("TRIGGERING UPDATE"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


static void Test_mhsi_OMBN_Listener(void * arg, uint32_t num_args)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_OMBN_Listener"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (arg != NULL)
    {
        MHSI_CUNIT_LOG_INFO(("Received file '%s'. %u segments received previously, expecting %u segments in total",
                             (char *)arg, f_test_mhsi_num_updated_files, f_test_mhsi_expected_file));

        if(NULL != strstr((char *)arg,"services.db"))
        {
            if(1U == f_test_mhsi_expected_file)
            {
                MHSI_CUNIT_LOG_INFO(("expected file : %u received",f_test_mhsi_expected_file));
                MHSI_CUNIT_LOG_INFO(("Posted sem f_test_mhsi_expected_num_files"));
                Test_PostSem(&f_test_mhsi_expected_num_files);
                f_test_mhsi_num_updated_files = 0U;
                (void)sleep(1U);
                TEST_WaitForSem(&f_test_mhsi_unblock_callback, TEST_MHSI_UPDATES_OBMN_BLOCK_DELAY);
            }
        }
        else if(NULL != strstr((char *)arg,"events-segment"))
        {
            f_test_mhsi_num_updated_files++;
            if(f_test_mhsi_num_updated_files == f_test_mhsi_expected_file)
            {
                MHSI_CUNIT_LOG_INFO(("Received %u files, expected file : %u",f_test_mhsi_num_updated_files,f_test_mhsi_expected_file));
                MHSI_CUNIT_LOG_INFO(("Posted sem f_test_mhsi_expected_num_files"));
                Test_PostSem(&f_test_mhsi_expected_num_files);
                f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;
                (void)sleep(1U);
                TEST_WaitForSem(&f_test_mhsi_unblock_callback, TEST_MHSI_UPDATES_OBMN_BLOCK_DELAY);
            }
        }
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_mhsi_SetStartTime(uint32_t start)
{
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_SetStartTime"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(start,&clock_cal))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&clock_cal,
                                                       0))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_SetTime() FAILED"));
    }
    else
    {
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

#ifdef MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_INTERRUPTED /* Define this at top when needed */
static MHSI_CUNIT_STATUS Test_mhsi_Partition_SuspendResumeCfg(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_SESSION_SUSPENDSESSION_CFG_PARAMS suspend_params;
    MOCK_MHC_API_SESSION_RESUMESESSION_CFG_PARAMS resume_params;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_SuspendResumeCfg"));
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
#endif

static MHSI_CUNIT_STATUS Test_mhsi_Partition_OpenModuleByName3(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;
    MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;

    static uint32_t handle = 0x400;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_OpenModuleByName3"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_SetStartTime(TEST_MHSI_DAY_1_DIR_DB_START_TIME);

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = Test_mhsi_OMBN_Listener;

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_UPDATES_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_DAY_1_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = TEST_MHSI_UPDATES_DIR_DB_HANDLE;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00035.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 35;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00027.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 27;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00033.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 33;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00025.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 25;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00041.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 41;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00027.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 27;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00035.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 35;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00019.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 19;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment4.db-v00025.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 25;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment4.db-v00017.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 17;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"eng-strings-segment5.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[17].file_name,"events-segment5.db-v00037.zlib");
    open_mod_byname_param.file_details_cfg.file_info[17].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[17].version = 37;
    open_mod_byname_param.file_details_cfg.file_info[17].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[17].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[18].file_name,"eng-strings-segment6.db-v00031.zlib");
    open_mod_byname_param.file_details_cfg.file_info[18].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[18].version = 31;
    open_mod_byname_param.file_details_cfg.file_info[18].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[18].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[19].file_name,"events-segment6.db-v00021.zlib");
    open_mod_byname_param.file_details_cfg.file_info[19].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[19].version = 21;
    open_mod_byname_param.file_details_cfg.file_info[19].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[19].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[20].file_name,"eng-strings-segment7.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[20].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[20].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[20].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[20].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[21].file_name,"events-segment7.db-v00043.zlib");
    open_mod_byname_param.file_details_cfg.file_info[21].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[21].version = 43;
    open_mod_byname_param.file_details_cfg.file_info[21].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[21].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[22].file_name,"eng-strings-segment8.db-v00055.zlib");
    open_mod_byname_param.file_details_cfg.file_info[22].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[22].version = 55;
    open_mod_byname_param.file_details_cfg.file_info[22].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[22].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[23].file_name,"events-segment8.db-v00027.zlib");
    open_mod_byname_param.file_details_cfg.file_info[23].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[23].version = 27;
    open_mod_byname_param.file_details_cfg.file_info[23].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[23].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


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


    /* Configure MonitorEx*/
    mon_params.num_ev_args = 1U;
    mon_params.tc_listener = Test_mhsi_Partition_MonitorModuleListener;
    mon_params.num_updates = 1U;

    mon_params.file_details_cfg.file_count = 1U;
    strcpy(mon_params.file_details_cfg.src_storage_path, TEST_MHSI_DAY_2_SRC_FILE_PATH);

    strcpy(mon_params.file_details_cfg.file_info[0].file_name,"directory.db");
    mon_params.file_details_cfg.file_info[0].file_handle = TEST_MHSI_UPDATES_DIR_DB_HANDLE;
    mon_params.file_details_cfg.file_info[0].version = 0;
    mon_params.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    mon_params.file_details_cfg.file_info[0].delay_in_ms = 100000;

    mon_params.mm_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
    mon_params.mm_ev_cfg[0].ver_event_id = MHC_API_EVENT_MODULE_VERSION_CHANGED;
    mon_params.mm_ev_cfg[0].ver_no = 101;
    mon_params.mm_ev_cfg[0].delay_in_ms = 10000;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_MONITORMODULE_CFG, &mon_params, 0);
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

static MHSI_CUNIT_STATUS Test_mhsi_Partition_OpenModuleByName2(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;
    static uint32_t handle = 0x200;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_OpenModuleByName2"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_SetStartTime(TEST_MHSI_DAY_2_DIR_DB_START_TIME);

    open_mod_byname_param.num_ret_args = 1U;
    open_mod_byname_param.tc_listener = Test_mhsi_OMBN_Listener;

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_UPDATES_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_DAY_2_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = TEST_MHSI_UPDATES_DIR_DB_HANDLE;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00047.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 47;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00045.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 45;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00039.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 39;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00067.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 67;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00035.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 35;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00023.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 23;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment4.db-v00033.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 33;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment4.db-v00027.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 27;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"eng-strings-segment5.db-v00089.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 89;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[17].file_name,"events-segment5.db-v00043.zlib");
    open_mod_byname_param.file_details_cfg.file_info[17].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[17].version = 43;
    open_mod_byname_param.file_details_cfg.file_info[17].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[17].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[18].file_name,"eng-strings-segment6.db-v00065.zlib");
    open_mod_byname_param.file_details_cfg.file_info[18].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[18].version = 65;
    open_mod_byname_param.file_details_cfg.file_info[18].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[18].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[19].file_name,"events-segment6.db-v00027.zlib");
    open_mod_byname_param.file_details_cfg.file_info[19].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[19].version = 27;
    open_mod_byname_param.file_details_cfg.file_info[19].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[19].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[20].file_name,"eng-strings-segment7.db-v00081.zlib");
    open_mod_byname_param.file_details_cfg.file_info[20].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[20].version = 81;
    open_mod_byname_param.file_details_cfg.file_info[20].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[20].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[21].file_name,"events-segment7.db-v00047.zlib");
    open_mod_byname_param.file_details_cfg.file_info[21].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[21].version = 47;
    open_mod_byname_param.file_details_cfg.file_info[21].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[21].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[22].file_name,"eng-strings-segment8.db-v00061.zlib");
    open_mod_byname_param.file_details_cfg.file_info[22].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[22].version = 61;
    open_mod_byname_param.file_details_cfg.file_info[22].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[22].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[23].file_name,"events-segment8.db-v00031.zlib");
    open_mod_byname_param.file_details_cfg.file_info[23].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[23].version = 31;
    open_mod_byname_param.file_details_cfg.file_info[23].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[23].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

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



    /* Configure MonitorEx*/
    mon_params.num_ev_args = 1U;
    mon_params.tc_listener = Test_mhsi_Partition_MonitorModuleListener;
    mon_params.num_updates = 1U;

    mon_params.file_details_cfg.file_count = 1U;

    MHSI_CUNIT_LOG_INFO(("f_test_mhsi_updates_src_path = %s\n",f_test_mhsi_updates_src_path));
    strcpy(mon_params.file_details_cfg.src_storage_path, f_test_mhsi_updates_src_path);

    strcpy(mon_params.file_details_cfg.file_info[0].file_name,"directory.db");
    mon_params.file_details_cfg.file_info[0].file_handle = TEST_MHSI_UPDATES_DIR_DB_HANDLE;
    mon_params.file_details_cfg.file_info[0].version = 0;
    mon_params.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    mon_params.file_details_cfg.file_info[0].delay_in_ms = 100000;

    mon_params.mm_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
    mon_params.mm_ev_cfg[0].ver_event_id = MHC_API_EVENT_MODULE_VERSION_CHANGED;
    mon_params.mm_ev_cfg[0].ver_no = 202;
    mon_params.mm_ev_cfg[0].delay_in_ms = 10000;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_MONITORMODULE_CFG, &mon_params, 0);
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

static MHSI_CUNIT_STATUS Test_mhsi_Partition_OpenModuleByName2_OBMN(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;
    static uint32_t handle = 0x200;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_OpenModuleByName2_OBMN"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_SetStartTime(TEST_MHSI_DAY_2_DIR_DB_START_TIME);

    open_mod_byname_param.num_ret_args = 1U;
    open_mod_byname_param.tc_listener = Test_mhsi_OMBN_Listener;

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_UPDATES_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_DAY_2_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00047.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 47;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00045.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 45;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00039.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 39;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00067.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 67;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00035.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 35;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00023.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 23;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment4.db-v00033.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 33;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment4.db-v00027.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 27;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"eng-strings-segment5.db-v00089.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 89;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[17].file_name,"events-segment5.db-v00043.zlib");
    open_mod_byname_param.file_details_cfg.file_info[17].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[17].version = 43;
    open_mod_byname_param.file_details_cfg.file_info[17].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[17].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[18].file_name,"eng-strings-segment6.db-v00065.zlib");
    open_mod_byname_param.file_details_cfg.file_info[18].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[18].version = 65;
    open_mod_byname_param.file_details_cfg.file_info[18].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[18].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[19].file_name,"events-segment6.db-v00027.zlib");
    open_mod_byname_param.file_details_cfg.file_info[19].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[19].version = 27;
    open_mod_byname_param.file_details_cfg.file_info[19].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[19].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[20].file_name,"eng-strings-segment7.db-v00081.zlib");
    open_mod_byname_param.file_details_cfg.file_info[20].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[20].version = 81;
    open_mod_byname_param.file_details_cfg.file_info[20].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[20].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[21].file_name,"events-segment7.db-v00047.zlib");
    open_mod_byname_param.file_details_cfg.file_info[21].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[21].version = 47;
    open_mod_byname_param.file_details_cfg.file_info[21].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[21].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[22].file_name,"eng-strings-segment8.db-v00061.zlib");
    open_mod_byname_param.file_details_cfg.file_info[22].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[22].version = 61;
    open_mod_byname_param.file_details_cfg.file_info[22].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[22].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[23].file_name,"events-segment8.db-v00031.zlib");
    open_mod_byname_param.file_details_cfg.file_info[23].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[23].version = 31;
    open_mod_byname_param.file_details_cfg.file_info[23].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[23].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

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

    /* Configure MonitorEx for no monitor*/
    mon_params.num_ev_args = 0U;
    mon_params.tc_listener = Test_mhsi_Partition_MonitorModuleListener;
    mon_params.num_updates = 0U;

    mon_params.file_details_cfg.file_count = 0U;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_MONITORMODULE_CFG, &mon_params, 0);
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

static MHSI_CUNIT_STATUS Test_mhsi_Partition_OpenModuleByName2_MMEX(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;

    MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;
    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_OpenModuleByName2_MMEX"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure MonitorEx*/
    mon_params.num_ev_args = 1U;
    mon_params.tc_listener = Test_mhsi_Partition_MonitorModuleListener;
    mon_params.num_updates = 1U;

    mon_params.file_details_cfg.file_count = 1U;

    MHSI_CUNIT_LOG_INFO(("f_test_mhsi_updates_src_path = %s\n",f_test_mhsi_updates_src_path));
    strcpy(mon_params.file_details_cfg.src_storage_path, f_test_mhsi_updates_src_path);

    strcpy(mon_params.file_details_cfg.file_info[0].file_name,"directory.db");
    mon_params.file_details_cfg.file_info[0].file_handle = handle;  /* the handle for directory DB has to be same throughout */
    mon_params.file_details_cfg.file_info[0].version = 0;
    mon_params.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    mon_params.file_details_cfg.file_info[0].delay_in_ms = 100000;

    mon_params.mm_ev_cfg[0].ret_val = MHC_API_STATUS_OK;
    mon_params.mm_ev_cfg[0].ver_event_id = MHC_API_EVENT_MODULE_VERSION_CHANGED;
    mon_params.mm_ev_cfg[0].ver_no = 202;
    mon_params.mm_ev_cfg[0].delay_in_ms = 10000;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_MONITORMODULE_CFG, &mon_params, 0);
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

static MHSI_CUNIT_STATUS Test_mhsi_Partition_OpenModuleByName(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;
    MOCK_MHC_API_MODULE_MM_PARAMS   mon_params;

    static uint32_t handle = 0x300;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_OpenModuleByName"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_SetStartTime(TEST_MHSI_DAY_3_DIR_DB_START_TIME);

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = Test_mhsi_OMBN_Listener;

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_UPDATES_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_DAY_3_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = TEST_MHSI_UPDATES_DIR_DB_HANDLE;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00041.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 41;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00069.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 69;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00037.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 37;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00025.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 25;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment4.db-v00057.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 57;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment4.db-v00037.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 37;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"eng-strings-segment5.db-v00105.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 105;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[17].file_name,"events-segment5.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[17].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[17].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[17].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[17].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[18].file_name,"eng-strings-segment6.db-v00071.zlib");
    open_mod_byname_param.file_details_cfg.file_info[18].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[18].version = 71;
    open_mod_byname_param.file_details_cfg.file_info[18].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[18].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[19].file_name,"events-segment6.db-v00033.zlib");
    open_mod_byname_param.file_details_cfg.file_info[19].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[19].version = 33;
    open_mod_byname_param.file_details_cfg.file_info[19].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[19].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[20].file_name,"eng-strings-segment7.db-v00083.zlib");
    open_mod_byname_param.file_details_cfg.file_info[20].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[20].version = 83;
    open_mod_byname_param.file_details_cfg.file_info[20].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[20].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[21].file_name,"events-segment7.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[21].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[21].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[21].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[21].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[22].file_name,"eng-strings-segment8.db-v00073.zlib");
    open_mod_byname_param.file_details_cfg.file_info[22].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[22].version = 73;
    open_mod_byname_param.file_details_cfg.file_info[22].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[22].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[23].file_name,"events-segment8.db-v00039.zlib");
    open_mod_byname_param.file_details_cfg.file_info[23].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[23].version = 39;
    open_mod_byname_param.file_details_cfg.file_info[23].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[23].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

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

    /* Configure MonitorEx*/
    mon_params.num_ev_args = 0U;
    mon_params.tc_listener = Test_mhsi_Partition_MonitorModuleListener;
    mon_params.num_updates = 0U;

    mon_params.file_details_cfg.file_count = 0U;

    mock_mhc_status = MOCK_MHC_ConfigureApis(MOCK_MHC_API_MODULE_MONITORMODULE_CFG, &mon_params, 0);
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

#ifdef MHSI_TEST_OPEN_MODULE_BY_NAME_NO_MEMORY /* define this at the top when the test is needed */
static MHSI_CUNIT_STATUS Test_mhsi_Partition_OpenModuleByName_NoMemory(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x400;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_OpenModuleByName_NoMemory"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1U;
    open_mod_byname_param.tc_listener = Test_mhsi_OMBN_Listener;

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_UPDATES_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_DAY_NOMEM_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00025.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 25;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00023.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 23;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00025.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 25;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00021.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 21;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00031.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 31;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00015.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 15;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00031.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 31;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00015.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 15;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment4.db-v00021.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 21;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment4.db-v00013.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 13;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"eng-strings-segment5.db-v00043.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 43;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[17].file_name,"events-segment5.db-v00033.zlib");
    open_mod_byname_param.file_details_cfg.file_info[17].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[17].version = 33;
    open_mod_byname_param.file_details_cfg.file_info[17].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[17].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[18].file_name,"eng-strings-segment6.db-v00019.zlib");
    open_mod_byname_param.file_details_cfg.file_info[18].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[18].version = 17;
    open_mod_byname_param.file_details_cfg.file_info[18].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[18].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[19].file_name,"events-segment6.db-v00017.zlib");
    open_mod_byname_param.file_details_cfg.file_info[19].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[19].version = 17;
    open_mod_byname_param.file_details_cfg.file_info[19].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[19].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[20].file_name,"eng-strings-segment7.db-v00039.zlib");
    open_mod_byname_param.file_details_cfg.file_info[20].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[20].version = 39;
    open_mod_byname_param.file_details_cfg.file_info[20].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[20].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[21].file_name,"events-segment7.db-v00035.zlib");
    open_mod_byname_param.file_details_cfg.file_info[21].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[21].version = 35;
    open_mod_byname_param.file_details_cfg.file_info[21].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[21].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[22].file_name,"eng-strings-segment8.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[22].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[22].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[22].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[22].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[23].file_name,"events-segment8.db-v00023.zlib");
    open_mod_byname_param.file_details_cfg.file_info[23].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[23].version = 23;
    open_mod_byname_param.file_details_cfg.file_info[23].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[23].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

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
#endif

#ifdef MHSI_TEST_OPEN_MODULE_BY_NAME_NO_MEMORY_IN_HDD /* Define this at top when needed */
static MHSI_CUNIT_STATUS Test_mhsi_Partition_OpenModuleByName_NoMemoryInHDD(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x500;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_OpenModuleByName_NoMemoryInHDD"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL;

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_UPDATES_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_DAY_NOMEMHDD_SRC_FILE_PATH);

    strcpy(open_mod_byname_param.file_details_cfg.file_info[0].file_name,"directory.db");
    open_mod_byname_param.file_details_cfg.file_info[0].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[0].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[0].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[0].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[1].file_name,"services.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[1].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[1].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[1].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[1].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[2].file_name,"eng-strings-segment0.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[2].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[2].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[2].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[2].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[3].file_name,"eng-strings-segment1.db-v00053.zlib");
    open_mod_byname_param.file_details_cfg.file_info[3].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[3].version = 53;
    open_mod_byname_param.file_details_cfg.file_info[3].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[3].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[4].file_name,"events-segment0.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[4].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[4].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[4].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[4].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[5].file_name,"events-segment1.db-v00041.zlib");
    open_mod_byname_param.file_details_cfg.file_info[5].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[5].version = 41;
    open_mod_byname_param.file_details_cfg.file_info[5].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[5].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[6].file_name,"group.db-v00001.zlib");
    open_mod_byname_param.file_details_cfg.file_info[6].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[6].version = 1;
    open_mod_byname_param.file_details_cfg.file_info[6].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[6].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[7].file_name,"binxml-content-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[7].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[7].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[7].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[7].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 6;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-groups-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00069.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 69;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00037.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 37;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00051.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 51;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00025.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 25;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[14].file_name,"eng-strings-segment4.db-v00057.zlib");
    open_mod_byname_param.file_details_cfg.file_info[14].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[14].version = 57;
    open_mod_byname_param.file_details_cfg.file_info[14].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[14].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[15].file_name,"events-segment4.db-v00037.zlib");
    open_mod_byname_param.file_details_cfg.file_info[15].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[15].version = 37;
    open_mod_byname_param.file_details_cfg.file_info[15].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[15].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[16].file_name,"eng-strings-segment5.db-v00105.zlib");
    open_mod_byname_param.file_details_cfg.file_info[16].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[16].version = 105;
    open_mod_byname_param.file_details_cfg.file_info[16].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[16].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[17].file_name,"events-segment5.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[17].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[17].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[17].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[17].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[18].file_name,"eng-strings-segment6.db-v00083.zlib");
    open_mod_byname_param.file_details_cfg.file_info[18].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[18].version = 83;
    open_mod_byname_param.file_details_cfg.file_info[18].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[18].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[19].file_name,"events-segment6.db-v00033.zlib");
    open_mod_byname_param.file_details_cfg.file_info[19].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[19].version = 33;
    open_mod_byname_param.file_details_cfg.file_info[19].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[19].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[20].file_name,"eng-strings-segment7.db-v00083.zlib");
    open_mod_byname_param.file_details_cfg.file_info[20].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[20].version = 83;
    open_mod_byname_param.file_details_cfg.file_info[20].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[20].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[21].file_name,"events-segment7.db-v00049.zlib");
    open_mod_byname_param.file_details_cfg.file_info[21].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[21].version = 49;
    open_mod_byname_param.file_details_cfg.file_info[21].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[21].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[22].file_name,"eng-strings-segment8.db-v00073.zlib");
    open_mod_byname_param.file_details_cfg.file_info[22].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[22].version = 73;
    open_mod_byname_param.file_details_cfg.file_info[22].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[22].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[23].file_name,"events-segment8.db-v00039.zlib");
    open_mod_byname_param.file_details_cfg.file_info[23].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[23].version = 39;
    open_mod_byname_param.file_details_cfg.file_info[23].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[23].delay_in_ms = TEST_MHSI_UPDATES_FILE_OBMN_DELAY;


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
#endif

static void Test_mhsi_Partition_SchedInfoLIstener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                                   MHSI_API_SCHEDULE_INFO*             schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_SchedInfoLIstener"));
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

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE"));
            f_test_mhsi_updates_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_EXTENDED_INFO_AVAILABLE;
            if(true == f_test_wait_for_extended_info)
            {
                MHSI_CUNIT_LOG_INFO(("Posted sem f_test_mhsi_extended_info"));
                Test_PostSem(&f_test_mhsi_extended_info);
                (void)sleep(1U);
            }
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            f_test_mhsi_updates_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            MHSI_CUNIT_LOG_INFO(("Posted sem f_test_mhsi_updates_complete"));
            Test_PostSem(&f_test_mhsi_updates_complete);
            (void)sleep(1U);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE"));
            f_test_mhsi_updates_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE;
            MHSI_CUNIT_LOG_INFO(("Posted sem f_test_mhsi_updates_complete"));
            Test_PostSem(&f_test_mhsi_updates_complete);
            (void)sleep(1U);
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


static void Test_mhsi_Partition_DirDBCb(MHSI_QC_DIRECTORY_DB_INFO *directory_db_info)
{
    uint32_t seg_depth_in_sec = 0U;
    char     sig_string[20];
    uint8_t  ii;

    if(((TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_AFTER_DEPTH == f_test_mhsi_updates_dbinfo_criteria->type) ||
        (TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH == f_test_mhsi_updates_dbinfo_criteria->type))
        &&
        ((false == f_test_mhsi_updates_dbinfo_found) &&
        (MHSI_SPEC_FILE_USAGE_EVENT == directory_db_info->usage)))
    {
        seg_depth_in_sec = (directory_db_info->end_date_time - directory_db_info->start_date_time);
        f_test_mhsi_updates_depth_till_now += (seg_depth_in_sec);

        switch(f_test_mhsi_updates_dbinfo_criteria->type)
        {
            case TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_AFTER_DEPTH:
                if(f_test_mhsi_updates_depth_till_now > f_test_mhsi_updates_dbinfo_criteria->param.depth)
                {
                    *f_test_mhsi_updates_dbinfo = *directory_db_info;
                    f_test_mhsi_updates_dbinfo_found = true;
                }
                break;

            case TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH:

                if(f_test_mhsi_updates_depth_till_now >= f_test_mhsi_updates_dbinfo_criteria->param.depth)
                {
                    if(0U == f_test_mhsi_updates_prev_dbinfo.start_date_time)
                    {
                        *f_test_mhsi_updates_dbinfo = *directory_db_info;
                    }
                    else
                    {
                        *f_test_mhsi_updates_dbinfo = f_test_mhsi_updates_prev_dbinfo;
                    }
                    f_test_mhsi_updates_dbinfo_found = true;
                }
                f_test_mhsi_updates_prev_dbinfo = *directory_db_info;
                break;

            default:
                break;
        }
    }
    else if(TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE == f_test_mhsi_updates_dbinfo_criteria->type)
    {
        if((MHSI_SPEC_FILE_USAGE_EVENT == directory_db_info->usage) ||
           (MHSI_SPEC_FILE_USAGE_STRING == directory_db_info->usage))
        {
            for(ii = f_test_mhsi_updates_dbinfo_criteria->param.seg_range.seg_start;
                ii <= f_test_mhsi_updates_dbinfo_criteria->param.seg_range.seg_end;
                ii++)
            {
                sprintf(sig_string,"segment%d.db",ii);
                if(strstr(directory_db_info->filename, sig_string))
                {
                    f_test_mhsi_updates_dbinfo_tot_seg_size += directory_db_info->size;
                    if(directory_db_info->size > f_test_mhsi_updates_dbinfo_max_dcmp_size)
                    {
                        f_test_mhsi_updates_dbinfo_max_dcmp_size = directory_db_info->size;
                    }

                    if(directory_db_info->compressed_size > f_test_mhsi_updates_dbinfo_max_com_size)
                    {
                        f_test_mhsi_updates_dbinfo_max_com_size = directory_db_info->compressed_size;
                    }
                }
                else
                {
                }
            }
        }
        else if((MHSI_SPEC_FILE_USAGE_SERVICE == directory_db_info->usage) ||
                (MHSI_SPEC_FILE_USAGE_GROUP == directory_db_info->usage) ||
                (MHSI_SPEC_FILE_USAGE_EVENT_BINXML == directory_db_info->usage) ||
                (MHSI_SPEC_FILE_USAGE_GROUP_BINXML == directory_db_info->usage) ||
                (MHSI_SPEC_FILE_USAGE_CONTENT_BINXML == directory_db_info->usage))
        {
            f_test_mhsi_updates_dbinfo_tot_seg_size += directory_db_info->size;
        }
        else
        {
        }
    }
    else
    {
    }
}

static void Test_mhsi_Partition_GetDBInfo(TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA *criteria,
                                          char                                  *dir_db_path,
                                          void                                  *info)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_IFTOCC_DIR_CRITERIA request_criteria;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_Partition_GetDBInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_updates_dbinfo_criteria = criteria;

    f_test_mhsi_updates_dbinfo = (MHSI_QC_DIRECTORY_DB_INFO*)info;
    f_test_mhsi_updates_dbinfo_found = false;
    f_test_mhsi_updates_depth_till_now = 0U;
    f_test_mhsi_updates_prev_dbinfo.start_date_time = 0U;

    f_test_mhsi_updates_dbinfo_tot_seg_size = 0U;
    f_test_mhsi_updates_dbinfo_max_dcmp_size = 0U;
    f_test_mhsi_updates_dbinfo_max_com_size = 0U;

    request_criteria.directory_db_name = dir_db_path;
    request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
    request_criteria.element.language = NULL;
    request_criteria.directory_db_callback = Test_mhsi_Partition_DirDBCb;
    status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);

    TEST_ASSERT_EQUAL(status, MHSI_INT_STATUS_OK);

    if((criteria->type == TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH) &&
       (f_test_mhsi_updates_dbinfo_found == false))
    {
        *(MHSI_QC_DIRECTORY_DB_INFO*)info = f_test_mhsi_updates_prev_dbinfo;
    }
    /* for size criteria we also need sizes of the string segments */
    else if(criteria->type == TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE)
    {
        request_criteria.element.language = MHSI_CUNIT_LANGUAGE_PREF_1;
        request_criteria.directory_db_callback = Test_mhsi_Partition_DirDBCb;
        status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);

        TEST_ASSERT_EQUAL(status, MHSI_INT_STATUS_OK);

        *(uint32_t *)info = (f_test_mhsi_updates_dbinfo_tot_seg_size +
                             (TEST_MHSI_CONFIG_ACQU_BUFFER_FACTOR * f_test_mhsi_updates_dbinfo_max_dcmp_size) +
                             (TEST_MHSI_CONFIG_ACQU_BUFFER_FACTOR * f_test_mhsi_updates_dbinfo_max_com_size) +
                             MHSI_CC_DIRDB_RESERVED_MEMORY_SIZE +
                             TEST_MHSI_CONFIG_ACQU_SEARCH_DB_SIZE +
                             TEST_MHSI_CONFIG_ACQU_MEMORY_BUFFER); /* add a very small buffer */

        /*convert to KB */
        *(uint32_t *)info = (*(uint32_t *)info)/TEST_MHSI_CONFIG_ACQU_BYTES_TO_KB;
    }
    else
    {
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

static void Test_mhsi_Partition_GetSizeForSegmentsJustEnough(uint32_t seg_start,
                                                              uint32_t seg_end,
                                                              char *dir_db_path,
                                                              uint32_t *required_size)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    uint32_t              size;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE;
    crit.param.seg_range.seg_start = seg_start;
    crit.param.seg_range.seg_end = seg_end;

    Test_mhsi_Partition_GetDBInfo(&crit,
                                   dir_db_path,
                                   (void *)&size);

    *required_size = size;
}

static void Test_mhsi_Partition_GetSizeForSegmentsAdequate(uint32_t seg_start,
                                                            uint32_t seg_end,
                                                            char *dir_db_path,
                                                            uint32_t *required_size)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    uint32_t              size;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE;
    crit.param.seg_range.seg_start = seg_start;
    crit.param.seg_range.seg_end = seg_end;

    Test_mhsi_Partition_GetDBInfo(&crit,
                                   dir_db_path,
                                   (void *)&size);

    (*required_size) = size + size + (size/2U);
}

#ifdef MHSI_TEST_PARTITION_GET_SIZE_FOR_SEG_IN_ADEQUATE /* Define this at top when needed */
static void Test_mhsi_Partition_GetSizeForSegmentsInAdequate(uint32_t seg_start,
                                                              uint32_t seg_end,
                                                              char *dir_db_path,
                                                              uint32_t *required_size)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    uint32_t              size;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE;
    crit.param.seg_range.seg_start = seg_start;
    crit.param.seg_range.seg_end = seg_end;

    Test_mhsi_Partition_GetDBInfo(&crit,
                                   dir_db_path,
                                   (void *)&size);

    (*required_size) = size - (size/2U);
}
#endif

static void Test_mhsi_ConfigAndStartMHSI(TEST_MHSI_START_PARAMS               *start_params,
                                           TEST_MHSI_OPEN_MODULE_BY_NAME        open_module_by_name)
{

    MHSI_API_STATUS                     mhsi_status = MHSI_API_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS                   mhsi_cunit_status       = MHSI_CUNIT_STATUS_NOT_OK;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAndStartMHSI"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Configure Mock MHC APIs */
    mhsi_cunit_status = ConfigAcquisition_TestcaseCfg(open_module_by_name);
    if(mhsi_cunit_status == MHSI_CUNIT_STATUS_OK)
    {
        /* Register Schedule Info Listener, configure acquisition parameters and Do MHSI Satrt */
        mhsi_status = Test_MHSI_SchInfoListConfigAndStart(start_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Test_MHSI_SchInfoListConfigAndStart, mhsi_status:[0x%x]", mhsi_status));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("ConfigAcquisition_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }
}


/*****************************************************************************
*                               TEST CASES
******************************************************************************/
/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_InvalidParam
 * Verifies that the APIs return right error statuses when invalid parameters are paassed.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_Partition_InvalidParam(void)
{
    MHSI_API_STATUS mhsi_status;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;
    MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO sched_info;
    MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO depth_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_InvalidParam"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(NULL);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_LASTVALUE;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = NULL;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);

    depth_info.partition_type = MHSI_API_STORAGE_PARTITION_TYPE_STATIC;
    depth_info.storage_size = 0U;
    sched_info.num_of_schedule_config = 1U;
    sched_info.schedule_depth_info = &depth_info;

    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = &sched_info;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


static void Test_MHSI_Disk_Req_Listner(uint32_t  partition_indx, MHSI_API_PARTITION_USAGE   usage)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Disk_Req_Listner"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    switch(usage)
    {
        case MHSI_API_PARTITION_USAGE_REQUEST:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_DISK_USAGE_REQUEST has arrived. "));
            f_test_mhsi_config_partition_index = partition_indx;
            MHSI_CUNIT_LOG_INFO(("Posted sem f_test_mhsi_config_disk_req_sem"));
            Test_PostSem(&f_test_mhsi_config_disk_req_sem);
            (void)sleep(1U);
        break;

        case MHSI_API_PARTITION_USAGE_FINISHED:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_PARTITION_USAGE_FINISHED has arrived. "));
            if(/*true == f_test_mhsi_updates_need_disk_finished_sem*/1)
            {
                MHSI_CUNIT_LOG_INFO(("Posted sem f_test_mhsi_config_disk_req_sem"));
                Test_PostSem(&f_test_mhsi_config_disk_req_sem);
                f_test_mhsi_updates_need_disk_finished_sem = false;
                (void)sleep(1U);
            }
        break;

        default:
            MHSI_CUNIT_LOG_INFO(("default case"));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}


MHSI_API_STATUS Test_mhsi_partition_GetEventList(void)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_OUTPUT_EVENT_EX output_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[10];
    MHSI_API_EVENT_RESULT event_results[10];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint32_t memory_chunk_value = 0;
    uint16_t num_results = 0U;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_partition_GetEventList"));

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = 0U;
    start_time_info.inclusive_start_time = false;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = 0xFFFFFFFF;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_END_TIME);

    service_ref.service_reference = &f_test_mhsi_updates_service_ref;
    service_ref.num_of_service_refs = 1;

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[2].element.aggr_data.pdata = &service_ref;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;
    input_event.num_of_results = 10U;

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

    output_event.event_results = event_results;

    status = MHSI_API_ComputeMemorySize(input_event.request_fields,
                                        input_event.in_param_bag,
                                        input_event.num_of_params,
                                        &memory_chunk_value);

    input_event.memory_chunk = (uint8_t *)malloc(10U * memory_chunk_value);
    input_event.memory_size = 10U * memory_chunk_value;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);
    printf("%s, %d : status = 0x%X, result_count = %d expected count = %d\n",__FILE__,
                                                                             __LINE__,
                                                                             status,
                                                                             num_results,
                                                                             10U);
    TEST_ASSERT_EQUAL(true,(num_results >= 10U));

    status = MHSI_API_GetEventInformationEx(&input_event, &output_event);

    if ( status == MHSI_API_STATUS_OK )
        TEST_example_CheckInfo(&output_event);

    free(input_event.memory_chunk);
    return status;
}

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_FTCSuccess
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_Partition_FTCSuccess(void)
{
    MHSI_API_STATUS             mhsi_status;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_FTCSuccess"));
    MHSI_CUNIT_LOG_FN_ENTRY();



    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* Configure two partitions now before notifying that they're ready to use */
    acquisition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    acquisition_config_info.config_param_info.schedule_acquisition_info = &f_mhsi_test_updates_dual_memory;
    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&acquisition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    f_test_mhsi_expected_file = 1U;

    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName);

    /*  FTC */
    TEST_WAIT_FOR_DISK_REQUEST();

    MHSI_CUNIT_LOG_INFO(("Waiting for service db request notification"));

    TEST_WAIT_FOR_ALL_SEGMENTS();
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;

    TEST_WAIT_FOR_DISK_FINISHED();

    TEST_WAIT_FOR_SCHED_COMPLETE();

#if 0
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));

    Test_PostSem(&f_test_mhsi_unblock_callback);


    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /* if disk is not available, collection should complete atleast in RAM*/
    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    /* Set Disk to be Available */
    mhsi_status = MHSI_API_SetPartitionState(1U,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);


    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments request notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /* FTC completed successfully in disk as well*/
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    f_test_mhsi_num_updated_files = 0U;



    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_DiskDownBeforeFTC
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_DISK_DOWN_BEFORE_FTC /* Define this at top when needed */
static void Test_MHSI_Partition_DiskDownBeforeFTC(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_DiskDownBeforeFTC"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /* Disk not available*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);

    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName);

    /*  FTC */

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_DISK_FINISHED();

    TEST_WAIT_FOR_SCHED_COMPLETE();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    (void)sleep(TEST_MHSI_UPDATES_ARBITRARY_SLEEP);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /* if disk is not available, collection should complete atleast in RAM*/
    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    /* Disk available*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /*  FTC */

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for all segments request notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    /* now since disk is available, collection should complete in DISK as well */

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_DiskDownDuringFTC
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_DISK_DOWN_DURING_FTC /* Define this at top when needed */
static void Test_MHSI_Partition_DiskDownDuringFTC(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_DiskDownDuringFTC"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    f_test_mhsi_expected_file = 1U;


    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);

    /*  FTC */
    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_ALL_SEGMENTS();

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for service db request notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for 1st segment request notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;


    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    /* Disk spinning down in mid of collection */
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);

    TEST_WAIT_FOR_DISK_REQUEST();
#if 0
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif
    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_MIN_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    /* Disk spins up and availabe for MHSI*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments request notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    f_test_mhsi_updates_need_disk_finished_sem = true;
    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);


    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_DiskDownDuringFirstSegmentFTC
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_DISK_DOWN_DURING_FIRST_SEGMENT_FTC /* Define this at top when needed */
static void Test_MHSI_Partition_DiskDownDuringFirstSegmentFTC(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_DiskDownDuringFirstSegmentFTC"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* Need to know when first segment is under acquisition*/
    f_test_mhsi_expected_file = 1U;


    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName);

    /* Disk available*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /*  FTC */
    MHSI_CUNIT_LOG_INFO(("Waiting for service db to be requested"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));

    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif

    /* First segment under acquisition, so time to test FORCED_UNAVAILABLE */

    f_test_mhsi_expected_file = 1U;

    /* Disk spinning down in mid of collection */
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));

    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /* some files like group db will still go to partition 0*/
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /* Wait for the first segment to be acquired */
    MHSI_CUNIT_LOG_INFO(("Waiting for first segment to be requested"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    /* Sleep a little bit more for acquisition into the static partition to complete */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    /* collection complete in first partition */
    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_MIN_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);



    f_test_mhsi_updates_need_disk_finished_sem = true;

    /* Disk spins up and availabe for MHSI*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);


    TEST_WAIT_FOR_DISK_REQUEST();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received final number of files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /* wait for things t o settle down. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif


/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_MultipleTimeDiskDownDuringFTC
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_MULTIPLE_TIME_DISK_DOWN_DURING_FTC /* Define this at top when needed */
static void Test_MHSI_Partition_MultipleTimeDiskDownDuringFTC(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_MultipleTimeDiskDownDuringFTC"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();


    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    f_test_mhsi_expected_file = 1U;

    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);

    TEST_WAIT_FOR_DISK_REQUEST();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif

    MHSI_CUNIT_LOG_INFO(("Waiting for service DB requested notification"));
    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    f_test_mhsi_expected_file = 1U;

    TEST_WAIT_FOR_ALL_SEGMENTS();
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for 1st segment requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

    if(f_test_mhsi_num_updated_files > 0U)
    {
        f_test_mhsi_updates_need_disk_finished_sem = true;

        /* Disk spinning down after first segment collected */
        mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                                 MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);
        TEST_WAIT_FOR_DISK_REQUEST();
#if 0
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif
    }

    /* Disk available*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);


    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_ALL_SEGMENTS();
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting expected_num_files notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    /* Disk spinning down in mid of collection */
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting disk request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif
    /* wait for things to settle down. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_MIN_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);


    f_test_mhsi_updates_need_disk_finished_sem = true;

    /* Disk spins up and availabe for MHSI*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting expected_num_files notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting acquisition complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /* wait for things t o settle down. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif


/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateSuccess
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_Partition_UpdateSuccess(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateSuccess"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();


    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                   0U,
                                                   TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                   &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* expect all 7 segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;
    f_test_wait_for_extended_info = true;


    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName2);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /*  FTC */
    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_ASSERT_EQUAL(f_test_mhsi_config_partition_index, 1U);

    /*  FTC */
    TEST_WAIT_FOR_EXTENDED_INFO();
    TEST_WAIT_FOR_END_OF_ACQU();
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for extended info notification"));
    TEST_WaitForSem(&f_test_mhsi_extended_info,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received extended info notification"));
    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    f_test_mhsi_num_updated_files = 0U;


    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_2_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);


    /* Update */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        /* disk request comes two times, once when full update starts
           and once after min depth is acquired and max depth starts(as FTC)*/
        TEST_WAIT_FOR_DISK_REQUEST();

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }


    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_EXTENDED_INFO();
    TEST_WAIT_FOR_END_OF_ACQU();
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);


    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    TEST_WAIT_FOR_DISK_FINISHED();

    TEST_WAIT_FOR_SCHED_COMPLETE();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    f_test_wait_for_extended_info = false;

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateBeforeFTC
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_Partition_UpdateBeforeFTC(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateBeforeFTC"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                   0U,
                                                   TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                   &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* Disk Available*/

    /* expect only half the number of segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;

    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName2);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    /* Update arrives in mid of FTC */
    MHSI_CUNIT_LOG_INFO(("FTC halfway through... trigger update."));
    /* trigger update */
    f_test_mhsi_update_now = true;
    f_test_mhsi_num_updated_files = 0U;


    /* now configure mock for updates. */
    MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
    mhsi_status = Test_mhsi_Partition_OpenModuleByName();
    TEST_ASSERT_EQUAL(mhsi_status, 0U);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /* Update completes successfully */
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);


    TEST_WAIT_FOR_DISK_FINISHED();

    TEST_WAIT_FOR_SCHED_COMPLETE();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /* wait for rest of the files to be acquired*/
    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif
    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateSuccessWithFilesDelete
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_UPDATE_SUCCESS_WITH_FILES_DELETE /* Define this at top when needed */
static void Test_MHSI_Partition_UpdateSuccessWithFilesDelete(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateSuccessWithFilesDelete"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                   0U,
                                                   TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                   &(f_mhsi_test_updates_dual_storage[0].storage_size));

    /* Just enough memory for FTC is reserved */
    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(1U,
                                                TEST_MHSI_UPDATES_NUM_SEG_IN_DEFAULT_DEPTH,
                                                TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring Min Depth = %d",TEST_MHSI_UPDATES_DEFAULT_DEPTH));
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_DEFAULT_DEPTH;


    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* expect only one segment to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

    /* Disk Available*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName2);
    /*restore original value*/
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_MIN_DEPTH;


    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    /*  FTC */
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_2_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    /* Update */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;
        (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }


    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif
    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    MHSI_CUNIT_LOG_ERR(("WAITING TO CHECK FILES IN DESTINATION"));
    MHSI_CUNIT_LOG_ERR(("WAITING TO CHECK FILES IN DESTINATION"));
    (void)sleep(30U);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateInterrupted
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_UPDATE_INTERRUPTED /* Define this at top when needed */
static void Test_MHSI_Partition_UpdateInterrupted(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateInterrupted"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring Min Depth = %d",TEST_MHSI_UPDATES_DEFAULT_DEPTH));
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_DEFAULT_DEPTH;

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));


    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;

    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName2);

    /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /*restore original value*/
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_MIN_DEPTH;


    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_2_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    /* expect only half the number of segments to be collected before forcing the partition unavailable*/
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

    /* Update */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;


        TEST_WAIT_FOR_DISK_REQUEST();
#if 0
        MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif
        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);


    /* Disk spin down in mid of update*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);


    TEST_WAIT_FOR_DISK_FINISHED();

    TEST_WAIT_FOR_SCHED_COMPLETE();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    /* since we are interrupting update process by forcing the last partition down,
       we can only verify that the minimum depth(first semnent for this test) is acquired. */
    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);


    /* Disk spins up */
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);


    /* We need to recieve the second SCHEDULE_COMPLETED during updates,
       one was for min depth and this one is for max */
    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif
    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateNoDisk
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_UPDATE_NO_DISK /* Define this at top when needed */
static void Test_MHSI_Partition_UpdateNoDisk(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateNoDisk"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* expect all segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;

    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName2);
    /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_2_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);
    /* Disk going down */
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    /* expect only first segments to be collected */
    f_test_mhsi_expected_file = 1U;

    /* Update */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

#if 0
        MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
#endif
        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    TEST_WAIT_FOR_DISK_REQUEST();

    MHSI_CUNIT_LOG_INFO(("Waiting for service DB requested notification",f_test_mhsi_expected_file));
    TEST_WAIT_FOR_ALL_SEGMENTS();

    TEST_WAIT_FOR_ALL_SEGMENTS();

   TEST_WAIT_FOR_SCHED_COMPLETE();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition requested notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for service DB requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);


    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_MIN_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    (void)sleep(TEST_MHSI_UPDATES_ARBITRARY_SLEEP);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_NoMemoryForUpdate
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_NO_MEMORY_FOR_UPDATE /* Define this at top when needed */
static void Test_MHSI_Partition_NoMemoryForUpdate(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_NoMemoryForUpdate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    /* Configure first partition withj less memory so that there is enough memory for FTC,
       But not for collection */
    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(0U,
                                                     0U,
                                                     TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                     &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;

    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_NOMEM_SRC_FILE_PATH;/* the first segment size is huge*/


    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName2);

    /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    f_test_mhsi_num_updated_files = 0U;

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_2_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    /* Update */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

    }

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_failed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_failed notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_NoMemoryInHDDForUpdate
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_NO_MEMORY_IN_HDD_FOR_UPDATE /* Define this at top when needed */
static void Test_MHSI_Partition_NoMemoryInHDDForUpdate(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_NoMemoryInHDDForUpdate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                   0U,
                                                   TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                   &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsJustEnough(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_NOMEMHDD_SRC_FILE_PATH;/* segment sizes are huge */

    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;

    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName2);

    /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_2_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_2_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;
        (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE);

    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_NOMEMHDD_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_NOMEMHDD_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_SecondUpdateDuringPartitionDown
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_SECOND_MEMORY_DURING_PARTITION_DOWN /* Define this at top when needed */
static void Test_MHSI_Partition_SecondUpdateDuringPartitionDown(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_SecondUpdateDuringPartitionDown"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                   0U,
                                                   TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                   &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring Min Depth = %d",TEST_MHSI_UPDATES_DEFAULT_DEPTH));
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_DEFAULT_DEPTH;

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));


    /* expect all 7 segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;

    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_2_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName3);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);


        /*restore original value*/
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_MIN_DEPTH;

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();
#if 0
    /*  FTC */
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    TEST_ASSERT_EQUAL(f_test_mhsi_config_partition_index, 1U);

    /*  FTC */
    MHSI_CUNIT_LOG_INFO(("Waiting for all segments requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_1_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    /* Update */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
        mhsi_status = Test_mhsi_Partition_OpenModuleByName2();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }


    /* Disk going down */
    f_test_mhsi_updates_need_disk_finished_sem = true;
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    {
        MHSI_CUNIT_LOG_INFO(("Disk down during... trigger second update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));


    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);


    MHSI_CUNIT_LOG_INFO(("Waiting for all segments requested notification"));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif
    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateOverUpdate
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_Partition_UpdateOverUpdate(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateOverUpdate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring Min Depth = %d",TEST_MHSI_UPDATES_DEFAULT_DEPTH));
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_DEFAULT_DEPTH;

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* expect all segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;
    f_test_wait_for_extended_info = true;


    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_2_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName3);

    /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /*restore original value*/
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_MIN_DEPTH;


    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_EXTENDED_INFO();

    TEST_WAIT_FOR_ALL_SEGMENTS();

    TEST_WAIT_FOR_SCHED_COMPLETE();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_1_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    /*  Update  */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        TEST_WAIT_FOR_DISK_REQUEST();

        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
        mhsi_status = Test_mhsi_Partition_OpenModuleByName2_OBMN();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    /*Now configure second update */
    mhsi_status = Test_mhsi_Partition_OpenModuleByName2_MMEX();
    TEST_ASSERT_EQUAL(mhsi_status, 0U);

    TEST_WAIT_FOR_EXTENDED_INFO();

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif

    /*  Second update  */
    {
        MHSI_CUNIT_LOG_INFO(("Update in progress... trigger another update."));
        /* Trigger another update as soon as half the update files are collected*/
        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        TEST_WAIT_FOR_DISK_REQUEST();

        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }


    TEST_WAIT_FOR_EXTENDED_INFO();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for extended info notification"));
    TEST_WaitForSem(&f_test_mhsi_extended_info,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received extended info notification"));

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    /* Need to confirm this:
       For single update we get two SCHEDULE_COMPLETED notifications,
       But for final update in update during update, we get only one.
       Maybe because here min depth = max depth.
    */
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();

    f_test_wait_for_extended_info = false;

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateOverUpdateInFTC
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_IN_FTC /* Define this at top when needed */
static void Test_MHSI_Partition_UpdateOverUpdateInFTC(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateOverUpdateInFTC"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring Min Depth = %d",TEST_MHSI_UPDATES_DEFAULT_DEPTH));
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_DEFAULT_DEPTH;

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* expect all segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;


    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_2_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName3);

    /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /*restore original value*/
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_MIN_DEPTH;


    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    f_test_mhsi_num_updated_files = 0U;


    /*  Update  before FTC completes */
    {
        MHSI_CUNIT_LOG_INFO(("FTC halfway through... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
        mhsi_status = Test_mhsi_Partition_OpenModuleByName2_OBMN();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    /*Now configure second update */
    mhsi_status = Test_mhsi_Partition_OpenModuleByName2_MMEX();
    TEST_ASSERT_EQUAL(mhsi_status, 0U);

    /* Trigger another update as soon as half the update files are collected*/
    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif

    /*  Second update  */
    {
        MHSI_CUNIT_LOG_INFO(("Update in progress... trigger another update."));
        /* trigger update */
        f_test_mhsi_num_updated_files = 0U;

        f_test_mhsi_update_now = true;

        MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

        f_test_mhsi_updates_need_disk_finished_sem = true;

        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;

        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif
    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    /* Need to confirm this:
       For single update we get two SCHEDULE_COMPLETED notifications,
       But for final update in update during update, we get only one.
       Maybe because here min depth = max depth.
    */
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();


    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif


/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_UpdateOverUpdateInterrupted
 *------------------------------------------------------------------------------
 */
#ifdef MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_INTERRUPTED /* Define this at top when needed */
static void Test_MHSI_Partition_UpdateOverUpdateInterrupted(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateOverUpdateInterrupted"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                      0U,
                                                      TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                      &(f_mhsi_test_updates_dual_storage[0].storage_size));

    Test_mhsi_Partition_GetSizeForSegmentsAdequate(1U,
                                                    TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &(f_mhsi_test_updates_dual_storage[1].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring Min Depth = %d",TEST_MHSI_UPDATES_DEFAULT_DEPTH));
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_DEFAULT_DEPTH;

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* expect all segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;


    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_2_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName3);

    /* Disk available for FTC*/
    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_AVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

        /*restore original value*/
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_MIN_DEPTH;

    TEST_WAIT_FOR_DISK_REQUEST();

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_1_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    /*  Update  */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
        mhsi_status = Test_mhsi_Partition_OpenModuleByName2_OBMN();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    /*Now configure second update */
    mhsi_status = Test_mhsi_Partition_OpenModuleByName2_MMEX();
    TEST_ASSERT_EQUAL(mhsi_status, 0U);

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);
#endif
    /* Configure suspend and resume. */
    mhsi_status = Test_mhsi_Partition_SuspendResumeCfg();
    TEST_ASSERT_EQUAL(mhsi_status, 0U);

    /* suspend and resume - simulate signal loss and regain */
     MHSI_CUNIT_LOG_INFO(("Suspend MHSI"));
    mhsi_status = MHSI_API_Suspend();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

     MHSI_CUNIT_LOG_INFO(("Resume MHSI"));
    mhsi_status = MHSI_API_Resume();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    /*  Second update  */
    {
        MHSI_CUNIT_LOG_INFO(("Update in progress... trigger another update."));
        /* Trigger another update as soon as half the update files are collected*/
        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;
        f_test_mhsi_updates_need_disk_finished_sem = true;

        MHSI_CUNIT_LOG_INFO(("Waiting for partition request notification"));
        TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for partition finished notification"));
    TEST_WaitForSem(&f_test_mhsi_config_disk_req_sem,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif
    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    /* Need to confirm this:
       For single update we get two SCHEDULE_COMPLETED notifications,
       But for final update in update during update, we get only one.
       Maybe because here min depth = max depth.
    */
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_SetPartitionState(f_test_mhsi_config_partition_index,
                                             MHSI_API_PARTITION_STATE_UNAVAILABLE);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

#ifdef MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_SINGLE_PARTITION /* Define this at top when needed */
static void Test_MHSI_Partition_UpdateOverUpdateSinglePartition(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_UpdateOverUpdateSinglePartition"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_ResetSemCounters();

    f_mhsi_test_updates_dual_memory.num_of_schedule_config = 1U;
    Test_mhsi_Partition_GetSizeForSegmentsAdequate(0U,
                                                   TEST_MHSI_UPDATES_SEG_SEC_HALF_END,
                                                   TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                   &(f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_updates_dual_storage[0].storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring Min Depth = %d",TEST_MHSI_UPDATES_DEFAULT_DEPTH));
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_DEFAULT_DEPTH;

    mhsi_status = MHSI_API_RegisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_RegisterDiskStateListener, mhsi_status:[0x%x]", mhsi_status));

    /* expect all segments to be collected */
    f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;


    /*  FTC */
    f_test_mhsi_updates_src_path = TEST_MHSI_DAY_2_SRC_FILE_PATH;
    Test_mhsi_ConfigAndStartMHSI(&f_mhsi_test_updates_params_dual,
                                   Test_mhsi_Partition_OpenModuleByName3);

        /*restore original value*/
    f_mhsi_test_updates_params_dual.acqu_config->min_depth_hours = TEST_MHSI_UPDATES_MIN_DEPTH;
    f_mhsi_test_updates_dual_memory.num_of_schedule_config = 2U;

    TEST_WAIT_FOR_END_OF_ACQU();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif
    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_1_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_1_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);

    /*  Update  */
    if(MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED == f_test_mhsi_updates_status)
    {
        MHSI_CUNIT_LOG_INFO(("FTC complete... trigger update."));
        /* trigger update */
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB/2U;

        /* now configure mock for updates. */
        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        f_test_mhsi_updates_src_path = TEST_MHSI_DAY_3_SRC_FILE_PATH;
        mhsi_status = Test_mhsi_Partition_OpenModuleByName2_OBMN();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    /*Now configure second update */
    mhsi_status = Test_mhsi_Partition_OpenModuleByName2_MMEX();
    TEST_ASSERT_EQUAL(mhsi_status, 0U);

    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);


    /*  Second update  */
    {
        MHSI_CUNIT_LOG_INFO(("Update in progress... trigger another update."));
        /* Trigger another update as soon as half the update files are collected*/
        f_test_mhsi_expected_file = TEST_MHSI_UPDATES_NUM_SEG_IN_DIR_DB;
        f_test_mhsi_update_now = true;
        f_test_mhsi_num_updated_files = 0U;

        MHSI_CUNIT_LOG_INFO(("Configure MHC MOCK for update."));
        mhsi_status = Test_mhsi_Partition_OpenModuleByName();
        TEST_ASSERT_EQUAL(mhsi_status, 0U);
    }

    TEST_WAIT_FOR_ALL_SEGMENTS();

#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for %d segments requested notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_expected_num_files,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received expected_num_files notification"));
    Test_PostSem(&f_test_mhsi_unblock_callback);

    MHSI_CUNIT_LOG_INFO(("Waiting for acq_complete notification",f_test_mhsi_expected_file));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));

    TEST_ASSERT_EQUAL(f_test_mhsi_updates_status, MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);
#endif

    /* wait for sometime while MHSI acquires and decompressed the file. */
    (void)sleep(TEST_MHSI_UPDATES_SINGLE_FILE_SLEEP);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_MIN_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    /* Need to confirm this:
       For single update we get two SCHEDULE_COMPLETED notifications,
       But for final update in update during update, we get only one.
       Maybe because here min depth = max depth.
    */
#if 0
    MHSI_CUNIT_LOG_INFO(("Waiting for schedule completed notification"));
    TEST_WaitForSem(&f_test_mhsi_updates_complete,TEST_MHSI_UPDATES_SCHED_ACQU_TIMEOUT);
    MHSI_CUNIT_LOG_INFO(("Received acq_complete notification"));
#endif

    f_test_mhsi_num_updated_files = 0U;

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                            TEST_MHSI_DAY_3_DIR_DB_PATH,
                                            &f_test_mhsi_updates_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_UPDATES_DEFAULT_DEPTH,
                                                    TEST_MHSI_DAY_3_DIR_DB_PATH,
                                                    &f_test_mhsi_updates_service_ref);
    Test_mhsi_partition_GetEventList();

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_UPDATES_MHSI_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnregisterPartitionUsageListener(Test_MHSI_Disk_Req_Listner);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnregisterDiskUsageListener, mhsi_status:[0x%x]", mhsi_status));

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(f_mhsi_test_updates_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    Test_CheckSemCount();

//    MEM_DEBUGGER_CheckAllNode(__FILE__,__func__,__LINE__);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

void Test_Updates_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties;

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);

    service_properties.service_reference = f_test_mhsi_updates_service_ref;
    MHSI_API_AddToServiceLineUp(1U,&service_properties);

    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

/******************************************************************************/
static int Suite_Partition_Init(void)
/******************************************************************************/
{
    int retval = -1;
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_Partition_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();



    if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(TEST_MHSI_DAY_1_DIR_DB_START_TIME,
                                                                              &clock_cal))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_ConvertTimeDateToClockCalendar() FAILED"));
    }
    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_SetTime(&clock_cal,
                                                       0))
    {
        MHSI_CUNIT_LOG_ERR(("SYSTEMTIME_SetTime() FAILED"));
    }
    else
    {
        retval = 0U;
    }

    MHSI_Test_BB_RemoveSvcBinxmlSupport((MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG),
                                                 (MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG));

    MHSI_CUNIT_LOG_FN_EXIT(retval);

    return (retval);
}

/******************************************************************************/
static int Suite_Partition_CleanUp(void)
/******************************************************************************/
{
    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    return (SuiteCommonCleanUpFunc());
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_Update,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_UpdatesAndPartition(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[20];

    static CU_TestInfo test_client[] =
    {
                        /***********************************************************
                        *                   FIRST TIME COLLECTION                  *
                        ***********************************************************/
        {"[Partition] Add Svc lineup",                  Test_Updates_AddServiceLineup},
        { "[Partition]Invalid Param",                   Test_MHSI_Partition_InvalidParam},//done
        { "[Partition]Wait For Disk",                   Test_MHSI_Partition_FTCSuccess},//done


#ifdef MHSI_TEST_PARTITION_DISK_DOWN_BEFORE_FTC /* Define this at top when needed */
        { "[Partition]Disk Down Before FTC",            Test_MHSI_Partition_DiskDownBeforeFTC},/* Done */
#endif
#ifdef MHSI_TEST_PARTITION_DISK_DOWN_DURING_FTC /* Define this at top when needed */
        { "[Partition]Disk Down During FTC",            Test_MHSI_Partition_DiskDownDuringFTC},/* Done */
#endif
#ifdef MHSI_TEST_PARTITION_DISK_DOWN_DURING_FIRST_SEGMENT_FTC /* Define this at top when needed */
        { "[Partition]Disk Down During First segment FTC",
                                                        Test_MHSI_Partition_DiskDownDuringFirstSegmentFTC},/* done */
#endif
#ifdef MHSI_TEST_PARTITION_MULTIPLE_TIME_DISK_DOWN_DURING_FTC /* Define this at top when needed */
        { "[Partition]Multiple time Disk partition failure FTC",
                                                        Test_MHSI_Partition_MultipleTimeDiskDownDuringFTC},/* done. intermittent */
#endif
                        /***********************************************************
                        *                        UPDATES                           *
                        ***********************************************************/
         { "[Partition]Update Success",                  Test_MHSI_Partition_UpdateSuccess},//done
         { "[Partition]Update Before FTC",               Test_MHSI_Partition_UpdateBeforeFTC},//done
#ifdef MHSI_TEST_PARTITION_UPDATE_SUCCESS_WITH_FILES_DELETE /* Define this at top when needed */
        { "[Partition]Update Success with deleted files",
                                                        Test_MHSI_Partition_UpdateSuccessWithFilesDelete},/* unable to repro */
#endif
#ifdef MHSI_TEST_PARTITION_UPDATE_INTERRUPTED /* Define this at top when needed */
        { "[Partition]Update Interrupted",              Test_MHSI_Partition_UpdateInterrupted},/* done. */
#endif
#ifdef MHSI_TEST_PARTITION_UPDATE_NO_DISK /* Define this at top when needed */
        { "[Partition]Update No Partition",             Test_MHSI_Partition_UpdateNoDisk},/* done */
#endif

#ifdef MHSI_TEST_PARTITION_NO_MEMORY_FOR_UPDATE /* Define this at top when needed */
        { "[Partition]No Memory For Update",            Test_MHSI_Partition_NoMemoryForUpdate},/* done */
#endif
#ifdef MHSI_TEST_PARTITION_NO_MEMORY_IN_HDD_FOR_UPDATE /* Define this at top when needed */
        { "[Partition]No Memory In HDD For Update",
                                                        Test_MHSI_Partition_NoMemoryInHDDForUpdate},/* maybe tst case is invalid */
#endif
#ifdef MHSI_TEST_PARTITION_SECOND_MEMORY_DURING_PARTITION_DOWN /* Define this at top when needed */
        {"[Partition]Second Update during partition down", Test_MHSI_Partition_SecondUpdateDuringPartitionDown},
#endif
                        /***********************************************************
                        *                 UPDATES DURING UPDATES                   *
                        ***********************************************************/

        { "[Partition]Update Over Update",              Test_MHSI_Partition_UpdateOverUpdate},/* done */

#ifdef MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_IN_FTC /* Define this at top when needed */
        { "[Partition]Update Over Update In FTC",
                                                        Test_MHSI_Partition_UpdateOverUpdateInFTC},/* done */
#endif

#ifdef MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_INTERRUPTED /* Define this at top when needed */
        { "[Partition]Update Over Update Interrupted - with Suspend-Resume",
                                                        Test_MHSI_Partition_UpdateOverUpdateInterrupted},/* done */
#endif

#ifdef MHSI_TEST_PARTITION_UPDATE_OVER_UPDATE_SINGLE_PARTITION /* Define this at top when needed */
        { "[Partition]Update Over Update - Single Partition",   Test_MHSI_Partition_UpdateOverUpdateSinglePartition},/* done */
#endif
        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_FTC_and_Updates_with_Partition", Suite_Partition_Init, Suite_Partition_CleanUp, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_UpdatesAndPartition"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}

