/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~

	Created by Alexander Kruman 10, Dec 2008
	PRA - PlayRecordAutomation

\*****************************************************************************/

#ifdef PRA
#include "pra.h"

static XULONG tickPerSec;

static XBOOL 	g_PRA_isAbort; /* this flag indicates that test being executed by the PRA should be aborted */
static XULONG	PRARunTestSetTaskHandle;
static XBOOL 	is_Created_PRARunTestSetTask = FALSE;

static XBOOL	g_PRA_isDebugToGUI = TRUE; // this enables or disables PRA debug sent to logtool & GUI

static XBOOL	PRA_AskHostIsWaiting = FALSE; // is true when pra is waiting for the command, means that abort message should free the semaphore
static XUCHAR	PRA_AskHost_msg[HARM_MSG_DATA_LEN]; // here the incoming msg from the host is stored for the PRA_AskHost cmd
static XBOOL	PRA_AskHost_msgArrived = FALSE;
static XULONG	PRA_AskHost_msgId = 0; //message id is put on every outgoing msg, in parser only responce that has the same id is delivered to PRA_AskHost

static XBOOL	PRA_TestIsRunning = FALSE; // this is true during run of a test
static void		*PRA_StartTestRequestSem; /* this semaphore is used to signalize the task that it can start processing current request*/

static PRA_START_TEST_MESSAGE_struct PRA_Start_msg; // contains the message received from the target to start the test
//static PRA_TestVars_struct PRA_TestVars; // contains all variables needed for test running (db handles ...)

/* local functions declarations */
static XSTATUS PRARunTestSetTask(void);

static XSTATUS PRA_Start_msg_IsValid(); // rets X_OK if this message is valid (null term strings inside)
static XSTATUS PRA_SetProgramDescStreamConf(XH_PROGRAM_DESCRIPTOR *programDescriptor, XL_STREAM_CONFIG *streamConfig, XULONG xCon_rowID, XULONG *tuner, XULONG *demux, XULONG *decoder, XULONG *xCon, XUCHAR* streamName, XUCHAR* ServiceTableName,XULONG pids_mask, XULONG is_append);
static XSTATUS PRA_GetStreamInfo(XUCHAR* streamName, XULONG *transport, XULONG *FEC, XULONG *symbol_rate, XULONG *playerSmbrate, XULONG *polarity, XULONG *TSRate);
static XSTATUS PRA_GetXconInfo(XULONG xCon_rowID, XULONG *xCon, XULONG *tuner, XULONG *demux, XULONG *decoder, XULONG *tunerFreq, XULONG *playerFreq);

static XBOOL PRA_IsAbort();
static void PRA_SetAbort();
static void PRA_ClearAbort();
// XSTATUS PRA_AskHost(XULONG func_id, XUCHAR *data2host, XUCHAR *dataFromHost, XULONG timeOut);
static void PRA_Wait(XULONG mili);
static void PRA_WaitAbortable(XULONG mili);

static size_t PRAst_min(size_t a, size_t b);

static XSTATUS isFile(XUCHAR *fileName,int type);
static int isDoTest(XULONG testNumber, XUCHAR* mask);
static XSTATUS PRA_str2ulong(XUCHAR *str, XULONG *l);
static XSTATUS PRA_str2long(XUCHAR *str, XLONG *l);

static XSTATUS PRA_VarEval(XUCHAR* var, XUCHAR* val);
/*class PRA_STAT*/
	/* following functions keep track of the tests run during current testset execution, which are to be run, and which not, their total count in the testset,
	 which passed, failed, and passed with warnings */
	// public:
	typedef enum PRA_STAT_{	Not_Chosen=0,Chosen,Running,Failed,Warning,Passed,last} PRA_STAT;
	static const char* PRA_STAT_str_arr[] = {"Not_Chosen","Chosen","Running","Failed","Warning","Passed" }; // (XUCHAR*)
	
	static XSTATUS PRA_STAT_Init(XULONG testset_num_test); // inits the structures to monitor new testset execution
	static XSTATUS PRA_STAT_Set(XULONG Test_num, PRA_STAT status); // set the status of this test, and send info to host
	static XSTATUS PRA_STAT_Get(XULONG Test_num, PRA_STAT *status); // get the status of this test
	static XUCHAR* PRA_STAT2str(PRA_STAT status); // returns status as string
	static XSTATUS PRA_STAT_Print(); // prints the current tests statistics to debug and logtool
	//private:
	static XUCHAR PRA_STAT_arr[PRA_TEST_SET_TABLE_MAXSIZE]; /*holds current status for each test casted to XUCHAR */
	static XULONG PRA_STAT_total; // how much total in this testset
	static XULONG PRA_STAT_total_chosen; // and how much we decided to run
	static XULONG PRA_STAT_total_passed; 
	static XULONG PRA_STAT_total_failed;
	static XULONG PRA_STAT_total_warning;
	XULONG CurTest_num; // we use to track current running test number
	
/*class PRA_STAT end*/

/*class VARBAG*/
	// public:
	static XSTATUS VARBAG_Init(); // inits the variable bag (can be inited again - it will clear all saved vars)
	static XSTATUS VARBAG_Find(XUCHAR* var_name, int* index); // searches the var bag for this variable, if finds returns X_OK and the index of variable in the bag
	static XSTATUS VARBAG_ReadIndex(int index, XUCHAR* value); // returns the value of varibale at this index, if it is a var, and X_OK
	static XSTATUS VARBAG_Read(XUCHAR* var_name, XUCHAR* value/*out, 100 bytes pre-allocated*/); // returns the value of this varibale if it is found, and X_OK
	static XSTATUS VARBAG_Write(XUCHAR* var_name/*in, string, len<98*/, XUCHAR* value/*in, 100 bytes pre-allocated*/); // overwrites or creates new variable with this value, X_OK
	static XSTATUS VARBAG_Delete(XUCHAR* var_name); // deletes this variable
	// private:
	XUCHAR* VARBAG_var_table[VARBAG_size]; // bag of 100 var names
	XUCHAR* VARBAG_value_table[VARBAG_size]; // bag of 100 values
	int VARBAG_is_inited = 0;
/*class VARBAG end*/

/* class PRADB working with DB, reading rows and storing them in correct datatype*/
	//public:
	static XSTATUS PRADB_LoadDBs(); // loads all regular databases using the DM script loader from local disk,  if this func fails, know that you have to clean created tables !
	static XSTATUS PRADB_LoadDB(const char* file_name); // returns X_OK if loaded the DB, else prints errors and rets X_ERROR
	static XSTATUS PRADB_CleanDBs(); // closes all open tables, and deletes them, and closes DBs, returns X_OK on succ, X_ERROR on failure. should be called after running testset (tabletypes are not deleted)

	static XSTATUS PRADB_openTable(XUCHAR* table_name, XULONG* num_rows, XULONG* rowBufSize, HFL_DataMgr_TblHandleT* ptableHandle); // opens table, retrieves number of rows in this table, rets X_OK and num_rows, and the table handle for further access
	static XSTATUS PRADB_closeTable(HFL_DataMgr_TblHandleT tableHandle);
	static XSTATUS PRADB_readRowByIndex(HFL_DataMgr_TblHandleT tableHandle, XULONG rowIndex, XULONG* prowID, void* prow); // find row by its specific location in the table, rather by its ROWID
	static XSTATUS PRADB_readRowByROWID(HFL_DataMgr_TblHandleT tableHandle, XULONG rowID, void* prow);
	// private:
	HFL_DataMgr_DBHandleT   PRADB_DBhandle;

	// public: structures that should be used when reading data from tables of different types, each table of specific type should be read to a buffer of other type
	typedef struct PRADB_rowT_TestSet_{ // read from TestSetTableT
		XUCHAR TestTableName[64];
		XUCHAR TestTablePath[40];
		XUCHAR TestFilesPath[40];
	}PRADB_rowT_TestSet;
	typedef struct PRADB_rowT_Test_{ // read from TestTableT
		XLONG delay;
		XULONG isContinueOnErr;
		XUCHAR operationName[20];
		XUCHAR arg0[100];
		XUCHAR arg1[100];
		XUCHAR arg2[100];
		XUCHAR arg3[100];
		XUCHAR arg4[100];
		XUCHAR arg5[100];
	}PRADB_rowT_Test;
	typedef struct PRADB_rowT_Service_{ // read from ServiceTableT	
		XULONG pid;
		XULONG type; 
		XULONG coding;
		XULONG ecm;
	}PRADB_rowT_Service;
	typedef struct PRADB_rowT_TunerFreq_{ // read from TunerFreqTableT	
		XULONG tuner;
		XULONG tunerFreq; 
		XULONG playerFreq;
	}PRADB_rowT_TunerFreq;
	typedef struct PRADB_rowT_Xcon_{ // read from XconTableT	
		XULONG xConnection;
		XULONG tunerFreqTableRow; 
		XULONG demux;
		XULONG decoder;
	}PRADB_rowT_Xcon;
	typedef struct PRADB_rowT_TS_{ // read from TSTableT	
		XUCHAR streamName[40];
		XULONG transport;
		XULONG fec; 
		XULONG symbolRate;
		XULONG playerSmbrate;
		XULONG polarity;
		XULONG TSRate;
	}PRADB_rowT_TS;
	typedef struct PRADB_rowT_Var4_{ // read from Var4TableT or other smaller Var(>4)TableT tables - its important to read in the biggest struct - because user can trick me and introduce a memor corruption, thus at most i only waste a bit mem
		XUCHAR var0[100];
		XUCHAR var1[100];
		XUCHAR var2[100];
		XUCHAR var3[100];
	}PRADB_rowT_Var4;	
/*class PRADB end*/

static XSTATUS PRA_ReportStep2Host(	PRA_StepIds4Host StepId,
									XULONG Delay, // in milis
									XULONG Xcon,
									XULONG Tuner,
									XLONG Speed,
									XULONG SeekMode,
									XLONG Position,
									XULONG WaitTime, // for WaitEOFBOF
									XULONG IsAppend,
									XUCHAR *path1, // [40]
									XUCHAR *path2, // [40]
									XUCHAR *Service, // [20]
									XUCHAR isCurrent // if this is 1, then this is the current operation, being successfully executed by the target, if this is 0, then this is the next operation to be executed by the target after delay
);

static XLONG PRA_Xcon2type[PRA_Xcon2typeSize][2]; // stores up to 10 (xConnection,type) (unused xcon=-1)
//XSTATUS PRA_InitTestXcons();
//XSTATUS PRA_SetTestXcons(XULONG Xcon, XLONG type, XUCHAR* infoStr);
//XSTATUS PRA_UnSetTestXcons(XULONG Xcon);
static XSTATUS PRA_CloseTestXcons();

static XSTATUS PRARunTestRows(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index, XULONG rows_to_exec, XUCHAR* ResultsBasePath);
static XSTATUS PRARunTest(XUCHAR* testTableName, XUCHAR* ResultsBasePath);
static XSTATUS PRA_ExecStep(HFL_DataMgr_TblHandleT tableHandle,// handle to the test table
							XULONG num_rows,	// number of rows in this test table
							XULONG row_size,	// row size in the test table (in bytes)
							XULONG *cur_row_index, 		// current executed row index
							PRADB_rowT_Test *row,		// current row
							XUCHAR* ResultsBasePath);
/* PRA step functions*/
typedef struct PRA_fname2fptr_{
	XUCHAR fname[20];
	XSTATUS (*fptr)(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows, XULONG row_size, XULONG *cur_row_index, PRADB_rowT_Test *row, XUCHAR* ResultsBasePath);
}PRA_fname2fptr;

static XSTATUS PRA_Step_SetStream		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_PromptUser		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_For				(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_StartLive		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_StopLive		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_StartRec		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_StopRec			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_StartPlayBack	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_StopPlayBack	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_SetSpeed		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_SetPos			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_DivideRecording	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_WaitEOFBOF		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_Wait			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_BadSectorInFile	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_Cut				(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_Rename			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_WaitDiskFull	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_CheckSpeed		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);
static XSTATUS PRA_Step_ForVar			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath);

static const PRA_fname2fptr PRA_steps[] = {
{"SetStream",PRA_Step_SetStream},
{"PromptUser",PRA_Step_PromptUser},
{"For",PRA_Step_For},
{"StartLive",PRA_Step_StartLive},
{"StopLive",PRA_Step_StopLive},
{"StartRec",PRA_Step_StartRec},
{"StopRec",PRA_Step_StopRec},
{"StartPlayBack",PRA_Step_StartPlayBack},
{"StopPlayBack",PRA_Step_StopPlayBack},
{"SetSpeed",PRA_Step_SetSpeed},
{"SetPos",PRA_Step_SetPos},
{"DivideRecording",PRA_Step_DivideRecording},
{"WaitEOFBOF",PRA_Step_WaitEOFBOF},
{"Wait",PRA_Step_Wait},
{"BadSectorInFile",PRA_Step_BadSectorInFile},
{"Cut",PRA_Step_Cut},
{"Rename",PRA_Step_Rename},
{"WaitDiskFull",PRA_Step_WaitDiskFull},
{"CheckSpeed",PRA_Step_CheckSpeed},
{"ForVar",PRA_Step_ForVar},
{"",0}
};
	
/* end PRA step functions*/
static XSTATUS PRA_mkdir(XUCHAR *path);
static XSTATUS PRA_path_rel2abs(XUCHAR *relpath, XUCHAR *path);
/* end local functions */

/* starts the executing thread of the PRA, rets X_OK, called during the init phase of the harmonizer */
XSTATUS PRA_Init(void){
	PRA_ClearAbort();
	PRA_AskHostIsWaiting = FALSE;
	
	tickPerSec = X_NDS_OS_Time_Tick_Per_Sec(); /* do that once */
	VARBAG_Init(); // initializes the variables bag
	PRA_InitTestXcons(); // started monitoring xcon status
	X_NDS_OS_CreateSemaphore (&PRA_StartTestRequestSem, 0); /* initialyzed as taken*/
	
	if(X_NDS_OS_CreateProcess("PRARunTestSetTask",
								(X_NDS_OS_MAIN_FUNCTION*)PRARunTestSetTask,
								PRA_TASK_PRIORITY,
								PRA_TASK_STACK_SIZE,
								PRA_TASK_QUEUE_SIZE,
								PRA_TASK_QUEUE_ITEM_SIZE,
								&PRARunTestSetTaskHandle) != X_NDS_OS_STATUS_OK)
	{
			is_Created_PRARunTestSetTask = FALSE;
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Init() X_NDS_OS_CreateProcess PRARunTestSetTask failed!!!");
			return X_ERROR;
	}
	return X_OK;
}

