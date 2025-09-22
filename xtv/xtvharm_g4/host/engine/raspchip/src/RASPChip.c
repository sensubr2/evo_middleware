/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: RASPChip.c $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:42p $    $Modtime: 3/01/05 11:53a $
  
\*****************************************************************************/



/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <memory.h>

/* project include files */
#include "xtvtypes.h"
#include "raspldi.h"
#include "xhdebug.h"
#include "xtt367.h"
#include "harmutil.h"
#include "rasputil.h"
#include "raspchip.h"
#include "record.h"
#include "porting.h"
#include "rasptest.h"

#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
  #include "dit282.h"
#elif defined(DVB_PLATFORM)
  #include "highhdi3.h"
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define		RASP_TICK_TIME			45
#define		LOCAL_MAX_BUFFERED_PAYLOADS	200000

#define     DSS_PACKET_LEN		130
#define     DSS_ECM_BODY_OFFSET         10

#define     DVB_PACKET_LEN		188
#define     DVB_ECM_BODY_OFFSET         8

#define     TAG_LENGHT          8



// e.z: This MAX_BUFFERED_PAYLOADS is redefined here (by LOCAL_MAX_BUFFERED_PAYLOADS).
// It is also defined in rasp.h
// which is used for both the target and the GUI. In the GUI we are in windows and 
// can't expect to get a real time embedded system behavior - so I increased the buffer
// size to avoid missing of payloads. (This is the same story as with 'RASP_HIGH_BUFFERED_EVENTS').
// The following experiments were done on a 10 seconds stream with 819 PCRs :
//	-	with LOCAL_MAX_BUFFERED_PAYLOADS == 20 found:
//		On a fisrt run - 419; on a second run - 24; 
//		on a third run - 819; on a forth run - 45.
//	-	with LOCAL_MAX_BUFFERED_PAYLOADS == 100 found all the payloads most of the times.
//	-	with LOCAL_MAX_BUFFERED_PAYLOADS == 750 found all the 819 payloads all the time.
// Conclusion: the sinchronization between the task that reads the payload from 
// 'payloadBuffer', when event is sent to that task, and task that fills 
// 'payloadBuffer' is not so expected. I didn't want to take chances to I increased it
//	drasticaly. It worked fine with size 5000 on a stream with 10 seconds
//  when 150 events per second. When I increased the stream to 1000 seconds,
//  I got only 8000 payloads out of ~150,000

/*****************************************************************************\
  \Variables
\*****************************************************************************/
MASK_FOR_PID   maskDB		[MAX_SECTION_FILTER];
MASK_FOR_PID   payloadDB	[MAX_SECTION_FILTER];

BUFFERED_PAYLOAD	payloadBuffer[LOCAL_MAX_BUFFERED_PAYLOADS];
XULONG				payloadBufferIdx;

RASP_EVENT_NOTIFY_FUNCTION	NotifyFunction;

static void					   *raspldiStartSem;

static XULONG					staticLastTickTime;

/* Global variable that hold information related to Packet corruption*/

CORRUPTION_FOR_PID   gl_corruptionDB	[MAX_SECTION_FILTER];
XUCHAR               gl_CorruptDataByte;
XUCHAR               gl_DataByteOffset;

/* Global DB that hold information related to ECM Packet counter*/
ECM_FOR_PID          gl_ecmDB	[MAX_SECTION_FILTER];
XULONG				 ECMBufferIdx;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XSTATUS RASP_GetPacketEvents(XUCHAR *packet, PLATFORM_FIELDS *FieldsVal, XL_TRANSPORT_TYPE transport);

XSTATUS DSSRASP_GetSysTickTime(XULONG *SysTickTime);

XBOOL DSSRASP_IsRaiseRaspTick(XULONG SysTime);

XSTATUS DSSRASP_GetLastTickTime(XULONG *TickTime);

XSTATUS DSSRASP_SetLastTickTime(XULONG TickTime);


XSTATUS DSSRASP_GetSCIDContinuity_Counter(XUSHORT pid, XUCHAR *Counter);

XSTATUS DSSRASP_SetSCIDContinuity_Counter(XUSHORT pid, XUCHAR Counter);



XSTATUS DSSRASP_GetSCIDPolarity(XUSHORT pid, XULONG *polarity);

XSTATUS DSSRASP_SetSCIDPolarity(XUSHORT pid, XULONG polarity);

XSTATUS DSSRASP_GetPktPolarirty(PLATFORM_FIELDS   DSSFieldsVal, 
								XULONG            *polarity,
								XL_TRANSPORT_TYPE transport);

XSTATUS RASP_EventProcess(XUCHAR            *packet, 
						  PLATFORM_FIELDS   FieldsVal,  
                          F_RASP_EV_MASK    eventRequest, 
						  F_RASP_EV_MASK    *eventMask,
						  XL_TRANSPORT_TYPE transport);

XSTATUS RASP_PrepareRASPEvent(PLATFORM_FIELDS   PacketFields, 
							  F_RASP_EV_MASK    eventDetected, 
							  RASP_EVENT        *raspEvent,
							  XL_TRANSPORT_TYPE transport);

XBOOL RASP_IsECM( XL_TRANSPORT_TYPE  transport,
				  PLATFORM_FIELDS    PacketFields
				);

XBOOL DSSRASP_IsCWP(PLATFORM_FIELDS   DSSFieldsVal);

XBOOL RASP_IsPolarityChanged(PLATFORM_FIELDS	packetFields,
							 XUCHAR             *packet,
							 XL_TRANSPORT_TYPE  transport,
							 XCONNECTION        connectionHandle,
						     XUSHORT            pid);

XBOOL DSSRASP_IsPolarityChanged(PLATFORM_FIELDS	DSSFieldsVal, XULONG index);
XBOOL DVBRASP_IsPolarityChanged(XUCHAR          *packet, XULONG index);


XBOOL DSSRASP_IsAUX(PLATFORM_FIELDS DSSFieldsVal);

XSTATUS RASP_ResetCorruptionDB(void);
XSTATUS RASP_ResetECMDB(void);

XBOOL RASP_IsCorruptPidExist(XCONNECTION      connectionHandle,
						     XUSHORT          pid);

XBOOL RASP_IsECMPidExist   (XCONNECTION       connectionHandle,
						    XUSHORT           pid);

XBOOL RASP_GetECMIdx        (XCONNECTION  connectionHandle,
					         XUSHORT      pid,
					         XULONG       *index);

XSTATUS RASP_SetEnabledCorruption(XCONNECTION  connectionHandle,
						          XUSHORT      pid);
XSTATUS RASP_SetECM       (XCONNECTION         connectionHandle,
						   XUSHORT             pid);



XSTATUS RASP_CorruptPacket( XCONNECTION        connectionHandle,
						    XUSHORT            packetPid,
							XUCHAR             *packet,
							XL_TRANSPORT_TYPE  transport
							);

XSTATUS RASP_ECMArrived( XCONNECTION        connectionHandle,
						    XUSHORT            packetPid,
							XUCHAR             *packet,
							XL_TRANSPORT_TYPE  transport,
							PLATFORM_FIELDS    PacketFields,
							XUCHAR             *packetCounter
							);
XSTATUS  InvertToBigEndian( XULONG *LongToInvert);

