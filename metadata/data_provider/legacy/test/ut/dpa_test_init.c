#include "db_test_internal.h"

#define DPA_CUNIT_COMP_NAME     ("DPA")
DIAG_LOG_uiSegmentId_t          g_db_cuint_logging_id = DIAG_LOG_INVALID_SEGMENTID;

static SYSTEM_STATUS initializeDependentComponents()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;
    DP_DECLARE_FUNCTION("initializeDependentComponents");
    DP_LOG_FN_ENTRY();

    if(!SYSTEM_STATUS_IS_OK(return_status = DIAG_LOG_Init()))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                            (const char*)DPA_CUNIT_COMP_NAME,
                                            (uint32_t)strlen((const char*)DPA_CUNIT_COMP_NAME),
                                            NULL,
                                            &g_db_cuint_logging_id))
    {
        printf("Middleware Diag Registration failed");
        return;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = MEMMAN_API_Init()))
    {
        DP_LOG_ERROR(("MEMMAN_API_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMCONFIG_Init()))
    {
        DP_LOG_ERROR(("SYSTEMCONFIG_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMTIME_Init()))
    {
        DP_LOG_ERROR(("SYSTEMTIME_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMALARM_Init()))
    {
        DP_LOG_ERROR(("SYSTEMALARM_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBENGINE_API_Init()))
    {
        DP_LOG_ERROR(("DBENGINE_API_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_JSON_Init()))
    {
        DP_LOG_ERROR(("SYSTEMUTIL_JSON_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_DLIST_Init()))
    {
        DP_LOG_ERROR(("SYSTEMUTIL_DLIST_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMITC_API_Init()))
    {
        DP_LOG_ERROR(("SYSTEMITC_API_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_THR_Init()))
    {
        DP_LOG_ERROR(("SYSTEMUTIL_THR_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (DP_API_STATUS_OK != (return_status = DPA_JSON_Init()))
    {
        DP_LOG_ERROR(("DPA_JSON_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (DP_API_STATUS_OK != (return_status = DPA_JSON_PPS_Init()))
    {
        DP_LOG_ERROR(("DPA_JSON_Init() failed with status: 0x%08X\n", return_status));
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    DP_LOG_ERROR(("%s Exit status 0x%x\n", __func__, return_status));
    DP_LOG_FN_EXIT(return_status);

    return return_status;
}


/******************************************************************************
 * This interface will create a buffer for postig events internally and adds the
 * cunit dsa as new task.
/******************************************************************************/
void DB_CUNIT_Init(void)
{
    SYSTEM_STATUS ret_system_status;

    if (!SYSTEM_STATUS_IS_OK(ret_system_status = initializeDependentComponents()))
    {
        ret_system_status = DP_API_STATUS_NOT_OK;
    }

#if 0
    ret_system_status = SYSTEMUTIL_THR_SetStack(
                            &f_db_cuint_thread,
                            DB_CUNIT_Task_STACK_SIZE,
                            &f_db_cunit_task_stack[0]);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
        DIAG_LOG_FATAL(g_db_cuint_logging_id,
            ("DSA set stack size failed return status %d", ret_system_status));
        return;
    }
    ret_system_status = SYSTEMUTIL_THR_Create (
                                &f_db_cuint_thread,
                                "DSA-CUNIT",
                                DB_CUNIT_Task,
                                NULL,
                                f_db_cunit_sytemutil_ctx);
    if (SYSTEMUTIL_STATUS_OK != ret_system_status)
    {
         DIAG_LOG_FATAL(g_db_cuint_logging_id,
            ("DSA C-Unit thread create failed return status %d", ret_system_status));
        return;
    }
#endif
}

