/******************************************************************************
 *
 * IRDCOMGLUE.H
 *
 * This file includes the comunication functions to the IRD. Currently there are
 * 2 functions
 *    a. XTVHCOM_SetIRDEvents - Inform the IRD the filtering, events ECM pid
 *       and EMM pids to start the RASP.
 *    b. XTVHCOM_IRDWaikeUp - Inits the IRD.
 *
 * Copyright (C) 2000 NDS.  All rights reserved.
 *
 * last modified by Tzvi Gerstl <tgerstl@ndsisrael.com> 13.11.2000
 *
 ******************************************************************************/
#include <stdio.h>
#include "stdafx.h"
#include "Raspldi.h"
#include "Rasp_hil.h"
#include "interface.h"
#include "xtvlite.h"
#include "TranslatorToHigh.h"
#include "InterfaceToIrd.h"
#include "HarmUtil.h"


XTVHCOM_STATUS status;
XUCHAR action, len, address1, address2, count, *data;

/************************************************************************
 * ACTION:   XTVHCOM_SetIRDEvents.
 * -----------------------------
 * OPCODE  = 100, (_PC_START_FILTERING)
 * LENGHT  = variable
 * ADD1    = number of pids to be filtered , i
 * ADD2    = 0, in the future will support multiple streams
 * COUNTER = 0
 * DATA    = events structure, according to the number of pids
 *************************************************************************/
XTVHCOM_STATUS XTVHCOM_SetIRDEvents(RASP_EVENT EventStructure[32]){
    XUSHORT pid;
	int j = 0;
    XUCHAR   i;
    XUCHAR stamstatus;

	/*stamstatus = IRD_RELAX;
	if (IRDStatus != stamstatus){
		return(XTVHCOM_INCORRECT_STATUS);
	}*/ /*REMOVED BY TZVI 10_1_2000*/
	i = 0;
	do {                     /*gets the number diferent types of events in i*/
		pid = EventStructure[i].pid;
		i++;
	} while (pid != 0x2000);

	action = 2; /*for the rasp*/
    /*the 2 * is for the XUCHAR problem that for each bytes the com.
	uses 2 bytes */
	/*len = (i * (sizeof(EventStructure[0].pid)*2 + sizeof(EventStructure[0].event_descriptor)*2
		 + 3));*/
	len = (i * (sizeof(EventStructure[0])));
	address1 =100; //= _PC_START_FILTERING;
	address2 = i;
	count = 0;
    data = (XUCHAR *)EventStructure;

	status = (XTVHCOM_STATUS)SendMsg2IRD(action,
				MSG_LEN,
		        address1,
				address2,
				data);

	for (i=0;i<50;i++){
		stamstatus = IRD_DATA_RECEIVED;
		if (IRDStatus == stamstatus){
			return(XTVHCOM_SUCCESS);
		}
		NDS_OS_Time_Delay (100);
	}
	return(XTVHCOM_FAILURE);
}

/*===========================================================================*/
void stoc(unsigned short in, unsigned char *out)
{
    unsigned char ret[2];

    if (out == NULL)
        return;

    ret[1] = (unsigned char) in & 0x000000FF;
    ret[0] = (unsigned char) ((in) >> 8);
	memcpy (out, ret, 4);

	return;
}


XTVHCOM_STATUS XTVHCOM_SetIRDMultipleRecordingEvents(MULTIPLE_RASP_INF *multipleRaspInf/*, int howManyRecords*/)
{
//	int recordsIndex;
	int i;
	XUCHAR stamstatus;
	XUCHAR xu_data[MSG_LEN];
	int event_inf_size;
	int offset = 0;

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

//	SetStreamData(xu_data+offset,&multipleRaspInf->streamConfig,MSG_LEN-offset);
//	offset += 24;

/* omer */
	SetStreamData(xu_data+offset,&multipleRaspInf->streamConfig,MSG_LEN-offset);
	offset += STREAM_CONFIG_SIZE;

	memcpy(&xu_data[offset],multipleRaspInf->targetResultsDir,8);//Alex: storing targetResultsDir to be sent to STB
	offset += 8;
	// Alex: carefull !! we filled the entire message to be sent to STB 

	status = (XTVHCOM_STATUS)SendMsg2IRD(2,	MSG_LEN, MULTIPLE_RECORDING_ADD_TUNER_MESSAGE,
											MAX_RASP_EVENTS_PIDS/* send how many pids we want to take*//*(howManyRecords-recordsIndex)*/,
											xu_data);
	for (i=0;i<50;i++){
		stamstatus = IRD_DATA_RECEIVED;
		if (IRDStatus == stamstatus){
			return(XTVHCOM_SUCCESS);
		}
		NDS_OS_Time_Delay (100);
	}

	return(XTVHCOM_FAILURE);
}


/************************************************************************
 * ACTION:   XTVHCOM_IRDWaikeUp.
 * ------------------------------
 * OPCODE  = 101, (_PC_BE_READY)
 * LENGHT  = 0
 * ADD1    = 0
 * ADD2    = 0
 * COUNTER = 0
 * DATA    = NULL
 *************************************************************************/
XTVHCOM_STATUS XTVHCOM_IRDWaikeUp(RASP_EVENT EventStructure[32]){
    XUCHAR null_msg[MSG_LEN];
    XUCHAR stamstatus;
	int i = 0;

	/*maybe is important to check that the IRD is in RELAX (IRDStatus) situation,
	  waiting for the PC to be init.*/
	for (i=0;i<MSG_LEN;i++){
		null_msg[i] = ' ';
	}
	action = 101; // = _PC_BE_READY;
	len = 0;
	address2 = 0;
	address1 = 0;
	count = 0;
	data = null_msg;

	/*status = NDS_SendCOMmsg(action,
						   len,
					       address1,
						   address2,
						   count,
						   data);*/
	status = (XTVHCOM_STATUS)SendMsg2IRD(action,
						 MSG_LEN,
						 address1,
						 address2,
						 data);
	/* The PC waits 30 seconds for the IRD to waik up and be ready to receive
	   data from the PC */
	for (i=0;i<300;i++){
		stamstatus = IRD_READY;
		if (IRDStatus == stamstatus){
			return(XTVHCOM_SUCCESS);
		}
		NDS_OS_Time_Delay (100);
	}
	return(XTVHCOM_FAILURE);
}

