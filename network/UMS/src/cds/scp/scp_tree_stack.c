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
 *
 * File :        scp_tree_stack.c
 * Description : This file contains the UMS SCP Tree Stack navigation interfaces
 *
 */

#include <stddef.h>
#include <stdbool.h>

#include "ums_common_priv.h"
#include "ums_scp_tree_stack.h"
#include "ums_diag.h"
#include "scp_util.h"

struct scp_ts_entry
{
    struct scp_ts_entry *next;
    struct UMS_SCP_Node *node;
    bool lvisited;
    bool rvisited;
};

struct scp_ts
{
    struct scp_ts_entry *head;
};

UMS_SCP_TsHandle UMS_SCP_TsCreate(void)
{
    struct scp_ts *tree_stack = UMS_SCP_malloc(sizeof(*tree_stack));

    UMS_DECLARE_FN();

    if (tree_stack != NULL)
    {
        tree_stack->head = NULL;
    }
    else
    {
        UMS_LOG_ERROR(("Memory allocation failed for tree stack "));
    }

    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    return (UMS_SCP_TsHandle)tree_stack;
}

void UMS_SCP_TsDelete(UMS_SCP_TsHandle handle)
{
    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    struct scp_ts *tree_stack = (struct scp_ts *)handle;
    struct scp_ts_entry *pStackEntry;
    int numOfNodes = 0;

    UMS_DECLARE_FN();

    if (tree_stack == NULL)
    {
        UMS_LOG_ERROR(("Stack is not initialized!"));
    }
    else
    {
        pStackEntry = tree_stack->head;

        /* If stack is not empty, destroy all entries first */
        while (pStackEntry != NULL)
        {
            tree_stack->head = pStackEntry->next;
            UMS_SCP_free(pStackEntry);
            pStackEntry = tree_stack->head;
            numOfNodes++;
        }

        if (numOfNodes > 0)
        {
            UMS_LOG_INFO(("Stack was not empty. [%d] nodes have been released",
                          numOfNodes));
        }

        /* Destroy stack */
        UMS_SCP_free(tree_stack);
    }
}

bool UMS_SCP_TsIsEmpty(UMS_SCP_TsHandle handle)
{
    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    struct scp_ts *tree_stack = (struct scp_ts *)handle;
    bool isEmpty = (tree_stack != NULL) && (tree_stack->head == NULL);
    return isEmpty;
}

bool UMS_SCP_TsIsBranchVisited(UMS_SCP_TsHandle handle, int branch)
{
    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    struct scp_ts *tree_stack = (struct scp_ts *)handle;
    bool isVisited;

    if ((tree_stack == NULL) || (tree_stack->head == NULL))
    {
        isVisited = false;
    }
    else if (branch == UMS_SCP_TS_LEFT_BRANCH)
    {
        isVisited = tree_stack->head->lvisited;
    }
    else
    {
        isVisited = tree_stack->head->rvisited;
    }

    return isVisited;
}

void UMS_SCP_TsSetBranchVisited(UMS_SCP_TsHandle handle, int branch,
                                bool is_visited)
{
    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    struct scp_ts *tree_stack = (struct scp_ts *)handle;

    UMS_DECLARE_FN();

    if ((tree_stack == NULL) || (tree_stack->head == NULL))
    {
        UMS_LOG_INFO(("Stack is empty\n"));
    }
    else if (branch == UMS_SCP_TS_LEFT_BRANCH)
    {
        tree_stack->head->lvisited = is_visited;
    }
    else
    {
        tree_stack->head->rvisited = is_visited;
    }
}

void UMS_SCP_TsPush(UMS_SCP_TsHandle handle, struct UMS_SCP_Node *node)
{
    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    struct scp_ts *tree_stack = (struct scp_ts *)handle;

    UMS_DECLARE_FN();

    if (tree_stack != NULL)
    {
        struct scp_ts_entry *pNewEntry;

        pNewEntry = UMS_SCP_malloc(sizeof(*pNewEntry));

        if (pNewEntry != NULL)
        {
            pNewEntry->node = node;
            pNewEntry->lvisited = false;
            pNewEntry->rvisited = false;
            UMS_LOG_INFO(("Node[0x%x], opType[%d]\n", node, node->opType));
            pNewEntry->next = tree_stack->head;
            tree_stack->head = pNewEntry;
        }
    }
}

struct UMS_SCP_Node *UMS_SCP_TsPop(UMS_SCP_TsHandle handle)
{
    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    struct scp_ts *tree_stack = (struct scp_ts *)handle;
    struct scp_ts_entry *pCurrentEntry = NULL;
    struct UMS_SCP_Node *pCurrentNode = NULL;

    UMS_DECLARE_FN();

    if ((tree_stack != NULL) && (tree_stack->head != NULL))
    {
        pCurrentEntry = tree_stack->head;
        tree_stack->head = tree_stack->head->next;
    }

    if (pCurrentEntry != NULL)
    {
        pCurrentNode = pCurrentEntry->node;
        UMS_LOG_INFO(("pCurrentNode[0x%x], opType[%d]\n",
                       pCurrentNode, pCurrentNode->opType));
        UMS_SCP_free(pCurrentEntry);
    }

    return pCurrentNode;
}

struct UMS_SCP_Node *UMS_SCP_TsPeek(UMS_SCP_TsHandle handle)
{
    ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
    struct scp_ts *tree_stack = (struct scp_ts *)handle;
    struct UMS_SCP_Node *pNode;

    if ((tree_stack != NULL) && (tree_stack->head != NULL))
    {
        pNode = tree_stack->head->node;
    }
    else
    {
        pNode = NULL;
    }
    return pNode;
}
