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


/**************************/
/*        Include         */
/**************************/

#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>

#include <systemconfig.h>

#include <ncm.h>
#include <ncm_types.h>

#include <ncm_config.h>

#include <ncm_config_file.h>
#include <ncm_default_factory.h>
#include <ncm_server_util.h>
#include <ncm_server_address.h>
#include <ncm_server_route.h>
#include <ncm_server_conf_ip.h>
#include <ncm_server_xnet_main.h>
#include <ncm_server_moca.h>
#include <ncm_server_conf_moca.h>


/***************************************************************************
 *          Macros
 ***************************************************************************/

#if 1
#define NCM_CONFIG_FILE_GET_BOOLEAN_VALUE_GOTO_ERROR( handle, section_name, value_name, bvalue )\
    do {                                                                                        \
        l_status = SYSTEMCONFIG_GetBooleanValue(handle, section_name, value_name, bvalue );     \
        if (SYSTEMCONFIG_STATUS_OK != l_status)                                                 \
        {                                                                                       \
            NCM_LOG_ERROR(("Failed to retrieve \"[%s] %s\" boolean value: %#x.",                \
                    section_name, value_name));                                                 \
            l_status = NCM_STATUS_FAILURE;                                                      \
            goto Error;                                                                         \
        }                                                                                       \
        else {                                                                                  \
            l_status = NCM_STATUS_OK;                                                           \
        }                                                                                       \
    } while (0)


#define NCM_CONFIG_FILE_GET_INTEGER_VALUE_GOTO_ERROR( handle, section_name, value_name, uvalue )\
    do {                                                                                        \
        l_status = SYSTEMCONFIG_GetIntegerValue(handle, section_name, value_name, uvalue );     \
        if (SYSTEMCONFIG_STATUS_OK != l_status)                                                 \
        {                                                                                       \
            NCM_LOG_ERROR(("Failed to retrieve \"[%s] %s\" uint32 value: %#x.",                 \
                    section_name, value_name));                                                 \
            l_status = NCM_STATUS_FAILURE;                                                      \
            goto Error;                                                                         \
        }                                                                                       \
        else {                                                                                  \
            l_status = NCM_STATUS_OK;                                                           \
        }                                                                                       \
    } while (0)


#define NCM_CONFIG_FILE_GET_STRING_VALUE_GOTO_ERROR( handle, section_name, value_name,  p_buffer_length, buffer )\
    do {                                                                                        \
        l_status = SYSTEMCONFIG_GetStringValue(handle, section_name, value_name, p_buffer_length, buffer );     \
        if (SYSTEMCONFIG_STATUS_OK != l_status)                                                 \
        {                                                                                       \
            NCM_LOG_ERROR(("Failed to retrieve \"[%s] %s\" uint32 value: %#x.",                 \
                    section_name, value_name));                                                 \
            l_status = NCM_STATUS_FAILURE;                                                      \
            goto Error;                                                                         \
        }                                                                                       \
        else {                                                                                  \
            l_status = NCM_STATUS_OK;                                                           \
        }                                                                                       \
    } while (0)

#else

#define NCM_CONFIG_FILE_GET_INTEGER_VALUE_GOTO_ERROR( configHandle, section, keyword, value )  \
    do {                                                \
        l_status = SYSTEMCONFIG_GetIntegerValue(        \
                (configHandle),                         \
                (section),                              \
                (keyword),                              \
                &(value));                             \
        if (!SYSTEM_STATUS_IS_OK(l_status))             \
        {                                               \
            NCM_LOG_ERROR(("Failed to read config file integer value \"[%s] %s\": %#x.",    \
                    (section), (keyword), l_status));   \
            l_status = NCM_STATUS_FAILURE;              \
            goto Error;                                 \
        }                                               \
        else                                            \
        {                                               \
            /*NCM_LOG_INFO(("[%s] %s = %u", (section), (keyword), (value)));*/   \
            l_status = NCM_STATUS_OK;                   \
        }                                               \
    } while(0)


#define NCM_CONFIG_FILE_GET_BOOLEAN_VALUE_GOTO_ERROR( configHandle, section, keyword, value )  \
    do {                                                \
        l_status = SYSTEMCONFIG_GetBooleanValue(        \
                (configHandle),                         \
                (section),                              \
                (keyword),                              \
                &(value));                             \
        if (!SYSTEM_STATUS_IS_OK(l_status))             \
        {                                               \
            NCM_LOG_ERROR(("Failed to read config file boolean value \"[%s] %s\": %#x.",    \
                    (section), (keyword), l_status));   \
            l_status = NCM_STATUS_FAILURE;              \
            goto Error;                                 \
        }                                               \
        else                                            \
        {                                               \
            NCM_LOG_INFO(("[%s] %s = %s", (section), (keyword), (value)?"true":"false"));   \
            l_status = NCM_STATUS_OK;                   \
        }                                               \
    } while(0)


#define NCM_CONFIG_FILE_GET_STRING_VALUE_GOTO_ERROR( configHandle, section, keyword, p_buffer_length, buffer )  \
    do {                                                \
        l_status = SYSTEMCONFIG_GetStringValue(         \
                (configHandle),                         \
                (section),                              \
                (keyword),                              \
                (p_buffer_length),                      \
                (buffer));                              \
        if (!SYSTEM_STATUS_IS_OK(l_status))             \
        {                                               \
            NCM_LOG_ERROR(("Failed to read config file string value \"[%s] %s\": %#x.",    \
                    (section), (keyword), l_status));   \
            l_status = NCM_STATUS_FAILURE;              \
            goto Error;                                 \
        }                                               \
        else                                            \
        {                                               \
            NCM_LOG_INFO(("[%s] %s = %s", (section), (keyword), (buffer)));   \
            l_status = NCM_STATUS_OK;                   \
        }                                               \
    } while(0)
#endif


/***************************************************************************
 *          Static functions
 ***************************************************************************/

