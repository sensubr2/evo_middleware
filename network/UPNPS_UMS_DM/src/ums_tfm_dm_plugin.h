/*****************************************************************************
*  Copyright (c) 2013  : CISCO Video Technologies Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Content Streaming And Transcoding, Sync And Go
*  Task/Module Name       : UMS Data Manager, Transform(TFM) Plugin
*  File Name              : ums_tfm_dm_plugin.h
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This header file is internal to Transform Plugin
                            module.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _UMS_TFM_DM_PLUGIN_H
#define _UMS_TFM_DM_PLUGIN_H

/* Internal function return status type used for Tranform Plugin */
typedef STATUS UMS_TFM_DM_STATUS;

#define UMS_TFM_DM_FUNC_ENTRY()       UMS_TFM_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"Entry"))
#define UMS_TFM_DM_FUNC_EXIT(status)  UMS_TFM_DM_DBG((CORE_SEVERITY_EXIT,INS_FILE_LINE,__FUNCTION__,"Exit. Status: %X",status))

/* Internal function return status values used for Tranform Plugin */
#define UMS_TFM_DM_STATUS_OK                (0u)
#define UMS_TFM_DM_STATUS_FAILED            (1u)
#define UMS_TFM_DM_STATUS_INVALID_PARAM     (2u)
#define UMS_TFM_DM_STATUS_NO_OBJECTS        (3u)
#define UMS_TFM_DM_STATUS_INVALID_VALUE     (4u)
#define UMS_TFM_DM_STATUS_NO_SUCH_OBJECT    (5u)
#define UMS_TFM_DM_STATUS_RESTR_OBJECT      (6u)

/* TRANSFORMS feature */
#define UMS_DM_TFM_PLUGIN_TRANSFORMS_FEATURE_NAME       "TRANSFORMS"

/*******************************************************************************
    Name of the Transforms Feature supported currently is "Transcoding the
    content into a different media format", which is registered with UMS under
    the below name, the same is visible to UPnP world
*******************************************************************************/
#define UMS_TFM_DM_TRANSFORM_NAME               "Transcode"
#define UMS_TFM_DM_TRANSFORM_FRIENDLY_NAME      "Transcode Video Item"

/* Transform ID Prefix */
#define TFM_ID_PREFIX   "TRFM:"

/* Max transform id length with prefix */
#define TFM_MAX_TRANSFORM_ID_LEN    (20u) /* max 15 digit program id length is handled */

#define TFM_MAX_TRANSFORM_STATE_LEN (16u)

#define TFM_MAX_NUM_PCDB_PARAM_BAG_WITH_TIME       (7u)
#define TFM_MAX_NUM_PCDB_PARAM_BAG_WITHOUT_TIME    (1u)


/* units allowed in UPnP, we'll remove not used during checkin */
#define UNIT_PERCENTAGE  ("pct") /* Percentage */
#define UNIT_PX          ("px") /* Graphical in pixel */
#define UNIT_HZ          ("Hz") /* Frequency in Hertz */
#define UNIT_SEC         ("s") /* Time in seconds */
#define UNIT_BPS         ("bps") /* bits per second */
#define UNIT_FPS         ("fps") /* bits per second */

/* scale values allowed in UPnP, we'll remove not used during checkin */
#define LINEAR_SCALE_STR              "LINEAR"
#define LOGARITHMIC_SCALE_STR         "LOGARITHMIC"

#define UMS_TFM_DM_PLUGIN_PCDB_CLIENT_NAME              "UMS_TFM"
#define UMS_TFM_DM_PLUGIN_MAX_PCDB_SEARCH_SESSIONS      (1u)

/* video and audio mime types */
#define VIDEO_MIME_TYPE_STRING  "video/mp2ts;codecs=\"avc1.42E01E,aac\""// "video/mp4; codecs=\"avc1.42E01E,aac\""
#define AUDIO_MIME_TYPE_STRING  "audio/aac"
#define OUTPUT_MIME_TYPE_STRING "avc1.42E01E, mp4a.40.2" //X-nds-vgtranscode/mpeg"
#define CONSTANT_BIT_RATE       "CBR"
#define VARIABLE_BIT_RATE       "VBR"
#define ASPECT_RATIO            "16x9"
#define VIDEO_FRAME_RATE        "25fps"

/* Max number of list handles */
#define UMS_TFM_PLUGIN_MAX_NUM_OF_LIST_HANDLES          (5u)

/* locator id length in bytes */
#define ITEM_TYPE_LOC_ID_LENGTH             (21)

typedef struct
{
    PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag;
    uint32_t num_of_params;
}UMS_TFM_DM_SEARCH_FILTER;

typedef struct _ums_tfm_dm_error_info
{
    uint32_t error_code;
    const char *upnp_error_text;
}UMS_TFM_DM_ERROR_INFO;

