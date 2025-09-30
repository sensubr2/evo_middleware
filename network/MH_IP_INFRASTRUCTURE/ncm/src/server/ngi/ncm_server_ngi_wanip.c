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

#include <ncm_server_main.h>    /* To access the list of interfaces. */

#include <ncm_server_ngi_common.h>
#include <ncm_server_ngi_wanip.h>

#include <ncm_server_wanip.h>
#include <ncm_server_ip.h>
#include <ncm_server_portmapping.h>


#define NEGOCIATE_PORT  (1)


/***************************************************************************
 *          Structures
 ***************************************************************************/

#ifdef NEGOCIATE_PORT
typedef struct
{
    NGIPort port_first;
    NGIPort port_last;
} ncm_ngi_ports_pool;
#endif


/***************************************************************************
 *          Static variables
 ***************************************************************************/

#ifdef NEGOCIATE_PORT
/*! @brief  Default external pool range. */
static const ncm_ngi_ports_pool s_ncm_ngi_ext_ports_pool = {49501, 49516};
#endif


/***************************************************************************
 *          Macros
 ***************************************************************************/

#ifndef DIAG_RELEASE
/*! @brief  Print the PM fields. */
#define NCM_NGI_PORTMAPPING_PRINT( ngiPortMapping )                                 \
    do {                                                                            \
        char addr_str[256];                                                         \
        NCM_LOG_INFO(("\t.description = \"%s\"", ngiPortMapping->description));     \
        NCM_LOG_INFO(("\t.externalPort = %u", ngiPortMapping->externalPort));       \
        (void)ncm_common_display_sockaddr_storage(                                        \
                    &ngiPortMapping->internalClient,                                \
                    addr_str,                                                       \
                    sizeof(addr_str));                                              \
        NCM_LOG_INFO(("\t.internalClient = %s", addr_str));                         \
        NCM_LOG_INFO(("\t.internalPort = %u", ngiPortMapping->internalPort));       \
        NCM_LOG_INFO(("\t.leaseDuration = %u", ngiPortMapping->leaseDuration));     \
        NCM_LOG_INFO(("\t.protocol = %u", ngiPortMapping->protocol));               \
        (void)ncm_common_display_sockaddr_storage(                                        \
                        &ngiPortMapping->remoteHost,                                \
                        addr_str,                                                   \
                        sizeof(addr_str));                                          \
        NCM_LOG_INFO(("\t.remoteHost = %s", addr_str));                             \
    } while (0)
#else
#define NCM_NGI_PORTMAPPING_PRINT( ngiPortMapping )
#endif  /*DIAG_RELEASE*/



/***************************************************************************
 *          Private functions declarations
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wanip_get_address(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t                addrIndex,
                        NCM_IF_Address_t      * ifAddress,
                        uint32_t                ifFilter);

/*! @brief  Delete a Port Mapping */
static SYSTEM_STATUS ncm_server_ngi_wanip_port_mapping_delete_entry(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t * portMapping);

/*! @brief  Allocate the port mapping table and get all PM. Free the table with ncm_ngi_wanip_port_mapping_free_table() */
static SYSTEM_STATUS ncm_ngi_wanip_port_mapping_allocate_and_get_table(
        const NGIDevice * dev,
        NGIPortMapping  ** portMappingTable,
        uint32_t        * numEntriesReturned);

/*! @brief  Free the port mapping tables allocated by ncm_ngi_wanip_port_mapping_allocate_and_get_table() */
static void ncm_ngi_wanip_port_mapping_free_table(
        NGIPortMapping  ** portMappingTable);

/***************************************************************************
 *          Private functions - Tools
 ***************************************************************************/

/*! @brief  This function convert a NGI PM entry into a NCM format.
 */
static void ncm_ngi_portmapping_convert_to_ncm(
        NCM_PortMapping_t * portMapping,
        const NGIPortMapping * ngiPortMapping,
        const NGIDevice * portMappingDevice)
{
    memset(portMapping, 0, sizeof(*portMapping));
    strncpy(portMapping->description, (char*)ngiPortMapping->description, sizeof(portMapping->description));
    portMapping->externalPort = (NCM_Port_t)ngiPortMapping->externalPort;
    ncm_ngi_common_create_if_name(portMapping->ifName, portMappingDevice);
    memcpy(&portMapping->internalClient, &ngiPortMapping->internalClient, sizeof(portMapping->internalClient));
    portMapping->internalPort = (NCM_Port_t)ngiPortMapping->internalPort;
    portMapping->leaseDuration = (NCM_Time_t)ngiPortMapping->leaseDuration;
    portMapping->protocol = (NCM_Protocol_t)ngiPortMapping->protocol;
    memcpy(&portMapping->remoteHost, &ngiPortMapping->remoteHost, sizeof(portMapping->remoteHost));
}