#ifdef MOCA_SUPPORTED
static SYSTEM_STATUS ncm_config_file_read_moca_config(
        SYSTEMCONFIG_HANDLE         configHandle,
        SYSTEMUTIL_CTX_Context      ctx,
        ncm_server_network_conf   * conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMCONFIG_HANDLE l_configHandle = configHandle;
    uint32_t    l_i = 0U, l_nb_moca_interface = 0U;
    NCM_IF_Name_t l_moca_name;
    ncm_server_interface *l_moca_interface = NULL;
    uint32_t l_moca_name_size = sizeof(NCM_IF_Name_t), l_password_size = sizeof(NCM_MOCA_Password_t);
    char      * l_moca_section = NULL;

    NCM_LOG_FN_ENTRY("ncm_config_file_read_moca_config");


    l_status = SYSTEMCONFIG_GetIntegerValue(
            l_configHandle,
            NCM_CONF_SECTION_NAME,
            NCM_SERVER_NB_MOCA_INTERFACES,
            &l_nb_moca_interface);
    if (l_status != SYSTEMCONFIG_STATUS_OK)
    {
        NCM_LOG_ERROR(("Failed to get the number of MOCA interfaces."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }


    NCM_LOG_INFO(("Number of MoCA interfaces: %lu.", l_nb_moca_interface));

    /* Section size +2 for the number of the interface, 1 for \n */
    l_moca_section = NCM_SERVER_ALLOC((uint32_t)strlen(NCM_SERVER_MOCA_SECTION_NAME) + (uint32_t)3U);

    for (l_i = 0U; (l_i < l_nb_moca_interface); l_i++)
    {
        sprintf(l_moca_section, "%s_%u", NCM_SERVER_MOCA_SECTION_NAME, (l_i+1U));

        l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                        l_moca_section,
                        NCM_SERVER_MOCA_INTERFACE_NAME,
                        &l_moca_name_size, l_moca_name);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("Failed to get MoCA interface name: %s.",
                        l_moca_section));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        NCM_LOG_INFO(("MoCA Interface name: %s.",l_moca_name));

        l_moca_interface = NCM_Find_interface_by_name(conf->InterfaceList, l_moca_name);
        if (NULL == l_moca_interface)
        {
            NCM_LOG_ERROR(("NCM DOESN'T KNOW MOCA INTERFACE: %s", l_moca_name));


        }
        else
        {
            ncm_server_moca_capabilties_t l_moca_capabilities;
            bool l_is_enabled = false;
            bool l_retrieve_default_config = true;

            /* If MoCA interface has "Wake on Beacon" capabilities, it may be up at startup.
             * Then, we don't apply the default configuration to keep it running.
             */
            l_status = ncm_server_moca_get_capabilities(
                    *ncm_server_main_get_interface_status_list(),
                    l_moca_name,
                    &l_moca_capabilities);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get MoCA capabilities on interface \"%s\": %#x.",
                        l_moca_name,
                        l_status));
                goto Error;
            }

            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_moca_capabilities.features, NCM_MOCA_FEATURE_WAKE_ON_BEACON))
            {
                l_status = ncm_server_interface_get_enabled(
                        *ncm_server_main_get_interface_status_list(),
                        l_moca_name,
                        &l_is_enabled);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to get MoCA enabled state of interface \"%s\": %#x.",
                            l_moca_name,
                            l_status));
                    goto Error;
                }

                /* If interface is up, it is exiting from passive standby.
                 * Keep it enabled and configured.
                 */
                if (l_is_enabled)
                {
                    l_retrieve_default_config = false;

                    /* Force the interface config to enabled if disabling was requested. */
                    l_moca_interface->isEnabled = true;
                    NCM_LOG_INFO(("The MoCA interface \"%s\" will stay %s as it's been configured for Wake on Beacon.",
                            l_moca_name,
                            ncm_common_enabled_to_str(l_moca_interface->isEnabled)));
                }
            }



            /* Allocate a MoCA config to be stored in the interface status, if needed. */
            if (l_moca_interface->moca_config == NULL)
            {
                l_status = ncm_server_conf_moca_alloc_config(&l_moca_interface->moca_config);
                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(("Failed to allocate MoCA configuration for interface \"%s\": %#x.",
                            l_moca_name,
                            l_status));
                    goto Error;
                }
            }

            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                            l_moca_section,
                            NCM_SERVER_MOCA_IS_OSP_DEVICE,
                            &l_moca_interface->moca_config->isOSPDevice);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get MOCA_IS_OSP_DEVICE for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_ENABLE_SINGLE_CHANNEL_MODE,
                                &l_moca_interface->moca_config->isSingleChannelModeEnabled);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get ENABLE_SINGLE_CHANNEL_MODE for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_IS_BRIDGING_ENABLED,
                                &l_moca_interface->moca_config->isBridgingSupported);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get IS_BRIDGING_SUPPORTED for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_IS_PREFERRED_NC,
                                &l_moca_interface->moca_config->isPreferredNC);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get IS_OSP_DEVICE for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_OPERATING_BAND,
                                &l_moca_interface->moca_config->operatingBand);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get OPERATING_BAND for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_CHANNEL_FREQUENCY,
                                &l_moca_interface->moca_config->operatingFrequency);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get CHANNEL_FREQUENCY for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_BEACON_CHANNEL,
                                &l_moca_interface->moca_config->beaconChannel);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get BEACON_CHANNEL for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_TABOO_START,
                                &l_moca_interface->moca_config->tabooStart);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get TABOO_START for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_TABOO_MASK,
                                &l_moca_interface->moca_config->tabooMask);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get TABOO_MASK for %s.", l_moca_name));
            }

            l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                                l_moca_section,
                                NCM_SERVER_MOCA_PASSWORD,
                                &l_password_size, l_moca_interface->moca_config->password);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_ERROR(("Failed to get PASSWORD for %s.", l_moca_name));
            }

            /* Override any SYSTEMCONFIG error. */
            l_status = NCM_STATUS_OK;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif /* MOCA_SUPPORTED */


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_config_file_update_for_default_conf(
        SYSTEMUTIL_CTX_Context ctx,
        ncm_server_network_conf *conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMCONFIG_HANDLE l_configHandle;
    NCM_LOG_FN_ENTRY("ncm_config_file_update_for_default_conf");

    l_status = SYSTEMCONFIG_OpenFile(NCM_DEFAULT_FACTORY_FILE_NAME,
                                   &l_configHandle);
    if (l_status != SYSTEMCONFIG_STATUS_OK)
    {
        NCM_LOG_INFO(("Can't open \"%s\" file: %#x.",
                    NCM_DEFAULT_FACTORY_FILE_NAME, l_status));
        l_status = NCM_STATUS_NO_CONFIG;
    }
    else
    {
        bool        l_keep_boot_entries;
        uint32_t    l_nb_interface = 0U, l_nb_entries = 0U, l_i = 0U, l_j = 0U;
        char       *l_interface_section =
            NCM_SERVER_ALLOC((uint32_t)strlen(NCM_INTERFACE_SECTION_NAME) + (uint32_t)3U); /* +2 for the number of interface and +1 for the \n */

        if (l_interface_section == NULL)
        {
            NCM_LOG_ERROR(("Failed to allocate the interface section name (%u bytes)",
                        (uint32_t)strlen(NCM_INTERFACE_SECTION_NAME) + (uint32_t)3U));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                NCM_CONF_SECTION_NAME,
                                NCM_SERVER_NB_INTERFACE, 
                                &l_nb_interface);
            if (l_status != SYSTEMCONFIG_STATUS_OK)
            {
                NCM_LOG_INFO(("Failed to get number of interface."));
                l_nb_interface = 0U;
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                NCM_LOG_INFO(("Number of interfaces : %lu.",
                            l_nb_interface));
                l_status = NCM_STATUS_OK;
            }

            for(l_i = 0U;
                (l_i < l_nb_interface) && SYSTEM_STATUS_IS_OK(l_status);
                l_i++)
            {
                NCM_IF_Name_t l_if_name;
                ncm_server_interface *l_interface = NULL;
                uint32_t l_interface_name_size = sizeof(l_if_name);

                sprintf(l_interface_section,
                        "%s%u",
                        NCM_INTERFACE_SECTION_NAME, (l_i+1U));
                l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                                    l_interface_section,
                                    NCM_SERVER_INTERFACE_NAME, 
                                    &l_interface_name_size, l_if_name);
                if (l_status != SYSTEMCONFIG_STATUS_OK)
                {
                    NCM_LOG_INFO(("Failed to get interface name: %s.",
                                l_interface_section));
                    l_status = NCM_STATUS_FAILURE;
                }
                else
                {
                    NCM_LOG_INFO(("Interface name : %s.",
                                l_if_name));
                    l_interface = NCM_Find_interface_by_name(
                                    conf->InterfaceList,
                                    l_if_name);

                    if (l_interface != NULL)
                    {
                        uint32_t    l_mtu = 0U, l_flags = 0U;
                        bool l_is_enabled = true;

                        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                            l_interface_section,
                                            NCM_SERVER_DHCP_OPTIONS, 
                                            &l_interface->DHCPOptions);
                        if (l_status != SYSTEMCONFIG_STATUS_OK)
                        {
                            NCM_LOG_INFO(("No DHCP on the interface \"%s\" in the NCM configuration.",
                                        l_if_name));
                            l_interface->DHCP_is_used = false;
                            l_interface->DHCPOptions = 0U;
                        }
                        else
                        {
                            NCM_LOG_INFO(("The DHCP options %#x will be configured on the interface \"%s\".",
                                        l_interface->DHCPOptions, l_if_name));
                            l_interface->DHCP_is_used = true;
                            l_interface->DHCP6_is_used = true;
                            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_interface->DHCPOptions, NCM_DHCP_GATEWAY))
                            {
                                conf->StateFlags |= NCM_SERVER_DEFAULT_ROUTE_DHCP;
                            }
                            if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_interface->DHCPOptions, NCM_DHCP_DNS))
                            {
                                NCM_COMMON_BITFIELD_SET_BIT(conf->StateFlags, NCM_SERVER_DNS_DHCP);
                            }
                        }

