#ifndef _NCM_SERVER_PPP_H
#define _NCM_SERVER_PPP_H
/*
Copyright (c) NDS Limited 2008-2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <pppd_api.h>
#include <ncm_ppp_protocol.h>
#include <ncm_itc.h>

/* MSCQ509843: Ausdomain and Chapsecret values are been switched before sent to PPPD_Open */
typedef struct {
    char     * UserName;
    char     * AusDomain;
    char     * ChapSecrets;
    char     * PapSecrets;
    bool       IsFilePath;
} ncm_server_ppp_user_conf_t;

typedef struct {
    NCM_PPP_TTYConfiguration_t  * tty_conf;
    NCM_PPP_ChatConfiguration_t * chat_conf;
    ncm_server_ppp_user_conf_t  * user_conf;
    NCM_PPP_PPPConfiguration_t  * ppp_conf;
    NCM_PPP_IPConfiguration_t   * ip_conf;
    NCM_PPP_AppConfiguration_t  * app_conf;
    NCM_PPP_PhoneNumbers_t      * phone_numbers;
    bool                          is_prefix_used;
    NCM_PPP_Baudrate_t            min_baudrate;
    NCM_PPP_Baudrate_t            max_baudrate;
    uint32_t                      timeout;
} ncm_server_ppp_opt_t;

typedef struct {
    NCM_IF_Name_t                 interface;
    bool                          is_applied;
    SYSTEM_STATUS                 result;
} ncm_server_ppp_conf_t;


#define NCM_SERVER_PPP_REGISTRATION_IS_VALID( registration ) \
       ((registration->init  != NULL) && \
        (registration->term  != NULL) && \
        (registration->open  != NULL) && \
        (registration->close != NULL) && \
        (registration->getOptions         != NULL) && \
        (registration->registerCallback   != NULL) && \
        (registration->unregisterCallback != NULL))

/* Callback for PPP */
SYSTEM_STATUS NCM_PPP_CallBack(
        const PPPD_IfName interfaceName,
        SYSTEM_STATUS report,
        const void *userdata);

/* Network configuration callback for PPP */
void NCM_PPP_NetConfCallBack(
        PPPD_ClientHandle handle,
        PPPD_NetworkConfiguration *xnet_configuration,
        uint32_t num_configuration,
        void *userContext);

SYSTEM_STATUS ncm_server_ppp_register(
        NCM_PPP_Registration_t *registration);

SYSTEM_STATUS ncm_server_ppp_is_registered(void);

SYSTEM_STATUS ncm_server_ppp_init(void);

SYSTEM_STATUS ncm_server_ppp_term(void);

SYSTEM_STATUS ncm_server_ppp_open(
    const PPPD_TTYConfiguration     * ppp_tty_conf,
    const PPPD_ChatConfiguration    * ppp_chat_conf,
    const PPPD_UserConfiguration    * ppp_user_conf,
    const PPPD_PPPConfiguration     * ppp_conf,
    const PPPD_IPConfiguration      * ppp_ip_conf,
    const PPPD_AppConfiguration     * ppp_app_conf,
    const PPPD_ProgressCB           * ppp_progress_callback,
    const PPPD_PhoneNumbers         * ppp_phone_numbers,
    const bool                        ppp_is_prefix_used,
    PPPD_Baudrate                     ppp_min_baud_rate,
    PPPD_Baudrate                     ppp_max_baud_rate,
    uint32_t                          ppp_timeout,
    PPPD_IfName                       interface_name);

SYSTEM_STATUS ncm_server_ppp_close(NCM_IF_Name_t interface_name);

SYSTEM_STATUS ncm_server_ppp_get_options(
    NCM_IF_Name_t        interface_name,
    uint32_t             * MTU,
    uint32_t             * MRU,
    NCM_AddressString_t  ppp_local_address,
    NCM_AddressString_t  ppp_peer_address,
    NCM_AddressString_t  ppp_gateway,
    NCM_AddressString_t  ppp_dns_addresses_primary,
    NCM_AddressString_t  ppp_dns_addresses_secondary);

void ncm_server_ppp_unregister(void);

SYSTEM_STATUS ncm_server_ppp_free_conf(void);

SYSTEM_STATUS ncm_server_ppp_callback(SYSTEM_STATUS result);

ncm_server_ppp_conf_t * ncm_server_ppp_get_conf(bool create_if_no_exist);

SYSTEM_STATUS ncm_server_ppp_dial_type_set(NCM_PPP_DialType_t dialType);

SYSTEM_STATUS ncm_server_ppp_dial_type_get(NCM_PPP_DialType_t * dialType);

SYSTEM_STATUS ncm_server_ppp_dial_prefix_set(const NCM_PPP_DialPrefix_t dialPrefix);

SYSTEM_STATUS ncm_server_ppp_dial_prefix_get(NCM_PPP_DialPrefix_t dialPrefix);

void ncm_server_ppp_free_options (ncm_server_ppp_opt_t  ** ppp_options);
        
bool ncm_server_ppp_compare_options (
    const ncm_server_ppp_opt_t    * ppp_opt,
    const ncm_server_ppp_opt_t    * current_ppp_opt);

SYSTEM_STATUS ncm_server_ppp_duplicate_options (
    ncm_server_ppp_opt_t          ** dest,
    const ncm_server_ppp_opt_t     * src);

void ncm_server_ppp_mutex_lock (void);

void ncm_server_ppp_mutex_unlock (void);

#endif /* _NCM_SERVER_PPP_H */
