/*****************************************************************************
\INCLUDE FILES
\*****************************************************************************/
/* System include files */

// #define XDEBUG_LEVEL_FATAL_ENABLE
// #define XDEBUG_LEVEL_ERROR_ENABLE
// #define XDEBUG_LEVEL_WARNING_ENABLE
// #define XDEBUG_LEVEL_CAUTION_ENABLE
// #define XDEBUG_LEVEL_MILESTONE_ENABLE
// #define XDEBUG_LEVEL_LOW_REPORT_ENABLE
// #define XDEBUG_LEVEL_HIGH_REPORT_ENABLE
// #define XDEBUG_LEVEL_ALL_OLD_ENABLE
// #define XDEBUG_LEVEL_MSG_ENABLE
// #define XDEBUG_LEVEL_API_ENABLE
// #define XDEBUG_LEVEL_EVN_ENABLE

#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
//#include "xtvtypes.h"
#include "fsbastests.h"
#include "xdebug_ng.h"
#include "harmonizer.h"
#include "harmutil.h"
#include "xhdebug.h"
#include "fstestdef.h"
#include "xporting.h"
//#include "alarm.h"
#include "ms_pdl.h"
#include "priorities.h"
#include "index_converter.h"
#include "harm_pdl.h"
#include "fsbastestsApi.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#ifdef DSS_PLATFORM
#define SYSTEM 	"(DSS)"
#else
#define SYSTEM 	"(DVB)"
#endif

int EOF_FLAG;
int FINISHED_FLAG;
PDL_EVENT       ERROR_FLAG/*=PDL_EVENT_IDLE*/;
PDL_FSM_STATE   STATE_FLAG/*=SM_IDLE_STATE*/;

//const char *hpdl_ver_version_str = "0.0.0.0";

//XDEBUG_DEFINE_VAR(HPDL)
XDEBUG_DEFINE_FILE("pdl_tests.c", HARM)

/*****************************************************************************\
\Constants
\*****************************************************************************/
//static const char *LLT_VersionString = "@(#) " __FILE__ " " __DATE__ " " SYSTEM;

XSTATUS PDL_API_Stop_DL(XCONNECTION xcon);

void fsm_nfy_running(XCONNECTION	       xcon,XBOOL      isRunning)
{
	XSTATUS xstatus = XSTATUS_OK;
	XDEBUG_DEFINE_FUNC(fsm_nfy_running);
	XDEBUG_HIGH_REPORT_0(0u,"fsm_nfy_running");
	xstatus = PDL_API_Stop_DL(xcon);
	if(xstatus)
	{
		XDEBUG_HIGH_REPORT_0(0u,"FAILED TO STOP DL.......");
		return;
	}
	if(isRunning)
		RUNNING_FLAG=1;
}
void fsm_nfy_eof(XCONNECTION	       xcon,XBOOL      eof)
{
	XSTATUS xstatus = XSTATUS_OK;
	
	XDEBUG_DEFINE_FUNC(fsm_nfy_eof);
	XDEBUG_HIGH_REPORT_0(0u,"fsm_nfy_eof");
	XDEBUG_HIGH_REPORT_0(0u,"WAIT  SECONDS AFTER EOF REACHED.......");
	/*X_NDS_OS_Time_Delay (sec2Wait*delay);*/
	xstatus = PDL_API_Stop_DL(xcon);
	if(xstatus)
	{
		XDEBUG_HIGH_REPORT_0(0u,"FAILED TO STOP DL.......");
		return;
	}
	if(eof)
		EOF_FLAG=1;
}

void fsm_nfy_error(XCONNECTION	       xcon,PDL_EVENT      error_state_status,PDL_FSM_STATE State)
{

	XDEBUG_DEFINE_FUNC(fsm_nfy_error);
	XDEBUG_HIGH_REPORT_2(0u,"ERROR_FLAG=%d  STATE_FLAG=%d",error_state_status,State);

	ERROR_FLAG=error_state_status;
	STATE_FLAG=State;
	
}

