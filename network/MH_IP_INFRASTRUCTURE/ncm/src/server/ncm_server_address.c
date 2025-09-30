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

#include <errno.h>
#include <string.h>
#include <nds/xnet.h>

#include <ncm.h>
#include <ncm_types.h>

#include <ncm_network_config.h>
#include <ncm_config_file.h>
#include <ncm_server_util.h>
#include <ncm_server_address.h>
#include <ncm_server_ip.h>
#include <ncm_server_main.h>  /* For ncm_server_main_find_interface_status_by_name */
#include <ncm_server_xnet_ip.h>


/***************************************************************************
 *          Structures
 ***************************************************************************/

struct ncm_server_address_apply_list_context {
    const ncm_server_conf_address_list_t * current_conf_list;
    ncm_server_conf_address_list_t       * current_status_list;
    NCM_IF_Name_t if_name;
    SYSTEM_STATUS status;
    const SYSTEMUTIL_CTX_Context         * ctx;
};

struct ncm_server_conf_address_count_context {
    SYSTEM_STATUS   status;
    uint32_t        filter;
    uint32_t        count;
};


typedef struct ncm_server_conf_address_compare_addressing_type_ctx {
    NCM_IF_AddressingType_t         addressingType;
    uint32_t                        filter;
} ncm_server_conf_address_compare_addressing_type_ctx_t;



/***************************************************************************
 *          Static variables
 ***************************************************************************/

static ncm_server_allocator_t s_ncm_server_address_allocator;


/*! @brief  Available address config handle. */
static NCM_IP_AddressHandle_t s_address_available_hdle = 1U;

#define NCM_CONF_ADDRESS_STATIC_HANDLE_FLAG     (0x80000000U)   /*<! @brief  Bit flag to indicate this handle is in static conf. */



/***************************************************************************
 *          Macros
 ***************************************************************************/

#define NCM_SERVER_ADDRESS_GET_BY_HANDLE_GOTO_ERROR( address_conf, address_list, address_handle)    \
    do {                                                            \
        address_conf = ncm_server_conf_address_search_by_handle(    \
                address_list,                                       \
                address_handle);                                    \
        if (NULL == address_conf)                                   \
        {                                                           \
            NCM_LOG_INFO(("No such address config with handle %#x found.",  \
                    address_handle));                               \
            l_status = NCM_STATUS_NO_EXIST;                         \
            goto Error;                                             \
        }                                                           \
    } while (0)


/*! @brief  This macro convert a struct sockaddr_storage into a NCM_IF_Address_t. */
#define NCM_SERVER_ADDRESS_SOCKADDR_TO_IF_ADDR( if_addr, sock_addr, sock_addr_prefixlen )   \
    do {                                                                        \
        memset((if_addr), 0, sizeof(*(if_addr)));                               \
        memcpy(&((if_addr)->address), (sock_addr), sizeof((if_addr)->address)); \
        (if_addr)->prefixLength = sock_addr_prefixlen;                          \
    } while (0)


/*
 * STATIC FUNCTION DECLARATIONS
 */
static SYSTEM_STATUS ncm_server_address_check(
        const NCM_IF_Address_t * address);

static void ncm_server_address_systemutil_add(
        SYSTEMUTIL_DLIST_List_t interface_list,
        SYSTEMUTIL_DLIST_ListNode_t interface_node,
        void *context);

static void ncm_server_address_systemutil_delete(
        SYSTEMUTIL_DLIST_List_t address_list,
        SYSTEMUTIL_DLIST_ListNode_t address_node,
        void *context);

int32_t ncm_server_address_systemutil_compare(
        const void *candidate,
        const void *key);

void ncm_translate_prefix_to_netmask(const uint32_t mask, const struct in_addr *sin_addr);

static bool ncm_server_address_free_if_match(
                SYSTEMUTIL_DLIST_ListNode_t node_to_check,
                void *user_data,
                uint32_t filter);

/*
 *  STATIC FUNCTION IMPLEMENTATIONS
 */

static SYSTEM_STATUS ncm_server_conf_address_alloc(
        ncm_server_conf_address_t    ** addr_conf)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_conf_address_alloc"));

    l_status = ncm_server_alloc_element(
            &s_ncm_server_address_allocator,
            addr_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the address config: %#x.",
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Allocate an address config and initialise it. */
SYSTEM_STATUS ncm_server_conf_address_alloc_and_init(
        ncm_server_conf_address_t    ** addr_conf,
        NCM_IF_AddressingType_t         addressingType)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;

    NCM_LOG_FN_ENTRY(("ncm_server_conf_address_alloc_and_init"));

    l_status = ncm_server_conf_address_alloc(&l_address_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        goto Error;
    }

    /* Fill the address config and allocate an handle. */
    memset(l_address_conf, 0, sizeof(ncm_server_conf_address_t));
    l_address_conf->state = NCM_ADDRESS_STATE_UNDEF;
    l_address_conf->addressingType = addressingType;
    l_address_conf->addressHandle = s_address_available_hdle++;

    if (NCM_ADDRESSING_TYPE_STATIC == addressingType)
    {
        /* If this is an address in static conf, flag it. */
        l_address_conf->addressHandle |= NCM_CONF_ADDRESS_STATIC_HANDLE_FLAG;
    }
    NCM_LOG_INFO(("Allocated address with handle %#x.", l_address_conf->addressHandle));

Error:
    *addr_conf = l_address_conf;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*! @brief  Free an address config and erase the pointer. */
void ncm_server_conf_address_free(
        ncm_server_conf_address_t  ** addr_conf)
{
    NCM_LOG_FN_ENTRY(("ncm_server_conf_address_free"));
    NCM_COMMON_ASSERT(NULL != addr_conf);

    NCM_LOG_INFO(("Freeing address config with handle %#x.", (*addr_conf)->addressHandle));

    ncm_server_free_element(
            &s_ncm_server_address_allocator,
            addr_conf);

    NCM_LOG_FN_EXIT(*addr_conf);
}


static void ncm_server_address_systemutil_add(
        SYSTEMUTIL_DLIST_List_t address_list,
        SYSTEMUTIL_DLIST_ListNode_t address_node,
        void *context)
{
    struct ncm_server_address_apply_list_context *l_ctx = context;

    NCM_LOG_FN_ENTRY(("ncm_server_address_systemutil_add"));

    NCM_COMMON_ASSERT(address_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE);
    NCM_COMMON_ASSERT(address_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE);

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        ncm_server_conf_address_t * l_address_conf = SYSTEMUTIL_DLIST_NodeGet(address_node);

        if (l_address_conf == NULL)
        {
            l_ctx->status = NCM_STATUS_FAILURE;
            NCM_LOG_ERROR(("Failed to get the address from the node."));
        }
        else
        {
            /* Try to find the address in the list of old addresses */
            ncm_server_conf_address_t *l_current_addr = NULL;
            if (NULL != l_ctx->current_conf_list)
            {
                l_current_addr = ncm_server_conf_address_search_by_value(
                            (*l_ctx->current_conf_list),
                            &(l_address_conf->address));
            }
            if (NULL == l_current_addr)
            {
                /*
                 * The address doesn't exist in the running conf,
                 * so that we have to add it.
                 */
                NCM_LOG_INFO(("sess:%#x, p->status_list:%#x, if_name:\"%s\", p->ctx: %#x", NCM_SESSION_ILLEGAL_HANDLE,
                        l_ctx->current_status_list, l_ctx->if_name, l_ctx->ctx));
                l_ctx->status = ncm_server_ip_add_address(
                        *ncm_server_main_get_interface_status_list(),
                        l_ctx->if_name,
                        l_address_conf,
                        l_ctx->ctx);
            }
        }
    }

    /* MISRA */
    (void)address_list;

    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


static void ncm_server_address_systemutil_delete(
        SYSTEMUTIL_DLIST_List_t address_list,
        SYSTEMUTIL_DLIST_ListNode_t address_node,
        void *context)
{
    struct ncm_server_address_apply_list_context *l_ctx = context;

    NCM_LOG_FN_ENTRY("ncm_server_address_systemutil_delete");

    NCM_COMMON_ASSERT(address_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE);
    NCM_COMMON_ASSERT(address_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE);

    if ((context != NULL) &&
        (SYSTEM_STATUS_IS_OK(l_ctx->status)))
    {
        ncm_server_conf_address_t * l_address_conf = SYSTEMUTIL_DLIST_NodeGet(address_node);

        if (l_address_conf == NULL)
        {
            l_ctx->status = NCM_STATUS_FAILURE;
            NCM_LOG_ERROR(("Failed to get the address from the node."));
        }
        else
        {
            /* Try to find the address in the list of new addresses */
            ncm_server_conf_address_t *l_new_addr = NULL;
            
            if (NULL != l_ctx->current_conf_list)
            {
                l_new_addr = ncm_server_conf_address_search_by_value(
                    (*l_ctx->current_conf_list),
                    &(l_address_conf->address));
            }
            if (NULL == l_new_addr)
            {
                /*
                 * The address doesn't exist in the conf to apply,
                 * so that we have to delete it.
                 */
                NCM_LOG_INFO(("sess:%#x, p->status_list:%#x, if_name:\"%s\"", NCM_SESSION_ILLEGAL_HANDLE,
                        l_ctx->current_status_list, l_ctx->if_name));
                l_ctx->status = ncm_server_ip_del_address(
                        *ncm_server_main_get_interface_status_list(),
                        l_ctx->if_name,
                        l_address_conf);
            }
        }
    }

    /* MISRA */
    (void)address_list;

    NCM_LOG_FN_EXIT(l_ctx->status);
    return;
}


static SYSTEM_STATUS ncm_server_address_check(
        const NCM_IF_Address_t * address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ncm_server_address_check");

    l_status = ncm_server_util_check_sockaddr_storage(&(address->address), false);
    if ((SYSTEM_STATUS_IS_OK(l_status)) &&
        (address->destination.ss_family != (sa_family_t)0))
    {
        if (address->destination.ss_family != address->address.ss_family)
        {
            NCM_LOG_ERROR(("The address and the destination have not the same family protocol."));
            l_status = NCM_STATUS_INVALID_PARAMETER;
        }
        else
        {
            l_status = ncm_server_util_check_sockaddr_storage(&(address->destination), true);
        }
    }
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        switch (address->address.ss_family)
        {
            case AF_INET:
            {
                if (address->prefixLength > (uint32_t)32)
                {
                    NCM_LOG_ERROR(("Invalid prefix length (%lu > 32).", address->prefixLength));
                    l_status = NCM_STATUS_INVALID_PARAMETER;
                }

                if (ncm_server_address_v4_is_subnet_broadcast(
                        &address->address, address->prefixLength))
                {
                    NCM_LOG_ERROR(("This is the broadcast address."));
                    l_status = NCM_STATUS_INVALID_PARAMETER;
                }
                break;
            }
#ifdef NCM_IPv6
            case AF_INET6:
            {
                if (address->prefixLength > (uint32_t)128)
                {
                    NCM_LOG_ERROR(("Invalid prefix length (%lu > 128).", address->prefixLength));
                    l_status = NCM_STATUS_INVALID_PARAMETER;
                }
                break;
            }
#endif /* NCM_IPv6 */
            default:
            {
                l_status = NCM_STATUS_INVALID_PARAMETER;
                break;
            }
        }
    }

    return l_status;
}


