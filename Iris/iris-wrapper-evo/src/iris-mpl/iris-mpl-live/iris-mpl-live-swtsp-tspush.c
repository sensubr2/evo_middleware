/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : dai-sdk
*  Task/Module Name    : dai-sdk-player
*  File Name           : dai-player-swtsp.c
*  Author              : Manoharan Anbazhagan
*  Originated          :
*  Description         : This file implements Software Transport Stream(TS)
*                        Processor (SWTSP).
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include <string.h>         /* For strcmp() */
#include <sys/time.h>       /* For 'struct timezone' and 'struct timeval' in ucos.h */

/* External dependencies */
#include "ucos.h"               /* For OSSem* */
#include "systemconfig.h"       /* For SYSTEMCONFIG_* */
#include "systemutil_thread.h"  /* For SYSTEMUTIL_THR_* */
#include "systemitc_api.h"      /* For SYSTEMITC_* */
#include "systemtime.h"         /* For SYSTEMTIME_GetClockCalenderStr */
#include "fusionsafec.h"        /* For errno_t, EOK, memset_s */
#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_common.h"         /* For DAI_PROBE*/
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

/* MPL Interfaces being implemented by this file */
#include "iris-mpl-live-tspush.h"

/* Internal interfaces being implemented by this file */
#include "iris-mpl-live-swtsp-tspush.h"
#include "iris-mpl-live-injection-mgr.h"

/* Internal dependencies */
#include "iris-impl-common.h"
#include "iris-impl-util-log.h"
#include "iris-impl-util-circular-buffer.h"
#include "iris-impl-util-watchdog.h"
#include "iris-impl-util-time-utils.h"
#include "iris-impl-util-pts-utils.h"
#include "iris-mpl-live-dai-port.h"
#include "iris-mpl-live-device.h"

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_IMPL_LOG_ACTIVE_SEGID          g_IRIS_MPL_LIVE_logging_id

/** @brief Defines the name of SWTSP thread. priority and size are
 *         fetched from config file based on this name.
 */
#define TSPUSH_THREAD_NAME          "SWTSP_TSPUSH"

/** @brief Defines the name for SWTSP thread section in config file */
#define TSPUSH_THR_CFG_KEY_PREFIX   TSPUSH_THREAD_NAME

#define GETTID()                    syscall (__NR_gettid)

#define SWTSP_AD_STREAM_FILE_NAME "stream.str"

/** @brief SWTSP Watchdog defines */
#define SWTSP_WATCHDOG_NAME              "MPL_TSPUSH"
#define SWTSP_WATCHDOG_WARN_TIMEOUT      (100u)
#define SWTSP_WATCHDOG_ERROR_TIMEOUT     (250u)

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
#define SWTSP_WATCHDOG_START(__X__)    IRIS_IMPL_UTIL_WATCHDOG_BeginOp( f_swtsp_injection.m_watchdog_handle, \
                                       Swtsp_GetOperationToString(__X__))
#define SWTSP_WATCHDOG_END()           IRIS_IMPL_UTIL_WATCHDOG_EndOp(f_swtsp_injection.m_watchdog_handle)
#else
#define SWTSP_WATCHDOG_START(__X__)
#define SWTSP_WATCHDOG_END()
#endif

#define SWTSP_INVALID_CHUNK_ID         (0)
#define SWTSP_DEVICE_INVALID_CHUNK_ID  (0xFFFFFFFF)

#define SWTSP_TS_PACKET_SIZE           (188)
#define SWTSP_TS_HEADER_SIZE           (4)
#define SWTSP_TIME_STAMP_SIZE          (5)
#define SWTSP_MAX_PID                  (8192)
#define SWTSP_INVALID_PID              (0xFFFFU)
#define SWTSP_TS_SYNC_BYTE             (0x47)
#define SWTSP_TS_PES_PTS_OFFSET        (9)
#define SWTSP_TS_PES_PTS_LENGTH        (5)
#define SWTSP_TS_PES_DTS_OFFSET        (14)
#define SWTSP_TS_PES_DTS_LENGTH        (5)

#define SWTSP_TS_PCR_FLAG_MASK               (0x10)
#define SWTSP_TS_PUSI_MASK                   (0x40)
#define SWTSP_TS_RAI_MASK                    (0x40)
#define SWTSP_PES_PTS_DTS_INDICATOR_MASK     (0xC0)
#define SWTSP_TS_ADAPDATION_FIELD_MASK       (0x03)
#define SWTSP_TS_PID_MASK                    (0x1F)

#define SWTSP_TS_ADAPDATION_FIELD_MAX_LEN    (183U)
#define SWTSP_TS_ADAPDATION_FIELD_ONLY       (0x02)
#define SWTSP_TS_ADAPDATION_FIELD_PAYLOAD    (0x03)

#define SWTSP_PCR_BASED_INITIAL_BUFFERING_MS (1500U) /* milli second */
#define SWTSP_MAX_RAI_LOOKING_TIME_MS        (1500U) /* milli second */
#define SWTSP_PROC_UNTIL_AUD_PTS_DIFF_MAX    (400u * 90u) /* 400ms in PTS units */
#define SWTSP_LOW_BUFFER_LEVEL_THRESHOLD     (5120) /* 5KB */

#define SWTSP_PES_TIMEOUT                    (2000u) /* 2 seconds */
#define SWTSP_MIN_PES_COUNT_FOR_PES_TIMEOUT  (2u)

#define SWTSP_MIN_ACCETABLE_STC_DRIFT           (0) /* milli second */
#define SWTSP_MAX_ACCETABLE_STC_DRIFT           (1000) /* milli second */
#define SWTSP_MAX_ACCETABLE_DRIFTED_COUNT       (2)
#define SWTSP_DRIFT_MONITORING_INTERVAL_MS      (5000u) /* 5 second */
#define SWTSP_DRIFT_LOGGING_INTERVAL_MS         (10 * 60 * 1000) /* every 10 minutes */

#define SWTSP_MAX_TS_SEARCH_COUNT_PES_START     (1000U) /* max ts packets search count */

#define SWTSP_LIVE_READER_STALLED_POLL_TIME     (1000U) /* 1 second */
#define SWTSP_MAX_LIVE_READER_RECOVERED_COUNT   (2)

#define SWTSP_BUFFER_OVERFLOW_THRESHOLD         (80U) /* 80% */
#define SWTSP_CONVERT_TO_PERCENTAGE             (100U)
#define SWTSP_MAX_DISPLAY_PTS_STALLED_COUNT     (5u)

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
#define SWTSP_CLOCK_CALENDER_STR_LEN         (24)
#endif

/**
 * @brief The amount of data in the history should be enough to remember all
 * the bytes in the decoder rate buffers + all the bytes in the chunk input
 * buffer. Currently we push chunks of 2048 packets a time, 2048*188= ~380K
 * The max decoder rate buffer is estimated at 6MB, the chunk input buffer
 * can be about 2MB, so history is at least 25 chunks long (25*380KB = ~9MB)
 */
#define SWTSP_MAX_RELEASE_HISTORY   (100)


#define SWTSP_POLL_TOLERANCE_MS                 (20)

/* If IRIS_TSPUSH_ENABLE_THREAD_PROFILING define is enabled, idle time and
 * execution time of TSPUSH thread will be checked before and after the call
 * to SYSTEMITC_API_PendEvent() */
// #if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
// #define IRIS_TSPUSH_ENABLE_THREAD_PROFILING
// #endif


/* States of the SW TSP Injection */
typedef enum _SWTSP_INJECTION_STATE
{
    SWTSP_INJECTION_STATE_INVALID,

    SWTSP_INJECTION_STATE_INIT,

    /* Prepared state - Device buffer ready to use */
    SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED,

    SWTSP_INJECTION_STATE_NO_CONDITION_SET,

    /* Data is copied from tuner demux output buffer to decoder connected chunk input without any parsing. */
    SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH,

    SWTSP_INJECTION_STATE_INITIAL_BUFFERING,

    SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT,

    SWTSP_INJECTION_STATE_LOOKING_RAI,

    SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET,

    SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET,

    SWTSP_INJECTION_STATE_RESTAMPER_RUNNING,

    SWTSP_INJECTION_STATE_LAST,
} SWTSP_STATE;

/* Source of TS data used by SWTSP Injection for CHUNK INPUT */
typedef enum _E_SWTSP_SOURCE_TYPE
{
    E_SWTSP_SOURCE_TYPE_INVALID,
    E_SWTSP_SOURCE_TYPE_TUNER_DEMUX_OUTPUT,
    E_SWTSP_SOURCE_TYPE_LAST,
} E_SWTSP_SOURCE_TYPE;

typedef enum _E_SWTSP_TRIGGER_TYPE
{
    E_SWTSP_TRIGGER_TYPE_INVALID         = 0,
    E_SWTSP_TRIGGER_TYPE_PTS             = 1, /* Process Until/From given trigger PTS */
    E_SWTSP_TRIGGER_TYPE_IMMEDIATE       = 2, /* Immediately Satisfied. Only valid with ProcessFrom */
    E_SWTSP_TRIGGER_TYPE_SRC_REACHED_EOF = 3, /* Process Until source reaches Edge of File. Only valid with ProcessUntil */
    E_SWTSP_TRIGGER_TYPE_LAST            = 4
} E_SWTSP_TRIGGER_TYPE;

/* Notifications sent to registered client */
typedef enum _E_SWTSP_NOTIFY_TYPE
{
    E_SWTSP_NOTIFY_TYPE_INVALID = 0,
    E_SWTSP_NOTIFY_TYPE_PREPARED,               /* swtsp prepared       */
    E_SWTSP_NOTIFY_TYPE_INJECTION_STARTED,      /* swtsp injection started       */
    E_SWTSP_NOTIFY_TYPE_COMPONENT_ENABLED,      /* swtsp component enabled       */
    E_SWTSP_NOTIFY_TYPE_COMPONENT_DISABLED,     /* swtsp component disabled      */
    E_SWTSP_NOTIFY_TYPE_INJECTION_STOPPED,      /* swtsp injection stopped       */
    E_SWTSP_NOTIFY_TYPE_FREE_DONE,              /* swtsp free done       */
    E_SWTSP_NOTIFY_TYPE_PROCESSUNTIL_SATISFIED, /* Trigger set by SetProcessUntil satisfied               */
    E_SWTSP_NOTIFY_TYPE_PROCESSFROM_SATISFIED,  /* Trigger set by SetProcessFrom satisfied                */
    E_SWTSP_NOTIFY_TYPE_TSP_RESET_DONE,         /* TspReset API request is completed                      */

    E_SWTSP_NOTIFY_TYPE_DISABLE_INPUT_FILTER_DONE,  /* SWTSP_REQ_DISABLE_INPUT_FILTER done */
    E_SWTSP_NOTIFY_TYPE_ENABLE_INPUT_FILTER_DONE,   /* SWTSP_REQ_ENABLE_INPUT_FILTER done */

    E_SWTSP_NOTIFY_TYPE_TSP_SWITCH_SOURCE_DONE, /* SelectSource API request is completed                  */
    E_SWTSP_NOTIFY_TYPE_RESTAMPER_READY,
    E_SWTSP_NOTIFY_TYPE_UNEXPECTED_ERROR,       /* An unexpected unsolicited error has occured            */
    E_SWTSP_NOTIFY_TYPE_LAST
} E_SWTSP_NOTIFY_TYPE;

typedef enum _E_SWTSP_ENABLE_AUDIO_COMPONENT
{
    E_SWTSP_ENABLE_AUDIO_COMPONENT_DEFAULT = 0,    /* channel change, feed removal card removal case and substitution reset */
    E_SWTSP_ENABLE_AUDIO_COMPONENT_MPEG_TO_DOLBY,  /* MPEG to DOLBY audio codec change */
    E_SWTSP_ENABLE_AUDIO_COMPONENT_DOLBY_TO_DOLBY, /* DOLBY to DOLBY audio codec change */
    E_SWTSP_ENABLE_AUDIO_COMPONENT_DOLBY_TO_MPEG,  /* DOLBY to MPEG audio codec change */
}E_SWTSP_ENABLE_AUDIO_COMPONENT;

/* Parameter to be sent to the client in the callback function (on the event manager thread)*/
typedef struct _SWTSP_NOTIFY_INFO
{
    E_SWTSP_NOTIFY_TYPE        type;              /* Indication for the user about the type of the clbk */
    void                       *p_user_data;      /* pointer to data passed back to client              */
    DAI_PLAYER_STATUS          status;            /* Status of notification                             */
    E_SWTSP_TRIGGER_TYPE       trigger_type;      /* for PROCESSUNTIL_SATISFIED / PROCESSFROM_SATIFIED  */
    dai_uint64_t               ad_start_pts;      /* Ad start pts used to calculate restamp offset pts  */
} SWTSP_NOTIFY_INFO;

typedef struct _SWTSP_CHUNK_RELEASE_INFO
{
    uint32_t  size;
    uint32_t  chunk_id;
    /* if set, means added to release history, but not released to demux, because we are flushing previous chunks */
    bool      chunk_to_discard;
}SWTSP_CHUNK_RELEASE_INFO;

typedef struct _SWTSP_COMPONENT_DATA
{
    /* component type either video or audio. can be used only in enable/disable component API call */
    E_IRIS_MPL_COMP_TYPE            type;
    /* It can be used only in config component API call */
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE config_comp_type;
    E_IRIS_MPL_COMP_ENCODING_TYPE   encode_type;   /* component encoding format */
    uint32_t                        pid;           /* component pid to be configure */
    uint32_t                        pcr_pid;       /* pcr pid to be configure */
    uint32_t                        emm_pid;       /* emm pid to be configure */
    bool                            is_comp_enabled;      /* whether component enabled or not */
    bool                            is_filtering_enabled; /* whether TPID added to TUNER_DEMUX_OUTPUT filtering or NOT */
}SWTSP_COMPONENT_DATA;


typedef struct _SWTSP_AD_COMPONENT_INFO
{
    dai_uint64_t    prev_restamped_dts;
    uint16_t        pid;
    bool            is_end_pts_detected;
    bool            skip_current_pes;
}SWTSP_AD_COMPONENT_INFO;



/* Callback definition for registered handler */
typedef void (*SWTSP_NOTIFY_FUNC) (SWTSP_NOTIFY_INFO *p_nfy_info);

typedef struct _SWTSP_INJECTION
{
    DAI_SESSION_HANDLE       m_session_handle;

    SWTSP_NOTIFY_FUNC        m_p_nfy_func;          /* Client callback function                */
    void                     *m_p_user_data;         /* Client user data to pass back to client */

    int                      m_poll_timeout;
    SWTSP_STATE              m_state;

    E_SWTSP_TRIGGER_TYPE     m_trigger_type;
    dai_uint64_t             m_trigger_pts; /* If TRIGGER_TYPE is PTS */
    dai_uint64_t             m_proc_until_aud_trigger_pts; /* If TRIGGER_TYPE is PTS */
    uint32_t                 m_proc_until_audio_pts_diff;
    dai_uint64_t             m_main_audio_prev_pts;
    uint32_t                 m_parse_offset;

    E_SWTSP_SOURCE_TYPE      m_selected_source;

    dai_uint64_t             m_restamp_offset_pts_units;

    uint8_t                  *m_p_user_buffer;
    IRIS_IMPL_CIRCULAR_BUFFER    m_bufmgr;

    DAI_DEVICE_HANDLE        m_tuner_dmxout_device_handle;
    DAI_DEVICE_HANDLE        m_decoder_dmxin_device_handle;
    DAI_DEVICE_HANDLE        m_video_decoder_handle; /* PTS polling & reset purpose */
    DAI_DEVICE_HANDLE        m_audio_decoder_handle; /* reset purpose */

    uint8_t                  *p_tuner_dmxout_device_buff;
    int32_t                  tuner_dmxout_device_buff_size;

    uint8_t                  *p_decoder_dmxin_mmap_buff;
    int32_t                  decoder_dmxin_buff_size;

    uint32_t                 m_demxin_bytes_waiting_consumption;
    uint32_t                 m_last_completed_chunk_id;
    uint32_t                 m_demxin_restampped_byte_offset;   /* restampped offset bytes remaining last restammped bytes excluded with m_demxin_bytes_waiting_consumption */

    SWTSP_CHUNK_RELEASE_INFO m_release_history[SWTSP_MAX_RELEASE_HISTORY];
    int                      m_next_free_index;
    uint32_t                 m_chunks_counter;
    uint32_t                 m_num_chunks_in_q;
    uint32_t                 m_reserved_chunks_bitmask;
    int                      m_reserved_chunk_size;
    uint32_t                 m_max_chunks;

    SWTSP_COMPONENT_DATA     m_aud_comp;
    SWTSP_COMPONENT_DATA     m_vid_comp;
    uint32_t                 m_pcr_pid;
    uint32_t                 m_configured_emm_pid;

    uint32_t                 m_content_uid;

    SWTSP_AD_COMPONENT_INFO  m_vid_ad_comp;
    SWTSP_AD_COMPONENT_INFO  m_aud_ad_comp;

    dai_uint64_t             m_spot_start_ad_pts; /* AD Asset PTS at start of SPOT */
    dai_uint64_t             m_spot_end_main_pts; /* MAIN PTS at end of SPOT */
    dai_uint64_t             m_spot_start_main_pts; /* MAIN PTS at start of SPOT */

    IRIS_IMPL_UTIL_WATCHDOG_HANDLE    m_watchdog_handle;

    dai_uint64_t             m_initial_buffer_pts;

    uint32_t                 m_rai_looking_time;
    uint32_t                 m_pcr_unavail_buffer_time;

    dai_uint64_t             m_last_pcr_64;
    uint32_t                 m_last_pcr_recv_time_ms;
    uint32_t                 m_poll_time_for_drift_check;
    int                      m_prev_pcr_stc_drift;
    uint32_t                 m_stc_drift_out_of_range_count;
    uint32_t                 m_stcdrift_lastlogtime_ms;

    E_SWTSP_ENABLE_AUDIO_COMPONENT m_enable_aud_comp;
    uint32_t                 m_parseable_pes_count;
    uint32_t                 m_pes_timer;
    uint32_t                 m_live_reader_stall_time;
    dai_uint64_t             m_prev_pcr_base;
    uint32_t                 m_initial_buffering_needed_ms; /* How much level initial buffering needed in ms to start AV decoders */
    uint32_t                 m_current_buffering_level_ms; /* current initial buffering level in ms */
    dai_uint64_t             m_prev_displayed_pts;
    uint16_t                 m_pid_for_pacing;
    uint16_t                 m_display_pts_stalled_count;
    uint32_t                 m_live_reader_recovered_count;

    bool                     m_is_daifs_eof_reached; /* All data from DAIFS file read into buffer */
    bool                     m_is_full_eof_reached;  /* All data DEMUXED into destination buffers */
    bool                     m_pend_procuntil_satisfied_notif;  /* All data DEMUXED into destination buffers */
    bool                     m_src_reached_eof; /* has source notified EOF */
    bool                     m_do_fixed_buffering;
    bool                     m_vid_satisfied;
    bool                     m_aud_satisfied;
    bool                     m_is_live_drifted;
    bool                     m_is_substitution_reset_done;
    bool                     m_is_pes_timedout;
    bool                     m_monitor_live_reader_stall_status;
    bool                     m_is_ad_file_source;
} SWTSP_INJECTION;

/* SW TSP request type to SW TSP thread */
typedef enum _E_SWTSP_REQ_TYPE
{
    SWTSP_REQ_INVALID,
    SWTSP_REQ_THREAD_INIT,
    SWTSP_REQ_THREAD_TERM,
    SWTSP_REQ_CONFIGURE_BUFFER,
    SWTSP_REQ_CONFIGURE_COMPONENT,
    SWTSP_REQ_ENABLE_COMPONENT,
    SWTSP_REQ_DISABLE_COMPONENT,
    SWTSP_REQ_INJECTION_START,
    SWTSP_REQ_INJECTION_STOP,
    SWTSP_REQ_PROCESS_DATA_FROM_SOURCE,
    SWTSP_REQ_FREE,
    SWTSP_REQ_SET_PROCESS_UNTIL,
    SWTSP_REQ_SET_PROCESS_FROM,
    SWTSP_REQ_SELECT_SOURCE,
    SWTSP_REQ_RESET,

    SWTSP_REQ_DISABLE_INPUT_FILTER,
    SWTSP_REQ_ENABLE_INPUT_FILTER,

    SWTSP_REQ_HANDLE_SRC_REACHED_EOF, /* Edge Of File */
    SWTSP_REQ_LAST
} E_SWTSP_REQ_TYPE;

typedef enum _E_SWTSP_OP_TYPE
{
    E_SWTSP_OP_TYPE_INVALID = 0,
    E_SWTSP_OP_TYPE_CHUNK_READ,     /*!< @brief esfilter is in read operation */
    E_SWTSP_OP_TYPE_TSPUSH_HANDLER, /*!< @brief TSPUSH Handler invoked        */
    E_SWTSP_OP_TYPE_CHUNK_INJECT,   /*!< @brief chunk inject operation        */
    E_SWTSP_OP_TYPE_PTS_SEARCH,     /*!< @brief In process of PTS search      */
    E_SWTSP_OP_TYPE_LAST
} E_SWTSP_OP_TYPE;

/* grouping all SWTSP config data in a structure for readability */
typedef struct _SWTSP_CONFIG
{
    uint32_t tuner_dmxout_src_poll_timeout;
    uint32_t file_src_poll_timeout;
    uint32_t proc_until_audio_pts_diff;
    uint32_t initial_buffering_ms;
    uint32_t proc_until_pts_tolerance;
    uint32_t proc_from_pts_tolerance;
    /* Every polling interval need to make sure driver buffer should have only this much data.
     * if less data in driver buffer, inject some more data to maintain the buffer availability.
     * If enough buffer is in driver buffer, do not inject another chunk of data to driver buffer.
     */
    uint32_t pacing_buffer_ahead_ms;
    uint32_t live_pts_restamp_offset_ms;
    /* For lower duration pacing_buffer_ahead_ms (less than 1second), there is a chance for lower data buffer level
     * at beginning of ad injection. to avoid this, inject the data without pacing in beginning of file(BOF)
     */
    uint32_t bof_avoid_pacing_duration_ms;
    /* For lower duration pacing_buffer_ahead_ms (less than 1second), there is a chance to miss the
     * process from live PTS if we do pacing until last byte of file. So need to skip the pacing in end of file(EOF)
     */
    uint32_t eof_avoid_pacing_duration_ms;
    /* minimum buffer free size to keep in destination buffer in Ad source in cases of Live is shared with SCD */
    uint32_t minimum_buffer_threshold_limit;
    bool     dyanmic_baseline_enabled; /* device specific config & filled from MPL layer */
    bool     is_pcr_baseline; /* device specific config & filled from MPL layer */
    bool     is_audio_decoder_clock_source;
    bool     is_clock_drift_recovery_needed;
    bool     is_live_reader_recovery_enabled; /* Recovery action for live data read when no/less data from driver after AV decoders start */
    bool     is_pacing_enabled; /* pacing enabled status */
    bool     is_live_pts_restamp_enabled; /* live PTS restamp enabled status */
}SWTSP_CONFIG;

/* Request to send to thread */
typedef struct _SWTSP_REQUEST
{
    E_SWTSP_REQ_TYPE     req_type;
    E_SWTSP_TRIGGER_TYPE trigger_type;    /* For Process Until/From */
    dai_uint64_t         trigger_pts;     /* For Process Until/From */
    E_SWTSP_SOURCE_TYPE  selected_source; /* For SelectSource */
    uint64_t             restamp_offset_pts_units;
    uint32_t             content_uid;
    SWTSP_COMPONENT_DATA comp_data;
    dai_uint64_t         spot_start_ad_pts;
    dai_uint64_t         spot_end_main_pts;
    char                 *p_content_uri;
} SWTSP_REQUEST;

/* ========================================================================= */
/*                       GLOBAL AND STATIC VARIABLES                         */
/* ========================================================================= */
static SWTSP_CONFIG f_config;
static SYSTEMITC_API_QUEUE  f_swtsp_queue;
static SYSTEMUTIL_THR_Thread_t f_swtsp_thread = SYSTEMUTIL_THR_INITIALIZER;
static int f_swtsp_thread_id;

static IRIS_MPL_LIVE_TS_HANDLER f_fp_tspush_handler = NULL;

static SWTSP_INJECTION f_swtsp_injection;

/* Enabling one of below options (not both) will dump TS to file in DUMP_FILE_PATH */
// #define DUMP_ALL_TS_TO_FILE  /* all TS data injected to DECODER_DEMUX_INPUT is dumped */
// #define DUMP_AD_SPOT_TO_FILE /* only dumps spot and some data before and after the spot */

#if defined(DUMP_ALL_TS_TO_FILE) && defined(DUMP_AD_SPOT_TO_FILE)
#error "Only one of DUMP_ALL_TS_TO_FILE or DUMP_AD_SPOT_TO_FILE supported !!!"
#endif

/* Enabling below define will dump AD content read from DAIFS as it is before
 * PID remaping and PTS restamping are performed. */
// #define DUMP_AD_FROM_DAIFS

#define MAX_FILE_PATH_LENGTH    (128u)
#define DUMP_FILE_PATH          "/tmp"
// #define DUMP_FILE_PATH          "/mnt/flash/logs"

#if defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE)
static FILE *f_p_file_handle = NULL;
static uint16_t f_file_close_counter = 0;
static bool f_procfrm_satisfied_to_close_file = FALSE;
#endif

#if defined(DUMP_AD_FROM_DAIFS)
static FILE *f_p_adfile_dump_handle = NULL;
#endif

static OS_EVENT* f_p_async_to_sync_sem;
static IRIS_IMPL_STATUS f_async_op_result;

/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */

static DAI_PLAYER_STATUS SWTSP_Init(void);
static DAI_PLAYER_STATUS SWTSP_Term(void);
static SWTSP_INJECTION* SWTSP_Construct(DAI_SESSION_HANDLE session_handle,
                                        SWTSP_NOTIFY_FUNC p_ntfy_func,
                                        void* p_user_data);
static DAI_PLAYER_STATUS SWTSP_Prepare (void);
static DAI_PLAYER_STATUS SWTSP_Run(void);
static DAI_PLAYER_STATUS SWTSP_ConfigureComponent (SWTSP_COMPONENT_DATA *p_comp_data);
static DAI_PLAYER_STATUS SWTSP_EnableComponent (SWTSP_COMPONENT_DATA *p_comp_data);
static DAI_PLAYER_STATUS SWTSP_DisableComponent (SWTSP_COMPONENT_DATA *p_comp_data);
static E_IRIS_MPL_COMP_STATUS SWTSP_GetCompStatus(SWTSP_INJECTION *p_this,
                                         E_IRIS_MPL_COMP_TYPE comp_type);
