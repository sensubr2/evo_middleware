/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef UMS_UPNP_ERR_H_
#define UMS_UPNP_ERR_H_

#include <stdint.h>

#include "system_common.h"
#include "ums_common.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_UPNP_ERR Retrieval of UPNP error description
 * @ingroup UMS_COMMON
 *
 * This module provides the facility to translate a given UPNP error code
 * to its corresponding error description
 */

/** @addtogroup UMS_UPNP_ERR
 * @{
 */

/** Mask used to retrieve the underlying UPnP error code number.
 *
 * Some error code numbers are used for multiple (proprietary) errors with the
 * upper bits indicating which error text to use in the response. */
#define UPNP_ERR_NUM_MASK 0x00000FFFu

/**Allocates and initializes error text table memory
 *
 * @return UMS_STATUS_OK : Table Allocation succeeds
 * @retval UMS_STATUS_FAILED - Table allocation failed.
 */
SYSTEM_STATUS UMS_ERR_Init(void);

/** Frees the error text table storage
*
* @return UMS_STATUS_OK  - Freeing succeeds or Already Freed
* @retval UMS_STATUS_FAILED - Freeing failed.
*/
SYSTEM_STATUS UMS_ERR_Term(void);

/** Sets the CDS error code and the corresponding error text
 *  The error code passed will be mapped to UPNP error code by masking the upper
 *  bits with 0xFFF before passing it to the network.
 *  The upper bits can be used to set alternate error text for the same UPNP
 *  error code .
 *
 * @param[in] upnp_err_code - UPNP error code
 * @param[in] upnp_err_text - Corresponding UPNP error txt
 * @return UMS_STATUS_OK - Setting the error code and text into the table succeeded
 * @return UMS_STATUS_FAILED - Setting the error code and text into the table failed
 */
SYSTEM_STATUS UMS_ERR_SetCDSErrTxt(int32_t upnp_err_code,
                                   const char *upnp_err_text);

/** Sets the SRS error code and its corresponding error
 *  The error code passed will be mapped to UPNP error code by masking the upper
 *  bits with 0xFFF before passing it to the network.
 *  The upper bits can be used to set alternate error text for the same UPNP
 *  error code .
 *
 * @param[in] upnp_err_code - UPNP error code
 * @param[in] upnp_err_text - Corresponding UPNP error txt
 * @return UMS_STATUS_OK - Setting the error code and text into the table succeeded
 * @return UMS_STATUS_FAILED - Setting the error code and text into the table failed
 */
SYSTEM_STATUS UMS_ERR_SetSRSErrTxt(int32_t upnp_err_code,
                                   const char *upnp_err_text);


/** Returns error text for a given CDS error code and returns the underlying
 * UPnP error code number.
 *
 * The input error code may have its upper bits set to indicate a proprietary
 * error code, where different error text is returned with a standard UPnP error
 * number. After the error text is identified by this function, the upper bits
 * of the error code are unset to return the correct UPnP error number.
 *
 * @param[in,out] err_code - Pointer to the UPnP error code
 *
 * @return corresponding error text or NULL if there is no match
 */
const char *UMS_ERR_GetCDSErrTxt(int32_t *err_code);

/** Returns error text for a given SRS error code and returns the underlying
 * UPnP error code number.
 *
 * The input error code may have its upper bits set to indicate a proprietary
 * error code, where different error text is returned with a standard UPnP error
 * number. After the error text is identified by this function, the upper bits
 * of the error code are unset to return the correct UPnP error number.
 *
 * @param[in,out] err_code - Pointer to SRS error code
 *
 * @return corresponding error text or NULL if there is no match
 */
const char *UMS_ERR_GetSRSErrTxt(int32_t *err_code);

/** @} */

/** @endcond */

#endif /* UMS_UPNP_ERR_H_ */
