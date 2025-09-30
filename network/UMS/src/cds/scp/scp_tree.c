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
 * File :        scp_tree.c
 * Description : This file contains the UMS Search Criteria Parse Tree
 *               interfaces
 *
 */

#include <stdbool.h>
#include <stdlib.h>

#include "system_common.h"

#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums_scp.h"
#include "ums_scp_tree.h"
#include "ums_scp_tree_stack.h"
#include "ums_diag.h"
#include "ustring.h"
#include "scp_priv.h"

/** Uncomment the below line to print the Parse Tree */
/*  #define EXTRA_SCP_DEBUG */

/** Compares the fields of UMS_SCP_BASIC node:
 * op_type - type of expression
 * cds_op - operator of basic expression
 * client_prop_id - client property id of the property
 *
 * @param[in] pNode - node from the parse tree to be compared
 * @param[in] pTemplateNode - node from the template array
 *
 * @retval true if both nodes hold equal fields
 * @retval false if at least one of the fields does not match
 */
#define SCP_ARE_EQUAL_BASIC_OPS(pNode, pTemplateNode) \
        ((pNode->opType == pTemplateNode->opType) && \
        (pNode->operation.relOp.cds_op == \
        pTemplateNode->operation.relOp.cds_op) && \
        (pNode->operation.relOp.ums_prop_id == pTemplateNode->operation.relOp.ums_prop_id))

/******************
* Local Functions *
*******************/

/** Compares two single UMS_SCP_BASIC nodes.
 *
 *  @param[in] pNode - Pointer to a node which should be compared
 *  @param[in] pTemplateNode - Pointer to a predefined node
 *  @param[in] ignore_vals - flag indicates whether values should be compared
 *          besides properties and operators
 *
 *  @retval 0 if the nodes are equal
 *  @retval 1 if the nodes are different
 */
static int compareSingleNodes(const struct UMS_SCP_Node *pNode,
                              const struct UMS_SCP_Node *pTemplateNode,
                              bool ignore_vals)
{
    int result = 0;

    if (SCP_ARE_EQUAL_BASIC_OPS(pNode, pTemplateNode) == true)
    {
        if (ignore_vals == true)
        {
            result = 0;
        }
        else if (ustrcmp(pNode->operation.relOp.value,
                        pTemplateNode->operation.relOp.value) == 0)
        {
            result = 0;
        }
        else
        {
            result = 1;
        }
    }
    else
    {
        result = 1;
    }

    return result;
}

/** Compares a sub-tree with a template array
 * predefined by a plug-in, which fits one of supported filters.
 *
 * @param[in] pRoot - Pointer to the root of a sub-tree be compared
 * @param[in] pTemplate - Pointer to a predefined template array
 * @param[in] templateSize - size of the template array
 * @param ignore_vals - flag indicates whether values should be compared
 *          besides properties and operators
 *
 * @retval 0 if the sub-tree and the template are equal
 * @retval 1 if the sub-tree and the template are different
 */
