#ifndef NU_DLLIST_H
#define NU_DLLIST_H
/**
 * @file NU_DLList.h
 * @brief Public interface for the DLLIST utility.
 * @par Copyright Notice:
 * (c) NDS 2006
 *
 * This is a generic doubly linked list implementation.
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* Adaptation header. */
#include <NU_Adaptation.h>

/* ---------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Callback functions for a Doubly-Linked List tool function.
 * The callback function will be called for elements of the list. The callback might modify the elements of list.
 * @param[in] pvListElement The element of the list.
 * @param[in] pvParam A customizable parameter sent to the callback from the original call.
 * @see DLList_mRunForAll
 */
typedef void (*NU_DLListCallBackFuncT)(void* pvListElement, void* pvParam);

/**
 * Const callback function for a Doubly-Linked List tool function.
 * The callback function will be called for elements of the list and will not modify the elements of the list.
 * @param[in] pvListElement The element of the list.
 * @param[in] pvParam A customizable parameter sent to the callback from the original call.
 * @return Depending on the callback.
 * @see DLList_kmFind
 * @see DLList_kmCount
 */
typedef int (*NU_DLListConstCallBackFuncT)(const void* kpvListElement, void* pvParam);

/**
 * Forward declaration of list handle.
 */
typedef struct NU_DLList_tag     *NU_DLListPtrT;

/**
 * Forward declaration of list's node handle.
 */
typedef struct NU_DLListNode_tag *NU_DLListNodePtrT;

/**
 * Function that allocates memory. Must have same API as that standard C malloc.
 *
 * Callback function used by the double linked list if requested. Memory will be freed using #NU_DLList_freeFuncT.
 *
 * @param[in] szBytes Number of bytes to allocate.
 *
 * @return The allocated buffer. NULL if allocation failed.
 */
typedef void* (*NU_DLList_mallocFuncT) (int szBytes);

/**
 * Function that deallocates previously allocated memory. Must have same API as that standard C free.
 *
 * Callback function used by the double linked list if requested. Memory must have been allocated using
 * #NU_DLList_mallocFuncT.
 *
 * @param[in] pvBuffer Buffer previously returned by #NU_DLList_mallocFuncT. Can be NULL.
 */
typedef void  (*NU_DLList_freeFuncT) (void* pvBuffer);

/**
 * Direction to iterate over list.
 */
typedef enum 
{
    NU_DLLIST_FORWARD_ITERATE, /**< List is iterated over from front to back. */
    NU_DLLIST_REVERSE_ITERATE  /**< List is iterated over from back to front. */
} NU_DLListIterateDirectionT;

/**
 * List iterator used when iterating over doubly-linked lists.
 *
 * This structure should not be modifed. It is intended to be used only internally.
 */
typedef struct NU_DLListIterator_tag
{
    NU_DLListPtrT               l;               /**< The list that must be iterated over. */
    NU_DLListNodePtrT           ptCurrent;       /**< The current item. */
    unsigned int                cnModified;      /**< Number of modifications to list using this iterator. */
    NU_DLListIterateDirectionT  eDirection;      /**< Iterator direction. */
    NU_DLListConstCallBackFuncT pfCheckCriteria; /**< Function called to check criteria for finding the next item.
                                                      Can be NULL. */
    void*                       pvParam;         /**< Parameter passed to pfCheckCriteria. */
    int                         iState;          /**< Current state of the iteration. Internal enumeration. */
} NU_DLListIteratorT;

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Creates an empty, doubly linked list.
 *
 * @return DLListPtrT Pointer to the list, NULL if memory could not be allocated.
 */
NU_DLListPtrT NU_DLList_Create(void);

/**
 * Creates an empty, doubly linked list with custom allocation routines.
 *
 * The list will use the memory allocation routines pfMalloc and pfFree for allocating itself and all its elements.
 *
 * @param[in] pfMalloc Function used to allocate the list and it’s elements internally.
 * @param[in] pfFree   Function used to deallocate the list and it’s elements internally.
 *
 * @return Pointer to the list, NULL if memory could not be allocated, or 1 or more arguments were NULL.
 */
NU_DLListPtrT NU_DLList_CreateCustom(NU_DLList_mallocFuncT pfMalloc, NU_DLList_freeFuncT pfFree);

/**
 * Destroys the list. 
 *
 * Note that it does not free any data stored in the list, just the nodes and the list itself.
 *
 * @param[in] ptThis List to destroy.
 */
void NU_DLList_mDestroy(NU_DLListPtrT ptThis);

/**
 * Inserts an object at the head of the list.
 *
 * @param[in,out] ptThis List to insert object into.
 * @param[in]     pvData Object to be inserted. Must not be NULL.
 */
