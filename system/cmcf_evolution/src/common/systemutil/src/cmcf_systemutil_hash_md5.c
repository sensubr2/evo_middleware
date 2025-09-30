/**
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
 */


#include <assert.h>

#include "md5.h"

#include <systemutil_hash_md5.h>
/*lint -e652 -e10 -e49 -e101 -e601 -e19 -e129 -e132 */
#include <systemutil_thread.h>
/*lint +e652 +e10 +e49 +e101 +e601 +e19 +e129 +e132 */
#include "systemutil_err_private.h"
#include "systemutil_ctx_private.h"


/******************************************************************************/
/*** V A R I A B L E S ********************************************************/
/******************************************************************************/

static SYSTEMUTIL_THR_Mutex_t s_md5_init_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static uint32_t s_systemutil_hash_md5_init_count = 0U;


/******************************************************************************/
/**************************** Public Methods **********************************/
/******************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    (void)SYSTEMUTIL_THR_MutexLock(&s_md5_init_mutex);

    s_systemutil_hash_md5_init_count++;

    (void)SYSTEMUTIL_THR_MutexUnlock(&s_md5_init_mutex);

    return status;
}


SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    (void)SYSTEMUTIL_THR_MutexLock(&s_md5_init_mutex);

    if (0U != s_systemutil_hash_md5_init_count)
        s_systemutil_hash_md5_init_count--;

    (void)SYSTEMUTIL_THR_MutexUnlock(&s_md5_init_mutex);

    return status;
}


SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_CreateContext(
                    SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                    SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_MD5_Context_t l_mdContext;

    E_ENTER("SYSTEMUTIL_HASH_MD5_CreateContext");

    assert(s_systemutil_hash_md5_init_count != 0U);

    SYSTEMUTIL_FAIL_IF((mdContext == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* Allocate a MD5 context structure. */
    SYSTEMUTIL_CTX_MALLOC(status, l_mdContext, (SYSTEMUTIL_HASH_MD5_Context_t), ctx, sizeof (_systemutil_MD5_CTX));
    SYSTEMUTIL_FAIL_IF((l_mdContext == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);

    _systemutil_MD5Init(l_mdContext);

    /* Return the created table. */
    *mdContext = l_mdContext;

E_EXIT:
    return status;
}


SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Update(
                    SYSTEMUTIL_HASH_MD5_Context_t mdContext,
                    uint8_t * inBuf,
                    uint32_t inLen)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    E_ENTER("SYSTEMUTIL_HASH_MD5_Update");

    assert(s_systemutil_hash_md5_init_count != 0U);

    if(NULL != inBuf)
    {
        _systemutil_MD5Update(mdContext, inBuf, inLen);
        status = SYSTEMUTIL_STATUS_OK;
    }   

    return status;
}


SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_Final(
                    SYSTEMUTIL_HASH_MD5_Context_t mdContext,
                    uint8_t * digest)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER ;

    E_ENTER("SYSTEMUTIL_HASH_MD5_Final");

    assert(s_systemutil_hash_md5_init_count != 0U);

    if(NULL != digest)
    {
        _systemutil_MD5Final(mdContext, digest);
        status = SYSTEMUTIL_STATUS_OK;
    }

    return status;
}


SYSTEM_STATUS SYSTEMUTIL_HASH_MD5_DestroyContext(
                    SYSTEMUTIL_HASH_MD5_Context_t * mdContext,
                    SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_MD5_Context_t l_mdContext = NULL;

    E_ENTER("SYSTEMUTIL_HASH_MD5_DestroyContext");

    assert(s_systemutil_hash_md5_init_count != 0U);

    SYSTEMUTIL_FAIL_IF((mdContext == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    l_mdContext = *mdContext;

    /* Free the MD5 context structure. */
    SYSTEMUTIL_CTX_FREE(status, ctx, l_mdContext);

    /* Free the pointer. */
    *mdContext = NULL;

E_EXIT:
    return status;
}


