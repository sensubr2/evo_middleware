
/**
 ******************************************************************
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


#ifndef _NCM_DHCP_ALG_H_
#define _NCM_DHCP_ALG_H_

#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_DHCP_ALG
 * @{
 */


/**************************/
/*        Include         */
/**************************/

/* NCM headers */
#include <ncm_types.h>                     /* NCM_IF_Name_t, ...        */


/***************************************************************************
 *          Defines
 ***************************************************************************/

/*!< @brief  This defines the configuration methods supported by the DHCP ALG on this interface.
 * Contains one or several NCM_DHCP_ALG_INTERFACE_CONFIG_METHOD_* bit field values.
 */
typedef uint32_t NCM_DHCP_ALG_InterfaceConfigMethod_t;

/*!< @brief This interface supports the Wifi WPS Push Button method. */
#define NCM_DHCP_ALG_INTERFACE_CONFIG_METHOD_WIFI_PBC		(0x00000001)
/*!< @brief This interface supports the Wifi WPS PIN Code method. */
#define NCM_DHCP_ALG_INTERFACE_CONFIG_METHOD_WIFI_PIN		(0x00000002)


/*!< @brief This defines the maximum number of interfaces that a DHCP ALG could support in its configuration. */
#define NCM_DHCP_ALG_INTERFACES_MAX_NB						(10U)


/***************************************************************************
 *          Enums
 ***************************************************************************/

/*!
 * @enum NCM_DHCP_ALG_Status_t
 * @brief This enumeration indicates the status of the DHCP ALG.
 *
 */
typedef enum
{
    NCM_DHCP_ALG_STATUS_UNDEF = (0U),               /*!< @brief Not used */
    NCM_DHCP_ALG_STATUS_DISABLED = (1U),            /*!< @brief The DHCP ALG is deactivated. */
    NCM_DHCP_ALG_STATUS_SUCCESS = (2U),             /*!< @brief The DHCP ALG has detected a remote DHCP Server and is connected on current interface. */
    NCM_DHCP_ALG_STATUS_FAILURE = (3U),             /*!< @brief The detection or association to an existing DHCP Server failed on all allowed interfaces. */
    NCM_DHCP_ALG_STATUS_CONFLICT = (4U),            /*!< @brief The DHCP ALG has failed because of a conflict. */
    NCM_DHCP_ALG_STATUS_DISCONNECTED = (5U),        /*!< @brief The DHCP ALG is running as disconnected. */
    NCM_DHCP_ALG_STATUS_SEARCHING = (6U),           /*!< @brief The DHCP ALG is running a remote DHCP Server detection on current interface. */
    NCM_DHCP_ALG_STATUS_WIFI_PIN_PAIRING = (7U),    /*!< @brief The Wifi interface is waiting for pairing with a
                                                        remote Access Point using the WPS PIN method. */
    NCM_DHCP_ALG_STATUS_WIFI_PBC_PAIRING = (8U),    /*!< @brief The Wifi interface is waiting for pairing with a
                                                        remote Access Point using the WPS PBC method. */
    NCM_DHCP_ALG_STATUS_WIFI_ASSOCIATING = (9U),    /*!< @brief The Wifi interface is in connection process with a remote Access Point. */
    NCM_DHCP_ALG_STATUS_LINK_ERROR = (10U),         /*!< @brief The DHCP ALG could not perform detection because of a link error on
                                                        the requested interfaces.
                                                        This can occur when Wifi could not connect, or the Ethernet cable is unplugged. */
    NCM_DHCP_ALG_STATUS_LASTVALUE = (11U)           /*!< @brief Not used */
} NCM_DHCP_ALG_Status_t;


/***************************************************************************
 *          Structures
 ***************************************************************************/


