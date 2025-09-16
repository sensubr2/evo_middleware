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
#include "xt_t048.h"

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
XSTATUS XMW_SEMS_GetMaxTotalMonitoredEvents(_out_ XUSHORT	*pMax)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SEMS_GetTotalMonitoredEvents(_out_ XUSHORT	*pNum)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SEMS_MonitorOn (_in_ const XLOCATOR_EVENT	*event_ref,
                            _in_ const XSEMS_WINDOW		*nominal_schedule,
                            _in_ XSEMS_MONITOR_TYPE		monitor_type,
                            _out_ MW_SEMS_HANDLE		*pMw_event_handle)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SEMS_GetChangedEventInfo(_out_ MW_SEMS_HANDLE   *pMw_event_handle,
									 _out_ XSEMS_EVENT_INFO *pEvent_info,
									 _out_ XSEMS_CHANGE    	*pChange_reason)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SEMS_MonitorOff (_in_ MW_SEMS_HANDLE  mw_event_handle)
{
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_SEMS_ClearAll (void)
{
	return (XSTATUS_OK);
}

