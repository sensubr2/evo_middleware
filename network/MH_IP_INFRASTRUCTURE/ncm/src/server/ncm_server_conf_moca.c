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
#include <string.h>

#include <ncm_network_config.h>
#include <ncm_server_moca.h>
#include <ncm_server_conf_moca.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_CHECK_INTERFACE_IS_MOCA_GOTO_ERROR(interface_status_list, interface_name)       \
    do {                                                                                    \
        NCM_IF_Type_t       l_type;                                                         \
        l_status = ncm_server_interface_get_type(                                           \
                            interface_status_list,                                          \
                            interface_name,                                                 \
                            &l_type);                                                       \
        if (!SYSTEM_STATUS_IS_OK(l_status))                                                 \
        {                                                                                   \
            NCM_LOG_ERROR(("Failed to retrieve type of interface \"%s\": %#x.",             \
                    interface_name, l_status));                                             \
            goto Error;                                                                     \
        }                                                                                   \
        if (l_type != NCM_IF_TYPE_MOCA)                                                     \
        {                                                                                   \
            NCM_LOG_ERROR(("Interface \"%s\" is not MoCA (type = %#x).",                    \
                    interface_name, l_type));                                               \
            l_status = NCM_STATUS_NOT_SUPPORTED;                                            \
            goto Error;                                                                     \
        }                                                                                   \
    } while (0)


/***************************************************************************
 *          Structures
 ***************************************************************************/

#if 0
struct ncm_moca_config {
    bool isOSPDevice;
    bool isSingleChannelModeEnabled;
    bool isBridgingSupported;
    bool isPreferredNC;
    NCM_MOCA_FrequencyBand_t    operatingBand;
    NCM_MOCA_ChannelFrequency_t    beaconChannel;
    NCM_MOCA_ChannelFrequency_t    operatingFrequency;
    uint32_t    tabooStart;
    uint32_t    tabooMask;
    NCM_MOCA_Password_t password;
};
#endif

/***************************************************************************
 *          Static Functions
 ***************************************************************************/

static bool ncm_server_conf_moca_password_is_valid(
        const NCM_MOCA_Password_t password)
{
    uint32_t l_len = strlen(password);
    bool l_is_valid = true;

    l_is_valid = ((l_len == 0U) || ((l_len >= 12U) && (l_len <= 17U)));

    return l_is_valid;
}


static bool ncm_server_conf_moca_operating_band_is_valid(
        NCM_MOCA_FrequencyBand_t operatingBand)
{
    bool l_is_valid =
            (1U == ncm_common_bitfield_get_nb_bits(operatingBand)
            && (operatingBand <= NCM_MOCA_FREQUENCY_BAND_C4));

    return l_is_valid;
}


static bool ncm_server_conf_moca_frequency_is_valid(
        NCM_MOCA_ChannelFrequency_t frequency)
{
    bool l_is_valid =
            (1U == ncm_common_bitfield_get_nb_bits(frequency)
            && (frequency <= NCM_MOCA_CHANNEL_FREQUENCY_600MHZ));

    return l_is_valid;
}


