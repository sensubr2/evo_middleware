/**
 * @file	systemutil_rbtree.c
 * 
 * @verbatim
 *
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
 * 
 * @endverbatim
 *
 * @project		$project $
 * @component		$component $
 * @interface		$filename$
 * @identifier		$id   $
 * @creation		$date $
 * @author		$author $
 * @version		$revision $
 * @modification	$author:$$date:$$modtime:$
 *
 * @brief	A red-black tree implementation
 */

/*
 * Copyright (C) 1997 Kaz Kylheku <kaz@ashi.footprints.net>
 *
 * The original work has been modified.
 *
 */

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include "fusion2core.h"

#ifndef MH_CORE_4_0_TTXT
#include <stdlib.h>
#include <stddef.h>
#include <pthread.h>
#include <assert.h>
#include "systemutil_thread.h"
#endif

#include "systemutil_rbtree.h"
#include "systemutil_err_private.h"
#include "systemutil_ctx_private.h"
#include "systemutil_cmn_private.h"

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

E_DEF_MODULE("systemutil_rbtree.c");

/******************************************************************************/
/*** T Y P E D E F S **********************************************************/
/******************************************************************************/

struct _SYSTEMUTIL_RBTREE_Tree_t
{
    uint32_t magic;
    struct _SYSTEMUTIL_RBTREE_Node_t tNodeNil;
    SYSTEMUTIL_RBTREE_Count_t ulNodeCount;
    SYSTEMUTIL_RBTREE_Count_t ulNodeMaxCount;
    SYSTEMUTIL_RBTREE_NodeCompareFunc_t pfNodeCompareFunc;
    SYSTEMUTIL_CTX_Context ptContext;
    SYSTEMUTIL_THR_Mutex_t oTreeMutex;
    bool    bIsTreeMutexLocked;
    bool    bAllowDupes;
};

/******************************************************************************/

struct _SYSTEMUTIL_RBTREE_Load_t
{
    struct _SYSTEMUTIL_RBTREE_Tree_t *ptTree;
    struct _SYSTEMUTIL_RBTREE_Node_t tNodeNil;
};

typedef struct _SYSTEMUTIL_RBTREE_Load_t *SYSTEMUTIL_RBTREE_Load_t;

/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

/*
 * These macros provide short convenient names for structure members,
 * which are embellished with tree_ prefixes so that they are
 * properly confined to the documented namespace. It's legal for a 
 * program which uses tree to define, for instance, a macro called ``parent''.
 * Such a macro would interfere with the SYSTEMUTIL_RBTREE_Node_t struct definition.
 * In general, highly portable and reusable C modules which expose their
 * structures need to confine structure member names to well-defined spaces.
 * The resulting identifiers aren't necessarily convenient to use, nor
 * readable, in the implementation, however!
 */

#define left ptNodeLeft
#define right ptNodeRight
#define parent ptNodeParent
#define color eNodeColor
#define key kpvNodeKey
#define data pvNodeData

#define nilnode tNodeNil
#define nodecount ulNodeCount
#define maxcount ulNodeMaxCount
#define compare pfNodeCompareFunc
#define dupes bAllowDupes
#define ctx ptContext

#define treeptr ptTree

#define mtx oTreeMutex
#define islocked bIsTreeMutexLocked

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/

#define TREE_MAGIC	           (0xD00A72EEU)

#define TREENODE_MAGIC_INVALID (0x704f6955U)
#define TREENODE_MAGIC_STATIC  (0x6d4c6b4aU)
#define TREENODE_MAGIC_DYNAMIC (0x6e427643U)

#define IS_TREENODE_STATIC(node) ((node)->magic == TREENODE_MAGIC_STATIC)
#define IS_TREENODE_DYNAMIC(node) ((node)->magic == TREENODE_MAGIC_DYNAMIC)
#define IS_TREENODE(node) (IS_TREENODE_DYNAMIC(node) || IS_TREENODE_STATIC(node))

#define __PROTECTED__           /* Declare function using locks */
#define __UNPROTECTED__         /* Declare function not using locks */

/******************************************************************************/

#define SYSTEMUTIL_RBTREE_P_Root(D)			((D)->nilnode.left)
#define SYSTEMUTIL_RBTREE_P_Nil(D)			(&(D)->nilnode)

#define SYSTEMUTIL_RBTREE_DEPTH_MAX 			(64)

#define SYSTEMUTIL_RBTREE_P_MutexInit(T, mutexattr,ctx)	do {		\
    if ((T) != NULL)							\
    {									\
        SYSTEMUTIL_THR_MutexInit(&((SYSTEMUTIL_RBTREE_Tree_t ) (T))->mtx, (mutexattr),ctx); \
    }									\
}									\
while (0)

#define SYSTEMUTIL_RBTREE_P_MutexLock(T,L)    SYSTEMUTIL_CMN_P_LockAndSet(&((SYSTEMUTIL_RBTREE_Tree_t ) (T))->mtx,(L))
#define SYSTEMUTIL_RBTREE_P_MutexUnlock(T,L)	SYSTEMUTIL_CMN_P_UnlockIfSet(&((SYSTEMUTIL_RBTREE_Tree_t ) (T))->mtx,(L))

#define SYSTEMUTIL_RBTREE_P_MutexDestroy(T)		do {		\
    if((T) != NULL && (T)->magic == TREE_MAGIC)							\
      {									\
	SYSTEMUTIL_THR_MutexDestroy(&((SYSTEMUTIL_RBTREE_Tree_t ) (T))->mtx); \
      }									\
  } while(0)




/******************************************************************************/
/*** V A R I A B L E S ********************************************************/
/******************************************************************************/

static SYSTEMUTIL_THR_Mutex_t goInitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static uint32_t guiInitCounter = 0;

/******************************************************************************/
/*** I M P L E M E N T A T I O N (private methods) ****************************/
/******************************************************************************/

__UNPROTECTED__ static int32_t SYSTEMUTIL_RBTREE_P_RotateLeft(SYSTEMUTIL_RBTREE_Node_t);
__UNPROTECTED__ static int32_t SYSTEMUTIL_RBTREE_P_RotateRight(SYSTEMUTIL_RBTREE_Node_t);
__UNPROTECTED__ static bool SYSTEMUTIL_RBTREE_P_Verify(SYSTEMUTIL_RBTREE_Tree_t);
__UNPROTECTED__ static bool SYSTEMUTIL_RBTREE_P_VerifyBinaryTree(SYSTEMUTIL_RBTREE_Tree_t);
__UNPROTECTED__ static uint32_t SYSTEMUTIL_RBTREE_P_VerifyRedBlackTree(SYSTEMUTIL_RBTREE_Node_t,
                                                                       SYSTEMUTIL_RBTREE_Node_t);
__UNPROTECTED__ static SYSTEMUTIL_RBTREE_Count_t
SYSTEMUTIL_RBTREE_P_VerifyNodeCount(SYSTEMUTIL_RBTREE_Node_t, SYSTEMUTIL_RBTREE_Node_t);
__UNPROTECTED__ static bool SYSTEMUTIL_RBTREE_P_VerifyHasNode(SYSTEMUTIL_RBTREE_Node_t,
                                                              SYSTEMUTIL_RBTREE_Node_t,
                                                              SYSTEMUTIL_RBTREE_Node_t);
__UNPROTECTED__ static void SYSTEMUTIL_RBTREE_P_Init(SYSTEMUTIL_RBTREE_Tree_t,
                                                     SYSTEMUTIL_CTX_Context ,
                                                     SYSTEMUTIL_RBTREE_Count_t,
                                                     SYSTEMUTIL_RBTREE_NodeCompareFunc_t);
