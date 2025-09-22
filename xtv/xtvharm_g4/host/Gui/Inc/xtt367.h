/*******************************************************************************
 *
 * xtt367.h -- RASP Driver Interface for DSS
 *
 * This file defines the interface specified in XT-T367, RASP Driver Interface
 * for DSS Systems.
 *
 * This file can be #included on its own, or after the include file for XT-T067
 * (for non-DSS systems).
 *
 * Copyright (C) 2003 NDS.  All rights reserved.
 *
 *	last modified by Eric Goldstein
 *					 $Date: 6/21/05 10:16a $
 *					 $Revision: 1 $
 *
 ******************************************************************************/


#ifndef _INC_XTT367_H
#define _INC_XTT367_H

#include "xtvtypes.h"	/* standard XTV type definitions */


/******************** TYPE DEFINITIONS ****************************************/

enum
{
	F_RASP_EV_BUNDLE_BOUNDARY		= 0x00000001,
	F_RASP_EV_CONT_NOT_SCRAMBLED	= 0x00000002,
	F_RASP_EV_CONT_SCRAMBLED_EVEN	= 0x00000004,
	F_RASP_EV_CONT_SCRAMBLED_ODD	= 0x00000008,
	F_RASP_EV_TIME_CODE				= 0x00000400,
	F_RASP_EV_RTS					= 0x00000800,
	F_RASP_EV_AUX					= 0x00001000,
	F_RASP_EV_MODIFIABLE			= 0x00002000,
	F_RASP_EV_CURRENT_FIELD			= 0x00004000,
	F_RASP_EV_PACKET_REPLACEMENT	= 0x00010000,
	F_RASP_EV_FIRST_REC_PACKET		= 0x01000000,
	F_RASP_EV_INTERNAL_RASP_TICK	= 0x02000000
};
#define F_RASP_EV_RESERVED_DSS		  0xFCFE83F0

/*
  The remaining types are defined in the include file for XT-T067, and so
  shouldn't be defined here if that file has been included.
 */
#ifndef _INC_XTT067_H
#ifndef _H_RASPLDI

typedef XULONG			F_RASP_EV_MASK;

typedef struct
{
	F_RASP_EV_MASK		event_descriptor;
	XUSHORT				scid;
	XUSHORT				reserved;
	XULONG				packet_number;
	XULONG				timer;
	XULONG				RTS;
} RASP_EVENT;

typedef struct
{
	F_RASP_EV_MASK		supported_events;
	XULONG				event_timer_rate;
	XUSHORT				num_rasps;
	XUSHORT				max_event_num_in_fifo;
	XUSHORT				num_of_payload_buffers;
	XUSHORT				number_of_filters;
	XBOOL				event_generation_every_slot_time;
	XBOOL				RTS_stamp;
	XBOOL				local_clock_stamp;
	XBOOL				trigger_by_event;
	XBOOL				trigger_by_time;
} RASP_CAPS;

typedef enum
{
	F_TRIGGER_BY_TIME	= 1,
	F_TRIGGER_BY_EVENT	= 2
} TRIGGER_EXECUTOR;

typedef XSTATUS (*RASP_EVENT_NOTIFY_FUNCTION)	(XCONNECTION		connectionHandle,
												 XUSHORT			NumEvents,
												 RASP_EVENT			RaspEvents[]);

typedef XSTATUS (*RASP_OVERFLOW_NOTIFY_FUNCTION)	(XCONNECTION		connectionHandle);

#endif /* _H_RASPLDI */
#endif /* _INC_XTT067_H */

/******************** GLOBAL FUNCTION PROTOTYPES ******************************/

/*
  The remaining functions are defined in the include file for XT-T067, and so
  shouldn't be defined here if that file has been included.
 */
#ifndef _INC_XTT067_H
#ifndef _H_RASPLDI

XSTATUS RASPLDI_Reset	(XCONNECTION		connectionHandle);

XSTATUS RASPLDI_Configure	(XCONNECTION		connectionHandle,
							 TRIGGER_EXECUTOR	TriggerExecutor,
							 XUSHORT			eventHighWatermark,
							 XUSHORT			timeHighWatermark,
							 F_RASP_EV_MASK		scidIndependentEvents);

XSTATUS RASPLDI_SetEventMask	(XCONNECTION		connectionHandle,
								 XUCHAR				FilterNum,
								 XUSHORT			scid,
								 F_RASP_EV_MASK		EventMask,
								 F_RASP_EV_MASK		PayloadMask);

XSTATUS RASPLDI_GetEventMask	(XCONNECTION		connectionHandle,
								 XUCHAR				FilterNum,
								 XUSHORT		   *scid,
								 F_RASP_EV_MASK	   *EventMask,
								 F_RASP_EV_MASK	   *PayloadMask);

XSTATUS RASPLDI_SetEventNotifyFunction	(XCONNECTION		connectionHandle,
										 RASP_EVENT_NOTIFY_FUNCTION	RaspEventNotifyFunction);

XSTATUS RASPLDI_SetOverflowNotifyFunction	(XCONNECTION		connectionHandle,
											 RASP_OVERFLOW_NOTIFY_FUNCTION	RaspOverflowNotifyFunction);

XSTATUS RASPLDI_GetCapabilities	(RASP_CAPS		   *RaspCaps);

XSTATUS RASPLDI_Start	(XCONNECTION		connectionHandle);

XSTATUS RASPLDI_GetTimerAndPacketNumber	(XCONNECTION		connectionHandle,
										 XULONG			   *time,
										 XULONG			   *PacketNumber);

XSTATUS RASPLDI_GetTSPayload	(XCONNECTION		connectionHandle,
								 XULONG				PacketNumber,
								 XUCHAR				Buffer[130]);

XSTATUS RASPLDI_ReplacePackets	(XCONNECTION		connectionHandle,
								 XUSHORT			scid,
								 XUCHAR				FromByte,
								 XUCHAR				NumBytes,
								 XUCHAR			   *ReplaceData);

#endif /* _H_RASPLDI */
#endif /* _INC_XTT067_H */

#endif /* _INC_XTT367_H */
