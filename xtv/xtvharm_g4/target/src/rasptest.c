/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  RASP Test manager, which manages all the RASP test sequence.

  Created by Shlomi Rosenberg Oct 2003
  Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include "xtvtypes.h"
#include "xcom.h"
#include "harmonizer.h"
#include "xporting.h"
#include "xtvfsapi.h"
#include "xhdebug.h"
#include "harmutil.h"
#include "raspldi.h"
#include "rasp_hil.h"
#include "rasp.h"
#include "rasptest.h"

#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
  #include "dit282.h"
#elif defined(DVB_PLATFORM)
  #include "highhdi3.h"
#include "cahdiver.h"  
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: rasptest.c $"
#define FILE_REVISION       "$Revision: 1 $"
#define FILE_DATE           "$Date: 6/21/05 10:06a $"

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME;

#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "rasptest.c"

/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XLONG					MaxTimerInterval;
static RASP_RECORD_OBJECT  		ObjectTable[MAX_RASP_RECORDINGS];

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS 	ProcessEvent			(	RASP_RECORD_OBJECT	*pObject,
											const RASP_EVENT	*pRaspEvent,
											XBOOL				*pIsLastInBuff	);

static XSTATUS 	ProcessPayload			(	RASP_RECORD_OBJECT	*pObject,
											const RASP_EVENT	*pRaspEvent,
											const XUCHAR		*pPacketPayload,
											XULONG				payloadLength,
											XBOOL				*pIsLastInBuff	);

static XSTATUS 	ValidateEvent			(	RASP_RECORD_OBJECT	*pObject,
											const RASP_EVENT	*pRaspEvent		);

static XSTATUS 	ValidatePayload			(	RASP_RECORD_OBJECT	*pObject,
											const RASP_EVENT	*pRaspEvent,
											const XUCHAR		*pPacketPayload,
											XULONG				*payloadLength	);

static XSTATUS 	FlushEvents				(	RASP_RECORD_OBJECT	*pObject		);

static XSTATUS 	FlushPayloads			(	RASP_RECORD_OBJECT	*pObject		);

static XSTATUS 	FlushECMPayloads		(	RASP_RECORD_OBJECT	*pObject		);

static XSTATUS  GetNotPidRelatedEvents	(	RASP_RECORD_OBJECT	*pObject,
											RASP_EVENT			*pFixedRaspEvent);

static XSTATUS  GetPidRelatedEvents		(	const RASP_EVENT	*pRaspEvent,
											RASP_EVENT			*pFixedRaspEvent);

static XSTATUS 	OpenSupportFiles		(	RASP_RECORD_OBJECT	*pObject		);

static XSTATUS 	CloseSupportFiles		(	RASP_RECORD_OBJECT	*pObject		);

static XSTATUS 	AddRaspRecordObject		(	RASP_RECORD_OBJECT	**ppObject		);

static XSTATUS 	FreeRaspRecordObject	(	RASP_RECORD_OBJECT	*pObject		);

static XSTATUS 	GetRaspRecordObject		(	XCONNECTION			xConnection,
											RASP_RECORD_OBJECT	**ppObject		);

/* for platforms that works with rasp high that notify for last event */
#ifdef XH_RHI_INCLUDE_LAST_EVENT_NOTIFY
      static void raspEventNotify	    (   XCONNECTION			xConnection,
							                const RASP_EVENT	*pRaspEvent,
							                const XUCHAR	    *pPacketPayload,
											unsigned int		payloadLength,
											XBOOL               isLastEvent);
#else
      static void 	raspEventNotify	    (	XCONNECTION			xConnection,
											const RASP_EVENT	*pRaspEvent,
											const XUCHAR		*pPacketPayload,
											unsigned int		payloadLength	);
#endif

void 			raspOtherNotify	 		(	XCONNECTION			xConnection,
											RHI_NOTIFY_ID		notifyId,
											const char			*message		);

static void		ResetObjectData			(	RASP_RECORD_OBJECT	*pObject		);

static NDS_STATUS RaspTestEcmArrived (NDS_ULONG x_connection,
                           NDS_USHORT ecm_pid,
                           NDS_BYTE *ecm_buf,
                           NDS_ODDEVEN pack,
                           NDS_BYTE *tag,
                                            int                 tag_length,
											XUCHAR				payloadOffset   );



/* statistic parameter: RASP High Task - Queue capacity parametetr */
static unsigned long g_QCounter;
/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void RaspTestPrintVer(void)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", HelloString);
}

/*===========================================================================*/
XSTATUS RaspTestInit(void)
{
#ifdef XH_RHI_COMMON_RASP_EVENT	
	COMMON_RASP_CAPS	raspCapabilities;
#else
	RASP_CAPS			raspCapabilities;
#endif
	RASP_RECORD_OBJECT	*pObject;

    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestInit().");

	for (pObject = &ObjectTable[0]; pObject < &ObjectTable[MAX_RASP_RECORDINGS]; pObject++)
		ResetObjectData(pObject);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestInit: %d Rasp Record Objects Initialized", MAX_RASP_RECORDINGS);

	/* Initialize RaspHigh Component */
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestInit: Calling RaspHighInit...");
	if(RaspHighInit(RASP_HIGH_BUFFERED_EVENTS,
					RASP_HIGH_STACK_SIZE,
					(RHI_FN_NOTIFY_EVENT)raspEventNotify,
					raspOtherNotify,
					&raspCapabilities) != X_OK)
	{
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestInit: RaspHighInit() failed!!!");
		return(X_ERROR);
	}

		/* print RASP Capabilities to debug output */
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: *********** RASP Capabilities **********************.");
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Event timer rate:          %10u          **.",raspCapabilities.event_timer_rate);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Num rasps:                 %10d          **.",raspCapabilities.num_rasps);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Max event num in fifo:     %10d          **.",raspCapabilities.max_event_num_in_fifo);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Num of payload buffers:    %10d          **.",raspCapabilities.num_of_payload_buffers);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Number of filters:         %10d          **.",raspCapabilities.number_of_filters);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Event generation every slot time: [%s]          **.",(raspCapabilities.event_generation_every_slot_time?"X":" "));
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** PCR stamp:                        [%s]          **.",(raspCapabilities.PCR_stamp?"X":"  "));
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Local clock stamp:                [%s]          **.",(raspCapabilities.local_clock_stamp?"X":" "));
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Trigger by event:                 [%s]          **.",(raspCapabilities.trigger_by_event?"X":" "));
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ** Trigger by time:                  [%s]          **.",(raspCapabilities.trigger_by_time?"X":" "));            
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG,"RaspTestInit: ****************************************************.");

	MaxTimerInterval = (raspCapabilities.event_timer_rate / 10);


	/* statistic parameter: RASP High Task - Queue capacity parametetr */

	return X_OK;
}

