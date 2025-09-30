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



/***************************************************************************
 *          Includes
 ***************************************************************************/

#include <string.h>
#include <errno.h>

#include <nds/xmoca.h>

#include <ncm_common.h>
#include <ncm_server_main.h>
#include <ncm_server_moca.h>
#include <ncm_server_conf_moca.h>
#include <ncm_server_xnet_main.h>

#include <ncm_server_xmoca.h>


/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_XMOCA_DISPLAY_CONFIG( xmoca_config, params_or_info )       \
    NCM_LOG_##params_or_info(("deviceType = %u", (xmoca_config)->deviceType));  \
    NCM_LOG_##params_or_info(("isSingleChannel = %u channelFrequency = %#x", (xmoca_config)->isSingleChannel, (xmoca_config)->channelFrequency));    \
    NCM_LOG_##params_or_info(("operatingBand = %#x", (xmoca_config)->operatingBand));                            \
    NCM_LOG_##params_or_info(("beaconChannel = %#x", (xmoca_config)->beaconChannel));                            \
    NCM_LOG_##params_or_info(("isPreferredNC = %u", (xmoca_config)->isPreferredNC));                            \
    NCM_LOG_##params_or_info(("enableBridging = %u", (xmoca_config)->enableBridging));                          \
    NCM_LOG_##params_or_info(("passwordLength = %u password = \"%.17s\"", (xmoca_config)->passwordLength, (xmoca_config)->password));  \
    NCM_LOG_##params_or_info(("txBeaconPowerLevel = %u", (xmoca_config)->txBeaconPowerLevel));                  \
    NCM_LOG_##params_or_info(("tabooStart = %u tabooMask = %#x", (xmoca_config)->tabooStart, (xmoca_config)->tabooMask))


#define NCM_XMOCA_INTERFACE_GET_CTX(interface)    ((ncm_xmoca_interface_ctx_t *)(interface)->ctx)


/***************************************************************************
 *          Structures
 ***************************************************************************/

#define NCM_XMOCA_EVENT_DEPTH   5U

typedef struct {
    int                     event_queue_fd;
    SYSTEMUTIL_CTX_Context  ctx;
} ncm_xmoca_context;


typedef struct
{
    ncm_moca_config_t   config;
} ncm_xmoca_interface_ctx_t;



/***************************************************************************
 *          Static variables definitions
 ***************************************************************************/

static SYSTEMUTIL_THR_Mutex_t   s_xmoca_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
#define NCM_XMOCA_MUTEX_STR   "s_xmoca_mutex"

static ncm_xmoca_context s_xmoca_ctx = {-1, 0U};


/***************************************************************************
 *          Static functions
 ***************************************************************************/

#ifndef DIAG_RELEASE
/*! @brief  This function convert a network helper event into a readable string.
 * The returned buffer is static and must be used immediately, and not freed.
 */
static char *ncm_server_xmoca_main_event_itos(uint32_t event)
{
    static char l_event_default_str[64];  /* Keep 10+1 char for Hexa value. */
    char *l_event_str = NULL;

    switch (event)
    {
        case XMOCA_EVENT_NODE_JOINED:
            l_event_str = "XMOCA_EVENT_NODE_JOINED";
            break;
        case XMOCA_EVENT_NODE_DROPPED:
            l_event_str = "XMOCA_EVENT_NODE_DROPPED";
            break;
        case XMOCA_EVENT_NETWORK_RESET:
            l_event_str = "XMOCA_EVENT_NETWORK_RESET";
            break;
        case XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
            l_event_str = "XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED";
            break;
        case XMOCA_EVENT_NETWORK_NC_HANDOFF:
            l_event_str = "XMOCA_EVENT_NETWORK_NC_HANDOFF";
            break;
        case XMOCA_EVENT_RESET_FAILED:
            l_event_str = "XMOCA_EVENT_RESET_FAILED";
            break;
        case XMOCA_EVENT_L2ME_SUCCESS:
            l_event_str = "XMOCA_EVENT_L2ME_SUCCESS";
            break;
        case XMOCA_EVENT_L2ME_FAILED:
            l_event_str = "XMOCA_EVENT_L2ME_FAILED";
            break;
        default:
            snprintf(l_event_default_str, sizeof(l_event_default_str), "<Unknown event %#x>", event);
            l_event_str = l_event_default_str;
            break;
    }
    return l_event_str;
}
#endif /* ! DIAG_RELEASE */


