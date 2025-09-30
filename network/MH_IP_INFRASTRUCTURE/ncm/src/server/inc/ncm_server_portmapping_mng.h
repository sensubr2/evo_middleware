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

#ifndef _NCM_SERVER_PORTMAPPING_MNG_H_
#define _NCM_SERVER_PORTMAPPING_MNG_H_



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

#include <ncm_server_interface.h>
#include <ncm_server_conf_portmapping.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/



/***************************************************************************
 *          Enums
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Event handler when the IP_CONFIG_UP is received on WAN interface. */
SYSTEM_STATUS ncm_server_portmapping_mng_handle_wanip_up_event(
        const NCM_IF_Name_t ifName);

/*!
 * @brief  Callback for interface added event.
 */
SYSTEM_STATUS ncm_server_portmapping_mng_append_interface(
        ncm_server_interface_status_list_t      interface_status_list,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx);


/*!
 * @brief  Callback for interface removed event.
 */
SYSTEM_STATUS ncm_server_portmapping_mng_interface_removed(
        ncm_server_interface_status_list_t      interfaceStatusList,
        const NCM_IF_Name_t                     ifName,
        SYSTEMUTIL_CTX_Context                  ctx);


SYSTEM_STATUS ncm_server_portmapping_mng_get_entry_by_descr(
        const char            * description,
        NCM_PortMapping_t     * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle);


SYSTEM_STATUS ncm_server_portmapping_mng_get_entry_by_handle(
        NCM_PortMapping_Handle_t portMappingHandle,
        NCM_PortMapping_t     * portMapping);


SYSTEM_STATUS ncm_server_portmapping_mng_add_entry(
        const NCM_PortMapping_t * portMapping,
        NCM_PortMapping_Handle_t * portMappingHandle,
        SYSTEMUTIL_CTX_Context  ctx);


SYSTEM_STATUS ncm_server_portmapping_mng_delete_entry_by_handle(
        NCM_PortMapping_Handle_t    portMappingHandle,
        SYSTEMUTIL_CTX_Context      ctx);


SYSTEM_STATUS ncm_server_portmapping_mng_is_entry_added(
        NCM_PortMapping_Handle_t    portMappingHandle,
        bool                      * isActive);


/*! @brief  Initialize the Port Mapping manager. */
SYSTEM_STATUS ncm_server_portmapping_mng_init(void);


/*! @brief  Terminate the Port Mapping manager. */
SYSTEM_STATUS ncm_server_portmapping_mng_term(void);


/*! @} */ /* NCM_SERVER_PORTMAPPING */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_PORTMAPPING_MNG_H_ */
