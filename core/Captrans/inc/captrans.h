/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/**
 * @brief Caption Tanscoding (CAPTRANS)- Component Methods
 *
 * These are methods on the CAPTRANS component and not realised by an interface.
 * They are called by SYS init
 *
*/


#ifndef CAPTRANS_H_
#define CAPTRANS_H_


#include "system_common.h"

/** @cond PRIVATE_API */

/** @defgroup CAPTRANS_METHODS CAPTRANS Component Method Prototypes
  *  @{
  */

/**  @brief CAPTRANS Component Initialises the internal modules
  *  @param[in/out]  None
  *  @retval SYSINIT_STATUS_OK on success
  *  @retval SYSINIT_STATUS_NOT_OK on error
  *
  */
    SYSTEM_STATUS CAPTRANS_Initialise(void);

/** @} */

/** @endcond PUBLIC_API */

#endif