static DAI_PLAYER_STATUS SWTSP_Stop(void);
static DAI_PLAYER_STATUS SWTSP_Free(void);
static void SWTSP_Destruct(SWTSP_INJECTION *p_swtsp_injection);
static IRIS_IMPL_STATUS SWTSP_Reset(void);
static DAI_DEVICE_HANDLE SWTSP_GetDecoderHandle (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_ReadConfig(void);

static void *Swtsp_InjectionThread(_in_ void *p_arg);

static void Swtsp_SendRequest(SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request);

static void Swtsp_SetState(SWTSP_INJECTION *p_this, SWTSP_STATE new_state);

static void Swtsp_SendNotificationToListener(SWTSP_INJECTION *p_this,
                                                  SWTSP_NOTIFY_INFO *p_response);

static DAI_PLAYER_STATUS Swtsp_HandleBufferConfigure (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleInjectionStart(SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleConfigureComponent (SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request);

static DAI_PLAYER_STATUS Swtsp_HandleEnableComponent (SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request);

static DAI_PLAYER_STATUS Swtsp_HandleEnableVideoComponent (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleEnableAudioComponent (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleDisableComponent (SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request);

static DAI_PLAYER_STATUS Swtsp_HandleDisableVideoComponent (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleDisableAudioComponent (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleInjectionStop(SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleFree(SWTSP_INJECTION *p_this);

static void Swtsp_HandlePollTimeout(SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_DoPerformReset(SWTSP_INJECTION *p_this);
static void Swtsp_HandleRequestReset(SWTSP_INJECTION *p_this);

static IRIS_IMPL_STATUS Tspush_DoDisableInputFiltering(SWTSP_INJECTION* p_swtsp,
                                            E_IRIS_MPL_COMP_TYPE comp_type);
static void Swtsp_HandleRequestDisableInputFilter(SWTSP_INJECTION *p_this,
                                            SWTSP_REQUEST *p_request);

static IRIS_IMPL_STATUS Tspush_DoEnableInputFiltering(SWTSP_INJECTION* p_swtsp,
                                            E_IRIS_MPL_COMP_TYPE comp_type);
static void Swtsp_HandleRequestEnableInputFilter(SWTSP_INJECTION *p_this,
                                            SWTSP_REQUEST *p_request);

static void Swtsp_HandleRequestProcessDataFromSource(SWTSP_INJECTION *p_this);

static void Swtsp_HandleRequestLookingRAI(SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleFreeConsumedChunkFromDmxInBuffer (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleReadDataFromDemuxOutput(SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleWriteDataToDemuxInput (SWTSP_INJECTION *p_this, uint32_t bytes_to_write, bool *p_is_q_full);

static DAI_PLAYER_STATUS Swtsp_DoSearchTriggerPtsInDmxInBuffer (SWTSP_INJECTION *p_this,
                                                                IRIS_IMPL_CIRCULAR_BUFFER *p_bufmgr,
                                                                uint32_t bytes_to_parse,
                                                                uint32_t *p_parse_offset,
                                                                bool *p_search_pts_found,
                                                                bool *p_is_valid_pts_range);

static DAI_PLAYER_STATUS Swtsp_DoSearchRAIPacketInDmxInBuffer (SWTSP_INJECTION *p_this,
                                                               IRIS_IMPL_CIRCULAR_BUFFER *p_bufmgr,
                                                               uint32_t bytes_to_parse,
                                                               bool *p_rai_found);

static DAI_PLAYER_STATUS Swtsp_DoSearchPCRInDmxInBuffer (SWTSP_INJECTION *p_this,
                                                         IRIS_IMPL_CIRCULAR_BUFFER *p_bufmgr,
                                                         uint32_t bytes_to_parse,
                                                         bool *p_search_pcr_found);

static dai_uint64_t Swtsp_ParseTimestamp (unsigned char *buf);

static void Swtsp_CheckIfProcessUntilEofSatisfied (SWTSP_INJECTION *p_this);

static uint32_t Swtsp_AddReleaseToHistory(SWTSP_INJECTION *p_this,
                                                   uint32_t size,
                                                   bool chunk_to_discard);

static bool Swtsp_IsDmxInChunkInputQFull (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_DoDeviceReset (SWTSP_INJECTION *p_this,
                                              bool is_decoder_device_only);

static DAI_PLAYER_STATUS Swtsp_ResetStopSequence (SWTSP_INJECTION *p_this,
                                                  bool is_decoder_device_only);

static DAI_PLAYER_STATUS Swtsp_ResetStartSequence (SWTSP_INJECTION *p_this,
                                                   bool is_decoder_device_only);

static DAI_PLAYER_STATUS Swtsp_ReStartESFilter (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_ReStartTunerDemuxOutput (SWTSP_INJECTION *p_this);

static bool Swtsp_IsVideoBaselineSelected(E_IRIS_MPL_COMP_ENCODING_TYPE encode_type);

static DAI_PLAYER_STATUS Swtsp_HandleInitialBuffering (SWTSP_INJECTION *p_this, uint32_t bytes_to_write);

static bool Swtsp_IsNearPTSValid(dai_uint64_t curr_pes_pts,
                                 dai_uint64_t pts_to_search,
                                 SWTSP_STATE state);

static DAI_PLAYER_STATUS Swtsp_DoParsePCR (SWTSP_INJECTION *p_this,
                                           uint32_t bytes_to_parse);
static void Swtsp_PrintPcrStcPTS(SWTSP_INJECTION *p_this, IRIS_IMPL_PTS_t curr_stc_64,
                                 IRIS_IMPL_PTS_t curr_pcr_64, int pcr_stc_drift_ms);
static DAI_PLAYER_STATUS Swtsp_CalculatePCRSTCDrift (SWTSP_INJECTION *p_this,
                                                     bool is_video_baseline);

static void Swtsp_ResetPCRSTCDriftParams (SWTSP_INJECTION *p_this);

static void Swtsp_ResetInitialBufferingParams (SWTSP_INJECTION *p_this);

static bool SWTSP_IsDolbyEncodeType (E_IRIS_MPL_COMP_ENCODING_TYPE encode_type);

static bool Swtsp_IsPESTimedOut (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_HandleDeviceBufferOverflow (SWTSP_INJECTION *p_this);

static DAI_PLAYER_STATUS Swtsp_RestampLivePTS(_in_ SWTSP_INJECTION *p_this,
                                            _in_ uint8_t *p_address,
                                            _in_ uint32_t bytes_to_restamp);

static DAI_PLAYER_STATUS Swtsp_ConfigureEMMPid (_in_ SWTSP_INJECTION *p_this, _in_ uint32_t emm_pid);

static SWTSP_COMPONENT_DATA* Tspush_GetCompInfoByType(SWTSP_INJECTION* p_swtsp,
                                            E_IRIS_MPL_COMP_TYPE comp_type);

static IRIS_MPL_STATUS Tspush_EmptyDefaultTsHandler(
                                _in_  IRIS_MPL_DATA_CHUNK* p_live_src_buf,
                                _in_  IRIS_MPL_DATA_CHUNK* p_inject_dest_buf,
                                _out_ uint32_t*            p_injected_bytes);
static void Tspush_InvokeTsDataProcessHandler(SWTSP_INJECTION *p_this,
                                              uint32_t process_offset,
                                              uint32_t bytes_to_process);

static E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE Swtsp_ConvertMplToLiveDeviceCompType(
                                               E_IRIS_MPL_COMP_TYPE comp_type);

#if defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE)
static const char* Swtsp_SrcTypeToString(E_SWTSP_SOURCE_TYPE src_type);
static void Swtsp_OpenNewTSDumpFile(SWTSP_INJECTION *p_this,
                                    E_SWTSP_SOURCE_TYPE src_type);
#endif

#if defined(DUMP_AD_FROM_DAIFS)
static void Swtsp_OpenNewAdDumpFile(SWTSP_INJECTION *p_this);
#endif

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
static const char* Swtsp_StateToString(_in_ SWTSP_STATE state);
static const char* Swtsp_RequestTypeToString(E_SWTSP_REQ_TYPE req_type);
static const char* Swtsp_NotifyTypeToString(E_SWTSP_NOTIFY_TYPE ntfy_type);
static const char* Swtsp_GetOperationToString (E_SWTSP_OP_TYPE operation_type);
#endif

/* ========================================================================= */
/*                         IRIS-SDK MPL API FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
IRIS_MPL_STATUS IRIS_MPL_LIVE_SetTsDataProcessHandler(
                                        IRIS_MPL_LIVE_TS_HANDLER fp_ts_handler)
{
    IRIS_LOG_MIL(("Set IRIS_MPL_LIVE_TS_HANDLER %p", fp_ts_handler));

    if (fp_ts_handler)
    {
        f_fp_tspush_handler = fp_ts_handler;
    }
    else
    {
        /* Here IRIS-SDK has unregistered the IRIS_MPL_LIVE_TS_HANDLER. Ideally
         * LIVE must have already been stopped by this point but there is no
         * strict condition that IRIS-SDK cannot unregister earlier for some
         * reason. To avoid NULL check for every read/process loop, we assign
         * a default empty handler internally */
        f_fp_tspush_handler = Tspush_EmptyDefaultTsHandler;
    }

    return IRIS_MPL_STATUS_OK;
}

/* ========================================================================= */
/*                         MODULE INTERFACE FUNCTIONS                        */
/* ========================================================================= */

/*============================================================================*/
void IRIS_MPL_LIVE_INJMGR_GetClassIF(INJECTION_MGR_IF* p_injmgr_if)
{
    p_injmgr_if->Init = IRIS_MPL_LIVE_TSPUSH_Init;
    p_injmgr_if->Term = IRIS_MPL_LIVE_TSPUSH_Term;

    p_injmgr_if->Create = IRIS_MPL_LIVE_TSPUSH_Create;
    p_injmgr_if->Configure = IRIS_MPL_LIVE_TSPUSH_Configure;
    p_injmgr_if->Run = IRIS_MPL_LIVE_TSPUSH_Run;
    p_injmgr_if->Stop = IRIS_MPL_LIVE_TSPUSH_Stop;
    p_injmgr_if->Free = IRIS_MPL_LIVE_TSPUSH_Free;
    p_injmgr_if->Destroy = IRIS_MPL_LIVE_TSPUSH_Destroy;

    p_injmgr_if->ConfigComponent = IRIS_MPL_LIVE_TSPUSH_ConfigComponent;
    p_injmgr_if->EnableComponent = IRIS_MPL_LIVE_TSPUSH_EnableComponent;
    p_injmgr_if->DisableComponent = IRIS_MPL_LIVE_TSPUSH_DisableComponent;
    p_injmgr_if->GetCompStatus = IRIS_MPL_LIVE_TSPUSH_GetCompStatus;
    p_injmgr_if->ClockPrimed = IRIS_MPL_LIVE_TSPUSH_ClockPrimed;
    p_injmgr_if->FramePresented = IRIS_MPL_LIVE_TSPUSH_FramePresented;
    p_injmgr_if->Reset = IRIS_MPL_LIVE_TSPUSH_Reset;

    p_injmgr_if->DisableInputFiltering = IRIS_MPL_LIVE_TSPUSH_DisableInputFiltering;
    p_injmgr_if->EnableInputFiltering = IRIS_MPL_LIVE_TSPUSH_EnableInputFiltering;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Init(void)
{
    f_p_async_to_sync_sem = OSSemCreate(0);

    return SWTSP_Init();
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Term(void)
{
    (void) OSSemDestroy(f_p_async_to_sync_sem);

    return SWTSP_Term();
}

/*---------------------------------------------------------------------------*/
static void SwtspSyncListenerCb(SWTSP_NOTIFY_INFO *p_nfy_info)
{
    switch (p_nfy_info->type)
    {
        case E_SWTSP_NOTIFY_TYPE_PREPARED:
        case E_SWTSP_NOTIFY_TYPE_INJECTION_STARTED:
        case E_SWTSP_NOTIFY_TYPE_COMPONENT_ENABLED:
        case E_SWTSP_NOTIFY_TYPE_COMPONENT_DISABLED:
        case E_SWTSP_NOTIFY_TYPE_INJECTION_STOPPED:
        case E_SWTSP_NOTIFY_TYPE_FREE_DONE:
        case E_SWTSP_NOTIFY_TYPE_TSP_RESET_DONE:
        case E_SWTSP_NOTIFY_TYPE_DISABLE_INPUT_FILTER_DONE:
        case E_SWTSP_NOTIFY_TYPE_ENABLE_INPUT_FILTER_DONE:
        {
            f_async_op_result = p_nfy_info->status;

            (void) OSSemPost(f_p_async_to_sync_sem);

            break;
        }

        default:
            PLAYER_LOG_ERROR(("Unhandled notification %s status:0x%08X",
                            Swtsp_NotifyTypeToString(p_nfy_info->type),
                            p_nfy_info->status));
            break;
    }
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Create(DAI_SESSION_HANDLE session_handle,
                                    INJECTION_MGR_HANDLE *p_inj_mgr_hdl)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SWTSP_INJECTION* p_swtsp = SWTSP_Construct(session_handle,
                                    SwtspSyncListenerCb, f_p_async_to_sync_sem);

    if (p_swtsp)
    {
        *p_inj_mgr_hdl = p_swtsp;
        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Configure(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    UBYTE os_err = 0;

    UNUSED_PARAM(p_swtsp);

    if (!IRIS_SYSTEM_STATUS_IS_OK(SWTSP_Prepare()))
    {
        IRIS_LOG_ERROR(("SWTSP_Prepare() FAILED !!"));
    }
    else
    {
        OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

        ret_stat = f_async_op_result;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Run(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    UBYTE os_err = 0;

    UNUSED_PARAM(p_swtsp);

    if (!IRIS_SYSTEM_STATUS_IS_OK(SWTSP_Run()))
    {
        IRIS_LOG_ERROR(("SWTSP_Run() FAILED !!"));
    }
    else
    {
        OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

        ret_stat = f_async_op_result;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Stop(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    UBYTE os_err = 0;

    UNUSED_PARAM(p_swtsp);

    if (!IRIS_SYSTEM_STATUS_IS_OK(SWTSP_Stop()))
    {
        IRIS_LOG_ERROR(("SWTSP_Stop() FAILED !!"));
    }
    else
    {
        OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

        ret_stat = f_async_op_result;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Free(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    UBYTE os_err = 0;

    UNUSED_PARAM(p_swtsp);

    if (!IRIS_SYSTEM_STATUS_IS_OK(SWTSP_Free()))
    {
        IRIS_LOG_ERROR(("SWTSP_Free() FAILED !!"));
    }
    else
    {
        OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

        ret_stat = f_async_op_result;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Destroy(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;

    UNUSED_PARAM(p_swtsp);

    SWTSP_Destruct(p_swtsp);

    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_ConfigComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                INJMGR_CONFIG_COMP_DATA *p_config_comp_data)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SWTSP_COMPONENT_DATA swtsp_comp_cfg = {0};

    UNUSED_PARAM(p_swtsp);

    swtsp_comp_cfg.config_comp_type = p_config_comp_data->comp_type;
    swtsp_comp_cfg.type =  E_IRIS_MPL_COMP_TYPE_UNDEF;
    swtsp_comp_cfg.encode_type = p_config_comp_data->comp_encode_type;
    swtsp_comp_cfg.pid = p_config_comp_data->comp_pid;
    swtsp_comp_cfg.pcr_pid = p_config_comp_data->pcr_pid;
    swtsp_comp_cfg.emm_pid = p_config_comp_data->emm_pid;

    ret_stat = SWTSP_ConfigureComponent(&swtsp_comp_cfg);
    IRIS_CHECK_STATUS_E(ret_stat, "SWTSP_ConfigureComponent() FAILED !!");

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_EnableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SWTSP_COMPONENT_DATA swtsp_comp_cfg = {0};
    UBYTE os_err = 0;

    UNUSED_PARAM(p_swtsp);

    swtsp_comp_cfg.type = comp_type;

    if (!IRIS_SYSTEM_STATUS_IS_OK(SWTSP_EnableComponent(&swtsp_comp_cfg)))
    {
        IRIS_LOG_ERROR(("SWTSP_EnableComponent() FAILED !!"));
    }
    else
    {
        OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

        ret_stat = f_async_op_result;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_DisableComponent(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    SWTSP_COMPONENT_DATA swtsp_comp_cfg = {0};
    UBYTE os_err = 0;

    UNUSED_PARAM(p_swtsp);

    swtsp_comp_cfg.type = comp_type;

    if (!IRIS_SYSTEM_STATUS_IS_OK(SWTSP_DisableComponent(&swtsp_comp_cfg)))
    {
        IRIS_LOG_ERROR(("SWTSP_DisableComponent() FAILED !!"));
    }
    else
    {
        OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

        ret_stat = f_async_op_result;
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_ClockPrimed(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    /* Unused in SWTSP PUSH Model */
    return IRIS_IMPL_STATUS_OK;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_FramePresented(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    /* Unused in SWTSP PUSH Model */
    return IRIS_IMPL_STATUS_OK;
}


/*============================================================================*/
E_IRIS_MPL_LIVE_COMP_STATUS IRIS_MPL_LIVE_TSPUSH_GetCompStatus(INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;

    return SWTSP_GetCompStatus(p_swtsp, comp_type);
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_Reset(INJECTION_MGR_HANDLE inj_mgr_hdl)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    UBYTE os_err = 0;

    UNUSED_PARAM(p_swtsp);
    UNUSED_PARAM(SWTSP_GetDecoderHandle);

    if (p_swtsp->m_state >= SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED)
    {
        if (GETTID() == f_swtsp_thread_id)
        {
            /* Perform Reset in SYNC if requested from SWTSP Thread itself */
            ret_stat = Swtsp_DoPerformReset(p_swtsp);
            IRIS_CHECK_STATUS_E(ret_stat, "Swtsp_PerformReset() FAILED !!");
        }
        else
        {
            /* Otherwise Post a message and wait for response */
            if (!IRIS_SYSTEM_STATUS_IS_OK(SWTSP_Reset()))
            {
                IRIS_LOG_ERROR(("SWTSP_Reset() FAILED !!"));
            }
            else
            {
                OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

                ret_stat = f_async_op_result;
            }
        }
    }
    else
    {
        PLAYER_LOG_ERROR(("SWTSP not in Prepared. Curr_stat[%s]", Swtsp_StateToString(p_swtsp->m_state)));
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_DisableInputFiltering(
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    UBYTE os_err = 0;

    if (p_swtsp->m_state >= SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED)
    {
        if (GETTID() == f_swtsp_thread_id)
        {
            /* Perform Action in SYNC if requested from SWTSP Thread itself */
            ret_stat = Tspush_DoDisableInputFiltering(p_swtsp, comp_type);
            IRIS_CHECK_STATUS_E(ret_stat, "Tspush_DoDisableInputFiltering() FAILED !!");
        }
        else
        {
            /* Otherwise Post a message and wait for response */
            SWTSP_REQUEST req = {0};

            req.req_type = SWTSP_REQ_DISABLE_INPUT_FILTER;
            req.comp_data.type = comp_type;
            Swtsp_SendRequest(p_swtsp, &req);

            OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

            ret_stat = f_async_op_result;
        }
    }
    else
    {
        PLAYER_LOG_ERROR(("SWTSP not in Prepared. Curr_stat[%s]", Swtsp_StateToString(p_swtsp->m_state)));
    }

    return ret_stat;
}

/*============================================================================*/
IRIS_IMPL_STATUS IRIS_MPL_LIVE_TSPUSH_EnableInputFiltering(
                                            INJECTION_MGR_HANDLE inj_mgr_hdl,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWTSP_INJECTION* p_swtsp = (SWTSP_INJECTION*) inj_mgr_hdl;
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_FAILED;
    UBYTE os_err = 0;

    if (p_swtsp->m_state >= SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED)
    {
        if (GETTID() == f_swtsp_thread_id)
        {
            /* Perform Action in SYNC if requested from SWTSP Thread itself */
            ret_stat = Tspush_DoEnableInputFiltering(p_swtsp, comp_type);
            IRIS_CHECK_STATUS_E(ret_stat, "Tspush_DoEnableInputFiltering() FAILED !!");
        }
        else
        {
            /* Otherwise Post a message and wait for response */
            SWTSP_REQUEST req = {0};

            req.req_type = SWTSP_REQ_ENABLE_INPUT_FILTER;
            req.comp_data.type = comp_type;
            Swtsp_SendRequest(p_swtsp, &req);

            OSSemPend(f_p_async_to_sync_sem, OS_NO_TIMEOUT, &os_err);

            ret_stat = f_async_op_result;
        }
    }
    else
    {
        PLAYER_LOG_ERROR(("SWTSP not in Prepared. Curr_stat[%s]", Swtsp_StateToString(p_swtsp->m_state)));
    }

    return ret_stat;
}


/*****************************************************************************
 *  Function Name : SWTSP_Init
 ****************************************************************************/
 /*!
 *  \brief          Allocate and initialise all resources needed by SWTSP
 *
 *  \param[in]      None
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_Init(void)
{
    DAI_PLAYER_STATUS       ret_status = DAI_PLAYER_STATUS_FAILURE;
    SYSTEM_STATUS           os_stat;
    SWTSP_REQUEST           request = {0};
    SYSTEMUTIL_CTX_Context  sysutil_ctx = {0};

    PLAYER_LOG_FN_ENTRY("SWTSP_Init");
    /* Since f_fp_tspush_handler is registered by IRIS-SDK, there is a chance
     * that the handler is not registered in some unhandled error cases. To
     * avoid NULL check for every read/process loop, we always assign a default
     * empty handler internally when IRIS-SDK has not registered a listener. */
    f_fp_tspush_handler = Tspush_EmptyDefaultTsHandler;

    f_swtsp_injection.m_poll_timeout = SYSTEMITC_API_PEND_FOREVER;
    request.req_type = SWTSP_REQ_THREAD_INIT;
    if (!SYSTEM_STATUS_IS_OK(os_stat = SYSTEMITC_API_Init()))
    {
        PLAYER_LOG_ERROR(("SYSTEMITC_API_Init() FAILED, 0x%08X",
                        os_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK(os_stat = SYSTEMUTIL_THR_Init()))
    {
        PLAYER_LOG_ERROR(("SYSTEMUTIL_THR_Init() FAILED, 0x%08X",
                        os_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK(os_stat = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(
                                                    &f_swtsp_thread,
                                                    IRIS_IMPL_CONFIG_FILENAME,
                                                    TSPUSH_THR_CFG_KEY_PREFIX)))
    {
        PLAYER_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile() FAILED, 0x%08X",
                        os_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK(os_stat = SYSTEMUTIL_THR_SetDetachState(
                                                &f_swtsp_thread,
                                                SYSTEMUTIL_THR_STATE_JOINABLE)))
    {
        PLAYER_LOG_ERROR(("SYSTEMUTIL_THR_SetDetachState() FAILED, 0x%08X", os_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK(os_stat = SYSTEMITC_API_CreateEventQueue(
                                                            &f_swtsp_queue)))
    {
        PLAYER_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue failed with 0x%08X", os_stat));
    }
    else if (!DAI_SYSTEM_STATUS_IS_OK((os_stat = SYSTEMUTIL_THR_Create(
                                                        &f_swtsp_thread,
                                                        TSPUSH_THREAD_NAME,
                                                        Swtsp_InjectionThread,
                                                        NULL,
                                                        sysutil_ctx))))
    {
        PLAYER_LOG_ERROR(("SYSTEMUTIL_THR_Create() FAILED, 0x%08X", os_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK((os_stat = SYSTEMITC_API_PostEvent(
                                                &f_swtsp_queue,
                                                request.req_type,
                                                &request, sizeof(request)))))
    {
        PLAYER_LOG_FATAL(("SYSTEMITC_API_PostEvent(THREAD_INIT) failed"));
    }
    else if (!DAI_SYSTEM_STATUS_IS_OK(Swtsp_ReadConfig()))
    {
        PLAYER_LOG_ERROR(("Swtsp_ReadConfig() FAILED"));
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_Init())
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_Init() FAILED"));
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceConfigParams(NULL,
                                        &f_config.is_pcr_baseline,
                                        &f_config.is_audio_decoder_clock_source,
                                        &f_config.dyanmic_baseline_enabled))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceConfigParams failed"));
    }
    else
    {
        ret_status = DAI_PLAYER_STATUS_OK;
    }

    PLAYER_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/*****************************************************************************
 *  Function Name : SWTSP_Term
 ****************************************************************************/
 /*!
 *  \brief          Terminate SWTSP and free all resources
 *
 *  \param[in]      None
 *  \param[out]     None.
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *                  IRIS_IMPL_STATUS_FAILED for any errors
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS SWTSP_Term(void)
{
    IRIS_IMPL_STATUS    ret_stat = IRIS_IMPL_STATUS_FAILED;
    SYSTEM_STATUS       os_stat = SYSTEMITC_NOT_OK;
    SWTSP_REQUEST       request = { 0 };
    void                *p_thr_ret = NULL;

    PLAYER_LOG_FN_ENTRY("SWTSP_Term");

    request.req_type = SWTSP_REQ_THREAD_TERM;

    if (!SYSTEM_STATUS_IS_OK(SYSTEMITC_API_PostEvent(&f_swtsp_queue,
                                                request.req_type,
                                                &request, sizeof(request))))
    {
        PLAYER_LOG_FATAL(("SYSTEMITC_API_PostEvent(THREAD_TERM) failed"));
    }
    else if (!SYSTEM_STATUS_IS_OK((os_stat = SYSTEMUTIL_THR_Join(
                                                            &f_swtsp_thread,
                                                            &p_thr_ret))))
    {
        PLAYER_LOG_ERROR(("SYSTEMUTIL_THR_Join() failed with 0x%08X", os_stat));
    }
    else if (!SYSTEM_STATUS_IS_OK((os_stat = SYSTEMITC_API_DeleteEventQueue(
                                                            &f_swtsp_queue))))
    {
        PLAYER_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed with 0x%08X",
                        os_stat));
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_Term())
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_Term() FAILED"));
    }
    else
    {
        if (!SYSTEM_STATUS_IS_OK(os_stat = SYSTEMITC_API_Term()))
        {
            PLAYER_LOG_ERROR(("SYSTEMITC_API_Term() FAILED, 0x%08X",
                            os_stat));
        }
        if (!SYSTEM_STATUS_IS_OK(os_stat = SYSTEMUTIL_THR_Term()))
        {
            PLAYER_LOG_ERROR(("SYSTEMUTIL_THR_Term() FAILED, 0x%08X",
                            os_stat));
        }
        f_fp_tspush_handler = NULL;

        ret_stat = IRIS_IMPL_STATUS_OK;
    }

    PLAYER_LOG_FN_EXIT(ret_stat);
    return ret_stat;
}

/*****************************************************************************
 *  Function Name : SWTSP_Construct
 ****************************************************************************/
 /*!
 *  \brief          Construct SWTSP
 *
 *  \param[in]      session_handle - active session handle
 *  \param[out]     None.
 *
 *  \return         valid SWTSP_INJECTION pointer if successful
 *                  NULL for any errors
 *
 *****************************************************************************/
static SWTSP_INJECTION* SWTSP_Construct(DAI_SESSION_HANDLE session_handle,
                                        SWTSP_NOTIFY_FUNC p_ntfy_func,
                                        void* p_user_data)
{
    SWTSP_INJECTION *p_this = &f_swtsp_injection;
    errno_t         safec_ret = EOK;

    PLAYER_DECLARE_FUNCTION("SWTSP_Construct");

    PLAYER_XERR_AB(p_ntfy_func != NULL);

    if (session_handle != NULL)
    {
        if (SWTSP_INJECTION_STATE_INVALID == p_this->m_state)
        {
            p_this->m_state                            = SWTSP_INJECTION_STATE_INIT;
            p_this->m_session_handle                   = session_handle;
            p_this->m_trigger_type                     = E_SWTSP_TRIGGER_TYPE_INVALID;
            p_this->m_trigger_pts                      = IRIS_IMPL_UTIL_PTS_INVALID;
            p_this->m_proc_until_aud_trigger_pts       = IRIS_IMPL_UTIL_PTS_INVALID;
            p_this->m_selected_source                  = E_SWTSP_SOURCE_TYPE_TUNER_DEMUX_OUTPUT;
            p_this->m_poll_timeout          = SYSTEMITC_API_PEND_FOREVER;
            p_this->m_restamp_offset_pts_units         = 0;
            p_this->m_p_nfy_func                       = p_ntfy_func;
            p_this->m_p_user_data                      = p_user_data;
            p_this->p_tuner_dmxout_device_buff         = NULL;
            p_this->tuner_dmxout_device_buff_size      = 0;
            p_this->p_decoder_dmxin_mmap_buff          = NULL;
            p_this->decoder_dmxin_buff_size            = 0;
            p_this->m_demxin_bytes_waiting_consumption = 0;
            p_this->m_demxin_restampped_byte_offset    = 0;
            p_this->m_last_completed_chunk_id          = SWTSP_DEVICE_INVALID_CHUNK_ID;
            p_this->m_next_free_index                  = 0;
            p_this->m_chunks_counter                   = 0;
            p_this->m_num_chunks_in_q                  = 0;
            p_this->m_reserved_chunks_bitmask          = 0;
            p_this->m_reserved_chunk_size              = 0;
            p_this->m_max_chunks                       = 0;
            p_this->m_src_reached_eof                  = FALSE;
            p_this->m_vid_satisfied                    = FALSE;
            p_this->m_aud_satisfied                    = FALSE;
            p_this->m_video_decoder_handle             = DAI_DEVICE_HANDLE_INVALID;
            p_this->m_audio_decoder_handle             = DAI_DEVICE_HANDLE_INVALID;
            p_this->m_pend_procuntil_satisfied_notif   = FALSE;

            p_this->m_content_uid                      = 0;
            p_this->m_is_daifs_eof_reached             = FALSE;
            p_this->m_is_full_eof_reached              = FALSE;
            p_this->m_watchdog_handle                  = IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID;
            p_this->m_do_fixed_buffering               = FALSE;

            p_this->m_initial_buffer_pts               = 0;
            p_this->m_pcr_pid                          = 0;
            p_this->m_configured_emm_pid               = 0;
            p_this->m_rai_looking_time                 = 0;
            p_this->m_pcr_unavail_buffer_time          = 0;
            p_this->m_last_pcr_64                      = IRIS_IMPL_UTIL_PTS_INVALID;
            p_this->m_last_pcr_recv_time_ms            = 0;
            p_this->m_poll_time_for_drift_check        = 0;
            p_this->m_prev_pcr_stc_drift               = 0;
            p_this->m_stc_drift_out_of_range_count     = 0;
            p_this->m_is_live_drifted                  = FALSE;
            p_this->m_enable_aud_comp                  = E_SWTSP_ENABLE_AUDIO_COMPONENT_DEFAULT;
            p_this->m_is_substitution_reset_done       = FALSE;
            p_this->m_parseable_pes_count              = 0;
            p_this->m_pes_timer                        = 0;
            p_this->m_is_pes_timedout                  = FALSE;
            p_this->m_monitor_live_reader_stall_status = FALSE;
            p_this->m_live_reader_stall_time           = 0;
            p_this->m_prev_pcr_base                    = 0;
            p_this->m_current_buffering_level_ms       = 0;
            p_this->m_initial_buffering_needed_ms      = 0;
            p_this->m_pid_for_pacing                   = SWTSP_INVALID_PID;
            p_this->m_prev_displayed_pts               = 0;
            p_this->m_display_pts_stalled_count        = 0;
            p_this->m_spot_start_ad_pts                = IRIS_IMPL_UTIL_PTS_INVALID;
            p_this->m_spot_end_main_pts                = IRIS_IMPL_UTIL_PTS_INVALID;
            p_this->m_spot_start_main_pts              = IRIS_IMPL_UTIL_PTS_INVALID;
            p_this->m_is_ad_file_source                = FALSE;
            p_this->m_live_reader_recovered_count      = 0;

            safec_ret = memset_s(&p_this->m_bufmgr, sizeof(p_this->m_bufmgr),
                                 0, sizeof(p_this->m_bufmgr));
            PLAYER_ASSERT(ERR_IS_OK(safec_ret));

            safec_ret = memset_s(&p_this->m_release_history, sizeof(p_this->m_release_history),
                                 0, sizeof(p_this->m_release_history));
            PLAYER_ASSERT(ERR_IS_OK(safec_ret));

            safec_ret = memset_s(&p_this->m_aud_comp, sizeof(p_this->m_aud_comp),
                                 0, sizeof(p_this->m_aud_comp));
            PLAYER_ASSERT(ERR_IS_OK(safec_ret));

            safec_ret = memset_s(&p_this->m_vid_comp, sizeof(p_this->m_vid_comp),
                                 0, sizeof(p_this->m_vid_comp));
            PLAYER_ASSERT(ERR_IS_OK(safec_ret));

            safec_ret = memset_s(&p_this->m_vid_ad_comp, sizeof(p_this->m_vid_ad_comp),
                                 0, sizeof(p_this->m_vid_ad_comp));
            PLAYER_ASSERT(ERR_IS_OK(safec_ret));

            safec_ret = memset_s(&p_this->m_aud_ad_comp, sizeof(p_this->m_aud_ad_comp),
                                 0, sizeof(p_this->m_aud_ad_comp));
            PLAYER_ASSERT(ERR_IS_OK(safec_ret));
        }
        else
        {
            PLAYER_LOG_ERROR(("SWTSP entry already in use !!!"));
            p_this = NULL;
        }
    }
    else
    {
        PLAYER_LOG_ERROR(("invalid session handle"));
        p_this = NULL;
    }

PLAYER_EXIT_POINT:
    return p_this;
}

/*****************************************************************************
 *  Function Name : SWTSP_Destruct
 ****************************************************************************/
 /*!
 *  \brief          Terminate SWTSP and free all resources
 *
 *  \param[in]      p_swtsp_injection - valid pointer swtsp struct.
 *  \param[out]     None.
 *
 *  \return         None.
 *
 *****************************************************************************/
static void SWTSP_Destruct(SWTSP_INJECTION *p_this)
{
    p_this->m_state = SWTSP_INJECTION_STATE_INVALID;
    p_this->m_p_nfy_func = NULL;
    p_this->m_p_user_data = NULL;
}

/*****************************************************************************
 *  Function Name : SWTSP_Prepare
 ****************************************************************************/
 /*!
 *  \brief          Prepare SWTSP and required devices for injection.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_Prepare( void)
{
    SWTSP_INJECTION   *p_this = &f_swtsp_injection;
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    SWTSP_REQUEST     req = { 0 };

    PLAYER_DECLARE_FUNCTION("SWTSP_Prepare");

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_INIT:
        {
            /* Configure required buffer for injection */
            req.req_type = SWTSP_REQ_CONFIGURE_BUFFER;
            Swtsp_SendRequest(p_this, &req);
            status = DAI_PLAYER_STATUS_OK;
            break;
        }

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        case SWTSP_INJECTION_STATE_LAST:
        default:
        {
            PLAYER_LOG_FATAL(("Unexpected state %s", Swtsp_StateToString(p_this->m_state)));
            break;
        }
    }

    return status;
}

/*****************************************************************************
 *  Function Name : SWTSP_ConfigureComponent
 ****************************************************************************/
 /*!
 *  \brief          Set the selected audio and video component data.
 *
 *  \param[in]      p_comp_data - ptr of configure component data.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_ConfigureComponent (SWTSP_COMPONENT_DATA *p_comp_data)
{
    SWTSP_INJECTION   *p_this = &f_swtsp_injection;
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    SWTSP_REQUEST     req = {0};

    PLAYER_DECLARE_FUNCTION("SWTSP_ConfigureComponent");

    if (p_this->m_state >= SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED)
    {
        /* Only audio and video component supported. */
        if ((E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO == p_comp_data->config_comp_type) ||
           (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO == p_comp_data->config_comp_type) ||
           (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_EMM == p_comp_data->config_comp_type) ||
           (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO_ECM == p_comp_data->config_comp_type) ||
           (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO_ECM == p_comp_data->config_comp_type))
        {
            /* Start Injection request */
            req.req_type = SWTSP_REQ_CONFIGURE_COMPONENT;
            req.comp_data = *p_comp_data;
            Swtsp_SendRequest(p_this, &req);
            status = DAI_PLAYER_STATUS_OK;
        }
        else
        {
            PLAYER_LOG_ERROR(("Invalid Comp typ %d", p_comp_data->type));
        }
    }
    else
    {
        PLAYER_LOG_FATAL(("SWTSP not yet Prepared. Curr_stat[%s]", Swtsp_StateToString(p_this->m_state)));
    }

    return status;
}

/*****************************************************************************
 *  Function Name : SWTSP_Run
 ****************************************************************************/
 /*!
 *  \brief          Run SWTSP and configured devices for injection.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_Run (void)
{
    SWTSP_INJECTION   *p_this = &f_swtsp_injection;
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    SWTSP_REQUEST     req = {0};

    PLAYER_DECLARE_FUNCTION("SWTSP_Run");

    /* sanity check that listener is registered */
    PLAYER_XERR_AB(p_this->m_p_nfy_func != NULL);

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        {
            PLAYER_LOG_MIL(("Starting Swtsp injection at state %s",
                            Swtsp_StateToString(p_this->m_state)));

            /* Start Injection request */
            req.req_type = SWTSP_REQ_INJECTION_START;
            Swtsp_SendRequest(p_this, &req);
            status = DAI_PLAYER_STATUS_OK;
            break;
        }

        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        {
            PLAYER_LOG_WARN(("Already Swtsp Started"));
            status = DAI_PLAYER_STATUS_OK;
            break;
        }

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        case SWTSP_INJECTION_STATE_LAST:
        default:
        {
            PLAYER_LOG_FATAL(("Unexpected state %s", Swtsp_StateToString(p_this->m_state)));
            break;
        }
    }

PLAYER_EXIT_POINT:
    return status;
}

/*****************************************************************************
 *  Function Name : SWTSP_EnableComponent
 ****************************************************************************/
 /*!
 *  \brief          Enable the requested component for injection.
 *
 *  \param[in]      p_comp_data - component data to be enabled.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_EnableComponent (SWTSP_COMPONENT_DATA *p_comp_data)
{
    SWTSP_INJECTION   *p_this = &f_swtsp_injection;
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    SWTSP_REQUEST     req = { 0 };

    PLAYER_DECLARE_FUNCTION ("SWTSP_EnableComponent");

    if (p_this->m_state >= SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED)
    {
        req.req_type  = SWTSP_REQ_ENABLE_COMPONENT;
        req.comp_data = *p_comp_data;

        Swtsp_SendRequest (p_this, &req);
        status = DAI_PLAYER_STATUS_OK;
    }
    else
    {
        PLAYER_LOG_FATAL(("Injection not started. %s", Swtsp_StateToString(p_this->m_state)));
    }

    return status;
}

/*****************************************************************************
 *  Function Name : SWTSP_DisableComponent
 ****************************************************************************/
 /*!
 *  \brief          Disable the requested component for injection.
 *
 *  \param[in]      p_comp_data - component data to be disabled.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_DisableComponent (SWTSP_COMPONENT_DATA *p_comp_data)
{
    SWTSP_INJECTION   *p_this = &f_swtsp_injection;
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    SWTSP_REQUEST     req = { 0 };

    PLAYER_DECLARE_FUNCTION ("SWTSP_DisableComponent");

    if (p_this->m_state >= SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED)
    {
        req.req_type  = SWTSP_REQ_DISABLE_COMPONENT;
        req.comp_data = *p_comp_data;

        Swtsp_SendRequest (p_this, &req);
        status = DAI_PLAYER_STATUS_OK;
    }
    else
    {
        PLAYER_LOG_FATAL(("Injection not started. %s", Swtsp_StateToString(p_this->m_state)));
    }

    return status;
}

/*===========================================================================*/
static E_IRIS_MPL_COMP_STATUS SWTSP_GetCompStatus(SWTSP_INJECTION *p_this,
                                        E_IRIS_MPL_COMP_TYPE comp_type)
{
    E_IRIS_MPL_LIVE_COMP_STATUS comp_status = E_IRIS_MPL_LIVE_COMP_STATUS_DISABLED;
    SWTSP_COMPONENT_DATA *p_comp_data = NULL;

    switch (comp_type)
    {
        case E_IRIS_MPL_COMP_TYPE_VIDEO:
            p_comp_data = &p_this->m_vid_comp;
            break;

        case E_IRIS_MPL_COMP_TYPE_AUDIO:
            p_comp_data = &p_this->m_aud_comp;
            break;

        /* We are not interested in any other components */
        case E_IRIS_MPL_COMP_TYPE_UNDEF:
        case E_IRIS_MPL_COMP_TYPE_LAST:
            PLAYER_LOG_FATAL(("unsupported comp type %d !!!", comp_type));
            break;
    }

    if (p_comp_data->is_comp_enabled)
    {
        comp_status = E_IRIS_MPL_LIVE_COMP_STATUS_RUNNING;
    }

    return comp_status;
}

/*****************************************************************************
 *  Function Name : SWTSP_Stop
 ****************************************************************************/
 /*!
 *  \brief          Stop SWTSP and configured devices.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_Stop (void)
{
    SWTSP_INJECTION   *p_this = &f_swtsp_injection;
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    SWTSP_REQUEST     req = {0};
    SWTSP_NOTIFY_INFO response = {0};

    PLAYER_DECLARE_FUNCTION("SWTSP_Stop");

    /* sanity check that listener is registered */
    PLAYER_XERR_AB(p_this->m_p_nfy_func != NULL);

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        {
            /* Stop Injection request */
            PLAYER_LOG_MIL(("Stopping Swtsp injection at state %s",
                            Swtsp_StateToString(p_this->m_state)));

            req.req_type = SWTSP_REQ_INJECTION_STOP;
            Swtsp_SendRequest(p_this, &req);
            status = DAI_PLAYER_STATUS_OK;
            break;
        }

        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        {
            PLAYER_LOG_WARN(("Already Swtsp Stopped"));
            status = DAI_PLAYER_STATUS_OK;
            response.type   = E_SWTSP_NOTIFY_TYPE_INJECTION_STOPPED;
            response.status = status;
            Swtsp_SendNotificationToListener(p_this, &response);
            break;
        }

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_LAST:
        default:
        {
            PLAYER_LOG_FATAL(("Unexpected state %s", Swtsp_StateToString(p_this->m_state)));
            break;
        }
    }

PLAYER_EXIT_POINT:
    return status;
}

/*****************************************************************************
 *  Function Name : SWTSP_Free
 ****************************************************************************/
 /*!
 *  \brief          Free SWTSP and configured devices.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS SWTSP_Free( void)
{
    SWTSP_INJECTION   *p_this = &f_swtsp_injection;
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    SWTSP_REQUEST     req = {0};

    PLAYER_DECLARE_FUNCTION("SWTSP_Free");

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        {
            /* Stop Injection request */
            req.req_type = SWTSP_REQ_FREE;
            Swtsp_SendRequest(p_this, &req);
            status = DAI_PLAYER_STATUS_OK;
            break;
        }

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        case SWTSP_INJECTION_STATE_LAST:
        default:
        {
            PLAYER_LOG_FATAL(("Free requested at unexpected state %s",
                              Swtsp_StateToString(p_this->m_state)));
            break;
        }
    }

    return status;
}

/*****************************************************************************
 *  Function Name : SWTSP_Reset
 ****************************************************************************/
 /*!
 *  \brief          Reset the SWTSP.
 *
 *  \param[in]      None.
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static IRIS_IMPL_STATUS SWTSP_Reset(void)
{
    SWTSP_INJECTION *p_this = &f_swtsp_injection;
    SWTSP_REQUEST   req = {0};
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;

    PLAYER_DECLARE_FUNCTION("SWTSP_Reset");

    if (p_this->m_state >= SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED)
    {
        req.req_type = SWTSP_REQ_RESET;
        PLAYER_LOG_MIL(("Starting Reset"));
        Swtsp_SendRequest(p_this, &req);
    }
    else
    {
        PLAYER_LOG_FATAL(("SWTSP Reset should not be called before Configure !!!"));
        ret_stat = IRIS_IMPL_STATUS_INVALID_STATE;
    }

    return ret_stat;
}

/*****************************************************************************
 *  Function Name : SWTSP_GetDecoderHandle
 ****************************************************************************/
 /*!
 *  \brief          Get the video decoder handle to retrieve the displaying PTS.
 *
 *  \param[in]      p_this - SWTSP Injection ptr.
 *  \param[out]     None.
 *
 *  \return         Video decoder DAI_DEVICE_HANDLE
 *
 *****************************************************************************/
static DAI_DEVICE_HANDLE SWTSP_GetDecoderHandle (SWTSP_INJECTION *p_this)
{
    return p_this->m_video_decoder_handle;
}


/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*****************************************************************************
 *  Function Name : Swtsp_ReadConfig
 ****************************************************************************/
 /*!
 *  \brief          Open player config file, read and store the config values in swtsp internal structure then close config file.
 *
 *  \param[in]      None
 *  \param[out]     None.
 *
 *  \return         DAI_PLAYER_STATUS_OK if successful
 *                  DAI_PLAYER_STATUS_FAILURE for any errors
 *
 *****************************************************************************/
static DAI_PLAYER_STATUS Swtsp_ReadConfig(void)
{
    DAI_PLAYER_STATUS ret_stat = DAI_PLAYER_STATUS_OK;
    SYSTEM_STATUS sys_stat = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    PLAYER_LOG_FN_ENTRY("Swtsp_ReadConfig");

    /* Open config file */
    if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_OpenFile(
                                                    IRIS_IMPL_CONFIG_FILENAME,
                                                    &file_handle))))
    {
        PLAYER_LOG_FATAL(("SYSTEMCONFIG_OpenFile() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                    file_handle,
                                    "SWTSP",
                                    "TUNER_DMXOUT_SOURCE_POLL_TIMEOUT",
                                    &f_config.tuner_dmxout_src_poll_timeout))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(
                                            file_handle,
                                            "SWTSP",
                                            "FILE_SOURCE_POLL_TIMEOUT",
                                            &f_config.file_src_poll_timeout))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "PROC_UNTIL_AUDIO_PTS_DIFF",
                                        &f_config.proc_until_audio_pts_diff))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "INITIAL_BUFFERING_PERIOD",
                                        &f_config.initial_buffering_ms))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "PROC_UNTIL_PTS_TOLERANCE",
                                        &f_config.proc_until_pts_tolerance))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "PROC_FROM_PTS_TOLERANCE",
                                        &f_config.proc_from_pts_tolerance))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue() failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetBooleanValue(
                                    file_handle,
                                    "SWTSP",
                                    "CLOCK_DRIFT_RECOVERY_NEEDED",
                                    &f_config.is_clock_drift_recovery_needed))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue(CLOCK_DRIFT_RECOVERY_NEEDED) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetBooleanValue(
                                    file_handle,
                                    "SWTSP",
                                    "ENABLE_LIVE_READER_RECOVERY",
                                    &f_config.is_live_reader_recovery_enabled))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue(ENABLE_LIVE_READER_RECOVERY) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetBooleanValue(file_handle,
                                        "SWTSP",
                                        "AD_INJECTION_PACING_ENABLED",
                                        &f_config.is_pacing_enabled))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue(AD_INJECTION_PACING_ENABLED) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "AD_INJECTION_PACING_BUFFER_AHEAD_MS",
                                        &f_config.pacing_buffer_ahead_ms))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(AD_INJECTION_PACING_BUFFER_AHEAD_MS) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetBooleanValue(file_handle,
                                        "SWTSP",
                                        "LIVE_PTS_RESTAMP_ENABLED",
                                        &f_config.is_live_pts_restamp_enabled))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetBooleanValue(LIVE_PTS_RESTAMP_ENABLED) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "LIVE_PTS_RESTAMP_OFFSET",
                                        &f_config.live_pts_restamp_offset_ms))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(LIVE_PTS_RESTAMP_OFFSET) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!DAI_SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "AVOID_AD_INJECTION_PACING_BOF_MS",
                                        &f_config.bof_avoid_pacing_duration_ms))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(AVOID_AD_INJECTION_PACING_BOF_MS) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!DAI_SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "AVOID_AD_INJECTION_PACING_EOF_MS",
                                        &f_config.eof_avoid_pacing_duration_ms))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(AVOID_AD_INJECTION_PACING_EOF_MS) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else if(!DAI_SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                        "SWTSP",
                                        "MIN_THRESHOLD_LIMIT_IN_BUFFER",
                                        &f_config.minimum_buffer_threshold_limit))))
    {
        PLAYER_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue(MIN_THRESHOLD_LIMIT_IN_BUFFER) failed 0x%08X", sys_stat));
        ret_stat = DAI_PLAYER_STATUS_FAILURE;
    }
    else
    {
        /* Iinitial buffering is not applicable for PCR baseline.*/
        if ((TRUE == f_config.is_pcr_baseline) &&
            (FALSE == f_config.dyanmic_baseline_enabled))
        {
            f_config.initial_buffering_ms = 0;
        }

        PLAYER_LOG_MIL(("TUNER_DMXOUT_SOURCE_POLL_TIMEOUT %u, FILE_SOURCE_POLL_TIMEOUT %u,"
                        "PROC_UNTIL_AUDIO_PTS_DIFF %u, INITIAL_BUFFERING_PERIOD %u, "
                        "CLOCK_DRIFT_RECOVERY_NEEDED %u, ENABLE_LIVE_READER_RECOVERY %u",
                        f_config.tuner_dmxout_src_poll_timeout,
                        f_config.file_src_poll_timeout,
                        f_config.proc_until_audio_pts_diff,
                        f_config.initial_buffering_ms,
                        f_config.is_clock_drift_recovery_needed,
                        f_config.is_live_reader_recovery_enabled));

        PLAYER_LOG_MIL(("AD_INJECTION_PACING_ENABLED %u, AD_INJECTION_PACING_BUFFER_AHEAD_MS %u,"
                        "LIVE_PTS_RESTAMP_ENABLED %u, LIVE_PTS_RESTAMP_OFFSET %u ms, AVOID_AD_INJECTION_PACING BOF %ums, EOF %ums,"
                        "MIN_THRESHOLD_LIMIT_IN_BUFFER %u",
                        f_config.is_pacing_enabled, f_config.pacing_buffer_ahead_ms, f_config.is_live_pts_restamp_enabled,
                        f_config.live_pts_restamp_offset_ms, f_config.bof_avoid_pacing_duration_ms, f_config.eof_avoid_pacing_duration_ms,
                        f_config.minimum_buffer_threshold_limit));
    }

    if (SYSTEMCONFIG_HANDLE_INVALID != file_handle)
    {
        if(!SYSTEM_STATUS_IS_OK((sys_stat = SYSTEMCONFIG_CloseFile(file_handle))))
        {
            PLAYER_LOG_FATAL(("SYSTEMCONFIG_CloseFile() failed 0x%08X", sys_stat));
            ret_stat = DAI_PLAYER_STATUS_FAILURE;
        }
    }

    PLAYER_LOG_FN_EXIT(ret_stat);
    return ret_stat;
}

