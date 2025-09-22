/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  RASP main message parser, which recieves the diferent RASP test basic actions.

  Created by Shlomi Rosenberg Oct 2003
  Changed by Peter Yastrebenetsky Jan 2005, ver G4

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xporting.h"
#include "priorities.h"
#include "xcom.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xtvlite.h"
#include "xhdebug.h"
#include "raspldi.h"
#include "rasp.h"
#include "rasptest.h"
#include "devmgr.h"
#include "xtvliteh.h"

#include "raspautoparser.h" /* for Rasp Automation*/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME	   		"$Workfile: raspparser.c $"
#define FILE_REVISION       "$Revision: 3 $"
#define FILE_DATE           "$Date: 7/21/05 3:32p $"

#ifdef TMM_HD_PROJECT
#define PROJ_DEF   "(Eng release Thomson HD)"
#else
#define PROJ_DEF   ""
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char *HelloString		= FILE_DATE" "FILE_REVISION" "FILE_NAME" "PROJ_DEF;

#define _GROUP_ID_           XDEBUG_G_HARM
#define _FILE_NAME_          "raspparser.c"

/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XBOOL 		isInitialized = XFALSE;
static XULONG		RaspParserStopTaskHandle;
static void			*FireUpSem;

/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/
static XSTATUS	RaspParserStart	  	(XUCHAR *data, XULONG num_filters);

	   XSTATUS	RaspParserStop		(XUCHAR *data);

static XSTATUS	RaspParserStopTask	(void);

static XSTATUS	RaspParserInit	   	(void);

static XSTATUS	GetRaspCapabilities	(void);

static XSTATUS	CreateF2PDirectory	(XULONG tunerNumber);

static XSTATUS CreateNamedF2PDirectory(const char* dirName); // Alex

static XSTATUS  GetObjectStartData  (XCHAR *data, XULONG numOfFilters, RASP_RECORD_OBJECT *pObject,
                            XCHAR *isRunRASP, XL_STREAM_CONFIG *streamConfig);

static XSTATUS	GetStopData 		(XCHAR *data, XULONG *tunerNumber, XCONNECTION *xConnection);

static void		ResetObjectData		(RASP_RECORD_OBJECT *pObject);

/* External functions ! */
void RaspTestPrintVer(void);

void XHVerifierPrintVer(void);


/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS RaspParser(HARM_MSG *msg)
{
	XSTATUS         status;

        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspParser(message=%d).", msg->add1);

	switch (msg->add1)
	{
		case RASP_RECORD_INIT_MESSAGE:
            XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspParser: RASP_RECORD_INIT_MESSAGE.");
			status = RaspParserInit();
			break;

		case RASP_RECORD_START_MESSAGE:
            XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspParser: RASP_RECORD_START_MESSAGE.");
			RaspParserInit(); 
			status = RaspParserStart(msg->data, msg->add2);
			break;

		case RASP_RECORD_STOP_MESSAGE:
            XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RASPParser: RASP_RECORD_STOP_MESSAGE.");
			status = RaspParserStop(msg->data);
			break;

		case RASP_RECORD_GET_CAPS:
            XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RASPParser: RASP_RECORD_GET_CAPS.");
			if(msg->add2 == 10)
			{
				status = GetRaspCapabilities();
			}
			break;

		/*Calling Rasp Automation Parser */
		case RASP_RECORD_AUTO: 
            XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RASPParser: RASP_RECORD_AUTO.");
			status = RaspAutoParser(msg->data, msg->add2); /*msg->add2 contains the sub_command to the rasp automation*/
			break;

        default:
            XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspParser: Unknown Message. add1=%d", msg->add1);
			status = X_ERROR;
            break;
	}
	if(status != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParser: Operation failed!!!");
	}

	return X_OK;
}

/*===========================================================================*/
void RaspPrintVer(void)
{
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%s", HelloString);
    RaspTestPrintVer();
 	DevMgrPrintVer();
 	XtvLiteHPrintVer();
 	XHVerifierPrintVer();
}