__UNPROTECTED__ static void SYSTEMUTIL_RBTREE_P_TreeClear(SYSTEMUTIL_RBTREE_Tree_t);
__UNPROTECTED__ static SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_P_First(SYSTEMUTIL_RBTREE_Tree_t);
__UNPROTECTED__ static SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_P_Next(SYSTEMUTIL_RBTREE_Tree_t,
                                                                         SYSTEMUTIL_RBTREE_Node_t);
__UNPROTECTED__ static void SYSTEMUTIL_RBTREE_P_LoadBeginInternal(SYSTEMUTIL_RBTREE_Load_t,
                                                                  SYSTEMUTIL_RBTREE_Tree_t);
__UNPROTECTED__ static int32_t SYSTEMUTIL_RBTREE_P_LoadNext(SYSTEMUTIL_RBTREE_Load_t,
                                                            SYSTEMUTIL_RBTREE_Node_t, const void *);
__UNPROTECTED__ static int32_t SYSTEMUTIL_RBTREE_P_LoadEnd(SYSTEMUTIL_RBTREE_Load_t);
__UNPROTECTED__ static bool SYSTEMUTIL_RBTREE_P_Contains(SYSTEMUTIL_RBTREE_Tree_t,
                                                         SYSTEMUTIL_RBTREE_Node_t);
__UNPROTECTED__ static bool SYSTEMUTIL_RBTREE_P_IsSimilar(const SYSTEMUTIL_RBTREE_Tree_t,
                                                          const SYSTEMUTIL_RBTREE_Tree_t);
__UNPROTECTED__ static SYSTEM_STATUS SYSTEMUTIL_RBTREE_P_Remove(SYSTEMUTIL_RBTREE_Tree_t,
                                                                SYSTEMUTIL_RBTREE_Node_t);

/******************************************************************************/
/******************************************************************************/

/*
 * Perform a ``left rotation'' adjustment on the tree.  The given node P and
 * its right child C are rearranged so that the P instead becomes the left
 * child of C.   The left subtree of C is inherited as the new right subtree
 * for P.  The ordering of the keys within the tree is thus preserved.
 */

__UNPROTECTED__ int32_t SYSTEMUTIL_RBTREE_P_RotateLeft(SYSTEMUTIL_RBTREE_Node_t upper)
{
    SYSTEMUTIL_RBTREE_Node_t lower, lowleft, upparent;

    lower = upper->right;
    upper->right = lowleft = lower->left;
    lowleft->parent = upper;

    lower->parent = upparent = upper->parent;

    /* don't need to check for root node here because root->parent is the sentinel nil node, and
     * root->parent->left points back to root */

    if (upper == upparent->left)
    {
        upparent->left = lower;
    }
    else
    {
        if (upper != upparent->right)
        {
            return -1;
        }
        upparent->right = lower;
    }

    lower->left = upper;
    upper->parent = lower;

    return 0;
}

/******************************************************************************/

/*
 * This operation is the ``mirror'' image of SYSTEMUTIL_RBTREE_P_RotateLeft. It is
 * the same procedure, but with left and right interchanged.
 */

__UNPROTECTED__ int32_t SYSTEMUTIL_RBTREE_P_RotateRight(SYSTEMUTIL_RBTREE_Node_t upper)
{
    SYSTEMUTIL_RBTREE_Node_t lower, lowright, upparent;

    lower = upper->left;
    upper->left = lowright = lower->right;
    lowright->parent = upper;

    lower->parent = upparent = upper->parent;

    if (upper == upparent->right)
    {
        upparent->right = lower;
    }
    else
    {
        if (upper != upparent->left)
        {
            return -1;
        }
        upparent->left = lower;
    }

    lower->right = upper;
    upper->parent = lower;

    return 0;
}

/******************************************************************************/

/*
 * This procedure performs a verification that the given subtree is a binary
 * search tree. It performs an inorder traversal of the tree using the
 * SYSTEMUTIL_RBTREE_Next() successor function, verifying that the key of each node is
 * strictly lower than that of its successor, if duplicates are not allowed,
 * or lower or equal if duplicates are allowed.  This function is used for
 * debugging purposes. 
 */

__UNPROTECTED__ bool SYSTEMUTIL_RBTREE_P_VerifyBinaryTree(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEMUTIL_RBTREE_Node_t first, next;

    first = SYSTEMUTIL_RBTREE_P_First(tree);

    if (tree->dupes)
    {
        while (first && ((next = SYSTEMUTIL_RBTREE_P_Next(tree, first)) != NULL))
        {
            if (tree->compare(first->key, next->key) > 0)
            {
                return false;
            }
            first = next;
        }
    }
    else
    {
        while (first && ((next = SYSTEMUTIL_RBTREE_P_Next(tree, first)) != NULL))
        {
            if (tree->compare(first->key, next->key) >= 0)
            {
                return false;
            }
            first = next;
        }
    }

    return true;
}

/******************************************************************************/

/*
 * This function recursively verifies that the given binary subtree satisfies
 * three of the red black properties. It checks that every red node has only
 * black children. It makes sure that each node is either red or black. And it
 * checks that every path has the same count of black nodes from root to leaf.
 * It returns the blackheight of the given subtree; this allows blackheights to
 * be computed recursively and compared for left and right siblings for
 * mismatches. It does not check for every nil node being black, because there
 * is only one sentinel nil node. The return value of this function is the
 * black height of the subtree rooted at the node ``root'', or zero if the
 * subtree is not red-black.
 */

__UNPROTECTED__ uint32_t SYSTEMUTIL_RBTREE_P_VerifyRedBlackTree(SYSTEMUTIL_RBTREE_Node_t nil,
                                                                SYSTEMUTIL_RBTREE_Node_t root)
{
    uint32_t height_left, height_right;

    if (root != nil)
    {
        height_left = SYSTEMUTIL_RBTREE_P_VerifyRedBlackTree(nil, root->left);
        height_right = SYSTEMUTIL_RBTREE_P_VerifyRedBlackTree(nil, root->right);

        if (height_left == 0 || height_right == 0)
        {
            return 0;
        }

        if (height_left != height_right)
        {
            return 0;
        }

        if (root->color == TREENODE_RED)
        {
            if (root->left->color != TREENODE_BLACK)
            {
                return 0;
            }

            if (root->right->color != TREENODE_BLACK)
            {
                return 0;
            }

            return height_left;
        }

        if (root->color != TREENODE_BLACK)
        {
            return 0;
        }

        return height_left + 1;
    }

    return 1;
}

/******************************************************************************/

/*
 * Compute the actual count of nodes by traversing the tree and
 * return it. This could be compared against the stored count to
 * detect a mismatch.
 */

__UNPROTECTED__ SYSTEMUTIL_RBTREE_Count_t
SYSTEMUTIL_RBTREE_P_VerifyNodeCount(SYSTEMUTIL_RBTREE_Node_t nil, SYSTEMUTIL_RBTREE_Node_t root)
{
    if (root == nil)
    {
        return 0;
    }
    else
    {
        return (1 + SYSTEMUTIL_RBTREE_P_VerifyNodeCount(nil, root->left) +
                SYSTEMUTIL_RBTREE_P_VerifyNodeCount(nil, root->right));
    }
}

/******************************************************************************/

/*
 * Verify that the tree contains the given node. This is done by
 * traversing all of the nodes and comparing their pointers to the
 * given pointer. Returns 1 if the node is found, otherwise
 * returns zero. It is intended for debugging purposes.
 */

__UNPROTECTED__ bool SYSTEMUTIL_RBTREE_P_VerifyHasNode(SYSTEMUTIL_RBTREE_Node_t nil,
                                                       SYSTEMUTIL_RBTREE_Node_t root,
                                                       SYSTEMUTIL_RBTREE_Node_t node)
{
    if (root != nil)
    {
        return ((root == node)
                || SYSTEMUTIL_RBTREE_P_VerifyHasNode(nil, root->left, node)
                || SYSTEMUTIL_RBTREE_P_VerifyHasNode(nil, root->right, node));
    }
    else
    {
        return false;
    }
}