/*! @brief  Check whether new configuration must be applied. */
static SYSTEM_STATUS ncm_server_conf_moca_conf_has_changed(
        ncm_server_interface_status_list_t  interface_status_list,
        const ncm_server_interface        * old_interface_config,
        const ncm_server_interface        * new_interface_config,
        bool                              * has_changed)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_conf_has_changed");

    NCM_COMMON_ASSERT( NULL != old_interface_config );
    NCM_COMMON_ASSERT( NULL != new_interface_config );
    NCM_COMMON_ASSERT( NULL != has_changed );


    /* First, check a conf is present. */
    if ((NULL == old_interface_config->moca_config)
        && (NULL == new_interface_config->moca_config))
    {
        NCM_LOG_INFO(("No MoCA configuration on interface \"%s\".",
                new_interface_config->Name));

        *has_changed = false;
        goto Error;
    }
    else if ((NULL == old_interface_config->moca_config) && (NULL != new_interface_config->moca_config))
    {
        NCM_LOG_INFO(("!!! MoCA configuration appeared on interface \"%s\": %#lx. !!!",
                new_interface_config->Name, l_status));

        *has_changed = true;
        goto Error;
    }
    else if ((NULL != old_interface_config->moca_config) && (NULL == new_interface_config->moca_config))
    {
        NCM_LOG_INFO(("!!! MoCA configuration disappeared on interface \"%s\": %#lx. !!!",
                new_interface_config->Name, l_status));

        *has_changed = false;
        goto Error;
    }

    /* Conf is and was available... 
        ((NULL != old_interface_config->moca_config)
        && (NULL != new_interface_config->moca_config))
    */
    else
    {
        if((old_interface_config->moca_config->operatingBand != new_interface_config->moca_config->operatingBand)
            ||(old_interface_config->moca_config->operatingFrequency != new_interface_config->moca_config->operatingFrequency)
            ||(strncmp((const char*)old_interface_config->moca_config->password, (const char*)new_interface_config->moca_config->password, sizeof(NCM_MOCA_Password_t))))
        {
            *has_changed = true;
        }

        if (old_interface_config->moca_config->isWakeOnBeaconEnabled != new_interface_config->moca_config->isWakeOnBeaconEnabled)
        {
            *has_changed = true;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Processing function called for the "new" interface config list,
 * which will compare the added and changed MoCA config with the "old" list. */
static SYSTEM_STATUS ncm_server_conf_moca_apply_process(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_data,
        void * context)
{
    SYSTEM_STATUS                        l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_t * l_interface_status_list = context;
    ncm_server_interface_config_list_t   l_old_ifconfig_list =  old_list;
    ncm_server_interface               * l_old_ifconfig = NULL, * l_new_ifconfig = new_data;
    bool                                 l_has_changed = false;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_apply_process");
    NCM_COMMON_ASSERT(NULL != l_old_ifconfig_list);
    NCM_COMMON_ASSERT(NULL != l_interface_status_list);
    NCM_COMMON_ASSERT(NULL != l_new_ifconfig);
    NCM_COMMON_UNUSED_PARAM(new_list);

    l_old_ifconfig = NCM_Find_interface_by_name(
            l_old_ifconfig_list,
            l_new_ifconfig->Name);
    if (NULL == l_old_ifconfig)
    {
        /* Remote interface (NGI or UPnP) may not be in conf.
         * Just exit silently. */
        goto Error;
    }

    /* If the MoCA config has changed, we can apply it. */
    l_status = ncm_server_conf_moca_conf_has_changed(
                    *l_interface_status_list,
                    l_old_ifconfig,
                    l_new_ifconfig,
                    &l_has_changed);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not check the MoCA config changes on interface \"%s\": %#x.",
                l_new_ifconfig->Name,
                l_status));
        goto Error;
    }

    if (l_has_changed)
    {
        l_status = ncm_server_moca_configure(
                        *l_interface_status_list,
                        l_new_ifconfig->Name,
                        l_new_ifconfig->moca_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not set the MoCA config on interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
            goto Error; 
        }
    }
    
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/
 
