/*
  Copyright (c) Cisco Systems, Inc. 2013-

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/
#ifndef VWS_EVO_H
#define VWS_EVO_H

#include "vws.h"

EXTERN_C_BEGIN

/**
 *  @defgroup VWS_METHODS VWS Component Methods definition for VWS Run Level Request.
 *  @{
 */

/**  @brief Component Run Level Change call back
  *  @param[in] new_state The run level state that the client should change to
  *  @param[in] handle    An identifier unique to the component being addressed
  *  @retval #SYSINIT_STATUS_OK on success.
  *  @retval #SYSINIT_STATUS_NOT_OK on failure.
  *  Request the component to enter the specified run level
  */
SYSTEM_STATUS VWSS_Init(void);


/** @} */

EXTERN_C_END

#endif   /*VWS_EVO_H*/
