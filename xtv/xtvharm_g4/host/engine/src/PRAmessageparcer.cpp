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
*  File Name           : PRAmessageparser.cpp
*  Author              : Alexander Kruman
*  Originated          : 25/08/2008
*
*  Description         :
*******************************************************************************/

#include "stdafx.h"
#include <Windows.h>
#include <limits.h>

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "XtvTypes.h"
#include "harmutil.h"

#include "PRAmessageparser.h"
#include <process.h> // for the threads

#pragma comment(lib,"winmm.lib") // for the time functions
#include <mmsystem.h>


/* ----- local types -----*/

	// thread that encapsulates functions activated from the target, gets this data
	typedef struct PRA_thread_data_{
		long fid;				// function id, to execute
		unsigned long msgId;	// the id of this msg (important if we return info to the target, to return with the same id)
		char indata[256];		// the data that that function gets from the target
	}PRA_thread_data;


	struct timer_data_{ // this is data of a local timer that is used for the target requesting a host command timeout
		HANDLE timeoutevent;
		unsigned long waittime;
		bool stop_timer;
	}timer_data;

	typedef struct PRA_Step_SetStream_msg_{ // receved from the target, as request ot configure stream player (auto or using the gui)
		unsigned long tuner; // so we know which player to start
		unsigned long transport;
		unsigned long FEC;
		unsigned long playerSmbrate;
		unsigned long polarity;
		unsigned long playerFreq;
		unsigned long TSRate;
		char streamName[40];
	}PRA_Step_SetStream_msg;

	typedef struct PRA_NextTargetOpData_{
		unsigned long StepId;
		unsigned long Delay; // in milis
		unsigned long Xcon;
		unsigned long Tuner;
		long Speed;
		unsigned long SeekMode;
		long Position;
		unsigned long WaitTime; // fo
		unsigned long IsAppend;
		char path1[40]; // [40]
		char path2[40]; // [40]
		char Service[20]; // [20]
	}PRA_NextTargetOpData;

	// this holds the message sent to the host, that asks for speed measure
	typedef struct PRA_Step_CheckSpeed_msg_{
		unsigned long time; // so we know which player to start
		long speed;
		unsigned long treshold;
		char serviceName[40];
	}PRA_Step_CheckSpeed_msg;



	// functions that can be called from the target, executed as separate threads, so parser can continue dealing with other requests
	typedef int (*PRA_fid2fptr)(const char* indata, char* outdata); // retcode of 1, means we should send the outdata back

/* ----- local types end -----*/


/* ----- local function declare -----*/
	int PRAparser(message_item item);
	// interface for the GUI
	void  PRA_init();
	void PRA_setGUIWindow_h(HWND h);
	void PRA_Get_engine_msg(char *msg);
	int PRA_ReportGetStatus(char** tablename, unsigned long test_num, PRA_STAT *status, const char **status_str);	
	void PRA_Get_engine_OpInfo(char *CurOp/*256b*/, 
							   char *NextOp/*256b*/, 
							   unsigned long *NextOperationDelay,
							   PRA_Icon *CurIcon,
							   bool *OKbtnIsEnabled,
							   bool *FAILbtnIsEnabled,
							   XconTableRowT **XconTable,
							   char xconStrArr[10][100] // xconStrArr is char [10][100]
							   ); // copies the engine strings, to local buffers

	int PRA_GetXconStatus();
	int PRA_Target_Start(char *path, char* testSetTableName, char *mask);
	int PRA_Target_Abort();
	int PRA_OK();
	int PRA_FAIL();


	// functions that can be activated from  the target , return of 1 means outdata should be sent to target
	static int PRA_PromptUser(const char* indata, char* outdata);
	static int PRA_PromptUserOK(const char* indata, char* outdata);
	static int PRA_SetStream(const char* indata, char* outdata);
	static int PRA_ReportInit(const char* indata, char* outdata);	// inits the report array, saves current executed testset name
	static int PRA_ReportSet(const char* indata, char* outdata);	// updates the report array, to the status of current test from the testset 
	static int PRA_NextTargetOp(const char* indata, char* outdata);	// target op that is going to be executed execs this func, if it has enough delay, and then we have to present in the GUI the next intended op
	static int PRA_CurTargetOp(const char* indata, char* outdata);	// target op executes this function after it succ executed, so we update that as current operation excuted in the logtool and GUI
	static int PRA_ReportXConInfo(const char* indata, char* outdata);
	static int PRA_CheckSpeed(const char* indata, char* outdata);

	//utility functions
	void PRA_timer_thread(void *dummy);
	void PRA_StartTimer(HANDLE timeoutevent, unsigned long waittime);
	void PRA_StopTimer();
	
	static void clarrtol(unsigned long *pl,unsigned long arrsize); // convert long array from network to local endian
	char* PRA_FEC_int2str(unsigned long FEC);
	static int isDoTest(unsigned long testNumber, const char* mask);

	static void PRA_thread(void *data);

	// inits the timer (by ID), to send msgs to the window (GUI) each second
	static void PRA_init_timer(unsigned int timerID, unsigned long startValSec);
	// kills all timers, they will not generate events now, should be called when test is over
	static void PRA_kill_timers();
	// kill a specific timer
	static void PRA_kill_timer(unsigned int timerID);
/* ----- local function declare end -----*/



/* ----- local vars ----- */

