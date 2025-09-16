/*******************************************************************************
 *
 * Meta_rsp.h -- XTV Services (Metadata) RASP Interface include file
 *
 * This file contains all definitions for the interface between XTV Services
 * (Metadata) and the RASP software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 16-03-04 11:18 $
 *					 $Revision: 18 $
 *
 ******************************************************************************/


#include "rasp_com.h"	/* RASP Low Level definitions for META_RASP_EVENT */

/******************** TYPE DEFINITIONS ****************************************/

typedef struct
{
	META_PACKET_NUM			packetNumber;
	META_TIME				time;
	COMMON_F_RASP_EV_MASK	eventDescriptor;
	META_PID				pid;
	XULONG					pcr32;
	const XUCHAR		   *pPacketPayload;
	unsigned int			payloadLength;
	RASP_INDEXER_EVENT_TYPE event_type;	
} META_RASP_EVENT;

typedef int (*META_FN_RASP_EVENT_NOT)	(META_CONTEXT				contextHandle,
										 const META_RASP_EVENT	   *pMetaRaspEvent);

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

META_STATUS MetaRaspInit	(unsigned int				maxBufferedEvents);

META_STATUS MetaRaspRegEventNotify	(META_FN_RASP_EVENT_NOT		fnEventNotify);

META_STATUS MetaRaspStat	(META_CONTEXT		masterConHandle,
							 int				fullStat);
