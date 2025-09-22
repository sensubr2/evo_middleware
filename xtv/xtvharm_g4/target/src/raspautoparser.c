/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~

	Created by Alexander Kruman Dec 2007
	
	Note: needs xtvfs that supports XTVFS_Read for .str files (version >= 10.0.19.1) , in order to be able to do binary_comapre for stream files

\*****************************************************************************/
#include "raspautoparser.h"
#include "rasp.h"
#include "xhdebug.h"
#include "xtvtypes.h"
#include "devmgr.h"

#include "HFL_DataMgr.h"
#include "HFL_DataMgr_Utils.h"
#include "HFL_DebugMgr.h" /* to be able to turn off printouts of DebgMngr*/

#include "xporting.h" 
#include <HFL_DataMgrScriptLoader.h>

#include <string.h>
#include <stddef.h>
#include "rasp.h"
#include <stdlib.h>



extern XSTATUS	RaspParserStop		(XUCHAR *data);
extern XSTATUS	RaspParserStart	  	(XUCHAR *data, XULONG num_filters);

#define XULONG_FIELD_SIZE (sizeof(XULONG))
#define MIN(X, Y)  ((X) < (Y) ? (X) : (Y))

/* ------------------------------------------------------------------file local data types: -----------------------------------------------------------------*/
/*this struct hold the collection of all used DB's by RaspAutomation, it should be exchanged between various RaspAutomation fucntions*/
typedef struct RaspAutoDBs_ {
	HFL_DataMgr_DBHandleT       testDBhandle;
	HFL_DataMgr_DBHandleT 		stbsettingsDBhandle;
	HFL_DataMgr_DBHandleT 		userDBhandle;
} RaspAutoDBs;

typedef struct RaspAutoRunTestSetTaskParametersT_{ /*struct hold the parameters for the RaspAutoRunTestSetTask*/
	HFL_DataMgr_TblNameT 	testSetTableName; /*which set to run*/
	XUCHAR  				testSetBasePath[ResultsPathLENGTH];/*where results of testset will be stored*/
	HFL_DataMgr_DBHandleT   testDBhandle;/*here all tests tables reside*/
	HFL_DataMgr_DBHandleT 	stbsettingsDBhandle;/*xSettings table*/
	HFL_DataMgr_DBHandleT 	userDBhandle;/*here resides the tuner table*/	
	XUCHAR 					mask[TEST_SET_TABLE_MAXSIZE/8]; /*this holds the mask of which tests i want to run - note that this variable is constantly being referenced by the engine - so you can on the run stop execution by disabling flags*/
	XUCHAR 					action; /*1 - only run tests, 2 - only validate, 3 - run and validate*/
	
	XUCHAR isAborting;	/* this is set to 1 when we want to abort currently running testing/validation */
}RaspAutoRunTestSetTaskParametersT;

/*used by binary compare to know which bytes and bits to exclude from comparison*/
typedef struct ByteBit_{
	XULONG byte; /*this is the byte number >=0*/
	XUCHAR bit; /* this is a bit number - 0 means any bit, 1-8 mean specific bit*/
}ByteBit;

/* return codes of binary_comp*/
typedef enum _COMPARE_RESULT{	ALL_OK=0, 
				ERR_NUM_ARGS, 
				ERR_OPEN_FILE1, 
				ERR_OPEN_FILE2, 
				NOT_EQUAL_SIZE_FILES, 
				PACKETS_DIFFER, 
				MEM_ERROR, 
				SEEK_ERROR1, 
				SEEK_ERROR2
} COMPARE_RESULT;

/* statuses used to indicate each test condition during their run and validation*/
typedef enum _TEST_STATUS{	Not_Chosen=0, 
				Chosen, 
				Running, 
				Running_Failed, 
				Running_Finished, 
				Validating, 
				Validating_Passed, 
				Validating_Failed 
} TEST_STATUS;


	
/* ------------------------------------------------------------------file local variables: -----------------------------------------------------------------*/

/*strings of binary_comp*/
static XUCHAR  COMPARE_RESULT_str_arr[][25] = {"ALL_OK", 
				"ERR_NUM_ARGS", 
				"ERR_OPEN_FILE1", 
				"ERR_OPEN_FILE2", 
				"NOT_EQUAL_SIZE_FILES", 
				"PACKETS_DIFFER", 
				"MEM_ERROR", 
				"SEEK_ERROR1", 
				"SEEK_ERROR2"
};

/* strings used to indicate each test condition during their run and validation*/
static XUCHAR TEST_STATUS_str_arr[][25] = {"Not_Chosen",
	"Chosen",
	"Running",
	"Run_Failed",
	"Run_Completed",
	"Validating",
	"Validation_Passed",
	"Validation_Failed"	
};

static XUCHAR TEST_STATUS_arr[TEST_SET_TABLE_MAXSIZE]; /*holds current status for each test*/

static void	*RaspAutoWaitStepSem = NULL; /* this semaphore is used for the wait step, to know if there are still some record steps running*/
/* this is the amount of recordings currently running, should be increased by each new recording, and decrease once the recording is terminated.
    once there are 0 recordings RaspAutoWaitStepSem should be released, so waitStep can end.
   when checking and altering RaspAutoRecordStepsRunning, you should enter critical section.*/
static XLONG RaspAutoRecordStepsRunning; 
static void	*RaspAutoRecordStepsRunningSem = NULL; /* used to protect above variable*/

#define tunerXcon_arr_size (10)
static XCONNECTION tunerXcon_arr[tunerXcon_arr_size]; /* stores the xconnections used by tuners, NOTE: not faced yet with big tuner numbers, if there will be - must change this to a stack*/
/* for each used tuner - put its recording xconnection, or -1 if it is not used*/

static char RaspAutoMsgNumber2String[][40]={
	"RASP_AUTO_INVALID_MESSAGE",
	"RASP_AUTO_INIT_MESSAGE",
	"RASP_AUTO_START_TEST_MESSAGE",
	"RASP_AUTO_START_VALIDATION_MESSAGE",
	"RASP_AUTO_STOP_MESSAGE",
	"RASP_AUTO_FINISH_MESSAGE"
};

#ifndef FALSE
#define FALSE (0)
#endif
#ifndef TRUE
#define TRUE (1)
#endif

static XULONG	RaspAutoRunTestSetTaskHandle;
static XBOOL 	is_Running_RaspAutoRunTestSetTask = FALSE; /* this is TRUE while the task is processing some job*/
static XBOOL 	is_Created_RaspAutoRunTestSetTask = FALSE; /* this is set to TRUE once the RaspAutoRunTestSetTask is created, so this task will be created only once*/

static void			*RaspAutoRunTestSetTaskSem; /* this semaphore is used to signalize the task that it can start processing current request*/



static RaspAutoRunTestSetTaskParametersT RaspAutoRunTestSetTaskParameters; 


/* ------------------------------------------------------------------local functions: -----------------------------------------------------------------*/


static XSTATUS RaspAutoRecordStep(TEST_TABLE_STRUCT* test_table);
static XSTATUS RaspAutoSetSetRaspTestParams(TEST_TABLE_STRUCT     *test_table,
											RASP_RECORD_OBJECT    *object,
											XL_STREAM_CONFIG      *streamConfig,
											XH_PROGRAM_DESCRIPTOR *xhProgramDescriptor);
											
static XSTATUS RaspAutoCreateResultsPath(const char* dirName);

static XSTATUS RaspAutoOpenSupportFiles(TEST_TABLE_STRUCT     *test_table,
										RASP_RECORD_OBJECT    *object);
										
// assumes DB was already opened, fills the TEST_TABLE_STRUCT with pids from the pids and endidng condition table.
static XSTATUS RaspAutoLoadPids(HFL_DataMgr_DBHandleT phDataBase,/*[in] */
								HFL_DataMgr_TblNameT strPidsTableName,/*[in] */
								HFL_DataMgr_TblNameT strEndingConditionTableName,/*[in] */
								TEST_TABLE_STRUCT *test_table/*[out]*/);
								
static XSTATUS RaspAutoCleanTestTable(TEST_TABLE_STRUCT     *test_table);

static XSTATUS RaspAutoLoadXsettings(HFL_DataMgr_DBHandleT stbsettingsDBhandle,/*[in] */
									 HFL_DataMgr_DBHandleT userDBhandle,/*[in] */
									 int XsettingsIndex,/*[in] */
									 TEST_TABLE_STRUCT *test_table/*[out]*/);
									 
static XSTATUS RaspAutoValidateTest(HFL_DataMgr_TblNameT 	testTableName /*which test to validate*/,
									XUCHAR* 				ResultsBasePath/*where results of test were  stored*/,
									HFL_DataMgr_DBHandleT   testDbhandle/*here all tests tables reside*/);	
									
static XSTATUS RaspAutoRunTest( HFL_DataMgr_TblNameT 	testTableName /*which test to run*/, 
								XUCHAR* 				ResultsBasePath/*where results of test will be stored*/,
								HFL_DataMgr_DBHandleT   testDbhandle/*here all tests tables reside*/,
								HFL_DataMgr_DBHandleT 	stbsettingsDBhandle/*xSettings table*/,
								HFL_DataMgr_DBHandleT 	userDBhandle/*here resides the tuner table*/);	
								
static XSTATUS RaspAutoRunTestSet(	HFL_DataMgr_TblNameT 	testSetTableName /*which set to run*/,
									XUCHAR* 				testSetBasePath/*where results of testset will be stored*/,
									HFL_DataMgr_DBHandleT   testDbhandle/*here all tests tables reside*/,
									HFL_DataMgr_DBHandleT 	stbsettingsDBhandle/*xSettings table*/,
									HFL_DataMgr_DBHandleT 	userDBhandle/*here resides the tuner table*/,
									XUCHAR*					testsMask/*a bit mask of size TEST_SET_TABLE_MAXSIZE, each bit=1 signifies that this test should be processed */,
									XUCHAR 					action/*=1 means only run the selected tests, =2 means only validate, =3 means run and after all done validate*/);
									
static XSTATUS RaspAutomationInit(	/*[in,out]*/int *pIsParcerInit,  /* if I already called the parcer init*/
									/*[in,out]*/int *pIsDMInit, 		 /* if I already loaded and opened DM tables*/
									/*[in,out]*/RaspAutoDBs *pDBs);		 /* holds all erlevant DBs*/	

static XSTATUS RaspAutomationFinish(/*[in,out]*/int *pIsDMInit,	 		/* if I already loaded and opened DM tables*/
									/*[in,out]*/   RaspAutoDBs *pDBs);	/* holds all erlevant DBs*/	

static XSTATUS RaspAutoRunTestSetTask(void);


static XSTATUS RaspAutoRunTestSetTask_SetParameters(/*[in]*/HFL_DataMgr_TblNameT 	testSetTableName /*which set to run*/,
													/*[in]*/XUCHAR					*testSetBasePath/*where results of testset will be stored*/,
													/*[in]*/RaspAutoDBs 			*pDBs,
													/*[in]*/XUCHAR 				action,
													/*[in]*/XUCHAR					*mask);
													
static int isDoTest(XULONG testNumber, XUCHAR* mask);	

static XSTATUS isFile(XUCHAR *fileName,int type);

static COMPARE_RESULT binary_comp(	XUCHAR *file1, XULONG offset1, /*name of first file, and offset of where start reading it*/
									XUCHAR *file2, XULONG offset2, /*name of second file, and offset of where start reading it*/
									XULONG packet_size,				/*packet size to be examined*/
									ByteBit *byteBitArray,			/*array that tells which byte:bit to disregard when comparing packets*/
									XULONG byteBitArraySize			/*size of the byteBitArray*/);

static int equal(char* pack1, char* pack2, unsigned int* err_byte, char* mask_packet, XULONG packet_size);
	
static void print_packet(char* pack1, int nbytes);
	
static XSTATUS RaspAutoAbortAllRecordings(void);										
									
/* ==============================interface functions ==========================================================*/