static int compareSubtrees(struct UMS_SCP_Node *pRoot,
                           struct UMS_SCP_Node *pTemplate,
                           int templateSize,
                           bool ignore_vals)
{
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;
    struct UMS_SCP_Node *pTemplateNode;
    int popCounter = 0;
    int result = 0;

    UMS_DECLARE_FN();

    stackHandle = UMS_SCP_TsCreate();

    if (stackHandle != 0u)
    {
        pNode = pRoot;
        UMS_SCP_TsPush(stackHandle, pNode);

        while ((UMS_SCP_TsIsEmpty(stackHandle) == false) &&
               (popCounter < templateSize) &&
               (result == 0))
        {
            pNode = UMS_SCP_TsPop(stackHandle);
            pTemplateNode = &pTemplate[popCounter];

            if (pNode == NULL)
            {
                UMS_LOG_ERROR(("NULL node!"));
                break;
            }
            else if (pNode->opType == UMS_SCP_BASIC)
            {
                result = compareSingleNodes(pNode, pTemplateNode,
                                            ignore_vals);
            }
            else if (pNode->opType == UMS_SCP_BINARY)
            {
                if ((pNode->opType != pTemplateNode->opType) ||
                    (pNode->operation.binaryOp.cds_op !=
                     pTemplateNode->operation.binaryOp.cds_op))
                {
                    break;
                }

                if (pNode->operation.binaryOp.lNode != NULL)
                {
                    UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
                }

                if (pNode->operation.binaryOp.rNode != NULL)
                {
                    UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
                }
            }
            else if (pNode->opType == UMS_SCP_UNARY)
            {
                if ((pNode->opType != pTemplateNode->opType) ||
                    (pNode->operation.unaryOp.cds_op !=
                     pTemplateNode->operation.unaryOp.cds_op))
                {
                    break;
                }

                if (pNode->operation.unaryOp.expr != NULL)
                {
                    UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
                }

            }
            else
            {
                UMS_LOG_ERROR(("Unexpected node!"));
                break;
            }

            popCounter++;
        }

        /* Check whether all nodes of the template array
         * were visited. If not - the tree and the template are not equal.
         * Tree stack does not have to be empty, as in the case of flags' matching
         * template includes only two start nodes
         */
        if (popCounter < templateSize)
        {
            result = 1;
        }

        UMS_SCP_TsDelete(stackHandle);
    }
    else
    {
        UMS_LOG_ERROR(("failed to create the stack handle !!!"));
    }
    return result;
}

/* UMS_SCP_PARENS Parenthesis removal rules
 *
 *   Parenthesis are extra if the following conditions are true:
 * - current node is parenthesis (opType == UMS_SCP_UNARY)
 *   with the child binary AND operator (opType == UMS_SCP_BINARY && cds_op == UMS_SCP_AND)
 * - current node is parenthesis (opType == UMS_SCP_UNARY)
 *   with the child basic operation (opType == UMS_SCP_BASIC)
 * - current node is binary OR operator (opType == UMS_SCP_BINARY && cds_op == UMS_SCP_OR)
 *   having a child (one or both) parenthesis (opType == UMS_SCP_UNARY)
 *
 * Examples.
 * The following trees

  1a.  a1               2a.    a1          3a.    o
      / \                     /  \               / \
     b1  p                   b1  p              p1  p2
         |                       |              |   |
         a2                      b2             b1  b2
        / \
       b2  b3

  will have the following structure appropriately

  1b.  a1               2b.    a1          3b.    o
      / \                     /  \               / \
     b1  a2                   b1 b2             b1  b2
        / \
       b2 b3
 *
 * Where:
 * a1,a2 - and (high precedence)
 * o - or  (low precedence)
 * b - basic expression
 * b1,b2,b3 - basic expressions with different types of properties
 * p,p1,p2 - parenthesis
 *
 */
static struct UMS_SCP_Node *RemoveSingleExtraParenthesis(
                                                    struct UMS_SCP_Node *pNode)
{
    struct UMS_SCP_Node *pChildNode;

    UMS_LOG_FN_ENTRY();

    if (pNode != NULL)
    {
        if (pNode->opType == UMS_SCP_UNARY)
        {
            pChildNode = pNode->operation.unaryOp.expr;

            if ((pChildNode != NULL) &&
                (((pChildNode->opType == UMS_SCP_BINARY) &&
                  (pChildNode->operation.binaryOp.cds_op == UMS_SCP_OP_AND)) ||
                  (pChildNode->opType == UMS_SCP_BASIC)))
            {
                UMS_LOG_INFO(("Removing extra parenthesis"));
                UMS_SCP_nodeFree(pNode); /* Destroy parenthesis node */
                pNode = pChildNode;
            }
            else
            {
                UMS_LOG_INFO(("NULL child node or parenthesis should remain"));
            }
        }
        else if ((pNode->opType == UMS_SCP_BINARY) &&
                 (pNode->operation.binaryOp.cds_op == UMS_SCP_OP_OR))
        {
            pChildNode = pNode->operation.binaryOp.lNode;

            /* Check left child node */
            if ((pChildNode != NULL) &&
                (pChildNode->opType == UMS_SCP_UNARY))
            {
                UMS_LOG_INFO(("Removing extra parenthesis"));
                pNode->operation.binaryOp.lNode =
                                            pChildNode->operation.unaryOp.expr;

                UMS_SCP_nodeFree(pChildNode); /* Destroy parenthesis node */
            }
            else
            {
                UMS_LOG_INFO(("NULL child node or not parenthesis"));
            }

            /* Check right child node */
            pChildNode = pNode->operation.binaryOp.rNode;

            if ((pChildNode != NULL) &&
                (pChildNode->opType == UMS_SCP_UNARY))
            {
                UMS_LOG_INFO(("Removing extra parenthesis"));
                pNode->operation.binaryOp.rNode =
                                        pChildNode->operation.unaryOp.expr;

                UMS_SCP_nodeFree(pChildNode); /* Destroy parenthesis node */
            }
            else
            {
                UMS_LOG_INFO(("NULL child node or not parenthesis"));
            }
        }
        else
        {
            UMS_LOG_INFO(("The case does not require parenthesis removal."));
        }
    }
    else
    {
        UMS_LOG_ERROR(("NULL pointer passed!"));
    }

