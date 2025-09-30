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
* File Name        : systemutil_dlist.h
* Author           : Sairam G
* Originated       : 15/11/2012 06:00 PM
*
* Description      : Dlist Interfaces
*
******************************************************************************/
#ifndef SYSTEMUTIL_DLIST_H_
#define SYSTEMUTIL_DLIST_H_

/******************************************************************************/
/*** I N C L U D E S **********************************************************/
/******************************************************************************/

/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <limits.h>
#include <stdint.h>
#ifdef CDI
#include <pthread.h>
#endif
#include <stdbool.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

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
typedef struct _SYSTEMUTIL_DLIST_LIST_NODE_TAG_ *SYSTEMUTIL_DLIST_ListNode_t;

/**
 * @brief SYSTEMUTIL_DLIST List type.
 */
typedef struct _SYSTEMUTIL_DLIST_LIST_TAG_ *SYSTEMUTIL_DLIST_List_t;

/**   @brief SYSTEMUTIL_DLIST_Find comparison function type.
      @param[in] data   node data to be compared.
      @param[in] key    user defined key to be used in comparison function.

      @retval 0 when the node data matches the key.
 */
typedef int32_t(*SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) (const void *data, const void *key);

/**   @brief SYSTEMUTIL_DLIST list processing function type.
      @param[in] list pointer to the list.
      @param[in] list pointer to the current node to process.
      @param[in] context pointer to specific data needed for processing.
 */
    typedef void (*SYSTEMUTIL_DLIST_ProcessFunc_t) (SYSTEMUTIL_DLIST_List_t list,
                                                    SYSTEMUTIL_DLIST_ListNode_t lnode,
                                                    void *context);

/**   @brief SYSTEMUTIL_DLIST node data comparison function type.
      @param[in] dataLeft left argument.
      @param[in] dataRight right argument.

      @retval integer less than 0 if dataLeft is less that dataRight.
      @retval integer equal to 0 if dataLeft is equal to dataRight.
      @retval integer greater than 0 if dataLeft is greater that dataRight.
 */
typedef int32_t(*SYSTEMUTIL_DLIST_NodeDataCompareFunc_t) (const void *dataLeft,
                                                              const void *dataRight);

/******************************************************************************
 *** DLIST I N T E R F A C E S ************************************************
 ******************************************************************************/

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Init
 *****************************************************************************/
 /*!
 *  \brief         Initializes DIAG and Registers with DIAG
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_FAILED if Diag init or registration fails
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Init(void);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Term
 *****************************************************************************/
 /*!
 *  \brief         Terminates DIAG
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_FAILED if Diag init or registration fails
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Term(void);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Create
 *****************************************************************************/
 /*!
 *  \brief          Dynamically allocate a list object.
 *                  Dynamically allocate a list object, and initialise it so that
 *                  it is a valid empty list. If the list is to be 'unbounded',
 *                  the maxcount should be specified as
 *                  SYSTEMUTIL_DLIST_COUNT_T_MAX, or, alternately, as -1.
 *
 *  \param[in]      list - pointer to the list.
 *  \param[in]      ctx - pointer to a valid SYSTEMUTIL context created by
 *                      calling SYSTEMUTIL_CTX_ContextCreate() .
 *  \param[in]      maxcount - maximum number of elements in the list.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is
 *                      a null pointer.
 *                  SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *                  SYSTEMUTIL_STATUS_INVALID_PARAMETER max_count is less than 1.
 *                  SYSTEMUTIL_STATUS_NO_MEMORY not enough memory.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Create(SYSTEMUTIL_DLIST_List_t * list,
                                      SYSTEMUTIL_CTX_Context ctx,
                                      SYSTEMUTIL_DLIST_Count_t max_count);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Destroy
 *****************************************************************************/
 /*!
 *  \brief          Destroy a dynamically allocated list object.
 *
 *  \param[in]      list - pointer to the list object.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER list is a null pointer.
 *                  SYSTEMUTIL_STATUS_INVALID_PARAMETER invalid list.
 *                  SYSTEMUTIL_STATUS_NOT_EMPTY list not empty.
 *
 *  \pre            The client must remove the nodes first.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Destroy(SYSTEMUTIL_DLIST_List_t list);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_DestroyNodes
 *****************************************************************************/
 /*!
 *  \brief          Free all of the nodes of a list. After this call,
 *                      the list is empty.
 *
 *  \param[in]      list - pointer to the list object.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER list is a null pointer.
 *                  SYSTEMUTIL_STATUS_FAILED the list contained an invalid node.
 *
 *  \warning        This operation will fail on a list which contains
 *                  client-supplied static nodes, i.e. not created with
 *                  SYSTEMUTIL_DLIST_Create()
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_DestroyNodes(SYSTEMUTIL_DLIST_List_t  list);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_InsertAfter
 *****************************************************************************/
 /*!
 *  \brief          Insert the node 'new_node' into the list immediately after
 *                  node 'current_node'.
 *
 *  \param[in,out]  list - pointer to the list object.
 *  \param[in,out]  new_node - new node to insert.
 *  \param[in,out]  current_code - after which to insert the new node.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *                  SYSTEMUTIL_STATUS_FULL list is full.
 *                  SYSTEMUTIL_STATUS_IN_USE new_node already belongs to another
 *                      list.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertAfter(SYSTEMUTIL_DLIST_List_t  list,
                                           SYSTEMUTIL_DLIST_ListNode_t  new_node,
                                           SYSTEMUTIL_DLIST_ListNode_t  current_node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_InsertBefore
 *****************************************************************************/
 /*!
 *  \brief          Insert the node 'new_node' into the list immediately before
 *                  node 'current_node'.
 *
 *  \param[in,out]  list - pointer to the list object.
 *  \param[in,out]  new_node - new node to insert.
 *  \param[in,out]  current_code - before which to insert the new node.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *                  SYSTEMUTIL_STATUS_FULL list is full.
 *                  SYSTEMUTIL_STATUS_IN_USE new_node already belongs to another
 *                      list.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertBefore(SYSTEMUTIL_DLIST_List_t  list,
                                            SYSTEMUTIL_DLIST_ListNode_t  new_node,
                                            SYSTEMUTIL_DLIST_ListNode_t  current_node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Remove
 *****************************************************************************/
 /*!
 *  \brief          Remove the given node from the list.
 *
 *  \param[in,out]  list - pointer to the list object.
 *  \param[in,out]  del_node - node to delete.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *                  SYSTEMUTIL_STATUS_FULL list is full.
 *                  SYSTEMUTIL_STATUS_IN_USE new_node already belongs to another
 *                      list.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Remove(SYSTEMUTIL_DLIST_List_t list,
                                      SYSTEMUTIL_DLIST_ListNode_t del_node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Process
 *****************************************************************************/