/* this command is called from the harmonizer parser each time a command arrives for PRA*/
XSTATUS PRA_Parser(HARM_MSG	*harmMsg){
	// check for type of command, depending on that - set a flag (abort) or send a message to the PRA task (when this is reply from the gui that PRA waits for)
	switch(harmMsg->add1){
		case PRA_START_MSG:
			if(PRA_TestIsRunning == TRUE){
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRA_Parser() PRA_START_MSG: Some test already running, finish it first"); 
				break;
			}
			memcpy(&PRA_Start_msg,harmMsg->data,sizeof(PRA_Start_msg)); // can just memcopy because all fields are buffers inside 			
			/*send message to the task to start working, after the task is done it will set the "PRA_TestIsRunning = FALSE"*/
			PRA_TestIsRunning = TRUE;
			X_NDS_OS_ReleaseSemaphore(PRA_StartTestRequestSem);			
			break;
		case PRA_ABORT_MSG:
			if(PRA_TestIsRunning == TRUE){
				XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRA_Parser() PRA_ABORT_MSG, aborting ..."); 
				PRA_STAT_Set(CurTest_num, Warning);
				PRA_SetAbort(); 
			}
			break;
		case PRA_HOST_RESPONCE_MSG:
			if(PRA_AskHostIsWaiting == TRUE && PRA_AskHost_msgId == harmMsg->add2 && PRA_AskHost_msgArrived == FALSE && PRA_TestIsRunning == TRUE){
				memcpy(PRA_AskHost_msg,harmMsg->data,HARM_MSG_DATA_LEN);
				PRA_AskHost_msgArrived = TRUE;
			}
			break;
		case PRA_XCON_STAT_MSG:
			PRA_UnSetTestXcons((XULONG)-1); // just send info to the host, about current working xcons
			break;
		case PRA_SET_PRA_DEBUG_MSG:

			if(harmMsg->add2 == 1){
				g_PRA_isDebugToGUI = TRUE;
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Parser() PRA_SET_PRA_DEBUG Enabled"); 
			}else{
				g_PRA_isDebugToGUI = FALSE;
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Parser() PRA_SET_PRA_DEBUG Disabled"); 
			}

			break;
		default: break;
	}
	return X_OK;
}
// asks user. if waits for no answer returns success on succ send.
// if waits answer from user, then if returned "OK" then rets ok
static XSTATUS PRA_Step_PromptUser		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XULONG isWaitOk;
	XUCHAR answer[256];
	XSTATUS status;
	XLONG timeout;
	XUCHAR ask[104],ch;
	memset(answer,0,256);
	memset(ask,0,104);
	
	if(X_OK != PRA_str2ulong(row->arg1,&isWaitOk)) return X_ERROR;

	if(row->delay > 5000 ){
		ch=row->arg0[39];row->arg0[39]=0; // pass only the start of the message
		PRA_ReportStep2Host(PRA_Step_4Host_PromptUser,row->delay,0,0,0,0,0,0,0,row->arg0,0,0,0);
		row->arg0[39]=ch;
	}

	if(row->delay > 0 ) PRA_WaitAbortable(row->delay);

	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_PromptUser Aborted");
		return X_ERROR; 
	}
	
	if(isWaitOk){
		if(X_OK != PRA_str2long(row->arg2,&timeout)) return X_ERROR;
		memcpy(ask,&timeout,4);
		memcpy(ask+4,row->arg0,100); // the timeout is performed at the host side
		status = PRA_AskHost(PRA_Host_PromptUserOK, ask, answer, (XULONG)(-1));
	}
	else
		status = PRA_AskHost(PRA_Host_PromptUser, row->arg0, 0, (XULONG)(0));
		
	if(status != X_OK) return X_ERROR;
	
	if(isWaitOk){
		if(!strcmp((char*)answer, "OK")){
			return X_OK;
		}else{
			return X_ERROR;
		}	
	}
	return X_OK;
}

// this holds the message sent to the host, that asks to set specific stream
typedef struct PRA_Step_SetStream_msg_{
	XULONG tuner; // so we know which player to start
	XULONG transport;
	XULONG FEC;
	XULONG playerSmbrate;
	XULONG polarity;
	XULONG playerFreq;
	XULONG TSRate;
	XUCHAR streamName[40];
}PRA_Step_SetStream_msg;

// converts the xulong array pl's values to network endian, so they can be sent to the host
static void larrtoc(XULONG* pl, XULONG arrsize){
	XULONG i,tmp;

	for(i=0; i<arrsize; i++){
		ltoc(pl[i], (XUCHAR*)&tmp);
		pl[i] = tmp;
	}
}

// sending a request for the user to set specific stream on the stream player
static XSTATUS PRA_Step_SetStream		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XUCHAR answer[256];
	XSTATUS status;
	XULONG xCon_rowID;
	PRA_Step_SetStream_msg msg;
	
	memset(answer,0,256);
	memset(&msg,0,sizeof(msg));
	
	memcpy(msg.streamName,row->arg1,40);msg.streamName[39]=0;
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	
	if(X_OK != PRA_GetStreamInfo(msg.streamName,
								&msg.transport, 
								&msg.FEC,
								0,
								&msg.playerSmbrate,		
							    &msg.polarity, 
								&msg.TSRate)) return X_ERROR;
	
	if(X_OK != PRA_GetXconInfo(xCon_rowID,0,&msg.tuner,0,0,0,&msg.playerFreq)) return X_ERROR;

	larrtoc((XULONG*)&msg,7); // convert the first 7 values to network endian
	
	if(sizeof(msg) > 256) return X_ERROR; // if some1 will decide to enlarge it someday :)
	
	if(row->delay > 5000 ){
		PRA_ReportStep2Host(PRA_Step_4Host_SetStream,row->delay,0,msg.tuner,0,0,0,0,0,msg.streamName,0,0,0); 
	}
	if(row->delay > 0 ) PRA_WaitAbortable(row->delay);

	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetStream Aborted");
		return X_ERROR; 
	}
	
	status = PRA_AskHost(PRA_Host_SetStream, (XUCHAR*)&msg, answer, (XULONG)(-1));
	if(status != X_OK) return X_ERROR;
	
	if(!strcmp((char*)answer, "OK"))
		return X_OK;
	
	return X_ERROR;
}

static XSTATUS PRA_Step_ForVar			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XULONG num_of_vars;// in var table
	// row->arg0 - var table name
	XULONG num_of_rows_to_exec; // how many of the following rows, after this for command, the for executes.
	XULONG start_row;

	// for the variable table
	//HFL_DataMgr_TblHandleT var_tableHandle;
	//XULONG var_num_rows,var_row_size;
	//PRADB_rowT_Var4 var_names_row,var_row;
	//XULONG var_i=0;
	XSTATUS status;
	//XUCHAR ch;
	XUCHAR buff[100];

	XLONG start_val,end_val,inc_val, cur_val;
	// row->arg0 - is the variable name

	if(X_OK != PRA_str2ulong(row->arg2,&num_of_rows_to_exec)) return X_ERROR;

	if(X_OK != PRA_str2long(row->arg3,&start_val)) return X_ERROR;
	if(X_OK != PRA_str2long(row->arg4,&inc_val)) return X_ERROR;
	if(X_OK != PRA_str2long(row->arg5,&end_val)) return X_ERROR;

	
	if( (*cur_row_index)+1 + num_of_rows_to_exec > num_rows) return X_ERROR; // cannot execute these rows, as they go beyong the test table
	XDEBUG_FLD_LOG_5_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_ForVar() varName=%s, num_of_rows_to_exec=%lu [%ld:%ld:%ld]",row->arg0,num_of_rows_to_exec,start_val,inc_val,end_val);

	if(row->delay > 0 ) PRA_WaitAbortable(row->delay);	
		
	// looping over all variable instances in the var table
	for(cur_val=start_val;cur_val<=end_val;cur_val+=inc_val){
		// assign all variables a new values
		sprintf(buff,"%ld",cur_val);
		if(X_OK != VARBAG_Write(row->arg0, buff)){status = X_ERROR;break;}

		start_row = (*cur_row_index)+1;

		// this is reported for each new iteration, Xcon - stores the iteration number (starts from 1), and path the vartable
		//PRA_ReportStep2Host(PRA_Step_4Host_For,0,var_i,0,0,0,0,0,0,row->arg0,0,0,1); // TBD - change to ForVar
				
		XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_ForVar() varName=%s, cur_val= %ld",row->arg0,cur_val);

		status = PRARunTestRows(tableHandle,num_rows,row_size,&start_row,num_of_rows_to_exec,ResultsBasePath);

		VARBAG_Read(row->arg0,buff);
		if(X_OK != PRA_str2long(buff,&cur_val)) return X_ERROR;

		// now start_row points to location after the executed range
		if(X_OK != status){ 
			break;
		}
	}
	// lets (try to) clean the variables created by this loop:
	VARBAG_Delete(row->arg0);
		
	(*cur_row_index)+=num_of_rows_to_exec; // point to the last command of the loop, so on the outside we continue exec after the loop
	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_ForVar() finished. status=%s",((X_OK==status)?"OK":"FAIL"));
	return status;
}

static XSTATUS PRA_Step_For				(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XULONG num_of_vars;// in var table
	// row->arg0 - var table name
	XULONG num_of_rows_to_exec; // how many of the following rows, after this for command, the for executes.
	XULONG start_row;

	// for the variable table
	HFL_DataMgr_TblHandleT var_tableHandle;
	XULONG var_num_rows,var_row_size;
	PRADB_rowT_Var4 var_names_row,var_row;
	XULONG var_i=0;
	XSTATUS status;
	XUCHAR ch;

	
	if(X_OK != PRA_str2ulong(row->arg1,&num_of_vars)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg2,&num_of_rows_to_exec)) return X_ERROR;
	
	if( (*cur_row_index)+1 + num_of_rows_to_exec > num_rows) return X_ERROR; // cannot execute these rows, as they go beyong the test table
	

	if(X_OK == PRADB_openTable(row->arg0, &var_num_rows, &var_row_size, &var_tableHandle)){
		if(sizeof(var_row) < var_row_size){
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_For() %s has too much vars",row->arg0);
			PRADB_closeTable(var_tableHandle);
			(*cur_row_index)+=num_of_rows_to_exec; // point to the last command of the loop, so on the outside we continue exec after the loop
			return X_ERROR;
		}
		if(num_rows == 0){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRA_Step_For() no var names defined in %s",row->arg0);
			PRADB_closeTable(var_tableHandle);
			(*cur_row_index)+=num_of_rows_to_exec; // point to the last command of the loop, so on the outside we continue exec after the loop
			return X_OK;
		}
		
		// read the variables names from the first row in the var table
		if(X_OK != PRADB_readRowByIndex(var_tableHandle, var_i, 0, (void*)(&var_names_row))){
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_For() could not read row %lu from vartable",var_i);
			PRADB_closeTable(var_tableHandle);
			(*cur_row_index)+=num_of_rows_to_exec; // point to the last command of the loop, so on the outside we continue exec after the loop
			return X_ERROR;
		}
		
		// this is reported at start of the for loop, Xcon - stores the iteration number (starts from 1)
		
		ch=row->arg0[39];row->arg0[39]=0; // this is for safety, if we have a too long table name
		PRA_ReportStep2Host(PRA_Step_4Host_For,row->delay,num_of_vars,num_of_rows_to_exec,0,0,0,0,0,row->arg0,0,0,0); 
		row->arg0[39]=ch;

		XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_For() vartable=%s, num_of_vars=%lu, num_of_rows_to_exec=%lu",row->arg0,num_of_vars,num_of_rows_to_exec);

		if(row->delay > 0 ) PRA_WaitAbortable(row->delay);	
		
		// looping over all variable instances in the var table
		for(var_i=1;var_i<var_num_rows;var_i++){
			// read instance from var table
			if(X_OK != PRADB_readRowByIndex(var_tableHandle, var_i, 0, (void*)(&var_row))){
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_For() could not read row %lu from vartable",var_i);
				status = X_ERROR;
				break;
			}
			// assign all variables a new values
			if(num_of_vars >=1)
				if(X_OK != VARBAG_Write(var_names_row.var0, var_row.var0)){status = X_ERROR;break;}
			if(num_of_vars >=2)
				if(X_OK != VARBAG_Write(var_names_row.var1, var_row.var1)){status = X_ERROR;break;}
			if(num_of_vars >=3)
				if(X_OK != VARBAG_Write(var_names_row.var2, var_row.var2)){status = X_ERROR;break;}
			if(num_of_vars >=4)
				if(X_OK != VARBAG_Write(var_names_row.var3, var_row.var3)){status = X_ERROR;break;}
			
			start_row = (*cur_row_index)+1;

			// this is reported for each new iteration, Xcon - stores the iteration number (starts from 1), and path the vartable
			PRA_ReportStep2Host(PRA_Step_4Host_For,0,var_i,0,0,0,0,0,0,row->arg0,0,0,1); 

			status = PRARunTestRows(tableHandle,num_rows,row_size,&start_row,num_of_rows_to_exec,ResultsBasePath);
			// now start_row points to location after the executed range
			if(X_OK != status){ 
				break;
			}
		}
		// lets (try to) clean the variables created by this loop:
		if(num_of_vars >=1) VARBAG_Delete(var_names_row.var0);
		if(num_of_vars >=2) VARBAG_Delete(var_names_row.var1);
		if(num_of_vars >=3) VARBAG_Delete(var_names_row.var2);
		if(num_of_vars >=4) VARBAG_Delete(var_names_row.var3);
		
		PRADB_closeTable(var_tableHandle);
		(*cur_row_index)+=num_of_rows_to_exec; // point to the last command of the loop, so on the outside we continue exec after the loop
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_For() finished. status=%s",((X_OK==status)?"OK":"FAIL"));
		return status;
	}
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_For() could not open var table");
	(*cur_row_index)+=num_of_rows_to_exec; // point to the last command of the loop, so on the outside we continue exec after the loop
	return X_ERROR;
}

