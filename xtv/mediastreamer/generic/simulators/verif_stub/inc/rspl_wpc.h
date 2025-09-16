/*******************************************************************************
 *
 * rspl_wpc.h -- RASP Low Level stub include file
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


/******************** TYPE DEFINITIONS ****************************************/

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

XSTATUS RaspLowStubInit	(XULONG				event_timer_rate);

XSTATUS RaspLowStubEventNotify	(XCONNECTION			connectionHandle,
								 XUSHORT				NumEvents,
								 RASP_EVENT				RaspEvents[],
								 XUCHAR				   *pEventPayloads[]);

XSTATUS RaspLowStubOverflowNotify	(XCONNECTION			connectionHandle);

XSTATUS RaspLowStubStat	(int				fullStat);