/*! @brief  Freeing function for address config list processing. */
static void ncm_server_conf_address_list_free_func(
        SYSTEMUTIL_DLIST_List_t     list,
        SYSTEMUTIL_DLIST_ListNode_t node,
        void                      * context)
{
    ncm_server_conf_address_t * l_address_conf = NULL;

    DIAG_DECLARE_FUNCTION("ncm_server_conf_address_list_free_func");

    /* Get the stored pointer of the node */
    l_address_conf = (ncm_server_conf_address_t *)SYSTEMUTIL_DLIST_NodeGet(node);
    if (l_address_conf != NULL)
    {
        ncm_server_conf_address_free(&l_address_conf);
    }

    /* Erase the stored pointer from the node */
    (void)SYSTEMUTIL_DLIST_NodePut(node, NULL);

    return;
}



static bool ncm_server_address_free_if_match(
                SYSTEMUTIL_DLIST_ListNode_t node_to_check,
                void *user_data,
                uint32_t filter)
{
    bool l_ret = false;
    ncm_server_conf_address_t *l_conf_address = (ncm_server_conf_address_t *)SYSTEMUTIL_DLIST_NodeGet(node_to_check);

    DIAG_DECLARE_FUNCTION("ncm_server_address_free_if_match");
    NCM_COMMON_ASSERT( NULL != l_conf_address );

    l_ret = ncm_server_conf_address_match_filter(l_conf_address, filter);
    if (l_ret)
    {
        NCM_LOG_INFO(("The following address matches so it is being removed:"));
        NCM_COMMON_DISPLAY_ADDRESS(&(l_conf_address->address), INFO );

        ncm_server_conf_address_free(&l_conf_address);
        (void)SYSTEMUTIL_DLIST_NodePut(node_to_check, NULL);
    }
    else
    {
        NCM_LOG_INFO(("The following address does NOT match so it is kept:"));
        NCM_COMMON_DISPLAY_ADDRESS(&(l_conf_address->address), INFO );
    }

    return l_ret;
}


