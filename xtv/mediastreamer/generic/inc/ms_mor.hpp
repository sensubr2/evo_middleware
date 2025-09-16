/*
Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
*/

/**
 * @mainpage MS - Media Streamer
 *
 * MS Header File
 *
 * The Media Streamer component is responsible for streaming media
 * to, from and within the STB. In general, it handles the streaming aspects
 * of the record and playback processes, including trick modes and network
 * streaming (IP). For clarification, MS deals with the low level streaming
 * of the streams and not with the SI events.
 * The streaming includes segmentation, synchronization and CA synchronization.
 *
 *
 * @author Yair Mirsky
 * @version ?
 * @date
 *
 *
 */

/* decide on header file version strategy for version tag! */

/*
  ===========================================================================
  VSS file:    $Workfile: filter.h $    $Revision: 5 $
  VSS last change: $Author: Ymirsky $ $Date: 5/31/04 9:39a $ $Modtime: 5/24/04 8:42a $

*/

/**
 * @brief Media Streamer (MS) API
 *
 */

#ifndef MS_MOR_HPP
#define MS_MOR_HPP

/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

/* project include files */
#include "ms_common.hpp"
#include "item.hpp"
#include "monitor.hpp"
#ifdef ENABLE_DYNAMIC
#include "splicer.hpp"
#endif /*ENABLE_DYNAMIC*/
#ifdef ENABLE_STREAM_TO_NETWORK
#include "httpserver_api.h"
#include "net_requests_mgr.hpp"
#endif /* ENABLE_STREAM_TO_NETWORK */


extern "C"
{
#include "xtvtypes.h"
#include "ms.h"
#include "frontend_server.h"
#include "ms_splicing.h"
#ifdef ENABLE_DYNAMIC
#include "systemtime.h"
#endif
}

#ifdef HIJACK_ABR
/* the url should be arrived from the client in normal case */
#define MS_ABR_URL /*"http://10.62.6.195/1"*/ /*"http://10.40.1.3/origin/live/2"*/ "http://10.62.6.195/back2ftr/latest.ptr"  /*"http://10.43.35.64/\
																	6/"*/ /*"http://10.45.5.159/~garethbowen/vodtelly/"*/ /*"http://10.62.6.195/vod/asset.ptr"*/ /*"http://10.62.6.195/vd/asset.ptr"*/ /*"http://10.43.35.136/6/\																																	     "*/ /*"http://172.20.102.1/~gpitt/abr/backtothefuture/backtothefuture.ptr" */
#endif /*HIJACK_ABR*/

#define ASSIGN_CHAR            '='
#define VAL_QUOTE              '"'
#define MAX_VAR_LEN            (32)
#define MILLISECS_PER_SEC       (1000)

#define EXTRACT_MONITOR_INDEX_FROM_MONITOR_ID(monitor_id) \
    ((unsigned char)(((((monitor_id) & 0xFF000000) >> 24) & 0x000000FF))-1)

#define ADD_MONITOR_INDEX_TO_MONITOR_ID(monitor_index,monitor_id) \
    ((((((monitor_index)+1) & 0x000000FF) << 24) & 0xFF000000) | ((monitor_id) & 0x00FFFFFF))


#ifdef ENABLE_STREAM_TO_NETWORK

#define MAX_HTTP_PATH_PREFIX  100
#define MAX_METHOD_STRING_LEN    256U
#define MAX_TRANSCODE_SOURCE_LEN 10U  /* To hold the string "record" or "rb" */
#endif

