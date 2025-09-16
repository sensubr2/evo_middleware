/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Functions in this module may be called either from
  the client's context (should always be the eventmgr thread) or from the
  Metadata's context. All requests to this server are passed onto the mdiserver
  thread where they are processed. Client requests, are passed onto the Metadata
  and immediately a response is sent back to the client via eventmgr, Mdi
  callbacks are sent to the client vie eventmgr without any further processing.

  This file implements the Metadata Indexer server.
    
 
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#undef XDEBUG_CONFIG_COMPILE_LEVEL
#define XDEBUG_CONFIG_COMPILE_LEVEL 7


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include <unistd.h>

#include "ms_xdebug.h"
#include "xporting.h"
#include "ms_types.h"
#include "ms_port.h"
#include "event_mgr.h"
#include "mdi_server.h"
#include "ms_utils.h"
#include "meta_def.h"
#include "mdi_range_simulator.h"
#include "security.h" /* for using SECURITY_RANGE type */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* different tests that can be run */
/*--------------------------------*/

/* stall a given KP. other ranges return immediately */
#define STALL_RANGE 
/* edge case - sends immediately a (0->infinity) range, but stalls the (0->KP)
   range for some time. maybe this case is considered a MW bug */
/* #define STALL_FIRST_NON_INFINITE_RANGE  */

/* stall range instead of immediately returning range */
#ifdef STALL_RANGE 
#define KP_NUMBER_TO_STALL 4 /* which KP to stall. (1st, 2nd, ... KP) */
#define STALLING_TIME 20     /* in secs */
#endif /* STALL_RANGE */


/* End of Tests */

/* number of packets in each Key Period */
#define PACKETS_IN_KP 30000

typedef enum _RANGE_SIM_MSG_TYPE
{
    RANGE_SIM_MSG_TYPE_UNDEFINED,
    RANGE_SIM_MSG_TYPE_SET_PACKET_NUMBER,
    RANGE_SIM_MSG_TYPE_REQUEST_RANGE,
    RANGE_SIM_MSG_TYPE_LAST
} RANGE_SIM_MSG_TYPE;

typedef struct _RANGE_SIM_SET_PACKET_NUMBER_INFO
{
    XULONG  context_handle;
    XI64    packet_number;
} RANGE_SIM_SET_PACKET_NUMBER_INFO;

typedef struct _RANGE_SIM_REQUEST_RANGE_INFO
{
    XULONG  context_handle;
    XI64    range_start;
    XI64    range_length;
} RANGE_SIM_REQUEST_RANGE_INFO;

typedef struct _RANGE_SIM_MSG
{
    RANGE_SIM_MSG_TYPE type;
    union 
    {
	RANGE_SIM_SET_PACKET_NUMBER_INFO  set_packet_number_info;
	RANGE_SIM_REQUEST_RANGE_INFO      request_range_info;
    } u;
} RANGE_SIM_MSG;

typedef struct _RANGE_SIM_RANGE_NFY_INFO
{
    XULONG  context_handle;
    XI64    start_packet_number;
    XI64    end_packet_number;
    /* current time and current packet number returns dummy, so not needed */
} RANGE_SIM_RANGE_NFY_INFO;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_MDI_SERVER_FILE_ID, "MDI_RANGE_SIMULATOR");
/* XDEBUG group id */
XDEBUG_DEFINE_GROUP_INFO(MS_XDEBUG_GROUP_ID, "MS");


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* number of packets per KP */
static XI64  PacketsInKp64;  
/* flag whether it is the first packet */
static XBOOL IsFirstPacketNumber = XTRUE;
/* currently applied range */
static SECURITY_RANGE ActiveRange;
/* range notification call back function */
static META_FN_RANGE_NOTIFY RangeNotifyCallback = NULL;

/* file descriptors for sending messages to background thread */
static int RangeSimulatorPipeReadFd = -1;
static int RangeSimulatorPipeWriteFd = -1;

/* the Range Simulator thread handle */
static uint32_t RangeSimulatorThreadHandle = 0xFFFFFFFF;
/* semaphore used to protect the writes to the event mgr's pipe */
static void *RangeSimActivationSem = XNULL;

#ifdef STALL_RANGE 
static XBOOL FirstTimeStalledRangeReached = XTRUE;
#endif /* STALL_RANGE  */
/*****************************************************************************\
  \static Functions prototypes
\*****************************************************************************/
PRVFUNC void RangeSimulatorThread(void *arg);

