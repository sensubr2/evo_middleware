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

#include <net/if.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#include <nds/xnet.h>

#include <dhcp_api.h>

#include <ncm.h>
#include <ncm_types.h>

#include <ncm_ipc.h>
#include <ncm_network_config.h>
#include <ncm_config_file.h>
#include <ncm_server_util.h>
#include <ncm_server_interface.h>
#include <ncm_server_address.h>
#include <ncm_server_dhcp.h>
#include <ncm_server_event.h>
#include <ncm_server_apply.h>
#include <ncm_server_ip.h>
#include <ncm_server_conf_dhcp_alg.h>
#include <ncm_server_conf_wifi.h>
#include <ncm_server_conf_ip.h>
#include <ncm_server_xnet_interface.h>
#include <ncm_server_xnet_ip.h>
#include <ncm_server_xnet_main.h>
#include <ncm_server_portmapping.h>
#include <ncm_server_wifi.h>
#include <ncm_server_moca.h>
#ifdef MOCA_SUPPORTED
#include <ncm_server_xmoca.h>
#include <ncm_server_conf_moca.h>
#endif
#ifdef WIFI_SUPPORTED
#include <ncm_server_xwifi.h>
#endif
#include <ncm_server_xnet_route.h>

#define K_IPV4_MIN_MTU 64U



/***************************************************************************
 *          Structures
 ***************************************************************************/

/* For ncm_server_interface_status_list_get_nb() */
typedef struct
{
    ncm_server_interface_config_list_t  current_interface_list;
    uint32_t                            nb_interfaces;
    NCM_IF_Type_t                       if_type;
    NCM_IF_AccessMethod_t               access_method_filter;
} if_count_ctx_t;



/***************************************************************************
 *          Static variables
 ***************************************************************************/

static ncm_server_allocator_t s_ncm_server_interface_allocator;


/***************************************************************************
 *          Macros
 ***************************************************************************/

/* For ncm_server_interface_status_list_get_nb() and ncm_server_interface_status_get_by_index() */
#define NCM_SERVER_IS_ACCESS_METHOD_IN_FILTER(accessMethod, accessMethodFilter)     \
        ((NCM_IF_ACCESS_ALL_METHODS == accessMethodFilter)                          \
            || (0U != (accessMethod & accessMethodFilter)))

#define NCM_SERVER_IS_INTERFACE_TYPE_IN_FILTER(ifType, ifTypeFilter)    \
        ((NCM_IF_TYPE_UNDEF == ifTypeFilter)                            \
            || (ifType == ifTypeFilter))



/***************************************************************************
 *          Private functions prototypes
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_interface_update_from_list(
        ncm_server_interface         * current_interface,
        ncm_server_interface         * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx,
        SYSTEM_STATUS(*function)(const ncm_server_interface   * new_interface,
                                 const ncm_server_interface   * current_interface,
                                 ncm_server_interface_status  * interface_status,
                                 const SYSTEMUTIL_CTX_Context * ctx));

static SYSTEM_STATUS ncm_server_interface_dhcp_common_start(
        const ncm_server_interface    * current_interface,
        const ncm_server_interface    * new_interface,
        ncm_server_interface_status   * interface_status,
        const SYSTEMUTIL_CTX_Context  * ctx,
        NCM_DHCPFlags_t                 dhcp_options,
        bool                            is_v6,
        bool                            is_stateless);

static SYSTEM_STATUS ncm_server_interface_dhcp_start(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx);

static SYSTEM_STATUS ncm_server_interface_dhcp6_start(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx);

#if 0
static SYSTEM_STATUS ncm_server_interface_dhcp_wait(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx);
#endif
static SYSTEM_STATUS ncm_server_interface_dhcp_common_release(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx,
        bool                           is_v6);

static SYSTEM_STATUS ncm_server_interface_dhcp_release(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx);

static SYSTEM_STATUS ncm_server_interface_dhcp6_release(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx);

static SYSTEM_STATUS  ncm_server_interface_add_apply_step(
        const ncm_server_interface   * new_interface,
        const ncm_server_interface   * current_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx);

static SYSTEM_STATUS  ncm_server_interface_del_apply_step(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx);

static void ncm_server_interface_systemutil_copy(
        SYSTEMUTIL_DLIST_List_t         src_list,
        SYSTEMUTIL_DLIST_ListNode_t     src_node,
        void                          * context);

static SYSTEM_STATUS ncm_server_interface_get_current_status(
        const NCM_IF_Name_t             interface_name,
        uint32_t                        interface_attributes,
        ncm_server_interface_status  ** interface_status);

static SYSTEM_STATUS ncm_server_interface_get_current_interface_status(
        const NCM_IF_Name_t                 ifName,
        const ncm_server_interface_status * interface_status,
        ncm_server_interface             ** ncm_interface,
        uint32_t                          * state_flags,
        SYSTEMUTIL_CTX_Context              ctx);

static SYSTEM_STATUS ncm_server_interface_status_alloc(
        ncm_server_interface_status ** interface_status);

 /* CQ1328523 Start*/
static SYSTEM_STATUS ncm_server_interface_local_get_nb_addresses(
        NCM_SESSION_Handle_t          sessionHandle,
        ncm_server_interface_status * interface,
        uint32_t                    * ifNumAddresses,
        uint32_t                      ifFilter);

static SYSTEM_STATUS ncm_server_interface_local_get_address(
        NCM_SESSION_Handle_t          sessionHandle,
        ncm_server_interface_status * interface,
        uint32_t                      addrIndex,
        NCM_IF_Address_t            * ifAddress,
        uint32_t                      ifFilter);

static SYSTEM_STATUS ncm_server_interface_local_add_address(
        NCM_SESSION_Handle_t          sessionHandle,
        ncm_server_interface_status * interface,
        const NCM_IF_Address_t      * ifAddress);

static SYSTEM_STATUS ncm_server_interface_local_del_address(
        NCM_SESSION_Handle_t          sessionHandle,
        ncm_server_interface_status * interface,
        const NCM_IF_Address_t      * ifAddress);

static SYSTEM_STATUS ncm_server_interface_local_get_gateway(
        NCM_SESSION_Handle_t          sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_Address_t            * ifGwAddresse,
        uint32_t                      ifFilter);

static SYSTEM_STATUS ncm_server_interface_local_get_dns_addresses(
        NCM_SESSION_Handle_t          sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_Address_t            * ifPrimaryDNSAddresse,
        NCM_IF_Address_t            * ifSecondaryDNSAddresse,
        uint32_t                      ifFilter)	;

static SYSTEM_STATUS ncm_server_interface_local_get_addressing_type(
        NCM_SESSION_Handle_t          sessionHandle,
        ncm_server_interface_status * interface,
        NCM_IF_AddressingType_t     * addressingType);


/***************************************************************************
 *          Global variables
 ***************************************************************************/

/* @brief set of references to functions related to interface in local mode
 */
static const struct ncm_ip_vt g_ncm_interface_local_ip_vt =
{
    ncm_server_interface_local_get_nb_addresses,
    ncm_server_interface_local_get_address,
    ncm_server_interface_local_add_address,
    ncm_server_interface_local_del_address,

    ncm_server_interface_local_get_gateway,
    ncm_server_interface_local_get_dns_addresses,
    ncm_server_interface_local_get_addressing_type
};


/***************************************************************************
 *          Private functions - Virtual table
 ***************************************************************************/


/**
 *  @brief provide the number of addresses of type ifFilter in
 *         interface addesses list.
 *
 *  @param[in]  sessionHanldle  not used, present for genericity considerations
 *  @param[in]  interface       reference to the
 *  @param[out] ifNumAddresses  number of addresses set locally on that interfacze
 *  @param[in]  ifFilter        type of address to select
 *
 *  @see      ncm_server_interface_local_get_nb_addresses()
 *
 *  @retval #NCM_STATUS_OK
 *  @retval #NCM_STATUS_INVALID_PARAMETER  invalid filter value
 *  @retval #NCM_STATUS_FAILURE            failure in process function
 *
 */
static SYSTEM_STATUS ncm_server_interface_local_get_nb_addresses(
		NCM_SESSION_Handle_t          sessionHandle,
		ncm_server_interface_status * interface,
		uint32_t                    * ifNumAddresses,
		uint32_t                      ifFilter)
{
	SYSTEM_STATUS                      l_status    = NCM_STATUS_OK;

	NCM_LOG_FN_ENTRY("ncm_server_interface_local_get_nb_addresses");
	NCM_COMMON_ASSERT(ifNumAddresses != NULL);
	NCM_COMMON_ASSERT(interface != NULL);

	if (!NCM_IS_ADDRESS_FILTER_VALID(ifFilter))
	{
		NCM_LOG_ERROR(("Invalid filter: %#lx", ifFilter));
		l_status = NCM_STATUS_INVALID_PARAMETER;
		goto Error;
	}

     l_status = ncm_server_conf_address_list_filter_count(
            (ncm_server_conf_address_list_t)interface->AddressList,
            ifNumAddresses,
            ifFilter);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Fail to compute Number local addresses of type %d ",ifFilter));
        goto Error;
    }

    NCM_LOG_INFO(("There is %d local addresses of type %d",
            *ifNumAddresses,
            ifFilter));

Error:
	NCM_LOG_FN_EXIT(l_status);
	return l_status;
}


/**
 *  @brief provide the first address in interface addesses list of type
 *         ifFilter. the search will began from the index th element
 *
 *
 *  @param[in]  sessionHanldle not used, present for genericity considerations
 *  @param[in]  interface relevant interface
 *  @param[in]  addrIndex indexing point in Adesslix wher to begin seach
 *  @param[out] ifAddress reference to variable where to put result address
 *  @param[in]  ifFilter type of address to select
 *
 *  @see      ncm_server_interface_local_get_address()
 *
 *  @retval #NCM_STATUS_OK
 *  @retval #NCM_STATUS_INVALID_PARAMETER  invalid parameter value
 *  @retval #NCM_STATUS_NO_EXIST           no element founded
 *
 */