namespace MSCPP
{



typedef enum _MS_NOTIFY_TAG
{
    E_MS_NFY_TAG_INVALID = 0,

    E_MS_NFY_STATE,  	       	 /* notify client of state */
    E_MS_NFY_CONFIG_COMPONENT, 	 /* notify client of config component */
    E_MS_NFY_CONTROL_COMPONENT,	 /* notify client of control component */
    E_MS_NFY_SPEED,  	      	 /* notify client of speed */
    E_MS_NFY_POS,    	      	 /* notify client of position */
    E_MS_NFY_SIGNED_POS, /* notify client of signed position */
    E_MS_NFY_DUR,    	      	 /* notify client of duration */
    E_MS_NFY_BITRATE,            /* notify client of bitrate (currently only for PDL) */
    E_MS_NFY_FRAMES_ADVANCED, 	 /* notify client that frames have advanced */
    E_MS_NFY_INFO,	      	 /* notify client of xcon info (packet size) */
    E_MS_NFY_PMT,    	      	 /* notify client of private data (pmt) */
    E_MS_NFY_ECM,                /* notify client of private data (ecm) */
    E_MS_NFY_EOF,    	      	 /* notify client of eof */
    E_MS_NFY_ITEM_EVENT,      	 /* notify client of an item event */
    E_MS_NFY_ITEM_MONITOR,    	 /* notify client of a progress in stream */
    E_MS_NFY_FILE_TRANSFER_INFO, /* notify client of file transfer info */
    E_MS_NFY_PMT_PROCESSING,     /* notify client that we receive pmt processing complete */
    E_MS_NFY_UC_COMPONENTS,      /* notify client of streams within user content source */
    E_MS_NFY_MULTICAST_UPDATED,  /* notify client that updating multicast-addresses was completed */
    E_MS_NFY_SWITCH_POINT_DEF,   /* notify client of splice events */
    E_MS_NFY_RECORDING_PMT_BLOB_READY, /* notify client that recording PMT blob is ready  */
    E_MS_NFY_NETWORK_CLIENT_LISTENER, /* notify client of a transcoding client's request  */
    E_MS_NFY_REFRESH_STREAM,          /* notify client of stream refresh completed for a specific component type */
    E_MS_NFY_DASH_SEG_TIMELINE,          /* notify client of DASH seg time read */
    E_MS_NFY_UC_NEW_STREAM_COMPONENTS,/* Notify new stream components info*/
    E_MS_NFY_MS_DIAG_INFO,            /* Notify client of MS diagnostic info */
    E_MS_NFY_TAG_LAST
} MS_NOTIFY_TAG;

typedef struct _NFY_STATE
{
    MS_ITEM_STATE   new_state;
} NFY_STATE;

typedef struct _NFY_CONFIG_COMPONENT
{
    MS_COMPONENT_CONFIG_OPERATION operation;
    MS_COMPONENT_TYPE           component;
} NFY_CONFIG_COMPONENT;

typedef struct _NFY_CONTROL_COMPONENT
{
    XBOOL                  is_enabled;
    MS_COMPONENT_TYPE      component;
} NFY_CONTROL_COMPONENT;

typedef struct _NFY_SPEED
{
    XBOOL          is_set;
    XLONG	   speed;
} NFY_SPEED;

typedef struct _NFY_POS
{
    XBOOL           is_set;
    XULONG	    new_pos;
} NFY_POS;

typedef struct _NFY_SIGPOS
{
    XBOOL           is_set;
    XLONG	    new_pos;
} NFY_SIGPOS;

typedef struct _NFY_REFRESH_STREAM
{
    MS_COMPONENT_TYPE   comp_type;
} NFY_REFRESH_STREAM;

typedef struct _NFY_DASH_SEG_TIMELINE
{
    MS_DASH_SEGMENT_TIMELINE dash_seg_timeline;
} NFY_DASH_SEG_TIMELINE;

typedef struct _NFY_MS_DIAGNOSTICS
{
    MS_DIAGNOSTICS_INFO ms_diag_info;
} NFY_MS_DIAGNOSTICS;

typedef struct _NFY_DUR
{
    XULONG	    duration;
} NFY_DUR;

typedef struct _NFY_BITRATE
{
    XULONG	   bps_bitrate;
    XBOOL          is_set;
} NFY_BITRATE;

typedef struct _NFY_INFO
{
    XUSHORT	   packet_size;
} NFY_INFO;

typedef struct _NFY_PMT
{
    unsigned int        size;
    META_PACKET_NUM 	start_packet_num;
} NFY_PMT;

typedef struct _NFY_ECM
{
    unsigned int        size;
    META_PACKET_NUM 	start_packet_num;
    unsigned int        num_ecms;
} NFY_ECM;

typedef struct _NFY_EOF
{
    XBOOL	  is_eof;
} NFY_EOF;

typedef struct _NFY_ITEM_EVENT
{
    MS_ITEM_EVENT event;
} NFY_ITEM_EVENT;

typedef struct _NFY_ITEM_MONITOR
{
    MSNFY_MonitorEvent callback;
    XULONG             monitor_id;
    MS_ITEM_EVENT      event;
} NFY_ITEM_MONITOR;

typedef struct _NFY_FILE_TRANSFER_INFO
{
    MS_FILE_TRANSFER_INFO   info;
} NFY_FILE_TRANSFER_INFO;

typedef struct _NFY_MULTICAST
{
    MS_MULTICAST_REQUEST* p_request;
} NFY_MULTICAST;

typedef struct _NFY_UC_COMPONENTS
{
    MS_USER_CONTENT_COMPONENTS components;
} NFY_UC_COMPONENTS;

#ifdef ENABLE_DYNAMIC
typedef struct _NFY_SPLICER_EVENT_NOTIFY
{
    XCONNECTION            main_asset_media_connection;
    SYSTEM_STATUS          status;
    int32_t                speed;
    MS_SPLICING_EVENT      event_type;
    SYSTEMTIME_TIMEDATE    systemtime;
    uint32_t               milliseconds;

    uint32_t               cur_displayed_playlist_entry_id;
    XCONNECTION            cur_media_connection;
    xint64_t               position_in_cur_entry;
    xint64_t               abs_main_position_in_entry; /* Absolute position of main content in current entry */

    uint32_t               previous_displayed_play_list_entry_id;
    XCONNECTION            previous_media_connection;
    xint64_t               position_in_prev_entry;

    uint32_t               from_playlist_entry_id_too_late;
    uint32_t               to_playlist_entry_id_too_late;
} NFY_SPLICER_EVENT_NOTIFY;
#endif /*ENABLE_DYNAMIC*/

#ifdef ENABLE_STREAM_TO_NETWORK
  typedef struct _NFY_NETWORK_CLIENT_LISTENER
  {
    HTTPSERVER_API_Connection_t http_server_connection;
    void * cookie;
  } NFY_NETWORK_CLIENT_LISTENER;
#endif /*ENABLE_STREAM_TO_NETWORK*/

typedef struct _NFY_MSG
{
    MS_NOTIFY_TAG tag;
    XCONNECTION   xcon;
    MS_XCON_TYPE  xcon_type;
    MS_STATUS	  status;
    union
    {
	NFY_STATE   	          nfy_state;
	NFY_CONFIG_COMPONENT      nfy_config_component;
	NFY_CONTROL_COMPONENT     nfy_control_component;
	NFY_SPEED   	          nfy_speed;
	NFY_POS     	          nfy_pos;
	NFY_SIGPOS		   nfy_sigpos;
	NFY_DUR     	          nfy_dur;
	NFY_BITRATE               nfy_bitrate;
	NFY_INFO	          nfy_info;
	NFY_PMT     	          nfy_pmt;
	NFY_ECM     	          nfy_ecm;
	NFY_EOF     	          nfy_eof;
	NFY_ITEM_EVENT            nfy_item_event;
	NFY_ITEM_MONITOR          nfy_item_monitor;
	NFY_FILE_TRANSFER_INFO    nfy_ft_info;
#ifdef ENABLE_DYNAMIC
	NFY_SPLICER_EVENT_NOTIFY  nfy_splicer_event;
#endif
	NFY_UC_COMPONENTS         nfy_uc_components;
	NFY_MULTICAST             nfy_multicast;
#ifdef ENABLE_STREAM_TO_NETWORK
        NFY_NETWORK_CLIENT_LISTENER nfy_network_client_listener;
#endif
    NFY_REFRESH_STREAM        nfy_refresh_stream;
    NFY_DASH_SEG_TIMELINE     nfy_dash_seg_timeline;
    NFY_MS_DIAGNOSTICS        nfy_ms_diags;

    }nfy;
} NFY_MSG;

/* type definitions for passing requests to be done on our own thread */
typedef enum _MS_REQUEST_TAG
{
    E_MS_REQ_TAG_INVALID = (E_MS_NFY_TAG_LAST+100),

    E_MS_REQ_OPEN_ITEM,              /* user request to open */
    E_MS_REQ_PREPARE_ITEM,	     /* user request to prepare */
    E_MS_REQ_ITEM_CONFIG_COMPONENT,  /* user request to config component */
    E_MS_REQ_ITEM_CONTROL_COMPONENT, /* user request to control component */
    E_MS_REQ_RUN_ITEM,               /* user request to run */
    E_MS_REQ_STOP_ITEM,              /* user request to stop */
    E_MS_REQ_FREE_ITEM,              /* user request to free */
    E_MS_REQ_CLOSE_ITEM,             /* user request to close */
    E_MS_REQ_SET_SPEED,              /* user request to set speed */
    E_MS_REQ_GET_SPEED,              /* user request to get speed */
    E_MS_REQ_SET_POSITION,           /* user request to set position */
    E_MS_REQ_GET_POSITION,           /* user request to get position */
    E_MS_REQ_GET_DURATION,           /* user request to get duration */
    E_MS_REQ_GET_INFO,		     /* user request to get info (packet size) */
    E_MS_REQ_SAVE_PRIVATE_DATA,      /* user request to save private data */
    E_MS_REQ_ADD_PMT_TO_STREAM,      /* user requesr to add PMT to stream */
    E_MS_REQ_ADVANCE_FRAMES,         /* user request to advance frames */
    E_MS_REQ_START_MONITOR,          /* user request to start an existing monitor */
    E_MS_REQ_STOP_MONITOR,           /* user request to stop a running monitor */
    E_MS_REQ_GET_FILE_TRANSFER_INFO, /* user request to get file transfer info */
    E_MS_REQ_SET_BITRATE,            /* user request to set the bitrate of PDL */
    E_MS_REQ_GET_BITRATE,            /* user request get the actual bitrate of PDL */
    E_MS_REQ_SWITCH_POINT_DEF,       /* user requset to define a switch point */
    E_MS_REQ_CANCEL_SWITCH_POINT_DEF,/* user requset to cancel a switch point */
    E_MS_REQ_SUBSTITUION_RESET,      /* user requset to reset substitution session */
    E_MS_REQ_HALT,                   /* user requset to halt */
    E_MS_REQ_RESUME,                 /* user requset to resume */
    E_MS_REQ_IS_SWITCH_POINT_DEF_TOO_LATE,
    E_MS_REQ_SET_START_LIVE_IN_SUBST_PARAMS,
    E_MS_REQ_HTTP_GET_REQUEST,
    E_MS_REQ_PMT_PROCESSINS_DONE,
    E_MS_REQ_UPDATE_MULTICAST,
    E_MS_REQ_HORIZONTAL_CLIENT_HTTP_GET,
    E_MS_REQ_SET_PAT_PMT,    /* user request to set transcoded content pat and pmt */
    E_MS_REQ_NOTIFY_CLIENT_REQ_STATUS,        /* user request to sent a HTTP response to respond to a client request */
    E_MS_REQ_NOTIFY_CLIENT_XCON_STATUS,        /* user request to notify a respond to a client request */
    E_MS_REQ_NOTIFY_SET_BOUNDARY,
    E_MS_REQ_SEND_APP_INFO, /* Middleware requests mediastreamer to send certain info to cd */
    E_MS_REQ_TYPE_REGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER,
    E_MS_REQ_TYPE_UNREGISTER_TRANSCODER_OUTPUT_TIMING_HANDLER,
    E_MS_REQ_SEND_GROWING_STATUS,/*MW request to send XHN Growing status to CD*/
    E_MS_REQ_TRIGGER_REFRESH_STREAM,   /* user request to trigger the refreshing of the stream */
    E_MS_REQ_GET_DASH_SEG_TIME,
    E_MS_REQ_SET_NEW_PERIOD_STREAM_PIDS,/* user request to select next streams. If mpd has multiperiod with different adaptation set order.*/
    E_MS_REQ_GET_DIAGNOSTIC_INFO,  /* Represent to fetch MS diagnostic information. */
    E_MS_REQ_TAG_LAST
} MS_REQUEST_TAG;
#ifdef ENABLE_STREAM_TO_NETWORK
struct MS_VERTICAL_HTTP_REQ_INFO

{
	int cm_connection_id;
	int channel_type;
	NETWORK_PROTOCOL_VERSION protocol_ver;
	int 					   http_callback_identifier;
};
#endif
typedef struct _MS_REQ_OPEN_ITEM
{
    MS_XCON_TYPE       xcon_type;
    ITEM_PARAMS        item_param;
    XCONNECTION        xcon;
} MS_REQ_OPEN_ITEM;

typedef struct _MS_REQ_SET_SPEED
{
    XLONG              speed;
    XCONNECTION        xcon;
} MS_REQ_SET_SPEED;

typedef struct _MS_REQ_SET_POS
{
    MS_POSITION        pos;
    XCONNECTION        xcon;
} MS_REQ_SET_POS;

typedef struct _MS_REQ_SAVE_PDATA
{
    XCONNECTION	 	 xcon;
    unsigned int       	 size;
    XUCHAR    		*p_data;
} MS_REQ_SAVE_PDATA;

typedef struct _MS_REQ_ADD_PMT
{
    XCONNECTION	 	 xcon;
    unsigned int       	 size;
    XUCHAR    		*p_pmt;
    XULONG               pid;
    XULONG               frequency;
} MS_REQ_ADD_PMT;


typedef struct _MS_REQ_CLOSE_ITEM
{
    XCONNECTION    xcon;
} MS_REQ_CLOSE_ITEM;

typedef struct _MS_REQ_ITEM_CONFIG_COMPONENT
{
    XCONNECTION        	              xcon;
    MS_COMPONENT_CONFIG_OPERATION     operation;
    MS_COMPONENT_TYPE  	              component;
    uint32_t                          pid;
    MS_COMPONENT_ENCODING_TYPE        enc_type;
} MS_REQ_ITEM_CONFIG_COMPONENT;

typedef struct _MS_REQ_ITEM_CONTROL_COMPONENT
{
    XCONNECTION         xcon;
    MS_COMPONENT_TYPE   component;
    XBOOL               is_enabled;
} MS_REQ_ITEM_CONTROL_COMPONENT;
typedef struct _MS_REQ_RUN_ITEM
{
    XCONNECTION    xcon;
} MS_REQ_RUN_ITEM;

typedef struct _MS_REQ_STOP_ITEM
{
    XCONNECTION    xcon;
} MS_REQ_STOP_ITEM;

typedef struct _MS_REQ_GET_SPEED
{
    XCONNECTION    xcon;
} MS_REQ_GET_SPEED;

typedef struct _MS_REQ_GET_POS
{
    XCONNECTION    xcon;
    MS_REF_POINT   ref_pos;
} MS_REQ_GET_POS;

typedef struct _MS_REQ_GET_DUR
{
    XCONNECTION    xcon;
}MS_REQ_GET_DUR;


typedef struct _MS_REQ_ADVANCE_FRAMES
{
    XCONNECTION    xcon;
    XBOOL          isForward;
    XULONG         numberOfFrames;
} MS_REQ_ADVANCE_FRAMES;

typedef struct _MS_REQ_PREPARE_ITEM
{
    XCONNECTION    xcon;
    int            level;
    ITEM_PARAMS	   item_param;
} MS_REQ_PREPARE_ITEM;

typedef struct _MS_REQ_FREE_ITEM
{
    XCONNECTION    	xcon;
    int     	level;
} MS_REQ_FREE_ITEM;

typedef struct _MS_REQ_GET_INFO
{
    XCONNECTION xcon;
} MS_REQ_GET_INFO;

typedef struct _MS_REQ_SEND_APP_INFO
{
    XCONNECTION xcon;
    char *request_string;
    XBOOL is_update;
} MS_REQ_SEND_APP_INFO;
typedef struct _MS_REQ_SET_GROWING_STATUS
{
    XCONNECTION xcon;
    XBOOL growing_status;
} MS_REQ_SET_GROWING_STATUS;

typedef struct _MS_REQ_TX_OUTPUT_TIMING_HANDLER_REG_INFO
{
    XCONNECTION xcon;
    MS_TIMING_NOTIFY_FUNC listener_func;
} MS_REQ_TX_OUTPUT_TIMING_HANDLER_REG_INFO;

typedef struct _MS_REQ_TX_OUTPUT_TIMING_HANDLER_UNREG_INFO
{
    XCONNECTION xcon;
} MS_REQ_TX_OUTPUT_TIMING_HANDLER_UNREG_INFO;


typedef struct _MS_REQ_MONITOR
{
    XULONG      monitorId;
} MS_REQ_MONITOR;

typedef struct _MS_REQ_GET_FILE_TRANSFER_INFO
{
    XCONNECTION                	xcon;
    MS_FILE_TRANSFER_INFO_TYPE 	ft_info_type;
} MS_REQ_GET_FILE_TRANSFER_INFO;

typedef struct _MS_REQ_SET_BITRATE
{
    XCONNECTION xcon;
    XULONG             sample_interval_window;
    XULONG             bps_bitrate;
    XULONG    	       granularity_quantum;
} MS_REQ_SET_BITRATE;

typedef struct _MS_REQ_GET_BITRATE
{
    XCONNECTION        xcon;
} MS_REQ_GET_BITRATE;

typedef struct _MS_REQ_HTTP_REQ_INFO
{
    int cm_connection_id;
    int socket_fd;
#ifdef ENABLE_STREAM_TO_NETWORK
    HTTPSERVER_API_Connection_t http_server_conn;
#endif
} MS_REQ_HTTP_REQ_INFO;

typedef struct _MS_REQ_PMT_PROCESSING_DONE
{
    XCONNECTION    xcon;
} MS_REQ_PMT_PROCESSING_DONE;

typedef struct _MS_REQ_MULTICAST_UPDATE
{
    XCONNECTION           xcon;
    MS_MULTICAST_REQUEST* p_data;
} MS_REQ_MULTICAST_UPDATE;

typedef struct _MS_REQ_SWITCH_POINT_DEF
{
    XCONNECTION main_asset;
    unsigned int from_playlist_entry_id;
    unsigned int to_playlist_entry_id;
    XCONNECTION from_xcon;
    XCONNECTION to_xcon;
    MS_SPLICING_TRANSITION_POINT_DEFINITION from_transition_point;
    MS_SPLICING_TRANSITION_POINT_DEFINITION to_transition_point;
    MS_SPLICING_TRANSITION_POINT_DEFINITION main_transition_point;
    MS_SPLICING_TRANSITION_POINT_DEFINITION to_asset_estimated_end_transition_point;
    MS_SPLICING_TRANSITION_POINT_DEFINITION from_asset_estimated_start_transition_point;
} MS_REQ_SWITCH_POINT_DEF ;

#ifdef ENABLE_DYNAMIC
typedef struct _MS_REQ_CANCEL_SWITCH_POINT_DEF
{
    uint32_t from_playlist_entry_id ;
    uint32_t to_playlist_entry_id ;
} MS_REQ_CANCEL_SWITCH_POINT_DEF;

typedef struct _MS_REQUEST_HALT
{
    MS_SPLICING_HALT_CALLBACK   halt_callback;
    const void                  *p_private_data ;
    ITEM_PARAMS                 item_params;
} MS_REQ_HALT;

typedef struct _MS_REQUEST_RESUME
{
    ITEM_PARAMS         item_params;
} MS_REQ_RESUME;

typedef struct _MS_REQ_SUBSTITUTION_RESET
{
    XCONNECTION main_asset;
} MS_REQ_SUBSTITUTION_RESET;

typedef struct _MS_REQ_IS_SWITCH_POINT_DEF_TOO_LATE
{
    XCONNECTION                     main_asset;
    uint32_t                         from_playlist_entry_id;
    uint32_t                         to_playlist_entry_id;
    MS_SHREC_POSITION_MSEC          shrec_msec_position;
    MS_SHREC_POSITION_PACKET_NUM    shrec_packet_number;
    MS_SPLICING_IS_TOO_LATE_CALLBACK callback;
} MS_REQ_IS_SWITCH_POINT_DEF_TOO_LATE;

typedef struct _MS_REQ_SET_START_LIVE_IN_SUBST_PARAMS
{
    uint32_t                         starting_subst_entry_id;
    XBOOL                            is_start_subst_offset_valid;
    XI64                             shrec_msec_position;
}  MS_REQ_SET_START_LIVE_IN_SUBST_PARAMS;
#endif

typedef struct _MS_REQ_TRANSCODING_PAT_PMT
{
  XCONNECTION xconnection;
} MS_REQ_TRANSCODING_PAT_PMT;

typedef struct _MS_REQ_NOTIFY_CLIENT_REQ_STATUS
{
    void  *cookie;
    MS_STATUS status;
} MS_REQ_NOTIFY_CLIENT_REQ_STATUS;

typedef struct _MS_REQ_NOTIFY_CLIENT_XCON_STATUS
{
  XCONNECTION xcon;
  MS_STATUS status;
} MS_REQ_NOTIFY_CLIENT_XCON_STATUS;

typedef struct _MS_REQ_SET_BOUNDARY
{
	XCONNECTION		xcon;
	XI64			start_offset_in_ms;
	XI64			end_offset_in_ms;

} MS_REQ_SET_BOUNDARY;

typedef struct _MS_REQ_GET_DASH_SEG_TIME
{
    XCONNECTION                 xcon;
    MS_DASH_SEGMENT_TIMELINE    seg_timeline;
} MS_REQ_GET_DASH_SEG_TIME;

typedef struct _MS_REQ_SET_NEW_PERIOD_STREAM_PIDS
{
    XCONNECTION                 xcon;
    MS_DASH_SET_NEW_PERIOD_STREAM_PIDS   pids_info;
} MS_REQ_SET_NEW_PERIOD_STREAM_PIDS;

typedef struct _MS_REQ_GET_DIAGNOSTICS_INFO
{
    XCONNECTION                 xcon;
    MS_DIAGNOSTICS_INFO         diag_info;
} MS_REQ_GET_DIAGNOSTICS_INFO;

#ifdef ENABLE_DYNAMIC
typedef struct _MS_MSG_NFY_SPLICER_EVENT_NOTIFY
{
    XCONNECTION            main_asset_media_connection;
    MS_STATUS              status;
    int32_t                speed;
    MS_SPLICER_EVENT       event_type;
    SYSTEMTIME_TIMEDATE    systemtime;
    uint32_t               milliseconds;

    uint32_t               cur_displayed_playlist_entry_id;
    XCONNECTION            cur_media_connection;
    xint64_t               position_in_cur_entry;
    xint64_t               abs_main_position_in_entry; /* Absolute position of main content in current entry */

    uint32_t               previous_displayed_play_list_entry_id;
    XCONNECTION            previous_media_connection;
    xint64_t               position_in_prev_entry;

    uint32_t               from_playlist_entry_id_too_late;
    uint32_t               to_playlist_entry_id_too_late;
} MS_MSG_NFY_SPLICER_EVENT_NOTIFY;

typedef struct _MS_MSG_NFY_HALTED
{
    MS_STATUS                   status;
    MS_SPLICING_HALT_CALLBACK   halt_callback;
    const void                  *p_private_data ;
} MS_MSG_NFY_HALTED;

typedef struct _MS_MSG_NFY_IS_SWITCH_DEF_TOO_LATE
{
    uint32_t                            from_playlist_entry_id_too_late;
    uint32_t                            to_playlist_entry_id_too_late;
    XBOOL                               is_valid;
    int32_t                             speed;
    MS_STATUS                           status;
    MS_SPLICING_IS_TOO_LATE_CALLBACK    callback;
} MS_MSG_NFY_IS_SWITCH_DEF_TOO_LATE;
#endif

typedef struct _MS_REQUEST
{
    MS_REQUEST_TAG  tag;
#ifdef ENABLE_DYNAMIC
    XCONNECTION h_media_connection;
#endif
    union
    {
    MS_REQ_OPEN_ITEM              open_item;
    MS_REQ_SET_SPEED              set_speed;
    MS_REQ_SET_POS                set_pos;
    MS_REQ_SAVE_PDATA             save_pdata;
    MS_REQ_ADD_PMT                add_pmt;
    MS_REQ_CLOSE_ITEM             close_item;
    MS_REQ_ITEM_CONFIG_COMPONENT  item_config_component;
    MS_REQ_ITEM_CONTROL_COMPONENT item_control_component;
    MS_REQ_RUN_ITEM               run_item;
    MS_REQ_STOP_ITEM              stop_item;
    MS_REQ_FREE_ITEM              free_item;
    MS_REQ_GET_SPEED              get_speed;
    MS_REQ_GET_POS                get_pos;
    MS_REQ_GET_DUR                get_dur;
    MS_REQ_SET_BITRATE            set_bitrate;
    MS_REQ_GET_BITRATE            get_bitrate;
    MS_REQ_ADVANCE_FRAMES         advance_frames;
    MS_REQ_PREPARE_ITEM           prepare_item;
    MS_REQ_GET_INFO               get_info;
    MS_REQ_MONITOR                monitor;
    MS_REQ_GET_FILE_TRANSFER_INFO ft_info;
    MS_REQ_HTTP_REQ_INFO          http_get_request;
    MS_REQ_PMT_PROCESSING_DONE    pmt_processing_done;
    MS_REQ_MULTICAST_UPDATE       update_multicast;
    MS_REQ_TRANSCODING_PAT_PMT    transcoding_pat_pmt;
    MS_REQ_NOTIFY_CLIENT_REQ_STATUS client_req_status;
    MS_REQ_NOTIFY_CLIENT_XCON_STATUS     client_xcon_status;
    MS_REQ_SET_BOUNDARY             set_boundary_info;
    MS_REQ_SEND_APP_INFO cd_app_info;
    MS_REQ_SET_GROWING_STATUS cd_growing_status;
    MS_REQ_TX_OUTPUT_TIMING_HANDLER_REG_INFO tx_output_timing_reg_handler_info;
    MS_REQ_TX_OUTPUT_TIMING_HANDLER_UNREG_INFO tx_output_timing_unreg_handler_info;
    MS_REQ_TRIGGER_REFRESH_STREAM   refresh_stream_params;
    MS_REQ_GET_DASH_SEG_TIME        get_dash_seg_timeline;
    MS_REQ_SET_NEW_PERIOD_STREAM_PIDS       new_period_stream_pids;
    MS_REQ_GET_DIAGNOSTICS_INFO     get_diagnostic_info;
#ifdef ENABLE_DYNAMIC
    MS_REQ_SWITCH_POINT_DEF                 switch_point_def ;
    MS_REQ_SUBSTITUTION_RESET               substitution_reset ;
    MS_REQ_CANCEL_SWITCH_POINT_DEF          cancel_switch_point_def;
    MS_REQ_HALT                             halt;
    MS_REQ_RESUME                           resume;
    MS_REQ_IS_SWITCH_POINT_DEF_TOO_LATE     is_switch_point_def_too_late;
    MS_REQ_SET_START_LIVE_IN_SUBST_PARAMS   set_start_live_params ;
#endif

    }params;
} MS_REQUEST;

/* data types to save monitors requests */
typedef struct _MS_MONITOR_CLIENT
{
    XCONNECTION                 xcon;
    MSNFY_MonitorEvent          callback;
    MS_MONITOR_REQUEST          monitorRequest;
    XULONG                      monitorId;
} MS_MONITOR_CLIENT;

typedef enum _MS_MSG_TYPE
{
    E_MS_MSG_TYPE_INVALID,
    E_MS_MSG_TYPE_NFY_ACTIVITY_RESPONSE,
    E_MS_MSG_TYPE_NFY_MSO,
    E_MS_MSG_TYPE_NFY_SPEED,
    E_MS_MSG_TYPE_NFY_POSITION,
    E_MS_MSG_TYPE_NFY_DURATION,
    E_MS_MSG_TYPE_NFY_FRAMES_ADVANCED,
    E_MS_MSG_TYPE_NFY_SPLICER_EVENT_NOTIFY,
    E_MS_MSG_TYPE_NFY_HALTED,
    E_MS_MSG_TYPE_NFY_IS_SWITCH_POINT_DEF_TOO_LATE,
    E_MS_MSG_TYPE_NFY_SEGMENTED_DOWNLOAD_TRUNCATE_DONE,
    E_MS_MSG_TYPE_NFY_NEW_CLIENT,
    E_MS_MSG_TYPE_NFY_PLAYLIST_REQUEST,
    E_MS_MSG_TYPE_NFY_PLAYLIST_SEND_COMPLETE,
    E_MS_MSG_TYPE_NFY_TRANSCODED_TIMING,
    E_MS_MSG_TYPE_NFY_NEXT_SUBLICENSE,
    E_MS_MSG_TYPE_LAST
} MS_MSG_TYPE;

#ifdef ENABLE_DYNAMIC
typedef struct _MS_MSG
{
    MS_MSG_TYPE         type;
    XCONNECTION         h_media_connection;
    union
    {
    MS_MSG_NFY_SPLICER_EVENT_NOTIFY             nfy_splicer_event;
    MS_MSG_NFY_HALTED                           nfy_halted;
    MS_MSG_NFY_IS_SWITCH_DEF_TOO_LATE           nfy_is_switch_point_def_too_late;
    } u;
} MS_MSG;
#endif



class MS_MOR
{

public:

    static MS_STATUS Init(void);

    static MS_STATUS Term(void);

    static void OpenItem(XCONNECTION	     xcon,
			 MS_XCON_TYPE        xconType,
			 const char	    *itemExtInfo);

    static void PrepareItem (XCONNECTION xcon, const char *itemExtInfo);

    static void RunItem (XCONNECTION xcon);

    static void StopItem(XCONNECTION	xcon);

    static void FreeItem(XCONNECTION	xcon, const char *item_ext_info);

    static void CloseItem(XCONNECTION	xcon);

    static MS_STATUS ItemConfigComponent (
	XCONNECTION        	              xcon,
	MS_COMPONENT_CONFIG_OPERATION     operation,
	MS_COMPONENT_TYPE  	              component,
	MS_COMPONENT_ENCODING_TYPE        encType);

    static MS_STATUS ItemConfigComponentEx (
	XCONNECTION        	              xcon,
	MS_COMPONENT_CONFIG_OPERATION     operation,
	MS_COMPONENT_TYPE  	              component,
	MS_COMPONENT_PARAMS_BAG          *p_component_params_bag);

    static MS_STATUS ItemControlComponent (XCONNECTION         xcon,
					   XBOOL               isEnabled,
					   MS_COMPONENT_TYPE   component);

    static MS_STATUS StoreRecordingPrivateData (
	XCONNECTION		 xcon,
	XULONG 		 size,
	const void 	         *data);

