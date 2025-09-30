/*
  ===========================================================================
  Copyright (c) NDS Limited 2006
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
*/

#ifndef SD_MATCHER_PORT_H
#define SD_MATCHER_PORT_H

/* ~~~~~~~~ A MODULE'S TALE ~~~~~~~~~~
* See documentation in sd_matcher_port_mor.c */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "asmlib_sd_common.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/** @name Public Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/

/** @brief Creates the match Id to match splice\rule\index event
    
@param[in_out]  p_event     Splice\Rule\Index event forworded from Connection. match id field will be set.

@return #XSTATUS_OK 	-- The operation succeeded.
		@return Other #SYSTEM_STATUS value if an error occured.
    
@temporal Synchronous, Long
*/

SYSTEM_STATUS SD_MATCHER_SetMatch(ASMLIB_SD_EVENT *p_event);

#endif /* SD_MATCHER_PORT_H */
