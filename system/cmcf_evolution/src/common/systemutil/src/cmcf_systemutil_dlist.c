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
* File Name        : cmcf_systemutil_dlist.c
* Author           : Sairam G
* Originated       : 15/11/2012 06:00 PM
*
* Description      : Linked list logic maintained here
*
******************************************************************************/

/* ANSI includes */
/*lint -e129 -e745 -e578 -e10 -e101 -e132 */
#include <stdio.h>
#include <stdlib.h>
#include <stddef.h>
#include <assert.h>
#include <pthread.h>
/*lint +e129 +e745 +e578 +e10 +e101 +e132 */

/* Intermodule includes */
#include "systemutil_dlist.h"
#include "systemutil_thread.h"
#include "systemutil_ctx_private.h"
#include "systemutil_err_private.h"
#include "systemutil_cmn_private.h"
#include "cmcf_utility.h"
#include "diag_log.h"

/******************************************************************************/
/*** M A C R O S **************************************************************/
/******************************************************************************/

/*! Base Node of the Cicular linked list */
#define SYSTEMUTIL_DLIST_NIL_NODE(L)       (&(L)->nilnode)
/*! First Node of the Cicular linked list */
#define SYSTEMUTIL_DLIST_FIRST_NODE(L) ((L)->nilnode.next)
/*! Last Node of the Cicular linked list */
#define SYSTEMUTIL_DLIST_LAST_NODE(L)  ((L)->nilnode.prev)

/*! Next node of the current node */
#define SYSTEMUTIL_DLIST_NEXT_NODE(N) ((N)->next)
/*! Prev node of the current node */
#define SYSTEMUTIL_DLIST_PREV_NODE(N) ((N)->prev)

#ifdef CMCF_SYSTEMUITIL_DLIST_USE_MUTEX
/*! Initialize the DLIST Mutex */
#define SYSTEMUTIL_DLIST_MUTEX_INIT(L, ATTR, CTX)   SYSTEMUTIL_THR_MutexInit((&(L)->mutex), ATTR, CTX)
/*! Destory the DLIST Mutex */
#define SYSTEMUTIL_DLIST_MUTEX_DESTROY(L)           SYSTEMUTIL_THR_MutexDestroy(&(L)->mutex)
/*! Lock the DLIST Mutex */
#define SYSTEMUTIL_DLIST_MUTEX_LOCK(L)              SYSTEMUTIL_THR_MutexLock(&(L)->mutex)
/*! UnLock the DLIST Mutex */
#define SYSTEMUTIL_DLIST_MUTEX_UNLOCK(L)            SYSTEMUTIL_THR_MutexUnlock(&(L)->mutex)
#else
#define SYSTEMUTIL_DLIST_MUTEX_INIT(L, ATTR, CTX)
#define SYSTEMUTIL_DLIST_MUTEX_DESTROY(L)
#define SYSTEMUTIL_DLIST_MUTEX_LOCK(L)
#define SYSTEMUTIL_DLIST_MUTEX_UNLOCK(L)
#endif

/*! List is Full or not */
#define SYSTEMUTIL_DLIST_IS_FULL(LIST)      (LIST->node_count == LIST->max_count)

/*! Is node present in Any List */
#define SYSTEMUTIL_DLIST_NODE_IN_LIST(NODE) ((NODE->next != NULL) || (NODE->prev != NULL))
/******************************************************************************/
/*** T Y P E   D E F I N I T I O N S ******************************************/
/******************************************************************************/

/**
 * @struct SYSTEMUTIL_DLIST_List_t
 */
struct _SYSTEMUTIL_DLIST_LIST_TAG_
{
    struct _SYSTEMUTIL_DLIST_LIST_NODE_TAG_ nilnode;
    SYSTEMUTIL_DLIST_Count_t node_count;
    SYSTEMUTIL_DLIST_Count_t max_count;
#ifdef CMCF_SYSTEMUITIL_DLIST_USE_MUTEX
    SYSTEMUTIL_THR_Mutex_t mutex;
#endif
    SYSTEMUTIL_CTX_Context ctx;
};

/******************************************************************************/
/*** V A R I A B L E S ********************************************************/
/******************************************************************************/
static uint32_t f_dlist_init_counter = 0U;
/* Component id for debug logs */
static DIAG_LOG_uiSegmentId_t f_systemutil_dlist_comp_id = DIAG_LOG_INVALID_SEGMENTID; /* This can be use in other files as well */

/******************************************************************************/
/*** Internal Functions **********************************************/
/******************************************************************************/

static void SYSTEMUTIL_DLIST_InitUnprotected(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_CTX_Context  ctx,
        SYSTEMUTIL_DLIST_Count_t max_count);

static void SYSTEMUTIL_DLIST_RemoveUnprotected(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  del);