typedef struct _tag_ums_tfm_dm_plugin_pcdb_client
{
    PCDB_CLIENT_HANDLE              handle; /* PCDB client handle */
    PCDB_CLIENT                     info;   /* PCDB client information */
}UMS_TFM_DM_PLUGIN_PCDB_CLIENT;


typedef struct _tag_ums_tfm_dmplugin_pcdb_search_info
{
    uint32_t actual_num_results;        /* To hold the actual no. of result items */
    PCDB_SEARCH_STATUS search_status;   /* Search status */
    PCDB_SESSION_HANDLE search_handle;  /* PCDB search session handle */
}UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO;

typedef struct
{
    PCDB_SESSION_HANDLE PcdbSessionHandle; /* PCDB search session handle */
    ULONG start_index;                     /* Requested start index */
    ULONG total_num_items;                 /* total no. items in the list */
}UMS_TFM_DM_LIST_HANDLE;

typedef struct
{
    PCDB_SESSION_HANDLE session_handle;
    PCDB_UPDATE_SEQ_NO update_seq_no;
    PCDB_RESULT_SYSTEM_DLIST rec_prog_id_list;
    USHORT                   rec_prog_id_count;
}UMS_TFM_DM_STATUS_HANDLE;

typedef struct _g_tfm_plugin_master
{
    OS_EVENT *ums_tfm_dm_pcdb_sync_sem; /* used for pcdb search synchronisation */
    UMS_TFM_DM_PLUGIN_PCDB_CLIENT pcdb_client;
    PCDB_SESSION_HANDLE update_monitor_session_handle;
    UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO pcdb_search[UMS_TFM_DM_PLUGIN_MAX_PCDB_SEARCH_SESSIONS];
    UMS_TFM_DM_LIST_HANDLE tfms_list_handles[UMS_TFM_PLUGIN_MAX_NUM_OF_LIST_HANDLES];
}UMS_TFM_DM_PLUGIN_MASTER;

/* Introduced for transcoding feature */
#define UPNP_ERROR_CANNOT_PROCESS_THE_REQUEST       UMS_CDS_MAKE_UPNP_ERROR_CODE(720u)
#define UPNP_ERROR_NO_SUCH_TFM_RESOURCE             UMS_CDS_MAKE_UPNP_ERROR_CODE(741u)
#define UPNP_ERROR_NO_SUCH_TRANSFORM_TASK           UMS_CDS_MAKE_UPNP_ERROR_CODE(742u)
#define UPNP_ERROR_INVALID_TRANSFORM_TASK           UMS_CDS_MAKE_UPNP_ERROR_CODE(743u)
#define UPNP_ERROR_TRANSFORM_TASK_ACTIVE            UMS_CDS_MAKE_UPNP_ERROR_CODE(744u)
#define UPNP_ERROR_TOO_MANY_TRANSOFRMS              UMS_CDS_MAKE_UPNP_ERROR_CODE(746u)
#define UPNP_ERROR_TOO_MANY_TRANSOFRM_TASKS         UMS_CDS_MAKE_UPNP_ERROR_CODE(747u)

#define UPNP_ERROR_TRANSCODE_INVALID_REQUEST        UMS_CDS_MAKE_UPNP_ERROR_CODE(802u) /* CISCO Vendeor Defined */
#define UPNP_ERROR_MAX_BOOKING_LIMIT_REACHED        UMS_CDS_MAKE_UPNP_ERROR_CODE(803u) /* CISCO Vendeor Defined */
#define UPNP_ERROR_TRANSCODE_QUEUE_FULL             UMS_CDS_MAKE_UPNP_ERROR_CODE(804u) /* CISCO Vendeor Defined */
#define UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED  UMS_CDS_MAKE_UPNP_ERROR_CODE(805u) /* CISCO Vendor Defined  */
#define UPNP_ERROR_TIME_NOT_AVAILABLE               UMS_CDS_MAKE_UPNP_ERROR_CODE(806u) /* CISCO Vendor Defined  */
#define UPNP_ERROR_AWAITING_SOURCE_COMPLETION       UMS_CDS_MAKE_UPNP_ERROR_CODE(807u) /* CISCO Vendor Defined  */

/* string manipulation routines */
void UMS_TFM_DM_Strcpy(char *dst, const char *src);
void UMS_TFM_DM_Strncpy(char *dst, const char *src, size_t n);
ULONG UMS_TFM_DM_Atoi(const char *s);
void PrepareIndexBasedPCDBQueryDataParam(ULONG record_prog_id,
                                         USHORT indx,
                                         ULONG prop_num,
                                         PCDB_QUERY_DATA *query_data);

/* common function used between PVR and Transform Plugins */
STATUS UMS_TFM_DM_GetTranscodeState(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                        ULONG record_prog_id,
                                        USHORT indx,
                                               enum UMS_TFM_TransformTaskState *tfm_state);
STATUS UMS_TFM_DM_GetTranscodeID(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                        ULONG record_prog_id,
                                        ULONG indx,
                                        ULONG *transcode_id);