/*===========================================================================*/
XSTATUS RaspTestStart(RASP_RECORD_OBJECT *pObject)
{
	XSTATUS					status;
	XULONG					i = 0;
	RASP_EVENT				tmpRaspEvent;

#ifdef USE_MDI_XTV6
	RASP_INDEXER_EVENT_TYPE rasp_event_type;
	RASP_TS_MODE			rasp_ts_mode;
    RASP_HIGH_CONTEXT       rasp_high_con;


	rasp_event_type = RASP_EVENT_TYPE;
    #if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
	rasp_ts_mode = RASP_TS_MODE_DSS;
    #elif defined(DVB_PLATFORM)
	rasp_ts_mode = RASP_TS_MODE_MPEG2;
    #endif
#endif
	/* Init the LocalRaspEvent Buff */
	memset(&tmpRaspEvent, 0, sizeof(RASP_EVENT));

    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart(xConn=%d tuner=%d).", pObject->xConnection, pObject->tunerNumber);
	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Settings: Debug[%s], Ticks[%s], StopLast[%s]",
				(pObject->isDebugPrint)?"X":" ", (pObject->isTicksPrint)?"X":" ", (pObject->isStopAtLastPacket)?"X":" ");

	/* Alocate a record to the ObjectTable */
	if(AddRaspRecordObject(&pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: AddRaspRecordDescriptor() failed!");
		
		//Alex:  In case I opened support files from RASP automation, then i better close them here
		if(	INVALID_FILE_HANDLE != pObject->eluFileHandle || 
			INVALID_FILE_HANDLE != pObject->pluFileHandle ||
			INVALID_FILE_HANDLE != pObject->ECMpluFileHandle)
			{
				CloseSupportFiles(pObject); 
			}
		return X_ERROR;
	}

	/* First we open the ELUFILE and LogFile if needed for this recording */
	if(OpenSupportFiles(pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: OpenSupportFiles() failed!!!");
		FreeRaspRecordObject(pObject);
		return X_ERROR;
	}

	/*
	   we are calling to CorruptionSettings anyway, the real call that will 
	   take effect if to corrupt or not will be XHDICA_EnableECMCorruption.
	   Please note that the API between DVB and DSS is different in the call names only
    */
#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
		XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling to DSSX_CwpCorruptionSettings (CorruptDataByte=%02X CorruptOffset=%02X).", pObject->CorruptDataByte, pObject->CorruptOffset);
		status = DSSX_CwpCorruptionSettings(pObject->CorruptDataByte, pObject->CorruptOffset);
		if (status != X_OK)
		{
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStart: DSSX_CwpCorruptionSettings() failed!");
			return X_ERROR;
		}
#elif defined(DVB_PLATFORM)
		XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling to XHDICA_ECMCorruptionSettings (CorruptDataByte=%02X CorruptOffset=%02X).", pObject->CorruptDataByte, pObject->CorruptOffset);
		status = XHDICA_ECMCorruptionSettings(pObject->CorruptDataByte, pObject->CorruptOffset);
		if (status != X_OK)
		{
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStart: XHDICA_ECMCorruptionSettings() failed!");
			return X_ERROR;
		}
#endif

#ifdef USE_MDI_XTV6
		// In case of XTV6 env we should open the the RASP High descriptor
		// Speaking with Tzachi (MDI) in 9 Jul 07 he suggest to do :
		// 1) look how it is handled in getContextByConMeta function in meta_rsp 
		// OR
		// 2) Use any number (maybe to use the xConnection, in order to get a unique number for
		//    RASP_HIGH_CONTEXT type.
		rasp_high_con = (RASP_HIGH_CONTEXT)pObject->xConnection;
		RaspOpenDesc(pObject->xConnection, rasp_high_con);
#endif

	/* STEP #1 - Add the filters for this recording. The filters added at this stage are only the PID related ones. */
	while((pObject->packetFilters[i].pid != INVALID_PID) && (i < MAX_FILTERS))
	{
		/* First the non-packet payload mask */
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Adding Event masks...");
		if (GetPidRelatedEvents (&(pObject->packetFilters[i]), &tmpRaspEvent) == X_OK)
		{
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling RaspAddPidFilter (xCon=%d,Filter=%d,pid=0x%04X,events=%08X).",
			 										pObject->xConnection, i, pObject->packetFilters[i].pid, tmpRaspEvent.event_descriptor);
#ifdef USE_MDI_XTV6
            if(RaspAddPidFilter(rasp_high_con,
								pObject->packetFilters[i].pid,
								tmpRaspEvent.event_descriptor,
								rasp_event_type) != X_OK)

#else
            if(RaspAddPidFilter(pObject->xConnection,
								pObject->packetFilters[i].pid,
								tmpRaspEvent.event_descriptor) != X_OK)
#endif
			{
                XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: RaspAddPidFilter() failed!!!");
				CloseSupportFiles(pObject);
				FreeRaspRecordObject(pObject);
				return(X_ERROR);
			}
		}
		else
		{
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: No Event masks to add (xCon=%d,Filter=%d,Pid=0x%04X,events=%08X).",
                          pObject->xConnection, i, pObject->packetFilters[i].pid, pObject->packetFilters[i].event_descriptor);
		}

		/* Now we add the payload events.  NOTE: PCR is used for the payload mask */
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Adding Payload masks...");
		if(tmpRaspEvent.PCR)
		{
			tmpRaspEvent.PCR |= EVENT_MASK_PAYLOAD;
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling RaspAddPidFilter (xCon=%d,Filter=%d,Pid=0x%04X,events=%08X)...",
											 		pObject->xConnection, i, pObject->packetFilters[i].pid, tmpRaspEvent.PCR);

#ifdef USE_MDI_XTV6
            if(RaspAddPidFilter(rasp_high_con,
								pObject->packetFilters[i].pid,
								tmpRaspEvent.PCR/*!!!*/,
								rasp_event_type) != X_OK)

#else
            if(RaspAddPidFilter(pObject->xConnection,
								pObject->packetFilters[i].pid,
								tmpRaspEvent.PCR/*!!!*/) != X_OK)
#endif

			{
                XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: RaspAddPidFilter() failed!!!");
				CloseSupportFiles(pObject);
				FreeRaspRecordObject(pObject);
				return(X_ERROR);
			}
		}
		else
		{
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: No Payload masks to add (xCon=%d,Filter=%d,Pid=0x%04X,events=%08X)...",
				 		  pObject->xConnection, i, pObject->packetFilters[i].pid, pObject->packetFilters[i].event_descriptor);
        }

		/* 
		   Now we call to enable/disable corruption according to the mask (user request from GUI)
		   This call is per pid. The mask of enabling corruption is ENABLE_ECM_CORRUPTION_FLAG = 0x40000000
		*/
#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling to DSSX_EnableCwpCorruption (Event Mask=%d)", tmpRaspEvent.event_descriptor);
			DSSX_EnableCwpCorruption (pObject->xConnection,
				pObject->packetFilters[i].pid,
				(NDS_BYTE)((tmpRaspEvent.event_descriptor & ENABLE_ECM_CORRUPTION_FLAG)?1:0));
#elif defined(DVB_PLATFORM)
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling to XHDICA_EnableECMCorruption (Event Mask=%d)", tmpRaspEvent.event_descriptor);
			XHDICA_EnableECMCorruption (pObject->xConnection,
				pObject->packetFilters[i].pid,
				(NDS_BYTE)((tmpRaspEvent.event_descriptor & ENABLE_ECM_CORRUPTION_FLAG)?1:0));
#endif
		
       /*
			If ECM payload Mask for this event was requested we simulate the verifier calling
			to CA driver. In this call the verifier request to get notification from the CA driver 
			each time ECM/CWP arrived (callback function implement at verifier side).
       */
		if(tmpRaspEvent.event_descriptor & ENABLE_ECM_ARRIVED_FLAG)
		{
				pObject->isEcmRequest = XTRUE;

#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
				XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling to DSSX_RequestCwp (xConn=%d SCID=%d).", pObject->xConnection, pObject->packetFilters[i].pid);
				DSSX_RequestCwp(pObject->xConnection, pObject->packetFilters[i].pid);
  
#elif defined(DVB_PLATFORM)
  			    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling to HDX_RequestEcm (xConn=%d PID=%d).", pObject->xConnection, pObject->packetFilters[i].pid);
				HDX_RequestEcm(pObject->xConnection, pObject->packetFilters[i].pid);

#endif

		}

	    i++;
	}

    pObject->isLastPacketArrived = XFALSE;

	/* STEP #2 - Starting the RASP */
    status = GetNotPidRelatedEvents (pObject, &tmpRaspEvent);
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: NotPidRelatedEvents() status[%d] events[%08x]", status, tmpRaspEvent.event_descriptor);

	/* Start the RASP */
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStart: Calling RaspStart(xConn=%d, events=%08x)...", pObject->xConnection, tmpRaspEvent.event_descriptor);
	if(RaspStart(	pObject->xConnection,
#ifndef USE_MDI_XTV6
					tmpRaspEvent.event_descriptor) != X_OK)