    return pNode;
}

/** Reorders the children of the binary node if it is needed.
 *
 * Example:
 * The following tree fragment
 * @verbatim
 *         a2
 *        /  \
 *       a3   \
 *      / \    \
 *     b3 b4   a4
 *            /  \
 *          ( )  b5
 *           |
 *           o1
 *          / \
 *         b6 b7
 * @endverbatim
 *
 * should look as
 *
 * @verbatim
 *         a2
 *        /  \
 *       a4   \
 *      / \    \
 *     a3  b5 ( )
 *    / \      |
 *   b3 b4     o1
 *            / \
 *           b6 b7
 * @endverbatim
 *  a2, a3, a4 - binary and nodes
 *  b2, b3, b4, b5, b6, b7 - basic nodes
 *  ( ) - parenthesis
 *
 * Rules for reordering node:
 * - Swap left and right nodes under pNode if left node is of basic type,
 *   but the right one is not
 * - Reorder nodes if the right child is the binary node of the same type
 *   as the parent.
 *
 * @param[in/out] pNode - binary node to reorder.
 */
static void leftInclineSubtree(struct UMS_SCP_Node *pNode)
{
    struct UMS_SCP_Node *lNode = pNode->operation.binaryOp.lNode;
    struct UMS_SCP_Node *rNode = pNode->operation.binaryOp.rNode;

    UMS_DECLARE_FN();

    UMS_LOG_INFO(("Node 0x%08x", pNode));

    if ((lNode != NULL) && (rNode != NULL))
    {
        /* Inclining in the next case is possible just
         * by swapping the nodes.
         */
        if ((lNode->opType == UMS_SCP_BASIC) &&
            (rNode->opType != UMS_SCP_BASIC))
        {
            struct UMS_SCP_Node *tempNode = rNode;
            UMS_LOG_INFO(("Swap nodes!"));
            pNode->operation.binaryOp.rNode = lNode;
            pNode->operation.binaryOp.lNode = tempNode;
        }
        /* Check that the subtree is homogeneous before reordering. */
        else if ((rNode->opType == UMS_SCP_BINARY) &&
                (pNode->operation.binaryOp.cds_op ==
                 rNode->operation.binaryOp.cds_op))
        {
            UMS_LOG_INFO(("Reorder subtree."));
            pNode->operation.binaryOp.rNode = rNode->operation.binaryOp.lNode;
            rNode->operation.binaryOp.lNode = pNode->operation.binaryOp.lNode;
            pNode->operation.binaryOp.lNode = rNode;
        }
        else
        {
            UMS_LOG_INFO(("No change is needed."));
        }
    }
}

/** Left inclines nodes in a parse tree so that left child of binary node
 * will point on the binary node when it does not break the meaning
 * of original query. It means that the action will reorder the nodes of
 * the same type (AND/OR). The tree is sorted from bottom to top,
 * therefore post-order tree navigation algorithm is used.
 *
 * @param[in] pTree - parse tree to incline.
 *
 * @retval #UMS_SCP_STATUS_OK - If successfully inclinded the tree.
 * @retval #UMS_SCP_STATUS_FAILED - If failed to incline the tree.
 */
