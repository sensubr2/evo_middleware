/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    CASM
*  Task/Module Name    :    CA Interface Task
*  File Name           :    casm_ev.c
*  Author              :    Chris Power
*  Originated          :    18/12/01
*
*  Description         :    This file contains event's for the CASM internal
*                      :    interface task
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.15  $$Author:   prakashk  $$Date:   Dec 14 2006 15:39:58  $
*
******************************************************************************/

#if CORE >= 40
#define CASM_Q_SIZE                               (64)
#else
#define CASM_Q_SIZE                               (20)  /* CQ45926 */
#endif

#define CORE_TASK_UNKNOWN                         (0xFF)

#define CASM_BASE_EVENT_OFFSET                    0xCA000000

#define CASM_EV_FP_DISPLAY_OVERT                  (CASM_BASE_EVENT_OFFSET + 0x00)
#define CASM_EV_FP_OVERT_TIMER_ALARM              (CASM_BASE_EVENT_OFFSET + 0x01)
#define CASM_EV_FP_DISPLAY_COVERT                 (CASM_BASE_EVENT_OFFSET + 0x02)
#define CASM_EV_FP_COVERT_TIMER_ALARM             (CASM_BASE_EVENT_OFFSET + 0x03)
#define CASM_EV_FP_BITMAP_REMOVED                 (CASM_BASE_EVENT_OFFSET + 0x04)
#define CASM_EV_FP_CANCEL                         (CASM_BASE_EVENT_OFFSET + 0x05)
#define CASM_EV_FP_OVERT_PREEMPTED                (CASM_BASE_EVENT_OFFSET + 0x06)
#define CASM_EV_VF_SEND_CASM_EVENT                (CASM_BASE_EVENT_OFFSET + 0x07)
#define CASM_EV_SV_FECM_ACQUIRED                  (CASM_BASE_EVENT_OFFSET + 0x08)
#define CASM_EV_SV_PF_TABLE_ACQUIRED              (CASM_BASE_EVENT_OFFSET + 0x09)
#define CASM_EV_SV_MULTI_PRICING_TABLE_ACQUIRED   (CASM_BASE_EVENT_OFFSET + 0x0A)
#define CA_EV_PMT_STATUS                          (CASM_BASE_EVENT_OFFSET + 0x0B)
#define CA_EV_ENABLE_CAT                          (CASM_BASE_EVENT_OFFSET + 0x0C)
#define CA_EV_DISABLE_CAT                         (CASM_BASE_EVENT_OFFSET + 0x12)
#define CA_EV_SET_CAS_ID                          (CASM_BASE_EVENT_OFFSET + 0x0D)
#define CA_EV_CAT_STATUS                          (CASM_BASE_EVENT_OFFSET + 0x0E)
#define CA_EV_SERVICE_ENABLED                     (CASM_BASE_EVENT_OFFSET + 0x0F)
#define CA_EV_SERVICE_DISABLED                    (CASM_BASE_EVENT_OFFSET + 0x10)
#define CA_EV_SET_CONTROL_WORD_STATUS             (CASM_BASE_EVENT_OFFSET + 0x11)
#define CA_EV_EVENT_ENQUIRY                       (CASM_BASE_EVENT_OFFSET + 0x13)
#define CA_EV_PPV_OPTIONS_TIMED_OUT               (CASM_BASE_EVENT_OFFSET + 0x14)
#define CA_EV_INTAPP                              (CASM_BASE_EVENT_OFFSET + 0x15)

/*For the EMM Reception Problem after IP to satellite Mode*/
#define CA_EV_FORCE_DISABLE_CAT                   (CASM_BASE_EVENT_OFFSET + 0x16)

#define CA_EV_INT_CAM_ENABLE                      (CASM_BASE_EVENT_OFFSET + 0x17)

#define CA_EV_GET_PURCHASE_BUNDLE                 (CASM_BASE_EVENT_OFFSET + 0x18)

#define CA_EV_CONTENT_ENQUIRY                     (CASM_BASE_EVENT_OFFSET + 0x19)


#define CA_EV_DATA_TO_IRD                         (CASM_BASE_EVENT_OFFSET + 0x1A)
#define CA_EV_TIMER_EXPIRED                       (CASM_BASE_EVENT_OFFSET + 0x1B)

