#ifndef _NCM_INTERFACE_H_
#define _NCM_INTERFACE_H_

#ifdef __cplusplus
extern "C" {
#endif

/**
 ******************************************************************
 *
 * Copyright (c) NDS Limited 2010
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

#include <systemutil_handle.h>             /* SYSTEMUTIL_HDL_Handle_t */
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */



/*!
 * @addtogroup  NCM_INTERFACE
 * @{
 */

/*!
 * @brief Interface structure to store the name, the type and the access Method of the interface.
 *
 * @see NCM_IF_GetInterfaces(), NCM_IF_GetInterfaceByName()
 *
 */
typedef struct
{
    NCM_IF_Name_t           name;           /*!< @brief  Name of the interface i.e. "eth0" */
    NCM_IF_Type_t           type;           /*!< @brief  Type of the interface one of the enum NCM_IF_Type_t. */
    NCM_IF_AccessMethod_t   accessMethod;   /*!< @brief  Access Method to the interface. This is a bitfield where zero or more of the @ref NCM_IF_ACCESS_METHOD_LOCAL "NCM_IF_ACCESS_METHOD_*" flags are set. */
} NCM_Interface_t;



/*!
 * @brief Get network interfaces local or remove.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[out] interfaces             Array of pointer where interfaces must be stored.
 * @param[in]  numInterfaces          Number of element allocated in the array @p interfaces.
 * @param[out] numInterfacesReturned  Number of filled element in the @p interfaces array.
 * @param[in]  accessMethodFilter     Optional AccessMethod filter. This is a bitfield where zero or more of the
 *                                    @ref NCM_IF_ACCESS_METHOD_LOCAL "NCM_IF_ACCESS_METHOD_*" flags are set.
 *
 * @par Description:
 *  The implementation shall complete the @p interfaces array as far as space
 *  allows, and set the @p numInterfacesReturned field to the number of entries
 *  completed.\n
 *  If the network interface list is too large to fit the allocated array,
 *  the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
 *  the implementation completes all the entries in the @p interfaces array
 *  and shall set the @p numInterfacesReturned to the number of entries
 *  available from the implementation (this number being greater than
 *  @p ifAddressesReturned). The client may call this function again having allocated
 *  a larger array for @p interfaces.
 *
 * @retval #NCM_STATUS_OK                    The @p interfaces array has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p interfaces array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will typically be due to the array being too small to fit all the information into.
 *
 * @see NCM_IF_GetInterfaceByName()
 *
 * @code
 *
 * #define K_NCM_TEST_INTERFACES_MAX_NB     64U
 *
 *  SYSINIT_STATUS           l_status = NCM_STATUS_FAILURE;
 *  NCM_SESSION_Handle_t     l_sess;
 *  struct ncm_event_status  l_event_status;
 *  NCM_Interface_t          l_interfaces[K_NCM_TEST_INTERFACES_MAX_NB];
 *  uint32_t                 l_numInterfacesReturned = K_NCM_TEST_INTERFACES_MAX_NB;
 *  uint32_t                 l_maxNumInterfacesReturned = 0U;
 *  NCM_IF_AccessMethod_t    l_accessMethodFilter = NCM_IF_ACCESS_ALL_METHODS;
 *  uint32_t                 l_i=0U, l_expected_evts = 3U;
 *
 *  / * Check the filtering for LOCAL interfaces. * /
 *  l_accessMethodFilter = NCM_IF_ACCESS_METHOD_LOCAL;
 *  l_status = NCM_IF_GetInterfaces(l_sess, l_interfaces,
 *                          K_NCM_TEST_INTERFACES_MAX_NB,
 *                          &l_numInterfacesReturned,
 *                          l_accessMethodFilter);
 *  if ( NCM_STATUS_OK != l_status )
 *  {
 *      NCM_TESTS_LOG_ERROR(("Failed to retrieve interfaces: %#lx.",
 *                      l_status));
 *  }
 *  else
 *  {
 *      NCM_TESTS_LOG_INFO(
 *              ("Getting following interfaces:"));
 *      for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *      {
 *          NCM_TESTS_LOG_INFO(("Interface \"%s\" type #%d access method #%d",
 *                  l_interfaces[l_i].name, l_interfaces[l_i].type, l_interfaces[l_i].accessMethod));
 *      }
 *  }
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetInterfaces(
                        NCM_SESSION_Handle_t   sessionHandle,
                        NCM_Interface_t      * interfaces,
                        uint32_t               numInterfaces,
                        uint32_t             * numInterfacesReturned,
                        NCM_IF_AccessMethod_t  accessMethodFilter);

/*!
 * @brief Get network interfaces local or remote from the type.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[out] interfaces             Array of pointer where interfaces must be stored.
 * @param[in]  numInterfaces          Number of element allocated in the array @p interfaces.
 * @param[out] numInterfacesReturned  Number of filled element in the @p interfaces array.
 * @param[in]  ifType                 Requested type of the interfaces. If type is @ref NCM_IF_TYPE_UNDEF, all interfaces are returned.
 * @param[in]  accessMethodFilter     Optional AccessMethod filter. This is a bitfield where zero or more of the
 *                                    @ref NCM_IF_ACCESS_METHOD_LOCAL "NCM_IF_ACCESS_METHOD_*" flags are set.
 *
 * @par Description:
 *  The implementation shall complete the @p interfaces array as far as space
 *  allows, and set the @p numInterfacesReturned field to the number of entries
 *  completed.\n
 *  If the network interface list is too large to fit the allocated array,
 *  the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
 *  the implementation completes all the entries in the @p interfaces array
 *  and shall set the @p numInterfacesReturned to the number of entries
 *  available from the implementation (this number being greater than
 *  @p ifAddressesReturned). The client may call this function again having allocated
 *  a larger array for @p interfaces.
 *
 * @retval #NCM_STATUS_OK                    The @p interfaces array has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p interfaces array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will typically be due to the array being too small to fit all the information into.
 *
 * @see NCM_IF_GetInterfaces(), NCM_IF_GetInterfaceByName()
 *
 * @code
 *
 * #define K_NCM_TEST_INTERFACES_MAX_NB     64U
 *
 *  SYSINIT_STATUS           l_status = NCM_STATUS_FAILURE;
 *  NCM_SESSION_Handle_t     l_sess;
 *  struct ncm_event_status  l_event_status;
 *  NCM_Interface_t          l_interfaces[K_NCM_TEST_INTERFACES_MAX_NB];
 *  uint32_t                 l_numInterfacesReturned = K_NCM_TEST_INTERFACES_MAX_NB;
 *  uint32_t                 l_maxNumInterfacesReturned = 0U;
 *  NCM_IF_Type_t            l_type = NCM_IF_TYPE_WIFI;
 *  NCM_IF_AccessMethod_t    l_accessMethodFilter = NCM_IF_ACCESS_METHOD_LOCAL;
 *  uint32_t                 l_i=0U, l_expected_evts = 3U;
 *
 *  / * Check the filtering for LOCAL Wifi interfaces. * /
 *  l_accessMethodFilter = NCM_IF_ACCESS_METHOD_LOCAL;
 *  l_status = NCM_IF_GetInterfacesByType(l_sess, l_interfaces,
 *                          K_NCM_TEST_INTERFACES_MAX_NB,
 *                          &l_numInterfacesReturned,
 *                          NCM_IF_TYPE_WIFI,
 *                          l_accessMethodFilter);
 *  if ( NCM_STATUS_OK != l_status )
 *  {
 *      NCM_TESTS_LOG_ERROR(("Failed to retrieve interfaces: %#lx.",
 *                      l_status));
 *  }
 *  else
 *  {
 *      NCM_TESTS_LOG_INFO(
 *              ("Getting following Wifi interfaces:"));
 *      for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *      {
 *          NCM_TESTS_LOG_INFO(("Interface \"%s\" type #%d access method #%d",
 *                  l_interfaces[l_i].name, l_interfaces[l_i].type, l_interfaces[l_i].accessMethod));
 *      }
 *  }
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetInterfacesByType(
                        NCM_SESSION_Handle_t   sessionHandle,
                        NCM_Interface_t      * interfaces,
                        uint32_t               numInterfaces,
                        uint32_t             * numInterfacesReturned,
                        NCM_IF_Type_t          ifType,
                        NCM_IF_AccessMethod_t  accessMethodFilter);


/*!
 * @brief Get a network interface according to the given interface name.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[in]  ifName                 Interface name to retrieved.
 * @param[out] interface              Pointer to interface.
 *
 * @retval #NCM_STATUS_OK                    The @p interface has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p interface array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     The parameter @p interface is invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface @p ifName does not exist or is not supported.
 *
 * @see NCM_IF_GetInterfaces()
 *
 * @code
 *
 * #define K_NCM_TEST_INTERFACES_MAX_NB     64U
 *
 *  SYSINIT_STATUS           l_status = NCM_STATUS_FAILURE;
 *  NCM_SESSION_Handle_t     l_sess;
 *  struct ncm_event_status  l_event_status;
 *  NCM_Interface_t          l_interfaces[K_NCM_TEST_INTERFACES_MAX_NB];
 *  uint32_t                 l_numInterfacesReturned = K_NCM_TEST_INTERFACES_MAX_NB;
 *  uint32_t                 l_maxNumInterfacesReturned = 0U;
 *  NCM_IF_AccessMethod_t    l_accessMethodFilter = NCM_IF_ACCESS_ALL_METHODS;
 *  uint32_t                 l_i=0U, l_expected_evts = 3U;
 *
 *  l_status = NCM_IF_GetInterfaceByName(l_sess,
 *                          s_eth_name,
 *                          l_interfaces);
 *  if ( NCM_STATUS_OK != l_status )
 *  {
 *      NCM_TESTS_LOG_ERROR(("Failed to retrieve interfaces: %#lx.",
 *                      l_status));
 *      IPLIB_FAIL(("NCM_STATUS_OK != NCM_IF_GetInterfaceByName(s_eth_name)"));
 *  }
 *  else
 *  {
 *      NCM_TESTS_LOG_INFO(
 *              ("Getting following interfaces:"));
 *      NCM_TESTS_LOG_INFO(("Interface \"%s\" type #%d access method #%d",
 *              l_interfaces[0U].name, l_interfaces[0U].type, l_interfaces[0U].accessMethod));
 *      IPLIB_PASS(("NCM_STATUS_OK == NCM_IF_GetInterfaceByName(s_eth_name)"));
 *
 *  }
 *
 * @endcode
 *
 */

SYSTEM_STATUS NCM_IF_GetInterfaceByName(
                        NCM_SESSION_Handle_t   sessionHandle,
                        const NCM_IF_Name_t    ifName,
                        NCM_Interface_t      * interface);


/*!
 * @brief Get the default LAN network interface for the platform.
 * If the default route is set, the outgoing interface of the route will be copied in the parameter @p interface.
 * Else, the parameter @p interface will be filled with the interface retrieved from the NCM configuration file.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[out] interface              Pointer to interface.
 *
 * @retval #NCM_STATUS_OK                   The @p interface has been filled with success.
 * @retval #NCM_STATUS_FAILURE              The filling of the @p interface has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         The default LAN interface is not defined within NCM configuration file for the platform.
 *
 * @see NCM_IF_GetInterfaces()
 *
 */
SYSTEM_STATUS NCM_IF_GetDefaultLANInterface(
                        NCM_SESSION_Handle_t    sessionHandle,
                        NCM_Interface_t       * interface);


/*!
 * @brief Get the default WAN network interface for the platform.
 * If an IPv6 enabled WAN interface is available, it will be returned in priority before the IPv4 WAN interface.
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[out] interface              Pointer to interface.
 *
 * @retval #NCM_STATUS_OK                   The @p interface has been filled with success.
 * @retval #NCM_STATUS_FAILURE              The filling of the @p interface has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         No WAN interface available.
 *
 * @see NCM_IF_GetInterfaces()
 *
 */
SYSTEM_STATUS NCM_IF_GetDefaultWANInterface(
                        NCM_SESSION_Handle_t    sessionHandle,
                        NCM_Interface_t       * interface);


/*!
 * @brief  Set the enabled state of a given interface
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle        Session Handle.
 * @param[in]  ifName               Interface name.
 * @param[in]  isEnabled            Enabled state value.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              The operation has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_IF_GetInterfaces(), NCM_IF_GetEnabled(),
 *
 * @code
 *
void function(NCM_SESSION_Handle_t sess, NCM_Interface_t interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    l_status = NCM_IF_SetEnabled(sess, interface.name, true);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_TESTS_LOG_INFO(("failed to enable interface \"%s\" with %#x",
                                    interface.name, l_status));
    }
    else {
        NCM_TESTS_LOG_INFO(("Enabled interface \"%s\"",
                                    interface.name));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_SetEnabled(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        bool                    isEnabled);


/*!
 * @brief  Get the enabled state of a given interface
 *
 * @param[in]  sessionHandle        Session Handle.
 * @param[in]  ifName               Interface name.
 * @param[out] isEnabled            Returned enabled state value.
 *
 * @retval #NCM_STATUS_OK                   The operation succeeded.
 * @retval #NCM_STATUS_FAILURE              The operation has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER    One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE         The interface does not exist or is not supported.
 *
 * @see NCM_IF_GetInterfaces(), NCM_IF_SetEnabled(),
 *
 * @code
 *
void function(NCM_SESSION_Handle_t sess, NCM_Interface_t interface)
{
    bool l_is_enabled = false;
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    l_status = NCM_IF_GetEnabled(sess, interface.name, &l_is_enabled);
    if(l_status != NCM_STATUS_OK)
    {
        NCM_TESTS_LOG_INFO(("failed to get interface \"%s\" enabled state with %#x",
                                    interface.name, l_status));
    }
    else {
        NCM_TESTS_LOG_INFO(("Interface \"%s\" is \"%s\"",
                                    interface.name, (l_is_enabled) ? "enabled" : "disabled"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetEnabled(
                        NCM_SESSION_Handle_t    sessionHandle,
                        const NCM_IF_Name_t     ifName,
                        bool                  * isEnabled);


/*!
 * @addtogroup  NCM_IF_ADDRESSES
 * @{
 */



/*!
 * @brief Get network addresses of a given interface
 *
 * @param[in]  sessionHandle          Session Handle.
 * @param[in]  ifName                 Interface name.
 * @param[out] ifAddresses            Array of pointer where addresses must be stored.
 * @param[in]  ifNumAddresses         Number of element allocated in the array @p ifAddresses.
 * @param[out] ifNumAddressesReturned Number of filled element in the @p ifAddresses array.
 * @param[in]  ifFilter               Optional parsing filter. This is a bitfield where zero or more of the
 *                                    @ref NCM_FILTER_ALL_ENTRIES "NCM_FILTER_*" flags are set.
 *
 * @par Description:
 *  The implementation shall complete the @p ifAddresses array as far as space
 *  allows, and set the @p ifNumAddressesReturned field to the number of entries
 *  completed.\n
 *  If the network route list is too large to fit the allocated array,
 *  the function shall return @ref NCM_STATUS_OVERFLOW. In this case,
 *  the implementation completes all the entries in the @p ifAddresses array
 *  and shall set the @p ifNumAddresses to the number of entries
 *  available from the implementation (this number being greater than
 *  @p ifAddressesReturned). The client may call this function again having allocated
 *  a larger array for @p ifAddresses.
 *
 * @retval #NCM_STATUS_OK                    The @p ifAddresses array has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The filling of the @p ifAddresses array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will typically be due to the array being too small to fit all the information into.
 *
 * @see NCM_IF_AddAddress(), NCM_IF_DelAddress(),
 *
 * @code
 *
#define K_NB_ADDRESSES 32
extern void display_addr(NCM_IF_Address_t *addr);

void function(NCM_SESSION_Handle_t l_sess)
{
    uint32_t l_nb_add = 0U;
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    NCM_IF_Address_t g_addr[K_NB_ADDRESSES];

    memset(&g_addr, 0, sizeof(g_addr));
    l_ret = NCM_IF_GetAddresses(
            l_sess,
            "eth0",
            NULL,
            0U,
            &l_nb_add,
            NCM_FILTER_IPV4_ENTRIES);
    if (l_nb_add > 0U)
    {
        if ( l_ret != NCM_STATUS_OVERFLOW )
        {
            LOG_ERROR(("Unexpected error when getting the number of addresses "
                     "of the interface \"eth0\" with a NULL pointer: %#lx.",
                     l_ret));
            LOG_ERROR(("NCM_STATUS_OVERFLOW != \
NCM_IF_GetAddresses(NULL, 0, &l_nb_add, NCM_FILTER_IPV4_ENTRIES)"));
        }
        else
        {
            LOG_INFO(("Expected failure (NCM_STATUS_OVERFLOW) "
                     "when getting the number (%lu) of addresses "
                     "of the interface \"eth0\" with a NULL pointer.",
                     l_nb_add));
            LOG_INFO(("NCM_STATUS_OVERFLOW == \
NCM_IF_GetAddresses(NULL, 0, &l_nb_add, NCM_FILTER_IPV4_ENTRIES)"));
        }
        if (l_nb_add <= K_NB_ADDRESSES)
        {
            l_ret = NCM_IF_GetAddresses(
                            l_sess,
                            "eth0",
                            g_addr,
                            l_nb_add,
                            &l_nb_add,
                            NCM_FILTER_IPV4_ENTRIES);
            if ( l_ret != NCM_STATUS_OK )
            {
                LOG_ERROR(("Failed to get all %lu addresses of the interface \"eth0\""
                         ": %#lx.", l_nb_add, l_ret));
                LOG_ERROR(("NCM_STATUS_OK != NCM_IF_GetAddresses()"));
            }
            else
            {
                LOG_INFO(("Getting all %lu address%s of the interface \"eth0\" "
                         "has succeeded.", l_nb_add, ((l_nb_add>1U)?"es":"")));
                LOG_INFO(("%li addresses has been retrieved:",
                            l_nb_add, l_nb_add>1U?"es":""));
                for (l_i = 0U; l_i < l_nb_add; l_i++ )
                {
                    LOG_INFO(("ADDRESS #%lu:", l_i));
                    display_addr(&(g_addr[l_i]));
                }
                LOG_INFO(("NCM_STATUS_OK == NCM_IF_GetAddresses()"));
            }
        }
        else
        {
            l_ret = NCM_IF_GetAddresses(
                            l_sess,
                            "eth0",
                            g_addr,
                            K_NB_ADDRESSES,
                            &l_nb_add,
                            NCM_FILTER_IPV4_ENTRIES);
            if ( l_ret != NCM_STATUS_OVERFLOW )
            {
                LOG_ERROR(("Failed to get the first %lu address%s "
                         "of the interface \"eth0\": %#lx.",
                         l_nb_add, ((l_nb_add>1U)?"es":""), l_ret));
                LOG_ERROR(("NCM_STATUS_OK != NCM_IF_GetAddresses()"));
            }
            else
            {
                LOG_INFO(("Getting the first %lu address%s "
                         "of the interface \"eth0\" has succeeded.",
                         l_nb_add, ((l_nb_add>1U)?"es":"")));
                LOG_INFO(("%lu address%s ha%s been retrieved:",
                            l_nb_add, l_nb_add>1U?"es":"", l_nb_add>1U?"ve":"s"));
                for (l_i = 0U; l_i < l_nb_add; l_i++ )
                {
                    LOG_INFO(("ADDRESS #%lu:", l_i));
                    display_addr(&(g_addr[l_i]));
                }
                LOG_INFO(("NCM_STATUS_OK == NCM_IF_GetAddresses()"));
            }
            / * We will need it in the next test * /
            l_nb_add = K_NB_ADDRESSES;
        }
    }
    else
    {
        if ( l_ret != NCM_STATUS_OK )
        {
            LOG_ERROR(("Unexpected error when getting the number of addresses "
                     "of the interface \"eth0\" with a NULL pointer: %#lx.",
                     l_ret));
            LOG_ERROR(("NCM_STATUS_OK != \
NCM_IF_GetAddresses(NULL, 0, &l_nb_add, NCM_FILTER_IPV4_ENTRIES)"));
        }
        else
        {
            LOG_INFO(("Getting the number (%lu) of addresses "
                     "of the interface \"eth0\" with a NULL pointer "
                     "has succeeded.", l_nb_add));
            LOG_ERROR(("NCM_STATUS_OK == \
NCM_IF_GetAddresses(NULL, 0, &l_nb_add, NCM_FILTER_IPV4_ENTRIES)"));
        }
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetAddresses(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        NCM_IF_Address_t     * ifAddresses,
        uint32_t               ifNumAddresses,
        uint32_t             * ifNumAddressesReturned,
        uint32_t               ifFilter);

/*!
 * @brief Add an address to an interface.
 *
 * @param[in] sessionHandle  Handle on the configuration to apply.
 * @param[in] ifName         Interface name.
 * @param[in] ifAddress      Address and prefix length to add to the interface.
 *
 * @retval #NCM_STATUS_OK                    The @p ifAddress address has been added with success.
 * @retval #NCM_STATUS_FAILURE               The adding of the @p ifAddress address has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_EXIST                 The @p ifAddress already exists.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_IF_DelAddress(), NCM_IF_GetAddresses(),
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    NCM_IF_Address_t l_addr;

    memset(&l_addr,0,sizeof(l_addr));
    l_addr.prefixLength = 24U;
    l_addr.address.ss_family = (sa_family_t)AF_INET;
    {
        struct sockaddr_in *ll_sin =
            (struct sockaddr_in *)(void*)&(l_addr.address);
        (void)inet_pton((int)AF_INET,
                "172.21.109.251",
                (void *)&(ll_sin->sin_addr));
    }
    l_status = NCM_IF_AddAddress(l_sess, "eth0", &l_addr);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_FAIL(("Unexpected error when adding address: %#lx.",
                    l_status));
    }
    else
    {
        LOG_PASS(("Adding the address has succeeded."));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_AddAddress(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifName,
        const NCM_IF_Address_t  * ifAddress);

/*!
 * @brief Delete an IP address of a given interface.
 *
 * @param[in] sessionHandle  Handle on the configuration to apply.
 * @param[in] ifName         Interface name.
 * @param[in] ifAddress      Pointer to the address and prefix length to delete to the interface.
 *
 * @retval #NCM_STATUS_OK                    The @p ifAddress address has been deleted with success.
 * @retval #NCM_STATUS_FAILURE               The deleting of the @p ifAddress address has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NO_EXIST              The @p ifAddress doesn't exist.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using this NCM session.
 *
 * @see NCM_IF_AddAddress(), NCM_IF_GetAddresses(),
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    NCM_IF_Address_t l_addr;

    memset(&l_addr,0,sizeof(l_addr));
    l_addr.prefixLength = 24U;
    l_addr.address.ss_family = (sa_family_t)AF_INET;
    {
        struct sockaddr_in *ll_sin =
            (struct sockaddr_in *)(void*)&(l_addr.address);
        (void)inet_pton((int)AF_INET,
                "172.21.109.251",
                (void *)&(ll_sin->sin_addr));
    }
    l_status = NCM_IF_DelAddress(l_sess, "eth0", &l_addr);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_FAIL(("Unexpected error when deleting address: %#lx.",
                    l_status));
    }
    else
    {
        LOG_PASS(("Deleting the address has succeeded."));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_DelAddress(
        NCM_SESSION_Handle_t     sessionHandle,
        const NCM_IF_Name_t      ifName,
        const NCM_IF_Address_t * ifAddress);

/*! @} */ /* NCM_IF_ADDRESSES */

/*!
 * @addtogroup  NCM_IF_FLAGS
 * @{
 */

/*!
 * @brief Get flags of a given interface
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] ifFlags       Flags to retrieve.
 * This is a bitmask of the @ref NCM_IF_FLAG_UP "NCM_IF_FLAG_*" constants shown below:
 *  @li @ref NCM_IF_FLAG_UP
 *  @li @ref NCM_IF_FLAG_BROADCAST
 *  @li @ref NCM_IF_FLAG_DEBUG
 *  @li @ref NCM_IF_FLAG_LOOPBACK
 *  @li @ref NCM_IF_FLAG_POINTOPOINT
 *  @li @ref NCM_IF_FLAG_RUNNING
 *  @li @ref NCM_IF_FLAG_NOARP
 *  @li @ref NCM_IF_FLAG_PROMISC
 *  @li @ref NCM_IF_FLAG_ALLMULTI
 *  @li @ref NCM_IF_FLAG_MULTICAST
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @see NCM_IF_SetFlags()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    NCM_IF_Flags_t l_flags = 0U;
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;

    l_ret = NCM_IF_GetFlags(l_sess, "eth0", &l_flags);
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to get the flags of the interface \"eth0\": %#lx.",
                l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_GetFlags()"));
    }
    else
    {
        LOG_INFO(("Getting the flags %#lx of the interface \"eth0\" "
                 "has succeeded.", l_flags));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_GetFlags()"));
    }

    if (l_flags != (NCM_IF_FLAG_UP|NCM_IF_FLAG_BROADCAST|
            NCM_IF_FLAG_DEBUG|NCM_IF_FLAG_RUNNING|NCM_IF_FLAG_MULTICAST))
    {
        LOG_ERROR(("The retrieved (%#lx) and the set (%#lx) flags "
                 "are DIFFERENT.",
                 (NCM_IF_FLAG_UP|NCM_IF_FLAG_BROADCAST|NCM_IF_FLAG_DEBUG
                  |NCM_IF_FLAG_RUNNING|NCM_IF_FLAG_MULTICAST),
                 l_flags));
        LOG_ERROR(("The flags are wrong!"));
    }
    else
    {
        LOG_INFO(("The retrieved flags %#lx of the interface \"eth0\" "
                 "are the same as the set one.",
                 l_flags));
        LOG_INFO(("The flags are correct"));
    }
}
 *
 * @endcode
 */
SYSTEM_STATUS NCM_IF_GetFlags(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        NCM_IF_Flags_t       * ifFlags);

/*!
 * @brief Set flags of a given interface
 *
 * @param[in] sessionHandle Handle on the configuration to apply.
 * @param[in] ifName        Interface name.
 * @param[in] ifFlags       Flags to set.
 * This is a bitmask of the @ref NCM_IF_FLAG_UP "NCM_IF_FLAG_*" constants shown below:
 *  @li @ref NCM_IF_FLAG_UP
 *  @li @ref NCM_IF_FLAG_BROADCAST
 *  @li @ref NCM_IF_FLAG_DEBUG
 *  @li @ref NCM_IF_FLAG_LOOPBACK
 *  @li @ref NCM_IF_FLAG_POINTOPOINT
 *  @li @ref NCM_IF_FLAG_RUNNING
 *  @li @ref NCM_IF_FLAG_NOARP
 *  @li @ref NCM_IF_FLAG_PROMISC
 *  @li @ref NCM_IF_FLAG_ALLMULTI
 *  @li @ref NCM_IF_FLAG_MULTICAST
 *
 *
 * @note
 * The function will update the flags. The previously configured flags are overwritten.
 * To put down an interface, you should unset the flag @ref NCM_IF_FLAG_UP.
 * Note that when the DHCP is started on an interface, the flag is set to UP.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been set with success.
 * @retval #NCM_STATUS_FAILURE               The setting of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 * @pre  If the interface is set to down (unset the flag UP), all routes using the interface will be removed by the TCP/IP stack. NCM won't be aware of these changes.
 *
 * @see NCM_IF_GetFlags()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;

    NCM_IF_Flags_t l_flags = (NCM_IF_Flags_t)(NCM_IF_FLAG_UP|NCM_IF_FLAG_BROADCAST|
                                              NCM_IF_FLAG_RUNNING|NCM_IF_FLAG_MULTICAST);
    l_ret = NCM_IF_SetFlags(l_sess, "eth0", &l_flags);
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to set the flags "
                 "of the interface \"eth0\": %#lx.",
                 l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_SetFlags()."));
    }
    else
    {
        LOG_INFO(("Setting the flags (%#lx) of the interface \"eth0\" "
                 "has succeeded.", l_flags));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_SetFlags()."));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_SetFlags(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        const NCM_IF_Flags_t * ifFlags);

/*! @} */ /* NCM_IF_FLAGS */

/*!
 * @addtogroup  NCM_IF_HWADDRESS
 * @{
 */
/*! @brief Get the Hardware address of a given interface
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] ifHWAddress   Pointer to the hardware address.
 *
 * @retval #NCM_STATUS_OK                    The @p ifHWAddress hardware address has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifHWAddress hardware address has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_IF_HWAddress_t  l_hwaddr;

    memset(&l_hwaddr, 0, sizeof(l_hwaddr));
    l_ret = NCM_IF_GetHWAddress(l_sess, "eth0", &l_hwaddr);
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to get the hardware address "
                 "of the interface \"eth0\": %#lx.",
                 l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_GetHWAddress()"));
    }
    else
    {
        LOG_INFO(("Getting the hardware address on the interface \"eth0\" "
                 "has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_GetHWAddress()"));
    }

    if (l_hwaddr.addressType != NCM_IF_HW_ADDR_TYPE_ETHERNET)
    {
        LOG_ERROR(("BAD hardware address type: %x.",
                    l_hwaddr.addressType));
        LOG_ERROR(("The type of the retrieved hardware address is wrong!"));
    }
    else
    {
        LOG_INFO(("The hardware address type of the interface \"eth0\""
                 " is Ethernet."));
        LOG_INFO(("The hardware address is : "
                    "(%u) %02x:%02x:%02x:%02x:%02x:%02x.",
                    l_hwaddr.addressType,
                    l_hwaddr.address.ethernet[0],
                    l_hwaddr.address.ethernet[1],
                    l_hwaddr.address.ethernet[2],
                    l_hwaddr.address.ethernet[3],
                    l_hwaddr.address.ethernet[4],
                    l_hwaddr.address.ethernet[5]));
        LOG_INFO(("The type of the retrieved hardware address is correct."));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetHWAddress(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        NCM_IF_HWAddress_t   * ifHWAddress);

/*! @} */ /* NCM_IF_HWADDRESS */


/*!
 * @addtogroup  NCM_IF_STATISTICS
 * @{
 */
/*! @brief Get Statistics of a given interface
 *
 * @param[in]  sessionHandle Session handle.
 * @param[in]  ifName        Interface name.
 * @param[out] ifStats       Pointer to a NCM_IF_Stats_t structure where the statistics about the interface will be copied.
 *
 * @retval #NCM_STATUS_OK                    The @p ifStats interface statistics have been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifStats interface statistics has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @see NCM_IF_ResetStats()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_IF_Stats_t      l_stats;

    memset(&l_stats, 0, sizeof(l_stats));
    l_ret = NCM_IF_GetStats(l_sess, "eth0", &l_stats);
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to get the statistics of the interface \"eth0\": %#lx.",
                "eth0"));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_GetStats()"));
    }
    else
    {
        LOG_INFO(("Getting the statistics of the interface \"eth0\" "
                 "has succeeded:"));
        LOG_INFO(("TX bytes         : %lu.", l_stats.tx.bytes));
        LOG_INFO(("TX packetsSent   : %lu.", l_stats.tx.packetsSent));
        LOG_INFO(("TX packetErrors  : %lu.", l_stats.tx.packetErrors));
        LOG_INFO(("TX packetsDropped: %lu.", l_stats.tx.packetsDropped));
        LOG_INFO(("TX collisions    : %lu.", l_stats.tx.collisions));
        LOG_INFO(("RX bytes          : %lu.", l_stats.rx.bytes));
        LOG_INFO(("RX packetsReceived: %lu.", l_stats.rx.packetsReceived));
        LOG_INFO(("RX packetErrors   : %lu.", l_stats.rx.packetErrors));
        LOG_INFO(("RX packetsDropped : %lu.", l_stats.rx.packetsDropped));
        LOG_INFO(("RX multicast      : %lu.", l_stats.rx.multicast));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_GetStats()"));
    }

}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetStats(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        NCM_IF_Stats_t       * ifStats);

/*!
 * @brief Reset Statistics of a given interface
 *
 * @param[in] sessionHandle Handle on the configuration to apply.
 * @param[in] ifName        Interface name.
 *
 * @retval #NCM_STATUS_OK                    The interface statistics has been set to zero with success.
 * @retval #NCM_STATUS_FAILURE               The resetting of the interface statistics has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_IF_GetStats()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;

    l_ret = NCM_IF_ResetStats(l_sess, "eth0");
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to reset the statistics of the interface \"eth0\":"
                 "%#lx.", l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_ResetStats()"));
    }
    else
    {
        LOG_INFO(("Resetting the statistics of the interface \"eth0\" "
                 "has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_ResetStats()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_ResetStats(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName);

/*! @} */ /* NCM_IF_STATISTICS */

/*!
 * @addtogroup  NCM_IF_MTU
 * @{
 */
/*!
 * @brief Get the MTU of a given interface
 *
 * @param[in]  sessionHandle Session handle.
 * @param[in]  ifName        Interface name.
 * @param[out] ifMtu         Pointer to the interface MTU value in bytes.
 *
 * @retval #NCM_STATUS_OK                    The interface MTU has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the interface MTU has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @see NCM_IF_SetMTU()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_IF_MTU_t        l_mtu = 0U;

    l_ret = NCM_IF_GetMTU(l_sess, "eth0", &l_mtu);
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to get the MTU of the interface \"eth0\": %#lx.",
                  l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_GetMTU()"));
    }
    else
    {
        LOG_INFO(("Getting the MTU (%lu) on the interface \"eth0\" has succeeded.",
                 l_mtu));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_GetMTU()"));
    }

    if (l_mtu != 1500U)
    {
        LOG_ERROR(("The retrieved (%lu) and the set (%lu) MTU are DIFFERENT.",
                 l_mtu, 1500U));
        LOG_ERROR(("The MTU is wrong!"));
    }
    else
    {
        LOG_INFO(("The retrieved MTU (%lu) of the interface \"eth0\" "
                 "are the same as the set one.",
                 l_mtu));
        LOG_INFO(("The MTU is correct."));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetMTU(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        NCM_IF_MTU_t         * ifMtu);

/*! @brief Set the MTU of a given interface
 *
 * @param[in] sessionHandle Handle on the configuration to apply.
 * @param[in] ifName        Interface name.
 * @param[in] ifMtu         Pointer to the MTU value in bytes. Shall be greater than 68 for IPv4 support and 1280 for IPv6 support.
 *
 * @retval #NCM_STATUS_OK                    The interface MTU has been set with success.
 * @retval #NCM_STATUS_FAILURE               The setting of the interface MTU has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @see NCM_IF_GetMTU()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_IF_MTU_t        l_mtu = 1400U;

    l_ret = NCM_IF_SetMTU(l_sess, "eth0", &l_mtu);
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to setting the MTU (%lu) on the interface \"eth0\": %#lx.",
                l_mtu, l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_SetMTU(1400)"));
    }
    else
    {
        LOG_INFO(("Setting the MTU (%lu) on the interface \"eth0\" has succeeded.",
                 l_mtu));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_SetMTU(1400)"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_SetMTU(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        const NCM_IF_MTU_t   * ifMtu);

/*! @} */ /* NCM_IF_MTU */


/*!
 * @addtogroup  NCM_IF_LINK
 * @{
 */

/*!
 * @brief Get the transport physical link status.
 *
 * @param[in]  sessionHandle               Session handle.
 * @param[in]  ifName                      Interface name.
 * @param[out] ifTransportPhysicalSettings Pointer to the transport physical settings currently set on the interface.
 * @param[out] ifTransportPhysicalCarrier  Pointer to the transport physical carrier. True if the carrier is detected (So the ethernet cable is plugged).
 *
 * @retval #NCM_STATUS_OK                    The @p ifTransportPhysicalSettings transport physical settings and the @p ifTransportPhysicalCarrier
 *                                           transport physical carrier have been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifTransportPhysicalSettings transport physical settings and
 *                                           the @p ifTransportPhysicalCarrier transport physical carrier have failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    bool                                l_carrier = false;
    SYSTEM_STATUS                       l_ret = NCM_STATUS_FAILURE;
    NCM_IF_TransportPhysicalSettings_t  l_if_tr_ph_st;

    memset(&l_if_tr_ph_st, 0, sizeof(l_if_tr_ph_st));
    l_ret = NCM_IF_GetTransportPhysicalStatus(
                    l_sess,
                    "eth0",
                    &l_if_tr_ph_st,
                    &l_carrier);
    if ( l_ret != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to get the Transport Physical Status and Carrier "
                 "of the interface \"eth0\": %#lx.", l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_GetTransportPhysicalStatus()"));
    }
    else
    {
        LOG_INFO(("Getting the Transport Physical Status and Carrier "
                 "of the interface \"eth0\" has succeeded:"));
        LOG_INFO(("Physical Transport carrier: %s, speed: %s, duplex: %s.",
                l_carrier?"On":"Off",
                ((l_if_tr_ph_st.speed == NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_10BASE_T)?"10baseT":
                 ((l_if_tr_ph_st.speed == NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_100BASE_TX)?"100baseTX":
                 ((l_if_tr_ph_st.speed == NCM_IF_TRANSPORT_PHYSICAL_SPEED_ETHERNET_1000BASE_T)?"1000baseT":"UNKNOWN"))),
                ((l_if_tr_ph_st.duplex == NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_HALF)?"HALF":
                 ((l_if_tr_ph_st.duplex == NCM_IF_TRANSPORT_PHYSICAL_DUPLEX_FULL)?"FULL":"UNKNOWN"))));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_GetTransportPhysicalStatus()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_GetTransportPhysicalStatus(
        NCM_SESSION_Handle_t                       sessionHandle,
        const NCM_IF_Name_t                        ifName,
        NCM_IF_TransportPhysicalSettings_t       * ifTransportPhysicalSettings,
        bool                                     * ifTransportPhysicalCarrier);

#if 0
/*!
 * @brief Get the list of supported transport physical settings.
 *
 * @param[in]  sessionHandle                          Session handle.
 * @param[in]  ifName                                 Interface name.
 * @param[out] ifTransportPhysicalSettings            Pointer to the array containing the supported transport physical settings.
 * @param[in]  ifNumTransportPhysicalSettings         Number of entries in the @p ifTransportPhysicalSettings array provided by the client.
 * @param[out] ifNumTransportPhysicalSettingsReturned Number of entries in the @p ifTransportPhysicalSettings array that the API library has filled,
 *                                                     or the actual number of entries that exist if this is greater than @p ifTransportPhysicalSettings.
 *
 * @retval #NCM_STATUS_OK                    The @p ifTransportPhysicalSettings array has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifTransportPhysicalSettings array has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_OVERFLOW              The result has overflowed.
 *                                           This will typically be due to the array being too small to fit all the information into.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 */
SYSTEM_STATUS NCM_IF_GetSupportedTransportPhysicalSettings(
        NCM_SESSION_Handle_t                       sessionHandle,
        NCM_IF_Name_t                              ifName,
        NCM_IF_TransportPhysicalSettings_t       * ifTransportPhysicalSettings,
        uint8_t                                    ifNumTransportPhysicalSettings,
        uint8_t                                  * ifNumTransportPhysicalSettingsReturned);

/*!
 * @brief Set the transport physical link settings.
 *
 * @param[in]  sessionHandle               Session handle.
 * @param[in]  ifName                      Interface name.
 * @param[in]  ifTransportPhysicalSettings Physical media to set.
 *
 * @retval #NCM_STATUS_OK                    The @p ifTransportPhysicalSettings transport physical settings has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifTransportPhysicalSettings transport physical settings has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 */
SYSTEM_STATUS NCM_IF_SetTransportPhysicalSettings(
        NCM_SESSION_Handle_t                             sessionHandle,
        NCM_IF_Name_t                                    ifName,
        NCM_IF_TransportPhysicalSettings_t             * ifTransportPhysicalSettings);
#endif

/**@}*/ /* NCM_IF_LINK */

/*!
 * @addtogroup  NCM_IF_DHCP
 * @{
 */

/*!
 * @brief Negotiate the DHCP Lease
 *
 * @param[in] sessionHandle  Handle on the configuration to apply.
 * @param[in] ifDHCPName     Interface name on which the DHCP client shall discover the DHCP server and set the negotiated configuration.
 * @param[in] ifDHCPOptions  Options to negotiate. This is a bitmask of one or more the following flags:
 *                           @li @ref NCM_DHCP_GATEWAY : Configure the gateway (default route).
 *                           @li @ref NCM_DHCP_DNS : Configure the DNS primary and secondary server addresses.
 *
 * @par Description:
 *  The DHCP client will start to discover a DHCP server via the @p ifDHCPName interface. Then, it will negotiate the @p ifDHCPOptions options in order
 *  to set the DHCP configuration.
 *
 * @retval #NCM_STATUS_OK                    The DHCP configuration with the @p ifDHCPOptions options has started to be negotiate with success.
 * @retval #NCM_STATUS_FAILURE               The start of the DHCP negotiation has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_EXIST                 The same DHCP options has already been set on the same interface.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_ALREADY_DEFINED       Not the same DHCP options are already set or
 *                                              at less one parameter is already defined by the static or PPP way.
 *                                              This parameter can be the default route or the DNS server addresses.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  DHCP has not yet been registered. Should call NCM_DynamicProtocolRegister().
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @post The flag UP is set on the interface.
 *
 * @see NCM_IF_DHCP_Release(), NCM_IF_DHCP_GetLease()
 * @see NCM_PPP_Open(), NCM_DNS_SetServers()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_DHCPFlags_t     l_dhcp_options = (NCM_DHCPFlags_t)(NCM_DHCP_GATEWAY|NCM_DHCP_DNS);

    l_ret = NCM_IF_DHCP_NegotiateLease(l_sess, "eth0", &l_dhcp_options);
    if (l_ret == NCM_STATUS_OK)
    {
        LOG_INFO(("Setting the DHCP options of the interface \"eth0\" "
                 "has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_DHCP_NegotiateLease(NCM_DHCP_GATEWAY|NCM_DHCP_DNS)"));
    }
    else
    {
        LOG_ERROR(("Failed to set the DHCP options of the interface \"eth0\"."));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_DHCP_NegotiateLease(NCM_DHCP_GATEWAY|NCM_DHCP_DNS)"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_DHCP_NegotiateLease(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifDHCPName,
        const NCM_DHCPFlags_t   * ifDHCPOptions);

/*!
 * @brief Release the DHCP Lease
 *
 * @param[in] sessionHandle  Handle on the configuration to apply.
 * @param[in] ifDHCPName     Interface name on which the DHCP client shall discover the DHCP server and set the negotiated configuration.
 *
 * @par Description:
 *  The DHCP client will release the DHCP lease and will be stop on the @p ifDHCPName interface.
 *
 * @retval #NCM_STATUS_OK                    The DHCP configuration has successfully started to be released.
 * @retval #NCM_STATUS_FAILURE               The start of the DHCP release has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NO_EXIST              The DHCP negotiation has not been started.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  DHCP has not yet been registered. Should call NCM_DynamicProtocolRegister().
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 * @pre  All routes previously added by the NCM API (NCM_ROUTES_AddRoute())
 *          which use the DHCP interface (@p ifDHCPName) shall be deleted
 *          before releasing the DHCP lease.
 *
 * @see NCM_IF_DHCP_NegotiateLease(), NCM_IF_DHCP_GetLease()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    l_ret = NCM_IF_DHCP_Release(l_sess, "eth0");
    if ( l_ret != NCM_STATUS_OK)
    {
        LOG_ERROR(("Failed to release the DHCP on \"eth0\": %#lx.",
                    l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_DHCP_Release()"));
    }
    else
    {
        LOG_INFO(("Releasing the DHCP on the interface \"eth0\" has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_DHCP_Release()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_DHCP_Release(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifDHCPName);


/*!
 * @brief Get the lease information negotiated by the DHCP Client
 *
 * @param[in]  sessionHandle       Session handle.
 * @param[in]  ifDHCPName          Interface name on which the DHCP client will look for the DHCP server.
 * @param[out] ifDHCPOptions       Pointer to the DHCP options wanted to be negotiated.
 * @param[out] ifDHCPAddress       Pointer to the negotiated address and prefix length.
 * @param[out] ifDHCPGateway       Pointer to the negotiated gateway for the default Route.
 * @param[out] ifDHCPDNS           DNS primary and secondary server addresses.
 *
 * @par Description:
 *   A DHCP request must have been done via the method @ref NCM_IF_DHCP_NegotiateLease().
 *   If the DHCP has started a negotiation but not yet finished, the implementation shall success and returns all fields empty.
 *   If the DHCP has not started to negotiate, the implementation shall fails and returns @ref NCM_STATUS_NO_EXIST.
 *
 * @retval #NCM_STATUS_OK                    The DHCP configuration has been filled in with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the DHCP configuration has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NO_EXIST              The DHCP negotiation has not been started.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  DHCP has not yet been registered. Should call NCM_DynamicProtocolRegister().
 *
 * @see NCM_IF_DHCP_NegotiateLease(), NCM_IF_DHCP_Release()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_DHCPFlags_t     l_dhcp_options = (NCM_DHCPFlags_t)(NCM_DHCP_GATEWAY|NCM_DHCP_DNS);
    NCM_IF_Address_t    l_addr;
    NCM_AddressString_t l_gateway, l_dns[2];

    memset(&l_dhcp_options, 0, sizeof(l_dhcp_options));
    memset(&l_addr, 0, sizeof(l_addr));
    memset(l_gateway, 0, sizeof(l_gateway));
    memset(l_dns, 0, sizeof(l_dns));
    l_ret = NCM_IF_DHCP_GetLease(l_sess, "eth0", &l_dhcp_options,
                            &l_addr, l_gateway, l_dns);
    if ( l_ret != NCM_STATUS_OK)
    {
        LOG_ERROR(("Failed to get DHCP lease on the interface \"eth0\": %lx.",
                 l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_DHCP_GetLease()"));
    }
    else
    {
        LOG_INFO(("Getting the DHCP lease on the interface \"eth0\" has succeeded."));
        LOG_INFO(("DHCP Lease on the interface \"eth0\":"));
        LOG_INFO(("DHCP options: %#lx", l_dhcp_options));
        if (l_addr.address.ss_family != 0U)
        {
            display_addr(&(l_addr.address));
        }
        else
        {
            LOG_INFO(("DHCP address: No address"));
        }
        if (l_addr.destination.ss_family != 0U)
        {
            display_addr(&(l_addr.destination));
        }
        else
        {
            LOG_INFO(("DHCP address destination: No address"));
        }
        LOG_INFO(("DHCP address prefix length : %lu.", l_addr.prefixLength));
        LOG_INFO(("DHCP gateway: %s", l_gateway));
        LOG_INFO(("DHCP primary dns: %s", l_dns[0]));
        LOG_INFO(("DHCP secondary dns: %s", l_dns[1]));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_DHCP_GetLease()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_DHCP_GetLease(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifDHCPName,
        NCM_DHCPFlags_t       * ifDHCPOptions,
        NCM_IF_Address_t      * ifDHCPAddress,
        NCM_AddressString_t     ifDHCPGateway,
        NCM_AddressString_t     ifDHCPDNS[2]);


/*!
 * @brief Negotiate the Statefull DHCP IPv6 Lease
 *
 * @param[in] sessionHandle  Handle on the configuration to apply.
 * @param[in] ifDHCPName     Interface name on which the DHCP client shall discover the DHCP server and set the negotiated configuration.
 * @param[in] ifDHCPOptions  Options to negotiate. This is a bitmask of one or more the following flags:
 *                           @li @ref NCM_DHCP_DEFAULT : Use the default DHCP options.
 *
 * @par Description:
 *  The DHCP IPv6 client will start to discover a DHCP IPv6 server via the @p ifDHCPName interface. Then, it will negotiate the @p ifDHCPOptions options in order
 *  to set the DHCP IPv6 configuration.
 *
 * @retval #NCM_STATUS_OK                    The DHCP configuration with the @p ifDHCPOptions options has started to be negotiate with success.
 * @retval #NCM_STATUS_FAILURE               The start of the DHCP negotiation has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_EXIST                 The same DHCP options has already been set on the same interface.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_ALREADY_DEFINED       Not the same DHCP options are already set or
 *                                              at less one parameter is already defined by the static or PPP way.
 *                                              This parameter can be the default route or the DNS server addresses.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  DHCP has not yet been registrered. Should call NCM_DynamicProtocolRegister().
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @post The flag UP is set on the interface.
 *
 * @see NCM_IF_DHCP_Release(), NCM_IF_DHCP_GetLease()
 * @see NCM_PPP_Open(), NCM_DNS_SetServers()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_DHCPFlags_t     l_dhcp_options = (NCM_DHCPFlags_t)(NCM_DHCP_GATEWAY|NCM_DHCP_DNS);

    l_ret = NCM_IF_DHCP6_NegotiateLease(l_sess, "eth0", &l_dhcp_options);
    if (l_ret == NCM_STATUS_OK)
    {
        LOG_INFO(("Setting the DHCP IPv6 options of the interface \"eth0\" "
                 "has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_DHCP6_NegotiateLease(NCM_DHCP_GATEWAY|NCM_DHCP_DNS)"));
    }
    else
    {
        LOG_ERROR(("Failed to set the DHCP IPv6 options of the interface \"eth0\"."));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_DHCP6_NegotiateLease(NCM_DHCP_GATEWAY|NCM_DHCP_DNS)"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_DHCP6_NegotiateLease(
        NCM_SESSION_Handle_t      sessionHandle,
        const NCM_IF_Name_t       ifDHCPName,
        const NCM_DHCPFlags_t   * ifDHCPOptions);


/*!
 * @brief Release the DHCP IPv6 Lease
 *
 * @param[in] sessionHandle  Handle on the configuration to apply.
 * @param[in] ifDHCPName     Interface name on which the DHCP client shall discover the DHCP server and set the negotiated configuration.
 *
 * @par Description:
 *  The DHCP client will release the DHCP lease and will be stop on the @p ifDHCPName interface.
 *
 * @retval #NCM_STATUS_OK                    The DHCP configuration has successfully started to be released.
 * @retval #NCM_STATUS_FAILURE               The start of the DHCP release has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NO_EXIST              The DHCP negotiation has not been started.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is applying.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  DHCP has not yet been registered. Should call NCM_DynamicProtocolRegister().
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 * @pre  All routes previously added by the NCM API (NCM_ROUTES_AddRoute())
 *          which use the DHCP interface (@p ifDHCPName) shall be deleted
 *          before releasing the DHCP lease.
 *
 * @see NCM_IF_DHCP_NegotiateLease(), NCM_IF_DHCP_GetLease()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    l_ret = NCM_IF_DHCP_Release(l_sess, "eth0");
    if ( l_ret != NCM_STATUS_OK)
    {
        LOG_ERROR(("Failed to release the DHCP on \"eth0\": %#lx.",
                    l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_DHCP_Release()"));
    }
    else
    {
        LOG_INFO(("Releasing the DHCP on the interface \"eth0\" has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_DHCP_Release()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_DHCP6_Release(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifDHCPName);


/*!
 * @brief Get the IPv6 lease information negotiated by the DHCP Client
 *
 * @param[in]  sessionHandle       Session handle.
 * @param[in]  ifDHCPName          Interface name on which the DHCP IPv6 client will look for the DHCP server.
 * @param[out] ifDHCPOptions       Pointer to the DHCP options wanted to be negotiated.
 * @param[out] ifDHCPAddress       Pointer to the negotiated address and prefix length.
 * @param[out] ifDHCPGateway       Pointer to the negotiated gateway for the default Route.
 * @param[out] ifDHCPDNS           DNS primary and secondary server addresses.
 *
 * @par Description:
 *   A DHCP IPv6 request must have been done via the method @ref NCM_IF_DHCP_NegotiateLease().
 *   If the DHCP IPv6 has started a negotiation but not yet finished, the implementation shall success and returns all fields empty.
 *   If the DHCP IPv6 has not started to negotiate, the implementation shall fails and returns @ref NCM_STATUS_NO_EXIST.
 *
 * @retval #NCM_STATUS_OK                    The DHCP IPv6 configuration has been retrieved with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the DHCP configuration has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NO_EXIST              The DHCP negotiation has not been started.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  DHCP has not yet been registered. Should call NCM_DynamicProtocolRegister().
 *
 * @see NCM_IF_DHCP_NegotiateLease(), NCM_IF_DHCP_Release()
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_FAILURE;
    NCM_DHCPFlags_t     l_dhcp_options = (NCM_DHCPFlags_t)(NCM_DHCP_GATEWAY|NCM_DHCP_DNS);
    NCM_IF_Address_t    l_addr;
    NCM_AddressString_t l_gateway, l_dns[2];

    memset(&l_dhcp_options, 0, sizeof(l_dhcp_options));
    memset(&l_addr, 0, sizeof(l_addr));
    memset(l_gateway, 0, sizeof(l_gateway));
    memset(l_dns, 0, sizeof(l_dns));
    l_ret = NCM_IF_DHCP_GetLease(l_sess, "eth0", &l_dhcp_options,
                            &l_addr, l_gateway, l_dns);
    if ( l_ret != NCM_STATUS_OK)
    {
        LOG_ERROR(("Failed to get DHCP lease on the interface \"eth0\": %lx.",
                 l_ret));
        LOG_ERROR(("NCM_STATUS_OK != NCM_IF_DHCP_GetLease()"));
    }
    else
    {
        LOG_INFO(("Getting the DHCP lease on the interface \"eth0\" has succeeded."));
        LOG_INFO(("DHCP Lease on the interface \"eth0\":"));
        LOG_INFO(("DHCP options: %#lx", l_dhcp_options));
        if (l_addr.address.ss_family != 0U)
        {
            display_addr(&(l_addr.address));
        }
        else
        {
            LOG_INFO(("DHCP address: No address"));
        }
        if (l_addr.destination.ss_family != 0U)
        {
            display_addr(&(l_addr.destination));
        }
        else
        {
            LOG_INFO(("DHCP address destination: No address"));
        }
        LOG_INFO(("DHCP address prefix length : %lu.", l_addr.prefixLength));
        LOG_INFO(("DHCP gateway: %s", l_gateway));
        LOG_INFO(("DHCP primary dns: %s", l_dns[0]));
        LOG_INFO(("DHCP secondary dns: %s", l_dns[1]));
        LOG_INFO(("NCM_STATUS_OK == NCM_IF_DHCP_GetLease()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_IF_DHCP6_GetLease(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     ifDHCPName,
        NCM_DHCPFlags_t       * ifDHCPOptions,
        NCM_IF_Address_t      * ifDHCPAddress,
        NCM_AddressString_t     ifDHCPGateway,
        NCM_AddressString_t     ifDHCPDNS[2]);

/*! @} */ /* NCM_IF_DHCP */

/*!
 * @addtogroup  NCM_IF_PPP
 * @{
 */

/*!
 * @brief Open a PPP connection. This function provides more control over
 *          the PPP configuration.
 *        Once the conf applied, in case of success:
 *           @li A new network interface is automatically brought up and
 *                  configured with the proper IP address.
 *           @li If the default route flag has been passed, a default route is
 *                  also set up to route via the PPP interface.
 *           @li If one of the dns flags has been passed, the dns address is
 *                  also set up.
 *
 * @param[in]  sessionHandle    Session handle.
 * @param[in]  pppTTYConf       Pointer to a specify serial line configuration
 *                               (either soft or hard). \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppChatConf      Pointer to the Chat sequence. Use to establish
 *                               the physical connection by dialing into the
 *                               server.  \n
 *                               It is a string with an EXPECT-SEND syntax. \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppUserConf      Pointer to the information about the login user
 *                               and password as well as the configuration for
 *                               CHAP and PAP. \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppConf          Allow extra configuration parameters to be
 *                               passed to the PPP daemon
 *                               (debug, async map, etc.). \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppIPConf        Pointer to the IP configuration.
 *                               Allow the Default Route and/or the Primary
 *                               and/or secondary DNS negotiation. \n
 *                               The MTU and the MRU value can be proposed too.
 * @param[in]  pppAppConf       Pointer to the App Configuration. This
 *                               parameter provides the application ID,
 *                               provider ID, \n
 *                               instance ID and the terminal ID. NULL means
 *                               that the PPP shall use the repective UNKNOWN \n
 *                               values for application ID, provider ID,
 *                               Instance ID and terminal ID.
 * @param[in]  pppPhoneNums     The sorted list of the phone numbers to try.
 * @param[in]  pppMinBaudRate   The minimum baud rate to be used.
 *                               (Specify zero to use any rate)
 * @param[in]  pppMaxBaudRate   The maximum baud rate to be used.
 *                               (Specify zero to use any rate)
 * @param[in]  pppTimeout       Timeout in secs before idle connection is
 *                               dropped. Set this value to zero to never
 *                               timeout.
 *
 * @retval #NCM_STATUS_OK                    The PPP tunnel has successfully
 *                                              started to be opened.
 * @retval #NCM_STATUS_FAILURE               The starting of the PPP open has
 *                                              failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_NO_EXIST              No phone prefix has been previously set. Should call NCM_PPP_DialPrefixSet().
 * @retval #NCM_STATUS_ALREADY_DEFINED       A PPP parameter is already defined. This parameter can be the default route,
 *                                              the DNS server addresses or the PPP configuration.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is being applied.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  PPP has not yet been registrered.
 *                                               NCM_DynamicProtocolRegister() should be called.
 *
 * @pre  A NCM configuration shall be opened using the NCM session
 *          @p sessionHandle.
 *
 * @see NCM_PPP_GetOptions(), NCM_PPP_Close(), NCM_PPP_DialPrefixSet()
 *
 *  Initiate a PPP connection.
 *
 * @code
 *
#define K_PPP_TTY_NAME      "/dev/tty0"
#define K_PPP_CHAT_SEQUENCE "NCM is the conductor."
#define K_PPP_USER_NAME     "John"
#define K_PPP_AUS_DOMAIN    "SMITH"
#define K_PPP_CHAP_SECRETS  "NCM is the secret."
#define K_PPP_PHONE_1       "0102030405"
#define K_PPP_PHONE_2       "5040302010"

void function1(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS               l_status = NCM_STATUS_FAILURE;
    NCM_PPP_TTYConfiguration_t  pppTTYConf;
    NCM_PPP_ChatConfiguration_t pppChatConf;
    NCM_PPP_UserConfiguration_t pppUserConf;
    NCM_PPP_PPPConfiguration_t  pppConf;
    NCM_PPP_IPConfiguration_t   pppIPConf;
    NCM_PPP_AppConfiguration_t  pppAppConf;
    NCM_PPP_PhoneNumbers_t      pppPhoneNums;

    memset(&pppTTYConf, 0, sizeof(pppTTYConf));
    pppTTYConf.Name = K_PPP_TTY_NAME;
    pppTTYConf.StopBits = NCM_PPP_STOP_BITS_1;
    pppTTYConf.Parity = NCM_PPP_PARITY_NONE;
    pppTTYConf.DataBits = NCM_PPP_DATA_BITS_8;
    pppTTYConf.FlowControl = NCM_PPP_FLOW_CONTROL_XON_XOFF;
    pppTTYConf.XOn = (char)1;
    pppTTYConf.XOff = (char)255;
    pppTTYConf.ModemLine = NCM_PPP_TTY_PERIPHERAL_MODEM;

    memset(&pppChatConf, 0, sizeof(pppChatConf));
    pppChatConf.ChatSequence = K_PPP_CHAT_SEQUENCE;
    pppChatConf.IsFilePath = false;

    memset(&pppUserConf, 0, sizeof(pppUserConf));
    pppUserConf.UserName = K_PPP_USER_NAME;
    pppUserConf.ChapSecrets = K_PPP_CHAP_SECRETS;
    pppUserConf.AusDomain = K_PPP_AUS_DOMAIN;
    pppUserConf.IsFilePath = false;

    memset(&pppConf, 0, sizeof(pppConf));
    pppConf.Asyncmap = (uint32_t)0xFF;
    pppConf.Compressions = (NCM_PPP_COMPRESSION_BSD|NCM_PPP_COMPRESSION_AC|NCM_PPP_COMPRESSION_PF);
    pppConf.Debug = (uint8_t)0xFF;
    pppConf.Bytes_nr = (uint8_t)0xFF;
    pppConf.Bytes_nt = (uint8_t)0xFF;

    memset(&pppIPConf, 0, sizeof(pppIPConf));
    pppIPConf.MRU = 1492U;
    pppIPConf.MTU = 1492U;
    pppIPConf.IPCPOptions = (NCM_PPP_IPCP_DEFAULT_ROUTE|NCM_PPP_IPCP_DNS_SERVERS);

    memset(&pppAppConf, 0, sizeof(pppAppConf));
    pppAppConf.ApplicationId = 0xDEDECACA;
    pppAppConf.ProviderId = 0xDADACAFE;
    pppAppConf.InstanceId = NCM_PPP_INSTANCE_ID_UNKNOWN;
    pppAppConf.TerminalId = NCM_PPP_TERMINAL_ID_UNKNOWN;

    memset(&pppPhoneNums, 0, sizeof(pppPhoneNums));
    pppPhoneNums.NbPhoneNumbers = 2U;
    pppPhoneNums.PhoneNumber = (char **)malloc((size_t)2 * sizeof(char*));
    pppPhoneNums.PhoneNumber[0] = K_PPP_PHONE_1;
    pppPhoneNums.PhoneNumber[1] = K_PPP_PHONE_2;

    l_status = NCM_PPP_Open(l_sess,
                            &pppTTYConf,
                            &pppChatConf,
                            &pppUserConf,
                            &pppConf,
                            &pppIPConf,
                            &pppAppConf,
                            &pppPhoneNums,
                            NCM_PPP_BAUDRATE_57600,
                            NCM_PPP_BAUDRATE_460800,
                            5U);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to open the PPP tunnel: %#lx.",
                    l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_Open()"));
    }
    else
    {
        LOG_INFO(("Opening the PPP tunnel has succeeded"));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_Open()"));

        l_status = NCM_CONFIG_ApplyConfiguration(l_sess);
        [...]
    }
}

void function2(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS               l_status = NCM_STATUS_FAILURE;
    NCM_PPP_IPConfiguration_t   pppIPConf;
    NCM_PPP_AppConfiguration_t  pppAppConf;
    NCM_PPP_PhoneNumbers_t      pppPhoneNums;

    memset(&pppIPConf, 0, sizeof(pppIPConf));
    pppIPConf.MRU = 1492U;
    pppIPConf.MTU = 1492U;
    pppIPConf.IPCPOptions = (NCM_PPP_IPCP_DEFAULT_ROUTE|NCM_PPP_IPCP_DNS_SERVERS);

    memset(&pppAppConf, 0, sizeof(pppAppConf));
    pppAppConf.ApplicationId = 0xDEDECACA;
    pppAppConf.ProviderId = 0xDADACAFE;
    pppAppConf.InstanceId = NCM_PPP_INSTANCE_ID_UNKNOWN;
    pppAppConf.TerminalId = NCM_PPP_TERMINAL_ID_UNKNOWN;

    memset(&pppPhoneNums, 0, sizeof(pppPhoneNums));
    pppPhoneNums.NbPhoneNumbers = 2U;
    pppPhoneNums.PhoneNumber = (char **)malloc((size_t)2 * sizeof(char*));
    pppPhoneNums.PhoneNumber[0] = K_PPP_PHONE_1;
    pppPhoneNums.PhoneNumber[1] = K_PPP_PHONE_2;

    l_status = NCM_PPP_Open(l_sess,
                            NULL,
                            NULL,
                            NULL,
                            NULL,
                            &pppIPConf,
                            &pppAppConf,
                            &pppPhoneNums,
                            NCM_PPP_BAUDRATE_57600,
                            NCM_PPP_BAUDRATE_460800,
                            5U);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to open the PPP tunnel "
                 "without TTY, CHAT, USER and PPP conf : %#lx.",
                 l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_Open(NULL, NULL)"));
    }
    else
    {
        LOG_INFO(("Opening a new PPP tunnel without "
                 "TTY, CHAT, USER and PPP conf has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_Open(NULL, NULL)"));
        s_success_test_nb++;
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_PPP_Open(
        NCM_SESSION_Handle_t                sessionHandle,
        const NCM_PPP_TTYConfiguration_t  * pppTTYConf,
        const NCM_PPP_ChatConfiguration_t * pppChatConf,
        const NCM_PPP_UserConfiguration_t * pppUserConf,
        const NCM_PPP_PPPConfiguration_t  * pppConf,
        const NCM_PPP_IPConfiguration_t   * pppIPConf,
        const NCM_PPP_AppConfiguration_t  * pppAppConf,
        const NCM_PPP_PhoneNumbers_t      * pppPhoneNums,
        NCM_PPP_Baudrate_t                  pppMinBaudRate,
        NCM_PPP_Baudrate_t                  pppMaxBaudRate,
        uint32_t                            pppTimeout);

/*!
 * @brief Opens a PPP connection ignoring the prefix. This function provides
 *        more control over the PPP configuration.
 *
 *        Once the conf applied, in case of success:
 *           @li A new network interface is automatically brought up and
 *                  configured with the proper IP address.
 *           @li If the default route flag has been passed, a default route is
 *                  also set up to route via the PPP interface.
 *           @li If one of the dns flags has been passed, the dns address is
 *                  also set up.
 *
 * @param[in]  sessionHandle    Session handle.
 * @param[in]  pppTTYConf       Pointer to a specify serial line configuration
 *                               (either soft or hard). \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppChatConf      Pointer to the Chat sequence. Use to establish
 *                               the physical connection by dialing into the
 *                               server.  \n
 *                               It is a string with an EXPECT-SEND syntax. \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppUserConf      Pointer to the information about the login user
 *                               and password as well as the configuration for
 *                               CHAP and PAP. \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppConf          Allow extra configuration parameters to be
 *                               passed to the PPP daemon
 *                               (debug, async map, etc.). \n
 *                               NULL means that the PPP shall read its
 *                               configuration files to get the required
 *                               information.
 * @param[in]  pppIPConf        Pointer to the IP configuration.
 *                               Allow the Default Route and/or the Primary
 *                               and/or secondary DNS negotiation. \n
 *                               The MTU and the MRU value can be proposed too.
 * @param[in]  pppAppConf       Pointer to the App Configuration. This
 *                               parameter provides the application ID,
 *                               provider ID, \n
 *                               instance ID and the terminal ID. NULL means
 *                               that the PPP shall use the repective UNKNOWN \n
 *                               values for application ID, provider ID,
 *                               Instance ID and terminal ID.
 * @param[in]  pppPhoneNums     The sorted list of the phone numbers to try.
 * @param[in]  pppMinBaudRate   The minimum baud rate to be used.
 *                               (Specify zero to use any rate)
 * @param[in]  pppMaxBaudRate   The maximum baud rate to be used.
 *                               (Specify zero to use any rate)
 * @param[in]  pppTimeout       Timeout in secs before idle connection is
 *                               dropped. Set this value to zero to never
 *                               timeout.
 *
 * @retval #NCM_STATUS_OK                    The PPP tunnel has successfully
 *                                              started to be opened.
 * @retval #NCM_STATUS_FAILURE               The starting of the PPP open has
 *                                              failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_ALREADY_DEFINED       A PPP parameter is already defined. This parameter can be the default route,
 *                                              the DNS server addresses or the PPP configuration.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the session is being applied.
 *                                              Consequently, the configuration can not be modified
 *                                              until the apply is done.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  PPP has not yet been registrered.
 *                                               NCM_DynamicProtocolRegister() should be called.
 *
 * @pre  A NCM configuration shall be opened using the NCM session
 *          @p sessionHandle.
 *
 * @see NCM_PPP_Open(), NCM_PPP_GetOptions(), NCM_PPP_Close(), NCM_PPP_DialPrefixSet()
 *
 *  Initiates a PPP connection without prefix.
 *  It works just like @ref NCM_PPP_Open in all respects with only one difference, it doesn't add the prefix to
 *  the telephone number that was set by @reg NCM_PPP_DialPrefixSet.
 *
 * @code
 *
#define K_PPP_TTY_NAME      "/dev/tty0"
#define K_PPP_CHAT_SEQUENCE "NCM is the conductor."
#define K_PPP_USER_NAME     "John"
#define K_PPP_AUS_DOMAIN    "SMITH"
#define K_PPP_CHAP_SECRETS  "NCM is the secret."
#define K_PPP_PHONE_1       "0102030405"
#define K_PPP_PHONE_2       "5040302010"

void function1(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS               l_status = NCM_STATUS_FAILURE;
    NCM_PPP_TTYConfiguration_t  pppTTYConf;
    NCM_PPP_ChatConfiguration_t pppChatConf;
    NCM_PPP_UserConfiguration_t pppUserConf;
    NCM_PPP_PPPConfiguration_t  pppConf;
    NCM_PPP_IPConfiguration_t   pppIPConf;
    NCM_PPP_AppConfiguration_t  pppAppConf;
    NCM_PPP_PhoneNumbers_t      pppPhoneNums;

    memset(&pppTTYConf, 0, sizeof(pppTTYConf));
    pppTTYConf.Name = K_PPP_TTY_NAME;
    pppTTYConf.StopBits = NCM_PPP_STOP_BITS_1;
    pppTTYConf.Parity = NCM_PPP_PARITY_NONE;
    pppTTYConf.DataBits = NCM_PPP_DATA_BITS_8;
    pppTTYConf.FlowControl = NCM_PPP_FLOW_CONTROL_XON_XOFF;
    pppTTYConf.XOn = (char)1;
    pppTTYConf.XOff = (char)255;
    pppTTYConf.ModemLine = NCM_PPP_TTY_PERIPHERAL_MODEM;

    memset(&pppChatConf, 0, sizeof(pppChatConf));
    pppChatConf.ChatSequence = K_PPP_CHAT_SEQUENCE;
    pppChatConf.IsFilePath = false;

    memset(&pppUserConf, 0, sizeof(pppUserConf));
    pppUserConf.UserName = K_PPP_USER_NAME;
    pppUserConf.ChapSecrets = K_PPP_CHAP_SECRETS;
    pppUserConf.AusDomain = K_PPP_AUS_DOMAIN;
    pppUserConf.IsFilePath = false;

    memset(&pppConf, 0, sizeof(pppConf));
    pppConf.Asyncmap = (uint32_t)0xFF;
    pppConf.Compressions = (NCM_PPP_COMPRESSION_BSD|NCM_PPP_COMPRESSION_AC|NCM_PPP_COMPRESSION_PF);
    pppConf.Debug = (uint8_t)0xFF;
    pppConf.Bytes_nr = (uint8_t)0xFF;
    pppConf.Bytes_nt = (uint8_t)0xFF;

    memset(&pppIPConf, 0, sizeof(pppIPConf));
    pppIPConf.MRU = 1492U;
    pppIPConf.MTU = 1492U;
    pppIPConf.IPCPOptions = (NCM_PPP_IPCP_DEFAULT_ROUTE|NCM_PPP_IPCP_DNS_SERVERS);

    memset(&pppAppConf, 0, sizeof(pppAppConf));
    pppAppConf.ApplicationId = 0xDEDECACA;
    pppAppConf.ProviderId = 0xDADACAFE;
    pppAppConf.InstanceId = NCM_PPP_INSTANCE_ID_UNKNOWN;
    pppAppConf.TerminalId = NCM_PPP_TERMINAL_ID_UNKNOWN;

    memset(&pppPhoneNums, 0, sizeof(pppPhoneNums));
    pppPhoneNums.NbPhoneNumbers = 2U;
    pppPhoneNums.PhoneNumber = (char **)malloc((size_t)2 * sizeof(char*));
    pppPhoneNums.PhoneNumber[0] = K_PPP_PHONE_1;
    pppPhoneNums.PhoneNumber[1] = K_PPP_PHONE_2;

    l_status = NCM_PPP_OpenNoPrefix(l_sess,
                            &pppTTYConf,
                            &pppChatConf,
                            &pppUserConf,
                            &pppConf,
                            &pppIPConf,
                            &pppAppConf,
                            &pppPhoneNums,
                            NCM_PPP_BAUDRATE_57600,
                            NCM_PPP_BAUDRATE_460800,
                            5U);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to open the PPP tunnel: %#lx.",
                    l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_Open()"));
    }
    else
    {
        LOG_INFO(("Opening the PPP tunnel has succeeded"));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_Open()"));

        l_status = NCM_CONFIG_ApplyConfiguration(l_sess);
        [...]
    }
}

void function2(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS               l_status = NCM_STATUS_FAILURE;
    NCM_PPP_IPConfiguration_t   pppIPConf;
    NCM_PPP_AppConfiguration_t  pppAppConf;
    NCM_PPP_PhoneNumbers_t      pppPhoneNums;

    memset(&pppIPConf, 0, sizeof(pppIPConf));
    pppIPConf.MRU = 1492U;
    pppIPConf.MTU = 1492U;
    pppIPConf.IPCPOptions = (NCM_PPP_IPCP_DEFAULT_ROUTE|NCM_PPP_IPCP_DNS_SERVERS);

    memset(&pppAppConf, 0, sizeof(pppAppConf));
    pppAppConf.ApplicationId = 0xDEDECACA;
    pppAppConf.ProviderId = 0xDADACAFE;
    pppAppConf.InstanceId = NCM_PPP_INSTANCE_ID_UNKNOWN;
    pppAppConf.TerminalId = NCM_PPP_TERMINAL_ID_UNKNOWN;

    memset(&pppPhoneNums, 0, sizeof(pppPhoneNums));
    pppPhoneNums.NbPhoneNumbers = 2U;
    pppPhoneNums.PhoneNumber = (char **)malloc((size_t)2 * sizeof(char*));
    pppPhoneNums.PhoneNumber[0] = K_PPP_PHONE_1;
    pppPhoneNums.PhoneNumber[1] = K_PPP_PHONE_2;

    l_status = NCM_PPP_OpenNoPrefix(l_sess,
                            NULL,
                            NULL,
                            NULL,
                            NULL,
                            &pppIPConf,
                            &pppAppConf,
                            &pppPhoneNums,
                            NCM_PPP_BAUDRATE_57600,
                            NCM_PPP_BAUDRATE_460800,
                            5U);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to open the PPP tunnel "
                 "without TTY, CHAT, USER and PPP conf : %#lx.",
                 l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_Open(NULL, NULL)"));
    }
    else
    {
        LOG_INFO(("Opening a new PPP tunnel without "
                 "TTY, CHAT, USER and PPP conf has succeeded."));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_Open(NULL, NULL)"));
        s_success_test_nb++;
    }
}
 *
 * @endcode
 *
 */

SYSTEM_STATUS NCM_PPP_OpenNoPrefix(
        NCM_SESSION_Handle_t                sessionHandle,
        const NCM_PPP_TTYConfiguration_t  * pppTTYConf,
        const NCM_PPP_ChatConfiguration_t * pppChatConf,
        const NCM_PPP_UserConfiguration_t * pppUserConf,
        const NCM_PPP_PPPConfiguration_t  * pppConf,
        const NCM_PPP_IPConfiguration_t   * pppIPConf,
        const NCM_PPP_AppConfiguration_t  * pppAppConf,
        const NCM_PPP_PhoneNumbers_t      * pppPhoneNums,
        NCM_PPP_Baudrate_t                  pppMinBaudRate,
        NCM_PPP_Baudrate_t                  pppMaxBaudRate,
        uint32_t                            pppTimeout);

/*!
 * @brief Get the option values negotiated during the PPP connection.
 *        The function is a synchronous one: it blocks the caller as long as
 *          all in parameters are not filled or an error has occurred.
 *
 * @param[in]  sessionHandle        Session handle.
 * @param[out] pppInterfaceName     The PPP interface name (for example "ppp0").
 * @param[out] pppMTU               The negotiated value in bytes of the PPP
 *                                      interface MTU.
 * @param[out] pppMRU               The negotiated value in bytes of the PPP
 *                                      interface MRU.
 * @param[out] pppLocalAddress      The string in which the negotiated local
 *                                      address of the PPP interface is. \n
 *                                   It's the address set on the PPP
 *                                      interface. \n
 *                                   The string shall be in the standard IPv4
 *                                      dotted-decimal form (ddd.ddd.ddd.ddd).
 * @param[out] pppPeerAddress       The string in which the negotiated peer
 *                                      address of the PPP interface is. \n
 *                                   It's the address of the peer through the
 *                                      PPP interface. \n
 *                                   The string shall be in the standard IPv4
 *                                      dotted-decimal form (ddd.ddd.ddd.ddd).
 * @param[out] pppDefaultGateway    The string in which the negotiated address
 *                                      of the default gateway is. \n
 *                                   The string shall be in the standard IPv4
 *                                      dotted-decimal form (ddd.ddd.ddd.ddd).\n
 *                                   The string can be empty if no default
 *                                      gateway has been negotiated.
 * @param[out] pppPrimaryDNS        The string in which the negotiated address
 *                                      of the primary DNS server is. \n
 *                                   The string shall be in the standard IPv4
 *                                      dotted-decimal form (ddd.ddd.ddd.ddd).\n
 *                                   The string can be empty if no primary DNS
 *                                      address has been negotiated.
 * @param[out] pppSecondaryDNS      The string in which the negotiated address
 *                                      of the secondary DNS server is.
 *                                   The string shall be in the standard IPv4
 *                                      dotted-decimal form (ddd.ddd.ddd.ddd).\n
 *                                   The string can be empty if no secondary DNS address has been negotiated.
 *
 *
 * @retval #NCM_STATUS_OK                    The NCM component has been
 *                                              initialised with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of PPP option values
 *                                              has failed.
 * @retval #NCM_STATUS_NO_EXIST              No PPP tunnel has been previously
 *                                              opened.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  PPP has not yet been registrered.
 *                                              Should call
 *                                              NCM_DynamicProtocolRegister().
 *
 * @pre  A NCM configuration shall be opened using the NCM session
 *              @p sessionHandle.
 *
 * @see NCM_PPP_Open(), NCM_PPP_Close()
 *
 *  Get the option values negotiated during the PPP connection.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_FAILURE;
    NCM_IF_Name_t           l_if_name = "DEADCODEDEADCON";
    NCM_AddressString_t     l_addr = "DEADCODEDEADCODE";
    NCM_AddressString_t     l_peer = "DEADCODEDEADCODE";
    NCM_AddressString_t     l_gw = "DEADCODEDEADCODE";
    NCM_AddressString_t     l_p_dns = "DEADCODEDEADCODE";
    NCM_AddressString_t     l_s_dns = "DEADCODEDEADCODE";
    uint32_t                l_MRU = 0U;
    uint32_t                l_MTU = 0U;
    NCM_PPP_DialType_t      l_dialType   = NCM_PPP_DIAL_TYPE_PULSE;
    NCM_PPP_DialType_t      l_dialTypeGet;
    NCM_PPP_DialPrefix_t    l_dialPrefix = {'2','1','8','\0'};
    NCM_PPP_DialPrefix_t    l_dialPrefixGet;

    l_status = NCM_PPP_GetOptions(l_sess,
                                  l_if_name,
                                  &l_MRU,
                                  &l_MTU,
                                  l_addr,
                                  l_peer,
                                  l_gw,
                                  l_p_dns,
                                  l_s_dns);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to get the PPP options: %#lx.",
                    l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_GetOptions()"));
    }
    else
    {
        LOG_INFO(("PPP options: Interface name %s.",
                        l_if_name));
        LOG_INFO(("PPP options: MRU %lu.",
                        l_MRU));
        LOG_INFO(("PPP options: MTU %lu.",
                        l_MTU));
        LOG_INFO(("PPP options: addr %s.",
                        l_addr));
        LOG_INFO(("PPP options: peer %s.",
                        l_peer));
        LOG_INFO(("PPP options: gw %s.",
                        l_gw));
        LOG_INFO(("PPP options: 1 DNS %s.",
                        l_p_dns));
        LOG_INFO(("PPP options: 2 DNS %s.",
                        l_s_dns));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_GetOptions()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_PPP_GetOptions(
        NCM_SESSION_Handle_t      sessionHandle,
        NCM_IF_Name_t             pppInterfaceName,
        uint32_t                * pppMTU,
        uint32_t                * pppMRU,
        NCM_AddressString_t       pppLocalAddress,
        NCM_AddressString_t       pppPeerAddress,
        NCM_AddressString_t       pppDefaultGateway,
        NCM_AddressString_t       pppPrimaryDNS,
        NCM_AddressString_t       pppSecondaryDNS);


/*!
 * @brief Terminate a PPP connection.
 *
 * @param[in] sessionHandle     Session handle.
 * @param[in] pppInterfaceName  The PPP interface name provided by
 *                                  NCM_PPP_GetOptions() (for example "ppp0").
 *                              If an empty interface name ("") is passed,
 *                                  the PPP parameters registered in the NCM conf are removed.
 *
 * @retval #NCM_STATUS_OK                    The request to close the PPP tunnel
 *                                              has been registered with success.
 * @retval #NCM_STATUS_FAILURE               The closing of PPP tunnel has
 *                                              failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is
 *                                              not supported.
 * @retval #NCM_STATUS_NO_CONFIG             The NCM configuration is not opened.
 * @retval #NCM_STATUS_CONFIG_BUSY           The NCM configuration opened in the
 *                                              session is applying. Consequently,
 *                                              the configuration can not be modified
 *                                              until the apply is done.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  PPP has not yet been registrered.
 *                                              Should call
 *                                              NCM_DynamicProtocolRegister().
 *
 * @pre  A NCM configuration shall be opened using the NCM session
 *          @p sessionHandle.
 *
 * @see NCM_PPP_Open(), NCM_PPP_GetOptions()
 *
 *  Terminate a PPP connection.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess, NCM_IF_Name_t           if_name)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_FAILURE;

    l_status = NCM_PPP_Close(l_sess,
                             if_name);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to close the PPP tunnel: %#lx.",
                    l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_Close()"));
    }
    else
    {
        LOG_INFO(("PPP Close tunnel has succeeded: %#lx.",
                    l_status));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_Close()"));

        l_status = NCM_CONFIG_ApplyConfiguration(l_sess);
        [...]
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_PPP_Close(
        NCM_SESSION_Handle_t    sessionHandle,
        const NCM_IF_Name_t     pppInterfaceName);


/*!
 * @brief Set the dial type.
 *          This function is synchronous.
 *
 * @param[in] sessionHandle     Session handle.
 * @param[in] dialType          Dial type : pulse or tone.
 *
 * @retval #NCM_STATUS_OK       Dial type has been set with success.
 * @retval #NCM_STATUS_FAILURE  Setting dial type has failed.
 *
 * @see NCM_PPP_DialTypeGet()
 *
 *  Set the dial type.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_FAILURE;
    NCM_PPP_DialType_t  l_dialType   = NCM_PPP_DIAL_TYPE_TONE;

    l_status = NCM_PPP_DialTypeSet(l_sess, l_dialType);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to set the dial type: %#lx.",
                    l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_DialTypeSet()"));
    }
    else
    {
        LOG_INFO(("Setting the dial type has succeeded"));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_DialTypeSet()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_PPP_DialTypeSet(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_PPP_DialType_t      dialType);


/*!
 * @brief Get the dial type.
 *          This function is synchronous.
 *
 * @param[in]  sessionHandle     Session handle.
 * @param[out] dialType          Dial type : pulse or tone.
 *
 * @retval #NCM_STATUS_OK       Dial type has been obtained with success.
 * @retval #NCM_STATUS_FAILURE  Getting dial type has failed.
 *
 * @see NCM_PPP_DialTypeSet()
 *
 *  Get the dial type.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess, NCM_PPP_DialType_t  dialType)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_FAILURE;
    NCM_PPP_DialType_t  l_dialTypeGet   = NCM_PPP_DIAL_TYPE_TONE;

    l_status = NCM_PPP_DialTypeGet(l_sess, &l_dialTypeGet);
    if ( (l_status != NCM_STATUS_OK) || (dialType != l_dialTypeGet) )
    {
        LOG_ERROR(("Failed to get the dial type (\"%#lx\" != \"%#lx\"): %#lx.",
                    dialType, l_dialTypeGet, l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_DialTypeGet()"));
    }
    else
    {
        LOG_INFO(("Getting the dial type has succeeded"));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_DialTypeGet()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_PPP_DialTypeGet(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_PPP_DialType_t    * dialType);


/*!
 * @brief Set the dial prefix.
 *          This function is synchronous.
 *
 * @param[in] sessionHandle     Session handle.
 * @param[in] dialPrefix        Dial prefix.
 *
 * @retval #NCM_STATUS_OK       Dial prefix has been set with success.
 * @retval #NCM_STATUS_FAILURE  Setting dial prefix has failed.
 *
 * @see NCM_PPP_DialPrefixGet()
 *
 *  Set the dial prefix. Althought it will be ignored when connecting
 *  using @ref NCM_PPP_OpenNoPrefix.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_FAILURE;
    NCM_PPP_DialPrefix_t    l_dialPrefix = {'2','1','8','\0'};

    l_status = NCM_PPP_DialPrefixSet(l_sess, l_dialPrefix);
    if ( l_status != NCM_STATUS_OK )
    {
        LOG_ERROR(("Failed to set the dial prefix: %#lx.",
                    l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_DialPrefixSet()"));
    }
    else
    {
        LOG_INFO(("Setting the dial prefix has succeeded"));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_DialPrefixSet()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_PPP_DialPrefixSet(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_PPP_DialPrefix_t    dialPrefix);


/*!
 * @brief Get the dial prefix.
 *          This function is synchronous.
 *
 * @param[in]  sessionHandle     Session handle.
 * @param[out] dialPrefix        Dial prefix : pulse or tone.
 *
 * @retval #NCM_STATUS_OK       Dial prefix has been obtained with success.
 * @retval #NCM_STATUS_FAILURE  Getting dial prefix has failed.
 *
 * @see NCM_PPP_DialPrefixSet()
 *
 *  Get the dial prefix.
 *
 * @code
 *
void function(NCM_SESSION_Handle_t l_sess,
              NCM_PPP_DialPrefix_t dialPrefix)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_FAILURE;
    NCM_PPP_DialPrefix_t    l_dialPrefix = {'2','1','8','\0'};
    int                     l_cmp;

    l_status = NCM_PPP_DialPrefixGet(l_sess, l_dialPrefixGet);
    l_cmp = strcmp(dialPrefix, l_dialPrefixGet);

    if ( (l_status != NCM_STATUS_OK) || (0 != l_cmp) )
    {
        LOG_ERROR(("Failed to get the dial prefix: %#lx.",
                    l_status));
        LOG_ERROR(("NCM_STATUS_OK != NCM_PPP_DialPrefixGet()"));
    }
    else
    {
        LOG_INFO(("Getting the dial prefix has succeeded"));
        LOG_INFO(("NCM_STATUS_OK == NCM_PPP_DialPrefixGet()"));
    }
}
 *
 * @endcode
 *
 */
SYSTEM_STATUS NCM_PPP_DialPrefixGet(
        NCM_SESSION_Handle_t    sessionHandle,
        NCM_PPP_DialPrefix_t    dialPrefix);


/*! @} */ /* NCM_IF_PPP */

/*! @} */ /* NCM_INTERFACE */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_INTERFACE_H_ */
