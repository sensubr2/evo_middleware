/*****************************************************************************
 *	File name : mhsi_test_suite_partition.c
 *	Purpose	  : This suite exercised the APIs of MHSI related to partition.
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


#define TEST_MHSI_DISK_NUM_LISTENERS            (7U)
#define TEST_MHSI_DISK_NUM_SUPPORTED_LSTENERS   (5U)

#define TEST_MHSI_PARTITION_HDD_SIZE_DEFAULT    (100U)
#define TEST_MHSI_PARTITION_RAM_SIZE_DEFAULT    (100U)
#define TEST_MHSI_PARTITION_HDD_PATH            ("/NDS/etc/")
#define TEST_MHSI_PARTITION_RAM_PATH            ("/NDS/MHSI/")
#define TEST_MHSI_PARTITION_MAX_SEG             (0xFFU)


static void test_mhsi_partition_listener_1(uint32_t  partition_indx,
                                      MHSI_API_PARTITION_USAGE   usage)
{
    partition_indx = partition_indx;
    usage = usage;
}

static void test_mhsi_partition_listener_2(uint32_t  partition_indx,
                                      MHSI_API_PARTITION_USAGE   usage)
{
    partition_indx = partition_indx;
    usage = usage;
}

static void test_mhsi_partition_listener_3(uint32_t  partition_indx,
                                      MHSI_API_PARTITION_USAGE   usage)
{
    partition_indx = partition_indx;
    usage = usage;
}

static void test_mhsi_partition_listener_4(uint32_t  partition_indx,
                                      MHSI_API_PARTITION_USAGE   usage)
{
    partition_indx = partition_indx;
    usage = usage;
}

static void test_mhsi_partition_listener_5(uint32_t  partition_indx,
                                      MHSI_API_PARTITION_USAGE   usage)
{
    partition_indx = partition_indx;
    usage = usage;
}

static void test_mhsi_partition_listener_6(uint32_t  partition_indx,
                                      MHSI_API_PARTITION_USAGE   usage)
{
    partition_indx = partition_indx;
    usage = usage;
}

static MHSI_API_PARTITION_USAGE_LISTENER f_test_mhsi_partition_listeners[TEST_MHSI_DISK_NUM_LISTENERS] =
{
    test_mhsi_partition_listener_1,
    test_mhsi_partition_listener_2,
    test_mhsi_partition_listener_3,
    test_mhsi_partition_listener_4,
    test_mhsi_partition_listener_5,
    test_mhsi_partition_listener_6,
    NULL,
};

static MHSI_API_CONFIG_SCHEDULE_DEPTH_INFO f_mhsi_test_partition_dual_storage[] =
{
    {
      MHSI_API_STORAGE_PARTITION_TYPE_STATIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_PARTITION_RAM_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_PARTITION_RAM_PATH,
      TEST_MHSI_PARTITION_MAX_SEG
    },
    {
      MHSI_API_STORAGE_PARTITION_TYPE_DYNAMIC,
      MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
      TEST_MHSI_PARTITION_HDD_SIZE_DEFAULT,
      (uint8_t*)TEST_MHSI_PARTITION_HDD_PATH,
      TEST_MHSI_PARTITION_MAX_SEG
    }
};

static MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO f_mhsi_test_partition_dual_memory =
{
    2U,
    &f_mhsi_test_partition_dual_storage[0]
};

static MHSI_API_ACQUISITION_CONFIG f_mhsi_test_partition_config_info;

/*------------------------------------------------------------------------------
 * Test_MHSI_Partition_InvalidParam
 * Invalid parameter tests
 *------------------------------------------------------------------------------
 */
