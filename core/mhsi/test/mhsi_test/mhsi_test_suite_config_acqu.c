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
#include <sys/stat.h>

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
#include "dbengine_api.h"
#include "mhsi_qc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_depth_decider.h"
#include "mhsi_cc_fmgr_if.h"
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

#define SECS_IN_HOUR                                    (3600U)

/* These group of defines depend upon the repository of DBs used.
   Any change to the file list also needs change in the function Test_mhsi_ConfigAcqu_OpenModuleByName */
#define TEST_MHSI_CONFIG_ACQU_NUM_FILES                 (14U)
#define TEST_MHSI_CONFIG_ACQU_SRC_FILE_PATH             ("/NDS/test/upc_db/config_acqu/")
#define TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH               ("/NDS/test/upc_db/config_acqu/directory.db")
#define TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH             (168U)
#define TEST_MHSI_CONFIG_ACQU_NUM_SEG_IN_DIR_DB         (4U)
#define TEST_MHSI_CONFIG_ACQU_SVC_ID                    (102U)
#define TEST_MHSI_CONFIG_ACQU_TS_ID                     (65501U)
#define TEST_MHSI_CONFIG_ACQU_NET_ID                    (1U)
#define TEST_MHSI_CONFOG_ACQU_DEPTH_MARGIN              (54000U)
#define TEST_MHSI_CONFIG_ACQU_DIR_DB_START_TIME         (1325700000U)
/*
#define TEST_MHSI_CONFIG_ACQU_SVC_ID                    (4U)
#define TEST_MHSI_CONFIG_ACQU_TS_ID                     (20U)
#define TEST_MHSI_CONFIG_ACQU_NET_ID                    (12345U)
*/

#define TEST_MHSI_CONFIG_ACQU_LESSER_DEPTH              (TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH/3U)
#define TEST_MHSI_CONFIG_ACQU_MIN_DEPTH                 (48U)
#define TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START      (0U)
#define TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_END        ((TEST_MHSI_CONFIG_ACQU_NUM_SEG_IN_DIR_DB/2U) - 1U)
#define TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_START        (TEST_MHSI_CONFIG_ACQU_NUM_SEG_IN_DIR_DB/2U)
#define TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_END          (TEST_MHSI_CONFIG_ACQU_NUM_SEG_IN_DIR_DB - 1U)

#define TEST_MHSI_CONFIG_ACQU_APPLICATION_PID           (141U)

#define TEST_MHSI_CONFIG_ACQU_MAX_SEG                   (0xFFU)
#define TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT          (20971U)
#define TEST_MHSI_CONFIG_ACQU_RAM_PATH                  ("/NDS/MHSI/")

#define TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT          (20971U)
#define TEST_MHSI_CONFIG_ACQU_HDD_PATH                  ("/NDS/etc/")

#define TEST_MHSI_CONFIG_ACQU_PART0_PATH                ("/NDS/MHSI/part0/")
#define TEST_MHSI_CONFIG_ACQU_PART1_PATH                ("/NDS/MHSI/part1/")
#define TEST_MHSI_CONFIG_ACQU_PART2_PATH                ("/NDS/MHSI/part2/")

#define TEST_MHSI_CONFIG_ACQU_RAM_SIZE_MISCONFIG        (50U)
#define TEST_MHSI_CONFIG_ACQU_RAM_SIZE_JUST_ONE_SEG     (200U)

#define TEST_MHSI_CONFIG_ACQU_RAM_SIZE_INADQUATE        (TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT/2U)
#define TEST_MHSI_CONFIG_ACQU_HDD_SIZE_INADQUATE        (TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT/2U)

#define TEST_MHSI_CONFIG_ACQU_TIMEOUT                   (80U)
#define TEST_MHSI_CONFIG_STOP_TIMEOUT                   (15U)

#define TEST_MHSI_CONFIG_ACQU_BUFFER_FACTOR             (2U)
#define TEST_MHSI_CONFIG_ACQU_SEARCH_DB_SIZE            (20480U)
#define TEST_MHSI_CONFIG_ACQU_MEMORY_BUFFER             (2048U)

#define TEST_MHSI_CONFIG_ACQU_BYTES_TO_KB               (1024U)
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

static sem_t           f_test_mhsi_config_acqu_sem;
static MHSI_API_SCHEDULE_INFO_NOTIFICATION f_test_mhsi_config_acqu_status;

static TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA *f_test_mhsi_config_acqu_dbinfo_criteria;
static MHSI_QC_DIRECTORY_DB_INFO             *f_test_mhsi_config_acqu_dbinfo;
static MHSI_QC_DIRECTORY_DB_INFO             f_test_mhsi_config_acqu_prev_dbinfo;
static bool                                  f_test_mhsi_config_acqu_dbinfo_found = false;
static uint32_t                              f_test_mhsi_config_acqu_depth_till_now = 0U;
static uint32_t                              f_test_mhsi_config_acqu_dbinfo_tot_seg_size = 0U;
static uint32_t                              f_test_mhsi_config_acqu_dbinfo_max_dcmp_size = 0U;
static uint32_t                              f_test_mhsi_config_acqu_dbinfo_max_com_size = 0U;

static MHSI_API_SERVICE_REF f_test_mhsi_config_acqu_service_ref =
{
    TEST_MHSI_CONFIG_ACQU_SVC_ID,
    TEST_MHSI_CONFIG_ACQU_TS_ID,
    TEST_MHSI_CONFIG_ACQU_NET_ID
};