/*!
 *  \brief          For each node in the list, execute the given function. The list,
 *                  current node and the given context pointer are passed on each
 *                  call to the function.
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[in]      context - context pointer.
 *  \param[in]      function -  processing function.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 *
 *
 *
 *  \warning        This method takes the lock of the list, therefore it is not
 *                  possible to call a function that operates on the list from
 *                  the processing function.
 *
 *****************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_DLIST_Process(SYSTEMUTIL_DLIST_List_t list,
                                       void *context,
                                       SYSTEMUTIL_DLIST_ProcessFunc_t function);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Transfer
 *****************************************************************************/
 /*!
 *  \brief          Split a trailing part of a list and append it to another list.
 *
 *  \param[in]      dest - destination list.
 *  \param[in]      source - source list.
 *  \param[in]      first - first element of the part to extract from source list.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one of the
 *                      parameters is a null pointer.
 *                  SYSTEMUTIL_STATUS_FAILED internal error.
 *                  SYSTEMUTIL_STATUS_INVALID_PARAMETER first does not belong to source
 *                  (disabled when compiled with SYSTEMUTIL_TRUSTED_CLIENT).
 *
 *  Split off a trailing sequence of nodes from the source list and relocate
 *  them to the tail of the destination list. The trailing sequence begins
 *  with node 'first' and terminates with the last node of the source
 *  list. The nodes are added to the end of the new list in their original
 *  order.
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Transfer(SYSTEMUTIL_DLIST_List_t dest,
                                            SYSTEMUTIL_DLIST_List_t source,
                                            SYSTEMUTIL_DLIST_ListNode_t first);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_NodeCreate
 *****************************************************************************/
 /*!
 *  \brief          Dynamically allocate a list node and assign it the given
 *                      piece of data.
 *
 *  \param[out]     node - pointer to the created node.
 *  \param[in]      ctx - pointer to a valid SYSTEMUTIL context created by
 *                      calling SYSTEMUTIL_CTX_ContextCreate() .
 *  \param[in]      data - pointer to the node data.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one of the
 *                      parameters is a null pointer.
 *                  SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *                  SYSTEMUTIL_STATUS_NO_MEMORY not enough memory.
 *
 *  \pre            A valid SYSTEMUTIL_CTX_Context object must be created by
 *                      calling SYSTEMUTIL_CTX_ContextCreate().
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCreate(SYSTEMUTIL_DLIST_ListNode_t *node,
                                          SYSTEMUTIL_CTX_Context  ctx,
                                          void *data);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_NodeDestroy
 *****************************************************************************/
 /*!
 *  \brief          Destroy a dynamically allocated node.
 *
 *  \param[in]      node - node to be Destroy.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER node is a null pointer.
 *                  SYSTEMUTIL_STATUS_IN_USE the node is still in a list.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeDestroy(SYSTEMUTIL_DLIST_ListNode_t node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Contains
 *****************************************************************************/
 /*!
 *  \brief          Determine whether the given list contains the given node.
 *                  According to this function, a list does not contain its nilnode.
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[in]      node - pointer to the node.
 *  \param[out]     result - true if the list contains the node, false otherwise.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is
 *                      a null pointer.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Contains(SYSTEMUTIL_DLIST_List_t list,
                                        SYSTEMUTIL_DLIST_ListNode_t node,
                                        bool *result);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Find
 *****************************************************************************/
 /*!
 *  \brief          Find a node in a list according to a key, using the
 *                      client-provided comparison function.
 *
 *  \param[in]      list - the list.
 *  \param[in]      key - key on which to perform the search.
 *  \param[in]      match - comparison function.
 *
 *  \return         pointer - a pointer to the node.
 *                  NULL - if the node is not found.
 *
 *****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Find(SYSTEMUTIL_DLIST_List_t list,
                                                  const void *key,
                                                  SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t match);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_IsEmpty
 *****************************************************************************/
 /*!
 *  \brief          Check if a list is empty.
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[out]     result - true if the list is empty, false if not.
 *
 *  \return         SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_IsEmpty(SYSTEMUTIL_DLIST_List_t  list,
                                       bool *result);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_IsFull
 *****************************************************************************/
 /*!
 *  \brief          Check if a list is full. Permitted only on bounded lists.
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[out]     result - true if the list is full, false if not.
 *
 *  \return         SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_IsFull(SYSTEMUTIL_DLIST_List_t  list, bool * result);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Append
 *****************************************************************************/
 /*!
 *  \brief          Add the given node at the end of the list
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[in]      node - pointer to the node.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *                  SYSTEMUTIL_STATUS_FULL list is full.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Append(SYSTEMUTIL_DLIST_List_t list,
                                      SYSTEMUTIL_DLIST_ListNode_t node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Prepend
 *****************************************************************************/
 /*!
 *  \brief          Add a given node at the beginning of a list.
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[in]      node - pointer to the node.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *                  SYSTEMUTIL_STATUS_FULL list is full.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Prepend(SYSTEMUTIL_DLIST_List_t  list,
                                       SYSTEMUTIL_DLIST_ListNode_t  node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_First
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the first node of the list.
 *
 *  \param[in]      list - pointer to the list object.
 *
 *  \return         pointer - a pointer to the first node.
 *                  NULL - if there is none.
 *
 *****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_First(SYSTEMUTIL_DLIST_List_t list);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_First
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the last node of the list
 *
 *  \param[in]      list - pointer to the list object.
 *
 *  \return         pointer - a pointer to the last node.
 *                  NULL - if there is none.
 *
 *****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Last(SYSTEMUTIL_DLIST_List_t  list);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Count
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the count of nodes in the list
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[out]     result - the count of nodes.
 *
 *  \return         SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_Count(SYSTEMUTIL_DLIST_List_t  list,
                                     SYSTEMUTIL_DLIST_Count_t *result);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_RemoveFirst
 *****************************************************************************/
 /*!
 *  \brief          Remove the first node from the list and return it.
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[out]     node - first node of the list.
 *
 *  \return         SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *
 *****************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveFirst(SYSTEMUTIL_DLIST_List_t list,
                                           SYSTEMUTIL_DLIST_ListNode_t *node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_NodeGet
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the data item associated with a node.
 *
 *  \param[in]      node - node the data item is associated to.
 *
 *  \return         SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a
 *                      null pointer.
 *
 *****************************************************************************/
