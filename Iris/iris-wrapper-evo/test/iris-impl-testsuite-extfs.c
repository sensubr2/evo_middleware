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
*  File Name           :  iris-impl-testsuite-ExtFS.c
*  Originated          :
*  Description         :
*
******************************************************************************/

/* IRIS_TEST_BEGIN */
/*
IRIS_IMPL_TEST_TESTSUITE_T01_ExtFS
    S1 : 
    S2 : 
    S3 : 
*/
/* IRIS_TEST_END */

#include "type.h"
#include "apitype.h"

/*CA Includes*/
#include "apicagen.h"
#include "apicaprv.h"

#include "iris-impl-api.h"
#include "iris-mpl-ext-fs.h"
#include "iris-impl-types.h"
#include "iris-impl-test-suite.h"
#include "iris-impl-util-log.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

/* ========================================================================= */
/*                          FUNCTIONS PROTOTYPES                             */
/* ========================================================================= */
static void IRIS_IMPL_TEST_TESTSUITE_T01_ExtFS(void);
/* ========================================================================= */
/*                          FUNCTIONS DEFINITIONS                            */
/* ========================================================================= */

/* Function to add all tests for testsuite which verifies IRIS IMPL mem util */
CU_ErrorCode IRIS_IMPL_testsuite_ExtFS(CU_SuiteInfo *p_suite_info,
                                     const char* pTestNameFilter)
{
    CU_TestInfo suite_tests[] = {
        /**
         * Suite_01_Test_01: Init , register and un register callback & Term properly
         */
        {
            STRINGIZER(IRIS_IMPL_TEST_TESTSUITE_T01_ExtFS),
            IRIS_IMPL_TEST_TESTSUITE_T01_ExtFS
        },
    };

    return IRIS_IMPL_TEST_AddSuiteWithTests(p_suite_info,
                                         pTestNameFilter,
                                         suite_tests, ARRAY_SIZE(suite_tests));
}


/**
 * @brief Tests verifies MPL CA init,RegisterCallback,RetriveCAData,UnRegisterCallback & term
 */
static void IRIS_IMPL_TEST_TESTSUITE_T01_ExtFS(void)
{
    IRIS_IMPL_STATUS Impl_ret_stat;
    IRIS_MPL_STATUS ret_stat;
    char* dirname  = "test_dir";
    char* asset_file = "test_dir/test_file";
    char* renamefile = "test_dir/re_name_file";
    char* renamedir  = "re_name_dir";
    unsigned char write_buffer[10]={"0123456789"};
    unsigned char read_buffer[10]={0};
    unsigned char read_buffer_1[6]={0};
    uint32_t bytes_written = 0;
    uint32_t bytes_read  = 0;
    int64_t new_offset = 0;
    IRIS_MPL_EXT_FS_FileHandle p_file_handle = NULL;
    IRIS_MPL_EXT_FS_FileStatus file_stat ={0};

    TEST_LOG_START();

    Impl_ret_stat = IRIS_IMPL_API_InitSDK();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);


    ret_stat =  IRIS_MPL_EXT_FS_MkDir(dirname);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);


    ret_stat =  IRIS_MPL_EXT_FS_Open(asset_file,
                                     0,
                                     1024,
                                     &p_file_handle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);


    ret_stat =  IRIS_MPL_EXT_FS_WriteEx(p_file_handle,
                                        0,
                                        IRIS_MPL_EXT_FS_SEEK_MODE_CUR,
                                        write_buffer,
                                        10,
                                        &bytes_written);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(bytes_written, 10);
    TEST_LOG_MIL(" WriteEx  expected  [10] bytes_written [%u]",bytes_written);

    ret_stat =  IRIS_MPL_EXT_FS_Seek(p_file_handle,
                                     0,
                                     IRIS_MPL_EXT_FS_SEEK_MODE_SET,
                                     &new_offset);

    ret_stat =  IRIS_MPL_EXT_FS_ReadEx(p_file_handle,
                                       0,
                                       IRIS_MPL_EXT_FS_SEEK_MODE_CUR,
                                       read_buffer,
                                       9,
                                       &bytes_read);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(bytes_read, 9);
    TEST_LOG_MIL(" ReadEx  expected  [9] bytes_read [%u] [%s]",bytes_read,read_buffer);

    /* full buffer( 10) verification will eof*/
    ret_stat =  IRIS_MPL_EXT_FS_Seek(p_file_handle,
                                     0,
                                     IRIS_MPL_EXT_FS_SEEK_MODE_SET,
                                     &new_offset);

    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    bytes_read = 0;
    ret_stat =  IRIS_MPL_EXT_FS_ReadEx(p_file_handle,
                                       0,
                                       IRIS_MPL_EXT_FS_SEEK_MODE_CUR,
                                       read_buffer_1,
                                       4,
                                       &bytes_read);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(bytes_read, 4);
    TEST_LOG_MIL(" ReadEx  expected  [4] bytes_read [%u] [%s]",bytes_read,read_buffer_1);

    ret_stat =  IRIS_MPL_EXT_FS_Close(p_file_handle);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Stat(asset_file,&file_stat);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(file_stat.st_mode, (IRIS_MPL_EXT_FS_S_IFREG | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD));

    ret_stat =  IRIS_MPL_EXT_FS_Stat(dirname,&file_stat);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_EQUAL(file_stat.st_mode, (IRIS_MPL_EXT_FS_S_IFDIR | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD));

    ret_stat =  IRIS_MPL_EXT_FS_Stat(renamefile,&file_stat);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(file_stat.st_mode, (IRIS_MPL_EXT_FS_S_IFREG | IRIS_MPL_EXT_FS_S_IWRITE | IRIS_MPL_EXT_FS_S_IREAD));


    ret_stat =  IRIS_MPL_EXT_FS_Rename(asset_file,renamefile);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Delete(renamefile);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_Rename(dirname,renamedir);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    ret_stat =  IRIS_MPL_EXT_FS_RmDir(renamedir);
    CU_ASSERT_EQUAL(ret_stat, IRIS_MPL_STATUS_OK);

    Impl_ret_stat = IRIS_IMPL_API_TermSDK();
    CU_ASSERT_EQUAL(Impl_ret_stat, IRIS_IMPL_STATUS_OK);

    TEST_LOG_END();
}