/****************************** prototypes *************************************/
static void Test_mhsi_ConfigAcqu_SchedInfoLIstener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                                   MHSI_API_SCHEDULE_INFO*             schedule_info);

static void Test_mhsi_ConfigAcqu_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info);
/*************************** sched depth info ***********************************/

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_ram_storage =
{
  MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
  MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
  TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT,
  (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
  TEST_MHSI_CONFIG_ACQU_MAX_SEG
};

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_ram_storage_just_one =
{
  MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
  MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
  TEST_MHSI_CONFIG_ACQU_RAM_SIZE_JUST_ONE_SEG,
  (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
  TEST_MHSI_CONFIG_ACQU_MAX_SEG
};

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_HDD_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    }
};

/* not used
static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_dual_storage_one_static_segment[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
      1U
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_HDD_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    }
};
*/

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_dual_storage_misconfig[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_RAM_SIZE_MISCONFIG,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_HDD_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    }
};

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_dual_storage_inadequate_ram_adequate[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_INADQUATE,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_HDD_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    }
};

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_dual_storage_inadequate_ram_just_one[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_RAM_SIZE_JUST_ONE_SEG,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_RAM_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_INADQUATE,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_HDD_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    }
};

/* not used
static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_config_acqu_three_partitions_depth_info[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_PART0_PATH,
      1U
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_PART1_PATH,
      1U
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_CONFIG_ACQU_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_CONFIG_ACQU_PART2_PATH,
      TEST_MHSI_CONFIG_ACQU_MAX_SEG
    }
};
*/

/*************************** sched acqu info ***********************************/

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_single_memory =
{
    1U,
    &f_mhsi_test_config_acqu_ram_storage
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_single_memory_just_one =
{
    1U,
    &f_mhsi_test_config_acqu_ram_storage_just_one
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_dual_memory =
{
    2U,
    &f_mhsi_test_config_acqu_dual_storage[0]
};

/* not used 
static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_dual_memory_one_static_segment =
{
    2U,
    &f_mhsi_test_config_acqu_dual_storage_one_static_segment[0]
};
*/

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_dual_memory_misconfig =
{
    2U,
    &f_mhsi_test_config_acqu_dual_storage_misconfig[0]
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_dual_inadequate_ram_just_one =
{
    2U,
    &f_mhsi_test_config_acqu_dual_storage_inadequate_ram_just_one[0]
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_dual_inadequate_ram_adequate =
{
    2U,
    &f_mhsi_test_config_acqu_dual_storage_inadequate_ram_adequate[0]
};

/* not used
static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_config_acqu_three_partitions_acq_info =
{
    3U,
    &f_mhsi_test_config_acqu_three_partitions_depth_info[0]
};
*/

/*************************** Test acqu config ***********************************/

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_single_path =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    &f_mhsi_test_config_acqu_single_memory
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_single_path_just_one =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_single_memory_just_one
};

/* not being used
static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_dual_path =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_dual_memory
};
*/

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_dual_low_depth =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_LESSER_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_dual_memory
};

/* not being used
static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_dual_one_static_segment =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_dual_memory_one_static_segment
};
*/

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_dual_path_misconfig =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_dual_memory_misconfig
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_dual_path_inadquate =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_dual_inadequate_ram_just_one
};

static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_dual_inadquate_ram_adequate =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_dual_inadequate_ram_adequate
};

/* not being used
static TEST_MHSI_ACQUISITION_CONFIG    f_mhsi_test_config_acqu_three_partitions_test_config =
{
    TEST_MHSI_CONFIG_ACQU_APPLICATION_PID,
    TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
    TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
    &f_mhsi_test_config_acqu_three_partitions_acq_info
};
*/

/*************************** Test acqu params ***********************************/
static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_single =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_single_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_mhsi_ConfigAcqu_ServiceAcquisitionListener
};

static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_single_just_one =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_single_path_just_one,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_mhsi_ConfigAcqu_ServiceAcquisitionListener
};

/* not being used 
static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_dual =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_dual_path,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_mhsi_ConfigAcqu_ServiceAcquisitionListener
};
*/

static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_dual_low_depth =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_dual_low_depth,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_mhsi_ConfigAcqu_ServiceAcquisitionListener
};

/* Not being used
static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_dual_one_static_segment =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_dual_one_static_segment,
    MHSI_CUNIT_LANGUAGE_PREF_1
};
*/

static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_dual_misconfig =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_dual_path_misconfig,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_mhsi_ConfigAcqu_ServiceAcquisitionListener
};

static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_dual_inadequate_ram_just_one =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_dual_path_inadquate,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_mhsi_ConfigAcqu_ServiceAcquisitionListener
};

static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_dual_inadequate_ram_adequate =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_dual_inadquate_ram_adequate,
    MHSI_CUNIT_LANGUAGE_PREF_1,
    Test_mhsi_ConfigAcqu_ServiceAcquisitionListener
};

/* not being used 
static TEST_MHSI_START_PARAMS f_mhsi_test_config_acqu_params_three_partitions =
{
    Test_mhsi_ConfigAcqu_SchedInfoLIstener,
    &f_mhsi_test_config_acqu_three_partitions_test_config,
    MHSI_CUNIT_LANGUAGE_PREF_1
};
*/

