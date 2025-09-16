/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup alarm_sim alarm_sim
 * @{
 */
/**
 * 
 * @file   alarm_sim.c
 * @author Keren Tal
 * @date   Fri Feb 12 10:20:23 2010
 * 
 * @brief  Simulator for XTV XUTILS Alarm, to be used on POSIX platforms only and 
 *         enable testing the ms_port_nonposix porting layer, that is using Alarm API.
 *         MUST HAVE:
 *         - POSIX platform
 *         - XTV6 codebase env with xtvser/inc/alarm.h
 *         - Called from one thread only !!!!!!!!!! (assuming only event_mgr is using nonposix "poll")
 *         - Up to 2 alarms at the time. 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
/* system include files */							    
#include <pthread.h>
#include <unistd.h> /* pipe() */
#include <poll.h>
#include <string.h> /* memset() */

/* project include files */
#include "ms_types.h"
#include "ms_xdebug.h"
#include "xtvser_common.h"
#include "alarm.h"
#include "ms_port.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_PORT_FILE_ID, "MS_PORT_NONPOSIX");

#define MAX_ALARMS    6
#define PIPE_READ_FD  PipeFds[0]
#define PIPE_WRITE_FD PipeFds[1]

typedef enum _ALARM_MESSAGE_TYPE
{
    E_ALARM_MESSAGE_TYPE_INVALID,
    E_ALARM_MESSAGE_TYPE_SET,
    E_ALARM_MESSAGE_TYPE_CANCEL,
    E_ALARM_MESSAGE_TYPE_LAST
} ALARM_MESSAGE_TYPE;

typedef struct _ALARM_CLIENT
{
    XLONG            abs_time;
    XBOOL            is_valid;
    ALARM_REL        alarm;
} ALARM_CLIENT;

typedef struct _ALARM_MESSAGE
{
    ALARM_MESSAGE_TYPE type;
    ALARM_CLIENT       client;
} ALARM_MESSAGE;

/*****************************************************************************\
\Globals								    
\*****************************************************************************/
static ALARM_CLIENT    AlarmClients[MAX_ALARMS];
static pthread_t       AlarmThreadHandle;
static int             PipeFds[2];
static XBOOL           IsAlarmInitiated = XFALSE;

/*****************************************************************************/
/** @name Private Functions                                                  */
/* @{                                                                        */
/*****************************************************************************/
PRVFUNC XSTATUS InitiateAlarm(void);
PRVFUNC void    SendMessageToThread(_in_ ALARM_MESSAGE *p_message);
PRVFUNC void   *AlarmThread(void *p_arg);
PRVFUNC XSTATUS HandleSetTimer(_in_ ALARM_CLIENT *p_client);
PRVFUNC XSTATUS HandleCancelTimer(_in_ ALARM_CLIENT *p_client);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                  */
/*****************************************************************************/

/*===========================================================================*/
XSTATUS ALARM_SetREL(ALARM_REL *p_timer)
{
    XDEBUG_DEFINE_FUNC_INFO("ALARM_SetREL");
    XSTATUS alaram_stat = XSTATUS_OK;
    ALARM_MESSAGE msg;

    /* if alarm process/pipe wasn't created yet, do it now */
    if (IsAlarmInitiated == XFALSE)
    {
	IsAlarmInitiated = XTRUE;
	XDEBUG_TRACE1_0("ALARM_SIM going to initiate alarm thread.");
	alaram_stat = InitiateAlarm();
	MS_XERR_AB(alaram_stat == XSTATUS_OK);
    }

    /* not supporting repeated alarm */
    MS_ASSERT(p_timer->repeat == XFALSE);

    msg.type = E_ALARM_MESSAGE_TYPE_SET;
    msg.client.alarm = *p_timer; 

    SendMessageToThread(&msg);

XDEBUG_EXIT_POINT:
    return alaram_stat;
}

/*===========================================================================*/
XSTATUS ALARM_ClearREL(ALARM_REL *p_timer)
{
    XDEBUG_DEFINE_FUNC_INFO("ALARM_ClearREL");
    XSTATUS alaram_stat = XSTATUS_OK;
    ALARM_MESSAGE msg;

    msg.type = E_ALARM_MESSAGE_TYPE_CANCEL;
    msg.client.alarm = *p_timer;

    SendMessageToThread(&msg);

    return alaram_stat;
}

/*****************************************************************************/
/** @name Private Functions                                                  */
/* @{                                                                        */
/*****************************************************************************/
PRVFUNC XSTATUS InitiateAlarm(void)
{
    XDEBUG_DEFINE_FUNC_INFO("InitiateAlarm");
    XSTATUS stat = XSTATUS_OK;
    
    if (pipe(PipeFds) != 0)
    {
	MS_ASSERT_ZERO("create pipe returned error");
	XERR_RAISE(stat, XSTATUS_ERROR); 
    }

    if (pthread_create(&AlarmThreadHandle, NULL, AlarmThread, NULL) != 0)
    {
	MS_ASSERT_ZERO("create thread returned error");
	XERR_RAISE(stat, XSTATUS_ERROR); 
    }
    
XDEBUG_EXIT_POINT:
    return stat;
}

PRVFUNC void SendMessageToThread(_in_ ALARM_MESSAGE *p_message)
{
    XDEBUG_DEFINE_FUNC_INFO("SendMessageToThread");
    int num_bytes_written;

    /* send a message to the pipe to wake up the background thread */
    num_bytes_written = write(PIPE_WRITE_FD, p_message, sizeof(ALARM_MESSAGE));
    
    if (num_bytes_written != sizeof(ALARM_MESSAGE))
    {
	XDEBUG_ERR1_2("Failed to send message to thread, sent: %d, expected: %d.",
		      num_bytes_written,
		      sizeof(ALARM_MESSAGE));
	MS_ASSERT_ZERO("Error: Failed to send message to thread");
    }
    
    return;
}

PRVFUNC void *AlarmThread(void *p_arg)
{
    XDEBUG_DEFINE_FUNC_INFO("AlarmThread");
    XSTATUS       status = XSTATUS_OK;
    ALARM_MESSAGE msg;
    int           timeout = -1; /* initial poll without timeout */
    int           res;
    struct pollfd fds[1]; /* only this thread's pipe */
    unsigned int  current_time;
    int           i;

    fds[0].fd = PIPE_READ_FD;
    fds[0].events = POLLIN;
    memset(&AlarmClients, 0, (sizeof(ALARM_CLIENT)*MAX_ALARMS));

    while (1)
    {
	res = poll(fds, 1, timeout);

	if (res < 0)
	{
	    XDEBUG_ERR1_1("poll failed, res=%d.", res);
	    continue;
	}
	/* check events */
	if (fds[0].revents)
	{
	    res = read(PIPE_READ_FD, &msg, sizeof(msg));
	    if (res < 0)
	    {
		XDEBUG_ERR1_1("read failed, res=%d.", res);
		continue;
	    }

	    MS_ASSERT(msg.type > E_ALARM_MESSAGE_TYPE_INVALID &&
		      msg.type < E_ALARM_MESSAGE_TYPE_LAST);
	    switch(msg.type)
	    {
		case E_ALARM_MESSAGE_TYPE_SET:
		    status = HandleSetTimer(&msg.client);
		    MS_ASSERT(status == XSTATUS_OK);
		    break;
		case E_ALARM_MESSAGE_TYPE_CANCEL:
		    status = HandleCancelTimer(&msg.client);
/* 		    MS_ASSERT(status == XSTATUS_OK); */
		    break;
		case E_ALARM_MESSAGE_TYPE_INVALID:
		case E_ALARM_MESSAGE_TYPE_LAST:
		    MS_ASSERT("invalid message type");
		    break;
	    }
	}
	/* check timeout and calc the new timeout */
	current_time = MS_PORT_GetTimeInMilli();
	timeout = -1; /* start with no new timeout */
	for (i = 0; i < MAX_ALARMS; i++)
	{
	    if (AlarmClients[i].is_valid == XTRUE)
	    {
		if (AlarmClients[i].abs_time <= current_time)
		{
		    AlarmClients[i].is_valid = XFALSE;
		    AlarmClients[i].alarm.timer_proc(&AlarmClients[i].alarm);
		}
		else
		{
		    if (timeout == -1)
		    {
			timeout = AlarmClients[i].alarm.milli;
		    }
		    else
		    {
			if ( AlarmClients[i].alarm.milli < timeout)
			{
			    timeout = AlarmClients[i].alarm.milli;
			}
		    }
		}
	    } /* is_valid */
	}

    } /* thread while 1 */

    return NULL;
}

PRVFUNC XSTATUS HandleSetTimer(_in_ ALARM_CLIENT *p_client)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetTimer");
    XSTATUS       status = XSTATUS_OK;
    int           i;
    unsigned int  current_time = MS_PORT_GetTimeInMilli();

    for (i = 0; i < MAX_ALARMS; i++)
    {
	if (AlarmClients[i].is_valid == XFALSE)
	{
	    AlarmClients[i].is_valid = XTRUE;
	    AlarmClients[i].abs_time = p_client->alarm.milli + current_time;
	    AlarmClients[i].alarm = p_client->alarm;
	    XDEBUG_TRACE1_3("ALARM_SIM: Set timer to %d, curent=%d, func=%d.", 
			    AlarmClients[i].abs_time, 
			    current_time,
			    p_client->alarm.timer_proc);
	    break;
	}
    }
    if (i == MAX_ALARMS)
    {
	XDEBUG_ERR1_3("Couldn't find slot to add client func=0x%x, milli=%d, user_data=0x%x.",
		      p_client->alarm.timer_proc,
		      p_client->alarm.milli,
		      p_client->alarm.userdata);
	status = XSTATUS_ERROR;
    }
    return status;
}