SYSTEM_STATUS ncm_server_conf_moca_alloc_config(
        ncm_moca_config_t ** moca_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_alloc_config");
    NCM_COMMON_ASSERT( moca_config != NULL );

    l_status = ncm_server_alloc(
            moca_config,
            sizeof(ncm_moca_config_t),
            "ncm_moca_config_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_moca_set_frequency(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_ChannelFrequency_t         frequency)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_set_frequency");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports MoCA functionality. */
    NCM_CHECK_INTERFACE_IS_MOCA_GOTO_ERROR(interface_status_list, interface_name);
    
    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface_config,
                interface_config_list, interface_name);

    if (!ncm_server_conf_moca_frequency_is_valid(frequency))
    {
       NCM_LOG_ERROR(("Wrong MoCA frequency %#x.", frequency));
       l_status = NCM_STATUS_INVALID_PARAMETER;
       goto Error;
    }

    if (NULL == l_interface_config->moca_config)
    {
        NCM_LOG_ERROR(("MoCA Config is not present. Set operating Band first"));
        goto Error;
    }

    /* TO DO: validation */
    l_interface_config->moca_config->operatingFrequency = frequency;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_moca_set_password(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        const NCM_MOCA_Password_t           password)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_set_password");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports MoCA functionality. */
    NCM_CHECK_INTERFACE_IS_MOCA_GOTO_ERROR(interface_status_list, interface_name);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface_config,
                interface_config_list, interface_name);

    if (!ncm_server_conf_moca_password_is_valid(password))
    {
        NCM_LOG_ERROR(("MoCA password (\"%s\") must be between 12 and 17 alphanumeric characters.",
                password));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    if (NULL == l_interface_config->moca_config)
    {
        NCM_LOG_ERROR(("MoCA Config is not present. Set operating Band first"));
        goto Error;
    }

    strncpy((char*)l_interface_config->moca_config->password, (char*)password, sizeof(l_interface_config->moca_config->password));
    
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


SYSTEM_STATUS ncm_server_conf_moca_get_password(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_Password_t                 password)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_get_password");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports MoCA functionality. */
    NCM_CHECK_INTERFACE_IS_MOCA_GOTO_ERROR(interface_status_list, interface_name);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface_config,
                interface_config_list, interface_name);

    if (NULL == l_interface_config->moca_config)
    {
        NCM_LOG_ERROR(("MoCA Config is not present!!!"));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    strncpy((char*)password, (char*)l_interface_config->moca_config->password, sizeof(l_interface_config->moca_config->password));
    
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_moca_set_operating_band(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_FrequencyBand_t            operatingBand)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_set_operating_band");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports MoCA functionality. */
    NCM_CHECK_INTERFACE_IS_MOCA_GOTO_ERROR(interface_status_list, interface_name);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface_config,
                interface_config_list, interface_name);
     
    if (!ncm_server_conf_moca_operating_band_is_valid(operatingBand))
    {
       NCM_LOG_ERROR(("Wrong MoCA operating band %#x.",
               operatingBand));
       l_status = NCM_STATUS_INVALID_PARAMETER;
       goto Error;
    }

    if (NULL == l_interface_config->moca_config)
    {
        l_status = ncm_server_conf_moca_alloc_config(&l_interface_config->moca_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create MoCA configuration: %#x.",
                    l_status));
            goto Error;
        }
    }

    l_interface_config->moca_config->operatingBand = operatingBand;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_moca_set_wake_on_beacon_enabled(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        bool                                isWoBEnabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;
    ncm_server_moca_capabilties_t l_moca_capabilities;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_set_wake_on_beacon_enabled");
    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    /* Check if this interface supports MoCA functionality. */
    NCM_CHECK_INTERFACE_IS_MOCA_GOTO_ERROR(interface_status_list, interface_name);

    /* Check this interface supports WoB. */
    l_status = ncm_server_moca_get_capabilities(
            interface_status_list,
            interface_name,
            &l_moca_capabilities);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* This should not fail as we just check it's a MoCA interface. */
        NCM_LOG_ERROR(("Failed to get MoCA capabilities on interface \"%s\": %#x.",
                interface_name,
                l_status));
        goto Error;
    }

    if (isWoBEnabled &&
        (!NCM_COMMON_BITFIELD_HAS_BIT_SET(l_moca_capabilities.features, NCM_MOCA_FEATURE_WAKE_ON_BEACON)))
    {
        l_status = NCM_STATUS_NOT_SUPPORTED;

        NCM_LOG_ERROR(("MoCA interface \"%s\" does not supports Wake on Beacon functionality: %#x.",
                interface_name,
                l_status));
        goto Error;
    }


    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface_config,
                interface_config_list, interface_name);

    if (NULL == l_interface_config->moca_config)
    {
        l_status = ncm_server_conf_moca_alloc_config(&l_interface_config->moca_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create MoCA configuration for interface \"%s\": %#x.",
                    interface_name,
                    l_status));
            goto Error;
        }
    }
    
    l_interface_config->moca_config->isWakeOnBeaconEnabled = isWoBEnabled;

    if (isWoBEnabled)
    {
        /* Force the enabled state of the interface: it won't be possible to disable it anymore. */
        l_interface_config->isEnabled = true;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}