/***************************************************************************
 *          Public functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_address_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_address_allocator_create"));

#ifdef NCM_DEBUG_MEMORY
    NCM_LOG_INFO(("sizeof(ncm_server_conf_address_t)=%u.", sizeof(ncm_server_conf_address_t)));
    NCM_LOG_INFO(("sizeof(XNetIpAddress)=%u.", sizeof(XNetIpAddress)));
#endif /* NCM_DEBUG_MEMORY */

    l_status = ncm_server_allocator_create(
            &s_ncm_server_address_allocator,
            memory_pool,
            max_instance,
            sizeof(ncm_server_conf_address_t),
            "ncm_server_conf_address_t");

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_address_allocator_destroy(void)
{
    SYSTEM_STATUS       l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY(("ncm_server_address_allocator_destroy"));

    l_status = ncm_server_allocator_destroy(
            &s_ncm_server_address_allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


int32_t ncm_server_address_systemutil_compare(
        const void *candidate,
        const void *key)
{
    int32_t l_ret = -1;
    NCM_LOG_FN_ENTRY("ncm_server_address_systemutil_compare");

    if ((candidate != NULL) &&
        (key != NULL))
    {
        ncm_server_conf_address_t *l_candidate = (ncm_server_conf_address_t*)candidate;
        NCM_IF_Address_t *l_cddt = &(l_candidate->address);
        NCM_IF_Address_t *l_ref = (NCM_IF_Address_t *)key;
#ifdef NCM_DEBUG
        NCM_LOG_INFO(("Compare the following address (handle %#x):", l_candidate->addressHandle));
        NCM_COMMON_DISPLAY_ADDRESS(l_cddt , INFO);
        NCM_LOG_INFO(("with the reference one:"));
        NCM_COMMON_DISPLAY_ADDRESS(l_ref , INFO);
#endif

        if (l_cddt->prefixLength == l_ref->prefixLength)
        {
            if (l_cddt->address.ss_family == l_ref->address.ss_family)
            {
                if (l_cddt->address.ss_family == (sa_family_t)AF_INET)
                {
                    struct sockaddr_in *l_sin1 = (struct sockaddr_in *)(void *)&(l_cddt->address);
                    struct sockaddr_in *l_sin2 = (struct sockaddr_in *)(void *)&(l_ref->address);

                    l_ret = (int32_t)memcmp(&(l_sin1->sin_addr),
                                            &(l_sin2->sin_addr),
                                            sizeof(l_sin1->sin_addr));
                }
                else if (l_cddt->address.ss_family == (sa_family_t)AF_INET6)
                {
                    struct sockaddr_in6 *l_sin1 = (struct sockaddr_in6 *)(void *)&(l_cddt->address);
                    struct sockaddr_in6 *l_sin2 = (struct sockaddr_in6 *)(void *)&(l_ref->address);

                    l_ret = (int32_t)memcmp(&(l_sin1->sin6_addr),
                                            &(l_sin2->sin6_addr),
                                            sizeof(l_sin1->sin6_addr));
                }
                else
                {
                    NCM_LOG_ERROR(("Protocol not supported."));
                }
            }
        }
    }
#ifndef DIAG_RELEASE
    else
    {
        if (candidate == NULL)
        {
            NCM_LOG_INFO(("\"candidate\" is NULL so that the comparison fails."));
        }
        if (key == NULL)
        {
            NCM_LOG_INFO(("\"key\" is NULL so that the comparison fails."));
        }
    }
#endif /* DIAG_RELEASE */

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


/*! @brief  Processing list function to compare the address config handle. */
static int32_t ncm_server_conf_address_systemutil_compare_handle(
        const void *candidate,
        const void *key)
{
    int32_t l_ret = -1;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_systemutil_compare_handle");

    if ((candidate != NULL) &&
        (key != NULL))
    {
        ncm_server_conf_address_t *l_candidate = (ncm_server_conf_address_t*)candidate;
        NCM_IP_AddressHandle_t l_key = (NCM_IP_AddressHandle_t)key;

#ifdef NCM_DEBUG
        NCM_LOG_INFO(("Compare the address handle %#x", l_candidate->addressHandle));
        NCM_LOG_INFO(("with the reference one %#x", l_key));
#endif

        l_ret = (l_candidate->addressHandle == l_key) ? 0 : -1;
    }
#ifndef DIAG_RELEASE
    else
    {
        if (candidate == NULL)
        {
            NCM_LOG_INFO(("\"candidate\" is NULL so that the comparison fails."));
        }
        if (key == NULL)
        {
            NCM_LOG_INFO(("\"key\" is NULL so that the comparison fails."));
        }
    }
#endif /* DIAG_RELEASE */

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}


#ifdef NCM_UNSUSED
/*! @brief  Processing list function to compare the address config addressing type. */
static int32_t ncm_server_conf_address_systemutil_compare_addressing_type(
        const void *candidate,
        const void *key)
{
    int32_t l_ret = -1;
    ncm_server_conf_address_t * l_candidate = (ncm_server_conf_address_t *)candidate;
    ncm_server_conf_address_compare_addressing_type_ctx_t * l_key =
            (ncm_server_conf_address_compare_addressing_type_ctx_t *)key;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_systemutil_compare_addressing_type");
    NCM_COMMON_ASSERT( NULL != candidate );
    NCM_COMMON_ASSERT( NULL != key );


    if (ncm_server_conf_address_match_filter(l_candidate, l_key->filter))
    {
        l_ret = (l_candidate->addressingType == l_key->addressingType) ? 0 : -1;
    }

    NCM_LOG_FN_EXIT(l_ret);
    return l_ret;
}
#endif


/****************************************/
/* Functions to translate a uint8_t     */
/* into a struct in_addr.               */
/* Only IPv4 addresses are supported.   */
/* We presume that mask is less or      */
/* equal to 32.                         */
/****************************************/
void ncm_translate_prefix_to_netmask(const uint32_t mask, const struct in_addr *sin_addr)
{
    uint32_t l_i = 0U;
    /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
    unsigned char *l_p = (unsigned char *)sin_addr;
    /*lint -restore */

    NCM_LOG_FN_ENTRY(("translate_prefix_to_netmask"));

    memset(l_p, 0, sizeof(struct in_addr));
    for (l_i = 0U; l_i < ((mask)/8U); l_i++)
    {
        l_p[l_i] = 0xffU;
    }
    if (mask % 8U)
    {
        l_p[l_i] = (unsigned char)((0xff00U >> (mask % 8U)) & 0xffU);
    }
    NCM_LOG_FN_EXIT(NCM_STATUS_OK);
}

SYSTEM_STATUS ncm_server_address_add_apply_step(
        const ncm_server_conf_address_list_t    * new_address_list,
        const ncm_server_conf_address_list_t    * current_address_list,
        ncm_server_status_address_list_t        * status_address_list,
        const NCM_IF_Name_t                       interface_name,
        const SYSTEMUTIL_CTX_Context            * ctx)
{
    SYSTEM_STATUS l_return = NCM_STATUS_OK;
    struct ncm_server_address_apply_list_context l_address_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_address_add_apply_step");

    NCM_COMMON_ASSERT( NULL != new_address_list );

    memset(&l_address_ctx, 0, sizeof(l_address_ctx));
    l_address_ctx.status = NCM_STATUS_OK;
    if (*new_address_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        l_address_ctx.current_conf_list = current_address_list;
        l_address_ctx.current_status_list = status_address_list;
        l_address_ctx.ctx = ctx;
        (void)strncpy(l_address_ctx.if_name,
                      interface_name,
                      sizeof(l_address_ctx.if_name));
        l_return = SYSTEMUTIL_DLIST_Process(
                *new_address_list,
                &l_address_ctx,
                ncm_server_address_systemutil_add);
    }
    if (SYSTEM_STATUS_IS_OK(l_return))
    {
        l_return = l_address_ctx.status;
        if (!SYSTEM_STATUS_IS_OK(l_return))
        {
            NCM_LOG_ERROR(("Failed to apply the address change "
                        "of the interface \"%s\": %#x.",
                        interface_name, l_return));
    }
    else
    {
        NCM_LOG_INFO(("Applying the address change "
                    "of the interface \"%s\" has succeeded.",
                    interface_name));
        }
    }
    else
    {
        l_return = ncm_server_util_convert_systemutil_status(l_return);
        NCM_LOG_ERROR(("Failed to apply the address change "
                    "of the interface \"%s\": %#x.",
                    interface_name, l_return));
    }

    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}

SYSTEM_STATUS ncm_server_address_del_apply_step(
        const ncm_server_conf_address_list_t    * current_address_list,
        const ncm_server_conf_address_list_t    * new_address_list,
        ncm_server_status_address_list_t        * status_address_list,
        const NCM_IF_Name_t                       interface_name,
        const SYSTEMUTIL_CTX_Context            * ctx)
{
    SYSTEM_STATUS l_return = NCM_STATUS_OK;
    struct ncm_server_address_apply_list_context l_address_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_address_del_apply_step");

    NCM_COMMON_ASSERT( NULL != current_address_list );

    memset(&l_address_ctx, 0, sizeof(l_address_ctx));
    l_address_ctx.status = NCM_STATUS_OK;
    if ((*current_address_list) != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        l_address_ctx.current_conf_list = new_address_list;
        l_address_ctx.current_status_list = status_address_list;
        l_address_ctx.ctx = ctx;
        (void)strncpy(l_address_ctx.if_name,
                      interface_name,
                      sizeof(l_address_ctx.if_name));
        l_return = SYSTEMUTIL_DLIST_Process(
                (*current_address_list),
            &l_address_ctx,
            ncm_server_address_systemutil_delete);
    }
    if (SYSTEM_STATUS_IS_OK(l_return))
    {
        l_return = l_address_ctx.status;
        if (!SYSTEM_STATUS_IS_OK(l_return))
        {
            NCM_LOG_ERROR(("Failed to apply the address deletion "
                        "of the interface \"%s\": %#x.",
                        interface_name, l_return));
    }
    else
    {
        NCM_LOG_INFO(("Applying the address deletion "
                      "of the interface \"%s\" has succeeded.",
                      interface_name));
        }
    }
    else
    {
        l_return = ncm_server_util_convert_systemutil_status(l_return);
        NCM_LOG_ERROR(("Failed to apply the address deletion "
                    "of the interface \"%s\": %#x.",
                    interface_name, l_return));
    }

    NCM_LOG_FN_EXIT(l_return);
    return l_return;
}

SYSTEM_STATUS ncm_server_address_add(
        ncm_server_conf_address_list_t * address_list,
        SYSTEMUTIL_CTX_Context      ctx,
        const NCM_IF_Address_t    * address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_IP_AddressHandle_t l_address_handle = NCM_IP_ADDRESS_ILLEGAL_HANDLE;
    ncm_server_conf_address_t * l_address_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_address_add");

    NCM_COMMON_ASSERT( NULL != address_list );
    NCM_COMMON_ASSERT( NULL != address );

#if 0
    l_status = ncm_server_conf_address_add(
            address_list,
            address,
            &l_address_handle,
            ctx);
#else

    /* Check the validity of the address. */
    l_status = ncm_server_address_check(address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Invalid address."));
        goto Error;
    }

    l_status = ncm_server_conf_address_create(
            address_list,
            NCM_ADDRESSING_TYPE_STATIC,
            &l_address_handle,
            &l_address_conf,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error when creating the address config: %#x.", l_status));
        goto Error;
    }

    /* Set the address. Use this function as there are additional checks. */
    l_status = ncm_server_conf_address_set_by_handle(
            *address_list,
            l_address_handle,
            &address->address,
            address->prefixLength);

    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error setting the address: %#x.", l_status));
        goto Error;
    }

    /* Copy the address including the destination. */
    if (0 == address->destination.ss_family)
    {
        memcpy(&l_address_conf->address.destination, &address->destination, sizeof(l_address_conf->address.destination));
    }

    /* Set the address value. */
    /*l_status = ncm_server_conf_address_set_address(
            l_address_conf,
            &address->address,
            address->prefixLength);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error setting the address value: %#x.", l_status));
        goto Error;
    }*/

    /* Set the address value. */
    /*l_status = ncm_server_conf_address_set_destination(
            l_address_conf,
            &address->destination);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error setting the destination address value: %#x.", l_status));
        goto Error;
    }*/
#endif

Error:
    /* If needed, destroy the handle. */
    if (!SYSTEM_STATUS_IS_OK(l_status)
        && (NCM_IP_ADDRESS_ILLEGAL_HANDLE != l_address_handle))
    {
        (void)ncm_server_conf_address_del_by_handle(
                address_list,
                l_address_handle);
    }
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_address_del(
        ncm_server_conf_address_list_t  * address_list,
        const NCM_IF_Address_t  * address)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    NCM_LOG_FN_ENTRY("ncm_server_address_del");

    l_status = ncm_server_address_check(address);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        l_status = ncm_server_conf_address_del_by_value(
                address_list,
                address);

        /* Return with success for NO_EXIST error... */
        if (NCM_STATUS_NO_EXIST == l_status)
        {
            NCM_LOG_WARN(("No such address config found:"));
            NCM_COMMON_DISPLAY_ADDRESS(address, WARN);
            l_status= NCM_STATUS_OK;
            goto Error;
        }
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            /* No need to display error done in ncm_server_conf_address_del_by_value */
            goto Error;
        }
    }
    else
    {
        NCM_LOG_ERROR(("Invalid address:"));
        NCM_COMMON_DISPLAY_ADDRESS(address, ERROR);
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_address_free_list(
        SYSTEMUTIL_DLIST_List_t     * list,
        uint32_t filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_address_free_list");

    l_status = ncm_server_util_free_some_nodes(
            list,
            NULL,
            filter,
            ncm_server_address_free_if_match,
            true);
    if (SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_INFO(("Some addresses have been successfully freed."));
    }
    else
    {
        NCM_LOG_ERROR(("Failed to free some addresses: %#lx.",
                    l_status));
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_address_copy_lists(
        SYSTEMUTIL_CTX_Context            ctx,
        const SYSTEMUTIL_DLIST_List_t     src_list,
        SYSTEMUTIL_DLIST_List_t         * dst_list)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_address_copy_lists");

    l_status = ncm_server_util_copy_lists(
                ctx,
                src_list,
                dst_list,
                sizeof(ncm_server_conf_address_t),
                s_ncm_server_address_allocator.allocator);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif /* NCM_UNUSED_CODE */



/*! @brief  Context for the address copying. */
typedef struct {
    ncm_server_conf_address_list_t    * dest_list;
    uint32_t                            filter;
    SYSTEMUTIL_CTX_Context              ctx;
} ncm_server_conf_address_copy_list_filter_ctx_t;


/*! @brief  Processing list function for the address copying. */
static SYSTEM_STATUS ncm_server_conf_address_copy_list_filter_process_func(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_conf_address_copy_list_filter_ctx_t * l_copy_ctx =
            (ncm_server_conf_address_copy_list_filter_ctx_t *)user_ctx;
    ncm_server_conf_address_list_t * l_dest_list = l_copy_ctx->dest_list;
    SYSTEMUTIL_CTX_Context      l_ctx = l_copy_ctx->ctx;
    uint32_t                    l_filter = l_copy_ctx->filter;
    ncm_server_conf_address_t * l_address = (ncm_server_conf_address_t *)data;
    ncm_server_conf_address_t * l_dummy = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_copy_list_filter_process_func");

    if (ncm_server_conf_address_match_filter_both_v4v6(l_address, l_filter))
    {
        l_status = ncm_server_conf_address_copy_to_list(
                l_dest_list,
                l_address,
                &l_dummy,
                &l_ctx);
        if (!SYSTEM_STATUS_IS_OK(l_status))
        {
            NCM_LOG_ERROR(("Failed to copy address to the address list: %#x.", l_status));
            goto Error;
        }
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_address_copy_list_filter(
        ncm_server_conf_address_list_t      src_address_list,
        ncm_server_conf_address_list_t    * dest_address_list,
        uint32_t                            filter,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_copy_list_filter_ctx_t  l_copy_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_copy_list_filter");

    l_copy_ctx.dest_list = dest_address_list;
    l_copy_ctx.filter = filter;
    l_copy_ctx.ctx = ctx;

    l_status = ncm_server_util_list_process(
            src_address_list,
            ncm_server_conf_address_copy_list_filter_process_func,
            &l_copy_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/*! @brief  Context for the address copying. */
typedef struct {
    struct sockaddr_storage           * addresses;
    uint32_t                            max_nb_addresses;
    uint32_t                            nb_addresses;
    uint32_t                            filter;
} ncm_server_conf_address_get_addresses_values_ctx_t;

/*! @brief  Processing list function for the address copying. */
static SYSTEM_STATUS ncm_server_conf_address_get_addresses_values_process(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_conf_address_get_addresses_values_ctx_t * l_copy_ctx =
            (ncm_server_conf_address_get_addresses_values_ctx_t *)user_ctx;

    struct sockaddr_storage * l_addresses = l_copy_ctx->addresses;
    uint32_t            l_max_nb_addresses = l_copy_ctx->max_nb_addresses;
    uint32_t            l_nb_addresses = l_copy_ctx->nb_addresses;
    uint32_t            l_filter = l_copy_ctx->filter;


    ncm_server_conf_address_t * l_address = (ncm_server_conf_address_t *)data;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_get_addresses_values_process");

    if (ncm_server_conf_address_match_filter(l_address, l_filter))
    {
        if (l_nb_addresses > l_max_nb_addresses)
        {
            NCM_LOG_ERROR(("Not enough place in array to store addresses: max %u addresses.",
                    l_max_nb_addresses));
            l_status = NCM_STATUS_FAILURE;
            goto Error;
        }

        memcpy(&l_addresses[l_nb_addresses], &l_address->address.address, sizeof(l_addresses[l_nb_addresses]));

        l_copy_ctx->nb_addresses++;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_conf_address_get_addresses_values(
        ncm_server_conf_address_list_t      address_list,
        struct sockaddr_storage           * addresses,
        uint32_t                            max_nb_addresses,
        uint32_t                          * nb_addresses,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_get_addresses_values_ctx_t  l_copy_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_get_addresses_values");

    l_copy_ctx.addresses = addresses;
    l_copy_ctx.max_nb_addresses = max_nb_addresses;
    l_copy_ctx.nb_addresses = 0U;
    l_copy_ctx.filter = filter;

    l_status = ncm_server_util_list_process(
            address_list,
            ncm_server_conf_address_get_addresses_values_process,
            &l_copy_ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to copy addresses in array: %#x.", l_status));
        goto Error;
    }

    *nb_addresses = l_copy_ctx.nb_addresses;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

/*!
 * @brief
 *  Get the list of the set addresses of the interface named @p interface_name.
 *  Then create and fill in all field of the given list pointed by @p address_list.
 *
 * @param[in] address_list      Pointer to the SYSTEMUTIL list.
 * @param[in] interface_name    String which contains the interface name.
 *                                  If don't want to, pass NULL.
 * @param[in] ctx               SYTEMUTIL context.
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE
 */
SYSTEM_STATUS ncm_server_address_get_running_address_list(
        ncm_server_conf_address_list_t * address_list,
        const NCM_IF_Name_t       interface_name,
        SYSTEMUTIL_CTX_Context    ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_interface_status * l_if_status = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_address_get_running_address_list");

    NCM_COMMON_ASSERT(NULL != address_list);

    /* Get the static addresses currently running on the interface. */

    l_if_status = ncm_server_main_find_interface_status_by_name(interface_name);
    if (NULL == l_if_status)
    {
        NCM_LOG_ERROR(("Failed to find the interface status \"%s\".",
                interface_name));
        goto Error;
    }


    l_status = ncm_server_xnet_ip_address_list_refresh_from_kernel(
            &l_if_status->AddressList,
            interface_name,
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to refresh the addresses list status for the interface \"%s\": %#x.",
                interface_name,
                l_status));
        goto Error;
    }

    l_status = ncm_server_conf_address_copy_list_filter(
            l_if_status->AddressList,
            address_list,
            (NCM_FILTER_IPV4_ENTRIES | NCM_FILTER_IPV6_ENTRIES | NCM_FILTER_STATIC_ENTRIES),
            ctx);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to copy static addresses list for the interface \"%s\": %#x.",
                interface_name,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_address_get_running_address_list(
        ncm_server_conf_address_list_t * address_list,
        const NCM_IF_Name_t       interface_name,
        SYSTEMUTIL_CTX_Context    ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    XNetIpAddress *l_xifip_addr = NULL;
    uint32_t l_nb_addr = 0U, l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_address_get_running_address_list");

    NCM_COMMON_ASSERT(NULL != address_list);

    while (xnet_if_get_addresses(interface_name,
                            l_xifip_addr,
                            l_nb_addr, &l_nb_addr, 0U) < 0L)
    {
        if (errno != EOVERFLOW)
        {
#ifndef DIAG_RELEASE
            char *l_err_msg = NULL;
            l_err_msg = NCM_SERVER_ALLOC(NCM_STRERROR_R_BUFFER_SIZE);
            if (l_err_msg == NULL)
            {
                NCM_LOG_ERROR(("xnet_if_get_addresses(\"%s\", NULL, 0, &\"%lu\") fail with error: %#x.",
                         interface_name, l_nb_addr , errno));
                NCM_LOG_ERROR(("Failed to allocate the error message string."));
            }
            else
            {
                memset(l_err_msg, 0, NCM_STRERROR_R_BUFFER_SIZE);
                (void)strerror_r(errno, l_err_msg, NCM_STRERROR_R_BUFFER_SIZE);
                NCM_LOG_ERROR(("xnet_if_get_addresses(\"%s\", NULL, 0, &\"%lu\") fail with error: %s(%#x).",
                         interface_name, l_nb_addr , l_err_msg, errno));
                NCM_SERVER_FREE(l_err_msg);
            }
#endif /* DIAG_RELEASE */
            l_status = NCM_STATUS_FAILURE;
            l_nb_addr = 0U;
            break;
        }
        if (l_xifip_addr != NULL)
        {
            NCM_SERVER_FREE(l_xifip_addr);
            l_xifip_addr = NULL;
        }
        l_xifip_addr = (XNetIpAddress *)NCM_SERVER_ALLOC(l_nb_addr * (uint32_t)sizeof(*l_xifip_addr));
        if (l_xifip_addr == NULL)
        {
            NCM_LOG_ERROR(("Failed to reallocate memory to get addresses of the interface \"%s\".",
                        interface_name));
            l_status = NCM_STATUS_FAILURE;
            l_nb_addr = 0U;
            break;
        }
#ifdef NCM_DEBUG_MEMORY
        NCM_LOG_INFO(("Allocated xnet IP address (sizeof(XNetIpAddress)=%u) at address %#x.",
                sizeof(XNetIpAddress),
                l_xifip_addr));
#endif
        memset(l_xifip_addr, 0, (size_t)(l_nb_addr * sizeof(*l_xifip_addr)));
    }
    NCM_LOG_INFO(("The interface \"%s\" has %lu address%s.",
                interface_name, l_nb_addr, ((l_nb_addr>1U)?"es":"")));
    if ((l_xifip_addr != NULL) &&
        (l_nb_addr != 0U))
    {
        for (l_i = 0U; l_i < l_nb_addr; l_i++)
        {
            ncm_server_conf_address_t * l_address_conf = NULL;

            l_status = ncm_server_conf_address_alloc_and_init(true, &l_address_conf);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Failed to allocate the address: %#x.", l_status));
                goto Error;
            }

            /* Copy the address */
            memcpy( &l_address_conf->address.address,
                    &l_xifip_addr[l_i].address,
                    sizeof(l_address_conf->address.address));

            /* If Point-to-Point address, copy the peer address */
            if ((l_xifip_addr[l_i].flags & XNET_IP_ADDRESS_FLAG_DESTINATION)
                    == XNET_IP_ADDRESS_FLAG_DESTINATION)
            {
                memcpy(&l_address_conf->address.destination,
                            &l_xifip_addr[l_i].associatedAddress.destination,
                       sizeof(l_address_conf->address.destination));
            }

            /* Copy the prefix length */
            l_address_conf->address.prefixLength = l_xifip_addr[l_i].prefixLength;
            l_address_conf->addressingType = NCM_ADDRESSING_TYPE_STATIC;

            NCM_LOG_INFO(("Adding the following address to the list:"));
            NCM_COMMON_DISPLAY_ADDRESS(&l_address_conf->address, INFO);

            /* Create the address list if required */
            /* Add the address to the address list of the interface */
            l_status = ncm_server_util_create_and_append_to_list(
                            ctx,
                            address_list,
                            l_address_conf);
            if (!SYSTEM_STATUS_IS_OK(l_status))
            {
                NCM_LOG_ERROR(("Can't append the following address to the interface address list."));

                ncm_server_conf_address_free(&l_address_conf);

                /* Try to get the next address */
                /* continue */
            }
#ifdef NCM_DEBUG_MEMORY
            else
            {
                NCM_LOG_INFO(("The address config has been added to the list at address (%#x)->%#x:",
                        address_list, l_address_conf));
            }
#endif
        }
    }
    else
    {
        NCM_LOG_INFO(("No address has to be retrieved for the interface \"%s\".",
                    interface_name));
    }

Error:
    if (l_xifip_addr != NULL)
    {
        NCM_SERVER_FREE(l_xifip_addr);
#ifdef DEBUG
        l_xifip_addr = NULL;
#endif
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif /* NCM_UNUSED_CODE */


/*!
 * @brief
 *  Get the address in a list at a specific index.
 *
 * @param[in]  address_list     Pointer to the SYSTEMUTIL list.
 * @param[in]  idx              Index of the requested address.
 * @param[out] address          Pointer were the address will be returned.
 * @param[in]  filter           Filter for the address. NOT YET IMPLEMENTED!
 *
 * @return
 *  NCM_STATUS_OK, NCM_STATUS_FAILURE, NCM_STATUS_NO_EXIST
 */
SYSTEM_STATUS ncm_server_address_list_get_index(
        ncm_server_conf_address_list_t   address_list,
        uint32_t                    idx,
        NCM_IF_Address_t          * address,
        uint32_t                    filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_node = NULL;
    NCM_IF_Address_t          * l_address = NULL;
    uint32_t l_i = 0U;

    NCM_LOG_FN_ENTRY("ncm_server_address_list_get_index");

    NCM_COMMON_ASSERT(NULL != address);


    if (0U != filter)
    {
        NCM_LOG_ERROR(("Address filtering NOT YET IMPLEMENTED!"));
        l_status = NCM_STATUS_NOT_YET_IMPLEMENTED;
        goto Error;
    }

    if (address_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("Address list empty."));
        l_status = NCM_STATUS_NO_EXIST;
        goto Error;
    }

    l_node = SYSTEMUTIL_DLIST_First(address_list);

    for(l_i = 0U; l_i < idx; l_i++)
    {
        l_node = SYSTEMUTIL_DLIST_Next(address_list, l_node);
        if (NULL == l_node)
        {
            NCM_LOG_ERROR(("No address in the list at index %d.", idx));
            l_status = NCM_STATUS_NO_EXIST;
            goto Error;
        }
    }
    l_address = SYSTEMUTIL_DLIST_NodeGet(l_node);
    if(l_address == NULL)
    {
        NCM_LOG_ERROR(("The data of the address node is empty!"));
        l_status = NCM_STATUS_FAILURE;
        goto Error;
    }

    /* Return the address. */
    memcpy(address, l_address, sizeof(*address));

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


#if 0
SYSTEM_STATUS ncm_server_conf_address_add(
        ncm_server_conf_address_list_t * address_list,
        const NCM_IF_Address_t        * address,
        NCM_IP_AddressHandle_t        * address_handle,
        SYSTEMUTIL_CTX_Context          ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    SYSTEMUTIL_DLIST_ListNode_t l_new_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    ncm_server_conf_address_t * l_address_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_add");

    NCM_COMMON_ASSERT( NULL != address_list );
    NCM_COMMON_ASSERT( NULL != address );
    NCM_COMMON_ASSERT( NULL != address_handle );


    l_status = ncm_server_address_check(address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Invalid address."));
        goto Error;
    }

    /* If the list is initialized, check the address does not exists. */
    if (*address_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        l_new_node = SYSTEMUTIL_DLIST_Find(
                    *address_list, address,
                    ncm_server_address_systemutil_compare);
    }

    /* The address does not exists: we can add it. */
    if (l_new_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        NCM_LOG_ERROR(("The address already exists."));
        l_status = NCM_STATUS_EXIST;
        goto Error;
    }

    l_status = ncm_server_conf_address_alloc_and_init(true, &l_address_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the address."));
        goto Error;
    }

    /* Set the address. */
    (void)memcpy(&l_address_conf->address, address, sizeof(l_address_conf->address));

    l_status = ncm_server_util_create_and_append_to_list(
            ctx,
            address_list,
            (void *)l_address_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the address config to the list: %#lx.",
                    l_status));

        ncm_server_conf_address_free(&l_address_conf);
        goto Error;
    }

    /* Return the allocated handler. */
    *address_handle = l_address_conf->addressHandle;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#else
SYSTEM_STATUS ncm_server_conf_address_create(
        ncm_server_conf_address_list_t    * address_list,
        NCM_IF_AddressingType_t             addressingType,
        NCM_IP_AddressHandle_t            * address_handle,
        ncm_server_conf_address_t        ** address_conf,
        SYSTEMUTIL_CTX_Context              ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_create");

    NCM_COMMON_ASSERT( NULL != address_list );
    NCM_COMMON_ASSERT( NULL != address_handle );

    l_status = ncm_server_conf_address_alloc_and_init(
                &l_address_conf,
                addressingType);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to allocate the address: %#x.", l_status));
        (*address_conf) = NULL;
        goto Error;
    }

    /* Erase the address. */
    (void)memset(&l_address_conf->address, 0, sizeof(l_address_conf->address));

    l_status = ncm_server_util_create_and_append_to_list(
            ctx,
            address_list,
            (void *)l_address_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Failed to add the address config to the list: %#lx.",
                    l_status));

        ncm_server_conf_address_free(&l_address_conf);
        goto Error;
    }

    /* Return the allocated handle. */
    *address_handle = l_address_conf->addressHandle;

    /* Return the allocated address config. */
    *address_conf = l_address_conf;

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}
#endif


SYSTEM_STATUS ncm_server_conf_address_del_by_handle(
        ncm_server_conf_address_list_t    * address_list,
        NCM_IP_AddressHandle_t              address_handle)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_del_by_handle");


    l_status = ncm_server_util_find_and_remove_from_list_ex(
            address_list,
            NULL,
            (const void*)address_handle,
            ncm_server_conf_address_systemutil_compare_handle,
            ncm_server_conf_address_list_free_func,
            true);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error when deleting the address config with handle %#x: %#x.",
                address_handle,
                l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_address_del_by_value(
        ncm_server_conf_address_list_t  * address_list,
        const NCM_IF_Address_t          * address_value)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_del_by_value");

    NCM_LOG_INFO(("Deleting the address config with value:"));
    NCM_COMMON_DISPLAY_ADDRESS(address_value, INFO);

    l_status = ncm_server_util_find_and_remove_from_list_ex(
            address_list,
            NULL,
            (const void*)address_value,
            ncm_server_address_systemutil_compare,
            ncm_server_conf_address_list_free_func,
            true);
    if (NCM_STATUS_NO_EXIST == l_status)
    {
        NCM_LOG_ERROR(("No such address config with the following value found:"));
        NCM_COMMON_DISPLAY_ADDRESS(address_value, ERROR);
        goto Error;
    }
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error when deleting the following address config with: %#x.",
                l_status));
        NCM_COMMON_DISPLAY_ADDRESS(address_value, ERROR);
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


ncm_server_conf_address_t * ncm_server_conf_address_search_by_handle(
        ncm_server_conf_address_list_t  address_list,
        NCM_IP_AddressHandle_t          address_handle)
{
    ncm_server_conf_address_t * l_address_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_search_by_handle");

    l_address_conf = ncm_server_util_list_find(
            address_list,
            (const void *)address_handle,
            ncm_server_conf_address_systemutil_compare_handle);

    NCM_LOG_FN_EXIT(l_address_conf);
    return l_address_conf;
}


ncm_server_conf_address_t * ncm_server_conf_address_search_by_value(
        ncm_server_conf_address_list_t  address_list,
        const NCM_IF_Address_t        * address)
{
    ncm_server_conf_address_t * l_address_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_search_by_value");

    l_address_conf = ncm_server_util_list_find(
            address_list,
            (const void *)address,
            ncm_server_address_systemutil_compare);

    NCM_LOG_FN_EXIT(l_address_conf);
    return l_address_conf;
}


#ifdef NCM_UNSUSED
ncm_server_conf_address_t * ncm_server_conf_address_search_by_addressing_type(
        ncm_server_conf_address_list_t  address_list,
        NCM_IF_AddressingType_t         addressingType,
        uint32_t                        filter)
{
    ncm_server_conf_address_t * l_address_conf = NULL;
    ncm_server_conf_address_compare_addressing_type_ctx_t l_compare_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_search_by_addressing_type");

    l_compare_ctx.addressingType = addressingType;
    l_compare_ctx.filter = filter;

    l_address_conf = ncm_server_util_list_find(
            address_list,
            (const void *)&l_compare_ctx,
            ncm_server_conf_address_systemutil_compare_addressing_type);

    NCM_LOG_FN_EXIT(l_address_conf);
    return l_address_conf;
}
#endif


SYSTEM_STATUS ncm_server_conf_address_set_address(
        ncm_server_conf_address_t     * address_conf,
        const struct sockaddr_storage * address,
        uint8_t                         prefixLength)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_set_address");

    NCM_COMMON_ASSERT(address_conf != NULL);
    NCM_COMMON_ASSERT(address != NULL);

    /* Copy the address and the prefix. */
    memcpy(&address_conf->address.address, address, sizeof(address_conf->address.address));
    address_conf->address.prefixLength = prefixLength;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


/*SYSTEM_STATUS ncm_server_conf_address_set_destination(
        ncm_server_conf_address_t     * address_conf,
        const struct sockaddr_storage * destination)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_set_address");

    NCM_COMMON_ASSERT(address_conf != NULL);
    NCM_COMMON_ASSERT(destination != NULL);

    memcpy(&address_conf->address.destination, destination, sizeof(address_conf->address.destination));

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}*/


SYSTEM_STATUS ncm_server_conf_address_set_by_handle(
        ncm_server_conf_address_list_t  address_list,
        NCM_IP_AddressHandle_t          address_handle,
        const struct sockaddr_storage * address,
        uint8_t                         prefixLength)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_address_conf = NULL;
    NCM_IF_Address_t            l_address;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_set_by_handle");

    NCM_COMMON_ASSERT(address != NULL);


    NCM_SERVER_ADDRESS_SOCKADDR_TO_IF_ADDR(
            &l_address,
            address,
            prefixLength);

    l_status = ncm_server_address_check(&l_address);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Invalid address."));
        goto Error;
    }

/* Removing this check as we are going to set the value of the address
   as what is provided as the input parameter. This value will be set
   for the handle. Multiple entries of same IP address is possible as
   long as the handles are different. So no need to exit if address
   already present.
*/
#if 0

    /* Check the address does not already exists. */
    l_address_conf = ncm_server_conf_address_search_by_value(
            address_list,
            &l_address);
    if (NULL != l_address_conf)
    {
        NCM_LOG_WARN(("The following address already exists:"));
        NCM_COMMON_DISPLAY_SOCKADDR_STORAGE(address, prefixLength, WARN);
        l_status = NCM_STATUS_OK;
        goto Error;
    }
#endif

    NCM_SERVER_ADDRESS_GET_BY_HANDLE_GOTO_ERROR(
            l_address_conf,
            address_list,
            address_handle);

    /* Set the address value. */
    l_status = ncm_server_conf_address_set_address(
            l_address_conf,
            address,
            prefixLength);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Error setting the address value: %#x.", l_status));
        goto Error;
    }

Error:
    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_conf_address_copy_to_list(
        ncm_server_conf_address_list_t  *  address_list,
        const ncm_server_conf_address_t *  source_address_conf,
        ncm_server_conf_address_t       ** copied_address_conf,
        const SYSTEMUTIL_CTX_Context    *  ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_t * l_copied_address_conf = NULL;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_copy_to_list");

    NCM_COMMON_ASSERT(NULL != source_address_conf);

    l_status = ncm_server_conf_address_alloc(
            &l_copied_address_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't allocate the memory to copy the following address config: %#x.", source_address_conf));
        goto Error;
    }

    /* Fill the address config with the content of the source one. */
    memcpy(l_copied_address_conf, source_address_conf, sizeof(*l_copied_address_conf));

    NCM_LOG_INFO(("Adding the following address conf (%#x handle %#x) to the list pointer %#x(%#x) using ctx pointer: %#x(%#x)",
            l_copied_address_conf, l_copied_address_conf->addressHandle, address_list, *address_list, ctx, (*ctx)));
    NCM_COMMON_DISPLAY_ADDRESS(&l_copied_address_conf->address, INFO);

    /* Create the address list if required */
    /* Add the address to the address list of the interface */
    l_status = ncm_server_util_create_and_append_to_list(
                        (*ctx),
                        address_list,
                        l_copied_address_conf);
    if (!SYSTEM_STATUS_IS_OK(l_status))
    {
        NCM_LOG_ERROR(("Can't append the following address to the interface address list: %#x.", l_status));

        ncm_server_conf_address_free(&l_copied_address_conf);

        goto Error;
    }

Error:
    *copied_address_conf = l_copied_address_conf;

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

bool ncm_server_conf_address_is_static(
        NCM_IP_AddressHandle_t          address_handle)
{
    bool l_is_static =
            NCM_COMMON_BITFIELD_HAS_BIT_SET(address_handle, NCM_CONF_ADDRESS_STATIC_HANDLE_FLAG);

    return l_is_static;
}


static SYSTEM_STATUS ncm_server_conf_address_list_filter_count_process_func_t (
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    uint32_t * l_count = (uint32_t *)user_ctx;
    (*l_count)++;

    return NCM_STATUS_OK;
}

SYSTEM_STATUS ncm_server_conf_address_list_filter_count(
        ncm_server_conf_address_list_t  address_list,
        uint32_t                      * count,
        uint32_t                        filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_list_filter_count");
    NCM_COMMON_ASSERT(NULL != count);

    (*count) = 0U;
    l_status = ncm_server_conf_address_list_filter_process(
            address_list,
            ncm_server_conf_address_list_filter_count_process_func_t,
            count,
            filter);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


typedef struct
{
    uint32_t                            filter;
    void                              * user_ctx;
    ncm_server_util_list_process_func_t user_func;
} ncm_server_conf_address_list_filter_process_ctx_t;


/*! @brief  Processing list function for the addresses. */
static SYSTEM_STATUS ncm_server_conf_address_list_filter_process_func(
        SYSTEMUTIL_DLIST_List_t list,
        void                  * data,
        void                  * user_ctx)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_conf_address_list_t l_address_list = (ncm_server_conf_address_list_t)list;
    ncm_server_conf_address_t * l_address_conf = (ncm_server_conf_address_t *)data;
    ncm_server_conf_address_list_filter_process_ctx_t * l_process_ctx =
            (ncm_server_conf_address_list_filter_process_ctx_t *)user_ctx;
    uint32_t                    l_filter = l_process_ctx->filter;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_list_filter_process_func");

    if (ncm_server_conf_address_match_filter_both_v4v6(l_address_conf, l_filter))
    {
        l_status = l_process_ctx->user_func(
                l_address_list,
                l_address_conf,
                l_process_ctx->user_ctx);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}


SYSTEM_STATUS ncm_server_conf_address_list_filter_process(
        ncm_server_conf_address_list_t      address_list,
        ncm_server_util_list_process_func_t func,
        void                              * user_ctx,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_list_filter_process_ctx_t  l_process_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_list_filter_process");

    l_process_ctx.filter = filter;
    l_process_ctx.user_ctx = user_ctx;
    l_process_ctx.user_func = func;

    NCM_COMMON_ASSERT( NULL != func );

    l_status = ncm_server_util_list_process(
            address_list,
            ncm_server_conf_address_list_filter_process_func,
            &l_process_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



typedef struct
{
    uint32_t                            filter;
    void                              * user_ctx;
    ncm_server_util_list_foreach_func_t user_func;
} ncm_server_conf_address_list_filter_foreach_ctx_t;

/*! @brief  Processing list function for the addresses. */
static SYSTEM_STATUS ncm_server_conf_address_list_filter_foreach_func(
        SYSTEMUTIL_DLIST_List_t   * list,
        void                      * data,
        void                      * user_ctx,
        bool                      * break_now)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;

    ncm_server_conf_address_list_t * l_address_list = (ncm_server_conf_address_list_t *)list;
    ncm_server_conf_address_t   * l_address_conf = (ncm_server_conf_address_t *)data;
    ncm_server_conf_address_list_filter_foreach_ctx_t * l_foreach_ctx =
            (ncm_server_conf_address_list_filter_foreach_ctx_t *)user_ctx;
    uint32_t                    l_filter = l_foreach_ctx->filter;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_list_filter_foreach_func");

    if (ncm_server_conf_address_match_filter_both_v4v6(l_address_conf, l_filter))
    {
        l_status = l_foreach_ctx->user_func(
                l_address_list,
                l_address_conf,
                l_foreach_ctx->user_ctx,
                break_now);
    }

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}

SYSTEM_STATUS ncm_server_conf_address_list_filter_foreach(
        ncm_server_conf_address_list_t    * address_list,
        ncm_server_util_list_foreach_func_t func,
        void                              * user_ctx,
        uint32_t                            filter)
{
    SYSTEM_STATUS l_status = NCM_STATUS_OK;
    ncm_server_conf_address_list_filter_foreach_ctx_t  l_foreach_ctx;

    NCM_LOG_FN_ENTRY("ncm_server_conf_address_list_filter_foreach");

    l_foreach_ctx.filter = filter;
    l_foreach_ctx.user_ctx = user_ctx;
    l_foreach_ctx.user_func = func;

    l_status = ncm_server_util_list_foreach(
            address_list,
            ncm_server_conf_address_list_filter_foreach_func,
            &l_foreach_ctx);

    NCM_LOG_FN_EXIT(l_status);
    return l_status;
}



/* The broadcast address for an IPv4 host can be obtained
 * by performing a bitwise OR operation between the bit
 * complement of the subnet mask and the host's IP address.
 */
void ncm_server_address_v4_get_subnet_broadcast(
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength,
        struct sockaddr_storage       * broadcastAddress)
{
    struct in_addr      l_netmask;
    /*lint -save -e740    Authorised by S Taylor. See Lint&MISRA wiki section: 3.2-POSIX sockaddr types. */
    struct sockaddr_in *l_broadcast =
            (struct sockaddr_in *)broadcastAddress;
    /*lint -restore */

    memcpy(broadcastAddress, address, sizeof(*broadcastAddress));
    memset(&l_netmask, 0, sizeof(l_netmask));

    ncm_translate_prefix_to_netmask(prefixLength, &l_netmask);
    l_broadcast->sin_addr.s_addr &= l_netmask.s_addr;
    l_broadcast->sin_addr.s_addr |= ~(l_netmask.s_addr);
}


bool ncm_server_address_v4_is_subnet_broadcast(
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength)
{
    bool l_is_subnet_broadcast = false;
    struct sockaddr_storage l_broadcastAddress;

    /* Should not happen. */
    if (address->ss_family != (sa_family_t)AF_INET)
    {
        goto Error;
    }

    ncm_server_address_v4_get_subnet_broadcast(
            address,
            prefixLength,
            &l_broadcastAddress);

    l_is_subnet_broadcast = (0 == memcmp(address, &l_broadcastAddress, sizeof(*address)));

Error:
    return l_is_subnet_broadcast;
}


bool ncm_server_address_v6_is_global(
        const struct sockaddr_storage * address)
{
    struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)(void *)(address);
    bool l_is_global = false;

    if (AF_INET6 == address->ss_family)
    {
        l_is_global =
               (IN6_IS_ADDR_UNSPECIFIED(&(l_sin6->sin6_addr)) ||
                IN6_IS_ADDR_LOOPBACK(&(l_sin6->sin6_addr))    ||
                IN6_IS_ADDR_MULTICAST(&(l_sin6->sin6_addr))   ||
                IN6_IS_ADDR_LINKLOCAL(&(l_sin6->sin6_addr))   ||
                IN6_IS_ADDR_V4MAPPED(&(l_sin6->sin6_addr))    ||
                IN6_IS_ADDR_V4COMPAT(&(l_sin6->sin6_addr))) ? false : true;
    }

    return l_is_global;
}


bool ncm_server_address_v6_is_linklocal(
        const struct sockaddr_storage * address)
{
    struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)(void *)(address);
    bool l_is_linklocal = false;

    l_is_linklocal = ((AF_INET6 == address->ss_family) &&
                    (IN6_IS_ADDR_LINKLOCAL(&(l_sin6->sin6_addr))));

    return l_is_linklocal;
}


bool ncm_server_address_v6_is_loopback(
        const struct sockaddr_storage * address)
{
    struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)(void *)(address);
    bool l_is_loopback = false;

    l_is_loopback = ((AF_INET6 == address->ss_family) &&
                    (IN6_IS_ADDR_LOOPBACK(&(l_sin6->sin6_addr))));

    return l_is_loopback;
}


static bool ncm_server_address_match_filter_IPv6(
        struct sockaddr_storage   * address,
        uint32_t                    filter)
{
    bool l_result = true;
    DIAG_DECLARE_FUNCTION("ncm_server_address_match_filter_IPv6");

#if 1
    /*
     * As filter can be a bitmask of IPv4 and IPv6, we should a IPv4 address with the filter IPv6 as IPv4 is present also.
     */
    if ( (!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_ENTRIES)) ||
         (AF_INET6 != address->ss_family)
       )
    {
        NCM_LOG_INFO(("IPv4 address not requested."));
        l_result = false;
    }
    if ((NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_GLOBAL_ENTRIES)) &&
        (AF_INET6 == address->ss_family))
    {
        struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)(void *)(address);

        if (IN6_IS_ADDR_UNSPECIFIED(&(l_sin6->sin6_addr)) ||
            IN6_IS_ADDR_LOOPBACK(&(l_sin6->sin6_addr))    ||
            IN6_IS_ADDR_MULTICAST(&(l_sin6->sin6_addr))   ||
            IN6_IS_ADDR_LINKLOCAL(&(l_sin6->sin6_addr))   ||
            IN6_IS_ADDR_V4MAPPED(&(l_sin6->sin6_addr))    ||
            IN6_IS_ADDR_V4COMPAT(&(l_sin6->sin6_addr)))
        {
            NCM_LOG_INFO(("No global address not requested."));
            l_result = false;
        }
    }
#if 0
    /* Future implementation */
    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_LINKLOCAL_ENTRIES))
    {
        struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)(void *)(address);
        if (!IN6_IS_ADDR_LINKLOCAL(&(l_sin6->sin6_addr)))
        {
            l_result = false;
        }
    }
    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_LOOPBACK_ENTRIES))
    {
        struct sockaddr_in6 *l_sin6 = (struct sockaddr_in6 *)(void *)(address);
        if ( !IN6_IS_ADDR_LOOPBACK(&(l_sin6->sin6_addr)))
        {
            l_result = false;
        }
    }
