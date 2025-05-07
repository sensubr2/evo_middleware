/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE Version 1.0
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  intevent.h
*  Author              :  John Wood
*  Originated          :  26/04/96 14:35:37
*
*  Description         :  Event internal to Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.37  $$Author:   ramaraom  $$Date:   Nov 13 2006 17:13:10  $
*
******************************************************************************/

#ifndef INTEVENT_HEADER
#define INTEVENT_HEADER

#define SVM_API_WAIT_TICKS      (5)
#define SVM_API_TRY_TIMES       (3)

#define SVM_INT_OFFSET                            0x45000000UL

#define INVALID_DEVICE              (0xFFFFFFFF)

#define DRM_LICENSE_ID_LENGTH     (32)


#define SVM_EV_SELECT_AV_SERVICE            (SVM_INT_OFFSET + 0x01)
typedef struct
{
    SERVICE_REF service_ref;
    XCONNECTION xconnection;
    BOOLEAN     service_change_on_same_xconn;
} SVM_PL_SELECT_AV_SERVICE;


#define SVM_EV_MANUAL_TUNE                    (SVM_INT_OFFSET + 0x02)
typedef struct
{
    XCONNECTION xconnection;
    DELIVERY_DESC delivery;
} SVM_PL_MANUAL_TUNE;


#define SVM_EV_FAV_SERVICE                    (SVM_INT_OFFSET + 0x03)
typedef struct
{
    XCONNECTION xconnection;
    UBYTE fav_service;
} SVM_PL_FAV_SERVICE;


#define SVM_EV_CHOSEN_AUDIO_LANG            (SVM_INT_OFFSET + 0x04)
typedef struct
{
    LANG_PREF preference_level;
    ISO639 lang_selected;
} SVM_PL_CHOSEN_AUDIO_LANG;

#ifdef ENABLE_SUBT_SUPPORT
#define SVM_EV_CHOSEN_SUBTITLES_LANG        (SVM_INT_OFFSET + 0x05)
typedef struct
{
    LANG_PREF preference_level;
    ISO639 lang_selected;
    SUBTITLE_INFO subtitle_info;
} SVM_PL_CHOSEN_SUBTITLES_LANG;


#define SVM_EV_ACTIVATE_SUBTITLES            (SVM_INT_OFFSET + 0x06)
typedef struct
{
    XCONNECTION xconnection;
} SVM_PL_ACTIVATE_SUBTITLES;


#define SVM_EV_DEACTIVATE_SUBTITLES            (SVM_INT_OFFSET + 0x07)
typedef struct
{
    XCONNECTION xconnection;
} SVM_PL_DEACTIVATE_SUBTITLES;
#endif /* ENABLE_SUBT_SUPPORT */


#define SVM_EV_ACTIVATE_SIGNAL_LEVEL        (SVM_INT_OFFSET + 0x08)
typedef struct
{
    XCONNECTION xconnection;
    BOOLEAN is_enabled;
} SVM_PL_ACTIVATE_SIGNAL_LEVEL ;


#define SVM_EV_SEND_SIGNAL_LEVEL            (SVM_INT_OFFSET + 0x09)
typedef struct
{
    XCONNECTION xconnection;
} SVM_PL_SEND_SIGNAL_LEVEL ;


#define SVM_EV_NONE                            (SVM_INT_OFFSET + 0x0A)
/* NO PAYLOAD */


#define SVM_EV_SYNC_RETURN                    (SVM_INT_OFFSET + 0x0B)

#define SVM_EV_STOP_VIDEO_DECODING            (SVM_INT_OFFSET + 0x0C)
typedef struct
{
    XCONNECTION xconnection;
    VIDEO_STOP_MODES stop_mode;
} SVM_PL_STOP_VIDEO_DECODING;


#define SVM_EV_START_VIDEO_DECODING            (SVM_INT_OFFSET + 0x0D)
typedef struct
{
    XCONNECTION xconnection;
} SVM_PL_START_VIDEO_DECODING;


#define SVM_EV_STOP_AUDIO_DECODING            (SVM_INT_OFFSET + 0x0E)
typedef struct
{
    XCONNECTION xconnection;
} SVM_PL_STOP_AUDIO_DECODING;