static XSTATUS PRA_ReportStep2Host(	PRA_StepIds4Host StepId,
									XULONG Delay, // in milis
									XULONG Xcon,
									XULONG Tuner,
									XLONG Speed,
									XULONG SeekMode,
									XLONG Position,
									XULONG WaitTime, // for WaitEOFBOF
									XULONG IsAppend,
									XUCHAR *path1, // [40]
									XUCHAR *path2, // [40]
									XUCHAR *Service, // [20]
									XUCHAR isCurrent // if this is 1, then this is the current operation, being successfully executed by the target, if this is 0, then this is the next operation to be executed by the target after delay
){
	XUCHAR buff[256]; 

	if(g_PRA_isDebugToGUI == FALSE){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Debug to GUI disabled, so PRA_ReportStep2Host is not sending step=%lu",StepId);
		return X_OK;
	}

	memset(buff,0,256);
	
	((XULONG*)buff)[0] = (XULONG) StepId ;
	((XULONG*)buff)[1] = (XULONG) Delay;
	((XULONG*)buff)[2] = (XULONG) Xcon;
	
	((XULONG*)buff)[3] = (XULONG) Tuner;
	((XULONG*)buff)[4] = (XULONG) Speed;
	((XULONG*)buff)[5] = (XULONG) SeekMode;
	
	((XULONG*)buff)[6] = (XULONG) Position;
	((XULONG*)buff)[7] = (XULONG) WaitTime;
	((XULONG*)buff)[8] = (XULONG) IsAppend;
	
	larrtoc((XULONG*)buff,9); // convert endian of longs, to network
	
	if(path1) strncpy((char*)(buff+9*sizeof(XULONG)),(char*)path1,40); // else it is zeroed
	if(path2) strncpy((char*)(buff+9*sizeof(XULONG)+40),(char*)path2,40);// else it is zeroed
	if(Service) strncpy((char*)(buff+9*sizeof(XULONG)+40+40),(char*)Service,20);// else it is zeroed
	
	if(isCurrent==(XUCHAR)1)
		return PRA_AskHost(PRA_Host_CurTargetOp, buff, 0, (XULONG)(0));		
	else
		return PRA_AskHost(PRA_Host_NextTargetOp, buff, 0, (XULONG)(0));		
}

static XSTATUS PRA_Step_StartLive		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	XULONG xCon, xCon_rowID;
	XULONG pids_mask;
	XULONG tuner, demux, decoder;
	char info[20];
		
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	
	if(X_OK != PRA_str2ulong(row->arg3,&pids_mask)) return X_ERROR;
	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartLive(xCon_rowID=%d,stream=%s,service=%s,pids_mask=0x%08lx)",xCon_rowID,row->arg1,row->arg2,pids_mask);
	// first prepare the message for the live start
	if(X_OK != PRA_SetProgramDescStreamConf(&programDescriptor, &streamConfig, xCon_rowID, &tuner, &demux, &decoder, &xCon, row->arg1, row->arg2 ,pids_mask, 0))
		return X_ERROR;

	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_StartLive,
										row->delay, // in milis
										xCon,
										tuner,
										0,
										0,
										0,
										0, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										row->arg2, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	
	sprintf(info,"Tuner:%lu",tuner);
	if(X_OK != PRA_SetTestXcons(xCon,PRA_XconType_LIVE,(XUCHAR*)info)){
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartLive() fail, xCon=%d in use",xCon);
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_StartLive,
								0,//row->delay, // in milis
								xCon,
								tuner,
								0,
								0,
								0,
								0, // for WaitEOFBOF
								0,
								0, // [40]
								0, // [40]
								row->arg2, // [20]
								1);

	status = LiveStartEx(&programDescriptor, &streamConfig, tuner, demux, decoder, xCon);
	if(status != X_OK){
		PRA_UnSetTestXcons(xCon);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartLive Failed");
	}
	DEVMGR_Display();
	return status;
}
static XSTATUS PRA_Step_StopLive		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XULONG xCon,xCon_rowID;
	
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_StopLive(xCon_rowID=%d)",xCon_rowID);
	
	if(X_OK != PRA_GetXconInfo(xCon_rowID,&xCon,0,0,0,0,0)) return X_ERROR;
	
	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_StopLive,
										row->delay, // in milis
										xCon,
										0,
										0,
										0,
										0,
										0, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_StopLive,
								0,//row->delay, // in milis
								xCon,
								0,
								0,
								0,
								0,
								0, // for WaitEOFBOF
								0,
								0, // [40]
								0, // [40]
								0, // [20]
								1);
	status = LiveStop(xCon);
	
	if(status == X_OK){ 
		PRA_UnSetTestXcons(xCon);
	}else{
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StopLive Failed");
	}

	DEVMGR_Display();
	return status;
}
static XSTATUS PRA_Step_StartRec		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	
	XSTATUS status;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	XULONG xCon,xCon_rowID;
	XULONG pids_mask;
	XULONG tuner,demux;
	XH_SS_DESCRIPTOR secScrambling;
	//XTVFSSTATUS	fsStatus;
	//int is;
	XUCHAR fileName[PRAResultsPathLENGTH];
	XUCHAR tmppath[PRAResultsPathLENGTH];
	XULONG is_append;
	char info[60];
	
	if(ResultsBasePath==0) return X_ERROR;
	
	if(row->arg4 && row->arg4[0]!=0 && row->arg4[1]==':') // path is starting with letter: means we dont need a ResultsBasePath
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s",row->arg4);
	else
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s\\%s",ResultsBasePath,row->arg4);
	
	if(X_OK != PRA_path_rel2abs(tmppath, fileName)) return X_ERROR;
	// make if this directory
	if(X_OK != PRA_mkdir(fileName)) return X_ERROR;
	// add the filename to play
	strcat((char*)fileName,"\\STREAM.STR");
	fileName[PRAResultsPathLENGTH-1]=0; // safety
	
	memset(&secScrambling,0,sizeof(secScrambling));
	//secScrambling.isEnable = 0;
	
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	
	if(X_OK != PRA_str2ulong(row->arg3,&pids_mask)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg5,&is_append)) return X_ERROR;
	
	XDEBUG_FLD_LOG_6_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartRec(xCon_rowID=%d,stream=%s,service=%s,pids_mask=0x%8lx,fileName=%s,%s)",xCon_rowID,row->arg1,row->arg2,pids_mask,fileName,((is_append)?"Append":"NotAppend"));
	// first prepare the message for the live start
	if(X_OK != PRA_SetProgramDescStreamConf(&programDescriptor, &streamConfig, xCon_rowID, &tuner, &demux, 0, &xCon, row->arg1, row->arg2 ,pids_mask, is_append))
		return X_ERROR;
	
	
	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_StartRec,
										row->delay, // in milis
										xCon,
										tuner,
										0,
										0,
										0,
										0, // for WaitEOFBOF
										is_append,
										fileName, // [40]
										0, // [40]
										row->arg2, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}	
	sprintf(info,"Tuner:%lu %s",tuner,fileName);
	if(X_OK != PRA_SetTestXcons(xCon,PRA_XconType_REC,(XUCHAR*)info)){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartRec() fail, xCon=%d in use",xCon);
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_StartRec,
								0,//row->delay, // in milis
								xCon,
								tuner,
								0,
								0,
								0,
								0, // for WaitEOFBOF
								is_append,
								fileName, // [40]
								0, // [40]
								row->arg2, // [20]
								1);

	status = RecordStartEx(&programDescriptor,&streamConfig,fileName,&secScrambling,tuner,demux,xCon);
	if(status != X_OK){
		PRA_UnSetTestXcons(xCon);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartRec Failed");
	}

	DEVMGR_Display();
	return status;
}
static XSTATUS PRA_Step_StopRec			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XULONG xCon,xCon_rowID;
	
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_StopRec(xCon_rowID=%d)",xCon_rowID);
	
	if(X_OK != PRA_GetXconInfo(xCon_rowID,&xCon,0,0,0,0,0)) return X_ERROR;
	
	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_StopRec,
										row->delay, // in milis
										xCon,
										0,
										0,
										0,
										0,
										0, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}	
	status = PRA_ReportStep2Host(PRA_Step_4Host_StopRec,
								0,//row->delay, // in milis
								xCon,
								0,
								0,
								0,
								0,
								0, // for WaitEOFBOF
								0,
								0, // [40]
								0, // [40]
								0, // [20]
								1);
	status = RecordStop(xCon);
	
	if(status == X_OK){
		PRA_UnSetTestXcons(xCon);		
	}else{
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StopRec Failed");	
	}
	
	DEVMGR_Display();
	return status;
}
static XSTATUS PRA_Step_StartPlayBack	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	XULONG xCon, xCon_rowID;
	XULONG pids_mask;
	XULONG demux, decoder;
	XH_SS_DESCRIPTOR secScrambling;
	XTVFSSTATUS	fsStatus;
	int is;
	XUCHAR fileName[PRAResultsPathLENGTH];
	XUCHAR tmppath[PRAResultsPathLENGTH];
	
	
	if(ResultsBasePath==0) return X_ERROR;
	
	if(row->arg4 && row->arg4[0]!=0 && row->arg4[1]==':') // path is starting with letter: means we dont need a ResultsBasePath
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s",row->arg4);
	else
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s\\%s",ResultsBasePath,row->arg4);
	
	if(X_OK != PRA_path_rel2abs(tmppath, fileName)) return X_ERROR;
	// check if this is a directory
	fsStatus = XFS_IsDir((char*)fileName,&is);
	if(fsStatus != XTVFS_SUCCEED) return X_ERROR;
	// add the filename to play
	strcat((char*)fileName,"\\STREAM.STR");
	fileName[PRAResultsPathLENGTH-1]=0; // safety
	
	memset(&secScrambling,0,sizeof(secScrambling));
	//secScrambling.isEnable = 0;
	
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	
	if(X_OK != PRA_str2ulong(row->arg3,&pids_mask)) return X_ERROR;
	XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartPlayBack(xCon_rowID=%d,stream=%s,service=%s,pids_mask=0x%8lx,fileName=%s)",xCon_rowID,row->arg1,row->arg2,pids_mask,fileName);
	// first prepare the message for the live start
	if(X_OK != PRA_SetProgramDescStreamConf(&programDescriptor, &streamConfig, xCon_rowID, 0, &demux, &decoder, &xCon, row->arg1, row->arg2 ,pids_mask, 0))
		return X_ERROR;
		
	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_StartPb,
										row->delay, // in milis
										xCon,
										0,
										0,
										0,
										0,
										0, // for WaitEOFBOF
										0,
										fileName, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	if(X_OK != PRA_SetTestXcons(xCon,PRA_XconType_PB,fileName)){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartPlayBack() fail, xCon=%d in use",xCon);
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_StartPb,
								0,//row->delay, // in milis
								xCon,
								0,
								0,
								0,
								0,
								0, // for WaitEOFBOF
								0,
								fileName, // [40]
								0, // [40]
								0, // [20]
								1);
	status = PlayStartEx(&programDescriptor,&streamConfig,fileName,&secScrambling,demux,decoder,xCon, 1000, 
	#ifdef OLD_XTVLITE
	XH_SEEK_FORWARD
	#else
	XH_SEEK_START
	#endif
	,0);
	if(status != X_OK){
		PRA_UnSetTestXcons(xCon);
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StartPlayBack Failed");
	}
	
	DEVMGR_Display();
	return status;
}
static XSTATUS PRA_Step_StopPlayBack	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XULONG xCon,xCon_rowID;
	
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_StopPlayBack(xCon_rowID=%d)",xCon_rowID);
	
	if(X_OK != PRA_GetXconInfo(xCon_rowID,&xCon,0,0,0,0,0)) return X_ERROR;
	
	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_StopPb,
										row->delay, // in milis
										xCon,
										0,
										0,
										0,
										0,
										0, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}	
	status = PRA_ReportStep2Host(PRA_Step_4Host_StopPb,
								row->delay, // in milis
								xCon,
								0,
								0,
								0,
								0,
								0, // for WaitEOFBOF
								0,
								0, // [40]
								0, // [40]
								0, // [20]
								1);
	status = PlayStop(xCon);
	
	if(status == X_OK){
		PRA_UnSetTestXcons(xCon);
	}else{
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_StopPlayBack Failed");	
	}
	
	DEVMGR_Display();
	return status;
}
static XSTATUS PRA_Step_SetSpeed		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XULONG xCon,xCon_rowID;
	XLONG speed;
#ifdef OLD_XTVLITE
	XH_SEEK_MODE direction = XH_SEEK_FORWARD;
#endif
	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	if(X_OK != PRA_str2long(row->arg1,&speed)) return X_ERROR;
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetSpeed(xCon_rowID=%d,speed=%d)",xCon_rowID,speed);
	if(X_OK != PRA_GetXconInfo(xCon_rowID,&xCon,0,0,0,0,0)) return X_ERROR;
	
	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_SetSpeed,
										row->delay, // in milis
										xCon,
										0,
										speed,
										0,
										0,
										0, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}

	status = PRA_ReportStep2Host(PRA_Step_4Host_SetSpeed,
								0,//row->delay, // in milis
								xCon,
								0,
								speed,
								0,
								0,
								0, // for WaitEOFBOF
								0,
								0, // [40]
								0, // [40]
								0, // [20]
								1);

#ifdef OLD_XTVLITE
	if(speed < 0){ direction = XH_SEEK_BACKWARD; speed *= (-1); } 
	status = XH_SetSpeed( xCon, (XULONG)speed, direction );
#else
	status = XH_SetSpeed( xCon, speed);
#endif
	if(status != X_OK){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetSpeed Failed");	
	}
	return status;
}
static XSTATUS PRA_Step_SetPos			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XULONG xConnection,xCon_rowID, seekMode;
	XLONG position;

	XULONG displayPosition1=0,displayPosition2=0, radius=0,expected_pos=0; // these two are optional arguments, if they present then we also will check if setposition operation jumped to the correct area
	// of only radius is present then, we anticipate the displayPosition urselves, basing on position before the jump, and the jump itself.
	// this area is defined as radius ms to each side around displayPosition
	int verification_type = 0; // 0 - no verification, 1 - basing on user radius,expected_pos 2 - based on user radius, and auto calculated expected_pos
	XULONG low,high;

	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg1,&seekMode)) return X_ERROR;
	if(X_OK != PRA_str2long(row->arg2,&position)) return X_ERROR;

	if(X_OK == PRA_str2ulong(row->arg3,&radius)){
		verification_type=2;
		if(X_OK == PRA_str2ulong(row->arg4,&expected_pos))
			verification_type=1;
	}
