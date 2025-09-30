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

#include <sys/types.h>
#include <sys/socket.h>
#include <arpa/inet.h>

#include <ctype.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>
#include <sys/time.h>
#include <errno.h>

#include <nds/xnet.h>

#include <systemconfig.h>
#include <systemutil_thread.h>
#include <systemutil_dlist.h>
#include "systemutil_tbx.h"
#include "systemutil_tbx_net.h"
#include <systemitc_api.h>

#include <dhcp_api.h>

#include <ncm.h>
#include <ncm_server_diag.h>
#include <ncm_server_main.h>
#include <ncm_config.h>
#include <ncm_config_file.h>
#include <ncm_init.h>
#include <ncm_server_util.h>
#include <ncm_network_config.h>
#include <ncm_server_route.h>
#include <ncm_server_dhcp.h>
#include <ncm_server_ppp.h>
#include <ncm_server_event.h>
#include <ncm_server_thread.h>
#include <ncm_server_apply.h>
#include <ncm_server_address.h>
#include <ncm_server_ip.h>
#include <ncm_server_conf_ip.h>
#include <ncm_server_cablelink.h>
#include <ncm_server_wanip.h>
#include <ncm_server_wifi.h>
#include <ncm_server_conf_wifi.h>
#include <ncm_server_dhcp_alg.h>
#include <ncm_server_conf_dhcp_alg.h>
#include <ncm_server_dhcp_server.h>
#include <ncm_server_portmapping_mng.h>
#include <ncm_server_conf_time.h>
#include <ncm_server_xnet_main.h>
#include <ncm_server_xnet_route.h>
#ifdef WIFI_SUPPORTED
#include <ncm_server_xwifi.h>
#endif /* WIFI_SUPPORTED */
#ifdef MOCA_SUPPORTED
#include <ncm_server_xmoca.h>
#include <ncm_server_moca.h>
#include <ncm_server_conf_moca.h>
#endif
#ifdef NCM_NGI_HELPER
#include <ncm_server_ngi_main.h>
#endif /* NCM_NGI_HELPER */
#ifdef FUSION_HOME_NETWORK_SUPPORTED
#include <ncm_server_igd_client.h>
#endif /* FUSION_HOME_NETWORK_SUPPORTED */
#include <ncm_server_time_mng.h>
#include <ncm_server_dns.h>

#define NCM_UPNP_IGD  1

#define NCM_SERVER_CONFIG_FILE_HANDLE_MISSING_VALUES    1   /* To remove when using XML config only. */
/*
 * 2secs is enough for waiting the DHCP in the apply thread in case of success.
 * In case of error the problem will be managed in the DHCP callback.
 */
#define NCM_SERVER_DHCP_DEFAULT_TIMEOUT_MS              2000U
/*
 * Default value for PPPD is infinite: SYSTEMITC_API_PEND_FOREVER.
 */
#define NCM_SERVER_PPPD_DEFAULT_TIMEOUT_MS              SYSTEMITC_API_PEND_FOREVER


#define NCM_SERVER_MAIN_SEND_ANSWER( ipc_source_hld, ipc_dest_hld, ipc_dest_session_id, message_buffer ) \
    do                                                  \
    {                                                   \
        SYSTEM_STATUS ll_status = NCM_STATUS_FAILURE;   \
        ll_status = ncm_ipc_send( ipc_source_hld,       \
                                  ipc_dest_hld,         \
                                  ipc_dest_session_id,  \
                                  message_buffer);      \
        if ( !SYSTEM_STATUS_IS_OK(ll_status) )          \
        {                                               \
            NCM_LOG_ERROR(("Failed to send IPC response: %#lx.", \
                        ll_status));                    \
        }                                               \
    } while (0)

/*
 * DEFINITION OF STATIC VARIABLES
 */
struct ncm_server_main_st {
    ncm_server_thread_t             *thr;
    ncm_ipc_t                       *ipc;
    SYSTEMUTIL_CTX_Context          main_ctx;
    SYSTEMUTIL_CTX_Context          thr_ctx;
    SYSTEMUTIL_THR_Mutex_t          CurrentConfMutex;
    ncm_scheduler_handle_t          *sched;
    ncm_server_scheduler_alarm_id   eth_alarm_id;
};

typedef struct {
    SYSTEMUTIL_DLIST_List_t OpenedConfList;
    SYSTEMUTIL_DLIST_List_t EventSubcriptionList;
    ncm_server_interface_status_list_t  CurrentInterfaceStatusList;
    ncm_server_conf_route_list_t        routeStatusList;
    ncm_server_network_conf *CurrentConf;
    ncm_server_thread_t     *ApplyThr;
    ncm_server_network_conf *TemplateNewConf;
#ifndef CQ177024
    int32_t EthCablePeriod;
    int32_t EthCableMinPeriod;
#endif
    bool NCMIsActive;
    bool DHCPRetry;
    int32_t DHCPWait;
    int32_t PPPDWait;
} ncm_server_structure;

/*
 * STATIC VARIABLES
 */
static ncm_server_main_t     s_my_thr;

static ncm_server_structure *S_NCM_SERVER = NULL;

/* Shutdown RL */
static sem_t *s_ncm_shutdown_apply;

/* Read and parse config file */
#ifdef WIFI_SUPPORTED
static uint32_t S_NCM_SERVER_XWIFI_thread_priority = 5U;
#endif /* WIFI_SUPPORTED */
#ifdef NCM_NGI_HELPER
static uint32_t S_NCM_SERVER_NGI_thread_priority = 5U;
#endif /* NCM_NGI_HELPER */

#if defined(FUSION_HOME_NETWORK_SUPPORTED) || !defined(DIAG_RELEASE)
static bool S_NCM_SERVER_IsUpnpIgdClientEnabled = false;
#endif

static NCM_IF_Name_t s_configFileDefaultLANInterface;          /*<! @brief  Default LAN interface in config file. */
static bool s_stateless_uses_dhcp6 = false;     /*<! @brief  is the stateless interface  */
                                                /*   uses dhcp6 for DNS add retrieval .  */


static NCM_IF_Name_t s_defaultLANInterface = "";    /*<! @brief  Default LAN interface from default route. */

/*
 * STATIC FUNCTIONS
 */

static void ncm_server_main_dhcp_callback(
        const NCM_IF_Name_t         interface,
        SYSTEM_STATUS               rtn_status,
        NCM_DHCPFlags_t             dhcp_flags,
        uint32_t                    dhcp_changes,
        bool                        is_v6);

static void ncm_server_main_ppp_callback(
        const NCM_IF_Name_t         interface,
        SYSTEM_STATUS               rtn_status);

static void ncm_server_main_apply_done(
        ncm_server_network_conf *conf_applied,
        SYSTEM_STATUS status,
        int32_t *timeout);

static void ncm_server_main_pre_shutdown(sem_t *sem);

/* static */ void ncm_server_main_run_level_request(
        NcmRunLevelRequest newstate,
        uint32_t handle);

static int32_t ncm_server_main_treat_ipc(
        ncm_itc_msg_ipc_mrcv_t  *msg_ipc,
        int32_t previous_timeout);

static SYSTEM_STATUS ncm_server_main_abort_apply(void);

static SYSTEM_STATUS ncm_server_init(void);

#ifndef CQ177024
static void ncm_server_main_ethernet_cable_status_callback(
        ncm_scheduler_handle_t *sched_hdl,
        void *user_ctx,
        ncm_server_scheduler_alarm_id intern_id);
#endif /* !CQ177024 */

static void ncm_server_main_itc_callback(
        ncm_scheduler_handle_t *sched_hdl,
        void *user_ctx,
        int fd);

static SYSTEM_STATUS ncm_server_main_read_config_file(ncm_server_structure *ncm_server, SYSTEMUTIL_CTX_Context ctx);

static void ncm_server_main_ppp_netconf_callback_add_remove_address(
        const NCM_IF_Name_t interface_name,
        const NCM_IF_Address_t *address,
        const bool is_address_added);

static void ncm_server_main_ppp_netconf_callback_dns_add(
        const struct sockaddr_storage * dns_addresses,
        const uint32_t dns_address_number);

static void ncm_server_main_ppp_netconf_callback_dns_del(const NCM_IF_Name_t interface_name);

static SYSTEM_STATUS ncm_server_main_get_default_wan_interface(
        NCM_IF_Name_t interface);


/* TODO: move this into ncm_config.c */
static SYSTEM_STATUS ncm_server_main_read_config_file_filtered_opt(
                SYSTEMCONFIG_HANDLE configHandle,
                ncm_server_dhcp_default_conf_t * dhcp_default_conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t    l_i = 0U;
    char        l_section_str[64];
    char        l_option_str[64];
    uint32_t    l_opt_code, l_opt_nb;
    uint32_t    l_opt_length = NCM_SERVER_DHCP_MAX_LENGTH;
    uint8_t     l_opt_val[NCM_SERVER_DHCP_MAX_LENGTH];
    uint32_t    l_opt_val_str_length = 0U;
    char        l_opt_val_str[(NCM_SERVER_DHCP_MAX_LENGTH*3U)+1U]; /* Length computed for an hexa+token based string. */
    bool        l_is_stateless_uses_dhcp6 = false;

    NCM_LOG_FN_ENTRY("ncm_server_main_read_config_file_filtered_opt");


    /* Get the filtered DHCP option. */
    l_status = SYSTEMCONFIG_GetIntegerValue(configHandle,
            NCM_DHCP_SECTION_NAME,
            NCM_SERVER_DHCP_FILTER_OPT_NB_ENTRIES,
            &l_opt_nb);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
/*#ifdef NCM_SERVER_CONFIG_FILE_HANDLE_MISSING_VALUES*/
#if 0   /* We don't accept this key being not available. */
        NCM_LOG_INFO(("No filtered DHCP option to parse: %#lx.",
                l_option_str, l_status));

        /* No option specified. Exit from this section reading. */
        l_status = NCM_STATUS_OK;
#else
        NCM_LOG_ERROR(("Failed to get the number of filtered DHCP options \"%s\": %#lx.",
                NCM_SERVER_DHCP_FILTER_OPT_NB_ENTRIES, l_status));
        l_status = NCM_STATUS_FAILURE;
#endif
        goto Error;
    }

    if (l_opt_nb > NCM_SERVER_DHCP_FILT_OPT_MAX_NB)
    {
        NCM_LOG_ERROR(("The number of filtered DHCP options \"%s\" is more than permitted by implementation: %u > %u.",
                NCM_SERVER_DHCP_FILTER_OPT_NB_ENTRIES, l_opt_nb, NCM_SERVER_DHCP_FILT_OPT_MAX_NB));
        l_status = NCM_STATUS_NO_MEMORY;
        goto Error;
    }

    for (l_i = 0U; l_i < l_opt_nb; l_i++)
    {
        /* Build the section option name. */
        (void)snprintf(l_section_str, sizeof(l_section_str), "%s%u", NCM_DHCP_FILTER_OPT_SECTION_NAME, (l_i+1U));

        /* Get the filtered DHCP option. */
        (void)snprintf(l_option_str, sizeof(l_option_str), "%s", NCM_SERVER_DHCP_FILTER_OPT_CODE);
        l_status = SYSTEMCONFIG_GetIntegerValue(configHandle,
                l_section_str,
                l_option_str,
                &l_opt_code);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
#ifdef NCM_SERVER_CONFIG_FILE_HANDLE_MISSING_VALUES
            NCM_LOG_INFO(("No filtered DHCP option \"%s\": %#lx. Parse is now terminated.",
                    l_option_str, l_status));

            /* No option specified. Exit from this section reading. */
            l_status = NCM_STATUS_OK;
#else
            NCM_LOG_ERROR(("No filtered DHCP option \"%s\": %#lx.",
                    l_option_str, l_status));
            l_status = NCM_STATUS_FAILURE;
#endif
            goto Error;
        }

        NCM_LOG_INFO(("Obtained a filtered DHCP option from config file:"));
        NCM_LOG_INFO(("- opt_code=%d", l_opt_code));


        /* An option code is present in the config file. Now retrieve the value. */
        sprintf(l_option_str, "%s", NCM_SERVER_DHCP_FILTER_OPT_VALUE);
        l_opt_val_str_length = NCM_SERVER_DHCP_MAX_LENGTH;
        l_status = SYSTEMCONFIG_GetStringValue(configHandle,
                l_section_str,
                l_option_str,
                &l_opt_val_str_length,
                l_opt_val_str);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("No string value for DHCP option \"%s\": %#lx.",
                    l_option_str, l_status));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        /* No null termination was added. */
        l_opt_val_str[l_opt_val_str_length] = '\0';
        NCM_LOG_INFO(("- opt_val_string=\"%s\"", l_opt_val_str));

        /* Convert this string into a binary array. */
        l_status = ncm_hexa_str_to_bin_token(l_opt_val, &l_opt_length,
                l_opt_val_str, NCM_SERVER_DHCP_OPT_VALUE_TOKEN);
        if ((!SYSTEM_STATUS_IS_OK(l_status)) || (0U == l_opt_length) || (NCM_SERVER_DHCP_MAX_LENGTH < l_opt_length))
        {
            NCM_LOG_ERROR(("Unable to convert the string \"%s\" to hexa value for DHCP option \"%s\" length %u: %#lx.",
                    l_opt_val_str, l_option_str, l_opt_length, l_status));
            goto Error;
        }

        NCM_LOG_INFO(("opt_code=%u  opt_length=%u", l_opt_code, l_opt_length));

        /* Store this filtered DHCP option into the DHCP conf. */
        dhcp_default_conf->nb_filtered_options++;
        dhcp_default_conf->filtered_options[l_i].opt_code = l_opt_code;
        dhcp_default_conf->filtered_options[l_i].opt_length = (uint8_t)l_opt_length;
        memcpy(dhcp_default_conf->filtered_options[l_i].opt_value,
                (const void *)l_opt_val, l_opt_length);
    }



     /* Get the stateless uses dhcp6 DHCP option. */

    l_status = SYSTEMCONFIG_GetBooleanValue(configHandle,
               NCM_DHCP_SECTION_NAME,
               NCM_SERVER_DHCP_STATELESS_USES_DHCP6,
               &l_is_stateless_uses_dhcp6);
       if (!SYSTEM_STATUS_IS_OK(l_status))
       {
#ifdef NCM_SERVER_CONFIG_FILE_HANDLE_MISSING_VALUES
           NCM_LOG_INFO(("No \"%s\" attribute for DHCP name, status: %#lx. Parse is now terminated.",
                   NCM_SERVER_DHCP_STATELESS_USES_DHCP6, l_status));

           /* No option specified. Exit from this section reading. */
           l_status = NCM_STATUS_OK;
#else
           NCM_LOG_ERROR(("No \"%s\" attribute for DHCP name, status: %#lx.",
                   NCM_SERVER_DHCP_STATELESS_USES_DHCP6, l_status));
           l_status = NCM_STATUS_FAILURE;
#endif
           l_is_stateless_uses_dhcp6 = false;
       }
       s_stateless_uses_dhcp6 = l_is_stateless_uses_dhcp6;
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_main_read_config_file(ncm_server_structure *ncm_server, SYSTEMUTIL_CTX_Context ctx)
{
    SYSTEM_STATUS l_return = NCM_STATUS_OK;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMCONFIG_HANDLE l_configHandle;
    uint32_t l_maxIfNameSize        = (uint32_t)IF_NAMESIZE;
    uint32_t l_dhcp_wait_time       = NCM_SERVER_DHCP_DEFAULT_TIMEOUT_MS;
    uint32_t l_pppd_wait_time       = (uint32_t)NCM_SERVER_PPPD_DEFAULT_TIMEOUT_MS;
    ncm_server_dhcp_default_conf_t l_dhcp_default_conf;
    uint32_t l_maxDhcpOptionValue   = NCM_SERVER_DHCP_MAX_LENGTH-1U;
    uint32_t l_xnet_thread_prio     = 5U;

    NCM_LOG_FN_ENTRY("ncm_server_main_read_config_file");

    /* Read the config file */
    l_status = SYSTEMCONFIG_OpenFile(NCM_COMPONENT_CONFIG_FILE_NAME,
                                   &l_configHandle);
    if (l_status == SYSTEMCONFIG_STATUS_OK)
    {
#ifdef CQ177024
        NCM_LOG_WARN(("NCM HAS BEEN COMPILED WITH THE DEFINE CQ177024."));
        NCM_LOG_WARN(("SO, THE ETHERNET CABLE IS SUPPOSED TO BE ALWAYS PLUGGED FOR NCM."));
        ncm_server->EthCableMinPeriod = SYSTEMITC_API_PEND_FOREVER;
        ncm_server->EthCablePeriod = SYSTEMITC_API_PEND_FOREVER;
#else /* CQ177024 */
        /*
         * Get the NCM Ethernet Cable Period:
         * that's to say, the time between 2 queries about the
         * Ethernet cable status.
         */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_BEHAVIOUR_SECTION_NAME,
                NCM_SERVER_ETH_CABLE_PERIOD,
                (uint32_t*)&(ncm_server->EthCablePeriod));
#ifdef NCM_DEBUG
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get Ethernet Cable Period of NCM."));
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER ETHERNET CABLE PERIOD: %lu.",
                    ncm_server->EthCablePeriod));
        }
#endif /* NCM_DEBUG */

        /*
         * Get the MIN NCM Ethernet Cable Period:
         * that's to say, if we have to query the ethernet drivers
         * in less than this min period, we don't wait.
         */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_BEHAVIOUR_SECTION_NAME,
                NCM_SERVER_MIN_ETH_CABLE_PERIOD,
                (uint32_t*)&(ncm_server->EthCableMinPeriod));
#ifdef NCM_DEBUG
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get the min Ethernet Cable Period of NCM."));
        }
        else
        {
            NCM_LOG_INFO(("NCM SERVER MIN ETHERNET CABLE PERIOD: %lu.",
                    ncm_server->EthCableMinPeriod));
        }
#endif /* NCM_DEBUG */
#endif /* CQ177024 */


        /* Get max time of DHCP wait */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_BEHAVIOUR_SECTION_NAME,
                NCM_SERVER_DHCP_WAIT_TIME,
                &l_dhcp_wait_time);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get DHCP wait time: %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_DHCP_WAIT_TIME, NCM_BEHAVIOUR_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            ncm_server->DHCPWait = NCM_SERVER_DHCP_DEFAULT_TIMEOUT_MS;
        }
        else
        {
            ncm_server->DHCPWait = (int32_t)l_dhcp_wait_time;
            if (ncm_server->DHCPWait < 0)
            {
                ncm_server->DHCPWait = SYSTEMITC_API_PEND_FOREVER;
            }

            NCM_LOG_INFO(("DHCP_WAIT_TIME: %d.",
                    ncm_server->DHCPWait));
        }

        /* Get max time of PPPD wait */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_BEHAVIOUR_SECTION_NAME,
                NCM_SERVER_PPPD_WAIT_TIME,
                &l_pppd_wait_time);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get PPPD wait time: %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_PPPD_WAIT_TIME, NCM_BEHAVIOUR_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            ncm_server->PPPDWait = NCM_SERVER_PPPD_DEFAULT_TIMEOUT_MS;
        }
        else
        {
            ncm_server->PPPDWait = (int32_t)l_pppd_wait_time;

            if (ncm_server->PPPDWait < 0)
            {
                ncm_server->PPPDWait = SYSTEMITC_API_PEND_FOREVER;
            }
            NCM_LOG_INFO(("PPPD_WAIT_TIME: %d.",
                    ncm_server->PPPDWait));
        }

        /*Default LAN interface from file if there is a problem with default route*/
        /* It is deprecated as now we shall use the interface attributes. */
        l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                       NCM_BEHAVIOUR_SECTION_NAME,
                       NCM_SERVER_DEFAULT_LAN_INTERFACE,
                       &l_maxIfNameSize,
                       s_configFileDefaultLANInterface);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get default LAN interface: %#lx.",
                               l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                    NCM_SERVER_DEFAULT_LAN_INTERFACE, NCM_BEHAVIOUR_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
        }
        else
        {
            NCM_LOG_INFO(("DEFAULT_LAN_INTERFACE: %s.",
                    s_configFileDefaultLANInterface));
        }

        /*
         * Shall NCM let retry DHCP case of failure during a apply?
         * That's to say, if the DHCP fails to get and set the
         * configuration, shall NCM stop applying the
         * configuration and return to its client the status or
         * shall it let DHCP retry until succeed.
         */
        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                NCM_DHCP_SECTION_NAME,
                NCM_SERVER_DHCP_RETRY,
                &(ncm_server->DHCPRetry));
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            /*
             * The section DHCP has been created after the boolean value
             * ncm_server->DHCPRetry. (Done in the WP1519)
             * So, the boolean has been moved to the new section.
             * To maintain the backware compatibility, the boolean is
             * first of all looked in the new section DHCP. Then, if missing
             * the varaible is looked at the BEHAVIOUR.
             *
             */
            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                    NCM_BEHAVIOUR_SECTION_NAME,
                    NCM_SERVER_DHCP_RETRY,
                    &(ncm_server->DHCPRetry));
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_INFO(("Failed to get the NCM behavior "
                            "if an DHCP error occurs during an apply."));
            }
        }
        if (ncm_server->DHCPRetry)
        {
           NCM_LOG_INFO(("If the DHCP fails during an apply, "
                       "the apply succeeds and NCM let's DHCP try again."));
        }
        else
        {
           NCM_LOG_INFO(("If the DHCP fails during an apply, the apply fails."));
        }

#ifdef FUSION_HOME_NETWORK_SUPPORTED
        /* UPNP IGD Client Enabled flag. */
        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                       NCM_BEHAVIOUR_SECTION_NAME,
                       NCM_SERVER_IS_UPNP_IGD_CLIENT_ENABLED,
                       &S_NCM_SERVER_IsUpnpIgdClientEnabled);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get UPNP IGD Client Enabled flag: %#lx.", l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                    NCM_SERVER_IS_UPNP_IGD_CLIENT_ENABLED, NCM_BEHAVIOUR_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
        }
#endif /* FUSION_HOME_NETWORK_SUPPORTED */
        NCM_LOG_INFO(("The UPNP IGD Client is %s.", ncm_common_enabled_to_str(S_NCM_SERVER_IsUpnpIgdClientEnabled)));

        /* prepare the parameter to set the default configuration of DHCP */
        memset(&l_dhcp_default_conf, 0, sizeof(l_dhcp_default_conf));

        /* Try to know if the DHCP option client identifier is to send. */
        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                NCM_DHCP_SECTION_NAME,
                NCM_SERVER_DHCP_IS_CLIENT_ID_SENT,
                &l_dhcp_default_conf.dhcp_send_client_id);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to know if the DHCP client identifier option shall be sent: %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_DHCP_IS_CLIENT_ID_SENT, NCM_DHCP_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_dhcp_default_conf.dhcp_send_client_id = false;
        }
        /* Display the default behaviour */
        if (!l_dhcp_default_conf.dhcp_send_client_id)
        {
            NCM_LOG_INFO(("The DHCP won't send the client identifier option."));
        }
        else
        {
            NCM_LOG_INFO(("The DHCP will send the client identifier option."));
            /* Get the value of the DHCP client identifier */
            l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                    NCM_DHCP_SECTION_NAME,
                    NCM_SERVER_DHCP_CLIENT_ID_VALUE,
                    &l_maxDhcpOptionValue, l_dhcp_default_conf.dhcp_client_id_value);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                memset(l_dhcp_default_conf.dhcp_client_id_value,
                        0,
                        sizeof(l_dhcp_default_conf.dhcp_client_id_value));
                NCM_LOG_INFO(("The DHCP Client identifier will be automatically computed from the hardware address."));
            }
            else
            {
                NCM_LOG_INFO(("NCM DHCP CLIENT IDENTIFIER: \"%s\".",
                        l_dhcp_default_conf.dhcp_client_id_value));
            }
        }
        /* else no need to get the value of an option which won't be sent */


        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                NCM_DHCP_SECTION_NAME,
                NCM_SERVER_DHCP_IS_VENDOR_ID_SENT,
                &l_dhcp_default_conf.dhcp_send_vendor_id);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to know if the DHCP vendor identifier option shall be sent: %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_DHCP_IS_VENDOR_ID_SENT, NCM_DHCP_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_dhcp_default_conf.dhcp_send_vendor_id = false;
        }
        if (!l_dhcp_default_conf.dhcp_send_vendor_id)
        {
            NCM_LOG_INFO(("The DHCP won't send the client vendor identifier option."));
        }
        else
        {
            NCM_LOG_INFO(("The DHCP will send the client vendor identifier option."));
            /* Get the value of the DHCP client vendor identifier */
            l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                    NCM_DHCP_SECTION_NAME,
                    NCM_SERVER_DHCP_VENDOR_ID_VALUE,
                    &l_maxDhcpOptionValue, l_dhcp_default_conf.dhcp_vendor_id_value);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get the DHCP client vendor identifier."));
                NCM_LOG_ERROR(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                            NCM_SERVER_DHCP_VENDOR_ID_VALUE, NCM_DHCP_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
                memset(l_dhcp_default_conf.dhcp_vendor_id_value,
                        0,
                        sizeof(l_dhcp_default_conf.dhcp_vendor_id_value));
                NCM_LOG_ERROR(("The DHCP Client vendor identifier can not automatically compute."));
                l_return = NCM_STATUS_FAILURE;
            }
            else
            {
                NCM_LOG_INFO(("NCM DHCP CLIENT VENDOR IDENTIFIER: \"%s\".",
                        l_dhcp_default_conf.dhcp_vendor_id_value));
            }
        }

        /* Get if DHCP shall request for the encapsuled vendor id. */
        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                NCM_DHCP_SECTION_NAME,
                NCM_SERVER_DHCP_IS_VENDOR_ID_REQUIRED,
                &l_dhcp_default_conf.dhcp_required_encapsulated_vendor_id);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to know is the DHCP encapsulated vendor option is required: %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_DHCP_IS_VENDOR_ID_REQUIRED, NCM_DHCP_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
            l_dhcp_default_conf.dhcp_required_encapsulated_vendor_id = false;
        }
        if (l_dhcp_default_conf.dhcp_required_encapsulated_vendor_id)
        {
            NCM_LOG_INFO(("The DHCP will request the encapsulated vendor identifier option from the server."));
        }
        else
        {
            NCM_LOG_INFO(("The DHCP won't request the encapsulated vendor identifier option from the server."));
        }

        /* Get NETWORK_HELPER thread priority */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_THREAD_SECTION_NAME,
                NCM_SERVER_XNET_THREAD_PRIO,
                &l_xnet_thread_prio);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get NETWORK_HELPER thread priority : %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_XNET_THREAD_PRIO, NCM_THREAD_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
        }
        else
        {
            NCM_LOG_INFO(("The NETWORK_HELPER thread priority is: %u.",
                    l_xnet_thread_prio));
        }


        l_status = ncm_server_xnet_main_init(
                    l_xnet_thread_prio,
                    s_my_thr.main_ctx);
        if (SYSTEM_STATUS_IS_OK(l_status))
        {

            NCM_LOG_INFO(("NETWORK_HELPER has been initialized with thread priority: %i.", l_xnet_thread_prio));
        }
        else
        {
            NCM_LOG_ERROR(("Initialization of NETWORK_HELPER failed."));
            l_return = NCM_STATUS_FAILURE;
            goto Error;
        }

#ifdef MOCA_SUPPORTED
        l_status = ncm_server_xmoca_main_init(s_my_thr.main_ctx);
        if (SYSTEM_STATUS_IS_OK(l_status))
        {

            NCM_LOG_INFO(("MoCA initialized."));
        }
        else
        {
            NCM_LOG_ERROR(("Initialization of MoCA failed: %#x.", l_status));
        }
#endif

#ifdef WIFI_SUPPORTED
        /* Get WIFI_HELPER thread priority */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_THREAD_SECTION_NAME,
                NCM_SERVER_XWIFI_THREAD_PRIO,
                &S_NCM_SERVER_XWIFI_thread_priority);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get WIFI_HELPER thread priority : %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                    NCM_SERVER_XWIFI_THREAD_PRIO, NCM_THREAD_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
        }
        else
        {
            NCM_LOG_INFO(("The WIFI_HELPER thread priority is: %d.",
                    S_NCM_SERVER_XWIFI_thread_priority));
        }

        l_status = ncm_server_xwifi_main_init(
                S_NCM_SERVER_XWIFI_thread_priority);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to initialize the Wifi helper: %#lx.",
                    l_status));
            goto Error;
        }

        NCM_LOG_INFO(("The Wifi helper has been initialized."));
#endif  /* WIFI_SUPPORTED */

#ifdef NCM_NGI_HELPER
        /* Get NGI_HELPER thread priority */
        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                NCM_THREAD_SECTION_NAME,
                NCM_SERVER_NGI_THREAD_PRIO,
                &S_NCM_SERVER_NGI_thread_priority);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_INFO(("Failed to get NGI thread priority : %#lx.",
                        l_status));
            NCM_LOG_INFO(("The key \"%s\" in the session \"%s\" is missing in the configuration file \"%s\".",
                        NCM_SERVER_NGI_THREAD_PRIO, NCM_THREAD_SECTION_NAME, NCM_COMPONENT_CONFIG_FILE_NAME));
        }
        else
        {
            NCM_LOG_INFO(("The NGI thread priority is: %d.",
                    S_NCM_SERVER_NGI_thread_priority));
        }
#endif /* NCM_NGI_HELPER */

        /* Get the filtered option values. */
        l_status = ncm_server_main_read_config_file_filtered_opt(
                l_configHandle,
                &l_dhcp_default_conf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to parse the DHCP filtered options in NCM config file %s: %#x.",
                        NCM_COMPONENT_CONFIG_FILE_NAME, l_status));
        }

#if 0 /* Now done separately, after the interface list creation. */
        /* Get the interface attributes. */
        l_status = ncm_server_main_read_config_file_interface_attributes(
                l_configHandle, ncm_server, ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to parse the interface attributes in NCM config file %s: %#x.",
                        NCM_COMPONENT_CONFIG_FILE_NAME, l_status));
        }
#endif

        /* So, set the default DCP options */
        ncm_server_dhcp_set_default_dhcp_option(&l_dhcp_default_conf);

Error:
        /* Close the file NCM_COMPONENT_CONFIG_FILE_NAME */
        l_status = SYSTEMCONFIG_CloseFile(l_configHandle);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to close NCM config file %s.",
                        NCM_COMPONENT_CONFIG_FILE_NAME));
            l_return = NCM_STATUS_FAILURE;
        }
    }
    else
    {
        NCM_LOG_FATAL(("Failed to open NCM config file %s.",
                    NCM_COMPONENT_CONFIG_FILE_NAME));
        l_return = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}


static SYSTEM_STATUS ncm_server_init(void)
{
    SYSTEM_STATUS l_return = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_server_init");

    /* Init SYSTEMUTIL_TBX_Init lib. */
    l_return = SYSTEMUTIL_TBX_Init();
    if (!SYSTEM_STATUS_IS_OK(l_return)) {
        NCM_LOG_ERROR(("Failed to init SYSTEMUTIL_TBX_Init: %#lx.",
                    l_return));
        l_return = NCM_STATUS_FAILURE;
        goto Error;
    }
    /* Init SYSTEMUTIL_TBX_NET lib. */
    l_return = SYSTEMUTIL_TBX_NET_Init();
    if (!SYSTEM_STATUS_IS_OK(l_return)) {
        NCM_LOG_ERROR(("Failed to init SYSTEMUTIL_TBX_NET: %#lx.",
                    l_return));
        l_return = NCM_STATUS_FAILURE;
        goto Error;
    }

    S_NCM_SERVER = (ncm_server_structure *)NCM_SERVER_ALLOC(sizeof(*S_NCM_SERVER));
    if (S_NCM_SERVER == NULL)
    {
        NCM_LOG_FATAL(("Can't alloc enough memory for the S_NCM_SERVER main context."));
        l_return = NCM_STATUS_NO_MEMORY;
        goto Error;
    }

#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_INFO(("Allocated NCM server (sizeof(ncm_server_structure)=%u) at address %#x.",
            sizeof(ncm_server_structure),
            S_NCM_SERVER));
#endif

    memset(S_NCM_SERVER, 0, sizeof(*S_NCM_SERVER));

    S_NCM_SERVER->NCMIsActive = false;

    l_return = SYSTEMUTIL_DLIST_Create(
                        &(S_NCM_SERVER->OpenedConfList),
                        s_my_thr.main_ctx,
                        SYSTEMUTIL_DLIST_COUNT_T_MAX);
    if (!SYSTEM_STATUS_IS_OK(l_return))
    {
        NCM_LOG_ERROR(("Failed to create the list of opened conf: %#x.", l_return));
        S_NCM_SERVER->OpenedConfList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        l_return = NCM_STATUS_FAILURE;
        goto Error;
    }
    l_return = SYSTEMUTIL_DLIST_Create(
                    &(S_NCM_SERVER->EventSubcriptionList),
                    s_my_thr.main_ctx,
                    SYSTEMUTIL_DLIST_COUNT_T_MAX);
    if (!SYSTEM_STATUS_IS_OK(l_return))
    {
        NCM_LOG_ERROR(("Failed to create the list of events subscriptions: %#x.", l_return));
        S_NCM_SERVER->EventSubcriptionList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
        l_return = NCM_STATUS_FAILURE;
        goto Error;
    }

    S_NCM_SERVER->CurrentInterfaceStatusList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    S_NCM_SERVER->routeStatusList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    S_NCM_SERVER->ApplyThr = NULL;
    S_NCM_SERVER->CurrentConf = NULL;
    S_NCM_SERVER->TemplateNewConf = NULL;


    /* Read the config file without the interfaces informations. */
    l_return = ncm_server_main_read_config_file(S_NCM_SERVER, s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_return))
    {
        NCM_LOG_ERROR(("Failed to read the second part of the NCM_SERVER configuration: %#x",
                    l_return));
    }

    /* Create the interface list from the kernel. */
    l_return = ncm_server_interface_list_create_from_kernel(
            &S_NCM_SERVER->CurrentInterfaceStatusList,
            NCM_COMPONENT_CONFIG_FILE_NAME,
            s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_return))
    {
        NCM_LOG_ERROR(("Failed to create the interface list from kernel: %#x.",
                    l_return));
    }


    /* Read the config file interfaces part: this might add to the list
     * some interfaces present in the file but not in kernel.
     */
    l_return = ncm_config_file_read_interfaces(
            NCM_COMPONENT_CONFIG_FILE_NAME,
            &S_NCM_SERVER->CurrentInterfaceStatusList,
            s_configFileDefaultLANInterface,
            s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_return))
    {
        NCM_LOG_ERROR(("Failed to parse the interface attributes in NCM config file %s: %#x.",
                    NCM_COMPONENT_CONFIG_FILE_NAME, l_return));
    }

Error:
    if (!SYSTEM_STATUS_IS_OK(l_return))
    {
        if (S_NCM_SERVER != NULL)
        {
            if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == S_NCM_SERVER->OpenedConfList)
            {
                (void)SYSTEMUTIL_DLIST_Destroy(S_NCM_SERVER->OpenedConfList);
            }
            if (SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == S_NCM_SERVER->EventSubcriptionList)
            {
                (void)SYSTEMUTIL_DLIST_Destroy(S_NCM_SERVER->EventSubcriptionList);
            }
            NCM_SERVER_FREE(S_NCM_SERVER);
            S_NCM_SERVER = NULL;
        }
    }
    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}

