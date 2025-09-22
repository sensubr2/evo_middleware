/** @file NU_DLList.c
 *  @brief Doubly linked list implementation.
 *  @par Copyright Notice:
 *  (c) NDS 2006
 *
 *  A fairly simple doubly linked list implementation. Provides queue/stack functionality and iterators.
 *  @todo Maybe add ordered lists?
 *  @see NU_DLList.h.
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ANSI / POSIX Headers. */
#include <stdbool.h>
#include <stddef.h>


/* Own Header. */
#include <NU_DLList.h>

/* ---------------------------------------------------------------------------------------------------------------------
 *  File-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

#define PRV_ITER_BEGIN    (1)
#define PRV_ITER_RUNNING  (2)
#define PRV_ITER_FINISHED (3)

/* ---------------------------------------------------------------------------------------------------------------------
 *  File-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

typedef struct NU_DLListNode_tag
{
    struct NU_DLListNode_tag *ptNext;
    struct NU_DLListNode_tag *ptPrev;
    void                     *pvData;
}PRV_DLListNodeT;

typedef struct NU_DLList_tag
{
    PRV_DLListNodeT*      ptHead;
    PRV_DLListNodeT*      ptTail;
    unsigned int          cnModified;
    int                   szList;
    NU_DLList_mallocFuncT pfMalloc;
    NU_DLList_freeFuncT   pfFree;
}PRV_DLListT;

/* ---------------------------------------------------------------------------------------------------------------------
 *  File-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/** Allocates memory for a node and initialises it.
 *
 *  @param[in] pkThis  DLList that will own the node.
 *  @param[in] pvData Data to add into the node.
 *
 *  @return The node, NULL if memory could not be allocated.
 */
static PRV_DLListNodeT* sDLList_kmNodeCreate(const PRV_DLListT* pkThis, void *pvData);

/** Frees a node, but not the data contained within the node.
 *
 *  @param[in] pkThis  DLList that created the node.
 *  @param[in] ptNode Node to free.
 */
static void sDLList_kmNodeDestroy(const PRV_DLListT* pkThis, PRV_DLListNodeT *ptNode);

/** Inserts a new node after an existing node.
 *
 *  @param[in] ptThis       List to add node to.
 *  @param[in] ptInsertNode Node to insert after.
 *  @param[in] ptNewNode    Node to insert.
 */
static void sDLList_mInsertAfter(PRV_DLListT *ptThis, PRV_DLListNodeT *ptInsertNode, PRV_DLListNodeT *ptNewNode);

/** Inserts a new node before an existing node.
 *
 *  @param[in] ptThis       List to add node to.
 *  @param[in] ptInsertNode Node to insert before.
 *  @param[in] ptNewNode    Node to insert.
 */
static void sDLList_mInsertBefore(PRV_DLListT *ptThis, PRV_DLListNodeT *ptInsertNode, PRV_DLListNodeT *ptNewNode);

/** Removes a node from the list and frees the memory associated with the node.
 *
 *  @param[in] ptThis List to remove node from.
 *  @param[in] ptNode Node to remove.
 *
 *  @return void* Data associated with the node.
 */
static void* sDLList_mRemoveNode(PRV_DLListT *ptThis, PRV_DLListNodeT *ptNode);

/** Returns either the next or previous object on the list for a given iterator.
 *
 *  @param[in] ptIterator Iterator to get the object for.
 *  @param[in] bNext      Specifies the direction of the retrieval. DLLIST_TRUE means the next item will be selected,
 *                        DLLIST_FALSE means the previous will be selected.
 *
 *  @return The object returned.
 */
static void* sDLListIterator_mGet(NU_DLListIteratorT *pThis, int bNext);

/**
 * Creates an empty, doubly linked list with custom allocation routines.
 *
 * The list will use the memory allocation routines pfMalloc and pfFree for allocating itself and all its elements.
 * If both pfMalloc and pfFree are NULL, default allocation will be used instead.
 *
 * @param[in] pfMalloc Function used to allocate the list and it’s elements internally.
 * @param[in] pfFree   Function used to deallocate the list and it’s elements internally.
 *
 * @return Pointer to the list, NULL if memory could not be allocated.
 */
PRV_DLListT* sDLList_Create(NU_DLList_mallocFuncT pfMalloc, NU_DLList_freeFuncT pfFree);