XSTATUS RaspAutoParser(XUCHAR *data, XULONG command)
{
	static RaspAutoDBs DBs;
	static int IsParcerInit = FALSE;
	static int IsDMInit = FALSE;
	HFL_ResultT  status;
	
	RASP_AUTO_START_TEST_MESSAGE_struct *pStartMsg; 
	
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoParser(command=%d=%s) start",command,RaspAutoMsgNumber2String[command]);
	
	/*Disables prints of DebugManager !!!*/
	set_DebugMgr_Print(0);
	
	/* create the task that performs the automation once */
	if(is_Created_RaspAutoRunTestSetTask == FALSE){
		is_Created_RaspAutoRunTestSetTask = TRUE;
		X_NDS_OS_CreateSemaphore (&RaspAutoRunTestSetTaskSem, 0); /* initialyzed as taken*/
		if(X_NDS_OS_CreateProcess("RaspAutoRunTestSetTask",
									(X_NDS_OS_MAIN_FUNCTION*)RaspAutoRunTestSetTask,
									RASP_AUTO_TASK_PRIORITY,
									RASP_AUTO_TASK_STACK_SIZE,
									RASP_AUTO_TASK_QUEUE_SIZE,
									RASP_AUTO_TASK_QUEUE_ITEM_SIZE,
									&RaspAutoRunTestSetTaskHandle) != X_NDS_OS_STATUS_OK)
			{
				is_Created_RaspAutoRunTestSetTask = FALSE;
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoParser() X_NDS_OS_CreateProcess RaspAutoRunTestSetTask failed!!!");
				return X_OK;
			}
	
	}
	
	switch(command){
		case RASP_AUTO_INIT_MESSAGE:
			if(is_Running_RaspAutoRunTestSetTask == TRUE){
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoParser() RaspAutoRunTestSetTask already running");
				break;
			}
			RaspAutomationInit(&IsParcerInit,&IsDMInit,&DBs);
			break;
			
		case RASP_AUTO_START_TEST_MESSAGE:
			if(is_Running_RaspAutoRunTestSetTask == TRUE){
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoParser() RaspAutoRunTestSetTask already running");
				break;
			}
			
			is_Running_RaspAutoRunTestSetTask = TRUE;
			if(X_OK != RaspAutomationInit(&IsParcerInit,&IsDMInit,&DBs)){
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoParser() RaspAutomationInit() failed");
				is_Running_RaspAutoRunTestSetTask = FALSE;
				break;
			}			
			pStartMsg = (RASP_AUTO_START_TEST_MESSAGE_struct*)data; /* so we access data easily*/					
			RaspAutoRunTestSetTask_SetParameters(pStartMsg->testSetTableName,pStartMsg->path,&DBs,pStartMsg->action,pStartMsg->mask);
			
			/*send message to the task to start working, after the task is done it will set the "is_Running_RaspAutoRunTestSetTask = FALSE"*/
			X_NDS_OS_ReleaseSemaphore(RaspAutoRunTestSetTaskSem);			
		/*	
			if(X_NDS_OS_CreateProcess("RaspAutoRunTestSetTask",
								(X_NDS_OS_MAIN_FUNCTION*)RaspAutoRunTestSetTask,
								RASP_AUTO_TASK_PRIORITY,
								RASP_AUTO_TASK_STACK_SIZE,
								RASP_AUTO_TASK_QUEUE_SIZE,
								RASP_AUTO_TASK_QUEUE_ITEM_SIZE,
								&RaspAutoRunTestSetTaskHandle) != X_NDS_OS_STATUS_OK)
			{
				is_Running_RaspAutoRunTestSetTask = FALSE;
		        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoParser() X_NDS_OS_CreateProcess RaspAutoRunTestSetTask failed!!!");
			}*/
			break;
			
		case RASP_AUTO_STOP_MESSAGE:
			/* RaspAutomationInit(&IsParcerInit,&IsDMInit,&DBs); */
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoParser() aborting tests ...");
			RaspAutoRunTestSetTaskParameters.isAborting = 1; /* going to abort the testing/validation process*/
			RaspAutoAbortAllRecordings(); /* also try to close here, in the case that automation is currently stuck in wait step*/
			break;
			
		case RASP_AUTO_FINISH_MESSAGE:
			RaspAutomationFinish(&IsDMInit,&DBs);
			break;
			
		default:
			break;
	}
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoParser() end");
	return X_OK;
}

/* send abort messages to all currently running recordings */
static XSTATUS RaspAutoAbortAllRecordings(void)
{
	XULONG i;
	XUCHAR data[8];
	
	for(i=0; i<tunerXcon_arr_size;i++){
		if(tunerXcon_arr[i]  != -1){
			memcpy(&data[0],&i,4);
			memcpy(&data[4],&(tunerXcon_arr[i]),4);
			RaspParserStop(data);	
		}
	}
	return X_OK;
}

/* Init the variables and semaphores */
XSTATUS RaspAutoRecCountInit(void)
{

	int i;
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountInit() start");
	if(NULL != RaspAutoWaitStepSem || NULL !=RaspAutoRecordStepsRunningSem){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountInit() failed - already called once before");
		return X_ERROR;
	}
	
	X_NDS_OS_CreateSemaphore (&RaspAutoWaitStepSem, 1); /* when this semaphore is not locked, the wait step of rasp automation can proceed as no recordings take place */
	X_NDS_OS_CreateSemaphore (&RaspAutoRecordStepsRunningSem, 1);
	RaspAutoRecordStepsRunning=0;
	
	/* mark all tuners as using xconnnection -1, thats not a valid Xconnection*/
	for(i=0; i<tunerXcon_arr_size;i++){
		tunerXcon_arr[i] = -1;
	}
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountInit() end");
	return X_OK;
}
/* After successful start of recording, call this function to count in the recording*/
XSTATUS RaspAutoRecCountIncrease(XCONNECTION xConnection, XULONG tunerNumber)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountIncrease() start");
	
	X_NDS_OS_RequestSemaphore(RaspAutoRecordStepsRunningSem);
	
	/* now request the RaspAutoRecordStepsRunning and incriese the recording count*/
	if(RaspAutoRecordStepsRunning==0){
		X_NDS_OS_RequestSemaphore(RaspAutoWaitStepSem);
	}
	
	RaspAutoRecordStepsRunning++;
	
	if(tunerNumber < tunerXcon_arr_size)
		tunerXcon_arr[tunerNumber] = xConnection;
	else
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PIPE, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountIncrease(), tuner %d will not be tracked for abort!",tunerNumber);
		
	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountIncrease(),  RaspAutoRecordStepsRunning=%d", RaspAutoRecordStepsRunning);
	X_NDS_OS_ReleaseSemaphore(RaspAutoRecordStepsRunningSem);
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountIncrease() end");
	return X_OK;
}

/* After successful stop of recording, call this function to count out the recording*/
XSTATUS RaspAutoRecCountDecriese(XCONNECTION xConnection, XULONG tunerNumber)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountDecriese() start");

	/* this addition is to support the wait step command of rasp automation. we count the amount of active recordings, when there are no recordings left we release the wait step.*/
	X_NDS_OS_RequestSemaphore(RaspAutoRecordStepsRunningSem);
	
	/*now request the RaspAutoRecordStepsRunning and decriese the recording count*/
	RaspAutoRecordStepsRunning--;
	
	if(tunerNumber < tunerXcon_arr_size)
		tunerXcon_arr[tunerNumber] = -1; /* not used again*/
	else
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PIPE, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountDecriese(), tuner %d was not tracked not for abort!",tunerNumber);
		
	
	/* issue a warning in this case, and fix situation*/
	if(RaspAutoRecordStepsRunning<0){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountDecriese() called more times than RaspAutoRecCountIncrease. Balance=%d (will be fixed now)", RaspAutoRecordStepsRunning);
		RaspAutoRecordStepsRunning=0;
		/*return X_ERROR;*/
	}else if(RaspAutoRecordStepsRunning==0){
		X_NDS_OS_ReleaseSemaphore(RaspAutoWaitStepSem);
	}
	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountDecriese(),  RaspAutoRecordStepsRunning=%d", RaspAutoRecordStepsRunning);
	X_NDS_OS_ReleaseSemaphore(RaspAutoRecordStepsRunningSem);
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountDecriese() end");
	return X_OK;
}

/* Waits till no recordings are running*/
XSTATUS RaspAutoRecCountWait(void)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountWait() start");
	X_NDS_OS_RequestSemaphore(RaspAutoWaitStepSem); /* if I'm able to pass this, then no recordings are running*/
	X_NDS_OS_ReleaseSemaphore(RaspAutoWaitStepSem);	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountWait() end");
	
	return X_OK;
}

/* Gets the amount of currently running recordings*/
XSTATUS RaspAutoRecCountGet(/* out */ XLONG *numberOfRecordsRunningNow)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountGet() start");
	X_NDS_OS_RequestSemaphore(RaspAutoRecordStepsRunningSem);
	
	*numberOfRecordsRunningNow = RaspAutoRecordStepsRunning;
	
	X_NDS_OS_ReleaseSemaphore(RaspAutoRecordStepsRunningSem);
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecCountGet(*numberOfRecordsRunningNow=%d) end",*numberOfRecordsRunningNow);
	return X_OK;
}



/*=========================================== private functions ===============================================================================*/
/*call this function before executing RaspAutoRunTestSetTask in separate task
   it copies all parameter to a file global variable.
*/
static XSTATUS RaspAutoRunTestSetTask_SetParameters(/*[in]*/HFL_DataMgr_TblNameT 	testSetTableName /*which set to run*/,
													/*[in]*/XUCHAR					*testSetBasePath/*where results of testset will be stored*/,
													/*[in]*/RaspAutoDBs 			*pDBs,
													/*[in]*/XUCHAR 				action,
													/*[in]*/XUCHAR					*mask)
{

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSetTask_SetParameters() start");
	
	strncpy(RaspAutoRunTestSetTaskParameters.testSetTableName,testSetTableName,TableNameLen);
	strncpy((char*)RaspAutoRunTestSetTaskParameters.testSetBasePath,(const char*)testSetBasePath,ResultsPathLENGTH);
	
	RaspAutoRunTestSetTaskParameters.testDBhandle = 		pDBs->testDBhandle;
	RaspAutoRunTestSetTaskParameters.stbsettingsDBhandle = 	pDBs->stbsettingsDBhandle;
	RaspAutoRunTestSetTaskParameters.userDBhandle = 		pDBs->userDBhandle;
	
	RaspAutoRunTestSetTaskParameters.action = action;
	memcpy(RaspAutoRunTestSetTaskParameters.mask,mask,TEST_SET_TABLE_MAXSIZE/8);
	
	RaspAutoRunTestSetTaskParameters.isAborting = 0; /* abort commands parced from now on, will be able to stop this testing/validation*/
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSetTask_SetParameters() end");
	return X_OK;
}
/* this function runs RaspAutoRunTestSet, it should be called in its own thread, parameters should be provided through the RaspAutoRunTestSetTask_SetParameters()*/
static XSTATUS RaspAutoRunTestSetTask(void)
{
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSetTask() start");
	/* this runs in infinite loop each time it is fed with parameters, then RaspAutoRunTestSetTaskSem released and the task xcan process them, new parameters are given only after is_Running_RaspAutoRunTestSetTask set to FALSE*/
	while(1){
		X_NDS_OS_RequestSemaphore(RaspAutoRunTestSetTaskSem);
		
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSetTask() processing message ... ");
		
		
		if(X_OK != RaspAutoRunTestSet(RaspAutoRunTestSetTaskParameters.testSetTableName, 
									   RaspAutoRunTestSetTaskParameters.testSetBasePath,
									   RaspAutoRunTestSetTaskParameters.testDBhandle,
									   RaspAutoRunTestSetTaskParameters.stbsettingsDBhandle,
									   RaspAutoRunTestSetTaskParameters.userDBhandle,
									   RaspAutoRunTestSetTaskParameters.mask,
									   RaspAutoRunTestSetTaskParameters.action))
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSetTask()Test Set execution Failed");
		}
		
		
		
		is_Running_RaspAutoRunTestSetTask = FALSE;
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSetTask() done processing message");
	}
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSetTask() end"); /* this should never happen*/
}

/*validate that  file can be opened, returns X_OK on success, type=1 for data, type=2 for stream*/
static XSTATUS isFile(XUCHAR *fileName,int type)
{
	xtvfsFile		  fileHandle;
	XLONG					mode;
	XI64					null64;
	XTVFSSTATUS				fsStatus;
	long len;
	
	if(fileName == NULL || (type!=1 && type!=2))
		return X_ERROR;
		
	len =  strlen((char*)fileName);
	XI64SetLong(&null64, 0, 0);
	if(type==1 && !(len >= 5 && (!strcmp(".STR",(char*)&(fileName[len-4])) ||!strcmp(".str",(char*)&(fileName[len-4])) ))){
		mode = XFS_MODE_READ + XFS_MODE_DFS + XFS_MODE_RD_ONLY;
	}else if(type==2 && len >= 5 && (!strcmp(".STR",(char*)&(fileName[len-4])) ||!strcmp(".str",(char*)&(fileName[len-4])) )){
		mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;
	}else{
		return X_ERROR;
	}
	
	fsStatus = XFS_Open((char*)fileName, mode, &null64, &fileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
		return X_ERROR;
	}
	
	XTVFS_Close(fileHandle);
	return X_OK;
}

/* inits the parcer and loads the DM tables - performs that only once*/
/*should be called upon RASP_AUTO_INIT_MESSAGE*/
/*for a parameter that it is false the initalization will be done*/
static XSTATUS RaspAutomationInit(	/*[in,out]*/int *pIsParcerInit,  /* if I already called the parcer init*/
									/*[in,out]*/int *pIsDMInit, 		 /* if I already loaded and opened DM tables*/
									/*[in,out]*/RaspAutoDBs *pDBs)		 /* holds all erlevant DBs*/
{   
	XSTATUS status;
	
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit(*pIsParcerInit=%d,*pIsDMInit=%d) start",(pIsParcerInit!=NULL)?(*pIsParcerInit):(-1),(pIsDMInit!=NULL)?(*pIsDMInit):(-1));

	/* Init the RASP parcer, if havent done so yet*/
	if(FALSE == *pIsParcerInit){ 
		status = RaspAutoParserInit();
		if(X_OK != status){
			return status;
		}
		*pIsParcerInit = TRUE;
		
	}else{ /* i want the tables to be reloaded each init, so i free them now, and then reload them*/
		RaspAutomationFinish(pIsDMInit,pDBs);
	}
	
	/* load all the DB'd and open them,  if havent done so yet*/
	if(FALSE == *pIsDMInit){ 
	
		/* first lets check that the DB files do exsist on the HD*/
		if(X_OK != isFile((XUCHAR*)"A:\\testDB.TXT",1) || X_OK != isFile((XUCHAR*)"A:\\stbDB.TXT",1) || X_OK != isFile((XUCHAR*)"A:\\userDB.TXT",1))
		{
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() cant find A:\\testDB.TXT or A:\\stbDB.TXT or A:\\userDB.TXT");
			*pIsDMInit = FALSE;
			return X_ERROR;
		}

		status = HFL_DataMgr_Init(eDMAM_Dynamic_Allocation ,eDMST_Mem_Volatile);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() failed to init DM");
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		
		status = HFL_DataMgrScriptLoader_LoadTablesToDataMgr_FromFile("A:\\testDB.TXT");
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() failed to load A:\\testDB.TXT");
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		status = HFL_DataMgrScriptLoader_LoadTablesToDataMgr_FromFile("A:\\stbDB.TXT");
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() failed to load A:\\stbDB.TXT");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		status = HFL_DataMgrScriptLoader_LoadTablesToDataMgr_FromFile("A:\\userDB.TXT");
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() failed to load A:\\userDB.TXT");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		
		/*open db*/
		status = HFL_DataMgr_OpenDB("testDB", &(pDBs->testDBhandle), eDMOR_Open_Read_Write);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() failed to open testDB");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		
		status = HFL_DataMgr_OpenDB("stbDB", &(pDBs->stbsettingsDBhandle), eDMOR_Open_Read_Write);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() failed to open stbDB");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		
		status = HFL_DataMgr_OpenDB("userDB", &(pDBs->userDBhandle), eDMOR_Open_Read_Write);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() failed to open userDB");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
	
	
		*pIsDMInit = TRUE;
	}	
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutomationInit() end");
	return X_OK;
}