/*********************************************************************************
 *                            Private Functions                                  *
 *********************************************************************************/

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

static MHSI_CUNIT_STATUS Test_mhsi_ConfigAcqu_OpenModuleByName(void)
{
    MOCK_MHC_STATUS     mock_mhc_status = MOCK_MHC_STATUS_NOT_OK;
    MHSI_CUNIT_STATUS   status          = MHSI_CUNIT_STATUS_NOT_OK;
    MOCK_MHC_API_MODULE_OMBN_CFG_PARAMS open_mod_byname_param;

    static uint32_t handle = 0x100;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcqu_OpenModuleByName"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    open_mod_byname_param.num_ret_args = 1;
    open_mod_byname_param.tc_listener = NULL; /* currently not used */

    open_mod_byname_param.file_details_cfg.file_count = TEST_MHSI_CONFIG_ACQU_NUM_FILES;
    strcpy(open_mod_byname_param.file_details_cfg.src_storage_path, TEST_MHSI_CONFIG_ACQU_SRC_FILE_PATH);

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


    strcpy(open_mod_byname_param.file_details_cfg.file_info[8].file_name,"binxml-event-v00006.nsa");
    open_mod_byname_param.file_details_cfg.file_info[8].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[8].version = 5;
    open_mod_byname_param.file_details_cfg.file_info[8].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[8].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[9].file_name,"binxml-group-v00003.nsa");
    open_mod_byname_param.file_details_cfg.file_info[9].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[9].version = 3;
    open_mod_byname_param.file_details_cfg.file_info[9].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[9].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[10].file_name,"eng-strings-segment2.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[10].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[10].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[10].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[10].delay_in_ms = 0;


    strcpy(open_mod_byname_param.file_details_cfg.file_info[11].file_name,"eng-strings-segment3.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[11].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[11].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[11].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[11].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[12].file_name,"events-segment2.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[12].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[12].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[12].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[12].delay_in_ms = 0;

    strcpy(open_mod_byname_param.file_details_cfg.file_info[13].file_name,"events-segment3.db-v00000.zlib");
    open_mod_byname_param.file_details_cfg.file_info[13].file_handle = handle++;
    open_mod_byname_param.file_details_cfg.file_info[13].version = 0;
    open_mod_byname_param.file_details_cfg.file_info[13].event_id = MHC_API_EVENT_MODULE_OPENED;
    open_mod_byname_param.file_details_cfg.file_info[13].delay_in_ms = 0;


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


static void Test_mhsi_ConfigAcqu_SchedInfoLIstener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                                                   MHSI_API_SCHEDULE_INFO*             schedule_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcqu_SchedInfoLIstener"));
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
            f_test_mhsi_config_acqu_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
            sem_post(&f_test_mhsi_config_acqu_sem);
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
            MHSI_CUNIT_LOG_INFO(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));
            break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE:
            MHSI_CUNIT_LOG_ERR(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE"));
            f_test_mhsi_config_acqu_status = MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE;
            sem_post(&f_test_mhsi_config_acqu_sem);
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


static void Test_mhsi_ConfigAcqu_DirDBCb(MHSI_QC_DIRECTORY_DB_INFO *directory_db_info)
{
    uint32_t seg_depth_in_sec = 0U;
    char     sig_string[20];
    uint8_t  ii;

    if(((TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_AFTER_DEPTH == f_test_mhsi_config_acqu_dbinfo_criteria->type) ||
        (TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH == f_test_mhsi_config_acqu_dbinfo_criteria->type))
        &&
        ((false == f_test_mhsi_config_acqu_dbinfo_found) &&
        (MHSI_SPEC_FILE_USAGE_EVENT == directory_db_info->usage)))
    {
        seg_depth_in_sec = (directory_db_info->end_date_time - directory_db_info->start_date_time);
        f_test_mhsi_config_acqu_depth_till_now += (seg_depth_in_sec);

        switch(f_test_mhsi_config_acqu_dbinfo_criteria->type)
        {
            case TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_AFTER_DEPTH:
                if(f_test_mhsi_config_acqu_depth_till_now > f_test_mhsi_config_acqu_dbinfo_criteria->param.depth)
                {
                    *f_test_mhsi_config_acqu_dbinfo = *directory_db_info;
                    f_test_mhsi_config_acqu_dbinfo_found = true;
                }
                break;

            case TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH:

                if(f_test_mhsi_config_acqu_depth_till_now >= f_test_mhsi_config_acqu_dbinfo_criteria->param.depth)
                {
                    if(0U == f_test_mhsi_config_acqu_prev_dbinfo.start_date_time)
                    {
                        *f_test_mhsi_config_acqu_dbinfo = *directory_db_info;
                    }
                    else
                    {
                        *f_test_mhsi_config_acqu_dbinfo = f_test_mhsi_config_acqu_prev_dbinfo;
                    }
                    f_test_mhsi_config_acqu_dbinfo_found = true;
                }
                f_test_mhsi_config_acqu_prev_dbinfo = *directory_db_info;
                break;

            default:
                break;
        }
    }
    else if(TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE == f_test_mhsi_config_acqu_dbinfo_criteria->type)
    {
        if((MHSI_SPEC_FILE_USAGE_EVENT == directory_db_info->usage) ||
           (MHSI_SPEC_FILE_USAGE_STRING == directory_db_info->usage))
        {
            for(ii = f_test_mhsi_config_acqu_dbinfo_criteria->param.seg_range.seg_start;
                ii <= f_test_mhsi_config_acqu_dbinfo_criteria->param.seg_range.seg_end;
                ii++)
            {
                sprintf(sig_string,"segment%d.db",ii);
                if(strstr(directory_db_info->filename, sig_string))
                {
                    f_test_mhsi_config_acqu_dbinfo_tot_seg_size += directory_db_info->size;
                    if(directory_db_info->size > f_test_mhsi_config_acqu_dbinfo_max_dcmp_size)
                    {
                        f_test_mhsi_config_acqu_dbinfo_max_dcmp_size = directory_db_info->size;
                    }

                    if(directory_db_info->compressed_size > f_test_mhsi_config_acqu_dbinfo_max_com_size)
                    {
                        f_test_mhsi_config_acqu_dbinfo_max_com_size = directory_db_info->compressed_size;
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
            f_test_mhsi_config_acqu_dbinfo_tot_seg_size += directory_db_info->size;
        }
        else
        {
        }
    }
    else
    {
    }
}

static void Test_mhsi_ConfigAcqu_GetDBInfo(TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA *criteria,
                                           char                                  *dir_db_path,
                                           void                                  *info)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_IFTOCC_DIR_CRITERIA request_criteria;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcqu_GetDBInfo"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_test_mhsi_config_acqu_dbinfo_criteria = criteria;

    f_test_mhsi_config_acqu_dbinfo = (MHSI_QC_DIRECTORY_DB_INFO*)info;
    f_test_mhsi_config_acqu_dbinfo_found = false;
    f_test_mhsi_config_acqu_depth_till_now = 0U;
    f_test_mhsi_config_acqu_prev_dbinfo.start_date_time = 0U;

    f_test_mhsi_config_acqu_dbinfo_tot_seg_size = 0U;
    f_test_mhsi_config_acqu_dbinfo_max_dcmp_size = 0U;
    f_test_mhsi_config_acqu_dbinfo_max_com_size = 0U;

    request_criteria.directory_db_name = dir_db_path;
    request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
    request_criteria.element.language = NULL;
    request_criteria.directory_db_callback = Test_mhsi_ConfigAcqu_DirDBCb;
    status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);

    TEST_ASSERT_EQUAL(status, MHSI_INT_STATUS_OK);

    if((criteria->type == TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH) &&
       (f_test_mhsi_config_acqu_dbinfo_found == false))
    {
        *(MHSI_QC_DIRECTORY_DB_INFO*)info = f_test_mhsi_config_acqu_prev_dbinfo;
    }
    /* for size criteria we also need sizes of the string segments */
    else if(criteria->type == TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE)
    {
        request_criteria.element.language = MHSI_CUNIT_LANGUAGE_PREF_1;
        request_criteria.directory_db_callback = Test_mhsi_ConfigAcqu_DirDBCb;
        status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);

        TEST_ASSERT_EQUAL(status, MHSI_INT_STATUS_OK);

        *(uint32_t *)info = (f_test_mhsi_config_acqu_dbinfo_tot_seg_size +
                             (TEST_MHSI_CONFIG_ACQU_BUFFER_FACTOR * f_test_mhsi_config_acqu_dbinfo_max_dcmp_size) +
                             (TEST_MHSI_CONFIG_ACQU_BUFFER_FACTOR * f_test_mhsi_config_acqu_dbinfo_max_com_size) +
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


static void Test_mhsi_ConfigAcqu_GetStartTimeFail(uint32_t  max_depth,
                                                  char     *dir_db_path,
                                                  uint32_t *start_time)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    MHSI_QC_DIRECTORY_DB_INFO          dbinfo;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_AFTER_DEPTH;
    crit.param.depth = max_depth;

    Test_mhsi_ConfigAcqu_GetDBInfo(&crit,
                                   dir_db_path,
                                   &dbinfo);

    *start_time = dbinfo.end_date_time + TEST_MHSI_CONFOG_ACQU_DEPTH_MARGIN;
}

static void Test_mhsi_ConfigAcqu_GetStartTimePass(uint32_t  max_depth,
                                                  char     *dir_db_path,
                                                  uint32_t *start_time)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    MHSI_QC_DIRECTORY_DB_INFO             dbinfo;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_BEFORE_DEPTH;
    crit.param.depth = max_depth;

    Test_mhsi_ConfigAcqu_GetDBInfo(&crit,
                                   dir_db_path,
                                   &dbinfo);
    *start_time = dbinfo.end_date_time - TEST_MHSI_CONFOG_ACQU_DEPTH_MARGIN;
}

static void Test_mhsi_ConfigAcqu_GetSizeForSegmentsJustEnough(uint32_t  seg_start,
                                                              uint32_t  seg_end,
                                                              char     *dir_db_path,
                                                              uint32_t *required_size)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    uint32_t              size;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE;
    crit.param.seg_range.seg_start = seg_start;
    crit.param.seg_range.seg_end = seg_end;

    Test_mhsi_ConfigAcqu_GetDBInfo(&crit,
                                   dir_db_path,
                                   (void *)&size);

    *required_size = size;
}

static void Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(uint32_t  seg_start,
                                                            uint32_t  seg_end,
                                                            char     *dir_db_path,
                                                            uint32_t *required_size)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    uint32_t              size;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE;
    crit.param.seg_range.seg_start = seg_start;
    crit.param.seg_range.seg_end = seg_end;

    Test_mhsi_ConfigAcqu_GetDBInfo(&crit,
                                   dir_db_path,
                                   (void *)&size);

    (*required_size) = size + size + (size/2U);
}