/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
static XSTATUS RaspParserValidateDir(char* dirname)
/*!<
  \Description: checks that the rasp dir name supplied by the Host is valid
  \Parameters:
		dirname - null terminated string (only dir name, max 8 chars)
		null terminated if less thnan 8 chars.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	int i;

	if(dirname==0 || dirname[0]==0)
		return X_ERROR;

	for(i=0;i<8 && dirname[i]!=0;i++) 
		if( !((char)dirname[i]>=(char)'a' && (char)dirname[i]<=(char)'z') &&
			!((char)dirname[i]>=(char)'A' && (char)dirname[i]<=(char)'Z') &&
			!((char)dirname[i]>=(char)'0' && (char)dirname[i]<=(char)'9') &&
			(char)dirname[i]!=(char)'_')
			return X_ERROR;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RaspAutoParserInit(void){
	return RaspParserInit();
}
static XSTATUS RaspParserInit(void)
/*!<
  \Description: Initializes the RASP Target software
  \Parameters:
		None.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	if(isInitialized)
		return X_OK;

    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspParserInit: RaspTestInit()");
	if(RaspTestInit() != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserInit: RaspTestInit() failed!");
		return X_ERROR;
	}

	/* Create the abort service task (RaspParserStopTask) */
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspParserInit: Creating \"RaspParserStopTask\" Process.");

	X_NDS_OS_CreateSemaphore (&FireUpSem, 0);

	/* Start tracking the number of active recordings for the sake of rasp auto parser wait step*/
	RaspAutoRecCountInit();
	
	if(X_NDS_OS_CreateProcess(	"RaspParserStopTask",
								(X_NDS_OS_MAIN_FUNCTION*)RaspParserStopTask,
								RASP_STOP_TASK_PRIORITY,
								RASP_STOP_TASK_STACK_SIZE,
								RASP_STOP_TASK_QUEUE_SIZE,
								RASP_STOP_TASK_QUEUE_ITEM_SIZE,
								&RaspParserStopTaskHandle) != X_NDS_OS_STATUS_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserInit: X_NDS_OS_CreateProcess failed!!!");
		return X_ERROR;
	}

	X_NDS_OS_ReleaseSemaphore(FireUpSem);

	isInitialized = XTRUE;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS RaspParserStart(XUCHAR *data, XULONG numOfFilters)
