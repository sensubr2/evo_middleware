#ifndef _NCM_IP_H_
#define _NCM_IP_H_

/**
 ******************************************************************
 *
 * @file ncm_ip.h
 *
 * Copyright (c) NDS Limited 2010-2011
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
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


#ifdef __cplusplus
extern "C" {
#endif


/**************************/
/*        Include         */
/**************************/

/* NCM headers */
#include <ncm_types.h>                     /* NCM_IF_Name_t, ...        */


/***************************************************************************
 *          Defines
 ***************************************************************************/

/*!
 * @addtogroup  NCM_IP
 * @{
 */

/*!
 * @addtogroup  NCM_ROUTES
 * @{
 */


/*!
 * @brief Get the gateway address of the default route which use the interface @p ifName.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[in]  ifName                 Interface name used by the default route.
 * @param[out] ifGwAddress            The gateway IP address of the default route.
 * @param[in]  ifFilter               Optional parsing filter. This is a bitfield where zero or more of the
 *                                    @ref NCM_FILTER_ALL_ENTRIES "NCM_FILTER_*" flags are set.
 *
 * @retval #NCM_STATUS_OK                    The @p ifGwAddress has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p ifGwAddress has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @see NCM_IP_GetDNSAddresses()
 *
 * @code
 *
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IP_GetGateway(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        struct sockaddr_storage * ifGwAddress,
        uint32_t               ifFilter);

/*! @} */ /* NCM_ROUTES */

/*!
 * @addtogroup  NCM_DNS
 * @{
 */
/*!
 * @brief Get the DNS addresses retreived by the interface @p ifName.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[in]  ifName                 Interface name through which the DNS addresses has been retrieved.
 * @param[out] ifPrimaryDNSAddress    struct sockaddr_storage which contains the primary DNS IP address.
 * @param[out] ifSecondaryDNSAddress  struct sockaddr_storage which contains the secondary DNS IP address.
 * @param[in]  ifFilter               Optional parsing filter. This is a bitfield where zero or more of the
 *                                    @ref NCM_FILTER_ALL_ENTRIES "NCM_FILTER_*" flags are set.
 *
 * @retval #NCM_STATUS_OK                    The @p interfaces array has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p interfaces array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @see NCM_IP_GetGateway()
 *
 * @code
 *
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IP_GetDNSAddresses(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        struct sockaddr_storage * ifPrimaryDNSAddress,
        struct sockaddr_storage * ifSecondaryDNSAddress,
        uint32_t                  ifFilter);

/*! @} */ /* NCM_DNS */


/*!
 * @brief Get the addressing type of the interface @p ifName.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[in]  ifName                 Interface name.
 * @param[out] ifType                 The addressing type.
 *
 * @retval #NCM_STATUS_OK                    The @p interfaces array has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p interfaces array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @see  NCM_IF_GetInterfaces(), NCM_IF_GetInterfaceByName()
 *
 * @code
 *
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IP_GetAddressingType(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        NCM_IF_AddressingType_t * addressingType);




/*!
 * @brief Check validity of an ip address
 *
 * @param[in]  address            Pointer to the address to check.
 * @param[in]  flags              This is a bitmask of one or more @ref NCM_IP_ADDRESS_CHECK_RESERVED "NCM_IP_ADDRESS_CHECK_*".
 * @param[out] isValid            Pointer to the bool which will contains the result.
 *
 * @par Description:
 *  The implementation shall set the @p isValid bool accordingly to the tests required using the bitmask @p flags.\n
 *
 * @retval #NCM_STATUS_OK                    The @p isValid has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p result has failed.
 * @retval #NCM_STATUS_NO_MEMORY             NCM has not enough memory.
 *
 *
 */
SYSTEM_STATUS NCM_IP_IsValidAddress(
        const struct sockaddr_storage   * address,
        bool                            * isValid,
        uint32_t                          flags);


