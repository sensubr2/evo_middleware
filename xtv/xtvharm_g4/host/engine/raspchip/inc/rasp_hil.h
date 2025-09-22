/*******************************************************************************
 *
 * rasp_hil.h -- RASP High Level Component include file
 *
 * This file contains all definitions for the external interface to the RASP
 * High Level Component.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 6/21/05 10:16a $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


#include "xtvtypes.h"	/* Use standard XTV types. */
#include "raspldi.h"	/* RASP Low Level definitions used in this file */

/*
  Define the maximum number of RASP units in a system.
 */
#define RHI_MAX_RASP_UNITS		4

/*
  When this bit is set in the eventMask parameter to RaspAddPidFilter, the
  packet payload should be included in the corresponding call to fnNotifyEvent.
 */
#define EVENT_MASK_PAYLOAD		0x80000000

/******************** TYPE DEFINITIONS ****************************************/

typedef enum
{
	RHI_STOPPED_ID,
	RHI_WHAT_MSG,
	RHI_ERROR_MSG,
	RHI_DEBUG_MSG,
	RHI_ABORT_CONNECTION
} RHI_NOTIFY_ID;

typedef void (*RHI_FN_NOTIFY_EVENT)	(XCONNECTION			connectionHandle,
									 const RASP_EVENT	   *pRaspEvent,
									 const XUCHAR		   *pPacketPayload,
									 unsigned int			payloadLength);

typedef void (*RHI_FN_NOTIFY_OTHER)	(XCONNECTION			connectionHandle,
									 RHI_NOTIFY_ID			notifyId,
									 const char			   *message);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

XSTATUS RaspHighInit	(unsigned int				maxBufferedEvents,
						 unsigned int				taskStackSize,
						 RHI_FN_NOTIFY_EVENT		fnNotifyEvent,
						 RHI_FN_NOTIFY_OTHER		fnNotifyOther,
						 RASP_CAPS				   *pRaspCapabilities);

XSTATUS RaspStart	(XCONNECTION			connectionHandle,
					 XULONG					eventMask);

XSTATUS RaspStop	(XCONNECTION			connectionHandle);

XSTATUS RaspAddPidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask);

XSTATUS RaspRemovePidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask);

XSTATUS RaspHighStat	(XCONNECTION			connectionHandle,
						 int					fullStat);