static SYSTEM_STATUS ncm_server_term(void)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK, l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_term");

    if (S_NCM_SERVER == NULL)
    {
        NCM_LOG_INFO(("S_NCM_SERVER has already been freed?!?"));
    }
    else
    {
        /* Browse the list of opened conf to free them */
        l_status = ncm_server_event_free_list(
                            &S_NCM_SERVER->EventSubcriptionList);
        if (l_status != NCM_STATUS_OK)
        {
            l_ret = NCM_STATUS_FAILURE;
            NCM_LOG_ERROR(("Fail to free and destroy "
                     "the subscribed event list: %#x .",
                     l_status));
        }
        else
        {
            NCM_LOG_INFO(("The subscribed event list "
                     "has been destroyed."));
        }
        /*
         * We suppose that no apply is in progress.
         */
        /*
         * First of all, to avoid to free twice the current conf,
         * we lock the current conf by changing its name.
         */
        NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        if (S_NCM_SERVER->CurrentConf != NULL)
        {
            S_NCM_SERVER->CurrentConf->ConfName = NCM_CONFIG_UNDEF;
        }
        NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

        /* Browse the list of opened conf to free them */
        l_status = ncm_server_util_free_and_destroy_list(
                            &(S_NCM_SERVER->OpenedConfList),
                            NULL,
                            NCM_SERVER_SYSTEMUTIL_FreeConfList);

        if (l_status != NCM_STATUS_OK)
        {
            l_ret = NCM_STATUS_FAILURE;
            NCM_LOG_ERROR(("Fail to free and destroy "
                     "the opended conf list: %#x .",
                     l_status));
        }
        else
        {
            NCM_LOG_INFO(("The opended conf list "
                     "has been destroyed."));
        }
        /* Then, free the current conf */
        /* We suppose that no apply is in progress. */
        /* So, don't need to lock the CurrentConfMutex. */
        NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        if (S_NCM_SERVER->CurrentConf != NULL)
        {
            S_NCM_SERVER->CurrentConf->ConfName = NCM_CONFIG_CURRENT;
        }
        l_status = NCM_SERVER_FreeConf(S_NCM_SERVER->CurrentConf);
        if (l_status == NCM_STATUS_OK)
        {
            S_NCM_SERVER->CurrentConf = NULL;
            NCM_LOG_INFO(("The current conf "
                 "has been destroyed."));
        }
        else
        {
            l_ret = NCM_STATUS_FAILURE;
            NCM_LOG_ERROR(("Failed to destroyed the current conf."));
        }
        NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        /* Then, free the new conf */
        S_NCM_SERVER->TemplateNewConf->ConfName = NCM_CONFIG_NEW;
        l_status = NCM_SERVER_FreeConf(S_NCM_SERVER->TemplateNewConf);
        if (l_status == NCM_STATUS_OK)
        {
            S_NCM_SERVER->TemplateNewConf = NULL;
            NCM_LOG_INFO(("The new conf "
                 "has been destroyed."));
            NCM_LOG_INFO(("The template interface list "
                     "has been destroyed."));
        }
        else
        {
            l_ret = NCM_STATUS_FAILURE;
            NCM_LOG_ERROR(("Failed to destroyed the new conf."));
        }
        l_ret = ncm_server_interface_status_free_list(
                        &(S_NCM_SERVER->CurrentInterfaceStatusList));
        if (l_ret == NCM_STATUS_OK)
        {
            /* Free the route status list. */
            l_ret = ncm_server_route_free_list(&(S_NCM_SERVER->routeStatusList));
            if (!SYSTEM_STATUS_IS_OK(l_ret)) {
                NCM_LOG_ERROR(("Failed to free route status list: %#x.",
                        l_ret));
            }

            l_ret = ncm_server_xnet_main_term();
            if (!SYSTEM_STATUS_IS_OK(l_ret)) {
                NCM_LOG_ERROR(("Failure when terminating the network helper: %#x.",
                        l_ret));
            }
            else
            {
                ncm_server_structure *l_ncm_server = S_NCM_SERVER;
                NCM_LOG_INFO(("The current interface status list "
                     "has been destroyed."));
                S_NCM_SERVER = NULL;
                memset(l_ncm_server, 0, sizeof(*l_ncm_server));
                NCM_SERVER_FREE(l_ncm_server);
                l_ncm_server = NULL;
            }
        }
        else
        {
            NCM_LOG_ERROR(("Failed to destroyed the current "
                        "interface status list conf: %#x.", l_ret));
        }
#ifdef MOCA_SUPPORTED
        l_status = ncm_server_xmoca_main_term();
        if (SYSTEM_STATUS_IS_OK(l_status))
        {

            NCM_LOG_INFO(("MoCA terminated"));
        }
        else
        {
            NCM_LOG_ERROR(("Termination of MoCA failed: %#x.", l_status));
        }
#endif

    }

    /* Terminate SYSTEMUTIL_TBX_NET lib. */
    l_status = SYSTEMUTIL_TBX_NET_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL_TBX_NET: %#lx.",
                    l_status));
        l_ret = NCM_STATUS_FAILURE;
    }

    /* Terminate SYSTEMUTIL_TBX lib. */
    l_status = SYSTEMUTIL_TBX_Term();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL_TBX: %#lx.",
                    l_status));
        l_ret = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/* static */ void ncm_server_main_run_level_request(
        NcmRunLevelRequest newstate,
        uint32_t handle)
{
    bool l_test = false;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_main_run_level_request");

    switch (newstate)
    {
        case NcmRunLevelRequestUndef:
        {
            /* Shall not happen! */
            NCM_LOG_ERROR(("Request to change to Run Level Undef."));
            l_status = NCM_STATUS_INVALID_PARAMETER;
            break;
        }
        case NcmRunLevelRequestInitialise:
        {
            NCM_LOG_INFO(("Request to change to Run Level Init."));

            /* Initialize the event module.*/
            l_status = ncm_server_event_module_init(s_my_thr.ipc);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to initialize the event module: %#x", l_status));
                goto Error;
            }

            /* Initialize the PM manager.*/
            l_status = ncm_server_portmapping_mng_init();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to initialize the Port Mapping manager: %#x", l_status));
                goto Error;
            }

            /* Initialize the time manager module.*/
            l_status = ncm_server_time_mng_init();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to initialize the time manager module."));
                goto Error;
            }

            /* Create the current network configuration... */
            /* Don't need to lock the current mutex at this step */
            l_status = NCM_SERVER_GetCurrentConf(
                    s_my_thr.main_ctx,
                    &(S_NCM_SERVER->CurrentInterfaceStatusList),
                    &(S_NCM_SERVER->CurrentConf));
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to create the current network configuration: %#lx.", l_status));
                goto Error;
            }

            NCM_LOG_INFO(("The current network configuration have been created."));

            l_status = ncm_network_config_alloc_and_copy(
                    s_my_thr.main_ctx,
                    S_NCM_SERVER->CurrentConf,
                    &S_NCM_SERVER->TemplateNewConf);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to create the template of the new network configuration: %#lx.", l_status));
                goto Error;
            }

            S_NCM_SERVER->TemplateNewConf->ConfName = NCM_CONFIG_NEW;
            NCM_LOG_INFO(("The template of the new network configuration have been created."));

#ifdef NCM_NGI_HELPER
            l_status = ncm_server_ngi_init(S_NCM_SERVER_NGI_thread_priority);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to initialize the NGI helpers: %#lx.", l_status));
                goto Error;
            }

            NCM_LOG_INFO(("The NGI helpers have been initialized."));
#endif /* NCM_NGI_HELPER */

#ifdef FUSION_HOME_NETWORK_SUPPORTED
            if (S_NCM_SERVER_IsUpnpIgdClientEnabled)
            {
                l_status = ncm_server_igd_client_init(s_my_thr.main_ctx);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to initialize the igd client: %#lx.", l_status));
                    goto Error;
                }
                NCM_LOG_INFO(("The IGD Client has been initialized."));
            }
#endif /* FUSION_HOME_NETWORK_SUPPORTED */

            l_status = DHCP_Evo_Init();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to initialize the DHCP: %#lx.", l_status));
                goto Error;
            }
            else
            {
                l_status = NCM_STATUS_OK;
                NCM_LOG_INFO(("DHCP has been initialized."));
            }

            break;
        }
        case NcmRunLevelRequestPrepare:
        {
            NCM_LOG_INFO(("Request to change to Run Level Prepare."));
            l_status = NCM_STATUS_OK;
            break;
        }
        case NcmRunLevelRequestStandby:
#ifndef NO_WP_560_PVR_RUN_LEVEL
        case NcmRunLevelRequestPVR:
#endif /* NO_WP_560_PVR_RUN_LEVEL  */
        case NcmRunLevelRequestActive:
        {
            /* l_status = NCM_STATUS_OK; */
            if (newstate == NcmRunLevelRequestStandby)
            {
                NCM_LOG_INFO(("Request to change to Run Level StandBy."));
            }
#ifndef NO_WP_560_PVR_RUN_LEVEL
            else if (newstate == NcmRunLevelRequestPVR)
            {
                NCM_LOG_INFO(("Request to change to Run Level PVR."));
            }
#endif /* NO_WP_560_PVR_RUN_LEVEL  */
            else
            {
                NCM_LOG_INFO(("Request to change to Run Level Active."));
            }
            if (S_NCM_SERVER->NCMIsActive == false)
            {
                NCM_Configuration_t l_ncm_conf_name/* = NCM_CONFIG_BOOT*/;
                S_NCM_SERVER->NCMIsActive = true;

                /* Reset the default Time configuration.*/
                l_status = ncm_server_time_mng_reset_default_config();
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to set the default time config in time manager module."));
                    l_status = NCM_STATUS_FAILURE;
                }

                l_ncm_conf_name = NCM_CONFIG_DEFAULT_FACTORY;
                /*
                 * Don't need to lock the current mutex
                 * as no apply is in progress
                 */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
                l_status = ncm_server_network_conf_open(
                        s_my_thr.main_ctx,
                        S_NCM_SERVER->OpenedConfList,
                        S_NCM_SERVER->CurrentConf,
                        S_NCM_SERVER->TemplateNewConf,
                        l_ncm_conf_name,
                        NCM_SERVER_IPC_HANDLE,
                        NCM_SERVER_SESSION_ID);
                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                if (SYSTEM_STATUS_IS_OK(l_status))
                {
                    ncm_itc_msg_t   *l_apply_msg =
                        NCM_SERVER_ALLOC(sizeof(*l_apply_msg));
                    ncm_itc_msg_ipc_mrcv_t *l_apply_ipc_mrcv =
                        NCM_SERVER_ALLOC(sizeof(*l_apply_ipc_mrcv));
                    if ((l_apply_msg == NULL) ||
                        (l_apply_ipc_mrcv == NULL))
                    {
                        NCM_LOG_ERROR(("ncm_itc_msg_ipc_mrcv_t or ncm_itc_msg_t"
                                       " malloc pb"));
                        l_status = NCM_STATUS_FAILURE;
                    }
                    else
                    {
                        l_apply_msg->type = ITC_IPC_MSG_RECEIVED;
                        l_apply_msg->data.msg_ipc = l_apply_ipc_mrcv;
                        l_apply_ipc_mrcv->conn = NCM_SERVER_IPC_HANDLE;
                        l_apply_ipc_mrcv->session_id = NCM_SERVER_SESSION_ID;
                        l_apply_ipc_mrcv->msg.type = APPLY_CONF;
                        l_status = ncm_server_main_send( &s_my_thr, l_apply_msg );
                        NCM_SERVER_FREE(l_apply_msg);
                        l_apply_msg = NULL;
                        /* l_apply_ipc_mrcv has been freed by the main thread */
                    }
                }

                if (!SYSTEM_STATUS_IS_OK(l_status) &&
                    (l_status != NCM_STATUS_NO_CONFIG))
                {
                    NCM_LOG_ERROR(("Failed to read or to apply the NCM configuration %s.",
                        NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_ncm_conf_name)));
                    S_NCM_SERVER->NCMIsActive = false;
                }
                else
                {
                    l_status = NCM_STATUS_OK;
                }
            }
            break;
        }
        case NcmRunLevelRequestShutdown:
        {
            ncm_server_scheduler_alarm_id l_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;

            NCM_LOG_INFO(("Request to change to Run Level Shutdown."));

            l_status = ncm_server_ppp_term();
            if (!SYSTEM_STATUS_IS_OK(l_status) &&
                (l_status != NCM_STATUS_UNSUPPORTED_PROTOCOL))
            {
                NCM_LOG_ERROR(("Termination of PPP failed."));
                l_status = NCM_STATUS_FAILURE;
            }

#ifdef FUSION_HOME_NETWORK_SUPPORTED

            if (S_NCM_SERVER_IsUpnpIgdClientEnabled)
            {
                l_status = ncm_server_igd_client_term();
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Fail to terminate the IGD Client: %#lx.", l_status));
                }
                else {
                    NCM_LOG_INFO(("IGD Client has been terminated."));
                }
            }
#endif /* FUSION_HOME_NETWORK_SUPPORTED */

#ifdef NCM_NGI_HELPER
            l_status = ncm_server_ngi_term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Fail to terminate the NGI helpers: %#lx.", l_status));
            }
            else {
                NCM_LOG_INFO(("NGI helpers have been terminated."));
            }
#endif /* NCM_NGI_HELPER */

#ifdef WIFI_SUPPORTED
            l_status = ncm_server_xwifi_main_term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
               NCM_LOG_ERROR(("Failed to terminate the Wifi helper: %#lx.",
                       l_status));
            }
            else
            {
                NCM_LOG_INFO(("The Wifi helper has been terminated."));
            }
#endif /* WIFI_SUPPORTED */

#if 0 /* The CI tests fail because the default route is lost. */
            NCM_LOG_INFO(("Release all possible running DHCP..."));
            l_status = ncm_server_dhcp_release_all();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to release all running DHCP client: %#x", l_status));
            }
#endif

            NCM_LOG_INFO(("Terminating and unregistering DHCP..."));
            ncm_server_dhcp_unregister();

            NCM_LOG_INFO(("Unregister PPP..."));
            ncm_server_ppp_unregister();

#ifndef CQ177024
            l_alarm_id = s_my_thr.eth_alarm_id;
            if (NCM_SERVER_SCHEDULER_INVALID_ALARM_ID != l_alarm_id)
            {
                NCM_LOG_INFO(("Deleting the repeating alarm about the Ethernet ..."));
                l_status = ncm_server_scheduler_del_alarm(
                                        ncm_server_main_get_sched(&s_my_thr),
                                        l_alarm_id);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to delete repeating alarm about the Ethernet: %#x.",
                            l_status));
                }
            }
            s_my_thr.eth_alarm_id = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;
#endif /* !CQ177024 */

            /* Terminate the PM manager.*/
            l_status = ncm_server_portmapping_mng_term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to terminate the Port Mapping manager."));
            }
            else
            {
                NCM_LOG_INFO(("Port Mapping manager has been terminated."));
            }

            /* Terminate the time manager module.*/
            l_status = ncm_server_time_mng_term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to terminate the Time manager."));
            }
            else
            {
                NCM_LOG_INFO(("Time manager has been terminated."));
            }

            /* Terminate the event module.*/
            l_status = ncm_server_event_module_term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to initialize the event module."));
            }
            else
            {
                NCM_LOG_INFO(("Event module has been terminated."));
            }

            NCM_LOG_INFO(("Stopping the NCM_SERVER_MAIN scheduler..."));
            l_status = ncm_server_scheduler_stop(ncm_server_main_get_sched(&s_my_thr));
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to stop the NCM_SERVER_MAIN scheduler: %#x",
                            l_status));
            }

            NCM_LOG_INFO(("Terminate the NCM_SERVER_MAIN server..."));
            l_status = ncm_server_term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Fail to free and destroy the S_NCM_SERVER main structure: %#lx.",
                            l_status));
            }
            else
            {
                NCM_LOG_INFO(("S_NCM_SERVER main structure have been freed and destroyed."));
            }

            NCM_LOG_INFO(("Terminate DHCP..."));
            l_status = DHCP_Evo_Term();
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Fail to terminate DHCP: %#lx.", l_status));
            }
            else
            {
                NCM_LOG_INFO(("DHCP is terminated"));
            }

            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Request to change to unknown Run Level."));
            /* Shall not happen! */
            l_status = NCM_STATUS_INVALID_PARAMETER;
            /* break; */
        }
    }

Error:
    l_test = (l_status == NCM_STATUS_OK);
    
    l_status = ncm_update_run_level(handle, l_test);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to notify the run level :%#lx.",
                    l_status));
    }
    NCM_LOG_RETURN(("<-| ncm_server_main_sysinit_run_level_request."));
    return;
}

/* Callback for DHCP */
void NCM_DHCP_CallBack(
        DHCP_Event_t *DHCPEvent,
        void *DHCPContext)
{
#ifdef NCM_DEBUG
    SYSTEM_STATUS               l_result = NCM_STATUS_OK;
#endif /* NCM_DEBUG */
    ncm_itc_msg_t               l_msg;
    bool                l_is_v6=false;
    NCM_DHCPFlags_t     l_dhcp_flags = *(NCM_DHCPFlags_t *)DHCPContext;
    uint8_t             l_changedParamNb;

    NCM_LOG_FN_ENTRY("NCM_DHCP_CallBack");

    NCM_LOG_INFO(("Interface name: \"%s\"", DHCPEvent->interfaceName));

    /* Prepare the message to send to the main thread of NCM. */
    memset(&l_msg, 0, sizeof(l_msg));
    l_msg.type = ITC_DHCP_CALLBACK;
    strncpy(l_msg.data.dhcp_callback.interface,
            DHCPEvent->interfaceName,
            sizeof(l_msg.data.dhcp_callback.interface));
    l_msg.data.dhcp_callback.dhcp_flags = l_dhcp_flags;
    if (DHCP_EVENT_ERROR == DHCPEvent->eventType)
    {
        l_msg.data.dhcp_callback.rtn_status = DHCPEvent->data.errorStatus;
    }
    else
    {
        l_msg.data.dhcp_callback.rtn_status = DHCP_STATUS_OK;;
    }
    /* Compute the DHCP family and fill it in the message. */
    if(AF_INET == DHCPEvent->family)
    {
        l_is_v6 = false;
        NCM_LOG_INFO(("NCM_DHCP_CallBack for IPv4"));
    }
    else if(AF_INET6 == DHCPEvent->family)
    {
        l_is_v6 = true;
        NCM_LOG_INFO(("NCM_DHCP_CallBack for IPv6"));
    }
    else
    {
        NCM_LOG_WARN(("Invalid IP family: %u.",DHCPEvent->family));
    }

    l_msg.data.dhcp_callback.is_v6 = l_is_v6;
    NCM_LOG_INFO(("DHCPEvent->eventType: %u.", DHCPEvent->eventType));

    switch (DHCPEvent->eventType)
    {
        case DHCP_EVENT_BOUND:
        {
            uint32_t l_i = 0U;
#if 0
#ifndef DIAG_RELEASE
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            if ( (S_NCM_SERVER != NULL) &&
                (((S_NCM_SERVER->CurrentConf == NULL) && ((l_dhcp_flags & NCM_DHCP_GATEWAY) != 0U)) ||
                ((S_NCM_SERVER->CurrentConf != NULL) && ((S_NCM_SERVER->CurrentConf->StateFlags & NCM_SERVER_DEFAULT_ROUTE_MASK) != 0U))))
            {
                /* Enable IP in DIAG */
                DIAG_SVR_NOTIFY_IP_ENABLED();
            }
            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
#endif /* !DIAG_RELEASE */
#endif
            l_msg.data.dhcp_callback.rtn_status = DHCP_STATUS_OK;
            l_msg.data.dhcp_callback.dhcp_changes = 0U;
            if(false == l_is_v6)
            {
                l_changedParamNb= DHCPEvent->data.leasev4.changedParamNb;
            }
            else
            {
                l_changedParamNb= DHCPEvent->data.leasev6.changedParamNb;
            }


            for(l_i = 0U;
                l_i < l_changedParamNb;
                l_i++)
            {
                if(false == l_is_v6)
                {
                    switch (DHCPEvent->data.leasev4.changedParam[l_i])
                    {
                        case DHCPOPT_DHCP_REQUESTED_ADDRESS:
                        {
                            l_msg.data.dhcp_callback.dhcp_changes |=
                                    (uint32_t)NCM_DHCP_CHANGE_ADDRESS;
                            break;
                        }
                        case DHCPOPT_SUBNET_MASK:
                        {
                            l_msg.data.dhcp_callback.dhcp_changes |=
                                    (uint32_t)NCM_DHCP_CHANGE_ADDRESS;
                            break;
                        }
                        case DHCPOPT_ROUTER:
                        {
                            l_msg.data.dhcp_callback.dhcp_changes |=
                                    (uint32_t)NCM_DHCP_CHANGE_ROUTE;
                            break;
                        }
                        case DHCPOPT_DOMAIN_NAME_SERVER:
                        {
                            l_msg.data.dhcp_callback.dhcp_changes |=
                                    (uint32_t)NCM_DHCP_CHANGE_DNS;
                            break;
                        }
                        default:
                        {
                            NCM_LOG_INFO(("Ignored changed parameter:  %u.", DHCPEvent->data.leasev4.changedParam[l_i]));
                            break;
                        }
                    }
                }
                else
                {
                    switch (DHCPEvent->data.leasev6.changedParam[l_i])
                    {
                        case DHCPOPT6_IAADDR:
                        {
                            l_msg.data.dhcp_callback.dhcp_changes |=
                                    (uint32_t)NCM_DHCP_CHANGE_ADDRESS;
                            break;
                        }
                        case DHCPOPT6_NAME_SERVERS:
                        {
                            l_msg.data.dhcp_callback.dhcp_changes |=
                                    (uint32_t)NCM_DHCP_CHANGE_DNS;
                            break;
                        }
                        default:
                        {
                            NCM_LOG_WARN(("Ignored changed parameter:  %u.", DHCPEvent->data.leasev6.changedParam[l_i]));
                            break;
                        }
                    }
                }
                NCM_LOG_INFO(("NCM dhcp_changes: %#x", l_msg.data.dhcp_callback.dhcp_changes));
            }
            break;
        }
        case DHCP_EVENT_ERROR:
        {
#ifndef DIAG_RELEASE
#if 0
            NCM_LOG_DIAG_SVR_NOTIFY_IP_DISABLED();

#ifndef NCM_NO_DIAG_NOTIFY_IP_DISABLED
            /* Disable IP in DIAG */
            DIAG_SVR_NOTIFY_IP_DISABLED();
#endif /* ! NCM_NO_DIAG_NOTIFY_IP_DISABLED */
#endif
            NCM_LOG_ERROR(("DHCP fails on the interface %s "
                        "and returns the following error:",
                        DHCPEvent->interfaceName));
            switch (DHCPEvent->data.errorStatus)
            {
                case DHCP_STATUS_ERR_SERVER_TIMEOUT:
                {
                    NCM_LOG_ERROR(("Server Timeout."));
                    break;
                }
                case DHCP_STATUS_ERR_INVALID_PARAMETER:
                {
                    NCM_LOG_ERROR(("Invalid Parameter."));
                    break;
                }
                case DHCP_STATUS_ERR_NO_MEMORY:
                {
                    NCM_LOG_ERROR(("Not enough memory."));
                    break;
                }
                case DHCP_STATUS_ERR_INTERNAL:
                {
                    NCM_LOG_ERROR(("Internal error."));
                    break;
                }
                case DHCP_STATUS_ERR_RENEWAL_REFUSED:
                {
                    NCM_LOG_ERROR(("Renewal refused."));
                    break;
                }
                case DHCP_STATUS_ERR_UNKNOWN_OPTION:
                default:
                {
                    NCM_LOG_ERROR(("Unknown DHCP error: %#x.", DHCPEvent->data.errorStatus));
                    break;
                }
            }
#endif /* !DIAG_RELEASE */
            l_msg.data.dhcp_callback.dhcp_changes =
                (NCM_DHCP_CHANGE_ADDRESS|NCM_DHCP_CHANGE_ROUTE|NCM_DHCP_CHANGE_DNS);
            break;
        }
        default:
        {
            NCM_LOG_INFO(("Unknown DHCP event type: %u.",DHCPEvent->eventType));
            /* break; */
        }
    }

#ifdef NCM_DEBUG
    l_result =
#else /* NCM_DEBUG */
    (void)
#endif /* NCM_DEBUG */
        ncm_server_main_send(
                &s_my_thr,
                &l_msg);
#ifdef NCM_DEBUG
    if (!SYSTEM_STATUS_IS_OK(l_result))
    {
        NCM_LOG_ERROR(("Failed to send the message ITC_DHCP_CALLBACK: %#lx.",
                    l_result));
    }
#endif /* NCM_DEBUG */

    NCM_LOG_RETURN(("<-| NCM_DHCP_CallBack"));
    return;
}

/* Callback for PPP */
SYSTEM_STATUS NCM_PPP_CallBack(
        const PPPD_IfName interfaceName,
        SYSTEM_STATUS report,
        const void *userdata)
{
    SYSTEM_STATUS       l_ret = NCM_STATUS_OK;
    SYSTEM_STATUS       l_ncm_report = NCM_STATUS_OK;
    ncm_itc_msg_t       l_msg;

    NCM_LOG_FN_ENTRY("NCM_PPP_CallBack");

    switch (report)
    {
        case PPPD_STATUS_OK:
        {
            l_ncm_report = NCM_STATUS_OK;
            break;
        }
        case PPPD_STATUS_OPEN_ABORTED:
        {
            l_ncm_report = NCM_STATUS_OK;
            break;
        }
        case PPPD_STATUS_BUSY_TONE:
        {
            l_ncm_report = NCM_STATUS_PPP_BUSY_TONE;
            break;
        }
        case PPPD_STATUS_LINE_ERROR:
        {
            l_ncm_report = NCM_STATUS_PPP_LINE_ERROR;
            break;
        }
        case PPPD_STATUS_NO_DIAL_TONE:
        {
            l_ncm_report = NCM_STATUS_PPP_NO_DIAL_TONE;
            break;
        }
        case PPPD_STATUS_NO_ANSWER:
        {
            l_ncm_report = NCM_STATUS_PPP_NO_ANSWER;
            break;
        }
        case PPPD_STATUS_PHONE_HUNG_UP:
        {
            l_ncm_report = NCM_STATUS_PPP_PHONE_HUNG_UP;
            break;
        }
        case PPPD_STATUS_NO_CART_INSERTED:
        {
            l_ncm_report = NCM_STATUS_PPP_NO_CART_INSERTED;
            break;
        }
        case PPPD_STATUS_AUTHENTICATION_ERROR:
        {
            l_ncm_report = NCM_STATUS_PPP_AUTHENTICATION_ERROR;
            break;
        }
        case PPPD_STATUS_NCP_ERROR:
        {
            l_ncm_report = NCM_STATUS_PPP_NCP_ERROR;
            break;
        }
        case PPPD_STATUS_MODEM_UNINITIALIZED:
        {
            l_ncm_report = NCM_STATUS_PPP_MODEM_UNINITIALIZED;
            break;
        }
        case PPPD_STATUS_TTY_LOCKED:
        {
            l_ncm_report = NCM_STATUS_PPP_TTY_LOCKED;
            break;
        }
        case PPPD_STATUS_TIMEOUT:
        {
            l_ncm_report = NCM_STATUS_PPP_TIMEOUT;
            break;
        }
        default:
        {
            l_ncm_report = NCM_STATUS_FAILURE;
            /* break; */
        }
    }

    if (!SYSTEM_STATUS_IS_OK(l_ncm_report))
    {
        NCM_LOG_ERROR(("PPPD CallBack received with status %#lx",
                       l_ncm_report));
    }

    memset(&l_msg, 0, sizeof(l_msg));

    l_msg.type = ITC_PPPD_CALLBACK;
    sprintf(l_msg.data.pppd_callback.interface,
            interfaceName,
            sizeof(l_msg.data.pppd_callback.interface));
    l_msg.data.pppd_callback.rtn_status = l_ncm_report;

    l_ret = ncm_server_main_send(
                &s_my_thr,
                &l_msg);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to send the message ITC_PPPD_CALLBACK: %#lx.",
                    l_ret));
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

/* PPP callback for network configuration */
void NCM_PPP_NetConfCallBack(
        PPPD_ClientHandle handle,
        PPPD_NetworkConfiguration *xnet_configuration,
        uint32_t num_configuration,
        void *userContext)
{
    uint32_t            l_loop;
    ncm_itc_msg_t       l_msg;
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    ncm_itc_struct_ppp_netconf_callback_t *ppp_data = NULL;

    NCM_LOG_FN_ENTRY("NCM_PPP_NetConfCallBack");

    NCM_COMMON_UNUSED_PARAM( handle );
    NCM_COMMON_UNUSED_PARAM( xnet_configuration );
    NCM_COMMON_UNUSED_PARAM( num_configuration );
    NCM_COMMON_UNUSED_PARAM( userContext );

    /* Prepare ITC message */
    memset(&l_msg, 0, sizeof(l_msg));
    l_msg.type = ITC_PPP_NETCONF_CALLBACK;

    /* Allocate structure to store data sent by PPP */
    l_ret = ncm_server_alloc(
            &ppp_data,
            sizeof(ncm_itc_struct_ppp_netconf_callback_t),
            "ppp_data");
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to allocate structure for PPP data (%ub): %#x.", sizeof(ncm_itc_struct_ppp_netconf_callback_t), l_ret));
        goto Error;
    }
    l_msg.data.ppp_netconf_callback.ppp_data = ppp_data;

    /* Loop through the config options sent by PPP */
    for (l_loop = 0U; l_loop < num_configuration; l_loop ++)
    {
        switch (xnet_configuration[l_loop].option)
        {
            case PPPD_XNET_OPTION_SET_MTU:
            {
                PPPD_SET_MTU_PAYLOAD *mtu_payload = xnet_configuration[l_loop].payload.mtu_payload;
                NCM_LOG_INFO(("Interface %s: MTU %d",
                                   mtu_payload->ifName,
                                   mtu_payload->ifMTU));
                /* Add the flag set_mtu to notify the presence of MTU information in the ITC message. */
                ppp_data->ppp_changes |= NCM_PPP_CHANGE_MTU;
                /* Copy the MTU to set in the ITC message. */
                ppp_data->mtu = mtu_payload->ifMTU;
                /* Copy the interface name into the ITC message. */
                strncpy(ppp_data->interface_name, mtu_payload->ifName, IF_NAMESIZE);
                break;
            }

            case PPPD_XNET_OPTION_ADD_ADDRESS:
            case PPPD_XNET_OPTION_DELETE_ADDRESS:
            {
                PPPD_SET_ADDRESS_PAYLOAD *address_payload = xnet_configuration[l_loop].payload.set_address_payload;
                NCM_LOG_INFO(("Interface %s: received following the point-to-point address to %s:",
                                   address_payload->ifName,
                                   ((PPPD_XNET_OPTION_ADD_ADDRESS == xnet_configuration[l_loop].option) ? "add" : "delete")));
                /* Add the flag address_change to notify the presence of address informaiton in the ITC message. */
                ppp_data->ppp_changes |= NCM_PPP_CHANGE_ADDRESS;
                /* Copy the interface name into the ITC message. */
                strncpy(ppp_data->interface_name, address_payload->ifName, IF_NAMESIZE);
                /* Copy the address into the ITC message. */
                ppp_data->ppp_address.prefixLength = address_payload->prefixLen;
                memcpy(&ppp_data->ppp_address.address, &address_payload->address, sizeof(ppp_data->ppp_address.address));
                memcpy(&ppp_data->ppp_address.destination, &address_payload->destination, sizeof(ppp_data->ppp_address.destination));

                /* Display the address to change. */
                NCM_COMMON_DISPLAY_ADDRESS(&ppp_data->ppp_address, INFO);
                /* Fill if the address is to add or to delete. */
                ppp_data->is_address_added = (PPPD_XNET_OPTION_ADD_ADDRESS == xnet_configuration[l_loop].option ? true : false);
                break;
            }

            case PPPD_XNET_OPTION_SET_DNS_SERVER:
            {
                PPPD_SET_DNS_SERVER_PAYLOAD *dns_server_payload = xnet_configuration[l_loop].payload.dns_server_payload;
                uint32_t l_dns_server_loop;

                NCM_LOG_INFO(("Received %u DNS server address(es):", dns_server_payload->num_dns_address));
                if (dns_server_payload->num_dns_address > NCM_PPP_MAX_DNS_SERVERS)
                {
                   NCM_LOG_WARN(("Too many server addresses: %u ; only the %u first DNS will be used. The rest will be ignored.",
                                   dns_server_payload->num_dns_address,
                                   NCM_PPP_MAX_DNS_SERVERS));
                   dns_server_payload->num_dns_address = NCM_PPP_MAX_DNS_SERVERS;
                }

                ppp_data->dns_address_number = dns_server_payload->num_dns_address;
                if(0U != ppp_data->dns_address_number)
                {
                    l_ret = ncm_server_alloc(
                            &ppp_data->dns_address,
                            (dns_server_payload->num_dns_address * sizeof(*ppp_data->dns_address)),
                            "ppp_data->dns_address");
                    if (!SYSTEM_STATUS_IS_OK(l_ret))
                    {
                        NCM_LOG_ERROR(("Failed to allocate structure for DNS server addresses (%ub): %#x",
                                    (dns_server_payload->num_dns_address * sizeof(*ppp_data->dns_address)), l_ret));
                        goto Error;
                    }
                }
                ppp_data->ppp_changes |= NCM_PPP_CHANGE_DNS;

                for (l_dns_server_loop = 0U; l_dns_server_loop < dns_server_payload->num_dns_address; l_dns_server_loop ++)
                {
#ifndef DIAG_RELEASE
                    char ll_dns_address_str[INET6_ADDRSTRLEN];

                    ncm_common_display_sockaddr_storage(&dns_server_payload->dns_address[l_dns_server_loop], ll_dns_address_str, sizeof(ll_dns_address_str));
                    NCM_LOG_INFO(("DNS server #%d: %s.", (l_dns_server_loop + 1), ll_dns_address_str));
#endif
                    memcpy(&ppp_data->dns_address[l_dns_server_loop],
                           &dns_server_payload->dns_address[l_dns_server_loop],
                           sizeof(ppp_data->dns_address[l_dns_server_loop]));
                }
                break;
            }
            case PPPD_XNET_OPTION_SET_FLAGS:
            {
                PPPD_SET_FLAGS_PAYLOAD *flags_payload = xnet_configuration[l_loop].payload.set_flags_payload;
                NCM_LOG_INFO(("Interface %s: flags %#x.",
                                    flags_payload->ifName,
                                    flags_payload->flags));
                /* Add the flag set_flags to notify the presence of flags informaiton in the ITC message. */
                ppp_data->ppp_changes |= NCM_PPP_CHANGE_FLAGS;
                /* Copy the interface flags to set in the ITC message. */
                ppp_data->interface_flags = flags_payload->flags;
                /* Copy the interface name into the ITC message. */
                strncpy(ppp_data->interface_name, flags_payload->ifName, IF_NAMESIZE);
                break;
            }

            default :
            {
                NCM_LOG_ERROR(("PPP option not handled: %d", xnet_configuration[l_loop].option));
                goto Error;
            }
        }
    }

    /* We assume we have to process the removing of the parameters here in the callback rather
    than on NCM's main thread, because PPP is going to close the interface.  */
    if ( (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(ppp_data->ppp_changes, NCM_PPP_CHANGE_ADDRESS)) &&
         (false == ppp_data->is_address_added) )
    {
        NCM_LOG_INFO(("Remove PPP address on interface \"%s\":", ppp_data->interface_name));

        /* Remove address */
        ncm_server_main_ppp_netconf_callback_add_remove_address(ppp_data->interface_name,
                                                                &ppp_data->ppp_address,
                                                                false);
        /* Remove flags : useless */

        /* Remove MTU : useless */

        /* Remove DNS servers */
        ncm_server_main_ppp_netconf_callback_dns_del(ppp_data->interface_name);

        /* As the message is not sent, ppp_data and the inside DNS server array should be freed */
        if (NULL != ppp_data->dns_address)
        {
            ncm_server_free(&(ppp_data->dns_address), "ppp_data->dns_address");
        }
        ncm_server_free(&ppp_data, "ppp_data");
    }
    else
    {
        l_ret = ncm_server_main_send(
                    &s_my_thr,
                    &l_msg);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to send the message ITC_PPP_NETCONF_CALLBACK: %#lx.", l_ret));
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_ret);
    return;
}


typedef struct {
    SYSTEM_STATUS               status;
    uint32_t                    dnsNumAddresses;
    ncm_ipc_msg_t             * resp_ipc;
    ncm_ipc_t                 * ipc;
    ncm_itc_msg_ipc_mrcv_t    * msg_ipc;
} ncm_server_main_dns_get_current_servers_process_ctx_t;

static void ncm_server_main_dns_get_current_servers_process_ctx_fill(
        ncm_server_main_dns_get_current_servers_process_ctx_t   * process_ctx,
        uint32_t                    dnsNumAddresses,
        ncm_ipc_msg_t             * resp_ipc,
        ncm_ipc_t                 * ipc,
        ncm_itc_msg_ipc_mrcv_t    * msg_ipc)
{
    memset(process_ctx, 0, sizeof(*process_ctx));
    process_ctx->status = NCM_STATUS_OK;
    process_ctx->dnsNumAddresses = dnsNumAddresses;
    process_ctx->resp_ipc = resp_ipc;
    process_ctx->ipc = ipc;
    process_ctx->msg_ipc = msg_ipc;
}

