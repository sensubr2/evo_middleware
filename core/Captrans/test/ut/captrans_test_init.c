#include "captrans_test_internal.h"

SYSTEM_STATUS Captrans_CUNIT_Init(void)
{
    SYSTEM_STATUS ret_system_status = CAPTRANS_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("Captrans_CUNIT_Init");

    if (!SYSTEM_STATUS_IS_OK(ret_system_status = CAPTRANS_TEST_Init()))
    {
        DIAG_LOG_ERROR(CAPTRANS_TEST_LogID,
            ("CAPTRANS_TEST_Init failed with status: 0x%08X", ret_system_status));
        ret_system_status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        ret_system_status = CAPTRANS_TEST_Initialise();

    }
    return ret_system_status;
}


