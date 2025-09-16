/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: PVR panel API

  ===========================================================================
  VSS file:    $Workfile: pvr_panel.h $    $Revision: 49 $
  VSS last change:    $Author: Ymirsky $    $Date: 1/12/04 5:02p $    $Modtime: 1/12/04 4:40p $

\*****************************************************************************/

#ifndef _PVR_PANEL_H_
#define _PVR_PANEL_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define PANEL_MAX_XCONNECTIONS 	42
										/* max allowed number of configured xconnections
										  14 conn_id's times 3 (active & pending & only one
										  spare) assuming that only one more request can be
										  made before one of the two active xconnections is
										  released by the MW.. This spare depends on the
										  support of the MW implementation of 48.
										  (Sometimes 48 api can handle more than instances of
										  the same conn_id at a time. NDS core can handle
										  any number of pending xcons) */

/*****************************************************************************/
/* panel messages definitions */

/* panel notify callback function */
typedef XMSG	PANEL_MESSAGE;
typedef XSTATUS (PANEL_NotifyFunc) (PANEL_MESSAGE *params);


#define PANEL_MSG_CLASS(msg)			(msg)->msg_class
#define PANEL_MSG_TYPE(msg)				(msg)->type
#define PANEL_MSG_XCON(msg)				(msg)->info.l[0]

#define PANEL_MSG_DURATION(msg)			(msg)->info.l[1]
#define PANEL_MSG_REASON(msg)			(msg)->info.l[1]
#define PANEL_MSG_SPEED(msg)			(msg)->info.l[1]
#define PANEL_MSG_OFFSET(msg)			(msg)->info.l[1]
#define	PANEL_MSG_XCON_TYPE(msg)		(msg)->info.l[1]
#define	PANEL_MSG_CONTENT_INFO(msg)		(msg)->info.l[1]
#define	PANEL_MSG_NEW_EVENT_PAYLOAD(msg)	(msg)->info.l[1]
#define	PANEL_MSG_INTERRUPTION_REACHED_PAYLOAD(msg)	(msg)->info.l[1]

#define	PANEL_MSG_SIGNAL(msg)			(msg)->info.s[0]
#define	PANEL_MSG_TUNER(msg)			(msg)->info.s[1]

#define PANEL_MSG_HNSM_SESSION_HDL(msg)		(msg)->info.l[0]
#define PANEL_MSG_HNSM_REASON(msg)		(msg)->info.l[1]

/*****************************************************************************/
/* panel event info definitions */

/* event flags */
/* If this enum has changed please correct type2str.c file */
typedef enum PANEL_EVENT_STATUS_
{
    PANEL_EVENT_UNDEF = 0,	  /* For future use */
    PANEL_EVENT_AVAILABLE,      /* The EIT is currently available */
    PANEL_EVENT_NOT_AVAILABLE,	  /* The EIT is not currently availale */

	PANEL_EVENT_LAST			/* Last value of the enum */

} PANEL_EVENT_STATUS;

/* Event Info */
typedef struct PANEL_EVENT_INFO_
{
	XLOCATOR_EVENT			event;
	XTIME					start_time;
	XDURATION				duration;
	XBOOL					is_cached_valid;
	MW_CACHED_PRIVATE_DATA  cached;
	XBOOL					is_extended_valid;
	MW_EXTENDED_PRIVATE_DATA extended;
    XULONG					record_restrictions;
} PANEL_EVENT_INFO;



/*****************************************************************************/
/* signal state definitions */
/* If this enum has changed please correct type2str.c file */
typedef enum PANEL_SIGNAL_STATUS_ {
	PANEL_SIGNAL_STATUS_UNDEFINED = 0,

	PANEL_SIGNAL_STATUS_LOST,
	PANEL_SIGNAL_STATUS_GAINED,

	PANEL_SIGNAL_STATUS_LAST			/* Last value of the enum */

} PANEL_SIGNAL_STATUS;

/* Tuner Enum */
/* If this enum has changed please correct type2str.c file */
typedef enum PANEL_TUNER_ {
	PANEL_TUNER_UNDEFINED = 0,

	PANEL_TUNER_1,
	PANEL_TUNER_2,
	PANEL_TUNER_3,
	PANEL_TUNER_4,
	PANEL_TUNER_5,
	PANEL_TUNER_6,
	PANEL_TUNER_7,
	PANEL_TUNER_8,
	PANEL_TUNER_9,
	PANEL_TUNER_10,
	PANEL_TUNER_11,
	PANEL_TUNER_12,
	PANEL_TUNER_13,
	PANEL_TUNER_14,
	PANEL_TUNER_15,
	PANEL_TUNER_16,

	PANEL_TUNER_LAST			/* Last value of the enum */

} PANEL_TUNER;