/*****************************************************************************\
  \Functions bodies - External Functions - RASPLDI API
\*****************************************************************************/
XSTATUS RASPLDI_GetCapabilities	(RASP_CAPS *RaspCaps)
{
    XULONG          ClockRate;
    F_RASP_EV_MASK  supportedEvents;

    RASP_UtlPrintf	(RASP_DEBUG, "RASPLDI_GetCapabilities called \n");
	RaspCaps->num_rasps                        = 1;
	RaspCaps->max_event_num_in_fifo            = 1;
	RaspCaps->number_of_filters                = MAX_NUM_FILTERS;
	RaspCaps->num_of_payload_buffers           = 0;
	RaspCaps->PCR_stamp                        = XTRUE;
	RaspCaps->event_generation_every_slot_time = XTRUE;
	RaspCaps->local_clock_stamp                = XTRUE;
	if (REC_GetClockRate(&ClockRate)) {
		RASP_UtlPrintf	(RASP_ERROR, "Geting the clock rate\n");
	}
	RaspCaps->event_timer_rate                 = ClockRate;
	RaspCaps->trigger_by_event                 = XTRUE;
	RaspCaps->trigger_by_time                  = XFALSE;
	
	supportedEvents = F_RASP_EV_BUNDLE_BOUNDARY;
	supportedEvents |= F_RASP_EV_CONT_NOT_SCRAMBLED;
	supportedEvents |= F_RASP_EV_CONT_SCRAMBLED_EVEN;
	supportedEvents |= F_RASP_EV_CONT_SCRAMBLED_ODD;
	supportedEvents |= F_RASP_EV_TIME_CODE;
	supportedEvents |= F_RASP_EV_RTS;
	supportedEvents |= F_RASP_EV_AUX;
	supportedEvents |= F_RASP_EV_MODIFIABLE;
	supportedEvents |= F_RASP_EV_CURRENT_FIELD;
	supportedEvents |= F_RASP_EV_PACKET_REPLACEMENT;
	supportedEvents |= F_RASP_EV_FIRST_REC_PACKET;
	supportedEvents |= F_RASP_EV_INTERNAL_RASP_TICK;
	RaspCaps->supported_events = supportedEvents;
	
	RASP_UtlPrintf	(RASP_DEBUG, "================================================================");
	RASP_UtlPrintf	(RASP_DEBUG, "         R A S P   C A P A B I L I T I E S  ");
	RASP_UtlPrintf	(RASP_DEBUG, "");
	RASP_UtlPrintf	(RASP_DEBUG, "Number of RASPs: %d", RaspCaps->num_rasps);
	RASP_UtlPrintf	(RASP_DEBUG, "Max number in fifo: %d", RaspCaps->max_event_num_in_fifo);
	RASP_UtlPrintf	(RASP_DEBUG, "Number of software filters: %d", RaspCaps->number_of_filters);
	RASP_UtlPrintf	(RASP_DEBUG, "Number of payload buffers: %d", RaspCaps->num_of_payload_buffers);
	RASP_UtlPrintf	(RASP_DEBUG, "PCR/RTS stamp supported: %d", RaspCaps->PCR_stamp);
	RASP_UtlPrintf	(RASP_DEBUG, "Ticks supported: %d", RaspCaps->event_generation_every_slot_time);
	RASP_UtlPrintf	(RASP_DEBUG, "Local clock stamp: %d", RaspCaps->local_clock_stamp);
	RASP_UtlPrintf	(RASP_DEBUG, "Time generation for the events: %d", RaspCaps->event_generation_every_slot_time);
	RASP_UtlPrintf	(RASP_DEBUG, "Event timer rate: %d", RaspCaps->event_timer_rate);
	RASP_UtlPrintf	(RASP_DEBUG, "Trigger by event: %d", RaspCaps->trigger_by_event);
	RASP_UtlPrintf	(RASP_DEBUG, "Trigger by time: %d", RaspCaps->trigger_by_time);
	RASP_UtlPrintf	(RASP_DEBUG, "Supported events: 0x%08x", RaspCaps->supported_events);
	RASP_UtlPrintf	(RASP_DEBUG, "================================================================\n");
	
        
    return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RASPLDI_SetOverflowNotifyFunction	(XCONNECTION		connectionHandle,
											 RASP_OVERFLOW_NOTIFY_FUNCTION	RaspOverflowNotifyFunction)
{
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RASPLDI_GetTimerAndPacketNumber	(XCONNECTION		connectionHandle,
										 XULONG			   *time,
										 XULONG			   *PacketNumber)
{
    RASP_UtlPrintf	(RASP_DEBUG, 
        "RASPLDI_GetTimerAndPacketNumber called ::>> connectionHandle: 0x%08x\n",
                            connectionHandle);

    /* we should check that the connection is the right one */
    if (REC_GetPacketCounter(PacketNumber))
    {
        return X_ERROR;
    }
    if (REC_GetTimer(time))
    {
        return X_ERROR;
    }
    return X_OK;
}
/*---------------------------------------------------------------------------*/

XSTATUS RASPLDI_GetTSPayload	(XCONNECTION		connectionHandle,
								 XULONG				PacketNumber,
								 XUCHAR				Buffer[RASP_TS_PACKET_SIZE])
								 /* Peter : DVB_PAYLOAD_SIZE is the biggest value */
{
	int i;

	/* Single connection support !!! */
	for(i = 0; i < LOCAL_MAX_BUFFERED_PAYLOADS; i++)
	{
		if(payloadBuffer[i].packetNum == PacketNumber)
		{
			memcpy((void*)Buffer, (void*)payloadBuffer[i].payload, RASP_TS_PACKET_SIZE );
			return X_OK;
		}
	}

    memset((void*)Buffer, 0, RASP_TS_PACKET_SIZE);

    return X_ERROR;
}
/*---------------------------------------------------------------------------*/

XSTATUS RASPLDI_SetEventNotifyFunction	(XCONNECTION		connectionHandle,
										 RASP_EVENT_NOTIFY_FUNCTION	RaspEventNotifyFunction)
{
    RASP_UtlPrintf	(RASP_DEBUG, 
        "RASPLDI_SetEventNotifyFunction called ::>> connectionHandle: 0x%08x, RaspEventNotifyFunction: 0x%08x\n",
                            connectionHandle, RaspEventNotifyFunction);
        
    /* 
        we should check that the connection is the right one 
    */
    NotifyFunction = RaspEventNotifyFunction;

    return X_OK;
}
/*---------------------------------------------------------------------------*/

XSTATUS RASPLDI_Reset(XCONNECTION connectionHandle)
{
	int i;
    RASP_UtlPrintf	(RASP_DEBUG, "RASPLDI_Reset called ::>> connectionHandle: 0x%08x\n",&connectionHandle);

    /* we should check that the connection is the right one */
    
	/* reset the list of masks */
    for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
        maskDB[i].pid                  = INVALID_PID;
		maskDB[i].polarity             = CHANGES_ES_TO_NOT_SCRAMBLED;
		maskDB[i].continuityCounter    = INVALID_CONTINUITY_COUNTER;
        maskDB[i].eMask                = 0;

		payloadDB[i].continuityCounter = 0;
        payloadDB[i].pid               = INVALID_PID;
        payloadDB[i].polarity          = 0;
        payloadDB[i].eMask             = 0;
    }

	/*
		reset the payload buffer
	*/
	for(i = 0; i < LOCAL_MAX_BUFFERED_PAYLOADS; i++)
	{
		memset((void*)&payloadBuffer[i], 0, DVB_MAX_PAYLOAD_SIZE );
	}
	payloadBufferIdx = 0;

	/*
		reset the packet counter.
	*/
	REC_SetPacketCounter(0);
	/*
		reset the last tick time.
	*/
	DSSRASP_SetLastTickTime(0);

    return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RASPLDI_Configure	(XCONNECTION		connectionHandle,
							 TRIGGER_EXECUTOR	TriggerExecutor,
							 XUSHORT			eventHighWatermark,
							 XUSHORT			timeHighWatermark,
							 F_RASP_EV_MASK		pidIndependentEvents)
{
	int		i;
	XUSHORT	pid;

    for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
		REC_GetPIDByIndex(i, &pid);

		maskDB[i].pid	=  pid;
		maskDB[i].eMask |= pidIndependentEvents;
    }

	return X_OK;
}

/*---------------------------------------------------------------------------*/

XSTATUS RASPLDI_SetEventMask	(XCONNECTION		connectionHandle,
								 XUCHAR				filterNum,
								 XUSHORT			pid,
								 F_RASP_EV_MASK		eventMask,
								 F_RASP_EV_MASK		payloadMask)
{
    int i;
    RASP_UtlPrintf	(RASP_DEBUG, 
        "RASPLDI_SetEventMask called ::>> connectionHandle: 0x%08x, FilterNum: 0x%01x, pid: 0x%04x, EventMask: 0x%08x, F_RASP_EV_MASK: 0x%08x \n",
                            connectionHandle, filterNum, pid, eventMask, payloadMask);

    /* TODO: we should check that the connection is the right one */

    /* 
        Check that there is a previous request for this specific
        pid. If there is a previous request add the current one 
        to the previous request.
    */
    for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
        if (maskDB[i].pid == pid)
        {
            maskDB[i].eMask		|= eventMask;
			payloadDB[i].eMask	|= payloadMask;
            return X_OK;
        }
    }
    
    return X_ERROR;    
}
/*---------------------------------------------------------------------------*/

XSTATUS RASPLDI_Start	(XCONNECTION		connectionHandle)
{
	/*
		free the raspldi semaphore, which confirm that the rasp was reseted.
	*/
	if(RASP_releaseRaspldiStartSemaphore() != X_OK)
	{
        RASP_UtlPrintf	(RASP_ERROR,"RASPLDI_Start: couldn't release the semaphore!\n");
        return X_ERROR; /* not recognized packet */
    }
	return X_OK;
}
/*---------------------------------------------------------------------------*/


/*****************************************************************************\
  \Functions bodies - External Functions
\*****************************************************************************/