static void Test_mhsi_ConfigAcqu_GetSizeForSegmentsInAdequate(uint32_t  seg_start,
                                                              uint32_t  seg_end,
                                                              char     *dir_db_path,
                                                              uint32_t *required_size)
{
    TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA crit;
    uint32_t              size;

    crit.type = TEST_MHSI_CONFIG_ACQU_DBINFO_CRITERIA_SEG_SIZE;
    crit.param.seg_range.seg_start = seg_start;
    crit.param.seg_range.seg_end = seg_end;

    Test_mhsi_ConfigAcqu_GetDBInfo(&crit,
                                   dir_db_path,
                                   (void *)&size);

    (*required_size) = size - (size/2U);
}

static void Test_mhsi_config_acqu_VerifyEventCount(uint32_t start_time,
                                                   uint32_t end_time,
                                                   MHSI_API_SERVICE_REF *service_reference,
                                                   bool failure_expected)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    MHSI_API_INPUT_EVENT_EX input_event;
    MHSI_API_IN_PARAM_BAG_PARAMETER in_param_bag[3];
    MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST service_ref;
    uint16_t num_results = 0U;
    MHSI_API_IN_PARAM_START_TIME start_time_info = {0};
    MHSI_API_IN_PARAM_END_TIME end_time_info = {0};

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_config_acqu_VerifyEventCount"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_INFO(("Start time = %d, End time = %d", start_time, end_time));

    in_param_bag[0].param_type = MHSI_API_IN_PARAM_TYPE_A_START_TIME;
    in_param_bag[0].operator = MHSI_API_PARAMETER_OPERATOR_GREATER_THAN_OR_EQUAL_TO;
    start_time_info.start_time = start_time;
    start_time_info.inclusive_start_time = true;
    in_param_bag[0].element.aggr_data.pdata = &start_time_info;
    in_param_bag[0].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    in_param_bag[1].param_type = MHSI_API_IN_PARAM_TYPE_A_END_TIME;
    in_param_bag[1].operator = MHSI_API_PARAMETER_OPERATOR_LESS_THAN_OR_EQUAL_TO;
    end_time_info.end_time = end_time;
    end_time_info.inclusive_end_time = true;
    in_param_bag[1].element.aggr_data.pdata = &end_time_info;
    in_param_bag[1].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_START_TIME);

    service_ref.service_reference = service_reference;
    service_ref.num_of_service_refs = 1;

    in_param_bag[2].param_type = MHSI_API_IN_PARAM_TYPE_A_SERVICE_TRIPLET_LIST;
    in_param_bag[2].operator = MHSI_API_PARAMETER_OPERATOR_EQUAL_TO;
    in_param_bag[2].element.aggr_data.pdata = &service_ref;
    in_param_bag[2].element.aggr_data.data_len = sizeof(MHSI_API_IN_PARAM_SERVICE_TRIPLET_LIST);

    input_event.in_param_bag = in_param_bag;
    input_event.num_of_params = 3u;

    status = MHSI_API_GetEventResultsCount(&input_event, &num_results);

    if(failure_expected)
    {
        TEST_ASSERT_NOT_EQUAL(status, MHSI_API_STATUS_OK);
        TEST_ASSERT_EQUAL(0U, num_results);
    }
    else
    {
        TEST_ASSERT_EQUAL(status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("status = 0x%X, result_count = %d\n",status, num_results));
    }

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

