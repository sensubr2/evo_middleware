#include "pvr_vod_poster_dld_test_internal.h"

#define PVR_CUNIT_COMP_NAME     ("DP_PVR")

DIAG_LOG_uiSegmentId_t g_pvr_logging_id = DIAG_LOG_INVALID_SEGMENTID;

static SYSTEM_STATUS initializeDependentComponents()
{
    SYSTEM_STATUS return_status = DP_API_STATUS_NOT_OK;

    printf("initializeDependentComponents \n");

    if(!SYSTEM_STATUS_IS_OK(return_status = DIAG_LOG_Init()))
    {
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                            (const char*)PVR_CUNIT_COMP_NAME,
                                            (uint32_t)strlen((const char*)PVR_CUNIT_COMP_NAME),
                                            NULL,
                                            &g_pvr_logging_id))
    {
        printf("Middleware Diag Registration failed");
        return;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = MEMMAN_API_Init()))
    {
        printf("MEMMAN_API_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMCONFIG_Init()))
    {
        printf("SYSTEMCONFIG_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMTIME_Init()))
    {
        printf("SYSTEMTIME_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMALARM_Init()))
    {
        printf("SYSTEMALARM_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = DBENGINE_API_Init()))
    {
        printf("DBENGINE_API_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_JSON_Init()))
    {
        printf("SYSTEMUTIL_JSON_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_DLIST_Init()))
    {
        printf("SYSTEMUTIL_DLIST_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMITC_API_Init()))
    {
        printf("SYSTEMITC_API_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_THR_Init()))
    {
        printf("SYSTEMUTIL_THR_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMSTRING_Init()))
    {
        printf("SYSTEMSTRING_Init() failed with status: 0x%08X\n", return_status);
        return_status = DP_API_STATUS_NOT_OK;
    }
    else
    {
        return_status = DP_API_STATUS_OK;
    }

    printf("%s Exit status 0x%x\n", __func__, return_status);
    return return_status;
}


/******************************************************************************
 * This interface will create a buffer for postig events internally and adds the
 * cunit dsa as new task.
/******************************************************************************/
void PVR_CUNIT_Init(void)
{
    SYSTEM_STATUS ret_system_status;

    printf("PVR_CUNIT_Init \n");

    if (!SYSTEM_STATUS_IS_OK(ret_system_status = initializeDependentComponents()))
    {
        printf("initializeDependentComponents() failed with status: 0x%08X\n", ret_system_status);
        ret_system_status = DP_API_STATUS_NOT_OK;
    }
}