/*****************************************************************************/
/* Connection type definitions */
/* If this enum has changed please correct type2str.c file */
typedef enum PANEL_XCON_TYPE_
{
	PANEL_XCON_TYPE_UNDEFINED = 0,
	PANEL_XCON_TYPE_RECORD,
	PANEL_XCON_TYPE_LIVE,	/* We don't make any diffrence between live1 and live2 */
	PANEL_XCON_TYPE_PLAY,	/* We don't make any diffrence between play1 and play2 */
	PANEL_XCON_TYPE_VOD_PLAY,
	PANEL_XCON_TYPE_TRANSCODE,
	PANEL_XCON_TYPE_TRANSFER,
	PANEL_XCON_TYPE_CSTREAMING,
	PANEL_XCON_TYPE_HTTPPLAY,
	PANEL_XCON_TYPE_LIVEHTTP,
	PANEL_XCON_TYPE_PLAYHTTP,
	PANEL_XCON_TYPE_UPLAY,
	PANEL_XCON_TYPE_ABRCONTENT,
	PANEL_XCON_TYPE_LIVETOHORIZONTAL,
	PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING,
	PANEL_XCON_TYPE_LTOHRB_NOTC,
        PANEL_XCON_TYPE_USB_CAM_LIVE,
	PANEL_XCON_TYPE_LAST		/* Last value of the enum */

} PANEL_XCON_TYPE;


/*****************************************************************************/
/* Connection status definitions */
/* If this enum has changed please correct type2str.c file */
typedef enum PANEL_XCON_STATUS_
{
	PANEL_XCON_STATUS_UNDEFINED = 0,
	PANEL_XCON_STATUS_CONFIGURING,
	PANEL_XCON_STATUS_CONFIGURED,
	PANEL_XCON_STATUS_ACTIVATING,
	PANEL_XCON_STATUS_ACTIVE,
	PANEL_XCON_STATUS_STOPPING,
	PANEL_XCON_STATUS_STOPPED,
	PANEL_XCON_STATUS_RELEASING,

	PANEL_XCON_STATUS_LAST			/* Last value of the enum */

} PANEL_XCON_STATUS;

/*****************************************************************************/
/* Message related definitions */
/* If this enum has changed please correct type2str.c file */
typedef enum PANEL_MSG_TYPE_ {

    PANEL_MSG_FIRST = E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_EXTERNAL_RANGE_START, /* Start value of the enum */

    /* XCON state related */
    PANEL_MSG_XCON_CONFIGURED,						/* PayLoad: XCON, XCON_TYPE */
    PANEL_MSG_XCON_ACTIVE,							/* PayLoad: XCON, XCON_TYPE */
    PANEL_MSG_XCON_UNEXPECTED_ACTIVE,				/* PayLoad: XCON, XCON_TYPE */
    PANEL_MSG_XCON_STOPPED,							/* PayLoad: XCON, XCON_TYPE */
    PANEL_MSG_XCON_RELEASED,						/* PayLoad: XCON, XCON_TYPE */

    /* XCON general related */
    PANEL_MSG_XCON_ERROR,							/* PayLoad: XCON, REASON */
    PANEL_MSG_XCON_WARNING,							/* PayLoad: XCON, REASON */

    /* Signal related */
    PANEL_MSG_SIGNAL_CHANGE,						/* PayLoad: TUNER, SIGNAL_STATUS */

    PANEL_MSG_LIVE_SPEED_CHANGED,					/*Introduced for Viasat OTT ABR */
    PANEL_MSG_LIVE_OFFSET_CHANGED,					/*Introduced for Viasat OTT ABR */
    PANEL_MSG_LIVE_BOF_REACHED,						/*Introduced for Viasat OTT ABR */
    PANEL_MSG_LIVE_EOF_REACHED,						/*Introduced for Viasat OTT ABR */
    PANEL_MSG_LIVE_SERVER_BUFFER_DEPTH_EXPIRED , 	/*Introduced for Viasat OTT ABR */


    /* Playback related */
    PANEL_MSG_PLAY_SPEED_CHANGED,					/* PayLoad: XCON, SPEED */
    PANEL_MSG_PLAY_OFFSET_CHANGED,					/* PayLoad: XCON, OFFSET */

    PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_1,		/* PayLoad: XCON, REASON */
    PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_2,		/* PayLoad: XCON, DURATION OFFSET */

    PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_1,		/* PayLoad: XCON, LONG (PROG ID) */
    PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_2,		/* PayLoad: XCON, DURATION OFFSET */

    PANEL_MSG_PLAY_CONTENT_INFO_REACHED,			/* PayLoad: XCON, CGMS_A bits */

    PANEL_MSG_PLAY_BOF_REACHED,						/* PayLoad: XCON */
    PANEL_MSG_PLAY_EOF_REACHED,						/* PayLoad: XCON */

    /* VOD Play related */
    PANEL_MSG_VOD_PLAY_SPEED_CHANGED,				/* PayLoad: XCON, SPEED */
    PANEL_MSG_VOD_PLAY_OFFSET_CHANGED,				/* PayLoad: XCON, OFFSET */

    PANEL_MSG_VOD_PLAY_BOF_REACHED,					/* PayLoad: XCON */
    PANEL_MSG_VOD_PLAY_EOF_REACHED,					/* PayLoad: XCON */

    /* Record related */
    PANEL_MSG_RECORD_EVENT_UPDATED,					/* PayLoad: XCON */
    PANEL_MSG_RECORD_EVENT_NEW,						/* PayLoad: XCON */
    PANEL_MSG_RECORD_EVENT_LINKED_AVAILABLE,		/* PayLoad: XCON */
    PANEL_MSG_RECORD_EVENT_UNAVAILABLE,				/* PayLoad: XCON */

    /*MR-DVR: Network playback reached end of buffer due to network bandwidth issue*/
    PANEL_MSG_NETWORK_PLAY_EOB_REACHED,				/* PayLoad: XCON */

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
    PANEL_MSG_TRANSCODE_EOF_REACHED,						/* PayLoad: XCON */
    PANEL_MSG_TRANSCODE_OFFSET_CHANGED,					/* PayLoad: XCON, OFFSET */
#endif
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
    PANEL_MSG_TRANSFER_EOF_REACHED,
    PANEL_MSG_NETWORK_TRANSFER_EOB_REACHED,
    PANEL_MSG_TRANSFER_OFFSET_CHANGED,
#endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
    PANEL_MSG_CSTREAMING_EOF_REACHED,
    PANEL_MSG_CSTREAMING_BOF_REACHED,
#endif
    PANEL_MSG_PLAY_OFFSET_REACHED,
    PANEL_MSG_ABR_VOD_BUFFER_UNDERFLOW,
    PANEL_MSG_ABR_VOD_UNDERFLOW_RECOVERED,
#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
    PANEL_MSG_XCON_EVENT,
#endif

/*ABR VOD related */
#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
    PANEL_MSG_ABRCONTPLAY_SPEED_CHANGED,
    PANEL_MSG_ABRCONTPLAY_POSITION_CHANGED,
    PANEL_MSG_ABRCONTPLAY_EOF_REACHED,
    PANEL_MSG_ABRCONTPLAY_BOF_REACHED,
    PANEL_MSG_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED,
    PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW,
    PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED,
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    PANEL_MSG_LIVETOHORIZONTAL_EOF_REACHED,
    PANEL_MSG_LIVETOHORIZONTAL_BOF_REACHED,
    PANEL_MSG_LTOHRB_NOTC_EOF_REACHED,
    PANEL_MSG_LTOHRB_NOTC_BOF_REACHED,
    PANEL_MSG_PLAYHTTP_EOF_REACHED,
    PANEL_MSG_PLAYHTTP_BOF_REACHED,
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
    PANEL_MSG_HTTPPLAY_EOF_REACHED,
    PANEL_MSG_HTTPPLAY_BOF_REACHED,
    PANEL_MSG_HTTPPLAY_SPEED_CHANGED,                   /* PayLoad: XCON, SPEED */
#endif
    PANEL_MSG_LIVE_XCONN_FULLY_CONFIGURED,
    PANEL_MSG_LAST                                      /* Last value of the enum */

} PANEL_MSG_TYPE;

