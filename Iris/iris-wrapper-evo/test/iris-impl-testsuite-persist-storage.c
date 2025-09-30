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
*  Project Name        :  iris-sdk
*  Task/Module Name    :  iris-wrapper-evo/test
*  File Name           :  iris-impl-testsuite-persist-storage.c
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage
    S1 : StoreData
    S2 : RetriveData
*/
/* IRIS_TEST_END */

#include "iris-impl-api.h"
#include "iris-mpl-storage.h"
#include "iris-impl-types.h"
#include "iris-impl-test-suite.h"
#include "iris-mpl-infra-storage-impl.h"
#include "iris-impl-util-log.h"
#include "systemitc_api.h"      /* For SYSTEMITC_* */
#include "deviceman.h"
#include "storageutil-mock.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
static const char *f_p_suite_name;
#ifdef IRIS_EXTERNAL_FS_SUPPORT
static IRIS_MPL_STORAGE_DISK_STATE f_disk_state=E_IRIS_MPL_STORAGE_DISK_STATE_NONE;
static bool is_ack_called = false;
#endif
/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage(void);
static void IRIS_IMPL_TEST_TESTSUITE_T03_DeletePAMCases(void);
#ifdef IRIS_EXTERNAL_FS_SUPPORT
static void IRIS_IMPL_TEST_TESTSUITE_T02_DiskStateCases(void);
static void Disk_state_Listener(IRIS_MPL_STORAGE_DISK_STATE disk_state,bool is_ack_required,IRIS_MPL_STORAGE_DISK_STATE_ACK_LISTENER ack_listener);
XSTATUS NotifyListenerWithState(DEVICEMAN_NOTIFY notify_power_state,DEVICEMAN_POWER_STATE Newpower_state,
DEVICEMAN_POWER_STATE Oldpower_state);
#endif
/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

static int SuiteSetUp(void)
{
    int ret = -1;

    TEST_LOG_SUITE_START(f_p_suite_name);

    {
        ret = 0;
    }

    return ret;
}

static int SuiteTearDown(void)
{
    int ret = -1;

    {
        ret = 0;
    }

    TEST_LOG_SUITE_END(f_p_suite_name);

    return ret;
}

static void TestSetUp(void)
{
    IRIS_IMPL_STATUS iris_stat;

    iris_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL_FATAL(iris_stat, IRIS_IMPL_STATUS_OK);
}

static void TestTearDown(void)
{
    IRIS_IMPL_STATUS iris_stat;

    iris_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(iris_stat, IRIS_IMPL_STATUS_OK);
}

/* Function to add all tests for testsuite which verifies IRIS IMPL mem util */
CU_ErrorCode IRIS_IMPL_testsuite_Storage(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_04_Test_01: Allocate & free properly
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage),
            IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage
        },
#ifdef IRIS_EXTERNAL_FS_SUPPORT
        {
            STRINGIZER(IRIS_IMPL_TEST_TESTSUITE_T02_DiskStateCases),
            IRIS_IMPL_TEST_TESTSUITE_T02_DiskStateCases
        },
#endif
        {
            STRINGIZER(IRIS_IMPL_TEST_TESTSUITE_T03_DeletePAMCases),
            IRIS_IMPL_TEST_TESTSUITE_T03_DeletePAMCases
        },
    };

    f_p_suite_name = p_suite_info->pName;

    p_suite_info->pInitFunc = SuiteSetUp;
    p_suite_info->pCleanupFunc = SuiteTearDown;

    p_suite_info->pSetUpFunc = TestSetUp;
    p_suite_info->pTearDownFunc = TestTearDown;


    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                         pTestNameFilter,
                                         suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Tests verifies IRIS-WARPPER MEM utils usecases
 */
