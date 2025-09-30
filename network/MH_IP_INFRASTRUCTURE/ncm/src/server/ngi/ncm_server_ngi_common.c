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


#include <ncm_server_main.h>

#include <ncm_server_ngi_common.h>


/***************************************************************************
 *          Static variables definitions
 ***************************************************************************/

static char *s_service_str_list[] = {
        "NGI_SERVICE_UNDEF",
        "NGI_SERVICE_DEVICE_INFO",
        "NGI_SERVICE_WAN_IP_CONNECTION",
        "NGI_SERVICE_CABLE_LINK_CONFIG",
        "NGI_SERVICE_LAN_HOST_CONFIG",
        "NGI_SERVICE_WIFI_CONFIGURATION",
        "NGI_SERVICE_POWER_MANAGEMENT",
        "NGI_SERVICE_QOS_MANAGEMENT",
        "NGI_SERVICE_LAYER_3_FORWARDING",
        "NGI_SERVICE_LAN_ETH_CONFIG",
        "NGI_SERVICE_BRIDGE_CONFIG",
        "NGI_SERVICE_WAN_IPV6_FIREWALL"
};


/***************************************************************************
 *          Static functions
 ***************************************************************************/




/***************************************************************************
 *          Public functions
 ***************************************************************************/

const char *ncm_ngi_status_itos(NGI_STATUS ngi_status)
{
    static char default_ngi_status_str[64];
    char *ngi_status_str = NULL;

    switch (ngi_status)
    {
        /* Common API errors */
        case NGI_STATUS_OK:
            ngi_status_str = "NGI_STATUS_OK";
            break;
        case NGI_STATUS_FAILURE:
            ngi_status_str = "NGI_STATUS_FAILURE";
            break;
        case NGI_STATUS_NO_MEMORY:
            ngi_status_str = "NGI_STATUS_NO_MEMORY";
            break;
        case NGI_STATUS_CONNECTION_ERROR:
            ngi_status_str = "NGI_STATUS_CONNECTION_ERROR";
            break;
        case NGI_STATUS_INVALID_PARAMS:
            ngi_status_str = "NGI_STATUS_INVALID_PARAMS";
            break;
        case NGI_STATUS_NOT_SUPPORTED:
            ngi_status_str = "NGI_STATUS_NOT_SUPPORTED";
            break;
        case NGI_STATUS_UNKNOWN_DEVICE:
            ngi_status_str = "NGI_STATUS_UNKNOWN_DEVICE";
            break;
        case NGI_STATUS_ARRAY_OUT_OF_BOUNDS:
            ngi_status_str = "NGI_STATUS_ARRAY_OUT_OF_BOUNDS";
            break;
        case NGI_STATUS_EVENT_QUEUE_OVERFLOW:
            ngi_status_str = "NGI_STATUS_EVENT_QUEUE_OVERFLOW";
            break;

        /* LAN Host API errors */
#ifdef NCM_NGI_HELPER_LANHOST_DRAFT
        case NGI_STATUS_LANHOST_HNCLIENT_UNSUPPORTED_CONFIG:
            ngi_status_str = "NGI_STATUS_LANHOST_HNCLIENT_UNSUPPORTED_CONFIG";
            break;
        case NGI_STATUS_LANHOST_HNCLIENT_BUSY:
            ngi_status_str = "NGI_STATUS_LANHOST_HNCLIENT_BUSY";
            break;
#else
        case NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG:
            ngi_status_str = "NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG";
            break;
        case NGI_STATUS_LANHOST_DHCP_ALG_BUSY:
            ngi_status_str = "NGI_STATUS_LANHOST_DHCP_ALG_BUSY";
            break;
#endif

        default:
            (void)snprintf(default_ngi_status_str, sizeof(default_ngi_status_str), "<unkown error %#x>", ngi_status);
            ngi_status_str = default_ngi_status_str;
            break;
    }
    return ngi_status_str;
}



SYSTEM_STATUS ncm_ngi_common_convert_status(NGI_STATUS ngi_status)
{
    SYSTEM_STATUS l_status;

    switch (ngi_status)
    {
        /* Common API errors */
        case NGI_STATUS_OK:
            l_status = NCM_STATUS_OK;
            break;
        case NGI_STATUS_FAILURE:
            l_status = NCM_STATUS_FAILURE;
            break;
        case NGI_STATUS_NO_MEMORY:
            l_status = NCM_STATUS_NO_MEMORY;
            break;
        case NGI_STATUS_CONNECTION_ERROR:
            l_status = NCM_STATUS_FAILURE;
            break;
        case NGI_STATUS_INVALID_PARAMS:
            l_status = NCM_STATUS_INVALID_PARAMETER;
            break;
        case NGI_STATUS_NOT_SUPPORTED:
            l_status = NCM_STATUS_NOT_SUPPORTED;
            break;
        case NGI_STATUS_UNKNOWN_DEVICE:
            l_status = NCM_STATUS_NO_INTERFACE;
            break;
        case NGI_STATUS_ARRAY_OUT_OF_BOUNDS:
            l_status = NCM_STATUS_NO_EXIST;
            break;
        case NGI_STATUS_EVENT_QUEUE_OVERFLOW:
            l_status = NCM_STATUS_OVERFLOW;
            break;

#ifdef NCM_NGI_HELPER_LANHOST_DRAFT
        /* LAN Host API errors */
        case NGI_STATUS_LANHOST_HNCLIENT_UNSUPPORTED_CONFIG:
            l_status = NCM_STATUS_FAILURE;  /* better than NCM_STATUS_INVALID_PARAMETER */
            break;
        case NGI_STATUS_LANHOST_HNCLIENT_BUSY:
            l_status = NCM_STATUS_FAILURE;
            break;
#else
        /* LAN Host API errors */
        case NGI_STATUS_LANHOST_DHCP_ALG_UNSUPPORTED_CONFIG:
            l_status = NCM_STATUS_FAILURE;  /* better than NCM_STATUS_INVALID_PARAMETER */
            break;
        case NGI_STATUS_LANHOST_DHCP_ALG_BUSY:
            l_status = NCM_STATUS_FAILURE;
            break;
#endif  /*NCM_NGI_HELPER_LANHOST_DRAFT*/
        default:
            /* Should not happen. */
            l_status = NCM_STATUS_FAILURE;
            break;
    }
    return l_status;
}


