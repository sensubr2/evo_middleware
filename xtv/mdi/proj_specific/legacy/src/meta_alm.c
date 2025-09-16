/******************************************************************************
 *
 * meta_alm.c -- Meta Manager alarm utility source file
 *
 * This file contains alarm utility function used within the Meta Manager.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 14-11-04 15:03 $
 *					 $Revision: 33 $
 *
 ******************************************************************************/

/*
  Define identification string for the Hello message.
 */
#ifndef META_NON_DEBUG
#define FILE_NAME			"meta_alm.c"
static const char *helloString		= FILE_NAME;
#endif

#include <stdio.h>
#include "xtvser_common.h" /* for XMSG in alarm.h */
#include "alarm.h"

#include "meta_def.h"
#include "meta_stb.h"
#include "meta_utl.h"
#include "meta_sup.h"
#include "meta_alm.h"



/******************** TYPE DEFINITIONS ****************************************/


	
/******************** LOCAL FUNCTION PROTOTYPES *******************************/

static XSTATUS flushTimer(ALARM_REL *pTimer);

/******************** MODULE-LEVEL DATA ***************************************/

/*
  moduleDebug may be set to 0, at run time, to suppress printing of debug
  messages from this module.
  fullModuleDebug may be set to META_MESSAGE_DEBUG to print debug messages
  that we normally don't bother with.
 */
#ifndef META_NON_DEBUG
static META_MESSAGE_LEVEL		moduleDebug		= META_MESSAGE_DEBUG;
#endif


/* flush timer structure */
static ALARM_REL Timer;

/******************** GLOBAL FUNCTIONS ****************************************/

META_STATUS MetaAlmStartFlushTimer()
{

	META_STATUS metaStatus;

	metaStatus = META_SUCCESS;

	META_PRINT_1  (moduleDebug, "%s", helloString);

	/* Initialize the timer task */
	if (ALARM_Init() != XSTATUS_OK)
	{
		metaStatus = META_FAILURE;
	}

	if (metaStatus == META_SUCCESS)
	{
		/* define the flush timer period constant so that every master context will be flushed every flush period */
		Timer.milli = META_FLUSH_PERIOD / META_MAX_CONTEXTS;
		/* make the timer repeatable */
		Timer.repeat = XTRUE;
		Timer.timer_proc = flushTimer;
		Timer.userdata = NULL;
		META_PRINT_1  (moduleDebug, "MetaAlmStartFlushTimer: setting the flush timer - period = %d", Timer.milli);
		ALARM_SetREL(&Timer);
	}

	return (metaStatus);
}

/******************** LOCAL FUNCTIONS *****************************************/

/*---------------------------------------------------------------------------*/
/** @brief  check whether field contains all zeros
 *
 * This function calls MetaSupFlushTimer which is supposed to send a message
 * to the positioning task.
 *
 *	 @param[in] alarmTag : timer handle.
 *
 *   @return XSTATUS_OK
 */
/*---------------------------------------------------------------------------*/
static XSTATUS flushTimer(ALARM_REL *pTimer)
{
	XSTATUS		xstatus;

	/*	UNUSED_ARGUMENT macro bellow is intended to silence the 
		compiler warning for unused parameter */ 
	UNUSED_ARGUMENT(pTimer);
	
	if (MetaSupFlushTimer() == META_SUCCESS)
	{
		xstatus = XSTATUS_OK;
	}
	else
	{
		xstatus = XSTATUS_ERROR;
	}
	return(xstatus);
}

