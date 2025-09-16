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
*  Project Name             :    Generic DRM Interface
*  Task/Module Name    :    SAC Initialisation and Configuration
*  File Name                  :    vg_drm.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the CASM configuration
*                                  :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VG_DRM_INCLUDED
#define VG_DRM_INCLUDED

/*Macros*/
#define MAX_SAC_RETRIES_ALLOWED             (1)
#define MAX_SAC_ERRORS_REQUIRE_RETRY    (2)
#define INVALID_VG_DRM_OBJECT_ID             (0xFFFFFFFF)
#define VG_TARGET_SERVER_TYPE_DRMS        "DRMS" 

#define IS_STATUS_SET(status, field) (status & (field))

/*Enums*/
typedef enum vg_drm_error_types
{
    VG_DRM_ERROR_TYPE_ONLINE_REQUIRED,
    VG_DRM_ERROR_TYPE_SECURITY,
    VG_DRM_MAX_ERRORS_REQUIRE_RETRY
}VGDRM_RETRY_ERROR_TYPE;

/*Structures*/
typedef struct vgc_drm_object
{
    VG_DRM_OBJECT_TYPE               type;
    VGC_DRM_HANDLE                     handle;
    ULONG                                       object_status;
}VGDRM_OBJECT;

typedef struct sgw_server_details
{
    UBYTE                       server[MAX_SERV_STR_LEN];
    UBYTE                       port[MAX_PORT_STR_LEN];
}SGW_SERVER_DETAILS;

typedef struct vg_sac_retry_errors
{
    ULONG                                       num_of_sac_retries;    
}VGDRM_SAC_RETRY_INFO;

typedef struct secure_authenticated_channel_info
{
    VGDRM_SAC_STATUS                           sac_status;
    SGW_SERVER_DETAILS                        sgw_uri;
    BOOLEAN                                             sgw_uri_available;
    NU_IP_STATUS                                    nw_status;
    BOOLEAN                                             stb_ip_available;
}SECURE_AUTHENTICATED_CHANNEL_INFO;

/*Function Prototypes*/
VGC_DRM_STATUS VGDRM_SetConnectionProperties(VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_ConnectToServer(VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_RegisterObjectCB(VG_DRM_OBJECT_TYPE object_type, VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_CreateObject(VG_DRM_OBJECT_TYPE object_type, VGC_DRM_HANDLE *obj_handle);
VGC_DRM_STATUS VGDRM_DestroyObject(VG_DRM_OBJECT_TYPE object_type, VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_MaintenanceObjectCB(VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_SessionObjectCB(VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_CreateMaintenanceObject(VGC_DRM_HANDLE *obj_handle);
VGC_DRM_STATUS VGDRM_CreateSessionObject(VGC_DRM_HANDLE *obj_handle);
VGC_DRM_STATUS VGDRM_DestroyMaintenanceObject(VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_DestroySessionObject(VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS VGDRM_ProcessMaintenanceObject(VGC_DRM_HANDLE object_handle);
VGC_DRM_STATUS VGDRM_ProcessSessionObject(VGC_DRM_HANDLE object_handle);
VGDRM_SAC_STATUS VGDRM_ConvertDRMSessionStatusToAPPStatus(ULONG status_flags);
VGDRM_SAC_STATUS VGDRM_ConvertDRMMaintenanceStatusToAPPStatus(ULONG status_flags);
VGDRM_SAC_STATUS VGDRM_GetSACErrorCode(void);
BOOLEAN VGDRM_IsSACRetryAllowed(VGDRM_RETRY_ERROR_TYPE drm_error_type);
BOOLEAN VGDRM_IsStbIPAddressAvailable(void);
BOOLEAN VGDRM_IsSecureGatewayURIAvailable(void);
STATUS VGDRM_CreateSession(void);
STATUS VGDRM_DestroySession(void);
void VGDRM_SetSACRetryCount(VGDRM_RETRY_ERROR_TYPE drm_error_type);
void VGDRM_GetObjectHandle(VG_DRM_OBJECT_TYPE obj_type, VGC_DRM_HANDLE *handle);
void VGDRM_CacheObjectHandle(VG_DRM_OBJECT_TYPE obj_type, VGC_DRM_HANDLE handle);
void VGDRM_CacheObjectStatus(VG_DRM_OBJECT_TYPE obj_type, ULONG *status);
void VGDRM_SetNetworkStatusCallback(void);
void VGDRM_InitSACInfo(void);
void VGDRM_ResetAllObjectsInfo(void);
void VGDRM_ResetObjectInfo(VG_DRM_OBJECT_TYPE obj_type);
void VGDRM_ResetNumOfSACRetries(void);
void VGDRM_GetSGWURI(SGW_SERVER_DETAILS *sgw_uri);
void VGDRM_GetObjectStatus(VG_DRM_OBJECT_TYPE obj_type, ULONG *status);
void VGDRM_CacheSACErrorCode(VGDRM_SAC_STATUS sac_error);
STATUS CA_SetNetworkStatusCB(NU_INTERFACE_TYPE interface_type, NU_IP_STATUS nw_status);
void CA_SetSGWURI(CA_SGW_SERVER_INFORMATION_EX *ca_sgw_info);
#endif /*VG_DRM_INCLUDED*/