static SYSTEM_STATUS ncm_server_main_dns_get_current_servers_process_func (
        uint32_t                    dnsAddressIndex,
        struct sockaddr_storage   * dnsAddress,
        void                      * user_ctx)
{
    ncm_server_main_dns_get_current_servers_process_ctx_t * l_ctx = user_ctx;
    ncm_ipc_msg_t * l_resp_ipc = l_ctx->resp_ipc;
    ncm_ipc_msg_dns_get_current_servers_resp_t * l_resp_data =
            &l_resp_ipc->data.dns_get_current_servers_resp;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_main_dns_get_current_servers_process_func");

    l_resp_data->dnsNumAddressesReturned = dnsAddressIndex + 1U;

    /* Still room in client buffer? Send the entry. */
    if (dnsAddressIndex < l_ctx->dnsNumAddresses)
    {
        /* Fill the message with the DNS address and index. */
        l_resp_data->rtn_status = 0U;
        l_resp_data->dnsAddressIndex = dnsAddressIndex;

        memcpy(&l_resp_data->dnsAddress, dnsAddress, sizeof(l_resp_data->dnsAddress));

        NCM_SERVER_MAIN_SEND_ANSWER(
                l_ctx->ipc, l_ctx->msg_ipc->conn, l_ctx->msg_ipc->session_id,
                l_resp_ipc);

    }
    /* Client buffer is too small. */
    else {
        l_ctx->status = NCM_STATUS_OVERFLOW;
    }

    return NCM_STATUS_OK;
}


static void ncm_server_main_treat_ipc_if_dhcp6_negolease(
        const ncm_itc_msg_ipc_mrcv_t  * msg_ipc,
        ncm_ipc_msg_t                 * resp_ipc,
        ncm_server_network_conf       * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    /* For DHCPv6, always request DNS. Default gateway is considered as not available for now. */
    NCM_DHCPFlags_t if_dhcp6_options = /*msg_ipc->msg.data.if_dhcp6_negolease.if_dhcp6_options*/NCM_DHCP_DNS;

    NCM_LOG_FN_ENTRY("ncm_server_main_treat_ipc_if_dhcp6_negolease");

    l_status = ncm_server_interface_negotiate_lease_v6(
            config->InterfaceList,
            msg_ipc->msg.data.if_dhcp6_negolease.if_name,
            &(config->StateFlags),
            if_dhcp6_options,
            false);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    /* Activate autoconf without prefix to obtain the default gateway. */
    l_status = ncm_server_conf_ip_enable_autoconf(
            config->InterfaceList,
            msg_ipc->msg.data.if_dhcp6_negolease.if_name,
            NCM_IP_AUTOCONF_OPTION_IGNORE_PREFIX,
            &(config->StateFlags));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    /* Set the DNS priority to servers obtained through statefull DHCP. */
    l_status = ncm_server_dns_set_priority(NCM_DNS_PRIORITY_IPv6_STATEFULL_PRIORITY);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }


Error:
    resp_ipc->data.if_dhcp6_negolease_resp.rtn_status = l_status;

    NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                        msg_ipc->conn,
                        msg_ipc->session_id,
                        resp_ipc);

    NCM_LOG_FN_EXIT(l_status);
    return;
}


static void ncm_server_main_treat_ipc_if_dhcp6_release(
        const ncm_itc_msg_ipc_mrcv_t  * msg_ipc,
        ncm_ipc_msg_t                 * resp_ipc,
        ncm_server_network_conf       * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_main_treat_ipc_if_dhcp6_release");

    l_status = ncm_server_interface_release_v6(
            config->InterfaceList,
            msg_ipc->msg.data.if_dhcp6_release.if_name,
            &(config->StateFlags));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    /* Dectivate autoconf without prefix to obtain the default gateway. */
    l_status = ncm_server_conf_ip_disable_autoconf(
            config->InterfaceList,
            msg_ipc->msg.data.if_dhcp6_negolease.if_name,
            &(config->StateFlags));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

Error:
    resp_ipc->data.if_dhcp6_release_resp.rtn_status = l_status;

    NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                        msg_ipc->conn,
                        msg_ipc->session_id,
                        resp_ipc);

    NCM_LOG_FN_EXIT(l_status);
    return;
}


static void ncm_server_main_treat_ipc_enable_autoconf(
        const ncm_itc_msg_ipc_mrcv_t  * msg_ipc,
        ncm_ipc_msg_t                 * resp_ipc,
        ncm_server_network_conf       * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_main_treat_ipc_enable_autoconf");

    l_status = ncm_server_conf_ip_enable_autoconf(
            config->InterfaceList,
            msg_ipc->msg.data.enable_autoconf.interface,
            msg_ipc->msg.data.enable_autoconf.options,
            &(config->StateFlags));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    /* Activate DHCPv6 in stateless mode, to request DNS. */
    if(true == s_stateless_uses_dhcp6)
    {
        l_status = ncm_server_interface_negotiate_lease_v6(
                config->InterfaceList,
                msg_ipc->msg.data.enable_autoconf.interface,
                &(config->StateFlags),
                NCM_DHCP_DNS,
                true);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            goto Error;
        }

    }
    else
    {
        NCM_LOG_INFO(("DHCP6 is not activated here in Stateless mode"));
    }

    /* Set the DNS priority to servers obtained through Autoconf. */
    l_status = ncm_server_dns_set_priority(NCM_DNS_PRIORITY_IPv6_STATELESS_PRIORITY);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

Error:
    resp_ipc->data.enable_autoconf_resp.rtn_status = l_status;

    NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                            msg_ipc->conn,
                            msg_ipc->session_id,
                            resp_ipc);

    NCM_LOG_FN_EXIT(l_status);
    return;
}


static void ncm_server_main_treat_ipc_disable_autoconf(
        const ncm_itc_msg_ipc_mrcv_t  * msg_ipc,
        ncm_ipc_msg_t                 * resp_ipc,
        ncm_server_network_conf       * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_main_treat_ipc_disable_autoconf");

    l_status = ncm_server_conf_ip_disable_autoconf(
            config->InterfaceList,
            msg_ipc->msg.data.disable_autoconf.interface,
            &(config->StateFlags));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    /* Deactivate DHCPv6 in stateless mode. */
    l_status = ncm_server_interface_release_v6(
            config->InterfaceList,
            msg_ipc->msg.data.enable_autoconf.interface,
            &(config->StateFlags));
    /* Overwrite unwanted error. */
    if (NCM_STATUS_NO_EXIST == l_status)
    {
        l_status = NCM_STATUS_OK;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

Error:
    resp_ipc->data.disable_autoconf_resp.rtn_status = l_status;

    NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                            msg_ipc->conn,
                            msg_ipc->session_id,
                            resp_ipc);

    NCM_LOG_FN_EXIT(l_status);
    return;
}