void fsm_nfy_finished(XCONNECTION	       xcon,XBOOL      isFINISHED)
{
	
	XDEBUG_DEFINE_FUNC(fsm_nfy_finished);
	XDEBUG_HIGH_REPORT_0(0u,"fsm_nfy_finished");
	if(isFINISHED)
	{
		FINISHED_FLAG=1;
		RUNNING_FLAG=0;
		EOF_FLAG=0;
	}
}


XSTATUS wait_till_finished(void)
{
	int delay;
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	while((!FINISHED_FLAG)/*&&(!ERROR_FLAG)*/)
	{
		 X_NDS_OS_Time_Delay (3*delay);
	}
	////InitXconArray();
	if(ERROR_FLAG)
	{		
		FINISHED_FLAG=0;
		ERROR_FLAG=0;
		return XSTATUS_ERROR;
	}
	FINISHED_FLAG=0;
	ERROR_FLAG=0;
	return XSTATUS_OK;
}

void wait_till_eof(void)
{
	int delay;
	XDEBUG_DEFINE_FUNC(wait_till_running);
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	while((!EOF_FLAG)&&(!ERROR_FLAG))
	{
		XDEBUG_HIGH_REPORT_0(0u,"STILL WAITING EOF");
		X_NDS_OS_Time_Delay (5*delay);
	}
	XDEBUG_HIGH_REPORT_0(0u,"EOF REACHED");
	
	//ERROR_FLAG=0;
}
void wait_till_running(int timeToWaitAfterRunning/*XCONNECTION xcon*/)
{
	int delay;
	XDEBUG_DEFINE_FUNC(wait_till_running);
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	while((!RUNNING_FLAG)&&(!ERROR_FLAG))
	{
		XDEBUG_HIGH_REPORT_0(0u,"STILL WAITING");
		X_NDS_OS_Time_Delay (5*delay);
	}
	X_NDS_OS_Time_Delay (timeToWaitAfterRunning*delay);
	//ERROR_FLAG=0;
	XDEBUG_HIGH_REPORT_0(0u,"NO WAITING ANYMORE");
	
}

XSTATUS InitPdlTestParam(char *itemExtInfo,
				  char*dirDestinationPath,
				  char *download_src_url,
				  char *dest_file,									 
				  char *data_file,
				  char *append_to_file,
				  char *download_source_offset,
				  char *download_source_length)
{		
	int fs;
	int len;
	XDEBUG_DEFINE_FUNC(InitPdlTestParam)

	FINISHED_FLAG=0;
	EOF_FLAG=0;
	RUNNING_FLAG=0;
	ERROR_FLAG=PDL_EVENT_IDLE;
	fs=XTVFS_MkDir(dirDestinationPath);
	strcpy(gDestFileTemp,dest_file);
	
	len = snprintf(NULL, 0,"download_src_url=\"%s\"  data_file=\"%s\" packet_size=\"%d\" append_to_file=\"%s\" dest_file=\"%s\" download_source_offset=\"%s\" download_source_length=\"%s\"  ",
						download_src_url,
						data_file,	
						188,
						append_to_file,
						dest_file,
						download_source_offset,
						download_source_length
			           );
	XDEBUG_HIGH_REPORT_1(0u,"len=%d",len);
	if(len+50 >500)
			return XSTATUS_ERROR;		
	snprintf(itemExtInfo,len+1,"download_src_url=\"%s\"    data_file=\"%s\" append_to_file=\"%s\" dest_file=\"%s\" download_source_offset=\"%s\" download_source_length=\"%s\"     ",
	download_src_url,
	data_file,	
	append_to_file,
	dest_file,
	download_source_offset,
	download_source_length);

	if(strcmp(data_file,"false")==0)
	{
		snprintf(itemExtInfo,len+50,"%s packet_size=\"%d\" ",itemExtInfo,PACKET_SIZE);
	}

	return XSTATUS_OK;	
}


XSTATUS PDL_OF_TOC_Test(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test);
	XCONNECTION xcon;

