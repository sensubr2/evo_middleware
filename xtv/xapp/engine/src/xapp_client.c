/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  \- Assumptions:
    1. the destination is always 0 ( i.e, this is currently supporting only single decoder projects )
       (if not, most APIs should also have a parameter to determine the destination)
    2. There is one svl_handle and one xsi_client_handle 
	3. There is one client and one catalog handle for xapp
	4. All handles (i.e, RB handle, playback connection, etc) are kept by xapp and therefore not passed as arguments in any of the APIs.
	   They can be reached by calling the APIs that retrieve them.

  \- open issues:

     1. Who is checking conflicts??? The script writer,
	    or is it inside the function itself, (e.g, start_live).
		Or maybe we want two types of APIs - one without conflict checking, and one with	     
	 2. Is there a separate API for different ways of calls? (e.g, see LIVE_* APIs below)
	 3. Currently, there are a few types that are not 'user friendly' in some of the APIs.
	    Maybe we want the external APIs to have only friendly parameters 
		(For example, XRCM_JOB_SET - can be converted sometimes to event_id or prog_id, 
		 or maybe some struct that will contain all the rellevant information)
     4. We might need some additional APIs for result and system status checking
     5. Do we want all APIs to start with XAPP_ ?


  ===========================================================================
  VSS file:    $Workfile: xapp_client.h $    $Revision:  $
  VSS last change:    $Author: $    $Date: $    $Modtime:  $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */

/*===========================================================================*/
/* Client functions section */

/*===========================================================================*/
XSTATUS XAPP_CLIENT_Open ( _in_ XUCHAR      * client_name,
					  _out_ XCLIENT_ID * client_id ) 
/*!<
  \Description: 
  \Parameters:
      \- client_name
	  \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_CLIENT_AddNotifications ( _in_ int msg_group ) 
/*!<
  \Description: 
  \Parameters:
      \- msg_group            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}

/*===========================================================================*/
XSTATUS XAPP_CLIENT_Close ( _in_ XCLIENT_ID client_id ) 
/*!<
  \Description: 
  \Parameters:
      \- client_id            
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return X_OK ;
}
