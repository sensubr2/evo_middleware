/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================

 	Created by Alexander Kruman Dec 2007

\*****************************************************************************/
#ifndef _RASP_AUTO_PARSER_H_
#define _RASP_AUTO_PARSER_H_

#include "xtvtypes.h"
#include "xtvlite.h"
#include "xtvliteh.h"
#include "rasp.h"
#include "priorities.h"

#include "HFL_DataMgr.h"

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */

#define ResultsPathLENGTH (40) 	/* length of results path dir where we output f2p,elu, etc`*/
#define FileNameLENGTH (13)		/* allowed filename length - that includes the dot and the suffix:   abcdefgh.abc*/
#define TableNameLen (64)		/* table name length allowed, DataManager allows till 64, so this can be enlarged*/
#define StepTypeLength (10)		/* step type - is the step in the RaspTest as 'rec', 'wait'*/

#define TEST_SET_TABLE_MAXSIZE (1024) /*max number of tests that could be in the test set -> implies having a mask of what test to be done = 1024/8 bytes*/

/* RaspAutoRunTestSet task parameters
*/
#define RASP_AUTO_TASK_PRIORITY			XTVHARMONIZER_PRIORITY_5 /* TBD - maybe change this priority to other ?*/
#define RASP_AUTO_TASK_STACK_SIZE		HARM_TASK_STACK_SIZE
#define RASP_AUTO_TASK_QUEUE_SIZE		HARM_TASK_QUEUE_SIZE
#define RASP_AUTO_TASK_QUEUE_ITEM_SIZE	8 /* xConnection+tunerNumber */ /*TBD - set a different size, think how to use the queue*/

/* RaspAuto parser message types, theses are submessage types, passed from the HOST using msg->add2
*/
#define RASP_AUTO_INVALID_MESSAGE          0
#define RASP_AUTO_INIT_MESSAGE             1
#define RASP_AUTO_START_TEST_MESSAGE       2  /* this message is used to execute tests and/or validation*/
#define RASP_AUTO_STOP_MESSAGE             4 
#define RASP_AUTO_FINISH_MESSAGE           5 

/* structure of data in RASP_AUTO_START_TEST_MESSAGE sent from the GUI, used to start rasp test and/or validation*/
typedef struct RASP_AUTO_START_TEST_MESSAGE_struct_{
	XUCHAR action; /*1 - run tests, 2 - run validation, 3 - run both*/
	XUCHAR path[ResultsPathLENGTH]; /*where to put test results*/
	HFL_DataMgr_TblNameT 	testSetTableName; /*which test table to execute*/
	XUCHAR mask[TEST_SET_TABLE_MAXSIZE/8]; /*mask describes which tests to process*/
}RASP_AUTO_START_TEST_MESSAGE_struct;

/* describes what events and payloads should be recorded on specific pid*/
typedef struct RASP_PID_EVENT_PAYLOAD_{
	XUSHORT pid; 			/* what pid to monitor */
	XULONG event_mask; 		/* event mask - events to monitor on that pid */
	XULONG payload_mask;	/* payload mask - payloads to monitor on that pid */
}RASP_PID_EVENT_PAYLOAD;

