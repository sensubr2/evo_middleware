/**
 * @file    storage_event_management.c
 * 
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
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
 * @endverbatim
 *
 * @project         $project $
 * @component       $component $
 * @interface       $filename$
 * @identifier      $id   $
 * @creation        $date $
 * @author          $author $
 * @version         $revision $
 * @modification    $author:$$date:$$modtime:$
 *
 * @brief
 * 
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/ 
/*****************************************************************************/
/* posix headers */

/* private include */
#include <storage_priv.h>

/*****************************************************************************/
/*** E X T E R N *************************************************************/ 
/*****************************************************************************/

/*****************************************************************************/
/*** S T A T I C *************************************************************/ 
/*****************************************************************************/

/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/ 
/*****************************************************************************/
/**
 ******************************************************************
 *
 * @brief xstore_subscribe_events() subscribes to the events
 * that the API library can generate
 *
 * @param[in] events 
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
void xstore_subscribe_events(const uint32_t events)
{
   DBUG_ENTER("xstore_subscribe_events");
   DBUG_PRINT("xstore_subscribe_events", ("mock function"));
   DBUG_VOID_RETURN;
}

/**
 ******************************************************************
 *
 * @brief xstore_poll() determines which events have been generated
 *
 * @param[in] event -
 * @param[in] timeout -
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_poll(XStoreEvent  * const event, const int    timeout)
{
   DBUG_ENTER("xstore_poll");
   event ->event = 0U; /*Avoid MISARA dummy function*/
   DBUG_PRINT("xstore_poll", ("mock function"));
   DBUG_RETURN(0);
}