#define SVM_EV_NEW_COMPOSITE_STD            (SVM_INT_OFFSET + 0x0F)
typedef struct
{
    VIDEO_STANDARDS video_standard;
    DEF_LINE_STD line_standard;
} SVM_PL_NEW_COMPOSITE_STD;


#define SVM_EV_NEW_LNB_CONFIG                (SVM_INT_OFFSET + 0x10)
typedef struct
{
    LNB_CONFIG config;
} SVM_PL_NEW_LNB_CONFIG;

#define SVM_EV_FIND_SIGNAL_QUALITY          (SVM_INT_OFFSET + 0x11)
typedef struct _SVM_PL_SIGNAL_XCONN
{
    XULONG xconnection;
    PL_SIGNAL_QUALITY_XT*  signal_quality;
} SVM_PL_SIGNAL_XCONN;

#define SVM_EV_ENABLE_COMPONENT             (SVM_INT_OFFSET + 0x13)
typedef struct
{
    XCONNECTION xconnection;
    COMPONENT_TYPE component_type;
    BOOLEAN enable;
} SVM_PL_ENABLE_COMPONENT;


#define SVM_EV_SELECT_COMPONENT             (SVM_INT_OFFSET + 0x14)
typedef struct
{
    XCONNECTION xconnection;
    SERVICE_REF service_ref;
    UBYTE tag;
} SVM_PL_SELECT_COMPONENT;


#define SVM_EV_CREATE_XCONNECTION            (SVM_INT_OFFSET + 0x15)
typedef struct
{
    XCONNECTION xconnection;
    UBYTE resource_to_share;
}SVM_PL_CREATE_XCONNECTION;


#define SVM_EV_RUN_XCONN                    (SVM_INT_OFFSET + 0x16)
typedef struct
{
    XCONNECTION xconnection;
} SVM_PL_RUN_XCONN;


#define SVM_EV_STOP_XCONN                    (SVM_INT_OFFSET + 0x17)
typedef struct
{
    XCONNECTION xconnection;
    XSTOP_MODE stop_mode;
    ULONG       error_code;
}  SVM_PL_STOP_XCONN;


#define SVM_EV_FREE_XCONNECTION                (SVM_INT_OFFSET + 0x18)
typedef struct
{
    XCONNECTION xconnection;
} SVM_PL_FREE_XCONNECTION;


#define  SVM_EV_NEW_PLAYBACK_PMT            (SVM_INT_OFFSET + 0x19)
typedef struct
{
    XCONNECTION xconnection;
}SVM_PL_NEW_PLAYBACK_PMT;


#define SVM_EV_CHECK_PENDING_XCONNECTIONS    (SVM_INT_OFFSET + 0x1A)
/* No payload */


#define SVM_EV_TUNING_MONITORING            (SVM_INT_OFFSET + 0x1B)

/*! \ tuning monitoring info */
typedef struct
{
  TUNING_MONITORING_PARAM_TYPE tuning_mon_param_type;
  FRONTEND_INFO                tuner_info;
#ifdef CDI
  union
  {
    SERVICE_REF     service_ref;
    DELIVERY_DESC   delivery_desc;
  } tuning_mon_params;
#endif
} SVM_TUNING_MONITORING_INFO;

typedef struct
{
  SVM_TUNING_MONITORING_INFO mon_info;
}SVM_PL_TUNING_MONITORING;

#define SVM_EV_END_TUNING_MONITORING        (SVM_INT_OFFSET + 0x1C)
typedef struct
{
    XCONNECTION xconnection;
}SVM_PL_END_TUNING_MONITORING;


#define SVM_EV_SERVICE_PMT_STATUS            (SVM_INT_OFFSET + 0x1D)
/* possible values for PMT status to be returned */
#define SVM_SERVICE_UNAVAILABLE 0
#define SVM_SERVICE_NEW_VERSION 1
typedef struct
{
  TAG pmt_context;
} SVM_PL_SERVICE_PMT_STATUS;


#define SVM_EV_CA_STOP_DECODING             (SVM_INT_OFFSET + 0x1E)

