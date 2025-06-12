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


#ifndef AVCU_PORT_H_
#define AVCU_PORT_H_

#include "xtvtypes.h"
#ifdef NDS_BUILD_SYSTEM_FUSION
#ifdef AVCU_STANDALONE
#include "avcu_wrapper.h"
#else
#include "system_common.h"
#endif
#else
#include "system_common.h"
#endif


/**	@brief Convert AVCU status code to FLM status code.
 *	@retval #appropriate FLM status code, to the given AVCU status code  */
XSTATUS 		AVCU_PORT_ConvertStatus2FLM(SYSTEM_STATUS 	avcu_status);

/**	@brief Convert FLM status code to system status code.
 *	@retval #appropriate system status code, to the given FLM status code  */
SYSTEM_STATUS 	AVCU_PORT_ConvertStatus2AVCU(XSTATUS 		flm_status);

#endif