#define CA_EV_TDT_AVAILABLE                       (CASM_BASE_EVENT_OFFSET + 0x1C)
#define CA_EV_SERVICE_BITMAP_AVAILABLE            (CASM_BASE_EVENT_OFFSET + 0x1D)
#define CA_EV_SUB_MONITOR_TIMER_EXPIRED           (CASM_BASE_EVENT_OFFSET + 0x1E)
#define CA_EV_SUB_MONITOR_CONTROL_WORD_CHANGED    (CASM_BASE_EVENT_OFFSET + 0x1F)

#define CASM_EV_OOB_FECM_ACQUIRED                 (CASM_BASE_EVENT_OFFSET + 0x20)
#define CA_EV_FULL_SCREEN_STATE                   (CASM_BASE_EVENT_OFFSET + 0x21)
#define CA_EV_CANCEL_CONTENT_ENQUIRY              (CASM_BASE_EVENT_OFFSET + 0x22)

#define CA_EV_CREATE_CA_SESSION                   (CASM_BASE_EVENT_OFFSET + 0x23)
#define CA_EV_CLOSE_CA_SESSION                    (CASM_BASE_EVENT_OFFSET + 0x24)
#define CA_EV_HANDLE_PRIVATE_ECM_DATA             (CASM_BASE_EVENT_OFFSET + 0x25)
#define CA_EV_VG_SESSION_INIT_STATUS              (CASM_BASE_EVENT_OFFSET + 0x26)
#define CA_EV_VG_NOTIFY_DRM_OBJECT                (CASM_BASE_EVENT_OFFSET + 0x27)
#if 0   /* Will not using below events anymore as DSAM is mandated for SAC2 projects */
#define CA_EV_VG_CREATE_SAC                       (CASM_BASE_EVENT_OFFSET + 0x28)
#define CA_EV_VG_DESTROY_SAC                      (CASM_BASE_EVENT_OFFSET + 0x29)
#endif /* 0 */
#define CA_EV_SET_CLEAR_MODE_PERMISSION           (CASM_BASE_EVENT_OFFSET + 0x2A) /* CQ 1471487 - This event is posted from X_SetClearModePermission to CASM */


/* ULive01486804 - [CASM]-QR Code Support implementation */
#ifdef ENABLE_QR_CODE_SUPPORT
#define CASM_EV_GENERATE_QR_CODE                  (CASM_BASE_EVENT_OFFSET + 0x2B)
#endif /* ENABLE_QR_CODE_SUPPORT */

/* For Verifier requiring GPRSM to send data to HE */
#define CA_EV_SEND_REPORT_DATA                    (CASM_BASE_EVENT_OFFSET + 0x2C)
/* To set updated SGW address with Verifier */
#define CA_EV_SET_SGW_ADDRESS                     (CASM_BASE_EVENT_OFFSET + 0x2D)

#define CA_EV_VG_SESSION_TERM_STATUS		      (CASM_BASE_EVENT_OFFSET + 0x2E)
#define CA_EV_VG_SESSION_RESPONSE 	       	      (CASM_BASE_EVENT_OFFSET + 0x2F)
#define CA_EV_VG_SESSION_OPEN                     (CASM_BASE_EVENT_OFFSET + 0x30)
#define CA_EV_VG_SESSION_CLOSE                    (CASM_BASE_EVENT_OFFSET + 0x31)
#define CA_EV_VG_NOTIFY_DSAM_OBJECT               (CASM_BASE_EVENT_OFFSET + 0x32)
#define CA_EV_VG_CREATE_SAC4                      (CASM_BASE_EVENT_OFFSET + 0x33)
#define CA_EV_VG_PERFORM_PROXIMITY_CHECK          (CASM_BASE_EVENT_OFFSET + 0x34)
#define CA_EV_VG_SET_SGW_ADDRESS                  (CASM_BASE_EVENT_OFFSET + 0x35)

#define CA_EV_DISABLE_EMM                         (CASM_BASE_EVENT_OFFSET + 0x36)
#define CA_EV_SYNC_RETURN                         (CASM_BASE_EVENT_OFFSET + 0x37)
#define CA_EV_VG_DRM_INIT_STATUS                  (CASM_BASE_EVENT_OFFSET + 0x38)
#define CA_EV_VG_DRM_TERM_STATUS                  (CASM_BASE_EVENT_OFFSET + 0x39)

