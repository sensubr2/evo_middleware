
/*
Copyright (c) NDS Limited 2005-2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/


#ifndef _NCM_SERVER_CABLELINK_H_
#define _NCM_SERVER_CABLELINK_H_


/**************************/
/*        Include         */
/**************************/
#include <ncm.h>
#include <ncm_types.h>                    /* NCM_IF_Name_t, ...        */
#include <ncm_cablelink.h>

#include <ncm_server_interface.h>


/***************************************************************************
 *          Defines
 ***************************************************************************/


#if 0
typedef SYSTEM_STATUS (*ncm_cablelink_get_capabilities)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_CableLink_Capabilities_t  * capabilities);
#endif

typedef SYSTEM_STATUS (*ncm_cablelink_get_state)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_CableLink_State_t       * state);

typedef SYSTEM_STATUS (*ncm_cablelink_get_info)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_CableLink_Info_t        * info);

typedef SYSTEM_STATUS (*ncm_cablelink_get_scan_status)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        NCM_CableLink_ScanStatus_t  * scanStatus);

typedef SYSTEM_STATUS (*ncm_cablelink_set_scan_list)(
                        NCM_SESSION_Handle_t sessionHandle,
                        ncm_server_interface_status * interface,
                        const NCM_CableLink_Frequency_t * frequencies,
                        uint32_t nbFreq);


/***************************************************************************
 *          Enums
 ***************************************************************************/


/***************************************************************************
 *          Structures
 ***************************************************************************/

/* typedef */struct ncm_cablelink_vt_t
{
#if 0
    ncm_cablelink_get_capabilities  get_capabilities;
#endif
    ncm_cablelink_get_state         get_state;
    ncm_cablelink_get_info          get_info;
    ncm_cablelink_get_scan_status   get_scan_status;
    ncm_cablelink_set_scan_list     set_scan_list;
};



/***************************************************************************
 *          Functions
 ***************************************************************************/


#if 0
SYSTEM_STATUS ncm_server_cablelink_get_capabilities(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_Capabilities_t * capabilities);
#endif

SYSTEM_STATUS ncm_server_cablelink_get_state(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_State_t * state);

SYSTEM_STATUS ncm_server_cablelink_get_info(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_Info_t * info);

SYSTEM_STATUS ncm_server_cablelink_get_scan_status(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        NCM_CableLink_ScanStatus_t * scanStatus);

SYSTEM_STATUS ncm_server_cablelink_set_scan_list(
                        NCM_SESSION_Handle_t sessionHandle,
                        SYSTEMUTIL_DLIST_List_t interfaces_list,
                        const NCM_IF_Name_t ifName,
                        const NCM_CableLink_Frequency_t * frequencies,
                        uint32_t nbFreq);


#endif /* _NCM_SERVER_CABLELINK_H_ */
