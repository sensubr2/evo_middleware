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
 * @brief A doubly-linked list implementation
 */

#ifndef SYSTEMUTIL_DLIST_H_
#define SYSTEMUTIL_DLIST_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

#include <limits.h>
#include <stdint.h>
#ifdef CDI
#include <pthread.h>
#endif
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_dlist_private.h"

#ifdef __cplusplus
extern  "C"
{
#endif

/**
  * @addtogroup SYSTEMUTIL
  * \{
  */

/** @addtogroup SYSTEMUTIL_DLIST

    A doubly-linked list is a data structure  consisting in a sequence of nodes,
    each pointing to a previous and a next node. Each node contains a pointer to
    specific user data.

    @par Example Code
    @par
    In this example the node is dynamically allocated by SYSTEMUTIL
    through the allocation of the context provided (gContext). For details on
    contexts, refer to SYSTEMUTIL_CTX_ContextCreate().
    @code

    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list;
    SYSTEMUTIL_DLIST_ListNode_t lnode;
    SYSTEMUTIL_CTX_Context gContext; // created by calling SYSTEMUTIL_CTX_ContextCreate()
    void *data;                      // pointer to client-specific data

    // Initialise the library
    status = SYSTEMUTIL_DLIST_Init();
    // Check that status is ok

    // Create the list
    status = SYSTEMUTIL_DLIST_Create(&list, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);
    // Check that status is ok

    // Create a node and assign it a pointer to some specific data
    status = SYSTEMUTIL_DLIST_NodeCreate(&lnode, gContext, data);
    // Check that status is ok

    // and insert it at the end of the list
    status = SYSTEMUTIL_DLIST_Append(list, lnode);
    // Check that status is ok

    // Use the list
    
    // Now remove the node from the list
    status = SYSTEMUTIL_DLIST_Remove(list, lnode);
    // Check that status is ok

    // Destroy the node
    status = SYSTEMUTIL_DLIST_NodeDestroy(lnode);
    // Check that status is ok

    // And finally destroy the list
    status = SYSTEMUTIL_DLIST_Destroy(list);
    // Check that status is ok

    // Terminate the library
    status = SYSTEMUTIL_DLIST_Term();
    // Check that status is ok

    @endcode

    @par
    In this example the node is client-supplied. For maximum efficiency when
    allocating a significant number of nodes, it is recommended to allocate the
    nodes through a MEMMAN fixed-size element allocator.
    @code

    SYSTEM_STATUS status;
    SYSTEMUTIL_DLIST_List_t list;
    SYSTEMUTIL_DLIST_ListNode_t lnode;
    SYSTEMUTIL_CTX_Context gContext;         // created by calling SYSTEMUTIL_CTX_ContextCreate()
    MEMMAN_API_MemoryPoolHandle *poolHandle; // memory pool of the client component
    MEMMAN_API_Allocator *ptAllocator;
    void *data;                              // pointer to client-specific data

    // Initialise the library
    status = SYSTEMUTIL_DLIST_Init();
    // Check that status is ok

    // Create the list
    status = SYSTEMUTIL_DLIST_Create(&list, gContext, SYSTEMUTIL_DLIST_COUNT_T_MAX);

    // Create a MEMMAN fixed size allocator dedicated to node allocation
    ptAllocator = MEMMAN_API_CreateAllocatorP(poolHandle,
                                              sizeof(struct SYSTEMUTIL_DLIST_ListNodeTag),
                                              128,   // arbitrary value
                                              32);   // arbitrary value
    // Check that ptAllocator is not null

    // Allocate a node
    lnode = MEMMAN_API_AllocElementP(poolHandle, ptAllocator);
    // Check that lnode is not null

    // Initialize the node, assign it a pointer to some specific data
    status = SYSTEMUTIL_DLIST_NodeInit(lnode, gContext, data);
    // Check that status is ok

    // and insert it at the end of the list
    status = SYSTEMUTIL_DLIST_Append(list, lnode);
    // Check that status is ok

    // Use the list
    
    // Now remove the node from the list
    status = SYSTEMUTIL_DLIST_Remove(list, lnode);
    // Check that status is ok

    // Cleanup the node
    status = SYSTEMUTIL_DLIST_NodeCleanup(lnode);
    // Check that status is ok

    // Free the node memory
    status = MEMMAN_API_FreeElementP(poolHandle, ptAllocator, lnode);
    // Check that status is ok

    // And finally destroy the list
    status = SYSTEMUTIL_DLIST_Destroy(list);
    // Check that status is ok

    // Terminate the library
    status = SYSTEMUTIL_DLIST_Term();
    // Check that status is ok

    @endcode
  */

/** @{ */

/******************************************************************************/
/*** D E F I N I T I O N S ****************************************************/
/******************************************************************************/

/**
 * @brief SYSTEMUTIL_DLIST_Count_t
 */
    typedef uint32_t SYSTEMUTIL_DLIST_Count_t;

/**
 * @brief Maximum number of nodes in a list
 */
#define SYSTEMUTIL_DLIST_COUNT_T_MAX (SYSTEMUTIL_DLIST_Count_t) ULONG_MAX

/**
 * @brief List illegal value
 */
#define SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE ((SYSTEMUTIL_DLIST_List_t) (NULL))

/**
 * @brief List node illegal value
 */
#define SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE ((SYSTEMUTIL_DLIST_ListNode_t) (NULL))

/** 
 * @brief SYSTEMUTIL_DLIST Node type.
 */
    typedef struct SYSTEMUTIL_DLIST_ListNodeTag *SYSTEMUTIL_DLIST_ListNode_t;

/**
 * @brief SYSTEMUTIL_DLIST List type.
 */
    typedef struct SYSTEMUTIL_DLIST_ListTag *SYSTEMUTIL_DLIST_List_t;

/**   @brief SYSTEMUTIL_DLIST node data comparison function type.
      @param[in] dataLeft left argument.
      @param[in] dataRight right argument.

      @retval integer less than 0 if dataLeft is less that dataRight.
      @retval integer equal to 0 if dataLeft is equal to dataRight.
      @retval integer greater than 0 if dataLeft is greater that dataRight.
 */
    typedef int32_t(*SYSTEMUTIL_DLIST_NodeDataCompareFunc_t) (const void *dataLeft,
                                                              const void *dataRight);


/**   @brief SYSTEMUTIL_DLIST_Find comparison function type.
      @param[in] data   node data to be compared.
      @param[in] key    user defined key to be used in comparison function.

      @retval 0 when the node data matches the key.
 */    
    typedef int32_t(*SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) (const void *data, const void *key);


/**   @brief SYSTEMUTIL_DLIST node data comparison function type with user data.
      @param[in] dataLeft left argument.
      @param[in] dataRight right argument.
      @param[in] user_data user data that could be used in comparison function.

      @retval integer less than 0 if dataLeft is less that dataRight.
      @retval integer equal to 0 if dataLeft is equal to dataRight.
      @retval integer greater than 0 if dataLeft is greater that dataRight.
 */
    typedef int32_t(* SYSTEMUTIL_DLIST_NodeDataCompareFuncWithUserData_t )(const void *dataLeft, const void *dataRight, uint32_t user_data);


/**   @brief SYSTEMUTIL_DLIST_Find comparison function type.
      @param[in] data   node data to be compared.
      @param[in] key    user defined key to be used in comparison function.
      @param[in] user_data user data that could be used in comparison function.

      @retval 0 when the list node data matches the key.
 */   
    typedef int32_t(*SYSTEMUTIL_DLIST_NodeDataMatchKeyFuncWithUserData_t) (const void *data, const void *key, uint32_t user_data);


/**   @brief SYSTEMUTIL_DLIST list processing function type.
      @param[in] list pointer to the list.
      @param[in] list pointer to the current node to process.
      @param[in] context pointer to specific data needed for processing.
 */
    typedef void (*SYSTEMUTIL_DLIST_ProcessFunc_t) (SYSTEMUTIL_DLIST_List_t list,
                                                    SYSTEMUTIL_DLIST_ListNode_t lnode,
                                                    void *context);

/******************************************************************************/
/*** I N T E R F A C E S ******************************************************/
/******************************************************************************/

/**   @brief Initialise SYSTEMUTIL_DLIST library.
      @retval #SYSTEMUTIL_STATUS_OK
*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Init(void);

/**   @brief Terminate SYSTEMUTIL_DLIST library.
      @retval #SYSTEMUTIL_STATUS_OK
*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Term(void);

/**   @brief Create a list node.
      @param[out] lnode pointer to the created node.
      @param[in] ctx pointer to a valid SYSTEMUTIL context created by
                 calling SYSTEMUTIL_CTX_ContextCreate() .
      @param[in] data pointer to the node data.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one of the parameters is a null pointer.
      @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
      @retval #SYSTEMUTIL_STATUS_NO_MEMORY not enough memory.

      @pre A valid SYSTEMUTIL_CTX_Context object must be created by calling SYSTEMUTIL_CTX_ContextCreate().

  Dynamically allocate a list node and assign it the given piece of data.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCreate(SYSTEMUTIL_DLIST_ListNode_t * lnode,
                                              SYSTEMUTIL_CTX_Context ctx, void *data);

/**   @brief Destroy a dynamically allocated node.
      @param[in] lnode node to destroy.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER lnode is a null pointer.
      @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid node.
      @retval #SYSTEMUTIL_STATUS_IN_USE the node is still in a list.

  Destroy a dynamically allocated node.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeDestroy(SYSTEMUTIL_DLIST_ListNode_t lnode);

/**   @brief Initialise a static client-supplied node and assign it the given data.
      @param[in] lnode pointer to the node.
      @param[in] ctx pointer to a valid SYSTEMUTIL context created by calling SYSTEMUTIL_CTX_ContextCreate().
      @param[in] data pointer to the node data.

      @retval #SYSTEMUTIL_STATUS_OK action successfully performed.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one of the parameters is a NULL pointer.
      @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT the SYSTEMUTIL context is not valid
  							(not created by SYSTEMUTIL_CTX_ContextCreate() function).
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE the node is already initialised.
 
      @pre A valid SYSTEMUTIL_CTX_Context object must be created by calling SYSTEMUTIL_CTX_ContextCreate().

      @warning Before freeing the node memory the client must call SYSTEMUTIL_DLIST_NodeCleanup().

  Initialise a static client-supplied node and assign it the given data.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeInit(SYSTEMUTIL_DLIST_ListNode_t lnode,
                                            SYSTEMUTIL_CTX_Context ctx, void *data);

/**   @brief Cleanup a static node previously initialised by SYSTEMUTIL_DLIST_NodeInit().
      @param[in] lnode pointer to the node to cleanup.
      
      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER lnode is a null pointer.
      @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid node.
      @retval #SYSTEMUTIL_STATUS_IN_USE the node is still in a list.

  Cleanup a static node previously initialised by SYSTEMUTIL_DLIST_NodeInit().

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCleanup(SYSTEMUTIL_DLIST_ListNode_t lnode);

/**   @brief Associate a data item with a given node.
      @param[in] lnode node to associate the data item to.
      @param[in] data data item.

      @retval #SYSTEMUTIL_STATUS_OK successful.

  Associate a data item with a given node.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_ListNode_t lnode, void *data);

/**   @brief Retrieve the data item associated with a node.
      @param[in] lnode node the data item is associated to.

      @retval #SYSTEMUTIL_STATUS_OK successful.

  Retrieve the data item associated with a node.

*/
    void   *SYSTEMUTIL_DLIST_NodeGet(SYSTEMUTIL_DLIST_ListNode_t lnode);

/**   @brief Check if a node is in a list.
      @param[in] lnode candidate node.
      @param[out] result true if the node is in some list, otherwise false.
      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Check if a node is in a list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeIsInAList(SYSTEMUTIL_DLIST_ListNode_t lnode, bool * result);

/**   @brief Dynamically allocate a list object.
      @param[in] list pointer to the list.
      @param[in] ctx pointer to a valid SYSTEMUTIL context created by
                 calling SYSTEMUTIL_CTX_ContextCreate() .
      @param[in] maxcount maximum number of elements in the list.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER maxcount is less than 1.
      @retval #SYSTEMUTIL_STATUS_NO_MEMORY not enough memory.

      @pre A valid SYSTEMUTIL_CTX_Context object must be created by calling SYSTEMUTIL_CTX_ContextCreate().

  Dynamically allocate a list object, and initialise it so that
  it is a valid empty list. If the list is to be 'unbounded', the maxcount
  should be specified as SYSTEMUTIL_DLIST_COUNT_T_MAX, or, alternately, as -1.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Create(SYSTEMUTIL_DLIST_List_t * list,
                                          SYSTEMUTIL_CTX_Context ctx,
                                          SYSTEMUTIL_DLIST_Count_t maxcount);

/**   @brief Destroy a dynamically allocated list object.
      @param[in] list pointer to the list object.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER list is a null pointer.
      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid list.
      @retval #SYSTEMUTIL_STATUS_NOT_EMPTY list not empty.

      @pre The client must remove the nodes first.

  Destroy a dynamically allocated list object.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Destroy(SYSTEMUTIL_DLIST_List_t list);

/**   @brief Free all the nodes of a list.
      @param[in] list pointer to the list object.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER list is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FAILED the list contained an invalid node.

      @warning This operation will fail on a list which contains client-supplied static nodes,
               i.e. not created with SYSTEMUTIL_DLIST_Create().

  Free all of the nodes of a list. After this call, the list is empty.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_DestroyNodes(SYSTEMUTIL_DLIST_List_t list);

/**   @brief Retrieve the count of nodes in a list.
      @param[in] list pointer to the list object.
      @param[out] result the count of nodes.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Retrieve the count of nodes in a list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Count(SYSTEMUTIL_DLIST_List_t list,
                                         SYSTEMUTIL_DLIST_Count_t * result);

/**   @brief Check if a list is empty.
      @param[in] list pointer to the list object.
      @param[out] result true if the list is empty, false if not.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Check if a list is empty.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_IsEmpty(SYSTEMUTIL_DLIST_List_t list, bool * result);

/**   @brief Check if a list is full.
      @param[in] list pointer to the list object.
      @param[out] result true if the list is full, false otherwise.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Check if a list is full. Permitted only on bounded lists. 

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_IsFull(SYSTEMUTIL_DLIST_List_t list, bool * result);

/**   @brief Determine whether a given list contains a given node.
      @param[in] list pointer to the list object.
      @param[in] node pointer to the node.
      @param[out] result true if the list contains the node, false otherwise.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Determine whether the given list contains the given node. According to
  this function, a list does not contain its nilnode.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Contains(SYSTEMUTIL_DLIST_List_t list,
                                            SYSTEMUTIL_DLIST_ListNode_t node, bool * result);

/**   @brief Add a given node at the end of a list.
      @param[in] list pointer to the list object.
      @param[in] node pointer to the node.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FULL list is full.

      @retval #SYSTEMUTIL_STATUS_IN_USE node already belongs to another list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE node is already in list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

  Add a given node at the end of a list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Append(SYSTEMUTIL_DLIST_List_t list,
                                          SYSTEMUTIL_DLIST_ListNode_t node);

/**   @brief Add a given node at the beginning of a list.
      @param[in] list pointer to the list object.
      @param[in] node pointer to the node.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FULL list is full.

      @retval #SYSTEMUTIL_STATUS_IN_USE node already belongs to another list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE node is already in list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

  Add a given node at the beginning of a list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Prepend(SYSTEMUTIL_DLIST_List_t list,
                                           SYSTEMUTIL_DLIST_ListNode_t node);

/**   @brief Insert a node before a given node.
      @param[in,out] list pointer to the list object.
      @param[in,out] newNode new node to insert.
      @param[in,out] thisNode before which to insert the new node.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FULL list is full.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER thisNode does not belong to list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_IN_USE newNode already belongs to another list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE newNode is already in list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

  Insert the node 'newNode' into the list immediately before node 'thisNode'.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertBefore(SYSTEMUTIL_DLIST_List_t list,
                                                SYSTEMUTIL_DLIST_ListNode_t newNode,
                                                SYSTEMUTIL_DLIST_ListNode_t thisNode);

/**   @brief Insert a node after a given node.
      @param[in,out] list pointer to the list object.
      @param[in,out] newNode new node to insert.
      @param[in,out] thisNode after which to insert the new node.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FULL list is full.
      @retval #SYSTEMUTIL_STATUS_IN_USE newNode already belongs to another list.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER thisNode does not belong to list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_IN_USE newNode already belongs to another list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE newNode is already in list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

  Insert the node 'newNode' into the list immediately after node 'thisNode'.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertAfter(SYSTEMUTIL_DLIST_List_t list,
                                               SYSTEMUTIL_DLIST_ListNode_t newNode,
                                               SYSTEMUTIL_DLIST_ListNode_t thisNode);

/**
      @brief Insert a node into a list, using a given comparison function to determine its position.
 
      @param[in] list pointer to the list object.
      @param[in] node pointer to the node.
      @param[in] compare comparison function.
 
      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FULL list is full.
      @retval #SYSTEMUTIL_STATUS_IN_USE newNode already belongs to another list.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER thisNode does not belong to list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_IN_USE newNode already belongs to another list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE newNode is already in list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

      @pre The list must be sorted.
      
  Insert a node into a list, using a given comparison function to determine its position.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertSorted(SYSTEMUTIL_DLIST_List_t list,
                                                SYSTEMUTIL_DLIST_ListNode_t node,
                                                SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare);

/**
      @brief Insert a node into a list, using a given comparison function to determine its position. Duplicate elements are not allowed.

      @param[in] list pointer to the list object.
      @param[in] node pointer to the node.
      @param[in] compare comparison function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE if the comparison function returns zero.
      @retval #SYSTEMUTIL_STATUS_FULL list is full.
      @retval #SYSTEMUTIL_STATUS_IN_USE newNode already belongs to another list.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER thisNode does not belong to list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_IN_USE newNode already belongs to another list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
      @retval #SYSTEMUTIL_STATUS_ALREADY_DONE newNode is already in list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

      @pre The list must be sorted.
*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertSortedNoDupes(SYSTEMUTIL_DLIST_List_t list,
            SYSTEMUTIL_DLIST_ListNode_t node,
            SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare);

/**   @brief Retrieve the first node of a list.
      @param[in] list pointer to the list object.

      @retval pointer a pointer to the first node.
      @retval NULL if there is none.

  Retrieve the first node of a list.

*/
    SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_First(SYSTEMUTIL_DLIST_List_t list);

/**   @brief Retrieve the last node of a list.
      @param[in] list pointer to the list object.

      @retval pointer a pointer to the last node.
      @retval NULL if there is none.

  Retrieve the last node of a list.

*/
    SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Last(SYSTEMUTIL_DLIST_List_t list);

/**   @brief Retrieve a node's successor.
      @param[in] list pointer to the list object.
      @param[in] node pointer to the node.

      @retval pointer a pointer to the successor.
      @retval NULL if there is none.

  Retrieve a node's successor. If there is no successor, NULL is returned.

*/
    SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Next(SYSTEMUTIL_DLIST_List_t list,
                                                      SYSTEMUTIL_DLIST_ListNode_t node);

/**   @brief Retrieve a node's predecessor.
      @param[in] list pointer to the list object.
      @param[in] node pointer to the node.

      @retval pointer a pointer to the predecessor.
      @retval NULL if there is none.

  Retrieve a node's predecessor. If there is no predecessor, NULL is returned.

*/
    SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Prev(SYSTEMUTIL_DLIST_List_t list,
                                                      SYSTEMUTIL_DLIST_ListNode_t node);

/**   @brief Remove the first node from a list.
      @param[in] list pointer to the list object.
      @param[out] lnode first node of the list.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Remove the first node from a list and return it.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveFirst(SYSTEMUTIL_DLIST_List_t list,
                                               SYSTEMUTIL_DLIST_ListNode_t * lnode);

/**   @brief Remove the last node from a list.
      @param[in] list pointer to the list object.
      @param[out] lnode last node of the list.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Remove the last node from a list and return it.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveLast(SYSTEMUTIL_DLIST_List_t list,
                                              SYSTEMUTIL_DLIST_ListNode_t * lnode);

/**   @brief Remove a given node from a list.
      @param[in] list pointer to the list object.
      @param[in] del node to remove.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER del does not belong to list
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

  Remove a given node from a list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Remove(SYSTEMUTIL_DLIST_List_t list,
                                          SYSTEMUTIL_DLIST_ListNode_t del);

/**   @brief Process the nodes of a list.
      @param[in] list pointer to the list object.
      @param[in] context context pointer.
      @param[in] function processing function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER the callback function has
              removed the next node
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT)

      @warning This method takes the lock of the list, therefore it is not
               possible to call a function that operates on the list from
               the processing function.

  For each node in the list, execute the given function. The list,
  current node and the given context pointer are passed on each
  call to the function.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Process(SYSTEMUTIL_DLIST_List_t list, void *context,
                                           SYSTEMUTIL_DLIST_ProcessFunc_t function);

/**   @brief Verify a list.
      @param[in] list pointer to the list object.
      
      @retval #SYSTEMUTIL_STATUS_OK the list is ok.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER list is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FAILED the list is not ok.

  Verify a list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Verify(SYSTEMUTIL_DLIST_List_t list);

/**   @brief Split a trailing part of a list and append it to another list.
      @param[in] dest destination list.
      @param[in] source source list.
      @param[in] first first element of the part to extract from source list.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FAILED internal error.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER first does not belong to source
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

  Split off a trailing sequence of nodes from the source list and relocate
  them to the tail of the destination list. The trailing sequence begins
  with node 'first' and terminates with the last node of the source
  list. The nodes are added to the end of the new list in their original
  order.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Transfer(SYSTEMUTIL_DLIST_List_t dest,
                                            SYSTEMUTIL_DLIST_List_t source,
                                            SYSTEMUTIL_DLIST_ListNode_t first);

/**   @brief Extract a part of a list and append it to another list.
      @param[in] dest destination list.
      @param[in] source source list.
      @param[in] first first element of the slice to extract from source list.
      @param[in] last last element of the slice to extract from source list.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FAILED internal error.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER first or last does not belong to source
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

  A more generalized variant of SYSTEMUTIL_DLIST_Transfer(). This one removes a
  'slice' from the source list and appends it to the destination
  list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Extract(SYSTEMUTIL_DLIST_List_t dest,
                                           SYSTEMUTIL_DLIST_List_t source,
                                           SYSTEMUTIL_DLIST_ListNode_t first,
                                           SYSTEMUTIL_DLIST_ListNode_t last);

/**   @brief Merge a source list to a destination list.
      @param[in] dest destination list.
      @param[in] source source list.
      @param[in] compare comparison function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FULL dest is full or almost full.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER first or last does not belong to source
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

      @pre the lists must be sorted.

  Merge a source list to a destination list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Merge(SYSTEMUTIL_DLIST_List_t dest,
                                         SYSTEMUTIL_DLIST_List_t source,
                                         SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare);


/**   @brief Merge a source list to a destination list with user data.
      @param[in] dest destination list.
      @param[in] source source list.
      @param[in] compare comparison function.
      @param[in] user_data user data that could be used in comparison function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FULL dest is full or almost full.

      @retval #SYSTEMUTIL_STATUS_INVALID_PARAMETER first or last does not belong to source
              (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).

      @pre the lists must be sorted.

  Merge a source list to a destination list.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_MergeWithUserData(SYSTEMUTIL_DLIST_List_t dest,
            SYSTEMUTIL_DLIST_List_t source,
            SYSTEMUTIL_DLIST_NodeDataCompareFuncWithUserData_t compare,
            uint32_t user_data);


/**   @brief Sort a list.
      @param[in] list the list to sort.
      @param[in] compare comparison function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FAILED internal error.

  Sort a list, using the client-provided comparison function.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_Sort(SYSTEMUTIL_DLIST_List_t list,
                                        SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare);

/**   @brief Sort a list with user data.
      @param[in] list the list to sort.
      @param[in] compare comparison function.
      @param[in] user_data user data that could be used in comparison function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
      @retval #SYSTEMUTIL_STATUS_FAILED internal error.

  Sort a list, using the client-provided comparison function.

 */
    SYSTEM_STATUS SYSTEMUTIL_DLIST_SortWithUserData(SYSTEMUTIL_DLIST_List_t list,
            SYSTEMUTIL_DLIST_NodeDataCompareFuncWithUserData_t compare,
            uint32_t user_data);

/**   @brief Find a node in a list.
      @param[in] list the list.
      @param[in] key key on which to perform the search.
      @param[in] compare comparison function.

      @retval pointer a pointer to the node.
      @retval NULL if the node is not found.

  Find a node in a list according to a key, using the client-provided comparison
  function.

*/
    SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Find(SYSTEMUTIL_DLIST_List_t list,
            const void *key,
            SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t compare);


/**   @brief Find a node in a list with user data.
      @param[in] list the list.
      @param[in] key key on which to perform the search.
      @param[in] compare comparison function.
      @param[in] user_data user data that could be used in comparison function.

      @retval pointer a pointer to the node.
      @retval NULL if the node is not found.

  Find a node in a list according to a key, using the client-provided comparison
  function.

*/
    SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_FindWithUserData(SYSTEMUTIL_DLIST_List_t list,
            const void *key,
            SYSTEMUTIL_DLIST_NodeDataMatchKeyFuncWithUserData_t compare,
            uint32_t user_data);


/**   @brief Determine whether a list is sorted.
      @param[in] list the list.
      @param[in] compare comparison function.
      @param[out] result true if the list is in sorted order, false otherwise.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Determine whether a list is sorted, using the client-provided comparison
  function.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_IsSorted(SYSTEMUTIL_DLIST_List_t list,
                                            SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare,
                                            bool * result);

    /**   @brief Determine whether a list is sorted with user data.
      @param[in] list the list.
      @param[in] compare comparison function.
      @param[out] result true if the list is in sorted order, false otherwise.
      @param[in] user_data user data that could be used in comparison function.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Determine whether a list is sorted, using the client-provided comparison
  function.

     */
    SYSTEM_STATUS SYSTEMUTIL_DLIST_IsSortedWithUserData(SYSTEMUTIL_DLIST_List_t list,
            SYSTEMUTIL_DLIST_NodeDataCompareFuncWithUserData_t compare,
            bool * result,
            uint32_t user_data);


/** @} */

/** 
  * \}
  */


#ifdef __cplusplus
};
#endif

#endif         /* SYSTEMUTIL_DLIST_H_ */
