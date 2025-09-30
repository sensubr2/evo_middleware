#ifndef NCM_H
#define NCM_H

#ifdef __cplusplus
extern "C" {
#endif

/*
Copyright (c) NDS Limited 2005-2011
 
P R O P R I E T A R Y & C O N F I D E N T I A L
 
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
** PROJECT      : Fusion
** COMPONENT    : $component $
** INTERFACE    : $filename.h
** IDENTIFIER   : $Id	$
** CREATION     : $date $
** AUTHOR       : $author $
** REVISION     : $revision $
** MODIFICATION : $Author:  $    $Date:  $    $Modtime:  $
** DESCRIPTION  : NCM - Common functions
*/

/**
 * @if STANDALONE_ICD
 *
 * @mainpage NCM Network Configuration Management
 *
 * This module provides a way to manage the TCP/IP stack configuration
 * of the whole STB.
 * With it, the management of @ref NCM_INTERFACE "interface parameters",
 * @ref NCM_ROUTES "routes" and @ref NCM_DNS "DNS" are allowed
 * to every other components.
 * Moreover, NCM allows to manage dynamic protocols to manage one or more
 * interfaces such as @ref NCM_IF_DHCP "DHCP" and @ref NCM_IF_PPP "PPPD".
 *
 * @section net_conf_sec Network Configuration
 *  One important concept in NCM is the network configuration.
 *  A configuration is a set of parameters which describes the whole TCP/IP
 *  stack. It's a @em picture of the TCP/IP stack. \n
 *  NCM, to correctly configure the TCP/IP stack, does some checks of coherence
 *  on all parameters. For instance, only one default route can be present
 *  in the TCP/IP stack. These coherence checks are done before appling any
 *  change.\n
 *  To do any action on the TCP/IP stack such as adding an address or get the
 *  list of the routes, a NCM configuration shall be opened using the function
 *  NCM_CONFIG_OpenConfiguration(). \n
 *  Then the action can be done by calling the NCM functions such as
 *  NCM_IF_AddAddress(). NCM checks every changes but they are not applied. \n
 *  To apply the change in the running FusionOS TCP/IP stack of the following
 *  functions, the configuration should be applied using the function
 *  NCM_CONFIG_ApplyConfiguration() :
 *  @li NCM_ROUTES_AddRoute(), NCM_ROUTES_DelRoute()
 *  @li NCM_DNS_SetServers()
 *  @li NCM_IF_AddAddress(), NCM_IF_DelAddress()
 *  @li NCM_IF_SetFlags(), NCM_IF_SetMTU()
 *  @li NCM_IF_DHCP_NegotiateLease(), NCM_IF_DHCP_Release()
 *  @li NCM_PPP_Open(), NCM_PPP_Close()
 *  @li NCM_CableLink_SetScanList()
 *  @li NCM_DHCP_ALG_SetConfig()
 *  @li NCM_PortMapping_AddEntry(), NCM_PortMapping_DeleteEntryByHandle()
 *  @li NCM_Wifi_AP_SetConfig()
 *  @li NCM_Wifi_PowerControl()
 *  @li NCM_Wifi_SetConnectionConfig(), NCM_Wifi_SetConnectionPassphrase()
 *  @li NCM_TIME_SetEnableState(), NCM_TIME_SetServers()
 *
 * @note
 *  The @ref NCM_IF_PPP "PPP feature" is supported only in the configuration
 *  @ref NCM_CONFIG_CURRENT (due to the in-live NCM_PPP_AppConfiguration_t
 *  parameter). Consequently, the @ref NCM_IF_PPP "PPP feature" can not be
 *  started during the STB boot sequence using the configuration
 *  @ref NCM_CONFIG_BOOT or @ref NCM_CONFIG_DEFAULT_FACTORY.
 *
 *  To retrieve some parameters of the TCP/IP stack, no need to apply the
 *  configuration. \n
 *  Then NCM allows to store the configuration in a persistent file system in
 *  order to be automatically apply at next boots of the STB. This can be done
 *  using the function NCM_CONFIG_CommitConfiguration().\n
 *  Endly, don't forget to close the configuration using the function
 *  NCM_CONFIG_CloseConfiguration(). \n
 *  All these functions are fully describes in the paragraph
 *  @ref NCM_CONFIG "Network Configuration".\n
 *  \n
 *  4 configurations can be opened:
 *  @li @ref NCM_CONFIG_NEW \n
 *      An empty configuration.
 *  @li @ref NCM_CONFIG_CURRENT \n
 *      The configuration currently set.
 *  @li @ref NCM_CONFIG_BOOT \n
 *      The configuration automatically applied at boot time. The configuration
 *      is written in a persistent file system.
 *  @li @ref NCM_CONFIG_DEFAULT_FACTORY \n
 *      The configuration automaically applied at boot time if no
 *      @ref NCM_CONFIG_BOOT configuration exists. This configuration is
 *      read-only.
 *
 * After opening one of these configurations, they can be opened, modified,
 * commited, applied and closed. The @ref NCM_CONFIG_CURRENT and the
 * @ref NCM_CONFIG_BOOT can be opened by only one NCM client in the same time.
 * Moreover, if the @ref NCM_CONFIG_CURRENT is opened by one NCM client,
 * another client can NOT apply its configuration. In the same manner, no
 * configuration can be commited if the @ref NCM_CONFIG_BOOT is already opened.
 *
 * The following diagram shows the action which can be done on every
 * configurations. The boxes represent the configuration which can be opened.
 * The ellipse represents a modified configuration. The configuration can
 * be gotten by changing at least one parameter of any previously described
 * configurations such as adding a DNS server addresses on the
 * @ref NCM_CONFIG_NEW one.
 * All the configurations can be closed.
 *
 * @image html NCM_Config.png "Action on NCM network configuration"
 * @image rtf NCM_Config.png "Action on NCM network configuration"
 *
 *
 * @section phone_settings Phone Settings
 *  NCM manages two Phone settings:
 *  @li Phone Dial Prefix ( NCM_PPP_DialPrefixSet(), NCM_PPP_DialPrefixGet() )
 *  @li Phone Dial Type ( NCM_PPP_DialTypeSet(), NCM_PPP_DialTypeGet() )
 *  These settings do not need an opened NCM configuration, so there is no need
 *  to open a configuration and apply it. They are applied to all already
 *  existing and future configurations. They are not kept after a reboot.
 *
 * @section dyn_proto_reg_sec Dynamic Protocol Registration
 *  NCM may use dynamic protocols such as PPPD and DHCP to manage the
 *  configuration of interfaces. To avoid inclusion of unwanted dynamic
 *  protocols in a project, NCM can use only protocols which have previously
 *  been registered to NCM. To register, the protocols SHALL call
 *  NCM_DynamicProtocolRegister() function. This call SHALL be done during the
 *  prepare run level request of SYSINIT in the same ring level as NCM. By
 *  this matter, NCM can use these dynamic protocols during the active run
 *  level in respect of the @ref NCM_CONFIG_BOOT or the
 *  @ref NCM_CONFIG_DEFAULT_FACTORY configuration.
 *
 *
 *
 * @author Sylvain MARTIENNE
 * @version 1.5.0
 * @date Mar 4th, 2011
 *
 * @endif
 */

#include <system_common.h>


#include <ncm_types.h>

/*!< @brief The following macros are used by IPC API */
#define NCM_MAJOR_VERSION   27U       /*!< @brief NCM Major Version number  */
#define NCM_MEDIUM_VERSION  1U        /*!< @brief NCM Medium Version number */
#define NCM_MINOR_VERSION   0U        /*!< @brief NCM Minor Version number  */
#define NCM_PATCH_VERSION   0U        /*!< @brief NCM Patch Version number  */
#define NCM_NAME    "NCM"             /*!< @brief NCM Component name        */

/*!< @brief Creates component version number */
#define NCM_CREATE_VERSION_NUMBER(major, medium, minor, patch)         \
        ((uint16_t) ( (uint16_t)((uint16_t)(major) << 12U) |  \
                      (uint16_t)((uint16_t)(medium) << 8U) |  \
                      (uint16_t)((uint16_t)(minor)  << 4U) |  \
                      (uint16_t)((uint16_t)(patch)  << 0U)))

/*!< @brief Creates NCM version number */
#define NCM_VERSION_NUMBER NCM_CREATE_VERSION_NUMBER(NCM_MAJOR_VERSION, NCM_MEDIUM_VERSION, NCM_MINOR_VERSION, NCM_PATCH_VERSION)



/**
 * @defgroup NCM_COMMON NCM common stuff
 * @brief NCM status definitions and initialization functions.
 * @addtogroup NCM_COMMON
 * @{
 */

/*****************************************************************************/
/* Status codes                                                              */
/*****************************************************************************/

#define NCM_API_ID 	     	1UL /*!< @brief ID for a NCM API. */

/*! @brief Success status for NCM. */
#define NCM_STATUS_OK                       (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_NONE,    0))

/*! @brief Failure status for NCM. */
#define NCM_STATUS_FAILURE                  (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  1))

/*! @brief This element already exists. */
#define NCM_STATUS_EXIST                    (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  2))

/*! @brief This element doesn't exist. */
#define NCM_STATUS_NO_EXIST                 (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  3))

/*! @brief The interface does not exist or is not supported. */
#define NCM_STATUS_NO_INTERFACE             (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  4))

/*! @brief The configuration is not yet opened. */
#define NCM_STATUS_NO_CONFIG                (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  5))

/*! @brief The configuration is not yet existed. */
#define NCM_STATUS_NO_FILE                  (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  6))

/*! @brief The configuration is already in use. */
#define NCM_STATUS_CONFIG_BUSY              (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  7))

/*! @brief The current session is busy. */
#define NCM_STATUS_SESSION_BUSY             (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  8))

/*! @brief The result has overflowed. */
#define NCM_STATUS_OVERFLOW                 (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE,  9))
    
/*! @brief A global parameter is already defined. */
#define NCM_STATUS_ALREADY_DEFINED          (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 10))

/*! @brief A given parameter is invalid. */
#define NCM_STATUS_INVALID_PARAMETER        (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 11))

/*! @brief The server could not be called (the modem reported a BUSY error condition). */
#define NCM_STATUS_PPP_BUSY_TONE            (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 12))

/*! @brief The phone line is not plugged in or if the line is already in use.
 * This may only happen when using a modem (not a straight serial line). */
#define NCM_STATUS_PPP_LINE_ERROR           (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 13))

/*! @brief The telephone line used doesn t present a dial tone. The dial tone is not detected.*/
#define NCM_STATUS_PPP_NO_DIAL_TONE         (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 14))

/*! @brief The connection failed caused by the remote system failing to answer the incoming call. */
#define NCM_STATUS_PPP_NO_ANSWER            (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 15))

/*! @brief The connection failed caused by the remote system hanging up the call after answering. */
#define NCM_STATUS_PPP_PHONE_HUNG_UP        (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 16))

/*! @brief The connection failed because bi-lateral authentication could not proceed since the smart card was not inserted. */
#define NCM_STATUS_PPP_NO_CART_INSERTED     (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 17))

/*! @brief The physical connection has been established, but the CHAP/PAP/whatever authentication phase has failed. */
#define NCM_STATUS_PPP_AUTHENTICATION_ERROR (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 18))

/*! @brief The connection failed because the PPP connection couldn�t be established whereas the authentication successed. */
#define NCM_STATUS_PPP_NCP_ERROR            (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 19))

/*! @brief The connection failed because the modem was uninitialized.
 * This normally occurs when the session is quickly disconnected and reconnected. */
#define NCM_STATUS_PPP_MODEM_UNINITIALIZED  (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 20))

/*! @brief The TTY peripheral is locked (maybe already in use). */
#define NCM_STATUS_PPP_TTY_LOCKED           (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 21))

/*! @brief Timeout reached while trying to establish PPP connection. */
#define NCM_STATUS_PPP_TIMEOUT              (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 22))

/*! @brief The used dynamic protocol such DHCP or PPP is not supported or not yet registered. */
#define NCM_STATUS_UNSUPPORTED_PROTOCOL     (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 23))

/*! @brief The PPP conexion has been successfully aborted. */
#define NCM_STATUS_CONFIG_ABORTED           (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 24))

/*! @brief This function is not supported by this interface. */
#define NCM_STATUS_NOT_SUPPORTED            (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 25))

/*! @brief This function is not yet implemented. */
#define NCM_STATUS_NOT_YET_IMPLEMENTED      (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 26))

/*! @brief Not enough memory. */
#define NCM_STATUS_NO_MEMORY                (SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, NCM_API_ID, SEVERITY_SEVERE, 27))

/* @} */ /* NCM_COMMON */

/*****************************************************************************/
/* Component common types                                                  */
/*****************************************************************************/

/*****************************************************************************/
/* Function declarations                                                     */
/*****************************************************************************/

/*!
 * @addtogroup NCM_CLIENT
 * @{
 */
/*!
 * @brief Initialise NCM component.
 *
 * @par Description:
 *  Initialise the NCM component.
 *
 * @retval #NCM_STATUS_OK        The NCM component has been initialised with success.
 * @retval #NCM_STATUS_FAILURE   The initialisation of NCM component has failed.
 *
 * @pre  NCM API shall not already be initialized.
 * @post NCM API shall be initialized.
 */
SYSTEM_STATUS NCM_Init(void);

/*!
 * @brief Terminate NCM component.
 *
 * @par Description:
 *  Terminate the NCM component.
 *
 * @retval #NCM_STATUS_OK        The NCM component has been terminated with success.
 * @retval #NCM_STATUS_FAILURE   The termination of NCM component has failed.
 *
 * @pre  NCM API shall be initialized.
 * @post NCM API shall be terminate.
 */
SYSTEM_STATUS NCM_Term(void);

/* @} */ /* NCM_CLIENT */

/*!
 * @addtogroup NCM_SERVER
 * @{
 */

/*!
 * @brief Initialises the NCM Server component
 *
 *
 * @retval NCM_VERSION_STATUS_OK
 * @retval NCM_STATUS_FAILURE
 *
 * @par Description:
 *        This call internally mimics the Fusion SYSINIT functionality of triggering
 *        the Runlevel requests for Evolution which doesn't use SYSINIT
 *
 */

SYSTEM_STATUS NCM_Server_Evo_Init(void);

/*!
 * @brief Terminates the NCM Server component
 *
 *
 * @retval NCM_VERSION_STATUS_OK
 * @retval NCM_STATUS_FAILURE
 *
 *
 */

SYSTEM_STATUS NCM_Server_Evo_Term(void);

/*!
 * @brief Returns the NCM component version string.
 *
 * @param[out] pStaticVersionString null terminated version string .
 *
 * @retval NCM_VERSION_STATUS_OK                    The NCM component version string has been retrieved with success.
 *
 * @par Description:
 *  Retrieves the standard component's version string, whose length cannot 
 *  exceed @p COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 *  # define NCM_VERSION_STATUS_OK  SYSTEM_MAKE_COMPONENT_STATUS(NCM_COMP_ID, 0, SEVERITY_NONE, 0)
 */
SYSTEM_STATUS NCM_GetVersionString(char * pStaticVersionString);


/*!
 * @brief Register a dynamic protocol such as DHCP or PPP that the NCM component can use.
 *
 * @param[in] registration Pointer to either a structure NCM_DHCP_Registration_t or a structure NCM_PPP_Registration_t.
 *
 * @note
 *  The NCM_DynamicProtocolRegistration_t::type field of the structure NCM_DynamicProtocolRegistration_t allows to identify the real
 *  type of the parameter @p registration. Then, the parameter can be cast in the appropriated structure
 *  (NCM_DHCP_Registration_t or NCM_PPP_Registration_t).
 *
 * @attention
 * The dynamic protocol shall be registered before the @ref NCM_CONFIG_BOOT is applied during the status change to active.
 * A solution is that the dynamic protocol using the component SYSINIT calles this function during the run Level request Prepared.
 *
 * @retval #NCM_STATUS_OK                    The NCM component version string has been retrieved with success.
 * @retval #NCM_STATUS_INVALID_PARAMETER     The @p registration parameter is invalid.
 * @retval #NCM_STATUS_FAILURE               The registration has failed.
 * @retval #NCM_STATUS_UNSUPPORTED_PROTOCOL  The dynamic protocol is not yet supported.
 *
 */
SYSTEM_STATUS NCM_DynamicProtocolRegister(const NCM_DynamicProtocolRegistration_t * registration);


/* @} */ /* NCM_SERVER */

#ifdef __cplusplus
}
#endif

#endif /* NCM_H */

