/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.



    Change History

    Date        Author      Description
    10/09/2007  D.Gilson    SystemUtil_THR Update

*************************************************************************/

#include "ssm_upnp_private.h"
#include "ssm_upnp_debug_private.h"
#include "ssm_upnp_pthread_private.h"

extern MEMMAN_API_MemoryPoolHandle *gpSSM_UPNP_MemoryPoolHandle;

static SYSTEM_STATUS SSM_UPNP_PTHREAD_SystemUtil_FreeStaticP(void *ptr);
static void* SSM_UPNP_PTHREAD_SystemUtil_AllocStaticP(uint32_t size);
SSM_PRIVATE int SSM_UPNP_PTHREAD_SystemUtil_PrintMsg(char *msg);
SSM_PRIVATE int SSM_UPNP_PTHREAD_SystemUtil_PrintError(char *msg);
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_PTHREAD_SystemUtil_ContextCreate(void);
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy(void);

/** @brief Systemutil context reference count */
static uint32_t f_ssm_ctx_ref_count_ref_count = 0U;

/** @brief Systemutil context */
static SYSTEMUTIL_CTX_Context f_ctx = NULL;

/** @brief Mutex used to protect initialisation */
#ifdef SSM_COMPONENT_TEST
/* Avoid invalid klocwork warning by initialising in test harness */
extern SYSTEMUTIL_THR_Mutex_t f_SSM_UPNP_sysutil_ctx_mutex;
#else
SYSTEMUTIL_THR_Mutex_t f_SSM_UPNP_sysutil_ctx_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
#endif

/** @brief This function removes static locations within memory pool.
  * This is a NON-BLOCKING method.
  * @return MEMMAN_API_STATUS_OK or MEMMAN_API_STATUS_FAILURE
  */
static SYSTEM_STATUS SSM_UPNP_PTHREAD_SystemUtil_FreeStaticP(void *ptr)
{
    return MEMMAN_API_FreeStaticP(gpSSM_UPNP_MemoryPoolHandle, ptr);
}

/** @brief This function allocates static locations within memory pool.
  * This is a NON-BLOCKING method.
  */
static void* SSM_UPNP_PTHREAD_SystemUtil_AllocStaticP(uint32_t size)
{
    return MEMMAN_API_CallocStaticP(gpSSM_UPNP_MemoryPoolHandle, 1U, size);
}

SSM_PRIVATE int SSM_UPNP_PTHREAD_SystemUtil_PrintMsg(char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_PTHREAD_SystemUtil_PrintMsg"));

    msg = msg;

    SSM_UPNP_DBG_INFO(("%s",msg));

    SSM_UPNP_DBG_FN_EXIT(NULL);

    return 0;
}

SSM_PRIVATE int SSM_UPNP_PTHREAD_SystemUtil_PrintError(char *msg)
{
    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_PTHREAD_SystemUtil_PrintError"));

    msg = msg;

    SSM_UPNP_DBG_ERROR(("%s", msg));

    SSM_UPNP_DBG_FN_EXIT(NULL);

    return 0;
}