/*!
* @brief Get network addresses of a given interface
*
* @param[in]    sessionHandle      Session Handle.
* @param[in]    ifName             Interface name.
* @param[out]   addressHandles     Array of pointer where address handles must be stored.
* @param[in]    numHandles         Number of handles allocated in the array @p addressHandles.
* @param[out]   numHandles         Returned Number of filled handles in the @p addressHandles array.
* @param[in]    filter             Optional parsing filter. This is a bitfield where zero or more of the
*@ref NCM_FILTER_ALL_ENTRIES "NCM_FILTER_*" flags are set.
*
* @par Description:
*    The implementation shall complete the @p addressHandles array as far as space
*    allows, and set the @p numHandlesReturned field to the number of entries
*    completed.\n
*    If the network route list is too large to fit the allocated array,
*    the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
*    the implementation completes all the entries in the @p addressHandles array
*    and shall set the @p numHandles to the number of entries
*    available from the implementation (this number being greater than
*    @p numHandlesReturned). The client may call this function again having allocated
*    a larger array for @p addressHandles.
*
* @retval #NCM_STATUS_OK                The @p addressHandles array has been filled with success.
* @retval #NCM_STATUS_FAILURE           The filling of the @p addressHandles array has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER One or more parameters are invalid.
* @retval #NCM_STATUS_NO_CONFIG         The configuration is not opened.
* @retval #NCM_STATUS_NO_INTERFACE      The interface does not exist or is not supported.
* @retval #NCM_STATUS_OVERFLOW          The result has overflowed.
*					This will typically be due to the array being too small to fit all the information into.
*
* @see NCM_IF_AddAddress (), NCM_IF_DelAddress (),NCM_IF_GetAddresses()
*
*/
SYSTEM_STATUS NCM_IP_GetAddressHandles(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        NCM_IP_AddressHandle_t  * addressHandles,
        uint32_t                  numHandles,
        uint32_t                * numHandlesReturned,
        uint32_t                  filter);


/*!
* @brief Get the address associated to the given handle.
*
* @param[in] sessionHandle		Handle on the configuration to apply.
* @param[in] addressHandle	    Address handle.
* @param[out] address			Address to link to the handle.
* @param[out] prefixLength      Prefix length to link to the handle.
*
* @retval #NCM_STATUS_OK		The @p address address has been added with success.
* @retval #NCM_STATUS_FAILURE		The adding of the @p address address has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
*
* @pre	A NCM configuration shall be opened using the NCM session @p sessionHandle.
*
* @see NCM_IP_GetAddressHandles()
*
*
*/
SYSTEM_STATUS NCM_IP_GetAddress(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_IP_AddressHandle_t      addressHandle,
        struct sockaddr_storage   * address,
        uint32_t                  * prefixLength);


/*!
* @brief Get the address addressing type associated to the given handle.
*
* @param[in] sessionHandle		Handle on the configuration to apply.
* @param[in] addressHandle		Address handle.
* @param[in] addressAddressingType	Addressing type of the address handle.
*
* @retval #NCM_STATUS_OK		The @p ifAddressAddressingType address has been added with success.
* @retval #NCM_STATUS_FAILURE		The adding of the @p ifAddressAddressingType address has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
*
* @pre	A NCM configuration shall be opened using the NCM session @p sessionHandle.
*
* @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle()
*
*
*/
SYSTEM_STATUS NCM_IP_GetAddressAddressingType(
        NCM_SESSION_Handle_t      sessionHandle,
		NCM_IP_AddressHandle_t    addressHandle,
		NCM_IF_AddressingType_t * addressAddressingType);

