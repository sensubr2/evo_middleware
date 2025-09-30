#ifndef _NCM_DHCP_SERVER_H_
#define _NCM_DHCP_SERVER_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 ******************************************************************
 */

/*!
 * @addtogroup  NCM_DHCP_SERVER
 * @{
 */


/*!
 * @brief Get the first and last addresses of the DHCP server pool.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[in]  ifName                 Interface name hosting this DHCP server configuration.
 * @param[out] ifStartAddress         struct sockaddr_storage which contains the first IP address in the pool.
 * @param[out] ifEndAddress           struct sockaddr_storage which contains the last IP address in the pool.
 * @param[in]  ifFilter               Optional parsing filter. This is a bit field where zero or more of the
 *                                    @ref NCM_FILTER_ALL_ENTRIES "NCM_FILTER_*" flags are set.
 *
 * @retval #NCM_STATUS_OK                    The @p interfaces array has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p interfaces array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @see
 *
 * @code
 *
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DHCP_SERVER_GetAddressesPool(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        struct sockaddr_storage * poolStartAddress,
        struct sockaddr_storage * poolEndAddress,
        uint32_t                  poolFilter);



/*! @} */ /* NCM_DHCP_SERVER */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_DHCP_SERVER_H_ */