#ifndef INCLUDE_GET_POSITION_API
	if(verification_type != 0) return X_ERROR; // verification could be done only if get_pos is suported
#endif /* INCLUDE_GET_POSITION_API */
	
	if(verification_type==0){
		XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetPos(xCon_rowID=%lu,seekMode=%lu,pos=%ld)",xCon_rowID,seekMode,position);
	}else if(verification_type==1){	
		XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetPos(xCon_rowID=%lu,seekMode=%lu,pos=%ld,radius=%lu,expected_pos=%lu)",xCon_rowID,seekMode,position,radius,expected_pos);
	}else if(verification_type==2){
		XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetPos(xCon_rowID=%lu,seekMode=%lu,pos=%ld,radius=%lu)",xCon_rowID,seekMode,position,radius);
	}
	if(X_OK != PRA_GetXconInfo(xCon_rowID,&xConnection,0,0,0,0,0)) return X_ERROR;
	
	if(row->delay > 5000 ) {
		status = PRA_ReportStep2Host(PRA_Step_4Host_SetPos,
									row->delay, // in milis
									xConnection,
									radius,
									0,
									seekMode,
									position,
									expected_pos, // for WaitEOFBOF
									verification_type,
									0, // [40]
									0, // [40]
									0, // [20]
									0);
		if(status != X_OK) return X_ERROR;
	}
#ifdef OLD_XTVLITE	
	if(2/*XH_SEEK_END in new*/==seekMode) /* i cant support this mode using old xtvlite*/{
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetPos XH_SEEK_END not supported by this xtvlite");
		return X_ERROR;
	}
	
	
	if(0/*XH_SEEK_START in new*/==seekMode)
		if(position < 0) position = 0;
	
	if(1/*XH_SEEK_CURRENT in new*/==seekMode){
		if(position >= 0) seekMode = (XULONG)XH_SEEK_FORWARD;
		if(position < 0){ seekMode = (XULONG)XH_SEEK_BACKWARD; position *= -1;}
	}
	
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_SetPos,
								0,//row->delay, // in milis
								xConnection,
								radius,
								0,
								seekMode,
								position,
								expected_pos, // for WaitEOFBOF
								verification_type,
								0, // [40]
								0, // [40]
								0, // [20]
								1);
	#ifdef INCLUDE_GET_POSITION_API // before jump
		if(verification_type==2){
			if(XH_OK != XH_GetPosition(xConnection, &displayPosition1)){
				XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_GetPosition before jump Failed");
				return X_ERROR;
			}
		}
	#endif /* INCLUDE_GET_POSITION_API */
	status = XH_Seek( xConnection, (XULONG)position, (XH_SEEK_MODE)seekMode );
	#ifdef INCLUDE_GET_POSITION_API // after jump
		if(verification_type!=0){
			if(XH_OK != XH_GetPosition(xConnection, &displayPosition2)){
				XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_GetPosition after jump Failed");
				return X_ERROR;
			}
		}
	#endif /* INCLUDE_GET_POSITION_API */
#else
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_SetPos,
									0,//row->delay, // in milis
									xConnection,
									radius,
									0,
									seekMode,
									position,
									expected_pos, // for WaitEOFBOF
									verification_type,
									0, // [40]
									0, // [40]
									0, // [20]
									1);
	#ifdef INCLUDE_GET_POSITION_API // before jump
		if(verification_type==2){
			if(XH_OK != XH_GetPosition(xConnection, &displayPosition1)){
				XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_GetPosition before jump Failed");
				return X_ERROR;
			}
		}
	#endif /* INCLUDE_GET_POSITION_API */
	status = XH_Seek( xConnection, position, (XH_SEEK_MODE)seekMode );
	#ifdef INCLUDE_GET_POSITION_API // after jump
		if(verification_type!=0){
			if(XH_OK != XH_GetPosition(xConnection, &displayPosition2)){
				XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "XH_GetPosition after jump Failed");
				return X_ERROR;
			}
		}
	#endif /* INCLUDE_GET_POSITION_API */
#endif

	if(verification_type==2){ // then we have to calculate expected_pos by ourselves
		// not supported yet
		// based on displayPosition1, and the type of the jump, and the start and end legal time.
		expected_pos = displayPosition2; // temporarely
	}
	
	high = expected_pos + radius;
	if(expected_pos>radius)low = expected_pos - radius;
	else low=0;	

	if(status != X_OK){ // the set_pos itself failed
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_SetPos Failed");	
		return X_ERROR;
	}					

	if(verification_type!=0){
		if(displayPosition2 < low || displayPosition2 > high){ // jumped to wrong position
			XDEBUG_FLD_LOG_3_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "Jump is out of threshold(low=%lu,pos=%lu,high=%lu) PRA Step Failed",low,displayPosition2,high);
			status = X_ERROR;
		}else{ // jumped ok
			XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Jump is in threshold(low=%lu,pos=%lu,high=%lu) PRA Step Passed",low,displayPosition2,high);
		}
		
	}

	return status;
}
static XSTATUS PRA_Step_DivideRecording	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XULONG origin, timeOffset;
	XSTATUS status;
	XTVFSSTATUS	fsStatus;
	int is;
	XUCHAR olddir [PRAResultsPathLENGTH];
	XUCHAR newdir [PRAResultsPathLENGTH];
	XUCHAR tmppath[PRAResultsPathLENGTH];
	
	// translate the old & new directory names
	
	if(row->arg0 && row->arg0[0]!=0 && row->arg0[1]==':') // path is starting with letter: means we dont need a ResultsBasePath
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s",row->arg0);
	else
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s\\%s",ResultsBasePath,row->arg0);
	
	if(X_OK != PRA_path_rel2abs(tmppath, olddir)) return X_ERROR;
	// check if this is a directory
	fsStatus = XFS_IsDir((char*)olddir,&is);
	if(fsStatus != XTVFS_SUCCEED) return X_ERROR;
	
	if(row->arg1 && row->arg1[0]!=0 && row->arg1[1]==':') // path is starting with letter: means we dont need a ResultsBasePath
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s",row->arg1);
	else
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s\\%s",ResultsBasePath,row->arg1);
		
	if(X_OK != PRA_path_rel2abs(tmppath, newdir)) return X_ERROR;
	// no need to check if this is a directory, since it is not created yet	
	
	if(X_OK != PRA_str2ulong(row->arg2,&origin)) return X_ERROR;
	if(origin == 2){
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRA_Step_DivideRecording origin=2 not supported");
	}
	if(X_OK != PRA_str2ulong(row->arg3,&timeOffset)) return X_ERROR;
	
	XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_DivideRecording(olddir=%s,newdir=%s,origin=%lu,timeOffset=%lu)",olddir,newdir,origin,timeOffset);
	
	if(row->delay > 5000 ){ 
		status = PRA_ReportStep2Host(PRA_Step_4Host_Divide,
										row->delay, // in milis
										0,
										0,
										0,
										origin,
										0,
										timeOffset, // for WaitEOFBOF
										0,
										olddir, // [40]
										newdir, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_Divide,
										0,//row->delay, // in milis
										0,
										0,
										0,
										origin,
										0,
										timeOffset, // for WaitEOFBOF
										0,
										olddir, // [40]
										newdir, // [40]
										0, // [20]
										1);

	status = DivideStartEx(olddir,newdir,origin,timeOffset);
	if(status != X_OK){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_DivideRecording Failed");	
	}
	return status;
}
static XSTATUS PRA_Step_WaitEOFBOF		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XULONG timeout;
	XULONG xConnection,xCon_rowID;
	XSTATUS status;

	if(X_OK != PRA_str2ulong(row->arg0,&xCon_rowID)) return X_ERROR;
	if(X_OK != PRA_GetXconInfo(xCon_rowID,&xConnection,0,0,0,0,0)) return X_ERROR;
	
	if(X_OK != PRA_str2ulong(row->arg1,&timeout)) return X_ERROR;
	
	XDEBUG_FLD_LOG_2_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_WaitEOFBOF(Xcon=%lu,timeout=%lu)",xConnection,timeout);
	
	if(row->delay > 5000 ) {
		status = PRA_ReportStep2Host(PRA_Step_4Host_WaitEofBof,
										row->delay, // in milis
										xConnection,
										0,
										0,
										0,
										0,
										timeout, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	PRA_ReportStep2Host(PRA_Step_4Host_WaitEofBof,
										0,//row->delay, // in milis
										xConnection,
										0,
										0,
										0,
										0,
										timeout, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										1);
	
	PRA_WaitAbortable(timeout);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	return X_OK;
}

static XSTATUS PRA_Step_Wait		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XULONG timeout;
	XSTATUS status;

	if(X_OK != PRA_str2ulong(row->arg1,&timeout)) return X_ERROR;
	
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_Wait(timeout=%lu)",timeout);

	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_Wait,
										row->delay, // in milis
										0,
										0,
										0,
										0,
										0,
										timeout, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}
	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}	
	PRA_ReportStep2Host(PRA_Step_4Host_Wait,
										0,//row->delay, // in milis
										0,
										0,
										0,
										0,
										0,
										timeout, // for WaitEOFBOF
										0,
										0, // [40]
										0, // [40]
										0, // [20]
										1);
	
	PRA_WaitAbortable(timeout);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	return X_OK;
}


static XSTATUS PRA_Step_BadSectorInFile	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
#ifdef SUPPORT_ATA_RAW_COMMAND
	XSTATUS status;
	XULONG Offset, Num_of_BS, Sectors_Interval;
	XUCHAR fileName[PRAResultsPathLENGTH];
	XUCHAR tmppath[PRAResultsPathLENGTH];
#endif

#ifndef SUPPORT_ATA_RAW_COMMAND
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "SUPPORT_ATA_RAW_COMMAND needed");
	return X_ERROR;
#else
	if(ResultsBasePath==0) return X_ERROR;

	if(X_OK != PRA_str2ulong(row->arg1,&Offset)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg2,&Num_of_BS)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg2,&Sectors_Interval)) return X_ERROR;

	snprintf(tmppath,PRAResultsPathLENGTH,"%s\\%s",ResultsBasePath,row->arg0); // note that here we put a full file name
	if(X_OK != PRA_path_rel2abs(tmppath, fileName)) return X_ERROR;

	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_BadSectorInFile,
										row->delay, // in milis
										0,
										0,
										0,
										Offset,
										(XULONG)Num_of_BS,
										Sectors_Interval, // for WaitEOFBOF
										0,
										fileName, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}

	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}

	status = PRA_ReportStep2Host(PRA_Step_4Host_BadSectorInFile,
										row->delay, // in milis
										0,
										0,
										0,
										Offset,
										(XULONG)Num_of_BS,
										Sectors_Interval, // for WaitEOFBOF
										0,
										fileName, // [40]
										0, // [40]
										0, // [20]
										1);
#ifdef SUPPORT_ATA_RAW_COMMAND
	status = FSTests_Bad_Sector_In_File(fileName, Offset, Num_of_BS, Sectors_Interval);
	if(status != XTVFS_SUCCEED) return X_ERROR;
#endif
	return X_OK;
#endif /* SUPPORT_ATA_RAW_COMMAND */
}
static XSTATUS PRA_Step_Cut				(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XULONG origin, timeOffset;
	XSTATUS status;
	XTVFSSTATUS	fsStatus;
	int is;
	XUCHAR dir [PRAResultsPathLENGTH];
	XUCHAR tmppath[PRAResultsPathLENGTH];

	// translate the directory name
	if(row->arg0 && row->arg0[0]!=0 && row->arg0[1]==':') // path is starting with letter: means we dont need a ResultsBasePath
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s",row->arg0);
	else
		snprintf((char*)tmppath,PRAResultsPathLENGTH,"%s\\%s",ResultsBasePath,row->arg0);
	
	if(X_OK != PRA_path_rel2abs(tmppath, dir)) return X_ERROR;
	// check if this is a directory
	fsStatus = XFS_IsDir((char*)dir,&is);
	if(fsStatus != XTVFS_SUCCEED) return X_ERROR;

	if(X_OK != PRA_str2ulong(row->arg2,&origin)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg3,&timeOffset)) return X_ERROR;

	XDEBUG_FLD_LOG_3_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_Cut(dir=%s,origin=%lu,timeOffset=%lu)",dir,origin,timeOffset);

	if(row->delay > 5000 ){ 
		status = PRA_ReportStep2Host(PRA_Step_4Host_Cut,
										row->delay, // in milis
										0,
										0,
										0,
										origin,
										0,
										timeOffset, // for WaitEOFBOF
										0,
										dir, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}

	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	status = PRA_ReportStep2Host(PRA_Step_4Host_Cut,
										0,//row->delay, // in milis
										0,
										0,
										0,
										origin,
										0,
										timeOffset, // for WaitEOFBOF
										0,
										dir, // [40]
										0, // [40]
										0, // [20]
										1);
	status = CutStartEx(dir,origin,timeOffset);
	if(status != X_OK){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_Cut Failed");	
	}

	return status;
}
static XSTATUS PRA_Step_Rename			(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	//XSTATUS status;

	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}


	return X_OK;
}
static XSTATUS PRA_Step_WaitDiskFull	(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;
	XTVFSSTATUS fs;
	XTVFSSpaceInfo diskInfo;
	XULONG check_delay_ms;
	XULONG number_of_checks=0, max_number_of_checks;

	XULONG ulong1,ulong2;
	XLONG long1,long2;

	if(X_OK != PRA_str2ulong(row->arg1,&check_delay_ms)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg2,&max_number_of_checks)) return X_ERROR;


	if(row->delay > 5000 ){
		status = PRA_ReportStep2Host(PRA_Step_4Host_WaitDiskFull,
										row->delay, // in milis
										0,
										0,
										0,
										0,
										(XULONG)max_number_of_checks,
										check_delay_ms, // for WaitEOFBOF
										0,
										row->arg0, // [40]
										0, // [40]
										0, // [20]
										0);
		if(status != X_OK) return X_ERROR;
	}

	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}
	
	status = PRA_ReportStep2Host(PRA_Step_4Host_WaitDiskFull,
										0, // in milis
										0,
										0,
										0,
										0,
										(XULONG)max_number_of_checks,
										check_delay_ms, // for WaitEOFBOF
										0,
										row->arg0, // [40]
										0, // [40]
										0, // [20]
										1);

	// first argument is the disk letter ("A:") , second argument is a delay in mssecs between each check disk, and third is the number of checks to do, after that this command exits if disk was not full till then (with ERROR)
	if(max_number_of_checks==0)return X_ERROR;

	number_of_checks++;
	fs=XTVFS_DiskFreeSpace((char*)row->arg0,&diskInfo);
	if(fs != XTVFS_SUCCEED){
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_WaitDiskFull XTVFS_DiskFreeSpace ERR=%d",fs);
		return X_ERROR;
	}

	XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);
	XI64GetLong(&diskInfo.disktotalspace,&long2,&ulong2);
	XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_WaitDiskFull(drive:%s,total=0x%08lx%08lx,free=0x%08lx%08lx)",row->arg0,long2,(long)ulong2,long1,(long)ulong1);

	if(long1==0 && ulong1==0)return X_OK; // no free space left

	while((long1!=0 || ulong1!=0) && number_of_checks < max_number_of_checks){

		PRA_WaitAbortable(check_delay_ms);
		if(PRA_IsAbort()){
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
			return X_ERROR; 
		}

		number_of_checks++;
		fs=XTVFS_DiskFreeSpace((char*)row->arg0,&diskInfo);
		if(fs != XTVFS_SUCCEED){
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_Step_WaitDiskFull XTVFS_DiskFreeSpace ERR=%d",fs);
			return X_ERROR;
		}
		XI64GetLong(&diskInfo.diskfreespace,&long1,&ulong1);
		XI64GetLong(&diskInfo.disktotalspace,&long2,&ulong2);
		XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_Step_WaitDiskFull(drive:%s,total=0x%08lx%08lx,free=0x%08lx%08lx)",row->arg0,long2,(long)ulong2,long1,(long)ulong1);
	}

	if(long1==0 && ulong1==0)return X_OK; // no free space left

	// if we here we checked all the times we were allowed
	return X_ERROR;
}

