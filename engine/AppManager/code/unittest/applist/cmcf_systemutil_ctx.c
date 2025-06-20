/*****************************************************************************
* Copyright (c) NDS Limited 2005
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
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemutil_ctx.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : SYSTEMUTIL Contexts.
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdint.h>
#include "stdbool.h"
/* Intermodule includes */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_ctx_private.h"
#include "systemutil_thread.h"

struct SYSTEMUTIL_CTX_ContextTag ContextTable[SYSTEMUTIL_CTX_NCONTEXTS_MAX];
static SYSTEMUTIL_THR_Mutex_t fCtxMutex ;
static uint32_t fCtxCount = 0U;

extern uint8_t is_first;
/*===================================Static Functions=========================*/

static SYSTEM_STATUS SYSTEMUTIL_CTX_Init(void);

/*============================================================================*/

/*===========================================================================*/
/**
 * \brief SYSTEMUTIL_CTX_Init.
 *        Initialize context table
 * \param[in] void.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS SYSTEMUTIL_CTX_Init(void)
{
    uint32_t idx;
    static bool ctxTableInitialized = false;
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    if (!ctxTableInitialized)
    {
        (void)SYSTEMUTIL_THR_MutexInit(&fCtxMutex, NULL, NULL);
        status = SYSTEMUTIL_THR_MutexLock(&fCtxMutex);
        if(status == SYSTEMUTIL_STATUS_OK)
        {
            for (idx = 0U; idx < SYSTEMUTIL_CTX_NCONTEXTS_MAX; idx++)
            {
                ContextTable[idx].magic = SYSTEMUTIL_CTX_MAGIC_INVALID;
                ContextTable[idx].allocFn = NULL;
                ContextTable[idx].freeFn = NULL;
                ContextTable[idx].printMsgFn = NULL;
                ContextTable[idx].printErrFn = NULL;
            }
            status = SYSTEMUTIL_THR_MutexUnlock(&fCtxMutex);
            if(status == SYSTEMUTIL_STATUS_OK)
            {
                ctxTableInitialized = true;
            }
        }
    }
    return status;
}

/*===========================================================================*/
/**
 * \brief Create a SYSTEMUTIL Context.
 * \param[out] context pointer to the SYSTEMUTIL context.
 * \param[in] allocMemFunc pointer to the memory allocation function. Mandatory.
 * \param[in] freeMemFunc pointer to the memory deallocation function. Mandatory.
 * \param[in] printMsgFunc pointer to the message log function. Can be NULL.
 * \param[in] printErrFunc pointer to the error log function. Can be NULL.
 *
 * \retval #SYSTEMUTIL_STATUS_OK successful.
 * \retval #SYSTEMUTIL_STATUS_NULL_POINTER context, allocMemFunc or freeMemfunc
 *                                        is a null pointer.
 * \retval #SYSTEMUTIL_STATUS_NO_SPACE no more available contexts.
 *
 * Create a SYSTEMUTIL Context. A SYSTEMUTIL Context must be created before
 * using any SYSTEMUTIL interface. Several contexts can be created per
 * client component.
 *
 * A SYSTEMUTIL Context contains pointers to the functions used by
 * SYSTEMUTIL for memory allocation and log output.
 *
 * Only the allocMemFunc and freeMemFunc parameters are mandatory.
 * If printMsgFunc and/or printErrFunc are NULL, no message/error logs
 * will be printed.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(
                        SYSTEMUTIL_CTX_Context * context,
                        SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                        SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                        SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                        SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_CTX_Context newCtx = NULL;
    uint32_t idx;

    if( is_first == 0 )
        return status;

    status = SYSTEMUTIL_CTX_Init();
    if(status == SYSTEMUTIL_STATUS_OK)
    {
        if ((context == NULL) || (allocMemFunc == NULL) || (freeMemFunc == NULL))
        {
            status = SYSTEMUTIL_STATUS_NULL_POINTER;
        }
        else
        {
            status = SYSTEMUTIL_THR_MutexLock(&fCtxMutex);
            if(status == SYSTEMUTIL_STATUS_OK)
            {
                if (fCtxCount < (SYSTEMUTIL_CTX_NCONTEXTS_MAX - 1U))
                {
                    fCtxCount++;
                    for (idx = 0U; idx < SYSTEMUTIL_CTX_NCONTEXTS_MAX; idx++)
                    {
                        if (ContextTable[idx].magic == SYSTEMUTIL_CTX_MAGIC_INVALID)
                        {
                            newCtx = &ContextTable[idx];
                            break;
                        }
                    }
                    if (newCtx != NULL)
                    {
                        newCtx->magic = SYSTEMUTIL_CTX_MAGIC_VALID;
                        newCtx->allocFn = allocMemFunc;
                        newCtx->freeFn = freeMemFunc;
                        newCtx->printMsgFn = printMsgFunc;
                        newCtx->printErrFn = printErrFunc;
                    }
                    else
                    {
                        /* should have failed the fCtxCount test */
                        status = SYSTEMUTIL_STATUS_NO_SPACE;
                    }
                }
                else
                {
                    status = SYSTEMUTIL_STATUS_NO_SPACE;
                }
                status = SYSTEMUTIL_THR_MutexUnlock(&fCtxMutex);
                if(status == SYSTEMUTIL_STATUS_OK)
                {
                    *context = newCtx;
                }
            }
        }
    }
    return status;
}