//	HANDLE NextOpDelayTimer;

	unsigned long CurOpElapsedTime;
	unsigned long NextOpDelayTime;
	unsigned long OKButtonLeftTime;

	CRITICAL_SECTION cs_PRA_thread; // this cs encapsulates so all working threads are executed one after another and not simultaneously


	HWND PRA_GUI_handle; // handle of the pra GUI - this is where we send events 
	char PRA_engine_msg[256]; //msg from the target - for which we can hit ok or cancel button
	char PRA_GUI_reply[256]; // string is used when returning answer to target

	HANDLE PRA_ok_event_h, PRA_abort_event_h; // when OK or FAIL funcs executed the set these events
	bool iswaitok = false; // this is if we wait for ok, or fail event

	// these would be accessed by the GUI, retreived through PRA_Get_engine_OpInfo()
	char CurOpStr[256], NextOpStr[256];
	unsigned long NextOpDelay,CurIcon_;

	XconTableRowT XconTable_[10]; // holds 10 xcons at max, info retrieved from the target
	char XconInfoArr[10][100]; // holds the strings for each of the XconTable_ entries

	bool OKbtnEnabled, FAILbtnEnabled; // if ok, and fail buttons are enabled in the gui

	HANDLE hTimer = NULL; // when target retrieves info from host it can set this timer, to return fail after some time

	char FECstrs[][4] = {"1/2","2/3","3/4","4/5","5/6","6/7","7/8","ERR"};

	// typedef enum PRA_Report_STAT_{	Not_Chosen=0,Chosen,Running,Failed,Warning,Passed,last} PRA_STAT; -- in the .h file
	static char* PRA_Report_STAT_str_arr[] = {"Not_Chosen","Chosen","Running","Failed","Warning","Passed" };
	static char PRA_Report_CurTestSetName[tableNameLen]; // holds the current executed testset name
	static char PRA_Report_STAT_arr[PRA_TEST_SET_TABLE_MAXSIZE]; /*holds current status for each test casted to XUCHAR */


	// array that holds all the functions called from the target
	static const PRA_fid2fptr PRA_hostFuncs[] = {
		PRA_PromptUser,  
		PRA_PromptUserOK,
		PRA_SetStream, // sets the stream player to play the correct stream, using the user or automatically
		PRA_ReportInit, // inits the report array, saves current executed testset name
		PRA_ReportSet, // updates the report array, to the status of current test from the testset 
		PRA_NextTargetOp, // target op that is going to be executed execs this func, if it has enough delay, and then we have to present in the GUI the next intended op
		PRA_CurTargetOp, // target op executes this function after it succ executed, so we update that as current operation excuted in the logtool and GUI
		PRA_ReportXConInfo, // reports the currents status of xcon in the target, each xcon and its usage
		PRA_CheckSpeed
		
	};

	static const char PRA_StepId2str[][20] = {
		"StartLive",
		"StopLive",
		"StartRec",
		"StopRec",
		"StartPb",
		"StopPb",
		"SetPos",
		"SetSpeed",
		"Divide",
		"WaitEofBof",
		"Wait",
		"SetStream",
		"PromptUser",
		"For",
		"BadSectorInFile",
		"Cut",
		"Rename", 
		"WaitDiskFull", 
		"CheckSpeed", 
		"Invalid"
	};

/* ----- local vars end ----- */





/* ----- local function declare implement -----*/

// parses messages received from the target
int PRAparser(message_item item){
	long fid;
	PRA_thread_data* pd=0;
	if(item.app_id != PRA_app_id)
		return 1;
	fid = item.add1;
	// basing on the item.add1 we decide which function to execute, and each function either returns msg back to the target or not
	if(fid >=0 && fid < sizeof(PRA_hostFuncs)/sizeof(PRA_fid2fptr)){
		// create a thread and execute the function in it, and after func finishes send from the thread the msg2IRD if needed
	
		pd = (PRA_thread_data*)malloc(sizeof(PRA_thread_data));
		if(pd==0) return 1;

		pd->fid = fid;
		memcpy(pd->indata,item.data,256);
		pd->msgId = item.add2;

		HANDLE tHandle = (HANDLE)_beginthread( PRA_thread ,0 , (void*)pd ) ; // thread is responsible to free(pd);
		if(tHandle <0){ 
			free(pd);
			return 1;
		}
	}
		
	return 0;
}

// interface for the GUI
// -----------------------------------------------------------
// called by harmonizer dlg
void  PRA_init(){

	// removed the names of the events, so there will be no problems with 2 GUI's runnnig at the same time
	PRA_ok_event_h = CreateEvent( 
        NULL,               // default security attributes
        TRUE,               // manual-reset event
        FALSE,               // initial state is nonsignaled
        0//TEXT("PRA_OK_EVENT")  // object name
        );

	// this event should cause all working threads executing target funcs to finish
	PRA_abort_event_h = CreateEvent( 
        NULL,               // default security attributes
        TRUE,               // manual-reset event
        FALSE,               // initial state is nonsignaled
        0//TEXT("PRA_ABORT_EVENT")  // object name
        );
	hTimer = CreateEvent( 
        NULL,               // default security attributes
        TRUE,               // manual-reset event
        FALSE,               // initial state is nonsignaled
        0//TEXT("PRA_TIMER_EVENT")  // object name
        );
	
	memset(PRA_engine_msg,0,256);
	PRA_Report_CurTestSetName[0]=0;
	memset(PRA_Report_STAT_arr,0,PRA_TEST_SET_TABLE_MAXSIZE);

	CurIcon_ =  PRA_Icon_Invalid;
	OKbtnEnabled =  FAILbtnEnabled = false;

	memset(XconTable_,-1,sizeof(XconTable_));
	for(int i=0;i<10;i++) XconInfoArr[i][0]=0;

	InitializeCriticalSection( &cs_PRA_thread );
	
//	NextOpDelayTimer = CreateWaitableTimer(0,TRUE,"NextOpDelayTimer");

}

void PRA_setGUIWindow_h(HWND h){
	PRA_GUI_handle = h;
}

