/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#include "xdebug_ng.h"
#include "rcm.h"
#include "xclient.h"
#include "x37_client.h"
#include "xpvr_test_xclient_simulation.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*!<
  \Description: originaly : Dispatch notification to all the clients that requested it.
				Now : Calls the relevant xpvr simulator
  \Parameters:
      \- event    :
      \- id       :
      \- msg_param:
      \- clientId :
  \Returns:
\*===========================================================================*/
PUBFUNC XSTATUS XCLIENT_NotifyEvent(
            _in_ XUSHORT event,
            _in_ XULONG  id,
            _in_ XULONG  msg_param,
            _in_ XULONG  clientId){
 
XDEBUG_DEFINE_FUNC(XCLIENT_NotifyEvent)

    XSTATUS stat = X_OK;
	stat = PVR_TEST_XclientNotifyEvent(event, id, msg_param, clientId);
	XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;


}


/** @brief Originaly : Passes a notification to other XTV clients, either to a single XTV client, or broadcast to all clients.
			Now : Calls the relevant xpvr testing simulator
	@param[in] from_client_id  The #XCLIENT_ID from which the notification will be sent.
    @param[in] to_client_id  The #XCLIENT_ID for the specific client that will receive the notification, or #XCLIENT_ILLEGAL_ID for passing the notification to all clients.
    @param[in] event  The notification event. (#XNOTIFY_PAYLOAD.reason)
    @param[in] identifier  Part 1 (#XNOTIFY_PAYLOAD.identifier) of the payload data.
    @param[in] result  Part 2 (#XNOTIFY_PAYLOAD.result) of the payload data.
 	@param[in] pNotify_filter_data The pointer to the data for filtering  this notification according to the client filters.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.

 	Additional filtering options are available to allow passing the notifications only to the relevant clients, according to the
	client's request.
*/
PUBFUNC XSTATUS XCLIENT_SendNotification(
	     	 _in_ XCLIENT_ID from_client_id,
	     	 _in_ XCLIENT_ID to_client_id,
            _in_ XUSHORT event,
            _in_ XULONG identifier,
            _in_ XULONG result,
			_in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data                   /* \XRPC IN */ ){

	XSTATUS stat = X_OK;
	extern XBOOL bIsLiveStartedReceived;
	extern XBOOL bIsPlayStartedReceived;
	extern XBOOL bIsPlayStoppedReceived;		
	extern XBOOL bIsPlaySpeedChangeReceived;
	extern XBOOL bIsPlayOffsetChangeReceived;
	/* Viasat OTT*/
	extern XBOOL bIsLiveOffsetChangeReceived;
	extern XBOOL bIsLiveSpeedChangeReceived;
	/* unified player */
	extern XBOOL bIsLiveStoppedReceivedinXclient ;
	extern XBOOL bIsLiveWarnReceivedinXclient ;
	extern XBOOL bIsPlayEndOfBufferReceived;
	extern XBOOL bIsPlayBeginnnigOfFileReceived;
	extern XBOOL bIsPlayEndOfFileReceived;
	
	printf(" Client notification event  %d  \n",event);
	
	if ( event == E_XPVR_NOTIFY_START_LIVE )
	{

		bIsLiveStartedReceived = XTRUE;
	}

	if ( event == E_XPVR_NOTIFY_START_PLAY )
	{
		bIsPlayStartedReceived = XTRUE;
	}

	if ( event == E_XPVR_NOTIFY_STOP_PLAY )
	{
		bIsPlayStoppedReceived = XTRUE;
	}
	/* Viasat OTT*/
	if ( event == E_XPVR_NOTIFY_OFFSET )
	{
		bIsLiveOffsetChangeReceived = XTRUE;
		bIsPlayOffsetChangeReceived = XTRUE;
	}
	/* Viasat OTT*/
	if ( event == E_XPVR_NOTIFY_SPEED )
	{
		bIsLiveSpeedChangeReceived = XTRUE;
		bIsPlaySpeedChangeReceived = XTRUE;
	}

	/* Unified player */
	if ( event == E_XPVR_NOTIFY_STOP_LIVE )
	{
		bIsLiveStoppedReceivedinXclient = XTRUE;
	}

	if ( event == E_XPVR_NOTIFY_WARN_LIVE )
	{
		bIsLiveWarnReceivedinXclient = XTRUE;
	}
	
	if ( event == E_XPVR_NOTIFY_REACHED_BEGIN)
	{
		bIsPlayBeginnnigOfFileReceived = XTRUE;
	}

	if ( event == E_XPVR_NOTIFY_REACHED_END)
	{
		bIsPlayEndOfFileReceived = XTRUE;
	}

	if ( event == E_XPVR_NOTIFY_WARN_PLAY)
	{
		bIsPlayEndOfBufferReceived = XTRUE;
	}
	
	stat = PVR_TEST_XclientSendNotification(
	     	 from_client_id,
	     	 to_client_id,
             event,
             identifier,
             result,
			 pNotify_filter_data);

	return stat;
}
PUBFUNC XSTATUS XCLIENT_GetPropNumber(_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal                                              )
{
	return 0;
}

