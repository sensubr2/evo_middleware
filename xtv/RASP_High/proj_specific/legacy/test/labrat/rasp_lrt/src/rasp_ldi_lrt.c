/******************************************************************************
 *
 *  rsph_ldi.c -- RASP High Level Component source file
 *
 * This file contains the RASP High Level Component, which provides an interface
 * between the (third-party) RASP Low Level Driver and higher layer software.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 *	last modified by Stephane Khelifi
 *					 
 *					 
 *
 ******************************************************************************/

#include <unistd.h>
#include <stdio.h>
#include "rasp_lrt.h"
#include "rasp_ldi_lrt.h"


/*=============================================================================*/
static XSTATUS RaspLrtOverflowNotifyFunction	(XCONNECTION			connectionHandle);


RASP_EVENT_NOTIFY_FUNCTION pEventNotifyFunc = NULL;
RASP_OVERFLOW_NOTIFY_FUNCTION *pOverflowNotifyFunc = NULL;

/*=============================================================================*/
XSTATUS RASPLDI_Reset(XCONNECTION connectionHandle)
{
	return RASPLDI_LRT_Reset(connectionHandle);
}

/*=============================================================================*/
XSTATUS RASPLDI_Configure(XCONNECTION		connectionHandle,
						  TRIGGER_EXECUTOR	TriggerExecutor,
						  XUSHORT			eventHighWatermark,
						  XUSHORT			timeHighWatermark,
						  F_RASP_EV_MASK	pidIndependentEvents)
{
	return RASPLDI_LRT_Configure(connectionHandle, 
							TriggerExecutor, 
							eventHighWatermark, 
							timeHighWatermark,
							pidIndependentEvents);
}

/*=============================================================================*/
XSTATUS RASPLDI_SetEventMask(XCONNECTION		connectionHandle,
							 XUCHAR				FilterNum,
							 XUSHORT			pid,
							 F_RASP_EV_MASK		EventMask,
							 F_RASP_EV_MASK		PayloadMask)
{
	return RASPLDI_LRT_SetEventMask(connectionHandle,
							 FilterNum,
							 pid,
							 EventMask,
							 PayloadMask);
}

/*=============================================================================*/
XSTATUS RASPLDI_GetEventMask(XCONNECTION		 connectionHandle,
							 XUCHAR				 FilterNum,
							 XUSHORT			 *pid,
							 F_RASP_EV_MASK		 *EventMask,
							 F_RASP_EV_MASK		 *PayloadMask)
{
	return RASPLDI_LRT_GetEventMask(connectionHandle,
							 FilterNum,
							 pid,
							 EventMask,
							 PayloadMask);
}

/*=============================================================================*/
XSTATUS RASPLDI_SetEventNotifyFunction( XCONNECTION						connectionHandle,
										RASP_EVENT_NOTIFY_FUNCTION		RaspEventNotifyFunction)
{
	pEventNotifyFunc = RaspEventNotifyFunction;
	printf("OREN: raspEventNotifyFunction = %d %d, %d", RaspEventNotifyFunction, pEventNotifyFunc, *pEventNotifyFunc);
	return RASPLDI_LRT_SetEventNotifyFunction(connectionHandle,
										RaspLrtEventNotifyFunction);
}

/*=============================================================================*/
XSTATUS RASPLDI_SetOverflowNotifyFunction(	XCONNECTION						connectionHandle,
											RASP_OVERFLOW_NOTIFY_FUNCTION	RaspOverflowNotifyFunction)
{
	pOverflowNotifyFunc = RaspOverflowNotifyFunction;
	return RASPLDI_LRT_SetOverflowNotifyFunction(connectionHandle,
											RaspLrtOverflowNotifyFunction);
}

/*=============================================================================*/
XSTATUS RASPLDI_GetCapabilities(RASP_CAPS *RaspCaps)
{
	return RASPLDI_LRT_GetCapabilities(RaspCaps);
}

/*=============================================================================*/
XSTATUS RASPLDI_Start(XCONNECTION connectionHandle)
{
	return RASPLDI_LRT_Start(connectionHandle);
}

