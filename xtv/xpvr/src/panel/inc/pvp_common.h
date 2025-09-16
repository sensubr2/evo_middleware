/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: The common panel include file

  ===========================================================================
  VSS file:    $Workfile: PvP_common.h $    $Revision: 11 $
  VSS last change:    $Author: Ymirsky $    $Date: 6/29/04 5:48p $    $Modtime: 6/23/04 8:27a $

\*****************************************************************************/

#ifndef _PVP_COMMON_H_
#define _PVP_COMMON_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "pscser_common.h"
#include "meta_def.h"
#include "meta_srv.h"
#include "pvr_panel.h"
#include "xdevman_xtv.h"
#include "pvr_common.h"
#include "pvr_type2str.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Panel specific def's */
#define MAX_TUNERS				MW_MAX_TUNERS
#define PANEL_MAX_NOTIFY		5

#define CON_ENTRY_INVALID	0xffff			  /* Represents an invalid connection entry */
#define TUNER_ID_INVALID	(0xFFFFFFFF)

/* Metadata variable definitions */
#define PSC_APP_ID				"PSC_DATA"    /*SARA: don't change value without checking with Eric about previous recordings.*/
#define PSC_REVIEW_BUFFER_ID	"PSC_RB_DATA" /*SARA: don't change value without checking with Eric about previous recordings.*/
#define PSC_CONTENT_INFO		"PSC_CONTENT_INFO" /*SARA: don't change value without checking with Eric about previous recordings.*/
#define PSC_PR_INFO		"PSC_PR_INFO" /*Used to store parental rating data in MDI. Don't change this value*/
#define PSC_FP_INFO		"PSC_FP_INFO" /*Used to store finger printing data in MDI. Don't change this value*/

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS /* Trec is not supporting tags yet */


#define PANEL_OFFSET_GET_TAG 0
#define PANEL_OFFSET_SET_TAG XMW_OFFSET_TAG_DEFAULT
#define PANEL_OFFSET_UNSOLICITED_TAG 1

#define PANEL_SPEED_GET_TAG 0
#define PANEL_SPEED_SET_TAG XMW_OFFSET_TAG_DEFAULT
#define PANEL_SPEED_UNSOLICITED_TAG 1

#else

#define PANEL_OFFSET_GET_TAG 0xFFFFFFFE
#define PANEL_OFFSET_SET_TAG 0xFFFFFFFD
#define PANEL_OFFSET_UNSOLICITED_TAG XMW_OFFSET_TAG_DEFAULT

#define PANEL_SPEED_GET_TAG 0xFFFFFFFE
#define PANEL_SPEED_SET_TAG 0xFFFFFFFD
#define PANEL_SPEED_UNSOLICITED_TAG XMW_SPEED_TAG_DEFAULT

#endif

#define PANEL_MSG_EOF_POSITION(msg)			(msg)->info.l[1]
											  /* internal eof payload packaging */
/* MSCQ511435:patch because of merging into an old XTV6 (1.0.9) */
#ifndef XFILE_FULL_PATH_NAME_MAX_LEN
#define XFILE_FULL_PATH_NAME_MAX_LEN (12)
#endif




/*****************************************************************************\
  Types definition
\*****************************************************************************/

typedef enum PANEL_GET_POSITION_TYPE_		/* whether or not XMW_CONN_GetPosition
											   may return an async answer */
{
	PANEL_GET_POSITION_UNDEFINED = 0,
	PANEL_GET_POSITION_SYNC,
	PANEL_GET_POSITION_ASYNC
} PANEL_GET_POSITION_TYPE;

typedef enum PANEL_EVENT_
{
	PANEL_EVENT_USER_CONFIGURE = 1,
	PANEL_EVENT_USER_ALLOW_RUN,
	PANEL_EVENT_USER_STOP,
	PANEL_EVENT_USER_ALLOW_RELEASE,
	PANEL_EVENT_CONNECTED_OK,
	PANEL_EVENT_CONNECTED_WARN,
	PANEL_EVENT_CONNECTED_FATAL,
	PANEL_EVENT_CONNECTED_PENDING,
	PANEL_EVENT_RUN_OK,
	PANEL_EVENT_RUN_WARN,
	PANEL_EVENT_RUN_FATAL,
	PANEL_EVENT_RUN_OKAY_TO_RESUME,
	PANEL_EVENT_STOP_OK,
	PANEL_EVENT_STOP_FATAL,		/* The Stop request had a Fatal error */
	PANEL_EVENT_STOP_UNSOLICITED_WARN,
	PANEL_EVENT_STOP_UNSOLICITED_FATAL,
    PANEL_EVENT_STOP_NEED_RESET,
	PANEL_EVENT_DISCONNECTED_OK,
	PANEL_EVENT_DISCONNECTED_WARN,
	PANEL_EVENT_DISCONNECTED_FATAL,
	PANEL_EVENT_MDI_CLOSED,
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
	PANEL_EVENT_RECONFIGURE
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
	/*PANEL_EVENT_LAST*/
} PANEL_EVENT;