/* Device user handle assigned to the pvr_record by xdevman */
extern XDEVMAN_USER_HANDLE pvp_phDeviceUser;


/*****************************************************************************/
/* power On/Off related definitions */

typedef XSHORT XPVR_DRIVE_HANDLE; /* PANEL_PowerDeviceON/OFF internal handle
								   for drive. Negative as ILLEGAL value */
#define XPVR_DRIVE_HANDLE_ILLEGAL -1 /* ILLEGAL drive handle */

/* The subcomponents/modules that need to call PowerDeviceON/OFF.
   If a subcomponent/module forgot to ON/OFF, and it needed to be seen at
   debug, then more values in this enum means more granularity in debuging.*/
typedef enum XPVR_DRIVE_USER_ {
	E_XPVR_DRIVE_USER_RECORD_CAS_PVPDISK,
	E_XPVR_DRIVE_USER_PLAY,
	E_XPVR_DRIVE_USER_LAST
} XPVR_DRIVE_USER;



/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************/
/* module general functions */


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Init(XSYSTEM_MODE_BITMASK mode);
/*!<
  \Description: Initialize module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Shut(void);
/*!<
  \Description: Terminate module
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_DebugDisplay(void);
/*!<
  \Description: Print module debug info
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_ReceiveMessage( _in_ XMSG * pMsg);
/*!<
  \Description: This function should be called by PSC to pass over
                panel messages that were receive on the PSC msg loop
  \Parameters:
      \- pMsg : The message
  \Returns: None
  \Note:
		The PSC should expect that this call will ACQ a semaphore
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetDebugString(_in_  int countRequested, _out_ char *str);
/*!<
  \Description: This function is called to get string for debug
  \Parameters:
  \Returns: None
  \Note:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AddNotifyClient (_in_  PANEL_NotifyFunc *func);
/*!<
  \Description: Add a callback function to receive module notifications
  \Parameters:
      \- func : notify callback function
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured

  \Note:
		The callback function MAY NOT MAKE ANY CALLS TO THE
		PANEL API !
\*===========================================================================*/


/*****************************************************************************/
/* xconnection configuration functions */


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordConfigure(
									   _in_  XCONNID	con_id,
									   _in_  XLOCATOR	*src,
									   _in_  XLOCATOR	*dest,
									   _in_  XUCHAR     *rec_file_name,
										_in_	XULONG Tuner_num,
									   _out_ XCONNECTION	*pRec_xcon);
