/*****************************************************************************
*  Copyright (c) 2012  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             :    Generic VG DRM Utility Interface
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name                  :    vg_util.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the CASM-VGDRM Utility functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef VG_UTIL_INCLUDED
#define VG_UTIL_INCLUDED

/*Macros*/

/*enums*/

/*Structures*/
typedef struct sgw_server_details
{
    UBYTE server[MAX_SERV_STR_LEN];
    UBYTE port[MAX_PORT_STR_LEN];
}SGW_SERVER_DETAILS;

typedef struct secure_authenticated_channel_info
{
    VGDRM_SAC_STATUS	sac_status;
    SGW_SERVER_DETAILS  sgw_uri;
    BOOLEAN             sgw_uri_available;
    NU_IP_STATUS        nw_status;
    BOOLEAN             stb_ip_available;
}SECURE_AUTHENTICATED_CHANNEL_INFO;

void VGDRM_InitDrmSupport(void);
STATUS VGDRM_Support_DSAM_SetConnectionProperties(void);
STATUS CA_SetNetworkStatusCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS nw_status);
BOOLEAN VGDRM_Support_IsStbIPAddressAvailable(void);
void VGDRM_Support_DestroyAllObjects(void);
BOOLEAN VGDRM_Support_IsSecureGatewayURIAvailable(void);
void VGDRM_Support_CacheSACErrorCode(VGDRM_SAC_STATUS sac_error);
VGDRM_SAC_STATUS VGDRM_Support_GetSACErrorCode(void);
#ifdef ENABLE_DRMSAC_SUPPORT
void CA_SetSGWURI(CA_SGW_SERVER_INFORMATION_EX *ca_sgw_info);
#endif
void VGDRM_Support_GetSGWURI(SGW_SERVER_DETAILS *sgw_uri);
void VGDRM_Support_SetSGWURI(void *payload);
SAC_STATUS VGDRM_Support_ConvertSACStatusToCoreStatus(VGDRM_SAC_STATUS sac_status);
VGDRM_SAC_STATUS VGDRM_Support_ConvertDRMSessionStatusToAPPStatus(ULONG status_flags);
VGDRM_CLIENT_SAC_STATUS VGDRM_Support_ConvertDRMSessionStatusToClientStatus(ULONG status_flags);
ULONG VGDRM_Support_ConvertVGSessionViewingStatusToAppStatus(ULONG status_flags);
void VGDRM_Support_SendDRMViewingStatusToApp(ULONG viewing_status, ULONG ca_viewing_status ,
                                             ULONG xconnection, DVB_EVENT_REF event_ref);
GCA_STATUS VGDRM_Support_PerformOperation(CA_DSAM_OPERATION_TYPE dsam_operation);
#endif /*VG_UTIL_INCLUDED*/