XSTATUS RASP_SendPacket2RASP(XCONNECTION connectionHandle, XUCHAR *packet, XL_TRANSPORT_TYPE transport)
{
    PLATFORM_FIELDS		packetFields;
    F_RASP_EV_MASK		eventRequest, eventDetected, payloadRequest;
    RASP_EVENT  		raspEvent;
    XUSHORT				packetPid;
    XSTATUS				status;
    int                 i;
	XUCHAR              packetCounterBuf[8];
	XULONG              currentPacketCounter=0;

    /*
        Init of local variables
    */
    packetPid    = INVALID_PID;
    eventRequest  = 0;
    eventDetected = 0;
    memset(&raspEvent, 0, sizeof(raspEvent));


    if (REC_GetPID(packet, &packetPid, transport))
    {
        return X_ERROR;
    }

    for(i = 0; i < MAX_SECTION_FILTER; i++)
    {
        if (maskDB[i].pid == packetPid)
        {
            eventRequest	= maskDB[i].eMask;
			payloadRequest	= payloadDB[i].eMask;
            break;
        }
    }

    status = RASP_GetPacketEvents (packet, 
		                           &packetFields, 
								   transport);

    status = RASP_EventProcess    (packet, 
		                           packetFields, 
								   eventRequest, 
								   &eventDetected, 
								   transport);

    status = RASP_PrepareRASPEvent(packetFields, 
		                           eventDetected, 
								   (RASP_EVENT*)&raspEvent,
								   transport);



	/*
		If payload for this event was requested save it in queue
	*/
	if(raspEvent.event_descriptor & payloadRequest)
	{
		if(payloadBufferIdx >= LOCAL_MAX_BUFFERED_PAYLOADS)
			payloadBufferIdx = 0;

        memcpy(	(void*)payloadBuffer[payloadBufferIdx].payload, 
					(void*)packet, 	RASP_TS_PACKET_SIZE);

		payloadBuffer[payloadBufferIdx].pid         = raspEvent.pid;
		payloadBuffer[payloadBufferIdx].packetNum   = raspEvent.packet_number;
		payloadBufferIdx++;
	}

	/* If ECM payload for this event was requested*/
    if(eventRequest & ENABLE_ECM_ARRIVED_FLAG)
	{
        /* and ECM polarity was changed save it in ECM queue (ECMPayloadsBuffer).*/
		if( RASP_IsECM(transport,packetFields) == XTRUE) 
		{
			/* reset the buffer*/
			memset(&packetCounterBuf, 0, TAG_LENGHT);
			currentPacketCounter = raspEvent.packet_number;
			/* Convert the Rasp packet counter to be in big endian according the protocol between CA driver and verifier*/
			InvertToBigEndian(&currentPacketCounter);
			/* No copy it to the packetCounterBuf in lenght of 8*/
			memcpy(&packetCounterBuf[4], &currentPacketCounter, sizeof(XULONG) );

		   //only if the polarity of the ECM/CWp changed we will save it 
		   status =  RASP_ECMArrived(connectionHandle,
									packetPid, 
									packet,
									transport,
									packetFields,
									&packetCounterBuf[0]);
		   if(status != X_OK)
		   {
			   XH_Print(LOG, DBG_MOD_RASP, DBG_ERR, "RASP_SendPacket2RASP: RASP_ECMArrived() failed!", connectionHandle);
		   }
		}
	}


	/* If ECM corruption for this event was requested*/
    if(eventRequest & ENABLE_ECM_CORRUPTION_FLAG)
	{
		/* We corrupt the packet only if its ECM, Pay attention that for DVB platforms we
		assume that all packets on the PID are ECMs, for DSS we need to check the AFID first.
		only after we keep the payload file we corrupt the packet*/
		if(RASP_IsECM(transport,packetFields) == XTRUE) 
		{

   			status = RASP_CorruptPacket(connectionHandle,
										packetPid, 
										packet,
										transport);
		}
	}
	/* 
        If there is an event report it.
    */
    if (raspEvent.event_descriptor != 0)
    {
		/* Increase Global Queue Counter */
		RaspHigh_QCounter_inc();
		
		/* Send to RASP HIGH */
        NotifyFunction(connectionHandle, 1, (RASP_EVENT*)&raspEvent);
    }

    return X_OK;
}
/*---------------------------------------------------------------------------*/

XSTATUS DSSRASP_OpenFile(XCHAR *MPEGFileName, XCHAR *F2PFileName, XCHAR *LowEventsFileName, 
                         FILE **fpin, FILE **fpout, FILE **fpLowEvents)
{
	/*
		Open of DSS input file - only for read
	*/
	*fpin = fopen(MPEGFileName,"rb");
        
    /*
		Open of DSS F2P file - read/write mode
	*/
	*fpout = fopen(F2PFileName,"wb");
	/*
		Open of RASP log file - read/write mode
	*/
 	*fpLowEvents = fopen(LowEventsFileName,"wb");
	return X_OK;
}
/*---------------------------------------------------------------------------*/

XSTATUS DSSRASP_CloseFiles(FILE **fpin, FILE **fpout, FILE **fpLowEvents)
{
	fclose(*fpin);
	fclose(*fpout);
	fclose(*fpLowEvents);
	return X_OK;
}
/*---------------------------------------------------------------------------*/

/*****************************************************************************\
  \Functions bodies - Local Functions
\*****************************************************************************/

XSTATUS RASP_GetDVBPacketEvents(XUCHAR *packet, PLATFORM_FIELDS *fieldsVal)
{/* For DVB platforms */
    XSTATUS status;
	XUCHAR Cur_Index;//The current index pointing to packet bytes.

	if(0x47 != packet[0])
		XH_Print(NOLOG, DBG_MOD_RASP, DBG_NORM, "!!! Warning !!! : synchronization byte != 0x47!!!");


    fieldsVal->DVB.b_transport_error_indicator	 =	((packet[1] & 0x80) >> 7);
    fieldsVal->DVB.b_payload_unit_start_indicator = ((packet[1] & 0x40) >> 6);
    fieldsVal->DVB.b_transport_priority			 =	((packet[1] & 0x20) >> 5);

    status = REC_GetPID(packet, &(fieldsVal->DVB.PID), XL_TRANSPORT_MPEG2);

	fieldsVal->DVB.transport_scrambling_control	= ((packet[3] & 0xC0) >> 6);
	fieldsVal->DVB.adaptation_field_control		= ((packet[3] & 0x30) >> 4);
	fieldsVal->DVB.continuity_counter			= ((packet[3] & 0x0F));


    /* 
		("The Transport Stream packet header, and the adaptation field when present, 
		shall not be scrambled" - from 'ISO/IEC 13818-1')
    */
    if (fieldsVal->DVB.transport_scrambling_control != NOT_SCRAMBLED)
    {
		if(RESERVED_FOR_FUTURE_DVB_USE == fieldsVal->DVB.transport_scrambling_control)
		{
	        RASP_UtlPrintf	(RASP_ERROR,"RASP_GetPacketEvents: use of scrambling of the type RESERVED_FOR_FUTURE_DVB_USE!\n");
		}
    }


/**	memset(&(FieldsVal->events), 0, sizeof(FieldsVal->events)); **/

	if( (ADAPTATION_FIELD_ONLY  == fieldsVal->DVB.adaptation_field_control) || 
	    (ADAPTATION_AND_PAYLOAD == fieldsVal->DVB.adaptation_field_control)  )
	{/* Parse the adaptation field : */
		Cur_Index = 4;

		fieldsVal->DVB.adpf.adaptation_field_length = packet[Cur_Index++];

		if(fieldsVal->DVB.adpf.adaptation_field_length > 0)
		{
			fieldsVal->DVB.adpf.b_discontinuity_indicator				= ((packet[Cur_Index] & 0x80) >> 7);
			fieldsVal->DVB.adpf.b_random_access_indicator				= ((packet[Cur_Index] & 0x40) >> 6);
			fieldsVal->DVB.adpf.b_elementary_stream_priority_indicator	= ((packet[Cur_Index] & 0x20) >> 5);
			fieldsVal->DVB.adpf.b_PCR_flag								= ((packet[Cur_Index] & 0x10) >> 4);
			fieldsVal->DVB.adpf.b_OPCR_flag								= ((packet[Cur_Index] & 0x08) >> 3);
			fieldsVal->DVB.adpf.b_splicing_point_flag					= ((packet[Cur_Index] & 0x04) >> 2);
			fieldsVal->DVB.adpf.b_transport_private_data_flag			= ((packet[Cur_Index] & 0x02) >> 1);
			fieldsVal->DVB.adpf.b_adaptation_field_extension_flag		= ((packet[Cur_Index] & 0x01));
			Cur_Index++;

			fieldsVal->DVB.adpf.ADPF_Data = &(packet[Cur_Index]);
		}
	}
	else{
		memset(&(fieldsVal->DVB.adpf), XFALSE, sizeof(fieldsVal->DVB.adpf));
		fieldsVal->DVB.adpf.adaptation_field_length = 0;
	}

    return X_OK;  
}
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSTATUS RASP_GetDSSPacketEvents(XUCHAR *packet, PLATFORM_FIELDS *DSSFieldsVal)
{/* For DSS platforms */
    XSTATUS status;

    DSSFieldsVal->DSS.pf = ((packet[0] & 0x80) >> 7);
    DSSFieldsVal->DSS.bb = ((packet[0] & 0x40) >> 6);
    DSSFieldsVal->DSS.cf = ((packet[0] & 0x20) >> 5);
    DSSFieldsVal->DSS.cs = ((packet[0] & 0x10) >> 4);

    status = REC_GetPID(packet, &(DSSFieldsVal->DSS.scid), XL_TRANSPORT_DSS);

    /* 
        Check that the packet is not encypted, if it is 
        return because all the other DSS fields are encrypted 
        and can not be detected
    */
    if (DSSFieldsVal->DSS.cf == 0)
    {
        return (X_OK);
    }

    DSSFieldsVal->DSS.cc = ((packet[2] & 0xf0)>>4);
    DSSFieldsVal->DSS.hd = (packet[2] & 0x0f);
    
	/* ------------------------------------------------- Auxiliary Packet -- */
    if (DSSFieldsVal->DSS.hd == 0x0000)
    {   
        DSSFieldsVal->DSS.partF.adpf.mf = ((packet[3] & 0x80) >> 7);
        DSSFieldsVal->DSS.partF.adpf.cff = ((packet[3] & 0x40) >> 6);
        DSSFieldsVal->DSS.partF.adpf.afid = (packet[3] & 0x3f); 
        DSSFieldsVal->DSS.partF.adpf.afs = packet[4];
        DSSFieldsVal->DSS.partF.adpf.ADB = &(packet[5]);
    }
	
	/* ---------------------------------------------------- Basic service -- */
    else if ((DSSFieldsVal->DSS.hd & 0x0d) == 0x04)
    {
        /*Basic service*/
    }
    
	/* --------------------------------- Redundant Data and Basic Service -- */
	else if ((DSSFieldsVal->DSS.hd & 0x0d) == 0x08)
    {
        /* Redundant Data and Basic Service */
    }
    
	/* ---------------------------------- Non-MPEG Data and Basic Service -- */
	else if ((DSSFieldsVal->DSS.hd & 0x0d) == 0x0c)
    {
        /* Non-MPEG Data and Basic Service */
    }
    
	else
    {
        RASP_UtlPrintf	(RASP_ERROR,"RASP_GetPacketEvents: not a recognized packet!\n");
        return X_ERROR; /* not recognized packet */
    }
    return X_OK;
    
}