    static MS_STATUS  AddPmtToRecordedFile(XCONNECTION  		 xcon,
					   MS_ADD_PMT_TO_STREAM_INFO    *p_pmt_info,
					   unsigned int 		 frequency_in_milli);

    static void GetXConInfo(XCONNECTION     xcon);

    static void SetSpeed(XCONNECTION	xcon,
			 XLONG		speed);

    static void GetSpeed(XCONNECTION     xcon);

    static void SetPosition(XCONNECTION	    xcon,
			    MS_POSITION	    position);

    static void GetPosition(XCONNECTION  xcon);

	static void GetPosition(XCONNECTION	  xcon,
			    MS_REF_POINT ref_point);

    static void GetDashSegTime(XCONNECTION  xcon,
                MS_DASH_SEGMENT_TIMELINE *seg_timeline);

    static void GetDiagnosticsInfo(XCONNECTION  xcon,
                MS_DIAGNOSTICS_INFO *ms_diag_info);

    static void SetUCNewPeriodStreamPids(XCONNECTION	xcon,
                MS_DASH_SET_NEW_PERIOD_STREAM_PIDS *pids_info);

    static MS_STATUS SendAppInfo(XCONNECTION  xcon,
		          const char *app_info,
		          XBOOL is_update);

    static MS_STATUS SetGrowingStatus(XCONNECTION  xcon,
		          XBOOL growing_status);
    static MS_STATUS GetDuration(XCONNECTION xcon);

    static void SetBitrate(XCONNECTION     xcon,
			   XULONG      	   sample_interval_window_milli,
			   XULONG 	   bps_bit_rate,
			   XULONG    	   granularity_quantum);

    static void GetBitrate(XCONNECTION     xcon);

    static void AdvanceFrames(XCONNECTION    xcon,
			      XBOOL          isForward,
			      XULONG         numberOfFrames);

    static MS_STATUS CreateItemMonitor (XCONNECTION           xcon,
					MSNFY_MonitorEvent    callback,
					MS_MONITOR_REQUEST   *pMonitorRequest,
					XULONG               *pMonitorId);

    static void StartItemMonitor (XULONG             monitorId);

    static void StopItemMonitor (XULONG             monitorId);

    static MS_STATUS DestroyItemMonitor (XULONG             monitorId);

    static void GetFileTransferInfo(XCONNECTION                xcon,
				    MS_FILE_TRANSFER_INFO_TYPE request_type);

    static void PmtProcessingComplete(XCONNECTION xcon);

    static void UpdateMulticastAddresses (XCONNECTION           xcon,
					  MS_MULTICAST_ACTION   action,
					  MS_MULTICAST_ADDR*    group_addr_array,
					  unsigned int          addr_array_size,
					  unsigned short        port);

