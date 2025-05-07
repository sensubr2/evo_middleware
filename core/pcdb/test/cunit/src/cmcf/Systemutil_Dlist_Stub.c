#include "systemutil_dlist.h"
#include "systemutil_dlist_private.h"
#include "systemutil_ctx.h"
#include "systemutil_ctx_private.h"
#include "memman_api.h"
#include "stdlib.h"

#define SYSTEMUTIL_DLIST_MAGIC_INVALID (0x23212321U)
#define SYSTEMUTIL_DLIST_MAGIC_DYNAMIC (0x25252525U)
#define SYSTEMUTIL_DLIST_MAGIC_STATIC  (0x24242424U)

#define Next ptListNodeNext
#define Prev ptListNodePrev 
#define Last pListLastNode
#define Data pvListNodeData
#define Count ulNodeCount

/// A node in a doubly linked list
/**
 * All node fields must be initialized by the user. All operations not
 * specifically embodied in a function are the responsibility of the user.
*/

struct SYSTEMUTIL_DLIST_ListTag
{
    struct SYSTEMUTIL_DLIST_ListNode_TAG tListNilNode;
	SYSTEMUTIL_DLIST_ListNode_t Last;
    SYSTEMUTIL_DLIST_Count_t ulNodeCount;
    SYSTEMUTIL_DLIST_Count_t ulListMaxCount;
	SYSTEMUTIL_CTX_Context ctx;
};


/******************************************************************************/
static void SYSTEMUTIL_DLIST_RemoveUnprotected(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  del)
{
    SYSTEMUTIL_DLIST_ListNode_t next;
    SYSTEMUTIL_DLIST_ListNode_t prev;

    next = del->Next;
    prev = del->Prev;

	if(del == list->Last)	{
		list->Last = list->Last->Prev;	
	}

    /* Remove node from list */
	if(NULL != prev)	{
		prev->Next = next;
	}
	else	{
		list->tListNilNode.Next = next;
	}

	if(NULL != next)	{
		next->Prev = prev;
	}
	list->ulNodeCount--;
    del->Next = NULL;
	del->Prev = NULL;
}

