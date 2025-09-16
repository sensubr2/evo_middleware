/*
 *   Copyright (c) NDS Limited 2006
 * 
 *   P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 *   The copyright of this code and related documentation together with
 *   any other associated intellectual property rights are vested in
 *   NDS Limited and may not be used except in accordance with the terms
 *   of the licence that you have entered into with NDS Limited.
 *   Use of this material without an express licence from NDS Limited
 *   shall be an infringement of copyright and any other intellectual
 *   property rights that may be incorporated with this material.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>



#include "Automated.h"

extern int32_t initMSMSuite(void);

extern int32_t addMSMTests(CU_pSuite pSuite);

/**void __stdcall DebugBreak(void);**/


#define PATH "tmp/result";

int32_t MSM_Terminate ()
{
  return (0);
}


int32_t main()
{

    CU_pSuite pSuite = NULL;
    int  status;

    /**DebugBreak();**/

/**
    SYSTEM_STATUS status;
**/
    /* initialize the CUnit test registry */
    if (CUE_SUCCESS != CU_initialize_registry())
    {
        return CU_get_error();
    }
    

    /* add a suite to the registry */
    pSuite = CU_add_suite("MSM Suite", initMSMSuite, NULL);
    if (NULL == pSuite)
    {
        CU_cleanup_registry();
        return CU_get_error();
    }

    /* add MSM tests to the suite */
    if (CUE_SUCCESS != addMSMTests(pSuite))
    {
        return CU_get_error();
    }
#ifdef STBS
    if (mount("c:/tmp", "/tmp", "MHPLUGFS", 0, NULL) == -1)
    {
        fprintf(stderr, "%s:%d:failed to mount /tmp, errno=%d\n", __FILE__, __LINE__, errno);
        return -1;
    }
#endif                         /* STBS */

    CU_set_output_filename("/tmp/etc/");

    CU_automated_run_tests();

    CU_list_tests_to_file();

    CU_cleanup_registry();

    printf("MSM Terminate()\n");
    status = MSM_Terminate();
    printf("status = 0x%x\n", status);

#ifdef STBS
    if (umount("c:/temp") == -1)
    {
        fprintf(stderr, "%s:%d:failed to unmount /tmp, errno=%d\n", __FILE__, __LINE__, errno);
        return -1;
    }
#endif                          /* STBS */


    return CU_get_error();
}