/*!< @brief This structure contains the information and capabilities of an interface used by the DHCP ALG. */
typedef struct
{
	NCM_IF_Name_t ifName;									/*!< @brief Name of the interface */
	NCM_DHCP_ALG_InterfaceConfigMethod_t configMethod;		/*!< @brief Contain the current configuration for this interface when retrieved using NCM_DHCP_ALG_GetInfo().
When retrieved using NCM_DHCP_ALG_GetCapabilities(), it contains the allowed DHCP ALG configuration methods for this interface.
Can be zero, or contain one or more NCM_DHCP_ALG_INTERFACE_CONFIG_METHOD_* bit value.
 */
} NCM_DHCP_ALG_InterfaceInfo_t;


/*!< @brief This structure contains the configuration of the DHCP ALG. */
typedef struct
{
	bool applyLastSearchResult;				/*!< @brief If this flag is set, it indicates that the configuration to be applied is the one obtained from the last search. The interfaces parameter is ignored.
If this flag is not set, the provided interfaces array must contain ifNames from the array retrieved using NCM_DHCP_ALG_GetCapabilities.
 */
	bool isEnabled;							/*!< @brief If this flag is set, the DHCP ALG is activated on provided interfaces array.
If this flag is not set, the DHCP ALG is deactivated.
 */
	uint32_t numInterfaces;					/*!< @brief Number of interfaces info filled in the devices table. */
	NCM_DHCP_ALG_InterfaceInfo_t interfaces[NCM_DHCP_ALG_INTERFACES_MAX_NB];	/*!< @brief Array of one or more interface on which the DHCP ALG will operate. The devices in this array must have been retrieved using the NCM_DHCP_ALG_GetCapabilities function. */
} NCM_DHCP_ALG_Config_t;


/*!< @brief This structure contains the current status of a DHCP ALG search. */
typedef struct
{
	NCM_IF_Name_t    			currentActiveInterface;		/*!< @brief Name of the interface currently connected to the remote DHCP server. This interface must be present in the configured interfaces array. */
	NCM_DHCP_ALG_Status_t       status;				/*!< @brief Current status of the DHCP ALG. */
	struct sockaddr_storage	    dhcpServerAddr;		/*!< @brief Address of the detected remote DHCP server. This field is valid only when DHCP ALG is enabled. */
} NCM_DHCP_ALG_Info_t;


/*!< @brief This structure contains the current status of a DHCP ALG search. */
typedef struct
{
	NCM_DHCP_ALG_InterfaceInfo_t    interface;			/*!< @brief Interface information on which the DHCP ALG is currently searching. */
	NCM_DHCP_ALG_Status_t           status;				/*!< @brief Status of the DHCP ALG search. */
	struct sockaddr_storage	        dhcpServerAddr;		/*!< @brief Address of the remote DHCP server of the when the DHCP ALG search succeeded. */
} NCM_DHCP_ALG_SearchStatus_t;


/*!< @brief This structure contains the capabilities supported by the DHCP ALG configuration. */
typedef struct
{
	uint32_t				maxInterfacesInConfig;		/*!< @brief Max number of interfaces in a DHCP ALG configuration. Value must be between 1 and NCM_DHCP_ALG_INTERFACES_MAX_NB. */
	uint32_t				numSupportedInterfaces;		/*!< @brief Number of interfaces info filled in the supportedInterfaces table. Value must be between 1 and NCM_DHCP_ALG_INTERFACES_MAX_NB. */
	NCM_DHCP_ALG_InterfaceInfo_t	supportedInterfaces[NCM_DHCP_ALG_INTERFACES_MAX_NB];	/*!< @brief Table of supported interfaces and their configuration method capabilities for the DHCP ALG functionality.
These interfaces are used by the DHCP ALG to connect to an existing DHCP Server. */
} NCM_DHCP_ALG_Capabilities_t;



/***************************************************************************
 *          Functions
 ***************************************************************************/