void *SYSTEMUTIL_DLIST_NodeGet(SYSTEMUTIL_DLIST_ListNode_t node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Next
 *****************************************************************************/
 /*!
 *  \brief          Retrieve a node's successor. If there is no successor,
 *                      NULL is returned
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[in]      node - pointer to node
 *
 *  \return         pointer - a pointer to the successor.
 *                  NULL - if there is none.
 *****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Next(SYSTEMUTIL_DLIST_List_t list,
                                                  SYSTEMUTIL_DLIST_ListNode_t node);

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_Prev
 *****************************************************************************/
 /*!
 *  \brief          Retrieve a node's predecessor. If there is no predecessor,
 *                      NULL is returned
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[in]      node - pointer to node
 *
 *  \return         pointer - a pointer to the successor.
 *                  NULL - if there is none.
 *****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Prev(SYSTEMUTIL_DLIST_List_t list,
                                                  SYSTEMUTIL_DLIST_ListNode_t node);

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

/**   @brief Associate a data item with a given node.
      @param[in] lnode node to associate the data item to.
      @param[in] data data item.

      @retval #SYSTEMUTIL_STATUS_OK successful.

  Associate a data item with a given node.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_ListNode_t lnode, void *data);

/**   @brief Remove the last node from a list.
      @param[in] list pointer to the list object.
      @param[out] lnode last node of the list.

      @retval #SYSTEMUTIL_STATUS_OK successful.
      @retval #SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.

  Remove the last node from a list and return it.

*/
    SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveLast(SYSTEMUTIL_DLIST_List_t list,
                                              SYSTEMUTIL_DLIST_ListNode_t * lnode);

#ifdef __cplusplus
};
#endif

#endif         /* SYSTEMUTIL_DLIST_H_ */