#define SVM_EV_CA_START_DECODING            (SVM_INT_OFFSET + 0x1F)

/* the same payload in both events */
typedef struct
{
    TAG xconnection;
    USHORT elementary_pid;
} SVM_PL_CA_DECODING_CONTROL;

/* Ulive01755421: Query of diagnostics parameters should happen in APP Task context.
   Because if this happens in service monitor context, there is possibility of accessing
   invalid memory, as we are doing sync post of 1 second timeout. */
/* If required later, need to reuse it. So only keeping the event as it is. */
#if 0
#define SVM_EV_GET_DIAGNOSTIC_PARAM         (SVM_INT_OFFSET + 0x20)
typedef struct
{
    DIAGNOSTIC_TYPE       diagnostic_type;
    DIAGNOSTIC_PARAMETER* diagnostic_parameter;
} SVM_PL_GET_DIAGNOSTIC_PARAM;
#endif

#define SVM_EV_ENABLE_PMT_SERVICE            (SVM_INT_OFFSET + 0x21)
typedef struct
{
    XCONNECTION                xconnection;
    USHORT                    service_id;
} SVM_PL_ENABLE_PMT_SERVICE;


#define SVM_EV_DISABLE_PMT_SERVICE            (SVM_INT_OFFSET + 0x22)
typedef struct
{
    XCONNECTION                xconnection;
} SVM_PL_DISABLE_PMT_SERVICE;


#define SVM_EV_ENABLE_CA_SERVICE            (SVM_INT_OFFSET + 0x23)
typedef struct
{
    XCONNECTION                xconnection;
} SVM_PL_ENABLE_CA_SERVICE;


#define SVM_EV_DISABLE_CA_SERVICE            (SVM_INT_OFFSET + 0x24)
typedef struct
{
    XCONNECTION                xconnection;
} SVM_PL_DISABLE_CA_SERVICE;


/* Note: The following does not have an associated payload */
#define SVM_EV_AC3_PREFERENCE_CHANGE        (SVM_INT_OFFSET + 0x25)

#define SVM_EV_STEP_SCAN_START_SEARCH       (SVM_INT_OFFSET + 0x26)
typedef struct
{
    XCONNECTION          xconnection;
    USHORT               num_entries;
    const DELIVERY_DESC *search_table;
} SVM_PL_STEP_SCAN_START_SEARCH;

/* Note: The following does not have an associated payload */
#define SVM_EV_ABORT_STEP_SCAN_SEARCH      (SVM_INT_OFFSET + 0x27)

#define SVM_EV_NEW_LNB_CONFIG_EX            (SVM_INT_OFFSET + 0x28)
typedef struct
{
    UBYTE           lnb_number;
    LNB_CONFIG_EX   lnb_config_ex;
} SVM_PL_NEW_LNB_CONFIG_EX;

#define SVM_EV_CCI_COPY_PROTECTION  (SVM_INT_OFFSET + 0x29)
typedef struct
{
    XCONNECTION xconn;      /*xconnection*/
    UBYTE hdcp_enable;      /* hdcp enable status */
    UBYTE image_constrain;  /* constrain image status */
}SVM_PL_CCI_BLOCK;

typedef enum
{
    HANDLE_COPY_PROTECTION_STATUS,
    HANDLE_RESOLUTION_CHANGED,
    HANDLE_PORT_STATUS
} COPY_PROTECTION;

#define SVM_EV_APPLY_ANALOG_COPY_PROTECTION  (SVM_INT_OFFSET + 0x30)
typedef struct
{
    DEVICE_NO  decoder;     /* decoder id */
    COPY_PROTECTION mv_operation;
    AV_PORT port;
    DISPLAY_RESOLUTION resolution;
    BOOLEAN port_enable;
}SVM_PL_ANALOG_COPY_PROTECTION;

#ifdef TEMPERATURE_CONTROL

/* Note: The following two does not have an associated payload */
#define SVM_EV_CHECK_TEMP_WARN_HDD       (SVM_INT_OFFSET + 0x31)
#define SVM_EV_CHECK_TEMP_WARN_CPU       (SVM_INT_OFFSET + 0x40)