/**
 * Allocates memory using the supplied allocation function or default.
 *
 * @param[in] pfMalloc     Allocation function to use. Default is used if NULL.
 * @param[in] szAllocation Number of bytes to allocate. Passed on to allocation function without testing.
 *
 * @return The allocated memory (or NULL if failed).
 */
void* sAlloc(NU_DLList_mallocFuncT pfMalloc, int szAllocation);

/**
 * Frees memory using the supplied deallocation function or default.
 *
 *  @param[in] pfFree   Allocation function to use. Default is used if NULL.
 *  @param[in] pfMemory Memory previously allocated to free. Passed on to deallocation function without testing.
 */
void sFree(NU_DLList_freeFuncT pfFree, void* pMemory);

void PRV_kmSetIteratorWithCriteriaDirection(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList,
                                            NU_DLListConstCallBackFuncT pfCheckCriteria, void* pvParam,
                                            NU_DLListIterateDirectionT  eDirection);
/* ---------------------------------------------------------------------------------------------------------------------
 *  Implementation-scope function definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

PRV_DLListT* NU_DLList_Create(void)
{
    return sDLList_Create(NULL, NULL);
}

/*--------------------------------------------------------------------------------------------------------------------*/

PRV_DLListT* NU_DLList_CreateCustom(NU_DLList_mallocFuncT pfMalloc, NU_DLList_freeFuncT pfFree)
{
    return ((pfMalloc != NULL) && (pfFree != NULL)) ? sDLList_Create(pfMalloc, pfFree) : NULL;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void NU_DLList_mDestroy(PRV_DLListT *ptThis)
{
    NU_ASSERT(ptThis != NULL);
    
    while (ptThis->ptHead != NULL)
    {
        /* We are not freeing the data associated with the list. */
        (void)NU_DLList_mRemoveHead(ptThis);
    }
    sFree(ptThis->pfFree, ptThis);
}

/*--------------------------------------------------------------------------------------------------------------------*/

void NU_DLList_mInsertHead(PRV_DLListT *ptThis, void *pvData)
{
    PRV_DLListNodeT* ptNewNode;
    
    NU_ASSERT(ptThis != NULL);
    NU_ASSERT(pvData != NULL);
    
    /* Creates the node, sets next and prev to NULL. */
    ptNewNode = sDLList_kmNodeCreate(ptThis, pvData);
    if (ptNewNode != NULL)
    {
        if (ptThis->ptHead == NULL)
        {
            ptThis->ptHead = ptNewNode;
            ptThis->ptTail = ptNewNode;
            ptThis->szList++;
            ptThis->cnModified++;
        }
        else
        {
            sDLList_mInsertBefore(ptThis, ptThis->ptHead, ptNewNode);
        }
    }
}

/*--------------------------------------------------------------------------------------------------------------------*/

void NU_DLList_mInsertTail(PRV_DLListT *ptThis, void *pvData)
{
    PRV_DLListNodeT* ptNewNode;
    
    NU_ASSERT(pvData != NULL);
    NU_ASSERT(ptThis != NULL);
    
    /* Creates the node, sets next and prev to NULL. */
    if (ptThis->ptTail == NULL)
    {
        NU_DLList_mInsertHead(ptThis, pvData);
    }
    else
    {
        ptNewNode = sDLList_kmNodeCreate(ptThis, pvData);
        if (ptNewNode != NULL)
        {
            sDLList_mInsertAfter(ptThis, ptThis->ptTail, ptNewNode);
        }
    }
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* NU_DLList_mRemoveHead(PRV_DLListT *ptThis)
{
    void *pvData = NULL;

    NU_ASSERT(ptThis != NULL);
    
    if (ptThis->ptHead != NULL)
    {
        pvData = sDLList_mRemoveNode(ptThis, ptThis->ptHead);
    }
    
    return pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* NU_DLList_kmGetHead(const NU_DLListPtrT pktThis)
{
    NU_ASSERT(pktThis != NULL);

    return (pktThis->ptHead == NULL) ? NULL : pktThis->ptHead->pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* NU_DLList_kmGetTail(const NU_DLListPtrT pktThis)
{
    NU_ASSERT(pktThis != NULL);

    return (pktThis->ptTail == NULL) ? NULL : pktThis->ptTail->pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* NU_DLList_mRemoveTail(PRV_DLListT *ptThis)
{
    void *pvData = NULL;
   
    NU_ASSERT(ptThis != NULL);
 
    if (ptThis->ptTail != NULL)
    {
        pvData = sDLList_mRemoveNode(ptThis, ptThis->ptTail);
    }
    
    return pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

int NU_DLList_kmGetSize(const NU_DLListPtrT pktThis)
{
    NU_ASSERT(pktThis != NULL);

    return pktThis->szList;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void NU_DLList_kmSetIteratorWithCriteria(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList,
                                         NU_DLListConstCallBackFuncT pfCheckCriteria, void* pvParam)
{
    NU_ASSERT(pktThis != NULL);
    NU_ASSERT(piterList != NULL);
    
    piterList->l               = (PRV_DLListT*) pktThis; /* Loosing const is OK. List is not modified in THIS function. */
    piterList->cnModified      = pktThis->cnModified;
    piterList->eDirection      = NU_DLLIST_FORWARD_ITERATE;
    piterList->pfCheckCriteria = pfCheckCriteria;
    piterList->pvParam         = pvParam;
    piterList->iState         = PRV_ITER_BEGIN;

    /* Iterator direction removed to simplify interface. Reverse iterators can be added seperately if needed. */
    if (piterList->eDirection == NU_DLLIST_FORWARD_ITERATE)
    {
        piterList->ptCurrent = pktThis->ptHead;
    }
    else
    {
        piterList->ptCurrent = pktThis->ptTail;
    }
}

/*--------------------------------------------------------------------------------------------------------------------*/
void NU_DLList_kmSetIterator(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList)
{
    NU_DLList_kmSetIteratorWithCriteria(pktThis, piterList, NULL, NULL);
}

/*--------------------------------------------------------------------------------------------------------------------*/
void NU_DLList_kmSetReverseIterator(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList)
{
    PRV_kmSetIteratorWithCriteriaDirection(pktThis, piterList, NULL, NULL,NU_DLLIST_REVERSE_ITERATE);
}

/*--------------------------------------------------------------------------------------------------------------------*/
void PRV_kmSetIteratorWithCriteriaDirection(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList,
                                            NU_DLListConstCallBackFuncT pfCheckCriteria, void* pvParam,
                                            NU_DLListIterateDirectionT  eDirection)
{
    NU_ASSERT(pktThis != NULL);
    NU_ASSERT(piterList != NULL);
    
    piterList->l               = (PRV_DLListT*) pktThis; /* Loosing const is OK. List is not modified in THIS function. */
    piterList->cnModified      = pktThis->cnModified;
    piterList->eDirection      = eDirection;
    piterList->pfCheckCriteria = pfCheckCriteria;
    piterList->pvParam         = pvParam;
    piterList->iState          = PRV_ITER_BEGIN;

    /* Iterator direction removed to simplify interface. Reverse iterators can be added seperately if needed. */
    if (piterList->eDirection == NU_DLLIST_FORWARD_ITERATE)
    {
        piterList->ptCurrent = pktThis->ptHead;
    }
    else
    {
        piterList->ptCurrent = pktThis->ptTail;
    }
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* NU_DLListIterator_mGetNext(NU_DLListIteratorT *ptThis)
{
    void *pvData;
    
    if (ptThis->pfCheckCriteria != NULL)
    {
        pvData = sDLListIterator_mGet(ptThis, true);
        while ((pvData != NULL) && (ptThis->pfCheckCriteria(pvData, ptThis->pvParam) == 0))
        {
            pvData = sDLListIterator_mGet(ptThis, true);
        }
    }
    else
    {
        pvData = sDLListIterator_mGet(ptThis, true);
    }
    
    return pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void *NU_DLListIterator_mGetPrev(NU_DLListIteratorT *ptThis)
{
    void *pvData;
    
    if (ptThis->pfCheckCriteria != NULL)
    {
        pvData = sDLListIterator_mGet(ptThis, true);
        while ((pvData != NULL) && (ptThis->pfCheckCriteria(pvData, ptThis->pvParam) == 0))
        {
            pvData = sDLListIterator_mGet(ptThis, false);
        }
    }
    else
    {
        pvData = sDLListIterator_mGet(ptThis, false);
    }
    
    return pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* NU_DLListIterator_kmGetCurrent(const NU_DLListIteratorT *pktThis)
{
    NU_ASSERT(pktThis != NULL);

    return (pktThis->ptCurrent == NULL) ? NULL : pktThis->ptCurrent->pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* NU_DLListIterator_mDeleteCurrent(NU_DLListIteratorT *ptThis)
{
    void *pvData = NULL;
    PRV_DLListNodeT *ptNode;
    
    NU_ASSERT(ptThis != NULL);
    NU_ASSERT(ptThis->l != NULL);

    ptNode = ptThis->ptCurrent;

    if (ptNode != NULL)
    {
        if (ptThis->eDirection == NU_DLLIST_FORWARD_ITERATE)
        {
            if (ptNode->ptPrev != NULL)
            {
                ptThis->ptCurrent = ptNode->ptPrev;
            }
            else
            {
                /* This should be the first item on the list after deletion of the current node. */
                ptThis->iState = PRV_ITER_BEGIN;
                ptThis->ptCurrent = NULL;
            }
        }
        else
        {
            if (ptNode->ptNext != NULL)
            {
                ptThis->ptCurrent = ptNode->ptNext;
            }
            else
            {
                /* This should be the first item on the list after deletion of the current node. */
                ptThis->iState = PRV_ITER_BEGIN;
                ptThis->ptCurrent = NULL;
            }
        }
        
        /* As this iterator controlled the deletion, update the mod count. */
        ptThis->cnModified++;
        pvData = sDLList_mRemoveNode(ptThis->l, ptNode);
    }

    return pvData;
}

/* ---------------------------------------------------------------------------------------------------------------------
 * File-scope function definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

static PRV_DLListNodeT *sDLList_kmNodeCreate(const PRV_DLListT* pkThis, void *pvData)
{
    PRV_DLListNodeT *ptNode;
    
    ptNode = (PRV_DLListNodeT*)sAlloc(pkThis->pfMalloc, sizeof(ptNode[0]));
    if (ptNode != NULL)
    {
        ptNode->ptNext = NULL;
        ptNode->ptPrev = NULL;
        ptNode->pvData = pvData;
    }
    
    return ptNode;
}

/*--------------------------------------------------------------------------------------------------------------------*/

static void sDLList_kmNodeDestroy(const PRV_DLListT* pkThis, PRV_DLListNodeT *ptNode)
{
    sFree(pkThis->pfFree, ptNode);
}

/*--------------------------------------------------------------------------------------------------------------------*/

static void sDLList_mInsertAfter(PRV_DLListT *ptThis, PRV_DLListNodeT *ptInsertNode, PRV_DLListNodeT *ptNewNode)
{
    NU_ASSERT(ptThis != NULL);
    NU_ASSERT(ptInsertNode != NULL);
    NU_ASSERT(ptNewNode != NULL);
    
    ptNewNode->ptPrev = ptInsertNode;
    ptNewNode->ptNext = ptInsertNode->ptNext;
    ptThis->szList++;
    ptThis->cnModified++;
    
    if (ptNewNode->ptNext != NULL)
    {
        ptNewNode->ptNext->ptPrev = ptNewNode;
    }
    else
    {
        ptThis->ptTail = ptNewNode;
    }    
    
    ptInsertNode->ptNext = ptNewNode;
}

/*--------------------------------------------------------------------------------------------------------------------*/

static void sDLList_mInsertBefore(PRV_DLListT *ptThis, PRV_DLListNodeT *ptInsertNode, PRV_DLListNodeT *ptNewNode)
{
    NU_ASSERT(ptThis != NULL);
    NU_ASSERT(ptInsertNode != NULL);
    NU_ASSERT(ptNewNode != NULL);
    
    ptNewNode->ptPrev = ptInsertNode->ptPrev;
    ptNewNode->ptNext = ptInsertNode;
    ptThis->szList++;
    ptThis->cnModified++;
    
    if (ptNewNode->ptPrev != NULL)
    {
        ptNewNode->ptPrev->ptNext = ptNewNode;
    }
    else
    {
        ptThis->ptHead = ptNewNode;
    }
    
    ptInsertNode->ptPrev = ptNewNode;
}

/*--------------------------------------------------------------------------------------------------------------------*/

static void* sDLList_mRemoveNode(PRV_DLListT *ptThis, PRV_DLListNodeT *ptNode)
{
    void *pvData;
    
    NU_ASSERT(ptThis != NULL);
    NU_ASSERT(ptNode != NULL);
    NU_ASSERT(ptThis->szList > 0);
    
    pvData = ptNode->pvData;
    ptThis->cnModified++;
    ptThis->szList--;
    
    if (ptNode->ptPrev != NULL)
    {
        ptNode->ptPrev->ptNext = ptNode->ptNext;
    }
    else
    {
        ptThis->ptHead = ptNode->ptNext;
    }
    
    if (ptNode->ptNext != NULL)
    {
        ptNode->ptNext->ptPrev = ptNode->ptPrev;
    }
    else
    {
        ptThis->ptTail = ptNode->ptPrev;
    }
    
    sDLList_kmNodeDestroy(ptThis, ptNode);
    
    return pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

static void* sDLListIterator_mGet(NU_DLListIteratorT *ptThis, int bNext)
{
    void *pvData = NULL;
    PRV_DLListT* ptList;
    
    NU_ASSERT(ptThis != NULL);
    NU_ASSERT(ptThis->l != NULL);
    
    ptList = ptThis->l;
    
    /* The list has been modified, return NULL. */
    if (ptList->cnModified != ptThis->cnModified)
    {
        NU_ASSERT(ptThis->l->cnModified == ptThis->cnModified);
        ptThis->ptCurrent = NULL;
        ptThis->iState = PRV_ITER_FINISHED;
        return NULL;
    }
    
    /* We are running through the list. */
    if (ptThis->iState == PRV_ITER_RUNNING)
    {
        NU_ASSERT(ptThis->ptCurrent != NULL);
        
        if (ptThis->eDirection == NU_DLLIST_FORWARD_ITERATE)
        {
            ptThis->ptCurrent = (bNext ? ptThis->ptCurrent->ptNext : ptThis->ptCurrent->ptPrev);
        }
        else
        {
            ptThis->ptCurrent = (bNext ? ptThis->ptCurrent->ptPrev : ptThis->ptCurrent->ptNext);
        }
        
        if (ptThis->ptCurrent == NULL)
        {
            ptThis->iState = (bNext ? PRV_ITER_FINISHED : PRV_ITER_BEGIN);
        }
    }
    /* If we are at the beginning, go back makes no sense, likewise if we are at the end going forward makes no sense. */
    else if ((ptThis->iState == PRV_ITER_BEGIN && bNext) ||
             (ptThis->iState == PRV_ITER_FINISHED && !bNext))
    {
        if (ptThis->iState == PRV_ITER_BEGIN)
        {
            ptThis->ptCurrent = ((ptThis->eDirection == NU_DLLIST_FORWARD_ITERATE) ? ptList->ptHead : ptList->ptTail);
        }
        /* (ptIterator->iState == PRV_ITER_FINISHED) */
        else
        {
            ptThis->ptCurrent = ((ptThis->eDirection == NU_DLLIST_FORWARD_ITERATE) ? ptList->ptTail : ptList->ptHead);
        }
        
        ptThis->iState = PRV_ITER_RUNNING;
    }
    
    if (ptThis->ptCurrent != NULL)
    {
        pvData = ptThis->ptCurrent->pvData;
    }
    
    return pvData;
}

/*--------------------------------------------------------------------------------------------------------------------*/

PRV_DLListT* sDLList_Create(NU_DLList_mallocFuncT pfMalloc, NU_DLList_freeFuncT pfFree)
{
    PRV_DLListT *ptThis;
    
    NU_ASSERT(((pfMalloc == NULL) && (pfFree == NULL)) || ((pfMalloc != NULL) && (pfFree != NULL)));
    
    ptThis = (PRV_DLListT*)sAlloc(pfMalloc, sizeof(PRV_DLListT));
    
    if (ptThis != NULL)
    {
        ptThis->ptHead     = NULL;
        ptThis->ptTail     = NULL;
        ptThis->cnModified = 0;
        ptThis->szList     = 0;
        ptThis->pfMalloc   = pfMalloc;
        ptThis->pfFree     = pfFree;
    }
    
    return ptThis;
}

/*--------------------------------------------------------------------------------------------------------------------*/

void* sAlloc(NU_DLList_mallocFuncT pfMalloc, int szAllocation)
{
    if (pfMalloc != NULL)
    {
        return pfMalloc(szAllocation);
    }

    return NU_MALLOC(szAllocation);
}

/*--------------------------------------------------------------------------------------------------------------------*/

void sFree(NU_DLList_freeFuncT pfFree, void* pMemory)
{
    if (pfFree != NULL)
    {
        pfFree(pMemory);
    }
    else
    {
        NU_FREE(pMemory);
    }
}

/*
 * EOF.
 */