// copies the local msg to msg
void PRA_Get_engine_msg(char *msg){
	memcpy(msg,PRA_engine_msg,256);
}


// this one is called from the GUI to get the status of current test, as string and as status, and return a table name
int PRA_ReportGetStatus(char** tablename, unsigned long test_num, PRA_STAT *status, const char **status_str){
	if(test_num >= 1024 || PRA_Report_STAT_arr[test_num] >= (char)last   || status==0 )return 0;
	
	*status = (PRA_STAT)PRA_Report_STAT_arr[test_num];
	*status_str = PRA_Report_STAT_str_arr[(int)(*status)];
	*tablename = PRA_Report_CurTestSetName;
	
	return 1;
}

// copies the engine strings, to local buffers
void PRA_Get_engine_OpInfo(char *CurOp/*256b*/, 
						   char *NextOp/*256b*/, 
						   unsigned long *NextOperationDelay,
						   PRA_Icon *CurIcon,
						   bool *OKbtnIsEnabled,
						   bool *FAILbtnIsEnabled,
						   XconTableRowT **XconTable,
						   char xconStrArr[10][100] // xconStrArr is char [10][100]
						   ){

	if(NextOperationDelay) *NextOperationDelay = NextOpDelay;
	if(CurOp) memcpy(CurOp,CurOpStr,256);
	if(NextOp) memcpy(NextOp,NextOpStr,256);
	if(CurIcon) *CurIcon = (PRA_Icon)CurIcon_;
	if(OKbtnIsEnabled) *OKbtnIsEnabled = OKbtnEnabled;
	if(FAILbtnIsEnabled) *FAILbtnIsEnabled = FAILbtnEnabled;
	if(XconTable) *XconTable = XconTable_;
	memcpy(xconStrArr,XconInfoArr,10*100);

}



int  PRA_GetXconStatus(){
	unsigned char buff[256];
	SendMsg2IRD(PRA_app_id,256,PRA_XCON_STAT_MSG, 0 , buff);
	return 0;
}

// called from the GUI, sends a start message to the target, that starts a testset
int PRA_Target_Start(char *path, char* testSetTableName, char *mask){
	PRA_START_TEST_MESSAGE_struct buff;
	
	memcpy(buff.path,path,PRAResultsPathLENGTH);		
	buff.path[PRAResultsPathLENGTH-1]=0;
	
	memcpy(buff.testSetTableName,testSetTableName,64);
	buff.testSetTableName[63]=0;
	
	memcpy(buff.mask,mask,PRA_TEST_SET_TABLE_MAXSIZE/8);
	
	SendMsg2IRD(PRA_app_id,256,PRA_START_MSG, 0 , (unsigned char*)&buff);
	return 0;
}
// called from the GUI, sends a abort message to the target, that aborts a testset execution
int PRA_Target_Abort(){
	unsigned char buff[256];
	SendMsg2IRD(PRA_app_id,256,PRA_ABORT_MSG, 0 , buff);

	// now abort all threads that were about to do something
	if(!iswaitok) return 0; // no need to abort any body
	PulseEvent(PRA_abort_event_h);
	return 0;
}

int PRA_OK(){
	if(!iswaitok) return 0;
	strcpy(PRA_GUI_reply,"OK");
	PulseEvent(PRA_ok_event_h);
	return 0;
}
int PRA_FAIL(){
	if(!iswaitok) return 0;
	strcpy(PRA_GUI_reply,"FAIL");
	PulseEvent(PRA_ok_event_h);
	return 0;
}


// functions that can be activated from  the targat (implement)
// -------------------------------------------------------------
// only prints something to the user
static int PRA_PromptUser(const char* indata, char* outdata){

	memcpy(PRA_engine_msg,indata, 256);PRA_engine_msg[255]=0;

	FAILbtnEnabled = OKbtnEnabled =  false;

	PRA_init_timer(IDT_TIMER_CUROPELAPS, 0); // starting to count current operation time

	SEND_DBNLog_MsgARGS(10,2,"PromptUser:%s",PRA_engine_msg);
	
	NextOpStr[0]=0; // first we empty the next operation

	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0);
	return 0;// means we dont return answer to the target
}

// prints to the user and is expected to return answer to the target
static int PRA_PromptUserOK(const char* indata, char* outdata){


	if(iswaitok){strcpy(outdata,"FAIL");return 1;}
	long waittime = ctol((char*)indata,4);

	if(waittime != -1){
		PRA_StartTimer(hTimer,(unsigned long)waittime);
		PRA_init_timer(IDT_TIMER_OKBUTTNLEFT, waittime/1000); // starting to count time that is left to press OK
	}
	PRA_init_timer(IDT_TIMER_CUROPELAPS, 0); // starting to count current operation time
	

	memcpy(PRA_engine_msg,indata+4, 252);PRA_engine_msg[251]=0;

	SEND_DBNLog_MsgARGS(10,2,"%s",PRA_engine_msg);
	
	NextOpStr[0]=0; // first we empty the next operation

	FAILbtnEnabled = OKbtnEnabled =  true;
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0);

	HANDLE handles[3];
	handles[2] = hTimer;
	handles[1] = PRA_ok_event_h;
	handles[0] = PRA_abort_event_h; // if both were signalled - i prefer to get the abort index

	// wait for ok (or abort)
	iswaitok = true;
	DWORD  ret = WaitForMultipleObjects(3, handles, FALSE/* ret on 1 of them*/, INFINITE);
	iswaitok = false;
	ResetEvent(PRA_ok_event_h); // we clear multiple ok's
	PRA_StopTimer();
	PRA_kill_timer(IDT_TIMER_OKBUTTNLEFT);

	FAILbtnEnabled = OKbtnEnabled =  false;
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0);

	if((ret - WAIT_OBJECT_0) == 1)
		memcpy(outdata,PRA_GUI_reply,256);
	else if((ret - WAIT_OBJECT_0) == 0){
		SEND_DBNLog_MsgARGS(10,2,"%s","No returning answer to target, because it was aborted");
		return 0; // was aborted dont want to return anything, as target aborted
	}else
		strcpy(outdata,"FAIL"); // some error, or timedout !!

	SEND_DBNLog_MsgARGS(10,2,"Returned:%s",outdata);
	return 1;// means we return answer to the target
}