#if 1
                        /* If the autoconf is supported, we take care of the configuration of the IPv6 autoconfiguration (SLAAC). */
                        if (ncm_server_xnet_is_autoconf_supported())
                        {
                            bool l_is_autoconf_enabled = false;
                            uint32_t l_autoconf_options = NCM_IP_AUTOCONF_OPTION_NONE;

                            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                    l_interface_section,
                                    NCM_SERVER_STATELESS_ENABLE,
                                    &l_is_autoconf_enabled);
                            if (!SYSTEM_STATUS_IS_OK(l_status))
                            {
                                NCM_LOG_INFO(("No Stateless enabled on the interface \"%s\" in the NCM configuration: %#x.",
                                            l_if_name,l_status));
                                l_is_autoconf_enabled = false;
                            }

                            l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                    l_interface_section,
                                    NCM_SERVER_STATELESS_OPTIONS,
                                    &l_autoconf_options);
                            if (!SYSTEM_STATUS_IS_OK(l_status))
                            {
                                NCM_LOG_INFO(("No Stateless autoconf options enabled on the interface \"%s\" in the NCM configuration: %#x.",
                                            l_if_name,
                                            l_status));
                                l_autoconf_options = NCM_IP_AUTOCONF_OPTION_NONE;
                            }

                            NCM_LOG_INFO(("Stateless autoconf %s with options %#x on the interface \"%s\" in the NCM configuration: %#x.",
                                    ncm_util_enabled_to_str(l_is_autoconf_enabled),
                                    l_autoconf_options,
                                    l_if_name,
                                    l_status));

                            if (l_is_autoconf_enabled)
                            {
                                l_status = ncm_server_conf_ip_enable_autoconf(
                                        conf->InterfaceList,
                                        l_if_name,
                                        l_autoconf_options,
                                        &conf->StateFlags);
                            }
                            else
                            {
                                l_status = ncm_server_conf_ip_disable_autoconf(
                                        conf->InterfaceList,
                                        l_if_name,
                                        &conf->StateFlags);
                            }
                            if (!SYSTEM_STATUS_IS_OK(l_status))
                            {
                                NCM_LOG_ERROR(("Failed to %s Stateless autoconf with options %#x on the interface \"%s\" in the NCM configuration: %#x.",
                                        ncm_util_enabled_to_str(l_is_autoconf_enabled),
                                        l_autoconf_options,
                                        l_if_name,
                                        l_status));
                            }
                        }
#else
                        l_interface->is_autoconf_enabled= false;
                        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                                                    l_interface_section,
                                                                    NCM_SERVER_STATELESS_ENABLE,
                                                                    &l_interface->is_autoconf_enabled);
                        if (l_status != SYSTEMCONFIG_STATUS_OK)
                        {
                            NCM_LOG_INFO(("No Stateless enabled on the interface \"%s\" in the NCM configuration.l_status: 0x%x",
                                        l_if_name,l_status));
                            l_interface->autoconf_options= NCM_IP_AUTOCONF_OPTION_NONE;
                            l_interface->is_autoconf_enabled= false;
                        }
                        else
                        {
                            NCM_LOG_INFO(("Stateless enabled on the interface \"%s\" in the NCM configuration.l_status: 0x%x",
                                l_if_name, l_status));
                            if(false != l_interface->is_autoconf_enabled)
                            {
                                l_interface->autoconf_options= NCM_IP_AUTOCONF_OPTION_NONE;
                                l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                                                        l_interface_section,
                                                                        NCM_SERVER_STATELESS_OPTIONS,
                                                                        &l_interface->autoconf_options);
                                if (l_status != SYSTEMCONFIG_STATUS_OK)
                                {
                                    NCM_LOG_INFO(("No Stateless autoconf options enabled on the interface \"%s\" in the NCM configuration.",
                                                l_if_name));
                                    l_interface->autoconf_options= NCM_IP_AUTOCONF_OPTION_NONE;
                                    l_interface->is_autoconf_enabled= false;
                                }
                                else
                                {
                                    NCM_LOG_INFO(("The Stateless autoconf options %#x will be configured on the interface \"%s\".",
                                                l_interface->is_autoconf_enabled, l_if_name));
                                    l_interface->is_autoconf_enabled = true;
                                    conf->StateFlags |= NCM_SERVER_DEFAULT_ROUTE_AUTO_V6;
                                }
                            }
                        }