void Test_mhsi_ConfigAcq_VerifyDepthAcquired(uint32_t              depth,
                                             char                 *dir_db_path,
                                             MHSI_API_SERVICE_REF *service_ref)
{
    uint32_t start_time = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcq_VerifyDepthAcquired"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcqu_GetStartTimePass((depth * SECS_IN_HOUR),
                                          dir_db_path,
                                          &start_time);

    MHSI_CUNIT_LOG_INFO(("START TIME for filter = %d\n",start_time));

    Test_mhsi_config_acqu_VerifyEventCount(start_time,
                                           (start_time + SECS_IN_HOUR),
                                           service_ref,
                                           false);
    MHSI_CUNIT_LOG_FN_EXIT(0);
}

void Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(uint32_t              depth,
                                                     char                 *dir_db_path,
                                                     MHSI_API_SERVICE_REF *service_ref)
{
    uint32_t start_time = 0U;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcqu_GetStartTimeFail((depth * SECS_IN_HOUR),
                                          dir_db_path,
                                          &start_time);

    MHSI_CUNIT_LOG_INFO(("START TIME for filter = %d\n",start_time));

    Test_mhsi_config_acqu_VerifyEventCount(start_time,
                                           (start_time + SECS_IN_HOUR),
                                           service_ref,
                                           true);

    MHSI_CUNIT_LOG_FN_EXIT(0);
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
        mhsi_status = Test_MHSI_SchInfoListConfigAndStart(start_params);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        MHSI_CUNIT_LOG_INFO(("Test_MHSI_SchInfoListConfigAndStart, mhsi_status:[0x%x]", mhsi_status));
    }
    else
    {
        MHSI_CUNIT_LOG_INFO(("ConfigAcquisition_TestcaseCfg, mhsi_cunit_status:[0x%x]", mhsi_cunit_status));
    }

    TEST_WaitForResponse(&f_test_mhsi_config_acqu_sem,
                         TEST_MHSI_CONFIG_ACQU_TIMEOUT);

    TEST_ASSERT_EQUAL(f_test_mhsi_config_acqu_status, expected_status);
}

