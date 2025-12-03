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
*  File Name           :  iris-impl-testsuite-FFS.c
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_TESTSUITE_T01_FFS
    S1 :
    S2 :
    S3 :
*/
/* IRIS_TEST_END */

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <limits.h>
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "iris-impl-api.h"
#include "iris-mpl-ext-fs.h"
#include "iris-mpl-storage.h"
#include "iris-impl-types.h"
#include "iris-impl-test-suite.h"
#include "iris-impl-util-log.h"
#include "iris-mpl-ext-fs-impl.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define TEST_MAX_FILE_LEN 255

/* ========================================================================= */
/*                            STATIC AND GLOBAL VARIABLES                    */
/* ========================================================================= */

static OS_EVENT* f_ffs_sync_sem;
static char test_path[TEST_MAX_FILE_LEN] ={0};
/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_TESTSUITE_T01_FFS(void);
static void IRIS_IMPL_TEST_DiskstateCallback_Cb (IRIS_MPL_STORAGE_DISK_STATE disk_state,bool is_ack_required,IRIS_MPL_STORAGE_DISK_STATE_ACK_LISTENER ack_listener);
char* Componant_test_current_path(void);
/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for testsuite which verifies IRIS IMPL mem util */
CU_ErrorCode IRIS_IMPL_testsuite_FFS(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_01_Test_01: Init , register and un register callback & Term properly
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_TESTSUITE_T01_FFS),
            IRIS_IMPL_TEST_TESTSUITE_T01_FFS
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                         pTestNameFilter,
                                         suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Tests verifies MPL CA init,RegisterCallback,RetriveCAData,UnRegisterCallback & term
 */