#ifdef ENABLE_HEP_SUPPORT
#define CA_EV_HEP_AUTHORIZATION_REQUEST           (CASM_BASE_EVENT_OFFSET + 0x3A)
#define CA_EV_HEP_PURCHASE_REQUEST                (CASM_BASE_EVENT_OFFSET + 0x3B)
#define CA_EV_HEP_AUTHORIZATION_RESPONSE          (CASM_BASE_EVENT_OFFSET + 0x3C)
#define CA_EV_HEP_PURCHASE_RESPONSE               (CASM_BASE_EVENT_OFFSET + 0x3D)
#define CA_EV_HEP_DESTROY_AUTHORIZATION_STATUS    (CASM_BASE_EVENT_OFFSET + 0x3E)
#endif /* ENABLE_HEP_SUPPORT */
/*ULive01929774*/
#define CASM_EV_REGISTER_DRM_STATUS               (CASM_BASE_EVENT_OFFSET + 0x3F)

#define CA_EV_SEND_GENERIC_NAV_EVENT                (CASM_BASE_EVENT_OFFSET + 0x40)
#define CA_EV_SEND_GENERIC_DRM_EVENT                (CASM_BASE_EVENT_OFFSET + 0x41)
#define CA_EV_NAV_INIT_STATUS                       (CASM_BASE_EVENT_OFFSET + 0x42)
#define CA_EV_PXM_DEVICE_RETEST_EVENT                (CASM_BASE_EVENT_OFFSET + 0x43)
#define CA_EV_PXM_ACTIVITY_STATUS_EVENT                (CASM_BASE_EVENT_OFFSET + 0x44)

#define CASM_EV_KEEP_ALIVE_TEST_REQUEST           (CASM_BASE_EVENT_OFFSET + 0x45)
#define CASM_EV_KEEP_ALIVE_TEST_RESPONSE          (CASM_BASE_EVENT_OFFSET + 0x46)
#define CA_EV_DSAM_PERFORM_OPERATION              (CASM_BASE_EVENT_OFFSET + 0x47)

/*ULive01947189*/
#define CASM_EV_NW_IP_STATUS_UPDATE               (CASM_BASE_EVENT_OFFSET + 0x48)

/*new event to define the decoding start request for live streaming from gateway*/
#define CASM_EV_ENABLE_SERVICE_DRM_CONTENT       (CASM_BASE_EVENT_OFFSET + 0x49)

/*new event to handle license update */
#define CASM_EV_VG_LICENSE_UPDATE                 (CASM_BASE_EVENT_OFFSET + 0x4A)

/*new event to handle FECM timeout */
#define CASM_EV_SV_FECM_TIMEOUT                   (CASM_BASE_EVENT_OFFSET + 0x4B)

/*new event to reset ECM set */
#define CASM_EV_RESET_ECM_SET                     (CASM_BASE_EVENT_OFFSET + 0x4C)

/*new eventto handle overt fingerprint from VGC */
#define CASM_EV_OVERT_FP_FROM_VGC                 (CASM_BASE_EVENT_OFFSET + 0x4D)
/*new eventto handle overt fingerprint from CORE */
#define CASM_EV_OVERT_FP_FROM_CORE                (CASM_BASE_EVENT_OFFSET + 0x4E)

#ifdef IP_CMDC_LINEAR_OFFERS
/* new event to handle offer payload from RMD */
#define CASM_EV_PPD_OFFER_PAYLOAD_FROM_RMD                (CASM_BASE_EVENT_OFFSET + 0x4F)
#endif

#ifdef ENABLE_HEP_SUPPORT

#ifdef PULL_EMM
#define CA_EV_HEP_REQUEST_PULL_EMM                (CASM_BASE_EVENT_OFFSET + 0x50)
#define CA_EV_HEP_PULL_EMM_TIMER_EXPIRED          (CASM_BASE_EVENT_OFFSET + 0x54)
#endif