#ifdef HARMONIZER_CONFIG_LLT_ON
	XDEBUG_HIGH_REPORT_0(0u,"SET THE IP PARAMS ");
	X_NDS_OS_Time_Delay(45 * X_NDS_OS_Time_Tick_Per_Sec());
	XDEBUG_HIGH_REPORT_0(0u,"45 sec finished ");
#endif
	
	InitPdlTestParam(itemExtInfo,
						"A:\\TRAILOR",
						"http://10.201.251.211/trailor.nff",
						"A:\\TRAILOR\\TOC.DAT",						
						"true",
						"false",
						"0",
						"BC");	
	InitXconArray();
	xstatus=FSM_PDL_InitFSM(&xcon,0);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	
	if(wait_till_finished(/*msg.fsm->xcon*/))
	{
		//resetXcon(xcon);
		return XSTATUS_ERROR;
	}
		
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	return xstatus;
}
XSTATUS PDL_OF_indexobj_Test(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];
	char filename[100];
	char mdFileDirectory[50];
	unsigned long streamFileSize;
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(PDL_OF_indexobj_Test);
	
	InitXconArray();

	InitPdlTestParam
		(
			itemExtInfo,
			"A:\\TRAILOR",
			"http://10.201.251.211/trailor.nff",
			"A:\\TRAILOR\\INDEXOBJ.NFF",
			"true",
			"false",			
			"510E744",
			"3EB9E"
		);
	xstatus=FSM_PDL_InitFSM(&xcon,0); 	
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	if(xstatus)
		return xstatus;
	if(wait_till_finished(/*msg.fsm->xcon*/))
	{
		//resetXcon(xcon);
		return XSTATUS_ERROR;
	}
		
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED DL xstatus=%lu",xstatus);
	
	strcpy(filename,"A:\\TRAILOR\\INDEXOBJ.NFF");
	strcpy(mdFileDirectory,"A:\\TRAILOR");
	streamFileSize=84993672/*510E688*/;
	//xstatus = ImportNffFile(PDL_XCONN,filename,mdFileDirectory,streamFileSize);


	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	return xstatus;
}

XSTATUS PDL_OF_str_Test(int sec2Wait,XBOOL eof)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(PDL_OF_str_Test);
	
	
	InitXconArray();
	InitPdlTestParam
		(
			itemExtInfo,
			"A:\\TRAILOR",
			"http://10.201.251.211/trailor.nff",
			"A:\\TRAILOR\\5D9.STR",
			"false",
			"false",
			"BC",
			"510E688"
		);
	xstatus=FSM_PDL_InitFSM(&xcon,sec2Wait);
	if(xstatus)
		return xstatus;
	if(!eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon,/*NULL*/ fsm_nfy_running);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	if(xstatus)
		return xstatus;
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon,NULL );
		if(xstatus)
			return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		if(xstatus)
			return xstatus;
	}
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	//if(wait_till_finished(/*msg.fsm->xcon*/))
	//{
	//	//resetXcon(xcon);
	//	return XSTATUS_ERROR;
	//}
		
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	return xstatus;
}
XSTATUS PDL_OF_TOC_Test_Tailor_str_With_Stop_DL(int sec2Wait,XBOOL eof)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];		
	int delay;
	XCONNECTION xcon;
	
	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test_Asset4_str_With_Stop_DL);
	InitXconArray();
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!START!!!!!!!!");		
	InitPdlTestParam(itemExtInfo,
						"A:\\TRAILOR",
						"http://10.201.251.211/trailor.nff",
						"A:\\TRAILOR\\5D9.STR",											
						"false",
						/*"true"*/"false",
						"BC",
						"510E688"
						);
	
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!START!!!!!!!!");
	xstatus=FSM_PDL_InitFSM(&xcon,sec2Wait); 	
	if(xstatus)
		return xstatus;

	if(eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, fsm_nfy_running);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;
	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	if(xstatus)
		return xstatus;

	
	
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
	return XSTATUS_OK;
}

