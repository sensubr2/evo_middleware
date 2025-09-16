/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: The general Panel include file

  ===========================================================================
  VSS file:    $Workfile: PvP_gen.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
  
\*****************************************************************************/

#ifndef _PVP_GEN_H_
#define _PVP_GEN_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "pvp_common.h"
#include "xinit_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Maximum time in milliseconds to wait for the device to be ready for user */
#define PANEL_WAIT_DEVICE_TIMEOUT 30000

typedef enum PANEL_INTERNAL_MSG_
{
	PANEL_INTERNAL_MSG_48_CONNECT = E_PSC_NOTIFY_INTERNAL_RESERVED_PANEL_INTERNAL_RANGE_START + 1,
											/* Payload: xcon, reason */
	PANEL_INTERNAL_MSG_48_RUN,				/* Payload: xcon, reason */
	PANEL_INTERNAL_MSG_48_STOP,				/* Payload: xcon, reason */
	PANEL_INTERNAL_MSG_48_DISCONNECT,		/* Payload: xcon, reason */
	PANEL_INTERNAL_MSG_48_EOF,				/* Payload: xcon, eof_position */
	PANEL_INTERNAL_MSG_48_SET_SPEED,		/* Payload: xcon, speed */
	PANEL_INTERNAL_MSG_48_GET_SPEED,		/* Payload: xcon, speed */
	PANEL_INTERNAL_MSG_48_UNSO_SPEED,		/* Payload: xcon, speed (unso = unsolicited)*/
	PANEL_INTERNAL_MSG_48_SET_POS,			/* Payload: xcon, position */
	PANEL_INTERNAL_MSG_48_GET_POS,			/* Payload: xcon, position */
	PANEL_INTERNAL_MSG_48_UNSO_POS,			/* Payload: xcon, position (unso= unsolicited)*/
	PANEL_INTERNAL_MSG_48_SET_DURATION,		/* Payload: xcon, duration */
	PANEL_INTERNAL_MSG_48_GET_DURATION,		/* Payload: xcon, duration */
	PANEL_INTERNAL_MSG_48_UNSO_DURATION,	/* Payload: xcon, duration (unso = unsolicited)*/
	PANEL_INTERNAL_MSG_LIVE_ALARM,			/* Payload: None */  
	PANEL_INTERNAL_MSG_PLAY_ALARM,			/* Payload: None */  
	PANEL_INTERNAL_MSG_VOD_PLAY_ALARM,		/* Payload: None */
	PANEL_INTERNAL_MSG_MDI_CLOSED_FILES,	/* Payload: xcon */
	PANEL_INTERNAL_MSG_SEND_EVENT_MSG,		/* Payload: xcon, event_msg_type */
#ifdef	XTVSER_FEATURE_TRANSCODE_SUPPORT
	PANEL_INTERNAL_MSG_TRANSCODE_ALARM,				/* Payload: None */  
#endif	

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
	PANEL_INTERNAL_MSG_ABRCONT_PLAY_ALARM,
#endif	

        PANEL_INTERNAL_MSG_48_DECODING_CA_STATUS /* Payload: xcon, ca_status */
} PANEL_INTERNAL_MSG;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Lock(void);
/*!<
  \Description: Acquires the panel semaphore
  \Parameters: 
  \Returns: 
	  XSTATUS_OK is succeeded, otherwise if an error has occured during allocation
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_Unlock(void);
/*!<
  \Description: Releases the panel semaphore
  \Parameters: 
  \Returns: 
	  XSTATUS_OK is succeeded, otherwise if an error has occured during allocation
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_AllocXConEntry(_out_ XUSHORT *pCon_entry);
/*!<
  \Description: Allocates a connection entry in h_cfg array 
  \Parameters: 
      \- pCon_entry : Returns the index to the h_cfg array of the allocated con entry
  \Returns: 
	  XSTATUS_OK is succeeded, otherwise if an error has occured during allocation
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_FreeXConEntry(_in_ XUSHORT con_entry);
/*!<
  \Description: Frees an entry on the h_cfg array
  \Parameters: 
      \- con_entry : The entry to be freed
  \Returns: XSTATUS_OK is succeeded, otherwise if an error has occured during allocation
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	PANEL_GetEntryByXCon(_in_ XCONNECTION xcon, _out_ XUSHORT* pCon_entry);
/*!<
  \Description: Returns an connection entry in the h_cfg array by an xconnection
  \Parameters: 
      \- xcon : The xconnection to find
	  \- pCon_entry : The returned connection entry 
  \Returns: 
	  XSTATUS_OK is succeeded, otherwise if an error has occured during allocation
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_GetEntryByMetadataXCon (_in_  XCONNECTION metadata_xcon, 
											  _out_ unsigned short *pCon_entry);
/*!<
  \Description: Returns an connection entry in the h_cfg array by a METADATA XConnection
  \Parameters: 
      \- metadata_xcon : The metadata xconnection to find
	  \- pConEntry : The returned connection entry 
  \Returns: 
	  XSTATUS_OK is succeeded, otherwise if an error has occured during allocation
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_ProcessSignalChange(_in_  unsigned short con_entry);
/*!<
  \Description: Process a signal change and notify the user of changes in the signal
  \Parameters: 
      \- con_entry : The con_entry that change state
  \Returns: none
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_SetAllowRun(_in_ XUSHORT con_entry);
/*!<
  \Description: Sets the run allowed flag (indicating to run the connection when possible)
  \Parameters: 
      \- con_entry : The XConnection entry to set
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsRunAllowed(_in_ XUSHORT con_entry);
/*!<
  \Description: Returns whether the user has indicated to run the connection when possible
  \Parameters: 
      \- con_entry : The XConnection entry in question
  \Returns: Whether run is allowed :-)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_SetAllowRelease (_in_ XUSHORT con_entry);
/*!<
  \Description: Sets the release allowed flag (indicating to release the connection when possible)
  \Parameters: 
      \- con_entry : The XConnection entry to set
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsReleaseAllowed(_in_ XUSHORT con_entry);
/*!<
  \Description: Returns whether the user has indicated to run the connection when possible
  \Parameters: 
      \- con_entry : The XConnection entry in question
  \Returns: Whether run is allowed :-)
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XBOOL PANEL_IsInUse(_in_ unsigned short con_entry);
/*!<
  \Description: Checks whether a connection entry is free or in use
  \Parameters: 
      \- con_entry : The connection entry to check
  \Returns: TRUE if in use, FALSE if not
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_InitEntry(_in_ unsigned short con_entry);
/*!<
  \Description: Resets the values in an connection entry to their initial values
  \Parameters: 
      \- con_entry : The connection entry to init
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC unsigned short PANEL_GetSharingXConIndex(_in_ XCONNID conn_id,
                                                 _in_ XULONG tuner_id,
                                                 _in_ XLOCATOR *p_src);
/*!<
  \Description: Get the xconnection which is sharing the (sharable) resource
  \Parameters: 
      \- conn_id  : The conn_id to find a match for
      \- tuner_id : The tuner_id to find shared xconnection for
      \- p_src    : The source locator of new job
  \Returns: The con_entry with a sharing conn_id or INVALID_CON_ENTRY if non exists
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC PANEL_XCON_TYPE PANEL_GetXConTypeInternal (_in_  unsigned short con_entry);
/*!<
  \Description: Returns the connection type (record, live or playback)
  \Parameters: 
      \- con_entry : the entry in question
  \Returns: the xcon type 
\*===========================================================================*/

