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
#include "x37_xdevman.h"
#include "xtvser_common.h"
#include "x37_client.h"
#include "xclient.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
//XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)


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

/*
PUBFUNC XSTATUS XCLIENT_GetPropNumber (_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal                                              );


PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID client_id,
                                      _in_ XCLIENT_PROP prop_num,
                                      _in_ XULONG val);


PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
							 _in_ XCLIENT_NOTIFY_TYPE notify_type,
							 _in_ XCLIENT_notifyFUNC func);



PUBFUNC XSTATUS XCLIENT_Add(_in_  XUCHAR * client_name,
                            _out_ XCLIENT_ID *pClient_id);


*/
//==============================================================



//typedef XSTATUS (* XCLIENT_notifyFUNC) (XCLIENT_ID client_id, XCLIENT_notifyParams *params );



typedef struct xclient_callback {
	
	XCLIENT_ID client_id;
	XCLIENT_NOTIFY_TYPE notify_type;
	XCLIENT_notifyFUNC cbk;
}XCLIENT_CBK;


XCLIENT_CBK Global_Cbk;

//==============================================================




PUBFUNC XSTATUS XCLIENT_GetPropNumber (_in_  XCLIENT_ID     client_id,
            _in_  XCLIENT_PROP prop_num,
            _out_ XULONG         *pVal                                              )
{
	if (prop_num == E_XCLIENT_PROP_BOOKING_PRIORITY) {
		*pVal = 5;
	}
	if(prop_num == E_XCLIENT_PROP_MAX_PRIORITY) {
		*pVal = 0xFFFFFFFF;
	}
	if(prop_num == E_XCLIENT_PROP_MIN_PRIORITY) {
		*pVal = 0x00000000;
	}
		
	return 0;
}

PUBFUNC XSTATUS XCLIENT_SetPropNumber(_in_ XCLIENT_ID client_id,
                                      _in_ XCLIENT_PROP prop_num,
                                      _in_ XULONG val)
{
	return 0;
}

PUBFUNC XSTATUS XCLIENT_Open(_in_ XCLIENT_ID client_id,
							 _in_ XCLIENT_NOTIFY_TYPE notify_type,
							 _in_ XCLIENT_notifyFUNC func)
{
	if(client_id == 1) {
		Global_Cbk.client_id = client_id;
		Global_Cbk.notify_type = notify_type;
		Global_Cbk.cbk = func;
	}
return 0;
}


PUBFUNC XSTATUS XCLIENT_Add(_in_  XUCHAR * client_name,
                            _out_ XCLIENT_ID *pClient_id)
{
	if(strcmp("XTAG",client_name) == 0) {
		*pClient_id = 1;
	}
	return 0;
}


PUBFUNC XSTATUS XCLIENT_FindByName(_in_ XUCHAR * client_name,
                                   _out_ XCLIENT_ID *pClient_id)
{
	*pClient_id = 1;
	return X_OK;
}

PUBFUNC XSTATUS XCLIENT_IsOpen(_in_ XCLIENT_ID client_id,
			       _out_ XBOOL* pIsOpen                                    )
{
	*pIsOpen = XTRUE;
	return X_OK;
}

PUBFUNC XSTATUS XCLIENT_NotifyEvent(
            _in_ XUSHORT event,
            _in_ XULONG  id,
            _in_ XULONG  msg_param,
            _in_ XULONG  clientId)
{
	XSTATUS stat = X_OK;

	XCLIENT_notifyParams *notifyParams;
	notifyParams = (XCLIENT_notifyParams *)malloc(sizeof(XCLIENT_notifyParams));

    notifyParams->reason = event;
    notifyParams->identifier = id;
    notifyParams->result.unsigned_val = msg_param;
	stat = Global_Cbk.cbk(Global_Cbk.client_id, notifyParams);
	return X_OK;
}

PUBFUNC XSTATUS XCLIENT_GetPropString(_in_ XCLIENT_ID     client_id,
            _in_ XCLIENT_PROP prop_num,
            _out_ XUCHAR         *pStr                                             )
{
	return X_OK;
}