static bool SYSTEMUTIL_DLIST_ContainsUnprotected(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  node);

static SYSTEMUTIL_DLIST_Count_t SYSTEMUTIL_DLIST_CountUnprotected(SYSTEMUTIL_DLIST_List_t  list);

static SYSTEM_STATUS SYSTEMUTIL_DLIST_CTXMalloc(SYSTEMUTIL_CTX_Context ctx,
                                                uint32_t size,
                                                void **ptr);

static SYSTEM_STATUS SYSTEMUTIL_DLIST_CTXFree(SYSTEMUTIL_CTX_Context ctx,
                                              void *ptr);

static SYSTEM_STATUS SYSTEMUTIL_DLIST_ExamineNodes(SYSTEMUTIL_DLIST_List_t list,
                                            SYSTEMUTIL_DLIST_ListNode_t new_node,
                                            SYSTEMUTIL_DLIST_ListNode_t current_node);

static bool SYSTEMUTIL_DLIST_IsSortedUnprotected(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare);


static SYSTEM_STATUS SYSTEMUTIL_DLIST_VerifyUnprotected(SYSTEMUTIL_DLIST_List_t  list);

static SYSTEM_STATUS SYSTEMUTIL_DLIST_TransferUnprotected(SYSTEMUTIL_DLIST_List_t  dest,
        SYSTEMUTIL_DLIST_List_t  source,
        SYSTEMUTIL_DLIST_ListNode_t  first);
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
SYSTEM_STATUS SYSTEMUTIL_DLIST_Init(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    if(0U == f_dlist_init_counter)
    {
        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Init())
        {
#ifdef CDI
            printf("DIAG_LOG_Init():Failed In System Util Dlist \n");
#endif
        }
        if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_RegisterTraceSegment(
                                        (const char*)"DLIST",
                                        0U,
                                        NULL,
                                        &f_systemutil_dlist_comp_id))
        {
            /* no other way to print this error: and can be printed in CDI only */
#ifdef CDI
            printf("DIAG_LOG_RegistereTraceSegment():Failed In System Util Dlist \n");
#endif
        }
        else
        {
            status = SYSTEMUTIL_STATUS_OK;
        }
    }
    else
    {
        status = SYSTEMUTIL_STATUS_OK;
    }

    if(SYSTEMUTIL_STATUS_OK == status)
    {
        f_dlist_init_counter++;
    }

    return status;
}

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
SYSTEM_STATUS SYSTEMUTIL_DLIST_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Term");

    if(0U != f_dlist_init_counter)
    {
        f_dlist_init_counter--;
        if(0U == f_dlist_init_counter)
        {
            if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_UnregisterTraceSegment(f_systemutil_dlist_comp_id))
            {
                DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("DIAG Unregister Failed"));
            }
            else if(DIAG_LOG_STATUS_SUCCESS != DIAG_LOG_Term())
            {
                DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("DIAG Term Failed"));
            }
            else
            {
                status = SYSTEMUTIL_STATUS_OK;
            }
        }
        else
        {
            status = SYSTEMUTIL_STATUS_OK;
        }
    }

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_InitUnprotected
 *****************************************************************************/
 /*!
 *  \brief         Initializes the list with given data
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                  SYSTEMSTRING_STATUS_OK if successful.
 *                  SYSTEMSTRING_STATUS_FAILED if Diag init or registration fails
 *
 *****************************************************************************/
