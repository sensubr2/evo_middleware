#define AVCU_CDM_CLIENT_TEST

#include "avcu_test_common.h"
#include "avcu_client_test_suites.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include "diag.h"
#include "diag_log.h"
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <CUnit.h>

AVCU_TEST_DECLARE_LOGGING_ID

static void avcuClientTest_addAllSuites(void);
static void avcuClientCdmTest_addAllSuites(void);

uint32_t g_avcuClientTestCdm_NumTestsAlreadyRun;

int avcuclientTestMain (void) {
    int noOfTestFail = 0;
    int32_t fd_fifo = -1;
    AVCU_TEST_IPC_MSG msg;

    DIAG_DECLARE_FUNCTION("avcuClientTest_addAllSuites");

    if (CU_initialize_registry() != CUE_SUCCESS) return -1;

    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("Adding all Client Suites"));
    avcuClientTest_addAllSuites();
    avcuClientCdmTest_addAllSuites();

    /* Run all tests using the automated interface */
    CU_set_output_filename("/NDS/avcu_client_tests");
    CU_automated_run_tests();

    noOfTestFail = CU_get_number_of_tests_failed();/* get number of failed tests BEFORE cleaning the registry */
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("************************************************************\n"));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("*********** AVCU CLIENT TEST(S) FAILED %d out of %d ****************\n", noOfTestFail, CU_get_number_of_tests_run()));
    DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("************************************************************\n"));

    CU_cleanup_registry();
        
    /* We finished our tests, now wake up MW process to terminate the server */
    fd_fifo = open("/fifo/test_avcu_ipc_message", O_WRONLY);
    if (fd_fifo == -1)
    {
        DIAG_LOG_ERROR(AVCU_TEST_LoggingId, (("Cannot open /fifo/test_iavcu_ipc_message")));
    }
    else
    {
        msg.type = AVCU_TEST_CLIENT_COMPLETE;
        msg.msg_data = noOfTestFail;

        /* Send test results to MW process */
        if (write(fd_fifo, &msg, sizeof(msg)) != sizeof(msg))
        {
            DIAG_LOG_ERROR(AVCU_TEST_LoggingId, ("Cannot write 0x%x bytes into fifo", sizeof(msg)));
        }
        close(fd_fifo);
   }

   return noOfTestFail;
}

/*===========================================================================*/
static void avcuClientTest_addAllSuites(void)
{
    /* register tests suites */

    /* Init AVCU */
    AVCU_CLIENT_TEST_addSuite_0("AVCU Client Init", 1, 0);

    /* ??? */
    AVCU_CLIENT_TEST_addSuite_1("AVCU Client Session", -1 /* All tests */);

    AVCU_CLIENT_TEST_addSuite_UnSupportedAPIs("AVCU Client UnSupported APIs", -1);

    /* Term AVCU */
    AVCU_CLIENT_TEST_addSuite_0("AVCU Client Term", 1, 1);

    return;
}

/*===========================================================================*/
static void avcuClientCdmTest_addAllSuites(void)
{
    /* register tests suites */

    /* This has to be first as it starts the logging process */
    AVCU_CLIENT_TEST_addSuite_cdm_0("AVCU Client CDM", 1, 0);

    /* Init / Term tests for AVCU-CDM */
    AVCU_CLIENT_TEST_addSuite_cdm_init_term_1("AVCU Client CDM Init-Term", -1);

    /* Create/Destroy Decrypter tests for AVCU-CDM */
    AVCU_CLIENT_TEST_addSuite_cdm_create_destroy_decrypter_2("AVCU Client CDM Creater/Destroy Decrypter", -1);

    /* GenerateKey tests for AVCU-CDM */
    AVCU_CLIENT_TEST_addSuite_cdm_generate_key_3("AVCU Client CDM GenerateKey", -1);

    /* This has to be first as it starts the logging process */
    AVCU_CLIENT_TEST_addSuite_cdm_0("AVCU Client CDM", 1, 1);

   return;
}

