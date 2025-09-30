/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#include "scp_util.h"
#include "scp_priv.h"

#if !defined(SCP_TEST)
#include "ums_mem.h"
#include "ums_scp_tree_stack.h"
#include "ums_scp_tree.h"
#endif
#include "ums_diag.h"

/* Macros allow to use the code both in UMS
 * and in the test application on PC */
#if !defined(SCP_TEST)
#define UMS_SCP_STRDUP(val) \
    parser_util_strdup(val)
#define UMS_SCP_MEM_ALLOC(size) \
    UMS_SV_alloc(size)
#define UMS_SCP_MEM_REALLOC(ptr, size) \
    UMS_SV_realloc(ptr, size)
#define UMS_SCP_MEM_FREE(ptr) \
    (void)UMS_SV_free(ptr)
#define UMS_SCP_FREE_NODES(root) \
    parser_util_FreeNodes(root)
#else
#define UMS_SCP_STRDUP(val) \
    strdup(val)
#define UMS_SCP_MEM_ALLOC(size) \
    malloc(size)
#define UMS_SCP_MEM_REALLOC(ptr, size) \
    realloc(ptr, size)
#define UMS_SCP_MEM_FREE(ptr) \
    free(ptr)
#define UMS_SCP_FREE_NODES(root)
#endif

#if !defined(SCP_TEST)

static char *parser_util_strdup(const char *pString)
{
    char *pStringNew = NULL;
    size_t str_length;

    if (pString)
    {
        str_length = strlen(pString);
        pStringNew = UMS_SV_alloc(str_length + 1U);
        if (pStringNew)
        {
            strncpy(pStringNew, pString, str_length + 1U);
        }
    }
    return pStringNew;
}

static void parser_util_FreeNodes(struct UMS_SCP_Node *pRoot)
{
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;

    UMS_DECLARE_FN();

    stackHandle = UMS_SCP_TsCreate();

    if (stackHandle != 0u)
    {
        pNode = pRoot;
        if (pNode != NULL)
        {
            UMS_SCP_TsPush(stackHandle, pNode);
        }

        while (!UMS_SCP_TsIsEmpty(stackHandle))
        {
            pNode = UMS_SCP_TsPeek(stackHandle);

            if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_LEFT_BRANCH) == false) &&
                (pNode->opType == UMS_SCP_BINARY) &&
                (pNode->operation.binaryOp.lNode != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_LEFT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
            }
            else if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                    (pNode->opType == UMS_SCP_BINARY) &&
                (pNode->operation.binaryOp.rNode != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
            }
            else if ((UMS_SCP_TsIsBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                    (pNode->opType == UMS_SCP_UNARY) &&
                    (pNode->operation.unaryOp.expr != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle, UMS_SCP_TS_RIGHT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
            }
            else
            {
                pNode = UMS_SCP_TsPop(stackHandle);
                UMS_SCP_nodeFree(pNode);
            }
        }
        UMS_SCP_TsDelete(stackHandle);
    }
    else
    {
        UMS_LOG_ERROR(("Failed to create the stack handle !!"));
    }
}

#endif

char *UMS_SCP_strdup(const char *pString)
{
    return UMS_SCP_STRDUP(pString);
}


void *UMS_SCP_malloc(size_t size)
{
    return UMS_SCP_MEM_ALLOC(size);
}

void *UMS_SCP_realloc(void *ptr, size_t size)
{
    return UMS_SCP_MEM_REALLOC(ptr, size);
}

void UMS_SCP_free(void *ptr)
{
    /* It's standard practice for unix-like application software to
     * free NULL.  However this results in debug messages being
     * output, so check for NULL and avoid freeing in that case. */
    if (ptr != NULL)
    {
        UMS_SCP_MEM_FREE(ptr);
    }
}

void UMS_SCP_FreeNodes(struct UMS_SCP_Node *pRoot)
{
    UMS_SCP_FREE_NODES(pRoot);
}
