/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: Stub
  \Description	: Simulation of some XClient's functions - based on the simulation developed in RCM for labrat-testing.
				: When using this simulation - you can also use the xpvr_cdu_stubs which is based on this xclient simulation (see xpvr_cdu_stubs.h file).
 
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 

/* project include files */
#include "xclient_cdu_stubs.h"
#include "xclient_cdu_test_support.h"
#include "x37_ctlg.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, STUB)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* Generator for xclient ids */
XCLIENT_ID client_id_gen = 1;
MY_XCLIENT my_clients[MAX_MY_CLIENTS];
int num_my_xclients = 0;
XRCM_CONFLICT_HANDLE   client_conflict_handle;
extern XCLIENT_ID rcm_xclient_id;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* Used for adding EPGs as XCLIENTS */
PUBFUNC XSTATUS XCLIENT_CDU_Add(_in_ XUCHAR *client_name,
							   _in_ int dest,
							   _out_ XCLIENT_ID *pClient_id)
{
	XSTATUS stat = X_OK;
	
	XCATALOG_Lock(100);
	
	if (num_my_xclients >= MAX_MY_CLIENTS)
	{
		stat = X_ERROR;
	}
	else
	{
		strcpy(my_clients[num_my_xclients].name, client_name);
		my_clients[num_my_xclients].id = client_id_gen;
		my_clients[num_my_xclients].dest = dest;
		*pClient_id = my_clients[num_my_xclients].id;
		client_id_gen++;
		num_my_xclients++;
	}
	XCATALOG_Unlock(100);
	return stat;
}

PUBFUNC XSTATUS XCLIENT_CDU_STUB_Add(_in_ XUCHAR * client_name,
									_out_ XCLIENT_ID *pClient_id)
{
	return XCLIENT_CDU_Add(client_name, -1 /* Illegal ID for RCM dest */, pClient_id);
}


PUBFUNC XSTATUS XCLIENT_CDU_STUB_SendNotification(
	     		_in_ XCLIENT_ID from_client_id,
	     		_in_ XCLIENT_ID to_client_id,
				_in_ XUSHORT event,
				_in_ XULONG identifier,
				_in_ XULONG result,
				_in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data)
{
	if ( from_client_id == rcm_xclient_id )
		client_conflict_handle = identifier;

	return X_OK;
}