#define CA_EV_HEP_VIEWED_REQUEST                  (CASM_BASE_EVENT_OFFSET + 0x51)
#define CA_EV_HEP_VIEWED_RESPONSE                 (CASM_BASE_EVENT_OFFSET + 0x52)
#define CA_EV_ACTION_PURCHASE_DATA                (CASM_BASE_EVENT_OFFSET + 0x53)
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#define CA_EV_GATEWAY_CLIENT_CADRM_VIEWING_STATUS   (CASM_BASE_EVENT_OFFSET + 0x55)
#endif
#ifdef ENABLE_VGC_CA_OSD_INFO
#define CASM_EV_OSD_INFO_FROM_VGC                 (CASM_BASE_EVENT_OFFSET + 0x56)
#endif
#ifdef COVERT_FP_EX
#define CASM_EV_HD_FP_DISPLAY_COVERT                  (CASM_BASE_EVENT_OFFSET + 0x57)
#define CASM_EV_HD_FP_COVERT_TIMER_ALARM              (CASM_BASE_EVENT_OFFSET + 0x58)
#define CASM_EV_INPUT_RESOLUTION_UPDATE               (CASM_BASE_EVENT_OFFSET + 0x59)
#define CASM_EV_ENABLE_COVERT_FP                      (CASM_BASE_EVENT_OFFSET + 0x60)
#endif
#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
#define CASM_EV_ENABLE_OVERT_FP                      (CASM_BASE_EVENT_OFFSET + 0x61)
#endif
#ifdef ENABLE_SUPPORT_CDM_v15
#define CA_EV_VG_DRM_HRDNG_WV_VIEWRESTRICT_DEVICE_CAPS  (CASM_BASE_EVENT_OFFSET + 0x62)
#define CA_EV_VG_DRM_HRDNG_WV_VIEWRESTRICT_HDCP_STATUS  (CASM_BASE_EVENT_OFFSET + 0x63)
#endif
#define CASM_EV_FP_RESOLUTION_UPDATE               (CASM_BASE_EVENT_OFFSET + 0x64)
#define CASM_EV_RUN_VERIFIER               (CASM_BASE_EVENT_OFFSET + 0x65)


typedef struct casm_pl_ev_fecm_timeout
{
    HANDLE handle;
}CASM_PL_EV_FECM_TIMEOUT;

typedef struct casm_pl_vf_send_casm_event
{
    ULONG event_id;
    ULONG payload_handle;
}CASM_PL_VF_SEND_CASM_EVENT;

typedef struct casm_pl_set_clear_mode_permission
{
    UBYTE clear_mode_status;
}CASM_PL_SET_CLEAR_MODE_PERMISSION;

typedef struct
{
    TAG connection;
    USHORT program_number;
    USHORT transport_stream_id;
    USHORT original_network_id;
} CA_PL_SERVICE_ENABLED;

typedef struct
{
    TAG connection;
    USHORT program_number;
    USHORT transport_stream_id;
    USHORT original_network_id;
} CA_PL_SERVICE_DISABLED;

typedef struct ca_pl_get_purchase_bundle
{
     TAG connection;
     DVB_EVENT_REF event_ref;
}CA_PL_GET_PURCHASE_BUNDLE;

typedef struct ca_pl_content_enquiry
{
     TAG connection;
     DVB_EVENT_REF event_ref;
     TAG purchase_bundle_tag;
}CA_PL_CONTENT_ENQUIRY;

/*CQ:867886: Payload to cancel the content enquiry*/
typedef struct ca_pl_cancel_content_enquiry
{
    DVB_EVENT_REF event_ref;
}CA_PL_CANCEL_CONTENT_ENQUIRY;

#if defined (ENABLE_DRMSAC_SUPPORT) || defined (ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT)
typedef struct ca_pl_vgds_status
{
    VGDS_OBJECT_TYPE object_type;
    VGC_DRM_HANDLE object_handle;
}CA_PL_VGDS_INFO;
#endif /* ENABLE_DRMSAC_SUPPORT || ENABLE_DRM_MAINTENANCE_OBJECT_SUPPORT */

#ifdef ENABLE_DRMSAC_SUPPORT
typedef struct ca_pl_dsam_operation
{
    CA_DSAM_OPERATION_TYPE dsam_operation;
}CA_PL_DSAM_OPERATION;

typedef struct ca_pl_dsam_info
{
    uint32_t object_handle;
    uint32_t notify_type;
    ULONG cookie;
}CA_PL_DSAM_INFO;

#endif /* ENABLE_DRMSAC_SUPPORT*/

