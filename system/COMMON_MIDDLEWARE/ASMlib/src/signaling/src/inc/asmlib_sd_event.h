/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup sd_event sd_event
 * @{
 */
/**
 * 
 * @file   sd_event.h
 * @author Keren Tal
 * @date   Sun Dec 14 10:45:55 2008
 * 
 * @brief  Handle signaling events pool
 * 
 */
#ifndef SD_EVENT_H
#define SD_EVENT_H

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    

/* project include files */	
#include "asmlib_sd.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_common.h"
#include "asmlib_sd_caps.h" 

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** 
 * @brief Init the events pool
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa SD_EVENT_Term
 */
SYSTEM_STATUS SD_EVENT_Init(void);

/** 
 * @brief Terminate
 * @pre SD_EVENT_Init
 * 
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa SD_EVENT_Init
 */
SYSTEM_STATUS SD_EVENT_Term(void);

/** 
 * @brief Allocate entry in the events' pool for the given event type
 * 
 * @param event_type type ofthe event to allocate (bitmask, can include few types)
 * @param pp_event_buf pointer to returned event buffer
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa SD_EVENT_ReleaseEventBuffer
 */
SYSTEM_STATUS SD_EVENT_AllocateEventBuffer(
     ASM_SESSION_EVENT_TYPE   event_type,
    ASMLIB_SD_EVENT      **pp_event_buf);

/** 
 * @brief release event 
 * @pre SD_EVENT_AllocateEventBuffer
 * 
 * @param p_event_buf pointer to event to release
 * 
 * @return XSTATUS_OK upon success
 *         XSTATUS_ERROR otherwise 
 * 
 * @temporal synchronous, immediate
 * @sa SD_EVENT_AllocateEventBuffer
 */
SYSTEM_STATUS SD_EVENT_ReleaseEventBuffer(
     const ASMLIB_SD_EVENT       *p_event_buf);


/*****************************************************************************/
/* @}                                                                        */
/* End of Public Functions                                                   */
/*****************************************************************************/

#endif /* SD_EVENT_H */

/** @} end addtogroup sd_event
 */