static void IRIS_IMPL_TEST_TESTSUITE_T01_PersistentStorage(void)
{
    IRIS_MPL_STATUS ret_stat;
    uint8_t test_byte_array[512]={1,2,3,4,5,6,7,8};
    uint32_t test_byte_array_size=8;
    uint8_t Retrive_test_byte_array[512]={0};
    uint32_t Retrive_test_byte_array_size=512;
    int loop = 0;
    uint32_t prop_value = 0;
    TEST_LOG_START();

    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (1);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(0,
                                                  test_byte_array,
                                                  test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(0,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(Retrive_test_byte_array_size, 8);

    for ( loop=0;loop<Retrive_test_byte_array_size;loop++)
    {
        TEST_LOG_MIL("Retrive[%d]==Stored[%d]\n",Retrive_test_byte_array[loop],test_byte_array[loop]);
        CU_ASSERT_EQUAL(Retrive_test_byte_array[loop], test_byte_array[loop]);
    }

    /* Set default attribute */
    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 0x1FFF;
    memcpy (test_byte_array, &prop_value, 4);
    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(1,
                                                test_byte_array,
                                                4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    /* Set operating mode */
    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 1;
    memcpy (test_byte_array, &prop_value, 4);
    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(2,
                                                 test_byte_array,
                                                 4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    /* Get operating mode */
    memset(Retrive_test_byte_array, 0, sizeof (Retrive_test_byte_array));
    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(2,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(Retrive_test_byte_array_size, 4);
    memcpy(&prop_value, Retrive_test_byte_array, Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(prop_value, 1);

    /* Get default attribute */
    memset(Retrive_test_byte_array, 0, sizeof (Retrive_test_byte_array));
    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(1,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(Retrive_test_byte_array_size, 4);
    memcpy(&prop_value, Retrive_test_byte_array, Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(prop_value, 0x1FFF);

    /* Verify not implemented IRIS property id data */
    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(10,
                                                  test_byte_array,
                                                  test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_NOT_IMPLEMENTED);

    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(10,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_NOT_IMPLEMENTED);

    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (0);

    TEST_LOG_END();
}

#ifdef IRIS_EXTERNAL_FS_SUPPORT
/**
 * @brief Tests verifies IRIS-WARPPER DiskState use cases
 */
static void IRIS_IMPL_TEST_TESTSUITE_T02_DiskStateCases(void)
{
    TEST_LOG_START();
    /*While registering itself if mode is pvr means disk ready should come*/
    IRIS_MPL_STORAGE_RegisterDiskStateChangeListener(Disk_state_Listener);

    sleep(1);

    /*Ensure Disk Ready is received*/
    CU_ASSERT_EQUAL(f_disk_state,E_IRIS_MPL_STORAGE_DISK_STATE_READY);

    /*Notify Power state on*/
    NotifyListenerWithState(E_DEVICEMAN_NOTIFY_POWER_STATE,E_DEVICEMAN_POWER_STATE_UNDEF,E_DEVICEMAN_POWER_STATE_ON);

    /*Ensure Disk Ready is received*/
    CU_ASSERT_EQUAL(f_disk_state,E_IRIS_MPL_STORAGE_DISK_STATE_READY);

    /*Notify disk is going to format*/
    NotifyListenerWithState(E_DEVICEMAN_NOTIFY_SUSPEND_DISK_ACCESS,E_DEVICEMAN_POWER_STATE_UNDEF,E_DEVICEMAN_POWER_STATE_ON);

    /*Ensure Disk Suspend is received*/
    CU_ASSERT_EQUAL(f_disk_state,E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS);
    CU_ASSERT_EQUAL(is_ack_called,true);

    IRIS_MPL_STORAGE_UnRegisterDiskStateChangeListener(Disk_state_Listener);
    TEST_LOG_END();
}
/* EOF */

static void Disk_state_Listener(IRIS_MPL_STORAGE_DISK_STATE disk_state,bool is_ack_required,IRIS_MPL_STORAGE_DISK_STATE_ACK_LISTENER ack_listener)
{
    f_disk_state = disk_state;
    is_ack_called = false;
    if(is_ack_required)
    {
        is_ack_called = true;
        ack_listener(disk_state);
    }
}
#endif

static void IRIS_IMPL_TEST_TESTSUITE_T03_DeletePAMCases(void)
{
    IRIS_MPL_STATUS ret_stat;
    uint8_t test_byte_array[512]={1,2,3,4,5,6,7,8};
    uint32_t test_byte_array_size=8;
    uint8_t Retrive_test_byte_array[512]={0};
    uint32_t Retrive_test_byte_array_size=512;
    int loop = 0;
    uint32_t prop_value = 0;
    TEST_LOG_START();

    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (1);

    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(0,
                                                  test_byte_array,
                                                  test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(0,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(Retrive_test_byte_array_size, 8);

    for ( loop=0;loop<Retrive_test_byte_array_size;loop++)
    {
        TEST_LOG_MIL("Retrive[%d]==Stored[%d]\n",Retrive_test_byte_array[loop],test_byte_array[loop]);
        CU_ASSERT_EQUAL(Retrive_test_byte_array[loop], test_byte_array[loop]);
    }

    /* Set default attribute */
    memset(test_byte_array, 0, sizeof (test_byte_array));
    prop_value = 8189;
    memcpy (test_byte_array, &prop_value, 4);

    /*Setting delete PAM*/
    ret_stat = IRIS_MPL_STORAGE_PersistByteArray(1,
                                                test_byte_array,
                                                4);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);


    ret_stat = IRIS_MPL_STORAGE_RetrieveByteArray(0,
                                                  Retrive_test_byte_array,
                                                  &Retrive_test_byte_array_size);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    /*After setting 8189 retrieval of Stored PAM should return size as 0*/
    CU_ASSERT_EQUAL(Retrive_test_byte_array_size, 0);

    STORAGE_UTIL_MOCK_PersistentStorageTestRunning (0);

    TEST_LOG_END();
}
