/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/**
 * @brief APIs to notify labrat of (normally) internal properties
 *
 */

#ifndef LRT_HOOKS_H_
#define LRT_HOOKS_H_

/*===========================================================================*/
/**  @brief Notifies labrat the this thread is up
 *
 *  @return 0
 *
 */
/*===========================================================================*/
int LRT_HOOKS_ThreadIsUp();

/*===========================================================================*/
/**  @brief Labrat hook for catching assert calls
 *
 *  @return 0
 *
 */
/*===========================================================================*/
int LRT_HOOKS_assert();
/* @} */

#endif  /* LRT_HOOKS_H_ */



