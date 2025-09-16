/*******************************************************************************

File name   : r a s p l d i . h

Description : Header file for RASP Low - Level driver interface.

Reference   : 1)  NDS Document  XT-T067 "RASP High-Level to Low-level i/f"
	          2)  NDS Document  XT-T057 "RASP Specification"

COPYRIGHT (C) NDS Technologies Ltd 2000

    This file is owned by NDS Technologies Ltd, and any request for modifications
    should be made to the relevent contact person
    (currently Eric Goldstein [egoldstein@ndsisrael.com])


*******************************************************************************/


#ifndef _H_RASPLDI
#define _H_RASPLDI

#include "xtvtypes.h"	/* Use standard XTV types. */


#define PAYLOAD_UNIT_START_INDICATOR	0x00000001
#define CHANGES_ES_TO_NOT_SCRAMBLED     0x00000002
#define CHANGES_ES_TO_EVEN_SCRAMBLED    0x00000004
#define CHANGES_ES_TO_ODD_SCRAMBLED     0x00000008
#define ENTIRE_SECTION_FILTER_MATCH     0x00000020
#define DISCONTINUITY_INDICATOR         0x00000100
#define RANDOM_ACCESS_INDICATOR         0x00000200
#define ES_PRIORITY_INDICATOR           0x00000400
#define PCR_FLAG                        0x00000800
#define OPCR_FLAG                       0x00001000
#define SPLICING_POINT_FLAG             0x00002000
#define TRANSPORT_PRIVATE_DATA_FLAG     0x00004000
#define ADAPTATION_FIELD_EXTENSION_FLAG 0x00008000
#define PACKET_REPLACEMENT              0x00010000
#define FIRST_RECORDED_PACKET           0x01000000
#define INTERNAL_RASP_TICK              0x02000000
#define EVENT_MASK_SPARE                0xFCFE00D0


typedef XULONG			F_RASP_EV_MASK;

typedef struct {
	F_RASP_EV_MASK	event_descriptor;
	XUSHORT			pid;
	XUSHORT			reserved;
	XULONG			packet_number;
	XULONG			timer;
	XULONG			PCR;
} RASP_EVENT;

typedef struct {
	F_RASP_EV_MASK	supported_events;
	XULONG			event_timer_rate;
	XUSHORT			num_rasps;
	XUSHORT			max_event_num_in_fifo;
	XUSHORT			num_of_payload_buffers;
	XUSHORT			number_of_filters;
	XBOOL			event_generation_every_slot_time;
	XBOOL			PCR_stamp;
	XBOOL			local_clock_stamp;
	XBOOL			trigger_by_event;
	XBOOL			trigger_by_time;
} RASP_CAPS;

typedef enum
{
    F_TRIGGER_BY_TIME = 1,
    F_TRIGGER_BY_EVENT = 2
} TRIGGER_EXECUTOR;


typedef XSTATUS (*RASP_EVENT_NOTIFY_FUNCTION)(XCONNECTION connectionHandle, XUSHORT NumEvents, RASP_EVENT RaspEvents[]);

typedef XSTATUS (*RASP_OVERFLOW_NOTIFY_FUNCTION)(XCONNECTION connectionHandle);


XSTATUS RASPLDI_Reset(XCONNECTION connectionHandle);

XSTATUS RASPLDI_Configure(XCONNECTION connectionHandle,
                TRIGGER_EXECUTOR TriggerExecutor,
                XUSHORT eventHighWatermark,
                XUSHORT timeHighWatermark,
			    F_RASP_EV_MASK pidIndependentEvents);

XSTATUS RASPLDI_SetEventMask(XCONNECTION connectionHandle,
			    XUCHAR FilterNum,
			    XUSHORT pid,
			    F_RASP_EV_MASK EventMask,
			    F_RASP_EV_MASK PayloadMask);

XSTATUS RASPLDI_GetEventMask(XCONNECTION connectionHandle,
			    XUCHAR FilterNum,
			    XUSHORT *pid,
			    F_RASP_EV_MASK *EventMask,
			    F_RASP_EV_MASK *PayloadMask);

XSTATUS RASPLDI_SetEventNotifyFunction(XCONNECTION connectionHandle,
				 RASP_EVENT_NOTIFY_FUNCTION RaspEventNotifyFunction);

XSTATUS RASPLDI_SetOverflowNotifyFunction(XCONNECTION connectionHandle,
                 RASP_OVERFLOW_NOTIFY_FUNCTION RaspOverflowNotifyFunction);

XSTATUS RASPLDI_GetCapabilities(RASP_CAPS *RaspCaps);

XSTATUS RASPLDI_Start(XCONNECTION connectionHandle);

XSTATUS RASPLDI_GetTimerAndPacketNumber(XCONNECTION connectionHandle,
			     XULONG *time,
				 XULONG *PacketNumber);

XSTATUS RASPLDI_GetTSPayload(XCONNECTION connectionHandle,
			    XULONG PacketNumber,
                XUCHAR Buffer[188]);

XSTATUS RASPLDI_ReplacePackets(XCONNECTION connectionHandle,
                 XUSHORT pid,
                 XUCHAR FromByte,
                 XUCHAR NumBytes,
				 XUCHAR *ReplaceData);

#endif /* _H_RASPLDI */
