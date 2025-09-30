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
*  Task/Module Name    :    DSAM Object related functions
*  File Name                  :    vg_dsam.h
*  Author                      :    Ramesh Arsam
*  Originated                 :
*
*  Description                :    This file contains the DSAM support functions
*                                  :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:    $
*
******************************************************************************/
#ifndef VG_DSAM_INCLUDED
#define VG_DSAM_INCLUDED

/*Macros*/

/*Enums*/

/*Structures*/
typedef struct dsam_object
{
    uint32_t handle;
    CA_DSAM_OPERATION_TYPE current_operation_state;
}DSAM_OBJECT;

typedef struct activation_sac_status
{
    uint32_t sac_status;
    uint32_t sac_error;
    uint32_t sac_extended_error;
}ACTIVATION_SAC_STATUS;


/*ULive01929774*/
#ifndef MAX_DRM_SERVICE_STATUS_CLIENT_LIMIT
#define MAX_DRM_SERVICE_STATUS_CLIENT_LIMIT     (1)
#endif

/*!< Activated Over-The-Air (via the broadcast) */
#define CA_DSAM_ACTIVATION_TYPE_ONE_WAY        VGC_DSAM_ACTIVATION_TYPE_ONE_WAY

/*!< Activated via Secure Authenticated Channel with the headEnd */
#define CA_DSAM_ACTIVATION_TYPE_TWO_WAY        VGC_DSAM_ACTIVATION_TYPE_TWO_WAY

#define CA_DSAM_ACTIVATION_NOTIFY_TYPE_ACTIVATION  0x1
#define CA_DSAM_ACTIVATION_NOTIFY_TYPE_SAC         0x2
#define CA_DSAM_ACTIVATION_NOTIFY_TYPE_SERVICES    0x4

typedef struct drm_service_activation_status_info
{
    uint32_t   drma_status;
    uint32_t   drma_activation_type;
}DRM_SERVICE_ACTIVATION_STATUS_INFO;

typedef struct drm_services_status_info
{
    uint32_t   active_services;
}DRM_SERVICE_SERVICES_STATUS_INFO;

/*ULive01929774*/
typedef struct drm_service_notify_request
{
     ULONG type;
     ULONG activation_type;
}DRM_SERVICE_NOTIFY_TYPE;

typedef struct drm_service_status
{
    UBYTE activation_status;
    ULONG sac_status;
    ULONG sac_error;
    ULONG service_status;
}DRM_SERVICE_STATUS;

typedef void (*DRM_SERVICE_STATUS_NOTIFY_CB)(ULONG, DRM_SERVICE_STATUS);

typedef struct drm_service_status_client_info
{
    DRM_SERVICE_NOTIFY_TYPE service_request;
    DRM_SERVICE_STATUS_NOTIFY_CB service_cb_func;
}DRM_SERVICE_STATUS_CLIENT_INFO;

typedef struct drm_service_status_info
{
    DRM_SERVICE_ACTIVATION_STATUS_INFO activation;
    DRM_SERVICE_SERVICES_STATUS_INFO   services;
}DRM_SERVICE_STATUS_INFO;


USHORT CA_RegisterForDRMServiceStatus(DRM_SERVICE_NOTIFY_TYPE service_request, DRM_SERVICE_STATUS_NOTIFY_CB service_cb_func);
void VGDRM_Support_InitActivationObject(void);
STATUS VGDRM_Support_DestroyActivationObj(void);
void VGDRM_Support_ResetActivationObjectInfo(void);
void VGDRM_Support_ProcessActivationObj(void *payload);
void VGDRM_Support_ActionDsamPerformOperation(void *payload);
void VGDRM_Support_ActionDsamSetSGWAddress(void);
STATUS VGDRM_Support_GetActivationStatus(VGDRM_DRMA_STATUS *p_app_status);
/*ULive01929774*/
void VGDRM_Support_DRMServiceStatusClientRegistrationHdlr(void *payload);
void VGDRM_Support_InitDRMServiceStatusInfo(void);
VGDRM_DRMA_STATUS VGDRM_CheckActivationStatusUpdate(void);
void VGDRM_Support_GetActivationObjectHandle(uint32_t *handle);

#ifdef FEATURE_DASH_WIDEVINE_DRM
void VGDRM_RemoveWVProvisonCertificate(void);
void VGDRM_RemoveServiceCertificate(void);
STATUS VGDRM_Support_CheckWidevineDRMHardeningService(void);
#endif
STATUS VGDRM_Support_GetLastReceptionData(uint32_t *type, uint32_t *timedate);
#endif /*VG_DSAM_INCLUDED*/