static void ncm_server_xmoca_node_joined_cb(
        ncm_server_interface_status * interface)
{
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_node_joined_cb");

    /* Set the carrier flag of the interface. */
    interface->Carrier = true;
    
    ncm_server_main_interface_generate_event(
            interface, 
            NCM_SESSION_EVENT_TYPE_MOCA_NODE_JOINED);
    
    /* Notify the upper layers. */
    ncm_server_main_handle_linklayer_up(interface->Name);

    NCM_LOG_FN_EXIT(0U);
}

static void ncm_server_xmoca_node_dropped_cb(
        ncm_server_interface_status * interface)
{
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_node_dropped_cb");
    
    /* Unset the carrier flag of the interface. */
    interface->Carrier = false;
    
    ncm_server_main_interface_generate_event(
            interface, 
            NCM_SESSION_EVENT_TYPE_MOCA_NODE_DROPPED);
    
    /* Notify the upper layers. */
    ncm_server_main_handle_linklayer_down(interface->Name);

    NCM_LOG_FN_EXIT(0U);
}


static void ncm_server_xmoca_network_reset_cb(
        ncm_server_interface_status * interface)
{
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_network_reset_cb");
    NCM_LOG_FN_EXIT(0U);
}


/*! @brief  Callback for the MoCA helper events. */
static void ncm_server_xmoca_main_event_cb(
        ncm_scheduler_handle_t *sched_hdl,
        void *user_ctx,
        int fd)
{
    int32_t l_ret = 0;
    XMoCAEvent l_event;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_main_event_cb");

    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);
    
    /* Get the received event. */
    l_ret = xmoca_get_event(fd, &l_event);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Unable to get MOCA_HELPER event: %#x.", errno));
    }
    
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);
    

    NCM_LOG_INFO(("Received MoCA helper event \"%s\" for interface \"%s\".",
            ncm_server_xmoca_main_event_itos(l_event.event),
            l_event.ifName));

    l_interface = ncm_server_main_find_interface_status_by_name(l_event.ifName);
    if (NULL == l_interface)
    {
        NCM_LOG_ERROR(("Interface \"%s\" doesn't exist.", l_event.ifName));
        goto Error;
    }
    
    switch (l_event.event)
    {
        case XMOCA_EVENT_NODE_JOINED:
        {
            (void)ncm_server_xmoca_node_joined_cb(l_interface);
            break;
        }
        case XMOCA_EVENT_NODE_DROPPED:
        {
            (void)ncm_server_xmoca_node_dropped_cb(l_interface);
            break;
        }

        case XMOCA_EVENT_NETWORK_RESET:
        {
            (void)ncm_server_xmoca_network_reset_cb(l_interface);
            break;
        }
        /* Fallthrough... */
        case XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
        case XMOCA_EVENT_NETWORK_NC_HANDOFF:
        case XMOCA_EVENT_RESET_FAILED:
        case XMOCA_EVENT_L2ME_SUCCESS:
        case XMOCA_EVENT_L2ME_FAILED:
        default:
        {
            NCM_LOG_INFO(("Event \"%s\": not handled.",
                    ncm_server_xmoca_main_event_itos(l_event.event)));
            break;
        }
    }

Error:
    NCM_LOG_FN_EXIT(0U);
}