/*!<
  \Description: Configure a recording xconnection
  \Parameters:
      \- con_id : connection id to use for the configuration
      \- src : recording source
      \- dest : recording destination
      \- pRec_xcon : pointer to the returned recording xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_  XLONG	speed,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION	offset,
									 _in_  XBOOL is_uplayer,
                                                                         _in_ XCONNECTION subt_reuse_xcon,
									 _out_ XCONNECTION	*pPlay_xcon);
/*!<
  \Description: Configure a playback xconnection
  \Parameters:
      \- con_id : connection id to use for the configuration
      \- src : playback source
      \- dest : playback destination
      \- speed : play speed
      \- offset_type : offset type
      \- offset : play offset, in millisecs
      \- pPlay_xcon : pointer to the returned playback xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_  XLONG	speed,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION	offset,
									 _out_ XCONNECTION	*pVODPlay_xcon);
/*!<
  \Description: Configure a playback xconnection
  \Parameters:
      \- con_id : connection id to use for the configuration
      \- src : VOD playback source
      \- dest : VOD playback destination
      \- speed : play speed
      \- offset_type : offset type
      \- offset : play offset, in millisecs
      \- pPlay_xcon : pointer to the returned playback xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_  XLONG	speed,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION offset,
									 _in_  XBOOL is_ulive,
									 _in_  XULONG Tuner_num,
									 _out_ XCONNECTION	*pLive_xcon);
/*!<
  \Description: Configure a live xconnection
  \Parameters:
      \- con_id : connection id to use for the configuration
      \- src :
      \- dest :
      \- speed: Speed for the IP live connection.
      \- offset_type: Offset tpe(from start/current/end) for the IP live connection.
      \- offset: offset from which to start the live for the IP live connection.
      \- pLive_xcon : pointer to the returned live xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
PUBFUNC XSTATUS PANEL_TransferConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _in_  XULONG byte_offset,
									 _out_ XCONNECTION	*pTransfer_xcon);
PUBFUNC XSTATUS PANEL_TransferStop (_in_  XCONNECTION	xcon, _in_  XSTOP_MODE   stop_mode, _in_ XULONG 	stop_reason);
#endif


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LivePreRunCon(_in_ XUSHORT con_entry);

/*!<
  \Description: This function is called to set the speed and position for Xconnection before calling
    the run.
  \Parameters:
      \- con_entry : the index in the connection array of xcon for which to set the speed and position
  \Returns: X_OK - all is well
	Otherwise - an error happend
\*===========================================================================*/

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveSelectAVService(
						 _in_  XCONNECTION	Live_xcon,
						 _in_  XLOCATOR	*src,
						 _in_  XLONG	speed,
						 _in_  XPOSITION_OFFSET	offset_type,
						 _in_  XDURATION offset);
/*!<
  \Description: Select an AV service on the existing xcon
  \Parameters:
      \- Live_xcon : Xconnection which is currently configured with another source and in the stopped stage
      \- src : Source loactor
      \- speed : Speed with which to start the live
      \- offset_type : Type of Offset
      \- offset :  offset from where to start the live
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/
#endif

/*****************************************************************************/
/* recording xconnection functions */


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetRealStartTime (_in_  XCONNECTION rec_xcon,
											   _out_ XTIME *pReal_start_time);
/*!<
  \Description: Get the real start time on a recording xconnection
  \Parameters:
      \- rec_xcon : recording xconnection
      \- pReal_start_time : pointer to the returned real start time
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetRealEndTime(_in_  XCONNECTION rec_xcon,
											_out_ XTIME *pReal_end_time);
/*!<
  \Description: Get the real end time on a recording xconnection
  \Parameters:
      \- rec_xcon : recording xconnection
      \- pReal_end_time : pointer to the returned real end time
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetEventCurrentStatus (_in_  XCONNECTION	rec_xcon,
												 _out_ PANEL_EVENT_STATUS *pEvent_status);
/*!<
  \Description: Get the EIT current status on a recording xconnection
  \Parameters:
      \- rec_xcon : recording xconnection
      \- pEIT_status : pointer to the returned EIT status
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetEventInfo(_in_  XCONNECTION rec_xcon,
										 _out_ PANEL_EVENT_INFO *pEventInfo);
/*!<
  \Description: Get the Event info on a recording xconnection
  \Parameters:
      \- rec_xcon  : recording xconnection
      \- pEventInfo: pointer to the returned event info
  \Returns: XSTATUS_OK on successful completion
			other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RecordGetLinkedInfo(_in_  XCONNECTION	rec_xcon,
										  _out_ PANEL_EVENT_INFO *pLinkedEventInfo);
/*!<
  \Description: Get the linked event info on a recording xconnection
  \Parameters:
      \- rec_xcon : recording xconnection
      \- pLinkedEventInfo : pointer to the returned linked event info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured (or linked info unavailable)
\*===========================================================================*/


/*live abr xcon functions:ADDED during Viasat OTT*/
/*===========================================================================*/

PUBFUNC XSTATUS PANEL_LiveSetSpeed(_in_  XCONNECTION	 live_xcon,
										   _in_  XLONG			speed);

/*!<
  \Description: Sets the speed for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
      \- con_entry : The connection for the setting
      \- speed :    The speed to set
	  \- send_message : Whether or not to send the clients a message of speed changed, in case
	                    XMW_CONN_SetSpeed returned OK. (ASYNC messages are always sent)
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned

\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveSetOffset(_in_  XCONNECTION	live_xcon,
											  _in_  XPOSITION_OFFSET	offset_type,
											  _in_  XDURATION	offset);
/*!<
  \Description: Sets the position for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
      \- live_xcon : The live xconnection
      \- offset_type : The offset type (beginning, current or end)
     \- offset		 : The offset (Dough!)

  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*===========================================================================*/

PUBFUNC XSTATUS PANEL_LiveSetIpLive(_in_  XCONNECTION	live_xcon,
									_in_  XULONG	is_ip_live);