/*----------- 48 Operations related to connections --------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_RunCon(_in_ XUSHORT con_entry);
/*!<
  \Description: Requests the 48 API to run XConnection.
  \Parameters: 
      \- con_entry : The connection entry to run
  \Returns: XSTATUS_OK - Success
            XSTATUS_ASYNCHRONOUS - The answer will arrive in a callback message
			other      - Error indicator
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_StopCon(_in_ XUSHORT con_entry,
							  _in_ XSTOP_MODE stop_mode);
/*!<
  \Description: Requests the 48 API to stop XConnection.
  \Parameters: 
      \- con_entry : The connection entry to stop
      \- stop_mode : Whether or not to freeze the last frame
  \Returns: XSTATUS_OK - Success
            XSTATUS_ASYNCHRONOUS - The answer will arrive in a callback message
			other      - Error indicator
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS PANEL_ReleaseCon(_in_ XUSHORT con_entry);
/*!<
  \Description: Requests the 48 API to free XConnection.
  \Parameters: 
      \- con_entry : The connection entry to stop
  \Returns: XSTATUS_OK - Success
            XSTATUS_ASYNCHRONOUS - The answer will arrive in a callback message
			other      - Error indicator
\*===========================================================================*/

/*----------- User notifications --------------------------*/

/*===========================================================================*/
PUBFUNC void PANEL_NotifySpeed (_in_ unsigned short con_entry,
								_in_ XULONG		    speed);
