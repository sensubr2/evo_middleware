/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: PVR part of XTT037 interface for XTV Services
\*****************************************************************************/

#ifndef _X37_PVR_H_
#define _X37_PVR_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvtypes.h"  /* general type information */
#include "x37_common.h"  /* Common 37 API definitions */
#include "tv_core.h"  /*  The middleware vendor provides tv_core.h to define the structures used for storing private data. */
#include "xtvser_comp_ids.h"   /* component ids to be used in error codes generation */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************/
/* maximum number of DTUNE requests */
#define XPVR_MAX_DTUNE_HANDLES 2
/** @addtogroup xtv_error_codes */
/* @{ */
/* values up to 20 are reserved for general errors in xtvtypes.h */
#define XSTATUS_NO_NEW_REC            ((XSTATUS)22)   /*!< @brief The function failed because there wasn't a new entry available in a data structure. */
#define XSTATUS_CONNECTION_IS_USED    ((XSTATUS)28) /*!< @brief The function failed because it attempts to use a connection path which is currently used*/
#define XSTATUS_CONNECTION_ISNT_USED  ((XSTATUS)29) /*!< @brief The function failed because it attempts to use a connection which is invalid. */
#define XSTATUS_XTV_NOT_ENTITLED      ((XSTATUS)37) /*!< @brief The function failed because the viewer is not entitled to use XTV Services*/
#define XSTATUS_DISK_FAIL             ((XSTATUS)39) /*!< @brief The function failed because of disk failurs. */
#define XSTATUS_TUNER_CONFLICT  	  ((XSTATUS)56)      /*!< @brief   The request cannot be handled, due to lack of available tuners. */
#define XSTATUS_OK_TUNER_CHANGED 	  ((XSTATUS)57)     /*!< @brief   The live viewing has switched tuners due to a live viewing request for the
														same service as the current live viewing with different strategy.  */
#define XSTATUS_OK_NO_RETUNE     	  ((XSTATUS)58)     /*!< @brief   A live viewing request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be
														executed using the current live viewing tuner. */
#define XSTATUS_OK_TUNER_DEFERRED     ((XSTATUS)59)  /*!< @brief   A live viewing request with the strategy #F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE
														could not be executed immediately due to lack of available tuners. The request
												 		remains in a "waiting" state until it can be fulfilled. */
#define XSTATUS_PROGRAM_CANT_PLAY   ((XSTATUS)80)   /*!< @brief The function failed because the entity it referred to cannot be played. */
#define XSTATUS_PROGRAM_CANT_RECORD ((XSTATUS)81)   /*!< @brief The function failed because the entity, it refers to cannot be recorded. */

#define XSTATUS_UNSUPPORTED_STREAM_TYPE    ((XSTATUS)94) /*!< @brief The function failed because it requested an action related to
															a stream type not supported by the STB. */
#define XSTATUS_PVR_NOT_ENABLED		((XSTATUS)96) /*!< @brief The function failed because it requested a PVR functionality not available at the moment. */
#define XSTATUS_RELEASING_RESOURCES ((XSTATUS)97) /* !< @brief The function failed because the relevant jobs acquired resources that are pending release */
#define XSTATUS_RB_FILE_IN_USE  ((XSTATUS)98)  /*!< @brief The function failed because it accessed a RB file which is in use.  */
#define XSTATUS_RECORD_UNKOWN_SERVICE ((XSTATUS)99) /*!< @brief The function failed becoz the core doesn't support the frontend for given service */
/* @} */

/*****************************************************************************/
/** @addtogroup x37_module_error_values */
/* @{ */
/* Module-specific error codes section */

#define PVR_ERR_NOT_RUNNING   X_ERR_CREATE(_PVR_MODULE, XSTATUS_CONNECTION_ISNT_USED, "pvr: connection is not running")

#define XPVR_ERR_RB_FILE_IN_USE   X_ERR_CREATE(_COMP_ID_XPVR, XSTATUS_RB_FILE_IN_USE, "") /*!< @brief PVR function accessed a RB file which
                                                                                        is in use. */
#define XPVR_ERR_UNKOWN_SERVICE   X_ERR_CREATE(_COMP_ID_XPVR, XSTATUS_RECORD_UNKOWN_SERVICE, "") /*!< @brief The function failed bcoz the front end
																						is not avaiable for given service */
/* @} */


/*****************************************************************************/
/* XTV Services notifications section */
/** @addtogroup x37_notify_types */
/* @{ */
#define     E_XPVR_NOTIFY_CREATED_LIVE ((XNOTIFY_TYPE)301) /*!< @brief A live connection was created.
									    @id The live xconnection created
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
#define     E_XPVR_NOTIFY_START_LIVE ((XNOTIFY_TYPE)302) /*!< @brief A live connection started running, or failed to start running.
									    @id The live xconnection started
									    @payload Success or failure reason - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE  */
#define     E_XPVR_NOTIFY_STOP_LIVE ((XNOTIFY_TYPE)303) /*!< @brief A live connection stopped running, either upon client request or due to a failure.
									    @id The live xconnection stopped
									    @payload Success or failure reason - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE  */
#define     E_XPVR_NOTIFY_DESTROYED_LIVE ((XNOTIFY_TYPE)304) /*!< @brief A live connection was destroyed.
									    @id The live xconnection destroyed
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
#define     E_XPVR_NOTIFY_LIVE_SNATCHED ((XNOTIFY_TYPE)305 ) /*!< @brief A live connection was stopped in favor of a higher priority recording.
									    @id No additional information
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
#define     E_XPVR_NOTIFY_END_LIVE ((XNOTIFY_TYPE)306)	     /*!< @brief A live connection should be stopped by the client.
									    @id The live xconnection to be stopped
									    @payload Reason for stopping the live xconnection - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/
#define     E_XPVR_NOTIFY_WARN_LIVE ((XNOTIFY_TYPE)307)	     /*!< @brief  A live viewing connection is currently suspended but the system will continue
										  to retry. #E_XPVR_NOTIFY_START_LIVE will be sent when the connection has recovered.
									    @id The live xconnection that has been suspended.
									    @payload Reason for suspension of the live xconnection - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_TUNE*/


#define    	E_XPVR_NOTIFY_CREATED_RECORD ((XNOTIFY_TYPE)310) /*!< @brief A record connection was created.
									    @id The record xconnection created
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD  */
#define     E_XPVR_NOTIFY_START_RECORD ((XNOTIFY_TYPE)311) /*!< @brief A record connection started running, or failed to start running.
									    @id The record xconnection started or failed to start.
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD  */
#define     E_XPVR_NOTIFY_STOP_RECORD ((XNOTIFY_TYPE)312) /*!< @brief A record connection stopped running, either upon client request or due to a failure.
									    @id The record xconnection stopped
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD    */
#define     E_XPVR_NOTIFY_DESTROYED_RECORD ((XNOTIFY_TYPE)313)    /*!< @brief A record connection was destroyed.
									    @id The record xconnection destroyed
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_RECORD  */


#define     E_XPVR_NOTIFY_CREATED_DTUNE ((XNOTIFY_TYPE)314) /*!< @brief A data tuning connection was created.
									    @id The data tuning xconnection created
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_DTUNE  */
#define     E_XPVR_NOTIFY_START_DTUNE ((XNOTIFY_TYPE)315) /*!< @brief A data tuning connection started running, or failed to start running.
									    @id The data tuning xconnection started
									    @payload Success or failure reason - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_DTUNE  */
#define     E_XPVR_NOTIFY_STOP_DTUNE ((XNOTIFY_TYPE)316) /*!< @brief A data tuning connection stopped running, upon client request.
									    @id The data tuning xconnection stopped
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_DTUNE  */
#define     E_XPVR_NOTIFY_DESTROYED_DTUNE ((XNOTIFY_TYPE)317) /*!< @brief A data tuning connection was destroyed.
									    @id The data tuning xconnection destroyed
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_DTUNE*/
#define     E_XPVR_NOTIFY_DTUNE_SNATCHED ((XNOTIFY_TYPE)318) /*!< @brief A data tuning connection was stopped in favor of a higher priority job.
									    @id The data tuning xconnection which was snatched
									    @payload No additional information
									   	@group #F_XCLIENT_MSG_GROUP_PVR_DTUNE*/
#define     E_XPVR_NOTIFY_WARN_DTUNE ((XNOTIFY_TYPE)319) /*!< @brief A data tuning connection is currently suspended but the system will continue
										  to retry. #E_XPVR_NOTIFY_START_DTUNE will be sent when the connection has recovered.
									    @id The data tuning xconnection that had problems.
									    @payload Reason for warning on the data tuning xconnection - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_DTUNE*/


#define     E_XPVR_NOTIFY_CREATED_PLAY ((XNOTIFY_TYPE)320) /*!< @brief A playback connection was created.
									    @id The playback xconnection created
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
#define     E_XPVR_NOTIFY_START_PLAY ((XNOTIFY_TYPE)321)         /*!< @brief A playback connection started running, or failed to start running.
									    @id The playback xconnection started.
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY    */
#define     E_XPVR_NOTIFY_STOP_PLAY ((XNOTIFY_TYPE)322) /*!< @brief A playback connection stopped running, either upon client request or due to a failure.
									    @id The playback xconnection stopped
									    @payload Success of failure reason - from #XRECORD_REASON enum
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY    */
#define     E_XPVR_NOTIFY_DESTROYED_PLAY ((XNOTIFY_TYPE)323)     /*!< @brief A playback connection was destroyed.
									    @id The playback xconnection destroyed
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
#define		E_XPVR_NOTIFY_SERVER_BUFFER_DEPTH_EXPIRED  ((XNOTIFY_TYPE)324)	/*!< @brief Live pause  has expired due to buffer expiry at server
											@id The live xconnection whose beginning was reached
											@payload No additional information
											@group #F_XCLIENT_MSG_GROUP_PVR_LIVE  */

#define		E_XPVR_NOTIFY_WARN_PLAY ((XNOTIFY_TYPE)325)	/*!< @brief MR-DVR: Playback reached end of buffer due to network bandwidth issue at client side
												@id The playback xconnection whose end was reached
												@payload Failure reason (E_XREC_ERR_IP_HTTP_REQUEST_TIMED_OUT) - from #XRECORD_REASON enum
												@group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */


#define 	  E_XPVR_NOTIFY_CLEANEDUP_REVIEW_BUFFER_FILE ((XNOTIFY_TYPE)328)			/*!< @brief The RB file is cleanedup.
									    @id The review buffer recording connection.
									    @payload cleanup status. E_REC_ERR_REASON_OKAY if successful or any one of the XSTATUS errors.
									    @group #F_XCLIENT_MSG_GROUP_PVR_GENERAL  */
#define     E_XPVR_NOTIFY_ERR_DTUNE ((XNOTIFY_TYPE)329)	/*!< @brief A data tuning connection had an error and had stopped running.
									    @id The data tuning xconnection that had an error.
									    @payload Reason for error on the data tuning xconnection - from #XRECORD_REASON enum
									   	@group #F_XCLIENT_MSG_GROUP_PVR_DTUNE*/
#define     E_XPVR_NOTIFY_SPEED ((XNOTIFY_TYPE)330)        /*!< @brief The playback speed has changed.
									    @id The playback xconnection whose speed has changed
									    @payload #XLONG. The streaming speed of the program streaming on the xconnection.
									    The speed is expressed as a multiple of 1/1000th fractions of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
#define     E_XPVR_NOTIFY_OFFSET ((XNOTIFY_TYPE)331)             /*!< @brief The playback offset has changed.
									    @id The playback xconnection whose offset has changed
									    @payload #XLONG. The offset position from the start of the file, expressed in milliseconds.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
#define     E_XPVR_NOTIFY_REACHED_BEGIN ((XNOTIFY_TYPE)332)      /*!< @brief Playback has reached the beginning of the file.
									    @id The playback xconnection whose beginning was reached
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
#define     E_XPVR_NOTIFY_REACHED_END ((XNOTIFY_TYPE)333)        /*!< @brief Playback has reached the end of the file.
									    @id The playback xconnection whose end was reached
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY  */
#define     E_XPVR_NOTIFY_REACHED_INTERRUPTION ((XNOTIFY_TYPE)334)  /*!< @brief Playback has reached the recording interruption position.
									    @id The playback xconnection whose interruption position was reached
									    @payload The offset position of the interruption, expressed in milliseconds.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY   */
#define     E_XPVR_NOTIFY_REACHED_NEW_EVENT ((XNOTIFY_TYPE)335)     /*!< @brief Playback has reached a new event during review buffer playback.
									    @id The playback xconnection on which the new event position was reached
									    @payload The offset position of the new event.
									    @group #F_XCLIENT_MSG_GROUP_PVR_PLAY   */
#define 	E_XPVR_NOTIFY_REACHED_CONTENT_INFO ((XNOTIFY_TYPE)336) /*!< @brief Playback has reached new content information bookmark during playback.
										@id The playback xconnection on which the content information bookmark was reached
										@payload The content information.
										@group #F_XCLIENT_MSG_GROUP_PVR_PLAY */
#define		E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT ((XNOTIFY_TYPE)339) /*!< @brief Notify that a playback possible monitor event has occurred.
									    @id - Reserved for future use.
									    @payload - The monitor handle and event code which occurred.
									   	@group #F_XCLIENT_MSG_GROUP_PVR_CTRANSFER */
