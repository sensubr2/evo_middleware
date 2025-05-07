/**
 * @verbatim
 *
 * Copyright (c) NDS Limited 2005-2008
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
 * @brief   Thread wrapper API    
 */

#ifndef _SYSTEMUTIL_RBTREE_PRIVATE_H_
#define _SYSTEMUTIL_RBTREE_PRIVATE_H_

#ifndef MH_CORE_4_0_TTXT
#include <pthread.h>
#include <sched.h>
#include <limits.h>
#include <semaphore.h>
#include <time.h>
#endif

#include "systemutil_common.h"
#include "system_common.h"
#include "systemutil_ctx.h"

#ifdef __cplusplus
extern  "C"
{
#endif

/*****************************************************************************/
/*** D E F I N E S (private) *************************************************/
/*****************************************************************************/

#define _SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_NodeTag
#define _SYSTEMUTIL_RBTREE_Tree_t SYSTEMUTIL_RBTREE_TreeTag

/*****************************************************************************/
/*** T Y P E D E F S *********************************************************/
/*****************************************************************************/

typedef enum
{
    TREENODE_RED,
    TREENODE_BLACK
} SYSTEMUTIL_RBTREE_NodeColor_t;

/******************************************************************************/

/**
 * @struct _SYSTEMUTIL_RBTREE_Node_t
 */
struct _SYSTEMUTIL_RBTREE_Node_t
{
    uint32_t magic;
    struct _SYSTEMUTIL_RBTREE_Node_t *ptNodeLeft;
    struct _SYSTEMUTIL_RBTREE_Node_t *ptNodeRight;
    struct _SYSTEMUTIL_RBTREE_Node_t *ptNodeParent;
    SYSTEMUTIL_CTX_Context ptContext;
    SYSTEMUTIL_RBTREE_NodeColor_t eNodeColor;
    const void *kpvNodeKey;
    void   *pvNodeData;
};

#ifdef __cplusplus
};
#endif

#endif         /* _SYSTEMUTIL_RBTREE_PRIVATE_H_ */