/*---------------------------------------------------------------------------*/
XSTATUS RASP_GetPacketEvents(XUCHAR *packet, PLATFORM_FIELDS *FieldsVal, XL_TRANSPORT_TYPE transport)
/*!<
  \Description: Get all the fields of a specific packet. The DSSFieldsVal is 
              : not required to be pre-init or pre-reset.
  \Parameters: 
      \- packet : pointer to the packet
      \- DSSFieldsVal : pointer to the structure where all DSS fields values 
                        for the specific packet are stored.
  \Returns: X_OK or X_ERROR 
\*---------------------------------------------------------------------------*/
{
	if (transport == XL_TRANSPORT_MPEG2)
	{
		return(RASP_GetDVBPacketEvents(packet, FieldsVal));
	}
	else
	{
		return(RASP_GetDSSPacketEvents(packet, FieldsVal));
	}
}


XSTATUS RASP_EventProcessDVB(XUCHAR *packet, PLATFORM_FIELDS FieldsVal,  
                             F_RASP_EV_MASK eventRequest, F_RASP_EV_MASK *eventMask)
{
    XSTATUS status;
    XULONG packetCounter;
    XULONG prevSCIDPolarity, pktPolarity;
	XUCHAR prevContinuity_Counter;
	XULONG lastTickTime, currentSysTickTime;
	
	static XULONG pack_counter = 0;


	if(eventRequest & PAYLOAD_UNIT_START_INDICATOR)
	{
		if(XTRUE == FieldsVal.DVB.b_payload_unit_start_indicator)
			*eventMask |= PAYLOAD_UNIT_START_INDICATOR;
	}


	if(FieldsVal.DVB.adpf.adaptation_field_length > 0)
	{
		/*changes to not scrambled: */

	}

// COMMENT: FOR MY UNDERSTANDING WE SHOULDN'T CHECK POLARITY IF DOESN'T HAVE PAYLOAD INSIDE, BUT THE HEADEND DECIDE HOW TO STRANSMIT. SO I CHECK IT ANYHOW.
//			if( (NO_ADAPTATION_FIELD  == FieldsVal.adaptation_field_control) || 
//			    (ADAPTATION_AND_PAYLOAD == FieldsVal.adaptation_field_control)  )
	{/*Packet with payload: */

		/* ----------------- Check if any scrambling change was requested -- */		
		if (((eventRequest & CHANGES_ES_TO_EVEN_SCRAMBLED) == CHANGES_ES_TO_EVEN_SCRAMBLED) ||
			((eventRequest & CHANGES_ES_TO_ODD_SCRAMBLED) == CHANGES_ES_TO_ODD_SCRAMBLED) ||
			((eventRequest & CHANGES_ES_TO_NOT_SCRAMBLED) == CHANGES_ES_TO_NOT_SCRAMBLED))
		{/* Polarity change: */
			if(DSSRASP_GetPktPolarirty(FieldsVal, &pktPolarity, XL_TRANSPORT_MPEG2))
			{
				/* no pid like FieldsVal.pid*/
			}

			if (DSSRASP_GetSCIDPolarity(FieldsVal.DVB.PID, &prevSCIDPolarity))
			{
			   /* no pid like FieldsVal.pid*/
			}
			else
			{
				if (prevSCIDPolarity != pktPolarity)
				{
					/* ----------------- Check if the specific scrambling 
					                                 change was requested -- */		
					if ((pktPolarity & eventRequest) != 0)
					{
						*eventMask |= pktPolarity;
						if (DSSRASP_SetSCIDPolarity(FieldsVal.DVB.PID, pktPolarity))
						{
							/* no pid like FieldsVal.pid*/
						}
					}
				}
			}
		}
	}

	if( (ADAPTATION_FIELD_ONLY  == FieldsVal.DVB.adaptation_field_control) || 
	    (ADAPTATION_AND_PAYLOAD == FieldsVal.DVB.adaptation_field_control)  )
	{/* Packet with adaptation field: */
		if(eventRequest & RANDOM_ACCESS_INDICATOR)
		{
			if(XTRUE == FieldsVal.DVB.adpf.b_random_access_indicator)
				*eventMask |= RANDOM_ACCESS_INDICATOR;
		}

		if(eventRequest & ES_PRIORITY_INDICATOR)
		{
			if(XTRUE == FieldsVal.DVB.adpf.b_elementary_stream_priority_indicator)
				*eventMask |= ES_PRIORITY_INDICATOR;
		}

		if(eventRequest & PCR_FLAG)
		{
			if(XTRUE == FieldsVal.DVB.adpf.b_PCR_flag)
			{
				*eventMask |= PCR_FLAG;
			}
		}

		if(eventRequest & OPCR_FLAG)
		{
			if(XTRUE == FieldsVal.DVB.adpf.b_OPCR_flag)
			{
				*eventMask |= OPCR_FLAG;
			}
		}

		if(eventRequest & SPLICING_POINT_FLAG)
		{
			if(XTRUE == FieldsVal.DVB.adpf.b_splicing_point_flag)
			{
				*eventMask |= SPLICING_POINT_FLAG;
			}
		}

		if(eventRequest & TRANSPORT_PRIVATE_DATA_FLAG)
		{
			if(XTRUE == FieldsVal.DVB.adpf.b_transport_private_data_flag)
			{
				*eventMask |= TRANSPORT_PRIVATE_DATA_FLAG;
			}
		}

		if(eventRequest & ADAPTATION_FIELD_EXTENSION_FLAG)
		{
			if(XTRUE == FieldsVal.DVB.adpf.b_adaptation_field_extension_flag)
			{
				*eventMask |= ADAPTATION_FIELD_EXTENSION_FLAG;
			}
		}

	}


	/* ----------------------------------- continuity counter check ---- */
	if( (NO_ADAPTATION_FIELD == FieldsVal.DVB.adaptation_field_control) ||
		(	(ADAPTATION_AND_PAYLOAD == FieldsVal.DVB.adaptation_field_control) &&
			(0 == FieldsVal.DVB.adpf.b_discontinuity_indicator) )
	  )
	{/*If only payload, or if there is payload with adaptation but the 
		discontinuity bit is off - make an integrity check of the MPEG 2 stream and
		make sure the contiuity counter is O.K : */

		if(DSSRASP_GetSCIDContinuity_Counter(FieldsVal.DVB.PID, &prevContinuity_Counter))
		{
			/* didn't find pid*/
		}
		else
		{
			if(FieldsVal.DVB.continuity_counter != (prevContinuity_Counter + 1) % 16)
			{
				if(prevContinuity_Counter != INVALID_CONTINUITY_COUNTER)/* If not the first recorded packet with this PID */
					XH_Print(NOLOG, DBG_MOD_RASP, DBG_NORM, 
						"!!! Warning (integrity check of the MPEG 2 stream) !!! : discontinuity in the continuity counter when sidcontiuity bit is NOT set!!!");
			}
		}

		if(DSSRASP_SetSCIDContinuity_Counter(FieldsVal.DVB.PID, FieldsVal.DVB.continuity_counter))
		{
			/* didn't find pid*/
		}
	}
	if ((eventRequest & DISCONTINUITY_INDICATOR) == DISCONTINUITY_INDICATOR)
	{
		if(XTRUE == FieldsVal.DVB.adpf.b_discontinuity_indicator)
		{/* System time-base discontinuitie, or continuity counter discontinuitie : */
			*eventMask |= DISCONTINUITY_INDICATOR;
		}
	}



	/* ----------------------------------- First recorded packet detection -- */
    if ((eventRequest & FIRST_RECORDED_PACKET) == FIRST_RECORDED_PACKET)
    {
		status = REC_GetPacketCounter(&packetCounter);
        if (0 == packetCounter)
        {
            *eventMask |= FIRST_RECORDED_PACKET;
        }
    }


	/* ----------------------------------- Tick detection -- */
	if ((eventRequest & INTERNAL_RASP_TICK) == INTERNAL_RASP_TICK)
	{
		/*
			Get current system time.
		*/
		DSSRASP_GetSysTickTime(&currentSysTickTime);
		/*
			Get the last tick time and check is still zero or bigger than the cuurent tick time.
		*/
		DSSRASP_GetLastTickTime(&lastTickTime);
		if(lastTickTime==0 || lastTickTime > currentSysTickTime)
		{
			/*
				Set last to current
			*/
			DSSRASP_SetLastTickTime(currentSysTickTime);
		}
		else
		{
			/*
				if between the last tick we pass RASP_TICK_TIME of milisecs.
			*/
			if(DSSRASP_IsRaiseRaspTick(currentSysTickTime) == XTRUE)
			{
				*eventMask |= INTERNAL_RASP_TICK;
				/*
					Set last to current
				*/
				DSSRASP_SetLastTickTime(currentSysTickTime);
			}
		}
    }
	

    
	/*
		Packet replacement detection, note that the replacement will be later
	
	if ((eventRequest & PACKET_REPLACEMENT) == PACKET_REPLACEMENT)
	{
       if (????)
       {
            *eventMask |= PACKET_REPLACEMENT;
       }
    }
    */

	
	return X_OK;

}
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
XSTATUS RASP_EventProcessDSS(XUCHAR *packet, PLATFORM_FIELDS FieldsVal,  
                             F_RASP_EV_MASK eventRequest, F_RASP_EV_MASK *eventMask)
{
    XSTATUS status;
    XULONG packetCounter;
    XULONG prevSCIDPolarity, pktPolarity;
    XBOOL isCWP;
	XULONG lastTickTime, currentSysTickTime;
	
	static XULONG pack_counter = 0;

    
	/* ---------------------------------- Auxiliary Data packet detection -- */
	if (FieldsVal.DSS.hd == 0)
    {
        if ((eventRequest & F_RASP_EV_AUX) == F_RASP_EV_AUX)
        {
            if ((FieldsVal.DSS.partF.adpf.afs == 0x05) ||
                (FieldsVal.DSS.partF.adpf.afs == 0x7d)) /* Checking valid len */       
            {
                *eventMask |= F_RASP_EV_AUX;
            }
            else
            {
                RASP_UtlPrintf	(RASP_ERROR,"RASP_EventProcess: Auxiliary event detected invalid len (%d)\n",
                            FieldsVal.DSS.partF.adpf.afs);
            }
        }
        
        /* ------------------------------------ Modifiable flag detection -- */
        if ((eventRequest & F_RASP_EV_MODIFIABLE) == F_RASP_EV_MODIFIABLE)
        {
           if (FieldsVal.DSS.partF.adpf.mf == XTRUE)
           {
                *eventMask |= F_RASP_EV_MODIFIABLE;
           }
        }

        /* 
            Checking that the current field flag is equal to 1, in case that not
            this packet can not contain RTS or CWP.
        */
        if (FieldsVal.DSS.partF.adpf.cff == XTRUE)
        {
			/* ----------------------------- Current Field flag detection -- */
            if ((eventRequest & F_RASP_EV_CURRENT_FIELD) == F_RASP_EV_CURRENT_FIELD)
            {
                *eventMask |= F_RASP_EV_CURRENT_FIELD;
            }

            /* -------------------------------------------- RTS detection -- */
            if ((eventRequest & F_RASP_EV_RTS) == F_RASP_EV_RTS)
            {
				/* ---------------------------------------------- RTS & CWP-- */
                if ((FieldsVal.DSS.partF.adpf.afid == 0x03)  &&
                    (FieldsVal.DSS.partF.adpf.mf == XTRUE))
                {
                    if (FieldsVal.DSS.partF.adpf.afs == 0x7d) /* Checking valid len */       
                    {
                        *eventMask |= F_RASP_EV_RTS;
                    }
                    else
                    {
                        RASP_UtlPrintf	(RASP_ERROR,"RASP_EventProcess: RTS event detected, invalid len (%d)\n",
                            FieldsVal.DSS.partF.adpf.afs);
                    }
                }
            }

			/* -------------------------------------------- TIME CODE -- */
            if ((eventRequest & F_RASP_EV_TIME_CODE) == F_RASP_EV_TIME_CODE)
            {
				if ((FieldsVal.DSS.partF.adpf.afid == 0x04)  &&
		            (FieldsVal.DSS.partF.adpf.mf == XTRUE))
			    {
					*eventMask |= F_RASP_EV_TIME_CODE;
		        }
			}

			/* --- CWP detection - to be decided in future implementations -- */ 
			isCWP = DSSRASP_IsCWP(FieldsVal); 
        }
    }
	else
	{
		/* ----------------------------------------------------- BB detection -- */
		if (((eventRequest & F_RASP_EV_BUNDLE_BOUNDARY) == F_RASP_EV_BUNDLE_BOUNDARY) && 
			(FieldsVal.DSS.bb == XTRUE))
		{
			*eventMask |= F_RASP_EV_BUNDLE_BOUNDARY;
		}
    
       
		/* ----------------- Check if any scrambling change was requested -- */		
		if (((eventRequest & F_RASP_EV_CONT_SCRAMBLED_EVEN) == F_RASP_EV_CONT_SCRAMBLED_EVEN) ||
			((eventRequest & F_RASP_EV_CONT_SCRAMBLED_ODD) == F_RASP_EV_CONT_SCRAMBLED_ODD) ||
			((eventRequest & F_RASP_EV_CONT_NOT_SCRAMBLED) == F_RASP_EV_CONT_NOT_SCRAMBLED))
		{
			if(DSSRASP_GetPktPolarirty(FieldsVal, &pktPolarity, XL_TRANSPORT_DSS))
			{
				/* no pid like FieldsVal.pid*/
			}
			if (DSSRASP_GetSCIDPolarity(FieldsVal.DSS.scid, &prevSCIDPolarity))
			{
			   /* no pid like FieldsVal.pid*/
			}
			else
			{
				if (prevSCIDPolarity != pktPolarity)
				{
					/* ----------------- Check if the specific scrambling 
					                                 change was requested -- */		
					if ((pktPolarity & eventRequest) != 0)
					{
						*eventMask |= pktPolarity;
						if (DSSRASP_SetSCIDPolarity(FieldsVal.DSS.scid, pktPolarity))
						{
							/* no pid like FieldsVal.pid*/
						}
					}
				}
			}
		}
    }    
    
    
	/*
		Packet replacement detection, note that the replacement will be later
	*/
	if ((eventRequest & F_RASP_EV_PACKET_REPLACEMENT) == F_RASP_EV_PACKET_REPLACEMENT)
	{
       if (FieldsVal.DSS.partF.adpf.mf == XTRUE)
       {
            *eventMask |= F_RASP_EV_PACKET_REPLACEMENT;
       }
    }
    
	/* ----------------------------------- First recorded packet detection -- */
    if ((eventRequest & F_RASP_EV_FIRST_REC_PACKET) == F_RASP_EV_FIRST_REC_PACKET)
    {
        status = REC_GetPacketCounter(&packetCounter);
        if (packetCounter == 0)
        {
            *eventMask |= F_RASP_EV_FIRST_REC_PACKET;
        }
    }

    /* ---------------------------------------------------- Tick detection -- */
	if ((eventRequest & F_RASP_EV_INTERNAL_RASP_TICK) == F_RASP_EV_INTERNAL_RASP_TICK)
    {
		/*
			Get current system time.
		*/
		DSSRASP_GetSysTickTime(&currentSysTickTime);
		/*
			Get the last tick time and check is still zero or bigger than the cuurent tick time.
		*/
		DSSRASP_GetLastTickTime(&lastTickTime);
		if(lastTickTime==0 || lastTickTime > currentSysTickTime)
		{
			/*
				Set last to current
			*/
			DSSRASP_SetLastTickTime(currentSysTickTime);
		}
		else
		{
			/*
				if between the last tick we pass RASP_TICK_TIME of milisecs.
			*/
			if(DSSRASP_IsRaiseRaspTick(currentSysTickTime) == XTRUE)
			{
				*eventMask |= F_RASP_EV_INTERNAL_RASP_TICK;
				/*
					Set last to current
				*/
				DSSRASP_SetLastTickTime(currentSysTickTime);
			}
		}
    }
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RASP_EventProcess(XUCHAR            *packet, 
						  PLATFORM_FIELDS   FieldsVal,  
                          F_RASP_EV_MASK    eventRequest, 
						  F_RASP_EV_MASK    *eventMask,
						  XL_TRANSPORT_TYPE transport)
/*!<
  \Description: Prepare the event payload in case that one or more event should 
              : reported
  \Parameters: 
      \- packet : pointer to the packet. Not sure that is needed _in_
      \- FieldsVal : structure that contains the DSS fields set for the
                      : specific packet _in_
      \- eventRequest : event mask requested for the specific PID _out_
      \- eventMask    : Event mask _in_
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{
	if (transport == XL_TRANSPORT_MPEG2)
	{
		return (RASP_EventProcessDVB(packet, FieldsVal, eventRequest, eventMask));
	}
	else
	{
		return (RASP_EventProcessDSS(packet, FieldsVal, eventRequest, eventMask));
	}
}

/*---------------------------------------------------------------------------*/
XSTATUS DSSRASP_GetSysTickTime(XULONG *SysTickTime)
/*!<
  \Description: Gets the current ticks time from the system.
  \Parameters: 
      \- SysTickTime : Current time in ticks
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
	*SysTickTime = NDS_OS_Get_Time_In_Ticks();
    return X_OK;
}

/*---------------------------------------------------------------------------*/
XBOOL DSSRASP_IsRaiseRaspTick(XULONG SysTickTime)
/*!<
  \Description: Return if need to raise RASP tick.
  \Parameters: 
      \- SysTickTime : Current system ticks time to compare with last tick time.
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
	XULONG tickTimeDelta;
	XULONG lastTime;
	XULONG deltaMiliSec;

	/* ------------------------------------------- Get the last tick time -- */
	DSSRASP_GetLastTickTime(&lastTime);
	
	/* ----------------------------- If its the first packet return false -- */
	if(!lastTime)
	{
		return XFALSE;
	}
	
	/* ----------------------------------- Compute the delta in tick time -- */
	tickTimeDelta = SysTickTime - lastTime;
	
	/* ------------------------------------------------ Put it in milisec -- */
	deltaMiliSec = (tickTimeDelta * 1000) / NDS_OS_Time_Tick_Per_Sec();
	
	/* ------------------------------------ if over the limit return true -- */
	if(deltaMiliSec >= RASP_TICK_TIME)
		return XTRUE;

    return XFALSE;
}

