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

#ifndef MAX_VG_SESSIONS
#define     MAX_VG_SESSIONS                              (5)
#endif /*MAX_VG_SESSIONS*/

#define     INVALID_SESSION_HANDLE                      (0x0)
#define     INVALID_XCONNECTION_ID                      (0x0)

#define     VGSS_OPERATION_DESC_LENGTH                      (5)
#define     VGSS_MEDIA_CONNECTION_DESC_LENGTH               (4)
/* ULive01931550 */
#define     VGSS_CONTENT_TYPE_DESC_LENGTH                   (1)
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
#define     VGSS_PID_CHNL_DESC_LENGTH                       (4)

#define     VG_SESSION_PID_CHANNEL_HANDLE_DESC_TAG          (0x38U) /*this should be removed once new VGV header files are checked in*/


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
#ifdef ENABLE_CA_OPERATION_STATUS_HANDLING
    ULONG ca_operation_flag;
#endif
    UBYTE num_streams;
    BOOLEAN ca_operation_status_presence;
}PMT_RESPONSE;

typedef struct vg_session
{
    ULONG                                       xconnection;
    ULONG                                       session_handle;
    ULONG                                       license_object;
    ULONG                                       status_obj_handle;
    VG_SESSION_TYPE                             sessionType;
    VG_SESSION_STATE                            session_state;
    void *                                      session_info_tag;
    DVB_EVENT_REF                               event_ref;
    ULONG                                       pmt_request_id;
    VG_SESSION_DRM_LICENSE_ID_INFO              drm_license_id_info;
    BOOLEAN                                     drm_protected;
    ULONG                                       ca_viewing_problem;
    ULONG                                       drm_authstatus;
    struct vg_session *                         next;
    ULONG                                       vgc_ecm_overt_fp_obj_handle;
#if defined (ENABLE_DEMUX_SHARING) && defined (ENABLE_MEDIA_GATEWAY)
    ULONG                                       session_grp_id;
#endif
    BOOLEAN                                     pmt_request_done;
}VG_SESSION;

void VGSS_InitFreeCASessionObjects(void);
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
void Action_VGSS_UpdateLicenseData(void * payload);
void VGSS_CheckPendingSessions(void);
void VGSS_Initialize(void);
void VGSS_Terminate(VG_ULONG stage);
void VGSS_UpdateCAViewingProblemInSession(ULONG x_connection, ULONG ca_viewing_problem);
VG_SESSION * VGSS_CASession_GetSessionObjectByVGSessionHandle(ULONG   session_handle);
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
VG_SESSION* VGSS_CASession_GetSessionByOfpObjHandle(ULONG ofb_obj_handle);
#endif
ULONG VGSS_GetClientID(void);
void VGSS_PrintDescriptorData(UBYTE *desc_data, ULONG desc_list_length);
#ifdef ENABLE_OPPV_EXPIRY_FROM_UCCS_RCED
void VGSS_ClearRecordExpiryDateFromStoredList(TAG xconnection);
void VGSS_SetEventExpiryDateFromUCCSDataOnEitPfUpdate(TAG xconnection);
#endif
#endif /*VG_SESSION_INCLUDED*/