/* Contains all required data for Rasp Auto record step to begin*/
/* This data usually collected from tables*/
typedef struct TEST_TABLE_STRUCT_{
	XCHAR ResultsPath[ResultsPathLENGTH]; 	/* path where to put f2p,elu test results - this is a final path afer being altered from outside*/
	int XSettingsTableIndex; 				/* index to row in the Xsettings table, that way you choose which rasp device to run, with exact settings*/
	/*folowing 3 variables loaded from XSettings Table using the XSettingsTableIndex*/
		XCONNECTION		  xConnection;						/* xConnection of the recording */
		XULONG			  tunerNumber;						/* tuner number of the recording */
		XULONG			  demux;							/* demux device for the recording */	
	
	/* these are enums as in xtvlite.h, they should be extracted as ints from tables, accesed also using the XSettingsTableIndex
	     near each variable hints are given what it means, but if you want to know for sure what to put here go to xtvlite.h*/
		XL_ENCODING_TYPE coding; 		/* DVB..*/
		XL_TRANSPORT_TYPE transport; 	/* MPEG2..*/
		XULONG frequency; 				/* 1200Mhz */
		XL_POLARITY polarity; 			/* Vertical */
		XL_FEC_RATES FEC; 				/* 2/3 */
		XULONG symbol_rate; 			/* 27500 */
		XL_AUDIO_TYPE audioType; 		/* any :) */
	/* end enums */
	
	int PidEventPayloadArraySize; 					/* important to set !!!, this is number of elements in PidEventPayloadArray */
	RASP_PID_EVENT_PAYLOAD *PidEventPayloadArray; 	/* this dynamic array will hold all used pids and their masks for the test*/
	
	
	
	XUSHORT EndingConditionPid; 					/* the pid that should terminate test - should also be present in PidEventPayloadArray with PCR mask, 
													     in order to be recorded and event on it be generated*/
													/* currently you must use 0x1ffd + events(pcr|ticks|firstrecorded) as the termination pid*/
	XBOOL StopAtPacket; 							/* Set this to XTRUE if you want to stop at the ending condition pid, otherwise to XFALSE and then recording would have to be stopped by other means*/
	
	
	
	XCHAR PidsTableName[TableNameLen]; 				/* name of table where i can find all the pids and their masks for this recording*/
	XCHAR EndingConditionTableName[TableNameLen];   /* ame of table where we store the ending condition (capture 0x1ffd pid to end RaspTest)*/
	
	XUCHAR CorruptWith; 							/* for CA test: corrupt with this value, packets that need to be corrupted, usually 0xff */
	XUCHAR CorruptOffset; 							/* for CA test: start corrupting from this offset in packet to be corrupted, usually 0x28 */
	
	XBOOL PrintEventsToLog; 		/* Enables printing each event also to debug,  possible values: XTRUE,XFALSE*/
	XBOOL PrintTicksToLog; 			/* Enables printing tick events to debug, possible values: XTRUE,XFALSE*/

	/*following are names of the output files of Rasp test*/
	XCHAR F2P_File_Name[FileNameLENGTH]; 
	XCHAR ELU_File_Name[FileNameLENGTH];
	XCHAR PLU_File_Name[FileNameLENGTH];
	XCHAR CLU_File_Name[FileNameLENGTH];
	
} TEST_TABLE_STRUCT;

/*---------------------------------------------------------------------------*/
XSTATUS RaspAutoParser(XUCHAR *data, XULONG command);
/*!<
  \Description: Entry point to call Rasp automation
  \Parameters:
		data 		: TBD
		numOfFilters: TB removed
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/

/* ===================================================================================

	Following commands are used for Rasp Automation to be able to implement wait step
	First you should call RaspAutoRecCountInit() then you can call the other commands,
	make sure that at any time you don't call more RaspAutoRecCountDecriese() commands than the
	RaspAutoRecCountIncrease() commands.
	Use RaspAutoRecCountGet to check on number of recordings running.
	RaspAutoRecCountWait used to be stuck as long as any recordings runnig.
	Semaphores are used inside the commands.

=================================================================================== */ 

/*---------------------------------------------------------------------------*/
XSTATUS RaspAutoRecCountInit(void);
/*!<
  \Description: Inits the counting of number of records running 
		for Rasp Automation to be able to implement wait step
		 Note: run only once at start !
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
XSTATUS RaspAutoRecCountIncrease(XCONNECTION xConnection, XULONG tunerNumber);
/*!<
  \Description: Increases the number of running records,  RaspAutoRecCountWait() will now be blocked till number of records reaches 0 again
		for Rasp Automation to be able to implement wait step
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
XSTATUS RaspAutoRecCountDecriese(XCONNECTION xConnection, XULONG tunerNumber);
/*!<
  \Description: Increases the number of running records,  RaspAutoRecCountWait() will be unblocked if number of records reached 0
		for Rasp Automation to be able to implement wait step
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
XSTATUS RaspAutoRecCountWait(void);
/*!<
  \Description: Blocked if Records are running (RaspAutoRecCountIncrease was called), Unblocked when no recods are running
		Unblock using the right number of calls to RaspAutoRecCountDecriese
		for Rasp Automation to be able to implement wait step
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
XSTATUS RaspAutoRecCountGet(/* out */ XLONG *numberOfRecordsRunningNow);
/*!<
  \Description: Retunrs the numberOfRecordsRunningNow, 
		this can help you to know if you are ok with calls to RaspAutoRecCountIncrease and RaspAutoRecCountDecriese
		for Rasp Automation to be able to implement wait step
  \Returns:
		XH_OK if succes or other if failed
\*---------------------------------------------------------------------------*/

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif  /* _RASP_AUTO_PARSER_H_ */