/* TODO: should be made common with other helper listeners. */
/*! @brief  Init MoCA helper events queue and install the listener. */
static SYSTEM_STATUS ncm_server_xmoca_main_event_init(
        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;
    int l_event_queue_fd = -1;
    uint32_t l_eventMask;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_main_event_init");

    
    l_event_queue_fd = xmoca_open_event_queue(NCM_XMOCA_EVENT_DEPTH);
    if (l_event_queue_fd < 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Error opening the MoCA helper event queue."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("Opened MoCA helper event queue %d.", l_event_queue_fd));

    /* Subscribe to all the events. */
    l_eventMask = (XMOCA_EVENT_NODE_JOINED
                    | XMOCA_EVENT_NODE_DROPPED
                    | XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED
                    | XMOCA_EVENT_NETWORK_NC_HANDOFF
                    | XMOCA_EVENT_NETWORK_RESET
                    | XMOCA_EVENT_RESET_FAILED
                    | XMOCA_EVENT_L2ME_SUCCESS
                    | XMOCA_EVENT_L2ME_FAILED);

    l_ret = xmoca_subscribe_events(l_event_queue_fd, l_eventMask);
    if (l_ret != 0)
    {
        NCM_COMMON_PRINT_ERRNO();
        NCM_LOG_ERROR(("Failed to subscribe to event mask %#x on event queue %d: %#x.",
                l_eventMask,
                l_event_queue_fd,
                l_ret));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Add a listener on this fd. */
    l_status = ncm_server_main_scheduler_add_fd_to_monitor(
            l_event_queue_fd,
            ncm_server_xmoca_main_event_cb,
            (void*)s_xmoca_ctx.ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to register MoCA helper event callback for queue %d: %#lx.",
                l_event_queue_fd, l_status));
        goto Error;
    }

Error:
    /* Close the event queue if needed. */
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (l_event_queue_fd != -1))
    {
        NCM_LOG_ERROR(("Closing event queue %d.", l_event_queue_fd));
        xmoca_close_event_queue(l_event_queue_fd);
        l_event_queue_fd = -1;
    }

    /* Return the event queue. */
    *event_queue_fd = l_event_queue_fd;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* TODO: should be made common with other helper listeners. */
