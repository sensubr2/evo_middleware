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

#define PANEL_MAX_XCONNECTIONS		15 
										/* max allowed number of configured xconnections 
										  5 conn_id's times 3 (active & pending & only one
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


#define PANEL_MSG_CLASS(msg)			(msg)->class
#define PANEL_MSG_TYPE(msg)				(msg)->type
#define PANEL_MSG_XCON(msg)				(msg)->info.l[0]

#define PANEL_MSG_DURATION(msg)			(msg)->info.l[1]
#define PANEL_MSG_REASON(msg)			(msg)->info.l[1]
#define PANEL_MSG_SPEED(msg)			(msg)->info.l[1]
#define PANEL_MSG_OFFSET(msg)			(msg)->info.l[1]
#define	PANEL_MSG_XCON_TYPE(msg)		(msg)->info.l[1]
#define	PANEL_MSG_NEW_EVENT_PAYLOAD(msg)	(msg)->info.l[1]
#define	PANEL_MSG_INTERRUPTION_REACHED_PAYLOAD(msg)	(msg)->info.l[1]


#define	PANEL_MSG_SIGNAL(msg)			(msg)->info.s[0]
#define	PANEL_MSG_TUNER(msg)			(msg)->info.s[1]


/*****************************************************************************/
/* panel event info definitions */

/* event flags */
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
} PANEL_EVENT_INFO;

/*****************************************************************************/
/* signal state definitions */

typedef enum PANEL_SIGNAL_STATUS_ {
	PANEL_SIGNAL_STATUS_UNDEFINED = 0,

	PANEL_SIGNAL_STATUS_LOST,
	PANEL_SIGNAL_STATUS_GAINED,

	PANEL_SIGNAL_STATUS_LAST			/* Last value of the enum */

} PANEL_SIGNAL_STATUS;

/* Tuner Enum */

typedef enum PANEL_TUNER_ {
	PANEL_TUNER_UNDEFINED = 0,
	PANEL_TUNER_1,
	PANEL_TUNER_2,

	PANEL_TUNER_LAST			/* Last value of the enum */

} PANEL_TUNER;


/*****************************************************************************/
/* Connection type definitions */
typedef enum PANEL_XCON_TYPE_
{
	PANEL_XCON_TYPE_UNDEFINED = 0,
	PANEL_XCON_TYPE_RECORD,
	PANEL_XCON_TYPE_LIVE,
	PANEL_XCON_TYPE_PLAY,

	PANEL_XCON_TYPE_LAST		/* Last value of the enum */

} PANEL_XCON_TYPE;


/*****************************************************************************/
/* Connection status definitions */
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
typedef enum PANEL_MSG_TYPE_ {

	PANEL_MSG_FIRST = E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_EXTERNAL_RANGE_START, /* Start value of the enum */

	/* XCON state related */
	PANEL_MSG_XCON_CONFIGURED,						/* PayLoad: XCON, XCON_TYPE */
	PANEL_MSG_XCON_ACTIVE,							/* PayLoad: XCON, XCON_TYPE */
	PANEL_MSG_XCON_STOPPED,							/* PayLoad: XCON, XCON_TYPE */
	PANEL_MSG_XCON_RELEASED,						/* PayLoad: XCON, XCON_TYPE */

	/* XCON general related */
	PANEL_MSG_XCON_ERROR,							/* PayLoad: XCON, REASON */
	PANEL_MSG_XCON_WARNING,							/* PayLoad: XCON, REASON */

	/* Signal related */
	PANEL_MSG_SIGNAL_CHANGE,						/* PayLoad: TUNER, SIGNAL_STATUS */

	/* Playback related */
	PANEL_MSG_PLAY_SPEED_CHANGED,					/* PayLoad: XCON, SPEED */
	PANEL_MSG_PLAY_OFFSET_CHANGED,					/* PayLoad: XCON, OFFSET */

	PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_1,		/* PayLoad: XCON, REASON */
	PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_2,		/* PayLoad: XCON, DURATION OFFSET */

	PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_1,		/* PayLoad: XCON, LONG (PROG ID) */
	PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_2,		/* PayLoad: XCON, DURATION OFFSET */

	PANEL_MSG_PLAY_BOF_REACHED,						/* PayLoad: XCON */
	PANEL_MSG_PLAY_EOF_REACHED,						/* PayLoad: XCON */

	/* Record related */
	PANEL_MSG_RECORD_EVENT_UPDATED,					/* PayLoad: XCON */
	PANEL_MSG_RECORD_EVENT_NEW,						/* PayLoad: XCON */
	PANEL_MSG_RECORD_EVENT_LINKED_AVAILABLE,		/* PayLoad: XCON */
	PANEL_MSG_RECORD_EVENT_UNAVAILABLE,				/* PayLoad: XCON */

	PANEL_MSG_LAST									/* Last value of the enum */

} PANEL_MSG_TYPE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************/
/* module general functions */


/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Init(void);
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
									 _in_  XLONG	offset,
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
PUBFUNC XSTATUS PANEL_LiveConfigure(
									 _in_  XCONNID	con_id,
									 _in_  XLOCATOR	*src,
									 _in_  XLOCATOR	*dest,
									 _out_ XCONNECTION	*pLive_xcon);
/*!<
  \Description: Configure a live xconnection
  \Parameters:
      \- con_id : connection id to use for the configuration
      \- src :
      \- dest :
      \- pLive_xcon : pointer to the returned live xconnection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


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
									 _in_  XLONG	offset);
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
									 _out_ XLONG	*pOffset);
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
										_out_ XSTREAM_COMPONENT_INFO	*pComponent_info);
/*!<
  \Description: Query stream component middleware data on a configured xconnection
  \Parameters:
      \- xcon : xconnection
      \- component_ref : middleware strem component reference
      \- pIs_running : pointer to the returned "is running" flag
      \- pComponent_info : pointer to the returned component data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StoreMetaData(_in_  XCONNECTION xcon,
									 _in_  PSC_MSG type,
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


#endif /* _PVR_PANEL_H_ */