typedef enum PANEL_STATE_ {
	PANEL_STATE_IDLE = 100,		/* To make sure that it is not confused with the event enum */
	PANEL_STATE_CONNECTED,
	PANEL_STATE_CONNECTING,
	PANEL_STATE_ACTIVATING,
	PANEL_STATE_ACTIVE,
	PANEL_STATE_SUSPENDED_CONFIGURE,	/* caused by a configure problem */
	PANEL_STATE_SUSPENDED_RUN,			/* caused by a run problem */
	PANEL_STATE_PENDING,
	PANEL_STATE_STOPPING,
	PANEL_STATE_WAIT_USER_RELEASE,
	PANEL_STATE_DISCONNECTING,
	PANEL_STATE_RESETING,
#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
	PANEL_STATE_RECONFIGURE,
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
	PANEL_STATE_LAST			/* enum last value */
} PANEL_STATE;

/* Connection entry type */

typedef struct PANEL_PLAY_SPECIFIC_
{
	XLONG				requested_speed;			/* requested speed */
	XDURATION			requested_offset;			/* requested offset */
	XPOSITION_OFFSET	requested_offset_type;		/* requested offset type */

	XDURATION			current_offset;				/* The current offset for async systems */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XDURATION           end_offset;
#endif
	XLONG				current_speed;				/* The current speed for async systems */

	XBOOL				current_offset_valid;		/* whether or not the currnet offset is valid */
	XBOOL				current_speed_valid;		/* whether or not the currnet speed is valid */

	XBOOL				pending_get_position;		/* Whether or not a get offset is on the way, for async systems*/

	XUSHORT				speed_requests_counter;
	XUSHORT				position_requests_counter;

	META_PACKET_NUM		new_ev_meta_packet;			/* last metadata packet number reported for E_PSC_NOTIFY_INTERNAL_REACHED_NEW_EVENT */
	META_TIME			new_ev_meta_offset;			/* last offset reported for E_PSC_NOTIFY_INTERNAL_REACHED_NEW_EVENT */

	XLONG				timer_started;				/* Flag to differenate if the timer for position monitoring started or not */
	XBOOL				monitoring_enabled;			/* Current playback position to be monitored */


} PANEL_PLAY_SPECIFIC;

typedef struct PANEL_VOD_PLAY_SPECIFIC_
{
	XLONG				requested_speed;			/* requested speed */
	XDURATION			requested_offset;			/* requested offset */
	XPOSITION_OFFSET	requested_offset_type;		/* requested offset type */

	XDURATION			current_offset;				/* The current offset for async systems */
	XLONG				current_speed;				/* The current speed for async systems */

	XBOOL				current_offset_valid;		/* whether or not the currnet offset is valid */
	XBOOL				current_speed_valid;		/* whether or not the currnet speed is valid */

	XBOOL				pending_get_position;		/* Whether or not a get offset is on the way, for async systems*/

	XUSHORT				speed_requests_counter;
	XUSHORT				position_requests_counter;

} PANEL_VOD_PLAY_SPECIFIC;


#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT

typedef struct PANEL_TRANSCODE_SPECIFIC_
{
	XDURATION			current_offset;				/* The current offset for async systems */
	XBOOL		is_partial_transcoding;
	XDURATION	start_offset_in_ms;
	XDURATION	end_offset_in_ms;

#if 0
	XBOOL				current_offset_valid;		/* whether or not the currnet offset is valid */

	XBOOL				pending_get_position;		/* Whether or not a get offset is on the way, for async systems*/

#endif
} PANEL_TRANSCODE_SPECIFIC;

#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT

typedef struct PANEL_TRANSFER_SPECIFIC_
{
	XULONG	byte_offset;
	XULONG 	current_offset;
	XBOOL current_offset_valid;
	XUSHORT				position_requests_counter;
	XULONG 	stop_reason;
}PANEL_TRANSFER_SPECIFIC;

#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT

typedef struct PANEL_CSTREAMING_SPECIFIC_
{
    XULONG      stop_reason;
    XBOOL       is_partial_streaming;
    XDURATION   start_offset_in_ms;
    XDURATION   end_offset_in_ms;
    XBOOL       is_growing;
} PANEL_CSTREAMING_SPECIFIC;