#endif

                        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                                                l_interface_section,
                                                                NCM_SERVER_IF_IS_ENABLED,
                                                                &l_is_enabled);
                        if (l_status != SYSTEMCONFIG_STATUS_OK)
                        {

                            NCM_LOG_INFO(("Keep the the interface \"%s\" enabled.", l_if_name));
                        }
                        else
                        {
                            l_interface->isEnabled = l_is_enabled;
                            NCM_LOG_INFO(("The interface \"%s\" will be %s.",
                                        l_if_name, ncm_common_enabled_to_str(l_interface->isEnabled)));
                        }

                        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                            l_interface_section,
                                            NCM_SERVER_IF_FLAGS, 
                                            &l_flags);
                        if (l_status != SYSTEMCONFIG_STATUS_OK)
                        {

                            NCM_LOG_INFO(("Keep the default flags (%#x) of the interface \"%s\".",
                                        l_interface->Flags, l_if_name));
                        }
                        else
                        {
                            l_interface->Flags = l_flags;
                            NCM_LOG_INFO(("The flags of the interface \"%s\" will be set to %#x.",
                                        l_if_name, l_interface->Flags));
                        }
                        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_interface_section,
                                NCM_SERVER_IF_MTU, 
                                &l_mtu);
                        if (l_status != SYSTEMCONFIG_STATUS_OK)
                        {
                            NCM_LOG_INFO(("Keep the default MTU (%lu) of the interface \"%s\".",
                                        l_interface->MTU, l_if_name));
                        }
                        else
                        {
                            l_interface->MTU = l_mtu;
                            NCM_LOG_INFO(("The MTU of the interface \"%s\" will be set to %lu.",
                                        l_if_name, l_interface->MTU));
                        }
                        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                        l_interface_section,
                                        NCM_SERVER_KEEP_IPV4_BOOT_ADDRESS,
                                        &l_keep_boot_entries);
                        if (SYSTEMCONFIG_STATUS_OK == l_status)
                        {
                            if (false == l_keep_boot_entries)
                            {
                                l_status = ncm_server_address_free_list(
                                                    &l_interface->AddressList, NCM_FILTER_IPV4_ENTRIES);
                                if (l_status == NCM_STATUS_OK)
                                {
                                    NCM_LOG_INFO(("The IPv4 address list of the interface \"%s\" "
                                                "will be deleted.", l_if_name));
                                }
                                else
                                {
                                    NCM_LOG_ERROR(("Can't remove the IPv4 address list "
                                                "of the interface \"%s\" from the NCM configuration: %#x",
                                                l_if_name, l_status));
                                }
                            }
                            else
                            {
                                NCM_LOG_INFO(("All IPv4 addresses will be kept on the interface \"%s\".", l_if_name));
                            }
                        }
                        else
                        {
                            NCM_LOG_INFO(("All IPv4 addresses will be kept on the interface \"%s\".", l_if_name));
                        }
                        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                                        l_interface_section,
                                        NCM_SERVER_KEEP_IPV6_BOOT_ADDRESS,
                                        &l_keep_boot_entries);
                        if (SYSTEMCONFIG_STATUS_OK == l_status)
                        {
                            if (false == l_keep_boot_entries)
                            {
                                l_status = ncm_server_address_free_list(
                                                    &l_interface->AddressList,
                                                    (NCM_FILTER_IPV6_GLOBAL_ENTRIES));
                                if (l_status == NCM_STATUS_OK)
                                {
                                    NCM_LOG_INFO(("The IPv6 address list of the interface \"%s\" "
                                                "will be deleted.", l_if_name));
                                }
                                else
                                {
                                    NCM_LOG_ERROR(("Can't remove the IPv6 address list "
                                                "of the interface \"%s\" from the NCM configuration: %#x",
                                                l_if_name, l_status));
                                }
                            }
                            else
                            {
                                NCM_LOG_INFO(("All IPv6 addresses will be kept on the interface \"%s\".", l_if_name));
                            }
                        }
                        else
                        {
                            NCM_LOG_INFO(("All IPv6 addresses will be kept on the interface \"%s\".", l_if_name));
                        }
                        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_interface_section,
                                NCM_SERVER_NB_ADD_ADDRESS, 
                                &l_nb_entries);
                        if (l_status != SYSTEMCONFIG_STATUS_OK)
                        {
                            NCM_LOG_INFO(("Not able to get the number of addresses to add on the interface \"%s\". So, not address will be added.",
                                        l_if_name));
                        }
                        else
                        {
                            char l_key_string_name[sizeof(NCM_ADD_ADDRESS_SECTION) + 3U /* strlen("99") + 1 strlen('\n') */] = "";
                            uint32_t l_address_string_size = (uint32_t)INET6_ADDRSTRLEN + (uint32_t)strlen("/128");
                            char l_address_string[INET6_ADDRSTRLEN + 4 /* strlen("/128") */];
                            NCM_IF_Address_t  l_if_address;

                            NCM_LOG_INFO(("Adding %u address%s to the interface \"%s\" of the ncm_default_factory configuration.",
                                        l_nb_entries, ((l_nb_entries>1)?"es":""), l_if_name));

                            for (l_j = 1U; l_j <= l_nb_entries; l_j++)
                            {
                                l_address_string_size = (uint32_t)INET6_ADDRSTRLEN + (uint32_t)strlen("/128");
                                (void)snprintf(l_key_string_name, sizeof(l_key_string_name), "%s%i", NCM_ADD_ADDRESS_SECTION, l_j);
                                l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                                                l_interface_section,
                                                l_key_string_name, 
                                                &l_address_string_size, l_address_string);
                                if (!SYSTEM_STATUS_IS_OK(l_status))
                                {
                                    NCM_LOG_ERROR(("Failed to get the IP address N#%u to add on the interface \"%s\": %#x",
                                                l_j, l_if_name, l_status));
                                    /* l_status = NCM_STATUS_OK;  Ignore that error */
                                }
                                else
                                {
                                    NCM_LOG_INFO(("Adding the address %s to the ncm_default_factory configuration.",
                                                l_address_string));
                                    memset(&l_if_address, 0, sizeof(l_if_address));
                                    l_status = ncm_server_util_get_if_address_from_string(l_address_string,
                                                    &l_if_address);
                                    if (!SYSTEM_STATUS_IS_OK(l_status))
                                    {
                                        NCM_LOG_ERROR(("Failed to translate the string \"%s\" into an NCM_IF_Address_t for the interface \"%s\": %#x",
                                                    l_address_string, l_if_name, l_status));
                                    }
                                    else
                                    {
                                        l_status = ncm_server_address_add(&(l_interface->AddressList), ctx, &l_if_address);
                                        if (!SYSTEM_STATUS_IS_OK(l_status) &&
                                            (NCM_STATUS_EXIST != l_status))
                                        {
                                            NCM_LOG_ERROR(("Failed to add the address \"%s\" on the interface \"%s\" into the configuration: %#x",
                                                        l_address_string, l_if_name, l_status));
                                        }
                                        else
                                        {
                                            NCM_LOG_INFO(("The address \"%s\" has been added on the interface \"%s\" to the ncm_default_factory configuration.",
                                                    l_address_string, l_if_name));
                                            l_status = NCM_STATUS_OK;
                                        }
                                    }
                                }
                            }
                        }
                        l_status = SYSTEMCONFIG_GetIntegerValue(l_configHandle,
                                l_interface_section,
                                NCM_SERVER_NB_DEL_ADDRESS, 
                                &l_nb_entries);
                        if (l_status != SYSTEMCONFIG_STATUS_OK)
                        {
                            NCM_LOG_INFO(("Not able to get the number of addresses to remove on the interface \"%s\". So, not address will be removed.",
                                        l_if_name));
                        }
                        else
                        {
                            char l_key_string_name[(sizeof(NCM_DEL_ADDRESS_SECTION)+ 3U /* 3U = strlen("99") + strlen('\0') */)] = "";
                            uint32_t l_address_string_size = (uint32_t)INET6_ADDRSTRLEN + (uint32_t)strlen("/128");
                            char l_address_string[INET6_ADDRSTRLEN + 4 /* = strlen("/128") */];
                            NCM_IF_Address_t  l_if_address;


                            NCM_LOG_INFO(("Removing %u address%s from the interface \"%s\" of the ncm_default_factory configuration.",
                                        l_nb_entries, ((l_nb_entries>1)?"es":""), l_if_name));
                            for (l_j = 1U; l_j <= l_nb_entries; l_j++)
                            {
                                (void)snprintf(l_key_string_name, sizeof(l_key_string_name), "%s%i", NCM_DEL_ADDRESS_SECTION, l_j);
                                l_status = SYSTEMCONFIG_GetStringValue(l_configHandle,
                                                l_interface_section,
                                                l_key_string_name, 
                                                &l_address_string_size, l_address_string);
                                if (!SYSTEM_STATUS_IS_OK(l_status))
                                {
                                    NCM_LOG_ERROR(("Failed to get the IP address N#%u to remove from the interface \"%s\": %#x",
                                                l_j, l_if_name, l_status));
                                    /* l_status = NCM_STATUS_OK;  Ignore that error */
                                }
                                else
                                {
                                    NCM_LOG_INFO(("Removing the address %s to the ncm_default_factory configuration.",
                                                l_address_string));
                                    memset(&l_if_address, 0, sizeof(l_if_address));
                                    l_status = ncm_server_util_get_if_address_from_string(l_address_string,
                                                    &l_if_address);
                                    if (!SYSTEM_STATUS_IS_OK(l_status))
                                    {
                                        NCM_LOG_ERROR(("Failed to translate the string \"%s\" into an NCM_IF_Address_t for the interface \"%s\": %#x",
                                                    l_address_string, l_if_name, l_status));
                                        /* l_status = NCM_STATUS_OK;  Ignore that error */
                                    }
                                    else
                                    {
                                        l_status = ncm_server_address_del(&(l_interface->AddressList), &l_if_address);
                                        if (!SYSTEM_STATUS_IS_OK(l_status) &&
                                            (NCM_STATUS_NO_EXIST != l_status))
                                        {
                                            NCM_LOG_ERROR(("Failed to remove the address \"%s\" on the interface \"%s\" into the configuration: %#x",
                                                        l_address_string, l_if_name, l_status));
                                            /* l_status = NCM_STATUS_OK;  Ignore that error */
                                        }
                                        else
                                        {
                                            NCM_LOG_INFO(("The address \"%s\" has been removed from the interface \"%s\" to the ncm_default_factory configuration.",
                                                    l_address_string, l_if_name));
                                            l_status = NCM_STATUS_OK;
                                        }
                                    }
                                }
                            }
                        }
                        l_status = NCM_STATUS_OK;
                    }
                    else
                    {
                        NCM_LOG_WARN(("NCM DOESN'T KNOW THE INTERFACE: %s.",
                                    l_if_name));
                        NCM_LOG_WARN(("NCM ignores the interface configuration."));
                    }
                }
            }
            NCM_SERVER_FREE(l_interface_section);
            l_interface_section = NULL;
        }

        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                        NCM_CONF_SECTION_NAME,
                        NCM_SERVER_KEEP_ALL_BOOT_ROUTE,
                        &l_keep_boot_entries);
        if (SYSTEMCONFIG_STATUS_OK == l_status)
        {
            if (false == l_keep_boot_entries)
            {
                /* Free the routes */
                l_status = ncm_server_route_free_list(&conf->RouteList);
                if (l_status == NCM_STATUS_OK)
                {
                    NCM_LOG_INFO(("The routes set at STB boot will be deleted."));
                }
                else
                {
                    NCM_LOG_ERROR(("Can't free and destroy the route list: %#x",
                                    l_status));
                }

                NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_STATIC);
                NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_STATIC_V6);
                /*conf->StateFlags &= ~(uint32_t)NCM_SERVER_DEFAULT_ROUTE_STATIC;*/
            }
            else
            {
                NCM_LOG_INFO(("All routes will be kept."));
            }
            l_status = NCM_STATUS_OK;
        }
        else
        {
            NCM_LOG_INFO(("All routes will be kept."));
            l_keep_boot_entries = true;
            l_status = NCM_STATUS_OK;
        }

        /* If the route are not kept, the default routes are already suppressed. */
        if (true == l_keep_boot_entries)
        {
            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                            NCM_CONF_SECTION_NAME,
                            NCM_SERVER_KEEP_BOOT_IPV4_DEFAULT_ROUTE,
                            &l_keep_boot_entries);
            if (SYSTEMCONFIG_STATUS_OK == l_status)
            {
                if (false == l_keep_boot_entries)
                {
                    NCM_Route_t l_default_route;

                    memset(&l_default_route, 0, sizeof(l_default_route));
                    l_default_route.flags = NCM_ROUTE_FLAG_NET;
                    l_default_route.destination.ss_family = (sa_family_t)AF_INET;
                    l_default_route.netmask.ss_family =(sa_family_t)AF_INET;

                    l_status = ncm_server_route_del_in_conf(&l_default_route, &conf->RouteList, &conf->StateFlags);
                    if ((l_status == NCM_STATUS_OK) ||
                        (NCM_STATUS_NO_EXIST == l_status))
                    {
                        NCM_LOG_INFO(("The IPv4 default route will be deleted."));
                        NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_STATIC);
                        /*conf->StateFlags &= ~(uint32_t)NCM_SERVER_DEFAULT_ROUTE_STATIC;*/

                    }
                    else
                    {
                        NCM_LOG_ERROR(("Can't free and destroy the IPv4 default route: %#x",
                                        l_status));
                    }
                }
                else
                {
                    NCM_LOG_INFO(("The IPv4 default route will be kept."));
                }
                l_status = NCM_STATUS_OK;
            }
            else
            {
                NCM_LOG_INFO(("The IPv4 default route will be kept."));
                l_status = NCM_STATUS_OK;
            }

