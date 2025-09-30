/*
 * Copyright (c) NDS Limited 2010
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

#ifndef UMS_SCP_TREE_STACK_H
#define UMS_SCP_TREE_STACK_H

#include <stdbool.h>
#include <stdint.h>

#include "ums_scp_tree.h"


/** @defgroup UMS_SCP_TREE_STACK Stack for navigating a parse tree iteratively
 * @ingroup UMS_SCP
 *
 * This interface provides the implementation of a stack that can be used to
 * navigate through a parse tree iteratively, thus avoiding recursion which is
 * not recommended for CMC components.
 *
 * An example of an algorithm to navigate a parse tree follows.
 *
 *@code

 // Create new tree to track navigation
stackHandle = UMS_SCP_TsCreate();

// Get the root node
pNode = pTree->pNode;

// Push the root node onto the stack as our starting point
UMS_SCP_TsPush(stackHandle, pNode);

while (!UMS_SCP_TsIsEmpty(stackHandle))
{
    pNode = UMS_SCP_TsPop(stackHandle);

    // If the current node is a binary operator then it may have two
    // child subtrees then we need to visit. So push both child nodes
    // onto the stack. As the left node is pushed first we'll descend
    // down the left subtree first.

    if (pNode->opType == UMS_SCP_BINARY)
    {
        UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.lNode);
        UMS_SCP_TsPush(stackHandle, pNode->operation.binaryOp.rNode);
    }

    // If the current node is an unary operator then just push the
    // child onto the stack.

    else if (pNode->opType == UMS_SCP_UNARY)
    {
         UMS_SCP_TsPush(stackHandle, pNode->operation.unaryOp.expr);
    }
    else
    {
        // This is a leaf node so we've reached the end of a subtree.
        // Perform check on leaf etc. As we've not pushed anything onto
        // the stack, we'll start to pop off nodes which means we'll
        // start going back up this subtree.
        //
    }
}
UMS_SCP_TsDelete(stackHandle);

@endcode
 */

#ifdef __cplusplus
extern "C" {
#endif

/** @addtogroup UMS_SCP_TREE_STACK
 * @{
 */

/* forward declarations */
struct UMS_SCP_Node;

/** @brief Parse tree handle. */
typedef uint32_t UMS_SCP_TsHandle;

#define UMS_SCP_TS_LEFT_BRANCH 0
#define UMS_SCP_TS_RIGHT_BRANCH 1

/** @brief Creates new instance of a tree stack.
 *  @return Handle of the stack instance.
 *  @retval 0 if stack was not created.
 *
 * Returned tree stack should be destroyed by calling UMS_SCP_TsDelete().
 *
 */
UMS_SCP_TsHandle UMS_SCP_TsCreate(void);

/** @brief Deletes an instance of the stack previously created by UMS_SCP_TsCreate.
 *  @param[in] handle - Handle of the stack instance.
 *
 *  If the stack is not empty, it empties the stack first.
 */
void UMS_SCP_TsDelete(UMS_SCP_TsHandle handle);

/** @ brief Check whether a stack is empty.
 *  @param[in] handle - Handle of the stack instance.
 *  @return \p true if the stack is empty else \p false
 */
bool UMS_SCP_TsIsEmpty(UMS_SCP_TsHandle handle);

/** @brief Checks whether the specific branch of the top stack node has already been visited.
 *  @param[in] handle - Handle of the stack instance.
 *  @param[in] branch - which branch to check. Could be
 *  \p UMS_SCP_TS_LEFT_BRANCH or \p UMS_SCP_TS_RIGHT_BRANCH.
 *  @return \p true if visited else \p false
 */
bool UMS_SCP_TsIsBranchVisited(UMS_SCP_TsHandle handle, int branch);

/** @brief Set visited flag for specific branch of the top of stack node.
 *  @param[in] handle - Handle of the stack instance.
 *  @param[in] branch - defines which flag to set.
 *  Could be \p UMS_SCP_TS_LEFT_BRANCH or \p UMS_SCP_TS_RIGHT_BRANCH.
 *  @param[in] is_visited - value of the flag.
 * Could be \p true or \p false.
 */
void UMS_SCP_TsSetBranchVisited(UMS_SCP_TsHandle handle, int branch, bool is_visited);

/** @brief Pushes a tree node on to the stack.
 *  @param[in] handle - Handle of the stack instance.
 *  @param[in] node - Pointer to the node.
 */
void UMS_SCP_TsPush(UMS_SCP_TsHandle handle, struct UMS_SCP_Node *node);

/** @brief Pops a tree node from the stack.
 *  @param[in] handle - Handle of the stack instance.
 *  @return Pointer to the node or NULL if the stack is empty.
 */
struct UMS_SCP_Node *UMS_SCP_TsPop(UMS_SCP_TsHandle handle);

/** @brief Peeks a tree node without removing it from the stack.
 *  @param[in] handle - Handle of the stack instance.
 *  @return Pointer to the node.
 */
struct UMS_SCP_Node *UMS_SCP_TsPeek(UMS_SCP_TsHandle handle);

/** @} */

#ifdef __cplusplus
};
#endif

#endif /* UMS_SCP_TREE_STACK_H */