/*!
* @brief Create an address handle for manipulating address in conf.
*
* @param[in]  sessionHandle			Handle on the configuration to apply.
* @param[in]  ifName				Interface for which the address is destined.
* @param[out] addressHandle			Address handle corresponding to the address.
*
* @retval #NCM_STATUS_OK				The @p ifAddressHandle address handle has been created with success.
* @retval #NCM_STATUS_FAILURE			The creation of the @p ifAddressHandle address handle has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
* @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
*
* @pre	A NCM configuration shall be opened using the NCM session @p sessionHandle.
*
* @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle()
*
*
*/
SYSTEM_STATUS NCM_IP_CreateAddressHandle(
		NCM_SESSION_Handle_t      sessionHandle,
		const NCM_IF_Name_t       ifName,
		NCM_IP_AddressHandle_t  * addressHandle);
/*!
* @brief Get the address type associated to the given handle.
*
* @param[in] sessionHandle		Handle on the configuration to apply.
* @param[in] ifAddressHandle		Address handle.
* @param[in] ifAddressAddressingType	Addressing type of the address handle.
*
* @retval #NCM_STATUS_OK				The address state has been retrieved with success.
* @retval #NCM_STATUS_FAILURE			The retrieve of the address state has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
*
* @pre	A NCM configuration shall be opened using the NCM session @p sessionHandle.
*
* @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle()
*/
SYSTEM_STATUS NCM_IP_GetAddressState(
		NCM_SESSION_Handle_t      sessionHandle,
		NCM_IP_AddressHandle_t    addressHandle,
		NCM_IP_AddressState_t   * addressState);


/*!
* @brief Get the address lifetime associated to the given handle.
*
* @param[in] sessionHandle		Handle on the configuration to apply.
* @param[in] addressHandle  	Address handle.
* @param[in] preferredLifetime	Preferred lifetime of the address handle.
* @param[in] validLifetime		Valid lifetime of the address handle.
*
* @retval #NCM_STATUS_OK				The address state has been retrieved with success.
* @retval #NCM_STATUS_FAILURE			The retrieve of the address state has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
*
* @pre	A NCM configuration shall be opened using the NCM session @p sessionHandle.
*
* @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle()
*/
SYSTEM_STATUS NCM_IP_GetAddressLifetime(
        NCM_SESSION_Handle_t	 	    sessionHandle,
        const NCM_IP_AddressHandle_t	addressHandle,
        NCM_Time_t        		      * preferredLifetime,
        NCM_Time_t        		      * validLifetime);


/*!
 * @brief Set an address value by its handle and add it in conf.
 *
 * @param[in] sessionHandle     	Session Handle.
 * @param[in] addressHandle       	Handler of the address to add.
 * @param[in] address				Standard socket structure containing the address used.
 * @param[in] prefixLength			Structure containing the length of the prefix (/netmask) used.
 *
 * @retval #NCM_STATUS_OK                    The @p ifAddressHandle address has been set and added with success.
 * @retval #NCM_STATUS_FAILURE               The adding of the @p ifAddressHandle address has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_EXIST                 The @p ifAddressHandle address already exists.
 * @retval #NCM_STATUS_ALREADY_DEFINED       The @p ifAddressHandle already exists.
 * @retval #NCM_STATUS_CONFIG_BUSY            The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle(), NCM_IP_CreateAddressHandle().
 */
SYSTEM_STATUS NCM_IP_SetAddress(
        NCM_SESSION_Handle_t              sessionHandle,
        NCM_IP_AddressHandle_t            addressHandle,
        const struct sockaddr_storage   * address,
        uint8_t                           prefixLength);


/*!
 * @brief Set an address using a prefix by its handle and add it in conf. Two type of algorithms are used for creating
* the complete address from prefix.
 *
 * @param[in] sessionHandle     	Session Handle.
 * @param[in] addressHandle       	Handler of the address to add.
 * @param[in] prefix				Standard socket structure containing the prefix used.
 * @param[in] prefixLength			Structure containing the length of the prefix (/netmask) used.
 *
 * @retval #NCM_STATUS_OK                    The @p ifAddressHandle address has been set and added with success.
 * @retval #NCM_STATUS_FAILURE               The adding of the @p ifAddressHandle address has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_EXIST                 The @p ifAddressHandle address already exists.
 * @retval #NCM_STATUS_ALREADY_DEFINED       The @p ifAddressHandle already exists.
 * @retval #NCM_STATUS_CONFIG_BUSY            The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle(), NCM_IP_CreateAddressHandle().
 */