#endif
#else /* PVA - implementation proposal. */
    if (AF_INET6 != address->ss_family)
    {
        l_result = false;
    }

    if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_GLOBAL_ENTRIES) &&
        ncm_server_address_v6_is_global(address))
    {
        l_result = false;
    }

    if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_LINKLOCAL_ENTRIES) &&
        ncm_server_address_v6_is_linklocal(address))
    {
        l_result = false;
    }

    if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_LOOPBACK_ENTRIES) &&
        ncm_server_address_v6_is_loopback(ncm_server_address_v6_is_loopback(address)))
    {
        l_result = false;
    }
#endif
    return l_result;
}


/* This filter allows to retrieve both IPv4 and IPv6. It works the same way than route filter. */
bool ncm_server_address_match_filter_both_v4v6(
        const struct sockaddr_storage * address,
        NCM_IF_AddressingType_t         addressingType,
        uint32_t                        filter)
{
    bool l_result = true;

    DIAG_DECLARE_FUNCTION("ncm_server_address_match_filter_both_v4v6");

    /* Address family filtering is requested*/
    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(
            filter, (NCM_FILTER_IPV4_ENTRIES | NCM_FILTER_IPV6_ENTRIES)))
    {
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV4_ENTRIES)) &&
            (AF_INET == address->ss_family))
        {
            l_result = false;
            NCM_LOG_INFO(("IPv4 address not requested."));
        }

        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_ENTRIES)) &&
            (AF_INET6 == address->ss_family))
        {
            l_result = false;
            NCM_LOG_INFO(("IPv6 address not requested."));
        }
    }

    /* Check advanced IPv6 filtering. */
    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(
            filter, (NCM_FILTER_GLOBAL_ENTRIES | NCM_FILTER_LINKLOCAL_ENTRIES | NCM_FILTER_LOOPBACK_ENTRIES)))
    {
        if (AF_INET6 == address->ss_family)
        {
            if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_GLOBAL_ENTRIES) &&
                ncm_server_address_v6_is_global(address))
            {
                l_result = false;
                NCM_LOG_INFO(("IPv6 global address not requested."));
            }

            if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_LINKLOCAL_ENTRIES) &&
                ncm_server_address_v6_is_linklocal(address))
            {
                l_result = false;
                NCM_LOG_INFO(("IPv6 linklocal address not requested."));
            }

            if (!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_LOOPBACK_ENTRIES) &&
                ncm_server_address_v6_is_loopback(address))
            {
                l_result = false;
                NCM_LOG_INFO(("IPv6 loopback address not requested."));
            }
        }
    }

    /* Addressing type filtering is requested. */
    if (NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(
            filter, (NCM_FILTER_DHCP_ENTRIES | NCM_FILTER_STATIC_ENTRIES | NCM_FILTER_AUTO_IP_ENTRIES | NCM_FILTER_PPP_ENTRIES)))
    {
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_DHCP_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_DHCP == addressingType))
        {
            l_result = false;
            NCM_LOG_INFO(("DHCP address not requested."));
        }
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_STATIC_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_STATIC == addressingType))
        {
            l_result = false;
            NCM_LOG_INFO(("Static address not requested."));
        }
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_AUTO_IP_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_AUTO_IP == addressingType))
        {
            l_result = false;
            NCM_LOG_INFO(("AutoIP address not requested."));
        }
        if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_PPP_ENTRIES)) &&
            (NCM_ADDRESSING_TYPE_PPP == addressingType))
        {
            l_result = false;
            NCM_LOG_INFO(("PPP address not requested."));
        }
        /* Unexpected case */
        if (NCM_ADDRESSING_TYPE_UNCONFIGURED == addressingType)
        {
            l_result = false;
            NCM_LOG_INFO(("Unconfigured address not requested."));
        }
    }

    return l_result;
}