static SYSTEM_STATUS ncm_server_interface_local_get_address(
                        NCM_SESSION_Handle_t          sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t                      addrIndex,
                        NCM_IF_Address_t            * ifAddress,
                        uint32_t                      ifFilter)
{
    SYSTEM_STATUS                      l_status    = NCM_STATUS_OK;
    uint32_t                           l_current_list_size =0U,l_index_i;
    ncm_server_conf_address_t         *l_cur_Address_p = NULL;
    SYSTEMUTIL_DLIST_ListNode_t        l_current_node_p;
    bool                               l_is_found = false;

    NCM_LOG_FN_ENTRY("ncm_server_interface_local_get_address");
    NCM_COMMON_ASSERT(ifAddress != NULL);
    NCM_COMMON_ASSERT(interface != NULL);


    /* Index validity test*/
    l_status = ncm_server_util_list_count(interface->AddressList, &l_current_list_size);
    if (NCM_STATUS_OK != l_status )
    {
        NCM_LOG_ERROR(("Invalid parameter provided to SYSTEMUTIL_DLIST "));
        goto Error;
    }

    if (l_current_list_size < addrIndex)
    {
        NCM_LOG_ERROR(("Invalid addrIndex value: %d when list have only %d elements ",
                addrIndex ,
                l_current_list_size));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* filter validity test*/

    if (!NCM_IS_ADDRESS_FILTER_VALID(ifFilter))
    {
        NCM_LOG_ERROR(("Invalid filter: %#lx", ifFilter));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }



    /* address list exploration*/
    l_current_node_p = SYSTEMUTIL_DLIST_First(interface->AddressList);
    if(NULL == l_current_node_p)
    {
        NCM_LOG_ERROR(("Address list empty"));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }


    /* fist go to the first element where to begin search*/
    for (l_index_i=0;(l_index_i<addrIndex)&&(NCM_STATUS_OK == l_status);l_index_i++)
    {
        l_current_node_p = SYSTEMUTIL_DLIST_Next(interface->AddressList,l_current_node_p);
        if (NULL == l_current_node_p)
        {
            NCM_LOG_ERROR(("Address List have less than %d element(s)",addrIndex ));
            l_status = NCM_STATUS_INVALID_PARAMETER;
            goto Error;
        }
    }

    /* find the fist node of list with a address*/
    for (l_index_i=addrIndex;(NCM_STATUS_OK==l_status)&&(false == l_is_found);l_index_i++)
    {
        l_cur_Address_p = (ncm_server_conf_address_t *)SYSTEMUTIL_DLIST_NodeGet(l_current_node_p);
        NCM_COMMON_ASSERT(NULL != l_cur_Address_p);

        if (true== ncm_server_conf_address_match_filter_both_v4v6(l_cur_Address_p,ifFilter))
        {
            memcpy(ifAddress, &(l_cur_Address_p->address), sizeof(*ifAddress));
            l_is_found = true;
        }
        else
        {
            l_current_node_p = SYSTEMUTIL_DLIST_Next(interface->AddressList,l_current_node_p);
            if(NULL == l_current_node_p)
            {
                NCM_LOG_ERROR(("Address List have less than %d element(s)",addrIndex ));
                l_status = NCM_STATUS_NO_EXIST;
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/**
 *  @brief
 *
 *  @param[in]  sessionHanldle
 *  @param[in]  interface
 *  @param[out] ifAddress
 *
 *  @see      ncm_server_interface_local_add_adress()
 *
 *     Not yet implemented
 */
static SYSTEM_STATUS ncm_server_interface_local_add_address(
			NCM_SESSION_Handle_t          sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t      * ifAddress)
{
    NCM_LOG_ERROR(("ncm_server_interface_local_add_address: NCM_STATUS_NOT_SUPPORTED"));
    return NCM_STATUS_NOT_SUPPORTED;
}

/**
 *  @brief
 *
 *  @param[in] sessionHanldle
 *  @param[in] interface
 *  @param[in] ifNumAddress
 *
 *  @see      ncm_server_interface_local_del_adress()
 *
 *     Not yet implemented
 */
static SYSTEM_STATUS ncm_server_interface_local_del_address(
                        NCM_SESSION_Handle_t          sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_IF_Address_t      * ifAddress)
{
      NCM_LOG_ERROR(("ncm_server_interface_local_del_address: NCM_STATUS_NOT_SUPPORTED"));

      return NCM_STATUS_NOT_SUPPORTED;
}

/**
 *  @brief
 *
 *  @param[in] sessionHanldle
 *  @param[in] interface
 *  @param[out] ifNGWAddresse
 *  @param[in] ifFilter
 *
 *  @see      ncm_server_interface_local_get_gateway()
 *
 *     Not yet implemented
 */
static SYSTEM_STATUS ncm_server_interface_local_get_gateway(
                        NCM_SESSION_Handle_t          sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_Address_t            * ifGwAddresse,
                        uint32_t                      ifFilter)

{

    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_Route_t l_route[NUM_ROUTE];
    int i =0;

    NCM_LOG_FN_ENTRY("ncm_server_interface_local_get_gateway");
    memset(&l_route, 0,NUM_ROUTE* sizeof(NCM_Route_t));

    l_status = ncm_server_xnet_route_get_default_route_ex(&l_route[0]);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the default route from kernel: %#lx",
            l_status));
        goto Error;
    }
    if (NULL != ifGwAddresse)
        {
            for(i =0;i< NUM_ROUTE;i++)
            {
            if (strcmp(l_route[i].interface,interface->Name) == 0) /*currently supporting eth0 only */
              {
                switch (l_route[i].destination.ss_family)
                 {
                   case AF_INET:
                    {
                       if ((NCM_COMMON_BITFIELD_HAS_BIT_SET(l_route[i].flags, NCM_ROUTE_FLAG_GATEWAY)) &&
                       ((ifFilter == NCM_FILTER_IPV4_ENTRIES )||(ifFilter == NCM_FILTER_ALL_ENTRIES)))
                        {
                            memcpy(ifGwAddresse, &(l_route[i].gateway), sizeof( struct sockaddr_storage));
                        }
                        else
                        {
                            memset(ifGwAddresse, 0U, sizeof(*ifGwAddresse));
                            NCM_LOG_ERROR(("Missing gateway in the default route:"));
                            l_status = NCM_STATUS_NO_EXIST;
                        }
                        break;
                    }
                    case AF_INET6:
                    {
                         if ((NCM_COMMON_BITFIELD_HAS_BIT_SET(l_route[i].flags, NCM_ROUTE_FLAG_GATEWAY)) &&
                               ((ifFilter == NCM_FILTER_IPV6_ENTRIES )||(ifFilter == NCM_FILTER_ALL_ENTRIES)))
                        {
                            memcpy(ifGwAddresse, &(l_route[i].gateway), sizeof( struct sockaddr_storage));
                        }
                        else
                        {
                            memset(ifGwAddresse, 0U, sizeof(*ifGwAddresse));
                            NCM_LOG_ERROR(("Missing gateway in the default route:"));
                            l_status = NCM_STATUS_NO_EXIST;
                           
                        }
                        break;
                    }
                 }	
               }
           else 
                {
                NCM_LOG_ERROR(("ncm_server_interface_local_get_gateway: NCM_STATUS_NOT_SUPPORTED currently supporting  eth0 only \n"));
                }
            }
        }
    return l_status;
    Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/**
 *  @brief
 *
 *  @param[in]  sessionHanldle
 *  @param[in]  interface
 *  @param[out] ifPrimaryDNSAddresse
 *  @param[out] ifSecondaryDNSAddresse
 *  @param[in]  ifFilter
 *
 *  @see      ncm_server_interface_local_get_dns_addresses()
 *
 *     Not yet implemented
 */
static SYSTEM_STATUS ncm_server_interface_local_get_dns_addresses(
                        NCM_SESSION_Handle_t          sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_Address_t            * ifPrimaryDNSAddresse,
                        NCM_IF_Address_t            * ifSecondaryDNSAddresse,
                        uint32_t                      ifFilter)
{
    NCM_LOG_ERROR(("ncm_server_interface_local_get_dns_addresses: NCM_STATUS_NOT_SUPPORTED"));
    return NCM_STATUS_NOT_SUPPORTED;
}

/**
 *  @brief
 *
 *  @param[in]  sessionHanldle
 *  @param[in]  interface
 *  @param[out] addressingType
 *
 *  @see      ncm_server_interface_local_get_addressing_type()
 *
 *     Not yet implemented
 */
static SYSTEM_STATUS ncm_server_interface_local_get_addressing_type(
                        NCM_SESSION_Handle_t          sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_AddressingType_t     * addressingType)
{
    NCM_LOG_ERROR(("ncm_server_interface_local_get_addressing_type: NCM_STATUS_NOT_SUPPORTED"));
    return NCM_STATUS_NOT_SUPPORTED;
}

/* CQ1328523 End */


/***************************************************************************
 *          Private functions - Default VT
 ***************************************************************************/

static SYSTEM_STATUS ncm_server_interface_enable_default(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_enable_default");
    NCM_COMMON_ASSERT(interface != NULL);

    /* Nothing to do, enabled by default.*/

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_interface_disable_unsupported(
        ncm_server_interface_status   * interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_NOT_SUPPORTED;

    NCM_LOG_FN_ENTRY("ncm_server_interface_disable_unsupported");
    NCM_COMMON_ASSERT(interface != NULL);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_interface_get_enabled_default(
        const ncm_server_interface_status * interface,
        bool                              * isEnabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_enabled_default");
    NCM_COMMON_ASSERT(interface != NULL);

    /* Enabled by default.*/
    *isEnabled = true;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/***************************************************************************
 *          Global virtual table
 ***************************************************************************/

static const struct ncm_interface_vt s_interface_default_vt = {
        ncm_server_interface_enable_default,
        ncm_server_interface_disable_unsupported,
        ncm_server_interface_get_enabled_default
};


/***************************************************************************
 *          Private functions
 ***************************************************************************/

/*! @brief  Free an interface config and erase the pointer.
 * All attached lists and contexts must have been previously freed.
 */
static void ncm_server_interface_free(
        ncm_server_interface ** interface)
{
    NCM_LOG_FN_ENTRY(("ncm_server_interface_free"));

    ncm_server_free_element(
            &s_ncm_server_interface_allocator,
            interface);

    NCM_LOG_FN_EXIT(*interface);
}


static SYSTEM_STATUS ncm_server_interface_dhcp_common_start(
        const ncm_server_interface    * current_interface,
        const ncm_server_interface    * new_interface,
        ncm_server_interface_status   * interface_status,
        const SYSTEMUTIL_CTX_Context  * ctx,
        NCM_DHCPFlags_t                 dhcp_options,
        bool                            is_v6,
        bool                            is_stateless)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_dhcp_common_start"));
    NCM_COMMON_ASSERT( interface_status != NULL );


    if (interface_status->Carrier)
    {
        l_status = ncm_server_dhcp_start(
                    new_interface->Name,
                    &interface_status->HWAddress,
                    dhcp_options,
                    is_v6,
                    is_stateless);
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_INFO(("The DHCPv%d is started on interface \"%s\".",
                        (is_v6?6:4), new_interface->Name));
        }
        else
        {
            NCM_LOG_ERROR(("Failed to start the DHCPv%d on interface \"%s\": %lx.",
                        (is_v6?6:4), new_interface->Name, l_status));
        }
    }
    else
    {
        l_status = ncm_server_dhcp_start_without_cable(
                    new_interface->Name,
                    &interface_status->HWAddress,
                    dhcp_options,
                    is_v6,
                    is_stateless);
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_INFO(("The DHCPv%d is paused on interface \"%s\" "
                        "as the Ethernet cable is unpplugged.",
                        (is_v6?6:4), new_interface->Name));
        }
        else
        {
            NCM_LOG_ERROR(("Failed to pause the DHCPv%d on interface \"%s\" "
                        "as the Ethernet cable is unpplugged: %lx.",
                        (is_v6?6:4), new_interface->Name, l_status));
        }

        /*
         * As the DHCPv4 has not been started
         * because the Ethernet cable is unplugged.
         * we return NCM_STATUS_EXIST.
         */
        l_status = NCM_STATUS_EXIST;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_interface_dhcp_start(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_dhcp_start"));

    /*
     * Start the new DHCP if the new DHCP has to be started and
     * 1/ the current DHCP is stopped.
     *   or
     * 2/ the new DHCP options are different from the old ones.
     */
    if (new_interface->DHCP_is_used &&
            (!current_interface->DHCP_is_used ||
            (current_interface->DHCPOptions != new_interface->DHCPOptions)))
    {
        l_status = ncm_server_interface_dhcp_common_start(
                current_interface,
                new_interface,
                interface_status,
                ctx,
                new_interface->DHCPOptions,
                false,
                false);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_interface_dhcp6_start(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_dhcp6_start"));

    /*
     * Start the new DHCP if the new DHCP has to be started and
     * 1/ the current DHCP is stopped.
     *   or
     * 2/ the new DHCP options are different from the old ones.
     */
    if (new_interface->DHCP6_is_used &&
            (!current_interface->DHCP6_is_used ||
            (current_interface->DHCP6Options != new_interface->DHCP6Options) ||
            (current_interface->DHCP6_is_stateless != new_interface->DHCP6_is_stateless)))
    {
        l_status = ncm_server_interface_dhcp_common_start(
                current_interface,
                new_interface,
                interface_status,
                ctx,
                new_interface->DHCP6Options,
                true,
                new_interface->DHCP6_is_stateless);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0
static SYSTEM_STATUS ncm_server_interface_dhcp_wait(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY(("ncm_server_interface_dhcp_wait"));

    /*
     * Wait the DHCP if the state has changed or if options are different.
     */
    if ((new_interface->DHCP_is_used == true) &&
        ((current_interface->DHCP_is_used == false) || (new_interface->DHCPOptions != current_interface->DHCPOptions)))
    {
        NCM_COMMON_ASSERT( interface_status != NULL );

        if (interface_status->Carrier)
        {
            l_status = NCM_STATUS_EXIST;
        }
    }
    if ((new_interface->DHCP6_is_used == true) &&
        ((current_interface->DHCP6_is_used == false) || (new_interface->DHCP6Options != current_interface->DHCP6Options)))
    {
        NCM_COMMON_ASSERT( interface_status != NULL );

        if (interface_status->Carrier)
        {
            l_status = NCM_STATUS_EXIST;
        }
    }
    /* Make MISRA happy */
    (void)interface_status;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


static SYSTEM_STATUS ncm_server_interface_dhcp_common_release(
        const ncm_server_interface   * new_interface,
        const ncm_server_interface   * current_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx,
        bool                           is_v6)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
#ifndef DIAG_RELEASE
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
#endif
    bool l_current_interface_DHCP_is_used=false;
    bool l_new_interface_DHCP_is_used=false;
    NCM_DHCPFlags_t l_current_interface_DHCPOptions=0U;
    NCM_DHCPFlags_t l_new_interface_DHCPOptions=0U;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_dhcp_common_release"));


    if(is_v6)
    {
        l_current_interface_DHCP_is_used=current_interface->DHCP6_is_used;
        l_new_interface_DHCP_is_used=new_interface->DHCP6_is_used;
        l_current_interface_DHCPOptions=current_interface->DHCP6Options;
        l_new_interface_DHCPOptions=new_interface->DHCP6Options;
    }
    else
    {
        l_current_interface_DHCP_is_used=current_interface->DHCP_is_used;
        l_new_interface_DHCP_is_used=new_interface->DHCP_is_used;
        l_current_interface_DHCPOptions=current_interface->DHCPOptions;
        l_new_interface_DHCPOptions=new_interface->DHCPOptions;
    }
    /*
     * Stop the current DHCP if the current DHCP is started and
     * 1/ the new DHCP is stopped.
     *   or
     * 2/ the new DHCP options are different from the old ones.
     */
    if ((l_current_interface_DHCP_is_used == true) &&
        ((l_new_interface_DHCP_is_used == false) ||
         (l_current_interface_DHCPOptions != l_new_interface_DHCPOptions)))
    {
        if (interface_status == NULL)
        {
            NCM_LOG_ERROR(("Failed to get the current status "
                        "of the interface \"%s\".",
                        new_interface->Name));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("The DHCP options (%#x) of the current interface \"%s\" will be reset.",
                    l_current_interface_DHCPOptions,
                    current_interface->Name));


            l_status = ncm_server_dhcp_release(current_interface->Name, is_v6);
#ifdef NCM_DEBUG
            if (SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("The DHCP is stopped on interface \"%s\".",
                            current_interface->Name));

            }
            else
            {
                NCM_LOG_INFO(("Failed to stop the DHCP on interface \"%s\": %lx.",
                            current_interface->Name, l_status));
            }
#endif /* NCM_DEBUG */

            NCM_LOG_INFO(("new:%#x, current:%#x, status:%#x, interface name:\"%s\", ctx:%#x", &new_interface->AddressList, NULL, &interface_status->AddressList, new_interface->Name, ctx));
            NCM_LOG_INFO(("new_list:%#x, status_list:%#x", new_interface->AddressList, new_interface->AddressList));
#ifndef DIAG_RELEASE
            l_ret =
#else
            (void)
#endif /* DIAG_RELEASE */
            ncm_server_address_add_apply_step(
                        &new_interface->AddressList,
                        NULL,
                        &interface_status->AddressList,
                        new_interface->Name,
                        ctx);

#ifndef DIAG_RELEASE
            if (!SYSTEM_STATUS_IS_OK(l_ret))
            {
                NCM_LOG_ERROR(("Failed to add NCM's static addresses: %#lx.",
                            l_ret));
            }
#endif /* DIAG_RELEASE */
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_interface_dhcp_release(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY(("ncm_server_interface_dhcp_release"));

    l_status = ncm_server_interface_dhcp_common_release(current_interface,
                                           new_interface,
                                           interface_status,
                                           ctx,
                                           false);
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_interface_dhcp6_release(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY(("ncm_server_interface_dhcp6_release"));

    l_status = ncm_server_interface_dhcp_common_release(current_interface,
                                           new_interface,
                                           interface_status,
                                           ctx,
                                           true);
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS  ncm_server_interface_add_apply_step(
        const ncm_server_interface   * new_interface,
        const ncm_server_interface   * current_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_add_apply_step"));

    /* MTU change */
    if ((new_interface->MTU != 0U) &&
        (new_interface->MTU != current_interface->MTU))
    {
        l_status = ncm_server_xnet_interface_set_mtu(
                interface_status,
                new_interface->MTU);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set MTU %lu on interface \"%s\": %#x.",
                    new_interface->MTU,
                    interface_status->Name,
                    l_status));
#if 1   /* CQ1662232 */
            if (NCM_STATUS_NO_INTERFACE == l_status)
            {
                l_status = NCM_STATUS_OK;
            }
#endif
            goto Error;
        }
    }

    /* Flags change */
    if ((new_interface->Flags != 0U) &&
        (new_interface->Flags != current_interface->Flags))
    {
        l_status = ncm_server_xnet_interface_set_flags(
                interface_status,
                new_interface->Flags);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set flags %#x on interface \"%s\": %#x.",
                    new_interface->Flags,
                    interface_status->Name,
                    l_status));
#if 1   /* CQ1662232 */
            if (NCM_STATUS_NO_INTERFACE == l_status)
            {
                l_status = NCM_STATUS_OK;
            }
#endif
            goto Error;
        }
    }


    /* Address change */
    NCM_LOG_INFO(("new:%#x, current:%#x, status:%#x, interface name:\"%s\", ctx:%#x",
            &new_interface->AddressList, &current_interface->AddressList, &interface_status->AddressList, current_interface->Name, ctx));
    NCM_LOG_INFO(("new_list:%#x, current_list:%#x, status_list:%#x",
            new_interface->AddressList, current_interface->AddressList, interface_status->AddressList));

    l_status = ncm_server_address_add_apply_step(
                    &new_interface->AddressList,
                    &current_interface->AddressList,
                    &interface_status->AddressList,
                    current_interface->Name,
                    ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the address(es) of the interface \"%s\".",
                    new_interface->Name));
#if 1   /* CQ1662232 */
        if (NCM_STATUS_NO_INTERFACE == l_status)
        {
            l_status = NCM_STATUS_OK;
        }
        else
#endif
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

#if 0
    l_status = ncm_server_conf_ip_apply(
            interface_status,
            current_interface,
            new_interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the IP config to the interface \"%s\": %#x.",
            new_interface->Name,
            l_status));
        goto Error;
    }
#endif

    /* Make MISRA happy */
    (void)interface_status;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS  ncm_server_interface_del_apply_step(
        const ncm_server_interface   * current_interface,
        const ncm_server_interface   * new_interface,
        ncm_server_interface_status  * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_del_apply_step"));

    /* MTU change */
    if ((new_interface->MTU != 0U) &&
        (new_interface->MTU != current_interface->MTU))
    {
        l_status = ncm_server_xnet_interface_set_mtu(
                interface_status,
                new_interface->MTU);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set MTU %lu on interface \"%s\": %#x.",
                    new_interface->MTU,
                    interface_status->Name,
                    l_status));
#if 1   /* CQ1662232 */
            if (NCM_STATUS_NO_INTERFACE == l_status)
            {
                l_status = NCM_STATUS_OK;
            }
#endif
            goto Error;
        }
    }

    /* Address change */
    NCM_LOG_INFO(("new:%#x, current:%#x, status:%#x, interface name:\"%s\", ctx:%#x",
            &current_interface->AddressList, &new_interface->AddressList, &interface_status->AddressList, new_interface->Name, ctx));
    NCM_LOG_INFO(("new_list:%#x, current_list:%#x, status_list:%#x",
            current_interface->AddressList, new_interface->AddressList, interface_status->AddressList));

    l_status = ncm_server_address_del_apply_step(
                    &current_interface->AddressList,
                    &new_interface->AddressList,
                    &interface_status->AddressList,
                    new_interface->Name,
                    ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to delete the address(es) of the interface \"%s\".",
                    new_interface->Name));
#if 1   /* CQ1662232 */
        if (NCM_STATUS_NO_INTERFACE == l_status)
        {
            l_status = NCM_STATUS_OK;
        }
        else
#endif
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Flags change */
    if ((new_interface->Flags != 0U) &&
        (new_interface->Flags != current_interface->Flags))
    {
        l_status = ncm_server_xnet_interface_set_flags(
                interface_status,
                new_interface->Flags);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to set flags %#x on interface \"%s\": %#x.",
                    new_interface->Flags,
                    interface_status->Name,
                    l_status));
#if 1   /* CQ1662232 */
            if (NCM_STATUS_NO_INTERFACE == l_status)
            {
                l_status = NCM_STATUS_OK;
            }
#endif
            goto Error;
        }
    }


    /* IP changes. */
    /*if (!SYSTEM_STATUS_IS_OK(l_status)) {
        goto Error;
    }
    l_status = ncm_server_conf_ip_apply(
            interface_status,
            current_interface,
            new_interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to apply the IP config to the interface \"%s\": %#x.",
                new_interface->Name,
                l_status));
        goto Error;
    }*/

    /* Make MISRA happy */
    (void)interface_status;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*!
 * @brief
 *  Copy a interface (structure named ncm_server_interface) list.
 *
 * @param[in] list List of nodes in which the data have to been freed.
 * @param[in] node Node to copy into the destination list named context.
 * @param[in] context Pointer to the destination list.
 *
 */