/*! @brief  Close network helper events queue and remove the listener. */
static SYSTEM_STATUS ncm_server_xmoca_main_event_uninit(
        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_event_queue_fd = *event_queue_fd;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_main_event_uninit");
    
    
    /* Remove the event queue listener. */
    if (-1 != l_event_queue_fd)
    {
        l_status = ncm_server_main_scheduler_del_fd_to_monitor(
                l_event_queue_fd);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to remove MoCA helper listener for event queue %d: %#x.",
                    l_event_queue_fd, l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Closing event queue %d.", l_event_queue_fd));
        xmoca_close_event_queue(l_event_queue_fd);

        *event_queue_fd = -1;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_xmoca_convert_capabilities_xmoca_to_ncm(
        ncm_server_moca_capabilties_t * capabilities,
        const XMoCACapsV0             * xmoca_capabilities)
{
    /* Mask any feature unused by MW. */
    capabilities->features = (xmoca_capabilities->features & NCM_MOCA_FEATURE_WAKE_ON_BEACON);
#if 0
    capabilities->supportedMoCAVersion = xmoca_capabilities->supportedMoCAVersion;
    capabilities->supportedBands = xmoca_capabilities->supportedBands;
    strncpy(capabilities->hwRevision, xmoca_capabilities->hwRevision, sizeof(capabilities->hwRevision));
    strncpy(capabilities->vendor, xmoca_capabilities->vendor, sizeof(capabilities->vendor));
#endif
}


static void ncm_server_xmoca_convert_config_ncm_to_xmoca(
        XMoCAConfig                       * xmoca_config,
        const ncm_moca_config_t    * config)
{
    memset(xmoca_config, 0, sizeof(*xmoca_config));
    if (config->isOSPDevice)
    {
         xmoca_config->deviceType = XMOCA_DEVICE_OSP;
    }
    else
    {
        xmoca_config->deviceType = XMOCA_DEVICE_NORMAL;
    }
    xmoca_config->isSingleChannel = (uint32_t)config->isSingleChannelModeEnabled;
    xmoca_config->isPreferredNC = (uint32_t)config->isPreferredNC;
    xmoca_config->enableBridging = (uint32_t)config->isBridgingSupported;
    xmoca_config->channelFrequency = config->operatingFrequency;
    xmoca_config->operatingBand = config->operatingBand;
    xmoca_config->beaconChannel = config->beaconChannel;
    strncpy((char*)xmoca_config->password, (char*)config->password, sizeof(xmoca_config->password));
    xmoca_config->passwordLength = strlen(config->password);
    xmoca_config->tabooStart = config->tabooStart;
    xmoca_config->tabooMask = config->tabooMask;
}


static void ncm_server_xmoca_convert_status_xmoca_to_ncm(
        ncm_server_moca_status_t  * status,
        const XMoCAStatus         * xmoca_status)
{
    status->isNC = xmoca_status->isNC;
    status->failedAdmissions = xmoca_status->failedAdmissions;

    /* Below transition states are handled as a DOWN state . */
    if ((XMOCA_INTERFACE_STATE_LINK_CLOSING == xmoca_status->interfaceState) ||
        (XMOCA_INTERFACE_STATE_LINK_RESETTING == xmoca_status->interfaceState))
    {
        status->interfaceState = NCM_MOCA_INTERFACE_STATE_LINK_DOWN;
    }
    else
    {
        status->interfaceState = (NCM_MOCA_InterfaceState_t)xmoca_status->interfaceState;
    }

    /* Do not expect the current frequency value to be valid when link is not up. */
    status->currentFrequency = (XMOCA_INTERFACE_STATE_LINK_UP == xmoca_status->interfaceState) ?
            xmoca_status->currentFrequency : NCM_MOCA_CHANNEL_FREQUENCY_UNDEF;
}


static SYSTEM_STATUS ncm_server_xmoca_get_status_unprotected(
        const ncm_server_interface_status * interface,
        ncm_server_moca_status_t          * moca_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    XMoCAStatus l_xmoca_status;
    
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_get_status_unprotected");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(moca_status != NULL);
    

    l_ret = xmoca_get_status(interface->Name, &l_xmoca_status);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("xmoca_get_status failed on interface \"%s\".", interface->Name));
        goto Error;
    }

    NCM_LOG_INFO(("MoCA status of interface \"%s\": interfaceState = %u isNC = %u failedAdmissions = %u currentFrequency = %#x.",
            interface->Name,
            l_xmoca_status.interfaceState,
            l_xmoca_status.isNC,
            l_xmoca_status.failedAdmissions,
            l_xmoca_status.currentFrequency));

    ncm_server_xmoca_convert_status_xmoca_to_ncm(moca_status, &l_xmoca_status);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - Interface
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_xmoca_get_capabilities_internal(
        NCM_IF_Name_t                   ifName,
        ncm_server_moca_capabilties_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t version;
    int32_t l_ret;
    XMoCACapsV0 l_capsV0;
    XMoCACapsEx l_xmoca_capabilities;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_get_capabilities_internal");
    NCM_COMMON_ASSERT(capabilities != NULL);
    
    
    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    l_ret = xmoca_get_caps_ex_versions(ifName, &version);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_INFO(("xmoca_get_caps_ex_version failed on interface \"%s\".", ifName));
        goto Error;
    }

    NCM_LOG_INFO(("MOCA supported version mask: (%#x)", version));

    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(version, XMOCA_CAP_V0))
    {
         /* support only V0 as of now */
        l_xmoca_capabilities.version = XMOCA_CAP_V0;
        l_xmoca_capabilities.capability = &l_capsV0;
        l_xmoca_capabilities.capabilitySize = sizeof(l_capsV0);

        l_ret = xmoca_get_caps_ex(ifName, &l_xmoca_capabilities);
        if (0 != l_ret)
        {
            NCM_COMMON_PRINT_ERRNO();
            l_status = ncm_server_xnet_common_convert_errno(errno);
            NCM_LOG_ERROR(("xmoca_get_caps_ex failed on interface \"%s\".", ifName));
            goto Error;
        }
        else {
            /* MISRA */
        }

        ncm_server_xmoca_convert_capabilities_xmoca_to_ncm(
                capabilities,
                &l_capsV0);
    }
    else
    {
        /* TO DO: support V1.1*/
        NCM_LOG_ERROR(("MOCA V0 not supported !!!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

Error:
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xmoca_get_capabilities(
        ncm_server_interface_status   * interface,
        ncm_server_moca_capabilties_t * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_get_capabilities");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(capabilities != NULL);


    l_status = ncm_server_xmoca_get_capabilities_internal(
            interface->Name,
            capabilities);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Return true if the provided configuration is not initialized. */
static bool ncm_server_xmoca_config_is_empty(const ncm_moca_config_t * config)
{
    return (NCM_MOCA_FREQUENCY_BAND_UNDEF == config->operatingBand) ? true : false;
}


/*! @brief  Return true if the provided configuration is not initialized. */
/*static bool ncm_server_xmoca_config_has_changed(
        const ncm_moca_config_t * oldConfig,
        const ncm_moca_config_t * newConfig)
{
    return ((oldConfig->isOSPDevice != newConfig->isOSPDevice) ||
            (oldConfig->isSingleChannelModeEnabled != newConfig->isSingleChannelModeEnabled) ||
            (oldConfig->isBridgingSupported != newConfig->isBridgingSupported) ||
            (oldConfig->isPreferredNC != newConfig->isPreferredNC) ||
            (oldConfig->operatingBand != newConfig->operatingBand) ||
            (oldConfig->beaconChannel != newConfig->beaconChannel) ||
            (oldConfig->operatingFrequency != newConfig->operatingFrequency) ||
            (oldConfig->tabooStart != newConfig->tabooStart) ||
            (oldConfig->tabooMask != newConfig->tabooMask) ||
            (0 != strncmp((const char*)oldConfig->password, (const char*)newConfig->password, sizeof(NCM_MOCA_Password_t)))) ? true : false;
}*/


static SYSTEM_STATUS ncm_server_xmoca_configure_unprotected(
        ncm_server_interface_status   * interface,
        const ncm_moca_config_t       * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    XMoCAConfig l_xmoca_config;
    ncm_moca_config_t * l_currentConfig = NULL;
    int32_t l_ret;
    
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_configure_unprotected");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);
    NCM_COMMON_ASSERT(interface->ctx != NULL);
    
    
    l_currentConfig = &(NCM_XMOCA_INTERFACE_GET_CTX(interface)->config);
    
    ncm_server_xmoca_convert_config_ncm_to_xmoca(
            &l_xmoca_config,
            config);
    
    l_ret = xmoca_configure(interface->Name, &l_xmoca_config);
    if(0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to set MoCA configuration on interface \"%s\":", interface->Name));
        NCM_XMOCA_DISPLAY_CONFIG(&l_xmoca_config, ERROR);
        goto Error;
    }

    NCM_LOG_INFO(("Set MoCA configuration on interface \"%s\":", interface->Name));
    NCM_XMOCA_DISPLAY_CONFIG(&l_xmoca_config, INFO);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xmoca_configure(
        ncm_server_interface_status   * interface,
        const ncm_moca_config_t       * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_moca_config_t * l_currentConfig = NULL;
    ncm_server_moca_status_t l_moca_status;
    
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_configure");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);
    NCM_COMMON_ASSERT(interface->ctx != NULL);
    
    
    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    l_currentConfig = &(NCM_XMOCA_INTERFACE_GET_CTX(interface)->config);

    if (l_currentConfig->isWakeOnBeaconEnabled != config->isWakeOnBeaconEnabled)
    {
        /* Save WoB enabled/disabled state. */
        l_currentConfig->isWakeOnBeaconEnabled = config->isWakeOnBeaconEnabled;

        NCM_LOG_INFO(("Set MoCA Wake on Beacon to %s on interface \"%s\":",
                NCM_COMMON_BOOL_TO_ENABLE_STR(l_currentConfig->isWakeOnBeaconEnabled),
                interface->Name));
    }

    
    /* @TODO: If interface is already enabled, first disable it.
     * Then configure it and re-enable it.
     */
    
    /* Interface must be disabled to be configured.
     * We could disable then configure it and re-enable it, but the disabling
     * may be asynchronous.
     */
    l_status = ncm_server_xmoca_get_status_unprotected(
            interface,
            &l_moca_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    if (NCM_MOCA_INTERFACE_STATE_LINK_DOWN != l_moca_status.interfaceState)
    {
        NCM_LOG_ERROR(("The MoCA interface \"%s\" must be down to be configured.",
                interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Cache the configured MoCA config, as it's not possible to retrieve it
     * from the helper. */
    memcpy(l_currentConfig, config, sizeof(ncm_moca_config_t));

#if 0
    /* Config can be empty/unitialized in case interface started with WoB mode.
     * Also check whether connection configuration has changed before applying it,
     * as maybe only WoB has changed.
     */
    if (!ncm_server_xmoca_config_is_empty(config) &&
        ncm_server_xmoca_config_has_changed(l_currentConfig, config))
    {
        ncm_server_xmoca_convert_config_ncm_to_xmoca(
                &l_xmoca_config,
                config);
        
        l_ret = xmoca_configure(interface->Name, &l_xmoca_config);
        if(0 != l_ret)
        {
            NCM_COMMON_PRINT_ERRNO();
            l_status = ncm_server_xnet_common_convert_errno(errno);
            NCM_LOG_ERROR(("Failed to set MoCA configuration on interface \"%s\":", interface->Name));
            NCM_XMOCA_DISPLAY_CONFIG(&l_xmoca_config, ERROR);
            goto Error;
        }

        NCM_LOG_INFO(("Set MoCA configuration on interface \"%s\":", interface->Name));
        NCM_XMOCA_DISPLAY_CONFIG(&l_xmoca_config, INFO);

        /* Cache the configured MoCA config, as it's not possible to retrieve it
         * from the helper. */
        memcpy(l_currentConfig, config, sizeof(ncm_moca_config_t));
    }
#endif

Error:
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xmoca_get_config(
        const ncm_server_interface_status * interface,
        ncm_moca_config_t                 * config)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_get_config");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(config != NULL);
    NCM_COMMON_ASSERT(interface->ctx != NULL);


    memcpy(config,
            &((ncm_xmoca_interface_ctx_t *)interface->ctx)->config,
            sizeof(ncm_moca_config_t));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xmoca_get_status(
        const ncm_server_interface_status   * interface,
        ncm_server_moca_status_t      * moca_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_get_status");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(moca_status != NULL);
    
    
    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    l_status = ncm_server_xmoca_get_status_unprotected(interface, moca_status);
    
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xmoca_enable(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    ncm_moca_config_t * l_currentConfig = NULL;
    ncm_server_moca_status_t l_moca_status;
    
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_enable");
    NCM_COMMON_ASSERT(interface != NULL);
    
    
    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    l_currentConfig = &(NCM_XMOCA_INTERFACE_GET_CTX(interface)->config);
    
    /* Check the interface is not already enabled. */
    l_status = ncm_server_xmoca_get_status_unprotected(
            interface,
            &l_moca_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    if (NCM_MOCA_INTERFACE_STATE_LINK_DOWN != l_moca_status.interfaceState)
    {
        NCM_LOG_ERROR(("The MoCA interface \"%s\" is already enabled.",
                interface->Name));
        /* Exit with success. */
        goto Error;
    }
    
    /* Check the MoCA configuration has been previously set. 
     * Then configure the interface, as it must be done before each enabling.
     */
    if (ncm_server_xmoca_config_is_empty(l_currentConfig))
    {
        NCM_LOG_ERROR(("Cannot configure and enable the MoCA interface \"%s\" as configuration has not been set.",
                interface->Name));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }
    
    l_status = ncm_server_xmoca_configure_unprotected(
            interface,
            l_currentConfig);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to configure the MoCA interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }
    
    /* Now enable the interface. */
    l_ret = xmoca_enable(interface->Name);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to enable MoCA interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Enable MoCA interface \"%s\".", interface->Name));

Error:
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xmoca_disable(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret;
    ncm_server_moca_status_t    l_moca_status;
    ncm_moca_config_t * l_currentConfig = NULL;
    
    NCM_LOG_FN_ENTRY("ncm_server_xmoca_disable");
    NCM_COMMON_ASSERT(interface != NULL);


    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    l_currentConfig = &(NCM_XMOCA_INTERFACE_GET_CTX(interface)->config);
    if (l_currentConfig->isWakeOnBeaconEnabled)
    {
        NCM_LOG_INFO(("Won't disable MoCA interface \"%s\" because Wake on Beacon is enabled: %#x.",
                interface->Name));
        /* Exit with success. */
        goto Error;
    }
    
    /* We cannot disable the interface when it's already down.
     * As the state is not cached, get it from helper.
     */
    l_status = ncm_server_xmoca_get_status_unprotected(
            interface,
            &l_moca_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    if (NCM_MOCA_INTERFACE_STATE_LINK_DOWN == l_moca_status.interfaceState)
    {
        NCM_LOG_ERROR(("MoCA interface \"%s\" is already down.", interface->Name));
        /* Exit with success. */
        goto Error;
    }
    
    l_ret = xmoca_disable(interface->Name);
    if (0 != l_ret)
    {
        NCM_COMMON_PRINT_ERRNO();
        l_status = ncm_server_xnet_common_convert_errno(errno);
        NCM_LOG_ERROR(("Failed to disable MoCA interface \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    NCM_LOG_INFO(("Disable MoCA interface \"%s\".", interface->Name));

Error:
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_xmoca_get_enabled(
        const ncm_server_interface_status * interface,
        bool                              * isEnabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_moca_status_t l_moca_status;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_get_enabled");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(isEnabled != NULL);


#if 0   /* Keep this code only to compare old and new behavior in tests! */
    /* Enabled by default.*/
    *isEnabled = true;
#else
    l_status = ncm_server_xmoca_get_status(
            interface,
            &l_moca_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get MoCA interface status for \"%s\": %#x.",
                interface->Name,
                l_status));
        goto Error;
    }

    *isEnabled = (XMOCA_INTERFACE_STATE_LINK_DOWN != l_moca_status.interfaceState);
#endif
    NCM_LOG_INFO(("MoCA interface \"%s\" is %s.",
            interface->Name, NCM_COMMON_BOOL_TO_ENABLE_STR(*isEnabled)));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Global virtual table
 ***************************************************************************/

static const struct ncm_moca_vt s_xmoca_vt = {

        ncm_server_xmoca_get_capabilities,
        ncm_server_xmoca_configure,
        ncm_server_xmoca_get_config,
        ncm_server_xmoca_get_status,
        ncm_server_xmoca_enable,
        ncm_server_xmoca_disable
};


static const struct ncm_interface_vt s_xmoca_interface_vt = {
        ncm_server_xmoca_enable,
        ncm_server_xmoca_disable,
        ncm_server_xmoca_get_enabled
};


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_xmoca_interface_init(
        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_moca_capabilties_t l_capabilities;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_interface_init");
    NCM_COMMON_ASSERT(interface != NULL);


    l_status = ncm_server_xmoca_get_capabilities_internal(
            interface->Name,
            &l_capabilities);
    if (NCM_STATUS_NOT_SUPPORTED == l_status)
    {
        /* Interface does not supports MoCA. Just exit with success. */
        l_status = NCM_STATUS_OK;
        goto Error;
    }
    else if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get interface \"%s\" xmoca capabilities: %#x.",
                interface->Name, l_status));
        goto Error;
    }
    else {
        /* MISRA */
    }

    /* The interface supports MoCA. */
    NCM_LOG_INFO(("Interface \"%s\" supports xmoca.",
                    interface->Name));

    interface->type = NCM_IF_TYPE_MOCA;

    /* Init the virtual table. */
    interface->moca = &s_xmoca_vt;
    interface->common = &s_xmoca_interface_vt;

    /* Allocate the MoCA context. */
    l_status =  ncm_server_alloc(
            &interface->ctx,
            sizeof(ncm_xmoca_interface_ctx_t),
            "ncm_xmoca_interface_ctx_t");
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create xmoca context on interface \"%s\": %#x.",
                interface->Name, l_status));
        goto Error;
    }
    memset(interface->ctx, 0, sizeof(ncm_xmoca_interface_ctx_t));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xmoca_interface_uninit(
        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_interface_uninit");
    NCM_COMMON_ASSERT(interface != NULL);


    /* Free the MoCA context. */
    if (NULL != interface->ctx)
    {
        ncm_server_free(
                &interface->ctx,
                "ncm_xmoca_interface_ctx_t");
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xmoca_main_init(
        SYSTEMUTIL_CTX_Context  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int32_t l_ret = 0;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_main_init");

    s_xmoca_ctx.ctx = ctx;
    
    NCM_COMMON_MUTEX_INIT(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR, ncm_server_main_get_context());
    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    l_ret = xmoca_initialise();
    if (l_ret != 0)
    {
        NCM_LOG_ERROR(("Initialization of MoCA_HELPER failed: %#x.", errno));
        NCM_COMMON_PRINT_ERRNO();
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Create the events listener. */
    l_status = ncm_server_xmoca_main_event_init(&s_xmoca_ctx.event_queue_fd);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to create network helper events listener: %#x.",
                l_status));
        goto Error;
    }

Error:
    /* Close the event queue if needed. */
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (s_xmoca_ctx.event_queue_fd != -1))
    {
        SYSTEM_STATUS l_st = NCM_STATUS_OK;
        NCM_LOG_ERROR(("Closing event queue %d.", s_xmoca_ctx.event_queue_fd));
        l_st = ncm_server_xmoca_main_event_uninit(&s_xmoca_ctx.event_queue_fd);
        if (!SYSTEM_STATUS_IS_OK(l_st))
        {
            NCM_LOG_ERROR(("Failed to remove network helper listener for event queue %d: %#x.",
                    s_xmoca_ctx.event_queue_fd, l_st));
        }
    }
    
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);
    
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_xmoca_main_term(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_xmoca_main_term");

    
    NCM_COMMON_LOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);
    
    /* Remove the event queue listener. */
    if (-1 != s_xmoca_ctx.event_queue_fd)
    {
        l_status = ncm_server_xmoca_main_event_uninit(&s_xmoca_ctx.event_queue_fd);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to remove MoCA helper listener for event queue %d: %#x.",
                    s_xmoca_ctx.event_queue_fd, l_status));
        }
    }

    xmoca_terminate();
    
    NCM_COMMON_UNLOCK_MUTEX(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);
    NCM_COMMON_MUTEX_DESTROY(&s_xmoca_mutex, NCM_XMOCA_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