#ifndef NCM_NO_PORTMAPPING_DESCRIPTION_MAC_ADDING
/*! @brief  CQ1616414: This function convert a NCM PM description into NGI format,
 * and put the MAC address at the place of the STB ID.
 * This is because the STB ID is not filled by clients, so it's not possible to
 * identify a PM created by different STBs.
 */
static void ncm_ngi_portmapping_convert_to_ngi_custom_description(
        uint8_t       * ngiPortMappingDescription,
        const char    * portMappingDescription)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NCM_IF_Name_t   l_defaultLanInterface = "";
    NCM_IF_HWAddress_t  l_hwAddress;
    char l_hwAddressStr[12+1];    /* A MAC address is 6 bytes. The ASCII format will be twice + one for \0. */

    NCM_LOG_FN_ENTRY("ncm_ngi_portmapping_convert_to_ngi_custom_description");


    /* Requested description format is "<STB-ID>::<Client_component_name>::< id>"
     * If client provides a description with (<STB-ID> == 0), erase it with the
     * MAC address of the default LAN interface.
     */

    /* Get the MAC address of the default LAN interface. We get the static one from
     * config file to not be affected by interfaces switch (WiFi, Eth, MoCA).
     */
    memset(&l_hwAddress, 0, sizeof(NCM_IF_HWAddress_t));

    l_status = ncm_server_main_get_default_lan_interface_from_config_file(l_defaultLanInterface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the default LAN interface: %#x", l_status));
    }
    else
    {
        l_status = ncm_server_interface_get_hw_address(
                &l_hwAddress,
                *ncm_server_main_get_interface_status_list(),
                l_defaultLanInterface);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the default LAN interface MAC address: %#x", l_status));

            /* Continue anyway with a zero MAC address. */
        }
    }

    /* Fill the MAC address, and append "::" + the original PM description. */
    ncm_bin_to_hexa_str(
            l_hwAddressStr,
            sizeof(l_hwAddressStr),
            l_hwAddress.address.ethernet,
            sizeof(l_hwAddress.address.ethernet));
    snprintf((char*)ngiPortMappingDescription, NGINAME_SIZE, "%s::%s",
            l_hwAddressStr,
            portMappingDescription);

    /*NCM_LOG_INFO(("New NGI Port Mapping description: \"%s\"", ngiPortMappingDescription));*/

    NCM_LOG_FN_EXIT(l_status);
}
#endif


/*! @brief  This function convert a NCM PM entry into a NGI format.
 */
static void ncm_ngi_portmapping_convert_to_ngi(
        NGIPortMapping * ngiPortMapping,
        const NCM_PortMapping_t * portMapping)
{
    memset(ngiPortMapping, 0, sizeof(*ngiPortMapping));
    strncpy((char*)ngiPortMapping->description, portMapping->description, sizeof(ngiPortMapping->description));
    ngiPortMapping->externalPort = (NGIPort)portMapping->externalPort;
    memcpy(&ngiPortMapping->internalClient, &portMapping->internalClient, sizeof(ngiPortMapping->internalClient));
    ngiPortMapping->internalPort = (NGIPort)portMapping->internalPort;
    ngiPortMapping->leaseDuration = (NGITime)portMapping->leaseDuration;
    ngiPortMapping->protocol = (NGIProtocol)portMapping->protocol;
    memcpy(&ngiPortMapping->remoteHost, &portMapping->remoteHost, sizeof(ngiPortMapping->remoteHost));

    /* CQ1616414: Add the MAC address to the description. */
#ifndef NCM_NO_PORTMAPPING_DESCRIPTION_MAC_ADDING
    ncm_ngi_portmapping_convert_to_ngi_custom_description(
                ngiPortMapping->description,
                portMapping->description);
#endif
}


/*! @brief  Search a PM in a given PM table based on its description.
 */