/*---------------------------------------------------------------------------*/
XSTATUS DSSRASP_GetLastTickTime(XULONG *TickTime)
/*!<
  \Description: Gets the current time in ticks
  \Parameters: 
      \- TickTime : Current time in ticks
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
	*TickTime = staticLastTickTime;
    return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS DSSRASP_SetLastTickTime(XULONG TickTime)
/*!<
  \Description: Sets the current time in ticks
  \Parameters: 
      \- TickTime : Time to be set in ticks.
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
	staticLastTickTime = TickTime;
    return X_OK;
}


XSTATUS DSSRASP_GetSCIDContinuity_Counter(XUSHORT pid, XUCHAR *Counter)
/*!<
  \Description: Gets the current continuity counter for a specific pid
  \Parameters: 
      \- pid : pid value
      \- Counter : continuity counter value
  \Returns: \- X_OK or
            \- X_ERROR in case that the pid was not found in the list of SCIDS
               to be filtered.
\*---------------------------------------------------------------------------*/
{
    int i;

    for(i = 0; i < MAX_SECTION_FILTER; i++)
    {
        if (maskDB[i].pid == pid)
        {
            *Counter = maskDB[i].continuityCounter;
            return X_OK;
        }
    }
    /* pid not found */
    return X_ERROR;
}