#else
					tmpRaspEvent.event_descriptor,
					rasp_event_type,
					rasp_ts_mode) != X_OK)
#endif

	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: RaspStart() failed!!!");
		CloseSupportFiles(pObject);
		FreeRaspRecordObject(pObject);
	    return(X_ERROR);
	}

	return (X_OK);
}

/*===========================================================================*/
XSTATUS RaspTestStop(XCONNECTION	xConnection)
{
	RASP_RECORD_OBJECT	*pObject;
	XULONG				i = 0;
	XSTATUS             status = X_OK;
	RASP_EVENT			tmpRaspEvent;

#ifdef USE_MDI_XTV6
	RASP_INDEXER_EVENT_TYPE rasp_event_type;
    RASP_HIGH_CONTEXT       rasp_high_con;

	rasp_event_type = RASP_EVENT_TYPE;
    rasp_high_con = (RASP_HIGH_CONTEXT)xConnection;
#endif


    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop(xConn=%d).", xConnection);

	/* Init the LocalRaspEvent Buff */
	memset(&tmpRaspEvent, 0, sizeof(RASP_EVENT));

	/* First we get the rasp record pObject corresponding to the xConnection */
	if(GetRaspRecordObject(xConnection, &pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop(xConn=%d): GetRaspRecordObject() failed!", xConnection);
		return X_ERROR;
	}

	/* Ask the CA driver to Stop  sending ECMs*/
	if(pObject->isEcmRequest == XTRUE)
	{
#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
			while((pObject->packetFilters[i].pid != INVALID_PID) && (i < MAX_FILTERS))
			{
				if( pObject->packetFilters[i].event_descriptor & ENABLE_ECM_ARRIVED_FLAG)
				{
					XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: Calling to DSSX_StopCwp (xConn=%d SCID=%d).", pObject->xConnection, pObject->packetFilters[i].pid);
					status = DSSX_StopCwp(xConnection, pObject->packetFilters[i].pid);
					if (status != X_OK)
					{
						XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: DSSX_StopCwp() failed!");
						return X_ERROR;
					}
				}
			    i++;
			}
#elif defined(DVB_PLATFORM)
			while((pObject->packetFilters[i].pid != INVALID_PID) && (i < MAX_FILTERS))
			{
				if( pObject->packetFilters[i].event_descriptor & ENABLE_ECM_ARRIVED_FLAG)
				{
					XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: Calling to HDX_StopEcm (xConn=%d PID=%d).", pObject->xConnection, pObject->packetFilters[i].pid);
					status = HDX_StopEcm(xConnection, pObject->packetFilters[i].pid);
					if (status != X_OK)
					{
						XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: HDX_StopEcm() failed!");
						return X_ERROR;
					}
				}
			    i++;
			}
#endif
	}

	/* Remove the PID filters for this recording of the PID related events.*/
	i = 0;
	while((pObject->packetFilters[i].pid != INVALID_PID) && (i < MAX_FILTERS))
	{
		/* First we removed the non-packet payload mask */
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: Remove Event masks...");
		if (GetPidRelatedEvents (&(pObject->packetFilters[i]), &tmpRaspEvent) == X_OK)
		{
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: Calling RaspRemovePidFilter (xCon=%d,Filter=%d,pid=0x%04X,events=%08X).",
			 										pObject->xConnection, i, pObject->packetFilters[i].pid, tmpRaspEvent.event_descriptor);

            
#ifdef USE_MDI_XTV6
			if(RaspRemovePidFilter(rasp_high_con,
							       pObject->packetFilters[i].pid,
								   tmpRaspEvent.event_descriptor,
								   rasp_event_type) != X_OK)

#else
			if(RaspRemovePidFilter(pObject->xConnection,
							       pObject->packetFilters[i].pid,
								   tmpRaspEvent.event_descriptor) != X_OK)
#endif

			
			{
				/* We don't return with error because we want to try remove the other filters, We just print message of error*/
                XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: RaspRemovePidFilter() failed!!!");
			}
		}
		else
		{
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: No Event masks to remove (xCon=%d,Filter=%d,Pid=0x%04X,events=%08X).",
                          pObject->xConnection, i, pObject->packetFilters[i].pid, pObject->packetFilters[i].event_descriptor);
		}

		/* Now we removed the payload events.  NOTE: PCR is used for the payload mask */
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: Remove Payload masks...");
		if(tmpRaspEvent.PCR)
		{
			tmpRaspEvent.PCR |= EVENT_MASK_PAYLOAD;
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: Calling RaspRemovePidFilter (xCon=%d,Filter=%d,Pid=0x%04X,events=%08X)...",
											 		pObject->xConnection, i, pObject->packetFilters[i].pid, tmpRaspEvent.PCR);

#ifdef USE_MDI_XTV6
			if(RaspRemovePidFilter(rasp_high_con,
								   pObject->packetFilters[i].pid,
								   tmpRaspEvent.PCR/*!!!*/,
								   rasp_event_type) != X_OK)
#else
			if(RaspRemovePidFilter(pObject->xConnection,
								   pObject->packetFilters[i].pid,
								   tmpRaspEvent.PCR/*!!!*/) != X_OK)
#endif
            
			{
				/* We don't return with error because we want to try remove the other filters, We just print message of error*/
                XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: RaspRemovePidFilter() failed!!!");
			}
		}
		else
		{
            XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: No Payload masks to remove (xCon=%d,Filter=%d,Pid=0x%04X,events=%08X)...",
				 		  pObject->xConnection, i, pObject->packetFilters[i].pid, pObject->packetFilters[i].event_descriptor);
        }

		i++;
	}

	/* Stop the RASP */
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestStop: Calling RaspStop(xCon=%d)...", pObject->xConnection);
	if(RaspStop(pObject->xConnection) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: RaspStop() failed!!!");
		return X_ERROR;
	}

	/* Flush all the buffered events we have. */
	if(FlushEvents(pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: FlushEvents() failed!!!");
		return X_ERROR;
	}

	/* Flush all the buffered payloads we have. */
	if(FlushPayloads(pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: FlushPayloads() failed!!!");
		return X_ERROR;
	}

	/* Flush all the buffered ECM payloads we have.*/ 
	if(FlushECMPayloads(pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: FlushECMPayloads() failed!!!");
		return X_ERROR;
	}

	/* Close our support files. */
	if(CloseSupportFiles(pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: CloseSupportFiles() failed!");
		return X_ERROR;
	}

	/* free the pObject for this xConnection */
	if(FreeRaspRecordObject(pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: FreeRaspRecordDescriptor() failed!");
		return X_ERROR;
	}

#ifdef USE_MDI_XTV6
		/* 
		   In case of using unified RASP high (XTV6) we should close the the RASP High descriptor
		   with the same context that we opened the RASP descriptor (RaspOpenDesc) when starting the RASP test.
		   Since we determine the RASP descriptor as the xcon number we can use the xcon
        */
		RaspCloseDesc(rasp_high_con);
#endif

	return X_OK;
}


XSTATUS RaspParserStop(XUCHAR *data);


/*===========================================================================*/
/* for platforms that works with rasp high that notify for last event */
#ifdef XH_RHI_INCLUDE_LAST_EVENT_NOTIFY
static void     raspEventNotify	        (   XCONNECTION			xConnection,
							                const RASP_EVENT	*pRaspEvent,
							                const XUCHAR	    *pPacketPayload,
											unsigned int		payloadLength,
											XBOOL               isLastEvent)
#else
static void 	raspEventNotify	 		(	XCONNECTION			xConnection,
											const RASP_EVENT	*pRaspEvent,
											const XUCHAR		*pPacketPayload,
											unsigned int		payloadLength	)
#endif
{
	XBOOL				isLastInBuff = XFALSE;
	RASP_RECORD_OBJECT	*pObject;
	RASP_EVENT			*pCommonRaspEvent;


	/***************************************************************/
	/* add by Obental 6/9/05                                       */
	/* define XH_RHI_COMMON_RASP_EVENT                             */
	/* convert Common Rasp Event structure to Rasp Event structure */
	/*                                                             */
	/* Add this define to *.inc file to support CommonRaspEvent    */
	/***************************************************************/
#ifdef XH_RHI_COMMON_RASP_EVENT	
	RASP_EVENT	RaspEvent;
	XI64		xi64_packet_number;
	XULONG		low32_packet_number;	/* contain the low  32 bit of the packet# */
	XLONG		high32_packet_number;	/* contain the high 32 bit of the packet# */

	
	/* extract the 32 low bits from packet# */
	xi64_packet_number = ((COMMON_RASP_EVENT*)pRaspEvent)->packet_number;
	XI64GetLong(&xi64_packet_number,&high32_packet_number, &low32_packet_number);

	/* copy the event */
	RaspEvent.event_descriptor	= ((COMMON_RASP_EVENT*)pRaspEvent)->event_descriptor;
	RaspEvent.pid				= ((COMMON_RASP_EVENT*)pRaspEvent)->pid;
	RaspEvent.reserved			= ((COMMON_RASP_EVENT*)pRaspEvent)->reserved;
	RaspEvent.packet_number		= low32_packet_number;
	RaspEvent.timer				= ((COMMON_RASP_EVENT*)pRaspEvent)->timer;
	RaspEvent.PCR				= ((COMMON_RASP_EVENT*)pRaspEvent)->PCR;


	// finally set the main Rasp Event Pointer with new structure
	pCommonRaspEvent = &RaspEvent;
#else
	// finally set the main Rasp Event Pointer with orginal structure
	pCommonRaspEvent = (RASP_EVENT *)pRaspEvent;
#endif


	
	/* Check input paramenter */
	if (pCommonRaspEvent == NULL)
	{
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspEventNotify: RaspEvent -> null pointer assignment");
		return;
	}

	
	/* First we get the rasp record pObject coresponding to the xConnection */
	if(GetRaspRecordObject(xConnection, &pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspEventNotify: GetRaspRecordObject() failed!", xConnection);
		return;
	}

	/* If this is after we received our last test packet we don't care about other events */
	if(pObject->isLastPacketArrived)
		return;

	/* Copy the new event to the events buffer */
	if(ProcessEvent(pObject, pCommonRaspEvent, &isLastInBuff) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspEventNotify: ProcessEvent() failed!!!");
		return;
	}

	/* if event buffer is full, we flush it */
	if(isLastInBuff)
	{
		if(FlushEvents(pObject) != X_OK)
		{
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspEventNotify: FlushEvents() failed!!!");
			return;
		}
	}

	/* Copy the new payload event to the events buffer if it is required */
	isLastInBuff = XFALSE;
	if(ProcessPayload(pObject, pCommonRaspEvent, pPacketPayload, payloadLength,  &isLastInBuff) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspEventNotify: ProcessPayload() failed!!!");
		return;
	}

	/* if payload buffer is full, we flush it */
	if(isLastInBuff)
	{
		if(FlushPayloads(pObject) != X_OK)
		{
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspEventNotify: FlushPayloads() failed!!!");
			return;
		}
	}

    /* Check for an end condition (raspLastPacket && PCR) event. */
	if(pObject->isStopAtLastPacket)
	{
        if((pCommonRaspEvent->pid == pObject->raspLastPacket) && (pCommonRaspEvent->event_descriptor & PCR_FLAG))
		{
			unsigned char stopData[8];
			pObject->isLastPacketArrived = XTRUE;
		    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "raspEventNotify: Last test packet received. xConnection[%d]",xConnection);
			ltoc(pObject->tunerNumber,	&stopData[ 0]);
			ltoc(pObject->xConnection,	&stopData[ 4]);
		    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "raspEventNotify: Calling RaspParserStop(xConn=%d).",xConnection);
			if(RaspParserStop(stopData) != X_OK)
			{
		        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspEventNotify: RaspTestStop() failed!!!");
				return;
			}
		}
	}

	/* Decrease Global Queue Counter */
}

/*===========================================================================*/
void raspOtherNotify	(XCONNECTION xConnection, RHI_NOTIFY_ID	notifyId, const char *message)
{
	unsigned char 				stopData[8];
	RASP_RECORD_OBJECT	*pObject;

	switch (notifyId)
	{
#ifdef USE_MDI_XTV6
	case RHI_INIT_SUCCEED: 
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RASP High INIT state : RHI_INIT_SUCCEED. xCon = %d", xConnection);
		break;

	case RHI_STARTED_ID: 
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RASP High STARTED state : RHI_STARTED_ID. xCon = %d", xConnection);
		break;

	case RHI_INIT_FAILED: 
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RASP High INIT Failed state : RHI_INIT_FAILED. xCon = %d", xConnection);
		break;

	case RHI_CANNOT_STOP: 
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RASP High CANNOT STOP state : RHI_CANNOT_STOP. xCon = %d", xConnection);
		break;
#endif

	case RHI_STOPPED_ID:
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "raspOtherNotify(xConn=%d,notifyId=RHI_STOPPED_ID).", xConnection);
		break;
	case RHI_WHAT_MSG:
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RH, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", (char*)message);
		break;
	case RHI_ERROR_MSG:
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RH, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "%s", (char*)message);
		break;
	case RHI_DEBUG_MSG:
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RH, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", (char*)message);
		break;
	case RHI_ABORT_CONNECTION:
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspOtherNotify(xConn=%d,notifyId=RHI_ABORT_CONNECTION).", xConnection);
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RH, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "%s", (char*)message);
		/* First we get the rasp record pObject coresponding to the xConnection */
		if(GetRaspRecordObject(xConnection, &pObject) != X_OK)
		{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspOtherNotify: GetRaspRecordObject() failed!", xConnection);
			return;
		}
		/* And stop the test */
		ltoc(pObject->tunerNumber,	&stopData[ 0]);
		ltoc(pObject->xConnection,	&stopData[ 4]);
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "raspOtherNotify: Calling RaspParserStop(xConn=%d).",xConnection);
		if(RaspParserStop(stopData) != X_OK)
		{
            XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspOtherNotify: RaspTestStop() failed!!!");
			return;
		}

		break;
	default:
        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "raspOtherNotify(xConn=%d,notifyId=META_FAIL_INVALID_RASP_NOTIFY).", xConnection);
		break;
	}
}