static SYSTEM_STATUS leftInclineNodes(const struct UMS_SCP_Tree *pTree)
{
    SYSTEM_STATUS status = UMS_SCP_STATUS_OK;
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;

    UMS_DECLARE_FN();

    stackHandle = UMS_SCP_TsCreate();

    if (stackHandle != 0u)
    {
        pNode = pTree->pNode;

        if (pNode != NULL)
        {
            UMS_SCP_TsPush(stackHandle, pNode);
        }

        while (!UMS_SCP_TsIsEmpty(stackHandle))
        {
            pNode = UMS_SCP_TsPeek(stackHandle);
            if ((UMS_SCP_TsIsBranchVisited(stackHandle,
                                           UMS_SCP_TS_LEFT_BRANCH) == false) &&
                (pNode->opType == UMS_SCP_BINARY) &&
                (pNode->operation.binaryOp.lNode != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle,
                                           UMS_SCP_TS_LEFT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
            }
            else if ((UMS_SCP_TsIsBranchVisited(stackHandle,
                                          UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                    (pNode->opType == UMS_SCP_BINARY) &&
                    (pNode->operation.binaryOp.rNode != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle,
                                           UMS_SCP_TS_RIGHT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
            }
            else if ((UMS_SCP_TsIsBranchVisited(stackHandle,
                                         UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                    (pNode->opType == UMS_SCP_UNARY) &&
                    (pNode->operation.unaryOp.expr != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle,
                                           UMS_SCP_TS_RIGHT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
            }
            else
            {
                pNode = UMS_SCP_TsPop(stackHandle);

                if (pNode->opType == UMS_SCP_BINARY)
                {
                    leftInclineSubtree(pNode);
                }
            }
        }

        UMS_SCP_TsDelete(stackHandle);
    }
    else
    {
        UMS_LOG_ERROR(("failed to create the stack handle"));
        status = UMS_SCP_STATUS_FAILED;
    }

    return status;
}

/** Sorts nodes of the binary subtree (the root is a binary node).
 * It is assumed that the tree is left inclined structure as much as possible.
 *
 * Example:
 *      a1
 *     / \
 *    a2 b3
 *   / \
 *  b1 b2
 *
 *  a1, a2 - binary nodes
 *  b1, b2, b3 - basic nodes
 *
 * The function checks whether right child of the root node greater than
 * the left one. If it is true, the function swaps two nodes.
 * Otherwise, though the right child is not greater than the left branch,
 * it is still possible that it is greater than one of the nodes under
 * the left child. As the bottom levels are already sorted, the right child
 * of the root is compared with the right nodes on the bottom levels.
 * If needed, the right child of the root node will be moved down
 * sorting the subtree.
 *
 * Rules for moving node:
 * - Moving node up/down is allowed only if both nodes are binary nodes
 * - Both current and target parent nodes are of the same type
 *  (both are AND/OR nodes). Therefore, if different type of node is found
 *  on navigation, the action will be stopped.
 *
 * @param[in] pRoot - root node of the subtree.
 *
 * @param[in] compare - compare function handler.
 *
 * @retval #UMS_SCP_STATUS_OK - If successfully carried out the sort operation
 * @retval #UMS_SCP_STATUS_FAILED - If failed to sort the tree.
 */
static SYSTEM_STATUS sortSubtreeNodes(struct UMS_SCP_Node *pRoot,
                                      UMS_SCP_CompareFn compareCb)
{
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;
    SYSTEM_STATUS status = UMS_SCP_STATUS_OK;

    UMS_DECLARE_FN();

    stackHandle = UMS_SCP_TsCreate();

    if(stackHandle != 0u)
    {
        pNode = pRoot;

        if (pNode != NULL)
        {
            UMS_SCP_TsPush(stackHandle, pNode);
        }

        while (!UMS_SCP_TsIsEmpty(stackHandle))
        {
            pNode = UMS_SCP_TsPop(stackHandle);

            if (pNode->opType == UMS_SCP_BINARY)
            {
                struct UMS_SCP_Node *lNode = pNode->operation.binaryOp.lNode;
                struct UMS_SCP_Node *rNode = pNode->operation.binaryOp.rNode;

                if ((lNode != NULL) && (rNode != NULL))
                {
                    /* Check whether the right node should be moved down.
                     * Mandatory condition: current and target parents
                     * are homogeneous. */
                    if ((lNode->opType == UMS_SCP_BINARY) &&
                        (pNode->operation.binaryOp.cds_op ==
                        lNode->operation.binaryOp.cds_op))
                    {
                        if (compareCb(pNode->operation.binaryOp.rNode,
                                lNode->operation.binaryOp.rNode) > 0)
                        {
                            struct UMS_SCP_Node *tempNode =
                                                pNode->operation.binaryOp.rNode;
                            UMS_LOG_INFO(("Swap nodes!"));
                            pNode->operation.binaryOp.rNode =
                                                    lNode->operation.binaryOp.rNode;
                            lNode->operation.binaryOp.rNode = tempNode;

                            /* Continue checking the moved node
                             * on its sort position */
                            UMS_SCP_TsPush(stackHandle,
                                        pNode->operation.binaryOp.lNode);
                        }
                        else
                        {
                            UMS_LOG_INFO(("Swapping is not required." \
                                          "Stop sorting!"));
                            break;
                        }
                    }
                    /* Swap nodes if the right leaf is greater than the left one.
                     */
                    else if (compareCb(rNode, lNode) > 0)
                    {
                        struct UMS_SCP_Node *tempNode = rNode;
                        UMS_LOG_INFO(("Swap nodes!"));
                        pNode->operation.binaryOp.rNode = lNode;
                        pNode->operation.binaryOp.lNode = tempNode;
                    }

                    else
                    {
                        UMS_LOG_INFO(("Swapping is not required." \
                                      "Stop sorting!"));
                        break;
                    }
                }
                else
                {
                    UMS_LOG_ERROR(("Null pointer!"));
                    break;
                }

            }
            else
            {
                UMS_LOG_INFO(("Sorting is valid only on binary nodes." \
                              "Stop sorting!"));
                break;
            }
        }

        UMS_SCP_TsDelete(stackHandle);
    }
    else
    {
        status = UMS_SCP_STATUS_FAILED;
        UMS_LOG_ERROR(("failed to create the stack handle"));
    }
    return status;
}

/** Sorts the nodes in a parse tree so that properties and operators
 * appear in a standard order. This allows comparison to be made on
 * tree structure to match templates.
 * The tree is sorted from bottom to top,
 * therefore post-order tree navigation algorithm is used.
 *
 * @param[in] pTree - parse tree to sort.
 *
 * @param[in] compareCb - compare function handler.
 *
 *
 * @retval #UMS_SCP_STATUS_OK - If successfully carried out the sort operation
 * @retval #UMS_SCP_STATUS_FAILED - If failed to sort the tree nodes.
 */
static SYSTEM_STATUS sortNodes(const struct UMS_SCP_Tree *pTree,
                               UMS_SCP_CompareFn compareCb)
{
    SYSTEM_STATUS status = UMS_SCP_STATUS_OK;
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;
    UMS_DECLARE_FN();

    stackHandle = UMS_SCP_TsCreate();

    if (stackHandle != 0u)
    {
        pNode = pTree->pNode;

        if (pNode != NULL)
        {
            UMS_SCP_TsPush(stackHandle, pNode);
        }

        while (!UMS_SCP_TsIsEmpty(stackHandle))
        {
            pNode = UMS_SCP_TsPeek(stackHandle);
            if ((UMS_SCP_TsIsBranchVisited(stackHandle,
                                           UMS_SCP_TS_LEFT_BRANCH) == false) &&
                (pNode->opType == UMS_SCP_BINARY) &&
                (pNode->operation.binaryOp.lNode != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle,
                                          UMS_SCP_TS_LEFT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
            }
            else if ((UMS_SCP_TsIsBranchVisited(stackHandle,
                                          UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                    (pNode->opType == UMS_SCP_BINARY) &&
                    (pNode->operation.binaryOp.rNode != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle,
                                           UMS_SCP_TS_RIGHT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
            }
            else if ((UMS_SCP_TsIsBranchVisited(stackHandle,
                                          UMS_SCP_TS_RIGHT_BRANCH) == false) &&
                    (pNode->opType == UMS_SCP_UNARY) &&
                    (pNode->operation.unaryOp.expr != NULL))
            {
                UMS_SCP_TsSetBranchVisited(stackHandle,
                                           UMS_SCP_TS_RIGHT_BRANCH, true);
                UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
            }
            else
            {
                pNode = UMS_SCP_TsPop(stackHandle);

                /* Sorting is possible only on subtrees */
                if (pNode->opType == UMS_SCP_BINARY)
                {
                    status = sortSubtreeNodes(pNode, compareCb);
                }
            }
        }
        UMS_SCP_TsDelete(stackHandle);
    }
    else
    {
        status = UMS_SCP_STATUS_FAILED;
        UMS_LOG_ERROR(("failed to create the stack handle"));
    }

    return status;
}

#ifdef EXTRA_SCP_DEBUG
static void printTree(const struct UMS_SCP_Tree *pTree)
{
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;

    UMS_DECLARE_FN();

    stackHandle = UMS_SCP_TsCreate();

    if (stackHandle != 0u)
    {
        pNode = pTree->pNode;

        if (pNode != NULL)
        {
            UMS_SCP_TsPush(stackHandle, pNode);
        }

        while (!UMS_SCP_TsIsEmpty(stackHandle))
        {
            pNode = UMS_SCP_TsPop(stackHandle);

            if (pNode->opType == UMS_SCP_BINARY)
            {
                UMS_LOG_INFO(("UMS_SCP_BINARY node:[0x%08x],"
                              "left child node[0x%08x], operator[%d]"
                              "right child node[0x%08x]\n",
                              pNode, pNode->operation.binaryOp.lNode,
                              pNode->operation.binaryOp.cds_op,
                              pNode->operation.binaryOp.rNode));

                if (pNode->operation.binaryOp.lNode != NULL)
                {
                    UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
                }

                if (pNode->operation.binaryOp.rNode != NULL)
                {
                    UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
                }
            }
            else if (pNode->opType == UMS_SCP_UNARY)
            {
                UMS_LOG_INFO(("UMS_SCP_UNARY node:[0x%08x],"
                              "child node[0x%08x]\n",
                              pNode, pNode->operation.unaryOp.expr));
                if (pNode->operation.unaryOp.expr != NULL)
                {
                    UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
                }
            }
            else
            {
                struct UMS_SCP_BasicTerm *pBasicNode = &pNode->operation.relOp;
                UMS_LOG_INFO(("UMS_SCP_BASIC node:[0x%08x],"
                              "op[%d], value[%s]\n",
                              pNode, pBasicNode->cds_op,
                              pBasicNode->value));
            }

        }

        UMS_SCP_TsDelete(stackHandle);
    }
    else
    {
        UMS_LOG_ERROR(("failed to create the stack handle"));
    }
}
#endif /* EXTRA_SCP_DEBUG */

/********************
* Exported Functions *
*********************/

SYSTEM_STATUS UMS_SCP_Compare(struct UMS_SCP_Node *pRoot,
                              struct UMS_SCP_Node *pTemplate,
                              int templateSize,
                              bool ignore_vals,
                              bool *result)
{
    SYSTEM_STATUS status = UMS_SCP_STATUS_OK;
    int res;

    UMS_DECLARE_FN();

    if ((NULL == pRoot) || (NULL == pTemplate) || (NULL == result))
    {
        status = UMS_SCP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if ((pRoot->opType == UMS_SCP_BASIC) && (templateSize == 1))
        {
            res = compareSingleNodes(pRoot, pTemplate, ignore_vals);

        }
        else
        {
            res = compareSubtrees(pRoot, pTemplate,
                                  templateSize, ignore_vals);
        }
        UMS_LOG_INFO(("result of comparing is [%d]", res));

        *result = ((res == 0) ? true : false);
    }

    return status;
}

/* Removes all extra parenthesis according to the rules described above
 *
 * @param[in,out] : pTree - The parse tree for which the parenthesis removal rule is
 *                       applied on.
 *
 */

SYSTEM_STATUS UMS_SCP_RemoveAllExtraParenthesis(struct UMS_SCP_Tree *pTree)
{
    UMS_SCP_TsHandle stackHandle = 0u;
    struct UMS_SCP_Node *pNode;
    SYSTEM_STATUS status = UMS_SCP_STATUS_OK;

    UMS_LOG_FN_ENTRY();

    if (NULL == pTree)
    {
        status = UMS_SCP_STATUS_INVALID_PARAMETER;
    }
    else
    {
        stackHandle = UMS_SCP_TsCreate();

        if (stackHandle != 0u)
        {
            pTree->pNode = RemoveSingleExtraParenthesis(pTree->pNode);
            pNode = pTree->pNode;

            if (pNode != NULL)
            {
                UMS_SCP_TsPush(stackHandle, pNode);
            }

            while (!UMS_SCP_TsIsEmpty(stackHandle))
            {
                pNode = UMS_SCP_TsPop(stackHandle);

                if (pNode->opType == UMS_SCP_BINARY)
                {
                    if (pNode->operation.binaryOp.lNode != NULL)
                    {
                        pNode->operation.binaryOp.lNode =
                                        RemoveSingleExtraParenthesis(
                                            pNode->operation.binaryOp.lNode);

                        UMS_SCP_TsPush(stackHandle,
                                       pNode->operation.binaryOp.lNode);
                    }

                    if (pNode->operation.binaryOp.rNode != NULL)
                    {
                        pNode->operation.binaryOp.rNode =
                                            RemoveSingleExtraParenthesis(
                                               pNode->operation.binaryOp.rNode);

                        UMS_SCP_TsPush(stackHandle,
                                       pNode->operation.binaryOp.rNode);
                    }
                }
                else if (pNode->opType == UMS_SCP_UNARY)
                {
                    if (pNode->operation.unaryOp.expr != NULL)
                    {
                        pNode->operation.unaryOp.expr =
                                            RemoveSingleExtraParenthesis(
                                                pNode->operation.unaryOp.expr);

                        UMS_SCP_TsPush(stackHandle,
                                       pNode->operation.unaryOp.expr);
                    }
                }
                else
                {
                    UMS_LOG_INFO(("UMS_SCP_BASIC node:[%d]\n", pNode->opType));
                }
            }

            UMS_SCP_TsDelete(stackHandle);
        }
        else
        {
            UMS_LOG_ERROR(("Failed to create the stack handle !!"));
            status = UMS_SCP_STATUS_FAILED;
        }
    }
    return status;
}

SYSTEM_STATUS UMS_SCP_LeftIncline(const struct UMS_SCP_Tree *pTree)
{
    SYSTEM_STATUS status;

    if (pTree != NULL)
    {
        status = leftInclineNodes(pTree);
    }
    else
    {
        status = UMS_SCP_STATUS_INVALID_PARAMETER;
    }

/* Define EXTRA_SCP_DEBUG to see the log of the function */
#ifdef EXTRA_SCP_DEBUG
    printTree(pTree);
#endif /* EXTRA_SCP_DEBUG */

    return status;
}


SYSTEM_STATUS UMS_SCP_SortNodes(const struct UMS_SCP_Tree *pTree,
                                UMS_SCP_CompareFn compareCb)
{
    SYSTEM_STATUS status;

    if ((pTree != NULL) && (compareCb != NULL))
    {
        status = sortNodes(pTree, compareCb);
    }
    else
    {
        status = UMS_SCP_STATUS_INVALID_PARAMETER;
    }

/* Define EXTRA_SCP_DEBUG to see the log of the function */
#ifdef EXTRA_SCP_DEBUG
    printTree(pTree);
#endif /* EXTRA_SCP_DEBUG */

    return status;
}

