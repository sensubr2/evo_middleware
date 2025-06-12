#include "avcu_test_common.h"
#include "avcu_test_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <CUnit.h>
#include "diag.h"
#include "diag_log.h"


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID


/******************************************************************************\
  \Constants
\******************************************************************************/
#define MAX_RETRIES 10


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/* Read next frame from AVCU. If HALTED status returned retry a few times to see if status changes */
SYSTEM_STATUS avcuTest_GetFrame (AVCU_API_CONTEXT_HANDLE contextHandle, AVCU_API_FRAME *frame)
{
    uint32_t retries = 0;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTest_GetFrame");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    do
    {
        status = AVCU_API_GetCurrentFrame(contextHandle, frame);
        retries++;
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("status=%x attempt=%d", status, retries));
        usleep(1000);
    } while ((retries < MAX_RETRIES) && (status == AVCU_API_STATUS_OPERATION_HALTED));

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);

    return status;
}


/* Advance frame from AVCU. If HALTED status returned retry a few times to see if status changes */
SYSTEM_STATUS avcuTest_AdvanceFrame (AVCU_API_CONTEXT_HANDLE contextHandle)
{
    uint32_t retries = 0;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("avcuTest_AdvanceFrame");
    DIAG_LOG_FN_ENTRY(AVCU_TEST_LoggingId);

    do
    {
        status = AVCU_API_AdvanceFrame(contextHandle);
        retries++;
        DIAG_LOG_INFO(AVCU_TEST_LoggingId, ("status=%x attempt=%d", status, retries));
    } while ((retries < MAX_RETRIES) && (status == AVCU_API_STATUS_OPERATION_HALTED));

    DIAG_LOG_FN_EXIT(AVCU_TEST_LoggingId, status);

    return status;
}