/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
static XSTATUS ProcessEvent(RASP_RECORD_OBJECT *pObject, const RASP_EVENT *RaspEvent, XBOOL *isLastInBuff)
/*!<
  \Description: Bufferes a RASP event for the relevant xConnection
  \Parameters:
		pObject		: pObject where the event came on.
		RaspEvent	: the event.
		isLastInBuff: if the buffer is full.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	if(ValidateEvent(pObject, RaspEvent) != X_OK)
	{
		/* We just print the error without stopping anything */
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ProcessEvent: ValidateEvent() failed!!!");
	}

	pObject->totalEventCounter++;

	/* Print the event */
	if(pObject->isDebugPrint)
	{
		/* if this is only a tick, and user chose not to write them we return */
		if((RaspEvent->event_descriptor == INTERNAL_RASP_TICK) && (!pObject->isTicksPrint))
			return X_OK;

		XDEBUG_FLD_LOG_9_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ProcessEvent: XConn[%d] Event #%05d [%08x %04x %04x %08x %08x %08x] %s",
						   	pObject->xConnection,
							pObject->totalEventCounter,
							RaspEvent->event_descriptor,
							RaspEvent->pid,
							RaspEvent->reserved,
							RaspEvent->packet_number,
							RaspEvent->timer,
							RaspEvent->PCR,
							(RaspEvent->event_descriptor == 0x02000000)? " ":"<<<???");
	}

	/* We don't need to write ticks to the file */
	if(RaspEvent->event_descriptor == INTERNAL_RASP_TICK)
		return X_OK;

	/* now we buffer the event in the object */
	memcpy((void*)&pObject->eventsBuff[pObject->eCounter], (void*)RaspEvent, sizeof(RASP_EVENT));
	pObject->eCounter++;

	/* This is to check if the event buffer is full and return the result */
	*isLastInBuff = (pObject->eCounter == MAX_BUFFERED_EVENTS)? XTRUE: XFALSE;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS 	ProcessPayload		(RASP_RECORD_OBJECT *pObject, const RASP_EVENT *pRaspEvent,
									 const XUCHAR *pPacketPayload, XULONG payloadLength,
									 XBOOL *pIsLastInBuff) /*!<
  \Description: Bufferes the payload of  a RASP event for the relevant xConnection.
                The payload is buffered even ticks and first recorded event
				were not requested to be buffered but the payload yes.
  \Parameters:
		pObject				: pObject where the event came on.
		RaspPayloadEvent	: the event and the payload.
		isLastInBuff		: if the buffer is full.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XULONG	payloadLen = payloadLength;
	
	/* Check if we have a payload */
	if ((payloadLen == 0) || (pPacketPayload == NULL))
		return X_OK;