static void SYSTEMUTIL_DLIST_InitUnprotected(SYSTEMUTIL_DLIST_List_t  list,
                                             SYSTEMUTIL_CTX_Context   ctx,
                                             SYSTEMUTIL_DLIST_Count_t max_count)
{
    /* Init list object */
    list->ctx = ctx;
    list->nilnode.next = &list->nilnode;
    list->nilnode.prev = &list->nilnode;
    list->node_count = 0U;
    list->max_count = max_count;
}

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
                                      SYSTEMUTIL_DLIST_Count_t max_count)
{
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_NULL_POINTER;
    SYSTEMUTIL_DLIST_List_t new_list = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Create");

    DIAG_LOG_ASSERT(f_systemutil_dlist_comp_id, (f_dlist_init_counter != 0U));

    /* Parameter check */
    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  ctx,
                                                  list)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("ctx 0x%X list 0x%X", ctx, list));
    }
    else if(0U == max_count)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("count is INVALID: ZERO"));
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        /* Allocate list object */
        if((status = SYSTEMUTIL_DLIST_CTXMalloc(ctx,
                                            sizeof(*new_list),
                                            (void**)&new_list)) != SYSTEMUTIL_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("ctx parameter check failed"));
        }
        else if(new_list == NULL)
        {
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("DList out of memory size is %u", sizeof(*new_list)));
            status = SYSTEMUTIL_STATUS_NO_MEMORY;
        }
        else
        {
            /* Init list mutex */
            SYSTEMUTIL_DLIST_MUTEX_INIT(new_list, NULL, ctx);

            SYSTEMUTIL_DLIST_MUTEX_LOCK(new_list);

            /* Init list object */
            SYSTEMUTIL_DLIST_InitUnprotected(new_list, ctx, max_count);

            SYSTEMUTIL_DLIST_MUTEX_UNLOCK(new_list);

            *list = new_list;
            /* OK need not be explicitly added here as it comes from Malloc */
        }
    }

    return status;
}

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
SYSTEM_STATUS SYSTEMUTIL_DLIST_Destroy(SYSTEMUTIL_DLIST_List_t list)
{
    SYSTEM_STATUS          status = SYSTEMUTIL_STATUS_NULL_POINTER;
    bool                   empty = false;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Destroy");

    /* Parameter check */
    if(list == NULL)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("List is NULL"));
    }
    else if(SYSTEMUTIL_DLIST_IsEmpty(list, &empty) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("IsEmpty Failed"));
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else if(!empty)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("List is not Empty: can not be destroyed"));
        status = SYSTEMUTIL_STATUS_NOT_EMPTY;
    }
    else
    {
        /* Destroy list mutex */
        SYSTEMUTIL_DLIST_MUTEX_DESTROY(list);

        /* Free list object */
        status = SYSTEMUTIL_DLIST_CTXFree(list->ctx, list);
        /* OK is expected to return from the CTXFree() */
    }

    return status;
}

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
SYSTEM_STATUS SYSTEMUTIL_DLIST_DestroyNodes(SYSTEMUTIL_DLIST_List_t  list)
{
    SYSTEM_STATUS               status = SYSTEMUTIL_STATUS_NULL_POINTER;
    SYSTEMUTIL_DLIST_ListNode_t current_node;
    SYSTEMUTIL_DLIST_ListNode_t nil;
    SYSTEMUTIL_DLIST_ListNode_t next_node;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_DestroyNodes");

    /* Parameter check */
    if(list == NULL)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("List is NULL"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        /* Get first and last nodes */
        current_node = SYSTEMUTIL_DLIST_FIRST_NODE(list);
        nil = SYSTEMUTIL_DLIST_NIL_NODE(list);

        /* Destroy nodes */
        while(current_node != nil)
        {
            next_node = current_node->next;

            SYSTEMUTIL_DLIST_RemoveUnprotected(list, current_node);

            if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_DLIST_CTXFree(current_node->ctx,
                                                                (void*)current_node))
            {
                /* Ideally not expected: do not break, continue freeing further */
                DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Free failed for node 0x%X", current_node));
            }
            else
            {
                current_node = next_node;
            }
        }

        /* Init the list to default again */
        SYSTEMUTIL_DLIST_InitUnprotected(list, list->ctx, list->max_count);

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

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
                                           SYSTEMUTIL_DLIST_ListNode_t  current_node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;
    SYSTEMUTIL_DLIST_ListNode_t next_node = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_InsertAfter");

    /* Parameter check */
    if((status = CMCF_UTILITY_CheckForNULLPointers(3,
                                                  list,
                                                  new_node,
                                                  current_node)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);
        if((status = SYSTEMUTIL_DLIST_ExamineNodes(list,
                                      new_node,
                                      current_node)) == SYSTEMUTIL_STATUS_OK)
        {
            /* The list must not be full */
            if(SYSTEMUTIL_DLIST_IS_FULL(list))
            {
                DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("List is FULL"));
                status = SYSTEMUTIL_STATUS_FULL;
            }
            else
            {
                /* Now insert the node */
                next_node = current_node->next;

                new_node->prev = current_node;
                new_node->next = next_node;
                next_node->prev = new_node;
                current_node->next = new_node;

                list->node_count++;
            }
        }
        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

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
                                            SYSTEMUTIL_DLIST_ListNode_t  current_node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;
    SYSTEMUTIL_DLIST_ListNode_t prev_node = current_node->prev;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_InsertBefore");

    /* Parameter check */
    if((status = CMCF_UTILITY_CheckForNULLPointers(3,
                                                  list,
                                                  new_node,
                                                  current_node)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);
        if(SYSTEMUTIL_STATUS_OK == (status = SYSTEMUTIL_DLIST_ExamineNodes(list,
                                                                           new_node,
                                                                           current_node)))
        {
            /* The list must not be full */
            if(SYSTEMUTIL_DLIST_IS_FULL(list))
            {
                DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("List is FULL"));
                status = SYSTEMUTIL_STATUS_FULL;
            }
            else
            {
                /* Now insert the node */
                prev_node = current_node->prev;

                new_node->next = current_node;
                new_node->prev = prev_node;
                prev_node->next = new_node;
                current_node->prev = new_node;

                list->node_count++;
            }
        }
        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_RemoveUnprotected
 *****************************************************************************/
 /*!
 *  \brief          Remove the given node from the list.
 *
 *  \param[in,out]  list - pointer to the list object.
 *  \param[in,out]  del_node - node to delete.
 *
 *****************************************************************************/
static void SYSTEMUTIL_DLIST_RemoveUnprotected(SYSTEMUTIL_DLIST_List_t  list,
                                               SYSTEMUTIL_DLIST_ListNode_t  del_node)
{
    SYSTEMUTIL_DLIST_ListNode_t next;
    SYSTEMUTIL_DLIST_ListNode_t prev;

    next = del_node->next;
    prev = del_node->prev;

    /* Remove node from list */
    prev->next = next;
    next->prev = prev;
    list->node_count--;

    del_node->next = del_node->prev = NULL;
}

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
                                      SYSTEMUTIL_DLIST_ListNode_t del_node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Remove");

    /* Parameter check */
    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  del_node)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        /* The node to Remove must belong to the list */
        if(!(SYSTEMUTIL_DLIST_ContainsUnprotected(list, del_node)))
        {
            status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
        }
        else
        {
            SYSTEMUTIL_DLIST_RemoveUnprotected(list, del_node);
        }

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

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
                                          void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;
    SYSTEMUTIL_DLIST_ListNode_t new_node = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_NodeCreate");

    DIAG_LOG_ASSERT(f_systemutil_dlist_comp_id, (f_dlist_init_counter != 0U));

    /* Parameter check */
    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  ctx,
                                                  node)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("ctx 0x%X list 0x%X", ctx, node));
    }
    else
    {
        /* Allocate list object */
        if((status = SYSTEMUTIL_DLIST_CTXMalloc(ctx,
                                                sizeof(*new_node),
                                                (void**)&new_node)) != SYSTEMUTIL_STATUS_OK)
        {
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("ctx parameter check failed"));
        }
        else if(new_node == NULL)
        {
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("DList out of memory"));
            status = SYSTEMUTIL_STATUS_NO_MEMORY;
        }
        else
        {
            /* Init node */
            new_node->ctx = ctx;
            new_node->data = data;
            new_node->next = NULL;
            new_node->prev = NULL;

            *node = new_node;
            /* OK is expected to return from the CTXMalloc */
        }
    }

    return status;
}