static int32_t ncm_server_main_treat_ipc(
        ncm_itc_msg_ipc_mrcv_t  *msg_ipc,
        int32_t previous_timeout)
{
    int32_t l_timeout = previous_timeout;
    SYSTEM_STATUS   l_st = NCM_STATUS_OK, l_ret = NCM_STATUS_FAILURE;
    ncm_ipc_msg_t   l_resp_ipc;
    ncm_server_network_conf *l_config = NULL;
    struct timeval l_actual_time;
    uint32_t l_global_net_start_time = 0U;
    NCM_LOG_FN_ENTRY("ncm_server_main_treat_ipc");

    memset(&l_resp_ipc, 0, sizeof(l_resp_ipc));

    if ((S_NCM_SERVER->CurrentConf == NULL)
       && (msg_ipc->msg.type != CLOSE_CONF)
       && (msg_ipc->msg.type != DESTROY_SESSION))
    {
        msg_ipc->msg.type = UNDEFINED;
    }

    /* First of all, try to get the conf used by the client. */
    if ((msg_ipc->msg.type == DESTROY_SESSION) ||
        (msg_ipc->msg.type == IF_DHCP_NEGO_LEASE) ||
        (msg_ipc->msg.type == IF_DHCP6_NEGO_LEASE) ||
        (msg_ipc->msg.type == IF_DHCP_GET_LEASE) ||
        (msg_ipc->msg.type == IF_DHCP6_GET_LEASE) ||
        (msg_ipc->msg.type == IF_DHCP_RELEASE) ||
        (msg_ipc->msg.type == IF_DHCP6_RELEASE) ||
        (msg_ipc->msg.type == IF_ADD_ADDRESS) ||
        (msg_ipc->msg.type == IF_DEL_ADDRESS) ||
        (msg_ipc->msg.type == IF_GET_ADDRESS) ||
        (msg_ipc->msg.type == IF_GET_NB_ADDRESSES) ||
        (msg_ipc->msg.type == ADD_ROUTE) ||
        (msg_ipc->msg.type == DEL_ROUTE) ||
        (msg_ipc->msg.type == ROUTES_GET_ENTRY) ||
        (msg_ipc->msg.type == ROUTES_GET_NB_ENTRIES) ||
        (msg_ipc->msg.type == DNS_SET_NB_SERVERS) ||
        (msg_ipc->msg.type == DNS_SET_SERVER) ||
        (msg_ipc->msg.type == DNS_GET_NB_SERVERS) ||
        (msg_ipc->msg.type == DNS_GET_SERVER) ||
        (msg_ipc->msg.type == DNS_GET_CURRENT_SERVERS) ||
        (msg_ipc->msg.type == APPLY_CONF) ||
        (msg_ipc->msg.type == COMMIT_CONF) ||
        (msg_ipc->msg.type == ABORT_APPLY) ||
        (msg_ipc->msg.type == IF_GET_HWADDR) ||
        (msg_ipc->msg.type == IF_GET_STATS) ||
        (msg_ipc->msg.type == IF_RESET_STATS) ||
        (msg_ipc->msg.type == IF_GET_FLAGS) ||
        (msg_ipc->msg.type == IF_SET_FLAGS) ||
        (msg_ipc->msg.type == IF_GET_MTU) ||
        (msg_ipc->msg.type == IF_SET_MTU) ||
        (msg_ipc->msg.type == IF_SET_ENABLED) ||
        (msg_ipc->msg.type == IF_GET_ENABLED) ||
        (msg_ipc->msg.type == PPP_OPEN) ||
        (msg_ipc->msg.type == PPP_GET_OPT) ||
        (msg_ipc->msg.type == PPP_CLOSE) ||
        (msg_ipc->msg.type == WIFI_RESET_DEFAULT_CONFIG) ||
        (msg_ipc->msg.type == WIFI_SET_CONNECTION_CONFIG) ||
        (msg_ipc->msg.type == WIFI_GET_CONNECTION_CONFIG) ||
        (msg_ipc->msg.type == WIFI_SET_CONNECTION_PASSPHRASE) ||
        (msg_ipc->msg.type == WIFI_GET_CONNECTION_PASSPHRASE) ||
        (msg_ipc->msg.type == WIFI_POWER_CONTROL) ||
        (msg_ipc->msg.type == WIFI_POWER_GET_STATE) ||
        (msg_ipc->msg.type == WIFI_AP_SET_CONFIG) ||
        (msg_ipc->msg.type == WIFI_AP_GET_CONFIG) ||
        (msg_ipc->msg.type == DHCP_ALG_GET_CONFIG) ||
        (msg_ipc->msg.type == DHCP_ALG_SET_CONFIG) ||
        (msg_ipc->msg.type == DHCP_SERVER_GET_ADDRESSES_POOL) ||
        (msg_ipc->msg.type == TIME_SET_ENABLE) ||
        (msg_ipc->msg.type == TIME_GET_ENABLE) ||
        (msg_ipc->msg.type == TIME_SET_SERVERS) ||
        (msg_ipc->msg.type == TIME_GET_SERVERS) ||
        (msg_ipc->msg.type == CREATE_ROUTE_HANDLE) ||
        (msg_ipc->msg.type == GET_ROUTE_HANDLES) ||
        (msg_ipc->msg.type == SET_RT_SRC_ADRESS) ||
        (msg_ipc->msg.type == SET_ROUTE) ||
        (msg_ipc->msg.type == GET_ROUTE) ||
        (msg_ipc->msg.type == DEL_ROUTE_BY_HANDLE) ||
        (msg_ipc->msg.type == GET_ADDR_HANDLES) ||
        (msg_ipc->msg.type == CREATE_ADDR_HANDLE) ||
        (msg_ipc->msg.type == SET_ADDR) ||
        (msg_ipc->msg.type == SET_ADDR_BY_PREFIX) ||
        (msg_ipc->msg.type == DEL_ADDR_BY_HANDLE) ||
        (msg_ipc->msg.type == GET_ADDR_BY_HANDLE) ||
        (msg_ipc->msg.type == GET_ADDR_TYPE) ||
        (msg_ipc->msg.type == GET_ADDR_STATE) ||
        (msg_ipc->msg.type == GET_ADDR_LIFETIME) ||
        (msg_ipc->msg.type == ENABLE_AUTOCONF) ||
        (msg_ipc->msg.type == DISABLE_AUTOCONF) ||
        (msg_ipc->msg.type == GET_AUTOCONF_OPT)
#ifdef MOCA_SUPPORTED
        ||(msg_ipc->msg.type == MOCA_SET_FREQUENCY) ||
        (msg_ipc->msg.type == MOCA_SET_PASSWORD) ||
        (msg_ipc->msg.type == MOCA_SET_OPERATING_BAND) ||
        (msg_ipc->msg.type == MOCA_GET_PASSWORD) ||
        (msg_ipc->msg.type == MOCA_GET_OPERATING_BAND) ||
        (msg_ipc->msg.type == MOCA_SET_WOB_ENABLED)
#endif /* MOCA_SUPPORTED */
        )
    {
        /* Find the client conf */
        l_config = ncm_network_config_find_by_ID(
                S_NCM_SERVER->OpenedConfList,
                msg_ipc->conn,
                msg_ipc->session_id);
        if (l_config == NULL)
        {
            /* Give direct access to the current conf, for read access only. */
            if ((msg_ipc->msg.type == IF_GET_ADDRESS) ||
                (msg_ipc->msg.type == IF_GET_NB_ADDRESSES) ||
                (msg_ipc->msg.type == IF_DHCP_GET_LEASE) ||
                (msg_ipc->msg.type == IF_DHCP6_GET_LEASE) ||
                (msg_ipc->msg.type == DHCP_ALG_GET_CONFIG) ||
                (msg_ipc->msg.type == DHCP_SERVER_GET_ADDRESSES_POOL) ||
                (msg_ipc->msg.type == WIFI_GET_CONNECTION_CONFIG) ||
                (msg_ipc->msg.type == WIFI_GET_CONNECTION_PASSPHRASE) ||
                (msg_ipc->msg.type == WIFI_AP_GET_CONFIG) ||
                (msg_ipc->msg.type == WIFI_POWER_GET_STATE) ||
                (msg_ipc->msg.type == TIME_GET_ENABLE) ||
                (msg_ipc->msg.type == TIME_GET_SERVERS) ||
                (msg_ipc->msg.type == GET_ROUTE_HANDLES) ||
                (msg_ipc->msg.type == GET_ROUTE) ||
                (msg_ipc->msg.type == GET_ADDR_HANDLES) ||
                (msg_ipc->msg.type == GET_ADDR_BY_HANDLE) ||
                (msg_ipc->msg.type == GET_ADDR_TYPE) ||
                (msg_ipc->msg.type == GET_ADDR_STATE) ||
                (msg_ipc->msg.type == GET_ADDR_LIFETIME) ||
                (msg_ipc->msg.type == ROUTES_GET_NB_ENTRIES) ||
                (msg_ipc->msg.type == ROUTES_GET_ENTRY) ||
                (msg_ipc->msg.type == DNS_GET_NB_SERVERS) ||
                (msg_ipc->msg.type == DNS_GET_SERVER) ||
                (msg_ipc->msg.type == DNS_GET_CURRENT_SERVERS) ||
                (msg_ipc->msg.type == IF_GET_HWADDR) ||
                (msg_ipc->msg.type == IF_GET_STATS) ||
                (msg_ipc->msg.type == IF_GET_FLAGS) ||
                (msg_ipc->msg.type == IF_GET_MTU) ||
                (msg_ipc->msg.type == IF_GET_ENABLED) ||
                (msg_ipc->msg.type == GET_AUTOCONF_OPT)
            #ifdef MOCA_SUPPORTED
                ||(msg_ipc->msg.type == MOCA_GET_PASSWORD) ||
                (msg_ipc->msg.type == MOCA_GET_OPERATING_BAND)
            #endif /* MOCA_SUPPORTED */
                )
            {
                l_config = S_NCM_SERVER->CurrentConf;
            }
            else if (msg_ipc->msg.type != DESTROY_SESSION)
            {
                NCM_LOG_ERROR(("This client has not yet opened a conf."));
                l_st = NCM_STATUS_NO_CONFIG;
            }
            else
            {
                /* MISRA */
            }
        }
        else
        {
            if (msg_ipc->msg.type != DESTROY_SESSION)
            {
                NCM_LOG_INFO(("The conf \"%s\" has been found.",
                        NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_config->ConfName)));
            }
            else
            {
                NCM_LOG_ERROR(("The conf \"%s\" has been found whereas no conf is expected.",
                        NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_config->ConfName)));
            }
        }
    }

    /* Secondly, check if this conf is being applied */
    if ((SYSTEM_STATUS_IS_OK(l_st)) &&
        ((msg_ipc->msg.type == DESTROY_SESSION) ||
         (msg_ipc->msg.type == IF_DHCP_NEGO_LEASE) ||
         (msg_ipc->msg.type == IF_DHCP6_NEGO_LEASE) ||
         (msg_ipc->msg.type == IF_DHCP_RELEASE) ||
         (msg_ipc->msg.type == IF_DHCP6_RELEASE) ||
         (msg_ipc->msg.type == IF_ADD_ADDRESS) ||
         (msg_ipc->msg.type == IF_DEL_ADDRESS) ||
         (msg_ipc->msg.type == ADD_ROUTE) ||
         (msg_ipc->msg.type == DEL_ROUTE) ||
         (msg_ipc->msg.type == DNS_SET_NB_SERVERS) ||
         (msg_ipc->msg.type == DNS_SET_SERVER) ||
         (msg_ipc->msg.type == APPLY_CONF) ||
         (msg_ipc->msg.type == CLOSE_CONF) ||
         (msg_ipc->msg.type == IF_SET_FLAGS) ||
         (msg_ipc->msg.type == IF_SET_MTU) ||
         (msg_ipc->msg.type == IF_SET_ENABLED) ||
         (msg_ipc->msg.type == PPP_OPEN) ||
         (msg_ipc->msg.type == PPP_GET_OPT) ||
         (msg_ipc->msg.type == PPP_CLOSE) ||
         (msg_ipc->msg.type == WIFI_SET_CONNECTION_CONFIG) ||
         (msg_ipc->msg.type == WIFI_SET_CONNECTION_PASSPHRASE) ||
         (msg_ipc->msg.type == WIFI_POWER_CONTROL) ||
         (msg_ipc->msg.type == WIFI_AP_SET_CONFIG) ||
         (msg_ipc->msg.type == TIME_SET_ENABLE) ||
         (msg_ipc->msg.type == TIME_SET_SERVERS) ||
         (msg_ipc->msg.type == DHCP_ALG_SET_CONFIG) ||
         (msg_ipc->msg.type == CREATE_ROUTE_HANDLE) ||
         (msg_ipc->msg.type == SET_RT_SRC_ADRESS) ||
         (msg_ipc->msg.type == SET_ROUTE) ||
         (msg_ipc->msg.type == DEL_ROUTE_BY_HANDLE) ||
         (msg_ipc->msg.type == CREATE_ADDR_HANDLE) ||
         (msg_ipc->msg.type == SET_ADDR) ||
         (msg_ipc->msg.type == SET_ADDR_BY_PREFIX) ||
         (msg_ipc->msg.type == DEL_ADDR_BY_HANDLE) ||
         (msg_ipc->msg.type == ENABLE_AUTOCONF) ||
         (msg_ipc->msg.type == DISABLE_AUTOCONF)))
    {
        /* Check if the conf is being applied */
        /*
         * Before, lock the current mutex to avoid
         * that the conf is updated
         * when the check is reading it.
         */
        NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

        if (S_NCM_SERVER->CurrentConf != NULL)
        {
            if ((S_NCM_SERVER->CurrentConf->ClientIPCID
                            == msg_ipc->conn) &&
                (S_NCM_SERVER->CurrentConf->ClientSessionID
                            == msg_ipc->session_id) &&
                (S_NCM_SERVER->ApplyThr != NULL))
            {
                NCM_LOG_ERROR(("This client is applying its configuration "
                               "so that it is busy."));
                l_st = NCM_STATUS_CONFIG_BUSY;
            }
        }

        NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
    }

    switch(msg_ipc->msg.type)
    {
        case CREATE_SESSION:
        case CREATE_SESSION_EX:
        {
            NCM_LOG_INFO(("received CREATE_SESSION from %#x for %p.",
                msg_ipc->conn, msg_ipc->session_id));
            l_resp_ipc.type = CREATE_SESSION_RESP;
            l_resp_ipc.data.create_sess_resp.rtn_status = NCM_STATUS_OK;
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DESTROY_SESSION:
        {
            NCM_Configuration_t l_config_name = NCM_CONFIG_UNDEF;
            SYSTEM_STATUS l_status = NCM_STATUS_OK;
            NCM_LOG_INFO(("received DESTROY_SESSION from %#x for %p.",
                msg_ipc->conn, msg_ipc->session_id));
            l_resp_ipc.type = DESTROY_SESSION_RESP;
            if (( l_config != NULL ) &&
                ( l_st == NCM_STATUS_OK ))
            {
                /* As we close it, set the l_config to null */
                l_config = NULL;

                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_st = ncm_server_network_conf_close(
                            S_NCM_SERVER->OpenedConfList,
                            S_NCM_SERVER->CurrentConf,
                            msg_ipc->conn,
                            msg_ipc->session_id,
                            &l_config_name);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                if (SYSTEM_STATUS_IS_OK(l_st))
                {
                    NCM_SESSION_Event_t l_event;
                    NCM_LOG_ERROR(("Client has not previously closed its conf %s.",
                                NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_config_name)));

                    l_event.events = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE;
                    l_event.ncm_event_u.config = l_config_name;
                    l_st = ncm_server_event_send_notifications(
                            &l_event,
                            s_my_thr.ipc);
                    if ( !SYSTEM_STATUS_IS_OK(l_st) )
                    {
                        NCM_LOG_ERROR(("Failed to send notification about event "
                                    "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE: %#lx.",
                                    l_st));
                    }
                    else
                    {
                        NCM_LOG_INFO(("Sending event "
                                    "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE."));
                    }
                }
                else
                {
                    NCM_LOG_ERROR(("Failed to close the configuration: %#lx.",
                                l_st));
                    l_status = l_st;
                }
                /*
                 * Make sure that all events subscribed by client
                 * will be unsubscribed.
                 */
                l_st = NCM_STATUS_OK;
            }
            else /* l_st = NCM_STATUS_OK or l_st = NCM_STATUS_CONFIG_BUSY */
            {
                l_status = l_st;
                /* Do it later with other cases */
            }
            if (SYSTEM_STATUS_IS_OK(l_st))
            {
                ncm_server_event_subscriber l_event_subscriber = NCM_SERVER_EVENT_INVALID_SUBSCRIBER;

                ncm_server_event_init_and_fill_subscriber(
                        &l_event_subscriber,
                        msg_ipc->session_id,
                        msg_ipc->conn,
                        NULL,
                        NULL);

                l_st = ncm_server_event_unsubscribe_all(
                            &l_event_subscriber,
                            S_NCM_SERVER->CurrentInterfaceStatusList);
                if ( SYSTEM_STATUS_IS_OK(l_st) )
                {
                    NCM_LOG_ERROR(("Client doesn't unsubscribe "
                                "its monitor events."));
                    l_timeout = SYSTEMITC_API_PEND_FOREVER;
                }
                else if (l_st != NCM_STATUS_NO_EXIST )
                {
                    NCM_LOG_ERROR(("Failed to unsubscribe all "
                                "events of the client: %#lx.",
                                l_st));
                    l_status = l_st;
                }
                else
                {
                    /* l_st == NCM_STATUS_NO_EXIST so good news */
                }
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
                if (S_NCM_SERVER->CurrentConf == NULL)
                {
                    NCM_LOG_INFO(("Try to get the current conf."));
                    l_ret = NCM_SERVER_GetCurrentConf(
                                    s_my_thr.main_ctx,
                                    &(S_NCM_SERVER->CurrentInterfaceStatusList),
                                    &(S_NCM_SERVER->CurrentConf));
                }
                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            l_resp_ipc.data.destroy_sess_resp.rtn_status = l_status;
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_DHCP_NEGO_LEASE:
        {
            NCM_LOG_INFO(("received IF_DHCP_NEGO_LEASE if_name=\"%s\" options=%#x",
                &(msg_ipc->msg.data.if_dhcp_negolease.if_name[0]),
                msg_ipc->msg.data.if_dhcp_negolease.if_dhcp_options));
            l_resp_ipc.type = IF_DHCP_NEGO_LEASE_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_dhcp_negolease_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_dhcp_negolease_resp.rtn_status =
                    ncm_server_interface_negotiate_lease(
                            l_config->InterfaceList,
                            msg_ipc->msg.data.if_dhcp_negolease.if_name,
                            &(l_config->StateFlags),
                            msg_ipc->msg.data.if_dhcp_negolease.if_dhcp_options);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_DHCP6_NEGO_LEASE:
        {
            NCM_LOG_INFO(("received IF_DHCP6_NEGO_LEASE if_name=\"%s\" options=%#x",
                &(msg_ipc->msg.data.if_dhcp6_negolease.if_name[0]),
                msg_ipc->msg.data.if_dhcp6_negolease.if_dhcp6_options));
            l_resp_ipc.type = IF_DHCP6_NEGO_LEASE_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st))
            {
                l_resp_ipc.data.if_dhcp6_negolease_resp.rtn_status = l_st;

                NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                                        msg_ipc->conn,
                                        msg_ipc->session_id,
                                        &l_resp_ipc);
            }
            else
            {
                ncm_server_main_treat_ipc_if_dhcp6_negolease(
                        msg_ipc,
                        &l_resp_ipc,
                        l_config);
            }
            break;
        }
        case IF_DHCP_RELEASE:
        {
            NCM_LOG_INFO(("received IF_DHCP_RELEASE if_name=\"%s\"",
                &(msg_ipc->msg.data.if_dhcp_release.if_name[0])));
            l_resp_ipc.type = IF_DHCP_RELEASE_RESP;

            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_dhcp_release_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_dhcp_release_resp.rtn_status =
                    ncm_server_interface_release(
                            l_config->InterfaceList,
                            msg_ipc->msg.data.if_dhcp_release.if_name,
                            &(l_config->StateFlags));
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_DHCP6_RELEASE:
        {
            NCM_LOG_INFO(("received IF_DHCP6_RELEASE if_name=\"%s\"",
                &(msg_ipc->msg.data.if_dhcp6_release.if_name[0])));
            l_resp_ipc.type = IF_DHCP6_RELEASE_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st))
            {
                l_resp_ipc.data.if_dhcp6_release_resp.rtn_status = l_st;

                NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                                        msg_ipc->conn,
                                        msg_ipc->session_id,
                                        &l_resp_ipc);
            }
            else
            {
                ncm_server_main_treat_ipc_if_dhcp6_release(
                        msg_ipc,
                        &l_resp_ipc,
                        l_config);
            }
            break;
        }
        case IF_DHCP_GET_LEASE:
        {
            NCM_LOG_INFO(("received IF_DHCP_GET_LEASE if_name=\"%s\"",
                &(msg_ipc->msg.data.if_dhcp_getlease.if_name[0])));
            l_resp_ipc.type = IF_DHCP_GET_LEASE_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_dhcp_getlease_resp.rtn_status =
                    l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.if_dhcp_getlease_resp.rtn_status =
                    ncm_server_interface_get_lease(
                        l_config->InterfaceList,
                        msg_ipc->msg.data.if_dhcp_getlease.if_name,
                        &(l_resp_ipc.data.if_dhcp_getlease_resp.if_dhcp_options),
                        &(l_resp_ipc.data.if_dhcp_getlease_resp.if_dhcp_addr),
                        l_resp_ipc.data.if_dhcp_getlease_resp.if_dhcp_gw,
                        l_resp_ipc.data.if_dhcp_getlease_resp.if_dhcp_dns[0],
                        l_resp_ipc.data.if_dhcp_getlease_resp.if_dhcp_dns[1]);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                            msg_ipc->conn,
                                            msg_ipc->session_id,
                                            &l_resp_ipc);
            break;
        }
        case IF_DHCP6_GET_LEASE:
        {
            NCM_LOG_INFO(("received IF_DHCP6_GET_LEASE if_name=\"%s\"",
                &(msg_ipc->msg.data.if_dhcp6_getlease.if_name[0])));
            l_resp_ipc.type = IF_DHCP6_GET_LEASE_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_dhcp6_getlease_resp.rtn_status =
                    l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.if_dhcp6_getlease_resp.rtn_status =
                    ncm_server_interface_get_lease_v6(
                        l_config->InterfaceList,
                        msg_ipc->msg.data.if_dhcp6_getlease.if_name,
                        &(l_resp_ipc.data.if_dhcp6_getlease_resp.if_dhcp6_options),
                        &(l_resp_ipc.data.if_dhcp6_getlease_resp.if_dhcp6_addr),
                        l_resp_ipc.data.if_dhcp6_getlease_resp.if_dhcp6_gw,
                        l_resp_ipc.data.if_dhcp6_getlease_resp.if_dhcp6_dns[0],
                        l_resp_ipc.data.if_dhcp6_getlease_resp.if_dhcp6_dns[1],
                        NULL);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                            msg_ipc->conn,
                                            msg_ipc->session_id,
                                            &l_resp_ipc);
            break;
        }
        case IF_ADD_ADDRESS:
        {
            NCM_LOG_INFO(("received IF_ADD_ADDRESS if_name=\"%s\"",
                &(msg_ipc->msg.data.if_add_addr.if_name[0])));
            l_resp_ipc.type = IF_ADD_ADDRESS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_add_addr_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_add_addr_resp.rtn_status =
                    ncm_server_interface_address_add_in_conf(
                        &(msg_ipc->msg.data.if_add_addr.if_addr),
                        s_my_thr.main_ctx,
                        l_config->InterfaceList,
                        &(msg_ipc->msg.data.if_add_addr.if_name[0]));
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_DEL_ADDRESS:
        {
            NCM_LOG_INFO(("received IF_DEL_ADDRESS if_name=\"%s\"",
                msg_ipc->msg.data.if_del_addr.if_name));
            l_resp_ipc.type = IF_DEL_ADDRESS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_del_addr_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_del_addr_resp.rtn_status =
                    ncm_server_interface_address_del_in_conf(
                            &(msg_ipc->msg.data.if_del_addr.if_addr),
                            l_config->InterfaceList,
                            &(msg_ipc->msg.data.if_del_addr.if_name[0]));
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_ADDRESS:
        {
            NCM_LOG_INFO(("received IF_GET_ADDRESS if_name=\"%s\" index=%#lx",
                        msg_ipc->msg.data.if_get_addr.if_name,
                        msg_ipc->msg.data.if_get_addr.add_index));
            l_resp_ipc.type = IF_GET_ADDRESS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_get_addr_resp.rtn_status =
                    l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.if_get_addr_resp.rtn_status =
                    ncm_server_ip_get_address(l_config,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.if_get_addr.if_name,
                            msg_ipc->msg.data.if_get_addr.add_index,
                            &(l_resp_ipc.data.if_get_addr_resp.if_addr),
                            msg_ipc->msg.data.if_get_addr.filter);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_NB_ADDRESSES:
        {
            NCM_LOG_INFO(("received IF_GET_NB_ADDRESSES if_name=\"%s\" filter=%#lx",
                msg_ipc->msg.data.if_get_nb_addr.if_name,
                msg_ipc->msg.data.if_get_nb_addr.filter));
            l_resp_ipc.type = IF_GET_NB_ADDRESSES_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_get_nb_addr_resp.rtn_status =
                    l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.if_get_nb_addr_resp.rtn_status =
                    ncm_server_ip_get_nb_addresses(
                            l_config,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.if_get_nb_addr.if_name,
                            &(l_resp_ipc.data.if_get_nb_addr_resp.nb_addresses),
                            msg_ipc->msg.data.if_get_nb_addr.filter);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case ADD_ROUTE:
        {
            NCM_LOG_INFO(("received ADD_ROUTE if_name=\"%s\"",
                &msg_ipc->msg.data.add_route.rt.interface[0]));
            l_resp_ipc.type = ADD_ROUTE_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.add_route_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.add_route_resp.rtn_status =
                    ncm_server_route_add_in_conf(
                            &(msg_ipc->msg.data.add_route.rt),
                            s_my_thr.main_ctx,
                            &(l_config->RouteList),
                            &(l_config->StateFlags));
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DEL_ROUTE:
        {
            NCM_LOG_INFO(("received DEL_ROUTE if_name=\"%s\"",
                                &msg_ipc->msg.data.add_route.rt.interface[0]));
            l_resp_ipc.type = DEL_ROUTE_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.del_route_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.del_route_resp.rtn_status =
                    ncm_server_route_del_in_conf(
                            &(msg_ipc->msg.data.del_route.rt),
                            &(l_config->RouteList),
                            &(l_config->StateFlags));
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case ROUTES_GET_ENTRY:
        {
            NCM_LOG_INFO(("received ROUTES_GET_ENTRY index=%#lx",
                msg_ipc->msg.data.rt_get_entry.route_index));
            l_resp_ipc.type = ROUTES_GET_ENTRY_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.rt_get_entry_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.rt_get_entry_resp.rtn_status =
                    ncm_server_route_get_entry(
                        &(l_config->SessionSetGet),
                        msg_ipc->msg.data.rt_get_entry.route_index,
                        &(l_resp_ipc.data.rt_get_entry_resp.rt));

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                            msg_ipc->conn,
                                            msg_ipc->session_id,
                                            &l_resp_ipc);
            break;
        }
        case ROUTES_GET_NB_ENTRIES:
        {
            NCM_LOG_INFO(("received ROUTES_GET_NB_ENTRIES filter=%#lx",
                msg_ipc->msg.data.rt_get_nb_entries.filter));
            l_resp_ipc.type = ROUTES_GET_NB_ENTRIES_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.rt_get_nb_entries_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.rt_get_nb_entries_resp.rtn_status =
                    ncm_server_route_get_nb_entries(
                        l_config->RouteList,
                        msg_ipc->msg.data.rt_get_nb_entries.filter,
                        &(l_resp_ipc.data.rt_get_nb_entries_resp.nb_routes),
                        &(l_config->SessionSetGet));

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                            msg_ipc->conn,
                                            msg_ipc->session_id,
                                            &l_resp_ipc);
            break;
        }
        case DNS_GET_NB_SERVERS:
        {
            NCM_LOG_INFO(("received DNS_GET_NB_SERVERS"));
            l_resp_ipc.type = DNS_GET_NB_SERVERS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.dns_get_nb_srv_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.dns_get_nb_srv_resp.rtn_status =
                    ncm_server_network_conf_dns_get_nb_addresses(
                            l_config->DNSAddresses,
                            &(l_resp_ipc.data.dns_get_nb_srv_resp.nb_dns));
                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                            msg_ipc->conn,
                                            msg_ipc->session_id,
                                            &l_resp_ipc);
            break;
        }
        case DNS_GET_SERVER:
        {
            NCM_LOG_INFO(("received DNS_GET_SERVER index=%d",
                msg_ipc->msg.data.dns_get_srv.dns_index));
            l_resp_ipc.type = DNS_GET_SERVER_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.dns_get_srv_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.dns_get_srv_resp.rtn_status =
                    ncm_server_network_conf_dns_get_address(
                            l_config->DNSAddresses,
                            &(l_resp_ipc.data.dns_get_srv_resp.dns),
                            msg_ipc->msg.data.dns_get_srv.dns_index);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                            msg_ipc->conn,
                                            msg_ipc->session_id,
                                            &l_resp_ipc);
            break;
        }
        case DNS_SET_NB_SERVERS:
        {
            NCM_LOG_INFO(("received DNS_SET_NB_SERVERS nbdns=%d",
                msg_ipc->msg.data.dns_set_nb_srv.nb_addr));
            l_resp_ipc.type = DNS_SET_NB_SERVERS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.dns_set_srv_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.dns_set_srv_resp.rtn_status =
                    ncm_server_network_conf_dns_set_nb_addresses(
                            &(l_config->SessionSetGet),
                            l_config->DNSAddresses,
                            &(l_config->StateFlags),
                            msg_ipc->msg.data.dns_set_nb_srv.nb_addr);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DNS_SET_SERVER:
        {
            NCM_LOG_INFO(("received DNS_SET_SERVER i=%d",
                msg_ipc->msg.data.dns_set_srv.dns_index));
            l_resp_ipc.type = DNS_SET_SERVER_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.dns_set_srv_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.dns_set_srv_resp.rtn_status =
                    ncm_server_network_conf_dns_set_address(
                            &(l_config->SessionSetGet),
                            l_config->DNSAddresses,
                            &(l_config->StateFlags),
                            &(msg_ipc->msg.data.dns_set_srv.dns),
                            msg_ipc->msg.data.dns_set_srv.dns_index);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DNS_GET_CURRENT_SERVERS:
        {
            SYSTEM_STATUS   l_status = NCM_STATUS_OK;
            ncm_ipc_msg_dns_get_current_servers_resp_t * l_resp_data = &l_resp_ipc.data.dns_get_current_servers_resp;
            ncm_server_main_dns_get_current_servers_process_ctx_t   l_process_ctx;

            NCM_LOG_INFO(("received DNS_GET_CURRENT_SERVERS dnsNumAddresses=%u filter=%#x",
                msg_ipc->msg.data.dns_get_current_servers.dnsNumAddresses,
                msg_ipc->msg.data.dns_get_current_servers.filter));
            l_resp_ipc.type = DNS_GET_CURRENT_SERVERS_RESP;

            ncm_server_main_dns_get_current_servers_process_ctx_fill(
                    &l_process_ctx,
                    msg_ipc->msg.data.dns_get_current_servers.dnsNumAddresses,
                    &l_resp_ipc,
                    s_my_thr.ipc,
                    msg_ipc);

            l_status = ncm_server_dns_servers_process(
                    ncm_server_main_dns_get_current_servers_process_func,
                    &l_process_ctx,
                    msg_ipc->msg.data.dns_get_current_servers.filter);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to process the current DNS servers: %#lx.",
                            l_status));

                l_resp_data->rtn_status = l_status;
            }
            else {
                l_resp_data->rtn_status = l_process_ctx.status;
            }

            /* Send conclusion message. */
            NCM_SERVER_MAIN_SEND_ANSWER(
                    s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);

            break;
        }
        case OPEN_CONF:
        {
            NCM_LOG_INFO(("received OPEN_CONF \"%s\"",
                NCM_COMMON_TRANSLATE_CONF_TO_STRING(msg_ipc->msg.data.open_conf.conf)));
            l_resp_ipc.type = OPEN_CONF_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.rt_get_nb_entries_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.open_conf_resp.rtn_status =
                    ncm_server_network_conf_open(
                            s_my_thr.main_ctx,
                            S_NCM_SERVER->OpenedConfList,
                            S_NCM_SERVER->CurrentConf,
                            S_NCM_SERVER->TemplateNewConf,
                            msg_ipc->msg.data.open_conf.conf,
                            msg_ipc->conn,
                            msg_ipc->session_id);
                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case COMMIT_CONF:
        {
            NCM_LOG_INFO(("received COMMIT_CONF \"%s\"",
                        ((l_config!=NULL)?NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_config->ConfName):"NOT FOUND")));
            l_resp_ipc.type = COMMIT_CONF_RESP;
            l_resp_ipc.data.commit_conf_resp.rtn_status = NCM_STATUS_NOT_SUPPORTED; /* Deprecated. */

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case APPLY_CONF:
        {
            NCM_LOG_INFO(("received APPLY_CONF \"%s\"",
                        ((l_config!=NULL)?NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_config->ConfName):"NOT FOUND")));
            l_resp_ipc.type = APPLY_CONF_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.apply_conf_resp.rtn_status =
                    l_st;
            }
            else
            {
                bool l_current_is_not_used = true;

                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                /* Is the current conf already used by another session? */
                l_current_is_not_used = (((S_NCM_SERVER->CurrentConf->ClientIPCID == 0U) &&
                                          (S_NCM_SERVER->CurrentConf->ClientSessionID == 0U)) ||
                                         ((S_NCM_SERVER->CurrentConf->ClientIPCID == msg_ipc->conn) &&
                                          (S_NCM_SERVER->CurrentConf->ClientSessionID
                                                                   == msg_ipc->session_id)));
                /* Don't unlock mutex here. Check if current conf is not used, lock it and then unlock the mutex */

                if (l_current_is_not_used)
                {
                    ncm_server_apply_arg_t *l_arg = NULL;
                    /*
                     * The Current is not locked or
                     * already locked/opened by the client
                     */

                    S_NCM_SERVER->CurrentConf->ClientIPCID = msg_ipc->conn;
                    S_NCM_SERVER->CurrentConf->ClientSessionID = msg_ipc->session_id;
                    /* Now, mutex can be unlocked */
                    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                    /* Secondly, start the apply conf */
                    l_arg = NCM_SERVER_ALLOC(sizeof(ncm_server_apply_arg_t));
                    if (l_arg == NULL)
                    {
                        NCM_LOG_ERROR(("Failed to allocate arguments of apply."));
                        l_st = NCM_STATUS_FAILURE;
                    }
                    else
                    {
                        memset(l_arg, 0, sizeof(*l_arg));
                        l_arg->ctx = &(s_my_thr.main_ctx);
                        l_arg->current_conf_mutex = &(s_my_thr.CurrentConfMutex);
                        l_arg->current_conf = &(S_NCM_SERVER->CurrentConf);
                        l_arg->conf = l_config;
                        l_arg->template_conf = S_NCM_SERVER->TemplateNewConf;
                        l_arg->current_interface_status =
                                &(S_NCM_SERVER->CurrentInterfaceStatusList);
                        l_arg->main_thr = &s_my_thr;
                        l_arg->dhcp_retry = S_NCM_SERVER->DHCPRetry;
                        l_arg->dhcp_wait_time = S_NCM_SERVER->DHCPWait;
                        l_arg->pppd_wait_time = S_NCM_SERVER->PPPDWait;
                        l_resp_ipc.data.apply_conf_resp.rtn_status =
                                ncm_server_apply_start(
                                        l_arg,
                                        &(s_my_thr.thr_ctx),
                                        &S_NCM_SERVER->ApplyThr);
                        if (!SYSTEM_STATUS_IS_OK(l_resp_ipc.data.apply_conf_resp.rtn_status))
                        {
                            NCM_LOG_ERROR(("Failed to start the application of configuration: %#lx.",
                                        l_resp_ipc.data.apply_conf_resp.rtn_status));
                            S_NCM_SERVER->ApplyThr = NULL;
                            memset(l_arg, 0, sizeof(*l_arg));
                            NCM_SERVER_FREE(l_arg);
                            l_arg = NULL;
                        }
                        /*
                         * The l_arg will freed by the main function
                         * of the NCM_SERVER_APPLY_THREAD.
                         */
                    }
                }
                else
                {
                    NCM_LOG_ERROR(("The Current is locked/opened by another client."));
                    /* Unlock the mutex */
                    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
                    l_resp_ipc.data.apply_conf_resp.rtn_status =
                        NCM_STATUS_CONFIG_BUSY;
                }
            }
            if ((msg_ipc->conn != NCM_SERVER_IPC_HANDLE) ||
                (msg_ipc->session_id != NCM_SERVER_SESSION_ID))
            {
                NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                        msg_ipc->conn,
                                        msg_ipc->session_id,
                                        &l_resp_ipc);
            }
            else
            {
                NCM_LOG_INFO(("Don't answer to the server (Active apply)."));
                l_st = NCM_STATUS_OK;
            }
            break;
        }
        case CLOSE_CONF:
        {
            NCM_Configuration_t l_config_name = NCM_CONFIG_UNDEF;

            NCM_LOG_INFO(("received CLOSE_CONF"));

            l_resp_ipc.type = CLOSE_CONF_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.close_conf_resp.rtn_status =
                    l_st;
            }
            else
            {
                /* As we close it, set the l_config to null */
                l_config = NULL;
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.close_conf_resp.rtn_status =
                    ncm_server_network_conf_close(
                            S_NCM_SERVER->OpenedConfList,
                            S_NCM_SERVER->CurrentConf,
                            msg_ipc->conn,
                            msg_ipc->session_id,
                            &l_config_name);

                if (S_NCM_SERVER->CurrentConf == NULL)
                {
                    NCM_LOG_INFO(("Try to get the current conf."));
                    l_ret = NCM_SERVER_GetCurrentConf(
                                    s_my_thr.main_ctx,
                                    &(S_NCM_SERVER->CurrentInterfaceStatusList),
                                    &(S_NCM_SERVER->CurrentConf));
                }
                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            if ((msg_ipc->conn != NCM_SERVER_IPC_HANDLE) ||
                (msg_ipc->session_id != NCM_SERVER_SESSION_ID))
            {
                NCM_SESSION_Event_t l_event;

                NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                        msg_ipc->conn,
                                        msg_ipc->session_id,
                                        &l_resp_ipc);

                l_event.events = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE;
                l_event.ncm_event_u.config = l_config_name;
                l_st = ncm_server_event_send_notifications(
                            &l_event,
                            s_my_thr.ipc);
                if ( !SYSTEM_STATUS_IS_OK(l_st) )
                {
                    NCM_LOG_ERROR(("Failed to send notification about event "
                                "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE: %#lx.",
                                l_st));
                }
                else
                {
                    NCM_LOG_INFO(("Sending event "
                                "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE."));
                }
            }
            else
            {
                NCM_LOG_INFO(("Don't answer to the server (Active apply)."));
                l_st = NCM_STATUS_OK;
            }
            break;
        }
        case IF_GET_HWADDR:
        {
            NCM_LOG_INFO(("received IF_GET_HWADDR if_name=\"%s\"",
                        msg_ipc->msg.data.if_get_hwaddr.if_name));
            l_resp_ipc.type = IF_GET_HWADDR_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_get_hwaddr_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_get_hwaddr_resp.rtn_status =
                        ncm_server_interface_get_hw_address(
                            &(l_resp_ipc.data.if_get_hwaddr_resp.if_hwaddr),
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            &(msg_ipc->msg.data.if_get_hwaddr.if_name[0]));
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_TRSP_PHYS_STAT:
        {
            NCM_LOG_INFO(("received IF_GET_TRSP_PHYS_STAT if_name=\"%s\"",
                        msg_ipc->msg.data.if_get_tr_ph_st.if_name));

            l_resp_ipc.type = IF_GET_TRSP_PHYS_STAT_RESP;
            l_resp_ipc.data.if_get_tr_ph_st_resp.rtn_status =
                        ncm_server_interface_get_media_status(
                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                &(msg_ipc->msg.data.if_get_tr_ph_st.if_name[0]),
                                &(l_resp_ipc.data.if_get_tr_ph_st_resp.if_phys_set),
                                &(l_resp_ipc.data.if_get_tr_ph_st_resp.if_phys_carr));

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_RESET_STATS:
        {
            NCM_LOG_INFO(("received IF_RESET_STATS if_name=\"%s\"",
                        msg_ipc->msg.data.if_reset_stats.if_name));
            l_resp_ipc.type = IF_RESET_STATS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_reset_stats_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_reset_stats_resp.rtn_status =
                    ncm_server_interface_stats_reset_in_conf(
                            l_config->InterfaceList,
                            &(msg_ipc->msg.data.if_reset_stats.if_name[0]),
                            l_config->ConfName);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_STATS:
        {
            NCM_LOG_INFO(("received IF_GET_STATS if_name=\"%s\"",
                        msg_ipc->msg.data.if_get_stats.if_name));
            l_resp_ipc.type = IF_GET_STATS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_get_stats_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.if_get_stats_resp.rtn_status =
                    ncm_server_interface_stats_get_in_conf(
                            &(l_resp_ipc.data.if_get_stats_resp.if_stats),
                            &(msg_ipc->msg.data.if_get_stats.if_name[0]),
                            l_config->InterfaceList,
                            l_config->ConfName);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                            msg_ipc->conn,
                                            msg_ipc->session_id,
                                            &l_resp_ipc);
            break;
        }
        case IF_SET_FLAGS:
        {
            NCM_LOG_INFO(("received IF_SET_FLAGS if_name=\"%s\" if_flags=%#x",
                        msg_ipc->msg.data.if_set_flags.if_name,
                        msg_ipc->msg.data.if_set_flags.if_flags));
            l_resp_ipc.type = IF_SET_FLAGS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_set_flags_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_set_flags_resp.rtn_status =
                        ncm_server_conf_interface_set_flags(
                                &l_config->InterfaceList,
                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                msg_ipc->msg.data.if_set_flags.if_name,
                                msg_ipc->msg.data.if_set_flags.if_flags,
                                s_my_thr.main_ctx);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_FLAGS:
        {
            NCM_LOG_INFO(("received IF_GET_FLAGS if_name=\"%s\"",
                        msg_ipc->msg.data.if_get_flags.if_name));
            l_resp_ipc.type = IF_GET_FLAGS_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_get_flags_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.if_get_flags_resp.rtn_status =
                        ncm_server_conf_interface_get_flags(
                                l_config->InterfaceList,
                                msg_ipc->msg.data.if_get_flags.if_name,
                                &(l_resp_ipc.data.if_get_flags_resp.if_flags));

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_SET_MTU:
        {
            NCM_LOG_INFO(("received IF_SET_MTU if_name=\"%s\" MTU=%u",
                        msg_ipc->msg.data.if_set_mtu.if_name,
                        msg_ipc->msg.data.if_set_mtu.if_mtu));
            l_resp_ipc.type = IF_SET_MTU_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_set_mtu_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.if_set_mtu_resp.rtn_status =
                    ncm_server_interface_MTU_set_in_conf(
                            msg_ipc->msg.data.if_set_mtu.if_mtu,
                            l_config->InterfaceList,
                            &(msg_ipc->msg.data.if_set_mtu.if_name[0]));
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_MTU:
        {
            NCM_LOG_INFO(("received IF_GET_MTU if_name=\"%s\"",
                        msg_ipc->msg.data.if_get_mtu.if_name));
            l_resp_ipc.type = IF_GET_MTU_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.if_get_mtu_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.if_get_mtu_resp.rtn_status =
                    ncm_server_interface_MTU_get_in_conf(
                            &(l_resp_ipc.data.if_get_mtu_resp.if_mtu),
                            l_config->InterfaceList,
                            &(msg_ipc->msg.data.if_get_mtu.if_name[0]));

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case MONITOR_EVENTS:
        {
            ncm_server_event_subscriber l_event_subscriber = NCM_SERVER_EVENT_INVALID_SUBSCRIBER;

            NCM_LOG_INFO(("received MONITOR_EVENTS evt.type: \"%s\"",
                    ncm_common_event_itos(msg_ipc->msg.data.monitor_evt.evt.events)));

            ncm_server_event_init_and_fill_subscriber(
                    &l_event_subscriber,
                    msg_ipc->session_id,
                    msg_ipc->conn,
                    NULL,
                    NULL);

            l_resp_ipc.type = MONITOR_EVENTS_RESP;

            l_resp_ipc.data.monitor_evt_resp.rtn_status  =
                ncm_server_event_check_type_and_subscribe(
                    &(msg_ipc->msg.data.monitor_evt.evt),
                    &l_event_subscriber,
                    S_NCM_SERVER->CurrentInterfaceStatusList,
                    &l_timeout,
                    0, /* S_NCM_SERVER->EthCablePeriod, */
                    s_my_thr.main_ctx);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);

            if (SYSTEM_STATUS_IS_OK(l_resp_ipc.data.monitor_evt_resp.rtn_status))
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_st = ncm_server_event_send_notif_if_true(
                                s_my_thr.ipc,
                                &l_event_subscriber,
                                &msg_ipc->msg.data.monitor_evt.evt,
                                S_NCM_SERVER->CurrentConf,
                                S_NCM_SERVER->CurrentInterfaceStatusList);
                if ( !SYSTEM_STATUS_IS_OK(l_st) )
                {
                    NCM_LOG_ERROR(("Failed to send notif if true: %#lx.",
                                l_st));
                }

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            break;
        }
        case NO_MONITOR_EVENTS:
        {
            ncm_server_event_subscriber l_event_subscriber = NCM_SERVER_EVENT_INVALID_SUBSCRIBER;

            NCM_LOG_INFO(("received NO_MONITOR_EVENTS evt.type: %#x",
                        msg_ipc->msg.data.monitor_evt.evt.events));

            ncm_server_event_init_and_fill_subscriber(
                    &l_event_subscriber,
                    msg_ipc->session_id,
                    msg_ipc->conn,
                    NULL,
                    NULL);

            l_resp_ipc.type = NO_MONITOR_EVENTS_RESP;

            l_resp_ipc.data.monitor_evt_resp.rtn_status  =
                ncm_server_event_find_and_unsubscribe(
                    &(msg_ipc->msg.data.monitor_evt.evt),
                    &l_event_subscriber,
                    S_NCM_SERVER->CurrentInterfaceStatusList);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case PPP_OPEN:
        {
            NCM_LOG_INFO(("ncm_main received PPP_OPEN nb_phones=%d ",
                msg_ipc->msg.data.ppp_open.nb_phone_nb));
            l_resp_ipc.type = PPP_OPEN_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.ppp_open_resp.rtn_status =
                    l_st;
            }
            else
            {
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.ppp_open_resp.rtn_status =
                    ncm_server_network_conf_ppp_open(
                            l_config,
                            S_NCM_SERVER->CurrentConf,
                            &(msg_ipc->msg.data.ppp_open));

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case PPP_GET_OPT:
        {
            NCM_LOG_INFO(("ncm_main received PPP_GET_OPT"));
            l_resp_ipc.type = PPP_GET_OPT_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.ppp_get_opt_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.ppp_get_opt_resp.rtn_status =
                    ncm_server_network_conf_ppp_get_options(
                            l_config->StateFlags,
                            l_resp_ipc.data.ppp_get_opt_resp.if_name,
                            &(l_resp_ipc.data.ppp_get_opt_resp.MTU),
                            &(l_resp_ipc.data.ppp_get_opt_resp.MRU),
                            l_resp_ipc.data.ppp_get_opt_resp.local_address,
                            l_resp_ipc.data.ppp_get_opt_resp.peer_address,
                            l_resp_ipc.data.ppp_get_opt_resp.default_gateway,
                            l_resp_ipc.data.ppp_get_opt_resp.primary_dns,
                            l_resp_ipc.data.ppp_get_opt_resp.secondary_dns);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case PPP_CLOSE:
        {
            NCM_LOG_INFO(("ncm_main received PPP_CLOSE if_name=\"%s\"",
                msg_ipc->msg.data.ppp_close.if_name));
            l_resp_ipc.type = PPP_CLOSE_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.ppp_close_resp.rtn_status =
                    l_st;
            }
            else
            {
                l_resp_ipc.data.ppp_close_resp.rtn_status =
                    ncm_server_network_conf_ppp_close(
                            l_config,
                            msg_ipc->msg.data.ppp_close.if_name);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case PPP_DIAL_TYPE_SET:
        {
            NCM_LOG_INFO(("ncm_main received PPP_DIAL_TYPE_SET with type %u",
                        msg_ipc->msg.data.ppp_dial_type_set.dial_type));
            l_resp_ipc.type = PPP_DIAL_TYPE_SET_RESP;
            l_resp_ipc.data.ppp_dial_type_set_resp.rtn_status =
                    ncm_server_ppp_dial_type_set(
                            msg_ipc->msg.data.ppp_dial_type_set.dial_type);
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case PPP_DIAL_TYPE_GET:
        {
            NCM_LOG_INFO(("ncm_main received PPP_DIAL_TYPE_GET"));
            l_resp_ipc.type = PPP_DIAL_TYPE_GET_RESP;
            l_resp_ipc.data.ppp_dial_type_get_resp.rtn_status =
                    ncm_server_ppp_dial_type_get(
                            &l_resp_ipc.data.ppp_dial_type_get_resp.dial_type);
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case PPP_DIAL_PREFIX_SET:
        {
            NCM_LOG_INFO(("ncm_main received PPP_DIAL_PREFIX_SET with prefix \"%s\"",
                        msg_ipc->msg.data.ppp_dial_prefix_set.dial_prefix));
            l_resp_ipc.type = PPP_DIAL_PREFIX_SET_RESP;
            l_resp_ipc.data.ppp_dial_prefix_set_resp.rtn_status =
                    ncm_server_ppp_dial_prefix_set(
                            msg_ipc->msg.data.ppp_dial_prefix_set.dial_prefix);
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case PPP_DIAL_PREFIX_GET:
        {
            NCM_LOG_INFO(("ncm_main received PPP_DIAL_PREFIX_GET"));
            l_resp_ipc.type = PPP_DIAL_PREFIX_GET_RESP;
            l_resp_ipc.data.ppp_dial_prefix_get_resp.rtn_status =
                    ncm_server_ppp_dial_prefix_get(
                            l_resp_ipc.data.ppp_dial_prefix_get_resp.dial_prefix);
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case ABORT_APPLY:
        {
            NCM_LOG_INFO(("ncm_main received ABORT_APPLY \"%s\"",
                        ((l_config!=NULL)?NCM_COMMON_TRANSLATE_CONF_TO_STRING(l_config->ConfName):"NOT FOUND")));

            /*
             * Before, lock the current mutex to avoid
             * that the conf is updated
             * when the check is reading it.
             */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_st = NCM_STATUS_NO_CONFIG;

            if (S_NCM_SERVER->CurrentConf != NULL)
            {
                if ((S_NCM_SERVER->CurrentConf->ClientIPCID
                                == msg_ipc->conn) &&
                    (S_NCM_SERVER->CurrentConf->ClientSessionID
                                == msg_ipc->session_id) &&
                    (S_NCM_SERVER->ApplyThr != NULL))
                {
                    NCM_LOG_INFO(("Apply ongoing by Client (IPCID = %#lx and SessionID = %#lx)",
                                  S_NCM_SERVER->CurrentConf->ClientIPCID,
                                  S_NCM_SERVER->CurrentConf->ClientSessionID));

                    l_st = ncm_server_main_abort_apply();
                }
            }

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.type = ABORT_APPLY_RESP;
            l_resp_ipc.data.abort_apply_resp.rtn_status = l_st;

            NCM_SERVER_MAIN_SEND_ANSWER(   s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case UPTIME_GET:
        {
            NCM_LOG_INFO(("received UPTIME_GET filter=%x", msg_ipc->msg.data.uptime_get.filter));
            l_resp_ipc.type = UPTIME_GET_RESP;
            l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_FAILURE;

            if (gettimeofday(&l_actual_time, NULL)!= 0)
            {
#ifndef DIAG_RELEASE
                char *l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                if (l_err_msg == NULL)
                {
                    NCM_LOG_ERROR(("Failed to retrieve actual time with errno: %#x.",
                                 errno));
                    NCM_LOG_ERROR(("Failed to allocate the error "
                                 "message string."));
                }
                else
                {
                    memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                    (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                    NCM_LOG_ERROR(("Failed to retrieve actual time with error: %#x %s.",
                            errno, l_err_msg));
                    NCM_SERVER_FREE(l_err_msg);
                }
#endif /* DIAG_RELEASE */
                l_resp_ipc.data.uptime_get_resp.uptime = 0U;
            }
            else
            {
                if(msg_ipc->msg.data.uptime_get.filter == NCM_SESSION_UPTIME_ETHERNET_CABLE)
                {

                    ncm_server_interface_status *ll_if_status = ncm_server_interface_status_list_search_by_name(
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.uptime_get.if_name);

                    if(ll_if_status == NULL)
                    {
                        NCM_LOG_ERROR(("Interface name unknown: %s", msg_ipc->msg.data.uptime_get.if_name));
                        l_resp_ipc.data.uptime_get_resp.uptime = 0U;
                        l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_NO_INTERFACE;
                    }
                    else if(ll_if_status->Uptime != 0U)
                    {
                        l_resp_ipc.data.uptime_get_resp.uptime = (uint32_t)l_actual_time.tv_sec - ll_if_status->Uptime;
                        l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_OK;
                    }
                    else
                    {
                        l_resp_ipc.data.uptime_get_resp.uptime = 0U;
                        l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_OK;
                    }
                }
                else if(msg_ipc->msg.data.uptime_get.filter == NCM_SESSION_UPTIME_GLOBAL_NETWORK)
                {
                    l_global_net_start_time = ncm_server_event_get_uptime(NCM_SESSION_UPTIME_GLOBAL_NETWORK);
                    if(l_global_net_start_time != 0U){
                        l_resp_ipc.data.uptime_get_resp.uptime = (uint32_t)l_actual_time.tv_sec
                                                               - l_global_net_start_time;
                        l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_OK;
                    }
                    else
                    {
                        l_resp_ipc.data.uptime_get_resp.uptime = 0U;
                        l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_OK;
                    }
                }
                else if(msg_ipc->msg.data.uptime_get.filter == NCM_SESSION_UPTIME_GLOBAL_NETWORK_IPv6)
                {
                    l_global_net_start_time = ncm_server_event_get_uptime(NCM_SESSION_UPTIME_GLOBAL_NETWORK_IPv6);
                    if(l_global_net_start_time != 0U)
                    {
                        l_resp_ipc.data.uptime_get_resp.uptime = (uint32_t)l_actual_time.tv_sec
                                - l_global_net_start_time;
                        l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_OK;
                    }
                    else
                    {
                        l_resp_ipc.data.uptime_get_resp.uptime = 0U;
                        l_resp_ipc.data.uptime_get_resp.rtn_status = NCM_STATUS_OK;
                    }
                }
                else
                {
                    l_resp_ipc.data.uptime_get_resp.uptime = 0U;
                    NCM_LOG_ERROR(("Unknown uptime filter value: %x", msg_ipc->msg.data.uptime_get.filter));
                }
            }
            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case IF_GET_NB_INTERFACES:
        {
            NCM_LOG_INFO(("ncm_main received IF_GET_NB_INTERFACES type = #%x accessMethodFilter = #%x",
                    msg_ipc->msg.data.if_get_nb_interf.if_type,
                    msg_ipc->msg.data.if_get_nb_interf.filter));
            l_resp_ipc.type = IF_GET_NB_INTERFACES_RESP;

            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.if_get_nb_interf_resp.rtn_status =
                    ncm_server_interface_status_list_get_nb(
                            S_NCM_SERVER->CurrentConf->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.if_get_nb_interf.if_type,
                            msg_ipc->msg.data.if_get_nb_interf.filter,
                            &(l_resp_ipc.data.if_get_nb_interf_resp.nb_interfaces));

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_INTERFACE:
        {
            ncm_server_interface_status *l_if_status = NULL;

            NCM_LOG_INFO(("ncm_main received IF_GET_INTERFACE index=%d",
                msg_ipc->msg.data.if_get_interf.if_index));
            l_resp_ipc.type = IF_GET_INTERFACE_RESP;

            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_if_status = (ncm_server_interface_status *)(void *)
                ncm_server_interface_status_get_by_index(
                        S_NCM_SERVER->CurrentConf->InterfaceList,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.if_get_interf.if_type,
                        msg_ipc->msg.data.if_get_interf.filter,
                        msg_ipc->msg.data.if_get_interf.if_index);

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            if (l_if_status != NULL)
            {
                NCM_Interface_t *l_interf =
                    &(l_resp_ipc.data.if_get_interf_resp.interface);

                memset(l_interf, 0 , sizeof(NCM_Interface_t));

                strncpy(l_interf->name, l_if_status->Name, sizeof(NCM_IF_Name_t));
                l_interf->type = l_if_status->type;
                l_interf->accessMethod = l_if_status->accessMethod;
                l_resp_ipc.data.if_get_interf_resp.rtn_status = NCM_STATUS_OK;
            }
            else
            {
                l_resp_ipc.data.if_get_interf_resp.rtn_status = NCM_STATUS_NO_INTERFACE;
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_INTERFACE_BY_NAME:
        {
            ncm_server_interface_status *l_if_status = NULL;

            NCM_LOG_INFO(("ncm_main received IF_GET_INTERFACE_BY_NAME if_name=\"%s\"",
                msg_ipc->msg.data.if_get_interf_by_name.if_name));
            l_resp_ipc.type = IF_GET_INTERFACE_BY_NAME_RESP;

            l_if_status = ncm_server_interface_status_list_search_by_name(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.if_get_interf_by_name.if_name);
            if (l_if_status != NULL)
            {
                NCM_Interface_t *l_interf =
                    &(l_resp_ipc.data.if_get_interf_by_name_resp.interface);

                memset(l_interf, 0 , sizeof(NCM_Interface_t));

                strncpy(l_interf->name, l_if_status->Name, sizeof(NCM_IF_Name_t));
                l_interf->type = l_if_status->type;
                l_interf->accessMethod = l_if_status->accessMethod;
                l_resp_ipc.data.if_get_interf_by_name_resp.rtn_status = NCM_STATUS_OK;
            }
            else
            {
                l_resp_ipc.data.if_get_interf_by_name_resp.rtn_status = NCM_STATUS_NO_INTERFACE;
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_DEFAULT_LAN_INTERFACE:
        {
            ncm_server_interface_status *l_if_status = NULL;
            NCM_IF_Name_t l_if_name;
            NCM_LOG_INFO(("ncm_main received IF_GET_DEFAULT_LAN_INTERFACE"));
            l_resp_ipc.type = IF_GET_DEFAULT_LAN_INTERFACE_RESP;

            memset(l_if_name, 0, sizeof(l_if_name));

            l_resp_ipc.data.if_get_dfl_lan_interf_resp.rtn_status =
                    ncm_server_main_get_default_lan_interface(l_if_name);

            if (!SYSTEM_STATUS_IS_OK(l_resp_ipc.data.if_get_dfl_lan_interf_resp.rtn_status))
            {
                NCM_LOG_ERROR(("Unable to retrieve name of default LAN Interface: %#x.",
                            l_resp_ipc.data.if_get_dfl_lan_interf_resp.rtn_status));
            }
            else
            {
                l_if_status = ncm_server_interface_status_list_search_by_name(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        l_if_name);
                if (NULL == l_if_status)
                {
                    NCM_LOG_ERROR(("Unable to retrieve default LAN Interface \"%s\".",
                            l_if_name));
                    l_resp_ipc.data.if_get_dfl_lan_interf_resp.rtn_status = NCM_STATUS_NO_INTERFACE;
                }
                else
                {
                    NCM_Interface_t *l_interf =
                        &(l_resp_ipc.data.if_get_dfl_lan_interf_resp.interface);

                    memset(l_interf, 0 , sizeof(NCM_Interface_t));

                    strncpy(l_interf->name, l_if_status->Name, sizeof(NCM_IF_Name_t));
                    l_interf->type = l_if_status->type;
                    l_interf->accessMethod = l_if_status->accessMethod;
                    l_resp_ipc.data.if_get_dfl_lan_interf_resp.rtn_status = NCM_STATUS_OK;
                }
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_DEFAULT_WAN_INTERFACE:
        {
            ncm_server_interface_status *l_if_status = NULL;
            NCM_IF_Name_t l_if_name;
            NCM_LOG_INFO(("ncm_main received IF_GET_DEFAULT_WAN_INTERFACE"));
            l_resp_ipc.type = IF_GET_DEFAULT_WAN_INTERFACE_RESP;

            memset(l_if_name, 0, sizeof(l_if_name));

            l_resp_ipc.data.if_get_dfl_lan_interf_resp.rtn_status =
                    ncm_server_main_get_default_wan_interface(l_if_name);

            if (!SYSTEM_STATUS_IS_OK(l_resp_ipc.data.if_get_dfl_wan_interf_resp.rtn_status))
            {
                NCM_LOG_ERROR(("Unable to retrieve name of default WAN Interface: %#x.",
                            l_resp_ipc.data.if_get_dfl_wan_interf_resp.rtn_status));
            }
            else
            {
                l_if_status = ncm_server_interface_status_list_search_by_name(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        l_if_name);
                if (NULL == l_if_status)
                {
                    NCM_LOG_ERROR(("Unable to retrieve default WAN Interface \"%s\".",
                            l_if_name));
                    l_resp_ipc.data.if_get_dfl_wan_interf_resp.rtn_status = NCM_STATUS_NO_INTERFACE;
                }
                else
                {
                    NCM_Interface_t *l_interf =
                        &(l_resp_ipc.data.if_get_dfl_wan_interf_resp.interface);

                    memset(l_interf, 0 , sizeof(NCM_Interface_t));

                    strncpy(l_interf->name, l_if_status->Name, sizeof(NCM_IF_Name_t));
                    l_interf->type = l_if_status->type;
                    l_interf->accessMethod = l_if_status->accessMethod;
                    l_resp_ipc.data.if_get_dfl_wan_interf_resp.rtn_status = NCM_STATUS_OK;
                }
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_SET_ENABLED:
        {
            NCM_LOG_INFO(("ncm_main received IF_SET_ENABLED if_name=\"%s\" is_enabled=%d",
                msg_ipc->msg.data.if_set_enabled.if_name,
                msg_ipc->msg.data.if_set_enabled.is_enabled));

            l_resp_ipc.type = IF_SET_ENABLED_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.if_set_enabled_resp.rtn_status = l_st;
            }
            else
            {
                l_resp_ipc.data.if_set_enabled_resp.rtn_status =
                        ncm_server_conf_interface_set_enabled_and_append(
                                &l_config->InterfaceList,
                                msg_ipc->msg.data.if_set_enabled.if_name,
                                msg_ipc->msg.data.if_set_enabled.is_enabled,
                                s_my_thr.main_ctx);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IF_GET_ENABLED:
        {
            NCM_LOG_INFO(("ncm_main received IF_GET_ENABLED if_name=\"%s\"",
                msg_ipc->msg.data.if_get_enabled.if_name));

            l_resp_ipc.type = IF_GET_ENABLED_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.if_get_enabled_resp.rtn_status = l_st;
            }
            else
            {
                l_resp_ipc.data.if_get_enabled_resp.rtn_status =
                        ncm_server_conf_interface_get_enabled(l_config->InterfaceList,
                            msg_ipc->msg.data.if_get_enabled.if_name,
                            &l_resp_ipc.data.if_get_enabled_resp.is_enabled);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IP_GET_GATEWAY:
        {
            NCM_IF_Address_t gwAddress;

            NCM_LOG_INFO(("ncm_main received IP_GET_GATEWAY if_name=\"%s\" filter=%#x",
                msg_ipc->msg.data.ip_get_gateway.if_name,
                msg_ipc->msg.data.ip_get_gateway.filter));
            l_resp_ipc.type = IP_GET_GATEWAY_RESP;

            l_resp_ipc.data.ip_get_gateway_resp.rtn_status =
                ncm_server_ip_get_gateway(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.ip_get_gateway.if_name,
                        &gwAddress,
                        msg_ipc->msg.data.ip_get_gateway.filter);

            ncm_server_util_if_addr_to_sockaddr_storage(
                    &(l_resp_ipc.data.ip_get_gateway_resp.gateway),
                    &gwAddress);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IP_GET_DNS_ADDRESSES:
        {
            NCM_IF_Address_t primaryDNS, secondaryDNS;

            NCM_LOG_INFO(("ncm_main received IP_GET_DNS_ADDRESSES if_name=\"%s\" filter=%#x",
                msg_ipc->msg.data.ip_get_dns_addresses.if_name,
                msg_ipc->msg.data.ip_get_dns_addresses.filter));
            l_resp_ipc.type = IP_GET_DNS_ADDRESSES_RESP;

            l_resp_ipc.data.ip_get_dns_addresses_resp.rtn_status =
                ncm_server_ip_get_dns_addresses(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.ip_get_dns_addresses.if_name,
                        &primaryDNS, &secondaryDNS,
                        msg_ipc->msg.data.ip_get_dns_addresses.filter);

            ncm_server_util_if_addr_to_sockaddr_storage(
                    &l_resp_ipc.data.ip_get_dns_addresses_resp.primary_dns,
                    &primaryDNS);
            ncm_server_util_if_addr_to_sockaddr_storage(
                    &l_resp_ipc.data.ip_get_dns_addresses_resp.secondary_dns,
                    &secondaryDNS);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case IP_GET_ADDRESSING_TYPE:
        {
            NCM_LOG_INFO(("ncm_main received IP_GET_ADDRESSING_TYPE if_name=\"%s\"",
                msg_ipc->msg.data.ip_get_addressing_type.if_name));
            l_resp_ipc.type = IP_GET_ADDRESSING_TYPE_RESP;

            l_resp_ipc.data.ip_get_addressing_type_resp.rtn_status =
                ncm_server_ip_get_addressing_type(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.ip_get_addressing_type.if_name,
                        &l_resp_ipc.data.ip_get_addressing_type_resp.addressingType);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case CL_GET_STATE:
        {
            NCM_LOG_INFO(("ncm_main received CL_GET_STATE if_name=\"%s\"",
                msg_ipc->msg.data.cl_get_state.if_name));
            l_resp_ipc.type = CL_GET_STATE_RESP;

            l_resp_ipc.data.cl_get_state_resp.rtn_status =
                ncm_server_cablelink_get_state(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.cl_get_state.if_name,
                        &l_resp_ipc.data.cl_get_state_resp.state);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case CL_GET_INFO:
        {
            NCM_LOG_INFO(("ncm_main received CL_GET_INFO if_name=\"%s\"",
                msg_ipc->msg.data.cl_get_info.if_name));
            l_resp_ipc.type = CL_GET_INFO_RESP;

            l_resp_ipc.data.cl_get_info_resp.rtn_status =
                ncm_server_cablelink_get_info(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.cl_get_info.if_name,
                        &l_resp_ipc.data.cl_get_info_resp.info);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case CL_GET_SCAN_STATUS:
        {
            NCM_LOG_INFO(("ncm_main received CL_GET_SCAN_STATUS if_name=\"%s\"",
                msg_ipc->msg.data.cl_get_scan_status.if_name));
            l_resp_ipc.type = CL_GET_SCAN_STATUS_RESP;

            l_resp_ipc.data.cl_get_scan_status_resp.rtn_status =
                ncm_server_cablelink_get_scan_status(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.cl_get_scan_status.if_name,
                        &l_resp_ipc.data.cl_get_scan_status_resp.scan_status);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case CL_SET_SCAN_FREQ:
        {
            NCM_LOG_INFO(("ncm_main received CL_SET_SCAN_FREQ if_name=\"%s\"",
                msg_ipc->msg.data.cl_set_scan_freq.if_name));
            l_resp_ipc.type = CL_SET_SCAN_FREQ_RESP;

            /* TODO: PVA - Should be in a conf. */
            l_resp_ipc.data.cl_set_scan_freq_resp.rtn_status =
                    ncm_server_cablelink_set_scan_list(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.cl_set_scan_freq.if_name,
                        msg_ipc->msg.data.cl_set_scan_freq.freq,
                        msg_ipc->msg.data.cl_set_scan_freq.nb_freq);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WANIP_GET_CONNECTION_STATUS:
        {
            NCM_LOG_INFO(("ncm_main received WANIP_GET_CONNECTION_STATUS if_name=\"%s\"",
                msg_ipc->msg.data.wanip_get_conn_status.if_name));
            l_resp_ipc.type = WANIP_GET_CONNECTION_STATUS_RESP;

            l_resp_ipc.data.wanip_get_conn_status_resp.rtn_status =
                    ncm_server_wanip_get_connection_status(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wanip_get_conn_status.if_name,
                        &l_resp_ipc.data.wanip_get_conn_status_resp.conn_status);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WANIP_GET_LAST_CONNECTION_ERROR:
        {
            NCM_LOG_INFO(("ncm_main received WANIP_GET_LAST_CONNECTION_ERROR if_name=\"%s\"",
                msg_ipc->msg.data.wanip_get_last_conn_error.if_name));
            l_resp_ipc.type = WANIP_GET_LAST_CONNECTION_ERROR_RESP;

            l_resp_ipc.data.wanip_get_conn_status_resp.rtn_status =
                    ncm_server_wanip_get_last_connection_error(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wanip_get_last_conn_error.if_name,
                        &l_resp_ipc.data.wanip_get_last_conn_error_resp.last_error);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_GET_CAPABILITIES:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_GET_CAPABILITIES if_name=\"%s\"",
                msg_ipc->msg.data.wifi_get_capabilities.if_name));
            l_resp_ipc.type = WIFI_GET_CAPABILITIES_RESP;

            l_resp_ipc.data.wifi_get_capabilities_resp.rtn_status =
                    ncm_server_wifi_get_capabilities(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_get_capabilities.if_name,
                        &l_resp_ipc.data.wifi_get_capabilities_resp.capabilites);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_INTERFACE_GET_CONFIG:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_INTERFACE_GET_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.wifi_interface_get_config.if_name));
            l_resp_ipc.type = WIFI_INTERFACE_GET_CONFIG_RESP;

            l_resp_ipc.data.wifi_interface_get_config_resp.rtn_status =
                    ncm_server_wifi_interface_get_config(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_interface_get_config.if_name,
                        &l_resp_ipc.data.wifi_interface_get_config_resp.interfaceConfig);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }

        case WIFI_RESET_DEFAULT_CONFIG:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_RESET_DEFAULT_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.wifi_reset_config.if_name));
            l_resp_ipc.type = WIFI_RESET_DEFAULT_CONFIG_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_reset_config_resp.rtn_status = l_st;

            }
            else
            {
                l_resp_ipc.data.wifi_reset_config_resp.rtn_status =
                        ncm_server_wifi_reset_default_settings(
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_reset_config.if_name);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_SCAN_REQUEST:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_SCAN_REQUEST if_name=\"%s\" band = %#x",
                msg_ipc->msg.data.wifi_scan_request.if_name,
                msg_ipc->msg.data.wifi_scan_request.band));
            l_resp_ipc.type = WIFI_SCAN_REQUEST_RESP;

            l_resp_ipc.data.wifi_scan_request_resp.rtn_status =
                    ncm_server_wifi_scan_request(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_scan_request.if_name,
                        msg_ipc->msg.data.wifi_scan_request.band);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_ABORT_SCAN_REQUEST:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_ABORT_SCAN_REQUEST if_name = \"%s\"",
                msg_ipc->msg.data.wifi_abort_scan_request.if_name));
            l_resp_ipc.type = WIFI_ABORT_SCAN_REQUEST_RESP;

            l_resp_ipc.data.wifi_abort_scan_request_resp.rtn_status =
                    ncm_server_wifi_abort_scan_request(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_abort_scan_request.if_name);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_SCAN_RETRIEVE_RESULTS:
        {
            /*SYSTEM_STATUS l_ret = NCM_STATUS_OK;*/
            ncm_ipc_msg_wifi_scan_retrieve_results_resp_t * l_resp_data = &l_resp_ipc.data.wifi_scan_retrieve_results_resp;
            uint32_t l_i = 0U;
            uint32_t l_numScanInfoReturned = 0U, l_local_max = 0U;

            NCM_LOG_INFO(("ncm_main received WIFI_SCAN_RETRIEVE_RESULTS if_name = \"%s\" numScanInfo = %u",
                msg_ipc->msg.data.wifi_scan_retrieve_results.if_name,
                msg_ipc->msg.data.wifi_scan_retrieve_results.numScanInfo));
            l_resp_ipc.type = WIFI_SCAN_RETRIEVE_RESULTS_RESP;

            /* Retrieve the number of scan info entries from Wifi Interface*/
            l_ret = ncm_server_wifi_get_num_scan_result_entries(
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_scan_retrieve_results.if_name,
                            &l_numScanInfoReturned);

            /* Get the min from the two max */
            l_local_max = NCM_COMMON_MIN(msg_ipc->msg.data.wifi_scan_retrieve_results.numScanInfo, l_numScanInfoReturned);

            if ((l_ret != NCM_STATUS_OK)
                || (0U == l_local_max))
            {
                l_resp_data->rtn_status = l_ret;
                l_resp_data->numScanInfoReturned = l_numScanInfoReturned;
                l_resp_data->scanInfoIndex = NCM_WIFI_INVALID_DEVICE_INDEX;
            }
            else
            {
                /* Send all the elements upon the client buffer is full.
                 * Stop before sending the last element. */
                for (l_i = 0U; l_i < l_local_max; l_i++)
                {
                    /* Fill the message with the scan info and index. */
                    l_resp_data->rtn_status = 0U;
                    l_resp_data->numScanInfoReturned = NCM_WIFI_INVALID_DEVICE_INDEX;
                    l_resp_data->scanInfoIndex = l_i;

                    l_ret = ncm_server_wifi_scan_retrieve_results(
                                    S_NCM_SERVER->CurrentInterfaceStatusList,
                                    msg_ipc->msg.data.wifi_scan_retrieve_results.if_name,
                                    l_i,
                                    &l_resp_data->scanInfo);


                    if(l_ret != NCM_STATUS_OK)
                    {
                        /* An error occurred. Send a last message with the result. */
                        l_resp_data->rtn_status = l_ret;
                        l_resp_data->numScanInfoReturned = l_numScanInfoReturned;
                        l_resp_data->scanInfoIndex = NCM_WIFI_INVALID_DEVICE_INDEX;
                        break;
                    }
                    else if (l_i < (l_local_max - 1U))
                    {
                        /* send to client the scan info and index with a null return status. */
                        NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
                    }
                    else {
                        /* special case for the last scan info: if no overflow of the array, send NCM_STATUS_OK */
                        l_resp_data->rtn_status =
                                (msg_ipc->msg.data.wifi_scan_retrieve_results.numScanInfo >= l_numScanInfoReturned ) ? NCM_STATUS_OK : NCM_STATUS_OVERFLOW;
                        l_resp_data->numScanInfoReturned = l_numScanInfoReturned;
                    }

#ifdef NETWORK_GATEWAY_INTERFACE /* Only startup the automatic scan on NGI WiFi interface. */
                    /* CQ1013606: reschedule the wifi scan. */
                    l_st = ncm_server_wifi_start_auto_scan(
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_scan_retrieve_results.if_name);
                    if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                        NCM_LOG_ERROR(("Failed to restart the periodic Wifi scan for interface \"%s\": %#lx.",
                                msg_ipc->msg.data.wifi_scan_retrieve_results.if_name, l_st));
                    }
#endif /* NETWORK_GATEWAY_INTERFACE*/
                }
            }

            /* Send the last message. The returned status and returned nb of entries must be filled.
             * The info may be filled.
             */
            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case WIFI_GET_AP_INFO:
        {
            ncm_ipc_msg_wifi_get_ap_info_resp_t * l_resp_data = &l_resp_ipc.data.wifi_get_ap_info_resp;
            NCM_Wifi_AP_t * l_AP = &(msg_ipc->msg.data.wifi_get_ap_info.AP);

            NCM_LOG_INFO(("ncm_main received WIFI_GET_AP_INFO if_name = \"%s\" BSSID = %02X:%02X:%02X:%02X:%02X:%02X",
                msg_ipc->msg.data.wifi_get_ap_info.if_name,
                l_AP->BSSID.hwaddr[0], l_AP->BSSID.hwaddr[1], l_AP->BSSID.hwaddr[2], l_AP->BSSID.hwaddr[3], l_AP->BSSID.hwaddr[4], l_AP->BSSID.hwaddr[5]));
            l_resp_ipc.type = WIFI_GET_AP_INFO_RESP;

            l_resp_data->rtn_status =
                    ncm_server_wifi_get_access_point_info(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_get_ap_info.if_name,
                        l_AP,
                        &l_resp_data->APInfo);

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case WIFI_SET_CONNECTION_CONFIG:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_SET_CONNECTION_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.wifi_set_connection_config.if_name));
            l_resp_ipc.type = WIFI_SET_CONNECTION_CONFIG_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_set_connection_config_resp.rtn_status = l_st;
            }
            else
            {
#ifdef CQ1011722
                if (NCM_WIFI_ENCRYPTION_WEP64 == msg_ipc->msg.data.wifi_set_connection_config.encryption.encryptionType)
                {
                    NCM_LOG_INFO(("PATCH CQ1011722: Override the WEP64.authAlg from %#x to NCM_WIFI_WEP_AUTH_ALG_OPEN.",
                                msg_ipc->msg.data.wifi_set_connection_config.encryption.u.WEP64.authAlg));
                    msg_ipc->msg.data.wifi_set_connection_config.encryption.u.WEP64.authAlg = NCM_WIFI_WEP_AUTH_ALG_OPEN;
                }
                if (NCM_WIFI_ENCRYPTION_WEP128 == msg_ipc->msg.data.wifi_set_connection_config.encryption.encryptionType)
                {
                    NCM_LOG_INFO(("PATCH CQ1011722: Override the WEP128.authAlg from %#x to NCM_WIFI_WEP_AUTH_ALG_OPEN.",
                                msg_ipc->msg.data.wifi_set_connection_config.encryption.u.WEP128.authAlg));
                    msg_ipc->msg.data.wifi_set_connection_config.encryption.u.WEP128.authAlg = NCM_WIFI_WEP_AUTH_ALG_OPEN;
                }
#endif

                l_resp_ipc.data.wifi_set_connection_config_resp.rtn_status =
                        ncm_server_conf_wifi_set_sta_connection_config(
                            l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_set_connection_config.if_name,
                            &msg_ipc->msg.data.wifi_set_connection_config.AP,
                            &msg_ipc->msg.data.wifi_set_connection_config.encryption,
                            s_my_thr.main_ctx);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_GET_CONNECTION_CONFIG:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_GET_CONNECTION_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.wifi_get_connection_config.if_name));
            l_resp_ipc.type = WIFI_GET_CONNECTION_CONFIG_RESP;

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_get_connection_config_resp.rtn_status = l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.wifi_get_connection_config_resp.rtn_status =
                        ncm_server_conf_wifi_get_sta_connection_config(l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_get_connection_config.if_name,
                            &l_resp_ipc.data.wifi_get_connection_config_resp.AP,
                            &l_resp_ipc.data.wifi_get_connection_config_resp.encryption);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_GET_CONNECTION_STATUS:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_GET_CONNECTION_STATUS if_name=\"%s\"",
                msg_ipc->msg.data.wifi_get_connection_status.if_name));
            l_resp_ipc.type = WIFI_GET_CONNECTION_STATUS_RESP;

            l_resp_ipc.data.wifi_get_connection_status_resp.rtn_status =
                    ncm_server_wifi_get_connection_status(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_get_connection_status.if_name,
                        &l_resp_ipc.data.wifi_get_connection_status_resp.connectionStatus);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);

            break;
        }
        case WIFI_SET_CONNECTION_PASSPHRASE:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_SET_CONNECTION_PASSPHRASE if_name=\"%s\" passphrase\"%s\"",
                msg_ipc->msg.data.wifi_set_connection_passphrase.if_name,
                msg_ipc->msg.data.wifi_set_connection_passphrase.passphrase));
            l_resp_ipc.type = WIFI_SET_CONNECTION_PASSPHRASE_RESP;

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_set_connection_passphrase_resp.rtn_status = l_st;
            }
            else
            {
                l_resp_ipc.data.wifi_set_connection_passphrase_resp.rtn_status =
                        ncm_server_conf_wifi_set_connection_passphrase(
                            l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_set_connection_passphrase.if_name,
                            msg_ipc->msg.data.wifi_set_connection_passphrase.passphrase,
                            s_my_thr.main_ctx);
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case WIFI_GET_CONNECTION_PASSPHRASE:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_GET_CONNECTION_PASSPHRASE if_name=\"%s\"",
                msg_ipc->msg.data.wifi_get_connection_passphrase.if_name));
            l_resp_ipc.type = WIFI_GET_CONNECTION_PASSPHRASE_RESP;

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_get_connection_passphrase_resp.rtn_status = l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.wifi_get_connection_passphrase_resp.rtn_status =
                        ncm_server_conf_wifi_get_connection_passphrase(l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_get_connection_passphrase.if_name,
                            l_resp_ipc.data.wifi_get_connection_passphrase_resp.passphrase);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_POWER_CONTROL:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_POWER_CONTROL if_name=\"%s\"",
                msg_ipc->msg.data.wifi_power_control.if_name));
            l_resp_ipc.type = WIFI_POWER_CONTROL_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_power_control_resp.rtn_status = l_st;
            }
            else
            {
                l_resp_ipc.data.wifi_power_control_resp.rtn_status =
                        ncm_server_conf_wifi_set_interface_power_state(l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_power_control.if_name,
                            msg_ipc->msg.data.wifi_power_control.powerState,
                            s_my_thr.main_ctx);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_POWER_GET_STATE:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_POWER_GET_STATE if_name=\"%s\"",
                msg_ipc->msg.data.wifi_power_get_state.if_name));
            l_resp_ipc.type = WIFI_POWER_GET_STATE_RESP;

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_power_get_state_resp.powerState = l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.wifi_power_get_state_resp.rtn_status =
                        ncm_server_conf_wifi_get_interface_power_state(l_config->InterfaceList,
                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                msg_ipc->msg.data.wifi_power_get_state.if_name,
                                &l_resp_ipc.data.wifi_power_get_state_resp.powerState);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_WPS_INITIATE_REGISTRATION:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_WPS_INITIATE_REGISTRATION if_name=\"%s\"",
                msg_ipc->msg.data.wifi_wps_initiate_registration.if_name));
            l_resp_ipc.type = WIFI_WPS_INITIATE_REGISTRATION_RESP;

            l_resp_ipc.data.wifi_wps_initiate_registration_resp.rtn_status =
                    ncm_server_wifi_wps_initiate_registration(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_wps_initiate_registration.if_name,
                        &msg_ipc->msg.data.wifi_wps_initiate_registration.registerInfoEx);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_WPS_CANCEL_REGISTRATION:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_WPS_CANCEL_REGISTRATION if_name=\"%s\"",
                msg_ipc->msg.data.wifi_wps_cancel_registration.if_name));
            l_resp_ipc.type = WIFI_WPS_CANCEL_REGISTRATION_RESP;

            l_resp_ipc.data.wifi_wps_cancel_registration_resp.rtn_status =
                    ncm_server_wifi_wps_cancel_registration(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_wps_cancel_registration.if_name);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_WPS_GET_CREDENTIALS:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_WPS_GET_CREDENTIALS if_name=\"%s\"",
                msg_ipc->msg.data.wifi_wps_get_credentials.if_name));
            l_resp_ipc.type = WIFI_WPS_GET_CREDENTIALS_RESP;

            l_resp_ipc.data.wifi_wps_get_credentials_resp.rtn_status =
                    ncm_server_wifi_wps_get_credentials(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_wps_get_credentials.if_name,
                        &l_resp_ipc.data.wifi_wps_get_credentials_resp.credentials);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_WPS_GENERATE_DEV_PWD:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_WPS_GENERATE_DEV_PWD if_name=\"%s\"",
                msg_ipc->msg.data.wifi_wps_generate_dev_pwd.if_name));
            l_resp_ipc.type = WIFI_WPS_GENERATE_DEV_PWD_RESP;

            l_resp_ipc.data.wifi_wps_generate_dev_pwd_resp.rtn_status =
                    ncm_server_wifi_wps_generate_dev_pwd(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.wifi_wps_generate_dev_pwd.if_name,
                        &l_resp_ipc.data.wifi_wps_generate_dev_pwd_resp.devicePwd);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_AP_SET_CONFIG:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_AP_SET_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.wifi_ap_set_config.if_name));
            l_resp_ipc.type = WIFI_AP_SET_CONFIG_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_ap_set_config_resp.rtn_status = l_st;
            }
            else
            {
                l_resp_ipc.data.wifi_ap_set_config_resp.rtn_status =
                        ncm_server_conf_wifi_ap_set_config(l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_ap_set_config.if_name,
                            &msg_ipc->msg.data.wifi_ap_set_config.config,
                            s_my_thr.main_ctx);
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_AP_GET_CONFIG:
        {
            NCM_LOG_INFO(("ncm_main received WIFI_AP_GET_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.wifi_ap_get_config.if_name));
            l_resp_ipc.type = WIFI_AP_GET_CONFIG_RESP;

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_ipc.data.wifi_set_connection_config_resp.rtn_status = l_st;
            }
            else
            {
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.wifi_ap_get_config_resp.rtn_status =
                        ncm_server_conf_wifi_ap_get_config(l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_ap_get_config.if_name,
                            &l_resp_ipc.data.wifi_ap_get_config_resp.config);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case WIFI_AP_GET_ASSOCIATED_DEVICES:
        {
            ncm_ipc_msg_wifi_ap_get_associated_devices_resp_t * l_resp_data = &l_resp_ipc.data.wifi_ap_get_associated_devices_resp;
            uint32_t l_i = 0U;
            uint32_t l_numDevicesReturned = 0U, l_local_max = 0U;

            NCM_LOG_INFO(("ncm_main received WIFI_AP_GET_ASSOCIATED_DEVICES if_name = \"%s\" numDevices = %u",
                msg_ipc->msg.data.wifi_ap_get_associated_devices.if_name,
                msg_ipc->msg.data.wifi_ap_get_associated_devices.numDevices));
            l_resp_ipc.type = WIFI_AP_GET_ASSOCIATED_DEVICES_RESP;

            /* Retrieve the number of scan info entries from Wifi Interface*/
            l_ret = ncm_server_wifi_ap_get_num_associated_devices(
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.wifi_ap_get_associated_devices.if_name,
                            &l_numDevicesReturned);

            /* Get the min from the two max */
            l_local_max = NCM_COMMON_MIN(msg_ipc->msg.data.wifi_ap_get_associated_devices.numDevices, l_numDevicesReturned);

            if ((l_ret != NCM_STATUS_OK)
                || (0U == l_local_max))
            {
                l_resp_data->rtn_status = l_ret;
                l_resp_data->numDevicesReturned = l_numDevicesReturned;
                l_resp_data->deviceIndex = NCM_WIFI_INVALID_DEVICE_INDEX;
            }
            else
            {
                /* Send all the elements upon the client buffer is full.
                 * Stop before sending the last element. */
                for (l_i = 0U; l_i < l_local_max; l_i++)
                {
                    /* Fill the message with the scan info and index. */
                    l_resp_data->rtn_status = 0U;
                    l_resp_data->numDevicesReturned = NCM_WIFI_INVALID_DEVICE_INDEX;
                    l_resp_data->deviceIndex = l_i;

                    l_ret = ncm_server_wifi_ap_get_associated_device_addr(
                                    S_NCM_SERVER->CurrentInterfaceStatusList,
                                    msg_ipc->msg.data.wifi_ap_get_associated_devices.if_name,
                                    l_i,
                                    &l_resp_data->addr);


                    if (l_ret != NCM_STATUS_OK)
                    {
                        /* An error occurred. Send a last message with the result. */
                        l_resp_data->rtn_status = l_ret;
                        l_resp_data->numDevicesReturned = l_numDevicesReturned;
                        l_resp_data->deviceIndex = NCM_WIFI_INVALID_DEVICE_INDEX;
                        break;
                    }
                    else if (l_i < (l_local_max - 1U))
                    {
                        /* send to client the scan info and index with a null return status. */
                        NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
                    }
                    else {
                        /* special case for the last scan info: if no overflow of the array, send NCM_STATUS_OK */
                        l_resp_data->rtn_status =
                                (msg_ipc->msg.data.wifi_ap_get_associated_devices.numDevices >= l_numDevicesReturned ) ? NCM_STATUS_OK : NCM_STATUS_OVERFLOW;
                        l_resp_data->numDevicesReturned = l_numDevicesReturned;
                    }
                }
            }

            /* Send the last message. The returned status and returned nb of entries must be filled.
             * The info may be filled.
             */
            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case DHCP_ALG_GET_CAPABILITIES:
        {
            NCM_LOG_INFO(("ncm_main received DHCP_ALG_GET_CAPABILITIES if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_alg_get_capabilities.if_name));
            l_resp_ipc.type = DHCP_ALG_GET_CAPABILITIES_RESP;

            l_resp_ipc.data.dhcp_alg_get_capabilities_resp.rtn_status =
                    ncm_server_dhcp_alg_get_capabilities(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.dhcp_alg_get_capabilities.if_name,
                        &l_resp_ipc.data.dhcp_alg_get_capabilities_resp.capabilities);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DHCP_ALG_GET_INFO:
        {
            NCM_LOG_INFO(("ncm_main received DHCP_ALG_GET_INFO if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_alg_get_info.if_name));
            l_resp_ipc.type = DHCP_ALG_GET_INFO_RESP;

            l_resp_ipc.data.dhcp_alg_get_info_resp.rtn_status =
                    ncm_server_dhcp_alg_get_info(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.dhcp_alg_get_info.if_name,
                        &l_resp_ipc.data.dhcp_alg_get_info_resp.status);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DHCP_ALG_GET_CONFIG:
        {
            ncm_ipc_msg_dhcp_alg_get_config_resp_t * l_resp_data = &l_resp_ipc.data.dhcp_alg_get_config_resp;

            NCM_LOG_INFO(("ncm_main received DHCP_ALG_GET_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_alg_get_config.if_name));
            l_resp_ipc.type = DHCP_ALG_GET_CONFIG_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
#if 0 /* CQ897657: Does not work sometimes. */
            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_data->rtn_status = ncm_server_conf_dhcp_alg_get_config(
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        l_config->InterfaceList,
                        msg_ipc->msg.data.dhcp_alg_get_config.if_name,
                            &l_resp_data->config);

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
#else
            l_resp_ipc.data.dhcp_alg_get_config_resp.rtn_status =
                        ncm_server_dhcp_alg_get_config(NCM_SESSION_ILLEGAL_HANDLE,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.dhcp_alg_get_config.if_name,
                            &l_resp_ipc.data.dhcp_alg_get_config_resp.config);
#endif
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case DHCP_ALG_SET_CONFIG:
        {
            ncm_ipc_msg_dhcp_alg_set_config_resp_t * l_resp_data = &l_resp_ipc.data.dhcp_alg_set_config_resp;

            NCM_LOG_INFO(("ncm_main received DHCP_ALG_SET_CONFIG if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_alg_set_config.if_name));
            l_resp_ipc.type = DHCP_ALG_SET_CONFIG_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
#if 1
                l_resp_data->rtn_status = ncm_server_conf_dhcp_alg_set_config(
                                l_config->InterfaceList,
                                msg_ipc->msg.data.dhcp_alg_set_config.if_name,
                                &msg_ipc->msg.data.dhcp_alg_set_config.config,
                                s_my_thr.main_ctx);  /* CQ897657 */
#else
                l_resp_ipc.data.dhcp_alg_set_config_resp.rtn_status =
                        ncm_server_dhcp_alg_set_config(NCM_SESSION_ILLEGAL_HANDLE,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.dhcp_alg_set_config.if_name,
                            &msg_ipc->msg.data.dhcp_alg_set_config.config);
#endif
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);

            break;
        }
        case DHCP_ALG_INITIATE_SEARCH:
        {
            NCM_LOG_INFO(("ncm_main received DHCP_ALG_INITIATE_SEARCH if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_alg_initiate_search.if_name));
            l_resp_ipc.type = DHCP_ALG_INITIATE_SEARCH_RESP;

            l_resp_ipc.data.dhcp_alg_initiate_search_resp.rtn_status =
                    ncm_server_dhcp_alg_initiate_search(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.dhcp_alg_initiate_search.if_name,
                        msg_ipc->msg.data.dhcp_alg_initiate_search.numInterfaces,
                        &msg_ipc->msg.data.dhcp_alg_initiate_search.interfaces);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DHCP_ALG_CANCEL_SEARCH:
        {
            NCM_LOG_INFO(("ncm_main received DHCP_ALG_CANCEL_SEARCH if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_alg_cancel_search.if_name));
            l_resp_ipc.type = DHCP_ALG_CANCEL_SEARCH_RESP;

            l_resp_ipc.data.dhcp_alg_cancel_search_resp.rtn_status =
                    ncm_server_dhcp_alg_cancel_search(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.dhcp_alg_initiate_search.if_name);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DHCP_ALG_GET_SEARCH_STATUS:
        {
            NCM_LOG_INFO(("ncm_main received DHCP_ALG_GET_SEARCH_STATUS if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_alg_get_search_status.if_name));
            l_resp_ipc.type = DHCP_ALG_GET_SEARCH_STATUS_RESP;

            l_resp_ipc.data.dhcp_alg_get_search_status_resp.rtn_status =
                    ncm_server_dhcp_alg_get_search_status(NCM_SESSION_ILLEGAL_HANDLE,
                        S_NCM_SERVER->CurrentInterfaceStatusList,
                        msg_ipc->msg.data.dhcp_alg_get_search_status.if_name,
                        &l_resp_ipc.data.dhcp_alg_get_search_status_resp.searchStatus);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            break;
        }
        case DHCP_SERVER_GET_ADDRESSES_POOL:
        {
            NCM_LOG_INFO(("received DHCP_SERVER_GET_ADDRESSES_POOL if_name=\"%s\"",
                msg_ipc->msg.data.dhcp_server_get_addresses_pool.if_name));
            l_resp_ipc.type = DHCP_SERVER_GET_ADDRESSES_POOL_RESP;
            if ( !SYSTEM_STATUS_IS_OK(l_st) )
            {
                l_resp_ipc.data.dhcp_server_get_addresses_pool_resp.rtn_status =
                    l_st;
            }
            else
            {
                /*
                 * For the time being (no set function), the call is directly to the Interface status.
                 * But we should do it through the session conf.
                 */
                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.dhcp_server_get_addresses_pool_resp.rtn_status =
                        ncm_server_dhcp_server_get_addresses_pool(
                            NCM_SESSION_ILLEGAL_HANDLE,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.dhcp_server_get_addresses_pool.if_name,
                            &l_resp_ipc.data.dhcp_server_get_addresses_pool_resp.poolStartAddress,
                            &l_resp_ipc.data.dhcp_server_get_addresses_pool_resp.poolEndAddress,
                            msg_ipc->msg.data.dhcp_server_get_addresses_pool.filter);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case PM_GET_ENTRY_BY_DESCR:
        {
            ncm_ipc_msg_pm_get_entry_by_descr_resp_t * l_resp_data = &l_resp_ipc.data.pm_get_entry_by_descr_resp;
            NCM_PortMapping_t l_pm;

            NCM_LOG_INFO(("received PM_GET_ENTRY_BY_DESCR descr = \"%s\"",
                msg_ipc->msg.data.pm_get_entry_by_descr.description));
            l_resp_ipc.type = PM_GET_ENTRY_BY_DESCR_RESP;

            l_resp_data->rtn_status = ncm_server_portmapping_mng_get_entry_by_descr(
                            msg_ipc->msg.data.pm_get_entry_by_descr.description,
                    &l_pm,
                    &(l_resp_data->portMappingHandle));
            ncm_common_fill_ipc_pm(&(l_resp_data->portMapping), &l_pm);

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case PM_GET_ENTRY_BY_HANDLE:
        {
            ncm_ipc_msg_pm_get_entry_by_handle_resp_t * l_resp_data = &l_resp_ipc.data.pm_get_entry_by_handle_resp;
            NCM_PortMapping_t l_pm;

            NCM_LOG_INFO(("received PM_GET_ENTRY_BY_HANDLE handle = %#x",
                msg_ipc->msg.data.pm_get_entry_by_handle.portMappingHandle));
            l_resp_ipc.type = PM_GET_ENTRY_BY_HANDLE_RESP;

            l_resp_data->rtn_status = ncm_server_portmapping_mng_get_entry_by_handle(
                            msg_ipc->msg.data.pm_get_entry_by_handle.portMappingHandle,
                    &l_pm);
            ncm_common_fill_ipc_pm(&(l_resp_data->portMapping), &l_pm);

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case PM_ADD_ENTRY:
        {
            ncm_ipc_msg_pm_add_entry_resp_t * l_resp_data = &l_resp_ipc.data.pm_add_entry_resp;
            NCM_PortMapping_t l_pm;

            NCM_LOG_INFO(("received PM_ADD_ENTRY descr = \"%s\"",
                msg_ipc->msg.data.pm_add_entry.portMapping.description));
            l_resp_ipc.type = PM_ADD_ENTRY_RESP;

            ncm_common_extract_ipc_pm(&l_pm, &msg_ipc->msg.data.pm_add_entry.portMapping);
            l_resp_data->rtn_status = ncm_server_portmapping_mng_add_entry(
                    &l_pm,
                    &(l_resp_data->portMappingHandle),
                    s_my_thr.main_ctx);

            /* Send back the PM handle before apply. */
            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case PM_DEL_ENTRY_BY_HANDLE:
        {
            ncm_ipc_msg_pm_del_entry_by_handle_resp_t * l_resp_data = &l_resp_ipc.data.pm_del_entry_by_handle_resp;

            NCM_LOG_INFO(("received PM_DEL_ENTRY_BY_HANDLE handle = %#x",
                msg_ipc->msg.data.pm_del_entry_by_handle.portMappingHandle));
            l_resp_ipc.type = PM_DEL_ENTRY_BY_HANDLE_RESP;

            l_resp_data->rtn_status = ncm_server_portmapping_mng_delete_entry_by_handle(
                    msg_ipc->msg.data.pm_del_entry_by_handle.portMappingHandle,
                    s_my_thr.main_ctx);

            /* Send back the PM handle before apply. */
            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case TIME_SET_ENABLE:
        {
            ncm_ipc_msg_time_set_enable_state_resp_t * l_resp_data = &l_resp_ipc.data.time_set_enable_state_resp;
            l_resp_ipc.type = TIME_SET_ENABLE_RESP;

            NCM_LOG_INFO(("received TIME_SET_ENABLE enable = %#x",
                msg_ipc->msg.data.time_set_enable_state.enable));

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                l_resp_data->rtn_status = ncm_server_conf_time_set_enable(
                            &(l_config->timeConf),
                            msg_ipc->msg.data.time_set_enable_state.enable);
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case TIME_GET_ENABLE:
        {
            ncm_ipc_msg_time_get_enable_state_resp_t * l_resp_data = &l_resp_ipc.data.time_get_enable_state_resp;
            l_resp_ipc.type = TIME_GET_ENABLE_RESP;

            NCM_LOG_INFO(("received TIME_GET_ENABLE"));

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                const ncm_server_conf_time_t * l_timeConf =
                        (l_config->timeConf == NULL) ? ncm_server_time_mng_get_config_instance() : l_config->timeConf;

                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_data->rtn_status = ncm_server_conf_time_get_enable(
                        l_timeConf,
                        &(l_resp_data->enable));

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case TIME_SET_SERVERS:
        {
            ncm_ipc_msg_time_set_servers_resp_t * l_resp_data = &l_resp_ipc.data.time_set_servers_resp;
            l_resp_ipc.type = TIME_SET_SERVERS_RESP;

            NCM_LOG_INFO(("received TIME_SET_SERVERS primaryServerURL = \"%s\" secondaryServerURL = \"%s\"",
                msg_ipc->msg.data.time_set_servers.primaryServerURL,
                msg_ipc->msg.data.time_set_servers.secondaryServerURL));

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                l_resp_data->rtn_status = ncm_server_conf_time_set_servers(
                            &(l_config->timeConf),
                            msg_ipc->msg.data.time_set_servers.primaryServerURL,
                            msg_ipc->msg.data.time_set_servers.secondaryServerURL);
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case TIME_GET_SERVERS:
        {
            ncm_ipc_msg_time_get_servers_resp_t * l_resp_data = &l_resp_ipc.data.time_get_servers_resp;
            l_resp_ipc.type = TIME_GET_SERVERS_RESP;

            NCM_LOG_INFO(("received TIME_GET_SERVERS"));

            if ( !SYSTEM_STATUS_IS_OK(l_st) ) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                const ncm_server_conf_time_t * l_timeConf =
                        (l_config->timeConf == NULL) ? ncm_server_time_mng_get_config_instance() : l_config->timeConf;

                /* Lock the current conf, as the client may not have opened it's own conf. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_data->rtn_status = ncm_server_conf_time_get_servers(
                        l_timeConf,
                        l_resp_data->primaryServerURL,
                        l_resp_data->secondaryServerURL);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc, msg_ipc->conn, msg_ipc->session_id, &l_resp_ipc);
            break;
        }
        case CREATE_ROUTE_HANDLE:
        {
            ncm_ipc_msg_create_route_handle_resp_t * l_resp_data = &l_resp_ipc.data.create_route_handle_resp;

            /* Define flag for creating handle*/
            NCM_LOG_INFO(("ncm_main received CREATE_ROUTE_HANDLE"));
            l_resp_ipc.type = CREATE_ROUTE_HANDLE_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                ncm_server_conf_route_t * l_route_conf = NULL;

                l_resp_data->rtn_status = ncm_server_conf_route_create_handle(
                                &(l_config->RouteList),
                                &(l_resp_data->routeHandle),
                                &l_route_conf,
                                NCM_ADDRESSING_TYPE_STATIC,
                                s_my_thr.main_ctx);
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_ROUTE_HANDLES:
        {
            SYSTEM_STATUS                 l_status;
            SYSTEMUTIL_DLIST_ListNode_t node = NULL;
            ncm_server_conf_route_t   * l_route_conf;
            uint32_t                    l_number_of_routes = 0;
            bool                        l_success = true;

            NCM_LOG_INFO(("ncm_main received GET_ROUTE_HANDLES nb: %lu filter: %#x",
                        msg_ipc->msg.data.get_route_handles.nb,
                        msg_ipc->msg.data.get_route_handles.filter));
            l_resp_ipc.type = GET_ROUTE_HANDLES_RESP;

#define GET_ROUTE_FROM_CONF 0
#if GET_ROUTE_FROM_CONF
            /* Lock the current conf, as the client may not have opened it's own conf. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            node = SYSTEMUTIL_DLIST_First(l_config->RouteList);
#else
            node = SYSTEMUTIL_DLIST_First(S_NCM_SERVER->routeStatusList);
#endif
            while (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != node)
            {
                l_route_conf = (ncm_server_conf_route_t*)SYSTEMUTIL_DLIST_NodeGet(node);

                NCM_LOG_INFO(("Route handle %#x match filter ? AType %#x filter %#x",
                        l_route_conf->routeHandle,
                        l_route_conf->addressingType,
                        msg_ipc->msg.data.get_route_handles.filter));

                if (ncm_server_route_match_filter(l_route_conf, msg_ipc->msg.data.get_route_handles.filter))
                {
                    l_number_of_routes++;

                    if (l_number_of_routes <= msg_ipc->msg.data.get_route_handles.nb)
                    {
                        l_resp_ipc.data.get_route_handles_resp.rtn_status = 0U;
                        l_resp_ipc.data.get_route_handles_resp.routeHandle = l_route_conf->routeHandle;

                        NCM_LOG_INFO(("Sending Route handle %#x.", l_route_conf->routeHandle));
                        NCM_COMMON_DISPLAY_ROUTE(&l_route_conf->route, INFO);

                        l_status = ncm_ipc_send(s_my_thr.ipc,
                                msg_ipc->conn,
                                msg_ipc->session_id,
                                &l_resp_ipc);
                        if ( !SYSTEM_STATUS_IS_OK(l_status) )
                        {
                            l_success = false;
                            NCM_LOG_ERROR(("Failed to send IPC response: %#lx.", l_status));
                        }
                    }
                }
#if GET_ROUTE_FROM_CONF
                node = SYSTEMUTIL_DLIST_Next(l_config->RouteList, node);
#else
                node = SYSTEMUTIL_DLIST_Next(S_NCM_SERVER->routeStatusList, node);
#endif
            }

#if GET_ROUTE_FROM_CONF
            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
#endif

            /*send last packet with number of element and status*/
            l_resp_ipc.data.get_route_handles_resp.routeHandle = NCM_ROUTE_ILLEGAL_HANDLE;
            if (l_success)
            {
                l_resp_ipc.data.get_route_handles_resp.rtn_status =
                        (l_number_of_routes > msg_ipc->msg.data.get_route_handles.nb) ? NCM_STATUS_OVERFLOW : NCM_STATUS_OK;
            }
            else
            {
                l_resp_ipc.data.get_route_handles_resp.rtn_status = NCM_STATUS_FAILURE;
            }
            l_resp_ipc.data.get_route_handles_resp.nb_return = l_number_of_routes;

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);

            break;
        }
        case SET_RT_SRC_ADRESS:
        {
            ncm_ipc_msg_set_route_src_addr_resp_t * l_resp_data = &l_resp_ipc.data.set_route_src_addr_resp;

            NCM_LOG_INFO(("ncm_main received SET_RT_SRC_ADRESS route handle=%#x, route source=%#x",
                    msg_ipc->msg.data.set_route_src_addr.routeHandle,
                    msg_ipc->msg.data.set_route_src_addr.routeSource));
            l_resp_ipc.type = SET_RT_SRC_ADRESS_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                l_resp_data->rtn_status = ncm_server_conf_route_set_source_address(
                                l_config->RouteList,
                                msg_ipc->msg.data.set_route_src_addr.routeHandle,
                                &msg_ipc->msg.data.set_route_src_addr.routeSource);
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case SET_ROUTE:
        {
            ncm_ipc_msg_set_route_resp_t * l_resp_data = &l_resp_ipc.data.set_route_resp;

            NCM_LOG_INFO(("ncm_main received SET_ROUTE route handle=%#x",
                    msg_ipc->msg.data.set_route.routeHandle));
            l_resp_ipc.type = SET_ROUTE_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                l_resp_data->rtn_status = ncm_server_conf_route_set_route(
                        l_config->RouteList,
                        msg_ipc->msg.data.set_route.routeHandle,
                        &(msg_ipc->msg.data.set_route.route),
                        &(l_config->StateFlags));
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_ROUTE:
        {
            ncm_ipc_msg_get_route_resp_t * l_resp_data = &l_resp_ipc.data.get_route_resp;

            NCM_LOG_INFO(("ncm_main received GET_ROUTE route handle=%#x",
                    msg_ipc->msg.data.get_route.routeHandle));
            l_resp_ipc.type = GET_ROUTE_RESP;

            l_resp_data->rtn_status = ncm_server_conf_route_get_route(
                    S_NCM_SERVER->routeStatusList,
                    msg_ipc->msg.data.get_route.routeHandle,
                    &(l_resp_data->route));

            NCM_SERVER_MAIN_SEND_ANSWER( s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case DEL_ROUTE_BY_HANDLE:
        {
            ncm_ipc_msg_del_route_by_handle_resp_t * l_resp_data = &l_resp_ipc.data.del_route_by_handle_resp;

            NCM_LOG_INFO(("ncm_main received DEL_ROUTE_BY_HANDLE route handle=%x",
                    msg_ipc->msg.data.del_route_by_handle.routeHandle));
            l_resp_ipc.type = DEL_ROUTE_BY_HANDLE_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_data->rtn_status = l_st;
            }
            else
            {
                l_resp_data->rtn_status = ncm_server_conf_route_del_by_handle(
                                &l_config->RouteList,
                                msg_ipc->msg.data.del_route_by_handle.routeHandle);
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_DEFAULT_ROUTE_HANDLE:
        {
            ncm_ipc_msg_get_default_route_handle_resp_t * l_resp_data = &l_resp_ipc.data.get_default_route_handle_resp;

            NCM_LOG_INFO(("ncm_main received GET_DEFAULT_ROUTE_HANDLE is_v6=%#x",
                    msg_ipc->msg.data.get_default_route_handle.is_v6));
            l_resp_ipc.type = GET_DEFAULT_ROUTE_HANDLE_RESP;

            l_resp_data->rtn_status = ncm_server_conf_route_list_get_default_route_handle(
                    S_NCM_SERVER->routeStatusList,
                    msg_ipc->msg.data.get_default_route_handle.is_v6,
                    &(l_resp_data->defaultRouteHandle));

            NCM_SERVER_MAIN_SEND_ANSWER( s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_ADDR_HANDLES:
        {
            SYSTEM_STATUS               l_status = NCM_STATUS_OK;
            SYSTEMUTIL_DLIST_List_t     l_addrList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
            ncm_server_conf_address_t * l_conf_addr = NULL;
            uint32_t                    l_number_of_addresses = 0U;
            bool                        l_success = true;

            NCM_LOG_INFO(("ncm_main received GET_ADDR_HANDLES if_name=\"%s\"",
                    msg_ipc->msg.data.get_addr_handles.ifName));
            l_resp_ipc.type = GET_ADDR_HANDLES_RESP;

#if 0
            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
#endif
            l_status = ncm_server_conf_ip_get_addresses_list(
                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                msg_ipc->msg.data.get_addr_handles.ifName,
                                &l_addrList);

#if 0
            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
#endif

            if ( SYSTEM_STATUS_IS_OK(l_status) )
            {
                l_node = SYSTEMUTIL_DLIST_First(l_addrList);
                while(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != l_node)
                {
                    l_conf_addr = (ncm_server_conf_address_t*)SYSTEMUTIL_DLIST_NodeGet(l_node);
                    if (ncm_server_conf_address_match_filter_both_v4v6(l_conf_addr, msg_ipc->msg.data.get_addr_handles.filter))
                    {
                        l_number_of_addresses++;

                        if (l_number_of_addresses <= msg_ipc->msg.data.get_addr_handles.nb)
                        {
                            l_resp_ipc.data.get_addr_handles_resp.rtn_status = 0U;
                            l_resp_ipc.data.get_addr_handles_resp.addressHandle = l_conf_addr->addressHandle;

                            l_status = ncm_ipc_send(    s_my_thr.ipc,
                                                msg_ipc->conn,
                                                msg_ipc->session_id,
                                                &l_resp_ipc);

                            if ( !SYSTEM_STATUS_IS_OK(l_status) )
                            {
                                l_success = false;
                                NCM_LOG_ERROR(("Failed to send IPC response: %#lx.", l_status));
                            }

                        }
                    }
                    l_node = SYSTEMUTIL_DLIST_Next(l_addrList, l_node);
                }

                /*send last packet with number of element and status*/
                l_resp_ipc.data.get_addr_handles_resp.addressHandle = NCM_IP_ADDRESS_ILLEGAL_HANDLE;
                if (l_success)
                {
                    l_resp_ipc.data.get_addr_handles_resp.rtn_status =
                            (l_number_of_addresses > msg_ipc->msg.data.get_addr_handles.nb) ? NCM_STATUS_OVERFLOW : NCM_STATUS_OK;
                }
                else
                {
                    l_resp_ipc.data.get_addr_handles_resp.rtn_status = NCM_STATUS_FAILURE;
                }
                l_resp_ipc.data.get_addr_handles_resp.nb_return = l_number_of_addresses;
            }
            else
            {
                l_resp_ipc.data.get_addr_handles_resp.rtn_status = NCM_STATUS_FAILURE;
            }
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_ADDR_BY_HANDLE:
        {
            SYSTEM_STATUS l_status = NCM_STATUS_OK;

            NCM_LOG_INFO(("ncm_main received GET_ADDR_BY_HANDLE handle=%x",
                    msg_ipc->msg.data.get_addr_by_handle.addressHandle));
            l_resp_ipc.type = GET_ADDR_BY_HANDLE_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            /* Get the address in status if already applied, in conf otherwise. */
            l_status = ncm_server_conf_ip_get_address_by_handle(
                            (ncm_server_interface_config_list_t)S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.get_addr_by_handle.addressHandle,
                            &l_resp_ipc.data.get_addr_by_handle_resp.address);
            if (!SYSTEM_STATUS_IS_OK(l_status)
                && ncm_server_conf_ip_is_address_static(msg_ipc->msg.data.get_addr_by_handle.addressHandle))
            {
                l_status = ncm_server_conf_ip_get_address_by_handle(
                                l_config->InterfaceList,
                                msg_ipc->msg.data.get_addr_by_handle.addressHandle,
                                &l_resp_ipc.data.get_addr_by_handle_resp.address);
            }

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.get_addr_by_handle_resp.rtn_status = l_status;

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_ADDR_TYPE:
        {
            SYSTEM_STATUS l_status = NCM_STATUS_OK;

            NCM_LOG_INFO(("ncm_main received GET_ADDR_TYPE handle=%x",
                    msg_ipc->msg.data.get_addr_type.addressHandle));
            l_resp_ipc.type = GET_ADDR_TYPE_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            /* Get the address in status if already applied, in conf otherwise. */
            l_status = ncm_server_conf_ip_get_address_addr_type(
                            (ncm_server_interface_config_list_t)S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.get_addr_type.addressHandle,
                            &l_resp_ipc.data.get_addr_type_resp.addressAddressingType);
            if (!SYSTEM_STATUS_IS_OK(l_status)
                && ncm_server_conf_ip_is_address_static(msg_ipc->msg.data.get_addr_type.addressHandle))
            {
                l_status = ncm_server_conf_ip_get_address_addr_type(
                                l_config->InterfaceList,
                                msg_ipc->msg.data.get_addr_type.addressHandle,
                                &l_resp_ipc.data.get_addr_type_resp.addressAddressingType);
            }

            l_resp_ipc.data.get_addr_type_resp.rtn_status = l_status;

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case CREATE_ADDR_HANDLE:
        {
            NCM_LOG_INFO(("ncm_main received CREATE_ADDR_HANDLE if_name=\"%s\"",
                    msg_ipc->msg.data.create_addr_handle.ifName));
            l_resp_ipc.type = CREATE_ADDR_HANDLE_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.create_addr_handle_resp.rtn_status =
            ncm_server_conf_ip_create_address_handle(
                    l_config->InterfaceList,
                    msg_ipc->msg.data.create_addr_handle.ifName,
                    NCM_ADDRESSING_TYPE_STATIC,
                    &l_resp_ipc.data.create_addr_handle_resp.addressHandle,
                    s_my_thr.main_ctx
                    );

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_ADDR_STATE:
        {
            SYSTEM_STATUS l_status = NCM_STATUS_OK;

            NCM_LOG_INFO(("ncm_main received GET_ADDR_STATE handle=%x",
                    msg_ipc->msg.data.get_addr_state.addressHandle));
            l_resp_ipc.type = GET_ADDR_STATE_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            /* Get the address in status if already applied, in conf otherwise. */
            l_status = ncm_server_conf_ip_get_address_state(
                            (ncm_server_interface_config_list_t)S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.get_addr_state.addressHandle,
                            &l_resp_ipc.data.get_addr_state_resp.addressState
                    );
            if (!SYSTEM_STATUS_IS_OK(l_status)
                && ncm_server_conf_ip_is_address_static(msg_ipc->msg.data.get_addr_state.addressHandle))
            {
                l_status = ncm_server_conf_ip_get_address_state(
                                l_config->InterfaceList,
                                msg_ipc->msg.data.get_addr_state.addressHandle,
                                &l_resp_ipc.data.get_addr_state_resp.addressState
                                );
            }

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.get_addr_state_resp.rtn_status = l_status;

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case GET_ADDR_LIFETIME:
        {
            SYSTEM_STATUS l_status = NCM_STATUS_OK;

            NCM_LOG_INFO(("ncm_main received GET_ADDR_LIFETIME handle=%x",
                    msg_ipc->msg.data.get_addr_lifetime.addressHandle));
            l_resp_ipc.type = GET_ADDR_LIFETIME_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            /* Get the address in status if already applied, in conf otherwise. */
            l_status = ncm_server_conf_ip_get_address_lifetime(
                            (ncm_server_interface_config_list_t)S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.get_addr_lifetime.addressHandle,
                            &l_resp_ipc.data.get_addr_lifetime_resp.preferredLifetime,
                            &l_resp_ipc.data.get_addr_lifetime_resp.validLifetime);
            if (!SYSTEM_STATUS_IS_OK(l_status)
                && ncm_server_conf_ip_is_address_static(msg_ipc->msg.data.get_addr_state.addressHandle))
            {
                l_status = ncm_server_conf_ip_get_address_lifetime(
                                l_config->InterfaceList,
                                msg_ipc->msg.data.get_addr_lifetime.addressHandle,
                                &l_resp_ipc.data.get_addr_lifetime_resp.preferredLifetime,
                                &l_resp_ipc.data.get_addr_lifetime_resp.validLifetime);
            }

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.get_addr_lifetime_resp.rtn_status = l_status;

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case SET_ADDR:
        {
            NCM_LOG_INFO(("ncm_main received SET_ADDR handle=%x with prefixlen=%u",
                    msg_ipc->msg.data.set_addr.addressHandle,
                    msg_ipc->msg.data.set_addr.prefixLength));
            l_resp_ipc.type = SET_ADDR_RESP;


            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.set_addr_resp.rtn_status =
                    ncm_server_conf_ip_set_address_by_handle(
                            l_config->InterfaceList,
                            msg_ipc->msg.data.set_addr.addressHandle,
                            &msg_ipc->msg.data.set_addr.address,
                            msg_ipc->msg.data.set_addr.prefixLength
                            );

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case SET_ADDR_BY_PREFIX:
        {
            NCM_LOG_INFO(("ncm_main received SET_ADDR_BY_PREFIX handle=%x",
                    msg_ipc->msg.data.set_addr_by_prefix.addressHandle));
            l_resp_ipc.type = SET_ADDR_BY_PREFIX_RESP;



            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.set_addr_by_prefix_resp.rtn_status =
                    ncm_server_conf_ip_set_address_by_prefix_by_handle(
                            l_config->InterfaceList,
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            msg_ipc->msg.data.set_addr_by_prefix.addressHandle,
                            &msg_ipc->msg.data.set_addr_by_prefix.address,
                            msg_ipc->msg.data.set_addr_by_prefix.prefixLength
                            );

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case DEL_ADDR_BY_HANDLE:
        {
            NCM_LOG_INFO(("ncm_main received DEL_ADDR_BY_HANDLE handle=%x",
                    msg_ipc->msg.data.del_addr_by_handle.addressHandle));
            l_resp_ipc.type = DEL_ADDR_BY_HANDLE_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.del_addr_by_handle_resp.rtn_status =
                    ncm_server_conf_ip_del_address_by_handle(
                            l_config->InterfaceList,
                            msg_ipc->msg.data.del_addr_by_handle.addressHandle);

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case ENABLE_AUTOCONF:
        {
            NCM_LOG_INFO(("ncm_main received ENABLE_AUTOCONF if_name=\"%s\"",
                    msg_ipc->msg.data.enable_autoconf.interface));
            l_resp_ipc.type = ENABLE_AUTOCONF_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st))
            {
                l_resp_ipc.data.enable_autoconf_resp.rtn_status = l_st;

                NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                                        msg_ipc->conn,
                                        msg_ipc->session_id,
                                        &l_resp_ipc);
            }
            else
            {
                ncm_server_main_treat_ipc_enable_autoconf(
                        msg_ipc,
                        &l_resp_ipc,
                        l_config);
            }
            break;
        }
        case DISABLE_AUTOCONF:
        {
            NCM_LOG_INFO(("ncm_main received DISABLE_AUTOCONF if_name=\"%s\"",
                    msg_ipc->msg.data.disable_autoconf.interface));
            l_resp_ipc.type = DISABLE_AUTOCONF_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st))
            {
                l_resp_ipc.data.disable_autoconf_resp.rtn_status = l_st;

                NCM_SERVER_MAIN_SEND_ANSWER(s_my_thr.ipc,
                                        msg_ipc->conn,
                                        msg_ipc->session_id,
                                        &l_resp_ipc);
            }
            else
            {
                ncm_server_main_treat_ipc_disable_autoconf(
                        msg_ipc,
                        &l_resp_ipc,
                        l_config);
            }
            break;
        }
        case GET_AUTOCONF_OPT:
        {
            NCM_LOG_INFO(("ncm_main received GET_AUTOCONF_OPT if_name=\"%s\"",
                    msg_ipc->msg.data.get_autoconf_opt.interface));
            l_resp_ipc.type = GET_AUTOCONF_OPT_RESP;

            l_resp_ipc.data.get_autoconf_opt_resp.rtn_status = NCM_STATUS_OK;
            ncm_server_conf_ip_get_autoconf_options(
                    l_config->InterfaceList,
                    msg_ipc->msg.data.get_autoconf_opt.interface,
                    &l_resp_ipc.data.get_autoconf_opt_resp.options);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
#ifdef MOCA_SUPPORTED
        case MOCA_SET_FREQUENCY:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_SET_FREQUENCY if_name=\"%s\" freq=%u",
                    msg_ipc->msg.data.moca_set_freq.if_name,
                    msg_ipc->msg.data.moca_set_freq.frequency));
            l_resp_ipc.type = MOCA_SET_FREQUENCY_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_ipc.data.moca_set_freq_resp.rtn_status = l_st;
            }
            else
            {
                /* As we may have opened the current conf in read only, lock it. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.moca_set_freq_resp.rtn_status = ncm_server_conf_moca_set_frequency(
                                                l_config->InterfaceList,
                                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                                msg_ipc->msg.data.moca_set_freq.if_name,
                                                msg_ipc->msg.data.moca_set_freq.frequency);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);

            break;
        }
        case MOCA_SET_PASSWORD:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_SET_PASSWORD if_name=\"%s\" password=\"%s\"",
                    msg_ipc->msg.data.moca_set_password.if_name,
                    msg_ipc->msg.data.moca_set_password.password));

            l_resp_ipc.type = MOCA_SET_PASSWORD_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_ipc.data.moca_set_freq_resp.rtn_status = l_st;
            }
            else
            {
                /* As we may have opened the current conf in read only, lock it. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.moca_set_password_resp.rtn_status = ncm_server_conf_moca_set_password(
                                                l_config->InterfaceList,
                                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                                msg_ipc->msg.data.moca_set_password.if_name,
                                                msg_ipc->msg.data.moca_set_password.password);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case MOCA_GET_PASSWORD:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_GET_PASSWORD if_name=\"%s\"",
                    msg_ipc->msg.data.moca_get_password.if_name));

            l_resp_ipc.type = MOCA_GET_PASSWORD_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.moca_get_password_resp.rtn_status = ncm_server_conf_moca_get_password(
                                            l_config->InterfaceList,
                                            S_NCM_SERVER->CurrentInterfaceStatusList,
                                            msg_ipc->msg.data.moca_get_password.if_name,
                                            l_resp_ipc.data.moca_get_password_resp.password);

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case MOCA_SET_OPERATING_BAND:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_SET_OPERATING_BAND if_name=\"%s\" operatingBand=%x",
                    msg_ipc->msg.data.moca_set_operating_band.if_name,
                    msg_ipc->msg.data.moca_set_operating_band.operatingBand));

            l_resp_ipc.type = MOCA_SET_OPERATING_BAND_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_ipc.data.moca_set_freq_resp.rtn_status = l_st;
            }
            else
            {
                /* As we may have opened the current conf in read only, lock it. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.moca_set_operating_band_resp.rtn_status = ncm_server_conf_moca_set_operating_band(
                                                    l_config->InterfaceList,
                                                    S_NCM_SERVER->CurrentInterfaceStatusList,
                                                    msg_ipc->msg.data.moca_set_operating_band.if_name,
                                                    msg_ipc->msg.data.moca_set_operating_band.operatingBand);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case MOCA_GET_OPERATING_BAND:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_GET_OPERATING_BAND if_name=\"%s\"",
                    msg_ipc->msg.data.moca_get_operating_band.if_name));

            l_resp_ipc.type = MOCA_GET_OPERATING_BAND_RESP;

            /* As we may have opened the current conf in read only, lock it. */
            NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            l_resp_ipc.data.moca_get_operating_band_resp.rtn_status = ncm_server_conf_moca_get_operating_band(
                                                l_config->InterfaceList,
                                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                                msg_ipc->msg.data.moca_get_operating_band.if_name,
                                                &l_resp_ipc.data.moca_get_operating_band_resp.operatingBand);

            NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case MOCA_GET_CURRENT_FREQUENCY:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_GET_CURRENT_FREQUENCY if_name=\"%s\"",
                    msg_ipc->msg.data.moca_get_current_freq.if_name));

            l_resp_ipc.type = MOCA_GET_CURRENT_FREQUENCY_RESP;

            l_resp_ipc.data.moca_get_current_freq_resp.rtn_status= ncm_server_moca_get_current_frequency(
                                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                                msg_ipc->msg.data.moca_get_current_freq.if_name,
                                                &l_resp_ipc.data.moca_get_current_freq_resp.channelFrequency);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case MOCA_SET_WOB_ENABLED:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_SET_WOB_ENABLED if_name=\"%s\" isWoBEnabled=%u",
                    msg_ipc->msg.data.moca_set_wob_enabled.if_name,
                    msg_ipc->msg.data.moca_set_wob_enabled.isWoBEnabled));

            l_resp_ipc.type = MOCA_SET_WOB_ENABLED_RESP;

            if (!SYSTEM_STATUS_IS_OK(l_st)) {
                l_resp_ipc.data.moca_set_wob_enabled_resp.rtn_status = l_st;
            }
            else
            {
                /* As we may have opened the current conf in read only, lock it. */
                NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

                l_resp_ipc.data.moca_set_wob_enabled_resp.rtn_status = ncm_server_conf_moca_set_wake_on_beacon_enabled(
                                                    l_config->InterfaceList,
                                                    S_NCM_SERVER->CurrentInterfaceStatusList,
                                                    msg_ipc->msg.data.moca_set_wob_enabled.if_name,
                                                    msg_ipc->msg.data.moca_set_wob_enabled.isWoBEnabled);

                NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
            }

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
        case MOCA_GET_STATE:
        {
            NCM_LOG_INFO(("ncm_main received MOCA_GET_STATE if_name=\"%s\"",
                    msg_ipc->msg.data.moca_get_state.if_name));

            l_resp_ipc.type = MOCA_GET_STATE_RESP;

            l_resp_ipc.data.moca_get_state_resp.rtn_status = ncm_server_moca_get_state(
                                                S_NCM_SERVER->CurrentInterfaceStatusList,
                                                msg_ipc->msg.data.moca_get_state.if_name,
                                                &l_resp_ipc.data.moca_get_state_resp.interfaceState);

            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                    msg_ipc->conn,
                    msg_ipc->session_id,
                    &l_resp_ipc);
            break;
        }
#endif /* MOCA_SUPPORTED */
        default:
        {
            NCM_LOG_ERROR(("received UNKNOWN msg=%d",
                                msg_ipc->msg.type));

            l_resp_ipc.type = UNKNOWN_CMD_RESP;
            NCM_SERVER_MAIN_SEND_ANSWER(    s_my_thr.ipc,
                                    msg_ipc->conn,
                                    msg_ipc->session_id,
                                    &l_resp_ipc);
            /* break; */
        }
    }
    NCM_SERVER_FREE(msg_ipc);
    return l_timeout;
}

/* Note that this function does not test if S_NCM_SERVER->ApplyThr is NULL
 * because it is already done before calling to it
 */
static SYSTEM_STATUS ncm_server_main_abort_apply(void)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;
    ncm_itc_msg_t   *l_abort_apply_msg = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_abort_apply"));

    l_abort_apply_msg = NCM_SERVER_ALLOC(sizeof(*l_abort_apply_msg));
    if (l_abort_apply_msg == NULL)
    {
        NCM_LOG_ERROR(("Failed to allocate the "
                    "ITC_ABORT_APPLY message."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        l_abort_apply_msg->type = ITC_ABORT_APPLY;
        memset( &(l_abort_apply_msg->data),
                0,
                sizeof(l_abort_apply_msg->data));
        /* Send a message to abort the apply */
        l_status = ncm_server_thread_send(
                    S_NCM_SERVER->ApplyThr,
                    l_abort_apply_msg );
        if ( !SYSTEM_STATUS_IS_OK(l_status) )
        {
            NCM_LOG_ERROR(("Failed to send ITC_ABORT_APPLY message: %#lx.",
                        l_status));
        }
        memset(l_abort_apply_msg, 0, sizeof(*l_abort_apply_msg));
        NCM_SERVER_FREE(l_abort_apply_msg);
        l_abort_apply_msg = NULL;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static void ncm_server_main_dhcp_callback(
        const NCM_IF_Name_t         dhcp_interface,
        SYSTEM_STATUS               dhcp_status,
        NCM_DHCPFlags_t             dhcp_flags,
        uint32_t                    dhcp_changes,
        bool                        is_v6)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;
    ncm_server_interface_status *l_if_status = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_dhcp_callback"));

    /*
     * Update the NCM internal status about DHCP
     * only if no apply is in progress.
     * Else done in the apply thread.
     */
    l_status = ncm_server_dhcp_callback(dhcp_interface, dhcp_status, dhcp_changes, is_v6);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to update the result (%#lx) of DHCP on \"%s\": %#lx.",
                        dhcp_status, dhcp_interface, l_status));
    }
    l_if_status = ncm_server_main_find_interface_status_by_name(dhcp_interface);
    /* If DHCP succeeds, send the event LINK-LOCAL_NET_SET */
    if (SYSTEM_STATUS_IS_OK(dhcp_status))
    {
        NCM_LOG_INFO(("DHCP is bound on %s. The stack should be ready.",
                    dhcp_interface));
        NCM_LOG_INFO(("NCM and co are glad to have set the configuration."));
        NCM_LOG_INFO(("Enjoy IP."));

        /* LL_NET_SET is now sent when adding the address. */
        NCM_SESSION_Event_t l_event;

        ncm_server_event_ifname_content_init(
                &l_event,
                NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,
                dhcp_interface);
        l_status = ncm_server_event_send_notifications(
                &l_event,
                s_my_thr.ipc);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send notification about event "
                        "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET: %#lx.",
                        l_status));
        }
        else
        {
            /*
             * If DHCP succeeds and option DEFAULT_ROUTE and DNS are requested,
             * send the event GLOBAL_NET_SET.
             */
            NCM_LOG_INFO(("Sending event "
                        "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET."));
        }

        /* Now, try to add the missing routes of the running conf */
        /* If an apply is in progress, let's apply trying to add them */
        /*
         * If no apply is in progress, we try to add the missing routes
         * only if the DHCP is allow to failed (DHCP RETRY BEHAVIOUR)
         * and no apply is in progress (else let the apply do the jobs)
         */
        NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        if ((S_NCM_SERVER->DHCPRetry == true) &&
            (S_NCM_SERVER->CurrentConf != NULL) &&
            (dhcp_changes != 0U))
        {
            /* Try to add the route now. */
            l_status = ncm_server_route_add_missing_routes(
                                &(S_NCM_SERVER->CurrentConf->RouteList),
                                s_my_thr.main_ctx,
                                true,
                                &s_my_thr);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to try to add the missing routes: %#lx.",
                            l_status));
            }
        }
        NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
    }
    else
    {
        NCM_SESSION_Event_t l_event;

        /* DHCP has failed so that send UNPLUGGED, UNSET LINK-LOCAL and GLOBAL */
        ncm_server_event_ifname_content_init(
                &l_event,
                NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,
                dhcp_interface);
        l_status = ncm_server_event_send_notifications(
                &l_event,
                s_my_thr.ipc);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to send NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET "
                        "event notification: %#lx.", l_status));
        }
        else
        {
            NCM_LOG_INFO(("Sending event "
                        "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET."));
        }
        /* Get the Current status of the Ethernet cable */
        /* To do that, first, get the interface status from the list */
        if (l_if_status != NULL)
        {
            /* Then, check the status of the Ethernet cable */
            if (l_if_status->Carrier == false)
            {
                /*
                 * As the cable is unplugged,
                 * pause the DHCP.
                 */
#if 0
                l_status = ncm_server_dhcp_start_without_cable(
                                dhcp_interface,
                                &l_if_status->HWAddress,
                                dhcp_flags,
                                is_v6);
#else
                l_status = ncm_server_dhcp_pause(
                        dhcp_interface,
                        is_v6);
#endif
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to pause the DHCP on \"%s\": %#lx.",
                                dhcp_interface,
                                l_status));
                }
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return;
}


static void ncm_server_main_ppp_callback(
        const NCM_IF_Name_t         interfaceName,
        SYSTEM_STATUS               ppp_status)
{
    SYSTEM_STATUS           l_ret = NCM_STATUS_FAILURE;
    NCM_SESSION_Event_t     l_event;

    NCM_LOG_FN_ENTRY(("ncm_server_main_ppp_callback"));

    l_ret = ncm_server_ppp_callback(ppp_status);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to update ppp status: %#lx.",
                       l_ret));
    }

    if (SYSTEM_STATUS_IS_OK(ppp_status))
    {
        ncm_server_event_ifname_content_init(
                &l_event,
                NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,
                interfaceName);
        l_ret = ncm_server_event_send_notifications(
                            &l_event,
                            s_my_thr.ipc);
        if ( !SYSTEM_STATUS_IS_OK(l_ret) )
        {
            NCM_LOG_ERROR(("Failed to send notification about event "
                           "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET: %#lx.",
                            l_ret));
        }
        else
        {
            NCM_LOG_INFO(("Sending event "
                          "NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET."));
        }
    }
    else /* PPP has returned an error: */
    {
        memset(&l_event,
                0,
                sizeof(l_event));
        l_event.events = NCM_SESSION_EVENT_TYPE_PPP_ERROR;
        l_event.ncm_event_u.result = ppp_status;
        l_ret = ncm_server_event_send_notifications(
                &l_event,
                s_my_thr.ipc);
        if ( !SYSTEM_STATUS_IS_OK(l_ret) )
        {
            NCM_LOG_ERROR(("Failed to send notification about event "
                           "NCM_SESSION_EVENT_TYPE_PPP_ERROR: %#lx.",
                            l_ret));
        }
        else
        {
            NCM_LOG_INFO(("Sending event "
                          "NCM_SESSION_EVENT_TYPE_PPP_ERROR."));
        }
    }

    NCM_LOG_FN_EXIT(l_ret);
    return;
}


static void ncm_server_main_ppp_netconf_callback_dns_add(
        const struct sockaddr_storage * dns_addresses,
        const uint32_t dns_address_number)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("ncm_server_main_ppp_netconf_callback_dns_add"));

    l_status = ncm_server_dns_add_server(
            dns_addresses,
            NCM_ADDRESSING_TYPE_PPP,
            dns_address_number);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add %u DNS address%s obtained by PPP: %#x.",
                dns_address_number, ((dns_address_number>1)?"es":""), l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}

static void ncm_server_main_ppp_netconf_callback_dns_del(const NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status;

    NCM_LOG_FN_ENTRY(("ncm_server_main_ppp_netconf_callback_dns_del"));

    l_status = ncm_server_dns_del_server_by_addressing_type(NCM_ADDRESSING_TYPE_PPP);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the DNS negotiated by PPP on \"%s\": %#x.", interface_name, l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return;
}


static SYSTEM_STATUS ncm_server_main_ppp_netconf_callback_add_interface(
        const NCM_IF_Name_t interface_name)
{
    ncm_server_interface_status *l_interface_status = NULL;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_main_ppp_netconf_callback_add_interface");

    /* Allocate the interface status structure */
    l_status = ncm_server_interface_status_create(
            &l_interface_status,
            interface_name,
            NCM_IF_TYPE_PPP,
            NCM_IF_ACCESS_METHOD_LOCAL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create interface status \"%s\": %#x.",
                interface_name,
                l_status));
        goto Error;
    }

    l_interface_status->attributes = NCM_SERVER_INTERFACE_ATTRIBUTE_HIDDEN;

    /* Add interface status */
    l_status = ncm_server_main_add_new_interface_status(l_interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        if (NCM_STATUS_EXIST != l_status)
        {
            NCM_LOG_ERROR(("Failed to add the current status of interface \"%s\": %#x.",
                    interface_name,
                    l_status));
        }
        ncm_server_interface_status_free(&l_interface_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_main_ppp_netconf_callback_add_remove_address(
        const NCM_IF_Name_t interface_name,
        const NCM_IF_Address_t *address,
        const bool is_address_added)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface_status = NULL;
    ncm_server_conf_address_t   * l_address_conf = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_main_ppp_netconf_callback_add_remove_address");

    l_interface_status = ncm_server_main_find_interface_status_by_name(interface_name);
    if (NULL == l_interface_status)
    {
        NCM_LOG_ERROR(("Failed to find interface \"%s\".", l_interface_status));
        goto Error;
    }

    if (is_address_added)
    {
        l_status = ncm_server_ip_add_address_2(
                *ncm_server_main_get_interface_status_list(),
                interface_name,
                address,
                NCM_ADDRESSING_TYPE_PPP);
    }
    else
    {
        l_address_conf = ncm_server_conf_address_search_by_value(
                l_interface_status->AddressList,
                address);
        if (NULL == l_address_conf)
        {
            NCM_LOG_ERROR(("Failed to find in status the deleted PPP address."));
            l_status = NCM_STATUS_NO_EXIST;
            goto Error;
        }

        l_status = ncm_server_ip_del_address(
                *ncm_server_main_get_interface_status_list(),
                interface_name,
                l_address_conf);
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return;
}


static void ncm_server_main_apply_done(
        ncm_server_network_conf *conf_applied,
        SYSTEM_STATUS rtn_status,
        int32_t *timeout)
{
    SYSTEM_STATUS           l_status = NCM_STATUS_FAILURE;
    ncm_itc_msg_t           *l_apply_done_ack_msg = NULL;
    NCM_Configuration_t     l_conf_name = conf_applied->ConfName;
    IPC_ConnectionHandle    l_clientIPCID = conf_applied->ClientIPCID;
    uint32_t                l_clientSessionID = conf_applied->ClientSessionID;

    NCM_LOG_FN_ENTRY(("ncm_server_main_apply_done"));

    /* First of all, acknowledge the APPLY_DONE */
    l_apply_done_ack_msg = NCM_SERVER_ALLOC(sizeof(*l_apply_done_ack_msg));
    if (l_apply_done_ack_msg == NULL)
    {
        NCM_LOG_ERROR(("Failed to allocate the "
                    "APPLY_DONE_ACK ITC message."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        l_apply_done_ack_msg->type = ITC_APPLY_DONE_ACK;
        memset( &(l_apply_done_ack_msg->data),
                0,
                sizeof(l_apply_done_ack_msg->data));
        /* From here on, conf_applied can be liberated in the apply thread */
        l_status = ncm_server_thread_send(
                S_NCM_SERVER->ApplyThr,
                l_apply_done_ack_msg );
        if ( !SYSTEM_STATUS_IS_OK(l_status) )
        {
            NCM_LOG_ERROR(("Failed to send NCM APPLY_DONE_ACK ITC message: %#lx.",
                        l_status));
        }
        memset(l_apply_done_ack_msg, 0, sizeof(*l_apply_done_ack_msg));
        NCM_SERVER_FREE(l_apply_done_ack_msg);
        l_apply_done_ack_msg = NULL;
    }

    /* Then, wait for the jointure. */
    l_status = ncm_server_apply_stop(S_NCM_SERVER->ApplyThr);
    if ( !SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to destroy NCM APPLY THREAD: %#lx.",
                    l_status));
    }
    /*
     * Don't need to lock the current mutex
     * because no apply is in progress.
     */
    S_NCM_SERVER->ApplyThr = NULL;
    if ((l_clientIPCID != NCM_SERVER_IPC_HANDLE) ||
        (l_clientSessionID != NCM_SERVER_SESSION_ID))
    {
        ncm_ipc_msg_t   l_resp_ipc;
        /* Now, send the report by event stuff */
        NCM_LOG_INFO(("Inform users that the conf has been applied."));
        memset(&l_resp_ipc, 0, sizeof(l_resp_ipc));
        l_resp_ipc.type = SEND_EVENT;
        l_resp_ipc.data.send_evt.evt.events =
            NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED;
        l_resp_ipc.data.send_evt.evt.ncm_event_u.result =
            rtn_status;
        l_status = ncm_ipc_send(
                        s_my_thr.ipc,
                        l_clientIPCID,
                        l_clientSessionID,
                        &l_resp_ipc);
        if ( !SYSTEM_STATUS_IS_OK(l_status) )
        {
            NCM_LOG_ERROR(("Failed to send IPC response: %#lx.",
                        l_status));
        }
        else
        {
            NCM_LOG_INFO(("Sending event "
                        "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_APPLIED."));
        }
    }
    else
    {
        ncm_itc_msg_ipc_mrcv_t *l_close_ipc_mrcv = NULL;
        NCM_LOG_INFO(("Don't answer to the server "
                    "(Active apply)."));
        /*
         * If the NCMIsActive == false, NCM shall shutdown.
         * In that case, the conf shall not be closed.
         * Else, NCM shall go to active so that
         * the conf shall be closed.
         */
        if (S_NCM_SERVER->NCMIsActive == true)
        {
            /* Close the conf only if the server is Active */
            NCM_LOG_INFO(("Just close the apply conf"));
            l_close_ipc_mrcv = NCM_SERVER_ALLOC(sizeof(*l_close_ipc_mrcv));
            if (l_close_ipc_mrcv == NULL)
            {
                NCM_LOG_ERROR(("Failed to allocate the CLOSE_CONF "
                            "ITC message."));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                l_close_ipc_mrcv->conn = NCM_SERVER_IPC_HANDLE;
                l_close_ipc_mrcv->session_id = NCM_SERVER_SESSION_ID;
                l_close_ipc_mrcv->msg.type = CLOSE_CONF;
                /* We have to close the conf opened by the NCM_SERVER it-self. */
                (*timeout) = ncm_server_main_treat_ipc(
                        l_close_ipc_mrcv,
                        (*timeout));
                /* l_close_ipc_mrcv has been freed by the main thread */
            }
            /*
             * As the message came from the NCM server it-self,
             * that means that we are going to active or Shutdown
             * RunLevel (BOOT/DEFAULT_FACTORY, NEW conf)
             * So we have to close it.
             */
        }
        else
        {
            /* We are in shutdown run level, so just sem_post */
            NCM_LOG_INFO(("Just end the shutdown Run Level."));
            (void)sem_post(s_ncm_shutdown_apply);
        }
    }
    /* Unlock the Current Conf */
    if (l_conf_name != NCM_CONFIG_CURRENT)
    {
        SYSTEM_STATUS           l_st = NCM_STATUS_FAILURE;
        NCM_SESSION_Event_t  l_event;
        NCM_LOG_INFO(("Unlock the RUNNING conf."));

        /* Lock mutex before updating, as apply thread would have already unlocked it */
        NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        if (S_NCM_SERVER->CurrentConf != NULL)
        {
            S_NCM_SERVER->CurrentConf->ClientIPCID = 0U;
            S_NCM_SERVER->CurrentConf->ClientSessionID = 0U;
        }
        NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        memset(&l_event, 0, sizeof(l_event));

        l_event.events = NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE;
        l_event.ncm_event_u.config = l_conf_name;
        l_st = ncm_server_event_send_notifications(
                            &l_event,
                            s_my_thr.ipc);
        if ( !SYSTEM_STATUS_IS_OK(l_st) )
        {
            NCM_LOG_ERROR(("Failed to send notification about event "
                        "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE: %#lx.",
                            l_st));
        }
        else
        {
            NCM_LOG_INFO(("Sending event "
                        "NCM_SESSION_EVENT_TYPE_NCM_CONFIG_AVAILABLE."));
        }
    }
    else
    {
        /*
         * That means that the CURRENT conf has been opened
         * by the client. So, keep the CURRENT conf locked
         */
    }

    (void)conf_applied;  /* Make MISRA happy */

    NCM_LOG_FN_EXIT(l_status);
    return;
}


static void ncm_server_main_pre_shutdown(sem_t *sem)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;
    ncm_server_apply_arg_t *l_arg = NULL;
    NCM_LOG_FN_ENTRY(("ncm_server_main_pre_shutdown"));

    /* Reject any IPC/ITC command */
    S_NCM_SERVER->NCMIsActive = false;

    /* Set the s_ncm_shutdown_apply to notify that the Pre shutdown is finished */
    s_ncm_shutdown_apply = sem;
    if (S_NCM_SERVER->ApplyThr != NULL)
    {
        ncm_itc_msg_t   *l_apply_done_ack_msg = NULL;
        NCM_LOG_INFO(("Cancel the apply in progress."));

        /* First of all, acknowledge the APPLY_DONE */
        l_apply_done_ack_msg = NCM_SERVER_ALLOC(sizeof(*l_apply_done_ack_msg));
        if (l_apply_done_ack_msg == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate the "
                           "APPLY_DONE_ACK ITC message."));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            l_apply_done_ack_msg->type = ITC_APPLY_DONE_ACK;
            memset( &(l_apply_done_ack_msg->data),
                    0,
                    sizeof(l_apply_done_ack_msg->data));
            l_status = ncm_server_thread_send(
                            S_NCM_SERVER->ApplyThr,
                            l_apply_done_ack_msg );
            if ( !SYSTEM_STATUS_IS_OK(l_status) )
            {
                NCM_LOG_ERROR(("Failed to send NCM APPLY_DONE_ACK ITC message: %#lx.",
                            l_status));
            }
            memset(l_apply_done_ack_msg, 0, sizeof(*l_apply_done_ack_msg));
            NCM_SERVER_FREE(l_apply_done_ack_msg);
            l_apply_done_ack_msg = NULL;
        }

        /* Then, wait for the jointure. */
        l_status = ncm_server_apply_stop(S_NCM_SERVER->ApplyThr);
        if ( !SYSTEM_STATUS_IS_OK(l_status) )
        {
            NCM_LOG_ERROR(("Failed to destroy NCM APPLY THREAD: %#lx.",
                            l_status));
        }
        S_NCM_SERVER->ApplyThr = NULL;
    }

    /*
     * Don't need to lock the current mutex
     * as no apply is in progress.
     */
     if(NULL == S_NCM_SERVER )
    {
        NCM_LOG_ERROR(("S_NCM_SERVER = NULL !!! Memory corruption?"));

        /*Post the sem to unblock shudown process*/
        (void)sem_post(s_ncm_shutdown_apply);
    }
     else if((NULL == S_NCM_SERVER->CurrentConf ) || (NULL == S_NCM_SERVER->TemplateNewConf ))
    {
        NCM_LOG_ERROR(("NULL pointer: CurrentConf [%p] TemplateNewConf [%p]",
                    S_NCM_SERVER->CurrentConf, S_NCM_SERVER->TemplateNewConf));

        /*Post the sem to unblock shudown process*/
        (void)sem_post(s_ncm_shutdown_apply);
    }
     else
    {
        /* Force the lock of the current conf */
        S_NCM_SERVER->CurrentConf->ClientIPCID = NCM_SERVER_IPC_HANDLE;
        S_NCM_SERVER->CurrentConf->ClientSessionID = NCM_SERVER_SESSION_ID;
        S_NCM_SERVER->TemplateNewConf->ClientIPCID = NCM_SERVER_IPC_HANDLE;
        S_NCM_SERVER->TemplateNewConf->ClientSessionID = NCM_SERVER_SESSION_ID;
        l_arg = NCM_SERVER_ALLOC(sizeof(ncm_server_apply_arg_t));
        if (l_arg == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate arguments of apply."));
        }
        else
        {
            memset(l_arg, 0, sizeof(*l_arg));
            l_arg->ctx = &(s_my_thr.main_ctx);
            l_arg->current_conf_mutex = &(s_my_thr.CurrentConfMutex);
            l_arg->current_conf = &(S_NCM_SERVER->CurrentConf);
            l_arg->conf = S_NCM_SERVER->TemplateNewConf;
            l_arg->template_conf = S_NCM_SERVER->TemplateNewConf;
            l_arg->current_interface_status =
                    &(S_NCM_SERVER->CurrentInterfaceStatusList);
            l_arg->main_thr = &s_my_thr;
            l_arg->dhcp_retry = S_NCM_SERVER->DHCPRetry;
            l_status = ncm_server_apply_start(
                                l_arg,
                                &(s_my_thr.thr_ctx),
                                &S_NCM_SERVER->ApplyThr);
            if ( !SYSTEM_STATUS_IS_OK(l_status) )
            {
                NCM_LOG_ERROR(("Failed to start NCM APPLY THREAD: %#lx.",
                            l_status));
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return;
}

static SYSTEM_STATUS ncm_ssm_client_init()
{
	SYSTEM_STATUS   l_return = NCM_STATUS_FAILURE;
	SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;

	NCM_LOG_FN_ENTRY(("ncm_ssm_client_init"));
	
	l_return = ncm_ipc_create(
	            s_my_thr.thr,
	            &s_my_thr.ipc);

	if ( ! SYSTEM_STATUS_IS_OK(l_return) )
	{
		NCM_LOG_ERROR(("Unable to create the NCM IPC server: %lx.",
		            l_return));
		l_status = ncm_server_scheduler_del_fd_to_monitor(
		            s_my_thr.sched,
		            ncm_server_thread_get_itc_fd(s_my_thr.thr));
		if (! SYSTEM_STATUS_IS_OK(l_status) )
		{
		    NCM_LOG_ERROR(("Failed to delete the ITC file descriptor: %#lx.",
		                l_status));
		}
		l_status = ncm_server_scheduler_destroy(s_my_thr.sched);
		if (! SYSTEM_STATUS_IS_OK(l_status) )
		{
		    NCM_LOG_ERROR(("Failed to destroy the scheduler: %#lx.",
		                l_status));
		}
		l_status = ncm_server_thread_destroy(s_my_thr.thr);
		if (! SYSTEM_STATUS_IS_OK(l_status) )
		{
		    NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL "
		                "thread API: %#lx.", l_status));
		}
		l_status = SYSTEMUTIL_THR_MutexDestroy( &(s_my_thr.CurrentConfMutex));
		if (! SYSTEM_STATUS_IS_OK(l_status) )
		{
		    NCM_LOG_ERROR(("Failed to destroy the previously "
		                "created SYSTEMUTIL mutex: %#lx.",
		                l_status));
		}
		l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.main_ctx);
		if (! SYSTEM_STATUS_IS_OK(l_status) )
		{
		    NCM_LOG_ERROR(("Failed to destroy the previously "
		                "created SYSTEMUTIL context for double-linked list: %#lx.",
		                l_status));
		}
		l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.thr_ctx);
		if (! SYSTEM_STATUS_IS_OK(l_status) )
		{
		    NCM_LOG_ERROR(("Failed to destroy the previously "
		                "created SYSTEMUTIL context for thread: %#lx.",
		                l_status));
		}
		memset(&s_my_thr,
		        0,
		        sizeof(s_my_thr));
	}
	else
	{
		l_return = NCM_STATUS_OK;
	        NCM_LOG_INFO(("ncm_ssm_client_init has passed %u.",
	                    l_return));
	}
    NCM_LOG_FN_EXIT(l_return);
    return l_return;	
}
static void * ncm_server_main_main(void *aThread)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;
    ncm_server_thread_arg_t *l_thr_args = aThread;
    const ncm_server_main_t *l_main_thr= (const ncm_server_main_t *)l_thr_args->args;

    NCM_LOG_FN_ENTRY(("ncm_server_main_main"));

    NCM_COMMON_ASSERT(l_main_thr != NULL);
    NCM_COMMON_ASSERT(l_thr_args->itc != NULL);

    l_status = ncm_server_init();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the NCM main structure."));
    }
    else
    {
#ifndef CQ177024
        l_status = ncm_server_scheduler_set_windows_time(
                            ncm_server_main_get_sched(l_main_thr),
                            S_NCM_SERVER->EthCableMinPeriod);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_FATAL(("Failed to set the windows time to the scheduler for monitoring on Ethernet cable status: %#x.",
                        l_status));
        }
        else
        {
            l_status = ncm_server_scheduler_add_alarm(
                                ncm_server_main_get_sched(l_main_thr),
                                S_NCM_SERVER->EthCablePeriod,
                                ncm_server_main_ethernet_cable_status_callback,
                                NCM_SCHEDULER_ALARM_FLAG_REPEATED|NCM_SCHEDULER_ALARM_FLAG_PRECISE_TIME,
                                (void *)l_main_thr,
                                &(s_my_thr.eth_alarm_id));
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_FATAL(("Failed to add the alarm to the scheduler for monitoring on Ethernet cable status: %#x.",
                            l_status));
            }
            else
            {
#endif /* CQ177024 */
			l_status = ncm_ssm_client_init();
			if (!SYSTEM_STATUS_IS_OK(l_status))
			{
			    NCM_LOG_ERROR(("Failed to Init the SSM Client ."));
			}
			else
			{
		                l_status = ncm_server_scheduler_start(ncm_server_main_get_sched(l_main_thr));
		                if (!SYSTEM_STATUS_IS_OK(l_status))
		                {
		                    NCM_LOG_FATAL(("Failed to start the NCM_SERVER_MAIN scheduler: %#lx.\n",
		                                l_status));
		                }
			}
#ifndef CQ177024
            }
        }
#endif
    }

    /* Before leaving, free the parameter */
    NCM_SERVER_FREE(aThread);

    NCM_LOG_FN_EXIT(l_status);
    SYSTEMUTIL_THR_Exit( NULL );
    return NULL;
}

#ifndef CQ177024
static void ncm_server_main_ethernet_cable_status_callback(
        ncm_scheduler_handle_t *sched_hdl,
        void *user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_server_main_ethernet_cable_status_callback");

    l_status = ncm_server_event_ethernet_cable_event_manage(
            S_NCM_SERVER->CurrentInterfaceStatusList);
    if (l_status == NCM_STATUS_NO_EXIST)
    {
        /* TODO: SMA: Stop polling the Ethernet cable */
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to manage Ethernet cable event: %#x.", l_status));
    }
    else
    {
        /* MISRA */
    }
    (void)sched_hdl; /* MISRA */
    (void)user_ctx; /* MISRA */
    (void)intern_id; /* MISRA */

    return;
}
#endif /* !CQ177024 */


SYSTEM_STATUS ncm_server_main_handle_linklayer_up(const NCM_IF_Name_t interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    ncm_server_interface *l_interface = NULL;
    SYSTEMUTIL_DLIST_Count_t l_count = 0U;
    NCM_SESSION_Event_t l_event;

    DIAG_DECLARE_FUNCTION("ncm_server_main_handle_linklayer_up");

    NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
    if (NULL != S_NCM_SERVER->CurrentConf)
    {
        /* Check that there is at least one address and that the interface is UP */
        l_interface = NCM_Find_interface_by_name(
                            S_NCM_SERVER->CurrentConf->InterfaceList,
                            interface);
        if (l_interface == NULL)
        {
            NCM_LOG_WARN(("Failed to get the interface \"%s\" in the NCM_CONFIG_CURRENT.",
                          interface));
        }
        else if ((l_interface->Flags & ((uint32_t)NCM_IF_FLAG_UP))
                    != NCM_IF_FLAG_UP)
        {
            /*
            * Don't send event LINK-LOCAL and GLOBAL SET,
            * as the interface is not up.
            */
            NCM_LOG_INFO(("The interface \"%s\" is not UP.",
                        l_interface->Name));
            l_count = 0U;
        }
        else if (l_interface->DHCP_is_used == false)
        {
            l_ret = SYSTEMUTIL_DLIST_Count(
                            l_interface->AddressList,
                            &l_count);
            if ((l_ret == SYSTEMUTIL_STATUS_OK) ||
                (l_ret == SYSTEMUTIL_STATUS_NULL_POINTER))
            {
                l_ret = NCM_STATUS_OK;
            }
            else
            {
                l_count = 0U;
            }
        }
        else
        {
            /*
            * DHCP is used on this interface.
            * Wait for the notification about the renewal.
            * So, don't notify the LINK_LOCAL_NET_SET or the GLOBAL_NET_SET notification.
            */
            l_count = 0U;
        }
        if ((l_interface != NULL) &&
            (l_count > 0U))
        {
            ncm_server_event_ifname_content_init(
                    &l_event,
                    NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET,
                    l_interface->Name);
            l_ret = ncm_server_event_send_notifications(
                            &l_event,
                            s_my_thr.ipc);
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR(("Failed to send event notification: %#lx.",
                                l_ret));
#ifdef NCM_DEBUG
                l_status = l_ret;
#endif /*NCM_DEBUG*/
            }
            else
            {
                NCM_LOG_EVENT(("The event NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET should be fired."));
            }
        }
        else
        {
            /*
            * Don't send neither NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_SET
            * nor NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET
            */
        }
    }
    else
    {
        NCM_LOG_ERROR(("Current conf is NULL. Please close your confs."));
    }

    /* Check if the autoconf is enabled for the interface
     * if enabled, send a router solicitation. */
    if((NULL!=l_interface) && (l_interface->is_autoconf_enabled))
    {
        l_ret = xnet_autoconf_send_router_solicitation(l_interface->Name);
        if (0 != l_ret)
        {
            NCM_LOG_ERROR(("Failed to send IPv6 router solicitation on interface \"%s\": %#x.",
                    l_interface->Name,
                    errno));
            NCM_COMMON_PRINT_ERRNO();
        }
    }
    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");


    /* Restart the DHCP v4 is needed on this interface */
    l_ret = ncm_server_dhcp_restart(interface, false);

    if ((!SYSTEM_STATUS_IS_OK(l_ret)) &&
        (l_ret != NCM_STATUS_NO_EXIST))
    {
        NCM_LOG_ERROR(("Failed to restart DHCP v4 on \"%s\": %#lx.",
                        interface, l_ret));
        l_status = l_ret;
    }

    /* Restart the DHCP v6 is needed on this interface */
    l_ret = ncm_server_dhcp_restart(interface, true);

    if ((!SYSTEM_STATUS_IS_OK(l_ret)) &&
        (l_ret != NCM_STATUS_NO_EXIST))
    {
        NCM_LOG_ERROR(("Failed to restart DHCP v6 on \"%s\": %#lx.",
                        interface, l_ret));
        l_status = l_ret;
    }

    /* At the end, update the global state. */

    /* If this is the default interface, notify the link layer up to the global net status. */
    if (0 == strncmp(s_defaultLANInterface, interface, sizeof(NCM_IF_Name_t)))
    {
        l_status = ncm_server_event_global_status_notify_linklayer_up();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify link layer up to global status: %#lx.", l_status));
            l_status = NCM_STATUS_OK;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_main_handle_linklayer_down(const NCM_IF_Name_t interface )
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    NCM_SESSION_Event_t l_event;

    DIAG_DECLARE_FUNCTION("ncm_server_main_handle_linklayer_down");

    NCM_COMMON_ASSERT(NULL != interface);
    NCM_COMMON_ASSERT(0 != strlen(interface));

    ncm_server_event_ifname_content_init(
            &l_event,
            NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET,
            interface);
    l_ret = ncm_server_event_send_notifications(
                    &l_event,
                    s_my_thr.ipc);
    if (!SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_ERROR(("Failed to send event notification: %#lx.",
                        l_ret));
#ifdef NCM_DEBUG
        l_status = l_ret;
#endif /* NCM_DEBUG */
    }
    else
    {
        NCM_LOG_EVENT(("The event NCM_SESSION_EVENT_TYPE_LINK_LOCAL_NET_UNSET has been fired."));
    }

    /* If this is the default interface, notify the link layer down to the global net status. */
    if (0 == strncmp(s_defaultLANInterface, interface, sizeof(NCM_IF_Name_t)))
    {
        l_status = ncm_server_event_global_status_notify_linklayer_down();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify link layer down to global status: %#lx.", l_status));
            l_status = NCM_STATUS_OK;
        }
    }

    /* Pause DHCP if it is bound. */
    l_ret = ncm_server_dhcp_pause(interface, false);
    if ((!SYSTEM_STATUS_IS_OK(l_ret)) &&
        (l_ret != NCM_STATUS_NO_EXIST))
    {
        NCM_LOG_ERROR(("Error while trying to pause DHCPv4 on the interface \"%s\": %#lx.",
                    interface, l_ret));
    }
    else if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_INFO(("The DHCPv4 on the interface \"%s\" has been paused.",
                    interface));
    }
    else
    {
        /* Nothing to log if l_ret = NCM_STATUS_NO_EXIST */
    }

    /* Pause DHCP if it is bound. */
    l_ret = ncm_server_dhcp_pause(interface, true);
    if ((!SYSTEM_STATUS_IS_OK(l_ret)) &&
        (l_ret != NCM_STATUS_NO_EXIST))
    {
        NCM_LOG_ERROR(("Error while trying to pause DHCPv6 on the interface \"%s\": %#lx.",
                    interface, l_ret));
    }
    else if (SYSTEM_STATUS_IS_OK(l_ret))
    {
        NCM_LOG_INFO(("The DHCPv6 on the interface \"%s\" has been paused.",
                    interface));
    }
    else
    {
        /* Nothing to log if l_ret = NCM_STATUS_NO_EXIST */
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
static void ncm_server_main_itc_callback(
        ncm_scheduler_handle_t *sched_hdl,
        void *user_ctx,
        int fd)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_FAILURE;
    ncm_itc_t   *l_itc = (ncm_itc_t *)user_ctx;
    int32_t l_timeout = 0;
    ncm_itc_msg_t   l_msg;
    NCM_LOG_FN_ENTRY("ncm_server_main_itc_callback");

    l_status = ncm_itc_receive( l_itc,
                    &l_msg,
                    0);
    if ( SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_INFO(("received msg %d", l_msg.type ));
        switch(l_msg.type)
        {
            case ITC_RUN_LEVEL_REQUEST:
            {
                NCM_LOG_INFO(("received msg ITC_RUN_LEVEL_REQUEST" ));
                ncm_server_main_run_level_request(
                                    l_msg.data.msg_rlr.req,
                                    l_msg.data.msg_rlr.hdl);
                break;
            }
            case ITC_IPC_MSG_RECEIVED:
            {
                NCM_LOG_INFO(("received msg ITC_IPC_MSG_RECEIVED"));

                if (NULL == S_NCM_SERVER)
                {
                    NCM_LOG_FATAL(("Receive IPC message whereas NCM is not configured."));
                    break;
                }
                if (S_NCM_SERVER->NCMIsActive)
                {
                    l_timeout = ncm_server_main_treat_ipc(
                                    l_msg.data.msg_ipc,
                                    l_timeout);
                }
                else
                {
                    NCM_LOG_WARN(("Receive IPC message whereas NCM is not active."));
                }
                break;
            }
            case ITC_NO_MESSAGE:
            {
                NCM_LOG_WARN(("Wake up to receive no ITC message."));
                break;
            }
            case ITC_DYN_PROT_REGISTER:
            {
                NCM_LOG_INFO(("received ITC_DYN_PROT_REGISTER"));
                switch (l_msg.data.msg_dyn_prot.dyn_prot_reg->type)
                {
                    case NCM_DYNAMIC_PROTOCOL_PPP:
                    {
                        (void)ncm_server_ppp_register(
                               (NCM_PPP_Registration_t *)(void *)
                               (l_msg.data.msg_dyn_prot.dyn_prot_reg));
                        break;
                    }
                    case NCM_DYNAMIC_PROTOCOL_DHCP:
                    {
                        (void)ncm_server_dhcp_register(
                               (NCM_DHCP_Registration_t *)(void *)
                               (l_msg.data.msg_dyn_prot.dyn_prot_reg));
                        break;
                    }
                    case NCM_DYNAMIC_PROTOCOL_UNDEF:
                    case NCM_DYNAMIC_PROTOCOL_LASTVALUE:
                    default:
                    {
                        NCM_LOG_ERROR(("UNKNOWN Dynamic Protocol during registration."));
                        break;
                    }
                }
                break;
            }
            case ITC_DHCP_CALLBACK:
            {
                NCM_LOG_INFO(("received ITC_DHCP_CALLBACK on \"%s\".",
                            l_msg.data.dhcp_callback.interface));

                ncm_server_main_dhcp_callback(
                        l_msg.data.dhcp_callback.interface,
                        l_msg.data.dhcp_callback.rtn_status,
                        l_msg.data.dhcp_callback.dhcp_flags,
                        l_msg.data.dhcp_callback.dhcp_changes,
                        l_msg.data.dhcp_callback.is_v6);

                /*
                 * If apply in progress, forward this message to NCM_SERVER_APPLY
                 * to inform that DHCP has finished.
                 */
                if ((S_NCM_SERVER != NULL) && (S_NCM_SERVER->ApplyThr != NULL))
                {
                    l_status = ncm_server_thread_send(
                                    S_NCM_SERVER->ApplyThr,
                                    &l_msg);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to send the ITC_DHCP_CALLBACK during apply: %#lx.",
                                    l_status));
                    }
                }
                break;
            }
            case ITC_PPPD_CALLBACK:
            {
                NCM_LOG_INFO(("received ITC_PPPD_CALLBACK on \"%s\".",
                            l_msg.data.pppd_callback.interface));

                ncm_server_main_ppp_callback(
                        l_msg.data.pppd_callback.interface,
                        l_msg.data.pppd_callback.rtn_status);

                /* If apply in progress, forward this message to NCM_SERVER_APPLY */
                /* If PPPD succeeds, send the event LINK-LOCAL_SET */
                /*
                 * If PPPD succeeds and option DEFAULT_ROUTE and DNS are requested,
                 * send the event GLOBAL_SET.
                 */
                if ((S_NCM_SERVER != NULL) &&(S_NCM_SERVER->ApplyThr != NULL))
                {
                    l_status = ncm_server_thread_send(
                                    S_NCM_SERVER->ApplyThr,
                                    &l_msg);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to send the ITC_PPPD_CALLBACK during apply: %#lx.",
                                    l_status));
                    }
                }

                break;
            }
            case ITC_PPP_NETCONF_CALLBACK:
            {
                ncm_itc_struct_ppp_netconf_callback_t *ppp_data = l_msg.data.ppp_netconf_callback.ppp_data;

                NCM_LOG_INFO(("received ITC_PPP_NETCONF_CALLBACK"));

                /* Check if we are adding or removing an address */
                if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(ppp_data->ppp_changes, NCM_PPP_CHANGE_ADDRESS))
                {
                    /* First case : an address is added */
                    if (ppp_data->is_address_added)
                    {
                        NCM_LOG_INFO(("Add the PPP address on the interface \"%s\":", ppp_data->interface_name));
                        NCM_COMMON_DISPLAY_ADDRESS(&ppp_data->ppp_address, INFO);

                        /* Create interface */
                        l_status = ncm_server_main_ppp_netconf_callback_add_interface(ppp_data->interface_name);
                        if ((!SYSTEM_STATUS_IS_OK(l_status)) &&
                            (NCM_STATUS_EXIST != l_status))
                        {
                            NCM_LOG_ERROR(("Failed to add interface \"%s\": %#x.",
                                          ppp_data->interface_name,
                                          l_status));
                        }
                        else
                        {
                            if (NULL == S_NCM_SERVER)
                            {
                                NCM_LOG_FATAL(("Failed to add flags on PPP interface, server not configured"));
                                break;
                            }
                            /* Add flags */
                            if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(ppp_data->ppp_changes, NCM_PPP_CHANGE_FLAGS))
                            {
                                l_status = ncm_server_interface_set_flags(
                                      S_NCM_SERVER->CurrentInterfaceStatusList,
                                      ppp_data->interface_name,
                                      ppp_data->interface_flags);
                                if (!SYSTEM_STATUS_IS_OK(l_status))
                                {
                                    NCM_LOG_ERROR(("Failed to add flags on PPP interface")); /* Details are logged by a sub-function */
                                }
                            }

                            /* Add MTU */
                            if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(ppp_data->ppp_changes, NCM_PPP_CHANGE_MTU))
                            {
                               l_status = ncm_server_interface_set_mtu(
                                     S_NCM_SERVER->CurrentInterfaceStatusList,
                                     ppp_data->interface_name,
                                    ppp_data->mtu);
                               if (!SYSTEM_STATUS_IS_OK(l_status))
                               {
                                   NCM_LOG_ERROR(("Failed to add MTU on PPP interface")); /* Details are logged by a sub-function */
                               }
                            }

                            /* Add address */
                            ncm_server_main_ppp_netconf_callback_add_remove_address(ppp_data->interface_name,
                                                                                    &ppp_data->ppp_address,
                                                                                    true);
                            /* Add DNS servers */
                            if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(ppp_data->ppp_changes, NCM_PPP_CHANGE_DNS))
                            {
                                ncm_server_main_ppp_netconf_callback_dns_add(ppp_data->dns_address, ppp_data->dns_address_number);
                            }
                        }
                    }
                    else
                    {
                        /* Second case : an address is removed. We process this in the callback directly, to avoid
                        possible issues caused by PPP closing the interface at the same time. */
                    }
                }

                /* Free ppp_data and the DNS server array it contains */
                if (NULL != ppp_data->dns_address)
                {
                    ncm_server_free(&(ppp_data->dns_address), "ppp_data->dns_address");
                }
                ncm_server_free(&ppp_data, "ppp_data");
                break;
            }
            case ITC_APPLY_DONE:
            {
                NCM_LOG_INFO(("received ITC_APPLY_DONE of %s st:%#lx.",
                            NCM_COMMON_TRANSLATE_CONF_TO_STRING(((ncm_server_network_conf*)l_msg.data.apply_done.conf_applied)->ConfName),
                            l_msg.data.apply_done.rtn_status));
                ncm_server_main_apply_done(
                        (ncm_server_network_conf*)l_msg.data.apply_done.conf_applied,
                        l_msg.data.apply_done.rtn_status,
                        &l_timeout);
                break;
            }
            case ITC_PRE_SHUTDOWN:
            {
                NCM_LOG_INFO(("received ITC_PRE_SHUTDOWN with sem_t: %#lx",
                            l_msg.data.pre_shutdown.sem));
                ncm_server_main_pre_shutdown(l_msg.data.pre_shutdown.sem);
                break;
            }
            default:
            {
                NCM_LOG_INFO(("received unknown ITC msg type: %#lx",
                            l_msg.type));
                /* break; */
            }
        }
    }
    else
    {
        NCM_LOG_ERROR(("Failed to receive ITC messages: %#lx.\n",
                    l_status));
    }

    (void)sched_hdl; /* MISRA */

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}

SYSTEM_STATUS ncm_server_main_create(
    ncm_server_main_t        **thr )
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;
    SYSTEM_STATUS       l_return = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY(("ncm_server_main_create"));

    l_status = SYSTEMUTIL_CTX_ContextCreate(
                &(s_my_thr.main_ctx),
                ncm_server_util_systemutil_alloc,
                ncm_server_util_systemutil_free,
                (SYSTEMUTIL_CTX_PrintMsgFunc)ncm_server_util_systemutil_print_info,
                (SYSTEMUTIL_CTX_PrintErrFunc)ncm_server_util_systemutil_print_error);
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to create SYSTEMUTIL context for double-linked list: %#lx.",
                    l_status));
        l_return = NCM_STATUS_FAILURE;
        memset(&s_my_thr,
                0,
                sizeof(s_my_thr));
    }
    else
    {
        l_status = SYSTEMUTIL_CTX_ContextCreate(
                &(s_my_thr.thr_ctx),
                ncm_server_util_thread_alloc,
                ncm_server_util_thread_free,
                (SYSTEMUTIL_CTX_PrintMsgFunc)ncm_server_util_systemutil_print_info,
                (SYSTEMUTIL_CTX_PrintErrFunc)ncm_server_util_systemutil_print_error);
        if ( ! SYSTEM_STATUS_IS_OK(l_status) )
        {
            NCM_LOG_ERROR(("Failed to create SYSTEMUTIL context for threads: %#lx.",
                        l_status));
            l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.main_ctx);
            if (! SYSTEM_STATUS_IS_OK(l_status) )
            {
                NCM_LOG_ERROR(("Failed to destroy the previously "
                                "created SYSTEMUTIL context: %#lx.",
                                l_status));
            }
            memset(&s_my_thr,
                    0,
                    sizeof(s_my_thr));
            l_return = NCM_STATUS_FAILURE;
        }
        else
        {
            l_status = SYSTEMUTIL_THR_MutexInit( &(s_my_thr.CurrentConfMutex),
                                                 NULL,
                                                 s_my_thr.main_ctx);
            if ( ! SYSTEM_STATUS_IS_OK(l_status) )
            {
                NCM_LOG_ERROR(("Failed to initialise the SYSTEMUTIL mutex \"%s\": %#lx.",
                            NCM_SERVER_MAIN_THREAD_NAME, l_status));
                l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.main_ctx);
                if (! SYSTEM_STATUS_IS_OK(l_status) )
                {
                    NCM_LOG_ERROR(("Failed to destroy the previously "
                                "created SYSTEMUTIL context for double-linked list: %#lx.",
                                l_status));
                }
                l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.thr_ctx);
                if (! SYSTEM_STATUS_IS_OK(l_status) )
                {
                    NCM_LOG_ERROR(("Failed to destroy the previously "
                                "created SYSTEMUTIL context for thread: %#lx.",
                                l_status));
                }
                memset(&s_my_thr,
                        0,
                        sizeof(s_my_thr));
                l_return = NCM_STATUS_FAILURE;
            }
            else
            {
                l_return = ncm_server_scheduler_create(&(s_my_thr.main_ctx), &(s_my_thr.sched));
                if (!SYSTEM_STATUS_IS_OK(l_return))
                {
                    NCM_LOG_ERROR(("Unable to create the scheduler: %lx.",
                                l_return));
                    l_status = SYSTEMUTIL_THR_MutexDestroy( &(s_my_thr.CurrentConfMutex));
                    if (! SYSTEM_STATUS_IS_OK(l_status) )
                    {
                        NCM_LOG_ERROR(("Failed to destroy the previously "
                                    "created SYSTEMUTIL mutex: %#lx.",
                                    l_status));
                    }
                    l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.main_ctx);
                    if (! SYSTEM_STATUS_IS_OK(l_status) )
                    {
                        NCM_LOG_ERROR(("Failed to destroy the previously "
                                    "created SYSTEMUTIL context for double-linked list: %#lx.",
                                    l_status));
                    }
                    l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.thr_ctx);
                    if (! SYSTEM_STATUS_IS_OK(l_status) )
                    {
                        NCM_LOG_ERROR(("Failed to destroy the previously "
                                    "created SYSTEMUTIL context for thread: %#lx.",
                                    l_status));
                    }
                    memset(&s_my_thr,
                            0,
                            sizeof(s_my_thr));
                }
                else
                {
                    l_return = ncm_server_thread_create(
                            &(s_my_thr.thr_ctx),
                            NCM_SERVER_MAIN_THREAD_NAME,
                            ncm_server_main_main,
                            &(s_my_thr),
                            &(s_my_thr.thr));
                    if ( ! SYSTEM_STATUS_IS_OK(l_return) )
                    {
                        NCM_LOG_ERROR(("Failed to create the thread \"%s\": %#lx.",
                                    NCM_SERVER_MAIN_THREAD_NAME, l_return));
                        l_status = ncm_server_scheduler_destroy(s_my_thr.sched);
                        if (! SYSTEM_STATUS_IS_OK(l_status) )
                        {
                            NCM_LOG_ERROR(("Failed to destroy the scheduler: %#lx.",
                                        l_status));
                        }
                        l_status = SYSTEMUTIL_THR_MutexDestroy( &(s_my_thr.CurrentConfMutex));
                        if (! SYSTEM_STATUS_IS_OK(l_status) )
                        {
                            NCM_LOG_ERROR(("Failed to destroy the previously "
                                        "created SYSTEMUTIL mutex: %#lx.",
                                        l_status));
                        }
                        l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.main_ctx);
                        if (! SYSTEM_STATUS_IS_OK(l_status) )
                        {
                            NCM_LOG_ERROR(("Failed to destroy the previously "
                                        "created SYSTEMUTIL context for double-linked list: %#lx.",
                                        l_status));
                        }
                        l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.thr_ctx);
                        if (! SYSTEM_STATUS_IS_OK(l_status) )
                        {
                            NCM_LOG_ERROR(("Failed to destroy the previously "
                                        "created SYSTEMUTIL context for thread: %#lx.",
                                        l_status));
                        }
                        memset(&s_my_thr,
                                0,
                                sizeof(s_my_thr));
                    }
                    else
                    {
                        l_return = ncm_server_scheduler_add_fd_to_monitor(
                                s_my_thr.sched,
                                ncm_server_thread_get_itc_fd(s_my_thr.thr),
                                ncm_server_main_itc_callback,
                                (void *)ncm_server_thread_get_itc_handle(s_my_thr.thr));
                        if ( ! SYSTEM_STATUS_IS_OK(l_return) )
                        {
                            NCM_LOG_ERROR(("Unable to add the ITC fd to monitor: %lx.",
                                        l_return));
                            l_status = ncm_server_scheduler_destroy(s_my_thr.sched);
                            if (! SYSTEM_STATUS_IS_OK(l_status) )
                            {
                                NCM_LOG_ERROR(("Failed to destroy the scheduler: %#lx.",
                                            l_status));
                            }
                            l_status = ncm_server_thread_destroy(s_my_thr.thr);
                            if (! SYSTEM_STATUS_IS_OK(l_status) )
                            {
                                NCM_LOG_ERROR(("Failed to terminate SYSTEMUTIL "
                                            "thread API: %#lx.", l_status));
                            }
                            l_status = SYSTEMUTIL_THR_MutexDestroy( &(s_my_thr.CurrentConfMutex));
                            if (! SYSTEM_STATUS_IS_OK(l_status) )
                            {
                                NCM_LOG_ERROR(("Failed to destroy the previously "
                                            "created SYSTEMUTIL mutex: %#lx.",
                                            l_status));
                            }
                            l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.main_ctx);
                            if (! SYSTEM_STATUS_IS_OK(l_status) )
                            {
                                NCM_LOG_ERROR(("Failed to destroy the previously "
                                            "created SYSTEMUTIL context for double-linked list: %#lx.",
                                            l_status));
                            }
                            l_status = SYSTEMUTIL_CTX_ContextDestroy(s_my_thr.thr_ctx);
                            if (! SYSTEM_STATUS_IS_OK(l_status) )
                            {
                                NCM_LOG_ERROR(("Failed to destroy the previously "
                                            "created SYSTEMUTIL context for thread: %#lx.",
                                            l_status));
                            }
                            memset(&s_my_thr,
                                    0,
                                    sizeof(s_my_thr));
                        }
                        else
                        {
                            {
                                *thr = &s_my_thr;
                                l_return = NCM_STATUS_OK;
                            }
                        }
                    }
                }
            }
        }
    }

    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}