#ifdef NCM_IPv6
            l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                            NCM_CONF_SECTION_NAME,
                            NCM_SERVER_KEEP_BOOT_IPV6_DEFAULT_ROUTE,
                            &l_keep_boot_entries);
            if (SYSTEMCONFIG_STATUS_OK == l_status)
            {
                if (false == l_keep_boot_entries)
                {
                    NCM_Route_t l_default_route;


                    memset(&l_default_route, 0, sizeof(l_default_route));
                    l_default_route.flags = NCM_ROUTE_FLAG_NET;
                    l_default_route.destination.ss_family = (sa_family_t)AF_INET6;
                    l_default_route.netmask.ss_family = (sa_family_t)AF_INET6;

                    l_status = ncm_server_route_del_in_conf(&l_default_route, &conf->RouteList, &conf->StateFlags);
                    if ((NCM_STATUS_OK == l_status) ||
                        (NCM_STATUS_NO_EXIST == l_status))
                    {
                        NCM_LOG_INFO(("The IPv6 default route will be deleted."));
                        NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DEFAULT_ROUTE_STATIC_V6);
                        /*conf->StateFlags &= ~(uint32_t)NCM_SERVER_DEFAULT_ROUTE_STATIC;*/
                    }
                    else
                    {
                        NCM_LOG_ERROR(("Can't free and destroy the IPv6 default route: %#x",
                                        l_status));
                    }
                }
                else
                {
                    NCM_LOG_INFO(("The IPv6 default route will be kept."));
                }
                l_status = NCM_STATUS_OK;
            }
            else
            {
                NCM_LOG_INFO(("The IPv6 default route will be kept."));
                l_status = NCM_STATUS_OK;
            }