/*if input parameter is true then DM is uninitialyzed*/
/*in case of return of X_ERROR this is a fatal error as DM was not closed properly, so dont open it again by calling RaspAutomationInit */
static XSTATUS RaspAutomationFinish(/*[in,out]*/int *pIsDMInit,	 		/* if I already loaded and opened DM tables*/
									/*[in,out]*/   RaspAutoDBs *pDBs)	/* holds all relevant DBs*/
{ 	
	XSTATUS status;
	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutomationFinish(*pIsDMInit=%d) start",(pIsDMInit!=NULL)?(*pIsDMInit):(-1));
	
	/* close tables and terminate DM*/
	if(TRUE == *pIsDMInit){
		/*close DB*/
		status = HFL_DataMgr_CloseDB( pDBs->testDBhandle);	
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationFinish() failed to close testDB");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		status = HFL_DataMgr_CloseDB( pDBs->stbsettingsDBhandle);	
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationFinish() failed to close stbDB");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		status = HFL_DataMgr_CloseDB( pDBs->userDBhandle);	
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationFinish() failed to close userDB");
			HFL_DataMgr_CloseAllDB(1);
			HFL_DataMgr_Term();
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
		status = HFL_DataMgr_Term();
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutomationFinish() failed to terminate DM");
			*pIsDMInit = FALSE;
			return X_ERROR;
		}
	}
	*pIsDMInit = FALSE;
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutomationFinish() end");
	
	return X_OK;
}


/* this struct describes a row read from a testset table */
typedef struct TestSetTableRow_{
	HFL_DataMgr_TblNameT TestTableName;
	XUCHAR TestPath[ResultsPathLENGTH];
}TestSetTableRow;
/* this runs a whole testset*/
/* TBD:
	report status to the GUI, while the test are being run
*/
static XSTATUS RaspAutoRunTestSet(	HFL_DataMgr_TblNameT 	testSetTableName /*which set to run*/,
									XUCHAR* 				testSetBasePath/*where results of testset will be stored*/,
									HFL_DataMgr_DBHandleT   testDbhandle/*here all tests tables reside*/,
									HFL_DataMgr_DBHandleT 	stbsettingsDBhandle/*xSettings table*/,
									HFL_DataMgr_DBHandleT 	userDBhandle/*here resides the tuner table*/,
									XUCHAR*					testsMask/*a bit mask of size TEST_SET_TABLE_MAXSIZE, each bit=1 signifies that this test should be processed */,
									XUCHAR 					action/*=1 means only run the selected tests, =2 means only validate, =3 means run and after all done validate*/)
{

	HFL_DataMgr_TblHandleT 	testSetTableHandle;
	TestSetTableRow			testSetTableRow;
	XUCHAR testPath[ResultsPathLENGTH];
	HFL_ResultT       		status;		
	HFL_DataMgr_RowIndexT 	ixRow; // row index
	uint32_t 				num_of_rowstestSetTable=0; 
	int 					i;	
	XUCHAR TEST_STATUS_arr[TEST_SET_TABLE_MAXSIZE]; /*holds current status for each test, XUCHAR used to save memory instead of TEST_STATUS*/
	/*	
	typedef enum{	Not_Chosen=0, 
				Chosen, 
				Running, 
				Running_Failed, 
				Running_Finished, 
				Validating, 
				Validating_Passed, 
				Validating_Failed, 
	} TEST_STATUS;	
	*/
	
	/* floowing will be counted only during the summary generation*/
	int tests_processed = 0;
	int tests_passed_validation =0;
	int tests_failed_validation =0;
	
	/* define how to read data from table row to my buffer */
	static HFL_DataMgr_BufferFieldT fields[]={
		{ "TestTableName",		eDMFT_Str,   sizeof(HFL_DataMgr_TblNameT),     offsetof(TestSetTableRow,TestTableName)/*offest*/ ,  {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "TestPath",			eDMFT_Str,   sizeof(XUCHAR)*ResultsPathLENGTH, offsetof(TestSetTableRow,TestPath)/*offest*/ ,  		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  }
	};
	HFL_DataMgr_UserBufferT		UserFieldsDef ={
		sizeof(TestSetTableRow),/*buffer size*/
		2,/*fileds in row: pid,events_mask,payloads_mask,*/
		fields/* Pointer to fields array in the row.*/	
	};		
	
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "--- Starting RASP automation ---");
	XDEBUG_FLD_LOG_6_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSet(testSetTableName=%s,testSetBasePath=%s,testDbhandle=0x%x,stbsettingsDBhandle=0x%x,userDBhandle=0x%x,action=%d) start",testSetTableName,testSetBasePath,testDbhandle,stbsettingsDBhandle,userDBhandle,action);
		
	/* first open the test set table */
	if(testSetTableName){
		/* open testSetTableName */
		status = HFL_DataMgr_OpenTable(testDbhandle, testSetTableName,  &testSetTableHandle, UserFieldsDef ,  eDMOR_Open_Read);
		if(!HFL_IS_SUCCESS(status)){ 
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Failed to open %s testSetTable",testSetTableName);
			return X_ERROR;
		}
		
		/* get number of rows form the test set table */
		status = HFL_DataMgr_GetNumRows(testDbhandle, testSetTableHandle,&num_of_rowstestSetTable);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Failed to GetNumRows from %s testSetTable",testSetTableName);
			HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle);	
			return X_ERROR;
		}
	}
	else
	{ /* cant run a test with no testSetTable */
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "no testSetTable: %s, aborting test",testSetTableName);
		return X_ERROR;
	}	
	
	if(num_of_rowstestSetTable>0){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "first byte at mask=0x%x",testsMask[0]);
	}
	
	
	/*init the status of the tests - to chosen and not chosen, this data is only used for reporting in proccom, and to the GUI in the future*/
	for(i=0;  i < TEST_SET_TABLE_MAXSIZE; i++){
		if(i < num_of_rowstestSetTable && isDoTest((XULONG)i,testsMask) == X_OK){
			TEST_STATUS_arr[i] = (XUCHAR)Chosen;	
		}else{
			TEST_STATUS_arr[i] = (XUCHAR)Not_Chosen;	
		}
	}
	
	/*run the selected tests*/
	if(action == 1 || action == 3){
	
		/* loop over the testset table entries and execute each of the tests inside. */
		for(i=0; i < num_of_rowstestSetTable; i++)
		{
			if(RaspAutoRunTestSetTaskParameters.isAborting == 1) /* we are requested to finish testing/validation*/
				break;
				
			/*if this test is not marked for execution skip it*/
			if(isDoTest((XULONG)i,testsMask) != X_OK){
				continue;
			}
			
			/* read row from testSetTable */
			status = HFL_DataMgr_GetSequentialRowNumber(testDbhandle, testSetTableHandle, i/*row number*/, &ixRow); // retrieve the index of i-th row
			if(!HFL_IS_SUCCESS(status)){
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "GetSequentialRowNumber from testSetTableHandle fails");
				HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle);		
				return X_ERROR;
			}
			status = HFL_DataMgr_ReadTableRow(testDbhandle, testSetTableHandle, ixRow, &testSetTableRow);
			if(!HFL_IS_SUCCESS(status)) {
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ReadTableRow %d from testSetTableHandle fails",ixRow);
				HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle);		
				return X_ERROR;
			}	
			/* and now execute that test*/
			
			/*set the staus*/
			TEST_STATUS_arr[i] = (XUCHAR)Running;
			
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "--- Executing Test --- %s",testSetTableRow.TestTableName);
			/* append base path to this specific test's  path	 */
			snprintf((char*)testPath,ResultsPathLENGTH, "%s\\%s",testSetBasePath, testSetTableRow.TestPath);
		
			if(X_OK != RaspAutoRunTest(testSetTableRow.TestTableName, 
									   testPath /*where results of test will be stored*/,
									   testDbhandle/*here all tests tables reside*/,
									   stbsettingsDBhandle/*xSettings table*/,
									   userDBhandle/*here resides the tuner table*/))
			{
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Test: %s failed",testSetTableRow.TestTableName);
				TEST_STATUS_arr[i] = (XUCHAR)Running_Failed;	
			}else{
				TEST_STATUS_arr[i] = (XUCHAR)Running_Finished;
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Test: %s finished",testSetTableRow.TestTableName);
			}
		}
		
		/* lets wait a bit before ending this stage, letting any other processes involved in recording to end */
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*2); /*2 seconds*/
	}
	
	/*validate the selected tests*/
	if(action == 2 || action == 3){
	
		/* loop over the testset table entries and validate each of the tests inside. */
		for(i=0; i < num_of_rowstestSetTable; i++)
		{
			if(RaspAutoRunTestSetTaskParameters.isAborting == 1) /* we are requested to finish testing/validation*/
				break;
				
			/*if this test is not marked for validation  skip it*/
			if(isDoTest((XULONG)i,testsMask) != X_OK){
				continue;
			}
			
			TEST_STATUS_arr[i] = (XUCHAR)Validating;
			
			/* read row from testSetTable */
			status = HFL_DataMgr_GetSequentialRowNumber(testDbhandle, testSetTableHandle, i/*row number*/, &ixRow); // retrieve the index of i-th row
			if(!HFL_IS_SUCCESS(status)){
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "GetSequentialRowNumber from testSetTableHandle fails");
				HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle);		
				return X_ERROR;
			}
			status = HFL_DataMgr_ReadTableRow(testDbhandle, testSetTableHandle, ixRow, &testSetTableRow);
			if(!HFL_IS_SUCCESS(status)) {
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ReadTableRow %d from testSetTableHandle fails",ixRow);
				HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle);		
				return X_ERROR;
			}	
			/* and now validate that test */
			
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "--- Validating Test --- %s",testSetTableRow.TestTableName);
			/* append base path to this specific test's  path	 */
			snprintf((char*)testPath,ResultsPathLENGTH, "%s\\%s",testSetBasePath, testSetTableRow.TestPath);
						
			if(X_OK != RaspAutoValidateTest(testSetTableRow.TestTableName/*which test to validate*/, 
										    testPath /*where results of test were  stored*/,
										    testDbhandle/*here all tests tables reside*/))
			{
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Test Validation: %s failed",testSetTableRow.TestTableName);
				TEST_STATUS_arr[i] = (XUCHAR)Validating_Failed;
				tests_failed_validation++;
			}else{
				TEST_STATUS_arr[i] = (XUCHAR)Validating_Passed;
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Test Validation: %s passed",testSetTableRow.TestTableName);
				tests_passed_validation++;
			}
		}
	}
		
	/*print the status of all tests:*/
	if(RaspAutoRunTestSetTaskParameters.isAborting == 1){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Test Summary: aborted!");
	}else{
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Test Summary: completed!");
	}

	if(action == 1){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Tests were run only");
	}else if(action == 2){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Tests were validated only");
	}else if(action == 3){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Tests were run and validated" );
	}else{
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "No tests were done");
	}
	

	for(i=0; i < num_of_rowstestSetTable; i++){
		/* read row from testSetTable  */
		status = HFL_DataMgr_GetSequentialRowNumber(testDbhandle, testSetTableHandle, i/*row number*/, &ixRow); // retrieve the index of i-th row
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "GetSequentialRowNumber from testSetTableHandle fails");
			HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle);		
			return X_ERROR;
		}
		status = HFL_DataMgr_ReadTableRow(testDbhandle, testSetTableHandle, ixRow, &testSetTableRow);
		if(!HFL_IS_SUCCESS(status)) {
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "ReadTableRow %d from testSetTableHandle fails",ixRow);
			HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle);		
			return X_ERROR;
		}
		
		XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "test %s - %s",testSetTableRow.TestTableName,TEST_STATUS_str_arr[TEST_STATUS_arr[i]]);
		
		/* count only the test we did something with them*/
		if(TEST_STATUS_arr[i] !=Not_Chosen && TEST_STATUS_arr[i]!=Chosen){
			tests_processed++;
		}
	}
	
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Total:");
	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Tests processed: %d",tests_processed);
	
	if(action == 2 || action == 3){
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Tests that passed validation: %d",tests_passed_validation);
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Tests that failed validation: %d",tests_failed_validation);
	}
	
	/* close test table */
	if(!HFL_IS_SUCCESS(HFL_DataMgr_CloseTable(testDbhandle, testSetTableHandle))){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "failed to close testSetTable");
		return X_ERROR;
	}
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTestSet() end");
	return X_OK;
}


