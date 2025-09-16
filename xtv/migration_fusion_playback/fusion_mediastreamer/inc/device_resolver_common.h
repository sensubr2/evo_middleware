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
 * 
 * @file   device_resolver_common.h
 * @author Gal Moshitch
 * @date   Mon Aug  7 14:38:59 2006
 * 
 * @brief  Resolves the devices for a given connection. Long operations 
 *         are guaranteed not to be performed on the caller context. * 
 *  
 */

#ifndef DEVICE_RESOLVER_COMMON_H
#define DEVICE_RESOLVER_COMMON_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_types.h"
#include "device_resolver.h"
#include "common.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** 
 * @brief Handles the request to resolve a device path. 
 *        The implementation of this function is project dependant.
 * 
 * @param[in] xconnection xconnection on which to resolve the device
 * @param[in] dev_type Type of the device to resolve
 * @param[out] p_dev_path Buffer to store the device path in
 * @param[out] dev_path_max_len Max length of the path
 *
 * @return Result of the request to resolve the device
 */
PUBFUNC MS_STATUS HandleResolveDeviceRequest(
    XCONNECTION 	         xconnection,
    MS_DEVICE_TYPE         	 dev_type, 
    char                        *p_dev_path,
    uint32_t                     dev_path_max_len);

#endif /* DEVICE_RESOLVER_COMMON_H */

