/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_mem.c
*  Author            : Vasundhara Kamat
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* General includes */
#include "type.h"

/* Intermodule includes */
#include "http_api_async.h"
#include "memman.h"
#include "systemitc_api.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemconfig.h"
#include "systemstring.h"
#include "systemlocator.h"

/* Intramodule includes */
#include "vcpwsc_api.h"
#include "vcpwsc_task.h"
#include "vcpwsc_mgr.h"
#include "vcpwsc_mem.h"
#include "vcpwsc_cfg.h"

#define VCPWSC_DBG(params) //printf("vcpwsc_mem.c %d> ", __LINE__); printf params; printf("\n");
#define VCPWSC_MEM_POOL_NAME "VCPWSC_MEM"

static MEMMAN_API_MemoryPoolHandle *f_vcpwsc_memory_pool;
static SYSTEMUTIL_CTX_Context f_vcpwsc_sysutil_context;

static int VCPWSC_CtxPrintLog(char *msg);
static int VCPWSC_CtxPrintError(char *msg);

/*******************************************************************************
 *  Function Name : VCPWSC_MemInit
 *  Description   : Initilizes the Memory Manager Interface for VCPWSC. This also creates
 *                  the memory pool which will be used for all memory requirements for VCPWSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : SYSTEM_STATUS_NOT_OK/ SYSTEM_STATUS_OK
 ******************************************************************************/
SYSTEM_STATUS VCPWSC_MemInit(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    /*Initialize the memman module*/
    status = MEMMAN_API_Init();
    if (SYSTEM_STATUS_IS_OK(status))
    {

        /*Create a memory pool for VCPWSC internal use*/
        status = MEMMAN_API_MemoryPoolCreateP(&f_vcpwsc_memory_pool,
                                              VCPWSC_MEM_POOL_NAME,
                                              0,
                                              NULL,
                                              g_vcpwsc_configurations.mem_pool_size,
                                              MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                              0);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            MEMMAN_API_Term();
        }
    }
    else
    {
        VCPWSC_DBG(("MEMMAN_API_Init: Failed"));
    }
    VCPWSC_DBG(("VCPWSC_MemInit: status[%d] mem_pool_size[%d]", status, g_vcpwsc_configurations.mem_pool_size));
    return status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_MemTerm
 *  Description   : Destroys the memory pool created for VCPWSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void VCPWSC_MemTerm(void)
{
    /*Destroy the memory pool created for VCPWSC*/
    MEMMAN_API_MemoryPoolDestroyP(f_vcpwsc_memory_pool);

    /*Term memman instance cretaes for VCPWSC*/
    MEMMAN_API_Term();
}

/*******************************************************************************
 *  Function Name : VCPWSC_CreateSysUtilContext
 *  Description   : Creates the SystemUtil Context for VCPWSC
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : Success or Failure
 ******************************************************************************/
SYSTEM_STATUS VCPWSC_CreateSysUtilContext(void)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    /*Create the event queue for VCPWSC*/
    status = SYSTEMUTIL_CTX_ContextCreate(&f_vcpwsc_sysutil_context,
                                          VCPWSC_MemPoolAllocateMemory,
                                          VCPWSC_MemPoolFreeMemory,
                                          VCPWSC_CtxPrintLog,
                                          VCPWSC_CtxPrintError);
    return status;
}

/*******************************************************************************
 *  Function Name : VCPWSC_DestroySysUtilContext
 *  Description   : Destroys the VCPWSC system util context
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void VCPWSC_DestroySysUtilContext(void)
{
    /*Create the event queue for VCPWSC*/
    SYSTEMUTIL_CTX_ContextDestroy(f_vcpwsc_sysutil_context);
}

/******************************************************************************
 *  Function Name : VCPWSC_MemPoolAllocateMemory
 *
 *  \brief        : Allocate mem pool
 *
 *  \param[in]    : size_to_allocate
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
void *VCPWSC_MemPoolAllocateMemory(uint32_t size_to_allocate)
{
    void *vcpwsc_alloc_ptr = NULL;

    if (f_vcpwsc_memory_pool != NULL)
    {
        vcpwsc_alloc_ptr = MEMMAN_API_AllocStaticP(f_vcpwsc_memory_pool,size_to_allocate);
    }
    return vcpwsc_alloc_ptr;
}

/******************************************************************************
 *  Function Name : VCPWSC_MemPoolFreeMemory
 *
 *  \brief        : Free memory pool
 *
 *  \param[in]    : vcpwsc_alloc_ptr
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
SYSTEM_STATUS VCPWSC_MemPoolFreeMemory(void *vcpwsc_alloc_ptr)
{
    SYSTEM_STATUS status = SYSTEM_STATUS_NOT_OK;

    if (f_vcpwsc_memory_pool != NULL)
    {
        status = MEMMAN_API_FreeStaticP(f_vcpwsc_memory_pool,vcpwsc_alloc_ptr);
    }
    return (status);
}

/******************************************************************************
 *  Function Name : VCPWSC_CtxPrintLog
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int VCPWSC_CtxPrintLog(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/******************************************************************************
 *  Function Name : VCPWSC_CtxPrintError
 *
 *  \brief        : Needed by SYSTEMUTIL_CTX
 *
 *  \param[in]    : msg
 *
 *  \return       : SYSTEM_STATUS_OK/ SYSTEM_STATUS_NOT_OK.
 *
 *****************************************************************************/
static int VCPWSC_CtxPrintError(char *msg)
{
    /* To Avoid PC Lint Warning */
    msg = msg;
    return 0;
}

/******************************************************************************
 *  Function Name : VCPWSC_GetSysUtilContext
 *
 *  \brief        : Gives the SYSTEMUTIL_CTX
 *
 *  \param[in]    : None
 *
 *  \return       : SYSTEMUTIL_CTX_Context
 *
 *****************************************************************************/
SYSTEMUTIL_CTX_Context VCPWSC_GetSysUtilContext(void)
{
    return f_vcpwsc_sysutil_context;
}