/******************************************************************************/

/*
 * Initialize a user-supplied tree object.
 */

__UNPROTECTED__ void SYSTEMUTIL_RBTREE_P_Init(SYSTEMUTIL_RBTREE_Tree_t tree,
                                              SYSTEMUTIL_CTX_Context  ctx,
                                              SYSTEMUTIL_RBTREE_Count_t maxcount,
                                              SYSTEMUTIL_RBTREE_NodeCompareFunc_t comp)
{
    tree->magic = TREE_MAGIC;
    tree->ctx = ctx;
    tree->compare = comp;
    tree->nodecount = 0;
    tree->maxcount = maxcount;
    tree->nilnode.left = &tree->nilnode;
    tree->nilnode.right = &tree->nilnode;
    tree->nilnode.parent = &tree->nilnode;
    tree->nilnode.color = TREENODE_BLACK;
    tree->dupes = false;
}

/******************************************************************************/

/*
 * Remove all nodes from the tree (without freeing them in any way).
 */

__UNPROTECTED__ void SYSTEMUTIL_RBTREE_P_TreeClear(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    tree->nodecount = 0;
    tree->nilnode.left = &tree->nilnode;
    tree->nilnode.right = &tree->nilnode;
    tree->nilnode.parent = &tree->nilnode;
}

/******************************************************************************/

/*
 * Get the lowest tree node
 */

__UNPROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_P_First(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEMUTIL_RBTREE_Node_t nil = SYSTEMUTIL_RBTREE_P_Nil(tree);
    SYSTEMUTIL_RBTREE_Node_t root = SYSTEMUTIL_RBTREE_P_Root(tree);
    SYSTEMUTIL_RBTREE_Node_t left = NULL;

    if (root != nil)
    {
        while ((left = root->left) != nil)
        {
            root = left;
        }
    }

    return (root == nil) ? NULL : root;
}

/******************************************************************************/

/*
 * Get the next tree node
 */

__UNPROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_P_Next(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                                  SYSTEMUTIL_RBTREE_Node_t curr)
{
    SYSTEMUTIL_RBTREE_Node_t nil = SYSTEMUTIL_RBTREE_P_Nil(tree);
    SYSTEMUTIL_RBTREE_Node_t parent = NULL;
    SYSTEMUTIL_RBTREE_Node_t left = NULL;

    if (curr->right != nil)
    {
        curr = curr->right;
        while ((left = curr->left) != nil)
        {
            curr = left;
        }
        return curr;
    }

    parent = curr->parent;

    while (parent != nil && curr == parent->right)
    {
        curr = parent;
        parent = curr->parent;
    }

    return (parent == nil) ? NULL : parent;
}

/******************************************************************************/

__UNPROTECTED__ bool SYSTEMUTIL_RBTREE_P_Verify(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEMUTIL_RBTREE_Node_t nil = SYSTEMUTIL_RBTREE_P_Nil(tree);
    SYSTEMUTIL_RBTREE_Node_t root = SYSTEMUTIL_RBTREE_P_Root(tree);

    /* check that the sentinel node and root node are black */
    if (root->color != TREENODE_BLACK)
    {
        return false;
    }

    if (nil->color != TREENODE_BLACK)
    {
        return false;
    }

    if (nil->right != nil)
    {
        return false;
    }

    /* nil->left is the root node; check that its parent pointer is nil */
    if (nil->left->parent != nil)
    {
        return false;
    }

    /* perform a weak test that the tree is a binary search tree */
    if (!SYSTEMUTIL_RBTREE_P_VerifyBinaryTree(tree))
    {
        return false;
    }

    /* verify that the tree is a red-black tree */
    if (!SYSTEMUTIL_RBTREE_P_VerifyRedBlackTree(nil, root))
    {
        return false;
    }

    if (SYSTEMUTIL_RBTREE_P_VerifyNodeCount(nil, root) != tree->nodecount)
    {
        return false;
    }

    return true;
}

/******************************************************************************/

__UNPROTECTED__ void SYSTEMUTIL_RBTREE_P_LoadBeginInternal(SYSTEMUTIL_RBTREE_Load_t load,
                                                           SYSTEMUTIL_RBTREE_Tree_t tree)
{
    load->treeptr = tree;
    load->nilnode.left = &load->nilnode;
    load->nilnode.right = &load->nilnode;
}

/******************************************************************************/

__UNPROTECTED__ int32_t SYSTEMUTIL_RBTREE_P_LoadNext(SYSTEMUTIL_RBTREE_Load_t load,
                                                     SYSTEMUTIL_RBTREE_Node_t newnode,
                                                     const void *key)
{
    SYSTEMUTIL_RBTREE_Tree_t tree = load->treeptr;
    SYSTEMUTIL_RBTREE_Node_t nil = &load->nilnode;
    bool    check;

    if (SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_NodeIsInATree(newnode, &check)) && check)
    {
        return 0;
    }

    if (tree->nodecount >= tree->maxcount)
    {
        return 0;
    }

#ifndef SYSTEMUTIL_RBTREE_NDEBUG
    if (tree->nodecount > 0)
    {
        if (tree->dupes)
        {
            if (tree->compare(nil->left->key, key) > 0)
            {
                return 0;
            }
        }
        else
        {
            if (tree->compare(nil->left->key, key) >= 0)
            {
                return 0;
            }
        }
    }
#endif

    newnode->key = key;
    nil->right->left = newnode;
    nil->right = newnode;
    newnode->left = nil;
    tree->nodecount++;

    return 1;
}

/******************************************************************************/

__UNPROTECTED__ int32_t SYSTEMUTIL_RBTREE_P_LoadEnd(SYSTEMUTIL_RBTREE_Load_t load)
{
    SYSTEMUTIL_RBTREE_Tree_t tree = load->treeptr;
    SYSTEMUTIL_RBTREE_Node_t treenodes[SYSTEMUTIL_RBTREE_DEPTH_MAX] = { 0 };
    SYSTEMUTIL_RBTREE_Node_t curr = NULL;
    SYSTEMUTIL_RBTREE_Node_t treenil = SYSTEMUTIL_RBTREE_P_Nil(tree);
    SYSTEMUTIL_RBTREE_Node_t loadnil = &load->nilnode;
    SYSTEMUTIL_RBTREE_Node_t next = NULL;
    SYSTEMUTIL_RBTREE_Node_t complete = 0;
    SYSTEMUTIL_RBTREE_Count_t fullcount = SYSTEMUTIL_RBTREE_NODECOUNTER_T_MAX;
    SYSTEMUTIL_RBTREE_Count_t nodecount = tree->nodecount;
    SYSTEMUTIL_RBTREE_Count_t botrowcount;
    uint32_t baselevel = 0, level = 0, i;

    while (fullcount >= nodecount && fullcount)
    {
        fullcount >>= 1;
    }

    botrowcount = nodecount - fullcount;

    for (curr = loadnil->left; curr != loadnil; curr = next)
    {
        next = curr->left;

        if (complete == NULL && botrowcount-- == 0)
        {
            if (baselevel != 0)
            {
                return 0;
            }
            if (level != 0)
            {
                return 0;
            }
            baselevel = level = 1;
            complete = treenodes[0];

            if (complete != 0)
            {
                treenodes[0] = 0;
                complete->right = treenil;
                while (treenodes[level] != 0)
                {
                    treenodes[level]->right = complete;
                    complete->parent = treenodes[level];
                    complete = treenodes[level];
                    treenodes[level++] = 0;
                }
            }
        }

        if (complete == NULL)
        {
            curr->left = treenil;
            curr->right = treenil;
            curr->color = level % 2;
            complete = curr;

            if (level != baselevel)
            {
                return 0;
            }
            while (treenodes[level] != 0)
            {
                treenodes[level]->right = complete;
                complete->parent = treenodes[level];
                complete = treenodes[level];
                treenodes[level++] = 0;
            }
        }
        else
        {
            curr->left = complete;
            curr->color = (level + 1) % 2;
            complete->parent = curr;
            treenodes[level] = curr;
            complete = 0;
            level = baselevel;
        }
    }

    if (complete == NULL)
    {
        complete = treenil;
    }

    for (i = 0; i < SYSTEMUTIL_RBTREE_DEPTH_MAX; i++)
    {
        if (treenodes[i] != 0)
        {
            treenodes[i]->right = complete;
            complete->parent = treenodes[i];
            complete = treenodes[i];
        }
    }

    treenil->color = TREENODE_BLACK;
    treenil->right = treenil;
    complete->parent = treenil;
    complete->color = TREENODE_BLACK;
    SYSTEMUTIL_RBTREE_P_Root(tree) = complete;

    return SYSTEMUTIL_RBTREE_P_Verify(tree);
}

