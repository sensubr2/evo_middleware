/*
Copyright (c) CISCO 2013

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


/* File: mhsi_test_Process.c */

/* This file contains the main function for mhsi test process.  */

#include <unistd.h>
#include <sys/types.h>

#include "stdio.h"

#include "memman_api.h"
#include "mhsi_test.h"




/** @brief the main function for process mhsi_test_Process.
  * @param[in] argc The number of command line parameters passed in.
  * @param[out] argv Array of pointers to null terminated strings containing each command line parameter.
  * @return 0 on successful termination.
  *
  * This is the main function for process mhsi_test_process.
  */

int main(int argc, char* argv[])
{
    pid_t pid;


    /* Refer to STA-19419 ICD SYSINIT_API.doc section 1.1 "A guide to system initialization". */
    /* Step 2:  Initialise SYSINIT client library */
    printf("Integration Debug . . .\n");
    fprintf(stderr, "Integration Debug . . .\n");

    pid = getpid();
    fprintf(stderr, "Process mhsi_test_process starting...(%d)\n", (int)pid);

    MEMMAN_API_Init();
    (void)MEMMAN_API_MemoryInit(NULL, (2*1024*1024), (1024*1024), MEMMAN_API_MEMORY_POOL_NO_LIMIT);

    printf("MHSI_TEST: calling MHSI_CUNIT_Init\n");
    MHSI_CUNIT_Init();

/*    printf("MHSI_TEST: calling MHSI_CUNIT_Trigger\n");
    MHSI_CUNIT_Trigger(); */

    #if 0
    result = SYSINIT_ClientInit(argc, argv);

    if(result != SYSINIT_STATUS_OK)
    {
        fprintf(stderr, "SYSINIT_ClientInit failed with 0x%x\n", result);
        return -1;
    }

    /* Step 2:  Register each component and its callbacks */
    SYSINIT_StartComponents((sizeof(componentList)/sizeof(componentList[0])), componentList);
    if(result != SYSINIT_STATUS_OK)
    {
        fprintf(stderr, "SYSINIT_StartComponents failed with 0x%x\n", result);
        return -1;
    }
    #endif

#if 0
    for(;;)
    {
#ifdef GCOV_TEST_WORKAROUND
        /* GCOV test case scenario means that we should forcibly exit all processes
        first, otherwise the gcda files cannot be created */
        sleep(2400);
        printf("\n***** about to exit mw_process *****\n");
        exit(0);
#else
        sleep(9999);
#endif

    }
#else
    printf("\n******* Exiting mhsi_test_process *****\n");
#endif
    return 0;
}



