/*******************************************************************************
 *
 * rasp_hil.h -- RASP High Level Component include file
 *
 * This file contains all definitions for the external interface to the RASP
 * High Level Component.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					
 *
 ******************************************************************************/
#ifndef _H_RASP_HIL
#define _H_RASP_HIL

#include "xtvtypes.h"		/* Use standard XTV types. */
#include "rasp_com.h"	/* RASP Low Level definitions used in this file */

/*
  When this bit is set in the eventMask parameter to RaspAddPidFilter, the
  packet payload should be included in the corresponding call to fnNotifyEvent.
 */
#define EVENT_MASK_PAYLOAD		0x80000000

/******************** TYPE DEFINITIONS ****************************************/

typedef enum
{
	RHI_STARTED_ID,
	RHI_STOPPED_ID,
	RHI_INIT_FAILED,
	RHI_INIT_SUCCEED,
	RHI_WHAT_MSG,
	RHI_ERROR_MSG,
	RHI_DEBUG_MSG,
	RHI_DEBUG_ALL_MSG,
	RHI_ABORT_CONNECTION
} RHI_NOTIFY_ID;

typedef void (*RHI_FN_NOTIFY_EVENT)	(XCONNECTION	        		connectionHandle,
									 const COMMON_RASP_EVENT	   *pRaspEvent,
									 const XUCHAR		           *pPacketPayload,
									 unsigned int			        payloadLength);

typedef void (*RHI_FN_NOTIFY_OTHER)	(XCONNECTION			connectionHandle,
									 RHI_NOTIFY_ID			notifyId,
									 const char			   *message);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

XSTATUS RaspHighInit	(unsigned int				maxBufferedEvents,
						 unsigned int				taskStackSize,
						 RHI_FN_NOTIFY_EVENT		fnNotifyEvent,
						 RHI_FN_NOTIFY_OTHER		fnNotifyOther,
						 COMMON_RASP_CAPS		   *pRaspCapabilities);

XSTATUS RaspStart	(XCONNECTION			connectionHandle,
					 XULONG					eventMask,
           			 RASP_INDEXER_EVENT_TYPE     eventType,
					 RASP_TS_MODE				 rspTsMode);



XSTATUS RaspStop	(XCONNECTION			connectionHandle);

XSTATUS RaspAddPidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask,
							 RASP_INDEXER_EVENT_TYPE     eventType);

XSTATUS RaspRemovePidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask);

XSTATUS RaspHighStat	(XCONNECTION			connectionHandle,
						 int					fullStat);

#endif