/*!<
  \Description: Starts a RASP Target test
  \Parameters:
		data 		: the data buffer with all relevant data for starting the test.
		numOfFilters: number of filteres from the host.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XCHAR					isRunRASP;
	RASP_RECORD_OBJECT 		object;
    XL_STREAM_CONFIG        streamConfig;                      /* Stream configuration */
    XCHAR                   fileName[50];
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	XH_SS_DESCRIPTOR        secScrambling;
	int						i;


    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspParserStart().", numOfFilters);


	// Disable Secondary Scramblig
	secScrambling.isEnable = 0;

	/* first we extruct the data received and put it in the pObject. */
    if(GetObjectStartData((XCHAR*)data, numOfFilters, &object, &isRunRASP, &streamConfig) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStart: GetDescriptorFromData() failed!");
		return X_ERROR;
	}

	/* Set filename to record to */
    sprintf((char*)fileName, "%s\\F2P%d.STR", object.targetResultsDir, object.tunerNumber);

	/* Set pids to record */
	xhProgramDescriptor.numPids = 0;
	for (i = 0; i < MAX_FILTERS; i++)
	{
		if(object.packetFilters[i].pid == INVALID_PID)
			break;

		/* First initialize the ecmPid field to zero. Add this to ensure that when call XL_RecordOpen this will contain 0 and not garbage despite that it nor really relevant for RASP tests only on BCM platforms */
		xhProgramDescriptor.pidList[i].ecmPid = 0;

		/*
		  Adding support for CA issue tests on BCM platforms 740x:
          On RASP tests the ecmPid is not relevant because we just want to choose PID and request events to filter. 
		  On BCM platform (74xx) if this PID is ECM and you request to record it through the record driver (XL_Record_open),
		  then when call to HDX_Request_ECM that should ask the ca driver to filter ECM It will fail because this PID
		  already asked to be recorded by record driver rather then CA driver, thus the solution in order to test the 
		  CA issues is to pass to the XTVlite layer additional info if this PID is ECM or not and if its an ECM then 
		  It should be ignored and not record through record driver. This is the condition that used in order to 
		  indicate that this PID is an ECM one.
		  for other platforms this should not interrupt.
		*/ 
		if ( (object.packetFilters[i].event_descriptor & ENABLE_ECM_CORRUPTION_FLAG) || 
			(object.packetFilters[i].event_descriptor & ENABLE_ECM_ARRIVED_FLAG))
		{
			xhProgramDescriptor.pidList[i].ecmPid = object.packetFilters[i].pid;
		}

		xhProgramDescriptor.numPids++;
		xhProgramDescriptor.pidList[i].pid = object.packetFilters[i].pid;
		if(xhProgramDescriptor.pidList[i].pid == object.raspLastPacket)
		{
			xhProgramDescriptor.pidList[i].pidType = XL_PID_TYPE_DATA;
			break;
		}
		else if(i == 0)
		{
			xhProgramDescriptor.pidList[i].pidType = XL_PID_TYPE_VIDEO;
		}
		else
		{
			xhProgramDescriptor.pidList[i].pidType = XL_PID_TYPE_AUDIO;
		}
	}
	xhProgramDescriptor.isScrambled = 0;
	xhProgramDescriptor.isAppend	= 0;


	/* Create a directory for the F2P file if doesn't exist yet */
	/*
	if(CreateF2PDirectory(object.tunerNumber) != X_OK)
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspParserStart: CreateF2PDirectory() failed! assuming already exists");
	*/

	if(CreateNamedF2PDirectory(object.targetResultsDir) != X_OK)
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspParserStart: CreateNamedF2PDirectory() failed! assuming already exists");
	/* remove later:*/
	/*XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Alex: object.targetResultsDir=(%s)", object.targetResultsDir);*/

	/* Update the device manager */
    if (DEVMGR_AllocateXcon( object.xConnection, DEVMGR_ACTION_RECORD, &streamConfig, &xhProgramDescriptor) != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: DEVMGR_AllocateXcon(xCon=%d) failed!", object.xConnection);
		return X_ERROR;
	}
	/* configure the recording */
    if(XH_RecordOpen(object.tunerNumber, object.demux, (XUCHAR*)fileName, object.xConnection,secScrambling) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: XH_RecordOpen() failed!!!");
		if (DEVMGR_FreeXcon( object.xConnection ) != X_OK)	{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStart: DEVMGR_FreeXcon(xCon=%d) failed!", object.xConnection);
		}
		return X_ERROR;
	}

	/* Start the RASP application*/
	if(RaspTestStart(&object) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStart: RaspTestStart() failed!!!");
		return X_ERROR;
	}

	DEVMGR_Display();

	/* After RASP is started, start the recording */
	if(XH_RecordStart(object.xConnection) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStart: RecordStart() failed!!!");
		return X_ERROR;
	}

	/* added to support compability with Rasp automation - so automation will actually wait for manual started recordings to finish*/
	RaspAutoRecCountIncrease(object.xConnection, object.tunerNumber);
	
	return X_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS RaspParserStop(XUCHAR *data)
/*!<
  \Description: Stops a RASP Target test
  \Parameters:
		data	: the data buffer with all relevant data for stoping the test.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XUCHAR	stopData[8];
#ifdef TMM_HD_PROJECT
	XCONNECTION	xConnection;
#endif


    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspParserStop(data).");

	/* Since this can be called by another context (RaspHigh), we want to make sure we have the data */
	memcpy( (void*)stopData, (void*)data, sizeof(stopData) );

	/* Since this can be called by another context (RaspHigh), and we dont want to hold it up */
	/* We send a message to the RaspParserStopTask to handle the stop */
	if(X_NDS_OS_Send_MessageEx(RaspParserStopTaskHandle, stopData, RASP_STOP_TASK_QUEUE_ITEM_SIZE) != X_NDS_OS_STATUS_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStop: X_NDS_OS_Get_MessageEx failed!!!");
		return X_ERROR;
	}