/*!
 * @brief These API functions are used to query the capabilities of a LAN Host device.
 * This function does not requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] capabilities  capabilities to retrieve.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @pre
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *      uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *      uint32_t l_numInterfacesReturned = 0U;
 *      SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 *      l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned, l_accessMethodFilter);
 *      if (l_status == NCM_STATUS_OK)
 *      {
 *          uint32_t l_i, l_j;
 *          NCM_DHCP_ALG_Capabilities_t l_dhcp_alg_capabilities;
 *
 *          for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *          {
 *              l_status = NCM_DHCP_ALG_GetCapabilities(sess,
 *                                                      l_interfaces[l_i].name,
 *                                                      &l_dhcp_alg_capabilities);
 *              if ( NCM_STATUS_NOT_SUPPORTED == l_status )
 *              {
 *                  LOG_INFO(("The interface \"%s\" doesn't support the DHCP ALG.",
 *                                  l_interfaces[l_i].name));
 *              }
 *              else if ( NCM_STATUS_OK == l_status )
 *              {
 *                  LOG_INFO(("The interface \"%s\" supports the DHCP ALG.",
 *                                  l_interfaces[l_i].name));
 *
 *                  if (0U == l_dhcp_alg_capabilities.numSupportedInterfaces)
 *                  {
 *                      LOG_ERROR(("DHCP ALG cannot be configured on any interface."));
 *                  }
 *                  else
 *                  {
 *                      LOG_INFO(("The interface \"%s\" supports the DHCP ALG on %d interface(s):",
 *                                                          l_interfaces[l_i].name,
 *                                                          l_dhcp_alg_capabilities.numSupportedInterfaces));
 *                      for (l_j=0U; l_j<l_dhcp_alg_capabilities.numSupportedInterfaces; l_j++)
 *                      {
 *                          LOG_INFO(("DHCP ALG possible on interface \"%s\";",
 *                                              l_dhcp_alg_capabilities.supportedInterfaces[l_i].ifName));
 *                      }
 *                  }
 *              }
 *          }
 *      }
 *  }
 * @endcode
 */
SYSTEM_STATUS NCM_DHCP_ALG_GetCapabilities(
			NCM_SESSION_Handle_t    sessionHandle,
			const NCM_IF_Name_t     ifName,
			NCM_DHCP_ALG_Capabilities_t * capabilities);

/*!
 * @brief Retrieve current status information of the DHCP ALG.
 * This function does not require to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] status          The cable link information.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @pre  The DHCP ALG capabilities must have been retrieved to detect an interface supporting this feature.
 *
 * @see NCM_DHCP_ALG_GetCapabilities()
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess, NCM_IF_Name_t * dhcp_alg_ifname)
 *  {
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *		NCM_DHCP_ALG_Info_t l_dhcp_alg_status;
 *
 * 		l_status = NCM_DHCP_ALG_GetInfo(sess, dhcp_alg_ifname, &l_dhcp_alg_status);
 *      if ( NCM_STATUS_OK != l_status )
 *      {
 *          LOG_ERROR(("Failed to get the DHCP ALG status of the interface \"%s\": %#x.",
 *                                  dhcp_alg_ifname, l_status));
 *      }
 *     else
 *      {
 *          LOG_INFO(("Current status of the DHCP ALG on interface \"%s\": ",
 *                  "active underlying interface: \"%s\" status: %#x."
 *                  dhcp_alg_ifname, l_dhcp_alg_status.currentActiveInterface, l_dhcp_alg_status.status));
 *          s_success_test_nb++;
 *      }
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DHCP_ALG_GetInfo(
					NCM_SESSION_Handle_t    sessionHandle,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Info_t   * status);
					
/*!
 * @brief Retrieve current configuration of the DHCP ALG.
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] config        The config that needs to be retrieved
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_DHCP_ALG_Config_t l_config;
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_DHCP_ALG_GetConfig(l_sess, l_interfaces[l_i].name, &l_config);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DHCP_ALG_GetConfig(
					NCM_SESSION_Handle_t    sessionHandle,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_Config_t * config);

/*!
 * @brief Set the DHCP ALG configuration.
 * This function requires to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] config        The config that needs to be set
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_CONFIG             The configuration is not opened.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @pre  A NCM configuration shall be opened using the NCM session @p sessionHandle.
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_DHCP_ALG_Config_t l_config;
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_DHCP_ALG_SetConfig(l_sess, l_interfaces[l_i].name, &l_config);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DHCP_ALG_SetConfig(
					NCM_SESSION_Handle_t    sessionHandle,
					const NCM_IF_Name_t     ifName,
					const NCM_DHCP_ALG_Config_t * config);


/*!
 * @brief This function initiates a search of a remote DHCP Server without affecting the current
 * configuration. This function does not require to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[in]  numInterfaces The config that needs to be set
 * @param[in]  interfaces	 Interfaces on which we want to initiate the search
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @pre
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_DHCP_ALG_Config_t l_config;
 * 			NCM_DHCP_ALG_InterfaceInfo_t l_iface;
 * 			l_iface.ifName = l_interfaces[l_i].name;
 * 			l_iface.configMethod = NCM_DHCP_ALG_INTERFACE_CONFIG_METHOD_WIFI_PBC;
 *
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_DHCP_ALG_InitiateSearch(l_sess, l_interfaces[l_i].name, 1U, &l_iface);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DHCP_ALG_InitiateSearch(
					NCM_SESSION_Handle_t    sessionHandle,
					const NCM_IF_Name_t     ifName,
					uint32_t numInterfaces,
					const NCM_DHCP_ALG_InterfaceInfo_t * interfaces);


/*!
 * @brief Cancel the DHCP Server detection. The configuration will stay in previous valid
 * state. This function does not require to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @pre
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_DHCP_ALG_Config_t l_config;
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_DHCP_ALG_CancelSearch(l_sess, l_interfaces[l_i].name);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DHCP_ALG_CancelSearch(
					NCM_SESSION_Handle_t    sessionHandle,
					const NCM_IF_Name_t     ifName);


/*!< @brief Read the current search status. This is independent from the current
configuration. */