SYSTEM_STATUS ncm_server_conf_moca_get_operating_band(
        ncm_server_interface_config_list_t  interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_MOCA_FrequencyBand_t*            operatingBand)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface *l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_get_operating_band");

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);

    /* Check if this interface supports MoCA functionality. */
    NCM_CHECK_INTERFACE_IS_MOCA_GOTO_ERROR(interface_status_list, interface_name);

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface_config,
                interface_config_list, interface_name);
     
    if (NULL == l_interface_config->moca_config)
    {
        NCM_LOG_ERROR(("MoCA Config is not present!!!"));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    *operatingBand = l_interface_config->moca_config->operatingBand;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


void ncm_server_conf_moca_delete_config(
        ncm_server_interface              * interface_config)
{
    NCM_LOG_DECLARE_FUNCTION("ncm_server_conf_moca_delete_config");
    NCM_COMMON_ASSERT( NULL != interface_config );

    /* Exit with success if no config was set. */
    if (NULL != interface_config->moca_config)
    {
        ncm_server_free(
                &interface_config->moca_config,
                "ncm_moca_config_t");

        NCM_LOG_INFO(("Deleted MoCA config for interface \"%s\".", interface_config->Name));
    }
}


SYSTEM_STATUS ncm_server_conf_moca_copy_config(
        ncm_server_interface              * dst_interface_config,
        const ncm_server_interface        * src_interface_config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_copy_config");
    NCM_COMMON_ASSERT( NULL != dst_interface_config );
    NCM_COMMON_ASSERT( NULL != src_interface_config );

    /* Remove the destination conf if needed. */
    if (NULL == src_interface_config->moca_config)
    {
        ncm_server_conf_moca_delete_config(dst_interface_config);
    }
    else
    {
        if (NULL == dst_interface_config->moca_config)
        {
            l_status = ncm_server_conf_moca_alloc_config(&dst_interface_config->moca_config);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to create MoCA configuration: %#x.",
                        l_status));
                goto Error;
            }
        }

        memcpy(dst_interface_config->moca_config,
                src_interface_config->moca_config,
                sizeof(*dst_interface_config->moca_config));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_moca_apply(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_apply");


    /* Process the new interface config list to apply any new or modified
     * MoCA config. */
    l_status = ncm_server_util_compare_lists(
            new_interface_config_list,
            old_interface_config_list,
            ncm_server_conf_moca_apply_process,
            (void *)&interface_status_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the new interface config list for MoCA: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_moca_refresh_config(
        ncm_server_interface              * interface_config,
        const ncm_server_interface_status * interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_moca_refresh_config");
    NCM_COMMON_ASSERT( NULL != interface_config );
    NCM_COMMON_ASSERT( NULL != interface_status );


    /* Check if this interface supports MoCA functionality. */
    if (interface_status->type == NCM_IF_TYPE_MOCA)
    {
        if (NULL == interface_config->moca_config)
        {
            l_status = ncm_server_conf_moca_alloc_config(&interface_config->moca_config);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to create MoCA configuration: %#x.",
                        l_status));
                goto Error;
            }
        }

        l_status = ncm_server_moca_get_config(
                interface_status,
                interface_config->moca_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get xmoca config for interface \"%s\": %#x.",
                    interface_status->Name,
                    l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