ncm_ipc_t *ncm_server_main_get_ipc(
    const ncm_server_main_t *main_thr )
{
    NCM_LOG_FN_ENTRY("ncm_server_main_get_ipc");

    NCM_COMMON_ASSERT( main_thr != NULL );

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return main_thr->ipc;
}

ncm_scheduler_handle_t *ncm_server_main_get_sched(
        const ncm_server_main_t * main_thr )
{
    NCM_COMMON_ASSERT( main_thr != NULL );
    return main_thr->sched;
}

/* TODO: Useless now. */
/*ncm_server_scheduler_alarm_id ncm_server_main_get_eth_alarm_id(
        const ncm_server_main_t * main_thr)
{
    NCM_COMMON_ASSERT( main_thr != NULL );
    return main_thr->eth_alarm_id;
}*/

SYSTEM_STATUS ncm_server_main_destroy(
        ncm_server_main_t *thr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEM_STATUS l_return = NCM_STATUS_OK;
    int l_fd = ncm_server_thread_get_itc_fd(thr->thr);

    NCM_LOG_FN_ENTRY("ncm_server_main_destroy");

    l_status = ncm_server_thread_destroy(thr->thr);
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to destroy the NCM_SERVER_MAIN THREAD: %#x.",
                    l_status));
        l_return = l_status;
    }
    l_status = ncm_server_scheduler_del_fd_to_monitor(thr->sched, l_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to delete the ITC file descriptor from the NCM_SERVER_MAIN SCHEDULER: %#x.",
                    l_status));
        l_return = l_status;
    }

    l_status = ncm_server_scheduler_destroy(thr->sched);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to destroy the NCM_SERVER_MAIN SCHEDULER: %#x.",
                    l_status));
        l_return = l_status;
    }

    l_status = ncm_ipc_destroy(&thr->ipc);
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to destroy IPC channel: %#x",
                    l_status));
        l_return = l_status;
    }
    l_status = SYSTEMUTIL_THR_MutexDestroy( &(s_my_thr.CurrentConfMutex));
    if (! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to destroy the "
                    "SYSTEMUTIL mutex: %#lx.",
                    l_status));
        l_return = l_status;
    }
    l_status = SYSTEMUTIL_CTX_ContextDestroy(thr->main_ctx);
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to destroy SYSTEMUTIL context for double-linked list: %#x",
                    l_status));
        l_return = l_status;
    }
    l_status = SYSTEMUTIL_CTX_ContextDestroy(thr->thr_ctx);
    if ( ! SYSTEM_STATUS_IS_OK(l_status) )
    {
        NCM_LOG_ERROR(("Failed to destroy SYSTEMUTIL context for thread: %#x",
                    l_status));
        l_return = l_status;
    }
    memset(&s_my_thr,
            0,
            sizeof(s_my_thr));

    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}