/*****************************************************************************
*                               TEST CASES
******************************************************************************/
/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_InvalidParam
 * Verifies that the APIs return right error statuses when invalid parameters are paassed.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ConfigAcqu_InvalidParam(void)
{
    MHSI_API_STATUS mhsi_status;
    MHSI_API_ACQUISITION_CONFIG acquisition_config_info;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_InvalidParam"));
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

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_SingleRamPath
 * Verifies that acquisition is successful with single RAM path and
 * that events are available atleast until the specified depth. This is for Backward compatibility.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ConfigAcqu_SingleRamPath(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_SingleRamPath"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(0U,
                                                    1U,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &(f_mhsi_test_config_acqu_ram_storage.storage_size));
    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_config_acqu_ram_storage.storage_size));

    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_single,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_test_config_acqu_params_single.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_SingleJustEnoughForOne
 * Verifies that acquisition is successful with single RAM path with size just enough for one segment
 * that events are available atleast until the minimum depth.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ConfigAcqu_SingleJustEnoughForOne(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_SingleJustEnoughForOne"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsJustEnough(0U,
                                                      0U,
                                                      TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                      &(f_mhsi_test_config_acqu_ram_storage_just_one.storage_size));

    MHSI_CUNIT_LOG_INFO(("Configuring RAM memory = %d",f_mhsi_test_config_acqu_ram_storage_just_one.storage_size));

    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_single_just_one,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_test_config_acqu_params_single_just_one.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_DualPath
 * Verifies that acquisition is successful with one Dual path(RAM,HDD) and
 * that events are available atleast until the specified depth.
 *------------------------------------------------------------------------------
 */
#if 0 /* commented after WP1845 */
static void Test_MHSI_ConfigAcqu_DualPath(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_DualPath"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Get configuration size to simulate adequate size on both ram and hard disk paths. */
    Test_mhsi_ConfigAcqu_GetSizeForSegmentsJustEnough(TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                      TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_END,
                                                      TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                      &(f_mhsi_test_config_acqu_dual_storage[0].storage_size));

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_START,
                                                    TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_END,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &(f_mhsi_test_config_acqu_dual_storage[1].storage_size));

    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_dual,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_test_config_acqu_params_dual.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_DualLowDepth
 * Verifies that acquisition is successful with one Dual path(RAM,HDD) and
 * that events are available atleast until the specified depth.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ConfigAcqu_DualLowDepth(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_DualLowDepth"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Get configuration size to simulate adequate size on both ram and hard disk paths. */
    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                    TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_END,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &(f_mhsi_test_config_acqu_dual_storage[0].storage_size));

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_START,
                                                    TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_END,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &(f_mhsi_test_config_acqu_dual_storage[1].storage_size));

    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_dual_low_depth,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_LESSER_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_LESSER_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_test_config_acqu_params_dual_low_depth.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_DualOneStaticSegment
 * Verifies that acquisition is successful when the static partition is configured to
 * hold a maximum of one segment only, and that events are available for the
 * specified schedule depth.
 *------------------------------------------------------------------------------
 */