/* this struct describes a row that read from a test table*/
typedef struct TestTableRow_{
	XUCHAR expectedResultsPath[ResultsPathLENGTH];
	XUCHAR expectedF2P_File_Name[FileNameLENGTH];
	XUCHAR expectedELU_File_Name[FileNameLENGTH];
	XUCHAR expectedPLU_File_Name[FileNameLENGTH];
	XUCHAR expectedCLU_File_Name[FileNameLENGTH];		
	XUCHAR stepType[StepTypeLength];
	XUCHAR resultsPath[ResultsPathLENGTH];
	XULONG xSettingsIndex;
	HFL_DataMgr_TblNameT pidsTableName;
	HFL_DataMgr_TblNameT endCondTableName;
	XUCHAR corruptWith;
	XUCHAR corruptOffset;
	XUCHAR F2P_File_Name[FileNameLENGTH];
	XUCHAR ELU_File_Name[FileNameLENGTH];
	XUCHAR PLU_File_Name[FileNameLENGTH];
	XUCHAR CLU_File_Name[FileNameLENGTH];
	XUCHAR printEventsToLog;
	XUCHAR printTicksToLog;
}TestTableRow;

/* Validates one Rasp test results, using the data from the test table, and the data previously stored by the test return X_OK if validation passed*/
static XSTATUS RaspAutoValidateTest(HFL_DataMgr_TblNameT 	testTableName /*which test to validate*/,
									XUCHAR* 				ResultsBasePath/*where results of test were  stored*/,
									HFL_DataMgr_DBHandleT   testDbhandle/*here all tests tables reside*/)
{
	HFL_DataMgr_TblHandleT 	testTableHandle;
	TestTableRow			testTableRow;
	HFL_ResultT       		status;		
	HFL_DataMgr_RowIndexT 	ixRow; /* row index */
	uint32_t 				num_of_rowstestTable=0; 
	int 					i;
	int eluByteBitArraySize;
	
	XCHAR                   fileName[ResultsPathLENGTH+FileNameLENGTH];
	XCHAR                   expectedfileName[ResultsPathLENGTH+FileNameLENGTH];
	
	ByteBit eluByteBitArray[] = {{3,2},
								{6,0},
								{7,0},
								{12,0},
								{13,0},
								{14,0},
								{15,0}}; /* this arrat sets what packets to ignore in elu comapre*/

	COMPARE_RESULT compare_res;
	XUCHAR ResultsPath[ResultsPathLENGTH];
	


	XSTATUS validation_final_result = X_OK;
	
	/* define how to read data from table row to my buffer*/
	static HFL_DataMgr_BufferFieldT fields[]={ 
		{ "expectedResultsPath",	eDMFT_Str,   sizeof(XUCHAR)*ResultsPathLENGTH,offsetof(TestTableRow,expectedResultsPath)/*offest*/ ,	{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedF2P_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedF2P_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedELU_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedELU_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedPLU_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedPLU_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedCLU_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedCLU_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "stepType",				eDMFT_Str,   sizeof(XUCHAR)*StepTypeLength,   offsetof(TestTableRow,stepType)/*offest*/ ,  			{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "resultsPath",			eDMFT_Str,   sizeof(XUCHAR)*ResultsPathLENGTH,offsetof(TestTableRow,resultsPath)/*offest*/ ,  		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "xSettingsIndex",			eDMFT_Int32,   sizeof(XULONG),    				offsetof(TestTableRow,xSettingsIndex)/*offest*/ ,		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "pidsTableName",			eDMFT_Str,   sizeof(HFL_DataMgr_TblNameT),    offsetof(TestTableRow,pidsTableName)/*offest*/ ,  		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "endCondTableName",		eDMFT_Str,   sizeof(HFL_DataMgr_TblNameT),    offsetof(TestTableRow,endCondTableName)/*offest*/ ,    {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "corruptWith",			eDMFT_Int8,   sizeof(XUCHAR),   				offsetof(TestTableRow,corruptWith)/*offest*/ ,  		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "corruptOffset",			eDMFT_Int8,   sizeof(XUCHAR),    				offsetof(TestTableRow,corruptOffset)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "F2P_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,F2P_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "ELU_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,ELU_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "PLU_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,PLU_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "CLU_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,CLU_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "printEventsToLog",		eDMFT_Int8,   sizeof(XUCHAR),    				offsetof(TestTableRow,printEventsToLog)/*offest*/ ,    {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "printTicksToLog",		eDMFT_Int8,   sizeof(XUCHAR),    				offsetof(TestTableRow,printTicksToLog)/*offest*/ ,  	{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  }
	};
	HFL_DataMgr_UserBufferT		UserFieldsDef ={
		sizeof(TestTableRow),/*buffer size*/
		18,/*fileds in row: pid,events_mask,payloads_mask,*/
		fields/* Pointer to fields array in the row.*/	
	};	
	unsigned int check_endian = 1;
	
	eluByteBitArraySize = sizeof(eluByteBitArray) / sizeof(ByteBit);
		/* there is a little exception to this mask, this mask works well if the descriptor in the elu is little endian, if it is big endian we have to switch the {3,2} to be {0,2}*/
	
	if( !((char*)(&check_endian))[0] ) { /* its a big endian system, cause 1 is put on lower addr*/
		eluByteBitArray[0].byte = 0;
	}
	
	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest(testTableName=%s,ResultsBasePath=%s,testDbhandle=0x%x) start",testTableName,ResultsBasePath,testDbhandle);
	//test_table.PidEventPayloadArray = NULL; /* first time init, so if RaspAutoCleanTestTable called, it will not try to free this pointer */
	
		/* first open the testTable, and discover how many steps  defined in it*/
	if(testTableName){
		/* open testTableName*/
		status = HFL_DataMgr_OpenTable(testDbhandle, testTableName,  &testTableHandle, UserFieldsDef ,  eDMOR_Open_Read);
		if(!HFL_IS_SUCCESS(status)){ 
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() Failed to open %s testTable",testTableName);
			return X_ERROR;
		}
		
		/* get number of rows form the test table*/
		status = HFL_DataMgr_GetNumRows(testDbhandle, testTableHandle,&num_of_rowstestTable);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() Failed to GetNumRows from %s testTable",testTableName);
			HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);	
			return X_ERROR;
		}
	}else{ /* cant run a test with no test table */
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() no test table: %s, aborting test",testTableName);
		return X_ERROR;
	}	
	
	/* loop over the test table entries and execute each of the steps. */
	for(i=0; i < num_of_rowstestTable; i++)
	{
		if(RaspAutoRunTestSetTaskParameters.isAborting == 1){ /* we are requested to finish testing/validation*/
			validation_final_result = X_ERROR;
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() aborted");
			break;
		}
			
		/*read row from test table */
		status = HFL_DataMgr_GetSequentialRowNumber(testDbhandle, testTableHandle, i/*row number*/, &ixRow); // retrieve the index of i-th row
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() GetSequentialRowNumber from testTableHandle fails");
			HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);		
			return X_ERROR;
		}
		status = HFL_DataMgr_ReadTableRow(testDbhandle, testTableHandle, ixRow, &testTableRow);
		if(!HFL_IS_SUCCESS(status)) {
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() ReadTableRow %d from testTableHandle fails",ixRow);
			HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);		
			return X_ERROR;
		}	
		/* and now execute that row */

		if(!strcmp("rec",(char*)testTableRow.stepType)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() --- Validating RecStep ---");
			
			/* append base path to this specific test's result path	*/
			snprintf((char*)ResultsPath,ResultsPathLENGTH, "%s\\%s",ResultsBasePath, testTableRow.resultsPath);
			
			/*here build the compare strings for each of the compares and then call the binary comapre fuction*/
			
			/* if elu expected and actual specifyed - then compare them*/
			if(strcmp("",(char*)testTableRow.ELU_File_Name)!=0 && strcmp("",(char*)testTableRow.expectedELU_File_Name)!=0){
			
				snprintf((char*)fileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",ResultsPath, testTableRow.ELU_File_Name);
				snprintf((char*)expectedfileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",testTableRow.expectedResultsPath, testTableRow.expectedELU_File_Name);
				
				compare_res = binary_comp(	(XUCHAR*)expectedfileName, 0,  /*name of first file, and offset of where start reading it*/
											(XUCHAR*)fileName, 0, 			/*name of second file, and offset of where start reading it*/
											20,						/*packet size to be examined*/
											eluByteBitArray,		/*array that tells which byte:bit to disregard when comparing packets*/
											(XULONG)eluByteBitArraySize		/*size of the byteBitArray*/);
				if(compare_res == ALL_OK){
					XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() elu compare pass");
				}else{
					validation_final_result = X_ERROR;
					XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() elu compare fail, err_code=%d,%s",compare_res,COMPARE_RESULT_str_arr[compare_res]);
				}
			}
			/* if plu expected and actual specifyed - then compare them*/
			if(strcmp("",(char*)testTableRow.PLU_File_Name)!=0 && strcmp("",(char*)testTableRow.expectedPLU_File_Name)!=0){
			
				snprintf((char*)fileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",ResultsPath, testTableRow.PLU_File_Name);
				snprintf((char*)expectedfileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",testTableRow.expectedResultsPath, testTableRow.expectedPLU_File_Name);
				
				compare_res = binary_comp(	(XUCHAR*)expectedfileName, 0,/*name of first file, and offset of where start reading it*/
											(XUCHAR*)fileName, 0, 		/*name of second file, and offset of where start reading it*/
											208,				/*packet size to be examined*/
											NULL,				/*array that tells which byte:bit to disregard when comparing packets*/
											0					/*size of the byteBitArray*/);
				if(compare_res == ALL_OK){
					XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() plu compare pass");
				}else{
					validation_final_result = X_ERROR;
					XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() plu compare fail, err_code=%d,%s",compare_res,COMPARE_RESULT_str_arr[compare_res]);
				}
			}
			/* if clu expected and actual specifyed - then compare them*/
			if(strcmp("",(char*)testTableRow.CLU_File_Name)!=0 && strcmp("",(char*)testTableRow.expectedCLU_File_Name)!=0){
			
				snprintf((char*)fileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",ResultsPath, testTableRow.CLU_File_Name);
				snprintf((char*)expectedfileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",testTableRow.expectedResultsPath, testTableRow.expectedCLU_File_Name);
				
				compare_res = binary_comp(	(XUCHAR*)expectedfileName, 0,/*name of first file, and offset of where start reading it*/
											(XUCHAR*)fileName, 0, 		/*name of second file, and offset of where start reading it*/
											208,				/*packet size to be examined*/
											NULL,				/*array that tells which byte:bit to disregard when comparing packets*/
											0					/*size of the byteBitArray*/);
				if(compare_res == ALL_OK){
					XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() clu compare pass");
				}else{
					validation_final_result = X_ERROR;
					XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() clu compare fail, err_code=%d,%s",compare_res,COMPARE_RESULT_str_arr[compare_res]);
				}
			}
			/* if f2p expected and actual specifyed - then compare them*/
			if(strcmp("",(char*)testTableRow.F2P_File_Name)!=0 && strcmp("",(char*)testTableRow.expectedF2P_File_Name)!=0){
			
				snprintf((char*)fileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",ResultsPath, testTableRow.F2P_File_Name);
				snprintf((char*)expectedfileName,ResultsPathLENGTH+FileNameLENGTH, "%s\\%s",testTableRow.expectedResultsPath, testTableRow.expectedF2P_File_Name);
				
				compare_res = binary_comp(	(XUCHAR*)expectedfileName, 0,/*name of first file, and offset of where start reading it*/
											(XUCHAR*)fileName, 0, 		/*name of second file, and offset of where start reading it*/
											/*188*/24064,				/*packet size to be examined*/
											NULL,				/*array that tells which byte:bit to disregard when comparing packets*/
											0					/*size of the byteBitArray*/);
				if(compare_res == ALL_OK){
					XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() f2p compare pass");
				}else{
					validation_final_result = X_ERROR;
					XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() f2p compare fail, err_code=%d,%s",compare_res,COMPARE_RESULT_str_arr[compare_res]);
				}
			}
		}		
	}
	
	/* close test table*/
	if(!HFL_IS_SUCCESS(HFL_DataMgr_CloseTable(testDbhandle, testTableHandle))){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() failed to close %s testTable",testTableName);
		return X_ERROR;
	}
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoValidateTest() end");
	return validation_final_result;
}									

/* Runs one RASP test, using the data from the tables, return X_OK if was able to run sucessfully*/
static XSTATUS RaspAutoRunTest( HFL_DataMgr_TblNameT 	testTableName /*which test to run*/, 
								XUCHAR* 				ResultsBasePath/*where results of test will be stored*/,
								HFL_DataMgr_DBHandleT   testDbhandle/*here all tests tables reside*/,
								HFL_DataMgr_DBHandleT 	stbsettingsDBhandle/*xSettings table*/,
								HFL_DataMgr_DBHandleT 	userDBhandle/*here resides the tuner table*/)
{	
	HFL_DataMgr_TblHandleT 	testTableHandle;
	TEST_TABLE_STRUCT 		test_table;
	TestTableRow			testTableRow;
	HFL_ResultT       		status;		
	HFL_DataMgr_RowIndexT 	ixRow; /* row index */
	uint32_t 				num_of_rowstestTable=0; 
	int 					i;
	
	/* define how to read data from table row to my buffer*/
	static HFL_DataMgr_BufferFieldT fields[]={
		{ "expectedResultsPath",	eDMFT_Str,   sizeof(XUCHAR)*ResultsPathLENGTH,offsetof(TestTableRow,expectedResultsPath)/*offest*/ ,	{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedF2P_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedF2P_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedELU_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedELU_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedPLU_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedPLU_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "expectedCLU_File_Name",	eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,expectedCLU_File_Name)/*offest*/ , {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "stepType",				eDMFT_Str,   sizeof(XUCHAR)*StepTypeLength,   offsetof(TestTableRow,stepType)/*offest*/ ,  			{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "resultsPath",			eDMFT_Str,   sizeof(XUCHAR)*ResultsPathLENGTH,offsetof(TestTableRow,resultsPath)/*offest*/ ,  		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "xSettingsIndex",			eDMFT_Int32,   sizeof(XULONG),    				offsetof(TestTableRow,xSettingsIndex)/*offest*/ ,		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "pidsTableName",			eDMFT_Str,   sizeof(HFL_DataMgr_TblNameT),    offsetof(TestTableRow,pidsTableName)/*offest*/ ,  		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "endCondTableName",		eDMFT_Str,   sizeof(HFL_DataMgr_TblNameT),    offsetof(TestTableRow,endCondTableName)/*offest*/ ,    {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "corruptWith",			eDMFT_Int8,   sizeof(XUCHAR),   				offsetof(TestTableRow,corruptWith)/*offest*/ ,  		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "corruptOffset",			eDMFT_Int8,   sizeof(XUCHAR),    				offsetof(TestTableRow,corruptOffset)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "F2P_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,F2P_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "ELU_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,ELU_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "PLU_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,PLU_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "CLU_File_Name",			eDMFT_Str,   sizeof(XUCHAR)*FileNameLENGTH,   offsetof(TestTableRow,CLU_File_Name)/*offest*/ , 		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "printEventsToLog",		eDMFT_Int8,   sizeof(XUCHAR),    				offsetof(TestTableRow,printEventsToLog)/*offest*/ ,    {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "printTicksToLog",		eDMFT_Int8,   sizeof(XUCHAR),    				offsetof(TestTableRow,printTicksToLog)/*offest*/ ,  	{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  }
	};
	HFL_DataMgr_UserBufferT		UserFieldsDef ={
		sizeof(TestTableRow),/*buffer size*/
		18,/*fileds in row: pid,events_mask,payloads_mask,*/
		fields/* Pointer to fields array in the row.*/	
	};	
	
	XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest(testTableName=%s,ResultsBasePath=%s,testDbhandle=0x%x,stbsettingsDBhandle=0x%x,userDBhandle=0x%x) start",testTableName,ResultsBasePath,testDbhandle,stbsettingsDBhandle,userDBhandle);
	
	test_table.PidEventPayloadArray = NULL; /* first time init, so if RaspAutoCleanTestTable called, it will not try to free this pointer */
	
	/* first open the testTable, and discover how many steps  defined in it*/
	if(testTableName){
		/* open testTableName*/
		status = HFL_DataMgr_OpenTable(testDbhandle, testTableName,  &testTableHandle, UserFieldsDef ,  eDMOR_Open_Read);
		if(!HFL_IS_SUCCESS(status)){ 
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() Failed to open %s testTable",testTableName);
			return X_ERROR;
		}
		
		/* get number of rows form the test table*/
		status = HFL_DataMgr_GetNumRows(testDbhandle, testTableHandle,&num_of_rowstestTable);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() Failed to GetNumRows from %s testTable",testTableName);
			HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);	
			return X_ERROR;
		}
	}else{ /* cant run a test with no test table */
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() no test table: %s, aborting test",testTableName);
		return X_ERROR;
	}	
	
	/* loop over the test table entries and execute each of the steps. */
	for(i=0; i < num_of_rowstestTable; i++)
	{
		if(RaspAutoRunTestSetTaskParameters.isAborting == 1){ /* we are requested to finish testing/validation*/
			RaspAutoAbortAllRecordings();
			break;
		}
				
		/*read row from test table */
		status = HFL_DataMgr_GetSequentialRowNumber(testDbhandle, testTableHandle, i/*row number*/, &ixRow); // retrieve the index of i-th row
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() GetSequentialRowNumber from testTableHandle fails");
			HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);		
			return X_ERROR;
		}
		status = HFL_DataMgr_ReadTableRow(testDbhandle, testTableHandle, ixRow, &testTableRow);
		if(!HFL_IS_SUCCESS(status)) {
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() ReadTableRow %d from testTableHandle fails",ixRow);
			HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);		
			return X_ERROR;
		}	
		/* and now execute that row */

		if(!strcmp("wait",(char*)testTableRow.stepType)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() --- WaitStep ---");
			/* the purpose of wait step is to wait till all rasp devices are closed, and only then let the test continue to next step*/
			
			RaspAutoRecCountWait();		
			
			continue;
		}
		if(!strcmp("rec",(char*)testTableRow.stepType)){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() --- RecStep ---");
			/* append base path to this specific test's result path	*/
			
			if(strlen((char*)testTableRow.resultsPath)>0){
				snprintf((char*)test_table.ResultsPath,ResultsPathLENGTH, "%s\\%s",ResultsBasePath, testTableRow.resultsPath);
			}else{
				snprintf((char*)test_table.ResultsPath,ResultsPathLENGTH, "%s",ResultsBasePath);
			}
			
			test_table.XSettingsTableIndex = testTableRow.xSettingsIndex;
			test_table.PrintEventsToLog = (1 == testTableRow.printEventsToLog)?XTRUE:XFALSE;
			test_table.PrintTicksToLog = (1 == testTableRow.printTicksToLog)?XTRUE:XFALSE;
			
			test_table.CorruptWith = testTableRow.corruptWith;
			test_table.CorruptOffset = testTableRow.corruptOffset;
			
			strncpy((char*)test_table.F2P_File_Name,(char*)testTableRow.F2P_File_Name,FileNameLENGTH);
			strncpy((char*)test_table.ELU_File_Name,(char*)testTableRow.ELU_File_Name,FileNameLENGTH);
			strncpy((char*)test_table.PLU_File_Name,(char*)testTableRow.PLU_File_Name,FileNameLENGTH);
			strncpy((char*)test_table.CLU_File_Name,(char*)testTableRow.CLU_File_Name,FileNameLENGTH);	
			
			if(X_OK != RaspAutoLoadPids(testDbhandle,testTableRow.pidsTableName,testTableRow.endCondTableName,&test_table) ||	
			   X_OK != RaspAutoLoadXsettings(stbsettingsDBhandle,/*[in] */
											  userDBhandle,/*[in] */
											  test_table.XSettingsTableIndex,/*[in] */
											  &test_table/*[out]*/) )
			{
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() Loading pids and settings for rec step failed");
				RaspAutoCleanTestTable(&test_table);
				HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);
				return X_ERROR;
			}
			if(X_OK != RaspAutoRecordStep(&test_table))
			{
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() RaspAutoRecordStep() failed");
				RaspAutoCleanTestTable(&test_table);
				HFL_DataMgr_CloseTable(testDbhandle, testTableHandle);
				return X_ERROR;
			}
			
			RaspAutoCleanTestTable(&test_table);
		}		
	}
	
	/* close test table*/
	if(!HFL_IS_SUCCESS(HFL_DataMgr_CloseTable(testDbhandle, testTableHandle))){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() failed to close %s testTable",testTableName);
		return X_ERROR;
	}
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() end");
	if(RaspAutoRunTestSetTaskParameters.isAborting == 1){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRunTest() test was aborted");
		return X_ERROR;
	}
	return X_OK;
}

/*---------------------------------------------------------------------------*/
static XSTATUS RaspAutoRecordStep(TEST_TABLE_STRUCT* pTest_table)
/*!<
  \Description: Starts a RASP Target test
  \Parameters:
		pTest_table:		contains all data retrieved from row in the test table, for this specific record step
		be sure to clean the pTest_table !
  \Returns:
		XH_OK if succes to start record step or other if failed
\*---------------------------------------------------------------------------*/
{
	XSTATUS status;
	RASP_RECORD_OBJECT 		object;
	XH_SS_DESCRIPTOR        secScrambling;
	XL_STREAM_CONFIG        streamConfig; 
	XCHAR                   fileName[ResultsPathLENGTH+FileNameLENGTH];
	XH_PROGRAM_DESCRIPTOR	xhProgramDescriptor;
	int isDir; /* used to check if directory created sucessfully*/

	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep(pTest_table=0x%x) start",pTest_table);
	/* this implements the record step of the automation
	    fill pTest_table using additional tables*/
	
	
	/* call rasp parcer init*/
	if(X_OK !=     (status = RaspAutoParserInit())          ){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() RaspAutoParserInit() failed");
		return status;
	}
	
	/* extracts data from pTest_table to object, streamConfig, xhProgramDescriptor*/
	RaspAutoSetSetRaspTestParams(pTest_table,&object,&streamConfig,&xhProgramDescriptor);
	/* Disable Secondary Scramblig*/
	secScrambling.isEnable = 0;	
	
	/* Set filename to record to */
    sprintf((char*)fileName, "%s\\%s", pTest_table->ResultsPath, pTest_table->F2P_File_Name);

	if(RaspAutoCreateResultsPath((char*)pTest_table->ResultsPath) != X_OK){   
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() RaspAutoCreateResultsPath() failed, suspect that path already exsists, lets continue");
	}
	
	if(XTVFS_IsDir((char*)pTest_table->ResultsPath, &isDir)!= X_OK){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() XTVFS_IsDir(%s) failed",pTest_table->ResultsPath);
		return X_ERROR;
	}
	if(TRUE != isDir){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() results dir=%s was NOT created, fail",pTest_table->ResultsPath);
		return X_ERROR;
	}

	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() results dir=%s created",pTest_table->ResultsPath);
	
	
	/* Update the device manager */
    if (DEVMGR_AllocateXcon( object.xConnection, DEVMGR_ACTION_RECORD, &streamConfig, &xhProgramDescriptor) != X_OK)
	{
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() DEVMGR_AllocateXcon(xCon=%d) failed!", object.xConnection);
		return X_ERROR;
	}
	/* configure the recording */
    if(XH_RecordOpen(object.tunerNumber, object.demux, (XUCHAR*)fileName, object.xConnection,secScrambling) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() XH_RecordOpen() failed!");
		if (DEVMGR_FreeXcon( object.xConnection ) != X_OK)	{
            XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() DEVMGR_FreeXcon(xCon=%d) failed!", object.xConnection);
		}
		return X_ERROR;
	}

	/*open elu, clu, plu files and update handles in object*/
	if(X_OK != RaspAutoOpenSupportFiles(pTest_table,&object))
	{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() RaspAutoOpenSupportFiles() failed!");
		return X_ERROR;
	}
	
	/* Start the RASP application*/
	if(RaspTestStart(&object) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() RaspTestStart() failed!");
		return X_ERROR;
	}

	DEVMGR_Display();

	/* After RASP is started, start the recording */
	if(XH_RecordStart(object.xConnection) != X_OK)
	{
        XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() RecordStart() failed!");
		return X_ERROR;
	}
	
	RaspAutoRecCountIncrease(object.xConnection, object.tunerNumber);
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoRecordStep() end");
	return (XSTATUS)(X_OK);
}

/*
	extracts data from pTest_table and inserterts them to structures being used by the rasp test function
	[in] pTest_table
	[out] pObject
	[out] pStreamConfig
	[out] pXhProgramDescriptor
*/
static XSTATUS RaspAutoSetSetRaspTestParams(TEST_TABLE_STRUCT     *pTest_table,
											RASP_RECORD_OBJECT    *pObject,
											XL_STREAM_CONFIG      *pStreamConfig,
											XH_PROGRAM_DESCRIPTOR *pXhProgramDescriptor)
{
	int	i;

	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoSetSetRaspTestParams(pTest_table=0x%x,pObject=0x%x,pStreamConfig=0x%x,pXhProgramDescriptor=0x%x) start",pTest_table,pObject,pStreamConfig,pXhProgramDescriptor);
	
	/* -----------------------   feed data from pTest_table to pObject ---------------------------------------------	*/
	RaspAutoResetObjectData(pObject);

	pObject->tunerNumber = pTest_table->tunerNumber;
	pObject->demux		= pTest_table->demux;
	pObject->xConnection = pTest_table->xConnection;
	
	/* Set the filters */
	if(pTest_table->PidEventPayloadArraySize > MAX_FILTERS){	
		return X_ERROR;
	}
    for(i = 0; i < MAX_FILTERS; i++)
	{
		if(i >= pTest_table->PidEventPayloadArraySize){
			pObject->packetFilters[i].pid = INVALID_PID;
			pObject->packetFilters[i].event_descriptor = 0ul;
			pObject->packetFilters[i].PCR = 0ul;
			pObject->packetFilters[i].reserved			= 0;
			pObject->packetFilters[i].packet_number		= 0ul;
			pObject->packetFilters[i].timer				= 0ul;
		}		
		else {
			pObject->packetFilters[i].event_descriptor	= (XULONG )pTest_table->PidEventPayloadArray[i].event_mask;
			pObject->packetFilters[i].pid				= (XUSHORT)pTest_table->PidEventPayloadArray[i].pid;
			pObject->packetFilters[i].reserved			= 0;
			pObject->packetFilters[i].packet_number		= 0ul;
			pObject->packetFilters[i].timer				= 0ul;
			pObject->packetFilters[i].PCR				= (XULONG )pTest_table->PidEventPayloadArray[i].payload_mask;
		}
	}

    /* get the corruption information*/
	pObject->CorruptOffset	= (XCHAR) pTest_table->CorruptOffset;
	pObject->CorruptDataByte= (XCHAR) pTest_table->CorruptWith;

	pObject->isStopAtLastPacket	= pTest_table->StopAtPacket;
	pObject->isTicksPrint 		= pTest_table->PrintTicksToLog;
	pObject->isDebugPrint 		= pTest_table->PrintEventsToLog;
	pObject->eluFileHandle		= INVALID_FILE_HANDLE;
	pObject->pluFileHandle		= INVALID_FILE_HANDLE;
	pObject->ECMpluFileHandle   = INVALID_FILE_HANDLE;
	pObject->logFileHandle 		= INVALID_FILE_HANDLE;
	pObject->isLastPacketArrived = XFALSE;
    pObject->isEcmRequest        = XFALSE;

#if defined(DSS_PLATFORM)
	pObject->raspMaxPayloadSize  		= DSS_MAX_PAYLOAD_SIZE;
	pObject->raspLastPacket     		= pTest_table->EndingConditionPid;/*DSS_LAST_PACKET_ID;*/

#elif defined(DVB_PLATFORM)
	pObject->raspMaxPayloadSize  		= DVB_MAX_PAYLOAD_SIZE;
	pObject->raspLastPacket     		= pTest_table->EndingConditionPid;/*DVB_LAST_PACKET_ID;*/

#elif defined(A3_PLATFORM)
    if(pStreamConfig->transport != XL_TRANSPORT_DSS)
	{
		pObject->raspMaxPayloadSize  		= DVB_MAX_PAYLOAD_SIZE;
		pObject->raspLastPacket     		= pTest_table->EndingConditionPid;/*DVB_LAST_PACKET_ID;*/
	}
	else
	{
		pObject->raspMaxPayloadSize  		= DSS_MAX_PAYLOAD_SIZE;
		pObject->raspLastPacket     			= pTest_table->EndingConditionPid;/*DSS_LAST_PACKET_ID;*/
	}

#else
#error PLATFORM Not Defined (???_PLATFORM) !!!
#endif
/* -----------------------   END feed data from pTest_table to pObject ---------------------------------------------	*/
/* -----------------------   feed data from pTest_table to stream config ---------------------------------------------*/	
	
       // GetStreamData((XUCHAR *)data+offset, pStreamConfig);
		
	pStreamConfig->coding                   = pTest_table->coding;
	pStreamConfig->transport                = pTest_table->transport;
	pStreamConfig->tuningConfig.frequency   = pTest_table->frequency;
	pStreamConfig->tuningConfig.polarity    = pTest_table->polarity;
	pStreamConfig->tuningConfig.FEC         = pTest_table->FEC;
	pStreamConfig->tuningConfig.symbol_rate = pTest_table->symbol_rate;
    pStreamConfig->audioType                = pTest_table->audioType;

/* this are some globals that are set in harmutil.c , not needed i think, as cant find where their values are read.

    if ( pStreamConfig->transport == XL_TRANSPORT_DSS)
    {
        raspMaxPayloadSize = DSS_MAX_PAYLOAD_SIZE;
        raspLastPacket = pTest_table->EndingConditionPid;//DSS_LAST_PACKET_ID;
    }
    else
    {
        raspMaxPayloadSize = DVB_MAX_PAYLOAD_SIZE;
        raspLastPacket = pTest_table->EndingConditionPid;//DVB_LAST_PACKET_ID;
    }
	
* end globals set.
 */
		
/* -----------------------   END feed data from pTest_table to stream config ---------------------------------------------	*/
		
	/* Set pids to record */
	pXhProgramDescriptor->numPids = 0;
	for (i = 0; i < MAX_FILTERS ; i++)
	{
		if(pObject->packetFilters[i].pid == INVALID_PID)
			break;

		/* First initialize the ecmPid field to zero. Add this to ensure that when call XL_RecordOpen this will contain 0 and not garbage despite that it nor really relevant for RASP tests only on BCM platforms */
		pXhProgramDescriptor->pidList[i].ecmPid = 0;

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
		if ( (pObject->packetFilters[i].event_descriptor & ENABLE_ECM_CORRUPTION_FLAG) || 
			(pObject->packetFilters[i].event_descriptor & ENABLE_ECM_ARRIVED_FLAG))
		{
			pXhProgramDescriptor->pidList[i].ecmPid = pObject->packetFilters[i].pid;
		}

		pXhProgramDescriptor->numPids++;
		pXhProgramDescriptor->pidList[i].pid = pObject->packetFilters[i].pid;
		if(pXhProgramDescriptor->pidList[i].pid == pObject->raspLastPacket)
		{
			pXhProgramDescriptor->pidList[i].pidType = XL_PID_TYPE_DATA;
			break;
		}
		else if(i == 0)
		{
			pXhProgramDescriptor->pidList[i].pidType = XL_PID_TYPE_VIDEO;
		}
		else
		{
			pXhProgramDescriptor->pidList[i].pidType = XL_PID_TYPE_AUDIO;
		}
	}
	pXhProgramDescriptor->isScrambled = 0;
	pXhProgramDescriptor->isAppend	= 0;

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoSetSetRaspTestParams() end");
	return X_OK;
}

/* creates a directory dirName
 can create a nested directory like :  a:\aaa\bbb\ccc
 return X_OK if succes or other if failed (fail could be cause the directory exists)
*/
static XSTATUS RaspAutoCreateResultsPath(const char* dirName)
{

	char *path = NULL;
	char *pchar = NULL;
	int len = strlen(dirName)+1;
	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles(dirName=%s) start",dirName);
	
	path = (char*)malloc(len);
	if(path==NULL){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() malloc failed");
		return X_ERROR;
	}
	memcpy((void*)(path),(void*)dirName, len);

	/* create all subdirs of this path */
	pchar=path;
	while(pchar<path+len)
	{
		for(; '\0' != (*pchar)  && '\\' != (*pchar) && '/' != (*pchar) && pchar<path+len; pchar++){}/*lets find the back slash*/
		if(pchar >= path+len){
			free(path); 
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() unexpected error");
			return X_ERROR;
		} /*safety*/
		if('\0' == (*pchar))
		{	
			if(pchar==path){
				free(path); 
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() received an empty dir name, fail");
				return X_ERROR;
			} /* an empty string ??? thats an error !! */
			
			if(XTVFS_MkDir((char*)path) != XTVFS_SUCCEED){
				free(path);
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() could not create most inner subdir ");
				return X_ERROR;
			} /* create directory  */
			free(path);
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() end");
			return X_OK; /* and exit, cause its the innermost subdir to create	 */
		}
		else
		{ /* We currently point to '\\' or '/'    */
			*pchar='\0'; /*temporarely */
			XTVFS_MkDir((char*)path); /* try to create directory  - dont care if failed, cause maybe this part already exists*/
			*pchar='\\'; /* back as it was*/
			pchar++;
		}
	}
	free(path);
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() end");
	return X_OK;	
}

/* open elu, clu, plu files and update handles in pObject */
static XSTATUS RaspAutoOpenSupportFiles(TEST_TABLE_STRUCT     *pTest_table,
										RASP_RECORD_OBJECT    *pObject)
{
	XTVFSSTATUS				fsStatus;	/* status returned from file system function calls*/
	char					fileName[ResultsPathLENGTH+FileNameLENGTH+1]; /* string to hold the full path of the filename to be opened*/
	XI64					null64;
	XLONG					mode;	/*  files opened owerwrite old files*/
	
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles(pTest_table=0x%x,pObject=0x%x) start",pTest_table,pObject);
	
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS+XFS_MODE_TRUNCATE;
	
	XI64SetLong(&null64, 0, 0);
	sprintf(fileName,"%s\\%s", pTest_table->ResultsPath, pTest_table->ELU_File_Name);	
	fsStatus = XFS_Open(fileName, mode, &null64, &pObject->eluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() EluFile:XFS_Open(%s) failed", fileName);
		return X_ERROR;
	}
	
	
	XI64SetLong(&null64, 0, 0);
	sprintf(fileName,"%s\\%s", pTest_table->ResultsPath, pTest_table->PLU_File_Name);
	fsStatus = XFS_Open(fileName, mode, &null64, &pObject->pluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() PluFile:XFS_Open(%s) failed", fileName);
		XTVFS_Close(pObject->eluFileHandle);
		pObject->eluFileHandle = INVALID_FILE_HANDLE;
		return X_ERROR;
	}
	
	
	XI64SetLong(&null64, 0, 0);
	sprintf(fileName,"%s\\%s", pTest_table->ResultsPath, pTest_table->CLU_File_Name);
	fsStatus = XFS_Open(fileName, mode, &null64, &pObject->ECMpluFileHandle);
	if(fsStatus != XTVFS_SUCCEED)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() ECMPluFile:XFS_Open(%s) failed", fileName);
		XTVFS_Close(pObject->eluFileHandle);
		XTVFS_Close(pObject->pluFileHandle);
		pObject->eluFileHandle = INVALID_FILE_HANDLE;
		pObject->pluFileHandle = INVALID_FILE_HANDLE;
		return X_ERROR;
	}
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoOpenSupportFiles() end");
	return X_OK;
}

/* assumes DB was already opened, fills the TEST_TABLE_STRUCT with pids from the pids and endidng condition table.
    if strPidsTableName or strEndingConditionTableName is NULL it skips this table from being loaded, (or =="")
    but it is PREFFERED that you give a dummy empty table (no rows) to be loaded
   can fill up to 32 pids, all of them must be unique. Priority is given to pid from EndingConditionTable over pids from  PidsTable.
   first pid loaded from EndingConditionTable will be accounted as a stop pid for Rasp test, other pids from this table are disregarded.
   Allocates an array of pids inside *test_table, so after *test_table is no longer used you must free using the RaspAutoCleanTestTable() 
*/
static XSTATUS RaspAutoLoadPids(HFL_DataMgr_DBHandleT phDataBase,/*[in] */
								HFL_DataMgr_TblNameT strPidsTableName,/*[in] */
								HFL_DataMgr_TblNameT strEndingConditionTableName,/*[in] */
								TEST_TABLE_STRUCT *test_table/*[out]*/)
{

	HFL_DataMgr_TblHandleT PidsTableHandle;				/* handle to table where pids and their mask we be loaded from*/
	HFL_DataMgr_TblHandleT EndingConditionTableHandle;	/* hnadle to table where we find the ending condition pid and mask (0x1fdd,pcr)*/
	
	/* following 2 flags are used along the function to know if the tables are sucesfully opened */
	XBOOL isOpen_PidsTable = XFALSE;
	XBOOL isOpen_EndingConditionTable = XFALSE;
	
	HFL_DataMgr_RowIndexT ixRow; 	/* row index*/
	HFL_ResultT status;				/* return status of DataManager operation */
	
	int i;							/*used to iterate over the table's rows*/
	
	/*number of pids to read from each table*/
	uint32_t num_of_pidsPidsTable=0; 
	uint32_t num_of_pidsEndingConditionTable=0;
	
	/* define how to read data from table row to my buffer */
	static HFL_DataMgr_BufferFieldT fields[]={ /*note the default illegal 0xffff pid, that is only for safety*/
		{ "pid",           eDMFT_Int16,   sizeof(XUSHORT),   offsetof(RASP_PID_EVENT_PAYLOAD,pid) 		  ,  {eDMMO_Mandatory, eDMMAO_Single_Assign, 0xffff}  },
		{ "events_mask",   eDMFT_Int32,   sizeof(XULONG),    offsetof(RASP_PID_EVENT_PAYLOAD,event_mask)  ,  {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "payloads_mask", eDMFT_Int32,   sizeof(XULONG),    offsetof(RASP_PID_EVENT_PAYLOAD,payload_mask),  {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  }
	};
	HFL_DataMgr_UserBufferT		UserFieldsDef ={
		sizeof(RASP_PID_EVENT_PAYLOAD),	/*buffer size*/
		3,								/*fileds in row: pid,events_mask,payloads_mask,*/
		fields							/* Pointer to fields array in the row.*/	
	};	
	
	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids(phDataBase=0x%x,strPidsTableName=%s,strEndingConditionTableName=%s) start",phDataBase,strPidsTableName,strEndingConditionTableName);
	
	/* first open the PidsTable, and discover how many pids defined in it */
	if(strPidsTableName && strcmp("",strPidsTableName)){
		/*open strPidsTableName */
		status = HFL_DataMgr_OpenTable(phDataBase, strPidsTableName,  &PidsTableHandle, UserFieldsDef ,  eDMOR_Open_Read);
		if(!HFL_IS_SUCCESS(status)){ 
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Failed to open %s PidsTable",strPidsTableName);
			return X_ERROR;
		}
		
		status = HFL_DataMgr_GetNumRows(phDataBase, PidsTableHandle,&num_of_pidsPidsTable);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Failed to GetNumRows from %s PidsTable",strPidsTableName);
			HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);	
			return X_ERROR;
		}
		isOpen_PidsTable = XTRUE;
	}
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Discovered %d in %s table",num_of_pidsPidsTable,strPidsTableName);
	
	/* open the EndingConditionTable, and discover how many pids defined in it, only the first one will be used as the ending condition pid */
	/* all others will be not loaded*/
	if(strEndingConditionTableName && strcmp("",strEndingConditionTableName)){
		/* open strPidsTableName */
		status = HFL_DataMgr_OpenTable(phDataBase, strEndingConditionTableName,  &EndingConditionTableHandle, UserFieldsDef ,  eDMOR_Open_Read);
		if(!HFL_IS_SUCCESS(status)){ 
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Failed to open %s PidsTable",strEndingConditionTableName);
			if(strPidsTableName && strcmp("",strPidsTableName))
				HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);
			return X_ERROR;
		}
		
		status = HFL_DataMgr_GetNumRows(phDataBase, EndingConditionTableHandle, &num_of_pidsEndingConditionTable);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Failed to GetNumRows from %s PidsTable",strEndingConditionTableName);
			if(strPidsTableName && strcmp("",strPidsTableName))
				HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);
			HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle);	
			return X_ERROR;
		}
		isOpen_EndingConditionTable = XTRUE;
	}
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Discovered %d in %s table",num_of_pidsEndingConditionTable,strEndingConditionTableName);
	
	/* decide if stopping packet was defined*/
	if(num_of_pidsEndingConditionTable>0){
		test_table->StopAtPacket=XTRUE;
		num_of_pidsEndingConditionTable=1;
	}else
		test_table->StopAtPacket=XFALSE;
	
	/* except the ending condition pid, all other pids can come from the PidsTable, in total we can fill MAX_FILTERS=32 pids in RASP*/
	num_of_pidsPidsTable = MIN(num_of_pidsPidsTable, MAX_FILTERS - num_of_pidsEndingConditionTable);
	
	/* allocate memory where to load the pids and filters */
	test_table->PidEventPayloadArraySize = num_of_pidsPidsTable + num_of_pidsEndingConditionTable;
	if(0 == test_table->PidEventPayloadArraySize){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() found 0 pids in tables, aborting");
		if(XTRUE == isOpen_PidsTable){ 
			HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);	
		}
		if(XTRUE == isOpen_EndingConditionTable){ 
			HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle);	
		}
		return X_ERROR;
	}
	
	if(test_table->PidEventPayloadArray != NULL){
		free(test_table->PidEventPayloadArray);
		test_table->PidEventPayloadArray = NULL;
	}
		
	test_table->PidEventPayloadArray = (RASP_PID_EVENT_PAYLOAD*)malloc(sizeof(RASP_PID_EVENT_PAYLOAD) * test_table->PidEventPayloadArraySize);
	if(NULL == test_table->PidEventPayloadArray){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() malloc fails");
		if(XTRUE == isOpen_PidsTable){ 
			HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);				
		}
		if(XTRUE == isOpen_EndingConditionTable){ 
			HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle);	
		}
		return X_ERROR;
	}
	
	/* first load regular pids */
	if(num_of_pidsPidsTable>0){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Loading %s pids",strPidsTableName);
	
		/* load the pids from PidsTable */
		for(i=0;i < num_of_pidsPidsTable; i++){
			status = HFL_DataMgr_GetSequentialRowNumber(phDataBase, PidsTableHandle, i/*row number*/, &ixRow); /* retrieve the index of i-th row */
			if(!HFL_IS_SUCCESS(status)){
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() GetSequentialRowNumber from %s fails",strPidsTableName);
				if(XTRUE == isOpen_PidsTable){ 
					HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);				
				}
				if(XTRUE == isOpen_EndingConditionTable){ 
					HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle);	
				}
				return X_ERROR;
			}
			status = HFL_DataMgr_ReadTableRow(phDataBase, PidsTableHandle, ixRow, &((test_table->PidEventPayloadArray)[i]));
			if(!HFL_IS_SUCCESS(status)) {
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() ReadTableRow from %s fails",strPidsTableName);
				if(XTRUE == isOpen_PidsTable){ 
					HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);				
				}
				if(XTRUE == isOpen_EndingConditionTable){ 
					HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle);	
				}
				return X_ERROR;
			}	
		}
	}	
	/* then  load the ending condition pid(s) */
	/* currently only the first pid loaded anyway, but in case we want to load more, following code is ready*/
	if(num_of_pidsEndingConditionTable>0){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() Loading %s pids",strEndingConditionTableName);
	
		for(i=0;i < num_of_pidsEndingConditionTable; i++){
			status = HFL_DataMgr_GetSequentialRowNumber(phDataBase, EndingConditionTableHandle, i/*row number*/, &ixRow); /*retrieve the index of i-th row*/
			if(!HFL_IS_SUCCESS(status)){ 
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() GetSequentialRowNumber from %s fails",strEndingConditionTableName);
				if(XTRUE == isOpen_PidsTable){ 
					HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);				
				}
				if(XTRUE == isOpen_EndingConditionTable){ 
					HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle);	
				}
				return X_ERROR;
			}
				
			status = HFL_DataMgr_ReadTableRow(phDataBase, EndingConditionTableHandle, ixRow, &((test_table->PidEventPayloadArray)[i+num_of_pidsPidsTable]));
			if(!HFL_IS_SUCCESS(status)) {
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() ReadTableRow from %s fails",strEndingConditionTableName);
				if(XTRUE == isOpen_PidsTable){ 
					HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle);				
				}
				if(XTRUE == isOpen_EndingConditionTable){ 
					HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle);	
				}
				return X_ERROR;
			}	
			if(0 == i) /* take the first pid read, as the ending condition pid. */
				test_table->EndingConditionPid = ((test_table->PidEventPayloadArray)[i+num_of_pidsPidsTable]).pid;
		}
	
	}


	/*Close Tables*/
	if(XTRUE == isOpen_PidsTable){
		if(!HFL_IS_SUCCESS(HFL_DataMgr_CloseTable(phDataBase, PidsTableHandle))){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() failed to close %s table",strPidsTableName);
			return X_ERROR;
		}
	}
	if(XTRUE == isOpen_EndingConditionTable){
		if(!HFL_IS_SUCCESS(HFL_DataMgr_CloseTable(phDataBase, EndingConditionTableHandle))){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() failed to close %s table",strEndingConditionTableName);
			return X_ERROR;
		}
	}

	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadPids() end. Loaded %d pids from %s, %d pids from %s",num_of_pidsPidsTable,strPidsTableName,num_of_pidsEndingConditionTable,strEndingConditionTableName);
	return X_OK;
}