static void ncm_server_interface_systemutil_copy(
        SYSTEMUTIL_DLIST_List_t src_list,
        SYSTEMUTIL_DLIST_ListNode_t src_node,
        void *context)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_FAILURE;
    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_copy");

    if ((src_list != NULL) &&
        (src_node != NULL) &&
        (context  != NULL))
    {
        struct ncm_server_util_list_copy_context *l_ncm_lcc =
                (struct ncm_server_util_list_copy_context *)context;
        /* Get the stored opended conf */
        ncm_server_interface *l_src_if =
            (ncm_server_interface *)SYSTEMUTIL_DLIST_NodeGet(src_node);

        if (l_src_if != NULL)
        {
            if (SYSTEM_STATUS_IS_OK(l_ncm_lcc->status))
            {
                ncm_server_interface *l_dst_if = NULL;

                NCM_LOG_INFO(("Copying the interface \"%s\"...",
                            l_src_if->Name));

                /* Allocate the new structure Interface */
                l_ret = ncm_server_interface_alloc(&l_dst_if);
                if (!SYSTEM_STATUS_IS_OK(l_ret))
                {
                    NCM_LOG_ERROR(("Failed to allocate the copied interface: %#x.",
                            l_ret));
                    l_ncm_lcc->status = l_ret;
                }
                else
                {
                    /* Copy the whole ncm_server_interface structure */
                    /*memcpy(l_dst_if, l_src_if, sizeof(*l_dst_if));*/
                    l_dst_if->DHCPOptions = l_src_if->DHCPOptions;
                    l_dst_if->DHCP_is_used = l_src_if->DHCP_is_used;
                    l_dst_if->DHCP6Options = l_src_if->DHCP6Options;
                    l_dst_if->DHCP6_is_used = l_src_if->DHCP6_is_used;
                    l_dst_if->Flags = l_src_if->Flags;
                    l_dst_if->MTU = l_src_if->MTU;
                    memcpy(l_dst_if->Name, l_src_if->Name, sizeof(l_dst_if->Name));
                    /* Erase the copied pointers */
                    memset(&(l_dst_if->AddressList), 0, sizeof(l_dst_if->AddressList));
                    l_dst_if->isEnabled = l_src_if->isEnabled;
                    l_dst_if->dhcp_alg_config = NULL;
#ifdef MOCA_SUPPORTED
                    l_dst_if->moca_config = NULL;
#endif

                    l_ret = ncm_server_conf_ip_copy(
                            l_dst_if,
                            l_src_if);
                    if (!SYSTEM_STATUS_IS_OK(l_ret) /*&& (NULL != l_src_if->dhcp_alg_config)*/)
					{
						NCM_LOG_ERROR(("Failed to copy the IP config for the interface \"%s\": %#lx.",
									l_src_if->Name, l_ret));
					}

                    l_ret = ncm_server_conf_address_copy_list_filter(
                            l_src_if->AddressList,
                            &(l_dst_if->AddressList),
                            NCM_FILTER_ALL_ENTRIES,
                            l_ncm_lcc->ctx);
                    if (!SYSTEM_STATUS_IS_OK(l_ret))
                    {
                        NCM_LOG_ERROR(("Failed to copy the address list of the interface \"%s\": %#lx.",
                                    l_src_if->Name, l_ret));
                        NCM_LOG_ERROR(("The interface \"%s\" is not copied.", l_src_if->Name));
                        ncm_server_interface_free_structure(l_dst_if);
                        l_dst_if = NULL;
                        l_ncm_lcc->status = l_ret;
                    }
                    else
                    {
                        NCM_LOG_INFO(("The address list has been copied successfully."));

                        l_ret = ncm_server_conf_dhcp_alg_copy_config(
                                    l_dst_if,
                                    l_src_if);
                        if (!SYSTEM_STATUS_IS_OK(l_ret) /*&& (NULL != l_src_if->dhcp_alg_config)*/)
                        {
                            NCM_LOG_ERROR(("Failed to copy the DHCP ALG config for the interface \"%s\": %#lx.",
                                        l_src_if->Name, l_ret));
                            ncm_server_interface_free_structure(l_dst_if);
                            l_dst_if = NULL;
                            l_ncm_lcc->status = l_ret;
                        }
                        else
                        {
                            l_ret = ncm_server_conf_wifi_copy_config(
                                    l_dst_if,
                                    l_src_if);
                            if (!SYSTEM_STATUS_IS_OK(l_ret) /*&& (NULL != l_src_if->wifi_config)*/)
                            {
                                NCM_LOG_ERROR(("Failed to copy the WIFI config for the interface \"%s\": %#lx.",
                                            l_src_if->Name, l_ret));
                                ncm_server_interface_free_structure(l_dst_if);
                                l_dst_if = NULL;
                                l_ncm_lcc->status = l_ret;
                            }
                            else
                            {
#ifdef MOCA_SUPPORTED
                                l_ret = ncm_server_conf_moca_copy_config(
                                        l_dst_if,
                                        l_src_if);
                                if (!SYSTEM_STATUS_IS_OK(l_ret))
                                {
                                    NCM_LOG_ERROR(("Failed to copy the MoCA config for the interface \"%s\": %#lx.",
                                                l_src_if->Name, l_ret));
                                    ncm_server_interface_free_structure(l_dst_if);
                                    l_dst_if = NULL;
                                    l_ncm_lcc->status = l_ret;
                                }
                                else
                                {
#endif
                                    l_ret = ncm_server_util_create_and_append_to_list(
                                                    l_ncm_lcc->ctx,
                                                    &(l_ncm_lcc->dst_list),
                                                    l_dst_if);
                                    if (!SYSTEM_STATUS_IS_OK(l_ret))
                                    {
                                        NCM_LOG_ERROR(("Failed to append the interface \"%s\" to the list: %#lx.",
                                                    l_src_if->Name, l_ret));
                                        ncm_server_interface_free_structure(l_dst_if);
                                        l_dst_if = NULL;
                                        l_ncm_lcc->status = l_ret;
                                    }
                                    else
                                    {
                                        NCM_LOG_INFO(("The interface \"%s\" has been copied successfully.",
                                                l_src_if->Name));
                                    }
#ifdef MOCA_SUPPORTED
                                }
#endif
                            }
                        }
                    }
                }
            }
            else
            {
                NCM_LOG_ERROR(("The context status is not good (%#lx). So ignore that element.",
                        l_ncm_lcc->status));
            }
        }
    }
    else
    {
#ifndef DIAG_RELEASE
        if (context == NULL)
        {
            NCM_LOG_ERROR(("context == NULL"));
        }
        if (src_list == NULL)
        {
            NCM_LOG_ERROR(("src_list == NULL"));
        }
        if (src_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
        {
            NCM_LOG_ERROR(("src_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE"));
        }
#endif
        l_ret = NCM_STATUS_INVALID_PARAMETER;
    }

    /* To apply MISRA rules */
    (void)src_list;

    NCM_LOG_FN_EXIT(l_ret);
    return;
}


bool ncm_server_conf_interface_has_changed_to_disabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig)
{
    bool l_was_enabled = false;

    /* If old config does not exist, consider it was disabled. */
    l_was_enabled = (NULL == old_ifconfig) ? false : old_ifconfig->isEnabled;

    return (l_was_enabled && !new_ifconfig->isEnabled);
}


bool ncm_server_conf_interface_has_changed_to_enabled(
        ncm_server_interface  * old_ifconfig,
        ncm_server_interface  * new_ifconfig)
{
    bool l_was_enabled = false;

    /* If old config does not exist, consider it was disabled. */
    l_was_enabled = (NULL == old_ifconfig) ? false : old_ifconfig->isEnabled;

    return (!l_was_enabled && new_ifconfig->isEnabled);
}



/*! @brief  Processing function called for the "new" interface config list,
 * which will compare the interface enable config with the "old" list. */
static SYSTEM_STATUS ncm_server_conf_interface_apply_disable_process(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_data,
        void * context)
{
    SYSTEM_STATUS                        l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_t * l_interface_status_list = context;
    ncm_server_interface_config_list_t   l_old_ifconfig_list =  old_list;
    ncm_server_interface               * l_new_ifconfig = new_data;
    ncm_server_interface               * l_old_ifconfig = NULL;
#if 0
    bool                                 l_was_enabled = false;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_apply_disable_process");
    NCM_COMMON_ASSERT(NULL != l_old_ifconfig_list);
    NCM_COMMON_ASSERT(NULL != l_interface_status_list);
    NCM_COMMON_ASSERT(NULL != l_new_ifconfig);
    NCM_COMMON_UNUSED_PARAM(new_list);


#if 0
#if 0   /* Do not exit in error in case remote interface (NGI or UPnP) is not in conf. */
    l_status = ncm_server_conf_interface_get_enabled(
            l_old_ifconfig_list,
            l_new_ifconfig->Name,
            &l_was_enabled);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not get enabled state of interface \"%s\": %#x.",
                l_new_ifconfig->Name,
                l_status));
        goto Error;
    }
#else
    l_old_ifconfig = NCM_Find_interface_by_name(
            l_old_ifconfig_list,
            l_new_ifconfig->Name);
    if (NULL == l_old_ifconfig)
    {
        /* Remote interface (NGI or UPnP) may not be in conf.
         * Just exit silently. */
        goto Error;
    }
    l_was_enabled = l_old_ifconfig->isEnabled;
#endif

    if (l_was_enabled && !l_new_ifconfig->isEnabled)
#else
    l_old_ifconfig = NCM_Find_interface_by_name(
            l_old_ifconfig_list,
            l_new_ifconfig->Name);
    if (ncm_server_conf_interface_has_changed_to_disabled(l_old_ifconfig, l_new_ifconfig))
#endif
    {
        l_status = ncm_server_interface_disable(
                *l_interface_status_list,
                l_new_ifconfig->Name);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not disable interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
#if 0   /* CQ1191401: NGI interface may have disappeared.
         * This can be an issue at shutdown.
         * Just exit silently. */
            goto Error;
#else
            l_status = NCM_STATUS_OK;
#endif
        }
    }

/*Error:*/
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Processing function called for the "new" interface config list,
 * which will compare the interface enable config with the "old" list. */
static SYSTEM_STATUS ncm_server_conf_interface_apply_enable_process(
        SYSTEMUTIL_DLIST_List_t new_list,
        SYSTEMUTIL_DLIST_List_t old_list,
        void * new_data,
        void * context)
{
    SYSTEM_STATUS                        l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_t * l_interface_status_list = context;
    ncm_server_interface_config_list_t   l_old_ifconfig_list =  old_list;
    ncm_server_interface               * l_new_ifconfig = new_data;
    ncm_server_interface               * l_old_ifconfig = NULL;
#if 0
    bool                                 l_was_enabled = false;
#endif

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_apply_enable_process");
    NCM_COMMON_ASSERT(NULL != l_old_ifconfig_list);
    NCM_COMMON_ASSERT(NULL != l_interface_status_list);
    NCM_COMMON_ASSERT(NULL != l_new_ifconfig);
    NCM_COMMON_UNUSED_PARAM(new_list);


#if 0
#if 0   /* Do not exit in error in case remote interface (NGI or UPnP) is not in conf. */
    l_status = ncm_server_conf_interface_get_enabled(
            l_old_ifconfig_list,
            l_new_ifconfig->Name,
            &l_was_enabled);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Could not get enabled state of interface \"%s\": %#x.",
                l_new_ifconfig->Name,
                l_status));
        goto Error;
    }
#else
    l_old_ifconfig = NCM_Find_interface_by_name(
            l_old_ifconfig_list,
            l_new_ifconfig->Name);
    if (NULL == l_old_ifconfig)
    {
        /* Remote interface (NGI or UPnP) may not be in conf.
         * Just exit silently. */
        goto Error;
    }
    l_was_enabled = l_old_ifconfig->isEnabled;
#endif

    if (!l_was_enabled && l_new_ifconfig->isEnabled)
#else
    l_old_ifconfig = NCM_Find_interface_by_name(
            l_old_ifconfig_list,
            l_new_ifconfig->Name);
    if (ncm_server_conf_interface_has_changed_to_enabled(l_old_ifconfig, l_new_ifconfig))
#endif
    {
        l_status = ncm_server_interface_enable(
                *l_interface_status_list,
                l_new_ifconfig->Name);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Could not enable interface \"%s\": %#x.",
                    l_new_ifconfig->Name,
                    l_status));
#if 0   /* CQ1191401: NGI interface may have disappeared.
         * This can be an issue at shutdown.
         * Just exit silently. */
            goto Error;
#else
            l_status = NCM_STATUS_OK;
#endif
        }
    }

/*Error:*/
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*
 * PUBLIC FUNCTION IMPLEMENTATION
 */

void ncm_server_interface_init(
        ncm_server_interface * interface,
        const NCM_IF_Name_t interface_name)
{
    NCM_LOG_FN_ENTRY(("ncm_server_interface_init"));

    memset(interface, 0, sizeof(*interface));
    interface->DHCP_is_used = false;
    interface->DHCP6_is_used = false;
    (void)strncpy(interface->Name,
                  interface_name,
                  sizeof(interface->Name));
    interface->MTU = 1500U;
    interface->Flags = (uint32_t)(NCM_IF_FLAG_BROADCAST|
            NCM_IF_FLAG_RUNNING|
            NCM_IF_FLAG_MULTICAST);
    interface->isEnabled = true;

    interface->AddressList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    interface->dhcp_alg_config = NULL;
    interface->wifi_interface_config = NULL;
    interface->wifi_sta_config = NULL;
    interface->wifi_ap_config = NULL;
#ifdef MOCA_SUPPORTED
    interface->moca_config = NULL;
#endif

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


SYSTEM_STATUS ncm_server_interface_alloc(
        ncm_server_interface ** interface)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_alloc"));

    l_status = ncm_server_alloc_element(
                &s_ncm_server_interface_allocator,
                interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the interface config: %#x.",
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_status_create(
        ncm_server_interface_status  ** interface,
        const NCM_IF_Name_t             ifName,
        NCM_IF_Type_t                   ifType,
        NCM_IF_AccessMethod_t           accessMethod)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_create");
    NCM_COMMON_ASSERT(NULL != interface);

    l_status = ncm_server_interface_status_alloc(&l_interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't allocate the memory for interface \"%s\": %#x.",
                ifName, l_status));
        goto Error;
    }

    /* Init fields. */
    memset(l_interface, 0, sizeof(*l_interface));
    (void)strncpy(l_interface->Name, ifName, sizeof(l_interface->Name));
    l_interface->AddressList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    l_interface->type = ifType;
    l_interface->accessMethod = accessMethod;

    /* Init virtual tables. */
    l_interface->common = &s_interface_default_vt;
    /* Use the IP VT for local interfaces as the default one. */
    l_interface->ip = &g_ncm_interface_local_ip_vt; /* CQ132852 */
    l_interface->portmapping = &g_portmapping_default_vt;
#ifdef MOCA_SUPPORTED
    l_interface->moca = &g_moca_default_vt;
#endif
    l_interface->wifi = &g_ncm_wifi_default_vt;

    *interface = l_interface;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;
    uint32_t            l_intf_size = sizeof(ncm_server_interface);
    uint32_t            l_intf_st_size = sizeof(ncm_server_interface_status);

    NCM_LOG_FN_ENTRY(("ncm_server_interface_allocator_create"));


    NCM_LOG_MEMORY_INFO(("sizeof(ncm_server_interface)=%u.",
                l_intf_size));
    NCM_LOG_MEMORY_INFO(("sizeof(ncm_server_interface_status)=%u.",
                l_intf_st_size));

    /* Use the same allocator for both ncm_server_interface and ncm_server_interface_status
     * as sizes are close.
     */
    if (l_intf_size >= l_intf_st_size)
    {
        l_status = ncm_server_allocator_create(
                &s_ncm_server_interface_allocator,
                memory_pool,
                max_instance,
                sizeof(ncm_server_interface),
                "ncm_server_interface");
    }
    else
    {
        l_status = ncm_server_allocator_create(
                &s_ncm_server_interface_allocator,
                memory_pool,
                max_instance,
                sizeof(ncm_server_interface_status),
                "ncm_server_interface_status");
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_allocator_destroy(void)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_allocator_destroy"));

    l_status = ncm_server_allocator_destroy(
            &s_ncm_server_interface_allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_copy_lists(
        SYSTEMUTIL_CTX_Context            ctx,
        const SYSTEMUTIL_DLIST_List_t     src_list,
        SYSTEMUTIL_DLIST_List_t         * dst_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_bool = true;

    NCM_LOG_FN_ENTRY("ncm_server_interface_copy_lists");

    NCM_COMMON_ASSERT( dst_list != NULL );

    l_status = SYSTEMUTIL_DLIST_IsEmpty(src_list, &l_bool);
    if ((l_bool != true) &&
        SYSTEM_STATUS_IS_OK(l_status))
    {
        struct ncm_server_util_list_copy_context l_ncm_lcc;

        l_ncm_lcc.dst_list = *dst_list;
        l_ncm_lcc.ctx = ctx;
        l_ncm_lcc.data_size = 0U;
        l_ncm_lcc.allocator = s_ncm_server_interface_allocator.allocator;
        l_ncm_lcc.status = NCM_STATUS_OK;
        l_status = SYSTEMUTIL_DLIST_Process(src_list,
                (void *)&l_ncm_lcc,
                ncm_server_interface_systemutil_copy);
        if (SYSTEM_STATUS_IS_OK(l_status))
        {
            if (SYSTEM_STATUS_IS_OK(l_ncm_lcc.status))
            {
                NCM_LOG_INFO(("The interface list has been copied."));
            }
            else
            {
                NCM_LOG_ERROR(("Failed to copy the interface list: %#lx.",
                        l_ncm_lcc.status));
                l_status = l_ncm_lcc.status;
            }
        }
        else
        {
            NCM_LOG_ERROR(("Failed to process the copy the interface list: %#lx.",
                        l_status));
        }
        /* Always update the interface list SYSTEMUTIL handle. */
        *dst_list = l_ncm_lcc.dst_list;
    }
    else
    {
        if (l_status == SYSTEMUTIL_STATUS_NULL_POINTER)
        {
            NCM_LOG_INFO(("The source list is empty so no list to copy."));
            l_status = NCM_STATUS_OK;
        }
        else if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_INFO(("Failed to count the number of the interface in the list: %#lx.",
                        l_status));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_INFO(("The source list is empty so no list to copy."));
            l_status = NCM_STATUS_OK;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

void ncm_server_interface_systemutil_dhcp_start(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context)
{
    SYSTEM_STATUS         l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context *l_ctx = context;
    NCM_IF_AccessMethod_t l_accessMethod;
    ncm_server_interface *l_current_if = NULL;
    ncm_server_interface_status *l_if_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_dhcp_start");

    NCM_COMMON_ASSERT( interface_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE );

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        ncm_server_interface *l_interface =
            SYSTEMUTIL_DLIST_NodeGet(interface_node);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to get the interface from the node."));
            l_ctx->status = NCM_STATUS_FAILURE;
        }
        else
        {
            l_current_if = NCM_Find_interface_by_name(l_ctx->reference_list,
                        l_interface->Name);

            /* If this is a remote interface, exit without error. */
            l_status = ncm_server_interface_get_access_method(
                    l_ctx->status_list,
                    l_interface->Name,
                    &l_accessMethod);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                        l_interface->Name, l_status));
                goto Error;
            }
            if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
            {
                NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                        l_interface->Name));
                goto Error;
            }

            l_if_status = ncm_server_interface_status_list_search_by_name(
                            l_ctx->status_list,
                            l_interface->Name);
            l_status = ncm_server_interface_update_from_list(
                        l_current_if,
                        l_interface,
                        l_if_status,
                        l_ctx->ctx,
                        ncm_server_interface_dhcp_start);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                if (l_status == NCM_STATUS_EXIST)
                {
                    NCM_LOG_WARN(("Don't start the DHCP negotiation because "
                                "the Ethernet cable is not plugged "
                                "on the interface \"%s\".",
                                l_interface->Name));
                }
                else
                {
                    NCM_LOG_ERROR(("Failed to start the DHCP negotiation: %#lx.",
                            l_status));
                }

                if ((l_ctx->status == NCM_STATUS_EXIST) ||
                    SYSTEM_STATUS_IS_OK(l_ctx->status))
                {
                    l_ctx->status = l_status;
                }
            }
            else
            {
                bool l_current_dhcp_is_used = false;
                NCM_DHCPFlags_t l_current_dhcp_options = 0U;

                if (l_current_if != NULL)
                {
                    l_current_dhcp_is_used = l_current_if->DHCP_is_used;
                    l_current_dhcp_options = l_current_if->DHCPOptions;
                }
                /* l_interface cannot be NULL here. */
                if ((l_interface->DHCP_is_used == true) &&
                    ((l_current_dhcp_is_used == false) || (l_current_dhcp_options != l_interface->DHCPOptions)))
                {
                    (*(l_ctx->dhcp_to_wait))++;
                    NCM_LOG_INFO(("Number of DHCP CBs to wait: %d. Interface %s",*(l_ctx->dhcp_to_wait), l_interface->Name));
                }
            }
        }
    }

    /* Make MISRA happy */
    (void)interface_list;

