/*
  Copyright (c) NDS Limited 2010
  
  P R O P R I E T A R Y  & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/


#ifndef AVCU_DIAG_LOG_H_
#define AVCU_DIAG_LOG_H_

#include "system_common.h"
#include "type.h"
#include "xtvtypes.h"
#include "apixdbg.h"
#include "coredbg.h"



#define DIAG_DECLARE_FUNCTION(fcn)	((void) (0))
char *Create_debug_message(char *fmt, ...);


#endif /* AVCU_DIAG_LOG_H_ */


