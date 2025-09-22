/** @file DLListTools.c
 *  @brief Implementation of the Doubly-Linked List tools.
 *  @par Copyright Notice:
 *  (c) NDS 2006
 *
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Headers.
 * ---------------------------------------------------------------------------------------------------------------------
 */
/* ANSI headers. */
#include <stdlib.h>
#include <stdbool.h>

/* Own headers. */
#include <NU_DLList.h>
#include <NU_DLListTools.h>


/* ---------------------------------------------------------------------------------------------------------------------
 *  File-scope manifest constants.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  File-scoped type definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  File-scope variable definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  File-scope function prototypes.
 * ---------------------------------------------------------------------------------------------------------------------
 */

/* ---------------------------------------------------------------------------------------------------------------------
 *  Implementation-scope function definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */

void NU_DLList_mRunForAll(NU_DLListPtrT l, NU_DLListCallBackFuncT pfcbExecute, void* pvParam)
{
    NU_DLListIteratorT iterList;

    NU_DLList_kmSetIterator(l, &iterList);

    /* Iterate over all elements of list executing the callback. */
    for (;;)
    {
        void* pvElement = NU_DLListIterator_mGetNext(&iterList);

        if (pvElement == NULL)
        {
            break;
        }

        pfcbExecute(pvElement, pvParam);
    }
}

/* ------------------------------------------------------------------------------------------------------------------- */
void NU_DLList_kmFind(const NU_DLListPtrT l, NU_DLListConstCallBackFuncT pfcbCompare, void* pvParam,
                      void** ppvFoundElement)
{
    NU_DLListIteratorT iterList;

    NU_DLList_kmSetIterator(l, &iterList);

    /* Initialise "return value" to "Not found". */
    *ppvFoundElement = NULL;

    /* Iterate over all elements of list. */
    for (;;)
    {
        void* pvElement = NU_DLListIterator_mGetNext(&iterList);

        if (pvElement == NULL)
        {
            break;
        }

        /* If callback indicates "found", "return" element and stop search. */
        if (pfcbCompare(pvElement, pvParam) != 0)
        {
            *ppvFoundElement = pvElement;
            break;
        }
    }
}

/* ------------------------------------------------------------------------------------------------------------------- */

void NU_DLList_kmCount(const NU_DLListPtrT l, NU_DLListConstCallBackFuncT pfcbCompare, void* pvParam,
                       int* pcnBelow, int* pcnEqual, int* pcnAbove)
{
    NU_DLListIteratorT iterList;

    NU_DLList_kmSetIterator(l, &iterList);

    /* Initialise all counters that are specified by caller. */
    if (pcnBelow != NULL)
    {
        *pcnBelow = 0;
    }

    if (pcnEqual != NULL)
    {
        *pcnEqual = 0;
    }

    if (pcnAbove != NULL)
    {
        *pcnAbove = 0;
    }

    /* Iterate over all elements of list. */
    for (;;)
    {
        void* pvElement = NU_DLListIterator_mGetNext(&iterList);
        int iResult;

        if (pvElement == NULL)
        {
            break;
        }

        /* Execute the callback. */
        iResult = pfcbCompare(pvElement, pvParam);

        /* Increment the correct counter (one of "<0" "=0" ">0"). */
        if ((iResult < 0) && (pcnBelow != NULL))
        {
            (*pcnBelow)++;
        }
        if ((iResult == 0) && (pcnEqual != NULL))
        {
            (*pcnEqual)++;
        }
        if ((iResult > 0) && (pcnAbove != NULL))
        {
            (*pcnAbove)++;
        }
    }
}

bool NU_DLList_mTryInsertTail(NU_DLListPtrT l, void* pvElement)
{
    int cnElements = NU_DLList_kmGetSize(l);

    NU_DLList_mInsertTail(l, pvElement);

    return (cnElements != NU_DLList_kmGetSize(l));
}

void NU_DLList_mFindAndRemove(NU_DLListPtrT l, NU_DLListConstCallBackFuncT pfcbCompare, void* pvParam,
                              void** ppvFoundElement)
{
    void* pvElement;
    NU_DLListIteratorT iterList;

    NU_DLList_kmSetIterator(l, &iterList);

    /* Initialise "return value" to "Not found". */
    if (ppvFoundElement != NULL)
    {
        *ppvFoundElement = NULL;
    }

    /* Iterate over all elements of list. */
    for (;;)
    {
        pvElement = NU_DLListIterator_kmGetCurrent(&iterList);
        if (pvElement == NULL)
        {
            break;
        }

        /* If callback indicates "found", "return" element and delete it. */
        if (pfcbCompare(pvElement, pvParam) != 0)
        {
            if (ppvFoundElement != NULL)
            {
                *ppvFoundElement = pvElement;
            }
            (void) NU_DLListIterator_mDeleteCurrent(&iterList);

            break;
        }

        (void) NU_DLListIterator_mGetNext(&iterList);
    }
}

/* ---------------------------------------------------------------------------------------------------------------------
 * File-scope function definitions.
 * ---------------------------------------------------------------------------------------------------------------------
 */
