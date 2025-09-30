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

#include <ncm.h>

#include <ncm_server_dns.h>
#include <ncm_common.h>
#include <ncm_server_util.h>
#include <ncm_server_xnet_dns.h>
#include <ncm_server_main.h>
#include <ncm_server_event.h>

#include <stdlib.h>

/***************************************************************************
 *          Defines
 ***************************************************************************/

#define MAX_ENTRIES_PER_ADDRESSING_TYPE 3U
#define MAX_IPv6_ENTRIES 3U
#define MAX_IPv4_ENTRIES 2U


#define LIST_TYPE_UNDEFINED     0x0000U
#define LIST_DHCP_V6            0x0001U
#define LIST_DHCP_V4            0x0002U
#define LIST_STATIC_V6          0x0004U
#define LIST_STATIC_V4          0x0008U
#define LIST_PPP_V6             0x0010U
#define LIST_PPP_V4             0x0020U
#define LIST_AUTO_V6            0x0040U
#define LIST_AUTO_V4            0x0080U

#define NCM_PRIORITY_TYPE_STATICv6  0U
#define NCM_PRIORITY_TYPE_DHCPv6    1U
#define NCM_PRIORITY_TYPE_AUTO_IP   2U
#define NCM_PRIORITY_TYPE_STATICv4  3U
#define NCM_PRIORITY_TYPE_DHCPv4    4U
#define NCM_PRIORITY_TYPE_PPP       5U

#define NCM_MAX_LIST_LENGTH 40U

static uint8_t s_priority_matrix[3][6] =
{
{ NCM_PRIORITY_TYPE_STATICv6, NCM_PRIORITY_TYPE_DHCPv6,
        NCM_PRIORITY_TYPE_AUTO_IP, NCM_PRIORITY_TYPE_STATICv4,
        NCM_PRIORITY_TYPE_DHCPv4, NCM_PRIORITY_TYPE_PPP },
{ NCM_PRIORITY_TYPE_STATICv6, NCM_PRIORITY_TYPE_AUTO_IP,
        NCM_PRIORITY_TYPE_DHCPv6, NCM_PRIORITY_TYPE_STATICv4,
        NCM_PRIORITY_TYPE_DHCPv4, NCM_PRIORITY_TYPE_PPP },
{ NCM_PRIORITY_TYPE_STATICv4, NCM_PRIORITY_TYPE_DHCPv4, NCM_PRIORITY_TYPE_PPP,
        NCM_PRIORITY_TYPE_STATICv6, NCM_PRIORITY_TYPE_DHCPv6,
        NCM_PRIORITY_TYPE_AUTO_IP } };

/* WP 1562.1 begin*/

/***************************************************************************
 *          Local Structures definition
 ***************************************************************************/


/*!
 * @struct DNSEntryWLifeTime_t
 * @brief for local use make the link between address and associated timer
 */
typedef struct
{
    struct sockaddr_storage address;
    ncm_server_scheduler_alarm_id alarm_id;
} NCM_DNSEntryWLifeTime_t, *NCM_DNSEntryWLifeTime_tp;

/***************************************************************************
 *          Local Types definition
 ***************************************************************************/

typedef NCM_DNSEntryWLifeTime_t NCM_DNSEntryWLifeTimeTab_t[DNSENTRY_TAB_SIZE];
typedef NCM_DNSEntryWLifeTimeTab_t *NCM_DNSEntryWLifeTimeTab_tp;




/***************************************************************************
 *           Local var definition
 ***************************************************************************/
/* uniquely for comparaison use */
static const struct sockaddr_storage s_zero_address;

static NCM_DNSEntryWLifeTimeTab_t s_AddressListWithLifetime;

/* WP 1562.1 end*/

static uint8_t s_ncm_dns_priority = NCM_DNS_PRIORITY_IPv6_STATEFULL_PRIORITY;

#if 0
static sa_family_t address_family_priority = AF_INET;

static uint8_t num_max_ipv4_address = MAX_IPv4_ENTRIES, num_max_ipv6_address = MAX_IPv6_ENTRIES;
static uint8_t max_address_count = NCM_MAX_DNS_ENTRIES;
static bool last_dns_change_applied = false;
#endif

/*! @brief  Mutex to protect the DNS configuration. */
static SYSTEMUTIL_THR_Mutex_t s_dns_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
#define NCM_DNS_MUTEX_STR   "s_dns_mutex"

static struct sockaddr_storage s_dnsAddress_DHCPv6[NCM_MAX_DNS_ENTRIES];
static struct sockaddr_storage dnsAddress_DHCPv4[NCM_MAX_DNS_ENTRIES];
static struct sockaddr_storage dnsAddress_STATICv6[NCM_MAX_DNS_ENTRIES];
static struct sockaddr_storage dnsAddress_STATICv4[NCM_MAX_DNS_ENTRIES];
static struct sockaddr_storage dnsAddress_AUTO[NCM_MAX_DNS_ENTRIES];
static struct sockaddr_storage dnsAddress_PPP[NCM_MAX_DNS_ENTRIES];

static struct sockaddr_storage s_final_dns_addresses[NCM_MAX_DNS_ENTRIES];
static NCM_IF_AddressingType_t s_final_dns_addressing_types[NCM_MAX_DNS_ENTRIES];

/***************************************************************************
 *          Enums
 ***************************************************************************/

/***************************************************************************
 *          Functions prototypes
 ***************************************************************************/

static void
ncm_server_dns_set_value(struct sockaddr_storage *final_dns_addresses,
        uint8_t *num_of_left_entries, uint8_t priority_element);

static SYSTEM_STATUS
ncm_server_dns_update_xnet_server_list(void);

/***************************************************************************
 *          Structures
 ***************************************************************************/

#if 0
typedef struct ncm_server_dns_address_node
{
    struct sockaddr_storage address;
    NCM_IF_AddressingType_t addressingType;
    uint8_t Address_priority; /* Defines if it is primary or secondary or ternary */
}ncm_server_dns_address_node_t;

SYSTEMUTIL_DLIST_List_t *s_dns_list_DHCP_v6=NULL;
SYSTEMUTIL_DLIST_List_t *s_dns_list_DHCP_v4=NULL;
SYSTEMUTIL_DLIST_List_t *s_dns_list_STATIC_v6=NULL;
SYSTEMUTIL_DLIST_List_t *s_dns_list_STATIC_v4=NULL;
SYSTEMUTIL_DLIST_List_t *s_dns_list_PPP_v6=NULL;
SYSTEMUTIL_DLIST_List_t *s_dns_list_PPP_v4=NULL;
SYSTEMUTIL_DLIST_List_t *s_dns_list_AUTO_v6=NULL;
SYSTEMUTIL_DLIST_List_t *s_dns_list_AUTO_v4=NULL;
#endif

/* WP 1562.1 begin */
#define IS_ADDRESS_ZERO(add)  (0==memcmp(add,&s_zero_address,sizeof(struct sockaddr_storage)))
#define ARE_ADDRESSES_EQUAL(add1,add2) (0==memcmp(add1,add2,sizeof(struct sockaddr_storage)))
/* WP 1562.1 end */

/***************************************************************************
 *          Public functions
 ***************************************************************************/

#if 0
uint16_t ncm_server_dns_get_list_type(bool is_v6 , NCM_IF_AddressingType_t addressingType)
{
    uint16_t created_list_flag=LIST_TYPE_UNDEFINED;

    NCM_LOG_FN_ENTRY("ncm_server_dns_get_list_type");
    NCM_COMMON_ASSERT( NCM_ADDRESSING_TYPE_UNCONFIGURED != addressingType );

    if(is_v6)
    {
        switch(addressingType)
        {
            case NCM_ADDRESSING_TYPE_DHCP:
            created_list_flag=LIST_DHCP_V6;
            break;
            
            case NCM_ADDRESSING_TYPE_STATIC:
            created_list_flag=LIST_STATIC_V6;
            break;
            
            case NCM_ADDRESSING_TYPE_AUTO_IP:
            created_list_flag=LIST_AUTO_V6;
            break;
            
            case NCM_ADDRESSING_TYPE_PPP:
            created_list_flag=LIST_PPP_V6;
            break;
            
            default:
            created_list_flag=LIST_TYPE_UNDEFINED;
            break;
        }
    }
    else
    {
        switch(addressingType)
        {
            case NCM_ADDRESSING_TYPE_DHCP:
            created_list_flag=LIST_DHCP_V4;
            break;

            case NCM_ADDRESSING_TYPE_STATIC:
            created_list_flag=LIST_STATIC_V4;
            break;

            case NCM_ADDRESSING_TYPE_AUTO_IP:
            created_list_flag=LIST_AUTO_V4;
            break;
            
            case NCM_ADDRESSING_TYPE_PPP:
            created_list_flag=LIST_PPP_V4;
            break;
            
            default:
            created_list_flag=LIST_TYPE_UNDEFINED;
            break;
        }
    }
    return created_list_flag;
}

