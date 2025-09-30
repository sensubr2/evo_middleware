/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

FILE:          systemalarm_test_main.c

DESCRIPTION:   Main entry point for the CUnit tests for the SYSTEMALARM library
*/
#include <string.h>
/* General includes */
#include "type.h"
#include <stdint.h>
#include "stdbool.h"
#include "system_common.h"
/* Intramodule includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "coredbg.h"


#include "Automated.h"
#include "systemtime.h"
#include "systemalarm.h"


extern SYSTEM_STATUS add_system_alarm_tests(CU_pSuite pSuite_use_cases_system_alarm);




/******************************************************************************
 Function:      systemalarm_test_main
 Description:   Kicks off the CUnit tests.
                Calls the appropriate tests to run.
                Either one or multiple tests may be run.
 ******************************************************************************/
char mem[2048];

int32_t systemalarm_test_main()
{
    CU_pSuite pSuite_systemalarm_tests = NULL; /* Test Suite for SYSTEMalarm code */
    int32_t ret;
#if 0
    PARTITION_TAG p_tag;
    MEMORY_TAG memtag;
    void * mptr;
STATUS status = APIPartitionRequest(&p_tag, 2048, &mem);
printf("DG: Par created with status:%d, tag:%p, base:%p\n", status,p_tag,mem);
status = APIMemoryRequestInPartition(p_tag, &memtag, 0, 10);
printf("DG: Req mem with status:%d, tag:%p, mtag:%p\n", status, p_tag, memtag);
status = APIMemoryLockInPartition(p_tag, memtag, &mptr);
printf("DG: Req mem lock with status:%d, tag:%p, mtag:%p mptr:%p\n", status, p_tag, memtag, mptr);
*((char *)mptr) = '1';
*((char *)mptr+1) = '2';
*((char *)mptr+2) = '3';
*((char *)mptr+3) = '4';
*((char *)mptr+4) = '5';
*((char *)mptr+5) = '\0';
printf("DG: Data entered:%s\n", (char *)mptr);
status = APIMemoryUnlockInPartition(p_tag, memtag);
printf("DG: Req mem unlock with status:%d, tag:%p, mtag:%p\n", status, p_tag, memtag);
status = APIMemoryReleaseInPartition(p_tag, memtag);
printf("DG: Req mem release with status:%d, tag:%p, mtag:%p\n", status, p_tag, memtag);
#endif

    /* initialize the CUnit test registry */
    if (CU_initialize_registry() == CUE_SUCCESS)
    {

        pSuite_systemalarm_tests = CU_add_suite("Tests for the SYSTEMALARM library",
                                               NULL,
                                               NULL);

        if (pSuite_systemalarm_tests != NULL)
        {

            /* Add tests to the test suites */
            if((add_system_alarm_tests(pSuite_systemalarm_tests) == SYSTEMALARM_STATUS_OK))
            {
                #ifdef PLATFORM_5100

                    XStorePartitionInfo x_partition_info;
                    XStoreMountPoint    x_mount_point;

                    mkdir("/mnt/plugfs", 0777);
                    x_partition_info.device.name = "";
                    x_partition_info.device.length = 0;
                    x_partition_info.type = XSTORE_FS_MHPLUGFS;
                    memset(x_mount_point, 0, _POSIX_PATH_MAX);
                    strncpy(x_mount_point,"/mnt/plugfs",strlen("/mnt/plugfs"));
                    if (xstore_mount_partition(x_mount_point, &x_partition_info, 0, NULL ) < 0)
                    {
                        printf("xstore_mount_partition failed\n");
                        return(-1);
                    }
                    CU_set_output_filename("/mnt/plugfs/systemalarm_cunit");   /* .xml appended automagically */

                #endif
#ifdef CUNIT_USE_BASIC /* Run all tests using the CUnit Basic interface */
    CU_basic_run_tests();
    CU_cleanup_registry();
#else /* CUNIT_USE_BASIC */

                CU_automated_run_tests();
                (void)CU_list_tests_to_file();
                CU_cleanup_registry();
#endif
            }
            else
            {
                CU_cleanup_registry();
            }
        }
        else
        {
           CU_cleanup_registry();
        }
    }

    ret = (int32_t)CU_get_number_of_failures();

    return ret;
}


