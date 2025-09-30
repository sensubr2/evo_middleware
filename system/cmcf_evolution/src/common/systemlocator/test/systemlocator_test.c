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

    Description:
    SYSTEMLOCATOR test harness

    Change History
    
    Date         Author         Description
    3/5/06       Andy Bolt      Initial version created
    8/5/06       Andy Bolt      Created test suite 0 for unit testing
    10/5/06      Andy Bolt      Created test suite 3 for unit testing
    19/7/06      Yuri Pasquali  Modified the MEMWATCH in SYSTEMLOCATOR_MEMWATCH
    8/2/06       Nigel Garbett  Added test 10 for clone
    
*/

#include <stdio.h>
#include <stdlib.h>
#include <CUnit.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <pthread.h>
#include <Automated.h>
#include <Basic.h>
#include <Console.h>
#include <CUCurses.h>
#include <CUError.h>
#include <TestDB.h>
#include <TestRun.h>


#ifdef PLATFORM_PHI_STM_ST20_OS20_GNS_01
#include <nds/xstd.h>
#include <nds/xstore.h>
#endif

#include "memman_api.h"
#include "diag_log.h"
#include "systemlocator.h"
#include "systemlocator_test_common.h"
#include "systemlocator_test_suite_0.h"
#include "systemlocator_test_suite_1.h"
#include "systemlocator_test_suite_2.h"
#include "systemlocator_test_suite_3.h"
#include "systemlocator_test_suite_4.h"
#include "systemlocator_test_suite_5.h"
#include "systemlocator_test_suite_6.h"
#include "systemlocator_test_suite_7.h"
#include "systemlocator_test_suite_8.h"
#include "systemlocator_test_suite_9.h"
#include "systemlocator_test_suite_10.h"
#include "systemlocator_test_suite_11.h"
#include "systemlocator_test_suite_tva.h"
#include "systemlocator_test_suite_headend.h"
#include "systemutil_thread.h"
#include "systemutil_thread_private.h"

#ifdef MEMWATCH
#include "memwatch.h"
#endif

/*@Defines*/
/*#define HDI_CONSOLE_MODE_TEST*/

/** @brief Initialise tests suites, and run tests
 * @return 0
 */
void Test_SystemLocator(void)
{
    int number_tests_failed = 0;
    int number_memory_problems = 0;
            
#ifdef PLATFORM_PHI_STM_ST20_OS20_GNS_01
    
      XStorePartitionInfo x_partition_info;
      XStoreMountPoint    x_mount_point;

      mkdir("/mnt/plugfs", 0777);

      x_partition_info.device.name = "";
      x_partition_info.device.length = 0;
      x_partition_info.type = XSTORE_FS_MHPLUGFS;

      memset(x_mount_point, 0, _POSIX_PATH_MAX);

      strncpy(x_mount_point,"/mnt/plugfs",strlen("/mnt/plugfs"));

      /*Mount directory ready for results of 5100 tests.*/
      if (xstore_mount_partition(x_mount_point, &x_partition_info, 0, NULL ) < 0)
      {
         printf("(xstore_mount_partition failed\n");
         return(-1);
      }

      CU_set_output_filename("/mnt/plugfs/SYSTEMLOCATORTests.xml");
      
#endif 

   (void) CU_initialize_registry();
    /* CU_register_suites(suites); */

    /* initialise the test suite */
    if (TEST_InitTestHarness() != 0)
    {
        printf("TEST: INIT FAILED\n");
    }
        
    #ifdef MEMWATCH
    printf("************************************************************\n");
    printf("****************** RUNNING WITH MEMWATCH *******************\n");
    printf("************************************************************\n");
    mwInit();
    #endif

  	/*For unit testing*/
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_THR_SetProcessName("TST_Process", 12U);
	
    /* add all the suites... */

	/* MUST INCLUDE TEST SUITE 0 FIRST */
    SYSTEMLOCATOR_test_suite_0_add(0U); /* INIT TESTING test suite */
    SYSTEMLOCATOR_test_suite_1_add(0U);
    SYSTEMLOCATOR_test_suite_2_add(0U);
    SYSTEMLOCATOR_test_suite_3_add(0U);
    SYSTEMLOCATOR_test_suite_4_add(0U);
    SYSTEMLOCATOR_test_suite_5_add(0U);
    /*SYSTEMLOCATOR_test_suite_6_add(0U);*/ /*This suite contains VOD related test cases 
                                             *so, it will be passed only for box having VOD
                                             *functionality
                                             */
    SYSTEMLOCATOR_test_suite_7_add(0U);
    SYSTEMLOCATOR_test_suite_8_add(0U);
    SYSTEMLOCATOR_test_suite_9_add(0U);
    SYSTEMLOCATOR_test_suite_10_add(0U);
    SYSTEMLOCATOR_test_suite_11_add(0U);
    SYSTEMLOCATOR_test_suite_tva_add(0U);
    SYSTEMLOCATOR_test_suite_headend_add(0U);
    
    #ifdef HDI_CONSOLE_MODE_TEST 
        CU_console_run_tests();
    #else

        CU_set_output_filename("/NDS/bin/systemlocator");
        CU_automated_run_tests();
        (void) CU_list_tests_to_file();
    #endif /*HDI_CONSOLE_MODE_TEST*/
    
    /* get number of failed tests BEFORE clean registry */
          number_tests_failed = (int) CU_get_number_of_tests_failed();
          printf("************************************************************\n");
          printf("******************** %d TEST(S) FAILED *********************\n", number_tests_failed);
          printf("************************************************************\n");

    CU_cleanup_registry();
    #ifdef MEMWATCH
        number_memory_problems = mwTerm();

        printf("************************************************************\n");
        printf("******************** %d MEMORY LEAK(S) *********************\n", number_memory_problems);
        printf("************************************************************\n");
    #endif
    (void)SYSTEMUTIL_THR_Term();

    return (number_tests_failed + number_memory_problems);
}

