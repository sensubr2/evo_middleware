/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <unistd.h>

#include "memman_api.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/mman.h>

#include "systemutil_thread.h"
#include "ssm_upnp_test_debug.h"


extern void SSM_UPNP_TEST_DiagInit(void);
extern void testcases_init(void);

/** @brief the main function for process SCD_Process.
  * @param[in] argc The number of command line parameters passed in.
  * @param[out] argv Array of pointers to null terminated strings containing each command line parameter.
  * @return 0 on successful termination.
  */
int main(int argc, char* argv[])
{
    SYSTEM_STATUS result;
    DIAG_DECLARE_FUNCTION("SCD_Process:main");

    SYSTEMUTIL_THR_Init ();
    SYSTEMUTIL_THR_SetProcessName ("SCD_Process", strlen ("SCD_Process"));

    SSM_UPNP_TEST_DiagInit();

    result = MEMMAN_API_Init();

    if (result != MEMMAN_API_STATUS_OK)
    {
        SSM_UPNP_TEST_PRINTF(("SCD process: MEMMAN_API_Init() failed with 0x%x\n", result));
    }
    else
    {
        result = MEMMAN_API_MemoryInit( NULL, (256 * 1024), (10 * 1024), MEMMAN_API_MEMORY_POOL_NO_LIMIT);

        if (result != MEMMAN_API_STATUS_OK)
        {
            SSM_UPNP_TEST_DBG_ERROR(("SCD process: MEMMAN_API_MemoryInit() failed with 0x%x\n", result));
        }
        else
        {
            SSM_UPNP_TEST_DBG_INFO(("SCD Process: Calling testcases_init() OK"));
            testcases_init();
            SSM_UPNP_TEST_DBG_INFO(("SCD Process: exiting"));
        }
    }
    return 0;
}
\
