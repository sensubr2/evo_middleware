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
#include "raspldi.h"
#include "xtt367.h"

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
XSTATUS RASPLDI_GetCapabilities	(RASP_CAPS		   *RaspCaps)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_GetCapabilities)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_Start	(XCONNECTION		connectionHandle)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_Start)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_Configure	(XCONNECTION		connectionHandle,
							 TRIGGER_EXECUTOR	TriggerExecutor,
							 XUSHORT			eventHighWatermark,
							 XUSHORT			timeHighWatermark,
							 F_RASP_EV_MASK		scidIndependentEvents)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_Configure)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_SetOverflowNotifyFunction	(XCONNECTION		connectionHandle,
											 RASP_OVERFLOW_NOTIFY_FUNCTION	RaspOverflowNotifyFunction)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_SetOverflowNotifyFunction)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_SetEventNotifyFunction	(XCONNECTION		connectionHandle,
										 RASP_EVENT_NOTIFY_FUNCTION	RaspEventNotifyFunction)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_SetEventNotifyFunction)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_Reset	(XCONNECTION		connectionHandle)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_Reset)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_GetTimerAndPacketNumber	(XCONNECTION		connectionHandle,
										 XULONG			   *time,
										 XULONG			   *PacketNumber)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_GetTimerAndPacketNumber)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_GetTSPayload	(XCONNECTION		connectionHandle,
								 XULONG				PacketNumber,
								 XUCHAR				Buffer[130])
{
	XDEBUG_DEFINE_FUNC(RASPLDI_GetTSPayload)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}

/*===========================================================================*/
XSTATUS RASPLDI_SetEventMask	(XCONNECTION		connectionHandle,
								 XUCHAR				FilterNum,
								 XUSHORT			scid,
								 F_RASP_EV_MASK		EventMask,
								 F_RASP_EV_MASK		PayloadMask)
{
	XDEBUG_DEFINE_FUNC(RASPLDI_SetEventMask)
	XDEBUG_ASSERT_ZERO("Not supported");
	return(0);
}


