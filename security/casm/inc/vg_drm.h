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
#define MAX_SAC_RETRIES_ALLOWED         (1)
#define MAX_SAC_ERRORS_REQUIRE_RETRY    (2)

typedef UBYTE VGDRM_DEVICE_ID[VGDRM_DEVICE_ID_LENGTH];

/*Enums*/
typedef enum vgds_error_types
{
    VGDS_ERROR_TYPE_ONLINE_REQUIRED,
    VGDS_ERROR_TYPE_SECURITY,
    VGDS_MAX_ERRORS_REQUIRE_RETRY
}VGDS_RETRY_ERROR_TYPE;

typedef enum vgdrm_device_type
{
    CA_VGDRM_DEVICE_TYPE_NONE = 0,
    CA_VGDRM_DEVICE_TYPE_STB = 1,
    CA_VGDRM_DEVICE_TYPE_MOBILE_PHONE,
    CA_VGDRM_DEVICE_TYPE_MOBILE_TABLET,
    CA_VGDRM_DEVICE_TYPE_PC,
    CA_VGDRM_DEVICE_TYPE_NON_CISCO_DRM,
    CA_VGDRM_DEVICE_TYPE_ALL
} CA_VGDRM_DEVICE_TYPE;

/*Structures*/
typedef struct vgc_drm_object
{
    VGDS_OBJECT_TYPE  type;
    VGC_DRM_HANDLE    handle;
}VGDS_OBJECT;

typedef struct vgdrm_sac4_session_object
{
    VGC_DRM_HANDLE                      handle;
    ULONG                               object_status;
    CLIENT_SESSION_CB                   callback;
    struct vgdrm_sac4_session_object    *next;
}VGDRM_SAC4_SESSION_OBJECT;

typedef struct vg_sac_retry_errors
{
    ULONG  num_of_sac_retries;
}VGDS_SAC_RETRY_INFO;

/*Function Prototypes*/
STATUS VGDRM_Support_ConnectToServer(VGC_DRM_HANDLE obj_handle);
STATUS VGDRM_Support_RegisterObjectCB(VGDS_OBJECT_TYPE object_type, VGC_DRM_HANDLE obj_handle);
STATUS VGDRM_Support_CreateObject(VGDS_OBJECT_TYPE object_type, VGC_DRM_HANDLE *obj_handle);
STATUS VGDRM_Support_ProcessMaintenanceObject(VGC_DRM_HANDLE obj_handle);
void VGDRM_Support_InitMaintenanceObject(void);
void VGDRM_Support_ProcessDRMObject(void *payload);
void VGDRM_Support_GetSACStatus(VGDRM_SAC_STATUS_INFO *sgw_sac_info);
STATUS VGDRM_Support_DestroyStatusObject(VGC_DRM_HANDLE obj_handle);
STATUS VGDRM_Support_StatusGetStatus(VGC_DRM_HANDLE object_handle, ULONG *status_flags);
VGDRM_SAC_STATUS VGDRM_Support_GetSACErrorCode(void);
void VGDRM_Support_DestroyMaintenanceObj(void);
STATUS VGDRM_Support_DestroyObject(VGDS_OBJECT_TYPE object_type, VGC_DRM_HANDLE obj_handle);
VGDS_OBJECT* VGDRM_GetObject(VGDS_OBJECT_TYPE obj_type);
void VGDRM_CacheDRMAStatus(VGDRM_DRMA_STATUS drma_status);
void VGDRM_GetDRMAStatus(VGDRM_DRMA_STATUS *drma_status);
void VGDRM_Support_InitSAC4(void);
#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
void VGDRM_Support_InitFactoryTestSupportForStreaming(void);
#endif
GCA_STATUS VGDRM_Support_GetDRMAStatus(VGDRM_DRMA_STATUS *drma_status);
GCA_STATUS VGDRM_Support_SetListenerProperties(UBYTE *local_host, USHORT port_num);
GCA_STATUS VGDRM_Support_GetDomainId(UBYTE *app_domain_id, USHORT *app_domain_id_len);
GCA_STATUS VGDRM_Support_GetDeviceId(UBYTE *app_device_id, USHORT *app_device_id_len);
GCA_STATUS VGDRM_Support_GetDomainDeviceListLen(CA_VGDRM_DEVICE_TYPE device_type,
    ULONG *device_list_len);
GCA_STATUS VGDRM_Support_GetDomainDeviceList(CA_VGDRM_DEVICE_TYPE device_type,
    ULONG *device_list_len, VGDRM_DEVICE_ID *device_id_list);
VGDRM_SAC4_SESSION_OBJECT* VGDRM_Support_GetSessionObjectByHandle(VGC_DRM_HANDLE session_handle);
STATUS VGDRM_Support_ProcessSessionObject(VGC_DRM_HANDLE object_handle);
ULONG VGDRM_Support_GetSessionObjectStatus(VGC_DRM_HANDLE session_handle);
STATUS VGDRM_Support_OpenStatusObject(VGC_DRM_HANDLE *status_object_handle);

#if (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT))
void VGDRM_Support_Initialize(void);
void VGDRM_Support_Terminate(void);
void VGDRM_Support_ActionHandleInitState(void *payload);
void VGDRM_Support_ActionHandleTermState(void *payload);
#endif /* (!(defined VG_SESSION_SUPPORT) && (defined ENABLE_DRMSAC_SUPPORT)) */

#ifdef ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT
CA_VGDRM_STATUS VGDRM_Support_CreateSAC2Session(SAC_SESSION_HANDLE *p_session_handle);
CA_VGDRM_STATUS VGDRM_Support_DestroySAC2SessionHandle(SAC_SESSION_HANDLE session_handle);
CA_VGDRM_STATUS VGDRM_Support_EncryptSAC2Packet(SAC_SESSION_HANDLE session_handle,
                                                    SAC2_ENCRYPTION_INFO *p_sac2_encrypt_info);
CA_VGDRM_STATUS VGDRM_Support_DecryptSAC2Packet(SAC_SESSION_HANDLE session_handle,
                                                    SAC2_DECRYPTION_INFO *p_sac2_decrypt_info);
#endif /* ENABLE_HTTP_MSG_ENCRYPTION_SUPPORT */
#endif /*VG_DRM_INCLUDED*/

