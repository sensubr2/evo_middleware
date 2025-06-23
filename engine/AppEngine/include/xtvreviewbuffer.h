/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV Application engine client module                *
*  File Name           :  xtvreviewbuffer.h                                            *
*  Author              :  Ruchid                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Stream                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.12  $$Author:   ruchid  $$Date:   Jun 25 2007 20:09:58  $ *
*                                                                             *
******************************************************************************/
#ifndef XTVREVIEWBUFFER_INCLUDED
#define XTVREVIEWBUFFER_INCLUDED


typedef enum
	_RB_STATES
	{
		RB_STATE_NONE				= 0,
		RB_STATE_STARTED			= 1,
		RB_STATE_STOPPED			= 2,
		RB_STATE_CLEANED			= 3,
		RB_STATE_START_REQUESTED	= 4,
		RB_STATE_STOP_REQUESTED		= 5,
		RB_STATE_CLEANUP_REQUESTED	= 6,
		RB_STATE_STOPPED_DISK_FULL	=7
	}RB_STATES;

/* java notification for change in review buffer state change */
typedef enum
    _REVIEWBUFFER_STATE
    {
        REVIEWBUFFER_STARTED      		= 0x001,
        REVIEWBUFFER_STOPPED      		= 0x002,
        REVIEWBUFFER_STOPPED_DISK_FULL 	= 0x007
    } REVIEWBUFFER_STATE;

typedef enum
    _RB_TRANSITION_ACTION
    {
        RB_TRANSITION_ACTION_NONE               = 0,
        RB_TRANSITION_ACTION_START_PENDING      = 1,
        RB_TRANSITION_ACTION_STOP_PENDING       = 2,
        RB_TRANSITION_ACTION_CLEANUP_PENDING    = 3,
        RB_TRANSITION_ACTION_CLEANUP_DEFER      = 4,
        RB_TRANSITION_ACTION_START_DEFFER       = 5,
        RB_TRANSITION_ACTION_RESTART            = 6
    }RB_TRANSITION_ACTION;

typedef enum _REVIEWBUFFER_START_STATE
{
    REVIEWBUFFER_START_STATE_SUCCESS = 0x00,
    REVIEWBUFFER_START_STATE_HDD_POWER_OFF = 0x01,
    REVIEWBUFFER_START_STATE_PVR_NOT_ENABLED = 0x02,
    REVIEWBUFFER_START_STATE_CARD_ERROR = 0x03,
    REVIEWBUFFER_START_STATE_XTV_NOT_SUPPORTED = 0x04,
    REVIEWBUFFER_START_STATE_LIVE_IN_FASTZAP = 0x05,
    REVIEWBUFFER_START_STATE_EVENT_NOT_FOUND = 0x06,
    REVIEWBUFFER_START_STATE_NOT_ALLOWED_SERVICE = 0x07,
    REVIEWBUFFER_START_STATE_UNKNOWN = 0x08
}REVIEWBUFFER_START_STATE;

typedef struct _RB_DISK_FULL_PAYLOAD{
    ULONG status;
} RB_DISK_FULL_PAYLOAD;

typedef void (*RBStateHandler)( _in_ REVIEWBUFFER_STATE newState) ;
/******************************************************************************
Function    :   ENGAPIXTVReviewBufferReStartReviewBuffer

Description :   Restarts the Review Buffer

Parameters  :

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIXTVReviewBufferReStartReviewBuffer (void);

/******************************************************************************
Function    :   ENGAPIXTVReviewBufferRegisterRBStateHandler

Description :   Registers the application for notification of change in review buffer
                state

Parameters  :   _in_ notification function pointer

Returns     :   NONE.
******************************************************************************/
void
    ENGAPIXTVReviewBufferRegisterRBStateHandler(_in_ RBStateHandler handler);

/******************************************************************************
Function    :   ENGAPIXTVReviewBufferIsInReviewBufferDepth

Description :   Checks if the given stream identified by the xconn is within the
                review buffer depth

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ XBOOL *result

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIXTVReviewBufferIsInReviewBufferDepth(_in_ XCONNECTION xconnection,  _out_ XBOOL *result);

/******************************************************************************
Function    :   ENGAPIXTVReviewBufferSetRBUpdateMode

Description :   Sets the Review buffer update mode, i.e whether the appliation
                wants immediate reset of review buffer (true) or to update the
                review buffer at the next succesful tune.

Parameters  :   _in_ BOOLEAN rbUpdate - true if immediate update of RB is reqd
                false otherwise

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIXTVReviewBufferSetRBUpdateMode(_in_ BOOLEAN rbUpdate);

/******************************************************************************
Function    :   ENGAPIXTVReviewBufferGetRBUpdateMode

Description :   Gets the Review buffer update mode, i.e whether the appliation
                wants immediate reset of review buffer (true) or to update the
                review buffer at the next succesful tune.

Parameters  :   _out_ BOOLEAN* rbUpdate

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIXTVReviewBufferGetRBUpdateMode(_out_ BOOLEAN* rbUpdate);

/******************************************************************************
Function    :   ENGAPIXTVReviewBufferGetReviewBufferInfo

Description :   Gets the reviewbuffer info

Parameters  :

Returns     :   STATUS.
                ERROR: If RB is not running
******************************************************************************/
XSTATUS
    ENGAPIXTVReviewBufferGetReviewBufferInfo(_out_ XPROGRAM_ID* rb_progid, _out_ XULONG *rb_num_unsaved_items, _out_ XULONG *rb_total_num_items);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_GetReviewBufferInfo