#ifdef TMM_HD_PROJECT
/* 25/05/05 */
/* In the other projects "RaspTestStop()" called from RaspParserStopTask() */

	/* delay 100ms, for "tasks switching", and to insure that the XL_RecordStop is called before RaspStop. */
	/* this delay is for assume that MetaStopRecord is all ready called. */
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()/10);  	
	
	/* get Xconnuction */
	xConnection = ctol((char*)&data[4],4);

	/* Stop the RASP */
	if(RaspTestStop(xConnection) != X_OK)
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStop: RaspTestStop failed!");
		return X_ERROR;
	}
#endif


	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS RaspParserStopTask()
/*!<
  \Description: this is a task designed for stopping a RASP Target test
				The reason we have a task dedicated for this, is because
				the stop request can be called by another context (RaspHigh),
				and (1) we don't want to hold it up (2) we can't hold it up,
				due to DevMgr data accuracy.
  \Parameters:
		none.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XUCHAR		stopData[8];
	XULONG		tunerNumber;
	XCONNECTION	xConnection;

	/* Waiting for FireUp semaphore */
	X_NDS_OS_RequestSemaphore(FireUpSem);
	X_NDS_OS_ReleaseSemaphore(FireUpSem);

	while(1)
	{
		if(X_NDS_OS_Get_MessageEx( RaspParserStopTaskHandle, stopData, RASP_STOP_TASK_QUEUE_ITEM_SIZE ) != X_NDS_OS_STATUS_OK)
		{
	        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStop: X_NDS_OS_Get_MessageEx failed!!!");
		}

		/* first we extruct the data received. */
		if(GetStopData((XCHAR*)stopData, &tunerNumber, &xConnection) != X_OK)
		{
	        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStop: GetStopData() failed!");
			return X_ERROR;
		}

		/* Stop the recording */
		if(XH_RecordStop(xConnection) != X_OK)
		{
	        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: XH_RecordClose() failed!");
			return X_ERROR;
		}

#ifndef TMM_HD_PROJECT 
/* 25/05/05 - Omer Ben-Tal */
/*  In Thomson Sky+ HD project, this function called in "RaspParserStop()" due to scenario problem.*/
 
		/* Stop the RASP */
		if(RaspTestStop(xConnection) != X_OK)
		{
	        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStop: RaspTestStop failed!");
			return X_ERROR;
		}
#endif
		/* Close the Recording session */
		if(XH_RecordClose(xConnection) != X_OK)
		{
	        XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspTestStop: XH_RecordClose() failed!");
			return X_ERROR;
		}

		/* Update the device manager */
		if (DEVMGR_FreeXcon( xConnection ) != X_OK)
		{
	        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspParserStop: DEVMGR_FreeXcon(xCon=%d) failed!", xConnection);
			return X_ERROR;
		}

		DEVMGR_Display();
		
		/* Added for Rasp automation - when recording ended - we should know about that*/
		RaspAutoRecCountDecriese(xConnection, tunerNumber);
	
	}
}


/*---------------------------------------------------------------------------*/
static XSTATUS  GetObjectStartData  (XCHAR *data, XULONG numOfFilters, RASP_RECORD_OBJECT *pObject,
                            XCHAR *isRunRASP, XL_STREAM_CONFIG *streamConfig)