static NGIPortMapping * ncm_ngi_portmapping_search_by_descr(
        NGIPortMapping    * ngiPortMappingTable,
        uint32_t            numEntries,
        const char        * description)
{
    uint32_t l_i;
    NGIPortMapping * l_ngiPM = NULL;
    const char * l_ngiPMDescription = NULL;


    /* CQ1616414: the NGI PM description will contain the MAC address. */
#ifndef NCM_NO_PORTMAPPING_DESCRIPTION_MAC_ADDING
    uint8_t l_ngiPMCustomDescription[NGINAME_SIZE];

    ncm_ngi_portmapping_convert_to_ngi_custom_description(
            l_ngiPMCustomDescription,
            description);

    l_ngiPMDescription = (const char *)l_ngiPMCustomDescription;
#else
    l_ngiPMDescription = description;
#endif

    for (l_i = 0U; l_i < numEntries; l_i++)
    {
        if (0 == strncmp((char *)ngiPortMappingTable[l_i].description,
                l_ngiPMDescription,
                sizeof(ngiPortMappingTable[l_i].description)))
        {
            l_ngiPM = &(ngiPortMappingTable[l_i]);
            break;
        }
    }
    return l_ngiPM;
}


#ifdef NEGOCIATE_PORT
/*! @brief  Check whether an external port is already used in the given PM table.
 */
static bool ncm_ngi_portmapping_is_ext_port_in_pm_table(
        NGIPortMapping * ngiPortMappingTable,
        uint32_t        numEntries,
        NGIPort         externalPort)
{
    uint32_t    l_i;
    bool        l_is_found = false;

    for (l_i = 0U; l_i<numEntries; l_i++)
    {
        if (externalPort == ngiPortMappingTable[l_i].externalPort) {
            l_is_found = true;
        }
    }
    return l_is_found;
}


/*! @brief  Find an PM external port available on the given device.
 */
static SYSTEM_STATUS ncm_ngi_portmapping_get_available_ext_port(
        const NGIDevice * dev,
        NGIPort         * externalPort)
{
    SYSTEM_STATUS     l_status = NCM_STATUS_OK;
    NGI_STATUS        l_ngi_status = NGI_STATUS_OK;
    uint32_t          l_numEntries = 0U;
    NGIPort           l_port = 0U, l_port_available = 0U;
    bool              l_is_available = false;
    NGIPortMapping  * l_p_portMappingTable = NULL;


    NCM_LOG_FN_ENTRY("ncm_ngi_portmapping_get_available_ext_port");


    /* Retrieve all the configured PM. */
    l_status = ncm_ngi_wanip_port_mapping_allocate_and_get_table(dev, &l_p_portMappingTable, &l_numEntries);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to retrieve the port mapping entries on the device \"%s\": %#x.",
                ncm_ngi_common_device_print_name(dev),
                l_status));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    if ((0U != l_numEntries) &&
        (NULL != l_p_portMappingTable))
    {
        /* Search an available port within the static pool. */
        for (l_port = s_ncm_ngi_ext_ports_pool.port_first;
            (l_port <= s_ncm_ngi_ext_ports_pool.port_last && !l_is_available);
            l_port++)
        {
            l_is_available = (ncm_ngi_portmapping_is_ext_port_in_pm_table(
                    l_p_portMappingTable,
                    l_numEntries,
                    l_port) ? false : true);
            if (l_is_available) {
                /* We found our available port. */
                l_port_available = l_port;
            }
        }
        /* l_p_portMappingTable will be freed later. */
    }
    else
    {
        /* No PM is currently configured on this device.
         * Choose the first one in the pool.
         */
        l_port_available = s_ncm_ngi_ext_ports_pool.port_first;
        l_is_available = true;
    }

    if (l_is_available)
    {
        NCM_LOG_MILESTONE(("Found an available external port %u.", l_port_available));

        /* Return the external port. */
        *externalPort = l_port_available;
    }
    else {
        l_status = NCM_STATUS_NO_EXIST;
    }

Error:
    /* Free the table allocated with ncm_ngi_wanip_port_mapping_allocate_and_get_table(). */
    ncm_ngi_wanip_port_mapping_free_table(&l_p_portMappingTable);
    NCM_LOG_FN_EXIT(l_status);
    return NCM_STATUS_OK;
}
#endif /*NEGOCIATE_PORT*/


/*! @brief  Free the port mapping tables allocated by ncm_ngi_wanip_port_mapping_allocate_and_get_table() */
static void ncm_ngi_wanip_port_mapping_free_table(
        NGIPortMapping  ** portMappingTable)
{
    NCM_LOG_FN_ENTRY("ncm_ngi_wanip_port_mapping_free_table");
    if (NULL != *portMappingTable)
    {
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Freeing the NGI port mapping table at address %#x.",
                     *portMappingTable));
#endif /* NCM_DEBUG_MEMORY */
        NCM_SERVER_FREE(*portMappingTable);
        *portMappingTable = NULL;
    }
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