#define SVM_EV_GET_TEMPERATURE_WARNING         (SVM_INT_OFFSET + 0x32)

typedef struct
{
    TEMP_WARNING_STATES *current_warning_state; /* CQ780403 */
    API_DEVICE_TYPE device_type;
    DEVICE_NO device_no;
}SVM_PL_GET_TEMPERATURE_WARNING_STATE;

#endif /* TEMPERATURE_CONTROL */

#ifdef ENABLE_STB_TTXT_SUPPORT
#define SVM_EV_ACTIVATE_TELETEXT             (SVM_INT_OFFSET + 0x33)
#define SVM_EV_DEACTIVATE_TELETEXT            (SVM_INT_OFFSET + 0x34)
typedef struct
{
    XCONNECTION xconnection;
    TAG osd_tag;
} SVM_PL_TELETEXT;

#define SVM_EV_SEND_TELETEXT_KEY            (SVM_INT_OFFSET + 0x35)
typedef struct
{
    ULONG teletext_key;
} SVM_PL_TELETEXT_KEY;

#define SVM_EV_SET_TELETEXT_TRANSPARENCY             (SVM_INT_OFFSET + 0x36)
typedef struct
{
    UBYTE transparency_level;
} SVM_PL_SET_TELETEXT_TRANSPARENCY;
#endif /*ENABLE_STB_TTXT_SUPPORT*/

#define SVM_EV_ACTIVATE_SIGNAL_LEVEL_XT        (SVM_INT_OFFSET + 0x37)
typedef struct tagSvmPlActivateSignalLevelXt
{
    XCONNECTION xconnection;
    BOOLEAN is_enabled;
} SVM_PL_ACTIVATE_SIGNAL_LEVEL_XT;

#define SVM_EV_SEND_SIGNAL_LEVEL_XT            (SVM_INT_OFFSET + 0x38)
typedef struct tagSvmPlSendSignalLevelXt
{
    XCONNECTION xconnection;
} SVM_PL_SEND_SIGNAL_LEVEL_XT ;

#define SVM_EV_OVERRIDE_AUDIO_LANG             (SVM_INT_OFFSET + 0x39)
typedef struct
{
    XCONNECTION xconn;
    ISO639 lang_selected;
    COMPONENT_OVERRIDE_SELECTION_TYPE type;
    union
    {
        UBYTE index;
        AUDIO_COMPONENT_TYPE comp_type;
    } value;
} SVM_PL_OVERRIDE_AUDIO_LANG;
#define SVM_EV_PLAY_AUDIO_DATA              (SVM_INT_OFFSET + 0x3A)
/* Structure giving the payload to play the audio clip */
typedef struct tagSvmPlPlayAudioData
{
    AUDIO_DATA_FORMAT format;
    UBYTE *data;
    ULONG size;
    USHORT play_count;
    ULONG *qualifier;
} SVM_PL_PLAY_AUDIO_DATA;

#define SVM_EV_STOP_AUDIO_DATA              (SVM_INT_OFFSET + 0x3B)
/* Structure giving the payload to stop the audio clip */
typedef struct tagSvmPlStopAudioData
{
    ULONG qualifier;
} SVM_PL_STOP_AUDIO_DATA;

#define SVM_EV_REGISTER_SI_MONITORING_TS          (SVM_INT_OFFSET + 0x3C)

#define SVM_EV_CHECK_NULL_CONSUMER          (SVM_INT_OFFSET + 0x3E)

#ifdef ENABLE_SUBT_SUPPORT
#define SVM_EV_CHOSEN_SUBTITLES_TYPE        (SVM_INT_OFFSET + 0x3F)
typedef struct
{
    SUBTITLE_TYPE_PREF sub_type_pref;
} SVM_PL_CHOSEN_SUBTITLES_TYPE;
#endif /* ENABLE_SUBT_SUPPORT */

#define SVM_EV_UPDATE_COMMON_XCONN          (SVM_INT_OFFSET + 0x41)
#define SVM_EV_STEP_SCAN_TIMER_EXPIRED      (SVM_INT_OFFSET + 0x42)
#define SVM_EV_TUNE_TO_SERVICE               (SVM_INT_OFFSET + 0x43)
typedef struct tagSvmPlTuneToService
{
    SERVICE_REF service_ref;
    XCONNECTION xconnection;
    BOOLEAN     service_change_on_same_xconn;
} SVM_PL_TUNE_TO_SERVICE;