#define     E_XPVR_NOTIFY_TUNING_STATE_CHANGED ((XNOTIFY_TYPE)340)  /*!< @brief The system tuning connection state has changed.
									    @id Number of tuner whose tuning state changed.
									    @payload New tuning state (from #XPVR_TUNING_STATE enumeration).
									    @group #F_XCLIENT_MSG_GROUP_PVR_GENERAL*/
#define     E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD ((XNOTIFY_TYPE)341) /*!< @brief A review buffer recording has started.
									    @id The review buffer recording connection that has started
									    @payload No additional information
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
#define     E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD ((XNOTIFY_TYPE)342)  /*!< @brief The review buffer recording has stopped.
									    @id The review buffer recording connection that has stopped.
									    @payload No additional information.
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
#define 	E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_SPLIT ((XNOTIFY_TYPE)343)  /*!< @brief The part of a review buffer that is currently recording has been split from the part that is being played back.
									    @id The new review buffer recording connection that has started.
									    @payload No additional information.
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
#define 	E_XPVR_NOTIFY_END_REVIEW_BUFFER ((XNOTIFY_TYPE)344)   /*!< @brief The review buffer should be stopped by the client.
									    @id The review buffer recording connection that needs to be stopped.
									    @payload No additional information.
									    @group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
#define 	E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD_CURRENT ((XNOTIFY_TYPE)345)  /*!< @brief Current review buffer event has been set to save (NCU only).
									    				@id Review buffer recording connection.
									    				@payload No additional information.
									    				@group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
#define 	E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD_CURRENT ((XNOTIFY_TYPE)346)  /*!< @brief Current review buffer event has been set to stop saving (NCU only).
									    				@id Review buffer recording connection.
									    				@payload No additional information.
									    				@group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
#define		E_XPVR_NOTIFY_RB_EVENT_CUT_AND_SAVED ((XNOTIFY_TYPE)347)/*!< @brief event has been cut and saved.
									    				@id The prog id of the event.
									    				@payload No additional information.
									    				@group #F_XCLIENT_MSG_GROUP_PVR_REVIEW_BUFFER  */
#define 	E_XPVR_NOTIFY_ENABLE ((XNOTIFY_TYPE)348)			/*!< @brief The PVR "set enabled" call has completed.
									    @id Not relevant.
									    @payload XFALSE if PVR functionality is not enabled, XTRUE if PVR functionality is enabled.
									    @group #F_XCLIENT_MSG_GROUP_PVR_GENERAL  */

/* 22032013: Change done for MRDVR CD:Bill On View Start */

#define 	E_XPVR_NOTIFY_OFFSET_REACHED ((XNOTIFY_TYPE)349)	/*!< @brief Current playback reached the position what user has given
									    @id Not relevant.
									    @payload None
									    @group #F_XCLIENT_MSG_GROUP_PVR_GENERAL  */
	/* 22032013: Change done for MRDVR CD:Bill On View ENd */

#define		E_XPVR_NOTIFY_LAST ((XNOTIFY_TYPE)350)
/* @} */

/*****************************************************************************/
/** @addtogroup x37_pvr  */
/* @{ */

/* Version string */
#define X37_PVR_VERSION "X37_PVR (A) XX.YY.ZZ"  /*!< @brief API version string. Can be used by clients in their "what.com" strings so that integrators can
								verify compatibility.*/

#define XPVR_MAX_PROGRAM_RECORDINGS			(1)		/*!< @brief Maximum allowed number of simultaneous recordings of a program. */
#define XPVR_MAX_PROGRAM_PLAYBACKS			(8)		/*!< @brief Maximum allowed number of simultaneous playbacks of a program. */

#define XPVR_MAX_DESTINATION_XCONNECTIONS    (8) /*!< @brief Maximum allowed number of xconnections on a destination (display or network). */

typedef XULONG	XPVR_RB_HANDLE;	/*!< @brief A unique review buffer handle. */

#define XPVR_RB_HANDLE_ILLEGAL		(0xFFFFFFFF) /*!< @brief Illegal value for a review buffer handle. */

/** @brief connection type  */
typedef enum XPVR_XCON_TYPE_
{
	XPVR_XCON_TYPE_UNDEFINED = 0,
	XPVR_XCON_TYPE_RECORD,       /*!< @brief The connection is a recording connection. */
	XPVR_XCON_TYPE_LIVE,         /*!< @brief The connection is a live connection. */
	XPVR_XCON_TYPE_PLAY,        /*!< @brief The connection is a playback connection. */
	XPVR_XCON_TYPE_VOD_PLAY,    /*!< @brief The connection is a VOD playback connection. */

	XPVR_XCON_TYPE_LAST		/* Last value of the enum */

} XPVR_XCON_TYPE;

/** @brief connection status  */
typedef enum XPVR_XCON_STATUS_
{
	XPVR_XCON_STATUS_UNDEFINED = 0,
	XPVR_XCON_STATUS_CONFIG_ONLY,    /*!< @brief The connection is in the configuration stage. */
	XPVR_XCON_STATUS_ACTIVE,         /*!< @brief The connection is active. */
	XPVR_XCON_STATUS_STOPPED,        /*!< @brief The connection has been stopped (i.e. it is in the process of the stopping). */

	XPVR_XCON_STATUS_LAST		/* Last value of the enum */

} XPVR_XCON_STATUS;

/** @brief XPVR program info struct */
typedef struct XPVR_PROGRAM_INFO_ {
	int					num_rec_xcons;							/*!< @brief The number of program recordings. */
	XCONNECTION			rec_xcon[XPVR_MAX_PROGRAM_RECORDINGS];	/*!< @brief The program recording xconnections if active, or #XCONNECTION_INVALID if not active. */
	int					num_play_xcons;							/*!< @brief The number of program playbacks. */
	XCONNECTION			play_xcon[XPVR_MAX_PROGRAM_PLAYBACKS];	/*!< @brief The program playback xconnections if active, or #XCONNECTION_INVALID if not active. */
	XPVR_RB_HANDLE		rb_handle;								/*!< @brief The review buffer handle if the program is part of a review buffer, or #XPVR_RB_HANDLE_ILLEGAL. */
} XPVR_PROGRAM_INFO;

/** @brief information regarding a connection */
typedef struct XPVR_XCON_INFO_ {
	XPVR_XCON_TYPE xcon_type; /*!< @brief The current type of the given xconnection. */
	XPVR_XCON_STATUS stream_status; /*!< @brief The current streaming status on the given xconnection. */
	XPROGRAM_ID prog_id;       /*!< @brief The Program ID of the item associated with the xconnection. */
	XCONNID     conn_id;        /*!< @brief The #XCONNID associated with the specified xconnection. */
	XDURATION file_duration;     /*!< @brief The duration of the file used for the specified connection (in milliseconds). */
	XDURATION file_cut_position; /*!< @brief The file's last cut position in milliseconds, if the file was cut from its start (e.g. review buffer file), or #XDURATION_NULL. */
	MW_XCONN_INFO mw_xconn_info; /*!< @brief Middleware-specific connection information, such as the PMT handle for a specified recording. */
} XPVR_XCON_INFO;

#define XPVR_MAX_RB_RECORDINGS		XPVR_MAX_PROGRAM_RECORDINGS /*!< @brief The maximum number of allowed simultaneous recordings of a review buffer. */
#define XPVR_MAX_RB_PLAYBACKS		XPVR_MAX_PROGRAM_PLAYBACKS /*!< @brief The maximum number of allowed simultaneous playbacks of a review buffer. */

/** @brief review buffer info struct */
typedef struct XPVR_RB_INFO_ {
	XLOCATOR	dest;				/*!< @brief The destination to which the review buffer relates (i.e. the destination of the related live viewing). */
	int			num_rec_xcons;		/*!< @brief The number of program recordings. */
	XCONNECTION rec_xcon[XPVR_MAX_RB_RECORDINGS];	/*!< @brief The review buffer recording xconnections if active, or #XCONNECTION_INVALID if not active. */
	int			num_play_xcons;		/*!< @brief The number of program playbacks. */
	XCONNECTION play_xcon[XPVR_MAX_RB_PLAYBACKS];	/*!< @brief The review buffer playback xconnections if active, or #XCONNECTION_INVALID if not active. */
	XPROGRAM_ID current_prog_id;	/*!< @brief The program ID of the current review buffer program. */
	int			num_items;			/*!< @brief The total number of events in the review buffer. */
	int			num_save_items;		/*!< @brief The number of saved events in the review buffer. */
} XPVR_RB_INFO;


/** @brief follow me info struct */
typedef struct XPVR_FOLLOW_ME_INFO_ {
    XBOOL is_follow_me;	/*!< @brief to indicate follow me is triggered or not */
    XLONG follow_me_position;	/*!< @brief to indicate starting position of follow me in Review Buffer which should be the absolute value from the time RB started*/
}XPVR_FOLLOW_ME_INFO;


#define XPVR_MAX_REMOTE_LOGGING_CONTENT  (512) /* Size should be enough to hold API_AMS_EX_CONTENT_LOGGING_DETAILS*/

/* @brief Remote playback details Structure for AMS logging */
typedef struct XPVR_REMOTE_PLAYBACK_DETAILS_{
    XUCHAR      ex_content_logging_details[XPVR_MAX_REMOTE_LOGGING_CONTENT];
    XDURATION   last_viewed_position;
}XPVR_REMOTE_PLAYBACK_DETAILS;


/** @brief The version of the review buffer configuration structure. */
typedef enum XPVR_RB_CONFIG_TYPE_ {
	E_XPVR_RB_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_RB_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure. */
	E_XPVR_RB_CONFIG_TYPE_LAST
} XPVR_RB_CONFIG_TYPE;

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
typedef enum _XPVR_RB_CLIENT_PROFILE
{
    XPVR_RB_CLIENT_PROFILE_CD,
    XPVR_RB_CLIENT_PROFILE_IPC,
    XPVR_RB_CLIENT_PROFILE_NATIVE,
    XPVR_RB_CLIENT_PROFILE_BACKGROUND,
    XPVR_RB_CLIENT_PROFILE_TRANSCODE,
    XPVR_RB_CLIENT_PROFILE_INVALID
} XPVR_RB_CLIENT_PROFILE;

typedef enum _XPVR_RB_ACCESS_MODE
{
    XPVR_RB_ACCESS_MODE_INVALID,
    XPVR_RB_ACCESS_MODE_RECORD,
    XPVR_RB_ACCESS_MODE_PLAYBACK,
    XPVR_RB_ACCESS_MODE_RECORD_AND_PLAYBACK
}XPVR_RB_ACCESS_MODE;

#endif

/** @brief The review buffer's start configuration structure. */
typedef struct XPVR_RB_CONFIG_ {
    XPVR_RB_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client when calling XPVR_RB_StartReviewBuffer(). */
    XDURATION split_duration ;
    XDURATION buffer_size ;
    XDURATION timer_cut_duration ; /* time between checks for cut and split */
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
    XPVR_RB_CLIENT_PROFILE ClientProfile;
    XPVR_RB_ACCESS_MODE rb_access_mode; /*defines the mode in which rb access is required*/
#endif
} XPVR_RB_CONFIG;

typedef struct XPVR_LIVE_SWAP_INFO_
{
	XLOCATOR_CONTEXT locator_context;
	XLONG	live_type;
}XPVR_LIVE_SWAP_INFO;


/** @brief live viewing actions optional flags */
typedef enum XPVR_LIVE_TUNER_ {
	F_XPVR_LIVE_TUNER_NONE=0,
	F_XPVR_LIVE_RESERVED_1 = 0x01, /* reserved value */
	F_XPVR_LIVE_TUNER_ALLOCATE = 0x02,   /*!< @brief XTV Services should allocate the tuner resources internally. */
	F_XPVR_LIVE_TUNER_CONFIGURE =  0x04, /*!< @brief XTV Services should handle the configuration stage of the connection. This flag can be turned on only
										   if #F_XPVR_LIVE_TUNER_ALLOCATE is turned on.*/
	F_XPVR_LIVE_TUNER_RUN =  0x08,       /*!< @brief XTV Services is responsible for starting the streams on the xconnection. This flag can be turned on
										   only if #F_XPVR_LIVE_TUNER_ALLOCATE and #F_XPVR_LIVE_TUNER_CONFIGURE are turned on*/
	F_XPVR_LIVE_TUNER_NO_RETUNE =  0x10, /*!< @brief If the current live viewing is for the same service and tuner, XTV Services should not retune. */
	F_XPVR_LIVE_TUNER_BACKGROUND =  0x20, /*!< @brief XTV Services should perform live tuning in the background, without display. This flag cannot be turned
										   on if #F_XPVR_LIVE_TUNER_RUN is turned on. */
	F_XPVR_LIVE_TUNER_NO_RETUNE_ONLY = 0x40 /*!< @brief If the current live viewing is for the same service and tuner,
                                                XTV Services should not retune. Else fail!!! LIVE_Start return XSTATUS_NOT_AVAILABLE*/
} XPVR_LIVE_TUNER;


/** @brief live viewing strategy optional flags */
typedef enum XPVR_LIVE_STRATEGY_ {
	F_XPVR_LIVE_STRATEGY_NONE=0,
    F_XPVR_LIVE_STRATEGY_FORCE_TUNE = 0x01, /*!< @brief XTV Services should allocate a tuner for the live request, even if both tuners are occupied. */
    F_XPVR_LIVE_STRATEGY_EXCLUSIVE = 0x02, /*!< @brief The tuner should be allocated to live viewing only, and cannot be used for recording. */
    F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE = 0x04, /*!< @brief In case of conflict, the live request will be queued and executed when resources
												 are freed. The status returned in such case will be #XSTATUS_OK_TUNER_DEFERRED.
												 If this flag is not set, the application is responsible for requesting the live
												 viewing again when the conflict is resolved. */
	F_XPVR_LIVE_STRATEGY_USE_TUNER = 0x08, /*!< @brief  Tuning should be performed specifically on the given tuner. */
	F_XPVR_LIVE_STRATEGY_MONITOR = 0x10, /*!< @brief  XTV Services will inform the application when the live is about to be
										  		stopped due to a conflict. */
	F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH = 0x20, /*!< @brief  XTV Services may stop the live viewing session automatically. In this case the application
											  		will receive the #E_XPVR_NOTIFY_LIVE_SNATCHED notification. */
	F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION = 0x40 /*!< @brief  In case of a suspension of the live viewing connection, XTV Services will not
												  stop the live connection. Instead, it will send a #E_XPVR_NOTIFY_WARN_LIVE notification and
												  wait for retries to succeed. If this strategy is not set, XTV Services will stop the live viewing
												  connection on any connection failure and will send #E_XPVR_NOTIFY_STOP_LIVE notification.  */
} XPVR_LIVE_STRATEGY;


/** @brief signal status of the STB */
typedef enum XPVR_TUNING_STATE_ {
	E_XPVR_TUNING_STATE_UNDEF = 0,
	E_XPVR_TUNING_STATE_SUCCEEDED,    /*!< @brief The STB has been successfully tuned to the live signal. */
	E_XPVR_TUNING_STATE_FAILED        /*!< @brief the STB is not tuned to live signal. */
} XPVR_TUNING_STATE;

typedef enum XPVR_OFFSET_NOTIFY_TYPE_
{
    XPVR_OFFSET_NOTIFYCATION_TYPE_ONCE,
    XPVR_OFFSET_NOTIFICATION_TYPE_STREAM_INTEVAL,
    XPVR_OFFSET_NOTIFICATION_TYPE_TIME_INTERVAL,
    XPVR_OFFSET_NOTIFICATION_TYPE_NORMAL_SPEED_REPEAT,
    XPVR_OFFSET_NOTIFICATION_TYPE_INVALID

} XPVR_OFFSET_NOTIFY_TYPE;

/** @brief PVR enable possibilities */
typedef enum XPVR_ENABLED_TYPE_ {
	XPVR_ENABLED_TYPE_UNDEF = 0,

	XPVR_ENABLED_TYPE_ALL, /*!< @brief Enable/disable all of the PVR activities. */
	XPVR_ENABLED_TYPE_RECORD_PLAY, /*!< @brief enable/disable all kind of activities except live */

	XPVR_ENABLED_TYPE_LAST /* dummy - last enum value */
} XPVR_ENABLED_TYPE;


/** @brief PVR enable related information */
typedef struct XPVR_ENABLED_INFO_ {
	XPVR_ENABLED_TYPE		enabled_type; /*!< @brief type of enabling */
	XRECORD_REASON			enable_reason;	/*!< @brief reason for disabling/ enabling pvr - to be set in the catalog*/
	XULONG	reserved;
} XPVR_ENABLED_INFO;

/** @brief version of the VOD play config structure */
typedef enum XPVR_VOD_PLAY_CONFIG_TYPE_ {
	E_XPVR_VOD_PLAY_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_VOD_PLAY_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure */
	E_XPVR_VOD_PLAY_CONFIG_TYPE_LAST
} XPVR_VOD_PLAY_CONFIG_TYPE;

/** @brief VOD playback start configuration struct */
typedef struct XPVR_VOD_PLAY_CONFIG_ {
	XPVR_VOD_PLAY_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client. */
  	XLONG            speed;  /*!< @brief The speed at which to start playing the program.
 				The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed. */
  	XPOSITION_OFFSET origin; /*!< @brief The point from which the position_in_ms is derived.*/
  	XLONG            position_in_ms; /*!< @brief The offset from which to play (in milliseconds).*/
	XBOOL is_preview_mode; /*!< @brief Whether playback is in preview mode, in which the playback will not affect any persistent data stored by the XPVR */
	XPROGRAM_ID			prog_id; /*!< @brief Catalog program id corresponding to the VOD play item. #XPROGRAM_ID_ILLEGAL if there is no corresponding program.*/
} XPVR_VOD_PLAY_CONFIG;


/** @brief play program type  */
typedef enum XPVR_PLAY_PROGRAM_TYPE_
{
	XPVR_PLAY_PROGRAM_TYPE_UNDEFINED = 0,
	XPVR_PLAY_PROGRAM_TYPE_LOCAL,       /*!< @brief The program is local content residing in local HDD. */
	XPVR_PLAY_PROGRAM_TYPE_MRDVR,         /*!< @brief The program is remote content residing in MRDVR Server. */
	XPVR_PLAY_PROGRAM_TYPE_ABR_VOD,
	XPVR_PLAY_PROGRAM_TYPE_LAST        /* Last value of the enum */

} XPVR_PLAY_PROGRAM_TYPE;


typedef enum XPVR_LIVE_TYPE_
{
    XPVR_LIVE_TYPE_UNDEF = -1,
    XPVR_LIVE_TYPE_MAIN = 0,
    XPVR_LIVE_TYPE_RB = 1,
    XPVR_LIVE_TYPE_PIP = 2,
    XPVR_LIVE_TYPE_FCZ = 3,
    XPVR_LIVE_TYPE_USB_CAM = 4,
    XPVR_LIVE_TYPE_LAST
}XPVR_LIVE_TYPE;


typedef XULONG XPVR_PLAY_PARAMS_HANDLE; /*!< @brief Handle of parameter bag (object that allows setting parameters) used for XPVR_StartPlayProgram()*/

#define XPVR_PLAY_PARAMS_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a playback parameter bag */

/** @brief Content transfer monitoring information */
typedef XULONG XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE;  /*!< @brief A handle to a playback possible parameter bag */

#define XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a playback possible parameter bag */

/** @brief Fields of the E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT notification */
/* These tags should be used as follows when a client receives a
   E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT:

	Example Code Snippit:
	XPVR_CTRANSFER_MONITOR_HANDLE handle;
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE  state;
	handle = (XPVR_CTRANSFER_MONITOR_HANDLE)
		myXNotifyPayload.result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_HANDLE_FIELD;

	state = (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE)
		myXNotifyPayload.result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_FIELD;

		where myXNotifyPayload is the payload portion of the notification.
		@See #XNOTIFY_PAYLOAD

*/
#define XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_HANDLE_FIELD	unsigned_short_val[0] /*!< @brief Monitor handle field of #E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT. */
#define XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_FIELD			unsigned_char_val[2]  /*!< @brief State field of #E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT. */

/*! PPC operation modes */
typedef enum XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_ {
	E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_UNDEF  = 0,
	E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_USE_DEFAULT_PARAMS, /*!< PPC will be enabled and will use the default parameters */
	E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_USE_GIVEN_PARAMS, /*!< PPC will be enabled and will use the given parameters */
	E_XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE_LAST
} XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE;

/*! PPC Playback Possible States */
typedef enum _XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE {
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ILLEGAL = 0,
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY, /*!< Playback is possible according to the given rules. */
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_NOT_ENOUGH_CONTENT_TO_PLAY, /* !< Playback is not possible according to the given rules. */
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_DOWNLOAD_STOPPED, /* !< Download stopped before playback was possible according to the given rules. */

	/* Placeholder. Indicates END-OF-ENUM */
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_LAST
} XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE;

typedef XUSHORT XPVR_CTRANSFER_MONITOR_HANDLE; /*!< @brief Handle of monitoring request related to a content transfer session. */

#define XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of content transfer monitoring request. */

#define XPVR_MAX_CTRANSFER_PLAYBACK_POSSIBLE_MONITORS	(4) /*!< @brief Maximum number of simultaneous playback possible monitors in the system. */

typedef XULONG XPVR_LIVE_PARAMS_HANDLE; /*!< @brief Handle of parameter bag (object that allows setting parameters) used for XPVR_StartLiveEx()*/

#define XPVR_LIVE_PARAMS_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a live parameter bag */

typedef XULONG XPVR_LIVE_HANDLE;          /*!< @brief A handle to a live viewing request. */

#define XPVR_MAX_LIVE_HANDLES (10) /*!< @brief Maximum number of simultaneous live viewing requests in the system. */

#define XPVR_LIVE_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a live viewing request. */

typedef XULONG XPVR_LIVE_INFO_HANDLE; /*!< @brief A handle to a live request information parameter bag */

#define XPVR_LIVE_INFO_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a live request information parameter bag */

typedef XULONG XPVR_DTUNE_INFO_HANDLE; /*!< @brief A handle to a dtune request information parameter bag */

#define XPVR_DTUNE_INFO_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a dtune request information parameter bag */

typedef XULONG XPVR_RB_PARAMS_HANDLE; /*!< @brief Handle of parameter bag (object that allows setting parameters) used for XPVR_StartRBEx()*/

#define XPVR_RB_PARAMS_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a rb parameter bag */

/** @brief Enumeration of possible live viewing request status */
typedef enum XPVR_LIVE_STATUS_
{
    XPVR_LIVE_STATUS_UNDEF = 0,  /*!< @brief Undefined value. */
    XPVR_LIVE_STATUS_STARTING,    /*!< @brief Live viewing is in initiation process. */
    XPVR_LIVE_STATUS_RESOURCES_QUERIED, /*!< @brief Resources were requested for the live viewing request. */
    XPVR_LIVE_STATUS_ALLOCATED,   /*!< @brief Resources were allocated for the live viewing request. */
    XPVR_LIVE_STATUS_WAIT_CONFIG, /*!< @brief Live viewing is configuring. */
    XPVR_LIVE_STATUS_CONFIGURED,  /*!< @brief Live viewing had been configured. */
    XPVR_LIVE_STATUS_WAIT_RUN,  /*!< @brief Live viewing is attempting to run. */
    XPVR_LIVE_STATUS_RUN,    /*!< @brief Live viewing is running. */
    XPVR_LIVE_STATUS_WAIT_STOP,  /*!< @brief Live viewing is in stopping process. */
    XPVR_LIVE_STATUS_STOPPED, /*!< @brief Live viewing was stopped. */
    XPVR_LIVE_STATUS_LAST /*!< @brief Last value of the enum */
} XPVR_LIVE_STATUS;

/** @brief Enumaration of possible live viewing request status */
typedef enum XPVR_DTUNE_STATUS_
{
    XPVR_DTUNE_STATUS_UNDEF = 0,  /*!< @brief Undefined value. */
    XPVR_DTUNE_STATUS_STARTING,    /*!< @brief dtune is in initiation process. */
    XPVR_DTUNE_STATUS_WAIT_RCM_RETRY, /*!< @brief dtune wait for rcm retry. */
    XPVR_DTUNE_STATUS_RUNNING,    /*!< @brief dtune is running, configuring or attempting to run. */
    XPVR_DTUNE_STATUS_STOPPED,  /*!< @brief dtune is in stopping process or was stopped. */
	XPVR_DTUNE_STATUS_DESTROY,  /*!< @brief dtune is in destroy. */
    XPVR_DTUNE_STATUS_LAST /*!< @brief Last value of the enum */
} XPVR_DTUNE_STATUS;

#define XPVR_MAX_DESTINATION_XCLIENTS    8 /*!< @brief The maximum number allowed for active clients connected to a destination (display or network). */

#define XPVR_MAX_XCLIENT_DESTINATIONS    8 /*!< @brief The maximum number allowed for destinations connected to a client. */

typedef XULONG	XPVR_DTUNE_HANDLE;	/*!< @brief A unique data tune job handle. */

#define XPVR_DTUNE_HANDLE_ILLEGAL ((XPVR_DTUNE_HANDLE)0xffffffff)	/* illegal data tune job handle value */

typedef XULONG XPVR_DTUNE_PARAMS_HANDLE; /*!< @brief Handle of parameter bag (object that allows setting parameters) used for XPVR_StartDtune()*/

#define XPVR_DTUNE_PARAMS_HANDLE_ILLEGAL (0) /*!< @brief Illegal handle of a data tune job parameter bag */


/** @brief Fields of the E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT notification */
/* These tags should be used as follows when a client receives a
   E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT:

	Example Code Snippit:
	XPVR_CTRANSFER_MONITOR_HANDLE handle;
	XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE  state;
	handle = (XPVR_CTRANSFER_MONITOR_HANDLE)
		myXNotifyPayload.result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_HANDLE_FIELD;

	state = (XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE)
		myXNotifyPayload.result.XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_FIELD;

		where myXNotifyPayload is the payload portion of the notification.
		@See #XNOTIFY_PAYLOAD

*/
#define XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_HANDLE_FIELD	unsigned_short_val[0] /*!< @brief Monitor handle field of #E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT. */
#define XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_FIELD			unsigned_char_val[2]  /*!< @brief State field of #E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT.*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Enables and disables XPVR functionality.
    @param[in] enabled	Set to XFALSE to disable the PVR, or to XTRUE to enable
	@param[in] pEnabledInfo	Pointer to #XPVR_ENABLED_INFO structure
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetEnabled(), #E_XPVR_NOTIFY_ENABLE

 	This function can be used when an XTV client application wants
    to take control of the tuners, for example for signal strength testing.
    If enabled == XFALSE, the STB stops all the active xconnections (based on the specified enabled information) and
	does not allow any new xconnections to be created. If the #XPVR_ENABLED_INFO.enable_reason field contains an #XRECORD_REASON
	which is different than #E_XREC_ERR_REASON_OK, then the stopped recordings will be set as partially recorded with that reason
	and will not be resumed when the PVR functionality is enabled. Otherwise, the previously recorded part of those recording
 	will be removed, and they will be resumed when the PVR functionality is enabled again.
    If enabled == XTRUE, the creation of xconnections will be re-enabled.

    @note This function is asynchronous; the #E_XPVR_NOTIFY_ENABLE notification is sent when the request is completed.
    If there are no active xconnections, then the notification is sent immediately in the context of the caller.
*/
PUBFUNC XSTATUS XPVR_SetEnabled(_in_ XBOOL enabled,
                                _in_ XPVR_ENABLED_INFO *pEnabledInfo                                /* \XRPC IN */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the XPVR enabling status.
    @param[out] pEnabled	Pointer to the returned enabled status
	@param[out] pEnabledInfo	Pointer to the returned #XPVR_ENABLED_INFO structure
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_SetEnabled()
*/
PUBFUNC XSTATUS XPVR_GetEnabled(_out_ XBOOL * pEnabled                                                    /* \XRPC OUT */,
                                _out_ XPVR_ENABLED_INFO *pEnabledInfo                                     /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Stops the current recording of the given program ID.
    @param[in] prog_id      The program ID for recording to be stopped.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
 	@see 		#E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP, #E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL

	This is an asynchronous function, therefore the notify function is
    called when the request is completed.
	@note	If the program is also a review buffer program, the actual recording will not be stopped.
	At the end of the review buffer recording, only the part of the program that was recorded before this function was called
  	is saved.
*/
XSTATUS XPVR_StopCurrentRecording ( _in_ XPROGRAM_ID prog_id );
/*==========================================================================*/

/*=================================================================*/
/** @brief Retrieves the XPVR info for the specified program ID.
    @param[in] prog_id         The program ID of the catalog program.
    @param[out] pProg_info   The XPVR info for the specified program ID
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	  XPVR_GetXconnInfo()
*/
XSTATUS XPVR_GetProgramInfo (
            _in_  XPROGRAM_ID prog_id,
            _out_ XPVR_PROGRAM_INFO *pProg_info                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the xconnections associated with the specified #XCONNID.
    @param[in] conn_id         The specified #XCONNID.
    @param[out] pActive_xconn  The active xconnection associated with this #XCONNID(#XCONNECTION_INVALID if none)
    @param[out] pPending_xconn The pending xconnection associated with this #XCONNID (#XCONNECTION_INVALID if none)
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnInfo(), XPVR_GetProgramInfo()
*/
XSTATUS XPVR_GetXconnConnId(
            _in_ XCONNID      conn_id,
            _out_ XCONNECTION *pActive_xconn                    /* \XRPC OUT*/,
            _out_ XCONNECTION *pPending_xconn                   /* \XRPC OUT*/ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Queries whether a given xconnection is running (or is about to run) an elementary stream component, and returns
    middleware-specific information about this elementary stream component.
    @param[in] connection        The xconnection to query on.
    @param[in] pComponent_ref     The middleware-specific component reference of elementary stream, as defined in tv_core.h.
    @param[out] pIs_present      Whether the elementary stream component is running or about to run on the xconnection.
    @param[out] pComponent_data  Additional middleware-specific information about the elementary stream component.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnInfo()
*/
XSTATUS XPVR_QueryStreamComponent (
            _in_  XCONNECTION  connection,
            _in_  MW_STREAM_COMPONENT_REF *pComponent_ref                                  /* \XRPC IN */,
            _out_ XBOOL        *pIs_present                                                /* \XRPC OUT*/,
            _out_ MW_STREAM_COMPONENT_DATA       *pComponent_data                          /* \XRPC OUT*/);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Queries information regarding the xconnection.
    @param[in] connection   The xconnection on which to perform the query.
    @param[out] pXcon_info   Information regarding the xconnection.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 	  XPVR_GetProgramInfo()
*/
XSTATUS XPVR_GetXconnInfo (_in_ XCONNECTION connection,
                           _out_ XPVR_XCON_INFO *pXcon_info                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves an array of xconnections, whose destination is a given destination.
    @param[in] pDest	        Destination of the xconnections on which the search is performed.
    @param[out] pNum_items_found Number of xconnections found. This value shall not exceed #XPVR_MAX_DESTINATION_XCONNECTIONS.
    @param[out] pConnections     Pointer to the search results array that contains the xconnections that match the criteria. {SIZEPARAM(pNum_items_found) SIZECONST (XPVR_MAX_DESTINATION_XCONNECTIONS)}
                                @note The array is allocated by the caller, and its size must be at least #XPVR_MAX_DESTINATION_XCONNECTIONS.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XPVR_FindXconnByDest(
        _in_  XLOCATOR 		 *pDest                                      /* \XRPC IN */,
        _out_ int                *pNum_items_found                           /* \XRPC OUT */,
        _out_ XCONNECTION        *pConnections                               /* \XRPC OUT SIZECONST (XPVR_MAX_DESTINATION_XCONNECTIONS) */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the specified program from XTV Services.
    @param[in] prog_id         The identifier of the program to be played.
    @param[in] pDest    		  Reference for the destination where the event will be viewed.
    @param[in] play_params   Extra parameters for the configuration.
    @param[out] pPlay_handle   Pointer to the unique handle that identifies this play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
*/
XSTATUS XPVR_StartPlayProgram(
            _in_  XPROGRAM_ID        prog_id,
            _in_  XLOCATOR 	     *pDest                                        /* \XRPC IN */ ,
            _in_  XPVR_PLAY_PARAMS_HANDLE   play_params                               ,
            _out_ XCONNECTION        *pPlay_handle                                 /* \XRPC OUT */ );
/*==========================================================================*/
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the specified VOD item.
    @param[in] pSrc         Reference for the VOD item to be viewed.
    @param[in] pDest    		  Reference for the destination where the VOD item will be viewed.
    @param[in] pConfig_params   Extra parameters for the configuration.
    @param[out] pVodPlay_handle   Pointer to the unique handle that identifies this VOD play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
                when the request is completed.
*/
XSTATUS XPVR_StartVODPlay(
            _in_  XLOCATOR				*pSrc				  /* \XRPC IN */,
            _in_  XLOCATOR 				*pDest                /* \XRPC IN */ ,
            _in_  XPVR_VOD_PLAY_CONFIG  *pConfig_params       /* \XRPC IN */ ,
            _out_ XCONNECTION			*pVodPlay_handle         /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Stops playing the specified playback connection.
    @param[in] play_handle   The handle for the play request to be stopped.
    @param[in] stop_mode     How the video is handled when playback is stopped (e.g. freezing the last frame).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StartPlayEx(), XPVR_StartVODPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_STOP_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
*/
XSTATUS XPVR_StopPlay(
            _in_ XCONNECTION play_handle,
            _in_ XSTOP_MODE  stop_mode );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Request params update to the specified playing program from XTV Services.
	@param[in] xconn The xconnection of the playback to be updated.
	@param[in] play_params Parameters to update in the playback.

	@return #XSTATUS_OK Upon successful completion.
	@return Other #XSTATUS value if an error occurred.

	@see XPVR_StartPlayProgram(), XPVR_PlayParamsSetStopMode(), XPVR_PlayParamsSetLedMode()

	The order in which updates occurs is undefined when more than one update is
    requested in the play_params. Only Stop Mode and Led Mode may be changed.
*/

XSTATUS XPVR_PlayConfigUpdate(_in_ XCONNECTION xconn  ,
							  _in_ XPVR_PLAY_PARAMS_HANDLE play_params  );

/*===========================================================================*/
/** @brief Sets the playback speed for a given recording.
    @param[in] play_handle   The handle for play request to modify.
    @param[in] speed         The desired speed for the playback.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetSpeed(), #E_XPVR_NOTIFY_SPEED

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
*/
XSTATUS XPVR_SetSpeed(
            _in_ XCONNECTION play_handle,
            _in_ XLONG       speed );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the speed at which the specified recording is playing.
    @param[in] play_handle   The handle for the play request whose speed is requested.
    @param[out] pSpeed       The current speed for the playback.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_SetSpeed(), #E_XPVR_NOTIFY_SPEED
*/
XSTATUS XPVR_GetSpeed(
            _in_ XCONNECTION play_handle,
            _out_ XLONG      *pSpeed                                     /* \XRPC OUT */  );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the position from which to start playback.
    @param[in] play_handle      The handle for the play request whose position is being set.
    @param[in] origin           The point from which the position_in_ms is derived.
    @param[in] position_in_ms   The new position for the playback (in milliseconds).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetPosition(), #E_XPVR_NOTIFY_OFFSET

	This function is asynchronous, therefore the notify function is called when the request is completed.
*/
XSTATUS XPVR_SetPosition(
            _in_ XCONNECTION      play_handle,
            _in_ XPOSITION_OFFSET origin,
            _in_ XLONG            position_in_ms );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Get the streaming position of this connection.
    @param[in] play_handle       The xconnection whose streaming position is requested.
    @param[out] pPosition_in_ms  Pointer to the current position relative to the beginning of the file (in milliseconds).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_SetPosition(), XPVR_GetRecordTime(), #E_XPVR_NOTIFY_OFFSET
*/
XSTATUS XPVR_GetPosition(
            _in_  XCONNECTION play_handle,
            _out_ XLONG       *pPosition_in_ms                                      /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Get the streaming position of this connection.
    @param[in] play_handle       The xconnection whose streaming position is requested.
    @param[in] from_where       The offset from which  position needs to be returned.
    @param[out] pPosition_in_ms  Pointer to the current position relative to the beginning of the file (in milliseconds).
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_SetPosition(), XPVR_GetRecordTime(), #E_XPVR_NOTIFY_OFFSET
*/
XSTATUS XPVR_GetOffsetBasedPosition(
            _in_  XCONNECTION play_handle,
            _in_  XPOSITION_OFFSET from_where,
            _out_ XLONG       *pPosition_in_ms                                      /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrieves the recording time (in UTC) for the current position on the connection.
    @param[in] play_xcon  The xconnection whose recording time is requested.
    @param[out] pRecord_time  Pointer to the returned recording time of the current playback position.
	@return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_GetPosition()
*/
XSTATUS XPVR_GetRecordTime(_in_  XCONNECTION play_xcon,
			   _out_ XTIME    *pRecord_time                          /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the reason for the last interruption on the connection.
    @param[in] play_xconn       The xconnection to query.
    @param[out] pLast_reason    The reason for the last interruption.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  #E_XPVR_NOTIFY_REACHED_INTERRUPTION
*/
XSTATUS XPVR_GetPlayInterruptionReason (
		 _in_  XCONNECTION play_xconn,
		 _out_ XRECORD_REASON *pLast_reason                                                /* \XRPC OUT*/);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Creates a parameter bag to be used by the caller for setting parameters
	for playback request.

	@param[out] pPlay_params Handle to the newly created parameter bag
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This specific parameter bag is passed into the XPVR_StartPlayProgram() function
	The caller of this function must release the parameter bag when it is no more required.
    @see  XPVR_PlayParamsDestroy()
*/
XSTATUS XPVR_PlayParamsCreate (XPVR_PLAY_PARAMS_HANDLE *pPlay_params /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a previously created parameter bag

	@param[in] play_params Handle of parameter bag to be destroyed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsDestroy (XPVR_PLAY_PARAMS_HANDLE play_params);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the initial speed field of the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] speed The speed at which to start playing the program.
 				The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed..
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsSetSpeed (XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the initial position data of the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] origin The point from which the position_in_ms is derived.
	@param[in] position_in_ms The offset from which to play (in milliseconds).
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsSetPosition (XPVR_PLAY_PARAMS_HANDLE play_params, XPOSITION_OFFSET origin, XLONG position_in_ms);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the preview mode field of the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] is_preview_mode Whether playback is in preview mode, in which the playback will not affect any persistent data stored by the XPVR.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsSetPreviewMode (XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the LED mode field of the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] led_mode The mode that the playback LED should be in, when playback begins.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsSetLedMode (XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the Stop mode field of the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] stop_mode The mode that the playback stop should be in, when playback begins.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsSetStopMode (XPVR_PLAY_PARAMS_HANDLE play_params, XSTOP_MODE stop_mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the decoder type to the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] decoder_type This will selectes 4K decoder, when playback begins.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/

XSTATUS XPVR_PlayParamsSetDecoderType (XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type);
/*===========================================================================*/
/** @brief Sets the program type field of the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] program_type type of the content going to be played.
	@return #XSTATUS_OK                Upon successful completion.
    	@return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsSetProgramType (XPVR_PLAY_PARAMS_HANDLE play_params, XPVR_PLAY_PROGRAM_TYPE program_type);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the prog_id field of the playback parameters bag

	@param[in] play_params Handle of parameter bag to be modified.
	@param[in] prog_id the identifier of the program to be played. Valid only if the program type is LOCAL
	@return #XSTATUS_OK                Upon successful completion.
    	@return Other #XSTATUS value if an error occurred.

    @see  XPVR_PlayParamsCreate()
*/
XSTATUS XPVR_PlayParamsSetProgID (XPVR_PLAY_PARAMS_HANDLE play_params, XPROGRAM_ID prog_id);
/*==========================================================================*/

XSTATUS XPVR_PlayParamSetDRMflags  (XPVR_PLAY_PARAMS_HANDLE play_params, XSHORT flags);
XSTATUS XPVR_PlayParamsSetOfferID (XPVR_PLAY_PARAMS_HANDLE play_params, XULONG offer_id);
XSTATUS XPVR_PlayParamSetHFECM (XPVR_PLAY_PARAMS_HANDLE play_params, _in_ HFECM_TYPE* phfecm);
XSTATUS XPVR_PlayParamSetContentID (XPVR_PLAY_PARAMS_HANDLE play_params, XUCHAR* content_id,int length);


#ifdef XTVSER_FEATURE_DRM_ABR_VOD
XSTATUS XPVR_PlayParamSetPhysicalContentID(XPVR_PLAY_PARAMS_HANDLE play_params,_in_ PHYSICAL_CONTENT_ID *physicalContentID);
XSTATUS XPVR_PlayParamSetDeliveryType (XPVR_PLAY_PARAMS_HANDLE play_params, XULONG	delivery_type );
#endif
/*===========================================================================*/


/*===========================================================================*/
/** @brief Creates a parameter bag to be used by the caller for setting parameters
	for PPC Playback Possible request.

	@param[out] pParams Handle to the newly created parameter bag
	@return #XSTATUS_OK					Upon successful completion.
	@return Other #XSTATUS value if an error occurred.

	This specific parameter bag is passed into the XPVR_CTRANSFER_IsPlaybackPossible()
	function or the XPVR_CTRANSFER_CreatePlaybackPossibleMonitor() function.
	The caller of this function must release the parameter bag when it is no more required.
    @see  XPVR_CTRANSFER_PlaybackPossibleParamsDestroy ()
*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsCreate  (
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  *pParams /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a previously created parameter bag

	@param[in] params Handle of parameter bag to be destroyed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_CTRANSFER_PlaybackPossibleParamsCreate ()
*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsDestroy  (
					XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE  params);
/*==========================================================================*/
/*===========================================================================*/
/** @brief Sets the mode field of the Playback Possible parameters bag

	@param[in] params Handle of parameter bag to be modified.
	@param[in] ppc_mode The operating mode for the request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_CTRANSFER_PlaybackPossibleParamsCreate ()
*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE  ppc_mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the initial position data of the PPC parameters bag

	@param[in] params Handle of parameter bag to be modified.
	@param[in] origin The point from which the position_in_ms is derived.
	@param[in] position_in_ms The offset from which to play (in milliseconds).
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_CTRANSFER_PlaybackPossibleParamsCreate()
*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition (
				XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
				XPOSITION_OFFSET origin, XLONG position_in_ms);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the PPC minimum content on disk ("Tr") duration field of the PPC parameters bag

	@param[in] params Handle of parameter bag to be modified.
	@param[in] duration Minimum content duration required to be on disk for the playback (in milliseconds).
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_CTRANSFER_PlaybackPossibleParamsCreate()
*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the PPC minimum estimated ("Tf") playback duration field of the PPC parameters bag

	@param[in] params Handle of parameter bag to be modified.
	@param[in] duration Minimum estimated future content duration required to be on disk for starting the playback (in milliseconds).
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_CTRANSFER_PlaybackPossibleParamsCreate()
*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the PPC minimum content download lifetime ("T0") of the PPC parameters bag

	@param[in] params Handle of parameter bag to be modified.
	@param[in] duration Minimum lifetime of the download duration required to estimate future content for starting the playback (in milliseconds).
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_CTRANSFER_PlaybackPossibleParamsCreate()
*/
XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(
	_in_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_in_ XDURATION duration);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Checks whether playback of a given program is possible according to the
rules specified in extra parameters.
    @param[in] prog_id         The identifier of the program to be checked.
    @param[in] params   Extra parameters for the queried playback configuration.
    @param[out] pState   The state of the download relative to the query, indicating whether playback of the program is possible.
	@return #XSTATUS_NO_SUCH_PROG  If the program does not exist.
	@return #XSTATUS_INVALID_PARAMS  If parameters are missing or invalid.
	@return #XSTATUS_PROGRAM_NOT_SUPPORTED  If the function isn't supported for the given program.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_CTRANSFER_PlaybackPossibleParamsCreate(), XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(), #XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE

	“pState” will indicate the initial playability status:
		XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY
		indicates that the content is already playable.

		XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_NOT_ENOUGH_CONTENT_TO_PLAY
		indicates that the content is not already playable.
*/
XSTATUS XPVR_CTRANSFER_IsPlaybackPossible(
	_in_ XPROGRAM_ID prog_id,
	_in_  XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pState  /* \XRPC OUT */);



/*==========================================================================*/
/** @brief Checks whether playback of a given program is possible according to the
rules specified in extra parameters.
    @param[in] monitor_handle handle of the PDL download monitor session
    @param[out] pReady_for_playback_in_ms   Estimated time to start playback
*/

XSTATUS XPVR_CTRANSFER_GetTimetoReadyForPlayback(
									_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle,
									_out_ XDURATION *pReady_for_playback_in_ms);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Creates a playback possible content transfer monitor. The monitoring function
			will send a notification when the given program has enough content for being
			played or if the download stops before then. In case there is playback is already possible,
			no monitor will be started.
    @param[in] prog_id      The identifier of the program to be monitored.
    @param[in] pDest    	Reference for the destination relevant to the monitoring.
    @param[in] params   Extra parameters for configuring the monitor.
    @param[out] pMonitor_handle   A handle to the monitoring request. Request should be released
								   by the client when no longer needed by a call to XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor();
    @param[out] pState   The current state of the download relative to the request, indicating whether playback of the program is already possible.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_NO_SUCH_PROG  If the program does not exist.
	@return #XSTATUS_INVALID_PARAMS  If parameters are missing or invalid.
	@return #XSTATUS_PROGRAM_NOT_SUPPORTED  If the function isn't supported for the given program.
	@return #XSTATUS_LIST_FULL – indicates that there is no room for additional monitors
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_CTRANSFER_IsPlaybackPossible(),
		 XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(),
		 #XPVR_MAX_CTRANSFER_PLAYBACK_POSSIBLE_MONITORS,
		 #XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE,
		 #XPVR_CTRANSFER_MONITOR_HANDLE,
		 #E_XPVR_NOTIFY_CTRANSFER_PLAYBACK_POSSIBLE_MONITOR_EVENT

	If XSTATUS_OK:
		“pMonitor_handle” will indicate if a monitor is started.
		If pMonitor_handle is set to “XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL”
		no monitor was started. Otherwise pMonitor is the monitor handle for
		the newly-created monitor.

		“pState” will indicate the initial playability status:
		XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY
		indicates that the content is already playable.

		XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_NOT_ENOUGH_CONTENT_TO_PLAY
		indicates that the content is not already playable.

		"pMonitor_handle" will indicate if a monitor was started.
		If no monitor is started, pMonitor_handle will be “HANDLE_ILLEGAL”.

		It is strongly advised to check both “pMonitor_handle” AND “pState” when this function returns.

 	Once a notification was received from the monitoring, no other notification will be sent and monitoring request
 	should be closed by the client.
*/
XSTATUS XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(
	_in_  XPROGRAM_ID prog_id,
    _in_  XLOCATOR *pDest /* \XRPC IN */,
	_in_  XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
	_out_ XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle  /* \XRPC OUT */,
	_out_ XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pMonitor_state /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a playback possible content transfer monitoring request.
    @param[in] monitor_handle       The handle of the monitoring request to be destroyed.
    @return #XSTATUS_OK             Upon successful completion.
	@return #XSTATUS_INVALID_HANDLE If handle not valid.
    @return Other #XSTATUS value if an error occurred.
	@see XPVR_CTRANSFER_CreatePlaybackPossibleMonitor()
*/
XSTATUS XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(
	_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the program Id of a playback possible content transfer monitor.
    @param[in] monitor_handle		The handle of the monitor.
    @param[out] pProg_id			The program associated with the monitor.
    @return #XSTATUS_OK				Upon successful completion.
	@return #XSTATUS_INVALID_HANDLE If handle not valid.
	@return Other #XSTATUS value if an error occurred.
	@see XPVR_CTRANSFER_CreatePlaybackPossibleMonitor()
*/
XSTATUS XPVR_CTRANSFER_GetMonitorProgramId(
	_in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle,
	_out_ XPROGRAM_ID *pProg_id /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Initiates live viewing, according to the application's request.
    @param[in] pSrc   		   Reference for the event or service to be viewed.
    @param[in] pDest    		   Reference for the destination where the event will be viewed
    @param[in] live_params   Extra parameters for the configuration.
    @param[out] pLive_handle	  Pointer to the unique handle that identifies this viewing if live viewing was initiated.
    @return #XSTATUS_OK                Upon successful completion; no notification will be made to the application
	@return #XSTATUS_ASYNCHRONOUS		Upon successful completion when notification can be expected when the action is completed.
    @return #XSTATUS_OK_TUNER_CHANGED 	Tuners have been switched due to a live viewing request for the same service as the current
  									live viewing and the #F_XPVR_LIVE_TUNER_NO_RETUNE was set.
    @return #XSTATUS_OK_NO_RETUNE  	A request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be executed using the current live viewing tuner.
    @return #XSTATUS_TUNER_CONFLICT 	The request cannot be handled due to lack of available tuners, request is no longer valid.
    @return #XSTATUS_OK_TUNER_DEFERRED 	A request with strategy #F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE cannot be handled due to lack
 									of available tuners, request will be executed as soon as tuners are available for it.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StopLiveViewing(), #E_XPVR_NOTIFY_START_LIVE

 	This function is usually asynchronous,
 	therefore if the function returns #XSTATUS_ASYNCHRONOUS, the notify function is called when the request is completed.
*/
XSTATUS XPVR_StartLiveEx(
            _in_  XLOCATOR 		*pSrc                                                     /* \XRPC IN */,
            _in_  XLOCATOR 		*pDest                                                    /* \XRPC IN */,
            _in_  XPVR_LIVE_PARAMS_HANDLE       live_params                                          ,
            _out_ XCONNECTION           *pLive_handle                                             /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function informs XTV Services that the application
                is no longer interested in viewing the live event.
    @param[in] live_handle   The unique handle that identifies this viewing session

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StartLive(), XPVR_StopLiveOnDestination(), #E_XPVR_NOTIFY_STOP_LIVE

	 This function is asynchronous, therefore the notify function is called when the request is completed.
*/
XSTATUS XPVR_StopLiveViewing( _in_ XCONNECTION live_handle );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function informs XTV Services that the application
                is no longer interested in any live viewing related to the given destination.
    @param[in] pDest  The destination for which all live requests are to be stopped.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StartLive(), XPVR_StopLiveViewing(), #E_XPVR_NOTIFY_STOP_LIVE

	This function is asynchronous, therefore the notify function is called when the request is completed.
*/
XSTATUS XPVR_StopLiveOnDestination( _in_ XLOCATOR *pDest                                   /* \XRPC IN */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Request params update to the specified live program from XTV Services.
	@param[in] xconn The xconnection of the live viewing to be updated.
			   XCONNECTION_INVALID if live_handle is to be used instead.

	@param[in] live_handle The live handle of the live viewing to be updated.
			   Used only if xconn parameter is XCONNECTION_INVALID.

	@param[in] live_params Parameters to update in the live program.

	@return #XSTATUS_OK Upon successful completion.
	@return Other #XSTATUS value if an error occurred.

	@see XPVR_StartLiveEx(), XPVR_LiveParamsCreate()

	The order in which updates occurs is undefined when more than one update
	is requested in the live_params. Only stop mode, priority, and running
	priority may be changed. Currently ONLY stop mode update is supported.
	This function will not support the speed and position update thru the config update
*/

XSTATUS XPVR_LiveConfigUpdate(_in_ XCONNECTION xconn ,
							  _in_ XPVR_LIVE_HANDLE live_handle ,
							  _in_ XPVR_LIVE_PARAMS_HANDLE live_params );

/*==========================================================================*/

/*===========================================================================*/
/** @brief This function returns the live xconnection running on the specified destination.
    @param[in] pDest		   Reference to the destination for which live viewing is queried.
    @param[out] pLive_xconn     The unique identifier of the live viewing running on the given destination,
 							#XCONNECTION_INVALID if there is no live viewing.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetLiveTuner()
*/
XSTATUS XPVR_GetLiveXconnection(
		_in_ XLOCATOR *pDest                                          /* \XRPC IN */,
		_out_ XCONNECTION *pLive_xconn                                /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function returns the number of the tuner used for live viewing for the given destination.
    @param[in] pDest		   Reference for the destination for which live viewing is queried
    @param[out] pTuner_num     The number of the tuner used for live viewing.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetLiveXconnection()
*/
XSTATUS XPVR_GetLiveTuner(
		_in_ XLOCATOR *pDest                                      /* \XRPC IN */,
		_out_ XULONG *pTuner_num                                  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the tuning (signal) state of the system, and how much time elapsed from the previous change of the tuning state.
    @param[out] pTuningConnState     The tuning state of the system.
    @param[out] pStateDuration       The time elapsed since the last change to the tuning state of the system.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see #E_XPVR_NOTIFY_TUNING_STATE_CHANGED
*/
XSTATUS XPVR_GetTuningState(
		_out_ XPVR_TUNING_STATE *pTuningConnState                                /* \XRPC OUT */ ,
		_out_ XDURATION *pStateDuration                                          /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function returns all the live viewing requests in the system.
    @param[in] max_handles_num		Maximum number of handles that may be retrieved.
    @param[out] pLive_handles   Array containing the live viewing request. Caller is responsible
 								for allocating memory for at least max_handles_num handles.
    @param[out] pNum_handles   Actual number of handles retrieved.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_LiveInfoCreate()
*/
XSTATUS XPVR_GetLiveHandles(int max_handles_num, XPVR_LIVE_HANDLE *pLive_handles /* \XRPC OUT */, int *pNum_handles /* \XRPC OUT */);

/*==========================================================================*/

/*===========================================================================*/
/** @brief This function sets the stop mode for a given live viewing connection.
    @param[in] live_handle  The live viewing to change its stop mode for.
	@param[in] stop_mode The stop mode to use when this live viewing is to be stopped. The stop mode is valid
						 until another stop mode will be set for that live request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_LiveParamsSetStopMode()
*/
XSTATUS XPVR_SetLiveStopMode(XCONNECTION live_handle, XSTOP_MODE  stop_mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function modified the priority of Live job.
    @param[in] live_handle  Handle to the Live job whose priority is being changed.
    @param[in] priority     The new priority of the Live job.
    @return #XSTATUS_OK     Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XPVR_SetLivePriority(	_in_ XPVR_LIVE_HANDLE live_handle,_in_ E_JOB_PRIORITY	priority );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function modified the strategy of Live job.
    @param[in] live_handle  Handle to the Live job whose strategy is being changed.
    @param[in] strategy     The new strategy of the Live job.
    @return #XSTATUS_OK     Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XPVR_SetLiveStrategy(	_in_ XPVR_LIVE_HANDLE live_handle,_in_ XULONG strategy );
/*==========================================================================*/

/*===========================================================================*/

/** @brief Creates a parameter bag to be used by the caller for setting parameters
	for live viewing request.

	@param[out] pLive_params Handle to the newly created parameter bag
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This specific parameter bag is passed into the XPVR_StartLiveEx() function
	The caller of this function must release the parameter bag when it is no more required.
    @see  XPVR_LiveParamsDestroy()
*/
XSTATUS XPVR_LiveParamsCreate (XPVR_LIVE_PARAMS_HANDLE *pLive_params /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a previously created parameter bag

	@param[in] live_params Handle of parameter bag to be destroyed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsDestroy (XPVR_LIVE_PARAMS_HANDLE live_params);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the action field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] action The action XTV Services is expected to take for this live viewing request, a bit mask of #XPVR_LIVE_TUNER values.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetAction (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the strategy field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] strategy The strategy XTV Services should apply to this live viewing request, a bit mask of #XPVR_LIVE_STRATEGY values.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetStrategy (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the priority field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] priority The priority assigned to this live viewing request, to be used in case of conflict.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetPriority (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG priority);
/*==========================================================================*/

/*===========================================================================*/

/** @brief Sets the "running" (secondary) priority field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] priority 		The priority assigned to this live viewing request once it starts to run, to be used in case of conflict.
	@return #XSTATUS_OK 		Upon successful completion.
	@return Other #XSTATUS value if an error occurred.

	@see XPVR_LiveParamsCreate()

*/
XSTATUS XPVR_LiveParamsSetRunningPriority( XPVR_LIVE_PARAMS_HANDLE live_params,
										   XULONG running_priority);

/*===========================================================================*/
/** @brief Sets the specific_physical_tuner field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] specific_physical_tuner The specific tuner to tune for, may be called only
 								after XPVR_LiveParamsSetStrategy() was called and #F_XPVR_LIVE_STRATEGY_USE_TUNER is set.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetPhysicalTuner (XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the stop_mode field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] stop_mode The stop mode to use when this live viewing request is to be stopped. The stop mode is valid
						 until another stop mode will be set for that live request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetStopMode (XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE  stop_mode);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the speed field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] speed The speed to be set for that live request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetSpeed (XPVR_LIVE_PARAMS_HANDLE live_params, XLONG speed);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the origin and offset field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] origin The origin to be set for that live request.
	@param[in] position_in_ms The offset to be set for that live request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetPosition (XPVR_LIVE_PARAMS_HANDLE live_params,XPOSITION_OFFSET origin,
											XLONG position_in_ms);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the live type field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] live_type the type of live to be set for that live request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/
XSTATUS XPVR_LiveParamsSetLiveType (XPVR_LIVE_PARAMS_HANDLE live_params, XLONG live_type);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the live type field of the live parameters bag

	@param[in] live_params Handle of parameter bag to be modified.
	@param[in] dec_type the type of decoders to be set for that live request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveParamsCreate()
*/

PUBFUNC XSTATUS XPVR_LiveParamsSetDecoderType (XPVR_LIVE_PARAMS_HANDLE live_params,XDECODER_TYPE dec_type);

/*===========================================================================*/
/** @brief Creates a live information parameter bag containing information about a
	 given live viewing request.
	@param[in] live_handle Handle to the live viewing request for retrieving information
	@param[out] pLive_info_handle Handle to the newly created parameter bag which contains the
									live viewing information.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	The caller of this function must release the parameter bag when it is no more required.
    @see  XPVR_LiveParamsDestroy()
*/
XSTATUS XPVR_LiveInfoCreate(XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_INFO_HANDLE *pLive_info_handle /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a previously created live information parameter bag

	@param[in] live_info_handle Handle of live information parameter bag to be destroyed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
XSTATUS XPVR_LiveInfoDestroy(XPVR_LIVE_INFO_HANDLE live_info_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the source field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pSrc The source of the live viewing request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
XSTATUS XPVR_LiveInfoGetSource(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pSrc  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the destination field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pDest The destination of the live viewing request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
XSTATUS XPVR_LiveInfoGetDestination(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pDest /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the xconnection field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pXconn The xconnection of the live viewing request, #XCONNECTION_INVALID if the
 						live viewing request has no xconnection.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
XSTATUS XPVR_LiveInfoGetXconn(XPVR_LIVE_INFO_HANDLE live_info_handle, XCONNECTION *pXconn /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the strategy field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pStrategy The strategy field of the live viewing request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
XSTATUS XPVR_LiveInfoGetStrategy(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pStrategy /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the action field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pAction The action field of the live viewing request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
XSTATUS XPVR_LiveInfoGetAction(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pAction  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the status field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pStatus The status of the live viewing request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
    XSTATUS XPVR_LiveInfoGetStatus(XPVR_LIVE_INFO_HANDLE live_info_handle, XPVR_LIVE_STATUS *pStatus /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the speed field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pSpeed The speed of the Live connection.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
	XSTATUS XPVR_LiveInfoGetSpeed(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pSpeed /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the position field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pPosition_in_ms The speed of the Live connection.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_LiveInfoCreate()
*/
    XSTATUS XPVR_LiveInfoGetPosition(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pPosition_in_ms /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Initiates data tune job, according to the application's request.
    @param[in] pSrc   		   Reference for the service to be tuned to for data acquisition.
    @param[in] dtune_params   Extra parameters for the configuration.
    @param[out] pDtune_handle	  Pointer to the unique handle that identifies this data tune job.
    @return #XSTATUS_OK                Upon successful completion; no notification will be made to the application
	@return #XSTATUS_ASYNCHRONOUS		Upon successful completion when notification can be expected when the action is completed.
    @return #XSTATUS_TUNER_CONFLICT 	The request cannot be handled due to lack of available tuners, request is no longer valid.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StopDtune(), #E_XPVR_NOTIFY_START_DTUNE

 	This function is usually asynchronous,
 	therefore if the function returns #XSTATUS_ASYNCHRONOUS, the notify function is called when the request is completed.
*/
XSTATUS XPVR_StartDtune(
            _in_  XLOCATOR 		*pSrc                                                     /* \XRPC IN */,
            _in_  XPVR_DTUNE_PARAMS_HANDLE       dtune_params                                          ,
            _out_ XPVR_DTUNE_HANDLE           *pDtune_handle                                             /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function informs XTV Services that the application
                is no longer interested in the data tune job.
    @param[in] dtune_handle   The unique handle that identifies this data tuning job

    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StartDtune(), #E_XPVR_NOTIFY_STOP_DTUNE

	 This function is asynchronous, therefore the notify function is called when the request is completed.
*/
XSTATUS XPVR_StopDtune( _in_ XPVR_DTUNE_HANDLE dtune_handle );
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function returns the number of the tuner used for a data tune job for the given destination.
    @param[in] dtune_handle		   Handle to the data tune job being queried
    @param[out] pTuner_num     The number of the tuner used for data tuning.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XPVR_GetDtuneTuner(
		_in_ XPVR_DTUNE_HANDLE dtune_handle                        ,
		_out_ XULONG *pTuner_num                                  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function modified the priority of the data tune job.
    @param[in] dtune_handle		   Handle to the data tune job whose priority is being changed.
    @param[in] priority     The new priority of the data tune job.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XPVR_SetDtunePriority(
		_in_ XPVR_DTUNE_HANDLE dtune_handle                        ,
		_in_ E_JOB_PRIORITY priority);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Creates a parameter bag to be used by the caller for setting parameters
	for data tuning request.

    @param[out] pDtune_params Handle to the newly created parameter bag
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This specific parameter bag is passed into the XPVR_StartDtune() function
	The caller of this function must release the parameter bag when it is no longer required.
    @see  XPVR_DtuneParamsDestroy()
*/
XSTATUS XPVR_DtuneParamsCreate (XPVR_DTUNE_PARAMS_HANDLE *pDtune_params /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a previously created parameter bag

    @param[in] dtune_params Handle of parameter bag to be destroyed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_DtuneParamsCreate()
*/
XSTATUS XPVR_DtuneParamsDestroy (XPVR_DTUNE_PARAMS_HANDLE dtune_params);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Sets the priority field of the data tune parameters bag

	@param[in] dtune_params Handle of parameter bag to be modified.
	@param[in] priority The priority assigned to this data tune request, to be used in case of conflict.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_DtuneParamsCreate()
*/
XSTATUS XPVR_DtuneParamsSetPriority (XPVR_DTUNE_PARAMS_HANDLE dtune_params, E_JOB_PRIORITY priority);
/*==========================================================================*/

/*===========================================================================*/
/** @brief This function returns all the dtune requests in the system.
    @param[in] max_handles_num		Maximum number of handles that may be retrieved.
    @param[out] pDtune_handles   Array containing the dtune request. Caller is responsible
 								for allocating memory for at least max_handles_num handles.
								{SIZEPARAM(pNum_handles) SIZECONST(XPVR_MAX_DTUNE_HANDLES)}
    @param[out] pNum_handles   Actual number of handles retrieved.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_DtuneInfoCreate()
*/
XSTATUS XPVR_GetDtuneHandles(_in_ int max_handles_num,
			  			 	_out_ XPVR_DTUNE_HANDLE *pDtune_handles /* \XRPC OUT SIZECONST(XPVR_MAX_DTUNE_HANDLES) */,
						   	_out_ int *pNum_handles /* \XRPC OUT */);

/*==========================================================================*/

/*===========================================================================*/
/** @brief Creates a dtune information parameter bag containing information about a
	 given dtune viewing request.
	@param[in] dtune_handle Handle to the dtune request for retrieving information
	@param[out] pDtune_info_handle Handle to the newly created parameter bag which contains the
									dtune information.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	The caller of this function must release the parameter bag when it is no more required.
    @see  XPVR_DtuneInfoDestroy()
*/
XSTATUS XPVR_DtuneInfoCreate( _in_ XPVR_DTUNE_HANDLE dtune_handle,
							_out_ XPVR_DTUNE_INFO_HANDLE *pDtune_info_handle /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a previously created live information parameter bag

	@param[in] dtune_info_handle Handle of dtune information parameter bag to be destroyed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_DtuneInfoCreate()
*/
XSTATUS XPVR_DtuneInfoDestroy(_in_ XPVR_DTUNE_INFO_HANDLE dtune_info_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the status field of the live information parameters bag

	@param[in] live_info_handle Handle of the live information parameter bag to be queried.
	@param[out] pStatus The status of the live viewing request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_DtuneInfoCreate()
*/
    XSTATUS XPVR_DtuneInfoGetStatus(_in_ XPVR_DTUNE_INFO_HANDLE dtune_info_handle ,
							 	   _out_ XPVR_DTUNE_STATUS *pStatus /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/*===========================================================================*/
/** @brief Initiates a review buffer recording.
	@param[in] pSrc   	  Reference for the event on which to start recording the review buffer, i.e. the current event
  							on the service.
	@param[in] pDest	 Review buffer destination (for example, the destination of the live viewing the review buffer is connected with).
	@param[in] pRb_config	 	Review buffer configuration parameters
	@param[out] pRb_handle	 Pointer to the returned unique  handle that identifies the review buffer.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_RB_StopReviewBuffer(), #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD

 	This function is asynchronous, therefore the notify function is called when the request is completed.
*/
PUBFUNC XSTATUS XPVR_RB_StartReviewBuffer (     _in_ XLOCATOR			*pSrc                                  /* \XRPC IN */,
				        	_in_ XLOCATOR			*pDest/* \XRPC IN */,
						_in_ XPVR_RB_CONFIG		*pRb_config                            /* \XRPC IN */,
						_out_ XPVR_RB_HANDLE	        *pRb_handle                            /* \XRPC OUT */);

/*==========================================================================*/
/** @brief Initiates a review buffer recording (with pbag).
	@param[in] pSrc   	  Reference for the event on which to start recording the review buffer, i.e. the current event
  							on the service.
	@param[in] pDest	 Review buffer destination (for example, the destination of the live viewing the review buffer is connected with).
	@param[in] rb_params	 	Review buffer configuration parameters as pbag
	@param[out] pRb_handle	 Pointer to the returned unique  handle that identifies the review buffer.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_RB_StopReviewBuffer(), #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD

 	This function is asynchronous, therefore the notify function is called when the request is completed.
*/
PUBFUNC XSTATUS XPVR_RB_StartReviewBufferEx(
            _in_  XLOCATOR 		*pSrc	/* \XRPC IN */,
			_in_ XLOCATOR			*pDest	/* \XRPC IN */,
            _in_  XPVR_RB_PARAMS_HANDLE       rb_params,
            _out_ XPVR_RB_HANDLE           *pRb_handle	/* \XRPC OUT */);


/*==========================================================================*/
/*===========================================================================*/
/** @brief Sets the split_duration field of the rb parameters bag

	@param[in] rb_params Handle of parameter bag to be modified.
	@param[in] split_duration The split_duration XTV Services is expected to take for this rb request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_RBParamsCreate()
*/
XSTATUS XPVR_RBParamsSetSplitDuration (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION split_duration);

/*==========================================================================*/
/*===========================================================================*/
/** @brief Sets the split_duration field of the rb parameters bag

	@param[in] rb_params Handle of parameter bag to be modified.
	@param[in] buffer_size The buffer_size XTV Services is expected to take for this rb request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_RBParamsCreate()
*/
XSTATUS XPVR_RBParamsSetBufferSize (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION buffer_size);

/*==========================================================================*/
/*===========================================================================*/
/** @brief Sets the split_duration field of the rb parameters bag

	@param[in] rb_params Handle of parameter bag to be modified.
	@param[in] timer_cut_duration The timer_cut_duration XTV Services is expected to take for this rb request.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_RBParamsCreate()
*/
XSTATUS XPVR_RBParamsSetTimerCutDuration (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION timer_cut_duration);

/*==========================================================================*/
/*===========================================================================*/
/** @brief Creates a parameter bag to be used by the caller for setting parameters
	for rb viewing request.

	@param[out] pRB_params Handle to the newly created parameter bag
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	This specific parameter bag is passed into the XPVR_StartRBEx() function
	The caller of this function must release the parameter bag when it is no more required.
    @see  XPVR_RBParamsDestroy()
*/
XSTATUS XPVR_RBParamsCreate (XPVR_RB_PARAMS_HANDLE *pRb_params /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Destroys a previously created parameter bag

	@param[in] rb_params Handle of parameter bag to be destroyed
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

    @see  XPVR_RbParamsCreate()
*/
XSTATUS XPVR_RBParamsDestroy (XPVR_RB_PARAMS_HANDLE rb_params);


/*===========================================================================*/

/** @brief Stops a review buffer recording.
    @param[in] rb_handle	  The handle of the review buffer to be stopped.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_RB_StartReviewBuffer(), #E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD

 	This function is asynchronous, therefore the notify function is called when the request is completed.
    @note This call will only stop the recording of the review buffer, but it will not stop the playback of the review buffer file.
*/
XSTATUS XPVR_RB_StopReviewBuffer (_in_ XPVR_RB_HANDLE rb_handle);
/*==========================================================================*/

/*===========================================================================*/

/** @brief cleansup a stopped review buffer's file.
    @param[in] rb_handle	  The handle of the review buffer to be stopped.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	This function is asynchronous, therefore the notify function is called when the request is completed.
    @note This call will cleanup the RB file only if the RB recording was already stopped.
*/
XSTATUS XPVR_RB_CleanupReviewBuffer (	_in_ XPVR_RB_HANDLE 	rb_handle);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns information regarding the current review buffer recording.
    @param[in] rb_handle    			   The handle of the review buffer to which the query relates.
    @param[out] pRb_info	  Pointer to the returned review buffer info.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_IsInReviewBufferDepth()
*/
XSTATUS XPVR_RB_GetReviewBufferInfo (
		_in_ XPVR_RB_HANDLE rb_handle,
		_out_ XPVR_RB_INFO *pRb_info                                  /* \XRPC OUT */);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Starts playback of the specified review buffer recording from XTV Services.
    @param[in] rb_handle    			  The handle to the review buffer being played back.
    @param[in] pPlay_dest     		  The destination of the playback.
    @param[in] speed         		  The speed at which to start playing the review buffer recording.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @param[in] origin        		  The point from which the position_in_ms is derived.
    @param[in] position_in_ms		  The offset from which to play (in milliseconds).
    @param[out] pRb_play_xcon  	 	  The unique handle that identifies this playback request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_StartPlayEx(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
 	@note In order to maintain the conflict functionality, XTV Services internally requests live viewing with #F_XPVR_LIVE_TUNER_ALLOCATE
  	turned on. It is the application's responsibility to close this live viewing request when leaving the channel. The request will cause
 	live viewing connection currently running on the destination to stop.
*/
XSTATUS XPVR_RB_StartPlayReviewBuffer(
			_in_  XPVR_RB_HANDLE	rb_handle,
		_in_  XLOCATOR 		*pPlay_dest                                   /* \XRPC IN */,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
		_out_ XCONNECTION	*pRb_play_xcon                                  /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns whether the current playback position is within the depth of the review buffer.
    @param[in] rb_play_xconn		   The reference for the playback of the review buffer.
    @param[out] pb_IsInRBDepth	      Whether the current playback position is within the review buffer depth.
 									XTRUE if the current playback position is within the review buffer depth, XFALSE otherwise.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_RB_GetReviewBufferInfo()

 	This position is used by XTV Services as a criteria for determining the extent of the recording included in the review buffer.
 	The application uses this function to determine when to warn the viewer prior to deleting part of the review buffer recording.
*/
XSTATUS XPVR_IsInReviewBufferDepth (
		_in_ XCONNECTION rb_play_xconn,
		_out_ XBOOL * pb_IsInRBDepth                                           /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief  Connects a client with a destination; marks the client as running on the specified destination (e.g. display or network).
    @param[in] pDest  The pointer to the destination locator.
    @param[in] xclient_id  The ID of the client to be connected to the destination
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_RemoveDestinationClient()
*/
PUBFUNC XSTATUS XPVR_AddDestinationClient(_in_ XLOCATOR * pDest                                  /* \XRPC IN */ ,
										  _in_ XCLIENT_ID xclient_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Disconnects a client from a destination; marks the client as not running on the specified destination (e.g. display or network).
    @param[in] pDest  The pointer to the destination locator.
    @param[in] xclient_id The ID of the client to be disconnected from the destination.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_AddDestinationClient()
*/
PUBFUNC XSTATUS XPVR_RemoveDestinationClient(_in_ XLOCATOR * pDest                                  /* \XRPC IN */,
											 _in_ XCLIENT_ID xclient_id);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the active clients on a destination.
    @param[in] pDest  The pointer to the destination locator.
    @param[out] pNum_xclients  The pointer to the returned number of clients that are active on the destination.
    @param[out] pXclient_id   The pointer to an array of returned client IDs {SIZEPARAM(pNum_xclients) SIZECONST(XPVR_MAX_DESTINATION_XCLIENTS)}
        @note The array is allocated by the caller, and its size must be at least #XPVR_MAX_DESTINATION_XCLIENTS.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetClientDestinations()
*/
PUBFUNC XSTATUS XPVR_GetDestinationClients(_in_ XLOCATOR * pDest                                    /* \XRPC IN */,
					   _out_ int * pNum_xclients                                /* \XRPC OUT */,
					   _out_ XCLIENT_ID * pXclient_id                           /* \XRPC OUT SIZECONST(XPVR_MAX_DESTINATION_XCLIENTS) */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the destinations connected to a client.
    @param[in] xclient_id  The client ID.
    @param[out] pNum_dest  The pointer to the returned number of destinations that the client is active on.
    @param[out] pDest   The pointer to an array of returned destinations. {SIZEPARAM(pNum_dest) SIZECONST(XPVR_MAX_XCLIENT_DESTINATIONS)}
        @note The array is allocated by the caller, and its size must be at least #XPVR_MAX_XCLIENT_DESTINATIONS.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetDestinationClients()
*/
PUBFUNC XSTATUS XPVR_GetClientDestinations(_in_ XCLIENT_ID xclient_id,
					   _out_ int       * pNum_dest                  /* \XRPC OUT */ ,
					   _out_ XLOCATOR  * pDest                      /* \XRPC OUT */ );
/*==========================================================================*/

/* @} */

/*****************************************************************************/
/* Deprecated definitions section */
/* The definitions below are kept in this h file for backwards compatibility */

/** @addtogroup x37_pvr_deprecated */
/* @{ */
#define F_XPVR_LIVE_STRATEGY_USE_T1 F_XPVR_LIVE_STRATEGY_USE_TUNER /*!< @brief for backward compatibility - can specify any specific tuner now */
#define	F_XPVR_LIVE_TUNER_QUERY_ONLY F_XPVR_LIVE_RESERVED_1 /*!< @brief Querying whether live tuning can be performed. Replaced by calling XRCM_GetConflictHandle(). */

/** @brief connection streaming status, replaced by #XPVR_XCON_TYPE and #XPVR_XCON_STATUS*/
typedef enum XPVR_STREAM_STATUS_ {
    E_XPVR_STREAM_STATUS_IDLE = 0,    /*!< @brief The stream is idle */
    E_XPVR_STREAM_STATUS_PLAY_CONFIG_ONLY,   /*!< @brief The stream is configured for playback */
    E_XPVR_STREAM_STATUS_RECORD_CONFIG_ONLY,  /*!< @brief The stream is configured for recording */
    E_XPVR_STREAM_STATUS_LIVE_CONFIG_ONLY,     /*!< @brief The stream is configured for live viewing */
    E_XPVR_STREAM_STATUS_PLAY_ACTIVE,          /*!< @brief The stream is in the process of playback */
    E_XPVR_STREAM_STATUS_RECORD_ACTIVE,       /*!< @brief The stream is in the process of recording */
    E_XPVR_STREAM_STATUS_LIVE_ACTIVE              /*!< @brief The stream is in the process of live viewing */
} XPVR_STREAM_STATUS;

/** @brief version of the live config structure, structure was replaced by #XPVR_LIVE_PARAMS_HANDLE */
typedef enum XPVR_LIVE_CONFIG_TYPE_ {
	E_XPVR_LIVE_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_LIVE_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure */
	E_XPVR_LIVE_CONFIG_TYPE_LAST
} XPVR_LIVE_CONFIG_TYPE;



typedef enum XPVR_XCON_INFO_TYPE_ {
	XPVR_XCON_INFO_TYPE_CONEXT_ID,
	XPVR_XCON_INFO_TYPE_NOT_SUPPORTED
} XPVR_XCON_INFO_TYPE;

/** @brief Live viewing start configuration struct, structure was replaced by #XPVR_LIVE_PARAMS_HANDLE */
typedef struct XPVR_LIVE_CONFIG_ {
	XPVR_LIVE_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client. */
  	XULONG          	action;  /*!< @brief The action XTV Services is expected to take for this live viewing request, a bit mask of #XPVR_LIVE_TUNER values. */
  	XULONG          	strategy; /*!< @brief The strategy XTV Services should apply to this live viewing request, a bit mask of #XPVR_LIVE_STRATEGY values. */
  	XULONG				priority; /*!< @brief The priority assigned to this live viewing request, to be used in case of conflict. */
	int specific_physical_tuner; /*!< @brief The specific tuner to tune for, to be used when #F_XPVR_LIVE_STRATEGY_USE_TUNER is set. */
} XPVR_LIVE_CONFIG;


/** @brief version of the play config structure, structure was replaced by #XPVR_PLAY_PARAMS_HANDLE */
typedef enum XPVR_PLAY_CONFIG_TYPE_ {
	E_XPVR_PLAY_CONFIG_TYPE_UNDEF = 0,
	E_XPVR_PLAY_CONFIG_TYPE_VERSION1,    /*!< @brief The initial structure */
	E_XPVR_PLAY_CONFIG_TYPE_LAST
} XPVR_PLAY_CONFIG_TYPE;

/** @brief Playback start configuration struct, structure was replaced by #XPVR_PLAY_PARAMS_HANDLE */
typedef struct XPVR_PLAY_CONFIG_ {
	XPVR_PLAY_CONFIG_TYPE version; /*!< @brief The version of the structure definition used by the client. */
  	XLONG            speed;  /*!< @brief The speed at which to start playing the program.
 				The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed. */
  	XPOSITION_OFFSET origin; /*!< @brief The point from which the position_in_ms is derived.*/
  	XLONG            position_in_ms; /*!< @brief The offset from which to play (in milliseconds).*/
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XLONG            user_last_viewed_position_in_ms; /*!< @brief this offset needed for resuming the playback of on-going recording */
    XLONG            end_position_in_ms;
#endif
	XBOOL is_preview_mode; /*!< @brief Whether playback is in preview mode, in which the playback will not affect any persistent data stored by the XPVR */
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XULONG rbHandle;
    XBOOL  is_recorded_play_back;
#endif
} XPVR_PLAY_CONFIG;
/* @} */
/*****************************************************************************/
/* Deprecated functions section */

/* XPVR functions */
/** @addtogroup x37_pvr_deprecated */
/* @{ */

/* connection info functions - merged into the single function - XPVR_GetXconnInfo */

/* \XRPC_OFF */
/*===========================================================================*/
/** @brief Retrieves the current streaming status on the given xconnection.
    @param[in] connection   Unique handle that identifies this request.
    @param[out] pStream     Pointer to the current streaming status.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetCurrentStream (
            _in_  XCONNECTION    connection ,
            _out_ XPVR_STREAM_STATUS *pStream                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the program ID of the item associated with the specified handle.
    @param[in] connection   The unique handle that identifies this request.
    @param[out] pProg_id    The program ID of the item associated with this handle.
                          (#XPROGRAM_ID_ILLEGAL if none).
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnProgramId()

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetProgramId (
            _in_  XCONNECTION connection,
            _out_ XPROGRAM_ID *pProg_id                    /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Retrieves the #XCONNID associated with the specified xconnection.
    @param[in] connection   The given xconnection
    @param[out] pConn_id    The #XCONNID associated with the specified xconnection.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetXconnConnId()

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetConnId(
            _in_  XCONNECTION connection,
            _out_ XCONNID     *pConn_id                    /* \XRPC OUT */ );
/*==========================================================================*/

/*============================================================================*/
/** @brief Retrieves middleware-specific connection information, such as the PMT handle for a specified recording.
    @param[in]		connection The xconnection to query.
	@param[out]		pMW_xconn_info A descriptor containing middleware-specific information.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_QueryStreamComponent()

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_QueryMWInfo (
            _in_  XCONNECTION  connection,
            _out_ MW_XCONN_INFO *pMW_xconn_info                  /* \XRPC OUT */);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Queries information regarding the xconnection.
	@param[in] connection The XConnection to query on.
	@param[out] pXcon_info Information regarding the xconnection.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

	Replaced by XPVR_GetXconnInfo().
*/
XSTATUS XPVR_GetXconnectionInfo (_in_ XCONNECTION connection, _out_ XPVR_XCON_INFO *pXcon_info /* \XRPC OUT */);
/*===========================================================================*/

/* live viewing function - replaced by XPVR_StartLive */
/*===========================================================================*/
/** @brief Performs configuration for live viewing.
    @param[in] pSrc   		   Reference for the event or service to be viewed.
    @param[in] pDest    		   Reference for the destination where the event will be viewed.
    @param[in] action   		   The action XTV Services is expected to take for this live viewing request.
							This action is a bit mask of #XPVR_LIVE_TUNER values.
    @param[in] strategy 		   The strategy XTV Services should apply to this live viewing request.
								This strategy is a bit mask of #XPVR_LIVE_STRATEGY values.
    @param[in] priority 		   The priority assigned to this live viewing request, to be used in cases of conflict.
    @param[out] pLive_handle	  Pointer to the unique handle that identifies this viewing if live viewing was initiated.
    @param[out] pConflict_prog_id	  	If the return status is #XSTATUS_TUNER_CONFLICT, the value
								of the program ID that may be used for opening a conflict session. Otherwise,
								this value is #XPROGRAM_ID_ILLEGAL.
    @return #XSTATUS_OK                Upon successful completion.
    @return #XSTATUS_OK_TUNER_CHANGED 	Tuners have been switched due to a live viewing request for the same service as the current
  									live viewing and the #F_XPVR_LIVE_TUNER_NO_RETUNE was set.
    @return #XSTATUS_OK_NO_RETUNE  	A request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be executed using the current live viewing tuner.
    @return #XSTATUS_TUNER_CONFLICT 	The request cannot be handled due to lack of available tuners.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StopLiveViewing(), #E_XPVR_NOTIFY_START_LIVE

	This function is asynchronous,
	therefore the notify function is called when the request is completed.
	Replaced by XPVR_StartLive().
*/
XSTATUS XPVR_ConfigLiveViewing(
            _in_  XLOCATOR 		*pSrc                      /* \XRPC IN */,
            _in_  XLOCATOR 		*pDest                     /* \XRPC IN */,
            _in_  XULONG          	action,
            _in_  XULONG          	strategy,
            _in_  XULONG		priority,
            _out_ XCONNECTION           *pLive_handle                  /* \XRPC OUT */,
	    _out_ XPROGRAM_ID		*pConflict_prog_id             /* \XRPC OUT */ );
/*==========================================================================*/

/* \XRPC_ON */
/*===========================================================================*/
/** @brief Initiates live viewing, according to the application's request.
    @param[in] pSrc   		   Reference for the event or service to be viewed.
    @param[in] pDest    		   Reference for the destination where the event will be viewed
    @param[in] pConfig_params   Extra parameters for the configuration.
    @param[out] pLive_handle	  Pointer to the unique handle that identifies this viewing if live viewing was initiated.
    @return #XSTATUS_OK                Upon successful completion; no notification will be made to the application
	@return #XSTATUS_ASYNCHRONOUS		Upon successful completion when notification can be expected when the action is completed.
    @return #XSTATUS_OK_TUNER_CHANGED 	Tuners have been switched due to a live viewing request for the same service as the current
  									live viewing and the #F_XPVR_LIVE_TUNER_NO_RETUNE was set.
    @return #XSTATUS_OK_NO_RETUNE  	A request with the action #F_XPVR_LIVE_TUNER_NO_RETUNE can be executed using the current live viewing tuner.
    @return #XSTATUS_TUNER_CONFLICT 	The request cannot be handled due to lack of available tuners, request is no longer valid.
    @return #XSTATUS_OK_TUNER_DEFERRED 	A request with strategy #F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE cannot be handled due to lack
 									of available tuners, request will be executed as soon as tuners are available for it.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_StopLiveViewing(), #E_XPVR_NOTIFY_START_LIVE

 	This function is usually asynchronous,
 	therefore if the function returns #XSTATUS_ASYNCHRONOUS, the notify function is called when the request is completed.
	Replaced by XPVR_StartLiveEx()
	This function is not compatible with unified player feature since it is not able to accept the speed and offset for ip live
*/
XSTATUS XPVR_StartLive(
            _in_  XLOCATOR 		*pSrc                                                     /* \XRPC IN */,
            _in_  XLOCATOR 		*pDest                                                    /* \XRPC IN */,
            _in_  XPVR_LIVE_CONFIG      *pConfig_params                                           /* \XRPC IN */,
            _out_ XCONNECTION           *pLive_handle                                             /* \XRPC OUT */);
/*==========================================================================*/


/*===========================================================================*/
/** @brief Retrives information related to given xconnection
    @param[in] xcon   		   	Reference for xconnection
    @param[in] info_type    	What type of information caller needs from xconnection
    @param[in] pcontext_id    	buffer to hold context id
    @return #XSTATUS_OK         Upon successful completion; no notification will be made to the application
    @return Other #XSTATUS value if an error occurred.
 	This function is usually synchronous,
	It is not appropriate to call this API for any other use case other than live
*/
XSTATUS XPVR_GetXconnectionInfoEx (
				_in_ XCONNECTION 			connection		/* \XRPC IN */,
				_in_ XPVR_XCON_INFO_TYPE	info_type		/* \XRPC IN */,
				_out_ void 					*pXcon_info 	/* \XRPC OUT */);


/*==========================================================================*/


    /* \XRPC_OFF */
/* review buffer functions - replaced by XPVR_RB functions */
/*===========================================================================*/
/** @brief Initiates a review buffer recording.
 				This function is asynchronous, therefore the notify function is called when the request is completed.
				Replaced by XPVR_RB_StartReviewBuffer().
    @param[in] pSrc   		   Reference for the event on which to start recording the review buffer, i.e. the current event
 * 							on the service.
    @param[out] pRb_rec_xconn	  The unique handle that identifies the review buffer recording.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopReviewBuffer(), #E_XPVR_NOTIFY_START_REVIEW_BUFFER_RECORD
*/

XSTATUS XPVR_StartReviewBuffer (
		_in_ XLOCATOR *pSrc                               /* \XRPC IN */,
		_out_ XCONNECTION *pRb_rec_xconn                  /* \XRPC OUT */);


/*==========================================================================*/

/*===========================================================================*/
/** @brief Stops a review buffer recording.
    @param[in] pSrc	  The reference to the service on which the review buffer is recording.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StartReviewBuffer(), #E_XPVR_NOTIFY_STOP_REVIEW_BUFFER_RECORD

	This function is asynchronous, therefore the notify function is called when the request is completed.
 	Replaced by XPVR_RB_StopReviewBuffer().
  	@note This call will only stop the recording of the review buffer, but it will not stop the playback of the review buffer file.
*/
XSTATUS XPVR_StopReviewBuffer (_in_ XLOCATOR *pSrc                      /* \XRPC IN */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns information regarding the current review buffer recording.
    @param[in] pSrc    			   The reference to the service on which a review buffer is recording.
    @param[out] pReview_Buffer_id	  The identifier of the program currently recording on the specified review buffer.
    @param[out] pRb_rec_xconn		  The unique handle that identifies the review buffer recording for the specified review buffer.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetSaveRB_NumItems(), XPVR_IsInReviewBufferDepth()

	Replaced by XPVR_RB_GetReviewBufferInfo().
*/
XSTATUS XPVR_GetReviewBufferInfo (
		_in_ XLOCATOR *pSrc                                     /* \XRPC IN */,
		_out_ XPROGRAM_ID *pReview_Buffer_id                    /* \XRPC OUT */,
		_out_ XCONNECTION *pRb_rec_xconn                        /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Returns the total number of events within a review buffer recording, and the number of events that need to be saved.
    @param[in] pSrc    			   The reference to the service on which the review buffer is recording.
    @param[out] pSaveRB_NumItems	  The number of events that are to be saved from the review buffer recording.
    @param[out] pTotalRB_NumItems	  The total number of events in the review buffer recording.
    @return #XSTATUS_OK                Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see  XPVR_GetReviewBufferInfo(), XPVR_IsInReviewBufferDepth()

	Replaced by XPVR_RB_GetReviewBufferInfo().
*/
XSTATUS XPVR_GetSaveRB_NumItems (
		_in_ XLOCATOR *pSrc                              /* \XRPC IN */,
		_out_ XULONG *pSaveRB_NumItems                   /* \XRPC OUT */,
		_out_ XULONG *pTotalRB_NumItems                  /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playback of the specified review buffer recording from XTV Services.
    @param[in] play_dest     		  The destination of the playback.
    @param[in] pSrc    			  The reference to the service on which the review buffer is recording.
    @param[in] speed         		  The speed at which to start playing the review buffer recording.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @param[in] origin        		  The point from which the position_in_ms is derived.
    @param[in] position_in_ms		  The offset from which to play (in milliseconds).
    @param[out] pRb_play_xconn  	 The unique handle that identifies this playback request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_StartPlayEx(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called when the request is completed.
 	Replaced by XPVR_RB_StartPlayReviewBuffer().
  	@note In order to maintain the conflict functionality, XTV Services internally requests live viewing with #F_XPVR_LIVE_TUNER_ALLOCATE
  	turned on. It is the responsibility of the application to close this live viewing request when leaving the channel.
*/
XSTATUS XPVR_StartPlayReviewBuffer(
			_in_  XLOCATOR 		  *play_dest                   /* \XRPC IN */,
			_in_  XLOCATOR 		  *pSrc                  /* \XRPC IN */,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
                        _out_ XCONNECTION         *pRb_play_xconn                             /* \XRPC OUT */ );
/*==========================================================================*/

/* \XRPC_ON */
/*===========================================================================*/
/** @brief Checks if the xconnection is a connection used by the review buffer for recording or for playback.
    @param[in] xcon  The xconnection to check
	@param[out] pIsUsed XTRUE if the xconnection is part of the review buffer xconnections, XFALSE otherwise.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
PUBFUNC XSTATUS XPVR_IsXconUsedByReviewBuffer (_in_ XCONNECTION	xcon,
                                               _out_ XBOOL *pIsUsed                   /* \XRPC OUT */);
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the content available anywhere(local HDD, MRDVR...)  in the reach of the STB.
    @param[in] pSrc         Reference to the content to be viewed. Contains ARA URI as a file locator for play pbag program_type MRDVR and NULL for LOCAL.
    @param[in] pDest    		  Reference for the destination where the event will be viewed.
    @param[in] play_params   Other parameters required to start the play.
    @param[out] pPlay_handle   Pointer to the unique handle that identifies this play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
*/
XSTATUS XPVR_StartPlayProgramEx(
			_in_  XLOCATOR		 *pSrc 									   /* \XRPC IN */ ,
            _in_  XLOCATOR 	     *pDest                                        /* \XRPC IN */ ,
            _in_  XPVR_PLAY_PARAMS_HANDLE   play_params                               ,
            _out_ XCONNECTION        *pPlay_handle                                 /* \XRPC OUT */ );
/*==========================================================================*/


/*===========================================================================*/
/** @brief Starts playing the specified event from XTV Services.
    @param[in] prog_id         The identifier of the program to be played.
    @param[in] pDest    		  Reference for the destination where the event will be viewed.
    @param[in] speed           The speed at which to start playing the program.
The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
    @param[in] origin          The point from which the position_in_ms is derived.
    @param[in] position_in_ms  The offset from which to play (in milliseconds).
    @param[in] stop_mode       How the video is to be handled when the previous streaming is stopped (e.g. freezing the last frame).
    @param[out] pPlay_handle   Pointer to the unique handle that identifies this play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_START_PLAY

	This function is asynchronous, therefore the notify function is called
    when the request is completed.
	Replaced by XPVR_StartPlayEx().
*/
XSTATUS XPVR_StartPlay(
            _in_  XPROGRAM_ID      prog_id,
            _in_  XLOCATOR 	   *pDest                                /* \XRPC IN */,
            _in_  XLONG            speed,
            _in_  XPOSITION_OFFSET origin,
            _in_  XLONG            position_in_ms,
            _in_  XSTOP_MODE       stop_mode,
            _out_ XCONNECTION      *pPlay_handle                         /* \XRPC OUT*/ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the specified event from XTV Services.
    @param[in] prog_id         The identifier of the program to be played.
    @param[in] pDest    		  Reference for the destination where the event will be viewed.
    @param[in] pConfig_params   Extra parameters for the configuration.
    @param[out] pPlay_handle   Pointer to the unique handle that identifies this play request.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see XPVR_StopPlay(), XPVR_RB_StartPlayReviewBuffer(), #E_XPVR_NOTIFY_START_PLAY

 	This function is asynchronous, therefore the notify function is called
    when the request is completed.
	Replaced by XPVR_StartPlayProgram().
*/
XSTATUS XPVR_StartPlayEx(
            _in_  XPROGRAM_ID        prog_id,
            _in_  XLOCATOR 	     *pDest                                        /* \XRPC IN */ ,
            _in_  XPVR_PLAY_CONFIG   *pConfig_params                               /* \XRPC IN */ ,
            _out_ XCONNECTION        *pPlay_handle                                 /* \XRPC OUT */ );
/*==========================================================================*/

/*===========================================================================*/
/** @brief Starts playing the specified event from XTV Services.
    @param[in] prog_id        The identifier of the program.
	@param[out] pStartTime    Pointer to the returned start time of the program.
	@param[out] pEndTime      Pointer to the returned end time of the program.
    @return #XSTATUS_OK       Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
*/
XSTATUS XPVR_GetProgramStartEndRecordTime(	_in_ XPROGRAM_ID prog_id,
											_out_ XTIME *pStartTime			/* \XRPC OUT */,
											_out_ XTIME *pEndTime			/* \XRPC OUT */);
/*==========================================================================*/

/* 22032013: Change done for MRDVR CD:Bill On View Start */
/*===========================================================================*/
/** @brief Used to set the playposition offset.
    @param[in] prog_handle		For which playback instance the offset needs to be monitored
	@param[in] position_in_ms	What is the offset value
	@param[in] position_offset	Offset given is relative to what (beginning or end)
    @return #XSTATUS_OK       	Upon successful completion.
    @return Other #XSTATUSvalue	if an error occurred.
*/
XSTATUS XPVR_PlaySetTriggerOffset (
			_in_	XCONNECTION			play_handle						 	/* \XRPC IN */ ,
			_in_	XLONG				position_in_ms						/* \XRPC IN */ ,
			_in_	XPOSITION_OFFSET	position_offset 					/* \XRPC OUT */,
			_in_	XUSHORT				user_param							/* \XRPC OUT */,

			_in_ 	XPVR_OFFSET_NOTIFY_TYPE				notification_type 								/* \XRPC OUT */);
/*==========================================================================*/
/* 22032013: Change done for MRDVR CD:Bill On View End*/

#ifdef XTVSER_FEATURE_BDL
/*===========================================================================*/
/** @brief To check if the event is a BDL Event.
    @param[in] prog_id        The identifier of the program.
    @param[out] XBOOL    	  XTRUE : Event is a BDL event.
    						  XFALSE: Event is NOT a BDL event.
 */
/*==========================================================================*/
XBOOL XPVR_IsBDLEvent( _in_ XPROGRAM_ID prog_id);

#endif /* XTVSER_FEATURE_BDL */

XSTATUS XPVR_SwapLiveContext(_in_ XPVR_LIVE_SWAP_INFO* p_context_first, _in_ XPVR_LIVE_SWAP_INFO* p_context_second );

/*===========================================================================*/
/** @brief To update license information of a recording.
    @param[in] cat_handle     handle to the catalog that contains the program.
    @param[in] prog_handle    handle to program.
    @param[in] license_data   license.
    @param[in] license_length size of license data.
    @return #XSTATUS_OK         Upon successful completion.
    @return Other #XSTATUSvalue if an error occurred.
 */
/*==========================================================================*/

XSTATUS XPVR_SetLicenseData (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XUCHAR *license_data, _in_ XULONG license_length );

/*===========================================================================*/
/** @brief To retrieve license information of a recording.
    @param[in] cat_handle     handle to the catalog that contains the program.
    @param[in] prog_handle    handle to program.
    @param[out] license_data   license.
    @param[out] license_length size of license data.
    @return #XSTATUS_OK         Upon successful completion.
    @return Other #XSTATUSvalue if an error occurred.
 */
/*==========================================================================*/

XSTATUS XPVR_GetLicenseData (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XUCHAR *license_data, _in_ XULONG *license_length );

/*===========================================================================*/
/** @brief To copy license information of a recording to another.
    @param[in] src_record_folder_name     name of the source recording folder from which the license to be copied
    @param[in] dest_record_folder_name    name of the destination folder to which license to be coped
    @return #XSTATUS_OK         Upon successful completion.
    @return Other #XSTATUSvalue if an error occurred.
 */
/*==========================================================================*/

XSTATUS XPVR_CopyLicenseData (_in_ XUCHAR *src_record_folder_name, _in_ XUCHAR *dest_record_folder_name);

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StoreToCatalog( _in_ XPROGRAM_ID prog_id, XLONG last_play_pos);
 /*!<
  \Description: wrapper to catalog store of last played positiong
  \Parameters:
  \- Program Id prog_id
  \- LONG last_play_pos
  \Returns: XSTATUS_OK if ok, other if error
 */
/*==========================================================================*/

/*===========================================================================*/
/** @brief Request to trigger the follow me feature
	@param[in] xconn The xconnection of the live to be updated.

	@return #XSTATUS_OK Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
*/
XSTATUS XPVR_InitiateFollowMe(_in_ XCONNECTION xcon);

/*===========================================================================*/
/** @brief Request to retrieve the information about follow me
	@param[in] loc indicates source locator
	@param[in] info indicates information about the follow me feature

	@return #XSTATUS_OK Upon successful completion.
	@return Other #XSTATUS value if an error occurred.
*/
XSTATUS XPVR_GetFollowMeInfo(_in_ XLOCATOR *pSrc, _out_ XPVR_FOLLOW_ME_INFO *pInfo);

XSTATUS XPVR_IsMRDVR(_in_ XCONNECTION play_xcon, _out_ XBOOL *pIsMrdvr);

XSTATUS XPVR_PlayParamsSetRemoteLoggingContent (_in_ XPVR_PLAY_PARAMS_HANDLE play_params, _in_ XUCHAR* ex_content_logging_details, _in_ XULONG num_of_bytes);

PUBFUNC XSTATUS XPVR_GetRemotePlaybackDetails(_in_ XCONNECTION play_xcon, _out_ XPVR_REMOTE_PLAYBACK_DETAILS *remote_playback_det);

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PVR_H_ */