/*!<
  \Description: Sets the type of the IP Live connection
  \Parameters:
      \- live_xcon : Live xconnection
      \- is_ip_live: Is IP live or not
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveOnActive(_in_ XUSHORT con_entry);
/*!<
  \Description: Start the Live postion polling
  \Parameters:
      \- live_xcon : Live xconnection
   \Returns: X_OK
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalLiveEofMsg(_in_ XMSG * pMsg, _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the internal panel msg 'EOF' for live xcon (originated from 48 api) :Introduced during OTT
  \Parameters:
      \- pMsg : The panel internal msg
  \Returns: None
\*===========================================================================*/


/*===========================================================================*/

PUBFUNC void PANEL_HandleInternalLiveSpeedMsg(_in_ XMSG * pMsg,
														 _in_ XUSHORT con_entry);
/*!<
  \Description: Handles the live speed notification. Will handle the request counter and messages
				to the clients
  \Parameters:
	  \- pMsg : The XMSG
	  \- con_entry :	INdex in the Pannel connection array
 \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalLivePositionMsg(_in_ XMSG * pMsg,
															_in_ XUSHORT con_entry);
/*!<
  \Description: Handle the live position message. Will handle the request counter and messages
				to the clients
  \Parameters:
	  \- pMsg : The XMSG
	  \- con_entry :	INdex in the Pannel connection array
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveGetSpeed(_in_	XCONNECTION	live_xcon,
								   _out_ XLONG			*pSpeed);
/*!<
  \Description: Gets the speed for a connection.
  \Parameters:
	  \- live_xcon : The live xconnection
	  \- pspeed :	The speed of the xconnection
  \Returns: X_OK for success, All others indicate error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_LiveGetOffset(_in_  XCONNECTION	live_xcon,
									 _out_ XDURATION	*pOffset);
/*!<
  \Description: Gets the speed for a connection.
  \Parameters:
	  \- live_xcon : The live xconnection
	  \- pOffset :	The offset of the xconnection
  \Returns: X_OK for success, All others indicate error
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PANEL_LiveGetOffsetBasedPosition(_in_  XCONNECTION	live_xcon,
									 _in_ XPOSITION_OFFSET from_where, _out_ XDURATION	*pPosition);

/*!<
  \Description: Gets the position  for a connection.
  \Parameters:
	  \- live_xcon : The live xconnection
	  \- from_where : offset from which is returned
	  \- pPosition :	The position of the stream
  \Returns: X_OK for success, All others indicate error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_HandleInternalLiveAlarm(_in_ XMSG * pMsg);
/*!<
  \Description: Handles the Live position polling Alarm.
  \Parameters:
	  \- pMsg : Pointer to XMSG containing the Alarm message
  \Returns: Void
\*===========================================================================*/

/*===========================================================================*/


PUBFUNC XSTATUS PANEL_LiveSetPosition(_in_  XCONNECTION	live_xcon,
											  _in_  XPOSITION_OFFSET	offset_type,
											  _in_  XDURATION	offset);
/*!<
  \Description: Sets the position for a connection. Will handle the request counter and messages
                to the clients
  \Parameters:
      \- con_entry : The connection for the setting
      \- offset_type : The offset type (beginning, current or end)
	  \- offset		 : The offset (Dough!)
 	  \- send_message : Whether or not to send the clients a message of speed changed, in case
	                    XMW_CONN_SetPosition returned OK. (ASYNC messages are always sent)
  \Returns: X_OK for success, All others indicate error
            Note: XSTATUS_ASYNCHRONOUS never returned
\*---------------------------------------------------------------------------*/


/*****************************************************************************/
/* playback xconnection functions */


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlaySetSpeed(_in_  XCONNECTION	play_xcon,
									_in_  XLONG			speed);
/*!<
  \Description: Set the speed on a playback xconnection
  \Parameters:
      \- play_xcon : playback xconnection
      \- speed : playback speed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayGetSpeed(_in_	XCONNECTION	play_xcon,
									_out_ XLONG			*pSpeed);
/*!<
  \Description: Get the speed on a playback xconnection
  \Parameters:
      \- play_xcon : playback xconnection
      \- pSpeed : pointer to the returned playback speed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayIsWaitingSpeedRequest(_in_  XCONNECTION	play_xcon,
												 _out_ XBOOL	*pIs_speed_request);
/*!<
  \Description: Check if a playback xconnection is executing a "set speed" request
  \Parameters:
      \- play_xcon : playback xconnection
      \- pIs_speed_request : pointer to the returned result
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlaySetOffset(_in_  XCONNECTION	play_xcon,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION	offset);
/*!<
  \Description: Set the offset on a playback xconnection
  \Parameters:
      \- play_xcon : playback xconnection
      \- offset_type : offset type
      \- offset : playback offset, in millisecs
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PositionMonitoring ( _in_ XCONNECTION 	play_xcon, XBOOL enable );
/*!<
  \Description: Set the offset on a playback xconnection
  \Parameters:
      \- play_xcon : playback xconnection
      \- offset_type : offset type
      \- offset : playback offset, in millisecs
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayGetOffset(_in_  XCONNECTION	play_xcon,
									 _out_ XDURATION	*pOffset);
/*!<
  \Description: Get the offset on a playback xconnection
  \Parameters:
      \- play_xcon : playback xconnection
      \- pOffset : pointer to the returned playback offset
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayIsWaitingOffsetRequest(_in_  XCONNECTION	play_xcon,
												  _out_ XBOOL	*pIs_offset_request);
/*!<
  \Description: Check if a playback xconnection is executing a "set offset" request
  \Parameters:
      \- play_xcon : playback xconnection
      \- pIs_offset_request : pointer to the returned result
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
/*****************************************************************************/
/* Transcode xconnection functions */