/*=============================================================================*/
XSTATUS RASPLDI_GetTimerAndPacketNumber( XCONNECTION	connectionHandle,
										 XULONG			*time,
										 XULONG			*PacketNumber)
{
	return RASPLDI_LRT_GetTimerAndPacketNumber(connectionHandle,
										 time,
										 PacketNumber);
}

/*=============================================================================*/
XSTATUS RASPLDI_GetTSPayload(	XCONNECTION		connectionHandle,
								XULONG			PacketNumber,
								XUCHAR			Buffer[188])
{
	return RASPLDI_LRT_GetTSPayload(connectionHandle,
								PacketNumber,
								Buffer);
}

/*=============================================================================*/
XSTATUS RASPLDI_ReplacePackets( XCONNECTION		connectionHandle,
								XUSHORT			pid,
								XUCHAR			FromByte,
								XUCHAR			NumBytes,
								XUCHAR			*ReplaceData)
{
	return RASPLDI_LRT_ReplacePackets(connectionHandle,
								pid,
								FromByte,
								NumBytes,
								ReplaceData);
}

/*=============================================================================*/
static XSTATUS RaspLrtOverflowNotifyFunction	(XCONNECTION			connectionHandle)
{
	XSTATUS ret;

	ret = XSTATUS_ERROR;

	if (pOverflowNotifyFunc != NULL)
	{
		ret = (*pOverflowNotifyFunc) (connectionHandle);
	}
	else
	{
		printf("NDS XMD ERR: rsph_ldi_lrt no Rasp Overflow notify function was registered\n");
	}

	return ret;
}

/*=============================================================================*/
XSTATUS RaspLrtEventNotifyFunction(XCONNECTION		connectionHandle,
									XUSHORT			totalEventsNum,
									RASP_EVENT		raspEvent,
									XULONG			pktInterval,
                                    XULONG			miliToAdd,
                                    XULONG			numEvents,
                                    XULONG			lastPkt,
                                    XULONG			lastTime,
                                    XULONG		   *pUpadtedLastPkt,
									XULONG		   *pUpdatedLastTime)
{
	int		i;
	XSTATUS ret;

	if (pEventNotifyFunc != NULL)
	{
		*pUpadtedLastPkt	= lastPkt;
		*pUpdatedLastTime	= lastTime;
		printf("RaspLrtEventNotifyFunction: PktNum before the loop =%d\n", lastPkt);
		for (i=0;i<numEvents;i++)
		{
		
			*pUpadtedLastPkt		= *pUpadtedLastPkt + pktInterval;
			raspEvent.packet_number = *pUpadtedLastPkt;

			*pUpdatedLastTime	= *pUpdatedLastTime + miliToAdd;
			raspEvent.timer		= *pUpdatedLastTime;
			
			ret = (*pEventNotifyFunc)(connectionHandle, totalEventsNum, &raspEvent);
			if(ret != XSTATUS_OK)
				break;
		}	
		printf("RaspLrtEventNotifyFunction: PktNum after the loop =%d\n", *pUpdatedLastTime);
	}
	else
	{
		printf("RaspLrtEventNotifyFunction: no Rasp Event notify function was registered\n");
	}

	return ret;
}

/*=============================================================================*/
XSTATUS RaspLrtChangePktNumAndTime(XCONNECTION		connectionHandle,
									XULONG			pktInterval,
                                    XULONG			miliToAdd,
                                    XULONG			numEvents,
                                    XULONG			lastPkt,
                                    XULONG			lastTime,
                                    XULONG		   *pUpadtedLastPkt,
									XULONG		   *pUpdatedLastTime)
{
	int		i;
		
	*pUpadtedLastPkt = lastPkt;
	*pUpdatedLastTime = lastTime;
	printf("RaspLrtChangePktNumAndTime: PktNum before the loop =%d\n", lastPkt);
	for (i=0; i<numEvents; i++)
	{
		*pUpadtedLastPkt	= *pUpadtedLastPkt + pktInterval;
		*pUpdatedLastTime	= *pUpdatedLastTime + miliToAdd;
	}
	printf("RaspLrtChangePktNumAndTime: PktNum after the loop =%d\n", *pUpdatedLastTime);
	return XSTATUS_OK;
}