/******************************************************************************
 *  CQ 1489044 - SYSTEMUTIL_DLIST_Process() has to be added to SYSTEMUTIL DLIST module
 *  Function Name : SYSTEMUTIL_DLIST_Process
 *****************************************************************************/
/*!
 *  \brief         For each node in the list, execute the given function. The list,
 *                 current node and the given context pointer are passed on each
 *                 call to the function.
 *
 *  \param[in]     list - pointer to the list object.
 *  \param[in]     context - context pointer.
 *  \param[in]     function -  processing function.
 *
 *  \return        Returns the status of the request as SYSTEM_STATUS.
 *                 posssible values are
 *                 SYSTEMUTIL_STATUS_OK successful.
 *                 SYSTEMUTIL_STATUS_NULL_POINTER at least one parameter is a null pointer.
 *
 *
 *
 *  \warning       This method takes the lock of the list, therefore it is not
 *                 possible to call a function that operates on the list from
 *                 the processing function.
 *
 *****************************************************************************/

SYSTEM_STATUS SYSTEMUTIL_DLIST_Process(SYSTEMUTIL_DLIST_List_t  list,
                                       void *context,
                                       SYSTEMUTIL_DLIST_ProcessFunc_t function)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    SYSTEMUTIL_DLIST_ListNode_t next = NULL;
    SYSTEMUTIL_DLIST_ListNode_t nil = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Process");

    /* Parameter check */
    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                   list,
                                                   function)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        /* Get first and last nodes */
        node = SYSTEMUTIL_DLIST_FIRST_NODE(list);
        nil = SYSTEMUTIL_DLIST_NIL_NODE(list);

        while (node != nil)
        {
            next = node->next;
            function(list, node, context);
            node = next;
        }

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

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
SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeDestroy(SYSTEMUTIL_DLIST_ListNode_t node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_NodeDestroy");

    /* Parameter check */
    if(NULL == node)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Node is NULL"));
    }
    /* Check that node does not belong to a list */
    else if(SYSTEMUTIL_DLIST_NODE_IN_LIST(node))
    {
        status = SYSTEMUTIL_STATUS_IN_USE;
    }
    else
    {
        /* Free node */
        status = SYSTEMUTIL_DLIST_CTXFree(node->ctx, (void*)node);
        /* OK is expected to retun from CTXFree */
    }

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_ContainsUnprotected
 *****************************************************************************/
 /*!
 *  \brief          Determine whether the given list contains the given node.
 *                  According to this function, a list does not contain its nilnode.
 *
 *  \param[in]      list - pointer to the list object.
 *  \param[in]      node - pointer to the node.
 *
 *  \return         Returns the status of the request as bool.
 *                  posssible values are
 *                  true - node is in list.
 *                  false - node is not present
 *
 *****************************************************************************/