PRVFUNC void FindKeyPeriodStart(_in_ XI64 packet_number, 
				_out_ XI64* key_period_start);

PRVFUNC void FindKeyPeriodEnd(_in_  XI64   key_period_start, 
			      _in_  int    num_KPs, 
			      _out_ XI64*  key_period_end);

PRVFUNC void HandleSetPacketNumber(
    _in_ const RANGE_SIM_SET_PACKET_NUMBER_INFO *p_info);

PRVFUNC void HandleRequestRange(
    _in_ const RANGE_SIM_REQUEST_RANGE_INFO *p_info);

PRVFUNC void SendNewRangeNfy(_in_ META_CONTEXT	      context_handle,
			     _in_ META_PACKET_NUM     start_packet_number,
			     _in_ META_PACKET_NUM     end_packet_number);

PRVFUNC void NotifyNewRangeEventMgrCB(_in_ EVENTMGR_NFY_DATA data);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC META_STATUS RANGE_SIMULATOR_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_SIMULATOR_Init");
    XDEBUG_TRACE1_0("IN");

    /* Create this semaphore locked so we can block at the end of the init */
    MS_PORT_CreateSemaphore(&RangeSimActivationSem, 0); /* locked */

    XI64SetLong(&PacketsInKp64, 0, PACKETS_IN_KP);
    
    /* currently no range applied */
    ActiveRange.low  = ms_max64;
    ActiveRange.high = ms_max64;

    /* Run range simulator's thread */
    MS_PORT_CreateThread("Range_Simulator_Thread",
			 RangeSimulatorThread,
			 E_MS_PORT_THREAD_TYPE_MDI_WT, /* for thread priority */
			 XTRUE, /* creates a msg_q */
			 &RangeSimulatorThreadHandle);

    MS_PORT_PipeCreate(&RangeSimulatorPipeReadFd, &RangeSimulatorPipeWriteFd);   

    /* wait until Range Simulator fires up */
    MS_PORT_ReleaseSemaphore(RangeSimActivationSem);

    XDEBUG_TRACE3_0("mdi_range_simulator initiated");

    return META_SUCCESS;
}

PUBFUNC META_STATUS RANGE_SIMULATOR_MetaRequestPlaybackRange(
    META_CONTEXT           contextHandle,
    META_PACKET_NUM        rangeStart,
    META_PACKET_NUM        rangeLength)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_SIMULATOR_MetaRequestPlaybackRange");
    RANGE_SIM_MSG msg; 

    XDEBUG_TRACE3_0("IN");

    msg.type = RANGE_SIM_MSG_TYPE_REQUEST_RANGE;
    msg.u.request_range_info.context_handle = contextHandle;
    msg.u.request_range_info.range_start = rangeStart; 
    msg.u.request_range_info.range_length = rangeLength; 

    /* write to pipe */
    MS_PORT_PipeWrite(RangeSimulatorPipeWriteFd,
		      (char *)&msg,
		      sizeof(msg));

    return META_SUCCESS;
}

PUBFUNC META_STATUS RANGE_SIMULATOR_MetaSetPlaybackPacketNumber	(
    META_CONTEXT        contextHandle,
    META_PACKET_NUM	packetNumber)
{    
    XDEBUG_DEFINE_FUNC_INFO("RANGE_SIMULATOR_MetaSetPlaybackPacketNumber");
    RANGE_SIM_MSG msg;

    XDEBUG_TRACE3_0("IN");

    msg.type = RANGE_SIM_MSG_TYPE_SET_PACKET_NUMBER;
    msg.u.set_packet_number_info.context_handle = contextHandle;
    msg.u.set_packet_number_info.packet_number  = packetNumber; 

    /* write to pipe */
    MS_PORT_PipeWrite(RangeSimulatorPipeWriteFd,
		      (char *)&msg,
		      sizeof(msg));

    return META_SUCCESS;
}


PUBFUNC META_STATUS RANGE_SIMULATOR_MetaRegPlayRangeNotify(
    META_FN_RANGE_NOTIFY   fnRangeNotify)
{
    XDEBUG_DEFINE_FUNC_INFO("RANGE_SIMULATOR_MetaRegPlayRangeNotify");
    XDEBUG_TRACE1_0("IN");

    RangeNotifyCallback = fnRangeNotify;

    return META_SUCCESS;
}


