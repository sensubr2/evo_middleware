#ifndef _NCM_SERVER_ADDRESS_H
#define _NCM_SERVER_ADDRESS_H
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

#include <systemutil_dlist.h>
#include <ncm_server_memory.h>
#include <ncm_types.h>
#include <ncm_server_util.h>


typedef SYSTEMUTIL_DLIST_List_t ncm_server_conf_address_list_t;

typedef SYSTEMUTIL_DLIST_List_t ncm_server_status_address_list_t;

#define NCM_IS_ADDRESS_FILTER_VALID(filter)     (!NCM_COMMON_BITFIELD_HAS_SOME_BIT_SET(filter, 0xFFFFFE00U))

#ifndef DIAG_RELEASE
#define NCM_SERVER_ADDRESS_DISPLAY_CONF( ifAddressConf , params_or_info )    \
    do                                                              \
    {                                                               \
        NCM_LOG_##params_or_info(("handle      : %#x.",             \
                ifAddressConf->addressHandle));                     \
        NCM_COMMON_DISPLAY_ADDRESS( &(ifAddressConf->address) , params_or_info ); \
        NCM_LOG_##params_or_info(("addressingType: %s.",              \
            ncm_common_addressing_type_itos(ifAddressConf->addressingType))); \
        NCM_LOG_##params_or_info(("state       : %s.",              \
            ncm_common_ip_address_state_itos(ifAddressConf->state))); \
        NCM_LOG_##params_or_info(("Preferred Lifetime: %u.",        \
                ifAddressConf->preferredLifetime));                 \
        NCM_LOG_##params_or_info(("Valid Lifetime: %u.",            \
                ifAddressConf->preferredLifetime));                 \
    } while (0)
#else
#define NCM_SERVER_ADDRESS_DISPLAY_CONF( ifAddressConf , params_or_info )
#endif


/*! @brief  Structure containing an address configuration and its handle. */
typedef struct {
    NCM_IP_AddressHandle_t  addressHandle;      /*<! @brief  Handle of the address, to find it easily. */
    NCM_IF_Address_t        address;            /*<! @brief  Value of the address. */
    NCM_IF_AddressingType_t addressingType;     /*<! @brief  Addressing type of the address. */
    NCM_IP_AddressState_t   state;              /*<! @brief  Current state of the address. */
    NCM_Time_t              preferredLifetime;  /*<! @brief  Configured preferred lifetime of the address. */
    NCM_Time_t              validLifetime;      /*<! @brief  Current lifetime of the address. */
} ncm_server_conf_address_t;


SYSTEM_STATUS ncm_server_address_allocator_create(
        MEMMAN_API_MemoryPoolHandle   * memory_pool,
        uint32_t                        max_instance);

SYSTEM_STATUS ncm_server_address_allocator_destroy(void);


SYSTEM_STATUS ncm_server_conf_address_alloc_and_init(
        ncm_server_conf_address_t    ** addr_conf,
        NCM_IF_AddressingType_t         addressingType);

void ncm_server_conf_address_free(
        ncm_server_conf_address_t  ** addr_conf);

SYSTEM_STATUS ncm_server_address_add_apply_step(
        const ncm_server_conf_address_list_t    * new_address_list,
        const ncm_server_conf_address_list_t    * current_address_list,
        ncm_server_status_address_list_t        * status_address_list,
        const NCM_IF_Name_t                       interface_name,
        const SYSTEMUTIL_CTX_Context            * ctx);

SYSTEM_STATUS ncm_server_address_del_apply_step(
        const ncm_server_conf_address_list_t    * current_address_list,
        const ncm_server_conf_address_list_t    * new_address_list,
        ncm_server_status_address_list_t        * status_address_list,
        const NCM_IF_Name_t                       interface_name,
        const SYSTEMUTIL_CTX_Context            * ctx);

SYSTEM_STATUS ncm_server_address_add(
        SYSTEMUTIL_DLIST_List_t * address_list,
        SYSTEMUTIL_CTX_Context    ctx,
        const NCM_IF_Address_t  * address);