// this holds the message sent to the host, that asks for speed measure
typedef struct PRA_Step_CheckSpeed_msg_{
	XULONG time; // so we know which player to start
	XLONG speed;
	XULONG treshold;
	XUCHAR serviceName[40];
}PRA_Step_CheckSpeed_msg;
static XSTATUS PRA_Step_CheckSpeed		(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index,PRADB_rowT_Test *row,XUCHAR* ResultsBasePath){
	XSTATUS status;

	XUCHAR answer[256];
	PRA_Step_CheckSpeed_msg msg;
	XLONG actual_speed; XULONG timediff;

	memset(answer,0,256);
	memset(&msg,0,sizeof(msg));

	memcpy(msg.serviceName,row->arg0,40);msg.serviceName[39]=0;
	
	if(X_OK != PRA_str2ulong(row->arg1,&msg.time)) return X_ERROR;
	if(X_OK != PRA_str2long(row->arg2,&msg.speed)) return X_ERROR;
	if(X_OK != PRA_str2ulong(row->arg3,&msg.treshold)) return X_ERROR;

	larrtoc((XULONG*)&msg,3); // convert the first 3 values to network endian
	if(sizeof(msg) > 256) return X_ERROR; // if some1 will decide to enlarge it someday :)

	if(row->delay > 5000 ){
		PRA_ReportStep2Host(PRA_Step_4Host_CheckSpeed,row->delay,0,0,msg.speed,0,msg.treshold,msg.time,0,0,0,msg.serviceName,0); 
	}

	PRA_WaitAbortable(row->delay);
	if(PRA_IsAbort()){
		XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA Step Aborted");
		return X_ERROR; 
	}

	status = PRA_AskHost(PRA_Host_CheckSpeed, (XUCHAR*)&msg, answer, (XULONG)(-1));
	if(status != X_OK) return X_ERROR;
	
	// possible answers: OK/FAIL/ERR  and from 6th byte : (long)actual_speed, (ulong)timediff
	
	
	actual_speed = cutol(&answer[6], 4);
	timediff=cutol(&answer[10], 4);
	if(!strcmp((const char*)answer, "OK")){
		XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "CheckSpeed:OK actualSpeed:%ld expectedSpeed:%ld actualTime:%lu expectedTime:%lu",actual_speed,msg.speed,timediff,msg.time);
		return X_OK;
	}else if(!strcmp((const char*)answer, "ERR")){
		XDEBUG_FLD_LOG_4_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "CheckSpeed:FAIL actualSpeed:%ld expectedSpeed:%ld actualTime:%lu expectedTime:%lu",actual_speed,msg.speed,timediff,msg.time);
		return X_ERROR;
	}
	XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "CheckSpeed:ERR");
	return X_ERROR;
}


/* local functions */
// executes one step in the testtable
static XSTATUS PRA_ExecStep(HFL_DataMgr_TblHandleT tableHandle,// handle to the test table
							XULONG num_rows,	// number of rows in this test table
							XULONG row_size,	// row size in the test table (in bytes)
							XULONG *cur_row_index, 		// current executed row index
							PRADB_rowT_Test *row,		// current row
							XUCHAR* ResultsBasePath) // base path of the test
{

	int i;
	// find the requested function and call it
	for(i=0; i < (sizeof(PRA_steps)/sizeof(PRA_fname2fptr)) ; i++){
		if(PRA_steps[i].fptr == 0) break;
		if(!strcmp((const char*)(row->operationName), (const char*)(PRA_steps[i].fname))){
			return ((PRA_steps[i].fptr)(tableHandle,num_rows,row_size,cur_row_index,row,ResultsBasePath));
		}
	}

	if(row->isContinueOnErr == (XUCHAR)0){ 
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_ExecStep(%s) - no such step",row->operationName);
		return X_ERROR;
	}else{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRA_ExecStep(%s) - no such step",row->operationName);
		PRA_STAT_Set(CurTest_num, Warning);
		return X_OK;
	}
	return X_ERROR; // not reached
}
							

// if var starts with a "\%" it is considered as variable, and searched in the varbag, if found value of var is written to val, return ok, if not found we return error
// if var does not start with "\%" function does nothing and returns ok
// var and val may point to the same buffer
// if var=0 or val=0 return error
static XSTATUS PRA_VarEval(XUCHAR* var, XUCHAR* val){
	int pos;
	if(var==0 || val==0) return X_ERROR;
	if(var[0]!='%') return X_OK;
		
	if(X_OK == VARBAG_Find(var+1, &pos)){ // if found
		return VARBAG_ReadIndex(pos, val); // read it
	}
	return X_ERROR;
}

// inits the structure, to all xcon=-1, meaning no resources are yet used (no playback/record/live opened) 
XSTATUS PRA_InitTestXcons(){
	int i;
	char buff[256];
	memset(buff,0,256);
	
	for(i=0;i<PRA_Xcon2typeSize;i++)
		PRA_Xcon2type[i][0]=-1;
		
	((XULONG*)buff)[0] = (XULONG) PRA_Xcon2typeSize ; 
	((XULONG*)buff)[1] = (XULONG)-1;
	larrtoc((XULONG*)buff,2);	
	memcpy(buff+sizeof(XULONG)*2+100,PRA_Xcon2type,sizeof(PRA_Xcon2type));
	larrtoc((XULONG*)(buff+sizeof(XULONG)*2+100), (PRA_Xcon2typeSize)*2);
	
	PRA_AskHost(PRA_ReportXConInfo, (XUCHAR*)buff, 0, (XULONG)(0));
	
	return X_OK;
}
/*type=
#define PRA_XconType_LIVE (0)
#define PRA_XconType_PB (1)
#define PRA_XconType_REC (2) 
call each time you start using this xcon
*/
XSTATUS PRA_SetTestXcons(XULONG Xcon, XLONG type, XUCHAR* infoStr){
	int i;
	char buff[256];
	memset(buff,0,256);
	
	if(type < PRA_XconType_LIVE || type > PRA_XconType_REC) return X_ERROR;
	// first check if this xcon is already in use
	for(i=0;i<PRA_Xcon2typeSize;i++)
		if(PRA_Xcon2type[i][0] == Xcon) return X_ERROR;
	
	for(i=0;i<PRA_Xcon2typeSize;i++)
		if(PRA_Xcon2type[i][0] == -1){ // found unused slot
			PRA_Xcon2type[i][0] = (XLONG)Xcon; 
			PRA_Xcon2type[i][1] = (XLONG)type;
			
			// first long stores the size of the table, and if info string is valid(!=-1), what entry it describes 			
			((XULONG*)buff)[0] = (XULONG) PRA_Xcon2typeSize ; 
			((XULONG*)buff)[1] = (XULONG)((infoStr)?i:-1); 
			larrtoc((XULONG*)buff, 2);
			
			strncpy(buff+sizeof(XULONG)*2,(char*)infoStr,100);
			
			// then comes the table - each row has 2 entries, first stores the xcon (-1 = invalid) and the second stores its type
			memcpy(buff+sizeof(XULONG)*2+100,PRA_Xcon2type,sizeof(PRA_Xcon2type));
			
			 // convert 20 longs
			larrtoc((XULONG*)(buff+sizeof(XULONG)*2+100), (PRA_Xcon2typeSize)*2 + 1);
			
			PRA_AskHost(PRA_ReportXConInfo, (XUCHAR*)buff, 0, (XULONG)(0));
			
			return X_OK;
		}
	return X_ERROR;
}
/* you can call this after you have finished using this xcon, can call with -1, to just send update to the gui
types:
#define PRA_XconType_LIVE (0)
#define PRA_XconType_PB (1)
#define PRA_XconType_REC (2) 
*/
XSTATUS PRA_UnSetTestXcons(XULONG Xcon){
	int i;
	char buff[256];
	memset(buff,0,256);
	
	if((XLONG)Xcon >=0){
		for(i=0;i<PRA_Xcon2typeSize;i++)
			if(PRA_Xcon2type[i][0] == Xcon) PRA_Xcon2type[i][0]=-1;
	}

	((XULONG*)buff)[0] = (XULONG) PRA_Xcon2typeSize ; 
	((XULONG*)buff)[1] = (XULONG)-1;
	larrtoc((XULONG*)buff,2);	
	memcpy(buff+sizeof(XULONG)*2+100,PRA_Xcon2type,sizeof(PRA_Xcon2type));
	larrtoc((XULONG*)(buff+sizeof(XULONG)*2+100), (PRA_Xcon2typeSize)*2);
	
	PRA_AskHost(PRA_ReportXConInfo, (XUCHAR*)buff, 0, (XULONG)(0));
			
	return X_OK;
}
/* when test exits at the midle due to abort or test error, we have to close all its open xcons such as playlive, playback, recordings, which hnormally closed by teststeps*/
static XSTATUS PRA_CloseTestXcons(){
	int i;
	XSTATUS status = X_OK; // if some of the resources failed to close the status will be error, but still will try to close as much as possible
	for(i=0;i<PRA_Xcon2typeSize;i++)
		if(PRA_Xcon2type[i][0] != -1){ // we need to close that resource
			switch(PRA_Xcon2type[i][1]){
				case PRA_XconType_LIVE: 
					if(X_OK != LiveStop((XULONG)PRA_Xcon2type[i][0]))   status = X_ERROR; 
					else PRA_ReportStep2Host(PRA_Step_4Host_StopLive,0,((XULONG)PRA_Xcon2type[i][0]),0,0,0,0,0,0,0,0,0,1);				
					break;
				case PRA_XconType_PB:	
					if(X_OK != PlayStop((XULONG)PRA_Xcon2type[i][0]))   status = X_ERROR; 
					else PRA_ReportStep2Host(PRA_Step_4Host_StopPb,0,((XULONG)PRA_Xcon2type[i][0]),0,0,0,0,0,0,0,0,0,1);								
					break;
				case PRA_XconType_REC: 
					if(X_OK != RecordStop((XULONG)PRA_Xcon2type[i][0])) status = X_ERROR; 
					else PRA_ReportStep2Host(PRA_Step_4Host_StopRec,0,((XULONG)PRA_Xcon2type[i][0]),0,0,0,0,0,0,0,0,0,1);				
					break;
				default: break;
			}	
		PRA_Xcon2type[i][0]=-1; // make this xcon invalid
		}
		PRA_UnSetTestXcons((XULONG)-1); // just send the status to host			
	return status;
}

/* run part of table's rows, starting with row cur_row_index,  run rows_to_exec rows*/
static XSTATUS PRARunTestRows(HFL_DataMgr_TblHandleT tableHandle,XULONG num_rows,XULONG row_size,XULONG *cur_row_index, XULONG rows_to_exec, XUCHAR* ResultsBasePath){
	XULONG last_row_index; // this row is never executed
	PRADB_rowT_Test row;
		
	if(cur_row_index == 0 || ResultsBasePath == 0) return X_ERROR;
	XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRARunTestRows(tableHandle=%d,num_rows=%d,row_size=%d,cur_row_index=%u,rows_to_exec=%u)",tableHandle,num_rows,row_size,*cur_row_index,rows_to_exec);
	
	last_row_index = (*cur_row_index) + rows_to_exec;
	
	for(; *cur_row_index < num_rows && (*cur_row_index) < last_row_index; (*cur_row_index)++){ // run all over steps in the test table
		if(PRA_IsAbort() == TRUE){
			// testset aborted
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestRows() was aborted");
			return X_ERROR;
		}
		if(X_OK != PRADB_readRowByIndex(tableHandle, *cur_row_index, 0, (void*)(&row))){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestRows() could not read row %lu",*cur_row_index);
			return X_ERROR;
		}
		// after loading the row from the test table, we will see if we need to substitute any strings with strings from the varbag
		if((X_OK !=PRA_VarEval(row.arg0,row.arg0)) ||
		   (X_OK !=PRA_VarEval(row.arg1,row.arg1)) ||
		   (X_OK !=PRA_VarEval(row.arg2,row.arg2)) ||
		   (X_OK !=PRA_VarEval(row.arg3,row.arg3)) ||
		   (X_OK !=PRA_VarEval(row.arg4,row.arg4)) ||
		   (X_OK !=PRA_VarEval(row.arg5,row.arg5))){
		   
			if(row.isContinueOnErr == (XUCHAR)0){ 
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestRows() row %lu has not inited variable",*cur_row_index);
				return X_ERROR;
			}else{
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRARunTestRows() row %lu has not inited variable, going to next step",*cur_row_index);
				PRA_STAT_Set(CurTest_num, Warning);
				continue;
			}
		}
		// this will go only to debug, logtool and gui will receive chosen params
		XDEBUG_FLD_LOG_8_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Delay=%lu,PRA_Step_%s(%s,%s,%s,%s,%s,%s)",row.delay,row.operationName,row.arg0,row.arg1,row.arg2,row.arg3,row.arg4,row.arg5);
		
		
		// delay of this command is preformed within each of the commands, so we can extract the params of the command, send them to GUI and then wait
		// executing the step, giving it full control over the test flow
		if(X_OK != PRA_ExecStep(tableHandle,// handle to the test table
								num_rows,	// number of rows in this test table
								row_size,	// row size in the test table (in bytes)
								cur_row_index,// current executed row index
								&row,		// current row
								ResultsBasePath)){	// base path of the test	
			if(row.isContinueOnErr == (XUCHAR)0){ 
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestRows() row %lu, step failed",*cur_row_index);
				return X_ERROR;
			}else{
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRARunTestRows() row %lu, step failed, going to next step",*cur_row_index);
				PRA_STAT_Set(CurTest_num, Warning);
			}
		}		
	}
	XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRARunTestRows(tableHandle=%d,num_rows=%d,row_size=%d,cur_row_index=%u,rows_to_exec=%u) Passed",tableHandle,num_rows,row_size,*cur_row_index,rows_to_exec);
	return X_OK;
}