/******************************************************************************/

__UNPROTECTED__ bool SYSTEMUTIL_RBTREE_P_Contains(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                  SYSTEMUTIL_RBTREE_Node_t node)
{
    return SYSTEMUTIL_RBTREE_P_VerifyHasNode(SYSTEMUTIL_RBTREE_P_Nil(tree),
                                             SYSTEMUTIL_RBTREE_P_Root(tree), node);
}

/******************************************************************************/

/*
 * Determine whether two dictionaries are similar: have the same comparison and
 * allocator functions, and same status as to whether duplicates are allowed.
 */

__UNPROTECTED__ bool SYSTEMUTIL_RBTREE_P_IsSimilar(const SYSTEMUTIL_RBTREE_Tree_t left,
                                                   const SYSTEMUTIL_RBTREE_Tree_t right)
{
    if (left->compare != right->compare)
    {
        return false;
    }

    if (left->ctx != right->ctx)
    {
        return false;
    }

    if (left->dupes != right->dupes)
    {
        return false;
    }

    return true;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_P_Remove(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                         SYSTEMUTIL_RBTREE_Node_t rmnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    SYSTEMUTIL_RBTREE_Node_t nil = SYSTEMUTIL_RBTREE_P_Nil(tree);
    SYSTEMUTIL_RBTREE_Node_t child = NULL;
    SYSTEMUTIL_RBTREE_Node_t delparent = rmnode->parent;

    E_ENTER("RBTREE_P_Remove");

    /* 
     * If the node being removed has two children, then we replace it with its
     * successor (i.e. the leftmost node in the right subtree.) By doing this,
     * we avoid the traditional algorithm under which the successor's key and
     * value *only* move to the removed node and the successor is spliced out
     * from the tree. We cannot use this approach because the user may hold
     * pointers to the successor, or nodes may be inextricably tied to some
     * other structures by way of embedding, etc. So we must splice out the
     * node we are given, not some other node, and must not move contents from
     * one node to another behind the user's back.
     */

    if (rmnode->left != nil && rmnode->right != nil)
    {
        SYSTEMUTIL_RBTREE_Node_t next = NULL;
        SYSTEMUTIL_RBTREE_Node_t nextparent = NULL;
        SYSTEMUTIL_RBTREE_NodeColor_t nextcolor = 0;

        next = SYSTEMUTIL_RBTREE_P_Next(tree, rmnode);

        nextparent = next->parent;
        nextcolor = next->color;

        SYSTEMUTIL_FAIL_IF((next == nil), SYSTEMUTIL_STATUS_FAILED);
        SYSTEMUTIL_FAIL_IF((next->parent == nil), SYSTEMUTIL_STATUS_FAILED);
        SYSTEMUTIL_FAIL_IF_NOT((next->left == nil), SYSTEMUTIL_STATUS_FAILED);

        /* 
         * First, splice out the successor from the tree completely, by
         * moving up its right child into its place.
         */

        child = next->right;
        child->parent = nextparent;

        if (nextparent->left == next)
        {
            nextparent->left = child;
        }
        else
        {
            SYSTEMUTIL_FAIL_IF_NOT((nextparent->right == next), SYSTEMUTIL_STATUS_FAILED);
            nextparent->right = child;
        }

        /* 
         * Now that the successor has been extricated from the tree, install it
         * in place of the node that we want removed.
         */

        next->parent = delparent;
        next->left = rmnode->left;
        next->right = rmnode->right;
        next->left->parent = next;
        next->right->parent = next;
        next->color = rmnode->color;
        rmnode->color = nextcolor;

        if (delparent->left == rmnode)
        {
            delparent->left = next;
        }
        else
        {
            SYSTEMUTIL_FAIL_IF_NOT((delparent->right == rmnode), SYSTEMUTIL_STATUS_FAILED);
            delparent->right = next;
        }

    }
    else
    {
        SYSTEMUTIL_FAIL_IF((rmnode == nil), SYSTEMUTIL_STATUS_FAILED);
        SYSTEMUTIL_FAIL_IF_NOT((rmnode->left == nil ||
                                rmnode->right == nil), SYSTEMUTIL_STATUS_FAILED);

        child = (rmnode->left != nil) ? rmnode->left : rmnode->right;

        child->parent = delparent = rmnode->parent;

        if (rmnode == delparent->left)
        {
            delparent->left = child;
        }
        else
        {
            SYSTEMUTIL_FAIL_IF_NOT((rmnode == delparent->right), SYSTEMUTIL_STATUS_FAILED);
            delparent->right = child;
        }
    }

    rmnode->parent = NULL;
    rmnode->right = NULL;
    rmnode->left = NULL;

    tree->nodecount--;

#ifndef SYSTEMUTIL_RBTREE_NO_CHECK_USER_PARAM
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_VerifyBinaryTree(tree), SYSTEMUTIL_STATUS_FAILED);
#endif

    /* red-black adjustments */

    if (rmnode->color == TREENODE_BLACK)
    {
        SYSTEMUTIL_RBTREE_Node_t parent, sister;

        SYSTEMUTIL_RBTREE_P_Root(tree)->color = TREENODE_RED;

        while (child->color == TREENODE_BLACK)
        {
            parent = child->parent;
            if (child == parent->left)
            {
                sister = parent->right;
                SYSTEMUTIL_FAIL_IF((sister == nil), SYSTEMUTIL_STATUS_FAILED);
                if (sister->color == TREENODE_RED)
                {
                    sister->color = TREENODE_BLACK;
                    parent->color = TREENODE_RED;
                    SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateLeft(parent)) == -1,
                                       SYSTEMUTIL_STATUS_FAILED);
                    sister = parent->right;
                    SYSTEMUTIL_FAIL_IF((sister == nil), SYSTEMUTIL_STATUS_FAILED);
                }
                if (sister->left->color == TREENODE_BLACK && sister->right->color == TREENODE_BLACK)
                {
                    sister->color = TREENODE_RED;
                    child = parent;
                }
                else
                {
                    if (sister->right->color == TREENODE_BLACK)
                    {
                        SYSTEMUTIL_FAIL_IF_NOT((sister->left->color == TREENODE_RED),
                                               SYSTEMUTIL_STATUS_FAILED);
                        sister->left->color = TREENODE_BLACK;
                        sister->color = TREENODE_RED;
                        SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateRight(sister)) == -1,
                                           SYSTEMUTIL_STATUS_FAILED);
                        sister = parent->right;
                        SYSTEMUTIL_FAIL_IF((sister == nil), SYSTEMUTIL_STATUS_FAILED);
                    }
                    sister->color = parent->color;
                    sister->right->color = TREENODE_BLACK;
                    parent->color = TREENODE_BLACK;
                    SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateLeft(parent)) == -1,
                                       SYSTEMUTIL_STATUS_FAILED);
                    break;
                }
            }
            else
            {
                /* symmetric case: child == child->parent->right */
                SYSTEMUTIL_FAIL_IF_NOT((child == parent->right), SYSTEMUTIL_STATUS_FAILED);
                sister = parent->left;
                SYSTEMUTIL_FAIL_IF((sister == nil), SYSTEMUTIL_STATUS_FAILED);
                if (sister->color == TREENODE_RED)
                {
                    sister->color = TREENODE_BLACK;
                    parent->color = TREENODE_RED;
                    SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateRight(parent)) == -1,
                                       SYSTEMUTIL_STATUS_FAILED);
                    sister = parent->left;
                    SYSTEMUTIL_FAIL_IF((sister == nil), SYSTEMUTIL_STATUS_FAILED);
                }
                if (sister->right->color == TREENODE_BLACK && sister->left->color == TREENODE_BLACK)
                {
                    sister->color = TREENODE_RED;
                    child = parent;
                }
                else
                {
                    if (sister->left->color == TREENODE_BLACK)
                    {
                        SYSTEMUTIL_FAIL_IF_NOT((sister->right->color == TREENODE_RED),
                                               SYSTEMUTIL_STATUS_FAILED);
                        sister->right->color = TREENODE_BLACK;
                        sister->color = TREENODE_RED;
                        SYSTEMUTIL_RBTREE_P_RotateLeft(sister);
                        sister = parent->left;
                        SYSTEMUTIL_FAIL_IF((sister == nil), SYSTEMUTIL_STATUS_FAILED);
                    }
                    sister->color = parent->color;
                    sister->left->color = TREENODE_BLACK;
                    parent->color = TREENODE_BLACK;
                    SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateRight(parent)) == -1,
                                       SYSTEMUTIL_STATUS_FAILED);
                    break;
                }
            }
        }

        child->color = TREENODE_BLACK;
        SYSTEMUTIL_RBTREE_P_Root(tree)->color = TREENODE_BLACK;
    }