STATUS UMS_TFM_DM_GetTranscodeFolderName(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                      ULONG record_prog_id,
                                                      ULONG indx,
                                                      UBYTE *transcode_folder_name,
                                                      ULONG len);

STATUS UMS_TFM_DM_GetNumTranscodeEntries(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                ULONG record_prog_id,
                                                USHORT *num_transcode_ids);

STATUS UMS_TFM_DM_GetErrorReasonSet(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                 ULONG record_prog_id,
                                 USHORT indx,
                                 ULONG *error_reason);

STATUS UMS_TFM_DM_GetTranscodeProfileID(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                            ULONG record_prog_id,
                                            ULONG indx,
                                            ULONG *profile_id);
STATUS UMS_TFM_DM_GetTranscodeProgSize(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                    ULONG record_prog_id,
                                       ULONG indx,
                                       xuint64_t *size);

STATUS UMS_TFM_DM_GetTranscodeProgDuration(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                             ULONG record_prog_id,
                                                             USHORT indx,
                                                             ULONG *duration);

STATUS UMS_TFM_DM_GetTranscodePercentage(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                         ULONG record_prog_id,
                                         USHORT indx,
                                         xuint64_t *percentage);

/* Start Transform func */
UMS_TFM_DM_STATUS UMS_TFM_DM_SendStartTransformReq(ULONG object_id,
                                                   ULONG profile_id,
                                                   void *private_data);

/* Cancel Transform func */
UMS_TFM_DM_STATUS UMS_TFM_DM_SendCancelTransformReq(ULONG program_id, void *private_data);

/* Get Transcode item queue position */
UMS_TFM_DM_STATUS UMS_TFM_DM_SendGetQueuePosReq(ULONG trans_program_id, void *private_data);

/* Set Transcode item queue position */
UMS_TFM_DM_STATUS UMS_TFM_DM_SendSetQueuePosReq(ULONG trans_program_id, ULONG queue_position, void *private_data);

/* functions internal to Plugin, prepares response which is sent to UMS when Engine responds */
STATUS UMS_TFM_DM_SendStartTfmRespToUMS(ULONG priv_data, ULONG upnp_error_code, ULONG booking_id);
STATUS UMS_TFM_DM_SendCancelTfmRespToUMS(ULONG priv_data, ULONG upnp_error_code);
STATUS UMS_TFM_DM_SendGetQueuePositionRespToUMS(ULONG priv_data,
                                                ULONG queue_position,
                                                ULONG queue_size,
                                                ULONG upnp_error_code);
STATUS UMS_TFM_DM_SendSetQueuePositionRespToUMS(ULONG priv_data, ULONG upnp_error_code);

/* Search Session Handle routines */
STATUS UMS_TFM_GetFreeSearchSessionHandle(UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO **handle);
void UMS_TFM_FreeSearchSessionHandle(UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO *handle);
bool UMS_TFM_IsValidListHandle(UMS_TFM_DM_LIST_HANDLE *list_handle);

/* function to get transforms list */
struct UMS_TFM_TransformList *UMS_TFM_DM_GetTransformsList(void);

/* List Handle routines */
STATUS UMS_TFM_GetFreeListHandle(UMS_TFM_DM_LIST_HANDLE **list_handle);
void UMS_TFM_FreeListHandle(UMS_TFM_DM_LIST_HANDLE *list_handle);

/* PCDB search callback */
XSTATUS UMS_TFM_DM_PLUGIN_PCDBSearchStatusCB (
                                            PCDB_SESSION_HANDLE session_handle,
                                            PCDB_SEARCH_STATUS search_status,
                                            XULONG num_results,
                                            PCDB_CLIENT_USER_DATA user_data);
XSTATUS UMS_TFM_DM_PLUGIN_PCDBNotifyBatchUpdateCB(PCDB_SESSION_HANDLE session_handle,
                                                  PCDB_UPDATE_SEQ_NO update_seq_no);
STATUS UMS_TFM_DM_HandleTransformResponse(USHORT req_action, ULONG priv_data,
                                    UBYTE *response_desc, USHORT bits_processed,
                                    uint32_t upnp_error_code);

/* Transform Properties list */
STATUS UMS_TFM_DM_GetProgIDFromTfmTaskID(const char *transform_id_str, ULONG *program_id);
STATUS UMS_DM_GetTranscodeBookingStatus(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                          ULONG record_prog_id,
                                          USHORT indx,
                                          PCDB_TRANSCODE_BOOKING_STATUS *booking_status);
STATUS UMS_DM_PrepareProgressMsg(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                          ULONG record_prog_id,
                                          USHORT indx,
                                          BYTE *progress_msg,
                                          ULONG msg_len);
STATUS UMS_DM_MapTfmTaskStateToString(enum UMS_TFM_TransformTaskState state, UBYTE* progress_msg,ULONG len);
#endif /* _UMS_TFM_DM_PLUGIN_H */