#endif /* NCM_IPv6 */
        }

        l_status = SYSTEMCONFIG_GetBooleanValue(l_configHandle,
                        NCM_CONF_SECTION_NAME,
                        NCM_SERVER_KEEP_BOOT_DNS,
                        &l_keep_boot_entries);
        if (SYSTEMCONFIG_STATUS_OK == l_status)
        {
            if (false == l_keep_boot_entries)
            {
                memset(conf->DNSAddresses,
                        0,
                        sizeof(conf->DNSAddresses));
                NCM_COMMON_BITFIELD_UNSET_BIT(conf->StateFlags, NCM_SERVER_DNS_STATIC);
                NCM_LOG_INFO(("All DNS servers will be deleted."));
            }
            else
            {
                NCM_LOG_INFO(("All DNS servers are kept."));
            }
            l_status = NCM_STATUS_OK;
        }
        else
        {
            NCM_LOG_INFO(("All DNS servers are kept."));
            l_status = NCM_STATUS_OK;
        }

#ifdef MOCA_SUPPORTED
        l_status = ncm_config_file_read_moca_config(
                l_configHandle,
                ctx,
                conf);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to read MoCA configuration: %#x.", l_status));
            goto Error;
        }

Error:
#endif

        /* Finish to read the file so close it. */
        l_status = SYSTEMCONFIG_CloseFile(l_configHandle);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("Can't close \"%s\" file: %#x.",
                        NCM_DEFAULT_FACTORY_FILE_NAME, l_status));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            l_status = NCM_STATUS_OK;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_config_file_read_time_config(ncm_server_conf_time_t ** timeConf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMCONFIG_HANDLE l_configHandle = SYSTEMCONFIG_HANDLE_INVALID;
    ncm_server_conf_time_t * l_timeConf = NULL;
    bool l_isServerEnabled = false;
    uint32_t l_period = 0U, l_reqTimeout = 0U, l_retryDelay = 0U;

    NCM_LOG_FN_ENTRY("ncm_config_file_read_time_config");
    NCM_COMMON_ASSERT( NULL != timeConf );


    l_status = SYSTEMCONFIG_OpenFile(NCM_DEFAULT_FACTORY_FILE_NAME,
                                   &l_configHandle);
    if (l_status != SYSTEMCONFIG_STATUS_OK)
    {
        NCM_LOG_INFO(("Can't open \"%s\" file: %#x.",
                    NCM_DEFAULT_FACTORY_FILE_NAME, l_status));
        l_status = NCM_STATUS_NO_CONFIG;
        goto Error;
    }
    else
    {
        l_status = NCM_STATUS_OK;
    }

    /* Time server enable state. */
    NCM_CONFIG_FILE_GET_BOOLEAN_VALUE_GOTO_ERROR(
            l_configHandle,
            NCM_TIME_CONF_SECTION_NAME,
            NCM_SERVER_TIME_IS_SERVER_ENABLED,
            &l_isServerEnabled);

    /* Time synchronization period. */
    NCM_CONFIG_FILE_GET_INTEGER_VALUE_GOTO_ERROR(
            l_configHandle,
            NCM_TIME_CONF_SECTION_NAME,
            NCM_SERVER_TIME_PERIOD,
            &l_period);

    /* Time synchronization request timeout. */
    NCM_CONFIG_FILE_GET_INTEGER_VALUE_GOTO_ERROR(
            l_configHandle,
            NCM_TIME_CONF_SECTION_NAME,
            NCM_SERVER_TIME_REQUEST_TIMEOUT,
            &l_reqTimeout);

    /* Time synchronization retry delay. */
    NCM_CONFIG_FILE_GET_INTEGER_VALUE_GOTO_ERROR(
            l_configHandle,
            NCM_TIME_CONF_SECTION_NAME,
            NCM_SERVER_TIME_RETRY_DELAY,
            &l_retryDelay);

    /* Create and fill the config */
    l_status = ncm_server_conf_time_create(&l_timeConf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create Time config: %#x.", l_status));
        goto Error;
    }

    l_status = ncm_server_conf_time_server_set_enable(l_timeConf, l_isServerEnabled);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to fill Time config: %#x.", l_status));
        goto Error;
    }
    l_status = ncm_server_conf_time_set_period(l_timeConf, l_period);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to fill Time config: %#x.", l_status));
        goto Error;
    }
    l_status = ncm_server_conf_time_set_request_timeout(l_timeConf, l_reqTimeout);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to fill Time config: %#x.", l_status));
        goto Error;
    }
    l_status = ncm_server_conf_time_set_retry_delay(l_timeConf, l_retryDelay);
    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        NCM_LOG_ERROR(("Failed to fill Time config: %#x.", l_status));
        goto Error;
    }

