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
 * Copyright (c) 1997 Kaz Kylheku <kaz@ashi.footprints.net>
 * 
 * The original work has been modified
 * 
 * @endverbatim
 *
 * @brief Red-Black Binary Tree Implementation
 */

#ifndef _SYSTEMUTIL_RBTREE_H_
#define _SYSTEMUTIL_RBTREE_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#ifndef MH_CORE_4_0_TTXT
/* Standard definitions */
#include <limits.h>
#include <stdint.h>
#include <stdbool.h>
#endif

/* System wide declarations & definitions */
#include "system_common.h"

/* SYSTEMUTIL components declarations & definitions*/
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_rbtree_private.h"

/******************************************************************************/
/*** D E F I N I T I O N S ****************************************************/
/******************************************************************************/

#ifdef __cplusplus
extern  "C"
{
#endif

/**
   @addtogroup SYSTEMUTIL_RBTREE
  
   A red-black tree is a type of self-balancing binary search tree.
  
   This library provides a means to manage ordered sequences of elements, having the following properties:
   	- If the tree is not empty, a first and last element can be identified. In a tree having only
   	one element, that one element is both the first and last element.
   	- Each element that is not the last element has another element as its successor.
   	- Each element that is not the first element has a predecessor.
   	- No element is the predecessor or successor of more than one element.
   	- If one element is the successor of another, the other is necessarily the predecessor of the first.
   	- Each element is associated with a piece of information known as the key. The sequence is ordered
   	according to the relation imposed by the comparison function: the key of an element compares
   	greater than or equal to the key of its predecessor.
   	- If duplicate keys are present, then elements having the same key form a sub-sequence with no other
   	keys in it, which follows from the previous property. No additional ordering is imposed within such
   	sub-sequences.
  	- Each element is associated with arbitrary satellite data.
   
   This library has good worst-case running time for its operations and is efficient in practice:
   it can search, insert, and remove in O(log n) time, where n is the number of elements in the tree.
   
   @image html rbtree.png
   
   The number of elements that can be stored in a tree is limited; maximum number of entries in
   a tree is known as its capacity.
   
   @par Example Code
   @par
   In this example the node is dynamically allocated by SYSTEMUTIL
   through the allocation of the context provided (gContext). For details on
   contexts, refer to SYSTEMUTIL_CTX_ContextCreate().
   @code

   int32_t myKeyCompareFunc(const void *ref_entry_node, const void *curr_entry_node)
   {
      return (((uint32_t) ref_entry_node) - ((uint32_t) curr_entry_node));
   }

   SYSTEM_STATUS status;
   SYSTEMUTIL_RBTREE_Tree_t tree;
   SYSTEMUTIL_RBTREE_Node_t node;
   SYSTEMUTIL_CTX_Context gContext; // created by calling SYSTEMUTIL_CTX_ContextCreate()
   void *data;                      // pointer to client-specific data
   void *key;                       // pointer to the corresponding key

   // Initialise the library
   status = SYSTEMUTIL_RBTREE_Init();
   // Check that status is ok

   // Create the tree
   status = SYSTEMUTIL_RBTREE_Create(&tree,
                                     gContext,
                                     TREE_SIZE,           // arbitrary value
                                     myKeyCompareFunc);
   // Check that status is ok

   // Create a node and assign it a pointer to some specific data
   status = SYSTEMUTIL_RBTREE_NodeCreate(&node, gContext, data);
   // Check that status is ok

   // and insert it into the tree
   status = SYSTEMUTIL_RBTREE_Insert(tree, node, key);
   // Check that status is ok

   // Use the tree
   
   // Now remove the node from the tree
   status = SYSTEMUTIL_RBTREE_Remove(tree, node);
   // Check that status is ok

   // Destroy the node
   status = SYSTEMUTIL_RBTREE_NodeDestroy(node);
   // Check that status is ok

   // And finally destroy the tree
   status = SYSTEMUTIL_RBTREE_Destroy(tree);
   // Check that status is ok

   // Terminate the library
   status = SYSTEMUTIL_RBTREE_Term();
   // Check that status is ok

   @endcode

   @par
   In this example the node is client-supplied. For maximum efficiency when
   allocating a significant number of nodes, it is recommended to allocate the
   nodes through a MEMMAN fixed-size element allocator.
   @code

   int32_t myKeyCompareFunc(const void *ref_entry_node, const void *curr_entry_node)
   {
      return (((uint32_t) ref_entry_node) - ((uint32_t) curr_entry_node));
   }

   SYSTEM_STATUS status;
   SYSTEMUTIL_RBTREE_Tree_t tree;
   SYSTEMUTIL_RBTREE_Node_t node;
   SYSTEMUTIL_CTX_Context gContext;         // created by calling SYSTEMUTIL_CTX_ContextCreate()
   MEMMAN_API_MemoryPoolHandle *poolHandle; // memory pool of the client component
   MEMMAN_API_Allocator *ptAllocator;
   void *data;                              // pointer to client-specific data
   void *key;                               // pointer to the corresponding key


   // Initialise the library
   status = SYSTEMUTIL_RBTREE_Init();
   // Check that status is ok

   // Create the tree
   status = SYSTEMUTIL_RBTREE_Create(&tree,
                                     gContext,
                                     TREE_SIZE,           // arbitrary value
                                     myKeyCompareFunc);
   // Check that status is ok

   // Create a MEMMAN fixed size allocator dedicated to node allocation
   ptAllocator = MEMMAN_API_CreateAllocatorP(poolHandle,
                                             sizeof(struct SYSTEMUTIL_RBTREE_NodeTag),
                                             128,   // arbitrary value
                                             32);   // arbitrary value
   // Check that ptAllocator is not null

   // Allocate a node
   node = MEMMAN_API_AllocElementP(poolHandle, ptAllocator);
   // Check that node is not null

   // Initialize the node, assign it a pointer to some specific data
   status = SYSTEMUTIL_RBTREE_NodeInit(node, gContext, data);
   // Check that status is ok

   // and insert it into the tree
   status = SYSTEMUTIL_RBTREE_Insert(tree, node, key);
   // Check that status is ok

   // Use the tree
   
   // Now remove the node from the tree
   status = SYSTEMUTIL_RBTREE_Remove(tree, node);
   // Check that status is ok

   // Cleanup the node
   status = SYSTEMUTIL_RBTREE_NodeCleanup(node);
   // Check that status is ok

   // Free the node memory
   status = MEMMAN_API_FreeElementP(poolHandle, ptAllocator, node);
   // Check that status is ok

   // And finally destroy the tree
   status = SYSTEMUTIL_RBTREE_Destroy(tree);
   // Check that status is ok

   // Terminate the library
   status = SYSTEMUTIL_RBTREE_Term();
   // Check that status is ok

   @endcode

   @{
 */

/**
 * @brief Number of nodes in a tree
 */
    typedef uint32_t SYSTEMUTIL_RBTREE_Count_t;

/**
 * @brief Maximum number of nodes in a tree
 */
#define SYSTEMUTIL_RBTREE_NODECOUNTER_T_MAX ((SYSTEMUTIL_RBTREE_Count_t) ULONG_MAX)

/**
 * @brief Tree illegal value
 */
#define SYSTEMUTIL_RBTREE_TREE_ILLEGAL_VALUE ((SYSTEMUTIL_RBTREE_Tree_t) (NULL))

/**
 * @brief Tree node illegal value
 */
#define SYSTEMUTIL_RBTREE_NODE_ILLEGAL_VALUE ((SYSTEMUTIL_RBTREE_Node_t) (NULL))

/**
 * @brief Tree node type
 */
    typedef struct SYSTEMUTIL_RBTREE_NodeTag *SYSTEMUTIL_RBTREE_Node_t;

/**
 * @brief Tree type
 */
    typedef struct SYSTEMUTIL_RBTREE_TreeTag *SYSTEMUTIL_RBTREE_Tree_t;

/**
 * @brief Node comparison function pointer type, used for ordering tree nodes insertion.
 * 
 * @param[in]	new_key_node	pointer to a user key node.
 * @param[in]	tree_key_node	pointer to a key node within a tree that is being processed.
 *
 * @retval integer less than 0 if new_key_node is less that tree_key_node.
 * @retval integer equal to 0 if new_key_node is equal to tree_key_node.
 * @retval integer greater than 0 if new_key_node is greater that tree_key_node.
 *
 */
    typedef int32_t(*SYSTEMUTIL_RBTREE_NodeCompareFunc_t) (const void *new_key_node,
                                                           const void *tree_key_node);

/**
 * @brief Node processing function pointer type
 *
 * @param[in]	tree		pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	node		pointer to a node within the tree that is being processed.
 * @param[in]	user_data	pointer to user data.
 */
    typedef void (*SYSTEMUTIL_RBTREE_NodeProcessFunc_t) (SYSTEMUTIL_RBTREE_Tree_t tree,
                                                         SYSTEMUTIL_RBTREE_Node_t node,
                                                         void *user_data);

/******************************************************************************/
/*** I N T E R F A C E S ******************************************************/
/******************************************************************************/

/**
 * @brief	Initialize internal resources of SYSTEMUTIL_RBTREE library.
 * 
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Init(void);

/**
 * @brief	Finalize internal resources of SYSTEMUTIL_RBTREE library.
 * 
 * @pre		The library must have been initialized (see SYSTEMUTIL_RBTREE_Init()).
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Term(void);

/**
 * @brief	Dynamically allocate and initialize a tree object.
 *
 * @param[out]	tree	 pointer on a pointer to a new allocated tree object.
 * @param[in]	ctx	 pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]	maxcount maximum number of nodes that can be inserted in the tree.
 *                       If SYSTEMUTIL_RBTREE_NODECOUNTER_T_MAX, then the tree is 'unbounded'.
 * @param[in]	comp     pointer to a key node comparison function.
 *
 * @pre	A valid SYSTEMUTIL_CTX_Context object must be created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * 
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the SYSTEMUTIL context is not valid
 * 							(not created by SYSTEMUTIL_CTX_ContextCreate() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER	'maxcount' is zero.
 * @retval #SYSTEMUTIL_STATUS_NO_MEMORY		no more memory to create a new 'tree' instance.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Create(SYSTEMUTIL_RBTREE_Tree_t * tree,
                                                  SYSTEMUTIL_CTX_Context  ctx,
                                                  SYSTEMUTIL_RBTREE_Count_t maxcount,
                                                  SYSTEMUTIL_RBTREE_NodeCompareFunc_t comp);
/**
 * @brief	Free a dynamically allocated tree object. Removing the nodes
 * from the tree before deleting it is required.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' tree instance is not valid
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Destroy(SYSTEMUTIL_RBTREE_Tree_t tree);

/**
 * @brief    Remove all the nodes of the tree and destroy them at once.
 *
 * @param[in]    tree    pointer to the tree.
 *
 * @retval #SYSTEMUTIL_STATUS_OK            action successfully performed
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER        at least one of input parameter is a NULL pointer
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT    the 'dnode' node instance is not valid 
 *                             (not initialised by SYSTEMUTIL_RBTREE_NodeInit() function)
 *
 * Every node in the tree is removed from the tree and is then subject to the SYSTEMUTIL_RBTREE_NodeDestroy()
 * or SYSTEMUTIL_RBTREE_NodeCleanup() function.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_RemoveAndDestroyNodes(SYSTEMUTIL_RBTREE_Tree_t tree);

/**
 * @brief	Initialize a tree in the likeness of another tree.
 * 
 * @param[in]	source	 pointer to the source tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	template pointer to the template tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'source' and/or 'template' tree instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 * @retval #SYSTEMUTIL_STATUS_FAILED		internal library failure.
 *
 * @note	This function shall be called before SYSTEMUTIL_RBTREE_Merge()
 * 		SYSTEMUTIL_RBTREE_IsSimilar() shall return true after this call.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_InitLike(SYSTEMUTIL_RBTREE_Tree_t source,
                                                    SYSTEMUTIL_RBTREE_Tree_t template);

/**
 * @brief	Determine whether two trees are similar, have the same:
 * 			- comparison function,
 * 			- SYSTEMUTIL context instance,
 * 			- same status as to whether duplicates are allowed.
 *
 * @param[in]	left	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	right	pointer to a another tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[out]	check	pointer to a boolean value: true if trees are similar, otherwise false.
 * 
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'left' and/or 'right' tree instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 * @note	generally used with SYSTEMUTIL_RBTREE_Merge(), SYSTEMUTIL_RBTREE_InitLike().
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_IsSimilar(const SYSTEMUTIL_RBTREE_Tree_t left,
                                                     const SYSTEMUTIL_RBTREE_Tree_t right,
                                                     bool * check);

/**
 * @brief	Locate a node in the tree having the given key.
 * 		If the node is not found, a NULL a pointer is returned (rather than a pointer to the tree's nil sentinel node),
 * 		otherwise a pointer to the located node is returned.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	key	pointer to key object associated to a inserted node.
 *
 * @retval	node	a pointer to the located node is returned.
 * @retval	NULL	the node is not found.
 * @retval	NULL	at least one input parameter is a NULL pointer.
 */
    extern SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Lookup(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                             const void *key);

/**
 * @brief	Look for the node corresponding to the lowest key that is equal to or greater than the given key.  
 * 
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	key	key node object (see SYSTEMUTIL_RBTREE_NodeCreate()).
 * 
 * Suppose that pointer d refers to a tree whose registered comparison function performs lexico-
 * graphic comparisons on ordinary C strings, similar to strcmp. To iterate over all keys that begin with
 * the letter d, the following idiom can be used:
 *
 * @code
 *   SYSTEMUTIL_RBTREE_Tree_td;
 *   SYSTEMUTIL_RBTREE_Node_tn, *start, *end;
 *   
 *   start = SYSTEMUTIL_RBTREE_LowerBound(d, "d");
 *   end = SYSTEMUTIL_RBTREE_LowerBound(d, "e");
 *   
 *   for (n = start; n != end; n = SYSTEMUTIL_RBTREE_Next(d, n))
 *   {
 *        // n points to each node in turn whose key starts with 'd'
 *   }
 *   
 * @endcode
 * 
 * @note	If the tree is empty, or has keys which are all lower than "d", then both start and end shall be NULL pointers,
 * and the loop body will never execute since the two are equal.
 * 
 * Also note that if there are keys that begin with d and the tree's last node has a key that starts with d, 
 * then end is NULL, otherwise end points to the first key that doesn't begin with d.
 *
 * In both cases, the loop will terminate after processing the last d key, because 
 * SYSTEMUTIL_RBTREE_Next shall produce a pointer that is equal to end.

 *
 * @retval	node	pointer to the lowest node that is equal to or greater than the given key.
 * @retval	NULL	there is no such node.
 * @retval	NULL	at least one input parameter is a NULL pointer.
 */
    extern SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_LowerBound(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                                 const void *key);

/**
 * @brief	Look for the node corresponding to the greatest key that is equal to or lower than the given key.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	key	key node object (see SYSTEMUTIL_RBTREE_NodeCreate()).
 * 
 * The following idiom can be used to iterate over a sequence of duplicate keys without the overhead of
 * performing a full comparison before each iteration to detect the first non-matching key.
 *
 * @code
 * 
 *    SYSTEMUTIL_RBTREE_Tree_td;
 *    void *key;
 *    SYSTEMUTIL_RBTREE_Node_tn, *start, *end;
 *
 *    // ... Initialize d, and key. ...
 *    start = SYSTEMUTIL_RBTREE_LowerBound(d, key);
 *    end = SYSTEMUTIL_RBTREE_UpperBound(d, key);
 *
 *    // advance end to first non-matching key
 *    if (end != 0)
 *    {
 *          end = SYSTEMUTIL_RBTREE_Next(d, end);
 *    }
 *    else
 *    {
 *          end = start; // start == SYSTEMUTIL_RBTREE_First(d) in this case
 *    }
 *    for (n = start; n != end; n = SYSTEMUTIL_RBTREE_Next(d, n))
 *    {
 *          // n points to duplicate keys in turn
 *    }
 *
 * @endcode   
 * Immediately prior to the execution of the if statement, exactly one of the following conditions is true:
 *	- The key was found in the tree; start points to the first duplicate node and end points to the last.
 *	- The tree has only higher keys than the search key; start points to the first node in the tree and end is NULL.	
 *	- The tree has only lower keys than the search key; end points to the last node in the tree, and start is NULL.
 *	- The tree has both lower and higher keys; end and start point to two consecutive nodes, 
 *	respectively, such that the node pointed at by end has a lower key than the search key 
 *	and the node pointed at by start has a higher key.
 *	- The tree is empty; start and end are NULL.
 *	
 * The if statement ensures that if the tree contains no matching keys, and that start and end are equal,
 * and if the tree contains one or more matching keys, that end points to the first non-matching
 * node, or is NULL if there is no such node. Thus the loop performs correctly in all circumstances.
 *
 *
 * @retval	node	pointer to the greatest node that is equal to or lower than the given key.
 * @retval	NULL	there is no such node.
 * @retval	NULL	at least one input parameter is a NULL pointer.
 */
    extern SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_UpperBound(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                                 const void *key);

/**
 * @brief	Insert a node into the tree.
 * 		The node should have been initialized with a data field. All other fields are ignored.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	node	pointer to a newly created node (see SYSTEMUTIL_RBTREE_NodeCreate()).
 * @param[in]	key	pointer to a key that represent that new node.
 *
 * @note	Duplicate keys may be inserted into a tree only if the tree has been configured to permit
 * duplicate keys. If this is the case, it is also permissible to insert the same key more than once: 
 * the implementation shall not distinguish between distinct keys that are declared equal by a
 * correctly designed comparison function, and two key pointers that refer to the same key.
 * A program may modify a key or node that has been inserted into a tree, or cause the storage of
 * the key or the node to become invalid. However, any subsequent use of the tree invokes undefined
 * behavior, with the following exception: the data pointer stored within a node may be modified using the
 * SYSTEMUTIL_RBTREE_NodePut function.
 * 
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' tree instance is not valid
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'node' tree node instance is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_NodeCreate() function).
 * @retval #SYSTEMUTIL_STATUS_FULL			there is no more space to insert a new node.
 * @retval #SYSTEMUTIL_STATUS_FAILED		internal library failure.
 * @retval #SYSTEMUTIL_STATUS_ALREADY_DONE  the node is already in the tree.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Insert(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                  SYSTEMUTIL_RBTREE_Node_t node, const void *key);

/**
 * @brief	Remove the given node from the tree.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	rmnode	pointer to the node that shall be extracted from the tree.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' and/or 'rmnode' tree instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 * @retval #SYSTEMUTIL_STATUS_EMPTY			there is no node to extract in the tree.
 * @retval #SYSTEMUTIL_STATUS_FAILED		internal library failure.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Remove(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                  SYSTEMUTIL_RBTREE_Node_t rmnode);

/**
 * @brief	 Return the node with the lowest (leftmost) node.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 *
 * @retval	node	pointer to the lowest (leftmost) key.
 * @retval	NULL	the tree is empty (that is, SYSTEMUTIL_RBTREE_IsEmpty(tree) returns true).
 * @retval	NULL	at least one of the input parameters is a NULL pointer.
 */
    extern SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_First(SYSTEMUTIL_RBTREE_Tree_t tree);

/**
 * @brief	Return the node with the highest (rightmost) node.
 * 
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 *
 * @retval	pointer pointer to the highest (rightmost) key.
 * @retval	NULL	the tree is empty (that is, SYSTEMUTIL_RBTREE_IsEmpty(tree) returns true).
 * @retval	NULL	at least one of the input parameters is a NULL pointer.
 */
    extern SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Last(SYSTEMUTIL_RBTREE_Tree_t tree);

/**
 * @brief	Return the given node's successor node. 
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	curr	pointer to the current tree node.
 *
 * @retval	pointer pointer to the given node's successor node (the node which has the next key in the the left to right ordering).
 * @retval 	NULL	the node has no successor.
 * @retval	NULL	at least one of the input parameters is a NULL pointer.
 */
    extern SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Next(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                           SYSTEMUTIL_RBTREE_Node_t curr);

/**
 * @brief	Return the given node's predecessor node.
 * 
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	curr	pointer to the current tree node.
 *
 * @retval	pointer pointer to the given node's predecessor, in the key order.
 * @retval	nil	the nil sentinel node, if there is no predecessor.
 * @retval	NULL	at least one of the input parameters is a NULL pointer.
 */
    extern SYSTEMUTIL_RBTREE_Node_t SYSTEMUTIL_RBTREE_Prev(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                           SYSTEMUTIL_RBTREE_Node_t curr);

/**
 * @brief	Dynamically configures the given tree to support duplicate keys.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 *
 * @note	this call should be done when the tree is empty, and the change cannot be reverted.
 *  
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_AllowDupes(SYSTEMUTIL_RBTREE_Tree_t tree);

/**
 * @brief	Return a value which represents the number of nodes currently stored in the given tree.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[out]	count	number of inserted tree nodes.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' tree instance(s) is not valid .
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Count(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                 SYSTEMUTIL_RBTREE_Count_t * count);

/**
 * @brief	Check whether the given tree is empty.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[out]	check	pointer to a boolean value: true if tree is empty, otherwise false.
 *
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' tree instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_IsEmpty(SYSTEMUTIL_RBTREE_Tree_t tree, bool * check);

/**
 * @brief	Check whether the given tree is full.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[out]	check	pointer to a boolean value: true if tree is full, otherwise false.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' tree instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_IsFull(SYSTEMUTIL_RBTREE_Tree_t tree, bool * check);

/**
 * @brief	Determine whether the given node belongs the tree.
 *
 * @param[in]	tree	pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	node	pointer to a node instance created by calling SYSTEMUTIL_RBTREE_NodeCreate() function.
 * @param[out]	check	pointer to a boolean value: true if given 'node' is in the 'tree', otherwise false.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' tree instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_Create() function).
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'node' tree node instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_NodeCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Contains(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                    SYSTEMUTIL_RBTREE_Node_t node, bool * check);

/**
 * @brief	Dynamically allocate and initialize a tree node object.
 *
 * @param[in]	node	pointer on a pointer to a new allocated node object.
 * @param[in]	ctx	pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]	data	user satellite data attached to that node.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_NO_MEMORY		no more memory to create a new 'node' instance.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the SYSTEMUTIL context is not valid
 * 							(not created by SYSTEMUTIL_CTX_ContextCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeCreate(SYSTEMUTIL_RBTREE_Node_t * node,
                                                      SYSTEMUTIL_CTX_Context  ctx, void *data);

/**
 * @brief	Destroy a tree node object.
 *
 * @param[in]	dnode	pointer to a node object created by calling SYSTEMUTIL_RBTREE_NodeCreate() function.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'dnode' node instance is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_NodeCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeDestroy(SYSTEMUTIL_RBTREE_Node_t dnode);

/**
 * @brief	Initialise a client-supplied tree node object.
 *
 * @param[in]	node	pointer to the node object.
 * @param[in]	ctx	pointer to a SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate() function.
 * @param[in]	data	user satellite data attached to that node.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			    action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of input parameter is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the SYSTEMUTIL context is not valid
 * 							(not created by SYSTEMUTIL_CTX_ContextCreate() function).
 *
 * @warning Before freeing the node memory the client must call SYSTEMUTIL_RBTREE_NodeCleanup().
 * 
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeInit(SYSTEMUTIL_RBTREE_Node_t node,
                                                    SYSTEMUTIL_CTX_Context ctx, void *data);

/**
 * @brief	Destroy a tree node object previously initialised by SYSTEMUTIL_RBTREE_NodeInit().
 *
 * @param[in]	dnode	pointer to the node object.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			    action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of input parameter is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'dnode' node instance is not valid 
 * 							(not initialised by SYSTEMUTIL_RBTREE_NodeInit() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeCleanup(SYSTEMUTIL_RBTREE_Node_t dnode);

/**
 * @brief	Retrieve the data object associated with the given tree node.
 *
 * @param[in]	dnode	pointer to a node object created by calling SYSTEMUTIL_RBTREE_NodeCreate() function.
 *
 * @retval	node	pointer	to the data associated with the given node.
 * @retval	NULL	at least one of the input parameters is a NULL pointer.
 * @retval 	NULL	the 'dnode' instance has node been created by SYSTEMUTIL_RBTREE_NodeCreate() call.
 */
    extern void *SYSTEMUTIL_RBTREE_NodeGet(SYSTEMUTIL_RBTREE_Node_t dnode);

/**
 * @brief	Replace the data element associated with the tree node.
 *
 * @param[in]	dnode	pointer to a node object created by calling SYSTEMUTIL_RBTREE_NodeCreate() function.
 * @param[in]	data	pointer to the data element.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'dnode' node instance is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_NodeCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodePut(SYSTEMUTIL_RBTREE_Node_t dnode, void *data);

/**
 * @brief	Retrieves the key object associated with the given node.
 * 		A node acquires an associated key when it is inserted into a tree. 
 *
 * @param[in]	dnode	pointer to a node object created by calling SYSTEMUTIL_RBTREE_NodeCreate() function.
 *
 * @retval 	node	a pointer the key object associated with the given node.
 * @retval 	NULL	the 'dnode' instance has node been created by SYSTEMUTIL_RBTREE_NodeCreate() call.
 */
    extern const void *SYSTEMUTIL_RBTREE_NodeGetKey(SYSTEMUTIL_RBTREE_Node_t dnode);

/**
 * @brief	Report whether the given node currently belongs to some tree.
 *
 * @param[in]	dnode	pointer to a node object created by calling SYSTEMUTIL_RBTREE_NodeCreate() function.
 * @param[out]	check	pointer to a boolean value: true if 'dnode' belongs to a tree, otherwise false.
 *
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'dnode' tree node instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_NodeCreate() function).
 *
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_NodeIsInATree(SYSTEMUTIL_RBTREE_Node_t dnode,
                                                         bool * check);

/**
 * @brief	Iterate over the nodes of a tree, and for each node invokes a call back function.
 *
 * @param[in]	tree	  pointer to a tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	user_data pointer to user allocated data to use in the context of the callback.
 * @param[in]	function  callback function invoked for each traversed node.
 *
 * @warning	    The callback function, and any function invoked from the callback function, shall not destroy the
 * tree or make any modifications other than the insertion of new nodes, or the extraction of the subject node.
 * @warning     This method takes the lock of the tree, therefore it is not
 * possible to call a function that operates on the tree from the processing function.
 * 
 * @retval #SYSTEMUTIL_STATUS_OK			action successfully performed.
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_FAILED		internal library failure.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'tree' tree instance is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_NodeCreate() function).
 */
    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Process(SYSTEMUTIL_RBTREE_Tree_t tree,
                                                   void *user_data,
                                                   SYSTEMUTIL_RBTREE_NodeProcessFunc_t function);

/**
 * @brief	Merge two trees.
 *
 * @param[in]	dest	pointer to the destination tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 * @param[in]	source	pointer to the source tree instance created by calling SYSTEMUTIL_RBTREE_Create() function.
 *
 * @retval #SYSTEMUTIL_STATUS_NULL_POINTER		at least one of the input parameters is a NULL pointer.
 * @retval #SYSTEMUTIL_STATUS_FAILED		internal library failure.
 * @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT	the 'dest' and/or 'source' tree instance(s) is not valid 
 * 							(not created by SYSTEMUTIL_RBTREE_NodeCreate() function).
 */

    extern SYSTEM_STATUS SYSTEMUTIL_RBTREE_Merge(SYSTEMUTIL_RBTREE_Tree_t dest,
                                                 SYSTEMUTIL_RBTREE_Tree_t source);

    /**
     * @} 
     */
#ifdef __cplusplus
}
#endif

#endif