/*! @brief  Allocate the port mapping table and get all PM. Free the table with ncm_ngi_wanip_port_mapping_free_table() */
static SYSTEM_STATUS ncm_ngi_wanip_port_mapping_allocate_and_get_table(
        const NGIDevice * dev,
        NGIPortMapping  ** portMappingTable,
        uint32_t        * numEntriesReturned)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NGI_STATUS      l_ngi_status = NGI_STATUS_OK;
    NGIPortMapping  * l_p_portMappingTable = NULL;
    uint32_t        l_numEntries = 0U;

    NCM_LOG_FN_ENTRY("ncm_ngi_wanip_port_mapping_allocate_and_get_table");

    l_ngi_status = g_ngi_ctx.wanip.get_port_mapping_num_entries(dev, &l_numEntries);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Failed to retrieve the number of port mapping entries on the device \"%s\": %s.",
                ncm_ngi_common_device_print_name(dev),
                ncm_ngi_status_itos(l_ngi_status)));
        /* Set to 0 the returned entry number. */
        l_numEntries = 0U;
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    if (0U != l_numEntries)
    {
        l_p_portMappingTable = NCM_SERVER_ALLOC(l_numEntries * sizeof(*l_p_portMappingTable));
        if (NULL == l_p_portMappingTable)
        {
            NCM_LOG_ERROR(("Failed to allocated the port mapping table (%ub).",
                        l_numEntries * sizeof(*l_p_portMappingTable)));
            l_status = NCM_STATUS_NO_MEMORY;
            /* Set to 0 the returned entry number. */
            l_numEntries = 0U;
            goto Error;
        }
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated %d NGI port mapping%s (%ub) at address %#x.",
                    l_numEntries, ((l_numEntries>1)?"s":""), (l_numEntries * sizeof(*l_p_portMappingTable)), l_p_portMappingTable));
#endif

        l_ngi_status = g_ngi_ctx.wanip.get_port_mapping_table(
                    dev,
                    l_p_portMappingTable,
                    l_numEntries);
        if (NGI_STATUS_OK != l_ngi_status)
        {
            NCM_LOG_ERROR(("Failed to retrieve the port mapping table on the device \"%s\": %s.",
                    ncm_ngi_common_device_print_name(dev),
                    ncm_ngi_status_itos(l_ngi_status)));
            l_status = ncm_ngi_common_convert_status(l_ngi_status);
#ifdef NCM_DEBUG_MEMORY
            NCM_LOG_INFO(("Freeing %d NGI port mapping%s (%ub) at address %#x.",
                        l_numEntries, ((l_numEntries>1)?"s":""), (l_numEntries * sizeof(*l_p_portMappingTable)), l_p_portMappingTable));
#endif /* NCM_DEBUG_MEMORY */
            NCM_SERVER_FREE(l_p_portMappingTable);
            l_p_portMappingTable = NULL;
            *numEntriesReturned = 0U;
            goto Error;
        }
        NCM_LOG_INFO(("%u NGI port mapping%s ha%s been retrieved.", l_numEntries, ((l_numEntries>1)?"s":""), ((l_numEntries>1)?"ve":"s")));
    }

Error:
    *portMappingTable = l_p_portMappingTable;
    *numEntriesReturned = l_numEntries;
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - WAN IP
 ***************************************************************************/


#if 0
static SYSTEM_STATUS ncm_server_ngi_wanip_get_capabilities(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_WANIP_Capabilities_t  * capabilities)
{
    return NCM_STATUS_OK;
}


SYSTEM_STATUS NCM_IF_WANIP_IsNATEnabled(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        bool                 * isNATEnabled);