/*!<
  \Description: Parsing function, which takes start data and puts it into
				a rasp record pObject.
  \Parameters:
		data 		: the data buffer with the data for starting a test.
		numOfFilters: number of filteres to test.
		*pObject		: the rasp record pObject to return.
		*isRunRASP	: TBD
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
    XULONG     i;
	XCHAR	extInfoMask;
	int		offset = 0;

	ResetObjectData(pObject);

	pObject->tunerNumber 	= ctol((char*)&data[offset], 4);
	offset += 4;
	pObject->demux		 	= ctol((char*)&data[offset], 4);
	offset += 4;
	pObject->xConnection 	= ctol((char*)&data[offset], 4);
	offset += 4;
	/* Set the filters */
	if(numOfFilters > MAX_FILTERS)	return X_ERROR;
    for(i = 0; i < numOfFilters; i++)
	{
		pObject->packetFilters[i].event_descriptor	= (XULONG )ctol((char*)&data[offset], 4);
		offset += 4;
		pObject->packetFilters[i].pid				= (XUSHORT)ctol((char*)&data[offset], 2);
		offset += 2;
		pObject->packetFilters[i].reserved			= (XUSHORT)ctol((char*)&data[offset], 2);
		offset += 2;
		pObject->packetFilters[i].packet_number		= (XULONG )ctol((char*)&data[offset], 4);
		offset += 4;
		pObject->packetFilters[i].timer				= (XULONG )ctol((char*)&data[offset], 4);
		offset += 4;
		pObject->packetFilters[i].PCR				= (XULONG )ctol((char*)&data[offset], 4);
		offset += 4;
	}
	*isRunRASP 				= (XCHAR) data[offset];
	offset += 1;
	extInfoMask				= (XCHAR) data[offset];
	offset += 1;

    /* get the corruption information*/
	pObject->CorruptOffset	= (XCHAR) data[offset];
	offset += 1;
	pObject->CorruptDataByte= (XCHAR) data[offset];
	offset += 1;

	pObject->isStopAtLastPacket	= ( (extInfoMask & EXT_INF_STOP_AT_LAST) 	== EXT_INF_STOP_AT_LAST	)? XTRUE:XFALSE;
	pObject->isTicksPrint 		= ( (extInfoMask & EXT_INF_TICKS_DEBUG) 	== EXT_INF_TICKS_DEBUG	)? XTRUE:XFALSE;
	pObject->isDebugPrint 		= ( (extInfoMask & EXT_INF_EVENTS_DEBUG) 	== EXT_INF_EVENTS_DEBUG	)? XTRUE:XFALSE;
	pObject->eluFileHandle		= INVALID_FILE_HANDLE;
	pObject->pluFileHandle		= INVALID_FILE_HANDLE;
	pObject->ECMpluFileHandle   = INVALID_FILE_HANDLE;
	pObject->logFileHandle 		= INVALID_FILE_HANDLE;
	pObject->isLastPacketArrived = XFALSE;
    pObject->isEcmRequest        = XFALSE;

        GetStreamData((XUCHAR *)data+offset, streamConfig);

#if defined(DSS_PLATFORM)
	pObject->raspMaxPayloadSize  		= DSS_MAX_PAYLOAD_SIZE;
	pObject->raspLastPacket     		= DSS_LAST_PACKET_ID;

#elif defined(DVB_PLATFORM)
	pObject->raspMaxPayloadSize  		= DVB_MAX_PAYLOAD_SIZE;
	pObject->raspLastPacket     		= DVB_LAST_PACKET_ID;

#elif defined(A3_PLATFORM)
    if(streamConfig->transport != XL_TRANSPORT_DSS)
	{
		pObject->raspMaxPayloadSize  		= DVB_MAX_PAYLOAD_SIZE;
		pObject->raspLastPacket     		= DVB_LAST_PACKET_ID;
	}
	else
	{
		pObject->raspMaxPayloadSize  		= DSS_MAX_PAYLOAD_SIZE;
		pObject->raspLastPacket     		= DSS_LAST_PACKET_ID;
	}

#else
#error PLATFORM Not Defined (???_PLATFORM) !!!
#endif

	offset += STREAM_CONFIG_SIZE;

	if(RaspParserValidateDir((char*)(data+offset)) != X_OK)  /* you have not passed a valid dir name to target*/
		sprintf((char*)(data+offset),"F2P%u",pObject->tunerNumber);	/* so i'm putting a default one*/

	memset((void*)pObject->targetResultsDir,0,MAX_RASP_TARGET_DIR_SIZE);
	sprintf((char*)pObject->targetResultsDir, "A:\\");
	memcpy((void*)(pObject->targetResultsDir+3),(void*)(data+offset),8);

	offset += 8;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS GetStopData(XCHAR *data, XULONG *tunerNumber, XCONNECTION *xConnection)