static void Test_MHSI_Partition_InvalidParam(void)
{
    MHSI_API_STATUS mhsi_status;
    MHSI_API_PARTITION_STATE state;
    uint32_t kk;

    MHSI_CUNIT_LOG_DECLARE_FN(("Test_MHSI_Partition_InvalidParam"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    f_mhsi_test_partition_config_info.config_param_type = MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO;
    f_mhsi_test_partition_config_info.config_param_info.schedule_acquisition_info = &f_mhsi_test_partition_dual_memory;

    mhsi_status = MHSI_API_ConfigureAcquisitionInfo(&f_mhsi_test_partition_config_info);
    TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);

    for(kk = 0U; kk < TEST_MHSI_DISK_NUM_LISTENERS; kk++)
    {
        mhsi_status = MHSI_API_RegisterPartitionUsageListener(f_test_mhsi_partition_listeners[kk]);

        if(kk < TEST_MHSI_DISK_NUM_SUPPORTED_LSTENERS)
        {
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        }
        else if(kk == TEST_MHSI_DISK_NUM_SUPPORTED_LSTENERS)
        {
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_NOT_OK);
        }
        else
        {
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);
        }
    }

    for(state = MHSI_API_PARTITION_STATE_UNDEF; state <= MHSI_API_PARTITION_STATE_LAST_VALUE; state++)
    {
        mhsi_status = MHSI_API_SetPartitionState(1U,state);

        if((state > MHSI_API_PARTITION_STATE_UNDEF) && (state < MHSI_API_PARTITION_STATE_LAST_VALUE))
        {
            if(state == MHSI_API_PARTITION_STATE_FORCED_UNAVAILABLE)
            {
                TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK/*MHSI_API_STATUS_ASYNC*/);
            }
            else
            {
                TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
            }
        }
        else
        {
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);
        }
    }

    for(kk = 0U; kk < TEST_MHSI_DISK_NUM_LISTENERS; kk++)
    {
        mhsi_status = MHSI_API_UnregisterPartitionUsageListener(f_test_mhsi_partition_listeners[kk]);

        if(kk < TEST_MHSI_DISK_NUM_SUPPORTED_LSTENERS)
        {
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_OK);
        }
        else if(kk == TEST_MHSI_DISK_NUM_SUPPORTED_LSTENERS)
        {
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_NOT_OK);
        }
        else
        {
            TEST_ASSERT_EQUAL(mhsi_status, MHSI_API_STATUS_INVALID_PARAMETER);
        }
    }


    MHSI_CUNIT_LOG_FN_EXIT(0);
}

/******************************************************************************/
static int Suite_Partition_Init(void)
/******************************************************************************/
{
    int retval = 0;

    MHSI_CUNIT_LOG_DECLARE_FN(("Suite_Partition_Init"));
    MHSI_CUNIT_LOG_FN_ENTRY();

    MHSI_CUNIT_LOG_FN_EXIT(retval);

    return (retval);
}

/******************************************************************************/
static int Suite_Partition_CleanUp(void)
/******************************************************************************/
{
    return (SuiteCommonCleanUpFunc());
}

/*---------------------------------------------------------------------------------
 * MHSI_CUNIT_Suite_Partition,
 *--------------------------------------------------------------------------------*/
CU_ErrorCode MHSI_CUNIT_Suite_Partition(uint32_t suite_num)
{
    CU_ErrorCode error_code;
    char         cunit_suite_no[10];

    static CU_TestInfo test_client[] =
    {
        { "[Partition]Invalid Param",            Test_MHSI_Partition_InvalidParam},

        CU_TEST_INFO_NULL
    };

    static CU_SuiteInfo suitepartition[] =
    {
        { "MHSI_CUNIT_Suite_Partition", Suite_Partition_Init, Suite_Partition_CleanUp, &test_client[0] },
        CU_SUITE_INFO_NULL
    };

    MHSI_CUNIT_LOG_DECLARE_FN(("MHSI_CUNIT_Suite_Partition"));
    MHSI_CUNIT_LOG_FN_ENTRY();
    MHSI_CUNIT_LOG_INFO(("suite_num:[%d]", suite_num));


    error_code = CU_register_suites(suitepartition);
    MHSI_CUNIT_SUITE_REGISTER(cunit_suite_no, suite_num);
    MHSI_CUNIT_Set_Result_Format(cunit_suite_no);

    MHSI_CUNIT_LOG_INFO(("error_code:[%d]", error_code));
    MHSI_CUNIT_LOG_FN_EXIT(error_code);

    return (error_code);
}