// sets the stream player to play the correct stream, using the user or automatically
static int PRA_SetStream(const char* indata, char* outdata){
	
	if(iswaitok){strcpy(outdata,"FAIL");return 1;}
	PRA_Step_SetStream_msg *pm = (PRA_Step_SetStream_msg*)indata;
	clarrtol((unsigned long*)pm,7);


	PRA_init_timer(IDT_TIMER_CUROPELAPS, 0); // starting to count current operation time

	// here move the message to GUI, inform the GUI of availiable data
	//,pm->polarity, pm->transport, , 			
	sprintf(PRA_engine_msg,"SetStream:%s for Tuner:%lu,Freq:%lu,TSrate:%lu,Symrate:%lu,FEC:%s.",pm->streamName, pm->tuner, pm->playerFreq, pm->TSRate, pm->playerSmbrate, PRA_FEC_int2str(pm->FEC));
	
	SEND_DBNLog_MsgARGS(10,2,"%s",PRA_engine_msg);
	
	NextOpStr[0]=0; // first we empty the next operation

	FAILbtnEnabled = OKbtnEnabled =  true;
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0);

	HANDLE handles[2];
	handles[1] = PRA_ok_event_h;
	handles[0] = PRA_abort_event_h; // if both were signalled - i prefer to get the abort index

	// wait for ok (or abort)
	iswaitok = true;
	DWORD  ret = WaitForMultipleObjects(2, handles, FALSE/* ret on 1 of them*/, INFINITE);
	iswaitok = false;
	ResetEvent(PRA_ok_event_h); // we clear multiple ok's

	FAILbtnEnabled = OKbtnEnabled =  false;
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0); // effect in GUI

	if((ret - WAIT_OBJECT_0) == 1)
		memcpy(outdata,PRA_GUI_reply,256);
	else if((ret - WAIT_OBJECT_0) == 0){
		SEND_DBNLog_MsgARGS(10,2,"%s","No returning answer to target, because it was aborted");
		return 0; // was aborted dont want to return anything, as target aborted
	}else
		strcpy(outdata,"FAIL"); // some error

	SEND_DBNLog_MsgARGS(10,2,"Returned:%s",outdata);
	return 1;// means we return answer to the target
}


// inits the report array, saves current executed testset name
static int PRA_ReportInit(const char* indata, char* outdata){
	unsigned long i;
	memcpy(PRA_Report_CurTestSetName, indata,64); PRA_Report_CurTestSetName[63]=0;
	memset(PRA_Report_STAT_arr,0,1024);
	for(i=0;i<1024;i++)
		if(isDoTest(i, indata+64)) PRA_Report_STAT_arr[i] = (char)Chosen;


	memset(CurOpStr,0,256);
	memset(NextOpStr,0,256);
	NextOpDelay = 0;

	CurIcon_ = PRA_Icon_Invalid;
	
	OKbtnEnabled =  FAILbtnEnabled = false;

	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0); // to update that in the GUI

	return 0; // no answer to target
}

// updates the report array, to the status of current test from the testset 
static int PRA_ReportSet(const char* indata, char* outdata){
	unsigned long test_num;	
	//extract test number and status
	test_num = ctol((char*)indata,4);
	if(test_num >= 1024) return 0;

	PRA_Report_STAT_arr[test_num] = indata[4];

	PRA_kill_timers(); // that are showing statistics in the GUI

	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0); // to update that in the GUI
	return 0; // no answer to target
}