/* in NCM_IF ? */
SYSTEM_STATUS NCM_IF_WANIP_IsDNSEnabled(
SYSTEM_STATUS NCM_IF_WANIP_IsDNSNegociated(
        NCM_SESSION_Handle_t   sessionHandle,
        const NCM_IF_Name_t    ifName,
        bool                 * isDNSEnabled);
#endif

static SYSTEM_STATUS ncm_server_ngi_wanip_get_connection_status(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_WANIP_ConnectionStatus_t * connectionStatus)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWANIPConnectionStatusInfo statusInfo;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_connection_status");


    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(connectionStatus != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wanip.get_status_info);

    l_ngi_status = g_ngi_ctx.wanip.get_status_info(l_dev, &statusInfo);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Getting the connection status on the WAN IP interface \"%s\" fails: %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    NCM_LOG_INFO(("WAN IP interface \"%s\" connection status: %u.",
            interface->Name, statusInfo.connectionStatus));

    *connectionStatus = (NCM_WANIP_ConnectionStatus_t)statusInfo.connectionStatus;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_get_last_connection_error(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_WANIP_ConnectionError_t * lastConnectionError)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWANIPConnectionStatusInfo statusInfo;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_last_connection_error");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wanip.get_status_info(l_dev, &statusInfo);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Getting the last connection error on the WAN IP interface \"%s\" fails: %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    NCM_LOG_INFO(("WAN IP interface \"%s\" last connection error: %u.",
            interface->Name, statusInfo.lastConnectionError));

    *lastConnectionError = (NCM_WANIP_ConnectionError_t)statusInfo.lastConnectionError;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/***************************************************************************
 *          Private functions - Port Mapping
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wanip_port_mapping_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWANIPConnectionCapabilities l_capabilities;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_port_mapping_get_capabilities");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_status = ncm_server_ngi_wanip_get_capabilities(l_dev, &l_capabilities);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Unable to get WAN IP capabilities of interface \"%s\": %#x.",
                interface->Name, l_status));
        goto Error;
    }

    if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(l_capabilities.features, NGI_WANIPCONNECTION_FEATURE_PORT_MAPPING))
    {
        /* Port Mapping feature is not supported. */
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_port_mapping_get_num_entries(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t             * numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_port_mapping_get_num_entries");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wanip.get_port_mapping_num_entries(l_dev, numEntries);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Failed to retrieve the number of port mapping entries on the interface \"%s\": %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    NCM_LOG_INFO(("WAN IP interface \"%s\" number of Port Mapping entries: %u.",
            interface->Name, *numEntries));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_port_mapping_get_entries(
                        NCM_SESSION_Handle_t        sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_PortMapping_t         * portMappingEntries,
                        uint32_t                    numEntries)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIPortMapping l_portMappingTable[numEntries];
    uint32_t l_i;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_port_mapping_get_entries");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wanip.get_port_mapping_table(
            l_dev,
            l_portMappingTable,
            numEntries);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Failed to retrieve the port mapping table on the interface \"%s\": %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Convert the NGI PM table into a NCM format. */
    for (l_i = 0U; l_i<numEntries; l_i++)
    {
        ncm_ngi_portmapping_convert_to_ncm(
                &portMappingEntries[l_i],
                &l_portMappingTable[l_i],
                l_dev);
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Add a Port Mapping and return the negotiated port. */
static SYSTEM_STATUS ncm_server_ngi_wanip_port_mapping_add_entry(
                        NCM_SESSION_Handle_t        sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t   * portMapping,
                        NCM_Port_t                * externalPort,
                        NCM_Time_t                * leaseDuration)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NGI_STATUS      l_ngi_status = NGI_STATUS_OK;
    NGIDevice     * l_dev = NULL;
    NGIPortMapping  l_portMapping;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_port_mapping_add_entry");
    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(portMapping != NULL);
    NCM_COMMON_ASSERT(externalPort != NULL);
    NCM_COMMON_ASSERT(leaseDuration != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    /* Delete the entry and read it if already exists. */
    l_status = ncm_server_ngi_wanip_port_mapping_delete_entry(
            sessionHandle, interface, portMapping);
    if (NCM_STATUS_OK == l_status)
    {
        NCM_LOG_INFO(("The previous port mapping has been removed from the Puma 5."));
    }
    else if (NCM_STATUS_NO_EXIST == l_status)
    {
        NCM_LOG_INFO(("No previous port mapping to remove."));
    }
    else
    {
        /* Failure case */
        NCM_LOG_ERROR(("Failed to remove the previous port mapping: %#x.",
                    l_status));
        /* Don't want to go to error. Anyway, try to add the port mapping. */
        /* goto Error; */
    }

    /*Reset the status, because failure to remove PM should not impact.*/
    l_status = NCM_STATUS_OK;

    ncm_ngi_portmapping_convert_to_ngi(&l_portMapping, portMapping);

#ifdef NEGOCIATE_PORT
    l_status = ncm_ngi_portmapping_get_available_ext_port(
            l_dev, &l_portMapping.externalPort);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not find an available external port: %#x", l_status));
        goto Error;
    }
#endif

    NCM_LOG_INFO(("Add new port mapping on device \"%s\":",
            ncm_ngi_common_device_print_name(l_dev)));
    NCM_NGI_PORTMAPPING_PRINT((&l_portMapping));

    l_ngi_status = g_ngi_ctx.wanip.add_port_mapping(
            l_dev,
            &l_portMapping);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Failed to add a port mapping table on the interface \"%s\": %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Return the negotiated external port. */
    *externalPort = (NCM_Port_t)l_portMapping.externalPort;

    /* Return the lease duration in case it has been overwritten. */
    *leaseDuration = (NCM_Time_t)l_portMapping.leaseDuration;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Delete a Port Mapping */
static SYSTEM_STATUS ncm_server_ngi_wanip_port_mapping_delete_entry(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t * portMapping)
{
    SYSTEM_STATUS   l_status = NCM_STATUS_OK;
    NGI_STATUS      l_ngi_status = NGI_STATUS_OK;
    NGIDevice     * l_dev = NULL;
    NGIPortMapping *l_ngiPM = NULL;
    uint32_t        l_numEntriesReturned = 0U;
    NGIPortMapping *l_p_portMappingTable = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_port_mapping_delete_entry");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    /* Retrieve the currently configured PM. */
    l_status = ncm_ngi_wanip_port_mapping_allocate_and_get_table(
            l_dev, &l_p_portMappingTable, &l_numEntriesReturned);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not retrieve the Port Mapping list: %#x.",
                    l_status));
        goto Error;
    }

    if (l_numEntriesReturned == 0U)
    {
        NCM_LOG_WARN(("The Port Mapping list is empty."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    /* Retrieve the exact PM in the list. */
    l_ngiPM = ncm_ngi_portmapping_search_by_descr(
            l_p_portMappingTable,
            l_numEntriesReturned,
            portMapping->description);
    /*
     * Free the port mapping table allocated by ncm_ngi_wanip_port_mapping_allocate_and_get_table()
     * before going ahead with the result of ncm_ngi_portmapping_search_by_descr().
     */
    ncm_ngi_wanip_port_mapping_free_table(&l_p_portMappingTable);

    if (l_ngiPM == NULL)
    {
        NCM_LOG_WARN(("The Port Mapping \"%s\" is not in the list. Can happen while adding a new PM.",
                portMapping->description));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    NCM_LOG_INFO(("Delete port mapping on device \"%s\":",
            ncm_ngi_common_device_print_name(l_dev)));
    NCM_NGI_PORTMAPPING_PRINT(l_ngiPM);

    l_ngi_status = g_ngi_ctx.wanip.del_port_mapping(
            l_dev,
            l_ngiPM);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Failed to delete a port mapping on the interface \"%s\": %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Private functions - IP
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_ngi_wanip_get_nb_addresses(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t              * ifNumAddresses,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_WANIP_ConnectionStatus_t l_connectionStatus;
    NCM_IF_Address_t l_ifAddress;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_nb_addresses");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifNumAddresses != NULL);


    /* First, Check the connection status. */
    l_status = ncm_server_ngi_wanip_get_connection_status(
            sessionHandle,
            interface,
            &l_connectionStatus);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed ncm_server_ngi_wanip_get_connection_status: %#lx.", l_status));
        goto Error;
    }

    if (l_connectionStatus != NCM_WANIP_STATUS_CONNECTED)
    {
        NCM_LOG_INFO(("WAN Interface not connected: %#lx.", l_connectionStatus));
        *ifNumAddresses = 0;
        goto Error;
    }

    /* We need to retrieve the address and check its validity before returning one address.
     * This is not very efficient, as we may retrieve it twice.
     * Think about changing it with new IPv6 address API.
     */
    l_status = ncm_server_ngi_wanip_get_address(
            sessionHandle,
            interface,
            0U /*addrIndex: there is only one supported address. */,
            &l_ifAddress,
            ifFilter);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed ncm_server_ngi_wanip_get_address: %#lx.", l_status));
        goto Error;
    }

    /* Check the address is set. */
    l_status = ncm_server_util_check_sockaddr_storage(&l_ifAddress.address, false);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        *ifNumAddresses = 0;
        /* If the function ncm_server_util_check_sockaddr_storage fails, just ignore the address. */
        l_status = NCM_STATUS_OK;
    }
    else
    {
        *ifNumAddresses = 1;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_get_address(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t                addrIndex,
                        NCM_IF_Address_t      * ifAddress,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev = NULL;
    NGIWANIPConnectionConfig config;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_address");

    NCM_COMMON_ASSERT(interface != NULL);
    NCM_COMMON_ASSERT(ifAddress != NULL);


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    NCM_NGI_COMMON_CHECK_VT_FUNC_GOTO_ERROR(g_ngi_ctx.wanip.get_config);

    l_ngi_status = g_ngi_ctx.wanip.get_config(l_dev, &config);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - WAN IP get_config on NGI device \"%s\" error: %s.",
                ncm_ngi_common_device_print_name(l_dev),
                ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    memset(ifAddress, 0, sizeof(NCM_IF_Address_t));
    memcpy(&(ifAddress->address), &(config.externalIPAddress), sizeof(struct sockaddr_storage));
    ifAddress->prefixLength = config.prefixLength;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_add_adress(
                        NCM_SESSION_Handle_t      sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t  * ifAddress)
{
    return NCM_STATUS_NOT_SUPPORTED;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_del_address(
                        NCM_SESSION_Handle_t     sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t * ifAddress)
{
    return NCM_STATUS_NOT_SUPPORTED;
}


    /* Flags */
    /* Stats */
    /* MTU */
    /* DHCP ? */

static SYSTEM_STATUS ncm_server_ngi_wanip_get_gateway(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_Address_t     * ifGwAddresse,
                        uint32_t               ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev = NULL;
    NGIWANIPConnectionConfig config;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_gateway");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    memset(&config, 0, sizeof(config));

    l_ngi_status = g_ngi_ctx.wanip.get_config(l_dev, &config);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Getting the configuration of the WAN IP interface \"%s\" fails: %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    memset(ifGwAddresse, 0, sizeof(NCM_IF_Address_t));
    memcpy(&(ifGwAddresse->address), &(config.defaultGateway), sizeof(struct sockaddr_storage));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_get_dns_addresses(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_Address_t      * ifPrimaryDNSAddress,
                        NCM_IF_Address_t      * ifSecondaryDNSAddress,
                        uint32_t                ifFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev = NULL;
    NGIWANIPConnectionConfig config;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_dns_addresses");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    memset(&config, 0, sizeof(config));

    l_ngi_status = g_ngi_ctx.wanip.get_config(l_dev, &config);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Getting the configuration of the WAN IP interface \"%s\" fails: %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    memset(ifPrimaryDNSAddress, 0, sizeof(NCM_IF_Address_t));
    memcpy(&(ifPrimaryDNSAddress->address), &(config.DNSServers[0]), sizeof(struct sockaddr_storage));
    memset(ifSecondaryDNSAddress, 0, sizeof(NCM_IF_Address_t));
    memcpy(&(ifSecondaryDNSAddress->address), &(config.DNSServers[1]), sizeof(struct sockaddr_storage));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_ngi_wanip_get_addressing_type(
                        NCM_SESSION_Handle_t   sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_AddressingType_t * addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev;
    NGIWANIPConnectionConfig config;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_addressing_type");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    l_ngi_status = g_ngi_ctx.wanip.get_config(l_dev, &config);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Getting the configuration of the WAN IP interface \"%s\" fails: %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    NCM_LOG_INFO(("WAN IP interface \"%s\" addressing type: %#x.",
                        interface->Name, config.addressingType));

    *addressingType = ncm_ngi_common_convert_addressing_type(config.addressingType);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_ngi_wanip_get_hw_address(
                        ncm_server_interface_status * interface,
                        NCM_IF_HWAddress_t * HWAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS  l_ngi_status = NGI_STATUS_OK;
    NGIDevice   *l_dev = NULL;
    NGIWANIPConnectionConfig config;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_hw_address");


    NCM_NGI_GET_DEV_GOTO_ERROR(l_dev, interface);

    memset(&config, 0, sizeof(config));
    memset(HWAddress, 0, sizeof(NCM_IF_HWAddress_t));

    l_ngi_status = g_ngi_ctx.wanip.get_config(l_dev, &config);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("Getting the configuration of the WAN IP interface \"%s\" fails: %s.",
                    interface->Name, ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    HWAddress->addressType = NCM_IF_HW_ADDR_TYPE_ETHERNET;
    memcpy(HWAddress->address.ethernet, &(config.MACAddress), 6*sizeof(uint8_t));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Global virtual table
 ***************************************************************************/


static const struct ncm_wanip_vt g_ncm_ngi_wanip_vt = {
#if 0
    ncm_server_ngi_wanip_get_capabilities,
#endif
    ncm_server_ngi_wanip_get_connection_status,
    ncm_server_ngi_wanip_get_last_connection_error
};


static const struct ncm_ip_vt g_ncm_ngi_wanip_ip_vt = {
#if 0
    ncm_server_ngi_wanip_ip_get_capabilities,
    ncm_server_ngi_wanip_get_addresses,
#endif
    ncm_server_ngi_wanip_get_nb_addresses,
    ncm_server_ngi_wanip_get_address,
    ncm_server_ngi_wanip_add_adress,
    ncm_server_ngi_wanip_del_address,

    ncm_server_ngi_wanip_get_gateway,
    ncm_server_ngi_wanip_get_dns_addresses,
    ncm_server_ngi_wanip_get_addressing_type
};


static const struct ncm_portmapping_vt g_ncm_ngi_wanip_portmapping_vt = {
    ncm_server_ngi_wanip_port_mapping_get_capabilities,
    ncm_server_ngi_wanip_port_mapping_get_num_entries,
    ncm_server_ngi_wanip_port_mapping_get_entries,
    ncm_server_ngi_wanip_port_mapping_add_entry,
    ncm_server_ngi_wanip_port_mapping_delete_entry
};


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_ngi_wanip_get_capabilities(
                        const NGIDevice * dev,
                        NGIWANIPConnectionCapabilities * capabilities)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS    l_ngi_status = NGI_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_get_capabilities");

    l_ngi_status = g_ngi_ctx.wanip.get_capabilities(dev, capabilities);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wanip.get_capabilities error: %s.", ncm_ngi_status_itos(l_ngi_status)));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    NCM_LOG_INFO(("NGI device \"%s\" WAN IP capabilities: %#x.",
            ncm_ngi_common_device_print_name(dev), capabilities->features));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_ngi_wanip_init_event_queue(
                        int * event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS    l_ngi_status = NGI_STATUS_OK;
    uint32_t      l_events_mask = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_init_event_queue");


    /* Initialize the event queue */
    l_ngi_status = g_ngi_ctx.wanip.open_event_queue(event_queue_fd);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wanip.open_event_queue error: %s.", ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
        goto Error;
    }

    /* Subscribe to WAN IP connection events */
    l_events_mask = (NGI_WANIPCONNECTION_EVENT_UNCONFIGURED|
            NGI_WANIPCONNECTION_EVENT_CONNECTING|
            NGI_WANIPCONNECTION_EVENT_CONNECTED|
            NGI_WANIPCONNECTION_EVENT_DISCONNECTING|
            NGI_WANIPCONNECTION_EVENT_DISCONNECTED|
            NGI_WANIPCONNECTION_EVENT_NEW_EXTERNAL_IP_ADDR);

    l_ngi_status = g_ngi_ctx.wanip.subscribe_events(*event_queue_fd, l_events_mask);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wanip.subscribe_events error: %s."
                "Closing the event queue %d.",
                ncm_ngi_status_itos(l_ngi_status), *event_queue_fd));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);

        l_ngi_status = g_ngi_ctx.wanip.close_event_queue(*event_queue_fd);

        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



SYSTEM_STATUS ncm_server_ngi_wanip_term_event_queue(
                        int event_queue_fd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NGI_STATUS    l_ngi_status = NGI_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_term_event_queue");


    /* Initialize the event queue */
    l_ngi_status = g_ngi_ctx.wanip.close_event_queue(event_queue_fd);
    if (NGI_STATUS_OK != l_ngi_status)
    {
        NCM_LOG_ERROR(("NCM NGI - wanip.close_event_queue error: %s.", ncm_ngi_status_itos(l_ngi_status)));
        l_status = ncm_ngi_common_convert_status(l_ngi_status);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


void ncm_server_ngi_wanip_interface_init(
                        ncm_server_interface_status *interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IF_AddressingType_t l_addressingType;

    NCM_LOG_FN_ENTRY("ncm_server_ngi_wanip_interface_init");
    
    interface->wanip        = &g_ncm_ngi_wanip_vt;
    interface->ip           = &g_ncm_ngi_wanip_ip_vt;
    interface->portmapping  = &g_ncm_ngi_wanip_portmapping_vt;

    (void)ncm_server_ngi_wanip_get_hw_address(interface, &(interface->HWAddress));

    /* CQ1556860: If the interface is not active, set it to hidden, such that this interface won't be advertised.*/
    l_status = interface->ip->get_addressing_type(NCM_SESSION_ILLEGAL_HANDLE, interface, &l_addressingType);
    if(NCM_STATUS_OK != l_status)
    {
        NCM_LOG_WARN(("NCM NGI - get_addressing_type failed for interface: %s", interface->Name));
        goto Error;
    }
    else
    {
        if(NCM_ADDRESSING_TYPE_UNCONFIGURED == l_addressingType)
        {
            NCM_COMMON_BITFIELD_SET_BIT(interface->attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_HIDDEN);
        }
    }
    
Error:
    NCM_LOG_FN_EXIT(l_status);

}


