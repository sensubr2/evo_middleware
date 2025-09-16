/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
 
  P R O P R I E T A R Y        C O N F I D E N T I A L
 
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
 
  ===========================================================================
  \Purpose: Provides asynchrnous work with the Metadata indexer.

  \Notes:
	
  1. Any pointer (whether in or out) passed to an MDI function *MUST* point
     to persistant data. The data must persist until the operation complete callback 
     is called.

  2. ASync MD function will be reported directly to the filters needing them
 
  ===========================================================================
  VSS file:    $Workfile: srcdisk.h $    $Revision: 5 $
  VSS last change:    $Author: Ymirsky $    $Date: 5/31/04 9:39a $    $Modtime: 5/24/04 8:42a $
 
\*****************************************************************************/

#ifndef _SP_SRV_SIM_H
#define _SP_SRV_SIM_H


/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */

#include "ms_types.h"

/* update allowed range to play */
typedef void (*FIFO_WRITE_HANDLE_CALLBACK)( int      fifo_write_handle ) ; 

/** 
 * @brief Start HTTP server application. listen to a well known
 *        port. 
 * @temporal asynchronous, immediate
 */
PUBFUNC MS_STATUS HTTP_Server_Start(void); 

PUBFUNC void HTTP_ServerFifoTerm(void) ; 

PUBFUNC void FIFO_SERVER_WriteHandleNotify (
    _in_ FIFO_WRITE_HANDLE_CALLBACK fn_fifo_handle_notify) ; 

PUBFUNC void SP_SIM_SERVER_Init(void);

PUBFUNC void SP_SIM_SERVER_Term(void);

PUBFUNC void SP_SIM_CLIENT_AllocateResources(XCONNECTION xconn);
PUBFUNC void SP_SIM_CLIENT_ReleaseResources(XCONNECTION xconn);


#endif   /* SP_SRV_SIM */