    static MS_STATUS RegisterNfyState(MSNFY_State   func);

    static MS_STATUS RegisterNfyConfigComponent(MSNFY_ConfigComponent func);

    static MS_STATUS RegisterNfyControlComponent(MSNFY_ControlComponent func);

    static MS_STATUS RegisterNfySpeed(MSNFY_Speed    func);

    static MS_STATUS RegisterNfyPosition(MSNFY_Position   func);

    static MS_STATUS RegisterNfySignedPosition(MSNFY_SignedPosition   func);

    static MS_STATUS RegisterNfyRefreshStream(MSNFY_RefreshStream   func);

    static MS_STATUS RegisterNfyBitRate(MSNFY_BitRate    func);

    static MS_STATUS RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func);

    static MS_STATUS RegisterNfyXConInfo(MSNFY_XConInfo  func);

    static MS_STATUS RegisterNfyPrivateData(MSNFY_PrivateData   func);

    static MS_STATUS RegisterNfyPrivateDataex(MSNFY_PrivateDataEx   func);

    static MS_STATUS RegisterNfyEOF(MSNFY_EOF   func);

    static MS_STATUS RegisterNfyItemEvent(MSNFY_ItemEvent   func);

    static MS_STATUS RegisterNfyFileTransferInfo(MSNFY_FileTransferInfo   func);

    static MS_STATUS PDL_RegisterNfyState(MSNFY_State   func);

    static MS_STATUS PDL_RegisterNfyConfigComponent(MSNFY_ConfigComponent func);

    static MS_STATUS PDL_RegisterNfyControlComponent(MSNFY_ControlComponent func);

    static MS_STATUS PDL_RegisterNfySpeed(MSNFY_Speed    func);

    static MS_STATUS PDL_RegisterNfyPosition(MSNFY_Position   func);

    static MS_STATUS PDL_RegisterNfyBitRate(MSNFY_BitRate    func);

    static MS_STATUS PDL_RegisterNfyFramesAdvanced(MSNFY_FramesAdvanced  func);

    static MS_STATUS PDL_RegisterNfyXConInfo(MSNFY_XConInfo  func);

    static MS_STATUS PDL_RegisterNfyPrivateData(MSNFY_PrivateData   func);

    static MS_STATUS PDL_RegisterNfyPrivateDataex(MSNFY_PrivateDataEx   func);

    static MS_STATUS PDL_RegisterNfyEOF(MSNFY_EOF   func);

    static MS_STATUS PDL_RegisterNfyItemEvent(MSNFY_ItemEvent   func);

    static MS_STATUS PDL_RegisterNfyFileTransferInfo(MSNFY_FileTransferInfo   func);

    static MS_STATUS RegisterNfyPmtProcessingComplete(MSNFY_PmtProcessingComplete   func);

    static MS_STATUS RegisterNfyMultcast(MSNFY_Multicast    func);

    static MS_STATUS RegisterNfyDuration(MSNFY_Duration func);

    static MS_STATUS RegisterUserContentComponentsNfy(MSNFY_UserContentComponents   func);

    static MS_STATUS RegisterUCNewPeriodStreamComponentsNfy(MSNFY_UserContentComponents   func);

    static MS_STATUS RegisterUserContentDashSegTimelineNfy(MSNFY_DashSegTimeline    func);

    static MS_STATUS RegisterDiagnosticInfoNfy(MSNFY_DiagnosticInfo  func);

    static MS_STATUS RegisterEncryptDataBlob(MS_EncryptDataBlob   func);

    static MS_STATUS RegisterNfyPmtToAddIsReady(MSNFY_PmtToAddIsReady   func);

    static void OverrideNfySpeed(MSNFY_Speed    func);

    static void RestoreNfySpeed(void);

    static void OverrideNfyPosition(MSNFY_Position   func);

    static void RestoreNfyPosition(void);

    static void OverrideNfyState(MSNFY_State   func);

    static void RestoreNfyState(void);

    static void OverrideNfyControlComponent(MSNFY_ControlComponent   func);

    static void RestoreNfyControlComponent(void);

    static void OverrideNfyConfigComponent(MSNFY_ConfigComponent   func);

    static void RestoreNfyConfigComponent(void);

#ifdef ENABLE_DYNAMIC
    static MS_STATUS SwitchPointDef(XCONNECTION main_asset,
                        MS_SPLICING_SWITCH_DEFINITION *p_switch_point_def);

    static MS_STATUS IsSwitchPointDefTooLate(
                                XCONNECTION                      main_asset,
                                uint32_t                         from_playlist_entry_id,
                                uint32_t                         to_playlist_entry_id,
                                MS_SHREC_POSITION_MSEC           shrec_msec_position,
                                MS_SHREC_POSITION_PACKET_NUM     shrec_packet_number,
                                MS_SPLICING_IS_TOO_LATE_CALLBACK callback);

    static MS_STATUS CancelSwitchPointDef( XCONNECTION main_asset,
                                        uint32_t from_playlist_entry_id,
                                        uint32_t to_playlist_entry_id);

    static MS_STATUS SubstitutionReset(XCONNECTION main_asset);

    static MS_STATUS Halt(XCONNECTION main_asset,
                          MS_SPLICING_HALT_CALLBACK halt_callback,
                          const void *p_private_data);

    static MS_STATUS Resume(XCONNECTION main_asset);

    static MS_STATUS RegisterSpliceEventsNfy(MSNFY_SpliceEventsMessages   func);

    static MS_STATUS SetStartLiveInSubstitionParameters(
                                    XCONNECTION             main_asset_mcon,
                                    uint32_t                starting_subst_entry_id,
                                    XBOOL                   is_start_subst_offset_valid,
                                    MS_SHREC_POSITION_MSEC  shrec_msec_position);
#endif

#ifdef ENABLE_STREAM_TO_NETWORK
    static MS_STATUS RegisterNetworkClientListener(MS_NETWORK_CLIENT_LISTENER listener);
#endif /*ENABLE_STREAM_TO_NETWORK*/

    static MS_STATUS NotifyNetworkClientRequestStatus(void * cookie, MS_STATUS status);

    static MS_STATUS NotifyNetworkClientConnectionStatus(XCONNECTION xcon, MS_STATUS  status);

    static MS_STATUS RegisterGetPatPmtCb(MSCB_GetPatPmt func);

    static MS_STATUS SetPatAndPmtHandle(XCONNECTION xcon);

	static void SetVirtualBoundaries(XCONNECTION xconn, XULONG start_position, XULONG end_position);

    static void HandleSetContentPATandPMT(XCONNECTION xcon);

#ifdef ENABLE_TRANSCODING
    static MS_STATUS RegisterTranscodeOutputTimingHandler(XCONNECTION xconn, MS_TIMING_NOTIFY_FUNC pfn_transcode_timing);

    static MS_STATUS UnregisterTranscodeOutputTimingHandler(XCONNECTION xconn);

    static void RetrieveTranscodeOutputTimingHandler(XCONNECTION xconn, MS_TIMING_NOTIFY_FUNC *pfn_transcode_timing);

    /* Registering & unregistering the listener for seek during transcode streaming */
    static MS_STATUS RegisterTranscodeSeekHandler(XCONNECTION xconn, MS_TRANSCODE_SEEK_NOTIFY_FUNC pfn_nfy_seek);

    static MS_STATUS UnRegisterTranscodeSeekHandler(XCONNECTION xconn);
#endif

