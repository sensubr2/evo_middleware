/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <unistd.h>

#include <CUnit.h>


/* CUNIT UI test runner */
#ifdef __SU_USE_BASIC_CUNIT
#include "Basic.h"
#else
#include "Automated.h"
#endif

#ifdef __SU_USE_PLUGFS
#include <nds/xstd.h>
#include <nds/xstore.h>
#endif

/*********************************************************************/
/*********************************************************************/
/*********************************************************************/

#ifdef __SU_USE_COLORS
#define SYSTEMUTIL_HASH_PRINT_ERROR(msg)    { printf("\033[31m"); printf msg ; printf("\033[0m"); }
#define SYSTEMUTIL_HASH_PRINT_OK(msg)       { printf("\033[36m"); printf msg ; printf("\033[0m"); }
#else
#define SYSTEMUTIL_HASH_PRINT_ERROR(msg)    {  printf msg ;  }
#define SYSTEMUTIL_HASH_PRINT_OK(msg)       {  printf msg ;  }
#endif

/*********************************************************************/
/*********************************************************************/
/*********************************************************************/

extern int SYSTEMUTIL_HASH_UT_Configure(void);

/*********************************************************************/
/*********************************************************************/
/*********************************************************************/

int hash_test_main(int argc, char **argv)
{
#ifdef __SU_USE_PLUGFS
    XStorePartitionInfo x_partition_info;
    XStoreMountPoint x_mount_point;
#endif         /* USE_PLUGFS */

    /* Initialize the default tests registry for all tests */
    if (CUE_SUCCESS != CU_initialize_registry())
    {
        SYSTEMUTIL_HASH_PRINT_ERROR(("Cannot initialize CUnit registry : %s\n",
                                     CU_get_error_msg()));
        return -1;
    }

    /* Initialize the default tests registry for all tests */
    if (CUE_SUCCESS != SYSTEMUTIL_HASH_UT_Configure())
    {
        SYSTEMUTIL_HASH_PRINT_ERROR(("%s\n", CU_get_error_msg()));
        return -1;
    }

#ifdef __SU_USE_BASIC_CUNIT
    CU_basic_run_tests();

#else
#ifdef __SU_USE_PLUGFS
    mkdir("/mnt/plugfs", 0777);

    x_partition_info.device.name = "";
    x_partition_info.device.length = 0;
    x_partition_info.type = XSTORE_FS_MHPLUGFS;
    memset(x_mount_point, 0, _POSIX_PATH_MAX);
    strncpy(x_mount_point, "/mnt/plugfs", strlen("/mnt/plugfs"));

    if (xstore_mount_partition(x_mount_point, &x_partition_info, 0, NULL) < 0)
    {
        printf("(xstore_mount_partition failed\n");
        return (-1);
    }

    CU_set_output_filename("/mnt/plugfs/systemutil_hash_test");
#else
    /* Configure tests listing */
    CU_set_output_filename("/mnt/hd/nds/systemutil_hash_test");

#endif         /* plug fs */
    CU_list_tests_to_file();

    /* Run test suites */
    CU_automated_run_tests();
#endif         /* basic */

    CU_cleanup_registry();

    return CU_get_error();
}