Error:
    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}

void ncm_server_interface_systemutil_dhcp6_start(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context)
{
    SYSTEM_STATUS         l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context *l_ctx = context;
    NCM_IF_AccessMethod_t l_accessMethod;
    ncm_server_interface *l_current_if = NULL;
    ncm_server_interface_status *l_if_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_dhcp6_start");

    NCM_COMMON_ASSERT( interface_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE );

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        ncm_server_interface *l_interface =
            SYSTEMUTIL_DLIST_NodeGet(interface_node);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to get the interface from the node."));
            l_ctx->status = NCM_STATUS_FAILURE;
        }
        else
        {
            l_current_if = NCM_Find_interface_by_name(l_ctx->reference_list,
                        l_interface->Name);

            /* If this is a remote interface, exit without error. */
            l_status = ncm_server_interface_get_access_method(
                    l_ctx->status_list,
                    l_interface->Name,
                    &l_accessMethod);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                        l_interface->Name, l_status));
                goto Error;
            }
            if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
            {
                NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                        l_interface->Name));
                goto Error;
            }

            l_if_status = ncm_server_interface_status_list_search_by_name(
                            l_ctx->status_list,
                            l_interface->Name);
            l_status = ncm_server_interface_update_from_list(
                        l_current_if,
                        l_interface,
                        l_if_status,
                        l_ctx->ctx,
                        ncm_server_interface_dhcp6_start);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                if (l_status == NCM_STATUS_EXIST)
                {
                    NCM_LOG_WARN(("Don't start the DHCP negotiation because "
                                "the Ethernet cable is not plugged "
                                "on the interface \"%s\".",
                                l_interface->Name));
                }
                else
                {
                    NCM_LOG_ERROR(("Failed to start the DHCP negotiation: %#lx.",
                            l_status));
                }

                if ((l_ctx->status == NCM_STATUS_EXIST) ||
                    SYSTEM_STATUS_IS_OK(l_ctx->status))
                {
                    l_ctx->status = l_status;
                }
            }
            else
            {
                bool l_current_dhcp_is_used = false;
                NCM_DHCPFlags_t l_current_dhcp_options = 0U;

                if (l_current_if != NULL)
                {
                    l_current_dhcp_is_used = l_current_if->DHCP6_is_used;
                    l_current_dhcp_options = l_current_if->DHCP6Options;
                }
                /* l_interface cannot be NULL here. */
                if ((l_interface->DHCP6_is_used == true) &&
                    ((l_current_dhcp_is_used == false) || (l_current_dhcp_options != l_interface->DHCP6Options)))
                {
                    (*(l_ctx->dhcp_to_wait))++;
                    NCM_LOG_INFO(("Number of DHCP CBs to wait: %d. Interface %s",*(l_ctx->dhcp_to_wait), l_interface->Name));
                }
            }
        }
    }

    /* Make MISRA happy */
    (void)interface_list;

Error:
    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


void ncm_server_interface_systemutil_dhcp_release(
        SYSTEMUTIL_DLIST_List_t current_interface_list,
        SYSTEMUTIL_DLIST_ListNode_t current_interface_node,
        void *context)
{
    SYSTEM_STATUS         l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context *l_ctx = context;
    ncm_server_interface *l_new_if = NULL;
    ncm_server_interface_status *l_if_status = NULL;
    NCM_IF_AccessMethod_t l_accessMethod;

    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_dhcp_release");

    NCM_COMMON_ASSERT( current_interface_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE );

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        ncm_server_interface *l_current_interface =
            SYSTEMUTIL_DLIST_NodeGet(current_interface_node);
        if (l_current_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to get the interface from the node."));
            l_ctx->status = NCM_STATUS_FAILURE;
        }
        else
        {
            /* If this is a remote interface, exit without error. */
            l_status = ncm_server_interface_get_access_method(
                    l_ctx->status_list,
                    l_current_interface->Name,
                    &l_accessMethod);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                        l_current_interface->Name, l_status));
                goto Error;
            }
            if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
            {
                NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                        l_current_interface->Name));
                goto Error;
            }


            l_new_if = NCM_Find_interface_by_name(l_ctx->reference_list,
                        l_current_interface->Name);

            l_if_status = ncm_server_interface_status_list_search_by_name(
                        l_ctx->status_list,
                        l_current_interface->Name);

            l_ctx->status = ncm_server_interface_update_from_list(
                    l_new_if,
                    l_current_interface,
                    l_if_status,
                    l_ctx->ctx,
                    ncm_server_interface_dhcp_release);
            if (!SYSTEM_STATUS_IS_OK(l_ctx->status))
            {
                NCM_LOG_ERROR(("Failed to release the DHCP lease: %#lx.",
                            l_ctx->status));
            }
        }
    }

    /* Make MISRA happy */
    (void)current_interface_list;

Error:
    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


void ncm_server_interface_systemutil_dhcp6_release(
        SYSTEMUTIL_DLIST_List_t current_interface_list,
        SYSTEMUTIL_DLIST_ListNode_t current_interface_node,
        void *context)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context *l_ctx = context;
    ncm_server_interface *l_new_if = NULL;
    ncm_server_interface_status *l_if_status = NULL;
    NCM_IF_AccessMethod_t l_accessMethod;

    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_dhcp6_release");

    NCM_COMMON_ASSERT( current_interface_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE );

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        ncm_server_interface *l_current_interface =
            SYSTEMUTIL_DLIST_NodeGet(current_interface_node);
        if (l_current_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to get the interface from the node."));
            l_ctx->status = NCM_STATUS_FAILURE;
        }
        else
        {
            /* If this is a remote interface, ignore and exit without error. */
            l_status = ncm_server_interface_get_access_method(
                    l_ctx->status_list,
                    l_current_interface->Name,
                    &l_accessMethod);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                        l_current_interface->Name, l_status));
                goto Error;
            }
            if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
            {
                NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                        l_current_interface->Name));
                goto Error;
            }

            l_new_if = NCM_Find_interface_by_name(l_ctx->reference_list,
                        l_current_interface->Name);

            l_if_status = ncm_server_interface_status_list_search_by_name(
                        l_ctx->status_list,
                        l_current_interface->Name);

            l_ctx->status = ncm_server_interface_update_from_list(
                    l_new_if,
                    l_current_interface,
                    l_if_status,
                    l_ctx->ctx,
                    ncm_server_interface_dhcp6_release);
            if (!SYSTEM_STATUS_IS_OK(l_ctx->status))
            {
                NCM_LOG_ERROR(("Failed to release the DHCP6 lease: %#lx.",
                            l_ctx->status));
            }
        }
    }

    /* Make MISRA happy */
    (void)current_interface_list;

Error:
    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


void ncm_server_interface_systemutil_add_apply_step(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct ncm_server_apply_list_context *l_ctx = context;
    NCM_IF_AccessMethod_t l_accessMethod;
    ncm_server_interface *l_new_if = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_add_apply_step");

    NCM_COMMON_ASSERT( interface_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE );

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        /* The current interface */
       l_new_if = SYSTEMUTIL_DLIST_NodeGet(interface_node);
        if (l_new_if == NULL)
        {
            NCM_LOG_ERROR(("Failed to get the new interface from the node."));
            l_ctx->status = NCM_STATUS_FAILURE;
        }
        else
        {
            /* If this is a remote interface, ignore and exit without error. */
            l_status = ncm_server_interface_get_access_method(
                    l_ctx->status_list,
                    l_new_if->Name,
                    &l_accessMethod);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                        l_new_if->Name, l_status));
                goto Error;
            }
            if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
            {
                NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                        l_new_if->Name));
                goto Error;
            }

            if (SYSTEM_STATUS_IS_OK(l_ctx->status))
            {
                /* The new interface */
                ncm_server_interface *l_current_if = NCM_Find_interface_by_name(
                        l_ctx->reference_list,
                        l_new_if->Name);
                ncm_server_interface_status *l_if_status = ncm_server_interface_status_list_search_by_name(
                        l_ctx->status_list,
                        l_new_if->Name);

                l_ctx->status = ncm_server_interface_update_from_list(
                                l_new_if,
                                l_current_if,
                                l_if_status,
                                l_ctx->ctx,
                                ncm_server_interface_add_apply_step);
                if (!SYSTEM_STATUS_IS_OK(l_ctx->status))
                {
                    NCM_LOG_ERROR(("Failed to set the interface \"%s\".",
                                l_current_if->Name));
                }
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


static SYSTEM_STATUS ncm_server_interface_update_from_list(
        ncm_server_interface * current_interface,
        ncm_server_interface * template_interface,
        ncm_server_interface_status * interface_status,
        const SYSTEMUTIL_CTX_Context * ctx,
        SYSTEM_STATUS(*function)(const ncm_server_interface   * new_interface,
                                 const ncm_server_interface   * current_interface,
                                 ncm_server_interface_status  * interface_status,
                                 const SYSTEMUTIL_CTX_Context * ctx))
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_free_template_if = false;
    bool l_free_current_if = false;

    NCM_LOG_FN_ENTRY("ncm_server_interface_update_from_list");

    /* current_interface and template_interface cannot be null at the same time */
    if (current_interface == NULL)
    {
        l_status = ncm_server_interface_alloc(&current_interface);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to allocate the CURRENT interface: %#x.",
                    l_status));
        }
        else
        {
            l_free_current_if = true;
            ncm_server_interface_init(
                    current_interface,
                    template_interface->Name);
        }
    }
    if (template_interface == NULL)
    {
        l_status = ncm_server_interface_alloc(&template_interface);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to allocate the pseudo CURRENT interface: %#x.",
                    l_status));
        }
        else
        {
            l_free_template_if = true;
            ncm_server_interface_init(
                    template_interface,
                    current_interface->Name);
        }
    }
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = function(
                    current_interface,
                    template_interface,
                    interface_status,
                    ctx);
#ifdef NCM_DEBUG
        if ((!SYSTEM_STATUS_IS_OK(l_status)) &&
            (l_status != NCM_STATUS_EXIST))
        {
            NCM_LOG_ERROR(("Failed to update the interface changed."));
        }
