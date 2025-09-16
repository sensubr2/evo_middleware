/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
   

 
  ===========================================================================
   File name: xapp_pvr.c    Author: eorian  Date: 23/02/06

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xapp.h"
#include "xapp_scriptgen.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Private Functions Definitions
\*****************************************************************************/

/*****************************************************************************/
/* General definitions section */


/*****************************************************************************\
  \Functions Implementation
\*****************************************************************************/

/*===========================================================================*/
/* pvr functions section */

/*===========================================================================*/
XSTATUS XAPP_PVR_Init ( void ) 
/*!<
  \Description: Initializes the XAPP_UTIL module
  \Parameters:
      \- None
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	return XSTATUS_OK ; 
}

/*===========================================================================*/
XSTATUS XAPP_PVR_GetXconnConnId ( _in_	XCONNID		  xconn_id ,
								  _out_ XCONNECTION * active_xconn ,
								  _out_ XCONNECTION * pending_xconn ) 
/*!<
  \Description: 
  \Parameters:
      \- xconn_id
	  \- active_conn
	  \- pending_conn
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 

	status = XPVR_GetXconnConnId ( xconn_id, active_xconn, pending_xconn ) ;
	XAPP_Debug ( status, "XPVR_GetXconnConnId: xconn id [%d], active con [%d], pending con [%d], returned status [%d]", xconn_id, *active_xconn, *pending_xconn,  status ) ;
	
	return status ; 
}


/*===========================================================================*/
XSTATUS XAPP_PVR_GetXconnInfo  ( _in_ XCONNECTION		xconn ,
								 _out_ XPVR_XCON_INFO * info ) 
/*!<
  \Description: 
  \Parameters:
	  \- xconn
	  \- info
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_PVR_GetXconnInfo (&is_main,xconn,info);


	status = XPVR_GetXconnInfo ( xconn , info ) ;
	XAPP_Debug ( status , "XPVR_GetXconnInfo: xcon [%d], returned status [%d] ", xconn,   status ) ;

	XAPP_UpdatePrintFlag(is_main);

	return status ; 
}
/*===========================================================================*/
XSTATUS XAPP_PVR_IsInReviewBufferDepth  (	_in_ XCONNECTION rb_play_xconn,
											_out_ XBOOL * pb_IsInRBDepth   ) 
/*!<
  \Description: 
  \Parameters:
	  \- xconn
	  \- info
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 

	status = XPVR_IsInReviewBufferDepth(rb_play_xconn, pb_IsInRBDepth);
	XAPP_Debug ( status , "XPVR_IsInReviewBufferDepth: rb_play_xconn [%d] pb_IsInRBDepth[%d], returned status [%d]",rb_play_xconn, &pb_IsInRBDepth , status) ;

	return status ; 
}
/*===========================================================================*/
XSTATUS XAPP_PVR_StopLiveOnDestination(void)  
/*!<
  \Description: 
  \Parameters:
	  \- pDest
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.  	
\*===========================================================================*/
{
	XSTATUS		status ; 
	int			dest ;
	XLOCATOR	xdec;
	XBOOL is_main;

	XAPP_SCRIPTGEN_XAPP_PVR_StopLiveOnDestination (&is_main);

	status = XAPP_GetDestination ( &dest ) ;

	status = XMW_LOCATOR_MakeDecoder(dest, &xdec); 

	status = XPVR_StopLiveOnDestination(&xdec);
	XAPP_Debug ( status , "XPVR_StopLiveOnDestination: returned status [%d]", status) ;

	XAPP_UpdatePrintFlag(is_main);

	return status ; 
}