#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT

typedef struct PANEL_HTTPPLAY_SPECIFIC_
{
    XULONG      session_handle;
    XULONG      stop_reason;
    XLONG       current_speed;
    XLONG       requested_speed;
    XUSHORT     speed_requests_counter;

} PANEL_HTTPPLAY_SPECIFIC;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
typedef struct PANEL_LIVETOHORIZONTAL_SPECIFIC_
{
    XULONG  stop_reason;
} PANEL_LIVETOHORIZONTAL_SPECIFIC;

typedef struct PANEL_PLAYHTTP_SPECIFIC_
{
    XULONG stop_reason;
    XBOOL is_partial_streaming;
    XDURATION start_offset_in_ms;
    XDURATION end_offset_in_ms;
    XBOOL is_growing;
    META_PACKET_NUM new_ev_meta_packet;
    META_TIME new_ev_meta_offset;
    XDURATION requested_offset;
    XPOSITION_OFFSET requested_offset_type;
    XDURATION current_offset;
    XBOOL current_offset_valid;
    XUSHORT position_requests_counter;
    XLONG requested_speed;
    XUSHORT speed_requests_counter;
    XLONG current_speed;
    XBOOL current_speed_valid;
}PANEL_PLAYHTTP_SPECIFIC;

#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
typedef struct PANEL_PLAYTOHORIZONTAL_NOTRANSCODING_
{
    XULONG  stop_reason;
} PANEL_PLAYTOHORIZONTAL_NOTRANSCODING;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
typedef struct PANEL_PLAYTOHORIZONTALRB_NOTRANSCODING_
{
    XULONG  stop_reason;
} PANEL_PLAYTOHORIZONTALRB_NOTRANSCODING;
#endif

#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
typedef struct PANEL_ABRCONTENT_SPECIFIC_
{
	XBOOL				is_ip_live;					/* is it an Ip connection or not */
	XULONG 	stop_reason;
	XLONG				requested_speed;			/* requested speed */
	XDURATION			requested_offset;			/* requested offset */
	XPOSITION_OFFSET	requested_offset_type;		/* requested offset type */

	XDURATION			current_offset;				/* The current offset for async systems */
	XLONG				current_speed;				/* The current speed for async systems */
	XULONG				current_duration;				/* The current speed for async systems */

	XBOOL				current_offset_valid;		/* whether or not the currnet offset is valid */
	XBOOL				current_speed_valid;		/* whether or not the currnet speed is valid */
	XBOOL				current_duration_valid;		/* whether or not the currnet duration is valid */

	XBOOL				pending_get_position;		/* Whether or not a get offset is on the way, for async systems*/

	XUSHORT				speed_requests_counter;
	XUSHORT				position_requests_counter;

	XBOOL				set_speed_offset_valid;			/* For Ip Live we need to set speed only during configure*/
	XBOOL 				is_uplive;

} PANEL_ABRCONTENT_SPECIFIC;
#endif
typedef struct PANEL_FP_INFO_
{
    XUCHAR ofp_active;
    XUCHAR region_data[OFP_REGION_DATA_LENGTH];
    XUCHAR text_length;
    XUCHAR text[MAX_TEXT_LENGTH]; /* first byte of text */
} PANEL_FP_INFO;

typedef struct PANEL_RECORD_SPECIFIC_
{
	/* Event related */

	PANEL_EVENT_STATUS event_current_status;				/* Indicates the last known status of the availability of the event */

	XBOOL			   event_current_event_info_available;	/* Validity of eventCurrentEventInfo */
	PANEL_EVENT_INFO   event_current_event_info;			/* The event info visible to the client */
	XBOOL			   event_current_linked_info_available; /* validity of eventCurrentLinkedInfoAvailable*/
	PANEL_EVENT_INFO   event_current_linked_info;			/* The linked info visible to the client */

	XBOOL              event_new_event_arriving;		/* In the process of receiving a new event */
	XLOCATOR_EVENT	   event_new_locator;				/* The newly arrived event locator */
	XBOOL			   event_new_linked_info_available; /* Validity of eventNewLinkedInfo */
	PANEL_EVENT_INFO   event_new_linked_info;			/* The new arrived linked info */

	PSC_BOOKMARK  		metadata_save_type;				/* used for saving metadata info */
	XULONG			   metadata_save_info;				/*   during errors */
	XBOOL			   metadata_save_valid;				/* is the info saved, valid */

	/* data for Remux overflow feature */
	XUCHAR			   file_name[XFILE_FULL_PATH_NAME_MAX_LEN]; /* file name on which to start record */
	XBOOL              is_mdi_closed;                   /* after Remux overflow, did MDI files close yet */
	XBOOL              is_remux_solved;                 /* after Remux overflow, did MW notify XCONN_RUN_RESULT_OKAY_TO_RESUME */
	XBOOL 			   is_connct_recvd;	    /* Is PANEL_EVENT_CONNECTED_OK msg recvd*/
	XBOOL			 	is_stop_requested;

	#ifdef XTV_WAIT_FOR_MDI_CLOSE_CALLBACK
	XBOOL              is_free_cb_received;
	#endif

	#ifdef XTVSER_FEATURE_BDL
	XBOOL is_BDL;
	#endif
    XUCHAR             event_rating;
    XBOOL              is_pr_valid;
    XBOOL              is_fp_valid;
    PANEL_FP_INFO            fp_info;
} PANEL_RECORD_SPECIFIC;

