#include "mhc_sdlm_test_internal.h"

#define SDLM_CUNIT_COMP_NAME     ("SDLM_CLIENT-CUNIT")

extern OS_EVENT *task_sync_sem;

static SYSTEM_STATUS initializeDependentComponents();

/******************************************************************************
 * This function intilaizes all the system dependant components
 *****************************************************************************/
static SYSTEM_STATUS initializeDependentComponents()
{
    SYSTEM_STATUS       return_status = SDLM_INT_STATUS_NOT_OK;

    SDLM_DECLARE_FUNCTION("initializeDependentComponents");
    if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMCONFIG_Init()))
    {
        SDLM_LOG_ERROR(("SYSTEMCONFIG_Init() failed with status: 0x%08X", return_status));
        return_status = SDLM_INT_STATUS_NOT_OK;
    }
    if (!SYSTEM_STATUS_IS_OK(return_status = SYSTEMITC_API_Init()))
    {
        SDLM_LOG_ERROR(("SYSTEMITC_API_Init() failed with status: 0x%08X", return_status));
        return_status = SDLM_INT_STATUS_NOT_OK;
    }
    (void) MEMMAN_API_Init();
    (void) CMCF_Mutex_Init();

    if (!SYSTEM_STATUS_IS_OK(return_status = SDLM_API_TaskInit()))
    {
        SDLM_LOG_ERROR(("SDLM_API_TaskInit() failed with status: 0x%08X", return_status));
        return_status = SDLM_INT_STATUS_NOT_OK;
    }
    else
    {
        task_sync_sem   = OSSemCreate(0);
        OSSemPost(task_sync_sem);
        sleep(2);

        MHC_MOCK_SendApplicationFoundEvent();

        MHC_MOCK_SendSDLMStartEvent();

        MHC_MOCK_SendApplicationContainerEvent();


        return_status = SDLM_INT_STATUS_OK;
    }

    return return_status;
}


/******************************************************************************
 * This interface will create a buffer for postig events internally and adds the
 * cunit dsa as new task.
/******************************************************************************/
void MHC_SDLM_CUNIT_Init(void)
{
    SYSTEM_STATUS ret_system_status;


    SDLM_DECLARE_FUNCTION("MHC_SDLM_CUNIT_Init");
    SDLM_LOG_FN_ENTRY();
    SDLM_LOG_INFO(("************  Testing MHC_SDLM_CUNIT_Init   ************* "));
    initializeDependentComponents();
    sleep(10);
    SDLM_LOG_INFO(("************  Testing MHC_SDLM_CUNIT_Init   ************* "));

}