/*!
 * @brief  Get the default LAN interface from config file.
 */
SYSTEM_STATUS ncm_server_main_get_default_lan_interface_from_config_file(
        NCM_IF_Name_t interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_main_get_default_lan_interface_from_config_file"));

    if (0 == strncmp(s_configFileDefaultLANInterface, "", sizeof(NCM_IF_Name_t)))
    {
        NCM_LOG_ERROR(("No default LAN Interface in config file."));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    strncpy(interface, s_configFileDefaultLANInterface, sizeof(NCM_IF_Name_t));

    NCM_LOG_INFO(("Default LAN Interface in config file: %s", interface));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief  Get the default LAN interface. First retrieve it from kernel, then from config file.
 */
SYSTEM_STATUS ncm_server_main_get_default_lan_interface(
        NCM_IF_Name_t interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_main_get_default_lan_interface"));

    l_status = ncm_server_route_get_default_gateway_from_kernel(
            NULL,
            interface);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Interface was not found. take the value previously retrieved from config file. */
        l_status = ncm_server_main_get_default_lan_interface_from_config_file(interface);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get default LAN Interface from config file: %#x", l_status));
            goto Error;
        }
    }

    NCM_LOG_INFO(("Default LAN Interface: %s", interface));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



static SYSTEM_STATUS ncm_server_main_get_default_wan_interface_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * user_ctx,
        bool                      * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interfaceStatus = (ncm_server_interface_status *)data;
    NCM_IF_AddressingType_t l_addressingType = NCM_ADDRESSING_TYPE_UNCONFIGURED;

    NCM_LOG_FN_ENTRY(("ncm_server_main_get_default_wan_interface_foreach_func"));

    l_status = ncm_server_ip_get_addressing_type(
            NCM_SESSION_ILLEGAL_HANDLE,
            *list,
            l_interfaceStatus->Name,
            &l_addressingType);
    if (NCM_STATUS_NOT_SUPPORTED == l_status)
    {
        /* This interface has no IP capabilities: continue. */
        goto Error;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get addressing type of interface \"%s\": %#x.",
                l_interfaceStatus->Name,
                l_status));
        goto Error;
    }
    else
    {
        /* MISRA */
    }

    /* Found a configured DOCSIS interface. */
    /* Note: there is currently no selection based on the IP family. The last one is kept. */
    if ((NCM_ADDRESSING_TYPE_UNCONFIGURED != l_addressingType) &&
        (!NCM_SERVER_INTERFACE_STATUS_IS_HIDDEN(l_interfaceStatus)))
    {
        strncpy(user_ctx, l_interfaceStatus->Name, sizeof(NCM_IF_Name_t));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief  Get the default WAN interface. It must be a DOCSIS interface.
 * Priority is given to IPv6 enabled interface over IPv4.
 */
static SYSTEM_STATUS ncm_server_main_get_default_wan_interface(
        NCM_IF_Name_t interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_main_get_default_wan_interface"));

    strncpy(interface, "", sizeof(NCM_IF_Name_t));

    l_status = ncm_server_interface_status_list_filter_foreach(
            &S_NCM_SERVER->CurrentInterfaceStatusList,
            ncm_server_main_get_default_wan_interface_foreach_func,
            interface,
            NCM_IF_TYPE_DOCSIS,
            NCM_IF_ACCESS_ALL_METHODS);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process interface status list: %#x.", l_status));
        goto Error;
    }

    if (0 == strncmp(interface, "", sizeof(NCM_IF_Name_t)))
    {
        NCM_LOG_INFO(("No default WAN interface found."));
        l_status = NCM_STATUS_NO_INTERFACE;
    }
    else
    {
        NCM_LOG_INFO(("Default WAN interface: \"%s\".", interface));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


ncm_server_interface_status *ncm_server_main_find_interface_status_by_name(const NCM_IF_Name_t ifName)
{
    ncm_server_interface_status *l_if_status = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_find_interface_status_by_name"));

    l_if_status = ncm_server_interface_status_list_search_by_name(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            ifName);

    NCM_LOG_FN_EXIT(l_if_status);
    return l_if_status;
}


SYSTEM_STATUS ncm_server_main_add_new_interface_status(
        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#if 0
    NCM_SESSION_Event_t l_event;
#endif
    ncm_server_interface_status * l_existing_interface = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_add_new_interface_status"));

    l_existing_interface = ncm_server_interface_status_list_search_by_name(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            interface->Name);
    if (NULL != l_existing_interface)
    {
#ifdef NCM_DEBUG
        if ((l_existing_interface->type == interface->type) &&
            (l_existing_interface->accessMethod == interface->accessMethod)) {
            NCM_LOG_ERROR(("The interface \"%s\" already exists.", interface->Name));
        }
        else {
            NCM_LOG_ERROR(("The interface \"%s\" already exists BUT type(%u) or accessMethod(%u) are different(t:%u, a:%u).", interface->Name, l_existing_interface->type, l_existing_interface->accessMethod, interface->type, interface->accessMethod));
        }
#endif
        l_status = NCM_STATUS_EXIST;
        goto Error;
    }


    /* This could be asynch to avoid conflicts. Moreover we don't have the current list here. */
    /* PVA - NO, we need to know if we delete the allocated NGI context. */
    l_status = ncm_server_util_create_and_append_to_list(
            s_my_thr.main_ctx,
            &(S_NCM_SERVER->CurrentInterfaceStatusList),
            (void *)interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't allocate the memory for interface \"%s\": %#x.",
                interface->Name, l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Interface status created for \"%s\".", interface->Name));

    NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

#if 0
    /* CQ1191401: Add the interface in conf when it's a local one.
     * This is needed for the WiFi dongle, although this should be added also in all config.
     */
    if (!NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(interface->accessMethod))
    {
        ncm_server_interface * l_interface_config = NULL;
        l_status = ncm_server_conf_interface_append(
                &(S_NCM_SERVER->CurrentConf->InterfaceList),
                interface->Name,
                &l_interface_config,
                s_my_thr.main_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't add interface config for interface \"%s\": %#x.",
                    interface->Name, l_status));
            l_status = NCM_STATUS_OK;
        }
    }
