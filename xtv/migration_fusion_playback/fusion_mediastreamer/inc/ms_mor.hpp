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
#ifdef ENABLE_STREAM_TO_NETWORK /* ENABLE_EVOLUTION_TRANSCODING */
#include "httpserver_api.h"
#include "net_requests_mgr.hpp"
#endif /* ENABLE_STREAM_TO_NETWORK */ /* ENABLEEVOLUTION_TRANSCODING */

extern "C"
{
#include "xtvtypes.h"
#include "ms.h"
#include "frontend_server.h"
#include "ms_splicing.h"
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
    MS_STATUS              status; 
    int32_t                speed; 
    MS_SPLICER_EVENT       event_type; 

    uint32_t               cur_displayed_playlist_entry_id; 
    XCONNECTION            cur_media_connection; 
    XI64                   position_in_cur_entry; 

    uint32_t               previous_displayed_play_list_entry_id; 
    XCONNECTION            previous_media_connection; 
    XI64                   position_in_prev_entry; 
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
    E_MS_REQ_SUBSTITUION_RESET,      /* user requset to reset substitution session */
    E_MS_REQ_HTTP_GET_REQUEST,
    E_MS_REQ_PMT_PROCESSINS_DONE,
    E_MS_REQ_UPDATE_MULTICAST,
    E_MS_REQ_TRANSCODING_HTTP_GET,
	E_MS_REQ_TRANSCODING_PAT_PMT,    /* user request to set transcoded content pat and pmt */
    E_MS_REQ_TAG_LAST
} MS_REQUEST_TAG;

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
    MS_TRANSITION_POINT_DEFINITION from_transition_point;
    MS_TRANSITION_POINT_DEFINITION to_transition_point;
    MS_TRANSITION_POINT_DEFINITION main_transition_point;
} MS_REQ_SWITCH_POINT_DEF ; 

typedef struct _MS_REQ_SUBSTITUTION_RESET 
{
    XCONNECTION main_asset; 
} MS_REQ_SUBSTITUTION_RESET ; 