#if defined(IRIS_TSPUSH_ENABLE_THREAD_PROFILING)
/*---------------------------------------------------------------------------*/
static uint32_t IrisMplTspush_GetCpuTimeMs(void)
{
    return (clock() / (CLOCKS_PER_SEC / 1000));
}
#endif

/*****************************************************************************
 *  Function Name : Swtsp_InjectionThread
 ****************************************************************************/
 /*!
 *  \brief          SWTSP thread which handles reading of Demux output buffer TS data
 *                  and injecting those data into Chunk Input. It also handles requests
 *                  from PLAYER MAIN Thread to control SWTSP behavior.
 *
 *  \param[in]      p_arg - Argument passed from thread creater
 *
 *  \return         NULL
 *
 *****************************************************************************/
static void *Swtsp_InjectionThread(_in_ void *p_arg)
{
    SYSTEM_STATUS   sys_stat;
    uintptr_t       request_type;
    SWTSP_REQUEST   request;
    size_t          payload_size = sizeof(request);
    bool            thread_active = TRUE;
    SWTSP_INJECTION *p_this = &f_swtsp_injection;
#ifdef DAI_ENABLE_PROBE_THREAD_STATE
    int32_t         thread_state_index = -1;
#endif
#if defined(IRIS_TSPUSH_ENABLE_THREAD_PROFILING)
    uint32_t        before_poll_time_ms = 0u;
    uint32_t        after_poll_time_ms = 0u;
    uint32_t        before_cputime_ms = 0u;
    uint32_t        after_cputime_ms = 0u;
#endif

    PLAYER_LOG_FN_ENTRY("Swtsp_InjectionThread");

    UNUSED_PARAM(p_arg);

    f_swtsp_thread_id = GETTID();

    while (thread_active)
    {
#if defined(IRIS_TSPUSH_ENABLE_THREAD_PROFILING)
        before_cputime_ms = IrisMplTspush_GetCpuTimeMs();
        before_poll_time_ms = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
        if (p_this->m_poll_timeout != SYSTEMITC_API_PEND_FOREVER)
        {
            uint32_t time_since_last_poll_return_ms =
                                    before_poll_time_ms - after_poll_time_ms;
            if (time_since_last_poll_return_ms > p_this->m_poll_timeout)
            {
                PLAYER_LOG_WARN(("POLL=> ThreadExecutedRealTime %u ms since last poll() return ! ProcessCpuUsage %u ms",
                                time_since_last_poll_return_ms,
                                (before_cputime_ms - after_cputime_ms)));
            }
        }
#endif

        sys_stat = SYSTEMITC_API_PendEvent(&f_swtsp_queue, p_this->m_poll_timeout);

#if defined(IRIS_TSPUSH_ENABLE_THREAD_PROFILING)
        after_cputime_ms = IrisMplTspush_GetCpuTimeMs();
        after_poll_time_ms = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
        if (p_this->m_poll_timeout != SYSTEMITC_API_PEND_FOREVER)
        {
            uint32_t poll_time_taken_ms = after_poll_time_ms - before_poll_time_ms;
            if (poll_time_taken_ms > (p_this->m_poll_timeout + SWTSP_POLL_TOLERANCE_MS))
            {
                PLAYER_LOG_WARN(("POLL=> poll() with timeout %u ms blocked too long - %u ms ! ProcessCpuUsage %u ms",
                                p_this->m_poll_timeout, poll_time_taken_ms,
                                (after_cputime_ms - before_cputime_ms)));
            }
        }
#endif

        if (SYSTEM_STATUS_IS_OK(sys_stat))
        {
            sys_stat = SYSTEMITC_API_ReadEvent(&f_swtsp_queue, &request_type,
                                            (void*) &request, &payload_size);
            if (SYSTEM_STATUS_IS_OK(sys_stat))
            {
                PLAYER_LOG_MIL(("Received SWTSP_%s ", Swtsp_RequestTypeToString(request.req_type)));

                DAI_PROBE_SET_THREAD_STATE(request.req_type, E_DAI_PROBE_EVENT_STARTED, DAI_PLAYER_COMP_ID,thread_state_index)

                switch (request.req_type)
                {
                    case SWTSP_REQ_THREAD_INIT:
                    {
                        PLAYER_LOG_MIL(("SWTSP Thread Ready"));
                        break;
                    }

                    case SWTSP_REQ_CONFIGURE_BUFFER:
                    {
                        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleBufferConfigure (p_this))
                        {
                            PLAYER_LOG_ERROR(("Swtsp_HandleBufferConfigure failed"));
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("SWTSP Thread Buffer Configured"));
                        }
                        break;
                    }

                    case SWTSP_REQ_INJECTION_START:
                    {
                        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleInjectionStart (p_this))
                        {
                            PLAYER_LOG_ERROR(("Swtsp_HandleInjectionStart failed"));
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("SWTSP Thread Injection Started. Poll Timeout %dms, dyanmic_baseline_enabled %d",
                                                                               p_this->m_poll_timeout,
                                                                               f_config.dyanmic_baseline_enabled));
                        }
                        break;
                    }

                    case SWTSP_REQ_CONFIGURE_COMPONENT:
                    {
                        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleConfigureComponent (p_this, &request))
                        {
                            PLAYER_LOG_ERROR(("Swtsp_HandleConfigureComponent failed"));
                        }
                        break;
                    }

                    case SWTSP_REQ_ENABLE_COMPONENT:
                    {
                        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleEnableComponent (p_this, &request))
                        {
                            PLAYER_LOG_ERROR(("Swtsp_HandleEnableComponent failed"));
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("SWTSP component enabled"));
                        }
                        break;
                    }

                    case SWTSP_REQ_DISABLE_COMPONENT:
                    {
                        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleDisableComponent (p_this, &request))
                        {
                            PLAYER_LOG_ERROR(("Swtsp_HandleDisableComponent failed"));
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("SWTSP component disabled"));
                        }
                        break;
                    }

                    case SWTSP_REQ_INJECTION_STOP:
                    {
                        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleInjectionStop (p_this))
                        {
                            PLAYER_LOG_ERROR(("Swtsp_HandleInjectionStop failed"));
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("SWTSP Thread Injection Stopped"));
                        }
                        break;
                    }

                    case SWTSP_REQ_FREE:
                    {
                        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleFree (p_this))
                        {
                            PLAYER_LOG_ERROR(("Swtsp_HandleFree failed"));
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("SWTSP Thread Freed"));
                        }
                        break;
                    }

                    case SWTSP_REQ_RESET:
                    {
                        Swtsp_HandleRequestReset(p_this);
                        break;
                    }

                    case SWTSP_REQ_DISABLE_INPUT_FILTER:
                    {
                        Swtsp_HandleRequestDisableInputFilter(p_this, &request);
                        break;
                    }

                    case SWTSP_REQ_ENABLE_INPUT_FILTER:
                    {
                        Swtsp_HandleRequestEnableInputFilter(p_this, &request);
                        break;
                    }

                    case SWTSP_REQ_THREAD_TERM:
                    {
                        PLAYER_LOG_MIL(("SWTSP Thread Terminated"));
                        thread_active = FALSE;
                        break;
                    }

                    default:
                    {
                        PLAYER_LOG_WARN(("Request type %d not handled", request.req_type));
                        break;
                    }
                }
                DAI_PROBE_SET_THREAD_STATE(request.req_type, E_DAI_PROBE_EVENT_ENDED, DAI_PLAYER_COMP_ID,thread_state_index)
            }
            else
            {
                PLAYER_LOG_ERROR(("SYSTEMITC_API_ReadEvent() failed with status 0x%X",
                                sys_stat));
            }
        }
        else if (SYSTEMITC_TIMEOUT == sys_stat)
        {
            if (p_this->m_poll_timeout == f_config.initial_buffering_ms)
            {
                p_this->m_poll_timeout = f_config.tuner_dmxout_src_poll_timeout;
            }

            DAI_PROBE_SET_THREAD_STATE(SYSTEMITC_TIMEOUT,
                                    E_DAI_PROBE_EVENT_STARTED,
                                    DAI_PLAYER_COMP_ID,
                                    thread_state_index)

            Swtsp_HandlePollTimeout (p_this);

            DAI_PROBE_SET_THREAD_STATE(SYSTEMITC_TIMEOUT,
                                    E_DAI_PROBE_EVENT_ENDED,
                                    DAI_PLAYER_COMP_ID,
                                    thread_state_index)
        }
        else
        {
            PLAYER_LOG_ERROR(("SYSTEMITC_API_PendEvent() failed with status 0x%X",
                            sys_stat));
        }
    }

    PLAYER_LOG_FN_EXIT(0u);
    return NULL;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_SendRequest (SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request)
{
    PLAYER_DECLARE_FUNCTION("Swtsp_SendRequest");

    UNUSED_PARAM(p_this);

    if (!SYSTEM_STATUS_IS_OK((SYSTEMITC_API_PostEvent(&f_swtsp_queue,
                                                    p_request->req_type,
                                                    p_request,
                                                    sizeof(SWTSP_REQUEST)))))
    {
        PLAYER_LOG_FATAL(("SYSTEMITC_API_PostEvent(%s) failed",
                        Swtsp_RequestTypeToString(p_request->req_type)));
    }
}

/*---------------------------------------------------------------------------*/
static void Swtsp_HandlePollTimeout(SWTSP_INJECTION *p_this)
{
    PLAYER_DECLARE_FUNCTION("Swtsp_HandlePollTimeout");

    /* On every poll timeout, process data from source */
    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
            /* Read and write the data */
            if (DAI_PLAYER_STATUS_OK != Swtsp_HandleFreeConsumedChunkFromDmxInBuffer (p_this))
            {
                PLAYER_LOG_ERROR(("Swtsp_HandleFreeConsumedChunkFromDmxInBuffer failed"));
            }
            Swtsp_HandleRequestLookingRAI (p_this);
            break;

        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
            /* Read and write the data */
            if (DAI_PLAYER_STATUS_OK != Swtsp_HandleFreeConsumedChunkFromDmxInBuffer (p_this))
            {
                PLAYER_LOG_ERROR(("Swtsp_HandleFreeConsumedChunkFromDmxInBuffer failed"));
            }

            Swtsp_HandleRequestProcessDataFromSource (p_this);
            break;

        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
            PLAYER_LOG_WARN(("Not reading at state %s", Swtsp_StateToString(p_this->m_state)));
            break;

        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_LAST:
        default:
            PLAYER_LOG_FATAL(("Unexpected state %s", Swtsp_StateToString(p_this->m_state)));
            break;
    }
}