/* run test testTableName and store results at ResultsBasePath directory*/
static XSTATUS PRARunTest(XUCHAR* testTableName, XUCHAR* ResultsBasePath){
	HFL_DataMgr_TblHandleT tableHandle;
	XULONG num_rows,row_size;
	XULONG i;
	XSTATUS status;

	if(testTableName == 0 || ResultsBasePath == 0) return X_ERROR;
	
	XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRARunTest(testTableName=%s,ResultsBasePath=%s)",testTableName,ResultsBasePath);
		
	if(X_OK == PRADB_openTable(testTableName, &num_rows, &row_size, &tableHandle)){
		if(sizeof(PRADB_rowT_Test) != row_size){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTest() bad row_size");
			PRADB_closeTable(tableHandle);
			return X_ERROR;
		}
		if(num_rows == 0){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRARunTest() no steps defined in testet");
			PRA_STAT_Set(CurTest_num, Warning);
			PRADB_closeTable(tableHandle);
			return X_OK;
		}
		i=0; // start from index 0 - the first row in the table
		status = PRARunTestRows(tableHandle,num_rows,row_size,&i,num_rows/*exec all rows*/,ResultsBasePath);
		PRADB_closeTable(tableHandle);
		return status;
	}
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRARunTest() couldn't open table");
	return X_ERROR;
}





// after receiving the start message from the user, we will run all the tests he requested, one by one
static XSTATUS PRARunTestSet(void){
	HFL_DataMgr_TblHandleT tableHandle;
	XULONG num_rows,row_size;
	PRADB_rowT_TestSet row;
	XULONG i;
	XUCHAR path[PRAResultsPathLENGTH];
	PRA_STAT test_status;
	
	
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "------ Starting PRA ------");
	XDEBUG_FLD_LOG_2_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRARunTestSet(testSetTableName=%s,testSetBasePath=%s)",PRA_Start_msg.testSetTableName,PRA_Start_msg.path);
		
	if(X_OK == PRADB_openTable((XUCHAR*)PRA_Start_msg.testSetTableName, &num_rows, &row_size, &tableHandle)){
		if(sizeof(row) != row_size){
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() bad row_size");
			PRADB_closeTable(tableHandle);
			return X_ERROR;
		}
		if(num_rows == 0){
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() no tests defined in testet");
			PRADB_closeTable(tableHandle);
			return X_ERROR;
		}
		
		PRA_STAT_Init(num_rows);
		
		for(i=0; i < num_rows; i++){ // run all over entries in the testset table
			CurTest_num = i;
			
			if(PRA_IsAbort() == TRUE){
				// testset aborted
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() was aborted");
				break;
			}
			if(X_OK != isDoTest(i,PRA_Start_msg.mask)) continue; // skip this test
			
			// wait a bit between tests
			PRA_Wait(1000);
			
			PRA_STAT_Set(i, Running);
			
			if(X_OK != PRADB_readRowByIndex(tableHandle, i, 0, (void*)(&row))){
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() could not read row %ld",i);
				PRA_STAT_Set(i, Failed);
				PRADB_closeTable(tableHandle);
				return X_ERROR;
			}
			/* load the tests db*/
			snprintf((char*)path,PRAResultsPathLENGTH, "a:\\pra\\%s.ctr",row.TestTablePath);
			if(PRADB_LoadDB((char*)path)!=X_OK){
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() cant load test ctr file: %s",path);
				PRA_STAT_Set(i, Failed);
				continue; // skip this test
			}
			/* run the test */
			snprintf((char*)path,PRAResultsPathLENGTH, "%s\\%s",PRA_Start_msg.path,row.TestFilesPath);
			if(X_OK != PRARunTest(row.TestTableName, path)){ /* table name, and path where to spill the results*/
				// test failed
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() test failed: %s, closing xcons",row.TestTableName);
				if(X_OK != PRA_CloseTestXcons()){
					XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_CloseTestXcons() failed, aborting testset execution");
					PRA_SetAbort();
				}
				PRA_STAT_Set(i, Failed);
			}else{
				// test passed || passed with warning
				
				PRA_STAT_Get(i, &test_status);
				if(test_status != Warning){
					XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() test passed: %s",row.TestTableName);
					PRA_STAT_Set(i, Passed);
				}else{ 
					XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_WARNING | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() test passed with warning: %s",row.TestTableName);
					PRA_STAT_Set(i, Warning);
				}
			}
			// after running the test clear the current execd operaton
			PRA_ReportStep2Host(PRA_Step_4Host_Invalid,0,0,0,0,0,0,0,0,0,0,0,1);
			/* clear the tests db */
			snprintf((char*)path,PRAResultsPathLENGTH, "a:\\pra\\%s.dtr",row.TestTablePath);
			if(PRADB_LoadDB((char*)path)!=X_OK){
				XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() cant load test dtr file: %s",path);
				PRA_STAT_Set(i, Failed);
				break; // its wrong to continue without the destructor
			}	
		}				
		PRA_STAT_Print(tableHandle);
		PRADB_closeTable(tableHandle);
		return X_OK;
	}
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() couldn't open table");
	return X_ERROR;
}

static XSTATUS PRARunTestSetTask(void){
	printf("gidon begin  pra \n");
	is_Created_PRARunTestSetTask = TRUE;
	//XUCHAR alex1[256], alex2[256];
	//HFL_DataMgr_TblHandleT tableHandle;
	//XULONG num_rows,row_size;
	while(1){
	    printf("gidon 2112  pra \n");
		X_NDS_OS_RequestSemaphore(PRA_StartTestRequestSem);
		if(X_OK!=PRA_Start_msg_IsValid()){
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSetTask() bad Start_msg !!!!"); 
		}else{
			if(X_OK!=PRADB_LoadDBs()){
				XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSetTask() PRADB_LoadDBs failed !!!!"); 
			}else{	
			
				if(X_OK != PRARunTestSet()) 
					XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSet() failed !!!!"); 
			/*
				memcpy(alex1,"asdf",5);
				PRA_AskHost(1,alex1,alex2,-1);
				
				if(X_OK == PRADB_openTable(alex2, &num_rows, &row_size, &tableHandle)){
					PRADB_readRowByIndex(tableHandle, 0, 0, alex1);
					PRADB_readRowByROWID(tableHandle, 0, alex1);
					
					PRADB_closeTable(tableHandle);
				}	
			*/
			}
		}
		PRA_TestIsRunning = FALSE;
		PRA_ClearAbort();
		if(X_OK!=PRADB_CleanDBs()){
			XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRARunTestSetTask() PRADB_CleanDBs failed !!!!"); 
		}
	}
	return X_ERROR; /* should never be reached*/
}

/* check if PRA is requested to abort its operation */
static XBOOL PRA_IsAbort(){return g_PRA_isAbort;}
static void PRA_SetAbort(){g_PRA_isAbort = TRUE;}
static void PRA_ClearAbort(){g_PRA_isAbort = FALSE;}

/* this function is called from PRA, and is sending message to the PRA in the Host, it can receive a message back, or just send and forget
	data2host[HARM_MSG_DATA_LEN] is sent to the host, must be allocated
	if dataFromHost!= 0 then it should be allocated to [HARM_MSG_DATA_LEN], in it you are going to receive the answer from host
	if returns failure then check if it is caused by the user, who wants to abort testing using PRA_IsAbort
	message from user will be waited for timeOut milis, if timeOut=-1 then wait will be infinite
	returns X_OK if msg is sent (and responce received) and X_ERROR in case of abort, timeout, or msg not sent, or (not received)
	func_id is the function to be called in the PRA in the host
 */
 
/*
	host send info using: 
	XTVCOMSTATUS MessageParser(void)
		SendMsg2IRD(5,0,200,0 ,item.data); // Alex : remove later
	and target sends using SendMsg2PC
	host has a callback in the GUI, this is how to call it from engine:
	 if(getMsgCBFunc()!=NULL)
		    getMsgCBFunc()((void *)item.data, item.add1);		
	in the GUI: MsgCBFunc()
	
*/

// this function can be used outside the pra task only if it is not expecting data back, if(dataFromHost=0).
XSTATUS PRA_AskHost(XULONG func_id, XUCHAR *data2host, XUCHAR *dataFromHost, XULONG timeOut){
	XSTATUS ret;
	XULONG waitTime = 0;
	// first send message to host
	
	if(dataFromHost != 0){ // only if message is expected to be replied we need to take it into account
		PRA_AskHost_msgId++;
		PRA_AskHost_msgArrived = FALSE;
		PRA_AskHostIsWaiting = FALSE;
	}
	//if(PRA_IsAbort()) return X_ERROR;
	
	if(dataFromHost != 0)PRA_AskHostIsWaiting = TRUE; // signalize the parser, that we are waiting to get a responce from the host
	ret = SendMsg2PC(PRA_app_id,HARM_MSG_DATA_LEN,func_id,(dataFromHost)?PRA_AskHost_msgId:0,data2host);
	if(ret != X_OK){ return X_ERROR; PRA_AskHostIsWaiting = FALSE;}
	
	// if dataFromHost!=0 wait for message that is set by PRA_Parser
	if(dataFromHost != 0){
		
		while((waitTime <= timeOut) || (timeOut==(XULONG)(-1))){
			
			if(PRA_AskHost_msgArrived && (PRA_IsAbort() == FALSE)){
				memcpy(dataFromHost,PRA_AskHost_msg,HARM_MSG_DATA_LEN);
				PRA_AskHost_msgArrived = FALSE;
				PRA_AskHostIsWaiting = FALSE;
				return X_OK;
			}
			
			if(PRA_IsAbort()){
				PRA_AskHostIsWaiting = FALSE;
				return X_ERROR;
			}	
			PRA_Wait(20);
			waitTime+=20;		
		}
		PRA_AskHost_msgArrived = FALSE;
		PRA_AskHostIsWaiting = FALSE;
		return X_ERROR;
	}		
	return X_OK;
} 

/* waits for mili milsecs*/
static void PRA_Wait(XULONG mili){
	XULONG tickWait;
	if(mili == 0) return;
	tickWait = ((tickPerSec * mili) / 1000);
	if(tickWait == 0) tickWait=1; /* make sure that we wait even a bit if we wanted to wait */
	X_NDS_OS_Time_Delay( tickWait ); 
}
/* waits for mili milsecs, can be aborted*/
static void PRA_WaitAbortable(XULONG mili){

	do{
		if(mili >= 200){ PRA_Wait(200); mili-=200;}
		else{ PRA_Wait(mili); mili=0;}
	}while(mili >0 && !PRA_IsAbort());
	
}

static size_t PRAst_min(size_t a, size_t b){
	if(a < b) return a;
	return b;
}

/*class PRA_STAT*/
	/* following functions keep track of the tests run during current testset execution, which are to be run, and which not, their total count in the testset,
	 which passed, failed, and passed with warnings */
	// public:
//	typedef enum PRA_STAT_{	Not_Chosen=0,Chosen,Running,Failed,Warning,Passed,last} PRA_STAT;
//	static XUCHAR* PRA_STAT_str_arr[] = {"Not_Chosen","Chosen","Running","Failed","Warning","Passed" };
	
static XSTATUS PRA_STAT_Init(XULONG testset_num_test) // inits the structures to monitor new testset execution
{
	long i;
	XSTATUS status;
	XUCHAR buff[sizeof(HFL_DataMgr_TblNameT)+PRA_TEST_SET_TABLE_MAXSIZE/8];
	
	PRA_STAT_total=testset_num_test;
	PRA_STAT_total_chosen=0;
	PRA_STAT_total_passed=0;
	PRA_STAT_total_failed=0;
	PRA_STAT_total_warning=0;
	
	memset(PRA_STAT_arr,0,PRA_TEST_SET_TABLE_MAXSIZE); // init all as Not_Chosen
	
	for(i=0;i<PRA_TEST_SET_TABLE_MAXSIZE;i++){
		if(X_OK == isDoTest(i,PRA_Start_msg.mask)){
			PRA_STAT_arr[i] = (XUCHAR)Chosen;
			PRA_STAT_total_chosen++;
		}		
	}	
	// send to host to init all testset info
	memcpy(buff,PRA_Start_msg.testSetTableName,sizeof(HFL_DataMgr_TblNameT));
	memcpy(buff+sizeof(HFL_DataMgr_TblNameT),PRA_Start_msg.mask,PRA_TEST_SET_TABLE_MAXSIZE/8);
	status = PRA_AskHost(PRA_Host_ReportInit, buff, 0, (XULONG)(0));	
	if(status != X_OK) return X_ERROR;
	return X_OK;
}

