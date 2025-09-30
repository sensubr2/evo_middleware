/*
  Copyright (c) Cisco Systems, Inc. 2013

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifndef VWSC_HOUSEHOLD_DATA_H
#define VWSC_HOUSEHOLD_DATA_H

EXTERN_C_BEGIN

/** @brief Initialize household data module
 *  @retval #VWS_STATUS_OK on success. 
 *  @retval #VWS_STATUS_FAILED on failure. 
 */
SYSTEM_STATUS VWSC_HOUSEHOLD_DATA_Init(void);

/** @brief Terminate household data module
 *  @retval #VWS_STATUS_OK on success. 
 *  @retval #VWS_STATUS_FAILED on failure. 
 */
SYSTEM_STATUS VWSC_HOUSEHOLD_DATA_Term(void);


/** @brief Add household data custom headers
 *  @param[in] conn The connection
 *  @retval #VWS_STATUS_OK on success. 
 *  @retval #VWS_STATUS_FAILED on failure. 
 */
SYSTEM_STATUS VWSC_HOUSEHOLD_DATA_GetCustomHeaders(VWSC_Connection_t *conn);


EXTERN_C_END

#endif   /* VWSC_HOUSEHOLD_DATA_H */

