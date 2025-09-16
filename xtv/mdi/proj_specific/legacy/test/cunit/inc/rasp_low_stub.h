/*******************************************************************************
 *
 * rasp_low_stub.h -- RASP Low Level stub include file
 *
 * This file contains all definitions required for access to the RASP Low Level
 * stub for Windows PC.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 3-05-04 14:17 $
 *					 $Revision: 2 $
 *
 ******************************************************************************/

#ifndef _INC_RASP_LOW_STUB
#define _INC_RASP_LOW_STUB

#ifdef META_BUILD_ES_PES_INDEXING
#include "rasp_com.h"
#endif

#define RASP_LOG_TICKS_PER_SEC	90000

/******************** TYPE DEFINITIONS ****************************************/

#ifdef META_BUILD_ES_PES_INDEXING
typedef XSTATUS (*RASP_PAYLOAD_EVENT_NOTIFY_FUNCTION)(
								XCONNECTION					connectionHandle, 
								XUSHORT						NumEvents, 
								COMMON_RASP_PAYLOAD_EVENT	RaspPayloadEvent[]);
#endif

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*===========================================================================*/
XSTATUS RaspLowStubInit	(XULONG				event_timer_rate);

#ifdef META_BUILD_ES_PES_INDEXING
/*===========================================================================*/
XSTATUS RaspLowStubSetDbName(META_CONTEXT		masterConHandle,
							 XCONNECTION		xconRecord,
							 char				*pInputDbName);

/*===========================================================================*/
XSTATUS RaspLowStubRecStopped(XCONNECTION		xconRecord);

/*===========================================================================*/
XSTATUS RaspLowStubSetPayloadEventNotifyFunction(
							XCONNECTION connectionHandle,
							RASP_PAYLOAD_EVENT_NOTIFY_FUNCTION RaspPayloadEventNotifyFunction);

/*===========================================================================*/
XSTATUS RaspLowStubGetTpPayloadCapabilities(COMMON_RASP_TP_PAYLOAD_QUEUE_CAPS *RaspTpPayloadCaps);

#endif

/*===========================================================================*/
XSTATUS RaspLowStubEventNotify	(XCONNECTION			connectionHandle,
								 XUSHORT				NumEvents,
								 RASP_EVENT				RaspEvents[],
								 XUCHAR				   *pEventPayloads[]);

/*===========================================================================*/
XSTATUS RaspLowStubOverflowNotify	(XCONNECTION			connectionHandle);

/*===========================================================================*/
XSTATUS RaspLowStubStat	(int				fullStat);

#endif /* _INC_RASP_LOW_STUB */