// a test cn be multiple times set as warning, only one time as error - cause it exits after that, and only 1 time as passed
static XSTATUS PRA_STAT_Set(XULONG Test_num, PRA_STAT status) // set the status of this test
{
	char buff[5];
	if(Test_num < PRA_TEST_SET_TABLE_MAXSIZE){
		PRA_STAT_arr[Test_num] = (XUCHAR)status;
		// now send info to host, to present it in the harm gui
		// need to send testset,table name and status - it will be stored at the host, and presented at need
		
		larrtoc(&Test_num,1); // convert to network endian
		memcpy(buff,&Test_num,4);
		buff[4] = (XUCHAR)status;
		status = PRA_AskHost(PRA_Host_ReportSet, (XUCHAR*)buff, 0, (XULONG)(0));	
		if(status != X_OK) return X_ERROR;
		
		return X_OK;
	}
	return X_ERROR;
}
static XSTATUS PRA_STAT_Get(XULONG Test_num, PRA_STAT *status) // get the status of this test
{
	if(Test_num < PRA_TEST_SET_TABLE_MAXSIZE){
		*status = (PRA_STAT)PRA_STAT_arr[Test_num];
		return X_OK;
	}
	return X_ERROR;
}
static XUCHAR* PRA_STAT2str(PRA_STAT status) // returns status as string
{
	if(status >= Not_Chosen && status < last)
		return (XUCHAR*)(PRA_STAT_str_arr[status]);
	return 0;
}
static XSTATUS PRA_STAT_Print(HFL_DataMgr_TblHandleT tableHandle) // prints the current tests statistics to debug and logtool
{
	PRADB_rowT_TestSet row;
	XULONG i;
	XDEBUG_FLD_LOG_0_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Testing Summary:");
	for(i=0;i<PRA_STAT_total;i++){
		if(X_OK != PRADB_readRowByIndex(tableHandle, i, 0, (void*)(&row))){
			XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_STAT_Print() could not read row %ld",i);
			return X_ERROR;
		}
		XDEBUG_FLD_LOG_3_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "%lu.%s - %s",i,row.TestTableName,PRA_STAT2str((PRA_STAT)PRA_STAT_arr[i]));	
		switch((PRA_STAT)PRA_STAT_arr[i]){
			case Passed:PRA_STAT_total_passed++;break;
			case Failed:PRA_STAT_total_failed++;break;
			case Warning:PRA_STAT_total_warning++;break;
			default: break;
		}
	}

	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "Total chosen:%lu",PRA_STAT_total_chosen);
	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "passed:%lu",PRA_STAT_total_passed);
	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "failed:%lu",PRA_STAT_total_failed);              
	XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "passed with warning:%lu",PRA_STAT_total_warning); 
	return X_OK;                                                                                                       
}
/*class PRA_STAT end*/


/* VARBAG */
static XSTATUS VARBAG_Init() // inits the variable bag 
{
	int i;
	if(VARBAG_is_inited == 1){	// we inited it once - so we need to clear all its vars this time, so we wount have any mem leaks
		for(i=0; i<VARBAG_size; i++){
			if(VARBAG_var_table[i] != 0) free(VARBAG_var_table[i]);
			if(VARBAG_value_table[i]!=0) free(VARBAG_value_table[i]);
		}
	}

	memset(VARBAG_var_table, 0, VARBAG_size);
	memset(VARBAG_value_table, 0, VARBAG_size);
	VARBAG_is_inited = 1;
	return X_OK;
}
static XSTATUS VARBAG_Find(XUCHAR* var_name, int* index) // searches the var bag for this variable, (if var_name=0 then searches for a free slot) if finds returns X_OK and the index of variable in the bag, if index is 0 it will not be returned
{
	int i;	
	if(VARBAG_is_inited == 0) return X_ERROR;
	
	if(var_name == 0){ // looking for a free slot
		for(i=0; i<VARBAG_size; i++)
			if(VARBAG_var_table[i]==0){
				if(index != 0)
					*index = i; 
				return X_OK;
			}
	}else{ // looking for the variable var_name
		for(i=0; i<VARBAG_size; i++)
			if(VARBAG_var_table[i]!=0 && !strcmp((char*)(VARBAG_var_table[i]), (char*)var_name)){
				if(index != 0)
					*index = i; 
				return X_OK;
			}
	}

	return X_ERROR;
}
static XSTATUS VARBAG_Read(XUCHAR* var_name, XUCHAR* value) // returns the value of this varibale if it is found, and X_OK
{
	int index;
	if(value == 0 || VARBAG_is_inited == 0) return X_ERROR;
	if(X_OK != VARBAG_Find(var_name, &index)) return X_ERROR;
	
	if(VARBAG_value_table[index] == 0) return X_ERROR;
	memcpy(value, VARBAG_value_table[index], 100); 
		
	return X_OK;
}
static XSTATUS VARBAG_ReadIndex(int index, XUCHAR* value) // returns the value of varibale at this index, if it is a var, and X_OK
{
	if(value == 0 || VARBAG_is_inited == 0) return X_ERROR;
	if(VARBAG_var_table[index]==0) return X_ERROR; // no such variable	
	
	if(VARBAG_value_table[index] == 0) return X_ERROR; // no value
	memcpy(value, VARBAG_value_table[index], 100); 
		
	return X_OK;
}
static XSTATUS VARBAG_Write(XUCHAR* var_name, XUCHAR* value) // overwrites or creates new variable with this value, X_OK
{
	int index;
	size_t size;
	if(var_name == 0 || value == 0 || VARBAG_is_inited == 0) return X_ERROR;

	if((X_OK == VARBAG_Find(var_name, &index)) || 
	   (X_OK == VARBAG_Find(0, &index))){
		if(VARBAG_var_table[index] == 0){ // thats a new var
			size = PRAst_min(strlen((char*)var_name),99);
			VARBAG_var_table[index] = (XUCHAR*)malloc(size+1);
			if(VARBAG_var_table[index] == 0) return X_ERROR; // malloc failed 	
			memcpy(VARBAG_var_table[index], var_name, size); // store the var_name
			VARBAG_var_table[index][size]='\0';
		}
		if(VARBAG_value_table[index] == 0) 
			VARBAG_value_table[index] = (XUCHAR*)malloc(100);
		if(VARBAG_value_table[index] == 0){
			free(VARBAG_var_table[index]);
			VARBAG_var_table[index] = 0;
			return X_ERROR; // malloc failed 	
		}
			
		memcpy(VARBAG_value_table[index], value, 100); // store the value
		return X_OK;
	}	
	return X_ERROR; // no space left
}
static XSTATUS VARBAG_Delete(XUCHAR* var_name) // deletes this variable, X_OK if success
{
	int index;
	if(var_name == 0 || VARBAG_is_inited == 0); return X_ERROR;
	if(X_OK != VARBAG_Find(var_name, &index)) return X_ERROR;
	if(VARBAG_var_table[index] != 0) free(VARBAG_var_table[index]);
	if(VARBAG_value_table[index]!=0) free(VARBAG_value_table[index]);
	
	VARBAG_var_table[index] = 0; 
	VARBAG_value_table[index]=0;
	return X_OK;
}

static int PRADB_LoadDB_init_loaded = 0; // used to load the PRAinit.ctr DB noly once during STB being alive
static XSTATUS PRADB_LoadDBs() // loads all regular databases using the DM script loader from local disk, if this func fails, know that you have to clean created tables !
{
	XSTATUS status; 
	
	/* load PRAinit.ctr only once */
	if(PRADB_LoadDB_init_loaded == 0){
		if(PRADB_LoadDB("a:\\pra\\PRAinit.ctr")!=X_OK) return X_ERROR;
		PRADB_LoadDB_init_loaded = 1;
	}
	if(PRADB_LoadDB("a:\\pra\\PRAmain.ctr")!=X_OK) return X_ERROR;
	if(PRADB_LoadDB("a:\\pra\\PRAuser.ctr")!=X_OK) return X_ERROR;
	// now open the DB and save its handle
	status = HFL_DataMgr_OpenDB("PRAtestDB", &PRADB_DBhandle, eDMOR_Open_Read_Write);
	if(!HFL_IS_SUCCESS(status))return X_ERROR;
		
	return X_OK;
}

static XSTATUS PRADB_LoadDB(const char* file_name) // returns X_OK if loaded the DB, else prints errors and rets X_ERROR
{
	char endbuff[] = "CloseDB PRAtestDB$";
	HFL_ResultT status; 
	if(file_name == 0)
		return X_ERROR;
		
	if(isFile((XUCHAR*)file_name,1)!=X_OK){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRADB_LoadDB() %s not found",file_name); 
		return X_ERROR;
	}
	status = HFL_DataMgrScriptLoader_LoadTablesToDataMgr_FromFile((char*)file_name);
	if(!HFL_IS_SUCCESS(status)){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_GEN, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRADB_LoadDB() %s failed to load",file_name); 
		// need to close the DB, cause it probably still open in the DM script loader
		HFL_DataMgrScriptLoader_LoadTablesToDataMgr_FromBuffer(endbuff); // and i dont care if this failed.	
		return X_ERROR;
	}
	return X_OK;	
}

static XSTATUS PRADB_CleanDBs() // closes all open tables, and deletes them, and closes DBs, returns X_OK on succ, X_ERROR on failure. should be called after running testset (tabletypes are not deleted)
{
	HFL_ResultT status; 
	XUCHAR table_names[500];
	char delims[] = " ',";
	char *result = NULL;
	
	status = HFL_DataMgr_CloseAllDB(1);
	if(!HFL_IS_SUCCESS(status)) return X_ERROR;
	// now run the destructor that will free tables created by PRAmain and PRAuser
	// open db
	status = HFL_DataMgr_OpenDB("PRAtestDB", &PRADB_DBhandle, eDMOR_Open_Read_Write);
	if(!HFL_IS_SUCCESS(status))return X_ERROR;
	// get all tables names
	status = HFL_DataMgr_GetTablesList(PRADB_DBhandle,(char*)table_names,500);
	if(!HFL_IS_SUCCESS(status))return X_ERROR;
	// delete all tables
	
	if(table_names[0]!=0){
		result = strtok( (char*)table_names, delims );
		while( result != NULL ) {
			// first and last chars of result are ', so we need to disregard them when deleting the table
			if(result[0]!='\0'){
				status = HFL_DataMgr_DeleteTable(PRADB_DBhandle,result);		
			}
		    result = strtok( NULL, delims );
		}
	}
	// close db
	status = HFL_DataMgr_CloseAllDB(1);
	if(!HFL_IS_SUCCESS(status)) return X_ERROR;
	//if(PRADB_LoadDB("a:\\pra\\PRA.dtr")!=X_OK) return X_ERROR; // cleans all open  DB's created for this testes run
	return X_OK;
}

static XSTATUS PRADB_openTable(XUCHAR* table_name, XULONG* num_rows, XULONG* rowBufSize, HFL_DataMgr_TblHandleT* ptableHandle) // opens table, retrieves number of rows in this table, rets X_OK and num_rows, and the table handle for further access
{
	HFL_ResultT status; 
	char buff[2000];
	HFL_DataMgr_Table_DefT*    pTblRowsDef = (HFL_DataMgr_Table_DefT*)buff;
	if(table_name == 0 || ptableHandle == 0) return X_ERROR;
	
	if(strlen((char*)table_name) > 63){
	table_name[63]=0; // for safety against long table names
	}
	
	// get the type of the table
	pTblRowsDef->atFields = (HFL_DataMgr_BufferFieldT*)((char*)pTblRowsDef + sizeof(HFL_DataMgr_Table_DefT)); // hack cause the following func is bad
	status = HFL_DataMgr_GetTypeByTableName((HFL_DataMgr_DBHandleT)PRADB_DBhandle, (char*)table_name, pTblRowsDef);
	if(!HFL_IS_SUCCESS(status)){ 
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRADB_openTable() Failed to get type of table: %s",table_name);
		return X_ERROR;
	}
	if(rowBufSize != 0)
		*rowBufSize = pTblRowsDef->szTotalBuffer;
		
	// open the table
	status = HFL_DataMgr_OpenTable(PRADB_DBhandle, (char*)table_name,  ptableHandle, *pTblRowsDef ,  eDMOR_Open_Read);
	if(!HFL_IS_SUCCESS(status)){ 
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRADB_openTable() Failed to open table: %s",table_name);
		return X_ERROR;
	}
	
	if(num_rows != 0){
		/* get number of rows form the test set table */
		status = HFL_DataMgr_GetNumRows(PRADB_DBhandle, *ptableHandle, num_rows);
		if(!HFL_IS_SUCCESS(status)){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRADB_openTable() Failed to GetNumRows from table %s",table_name);
			HFL_DataMgr_CloseTable(PRADB_DBhandle, *ptableHandle);	
			return X_ERROR;
		}
	}
	return X_OK;
}