/*!<
  \Description: Parsing function, which takes stop data and returns
				the tunerNumber and xConnection.
  \Parameters:
		data 		 : the data buffer with the data for stopping a test.
		*tunerNumber : tunerNumber value.
		*xConnection : xConnection value.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	*tunerNumber = ctol((char*)&data[ 0], 4);
	*xConnection = ctol((char*)&data[ 4], 4);

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS GetRaspCapabilities(void)
/*!<
  \Description: Gets the capabilities of the RASP chip.
  \Parameters:
		None.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	XUCHAR		raspCapsBuffer[HARM_MSG_DATA_LEN];
	XULONG 		raspTimerUnitsPerSecond;
	RASP_CAPS 	raspCapabilities;
	int			dw;

	memset((void*)raspCapsBuffer, 0xFF, HARM_MSG_DATA_LEN);
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "GetRaspCapabilities: Calling RASPLDI_GetCapabilities().");
	if (RASPLDI_GetCapabilities(&raspCapabilities) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "GetRaspCapabilities: RASPLDI_GetCapabilities() failed!!!");
		return(X_ERROR);
	}
    XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "GetRaspCapabilities: RASPLDI_GetCapabilities() OK.");
    XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "GetRaspCapabilities: RASP Timer rate is %d.", raspCapabilities.event_timer_rate);

	raspTimerUnitsPerSecond = raspCapabilities.event_timer_rate;
	for(dw=0; dw < 4; dw++)
		raspCapsBuffer[dw] = (XUCHAR)(raspTimerUnitsPerSecond >> (3-dw)*8)&0x000000ff;

	if(SendMsg2PC(GENERIC_MSG_ID, 200, 2, 0, (XUCHAR*)raspCapsBuffer) != X_OK)
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "GetRaspCapabilities: SendMsg2PC() for raspCapsBuffer failed!!!");

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS CreateF2PDirectory(XULONG tunerNumber)
/*!<
  \Description: Creates a directory for the F2P stream file.
  \Parameters:
		tunerNumber : For havin a unique name for each tuner.
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	char 		F2PFilePath[30];
	XTVFSSTATUS	fsStatus;

	sprintf((char*)F2PFilePath, "A:\\F2P%d", tunerNumber);
	fsStatus = XTVFS_MkDir((char*)F2PFilePath);
	if(fsStatus != XTVFS_SUCCEED)
		return X_ERROR;

	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS CreateNamedF2PDirectory(const char* dirName)
/*!<
  \Description: Creates a directory for the F2P stream file.
  \Parameters:
		dirName : creates directory by this name : dirName 
				  full path is expected as "a:\asd"
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/
{
	char 		F2PFilePath[30];
	XTVFSSTATUS	fsStatus;

	if(dirName==0 || dirName[0]==0)
		return X_ERROR;

	memset((void*)F2PFilePath,0,30);
	memcpy((void*)(F2PFilePath),(void*)dirName,MAX_RASP_TARGET_DIR_SIZE);

	fsStatus = XTVFS_MkDir((char*)F2PFilePath);
	if(fsStatus != XTVFS_SUCCEED)
		return X_ERROR;

	return X_OK;
}
/*---------------------------------------------------------------------------*/
void RaspAutoResetObjectData(RASP_RECORD_OBJECT *pObject){
	ResetObjectData(pObject);
}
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
		pObject->ECMpluFileHandle			= INVALID_FILE_HANDLE;
		pObject->logFileHandle 				= INVALID_FILE_HANDLE;
		memset((void*)pObject->packetFilters, 0, sizeof(RASP_EVENT)*MAX_FILTERS);
		pObject->lastPcr					= 0;
		memset((void*)pObject->eventsBuff	, 0, sizeof(RASP_EVENT)*MAX_BUFFERED_EVENTS);
		pObject->eCounter					= 0;
		memset((void*)pObject->payloadBuff	, 0, (sizeof(PAYLOAD_EVENT)*MAX_BUFFERED_PAYLOADS));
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
		pObject->raspMaxPayloadSize  		= 0;
		pObject->raspLastPacket     		= 0;
		pObject->isEcmRequest               = XFALSE;
		memset((void*)pObject->targetResultsDir,0,12);

}