#if defined(DSS_PLATFORM)
		payloadLen = (XULONG) DSS_MAX_PAYLOAD_SIZE;
#endif

	if(ValidatePayload(pObject, pRaspEvent, pPacketPayload, &payloadLen) != X_OK)
	{
		/* We just print the error without stopping anything */
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ProcessPayload: ValidatePayload() failed!!!");
	}

	/* Print the firts 6 bytes of the payload */
	if(pObject->isDebugPrint)
	{
		XDEBUG_FLD_LOG_10_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ProcessPayload: XConn[%d] len[%d] Payload[%02X%02X %02X %02X%02X%02X%02X%02X%02X%02X...]",
							pObject->xConnection, payloadLen, pPacketPayload[0],	pPacketPayload[1],
							pPacketPayload[2], pPacketPayload[3], pPacketPayload[4],pPacketPayload[5],
							pPacketPayload[6], pPacketPayload[7]);
	}

	/* now we buffer the payload event in the object */
	pObject->payloadBuff[pObject->pCounter].packetCounter = pRaspEvent->packet_number;
	pObject->payloadBuff[pObject->pCounter].payloadLen	= payloadLen;
	memcpy((void*)&pObject->payloadBuff[pObject->pCounter].payload, (void*)pPacketPayload, payloadLen);
	pObject->pCounter++;

	/* This is to check if the event buffer is full and return the result */
	*pIsLastInBuff = (pObject->pCounter == MAX_BUFFERED_PAYLOADS)? XTRUE: XFALSE;

	return X_OK;
}


/*---------------------------------------------------------------------------*/
static XSTATUS ValidateEvent(RASP_RECORD_OBJECT *pObject, const RASP_EVENT *RaspEvent)
/*!<
  \Description: Validates a RaspEvent.
  \Parameters:
		*pObject	: the rasp recor object.  	_in_
		*RaspEvent	: the event.				_in_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XSTATUS	status = X_OK;
	XULONG	sinceLast;

	/* Check if packet eCounter is incrementing */
	sinceLast = RaspEvent->packet_number - pObject->lastPacketNum;
	if ((sinceLast <= 0) && (pObject->lastPacketNum))
	{
        XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ValidateEvent(xConn=%d): Packet number[0x%08x] <= Prev[0x%08x]! event[0x%08x].",
					  pObject->xConnection, RaspEvent->packet_number, pObject->lastPacketNum, RaspEvent->event_descriptor);
		status = X_ERROR;
	}
	pObject->lastPacketNum = RaspEvent->packet_number;

	/* Check if timer is incrementing */
	sinceLast = RaspEvent->timer - pObject->lastTimer;
	if (sinceLast < 0)
	{
        XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ValidateEvent(xConn=%d): Timer[0x%08x] < Prev[0x%08x]! event[0x%08x].",
					  pObject->xConnection, RaspEvent->timer, pObject->lastTimer, RaspEvent->event_descriptor);
		status = X_ERROR;
	}

	/* Check if interval between timers is valid */
	if ((sinceLast > MaxTimerInterval) && (pObject->lastTimer))
	{
        XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ValidateEvent(xConn=%d): Timer[0x%08x] - Prev[0x%08x] = [%d]! event[0x%08x].",
					  pObject->xConnection, RaspEvent->timer, pObject->lastTimer, sinceLast, RaspEvent->event_descriptor);
		status = X_ERROR;
	}
	pObject->lastTimer = RaspEvent->timer;

	return(status);
}

/*---------------------------------------------------------------------------*/
static XSTATUS 	ValidatePayload		(RASP_RECORD_OBJECT *pObject, const RASP_EVENT *RaspEvent,
									 const XUCHAR *pPacketPayload, XULONG *payloadLen) /*!<
  \Description: Validates a PayloadEvent.
  \Parameters:
		*pObject		: the rasp record object.  	_in_
		*RaspEvent	    : the payloadevent.			_in_
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XSTATUS	 status = X_OK;
	XUSHORT  pid;

	/* Check the payload length doesn't exceed */
    if(*payloadLen > BUFFERED_PAYLOAD_SIZE /*pObject->raspMaxPayloadSize*/)
	{
		/* We just print the error and adjust the length without stopping anything */
        XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ValidatePayload: payloadLen[%d] > raspMaxPayloadSize[%d]",
                                                        *payloadLen, pObject->raspMaxPayloadSize );
        *payloadLen = pObject->raspMaxPayloadSize;
	}

	if(pObject->raspMaxPayloadSize == DSS_MAX_PAYLOAD_SIZE)
	{
		pid = (XUSHORT)ctol((char*)&pPacketPayload[0], 2);
		pid &= DSS_PID_MASK;
	}
	else if(pObject->raspMaxPayloadSize == DVB_MAX_PAYLOAD_SIZE)
	{
		pid = (XUSHORT)ctol((char*)&pPacketPayload[1], 2);
		pid &= DVB_PID_MASK;
	}
	if(pid != RaspEvent->pid)
	{
		/* We just print the error that pid doesn't match */
	    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ValidatePayload: pid doesn't match pid[0x%04X], expected[0x%04X] !!!",
                                                       pid, RaspEvent->pid );
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
static XSTATUS FlushEvents(RASP_RECORD_OBJECT *pObject)
/*!<
  \Description: Flushes the event buffer for the relevant xConnection events.
  \Parameters:
		pObject	: What buffer to flush.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	long	bytesWritten;
	XULONG	numEvents;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "FlushEvents(xConn=%d).", pObject->xConnection);

	/* Write to the ELUFILE */
	numEvents = pObject->eCounter;
	if(numEvents > 0)
	{
		bytesWritten = XTVFS_Write(pObject->eluFileHandle, (char*)(pObject->eventsBuff), (int)(numEvents*sizeof(RASP_EVENT)), 0);
		if(bytesWritten <= -1)
		{
            XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "FlushEvents: XTVFS_Write() failed when flushing to ELU!!! bytesWritten[%d] fileHandle[%d]",
																		bytesWritten, pObject->eluFileHandle);
		}
	}

	/* Now zero the buffer counter */
	pObject->eCounter = 0;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS FlushPayloads(RASP_RECORD_OBJECT *pObject)