PUBFUNC void RANGE_SIMULATOR_MetaStartPlayback(void)
{
    /* reseting variables */ 
    /* next call to MetaSetPlaybackPacketNumber will be the firt one in this 
       playback session */
    IsFirstPacketNumber = XTRUE;
    
    /* currently no range applied */
    ActiveRange.low  = ms_max64;
    ActiveRange.high = ms_max64;
    return;
}

/* private functions */

/*---------------------------------------------------------------------------*/
PRVFUNC void RangeSimulatorThread(void *arg)
/*!<
  \Description: 
  \Parameters: 
  \- arg  : Not used
  \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC_INFO("RangeSimulatorThread");    
    XBOOL               is_running = XTRUE;
    RANGE_SIM_MSG       msg;

    /* thread is blocked until ServerThreadHandle creation */
    MS_PORT_AcquireSemaphore(RangeSimActivationSem);
    MS_PORT_ReleaseSemaphore(RangeSimActivationSem);

    XDEBUG_TRACE1_1("RangeSimulator thread started pid=%d\n", 
		    X_NDS_OS_Get_Task_Handle());
  
    XDEBUG_ASSERT(RangeSimulatorThreadHandle != MS_PORT_ILLEGAL_THREAD_HANDLE);

    while (is_running)
    {
	MS_PORT_PipeRead(RangeSimulatorPipeReadFd, &msg, sizeof(msg));
	
	XDEBUG_ASSERT(msg.type >= RANGE_SIM_MSG_TYPE_UNDEFINED &&
		      msg.type <= RANGE_SIM_MSG_TYPE_LAST);

	switch (msg.type)
	{
	    case RANGE_SIM_MSG_TYPE_SET_PACKET_NUMBER:
		HandleSetPacketNumber(&msg.u.set_packet_number_info);
		break;
	    case RANGE_SIM_MSG_TYPE_REQUEST_RANGE:
		HandleRequestRange(&msg.u.request_range_info);
		break;	
	    case RANGE_SIM_MSG_TYPE_UNDEFINED:
	    case RANGE_SIM_MSG_TYPE_LAST:
		XDEBUG_ASSERT_ZERO("invalid message received");
		break;		
	}	
    }
    XDEBUG_TRACE2_0("MDI Server background thread exiting\n");
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleRequestRange(
    _in_ const RANGE_SIM_REQUEST_RANGE_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleRequestRange");
    XI64 key_period_start;
    XI64 key_period_end;
    XDEBUG_TRACE1_0("IN");
    
    FindKeyPeriodStart(p_info->range_start, &key_period_start);
    FindKeyPeriodEnd(key_period_start, 2, &key_period_end);

    SendNewRangeNfy(p_info->context_handle,
		   key_period_start,
		   key_period_end);
    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void HandleSetPacketNumber(
    _in_ const RANGE_SIM_SET_PACKET_NUMBER_INFO *p_info)
{
    XDEBUG_DEFINE_FUNC_INFO("HandleSetPacketNumber");
    XI64 key_period_start;
    XI64 key_period_end;

    XDEBUG_TRACE1_0("IN");

    /* upon first packet number - send first range */
    if(IsFirstPacketNumber)
    {
	XDEBUG_TRACE1_0("First Packet Number. New range should be sent");
	/* send first range [0:infinity] */
	SendNewRangeNfy(p_info->context_handle,
			ms_zero64,
			ms_max64);

#ifdef STALL_FIRST_NON_INFINITE_RANGE 
	/* case in which first range limiting playback comes late */
	/* not sure should be handled, as it might be a MW bug, 
	   that should be fixed */
	XDEBUG_TRACE1_0("sleeping");
	sleep(5);
	XDEBUG_TRACE1_0("finished sleeping");
#endif /* STALL_FIRST_NON_INFINITE_RANGE */

	FindKeyPeriodStart(p_info->packet_number, &key_period_start);
	/* only one KP */
	FindKeyPeriodEnd(key_period_start, 1, &key_period_end);
	
	/* send second range [0:PACKETS_IN_KP] */
	SendNewRangeNfy(p_info->context_handle,
		       key_period_start,
		       key_period_end);

	IsFirstPacketNumber = XFALSE;
    }

    return;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FindKeyPeriodStart(_in_ XI64 packet_number, 
				_out_ XI64* key_period_start)
{
    XDEBUG_DEFINE_FUNC_INFO("FindKeyPeriodStart");
    /* 
       calculate start of Key Priod for the given packet: 
       *key_period_start = ((packet_number / PacketsInKP)) * PacketsInKP; 
    */    
      
    XI64Div(key_period_start, &packet_number, &PacketsInKp64);

    XI64Mul(key_period_start, key_period_start, &PacketsInKp64);
      
    XDEBUG_TRACE2_4("start KP for packet number (%#x, %d) is (%#x, %d)", 
		    XI64Hi(&packet_number),  
		    XI64Low(&packet_number), 
		    XI64Hi(key_period_start),  
		    XI64Low(key_period_start)); 
    return; 
}

/*---------------------------------------------------------------------------*/
PRVFUNC void FindKeyPeriodEnd(_in_  XI64   key_period_start,
			      _in_  int    num_KPs, 
			      _out_ XI64* key_period_end)
{
    XDEBUG_DEFINE_FUNC_INFO("FindKeyPeriodEnd");
    XI64 num_KPs64;
    /* 
       calculate start of Key Priod for the given packet: 
       *key_period_end = key_period_start + ( num_KPs * PacketsInKP )
    */    
    
    XI64SetLong(&num_KPs64, 0, num_KPs);
    /* key_period_end = ( num_KPs * PacketsInKP ) */
    XI64Mul(key_period_end, &num_KPs64, &PacketsInKp64);
    /* key_period_end += key_period_start */
    XI64Add(key_period_end, key_period_end, &key_period_start);	

      
    XDEBUG_TRACE2_4("end of KP for packet number (%#x, %d) is (%#x, %d)", 
		    XI64Hi(&key_period_start),  
		    XI64Low(&key_period_start), 
		    XI64Hi(key_period_end),  
		    XI64Low(key_period_end)); 
    return; 
}

/*---------------------------------------------------------------------------*/
PRVFUNC void SendNewRangeNfy(_in_ META_CONTEXT	      context_handle,
			     _in_ META_PACKET_NUM     start_packet_number,
			     _in_ META_PACKET_NUM     end_packet_number)
{
    XDEBUG_DEFINE_FUNC_INFO("SendNewRangeNfy");
    RANGE_SIM_RANGE_NFY_INFO range_nfy_info;      
    XDEBUG_TRACE1_0("IN");

#ifdef STALL_RANGE
    {	
	XI64 range_number_to_stall;
	XI64 packet_number_to_stall;

	XI64SetLong(&range_number_to_stall, 0, KP_NUMBER_TO_STALL-1);
	XI64Mul(&packet_number_to_stall,
		&PacketsInKp64,
		&range_number_to_stall);

	if((XI64Equal(&start_packet_number, &packet_number_to_stall)) &&
	   (FirstTimeStalledRangeReached == XTRUE))
	{
	    XDEBUG_TRACE1_1("stalling range for %d secs", STALLING_TIME);
	    sleep(STALLING_TIME);
	    XDEBUG_TRACE1_0("stalling end.");
	    FirstTimeStalledRangeReached = XFALSE;
	}
    }
#endif /* STALL_RANGE */
   
    /* update the currently applied range */
    ActiveRange.low  = start_packet_number;
    ActiveRange.high = end_packet_number;

    range_nfy_info.context_handle = context_handle;
    range_nfy_info.start_packet_number = start_packet_number;
    range_nfy_info.end_packet_number = end_packet_number;


    /* send response to client on event mgr thread */
    EVENTMGR_CallNfyFunc(
	&NotifyNewRangeEventMgrCB,
	NULL, /* no user data */
	&range_nfy_info, 
	sizeof(range_nfy_info));

    return;
}


PRVFUNC void NotifyNewRangeEventMgrCB(_in_ EVENTMGR_NFY_DATA data)
{
    XDEBUG_DEFINE_FUNC_INFO("NotifyNewRangeEventMgrCB");
    RANGE_SIM_RANGE_NFY_INFO *p_range_nfy_info = NULL;

    /* sanity checks */
    XDEBUG_ASSERT(data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
   
    p_range_nfy_info = 
	(RANGE_SIM_RANGE_NFY_INFO*) data.data.nfy_requested_data.p_arg;

    if(RangeNotifyCallback == NULL)
    {
	XDEBUG_WARN2_0("Range notification should be issued, "
		       "but wasn't because no function was registered");
    }
    else
    {
	RangeNotifyCallback(p_range_nfy_info->context_handle,
			    p_range_nfy_info->start_packet_number,
			    p_range_nfy_info->end_packet_number,
			    ms_zero64, /* current packet number - dummy */
			    ms_zero64); /* current time - dummy */
    }
    return;
}