SYSTEM_STATUS ncm_server_address_del(
        ncm_server_conf_address_list_t  * address_list,
        const NCM_IF_Address_t  * address);

#ifdef NCM_UNUSED_CODE
SYSTEM_STATUS ncm_server_address_copy_lists(
        SYSTEMUTIL_CTX_Context            ctx,
        const SYSTEMUTIL_DLIST_List_t     src_list,
        SYSTEMUTIL_DLIST_List_t         * dst_list);
#endif /* NCM_UNUSED_CODE */

SYSTEM_STATUS ncm_server_conf_address_copy_list_filter(
        ncm_server_conf_address_list_t      src_address_list,
        ncm_server_conf_address_list_t    * dest_address_list,
        uint32_t                            filter,
        SYSTEMUTIL_CTX_Context              ctx);

SYSTEM_STATUS ncm_server_conf_address_get_addresses_values(
        ncm_server_conf_address_list_t      address_list,
        struct sockaddr_storage           * addresses,
        uint32_t                            max_nb_addresses,
        uint32_t                          * nb_addresses,
        uint32_t                            filter);

SYSTEM_STATUS ncm_server_address_free_list(
        SYSTEMUTIL_DLIST_List_t     * list,
        uint32_t filter);

SYSTEM_STATUS ncm_server_address_read_from_file(
        int fd, void **buffer, SYSTEMUTIL_CTX_Context ctx);

SYSTEM_STATUS ncm_server_address_get_running_address_list(
        ncm_server_conf_address_list_t * address_list,
        const NCM_IF_Name_t       interface_name,
        SYSTEMUTIL_CTX_Context    ctx);

SYSTEM_STATUS ncm_server_address_list_get_index(
        ncm_server_conf_address_list_t   address_list,
        uint32_t                    idx,
        NCM_IF_Address_t          * address,
        uint32_t                    filter);


#if 0
/*! @brief  Add a new address to the list, a return the allocated handle. */
SYSTEM_STATUS ncm_server_conf_address_add(
        ncm_server_conf_address_list_t  * address_list,
        const NCM_IF_Address_t        * ifAddress,
        NCM_IP_AddressHandle_t        * ifAddressHandle,
        SYSTEMUTIL_CTX_Context          ctx);
#else
/*! @brief  Add a new address handle to the list, and return the allocated handle. */
SYSTEM_STATUS ncm_server_conf_address_create(
        ncm_server_conf_address_list_t    * address_list,
        NCM_IF_AddressingType_t             addressingType,
        NCM_IP_AddressHandle_t            * address_handle,
        ncm_server_conf_address_t        ** address_conf,
        SYSTEMUTIL_CTX_Context              ctx);
#endif


/*! @brief  Delete an address config from the list, based on its handle. */
SYSTEM_STATUS ncm_server_conf_address_del_by_handle(
        ncm_server_conf_address_list_t    * address_list,
        NCM_IP_AddressHandle_t              address_handle);

/*! @brief  Delete an address config from the list, based on its value. */
SYSTEM_STATUS ncm_server_conf_address_del_by_value(
        ncm_server_conf_address_list_t  * address_list,
        const NCM_IF_Address_t          * address_value);

/*! @brief  Search an address config in a list from its handle. */
ncm_server_conf_address_t * ncm_server_conf_address_search_by_handle(
        ncm_server_conf_address_list_t  address_list,
        NCM_IP_AddressHandle_t          address_handle);


/*! @brief  Search an address config in a list from its value. */
ncm_server_conf_address_t * ncm_server_conf_address_search_by_value(
        ncm_server_conf_address_list_t  address_list,
        const NCM_IF_Address_t        * address);


/*! @brief  Search the first address config in a list corresponding to an addressing type. */
ncm_server_conf_address_t * ncm_server_conf_address_search_by_addressing_type(
        ncm_server_conf_address_list_t  address_list,
        NCM_IF_AddressingType_t         addressingType,
        uint32_t                        filter);