/* should be called after succesfull call to RaspAutoLoadPids() in order to free the PidEventPayloadArray which holds the pids temporarely, but after pids are loaded to the rasp test, they dont need to be duplicated here
     returns X_OK if table is cleaned*/
static XSTATUS RaspAutoCleanTestTable(TEST_TABLE_STRUCT     *pTest_table){

	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoCleanTestTable() start");
	
	if(NULL == pTest_table){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoCleanTestTable(pTest_table==NULL)");
		return X_ERROR;
	}
	
	if(NULL != pTest_table->PidEventPayloadArray){
		free(pTest_table->PidEventPayloadArray);
		pTest_table->PidEventPayloadArray = NULL;
	}
	else{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "RaspAutoCleanTestTable() PidEventPayloadArray == NULL, no need to clean");
	}
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoCleanTestTable() end");
	return X_OK;
}


/* these are 2 transition structs in which I'll read the row data from table, and then transfer it to proper place.
 note that DM can't fill part of your buffer as it clears the whole buffer before filling it with data from table */
typedef struct {
	XULONG xConnection;
	XULONG TunerTableIndex;
	XULONG Demux;
	XULONG Decoder;
	XULONG coding;
	XULONG audioType;
}XsettingsTableRow;
typedef struct {
	XULONG tunerNumber;
	XULONG frequency;
	XULONG FEC;
	XULONG symbol_rate;
	XULONG transport;
	XULONG polarity;
}TunerTableRow;
/* private function, Opens 2 Db's, in which there are 2 tables: TunerTable, xSettingsTable
     uses the XsettingsIndex to read the requested row from xSettingsTable, in which we find what row to read from TunerTable. 
     Loads all settings needed to run the Rasp recording from 2 tables, 

     Updates *pTest_table, returns X_OK if all ok, or other if error.
*/
static XSTATUS RaspAutoLoadXsettings(HFL_DataMgr_DBHandleT stbsettingsDBhandle,/*[in] */
									 HFL_DataMgr_DBHandleT userDBhandle,/*[in] */
									 int XsettingsIndex,/*[in] */
									 TEST_TABLE_STRUCT *pTest_table/*[out]*/)
{
	
	HFL_DataMgr_TblHandleT TunerTableHandle;		/* handle to table loaded from the userDB*/
	HFL_DataMgr_TblHandleT xSettingsTableHandle;	/*handle to table loaded from the stbDB*/
	
	HFL_DataMgr_RowIndexT ixRow; 					/* this holds the row id (thats the value that is stored in the DB, we use it to read specifc row*/
	HFL_ResultT status; 							/* return status of DataManager operation	*/						
	XsettingsTableRow xsettings;					/* data is read by DM from the table to this struct*/
	TunerTableRow tunertable;						/* data is read by DM from the table to this struct*/
	
	/* define how to read data from Xsettingstable row to my buffer */
	static HFL_DataMgr_BufferFieldT fieldsXsettings[]={
		{ "xConnection",     eDMFT_Int32,   sizeof(XULONG),   offsetof(XsettingsTableRow,xConnection),  	{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "TunerTableIndex", eDMFT_Int32,   sizeof(XULONG),   offsetof(XsettingsTableRow,TunerTableIndex),  {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "Demux",           eDMFT_Int32,   sizeof(XULONG),   offsetof(XsettingsTableRow,Demux), 			{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "Decoder",         eDMFT_Int32,   sizeof(XULONG),   offsetof(XsettingsTableRow,Decoder),			{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "coding",          eDMFT_Int32,   sizeof(XULONG),   offsetof(XsettingsTableRow,coding),			{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "audioType",       eDMFT_Int32,   sizeof(XULONG),   offsetof(XsettingsTableRow,audioType),		{eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  }
	};
	HFL_DataMgr_UserBufferT		UserFieldsDefXsettings ={
		sizeof(XsettingsTableRow),/*buffer size that I read into*/
		6,/*fileds in row: xConnection, ... */
		fieldsXsettings/* Pointer to fields array in the row.*/	
	};
		
	/* define how to read data from Xsettingstable row to my buffer  */
	static HFL_DataMgr_BufferFieldT fieldsTunerTable[]={
		{ "tuner",     eDMFT_Int32,   sizeof(XULONG),   offsetof(TunerTableRow,tunerNumber), {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "frequency", eDMFT_Int32,   sizeof(XULONG),   offsetof(TunerTableRow,frequency),   {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "fec",       eDMFT_Int32,   sizeof(XULONG),   offsetof(TunerTableRow,FEC),  		 {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "symbolRate",eDMFT_Int32,   sizeof(XULONG),   offsetof(TunerTableRow,symbol_rate), {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "transport", eDMFT_Int32,   sizeof(XULONG),   offsetof(TunerTableRow,transport),   {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  },
		{ "polarity",  eDMFT_Int32,   sizeof(XULONG),   offsetof(TunerTableRow,polarity),  	 {eDMMO_Mandatory, eDMMAO_Single_Assign, 0}  }
	};
	HFL_DataMgr_UserBufferT		UserFieldsDefTunerTable ={
		sizeof(TunerTableRow),/*buffer size*/
		6,/*fileds in row: xConnection, ... */
		fieldsTunerTable/* Pointer to fields array in the row.*/	
	};

	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings(stbsettingsDBhandle=0x%x,userDBhandle=0x%x,XsettingsIndex=%d) start",stbsettingsDBhandle, userDBhandle, XsettingsIndex );
	
	/* open the Xsettings table and read the XsettingsIndex row from it, then close the table. */
	status = HFL_DataMgr_OpenTable(stbsettingsDBhandle, "XsettingsTable",  &xSettingsTableHandle, UserFieldsDefXsettings ,  eDMOR_Open_Read);
	if(!HFL_IS_SUCCESS(status)){ 
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() failed to open XsettingsTable");
		return X_ERROR;
	}
	status = HFL_DataMgr_GetSequentialRowNumber(stbsettingsDBhandle, xSettingsTableHandle, XsettingsIndex/*row number*/, &ixRow); // retrieve the index of XsettingsIndex-th row
	if(!HFL_IS_SUCCESS(status)){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() GetSequentialRowNumber(XsettingsIndex=%d) from XsettingsTable fails",XsettingsIndex);
		HFL_DataMgr_CloseTable(stbsettingsDBhandle, xSettingsTableHandle);		
		return X_ERROR;
	}
	status = HFL_DataMgr_ReadTableRow(stbsettingsDBhandle, xSettingsTableHandle, ixRow, &xsettings);
	if(!HFL_IS_SUCCESS(status)) {
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() ReadTableRow %d from XsettingsTable fails",ixRow);
		HFL_DataMgr_CloseTable(stbsettingsDBhandle, xSettingsTableHandle);		
		return X_ERROR;
	}		
	/*Close Table*/
	if(!HFL_IS_SUCCESS(HFL_DataMgr_CloseTable(stbsettingsDBhandle, xSettingsTableHandle))){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() failed to close XsettingsTable");
		return X_ERROR;
	}
	
	/*move data from buffer to pTest_table*/
	pTest_table->xConnection = xsettings.xConnection;
	pTest_table->demux = xsettings.Demux;
	pTest_table->coding = xsettings.coding;
	pTest_table->audioType = xsettings.audioType;
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() XsettingsTable loaded");	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   xConnection=%d",pTest_table->xConnection);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   demux=%d",pTest_table->demux);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   coding=%d",pTest_table->coding);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   audioType=%d",pTest_table->audioType);	
	
	/* open the tunerTable, and read the TunerTableIndex row from it, then close the table.  */
	
	status = HFL_DataMgr_OpenTable(userDBhandle, "tunerTable",  &TunerTableHandle, UserFieldsDefTunerTable ,  eDMOR_Open_Read);
	if(!HFL_IS_SUCCESS(status)){ 
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() Failed to open tunerTable");
		return X_ERROR;
	}
	status = HFL_DataMgr_GetSequentialRowNumber(userDBhandle, TunerTableHandle, xsettings.TunerTableIndex/*row number*/, &ixRow); // retrieve the index of xsettings.TunerTableIndex-th row
	if(!HFL_IS_SUCCESS(status)){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() GetSequentialRowNumber(TunerTableIndex=%d) from tunerTable fails",xsettings.TunerTableIndex);
		HFL_DataMgr_CloseTable(userDBhandle, TunerTableHandle);		
		return X_ERROR;
	}
	status = HFL_DataMgr_ReadTableRow(userDBhandle, TunerTableHandle, ixRow, &tunertable);
	if(!HFL_IS_SUCCESS(status)) {
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() ReadTableRow %d from tunerTable fails",ixRow);
		HFL_DataMgr_CloseTable(userDBhandle, TunerTableHandle);		
		return X_ERROR;
	}		
	/*Close Table*/
	if(!HFL_IS_SUCCESS(HFL_DataMgr_CloseTable(userDBhandle, TunerTableHandle))){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() failed to close tunerTable");
		return X_ERROR;
	}
	
	/* move data from tunertable row we have read to pTest_table */
	pTest_table->tunerNumber=tunertable.tunerNumber;
	pTest_table->frequency=tunertable.frequency;
	pTest_table->FEC=tunertable.FEC;
	pTest_table->symbol_rate=tunertable.symbol_rate;
	pTest_table->transport=tunertable.transport;
	pTest_table->polarity=tunertable.polarity;
	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() tunerTable loaded");	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   tunerNumber=%d",pTest_table->tunerNumber);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   frequency=%d",pTest_table->frequency);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   FEC=%d",pTest_table->FEC);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   symbol_rate=%d",pTest_table->symbol_rate);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   transport=%d",pTest_table->transport);	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "   polarity=%d",pTest_table->polarity);	
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "RaspAutoLoadXsettings() end");	

	return X_OK;	
}

/*this function tells if  test testNumber from the test set should be done by checking the bit array pointed by mask
	returns X_OK if test marked as should be done - if you ask for test number not present in the mask - return X_ERROR
	mask has constant size of TEST_SET_TABLE_MAXSIZE
	tests are counted from 0
*/	
static int isDoTest(XULONG testNumber, XUCHAR* mask)
{
	if(testNumber > TEST_SET_TABLE_MAXSIZE){
		return X_ERROR;
	}
	// test for specific bit in that mask 
	if(mask[ testNumber / (XULONG)(sizeof(XUCHAR)*8) ] & (XUCHAR)( ((XUCHAR)1) << (XUCHAR)(testNumber % (XULONG)(sizeof(XUCHAR)*8)) )){
		return X_OK;
	}	
	return X_ERROR;
}

/* performs a smaert binary compare on file1 and file2.
    file1 is scannded from offset1, afile2 is scanned from offset2.
    compare is performed packet by packet (of packet_size).
    certain bits,bytes are ignored in the compare, they are specified using the byteBitArray and its length byteBitArraySize
	
    when comparing stream files, please use packet size of 24064. dont use a larger packet size -cause you will get an ERR_NUM_ARGS
    stream files should end with .str extension.
*/
static COMPARE_RESULT binary_comp(	XUCHAR *file1, XULONG offset1, /*name of first file, and offset of where start reading it*/
									XUCHAR *file2, XULONG offset2, /*name of second file, and offset of where start reading it*/
									XULONG packet_size,				/*packet size to be examined*/
									ByteBit *byteBitArray,			/*array that tells which byte:bit to disregard when comparing packets*/
									XULONG byteBitArraySize			/*size of the byteBitArray*/)
									
{
	char* mask_packet=NULL;
	char* pack1=NULL;
	char* pack2=NULL;
	int j;
	int byte_index;
	int bit_index;
	char ch;
	int status = ALL_OK;
	unsigned int err_byte = 0;
	unsigned long i=0;
	XTVFSSTATUS				fsStatus;
	XI64					null64;
	XLONG					mode;	
	xtvfsFile hfile1, hfile2;			/* handle to both files */
	XULONG pos1,pos2;					/* positions in both files*/
	XULONG b_read1, b_read2; 			/* bytes read from files*/
	
	char *v_str=NULL; /* a string used to put a V on error packet*/
	
	char* buff=NULL; /* pack1 and pack2 will point inside this buffer, aligned to 512 adddress, so when we compare .str file, the XTFS_Read will work with DMA, but i must read packets of 24064 and not188*/
	
	XDEBUG_FLD_LOG_7_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "binary_comp(file1=%s,offset1=%d,file2=%s,offset2=%d,packet_size=%d,byteBitArray=0x%x,byteBitArraySize=%d) start",file1,offset1,file2,offset2,packet_size,byteBitArray,byteBitArraySize);

	/*check for bad arguments, NOTE byteBitArray can be a ptr to NULL only if byteBitArraySize=0*/
	if(	file1 == NULL || 
		file2 == NULL || 
		packet_size <=0 || 
		(byteBitArraySize != 0 && byteBitArray == NULL) ||
		packet_size > 24064){
		return ERR_NUM_ARGS;
	}
	
	mask_packet = (char*)malloc(packet_size);
	buff = (char*)malloc(24064*2 + 512);
	
	/*pack1 = (char*)malloc(packet_size);	
	pack2 = (char*)malloc(packet_size);	*/
	pack1 = (char*)(  ((  ( (unsigned long)&(buff[0]) )  >>9)<<9)+512);
	pack2 = pack1 + 24064;
	
	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "binary_comp() buff:0x%x mask_packet:0x%x pack1:0x%x pack2:0x%x",&buff[0],mask_packet,pack1,pack2);
	
	if(mask_packet==NULL || pack1==NULL || pack2==NULL || buff==NULL){
		if(mask_packet) free(mask_packet);
		if(buff) free(buff);
		/*if(pack1) free(pack1);
		if(pack2) free(pack2);*/
		return MEM_ERROR;
	}
	
	/* set the msk - so you know which bits are not compared */
	/*for( j=0; j< packet_size; ++j)
		mask_packet[j] = (char)0xff;
	*/	
	memset(	mask_packet, (char)0xff, packet_size );
	
	for(j=0; j<byteBitArraySize; ++j){	
		byte_index= byteBitArray[j].byte;
		bit_index = byteBitArray[j].bit;
		/*int bit_index = (int)floorf((index-(float)(byte_index))*10); // 1,2,...8 if 0 means we shut them all down*/
		if(0<=byte_index && byte_index <packet_size && 0<=bit_index && bit_index <=8){
			if(bit_index==0)
				mask_packet[byte_index] = 0;
			else
				mask_packet[byte_index] = mask_packet[byte_index] & (~(0x1 <<  (bit_index-1)));  /* e1 << e2 is e1 * 2^e2. */
		}	
	}
	
	/* open first file*/
	if(X_OK == isFile(file1,1)){
		mode = XFS_MODE_READ + XFS_MODE_DFS + XFS_MODE_RD_ONLY;
	}else if(X_OK == isFile(file1,2)){
		mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;
	}
	
	XI64SetLong(&null64, 0, 0);
	
	fsStatus = XFS_Open((char*)file1, mode, &null64, &hfile1);
	if(fsStatus != XTVFS_SUCCEED)
	{
		free(mask_packet); 
		free(buff);
		/*free(pack1); 
		free(pack2);*/
		return ERR_OPEN_FILE1;
	}

	/* open second file*/
	if(X_OK == isFile(file2,1)){
		mode = XFS_MODE_READ + XFS_MODE_DFS + XFS_MODE_RD_ONLY;
	}else if(X_OK == isFile(file2,2)){
		mode = XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY;
	}
	
	XI64SetLong(&null64, 0, 0);
	
	fsStatus = XFS_Open((char*)file2, mode, &null64, &hfile2);
	if(fsStatus != XTVFS_SUCCEED)
	{
		/* close first file*/
		fsStatus = XTVFS_Close(hfile1);
		if(fsStatus != XTVFS_SUCCEED)
		{
	        XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "binary_comp() failed to close %s",file1);
		}	
		free(mask_packet); 
		free(buff);
		/*free(pack1); 
		free(pack2);*/
		return ERR_OPEN_FILE2;
	}

	/* jump to the proper place in the first file */
	for(pos1 = 0 ; pos1 <  offset1; pos1++){	
		if(XTVFS_Read(hfile1,&ch,1) != 1){ /*if we did not read this byte*/
			free(mask_packet);
			free(buff);			
			/*free(pack1); 
			free(pack2);*/
			return SEEK_ERROR1;
		}
	}
	/* jump to the proper place in the second file*/
	for(pos2 = 0 ; pos2 < offset2 ; pos2++){
		if(XTVFS_Read(hfile2,&ch,1) != 1){ /*if we did not read this byte*/
			free(mask_packet); 
			free(buff);
			/*free(pack1); 
			free(pack2);*/
			return SEEK_ERROR2;
		}
	}
	
	/* perform the compare */
	while(1){
	
		if(RaspAutoRunTestSetTaskParameters.isAborting == 1){ /* we are requested to finish testing/validation*/
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "binary_comp() aborted");
			status = MEM_ERROR;
			break;
		}
		
		b_read1 = XTVFS_Read(hfile1,pack1,packet_size);
		b_read2 = XTVFS_Read(hfile2,pack2,packet_size);
/*
		XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "binary_comp() b_read1,2,i=%d,%d,%d",b_read1,b_read2,i);
*/		
		if(b_read1==0 || b_read2==0 || b_read1!=b_read2 || b_read1<packet_size || b_read2<packet_size){
			if(b_read1==0 && b_read2==0) /* finished reading both files, success! */
				break;
			
			/* error */
            status = NOT_EQUAL_SIZE_FILES;
			err_byte = MIN( b_read1 , b_read2 );
			break;
		}

/*
			print_packet(pack1,b_read1);
			print_packet(pack2,b_read2);
*/
			
		if(!equal(pack1,pack2,&err_byte,mask_packet,packet_size)){
			/* error */
			status = PACKETS_DIFFER;
			break;
		}
		++i;
	}

	/* close first file*/
	fsStatus = XTVFS_Close(hfile1);
	if(fsStatus != XTVFS_SUCCEED)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "binary_comp() failed to close %s",file1);
	}	
	/* close second file*/
	fsStatus = XTVFS_Close(hfile2);
	if(fsStatus != XTVFS_SUCCEED)
	{
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "binary_comp() failed to close %s",file2);
	}	
	
	if(status == ALL_OK || RaspAutoRunTestSetTaskParameters.isAborting == 1){
		free(mask_packet); 
		free(buff);
		/*free(pack1); 
		free(pack2);*/
		return status;
	}
	else{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "binary_comp() found differences:");
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Addr of packet in file1= 0x%x",(unsigned long)i*(unsigned long)packet_size + offset1);
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Addr of packet in file2= 0x%x",(unsigned long)i*(unsigned long)packet_size + offset2);
		
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, " packet number= %d - counted from 0 ",i);
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "ERR in following packets(in byte %d) - counted from 0:",err_byte);
		
		/* print the 'v' in the proper place to mark the palce of bad byte*/
		v_str = (char*)malloc(17+err_byte*3+4);
		if(v_str != NULL){
			for(j=0;j<17+err_byte*3+2; ++j){
				v_str[j]=' ';
			}
			v_str[17+err_byte*3+2]='V';	
			
			if(17+err_byte*3+3>100){
				v_str[96]='.';
				v_str[97]='.';
				v_str[98]='.';
				v_str[99]='\0';
			}else{
				v_str[17+err_byte*3+3]='\0';
			}
			
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "%s",v_str);	
			free(v_str);
		}
		/*print both packets*/
		print_packet(pack1,b_read1);
		print_packet(pack2,b_read2);

	}
	free(mask_packet);
	free(buff);	
	/*free(pack1); 
	free(pack2);*/
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "binary_comp() end");
	return status;
}