typedef struct _MS_REQUEST
{
    MS_REQUEST_TAG  tag;
    union
    {
	MS_REQ_OPEN_ITEM      	      open_item;
	MS_REQ_SET_SPEED      	      set_speed;
	MS_REQ_SET_POS        	      set_pos;
	MS_REQ_SAVE_PDATA     	      save_pdata;
	MS_REQ_ADD_PMT                add_pmt;
	MS_REQ_CLOSE_ITEM    	      close_item;
	MS_REQ_ITEM_CONFIG_COMPONENT  item_config_component;
	MS_REQ_ITEM_CONTROL_COMPONENT item_control_component;
	MS_REQ_RUN_ITEM       	      run_item;
	MS_REQ_STOP_ITEM       	      stop_item;
	MS_REQ_FREE_ITEM       	      free_item;
	MS_REQ_GET_SPEED      	      get_speed;
	MS_REQ_GET_POS        	      get_pos;
	MS_REQ_GET_DUR                get_dur;
	MS_REQ_SET_BITRATE            set_bitrate;
	MS_REQ_GET_BITRATE            get_bitrate;
	MS_REQ_ADVANCE_FRAMES 	      advance_frames;
	MS_REQ_PREPARE_ITEM 	      prepare_item;
	MS_REQ_GET_INFO	      	      get_info;
	MS_REQ_MONITOR                monitor;
	MS_REQ_GET_FILE_TRANSFER_INFO ft_info;
	MS_REQ_HTTP_REQ_INFO          http_get_request;
	MS_REQ_PMT_PROCESSING_DONE    pmt_processing_done;
        MS_REQ_MULTICAST_UPDATE       update_multicast;
	MS_REQ_SWITCH_POINT_DEF       switch_point_def ;
        MS_REQ_SUBSTITUTION_RESET     substitution_reset ;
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

    static MS_STATUS SwitchPointDef(XCONNECTION main_asset, 
				    unsigned int from_playlist_entry_id,
				    unsigned int to_playlist_entry_id, 
				    XCONNECTION from_xcon,
				    XCONNECTION to_xcon,
				    MS_TRANSITION_POINT_DEFINITION from_transition_point, 
				    MS_TRANSITION_POINT_DEFINITION to_transition_point, 
				    MS_TRANSITION_POINT_DEFINITION main_transition_point); 

    static MS_STATUS SubstitutionReset(XCONNECTION main_asset);
    static MS_STATUS RegisterSpliceEventsNfy(MSNFY_SpliceEventsMessages   func); 
#ifdef ENABLE_STREAM_TO_NETWORK
    static MS_STATUS RegisterNetworkClientListener(MS_NETWORK_CLIENT_LISTENER listener);

    static MS_STATUS NotifyNetworkClientRequestStatus(void * cookie, MS_STATUS status);

    static MS_STATUS NotifyNetworkClientConnectionStatus(XCONNECTION xcon, MS_STATUS  status);
#ifdef ENABLE_EVOLUTION_TRANSCODING 
  //TODO : Enable this once the API is defined 
/* 	static MS_STATUS SetContentPATandPMT(XCONNECTION xcon,  */
/* 										 MS_PAT_PMT ms_pat_pmt); */
#endif /*ENABLE_EVOLUTION_TRANSCODING*/ 
#endif /*ENABLE_STREAM_TO_NETWORK*/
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

/* data structures to keep monitors requests */
static MS_MONITOR_CLIENT MonitorClients[MAX_MONITOR_CLIENTS];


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

static void HandleItemControlComponent(
    _in_ MS_REQ_ITEM_CONTROL_COMPONENT *p_item_control_component);
static void HandleRunItem(_in_ MS_REQ_RUN_ITEM *p_run_item);
static void HandleStopItem(_in_ MS_REQ_STOP_ITEM *p_stop_item);
static void HandleFreeItem(_in_ MS_REQ_FREE_ITEM *p_free_item);
static void HandleSetSpeed(_in_ MS_REQ_SET_SPEED *p_set_speed);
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

static void HandleSwitchPointDef(_in_ MS_REQ_SWITCH_POINT_DEF *p_switch_point_def_params); 

static void HandleSubstitutionReset (_in_ XCONNECTION xcon); 

static MS_STATUS CheckSupportOfXconType(MS_XCON_TYPE xcon_type);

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
static void ItemPositionNfy(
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

#ifdef ENABLE_STREAM_TO_NETWORK
static void SendNfyNetworkListener(HTTPSERVER_API_Connection_t connection, void * cookie);
#endif /*ENABLE_STREAM_TO_NETWORK*/

static void ItemEventCallback(
    _in_ ITEM            *p_item,
    _in_ ITEM_EVENT      *p_event);

static void ParseParams(
    _in_ const char    *p_params_string,
    _in_ ITEM_PARAMS   *p_params,
    _in_ char          *src_buf);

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

#ifdef MS_ENABLE_PLAY_FROM_NON_TS
static void SendNfyMsUcComponents( _in_ XCONNECTION                 xcon,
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

#endif /* XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE */ 

#ifdef ENABLE_STREAM_TO_NETWORK
static void HandleHttpRequestCallback(_in_ int *cm_connection_id,
				       _in_ int *p_socket_fd);
static void HttpRequestCallbackDone(_in_ ITEM             *p_item,
				     _in_ ITEM_ACTION_LIST *p_action_list,
				     _in_ ITEM_PARAMS      *p_out_params,
				     _in_ MS_STATUS         result);

static MS_STATUS InitialiseHTTPServer(void);

static MS_STATUS GetTranscodingConfigValues(uint16_t *port, char *buffer, size_t max_length);

  /* This callback is called by HTTPSERVER when receiving a TRANSCODING request from horizontal client. */
  static void TranscodingHttpRequestCallback(HTTPSERVER_API_Connection_t connection,
					     HTTPSERVER_API_CB_STATUS_t cb_status,
					     HTTPSERVER_API_UserData_t user_data);

  static void HandleTranscodingHttpRequestCallback(_in_ int 			  *p_socket_fd,
						   _in_ HTTPSERVER_API_Connection_t *p_http_server_conn);


#endif /*ENABLE_STREAM_TO_NETWORK*/ 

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


static void MsTransitionPointToSplicerTransitionPoint(_in_ MS_TRANSITION_POINT_DEFINITION *p_ms_point, 
						       _out_ SPLICER_TRANSITION_POINT_DEFINITION *p_splicer_point);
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