/*! @brief  Search an address config in the list, based on its handle. */
/*SYSTEM_STATUS ncm_server_conf_address_get_by_handle(
        ncm_server_conf_address_list_t  address_list,
        NCM_IP_AddressHandle_t          address_handle,
        ncm_server_conf_address_t     * address_conf);*/


/*! @brief  Check the address validity. Set the address and prefix. */
SYSTEM_STATUS ncm_server_conf_address_set_address(
        ncm_server_conf_address_t     * address_conf,
        const struct sockaddr_storage * address,
        uint8_t                         prefixLength);

/*! @brief  Set the destination address for PPP. */
SYSTEM_STATUS ncm_server_conf_address_set_destination(
        ncm_server_conf_address_t     * address_conf,
        const struct sockaddr_storage * destination);


/*! @brief  Set the address and prefix from its handle. */
SYSTEM_STATUS ncm_server_conf_address_set_by_handle(
        ncm_server_conf_address_list_t  address_list,
        NCM_IP_AddressHandle_t          address_handle,
        const struct sockaddr_storage * address,
        uint8_t                         prefixLength);

/*! @brief  Copy the address configuration and add it in the given list. */
SYSTEM_STATUS ncm_server_conf_address_copy_to_list(
        ncm_server_conf_address_list_t  *  address_list,
        const ncm_server_conf_address_t *  source_address_conf,
        ncm_server_conf_address_t       ** copied_address_conf,
        const SYSTEMUTIL_CTX_Context    *  ctx);

/*! @brief  Indicate whether the address handle is stored
 * in static conf or is status (interface status).
 */
bool ncm_server_conf_address_is_static(
        NCM_IP_AddressHandle_t          address_handle);
/*SYSTEM_STATUS ncm_server_conf_address_is_static(
        NCM_IP_AddressHandle_t          address_handle,
        bool                          * is_static);*/


/*! @brief  Count the number of addresses in the list, based on the filter. */
SYSTEM_STATUS ncm_server_conf_address_list_filter_count(
        ncm_server_conf_address_list_t  address_list,
        uint32_t                      * count,
        uint32_t                        filter);


/*! @brief  Count the number of addresses in the list, based on the filter. */
SYSTEM_STATUS ncm_server_conf_address_list_filter_process(
        ncm_server_conf_address_list_t      address_list,
        ncm_server_util_list_process_func_t func,
        void                              * user_ctx,
        uint32_t                            filter);


SYSTEM_STATUS ncm_server_conf_address_list_filter_foreach(
        ncm_server_conf_address_list_t    * address_list,
        ncm_server_util_list_foreach_func_t func,
        void                              * user_ctx,
        uint32_t                            filter);


void ncm_server_address_v4_get_subnet_broadcast(
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength,
        struct sockaddr_storage       * broadcastAddress);


bool ncm_server_address_v4_is_subnet_broadcast(
        const struct sockaddr_storage * address,
        uint32_t                        prefixLength);


bool ncm_server_address_v6_is_global(
        const struct sockaddr_storage * address);


bool ncm_server_address_v6_is_linklocal(
        const struct sockaddr_storage * address);


bool ncm_server_address_v6_is_loopback(
        const struct sockaddr_storage * address);


bool ncm_server_address_match_filter_both_v4v6(
        const struct sockaddr_storage * address,
        NCM_IF_AddressingType_t         addressingType,
        uint32_t                        filter);


bool ncm_server_conf_address_match_filter(
        ncm_server_conf_address_t * address_conf,
        uint32_t                    filter);

bool ncm_server_conf_address_match_filter_both_v4v6(
        ncm_server_conf_address_t * address_conf,
        uint32_t                    filter);

bool ncm_server_conf_address_match_filter_IPv6(
        ncm_server_conf_address_t * address_conf,
        uint32_t                    filter);

#endif /* _NCM_SERVER_ADDRESS_H */
