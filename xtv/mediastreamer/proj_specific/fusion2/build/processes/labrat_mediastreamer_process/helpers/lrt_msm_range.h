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
 * @brief APIs to test msm_range_api (refresh and updates) . 
 *
 */
#ifndef LRT_MSM_RANGE_H_
#define LRT_MSM_RANGE_H_

/*===========================================================================*/
/**  @brief Triger the range updates
 *
 *  @return 0
 *
 */
/*===========================================================================*/
int LRT_MSM_RANGE_InjectUpdate();

/*===========================================================================*/
/**  @brief Triger the range refresh 
 *
 *  @return 0
 *
 */
/*===========================================================================*/
int LRT_MSM_RANGE_SimCardOutIn();
/* @} */

#endif  /* LRT_HOOKS_H_ */



