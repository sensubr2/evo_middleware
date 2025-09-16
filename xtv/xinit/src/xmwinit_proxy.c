/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Middleware intilizations callbacks - called by middleware on various events

  ===========================================================================
  VSS file:    $Workfile: XMWInit.c $    $Revision: 45 $
  VSS last change:    $Author: Bbabai $    $Date: 9/07/04 5:12p $    $Modtime: 9/07/04 5:12p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xtvtypes.h"

/* project include files */
#include "ocp.h"
#include "xmwinit.h"
#include "xtv1_037.h"		/* need for bridge.h */
#include "bridge.h"			/* bridge external api file */
/*#include "bdomoglue.h"*/

#ifdef XTVSER_CONFIG_XRIPC_ON
#include "xripc.h"			/* xripc external api file */
#include "xripcs3w.h"		/* xrps wrapper to S3 external api file */
#endif

/* include for the OCP test tool */
#ifdef OCP_TEST_TOOL_ON
	#include "ocptool_def.h"
#endif

#ifdef XTVSER_CONFIG_RPC_ON
	#include "xrpc.h"
	#include "xremotemsg.h"
#endif

#ifdef XTVSER_CONFIG_DBT_ON
#include "xremotemsg.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* version string for WHAT.COM */
#define XTV_PROJECT_PROXY_COMPONENT_STR		"xtv_project_proxy (skyplus)"
#define XTV_PROJECT_PROXY_VERSION_STR		"2.0.07"


/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* version string for WHAT.COM */
static const char *VersionString = XTVSER_VERSION_STRING(XTV_PROJECT_PROXY_COMPONENT_STR, XTV_PROJECT_PROXY_VERSION_STR);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
PUBFUNC void XTVServicesMWRun(void)
{

#ifdef XTVSER_CONFIG_XRIPC_ON
    XSTATUS status = X_OK;
	status = XRIPCS3W_Init();
	if(status != XSTATUS_OK)
		o_printf("ERROR: XRIPCS3W_Init return status = %d\n",status);
	status = XRIPC_Init();
	if(status != XSTATUS_OK)
		o_printf("ERROR: XRIPC_Init return status = %d\n",status);
	status = XRIPC_MODULES_Init();
	if(status != XSTATUS_OK)
		o_printf("ERROR: XRIPC_MODULES_Init return status = %d\n",status);
#endif

#ifdef XTVSER_CONFIG_RPC_ON		/* XRPC Initialization */
 	XRemoteMsg_Init(0);
	XRPC_Init();
	XRPC_MODULES_Init();
#endif

   /* Initialization for DBtest Tool - DO NOT DELETE!!! */
#ifdef XTVSER_CONFIG_DBT_ON
	status = XRemoteMsg_Init(0); 
	status = DBT_mainInit();
#endif


	  /* this is needed to enable xdebug on the slave */

	 XDEBUG_Start();

	 OCP_Init();
}


/*===========================================================================*/
PUBFUNC void XTVServicesMWInit(const secure_attb * app_attrib)
{
	/* re-initialize the XTV MW O-Native bridge */
/*	XChannelInit();		*/				/* Bridge function initialization */
	FUNCTION_TABLE_SET(ONC_lib);         /* Table registration */
	BRIDGE_AppInit (app_attrib, XFALSE);
}


/*===========================================================================*/
PUBFUNC void XTVServicesMWAppExit(const secure_attb * app_attrib)
{
/*	secure_attb *app_attrib = XNULL;

	BRIDGE_AppExit (app_attrib, XFALSE);
	BDOMOGLUE_cleanup(); */
}


/*===========================================================================*/
PUBFUNC int XTVServicesMWHook(XMSG * msg)
{
	if (msg->msg_class == XTVSER_MSG_CLASS)
	{
		BRIDGE_ReceiveMessage(msg);
	}

	OCP_MessageHandler(msg);

	return X_OK;
}


/*===========================================================================*/
PUBFUNC void XTVServicesCAHook(XMSG * msg)
{
	return;
}


/*===========================================================================*/
PUBFUNC XSTATUS XTVServicesMWSendMsg (XMSG *msg)
{
	ctl_post_message ((optv_message *)msg);
	return X_OK;
}