bool ncm_server_conf_address_match_filter(
        ncm_server_conf_address_t * address_conf,
        uint32_t                    filter)
{
    bool l_result = true;
    DIAG_DECLARE_FUNCTION("ncm_server_conf_address_match_filter");
    /*
     * As filter can be a bitmask of IPv4 and IPv6, we should a IPv4 address with the filter IPv6 as IPv4 is present also.
     */
    if ((!NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV4_ENTRIES)) &&
        (AF_INET == address_conf->address.address.ss_family))
    {
        NCM_LOG_INFO(("IPv4 address not requested."));
        l_result = false;
    }
    if ((NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV4_ENTRIES)) &&
        (AF_INET6 == address_conf->address.address.ss_family))
    {
        NCM_LOG_INFO(("IPv6 address not requested."));
        l_result = false;
    }
    if (NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_IPV6_ENTRIES))
    {
        l_result = ncm_server_conf_address_match_filter_IPv6(address_conf, filter);
        NCM_LOG_INFO(("IPv6 match filter call and return %s.", NCM_COMMON_BOOL_TO_STR(l_result)));
    }
    if ((NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_DHCP_ENTRIES)) &&
        (NCM_ADDRESSING_TYPE_DHCP != address_conf->addressingType))
    {
        NCM_LOG_INFO(("DHCP address not requested."));
        l_result = false;
    }
    if ((NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_AUTO_IP_ENTRIES)) &&
        (NCM_ADDRESSING_TYPE_AUTO_IP != address_conf->addressingType))
    {
        NCM_LOG_INFO(("Autoconfiguration address not requested."));
        l_result = false;
    }
    if ((NCM_COMMON_BITFIELD_HAS_BIT_SET(filter, NCM_FILTER_STATIC_ENTRIES)) &&
        (NCM_ADDRESSING_TYPE_STATIC != address_conf->addressingType))
    {
        NCM_LOG_INFO(("Static address not requested."));
        l_result = false;
    }

    if (NCM_FILTER_ALL_ENTRIES == filter)
    {
        NCM_LOG_INFO(("No filter: Match."));
        l_result = true;
    }
    return l_result;
}



bool ncm_server_conf_address_match_filter_IPv6(
        ncm_server_conf_address_t * address_conf,
        uint32_t                    filter)
{
    bool l_result = ncm_server_address_match_filter_IPv6(
            &address_conf->address.address,
            filter);

    return l_result;
}


/* This filter allows to retrieve both IPv4 and IPv6. It works the same way than route filter. */
bool ncm_server_conf_address_match_filter_both_v4v6(
        ncm_server_conf_address_t * address_conf,
        uint32_t                    filter)
{
    bool l_result = ncm_server_address_match_filter_both_v4v6(
            &address_conf->address.address,
            address_conf->addressingType,
            filter);

    return l_result;
}




