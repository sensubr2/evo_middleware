#include "vws_test_internal.h"

#define VWS_CUNIT_COMP_NAME     ("VWS-CUNIT")

DIAG_LOG_uiSegmentId_t          g_vws_cuint_logging_id = DIAG_LOG_INVALID_SEGMENTID;

/******************************************************************************
 * This function intilaizes all the system dependant components
 *****************************************************************************/
static SYSTEM_STATUS initializeDependentComponents()
{
    SYSTEM_STATUS return_status = VWS_STATUS_ERROR;

    DIAG_DECLARE_FUNCTION("initializeDependentComponents");
    DIAG_LOG_FN_ENTRY(g_vws_cuint_logging_id);

    if(!SYSTEM_STATUS_IS_OK(return_status = DIAG_LOG_Init()))
    {
        return_status = VWS_STATUS_ERROR;
    }
    else if (DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                            (const char*)VWS_CUNIT_COMP_NAME,
                                            (uint32_t)strlen((const char*)VWS_CUNIT_COMP_NAME),
                                            NULL,
                                            &g_vws_cuint_logging_id))
    {
        CoreDebug("Middleware Diag Registration failed");
        return;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMCONFIG_Init()))
    {
        DIAG_LOG_ERROR(g_vws_cuint_logging_id,
            ("SYSTEMCONFIG_Init() failed with status: 0x%08X", return_status));
        return_status = VWS_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_JSON_Init()))
    {
        DIAG_LOG_ERROR(g_vws_cuint_logging_id,
            ("SYSTEMUTIL_JSON_Init() failed with status: 0x%08X", return_status));
        return_status = VWS_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_DLIST_Init()))
    {
        DIAG_LOG_ERROR(g_vws_cuint_logging_id,
            ("SYSTEMUTIL_DLIST_Init() failed with status: 0x%08X", return_status));
        return_status = VWS_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMITC_API_Init()))
    {
        DIAG_LOG_ERROR(g_vws_cuint_logging_id,
            ("SYSTEMITC_API_Init() failed with status: 0x%08X", return_status));
        return_status = VWS_STATUS_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMUTIL_THR_Init()))
    {
        DIAG_LOG_ERROR(g_vws_cuint_logging_id,
            ("SYSTEMUTIL_THR_Init() failed with status: 0x%08X", return_status));
        return_status = VWS_STATUS_ERROR;
    }

    CMCF_Mutex_Init();

    if (!SYSTEM_STATUS_IS_OK(return_status = VWSS_Init()))
    {
        DIAG_LOG_ERROR(g_vws_cuint_logging_id,
            ("VWSS_Init() failed with status: 0x%08X", return_status));
        return_status = VWS_STATUS_ERROR;
    }
    else
    {
        return_status = VWS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(g_vws_cuint_logging_id, return_status);
    return return_status;
}


/******************************************************************************
 * This interface will create a buffer for postig events internally and adds the
 * cunit dsa as new task.
/******************************************************************************/
void VWS_CUNIT_Init(void)
{
    SYSTEM_STATUS ret_system_status;

    DIAG_DECLARE_FUNCTION("VWS_CUNIT_Init");

    if (!SYSTEM_STATUS_IS_OK(ret_system_status = initializeDependentComponents()))
    {
        DIAG_LOG_ERROR(g_vws_cuint_logging_id,
            ("initializeDependentComponents() failed with status: 0x%08X", ret_system_status));
        ret_system_status = VWS_STATUS_ERROR;
    }
}