/*!<
  \Description: Flushes the payload buffer for the relevant xConnection payloads
  \Parameters:
		pObject	: What buffer to flush.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	long	bytesWritten;
	XULONG	numPayloadEvents;
	XULONG	sizeToWrite;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "FlushPayloads(xConn=%d).", pObject->xConnection);

	/* Write to the PLUFILE */
	numPayloadEvents = pObject->pCounter;
	sizeToWrite = numPayloadEvents * sizeof(PAYLOAD_EVENT);
	if(numPayloadEvents > 0)
	{
		bytesWritten = XTVFS_Write(	pObject->pluFileHandle,	(char*)&pObject->payloadBuff[0], sizeToWrite, 0);
		if(bytesWritten <= -1)
		{
            XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "FlushPayloads: XTVFS_Write() failed when flushing to PLU!!! bytesWritten[%d] fileHandle[%d]",
																		bytesWritten, pObject->eluFileHandle);
		}
	}

	/* Now zero the buffer counter and the payload buffer counter. */
	pObject->pCounter = 0;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS OpenSupportFiles(RASP_RECORD_OBJECT *pObject)
/*!<
  \Description: Opens and assigns handles for the objects support files.
  \Parameters:
		pObject	:  the rasp record object.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS				fsStatus;
	char					fileName[50];
	XI64					null64;
	XLONG					mode;

    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "OpenSupportFiles(xConn=%d,tuner=%d).", pObject->xConnection, pObject->tunerNumber);

	/* First we open the ELUFILE */
#ifdef WIN32
	sprintf(fileName,"A:\\elufile");
#else
	/*sprintf(fileName,"A:\\f2p%u\\elufile%u", pObject->tunerNumber, pObject->tunerNumber);*/
	sprintf(fileName,"%s\\elufile%u", pObject->targetResultsDir, pObject->tunerNumber);
	/* remove later:*/
	/*XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Alex: EluFile:XFS_Open(%s)", fileName);*/
#endif
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS+XFS_MODE_TRUNCATE;
	XI64SetLong(&null64, 0, 0);
	
	// Alex: Update to support Rasp automation, Rasp automation opens elu,plu,log, ecm files from outside, and supplies their handles in
	// the object. so in order to support regular rasp flow, we check if the fiel handle is invalid - then no one created this file, and if its something else.
	// then i already created this file.
	if(INVALID_FILE_HANDLE == pObject->eluFileHandle){
	fsStatus = XFS_Open(fileName, mode, &null64, &pObject->eluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "OpenSupportFiles: EluFile:XFS_Open(%s) failed!!!", fileName);
		return X_ERROR;
	}
	}
	/* Second we open the PLUFILE */
#ifdef WIN32
	sprintf(fileName,"A:\\plufile");
#else
	/*sprintf(fileName,"A:\\f2p%u\\plufile%u", pObject->tunerNumber, pObject->tunerNumber);*/
	sprintf(fileName,"%s\\plufile%u", pObject->targetResultsDir, pObject->tunerNumber);
	/* remove later:*/
	/*XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Alex: EluFile:XFS_Open(%s)", fileName);*/
#endif
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS+XFS_MODE_TRUNCATE;
	XI64SetLong(&null64, 0, 0);
	// Alex: Update to support Rasp automation ...
	if(INVALID_FILE_HANDLE == pObject->pluFileHandle){
	fsStatus = XFS_Open(fileName, mode, &null64, &pObject->pluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "OpenSupportFiles: PluFile:XFS_Open(%s) failed!!!", fileName);
		return X_ERROR;
	}
	}

	/* Third we open the CLUFILE*/ 
#ifdef WIN32
	sprintf(fileName,"A:\\clufile");
#else
	/*sprintf(fileName,"A:\\f2p%u\\clufile%u", pObject->tunerNumber, pObject->tunerNumber);*/
	sprintf(fileName,"%s\\clufile%u", pObject->targetResultsDir, pObject->tunerNumber);
	/* remove later:*/
	/*XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Alex: CluFile:XFS_Open(%s)", fileName);*/
#endif
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS+XFS_MODE_TRUNCATE;
	XI64SetLong(&null64, 0, 0);
	// Alex: Update to support Rasp automation ...
	if(INVALID_FILE_HANDLE == pObject->ECMpluFileHandle){
	fsStatus = XFS_Open(fileName, mode, &null64, &pObject->ECMpluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "OpenSupportFiles: ECMPluFile:XFS_Open(%s) failed!!!", fileName);
		return X_ERROR;
	}
	}
	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS CloseSupportFiles(RASP_RECORD_OBJECT *pObject)
/*!<
  \Description: Closes the support files for the xConnection.
  \Parameters:
		xConnection	: the xConnection to perform for.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	fsStatus;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "CloseSupportFiles(xConn=%d)", pObject->xConnection);

	/* First we close the ELUFILE */
	fsStatus = XTVFS_Close(pObject->eluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "CloseSupportFiles: EluFile:XFS_Close() failed!!!");
		return X_ERROR;
	}
	pObject->eluFileHandle = INVALID_FILE_HANDLE;

	/* Second we close the PLUFILE */
	fsStatus = XTVFS_Close(pObject->pluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "CloseSupportFiles: PluFile:XFS_Close() failed!!!");
		return X_ERROR;
	}
	pObject->pluFileHandle = INVALID_FILE_HANDLE;

	/* Third we close the CLUFILE */
	fsStatus = XTVFS_Close(pObject->ECMpluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "CloseSupportFiles: ECMPluFile:XFS_Close() failed!!!");
		return X_ERROR;
	}
	pObject->ECMpluFileHandle = INVALID_FILE_HANDLE;
    
	return X_OK;
}


/*---------------------------------------------------------------------------*/
static XSTATUS AddRaspRecordObject(RASP_RECORD_OBJECT **ppObject)
/*!<
  \Description: Adds a rasp record object to the object table
  \Parameters:
		*pObject 	: the object to add.
  \Returns:
		X_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	RASP_RECORD_OBJECT	*pObject;

    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "AddRaspRecordDescriptor(xConn=%d, tuner=%d).", (*ppObject)->xConnection, (*ppObject)->tunerNumber);

	/* First we search for the entry by xConnection and if found reset it */
	for (pObject = &ObjectTable[0]; pObject < &ObjectTable[MAX_RASP_RECORDINGS]; pObject++)
	{
		if (pObject->xConnection == (*ppObject)->xConnection)
		{
            XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "AddRaspRecordDescriptor(): xConnection %d Already in use!", (*ppObject)->xConnection);
			return X_ERROR;
		}

		if (pObject->tunerNumber == (*ppObject)->tunerNumber)
		{
            XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "AddRaspRecordDescriptor(): tunerNumber %d Already in use!", (*ppObject)->tunerNumber);
			return X_ERROR;
		}

		if (pObject->xConnection == INVALID_XCONNECTION)
		{
			pObject->xConnection 					= (*ppObject)->xConnection;
			pObject->tunerNumber					= (*ppObject)->tunerNumber;
			pObject->demux							= (*ppObject)->demux;
			pObject->eluFileHandle					= (*ppObject)->eluFileHandle;
			pObject->pluFileHandle					= (*ppObject)->pluFileHandle;
			pObject->ECMpluFileHandle				= (*ppObject)->ECMpluFileHandle;
			pObject->logFileHandle 					= (*ppObject)->logFileHandle;
		    pObject->CorruptOffset					= (*ppObject)->CorruptOffset;
		    pObject->CorruptDataByte 			    = (*ppObject)->CorruptDataByte;
			memcpy((void*)pObject->packetFilters,	(void*)(*ppObject)->packetFilters,	sizeof(RASP_EVENT)*MAX_FILTERS);
			pObject->lastPcr						= (*ppObject)->lastPcr;
			memcpy((void*)pObject->eventsBuff, 		(void*)(*ppObject)->eventsBuff,		sizeof(RASP_EVENT)*MAX_BUFFERED_EVENTS);
			pObject->eCounter						= (*ppObject)->eCounter;
			memcpy((void*)pObject->payloadBuff,		(void*)(*ppObject)->payloadBuff,	sizeof(PAYLOAD_EVENT)*MAX_BUFFERED_PAYLOADS);
			pObject->pCounter						= (*ppObject)->pCounter;
			memcpy((void*)pObject->ECMpayloadBuff,	(void*)(*ppObject)->ECMpayloadBuff,	sizeof(PAYLOAD_EVENT)*MAX_BUFFERED_PAYLOADS);
			pObject->ECMpCounter					= (*ppObject)->ECMpCounter;
			pObject->totalEventCounter 				= (*ppObject)->totalEventCounter;
			pObject->isStopAtLastPacket				= (*ppObject)->isStopAtLastPacket;
			pObject->isDebugPrint					= (*ppObject)->isDebugPrint;
			pObject->isTicksPrint					= (*ppObject)->isTicksPrint;
			pObject->lastPacketNum 					= (*ppObject)->lastPacketNum;
			pObject->lastTimer 						= (*ppObject)->lastTimer;
			pObject->isLastPacketArrived			= (*ppObject)->isLastPacketArrived;
			pObject->raspMaxPayloadSize			    = (*ppObject)->raspMaxPayloadSize;
			pObject->raspLastPacket		        	= (*ppObject)->raspLastPacket;
			pObject->isEcmRequest 	        	    = (*ppObject)->isEcmRequest;
			memcpy((void*)pObject->targetResultsDir,(void*)(*ppObject)->targetResultsDir, MAX_RASP_TARGET_DIR_SIZE);
			*ppObject = pObject;
			pObject   = NULL;
			return X_OK;
		}
	}

	/* xConnection entry was not found */
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "AddRaspRecordDescriptor(xConn=%d): No free entries to allocate!", pObject->xConnection);
	return X_ERROR;
}