    static void TriggerRefreshStream(XCONNECTION xcon, MS_COMPONENT_TYPE comp_type);

private:

static MSNFY_UserContentComponents  NfyUcComponents;
static MSNFY_State             		NfyState;
static MSNFY_State                  OrigNfyState;
static MSNFY_ConfigComponent   		NfyConfigComponent;
static MSNFY_ConfigComponent        OrigNfyConfigComponent;
static MSNFY_ControlComponent  		NfyControlComponent;
static MSNFY_ControlComponent       OrigNfyControlComponent;
static MSNFY_Speed             		NfySpeed;
static MSNFY_Speed                  OrigNfySpeed;
static MSNFY_Position          		NfyPosition;
static MSNFY_SignedPosition		NfySignedPosition;
static MSNFY_Position               OrigNfyPosition;
static MSNFY_Duration          		NfyDuration;
static MSNFY_BitRate           		NfyBitRate;
static MSNFY_FramesAdvanced    		NfyFramesAdvanced;
static MSNFY_XConInfo          		NfyXConInfo;
static MSNFY_PrivateData       		NfyPrivateData;
static MSNFY_PrivateDataEx     NfyPrivateDataEx;
static MSNFY_EOF               		NfyEof;
static MSNFY_ItemEvent         		NfyItemEvent;
static MSNFY_FileTransferInfo  		NfyFileTransferInfo;
static MSNFY_PmtProcessingComplete 	NfyPmtProcessingComplete;
static MSNFY_Multicast                  NfyMulticastUpdated;
static MSNFY_SpliceEventsMessages       NfySpliceEvents;
static MS_EncryptDataBlob 		EncryptDataBlobCB;
static MSNFY_PmtToAddIsReady            PmtToAddIsReadyCB;
static MSNFY_RefreshStream      NfyRefreshStream;
static MSNFY_DashSegTimeline      NfySegmentTimeline;
static MSNFY_UserContentComponents      NfyNewPeriodStreamComponent;
static MSNFY_DiagnosticInfo        NfyMSDiagnosticInfo;

#ifdef MULTI_CLIENT_PATCH
/* registered notification functions */
static MSNFY_State             PDL_NfyState;
static MSNFY_ConfigComponent   PDL_NfyConfigComponent;
static MSNFY_ControlComponent  PDL_NfyControlComponent;
static MSNFY_Speed             PDL_NfySpeed;
static MSNFY_Position          PDL_NfyPosition;
static MSNFY_BitRate           PDL_NfyBitRate;
static MSNFY_FramesAdvanced    PDL_NfyFramesAdvanced;
static MSNFY_XConInfo          PDL_NfyXConInfo;
static MSNFY_PrivateData       PDL_NfyPrivateData;
static MSNFY_EOF               PDL_NfyEof;
static MSNFY_ItemEvent         PDL_NfyItemEvent;
static MSNFY_FileTransferInfo  PDL_NfyFileTransferInfo;
#endif /* MULTI_CLIENT_PATCH */

/* semaphore used to synchronize access to Private Data Saving */
static void *PrivateDataSem;

/* semaphore used to synchronize generating monitor IDs on monitors creation */
static void *MonitorsDatabaseSem;

/* static storage for keeping pmt data,
   until it is passed onto metadata*/
static XUCHAR PmtData[MAX_PMT_SIZE];

/* flag if user is blocked or not */
static XBOOL  IsLocked;

/* return status for blocked user function */
static MS_STATUS MSGlobalStat;
static MS_STATUS MSAppInfoStat;

/* data structures to keep monitors requests */
static MS_MONITOR_CLIENT MonitorClients[MAX_MONITOR_CLIENTS];

#ifdef ENABLE_STREAM_TO_NETWORK
/* The below variables store the URL prefices that are used for various kinds of streaming */
/* static storage for keeping app info,
   until it is passed onto netdest*/
static char AppInfo[MS_MAX_APP_INFO_LEN];
static char TranscodingUri[MAX_HTTP_PATH_PREFIX] ;
static  uint16_t  TranscodingPort;
static char TransferUri[MAX_HTTP_PATH_PREFIX] ;
static uint16_t  TransferPort;
static	char StreamingPath[MAX_HTTP_PATH_PREFIX];
static	char StreamToHorizontalClientPath[MAX_HTTP_PATH_PREFIX];
static	uint16_t StreamingPort;
/* semaphore used to synchronize access to App Info Saving */
static void *AppInfoSem;

#endif


#ifdef HIJACK_ABR
/* needed in porder to disable ABR behaviour when there is no active abr live connection
   should be remove after hijack is not needed any more */
static XBOOL IsInAbrLive;
#endif

#ifdef MS_TEST_HOOKS_ENABLED
    static int 		ms_test_should_hijack_playback;
    static int 		ms_test_enable_av;
    static int          ms_test_con_type_to_hijack;
    static XLONG        VideoPidForTestApp;
    static XLONG        AudioPidForTestApp;
    static int          ms_test_should_hijack_recording;
    static int          ms_test_should_override_pids;
    static int          ms_test_video_pid_override;
    static int          ms_test_audio_pid_override;
    static int ms_test_should_hijack_this_set_speed;
#endif /*MS_TEST_HOOKS_ENABLED*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void APIEventMgrCallback(EVENTMGR_NFY_DATA nfy_data);
#ifdef ENABLE_DYNAMIC
static void APIFrontEndCallback(FRONTEND_NFY_DATA nfy_data);
#endif
static void HandleOpenItem(_in_ MS_REQ_OPEN_ITEM *p_open_item);
static void HandlePrepareItem(_in_ MS_REQ_PREPARE_ITEM *p_prepare_item);
static void HandleGetInfo(_in_ MS_REQ_GET_INFO *p_get_info);
static void HandleCloseItem(_in_ MS_REQ_CLOSE_ITEM *p_close_item);
static void HandleItemConfigComponent(
    _in_ MS_REQ_ITEM_CONFIG_COMPONENT *p_item_config_component);
static MS_STATUS HandleItemConfigComponentForPlayback(
    ITEM                          *p_this,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type);
static MS_STATUS HandleItemConfigComponentForPlaybackFromNet(
    ITEM                          *p_item,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type);
static MS_STATUS HandleItemConfigComponentForVOD(
    ITEM                          *p_this,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type);

static MS_STATUS HandleItemConfigComponentForUserContent(
    ITEM                          *p_this,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type);
static MS_STATUS HandleItemConfigComponentForSmoothStreaming(
    ITEM                          *p_this,
    MS_COMPONENT_CONFIG_OPERATION  operation,
    MS_COMPONENT_TYPE              component,
    uint32_t                       pid,
    MS_COMPONENT_ENCODING_TYPE     enc_type);

static void HandleItemControlComponent(
    _in_ MS_REQ_ITEM_CONTROL_COMPONENT *p_item_control_component);
static void HandleRunItem(_in_ MS_REQ_RUN_ITEM *p_run_item);
static void HandleStopItem(_in_ MS_REQ_STOP_ITEM *p_stop_item);
static void HandleFreeItem(_in_ MS_REQ_FREE_ITEM *p_free_item);
static void HandleSetSpeed(_in_ MS_REQ_SET_SPEED *p_set_speed);
static void HandleSetBoundary(_in_ MS_REQ_SET_BOUNDARY *p_set_boundary);
static void HandleGetSpeed(_in_ MS_REQ_GET_SPEED *p_get_speed);
static void HandleSetPosition(_in_ MS_REQ_SET_POS *p_set_pos);
static void HandleGetPosition(_in_ MS_REQ_GET_POS *p_get_pos);
static void HandleGetDuration(_in_ MS_REQ_GET_DUR *p_get_dur);
static void HandleSetBitRate(_in_ MS_REQ_SET_BITRATE *p_set_bitrate);
static void HandleGetBitRate(_in_ MS_REQ_GET_BITRATE *p_get_bitrate);
static void HandleSavePrivateData(_in_ MS_REQ_SAVE_PDATA *p_save_pdata);
static void HandleAddPmtToRecordedFile(_in_ MS_REQ_ADD_PMT *p_add_pmt);
static void HandleAdvanceFrames(_in_ MS_REQ_ADVANCE_FRAMES *p_advance_frames);
static void HandleStartMonitor(_in_ MS_REQ_MONITOR *p_monitor);
static void HandleStopMonitor(_in_ MS_REQ_MONITOR *p_monitor);
static void HandleGetFileTransferInfo(
    _in_ MS_REQ_GET_FILE_TRANSFER_INFO *p_get_ft_info);
static void HandlePmtProcessingComplete (
    _in_ MS_REQ_PMT_PROCESSING_DONE *p_pmt_processing_done);
static void HandleUpdateMulticast (
    _in_ MS_REQ_MULTICAST_UPDATE *p_update_multicast);

#ifdef ENABLE_DYNAMIC
static void HandleSwitchPointDef(_in_ MS_REQ_SWITCH_POINT_DEF *p_switch_point_def_params);

static void HandleCancelSwitchPointDef(XCONNECTION main_asset_xcon,
                                        uint32_t from_playlist_entry_id,
                                        uint32_t to_playlist_entry_id);

static void HandleIsSwitchPointDefTooLate(
                          XCONNECTION                      main_asset,
                          uint32_t                         from_playlist_entry_id,
                          uint32_t                         to_playlist_entry_id,
                          MS_SHREC_POSITION_MSEC           shrec_msec_position,
                          MS_SHREC_POSITION_PACKET_NUM     shrec_packet_number,
                          MS_SPLICING_IS_TOO_LATE_CALLBACK callback);

static void HandleSubstitutionReset (_in_ XCONNECTION xcon);

static void HandleHalt(XCONNECTION main_asset_xcon,
                           MS_SPLICING_HALT_CALLBACK halt_callback,
                           _in_ ITEM_PARAMS *p_params,
                           _in_ const void *p_private_data);

static void HandleResume(XCONNECTION main_asset_xcon,
                          _in_ ITEM_PARAMS *p_params);

static void HandleSetStartLiveInSubstParams(
                        XCONNECTION         main_asset,
                        uint32_t            starting_subst_entry_id,
                        XBOOL               is_start_subst_offset_valid,
                        XI64                shrec_msec_position);

static void IsSwitchPointDefTooLateCB(XCONNECTION main_asset_mcon,
                        uint32_t   from_playlist_entry_id,
                        uint32_t   to_playlist_entry_id,
                        MS_STATUS  status,
                        int32_t    speed,
                        XBOOL      is_valid);
#endif

static void HandleTriggerRefreshStream(_in_ MS_REQ_TRIGGER_REFRESH_STREAM *p_stream_refresh_params);

static void HandleGetDashSegTime(_in_ MS_REQ_GET_DASH_SEG_TIME *p_dash_seg_time_params);

static void HandleSetNewPeriodStreamPids(_in_ MS_REQ_SET_NEW_PERIOD_STREAM_PIDS *p_new_period_stream_pids);

static void HandleGetDiagnosticsInfo(_in_ MS_REQ_GET_DIAGNOSTICS_INFO *p_ms_diag_info_params);

static MS_STATUS CheckSupportOfXconType(MS_XCON_TYPE xcon_type);

#ifdef ENABLE_DYNAMIC
static void SplicerConnectionResumed(
    _in_ SPLICER            *p_this,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ ITEM_PARAMS        *p_out_params,
    _in_ MS_STATUS          result);
static void SplicerConnectionHalted(
    _in_ SPLICER            *p_splicer,
    _in_ XCONNECTION       xcon,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);
static  void SplicerHandleResumeWithItemParams(
    _in_ SPLICER      *p_splicer,
    _in_ XCONNECTION   xcon,
    _in_ ITEM_PARAMS  *p_params,
    _in_ MS_STATUS     result);
static void PrepareRunPlaybackActionListByItemParams(
    _out_ ITEM_ACTION_LIST *p_action_list,
    _in_  ITEM_PARAMS  *p_params);
#endif
static void ItemPrepared(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemPreparedLevel2(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemPreparedLevel3(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

static void ComponentConfigured(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ComponentUnconfigured(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);
static void ComponentEnabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ComponentDisabled(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

static void ItemRunning(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void RunStreamToNetCallback(
	_in_ ITEM             *p_item,
	_in_ ITEM_ACTION_LIST *p_action_list,
	_in_ ITEM_PARAMS      *p_out_params,
	_in_ MS_STATUS         result);
static void ItemStopped(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);
static void  ItemFreed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);

static void ItemSpeedSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

static void ItemBoundarySet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

static void ItemPositionSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemBitRateSet(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemBitRateNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemSpeedNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
/* this is called when MS is to notify only +ve value of position to shim i.e when GetPosition() is called at MS */
static void ItemPositionNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
/* this is called when MS is notifying signed position to shim i.e when GetSignedPosition() is called at MS */
static void ItemSignedPositionNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemDurationNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemInfoReady(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemTriggerRefreshStream(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemDashSegTimeNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemMSDiagnosticInfoNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void PrivateDataSaved(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void PmtAddedToRecordedFile(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemClosed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);
static void SessionClosed(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ MS_STATUS         result);
static void FileTransferInfoNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void PmtProcessingCompleteNfy(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
static void ItemMulticastUpdated(
    _in_ ITEM             *p_item,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);

static void TranscodedContentPatPmtSet(  _in_ ITEM             *p_item,
					 _in_ ITEM_ACTION_LIST *p_action_list,
					 _in_ ITEM_PARAMS      *p_out_params,
					 _in_ MS_STATUS         result);

  /* callback function. see ITEM_GET_PAT_PMT_CBITEM_GET_PAT_PMT_CB prototype  */
static MS_STATUS ExtractPatPmtFromHandleCallbackforMOR(	 _in_ int                    handle,
							 _out_ char*pat_data,
							 _in_out_ XULONG*pat_section_size,
							 _out_ char*pmt_data,
							 _in_out_ XULONG*pmt_section_size);

static void TranscodingXHNStatusSent(  _in_ ITEM *p_item,
											  _in_ ITEM_ACTION_LIST *p_action_list,
											  _in_ ITEM_PARAMS  *p_out_params,
											  _in_ MS_STATUS  result);

static bool IsSpecialHNError(_in_ MS_STATUS ms_status_to_be_sent);

static MS_STATUS ConvertMSStatusToHNStatus(_in_ MS_STATUS ms_status_to_be_sent, _out_ uint32_t *hn_status);


static void DeletePatPmtHandleCallbackforMOR( _in_ int            handle);

static void MsAPIFrontEndCallback(FRONTEND_NFY_DATA nfy_data);

static void SendNfyState(_in_ XCONNECTION   xcon,
			       _in_ MS_STATUS     status,
			       _in_ MS_ITEM_STATE new_state);
static void SendNfyConfigComponent(_in_ XCONNECTION                   xcon,
				    _in_ MS_COMPONENT_CONFIG_OPERATION operation,
				    _in_ MS_COMPONENT_TYPE             component,
				    _in_ MS_STATUS                     status);
static void SendNfyControlComponent(_in_ XCONNECTION            xcon,
				     _in_ XBOOL                  is_enabled,
				     _in_ MS_COMPONENT_TYPE      component,
				     _in_ MS_STATUS              status);
static void SendNfyPosition(_in_ XCONNECTION     xcon,
			    _in_ XBOOL           is_set,
			    _in_ MS_STATUS       status,
			    _in_ XULONG	       new_position);
static void SendNfyDashSegTime(_in_ XCONNECTION  xcon,
                _in_ MS_DASH_SEGMENT_TIMELINE	 dash_seg_timeline);
static void SendNfyMSDiagnosticInfo(_in_ XCONNECTION            xcon,
                                              _in_ MS_DIAGNOSTICS_INFO    ms_diag_info);
static void SendNfySignedPosition(_in_ XCONNECTION     xcon,
			    _in_ XBOOL           is_set,
			    _in_ MS_STATUS       status,
			    _in_ XLONG	       new_position);
static void SendNfyDuration(_in_ XCONNECTION     xcon,
			    _in_ MS_STATUS       status,
			    _in_ XULONG	       duration);
static void SendNfySpeed(_in_ XCONNECTION     xcon,
			       _in_ XBOOL           is_set,
			       _in_ MS_STATUS       status,
			       _in_ XLONG	    speed);
static void SendNfyBitRate(_in_ XCONNECTION     xcon,
			    _in_ XBOOL           is_set,
			    _in_ MS_STATUS       status,
			    _in_ XULONG	         pbs_bitrate);
static void SendNfyFramesAdvanced(_in_ XCONNECTION     xcon,
				   _in_ MS_STATUS       status);
static void SendNfyXConInfo(_in_ XCONNECTION     	xcon,
				  _in_ MS_STATUS       	status,
				  _in_ unsigned char          packet_size);
static void SendFinishedSavingPrivateData(_in_ XCONNECTION    xcon,
					   _in_ MS_STATUS      ms_status);

static void FinishedAddingPMTToRecording(_in_ XCONNECTION   xcon,
					     _in_ MS_STATUS     status);
static void SendNfyPrivateData( _in_ XCONNECTION     	 	 xcon,
				 _in_ MS_XCON_TYPE               xcon_type,
				 _in_ ITEM_EVENT        	*p_event,
				 _in_ MS_PRIVATE_DATA_TYPE 	 private_data_type);
static void SendNfyEOF(_in_ XCONNECTION    xcon,
			_in_ XBOOL          is_eof);
static void SendNfyItemEvent(_in_ XCONNECTION          xcon,
			      _in_ const MS_ITEM_EVENT *p_event);

static void SendNfyItemMonitor(_in_ XCONNECTION          xcon,
				_in_ MSNFY_MonitorEvent   callback,
				_in_ XULONG               monitor_id,
				_in_ MS_STATUS            ms_status,
				_in_ const MS_ITEM_EVENT *p_event);

static void SendNfyFileTransferInfo(
    _in_ XCONNECTION             xcon,
    _in_ MS_STATUS               status,
    _in_ const MS_FILE_TRANSFER_INFO *p_ft_info);

static void SendNfyPmtProcessingComplete(_in_ XCONNECTION   xcon,
					  _in_ MS_STATUS     status);

static void SendNfyMulticast(_in_ XCONNECTION           xcon,
			     _in_ MS_STATUS             status,
			     _in_ MS_MULTICAST_REQUEST* p_request);

static void SendNfyTriggerRefreshStream(
                    _in_ XCONNECTION xcon,
                    _in_ MS_COMPONENT_TYPE comp_type,
                    _in_ MS_STATUS status);


#ifdef ENABLE_STREAM_TO_NETWORK
static void SendNfyNetworkListener(HTTPSERVER_API_Connection_t connection, void * cookie);

static void HandleNetworkClientReqStatus(void *cookie, MS_STATUS status_to_be_sent);

static void HandleNetworkClientXconStatus(XCONNECTION xcon, MS_STATUS status_to_be_sent);

static void CleanupNetRequests(_in_ ITEM           *p_item);

static void UpdateNetRequestsForProcessing(_in_ ITEM *p_item, _out_ ITEM_PARAMS  *p_params);

#endif /*ENABLE_STREAM_TO_NETWORK*/

static void ItemEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event);

static void ParseParams(
    _in_ const char    *p_params_string,
    _in_ ITEM_PARAMS   *p_params,
    _in_ char          *src_buf);

static void ParseEncryptionType(
    _in_ const char    *p_params_string,
    _in_ MS_CONTENT_ENCRYPTION_TYPE   *p_encryption_type);

#if defined (ENABLE_STREAM_TO_NETWORK) || defined (ENABLE_TRANSCODING)
static void ParseHttpClientParams(
    _in_ const char    *p_params_string,
    _in_ ITEM_PARAMS   *p_params,
    _out_ NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY**  p_p_associated_client_request);
#endif

#if defined (ENABLE_STREAM_TO_NETWORK) || defined (ENABLE_STREAM_FROM_NETWORK)
	static void ParseMGWParams(
		_in_ const char    *p_params_string,
		_in_ ITEM_PARAMS   *p_params,
		_in_ char          *src_buf);
#endif

#ifdef MS_ENABLE_DRM_WITH_CRYPTO_DMA
static void ParseDrmParams(_in_ const char    *p_params_string,
			   _in_ ITEM_PARAMS   *p_params);
#endif

static void ParsePrepareLevel(_in_ const char    *p_params_string,
			       _in_ int          *p_level);

static void ParseVideoEncoding(
    _in_ const MS_COMPONENT_ENCODING_TYPE enc_type,
    _in_ ITEM_PARAMS *p_item_params);

static MS_STATUS GetNextVal(_in_  const char 	 *extra_params,
			     _in_  const char 	 *var,
			     _out_ const char 	**p_val,
			     _out_ unsigned int  *p_val_len);

static const char *SkipWhitespace(_in_ const char *string_begin);

static void ParseNetParams( _in_ ITEM_PARAMS 		*p_params,
				  _in_ const char       *p_params_string,
				  _in_ char        	*src_buf);

static MS_STATUS ParseNetSrcs(_in_ const char		*item_ext_info,
			       _in_ MS_NET_SRC_TYPE 	 type,
			       _out_ MS_NET_SRC 	*p_netsrcs,
			       _in_out_ int        	*p_num_netsrcs);

static MS_STATUS ParseIpAndPort(_in_ const char        *p_begin,
				 _in_ unsigned int       len,
				 _out_ char      	*ip_address,
				 _out_ unsigned short 	*p_port_num);


static void ConvertHexStringToXI64(_in_ const char    *p_begin,
				    _in_ unsigned int   len,
				    _out_ char        **p_end,
				    _out_ XI64         *p_val64);

static void GenerateUniqueMonitorID(_in_  XUCHAR  monitor_index,
				     _out_ XULONG *p_handle);

static void RemoveAllMonitors(_in_ XCONNECTION     xcon,
			       _in_ ITEM           *p_item);


#if defined(MS_ENABLE_PLAY_FROM_NON_TS) || defined(ENABLE_SMOOTH_STREAMING)
static void SendNfyMsUcComponents( _in_ XCONNECTION                 xcon,
                                    _in_ MS_NOTIFY_TAG message_tag,
				    _in_ MS_STATUS                   status,
				    _in_ MS_USER_CONTENT_COMPONENTS  *p_components);
#endif

static void SendNfyRecordingPmtBlobReady(_in_ XCONNECTION   xcon,
				      _in_ MS_STATUS     status);

/* this function is only compiled in debug version */
#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
static const char* ItemStateToString(_in_ MS_ITEM_STATE state);

static const char* FileTransferInfoRequestTypeToString(
    _in_ MS_FILE_TRANSFER_INFO_TYPE ft_info_type);

static XBOOL IsMonitorRequestValid(_in_ MS_MONITOR_REQUEST   *pMonitorRequest);

static const char *ClientNfyTypeToString(_in_ MS_NOTIFY_TAG nfy_type);

static const char *ItemEventTypeToString(_in_ MS_ITEM_EVENT_TYPE evt_type);

#ifdef ENABLE_DYNAMIC
static const char* SplicerEventTypeToString(MS_SPLICING_EVENT splicer_event);
#endif
#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */

#ifdef ENABLE_STREAM_TO_NETWORK
static MS_STATUS ParseHttpRequest( _in_ HTTPSERVER_API_Connection_t http_server_conn,
				      _out_ MS_VERTICAL_HTTP_REQ_INFO *p_request_info);

static void HttpRequestCallback(HTTPSERVER_API_Connection_t connection,
			    HTTPSERVER_API_CB_STATUS_t cb_status,
			    HTTPSERVER_API_UserData_t user_data);
static void HttpRequestCallbackDone(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ ITEM_PARAMS      *p_out_params,
				     _in_ MS_STATUS         result);

static MS_STATUS InitialiseHTTPServer(void);

static MS_STATUS GetTranscodingConfigValues(uint16_t *port, char *buffer, size_t max_length);

static MS_STATUS GetSideloadingTransferConfigValues(uint16_t *port, char *buffer, size_t max_length);
  static MS_STATUS GetStreamingConfigValues(uint16_t *port,char *buffer, size_t max_length);
  static MS_STATUS GetStreamToHorizontalClientConfigValues(uint16_t *port, char *buffer, size_t max_length);

static void DoGetRequestTransitionActions( _in_ ITEM*           p_item,
										 _in_ ITEM_PARAMS*    p_item_params);

static void HttpRequestCallbackConnectionStopped(_in_ ITEM             *p_item,
													 _in_ ITEM_ACTION_LIST *p_action_list,
													 _in_ MS_STATUS         result);

  /* This callback is called by HTTPSERVER on receiving a request from horizontal client. */
  static void HorizontalClientHttpRequestCallback(HTTPSERVER_API_Connection_t connection,
					     HTTPSERVER_API_CB_STATUS_t cb_status,
					     HTTPSERVER_API_UserData_t user_data);

  static void HandleHorizontalClientHttpRequestCallback(_in_ int 			  *p_socket_fd,
						   _in_ HTTPSERVER_API_Connection_t *p_http_server_conn);

static void HorizontalClientUpdateRequestState(_in_ ITEM  *p_item,
												   _in_ const char* request_type,
												   _in_ NET_REQUEST_STATE request_state);

static void HorizontalClientHandlePendingGetRequest(_in_ ITEM  *p_item);

static void DoHeadRequestAction( _in_ ITEM*           p_item,
								 _in_ ITEM_PARAMS*    p_item_params);
static void HandleHttpRequestCallback(   _in_ int *p_socket_fd,
						     _in_ HTTPSERVER_API_Connection_t *p_http_server_conn);
static void HandleSendAppInfo(_in_ MS_REQ_SEND_APP_INFO *p_app_info);
static void HandleSetGrowingStatus(_in_ MS_REQ_SET_GROWING_STATUS *p_growing_status);
static void SendAppInfoCallback(_in_ ITEM *p_item, _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS      *p_out_params,
    _in_ MS_STATUS         result);
#endif /*ENABLE_STREAM_TO_NETWORK*/

#ifdef ENABLE_TRANSCODING
static void HandleRegisterTranscoderOutputTimingHandler(XCONNECTION xconn, MS_TIMING_NOTIFY_FUNC listener_func);

static void HandleUnregisterTranscoderOutputTimingHandler(XCONNECTION xconn);
#endif

static void SetGrowingStatusCallback( _in_ ITEM *p_item,
                                      _in_ ITEM_ACTION_LIST *p_action_list,
                                      _in_ ITEM_PARAMS      *p_out_params,
                                      _in_ MS_STATUS         result);

   /************************************************************
     Splicer callbacks
**************************************************************/
#ifdef ENABLE_DYNAMIC
static void StopRunLiveCallback(
    _in_ SPLICER    *p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ MS_STATUS    result);

static void StartRunLiveCallback(
    _in_ SPLICER*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST *p_action_list,
    _in_ ITEM_PARAMS *p_out_params,
    _in_ MS_STATUS result);

static void SplicerLiveEventCallback(
    _in_ SPLICER *p_this,
    _in_ ITEM *p_item,
    _in_ XCONNECTION xcon,
    _in_ ITEM_EVENT *p_event);

static void SplicerEventCallback(
    _in_ SPLICER *p_this,
    _in_ ITEM *p_item,
    _in_ XCONNECTION xcon,
    _in_ ITEM_EVENT *p_event);

static void SplicerPreparedCallback(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result);

static void SplicerClosedCallback(
    _in_ SPLICER	    *p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST   *p_action_list,
    _in_ MS_STATUS	    result);

static void SplicerRunning(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result);

static void SplicerPositionSetCallback(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result);

static void HandleSpliceEventsNotification(SPLICER_EVENT_NOTIFICATION_PARAMETERS * p_notification_params);

static void SplicerPositionNfy(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result);

static void SplicerComponentEnabled(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result);

static void SplicerComponentDisabled(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ MS_STATUS			result);


static void SplicerStopped(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ MS_STATUS			result);

static void SplicerComponentConfigured(
    _in_ SPLICER			*p_splicer,
    _in_ XCONNECTION        xcon,
    _in_ ITEM_ACTION_LIST	*p_action_list,
    _in_ ITEM_PARAMS		*p_out_params,
    _in_ MS_STATUS			result);

static void SplicerComponentUnconfigured( _in_ SPLICER		  *p_splicer,
					  _in_ XCONNECTION        xcon,
					  _in_ ITEM_ACTION_LIST	  *p_action_list,
					  _in_ MS_STATUS	  result);



/*****************************************************************************\
  Splicer related functions
\*****************************************************************************/
static void SetMSSpliceEventMessage(MS_SPLICING_EVENT_MESSAGE *p_splice_event_message,
                                    XCONNECTION h_media_connection,
                                    const NFY_SPLICER_EVENT_NOTIFY *p_nfy_splicer_event);

static void PrintMsSplicingEventCurrEntry(MS_SPLICING_EVENT_MESSAGE *p_splicing_event);
static void PrintMsSplicingEventPrevEntry(MS_SPLICING_EVENT_MESSAGE *p_splicing_event);
static void PrintMsSplicingEventMessage(MS_SPLICING_EVENT_MESSAGE *p_splicing_event);

static MS_SPLICING_EVENT Convert2MSSplicingEventType(MS_SPLICER_EVENT splicer_event);

static SYSTEM_STATUS Convert2MSSplicingStatus(MS_STATUS ms_stat);

static void CopyMsmSwichDefToSplicerSwitchDef(const MS_REQ_SWITCH_POINT_DEF *p_msm_switch_def,
                                              SPLICER_SWITCH_POINT_DEFINITION *p_splicer_switch_def);

static void CopyMsmTrasitionPointToSplicerTransitionPoint(const MS_SPLICING_TRANSITION_POINT_DEFINITION *p_msm_trans_point,
                                                          SPLICER_TRANSITION_POINT_DEFINITION *p_splicer_trans_point);

#endif /*ENABLE_DYNAMIC*/
/*****************************************************************************/

#ifdef MS_TEST_HOOKS_ENABLED
static void HijackConnectionIfNeeded(MS_XCON_TYPE *p_xcon_type,
				     char **p_extra_params);
static XBOOL HijackSetSpeedIfNeeded(XCONNECTION     xcon,
				    XLONG          speed);
#endif


};
};
#endif /* MS_MOR_HPP */
