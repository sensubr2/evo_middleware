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
XSTATUS XMW_TIME_GetCurrent(_out_ XTIME *pTime)
{
	XDEBUG_DEFINE_FUNC(XMW_TIME_GetCurrent)
	XSTATUS status;

	status = GMS_TIME_GetCurrent(pTime);
	if (status != XSTATUS_OK)
	{
		XDEBUG_ASSERT_ZERO("Not supported current date");
	}

	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME		utc_time,
								 _out_ XTIME	*pLocal_time)
{
	pLocal_time->time  = utc_time.time - (GMS_TIME_GetTimeZoneInfo());
	pLocal_time->milli = utc_time.milli;
	return (XSTATUS_OK);
}

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToUTC (_in_ XTIME	local_time,
							   _out_ XTIME	*pUtc_time)
{
	pUtc_time->time  = local_time.time + (GMS_TIME_GetTimeZoneInfo());
	pUtc_time->milli = local_time.milli;
	return (XSTATUS_OK);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/