/*---------------------------------------------------------------------------*/
static void Swtsp_SendNotificationToListener(SWTSP_INJECTION *p_this,
                                                  SWTSP_NOTIFY_INFO *p_response)
{
    PLAYER_DECLARE_FUNCTION("Swtsp_SendNotificationToListener");

    if (p_this->m_p_nfy_func)
    {
        PLAYER_LOG_MIL(("Sending notification %s status:%0x%x", Swtsp_NotifyTypeToString(p_response->type),
                                                                p_response->status));
        p_response->p_user_data = p_this->m_p_user_data;
        p_this->m_p_nfy_func(p_response);
    }
    else
    {
        PLAYER_LOG_FATAL(("Notification Listener not set"));

        /* There is a possible race case, before notification function calling, SWTSP destory getting called.
         * So avoiding semaphore lock up, post semaphore from here.
         */
        f_async_op_result = p_response->status;
        (void) OSSemPost(f_p_async_to_sync_sem);
    }
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleBufferConfigure(SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS     status = DAI_PLAYER_STATUS_OK;
    DAI_SYSTEM_STATUS     util_stat = DAIUTIL_STATUS_FAILED;
    SWTSP_NOTIFY_INFO     response = {0};
    DAI_MPL_DEVICE_PARAMS device_params = { 0 };

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleBufferConfigure");

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(p_this->m_session_handle,
                                        E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                        &(p_this->m_tuner_dmxout_device_handle),
                                        &device_params))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }
    else if (DAI_SDK_MPL_STATUS_OK == IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(p_this->m_session_handle,
                                                                 E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT,
                                                                 &(p_this->m_decoder_dmxin_device_handle),
                                                                 &device_params))
    {
        p_this->p_decoder_dmxin_mmap_buff = device_params.p_device_buff;
        p_this->decoder_dmxin_buff_size   = device_params.device_buff_size;

        p_this->m_reserved_chunk_size     = device_params.max_chunk_size;
        p_this->m_max_chunks              = device_params.max_chunks;
    }
    else
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }

    if (DAI_SYSTEM_STATUS_IS_OK(status))
    {
        /* To process the TS data, set decoder demux input mmaped buffer as a circular buffer mgr. */
        util_stat = IRIS_IMPL_UTIL_CIRCBUF_SetBuffer(&(p_this->m_bufmgr),
                                          p_this->p_decoder_dmxin_mmap_buff,
                                          p_this->decoder_dmxin_buff_size);
        PLAYER_ASSERT(util_stat == DAIUTIL_STATUS_OK);
        IRIS_CHECK_STATUS_E(status, "DAI_CIRCBUF_GetReadPointers failed");

        IRIS_IMPL_UTIL_CIRCBUF_Empty(&p_this->m_bufmgr);

        util_stat = IRIS_IMPL_UTIL_WATCHDOG_Register (SWTSP_WATCHDOG_NAME,
                                       SWTSP_WATCHDOG_WARN_TIMEOUT,
                                       SWTSP_WATCHDOG_ERROR_TIMEOUT,
                                       &p_this->m_watchdog_handle);
        PLAYER_ASSERT(util_stat == DAIUTIL_STATUS_OK);

        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED);
        status = DAI_PLAYER_STATUS_OK;
    }

    /* Notify prepared to client */
    response.type   = E_SWTSP_NOTIFY_TYPE_PREPARED;
    response.status = status;
    Swtsp_SendNotificationToListener(p_this, &response);

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleConfigureComponent (SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleConfigureComponent");

    if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO == p_request->comp_data.config_comp_type)
    {
        p_this->m_enable_aud_comp = E_SWTSP_ENABLE_AUDIO_COMPONENT_DEFAULT;

        if (Swtsp_IsVideoBaselineSelected (p_request->comp_data.encode_type))
        {
            if (FALSE == p_this->m_is_substitution_reset_done)
            {
                /* Do not check during channel change and to be checked only at PID change */
                if ((E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF != p_this->m_aud_comp.encode_type) &&
                   (SWTSP_IsDolbyEncodeType (p_request->comp_data.encode_type)))
                {
                    if (SWTSP_IsDolbyEncodeType(p_this->m_aud_comp.encode_type))
                    {
                        p_this->m_enable_aud_comp = E_SWTSP_ENABLE_AUDIO_COMPONENT_DOLBY_TO_DOLBY;
                    }
                    else
                    {
                        p_this->m_enable_aud_comp = E_SWTSP_ENABLE_AUDIO_COMPONENT_MPEG_TO_DOLBY;
                    }

                    /* During audio pid change and dolby audio is selcted, clock source will change
                     * to video decoder. So need to stop and start the video decoder to apply
                     * correction in clock device. Stop the video decoder here and start it again
                     * in enable audio component call.
                     */
                    if (E_SWTSP_ENABLE_AUDIO_COMPONENT_MPEG_TO_DOLBY == p_this->m_enable_aud_comp)
                    {
                        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
                        {
                            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                                    E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                    p_this->m_video_decoder_handle,
                                                                                    FALSE))
                            {
                                PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
                            }
                        }
                    }
                }
            }
            else
            {
                /* Substitution device reset is called because of audio pid change and different
                 * audio codec is selected, need to do proper initial buffering based on codec type.
                 */
                switch (p_this->m_state)
                {
                    case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
                    {
                        /* MPEG to DOLBY audio change. Flush the video buffer here to do buffering.
                         * Audio buffer flush will happen in SHIM through core_4_0.
                         */
                        if (!SWTSP_IsDolbyEncodeType(p_this->m_aud_comp.encode_type) &&
                            SWTSP_IsDolbyEncodeType (p_request->comp_data.encode_type))
                        {
                            if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
                            {
                                if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                                        E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                        p_this->m_video_decoder_handle,
                                                                                        TRUE))
                                {
                                    PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
                                }

                                if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                                        E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                        p_this->m_video_decoder_handle,
                                                                                        TRUE))
                                {
                                    PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
                                }
                            }

                            Swtsp_ResetInitialBufferingParams (p_this);
                            Swtsp_ResetPCRSTCDriftParams (p_this);
                            Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_LOOKING_RAI);
                        }
                    }
                        break;

                    case SWTSP_INJECTION_STATE_LOOKING_RAI:
                    case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
                    {
                        /* DOLBY to MPEG audio. Already buffering in-progress. So stop the
                        * buffering here and start the video decoder. Audio decoder start
                        * will be called as part of enable audio component call.
                        */
                        if (SWTSP_IsDolbyEncodeType(p_this->m_aud_comp.encode_type) &&
                            !SWTSP_IsDolbyEncodeType (p_request->comp_data.encode_type))
                        {
                            if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
                            {
                                if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                                        E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                        p_this->m_video_decoder_handle,
                                                                                        FALSE))
                                {
                                    PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
                                }
                            }

                            Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);
                        }
                    }
                        break;

                    default:
                        break;
                }

                p_this->m_is_substitution_reset_done = FALSE;
            }
        }
        else if ((f_config.dyanmic_baseline_enabled) && (TRUE == f_config.is_pcr_baseline))
        {
            /* We observed Lip sync issue when switch from dolby to mpeg encode type. videodecoder
             * procfs status shows, AV sync flag is not setted properly. Looks like clock sync device configured in freerun,
             * eventhough we configured clockfilter in clocksync device. So done the video decoder stop start to
             * do the AV sync operation properly.
             */
            if (SWTSP_IsDolbyEncodeType(p_this->m_aud_comp.encode_type) &&
               (!SWTSP_IsDolbyEncodeType(p_request->comp_data.encode_type)))
            {
                p_this->m_enable_aud_comp = E_SWTSP_ENABLE_AUDIO_COMPONENT_DOLBY_TO_MPEG;
                if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                        E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                        p_this->m_video_decoder_handle,
                                                                        FALSE))
                {
                    PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
                }
            }
        }

        p_this->m_aud_comp.encode_type = p_request->comp_data.encode_type;
        p_this->m_aud_comp.pid = p_request->comp_data.pid;
    }
    else if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO == p_request->comp_data.config_comp_type)
    {
        p_this->m_vid_comp.encode_type = p_request->comp_data.encode_type;
        p_this->m_vid_comp.pid         = p_request->comp_data.pid;
        p_this->m_pcr_pid              = p_request->comp_data.pcr_pid;

        if (0 != p_request->comp_data.emm_pid)
        {
            if (DAI_PLAYER_STATUS_OK != Swtsp_ConfigureEMMPid (p_this, p_request->comp_data.emm_pid))
            {
                PLAYER_LOG_ERROR(("Swtsp_ConfigureEMMPid failed"));
                status = DAI_PLAYER_STATUS_FAILURE;
            }
        }
    }
    else if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_EMM == p_request->comp_data.config_comp_type)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_ConfigureEMMPid (p_this, p_request->comp_data.pid))
        {
            PLAYER_LOG_ERROR(("Swtsp_ConfigureEMMPid failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }
    else if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO_ECM == p_request->comp_data.config_comp_type)
    {
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(p_this->m_tuner_dmxout_device_handle,
                                                                       E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                       TRUE,
                                                                       E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO_ECM,
                                                                       p_request->comp_data.pid))
        {
            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: AddComponent failed. Pid %d", p_request->comp_data.pid));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
        else
        {
            PLAYER_LOG_MIL(("TUNER_DEMUX_OUTPUT: Audio ECM pid %d configured", p_request->comp_data.pid));
        }
    }
    else if (E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO_ECM == p_request->comp_data.config_comp_type)
    {
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(p_this->m_tuner_dmxout_device_handle,
                                                                       E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                       TRUE,
                                                                       E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO_ECM,
                                                                       p_request->comp_data.pid))
        {
            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: AddComponent failed. Pid %d", p_request->comp_data.pid));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
        else
        {
            PLAYER_LOG_MIL(("TUNER_DEMUX_OUTPUT: Video ECM pid %d configured", p_request->comp_data.pid));
        }
    }
    else
    {
        status = DAI_PLAYER_STATUS_FAILURE;
        PLAYER_LOG_ERROR(("Invalid Comp typ %d", p_request->comp_data.type));
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleEnableComponent (SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request)
{
    DAI_PLAYER_STATUS     status = DAI_PLAYER_STATUS_OK;
    SWTSP_NOTIFY_INFO     response = {0};

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleEnableComponent");

    if (E_IRIS_MPL_COMP_TYPE_AUDIO == p_request->comp_data.type)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleEnableAudioComponent (p_this))
        {
            PLAYER_LOG_ERROR(("Swtsp_HandleEnableAudioComponent failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }
    else if (E_IRIS_MPL_COMP_TYPE_VIDEO == p_request->comp_data.type)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleEnableVideoComponent (p_this))
        {
            PLAYER_LOG_ERROR(("Swtsp_HandleEnableVideoComponent failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }

    /* Notify component enabled to client */
    response.type   = E_SWTSP_NOTIFY_TYPE_COMPONENT_ENABLED;
    response.status = status;
    Swtsp_SendNotificationToListener(p_this, &response);

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleEnableVideoComponent (SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS     status = DAI_PLAYER_STATUS_OK;
    DAI_MPL_DEVICE_PARAMS device_params = { 0 };
    bool                  is_pcr_pid_added = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleEnableVideoComponent");

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        {
            if (FALSE == p_this->m_vid_comp.is_comp_enabled)
            {
                if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(p_this->m_session_handle,
                                                                            E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                            &(p_this->m_video_decoder_handle),
                                                                            &device_params))
                {
                    PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(VIDEO_DECODER) failed"));
                    status = DAI_PLAYER_STATUS_FAILURE;
                }

                if (FALSE == p_this->m_vid_comp.is_filtering_enabled)
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(p_this->m_tuner_dmxout_device_handle,
                                                                                   E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                                   TRUE,
                                                                                   E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO,
                                                                                   p_this->m_vid_comp.pid))
                    {
                        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: AddComponent failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        p_this->m_vid_comp.is_filtering_enabled = TRUE;
                    }
                }

                if ((0 != p_this->m_pcr_pid) && (p_this->m_vid_comp.pid != p_this->m_pcr_pid))
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(p_this->m_tuner_dmxout_device_handle,
                                                                                   E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                                   TRUE,
                                                                                   E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO,
                                                                                   p_this->m_pcr_pid))
                    {
                        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: PCR Pid Config failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        PLAYER_LOG_MIL(("Separate PCR Pid %d & configed", p_this->m_pcr_pid));
                        is_pcr_pid_added = TRUE;
                    }
                }

                if (DAI_SYSTEM_STATUS_IS_OK(status))
                {
                    Swtsp_ResetPCRSTCDriftParams (p_this);
                    if (Swtsp_IsVideoBaselineSelected (p_this->m_aud_comp.encode_type))
                    {
                        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_LOOKING_RAI);
                    }
                    else
                    {
                        if (FALSE == f_config.is_pcr_baseline)
                        {
                            /* start the video decoder immediately when passthrough mode */
                            if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
                            {
                                if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                                                        E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                        p_this->m_video_decoder_handle,
                                                                                        FALSE))
                                {
                                    PLAYER_LOG_ERROR(("VIDEO_DECODER: IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
                                    status = DAI_PLAYER_STATUS_FAILURE;
                                }
                                else
                                {
                                    PLAYER_LOG_MIL(("Vid dcoder started"));
                                }
                            }
                        }

                        p_this->m_poll_timeout = f_config.initial_buffering_ms;
                        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);
                    }

                    /* Set polling falg to monitor the demux output buffer level */
                    if (TRUE == f_config.is_live_reader_recovery_enabled)
                    {
                        p_this->m_monitor_live_reader_stall_status = TRUE;
                        p_this->m_live_reader_stall_time           = 0;
                        p_this->m_live_reader_recovered_count      = 0;
                    }

                    if(DAI_SYSTEM_STATUS_IS_OK(status))
                    {
                        PLAYER_LOG_MIL(("Vid Comp Enbld: VidPid %d, PcrPid %d", p_this->m_vid_comp.pid, p_this->m_pcr_pid));
                        p_this->m_vid_comp.is_comp_enabled = TRUE;
                    }
                    else
                    {
                        PLAYER_LOG_ERROR(("Vid Comp Enable Failed, Trying to reset recovery"));
                        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                                                E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                p_this->m_video_decoder_handle,
                                                                                FALSE))
                        {
                            PLAYER_LOG_ERROR(("VIDEO_DECODER: IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
                            status = DAI_PLAYER_STATUS_FAILURE;
                        }
                        else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                                                     E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                     p_this->m_video_decoder_handle,
                                                                                     FALSE))
                        {
                            PLAYER_LOG_ERROR(("VIDEO_DECODER: IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
                            status = DAI_PLAYER_STATUS_FAILURE;
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("Vid Comp Enbld: VidPid %d, PcrPid %d", p_this->m_vid_comp.pid, p_this->m_pcr_pid));
                            p_this->m_vid_comp.is_comp_enabled = TRUE;
                        }
                    }
                }
                else
                {
                    PLAYER_LOG_ERROR(("Vid Comp Enable Failed. Remove added component"));

                    if (p_this->m_vid_comp.is_filtering_enabled == TRUE)
                    {
                        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(p_this->m_tuner_dmxout_device_handle,
                                                               E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                               FALSE,
                                                               E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO,
                                                               p_this->m_vid_comp.pid))
                        {
                            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: RemoveComponent failed"));
                        }
                        p_this->m_vid_comp.is_filtering_enabled = FALSE;
                    }

                    if (is_pcr_pid_added)
                    {
                        if(DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(p_this->m_tuner_dmxout_device_handle,
                                                               E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                               FALSE,
                                                               E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO,
                                                               p_this->m_pcr_pid))
                        {
                            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: Remove PCR Pid failed"));
                        }
                    }

                    if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
                    {
                        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(p_this->m_session_handle,
                                                                     E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                     p_this->m_video_decoder_handle))
                        {
                            PLAYER_LOG_ERROR(("VID DECODER device remove failed"));
                        }
                        p_this->m_video_decoder_handle = DAI_DEVICE_HANDLE_INVALID;
                    }
                }
            }
            else
            {
                PLAYER_LOG_WARN(("Vid Comp Alrdy Enbld. Pid %d", p_this->m_vid_comp.pid));
            }
        }
            break;

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        case SWTSP_INJECTION_STATE_LAST:
        default:
            status = DAI_PLAYER_STATUS_FAILURE;
            PLAYER_LOG_ERROR(("Unexpected State. Curr_stat %s, Pid %d",
                               Swtsp_StateToString(p_this->m_state),
                               p_this->m_vid_comp.pid));
            break;
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleEnableAudioComponent (SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS     status = DAI_PLAYER_STATUS_OK;
    DAI_MPL_DEVICE_PARAMS device_params = { 0 };
    bool                  is_decoder_start = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleEnableAudioComponent");

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        {
            if (FALSE == p_this->m_aud_comp.is_comp_enabled)
            {
                if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(p_this->m_session_handle,
                                                                            E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                            &(p_this->m_audio_decoder_handle),
                                                                            &device_params))
                {
                    PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetDeviceHandle(AUDIO_DECODER) failed"));
                    status = DAI_PLAYER_STATUS_FAILURE;
                }

                if (FALSE == p_this->m_aud_comp.is_filtering_enabled)
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent (p_this->m_tuner_dmxout_device_handle,
                                                                                    E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                                    TRUE,
                                                                                    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO,
                                                                                    p_this->m_aud_comp.pid))
                    {
                        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: AddComponent failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        p_this->m_aud_comp.is_filtering_enabled = TRUE;
                    }
                }

                if (DAI_SYSTEM_STATUS_IS_OK(status))
                {
                    /* initial buffering for channel change, feed removal card removal
                     * case and substitution reset because of audio change.
                     */
                    if (Swtsp_IsVideoBaselineSelected (p_this->m_aud_comp.encode_type) &&
                       (E_SWTSP_ENABLE_AUDIO_COMPONENT_DEFAULT == p_this->m_enable_aud_comp))
                    {
                        /* radio service : without calling configure component for video, audio enable copoment called means we are in radio service */
                        if (p_this->m_vid_comp.pid == 0)
                        {
                            /* PTS and PCR based initial buffering is not needed for radio service. */
                            is_decoder_start = TRUE;
                        }
                        else
                        {
                            Swtsp_ResetInitialBufferingParams (p_this);
                            /* If video component is running and audio component stop and start module is invoked, need to do initial buffering again to avoid the noise in AV */
                            Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_LOOKING_RAI);
                        }
                    }
                    else
                    {
                        is_decoder_start = TRUE;
                    }

                    Swtsp_ResetPCRSTCDriftParams (p_this);
                    /* Start the video decoder here for during audio pid dolby type change. */
                    if ((Swtsp_IsVideoBaselineSelected(p_this->m_aud_comp.encode_type) &&
                       (E_SWTSP_ENABLE_AUDIO_COMPONENT_MPEG_TO_DOLBY == p_this->m_enable_aud_comp)) ||
                       (E_SWTSP_ENABLE_AUDIO_COMPONENT_DOLBY_TO_MPEG == p_this->m_enable_aud_comp))
                    {
                        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
                        {
                            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                                     E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                                     p_this->m_video_decoder_handle,
                                                                                     FALSE))
                            {
                                PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
                            }
                            else
                            {
                                PLAYER_LOG_INFO(("Vid dcoder started for Aud change"));
                            }
                        }

                        p_this->m_enable_aud_comp = E_SWTSP_ENABLE_AUDIO_COMPONENT_DEFAULT;
                    }

                    if ((DAI_DEVICE_HANDLE_INVALID != p_this->m_audio_decoder_handle) &&
                       (TRUE == is_decoder_start))
                    {
                        if (FALSE == f_config.is_pcr_baseline)
                        {
                            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                                     E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                                     p_this->m_audio_decoder_handle,
                                                                                     FALSE))
                            {
                                PLAYER_LOG_ERROR(("AUDIO_DECODER: IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
                                status = DAI_PLAYER_STATUS_FAILURE;
                            }
                            else
                            {
                                PLAYER_LOG_MIL(("Aud dcoder started"));
                            }
                        }

                        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);
                    }

                    if(DAI_SYSTEM_STATUS_IS_OK(status))
                    {
                        PLAYER_LOG_MIL(("Aud Comp Enbled: Pid %d", p_this->m_aud_comp.pid));
                        p_this->m_aud_comp.is_comp_enabled = TRUE;
                    }
                    else
                    {
                        PLAYER_LOG_ERROR(("Aud Comp Enable Failed, Try for reset recovery"));
                        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                                E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                                p_this->m_audio_decoder_handle,
                                                                                FALSE))
                        {
                            PLAYER_LOG_ERROR(("AUDIO_DECODER: IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
                            status = DAI_PLAYER_STATUS_FAILURE;
                        }
                        else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                                      E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                                      p_this->m_audio_decoder_handle,
                                                                                      FALSE))
                        {
                            PLAYER_LOG_ERROR(("AUDIO_DECODER: IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
                            status = DAI_PLAYER_STATUS_FAILURE;
                        }
                        else
                        {
                            PLAYER_LOG_MIL(("Aud Comp Enbled: Pid %d", p_this->m_aud_comp.pid));
                            p_this->m_aud_comp.is_comp_enabled = TRUE;
                        }
                    }
                }
                else
                {
                    PLAYER_LOG_ERROR(("Aud Comp Enable Failed"));
                    if (p_this->m_aud_comp.is_filtering_enabled == TRUE)
                    {
                        if(DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(p_this->m_tuner_dmxout_device_handle,
                                                          E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                          FALSE,
                                                          E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO,
                                                          p_this->m_aud_comp.pid))
                        {
                            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: RemoveComponent failed"));
                        }
                        p_this->m_aud_comp.is_filtering_enabled = FALSE;
                    }

                    if (DAI_DEVICE_HANDLE_INVALID != p_this->m_audio_decoder_handle)
                    {
                        if(DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(p_this->m_session_handle,
                                                                 E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                 p_this->m_audio_decoder_handle))
                        {
                            PLAYER_LOG_ERROR(("AUD DECODER device remove failed"));
                        }
                        p_this->m_audio_decoder_handle = DAI_DEVICE_HANDLE_INVALID;
                    }
                }
            }
            else
            {
                PLAYER_LOG_WARN(("Aud Comp Alrdy Enbled. Pid %d", p_this->m_aud_comp.pid));
            }
        }
            break;

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        case SWTSP_INJECTION_STATE_LAST:
        default:
            status = DAI_PLAYER_STATUS_FAILURE;
            PLAYER_LOG_ERROR(("Unexpected State. Curr_stat %s, Pid %d",
                               Swtsp_StateToString(p_this->m_state),
                               p_this->m_aud_comp.pid));
            break;
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleDisableComponent (SWTSP_INJECTION *p_this, SWTSP_REQUEST *p_request)
{
    DAI_PLAYER_STATUS     status = DAI_PLAYER_STATUS_OK;
    SWTSP_NOTIFY_INFO     response = {0};

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleDisableComponent");

    if (E_IRIS_MPL_COMP_TYPE_AUDIO == p_request->comp_data.type)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleDisableAudioComponent (p_this))
        {
            PLAYER_LOG_ERROR(("Swtsp_HandleDisableAudioComponent failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }
    else if (E_IRIS_MPL_COMP_TYPE_VIDEO == p_request->comp_data.type)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleDisableVideoComponent (p_this))
        {
            PLAYER_LOG_ERROR(("Swtsp_HandleDisableVideoComponent failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }

    /* Notify component disabled to client */
    response.type   = E_SWTSP_NOTIFY_TYPE_COMPONENT_DISABLED;
    response.status = status;
    Swtsp_SendNotificationToListener(p_this, &response);

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleDisableVideoComponent (SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        {
            if (TRUE == p_this->m_vid_comp.is_comp_enabled)
            {
                if (TRUE == p_this->m_vid_comp.is_filtering_enabled)
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent (p_this->m_tuner_dmxout_device_handle,
                                                                                    E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                                    FALSE,
                                                                                    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO,
                                                                                    p_this->m_vid_comp.pid))
                    {
                        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: RemoveComponent failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        p_this->m_vid_comp.is_filtering_enabled = FALSE;
                    }
                }

                if ((0 != p_this->m_pcr_pid) && (p_this->m_vid_comp.pid != p_this->m_pcr_pid))
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent (p_this->m_tuner_dmxout_device_handle,
                                                                                    E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                                    FALSE,
                                                                                    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO,
                                                                                    p_this->m_pcr_pid))
                    {
                        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: PCR Pid Remv failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        PLAYER_LOG_MIL(("Separate PCR Pid %d & Remvd", p_this->m_pcr_pid));
                    }
                }

                if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(
                                                                    p_this->m_session_handle,
                                                                    E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                    p_this->m_video_decoder_handle))
                    {
                        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(VIDEO_DECODER) failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        p_this->m_video_decoder_handle = DAI_DEVICE_HANDLE_INVALID;
                    }
                }

                Swtsp_ResetInitialBufferingParams (p_this);
                Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT);

                if(DAI_SYSTEM_STATUS_IS_OK(status))
                {
                    PLAYER_LOG_MIL(("Vid Comp Remvd: Pid %d", p_this->m_vid_comp.pid));
                    p_this->m_vid_comp.is_comp_enabled = FALSE;
                }
                else
                {
                    PLAYER_LOG_ERROR(("Vid Comp Disable Failed"));
                }
            }
            else
            {
                PLAYER_LOG_WARN(("Vid Comp Alrdy Remvd. Pid %d", p_this->m_vid_comp.pid));
            }
        }
            break;

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        case SWTSP_INJECTION_STATE_LAST:
        default:
            status = DAI_PLAYER_STATUS_FAILURE;
            PLAYER_LOG_ERROR(("Unexpected State. Curr_stat %s, Pid %d",
                               Swtsp_StateToString(p_this->m_state),
                               p_this->m_vid_comp.pid));
            break;
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleDisableAudioComponent (SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
        {
            if (TRUE == p_this->m_aud_comp.is_comp_enabled)
            {
                if (TRUE == p_this->m_aud_comp.is_filtering_enabled)
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent (p_this->m_tuner_dmxout_device_handle,
                                                                                    E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                                    FALSE,
                                                                                    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO,
                                                                                    p_this->m_aud_comp.pid))
                    {
                        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: RemoveComponent failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        p_this->m_aud_comp.is_filtering_enabled = FALSE;
                    }
                }

                if (DAI_DEVICE_HANDLE_INVALID != p_this->m_audio_decoder_handle)
                {
                    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(
                                                                    p_this->m_session_handle,
                                                                    E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                    p_this->m_audio_decoder_handle))
                    {
                        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(AUDIO_DECODER) failed"));
                        status = DAI_PLAYER_STATUS_FAILURE;
                    }
                    else
                    {
                        p_this->m_audio_decoder_handle = DAI_DEVICE_HANDLE_INVALID;
                    }
                }

                /* radio service : without calling configure component for video, audio enable component called means we are in radio service */
                if (p_this->m_vid_comp.pid == 0)
                {
                    /* PTS and PCR based initial buffering is not needed for radio service. */
                    Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT);
                }

                if(DAI_SYSTEM_STATUS_IS_OK(status))
                {
                    PLAYER_LOG_MIL(("Aud Comp Remvd: Pid %d", p_this->m_aud_comp.pid));
                    p_this->m_aud_comp.is_comp_enabled = FALSE;
                }
                else
                {
                    PLAYER_LOG_ERROR(("Aud Comp Disable Failed"));
                }
            }
            else
            {
                PLAYER_LOG_WARN(("Aud Comp Alrdy Remvd. Pid %d", p_this->m_aud_comp.pid));
            }
        }
            break;

        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        case SWTSP_INJECTION_STATE_LAST:
        default:
            status = DAI_PLAYER_STATUS_FAILURE;
            PLAYER_LOG_ERROR(("Unexpected State. Curr_stat %s, Pid %d",
                               Swtsp_StateToString(p_this->m_state),
                               p_this->m_aud_comp.pid));
            break;
    	}

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleInjectionStart(SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
    SWTSP_NOTIFY_INFO response = {0};

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleInjectionStart");

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                            E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                            p_this->m_tuner_dmxout_device_handle,
                                                                            FALSE))
    {
        PLAYER_LOG_FATAL(("TUNER_DEMUX_OUTPUT: IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                            E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT,
                                                                            p_this->m_decoder_dmxin_device_handle,
                                                                            FALSE))
    {
        PLAYER_LOG_FATAL(("DECODER_DEMUX_INPUT: IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }
    else
    {
        p_this->m_selected_source  = E_SWTSP_SOURCE_TYPE_TUNER_DEMUX_OUTPUT;
        p_this->m_poll_timeout     = f_config.tuner_dmxout_src_poll_timeout;

#if defined(DUMP_ALL_TS_TO_FILE)
        Swtsp_OpenNewTSDumpFile(p_this, p_this->m_selected_source);
#endif

        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT);
    }

    Swtsp_ResetInitialBufferingParams (p_this);
    Swtsp_ResetPCRSTCDriftParams (p_this);

    /* Notify Injection started to client */
    response.type   = E_SWTSP_NOTIFY_TYPE_INJECTION_STARTED;
    response.status = status;
    Swtsp_SendNotificationToListener(p_this, &response);

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleInjectionStop(SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
    SWTSP_NOTIFY_INFO response = {0};

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleInjectionStop");

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                            E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                            p_this->m_tuner_dmxout_device_handle,
                                                                            FALSE))
    {
        PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                            E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT,
                                                                            p_this->m_decoder_dmxin_device_handle,
                                                                            FALSE))
    {
        PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }
    else
    {
        Swtsp_ResetPCRSTCDriftParams (p_this);
        p_this->m_poll_timeout               = SYSTEMITC_API_PEND_FOREVER;
        p_this->m_enable_aud_comp            = E_SWTSP_ENABLE_AUDIO_COMPONENT_DEFAULT;
        p_this->m_is_substitution_reset_done = FALSE;
        p_this->m_aud_comp.encode_type = E_IRIS_MPL_COMP_ENCODING_TYPE_UNDEF;

        p_this->m_monitor_live_reader_stall_status = FALSE;
        p_this->m_live_reader_stall_time           = 0;
        p_this->m_live_reader_recovered_count      = 0;

        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT);
    }

#if defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE)
    if (f_p_file_handle)
    {
        PLAYER_LOG_MIL(("TsDumpFile closed: %p", f_p_file_handle));
        (void) fclose(f_p_file_handle);
        f_p_file_handle = NULL;
    }
