#ifndef SHIM_ABRDIAGNOSTICS_H_INCLUDED
#define SHIM_ABRDIAGNOSTICS_H_INCLUDED

#define CORE_MAX_ABR_SUB_CHANNELS       (32)
#define CORE_MAX_ABR_STREAM_TYPE        (3)

#define MAX_NUMBER_OF_PERIOD_TO_COMPARE    (2)

#define MAX_NO_OF_VIDEO     (2)
#define MAX_NO_OF_AUDIO     (5)
#define MAX_NO_OF_SUBTITLE  (5)

#define MAX_PERIOD_ID_SIZE      128    // Same as "AVCU_DASH_PERIOD_ID_SIZE"
#define MAX_LANG_SIZE           4      // Same as "LANG_SIZE" in "abr_wrapper_stream_selector.h"
#define MAX_CODEC_SIZE          64     // Same as "CODEC_NAME_SIZE" in "abr_wrapper_stream_selector.h"

#define ILLEGAL_STREAM_ID         (0xFFFFFFFFU)
#define ILLEGAL_SEGMENT_POSITION  (0xFFFFFFFFU)
#define ILLEGAL_SEGMENT_TIME      (0xFFFFFFFFFFFFFFFFULL)


typedef enum _abr_diag_source_comp_
{
    ABR_DIAG_SOURCE_COMP_ABR,
    ABR_DIAG_SOURCE_COMP_CORE,
    ABR_DIAG_SOURCE_COMP_AVCU,
    ABR_DIAG_SOURCE_COMP_MEDIASTREAMER,
    ABR_DIAG_SOURCE_COMP_SHIM,
    ABR_DIAG_SOURCE_LAST
}ABR_DIAG_SOURCE_COMP;


/* <This enum will have the content type info of current ongoing playback.> */
typedef enum AVCU_API_OTT_CONTENT_TYPE_Tag{
    AVCU_API_CONTENT_TYPE_UNDEFINED = 0,
    AVCU_API_CONTENT_TYPE_DASH,
    AVCU_API_CONTENT_TYPE_HLS
}AVCU_ABR_DIAG_CONTENT_TYPE;


/* <This enum will have the DRM type info of current ongoing playback.> */
typedef enum AVCU_API_OTT_DRM_TYPE_Tag{
    AVCU_API_DRM_TYPE_INVALID = 0,  /* for unsupported encrypted OTT content */
    AVCU_API_DRM_TYPE_NONE,         /* for non-encrypted OTT content */
    AVCU_API_DRM_TYPE_WIDEVINE,
    AVCU_API_DRM_TYPE_PLAYREADY,
    AVCU_API_DRM_TYPE_CLEARKEY
}AVCU_ABR_DIAG_OTT_DRM_TYPE;


/* <This enum will have the HLS type info(e.g. FMP4/TS)
    if current ongoing playback is HLS.>
 */
typedef enum AVCU_API_OTT_HLS_TYPE_Tag{
    AVCU_API_HLS_TYPE_NONE=0,    /* for non-HLS OTT content e.g. MPEG-DASH OTT */
    AVCU_API_HLS_TYPE_FMP4,
    AVCU_API_HLS_TYPE_TS
}AVCU_ABR_DIAG_OTT_HLS_TYPE;


/* <This enum will have MS buffer pump state info of current ongoing playback.> */
typedef enum _abr_diag_ms_buffer_pump_state_
{
    ABR_DIAG_MS_BUFFER_PUMP_ST_INVALID,
    ABR_DIAG_MS_BUFFER_PUMP_ST_HALTED,
    ABR_DIAG_MS_BUFFER_PUMP_ST_ON_WAIT_FOR_DATA,
    ABR_DIAG_MS_BUFFER_PUMP_ST_ON_WAIT_DATA_WAS_READ,
    ABR_DIAG_MS_BUFFER_PUMP_ST_ON_STEPPING_WAIT_STEP_COMPLETE,
    ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_FOR_DATA,
    ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_AFTER_EOF_WAIT_DATA_WAS_READ,
    ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_FOR_DATA,
    ABR_DIAG_MS_BUFFER_PUMP_ST_NO_PUMP_UNDERFLOW_WAIT_DATA_WAS_READ,
    ABR_DIAG_MS_BUFFER_PUMP_ST_HALTING,
    ABR_DIAG_MS_BUFFER_PUMP_ST_ERROR,
    ABR_DIAG_MS_BUFFER_PUMP_ST_IGNORE_UNDERFLOWS_WAIT_FOR_DATA,
    ABR_DIAG_MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_WAIT_DATA_WAS_READ,
    ABR_DIAG_MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTING,
    ABR_DAIG_MS_BUFFER_PUMP_ST_DASH_PERIOD_CHANGE_HALTED,
    ABR_DIAG_MS_BUFFER_PUMP_ST_LAST
}ABR_DIAG_MS_BUFFER_PUMP_STATE;


