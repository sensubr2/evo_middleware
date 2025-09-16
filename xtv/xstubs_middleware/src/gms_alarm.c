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
#include "gms_time.h"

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
XSTATUS XMW_ALARM_Set(_in_ const XDURATION		time_offset,
					  _in_ MW_ALARM_CALLBACK	*pCb_function,
					  _out_ MW_ALARM_TAG		*pAlarm_tag )
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_Set)
	XSTATUS status;
	XDURATION a;

	a = (time_offset < 100) ? 100 : time_offset;
	status = GMS_TIME_SetAlarm(a, pCb_function, pAlarm_tag);
	return (status);
}

/*===========================================================================*/
XSTATUS XMW_ALARM_SetTicksAlarm(_in_ const XDURATION	time_offset,
								_in_ MW_ALARM_CALLBACK	*pCb_function,
								_out_ MW_ALARM_TAG		*pAlarm_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_SetTicksAlarm)
	XSTATUS status;

	status = GMS_TIME_SetAlarm(time_offset, pCb_function, pAlarm_tag);
	return (status);
}

/*===========================================================================*/
XSTATUS XMW_ALARM_Cancel(_in_ MW_ALARM_TAG	alarm_tag)
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_Cancel)

	GMS_TIME_CancelAlarm(alarm_tag);
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_ALARM_Query(_in_  MW_ALARM_TAG		alarm_tag,
                        _out_ XDURATION			*remaining_time,
                        _out_ MW_ALARM_CALLBACK	**ppCb_function)
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_Query)
	XSTATUS status;

	status = GMS_TIME_QueryAlarm(alarm_tag, remaining_time, ppCb_function);
	return (status);
}

/*===========================================================================*/
XSTATUS XMW_ALARM_CancelAll(void)
{
	XDEBUG_DEFINE_FUNC(XMW_ALARM_CancelAll)

	GMS_TIME_CancelAllAlarms();
	return (XSTATUS_OK);
}