#endif /* defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE) */

    /* Notify Injection stopped to client */
    response.type   = E_SWTSP_NOTIFY_TYPE_INJECTION_STOPPED;
    response.status = status;
    Swtsp_SendNotificationToListener(p_this, &response);

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleFree(SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
    SWTSP_NOTIFY_INFO response = {0};

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleFree");

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(p_this->m_session_handle,
                                                    E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                    p_this->m_tuner_dmxout_device_handle))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }
    else if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle(p_this->m_session_handle,
                                                        E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT,
                                                        p_this->m_decoder_dmxin_device_handle))
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_ReleaseDeviceHandle failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }
    else
    {
        if (!DAI_SYSTEM_STATUS_IS_OK(IRIS_IMPL_UTIL_WATCHDOG_UnRegister(p_this->m_watchdog_handle)))
        {
            PLAYER_LOG_ERROR(("IRIS_IMPL_UTIL_WATCHDOG_UnRegister() failed"));
        }

        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_INIT);

        p_this->m_configured_emm_pid = 0;
        p_this->m_vid_comp.pid = 0;
        p_this->m_vid_comp.is_comp_enabled = FALSE;
        p_this->m_vid_comp.is_filtering_enabled = FALSE;

        p_this->m_aud_comp.pid = 0;
        p_this->m_aud_comp.is_comp_enabled = FALSE;
        p_this->m_aud_comp.is_filtering_enabled = FALSE;
    }

    /* Notify prepared to client */
    response.type   = E_SWTSP_NOTIFY_TYPE_FREE_DONE;
    response.status = status;
    Swtsp_SendNotificationToListener(p_this, &response);

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_DoPerformReset(SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS  status = DAI_PLAYER_STATUS_OK;
    errno_t            safec_ret = EOK;
    bool               is_do_device_reset = TRUE;

    PLAYER_DECLARE_FUNCTION("Swtsp_DoPerformReset");

    PLAYER_LOG_MIL(("Reset requested at state %s",
                    Swtsp_StateToString(p_this->m_state)));

    switch (p_this->m_state)
    {
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
        {
            if (E_SWTSP_SOURCE_TYPE_TUNER_DEMUX_OUTPUT == p_this->m_selected_source)
            {
                if (E_SWTSP_TRIGGER_TYPE_PTS == p_this->m_trigger_type)
                {
                    /* Do device reset when any one of the pts is satisfied. */
                    if ((FALSE == p_this->m_vid_satisfied) &&
                       (FALSE == p_this->m_aud_satisfied))
                    {
                        is_do_device_reset = FALSE;
                    }
                }
            }
        }
            break;

        /* Reset could be followed by SelectSource */
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
            /* do device reset */
            break;

        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
        case SWTSP_INJECTION_STATE_INIT:
        case SWTSP_INJECTION_STATE_INVALID:
        case SWTSP_INJECTION_STATE_LAST:
            PLAYER_LOG_FATAL(("Reset not expected in state %s !!!",
                              Swtsp_StateToString(p_this->m_state)));
            is_do_device_reset = FALSE;
            status = DAI_PLAYER_STATUS_FAILURE;
            break;
    }

#if defined(DUMP_AD_SPOT_TO_FILE)
    /* If only spot dumping enabled and dumping currently active, then we set
     * f_procfrm_satisfied_to_close_file so that dumping stops after sometime. */
    if (f_p_file_handle)
    {
        f_procfrm_satisfied_to_close_file = TRUE;
    }
#endif

    if (TRUE == is_do_device_reset)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_DoDeviceReset (p_this, FALSE))
        {
            PLAYER_LOG_ERROR(("Swtsp_DoDeviceReset Failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }

        /* source is always DEMUX_OUTPUT connected to TUNER */
        p_this->m_selected_source = E_SWTSP_SOURCE_TYPE_TUNER_DEMUX_OUTPUT;

        p_this->m_demxin_bytes_waiting_consumption = 0;
        p_this->m_num_chunks_in_q                  = 0;
        p_this->m_reserved_chunks_bitmask          = 0;
        p_this->m_next_free_index                  = 0;

        safec_ret = memset_s(&p_this->m_release_history, sizeof(p_this->m_release_history),
                             0, sizeof(p_this->m_release_history));
        PLAYER_ASSERT(ERR_IS_OK(safec_ret));

        p_this->m_trigger_type               = E_SWTSP_TRIGGER_TYPE_INVALID;
        p_this->m_trigger_pts                = IRIS_IMPL_UTIL_PTS_INVALID;
        p_this->m_proc_until_aud_trigger_pts = IRIS_IMPL_UTIL_PTS_INVALID;
        p_this->m_is_substitution_reset_done = TRUE;
        p_this->m_vid_satisfied              = FALSE;
        p_this->m_aud_satisfied              = FALSE;

        /* After reset, SWTSP should be in steady streaming. So move SWTSP state to
          * SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH irrespective of previous state.
          */
        Swtsp_ResetInitialBufferingParams (p_this);
        Swtsp_ResetPCRSTCDriftParams (p_this);
        if (Swtsp_IsVideoBaselineSelected (p_this->m_aud_comp.encode_type))
        {
            Swtsp_SetState (p_this, SWTSP_INJECTION_STATE_LOOKING_RAI);
        }
        else
        {
            p_this->m_poll_timeout = f_config.initial_buffering_ms;
            Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);
        }
    }
    else
    {
        p_this->m_trigger_type               = E_SWTSP_TRIGGER_TYPE_INVALID;
        p_this->m_trigger_pts                = IRIS_IMPL_UTIL_PTS_INVALID;
        p_this->m_proc_until_aud_trigger_pts = IRIS_IMPL_UTIL_PTS_INVALID;

        Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_HandleRequestReset(SWTSP_INJECTION *p_this)
{
    SWTSP_NOTIFY_INFO response = { 0 };

    response.type   = E_SWTSP_NOTIFY_TYPE_TSP_RESET_DONE;

    /* Perform the Reset */
    response.status = Swtsp_DoPerformReset(p_this);

    /* Send RESET_DONE notification to registered listener */
    Swtsp_SendNotificationToListener(p_this, &response);
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Tspush_DoDisableInputFiltering(SWTSP_INJECTION* p_swtsp,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SWTSP_COMPONENT_DATA* p_comp_info =
                                Tspush_GetCompInfoByType(p_swtsp, comp_type);
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE mpl_live_device_comp_type =
                                Swtsp_ConvertMplToLiveDeviceCompType (comp_type);

    if (p_comp_info && p_comp_info->is_filtering_enabled)
    {
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(
                                        p_swtsp->m_tuner_dmxout_device_handle,
                                        E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                        /* is_add = */ false,
                                        mpl_live_device_comp_type,
                                        p_comp_info->pid))
        {
            IRIS_LOG_ERROR(("TUNER_DEMUX_OUTPUT: RemoveComponent failed"));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            p_swtsp->m_is_ad_file_source = true;
            p_comp_info->is_filtering_enabled = false;

            /* If LIVE drift has been detected since TUNE or last SUBSTITUTION,
             * then flush the decoder rate buffers at the point where switch to
             * AD injection is being started. */
            if (TRUE == p_swtsp->m_is_live_drifted)
            {
                PLAYER_LOG_WARN(("STC drifted by %d ms from LIVE PCR. Do Reset",
                                p_swtsp->m_prev_pcr_stc_drift));
                if (DAI_PLAYER_STATUS_OK != Swtsp_DoDeviceReset(p_swtsp, TRUE))
                {
                    PLAYER_LOG_ERROR(("Swtsp_DoDeviceReset() FAILED"));
                }

                Swtsp_ResetPCRSTCDriftParams(p_swtsp);
            }
        }
    }

#if defined(DUMP_AD_SPOT_TO_FILE)
        if(NULL == f_p_file_handle)
        {
            Swtsp_OpenNewTSDumpFile(p_swtsp, p_swtsp->m_selected_source);
        }
#endif

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_HandleRequestDisableInputFilter(SWTSP_INJECTION *p_this,
                                            SWTSP_REQUEST *p_request)
{
    SWTSP_NOTIFY_INFO response = { 0 };

    response.type   = E_SWTSP_NOTIFY_TYPE_DISABLE_INPUT_FILTER_DONE;

    /* Perform the action */
    response.status = Tspush_DoDisableInputFiltering(p_this,
                                            p_request->comp_data.type);

    /* Send DONE notification to registered listener */
    Swtsp_SendNotificationToListener(p_this, &response);
}

/*---------------------------------------------------------------------------*/
static IRIS_IMPL_STATUS Tspush_DoEnableInputFiltering(SWTSP_INJECTION* p_swtsp,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    IRIS_IMPL_STATUS ret_stat = IRIS_IMPL_STATUS_OK;
    SWTSP_COMPONENT_DATA* p_comp_info =
                                Tspush_GetCompInfoByType(p_swtsp, comp_type);
    E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE mpl_live_device_comp_type =
                                Swtsp_ConvertMplToLiveDeviceCompType (comp_type);

    if (p_comp_info && !p_comp_info->is_filtering_enabled)
    {
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(
                                        p_swtsp->m_tuner_dmxout_device_handle,
                                        E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                        /* is_add = */ true,
                                        mpl_live_device_comp_type,
                                        p_comp_info->pid))
        {
            IRIS_LOG_ERROR(("TUNER_DEMUX_OUTPUT: AddComponent failed"));
            ret_stat = IRIS_IMPL_STATUS_FAILED;
        }
        else
        {
            p_swtsp->m_is_ad_file_source = false;
            p_comp_info->is_filtering_enabled = true;
        }
    }

#if defined(DUMP_AD_SPOT_TO_FILE)
            f_procfrm_satisfied_to_close_file = TRUE;
#endif

    return ret_stat;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_HandleRequestEnableInputFilter(SWTSP_INJECTION *p_this,
                                            SWTSP_REQUEST *p_request)
{
    SWTSP_NOTIFY_INFO response = { 0 };

    response.type   = E_SWTSP_NOTIFY_TYPE_ENABLE_INPUT_FILTER_DONE;

    /* Perform the action */
    response.status = Tspush_DoEnableInputFiltering(p_this,
                                            p_request->comp_data.type);

    /* Send DONE notification to registered listener */
    Swtsp_SendNotificationToListener(p_this, &response);
}

/*---------------------------------------------------------------------------*/
static void Swtsp_HandleRequestProcessDataFromSource(SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    uint32_t          bytes_to_write = 0u;
    bool              proc_until_satisfied = FALSE;
    bool              proc_from_satisfied = FALSE;
    SWTSP_NOTIFY_INFO response = { 0 };
    uint32_t          pts_satisfied_offset = 0;
    bool              is_q_full = FALSE;
    bool              is_valid_pts_range = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleRequestProcessDataFromSource");

    /* Allowing read data from demux output buffer in below states. */
    if ((p_this->m_state == SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT) ||
        (p_this->m_state == SWTSP_INJECTION_STATE_INITIAL_BUFFERING) ||
        (p_this->m_state == SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH) ||
        (p_this->m_state == SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET) ||
        (p_this->m_state == SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET))
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleReadDataFromDemuxOutput (p_this))
        {
            PLAYER_LOG_ERROR(("Tuner Dmxout Read failed"));
        }

        if ((f_config.is_clock_drift_recovery_needed == TRUE) &&
            (p_this->m_is_ad_file_source == false))
        {
            /* Calculate drift only when injecting MAIN. During AD, PCR data is
             * not available. Also injecting more data from file system will not
             * cause data underflow.
             */
            p_this->m_poll_time_for_drift_check += p_this->m_poll_timeout;
            if (p_this->m_poll_time_for_drift_check >= SWTSP_DRIFT_MONITORING_INTERVAL_MS)
            {
                bool is_video_baseline = Swtsp_IsVideoBaselineSelected(
                                                p_this->m_aud_comp.encode_type);
                status = Swtsp_CalculatePCRSTCDrift(p_this, is_video_baseline);
                p_this->m_poll_time_for_drift_check = 0;
            }
        }
    }

    /* get the available bytes in demux input buffer to process it. */
    bytes_to_write = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr);

    /* the already injected data to driver and waiting for last comsumed data from driver is counting in m_demxin_bytes_waiting_consumption variable.
        * so no need to inject those data to again and that reason only substract from data available in buffer.
        */
    bytes_to_write -= p_this->m_demxin_bytes_waiting_consumption;

    /* Check ProcessUntil(PTS) if set */
    if ((p_this->m_state == SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET) &&
        (p_this->m_trigger_type == E_SWTSP_TRIGGER_TYPE_PTS))
    {
        /* If valid PES packet is not found in buffer for particular period(2sec),
         * we do not parse PES packet for further data. Inject the data into demux
         * input without parsing. In this case splicer module will call subctitution
         * reset for OUT_PTS_TIMEOUT reason.
         */
        if (FALSE == p_this->m_is_pes_timedout)
        {
            if (bytes_to_write > 0)
            {
                p_this->m_is_pes_timedout = Swtsp_IsPESTimedOut (p_this);
            }

            /* parse the DECODER DEMUX INPUT buffer looking for ProcessUntil trigger PTS */
            status = Swtsp_DoSearchTriggerPtsInDmxInBuffer (p_this,
                                                            &p_this->m_bufmgr,
                                                            bytes_to_write,
                                                            &pts_satisfied_offset,
                                                            &proc_until_satisfied,
                                                            &is_valid_pts_range);
            PLAYER_ASSERT(status == DAI_PLAYER_STATUS_OK);
        }

        PLAYER_LOG_INFO(("ProcUntil: bytes_to_write %u. pts_satisfied_offset %u", bytes_to_write, pts_satisfied_offset));
    }

    /* In SWTSP method we cannot directly discarding the data by calling advance read pointer API. The logic here is
     * injected data added to release history with chunk id. Once receive the completed chunk id from driver then only need to
     * call the advance read pointer. During process from, to discard the data, need to add that in release history with out inject
     * those data into chunk input. Depending on the chunk completed id from driver, or release history current index holding the
     * discarding data, then only call the advance read poniter to discard.
    */
    /* Check ProcessFrom(PTS) if set */
    if ((p_this->m_state == SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET) &&
       (p_this->m_trigger_type == E_SWTSP_TRIGGER_TYPE_PTS))
    {
        if (Swtsp_IsDmxInChunkInputQFull (p_this) == FALSE)
        {
            /* parse the DECODER DEMUX INPUT buffer looking for ProcessFrom trigger PTS */
            status = Swtsp_DoSearchTriggerPtsInDmxInBuffer (p_this,
                                                            &p_this->m_bufmgr,
                                                            bytes_to_write,
                                                            &pts_satisfied_offset,
                                                            &proc_from_satisfied,
                                                            &is_valid_pts_range);
            PLAYER_ASSERT(status == DAI_PLAYER_STATUS_OK);
            PLAYER_LOG_INFO(("ProcFrom: Inject %u bytes to chunkinput. pts_satisfied_offset %u", bytes_to_write, pts_satisfied_offset));
        }
        else
        {
            PLAYER_LOG_WARN(("ProcFrom: Chunk Q full"));
            bytes_to_write = 0u;
        }
    }

    if (SWTSP_INJECTION_STATE_INITIAL_BUFFERING == p_this->m_state)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleInitialBuffering (p_this, bytes_to_write))
        {
            PLAYER_LOG_ERROR(("Swtsp_HandleInitialBuffering Failed"));
        }
    }

    if (bytes_to_write > 0u)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleWriteDataToDemuxInput (p_this, bytes_to_write, &is_q_full))
        {
            PLAYER_LOG_FATAL(("Decoder Demux Input Write failed"));
        }
    }

    /* check buffer overflow state only in live viewing. not in Ad substitution. */
    if (p_this->m_is_ad_file_source == false)
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleDeviceBufferOverflow (p_this))
        {
            PLAYER_LOG_ERROR(("Swtsp_HandleDeviceBufferOverflow Failed"));
        }
    }

    /* @@@@@ For proc until PTS, ensure all the data before process until PTS is injected into chunkinput before start the Ad injection.
     * m_demxin_bytes_waiting_consumption value giving only the injected data into chunkinput. If is chunk Q full, we will  not
     * inject the data and wait for free Q. By the time if we start to read and restamp the Ad data, the get read pointer API will give
     * the pointer including not injected live data and restamping will happens for not injected live data.
     * So need to wait until all the live data injected and then notify the proc until satisfied callback.
     *
     * @@@@@ For process from PTS, this logic is not applicable as we are not doing any processing(PID and PTS restamp).
     *  before waiting for completion for Ad data, we can notify the process from satisfied and start to inject the live data.
     */
    if ((TRUE == proc_until_satisfied) || (TRUE == p_this->m_pend_procuntil_satisfied_notif))
    {
        if (TRUE == proc_until_satisfied)
        {
            Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_NO_CONDITION_SET);
            p_this->m_trigger_type = E_SWTSP_TRIGGER_TYPE_INVALID;
            p_this->m_vid_satisfied = FALSE;
            p_this->m_aud_satisfied = FALSE;
        }

        if (is_valid_pts_range == TRUE)
        {
            if (TRUE == is_q_full)
            {
                p_this->m_pend_procuntil_satisfied_notif = TRUE;
            }
            else
            {
                p_this->m_pend_procuntil_satisfied_notif = FALSE;

                /* Notify PROCESSUNTIL_SATISFIED to registered listener */
                response.type         = E_SWTSP_NOTIFY_TYPE_PROCESSUNTIL_SATISFIED;
                response.status       = DAI_PLAYER_STATUS_OK;
                response.trigger_type = p_this->m_trigger_type;
                Swtsp_SendNotificationToListener(p_this, &response);
            }
        }
        else
        {
            /* Notify PROCESSUNTIL_SATISFIED to registered listener */
            response.type         = E_SWTSP_NOTIFY_TYPE_PROCESSUNTIL_SATISFIED;
            response.status       = DAI_PLAYER_STATUS_FAILURE;
            response.trigger_type = p_this->m_trigger_type;
            Swtsp_SendNotificationToListener(p_this, &response);

            p_this->m_trigger_type = E_SWTSP_TRIGGER_TYPE_INVALID;
        }
     }

    if (TRUE == proc_from_satisfied)
    {
        if (is_valid_pts_range == TRUE)
        {
            Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);

            /* Notify PROCESSFROM_SATISFIED to registered listener */
            response.type         = E_SWTSP_NOTIFY_TYPE_PROCESSFROM_SATISFIED;
            response.status       = DAI_PLAYER_STATUS_OK;
            response.trigger_type = p_this->m_trigger_type;
            Swtsp_SendNotificationToListener(p_this, &response);

            p_this->m_trigger_type = E_SWTSP_TRIGGER_TYPE_INVALID;
            p_this->m_vid_satisfied = FALSE;
            p_this->m_aud_satisfied = FALSE;
#if defined(DUMP_AD_SPOT_TO_FILE)
            f_procfrm_satisfied_to_close_file = TRUE;
#endif
        }
        else
        {
            /* Notify PROCESSFROM_SATISFIED to registered listener */
            response.type         = E_SWTSP_NOTIFY_TYPE_PROCESSFROM_SATISFIED;
            response.status       = DAI_PLAYER_STATUS_FAILURE;
            response.trigger_type = p_this->m_trigger_type;
            Swtsp_SendNotificationToListener(p_this, &response);

            p_this->m_trigger_type = E_SWTSP_TRIGGER_TYPE_INVALID;
        }
    }

    Swtsp_CheckIfProcessUntilEofSatisfied (p_this);

#if defined(DUMP_AD_SPOT_TO_FILE)
    if ((f_p_file_handle) && (TRUE == f_procfrm_satisfied_to_close_file))
    {
        ++ f_file_close_counter;
    }
    /* close file after received the 2sec worth of data from ad to live transition */
    if ((f_p_file_handle) && (f_file_close_counter > 40))
    {
        (void) fclose(f_p_file_handle);
        f_p_file_handle = NULL;
        f_file_close_counter = 0;
        f_procfrm_satisfied_to_close_file = FALSE;
    }