// target op executes this function after it succ executed, so we update that as current operation excuted in the logtool and GUI
static int PRA_CurTargetOp(const char* indata, char* outdata){
	PRA_NextTargetOpData Opdata;
	char LogToolStr[256],  SeekModeStr[10];
		
	memcpy(&Opdata,indata,sizeof(PRA_NextTargetOpData));
	clarrtol((unsigned long*)&Opdata,9);
	
	NextOpStr[0]=0; // first we empty the next operation
	NextOpDelay=0;
	
	CurOpStr[0]=0;
	LogToolStr[0]=0;

	PRA_init_timer(IDT_TIMER_CUROPELAPS, 0); // starting to count current operation time
	
	switch(Opdata.SeekMode){
		case 0: sprintf(SeekModeStr,"START"); CurIcon_ = PRA_Icon_SetPosStartFrwd; break;
		case 1: sprintf(SeekModeStr,"CUR"); CurIcon_ = PRA_Icon_SetPosCurFrwd; break;
		case 2: sprintf(SeekModeStr,"END"); CurIcon_ = PRA_Icon_SetPosEndFrwd; break;
		default:sprintf(SeekModeStr,"");break;
	}
	
	switch(Opdata.StepId)
	{
		case PRA_Step_4Host_StartLive:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu Tuner:%lu Service:%s", PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Tuner, Opdata.Service );
			sprintf(CurOpStr,"%s: XCon:%lu Tuner:%lu Service:%s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Tuner, Opdata.Service );
			CurIcon_ = PRA_Icon_StartLive;
			break;

		case PRA_Step_4Host_StopLive:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu", PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			sprintf(CurOpStr,"%s: XCon:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			CurIcon_ = PRA_Icon_StopLive;
			break;

		case PRA_Step_4Host_StartRec:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu Tuner:%lu Service:%s %s %s", PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Tuner, Opdata.Service, (Opdata.IsAppend)?"Append":"",Opdata.path1 );
			sprintf(CurOpStr,"%s: XCon:%lu Tuner:%lu %s %s Service:%s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Tuner, Opdata.path1, (Opdata.IsAppend)?"Append":"", Opdata.Service );
			CurIcon_ = (Opdata.IsAppend)?PRA_Icon_StartRecApp:PRA_Icon_StartRec;
			break;

		case PRA_Step_4Host_StopRec:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu", PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			sprintf(CurOpStr,"%s: XCon:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			CurIcon_ = PRA_Icon_StopRec;
			break;

		case PRA_Step_4Host_StartPb:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu %s", PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.path1 );
			sprintf(CurOpStr,"%s: XCon:%lu %s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.path1 );
			CurIcon_ = PRA_Icon_StartPb;
			break;

		case PRA_Step_4Host_StopPb:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu", PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			sprintf(CurOpStr,"%s: XCon:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			CurIcon_ = PRA_Icon_StopPb;
			break;

		case PRA_Step_4Host_SetSpeed:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu Speed:%ld", PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Speed );
			sprintf(CurOpStr,"%s: XCon:%lu Speed:%ld",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Speed );
			
			if(Opdata.Speed==0) CurIcon_ = PRA_Icon_SetSpeedPause;
			else if(Opdata.Speed>0) CurIcon_ = PRA_Icon_SetSpeedFrwd;
			else CurIcon_ = PRA_Icon_SetSpeedBckwd;

			break;

		case PRA_Step_4Host_SetPos:
			switch(Opdata.IsAppend){ // 0 - no verification, 1 - basing on user radius,expected_pos 2 - based on user radius, and auto calculated expected_pos
				case 0: sprintf(CurOpStr,"%s: XCon:%lu Pos:%ld %s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Position, SeekModeStr ); break;
				case 1: sprintf(CurOpStr,"%s: XCon:%lu Pos:%ld %s, radius:%lu expected_pos:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Position, SeekModeStr, Opdata.Tuner, Opdata.WaitTime ); break;
				case 2: sprintf(CurOpStr,"%s: XCon:%lu Pos:%ld %s, radius:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Position, SeekModeStr, Opdata.Tuner); break;
				default:CurOpStr[0]=0; break;
			}
			if(CurOpStr && CurOpStr[0]!=0)
				sprintf(LogToolStr,"PRA_Step_%s",CurOpStr);
			break;

		case PRA_Step_4Host_Divide:
			sprintf(LogToolStr,"PRA_Step_%s: Old:%s New:%s TimeOffset:%lu %s", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.path2, Opdata.SeekMode, SeekModeStr );
			sprintf(CurOpStr,"%s: Old:%s New:%s TimeOffset:%lu %s",PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.path2, Opdata.SeekMode, SeekModeStr );
			CurIcon_ = PRA_Icon_Divide;
			break;

		case PRA_Step_4Host_WaitEofBof:
			sprintf(LogToolStr,"PRA_Step_%s: XCon:%lu Wait:%lu", PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.WaitTime);
			sprintf(CurOpStr,"%s: XCon:%lu Wait:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.WaitTime);
			CurIcon_ = PRA_Icon_WaitEofBof;
			break;
			
		case PRA_Step_4Host_Wait:
			sprintf(LogToolStr,"PRA_Step_%s: Wait:%lu", PRA_StepId2str[Opdata.StepId], Opdata.WaitTime);
			sprintf(CurOpStr,"%s: Wait:%lu",PRA_StepId2str[Opdata.StepId], Opdata.WaitTime);
			CurIcon_ = PRA_Icon_WaitEofBof; // same icon
			break;
		case PRA_Step_4Host_For:
			sprintf(LogToolStr,"PRA_Step_%s: Iteration:%lu varTable=%s", PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.path1);
			sprintf(CurOpStr,"%s: Iteration:%lu varTable=%s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.path1);
			CurIcon_ = PRA_Icon_Invalid;
			break;
		case PRA_Step_4Host_WaitDiskFull:
			sprintf(LogToolStr,"PRA_Step_%s: Disk:%s NChecks:%lu Check_delay:%lu", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.Position, Opdata.WaitTime);
			sprintf(CurOpStr,"%s: Disk:%s NChecks:%lu Check_delay:%lu", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.Position, Opdata.WaitTime);
			CurIcon_ = PRA_Icon_WaitEofBof; // same icon
			break;
		case PRA_Step_4Host_BadSectorInFile:
			sprintf(LogToolStr,"PRA_Step_%s: fileName:%s Offset:%lu Num_of_BS:%lu Sectors_Interval:%lu", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.SeekMode, Opdata.Position, Opdata.WaitTime);
			sprintf(CurOpStr,"%s: fileName:%s Offset:%lu Num_of_BS:%lu Sectors_Interval:%lu", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.SeekMode, Opdata.Position, Opdata.WaitTime);
			CurIcon_ = PRA_Icon_BadSectorInFile;
			break;
		case PRA_Step_4Host_Cut:
			sprintf(LogToolStr,"PRA_Step_%s: Old:%s New:%s TimeOffset:%lu %s", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.SeekMode, SeekModeStr );
			sprintf(CurOpStr,"%s: Dir:%s TimeOffset:%lu %s",PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.SeekMode, SeekModeStr );
			CurIcon_ = PRA_Icon_Cut;
			break;
		default:
			CurOpStr[0]=0;
			CurIcon_ = PRA_Icon_Invalid;
			PRA_kill_timer(IDT_TIMER_CUROPELAPS);
			break;
	}

	
	// send to logtool
	SEND_DBNLog_MsgARGS(10,2,"%s",LogToolStr);
	
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0); // to update that in the GUI
	return 0; // no answer to target
}

// target op that is going to be executed execs this func, if it has enough delay, and then we have to present in the GUI the next intended op
static int PRA_NextTargetOp(const char* indata, char* outdata){
	PRA_NextTargetOpData Opdata;
	char SeekModeStr[10]; 
	
	memcpy(&Opdata,indata,sizeof(PRA_NextTargetOpData));
	clarrtol((unsigned long*)&Opdata,9);
	
	NextOpStr[0]=0; // first we empty the next operation
	
	NextOpDelay = Opdata.Delay; // need to set some kind of timer ... 

	PRA_init_timer(IDT_TIMER_NEXTOPDELAY, Opdata.Delay/1000); // this sets the timer that is shown in the GUI, till next op
/*
	LARGE_INTEGER   liDueTime;
	=NextOpDelay*10000
	if(NextOpDelayTimer) // if timer was inited properly
		SetWaitableTimer(NextOpDelayTimer,
*/	
	
	switch(Opdata.SeekMode){
		case 0: sprintf(SeekModeStr,"START");  break;
		case 1: sprintf(SeekModeStr,"CUR"); break;
		case 2: sprintf(SeekModeStr,"END");  break;
		default:sprintf(SeekModeStr,"");break;
	}
	
	switch(Opdata.StepId)
	{
		case PRA_Step_4Host_StartLive:
			sprintf(NextOpStr,"%s: XCon:%lu Tuner:%lu Service:%s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Tuner, Opdata.Service );
			break;
		case PRA_Step_4Host_StopLive:
			sprintf(NextOpStr,"%s: XCon:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			break;
		case PRA_Step_4Host_StartRec:
			sprintf(NextOpStr,"%s: XCon:%lu Tuner:%lu %s %s Service:%s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Tuner, Opdata.path1, (Opdata.IsAppend)?"Append":"", Opdata.Service );
			break;
		case PRA_Step_4Host_StopRec:
			sprintf(NextOpStr,"%s: XCon:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			break;
		case PRA_Step_4Host_StartPb:
			sprintf(NextOpStr,"%s: XCon:%lu %s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.path1 );
			break;
		case PRA_Step_4Host_StopPb:
			sprintf(NextOpStr,"%s: XCon:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon);
			break;
		case PRA_Step_4Host_SetSpeed:
			sprintf(NextOpStr,"%s: XCon:%lu Speed:%ld",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Speed );
			break;
		case PRA_Step_4Host_SetPos:
			switch(Opdata.IsAppend){ // 0 - no verification, 1 - basing on user radius,expected_pos 2 - based on user radius, and auto calculated expected_pos
				case 0: sprintf(NextOpStr,"%s: XCon:%lu Pos:%ld %s",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Position, SeekModeStr ); break;
				case 1: sprintf(NextOpStr,"%s: XCon:%lu Pos:%ld %s, radius:%lu expected_pos:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Position, SeekModeStr, Opdata.Tuner, Opdata.WaitTime ); break;
				case 2: sprintf(NextOpStr,"%s: XCon:%lu Pos:%ld %s, radius:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.Position, SeekModeStr, Opdata.Tuner); break;
				default:NextOpStr[0]=0; break;
			}
			break;
		case PRA_Step_4Host_Divide:
			sprintf(NextOpStr,"%s: Old:%s New:%s TimeOffset:%lu %s",PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.path2, Opdata.SeekMode, SeekModeStr );
			break;
		case PRA_Step_4Host_WaitEofBof:
			sprintf(NextOpStr,"%s: XCon:%lu Wait:%lu",PRA_StepId2str[Opdata.StepId], Opdata.Xcon, Opdata.WaitTime);
			break;	
		case PRA_Step_4Host_Wait:
			sprintf(NextOpStr,"%s: Wait:%lu",PRA_StepId2str[Opdata.StepId], Opdata.WaitTime);
			break;
		case PRA_Step_4Host_SetStream:
			sprintf(NextOpStr,"%s: Wait:%lu Tuner:%lu Stream:%s",PRA_StepId2str[Opdata.StepId], Opdata.WaitTime, Opdata.Tuner, Opdata.path1);
			break;
		case PRA_Step_4Host_PromptUser:
			sprintf(NextOpStr,"%s: Wait:%lu msg:%s...",PRA_StepId2str[Opdata.StepId], Opdata.WaitTime, Opdata.path1);
			break;
		case PRA_Step_4Host_For:
			sprintf(NextOpStr,"%s: Wait:%lu varTable=%s, num_of_vars=%lu, num_of_rows_to_exec=%lu",PRA_StepId2str[Opdata.StepId], Opdata.WaitTime, Opdata.path1, Opdata.Xcon, Opdata.Tuner);
			// also in this case report to the logtool, as this is the header of the loop:
			SEND_DBNLog_MsgARGS(10,2,"%s",NextOpStr);
			break;
		case PRA_Step_4Host_WaitDiskFull:
			sprintf(NextOpStr,"%s: Disk:%s NChecks:%lu Check_delay:%lu", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.Position, Opdata.WaitTime);
			break;
		case PRA_Step_4Host_BadSectorInFile:
			sprintf(NextOpStr,"%s: fileName:%s Offset:%lu Num_of_BS:%lu Sectors_Interval:%lu", PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.SeekMode, Opdata.Position, Opdata.WaitTime);
			break;
		case PRA_Step_4Host_Cut:
			sprintf(NextOpStr,"%s: Dir:%s TimeOffset:%lu %s",PRA_StepId2str[Opdata.StepId], Opdata.path1, Opdata.SeekMode, SeekModeStr );
			break;
		case PRA_Step_4Host_CheckSpeed:
			sprintf(NextOpStr,"%s: Serv:%s Time:%lu Speed:%ld Treshold:%lu%%",PRA_StepId2str[Opdata.StepId], Opdata.Service, Opdata.WaitTime, Opdata.Speed, Opdata.Position );
			break;
		default:
			NextOpStr[0]=0;
			PRA_kill_timer(IDT_TIMER_NEXTOPDELAY);
			break;
	}
	
	// sends nothing to logtool
	
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0); // to update that in the GUI
	return 0; // no answer to target
}

static int PRA_ReportXConInfo(const char* indata, char* outdata){

	if(ctol((char*)indata,4) == 0) return 0;
	if(ctol((char*)indata,4) > 10){
		SEND_DBNLog_MsgARGS(10,2,"WRN:Too many Xcon reported from Target!");
		// too much xcon reported warning
	}
	memcpy(&XconTable_,indata+8+100,sizeof(XconTableRowT)*10);
	clarrtol((unsigned long*)&XconTable_,20);

	long entry = ctol((char*)(indata+4) ,4);
	if(entry!=-1 && entry >=0 && entry < 10){
		// save the string to its xcon
		strncpy(XconInfoArr[entry],indata + 8,100);
	}
	// remove all strings that has disabled entries
	for(int i=0;i<10;i++)
		if(XconTable_[i].Xcon==-1)XconInfoArr[i][0]=0;
	

	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0); // to update that in the GUI
	return 0; // no answer to target
}

// sets the stream player to play the correct stream, using the user or automatically
static int PRA_CheckSpeed(const char* indata, char* outdata){
	
	DWORD time1, time2, timediff;
	unsigned long low_time, high_time; // bounds
	long err_p;
	long actual_speed;

	if(iswaitok){strcpy(outdata,"FAIL");return 1;}
	PRA_Step_CheckSpeed_msg *pm = (PRA_Step_CheckSpeed_msg*)indata;
	clarrtol((unsigned long*)pm,3);


	PRA_init_timer(IDT_TIMER_CUROPELAPS, 0); // starting to count current operation time

	// here move the message to GUI, inform the GUI of availiable data			
	sprintf(PRA_engine_msg,"CheckSpeed: Serv:%s Time:%lu Speed:%ld Treshold:%lu%%.",pm->serviceName, pm->time, pm->speed, pm->treshold);
	
	SEND_DBNLog_MsgARGS(10,2,"%s",PRA_engine_msg);

	FAILbtnEnabled = OKbtnEnabled =  true;
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0);
	time1 =  timeGetTime();// measure start time


	HANDLE handles[2];
	handles[1] = PRA_ok_event_h;
	handles[0] = PRA_abort_event_h; // if both were signalled - i prefer to get the abort index

	// wait for ok (or abort)
	iswaitok = true;
	DWORD  ret = WaitForMultipleObjects(2, handles, FALSE/* ret on 1 of them*/, INFINITE);
	iswaitok = false;
	time2 =  timeGetTime();//measure end time

	ResetEvent(PRA_ok_event_h); // we clear multiple ok's

	FAILbtnEnabled = OKbtnEnabled =  false;
	PostMessage(PRA_GUI_handle, WM_PAINT, 0, 0); // effect in GUI

	if((ret - WAIT_OBJECT_0) == 1){
		timediff = (time2>time1)?(time2-time1):(  ((DWORD)(-1)) - (time1-time2) ); // we assume the test is less than 49 hours
		if(timediff==0)timediff=(DWORD)-1;
		//pm->time;
		//pm->treshold;
		//low_time; high_time;
		//pm->speed
		low_time = pm->time - ((pm->time / 100) * pm->treshold);
		high_time = pm->time + ((pm->time / 100) * pm->treshold);
		actual_speed = (long)((double)pm->speed * ((double)pm->time)/(double)timediff);

		if(pm->time==0)
			err_p = ~(1 << (sizeof(long)*8-1));
		else
			err_p = (long)(((((double)((pm->time > timediff)?(pm->time - timediff):(timediff-pm->time)) / (double)pm->time)*100)) * ((pm->time > timediff)?1:(-1)));

		// here we need to decide if the speed was correct
		if(timediff>=low_time && timediff<=high_time)
			strcpy(outdata,"OK");
		else
			strcpy(outdata,"FAIL");

		ltoc((unsigned long)actual_speed,(unsigned char*)outdata+6);
		ltoc((unsigned long)timediff,(unsigned char*)outdata+6+4);
		SEND_DBNLog_MsgARGS(10,2,"Returned:%s actualSpeed:%ld expectedSpeed:%ld actualTime:%lu expectedTime:%lu Err:%ld%%",
			outdata,actual_speed,pm->speed,timediff,pm->time,err_p);

	}else if((ret - WAIT_OBJECT_0) == 0){
		SEND_DBNLog_MsgARGS(10,2,"%s","No returning answer to target, because it was aborted");
		return 0; // was aborted dont want to return anything, as target aborted
	}else{
		strcpy(outdata,"ERR"); // some error
		SEND_DBNLog_MsgARGS(10,2,"Returned:%s",outdata);
	}
	
	return 1;// means we return answer to the target
}


// inits the timer (by ID), to send msgs to the window (GUI) each second
void PRA_init_timer(unsigned int timerID, unsigned long startValSec){

	if(PRA_GUI_handle == 0) return;


	if(timerID >= IDT_TIMER_CUROPELAPS && timerID <= IDT_TIMER_OKBUTTNLEFT){
		SetTimer(PRA_GUI_handle,     // handle to main window 
				timerID,			 // timer identifier 
				1000,                // 1-second interval 
				(TIMERPROC) 0);		 // timer callback  - it will send WM_TIMER to the GUI window
		switch(timerID){
			case IDT_TIMER_CUROPELAPS: CurOpElapsedTime = startValSec;break;
			case IDT_TIMER_NEXTOPDELAY:NextOpDelayTime  = startValSec;break;
			case IDT_TIMER_OKBUTTNLEFT:OKButtonLeftTime = startValSec;break;
			default: break;
		}
	}
	
}

// kill a specific timer
void PRA_kill_timer(unsigned int timerID){
	if(timerID >= IDT_TIMER_CUROPELAPS && timerID <= IDT_TIMER_OKBUTTNLEFT){
		KillTimer(PRA_GUI_handle,timerID);

		switch(timerID){
			case IDT_TIMER_CUROPELAPS : CurOpElapsedTime=0; break;
			case IDT_TIMER_NEXTOPDELAY: NextOpDelayTime=0;  break;
			case IDT_TIMER_OKBUTTNLEFT: OKButtonLeftTime=0; break;
			default: break;
		}
	}
}

// kills all timers, they will not generate events now, should be called when test is over
void PRA_kill_timers(){
	if(PRA_GUI_handle==0) return;

	KillTimer(PRA_GUI_handle,IDT_TIMER_CUROPELAPS);
	KillTimer(PRA_GUI_handle,IDT_TIMER_NEXTOPDELAY);
	KillTimer(PRA_GUI_handle,IDT_TIMER_OKBUTTNLEFT);

	CurOpElapsedTime = NextOpDelayTime = OKButtonLeftTime = 0;

}

// retrieves current timers, should be called after WM_TIMER msg by the GUI, and GUI should update all relevant.
DllExport void PRA_Get_Timers_Values_sec(unsigned int timerID,
										 unsigned long *CurOpElapsedTime_s,
										unsigned long *NextOpDelayTime_s,
										unsigned long *OKButtonLeftTime_s)
{
	switch(timerID){
		case IDT_TIMER_CUROPELAPS :if(CurOpElapsedTime < ULONG_MAX ) CurOpElapsedTime++; break;
		case IDT_TIMER_NEXTOPDELAY:if(NextOpDelayTime > 0 ) NextOpDelayTime--;  break;
		case IDT_TIMER_OKBUTTNLEFT:if(OKButtonLeftTime > 0 ) OKButtonLeftTime--; break;
		default: break;
	}

	if(CurOpElapsedTime_s) *CurOpElapsedTime_s = CurOpElapsedTime;
	if(NextOpDelayTime_s)  *NextOpDelayTime_s  = NextOpDelayTime;
	if(OKButtonLeftTime_s) *OKButtonLeftTime_s = OKButtonLeftTime;

}

// pass true to tell target to send updates relating next and current commands to the GUI, and also logtool messages from the PRA
// pass false to disable all that.
DllExport void PRA_Enable_Target_Status_Update(bool enable)
{
	PRA_START_TEST_MESSAGE_struct buff;
	memset(&buff, 0, sizeof(PRA_START_TEST_MESSAGE_struct));
	SendMsg2IRD(PRA_app_id,256,PRA_SET_PRA_DEBUG_MSG, (enable)?1:0 , (unsigned char*)&buff);

	SEND_DBNLog_MsgARGS(10,2,"%s PRA Debug",(enable)?"Enable":"Disable");
}

// --------------------------------- utility functions implement ---------------------------------
// -----------------------------------------------------------------------------------------------

// timer functions
	void PRA_timer_thread(void *dummy){
		while(timer_data.waittime > 20 && !timer_data.stop_timer){
			timer_data.waittime-=20;
			Sleep(20);
		}
		if(!timer_data.stop_timer)
			PulseEvent(timer_data.timeoutevent);
	}

	void PRA_StartTimer(HANDLE timeoutevent, unsigned long waittime){
		timer_data.timeoutevent = timeoutevent;
		timer_data.waittime = waittime;
		timer_data.stop_timer = false;
		HANDLE tHandle = (HANDLE)_beginthread( PRA_timer_thread ,0 , 0 ) ;
	}
	void PRA_StopTimer(){
		timer_data.stop_timer = true;
		ResetEvent(timer_data.timeoutevent);
	}
// timer functions end

// convert long array from network to local endian
static void clarrtol(unsigned long *pl,unsigned long arrsize){
	unsigned long i;

	for(i=0; i<arrsize; i++)
		pl[i] = ctol((char*)&pl[i],4);
}


char* PRA_FEC_int2str(unsigned long FEC){	
	if(FEC > 6) FEC=7;
	return FECstrs[FEC];
}


static int isDoTest(unsigned long testNumber, const char* mask)
{
	if(testNumber > PRA_TEST_SET_TABLE_MAXSIZE){
		return 0;
	}
	// test for specific bit in that mask 
	if(mask[ testNumber / (unsigned long)(sizeof(char)*8) ] & (char)( ((char)1) << (char)(testNumber % (unsigned long)(sizeof(char)*8)) )){
		return 1;
	}	
	return 0;
}

// should be executed from thread, encapsulates a function called from the taget
static void PRA_thread(void *data){

	EnterCriticalSection( &cs_PRA_thread );

	PRA_thread_data* pd = (PRA_thread_data*)data;
	char outdata[256];
	if(  ((PRA_hostFuncs[pd->fid])((char*)pd->indata,outdata)) == 1)
		SendMsg2IRD(PRA_app_id,256,PRA_HOST_RESPONCE_MSG, pd->msgId/*outgoing msgid should equal incoming msgid*/ ,(unsigned char*)outdata);
	free(pd);
	pd =0;

	LeaveCriticalSection( &cs_PRA_thread );

}