typedef struct	PANEL_LIVE_SPECIFIC_
{
	XBOOL				is_ip_live;					/* is it an Ip connection or not */
	XLONG				requested_speed;			/* requested speed */
	XDURATION			requested_offset;			/* requested offset */
	XPOSITION_OFFSET	requested_offset_type;		/* requested offset type */

	XDURATION			current_offset; 			/* The current offset for async systems */
	XLONG				current_speed;				/* The current speed for async systems */

    XBOOL				current_offset_valid;		/* whether or not the currnet offset is valid */
    XBOOL				current_speed_valid;		/* whether or not the currnet speed is valid */

    XBOOL				pending_get_position;		/* Whether or not a get offset is on the way, for async systems*/

    XUSHORT 			speed_requests_counter;
    XUSHORT 			position_requests_counter;
	XBOOL				set_speed_offset_valid;			/* For Ip Live we need to set speed only during configure*/
	XBOOL 				is_uplive;
} PANEL_LIVE_SPECIFIC;

typedef struct {
	XCONNECTION			xcon;
	PANEL_XCON_TYPE		con_type;

	XCONNID				con_id;
	PANEL_STATE			state;

	XULONG				Tuner_num;

    XLOCATOR            src_locator; /* added in order to check same ts when finding xconn to share tuner with */

	XBOOL				in_use;

	XRECORD_REASON		last_stream_err;

    META_CONTEXT        meta_context_handle;  /* metadata context handle, stored for metadata access.*/
	XBOOL				meta_context_handle_valid; /* Indicates whether the meta context is valid */

    XTIME				actual_start_time;	/* most recent time of receiving record started notification from OTV */
    XTIME				actual_end_time;	/* most recent time of receiving record closed notification from OTV */

	XBOOL				allow_run;
	XBOOL				allow_release;
	XBOOL				has_been_active;
	XBOOL				has_been_connected;

	XSTOP_MODE			stop_mode;

	union specific_
	{
		PANEL_RECORD_SPECIFIC	record;
		PANEL_PLAY_SPECIFIC		play;
		PANEL_VOD_PLAY_SPECIFIC VODPlay;
		PANEL_LIVE_SPECIFIC		live;
#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
		PANEL_TRANSCODE_SPECIFIC transcode;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
		PANEL_TRANSFER_SPECIFIC transfer;
#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
		PANEL_CSTREAMING_SPECIFIC cstreaming;
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
     	PANEL_HTTPPLAY_SPECIFIC httpplay;
#endif
#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
		PANEL_ABRCONTENT_SPECIFIC abrcontent;
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PANEL_LIVETOHORIZONTAL_SPECIFIC livetohorizontal;
    PANEL_PLAYHTTP_SPECIFIC playhttp;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
    PANEL_PLAYTOHORIZONTAL_NOTRANSCODING playtohorizontal;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
    PANEL_PLAYTOHORIZONTALRB_NOTRANSCODING ltohrb_notc;
#endif
	} specific;

} PANEL_CON;

typedef void PANEL_EVENT_DATA;

extern PANEL_CON cons[PANEL_MAX_XCONNECTIONS];
extern XTIME     invalid_time;

/* content info dbag version */
#define CONTENT_INFO_DBAG_VERSION_1 1

/* content info current version of the dbag */
#define CONTENT_INFO_DBAG_CURRENT_VERSION CONTENT_INFO_DBAG_VERSION_1

/* content info dbags parts tags */
#define CONTENT_INFO_DBAG_CGMS_A_TAG 1

/* content info max size */
#define CONTENT_INFO_DBAG_MAX_SIZE 20


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif /* _PVP_COMMON_H_ */