#endif /* defined(DUMP_AD_SPOT_TO_FILE) */
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleInitialBuffering (SWTSP_INJECTION *p_this, uint32_t bytes_to_write)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
    bool              pcr_satisfied = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleInitialBuffering");

    /* PCR unavailable service. Do fixed buffering. */
    if (0 == p_this->m_pcr_pid)
    {
        p_this->m_pcr_unavail_buffer_time += p_this->m_poll_timeout;

        if (p_this->m_pcr_unavail_buffer_time >= SWTSP_PCR_BASED_INITIAL_BUFFERING_MS)
        {
            PLAYER_LOG_MIL(("IniBuf. PCR Unavail. Fixed buffering Reached"));
            pcr_satisfied = TRUE;
        }
    }
    else
    {
        status = Swtsp_DoSearchPCRInDmxInBuffer (p_this,
                                                 &p_this->m_bufmgr,
                                                 bytes_to_write,
                                                 &pcr_satisfied);
        PLAYER_ASSERT(status == DAI_PLAYER_STATUS_OK);
    }

    if (TRUE == pcr_satisfied)
    {
        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_audio_decoder_handle)
        {
            /* start AUDIO_DECODER */
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                     E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                     p_this->m_audio_decoder_handle,
                                                                     FALSE))
            {
                PLAYER_LOG_ERROR(("AUDIO_DECODER Start failed"));
                status = DAI_PLAYER_STATUS_FAILURE;
            }
            else
            {
                PLAYER_LOG_MIL(("Aud Decode Started."));
            }
        }

        if (DAI_DEVICE_HANDLE_INVALID != p_this->m_video_decoder_handle)
        {
            /* start VIDEO_DECODER */
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                     E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                     p_this->m_video_decoder_handle,
                                                                     FALSE))
            {
                PLAYER_LOG_ERROR(("VIDEO_DECODER Start failed"));
                status = DAI_PLAYER_STATUS_FAILURE;
            }
            else
            {
                PLAYER_LOG_MIL(("Vid Decode Started."));
            }
        }

        Swtsp_ResetInitialBufferingParams (p_this);
        Swtsp_SetState (p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_HandleRequestLookingRAI (SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    uint32_t          bytes_to_parse = 0u;
    bool              rai_found = FALSE;
    bool              is_q_full = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleRequestLookingRAI");

    if (DAI_PLAYER_STATUS_OK != Swtsp_HandleReadDataFromDemuxOutput (p_this))
    {
        PLAYER_LOG_ERROR(("Tuner Dmxout Read failed"));
    }

    bytes_to_parse = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr);
    bytes_to_parse -= p_this->m_demxin_bytes_waiting_consumption;

    if (bytes_to_parse > 0)
    {
        /* parse the DECODER DEMUX INPUT buffer looking for RAI packets */
        status = Swtsp_DoSearchRAIPacketInDmxInBuffer (p_this,
                                                       &p_this->m_bufmgr,
                                                       bytes_to_parse,
                                                       &rai_found);
        PLAYER_ASSERT(status == DAI_PLAYER_STATUS_OK);

        /* start to inject data from RAI packet */
        if (DAI_PLAYER_STATUS_OK != Swtsp_HandleWriteDataToDemuxInput (p_this, bytes_to_parse, &is_q_full))
        {
            PLAYER_LOG_FATAL(("Decoder Demux Input Write failed"));
        }

        p_this->m_rai_looking_time += p_this->m_poll_timeout;

        if (p_this->m_rai_looking_time >= SWTSP_MAX_RAI_LOOKING_TIME_MS)
        {
            PLAYER_LOG_MIL(("RAI not found for %d ms time. do fixed bufering", p_this->m_rai_looking_time));

            p_this->m_do_fixed_buffering = TRUE;
            p_this->m_rai_looking_time   = 0;
            rai_found = TRUE;
        }

        if (TRUE == rai_found)
        {
            /* Some junk audio content went to esfilter before finding first video RAI packet.
             * So to flush the ES filter data, done the audio ES filter restart here.
             */
            if (DAI_PLAYER_STATUS_OK != Swtsp_ReStartESFilter (p_this))
            {
                PLAYER_LOG_ERROR (("Swtsp_ReStartESFilter failed"));
            }

            if (FALSE == p_this->m_do_fixed_buffering)
            {
                p_this->m_initial_buffer_pts +=
                        (f_config.initial_buffering_ms * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS);
            }
            else
            {
                p_this->m_initial_buffer_pts = 0;
            }

            PLAYER_LOG_MIL(("IniBuf. Req PCR to start [%u %u]",
                            IRIS_IMPL_UTIL_PTS_HIGH(&p_this->m_initial_buffer_pts),
                            IRIS_IMPL_UTIL_PTS_LOW(&p_this->m_initial_buffer_pts)));

            p_this->m_rai_looking_time = 0;
            Swtsp_SetState (p_this, SWTSP_INJECTION_STATE_INITIAL_BUFFERING);
        }
    }
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_DoSearchTriggerPtsInDmxInBuffer (SWTSP_INJECTION *p_this,
                                                                  IRIS_IMPL_CIRCULAR_BUFFER *p_bufmgr,
                                                                  uint32_t bytes_to_parse,
                                                                  uint32_t *p_parse_offset,
                                                                  bool *p_search_pts_found,
                                                                  bool *p_is_valid_pts_range)
{
/*!<
  \Description: @@@@@ Process Until PTS Detection @@@@@.
                * Look the TS packet sync byte, PUSI field, pid, adaptation field in all the TS packets.
                * Based on PUSI and adaptation field, look for PES start, PTS DTS indicator and get the PTS value.
                * As it is TS, we are receiving both audio and video packets. We need to parse until both audio and video PTS satisfied.
                * At first, any one of audio or video PTS is satified, need to invalidate the all the TS packets PID for satisfied one and wait for
                * next one satisfied and keep on injecting the data into demux input. If another one also satisfied, need to invalidate the
                * both audio and video TS packets for the remaining bytes of the already read buffer and inject to chunk input. then notify the process
                * until satisfied to upper layer.

                @@@@@ Process From PTS Detecttion @@@@@.
                * Until any one of audio or video PTS is satified, no need to inject the data into chunk input. If any one of the PTS is satisfied,
                * Need to invalidate the TS packet PIS for not satisfied one and start to inject the data to chunk input. If both PTS satisfied,
                * stop the parsing and invalidating the PID and inject the data to chunkinput. then notify the process from satisfied to upper layer.
  \Parameters:
  \*---------------------------------------------------------------------------*/
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
    DAI_SYSTEM_STATUS call_status = DAI_SYSTEM_STATUS_NOT_OK;
    unsigned char     *current_packet = NULL;
    int               loop = 0;
    uint8_t           *p_where;
    uint8_t           *p_where_aux;
    uint32_t          amount;
    uint32_t          amount_aux;
    bool              parse_pes_header;
    unsigned int      is_pusi_set = 0;
    unsigned char     adapt = 0;
    int               ts_header_size = 0;
    unsigned int      pts_dts_indicator = 0;
    unsigned char     timestamp[SWTSP_TIME_STAMP_SIZE];
    dai_uint64_t      current_pkt_pts = 0;
    unsigned int      pid;
    bool              is_invalidate_all_pid = FALSE;
    dai_uint64_t      trigger_pts;
    int               is_rai_packet = -1;
    uint32_t          aud_pes_duration;

    PLAYER_DECLARE_FUNCTION("Swtsp_DoSearchTriggerPtsInDmxInBuffer");

    /* Get the Read Pointers of buffer to write */
    call_status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers (&p_this->m_bufmgr,
                                              bytes_to_parse,
                                              p_this->m_demxin_bytes_waiting_consumption,
                                              &p_where, &amount,
                                              &p_where_aux, &amount_aux);
    PLAYER_XERR_AB(call_status == DAIUTIL_STATUS_OK);

    SWTSP_WATCHDOG_START(E_SWTSP_OP_TYPE_PTS_SEARCH);

    for (loop = 0; loop < (amount + amount_aux); loop += SWTSP_TS_PACKET_SIZE)
    {
        if (loop < amount)
        {
            current_packet = (unsigned char *) p_where + loop;
        }
        else if (amount_aux > 0)
        {
            current_packet = (unsigned char *) p_where_aux + (loop - amount);
        }
        else
        {
            current_packet = NULL;
            PLAYER_LOG_ERROR (("TS Packets range is exceed. len %u, offset %u", (amount + amount_aux), loop));
        }

        if ((current_packet != NULL) && (current_packet[0] == SWTSP_TS_SYNC_BYTE))
        {
            pid = ((current_packet[1] & SWTSP_TS_PID_MASK) << 8) | current_packet[2];

            /* allow PTS parsing only for audio and video packets. */
            if ((p_this->m_aud_comp.pid == pid) || (p_this->m_vid_comp.pid == pid))
            {
                /* for process until PTS, once audio and video PTS are satisfied,
                  * then need to invalidate the all remaining TS packets PIDs in buffer.
                  */
                if (FALSE == is_invalidate_all_pid)
                {
                    is_pusi_set = (current_packet[1] & SWTSP_TS_PUSI_MASK) >> 6;
                    if (1 == is_pusi_set)
                    {
                        parse_pes_header = TRUE;
                        /* If anyone of the component (audio or video) PTS is satisfied,
                          * and after that if we get the TS packet of satisfied componenet then no need to parse the PES header.
                          */
                        if ((p_this->m_vid_satisfied == TRUE) && (p_this->m_vid_comp.pid == pid))
                        {
                            parse_pes_header = FALSE;
                        }
                        else if ((p_this->m_aud_satisfied == TRUE) && (p_this->m_aud_comp.pid == pid))
                        {
                            parse_pes_header = FALSE;
                        }

                        if (TRUE == parse_pes_header)
                        {
                            /* check PTS and DTS */
                            adapt = (current_packet[3] >> 4) & SWTSP_TS_ADAPDATION_FIELD_MASK;
                            if (adapt == 0) {
                                ts_header_size = SWTSP_TS_PACKET_SIZE; /* the packet is invalid ?*/
                            } else if (adapt == 1) {
                                ts_header_size = SWTSP_TS_HEADER_SIZE; /* only payload jump the header */
                            } else if (adapt == 2) {
                                ts_header_size = SWTSP_TS_PACKET_SIZE; /* only adaptation field */
                            } else if (adapt == 3) {
                                ts_header_size = SWTSP_TS_HEADER_SIZE + current_packet[4] + 1; /* jump the adaptation field */
                                is_rai_packet = (current_packet[5] & SWTSP_TS_RAI_MASK) >> 6;
                            } else {
                                ts_header_size = SWTSP_TS_PACKET_SIZE; /* not managed */
                            }

                            if ((current_packet[ts_header_size] == 0x00) && (current_packet[ts_header_size + 1] == 0x00) && (current_packet[ts_header_size + 2] == 0x01))
                            {
                                /* Some scrambled AV services has clear audio and scrambled video.
                                 * So considering video pes count for valid parseable PES.
                                 */
                                if (pid == p_this->m_vid_comp.pid)
                                {
                                    ++ p_this->m_parseable_pes_count;
                                }

                                /* packet start code prefix correct */
                                pts_dts_indicator = (current_packet[ts_header_size + 7] & SWTSP_PES_PTS_DTS_INDICATOR_MASK) >> 6;

                                /* PTS present */
                                if ((pts_dts_indicator & 0x02) == 0x02)
                                {
                                    memcpy (timestamp, current_packet + ts_header_size + 9, SWTSP_TIME_STAMP_SIZE);
                                    current_pkt_pts = Swtsp_ParseTimestamp (timestamp);

                                    trigger_pts = p_this->m_trigger_pts;
                                    /* for process until PTS */
                                    if (p_this->m_state == SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET)
                                    {
                                        if (p_this->m_aud_comp.pid == pid)
                                        {
                                            if (p_this->m_main_audio_prev_pts != IRIS_IMPL_UTIL_PTS_INVALID)
                                            {
                                                aud_pes_duration = IRIS_IMPL_UTIL_PTS_SUB(current_pkt_pts,
                                                                        p_this->m_main_audio_prev_pts);
                                                if (aud_pes_duration > p_this->m_proc_until_audio_pts_diff)
                                                {
                                                    if (aud_pes_duration > SWTSP_PROC_UNTIL_AUD_PTS_DIFF_MAX)
                                                    {
                                                        PLAYER_LOG_WARN(("AudioPesDuration %u too big !!!",
                                                                         aud_pes_duration));
                                                        aud_pes_duration = SWTSP_PROC_UNTIL_AUD_PTS_DIFF_MAX;
                                                    }
                                                    p_this->m_proc_until_aud_trigger_pts =
                                                                    IRIS_IMPL_UTIL_PTS_SUB(
                                                                            p_this->m_trigger_pts,
                                                                            aud_pes_duration);
                                                    PLAYER_LOG_WARN(("AudioPesDuration %u > ProcUntilPtsDiff %u, "
                                                                     "Updated ProcUntilAudioPTS (%u,%u)",
                                                                     aud_pes_duration,
                                                                     p_this->m_proc_until_audio_pts_diff,
                                                                     IRIS_IMPL_UTIL_PTS_HIGH(&p_this->m_proc_until_aud_trigger_pts),
                                                                     IRIS_IMPL_UTIL_PTS_LOW(&p_this->m_proc_until_aud_trigger_pts)));

                                                    p_this->m_proc_until_audio_pts_diff = aud_pes_duration;
                                                }
                                            }
                                            trigger_pts = p_this->m_proc_until_aud_trigger_pts;

                                            p_this->m_main_audio_prev_pts = current_pkt_pts;
                                        }
                                    }

                                    if (IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(current_pkt_pts, trigger_pts))
                                    {
                                        if (pid == p_this->m_vid_comp.pid)
                                        {
                                            if (*p_parse_offset == 0)
                                            {
                                                *p_parse_offset = loop;
                                            }
                                            p_this->m_vid_satisfied = TRUE;
                                            PLAYER_LOG_MIL(("Vid Satisfied Pts[%u %u]. is_rai_packet %d, parse_offset %d",
                                                            IRIS_IMPL_UTIL_PTS_HIGH(&current_pkt_pts), IRIS_IMPL_UTIL_PTS_LOW(&current_pkt_pts),
                                                            is_rai_packet, loop));
                                        }
                                        else if (pid == p_this->m_aud_comp.pid)
                                        {
                                            if (*p_parse_offset == 0)
                                            {
                                                *p_parse_offset = loop;
                                            }
                                            p_this->m_aud_satisfied = TRUE;
                                            PLAYER_LOG_MIL(("Aud Satisfied Pts[%u %u]. is_rai_packet %d, parse_offset %d",
                                                            IRIS_IMPL_UTIL_PTS_HIGH(&current_pkt_pts), IRIS_IMPL_UTIL_PTS_LOW(&current_pkt_pts),
                                                            is_rai_packet, loop));
                                        }

                                        if ((TRUE == p_this->m_aud_satisfied) && (TRUE == p_this->m_vid_satisfied))
                                        {
                                            /* for process until PTS */
                                            if (p_this->m_state == SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET)
                                            {
                                                *p_parse_offset = loop;
                                                is_invalidate_all_pid = TRUE;
                                            }

                                            *p_search_pts_found = TRUE;
                                            PLAYER_LOG_MIL (("Both Aud & Vid Satisfied. parse_offset %d", loop));
                                        }

                                        if (Swtsp_IsNearPTSValid(current_pkt_pts, trigger_pts, p_this->m_state) == TRUE)
                                        {
                                            *p_is_valid_pts_range = TRUE;
                                            PLAYER_LOG_INFO(("-DAI_SPLICE- Valid PTS is found and returns is_valid_pts_range %d",*p_is_valid_pts_range));
                                        }
                                        else
                                        {
                                            *p_is_valid_pts_range = FALSE;
                                            PLAYER_LOG_ERROR(("-DAI_SPLICE- Valid PTS is not found and returns is_valid_pts_range %d",*p_is_valid_pts_range));
                                            break;
                                        }
                                    }
                                }
                                else
                                {
                                    PLAYER_LOG_WARN (("PTS not present in PES"));
                                }
                            }
                            else
                            {
                                PLAYER_LOG_INFO (("PES start code prefix is not found"));
                            }
                        }
                    }

                    /* for process until PTS */
                    if (p_this->m_state == SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET)
                    {
                        if ((p_this->m_vid_satisfied == TRUE) && (p_this->m_vid_comp.pid == pid))
                        {
                            current_packet[1] = current_packet[1] | 0x1F;
                            current_packet[2] = 0xFF;
                        }
                        else if ((p_this->m_aud_satisfied == TRUE) && (p_this->m_aud_comp.pid == pid))
                        {
                            current_packet[1] = current_packet[1] | 0x1F;
                            current_packet[2] = 0xFF;
                        }
                    }
                    /* for process from PTS */
                    else if (p_this->m_state == SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET)
                    {
                        if (TRUE == (*p_search_pts_found))
                        {
                            break;
                        }
                        else
                        {
                            if ((FALSE == p_this->m_aud_satisfied) && (FALSE == p_this->m_vid_satisfied))
                            {
                                current_packet[1] = current_packet[1] | 0x1F;
                                current_packet[2] = 0xFF;
                            }
                            else if (((p_this->m_vid_satisfied == TRUE)) && (p_this->m_aud_comp.pid == pid))
                            {
                                current_packet[1] = current_packet[1] | 0x1F;
                                current_packet[2] = 0xFF;
                            }
                            else if (((p_this->m_aud_satisfied == TRUE)) && (p_this->m_vid_comp.pid == pid))
                            {
                                current_packet[1] = current_packet[1] | 0x1F;
                                current_packet[2] = 0xFF;
                            }
                        }
                    }
                }
                else
                {
                    current_packet[1] = current_packet[1] | 0x1F;
                    current_packet[2] = 0xFF;
                }
            }
        }
        else
        {
            PLAYER_LOG_ERROR (("Sync byte not found. NOT a TS Packet, current_packet = %u", current_packet));
        }
    }

    SWTSP_WATCHDOG_END();

PLAYER_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_DoSearchRAIPacketInDmxInBuffer (SWTSP_INJECTION *p_this,
                                                             IRIS_IMPL_CIRCULAR_BUFFER *p_bufmgr,
                                                             uint32_t bytes_to_parse,
                                                             bool *p_rai_found)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    DAI_SYSTEM_STATUS call_status = DAI_SYSTEM_STATUS_NOT_OK;
    unsigned char     *current_packet = NULL;
    int               loop = 0;
    uint8_t           *p_where = NULL;
    uint8_t           *p_where_aux = NULL;
    uint32_t          amount = 0;
    uint32_t          amount_aux = 0;
    unsigned int      is_pusi_set = 0;
    unsigned char     adapt = 0;
    int               ts_header_size = 0;
    unsigned int      pts_dts_indicator = 0;
    unsigned char     timestamp[SWTSP_TIME_STAMP_SIZE];
    dai_uint64_t      current_pkt_pts = 0;
    unsigned int      pid = 0;
    int               is_rai_packet = -1;

    PLAYER_DECLARE_FUNCTION("Swtsp_DoSearchRAIPacketInDmxInBuffer");

    /* Get the Read Pointers of buffer to write */
    call_status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers (&p_this->m_bufmgr,
                                              bytes_to_parse,
                                              p_this->m_demxin_bytes_waiting_consumption,
                                              &p_where, &amount,
                                              &p_where_aux, &amount_aux);
    PLAYER_XERR_AB(call_status == DAIUTIL_STATUS_OK);

    status = DAI_PLAYER_STATUS_OK;
    for (loop = 0; loop < (amount + amount_aux); loop += SWTSP_TS_PACKET_SIZE)
    {
        if (loop < amount)
        {
            current_packet = (unsigned char *) p_where + loop;
        }
        else if (amount_aux > 0)
        {
            current_packet = (unsigned char *) p_where_aux + (loop - amount);
        }
        else
        {
            current_packet = NULL;
            status = DAI_PLAYER_STATUS_FAILURE;
            PLAYER_LOG_ERROR (("TS Packets range is exceed. len %u, offset %u", (amount + amount_aux), loop));
        }

        if ((current_packet != NULL) && (current_packet[0] == SWTSP_TS_SYNC_BYTE))
        {
            pid = ((current_packet[1] & SWTSP_TS_PID_MASK) << 8) | current_packet[2];

            is_pusi_set = (current_packet[1] & SWTSP_TS_PUSI_MASK) >> 6;
            if ((1 == is_pusi_set) && (pid == p_this->m_vid_comp.pid))
            {
                adapt = (current_packet[3] >> 4) & SWTSP_TS_ADAPDATION_FIELD_MASK;
                if (3 == adapt)
                {
                    ts_header_size = SWTSP_TS_HEADER_SIZE + current_packet[4] + 1; /* jump the adaptation field */
                    is_rai_packet = (current_packet[5] & SWTSP_TS_RAI_MASK) >> 6;
                }
            }

            /* RAI found. Break the parsing loop */
            if (1 == is_rai_packet)
            {
                if ((current_packet[ts_header_size] == 0x00) &&
                    (current_packet[ts_header_size + 1] == 0x00) &&
                    (current_packet[ts_header_size + 2] == 0x01))
                {
                    /* packet start code prefix correct */
                    pts_dts_indicator = (current_packet[ts_header_size + 7] & SWTSP_PES_PTS_DTS_INDICATOR_MASK) >> 6;

                    /* PTS present */
                    if ((pts_dts_indicator & 0x02) == 0x02)
                    {
                        memcpy (timestamp, current_packet + ts_header_size + 9, SWTSP_TIME_STAMP_SIZE);
                        current_pkt_pts              = Swtsp_ParseTimestamp (timestamp);
                        p_this->m_initial_buffer_pts = current_pkt_pts;

                        *p_rai_found = TRUE;
                        break;
                    }
                    else
                    {
                        is_rai_packet     = 0;
                        PLAYER_LOG_WARN (("PTS not present. look again"));
                    }
                }
                else
                {
                    PLAYER_LOG_MIL (("Scrambled PEShdr"));
                    p_this->m_do_fixed_buffering = TRUE;

                    *p_rai_found          = TRUE;
                    break;
                }
            }

            if (pid == p_this->m_aud_comp.pid)
            {
                current_packet[1] = current_packet[1] | 0x1F;
                current_packet[2] = 0xFF;
            }

            if (pid == p_this->m_vid_comp.pid)
            {
                current_packet[1] = current_packet[1] | 0x1F;
                current_packet[2] = 0xFF;
            }
        }
    }

PLAYER_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_DoSearchPCRInDmxInBuffer (SWTSP_INJECTION *p_this,
                                                         IRIS_IMPL_CIRCULAR_BUFFER *p_bufmgr,
                                                         uint32_t bytes_to_parse,
                                                         bool *p_search_pcr_found)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    DAI_SYSTEM_STATUS call_status = DAI_SYSTEM_STATUS_NOT_OK;
    unsigned char     *current_packet = NULL;
    int               loop = 0;
    uint8_t           *p_where = NULL;
    uint8_t           *p_where_aux = NULL;
    uint32_t          amount = 0;
    uint32_t          amount_aux = 0;
    unsigned char     adapt = 0;
    unsigned int      pid = 0;
    dai_uint64_t      pcr_base = 0;

    PLAYER_DECLARE_FUNCTION("Swtsp_DoSearchPCRInDmxInBuffer");

    /* Get the Read Pointers of buffer to write */
    call_status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers (&p_this->m_bufmgr,
                                              bytes_to_parse,
                                              p_this->m_demxin_bytes_waiting_consumption,
                                              &p_where, &amount,
                                              &p_where_aux, &amount_aux);
    PLAYER_XERR_AB(call_status == DAIUTIL_STATUS_OK);

    status = DAI_PLAYER_STATUS_OK;
    for (loop = 0; loop < (amount + amount_aux); loop += SWTSP_TS_PACKET_SIZE)
    {
        if (loop < amount)
        {
            current_packet = (unsigned char *) p_where + loop;
        }
        else if (amount_aux > 0)
        {
            current_packet = (unsigned char *) p_where_aux + (loop - amount);
        }
        else
        {
            current_packet = NULL;
            status = DAI_PLAYER_STATUS_FAILURE;
            PLAYER_LOG_ERROR (("TS Packets range is exceed. len %u, offset %u", (amount + amount_aux), loop));
        }

        if ((current_packet != NULL) && (current_packet[0] == SWTSP_TS_SYNC_BYTE))
        {
            pid = ((current_packet[1] & SWTSP_TS_PID_MASK) << 8) | current_packet[2];

            if (p_this->m_pcr_pid == pid)
            {
                adapt = (current_packet[3] >> 4) & SWTSP_TS_ADAPDATION_FIELD_MASK;

                if ((SWTSP_TS_ADAPDATION_FIELD_ONLY == adapt) || (SWTSP_TS_ADAPDATION_FIELD_PAYLOAD == adapt))
                {
                    if ((current_packet[4] > 0) && (current_packet[4] < SWTSP_TS_ADAPDATION_FIELD_MAX_LEN))
                    {
                        if (current_packet[5] & SWTSP_TS_PCR_FLAG_MASK)
                        {
                            pcr_base = 0;
                            pcr_base = ((dai_uint64_t)current_packet[6]) << 25;
                            pcr_base |= ((dai_uint64_t)current_packet[7]) << 17;
                            pcr_base |= ((dai_uint64_t)current_packet[8]) << 9;
                            pcr_base |= ((dai_uint64_t)current_packet[9]) << 1;
                            pcr_base |= ((current_packet[10] & 0x80) > 0);

                            if ((0 == p_this->m_initial_buffer_pts) && (TRUE == p_this->m_do_fixed_buffering))
                            {
                                p_this->m_initial_buffer_pts = \
                                        IRIS_IMPL_UTIL_PTS_ADD(pcr_base,
                                        (SWTSP_PCR_BASED_INITIAL_BUFFERING_MS * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));

                                PLAYER_LOG_MIL(("IniBuf. FixedBuf. First PCR [%u %u] detected. Req PCR to start [%u %u]",
                                                IRIS_IMPL_UTIL_PTS_HIGH(&pcr_base),
                                                IRIS_IMPL_UTIL_PTS_LOW(&pcr_base),
                                                IRIS_IMPL_UTIL_PTS_HIGH(&p_this->m_initial_buffer_pts),
                                                IRIS_IMPL_UTIL_PTS_LOW(&p_this->m_initial_buffer_pts)));
                            }

                            if (IRIS_IMPL_UTIL_PTS_IsNearPtsGreater(pcr_base, p_this->m_initial_buffer_pts))
                            {
                                PLAYER_LOG_MIL(("IniBuf. PCR Reached [%u %u]",
                                                IRIS_IMPL_UTIL_PTS_HIGH(&pcr_base), IRIS_IMPL_UTIL_PTS_LOW(&pcr_base)));
                                *p_search_pcr_found = TRUE;
                                break;
                            }

                            /* Calculate initial buffering needed time - m_initial_buffer_pts is video RAI packet PTS.
                             * when first PCR is received, take the delta between PCR and m_initial_buffer_pts,
                             * we need to do buffering until delta in ms reached
                             */
                            if (0 == p_this->m_initial_buffering_needed_ms)
                            {
                                p_this->m_initial_buffering_needed_ms = (IRIS_IMPL_UTIL_PTS_SUB (p_this->m_initial_buffer_pts, pcr_base) / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS);
                            }

                            if (p_this->m_prev_pcr_base != 0)
                            {
                                /* checking PCR is always in incremental order. in any cases if PCR went below the current value,
                                 * recalculate the m_initial_buffer_pts again based on new PCR and also considering the already buffered time.
                                 */
                                if (!IRIS_IMPL_UTIL_PTS_IsNearPtsGreater (pcr_base, p_this->m_prev_pcr_base))
                                {
                                    PLAYER_LOG_WARN(("PCR went to behind current PCR. Diff[-%u ms]", (IRIS_IMPL_UTIL_PTS_SUB (p_this->m_prev_pcr_base, pcr_base)/IRIS_IMPL_UTIL_PTS_TICKS_PER_MS)));
                                    p_this->m_initial_buffer_pts = IRIS_IMPL_UTIL_PTS_ADD (pcr_base,\
                                                                                         ((p_this->m_initial_buffering_needed_ms - p_this->m_current_buffering_level_ms) * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));
                                    p_this->m_prev_pcr_base      = pcr_base;
                                }

                                /* calculate the so for buffered time */
                                p_this->m_current_buffering_level_ms += (IRIS_IMPL_UTIL_PTS_SUB (pcr_base, p_this->m_prev_pcr_base) / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS);
                            }
                            p_this->m_prev_pcr_base = pcr_base;
                        }
                    }
                }
            }
        }
    }

PLAYER_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_DoParsePCR (SWTSP_INJECTION *p_this,
                                           uint32_t bytes_to_parse)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_FAILURE;
    DAI_SYSTEM_STATUS call_status = DAI_SYSTEM_STATUS_NOT_OK;
    unsigned char     *current_packet = NULL;
    int               loop = 0;
    uint8_t           *p_where = NULL;
    uint8_t           *p_where_aux = NULL;
    uint32_t          amount = 0;
    uint32_t          amount_aux = 0;
    unsigned char     adapt = 0;
    unsigned int      pid = 0;
    dai_uint64_t      parsed_pcr = IRIS_IMPL_UTIL_PTS_INVALID;

    PLAYER_DECLARE_FUNCTION("Swtsp_DoParsePCR");

    /* Get the Read Pointers of buffer to write */
    call_status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&p_this->m_bufmgr,
                                              bytes_to_parse,
                                              p_this->m_demxin_bytes_waiting_consumption,
                                              &p_where, &amount,
                                              &p_where_aux, &amount_aux);

    if (call_status == DAIUTIL_STATUS_OK)
    {
        for (loop = 0; loop < (amount + amount_aux); loop += SWTSP_TS_PACKET_SIZE)
        {
            if (loop < amount)
            {
                current_packet = (unsigned char *) p_where + loop;
            }
            else if (amount_aux > 0)
            {
                current_packet = (unsigned char *) p_where_aux + (loop - amount);
            }
            else
            {
                current_packet = NULL;
                PLAYER_LOG_ERROR (("TS Packets range is exceed. len %u, offset %u", (amount + amount_aux), loop));
            }

            if ((current_packet != NULL) && (current_packet[0] == SWTSP_TS_SYNC_BYTE))
            {
                pid = ((current_packet[1] & SWTSP_TS_PID_MASK) << 8) | current_packet[2];

                if (p_this->m_pcr_pid == pid)
                {
                    adapt = (current_packet[3] >> 4) & SWTSP_TS_ADAPDATION_FIELD_MASK;

                    if ((SWTSP_TS_ADAPDATION_FIELD_ONLY == adapt) || (SWTSP_TS_ADAPDATION_FIELD_PAYLOAD == adapt))
                    {
                        if ((current_packet[4] > 0) && (current_packet[4] < SWTSP_TS_ADAPDATION_FIELD_MAX_LEN))
                        {
                            if (current_packet[5] & SWTSP_TS_PCR_FLAG_MASK)
                            {
                                parsed_pcr = ((dai_uint64_t)current_packet[6]) << 25;
                                parsed_pcr |= ((dai_uint64_t)current_packet[7]) << 17;
                                parsed_pcr |= ((dai_uint64_t)current_packet[8]) << 9;
                                parsed_pcr |= ((dai_uint64_t)current_packet[9]) << 1;
                                parsed_pcr |= ((current_packet[10] & 0x80) > 0);

                                p_this->m_last_pcr_64 = parsed_pcr;
                                p_this->m_last_pcr_recv_time_ms = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();

                                status = DAI_PLAYER_STATUS_OK;
                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        PLAYER_LOG_ERROR (("IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers failed. Stat %u", call_status));
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_PrintPcrStcPTS(SWTSP_INJECTION *p_this, IRIS_IMPL_PTS_t curr_stc_64,
                                 IRIS_IMPL_PTS_t curr_pcr_64, int pcr_stc_drift_ms)
{
    uint32_t curr_time_ms = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();

    if ((curr_time_ms - p_this->m_stcdrift_lastlogtime_ms) >
                                            SWTSP_DRIFT_LOGGING_INTERVAL_MS)
    {
        DAI_DEVICE_HANDLE   video_decoder_fd = DAI_DEVICE_HANDLE_INVALID;
        IRIS_MPL_PTS_t      mpl_pts = {0};
        IRIS_IMPL_PTS_t            curr_pts_64 = IRIS_IMPL_UTIL_PTS_INVALID;

        if (IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle(
                                                    p_this->m_session_handle,
                                                    &video_decoder_fd)))
        {
            if (IRIS_SYSTEM_STATUS_IS_OK(IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts(
                                                    p_this->m_session_handle,
                                                    video_decoder_fd,
                                                    &mpl_pts)))
            {
                curr_pts_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(mpl_pts.high, mpl_pts.low);
            }
            else
            {
                IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetVideoDecoderPts() FAILED !!"));
            }
        }
        else
        {
            IRIS_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetVideoDecoderHandle() FAILED !!"));
        }

        p_this->m_stcdrift_lastlogtime_ms = curr_time_ms;

        IRIS_LOG_MIL(("PcrStcDrift %d ms, PCR %llu (%llu ms), STC %llu (%llu ms), "
                        "PTS %llu (%llu ms)",
                        pcr_stc_drift_ms,
                        curr_pcr_64, curr_pcr_64 / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS,
                        curr_stc_64, curr_stc_64 / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS,
                        curr_pts_64, curr_pts_64 / IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));
    }
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_CalculatePCRSTCDrift (SWTSP_INJECTION *p_this,
                                                bool is_video_baseline)
{
    DAI_PLAYER_STATUS  status = DAI_PLAYER_STATUS_OK;
    DAI_SDK_MPL_STATUS mpl_stat = DAI_SDK_MPL_STATUS_FAILURE;
    dai_uint64_t       curr_pcr_64 = IRIS_IMPL_UTIL_PTS_INVALID;
    DAI_MPL_PTS_t      mpl_stc = {0};
    dai_uint64_t       mpl_stc_64;
    int                stc_drift = 0;
    uint32_t           time_since_last_pcr = 0;
    uint32_t           buffer_size = 0;
    uint32_t           aud_available_bytes = 0;
    uint32_t           bytes_to_parse = 0;
    bool               is_do_decoder_reset = FALSE;
#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
    char               calender_time[SWTSP_CLOCK_CALENDER_STR_LEN] = {0};
#endif

    PLAYER_DECLARE_FUNCTION("Swtsp_CalculatePCRSTCDrift");

    bytes_to_parse = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr);
    bytes_to_parse -= p_this->m_demxin_bytes_waiting_consumption;

    status = Swtsp_DoParsePCR (p_this, bytes_to_parse);

    if (DAI_PLAYER_STATUS_OK == status)
    {
        if (p_this->m_last_pcr_64 != IRIS_IMPL_UTIL_PTS_INVALID)
        {
            time_since_last_pcr = IRIS_IMPL_UTIL_GetMonotonicTimeInMs() -
                                            p_this->m_last_pcr_recv_time_ms;
            curr_pcr_64 = IRIS_IMPL_UTIL_PTS_ADD (p_this->m_last_pcr_64,
                                    (time_since_last_pcr * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));

            mpl_stat = IRIS_MPL_LIVE_DEVICE_GetSTCClock (p_this->m_session_handle, &mpl_stc);

            if (DAI_SDK_MPL_STATUS_OK == mpl_stat)
            {
                mpl_stc_64 = IRIS_IMPL_UTIL_PTS_FROM_U32(mpl_stc.high, mpl_stc.low);
                if (mpl_stc_64 != 0llu)
                {
                    if (IRIS_IMPL_UTIL_PTS_IsNearPtsGreaterOrEqual(curr_pcr_64, mpl_stc_64))
                    {
                        stc_drift = IRIS_IMPL_UTIL_PTS_SUB(curr_pcr_64, mpl_stc_64);
                        stc_drift /= IRIS_IMPL_UTIL_PTS_TICKS_PER_MS;
                    }
                    else
                    {
                        stc_drift = IRIS_IMPL_UTIL_PTS_SUB(mpl_stc_64, curr_pcr_64);
                        stc_drift /= IRIS_IMPL_UTIL_PTS_TICKS_PER_MS;
                        stc_drift = -stc_drift;
                    }
                }

                Swtsp_PrintPcrStcPTS(p_this, mpl_stc_64, curr_pcr_64, stc_drift);
            }
            else
            {
                status = DAI_PLAYER_STATUS_FAILURE;
                PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetSTCClock() failed with 0x%08X", mpl_stat));
            }
        }
    }

    if (DAI_PLAYER_STATUS_OK == status)
    {
        if (TRUE == is_video_baseline)
        {
            if (p_this->m_audio_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
            {
                mpl_stat = IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus (p_this->m_audio_decoder_handle,
                                                                  &buffer_size,
                                                                  &aud_available_bytes);
                if (DAI_SDK_MPL_STATUS_OK != mpl_stat)
                {
                    PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus() failed with 0x%08X", mpl_stat));
                    status = DAI_PLAYER_STATUS_FAILURE;
                }
            }

            PLAYER_LOG_INFO (("PcrStcDrift %d ms, CurrPCR (%u,%u), CurrSTC (%u,%u), AudBufLvl %u",
                            stc_drift,
                            IRIS_IMPL_UTIL_PTS_HIGH(&curr_pcr_64), IRIS_IMPL_UTIL_PTS_LOW(&curr_pcr_64),
                            mpl_stc.high, mpl_stc.low,
                            aud_available_bytes));

            /* STC is higher than stream PCR means clock is running faster. AV
             * sync action will leads data skip and buffer underflow. STC is lower
             * than stream PCR means clock is running slowly. AV sync action will
             * leads data buffering and buffer overflow.
             */
            if (((stc_drift < SWTSP_MIN_ACCETABLE_STC_DRIFT) &&
               (aud_available_bytes < SWTSP_LOW_BUFFER_LEVEL_THRESHOLD)) ||
               (stc_drift > SWTSP_MAX_ACCETABLE_STC_DRIFT))
            {
                p_this->m_stc_drift_out_of_range_count ++;

                if (p_this->m_stc_drift_out_of_range_count >= SWTSP_MAX_ACCETABLE_DRIFTED_COUNT)
                {
                    is_do_decoder_reset = TRUE;
                    p_this->m_stc_drift_out_of_range_count = 0;
                }
            }
            else
            {
                p_this->m_stc_drift_out_of_range_count = 0;
            }

            if (TRUE == is_do_decoder_reset)
            {
#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
                (void) SYSTEMTIME_GetClockCalenderStr(
                                SWTSP_CLOCK_CALENDER_STR_LEN, calender_time);
                PLAYER_LOG_ERROR (("PrevDrift %d ms, CurrDrift %d ms, AudBufLvl %u. Do Reset. Time[%s]",
                                                   p_this->m_prev_pcr_stc_drift,
                                                   stc_drift,
                                                   aud_available_bytes,
                                                   calender_time));
#else
                PLAYER_LOG_ERROR (("PrevDrift %d ms, CurrDrift %d ms, AudBufLvl %u. Do Reset",
                                                   p_this->m_prev_pcr_stc_drift,
                                                   stc_drift,
                                                   aud_available_bytes));
#endif

                if (DAI_PLAYER_STATUS_OK != Swtsp_DoDeviceReset (p_this, TRUE))
                {
                    PLAYER_LOG_ERROR(("Swtsp_DoDeviceReset Failed"));
                    status = DAI_PLAYER_STATUS_FAILURE;
                }

                Swtsp_ResetInitialBufferingParams (p_this);
                Swtsp_ResetPCRSTCDriftParams (p_this);
                Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_LOOKING_RAI);
            }
        }
        else
        {
            PLAYER_LOG_INFO (("PcrStcDrift %d ms, CurrPCR (%u,%u), CurrSTC (%u,%u)",
                        stc_drift,
                        IRIS_IMPL_UTIL_PTS_HIGH(&curr_pcr_64), IRIS_IMPL_UTIL_PTS_LOW(&curr_pcr_64),
                        mpl_stc.high, mpl_stc.low));

            if (stc_drift > SWTSP_MAX_ACCETABLE_STC_DRIFT)
            {
                p_this->m_is_live_drifted = TRUE;
            }
            else
            {
                p_this->m_is_live_drifted = FALSE;
            }
        }

        p_this->m_prev_pcr_stc_drift = stc_drift;
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_ResetPCRSTCDriftParams (SWTSP_INJECTION *p_this)
{
    p_this->m_last_pcr_64                   = IRIS_IMPL_UTIL_PTS_INVALID;
    p_this->m_last_pcr_recv_time_ms         = 0;
    p_this->m_poll_time_for_drift_check     = 0;
    p_this->m_prev_pcr_stc_drift            = 0;
    p_this->m_stc_drift_out_of_range_count  = 0;
    p_this->m_is_live_drifted               = FALSE;
    p_this->m_stcdrift_lastlogtime_ms       = IRIS_IMPL_UTIL_GetMonotonicTimeInMs();
}

/*---------------------------------------------------------------------------*/
static dai_uint64_t Swtsp_ParseTimestamp (unsigned char *buf)
{
    /* performance critical area. no need to initialize with default value */
    dai_uint64_t a1;
    dai_uint64_t a2;
    dai_uint64_t a3;
    dai_uint64_t ts;

    a1 = (buf[0] & 0x0F) >> 1;
    a2 = ((buf[1] << 8) | buf[2]) >> 1;
    a3 = ((buf[3] << 8) | buf[4]) >> 1;
    ts = (a1 << 30) | (a2 << 15) | a3;

    return ts;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleFreeConsumedChunkFromDmxInBuffer (SWTSP_INJECTION *p_this)
/*!<
  \Description: Handle the last consumed chunk id from MPL and update the index in chunk release history.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
    DAI_SYSTEM_STATUS   call_status;
    int               release_idx = 0;
    uint32_t          chunk_id;
    uint32_t          num_uncompleted_chunks = 0;
    uint32_t          reserved_chunk_id_mask = 0;

    if (DAI_SDK_MPL_STATUS_OK == IRIS_MPL_LIVE_DEVICE_GetLastConsumedChunk (p_this->m_decoder_dmxin_device_handle,
                                                                      &chunk_id))
    {
        PLAYER_LOG_INFO(("LastConsumedChunk (%u != %u), NumChunksInQ %u, NextFreeIdx %u", chunk_id,
                                                                                          p_this->m_last_completed_chunk_id,
                                                                                          p_this->m_num_chunks_in_q,
                                                                                          p_this->m_next_free_index));

        if ((chunk_id != p_this->m_last_completed_chunk_id) && (chunk_id != SWTSP_DEVICE_INVALID_CHUNK_ID))
        {
            p_this->m_last_completed_chunk_id = chunk_id;

            /* search for the index of the completed chunk */
            for (num_uncompleted_chunks = 0; num_uncompleted_chunks < p_this->m_num_chunks_in_q; ++num_uncompleted_chunks)
            {
                release_idx = (p_this->m_next_free_index - num_uncompleted_chunks) - 1;
                if (release_idx < 0)
                {
                    release_idx += SWTSP_MAX_RELEASE_HISTORY;
                }

                if (p_this->m_release_history[release_idx].chunk_id == p_this->m_last_completed_chunk_id)
                {
                    break;
                }
            }

            /* set i to the first chunk that was not yet reported, in order to loop and accumulate bytes to report. */
            release_idx = p_this->m_next_free_index - p_this->m_num_chunks_in_q;
            if (release_idx < 0)
            {
                release_idx += SWTSP_MAX_RELEASE_HISTORY;
            }

            while (p_this->m_num_chunks_in_q > num_uncompleted_chunks)
            {
                reserved_chunk_id_mask = ((uint32_t)1 << (p_this->m_release_history[release_idx].chunk_id % p_this->m_max_chunks));

                if (p_this->m_reserved_chunks_bitmask & reserved_chunk_id_mask)
                {
                    /* turn off the bit indicates reserved area was used. */
                    p_this->m_reserved_chunks_bitmask &= ~(uint32_t)(reserved_chunk_id_mask);
                }

                call_status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers (&p_this->m_bufmgr,
                                                               p_this->m_release_history[release_idx].size);
                PLAYER_ASSERT(call_status == DAIUTIL_STATUS_OK);

                p_this->m_demxin_bytes_waiting_consumption -= p_this->m_release_history[release_idx].size;
                p_this->m_release_history[release_idx].chunk_to_discard = FALSE;

                ++ release_idx;
                if (release_idx == SWTSP_MAX_RELEASE_HISTORY)
                {
                    release_idx = 0;
                }

                --p_this->m_num_chunks_in_q;
            }
        }
        else
        {
            release_idx = p_this->m_next_free_index - p_this->m_num_chunks_in_q;
            if (release_idx < 0)
            {
                release_idx += SWTSP_MAX_RELEASE_HISTORY;
            }

            while (p_this->m_release_history[release_idx].chunk_to_discard == TRUE)
            {
                PLAYER_LOG_INFO(("Released discard chunk_id %u, size %u", p_this->m_release_history[release_idx].chunk_id,
                                                                          p_this->m_release_history[release_idx].size));
                reserved_chunk_id_mask = ((uint32_t)1 << (p_this->m_release_history[release_idx].chunk_id % p_this->m_max_chunks));

                if (p_this->m_reserved_chunks_bitmask & reserved_chunk_id_mask)
                {
                    /* turn off the bit indicates reserved area was used. */
                    p_this->m_reserved_chunks_bitmask &= ~(uint32_t)(reserved_chunk_id_mask);
                }

                call_status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceReadPointers (&p_this->m_bufmgr,
                                                               p_this->m_release_history[release_idx].size);
                PLAYER_ASSERT(call_status == DAIUTIL_STATUS_OK);

                p_this->m_demxin_bytes_waiting_consumption -= p_this->m_release_history[release_idx].size;
                --p_this->m_num_chunks_in_q;
                p_this->m_last_completed_chunk_id = chunk_id;
                p_this->m_release_history[release_idx].chunk_to_discard = FALSE;

                ++ release_idx;
                if (release_idx == SWTSP_MAX_RELEASE_HISTORY)
                {
                    release_idx = 0;
                }
            }
        }
    }
    else
    {
        PLAYER_LOG_ERROR(("IRIS_MPL_LIVE_DEVICE_GetLastConsumedChunk failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static IRIS_MPL_STATUS Tspush_EmptyDefaultTsHandler(
                                _in_  IRIS_MPL_DATA_CHUNK* p_live_src_buf,
                                _in_  IRIS_MPL_DATA_CHUNK* p_inject_dest_buf,
                                _out_ uint32_t*            p_injected_bytes)
{
    /* If this default internal handler is being called, then it means that
     * the IRIS-SDK has not registered a Handler. This means substitution will
     * not happen hence logging a WARN for each call. Ideally we do not expect
     * this to be invoked so frequency of logs is not a problem. */
    PLAYER_LOG_WARN(("p_live_src_buf: (%p, %u) (%p, %u), "
                    "p_inject_dest_buf: (%p, %u) (%p, %u)",
                    p_live_src_buf->p_buffer, p_live_src_buf->buffer_size,
                    p_live_src_buf->p_buffer_aux, p_live_src_buf->buffer_size_aux,
                    p_inject_dest_buf->p_buffer, p_inject_dest_buf->buffer_size,
                    p_inject_dest_buf->p_buffer_aux, p_inject_dest_buf->buffer_size_aux));

    *p_injected_bytes = 0u;

    return IRIS_MPL_STATUS_OK;
}

/*---------------------------------------------------------------------------*/
static void Tspush_InvokeTsDataProcessHandler(SWTSP_INJECTION *p_this,
                                              uint32_t process_offset,
                                              uint32_t bytes_to_process)
{
    IRIS_MPL_DATA_CHUNK data_region;
    IRIS_MPL_DATA_CHUNK free_region;
    uint32_t injected_bytes = 0u;
    IRIS_MPL_STATUS ts_hdlr_stat;
    IRIS_IMPL_STATUS call_stat;

    /* Process the data via IRIS-SDK */

    if (bytes_to_process > 0)
    {
        /* Get the Read Pointers of buffer to process */
        call_stat = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&p_this->m_bufmgr,
                            bytes_to_process, process_offset,
                            &data_region.p_buffer, &data_region.buffer_size,
                            &data_region.p_buffer_aux, &data_region.buffer_size_aux);
        IRIS_CHECK_STATUS_E(call_stat, "IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers() FAILED");
    }
    else
    {
        data_region.p_buffer = NULL;
        data_region.buffer_size = 0u;
        data_region.p_buffer_aux = NULL;
        data_region.buffer_size_aux = 0u;
    }

    /* Get the free region in the user buffer */
    IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers(&p_this->m_bufmgr,
            &free_region.buffer_size, &free_region.p_buffer,
            &free_region.buffer_size_aux, &free_region.p_buffer_aux);
    PLAYER_XERR_AB((free_region.buffer_size == 0) || (free_region.p_buffer != NULL));
    PLAYER_XERR_AB((free_region.buffer_size_aux == 0) || (free_region.p_buffer_aux != NULL));

    if ((TRUE == f_config.is_pacing_enabled) && (0 != f_config.minimum_buffer_threshold_limit))
    {
        if ((free_region.buffer_size + free_region.buffer_size_aux) <= f_config.minimum_buffer_threshold_limit)
        {
            free_region.buffer_size = 0;
            free_region.buffer_size_aux = 0;
        }
        else if (free_region.buffer_size_aux >= f_config.minimum_buffer_threshold_limit)
        {
            free_region.buffer_size_aux = free_region.buffer_size_aux - f_config.minimum_buffer_threshold_limit;
        }
        else/* aux is less than threshold buffer size */
        {
            free_region.buffer_size = free_region.buffer_size - ( f_config.minimum_buffer_threshold_limit - free_region.buffer_size_aux);
            free_region.buffer_size_aux = 0;
        }
   }

    if (free_region.buffer_size_aux)
    {
        PLAYER_ASSERT((free_region.buffer_size % SWTSP_TS_PACKET_SIZE) == 0);
        free_region.buffer_size_aux -=
                        (free_region.buffer_size_aux % SWTSP_TS_PACKET_SIZE);
    }
    else
    {
        free_region.buffer_size -=
                        (free_region.buffer_size % SWTSP_TS_PACKET_SIZE);
    }

    SWTSP_WATCHDOG_START(E_SWTSP_OP_TYPE_TSPUSH_HANDLER);

    ts_hdlr_stat = f_fp_tspush_handler(&data_region, &free_region,
                                        &injected_bytes);

    SWTSP_WATCHDOG_END();

    if (IRIS_MPL_STATUS_OK != ts_hdlr_stat)
    {
        PLAYER_LOG_WARN(("IRIS_MPL_LIVE_TS_HANDLER() returns 0x%08X",
                        ts_hdlr_stat));
    }

    if (injected_bytes)
    {
        PLAYER_ASSERT((injected_bytes % SWTSP_TS_PACKET_SIZE) == 0);

        call_stat = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&p_this->m_bufmgr,
                                                    injected_bytes);
        IRIS_CHECK_STATUS_E(call_stat,
                            "IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(%u) FAILED",
                            injected_bytes);
    }

PLAYER_EXIT_POINT:
    return;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleReadDataFromDemuxOutput(SWTSP_INJECTION *p_this)
/*!<
  \Description: Handle Read the data from tuner demux output device through device MPL.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    DAI_PLAYER_STATUS   status = DAI_PLAYER_STATUS_FAILURE;
    DAI_SYSTEM_STATUS   call_status = DAI_SYSTEM_STATUS_OK;
    DAI_SDK_MPL_STATUS  mpl_status = DAI_SDK_MPL_STATUS_FAILURE;
    uint8_t             *p_address = NULL;
    uint8_t             *p_address_aux = NULL;
    uint32_t            space = 0;
    uint32_t            space_aux = 0;
    uint32_t            bytes_read = 0;
    uint32_t            bytes_read_aux = 0;
    uint32_t            write_offset = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr);

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleReadDataFromDemuxOutput");

    /* Get the space in the user buffer */
    IRIS_IMPL_UTIL_CIRCBUF_GetWritePointers (&p_this->m_bufmgr,
                                  &space,
                                  &p_address,
                                  &space_aux,
                                  &p_address_aux);
    PLAYER_XERR_AB ((space == 0) || (p_address != NULL));
    PLAYER_XERR_AB ((space_aux == 0) || (p_address_aux != NULL));

    if (space % SWTSP_TS_PACKET_SIZE)
    {
        space -= (space % SWTSP_TS_PACKET_SIZE);
    }

    if (space_aux % SWTSP_TS_PACKET_SIZE)
    {
        space_aux -= (space_aux % SWTSP_TS_PACKET_SIZE);
    }

    /* Read from demux output buffer into demux input buffer */
    if (space > 0u)
    {
        SWTSP_WATCHDOG_START(E_SWTSP_OP_TYPE_CHUNK_READ);

        mpl_status = IRIS_MPL_LIVE_DEVICE_ReadTSChunk (p_this->m_tuner_dmxout_device_handle,
                                                                    p_address,
                                                                    space,
                                                                    &bytes_read);
        SWTSP_WATCHDOG_END();

        /* read call to write the TS data into given buffer */
        if (DAI_SDK_MPL_STATUS_OK != mpl_status)
        {
            PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_ReadTSChunk() failed with 0x%08X", mpl_status));
            GOTO_PLAYER_EXIT_LABEL;
        }
        else if ((space == bytes_read) && (space_aux != 0u))
        {
            SWTSP_WATCHDOG_START(E_SWTSP_OP_TYPE_CHUNK_READ);

            mpl_status = IRIS_MPL_LIVE_DEVICE_ReadTSChunk (p_this->m_tuner_dmxout_device_handle,
                                                                            p_address_aux,
                                                                            space_aux,
                                                                            &bytes_read_aux);
            SWTSP_WATCHDOG_END();

            /* read call to write the PES data into aux buffer */
            if (DAI_SDK_MPL_STATUS_OK != mpl_status)
            {
                PLAYER_LOG_FATAL(("IRIS_MPL_LIVE_DEVICE_ReadTSChunk() failed with 0x%08X", mpl_status));

                /* Advance the write pointers by amount read into buffer */
                if (bytes_read > 0)
                {
                    call_status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers (&p_this->m_bufmgr, bytes_read);
                    PLAYER_XERR_AB(call_status == DAIUTIL_STATUS_OK);
                }

                GOTO_PLAYER_EXIT_LABEL;
            }
        }

        if (DAI_SDK_MPL_STATUS_OK == mpl_status)
        {
            /* Advance the write pointers by amount read into buffer */
            if((bytes_read + bytes_read_aux) > 0)
            {
                call_status = IRIS_IMPL_UTIL_CIRCBUF_AdvanceWritePointers(&p_this->m_bufmgr,
                                                (bytes_read + bytes_read_aux));
                PLAYER_XERR_AB(call_status == DAIUTIL_STATUS_OK);
            }
        }

        /* Recovery logic for tuner demux output devices.
         * After AV component enabled, need to monitor the read bytes from
         * demux output buffer for SWTSP_LIVE_READER_STALLED_POLL_TIME defined
         * time. If there is no bytes/read from demux output buffer, do the
         * recovery action for tuner demux output device like stop and start
         * the devices again.
         */
        if (TRUE == p_this->m_monitor_live_reader_stall_status)
        {
            p_this->m_live_reader_stall_time += p_this->m_poll_timeout;

            if (p_this->m_live_reader_stall_time > SWTSP_LIVE_READER_STALLED_POLL_TIME)
            {
                Swtsp_ReStartTunerDemuxOutput (p_this);
            }
        }

        PLAYER_LOG_INFO(("DemuxInput: WriteOffset(%u) BuffSpace(%u) BuffSpaceAux(%u) "
                        "BytesRead(%u) BytesReadAux(%u), UsrBufLvlAfterRead %u",
                        write_offset, space, space_aux, bytes_read, bytes_read_aux,
                        IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr)));

        /* We process data with IRIS-SDK imediately after Read for below reasons,
         *  -> we want SW jitter (Swtsp_RestampLivePTS) to apply to IRIS-SDK
         *  -> since read happens on regular interval, any load added by the
         *     TS process handler is distributed evenly (consistent)
         *  -> no need to maintain processing offset globally (we store the
         *     write_offset locally before write and use it)
         */
        PLAYER_ASSERT((bytes_read + bytes_read_aux) ==
                    (IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr) - write_offset));
        Tspush_InvokeTsDataProcessHandler(p_this, write_offset,
                    (IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr) - write_offset));

        /* If platform doesn't support HW jitter, we implemented this SW jitter
         * by adding LIVE_PTS_RESTAMP_OFFSET in all audio video live frame PTS
         * before injection for all the newly written data in this function
         * call (includes injected AD by TSPUSH HANDLER). */
        if (TRUE == f_config.is_live_pts_restamp_enabled)
        {
            uint32_t bytes_to_process = IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr);
            bytes_to_process -= write_offset;

            /* Get the pointer to newly written data in this function call */
            call_status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&p_this->m_bufmgr,
                                                bytes_to_process,
                                                write_offset,
                                                &p_address, &bytes_read,
                                                &p_address_aux, &bytes_read_aux);
            PLAYER_CHECK_STATUS_AB(call_status, "IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers() FAILED");

            if (bytes_read)
            {
                if (DAI_PLAYER_STATUS_OK != Swtsp_RestampLivePTS(p_this,
                                                                p_address,
                                                                bytes_read))
                {
                    PLAYER_LOG_ERROR(("Swtsp_RestampLivePTS(%p, %u) FAILED",
                                        p_address, bytes_read));
                }
            }

            if (bytes_read_aux)
            {
                if (DAI_PLAYER_STATUS_OK != Swtsp_RestampLivePTS(p_this,
                                                                p_address_aux,
                                                                bytes_read_aux))
                {
                    PLAYER_LOG_ERROR(("Swtsp_RestampLivePTS(%p, %u) FAILED",
                                        p_address_aux, bytes_read_aux));
                }
            }
        }

        status = DAI_PLAYER_STATUS_OK;
    }
    else
    {
        /* every injection check the user buffer and increment the error conunter if buffer is full */
        if (IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr) == p_this->decoder_dmxin_buff_size)
        {
            PLAYER_LOG_WARN(("Demux Input Buffer Full: BuffSpace(%lu) BuffSpaceAux(%lu), BufLvl %u",
                             space, space_aux, IRIS_IMPL_UTIL_CIRCBUF_GetSize(&p_this->m_bufmgr)));
        }
        status = DAI_PLAYER_STATUS_OK;
    }

PLAYER_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleWriteDataToDemuxInput (SWTSP_INJECTION *p_this, uint32_t bytes_to_write, bool *p_is_q_full)
/*!<
  \Description: Handle inject the chunk into decoder demux input device through device MPL.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    DAI_PLAYER_STATUS   status = DAI_PLAYER_STATUS_FAILURE;
    DAI_SDK_MPL_STATUS  mpl_status = DAI_SDK_MPL_STATUS_FAILURE;
    DAI_SYSTEM_STATUS   call_status;
    uint8_t             *p_where;
    uint8_t             *p_where_aux;
    uint32_t            amount;
    uint32_t            amount_aux;
    uint32_t            chunk_id_to_inject;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleWriteDataToDemuxInput");

    if (Swtsp_IsDmxInChunkInputQFull (p_this) == FALSE)
    {
        if (bytes_to_write > p_this->m_reserved_chunk_size)
        {
            bytes_to_write = p_this->m_reserved_chunk_size;
        }

        /* Get the Read Pointers of buffer to write */
        call_status = IRIS_IMPL_UTIL_CIRCBUF_GetReadPointers(&p_this->m_bufmgr,
                                                  bytes_to_write,
                                                  p_this->m_demxin_bytes_waiting_consumption,
                                                  &p_where, &amount,
                                                  &p_where_aux, &amount_aux);
        PLAYER_XERR_AB(call_status == DAIUTIL_STATUS_OK);

        p_this->m_demxin_bytes_waiting_consumption += amount;

        chunk_id_to_inject = Swtsp_AddReleaseToHistory (p_this,
                                                        amount,
                                                        FALSE);

        SWTSP_WATCHDOG_START(E_SWTSP_OP_TYPE_CHUNK_INJECT);

        mpl_status = IRIS_MPL_LIVE_DEVICE_InjectChunk (p_this->m_decoder_dmxin_device_handle,
                                        p_where,
                                        amount,
                                        chunk_id_to_inject);

        SWTSP_WATCHDOG_END();

        if (DAI_SDK_MPL_STATUS_OK != mpl_status)
        {
            PLAYER_LOG_ERROR(("DAI_MPL_SESSION_InjectChunk failed"));
        }
        else
        {
            PLAYER_LOG_INFO(("DecoderDmxInBuff ReadPtr: p_where %u, p_where_aux %u, amount %u, amount_aux %u, bytes_to_write %u, chunk_id %u, bytes_waiting_consumption %u",
                                p_where,
                                p_where_aux,
                                amount,
                                amount_aux,
                                bytes_to_write,
                                chunk_id_to_inject,
                                p_this->m_demxin_bytes_waiting_consumption));
            status = DAI_PLAYER_STATUS_OK;
        }

#if defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE)
        if (f_p_file_handle)
        {
            (void) fwrite(p_where, 1, amount, f_p_file_handle);
        }
#endif /* defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE) */

        if (amount_aux != 0)
        {
            if (Swtsp_IsDmxInChunkInputQFull (p_this) == FALSE)
            {
                p_this->m_demxin_bytes_waiting_consumption += amount_aux;

                chunk_id_to_inject = Swtsp_AddReleaseToHistory (p_this,
                                                                amount_aux,
                                                                FALSE);

                SWTSP_WATCHDOG_START(E_SWTSP_OP_TYPE_CHUNK_INJECT);

                mpl_status = IRIS_MPL_LIVE_DEVICE_InjectChunk (p_this->m_decoder_dmxin_device_handle,
                                                p_where_aux,
                                                amount_aux,
                                                chunk_id_to_inject);

                SWTSP_WATCHDOG_END();

                if (DAI_SDK_MPL_STATUS_OK != mpl_status)
                {
                    PLAYER_LOG_ERROR(("DAI_MPL_SESSION_InjectChunk failed"));
                }
                else
                {
                    PLAYER_LOG_INFO(("DecoderDmxInBuff_Aux ReadPtr: p_where %u, p_where_aux %u, amount %u, amount_aux %u, bytes_to_write %u, chunk_id %u, bytes_waiting_consumption %u",
                                        p_where,
                                        p_where_aux,
                                        amount,
                                        amount_aux,
                                        bytes_to_write,
                                        chunk_id_to_inject,
                                        p_this->m_demxin_bytes_waiting_consumption));
                    status = DAI_PLAYER_STATUS_OK;
                }

#if defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE)
                if (f_p_file_handle)
                {
                    (void) fwrite(p_where_aux, 1, amount_aux, f_p_file_handle);
                }
#endif /* defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE) */
            }
        }
    }
    else
    {
        PLAYER_LOG_WARN(("No Free Chunk to Inject. Wait for next polling"));
        status = DAI_PLAYER_STATUS_OK;
    }

PLAYER_EXIT_POINT:
    return status;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_CheckIfProcessUntilEofSatisfied (SWTSP_INJECTION *p_this)
{
    SWTSP_NOTIFY_INFO response = { 0 };

    if (p_this->m_state == SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET)
    {
        /* If we are waiting for ProcessUntil(EOF), check if EOF notifed
           from source and all data written to decoder */
        if (p_this->m_trigger_type == E_SWTSP_TRIGGER_TYPE_SRC_REACHED_EOF)
        {
            /* We must check EOF first before checking if buffer is empty */
            if (p_this->m_is_full_eof_reached == TRUE)
            {
                p_this->m_src_reached_eof = FALSE;
                p_this->m_is_full_eof_reached = FALSE;

                Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_NO_CONDITION_SET);

                /* Notify PROCESSUNTIL_SATISFIED to registered listener */
                response.type         = E_SWTSP_NOTIFY_TYPE_PROCESSUNTIL_SATISFIED;
                response.status       = DAI_PLAYER_STATUS_OK;
                response.trigger_type = p_this->m_trigger_type;
                Swtsp_SendNotificationToListener(p_this, &response);

                p_this->m_trigger_type = E_SWTSP_TRIGGER_TYPE_INVALID;
            }
        }
    }
}

/*---------------------------------------------------------------------------*/
static uint32_t Swtsp_AddReleaseToHistory(SWTSP_INJECTION *p_this,
                                                   uint32_t size,
                                                   bool chunk_to_discard)
/*!<
  \Description: Add the injected chunk id in release history.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    uint32_t used_id = p_this->m_chunks_counter;
    int      idx;
    int      reserved_chunk_id = 0;
    uint32_t reserved_chunk_id_mask = 0;

    PLAYER_DECLARE_FUNCTION("Swtsp_AddReleaseToHistory");

    reserved_chunk_id = (uint32_t)(p_this->m_chunks_counter % p_this->m_max_chunks);
    reserved_chunk_id_mask  = (uint32_t)1 << reserved_chunk_id;

    if ((p_this->m_reserved_chunks_bitmask & reserved_chunk_id_mask) != 0)
    {
        PLAYER_LOG_WARN(("chunk[id:%d, mask:%d] reserved already. bitmask %d", reserved_chunk_id,
                                                                               reserved_chunk_id_mask,
                                                                               p_this->m_reserved_chunks_bitmask));
    }

    /* mark the reserved as occupied. */
    p_this->m_reserved_chunks_bitmask |= reserved_chunk_id_mask;

    idx = p_this->m_next_free_index;

    p_this->m_release_history[idx].size = size;
    p_this->m_release_history[idx].chunk_to_discard = chunk_to_discard;
    p_this->m_release_history[idx].chunk_id = used_id;

    /* increament the number of released chunks */
    ++ p_this->m_num_chunks_in_q;

    /* update the index of the next entry */
    ++ p_this->m_next_free_index;
    if (p_this->m_next_free_index == SWTSP_MAX_RELEASE_HISTORY)
    {
        p_this->m_next_free_index = 0;
    }

    /* update the chunks counter and return the counter of newly added chunk */
    p_this->m_chunks_counter++;
    if (p_this->m_chunks_counter == SWTSP_INVALID_CHUNK_ID)
    {
        p_this->m_chunks_counter++;
    }

    PLAYER_LOG_VERBOSE(("ChunkHistory: m_num_chunks_in_q %u, m_chunks_counter %u, m_next_free_index %u, used_id %u",
                      p_this->m_num_chunks_in_q,
                      p_this->m_chunks_counter,
                      p_this->m_next_free_index,
                      used_id));

    return (uint32_t)used_id;
}

