/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Header file for EMA module.
            EMA handles retrieving event information (sky_event_info_t
            as defined in opentvx.h) on events.
            EMA supports one client (PSC).
            Client registers a must initialize EMA once (in the EMA_init())
            and register callback function (calling EMA_set_clbk_fct()).
            Client may register and unregister events through
            EMA_register_event() and EMA_unregister_event(). This must be
            done in a single context.
            EMA is responsible for retrieving the information from the
            xsi engine.
            It operates only when being notified that an opportunity to
            get the information came out. The notification of such
            opportuninty is done through EMA_trigger() and may be done
            either by the client or by any other entity.

    CODE STANDARDS - for developer to do:
    1. Add implementation details above
    2. Fill in function headers
    3. Translate comments to understandable English

  ===========================================================================
  VSS file:    $Workfile: ema.h $    $Revision: 14 $
  VSS last change:    $Author: Dtoubian $    $Date: 3/30/04 6:27p $    $Modtime: 3/30/04 1:54p $

\*****************************************************************************/

#ifndef _EMA_H_
#define _EMA_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define EMA_ERR_MAX_EVENTS_EXCEEDED 2
#define EMA_ERR_EVENT_ALREADY_REGISTERED 3

typedef enum _E_EMA_TRIG_TYPE {
    TRG_EPGTRANS_ENTERED,
    TRG_EPGTRANS_EXITED,
    TRG_EVENT_CACHED,
    E_EMA_TRIG_TYPE_MAX_VALUE = 255 /* value is sent in messages as XUCHAR and thus truncated */
} E_EMA_TRIG_TYPE;

typedef enum _register_fail_reason {
        EVENT_ALREADY_REGISTERED,
        EMA_MAX_SIZE_REACHED
} E_REGISTER_FAIL_REASON;

typedef XSEMS_EVENT_INFO EMA_EVENT_INFO;

/* Callback function
* A user of EMA will implement the following function as a callback function, and:
* Params: 	locator - event locator of the event being registered
*			time - start time of the event
*			info - the required information on the event.
* a pointer to the function is sent via EMA_init().
*/
typedef void (* EMA_CLBK_EVENT_INFO)(_in_ XLOCATOR_EVENT locator,
                                     _in_ XTIME          time,
                                     _in_ EMA_EVENT_INFO *pInfo) ;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
XSTATUS EMA_init(void);
/*!<
  \Description: Initialization must be done before doing anything
                EMA does not check initialization, and thus the behavior if the client
                fails to initialize EMA is undefined.
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
EMA_CLBK_EVENT_INFO EMA_set_clbk_fct(_in_ EMA_CLBK_EVENT_INFO clbk);
/*!<
  \Description: Registers a callback function
  \Parameters:
      \- clbk :
  \Returns: The old function pointer
\*===========================================================================*/

/*===========================================================================*/
XSTATUS EMA_register_event(
                _in_ XLOCATOR_EVENT locator,
                _in_ XTIME          time);
/*!<
  \Description: IMPORTANT: must be called from the context of the PSC
                Registers the request to get information about event.
                The events will be entered into a list of events, sorted by starting time.
                * Assumptions:  1. time should be in the future.
                *               2. locator is valid.
  \Parameters:
      \- locator: event locator of the event being registered
      \- time   : start time of the event
  \Returns: XSTATUS_OK if request is approved.
            EMA_ERR_MAX_EVENTS_EXCEEDED if the maximum event number has exceeded.
            EMA_ERR_EVENT_ALREADY_REGISTERED if the event is already registered.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS EMA_unregister_event(
            _in_ XLOCATOR_EVENT locator);
/*!<
  \Description: Unregister an event.
     IMPORTANT: Must be called from the context of the PSC
                Client is responsible to remove events whose start time passed
                and record failed.
  \Parameters:
      \- locator : event locator of the event being registered
  \Returns: XTRUE if event was in the list and XFALSE otherwise
\*===========================================================================*/

/*===========================================================================*/
XSTATUS EMA_unregister_all(void);
/*!<
  \Description: Unregisters all events.
     IMPORTANT: Must be called from the context of the PSC
  \Parameters:
      \- void :
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
void EMA_trigger(
		         _in_ E_EMA_TRIG_TYPE trigtp,
                 _in_ void            *pData);
/*!<
  \Description: Notifies EMA that an event occurred that should trigger EMA operations.
                On such call, EMA will determine information on which of the events may
                be received from the stream.
                When information on more than one event is searched for, the events will
                be searched according to time order.
                If trigtp is TRG_EPGTRANS_ENTERED, all the registered events whose start
                time is in the time window specified, will be queried for information.
                If trigtp is TRG_EVENT_CACHED, only the event specified will be queried.
   Assumptions: There is only one entity in charge of notifying when EPG
                transponder is entered and exited.
  \Parameters:
      \- trigtp: The type of event that caused the trigger
      \- pData : Dependant on trigtp.
                 If trigtp is TRG_EPGTRANS_ENTERED, the data will point to XUSHORT,
                 specifying the schedule depth in hours of the EPGTRANS.
                 If trigtp is TRG_EPGTRANS_EXITED, data is ignored.
                 If trigtp is TRG_EVENT_CACHED, data will point to an XLOCATOR_EVENT.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
XBOOL EMA_is_event_registered(
            _in_ XLOCATOR_EVENT locator);
/*!<
  \Description:
  \Parameters:
      \- locator : event locator of the event being registered
  \Returns: true if event is currently registered false otherwise.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS EMA_set_event_time(
            _in_ XLOCATOR_EVENT locator,
            _in_ XTIME          time);
/*!<
  \Description: Changes the time of an event.
     IMPORTANT: Must be called from the context of the PSC (because it's
                implemented by removing and reinserting the event).
  \Parameters:
      \- locator : event locator of the event being registered
      \- time : start time of the event
  \Returns: XTRUE if event was found and XFALSE otherwise.
\*===========================================================================*/

/*===========================================================================*/
XUSHORT EMA_get_max_events(void);
/*!<
  \Description: get the maximum number of events allowed by EMA (no equivalent set operation).
  \Parameters: 
      \- void : 
  \Returns: maximum number of events allowed by EMA
\*===========================================================================*/

/*===========================================================================*/
XUSHORT EMA_get_num_registered_events(void);
/*!<
  \Description: get the number of events that are currently registered in EMA.
  \Parameters: 
      \- void : 
  \Returns: number of events that are currently registered in EMA.
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC void EMA_ReceiveMessage(_in_  XMSG  *msg);
/*!<
  \Description: Called already from the context of the PSC.
                Dispatches the messages for further handling to the handler functions
  \Parameters: 
      \- msg : 
      \- pIsUsed : 
  \Returns: 
\*===========================================================================*/

/*============================================================================*/
XSTATUS EMA_IsSvlExist (_out_ XBOOL *is_exist);
/*!<
  \Description: Check whether there is SVL currently in the system.
  \Parameters: is_exist - Whether there is SVL or not.
  \Returns:
\*============================================================================*/


#endif /* _EMA_H_ */