XSTATUS DSSRASP_SetSCIDContinuity_Counter(XUSHORT pid, XUCHAR counter)
/*!<
  \Description: Set the current continuity counter for a specific pid
  \Parameters: 
      \- pid : pid value
      \- counter : new continuity counter
  \Returns: \- X_OK or
            \- X_ERROR in case that the pid was not found in the list of SCIDS
               to be filtered.
\*---------------------------------------------------------------------------*/
{
    int i;

    for(i = 0; i < MAX_SECTION_FILTER; i++)
    {
        if (maskDB[i].pid == pid)
        {
            maskDB[i].continuityCounter = counter;
            return X_OK;
        }
    }
    /* pid not found */
    return X_ERROR;

}




/*---------------------------------------------------------------------------*/
XSTATUS DSSRASP_GetSCIDPolarity(XUSHORT pid, XULONG *polarity)
/*!<
  \Description: Gets the current scrambling polarity for a specific pid
  \Parameters: 
      \- pid : pid value
      \- polarity : scrambling polarity value
  \Returns: \- X_OK or
            \- X_ERROR in case that the pid was not found in the list of SCIDS
               to be filtered.
\*---------------------------------------------------------------------------*/
{
    int i;

    for(i = 0; i < MAX_SECTION_FILTER; i++)
    {
        if (maskDB[i].pid == pid)
        {
            *polarity = maskDB[i].polarity;
            return X_OK;
        }
    }
    /* Scid not found */
    return X_ERROR;
}

/*---------------------------------------------------------------------------*/
XSTATUS DSSRASP_SetSCIDPolarity(XUSHORT pid, XULONG polarity)
/*!<
  \Description: Set the current scrambling polarity for a specific pid
  \Parameters: 
      \- pid : pid value
      \- polarity : new polarity
  \Returns: \- X_OK or
            \- X_ERROR in case that the pid was not found in the list of SCIDS
               to be filtered.
\*---------------------------------------------------------------------------*/
{
    int i;

    for(i = 0; i < MAX_SECTION_FILTER; i++)
    {
        if (maskDB[i].pid == pid)
        {
            maskDB[i].polarity = polarity;
            return X_OK;
        }
    }
    /* pid not found */
    return X_ERROR;

}

/*---------------------------------------------------------------------------*/
XSTATUS DSSRASP_GetPktPolarirty(PLATFORM_FIELDS   DSSFieldsVal, 
								XULONG            *polarity,
								XL_TRANSPORT_TYPE transport)
/*!<
  \Description: Get scrambling polarity for a packet
  \Parameters: 
      \- DSSFieldsVal : DSS fields for the packet _in_
      \- polarity : pointer to the scrambling polarity _out_
  \Returns: X_OK or X_ERROR
\*---------------------------------------------------------------------------*/
{

	if (transport == XL_TRANSPORT_MPEG2)
	{
		switch (DSSFieldsVal.DVB.transport_scrambling_control)
		{
		case NOT_SCRAMBLED:
			*polarity = CHANGES_ES_TO_NOT_SCRAMBLED;
			break;
		case SCRAMBLED_WITH_EVEN_KEY:
			*polarity = CHANGES_ES_TO_EVEN_SCRAMBLED;
			break;
		case SCRAMBLED_WITH_ODD_KEY:
			*polarity = CHANGES_ES_TO_ODD_SCRAMBLED;
			break;

		default:
			*polarity = CHANGES_ES_TO_NOT_SCRAMBLED;
			RASP_UtlPrintf	(RASP_ERROR, "Scrambling control field is not valid!!!\n");
			break;
		}
	}
	else
	{

		if (DSSFieldsVal.DSS.cf == 1)
		{
			*polarity = F_RASP_EV_CONT_NOT_SCRAMBLED;
		}
		else
		{
			if (DSSFieldsVal.DSS.cs == 0)
			{
				*polarity = F_RASP_EV_CONT_SCRAMBLED_EVEN;
			}
			else
			{
				*polarity = F_RASP_EV_CONT_SCRAMBLED_ODD;
			}
		}
	}

    return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RASP_PrepareRASPEvent(PLATFORM_FIELDS   PacketFields, 
                              F_RASP_EV_MASK    eventDetected, 
                              RASP_EVENT        *raspEvent,
							  XL_TRANSPORT_TYPE transport)
/*!<
  \Description: Build the RASP event as defined in the format defined in the
                RASP low- RASP high format
  \Parameters: 
      \- PacketFields : DSS fields of the packet
      \- eventDetected : mask of the events to be detected.
      \- raspEvent : RASP event payload 
  \Returns: X_OR or X_ERROR
\*---------------------------------------------------------------------------*/
{
    XULONG packetCounter = 0, Timer = 0;
        
    /* ------------------------------------- Preparing the Packet counter -- */
    if (REC_GetPacketCounter(&packetCounter))
    {
        return X_ERROR;
    }
    
    /* ---------------------------------------------- Preparing the timer -- */
    if (DSSRASP_GetLastTickTime(&Timer))
    {
        return X_ERROR;
    }
	if (transport == XL_TRANSPORT_MPEG2)
	{
		raspEvent->event_descriptor = (XULONG) eventDetected;
	    raspEvent->packet_number = packetCounter;
	/* ---------------------------------------- Preparing the pid number -- */
		raspEvent->pid = PacketFields.DVB.PID;
		/* ---------------------------------------------- Preparing the timer -- */
		raspEvent->timer = Timer;
		if ((eventDetected & PCR_FLAG) == PCR_FLAG)
		{
			memcpy(&(raspEvent->PCR), PacketFields.DVB.adpf.ADPF_Data , sizeof(XULONG));
		}
	}
	else
	{
		raspEvent->event_descriptor = (XULONG) eventDetected;
	    raspEvent->packet_number = packetCounter;
		/* ---------------------------------------- Preparing the pid number -- */
		raspEvent->pid = PacketFields.DSS.scid;
		/* ---------------------------------------------- Preparing the timer -- */
		raspEvent->timer = Timer;
		if ((eventDetected & F_RASP_EV_RTS) == F_RASP_EV_RTS)
		{
			memcpy(&(raspEvent->PCR), PacketFields.DSS.partF.adpf.ADB, sizeof(XULONG));
		}
	}

    return X_OK;
}

/*---------------------------------------------------------------------------*/
XBOOL DSSRASP_IsCWP(PLATFORM_FIELDS   DSSFieldsVal)
/*!<
  \Description: Check if the packet contains a CWP in the payload
  \Parameters: 
      \- DSSFieldsVal : DSS fields of the packet.
  \Returns: \- XTRUE  : if the packet contains a CWP in the payload
            \- XFALSE : if the packt doesn't contains a CWP in the payload
\*---------------------------------------------------------------------------*/
{
    /*
        Check if the packet is a CWP
     */
	if (DSSFieldsVal.DSS.cf == 0)
	{
		return XFALSE;
	}

	if (((DSSFieldsVal.DSS.partF.adpf.afid == 0x03)  &&
		(DSSFieldsVal.DSS.partF.adpf.mf == XTRUE)) ||
		((DSSFieldsVal.DSS.partF.adpf.afid == 0x01)  &&
		(DSSFieldsVal.DSS.partF.adpf.mf == XTRUE))) 
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}
		
/*---------------------------------------------------------------------------*/
XBOOL DSSRASP_IsAUX(PLATFORM_FIELDS DSSFieldsVal)
/*!<
  \Description: Check if the packet contains an auxiliary data in the payload.
  \Parameters: 
      \- DSSFieldsVal : DSS fields of the packet.
  \Returns: \- XTRUE  : if the packet contains auxiliary data in the payload
            \- XFALSE : if the packt doesn't contains auxiliary data in the
                        payload
\*---------------------------------------------------------------------------*/
{
	/*
         Check if the packet is Auxiliary
	*/
	if (DSSFieldsVal.DSS.cf == 0)
	{
		return XFALSE;
	}
	
	if (DSSFieldsVal.DSS.hd == 0)
	{
		return XTRUE;
	}
	else
	{
		return XFALSE;
	}
}

/*---------------------------------------------------------------------------*/
XSTATUS RASP_createRaspldiStartSemaphore(void)
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	if (NDS_OS_CreateSemaphore(&raspldiStartSem, 0) != NDS_OS_STATUS_OK)
	{
		return(X_ERROR);
	}
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RASP_requestRaspldiStartSemaphore(void)
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	if (NDS_OS_RequestSemaphore(raspldiStartSem) != NDS_OS_STATUS_OK)
	{
		return(X_ERROR);
	}
	return X_OK;
}
   