void NU_DLList_mInsertHead(NU_DLListPtrT ptThis, void *pvData);

/**
 * Inserts a new node at the tail of the list.
 *
 * @param[in,out] ptThis List to insert object into.
 * @param[in]     pvData Object to be inserted. Must not be NULL.
 */
void NU_DLList_mInsertTail(NU_DLListPtrT ptThis, void *pvData);

/**
 * Removes the object at the head of the list.
 *
 * @param[in,out] ptThis List to remove object from
 *
 * @return void* Object that has been removed from the head.
 */
void* NU_DLList_mRemoveHead(NU_DLListPtrT ptThis);

/**
 * Gets the object at the head of the list.
 *
 * @param[in,out] pktThis List to get object from.
 *
 * @return void* Object that has been retrieved from the head.
 */
void* NU_DLList_kmGetHead(const NU_DLListPtrT pktThis);

/**
 * Gets the object at the tail of the list.
 * 
 * @param[in] pktThis List to get object from.
 *
 * @return void* Object that has been retrieved from the tail.
 */
void* NU_DLList_kmGetTail(const NU_DLListPtrT pktThis);

/**
 * Removes the tail of the list.
 *
 * @param[in] ptThis List to remove object from.
 *
 * @return void* Object that has been removed from the tail.
 */
void* NU_DLList_mRemoveTail(NU_DLListPtrT ptThis);

/**
 * Returns the size of the list.
 *
 * @param[in] ptThis List to get size of.
 *
 * @return int The size of the list.
 */
int NU_DLList_kmGetSize(const NU_DLListPtrT ptThis);

/**
 * Sets an iterator for use on a list.
 * 
 * This functions is const, since the this pointer (the list) is not altered within this function. However, if any
 * altering operations are called on the iterator (such as #NU_DLListIterator_mDeleteCurrent, the list will be modified.
 *
 * @param[in]  pktThis    List to set the iterator to iterate over.
 * @param[out] piterList  Iterator to set.
 */
void NU_DLList_kmSetIterator(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList);

/**
 * Sets a reverse iterator for use on a list.
 * 
 * This functions is const, since the this pointer (the list) is not altered within this function. However, if any
 * altering operations are called on the iterator (such as #NU_DLListIterator_mDeleteCurrent, the list will be modified.
 *
 * @param[in]  pktThis    List to set the iterator to iterate over.
 * @param[out] piterList  Iterator to set.
 */
void NU_DLList_kmSetReverseIterator(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList);

/**
 * Sets an iterator for use on a list.
 * 
 * This functions is const, since the this pointer (the list) is not altered within this function. However, if any
 * altering operations are called on the iterator (such as #NU_DLListIterator_mDeleteCurrent, the list will be modified.
 *
 * @param[in]  pktThis         List to set the iterator to iterate over.
 * @param[out] piterList       Iterator to set.
 * @param[in]  pfCheckCriteria Must return 1 if the criteria are met, 0 otherwise.
 * @param[in]  pvParam         Optional argument for pfCheckCriteria.
 */
void NU_DLList_kmSetIteratorWithCriteria(const NU_DLListPtrT pktThis, NU_DLListIteratorT *piterList,
                                         NU_DLListConstCallBackFuncT pfCheckCriteria, void *pvParam);

/**
 * Returns the next object on the list for a given iterator.
 *
 * @todo I am not sure that this description is correct. Elaborate!
 *
 * @param[in,out] ptThis Iterator to get the next object for.
 *
 * @return void*  The next object for the iterator.
 */
void* NU_DLListIterator_mGetNext(NU_DLListIteratorT *ptThis);

/**
 * Returns the previous object on the list for a given iterator.
 *
 * @todo I am not sure that this description is correct. Elaborate!
 *
 * @param[in,out] ptThis Iterator to get the previous object for.
 *
 * @return void* The previous object for the iterator.
 */
void* NU_DLListIterator_mGetPrev(NU_DLListIteratorT *ptThis);

/**
 * Returns the current object on the list for a given iterator.
 *
 * @param[in] pktThis Iterator to get the object for.
 *
 * @return void* The current object for the iterator.
 */
void* NU_DLListIterator_kmGetCurrent(const NU_DLListIteratorT *pktThis);

/**
 * Deletes the current object on the iterator, the iterator will then point to the previous object if it exists,
 * otherwise it will point to the first object.
 *
 * @param[in,out] ptThis Iterator to delete the current object for.
 *
 * @return void* The object that was deleted.
 */
void* NU_DLListIterator_mDeleteCurrent(NU_DLListIteratorT *ptThis);

#endif /* #ifndef NU_DLLIST_H. */

/*
 * EOF.
 */