/* <This enum will have MS buffer buffering state info of current ongoing playback.> */
typedef enum _abr_diag_ms_buffer_buffering_state_
{
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_INVALID,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_HALTED,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_WAITING_READ_DONE,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_BUFFER_FILLED,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_MORE_THAN_ONE_DASH_PERIOD_HALTED,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_HALTING,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_EDGE_OF_FILE_SEEN_TRY_READ,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_ERROR,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_ERROR_AFTER_EDGE_OF_FILE_SEEN,
    ABR_DIAG_MS_BUFFER_BUFFERING_ST_LAST
}ABR_DIAG_MS_BUFFER_BUFFERING_STATE;


/* <This enum will have xconnection status info of current ongoing playback.> */
typedef enum _abr_diag_core_xconn_status_
{
    ABR_DIAG_XC_AVAILABLE,    /* xconnection is not being used */
    ABR_DIAG_XC_ALLOCATED,    /* structure is allocated to be configured later */
    ABR_DIAG_XC_PENDING,      /* xconnection is pending on some resources, partially configured */
    ABR_DIAG_XC_CONFIGURED,   /* xconnection is totally configured, waiting for the first PMT */
    ABR_DIAG_XC_ESTABLISHED,  /* xconnection is ready to be run (PMT has arrived) */
    ABR_DIAG_XC_WAITING_CA,   /* xconnection is running but waiting for the CA permit */
    ABR_DIAG_XC_RUNNING       /* CA has allowed this xconnection to be running */
}ABR_DIAG_CORE_XCONN_STATUS;


/* <This enum will have abr component status info of current ongoing playback.> */
typedef enum _abr_diag_component_status_
{
    ABR_DIAG_CS_NOT_RUNNING,
    ABR_DIAG_CS_AWAITING_CW_VALID,
    ABR_DIAG_CS_WAITING_RUNNING,
    ABR_DIAG_CS_RUNNING_TIMEOUT,
    ABR_DIAG_CS_RUNNING,
    ABR_DIAG_CS_ERROR,
    ABR_DIAG_CS_DESCRAMBLE_FAIL
}ABR_DIAG_COMPONENT_STATUS;

typedef struct _avcu_video_stream_info_
{
    uint32_t     streamId;
    char         codecName[MAX_CODEC_SIZE];
}AVCU_VIDEO_STREAM_INFO;

typedef struct _avcu_audio_stream_info_
{
    uint32_t     streamId;
    char         codecName[MAX_CODEC_SIZE];
    char         language[MAX_LANG_SIZE];
}AVCU_AUDIO_STREAM_INFO;

typedef struct _avcu_subtitle_stream_info_
{
    uint32_t     streamId;
    char         codecName[MAX_CODEC_SIZE];
    char         language[MAX_LANG_SIZE];
}AVCU_SUBTITLE_STREAM_INFO;

typedef struct _avcu_stream_change_info_between_period_
{
    unsigned char           periodId[MAX_PERIOD_ID_SIZE];
    AVCU_VIDEO_STREAM_INFO  avcu_video_stream_info[MAX_NO_OF_VIDEO];
    AVCU_AUDIO_STREAM_INFO  avcu_audio_stream_info[MAX_NO_OF_AUDIO];
    AVCU_SUBTITLE_STREAM_INFO  avcu_subtitle_stream_info[MAX_NO_OF_SUBTITLE];
}AVCU_STREAM_CHANGE_INFO_BETWEEN_PERIOD;

typedef struct SHIM_SELECTED_VIDEO_RESOLUTION {
    uint32_t horizontal_res;
    uint32_t vertical_res;
}SHIM_SELECTED_VIDEO_RESOLUTION;

/*** <Structure for AVCU diagnostics params.> ***/
typedef struct _avcu_abr_diagnostics_
{
    uint32_t sample_buffer_size;
    uint32_t last_position_delivered_by_abr;
    uint32_t last_position_delivered_to_ms;
    uint32_t drm_provision_complete;
    uint32_t license_fetch_time_avg;
    uint32_t license_fetch_last_error;
    uint32_t license_fetch_num_failures;
    double decryption_time_average;
    AVCU_ABR_DIAG_CONTENT_TYPE content_type;
    AVCU_ABR_DIAG_OTT_HLS_TYPE hls_type;
    AVCU_ABR_DIAG_OTT_DRM_TYPE drm_type;
    uint32_t xconnection;
    uint32_t max_video_segment_size;
    uint32_t segment_index[CORE_MAX_ABR_STREAM_TYPE];
    uint32_t segment_first_position[CORE_MAX_ABR_STREAM_TYPE];
    uint64_t segment_start_time[CORE_MAX_ABR_STREAM_TYPE];
    uint64_t segment_presentation_time[CORE_MAX_ABR_STREAM_TYPE];

    /*Todo: Period information*/
    AVCU_STREAM_CHANGE_INFO_BETWEEN_PERIOD  streamChangeInfo[MAX_NUMBER_OF_PERIOD_TO_COMPARE];
    SHIM_SELECTED_VIDEO_RESOLUTION video_resolution;
}AVCU_ABR_DIAGNOSTICS;

