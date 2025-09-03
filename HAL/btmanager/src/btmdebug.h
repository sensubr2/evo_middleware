/*
  Copyright (c) 2016: Cisco Limited

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco Limited.
  Use of this material without an express licence from Cisco Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef _BTMDEBUG_H_
#define _BTMDEBUG_H_

#ifdef ENABLE_BTM_DEBUG
#include "apixdbg.h"
extern UBYTE g_btm_comp_id;

#define BTM_DEBUG_HEADER   g_btm_comp_id, __FILE__, __FUNCTION__, __LINE__
#define BTM_DEBUG(__TRIPLET__)  APIDebug __TRIPLET__

#else
#define BTM_DEBUG_HEADER   /*No Op*/
#define BTM_DEBUG(__TRIPLET__)   /*No Op*/
#endif /*ENABLE_BTM_DEBUG*/

#endif /*!_BTMDEBUG_H_*/