#ifdef CORE_STEREOSCOPIC_3D_SUPPORT
#define SVM_EV_3D_SIGNALLING_STATE          (SVM_INT_OFFSET + 0x44)

typedef struct
{
   HDMI_EXTENDED_CONFIG hdmi_config;
   BOOLEAN update_cache_data;
} SVM_PL_3D_SIGNALLING_STATE;

#endif /* CORE_STEREOSCOPIC_3D_SUPPORT */

#ifdef ENABLE_SUBT_SUPPORT
#define SVM_EV_CHOSEN_SUBTITLES_CC_PREF     (SVM_INT_OFFSET + 0x45)
typedef struct
{
  XCONNECTION xconnection;
  SUBTITLE_USER_PREF sub_user_pref;
} SVM_PL_CHOSEN_SUBTITLES_CC_PREF;
#endif /* ENABLE_SUBT_SUPPORT */

#ifdef ENABLE_USB_FRONTEND_SUPPORT
#define SVM_EV_EXTERNAL_FRONTEND_UPDATE        (SVM_INT_OFFSET + 0x46)
typedef struct tagSvmPlExternalFrontEndUpdate
{
    ULONG min_freq;
    ULONG max_freq;
    ULONG tuner_mode;
    HDI_PNP_DEVICE_EVENT  event;
    PRODUCER_DEV_TYPE tuner_type;
    UBYTE  tuner_no;
} SVM_PL_EXTERNAL_FRONTEND_UPDATE;
#endif

#define SVM_EV_UPDATE_NUM_OF_TUNERS        (SVM_INT_OFFSET + 0x47)
typedef struct tagSvmPlNumOfTuners{
    PRODUCER_DEV_TYPE prod_type;
    UBYTE num_of_tuners;
} SVM_PL_UPDATE_NUM_OF_TUNERS;

#define SVM_EV_GET_CONTEXT                  (SVM_INT_OFFSET + 0x48)
typedef struct tagsvmplcontext
{
    CONTEXT_ID  context_id;
    ULONG       context_type_mask;
    CONTEXT     *context;
} SVM_PL_CONTEXT;

#define SVM_EV_GET_CONTEXT_ID               (SVM_INT_OFFSET + 0x49)
typedef struct tagsvmplgetcontextid
{
    XCONNECTION xconn;
    CONTEXT_ID  *context_id;
} SVM_PL_GET_CONTEXT_ID;

#define SVM_EV_GET_USED_CONTEXTS            (SVM_INT_OFFSET + 0x4A)
typedef struct tagsvmplusedcontext
{
    USHORT *used_no_contexts;
} SVM_PL_USED_CONTEXT;

#define SVM_EV_UPDATE_CONTEXT               (SVM_INT_OFFSET + 0x4B)
#define SVM_EV_SWAP_CONTEXT                 (SVM_INT_OFFSET + 0x4C)
typedef struct tagsvmplswapcontext
{
    CONTEXT_ID context_a;
    CONTEXT_ID context_b;
} SVM_PL_SWAP_CONTEXT;

#define SVM_EV_CREATE_CONTEXT               (SVM_INT_OFFSET + 0x4D)
typedef struct tagsvmplcreatecontext
{
    FEATURE_ID feature_id;
    CONTEXT_ID  *context_id;
} SVM_PL_CREATE_CONTEXT;


#define SVM_EV_DESTROY_CONTEXT               (SVM_INT_OFFSET + 0x4E)
typedef struct tagsvmpldestroycontext
{
    CONTEXT_ID  context_id;
} SVM_PL_DESTROY_CONTEXT;


#ifdef ENABLE_DRMSAC_SUPPORT
#define SVM_EV_SAC_STATUS     (SVM_INT_OFFSET + 0x50)
typedef struct
{
  SAC_STATUS sac_status;
}SVM_PL_SAC_STATUS;
#endif /* ENABLE_DRMSAC_SUPPORT */


