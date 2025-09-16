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

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h" 
#include "gms_common.h"
#include "ocp.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, GMS)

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

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS OCP_Init (void)
{
	return(XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS OCP_Term (void)
{
	return(XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC XSTATUS OCP_DebugDisplay (_in_ OCP_DEBUG_COMPONENT_ENUM component_id)
{
	XDEBUG_DEFINE_FUNC(OCP_DebugDisplay)
	XDEBUG_HIGH_REPORT_0(0u, "Do Nothing");
	return(XSTATUS_OK);
}

/*===========================================================================*/
PUBFUNC void OCP_MessageHandler(_in_ optv_message	*msg)
{
	XDEBUG_DEFINE_FUNC(OCP_MessageHandler)
	XDEBUG_HIGH_REPORT_0(0u, "Do Nothing");
}

/*===========================================================================*/
PUBFUNC void OCP_SendMessageToMaster(_in_ XMSG *msg/* \XRPC IN */)
{
	XDEBUG_DEFINE_FUNC(OCP_SendMessageToMaster)
	XDEBUG_HIGH_REPORT_0(0u, "Do Nothing");
}

/*===========================================================================*/
PUBFUNC XSTATUS OCP_IsSvlExist(_in_out_ XBOOL *is_exist)
{
	*is_exist = XTRUE;
	return(XSTATUS_OK);
}

/*===========================================================================*/
void OCP_TSL_MessageHandler(_in_ optv_message *msg )
{
	XDEBUG_DEFINE_FUNC(OCP_TSL_MessageHandler)
	XDEBUG_LOW_REPORT_0(0u, "Do Nothing");
}

/*===========================================================================*/
XSTATUS EMA_IsSvlExist (_out_ XBOOL *is_exist)
{
	XDEBUG_DEFINE_FUNC(EMA_IsSvlExist)
	XDEBUG_LOW_REPORT_0(0u, "Return always True");
	*is_exist = XTRUE;
	return(XSTATUS_OK);
}

/*===========================================================================*/
const char* OCP_GetVersionString()
{
	return(GMS_GetVersionString());
}

