/*****************************************************************************
*  Copyright (c) 2004-2005  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  EPGServices
*  Task/Module Name    :  EPGServices
*  File Name           :  Rasp_stubs.cpp
*  Author              :  ibriskma
*  Originated          :  2005/05/19 15:22:31 GMT
*
******************************************************************************/

extern "C"
{
#include "xtvtypes.h"	/* Use standard XTV types. */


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

typedef XULONG			F_RASP_EV_MASK;

typedef struct {
	F_RASP_EV_MASK	event_descriptor;
	XUSHORT			pid;
	XUSHORT			reserved;
	XULONG			packet_number;
	XULONG			timer;
	XULONG			PCR;
} RASP_EVENT;

typedef void (*RHI_FN_NOTIFY_EVENT)	(XCONNECTION			connectionHandle,
									 const RASP_EVENT	   *pRaspEvent,
									 const XUCHAR		   *pPacketPayload,
									 unsigned int			payloadLength);

typedef void (*RHI_FN_NOTIFY_OTHER)	(XCONNECTION			connectionHandle,
									 RHI_NOTIFY_ID			notifyId,
									 const char			   *message);

typedef XULONG			F_RASP_EV_MASK;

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

}

XSTATUS RaspHighInit	(unsigned int				maxBufferedEvents,
						 unsigned int				taskStackSize,
						 RHI_FN_NOTIFY_EVENT		fnNotifyEvent,
						 RHI_FN_NOTIFY_OTHER		fnNotifyOther,
						 RASP_CAPS				   *pRaspCapabilities)
{
	return XSTATUS_ERROR;
}

XSTATUS RaspStart	(XCONNECTION			connectionHandle,
					 XULONG					eventMask)
{
	return XSTATUS_ERROR;
}

XSTATUS RaspStop	(XCONNECTION			connectionHandle)
{
	return XSTATUS_ERROR;
}

XSTATUS RaspAddPidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask)
{

return 0;
}

XSTATUS RaspRemovePidFilter	(XCONNECTION			connectionHandle,
							 XUSHORT				esPid,
							 XULONG					eventMask)
{
	return XSTATUS_ERROR;
}

XSTATUS RaspHighStat	(XCONNECTION			connectionHandle,
						 int					fullStat)
{
	return XSTATUS_ERROR;
}