/*** <Structure for MS diagnostics params.> ***/
typedef struct _mediastreamer_abr_diagnostics_
{
    uint32_t video_buffer_size;
    uint32_t video_buffer_used;
    uint32_t audio_buffer_size;
    uint32_t audio_buffer_used;
    uint32_t subtitle_buffer_size;
    uint32_t subtitle_buffer_used;
    uint32_t decoder_buffer_size_video;
    uint32_t decoder_buffer_size_audio;
    uint32_t decoder_buffer_size_subtitles;
    uint32_t decoder_buffer_usage_video;
    uint32_t decoder_buffer_usage_audio;
    uint32_t decoder_buffer_usage_subtitles;
    uint32_t video_position_written_to_decoder;
    uint32_t video_position_displayed_by_decoder;
    uint32_t audio_position_written_to_decoder;
    ABR_DIAG_MS_BUFFER_PUMP_STATE video_buffer_pump_state;
    ABR_DIAG_MS_BUFFER_PUMP_STATE audio_buffer_pump_state;
    ABR_DIAG_MS_BUFFER_PUMP_STATE subtitle_buffer_pump_state;
    ABR_DIAG_MS_BUFFER_BUFFERING_STATE video_buffer_buffering_state;
    ABR_DIAG_MS_BUFFER_BUFFERING_STATE audio_buffer_buffering_state;
    ABR_DIAG_MS_BUFFER_BUFFERING_STATE subtitle_buffer_buffering_state;
}MEDIASTREAMER_ABR_DIAGNOSTICS;


/*** <Structure for ABR diagnostics params.> ***/
typedef struct _abr_comp_abr_diagnostics_
{
    uint32_t  buffer_level_in_bytes;          /*!< Buffer level in bytes*/
    uint32_t  buffer_duration_in_milli;       /*!< Buffer duration in milli secs*/
    uint32_t  observed_bitrate;               /*!< Current bitrate */
    uint32_t  downloaded_chunk_no;            /*!< downloaded chunk number */
    uint32_t  decoded_chunk_no;               /*!< decoded chunk number*/
    uint32_t  downloaded_chunk_size;          /*!< downloaded chunk size */
    uint32_t  decoded_chunk_size;             /*!< decoded chunk size*/
    uint32_t  downloaded_chunk_bitrate;       /*!< downloaded chunk bitrate*/
    uint32_t  decoded_chunk_bitrate;          /*!< decoded chunk bitrate*/
    uint32_t  sub_channel_list_kbps[CORE_MAX_ABR_SUB_CHANNELS];    /*!< sub channel list kbps */
    uint32_t  actual_sub_channels_num;        /*!< actual size of the array above */
    BOOLEAN   trick_mode_adaptation_available;
    uint32_t  current_play_speed;
}ABR_COMP_ABR_DIAGNOSTICS;


/*** <Structure for CORE diagnostics params.> ***/
typedef struct _core_abr_diagnostics_
{
    uint32_t xconnection;
    ABR_DIAG_CORE_XCONN_STATUS xconn_status;
    uint16_t video_pid;
    uint16_t audio_pid;
    uint32_t subtitle_pid;
    uint32_t video_codec;
    uint32_t audio_codec;
    uint32_t video_comp_status;
    uint32_t audio_comp_status;
    uint32_t subtitle_comp_status;
    BOOLEAN is_secure_video_path;
}CORE_ABR_DIAGNOSTICS;


typedef union _abr_diagnostics_report_
{
    AVCU_ABR_DIAGNOSTICS            avcu_diags;
    MEDIASTREAMER_ABR_DIAGNOSTICS   ms_diags;
    ABR_COMP_ABR_DIAGNOSTICS        abr_diags;
    CORE_ABR_DIAGNOSTICS            core_diags;
}ABR_DIAGNOSTICS_REPORT;


typedef STATUS (*ABR_DIAG_CALLBACK)(ABR_DIAGNOSTICS_REPORT *diag_report, void* xconnection);

STATUS AbrDiag_RegisterCallback(ABR_DIAG_SOURCE_COMP comp_id, ABR_DIAG_CALLBACK abr_diag_callback);

STATUS AbrDiag_ReadAVCUDiagnostics(AVCU_ABR_DIAGNOSTICS *avcu_diags);
STATUS AbrDiag_ReadMSDiagnostics(MEDIASTREAMER_ABR_DIAGNOSTICS *ms_diags);
STATUS AbrDiag_ReadABRCompDiagnostics(ABR_COMP_ABR_DIAGNOSTICS abr_diags);
STATUS AbrDiag_ReadCoreDiagnostics(CORE_ABR_DIAGNOSTICS core_diags);

#endif //#ifndef SHIM_ABRDIAGNOSTICS_H_INCLUDED