/* have proper length packets here (means they are both equal packet_size) 
     compare the packets pack1 and pack2, compare only the bits specifyed in the mask_packet. both packets are packet_size long. 
     returns 1 if packets are equal. returns 0 if error found and then you should check err_byte for the index of unequal bytes in packets
*/
static int equal(char* pack1, char* pack2, unsigned int* err_byte, char* mask_packet, XULONG packet_size)
{
	XULONG i;
	/* dont want to compare unneeded bytes and bits in packet */
	for(i=0; i< packet_size; ++i){
		if((pack1[i] & mask_packet[i])!=(pack2[i] & mask_packet[i])){
			*err_byte = i;
			return 0; /* error */
		}
	}
	return 1; /* ok */
}

/* prints nbytes from pack1 in hex */
static void print_packet(char* pack1, int nbytes){
	int i;
	char *str; 
	char hex2str[] = "0123456789ABCDEF";

	if(pack1 == NULL){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "file_packet(hex): empty");
		return;
	}
	
	str = (char*)malloc(nbytes*3 + 1);
	
	if(NULL != str){
		for(i=0; i<nbytes ; ++i){
			str[i*3] =    hex2str[((int)((unsigned char)pack1[i] & 0xf0))>> 4];
			str[i*3+1]=   hex2str[((int)((unsigned char)pack1[i] & 0x0f))];
			str[i*3+2]=' ';
		}
		/* dont want to print long packets*/
		if(nbytes*3>100){
			str[96]='.';
			str[97]='.';
			str[98]='.';
			str[99]='\0';
		}else{
			str[nbytes*3]='\0';
		}
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "file_packet(hex): %s",str);
		free(str);
		return;
	}
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_RASP, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "file_packet(hex): could not allocate memory");
}
