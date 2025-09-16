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
 * @brief MediaStreamer's truncate Interface. Is called from the 
 *        MSM PFM subcomponent
 *
 *
 */

#ifndef MS_TRUNCATE_H_
#define MS_TRUNCATE_H_

#include "systemlocator.h"
#include "xi64_conversion.h"   /* for xint64_t */

/******************************************************************************/

/**
 * @defgroup MS_TRUNCATE_InterfaceMethods MS Truncate Method Prototypes
 * @{
 */

/*===========================================================================*/
/**  @brief Instruct Media Streamer to truncate a shrec file to a given offset
 *
 *  Media Streamer should truncate the file to the given offset.
 *  This function can be used in 2 modes:
 *  1. safety is needed: safety_time and MDI+XTVFS safe positions should
 *     be taken into consideration for calculating truncate point.
 *     [used for recovery after power failure]
 *  2. no safety is needed, cut exactly at given offset.
 *     [used for garbage collecting]
 *
 *  Note: in the case where returned truncate point is 0 (all file has to be 
 *  truncated), files have NOT been cut, but should be deleted by upper layers.
 *
 *  @param[in] shrec_locator - the locator of the Shrec to truncate
 *  @param[in] offset_in_bytes - the offset to truncate from start shrec
 *  @param[in] is_safe_time_needed - whether safety time and safe positions
 *                                   from metadata and xtvfs are needed or not
 *  @param[in] safety_time - (in milliseconds) truncate to 
 *                           (offset_in_bytes - safety time). Can be 0.
 *  @param[out] p_truncate_point - returned point of truncate.
 *
 *  @return #MSM_STATUS_OK upon successful completion.
 *  @return #MSM_STATUS_NOT_OK on any error.
 *
 *  @temporal Synchronous - working on the caller thread! (Long)
 * 
 *  @pre  
 *  @post All files and data related to the given shrec are truncated (unless
 *        all the data should be removed, in which nothing was done).
 */
/*===========================================================================*/
SYSTEM_STATUS MS_TRUNCATE_Truncate(
    SYSTEMLOCATOR_Handle shrec_locator,
    xint64_t             offset_in_bytes,
    XBOOL                is_safe_time_needed,
    xint64_t             safety_time_milli,
    xint64_t            *p_final_offset_in_bytes);

/* @} */

#endif  /* MS_TRUNCATE_H_ */
