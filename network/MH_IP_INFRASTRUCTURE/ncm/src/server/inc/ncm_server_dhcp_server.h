#ifndef _NCM_SERVER_DHCP_SERVER_H_
#define _NCM_SERVER_DHCP_SERVER_H_

#ifdef __cplusplus
extern "C" {
#endif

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
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_dhcp_server.h>

#include <ncm_server_interface.h>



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


typedef SYSTEM_STATUS (*ncm_dhcp_server_get_addresses_pool)(
                NCM_SESSION_Handle_t    sessionHandle,
                ncm_server_interface_status * interface,
                struct sockaddr_storage * poolStartAddress,
                struct sockaddr_storage * poolEndAddress,
                uint32_t                poolFilter);


/***************************************************************************
 *          Structures
 ***************************************************************************/



struct ncm_dhcp_server_vt
{
    ncm_dhcp_server_get_addresses_pool  get_addresses_pool;
};



/***************************************************************************
 *          Functions
 ***************************************************************************/

SYSTEM_STATUS ncm_server_dhcp_server_get_addresses_pool(
        NCM_SESSION_Handle_t    sessionHandle,
        ncm_server_interface_status_list_t interfaces_list,
        const NCM_IF_Name_t     ifName,
        struct sockaddr_storage * poolStartAddress,
        struct sockaddr_storage * poolEndAddress,
        uint32_t                poolFilter);


#ifdef __cplusplus
}
#endif

#endif /* _NCM_SERVER_DHCP_SERVER_H_ */