XSTATUS PDL_OF_TOC_Test_Asset4(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test_Asset4);
	
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!START !!!!!!!!");	
	InitXconArray();
	xstatus=InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset4_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						"A:\\ASSET4\\TOC.DAT",						
						"true",
						"false",
						"0",
						"BC");
	if(xstatus==XSTATUS_ERROR)
	{
		XDEBUG_HIGH_REPORT_1(0u,"!!!!!!xstatus=%d !!!!!!!!",xstatus);	
		return XSTATUS_ERROR;
	}
	xstatus=FSM_PDL_InitFSM(&xcon,0); 
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;
	
	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	if(wait_till_finished(/*msg.fsm->xcon*/))
	{
		//resetXcon(xcon);
		return XSTATUS_ERROR;
	}
		
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!FINISHED!!!!! xstatus=%lu",xstatus);
	return xstatus;
	
}

XSTATUS PDL_OF_TOC_Test_Asset4_index(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	
	char filename[100];
	char mdFileDirectory[50];
	unsigned long streamFileSize=0;
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test_Asset4_index);
	InitXconArray();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!START!!!!!!!!");		
	if(InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset4_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						"A:\\ASSET4\\INDEXOBJ.NFF",						
						"true",
						"false",
						"1361FA10",
						"53DD9"))
						return XSTATUS_ERROR;
	xstatus=FSM_PDL_InitFSM(&xcon,0); 	
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	if(xstatus)
		return xstatus;	
	if(wait_till_finished(/*msg.fsm->xcon*/))
	{
		//resetXcon(xcon);
		return XSTATUS_ERROR;
	}			
	strcpy(filename,"A:\\ASSET4\\INDEXOBJ.NFF");
	strcpy(mdFileDirectory,"A:\\ASSET4");
	streamFileSize=325187924;	
	//xstatus=ImportNffFile(PDL_XCONN,filename,mdFileDirectory,streamFileSize);

	
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!FINISHED!!!!!  xstatus=%lu",xstatus);
	return xstatus;
}
XSTATUS ImportNffFile2MDI(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char filename[100];
	char mdFileDirectory[50];
	unsigned long streamFileSize=0;

	XDEBUG_DEFINE_FUNC(ImportNffFile2MDI);
	strcpy(filename,"A:\\ASSET4\\INDEXOBJ.NFF");
	strcpy(mdFileDirectory,"A:\\ASSET4");
	streamFileSize=325187924;	
	//xstatus=ImportNffFile(PDL_XCONN,filename,mdFileDirectory,streamFileSize);

	
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!FINISHED!!!!!  xstatus=%lu",xstatus);
	return xstatus;

}
XSTATUS PDL_OF_TOC_Test_Asset4_str(int sec2Wait,XBOOL eof)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test_Asset4_str);	
	InitXconArray();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!START!!!!!!!!");		
	if(InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset4_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						"A:\\ASSET4\\ASSET4.STR",						
						"false",
						"false",
						"BC",
						"1361F954"))
						return 1;
	xstatus=FSM_PDL_InitFSM(&xcon,sec2Wait); 	
	if(xstatus)
		return xstatus;
	/*if(eof)
	{*/
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon,NULL);
		if(xstatus)
			return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		if(xstatus)
	/*		return xstatus;
	}
	else 
	{*/
		/*xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		if(xstatus)
		return xstatus;*/
	/*}	*/
	

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;
	
	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);

	//if(wait_till_finished(/*msg.fsm->xcon*/))
	//{
	//	//resetXcon(xcon);
	//	return XSTATUS_ERROR;
	//}
		
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!FINISHED!!!!!! xstatus=%lu",xstatus);
	return xstatus;
}
XSTATUS PDL_OF_TOC_Test_Asset4_str_With_Stop_DL(int sec2Wait,XBOOL eof)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];		
	int delay;
	XCONNECTION xcon;
	
	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test_Asset4_str_With_Stop_DL);
	InitXconArray();
	delay = X_NDS_OS_Time_Tick_Per_Sec();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!START!!!!!!!!");		
	InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",						
						"http://10.63.108.1/asset4_clr.nff",
						"A:\\ASSET4\\ASSET4.STR",						
						"false",
						"false",
						"BC",
					/*	"510E688"*/
						"1361F954");
	//					return XSTATUS_ERROR;
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!!START!!!!!!!!");
	xstatus=FSM_PDL_InitFSM(&xcon,sec2Wait); 	
	if(xstatus)
		return xstatus;

	if(eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	else if((!eof)/*NULL*/ && (sec2Wait==0))
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, fsm_nfy_running);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;
	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	if(xstatus)
		return xstatus;

	
	
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
	return XSTATUS_OK;
}

