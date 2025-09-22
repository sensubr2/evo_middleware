#include "xtvtypes.h"	/* Use standard XTV types. */
#include "raspldi.h"

#define	_GROUP_ID_      XDEBUG_G_HARM
#define	_FILE_NAME_     "raspdistubs.c"

XSTATUS RASPLDI_Reset(XCONNECTION connectionHandle)
{return (XSTATUS)0;}

XSTATUS RASPLDI_Configure(XCONNECTION connectionHandle,
                TRIGGER_EXECUTOR TriggerExecutor,
                XUSHORT eventHighWatermark,
                XUSHORT timeHighWatermark,
			    F_RASP_EV_MASK pidIndependentEvents)
{return (XSTATUS)0;}

XSTATUS RASPLDI_SetEventMask(XCONNECTION connectionHandle,
			    XUCHAR FilterNum,
			    XUSHORT pid,
			    F_RASP_EV_MASK EventMask,
			    F_RASP_EV_MASK PayloadMask)
{return (XSTATUS)0;}

XSTATUS RASPLDI_GetEventMask(XCONNECTION connectionHandle,
			    XUCHAR FilterNum,
			    XUSHORT *pid,
			    F_RASP_EV_MASK *EventMask,
			    F_RASP_EV_MASK *PayloadMask)
{return (XSTATUS)0;}

XSTATUS RASPLDI_SetEventNotifyFunction(XCONNECTION connectionHandle,
				 RASP_EVENT_NOTIFY_FUNCTION RaspEventNotifyFunction)
{return (XSTATUS)0;}

XSTATUS RASPLDI_SetOverflowNotifyFunction(XCONNECTION connectionHandle,
                 RASP_OVERFLOW_NOTIFY_FUNCTION RaspOverflowNotifyFunction)
{return (XSTATUS)0;}

XSTATUS RASPLDI_GetCapabilities(RASP_CAPS *RaspCaps)
{return (XSTATUS)0;}

XSTATUS RASPLDI_Start(XCONNECTION connectionHandle)
{return (XSTATUS)0;}

XSTATUS RASPLDI_GetTimerAndPacketNumber(XCONNECTION connectionHandle,
			     XULONG *time,
				 XULONG *PacketNumber)
{ *time=0; *PacketNumber=0; return (XSTATUS)0;}

XSTATUS RASPLDI_GetTSPayload(XCONNECTION connectionHandle,
			    XULONG PacketNumber,
                XUCHAR Buffer[188])
{return (XSTATUS)0;}

XSTATUS RASPLDI_ReplacePackets(XCONNECTION connectionHandle,
                 XUSHORT pid,
                 XUCHAR FromByte,
                 XUCHAR NumBytes,
				 XUCHAR *ReplaceData)
{return (XSTATUS)0;}