#define SVM_EV_DRM_LICENSE_ACQUIRED     (SVM_INT_OFFSET + 0x51)
typedef struct
{
    XCONNECTION xconnection;
    void * license_identifier_tag;
}SVM_PL_DRM_LICENSE_INFO;

#define SVM_EV_INITIATE_PLAY_TO_HTTP   (SVM_INT_OFFSET + 0x52)

/* Used for creating a PSeudo Xconnection which doesn't involve any devices as a normal
   xconnection */
#define SVM_EV_CREATE_PSEUDO_XCONN          (SVM_INT_OFFSET + 0x53)

/* Used for Running a PSeudo Xconnection  */
#define SVM_EV_RUN_PSEUDO_XCONN            (SVM_INT_OFFSET + 0x54)

/* Used for DRM License Status handling  */
#define SVM_EV_DRM_LICENSE_STATUS       (SVM_INT_OFFSET + 0x55)

typedef struct tag_svm_pl_drm_license_status
{
    XCONNECTION xconnection;
    ULONG       drm_license_status;

}SVM_PL_DRM_LICENSE_STATUS;

/* Used for handle error action failure  */
#define SVM_EV_REMOTE_ACTION_ERROR      (SVM_INT_OFFSET + 0x56)

typedef struct tag_svm_pl_remote_action_error
{
    FEATURE_ID  feature_id;
    REMOTE_ACTION_IDENTIFIER identifier;
    ULONG error_code;

}SVM_PL_REMOTE_ACTION_ERROR;

#define SVM_EV_NW_IP_STATUS_UPDATE     (SVM_INT_OFFSET + 0x57) /*ULive01926749*/


#define  SVM_EV_LICENSE_DATA_FROM_MGW            (SVM_INT_OFFSET + 0x58)
typedef struct
{
    XCONNECTION xconnection;
    void* license_id_tag;
    ULONG license_id_len;
    void* license_blob_tag;
    ULONG license_blob_len;
}SVM_PL_LICENSE_DATA_FROM_MGW;

#define  SVM_EV_PMT_DATA_FROM_MGW            (SVM_INT_OFFSET + 0x59)
typedef struct
{
    XCONNECTION xconnection;
    void*  pmt_mem_tag;
}SVM_PL_NEW_PMT_DATA;

/* Used for registering callback to receive transfer/streaming notifications */
#define  SVM_EV_SET_CORE_NOTIFICATION_CLBK      (SVM_INT_OFFSET + 0x5A)
typedef struct
{
    FP_CORE_NOTIFICATION_HANDLER_CB notify_cb;
    const UBYTE *client;
    ULONG event_mask;
}SVM_PL_CORE_NOTIFICATION_CLBK;

/*Event to signal status of MGW to SVM*/
#define  SVM_EV_SIGNAL_STATUS_FROM_MGW            (SVM_INT_OFFSET + 0x5B)
typedef struct
{
    XCONNECTION xconnection;
    ULONG  signal_status;
}SVM_PL_SIGNAL_STATUS_FROM_MGW;


/*Event for ca drm viewing problem */
#define  SVM_EV_CADRM_VIEWING_PROBLEM             (SVM_INT_OFFSET + 0x5C)
typedef struct tag_svm_pl_cadrm_viewing_problem
{
    XCONNECTION xconnection;
    ULONG       ca_viewing_problem;
    ULONG       drm_license_status;
}SVM_PL_CADRM_VIEWING_PROBLEM;

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY

/* Check and configure common xconn on signal loss received from a xconn */
#define  SVM_EV_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS  (SVM_INT_OFFSET + 0x5D)

typedef struct tag_svm_pl_check_common_xconn_on_signal_loss
{
    XCONNECTION xconnection;
}SVM_PL_CHECK_COMMON_XCONN_ON_SIGNAL_LOSS;

#define SVM_EV_XCON_RECONFIG_RESOURCE            (SVM_INT_OFFSET + 0x5E)
typedef struct
{
    XCONNECTION xconnection;
    XFRONTEND_TYPE frontend_type;
    UBYTE resource_to_share;
} SVM_PL_RECONFIG_XCONN;
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */

#ifdef ENABLE_DATA_SERVICE
#define SVM_EV_DATA_SERVICE_PMT_RECEIVED        (SVM_INT_OFFSET + 0x5F)

typedef struct _SVM_PL_DATA_SERVICE_PMT_RECEIVED_
{
    XCONNECTION xconnection;
    USHORT      service_id;
} SVM_PL_DATA_SERVICE_PMT_RECEIVED;


#endif /* ENABLE_DATA_SERVICE */

#ifdef ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY
#define SVM_EV_REG_DELIVERY_DESC            (SVM_INT_OFFSET + 0x60)
#endif /* ENABLE_HYBRID_MODE_MULTIPLE_DELIVERY */

#define SVM_EV_REGISTER_FRONT_END_TYPES            (SVM_INT_OFFSET + 0x61)
typedef struct
{
    FRONTEND_TYPE *frontend_type;
    UBYTE num_of_frontend_types;
} SVM_PL_REGISTER_FRONT_END_TYPES;

#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
#define SVM_EV_MASS_STORAGE_DEVICE_ATTACH_NOTIFICATION    (SVM_INT_OFFSET + 0x62)

#define MAX_DEVICE_NAME_LENGTH                  (36)
typedef struct
{
    UBYTE device_name[MAX_DEVICE_NAME_LENGTH];
    ULONG dev_name_length;
    void *PnPDevInfo;
    void* pnp_dev_status;
} SVM_PL_NON_XTVFS_DEVICE_ATTACH_INFO;
#endif

#ifdef HDTV
#define SVM_EV_SET_HD_RESOLUTION    (SVM_INT_OFFSET + 0x63)

typedef struct
{
    AV_PORT av_port;
    VIDEO_MODE video_mode;
} SVM_PL_HD_RESOLUTION_INFO;
#endif

#define SVM_EV_STEP_SCAN_TUNE_NEXT_INDEX    (SVM_INT_OFFSET + 0x64)

#define SVM_EV_OFP_FROM_CASM    (SVM_INT_OFFSET + 0x65)
typedef struct tag_svm_pl_ofp
{
    XCONNECTION             xconnection;
    OVERT_FINGER_PRINT_INFO ofp_info;
}SVM_PL_OFP;

#ifdef ENABLE_MEM_STATS
#define  SVM_EV_PERIODIC_MEM_STATS  (SVM_INT_OFFSET + 0x66)
#endif /* ENABLE_MEM_STATS */


/* Used for Vg session open Status handling  */
#define SVM_EV_VG_SESSION_OPEN_STATUS       (SVM_INT_OFFSET + 0x67)

typedef struct tag_svm_pl_vg_session_open_status
{
    XCONNECTION xconnection;
    ULONG       vg_session_open_status;
}SVM_PL_VG_SESSION_OPEN_STATUS;

#ifdef HDTV
#define SVM_EV_GET_EDID              (SVM_INT_OFFSET + 0x68)

typedef struct
{
    AV_PORT av_port;
    UBYTE *edid_buffer;
    USHORT *pBuffer_len;
} SVM_PL_AV_PORT_EDID;
#endif


#define SVM_EV_NETFLIX_COPY_PROTECTION  (SVM_INT_OFFSET + 0x69)

typedef struct
{
    UBYTE hdcp_enable;        /* hdcp enable status */
    UBYTE image_constrain;    /* constrain image status */
    BOOLEAN isBestEffort;              /*is the DRM netflix policy best effort*/
    BOOLEAN is_best_effort_analog;     /* Is Best Effort required for Analog Copy Protection */
}SVM_PL_NETFLIX_BLOCK;


#define SVM_EV_SET_AUDIO_ENCODING_FORMAT             (SVM_INT_OFFSET + 0x70)
typedef struct
{
    ULONG encoding_format;
} SVM_PL_SET_AUDIO_ENCODING_FORMAT;

#define  SVM_EV_CADRM_FINGER_PRINT             (SVM_INT_OFFSET + 0x71)  /*send finger print to vertical devices*/
#define  SVM_EV_CADRM_FINGER_PRINT_FROM_MGW      (SVM_INT_OFFSET + 0x72) /*Process received finger print from MGW*/

