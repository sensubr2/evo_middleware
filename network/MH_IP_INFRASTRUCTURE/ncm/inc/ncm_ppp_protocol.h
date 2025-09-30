#ifndef NCM_PPP_PROTOCOL_H
#define NCM_PPP_PROTOCOL_H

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


#include <pppd_api.h>

/*!
 * @addtogroup NCM_SERVER
 * @{
 */

/*!
 * @brief Child structure of @ref NCM_DynamicProtocolRegistration_t for PPP protocol.
 *
 * @see NCM_DynamicProtocolRegistration_t, NCM_DynamicProtocolRegister()
 */
typedef struct {
    NCM_DynamicProtocolType_t type; /*!< @brief Should be @ref NCM_DYNAMIC_PROTOCOL_PPP */
    SYSTEM_STATUS (*init)(void); /*!< @brief Pointer to the function which initializes PPP component. */
    SYSTEM_STATUS (*term)(void); /*!< @brief Pointer to the function which terminates PPP component. */
    SYSTEM_STATUS (*open)(
            const PPPD_TTYConfiguration  *ptTTYConf,
            const PPPD_ChatConfiguration *ptChatConf,
            const PPPD_UserConfiguration *ptUserConf,
            const PPPD_PPPConfiguration  *ptPPPConf,
            const PPPD_IPConfiguration   *ptIPConf,
            const PPPD_AppConfiguration  *ptAppConf,
            const PPPD_ProgressCB        *ptProgressCB,
            const PPPD_PhoneNumbers      *ptPhoneNums,
            PPPD_Baudrate                 minBaudRate,
            PPPD_Baudrate                 maxBaudRate,
            uint32_t                      timeout,
            PPPD_IfName                   interfaceName
                         ); /*!< @brief Pointer to the function which open PPP tunnel. */
    SYSTEM_STATUS (*close)(PPPD_IfName interfaceName); /*!< @brief Pointer to the function which close PPP tunnel. */
    SYSTEM_STATUS (*getOptions)(
            PPPD_IfName         interfaceName,
            uint32_t           *MTU,
            uint32_t           *MRU,
            PPPD_AddressString  localAddress,
            PPPD_AddressString  peerAddress,
            PPPD_AddressString  defaultGateway,
            PPPD_AddressString  primaryDNS,
            PPPD_AddressString  secondaryDNS
                               ); /*!< @brief Pointer to the function which gives back the value of options negotiated by PPP. */
    SYSTEM_STATUS (*registerCallback)(
            PPPD_XNET_NOTIFIER callback,
            PPPD_ClientHandle *handle,
            void *userContext
                                        ); /*!< @brief Pointer to the function which allows to register PPP callback providing configuration negotiated */
    SYSTEM_STATUS (*unregisterCallback)(
            PPPD_ClientHandle handle); /*!< @brief Pointer to the function which allows to unregister PPP callback */
} NCM_PPP_Registration_t;

/*! @} */ /* NCM_SERVER */

#ifdef __cplusplus
}
#endif

#endif /* NCM_PPP_PROTOCOL_H */
