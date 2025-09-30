/**
 ******************************************************************
 *
 * @file ncm_server_portmapping.h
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

#ifndef _NCM_SERVER_PORTMAPPING_H_
#define _NCM_SERVER_PORTMAPPING_H_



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
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_portmapping.h>

#include <ncm_server_interface.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/



/***************************************************************************
 *          Enums
 ***************************************************************************/



/***************************************************************************
 *          Global variables
 ***************************************************************************/

extern ncm_portmapping_vt_t g_portmapping_default_vt;


/***************************************************************************
 *          Functions
 ***************************************************************************/

typedef SYSTEM_STATUS (*ncm_port_mapping_get_capabilities)(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface);

typedef SYSTEM_STATUS (*ncm_port_mapping_get_num_entries)(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        uint32_t              * numEntries);

typedef SYSTEM_STATUS (*ncm_port_mapping_get_entries)(
                        NCM_SESSION_Handle_t    sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_PortMapping_t     * portMappingEntries,
                        uint32_t                numEntries);

/*! @brief  Add a Port Mapping and return the negotiated port. */
typedef SYSTEM_STATUS (*ncm_port_mapping_add_entry)(
                        NCM_SESSION_Handle_t        sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t   * portMapping,
                        NCM_Port_t                * externalPort,
                        NCM_Time_t                * leaseDuration);

/*! @brief  Delete a Port Mapping */
typedef SYSTEM_STATUS (*ncm_port_mapping_delete_entry)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t * portMapping);


/***************************************************************************
 *          Structures
 ***************************************************************************/


struct ncm_portmapping_vt
{
    ncm_port_mapping_get_capabilities get_capabilities;
    ncm_port_mapping_get_num_entries  get_num_entries;
    ncm_port_mapping_get_entries      get_entries;
    ncm_port_mapping_add_entry        add_entry;
    ncm_port_mapping_delete_entry     delete_entry;
};


/***************************************************************************
 *          Functions
 ***************************************************************************/

/*! @brief  Get the port mapping capabilities of the interface. */
SYSTEM_STATUS ncm_server_portmapping_get_capabilities(
        NCM_SESSION_Handle_t                sessionHandle,
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t                 ifName);


/*! @brief  Get the number of port mapping entries. */
SYSTEM_STATUS ncm_server_portmapping_get_num_entries(
        NCM_SESSION_Handle_t    sessionHandle,
        ncm_server_interface_status_list_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        uint32_t              * numEntries);


/*! @brief  Get the table of port mapping entries. */
SYSTEM_STATUS ncm_server_portmapping_get_entries(
        NCM_SESSION_Handle_t    sessionHandle,
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t     ifName,
        NCM_PortMapping_t     * portMappingEntries,
        uint32_t                numEntries);


/*! @brief  Add a port mapping entry.
 * Provided external port and lease duration may be changed.
 */
SYSTEM_STATUS ncm_server_portmapping_add_entry(
        NCM_SESSION_Handle_t        sessionHandle,
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t         ifName,
        const NCM_PortMapping_t   * portMapping,
        NCM_Port_t                * externalPort,
        NCM_Time_t                * leaseDuration);


/*! @brief  Delete a port mapping entry. */
SYSTEM_STATUS ncm_server_portmapping_del_entry(
        NCM_SESSION_Handle_t    sessionHandle,
        ncm_server_interface_status_list_t  interfaces_list,
        const NCM_IF_Name_t     ifName,
        const NCM_PortMapping_t * portMapping);

/*! @} */ /* NCM_SERVER_PORTMAPPING */

#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_PORTMAPPING_H_ */