static bool SYSTEMUTIL_DLIST_ContainsUnprotected(SYSTEMUTIL_DLIST_List_t list,
                                                 SYSTEMUTIL_DLIST_ListNode_t node)
{
    SYSTEMUTIL_DLIST_ListNode_t n;
    SYSTEMUTIL_DLIST_ListNode_t nil;
    bool node_present = false;

    nil = SYSTEMUTIL_DLIST_NIL_NODE(list);

    for (n = SYSTEMUTIL_DLIST_FIRST_NODE(list); n != nil; n = SYSTEMUTIL_DLIST_NEXT_NODE(n))
    {
        if (node == n)
        {
            node_present = true;
        }
    }

    return node_present;
}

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
                                        bool *result)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Contains");

    if((status = CMCF_UTILITY_CheckForNULLPointers(3,
                                                  list,
                                                  node,
                                                  result)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        *result = SYSTEMUTIL_DLIST_ContainsUnprotected(list, node);

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

/******************************************************************************/

/*
 * Retrieve the count of nodes in the list
 */

static SYSTEMUTIL_DLIST_Count_t SYSTEMUTIL_DLIST_CountUnprotected(SYSTEMUTIL_DLIST_List_t  list)
{
    return list->node_count;
}

/******************************************************************************/

static SYSTEM_STATUS SYSTEMUTIL_DLIST_VerifyUnprotected(SYSTEMUTIL_DLIST_List_t  list)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t node, nil;
    SYSTEMUTIL_DLIST_Count_t count;

    DIAG_DECLARE_FUNCTION("VerifyUnprotected");

    node = SYSTEMUTIL_DLIST_FIRST_NODE(list);
    nil = SYSTEMUTIL_DLIST_NIL_NODE(list);

    count = SYSTEMUTIL_DLIST_CountUnprotected(list);

    if (node->prev != nil)
    {
        status = SYSTEMUTIL_STATUS_FAILED;
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("node->prev != nil. failed"));
    }
    else if (count > list->max_count)
    {
        status = SYSTEMUTIL_STATUS_FAILED;
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("count > list->max_count. failed"));
    }
    else
    {
        while (node != nil)
        {
            if (count-- == 0)
            {
                break;
            }
            if (node->next->prev != node)
            {
                status = SYSTEMUTIL_STATUS_FAILED;
                DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("node->next->prev != node. failed"));
            }
            else
            {
                node = node->next;
            }
        }

        if (count != 0 || node != nil)
        {
            status = SYSTEMUTIL_STATUS_FAILED;
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("failed"));
        }
    }

    return status;
}

/******************************************************************************/

/*
 * Split off a trailing sequence of nodes from the source list and relocate
 * them to the tail of the destination list. The trailing sequence begins
 * with node ``first'' and terminates with the last node of the source
 * list. The nodes are added to the end of the new list in their original
 * order.
 */

static SYSTEM_STATUS SYSTEMUTIL_DLIST_TransferUnprotected(SYSTEMUTIL_DLIST_List_t  dest,
        SYSTEMUTIL_DLIST_List_t  source,
        SYSTEMUTIL_DLIST_ListNode_t  first)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_Count_t moved = 1;
    SYSTEMUTIL_DLIST_ListNode_t last;

    DIAG_DECLARE_FUNCTION("TransferUnprotected");

