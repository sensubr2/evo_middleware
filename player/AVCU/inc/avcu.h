/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L 

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#ifndef AVCU_H_
#define AVCU_H_


#include "system_common.h"
#include "avcu_api.h"


/** @cond PRIVATE_API */

/**
 * @addtogroup AVCU_API
 * @{
 *
*/

/*===========================================================================*/
/**  @brief Returns component version string
  *  @param[out] pStaticVersionString null terminated version string
  *                                   {SIZENULL SIZECONST(COMPONENT_MAX_VERSION_STRING_LENGTH)}
  *  @return returns AVCU_VERSION_STATUS_OK if successful
  *
  *  Retrieves the standard component's version string, whose length cannot
  *  exceed COMPONENT_MAX_VERSION_STRING_LENGTH
  */
/*===========================================================================*/
SYSTEM_STATUS AVCU_GetVersionString(char* pStaticVersionString);


/** @} */

/** @endcond */


#endif /* AVCU_H_ */

