/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  RASP simulator library main entry point.
  To initialize RASP PC simulation.

  Created by Shlomi Waksman Dec 2003
  ===========================================================================
  VSS file:    $Workfile: RaspSimulatorMain.c $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:42p $    $Modtime: 2/27/05 4:44p $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
#include <stdio.h>
#include "xtvtypes.h"
#include "XTVFSAPI.h"
#include "porting.h"
#include "XCom.h"
#include "Harmonizer.h"
#include "HarmUtil.h"
#include "XHDebug.h"
#include "raspldi.h"
#include "Rasp.h"
#include "RaspTest.h"
#include "DevMgr.h"
#include "XtvliteH.h"
#include "RaspChip.h"
#include "Record.h"
#include "RaspSimulatorMain.h"
#include "InterfaceToIrd.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILE_NAME			"$Workfile: RaspSimulatorMain.c $"
#define FILE_VERSION		"$Revision: 1 $"


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
static const char *HelloString		= "@(#)  "FILE_NAME" "FILE_VERSION;


/*****************************************************************************\
  \Global Variables
\*****************************************************************************/
static XBOOL				 		isInitialized = XFALSE;



/*****************************************************************************\
  \Local Functions prototypes
\*****************************************************************************/

XSTATUS fillElufileWithPidsEventsList(RASP_EVENT *EventStructure);
XSTATUS SetStreamData(XUCHAR *data, XL_STREAM_CONFIG *streamConfig, XULONG buffer_size);

/*****************************************************************************\
  \Public Function bodies
\*****************************************************************************/
/*===========================================================================*/
XSTATUS __cdecl RASPSIMULATORMAIN_StartPCSimulation(MULTIPLE_RASP_INF *multipleRaspInf)
{
	int i;
	HARM_MSG msg;
	XUCHAR xu_data[MSG_LEN];
	int event_inf_size;
	int offset = 0;

	if (REC_Init())
	{
	//	printf("TEST_ERR in DSSREC_Init\n");
	}

	if (REC_InitTimer(multipleRaspInf->streamConfig.transport))
	{
	//	printf("TEST_ERR in init timer\n");
	}

	event_inf_size = sizeof(multipleRaspInf->EventStructure[0]);
	ltoc(multipleRaspInf->tunerNumber,	&xu_data[offset]);
	offset += 4;
	ltoc(multipleRaspInf->demux,		&xu_data[offset]);
	offset += 4;
	ltoc(multipleRaspInf->XConnection,	&xu_data[offset]);
	offset += 4;
	/* Set the filters */
	for(i = 0; i < MAX_RASP_EVENTS_PIDS; i++) 
	{
		ltoc(multipleRaspInf->EventStructure[i].event_descriptor,&xu_data[offset]);
		offset += 4;
		stoc(multipleRaspInf->EventStructure[i].pid,			&xu_data[offset]);
		offset += 2;
		stoc(multipleRaspInf->EventStructure[i].reserved,		&xu_data[offset]);
		offset += 2;
		ltoc(multipleRaspInf->EventStructure[i].packet_number,	&xu_data[offset]);
		offset += 4;
		ltoc(multipleRaspInf->EventStructure[i].timer,			&xu_data[offset]);
		offset += 4;
		ltoc(multipleRaspInf->EventStructure[i].PCR,			&xu_data[offset]);
		offset += 4;
	}
	xu_data[offset] = multipleRaspInf->isRunRasp;
	offset += 1;
	xu_data[offset] = multipleRaspInf->additionalInf;
	offset += 1;
	xu_data[offset] = multipleRaspInf->CorruptOffset;
	offset += 1;
	xu_data[offset] = multipleRaspInf->CorruptDataByte;
	offset += 1;

	SetStreamData(&xu_data[offset], &multipleRaspInf->streamConfig, MSG_LEN-offset);
	offset += STREAM_CONFIG_SIZE;

	msg.app_id	= HARM_MSG_RASP_TESTS;
	msg.length	= MSG_LEN;
	msg.add1	= MULTIPLE_RECORDING_ADD_TUNER_MESSAGE;
	msg.add2	= MAX_RASP_EVENTS_PIDS;/* send how many pids we want to take*//*(howManyRecords-recordsIndex)*/
		
	memcpy((void*)msg.data,(void*)xu_data,MSG_LEN);

	//write the pids events list to the elufile.
    //and also open the simulator files here (event/payload/ecm payload files)
	if(fillElufileWithPidsEventsList(multipleRaspInf->EventStructure) != X_OK)
		return X_ERROR;

	return RaspParser(&msg);
}

/*****************************************************************************/
XSTATUS RASPSIMULATORMAIN_StopPCSimulation(XCONNECTION connectionHandle)
{
	int dw;
	HARM_MSG msg;
	XUCHAR xu_data[MSG_LEN];
	
	for(dw=0;dw<4;dw++)
	{
		xu_data[dw] =0;
		xu_data[dw+ 4] =(XUCHAR)(connectionHandle>>(3-dw)*8)&0x000000ff;
	}
	
	msg.app_id	= HARM_MSG_RASP_TESTS;
	msg.length	= MSG_LEN;
	msg.add1	= RASP_RECORD_STOP_MESSAGE;
	msg.add2	= MAX_RASP_EVENTS_PIDS;/* send how many pids we want to take*//*(howManyRecords-recordsIndex)*/
	memcpy((void*)msg.data,(void*)xu_data,MSG_LEN);
	return RaspParser(&msg);
}

/*===========================================================================*/

/*****************************************************************************\
  \Local Function bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XSTATUS fillElufileWithPidsEventsList(RASP_EVENT *EventStructure)
{
	XTVFSSTATUS fsStatus;
	XI64					null64;
	XLONG					mode;
	xtvfsFile				elufileHandle,plufileHandle,ECMplufileHandle;
	char					pidsEventsList[200];
	int						i,dw,bytesWritten;
	int						event_inf_size = 6;/* consist of pid and descriptor. */

	memset(pidsEventsList,0,192);
	//open the events file and fill it with the pids-events list. (first 192 bytes)
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS+XFS_MODE_TRUNCATE;
	XI64SetLong(&null64, 0, 0);
	fsStatus = XFS_Open("A:\\plufile", mode, &null64, &plufileHandle);
	fsStatus = XFS_Open("A:\\elufile", mode, &null64, &elufileHandle);

	/*open the ECM payload file at the simulato side (on PC)*/
	fsStatus = XFS_Open("A:\\clufile", mode, &null64, &ECMplufileHandle);
                             
	//now fill a buffer with the PIDs event list.
	for(i=0;i<MAX_RASP_EVENTS_PIDS;i++)
	{
		for(dw=0;dw<4;dw++)
			pidsEventsList[dw+ (i*event_inf_size) + 0 ] =(XUCHAR)(EventStructure[i].event_descriptor>>(3-dw)*8)&0x000000ff;
		for(dw=0;dw<2;dw++)
			pidsEventsList[dw+ (i*event_inf_size) + 4 ] =(XUCHAR)(EventStructure[i].pid>>(1-dw)*8)&0x000000ff;
	}
	
	//finally write the buffer in the elufile
	bytesWritten = XTVFS_Write(elufileHandle, (char*)(pidsEventsList), (int)192, 0);
	if(bytesWritten < 192)
		return X_ERROR;
	return X_OK;
}


