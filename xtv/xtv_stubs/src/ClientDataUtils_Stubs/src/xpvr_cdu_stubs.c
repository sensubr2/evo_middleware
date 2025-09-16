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
  \Description	: This simulation is based on xclient_cdu_stubs.h simulation, and enables conversions between clients and destination-XLOCATORs.
				: You must use xclient_cdu_stubs in order to use xpvr_cdu_stubs.
   
  
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 

/* project include files */
#include "xclient_cdu_stubs.h"
#include "xpvr_cdu_stubs.h"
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
extern MY_XCLIENT my_clients[MAX_MY_CLIENTS];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC XSTATUS XPVR_CDU_STUB_GetClientDestinations(	_in_ XCLIENT_ID xclient_id,
													_out_ int       * pNum_dest,
													_out_ XLOCATOR  * pDest)
{
	XSTATUS stat = X_ERROR;
	int i;
	XCATALOG_Lock(100);
	*pNum_dest = 0;

	for (i = 0; i < MAX_MY_CLIENTS; ++i)
	{
		if (my_clients[i].id == xclient_id)
		{
			XDEBUG_ASSERT(my_clients[i].dest >= 0);
			*pNum_dest = 1;
			#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
			stat = XMW_LOCATOR_MakeDecoder((XULONG)(my_clients[i].dest), pDest);
			#else
			stat = XMW_LOCATOR_MakeContext((XULONG)(my_clients[i].dest), pDest);
			#endif
			break;
		}
	}
	XCATALOG_Unlock(100);
	return stat;
}

PUBFUNC XSTATUS XPVR_CDU_STUB_GetDestinationClients(	_in_ XLOCATOR * pDest,
													_out_ int * pNum_xclients,
													_out_ XCLIENT_ID * pXclient_id)
{
	XSTATUS stat = X_ERROR;
	XULONG dest;
	int i;
	
	XCATALOG_Lock(100);

	#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
	XMW_LOCATOR_ReadDecoder(pDest, dest);
	#else
	XMW_LOCATOR_ReadContext(pDest, dest);
	#endif
	for (i = 0; i < MAX_MY_CLIENTS; ++i)
	{
		if (my_clients[i].dest == dest)
		{
			stat = X_OK;
			*pXclient_id = my_clients[i].id;
			break;
		}
	}
	XCATALOG_Unlock(100);
	return stat;
}