#endif

    /* Create the corresponding interface config. */
    l_status = ncm_server_conf_dhcp_alg_append_interface(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            &(S_NCM_SERVER->CurrentConf->InterfaceList),
            interface->Name,
            s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't create DHCP ALG config for interface \"%s\": %#x.",
                interface->Name, l_status));
        l_status = NCM_STATUS_OK;
    }

    /* CQ1013606 */
    l_status = ncm_server_conf_wifi_append_interface(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            &(S_NCM_SERVER->CurrentConf->InterfaceList),
            interface->Name,
            s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't create WIFI config for interface \"%s\": %#x.",
                interface->Name, l_status));
        l_status = NCM_STATUS_OK;
    }

    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

    l_status = ncm_server_portmapping_mng_append_interface(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            interface->Name,
            s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failure when happening interface \"%s\" on Port Mapping config: %#x.",
                interface->Name, l_status));
        l_status = NCM_STATUS_OK;
    }


/* PVA - Generated in a separated function for now... */
#if 0
    /* Generate an event to notify this new device. */
    ncm_server_main_interface_generate_event(interface, l_event);
    memset(&l_event, 0, sizeof(l_event));
    l_event.events = NCM_SESSION_EVENT_TYPE_INTERFACE_ADDED;
    strncpy(l_event.ncm_event_u.interface, interface->Name, sizeof(interface->Name));

    l_status = ncm_server_event_send_notifications( &l_event, my_thr.ipc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to send notification about event \"%s\" for interface \"%s\": %#lx.",
                       ncm_common_event_itos(event),
                       interface->Name, l_status));
        goto Error;
    }
    else
    {
        NCM_LOG_INFO(("Sending event \"%s\" for interface \"%s\".",
                        ncm_common_event_itos(event),
                        interface->Name));
    }
