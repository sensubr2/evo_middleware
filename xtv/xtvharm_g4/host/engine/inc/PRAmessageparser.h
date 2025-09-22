/*****************************************************************************
*  Copyright (c) 2000  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in News Digital Systems Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV Harmonizer
*  Task/Module Name: PRA - Play Record Automation, host side
*  File Name           : PRAmessageparser.h
*  Author                : Alexander Kruman
*  Originated          : 25/08/2008
*
*  Description         :
*******************************************************************************/

#ifndef _pramessageparser
#define _pramessageparser

#ifdef __cplusplus
extern "C"{
#endif /* __cplusplus */


#ifdef AsDll 
#define DllExport    __declspec( dllexport )
#else
#define DllExport    
#endif


#ifndef PRAGUI
	#define PRA_app_id (6)		// appid of messages sent by the PRA between the host and the GUI
	#define PRA_START_MSG (4)	// this message is sent from the host, requesting to start a new test
	#define PRA_ABORT_MSG (5)	// this message is sent from host to target to abort current test execution
	#define PRA_HOST_RESPONCE_MSG (6) // host sends this message when this is responce to request by the target
	#define PRA_XCON_STAT_MSG (7) // this msg is sent from the host, to request current open xcons
	#define PRA_SET_PRA_DEBUG_MSG (8) // this message is sent when we want to disable or enable STB's PRA debug sent to the GUI & logtool
#endif



#define PRA_TEST_SET_TABLE_MAXSIZE (1024)
#define PRAResultsPathLENGTH (40)
#define tableNameLen (64)


// GUI will pass the timer id who created the WM_TIMER msg ,and thats how i know which timer to change
#define IDT_TIMER_CUROPELAPS  (5)
#define IDT_TIMER_NEXTOPDELAY (6)
#define IDT_TIMER_OKBUTTNLEFT (7)


#ifndef PRAGUI
	/* structure of data in RASP_AUTO_START_TEST_MESSAGE sent from the GUI, used to start rasp test and/or validation*/
	typedef struct PRA_START_TEST_MESSAGE_struct_{
		char c; //temp for testing on rasp gui
		char path[PRAResultsPathLENGTH]; /*where to put test results*/
		char testSetTableName[64]; /*which test table to execute*/
		char mask[PRA_TEST_SET_TABLE_MAXSIZE/8]; /*mask describes which tests to process*/
	}PRA_START_TEST_MESSAGE_struct; // sizeof = 40+64+128=232

	// parsing the messages that arrive from the host, and performing the requests, if needed return answers to the host.
	int PRAparser(message_item item); 
#endif

// these are the codes of all steps that should be dealt at Host, in when executing PRA_Host_NextTargetOp
typedef enum PRA_StepIds4Host_{
	PRA_Step_4Host_StartLive,
	PRA_Step_4Host_StopLive,
	PRA_Step_4Host_StartRec,
	PRA_Step_4Host_StopRec,
	PRA_Step_4Host_StartPb,
	PRA_Step_4Host_StopPb,
	PRA_Step_4Host_SetPos,
	PRA_Step_4Host_SetSpeed,
	PRA_Step_4Host_Divide,
	PRA_Step_4Host_WaitEofBof,
	PRA_Step_4Host_Wait,
	PRA_Step_4Host_SetStream,
	PRA_Step_4Host_PromptUser,
	PRA_Step_4Host_For,
	PRA_Step_4Host_BadSectorInFile, 
	PRA_Step_4Host_Cut,
	PRA_Step_4Host_Rename, //
	PRA_Step_4Host_WaitDiskFull, 
	PRA_Step_4Host_CheckSpeed, //
	PRA_Step_4Host_Invalid
}PRA_StepIds4Host;

// all icons that are to be used to present in gui the current command
typedef enum PRA_Icon_{
	PRA_Icon_StartLive,
	PRA_Icon_StopLive,
	PRA_Icon_StartRec,
	PRA_Icon_StartRecApp,
	PRA_Icon_StopRec,
	PRA_Icon_StartPb,
	PRA_Icon_StopPb,
	PRA_Icon_SetPosStartFrwd,
	PRA_Icon_SetPosStartBckwr,
	PRA_Icon_SetPosCurFrwd,
	PRA_Icon_SetPosCurBckwd,
	PRA_Icon_SetPosEndFrwd,
	PRA_Icon_SetPosEndBckwd,
	PRA_Icon_SetSpeedFrwd,
	PRA_Icon_SetSpeedPause,
	PRA_Icon_SetSpeedBckwd,
	PRA_Icon_Divide,
	PRA_Icon_WaitEofBof,
	PRA_Icon_BadSectorInFile,
	PRA_Icon_Cut,
	PRA_Icon_Invalid
}PRA_Icon;

// a table of 10 entries is received from the target, and then we update the GUI with currently open xconnections
typedef struct XconTableRowT_{ // describes one row in the xcon table
	long Xcon; // -1 means invalid
	unsigned long type; // live|pb|rec
}XconTableRowT;


// functinos that send commands to the target

	// sends command to retrieve the xconnections from the target
	DllExport int  PRA_GetXconStatus(); 
	//starts a testing process (if no test is running)
	DllExport int  PRA_Target_Start(char *path /*40 chars, 0term*/, char* testSetTableName /* 64 chars 0term*/, char *mask /*1024 bits*/);
	// aborts currently run testset
	DllExport int  PRA_Target_Abort();

// function that informs engine of "ok" or "fail" button hit in the GUI
	DllExport int  PRA_OK();
	DllExport int  PRA_FAIL();

// inits all the structures in the engine, should be called once when harmonizerDLG is up
	DllExport void  PRA_init();

// sets the handle of the GUI in the engine, so it can post PAINT messages to it, the GUI retrieves all engine info
	DllExport void PRA_setGUIWindow_h(HWND h);

// to retrieve the msg received from the target, the gui calls this
	DllExport void PRA_Get_engine_msg(char *msg); // msg has to be a 256 chars buf

// this one is called from the GUI to get the status of current test, as string and as status
	typedef enum PRA_Report_STAT_{Not_Chosen=0,Chosen,Running,Failed,Warning,Passed,last} PRA_STAT;
	DllExport int PRA_ReportGetStatus(char** tablename, unsigned long test_num, PRA_STAT *status, const char **status_str);


// retrieves info from the engine
	DllExport void PRA_Get_engine_OpInfo(
						char *CurOp/*256b*/,				// current executed operation
						char *NextOp/*256b*/,				// next op to be executed
						unsigned long *NextOperationDelay,	// the delay till next operation
						PRA_Icon *CurIcon,					// incon of current operation
						bool *OKbtnIsEnabled,				// if engine is allowing to hit the ok button
						bool *FAILbtnIsEnabled,				// if engine allows to hit the fail button
						XconTableRowT **XconTable,			// table that stores all the xcons used
						char xconStrArr[10][100]			// table of strings for each of the rows in XconTable
						);

// retrieves current timers, should be called after WM_TIMER msg, and GUI should update all relevant.
	DllExport void PRA_Get_Timers_Values_sec(unsigned int timerID,
											unsigned long *CurOpElapsedTime_s,
											unsigned long *NextOpDelayTime_s,
											unsigned long *OKButtonLeftTime_s);


// pass true to tell target to send updates relating next and current commands to the GUI, and also logtool messages from the PRA
// pass false to disable all that.
	DllExport void PRA_Enable_Target_Status_Update(bool enable);

#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _pramessageparser */