static void IRIS_IMPL_TEST_TESTSUITE_T01_FFS(void)
{
    IRIS_IMPL_STATUS Impl_ret_stat;
    IRIS_MPL_STATUS ret_stat;
    unsigned char write_buffer[10]={"0123456789"};
    unsigned char read_buffer[10]={0};
    unsigned char read_buffer_1[6]={0};
    unsigned char read_buffer_2[64]={0};
    uint32_t bytes_written = 0;
    uint32_t bytes_read  = 0;
    int64_t new_offset = 0;
    IRIS_MPL_EXT_FS_FileHandle p_file_handle = NULL;
    IRIS_MPL_EXT_FS_FileStatus file_stat ={0};
    UBYTE os_err = 0;
    uint64_t tot_size = 0;
    uint64_t free_size = 0;
    uint64_t used_size = 0;
    uint32_t NoOfFiles = 0;
    IRIS_MPL_EXT_FS_FileDetails files_detail[10];

    IRIS_MPL_EXT_FS_FileHandle p_file_handle_1 = NULL;
    IRIS_MPL_EXT_FS_FileHandle p_file_handle_2 = NULL;
    IRIS_MPL_EXT_FS_FileHandle p_file_handle_3 = NULL;

    TEST_LOG_START();
    f_ffs_sync_sem = OSSemCreate(0);

    IRIS_MPL_STORAGE_RegisterDiskStateChangeListener(IRIS_IMPL_TEST_DiskstateCallback_Cb);

    Impl_ret_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_MIL("Initialize done next wait for disk ready");

    OSSemPend(f_ffs_sync_sem, OS_NO_TIMEOUT, &os_err);

    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("    FFS FILE OPERATION POSITIVE CASE    ");
    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("****************************************");

    ret_stat =  IRIS_MPL_EXT_FS_MkDir("iris");
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000001",
                                     (IRIS_MPL_EXT_FS_FILE_MODE_CREATE|IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     &p_file_handle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000001",
                                     IRIS_MPL_EXT_FS_FILE_MODE_RDWR,
                                     0,
                                     &p_file_handle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_WriteEx(p_file_handle,
                                        0ULL,
                                        IRIS_MPL_EXT_FS_SEEK_MODE_CUR,
                                        write_buffer,
                                        10,
                                        &bytes_written);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(bytes_written, 10);
    TEST_LOG_MIL(" WriteEx  expected  [10] bytes_written [%u]",bytes_written);

    ret_stat =  IRIS_MPL_EXT_FS_Seek(p_file_handle,
                                     0ULL,
                                     IRIS_MPL_EXT_FS_SEEK_MODE_SET,
                                     &new_offset);

    ret_stat =  IRIS_MPL_EXT_FS_ReadEx(p_file_handle,
                                       0ULL,
                                       IRIS_MPL_EXT_FS_SEEK_MODE_CUR,
                                       read_buffer,
                                       9,
                                       &bytes_read);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(bytes_read, 9);
    TEST_LOG_MIL(" ReadEx  expected  [9] bytes_read [%u]",bytes_read,read_buffer);

    /* full buffer( 10) verification will eof*/
    ret_stat =  IRIS_MPL_EXT_FS_Seek(p_file_handle,
                                     0ULL,
                                     IRIS_MPL_EXT_FS_SEEK_MODE_SET,
                                     &new_offset);

    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    bytes_read = 0;
    ret_stat =  IRIS_MPL_EXT_FS_ReadEx(p_file_handle,
                                       0ULL,
                                       IRIS_MPL_EXT_FS_SEEK_MODE_CUR,
                                       read_buffer_1,
                                       4,
                                       &bytes_read);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(bytes_read, 4);
    TEST_LOG_MIL(" ReadEx  expected  [4] bytes_read [%u]",bytes_read,read_buffer_1);

    ret_stat =  IRIS_MPL_EXT_FS_ReadEx(p_file_handle,
                                       0ULL,
                                       IRIS_MPL_EXT_FS_SEEK_MODE_CUR,
                                       read_buffer_2,
                                       64,
                                       &bytes_read);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(bytes_read, 6);
    TEST_LOG_MIL(" ReadEx  expected  [6] bytes_read [%u] [%s]",bytes_read,read_buffer_2);

    bytes_read = 0;
    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000002",
                                     (IRIS_MPL_EXT_FS_FILE_MODE_CREATE|IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     &p_file_handle_1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000033",
                                     (IRIS_MPL_EXT_FS_FILE_MODE_CREATE|IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     &p_file_handle_2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000049",
                                     (IRIS_MPL_EXT_FS_FILE_MODE_CREATE|IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     &p_file_handle_3);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle_1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle_2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle_3);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Stat("iris/00000001",&file_stat);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(file_stat.st_mode, (IRIS_MPL_EXT_FS_S_IFREG | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD));
    CU_ASSERT_EQUAL(file_stat.st_size,10);

    ret_stat =  IRIS_MPL_EXT_FS_Stat("iris",&file_stat);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(file_stat.st_mode, (IRIS_MPL_EXT_FS_S_IFDIR | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD));

    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("  FFS API INVALID INPUT VALIDATE CASE   ");
    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("****************************************");

    p_file_handle = NULL;

    ret_stat =  IRIS_MPL_EXT_FS_MkDir(NULL);
    CU_ASSERT_NOT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Open(NULL,
                                     (IRIS_MPL_EXT_FS_FILE_MODE_CREATE|IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     &p_file_handle);
    CU_ASSERT_NOT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(NULL);
    CU_ASSERT_NOT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000001",
                                     (IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     NULL);
    CU_ASSERT_NOT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle);
    CU_ASSERT_NOT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("      FFS FILE DELETE HANDLING CASE     ");
    TEST_LOG_MIL("****************************************");
    TEST_LOG_MIL("****************************************");


    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000017",
                                     (IRIS_MPL_EXT_FS_FILE_MODE_CREATE|IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     &p_file_handle_1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Open("iris/00000039",
                                     (IRIS_MPL_EXT_FS_FILE_MODE_CREATE|IRIS_MPL_EXT_FS_FILE_MODE_RDWR),
                                     10,
                                     &p_file_handle_2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle_1);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle_2);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    /* After close delete*/
    ret_stat =  IRIS_MPL_EXT_FS_Delete("iris/00000017");
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Delete("iris/00000039");
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    IRIS_MPL_EXT_FS_DiskTotalSize(&tot_size);
    TEST_LOG_MIL(" IRIS_MPL_EXT_FS_DiskTotalSize %llu",tot_size);

    IRIS_MPL_EXT_FS_DiskUsedSize(&used_size);
    TEST_LOG_MIL(" IRIS_MPL_EXT_FS_DiskUsedSize %llu",used_size);

    IRIS_MPL_EXT_FS_MaxAllocatableFileSize(&free_size);
    TEST_LOG_MIL(" IRIS_MPL_EXT_FS_MaxAllocatableFileSize %llu",free_size);

    IRIS_MPL_EXT_FS_GetNoOfFiles( &NoOfFiles);
    CU_ASSERT_EQUAL(NoOfFiles, 4);
    TEST_LOG_MIL(" IRIS_MPL_EXT_FS_GetNoOfFiles %u",NoOfFiles);

   IRIS_MPL_EXT_FS_GetFileDetails (NoOfFiles,
                                   files_detail);

   CU_ASSERT_EQUAL( strncmp(files_detail[0].FileName, "00000001", 8),0);
   CU_ASSERT_EQUAL( strncmp(files_detail[1].FileName, "00000002", 8),0);
   CU_ASSERT_EQUAL( strncmp(files_detail[2].FileName, "00000033",8),0);
   CU_ASSERT_EQUAL( strncmp(files_detail[3].FileName, "00000049",8),0);

    (void) OSSemDestroy(f_ffs_sync_sem);

    ret_stat =  IRIS_MPL_EXT_FS_RmDir("iris");
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    Impl_ret_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}


static void IRIS_IMPL_TEST_DiskstateCallback_Cb (IRIS_MPL_STORAGE_DISK_STATE disk_state,
                                                 bool is_ack_required,
                                                 IRIS_MPL_STORAGE_DISK_STATE_ACK_LISTENER ack_listener)
{
    if (disk_state == E_IRIS_MPL_STORAGE_DISK_STATE_READY)
    {
        (void) OSSemPost(f_ffs_sync_sem);
        TEST_LOG_MIL("DISK Ready callback called");
    }
    else if (disk_state == E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS)
    {
        if(disk_state && ack_listener)
        {
             ack_listener(E_IRIS_MPL_STORAGE_DISK_STATE_SUSPEND_ACCESS);
        }
    }
}

char* Componant_test_current_path(void)
{
    size_t len = 0;

    if (realpath("./", test_path) != NULL)
    {
        len=strlen(test_path);
        // Append slash if not already present
        if (test_path[len - 1] != '/' && len + 1 < TEST_MAX_FILE_LEN)
        {
            test_path[len] = '/';
            test_path[len + 1] = '\0';
        }
        TEST_LOG_INFO("Resolved path with slash: %s", test_path);
    }
    else
    {
        TEST_LOG_ERROR("realpath failed");
    }
    return (char*)test_path;
}