/*---------------------------------------------------------------------------*/
static XSTATUS FreeRaspRecordObject(RASP_RECORD_OBJECT	*pObject)
/*!<
  \Description: Removes a rasp record object from the object table
  \Parameters:
		pObject	: rasp record object to remove.
  \Returns:
		X_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	RASP_RECORD_OBJECT	*pTmpObject;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "FreeRaspRecordDescriptor(xConn=%d).", pObject->xConnection);

	/* First we search for the entry by xConnection and if found reset it */
	for (pTmpObject = &ObjectTable[0]; pTmpObject < &ObjectTable[MAX_RASP_RECORDINGS]; pTmpObject++)
	{
		if (pTmpObject->xConnection == pObject->xConnection)
		{
			ResetObjectData(pObject);
			return X_OK;
		}
	}

	/* xConnection entry was not found */
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "FreeRaspRecordDescriptor(xConn=%d): Descriptor not found!", pObject->xConnection);
	return X_ERROR;
}

/*---------------------------------------------------------------------------*/
static XSTATUS GetRaspRecordObject(	XCONNECTION xConnection, RASP_RECORD_OBJECT **ppObject)
/*!<
  \Description: gets an pObject index from the object table by it's xConnection.
  \Parameters:
		xConnection 	: the xConnection requested
		index 			: the index of this xConnection's object.
  \Returns:
		X_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	RASP_RECORD_OBJECT	*pObject;

    /*XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "GetRaspRecordObject(xConn=%d).", xConnection);*/

	/* First we search for the entry by xConnection */
	for (pObject = &ObjectTable[0]; pObject < &ObjectTable[MAX_RASP_RECORDINGS]; pObject++)
	{
		if (pObject->xConnection == xConnection)
		{
			*ppObject = pObject;
			return X_OK;
		}
	}

	/* xConnection entry was not found */
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "GetRaspRecordObject(xConn=%d): Object not found!", xConnection);
	*ppObject = NULL;

	return X_ERROR;
}

/*---------------------------------------------------------------------------*/
static XSTATUS  GetNotPidRelatedEvents (RASP_RECORD_OBJECT *pObject, RASP_EVENT *pFixedRaspEvent)/*!<
  \Description:
		Provides the not PID related events from the list of event
        masks in pObject. In general this may be (ticks and/or first
		recorded event.
  \Parameters:
		pObject	:		rasp record object that contains all the event masks for this
						recording
        FixedRaspEvent:	event mask returned with no SCID related events bits.
  \Returns:
		X_OK if succes to found events not scid related or other if failed
\*---------------------------------------------------------------------------*/
{
	int i = 0;

	/* Init the event descriptor */
	pFixedRaspEvent->event_descriptor = 0;

	/* Check for every PID requested if there are event requests that are not PID related*/
	while((pObject->packetFilters[i].pid != INVALID_PID) && (i < MAX_FILTERS))
	{
		/* Check for FIRST_RECORDED_PACKET */
		if(pObject->packetFilters[i].event_descriptor & FIRST_RECORDED_PACKET)
			pFixedRaspEvent->event_descriptor |= FIRST_RECORDED_PACKET;

		/* Check for INTERNAL_RASP_TICK */
		if(pObject->packetFilters[i].event_descriptor & INTERNAL_RASP_TICK)
			pFixedRaspEvent->event_descriptor |= INTERNAL_RASP_TICK;

		i++;
	}

	/* If there are no non-PID related events return X_ERROR otherwise return X_OK */
	return (pFixedRaspEvent->event_descriptor)? X_OK: X_ERROR;
}

/*---------------------------------------------------------------------------*/
static XSTATUS  GetPidRelatedEvents (const RASP_EVENT *pRaspEvent, RASP_EVENT *pFixedRaspEvent)/*!<
  \Description:
		Removes the not PID related event bits from a event mask.
  \Parameters:
		RaspEvent:		event mask that contains the original requested events bits
		FixedRaspEvent:	event mask without the PID related event bits.
  \Returns:
		X_OK if succes to found SCID related events or other if failed
\*---------------------------------------------------------------------------*/
{
	/* Clean the non-PID related events */
	pFixedRaspEvent->event_descriptor = pRaspEvent->event_descriptor;
	pFixedRaspEvent->event_descriptor &= ~FIRST_RECORDED_PACKET;
	pFixedRaspEvent->event_descriptor &= ~INTERNAL_RASP_TICK;

	/* NOTE: PCR is used for the payload mask */
	pFixedRaspEvent->PCR = pRaspEvent->PCR;
	pFixedRaspEvent->PCR &= ~FIRST_RECORDED_PACKET;
	pFixedRaspEvent->PCR &= ~INTERNAL_RASP_TICK;

	/* If there are no PID related events return X_ERROR otherwise return X_OK */
	return (pFixedRaspEvent->event_descriptor)? X_OK: X_ERROR;
}

/*---------------------------------------------------------------------------*/
static void	ResetObjectData(RASP_RECORD_OBJECT *pObject)
/*!<
  \Description: Reset a rasp record object.
  \Parameters:
		pObject : the object to reset.
  \Returns:
		None.
\*---------------------------------------------------------------------------*/
{
		pObject->xConnection 				= INVALID_XCONNECTION;
		pObject->tunerNumber				= INVALID_XCONNECTION;
		pObject->demux						= INVALID_XCONNECTION;
		pObject->eluFileHandle				= INVALID_FILE_HANDLE;
		pObject->pluFileHandle				= INVALID_FILE_HANDLE;
		pObject->ECMpluFileHandle				= INVALID_FILE_HANDLE;
		pObject->logFileHandle 				= INVALID_FILE_HANDLE;
		memset((void*)pObject->packetFilters, 0, sizeof(RASP_EVENT)*MAX_FILTERS);
		pObject->lastPcr					= 0;
		memset((void*)pObject->eventsBuff	, 0, sizeof(RASP_EVENT)*MAX_BUFFERED_EVENTS);
		pObject->eCounter					= 0;
		memset((void*)pObject->payloadBuff	, 0, sizeof(PAYLOAD_EVENT)*MAX_BUFFERED_PAYLOADS);
		pObject->pCounter					= 0;
		memset((void*)pObject->ECMpayloadBuff , 0, (sizeof(PAYLOAD_EVENT)*MAX_BUFFERED_PAYLOADS));
		pObject->ECMpCounter				= 0;
		pObject->totalEventCounter 			= 0;
		pObject->CorruptOffset	            = 0;
		pObject->CorruptDataByte            = 0;
		pObject->isStopAtLastPacket			= XFALSE;
		pObject->isDebugPrint				= XFALSE;
		pObject->isTicksPrint				= XFALSE;
		pObject->lastPacketNum 				= 0;
		pObject->lastTimer 					= 0;
		pObject->isLastPacketArrived		= XFALSE;
		pObject->raspMaxPayloadSize			= 0;
		pObject->raspLastPacket		        = 0;
		pObject->isEcmRequest	        	= XFALSE;

}

