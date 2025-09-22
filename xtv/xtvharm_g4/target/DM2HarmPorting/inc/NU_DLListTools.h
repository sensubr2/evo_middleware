#ifndef NU_DLLISTTOOLS_H
#define NU_DLLISTTOOLS_H

/**
 * @file NU_DLListTools.h
 * @brief Definitions for the NDS Utilities Doubly-Linked List tools.
 * @par Copyright Notice:
 * Harmonizer Framework
 * (c) NDS 2006
 *
 * The tools act as member functions upon the lists.
 * @n Some tools take a callback function as a parameter. This function is called for 1 to all elements of the list.
 * @see NU_DLList.h
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */
/* ANSI headers. */

/* POSIX headers. */
#include <stdbool.h>

/* Own headers. */
#include <NU_DLList.h>

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/*  --------------------------------------------------------------------------------------------------------------------
 *  Published-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/**
 * Executes a callback function for all elements in a Doubly-Linked List.
 *
 * @param[in] ptThis      The list whose elements to count.
 * @param[in] pfcbExecute The function to execute for each element. Return value is not used.
 * @param[in] pvParam     Parameter to pass to pfcbExecute.
 */
void NU_DLList_mRunForAll(NU_DLListPtrT ptThis, NU_DLListCallBackFuncT pfcbExecute, void* pvParam);

/**
 * Finds the first element in a Doubly-Linked List using a callback and removes the element from the list, delivering
 * it to the caller.
 *
 * @n The Callback must return non-zero to be found, or 0 not to be found.
 * @n The search stops at the end of the list or when a callback indicates "found".
 *
 * @param[in]  ptThis          The list whose elements to search.
 * @param[in]  pfcbCompare     The compare function.
 * @param[in]  pvParam         Parameter to pass to pfcbCompare.
 * @param[out] ppvFoundElement Set to the found element in the list. Set to NULL if not found. Can be NULL (in which
 *                             case the element is not given back to caller (which would indicate that the caller
 *                             doesn't have any cleanup to do inside the element).
 */
void NU_DLList_mFindAndRemove(NU_DLListPtrT ptThis, NU_DLListConstCallBackFuncT pfcbCompare, void* pvParam,
                              void** ppvFoundElement);

/**
 * Finds the first element in a Doubly-Linked List using a callback.
 *
 * The Callback must return non-zero to be found, or 0 not to be found.
 * The search stops at the end of the list or when a callback indicates "found".
 *
 * @param[in]  ptThis          The list whose elements to search.
 * @param[in]  pfcbCompare     The compare function.
 * @param[in]  pvParam         Parameter to pass to pfcbCompare.
 * @param[out] ppvFoundElement Set to the found element in the list. NULL if not found.
 */
void NU_DLList_kmFind(const NU_DLListPtrT ptThis, NU_DLListConstCallBackFuncT pfcbCompare, void* pvParam,
                      void** ppvFoundElement);

/**
 * Counts the number of elements in a Doubly-Linked List using a callback.
 *
 * The callback return values are grouped into three: below 0, equal to 0, and greater than 0.
 *
 * @param[in]  ptThis      The list whose elements to count.
 * @param[in]  pfcbCompare The compare function.
 * @param[in]  pvParam     Parameter to pass to pfcbCompare.
 * @param[out] pcnBelow    If non-NULL will be set to the number of callbacks returning less than 0.
 * @param[out] pcnEqual    If non-NULL will be set to the number of callbacks returning 0.
 * @param[out] pcnAbove    If non-NULL will be set to the number of callbacks returning greater than 0.
 */
void NU_DLList_kmCount(const NU_DLListPtrT ptThis, NU_DLListConstCallBackFuncT pfcbCompare, void* pvParam,
                       int* pcnBelow, int* pcnEqual, int* pcnAbove);

/**
 * Adds a tail to the list and specifies whether the add was successful.
 * 
 * @param[in] ptThis    The list to add to.
 * @param[in] pvElement The element to add to the list.
 * 
 * @return true if add was successful, false if not.
 */
bool NU_DLList_mTryInsertTail(NU_DLListPtrT ptThis, void* pvElement);


#endif /* #ifndef DLLISTTOOLS_H */
/*
 * EOF.
 */