PRVFUNC XSTATUS HandleCancelTimer(_in_ ALARM_CLIENT *p_client)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleCancelTimer");
    XSTATUS       status = XSTATUS_OK;
    int           i;
    XBOOL         found = XFALSE;

    for (i = 0; i < MAX_ALARMS; i++)
    {
	if ((AlarmClients[i].is_valid == XTRUE) &&
	    (AlarmClients[i].alarm.timer_proc == p_client->alarm.timer_proc) &&
	    (AlarmClients[i].alarm.milli == p_client->alarm.milli) &&
	    (AlarmClients[i].alarm.userdata == p_client->alarm.userdata))
	{
	    AlarmClients[i].is_valid = XFALSE;
	    found = XTRUE;
	    break;
	}
    }
    if (found == XFALSE)
    {
	XDEBUG_ERR1_3("Couldn't find client with func=0x%x, milli=%d, user_data=0x%x.",
		      p_client->alarm.timer_proc,
		      p_client->alarm.milli,
		      p_client->alarm.userdata);
/* 	MS_ASSERT_ZERO("Failed to cancel timer"); */
/* 	XERR_RAISE(status, XSTATUS_ERROR); */
    }
/* XDEBUG_EXIT_POINT:
 */
    return status;
}

#include "raspldi.h"
XSTATUS RASPLDI_Reset(XCONNECTION connectionHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_Reset");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}
XSTATUS RASPLDI_SetEventMask(XCONNECTION connectionHandle,
			     XUCHAR FilterNum,
			     XUSHORT pid,
			     F_RASP_EV_MASK EventMask,
			     F_RASP_EV_MASK PayloadMask)
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_SetEventMask");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}
XSTATUS RASPLDI_Configure(XCONNECTION connectionHandle,
			  TRIGGER_EXECUTOR TriggerExecutor,
			  XUSHORT eventHighWatermark,
			  XUSHORT timeHighWatermark,
			  F_RASP_EV_MASK pidIndependentEvents)
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_Configure");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}
XSTATUS RASPLDI_SetOverflowNotifyFunction(XCONNECTION connectionHandle,
					  RASP_OVERFLOW_NOTIFY_FUNCTION RaspOverflowNotifyFunction)
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_SetOverflowNotifyFunction");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}
XSTATUS RASPLDI_SetEventNotifyFunction(XCONNECTION connectionHandle,
				       RASP_EVENT_NOTIFY_FUNCTION RaspEventNotifyFunction)
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_SetEventNotifyFunction");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}
XSTATUS RASPLDI_Start(XCONNECTION connectionHandle)
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_Start");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}
XSTATUS RASPLDI_GetTSPayload(XCONNECTION connectionHandle,
			     XULONG PacketNumber,
			     XUCHAR Buffer[188])
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_GetTSPayload");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}
XSTATUS RASPLDI_GetCapabilities(RASP_CAPS *RaspCaps)
{
/*     XDEBUG_DEFINE_FUNC_INFO("RASPLDI_GetCapabilities"); */
/*     XDEBUG_ASSERT_ZERO("not implemented"); */

    return XSTATUS_OK;
}
XSTATUS RASPLDI_GetTimerAndPacketNumber(XCONNECTION connectionHandle,
					XULONG *time,
					XULONG *PacketNumber)
{
    XDEBUG_DEFINE_FUNC_INFO("RASPLDI_GetTimerAndPacketNumber");
    XDEBUG_ASSERT_ZERO("not implemented");
    return XSTATUS_OK;
}



/** @} end addtogroup alarm_sim
 */