#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
    /* first must belong to the source list */
    if(!(SYSTEMUTIL_DLIST_ContainsUnprotected(source, first)))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Invalid Parameter"));
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
#endif
    {
        last = source->nilnode.prev;

        /* remove the sequence from source list */

        source->nilnode.prev = first->prev;
        first->prev->next = &source->nilnode;

        /* append the sequence to dest list */

        last->next = &dest->nilnode;
        first->prev = dest->nilnode.prev;
        dest->nilnode.prev->next = first;
        dest->nilnode.prev = last;

        while (first != last)
        {
            first = first->next;
            moved++;
        }

        /* assert no overflows */
        if (!(source->node_count - moved <= source->node_count))
        {
            status = SYSTEMUTIL_STATUS_FAILED;
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("failed"));
        }
        else if (!(dest->node_count + moved >= dest->node_count))
        {
            status = SYSTEMUTIL_STATUS_FAILED;
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("failed"));
        }
        else if (!(moved <= source->node_count)) /* assert no weirdness */
        {
            status = SYSTEMUTIL_STATUS_FAILED;
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("failed"));
        }
        else
        {
            source->node_count -= moved;
            dest->node_count += moved;

            /* assert list sanity */
            status = SYSTEMUTIL_DLIST_VerifyUnprotected(source); 
            DIAG_LOG_ASSERT(f_systemutil_dlist_comp_id, (status == SYSTEMUTIL_STATUS_OK));

            status = SYSTEMUTIL_DLIST_VerifyUnprotected(dest);
            DIAG_LOG_ASSERT(f_systemutil_dlist_comp_id, (status == SYSTEMUTIL_STATUS_OK));
        }

    }
    return status;
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Transfer(SYSTEMUTIL_DLIST_List_t  dest,
        SYSTEMUTIL_DLIST_List_t  source,
        SYSTEMUTIL_DLIST_ListNode_t  first)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    DIAG_DECLARE_FUNCTION("Transfer");

    /* Parameter check */
    if((status = CMCF_UTILITY_CheckForNULLPointers(3,
                                                  dest,
                                                  source,
                                                  first)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("dest 0x%X source 0x%X first 0x%X", dest, source, first));
        status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(source);
        SYSTEMUTIL_DLIST_MUTEX_LOCK(dest);

        SYSTEMUTIL_DLIST_TransferUnprotected(dest, source, first);

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(dest);
        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(source);

        /* assert list sanity */
        status = SYSTEMUTIL_DLIST_VerifyUnprotected(source); 
        DIAG_LOG_ASSERT(f_systemutil_dlist_comp_id, (status == SYSTEMUTIL_STATUS_OK));

        status = SYSTEMUTIL_DLIST_VerifyUnprotected(dest);
        DIAG_LOG_ASSERT(f_systemutil_dlist_comp_id, (status == SYSTEMUTIL_STATUS_OK));
    }
    return status;
}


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
                                                  SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t match)
{
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    bool node_found = false;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Find");

    if(list == NULL)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("list is NULL"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        for(node = SYSTEMUTIL_DLIST_FIRST_NODE(list);
                node != SYSTEMUTIL_DLIST_NIL_NODE(list);
                    node = node->next)
        {
            if (0 == match(SYSTEMUTIL_DLIST_NodeGet(node), key))
            {
                node_found = true;
                break;
            }
        }

        if(!node_found)
        {
            node = NULL;
        }

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return node;
}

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
                                       bool *result)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_IsEmpty");

    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  result)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        *result = (list->node_count == 0U);

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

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
SYSTEM_STATUS SYSTEMUTIL_DLIST_IsFull(SYSTEMUTIL_DLIST_List_t  list, bool * result)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_IsFull");

    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  result)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        *result = SYSTEMUTIL_DLIST_IS_FULL(list);

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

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
                                      SYSTEMUTIL_DLIST_ListNode_t node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Append");

    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  node)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        status = SYSTEMUTIL_DLIST_InsertBefore(list, node, &list->nilnode);
    }

    return status;
}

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
                                       SYSTEMUTIL_DLIST_ListNode_t  node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Prepend");

    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  node)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        status = SYSTEMUTIL_DLIST_InsertAfter(list, node, &list->nilnode);
    }

    return status;
}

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
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_First(SYSTEMUTIL_DLIST_List_t list)
{
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_First");

    if(list == NULL)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("list is NULL"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        node = list->nilnode.next;
        if(node == &list->nilnode)
        {
            node = NULL;
        }

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return node;
}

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
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Last(SYSTEMUTIL_DLIST_List_t  list)
{
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Last");

    if(list == NULL)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("list is NULL"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        node = list->nilnode.prev;
        if(node == &list->nilnode)
        {
            node = NULL;
        }

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return node;
}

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
                                     SYSTEMUTIL_DLIST_Count_t *result)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Count");

    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  result)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        *result = list->node_count;

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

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
                                           SYSTEMUTIL_DLIST_ListNode_t *node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_RemoveFirst");

    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  node)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        *node = list->nilnode.next;

        SYSTEMUTIL_DLIST_RemoveUnprotected(list, list->nilnode.next);

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_NodeGet
 *****************************************************************************/
 /*!
 *  \brief          Retrieve the data item associated with a node.
 *
 *  \param[in]      node - node the data item is associated to.
 *
 *  \return         Data of the Node
 *
 *****************************************************************************/