/*===========================================================================*/

PUBFUNC XSTATUS PANEL_TranscodeConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _out_ XCONNECTION	*xcon,
									 _in_	XBOOL	is_partial_transcoding,
									 _in_	XDURATION	start_offset_in_ms,
									 _in_	XDURATION	end_offset_in_ms);
/*!<
  \Description: Configures the Transcode connection
  \Parameters:
	  \- con_id : connid to core
	  \- src     : Source locator
	  \- dest   : Destination locator
	  \- xconn : created xconnection
	  \- is_partial_transcoding : set if part of rb
	  \- start_offset_in_ms : start boundary of file
	  \- end_offset_in_ms : end boundary of file
  \Returns: XSTATUS_OK for success, other for error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_TranscodeStop(_in_ XCONNECTION xcon, XSTOP_MODE stop_mode);
/*!<
  \Description: Stops the transcode xconnection
  \Parameters:
      \- xcon : Xconnection to stop
	\- stop_mode : stop mode
  \Returns: XSTATUS_OK for success, other for error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_TranscodeGetOffset(_in_  XCONNECTION 	tc_xcon,
									 _out_ XDURATION	*pOffset);
/*!<
  \Description: Gets the current transcode offset
  \Parameters:
      \- tc_xcon : transcoding xconnection
  	\- pOffset : offset to send
  \Returns: XSTATUS_OK for success, other for error
\*===========================================================================*/
#endif


/*****************************************************************************/
/* VOD play xconnection functions */


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlaySetSpeed(_in_  XCONNECTION	VODPlay_xcon,
									_in_  XLONG			speed);
/*!<
  \Description: Set the speed on a VOD play xconnection
  \Parameters:
      \- VODPlay_xcon : VOD play xconnection
      \- speed : VOD play speed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayGetSpeed(_in_	XCONNECTION	VODPlay_xcon,
									_out_ XLONG			*pSpeed);
/*!<
  \Description: Get the speed on a VOD play xconnection
  \Parameters:
      \- VODPlay_xcon : VOD play xconnection
      \- pSpeed : pointer to the returned play speed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayIsWaitingSpeedRequest(_in_  XCONNECTION	VODPlay_xcon,
												 _out_ XBOOL	*pIs_speed_request);
/*!<
  \Description: Check if a VOD play xconnection is executing a "set speed" request
  \Parameters:
      \- VODPlay_xcon : VOD play xconnection
      \- pIs_speed_request : pointer to the returned result
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlaySetOffset(_in_  XCONNECTION	VODPlay_xcon,
									 _in_  XPOSITION_OFFSET	offset_type,
									 _in_  XDURATION	offset);
/*!<
  \Description: Set the offset on a VOD play xconnection
  \Parameters:
      \- VODPlay_xcon : VOD play xconnection
      \- offset_type : offset type
      \- offset : VOD play offset, in millisecs
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayGetOffset(_in_  XCONNECTION	VODPlay_xcon,
									 _out_ XDURATION	*pOffset);
/*!<
  \Description: Get the offset on a VOD play xconnection
  \Parameters:
      \- VODPlay_xcon : VOD play xconnection
      \- pOffset : pointer to the returned VOD play offset
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_VODPlayIsWaitingOffsetRequest(_in_  XCONNECTION	VODPlay_xcon,
												  _out_ XBOOL	*pIs_offset_request);
/*!<
  \Description: Check if a VDO play xconnection is executing a "set offset" request
  \Parameters:
      \- VODPlay_xcon : VOD play xconnection
      \- pIs_offset_request : pointer to the returned result
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* xconnection general functions */


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllowRun(_in_  XCONNECTION     xcon);
/*!<
  \Description: Allow a configured xconnection to run
  \Parameters:
      \- xcon : xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Stop(_in_  XCONNECTION	xcon,
							   _in_  XSTOP_MODE   stop_mode);
/*!<
  \Description: Stop a configured xconnection
  \Parameters:
      \- xcon : xconnection
      \- stop_mode : stop mode (if relevant)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllowRelease(_in_  XCONNECTION	xcon);
/*!<
  \Description: Allow a configured xconnection to be released
  \Parameters:
      \- xcon : xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetConIdByXcon(_in_  XCONNECTION	xcon,
										_out_ XCONNID	*pCon_id);
/*!<
  \Description: Get the connection id on a configured xconnection
  \Parameters:
      \- xcon : xconnection
      \- pCon_id : pointer to the returned connection id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXconByConId(_in_  XCONNID		con_id,
									 _out_ XCONNECTION	*pXcon_active,
									 _out_ XCONNECTION	*pXcon_pending);
/*!<
  \Description: Get the active and pending xconnection that use the connection id
  \Parameters:
      \- pXcon_active : pointer to the returned active xconnection (or XCONNECTION_INVALID if none)
      \- pXcon_pending : pointer to the returned pending xconnection (or XCONNECTION_INVALID if none)
      \- con_id : connection id
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetTunerNumByConnId( _in_ XCONNID con_id, _out_ PANEL_TUNER *pTuner );
/*!<
  \Description: Get the tuner number on a XConnID
  \Parameters:
      \- con_id : the XConnection ID
	  \- tuner : the tuner number
  \Returns: X_OK
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXconMWInfo (_in_  XCONNECTION		 xcon,
									 _out_ MW_XCONN_INFO	*pMw_xconn_info);
/*!<
  \Description: Get middleware info on a configured xconnection
  \Parameters:
      \- connection : xconnection
      \- pMw_xconn_info : pointer to the returned middleware info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetStreamComponentInfo (_in_  XCONNECTION	xcon,
								  		_in_  MW_STREAM_COMPONENT_REF	*component_ref,
										_out_ XBOOL	*pIs_running,
										_out_ MW_STREAM_COMPONENT_DATA	*pComponent_data);
/*!<
  \Description: Query stream component middleware data on a configured xconnection
  \Parameters:
      \- xcon : xconnection
      \- component_ref : middleware strem component reference
      \- pIs_running : pointer to the returned "is running" flag
      \- pComponent_data : pointer to the returned component data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS PANEL_StoreMetadataBlob (
									_in_ 	XCONNECTION 	xcon,
									_in_	PSC_BOOKMARK	type,
									_in_	char            *pDataBuffer,
									_in_  	unsigned int    bufferLength,
									_in_    XBOOL   append_during_rec);
/*!<
  \Description: Store metadata blob on a configured xconnection
  \Parameters:
      \- xcon : xconnection
      \- type : data type
      \- info : data info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StoreMetaData(_in_  XCONNECTION xcon,
									 _in_  PSC_BOOKMARK type,
									 _in_  XULONG info);
/*!<
  \Description: Store metadata on a configured xconnection
  \Parameters:
      \- xcon : xconnection
      \- type : data type
      \- info : data info
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_ResetMetaDataTimeBase(_in_ XUCHAR	*file_name, _out_ XULONG *TimeBaseOffset);
/*!<
  \Description: Resets the Metadata time base of a file to 0..
  \Parameters:
      \- file_name : The filename to rebase
      \- TimeBaseOffset : The old timebase (0 in case of an error)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXConStatus(_in_ XCONNECTION xcon,
									_out_ PANEL_XCON_STATUS *pXcon_status);
/*!<
  \Description: Gets the current XConnection status
  \Parameters:
      \- xcon : The xconnection in question
      \- pXcon_status : The status of the xconnection
  \Returns: XSTATUS_OK if the xcon was found
        other XSTATUS value if error occured
\*===========================================================================*/