SYSTEM_STATUS MEMMAN_API_Init(void)
{
    return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextCreate(
                        SYSTEMUTIL_CTX_Context *context,
                        SYSTEMUTIL_CTX_AllocMemFunc allocMemFunc,
                        SYSTEMUTIL_CTX_FreeMemFunc freeMemFunc,
                        SYSTEMUTIL_CTX_PrintMsgFunc printMsgFunc,
                        SYSTEMUTIL_CTX_PrintErrFunc printErrFunc)
{
	*context = (SYSTEMUTIL_CTX_Context)malloc(sizeof(struct SYSTEMUTIL_CTX_ContextTag));
	(*context)->magic = 0x01;
	(*context)->allocFn	= allocMemFunc;
    (*context)->freeFn		= freeMemFunc;
    (*context)->printMsgFn	= printMsgFunc;
    (*context)->printErrFn	= printErrFunc;
	
	return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_CTX_ContextDestroy(SYSTEMUTIL_CTX_Context  context)
{
    free(context);
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS  MEMMAN_API_MemoryPoolCreateFixedSizeP(
                            MEMMAN_API_MemoryPoolHandle **pool,
                            char *name,
                            void *baseAddr,
                            uint32_t maxSize)
{
    return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS MEMMAN_API_MemoryPoolDestroyP(
                        MEMMAN_API_MemoryPoolHandle *pool)
{
	return MEMMAN_API_STATUS_OK;
}


SYSTEM_STATUS SYSTEMUTIL_DLIST_Init(void)
{
    return SYSTEMUTIL_STATUS_OK;
}

SYSTEM_STATUS DIAG_LOG_Term(void)
{
    return (0x0U);
}

SYSTEM_STATUS MEMMAN_API_Term(void)
{
    return MEMMAN_API_STATUS_OK;
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Term(void)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
	/*fill up*/
    return status;
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Create(SYSTEMUTIL_DLIST_List_t* list,
                                          SYSTEMUTIL_CTX_Context ctx,
                                          SYSTEMUTIL_DLIST_Count_t maxcount)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
	SYSTEMUTIL_DLIST_List_t newList;

	/* Allocate list object */
	newList = ctx->allocFn(sizeof(struct SYSTEMUTIL_DLIST_ListTag));
	newList->tListNilNode.magic = SYSTEMUTIL_DLIST_MAGIC_INVALID;
	newList->Last = NULL;
	newList->tListNilNode.Prev = NULL;
	newList->tListNilNode.Next = NULL;
	newList->ctx = ctx;
	newList->Count = 0;
	*list = newList;
	
	return status;
}
SYSTEM_STATUS SYSTEMUTIL_DLIST_Destroy(SYSTEMUTIL_DLIST_List_t  list)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

    /* Free list object */
    list->ctx->freeFn(list);
	return status;
}

/*****************************************************************************
 * Dynamically allocate a list node and assign it the given piece of data.
 */

SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeCreate(SYSTEMUTIL_DLIST_ListNode_t * lnode,
        SYSTEMUTIL_CTX_Context  ctx, void *data)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t newNode;

  /* Allocate node */
    newNode = ctx->allocFn(sizeof(struct SYSTEMUTIL_DLIST_ListNodeTag));
	if(NULL != newNode)	{
		ctx->printMsgFn("Node Create Success");
	}
	else	{
		ctx->printErrFn("Unable to create node");
	}

    /* Init node */
    newNode->magic = SYSTEMUTIL_DLIST_MAGIC_DYNAMIC;
    newNode->ctx = ctx;
    newNode->Data = data;
    newNode->Next = NULL;
    newNode->Prev = NULL;

    *lnode = newNode;

    return status;
}

/******************************************************************************
 * Add the given node at the end of the list
 */

SYSTEM_STATUS SYSTEMUTIL_DLIST_Append(SYSTEMUTIL_DLIST_List_t  list,
        SYSTEMUTIL_DLIST_ListNode_t  node)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

	if (NULL == list->tListNilNode.Next){
		list->tListNilNode.Next = node;
	}	
	else {
		list->Last->Next = node;
	}
	node->Prev = list->Last;
	list->Last = node;
	list->Count++;
	
    return status;
}

/******************************************************************************
*  Add a given node at the beginning of a list.
*/

SYSTEM_STATUS SYSTEMUTIL_DLIST_Prepend(SYSTEMUTIL_DLIST_List_t list,
                                           SYSTEMUTIL_DLIST_ListNode_t node)
{
	SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_FAILED;
	if((NULL == list) || (NULL == node))	{
		stat = SYSTEMUTIL_STATUS_NULL_POINTER;
	}
	else if((NULL != node->Next) || (NULL != node->Prev))	{
		stat = SYSTEMUTIL_STATUS_IN_USE;
	}
	else if (NULL == list->tListNilNode.Next){
		list->tListNilNode.Next = node;
		list->Last = node;
		list->Count++;
		stat = SYSTEMUTIL_STATUS_OK;
	}
	else	{
		/*change the head node to the new node*/
		node->Next = list->tListNilNode.Next;
		node->Prev = NULL;
		list->tListNilNode.Next->Prev = node;
		list->tListNilNode.Next = node;
		list->Count++;
		stat = SYSTEMUTIL_STATUS_OK;
	}
	return stat;
}
/******************************************************************************/
/** 
 * Insert the node 'newNode' into the list immediately before node 'thisNode'.
*/
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertBefore(SYSTEMUTIL_DLIST_List_t list,
                                                SYSTEMUTIL_DLIST_ListNode_t newNode,
                                                SYSTEMUTIL_DLIST_ListNode_t thisNode)
{
	SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_FAILED;
	if((NULL == list) || (NULL == newNode) || (NULL == thisNode))	{
		stat = SYSTEMUTIL_STATUS_NULL_POINTER;
	}
	else if((NULL != newNode->Next) || (NULL != newNode->Prev))	{
		stat = SYSTEMUTIL_STATUS_IN_USE;
	}
	else if(NULL == thisNode->Prev)	{
		stat = SYSTEMUTIL_DLIST_Prepend(list, newNode);
	}
	else	{
		/*Step1: make the Prev of newNode to the Prev of thisNode*/
		newNode->Prev = thisNode->Prev;
		/*Step2: make the Next of Prev of thisNode to the newNode*/
		thisNode->Prev->Next = newNode;
		/*Step3: make the Prev of thisNode to the newNode*/
		thisNode->Prev = newNode;
		/*Step4: make the Next of newNode to thisNode*/
		newNode->Next = thisNode;
		list->Count++;
		stat = SYSTEMUTIL_STATUS_OK;
	}
	return stat;
}

/******************************************************************************/
/**   
 * Insert the node 'newNode' into the list immediately after node 'thisNode'.
*/
SYSTEM_STATUS SYSTEMUTIL_DLIST_InsertAfter(SYSTEMUTIL_DLIST_List_t list,
                                               SYSTEMUTIL_DLIST_ListNode_t newNode,
                                               SYSTEMUTIL_DLIST_ListNode_t thisNode)
{
	SYSTEM_STATUS stat = SYSTEMUTIL_STATUS_FAILED;
	if((NULL == list) || (NULL == newNode) || (NULL == thisNode))	{
		stat = SYSTEMUTIL_STATUS_NULL_POINTER;
	}
	else if((NULL != newNode->Next) || (NULL != newNode->Prev))	{
		stat = SYSTEMUTIL_STATUS_IN_USE;
	}
	else if(NULL == thisNode->Next)	{
		stat = SYSTEMUTIL_DLIST_Append(list, newNode);
	}
	else	{
		/*Step1: make the Next of newNode to the Next of thisNode*/
		newNode->Next = thisNode->Next;
		/*Step2: make the Prev of Next of thisNode to the newNode*/
		thisNode->Next->Prev = newNode;
		/*Step3: make the Next of thisNode to the newNode*/
		thisNode->Next = newNode;
		/*Step4: make the Prev of newNode to thisNode*/
		newNode->Prev = thisNode;
		list->Count++;
		stat = SYSTEMUTIL_STATUS_OK;
	}
	return stat;
}

/******************************************************************************/
/*
 * Remove the node from the list and return it.
 */
SYSTEM_STATUS SYSTEMUTIL_DLIST_Remove(SYSTEMUTIL_DLIST_List_t  list,
		SYSTEMUTIL_DLIST_ListNode_t  del)
{
	SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
	bool	locked = false;
	
	SYSTEMUTIL_DLIST_RemoveUnprotected(list, del);
	
	return status;
}

/******************************************************************************/

/*
 * Destroy a dynamically allocated node.
 */

SYSTEM_STATUS SYSTEMUTIL_DLIST_NodeDestroy(SYSTEMUTIL_DLIST_ListNode_t  lnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;

   	switch(lnode->magic)
    {
        case SYSTEMUTIL_DLIST_MAGIC_DYNAMIC:
            lnode->magic = SYSTEMUTIL_DLIST_MAGIC_INVALID;
            break;

        case SYSTEMUTIL_DLIST_MAGIC_STATIC:
            lnode->magic = SYSTEMUTIL_DLIST_MAGIC_INVALID;
            break;

        default:
            /*PRINTERR(list->ctx,"SYSTEMUTIL_DLIST_DestroyNodes: unknown node ?");
            SYSTEMUTIL_FAIL(SYSTEMUTIL_STATUS_FAILED);*/
            break;
    }
	/* Free node */
	lnode->ctx->freeFn(lnode);
    return status;
}


/******************************************************************************/

/*
 * Free all of the nodes of a list. The list must contain only
 * dynamically allocated nodes. After this call, the list
 * is empty.
 */

SYSTEM_STATUS SYSTEMUTIL_DLIST_DestroyNodes(SYSTEMUTIL_DLIST_List_t  list)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t lnode;
	SYSTEMUTIL_DLIST_ListNode_t NextNode;

    /* Get first and last nodes */
    lnode = list->tListNilNode.Next;

    /* Destroy nodes */
    while (NULL != lnode)
    {
		NextNode =  lnode->Next;   
		SYSTEMUTIL_DLIST_RemoveUnprotected(list, lnode);
		SYSTEMUTIL_DLIST_NodeDestroy(lnode);
		lnode = NextNode;
    }
	list->tListNilNode.magic = SYSTEMUTIL_DLIST_MAGIC_INVALID;
	list->Last = NULL;
	list->tListNilNode.Prev = NULL;
	list->tListNilNode.Next = NULL;
	list->Count = 0;

    return status;
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_Count(SYSTEMUTIL_DLIST_List_t list,
									 SYSTEMUTIL_DLIST_Count_t * result)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
	*result = list->Count;
	return status;

}