XSTATUS PDL_OF_TOC_Test_Asset4_Part_Str(int sec2Wait,XBOOL eof)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];
	char length[10];
	char offset[10];
	char filename[50];
	xtvfsMode mode;
	XCONNECTION xcon;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XULONG offsetFile;
	XULONG lengthFile;
	XTVFSFileStatus info;

	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test_Asset4_str);	
	strcpy(filename,"A:\\ASSET4\\ASSET4.STR");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	InitXconArray();
	/*xstatus=FSTests_OpenFile(filename,&handleLocal,mode);
	xstatus=XTVFS_GetSize(handleLocal,&maxOffset);*/
	xstatus=XTVFS_stat(filename, &info);	
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
	offsetFile= sizeLow+188;

	lengthFile= 325187924-sizeLow;
	sprintf(length,"%lX",lengthFile);
	sprintf(offset,"%lX",offsetFile);
	XDEBUG_HIGH_REPORT_2(0u," lengthFile=%s offsetFile=%s ",length,offset);		
	if(InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset4_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						filename,						
						"false",
						"true",
						offset/*"BC"*/,
						length/*"1361F954"*/))
						return 1;
	xstatus=FSM_PDL_InitFSM(&xcon,sec2Wait); 	
	if(xstatus)
		return xstatus;
	if(eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, fsm_nfy_running);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;
	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	if(xstatus)
		return xstatus;

		XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
	return XSTATUS_OK;
}
XSTATUS PDL_OF_TOC_Test_Trailor_Part_Str(int sec2Wait,XBOOL eof)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];
	char length[10];
	char offset[10];
	char filename[50];
	xtvfsMode mode;
	XCONNECTION xcon;
	XLONG           sizeHigh;
    XULONG          sizeLow;
	XULONG offsetFile;
	XULONG lengthFile;
	XTVFSFileStatus info;

	XDEBUG_DEFINE_FUNC(PDL_OF_TOC_Test_Asset4_str);	
	strcpy(filename,"A:\\TRAILOR\\5D9.STR");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	InitXconArray();
	/*xstatus=FSTests_OpenFile(filename,&handleLocal,mode);
	xstatus=XTVFS_GetSize(handleLocal,&maxOffset);*/
	xstatus=XTVFS_stat(filename, &info);	
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
	offsetFile= sizeLow+188;

	lengthFile= 84993672-sizeLow;
	sprintf(length,"%lX",lengthFile);
	sprintf(offset,"%lX",offsetFile);
						
	XDEBUG_HIGH_REPORT_2(0u," lengthFile=%s offsetFile=%s ",length,offset);		
	if(InitPdlTestParam(itemExtInfo,
						"A:\\TRAILOR",
						"http://10.201.251.211/trailor.nff",
						"A:\\TRAILOR\\5D9.STR",						
						"false",
						"true",
						offset/*"BC"*/,
						length/*"1361F954"*/))
						return 1;
	xstatus=FSM_PDL_InitFSM(&xcon,sec2Wait); 	
	if(xstatus)
		return xstatus;
	if(eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, fsm_nfy_running);
		if(xstatus)
		return xstatus;
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		if(xstatus)
		return xstatus;
	}
	
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	if(xstatus)
		return xstatus;
	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	if(xstatus)
		return xstatus;
	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	if(xstatus)
		return xstatus;

		XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
	return XSTATUS_OK;
}