#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsLiveXconReUsable(_in_ XCONNECTION	xcon);
/*!<
  \Description: Checks whether the given Xcon can be reused for starting another live
  \Parameters:
      \- xcon : The xconnection to be checked for the reusability
  \Returns: XTRUE if the xcon can be reused
        	 : XFALSE on all other cases

\*===========================================================================*/
#endif

/*===========================================================================*/

PUBFUNC XSTATUS PANEL_GetXConsByType(_in_  PANEL_XCON_TYPE xcon_type,
									 _in_  unsigned short  max_array_size,
									 _out_ XCONNECTION    *pXcon_array,
									 _out_ unsigned short *pReturned_array_size);
/*!<
  \Description: Gets the all the xconnection of a certain type (record, live or playback)
  \Parameters:
      \- xcon_type : The type of the xconnections wanted
      \- max_array_size : The maximum number xconnections to return
      \- pXcon_array : A pointer to a PRE-ALLOCATED array of xconnections to be filled by this
	                   function
      \- pReturned_array_size : The number of xconnection actually returned in the array above
  \Returns: XSTATUS_OK if all is well, XSTATUS_ERROR may indicate that there were more
            xconnections than max_array_size
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetXConType (_in_  XCONNECTION	  xcon,
								   _out_ PANEL_XCON_TYPE *pXcon_type);
/*!<
  \Description: Get the type of an XConnection (record, live or playback)
  \Parameters:
      \- xcon : The xconnection in question
      \- pXcon_type : The type returned
  \Returns: XSTATUS_OK if all is well, other status indicate a non existing xcon
\*===========================================================================*/

/*****************************************************************************/
/* Tuner functions */

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetSignalStatus(_in_  PANEL_TUNER tuner,
									  _out_ PANEL_SIGNAL_STATUS *pSignal_status);
/*!<
  \Description: Gets the current signal status on a specified tuner
  \Parameters:
      \- tuner : The tuner in question
      \- pSignal_status : The returned status
  \Returns: XSTATUS_OK if all is well, other status indicate an error
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsTunerUsed(_in_  PANEL_TUNER tuner);
/*!<
  \Description: Gets the current tuner use on a specified tuner
  \Parameters:
      \- tuner : The tuner in question
  \Returns: XTRUE if tuner in use, or XFALSE if not use
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllowMWStop ( _in_ XCONNECTION xcon,  _in_ XBOOL is_stop_allowed);
/*!<
  \Description: Set the software download control
  \Parameters:
      \- is_stop_allowed : software download control
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* Disk related functions */

/*===========================================================================*/
XSTATUS PANEL_GetFileDuration  (_in_  XUCHAR* file_name ,
								_out_ XDURATION *pDuration);