Description :   Gets the reviewbuffer info

Parameters  :

Returns     :   STATUS.
******************************************************************************/

XSTATUS
    XTVREVIEWBUFFER_GetReviewBufferInfo(_out_ XPROGRAM_ID* rb_progid, _out_ XULONG *rb_num_unsaved_items, _out_ XULONG *rb_total_num_items);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_StopReviewBuffer

Description :   Stops the review buffer

Parameters  :

Returns     :   STATUS.
******************************************************************************/
XSTATUS
   XTVREVIEWBUFFER_StopReviewBuffer(void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_IsReviewBufferRequested

Description :   Check if RB is requested to start

Parameters  :

Returns     :   STATUS.
******************************************************************************/
BOOLEAN
    XTVREVIEWBUFFER_IsReviewBufferRequested(void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_GetReviewBufferXconnInfo

Description :   Get the RB xconnection information

Parameters  :

Returns     :   STATUS.
                ERROR: If RB is not running
******************************************************************************/
XSTATUS
    XTVREVIEWBUFFER_GetReviewBufferXconnInfo(_out_ XPVR_XCON_INFO *rb_xconn_info, _out_ XCONNECTION *rb_xconn);

/*******************************************************************************
 *
 *  Function Name : XTVREVIEWBUFFER_IsReviewBufferRequestStarted
 *  Description   : returns TRUE if the RB start reques is called, whether RB is
 *                  started/deffered.
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN XTVREVIEWBUFFER_IsReviewBufferRequestStarted (void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_IsReviewBufferRunning

Description :   Checks if there is any review buffer recording happening

Parameters  :   None.

Returns     :   TRUE if RB is running, FALSE otherwise
******************************************************************************/
BOOLEAN
    XTVREVIEWBUFFER_IsReviewBufferRunning(void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_StartReviewBuffer

Description :   Initiates a review buffer recording after the specified amount
                of delay after tuning to the given service ref.

Parameters  :  _in_ XDURATION delay

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    XTVREVIEWBUFFER_StartReviewBuffer(_in_ BOOLEAN delay);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_CardStatusHandler

Description :   Starts or stops the review buffer based on the card status.

Parameters  :   _in_ PL_CA_CARD_STATUS *pl_card_status

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    XTVREVIEWBUFFER_CardStatusHandler(_in_ PL_CA_CARD_STATUS *pl_card_status);


/******************************************************************************
Function    :   XTVREVIEWBUFFER_ViewingStatusHandler

Description :   Stops and Cleans the review buffer based on the viewing status.

Parameters  :   _in_ Void

Returns     :   None

******************************************************************************/


XSTATUS
    XTVREVIEWBUFFER_ViewingStatusHandler(void);


/******************************************************************************
Function    :   XTVREVIEWBUFFER_Init

Description :   Intializes the RB module.

Parameters  :   _in_ Void

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
 XSTATUS
XTVREVIEWBUFFER_Init(void);

/****************************************************************************************/
/* Function: XTVREVIEWBUFFER_RegisterForXDebug												*/
/*																						*/
/* Description: Init function to register XTVREVIEWBUFFER component with XDebug 					*/
/*			   																			*/
/* Returns: None																			*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
/*****************************************************************************************/
void
    XTVREVIEWBUFFER_RegisterForXDebug(void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleStopDecoding

Description :   Handle the stream state change to decoding stop.

Parameters  :   _in_ STREAM_TYPE *stream_type

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/

XSTATUS
XTVREVIEWBUFFER_HandleStopDecoding(_in_ STREAM_TYPE   stream_type);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_GetRBXLocator

Description :   Retreives the RB locator.

Parameters  :   _out_ XLOCATOR *xlocator

Returns     :  Void .
******************************************************************************/
void
 XTVREVIEWBUFFER_GetRBXLocator(_out_ XLOCATOR  *xlocator);
/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleStreamState

Description :   Handle the stream state change and RB related notification

Parameters  :   _in_ XNOTIFY_TYPE *notifiaction_type

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
	XTVREVIEWBUFFER_HandleStreamState(_in_ XNOTIFY_TYPE notifiaction_type);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleTranstion

Description :   Handles the transition of the stream state change.

Parameters  :   _in_ TRANSITION_TYPE

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
XTVREVIEWBUFFER_HandleTranstion(_in_ TRANSITION_TYPE transtion_type);
/******************************************************************************
Function    :   XTVREVIEWBUFFER_GetRBSTATE

Description :   Gets the state of the Review Buffer.

Parameters  :   _in_ void

Returns     :   RB_STATES .
******************************************************************************/
RB_STATES
 XTVREVIEWBUFFER_GetRBSTATE(void);
/******************************************************************************
Function    :   XTVREVIEWBUFFER_GetRBTransitionAction

Description :   Gets the RB transtition action Pending.

Parameters  :   _in_ void

Returns     :  RB_TRANSITION_ACTION .
******************************************************************************/
RB_TRANSITION_ACTION
     XTVREVIEWBUFFER_GetRBTransitionAction(void);
/******************************************************************************
Function    :   XTVREVIEWBUFFER_GetRBHandler

Description :   Retrieves the RB handle.

Parameters  :   _out_ XPVR_RB_HANDLE *rbHandler

Returns     :   void .
******************************************************************************/
void
XTVREVIEWBUFFER_GetRBHandler(_out_ XPVR_RB_HANDLE  *rbHandler);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_SetRBXconnection

Description :   Used to set the RB xconnection on the RB_START notification.

Parameters  :   _in_ XCONNECTION rbXconn

Returns     :   void .
******************************************************************************/
 void
    XTVREVIEWBUFFER_SetRBXconnection(_in_ XCONNECTION rbXconn);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_GetRBXconnection

Description :   Retreives the RB xconnection.

Parameters  :   _out_ XCONNECTION *rbXconn

Returns     :   void.
******************************************************************************/
 void
 XTVREVIEWBUFFER_GetRBXconnection(_out_ XCONNECTION *rbXconn);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_SetRBSTATE

Description :   Used to set the RB state (start,stop,cleaned etc.)

Parameters  :   _in_ RB_STATES rb_state

Returns     :   void.
******************************************************************************/
void XTVREVIEWBUFFER_SetRBSTATE(_in_ RB_STATES rb_state);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_SetRBTransitionAction

Description :   Used to set the RB transistion action (start,stop,pending etc.)

Parameters  :   _in_ RB_STATES rb_state

Returns     :   void.
******************************************************************************/
void XTVREVIEWBUFFER_SetRBTransitionAction(_in_ RB_TRANSITION_ACTION rb_transition_action);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_TriggerLastRBStateChangeStatus

Description :   Triggers to notify EPG with the last notified RB state.

Parameters  :   void

Returns     :   STATUS
                    - always returns XSTATUS_OK.
******************************************************************************/
XSTATUS
    XTVREVIEWBUFFER_TriggerLastRBStateChangeStatus(void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_IsRBStartAllowed

Description :   to check RB recording can be allowed or not for a service.

Parameters  :

Returns     :   BOOLEAN
                    - returns TRUE if RB/RB playback can be done, otherwise FALSE.
******************************************************************************/

BOOLEAN XTVREVIEWBUFFER_IsRBStartAllowed( _out_ REVIEWBUFFER_START_STATE *rbstart_error,
                                                                                                       _out_ XLOCATOR *xlocator);
/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleDisablePVR

Description :   Triggers Action for the last notified RB state.

Parameters  :   void

Returns     :   void
******************************************************************************/
void XTVREVIEWBUFFER_HandleDisablePVR(void);


/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleContextSwap

Description :   To stop and clean RB if its running when swap is called

Parameters  :

Returns     :   XSTATUS
                    - XSTATUS_OK on success, else XSTATUS_ERROR
******************************************************************************/
XSTATUS XTVREVIEWBUFFER_HandleContextSwap(void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleEITPF

Description :   Handling new PF update and starting the RB if it is not started.

Parameters  :

Returns     :   XSTATUS
                    - XSTATUS_OK on success, else XSTATUS_ERROR
******************************************************************************/
XSTATUS XTVREVIEWBUFFER_HandleEITPF(void);

/******************************************************************************
Function    :   XTVREVIEWBUFFER_HandleRBFailureForFullDisk

Description :   Notifies the EPG about the RB failure dute to disk being full

Parameters  :   payload

Returns     :   Void 
******************************************************************************/
void XTVREVIEWBUFFER_HandleRBFailureForFullDisk(void *payload);


#endif
