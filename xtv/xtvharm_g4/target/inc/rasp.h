/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
	Shared definitions for all the RASP test files

 	Created by Shlomi Rosenberg Oct 2003
    Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/
#ifndef _RASP_H_
#define _RASP_H_

#include "xtvfsapi.h"
#include "xtvlite.h"
#include "raspldi.h"
#include "harmonizer.h"


#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Max values
*/
#define MAX_RASP_RECORDINGS			4
#define MAX_FILTERS					32
#define	MAX_BUFFERED_EVENTS			100
#define	MAX_BUFFERED_PAYLOADS		20
#define RASP_HIGH_STACK_SIZE		8000
#define RASP_HIGH_BUFFERED_EVENTS   400

#define DVB_MAX_PAYLOAD_SIZE        188
#define DVB_ECM_BODY_OFFSET         8
#define DVB_PID_MASK                0x1FFF

#define DSS_MAX_PAYLOAD_SIZE        130
#define DSS_ECM_BODY_OFFSET         10
#define DSS_PID_MASK                0x0FFF

#define MAX_RASP_TARGET_DIR_SIZE	(12) /* rasp output dir length*/

#define BUFFERED_PAYLOAD_SIZE	200 /* This value is for alignment issues */

#if defined(A3_PLATFORM) || defined(DVB_PLATFORM)
#define RASP_TS_PACKET_SIZE DVB_MAX_PAYLOAD_SIZE
#elif defined(DSS_PLATFORM)
#define RASP_TS_PACKET_SIZE DSS_MAX_PAYLOAD_SIZE
#else
#error RASP_TS_PACKET_SIZE not defined!!!
#endif

typedef struct _payload_event
{
	XULONG  packetCounter;
	XULONG	payloadLen;
	XUCHAR	payload[BUFFERED_PAYLOAD_SIZE];
}PAYLOAD_EVENT;

/* Main rasp record object definition
*/
typedef struct _rasp_record_object
{
	XCONNECTION		  xConnection;						/* xConnection of the recording */
	XULONG			  tunerNumber;						/* tuner number of the recording */
	XULONG			  demux;							/* demux device for the recording */
	xtvfsFile		  eluFileHandle;					/* XTVFS file handle for the elu file */
	xtvfsFile		  pluFileHandle;					/* XTVFS file handle for the plu file */
	xtvfsFile		  ECMpluFileHandle;							/* XTVFS file handle for the clu file */
	xtvfsFile		  logFileHandle;					/* XTVFS file handle for the log file */
	RASP_EVENT        packetFilters[MAX_FILTERS];		/* filters requested for this recording */
	XULONG			  lastPcr;							/* last PCR value for validation */
	RASP_EVENT        eventsBuff[MAX_BUFFERED_EVENTS];	/* buffer for this recording's events */
	XULONG			  eCounter;							/* counter for the events in the buffer */
	PAYLOAD_EVENT     payloadBuff[MAX_BUFFERED_PAYLOADS];/* buffer for this recording's payload events */
	XULONG			  pCounter;							/* counter for the payloads in the buffer */
	PAYLOAD_EVENT     ECMpayloadBuff[MAX_BUFFERED_PAYLOADS];	/* buffer for this recording's ECM payload events */
	XULONG			  ECMpCounter;								/* counter for the ECM payloads in the buffer */
	XULONG			  totalEventCounter;				/* total events for this recording */
	XBOOL			  isStopAtLastPacket;				/* do we want to print events debug to log */
	XBOOL			  isDebugPrint;						/* do we want to print events debug */
	XBOOL			  isTicksPrint;						/* do we want to print tick events debug */
	XULONG			  lastPacketNum;					/* last packet counter for event validation */
	XULONG			  lastTimer;						/* last event timer for event validation */
	XBOOL			  isLastPacketArrived;				/* Indicates this Rasp/Record session hit last packet */
    XULONG            raspMaxPayloadSize;               /* Packet payload size of the stream */
    XULONG            raspLastPacket;					/* Last packet pid value for the stream */
	XUCHAR            CorruptOffset;							/* If we corrupt packet we corrupt it from this offset*/
	XUCHAR            CorruptDataByte;						    /* If we corrupt packet we corrupt it with this byte*/
	XBOOL			  isEcmRequest;								/* This flag tell us if we need to ask from the ca driver to stop sending ECMs without passing over the filterPIDs array */
	char			  targetResultsDir[MAX_RASP_TARGET_DIR_SIZE]; /* name of the directory where to store rasp files, null terminated*/	
} RASP_RECORD_OBJECT;

/* RaspParserStop task parameters
*/
#define RASP_STOP_TASK_PRIORITY			XTVHARMONIZER_PRIORITY_3
#define RASP_STOP_TASK_STACK_SIZE		HARM_TASK_STACK_SIZE
#define RASP_STOP_TASK_QUEUE_SIZE		HARM_TASK_QUEUE_SIZE
#define RASP_STOP_TASK_QUEUE_ITEM_SIZE	8 /* xConnection+tunerNumber */

/* Rasp parser message types
*/
#define RASP_RECORD_INIT_MESSAGE	150
#define RASP_RECORD_START_MESSAGE	165
#define RASP_RECORD_STOP_MESSAGE	175
#define RASP_RECORD_GET_CAPS		1000

#define RASP_RECORD_AUTO			2000 /* Message for Rasp Automation Parser*/

/* Exteded info values
*/
#define EXT_INF_STOP_AT_LAST	0x1
#define EXT_INF_TICKS_DEBUG		0x2
#define EXT_INF_EVENTS_DEBUG	0x4

/* Invalid definitions
*/
#define INVALID_PID		 		0xFFFF
#define INVALID_FILE_HANDLE		0xFFFF
#define INVALID_XCONNECTION		0xFFFF

/* Last packet
*/
#define DSS_LAST_PACKET_ID      0xeee
#define DVB_LAST_PACKET_ID      0x1ffd

/*  Artificial mask for distinguish whether we want to corrupt the packet or not*/
#define ENABLE_ECM_CORRUPTION_FLAG   0x40000000
/*  Artificial mask for distinguish whether we want to get ECM payloads from CA driver*/
#define ENABLE_ECM_ARRIVED_FLAG      0x20000000

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* these functions are exported for rasp automation*/
XSTATUS RaspAutoParserInit(void);
void RaspAutoResetObjectData(RASP_RECORD_OBJECT *pObject);
/* end export for rasp automation*/

/*===========================================================================*/
XSTATUS RaspParser(HARM_MSG *msg); /*!<
	\Description:
  		Entry point to all Rasp testing testing related messages.

  	\Parameters:
		msg: the message to process;

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/

/*===========================================================================*/
void RaspPrintVer( void ); /*!<
	\Description:
  		Print the version strings of the Rasp harmonizer module.

  	\Parameters:
		None.

	\Returns:
 		XH_OK if ok, other if error
\*===========================================================================*/



#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _RASP_H_ */
