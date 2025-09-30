#ifndef NCM_DHCP_PROTOCOL_H
#define NCM_DHCP_PROTOCOL_H

#ifdef __cplusplus
extern "C" {
#endif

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


#include <dhcp_api.h>

/*!
 * @addtogroup NCM_SERVER
 * @{
 */

/*!
 * @brief Child structure of @ref NCM_DynamicProtocolRegistration_t for DHCP protocol.
 *
 * @sa NCM_DynamicProtocolRegistration_t, NCM_DynamicProtocolRegister()
 */
typedef struct {
    NCM_DynamicProtocolType_t type; /*!< @brief Should be @ref NCM_DYNAMIC_PROTOCOL_DHCP */
    SYSTEM_STATUS (*init)(void); /*!< @brief Pointer to the function which initializes DHCP component. */
    SYSTEM_STATUS (*term)(void); /*!< @brief Pointer to the function which terminates DHCP component. */
    SYSTEM_STATUS (*start)(
            const DHCP_InterfaceConfig_t    * ifConfig,
            uint32_t                          nbRequestedParameters,
            const uint8_t                   * parameterRequestList,
            uint32_t                          nbRequiredParameters,
            const uint8_t                   * parameterRequiredList,
            DHCP_NotifyCb                     dhcpNotifyCb,
            void                            * userContext,
            uint32_t                          nbClientOptions,
            const DHCP_ClientOptions_t      * clientOptions,
            int                               stateMode,
            sa_family_t                       family);    /*!< @brief Pointer to the function which starts DHCP negotiation. */
    SYSTEM_STATUS (*release)(
            const DHCP_InterfaceConfig_t  * ifConfig,
            sa_family_t                     family);  /*!< @brief Pointer to the function which releases DHCP lease. */
    SYSTEM_STATUS (*getOptionValue)(
            const char          interfaceName[IF_NAMESIZE],
            uint8_t             optionCode,
            uint8_t             indexOptionValue,
            uint8_t           * optionContent,
            uint8_t             maxSize,
            sa_family_t         family); /*!< @brief Pointer to the function which gives back the value of given options negotiated by DHCP. */
    SYSTEM_STATUS (*getAllOptionValues)(
            const char              interfaceName[IF_NAMESIZE],
            uint8_t                 optionCode,
            uint8_t               * optionContentArray,
            uint32_t                nbAvailableElem,
            uint32_t              * nbExistingElem,
            sa_family_t             family); /*!< @brief Pointer to the function which gives back all values of the given options negotiated by DHCP. */
    SYSTEM_STATUS (*setFilter)(
            const char          interfaceName[IF_NAMESIZE],
            uint8_t             optionCode,
            const uint8_t     * filterValue,
            uint8_t             len,
            sa_family_t         family); /*!< @brief Pointer to the function which set a filter for mandatory value for option negotiated by DHCP. */
    SYSTEM_STATUS (*unsetFilter)(
            const char          interfaceName[IF_NAMESIZE],
            sa_family_t         family); /*!< @brief Pointer to the function which unset the filter for mandatory value for option negotiated by DHCP. */
    char * (*statusToString)(SYSTEM_STATUS status); /*!< @brief Pointer to the function which returns a string matching the status passed in parameter if within DHCP status scope. */
} NCM_DHCP_Registration_t;

/*! @} */ /* NCM_SERVER */

#ifdef __cplusplus
}
#endif

#endif /* NCM_DHCP_PROTOCOL_H */
