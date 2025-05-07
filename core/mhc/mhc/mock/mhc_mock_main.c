
/* ANSI includes */
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>

/* system includes */
#include <ucos.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "storage_LongLong.h"
#include "memman_api.h"
#include "memman.h"

/* MHC includes */
#include "apimhc.h"
#include "mhc_port.h"
#include "mhc_internal.h"
#include "mhc_utils.h"

/* MHC unit test includes */
#include "mhc_test_internal.h"
#include "mhc_mock_pmt.h"
#include "mhc_mock_section.h"
#include "mhc_mock_container.h"
#include "mhc_mock_internal.h"
#include "mhc_mock_sfm.h"

extern void MHC_CUNIT_Init (void);
extern void MHC_CUNIT_Trigger(USHORT start_suite_number, USHORT end_suite_number);

extern uint32_t    watchdog_count;

OS_EVENT* g_mhc_cunit_sem;
OS_EVENT* g_mhc_debug_sem;
OS_EVENT* g_mhc_memory_sem;

static int is_cuint_done = 0;

int main(int argc, char *argv[])
{
    MHC_API_TAG         data;

    MHC_TEST_UNREFERENCED_PARAMETER(argc);
    MHC_TEST_UNREFERENCED_PARAMETER(argv);

    /* CQ: 898656 */
    /* Semaphore created to resolve hang issue while executing
     * C-unit test in PC MOCK
     */
    g_mhc_cunit_sem = OSSemCreate(1);
    g_mhc_debug_sem = OSSemCreate(1);
    g_mhc_memory_sem = OSSemCreate(1);

    /* Initialise mock */
    MHC_MOCK_Init();

    /* Initialise common test interface resources */
    MHC_TEST_COMMON_INTERFACE_Init();

    MHC_RunLevelRequest(MHC_RUN_LEVEL_INITIALISE, 0u);
    MHC_RunLevelRequest(MHC_RUN_LEVEL_PREPARE, 0u);
    MHC_RunLevelRequest(MHC_RUN_LEVEL_ACTIVE, 0u);

    MHC_API_Init(data);

    MHC_CUNIT_Init();

    MHC_CUNIT_Trigger(1u,64u);

    while (!is_cuint_done)
    {
        usleep(1000000*10); /* Check for every (1*10)second */

        /* If any one of the thread getting stops, need to
         * re-run the mhc.exe
         */
        if(watchdog_count > 0)
        {
            watchdog_count = 0;
        }
        else
        {
            printf("Test not responding\n");
        }
    }

    MHC_API_Term(data);

    MHC_RunLevelRequest(MHC_RUN_LEVEL_SHUTDOWN, 0u);

    MHC_TEST_COMMON_INTERFACE_Term();

    /* Terminate mock */
    MHC_MOCK_Term();

    return (0);
}

void MHC_MOCK_CUnitTestCompleted(void)
{
    is_cuint_done = 1;
}