SYSTEMUTIL_DLIST_List_t * ncm_server_dns_get_list(uint8_t created_list_flag)
{
    SYSTEMUTIL_DLIST_List_t * return_list=NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dns_get_list");
    NCM_COMMON_ASSERT( LIST_TYPE_UNDEFINED != created_list_flag );

    switch(created_list_flag)
    {
        case LIST_DHCP_V6:
        return_list = s_dns_list_DHCP_v6;
        break;

        case LIST_DHCP_V4:
        return_list = s_dns_list_DHCP_v4;
        break;

        case LIST_STATIC_V6:
        return_list = s_dns_list_STATIC_v6;
        break;

        case LIST_STATIC_V4:
        return_list = s_dns_list_STATIC_v4;
        break;

        case LIST_PPP_V6:
        return_list = s_dns_list_PPP_v6;
        break;

        case LIST_PPP_V4:
        return_list = s_dns_list_PPP_v4;
        break;

        case LIST_AUTO_V6:
        return_list = s_dns_list_AUTO_v6;
        break;

        case LIST_AUTO_V4:
        return_list = s_dns_list_AUTO_v4;
        break;

        default:
        break;
    }
    return return_list;
}

bool ncm_server_dns_update_list_type(SYSTEMUTIL_DLIST_List_t *s_dns_list, uint16_t created_list_flag)
{
    NCM_LOG_FN_ENTRY("ncm_server_dns_update_list_type");
    NCM_COMMON_ASSERT( LIST_TYPE_UNDEFINED != created_list_flag );
    NCM_COMMON_ASSERT( NULL != s_dns_list );
    NCM_COMMON_ASSERT( SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE != *s_dns_list );
    bool return_value = true;

    switch(created_list_flag)
    {
        case LIST_DHCP_V6:
        s_dns_list_DHCP_v6 = s_dns_list;
        break;

        case LIST_DHCP_V4:
        s_dns_list_DHCP_v4 = s_dns_list;
        break;

        case LIST_STATIC_V6:
        s_dns_list_STATIC_v6 = s_dns_list;
        break;

        case LIST_STATIC_V4:
        s_dns_list_STATIC_v4 = s_dns_list;
        break;

        case LIST_PPP_V6:
        s_dns_list_PPP_v6 = s_dns_list;
        break;

        case LIST_PPP_V4:
        s_dns_list_PPP_v4 = s_dns_list;
        break;

        case LIST_AUTO_V6:
        s_dns_list_AUTO_v6 = s_dns_list;
        break;

        case LIST_AUTO_V4:
        s_dns_list_AUTO_v4 = s_dns_list;
        break;

        default:
        return_value = false;
        break;
    }
    return return_value;
}
#endif

SYSTEM_STATUS ncm_server_dns_add_server(
        const struct sockaddr_storage * dnsAddress,
        NCM_IF_AddressingType_t addressingType, uint8_t number_of_addresses)