/*!
 * @brief Cancel the DHCP Server detection. The configuration will stay in previous valid
 * state. This function does not require to open a configuration.
 *
 * @param[in]  sessionHandle Session Handle.
 * @param[in]  ifName        Interface name.
 * @param[out] config        The config that needs to be set
 *
 * @retval #NCM_STATUS_OK                    The @p ifFlags interface flags has been filled with success.
 * @retval #NCM_STATUS_FAILURE               The retrieve of the @p ifFlags interface flags has failed.
 * @retval #NCM_STATUS_INVALID_PARAMETER     One or more parameters are invalid.
 * @retval #NCM_STATUS_NO_INTERFACE          The interface does not exist or is not supported.
 * @retval #NCM_STATUS_NOT_SUPPORTED         The interface does not support this functionality.
 *
 * @pre
 *
 * @code
 *
 *  void func(NCM_SESSION_Handle_t * sess)
 *  {
 *  	uint32_t l_accessMethodFilter = NCM_IF_ACCESS_METHOD_NGI;
 *  	uint32_t l_numInterfacesReturned = 0U;
 *		SYSTEM_STATUS l_status = NCM_STATUS_OK;
 *
 * 		l_status = NCM_IF_GetInterfaces(sess, g_interfaces,K_NCM_TEST_INTERFACES_MAX_NB, &l_numInterfacesReturned,l_accessMethodFilter);
 * 		if( l_status == NCM_STATUS_OK )
 * 		{
 * 			uint32_t l_i = 0U;
 * 			NCM_DHCP_ALG_Config_t l_config;
 *
 * 		    for (l_i=0U; l_i<l_numInterfacesReturned; l_i++)
 *			{
 * 				        l_status = NCM_DHCP_ALG_CancelSearch(l_sess, l_interfaces[l_i].name);
 * 			}
 * 		}
 *	}
 * @endcode
 *
 */
SYSTEM_STATUS NCM_DHCP_ALG_GetSearchStatus(
					NCM_SESSION_Handle_t    sessionHandle,
					const NCM_IF_Name_t     ifName,
					NCM_DHCP_ALG_SearchStatus_t * searchStatus);



/*! @} */ /* NCM_DHCP_ALG */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_DHCP_ALG_H_ */