#endif /* NCM_DEBUG */
    }
    if (l_free_template_if)
    {
        ncm_server_interface_free(&template_interface);
    }
    if (l_free_current_if)
    {
        ncm_server_interface_free(&current_interface);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


void ncm_server_interface_systemutil_del_apply_step(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context)
{
    struct ncm_server_apply_list_context *l_ctx = context;
    NCM_IF_AccessMethod_t l_accessMethod;
    ncm_server_interface *l_current_if = NULL;
    SYSTEM_STATUS         l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_del_apply_step");

    NCM_COMMON_ASSERT( interface_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE );

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        /* The current interface */
        l_current_if = SYSTEMUTIL_DLIST_NodeGet(interface_node);
        if (l_current_if == NULL)
        {
            NCM_LOG_ERROR(("Failed to get the current interface from the node."));
            l_ctx->status = NCM_STATUS_FAILURE;
        }
        else
        {
            /* If this is a remote interface, exit without error. */
            l_status = ncm_server_interface_get_access_method(
                    l_ctx->status_list,
                    l_current_if->Name,
                    &l_accessMethod);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_INFO(("Failed to get the access method of interface \"%s\": %#x.",
                            l_current_if->Name, l_status));
                goto Error;
            }
            if (NCM_INTERFACE_ACCESS_METHOD_IS_REMOTE(l_accessMethod))
            {
                NCM_LOG_INFO(("Interface \"%s\" is remotely managed.",
                            l_current_if->Name));
                goto Error;
            }

            if (SYSTEM_STATUS_IS_OK(l_ctx->status))
            {
                /* The new interface */
                ncm_server_interface *l_new_if = NCM_Find_interface_by_name(
                        l_ctx->reference_list,
                        l_current_if->Name);
                ncm_server_interface_status *l_if_status = ncm_server_interface_status_list_search_by_name(
                        l_ctx->status_list,
                        l_current_if->Name);

                l_ctx->status = ncm_server_interface_update_from_list(
                                l_current_if,
                                l_new_if,
                                l_if_status,
                                l_ctx->ctx,
                                ncm_server_interface_del_apply_step);
                if (!SYSTEM_STATUS_IS_OK(l_ctx->status))
                {
                    NCM_LOG_ERROR(("Failed to reset the interface \"%s\".",
                                l_current_if->Name));
                }
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


SYSTEM_STATUS ncm_server_conf_interface_apply_disable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_apply_disable");

    /* Process the new interface config list to apply any disable config. */
    l_status = ncm_server_util_compare_lists(
            new_interface_config_list,
            old_interface_config_list,
            ncm_server_conf_interface_apply_disable_process,
            (void *)&interface_status_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the new interface disable config list: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_apply_enable(
        ncm_server_interface_status_list_t interface_status_list,
        ncm_server_interface_config_list_t old_interface_config_list,
        ncm_server_interface_config_list_t new_interface_config_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_FAILURE;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_apply_enable");

    /* Process the new interface config list to apply any disable config. */
    l_status = ncm_server_util_compare_lists(
            new_interface_config_list,
            old_interface_config_list,
            ncm_server_conf_interface_apply_enable_process,
            (void *)&interface_status_list);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to process the new interface enable config list: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_interface_get_current_status(
        const NCM_IF_Name_t             interface_name,
        uint32_t                        interface_attributes,
        ncm_server_interface_status  ** interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status *l_interface_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_current_status");
    NCM_COMMON_ASSERT( interface_status != NULL );

    l_interface_status = *interface_status;

    /*
     * Allocate the interface status structure
     * before adding it in the template list
     */
    if (l_interface_status == NULL)
    {
        l_status = ncm_server_xnet_interface_create(
                &l_interface_status,
                interface_name,
                interface_attributes);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to create the current status of interface \"%s\": %#x.",
                    interface_name,
                    l_status));
            goto Error;
        }

#if 1 /* This should be done elsewhere. */
        if (NCM_IF_ACCESS_METHOD_LOCAL == l_interface_status->accessMethod)
        {
            /*
             * We can just rely on the configuration file
             * as the interface creation should occur only at init step of NCM 
             */
            if (NCM_SERVER_INTERFACE_STATUS_IS_DEFAULT_LAN(l_interface_status))
            {
                if (l_interface_status->Carrier)
                {
                    (void)ncm_server_event_global_status_notify_linklayer_up();
                }
                else
                {
                    (void)ncm_server_event_global_status_notify_linklayer_down();
                }
            }
        }
#endif
    }

    *interface_status = l_interface_status;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_address_add_in_conf(
        NCM_IF_Address_t *address,
        SYSTEMUTIL_CTX_Context      ctx,
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_address_add_in_conf");

    if (strlen(interface_name) == 0U)
    {
        NCM_LOG_ERROR(("The interface name(%s) is wrong.",
                    interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                        interface_list,
                        interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            l_status = ncm_server_address_add(
                            &(l_interface->AddressList),
                            ctx,
                            address);
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_interface_address_del_in_conf(
        NCM_IF_Address_t *address,
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_address_del_in_conf");

    if (strlen(interface_name) == 0U)
    {
        NCM_LOG_ERROR(("The interface name(%s) is wrong.",
                    interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                        interface_list,
                        interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            l_status = ncm_server_address_del(
                            &(l_interface->AddressList),
                            address);
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_address_get_in_conf(
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        uint32_t                addrIndex,
        NCM_IF_Address_t      * ifAddress,
        uint32_t                addrFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_address_get_in_conf");
    NCM_COMMON_ASSERT( ifAddress != NULL );

    l_interface = NCM_Find_interface_by_name(interfaces_list, ifName);
    if (NULL==l_interface)
    {
        NCM_LOG_ERROR(("No such interface named \"%s\".", ifName));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }


    l_status = ncm_server_address_list_get_index(
            l_interface->AddressList,
            addrIndex,
            ifAddress,
            addrFilter);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Failed to get the address at index %d on interface \"%s\": %#lx",
                addrIndex, ifName, l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0 /* NCM_DEAD_CODE */
SYSTEM_STATUS ncm_server_interface_get_address(
        ncm_server_net_conf_session_t ** session,
        uint32_t add_index,
        NCM_IF_Address_t * address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_address");

    NCM_COMMON_ASSERT(address != NULL);
    NCM_COMMON_ASSERT(session != NULL);

    if ((*session == NULL) ||
        ((*session)->type != (uint32_t)IF_GET_ADDRESS))
    {
        NCM_LOG_ERROR(("Invalid session. Maybe an order message."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        ncm_server_conf_address_t * l_addr_conf = NULL;
        SYSTEMUTIL_DLIST_List_t l_list =
            (*session)->data.list;

        if (add_index > (*session)->max_number)
        {
            NCM_LOG_ERROR(("Invalid address index %lu.", add_index));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
        else if (add_index == ((*session)->max_number - 1U))
        {
            SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_Last(l_list);

            l_addr_conf = SYSTEMUTIL_DLIST_NodeGet(l_node);
            if(l_addr_conf == NULL)
            {
                NCM_LOG_ERROR(("The data of the address node is empty!"));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                memcpy(address,
                        &(l_addr_conf->address),
                        sizeof(*address));
            }
            ncm_server_net_conf_free_get_set_session(*session);
            *session = NULL;
        }

        else
        {
            SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_First(l_list);
            uint32_t l_i = 0U;

            for(l_i = 0U; l_i < add_index; l_i++)
            {
                l_node = SYSTEMUTIL_DLIST_Next(l_list, l_node);
            }

            l_addr_conf = SYSTEMUTIL_DLIST_NodeGet(l_node);
            if(l_addr_conf == NULL)
            {
                NCM_LOG_ERROR(("The data of the address node is empty!"));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                memcpy(address,
                        &(l_addr_conf->address),
                        sizeof(*address));
            }
        }
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        if (*session != NULL)
        {
            ncm_server_net_conf_free_get_set_session(*session);
            *session = NULL;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_interface_make_get_address_session(
        ncm_server_net_conf_session_t ** session,
        const ncm_server_interface *interface,
        uint32_t filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_make_get_address_session");

    NCM_COMMON_ASSERT(session != NULL);

    /* SMA: TODO: Filter are not yet requested (No IPv6 on project) */

    if (*session != NULL)
    {
        /* Whatever the previous Set/Get session are,
         * the order of message is wrong so that we need
         * to free the previous one to get a new one.
         */
        ncm_server_net_conf_free_get_set_session(*session);
        *session = NULL;
    }
    *session = NCM_SERVER_ALLOC(sizeof(*(*session)));
    if (*session == NULL)
    {
        NCM_LOG_ERROR(("Failed to alloc memory for keeping "
                       "addresses list to get."));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        memset(*session,
                0,
                sizeof(*(*session)));
        (*session)->type = (uint32_t)IF_GET_ADDRESS;
        (*session)->data.list = interface->AddressList;
        if (interface->AddressList !=
                SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
        {
            l_status = SYSTEMUTIL_DLIST_Count(interface->AddressList,
                    (SYSTEMUTIL_DLIST_Count_t *)
                    &((*session)->max_number));
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to get number of addresses in list."));
                ncm_server_net_conf_free_get_set_session(*session);
                *session = NULL;
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                l_status = NCM_STATUS_OK;
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_nb_addresses(
        SYSTEMUTIL_DLIST_List_t interface_list,
        ncm_server_net_conf_session_t ** session,
        uint32_t filter,
        const NCM_IF_Name_t interface_name,
        uint32_t * nb_addressses)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_nb_addresses");

    NCM_COMMON_ASSERT(nb_addressses != NULL);
    NCM_COMMON_ASSERT(session != NULL);

    if (!NCM_IS_ADDRESS_FILTER_VALID(filter))
    {
        NCM_LOG_ERROR(("Invalid filter: %#lx", filter));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ncm_server_interface *l_interface = NULL;
        *nb_addressses = 0U;

        l_interface = NCM_Find_interface_by_name(
                interface_list,
                interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));

            l_status = ncm_server_interface_make_get_address_session(
                    session,
                    l_interface,
                    filter);
            if (SYSTEM_STATUS_IS_OK(l_status) &&
                    (session != NULL))
            {
                (*nb_addressses) = (*session)->max_number;
            }
            else
            {
                NCM_LOG_ERROR(("Failed to make the addresses list."));
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif /* NCM_DEAD_CODE */

SYSTEM_STATUS ncm_server_interface_MTU_set_in_conf(
        NCM_IF_MTU_t MTU,
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_MTU_set_in_conf");

    if ((strlen(interface_name) == 0U) ||
        (interface_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        NCM_LOG_ERROR(("Interface list (%#lx) is NULL or interface_name(%s) is wrong.",
                    interface_list, interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if (MTU < K_IPV4_MIN_MTU)
        {
            NCM_LOG_ERROR(("MTU(%lu) is low (< %lu).", MTU, K_IPV4_MIN_MTU));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
        else
        {
            l_interface = NCM_Find_interface_by_name(
                    interface_list,
                    interface_name);
            if (l_interface == NULL)
            {
                NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                            interface_name));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else
            {
                NCM_LOG_INFO(("Found interface \"%s\".",
                            l_interface->Name));
                l_interface->MTU = MTU;
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_MTU_get_in_conf(
        NCM_IF_MTU_t  * MTU,
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_MTU_get_in_conf");

    if ((strlen(interface_name) == 0U) ||
        (interface_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) ||
        (MTU == NULL))
    {
        NCM_LOG_ERROR(("Either the interface list (%#lx) or the MTU (%#lx) are NULL "
                    "or interface_name(%s) is wrong.",
                    interface_list, MTU, interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                interface_list,
                interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            *MTU = l_interface->MTU;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_set_flags(
        ncm_server_interface_config_list_t *interface_config_list,
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_IF_Flags_t                      flags,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface_config = NULL;
    NCM_IF_Flags_t l_temp_flags = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_set_flags");
    NCM_COMMON_ASSERT( NULL != interface_config_list );

    NCM_CHECK_INTERFACE_NAME_GOTO_ERROR(interface_name);


    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append_if_in_status(
            interface_config_list,
            interface_status_list,
            interface_name,
            &l_interface_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                interface_name,
                l_status));
        goto Error;
    }

    if ((flags & (~(uint32_t)(NCM_IF_FLAG_UP|NCM_IF_FLAG_BROADCAST|
                       NCM_IF_FLAG_DEBUG|NCM_IF_FLAG_LOOPBACK|
                       NCM_IF_FLAG_POINTOPOINT|NCM_IF_FLAG_RUNNING|
                       NCM_IF_FLAG_NOARP|NCM_IF_FLAG_PROMISC|
                       NCM_IF_FLAG_ALLMULTI|NCM_IF_FLAG_MULTICAST))) != 0U)
    {
        NCM_LOG_ERROR(("Invalid flags %#x.", flags));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    l_temp_flags = l_interface_config->Flags;
    l_temp_flags &= (NCM_IF_Flags_t)~((NCM_IF_Flags_t)(NCM_IF_FLAG_UP|NCM_IF_FLAG_DEBUG|NCM_IF_FLAG_PROMISC));
    l_temp_flags |= (NCM_IF_Flags_t)(flags & ((NCM_IF_Flags_t)(NCM_IF_FLAG_UP|NCM_IF_FLAG_DEBUG|NCM_IF_FLAG_PROMISC)));
    l_interface_config->Flags = l_temp_flags;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_get_flags(
        ncm_server_interface_config_list_t  interface_config_list,
        const NCM_IF_Name_t                 interface_name,
        NCM_IF_Flags_t                    * flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_get_flagsf");

    if ((strlen(interface_name) == 0U) ||
        (interface_config_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) ||
        (flags == NULL))
    {
        NCM_LOG_ERROR(("Either the interface list (%#lx) or "
                    "the flags (%#lx) are NULL "
                    "or interface_name(%s) is wrong.",
                    interface_config_list, flags, interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                interface_config_list,
                interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            *flags = l_interface->Flags;
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_hw_address(
        NCM_IF_HWAddress_t      * hw_address,
        SYSTEMUTIL_DLIST_List_t interface_status_list,
        const NCM_IF_Name_t           interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_hw_address");

    if ((strlen(interface_name) == 0U) ||
        (hw_address == NULL))
    {
        NCM_LOG_ERROR(("Either the interface_name (%s) or the hw_address (%#x) is wrong.",
                    interface_name, hw_address));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        ncm_server_interface_status *l_if_status = NULL;
        l_if_status = ncm_server_interface_status_list_search_by_name(
                    interface_status_list,
                    interface_name);
        if (l_if_status == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the hardware address of the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found the hardware address of the interface \"%s\".",
                        l_if_status->Name));
            memcpy(hw_address,
                    &(l_if_status->HWAddress),
                    sizeof(*hw_address));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0 /* UNUSED */
SYSTEM_STATUS ncm_server_interface_media_get_in_conf(
        NCM_IF_TransportPhysicalSettings_t * media_status,
        bool * carrier,
        SYSTEMUTIL_DLIST_List_t interface_status_list,
        const NCM_IF_Name_t interface_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status *l_if_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_media_get_in_conf");

    if ((strlen(interface_name) == 0U) ||
        (interface_status_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) ||
        (media_status == NULL))
    {
        NCM_LOG_ERROR(("Either the interface status list(%#lx) or "
                    "the Transport Physical settings(%#lx) are NULL "
                    "or interface_name(%s) is wrong.",
                    interface_status_list, media_status, interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    l_if_status = ncm_server_interface_status_list_search_by_name(
                interface_status_list,
                interface_name);
    if (l_if_status == NULL)
    {
        NCM_LOG_ERROR(("Failed to find the physical media status of interface \"%s\".",
                    interface_name));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    memcpy(media_status,
            &(l_if_status->MediaStatus),
            sizeof(*media_status));
    *carrier = l_if_status->Carrier;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_interface_stats_get_in_conf(
        NCM_IF_Stats_t          * stats,
        const NCM_IF_Name_t     interface_name,
        SYSTEMUTIL_DLIST_List_t interface_list,
        NCM_Configuration_t     conf_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_stats_get_in_conf");

    if ((strlen(interface_name) == 0U) ||
        (interface_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE) ||
        (stats == NULL))
    {
        NCM_LOG_ERROR(("Either the interface list (%#lx) or the stats (%#lx) are NULL "
                    "or interface_name(%s) is wrong.",
                    interface_list, stats, interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                interface_list,
                interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            if (conf_name == NCM_CONFIG_CURRENT)
            {
                NCM_LOG_INFO(("As the given conf is %s, directly call NETWORK_HELPER to retrieve the stats.", NCM_COMMON_TRANSLATE_CONF_TO_STRING(conf_name)));
                /* On Current conf, directly call the kernel */
                if (xnet_if_get_statistics(interface_name,
                            (XNetIfStatistics *)stats) != 0)
                {
#ifndef DIAG_RELEASE
                    int ll_errno = errno;
                    char *l_err_msg = NULL;
                    l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                    if (l_err_msg == NULL)
                    {
                        NCM_LOG_ERROR(("Failed to get the statistics "
                                    "of the interface \"%s\": %#x.",
                                    interface_name, ll_errno));
                        NCM_LOG_ERROR(("Failed to allocate the error message string."));
                    }
                    else
                    {
                        memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                        (void)strerror_r(ll_errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                        NCM_LOG_ERROR(("Failed to get the statistics "
                                    "of the interface \"%s\": %s (%#x).",
                                    interface_name, l_err_msg, ll_errno));
                        NCM_SERVER_FREE(l_err_msg);
                    }
#endif /* DIAG_RELEASE */
                    l_status = NCM_STATUS_FAILURE;
                }
            }
            else
            {
                NCM_LOG_INFO(("The conf is not CURRENT (but %s) so the stats are empty.", NCM_COMMON_TRANSLATE_CONF_TO_STRING(conf_name)));
                /* On other conf, no statistic is revelant. */
                memset(stats, 0, sizeof(*stats));
            }
            NCM_LOG_INFO(("The returned statistics of the interface \"%s\" are:", interface_name));
            NCM_LOG_INFO(("Number of bytes transmitted: %u.", stats->tx.bytes));
            NCM_LOG_INFO(("Number of packets sent: %u.", stats->tx.packetsSent));
            NCM_LOG_INFO(("Number of erroneous transmissions: %u.", stats->tx.packetErrors));
            NCM_LOG_INFO(("Number of packets dropped due to the transmission queue being full: %u.", stats->tx.packetsDropped));
            NCM_LOG_INFO(("Number of collisions on transmission: %u.", stats->tx.collisions));
            NCM_LOG_INFO(("Number of bytes received: %u.", stats->rx.bytes));
            NCM_LOG_INFO(("Number of packets received: %u.", stats->rx.packetsReceived));
            NCM_LOG_INFO(("Number of erroneous receptions: %u.", stats->rx.packetErrors));
            NCM_LOG_INFO(("Number of packets dropped due to the receive queue being full: %u.", stats->rx.packetsDropped));
            NCM_LOG_INFO(("Number of multicast packets received: %u.", stats->rx.multicast));
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_interface_stats_reset_in_conf(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t     interface_name,
        NCM_Configuration_t     conf_name)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_stats_reset_in_conf");

    if ((strlen(interface_name) == 0U) ||
        (interface_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        NCM_LOG_ERROR(("Either the interface list (%#lx) "
                    "or interface_name(%s) is wrong.",
                    interface_list, interface_name));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                interface_list,
                interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            if (conf_name == NCM_CONFIG_CURRENT)
            {
                /* On Current conf, directly call the kernel */
                if (xnet_if_reset_statistics(interface_name) != 0)
                {
#ifndef DIAG_RELEASE
                    int ll_errno = errno;
                    char *l_err_msg = NULL;
                    l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
                    if (l_err_msg == NULL)
                    {
                        NCM_LOG_ERROR(("Failed to reset the statistics "
                                    "of the interface \"%s\": %#x.",
                                    interface_name, ll_errno));
                        NCM_LOG_ERROR(("Failed to allocate the error message string."));
                    }
                    else
                    {
                        memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                        (void)strerror_r(ll_errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                        NCM_LOG_ERROR(("Failed to reset the statistics "
                                    "of the interface \"%s\": %s (%#x).",
                                    interface_name, l_err_msg, ll_errno));
                        NCM_SERVER_FREE(l_err_msg);
                    }
#endif /* DIAG_RELEASE */
                    l_status = NCM_STATUS_FAILURE;
                }
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_negotiate_lease(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name,
        uint32_t * conf_state_flags,
        NCM_DHCPFlags_t dhcp_options)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface    *l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_negotiate_lease");

    l_status = ncm_server_dhcp_is_registered();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("DHCP is not registered."));
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                            interface_list,
                            interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            if (l_interface->DHCP_is_used == true)
            {
                if (l_interface->DHCPOptions != dhcp_options)
                {
                    NCM_LOG_ERROR(("DHCP is already defined but the options are different."));
                    l_status = NCM_STATUS_ALREADY_DEFINED;
                }
                else
                {
                    NCM_LOG_ERROR(("DHCP is already defined with the same option."));
                    l_status = NCM_STATUS_EXIST;
                }
            }
            else
            {
                if (((dhcp_options & NCM_DHCP_GATEWAY)
                            == NCM_DHCP_GATEWAY) &&
                    (((*conf_state_flags) & NCM_SERVER_DEFAULT_ROUTE_MASK)
                            != NCM_SERVER_DEFAULT_ROUTE_DHCP) &&
                    (((*conf_state_flags) & NCM_SERVER_DEFAULT_ROUTE_MASK)
                            != 0U))
                {
                    NCM_LOG_ERROR(("Default route is already defined. *conf_state_flags = %#x, dhcp_options = %#x ",
                            *conf_state_flags, dhcp_options));
                    l_status = NCM_STATUS_ALREADY_DEFINED;
                }
                else
                {
                    NCM_LOG_INFO(("The DHCP will be started with the options %#x. *conf_state_flags = %#x", dhcp_options, *conf_state_flags));
                    l_interface->DHCPOptions = dhcp_options;
                    l_interface->DHCP_is_used = true;
                    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_options, NCM_DHCP_DNS))
                    {
                        NCM_COMMON_BITFIELD_SET_BIT((*conf_state_flags), NCM_SERVER_DNS_DHCP);
                    }
                    /*
                     * if ((dhcp_options & NCM_DHCP_GATEWAY)
                     *         == NCM_DHCP_GATEWAY)
                     */
                    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_options, NCM_DHCP_GATEWAY))
                    {
                        NCM_COMMON_BITFIELD_SET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_DHCP);
                    }
                    NCM_LOG_INFO(("*conf_state_flags = %#x, dhcp_options = %u", *conf_state_flags, dhcp_options));
                    NCM_COMMON_BITFIELD_SET_BIT(l_interface->Flags, NCM_IF_FLAG_UP);
                    NCM_LOG_INFO(("Force the inteface \"%s\" UP: %#x.", l_interface->Name, l_interface->Flags));
                }
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_negotiate_lease_v6(
        ncm_server_interface_config_list_t  interface_list,
        const NCM_IF_Name_t                 interface_name,
        uint32_t                          * conf_state_flags,
        NCM_DHCPFlags_t                     dhcp_options,
        bool                                is_stateless)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface    * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_negotiate_lease_v6");

    l_status = ncm_server_dhcp_is_registered();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("DHCPv6 is not registered."));
        goto Error;
    }

    if (!ncm_server_xnet_is_v6_supported())
    {
        NCM_LOG_ERROR(("Interface does not support IPv6 functionalities."));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface,
            interface_list, interface_name);

    if (l_interface->DHCP6_is_used == true)
    {
        if (l_interface->DHCP6Options != dhcp_options)
        {
            NCM_LOG_ERROR(("DHCPv6 is already defined but the options are different."));
            l_status = NCM_STATUS_ALREADY_DEFINED;
        }
        else
        {
            NCM_LOG_ERROR(("DHCPv6 is already defined with the same option."));
            l_status = NCM_STATUS_EXIST;
        }
        goto Error;
    }

    /* Update the conf state flags, according to requested options. */
    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_options, NCM_DHCP_GATEWAY))
    {
        /* Check default route v6 is not already set in conf. */
        /*if ((((*conf_state_flags) & NCM_SERVER_DEFAULT_ROUTE_MASK_V6)
                    != NCM_SERVER_DEFAULT_ROUTE_DHCP_V6) &&
            NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_MASK_V6))*/
        if (!NCM_COMMON_BITFIELD_HAS_BIT_SET((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_DHCP_V6) &&
            NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_MASK_V6))
        {
            NCM_LOG_ERROR(("Default route is already defined. *conf_state_flags = %#x, dhcp_options = %u ",
                    *conf_state_flags, dhcp_options));
            l_status = NCM_STATUS_ALREADY_DEFINED;
            goto Error;
        }

        NCM_COMMON_BITFIELD_SET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_DHCP_V6);
    }

    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(dhcp_options, NCM_DHCP_DNS))
    {
#if 0   /* Now, DNS can be obtained through several ways. So do not check it. */
        if ((((*conf_state_flags) & NCM_SERVER_DNS_MASK)
                    != NCM_SERVER_DNS_DHCP) &&
            NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET((*conf_state_flags), NCM_SERVER_DNS_MASK))
        {
            NCM_LOG_ERROR(("DNS servers are already defined. *conf_state_flags = %x, dhcp_options = %u",
                    *conf_state_flags, dhcp_options));
            l_status = NCM_STATUS_ALREADY_DEFINED;
            goto Error;
        }
#endif
        NCM_COMMON_BITFIELD_SET_BIT((*conf_state_flags), NCM_SERVER_DNS_DHCP);
    }

    NCM_LOG_INFO(("*conf_state_flags = %#x, dhcp_options = %u", *conf_state_flags, dhcp_options));


    l_interface->DHCP6Options = dhcp_options;
    l_interface->DHCP6_is_used = true;
    l_interface->DHCP6_is_stateless = is_stateless;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_release(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name,
        uint32_t * conf_state_flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_release");

    l_status = ncm_server_dhcp_is_registered();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("DHCP is not registered."));
    }
    else
    {
        l_interface = NCM_Find_interface_by_name(
                        interface_list,
                        interface_name);
        if (l_interface == NULL)
        {
            NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_NO_INTERFACE;
        }
        else
        {
            NCM_LOG_INFO(("Found interface \"%s\".",
                        l_interface->Name));
            if (l_interface->DHCP_is_used == false)
            {
                NCM_LOG_ERROR(("DHCP is already stopped."));
                l_status = NCM_STATUS_NO_EXIST;
            }
            else
            {
                if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_interface->DHCPOptions, NCM_DHCP_GATEWAY))
                {
                    NCM_COMMON_BITFIELD_UNSET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_DHCP);
                }
                if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_interface->DHCPOptions, NCM_DHCP_DNS))
                {
                    NCM_COMMON_BITFIELD_UNSET_BIT((*conf_state_flags), NCM_SERVER_DNS_DHCP);
                }

                l_interface->DHCPOptions = 0U;
                l_interface->DHCP_is_used = false;
                NCM_LOG_INFO(("The DHCP will be stopped. *conf_state_flags = %#x", *conf_state_flags));
            }
        }
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_release_v6(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t     interface_name,
        uint32_t              * conf_state_flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_release_v6");

    l_status = ncm_server_dhcp_is_registered();
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("DHCPv6 is not registered."));
        goto Error;
    }

    if (!ncm_server_xnet_is_v6_supported())
    {
        NCM_LOG_ERROR(("Interface does not support IPv6 functionalities."));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    l_interface = NCM_Find_interface_by_name(
                    interface_list,
                    interface_name);
    if (l_interface == NULL)
    {
        NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                    interface_name));
        l_status = NCM_STATUS_NO_INTERFACE;
        goto Error;
    }

    if (l_interface->DHCP6_is_used == false)
    {
        NCM_LOG_ERROR(("DHCP is already stopped."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    l_interface->DHCP6Options = 0U;
    l_interface->DHCP6_is_used = false;
    l_interface->DHCP6_is_stateless = false;

    /* Update conf state flags. */
    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_interface->DHCP6Options, NCM_DHCP_GATEWAY))
    {
        NCM_COMMON_BITFIELD_UNSET_BIT((*conf_state_flags), NCM_SERVER_DEFAULT_ROUTE_DHCP_V6);
    }
    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_interface->DHCP6Options, NCM_DHCP_DNS))
    {
        NCM_COMMON_BITFIELD_UNSET_BIT((*conf_state_flags), NCM_SERVER_DNS_DHCP);
    }
    NCM_LOG_INFO(("*conf_state_flags = %x", *conf_state_flags));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_interface_get_lease(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name,
        NCM_DHCPFlags_t * if_dhcp_options,
        NCM_IF_Address_t * if_dhcp_addr,
        NCM_AddressString_t if_dhcp_gw,
        NCM_AddressString_t if_dhcp_dns_primary,
        NCM_AddressString_t if_dhcp_dns_secondary)
{
    bool test;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;
    NCM_LOG_FN_ENTRY("ncm_server_interface_get_lease");

    test = (strlen(interface_name) == 0U);
    if ((interface_list == NULL) ||
        (if_dhcp_options == NULL) ||
        (if_dhcp_addr == NULL) ||
        (if_dhcp_gw == NULL) ||
        (if_dhcp_dns_primary == NULL) ||
        (if_dhcp_dns_secondary == NULL) ||
        test)
    {
        NCM_LOG_ERROR(("Either the interface_list(%p) "
                    "or interface_name(%s) is wrong or"
                    "if_dhcp_options(%p), if_dhcp_addr (%p), if_dhcp_gw(%p),"
                    "if_dhcp_dns_primary(%p) or if_dhcp_dns_secondary(%p).",
                    interface_list, interface_name, if_dhcp_options, if_dhcp_addr,
                    if_dhcp_gw, if_dhcp_dns_primary, if_dhcp_dns_secondary));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_status = ncm_server_dhcp_is_registered();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("DHCP is not registered."));
        }
        else
        {
            l_interface = NCM_Find_interface_by_name(
                            interface_list,
                            interface_name);
            if (l_interface == NULL)
            {
                NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                            interface_name));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else
            {
                NCM_LOG_INFO(("Found interface \"%s\".",
                            l_interface->Name));
                if (l_interface->DHCP_is_used == false)
                {
                    NCM_LOG_ERROR(("DHCP is not started."));
                    l_status = NCM_STATUS_NO_EXIST;
                }
                else
                {
                    l_status = ncm_server_dhcp_get_options(
                            interface_name,
                            if_dhcp_addr,
                            (((l_interface->DHCPOptions & NCM_DHCP_GATEWAY) == NCM_DHCP_GATEWAY)?if_dhcp_gw:NULL),
                            (((l_interface->DHCPOptions & NCM_DHCP_DNS) == NCM_DHCP_DNS)?if_dhcp_dns_primary:NULL),
                            (((l_interface->DHCPOptions & NCM_DHCP_DNS) == NCM_DHCP_DNS)?if_dhcp_dns_secondary:NULL),
                            (NULL));
                    if (SYSTEM_STATUS_IS_OK(l_status))
                    {
                        *if_dhcp_options = l_interface->DHCPOptions;
                    }
                    else
                    {
                        NCM_LOG_ERROR(("Failed to get DHCP options values: %#x.", l_status));
                        *if_dhcp_options = 0U;
                    }
                }
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_lease_v6(
        SYSTEMUTIL_DLIST_List_t interface_list,
        const NCM_IF_Name_t interface_name,
        NCM_DHCPFlags_t * if_dhcp_options,
        NCM_IF_Address_t * if_dhcp_addr,
        NCM_AddressString_t if_dhcp_gw,
        NCM_AddressString_t if_dhcp_dns_primary,
        NCM_AddressString_t if_dhcp_dns_secondary,
        NCM_AddressString_t if_dhcp_dns_ternary)
{
    bool test;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_lease_v6");

    if (!ncm_server_xnet_is_v6_supported())
    {
        NCM_LOG_ERROR(("Interface does not support IPv6 functionalities."));
        l_status = NCM_STATUS_NOT_SUPPORTED;
        goto Error;
    }

    test = (strlen(interface_name) == 0U);
    if ((interface_list == NULL) ||
        (if_dhcp_options == NULL) ||
        (if_dhcp_addr == NULL) ||
        (if_dhcp_gw == NULL) ||
        (if_dhcp_dns_primary == NULL) ||
        (if_dhcp_dns_secondary == NULL) ||
        test)
    {
        NCM_LOG_ERROR(("Either the interface_list(%p) "
                    "or interface_name(%s) is wrong or"
                    "if_dhcp_options(%p), if_dhcp_addr (%p), if_dhcp_gw(%p),"
                    "if_dhcp_dns_primary(%p) or if_dhcp_dns_secondary(%p).",
                    interface_list, interface_name, if_dhcp_options, if_dhcp_addr,
                    if_dhcp_gw, if_dhcp_dns_primary, if_dhcp_dns_secondary));
        l_status = NCM_STATUS_INVALID_PARAMETER;
    }
    else
    {
        l_status = ncm_server_dhcp_is_registered();
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("DHCP is not registered."));
        }
        else
        {
            l_interface = NCM_Find_interface_by_name(
                            interface_list,
                            interface_name);
            if (l_interface == NULL)
            {
                NCM_LOG_ERROR(("Failed to find the interface \"%s\".",
                            interface_name));
                l_status = NCM_STATUS_NO_INTERFACE;
            }
            else
            {
                NCM_LOG_INFO(("Found interface \"%s\".",
                            l_interface->Name));
                if (l_interface->DHCP6_is_used == false)
                {
                    NCM_LOG_ERROR(("DHCPv6 is not started."));
                    l_status = NCM_STATUS_NO_EXIST;
                }
                else
                {
                    l_status = ncm_server_dhcp6_get_options(
                            interface_name,
                            if_dhcp_addr,
                            (((l_interface->DHCP6Options & NCM_DHCP_GATEWAY) == NCM_DHCP_GATEWAY)?if_dhcp_gw:NULL),
                            (((l_interface->DHCP6Options & NCM_DHCP_DNS) == NCM_DHCP_DNS)?if_dhcp_dns_primary:NULL),
                            (((l_interface->DHCP6Options & NCM_DHCP_DNS) == NCM_DHCP_DNS)?if_dhcp_dns_secondary:NULL),
                            (NULL));
                    if (SYSTEM_STATUS_IS_OK(l_status))
                    {
                        *if_dhcp_options = l_interface->DHCP6Options;
                    }
                    else
                    {
                        NCM_LOG_ERROR(("Failed to get DHCPv6 options values: %#x.", l_status));
                        *if_dhcp_options = 0U;
                    }
                }
            }
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*!
 * @brief  Get the "DHCP used" indicator for this interface.
 */
SYSTEM_STATUS ncm_server_interface_is_dhcp_used(
        ncm_server_interface_config_list_t  interfaceConfigList,
        const NCM_IF_Name_t                 ifName,
        bool                              * isDHCPUsed)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_is_dhcp_used");
    NCM_COMMON_ASSERT( interfaceConfigList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( isDHCPUsed != NULL );


    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface, interfaceConfigList, ifName);

    *isDHCPUsed = l_interface->DHCP_is_used;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_set_enabled(
        ncm_server_interface_config_list_t  interfaceConfigList,
        const NCM_IF_Name_t                 ifName,
        bool                                isEnabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_set_enabled");
    NCM_COMMON_ASSERT( interfaceConfigList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface, interfaceConfigList, ifName);

    l_interface->isEnabled = isEnabled;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_set_enabled_and_append(
        ncm_server_interface_config_list_t *interfaceConfigList,
        const NCM_IF_Name_t                 ifName,
        bool                                isEnabled,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_set_enabled_and_append");
    NCM_COMMON_ASSERT( NULL != interfaceConfigList );

    /* If the interface config does not exist, create it. */
    l_status = ncm_server_conf_interface_append(
            interfaceConfigList,
            ifName,
            &l_interface_config,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add interface \"%s\" in conf: %#x",
                ifName,
                l_status));
        goto Error;
    }

    l_status = ncm_server_conf_interface_set_enabled(
            *interfaceConfigList,
            ifName,
            isEnabled);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_get_enabled(
        ncm_server_interface_config_list_t  interfaceConfigList,
        const NCM_IF_Name_t                 ifName,
        bool                              * isEnabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_get_enabled");
    NCM_COMMON_ASSERT( interfaceConfigList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( isEnabled != NULL );

    NCM_GET_INTERFACE_CONFIG_GOTO_ERROR(l_interface, interfaceConfigList, ifName);

    *isEnabled = l_interface->isEnabled;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*!
 * @brief
 *  Free a interface (structure named ncm_server_interface).
 *
 * @param[in] interface Pointer to the NCM interface to free.
 *
 */
void ncm_server_interface_free_structure(
        ncm_server_interface *interface)
{
    SYSTEM_STATUS l_ret = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_interface_free_structure");

    if (interface != NULL)
    {
        NCM_LOG_INFO(("Freeing interface \"%s\".", interface->Name));

        /* Free the addresses */
        l_ret = ncm_server_address_free_list(&interface->AddressList, NCM_FILTER_ALL_ENTRIES);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to free the address list of the interface \"%s\": %#lx.",
                        interface->Name, l_ret));
        }

        /* Free the DHCP ALG config (if any). */
        l_ret = ncm_server_conf_dhcp_alg_delete_config(interface);
        if (!SYSTEM_STATUS_IS_OK(l_ret))
        {
            NCM_LOG_ERROR(("Failed to free the DHCP ALG config of the interface \"%s\": %#lx",
                        interface->Name, l_ret));
        }

        /* Free the WIFI STA config (if any). */
        ncm_server_conf_wifi_sta_delete_config(interface);

        /* Free the WIFI AP config (if any). */
        ncm_server_conf_wifi_ap_delete_config(interface);

        /* Free the WIFI Interface config (if any). */
        ncm_server_conf_wifi_interface_delete_config(interface);

#ifdef MOCA_SUPPORTED
        /* Free the MoCA config (if any). */
        ncm_server_conf_moca_delete_config(interface);
#endif

        /* Free the empty opened conf */
        ncm_server_interface_free(&interface);
    }
    else
    {
        NCM_LOG_WARN(("Can't free the interface because "
                 "it's already freed (the interface pointer is null)."));
    }

    NCM_LOG_FN_EXIT(l_ret);
    return;
}

#if 0
static bool ncm_server_interface_is_ignored(
        ncm_server_interface_status_list_t if_status_list,
        NCM_IF_Name_t if_name,
        bool * is_ignored)
{
    bool l_return = false;
    ncm_server_interface_status *l_interface_status = ncm_server_interface_status_list_search_by_name(
                            if_status_list,
                            if_name);
    NCM_LOG_FN_ENTRY("ncm_server_interface_is_ignored");

    if (NULL != l_interface_status)
    {
        l_return = NCM_SERVER_INTERFACE_STATUS_IS_IGNORED(l_interface_status);
    }
    /*
     * If the interface is not found,
     * that means the interface is not set as ignored.
     * So, we can return the false value.
     */
    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}
#endif

/*!
 * @brief
 *  Free a interface (structure named ncm_server_interface) list.
 *
 * @param[in] list List of nodes in which the data have to been freed.
 * @param[in] node Ignored.
 * @param[in] context Ignored.
 *
 */
void ncm_server_interface_systemutil_free_interface(
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void *context)
{
    ncm_server_interface *l_if;
    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_free_interface");

    /* Get the stored opended conf */
    l_if = (ncm_server_interface *)SYSTEMUTIL_DLIST_NodeGet(node);
    ncm_server_interface_free_structure(l_if);
    l_if = NULL;
    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    /* To apply MISRA's rules */
    context = context;
    list = list;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


/*!
 * @brief
 *  Free a interface (structure named ncm_server_interface) list.
 *
 * @param[in] list List of nodes in which the data have to been freed.
 * @param[in] node Ignored.
 * @param[in] context Ignored.
 *
 */
static void ncm_server_interface_systemutil_free_interface_status(
        SYSTEMUTIL_DLIST_List_t list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void *context)
{
    ncm_server_interface_status *l_if;
    NCM_LOG_FN_ENTRY("ncm_server_interface_systemutil_free_interface_status");

    /* Get the stored opended conf */
    l_if = (ncm_server_interface_status *)SYSTEMUTIL_DLIST_NodeGet(node);
    ncm_server_interface_status_free(&l_if);

    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    /* To apply MISRA's rules */
    context = context;
    list = list;

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


/*!
 * @brief
 *  Get the current interface status of the given interface @p ifName.
 *  Then create and fill in all field of the given ncm_server_interface structure pointed by @p ncm_interface.
 *
 * @param[in] ifName Interface name which @p ncm_interface shall represent.
 * @param[in] ncm_interface Pointer to the pointer of the ncm_server_interface structure.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE
 */
static SYSTEM_STATUS ncm_server_interface_get_current_interface_status(
        const NCM_IF_Name_t                 ifName,
        const ncm_server_interface_status * interface_status,
        ncm_server_interface             ** ncm_interface,
        uint32_t                          * state_flags,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface * l_interface = *ncm_interface;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_current_interface_status");
    NCM_COMMON_ASSERT( l_interface == NULL );
    NCM_COMMON_ASSERT( interface_status != NULL );
    NCM_COMMON_ASSERT( state_flags != NULL );

    /*
     * Allocate the interface structure
     * before adding it in the template list
     */
    l_status = ncm_server_interface_alloc(&l_interface);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the interface \"%s\": %#x.",
                ifName,
                l_status));
        goto Error;
    }

    NCM_LOG_INFO(("The NCM interface named \"%s\" has been created.",
                ifName));
    ncm_server_interface_init( l_interface, ifName);


    /* Get the flags of the interface at the boot */
    l_status = ncm_server_xnet_interface_get_flags(
            interface_status,
            &l_interface->Flags);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the flags of the interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
#if 0   /* CQ1662232 */
        goto Error;
#else
        l_status = NCM_STATUS_OK;
#endif
    }

    NCM_LOG_INFO(("The Flags of the interface \"%s\" is: %#lx.\n",
            l_interface->Name, l_interface->Flags));


    /* Get the MTU of the interface at the boot */
    l_status = ncm_server_xnet_interface_get_mtu(
            interface_status,
            &l_interface->MTU);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the MTU of the interface \"%s\": %#x.",
                interface_status->Name,
                l_status));
#if 0   /* CQ1662232 */
        goto Error;
#else
        l_status = NCM_STATUS_OK;
#endif
    }

    NCM_LOG_INFO(("The MTU of the interface \"%s\" is: %#lu.\n",
            l_interface->Name, l_interface->MTU));


    /* Get the flags of the interface at the boot */

    l_interface->autoconf_options = NCM_IP_AUTOCONF_OPTION_NONE;

    if (ncm_server_xnet_is_autoconf_supported())
    {
        l_status = ncm_server_xnet_ip_autoconf_is_enabled(
                interface_status,
                &l_interface->is_autoconf_enabled);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the autoconf status of the interface \"%s\": %#x.",
                    interface_status->Name,
                    l_status));

            l_interface->is_autoconf_enabled = false;

            /*goto Error;*/
            l_status = NCM_STATUS_OK;   /* Continue nicely. */
        }
    }
    else
    {
        l_interface->is_autoconf_enabled = false;
    }
    /* Update the state_flags for the IPv6 default route. */
    if (l_interface->is_autoconf_enabled)
    {
        NCM_COMMON_BITFIELD_SET_BIT((*state_flags), NCM_SERVER_DEFAULT_ROUTE_AUTO_V6);
    }

    NCM_LOG_INFO(("The IPv6 stateless autoconfiguration on the interface \"%s\" is %s with option NONE.\n",
            l_interface->Name,
            NCM_COMMON_BOOL_TO_ENABLE_STR(l_interface->is_autoconf_enabled)));


    /* Get the whole interface address list */
    l_status = ncm_server_address_get_running_address_list(
                    &l_interface->AddressList,
                    l_interface->Name,
                    ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the addresses of the interface \"%s\": %#lx",
                    l_interface->Name, l_status));
#if 1   /* CQ1662232 */
        l_status = NCM_STATUS_OK;
#endif
    }
    else
    {
        NCM_LOG_INFO(("The list of the addresses on the interface \"%s\" "
                    "has successfully been created.",
                    l_interface->Name));
    }

    /* Get current enabled state. */
    l_status = interface_status->common->get_enabled(
            interface_status,
            &l_interface->isEnabled);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the enabled state of the interface \"%s\": %#lx",
                    l_interface->Name, l_status));
#if 1   /* CQ1662232 */
        l_status = NCM_STATUS_OK;
#endif
    }

#ifdef MOCA_SUPPORTED
    /* Get the MoCA config from kernel if needed. */
    if (interface_status->type == NCM_IF_TYPE_MOCA)
    {
        l_status = ncm_server_conf_moca_refresh_config(
                l_interface,
                interface_status);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to get the MoCA config of the interface \"%s\": %#lx",
                        l_interface->Name, l_status));
#if 1   /* CQ1662232 */
            l_status = NCM_STATUS_OK;
#endif
        }
    }
#endif

Error:
    *ncm_interface = l_interface;
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/******************************************************************************
 * Details for ncm_server_interface_get_current_list
 *****************************************************************************/

typedef struct
{
    SYSTEMUTIL_CTX_Context  ctx;
    uint32_t              * state_flags;
    SYSTEMUTIL_DLIST_List_t * interface_config_list;
} ncm_server_interface_get_current_list_ctx_t;

static SYSTEM_STATUS ncm_server_interface_get_current_list_foreach_func(
        SYSTEMUTIL_DLIST_List_t * list,
        void                  * data,
        void                  * user_ctx,
        bool                  * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface_status = (ncm_server_interface_status *)data;
    ncm_server_interface_get_current_list_ctx_t * l_ctx = user_ctx;
    SYSTEMUTIL_DLIST_List_t * l_interface_config_list = l_ctx->interface_config_list;
    uint32_t * l_state_flags = l_ctx->state_flags;

    ncm_server_interface *l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_current_list_foreach_func");


    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(l_interface_status->attributes, NCM_SERVER_INTERFACE_ATTRIBUTE_IGNORED))
    {
        goto Error;
    }

    /*
     * Retrieve from the TCP/IP stack (kernel)
     * the part of the interface what NCM store in its configuration.
     */
    l_status = ncm_server_interface_get_current_interface_status(
            l_interface_status->Name,
            l_interface_status,
            &l_interface,
            l_state_flags,
            l_ctx->ctx);
    /* Store the interface in the interface template list. */
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Add the status of the interface to the current interface status */
        l_status = ncm_server_util_create_and_append_to_list(
                l_ctx->ctx,
                l_interface_config_list,
                l_interface);
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't create or append the interface "
                       "to the interface template list."));
        NCM_LOG_ERROR(("The returned value is %#x.",
                 l_status));
        NCM_LOG_ERROR(("Free the interface."));
        ncm_server_interface_free_structure(l_interface);
        l_interface = NULL;
        /* Break to avoid to update the other interfaces and to return the error */
        *break_now = true;
        goto Error;
    }

    NCM_LOG_INFO(("The interface \"%s\" has been added to the current conf.",
            l_interface->Name));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/* CQ1662232: now create form the interface status list, as interfaces may be missing. */
SYSTEM_STATUS ncm_server_interface_get_current_list(
        SYSTEMUTIL_CTX_Context   ctx,
        SYSTEMUTIL_DLIST_List_t *current_interface_status_list,
        SYSTEMUTIL_DLIST_List_t *interface_list,
        uint32_t                *state_flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_get_current_list_ctx_t l_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_current_list");

    if ((interface_list == NULL) ||
        (current_interface_status_list == NULL))
    {
        NCM_LOG_ERROR(("interface_list or current_interface_status_list pointer is NULL."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /*
     * Prepare the list of interface template.
     * This list is used to create a network configuration.
     */
    l_ctx.ctx = ctx;
    l_ctx.state_flags = state_flags;
    l_ctx.interface_config_list = interface_list;

    l_status = ncm_server_interface_status_list_filter_foreach(
            current_interface_status_list,
            ncm_server_interface_get_current_list_foreach_func,
            (void*)&l_ctx,
            NCM_IF_TYPE_UNDEF,
            NCM_IF_ACCESS_METHOD_LOCAL);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't make the interface template list."));
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_append_new_status(
        SYSTEMUTIL_CTX_Context          ctx,
        const NCM_IF_Name_t             interface_name,
        uint32_t                        interface_attributes,
        ncm_server_interface_status  ** interface_status,
        SYSTEMUTIL_DLIST_List_t       * current_interface_status_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status *l_interface_status = NULL;
    bool l_append = false;

    NCM_LOG_FN_ENTRY("ncm_server_interface_append_new_status");
    NCM_COMMON_ASSERT( interface_status!=NULL );
    NCM_COMMON_ASSERT( (*interface_status)==NULL );
    NCM_COMMON_ASSERT( current_interface_status_list!=NULL );

    l_interface_status = ncm_server_interface_status_list_search_by_name(
                                    (*current_interface_status_list),
                                    interface_name);
    if (l_interface_status == NULL)
    {
        l_append = true;
    }
    /*
     * If the l_interface_status is NULL,
     * ncm_server_interface_get_current_status() will created it and use the given attributes.
     * If the l_interface_status is not NULL,
     * ncm_server_interface_get_current_status() will be updated but ignore the given attributes.
     */
    l_status = ncm_server_interface_get_current_status(
                            interface_name,
                            interface_attributes,
                           &l_interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to update the status of the interface \"%s\": %#lx.",
                        interface_name, l_status));
    }
    else
    {
        NCM_LOG_INFO(("The status of the interface \"%s\" has been updated.",
                        l_interface_status->Name));

        if (l_append)
        {
            /* Store the status of the new interface in the interface status list. */
            l_status = ncm_server_util_create_and_append_to_list(
                            ctx,
                            current_interface_status_list,
                            l_interface_status);
            if (l_status == NCM_STATUS_OK)
            {
                NCM_LOG_INFO(("The interface \"%s\" has been "
                            "successfully added in the interface status list.",
                            interface_name));
            }
            else
            {
                NCM_LOG_ERROR(("Can't create or append the interface status"
                                "to the interface status list."));
                NCM_LOG_ERROR(("The returned value is %#x.",
                                l_status));
                NCM_LOG_ERROR(("Free the interface status."));
                if (l_interface_status != NULL)
                {
                    ncm_server_interface_status_free(&l_interface_status);
                }
            }
        }
    }
    /* Anyway, update the *interface_status. */
    *interface_status = l_interface_status;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_list_create_from_kernel(
        SYSTEMUTIL_DLIST_List_t       * interface_status_list,
        const char                    * configFileName,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct if_nameindex *l_if_nameindex = NULL, *l_if_ni = NULL;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_list_create_from_kernel");
    NCM_COMMON_ASSERT( NULL != interface_status_list );

    l_if_nameindex = if_nameindex();
    if (NULL == l_if_nameindex)
    {
        NCM_LOG_ERROR(("Failed to retrieve interfaces from kernel."));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    for(l_if_ni = l_if_nameindex;
        l_if_ni->if_index != 0U;
        l_if_ni++)
    {
        l_interface = ncm_server_interface_status_list_search_by_name(
                                        (*interface_status_list),
                                        l_if_ni->if_name);
        if (NULL != l_interface)
        {
            NCM_LOG_WARN(("Interface \"%s\" is already in the list. Ignoring.",
                    l_interface->Name));
        }
        else
        {
            uint32_t l_attributes = 0U;

            /* Retrieve the attributes from the given config file. */
            if (!SYSTEM_STATUS_IS_OK(ncm_config_file_get_interface_attributes(
                    configFileName,
                    l_if_ni->if_name,
                    &l_attributes)))
            {
                l_attributes = NCM_SERVER_INTERFACE_ATTRIBUTE_DEFAULT;

                NCM_LOG_INFO(("Failed to get attributes of interface \"%s\" from config file \"%s\". Using default attributes %#x.",
                                    l_interface->Name,
                                    configFileName,
                                    l_attributes));
            }

            /* Create and initialize the interface. */
            l_status = ncm_server_xnet_interface_create(
                    &l_interface,
                    l_if_ni->if_name,
                    l_attributes);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to create interface \"%s\": %#x.",
                        l_if_ni->if_name,
                        l_status));
                goto Error;
            }

            /* Store the new interface in the interface status list. */
            l_status = ncm_server_util_create_and_append_to_list(
                            ctx,
                            interface_status_list,
                            l_interface);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to add interface \"%s\" to the list: %#x.",
                        l_interface->Name,
                        l_status));

                /* Free the just allocated interface to avoid mem leak. */
                ncm_server_interface_status_free(&l_interface);

                goto Error;
            }
        }
    }

Error:
    if (NULL != l_if_nameindex)
    {
        if_freenameindex(l_if_nameindex);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_append(
        ncm_server_interface_config_list_t    * interface_config_list,
        const NCM_IF_Name_t                     interface_name,
        ncm_server_interface                 ** interface_config,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface  * l_interface_config = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_append");
    NCM_COMMON_ASSERT( NULL != interface_config_list );
    NCM_COMMON_ASSERT( NULL != interface_config );


    /* If the interface config does not exist, create it. */
    l_interface_config = NCM_Find_interface_by_name(
                    (*interface_config_list),
                    interface_name);
    if (l_interface_config == NULL)
    {
        l_status = ncm_server_interface_alloc(&l_interface_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't allocate the memory for interface config \"%s\".",
                    interface_name));
            goto Error;
        }

        ncm_server_interface_init(l_interface_config, interface_name);

#if 0   /* CQ1191401: we append interface conf also for local interface (wifi dongle).
         * So we need the MTU and flags.
         */
        l_interface_config->MTU = 0U;
        l_interface_config->Flags = 0U;
#endif

        l_status = ncm_server_util_create_and_append_to_list(
                ctx,
                interface_config_list,
                (void *)l_interface_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't add interface \"%s\" in conf: %#x",
                    interface_name,
                    l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Interface \"%s\" has been added in conf.", interface_name));
    }

Error:

    /* Return the pointer. */
    *interface_config = l_interface_config;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_interface_append_if_in_status(
        ncm_server_interface_config_list_t    * interface_config_list,
        ncm_server_interface_status_list_t      interface_status_list,
        const NCM_IF_Name_t                     interface_name,
        ncm_server_interface                 ** interface_config,
        SYSTEMUTIL_CTX_Context                  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface  * l_interface_config = NULL;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_interface_append_if_in_status");
    NCM_COMMON_ASSERT( NULL != interface_config_list );
    NCM_COMMON_ASSERT( NULL != interface_config );


    /* If the interface config does not exist, create it. */
    l_interface_config = NCM_Find_interface_by_name(
                    (*interface_config_list),
                    interface_name);
    if (l_interface_config == NULL)
    {
        /* Check the interface exists in status. Otherwise, there is no reason to create it in conf. */
        NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interface_status_list, interface_name);

        l_status = ncm_server_interface_alloc(&l_interface_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't allocate the memory for interface config \"%s\".",
                    interface_name));
            goto Error;
        }

        ncm_server_interface_init(l_interface_config, interface_name);

        l_status = ncm_server_util_create_and_append_to_list(
                ctx,
                interface_config_list,
                (void *)l_interface_config);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Can't add interface \"%s\" in conf: %#x",
                    interface_name,
                    l_status));
            goto Error;
        }

        NCM_LOG_INFO(("Interface \"%s\" has been added in conf.", interface_name));
    }

Error:

    /* Return the pointer. */
    *interface_config = l_interface_config;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static SYSTEM_STATUS ncm_server_interface_status_alloc(
        ncm_server_interface_status ** interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface_status = *interface_status;

    NCM_LOG_FN_ENTRY(("ncm_server_interface_status_alloc"));


    l_status = ncm_server_alloc_element(
                &s_ncm_server_interface_allocator,
                &l_interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the interface status: %#x.",
                l_status));
        goto Error;
    }
    NCM_LOG_MEMORY_FATAL(("Allocated a new interface status at address %#x.",
            l_interface_status));

    memset(l_interface_status, 0, sizeof(ncm_server_interface_status));
    l_interface_status->AddressList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    l_interface_status->Carrier = false;
    l_interface_status->wifiAutoScanAlarm = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;

    /* Return the pointer. */
    *interface_status = l_interface_status;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Free the interface status structure.
 * Warning! Any allocated ncm_if_ctx_t context must have been previously freed!
 */
void ncm_server_interface_status_free(
        ncm_server_interface_status ** interface_status)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_interface_status * l_interface_status = (*interface_status);

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_free");

    /* Free the addresses */
    l_status = ncm_server_address_free_list(&l_interface_status->AddressList, NCM_FILTER_ALL_ENTRIES);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free the address list of the interface status \"%s\": %#lx.",
                l_interface_status->Name, l_status));
    }
    l_interface_status->AddressList = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;

    NCM_LOG_MEMORY_FATAL(("Freeing the interface status at address %#x.", l_interface_status));

    /* TODO: Destroy the alarm just in case. */
    /*
     * Clean the memory before freeing it.
     * By this way, we hope detecting use of freed conf.
     */

#ifdef MOCA_SUPPORTED
    if ((NCM_IF_ACCESS_METHOD_LOCAL == l_interface_status->accessMethod) &&
        (NCM_IF_TYPE_MOCA == l_interface_status->type))
    {
        l_status = ncm_server_xmoca_interface_uninit(l_interface_status);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to uninit interface \"%s\" xmoca capabilities: %#x.",
                    l_interface_status->Name, l_status));
        }
    }
#endif

#ifdef WIFI_SUPPORTED
    if ((NCM_IF_ACCESS_METHOD_LOCAL == l_interface_status->accessMethod) &&
        (NCM_IF_TYPE_WIFI == l_interface_status->type))
    {
        l_status = ncm_server_xwifi_interface_uninit(l_interface_status);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to uninit interface \"%s\" xwifi capabilities: %#x.",
                    l_interface_status->Name, l_status));
        }
    }