#endif

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}




#if (defined(NCM_NGI_HELPER) || defined(NCM_UPNP_IGD))
#if 0
/* SMA: No more needed. */
/* DList comparison function. */
static int32_t ncm_server_main_interface_has_dhcp_gw(const void *interface, const void *dummy)
{
    int32_t l_ret = -1;
    ncm_server_interface *l_interface = (ncm_server_interface *)interface;

    NCM_LOG_FN_ENTRY("ncm_server_main_interface_has_dhcp_gw");

    if (l_interface != NULL)  {
        l_ret = (l_interface->DHCP_is_used
                && (l_interface->DHCPOptions & NCM_DHCP_GATEWAY)) ? 0 : -1;
    }
    else
    {
        if (interface == NULL) {
            NCM_LOG_INFO(("interface is NULL so that the comparison fails."));
        }
    }
    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}

static SYSTEM_STATUS ncm_server_main_get_dhcp_default_gateway(
        struct sockaddr_storage * gatewayAddr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node;
    ncm_server_interface  * l_dhcp_interface = NULL;
    struct sockaddr_in    * l_gateway_addr = (struct sockaddr_in *)(void *)gatewayAddr;
    NCM_AddressString_t     l_dhcp_gateway_str;

    NCM_LOG_FN_ENTRY("ncm_server_main_get_dhcp_default_gateway");

    /* Search the main DHCP interface. */
    NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
    l_node = SYSTEMUTIL_DLIST_Find(
                    S_NCM_SERVER->CurrentConf->InterfaceList,
                    NULL,
                    ncm_server_main_interface_has_dhcp_gw);
    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

    if (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == l_node)
    {
        NCM_LOG_WARN(("Unable to find a DHCP interface."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("A node has been found."));
    l_dhcp_interface = SYSTEMUTIL_DLIST_NodeGet(l_node);

    l_status = ncm_server_dhcp_get_options(l_dhcp_interface->Name, NULL, l_dhcp_gateway_str, NULL, NULL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_WARN(("Can't retrieve the DHCP options: %#lx.", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Return the gateway address. */
    (void)inet_pton((int)AF_INET, l_dhcp_gateway_str,
                    (void *)&(l_gateway_addr->sin_addr));
    /*l_gatewayAddr->sin_len = sizeof(gatewayAddr);*/
    l_gateway_addr->sin_family = AF_INET;
    l_gateway_addr->sin_port = 0;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_main_get_default_gateway(
        struct sockaddr_storage * gatewayAddr)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Route_t l_route;

    NCM_LOG_FN_ENTRY("ncm_server_main_get_default_gateway");


    /* First, try to retrieve the gateway from DHCP. */
    l_status = ncm_server_main_get_dhcp_default_gateway(gatewayAddr);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_WARN(("Can't retrieve the DHCP default gateway: %#lx."
                    " Trying static routes.", l_status));

        /* Search in the static routes. */
        /* TODO: PVA - Should not require mutex if correctly sequenced... */
        NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        l_status = ncm_server_route_get_default_route(S_NCM_SERVER->CurrentConf->RouteList, &l_route);
        NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't retrieve the default route: %#lx.", l_status));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        /* Return the default gateway. */
        memcpy(gatewayAddr, &l_route.gateway, sizeof(struct sockaddr_storage));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif



/*TODO: PVA - Remove this function from ncm_config.c */
extern int32_t NCM_Check_Interface_Name(
        const void *interface,
        const void *ifName);

SYSTEM_STATUS ncm_server_main_remove_interface(
        const NCM_IF_Name_t ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#if 0
    NCM_SESSION_Event_t l_event;
#endif
    SYSTEMUTIL_DLIST_ListNode_t l_node = NULL;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_remove_interface"));

    NCM_LOG_INFO(("Removing interface status \"%s\".", ifName));

/* PVA - Generated in a separated function for now... */
#if 0
    /* Generate an event to notify this removed device. */
    memset(&l_event, 0, sizeof(l_event));
    l_event.events = NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED;
    strncpy(l_event.ncm_event_u.interface, interface->Name, sizeof(interface->Name));

    l_status = ncm_server_event_send_notifications(&l_event, s_my_thr.ipc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to send notification about event "
                       "NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED for interface \"%s\": %#lx.",
                       interface->Name, l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    else
    {
        NCM_LOG_INFO(("Sending event NCM_SESSION_EVENT_TYPE_INTERFACE_REMOVED for interface \"%s\".",
                        interface->Name));
    }
#endif

    /* TODO: SMA:Remove dynamic interfaces */

    NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");


    /* CQ1013606 */
    l_status = ncm_server_conf_wifi_remove_interface(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            &(S_NCM_SERVER->CurrentConf->InterfaceList),
            ifName,
            s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't remove WIFI config for interface \"%s\": %#x.",
                l_interface->Name, l_status));
        l_status = NCM_STATUS_OK;
    }


    l_status = ncm_server_portmapping_mng_interface_removed(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            ifName,
            s_my_thr.main_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't remove interface \"%s\" for Port Mapping: %#x.",
                l_interface->Name, l_status));
        l_status = NCM_STATUS_OK;
    }

#if 0
    NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
    l_interface_config = NCM_Find_interface_by_name(
            S_NCM_SERVER->CurrentConf->InterfaceList,
            ifName);
    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
    if (l_interface_config != NULL)
    {
        ncm_server_interface_free_structure(l_interface_config);
        /*if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to delete interface config \"%s\": %#x.",
                    ifName, l_status));
            goto Error;
        }*/
    }
#endif

    /* Remove the interface status. */

    l_node = SYSTEMUTIL_DLIST_Find(
                    S_NCM_SERVER->CurrentInterfaceStatusList,
                    ifName,
                    NCM_Check_Interface_Name);

    if (l_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("The interface doesn't exists."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    l_status = SYSTEMUTIL_DLIST_Remove(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            l_node);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to remove the interface node form the list."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_interface = SYSTEMUTIL_DLIST_NodeGet(l_node);
    if (l_interface == NULL)
    {
        NCM_LOG_ERROR(("Failed to get the interface from its node."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    ncm_server_interface_status_free(&l_interface);

    l_status = SYSTEMUTIL_DLIST_NodeDestroy(l_node);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to delete the interface."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        NCM_LOG_INFO(("The interface has been deleted successfully."));
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_main_interface_generate_event(
        const ncm_server_interface_status * interface,
        NCM_SESSION_EventType_t eventType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_SESSION_Event_t l_event;

    NCM_LOG_FN_ENTRY(("ncm_server_main_interface_generate_event"));
    NCM_COMMON_ASSERT( interface != NULL );

    ncm_server_event_ifname_content_init(
            &l_event,
            eventType,
            interface->Name);

    l_status = ncm_server_event_send_notifications(&l_event, s_my_thr.ipc);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to send notification about event "
                       "\"%s\" for interface \"%s\": %#x.",
                       ncm_common_event_itos(eventType),
                       interface->Name, l_status));
        goto Error;
    }
    else
    {
        NCM_LOG_INFO(("Sending event \"%s\" for interface \"%s\".",
                        ncm_common_event_itos(eventType),
                        interface->Name));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif /* NCM_NGI_HELPER */

SYSTEM_STATUS ncm_server_main_event_subscribe(
        const NCM_SESSION_Event_t * event,
        ncm_server_event_cb_t callback,
        void * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t timeout = 2;
    ncm_server_event_subscriber l_event_subscriber = NCM_SERVER_EVENT_INVALID_SUBSCRIBER;

    NCM_LOG_FN_ENTRY(("ncm_server_main_event_subscribe"));

    NCM_COMMON_ASSERT( event != NULL );
    NCM_COMMON_ASSERT( callback != NULL );
    /*NCM_COMMON_ASSERT( user_ctx != NULL );*/

    ncm_server_event_init_and_fill_subscriber(
            &l_event_subscriber,
            0U,
            IPC_HANDLE_INVALID,
            callback,
            user_ctx);

    /* Subscribe to the event. */
    l_status = ncm_server_event_check_type_and_subscribe(
            event,
            &l_event_subscriber,
            S_NCM_SERVER->CurrentInterfaceStatusList,
            &timeout,
            0,     /*S_NCM_SERVER->EthCablePeriod, */
            s_my_thr.main_ctx);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to subscribe to events: %#lx.", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_COMMON_LOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");
    /* Send a notification if the condition is verified. */
    l_status = ncm_server_event_send_notif_if_true(
                                    s_my_thr.ipc,
                                    &l_event_subscriber,
                                    event,
                                    S_NCM_SERVER->CurrentConf,
                                    S_NCM_SERVER->CurrentInterfaceStatusList);
    NCM_COMMON_UNLOCK_MUTEX(&(s_my_thr.CurrentConfMutex),"CurrentConfMutex");

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_main_event_unsubscribe(
        const NCM_SESSION_Event_t * event,
        ncm_server_event_cb_t callback,
        void * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_event_subscriber l_event_subscriber = NCM_SERVER_EVENT_INVALID_SUBSCRIBER;

    NCM_LOG_FN_ENTRY(("ncm_server_main_event_unsubscribe"));

    NCM_COMMON_ASSERT( event != NULL );
    NCM_COMMON_ASSERT( callback != NULL );
    NCM_COMMON_ASSERT( user_ctx != NULL );

    ncm_server_event_init_and_fill_subscriber(
            &l_event_subscriber,
            0U,
            IPC_HANDLE_INVALID,
            callback,
            user_ctx);

    l_status = ncm_server_event_find_and_unsubscribe (
            event,
            &l_event_subscriber,
            S_NCM_SERVER->CurrentInterfaceStatusList);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to unsubscribe to events: %#lx.", l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0
/*!< @brief  reschedule an alarm node in the scheduler. */
SYSTEM_STATUS ncm_server_main_scheduler_reschedule_alarm(
        int msec_timeout,
        ncm_server_scheduler_alarm_id id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_handle_t * l_sched = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_scheduler_reschedule_alarm"));

    l_sched = ncm_server_main_get_sched(&s_my_thr);
    if (NULL == l_sched) {
        NCM_LOG_ERROR(("No scheduler available!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_scheduler_reschedule_alarm(l_sched, msec_timeout, id);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

/*! @brief  Add an alarm node in the scheduler. */
SYSTEM_STATUS ncm_server_main_scheduler_add_alarm(
        int msec_timeout,
        ncm_scheduler_alarm_cb alarm_callback,
        uint32_t option_flags,
        void * userctx,
        ncm_server_scheduler_alarm_id * id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_handle_t * l_sched = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_scheduler_add_alarm"));

    l_sched = ncm_server_main_get_sched(&s_my_thr);
    if (NULL == l_sched) {
        NCM_LOG_ERROR(("No scheduler available!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_scheduler_add_alarm(l_sched, msec_timeout, alarm_callback,
                                                option_flags, userctx, id);
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Delete an alarm node in the scheduler. */
SYSTEM_STATUS ncm_server_main_scheduler_del_alarm(
        ncm_server_scheduler_alarm_id id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_handle_t * l_sched = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_scheduler_del_alarm"));

    l_sched = ncm_server_main_get_sched(&s_my_thr);
    if (NULL == l_sched) {
        NCM_LOG_ERROR(("No scheduler available!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_scheduler_del_alarm(l_sched, id);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/* WP 1562.1 begin */
/*! @brief  Add an alarm node in the scheduler. */
SYSTEM_STATUS ncm_server_main_scheduler_reschedule_alarm(
        int msec_timeout,
        ncm_server_scheduler_alarm_id * id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_handle_t * l_sched = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_scheduler_reschedule_alarm"));

    l_sched = ncm_server_main_get_sched(&s_my_thr);
    if (NULL == l_sched) {
        NCM_LOG_ERROR(("No scheduler available!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_scheduler_reschedule_alarm(l_sched, msec_timeout,  id);
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
/* WP 1562.1 end */


/*! @brief  Add an fd_to_monitor node in the scheduler. */
SYSTEM_STATUS ncm_server_main_scheduler_add_fd_to_monitor(
        int fd,
        ncm_scheduler_fd_to_monitor_cb action_callback,
        void * userctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_handle_t * l_sched = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_scheduler_add_fd_to_monitor"));

    l_sched = ncm_server_main_get_sched(&s_my_thr);
    if (NULL == l_sched) {
        NCM_LOG_ERROR(("No scheduler available!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_scheduler_add_fd_to_monitor(
            l_sched, fd,
            action_callback,
            userctx);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Delete an fd_to_monitor node in the scheduler. */
SYSTEM_STATUS ncm_server_main_scheduler_del_fd_to_monitor(
        int fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_scheduler_handle_t * l_sched = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_main_scheduler_del_fd_to_monitor"));

    l_sched = ncm_server_main_get_sched(&s_my_thr);
    if (NULL == l_sched) {
        NCM_LOG_ERROR(("No scheduler available!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    l_status = ncm_server_scheduler_del_fd_to_monitor(l_sched, fd);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEMUTIL_CTX_Context ncm_server_main_get_context(void)
{
    return s_my_thr.main_ctx;
}


ncm_server_conf_route_list_t * ncm_server_main_get_route_status_list(void)
{
    return (&S_NCM_SERVER->routeStatusList);
}


ncm_server_interface_status_list_t * ncm_server_main_get_interface_status_list(void)
{
    return (&S_NCM_SERVER->CurrentInterfaceStatusList);
}


/*! @brief  Callback for the route added event. */
void ncm_server_main_route_added_cb(
        NCM_Route_t * route)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;
    bool l_isDefaultRoute = false, l_isV6 = false;

    NCM_LOG_FN_ENTRY("ncm_server_main_route_added_cb");

    NCM_COMMON_ASSERT( route != NULL );

    /* TODO: add the route in status, to mutualize some code with ncm_server_route_get_running_route_list */

    l_status = ncm_server_route_is_default_route_family(
            route, &l_isDefaultRoute, &l_isV6);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed get route default info: %#lx.", l_status));
        goto Error;
    }
    if (l_isDefaultRoute)
    {
        if (!l_isV6)
        {
            if (!NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(route->flags, NCM_ROUTE_FLAG_INTERFACE))
            {
                /* Log the error but ignore it anyway */
                NCM_LOG_INFO(("WARN: The IPv4 default route has no outgoing interface. So, no route for IPv4 multicast."));
            }
            else
            {
                /* Check if this is a new default interface. */
                if (0 != strncmp(s_defaultLANInterface, route->interface, sizeof(NCM_IF_Name_t)))
                {
                    bool l_carrier = false;

                    l_status = ncm_server_interface_get_carrier(
                            S_NCM_SERVER->CurrentInterfaceStatusList,
                            route->interface,
                            &l_carrier);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to get interface \"%s\" carrier: %#x.",
                                route->interface,
                                l_status));
                        l_status = NCM_STATUS_OK;
                    }
                    else
                    {
                        /* Store the default LAN interface name for future use. */
                        strncpy(s_defaultLANInterface, route->interface, sizeof(NCM_IF_Name_t));
                        NCM_LOG_INFO(("New default LAN interface \"%s\".", s_defaultLANInterface));

                        /* If the interface is connected, notify the link layer up to the global net status. */
                        if (l_carrier)
                        {
                            l_status = ncm_server_event_global_status_notify_linklayer_up();
                        }
                        else
                        {
                            l_status = ncm_server_event_global_status_notify_linklayer_down();
                        }
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to notify link layer %s to global status: %#lx.",
                                    l_carrier ? "up" : "down",
                                    l_status));
                            l_status = NCM_STATUS_OK;
                        }
                    }
                }

                /*
                 * CQ1617293: As the IPv4 default route has been added,
                 * before potentially notifying the GNS,
                 * the route for IPv4 multicast should also be added.
                 */
                l_status = ncm_server_conf_route_list_get_route_for_IPv4_multicast(
                        *g_route_list_status,
                        &l_route_conf);
                if (NCM_STATUS_NO_EXIST == l_status)
                {
                    /*
                     * As this route is managed internally of NCM,
                     * the addressing type is set to unconfigured
                     * in order to avoid match any filter by type.
                     */
                    l_status = ncm_server_route_add_for_IPv4_multicast_in_kernel(
                            route->interface,
                            NULL,
                            NULL,
                            NCM_ADDRESSING_TYPE_UNCONFIGURED);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        /* Log the error but ignore it anyway */
                        NCM_LOG_ERROR(("Failed to add the route for IPv4 multicast: %#lx.", l_status));
                    }
                }
                else if (SYSTEM_STATUS_IS_OK(l_status))
                {
                    /* Great, nothing to do, the route is already present. */
                }
                else
                {
                    NCM_LOG_ERROR(("Failed to search the route for IPv4 multicast: %#x", l_status));
                }
            }
        }

        l_status = ncm_server_event_global_status_notify_default_route_added(l_isV6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed set default route in global status: %#lx.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  Callback for the route deleted event. */
void ncm_server_main_route_deleted_cb(
        NCM_Route_t * route)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    ncm_server_conf_route_t * l_route_conf = NULL;
    bool l_isDefaultRoute = false, l_isV6 = false, l_dummy = false;

    NCM_LOG_FN_ENTRY("ncm_server_main_route_deleted_cb");

    NCM_COMMON_ASSERT( route != NULL );

    l_status = ncm_server_route_is_default_route_family(
            route, &l_isDefaultRoute, &l_isV6);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed get route default info: %#lx.", l_status));
        goto Error;
    }
    if (l_isDefaultRoute)
    {
        if (!l_isV6)
        {
            /*
             * CQ1617293: As the IPv4 default route has been deleted,
             * the route for IPv4 multicast should also be deleted.
             */
            l_status = ncm_server_conf_route_list_get_route_for_IPv4_multicast(
                    *g_route_list_status,
                    &l_route_conf);
            if (SYSTEM_STATUS_IS_OK(l_status))
            {
                l_status = ncm_server_xnet_route_del(l_route_conf,
                                              false,
                                              &l_dummy);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    /* Log the error but ignore it anyway */
                    NCM_LOG_ERROR(("Failed to delete the route for IPv4 multicast: %#x.", l_status));
                }
            }
        }
        /* Now, potentially notify the GNU */
        l_status = ncm_server_event_global_status_notify_default_route_deleted(l_isV6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to unset the default route in global status: %#lx.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  Callback for the route deleted pending event. */
void ncm_server_main_route_deleted_pending_cb(
        const NCM_Route_t * route)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    bool l_isDefaultRoute = false, l_isV6 = false;

    NCM_LOG_FN_ENTRY("ncm_server_main_route_deleted_pending_cb");

    NCM_COMMON_ASSERT( route != NULL );

    l_status = ncm_server_route_is_default_route_family(
            route, &l_isDefaultRoute, &l_isV6);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed get route default info: %#lx.", l_status));
        goto Error;
    }
    if (l_isDefaultRoute)
    {
        l_status = ncm_server_event_global_status_notify_default_route_deleted_pending(l_isV6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed unset default route in global status: %#lx.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  Callback for the IP address added event. */
void ncm_server_main_ip_address_added_cb(
        const NCM_IF_Name_t             ifName,
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    bool l_isV6 = false;

    NCM_LOG_FN_ENTRY("ncm_server_main_ip_address_added_cb");

    switch (address->ss_family)
    {
        case AF_INET:
        {
            l_isV6 = false;
            break;
        }
        case AF_INET6:
        {
            l_isV6 = true;
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("unsupported family: %#lx.", address->ss_family));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }

    if (!l_isV6 || ncm_server_address_v6_is_global(address))
    {
        l_status = ncm_server_event_global_status_notify_ip_address_added(l_isV6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify IP address added to global status: %#lx.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
}


/*! @brief  Callback for the IP deleted added event. */
void ncm_server_main_ip_address_deleted_cb(
        const NCM_IF_Name_t             ifName,
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    bool l_isV6 = false;
#if 1
    uint32_t l_ifNumAddresses = 0U;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_main_ip_address_deleted_cb");

    switch (address->ss_family)
    {
        case AF_INET:
        {
            l_isV6 = false;
            break;
        }
        case AF_INET6:
        {
            l_isV6 = true;
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("unsupported family: %#lx.", address->ss_family));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }

#if 1   /* Activate this code when it's making real behavior improvement. */
    l_status = ncm_server_ip_get_nb_addresses_2(
            S_NCM_SERVER->CurrentInterfaceStatusList,
            ifName,
            &l_ifNumAddresses,
            (l_isV6 ? NCM_FILTER_IPV6_GLOBAL_ENTRIES : NCM_FILTER_IPV4_ENTRIES));
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to count IP addresses on interface \"%s\": %#lx.",
                ifName, l_status));
        goto Error;
    }

    /* Notify about the deletion if no address is available on the interface anymore. */
    if (l_ifNumAddresses == 0U)
    {
        l_status = ncm_server_event_global_status_notify_ip_address_deleted(l_isV6);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to notify IP address deleted to global status: %#lx.", l_status));
            goto Error;
        }
    }
#else
    l_status = ncm_server_event_global_status_notify_ip_address_deleted(l_isV6);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to notify IP address deleted to global status: %#lx.", l_status));
        goto Error;
    }
#endif

Error:
    NCM_LOG_FN_EXIT(l_status);
}


void ncm_server_main_ip_address_duplicated_cb(
        const NCM_IF_Name_t     ifName,
        NCM_IP_AddressHandle_t  addressHandle)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;
    NCM_SESSION_Event_t l_event;

    NCM_LOG_FN_ENTRY("ncm_server_main_ip_address_duplicated_cb");

    NCM_LOG_INFO(("Address handle %#x on interface \"%S\" is duplicated.",
            addressHandle,
            ifName));

    ncm_server_event_ip_duplicate_address_detected_init(
            &l_event,
            addressHandle);

    l_status = ncm_server_event_send_notifications2(&l_event);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to notify the NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED event: %#lx.",
                l_status));
        goto Error;
    }

    NCM_LOG_MILESTONE(("The NCM_SESSION_EVENT_TYPE_IP_DUPLICATE_ADDRESS_DETECTED event has been notified."));

Error:
    NCM_LOG_FN_EXIT(l_status);
}


void ncm_server_main_dns_updated_cb(
        struct sockaddr_storage   * dnsAddress)
{
    NCM_LOG_FN_ENTRY("ncm_server_main_dns_updated_cb");

    NCM_LOG_INFO(("Deprecated"));

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}


void ncm_server_main_autoconf_dns_received_cb(
        struct sockaddr_storage   * dnsAddress)
{
    NCM_LOG_FN_ENTRY("ncm_server_main_autoconf_dns_received_cb");

    NCM_LOG_INFO(("Deprecated"));

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}


SYSTEM_STATUS ncm_server_main_get_conf_availability(
        ncm_server_network_conf  * current_conf,
        NCM_Configuration_t conf,
        bool * is_available)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_main_get_conf_availability"));

    *is_available = false;

    switch (conf)
    {
        case NCM_CONFIG_CURRENT:
        {
            if (current_conf == NULL)
            {
                NCM_LOG_INFO(("The Current conf is available"));
                *is_available = true;
            }
            else
            {
                if ((current_conf->ClientIPCID == 0U)
                      && (current_conf->ClientSessionID == 0U))
                {
                    NCM_LOG_INFO(("The Current conf is available"));
                    *is_available = true;
                }
                else
                {
                    NCM_LOG_INFO(("The Current conf is already used by client %#x : %#x.",
                             current_conf->ClientIPCID, current_conf->ClientSessionID));
                }
            }
            break;
        }
        case NCM_CONFIG_BOOT:
        {
            /* Deprecated. */
            break;
        }
        case NCM_CONFIG_DEFAULT_FACTORY:
        case NCM_CONFIG_NEW:
        {
            *is_available = true;
            break;
        }
        default:
        {
            NCM_LOG_ERROR(("Unhandled case : Invalid Conf!"));
            *is_available = false;
            l_status = NCM_STATUS_INVALID_PARAMETER;
            break;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