Error:
    /* Finish to read the file so close it. */
    if (SYSTEMCONFIG_HANDLE_INVALID != l_configHandle)
    {
        l_status = SYSTEMCONFIG_CloseFile(l_configHandle);
        if (l_status != SYSTEMCONFIG_STATUS_OK)
        {
            NCM_LOG_ERROR(("Can't close \"%s\" file: %#x.",
                        NCM_DEFAULT_FACTORY_FILE_NAME, l_status));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
        else
        {
            l_status = NCM_STATUS_OK;
        }
    }

    if (!SYSTEM_STATUS_IS_OK(l_status)) {
        (void)ncm_server_conf_time_delete(&l_timeConf);
    }

    /* Return the config. */
    *timeConf = l_timeConf;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_config_file_section_read_interface_attributes(
        SYSTEMCONFIG_HANDLE     configHandle,
        const char            * section,
        uint32_t              * attributes)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_is_ignored = false, l_is_hidden = false, l_is_carrier_detectable = false, l_is_default_lan = false;
    uint32_t l_if_attributes = 0U;

    NCM_LOG_FN_ENTRY("ncm_config_file_section_read_interface_attributes");


    NCM_CONFIG_FILE_GET_BOOLEAN_VALUE_GOTO_ERROR(
            configHandle,
            section,
            NCM_SERVER_INTERFACE_IGNORED,
            &l_is_ignored);

    /* We don't need other attributes as the interface should be ignored. */
    if (!l_is_ignored)
    {
        NCM_CONFIG_FILE_GET_BOOLEAN_VALUE_GOTO_ERROR(
                configHandle,
                section,
                NCM_SERVER_INTERFACE_IS_DEFAULT_ONE,
                &l_is_default_lan);

        NCM_CONFIG_FILE_GET_BOOLEAN_VALUE_GOTO_ERROR(
                configHandle,
                section,
                NCM_SERVER_INTERFACE_HIDDEN,
                &l_is_hidden);

        NCM_CONFIG_FILE_GET_BOOLEAN_VALUE_GOTO_ERROR(
                configHandle,
                section,
                NCM_SERVER_INTERFACE_IS_CARRIER_DETECTABLE,
                &l_is_carrier_detectable);
    }
    else
    {
        /* If an interface is ignored, it is also hidden. */
        l_is_hidden = true;
        l_is_default_lan = false;
        l_is_carrier_detectable = false;
    }

    /* Fill the attribute bitfield. */
    if (l_is_ignored)
    {
        NCM_COMMON_BITFIELD_SET_BIT(l_if_attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_IGNORED);
    }
    if (l_is_hidden)
    {
        NCM_COMMON_BITFIELD_SET_BIT(l_if_attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_HIDDEN);
    }
    if (l_is_carrier_detectable)
    {
        NCM_COMMON_BITFIELD_SET_BIT(l_if_attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_CARRIER_DETECTABLE);
    }
    if (l_is_default_lan)
    {
        NCM_COMMON_BITFIELD_SET_BIT(l_if_attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_DEFAULT_LAN);
    }

    /* Return the attributes. */
    *attributes = l_if_attributes;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_config_file_get_interface_attributes(
        const char            * fileName,
        NCM_IF_Name_t           ifName,
        uint32_t              * attributes)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMCONFIG_HANDLE l_configHandle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t l_interface_nb = 0U, l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_config_file_get_interface_attributes");
    NCM_COMMON_ASSERT(attributes != NULL);
    NCM_COMMON_ASSERT(fileName != NULL);

    if (0 == fileName[0])
    {
        NCM_LOG_ERROR(("Invalid file name."));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    l_status = SYSTEMCONFIG_OpenFile(
            fileName,
            &l_configHandle);
    if (l_status != SYSTEMCONFIG_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't open \"%s\" file: %#x.",
                fileName, l_status));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }
    else
    {
        l_status = NCM_STATUS_OK;
    }


    /* Get the number of interfaces which has some parameters. */
    NCM_CONFIG_FILE_GET_INTEGER_VALUE_GOTO_ERROR(
            l_configHandle,
            NCM_BEHAVIOUR_SECTION_NAME,
            NCM_SERVER_INTERFACE_NB_OF_INTERFACES,
            &l_interface_nb);


    for (l_i = 0U; l_i < l_interface_nb; l_i++)
    {
        char                        l_section_str[64];
        NCM_IF_Name_t               l_current_ifname;
        uint32_t                    l_interface_name_length = ((uint32_t)sizeof(NCM_IF_Name_t) - 1U);

        /* Build the section option name. */
        (void)snprintf(l_section_str, sizeof(l_section_str), "%s%u", NCM_SERVER_INTERFACE_SECTION_PRENAME, (l_i+1U));

        /* Get the interface name. */
        NCM_CONFIG_FILE_GET_STRING_VALUE_GOTO_ERROR(
                l_configHandle,
                l_section_str,
                NCM_SERVER_INTERFACE_NAME,
                &l_interface_name_length,
                l_current_ifname);

        l_current_ifname[l_interface_name_length] = '\0';

        /* If it's the interface we are looking for, get the attributes.
         * Otherwise continue.
         */
        if (0 == strncmp(l_current_ifname, ifName, sizeof(NCM_IF_Name_t)))
        {
            l_status = ncm_config_file_section_read_interface_attributes(
                    l_configHandle,
                    l_section_str,
                    attributes);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to read interface attributes from file \"%s\" section \"%s\": %#x",
                        fileName,
                        l_section_str,
                        l_status));
                goto Error;
            }

            l_status = NCM_STATUS_OK;
            break; /* Interface found: leave now. */
        }
        else
        {
            /* Default return value if the interface is not found in config file. */
            l_status = NCM_STATUS_NO_EXIST;
        }
    }