#ifndef SYSTEMUTIL_RBTREE_NO_CHECK_USER_PARAM
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_Verify(tree), SYSTEMUTIL_STATUS_FAILED);
#endif

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    return status;
}

/******************************************************************************/
/*** I M P L E M E N T A T I O N (public methods) *****************************/
/******************************************************************************/

/*
 * Initialize internal ressources of SYSTEMUTIL_RBTREE library
 */
__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    SYSTEMUTIL_THR_MutexLock(&goInitMutex);

    guiInitCounter++;

    SYSTEMUTIL_THR_MutexUnlock(&goInitMutex);

    return status;
}

/******************************************************************************/

/*
 * Finalize internal ressources of SYSTEMUTIL_RBTREE library
 */
__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    SYSTEMUTIL_THR_MutexLock(&goInitMutex);

    if (0 != guiInitCounter)
        guiInitCounter--;

    SYSTEMUTIL_THR_MutexUnlock(&goInitMutex);

    return status;
}

/******************************************************************************/

/*
 * Dynamically allocate and initialize a tree object.
 */
__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Create(SYSTEMUTIL_RBTREE_Tree_t * tree,
                                                     SYSTEMUTIL_CTX_Context  ctx,
                                                     SYSTEMUTIL_RBTREE_Count_t maxcount,
                                                     SYSTEMUTIL_RBTREE_NodeCompareFunc_t comp)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Tree_t new = NULL;
    bool locked = false;

    E_ENTER("RBTREE_Create");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((comp == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((maxcount == 0), SYSTEMUTIL_STATUS_INVALID_PARAMETER);

    /* Create a red-black tree instance */
    SYSTEMUTIL_CTX_MALLOC(status, new, (SYSTEMUTIL_RBTREE_Tree_t), ctx, sizeof *new);
    SYSTEMUTIL_FAIL_IF((new == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);

    /* Initialize mutexes */
    SYSTEMUTIL_RBTREE_P_MutexInit(new, NULL,ctx);

    SYSTEMUTIL_RBTREE_P_MutexLock(new,locked);

    /* Initialize internal data */
    SYSTEMUTIL_RBTREE_P_Init(new, ctx, maxcount, comp);

    *tree = new;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (status != SYSTEMUTIL_STATUS_INVALID_OBJECT)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(new,locked);

    return status;
}

/******************************************************************************/

/*
 * Free a dynamically allocated tree object. Removing the nodes
 * from the tree before deleting it is required.
 */

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Destroy(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_CTX_Context ctx = NULL;
    bool    check;

    E_ENTER("RBTREE_Destroy");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_IsEmpty(tree, &check)) &&
                           check, SYSTEMUTIL_STATUS_NOT_EMPTY);

    /* Store context */
    ctx = tree->ctx;

    SYSTEMUTIL_RBTREE_P_MutexDestroy(tree);

    /* Destroy tree instance */
    SYSTEMUTIL_CTX_FREE(status, ctx, tree);

  E_EXIT:
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        if (ctx != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_RemoveAndDestroyNodes(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t node = NULL;
    SYSTEMUTIL_RBTREE_Node_t next = NULL;
    SYSTEMUTIL_CTX_Context ctx;
    bool locked = false;

    E_ENTER("SYSTEMUTIL_RBTREE_RemoveAndDestroyNodes");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    node = SYSTEMUTIL_RBTREE_P_First(tree);

    while (node != NULL)
    {
#ifndef SYSTEMUTIL_RBTREE_NO_CHECK_USER_PARAM
        /* check for callback function deleting */
        /* the next node from under us */
        SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_Contains(tree, node), SYSTEMUTIL_STATUS_FAILED);
#endif        
        next = SYSTEMUTIL_RBTREE_P_Next(tree, node);

        if(IS_TREENODE_DYNAMIC(node)) /* Node is dynamic, free it */
        {
            ctx = node->ctx;
            SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);
            node->magic = TREENODE_MAGIC_INVALID;
            SYSTEMUTIL_RBTREE_P_Remove(tree,node);
            SYSTEMUTIL_CTX_FREE(status, ctx, node);
        }
        else /* Node is static */
        {
            node->magic = TREENODE_MAGIC_INVALID;
        }

        node = next;
    }

    tree->nodecount = 0;

E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

/* Initialize a distionary in the likeness of another tree (should be uses with SYSTEMUTIL_RBTREE_Merge) */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_InitLike(SYSTEMUTIL_RBTREE_Tree_t dest,
                                                       SYSTEMUTIL_RBTREE_Tree_t template)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    check;
    bool locked1 = false;
    bool locked2 = false;

    E_ENTER("RBTREE_InitLike");

    SYSTEMUTIL_FAIL_IF((template == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((template->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((dest == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((dest->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_IsEmpty(dest, &check)) &&
                           check, SYSTEMUTIL_STATUS_NOT_EMPTY);

    SYSTEMUTIL_RBTREE_P_MutexLock((SYSTEMUTIL_RBTREE_Tree_t) dest,locked1);
    SYSTEMUTIL_RBTREE_P_MutexLock((SYSTEMUTIL_RBTREE_Tree_t) template,locked2);

    dest->magic = template->magic;
    dest->compare = template->compare;
    dest->ctx = template->ctx;
    dest->nodecount = 0;
    dest->nilnode.left = &dest->nilnode;
    dest->nilnode.right = &dest->nilnode;
    dest->nilnode.parent = &dest->nilnode;
    dest->nilnode.color = TREENODE_BLACK;
    dest->dupes = template->dupes;

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_IsSimilar(dest, template), SYSTEMUTIL_STATUS_FAILED);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (template != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(template->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock((SYSTEMUTIL_RBTREE_Tree_t) template,locked2);
    SYSTEMUTIL_RBTREE_P_MutexUnlock((SYSTEMUTIL_RBTREE_Tree_t) dest,locked1);

    return status;
}

/******************************************************************************/

/*
 * Determine whether two dictionaries are similar: have the same comparison and
 * allocator functions, and same status as to whether duplicates are allowed.
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_IsSimilar(const SYSTEMUTIL_RBTREE_Tree_t left,
                                                        const SYSTEMUTIL_RBTREE_Tree_t right,
                                                        bool * check)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Tree_t tree = NULL;
    bool locked1 = false;    bool locked2 = false;


    E_ENTER("RBTREE_Similar");

    tree = left;
    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    tree = right;
    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((check == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock((SYSTEMUTIL_RBTREE_Tree_t) left,locked1);
    SYSTEMUTIL_RBTREE_P_MutexLock((SYSTEMUTIL_RBTREE_Tree_t) right,locked2);

    *check = SYSTEMUTIL_RBTREE_P_IsSimilar(left, right);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock((SYSTEMUTIL_RBTREE_Tree_t) left,locked1);
    SYSTEMUTIL_RBTREE_P_MutexUnlock((SYSTEMUTIL_RBTREE_Tree_t) right,locked2);

    return status;
}

/******************************************************************************/

/*
 * Locate a node in the tree having the given key.
 * If the node is not found, a null a pointer is returned (rather than 
 * a pointer that tree's nil sentinel node), otherwise a pointer to the
 * located node is returned.
 */

__PROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Lookup(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                                const void *key)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t root = NULL;
    SYSTEMUTIL_RBTREE_Node_t nil = NULL;
    SYSTEMUTIL_RBTREE_Node_t saved = NULL;
    SYSTEMUTIL_RBTREE_Node_t node = NULL;
    int32_t result;
    bool locked = false;

    E_ENTER("RBTREE_Lookup");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((key == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    root = SYSTEMUTIL_RBTREE_P_Root(tree);
    nil = SYSTEMUTIL_RBTREE_P_Nil(tree);

    /* simple binary search adapted for trees that contain duplicate keys */

    while (root != nil)
    {
        result = tree->compare(key, root->key);
        if (result < 0)
        {
            root = root->left;
        }
        else if (result > 0)
        {
            root = root->right;
        }
        else
        {
            if (!tree->dupes)
            {                   /* no duplicates, return match */
                node = root;
                goto E_EXIT;
            }
            else
            {                   /* could be dupes, find leftmost one */
                do
                {
                    saved = root;
                    root = root->left;
                    while (root != nil && tree->compare(key, root->key))
                    {
                        root = root->right;
                    }
                }
                while (root != nil);
                node = saved;
                goto E_EXIT;
            }
        }
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return node;
}

/******************************************************************************/

/*
 * Look for the node corresponding to the lowest key that is equal to or
 * greater than the given key.  If there is no such node, return null.
 */

__PROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_LowerBound(SYSTEMUTIL_RBTREE_Tree_t
                                                                    tree, const void *key)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t root = NULL;
    SYSTEMUTIL_RBTREE_Node_t nil = NULL;
    SYSTEMUTIL_RBTREE_Node_t tentative = NULL;
    bool locked = false;

    E_ENTER("RBTREE_LowerBound");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((key == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    root = SYSTEMUTIL_RBTREE_P_Root(tree);
    nil = SYSTEMUTIL_RBTREE_P_Nil(tree);

    while (root != nil)
    {
        int32_t result = tree->compare(key, root->key);

        if (result > 0)
        {
            root = root->right;
        }
        else if (result < 0)
        {
            tentative = root;
            root = root->left;
        }
        else
        {
            if (!tree->dupes)
            {
                tentative = root;
                goto E_EXIT;
            }
            else
            {
                tentative = root;
                root = root->left;
            }
        }
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return tentative;
}

/******************************************************************************/

/*
 * Look for the node corresponding to the greatest key that is equal to or
 * lower than the given key.  If there is no such node, return null.
 */

__PROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_UpperBound(SYSTEMUTIL_RBTREE_Tree_t
                                                                    tree, const void *key)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t root = NULL;
    SYSTEMUTIL_RBTREE_Node_t nil = NULL;
    SYSTEMUTIL_RBTREE_Node_t tentative = NULL;
    bool locked = false;

    E_ENTER("RBTREE_UpperBound");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((key == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    root = SYSTEMUTIL_RBTREE_P_Root(tree);
    nil = SYSTEMUTIL_RBTREE_P_Nil(tree);

    while (root != nil)
    {
        int32_t result = tree->compare(key, root->key);

        if (result < 0)
        {
            root = root->left;
        }
        else if (result > 0)
        {
            tentative = root;
            root = root->right;
        }
        else
        {
            if (!tree->dupes)
            {
                tentative = root;
                goto E_EXIT;
            }
            else
            {
                tentative = root;
                root = root->right;
            }
        }
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return tentative;
}

/******************************************************************************/

/*
 * Insert a node into the tree. The node should have been
 * initialized with a data field. All other fields are ignored.
 * The behavior is undefined if the user attempts to insert into
 * a tree that is already full (for which the SYSTEMUTIL_RBTREE_IsFull()
 * function returns true).
 */

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Insert(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                     SYSTEMUTIL_RBTREE_Node_t node, const void *key)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t where = NULL;
    SYSTEMUTIL_RBTREE_Node_t nil = NULL;
    SYSTEMUTIL_RBTREE_Node_t parent = NULL;
    SYSTEMUTIL_RBTREE_Node_t uncle = NULL;
    SYSTEMUTIL_RBTREE_Node_t grandpa = NULL;
    bool    check;
    int32_t result = -1;
    bool locked = false;

    E_ENTER("RBTREE_Insert");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((key == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_FAIL_IF(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_IsFull(tree, &check)) &&
                       check, SYSTEMUTIL_STATUS_FULL);
    SYSTEMUTIL_FAIL_IF(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_NodeIsInATree(node, &check)) &&
                       check, SYSTEMUTIL_STATUS_IN_USE);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    SYSTEMUTIL_FAIL_IF(SYSTEMUTIL_RBTREE_P_Contains(tree, node), SYSTEMUTIL_STATUS_ALREADY_DONE);

    where = SYSTEMUTIL_RBTREE_P_Root(tree);
    nil = SYSTEMUTIL_RBTREE_P_Nil(tree);
    parent = nil;
    node->key = key;

    /* basic binary tree insert */

    while (where != nil)
    {
        parent = where;
        result = tree->compare(key, where->key);

        /* trap attempts at duplicate key insertion unless it's explicitly allowed */
        SYSTEMUTIL_FAIL_IF_NOT((tree->dupes || result != 0), SYSTEMUTIL_STATUS_FAILED);

        if (result < 0)
        {
            where = where->left;
        }
        else
        {
            where = where->right;
        }
    }

    SYSTEMUTIL_FAIL_IF_NOT((where == nil), SYSTEMUTIL_STATUS_FAILED);

    if (result < 0)
    {
        parent->left = node;
    }
    else
    {
        parent->right = node;
    }

    node->parent = parent;
    node->left = nil;
    node->right = nil;

    tree->nodecount++;

    /* red black adjustments */
    node->color = TREENODE_RED;

    while (parent->color == TREENODE_RED)
    {
        grandpa = parent->parent;
        if (parent == grandpa->left)
        {
            uncle = grandpa->right;
            if (uncle->color == TREENODE_RED)
            {
                /* red parent, red uncle */
                parent->color = TREENODE_BLACK;
                uncle->color = TREENODE_BLACK;
                grandpa->color = TREENODE_RED;
                node = grandpa;
                parent = grandpa->parent;
            }
            else
            {
                /* red parent, black uncle */
                if (node == parent->right)
                {
                    SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateLeft(parent)) == -1,
                                       SYSTEMUTIL_STATUS_FAILED);
                    parent = node;
                    SYSTEMUTIL_FAIL_IF_NOT((grandpa == parent->parent), SYSTEMUTIL_STATUS_FAILED);      /* rotation 
                                                                                                         * between 
                                                                                                         * parent 
                                                                                                         * * 
                                                                                                         * and 
                                                                                                         * child 
                                                                                                         * preserves 
                                                                                                         * * 
                                                                                                         * grandpa 
                                                                                                         */
                }
                parent->color = TREENODE_BLACK;
                grandpa->color = TREENODE_RED;
                SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateRight(grandpa)) == -1,
                                   SYSTEMUTIL_STATUS_FAILED);
                break;
            }
        }
        else
        {                       /* symmetric cases: parent == parent->parent->right */
            uncle = grandpa->left;
            if (uncle->color == TREENODE_RED)
            {
                parent->color = TREENODE_BLACK;
                uncle->color = TREENODE_BLACK;
                grandpa->color = TREENODE_RED;
                node = grandpa;
                parent = grandpa->parent;
            }
            else
            {
                if (node == parent->left)
                {
                    SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateRight(parent)) == -1,
                                       SYSTEMUTIL_STATUS_FAILED);
                    parent = node;
                    SYSTEMUTIL_FAIL_IF_NOT((grandpa == parent->parent), SYSTEMUTIL_STATUS_FAILED);
                }
                parent->color = TREENODE_BLACK;
                grandpa->color = TREENODE_RED;
                SYSTEMUTIL_FAIL_IF((SYSTEMUTIL_RBTREE_P_RotateLeft(grandpa)) == -1,
                                   SYSTEMUTIL_STATUS_FAILED);
                break;
            }
        }
    }

    SYSTEMUTIL_RBTREE_P_Root(tree)->color = TREENODE_BLACK;

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_Verify(tree), SYSTEMUTIL_STATUS_FAILED);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

/*
 * Delete the given node from the tree. If the given node does not belong
 * to the given tree, undefined behavior results.  A pointer to the
 * removed node is returned.
 */
__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Remove(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                     SYSTEMUTIL_RBTREE_Node_t rmnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    check;
    bool locked = false;

    E_ENTER("RBTREE_Remove");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((rmnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(rmnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* basic deletion */
    SYSTEMUTIL_FAIL_IF(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_IsEmpty(tree, &check)) &&
                       check, SYSTEMUTIL_STATUS_EMPTY);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_Contains(tree, rmnode), SYSTEMUTIL_STATUS_FAILED);

    status = SYSTEMUTIL_RBTREE_P_Remove(tree, rmnode);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

/*
 * Return the node with the lowest (leftmost) key. If the tree is empty
 * (that is, SYSTEMUTIL_RBTREE_IsEmpty(tree) returns 1) a null pointer is returned.
 */

__PROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_First(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t node = NULL;
    bool locked = false;

    E_ENTER("RBTREE_First");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    node = SYSTEMUTIL_RBTREE_P_First(tree);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return node;
}

/******************************************************************************/

/*
 * Return the node with the highest (rightmost) key. If the tree is empty
 * (that is, SYSTEMUTIL_RBTREE_IsEmpty(tree) returns 1) a null pointer is returned.
 */

__PROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Last(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t nil = NULL;
    SYSTEMUTIL_RBTREE_Node_t root = NULL;
    SYSTEMUTIL_RBTREE_Node_t right = NULL;
    bool locked = false;

    E_ENTER("RBTREE_Last");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    nil = SYSTEMUTIL_RBTREE_P_Nil(tree);
    root = SYSTEMUTIL_RBTREE_P_Root(tree);

    if (root != nil)
    {
        while ((right = root->right) != nil)
        {
            root = right;
        }
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return (root == nil) ? NULL : root;
}

/******************************************************************************/

/*
 * Return the given node's successor node---the node which has the
 * next key in the the left to right ordering. If the node has
 * no successor, a null pointer is returned rather than a pointer to
 * the nil node.
 */

__PROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Next(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                              SYSTEMUTIL_RBTREE_Node_t curr)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t node = NULL;
    bool locked = false;

    E_ENTER("RBTREE_Next");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((curr == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(curr), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    node = SYSTEMUTIL_RBTREE_P_Next(tree, curr);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return node;
}

/******************************************************************************/

/*
 * Return the given node's predecessor, in the key order.
 * The nil sentinel node is returned if there is no predecessor.
 */

__PROTECTED__ SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Prev(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                              SYSTEMUTIL_RBTREE_Node_t curr)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t nil = NULL;
    SYSTEMUTIL_RBTREE_Node_t parent = NULL;
    SYSTEMUTIL_RBTREE_Node_t right = NULL;
    bool locked = false;

    SYSTEMUTIL_RBTREE_Node_t node = NULL;

    E_ENTER("RBTREE_Prev");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((curr == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(curr), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    nil = SYSTEMUTIL_RBTREE_P_Nil(tree);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    if (curr->left != nil)
    {
        curr = curr->left;

        while ((right = curr->right) != nil)
        {
            curr = right;
        }

        node = curr;
        goto E_EXIT;
    }

    parent = curr->parent;

    while (parent != nil && curr == parent->left)
    {
        curr = parent;
        parent = curr->parent;
    }

    node = ((parent == nil) ? NULL : parent);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return node;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_AllowDupes(SYSTEMUTIL_RBTREE_Tree_t tree)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool locked = false;

    E_ENTER("RBTREE_AllowDupes");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    tree->dupes = true;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Count(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                    SYSTEMUTIL_RBTREE_Count_t * count)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool locked = false;

    E_ENTER("RBTREE_Count");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((count == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    *count = tree->nodecount;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_IsEmpty(SYSTEMUTIL_RBTREE_Tree_t tree, bool * check)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool locked = false;

    E_ENTER("RBTREE_IsEmpty");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((check == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    *check = (tree->nodecount == 0);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_IsFull(SYSTEMUTIL_RBTREE_Tree_t tree, bool * check)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool locked = false;

    E_ENTER("RBTREE_IsFull");

    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((check == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    *check = (tree->nodecount == tree->maxcount);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Contains(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                       SYSTEMUTIL_RBTREE_Node_t node, bool * check)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool locked = false;

    E_ENTER("RBTREE_Contains");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(node), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((check == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    *check = SYSTEMUTIL_RBTREE_P_Contains(tree, node);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeCreate(SYSTEMUTIL_RBTREE_Node_t * new,
                                                           SYSTEMUTIL_CTX_Context  ctx, void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t node = NULL;

    E_ENTER("RBTREE_NodeCreate");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((new == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    /* Create a red-black tree instance */
    SYSTEMUTIL_CTX_MALLOC(status, node, (SYSTEMUTIL_RBTREE_Node_t), ctx, sizeof *node);
    SYSTEMUTIL_FAIL_IF((new == NULL), SYSTEMUTIL_STATUS_NO_MEMORY);

    if (node)
    {
        node->magic = TREENODE_MAGIC_DYNAMIC;
        node->ctx = ctx;
        node->data = data;
        node->color = TREENODE_RED;
        node->key = NULL;
        node->parent = NULL;
        node->left = NULL;
        node->right = NULL;
    }

    *new = node;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (status != SYSTEMUTIL_STATUS_INVALID_OBJECT)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeDestroy(SYSTEMUTIL_RBTREE_Node_t dnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_CTX_Context ctx = NULL;
    bool    check;

    E_ENTER("RBTREE_NodeDestroy");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((dnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE_DYNAMIC(dnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_NodeIsInATree(dnode, &check)) &&
                       check, SYSTEMUTIL_STATUS_IN_USE);

    /* Store node context */
    ctx = dnode->ctx;

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    dnode->magic = TREENODE_MAGIC_INVALID;

    SYSTEMUTIL_CTX_FREE(status, ctx, dnode);

  E_EXIT:
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        if (ctx != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeInit(SYSTEMUTIL_RBTREE_Node_t node,
                                                         SYSTEMUTIL_CTX_Context ctx, void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("RBTREE_NodeCreate");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((node == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF((ctx == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    node->magic = TREENODE_MAGIC_STATIC;
    node->ctx = ctx;
    node->data = data;
    node->color = TREENODE_RED;
    node->key = NULL;
    node->parent = NULL;
    node->left = NULL;
    node->right = NULL;

E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (status != SYSTEMUTIL_STATUS_INVALID_OBJECT)
        {
            SYSTEMUTIL_FAILURE_LOG(ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeCleanup(SYSTEMUTIL_RBTREE_Node_t dnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    bool    check;

    E_ENTER("RBTREE_NodeCleanup");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((dnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE_STATIC(dnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF(SYSTEM_STATUS_IS_OK(SYSTEMUTIL_RBTREE_NodeIsInATree(dnode, &check)) &&
                       check, SYSTEMUTIL_STATUS_IN_USE);

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_CTX_IS_VALID(dnode->ctx), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    dnode->magic = TREENODE_MAGIC_INVALID;
        
  E_EXIT:
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        if (dnode != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(dnode->ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__UNPROTECTED__ void *SYSTEMUTIL_RBTREE_NodeGet(SYSTEMUTIL_RBTREE_Node_t dnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    void   *data = NULL;

    E_ENTER("RBTREE_NodeGet");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((dnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(dnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    data = dnode->data;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (dnode != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(dnode->ctx, status);
        }
    }

    return data;
}

/******************************************************************************/

__UNPROTECTED__ const void *SYSTEMUTIL_RBTREE_NodeGetKey(SYSTEMUTIL_RBTREE_Node_t dnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    const void *key = NULL;

    E_ENTER("RBTREE_NodeGetKey");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((dnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(dnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    key = dnode->key;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (dnode != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(dnode->ctx, status);
        }
    }

    return key;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodePut(SYSTEMUTIL_RBTREE_Node_t dnode, void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("RBTREE_NodePut");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((dnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(dnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    dnode->data = data;

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (dnode != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(dnode->ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__UNPROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeIsInATree(SYSTEMUTIL_RBTREE_Node_t dnode,
                                                              bool * check)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    E_ENTER("RBTREE_NodeIsInATree");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((dnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT(IS_TREENODE(dnode), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((check == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    *check = (dnode->parent && dnode->left && dnode->right);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (dnode != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(dnode->ctx, status);
        }
    }

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Process(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                      void *user_data,
                                                      SYSTEMUTIL_RBTREE_NodeProcessFunc_t function)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_RBTREE_Node_t node = NULL;
    SYSTEMUTIL_RBTREE_Node_t next = NULL;
    bool locked = false;

    E_ENTER("RBTREE_Process");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((tree == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((tree->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);
    SYSTEMUTIL_FAIL_IF((function == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);

    SYSTEMUTIL_RBTREE_P_MutexLock(tree,locked);

    node = SYSTEMUTIL_RBTREE_P_First(tree);

    while (node != NULL)
    {
#ifndef SYSTEMUTIL_RBTREE_NO_CHECK_USER_PARAM
        /* check for callback function deleting */
        /* the next node from under us */
        SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_Contains(tree, node), SYSTEMUTIL_STATUS_FAILED);
#endif
        next = SYSTEMUTIL_RBTREE_P_Next(tree, node);
        function(tree, node, user_data);
        node = next;
    }

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (tree != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(tree->ctx, status);
        }
    }

    SYSTEMUTIL_RBTREE_P_MutexUnlock(tree,locked);

    return status;
}

/******************************************************************************/

__PROTECTED__ SYSTEM_STATUS SYSTEMUTIL_RBTREE_Merge(SYSTEMUTIL_RBTREE_Tree_t dest,
                                                    SYSTEMUTIL_RBTREE_Tree_t source)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    struct _SYSTEMUTIL_RBTREE_Load_t load;
    SYSTEMUTIL_RBTREE_Node_t leftnode = NULL;
    SYSTEMUTIL_RBTREE_Node_t rightnode = NULL;
    bool lockeds = false;
    bool lockedd = false;

    E_ENTER("RBTREE_Merge");

    /* Check inputs */
    SYSTEMUTIL_FAIL_IF((dest == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((dest->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((source == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
    SYSTEMUTIL_FAIL_IF_NOT((source->magic == TREE_MAGIC), SYSTEMUTIL_STATUS_INVALID_OBJECT);

    SYSTEMUTIL_FAIL_IF((source == dest), SYSTEMUTIL_STATUS_INVALID_PARAMETER);

    SYSTEMUTIL_RBTREE_P_MutexLock(source,lockeds);
    rightnode = SYSTEMUTIL_RBTREE_P_First(source);

    SYSTEMUTIL_RBTREE_P_MutexLock(dest,lockedd);
    leftnode = SYSTEMUTIL_RBTREE_P_First(dest);

    SYSTEMUTIL_FAIL_IF_NOT(SYSTEMUTIL_RBTREE_P_IsSimilar(dest, source), SYSTEMUTIL_STATUS_FAILED);

    dest->nodecount = 0;

    SYSTEMUTIL_RBTREE_P_LoadBeginInternal(&load, dest);

    for (;;)
    {
        if (leftnode != NULL && rightnode != NULL)
        {
            if (dest->compare(leftnode->key, rightnode->key) < 0)
            {
                goto copyleft;
            }
            else
            {
                goto copyright;
            }
        }
        else if (leftnode != NULL)
        {
            goto copyleft;
        }
        else if (rightnode != NULL)
        {
            goto copyright;
        }
        else
        {
            SYSTEMUTIL_FAIL_IF_NOT((leftnode == NULL &&
                                    rightnode == NULL), SYSTEMUTIL_STATUS_NULL_POINTER);
            break;
        }

      copyleft:
        {
            SYSTEMUTIL_RBTREE_Node_t next = NULL;

            next = SYSTEMUTIL_RBTREE_P_Next(dest, leftnode);
#ifndef SYSTEMUTIL_RBTREE_NDEBUG
            leftnode->left = NULL;      /* suppress assertion in SYSTEMUTIL_RBTREE_P_LoadNext */
#endif
            SYSTEMUTIL_RBTREE_P_LoadNext(&load, leftnode, leftnode->key);
            leftnode = next;
            continue;
        }

      copyright:
        {
            SYSTEMUTIL_RBTREE_Node_t next = NULL;

            next = SYSTEMUTIL_RBTREE_P_Next(source, rightnode);
#ifndef SYSTEMUTIL_RBTREE_NDEBUG
            rightnode->left = NULL;
#endif
            SYSTEMUTIL_RBTREE_P_LoadNext(&load, rightnode, rightnode->key);
            rightnode = next;
            continue;
        }
    }

    SYSTEMUTIL_RBTREE_P_TreeClear(source);

    SYSTEMUTIL_RBTREE_P_LoadEnd(&load);

  E_EXIT:
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        if (source != NULL)
        {
            SYSTEMUTIL_FAILURE_LOG(source->ctx, status);
        }
        else
        {
            if (dest != NULL)
            {
                SYSTEMUTIL_FAILURE_LOG(dest->ctx, status);
            }
        }
    }

    /* Unlock the tree 'dest' */
    SYSTEMUTIL_RBTREE_P_MutexUnlock(dest,lockedd);

    /* Unlock the tree 'source' */
    SYSTEMUTIL_RBTREE_P_MutexUnlock(source,lockeds);

    return status;
}