/*---------------------------------------------------------------------------*/
XSTATUS RASP_releaseRaspldiStartSemaphore(void)
/*!<
  \Description: 
  \Parameters: 
      \- void : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	if (NDS_OS_ReleaseSemaphore(raspldiStartSem) != NDS_OS_STATUS_OK)
	{
		return(X_ERROR);
	}
	return X_OK;
}
/*---------------------------------------------------------------------------*/   
XSTATUS RASP_ResetCorruptionDB(void)
{
	int i;
	/* reset the list of masks */
    for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
        gl_corruptionDB[i].xconnection  = INVALID_XCONNECTION;
		gl_corruptionDB[i].pid          = INVALID_PID;
	}
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/   
XSTATUS RASP_ResetECMDB(void)
{
	int i;
	/* reset the list of masks */
    for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
        gl_ecmDB[i].xconnection      = INVALID_XCONNECTION;
		gl_ecmDB[i].pid              = INVALID_PID;
		gl_ecmDB[i].LastECMPolarity  = NOT_STARTED;
	}

	ECMBufferIdx = 0;
	
	return X_OK;
}
/*-------------------------The CA Driver API For DVB Platforms--------------------------------------------------*/
XSTATUS XHDICA_ECMCorruptionSettings (NDS_BYTE CorruptDataByte,
										 NDS_BYTE FromByte)
{
	/*
	   Initilized global variable. The corruption offset and data byte are the same for all pids
	   at the scope of one recording. Could not be a situation on the same recording of different offset or data byte.
	*/
 
	gl_CorruptDataByte = (XUCHAR)CorruptDataByte;
    gl_DataByteOffset  = (XUCHAR)FromByte;

	/* Reset the DB of the Pids to corrupt */
	RASP_ResetCorruptionDB();
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS XHDICA_EnableECMCorruption (NDS_ULONG x_connection,
                                              NDS_USHORT pid,
                                              NDS_BYTE enable_corruption)
{
	/* 
	  first we check if we asked to enable the pid for corruption. the gl_corruptionDB
	  contain only the pids to corrupt. 
	*/
	if(enable_corruption)
	{
		/* we check if the pid is exsit under this connection*/
		if(RASP_IsCorruptPidExist(x_connection, pid) == XFALSE)
		{
		   RASP_SetEnabledCorruption(x_connection, pid);
		}
	}

	return X_OK;
}


/*-------------------------The CA Driver API For DSS Platforms--------------------------------------------------*/
XSTATUS DSSX_CwpCorruptionSettings (NDS_BYTE CorruptDataByte,
									NDS_BYTE FromByte)
{
	/*
	   Initilized global variable. The corruption offset and data byte are the same for all pids
	   at the scope of one recording. Could not be a situation on the same recording of different offset or data byte.
	*/
 
	gl_CorruptDataByte = (XUCHAR)CorruptDataByte;
    gl_DataByteOffset  = (XUCHAR)FromByte;

	/* Reset the DB of the Pids to corrupt */
	RASP_ResetCorruptionDB();
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/
NDS_STATUS DSSX_EnableCwpCorruption (NDS_ULONG x_connection,
                                     NDS_USHORT cwp_scid,
									 NDS_BYTE enable_corruption)
{
	/* 
	  first we check if we asked to enable the pid for corruption. the gl_corruptionDB
	  contain only the pids to corrupt. 
	*/
	if(enable_corruption)
	{
		/* we check if the pid is exsit under this connection*/
		if(RASP_IsCorruptPidExist(x_connection, cwp_scid) == XFALSE)
		{
		   RASP_SetEnabledCorruption(x_connection, cwp_scid);
		}
	}

	return X_OK;
}


/*---------------------------------------------------------------------------*/


XBOOL RASP_IsCorruptPidExist(XCONNECTION  connectionHandle,
						  XUSHORT      pid)
{
    int i;

	for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
		if(gl_corruptionDB[i].xconnection  == INVALID_XCONNECTION)
		{
			return XFALSE;
		}
	
		if( (gl_corruptionDB[i].xconnection  == connectionHandle) && 
			(gl_corruptionDB[i].pid  == pid) )  
		{
			return XTRUE;
		}
	}

    return XFALSE;
}

/*---------------------------------------------------------------------------*/

XBOOL RASP_IsECMPidExist(XCONNECTION  connectionHandle,
						  XUSHORT      pid)
{
    int i;

	for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
		if(gl_ecmDB[i].xconnection  == INVALID_XCONNECTION)
		{
			return XFALSE;
		}
	
		if( (gl_ecmDB[i].xconnection  == connectionHandle) && 
			(gl_ecmDB[i].pid  == pid) )  
		{
			return XTRUE;
		}
	}

    return XFALSE;
}

/*---------------------------------------------------------------------------*/
XBOOL RASP_GetECMIdx        (XCONNECTION  connectionHandle,
					         XUSHORT      pid,
					         XULONG       *index)
{
    XULONG idx;

	for (idx = 0; idx < ECMBufferIdx; idx++)
    {
		if( (gl_ecmDB[idx].xconnection  == connectionHandle) && 
			(gl_ecmDB[idx].pid  == pid) )  
		{
			*index = idx;
			return XTRUE;
		}
	}
    return XFALSE;
}
/*---------------------------------------------------------------------------*/   
XSTATUS RASP_SetEnabledCorruption(XCONNECTION  connectionHandle,
						          XUSHORT      pid)
{
	int i;

	for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
		if(gl_corruptionDB[i].xconnection  == INVALID_XCONNECTION)
		{
			gl_corruptionDB[i].xconnection  = connectionHandle;
		    gl_corruptionDB[i].pid          = pid;
            return X_OK;
		}
	}

    return X_ERROR;
}
/*---------------------------------------------------------------------------*/   
XSTATUS RASP_SetECM(XCONNECTION  connectionHandle,
						          XUSHORT      pid)
{
	int i;

	for (i = 0; i < MAX_SECTION_FILTER; i++)
    {
		if(gl_ecmDB[i].xconnection  == INVALID_XCONNECTION)
		{
			gl_ecmDB[i].xconnection  = connectionHandle;
		    gl_ecmDB[i].pid          = pid;
			ECMBufferIdx++;
            return X_OK;
		}
	}

    return X_ERROR;
}

/*---------------------------------------------------------------------------*/   
XBOOL RASP_IsECM( XL_TRANSPORT_TYPE  transport,
				  PLATFORM_FIELDS    PacketFields
				)
{
	/* In the case of DVB we assume (Spec) that all packet on the request PID are only ECMs*/
	if (transport == XL_TRANSPORT_MPEG2)
	{
		return XTRUE;
	}
	/* In the case of DSS Not all the packets on the request SCID are CWPS, so we need to check according the AFID if its CWP or not*/
	else if(transport == XL_TRANSPORT_DSS)
	{
		
		/* Only if the packet is CWP we Corrupt it (the CWPs transmitt on the video SCID on DSS)*/
		return (DSSRASP_IsCWP(PacketFields));
	}

	return XFALSE;
}

