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

/** 
 * @addtogroup SD_CAPS
 * The following is the high level description of SD capabilities.
 *  @{
 *    The SD Component capabilities.
 *
 * @author  Keren Tal
 * @version 1.0.0 
 * @date    9/11/2008
 *
*/
/** @}
 * End of group belonging
 */

#ifndef SD_CAPS_H
#define SD_CAPS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "asm_mpl_session.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/**
 * @brief Section filter table id's - hard coded for SCTE projects
 * Note: for now, both SCTE and Rules arrives from SCTE protocol and
 * has the same table id. 
 */
#define SD_DEVICE_SPLICE_TABLE_ID  0xFC
#define SD_DEVICE_RULES_TABLE_ID   0xFC

/** @}
 * End of group belonging
 */

#endif /* SD_CAPS_H */