/*---------------------------------------------------------------------------*/
static bool Swtsp_IsDmxInChunkInputQFull (SWTSP_INJECTION *p_this)
/*!<
  \Description: Get the Release history chunk Q full status.
  \Parameters:
  \*---------------------------------------------------------------------------*/
{
    return ((p_this->m_num_chunks_in_q >= (p_this->m_max_chunks)) ? TRUE : FALSE);
}

/*---------------------------------------------------------------------------*/
static bool Swtsp_IsVideoBaselineSelected (E_IRIS_MPL_COMP_ENCODING_TYPE encode_type)
{
    bool isVideoBaseline = FALSE;

    if (TRUE == f_config.dyanmic_baseline_enabled)
    {
        if (SWTSP_IsDolbyEncodeType (encode_type))
        {
            isVideoBaseline = TRUE;
        }
    }

    return isVideoBaseline;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_ReStartTunerDemuxOutput (SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG             msg={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    PLAYER_DECLARE_FUNCTION("Swtsp_ReStartTunerDemuxOutput");

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice(p_this->m_session_handle,
                                                           E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                           p_this->m_tuner_dmxout_device_handle,
                                                           FALSE))
    {
        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: IRIS_MPL_LIVE_DEVICE_StopDevice failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }

    if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice(p_this->m_session_handle,
                                                            E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                            p_this->m_tuner_dmxout_device_handle,
                                                            FALSE))
    {
        PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: IRIS_MPL_LIVE_DEVICE_StartDevice failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }

    ++ p_this->m_live_reader_recovered_count;
    p_this->m_live_reader_stall_time = 0;

    if (p_this->m_live_reader_recovered_count >= SWTSP_MAX_LIVE_READER_RECOVERED_COUNT)
    {
        p_this->m_monitor_live_reader_stall_status = FALSE;
    }

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    msg.msg_class = E_EMS_SRV_CLASS_DECODER_ERR_RECOVERY;
    msg.type = E_EMS_SRV_MSG_CLASS_TYPE_RESTART_TUNER_DEMUX_OP;
    EMS_SRV_SendMessage(&msg);
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    PLAYER_LOG_WARN(("TUNER_DEMUX_OUTPUT: Restart Done"));

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_ReStartESFilter (SWTSP_INJECTION *p_this)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;

    if (DAI_DEVICE_HANDLE_INVALID != p_this->m_audio_decoder_handle)
    {
        /* Stop AUDIO_ESFILTER */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER,
                                                                p_this->m_tuner_dmxout_device_handle,
                                                                FALSE))
        {
            PLAYER_LOG_ERROR(("AUDIO_ESFILTER Stop failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }

        /* Start AUDIO_ESFILTER */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                 E_DAI_MPL_DEVICE_TYPE_AUDIO_ESFILTER,
                                                                 p_this->m_tuner_dmxout_device_handle,
                                                                 FALSE))
        {
            PLAYER_LOG_ERROR(("AUDIO_ESFILTER Start failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_SetState(SWTSP_INJECTION *p_this, SWTSP_STATE new_state)
/*!<
  \Description: Change the state of SWTSP.
  \Parameters:
  \- new_state : the state to switch to.
  \*---------------------------------------------------------------------------*/
{
    PLAYER_DECLARE_FUNCTION("Swtsp_SetState");

    PLAYER_LOG_MIL(("Changing SWTSP state from %s to %s at time %u",
                    Swtsp_StateToString(p_this->m_state),
                    Swtsp_StateToString(new_state),
                    IRIS_IMPL_UTIL_GetMonotonicTimeInMs()));

    p_this->m_state = new_state;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_DoDeviceReset (SWTSP_INJECTION *p_this,
                                              bool is_decoder_device_only)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;

    PLAYER_DECLARE_FUNCTION("Swtsp_DoDeviceReset");

    if (DAI_PLAYER_STATUS_OK != Swtsp_ResetStopSequence (p_this, is_decoder_device_only))
    {
        PLAYER_LOG_ERROR(("Swtsp_ResetStopSequence Failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }

    if (DAI_PLAYER_STATUS_OK != Swtsp_ResetStartSequence (p_this, is_decoder_device_only))
    {
        PLAYER_LOG_ERROR(("Swtsp_ResetStartSequence Failed"));
        status = DAI_PLAYER_STATUS_FAILURE;
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_ResetStopSequence (SWTSP_INJECTION *p_this,
                                                  bool is_decoder_device_only)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;

    PLAYER_DECLARE_FUNCTION("Swtsp_ResetStopSequence");

    if (FALSE == is_decoder_device_only)
    {
        /* Stop TUNER_DEMUX_OUTPUT */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                p_this->m_tuner_dmxout_device_handle,
                                                                FALSE))
        {
            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT Stop failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }

        /* Stop DECODER_DEMUX_INPUT - Flush the buffer */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT,
                                                                p_this->m_decoder_dmxin_device_handle,
                                                                TRUE))
        {
            PLAYER_LOG_ERROR(("DECODER_DEMUX_INPUT Flush failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
        else
        {
            /* reset and empty the input buffer reference */
            IRIS_IMPL_UTIL_CIRCBUF_Empty (&p_this->m_bufmgr);
        }
    }

    if (p_this->m_video_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        /* Stop VIDEO_DECODER */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                p_this->m_video_decoder_handle,
                                                                TRUE))
        {
            PLAYER_LOG_ERROR(("VIDEO_DECODER Stop failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }
    else
    {
        PLAYER_LOG_WARN(("VIDEO_DECODER Stop skipped as handle INVALID"));
    }

    if (p_this->m_audio_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        /* Stop AUDIO_DECODER */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StopDevice (p_this->m_session_handle,
                                                                E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                p_this->m_audio_decoder_handle,
                                                                TRUE))
        {
            PLAYER_LOG_ERROR(("AUDIO_DECODER stop failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }
    else
    {
        PLAYER_LOG_WARN(("AUDIO_DECODER Stop skipped as handle INVALID"));
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_ResetStartSequence (SWTSP_INJECTION *p_this,
                                                   bool is_decoder_device_only)
{
    DAI_PLAYER_STATUS   status = DAI_PLAYER_STATUS_OK;

    PLAYER_DECLARE_FUNCTION("Swtsp_ResetStartSequence");

    if (FALSE == is_decoder_device_only)
    {
        /* Start TUNER_DEMUX_OUTPUT */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                 E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                                                 p_this->m_tuner_dmxout_device_handle,
                                                                 FALSE))
        {
            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT Start failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }

        /* Start DECODER_DEMUX_INPUT */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                 E_DAI_MPL_DEVICE_TYPE_DECODER_DEMUX_INPUT,
                                                                 p_this->m_decoder_dmxin_device_handle,
                                                                 FALSE))
        {
            PLAYER_LOG_ERROR(("DECODER_DEMUX_INPUT Start failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }

    if (p_this->m_audio_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        /* Start ESfilter attached to decoder */
            /* Start AUDIO_DECODER */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                 E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                 p_this->m_audio_decoder_handle,
                                                                 TRUE))
        {
            PLAYER_LOG_ERROR(("AUDIO_DECODER Start failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }
    else
    {
        PLAYER_LOG_WARN(("AUDIO_DECODER Start skipped as handle INVALID"));
    }

    if (p_this->m_video_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        /* Start VIDEO_DECODER */
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                 E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                 p_this->m_video_decoder_handle,
                                                                 TRUE))
        {
            PLAYER_LOG_ERROR(("VIDEO_DECODER Start failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
    }
    else
    {
        PLAYER_LOG_WARN(("VIDEO_DECODER Start skipped as handle INVALID"));
    }

    /* For audio baseline i.e other than AC3 service, we need to start the decoder */
    if (!Swtsp_IsVideoBaselineSelected (p_this->m_aud_comp.encode_type))
    {
        if (p_this->m_audio_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
        {
            /* Start decoders  */
            /* start AUDIO_DECODER */
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                     E_DAI_MPL_DEVICE_TYPE_AUDIO_DECODER,
                                                                     p_this->m_audio_decoder_handle,
                                                                     FALSE))
            {
                PLAYER_LOG_ERROR(("AUDIO_DECODER Start failed"));
                status = DAI_PLAYER_STATUS_FAILURE;
            }
        }
        else
        {
           PLAYER_LOG_WARN(("AUDIO_DECODER Start skipped as handle INVALID"));
        }

        if (p_this->m_video_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
        {
            /* start VIDEO_DECODER */
            if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_StartDevice (p_this->m_session_handle,
                                                                     E_DAI_MPL_DEVICE_TYPE_VIDEO_DECODER,
                                                                     p_this->m_video_decoder_handle,
                                                                     FALSE))
            {
                PLAYER_LOG_ERROR(("VIDEO_DECODER Start failed"));
                status = DAI_PLAYER_STATUS_FAILURE;
            }
        }
        else
        {
            PLAYER_LOG_WARN(("VIDEO_DECODER Start skipped as handle INVALID"));
        }
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static void Swtsp_ResetInitialBufferingParams (SWTSP_INJECTION *p_this)
{
    p_this->m_rai_looking_time            = 0;
    p_this->m_initial_buffer_pts          = 0;
    p_this->m_do_fixed_buffering          = FALSE;
    p_this->m_prev_pcr_base               = 0;
    p_this->m_current_buffering_level_ms  = 0;
    p_this->m_initial_buffering_needed_ms = 0;

}

/*---------------------------------------------------------------------------*/
static bool SWTSP_IsDolbyEncodeType (E_IRIS_MPL_COMP_ENCODING_TYPE encode_type)
{
    return ((encode_type == E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3) ||
            (encode_type == E_IRIS_MPL_COMP_ENCODING_TYPE_AUDIO_AC3_PLUS));
}

/*---------------------------------------------------------------------------*/
static bool Swtsp_IsPESTimedOut (SWTSP_INJECTION *p_this)
{
    bool is_pes_timedout = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_IsPESTimedOut");

    /* There is no gurantee, demux output buffer must have data for every polling period.
     * Also system load also can cause thread polling delay. So we do not use the accurate
     * timer(IRIS_IMPL_UTIL_GetMonotonicTimeInMs).
     */
    p_this->m_pes_timer += p_this->m_poll_timeout;

    if (p_this->m_pes_timer >= SWTSP_PES_TIMEOUT)
    {
        /* Some scrambled AV services has clear audio and scrambled video.
         * So considering video pes count for valid parseable PES.
         */
        if (p_this->m_parseable_pes_count < SWTSP_MIN_PES_COUNT_FOR_PES_TIMEOUT)
        {
            is_pes_timedout = TRUE;
            PLAYER_LOG_WARN(("PES TimedOut"));
        }
    }

    return is_pes_timedout;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_HandleDeviceBufferOverflow (SWTSP_INJECTION *p_this)
{

    DAI_PLAYER_STATUS  status = DAI_PLAYER_STATUS_OK;
    DAI_SDK_MPL_STATUS mpl_stat = DAI_SDK_MPL_STATUS_FAILURE;
    uint32_t           aud_buff_size = 0;
    uint32_t           aud_available_bytes = 0;
    uint32_t           vid_buff_size = 0;
    uint32_t           vid_available_bytes = 0;
    bool               is_aud_overflow = FALSE;
    bool               is_vid_overflow = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_HandleDeviceBufferOverflow");

    /* get the audio buffer level from MPL */
    if (p_this->m_audio_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        mpl_stat = IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus (p_this->m_audio_decoder_handle,
                                                          &aud_buff_size,
                                                          &aud_available_bytes);
        if (DAI_SDK_MPL_STATUS_OK != mpl_stat)
        {
            PLAYER_LOG_ERROR(("Audio IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus() failed with 0x%08X", mpl_stat));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
        else
        {
            /* calculate buffer level percentage */
            if (aud_available_bytes > (((aud_buff_size * SWTSP_BUFFER_OVERFLOW_THRESHOLD) /SWTSP_CONVERT_TO_PERCENTAGE)))
            {
                is_aud_overflow = TRUE;
                PLAYER_LOG_WARN(("Aud DevBuff OvrFlow. Buff Size[%u]Lvl[%u]. Do Reset", aud_buff_size, aud_available_bytes));
            }
        }
    }

    /* get the video buffer level from MPL */
    if (p_this->m_video_decoder_handle != DAI_DEVICE_HANDLE_INVALID)
    {
        mpl_stat = IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus (p_this->m_video_decoder_handle,
                                                          &vid_buff_size,
                                                          &vid_available_bytes);
        if (DAI_SDK_MPL_STATUS_OK != mpl_stat)
        {
            PLAYER_LOG_ERROR(("Video IRIS_MPL_LIVE_DEVICE_GetCurrentBufferStatus() failed with 0x%08X", mpl_stat));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
        else
        {
            /* calculate buffer level percentage */
            if (vid_available_bytes > (((vid_buff_size * SWTSP_BUFFER_OVERFLOW_THRESHOLD) /SWTSP_CONVERT_TO_PERCENTAGE)))
            {
                is_vid_overflow = TRUE;
                PLAYER_LOG_WARN(("Vid DevBuff OvrFlow. Buff Size[%u]Lvl[%u]. Do Reset", vid_buff_size, vid_available_bytes));
            }
        }
    }

    /* Do device reset if any one of the buffer level reaches defined percentage level */
    if ((TRUE == is_aud_overflow) || (TRUE == is_vid_overflow))
    {
        if (DAI_PLAYER_STATUS_OK != Swtsp_DoDeviceReset (p_this, TRUE))
        {
            PLAYER_LOG_ERROR(("Swtsp_DoDeviceReset Failed"));
            status = DAI_PLAYER_STATUS_FAILURE;
        }

        Swtsp_ResetInitialBufferingParams (p_this);
        Swtsp_ResetPCRSTCDriftParams (p_this);
        if (Swtsp_IsVideoBaselineSelected (p_this->m_aud_comp.encode_type))
        {
            Swtsp_SetState (p_this, SWTSP_INJECTION_STATE_LOOKING_RAI);
        }
        else
        {
            p_this->m_poll_timeout = f_config.initial_buffering_ms;
            Swtsp_SetState(p_this, SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH);
        }
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_RestampLivePTS(_in_ SWTSP_INJECTION *p_this,
                                            _in_ uint8_t *p_address,
                                            _in_ uint32_t bytes_to_restamp)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;
    unsigned char     *current_packet = NULL;
    int               loop = 0;
    unsigned int      is_pusi_set = 0;
    unsigned char     adapt = 0;
    int               ts_header_size = 0;
    unsigned int      pts_dts_indicator = 0;
    unsigned int      pid;
    dai_uint64_t  updated_pts = IRIS_IMPL_UTIL_PTS_INVALID;
    dai_uint64_t  updated_dts = IRIS_IMPL_UTIL_PTS_INVALID;
    dai_uint64_t  dts;
    dai_uint64_t  pts;
    unsigned char pes_header_size = 0;

    PLAYER_DECLARE_FUNCTION("Swtsp_RestampLivePTS");

    for (loop = 0; loop < bytes_to_restamp; loop += SWTSP_TS_PACKET_SIZE)
    {
        current_packet = (unsigned char *) p_address + loop;

        if ((current_packet != NULL) && (current_packet[0] == SWTSP_TS_SYNC_BYTE))
        {
            pid = ((current_packet[1] & SWTSP_TS_PID_MASK) << 8) | current_packet[2];

            /* allow PTS parsing only for audio and video packets. */
            if ((p_this->m_aud_comp.pid == pid) || (p_this->m_vid_comp.pid == pid))
            {
                p_this->m_monitor_live_reader_stall_status = FALSE;
                p_this->m_live_reader_stall_time           = 0;

                is_pusi_set = (current_packet[1] & SWTSP_TS_PUSI_MASK) >> 6;
                if (1 == is_pusi_set)
                {
                    /* check PTS and DTS */
                    adapt = (current_packet[3] >> 4) & SWTSP_TS_ADAPDATION_FIELD_MASK;
                    if (adapt == 0) {
                        ts_header_size = SWTSP_TS_PACKET_SIZE; /* the packet is invalid ?*/
                    } else if (adapt == 1) {
                        ts_header_size = SWTSP_TS_HEADER_SIZE; /* only payload jump the header */
                    } else if (adapt == 2) {
                        ts_header_size = SWTSP_TS_PACKET_SIZE; /* only adaptation field */
                    } else if (adapt == 3) {
                        ts_header_size = SWTSP_TS_HEADER_SIZE + current_packet[4] + 1; /* jump the adaptation field */
                    } else {
                        ts_header_size = SWTSP_TS_PACKET_SIZE; /* not managed */
                    }

                    if ((current_packet[ts_header_size] == 0x00) && (current_packet[ts_header_size + 1] == 0x00) && (current_packet[ts_header_size + 2] == 0x01))
                    {
                        /* packet start code prefix correct */
                        pts_dts_indicator = (current_packet[ts_header_size + 7] & SWTSP_PES_PTS_DTS_INDICATOR_MASK) >> 6;
                        pes_header_size = current_packet[ts_header_size + 8];

                        /* PTS present */
                        if ((pts_dts_indicator & 0x02) == 0x02)
                        {
                            pts  = (dai_uint64_t)(current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET] & 0x0E) << 29; /* Bits 30 - 32, 3 bits & marker bit in lower bit */
                            pts |= (current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 1]             ) << 22; /* Bits 22 - 29 8 bits */
                            pts |= (current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 2] & 0xFE      ) << 14; /* Bits 15 - 21, 7 bits & marker bit in lower bit */
                            pts |= (current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 3]             ) <<  7; /* Bits  7 - 14 8 bits */
                            pts |= (current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 4]             ) >>  1; /* Bits  0 -  6, 7 bits & marker bit in lower bit */

                            updated_pts = IRIS_IMPL_UTIL_PTS_ADD(pts, (f_config.live_pts_restamp_offset_ms * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));

                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET] = current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET] & 0xF1;
                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET] |= ((updated_pts & 0x1C0000000ull) >> 29);

                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 1] = ((updated_pts & 0x3FC00000ull) >> 22);

                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 2] = current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 2] & 0x01;
                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 2] |= ((updated_pts & 0x003F8000ull) >> 14);

                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 3] = ((updated_pts & 0x00007F80ull) >> 7);

                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 4] = current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 4] & 0x01;
                            current_packet[ts_header_size + SWTSP_TS_PES_PTS_OFFSET + 4] |= ((updated_pts & 0x0000007Full) << 1);
                        }

                        /* Check DTS */
                        if (((pts_dts_indicator & 0x01) == 0x01) && (pes_header_size > 5))
                        {
                            dts  = (dai_uint64_t)(current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET] & 0x0E) << 29; /* Bits 30 - 32, 3 bits & marker bit in lower bit */
                            dts |= (current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 1]             ) << 22; /* Bits 22 - 29 8 bits */
                            dts |= (current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 2] & 0xFE      ) << 14; /* Bits 15 - 21, 7 bits & marker bit in lower bit */
                            dts |= (current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 3]             ) <<  7; /* Bits  7 - 14 8 bits */
                            dts |= (current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 4]             ) >>  1; /* Bits  0 -  6, 7 bits & marker bit in lower bit */

                            updated_dts = IRIS_IMPL_UTIL_PTS_ADD(dts, (f_config.live_pts_restamp_offset_ms * IRIS_IMPL_UTIL_PTS_TICKS_PER_MS));

                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET] = current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET] & 0xF1;
                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET] |= ((updated_dts & 0x1C0000000ull) >> 29);

                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 1] = ((updated_dts & 0x3FC00000ull) >> 22);

                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 2] = current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 2] & 0x01;
                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 2] |= ((updated_dts & 0x003F8000ull) >> 14);

                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 3] = ((updated_dts & 0x00007F80ull) >> 7);

                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 4] = current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 4] & 0x01;
                            current_packet[ts_header_size + SWTSP_TS_PES_DTS_OFFSET + 4] |= ((updated_dts & 0x0000007Full) << 1);
                        }

                    }
                    else
                    {
                        PLAYER_LOG_INFO (("PES start code prefix is not found"));
                    }
                }
            }
            else
            {
                if (TRUE == p_this->m_monitor_live_reader_stall_status)
                {
                    if (p_this->m_live_reader_stall_time > SWTSP_LIVE_READER_STALLED_POLL_TIME)
                    {
                        Swtsp_ReStartTunerDemuxOutput (p_this);
                    }
                }
            }
        }
        else
        {
            PLAYER_LOG_ERROR (("Sync byte not found. NOT a TS Packet, current_packet = %u", current_packet));
        }
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static SWTSP_COMPONENT_DATA* Tspush_GetCompInfoByType(SWTSP_INJECTION* p_swtsp,
                                            E_IRIS_MPL_COMP_TYPE comp_type)
{
    SWTSP_COMPONENT_DATA* p_comp_info = NULL;

    switch (comp_type)
    {
        case E_IRIS_MPL_COMP_TYPE_VIDEO:
            p_comp_info = &p_swtsp->m_vid_comp;
            break;

        case E_IRIS_MPL_COMP_TYPE_AUDIO:
            p_comp_info = &p_swtsp->m_aud_comp;
            break;

        default:
            IRIS_LOG_WARN(("Unsupported comp_type %d !!!", comp_type));
            break;
    }

    return p_comp_info;
}