SYSTEM_STATUS NCM_IP_SetAddressByPrefix(
        NCM_SESSION_Handle_t            sessionHandle,
        NCM_IP_AddressHandle_t          ifAddressHandle,
        const struct sockaddr_storage * prefix,
        uint8_t                         prefixLength);


/*!
 * @brief Delete an address by its handle.
 *
 * @param[in] sessionHandle     	Session Handle.
 * @param[in] addressHandle       Handler of the address to delete.
 *
 * @retval #NCM_STATUS_OK                    The @p ifAddressHandle address has been deleted with success.
 * @retval #NCM_STATUS_FAILURE               The deletion of the @p ifAddressHandle address has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_EXIST              The @p ifAddressHandle doesn't exist.
 * @retval #NCM_STATUS_CONFIG_BUSY            The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle(), NCM_IP_CreateAddressHandle(),
 * NCM_IP_SetAddress(),  NCM_IP_SetAddressByPrefix().
 */
SYSTEM_STATUS NCM_IP_DelAddressByHandle(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_IP_AddressHandle_t      addressHandle);


/*!
* @brief Enable and start autoconf addresss negotiation on the defined interface.
*
* @param[in] sessionHandle			Handle on the configuration to apply.
* @param[in] ifName					Interface for which the negotiation is done.
* @param[in] options				Options of the autoconf.
*
* @retval #NCM_STATUS_OK				The autoconf negotiation has succeed.
* @retval #NCM_STATUS_FAILURE			The autoconf negotiation has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
* @retval #NCM_STATUS_NO_INTERFACE      The interface does not exist or is not supported.
*
* @pre	A NCM configuration shall be opened using the NCM session @p sessionHandle.
*
* @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle()
*/
SYSTEM_STATUS NCM_IP_EnableAutoconf(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_IF_Name_t               interface,
        NCM_IP_AUTOCONF_Options_t   options);

/*!
* @brief Disable and stop autoconf addresss negotiation on the defined interface.
*
* @param[in] sessionHandle			Handle on the configuration to apply.
* @param[in] ifName					Interface for which the negotiation is stopped.
*
* @retval #NCM_STATUS_OK				Stopping autoconf negotiation has succeed.
* @retval #NCM_STATUS_FAILURE			Stopping autoconf negotiation has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
* @retval #NCM_STATUS_NO_INTERFACE      The interface does not exist or is not supported.
*
* @pre	A NCM configuration shall be opened using the NCM session @p sessionHandle.
*
* @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle()
*
*
*/
SYSTEM_STATUS NCM_IP_DisableAutoconf(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_IF_Name_t           interface);

/*!
* @brief Retrieve autoconf option on the defined interface.
*
* @param[in]  sessionHandle			Handle on the configuration to apply.
* @param[in]  ifName				Interface for which the negotiation is done.
* @param[out] options				Options of the autoconf.
*
* @retval #NCM_STATUS_OK				Retrieve autoconf option has succeed.
* @retval #NCM_STATUS_FAILURE			Retrieve autoconf option has failed.
* @retval #NCM_STATUS_INVALID_PARAMETER	One or more parameters are invalid.
* @retval #NCM_STATUS_NO_INTERFACE      The interface does not exist or is not supported.
*
*
* @see NCM_IP_GetAddressHandles(),NCM_IP_GetAddressByHandle()
*/
SYSTEM_STATUS NCM_IP_GetAutoconfOption(
        NCM_SESSION_Handle_t        sessionHandle,
        NCM_IF_Name_t               interface,
        NCM_IP_AUTOCONF_Options_t * options);

/*! @} */ /* NCM_IP */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_IP_H_ */