static XSTATUS PRADB_readRowByIndex(HFL_DataMgr_TblHandleT tableHandle, XULONG rowIndex, XULONG* prowID, void* prow) // find row by its specific location in the table, rather by its ROWID
{
	HFL_ResultT status; 
	XULONG row_id;
	if(prow == 0) return X_ERROR;
	
	status = HFL_DataMgr_GetSequentialRowNumber(PRADB_DBhandle, tableHandle, rowIndex, &row_id); // retrieve the index of i-th row
	if(!HFL_IS_SUCCESS(status)){
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRADB_readRowByIndex() GetSequentialRowNumber rowindex=%ld failed",rowIndex);	
		return X_ERROR;
	}
	if(prowID!=0) *prowID = row_id;
	
	if(X_OK != PRADB_readRowByROWID(tableHandle, row_id, prow)) return X_ERROR;
	
	return X_OK;
}
static XSTATUS PRADB_readRowByROWID(HFL_DataMgr_TblHandleT tableHandle, XULONG rowID, void* prow)
{
	HFL_ResultT status; 
	if(prow == 0) return X_ERROR;
	
	status = HFL_DataMgr_ReadTableRow(PRADB_DBhandle, tableHandle, rowID, prow);
	if(!HFL_IS_SUCCESS(status)) {
		XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRADB_readRowByROWID() can't read %ld row",rowID);	
		return X_ERROR;
	}
	return X_OK;
}
static XSTATUS PRADB_closeTable(HFL_DataMgr_TblHandleT tableHandle)
{
	HFL_ResultT status; 
	status = HFL_DataMgr_CloseTable(PRADB_DBhandle, tableHandle);
	if(!HFL_IS_SUCCESS(status)) {
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRADB_closeTable() can't close table");	
		return X_ERROR;
	}
	return X_OK;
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

/*this function tells if  test testNumber from the test set should be done by checking the bit array pointed by mask
	returns X_OK if test marked as should be done - if you ask for test number not present in the mask - return X_ERROR
	mask has constant size of TEST_SET_TABLE_MAXSIZE
	tests are counted from 0
*/	
static int isDoTest(XULONG testNumber, XUCHAR* mask)
{
	if(testNumber > PRA_TEST_SET_TABLE_MAXSIZE){
		return X_ERROR;
	}
	// test for specific bit in that mask 
	if(mask[ testNumber / (XULONG)(sizeof(XUCHAR)*8) ] & (XUCHAR)( ((XUCHAR)1) << (XUCHAR)(testNumber % (XULONG)(sizeof(XUCHAR)*8)) )){
		return X_OK;
	}	
	return X_ERROR;
}

static XSTATUS PRA_Start_msg_IsValid(){
	int isNullTerm = 0,i;
	for(i=0; i<PRAResultsPathLENGTH;i++)
		if(PRA_Start_msg.path[i] == 0) isNullTerm = 1;
		
	if(isNullTerm != 1 || PRA_Start_msg.path[0]==0) return X_ERROR;
	isNullTerm = 0;
	
	for(i=0; i<64;i++)
		if(((const XUCHAR* const)PRA_Start_msg.testSetTableName)[i] == 0) isNullTerm = 1;
		
	if(isNullTerm != 1 || ((const XUCHAR* const)PRA_Start_msg.testSetTableName)[0] == 0 ) return X_ERROR;

	return X_OK;
}

/*
	xCon_rowID - in param
	programDescriptor, streamConfig,tuner,demux,decoder,xcon - the out parameter, valid if func returns X_OK
	ServiceTable - contains the pids, and ECMs 
	pids_mask - a mask determines which pids to load from ServiceTable (lsb responsible for the first pid)
	is_append - if 0 means no, 1 means yes (relevant only for record)
*/
static XSTATUS PRA_SetProgramDescStreamConf(XH_PROGRAM_DESCRIPTOR *programDescriptor, XL_STREAM_CONFIG *streamConfig, XULONG xCon_rowID, XULONG *tuner, XULONG *demux, XULONG *decoder, XULONG *xCon, XUCHAR* streamName, XUCHAR* ServiceTableName,XULONG pids_mask, XULONG is_append){
	HFL_DataMgr_TblHandleT tableHandle;
	XULONG num_rows,row_size;
	PRADB_rowT_Service row;
	XULONG i;
	
	
	if(programDescriptor == 0 || ServiceTableName == 0 || streamConfig == 0 || streamName == 0 ||(is_append!=0 && is_append!=1)) return X_ERROR;
	XDEBUG_FLD_LOG_5_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_MILESTONE | XDEBUG_UART_MSG_FLAG, "PRA_SetProgramDesc(xCon_rowID=%d,Service=%s,Stream=%s,mask=0x%lx,append=%ld)",xCon_rowID,ServiceTableName,streamName,pids_mask,is_append);
	
	programDescriptor->isAppend = is_append;
	programDescriptor->numPids = 0;
	programDescriptor->isScrambled = 0;
	
	streamConfig->coding = 0;
	streamConfig->audioType = 0;
	
	// open the ServiceTable
	if(X_OK == PRADB_openTable(ServiceTableName, &num_rows, &row_size, &tableHandle)){
		if(sizeof(row) != row_size){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_SetProgramDesc() bad row_size");
			PRADB_closeTable(tableHandle);
			return X_ERROR;
		}		
		for(i=0; i < num_rows; i++){ // run over all pids in ServiceTable
			if(X_OK != PRADB_readRowByIndex(tableHandle, i, 0, (void*)(&row))){
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_SetProgramDesc() could not read row %ld",i);
				PRADB_closeTable(tableHandle);
				return X_ERROR;
			}
			if( ((pids_mask>>i)&1uL)==1uL){ // this pid is enabled for usage
				programDescriptor->pidList[programDescriptor->numPids].pid = (XUSHORT)row.pid;
				programDescriptor->pidList[programDescriptor->numPids].pidType = (XUSHORT)row.type;
				programDescriptor->pidList[programDescriptor->numPids].ecmPid = (XUSHORT)row.ecm;
				if(row.ecm != (XUSHORT)0x1fff && row.ecm != 0) programDescriptor->isScrambled = 1; 
				programDescriptor->numPids++;
				
				// this is a hack currently, till the xtvlite supports audio and video type per each pid, so currently im setting the coding basing on the last type found for video and audio
				if(row.type == XL_PID_TYPE_VIDEO) streamConfig->coding = row.coding;
				else if(row.type == XL_PID_TYPE_AUDIO) streamConfig->audioType = row.coding;
			}
		}
		PRADB_closeTable(tableHandle);
	}else{
		XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_SetProgramDescStreamConf() fail to open table %s",ServiceTableName);
		return X_ERROR;
	}
	
	// now lets fill the streamConfig
	if(X_OK != PRA_GetStreamInfo(streamName,
							(XULONG*)&streamConfig->transport, 
							(XULONG*)&streamConfig->tuningConfig.FEC,
							(XULONG*)&streamConfig->tuningConfig.symbol_rate,
							0,
						    (XULONG*)&streamConfig->tuningConfig.polarity, 
							0)) return X_ERROR;
	
	if(X_OK != PRA_GetXconInfo(xCon_rowID,xCon,tuner,demux,decoder,(XULONG*)&streamConfig->tuningConfig.frequency,0)) return X_ERROR;

	return X_OK;
}
// retrieves all the parameters of the streamName (put null pointers to skip this data retrieval)
static XSTATUS PRA_GetStreamInfo(XUCHAR* streamName, XULONG *transport, XULONG *FEC, XULONG *symbol_rate, XULONG *playerSmbrate, XULONG *polarity, XULONG *TSRate){
	HFL_DataMgr_TblHandleT tableHandle;
	XULONG num_rows,row_size;
	PRADB_rowT_TS row;
	XULONG i;
	XUCHAR TSTableName[] = "TSTable";
	
	if(streamName == 0) return X_ERROR;
	
	if(X_OK == PRADB_openTable((XUCHAR*)TSTableName, &num_rows, &row_size, &tableHandle)){
		if(sizeof(row) != row_size){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetStreamInfo() bad row_size");
			PRADB_closeTable(tableHandle);
			return X_ERROR;
		}		
		for(i=0; i < num_rows; i++){ // run over all rows in TS table
			if(X_OK != PRADB_readRowByIndex(tableHandle, i, 0, (void*)(&row))){
				XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetStreamInfo() could not read row %ld",i);
				PRADB_closeTable(tableHandle);
				return X_ERROR;
			}
			if(!strcmp((char*)row.streamName,(char*)streamName)){ // we found the stream we wanted
				if(transport)	*transport = row.transport;
				if(FEC)			*FEC = row.fec;
				if(symbol_rate)	*symbol_rate = row.symbolRate;
				if(playerSmbrate)	*playerSmbrate = row.playerSmbrate;			
				if(polarity)	*polarity = row.polarity;
				if(TSRate)		*TSRate = row.TSRate;
				PRADB_closeTable(tableHandle);
				return X_OK;
			}
		}
		PRADB_closeTable(tableHandle);
	}
	XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetStreamInfo() didnt find the stream %s",streamName);
	return X_ERROR; // we didnt find the stream
}
// retrieves all xCon data (put null pointers to skip this data retrieval), by xCon_rowID
static XSTATUS PRA_GetXconInfo(XULONG xCon_rowID, XULONG *xCon, XULONG *tuner, XULONG *demux, XULONG *decoder, XULONG *tunerFreq, XULONG *playerFreq){
	HFL_DataMgr_TblHandleT tableHandle;
	XULONG num_rows,row_size;
	PRADB_rowT_Xcon XCrow;
	PRADB_rowT_TunerFreq TFrow;
	//XULONG i;	
	int tunerFreqTableRow_found = 0;
	XUCHAR TunerFreqTableName[] = "TunerFreqTable";
	XUCHAR XconTableName[] = "XconTable";
	
	if(X_OK == PRADB_openTable((XUCHAR*)XconTableName, &num_rows, &row_size, &tableHandle)){
		if(sizeof(XCrow) != row_size){
			XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetXconInfo() bad row_size in XconTable");
			PRADB_closeTable(tableHandle);
			return X_ERROR;
		}		

		if(X_OK != PRADB_readRowByROWID(tableHandle, xCon_rowID, (void*)(&XCrow))){
			XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetXconInfo() could not read xCon_rowID %ld in XconTable",xCon_rowID);
			PRADB_closeTable(tableHandle);
			return X_ERROR;
		}

		if(xCon)	*xCon = XCrow.xConnection;
		if(demux)	*demux = XCrow.demux;
		if(decoder)	*decoder = XCrow.decoder;
		tunerFreqTableRow_found	= 1;

		PRADB_closeTable(tableHandle);
	}
	
	if(tunerFreqTableRow_found == 0) return X_ERROR;
	
	// if we need more info, from other table
	if(tuner != 0 || tunerFreq != 0 || playerFreq != 0){
		if(X_OK == PRADB_openTable((XUCHAR*)TunerFreqTableName, &num_rows, &row_size, &tableHandle)){
			if(sizeof(TFrow) != row_size){
				XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetXconInfo() bad row_size in TunerFreqTable");
				PRADB_closeTable(tableHandle);
				return X_ERROR;
			}	
			
			if(X_OK != PRADB_readRowByROWID(tableHandle, XCrow.tunerFreqTableRow, (void*)(&TFrow))){
					XDEBUG_FLD_LOG_1_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetXconInfo() could not read rowID %ld in TunerFreqTable",XCrow.tunerFreqTableRow);
					PRADB_closeTable(tableHandle);
					return X_ERROR;
			}
			// we succeed in reading the row, lets extract data from it
			if(tuner)		*tuner = TFrow.tuner;
			if(tunerFreq)	*tunerFreq = TFrow.tunerFreq;
			if(playerFreq)	*playerFreq = TFrow.playerFreq;
			
			PRADB_closeTable(tableHandle);
			return X_OK;
		}	
		XDEBUG_FLD_LOG_0_HARM(NOLOG, DBG_MOD_PLAYREC, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "PRA_GetXconInfo() cant open TunerFreqTable");
		return X_ERROR;
	}
	return X_OK;
}

// parse the string (written as decimal, or as hex notation "0x12341234") to ulong, return X_OK on succ
static XSTATUS PRA_str2long(XUCHAR *str, XLONG *l){
	XULONG ul;
	XLONG sign = 1;
	
	if(str == 0 || l == 0) return X_ERROR;
	if(str[0]=='-'){str++;sign=-1;}
	if(X_OK != PRA_str2ulong(str,&ul)) return X_ERROR;
	if(ul > 2147483648UL/* max long*/) return X_ERROR;
	*l = sign * (XLONG)ul;
	return X_OK;
}

static XSTATUS PRA_str2ulong(XUCHAR *str, XULONG *l){
	if(str == 0 || l == 0) return X_ERROR;
	
	if(str[0]=='0' && (str[1]=='x') && str[2]!='\0'){ // hex notation
		sscanf((const char *)str, "0x%8lx",l);
	}else if(str[0] >= '0' && str[0] <= '9'){ // decimal
		sscanf((const char *)str, "%10ld",l);
	}else 
		return X_ERROR;
	
	return X_OK;
}

//returns X_OK in case it was succesful in creating all the path (or the path already exist)
// path can be of the type a:\ddd\fff\ggg or asd\asd
static XSTATUS PRA_mkdir(XUCHAR *path){	
	XUCHAR tmp;
	int is;
	XTVFSSTATUS	fsStatus;
	XUCHAR *pos = path;
	
	if(path == 0) return X_ERROR;
	if(path[1]==':' && path[2]=='\\')pos+=2; // point to the first slash
	
	while(*pos){
		for(;*pos=='\\' || *pos=='/';pos++); //skip all the slashes
		for(;*pos!='\\' && *pos!='/' && *pos!=0 ;pos++);//skip all the first directory till slash or 0
		tmp = *pos; *pos=0;// temporarely put zero to this location 
		
		fsStatus = XFS_IsDir((char*)path,&is);
		if(fsStatus == XTVFS_SUCCEED && is==0) return X_ERROR; // then it exists and not a directory
		if(is != 1 || fsStatus != XTVFS_SUCCEED){
			fsStatus = XTVFS_MkDir((char*)path);
			if(fsStatus != XTVFS_SUCCEED) return X_ERROR;
		}	
		*pos = tmp;// restore the slash
	}	
	return X_OK;
}
// reads the relative path, and writes to the path without the .. and .
static XSTATUS PRA_path_rel2abs(XUCHAR *relpath, XUCHAR *path){
	XTVFSSTATUS	fsStatus;
	XUCHAR tmp, tmprelpath[100];
	XUCHAR *pos = tmprelpath;
	XUCHAR *start;
	XUCHAR dirs[10][20]; // 10 dirs each 20 chars
	int i=0;
	memset(dirs,0,200);
	
	if(relpath == 0 || path == 0 || relpath[0]==0) return X_ERROR;

	
	// first lets find out if we deal with a relative path, if so lets find what it is
	if(relpath[1]==':') // ordinary path start with drive letter
		strncpy((char*)tmprelpath,(const char*)relpath,100);
	else{ // a relative path to current location in file system		
		fsStatus = XTVFS_getCWD((char*)tmprelpath);
		if(fsStatus != XTVFS_SUCCEED) return X_ERROR;
		strcat((char*)tmprelpath,(const char*)relpath);
	}
	path[0]=relpath[0];path[1]=relpath[1];path[2]=0; // copy the drive letter to the result path
	pos+=2;// point to the first slash
	
	while(1){
		for(;*pos=='\\' || *pos=='/';pos++); //skip all the slashes
		start = pos;
		if(!(*start))break;
		for(;*pos!='\\' && *pos!='/' && *pos!=0 ;pos++);//skip all the first directory till slash or 0
		tmp = *pos; *pos=0;// temporarely put zero to this location 
		if(i>=10)return X_ERROR;
		if(start[0] == '.' && start[1] == '.'){ // ..
			if(i==0) return X_ERROR;
			else i--;
			dirs[i][0]=0;
		}else if(start[0] == '.'){/*nothing*/} // .
		else {strncpy((char*)(dirs[i]),(const char*)start,20);dirs[i][19]=0;i++;}
		*pos = tmp;// restore the slash	
	}
	// write the total path
	for(i=0;i<9 && dirs[i][0]!=0;i++){
		strcat((char*)path,"\\");
		strcat((char*)path,(const char*)(dirs[i]));
	}
	
	return X_OK;
}
#endif /*PRA*/