/*===========================================================================*/
/** \brief Destroy a SYSTEMUTIL Context.
 *  \param[in] context pointer to the SYSTEMUTIL context.
 *
 *  \retval #SYSTEMUTIL_STATUS_OK successful.
 *  \retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 *  Destroy a SYSTEMUTIL Context.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(
                        SYSTEMUTIL_CTX_Context  context)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    if (!SYSTEMUTIL_CTX_IS_VALID(context))
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        status = SYSTEMUTIL_THR_MutexLock(&fCtxMutex);
        if(status == SYSTEMUTIL_STATUS_OK)
        {
            fCtxCount--;
            memset(context, 0, sizeof(struct SYSTEMUTIL_CTX_ContextTag));
            context->magic = SYSTEMUTIL_CTX_MAGIC_INVALID;

            status = SYSTEMUTIL_THR_MutexUnlock(&fCtxMutex);
        }
    }
    return status;
}

/*===========================================================================*/
/** \brief Set the message log function.
 *  \param[in] context pointer to the SYSTEMUTIL context.
 *  \param[in] printMsgFunc pointer to the message log function.
 *
 *  \retval #SYSTEMUTIL_STATUS_OK successful.
 *  \retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 *  Dynamically change the message log function of a SYSTEMUTIL Context.
 *  If printMsgFunc is NULL, no message logs will be printed.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextSetPrintMsgFunc(
                        SYSTEMUTIL_CTX_Context  context,
                        SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    if (SYSTEMUTIL_CTX_IS_VALID(context))
    {
        context->printMsgFn = printMsgFunc;
    }
    else
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    return status;
}

/*===========================================================================*/
/** \brief Set the error log function.
 *  \param[in] context pointer to the SYSTEMUTIL context.
 *  \param[in] printErrFunc pointer to the error log function.
 *
 *  \retval #SYSTEMUTIL_STATUS_OK successful.
 *  \retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 *  Dynamically change the error log function of a SYSTEMUTIL Context.
 *  If printErrFunc is NULL, no error logs will be printed.
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMUTIL_CTX_ContextSetPrintErrFunc(
                        SYSTEMUTIL_CTX_Context  context,
                        SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    if (SYSTEMUTIL_CTX_IS_VALID(context))
    {
        context->printErrFn = printErrFunc;
    }
    else
    {
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    return status;
}


