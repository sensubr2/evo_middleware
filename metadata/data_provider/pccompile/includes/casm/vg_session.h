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
*  Project Name             :    Generic VG Interface
*  Task/Module Name    :    VG Initialisation and Configuration
*  File Name                  :    vg_session.h
*  Author                       :    Raviraj Bhat
*  Originated                  :
*
*  Description                 :    This file contains the VG Session configuration
*                                   :    functions
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:     $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef VG_SESSION_INCLUDED
#define VG_SESSION_INCLUDED

#define     DRM_RESPONSE_BLOB_LENGTH                (10)
#define     MAX_LICENSE_IDENTIFIER_LENGTH        (32)
#define     MAX_OPEN_SESSION_DESC_SIZE             (512 + CASM_MAX_PURCHASE_BUNDLE_SIZE + MAX_CA_ASSET_ID_LENGTH)
#define     MAX_STREAM_TYPE                                   (10)
#define     MAX_VG_SESSIONS                                   (5)

#define     INVALID_SESSION_HANDLE                      (0x0)
#define     INVALID_XCONNECTION_ID                      (0x0)

#define     VGSS_OPERATION_DESC_LENGTH                      (5)
#define     VGSS_MEDIA_CONNECTION_DESC_LENGTH               (4)
#define     VGSS_SESSION_SERVICE_DESC_LENGTH                (7)
#define     VGSS_FIXED_SSID_DESC_LENGTH                     (1)
#define     VGSS_SESSION_SSID_LENGTH                        (4)
#define     VGSS_SESSION_SSID_TYPE_LENGTH                   (1)  
#define     VGSS_PLAYBACK_DESC_LENGTH                       (1)
#define     VGSS_LICENSE_IDENTIFIER_DESC_FIXED_LENGTH       (2)
#define     VGSS_RECORDING_DESC_LENGTH                      (1)
#define     VGSS_PMT_REQUEST_DESC_LENGTH                    (4)
#define     VGSS_STREAM_DESC_LENGTH                         (4)
#define     VGSS_ASSET_DESC_LENGTH                          (4)

#ifndef MAX_NUM_OF_LIVE_SESSIONS
#define     MAX_NUM_OF_LIVE_SESSIONS                (1)
#endif

typedef enum
{
    VG_SESSION_STATE_INIT,
    VG_SESSION_STATE_PENDING,
    VG_SESSION_STATE_OPENED,
    VG_SESSION_STATE_CLOSED
}VG_SESSION_STATE;

typedef struct vg_session_operation_status_info
{
    ULONG operation_status;
    ULONG ca_operation_flag;
    ULONG drm_operation_flag;
}VG_SESSION_OPERATION_STATUS_INFO;

typedef struct vg_session_drm_license_id_info
{
    void * tag;
    USHORT license_id_length;
}VG_SESSION_DRM_LICENSE_ID_INFO;

typedef struct vg_session_drm_response_blob_info
{
    UBYTE * drm_response_blob;
    HANDLE  drm_response_blob_tag;
    USHORT drm_response_blob_length;

}VG_SESSION_DRM_RESPONSE_BLOB_INFO;

typedef struct vg_session_response_info
{
    VG_SESSION_OPERATION_STATUS_INFO operation_status_info;
    VG_SESSION_DRM_LICENSE_ID_INFO  drm_license_id_info;
    VG_SESSION_DRM_RESPONSE_BLOB_INFO drm_response_blob_info;
}VG_SESSION_RESPONSE_INFO;
typedef struct pmt_request_data
{
   UBYTE *requestDescpBuffer;
   UBYTE *streamListDescpBuffer;
   ULONG requestBufferLen;
   ULONG streamListBufferLen;
}PMT_REQUEST_DATA;

typedef struct _stream_info
{
    ULONG   streamtype;  /*streamtype of the PID*/
    ULONG   es_pid;      /*stream pid number*/ /*USHORT is reserved*/
}STREAM_INFO;

typedef struct _pmt_response_{
    STREAM_INFO streams[MAX_STREAM_TYPE];
    ULONG xconnection;
    ULONG ca_condition_identifier;
    ULONG ca_condition_flag;
    UBYTE num_streams; 
}PMT_RESPONSE;

typedef struct vg_session
{
    ULONG                                       xconnection;
    ULONG                                       session_handle;
    ULONG                                       status_obj_handle;
    VG_SESSION_TYPE                             sessionType;    
    VG_SESSION_STATE                            session_state;
    void *                                      session_info_tag;
    DVB_EVENT_REF                               event_ref;
    ULONG                                       pmt_request_id;
    VG_SESSION_DRM_LICENSE_ID_INFO              drm_license_id_info;
    BOOLEAN                                     drm_protected;
    struct vg_session *                         next;
}VG_SESSION;

void VGSS_InitFreeCASessionObjects(void);
void VGSS_Init(void);
void VGSS_Run(void);
void VGSS_Standby(void);
void VGSS_Activate(void);
void VGSS_Shutdown(void);
void Action_VGSS_HandleInitState(void *payload);
void Action_VGSS_HandleTermState(void *payload);
void VGSS_RegisterCbWithPowerMgr(void);
VG_STATUS VGSS_InitCallback(VG_ULONG vg_stage, VG_ULONG vg_status);
VG_STATUS VGSS_TermCallback(VG_ULONG vg_stage, VG_ULONG vg_status);
void Action_VGSS_ProcessResponse(void* payload);
VG_STATUS VGSS_ClientNotifyCallback(VG_ULONG client_id, VG_ULONG session_handle, 
                    VG_ULONG notification_type,	VG_ULONG desc_list_length, VG_UBYTE* desc_list);
STATUS Action_VGSS_ProcessCloseSession(void *payload);
void Action_VGSS_ProcessOpenSession(void * payload);
void VGSS_CheckPendingSessions(void);
void VGSS_Initialize(void);
void VGSS_Terminate(void);
VG_SESSION * VGSS_CASession_GetSessionObjectByVGSessionHandle(ULONG   session_handle);
ULONG VGSS_GetClientID(void);
void VGSS_PrintDescriptorData(UBYTE *desc_data, ULONG desc_list_length);
#endif /*VG_SESSION_INCLUDED*/