/*!<
  \Description: Notifies the user of a speed change
  \Parameters: 
      \- con_entry : The related con entry
	  \- speed     : The new speed 
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/

PUBFUNC void PANEL_NotifyOffset (_in_ unsigned short con_entry,
								   _in_ XDURATION	   offset);
/*!<
  \Description: Notifies the user about offset 
  \Parameters: 
      \- con_entry : The related con entry
	  \- speed     : The new speed 
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_NotifyPosition (_in_ unsigned short con_entry,
								   _in_ XDURATION	   offset);
/*!<
  \Description: Notifies the user of a position change
  \Parameters: 
      \- con_entry : The related con entry
	  \- offset    : The new position
  \Returns: None
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_NotifyMetadataMsgs(_in_ unsigned short con_entry,
									  _in_ unsigned short msg_type,
									  _in_ unsigned long  reason,
									  _in_ unsigned long  duration);
/*!<
  \Description: Notifies the user of a metadata message (may break down to 2 message)
  \Parameters: 
      \- con_entry : The related con entry
	  \- msg_type  : The message type (Dough!)
	  \- reason    : A general purpose long
	  \- duration  : The duration (The time from the beginning of the recording that the event
	                               occured)
  \Returns: None
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_NotifySignalStatus (_in_  PANEL_TUNER tuner, 
			  						   _in_  PANEL_SIGNAL_STATUS tuner_status);
/*!<
  \Description: Notifies the user of a signal status change
  \Parameters: 
      \- tuner : The related tuner
	  \- tuner_status  : The new status of the tuner
  \Returns: None
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_NotifyResult (_in_  unsigned short			con_entry, 
			  					 _in_  PANEL_MSG_TYPE		msg_type,
								 _in_  unsigned long			result);
/*!<
  \Description: Notifies the user of a error or warning result
  \Parameters: 
      \- con_entry : The related connection 
      \- msg_type :  The msg itself
      \- result :    The result
  \Returns: None
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_NotifyConState (_in_  unsigned short			con_entry, 
			  					   _in_  PANEL_MSG_TYPE		msg_type);
/*!<
  \Description: Notifies the user of a change in a connection's state
  \Parameters: 
      \- con_entry : The related connection entry
	  \- msg_type  : The new state 
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_NotifyConAndType (_in_  unsigned short			con_entry,
			  						 _in_  PANEL_MSG_TYPE		msg_type);

/*!<
  \Description: General notification helper. Builds a message with connection & type
  \Parameters:
      \- con_entry : The related connection entry
	  \- msg_type  : The event message
  \Returns: None
\*===========================================================================*/


/*===========================================================================*/
PUBFUNC void PANEL_NotifyEventAsync (_in_  unsigned short			con_entry, 
			  						 _in_  PANEL_MSG_TYPE		msg_type);
/*!<
  \Description: Notifies the user of an event related message, 
				However, the message to the user is done in the PANEL's thread
				(I.e, the PSC thread)
  \Parameters: 
      \- con_entry : The related connection entry
	  \- msg_type  : The event message
  \Returns: None
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void PANEL_SendMsgInternal(_in_ XMSG *pMsg);
/*!<
  \Description: Sends an internal message to the PANEL's task
  \Parameters:
      \- pMsg : The message to be sent
  \Returns:
	  XSTATUS_OK is succeeded, otherwise if an error has occured during allocation
\*===========================================================================*/
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT 

PUBFUNC void PANEL_NotifyHNSPSessionStatus (_in_  XULONG sessionhdl,
								 _in_  PANEL_MSG_TYPE		msg_type);
#endif		

#ifdef XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE
PUBFUNC XSTATUS PANEL_ReConfigResources ( _in_ XUSHORT con_entry);
#endif /*XTVSER_XCONN_RECONFIG_TO_ALTERNATE_FE*/
PUBFUNC XSTATUS PVR_SetFingerPrinting( _in_  XCONNECTION xconnection,
                                        _out_ XCONN_EXT_INFO *xconn_ext_info);

PUBFUNC XSTATUS PVR_SetParentalRating( _in_  XCONNECTION xconnection,
                                        _out_ XCONN_EXT_INFO *xconn_ext_info);
#endif /* _PVP_GEN_H_ */