/*!<
  \Description: Returns a file's duration
  \Parameters:
      \- file_name : The requested file name
      \- pDuration : The returned duration (0 - in case of error)
  \Returns: THIS FUNCTION ALWAYS RETURNS XSTATUS_OK
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PANEL_GetFileDurationEx  (_in_  XUCHAR* file_name ,
								_out_ XDURATION *pDuration);
/*!<
  \Description: Returns a file's duration
  \Parameters:
      \- file_name : The requested file name
      \- pDuration : The returned duration (0 - in case of error)
  \Returns: THIS FUNCTION ALWAYS RETURNS XSTATUS_OK
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PANEL_CutFile  (_in_  XUCHAR* file_name ,
						_in_  XPOSITION_OFFSET offset_type,
						_in_  XDURATION duration,
						_out_ XDURATION * pReal_cut_position);
/*!<
  \Description: Cuts on a file
  \Parameters:
      \- file_name : The file to cut
      \- offset_type : The offset type of the duration
      \- duration : The duration point to cut
      \- pReal_cut_position : The real cut position chosen
							  (0 - in case of error)
  \Returns: THIS FUNCTION ALWAYS RETURNS XSTATUS_OK
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PANEL_CutAndSaveFile  ( _in_  XUCHAR* file_name,
								_in_  XUCHAR* save_file_name,
								_in_  XPOSITION_OFFSET offset_type,
								_in_  XDURATION duration,
								_out_ XDURATION *pReal_cut_position) ;
/*!<
  \Description: Cuts a file and saves the cut section
  \Parameters:
      \- file_name : The file to cut
      \- save_file_name : The new file to create
      \- offset_type : The offset type of the duration
      \- duration : The place to cut
      \- pReal_cut_position : The real cut position
  \Returns: XSTATUS_OK on success, other values indicate error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PANEL_RenameFile  (_in_ XUCHAR* current_file_name,
						   _in_ XUCHAR* new_file_name);
/*!<
  \Description: Renames a file
  \Parameters:
      \- current_file_name : Current file name
      \- new_file_name : New file name
  \Returns: XSTATUS_OK on success, other values indicate error
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PANEL_DeleteFile  (_in_  XCHAR* file_name) ;
/*!<
  \Description: Deletes a file
  \Parameters:
      \- file_name : The file to delete
  \Returns: THIS FUNCTION ALWAYS RETURNS XSTATUS_OK
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PANEL_GetFileSize (_in_  XUCHAR* file_name,
						   _out_ XULONG *size);
/*!<
  \Description: Gets the size of a file
  \Parameters:
      \- file_name : The requested file name
      \- size : The returned size of the file
  \Returns: THIS FUNCTION ALWAYS RETURNS XSTATUS_OK
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_PlayGetOffsetAndRecordTime(_in_  XCONNECTION	play_xcon,
									 _out_ XDURATION /*XLONG*/	*pOffset,
									 _out_ XTIME	*pRecord_time);
/*!<
  \Description: Get the current offset and its record time (UTC) on a playback xconnection
  NOTE: The offset returned by this API is not synchronized with offset notifications and
  the PANEL_GetOffset API.
  \Parameters:
      \- play_xcon : playback xconnection
      \- pOffset : pointer to the returned playback offset (millisecs from file start)
      \- pRecord_time: pointer to the returned recording time (UTC) of the offset
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS PANEL_IsFileExist (_in_  XUCHAR* file_name,
						   _out_ XBOOL *pIs_exist);
/*!<
  \Description: Gets whether file exists.
  \Parameters:
      \- file_name : The requested file name
      \- pIs_exist : XTRUE if file exists, XFALSE otherwise
  \Returns: THIS FUNCTION ALWAYS RETURNS XSTATUS_OK
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PANEL_PowerDeviceON (_in_ XPVR_DRIVE_USER deviceUserIndex,
									 _in_ XPVR_DRIVE_HANDLE driveHandle);
/*!<
  \Description: Request and wait for powering the needed drive on.
  Whatever or not an actual ON was needed and took place, is unknown
  (e.g. if other components also need that drive, and the power was already on).
  \Parameters:
      \- deviceUserIndex : identifies the user of the drive (see XPVR_DRIVE_USER for examples).
      \- driveHandle : the drive's handle.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PANEL_PowerDeviceOFF (_in_ XPVR_DRIVE_USER deviceUserIndex,
									  _in_ XPVR_DRIVE_HANDLE driveHandle);

/*!<
  \Description: Request to power OFF the drive as it no longer needed.
  Whatever or not an actual OFF was needed and took place, is unknown
  \Parameters:
      \- deviceUserIndex : identifies the user of the drive.
      \- driveHandle : the drive's handle.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PKGFUNC XSTATUS PANEL_FindDriveHandle(_in_ XUCHAR* driveLetter,
									  _out_ XPVR_DRIVE_HANDLE* driveHandle);

/*
 * @param driveLetter the drive name, see XDEVMAN for more details.
 * @return driveHandle the drive's handle, if return stat X_OK.
 * @return XSTATUS as usual.
 */
/*!<
  \Description: Find the driveHandle of the given driveLetter.
  NOTE: the driveHandle is a warpper of XDEVMAN's XDEVMAN_LOGICAL_DEVICE_HANDLE
  \Parameters:
	  \- driveLetter : the drive's name.
  \Returns:
	  \- driveHandle : return the drive's handle.
        XSTATUS_OK on successful completion
		other XSTATUS value if error occured
\*===========================================================================*/

#endif /* _PVR_PANEL_H_ */