/*---------------------------------------------------------------------------*/   
XSTATUS RASP_CorruptPacket( XCONNECTION        connectionHandle,
						    XUSHORT            packetPid,
							XUCHAR             *packet,
							XL_TRANSPORT_TYPE  transport
						   )
{
	XUSHORT	 packetLenght;
	int      i;
	
	/* we check if the pid is exsit under this connection*/
	if(RASP_IsCorruptPidExist(connectionHandle, packetPid) == XTRUE)
	{
		packetLenght = (transport == XL_TRANSPORT_MPEG2)? DVB_PACKET_LEN : DSS_PACKET_LEN;

		/* In this stage we are sure that this packet is ECM/CWP and the only different between DVB and DSS ia the packet lenght*/
		for(i = gl_DataByteOffset; i < packetLenght; i++)
		{
			packet[i] = gl_CorruptDataByte;
		}
	}
   
	return X_OK;
}


/*---------------------------------------------------------------------------*/   

XBOOL RASP_IsPolarityChanged(PLATFORM_FIELDS	packetFields,
							 XUCHAR             *packet,
							 XL_TRANSPORT_TYPE  transport,
							 XCONNECTION        connectionHandle,
						     XUSHORT            pid)
{
	XULONG index;

	/* we check if the pid is exsit under this connection at the ECM DB,
	   if not we add it to the DB.
	*/
	if(RASP_IsECMPidExist(connectionHandle, pid) == XFALSE)
	{
		   RASP_SetECM(connectionHandle, pid);
	}
   
	/* get the relevant index at the ECM DB*/
    if(RASP_GetECMIdx (connectionHandle, pid, &index)== XFALSE)
	{
		return XFALSE;
	}
	/* In the case of DVB we assume (Spec) that all packet on the request PID are only ECMs*/
	if (transport == XL_TRANSPORT_DSS )
	{
		return (DSSRASP_IsPolarityChanged(packetFields, index));
	}
	/* In the case of DSS Not all the packets on the request SCID are CWPS, so we need to check according the AFID if its CWP or not*/
	else if(transport == XL_TRANSPORT_MPEG2)
	{
		return (DVBRASP_IsPolarityChanged(packet, index));
	}

	return XFALSE;
}
/*---------------------------------------------------------------------------*/
XBOOL DSSRASP_IsPolarityChanged(PLATFORM_FIELDS	DSSFieldsVal, XULONG index)
{
    /*
        Check if the packet polarity was changed since the last polarity
     */

	/* ODD_POLARITY */
	if (DSSFieldsVal.DSS.cs != gl_ecmDB[index].LastECMPolarity)
	{
		gl_ecmDB[index].LastECMPolarity = DSSFieldsVal.DSS.cs;
		return XTRUE;
	}

	/* EVEN_POLARITY */
	else
	{
		return XFALSE;
	}

}

/*---------------------------------------------------------------------------*/

XBOOL DVBRASP_IsPolarityChanged(XUCHAR          *packet, XULONG index)

{
	Polarity_State      currentECMPolarity;

	//first we get the ecm polarity from the packet
	if(packet[5] == 0x80)
	{
		currentECMPolarity = ODD_POLARITY;
	}
	else if(packet[5] == 0x81)
	{
		currentECMPolarity = EVEN_POLARITY;
	}
	/* This case deals with packets that somehow identify as ECM (error)
	   but polarity is wrong, in this case we don't want to keep the payload */
	else
	{
       currentECMPolarity = gl_ecmDB[index].LastECMPolarity;
	}


	/* check if the polarity changed from the last time */
	if (currentECMPolarity != gl_ecmDB[index].LastECMPolarity)
	{
		gl_ecmDB[index].LastECMPolarity = currentECMPolarity;
		return XTRUE;
	}

	/* EVEN_POLARITY */
	else
	{
		return XFALSE;
	}
   
}

//---------------------------------------------------------------------------
XSTATUS RASP_ECMArrived( XCONNECTION        connectionHandle,
						    XUSHORT            packetPid,
							XUCHAR             *packet,
							XL_TRANSPORT_TYPE  transport,
							PLATFORM_FIELDS    PacketFields,
							XUCHAR             *packetCounter
							)
{
	XUCHAR		   payload_buf[RASP_TS_PACKET_SIZE];
	NDS_ODDEVEN    pack;
	XUCHAR		   tag[TAG_LENGHT];
	int            tag_length = TAG_LENGHT;
	XSTATUS        status = X_OK;
	XULONG         index;

	

       /* check if the polarity of the ECM packet was changed,
	      if it change we should keep it in the ECM payload file*/
       if(RASP_IsPolarityChanged(PacketFields, packet, transport, connectionHandle, packetPid))
	   {
		   /* set pack according to the current pid*/
		   if(RASP_GetECMIdx (connectionHandle, packetPid, &index)== XFALSE)
		   {
			   /* in case of error we initilize it to odd (arbitrary) since it really has no use in the simulator side*/
			   pack = ODD;
		   }
		   else
		   {
			   pack = gl_ecmDB[index].LastECMPolarity;
		   }

			/*copy the packet counter into tag*/
			memcpy(tag, packetCounter, TAG_LENGHT);

#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
			/*Get out only the payload from the packet and notify that ECM arrived*/
			memcpy(payload_buf, packet + DSS_ECM_BODY_OFFSET, RASP_TS_PACKET_SIZE-DSS_ECM_BODY_OFFSET );
            
			/* This callback function is called by the CA driver to notify the verifier that ECM with new polarity arrived*/
			status = DSSX_CwpArrived( connectionHandle, 
									  packetPid, 
									  payload_buf,
									  pack,
									  tag, 
									  tag_length);

#elif defined(DVB_PLATFORM)

			/*Get out only the payload from the packet and notify that ECM arrived*/
			memcpy(payload_buf, packet + DVB_ECM_BODY_OFFSET, RASP_TS_PACKET_SIZE-DVB_ECM_BODY_OFFSET );
			
			/* This callback function is called by the CA driver to notify the verifier that ECM with new polarity arrived*/
			status = HDX_EcmArrived( connectionHandle, 
									 packetPid, 
									 payload_buf,
									 pack,
									 tag, 
									 tag_length);

#endif
	   }
	return status;
}


//#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
/*----------------------Filtering CWP: CA driver verifier interface DSS -----------------------------------------------------*/   
NDS_STATUS DSSX_RequestCwp(NDS_ULONG x_connection, NDS_USHORT cwp_scid)
{
	/*
	  Reset the ECM DB.
	  for the first time, we initilize the polarity to be different from odd or even
	  so we will know to distinguish the first CWP we got no matter if it has ODD or EVEN polarity
	*/
	RASP_ResetECMDB();
	return X_OK;
}
/*---------------------------------------------------------------------------*/   
/*  This Stubs are in the CA driver simulator side. In the target side they should implemented by the CA driver
    Since there is no really buffer managment in the simulator side we implement this functions as stubs
*/
/*---------------------------------------------------------------------------*/   
NDS_STATUS DSSX_CwpProcessingFinished(NDS_ULONG x_connection,
                                      NDS_USHORT cwp_scid,
									  NDS_BYTE *cwp_buf,
									  NDS_ODDEVEN pack)
{
	return X_OK;
}
/*---------------------------------------------------------------------------*/   
NDS_STATUS DSSX_StopCwp (NDS_ULONG x_connection, NDS_USHORT cwp_scid)
{
	return X_OK;
}


/*----------------------Filtering ECM: CA driver verifier interface DVB -----------------------------------------------------*/   
//#elif defined(DVB_PLATFORM)
/*---------------------------------------------------------------------------*/   
/* each time the ca driver call to this callback function we fill the ECM payload buffer*/
NDS_STATUS HDX_RequestEcm (NDS_ULONG x_connection, NDS_USHORT pid)
{
	/*
	  Reset the ECM DB.
	  for the first time, we initilize the polarity to be different from odd or even
	  so we will know to distinguish the first ECM we got no matter if it has ODD or EVEN polarity
	*/
	RASP_ResetECMDB();
	return X_OK;
}

/*---------------------------------------------------------------------------*/   
/*  This Stubs are in the CA driver simulator side. In the target side they should implemented by the CA driver
    Since there is no really buffer managment in the simulator side we implement this functions as stubs
*/

NDS_STATUS HDX_EcmProcessingFinished(NDS_ULONG x_connection,
                                     NDS_USHORT ecm_pid,
                                     NDS_BYTE *ecm_buf,
                                     NDS_ODDEVEN pack)
{
	return X_OK;
}
/*---------------------------------------------------------------------------*/   
NDS_STATUS HDX_StopEcm(NDS_ULONG x_connection, NDS_USHORT pid)
{
	return X_OK;
}
//#endif

XSTATUS  InvertToBigEndian( XULONG *LongToInvert)
/*!<
  \Description: Inverts the endian of an unsigned long
  \Parameters: 
      \- L : (in/out) long buffer
  \Returns: OK or ERROR
\*---------------------------------------------------------------------------*/
{
	int i;
	unsigned char tmp;
	unsigned long Lout = 0;

	for (i = 0; i < 4 ; i ++)
	{
		Lout = Lout <<8;
		tmp = ((unsigned char ) *LongToInvert);
		Lout = (Lout | tmp);
		*LongToInvert = *LongToInvert >> 8;		
	}
	*LongToInvert = Lout;
	return X_OK;
}