Error:
    if (SYSTEMCONFIG_HANDLE_INVALID != l_configHandle)
    {
        SYSTEM_STATUS ll_status = SYSTEMCONFIG_CloseFile(l_configHandle);
        if (!SYSTEM_STATUS_IS_OK(ll_status))
        {
            NCM_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed: %#x", ll_status));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_config_file_read_interfaces_internal(
                SYSTEMCONFIG_HANDLE                     configHandle,
                ncm_server_interface_status_list_t    * interfaceList,
                NCM_IF_Name_t                           configFileDefaultLANInterface,
                SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS                l_status = NCM_STATUS_OK;
    uint32_t                     l_interface_nb = 0U, l_i = 0U, l_if_attributes = 0U;
    char                         l_section_str[64];
    NCM_IF_Name_t                l_if_name;
    uint32_t                     l_interface_name_length = ((uint32_t)sizeof(NCM_IF_Name_t) - 1U);
    ncm_server_interface_status *l_if_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_config_file_read_interfaces_internal");


    /* Reset the value of default interface. */
    memset(configFileDefaultLANInterface, 0, sizeof(NCM_IF_Name_t));

    /* Get the number of interfaces which has some parameters. */
    l_status = SYSTEMCONFIG_GetIntegerValue(configHandle,
            NCM_BEHAVIOUR_SECTION_NAME,
            NCM_SERVER_INTERFACE_NB_OF_INTERFACES,
            &l_interface_nb);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the number of interfaces with parameters \"%s\": %#x.",
                NCM_SERVER_INTERFACE_NB_OF_INTERFACES, l_status));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    for (l_i = 0U; l_i < l_interface_nb; l_i++)
    {
        /* Initialise any parameter for each loop. */
        l_if_attributes = 0U;
        l_if_status = NULL;
        memset(&l_if_name, 0, sizeof(l_if_name));
        l_interface_name_length = ((uint32_t)sizeof(NCM_IF_Name_t) - 1U);

        /* Build the section option name. */
        (void)snprintf(l_section_str, sizeof(l_section_str), "%s%u", NCM_SERVER_INTERFACE_SECTION_PRENAME, (l_i+1U));

        /* Get the interface name. */
        l_status = SYSTEMCONFIG_GetStringValue(configHandle,
                l_section_str,
                NCM_SERVER_INTERFACE_NAME,
                &l_interface_name_length, l_if_name);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
#ifdef NCM_SERVER_CONFIG_FILE_HANDLE_MISSING_VALUES
            NCM_LOG_INFO(("No interface name \"%s\": %#x. Parse is now terminated.",
                    NCM_SERVER_INTERFACE_NAME, l_status));

            /* No option specified. Exit from this section reading. */
            l_status = NCM_STATUS_OK;
#else
            NCM_LOG_ERROR(("No interface name \"%s\": %#x.",
                    NCM_SERVER_INTERFACE_NAME, l_status));
            l_status = NCM_STATUS_FAILURE;
#endif
            goto Error;
        }
        l_if_name[l_interface_name_length] = '\0';

        NCM_LOG_INFO(("Obtained an interface from config file:"));
        NCM_LOG_INFO(("- name = \"%s\"", l_if_name));

        l_status = ncm_config_file_section_read_interface_attributes(
                configHandle,
                l_section_str,
                &l_if_attributes);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to read interface attributes from section \"%s\": %#x",
                    l_section_str,
                    l_status));
            goto Error;
        }

        NCM_LOG_INFO(("- attributes = \"%#x\"", l_if_attributes));

        /* If this is the default LAN interface, return its name. */
        if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_if_attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_DEFAULT_LAN))
        {
            strncpy(configFileDefaultLANInterface, l_if_name, sizeof(NCM_IF_Name_t));
        }

        /* Now add the new interface in the list. */
        l_status = ncm_server_interface_append_new_status(
                        ctx,
                        l_if_name,
                        l_if_attributes,
                        &l_if_status,
                        interfaceList);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to append the new interface status \"%s\" with the attributes %#x: %#x.",
                        l_if_name, l_if_attributes, l_status));
            /* Ingore the error to allow to boot even if we fail appending the interface status. */
            l_status = NCM_STATUS_OK;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_config_file_read_interfaces(
        const char                            * fileName,
        ncm_server_interface_status_list_t    * interfaceList,
        NCM_IF_Name_t                           configFileDefaultLANInterface,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMCONFIG_HANDLE l_configHandle;

    NCM_LOG_FN_ENTRY("ncm_config_file_read_interfaces");
    NCM_COMMON_ASSERT( NULL != fileName );
    NCM_COMMON_ASSERT( NULL != interfaceList );


    /* Read the config file */
    l_status = SYSTEMCONFIG_OpenFile(
            fileName,
            &l_configHandle);
    if (l_status != SYSTEMCONFIG_STATUS_OK)
    {
        NCM_LOG_ERROR(("Can't open \"%s\" file: %#x.",
                fileName,
                l_status));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }
    else
    {
        l_status = NCM_STATUS_OK;
    }

    l_status = ncm_config_file_read_interfaces_internal(
            l_configHandle,
            interfaceList,
            configFileDefaultLANInterface,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't read interfaces from \"%s\": %#x.",
                fileName,
                l_status));
        goto Error;
    }

Error:
    if (SYSTEMCONFIG_HANDLE_INVALID != l_configHandle)
    {
        SYSTEM_STATUS ll_status = SYSTEMCONFIG_CloseFile(l_configHandle);
        if (!SYSTEM_STATUS_IS_OK(ll_status))
        {
            NCM_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed: %#x", ll_status));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