#ifdef VG_SESSION_SUPPORT
typedef struct ca_pl_vg_session_status
{
	ULONG vg_stage;
    ULONG vg_status;
}CA_PL_VG_SESSION_STATUS;

typedef struct ca_pl_vg_session_response
{
    ULONG client_id;
    ULONG session_handle;
    ULONG notification_type;
    ULONG desc_list_length;
    void *tag;
}CA_PL_VG_SESSION_RESPONSE;

typedef struct ca_pl_vg_session_open
{
    SESSION_INFO session_info;
}CA_PL_VG_SESSION_OPEN;

typedef struct ca_pl_vg_session_close
{
    ULONG xconnection;
}CA_PL_VG_SESSION_CLOSE;

typedef struct ca_pl_vg_update_license
{
    ULONG xconnection;
}CA_PL_VG_UPDATE_LICENSE;

typedef struct ca_pl_vgc_overt_fp
{
    ULONG vgc_ofp_object_handle;
}CA_PL_OVERT_FP_FROM_VGC;

typedef struct ca_pl_vgc_overt_fp_from_core
{
    ULONG                   xconnection;
    OVERT_FINGER_PRINT_INFO ofp_info;
}CA_PL_OVERT_FP_FROM_CORE;

#elif defined ENABLE_DRMSAC_SUPPORT
typedef struct ca_pl_vg_drm_status
{
    ULONG vgdrm_runlevel;
    ULONG vgdrm_status;
    ULONG vgdrm_handle;
}CA_PL_VG_DRM_STATUS;

#endif /* VG_SESSION_SUPPORT */

/* ULive01486804 - [CASM]-QR Code Support implementation */
#ifdef ENABLE_QR_CODE_SUPPORT
typedef struct pl_casm_qr_code_msg
{
    QR_CODE_REQ_TYPE req_type;
    ULONG            data_size;
    UBYTE            *buffer;
    UBYTE            palette_size;
    TAG              payload_tag;
    ULONG            payload_length;
} PL_CASM_QR_CODE_MSG;
#endif /* ENABLE_QR_CODE_SUPPORT */

/* ULive01718156: SAC4 support for HouseHold Filtering and Bill on View */
#ifdef ENABLE_SECURE_HOME_NETWORK_SUPPORT
typedef struct ca_pl_create_sac4
{
    VGC_DRM_HANDLE session_handle;
}CA_PL_CREATE_SAC4;

typedef struct ca_pl_proximity_check
{
    VGC_DRM_HANDLE session_handle;
}CA_PL_PROXIMITY_CHECK;
#endif

typedef struct  pl_casm_sync_return
{
    GCA_STATUS status;
    TAG handle;
}PL_CASM_SYNC_RETURN;

typedef struct _keep_alive_test_data_
{
    ULONG request_id;
    ULONG test_result_bitmap;
}KEEP_ALIVE_TEST_DATA;

typedef struct casm_pl_keep_alive_request
{
    KEEP_ALIVE_TEST_DATA test_data;
}CASM_PL_KEEP_ALIVE_TEST_REQUEST;

typedef struct casm_pl_keep_alive_response
{
    ULONG request_id;
}CASM_PL_KEEP_ALIVE_TEST_RESPONSE;

typedef struct ca_pl_enable_stream_drm_content
{
    TAG connection;
}CA_PL_ENABLE_STREAM_DRM_CONTENT;

typedef struct ca_purchase_data_req_pl
{
    CA_PURCHASE_REQ_TYPE    req_type;
    ULONG                   offer_id;
    TAG                     price_tag;
}CA_PURCHASE_DATA_REQ_PL;

typedef struct ca_pl_vgc_osd_info
{
    uint32_t vgc_osd_info_object_handle;
}CA_PL_OSD_INFO_FROM_VGC;

#ifdef COVERT_FP_EX
typedef struct ca_pl_enable_covert_fp
{
    BOOLEAN enable_covertfp;
}CA_PL_ENABLE_COVERT_FP;
#endif

#ifdef ENABLE_NEW_FINGER_PRINT_HANDLING
typedef struct ca_pl_enable_overt_fp
{
    BOOLEAN enable_overtfp;
}CA_PL_ENABLE_OVERT_FP;
#endif


int SendCasmEvent(ULONG event_id, void *payload, UBYTE payload_size);

int SendCasmEventDlyLoop(ULONG event_id, void *payload, UBYTE payload_size);