/** @brief This function creates SYSTEMUTIL context and/or increments the usage count.
  */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_PTHREAD_SystemUtil_ContextCreate(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_PTHREAD_SystemUtil_ContextCreate"));

    if (SYSTEMUTIL_THR_MutexLock(&f_SSM_UPNP_sysutil_ctx_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        if (f_ssm_ctx_ref_count_ref_count > 0U)
        {
            SSM_UPNP_DBG_INFO(("SYSTEMUTIL ctx already exists"));
            f_ssm_ctx_ref_count_ref_count++;
            status = SSM_UPNP_STATUS_OK;
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Init())
        {
            SSM_UPNP_DBG_ERROR(("SSM_UPNP_PTHREAD_Spawn:SYSTEMUTIL_THR_Init() failed"));
        }
        else if (SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(
                                            &f_ctx,
                                            (SYSTEMUTIL_CTX_AllocMemFunc)SSM_UPNP_PTHREAD_SystemUtil_AllocStaticP,
                                            (SYSTEMUTIL_CTX_FreeMemFunc)SSM_UPNP_PTHREAD_SystemUtil_FreeStaticP,
                                            (SYSTEMUTIL_CTX_PrintMsgFunc)SSM_UPNP_PTHREAD_SystemUtil_PrintMsg,
                                            (SYSTEMUTIL_CTX_PrintErrFunc)SSM_UPNP_PTHREAD_SystemUtil_PrintError))
        {
           SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_CTX_ContextCreate() failed"));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("SYSTEMUTIL Context created successfully"));
            f_ssm_ctx_ref_count_ref_count++;
            status = SSM_UPNP_STATUS_OK;
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&f_SSM_UPNP_sysutil_ctx_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM SYSTEMUTIL context mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief This function destroys SYSTEMUTIL context and/or decrements the usage count.
  */
SSM_PRIVATE SYSTEM_STATUS SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy(void)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy"));

    /* Lock mutex */
    if (SYSTEMUTIL_THR_MutexLock(&f_SSM_UPNP_sysutil_ctx_mutex) == SYSTEMUTIL_STATUS_OK)
    {
        /* Check the reference count and destroy the context */
        if(f_ssm_ctx_ref_count_ref_count > 1U)
        {
            SSM_UPNP_DBG_INFO(("SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy: decrementing SYSTEMUTIL context reference count"));
            f_ssm_ctx_ref_count_ref_count--;
            status = SSM_UPNP_STATUS_OK;
        }
        /*Relase CTX */
        else if(f_ssm_ctx_ref_count_ref_count == 1U)
        {
            if(SYSTEMUTIL_CTX_ContextDestroy(f_ctx)!=SYSTEMUTIL_STATUS_OK)
            {
                SSM_UPNP_DBG_ERROR(("SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy: SYSTEMUTIL_CTX_ContextDestroy() failure! "));
            }
            else
            {
                SSM_UPNP_DBG_INFO(("SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy: SYSTEMUTIL context destroyed successfully"));
                f_ssm_ctx_ref_count_ref_count = 0U;
                status = SSM_UPNP_STATUS_OK;
            }
        }
        else
        {
            SSM_UPNP_DBG_INFO(("SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy: SYSTEMUTIL context already freed"));
            status = SSM_UPNP_STATUS_OK;
        }

        /* Unlock mutex */
        if (SYSTEMUTIL_THR_MutexUnlock(&f_SSM_UPNP_sysutil_ctx_mutex) != SYSTEMUTIL_STATUS_OK)
        {
            SSM_UPNP_DBG_ERROR(("Failed to unlock SSM SYSTEMUTIL context mutex"));
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Spawns a thread
  * This is a NON-BLOCKING method.
  * @param[out] threadID - thread ID
  * @param[in] start_routine - routine to spawn
  * @param[in] thread_config_name - Section of config file containing stack and priority info.
  * @return SSM_UPNP_STATUS_OK or SSM_UPNP_STATUS_FAILURE
  */
SYSTEM_STATUS SSM_UPNP_PTHREAD_Spawn(SYSTEMUTIL_THR_Thread_t *thread_id, uint32_t detach_state,
                                const char *configFileName, const char *thread_section_name,
                                SSM_UPNP_PTHREAD_ROUTINE start_routine, void * start_routine_param)
{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;

    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_PTHREAD_Spawn"));

    if (SSM_UPNP_STATUS_OK != SSM_UPNP_PTHREAD_SystemUtil_ContextCreate())
    {
        SSM_UPNP_DBG_ERROR(("SSM_UPNP_PTHREAD_SystemUtil_ContextCreate() failed"));
    }
    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_InitThreadParamFromConfigFile(thread_id,configFileName,thread_section_name))
    {
        SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile() failed"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_SetDetachState(thread_id,detach_state))
    {
        SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_THR_SetDetachState() failed"));
    }
    else
    {
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Create(thread_id,thread_section_name,start_routine,start_routine_param,f_ctx))
        {
           SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_THR_Create() failed"));
        }
        else
        {
            SSM_UPNP_DBG_INFO(("Created SSM Thread!"));
            status = SSM_UPNP_STATUS_OK;
        }
    }

    SSM_UPNP_DBG_FN_EXIT(status);
    return status;
}

/** @brief Joins a thread
  * This is a NON-BLOCKING method.
  *   @param[out] threadID - thread ID
  *   @return SSM_UPNP_STATUS_OK or SSM_UPNP_STATUS_FAILURE
  */
SYSTEM_STATUS SSM_UPNP_PTHREAD_join(SYSTEMUTIL_THR_Thread_t *thread_id)

{
    SYSTEM_STATUS status = SSM_UPNP_STATUS_ERROR;
    void   *res;

    SSM_UPNP_DBG_FN_ENTRY(("SSM_UPNP_PTHREAD_join"));

    if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_THR_Join(thread_id, (void **)&res))
    {
        SSM_UPNP_DBG_ERROR(("SYSTEMUTIL_THR_Join() failed"));
    }
    else if(SSM_UPNP_STATUS_OK != SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy())
    {
        SSM_UPNP_DBG_ERROR(("SSM_UPNP_PTHREAD_SystemUtil_ContextDestroy() failed"));
    }
    else
    {
        status = SSM_UPNP_STATUS_OK;
    }

    SSM_UPNP_DBG_FN_EXIT(status);

    return status;
}

