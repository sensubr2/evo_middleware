/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
		xclient simulation - uses the xclient stubs to keep track of internal 
		xpvr status
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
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
#include "xpvr_test_xclient_simulation.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TEST_XclientNotifyEvent(
            _in_ XUSHORT event,
            _in_ XULONG  id,
            _in_ XULONG  msg_param,
            _in_ XULONG  clientId)
{
 
XDEBUG_DEFINE_FUNC(XCLIENT_NotifyEvent)

    XSTATUS stat = X_OK;
	XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

	XDEBUG_HIGH_REPORT_4(0u, "Event = %d, Identifier = %d, Message parameter = %d, Client id = %d",
		event, id, msg_param, clientId);

	notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_BOOKING_CLIENT;
	notify_filter_data.filter_data.booking_client_id = clientId;

	if(stat == X_OK)
	{
		stat = PVR_TEST_XclientSendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID, event, id, msg_param, &notify_filter_data);
	}

	XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TEST_XclientSendNotification(
	     	 _in_ XCLIENT_ID from_client_id,
	     	 _in_ XCLIENT_ID to_client_id,
            _in_ XUSHORT event,
            _in_ XULONG identifier,
            _in_ XULONG result,
			_in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data                   /* \XRPC IN */ )
{
	XSTATUS stat = XSTATUS_OK;
	// TBD add a test that the xconnection is legal 
	
	if (stat == X_OK)
	{
		PVR_TESTS_UpdateXconnDb((XCONNECTION) (unsigned)identifier-1, event,
												pNotify_filter_data->type,
												pNotify_filter_data->filter_data.destination );
	}
	return stat;
}