void *SYSTEMUTIL_DLIST_NodeGet(SYSTEMUTIL_DLIST_ListNode_t node)
{
    return node->data;
}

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
                                                  SYSTEMUTIL_DLIST_ListNode_t node)
{
    SYSTEMUTIL_DLIST_ListNode_t return_node = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Next");

    if((list == NULL) || (node == NULL))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed list 0x%X node 0x%X",
                                                     list,
                                                     node));
    }
    else if(!(SYSTEMUTIL_DLIST_ContainsUnprotected(list, node)))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("node not present in list"));
    }
    else if(node->next == SYSTEMUTIL_DLIST_NIL_NODE(list))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("next is equal to nil node"));
    }
    else
    {
        return_node = node->next;
    }

    return return_node;
}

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
                                                  SYSTEMUTIL_DLIST_ListNode_t node)
{
    SYSTEMUTIL_DLIST_ListNode_t return_node = NULL;
    bool                        contains;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_Prev");

    if((list == NULL) || (node == NULL))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed list 0x%X node 0x%X",
                                                     list,
                                                     node));
    }
    else if (!(SYSTEMUTIL_STATUS_OK == SYSTEMUTIL_DLIST_Contains(list, node, &contains)) && contains)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("node not present in list"));
    }
    else if (node->prev == SYSTEMUTIL_DLIST_NIL_NODE(list))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("prev is equal to nil node"));
    }
    else
    {
        return_node = node->prev;
    }

    return return_node;
}

/******************************************************************************/

/*
 * Insert the node ``new'' into the list using the given comparison function.
 */
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertSorted(SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_DLIST_ListNode_t new_node,
        SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;
    SYSTEMUTIL_DLIST_ListNode_t curr_node, next_node, nil;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_InsertSorted");

    if((status = CMCF_UTILITY_CheckForNULLPointers(3,
                                                  list,
                                                  new_node,
                                                  compare)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

#ifndef SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM
        if(SYSTEMUTIL_DLIST_ContainsUnprotected(list, new_node))
        {
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Node already present"));
            status = SYSTEMUTIL_STATUS_ALREADY_DONE;
        }
        else if(SYSTEMUTIL_DLIST_NODE_IN_LIST(new_node))
        {
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Node is present in current or any dlist already"));
            status = SYSTEMUTIL_STATUS_IN_USE;
        }
        else if(!SYSTEMUTIL_DLIST_IsSortedUnprotected(list, compare))
        {
            DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Invalid Parameter"));
            status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
        }
        /* The list must not be full */
        else if(SYSTEMUTIL_DLIST_IS_FULL((list)))
        {
                DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("List is FULL"));
                status = SYSTEMUTIL_STATUS_FULL;
        }
        else
#endif /*SYSTEMUTIL_DLIST_NO_CHECK_USER_PARAM*/
        {
            /* Now insert the node */
            curr_node = nil = SYSTEMUTIL_DLIST_NIL_NODE(list);
            next_node = SYSTEMUTIL_DLIST_FIRST_NODE(list);

            if (next_node != nil)
            {
                /* non-empty list */
                while (next_node != nil && compare(SYSTEMUTIL_DLIST_NodeGet(new_node), SYSTEMUTIL_DLIST_NodeGet(next_node)) > 0)
                {
                    curr_node = next_node;
                    next_node = SYSTEMUTIL_DLIST_NEXT_NODE(curr_node);
                }
            }

            /* Insert new_node after curr_node */
            new_node->prev = curr_node;
            new_node->next = next_node;
            next_node->prev = new_node;
            curr_node->next = new_node;
            list->node_count++;
        }
        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }
    return status;
}

/******************************************************************************/

/*
 * Remove the last node from the list and return it.
 */

SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveLast(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t * lnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_NULL_POINTER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_RemoveLast");

    if((status = CMCF_UTILITY_CheckForNULLPointers(2,
                                                  list,
                                                  lnode)) != SYSTEMUTIL_STATUS_OK)
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Param Check failed"));
    }
    else
    {
        SYSTEMUTIL_DLIST_MUTEX_LOCK(list);

        *lnode = list->nilnode.prev;

        SYSTEMUTIL_DLIST_RemoveUnprotected(list, list->nilnode.prev);

        SYSTEMUTIL_DLIST_MUTEX_UNLOCK(list);
    }

    return status;
}

/******************************************************************************/

/*
 * Associate a data item with the given node.
 */

SYSTEM_STATUS SYSTEMUTIL_DLIST_NodePut(SYSTEMUTIL_DLIST_ListNode_t  lnode, void *data)
{
    lnode->data = data;

    return SYSTEMUTIL_STATUS_OK;
}

/******************************************************************************/

/*
 * Return true if the list is in sorted order, false otherwise
 */

static bool SYSTEMUTIL_DLIST_IsSortedUnprotected(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_NodeDataCompareFunc_t compare)
{
    SYSTEMUTIL_DLIST_ListNode_t node, next, nil;

    next = nil = SYSTEMUTIL_DLIST_NIL_NODE(list);
    node = SYSTEMUTIL_DLIST_FIRST_NODE(list);

    if (node != nil)
    {
        next = SYSTEMUTIL_DLIST_NEXT_NODE(node);

        for (; next != nil; node = next, next = SYSTEMUTIL_DLIST_NEXT_NODE(next))
        {
            if (compare(SYSTEMUTIL_DLIST_NodeGet(node), SYSTEMUTIL_DLIST_NodeGet(next)) > 0)
            {
                return false;
            }
        }
    }

    return true;
}