#endif /*WIFI_SUPPORTED*/

    memset(l_interface_status, 0, sizeof(*l_interface_status));
    l_interface_status->Carrier = false;
    l_interface_status->wifiAutoScanAlarm = NCM_SERVER_SCHEDULER_INVALID_ALARM_ID;

    ncm_server_free_element(
            &s_ncm_server_interface_allocator,
            interface_status);

    NCM_LOG_FN_EXIT(*interface_status);
}


SYSTEM_STATUS ncm_server_interface_status_free_list(
        SYSTEMUTIL_DLIST_List_t     * list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_free_list");

    l_status = ncm_server_util_free_and_destroy_list(
            list,
            NULL,
            ncm_server_interface_systemutil_free_interface_status);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to free the list of the interface status: %#lx.",
                    l_status));
    }
    else
    {
        NCM_LOG_INFO(("The list of the interface status has been successfully freed."));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static void ncm_server_interface_status_list_get_nb_process(SYSTEMUTIL_DLIST_List_t list,
                                                    SYSTEMUTIL_DLIST_ListNode_t lnode,
                                                    void *context)
{
    ncm_server_interface_status *l_interface_status = NULL;
    if_count_ctx_t *l_count_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_list_get_nb_process");

    l_interface_status = (ncm_server_interface_status *)SYSTEMUTIL_DLIST_NodeGet(lnode);
    l_count_ctx = (if_count_ctx_t *)context;

    NCM_COMMON_ASSERT( NULL != l_interface_status );
    NCM_COMMON_ASSERT( SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != l_count_ctx->current_interface_list );

    if (NCM_SERVER_IS_ACCESS_METHOD_IN_FILTER(l_interface_status->accessMethod, l_count_ctx->access_method_filter)
        && NCM_SERVER_IS_INTERFACE_TYPE_IN_FILTER(l_interface_status->type, l_count_ctx->if_type)
        && (!NCM_SERVER_INTERFACE_STATUS_IS_HIDDEN(l_interface_status)))
    {
#if 0
        ncm_server_interface *ll_interface = NCM_Find_interface_by_name(l_count_ctx->current_interface_list, l_interface_status->Name);
        if ((NULL == ll_interface) ||
            (0U==(ll_interface->Flags & NCM_IF_FLAG_LOOPBACK)))
        {
            l_count_ctx->nb_interfaces++;
        }
#else
        l_count_ctx->nb_interfaces++;
#endif
    }
    (void)list; /* MISRA */
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
    return;
}


SYSTEM_STATUS ncm_server_interface_status_list_get_nb(
        ncm_server_interface_config_list_t  currentInterfaceList,
        ncm_server_interface_status_list_t  interfaceStatusList,
        NCM_IF_Type_t                       ifType,
        NCM_IF_AccessMethod_t               accessMethodFilter,
        uint32_t                          * nb_interfaces)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    if_count_ctx_t l_count_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_list_get_nb");

    NCM_COMMON_ASSERT( SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != interfaceStatusList );
    NCM_COMMON_ASSERT( SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != currentInterfaceList );

    l_count_ctx.nb_interfaces = 0U;
    l_count_ctx.current_interface_list = currentInterfaceList;
    l_count_ctx.if_type = ifType;
    l_count_ctx.access_method_filter = accessMethodFilter;
    l_status = SYSTEMUTIL_DLIST_Process(interfaceStatusList, (void *)&l_count_ctx, ncm_server_interface_status_list_get_nb_process);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        *nb_interfaces = l_count_ctx.nb_interfaces;
        NCM_LOG_INFO(("The retrieved number of interfaces is : %lu.", *nb_interfaces));
        l_status = NCM_STATUS_OK;
    }
    else
    {
        NCM_LOG_ERROR(("Failed to compute the number of interface according to the type %#x and access method %#x: %#x.",
                ifType, accessMethodFilter, l_status));
        l_status = NCM_STATUS_FAILURE;
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


static bool ncm_server_interface_status_match_filter(
        const ncm_server_interface_status         * interfaceStatus,
        NCM_IF_Type_t                               ifType,
        NCM_IF_AccessMethod_t                       accessMethodFilter)
{
    return (NCM_SERVER_IS_ACCESS_METHOD_IN_FILTER(interfaceStatus->accessMethod, accessMethodFilter)
            && NCM_SERVER_IS_INTERFACE_TYPE_IN_FILTER(interfaceStatus->type, ifType));
}


ncm_server_interface_status *ncm_server_interface_status_get_by_index(
        const ncm_server_interface_config_list_t    currentInterfaceList,
        ncm_server_interface_status_list_t          interfaceStatusList,
        NCM_IF_Type_t                               ifType,
        NCM_IF_AccessMethod_t                       accessMethodFilter,
        uint32_t                                    ifIndex)
{
    ncm_server_interface_status *l_interface_status = NULL;
    ncm_server_interface_status *l_curr_if = NULL;
    uint32_t l_i = 0U;
    /* First returns SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE if the list is SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE */
    SYSTEMUTIL_DLIST_ListNode_t l_node =
            SYSTEMUTIL_DLIST_First(interfaceStatusList);

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_get_by_index");

    NCM_COMMON_ASSERT(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE!=currentInterfaceList);
    NCM_COMMON_ASSERT(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE!=interfaceStatusList);

    while ((NULL==l_interface_status) && (SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE!=l_node))
    {
        l_curr_if = (ncm_server_interface_status *)SYSTEMUTIL_DLIST_NodeGet(l_node);

        NCM_COMMON_ASSERT(NULL!=l_curr_if);

        if (ncm_server_interface_status_match_filter(l_curr_if, ifType, accessMethodFilter)/*NCM_SERVER_IS_ACCESS_METHOD_IN_FILTER(l_curr_if->accessMethod, accessMethodFilter)
            && NCM_SERVER_IS_INTERFACE_TYPE_IN_FILTER(l_curr_if->type, ifType)*/
            && (!NCM_SERVER_INTERFACE_STATUS_IS_HIDDEN(l_curr_if)))
        {
#if 0
            ncm_server_interface *ll_interface = NCM_Find_interface_by_name(currentInterfaceList, l_curr_if->Name);
            if ((NULL == ll_interface) ||
                (0U==(ll_interface->Flags & NCM_IF_FLAG_LOOPBACK)))
            {
#endif
                if (l_i<ifIndex)
                {
                    l_i++;
                }
                else
                {
                    /* the interface is found */
                    l_interface_status = l_curr_if;
                    NCM_COMMON_ASSERT( l_interface_status != NULL );
                }
#if 0
            }
#endif
        }
        l_node = SYSTEMUTIL_DLIST_Next(interfaceStatusList, l_node);
    }

    NCM_LOG_FN_EXIT(l_interface_status);
    return l_interface_status;
}


static int32_t ncm_server_interface_status_list_systemutil_compare_name(
        const void *interface,
        const void *ifName)
{
    int32_t l_ret = -1;
    ncm_server_interface *l_interface = (ncm_server_interface *)interface;

    NCM_LOG_DECLARE_FUNCTION("ncm_server_interface_status_list_systemutil_compare_name");

    if ((l_interface != NULL) &&
        (ifName != NULL))
    {
        l_ret = strncmp(l_interface->Name,
                        (const char *)ifName,
                        sizeof(l_interface->Name));
    }
#ifndef DIAG_RELEASE
    else
    {
        if (interface == NULL)
        {
            NCM_LOG_INFO(("interface is NULL so that the comparison fails."));
        }
        if (ifName == NULL)
        {
            NCM_LOG_INFO(("ifName is NULL so that the comparison fails."));
        }
    }
#endif /* DIAG_RELEASE */
    return l_ret;
}


ncm_server_interface_status * ncm_server_interface_status_list_search_by_name(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName)
{
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_list_search_by_name");

    l_interface = ncm_server_util_list_find(
            interfaceStatusList,
            ifName,
            ncm_server_interface_status_list_systemutil_compare_name);

    NCM_LOG_FN_EXIT(l_interface);
    return l_interface;
}


#ifdef NCM_UNUSED_CODE
typedef struct
{
    NCM_IF_Type_t                       ifType;
    NCM_IF_AccessMethod_t               accessMethodFilter;
    void                              * user_ctx;
    ncm_server_util_list_process_func_t user_func;
} ncm_server_interface_status_list_filter_process_ctx_t;


/*! @brief  Processing list function for the addresses. */
static SYSTEM_STATUS ncm_server_interface_status_list_filter_process_func(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_interface_status_list_t l_interfaceStatusList = (ncm_server_interface_status_list_t)list;
    ncm_server_interface_status * l_interfaceStatus = (ncm_server_interface_status *)data;
    ncm_server_interface_status_list_filter_process_ctx_t * l_process_ctx =
            (ncm_server_interface_status_list_filter_process_ctx_t *)user_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_list_filter_process_func");
    NCM_COMMON_ASSERT( NULL != data );
    NCM_COMMON_ASSERT( NULL != user_ctx );


    if (ncm_server_interface_status_match_filter(
            l_interfaceStatus,
            l_process_ctx->ifType,
            l_process_ctx->accessMethodFilter))
    {
        l_status = l_process_ctx->user_func(
                l_interfaceStatusList,
                l_interfaceStatus,
                l_process_ctx->user_ctx);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_status_list_filter_process(
        ncm_server_interface_status_list_t      interfaceStatusList,
        ncm_server_util_list_process_func_t     func,
        void                                  * user_ctx,
        NCM_IF_Type_t                           ifType,
        NCM_IF_AccessMethod_t                   accessMethodFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_filter_process_ctx_t  l_process_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_list_filter_process");
    NCM_COMMON_ASSERT( NULL != func );

    l_process_ctx.ifType = ifType;
    l_process_ctx.accessMethodFilter = accessMethodFilter;
    l_process_ctx.user_ctx = user_ctx;
    l_process_ctx.user_func = func;

    l_status = ncm_server_util_list_process(
            interfaceStatusList,
            ncm_server_interface_status_list_filter_process_func,
            &l_process_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif  /* NCM_UNUSED_CODE */


typedef struct
{
    NCM_IF_Type_t                       ifType;
    NCM_IF_AccessMethod_t               accessMethodFilter;
    void                              * user_ctx;
    ncm_server_util_list_foreach_func_t user_func;
} ncm_server_interface_status_list_filter_foreach_ctx_t;


/*! @brief  Processing list function for the interfaces. */
static SYSTEM_STATUS ncm_server_interface_status_list_filter_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * user_ctx,
        bool                      * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_interface_status_list_t * l_interfaceStatusList = (ncm_server_interface_status_list_t *)list;
    ncm_server_interface_status * l_interfaceStatus = (ncm_server_interface_status *)data;
    ncm_server_interface_status_list_filter_foreach_ctx_t * l_foreach_ctx =
            (ncm_server_interface_status_list_filter_foreach_ctx_t *)user_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_list_filter_foreach_func");
    NCM_COMMON_ASSERT( NULL != data );
    NCM_COMMON_ASSERT( NULL != user_ctx );


    if (ncm_server_interface_status_match_filter(
            l_interfaceStatus,
            l_foreach_ctx->ifType,
            l_foreach_ctx->accessMethodFilter))
    {
        l_status = l_foreach_ctx->user_func(
                l_interfaceStatusList,
                l_interfaceStatus,
                l_foreach_ctx->user_ctx,
                break_now);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_status_list_filter_foreach(
        ncm_server_interface_status_list_t    * interfaceStatusList,
        ncm_server_util_list_foreach_func_t     func,
        void                                  * user_ctx,
        NCM_IF_Type_t                           ifType,
        NCM_IF_AccessMethod_t                   accessMethodFilter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status_list_filter_foreach_ctx_t  l_foreach_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_interface_status_list_filter_foreach");
    NCM_COMMON_ASSERT( NULL != func );

    l_foreach_ctx.ifType = ifType;
    l_foreach_ctx.accessMethodFilter = accessMethodFilter;
    l_foreach_ctx.user_ctx = user_ctx;
    l_foreach_ctx.user_func = func;

    l_status = ncm_server_util_list_foreach(
            interfaceStatusList,
            ncm_server_interface_status_list_filter_foreach_func,
            &l_foreach_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_access_method(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_AccessMethod_t             * accessMethod)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_access_method");

    NCM_COMMON_ASSERT( interfaceStatusList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( accessMethod != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaceStatusList, ifName);

    *accessMethod = l_interface->accessMethod;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_type(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_Type_t                     * type)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_type");
    NCM_COMMON_ASSERT( interfaceStatusList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( type != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaceStatusList, ifName);

    *type = l_interface->type;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_enable(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_enable");
    NCM_COMMON_ASSERT( interfaceStatusList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaceStatusList, ifName);

    NCM_COMMON_ASSERT( NULL != l_interface->common );
    NCM_COMMON_ASSERT( NULL != l_interface->common->enable );

    l_status = l_interface->common->enable(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_disable(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_disable");
    NCM_COMMON_ASSERT( interfaceStatusList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaceStatusList, ifName);

    NCM_COMMON_ASSERT( NULL != l_interface->common );
    NCM_COMMON_ASSERT( NULL != l_interface->common->disable );

    l_status = l_interface->common->disable(l_interface);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_enabled(
        ncm_server_interface_status_list_t  interfaceStatusList,
        const NCM_IF_Name_t                 ifName,
        bool                              * isEnabled)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_enabled");
    NCM_COMMON_ASSERT( interfaceStatusList != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE );
    NCM_COMMON_ASSERT( isEnabled != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(l_interface, interfaceStatusList, ifName);

    NCM_COMMON_ASSERT( NULL != l_interface->common );
    NCM_COMMON_ASSERT( NULL != l_interface->common->get_enabled );
    l_interface->common->get_enabled(l_interface, isEnabled);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_hardware_address(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        NCM_IF_HWAddress_t                * hwAddress)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_hardware_address");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    /* @TODO: use a function pointer as this function may be called for NGI interface! */
    l_status = ncm_server_xnet_interface_get_hardware_address(
            l_interface,
            hwAddress);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_set_mtu(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                            mtu)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_set_mtu");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    l_status = ncm_server_xnet_interface_set_mtu(
            l_interface,
            mtu);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_set_flags(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                            flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_set_flags");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    l_status = ncm_server_xnet_interface_set_flags(
            l_interface,
            flags);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_flags(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        uint32_t                          * flags)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_flags");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( flags != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    l_status = ncm_server_xnet_interface_get_flags(
            l_interface,
            flags);

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_carrier(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        bool                              * carrier)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_carrier");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( carrier != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    /* Get the carrier directly from interface cache. */
    *carrier = l_interface->Carrier;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_get_media_status(
        ncm_server_interface_status_list_t      interface_status_list,
        const NCM_IF_Name_t                     ifName,
        NCM_IF_TransportPhysicalSettings_t    * media_status,
        bool                                  * carrier)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_get_media_status");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( media_status != NULL );
    NCM_COMMON_ASSERT( carrier != NULL );

    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    /* Get the carrier and media status directly from interface cache. */
    *carrier = l_interface->Carrier;
    memcpy(media_status, &(l_interface->MediaStatus), sizeof(*media_status));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_interface_is_link_local_net_set(
        ncm_server_interface_status_list_t  interface_status_list,
        const NCM_IF_Name_t                 ifName,
        bool                              * isLinkLocalNetSet)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_interface = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_interface_is_link_local_net_set");
    NCM_COMMON_ASSERT( strlen(ifName) != 0U );
    NCM_COMMON_ASSERT( isLinkLocalNetSet != NULL );


    NCM_GET_INTERFACE_STATUS_GOTO_ERROR(
            l_interface,
            interface_status_list,
            ifName);

    l_status = ncm_server_xnet_interface_is_link_local_net_set(
            l_interface,
            isLinkLocalNetSet);
Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
