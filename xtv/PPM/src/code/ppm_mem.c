/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Memory Interfaces Implementation
*  File Name           : ppm_mem.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of Memory interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdint.h>
#include <string.h>
#include <stdlib.h>

/* cmcf includes */
#include "diag_log.h"
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"

/* API includes */
#include "apippm.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_log.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define PPM_MEMPOOL_NAME   "PPM_POOL"

#ifdef PPM_MEM_POOL_SIZE
#define PPM_MEMPOOL_SIZE   (PPM_MEM_POOL_SIZE * 1024U)
#else
#define PPM_MEMPOOL_SIZE   (32 * 1024U)
#endif /* PPM_MEM_POOL_SIZE */

static SYSTEM_STATUS PPM_SysUtilCtx_Free(void *ptr);

static MEMMAN_API_MemoryPoolHandle *f_ppm_mempool_handle = NULL;
SYSTEMUTIL_CTX_Context g_ppm_sysutil_context;

static int PPM_PrintMsg(char *msg)
{
    PPM_DECLARE_FUNCTION(("PPM_PrintMsg"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("%s", msg));
    return 0;
}

static int PPM_PrintError(char *msg)
{
    PPM_DECLARE_FUNCTION(("PPM_PrintError"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_ERROR(("%s", msg));
    return 0;
}

/* Function Definitions */
/******************************************************************************
*
*  Function Name : PPM_MemInit
*
******************************************************************************/
/*!
*  \brief         This function will initialise memory pool for PPM.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_MemInit(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = MEMMAN_API_STATUS_FAILURE;

    PPM_DECLARE_FUNCTION(("PPM_MemInit"));
    PPM_LOG_FN_ENTRY();

    sys_status = MEMMAN_API_Init();

    if (MEMMAN_API_STATUS_OK == sys_status)
    {
#ifndef VALG_MEM_TEST
        sys_status = MEMMAN_API_MemoryPoolCreateP(&f_ppm_mempool_handle,
                                                  (char *)PPM_MEMPOOL_NAME,
                                                  0U,
                                                  NULL,
                                                  PPM_MEMPOOL_SIZE,
                                                  MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                  0U);

        if ((sys_status != MEMMAN_API_STATUS_OK) && (sys_status != MEMMAN_API_STATUS_POOL_EXISTS))
        {
            PPM_LOG_ERROR(("Failed to create PPM mem pool sys_status 0x%X", sys_status));
        }
        else
        {
            PPM_LOG_INFO(("Mem pool initialized f_ppm_mempool_handle = %d", f_ppm_mempool_handle));
            int_status = PPM_INT_STATUS_OK;
        }
#else
        int_status = PPM_INT_STATUS_OK;
#endif
    }

    if (PPM_INT_STATUS_OK == int_status)
    {
        sys_status  = SYSTEMUTIL_CTX_ContextCreate(&g_ppm_sysutil_context,
                                                   PPM_Malloc,
                                                   PPM_SysUtilCtx_Free,
                                                   PPM_PrintMsg,
                                                   PPM_PrintError);

        if (sys_status != SYSTEMUTIL_STATUS_OK)
        {
            PPM_LOG_ERROR(("Failed to create Sys Util Ctx sys_status 0x%X", sys_status));
            int_status = PPM_INT_STATUS_NOT_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPM_MemTerm
*
******************************************************************************/
/*!
*  \brief         This function will terminate memory pool for PPM.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_MemTerm(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    PPM_DECLARE_FUNCTION(("PPM_MemTerm"));
    PPM_LOG_FN_ENTRY();

    sys_status  = SYSTEMUTIL_CTX_ContextDestroy(g_ppm_sysutil_context);

    if (sys_status != SYSTEMUTIL_STATUS_OK)
    {
        PPM_LOG_ERROR(("Failed to destroy SysUtil Ctx sys_status 0x%X", sys_status));
        sys_status = MEMMAN_API_STATUS_FAILURE;
    }
    else
    {
#ifndef VALG_MEM_TEST
        sys_status = MEMMAN_API_MemoryPoolDestroyP(f_ppm_mempool_handle);
        if (MEMMAN_API_STATUS_OK != sys_status)
        {
            PPM_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed sys_status 0x%X", sys_status));
        }
        else
        {
            int_status = PPM_INT_STATUS_OK;
        }
#else
        int_status = PPM_INT_STATUS_OK;
#endif
    }

    if (PPM_INT_STATUS_OK == int_status)
    {
        f_ppm_mempool_handle = NULL;

        sys_status = MEMMAN_API_Term();

        if (MEMMAN_API_STATUS_OK != sys_status)
        {
            PPM_LOG_ERROR(("MEMMAN_API_Term failed sys_status 0x%X", sys_status));
        }
        else
        {
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPM_Malloc
*
******************************************************************************/
/*!
*  \brief         This function will allocate memory from PPM memory pool.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void *PPM_Malloc(uint32_t size)
{
    uint32_t *ptr = NULL;

    PPM_DECLARE_FUNCTION(("PPM_Malloc"));
    PPM_LOG_FN_ENTRY();

#ifndef VALG_MEM_TEST
    ptr = MEMMAN_API_AllocStaticP(f_ppm_mempool_handle, size);
#else
    ptr = malloc(size);
#endif

    if (!ptr)
    {
        PPM_LOG_ERROR(("Failed to allocate memory"));
    }
    else
    {
        memset(ptr, 0x0U, size);
    }

    PPM_LOG_RETURN(("ptr = %p", ptr));
    return (void *)ptr;
}


/******************************************************************************
*
*  Function Name : PPM_Free
*
******************************************************************************/
/*!
*  \brief         This function will deallocate memory from PPM memory pool.
*
*  \param[in]     None
*  \param[out]    None
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
void PPM_Free(void *ptr)
{
    SYSTEM_STATUS sys_status;

    PPM_DECLARE_FUNCTION(("PPM_Free"));
    PPM_LOG_FN_ENTRY();

    PPM_LOG_INFO(("ptr = %p", ptr));

#ifndef VALG_MEM_TEST
    sys_status = MEMMAN_API_FreeStaticP(f_ppm_mempool_handle, ptr);
#else
    free(ptr);
    sys_status = MEMMAN_API_STATUS_OK;
#endif

    if (MEMMAN_API_STATUS_OK != sys_status)
    {
        PPM_LOG_ERROR(("Failed to free memory sys_status 0x%X", sys_status));
    }

    PPM_LOG_FN_EXIT(SYSTEM_STATUS_GET_STATUS(sys_status));
}

/******************************************************************************
*
*  Function Name : PPM_SysUtilCtx_Free
*
******************************************************************************/
/*!
*  \brief         This function will free allocated memory used by systemutils.
*
*  \param[in]     None
*
*  \return        PPM_API_STATUS_OK
*
******************************************************************************/
static SYSTEM_STATUS PPM_SysUtilCtx_Free(void *ptr)
{
    PPM_Free(ptr);
    return(PPM_API_STATUS_OK);
}