/*---------------------------------------------------------------------------*/
static DAI_PLAYER_STATUS Swtsp_ConfigureEMMPid (_in_ SWTSP_INJECTION *p_this, _in_ uint32_t emm_pid)
{
    DAI_PLAYER_STATUS status = DAI_PLAYER_STATUS_OK;

    PLAYER_DECLARE_FUNCTION("Swtsp_ConfigureEMMPid");

    if (p_this->m_configured_emm_pid != emm_pid)
    {
        if (DAI_SDK_MPL_STATUS_OK != IRIS_MPL_LIVE_DEVICE_AddRemoveComponent(
                                          p_this->m_tuner_dmxout_device_handle,
                                          E_DAI_MPL_DEVICE_TYPE_TUNER_DEMUX_OUTPUT,
                                          /* is_add = */ true,
                                          E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_EMM,
                                          emm_pid))
        {
            PLAYER_LOG_ERROR(("TUNER_DEMUX_OUTPUT: AddComponent failed. Pid %d", emm_pid));
            status = DAI_PLAYER_STATUS_FAILURE;
        }
        else
        {
            p_this->m_configured_emm_pid = emm_pid;
            PLAYER_LOG_MIL(("TUNER_DEMUX_OUTPUT: EMM pid %d configured", emm_pid));
        }
    }
    else
    {
        PLAYER_LOG_MIL(("TUNER_DEMUX_OUTPUT: EMM pid %d configured already", emm_pid));
    }

    return status;
}

/*---------------------------------------------------------------------------*/
static E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE Swtsp_ConvertMplToLiveDeviceCompType(
                                               E_IRIS_MPL_COMP_TYPE comp_type)
{
    switch (comp_type)
    {
        case E_IRIS_MPL_COMP_TYPE_VIDEO:
            return E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_VIDEO;

        case E_IRIS_MPL_COMP_TYPE_AUDIO:
            return E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_AUDIO;

        case E_IRIS_MPL_COMP_TYPE_UNDEF:
        case E_IRIS_MPL_COMP_TYPE_LAST:
        default:
            return E_IRIS_MPL_LIVE_DEVICE_COMP_TYPE_UNDEF;
    }
}
/*---------------------------------------------------------------------------*/

#if defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE)
/*---------------------------------------------------------------------------*/
static const char* Swtsp_SrcTypeToString(E_SWTSP_SOURCE_TYPE src_type)
/*!<
  \Description: returns a string representation of given E_SWTSP_SOURCE_TYPE
  \Parameters:
  \- src_type : a E_SWTSP_SOURCE_TYPE
  \Returns: a string matching the given source type
  \*---------------------------------------------------------------------------*/
{
    PLAYER_DECLARE_FUNCTION("Swtsp_SrcTypeToString");

    switch (src_type)
    {
        case E_SWTSP_SOURCE_TYPE_INVALID:
            return "INVALID";
        case E_SWTSP_SOURCE_TYPE_TUNER_DEMUX_OUTPUT:
            return "MAIN";
        case E_SWTSP_SOURCE_TYPE_LAST:
            return "LAST";
    }

    PLAYER_LOG_FATAL(("Unknown source type %d", src_type));
    return "UNKNOWN";
}

/*---------------------------------------------------------------------------*/
static void Swtsp_OpenNewTSDumpFile(SWTSP_INJECTION *p_this,
                                    E_SWTSP_SOURCE_TYPE src_type)
{
    char file_path[MAX_FILE_PATH_LENGTH];
    errno_t safec_ret = EOK;
    static uint16_t unique_counter = 1;

    PLAYER_DECLARE_FUNCTION("Swtsp_OpenNewTSDumpFile");

    if(f_p_file_handle)
    {
        (void) fclose(f_p_file_handle);
    }

    (void) snprintf(file_path, sizeof(file_path),
                    DUMP_FILE_PATH "/swtsp_file%u_sess%p_%s.ts",
                    unique_counter, p_this->m_session_handle,
                    Swtsp_SrcTypeToString(src_type));
    safec_ret = fopen_s(&f_p_file_handle, file_path, "w+");
    if (ERR_IS_NOTOK(safec_ret))
    {
        PLAYER_LOG_ERROR(("failed to open TS dump file %s", file_path));
        f_p_file_handle = NULL;
    }
    else
    {
        PLAYER_LOG_MIL(("TsDumpFile opened: %s, %p", file_path, f_p_file_handle));
    }
    unique_counter++;
}
#endif /* defined(DUMP_ALL_TS_TO_FILE) || defined(DUMP_AD_SPOT_TO_FILE) */

#if defined(DUMP_AD_FROM_DAIFS)
/*---------------------------------------------------------------------------*/
static void Swtsp_OpenNewAdDumpFile(SWTSP_INJECTION *p_this)
{
    char file_path[MAX_FILE_PATH_LENGTH];
    errno_t safec_ret = EOK;
    static uint16_t unique_counter = 1;

    PLAYER_DECLARE_FUNCTION("Swtsp_OpenNewAdDumpFile");

    if (f_p_adfile_dump_handle)
    {
        (void) fclose(f_p_adfile_dump_handle);
    }

    (void) snprintf(file_path, sizeof(file_path),
                    DUMP_FILE_PATH "/AD_file%u_0x%08X.ts",
                    unique_counter, p_this->m_content_uid);
    safec_ret = fopen_s(&f_p_adfile_dump_handle, file_path, "w+");
    if (ERR_IS_NOTOK(safec_ret))
    {
        PLAYER_LOG_ERROR(("failed to open TS dump file %s", file_path));
        f_p_adfile_dump_handle = NULL;
    }
    else
    {
        PLAYER_LOG_MIL(("AdDumpFile opened: %s, %p", file_path, f_p_adfile_dump_handle));
    }
    unique_counter++;
}
#endif /* DUMP_AD_FROM_DAIFS */

#if defined(BUILD_TYPE_DEBUG) || defined(BUILD_TYPE_RELEASE_DBG)
/*---------------------------------------------------------------------------*/
static const char* Swtsp_StateToString(_in_ SWTSP_STATE state)
/*!<
  \Description: returns a string representation of given SWTSP_STATE
  \Parameters:
  \- state : a SWTSP_STATE
  \Returns: a string matching the state
  \*---------------------------------------------------------------------------*/
{
    PLAYER_DECLARE_FUNCTION("Swtsp_StateToString");

    switch(state)
    {
        case SWTSP_INJECTION_STATE_INVALID:
            return "SWTSP_INJECTION_STATE_INVALID";
        case SWTSP_INJECTION_STATE_INIT:
            return "SWTSP_INJECTION_STATE_INIT";
        case SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED:
            return "SWTSP_INJECTION_STATE_USER_BUFFER_CONFIGURED";
        case SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH:
            return "SWTSP_INJECTION_STATE_PROCESSING_PASSTHROUGH";
        case SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT:
            return "SWTSP_INJECTION_STATE_WAITING_AV_COMPONENT";
        case SWTSP_INJECTION_STATE_LOOKING_RAI:
            return "SWTSP_INJECTION_STATE_LOOKING_RAI";
        case SWTSP_INJECTION_STATE_INITIAL_BUFFERING:
            return "SWTSP_INJECTION_STATE_INITIAL_BUFFERING";
        case SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET:
            return "SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET";
        case SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET:
            return "SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET";
        case SWTSP_INJECTION_STATE_NO_CONDITION_SET:
            return "SWTSP_INJECTION_STATE_NO_CONDITION_SET";
        case SWTSP_INJECTION_STATE_RESTAMPER_RUNNING:
            return "SWTSP_INJECTION_STATE_RESTAMPER_RUNNING";
        case SWTSP_INJECTION_STATE_LAST:
            return "SWTSP_INJECTION_STATE_LAST";
    }

    PLAYER_LOG_FATAL(("Unknown SWTSP_STATE %d", state));
    return "Unknown SWTSP_STATE";
}

/*---------------------------------------------------------------------------*/
static const char* Swtsp_RequestTypeToString(E_SWTSP_REQ_TYPE req_type)
/*!<
  \Description: returns a string representation of given E_SWTSP_REQ_TYPE
  \Parameters:
  \- state : a E_SWTSP_REQ_TYPE
  \Returns: a string matching the given request type
  \*---------------------------------------------------------------------------*/
{
    PLAYER_DECLARE_FUNCTION("Swtsp_RequestTypeToString");

    switch (req_type)
    {
        case SWTSP_REQ_INVALID:
            return "REQ_INVALID";
        case SWTSP_REQ_THREAD_INIT:
            return "REQ_THREAD_INIT";
        case SWTSP_REQ_THREAD_TERM:
            return "REQ_THREAD_TERM";
        case SWTSP_REQ_CONFIGURE_BUFFER:
            return "REQ_CONFIGURE_BUFFER";
        case SWTSP_REQ_INJECTION_START:
            return "REQ_INJECTION_START";
        case SWTSP_REQ_CONFIGURE_COMPONENT:
            return "REQ_CONFIGURE_COMPONENT";
        case SWTSP_REQ_ENABLE_COMPONENT:
            return "REQ_ENABLE_COMPONENT";
        case SWTSP_REQ_DISABLE_COMPONENT:
            return "REQ_DISABLE_COMPONENT";
        case SWTSP_REQ_INJECTION_STOP:
            return "REQ_INJECTION_STOP";
        case SWTSP_REQ_PROCESS_DATA_FROM_SOURCE:
            return "REQ_PROCESS_DATA_FROM_SOURCE";
        case SWTSP_REQ_FREE:
            return "REQ_FREE";
        case SWTSP_REQ_SET_PROCESS_UNTIL:
            return "REQ_SET_PROCESS_UNTIL";
        case SWTSP_REQ_SET_PROCESS_FROM:
            return "REQ_SET_PROCESS_FROM";
        case SWTSP_REQ_SELECT_SOURCE:
            return "REQ_SELECT_SOURCE";
        case SWTSP_REQ_RESET:
            return "REQ_RESET";
        case SWTSP_REQ_DISABLE_INPUT_FILTER:
            return "REQ_DISABLE_INPUT_FILTER";
        case SWTSP_REQ_ENABLE_INPUT_FILTER:
            return "REQ_ENABLE_INPUT_FILTER";
        case SWTSP_REQ_HANDLE_SRC_REACHED_EOF:
            return "REQ_HANDLE_SRC_REACHED_EOF";
        case SWTSP_REQ_LAST:
            return "REQ_LAST";
    }

    PLAYER_LOG_FATAL(("Unknown Req type %d", req_type));
    return "Unknown req type";
}

/*---------------------------------------------------------------------------*/
static const char* Swtsp_NotifyTypeToString(E_SWTSP_NOTIFY_TYPE ntfy_type)
/*!<
  \Description: returns a string representation of given E_SWTSP_NOTIFY_TYPE
  \Parameters:
  \- state : a E_SWTSP_NOTIFY_TYPE
  \Returns: a string matching the given notification type
  \*---------------------------------------------------------------------------*/
{
    PLAYER_DECLARE_FUNCTION("Swtsp_NotifyTypeToString");

    switch (ntfy_type)
    {
        case E_SWTSP_NOTIFY_TYPE_INVALID:
            return "INVALID";
        case E_SWTSP_NOTIFY_TYPE_PREPARED:
            return "PREPARED";
        case E_SWTSP_NOTIFY_TYPE_INJECTION_STARTED:
            return "INJECTION_STARTED";
        case E_SWTSP_NOTIFY_TYPE_COMPONENT_ENABLED:
            return "COMPONENT_ENABLED";
        case E_SWTSP_NOTIFY_TYPE_COMPONENT_DISABLED:
            return "COMPONENT_DISABLED";
        case E_SWTSP_NOTIFY_TYPE_INJECTION_STOPPED:
            return "INJECTION_STOPPED";
        case E_SWTSP_NOTIFY_TYPE_FREE_DONE:
            return "FREE_DONE";
        case E_SWTSP_NOTIFY_TYPE_PROCESSUNTIL_SATISFIED:
            return "PROCESSUNTIL_SATISFIED";
        case E_SWTSP_NOTIFY_TYPE_PROCESSFROM_SATISFIED:
            return "PROCESSFROM_SATISFIED";
        case E_SWTSP_NOTIFY_TYPE_TSP_RESET_DONE:
            return "TSP_RESET_DONE";
        case E_SWTSP_NOTIFY_TYPE_DISABLE_INPUT_FILTER_DONE:
            return "DISABLE_INPUT_FILTER_DONE";
        case E_SWTSP_NOTIFY_TYPE_ENABLE_INPUT_FILTER_DONE:
            return "ENABLE_INPUT_FILTER_DONE";
        case E_SWTSP_NOTIFY_TYPE_TSP_SWITCH_SOURCE_DONE:
            return "TSP_SWITCH_SOURCE_DONE";
        case E_SWTSP_NOTIFY_TYPE_RESTAMPER_READY:
            return "RESTAMPER_READY";
        case E_SWTSP_NOTIFY_TYPE_UNEXPECTED_ERROR:
            return "UNEXPECTED_ERROR";
        case E_SWTSP_NOTIFY_TYPE_LAST:
            return "LAST";
    }

    PLAYER_LOG_FATAL(("Unknown Notification type %d", ntfy_type));
    return "Unknown Notification type";
}

/*---------------------------------------------------------------------------*/
static const char* Swtsp_GetOperationToString (E_SWTSP_OP_TYPE operation_type)
/*!<
  \Description: returns a string representation of given E_SWTSP_OP_TYPE
  \Parameters:
  \- state : a E_SWTSP_OP_TYPE
  \Returns: a string matching the given operation type
  \*---------------------------------------------------------------------------*/
{
    PLAYER_DECLARE_FUNCTION("Swtsp_GetOperationToString");

    switch (operation_type)
    {
        case E_SWTSP_OP_TYPE_INVALID:
            return "INVALID";
        case E_SWTSP_OP_TYPE_CHUNK_READ:
            return "CHUNK_READ";
        case E_SWTSP_OP_TYPE_TSPUSH_HANDLER:
            return "TSPUSH_HANDLER";
        case E_SWTSP_OP_TYPE_CHUNK_INJECT:
            return "CHUNK_INJECT";
        case E_SWTSP_OP_TYPE_PTS_SEARCH:
            return "PTS_SEARCH";
        case E_SWTSP_OP_TYPE_LAST:
            return "LAST";
    }

    PLAYER_LOG_FATAL(("Unknown operation type %d", operation_type));
    return "UNKNOWN";
}
#endif

/*---------------------------------------------------------------------------*/
static bool Swtsp_IsNearPTSValid(dai_uint64_t curr_pes_pts,
                                 dai_uint64_t pts_to_search,
                                 SWTSP_STATE state)
{
    dai_uint64_t    tolerence_range = 0u;
    dai_uint64_t    pts_search_tolerence = 0u;
    bool    res_ret = FALSE;

    PLAYER_DECLARE_FUNCTION("Swtsp_IsNearPTSValid");

    if(state == SWTSP_INJECTION_STATE_PROCESSING_PROCESS_UNTIL_SET)
    {
        tolerence_range = IRIS_IMPL_UTIL_PTS_FROM_U32(0u, f_config.proc_until_pts_tolerance);
    }
    else if(state == SWTSP_INJECTION_STATE_DISCARDING_PROCESS_FROM_SET)
    {
        tolerence_range = IRIS_IMPL_UTIL_PTS_FROM_U32(0u, f_config.proc_from_pts_tolerance);
    }
    pts_search_tolerence = IRIS_IMPL_UTIL_PTS_ADD(pts_to_search, tolerence_range);

    if(IRIS_IMPL_UTIL_PTS_IsPtsInRange(curr_pes_pts, pts_to_search, pts_search_tolerence) == TRUE)
    {
        res_ret = TRUE;
    }
    else
    {
        res_ret = FALSE;
    }
    PLAYER_LOG_MIL(("curr_pes_pts:(%u,%u), pts_to_search:(%u,%u), pts_search_tolerence:(%u,%u), state:%s, res_ret: %d",
                    IRIS_IMPL_UTIL_PTS_HIGH(&curr_pes_pts), IRIS_IMPL_UTIL_PTS_LOW(&curr_pes_pts),
                    IRIS_IMPL_UTIL_PTS_HIGH(&pts_to_search), IRIS_IMPL_UTIL_PTS_LOW(&pts_to_search),
                    IRIS_IMPL_UTIL_PTS_HIGH(&pts_search_tolerence), IRIS_IMPL_UTIL_PTS_LOW(&pts_search_tolerence),
                    Swtsp_StateToString(state), res_ret));
    return res_ret;
}


/* EOF */