/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_CTXMalloc
 *****************************************************************************/
 /*!
 *  \brief          Allocate memory for object and return the ptr
 *
 *  \param[in]      ctx - pointer to a valid SYSTEMUTIL context created by
 *                      calling SYSTEMUTIL_CTX_ContextCreate() .
 *  \param[in]      size - size of the object.
 *  \param[out]     ptr - pointer to dlist or node.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 *****************************************************************************/
static SYSTEM_STATUS SYSTEMUTIL_DLIST_CTXMalloc(SYSTEMUTIL_CTX_Context ctx,
                                                uint32_t size,
                                                void **ptr)
{
    SYSTEM_STATUS           status = SYSTEMUTIL_STATUS_INVALID_OBJECT;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_CTXMalloc");

    if((ctx == NULL) || !SYSTEMUTIL_CTX_IS_VALID(ctx) || ((ctx)->allocFn == NULL) || (ctx->freeFn == NULL))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("ctx is not proper"));
    }
    else
    {
        *ptr = ctx->allocFn(size);
        status = SYSTEMUTIL_STATUS_OK;
    }

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_CTXFree
 *****************************************************************************/
 /*!
 *  \brief          Free memory of object
 *
 *  \param[in]      ctx - pointer to a valid SYSTEMUTIL context created by
 *                      calling SYSTEMUTIL_CTX_ContextCreate() .
 *  \param[in]      ptr - pointer to dlist or node.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMSTRING_STATUS_FAILED if Diag init or registration fails
 *                  SYSTEMUTIL_STATUS_INVALID_OBJECT invalid context.
 *
 *****************************************************************************/
static SYSTEM_STATUS SYSTEMUTIL_DLIST_CTXFree(SYSTEMUTIL_CTX_Context ctx,
                                              void *ptr)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_FAILED;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_CTXFree");

    if((ctx == NULL) || (!SYSTEMUTIL_CTX_IS_VALID(ctx)) || ((ctx)->allocFn == NULL) || (ctx->freeFn == NULL))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("ctx is not proper"));
        status = SYSTEMUTIL_STATUS_INVALID_OBJECT;
    }
    else if(SYSTEM_STATUS_IS_OK(ctx->freeFn(ptr)))
    {
        status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Free failed"));
    }

    ptr = NULL;

    return status;
}

/******************************************************************************
 *  Function Name : SYSTEMUTIL_DLIST_ExamineNodes
 *****************************************************************************/
 /*!
 *  \brief          Verify whether current & new node are proper or not
 *
 *  \param[in,out]  list - pointer to the list object.
 *  \param[in,out]  new_node - new node to insert.
 *  \param[in,out]  current_code - before which to insert the new node.
 *
 *  \return         Returns the status of the request as SYSTEM_STATUS.
 *                  posssible values are
 *                  SYSTEMUTIL_STATUS_OK successful.
 *                  SYSTEMUTIL_STATUS_IN_USE new_node already belongs to another
 *                      list.
 *                  SYSTEMUTIL_STATUS_ALREADY_DONE - new node already added
 *                  SYSTEMUTIL_STATUS_INVALID_PARAMETER - invalid parameter
 *
 *****************************************************************************/
static SYSTEM_STATUS SYSTEMUTIL_DLIST_ExamineNodes(SYSTEMUTIL_DLIST_List_t list,
                                            SYSTEMUTIL_DLIST_ListNode_t new_node,
                                            SYSTEMUTIL_DLIST_ListNode_t current_node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;

    DIAG_DECLARE_FUNCTION("SYSTEMUTIL_DLIST_ExamineNodes");

    if(SYSTEMUTIL_DLIST_ContainsUnprotected(list, new_node))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Node already present"));
        status = SYSTEMUTIL_STATUS_ALREADY_DONE;
    }
    else if(SYSTEMUTIL_DLIST_NODE_IN_LIST(new_node))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Node is present in current or any dlist already"));
        status = SYSTEMUTIL_STATUS_IN_USE;
    }
    else if(!((current_node == SYSTEMUTIL_DLIST_NIL_NODE(list) ||
              (SYSTEMUTIL_DLIST_ContainsUnprotected(list, current_node)))))
    {
        DIAG_LOG_ERROR(f_systemutil_dlist_comp_id, ("Current node is not present"));
        status = SYSTEMUTIL_STATUS_INVALID_PARAMETER;
    }
    else
    {
        DIAG_LOG_INFO(f_systemutil_dlist_comp_id, ("Node are present as expected"));
        status = SYSTEMUTIL_STATUS_OK;
    }

    return status;
}