#if 0 /* commented after WP1845 */
static void Test_MHSI_ConfigAcqu_DualOneStaticSegment(void)
{
    MHSI_API_STATUS mhsi_status;
    uint32_t total_memory_size;
    uint32_t used_memory;
    uint32_t free_memory;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_DualOneStaticSegment"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Get configuration size to simulate adequate size on both static and dynamic partitions */
    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                    TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_END,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &(f_mhsi_test_config_acqu_dual_storage[0].storage_size));

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_START,
                                                    TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_END,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &(f_mhsi_test_config_acqu_dual_storage[1].storage_size));

    /* Configure acquisition to put a maximum of one segment into the static partition */
    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_dual_one_static_segment,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    /* Check that all expected segments have been acquired */
    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    /* Check that only one segment has actually been placed in the static partition */
    mhsi_status = MHSI_CC_FM_GetFileSystemStatistics(MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                                     MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
                                                     &total_memory_size,
                                                     &used_memory,
                                                     &free_memory);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);

    MHSI_CUNIT_LOG_INFO(("used_memory:[%u]", used_memory));
    if ((used_memory / TEST_MHSI_CONFIG_ACQU_BYTES_TO_KB) > TEST_MHSI_CONFIG_ACQU_RAM_SIZE_JUST_ONE_SEG)
    {
        TEST_FAIL("More memory than expected was consumed in the static partition");
    }

    /* Clean up */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_test_config_acqu_params_dual_low_depth.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_DualLowDepth
 * Verifies that acquisition fails with Dual path where size is not enough to acquire atleast one segment.
 * Also verifies that no events are available.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ConfigAcqu_DualMisconfig(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_DualMisconfig"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsInAdequate(TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                      TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                      TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                      &(f_mhsi_test_config_acqu_dual_storage_misconfig[0].storage_size));

    MHSI_CUNIT_LOG_ERR(("CONF SIZE = %d",(f_mhsi_test_config_acqu_dual_storage_misconfig[0].storage_size)));
    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_dual_misconfig,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_BASIC_MEMORY_UNAVAILABLE);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_test_config_acqu_params_dual_misconfig.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_DualInadequate
 * Verifies that acquisition fails with one Dual path where the total size is not enough to fit the entire depth
 * but RAM size just enough to hold one segment.
 * Also verifies that events are available atleast until the minimum depth.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ConfigAcqu_DualInadequate(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_DualInadequate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Get configuration size to simulate inadequate size on hard disk path,
       but ram size is just enough to hold one segment  */
    Test_mhsi_ConfigAcqu_GetSizeForSegmentsJustEnough(TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                      TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                      TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                      &(f_mhsi_test_config_acqu_dual_storage_inadequate_ram_just_one[0].storage_size));

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsInAdequate(TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_START + 1U,
                                                      TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_END,
                                                      TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                      &(f_mhsi_test_config_acqu_dual_storage_inadequate_ram_just_one[1].storage_size));

    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_dual_inadequate_ram_just_one,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                f_mhsi_test_config_acqu_params_dual_inadequate_ram_just_one.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_DualInadequateRamAdequate
 * Verifies that acquisition fails with one Dual path where the total size is not enough to fit the entire depth
 * but RAM size is enough to hold more than one segment.
 * Also verifies that events are available atleast until the minimum depth.
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_ConfigAcqu_DualInadequateRamAdequate(void)
{
    MHSI_API_STATUS mhsi_status;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_DualInadequateRamAdequate"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Get configuration size to simulate inadequate size on hard disk path,
       but ram size is enough to hold one more than one segment  */
    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_START,
                                                    TEST_MHSI_CONFIG_ACQU_SEG_FIRST_HALF_END,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &(f_mhsi_test_config_acqu_dual_storage_inadequate_ram_adequate[0].storage_size));

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsInAdequate(TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_START,
                                                      TEST_MHSI_CONFIG_ACQU_SEG_SEC_HALF_END,
                                                      TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                      &(f_mhsi_test_config_acqu_dual_storage_inadequate_ram_adequate[1].storage_size));

    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_dual_inadequate_ram_adequate,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_MIN_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);

    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_Stop, mhsi_status:[0x%x]", mhsi_status));

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                f_mhsi_test_config_acqu_params_dual_inadequate_ram_adequate.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
    MHSI_CUNIT_LOG_INFO(("MHSI_API_UnRegisterScheduleInfoListener, mhsi_status:[0x%x]", mhsi_status));

    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/*------------------------------------------------------------------------------
 * Test_MHSI_ConfigAcqu_ThreePartitions
 * Verifies that acquisition is successful using three partitions, one static
 * and two dynamic.
 *------------------------------------------------------------------------------
 */
#if 0 /* commented after WP1845 */
static void Test_MHSI_ConfigAcqu_ThreePartitions(void)
{
    MHSI_API_STATUS mhsi_status;
    int ret;
    uint32_t partition_index;
    uint32_t total_memory_size;
    uint32_t used_memory;
    uint32_t free_memory;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_ConfigAcqu_ThreePartitions"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    /* Create three separate directories to simulate the different partitions */
    ret = mkdir(TEST_MHSI_CONFIG_ACQU_PART0_PATH, 0XFFFU);
    TEST_ASSERT_EQUAL(ret, 0);
    ret = mkdir(TEST_MHSI_CONFIG_ACQU_PART1_PATH, 0XFFFU);
    TEST_ASSERT_EQUAL(ret, 0);
    ret = mkdir(TEST_MHSI_CONFIG_ACQU_PART2_PATH, 0XFFFU);
    TEST_ASSERT_EQUAL(ret, 0);

    /* Configure each partition large enough to hold the expected number of databases */
    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(0U,
                                                    0U,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_mhsi_test_config_acqu_three_partitions_depth_info[0].storage_size);

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(1U,
                                                    1U,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_mhsi_test_config_acqu_three_partitions_depth_info[1].storage_size);

    Test_mhsi_ConfigAcqu_GetSizeForSegmentsAdequate(2U,
                                                    TEST_MHSI_CONFIG_ACQU_NUM_SEG_IN_DIR_DB - 1U,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_mhsi_test_config_acqu_three_partitions_depth_info[2].storage_size);


    /* Configure acquisition to put a maximum of one segment into each of the first two partitions */
    Test_mhsi_ConfigAcqu_StartMHSI(&f_mhsi_test_config_acqu_params_three_partitions,
                                   Test_mhsi_ConfigAcqu_OpenModuleByName,
                                   MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED);

    /* Check that all expected segments have been acquired */
    Test_mhsi_ConfigAcq_VerifyDepthAcquired(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                            TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                            &f_test_mhsi_config_acqu_service_ref);
    Test_mhsi_ConfigAcq_VerifyDepthNotAcquiredAfter(TEST_MHSI_CONFIG_ACQU_DEFAULT_DEPTH,
                                                    TEST_MHSI_CONFIG_ACQU_DIR_DB_PATH,
                                                    &f_test_mhsi_config_acqu_service_ref);

    /* Check that files have been acquired into all three partitions */
    for (partition_index = 0u; partition_index < 3U; partition_index++)
    {
        mhsi_status = MHSI_CC_FM_GetFileSystemStatistics(partition_index,
                                                         MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
                                                         &total_memory_size,
                                                         &used_memory,
                                                         &free_memory);
        TEST_ASSERT_EQUAL(mhsi_status, MHSI_INT_STATUS_OK);
        TEST_ASSERT_NOT_EQUAL(used_memory, 0u);
    }

    /* Clean up */
    mhsi_status = MHSI_API_Stop();
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    (void)sleep(TEST_MHSI_CONFIG_STOP_TIMEOUT);

    mhsi_status = MHSI_API_UnRegisterScheduleInfoListener(
                                        f_mhsi_test_config_acqu_params_dual_low_depth.schedule_info_listener);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    MHSI_CUNIT_LOG_FN_EXIT(0);
}
#endif

