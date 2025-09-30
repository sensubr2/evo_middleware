#ifndef NCM_SERVER_WANIP_H_
#define NCM_SERVER_WANIP_H_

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


#ifdef __cplusplus
extern "C" {
#endif


/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_wanip.h>
#include <ncm_portmapping.h>

#include <ncm_server_interface.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/


/*typedef struct ncm_server_interface_status; */


/***************************************************************************
 *          Enums
 ***************************************************************************/




/***************************************************************************
 *          Functions
 ***************************************************************************/

#if 0
typedef SYSTEM_STATUS (*ncm_wanip_get_capabilities)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_WANIP_Capabilities_t  * capabilities);

SYSTEM_STATUS NCM_IF_WANIP_IsNATEnabled(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        bool                 * isNATEnabled);

/* in NCM_IF ? */
/*SYSTEM_STATUS NCM_IF_WANIP_IsDNSEnabled( */
SYSTEM_STATUS NCM_IF_WANIP_IsDNSNegociated(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        bool                 * isDNSEnabled);
#endif

typedef SYSTEM_STATUS (*ncm_wanip_get_connection_status)(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_WANIP_ConnectionStatus_t * connectionStatus);

typedef SYSTEM_STATUS (*ncm_wanip_get_last_connection_error)(
        NCM_SESSION_Handle_t   sessionHandle,
        ncm_server_interface_status * interface,
        NCM_WANIP_ConnectionError_t * lastConnectionError);



typedef SYSTEM_STATUS (*ncm_wanip_port_mapping_get_entries)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t * portMappingEntries,
                        uint32_t               numEntries,
                        uint32_t             * numEntriesReturned);

typedef SYSTEM_STATUS (*ncm_wanip_port_mapping_get_entry_from_descr)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const char           * description,
                        NCM_PortMapping_t const * portMappingEntry);

/* Add a Port Mapping */
typedef SYSTEM_STATUS (*ncm_wanip_port_mapping_add_entry)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_PortMapping_t * portMapping);

/* Delete a Port Mapping */
typedef SYSTEM_STATUS (*ncm_wanip_port_mapping_delete_entry)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_IF_Address_t    remoteHost,
                        NCM_Port_t          externalPort,
                        NCM_Protocol_t      protocol);




/***************************************************************************
 *          Structures
 ***************************************************************************/


struct ncm_wanip_vt
{
#if 0
    ncm_wanip_get_capabilities              get_capabilities;
#endif
    ncm_wanip_get_connection_status         get_connection_status;
    ncm_wanip_get_last_connection_error     get_last_connection_error;
};




/***************************************************************************
 *          Functions
 ***************************************************************************/


#if 0
SYSTEM_STATUS ncm_server_wanip_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_WANIP_Capabilities_t  * capabilities);

SYSTEM_STATUS NCM_IF_WANIP_IsNATEnabled(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        bool                 * isNATEnabled);

/* in NCM_IF ? */
/*SYSTEM_STATUS NCM_IF_WANIP_IsDNSEnabled( */
SYSTEM_STATUS NCM_IF_WANIP_IsDNSNegociated(
        NCM_SESSION_Handle_t   sessionHandle,
        SYSTEMUTIL_DLIST_List_t interfaces_list,
        const NCM_IF_Name_t i   fName,
        bool                 * isDNSEnabled);
#endif

SYSTEM_STATUS ncm_server_wanip_get_connection_status(
                        NCM_SESSION_Handle_t   sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_WANIP_ConnectionStatus_t * connectionStatus);

SYSTEM_STATUS ncm_server_wanip_get_last_connection_error(
                        NCM_SESSION_Handle_t   sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t     ifName,
                        NCM_WANIP_ConnectionError_t * lastConnectionError);



#ifdef __cplusplus
}
#endif

#endif /* NCM_SERVER_WANIP_H_ */
