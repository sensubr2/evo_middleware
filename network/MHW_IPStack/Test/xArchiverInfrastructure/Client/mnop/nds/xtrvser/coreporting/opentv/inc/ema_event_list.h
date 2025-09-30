/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 
         Internal header to be used only within EMA scope.
         The list supports insert and remove operations, as well as iteration over
         the elements in the list.
         * IMPORTANT: THIS MODULE IS NOT THREAD SAFE *

    CODE STANDARDS - for developer to do:
    1. Add purpose details above
    2. Fill in function headers
    3. Translate comments to understandable English

  ===========================================================================
  VSS file:    $Workfile: ema_event_list.h $    $Revision: 5 $
  VSS last change:    $Author: Dkharito $    $Date: 3/27/03 12:47p $    $Modtime: 2/18/03 12:42p $
  
\*****************************************************************************/

#ifndef _EMA_EVENT_LIST_H_
#define _EMA_EVENT_LIST_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define EMALIST_ERR_ITEM_ALREADY_IN_LIST 2
#define EMALIST_ERR_MAX_SIZE_REACHED 3


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS EMALIST_init(void);
/*!<
  \Description: Initialize the list.
                To reinitialize, use EMALIST_clear.
  \Parameters: 
      \- void : 
  \Returns: return X_ERROR if list was already initialized.
\*===========================================================================*/

/*===========================================================================*/
XBOOL is_initialized(void);
/*!<
  \Description: Checks if the list is initialized.
  \Parameters: 
      \- void : 
  \Returns: XTRUE if the list is initialized. XFALSE else
\*===========================================================================*/

/*===========================================================================*/
void EMALIST_clear(void);
/*!<
  \Description: remove all elements from list and initializes it
  \Parameters: 
      \- void : 
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
XSTATUS EMALIST_insert_event(
            _in_ XLOCATOR_EVENT locator,
            _in_ XTIME          time);
/*!<
  \Description: Inserts the new event, sorted by time(earlier in time - earlier in list)
                When inserting a new element, there are two cases:
                1. The list is empty. In this case we simply make the element the first
                   in the list.
                2. The list is not empty. In this case we should distinguish three cases:
                    2.1 The element is becoming the first element
                    2.2 The element is getting in the middle
                    2.3 The element is becoming the last element
                There is no need to handle the iterator, since it will still point to
                the same event.
                But, the iterator may loose a new element that is inserted before it.
                E.g, if the iterator points to the end of the last 
                (_itr_index==LAST_INDEX_PLUS_ONE) and a new element is entered,
                the iterator will not see the new element.
                The call may return X_OK on success, and EMALIST_ERR_ITEM_ALREADY_IN_LIST
                or EMALIST_ERR_MAX_SIZE_REACHED on failure
  \Parameters: 
      \- locator : 
      \- time : 
  \Returns: EMALIST_ERR_MAX_SIZE_REACHED = not enough space
            EMALIST_ERR_ITEM_ALREADY_IN_LIST = already in list
            X_OK = insertion successful
\*===========================================================================*/

/*===========================================================================*/
XSTATUS EMALIST_remove_event(_in_ XLOCATOR_EVENT locator);
/*!<
  \Description: Removes an event from the list without changing the order
                When inserting a new element, there are two cases:
                1. The list is empty. In this case we simply return with X_ERROR.
                2. The list is not empty. In this case we should distinguish three cases:
                    2.1 The element is not in the list --> act same as 1
                    2.2 The element is the first in the list --> remove it and set _head_index
                    2.3 The element is not the first (either last or not) --> set the next event
                        of the previos element to the element that follows the removed one
                        (it may be LAST_INDEX_PLUS_ONE if it's the last element).
                The iterator is updated only if it is pointing at the removed element, and set to
                point the following element. It may turn from pointing to a valid element to point
                an invalid one, and in this case it will point LAST_INDEX_PLUS_ONE.
  \Parameters: 
      \- locator : 
  \Returns: X_ERROR if the event is not in the list
\*===========================================================================*/

/*===========================================================================*/
XBOOL EMALIST_is_event_in_list(_in_ XLOCATOR_EVENT locator);
/*!<
  \Description: Checks if event is in list
  \Parameters: 
      \- locator : 
  \Returns: XTRUE if event is in list, XFALSE otherwise
\*===========================================================================*/

/*===========================================================================*/
void EMALIST_get_time_by_locator(
            _in_  XLOCATOR_EVENT locator,
            _out_ XTIME          *pTime);
/*!<
  \Description: Return the time of the first event found with locator equal to
                'locator'. If event not found, sets pTime->time to 0
  \Parameters: 
      \- locator : 
      \- pTime : 
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
XSTATUS EMALIST_set_time_by_locator(
            _in_ XLOCATOR_EVENT locator,
            _in_ XTIME          time);
/*!<
  \Description: Sets the time of the event with this locator (implemented by
                removing and inserting)
  \Parameters: 
      \- locator : 
      \- time : 
  \Returns: X_OK if the locator was found. X_ERROR otherwise
\*===========================================================================*/

/*===========================================================================*/
XUSHORT EMALIST_get_num_nodes(void);
/*!<
  \Description: Returns the number of events currently in the list.
                Uses XUSHORT for future compatibility with larger list.
  \Parameters: 
      \- void : 
  \Returns: The number of events currently in the list.
\*===========================================================================*/

/*===========================================================================*/
XUSHORT EMALIST_get_max_nodes(void);
/*!<
  \Description: Returns the maximum number of elements that may be entered to the list 
  \Parameters: 
      \- void : 
  \Returns: The maximum number of elements that may be entered to the list 
\*===========================================================================*/

/*===========================================================================*/
XBOOL EMALIST_itr_set_first(void);
/*!<
  \Description: Set the iterator to point at the first element
  \Parameters: 
      \- void : 
  \Returns: XTRUE if the iterator points to a valid element after next operation,
            XFALSE otherwise.
\*===========================================================================*/

/*===========================================================================*/
XBOOL EMALIST_itr_set_next(void);
/*!<
  \Description: Advances the iterator to the next element.
                If the iterator currently points to a non valid element, nothing will change
  \Parameters: 
      \- void : 
  \Returns: XTRUE if the iterator points to a valid element after next operation,
            XFALSE otherwise.
\*===========================================================================*/

/*===========================================================================*/
XBOOL EMALIST_itr_is_valid(void);
/*!<
  \Description: Checks if iterator is valid.
  \Parameters: 
      \- void : 
  \Returns: XTRUE if the iterator points to a valid emlement, XFALSE otherwise
\*===========================================================================*/

/*===========================================================================*/
void EMALIST_itr_get_data(
            _out_ XLOCATOR_EVENT *pLocator,
            _out_ XTIME          *pTime,
            _out_ XBOOL          *pIsValid);
/*!<
  \Description: Retrieves the data of the currently pointed event.
  \Parameters: 
      \- pLocator : 
      \- pTime    : 
      \- pIsValid : Determines if the received event is valid.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
void EMALIST_DBG_print_list( _in_ FILE* fd);
/*!<
  \Description: uses DEBUG macro to print the content of the list.
  \Parameters: 
  \Returns: 
\*===========================================================================*/


#endif /* _EMA_EVENT_LIST_H_ */