void *SYSTEMUTIL_DLIST_NodeGet(SYSTEMUTIL_DLIST_ListNode_t lnode)
{
	return lnode->Data;
}
SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Next(SYSTEMUTIL_DLIST_List_t list,
												SYSTEMUTIL_DLIST_ListNode_t lnode)
{
	if (list == NULL || lnode == NULL)
    {
        return NULL;
    }
	else if (lnode->Next == NULL)
    {
        return NULL;
    }
	else return lnode->Next;

}

/*Retrieve a node's predecessor. If there is no predecessor, NULL is returned.*/

SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Prev(SYSTEMUTIL_DLIST_List_t list,
												  SYSTEMUTIL_DLIST_ListNode_t node)
{
	if (list == NULL || node == NULL)
    {
        return NULL;
    }
	else if (node->Prev == NULL)
    {
        return NULL;
    }
	else return node->Prev;

}

SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_First(SYSTEMUTIL_DLIST_List_t list)
{
    if (list == NULL)	{
        return NULL;
    }

	if (NULL == (list->tListNilNode.Next))	{
        return NULL;
    }
    else	{
        return list->tListNilNode.Next;
    }
}

SYSTEMUTIL_DLIST_ListNode_t SYSTEMUTIL_DLIST_Last(SYSTEMUTIL_DLIST_List_t list)
{
    if (list == NULL)	{
        return NULL;
    }
    else	{
        return list->Last;
    }
}

SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveFirst(SYSTEMUTIL_DLIST_List_t list, 
                                        SYSTEMUTIL_DLIST_ListNode_t* lnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    if(NULL == list)  
    {
        status = SYSTEMUTIL_STATUS_NULL_POINTER;
    }              
    else if(NULL == list->tListNilNode.Next)
	{
		status = SYSTEMUTIL_STATUS_EMPTY;
    } 
	else
    {                              
        *lnode = list->tListNilNode.Next;
        SYSTEMUTIL_DLIST_RemoveUnprotected(list, *lnode);
		if(NULL == list->tListNilNode.Next)
		{
			list->Last = NULL;
		}
    }
    return status;
}

/******************************************************************************/
SYSTEM_STATUS SYSTEMUTIL_DLIST_RemoveLast(SYSTEMUTIL_DLIST_List_t list,
                                        SYSTEMUTIL_DLIST_ListNode_t* lnode)
{
    SYSTEM_STATUS status = SYSTEMUTIL_STATUS_OK;
    if(NULL == list)  
    {
        status = SYSTEMUTIL_STATUS_NULL_POINTER;
    } 
	else if(NULL == list->tListNilNode.Next)
	{
		status = SYSTEMUTIL_STATUS_EMPTY;
    } 
    else        
    {
        *lnode = list->Last;
        list->Last = list->Last->Prev;
        SYSTEMUTIL_DLIST_RemoveUnprotected(list, *lnode);
    }
    return status;
}