static void Test_ConfigAcqu_AddServiceLineup(void)
{
    MHSI_API_SERVICE_PROPERTIES service_properties[14];
    uint32_t ii;
    MHSI_API_SERVICE_PROPERTIES_PARAM_BAG params;

    params.type = MHSI_API_SERVICE_PARAM_TYPE_FLAGS;
    params.service_param.service_flags.mask = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                               MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;


    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_BEGIN);
    for(ii = 0U; ii < 14U; ii++)
    {
        service_properties[ii].lcn = 0U;
        params.service_param.service_flags.value = MHSI_API_SERVICE_FLAGS_HIDDEN_SERVICE|
                                                   MHSI_API_SERVICE_FLAGS_ADULT_SERVICE;

        service_properties[ii].service_genre = 0U;

        service_properties[ii].props.num_params = 1U;
        service_properties[ii].props.params = &params;

        service_properties[ii].service_reference.network_id = TEST_MHSI_CONFIG_ACQU_NET_ID;
        service_properties[ii].service_reference.ts_id = TEST_MHSI_CONFIG_ACQU_TS_ID;
        service_properties[ii].service_reference.service_id = 101U + ii;

        MHSI_API_AddToServiceLineUp(1U,&service_properties[ii]);
    }
    MHSI_API_ServiceLineUpTransaction(MHSI_API_SERVICE_LINE_UP_ACTION_END);
}

/******************************************************************************/
static int Suite_ConfigAcqu_Init(void)
/******************************************************************************/
{
    int retval = -1;
    SYSTEMTIME_CLOCK_CALENDAR clock_cal;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_ConfigAcqu_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    if (0 != sem_init(&f_test_mhsi_config_acqu_sem, 0, 0u))
    {
        MHSI_CUNIT_LOG_ERR(("sem_init() FAILED"));
    }

    else if(SYSTEMTIME_STATUS_OK != SYSTEMTIME_ConvertTimeDateToClockCalendar(TEST_MHSI_CONFIG_ACQU_DIR_DB_START_TIME,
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
static int Suite_ConfigAcqu_CleanUp(void)
/******************************************************************************/
{
    (void)sem_destroy(&f_test_mhsi_config_acqu_sem);

    MHSI_Test_BB_RestoreSvcBinxmlSupport();

    return (SuiteCommonCleanUpFunc());
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_ConfigAcqu,
 * Initialize MHSI Run Levels and MHSI Component.
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_ConfigAcqusition(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {
        { "[ConfigAcqusition]Add Service Line-up",      Test_ConfigAcqu_AddServiceLineup},
        { "[ConfigAcqusition]Invalid Param",            Test_MHSI_ConfigAcqu_InvalidParam},
        { "[ConfigAcqusition]Single",                   Test_MHSI_ConfigAcqu_SingleRamPath},
        { "[ConfigAcqusition]Single Just One Segment",  Test_MHSI_ConfigAcqu_SingleJustEnoughForOne},
// commented after WP1845 { "[ConfigAcqusition]Dual",                     Test_MHSI_ConfigAcqu_DualPath},

        { "[ConfigAcqusition]Dual Low Depth",           Test_MHSI_ConfigAcqu_DualLowDepth},

// commented after WP1845 { "[ConfigAcqusition]Dual limited to one segment in the static partition",
//                                                        Test_MHSI_ConfigAcqu_DualOneStaticSegment},

        { "[ConfigAcqusition]Dual Misconfigured ",      Test_MHSI_ConfigAcqu_DualMisconfig},

        { "[ConfigAcqusition]Inadequate Memory in HDD, RAM enough for one seg",
                                                        Test_MHSI_ConfigAcqu_DualInadequate},

        { "[ConfigAcqusition]Inadequate Memory in HDD, RAM enough for more than one seg",
                                                        Test_MHSI_ConfigAcqu_DualInadequateRamAdequate},

// commented after WP1845 { "[ConfigAcqusition]Three partitions",         Test_MHSI_ConfigAcqu_ThreePartitions},

        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitequery[] =
    {
        { "MHSI_CUNIT_Suite_ConfigAcqusition", Suite_ConfigAcqu_Init, Suite_ConfigAcqu_CleanUp, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_ConfigAcqusition"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitequery);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


static void Test_mhsi_ConfigAcqu_ServiceAcquisitionListener(MHSI_API_SERVICE_ACQUISITION_NOTIFICATION service_acquisition_notification,
                                    MHSI_API_SERVICE_ACQUISITION_INFO *svc_acquisition_info)
{
    MHSI_CUNIT_LOG_DECLARE_FN(("Test_mhsi_ConfigAcqu_ServiceAcquisitionListener"));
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
