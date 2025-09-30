/**
 * @file       systemutil_tbx_mempool.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2008
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief   Thread wrapper API
 */


/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/

#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#include "systemutil_thread.h"
#include "memman.h"

#include "systemutil_cmn_private.h"
#include "systemutil_err_private.h"
#include "systemutil_ctx_private.h"
#include "systemutil_tbx.h"

E_DEF_MODULE("systemutil_tbx_mempool.c");

/*****************************************************************************/
/*** M A C R O S *************************************************************/
/*****************************************************************************/

#define SYSTEMUTIL_TBX_MPOOL_MAX_NAME_LEN (40U)

#define SYSTEMUTIL_TBX_MPOOL_MAX_STRING_LEN     (SYSTEMUTIL_TBX_MPOOL_MAX_NAME_LEN + SYSTEMUTIL_TBX_MPOOL_PREFIX_MAX_NAME_SIZE)
#define SYSTEMUTIL_TBX_MPOOL_SECTION_NAME       "SYSTEMUTIL_MEMORY"

/*****************************************************************************/
/*** D E C L A R A T I O N S *************************************************/
/*****************************************************************************/

/* private variables */
static uint32_t g_ref_count = 0U;

/* public variables */
extern bool g_su_tbx_initialized;

/*****************************************************************************/
/*** F U N C T I O N S *******************************************************/
/*****************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_TBX_MPOOL_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("MPOOL_Init");

    if (0U == g_ref_count)
    {
        if (g_su_tbx_initialized)
        {
            if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_Init()))
            {
                status = SYSTEMUTIL_STATUS_FAILED;
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_Init()))
            {
                status = SYSTEMUTIL_STATUS_FAILED;
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_Init()))
            {
                status = SYSTEMUTIL_STATUS_FAILED;
            }
            else
            {
                g_ref_count = 1U;
            }
        }
        else
        {
            status = SYSTEMUTIL_STATUS_NOT_INITIALISED;
        }
    }
    else
    {
        g_ref_count++;
    }

    return status;
}

/*****************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_TBX_MPOOL_Create(SYSTEMUTIL_CTX_Context ctx,
                                          MEMMAN_API_MemoryPoolHandle ** pool,
                                          const char *configFileName,
                                          const char *poolNamePrefix, bool appendProcessName)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMCONFIG_HANDLE handle;
    char    name[SYSTEMUTIL_TBX_MPOOL_MAX_STRING_LEN];
    char    sectionName[SYSTEMUTIL_TBX_MPOOL_MAX_STRING_LEN];
    char    poolName[SYSTEMUTIL_TBX_MPOOL_MAX_STRING_LEN];
    uint32_t length = SYSTEMUTIL_TBX_MPOOL_MAX_STRING_LEN;
    uint32_t poolFlags;
    uint32_t poolSize;

    E_ENTER("MPOOL_Create");

    /* Initialised */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((NULL == pool), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((NULL == configFileName), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((NULL == poolNamePrefix), SYSTEMUTIL_STATUS_NULL_POINTER);

    *pool = NULL;

    /* read memory pool values from config file */
    if (appendProcessName == false)
    {
        sprintf(sectionName, "%s", SYSTEMUTIL_TBX_MPOOL_SECTION_NAME);
    }
    else
    {
        if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_GetProcessName(name, &length)))
        {
            sprintf(sectionName, "%s_%s", SYSTEMUTIL_TBX_MPOOL_SECTION_NAME, name);
        }
        else
        {
            sprintf(sectionName, "%s_%s", SYSTEMUTIL_TBX_MPOOL_SECTION_NAME, "FAIL");
        }
    }

    if (SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_OpenFile(configFileName, &handle)))
    {
        /* Read pool name */
        length = SYSTEMUTIL_TBX_MPOOL_MAX_STRING_LEN;

        /* Read pool size */
        sprintf(name, "%s_NAME", poolNamePrefix);
        if (SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetStringValue(handle, sectionName, name, &length, poolName)))
        {
            /* Read pool flags */
            sprintf(name, "%s_SIZE", poolNamePrefix);
            if (SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(handle, sectionName, name, &poolSize)))
            {
                sprintf(name, "%s_FLAGS", poolNamePrefix);
                if (SYSTEM_STATUS_IS_OK(SYSTEMCONFIG_GetIntegerValue(handle, sectionName, name, &poolFlags)))
                {
                    /* Create memory pool */
                    status = MEMMAN_API_MemoryPoolCreateP(pool, poolName, poolFlags, NULL, poolSize, 0U, MEMMAN_API_MEMORY_POOL_NO_CHUNK);
                    if (!SYSTEM_STATUS_IS_OK(status) && (status != MEMMAN_API_STATUS_POOL_EXISTS))
                    {
                        status = SYSTEMUTIL_STATUS_NO_MEMORY;
                    }
                    else
                    {
                        status = SYSTEMUTIL_STATUS_OK;
                    }
                }
                else
                {
                    status = SYSTEMUTIL_STATUS_FAILED;
                }
            }
            else
            {
                status = SYSTEMUTIL_STATUS_FAILED;
            }
        }
        else
        {
            status = SYSTEMUTIL_STATUS_FAILED;
        }

        (void) SYSTEMCONFIG_CloseFile(handle);
    }
    else
    {
        status = SYSTEMUTIL_STATUS_FAILED;
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if ((ctx != NULL) && (status != SYSTEMUTIL_STATUS_INVALID_OBJECT))
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }
    return status;
}

/*****************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_TBX_MPOOL_Destroy(SYSTEMUTIL_CTX_Context ctx,
                                           MEMMAN_API_MemoryPoolHandle * pool)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("MPOOL_Destroy");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((pool == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    if (!SYSTEM_STATUS_IS_OK(MEMMAN_API_MemoryPoolDestroyP(pool)))
    {
        status = SYSTEMUTIL_STATUS_FAILED;
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if ((ctx != NULL) && (status != SYSTEMUTIL_STATUS_INVALID_OBJECT))
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }
    return status;
}

/*****************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_TBX_MPOOL_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("MPOOL_Term");

    /* Initialised ? */
    SYSTEMUTIL_FAIL_IF_NOT((g_ref_count > 0U), SYSTEMUTIL_STATUS_NOT_INITIALISED);

    if (1U == g_ref_count)
    {
        (void) SYSTEMUTIL_THR_Term();
        (void) SYSTEMCONFIG_Term();
        (void) MEMMAN_API_Term();

        g_ref_count = 0U;
    }
    else
    {
        g_ref_count--;
    }

  E_EXIT:
    return status;
}