{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    struct sockaddr_storage *l_common_dnsAddress = NULL;
    bool l_is_v6 = false;
    uint8_t l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_dns_add_server");
    NCM_COMMON_ASSERT( NULL != dnsAddress );

    if (0U == number_of_addresses)
    {
        l_status = ncm_server_dns_del_server_by_addressing_type(addressingType);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to delete all DNS servers ", l_status));
        }
    }
    else
    {
        NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

        if (AF_INET6 == dnsAddress->ss_family)
        {
            l_is_v6 = true;
        }
        else if (AF_INET == dnsAddress->ss_family)
        {
            l_is_v6 = false;
        }
        else
        {
            NCM_LOG_ERROR(
                    ("Invalid DNS address family: %u", dnsAddress->ss_family));
            l_status = NCM_STATUS_INVALID_PARAMETER;
            goto Error;
        }
        if ((NCM_ADDRESSING_TYPE_AUTO_IP == addressingType) && (l_is_v6))
        {
            memset(dnsAddress_AUTO, 0,
                    NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
            l_common_dnsAddress = dnsAddress_AUTO;
            NCM_LOG_INFO(("Adding AUTO_IP DNS servers to the memory"));
        }
        else if ((NCM_ADDRESSING_TYPE_DHCP == addressingType) && (l_is_v6))
        {
            memset(s_dnsAddress_DHCPv6, 0,
                    NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
            l_common_dnsAddress = s_dnsAddress_DHCPv6;
            NCM_LOG_INFO(("Adding DHCPv6 DNS servers to the memory"));
        }
        else if ((NCM_ADDRESSING_TYPE_DHCP == addressingType) && (!l_is_v6))
        {
            memset(dnsAddress_DHCPv4, 0,
                    NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
            l_common_dnsAddress = dnsAddress_DHCPv4;
            NCM_LOG_INFO(("Adding DHCPv4 DNS servers to the memory"));
        }
        else if ((NCM_ADDRESSING_TYPE_STATIC == addressingType) && (l_is_v6))
        {
            memset(dnsAddress_STATICv6, 0,
                    NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
            l_common_dnsAddress = dnsAddress_STATICv6;
            NCM_LOG_INFO(("Adding STATICv6 DNS servers to the memory"));
        }
        else if ((NCM_ADDRESSING_TYPE_STATIC == addressingType) && (!l_is_v6))
        {
            memset(dnsAddress_STATICv4, 0,
                    NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
            l_common_dnsAddress = dnsAddress_STATICv4;
            NCM_LOG_INFO(("Adding STATICv4 DNS servers to the memory"));
        }
        else if (NCM_ADDRESSING_TYPE_PPP == addressingType)
        {
            memset(dnsAddress_PPP, 0,
                    NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
            l_common_dnsAddress = dnsAddress_PPP;
            NCM_LOG_INFO(("Adding PPP DNS servers to the memory"));
        }
        else
        {
            NCM_LOG_ERROR(
                    ("Illegal addressing type %u or IP family: %u", addressingType, dnsAddress->ss_family));
        }

        for (l_i = 0; l_i < number_of_addresses; ++l_i)
        {
            memcpy(l_common_dnsAddress, dnsAddress,
                    sizeof(struct sockaddr_storage));
            if (l_i != number_of_addresses - 1U)
            {
                l_common_dnsAddress++;
                dnsAddress++;
            }
        }
        /* Now, update the resolv.conf using NETWORK_HELPER. */
        l_status = ncm_server_dns_update_xnet_server_list();

        NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);
    }

    Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static struct sockaddr_storage *
ncm_server_dns_priority_get_source_list(uint8_t priority_element,
        NCM_IF_AddressingType_t * addressing_type)
{
    struct sockaddr_storage * src = NULL;

    switch (priority_element)
    {
        case NCM_PRIORITY_TYPE_STATICv6:
        {
            src = dnsAddress_STATICv6;
            break;
        }
        case NCM_PRIORITY_TYPE_STATICv4:
        {
            src = dnsAddress_STATICv4;
            break;
        }
        case NCM_PRIORITY_TYPE_DHCPv6:
        {
            src = s_dnsAddress_DHCPv6;
            break;
        }
        case NCM_PRIORITY_TYPE_DHCPv4:
        {
            src = dnsAddress_DHCPv4;
            break;
        }
        case NCM_PRIORITY_TYPE_AUTO_IP:
        {
            src = dnsAddress_AUTO;
            break;
        }
        case NCM_PRIORITY_TYPE_PPP:
        {
            src = dnsAddress_PPP;
            break;
        }
        default:
        {
            src = NULL;
            break;
        }
    }

    return src;
}

static NCM_IF_AddressingType_t ncm_server_dns_priority_get_addressing_type(
        uint8_t priority_element)
{
    NCM_IF_AddressingType_t l_addressing_type = 0U;

    switch (priority_element)
    {
        case NCM_PRIORITY_TYPE_STATICv6:
        case NCM_PRIORITY_TYPE_STATICv4:
        {
            l_addressing_type = NCM_ADDRESSING_TYPE_STATIC;
            break;
        }
        case NCM_PRIORITY_TYPE_DHCPv6:
        case NCM_PRIORITY_TYPE_DHCPv4:
        {
            l_addressing_type = NCM_ADDRESSING_TYPE_DHCP;
            break;
        }
        case NCM_PRIORITY_TYPE_AUTO_IP:
        {
            l_addressing_type = NCM_ADDRESSING_TYPE_AUTO_IP;
            break;
        }
        case NCM_PRIORITY_TYPE_PPP:
        {
            l_addressing_type = NCM_ADDRESSING_TYPE_PPP;
            break;
        }
        default:
        {
            break;
        }
    }

    return l_addressing_type;
}

static void ncm_server_dns_set_value(
        struct sockaddr_storage *final_dns_addresses,
        uint8_t *num_of_left_entries, uint8_t priority_element)
{
    struct sockaddr_storage* l_src = NULL;
    struct sockaddr_storage* l_dest = NULL;
    uint32_t *l_addressing_type_ptr = NULL;
    uint8_t l_i = 0U;
    NCM_IF_AddressingType_t l_addressing_type;
    NCM_LOG_FN_ENTRY("ncm_server_dns_set_value");

    if (NULL == final_dns_addresses)
    {
        NCM_LOG_ERROR(("Final DNS address storage is NULL"));
    }
    else
    {
        l_dest = final_dns_addresses
                + (NCM_MAX_DNS_ENTRIES - (*num_of_left_entries));
        l_addressing_type_ptr = s_final_dns_addressing_types
                + (NCM_MAX_DNS_ENTRIES - (*num_of_left_entries));
        if (0U != *num_of_left_entries)
        {
            l_src = ncm_server_dns_priority_get_source_list(priority_element,
                    &l_addressing_type);

            while ((NULL != l_src) && (0 != l_src->ss_family)
                    && (0U != *num_of_left_entries))
            {
                ++l_i;
                NCM_LOG_INFO(("copying DNS entry %d", l_i));
                memcpy(l_dest, l_src, sizeof(struct sockaddr_storage));

                *l_addressing_type_ptr =
                        ncm_server_dns_priority_get_addressing_type(
                                priority_element);

                (*num_of_left_entries)--;
                if (l_i != NCM_MAX_DNS_ENTRIES)
                {
                    l_src++;
                }
                else
                {
                    break;
                }

                if (0U != *num_of_left_entries)
                {
                    l_dest++;
                    l_addressing_type_ptr++;
                }
            }
        }
    }
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}

#if 0
SYSTEM_STATUS ncm_server_dns_add_server(
        const struct sockaddr_storage * dnsAddress,
        NCM_IF_AddressingType_t addressingType,
        uint8_t Address_priority)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_dns_address_node_t *dnsAddressnode=NULL;
    SYSTEMUTIL_DLIST_ListNode_t temp_dnsAddressnode;
    SYSTEMUTIL_DLIST_ListNode_t p_start_dnsAddressnode = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_CTX_Context ctx;
    SYSTEMUTIL_DLIST_List_t s_dns_list_obj;
    SYSTEMUTIL_DLIST_List_t *s_dns_list=NULL;
    uint8_t address_prior=ADDRESS_PRIORITY_UNDEFINED;
    ncm_server_dns_address_node_t *data=NULL;
    uint16_t created_list_flag=0U;

    bool result = false;
    bool l_is_v6=false;

    NCM_LOG_FN_ENTRY("ncm_server_dns_add_server");
    NCM_COMMON_ASSERT( NULL != dnsAddress );

    if(AF_INET6 == dnsAddress->ss_family)
    {
        l_is_v6=true;
    }
    else
    {
        l_is_v6=false;
    }

    if(ADDRESS_PRIORITY_UNDEFINED == Address_priority)
    {
        address_prior = ADDRESS_PRIMARY;
    }
    else
    {
        address_prior = Address_priority;
    }

    created_list_flag=ncm_server_dns_get_list_type(l_is_v6, addressingType);
    if(LIST_TYPE_UNDEFINED == created_list_flag)
    {
        NCM_LOG_ERROR(("List type is undefined. The addressing type passed is undefined : Addressing Type: %#lx.",
                        addressingType));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        s_dns_list=ncm_server_dns_get_list(created_list_flag);
        if(NULL == s_dns_list)
        {
            NCM_LOG_ERROR(("List is undefined. "));
            s_dns_list=&s_dns_list_obj;
            s_dns_list=(SYSTEMUTIL_DLIST_List_t*)malloc(sizeof(SYSTEMUTIL_DLIST_List_t));
            s_dns_list_obj=SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
            goto CREATE;
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            NCM_LOG_ERROR(("vinay List is defined. "));
            if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == *s_dns_list)
            {
                /* Create the list */
                CREATE:
                ctx = ncm_server_main_get_context();
                if (ctx == NULL)
                {
                    NCM_LOG_INFO(("SYSTEMUTIL_CTX_Context is NULL."));
                    l_status = NCM_STATUS_INVALID_PARAMETER;
                }
                else
                {
                    NCM_LOG_INFO(("vinay SYSTEMUTIL_CTX_Context is not NULL."));
                    l_status = SYSTEMUTIL_DLIST_Create(
                            s_dns_list,
                            ctx,
                            MAX_LIST_LENGTH);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to create the DNS list: %#lx.",
                                        l_status));
                        l_status = NCM_STATUS_FAILURE;
                    }
                    else
                    {
                        NCM_LOG_ERROR(("vinay not Failed to create the DNS list: %#lx.",
                                        l_status));
                        result = ncm_server_dns_update_list_type(s_dns_list, created_list_flag);
                        if (!result)
                        {
                            NCM_LOG_ERROR(("Failed to update the DNS list type"));
                            l_status = NCM_STATUS_FAILURE;
                        }
                        else
                        {
                            NCM_LOG_ERROR(("vinay not Failed to update the DNS list type"));
                            dnsAddressnode = NCM_SERVER_ALLOC(sizeof(ncm_server_dns_address_node_t));
                            if(NULL == dnsAddressnode)
                            {
                                NCM_LOG_ERROR(("Failed to allocate memory"));
                                l_status = NCM_STATUS_FAILURE;
                            }
                            else
                            {
                                NCM_LOG_ERROR(("vinay not Failed to allocate memory"));
                                memcpy(&(dnsAddressnode->address), dnsAddress, sizeof(struct sockaddr_storage));
                                dnsAddressnode->addressingType = addressingType;
                                dnsAddressnode->Address_priority = address_prior;

                                l_status = SYSTEMUTIL_DLIST_NodeCreate(
                                        &l_node,
                                        ctx,
                                        dnsAddressnode);
                                if (!SYSTEM_STATUS_IS_OK(l_status))
                                {
                                    NCM_LOG_ERROR(("Failed to create the node: %#lx.",
                                                    l_status));
                                    l_status = NCM_STATUS_FAILURE;
                                    NCM_SERVER_FREE(dnsAddressnode);
                                    dnsAddressnode=NULL;
                                }
                                else
                                {
                                    NCM_LOG_ERROR(("vinay not Failed to create the node: %#lx.",
                                                    l_status));
                                    l_status = SYSTEMUTIL_DLIST_Append(*s_dns_list,l_node);
                                    if (!SYSTEM_STATUS_IS_OK(l_status))
                                    {
                                        NCM_LOG_ERROR(("Failed to insert the first node in the DNS list: %#lx.",
                                                        l_status));
                                        l_status = NCM_STATUS_FAILURE;
                                        NCM_SERVER_FREE(dnsAddressnode);
                                        dnsAddressnode=NULL;
                                    }
                                    else
                                    {
                                        NCM_LOG_ERROR(("vinay not Failed to insert the first node in the DNS list: %#lx.",
                                                        l_status));
                                    }
                                }
                            }
                        }
                    }
                }
            }
            else
            {
                NCM_LOG_ERROR(("vinay in else part, list already present"));
                dnsAddressnode = NCM_SERVER_ALLOC(sizeof(ncm_server_dns_address_node_t));
                if(NULL == dnsAddressnode)
                {
                    NCM_LOG_ERROR(("Failed to allocate memory"));
                    l_status = NCM_STATUS_FAILURE;
                }
                else
                {
                    NCM_LOG_ERROR(("vinay not Failed to allocate memory"));
                    memcpy(&(dnsAddressnode->address), dnsAddress, sizeof(struct sockaddr_storage));
                    dnsAddressnode->addressingType = addressingType;
                    dnsAddressnode->Address_priority = address_prior;

                    l_status = SYSTEMUTIL_DLIST_NodeCreate(
                            &l_node,
                            ctx,
                            dnsAddressnode);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to create the node: %#lx.",
                                        l_status));
                        l_status = NCM_STATUS_FAILURE;
                        NCM_SERVER_FREE(dnsAddressnode);
                        dnsAddressnode=NULL;
                    }
                    else
                    {
                        NCM_LOG_ERROR(("vinay not Failed to create the node: %#lx.",
                                        l_status));
                        l_status = SYSTEMUTIL_DLIST_IsFull(*s_dns_list,&result);
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to check if the list is full or not: %#lx.",
                                            l_status));
                            l_status = NCM_STATUS_FAILURE;
                            NCM_SERVER_FREE(dnsAddressnode);
                            dnsAddressnode=NULL;
                        }
                        else
                        {
                            NCM_LOG_ERROR(("vinay not Failed to check if the list is full or not: %#lx.",
                                            l_status));
                            if(result) /*List is full then remove the last node*/
                            {
                                l_status = SYSTEMUTIL_DLIST_RemoveLast(*s_dns_list ,&temp_dnsAddressnode);
                                if (!SYSTEM_STATUS_IS_OK(l_status))
                                {
                                    NCM_LOG_ERROR(("Failed to remove the last node. Status: %#lx.",
                                                    l_status));
                                    l_status = NCM_STATUS_FAILURE;
                                    NCM_SERVER_FREE(dnsAddressnode);
                                    dnsAddressnode=NULL;
                                }
                                else
                                {
                                    NCM_LOG_ERROR(("vinay not Failed to remove the last node. Status: %#lx.",
                                                    l_status));
                                    /*Destroy the last node*/

                                    data =(ncm_server_dns_address_node_t*) SYSTEMUTIL_DLIST_NodeGet(temp_dnsAddressnode);
                                    NCM_SERVER_FREE(data);
                                    data =NULL;
                                    l_status = SYSTEMUTIL_DLIST_NodeDestroy(temp_dnsAddressnode);
                                    if (!SYSTEM_STATUS_IS_OK(l_status))
                                    {
                                        NCM_LOG_ERROR(("Failed to destroy the last node. Possibility of a memory leak %#lx.",
                                                        l_status));
                                        l_status = NCM_STATUS_OK; /* OK as it should not stop the processing*/
                                    }

                                    p_start_dnsAddressnode = SYSTEMUTIL_DLIST_First(*s_dns_list);
                                    data =(ncm_server_dns_address_node_t*) SYSTEMUTIL_DLIST_NodeGet(p_start_dnsAddressnode);
                                    /* Now find the appropriate place for the new node depending on the addressing type */
                                    while( (NULL != p_start_dnsAddressnode ) &&
                                            (NULL != data) &&
                                            (dnsAddressnode->Address_priority >= ((ncm_server_dns_address_node_t*)(data))->Address_priority )
                                    )
                                    {
                                        p_start_dnsAddressnode = (SYSTEMUTIL_DLIST_Next(*s_dns_list, p_start_dnsAddressnode));
                                    }
                                    if(NULL == p_start_dnsAddressnode)
                                    {
                                        l_status = SYSTEMUTIL_DLIST_Append(*s_dns_list,l_node);
                                        if (!SYSTEM_STATUS_IS_OK(l_status))
                                        {
                                            NCM_LOG_ERROR(("Failed to insert the node in the end of the DNS list: %#lx.",
                                                            l_status));
                                            l_status = NCM_STATUS_FAILURE;
                                            NCM_SERVER_FREE(dnsAddressnode);
                                            dnsAddressnode=NULL;
                                        }
                                        else
                                        {
                                            NCM_LOG_ERROR(("vinay not Failed to insert the node in the end of the DNS list: %#lx.",
                                                            l_status));
                                        }
                                    }
                                    else
                                    {
                                        NCM_LOG_ERROR(("vinay p_start_dnsAddressnode != NULL"));
                                        l_status = SYSTEMUTIL_DLIST_InsertBefore(*s_dns_list,l_node, p_start_dnsAddressnode);
                                        if (!SYSTEM_STATUS_IS_OK(l_status))
                                        {
                                            NCM_LOG_ERROR(("Failed to insert the node in the beginning of its addressing type part in the list: %#lx.",
                                                            l_status));
                                            l_status = NCM_STATUS_FAILURE;
                                            NCM_SERVER_FREE(dnsAddressnode);
                                            dnsAddressnode=NULL;
                                        }
                                        else
                                        {
                                            NCM_LOG_ERROR(("vinay not Failed to insert the node in the beginning of its addressing type part in the list: %#lx.",
                                                            l_status));
                                        }
                                    }
                                }
                            }
                            else
                            {
                                p_start_dnsAddressnode = SYSTEMUTIL_DLIST_First(*s_dns_list);
                                data =(ncm_server_dns_address_node_t*) SYSTEMUTIL_DLIST_NodeGet(p_start_dnsAddressnode);
                                /* Now find the appropriate place for the new node depending on the addressing type */
                                while( (NULL != p_start_dnsAddressnode ) &&
                                        (NULL != data) &&
                                        (dnsAddressnode->Address_priority >= ((ncm_server_dns_address_node_t*)(data))->Address_priority )
                                )
                                {
                                    p_start_dnsAddressnode = (SYSTEMUTIL_DLIST_Next(*s_dns_list, p_start_dnsAddressnode));
                                }
                                if(NULL == p_start_dnsAddressnode)
                                {
                                    l_status = SYSTEMUTIL_DLIST_Append(*s_dns_list,l_node);
                                    if (!SYSTEM_STATUS_IS_OK(l_status))
                                    {
                                        NCM_LOG_ERROR(("Failed to insert the node in the end of the DNS list: %#lx.",
                                                        l_status));
                                        l_status = NCM_STATUS_FAILURE;
                                        NCM_SERVER_FREE(dnsAddressnode);
                                        dnsAddressnode=NULL;
                                    }
                                    else
                                    {
                                        NCM_LOG_ERROR(("vinay not Failed to insert the node in the end of the DNS list: %#lx.",
                                                        l_status));
                                    }
                                }
                                else
                                {
                                    NCM_LOG_ERROR(("vinay p_start_dnsAddressnode != NULL"));
                                    l_status = SYSTEMUTIL_DLIST_InsertBefore(*s_dns_list,l_node, p_start_dnsAddressnode);
                                    if (!SYSTEM_STATUS_IS_OK(l_status))
                                    {
                                        NCM_LOG_ERROR(("Failed to insert the node in the beginning of its addressing type part in the list: %#lx.",
                                                        l_status));
                                        l_status = NCM_STATUS_FAILURE;
                                        NCM_SERVER_FREE(dnsAddressnode);
                                        dnsAddressnode=NULL;
                                    }
                                    else
                                    {
                                        NCM_LOG_ERROR(("vinay not Failed to insert the node in the beginning of its addressing type part in the list: %#lx.",
                                                        l_status));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    if(NCM_STATUS_OK == l_status)
    {
        last_dns_change_applied = false;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_delete_server(
        const struct sockaddr_storage * dnsAddress,
        NCM_IF_AddressingType_t addressingType)
{

    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_dns_address_node_t dnsAddressnode;
    ncm_server_dns_address_node_t * p_dnsAddressnode= &dnsAddressnode;
    ncm_server_dns_address_node_t temp_dnsAddressnode;
    ncm_server_dns_address_node_t * p_start_dnsAddressnode = NULL;
    SYSTEMUTIL_DLIST_ListNode_t l_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    SYSTEMUTIL_CTX_Context ctx;
    bool l_is_v6=false;
    bool attempted_delete=false;
    SYSTEMUTIL_DLIST_List_t *s_dns_list=NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dns_delete_server");
    NCM_COMMON_ASSERT( NULL != dnsAddress );

    if(AF_INET6 == dnsAddress->ss_family)
    {
        l_is_v6=true;
    }
    else
    {
        l_is_v6=false;
    }

    memcpy(&dnsAddressnode.address, dnsAddress, sizeof(struct sockaddr_storage));
    dnsAddressnode.addressingType = addressingType;

    if (*s_dns_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("List do not exists: #lx.",
                        l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    else
    {
        p_start_dnsAddressnode = SYSTEMUTIL_DLIST_First(*s_dns_list);
        while(NULL != p_start_dnsAddressnode)
        {
            if ((p_start_dnsAddressnode->address.ss_family != dnsAddress->ss_family) ||
                    (p_start_dnsAddressnode->addressingType != addressingType))
            {
                p_start_dnsAddressnode = SYSTEMUTIL_DLIST_Next(*s_dns_list, p_start_dnsAddressnode);
            }
            else
            {
                if(l_is_v6)
                {
                    if( !(memcmp( &(((sockaddr_in6*)(dnsAddress))->sin6_addr), &(((sockaddr_in6*)(&(p_start_dnsAddressnode->address)))->sin6_addr) , sizeof(struct in6_addr))))
                    {
                        p_start_dnsAddressnode = SYSTEMUTIL_DLIST_Next(*s_dns_list, p_start_dnsAddressnode);
                    }
                    else
                    {
                        l_status = SYSTEMUTIL_DLIST_Remove(*s_dns_list, p_start_dnsAddressnode);
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to remove from the DNS list: %#lx.",
                                            l_status));
                            l_status = NCM_STATUS_FAILURE;
                        }
                        else
                        {
                            l_status = SYSTEMUTIL_DLIST_NodeDestroy(p_start_dnsAddressnode);
                            if (!SYSTEM_STATUS_IS_OK(l_status))
                            {
                                NCM_LOG_ERROR(("Failed to destroy the deleted node: %#lx.",
                                                l_status));
                                l_status = NCM_STATUS_FAILURE;
                            }
                        }
                        attempted_delete=true;
                        break;
                    }
                }
                else
                {
                    if( !(memcmp( &(((sockaddr_in*)(dnsAddress))->sin_addr), &(((sockaddr_in*)(&(p_start_dnsAddressnode->address)))->sin_addr) , sizeof(struct in_addr))))
                    {
                        p_start_dnsAddressnode = SYSTEMUTIL_DLIST_Next(*s_dns_list, p_start_dnsAddressnode);
                    }
                    else
                    {
                        l_status = SYSTEMUTIL_DLIST_Remove(*s_dns_list, p_start_dnsAddressnode);
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to remove from the DNS list: %#lx.",
                                            l_status));
                            l_status = NCM_STATUS_FAILURE;
                        }
                        else
                        {
                            l_status = SYSTEMUTIL_DLIST_NodeDestroy(p_start_dnsAddressnode);
                            if (!SYSTEM_STATUS_IS_OK(l_status))
                            {
                                NCM_LOG_ERROR(("Failed to destroy the deleted node: %#lx.",
                                                l_status));
                                l_status = NCM_STATUS_FAILURE;
                            }
                        }
                        attempted_delete=true;
                        break;
                    }
                }
            }
        }
        if(!attempted_delete)
        {
            NCM_LOG_WARN(("Failed to remove node from the DNS list as node doesnt exists"));
            l_status = NCM_STATUS_NO_EXIST;
        }
    }
    if(NCM_STATUS_OK == l_status)
    {
        last_dns_change_applied = false;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

bool ncm_server_dns_last_dns_change_applied()
{
    NCM_LOG_FN_ENTRY("ncm_server_dns_last_dns_change_applied");
    return last_dns_change_applied;
}

void ncm_server_dns_fill_address(struct sockaddr_storage *set_dnsAddresses,
        uint8_t *address_count,
        uint8_t *family_address_count,
        uint8_t addressing_type,
        uint8_t addressing_type_count,
        bool is_v6)
{
    uint16_t created_list_flag=LIST_TYPE_UNDEFINED;
    SYSTEMUTIL_DLIST_List_t *s_dns_list=NULL;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t p_start_dnsAddressnode = NULL;
    ncm_server_dns_address_node_t *data=NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dns_fill_address");

    NCM_COMMON_ASSERT( NULL != set_dnsAddresses );
    NCM_COMMON_ASSERT( NULL != address_count );
    NCM_COMMON_ASSERT( NULL != family_address_count );
    NCM_COMMON_ASSERT( NCM_ADDRESSING_TYPE_UNCONFIGURED != addressing_type );

    /*Vinay*/
    (void)sleep(2U);

    if( NULL != set_dnsAddresses )
    {
        if( 0U != *address_count )
        {
            if( 0U != *family_address_count )
            {
                created_list_flag=ncm_server_dns_get_list_type(is_v6, addressing_type);
                s_dns_list=ncm_server_dns_get_list(created_list_flag);
                if(NULL == s_dns_list)
                {
                    NCM_LOG_WARN(("List is undefined, goto next list. "));
                }
                else
                {
                    NCM_LOG_WARN(("vinay not List is undefined, goto next list. "));
                    if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == *s_dns_list)
                    {
                        NCM_LOG_WARN(("List is having illegal value, goto next list "));
                    }
                    else
                    {
                        bool result=false;
                        NCM_LOG_WARN(("vinay not List is having illegal value, goto next list "));

                        l_status = SYSTEMUTIL_DLIST_IsEmpty(*s_dns_list,&result);
                        if (!SYSTEM_STATUS_IS_OK(l_status))
                        {
                            NCM_LOG_ERROR(("Failed to check if the list is empty or not: %#lx.",
                                            l_status));
                            l_status = NCM_STATUS_FAILURE;
                        }
                        else
                        {
                            NCM_LOG_ERROR(("vinay not Failed to check if the list is empty or not: %#lx.",
                                            l_status));
                            if(result)
                            {
                                NCM_LOG_INFO(("List is empty, goto next list "));
                            }
                            else
                            {
                                NCM_LOG_INFO(("vinay not List is empty, goto next list "));
                                p_start_dnsAddressnode = SYSTEMUTIL_DLIST_First(*s_dns_list);
                                while( (NULL != p_start_dnsAddressnode)&&
                                        (*address_count > 0)&&
                                        (*family_address_count > 0)&&
                                        (addressing_type_count > 0)
                                )
                                {
                                    NCM_LOG_INFO(("vinay inside while "));
                                    data =(ncm_server_dns_address_node_t*) SYSTEMUTIL_DLIST_NodeGet(p_start_dnsAddressnode);
                                    if(data != NULL)
                                    {
                                        NCM_LOG_ERROR(("Data not available in the node"));
                                        l_status = NCM_STATUS_FAILURE;
                                    }
                                    else
                                    {
                                        NCM_LOG_ERROR(("vinay not Data not available in the node"));
                                        memcpy(set_dnsAddresses, &(data->address), sizeof(struct sockaddr_storage));
                                        p_start_dnsAddressnode=SYSTEMUTIL_DLIST_Next(*s_dns_list, p_start_dnsAddressnode);
                                        *address_count= *address_count-1;
                                        *family_address_count= *family_address_count-1;
                                        addressing_type_count--;
                                        if(*address_count > 0U)
                                        {
                                            set_dnsAddresses++;
                                        }
                                        else
                                        {
                                            NCM_LOG_ERROR(("vinay not *address_count > 0U"));
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    NCM_LOG_FN_EXIT(l_status);
}

SYSTEM_STATUS ncm_server_dns_set_server()
{

    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    struct sockaddr_storage set_dnsAddresses[NCM_MAX_DNS_ENTRIES];

    uint8_t v6_address_count=num_max_ipv6_address;
    uint8_t v4_address_count=num_max_ipv4_address;
    uint8_t address_count=max_address_count;
    bool l_is_v6 = false;
    NCM_LOG_FN_ENTRY("ncm_server_dns_set_server");

    if(AF_INET6 == address_family_priority)
    {
        l_is_v6 = true;
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[0][0], s_priority_matrix[0][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[1][0], s_priority_matrix[1][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[2][0], s_priority_matrix[2][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[3][0], s_priority_matrix[3][1], l_is_v6);
        l_is_v6 = false;
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[0][0], s_priority_matrix[0][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[1][0], s_priority_matrix[1][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[2][0], s_priority_matrix[2][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[3][0], s_priority_matrix[3][1], l_is_v6);
    }
    else
    {
        l_is_v6 = false;
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[0][0], s_priority_matrix[0][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[1][0], s_priority_matrix[1][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[2][0], s_priority_matrix[2][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v4_address_count, s_priority_matrix[3][0], s_priority_matrix[3][1], l_is_v6);
        l_is_v6 = true;
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[0][0], s_priority_matrix[0][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[1][0], s_priority_matrix[1][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[2][0], s_priority_matrix[2][1], l_is_v6);
        ncm_server_dns_fill_address(set_dnsAddresses, &address_count, &v6_address_count, s_priority_matrix[3][0], s_priority_matrix[3][1], l_is_v6);
    }

    l_status = ncm_server_xnet_dns_set_servers(set_dnsAddresses,
            max_address_count-address_count);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to set the DNS adresses in the resolve.conf file. status: %#lx.",
                        l_status));
        l_status = NCM_STATUS_FAILURE;
    }

    if(NCM_STATUS_OK == l_status)
    {
        last_dns_change_applied = true;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_get_servers(
        const struct sockaddr_storage * dnsAddresses,
        uint8_t * numAddresses)

{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dns_get_server");
    NCM_COMMON_ASSERT( NULL != dnsAddresses );

    /* Vinay to implement here the DNS servers list. */

    l_status=ncm_server_xnet_dns_get_servers(dnsAddresses,
            NCM_MAX_DNS_ENTRIES,
            numAddresses);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to get the DNS adresses from the file: %#lx.",
                        l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

void ncm_server_dns_set_IP_priority(sa_family_t IP_family)
{
    NCM_LOG_FN_ENTRY("ncm_server_dns_set_IP_priority");
    address_family_priority = IP_family;
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}

void ncm_server_dns_set_addressingType_priority(uint8_t type_priority1,
        uint8_t number_type_priority1,
        uint8_t type_priority2,
        uint8_t number_type_priority2,
        uint8_t type_priority3,
        uint8_t number_type_priority3,
        uint8_t type_priority4,
        uint8_t number_type_priority4
)
{
    NCM_LOG_FN_ENTRY("ncm_srever_dns_set_addressingType_priority");

    s_priority_matrix[0][0]=type_priority1;
    s_priority_matrix[0][1]=number_type_priority1;
    s_priority_matrix[1][0]=type_priority2;
    s_priority_matrix[1][1]=number_type_priority2;
    s_priority_matrix[2][0]=type_priority3;
    s_priority_matrix[2][1]=number_type_priority3;
    s_priority_matrix[3][0]=type_priority4;
    s_priority_matrix[3][1]=number_type_priority4;
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}

SYSTEM_STATUS ncm_server_dns_delete_server_by_IP_family_type(
        sa_family_t IP_family)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    bool l_is_v6=false;

    NCM_LOG_FN_ENTRY("ncm_server_dns_delete_server_by_IP_family_type");

    if(AF_INET6 == IP_family)
    {
        l_is_v6=true;
    }
    else
    {
        l_is_v6=false;
    }

    ncm_server_dns_delete_address(NCM_ADDRESSING_TYPE_AUTO_IP, l_is_v6);
    ncm_server_dns_delete_address(NCM_ADDRESSING_TYPE_DHCP, l_is_v6);
    ncm_server_dns_delete_address(NCM_ADDRESSING_TYPE_PPP, l_is_v6);
    ncm_server_dns_delete_address(NCM_ADDRESSING_TYPE_STATIC, l_is_v6);

    last_dns_change_applied = false;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}

SYSTEM_STATUS ncm_server_dns_delete_server_by_addressingType(
        sa_family_t addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    bool l_is_v6=false;

    NCM_LOG_FN_ENTRY("ncm_server_dns_delete_server_by_addressingType");

    l_is_v6=false;
    l_status = ncm_server_dns_delete_address(addressingType, l_is_v6);
    l_is_v6=true;
    l_status = ncm_server_dns_delete_address(addressingType, l_is_v6);

    last_dns_change_applied = false;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}

SYSTEM_STATUS ncm_server_dns_delete_address(uint8_t addressing_type ,bool is_v6)
{
    uint16_t created_list_flag=LIST_TYPE_UNDEFINED;
    SYSTEMUTIL_DLIST_List_t *s_dns_list=NULL;
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t p_start_dnsAddressnode = NULL;
    ncm_server_dns_address_node_t *data=NULL;

    NCM_LOG_FN_ENTRY("ncm_server_dns_delete_address");

    created_list_flag=ncm_server_dns_get_list_type(is_v6, addressing_type);
    s_dns_list=ncm_server_dns_get_list(created_list_flag);

    if(NULL == s_dns_list)
    {
        NCM_LOG_WARN(("List is undefined, goto next list. "));
    }
    else
    {
        if(SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE == *s_dns_list)
        {
            NCM_LOG_INFO(("List is having illegal value, goto next list "));
            l_status = NCM_STATUS_FAILURE;
        }
        else
        {
            bool result=false;

            l_status = SYSTEMUTIL_DLIST_IsEmpty(*s_dns_list,&result);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to check if the list is empty or not: %#lx.",
                                l_status));
                l_status = NCM_STATUS_FAILURE;
            }
            else
            {
                if(result)
                {
                    NCM_LOG_INFO(("List is already empty, no need to delete anything "));
                }
                else
                {
                    p_start_dnsAddressnode =SYSTEMUTIL_DLIST_First(*s_dns_list);
                    /* Now find the appropriate place for the new node depending on the addressing type */
                    while( NULL != p_start_dnsAddressnode )
                    {
                        data =(ncm_server_dns_address_node_t*) SYSTEMUTIL_DLIST_NodeGet(p_start_dnsAddressnode);
                        if(NULL != data)
                        {
                            NCM_SERVER_FREE(data);
                            data = NULL;
                        }
                        p_start_dnsAddressnode = SYSTEMUTIL_DLIST_Next(*s_dns_list, p_start_dnsAddressnode);
                    }

                    l_status = SYSTEMUTIL_DLIST_DestroyNodes(*s_dns_list);
                    if (!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        NCM_LOG_ERROR(("Failed to destroy the nodes of the list. Status: %#lx.",
                                        l_status));
                        l_status = NCM_STATUS_FAILURE;
                    }
                    else
                    {
                        NCM_LOG_INFO(("Emptying the list successfull"));
                    }
                }
            }
        }
    }

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to destroy the nodes of the list. Status:: %#lx.",
                        l_status));
        l_status = NCM_STATUS_FAILURE;
    }
    if(NCM_STATUS_OK == l_status)
    {
        last_dns_change_applied = false;
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_del_all_servers()
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dns_del_all_servers");

    memset(dnsAddress_AUTO, 0 ,NCM_MAX_DNS_ENTRIES*sizeof(struct sockaddr_storage));
    memset(dnsAddress_DHCPv4, 0 ,NCM_MAX_DNS_ENTRIES*sizeof(struct sockaddr_storage));
    memset(s_dnsAddress_DHCPv6, 0 ,NCM_MAX_DNS_ENTRIES*sizeof(struct sockaddr_storage));
    memset(dnsAddress_STATICv4, 0 ,NCM_MAX_DNS_ENTRIES*sizeof(struct sockaddr_storage));
    memset(dnsAddress_STATICv6, 0 ,NCM_MAX_DNS_ENTRIES*sizeof(struct sockaddr_storage));
    memset(dnsAddress_PPP, 0 ,NCM_MAX_DNS_ENTRIES*sizeof(struct sockaddr_storage));
    /* Now, update the resolv.conf using NETWORK_HELPER. */
    l_status = ncm_server_dns_update_xnet_server_list();

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif

SYSTEM_STATUS ncm_server_dns_del_server_by_addressing_type(
        uint8_t addressing_type)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dns_del_server_by_addressing_type");

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    if (NCM_ADDRESSING_TYPE_AUTO_IP == addressing_type)
    {
        memset(dnsAddress_AUTO, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else if (NCM_ADDRESSING_TYPE_DHCP == addressing_type)
    {
        memset(dnsAddress_DHCPv4, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
        memset(s_dnsAddress_DHCPv6, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else if (NCM_ADDRESSING_TYPE_STATIC == addressing_type)
    {
        memset(dnsAddress_STATICv4, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
        memset(dnsAddress_STATICv6, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else if (NCM_ADDRESSING_TYPE_PPP == addressing_type)
    {
        memset(dnsAddress_PPP, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else
    {
        NCM_LOG_ERROR(("Unknown addressing type: %#x", addressing_type));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* Now, update the resolv.conf using NETWORK_HELPER. */
    l_status = ncm_server_dns_update_xnet_server_list();

    Error:

    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_del_server_dhcp_by_addressing_family(
        sa_family_t address_family)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dns_del_server_dhcp_by_addressing_family");

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    if (AF_INET6 == address_family)
    {
        memset(s_dnsAddress_DHCPv6, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else if (AF_INET == address_family)
    {
        memset(dnsAddress_DHCPv4, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else
    {
        NCM_LOG_ERROR(("Unknown dhcp addressing family: %#x", address_family));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* Now, update the resolv.conf using NETWORK_HELPER. */
    l_status = ncm_server_dns_update_xnet_server_list();

    Error:

    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

static SYSTEM_STATUS ncm_server_dns_update_xnet_server_list(void)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint8_t l_num_of_left_entries = NCM_MAX_DNS_ENTRIES,
            l_num_of_addresses_to_fill = 0U, l_j = 0U;
    NCM_LOG_FN_ENTRY("ncm_server_dns_update_xnet_server_list");

    memset(s_final_dns_addresses, 0,
            NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));

    for (l_j = 0; l_j < 6U; ++l_j)
    {
        ncm_server_dns_set_value(s_final_dns_addresses, &l_num_of_left_entries,
                s_priority_matrix[s_ncm_dns_priority][l_j]);
        if (0U == l_num_of_left_entries)
        {
            break;
        }
    }
    /* Compute the number of addres to fill to NETWORK_HELPER. */
    l_num_of_addresses_to_fill = NCM_MAX_DNS_ENTRIES - l_num_of_left_entries;

    l_status = ncm_server_xnet_dns_set_servers(s_final_dns_addresses,
            l_num_of_addresses_to_fill);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(
                ("Failed to set the DNS addresses in the resolv.conf file. status: %#lx.", l_status));
        goto Error;
    }
    if (0U == l_num_of_addresses_to_fill)
    {
        (void) ncm_server_event_global_status_notify_dns_deleted();
    }
    else
    {
        (void) ncm_server_event_global_status_notify_dns_added();
    }

    Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_del_server_by_addressing_family(
        sa_family_t address_family)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dns_del_server_by_addressing_family");

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    if (AF_INET6 == address_family)
    {
        memset(dnsAddress_AUTO, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
        memset(s_dnsAddress_DHCPv6, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
        memset(dnsAddress_STATICv6, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else if (AF_INET == address_family)
    {
        memset(dnsAddress_DHCPv4, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
        memset(dnsAddress_STATICv4, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
        memset(dnsAddress_PPP, 0,
                NCM_MAX_DNS_ENTRIES * sizeof(struct sockaddr_storage));
    }
    else
    {
        NCM_LOG_ERROR(("Unknown address family: %#x.", address_family));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }

    /* Now, update the resolv.conf using NETWORK_HELPER. */
    l_status = ncm_server_dns_update_xnet_server_list();

    Error:

    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_get_servers(
        const struct sockaddr_storage * dnsAddresses, uint8_t * numAddresses)

{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_dns_get_server");
    NCM_COMMON_ASSERT( NULL != dnsAddresses );

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    l_status = ncm_server_xnet_dns_get_servers(dnsAddresses,
            NCM_MAX_DNS_ENTRIES, numAddresses);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(
                ("Failed to get the DNS adresses from the file: %#lx.", l_status));
    }

    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_set_priority(uint8_t priority_value)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_dns_set_priority");

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    if ((NCM_DNS_PRIORITY_IPv6_STATEFULL_PRIORITY != priority_value)
            && (NCM_DNS_PRIORITY_IPv6_STATELESS_PRIORITY != priority_value)
            && (NCM_DNS_PRIORITY_IPv4_PRIORITY != priority_value))
    {
        NCM_LOG_ERROR(("Invalid priority: %#x", priority_value));
        l_status = NCM_STATUS_INVALID_PARAMETER;
        goto Error;
    }
    s_ncm_dns_priority = priority_value;

    /* Now, update the resolv.conf using NETWORK_HELPER. */
    l_status = ncm_server_dns_update_xnet_server_list();

    Error:

    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_dns_servers_process(
        ncm_server_dns_servers_process_func_t func, void * user_ctx,
        uint32_t filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    uint32_t l_i = 0;

    NCM_LOG_FN_ENTRY("ncm_server_dns_servers_process");
    NCM_COMMON_ASSERT( NULL != func );

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    for (l_i = 0U;
            (l_i < NCM_MAX_DNS_ENTRIES)
                    && (s_final_dns_addresses[l_i].ss_family != 0U); l_i++)
    {
        if (ncm_server_address_match_filter_both_v4v6(
                &s_final_dns_addresses[l_i], s_final_dns_addressing_types[l_i],
                filter))
        {
            l_status = func(l_i, &s_final_dns_addresses[l_i], user_ctx);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                goto Error;
            }
        }
    }

    Error:

    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/* WP 1562.1 begin */

/*!
 * @brief alarm callback for timer on DNS server address fall
 *        the address originating the alarm fall will be removed
 *
 * @param[in] sched_hdl Handle on current scheduler (standard)
 * @pram [in] user_ctx  user context here pointer to current DNSEntry to remove
 * @param[in] intern_id   id of the current timer (standard)
 *
 * @retval none
 *
 */
static void ncm_server_dns_adress_server_lifetime_expire_cb(
        ncm_scheduler_handle_t *sched_hdl, void *user_ctx,
        ncm_server_scheduler_alarm_id intern_id)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_index, l_index_dest;

    NCM_LOG_FN_ENTRY("ncm_server_dns_adress_server_liftime_expire_cb");

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    /* find the related address by it's schedule id */
    l_index = 0;
    while (l_index < DNSENTRY_TAB_SIZE)
    {
        /* Is it the wanted alarm? */
        if (intern_id == s_AddressListWithLifetime[l_index].alarm_id)
        {
            /* The element has been found. BREAK */
            break;
        }
        /* It is not the good one, go to the next one. */
        l_index++;
    }

    if (DNSENTRY_TAB_SIZE <= l_index)
    {
        NCM_LOG_ERROR(("DNS adress AUTOCONF to release by timout NOT FOUND"));
        goto error;
    }

    /*  update the current list with schedule id  */
    memset(&s_AddressListWithLifetime[l_index],
            0,
            sizeof(s_AddressListWithLifetime[l_index]));

    NCM_LOG_INFO(("AUTOCONF DNS address removed by lifetime expiration"));


    /* then update the reference list (used for selection)  without lifetime */
     memset(&dnsAddress_AUTO[0],0,sizeof(dnsAddress_AUTO));
     for (l_index = 0, l_index_dest = 0; l_index < DNSENTRY_TAB_SIZE; l_index++)
     {
         if (!IS_ADDRESS_ZERO(&s_AddressListWithLifetime[l_index].address))
         {
             memcpy(&dnsAddress_AUTO[l_index_dest],
                     &s_AddressListWithLifetime[l_index],
                     sizeof(struct sockaddr_storage));
             l_index_dest++;
         }

     }

    /* Now, update the resolv.conf using NETWORK_HELPER. */
    l_status = ncm_server_dns_update_xnet_server_list();

    error:
    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);

}

/*!
 * @brief    verify that all addresses in provided list are AF_INET6
 *           non compliant addresses are zeroed
 *           mutex protection must be made by caller
 *
 *
 * @param[in,out]  NewdnsAddresses   tab of addresses with their associated lifetime
 *                                   the list with non IPv6 addresses zeroed
 *
 */
static void ncm_server_dns_new_server_list_type_verify(
        NCM_DNSEntryTab_tp newDnsAddresses, uint8_t nbDnsAdd)
{
    NCM_DNSEntry_tp l_newDnsAddresses;
    int l_index;

    NCM_LOG_FN_ENTRY("ncm_server_dns_new_server_list_type_verify");

    l_newDnsAddresses = (NCM_DNSEntry_tp)newDnsAddresses;

    for (l_index = 0; l_index < nbDnsAdd; l_index++)
    {
        if (AF_INET6 != l_newDnsAddresses[l_index].address.ss_family)
        {
            /* the address is not of type IPv6 thus remove it by set to 0 */
            memset(&l_newDnsAddresses[l_index], 0, sizeof(NCM_DNSEntry_t));

            NCM_LOG_WARN(
                    (" invalid address %i type in DSN server list", l_index));
        }
    }

    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}

/*!
 * @brief removal of addresses that are notified elapsed by event notification
 *        addresses are removed from received list and current list
 *
 * @see  ncm_server_dns_remove_elapsed_address_from_current_list
 *
 *
 * @param[in,out]  in    the list of DNS addresses received with the event
 *                 out   the list without addresses whose lifetime is 0
 *
 * @retval #NCM_STATUS_OK
 *
 */

static void ncm_server_dns_remove_elapsed_address_from_current_list(
        NCM_DNSEntryTab_tp newDnsAddresses, uint8_t nbDnsAdd)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_DNSEntry_tp l_newDnsAddresses;
    int l_index, l_index2;

    NCM_LOG_FN_ENTRY(" ncm_server_dns_remove_elapsed_address_from_current_list");

    l_newDnsAddresses = (NCM_DNSEntry_tp) newDnsAddresses;
    /* loop on the list */
    for (l_index = 0; l_index < nbDnsAdd; l_index++)
    {

        if ((0 == l_newDnsAddresses[l_index].lifetime)
                && (!IS_ADDRESS_ZERO(&l_newDnsAddresses[l_index].address)))
        {
            /*-----------------------*/
            /* new address to remove */
            /*-----------------------*/

            /* find it in current address list */
            l_index2 = 0;
            while ((l_index2 < DNSENTRY_TAB_SIZE)
                    && (!ARE_ADDRESSES_EQUAL(&l_newDnsAddresses[l_index].address,
                            &s_AddressListWithLifetime[l_index2].address)))
            {
                l_index2++;
            }
            if (l_index2 < DNSENTRY_TAB_SIZE)
            {
                /*-------------------------------------------*/
                /* address to remove founded in current list */
                /*-------------------------------------------*/

                /* remove timeout */
                l_status = ncm_server_main_scheduler_del_alarm(
                        s_AddressListWithLifetime[l_index2].alarm_id);

                /* remove address from current list */
                memset(&s_AddressListWithLifetime[l_index2], 0,
                        sizeof(NCM_DNSEntryWLifeTime_t));
                /* remove address from new list */
                memset(&l_newDnsAddresses[l_index], 0, sizeof(NCM_DNSEntry_t));

                if (!SYSTEM_STATUS_IS_OK(l_status))
                {
                    NCM_LOG_ERROR(
                            ("Failed to remove timout associated to address of index %i  ",l_index2));
                }
                NCM_LOG_INFO(("AUTOCONF DNS address removed of index %i",
                                            l_index2));

            }

        }/* end if address to remove */

    }/* end for */

    NCM_LOG_FN_EXIT(l_status);

}

/*!
 * @brief take into account the received address
 *        either update lifetime
 *        either insert it in current list if there is place enough
 *        either ignore it if current list is full
 *
 *        must be protect by mutex in caller function
 *
 * @param[in] new_address, pointer to the address to take into account
 *
 * @retval #NCM_STATUS_OK
 * @retval #NCM_STATUS_OVERFLOW  the current list is full
 *
 */
static SYSTEM_STATUS ncm_server_dns_update_one_address(
        NCM_DNSEntry_tp new_address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    int l_index = 0;
    NCM_LOG_FN_ENTRY("ncm_server_dns_update_one_address");

    /* find if this address is in the current DNS list */

    if ((IS_ADDRESS_ZERO(&new_address->address))
            || (0 == new_address->lifetime))
    {
        l_status = NCM_STATUS_INVALID_PARAMETER;
        NCM_LOG_ERROR(("address or lifetime is set to 0"));

        goto error;
    }

    /* search element in current address list */
    while (l_index < DNSENTRY_TAB_SIZE)
    {
        if (ARE_ADDRESSES_EQUAL(&new_address->address,&s_AddressListWithLifetime[l_index].address))
        {
            /* The element has found. Stop the loop. */
            break;
        }
        /* It is not the wanted element, go to next one */
        l_index++;
    }

    if (DNSENTRY_TAB_SIZE > l_index)
    {
        /*----------------------------------------------------------*/
        /* the corresponding address has been found in current list */
        /*----------------------------------------------------------*/

        /* update timer */
        l_status = ncm_server_main_scheduler_reschedule_alarm(
                new_address->lifetime * 1000U,
                s_AddressListWithLifetime[l_index].alarm_id);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            /* invalid entry clean it */
            memset(&s_AddressListWithLifetime[l_index], 0,
                    sizeof(NCM_DNSEntryWLifeTime_t));
            /* fail to reschedule consider the address as invalid*/
            NCM_LOG_ERROR(
                    ("Failed to remove timout associated to address of index %i  ",l_index));
            goto error;

        }
        NCM_LOG_INFO(("Update timout associated to address of index %i new lifetime: %i ",
                l_index,
                new_address->lifetime));
    }
    else
    {
        /*-------------------------------------------------------*/
        /* new address not present in current list try to insert */
        /*-------------------------------------------------------*/
        l_index = 0;
        /* search the last element in current address list */
        while (l_index < DNSENTRY_TAB_SIZE)
        {
            if (IS_ADDRESS_ZERO(&s_AddressListWithLifetime[l_index].address))
            {
                /* The last element has found. */
                break;
            }
            /* Not the last one, go to next one */
            l_index++;
        }

        if (DNSENTRY_TAB_SIZE <= l_index)
        {
            l_status = NCM_STATUS_OVERFLOW;
            NCM_LOG_WARN(("Failed to add an new address, current list full"));

            goto error;
        }

        /* a free current address has been found create the entry */
        memcpy(&s_AddressListWithLifetime[l_index].address,
                &new_address->address, sizeof(struct sockaddr_storage));

        /* set timer */
        l_status = ncm_server_main_scheduler_add_alarm(
                new_address->lifetime * 1000U,
                ncm_server_dns_adress_server_lifetime_expire_cb,
                0, NULL,
                &s_AddressListWithLifetime[l_index].alarm_id);

        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            /* invalid entry clean it */
            memset(&s_AddressListWithLifetime[l_index], 0,
                    sizeof(NCM_DNSEntryWLifeTime_t));
            /* fail to reschedule consider the address as invalid*/
            NCM_LOG_ERROR(
                    ("Failed to add timer associated to address of index %i  ",l_index));
            goto error;

        }
        NCM_LOG_INFO(("New AUTOCONF DNS address added of index %i and lifetime %i",
                        l_index,
                        new_address->lifetime));


    }/* if :address not present in current list */

    error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;

}

/*!
 *
 * @brief update NCM DNS server list
 *        updated list is declared as static
 *
 * @param[in] NewdnsAddresses  the list of DNS addresses received with the event
 *
 * @retval #NCM_STATUS_OK
 */
SYSTEM_STATUS ncm_server_autoconf_dns_received_ex_server(
        NCM_DNSEntryTab_tp newDnsAddresses, uint8_t nbDnsAdd)

{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_DNSEntry_tp l_newDnsAddresses;
    int l_index,l_index_dest;

    NCM_LOG_FN_ENTRY("ncm_server_autoconf_dns_received_ex_server");

    l_newDnsAddresses = (NCM_DNSEntry_tp) newDnsAddresses;

    NCM_COMMON_LOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

     /* verify the type of new DNS address List */
    ncm_server_dns_new_server_list_type_verify(newDnsAddresses, nbDnsAdd);

    /* First we seek new addresses with zeroed lifetime to remove they from current list*/
    ncm_server_dns_remove_elapsed_address_from_current_list(newDnsAddresses,
            nbDnsAdd);

    /* update current list */
    for (l_index = 0; l_index < nbDnsAdd; l_index++)
    {

        if (!IS_ADDRESS_ZERO(&l_newDnsAddresses[l_index].address))
        {
            l_status = ncm_server_dns_update_one_address(
                    &l_newDnsAddresses[l_index]);
        }
        /* address has not been updated, no more try*/
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_INFO(
                    ("one DNS server address not incorporated in NCM DNS server list"));
        }
        /* not necessary, but for coherence */
        memset(&l_newDnsAddresses[l_index], 0, sizeof(NCM_DNSEntry_t));

        l_status = NCM_STATUS_OK;
    }


    /* then update the reference list (used for selection)  without lifetime */
    memset(&dnsAddress_AUTO[0],0,sizeof(dnsAddress_AUTO));
    for (l_index = 0, l_index_dest = 0; l_index < DNSENTRY_TAB_SIZE; l_index++)
    {
        if (!IS_ADDRESS_ZERO(&s_AddressListWithLifetime[l_index].address))
        {
            memcpy(&dnsAddress_AUTO[l_index_dest],
                    &s_AddressListWithLifetime[l_index],
                    sizeof(struct sockaddr_storage));
            l_index_dest++;
        }
    }

    /* Now, update the resolv.conf using NETWORK_HELPER. */
    l_status = ncm_server_dns_update_xnet_server_list();

    NCM_COMMON_UNLOCK_MUTEX(&s_dns_mutex, NCM_DNS_MUTEX_STR);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/* WP 1562.1 end */
