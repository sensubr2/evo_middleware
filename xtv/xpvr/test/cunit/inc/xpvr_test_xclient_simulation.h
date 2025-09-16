/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
/*****************************************************************************\
  \Purpose: 

  
\*****************************************************************************/


/*  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef XPVT_TEST_XCLIENT_SIMULATION_H
#define XPVT_TEST_XCLIENT_SIMULATION_H
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

#include "xdebug_ng.h"
#include "rcm.h"
#include "xclient.h"
#include "x37_client.h"
#include "xpvr_test_common.h"
#include "xpvr_test_xconn_db.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief	Originaly : Dispatch notification to all the clients that requested it. Now only calls PVR_TEST_XclientSendNotification which does the simulation function
    @param[in] XUSHORT new internal input
	@return none
*/
PUBFUNC XSTATUS PVR_TEST_XclientNotifyEvent(
            _in_ XUSHORT event,
            _in_ XULONG  id,
            _in_ XULONG  msg_param,
            _in_ XULONG  clientId);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Now : only updats the xconn_db with the notitifications - used to verify that every xconn test was managed correctly. Originaly :Passes a notification to other XTV clients, either to a single XTV client, or broadcast to all clients.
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
PUBFUNC XSTATUS PVR_TEST_XclientSendNotification(
	     	 _in_ XCLIENT_ID from_client_id,
	     	 _in_ XCLIENT_ID to_client_id,
            _in_ XUSHORT event,
            _in_ XULONG identifier,
            _in_ XULONG result,
			_in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data  /* \XRPC IN */ );
/*===========================================================================*/


#endif