/*This structure introduced for sending finger print to vertical devices*/
typedef struct tag_svm_pl_cadrm_finger_print_info
{
    XCONNECTION xconnection;
    OVERT_FINGER_PRINT_INFO  ofp_info;
}SVM_PL_CADRM_FINGER_PRINT_INFO;

#define  SVM_EV_PR_DATA_FROM_MGW            (SVM_INT_OFFSET + 0x73)
typedef struct
{
    XCONNECTION xconnection;
    UBYTE pr_data;
}SVM_PL_NEW_PR_DATA;

#define  SVM_EV_REQUEST_AV_STOP_INTERNAL    (SVM_INT_OFFSET + 0x74)


typedef struct svm_pl_lnb_power_config
{
    UBYTE lnb_no;
    BOOLEAN  lnb_power;
    POLARISATION_MODES polarisation_mode;
}SVM_PL_LNB_POWER_CONFIG;

#define  SVM_EV_LNB_POWER_CTRL    (SVM_INT_OFFSET + 0x75)

#ifdef ENABLE_HOME_TS_UPDATE
#define  SVM_EV_HTUPDATE_ON_SIGNAL_LOSS  (SVM_INT_OFFSET + 0x76)
#endif /*ENABLE_HOME_TS_UPDATE*/

#ifdef HDTV
#define SVM_EV_GET_EDID_STATUS              (SVM_INT_OFFSET + 0x77)

typedef struct
{
    AV_PORT av_port;
    BOOLEAN *status;
} SVM_PL_AV_PORT_EDID_STATUS;
#endif

#define SVM_EV_HDW_CTRL_ACTION            (SVM_INT_OFFSET + 0x78)
typedef struct
{
    HDW_CTRL_ACTION dev_action;
    TAG future_use;
} SVM_PL_HDW_CTRL_ACTION;

#define SVM_EV_AUDIO_RESOURCE_RELEASE           (SVM_INT_OFFSET + 0x79)
#define SVM_EV_AUDIO_RESOURCE_REACQUIRE         (SVM_INT_OFFSET + 0x80)

#define SVM_EV_CONTROL_GFX_CLIENTS              (SVM_INT_OFFSET + 0x81)
typedef struct
{
    BOOLEAN enable;
} SVM_PL_CONTROL_GFX_CLIENTS;

/*xsystem mode helper switch between nexus and CDI mode*/
#define SVM_EV_SWITCH_XSYSTEM_MODE            (SVM_INT_OFFSET + 0x84)
typedef struct
{
    uint32_t system_mode;
} SVM_PL_SWITCH_XSYSTEM_MODE;

#define SVM_EV_SWAP_CONTEXT_COMPONENTS        (SVM_INT_OFFSET + 0x85)

#ifdef ENABLE_USBCAM_SUPPORT

#define SVM_EV_USB_CAM_OPEN                              (SVM_INT_OFFSET + 0x86)
#define SVM_EV_USB_CAM_START_LIVE                    (SVM_INT_OFFSET + 0x87)
#define SVM_EV_USB_CAM_STOP_LIVE                      (SVM_INT_OFFSET + 0x88)
#define SVM_EV_USB_CAM_CLOSE                             (SVM_INT_OFFSET + 0x89)
#define SVM_EV_USB_CAM_UNKNOWN_CAS               (SVM_INT_OFFSET + 0x8A)
#define SVM_EV_CA_START_CAM_TRANSFER_PLAY    (SVM_INT_OFFSET + 0x8B)
#define SVM_EV_USB_CAM_ATTACH_NOTIFICATION  (SVM_INT_OFFSET + 0x8C)

typedef struct svm_pl_notify_unknown_cas
{
    XCONNECTION                xconnection;
} SVM_PL_NOTIFY_UNKNOWN_CAS;

typedef struct svm_pl_usb_cam_attach_info
{
    UBYTE        device_no;
    USHORT      device_type;
    BOOLEAN    isCAM_detected;
} SVM_PL_USB_CAM_ATTACH_INFO;

#endif /* ENABLE_USBCAM_SUPPORT */

#endif /* INTEVENT_HEADER */

