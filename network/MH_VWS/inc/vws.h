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
#ifndef VWS_H
#define VWS_H

#include "vws_common.h"

EXTERN_C_BEGIN

/** @brief Initializes the VWS's API interface
 *  @retval #VWS_STATUS_OK if the call is successful.
 *  @retval #VWS_STATUS_ERROR if an error occurred during the call.
 *
 *  Initializes the PLANNER's AI interface
 */
SYSTEM_STATUS VWS_Init(void);


/** @brief Terminates the VWS's API interface
 *  @retval #VWS_STATUS_OK if the call is successful.
 *  @retval #VWS_STATUS_ERROR if an error occurred during the call.
 *
 *  Terminates the component's API interface and free all resources
 */
SYSTEM_STATUS VWS_Term(void);


/**
 * @brief Retrieves the VWS's version string, whose length cannot exceed
 *  COMPONENT_MAX_VERSION_STRING_LENGTH.
 * @param[out] pStaticVersionString   null terminated version string {SIZENULL SIZECONST(UNDEFINED)}
 * @retval #VWS_STATUS_OK
 */
SYSTEM_STATUS VWS_GetVersionString(char* pStaticVersionString);

/** @} */

EXTERN_C_END

#endif   /* VWS_H */
