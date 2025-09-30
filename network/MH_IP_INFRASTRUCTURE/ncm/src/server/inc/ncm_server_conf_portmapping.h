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

#ifndef _NCM_SERVER_CONF_PORTMAPPING_H_
#define _NCM_SERVER_CONF_PORTMAPPING_H_



#ifdef __cplusplus
extern "C" {
#endif

/*!
 * @addtogroup  NCM_SERVER_PORTMAPPING
 * @{
 */


/**************************/
/*        Include         */
/**************************/
#include <systemutil_dlist.h>
#include <memman_api.h>

#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_portmapping.h>

#include <ncm_server_interface.h>
#include <ncm_server_main.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/

typedef SYSTEMUTIL_DLIST_List_t ncm_portmapping_list_t;


/***************************************************************************
 *          Structures
 ***************************************************************************/


/*! @brief  WAN context for the port mapping module. */
typedef struct
{
    ncm_server_interface_status_list_t      interfaceStatusList;    /*<! @brief  Interface status list. */
    NCM_IF_Name_t                           defaultWANif;           /*<! @brief  Default WAN interface for Port Mapping. */
    struct sockaddr_storage                 defaultWANaddr;         /*<! @brief  Default WAN address for Port Mapping. */
} ncm_server_conf_portmapping_wan_ctx_t;



/***************************************************************************
 *          Functions
 ***************************************************************************/

/*!
 * @brief Retrieve the port mapping entry with the given description.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_get_entry_by_descr(
        ncm_portmapping_list_t  portMappingList,
        const char            * description,
        NCM_PortMapping_t     * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle);


/*!
 * @brief Retrieve the port mapping entry with the given handle.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_get_entry_by_handle(
        ncm_portmapping_list_t  portMappingList,
        NCM_PortMapping_Handle_t portMappingHandle,
        NCM_PortMapping_t      * portMapping);


/*!
 * @brief Retrieve the port mapping entry with the given handle.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_add_entry(
        ncm_portmapping_list_t  * portMappingList,
        const NCM_PortMapping_t * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle,
        SYSTEMUTIL_CTX_Context  ctx);


#if 0
/*!
 * @brief Delete the port mapping entry corresponding to the given
 * remote host, external port and protocol triplet.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_delete_entry(
                        NCM_SESSION_Handle_t    sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        struct sockaddr_storage * remoteHost,
                        NCM_Port_t              externalPort,
                        NCM_Protocol_t          protocol);
#endif


/*!
 * @brief Delete the port mapping entry with the given handle.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_delete_entry_by_handle(
        ncm_portmapping_list_t    * portMappingList,
        NCM_PortMapping_Handle_t    portMappingHandle);


/*!
 * @brief Apply the new port mapping configuration.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_apply(
        ncm_portmapping_list_t          oldList,
        ncm_portmapping_list_t          newList,
        const ncm_server_conf_portmapping_wan_ctx_t * wanCtx);


/*!
 * @brief  Apply the new WAN context on port mapping list.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_apply_wan_ctx(
        ncm_portmapping_list_t          portMappingList,
        const ncm_server_conf_portmapping_wan_ctx_t * wanCtx);


/*!
 * @brief Copy a list of Port Mappings. In case of failure, 'dest'
 * is set to @ref SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_copy_list(
        ncm_portmapping_list_t * dest,
        ncm_portmapping_list_t  src,
        SYSTEMUTIL_CTX_Context  ctx);


/*!
 * @brief Free a list of Port Mappings. 'dest' will be
 * set to @ref SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE.
 */
SYSTEM_STATUS ncm_server_conf_portmapping_free_list(
        ncm_portmapping_list_t * portMappingList);


/*!
 * @brief Create the allocator for Port Mappings entries.
 */
SYSTEM_STATUS ncm_server_portmapping_allocator_create(
        MEMMAN_API_MemoryPoolHandle * memory_pool,
        uint32_t                      max_instance);


/*!
 * @brief Destroy the allocator for Port Mappings entries.
 */
SYSTEM_STATUS ncm_server_portmapping_allocator_destroy(
        MEMMAN_API_MemoryPoolHandle * memory_pool);


/*! @} */ /* NCM_SERVER_PORTMAPPING */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_CONF_PORTMAPPING_H_ */