NCM_IF_AddressingType_t ncm_ngi_common_convert_addressing_type(NGIAddressingType ngi_addressing_type)
{
    NCM_IF_AddressingType_t l_addressingType;

    switch (ngi_addressing_type)
    {
        case NGI_ADDRESSING_TYPE_UNCONFIGURED:
        {
            l_addressingType = NCM_ADDRESSING_TYPE_UNCONFIGURED;
            break;
        }
        case NGI_ADDRESSING_TYPE_DHCP:
        case NGI_ADDRESSING_TYPE_DHCP6:
        {
            l_addressingType = NCM_ADDRESSING_TYPE_DHCP;
            break;
        }
        case NGI_ADDRESSING_TYPE_STATIC:
        {
            l_addressingType = NCM_ADDRESSING_TYPE_STATIC;
            break;
        }
        case NGI_ADDRESSING_TYPE_AUTOIP:
        case NGI_ADDRESSING_TYPE_AUTOCONF:
        {
            l_addressingType = NCM_ADDRESSING_TYPE_AUTO_IP;
            break;
        }
        default:
        {
            /* Must not happen. */
            l_addressingType = NCM_ADDRESSING_TYPE_UNCONFIGURED;
            break;
        }
    }

    return l_addressingType;
}


const char *ncm_ngi_service_itos(NGIService service)
{
    static char default_ngi_service_str[32];  /* Keep 10+1 char for Hexa value. */
    char *service_str = NULL;

    if ((service >= NGI_SERVICE_UNDEF) && (service < NGI_SERVICE_LASTVALUE)) {
        service_str = s_service_str_list[service];
    }
    else {
        (void)snprintf(default_ngi_service_str, sizeof(default_ngi_service_str), "<unkown service %#x>", service);
        service_str = default_ngi_service_str;
    }
    return service_str;
}


const char *ncm_ngi_common_device_print_name(const NGIDevice * dev)
{
    static char l_devname_str[24];  /* Keep 10+1 char for Hexa value. */

    (void)snprintf(l_devname_str, sizeof(l_devname_str), "dev.{%u}", dev->handle);

    return l_devname_str;
}


/*! @brief  Create an interface name using the NGI device handler */
void ncm_ngi_common_create_if_name(NCM_IF_Name_t ifName, const NGIDevice * dev)
{
    (void)snprintf(ifName, sizeof(NCM_IF_Name_t), "ngi_if%u", dev->handle);
}


ncm_server_interface_status *ncm_ngi_get_interface_from_ngi_dev(const NGIDevice * dev)
{
#if 0
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t    l_nb_interfaces;
    uint32_t    ifIndex;
    NGIDevice   *l_dev;
#endif
    NCM_IF_Name_t l_ifName = "";
    ncm_server_interface_status *l_interface;

    NCM_LOG_FN_ENTRY("ncm_ngi_get_interface_from_ngi_dev");


#if 0
    ncm_server_interface_status_list_get_nb(
            S_NCM_SERVER->CurrentConf->InterfaceList,
            S_NCM_SERVER->CurrentInterfaceStatusList,
            NCM_IF_ACCESS_METHOD_NGI,
            &l_nb_interfaces);

    for (ifIndex= 0U; ifIndex<l_nb_interfaces; l_nb_interfaces++)
    {
        interface = (ncm_server_interface_status *)(void *)ncm_server_interface_status_get_by_index(
                S_NCM_SERVER->CurrentConf->InterfaceList,
                S_NCM_SERVER->CurrentInterfaceStatusList,
                NCM_IF_ACCESS_METHOD_NGI,
                ifIndex);

        l_dev = NCM_NGI_GET_DEV(interface);
        if (NULL == l_dev)
        {
            NCM_LOG_ERROR(("No NGI device context for the interface \"%s\".",
                    interface->Name));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }
    }
#endif

    /* Re-create the interface name from the NGI device handle. */
    ncm_ngi_common_create_if_name(l_ifName, dev);

    l_interface = ncm_server_main_find_interface_status_by_name(l_ifName);

    NCM_LOG_FN_EXIT(l_interface);
    return l_interface;

    /*if (NULL == interface)
    {
        NCM_LOG_INFO(("No interface found with name \"%s\".", l_ifName));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }*/

#if 0
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
#endif
}