/*---------------------------------------------------------------------------*/   

#if defined(A3_PLATFORM) || defined(DSS_PLATFORM)
/*---------------------DSS_PLATFORM----&------A3_PLATFORM---------------------------*/   
NDS_STATUS DSSX_CwpArrived (NDS_ULONG x_connection,
							NDS_USHORT cwp_scid,
							NDS_BYTE *cwp_buf,
                           NDS_ODDEVEN pack,
                           NDS_BYTE *tag,
                           int tag_length)
{
	NDS_STATUS status;

	/* Keep the new CWP in buffer */
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DSSX_CwpArrived: Calling to RaspTestEcmArrived (Con=%d SCID=%d).", x_connection, cwp_scid);
	status =  RaspTestEcmArrived (x_connection, cwp_scid, cwp_buf, pack, tag, tag_length, DSS_ECM_BODY_OFFSET);
	if(status != X_OK)
	{
	    XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "DSSX_CwpArrived: RaspTestEcmArrived() failed!", x_connection);
		return X_ERROR;
	}

	/* Notify the CA driver that we finished to process the CWP*/
    XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "DSSX_CwpArrived: Calling to DSSX_CwpProcessingFinished (Con=%d SCID=%d).", x_connection, cwp_scid);
	status =  DSSX_CwpProcessingFinished(x_connection, cwp_scid, cwp_buf, pack);
	if(status != X_OK)
	{
	    XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "DSSX_CwpArrived: DSSX_CwpProcessingFinished() failed!", x_connection);
		return X_ERROR;
	}

    return X_OK;
}
#elif defined(DVB_PLATFORM)
/*----------------------------------DVB_PLATFORM-------------------------------------*/   
/* each time the ca driver call to this callback function we fill the ECM payload buffer*/
NDS_STATUS HDX_EcmArrived (NDS_ULONG x_connection,
                           NDS_USHORT ecm_pid,
                           NDS_BYTE *ecm_buf,
							NDS_ODDEVEN pack,
							NDS_BYTE *tag,
							int tag_length)
{
	NDS_STATUS status;

	/* Keep the new ECM in buffer */
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HDX_EcmArrived: Calling to RaspTestEcmArrived (Con=%d PID=%d).", x_connection, ecm_pid);
	status =  RaspTestEcmArrived (x_connection, ecm_pid, ecm_buf, pack, tag, tag_length, DVB_ECM_BODY_OFFSET);
	if(status != X_OK)
	{
	    XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HDX_EcmArrived: RaspTestEcmArrived() failed!", x_connection);
		return X_ERROR;
	}

	/* Notify the CA driver that we finished to process the CWP*/
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "HDX_EcmArrived: Calling to HDX_EcmProcessingFinished (Con=%d PID=%d).", x_connection, ecm_pid);
    status =  HDX_EcmProcessingFinished(x_connection, ecm_pid, ecm_buf, pack);
	if(status != X_OK)
	{
	    XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HDX_EcmArrived: HDX_EcmProcessingFinished() failed!", x_connection);
		return X_ERROR;
	}

    return X_OK;
}
#endif

/*---------------------------------------------------------------------------*/   

static NDS_STATUS RaspTestEcmArrived (NDS_ULONG x_connection,
                           NDS_USHORT ecm_pid,
                           NDS_BYTE *ecm_buf,
                           NDS_ODDEVEN pack,
                           NDS_BYTE *tag,
                                            int                 tag_length,
											XUCHAR				payloadOffset   )
{
	RASP_RECORD_OBJECT	*pObject;

	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTestEcmArrived:(Con=%d PID=%d).", x_connection, ecm_pid);

	/* Check if we have a payload */
	if(ecm_buf == NULL)
	{
		return X_OK;
	}

	/* First we get the rasp record pObject coresponding to the xConnection*/
	if(GetRaspRecordObject(x_connection, &pObject) != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestEcmArrived: GetRaspRecordObject() failed!", x_connection);
		return X_ERROR;
	}


	/* now we buffer the ECM payload event in the object */
	memcpy((void*)&pObject->ECMpayloadBuff[pObject->ECMpCounter].packetCounter, (void*)&tag[4], sizeof(XULONG));
	pObject->ECMpayloadBuff[pObject->ECMpCounter].payloadLen	= RASP_TS_PACKET_SIZE - payloadOffset;
	memcpy((void*)&pObject->ECMpayloadBuff[pObject->ECMpCounter].payload, (void*)ecm_buf, RASP_TS_PACKET_SIZE - payloadOffset);
	pObject->ECMpCounter++;


	/* if the ecm buffer is full we flush it to disk
       Please note that this is call to the HDD that made from the contex 
	   of the CA driver. but considering that this call should not happen 
	   since the buffer len is 100 and equal to 800 seconds of recording
	   we implement it this way instead of creating new task*/
	if(pObject->ECMpCounter == MAX_BUFFERED_PAYLOADS)
	{
		FlushECMPayloads(pObject);
	}

	return X_OK;
   
}
/*---------------------------------------------------------------------------*/   
static XSTATUS FlushECMPayloads(RASP_RECORD_OBJECT *pObject)
/*!<
  \Description: Flushes the ECM payload buffer for the relevant xConnection payloads
  \Parameters:
		pObject	: What buffer to flush.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	long	bytesWritten;
	XULONG	numPayloadEvents;
	XULONG	sizeToWrite;

    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "FlushECMPayloads(xConn=%d).", pObject->xConnection);

	// Write to the PLUFILE 
	numPayloadEvents = pObject->ECMpCounter;
	sizeToWrite = numPayloadEvents * sizeof(PAYLOAD_EVENT);
	if(numPayloadEvents > 0)
	{
		bytesWritten = XTVFS_Write(	pObject->ECMpluFileHandle,	(char *)&pObject->ECMpayloadBuff[0], sizeToWrite, 0);
		if(bytesWritten <= -1)
		{
            XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "FlushECMPayloads: XTVFS_Write() failed when flushing to CLU!!! bytesWritten[%d] fileHandle[%d]",
																		bytesWritten, pObject->ECMpluFileHandle);
		}
	}

	// Now zero the buffer counter and the payload buffer counter. 
	pObject->ECMpCounter = 0;

	return X_OK;
}



/* Utilily functions to monitor RASP HIGH Tast - Queue size */

/* Increase Q Counter */
void        RaspHigh_QCounter_inc()
{
	g_QCounter++;
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTest: RaspHighQCounter(%u)",g_QCounter);
	return;
}

/* Decrease Q Counter */
void        RaspHigh_QCounter_dec()				
{
	g_QCounter--;
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTest: RaspHighQCounter(%u)",g_QCounter);
	return;
}

/* Get Q Counter */
int RaspHigh_QCounter_get()				
{
	return g_QCounter;
}

/* Set Q Counter */
void        RaspHigh_QCounter_set(int counter)   
{
	g_QCounter = counter;
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspTest: RaspHighQCounter(%u)",g_QCounter);
	return;
}



