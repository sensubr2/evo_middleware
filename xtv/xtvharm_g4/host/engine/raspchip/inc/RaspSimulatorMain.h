/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  	This file is the RASP Simulator main file header for PC RASP driver testing.

 	Created by Shlomi Waksman Dec 2003
  ===========================================================================
  VSS file:    $Workfile: RaspSimulatorMain.h $    $Revision: 1 $
  VSS last change:    $Author: Obental $    $Date: 7/20/05 9:29p $    $Modtime: 2/08/05 11:21a $

\*****************************************************************************/
#ifndef _RASP_SIMULATOR_MAIN_H_
#define _RASP_SIMULATOR_MAIN_H_

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#define MAX_FILENAME_SIZE		100
#define MSG_LEN					256
#define QUEUE_MSG_SIZE			0x64U
#define MAX_FILES				0x6
#define MAX_RASP_EVENTS_PIDS	10
#define TUNER_DATA_OFFSET		(MSG_LEN-24)
#define DIR_LEN (8)	// Alex:of STB rasp test target dir

typedef struct _multiple_rasp_inf{
	XULONG           tunerNumber;
	XULONG           demux;
	XULONG           XConnection;
	RASP_EVENT       EventStructure[32];
	XUCHAR           MPEGFilePath		[MAX_FILENAME_SIZE];
	XUCHAR           GeneratedFilesPath	[MAX_FILENAME_SIZE];
	XUCHAR           F2PFilePath		[MAX_FILENAME_SIZE];
	XUCHAR           EventsFilePath		[MAX_FILENAME_SIZE];
	XUCHAR           PayloadsFilePath	[MAX_FILENAME_SIZE];
	XUCHAR           ECMPayloadsFilePath[MAX_FILENAME_SIZE];
	XUCHAR           isRunRasp;
	XUCHAR           additionalInf;
	XUCHAR           CorruptOffset;
	XUCHAR           CorruptDataByte;
	XL_STREAM_CONFIG streamConfig; /* stream configuration data */
	XUCHAR			 targetResultsDir[DIR_LEN]; // Alex:hold the dir name where RASP files created during rasp test
}MULTIPLE_RASP_INF;

/*****************************************************************************\
  \Public function prototypes
\*****************************************************************************/

XSTATUS RASPSIMULATORMAIN_StartPCSimulation(MULTIPLE_RASP_INF *multipleRaspInf);

XSTATUS RASPSIMULATORMAIN_StopPCSimulation(XCONNECTION connectionHandle);


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _RASP_SIMULATOR_MAIN_H_ */

