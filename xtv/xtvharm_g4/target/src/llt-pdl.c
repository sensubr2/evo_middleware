/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================
Description:
~~~~~~~~~~~~

\*****************************************************************************/

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"
#include "xdebug_ng.h"
#include "ms_pdl.h"
#include "lowleveltests.h"
#include "llt-pdl.h"
#include "xtvfsapi.h"
#include "xporting.h"
XDEBUG_DEFINE_FILE(__FILE__, LLT);
#define	MAX_ALLOWED_LENGTH  32

XSTATUS wait_till_finished(void);
void dir(char* root, char* PATTERN);

/*****************************************************************************\
\Private Declartions
\*****************************************************************************/
XSTATUS	PB_FORWARD(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig, char *filename, XLONG position, XH_SEEK_MODE mode, char *fileName);
XSTATUS	PB_BACKWARD(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig, char *filename, XLONG position, XH_SEEK_MODE mode, char *fileName);

XSTATUS LLT_PDL_STR_ASSET4_Part_And_PB(void);
/*****************************************************************************\
\Public Implementions
\*****************************************************************************/
void LLT_PDL_TOC_TRAILOR(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];		
	int i;
	XCONNECTION xcon;

	XDEBUG_DEFINE_FUNC(LLT_PDL_TOC_TRAILOR);

	XDEBUG_HIGH_REPORT_0(0u,"SET THE IP PARAMS ");
	for (i=0;i<=60;i++)
	{
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
		if((i%10)==0)
			XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_TOC_TRAILOR %d seconds passed",i);
	}
	XDEBUG_HIGH_REPORT_0(0u,"60 sec finished ");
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
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus =wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);
		
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	
XDEBUG_EXIT_POINT_N:
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_TOC_TRAILOR, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_TOC_TRAILOR, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
		
}
void LLT_PDL_TOC_ASSET4(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_TOC_ASSET4);
	
	
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_TOC_ASSET4 %d seconds passed",10);
	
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
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus=FSM_PDL_InitFSM(&xcon,0); 
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);
	xstatus = wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);
		
XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!FINISHED!!!!! xstatus=%lu",xstatus);
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_TOC_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_TOC_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");

	
}
void LLT_PDL_INDEX_TRAILOR(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];
	char filename[100];
	char mdFileDirectory[50];
	unsigned long streamFileSize;
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_INDEX_TRAILOR);
	
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_INDEX_TRAILOR %d seconds passed",10);
	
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
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);
		
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED DL xstatus=%lu",xstatus);
	
	strcpy(filename,"A:\\TRAILOR\\INDEXOBJ.NFF");
	strcpy(mdFileDirectory,"A:\\TRAILOR");
	streamFileSize=84993672/*510E688*/;
	//xstatus = ImportNffFile(PDL_XCONN,filename,mdFileDirectory,streamFileSize);

	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);

XDEBUG_EXIT_POINT_N:
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_INDEX_TRAILOR, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_INDEX_TRAILOR, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
	
}
void LLT_PDL_STR_TRAILOR(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_TRAILOR);
	
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"%LLT_PDL_STR_TRAILOR %d seconds passed",10);
	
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
	xstatus=FSM_PDL_InitFSM(&xcon,0);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL/*fsm_nfy_running*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);
	xstatus = wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);	
XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_STR_TRAILOR, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_STR_TRAILOR, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
	
}
void LLT_PDL_STR_TRAILOR_START(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_TRAILOR_START);
	
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"%LLT_PDL_STR_TRAILOR %d seconds passed",10);
	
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
	xstatus=FSM_PDL_InitFSM(&xcon,0);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL/*fsm_nfy_running*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);
	
XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_STR_TRAILOR_START, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_STR_TRAILOR_START, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
		
}
void LLT_PDL_TRAILOR_START_T14(void)
{
	int i;
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XCONNECTION xcon=0;
	XDEBUG_DEFINE_FUNC(LLT_PDL_TRAILOR_START_T14);
		
	XDEBUG_HIGH_REPORT_0(0u,"SET ip 16 xstatus=%lu");
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);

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
	xstatus=FSM_PDL_InitFSM(&xcon,60);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, /*NULL*/fsm_nfy_running);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	for(i=0;i<6;i++)
	{
		
		XERR_GO(xstatus == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*20);
		LLT_PDL_SRT_PB_TRAILOR();
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_SetSpeed(0, 30000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_SetSpeed(0, 1000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_SetSpeed(0, 30000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_SetSpeed(0, 1000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_StopPlay(0/*xcon*/);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);

		xstatus = LLT_PDL_TRAILOR_APPEND_NOT_TEST();
		
	}
	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*60);
	LLT_PDL_SRT_PB_TRAILOR();
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*180);
	xstatus = LLT_StopPlay(0/*xcon*/);
XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_TRAILOR_START_T14, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_TRAILOR_START_T14, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");

}
void LLT_PDL_TRAILOR_START_T15(void)
{
	int i;
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XCONNECTION xcon=0;
	XDEBUG_DEFINE_FUNC(LLT_PDL_TRAILOR_START_T15);
		
	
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
	xstatus=FSM_PDL_InitFSM(&xcon,30);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, /*NULL*/fsm_nfy_running);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	
	for(i=0;i<6;i++)
	{
		//xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
		XERR_GO(xstatus == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*20);
		LLT_PDL_SRT_PB_TRAILOR();
		xstatus = LLT_SetSpeed(0, 1000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);
		xstatus = LLT_SetSpeed(0, 2000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_SetSpeed(0, 6000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_SetSpeed(0, 12000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_SetSpeed(0, 30000);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);
		xstatus = LLT_StopPlay(0/*xcon*/);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);
		xstatus = LLT_PDL_TRAILOR_APPEND_NOT_TEST();
		
	}
	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*120);
	LLT_PDL_SRT_PB_TRAILOR();
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*180);
	xstatus = LLT_StopPlay(0/*xcon*/);
XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_TRAILOR_START_T15, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_TRAILOR_START_T15, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
	
}
void LLT_PDL_TRAILOR_START_T16(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	XCONNECTION xcon=0;
	XDEBUG_DEFINE_FUNC(LLT_PDL_TRAILOR_START_T16);
		
	
	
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
	xstatus=FSM_PDL_InitFSM(&xcon,30);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, /*NULL*/fsm_nfy_running);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = LLT_PDL_SRT_PB_TRAILOR();
	XERR_GO(xstatus == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);
	
	xstatus = LLT_SetSpeed(0, 2000);
	XERR_GO(xstatus == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);
	
	xstatus = LLT_PDL_TRAILOR_APPEND_NOT_TEST();
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = LLT_SetSpeed(0, 1000);
	XERR_GO(xstatus == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*150);

	xstatus = LLT_SetSpeed(0, -2000);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*75);
	
	xstatus = LLT_StopPlay(0/*xcon*/);
	
	LLT_PDL_SRT_PB_TRAILOR();
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*180);
	xstatus = LLT_StopPlay(0/*xcon*/);
XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"FINISHED xstatus=%lu",xstatus);
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_TRAILOR_START_T16, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_TRAILOR_START_T16, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
	
}
void LLT_PDL_INDEX_ASSET4(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	
	char filename[100];
	char mdFileDirectory[50];
	unsigned long streamFileSize=0;
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_INDEX_ASSET4);

	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_INDEX_ASSET4 %d seconds passed",10);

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
						{
						LLT_SetTestResult(LLT_PDL_INDEX_ASSET4, E_LLT_TEST_STATUS_FAILED);
						return;
						}
	xstatus=FSM_PDL_InitFSM(&xcon,0); 	
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);

	strcpy(filename,"A:\\ASSET4\\INDEXOBJ.NFF");
	strcpy(mdFileDirectory,"A:\\ASSET4");
	streamFileSize=325187924;	
	//xstatus=ImportNffFile(PDL_XCONN,filename,mdFileDirectory,streamFileSize);
	
XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!FINISHED!!!!!  xstatus=%lu",xstatus);
	
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_INDEX_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_INDEX_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
	
}
void LLT_PDL_STR_ASSET4(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_ASSET4);	
	
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_STR_ASSET4 %d seconds passed",10);

	InitXconArray();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!START!!!!!!!!");		
	
	xstatus=InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset5_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						"A:\\ASSET4\\ASSET4.STR",						
						"false",
						"false",
						"BC",
						//"38F5B223");//"38F5B2DF");//"38F5B39B");
						//"1361F954");
						"12E34F00");
	XERR_GO(xstatus == XSTATUS_OK);					

	xstatus=FSM_PDL_InitFSM(&xcon,0/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon,NULL /*fsm_nfy_running*/);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL /*fsm_nfy_eof*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);
	xstatus =wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);
		
	
	XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!LLT_PDL_STR_ASSET4 FINISHED!!!!!  xstatus=%lu",xstatus);
	
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_STR_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_STR_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
	
}

void LLT_PDL_DELAY_70_SEC(void)
{
	XDEBUG_DEFINE_FUNC(LLT_PDL_DELAY_70_SEC);	
	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_70_SEC %d seconds passed",0);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*70);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_70_SEC %d seconds passed",45);

	LLT_SetTestResult(LLT_PDL_DELAY_70_SEC, E_LLT_TEST_STATUS_PASSED);

}
void LLT_PDL_DELAY_45_SEC_1(void)
{
	XDEBUG_DEFINE_FUNC(LLT_PDL_DELAY_45_SEC_1);	
	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_45_SEC_1 %d seconds passed",0);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*45);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_45_SEC_1 %d seconds passed",45);

	LLT_SetTestResult(LLT_PDL_DELAY_45_SEC_1, E_LLT_TEST_STATUS_PASSED);

}
void LLT_PDL_DELAY_25_SEC_2(void)
{
	XDEBUG_DEFINE_FUNC(LLT_PDL_DELAY_25_SEC_2);	
	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_25_SEC_2 %d seconds passed",0);
	X_NDS_OS_Time_Delay(25 * X_NDS_OS_Time_Tick_Per_Sec());	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_25_SEC_2 %d seconds passed",45);

	LLT_SetTestResult(LLT_PDL_DELAY_25_SEC_2, E_LLT_TEST_STATUS_PASSED);

}
void LLT_PDL_DELAY_45_SEC_3(void)
{
	XDEBUG_DEFINE_FUNC(LLT_PDL_DELAY_45_SEC_3);	
	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_45_SEC_3 %d seconds passed",0);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*45);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_45_SEC_3 %d seconds passed",45);

	LLT_SetTestResult(LLT_PDL_DELAY_45_SEC_3, E_LLT_TEST_STATUS_PASSED);
}
void LLT_PDL_DELAY_45_SEC_4(void)
{
	XDEBUG_DEFINE_FUNC(LLT_PDL_DELAY_45_SEC_4);	
	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_45_SEC_4 %d seconds passed",0);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*45);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_DELAY_45_SEC_4 %d seconds passed",45);

	LLT_SetTestResult(LLT_PDL_DELAY_45_SEC_4, E_LLT_TEST_STATUS_PASSED);
}
void LLT_PDL_STR_ASSET4_60_SEC_DL(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_ASSET4_60_SEC_DL);	
			
	InitXconArray();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!START!!!!!!!!");		
	
	xstatus=InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset4_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						"A:\\ASSET4\\ASSET4.STR",						
						"false",
						"false",
						"BC",
						"1361F954");
	XERR_GO(xstatus == XSTATUS_OK);					

	xstatus=FSM_PDL_InitFSM(&xcon,0/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL/*fsm_nfy_running*/);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL /*fsm_nfy_eof*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	//xstatus =wait_till_finished(/*msg.fsm->xcon*/);
	//XERR_GO(xstatus == XSTATUS_OK);

	LLT_SetTestResult(LLT_PDL_STR_ASSET4_60_SEC_DL, E_LLT_TEST_STATUS_PASSED);
	LLT_SetResume(LLT_PDL_DELAY_45_SEC_4);
	//XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_STR_ASSET4_60_SEC_DL %d seconds passed",0);
	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*45);	
	//XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_STR_ASSET4_60_SEC_DL %d seconds passed  !!!REBOOTING!!!",45);
	////ResetSTB();	
	//LLT_Reboot();
	return;			
	
XDEBUG_EXIT_POINT_N:
	
	LLT_SetTestResult(LLT_PDL_STR_ASSET4_60_SEC_DL, E_LLT_TEST_STATUS_FAILED);
			
	
}
void LLT_PDL_STR_ASSET4_DL_START(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_ASSET4_DL_START);	
			
	InitXconArray();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!START!!!!!!!!");		
	
	xstatus=InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset4_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						"A:\\ASSET4\\ASSET4.STR",						
						"false",
						"false",
						"BC",
						"1361F954");
	XERR_GO(xstatus == XSTATUS_OK);					

	xstatus=FSM_PDL_InitFSM(&xcon,60/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, /*NULL*/fsm_nfy_running);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL /*fsm_nfy_eof*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);



	LLT_SetTestResult(LLT_PDL_STR_ASSET4_DL_START, E_LLT_TEST_STATUS_PASSED);

	return;		
	
XDEBUG_EXIT_POINT_N:
	
	LLT_SetTestResult(LLT_PDL_STR_ASSET4_DL_START, E_LLT_TEST_STATUS_FAILED);
			
	return;
}
/*  This test download 30 sec of asset4, it delete the asset4 that was download before and start it again.
    Then it continue download of the event with append till it be able to play 50 seconds,
	Then it start to playback the event*/
void LLT_PDL_STR_ASSET4_PB(void)
{
	XSTATUS xstatus = XSTATUS_OK;	
	char itemExtInfo[500];	
	int i;
	XCONNECTION xcon;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_ASSET4_PB);	
	

	InitXconArray();
	XDEBUG_HIGH_REPORT_0(0u,"!!!!!!!!START!!!!!!!!");		
	
	xstatus=InitPdlTestParam(itemExtInfo,
						"A:\\ASSET4",
						"http://10.63.108.1/asset4_clr.nff",
						//"http://10.63.108.1/asset3_clr.nff",
						"A:\\ASSET4\\ASSET4.STR",						
						"false",
						"false",
						"BC",
						"1361F954");
	XERR_GO(xstatus == XSTATUS_OK);					

	xstatus=FSM_PDL_InitFSM(&xcon,30/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon,/*NULL*/ fsm_nfy_running);
	XERR_GO(xstatus == XSTATUS_OK);
	
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL /*fsm_nfy_eof*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	
	for (i=0;i<3;i++)
	{   				
		xstatus=LLT_PDL_STR_ASSET4_Part();
		XERR_GO(xstatus == XSTATUS_OK);				
	}
	xstatus = LLT_PDL_START_PB_ASSET4();
	XERR_GO(xstatus == XSTATUS_OK);	
	//xstatus =LLT_PDL_STR_ASSET4_Part_And_PB();

	for (i=0;i<3;i++)
	{   				
		xstatus=LLT_PDL_STR_ASSET4_Part();
		XERR_GO(xstatus == XSTATUS_OK);				
	}

	XDEBUG_EXIT_POINT_N:
	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!LLT_PDL_STR_ASSET4_PB FINISHED!!!!!  xstatus=%lu",xstatus);
	
	if (xstatus == XSTATUS_OK)
	{
		LLT_SetTestResult(LLT_PDL_STR_ASSET4_PB, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		LLT_SetTestResult(LLT_PDL_STR_ASSET4_PB, E_LLT_TEST_STATUS_FAILED);
	}	
	dir("A:","*");
	return;
}
void	LLT_PDL_PB_ASSET4_1000_1(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\ASSET4\\ASSET4.STR";

	XDEBUG_DEFINE_FUNC(LLT_PDL_PB_ASSET4_1000_1);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_PB_ASSET4_1000_1 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*700);
	status = LLT_StopPlay(xcon);
XDEBUG_EXIT_POINT_N:
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_PB_ASSET4_1000_1 passed successfully");
		LLT_SetTestResult(LLT_PDL_PB_ASSET4_1000_1, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_PB_ASSET4_1000_1 failed!");
		LLT_SetTestResult(LLT_PDL_PB_ASSET4_1000_1, E_LLT_TEST_STATUS_FAILED);
	}
	
	return;	
}
//XSTATUS	LLT_PDL_START_PB_ASSET4()
//{
//	
//	XSTATUS status ;
//	XCONNECTION 	xcon = 0;
//	XULONG demux = 0;
//	XULONG decoder = 0;
//	XULONG tuner = 0;
//	XULONG position = 0;
//	XH_PROGRAM_DESCRIPTOR programDescriptor;
//	XL_STREAM_CONFIG streamConfig;
//	char streamsPath[MAX_ALLOWED_LENGTH];
//	char fileName[MAX_ALLOWED_LENGTH]="A:\\ASSET4\\ASSET4.STR";
//
//	XDEBUG_DEFINE_FUNC(LLT_PDL_PB_ASSET4_1000_1);
//
//	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
//	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_PB_ASSET4_1000_1 %d seconds passed",10);
//
//	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
//	XERR_GO(status == XSTATUS_OK);
//
//    status = LLT_GetStreamConfig("PDL", &streamConfig);
//	XERR_GO(status == XSTATUS_OK);
//
//    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
//	XERR_GO(status == XSTATUS_OK);
//		
//	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
//	XERR_GO(status == XSTATUS_OK);
//	
//XDEBUG_EXIT_POINT_N:
//	
//	if (status == XSTATUS_OK)
//	{
//		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_PB_ASSET4_1000_1 passed successfully");
//		LLT_SetTestResult(LLT_PDL_PB_ASSET4_1000_1, E_LLT_TEST_STATUS_PASSED);
//	}
//	else
//	{
//		XDEBUG_ERROR_0(0u, "Test LLT_PDL_PB_ASSET4_1000_1 failed!");
//		LLT_SetTestResult(LLT_PDL_PB_ASSET4_1000_1, E_LLT_TEST_STATUS_FAILED);
//	}
//	
//	return status;	
//}
void	    LLT_PDL_Rbt_Drg_PB_ASSET4_1(void)
{
	unsigned long tickPerSec;
	unsigned long delayTick;
	tickPerSec=X_NDS_OS_Time_Tick_Per_Sec();
	delayTick=tickPerSec*140;
	X_NDS_OS_Time_Delay(delayTick);
	LLT_SetTestResult(LLT_PDL_Rbt_Drg_PB_ASSET4_1, E_LLT_TEST_STATUS_PASSED);
	LLT_SetResume(LLT_PDL_LOOP2_ASSET4);
	//ResetSTB();
	
	dir("A:","*");
	
	LLT_Reboot();
	return;	

}
/*Test name Kind  Action  ON Speed Number of the action*/
void	    LLT_PDL_PB_ASSET4_1000_2(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\ASSET4\\ASSET4.STR";

	XDEBUG_DEFINE_FUNC(LLT_PDL_PB_ASSET4_1000_2);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_PB_ASSET4_1000_2 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*300);
	status = LLT_StopPlay(xcon);
XDEBUG_EXIT_POINT_N:
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_PB_ASSET4_1000_2 passed successfully");
		LLT_SetTestResult(LLT_PDL_PB_ASSET4_1000_2, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_PB_ASSET4_1000_2 failed!");
		LLT_SetTestResult(LLT_PDL_PB_ASSET4_1000_2, E_LLT_TEST_STATUS_FAILED);
	}
	
	return;	
}
void	LLT_STR_PB_PDL_ASSET4(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\ASSET4\\ASSET4.STR";

	XDEBUG_DEFINE_FUNC(LLT_STR_PB_PDL_ASSET4);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_STR_PB_PDL_ASSET4 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);

	status = PB_FORWARD(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,fileName);
	XERR_GO(status == XSTATUS_OK);
	status = PB_BACKWARD(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,fileName);
	XERR_GO(status == XSTATUS_OK);
	


XDEBUG_EXIT_POINT_N:
	status = LLT_StopPlay(xcon);
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_STR_PB_PDL_ASSET4 passed successfully");
		LLT_SetTestResult(LLT_STR_PB_PDL_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_LivePauseSimulation failed!");
		LLT_SetTestResult(LLT_STR_PB_PDL_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}
	dir("A:","*");
		
}
XSTATUS	LLT_PDL_START_PB_ASSET4(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\ASSET4\\ASSET4.STR";

	XDEBUG_DEFINE_FUNC(LLT_STR_PB_PDL_ASSET4);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_STR_PB_PDL_ASSET4 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);

XDEBUG_EXIT_POINT_N:
	
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_START_PB_ASSET4 passed successfully");
		//LLT_SetTestResult(LLT_PDL_START_PB_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_START_PB_ASSET4 failed!");
		//LLT_SetTestResult(LLT_PDL_START_PB_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}
	return status;	
}
void	LLT_PDL_START_PB_ASSET4_Test12(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\ASSET4\\ASSET4.STR";

	XDEBUG_DEFINE_FUNC(LLT_PDL_START_PB_ASSET4_Test12);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	//XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_START_PB_ASSET4_Test12 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);

XDEBUG_EXIT_POINT_N:
	
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_START_PB_ASSET4_Test12 passed successfully");
		LLT_SetTestResult(LLT_PDL_START_PB_ASSET4_Test12, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_START_PB_ASSET4_Test12 failed!");
		LLT_SetTestResult(LLT_PDL_START_PB_ASSET4_Test12, E_LLT_TEST_STATUS_FAILED);
	}
	
}
void	LLT_PDL_START_PB_TRAILOR_Test13(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\TRAILOR\\5D9.STR";

	XDEBUG_DEFINE_FUNC(LLT_PDL_START_PB_TRAILOR_Test13);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	//XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_START_PB_ASSET4_Test12 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "TRAILOR", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);

XDEBUG_EXIT_POINT_N:
	
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_START_PB_TRAILOR_Test13 passed successfully");
		LLT_SetTestResult(LLT_PDL_START_PB_TRAILOR_Test13, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_START_PB_TRAILOR_Test13 failed!");
		LLT_SetTestResult(LLT_PDL_START_PB_TRAILOR_Test13, E_LLT_TEST_STATUS_FAILED);
	}
	
}
XSTATUS	LLT_PDL_SRT_PB_TRAILOR()
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\TRAILOR\\5D9.STR";

	XDEBUG_DEFINE_FUNC(LLT_PDL_START_PB_TRAILOR_Test13);
	
	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "TRAILOR", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);

XDEBUG_EXIT_POINT_N:
	
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_SRT_PB_TRAILOR passed successfully");
		
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_SRT_PB_TRAILOR failed!");
		
	}
	return status;	
}
void	LLT_PDL_START_PB_Test12_2(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\ASSET4\\ASSET4.STR";

	XDEBUG_DEFINE_FUNC(LLT_PDL_START_PB_Test12_2);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	//XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_START_PB_ASSET4_Test12 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*60);	
XDEBUG_EXIT_POINT_N:
	
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_START_PB_Test12_2 passed successfully");
		LLT_SetTestResult(LLT_PDL_START_PB_Test12_2, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_START_PB_Test12_2 failed!");
		LLT_SetTestResult(LLT_PDL_START_PB_Test12_2, E_LLT_TEST_STATUS_FAILED);
	}
	
}
void	LLT_PDL_START_PB_Test13_2(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\TRAILOR\\5D9.STR";

	XDEBUG_DEFINE_FUNC(LLT_PDL_START_PB_Test13_2);

	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	//XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_START_PB_ASSET4_Test12 %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "TRAILOR", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*60);	
XDEBUG_EXIT_POINT_N:
	
	
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_START_PB_Test13_2 passed successfully");
		LLT_SetTestResult(LLT_PDL_START_PB_Test13_2, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_START_PB_Test13_2 failed!");
		LLT_SetTestResult(LLT_PDL_START_PB_Test13_2, E_LLT_TEST_STATUS_FAILED);
	}

}
void	LLT_STR_PB_PDL_TRAILOR(void)
{
	
	XSTATUS status ;
	XCONNECTION 	xcon = 0;
	XULONG demux = 0;
	XULONG decoder = 0;
	XULONG tuner = 0;
	XH_PROGRAM_DESCRIPTOR programDescriptor;
	XL_STREAM_CONFIG streamConfig;
	char fileName[MAX_ALLOWED_LENGTH]="A:\\TRAILOR\\5D9.STR";

	XDEBUG_DEFINE_FUNC(LLT_STR_PB_PDL_ASSET4);

	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);	
	XDEBUG_HIGH_REPORT_1(0u,"LLT_STR_PB_PDL_TRAILOR %d seconds passed",10);

	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "TRAILOR", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);
	//X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);
	
	status = PB_FORWARD(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,fileName);
	XERR_GO(status == XSTATUS_OK);
	status = PB_BACKWARD(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,fileName);
	XERR_GO(status == XSTATUS_OK);
		
//######################################
	/*strcpy(fileName,"A:\\ASSET4\\ASSET4.STR");
	status = LLT_GetDevices(LLT_CONNECTION_TYPE_PLAYBACK, 0, &xcon, &tuner, &demux, &decoder);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetStreamConfig("PDL", &streamConfig);
	XERR_GO(status == XSTATUS_OK);

    status = LLT_GetProgramDescriptor("PDL", "ASSET4", &programDescriptor);
	XERR_GO(status == XSTATUS_OK);
		
	status = LLT_StartPlay(xcon, &programDescriptor, demux, decoder, &streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);
	LLT_SetSpeed(xcon, -1000);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);
	status = LLT_StopPlay(xcon);*/
//#######################################
XDEBUG_EXIT_POINT_N:
	status = LLT_StopPlay(xcon);
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_STR_PB_PDL_TRAILOR passed successfully");
		LLT_SetTestResult(LLT_STR_PB_PDL_TRAILOR, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_STR_PB_PDL_TRAILOR failed!");
		LLT_SetTestResult(LLT_STR_PB_PDL_TRAILOR, E_LLT_TEST_STATUS_FAILED);
	}
	
}
void LLT_PDL_STOP_PB(void)
{
	XSTATUS status ;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STOP_PB);
	status = LLT_StopPlay(0/*xcon*/);
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_STOP_PB passed successfully");
		LLT_SetTestResult(LLT_PDL_STOP_PB, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_STOP_PB failed!");
		LLT_SetTestResult(LLT_PDL_STOP_PB, E_LLT_TEST_STATUS_FAILED);
	}
}
void	PB_FF_6_BW_2_FF_4(void)
{
	XSTATUS status ;
	XCONNECTION xcon=0;
	int i=0;
	XDEBUG_DEFINE_FUNC(PB_FF_6_BW_2_FF_4);

	status = LLT_SetSpeed(xcon, 6000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*15);

	for (i=0;i<5;i++)
	{
		status = LLT_SetSpeed(xcon, -2000);
		XERR_GO(status == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);

		status = LLT_SetSpeed(xcon, 0);
		XERR_GO(status == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);

		status = LLT_SetSpeed(xcon, 4000);
		XERR_GO(status == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*15);
	}

XDEBUG_EXIT_POINT_N:
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test PB_FF_6_BW_2_FF_4 passed successfully");
		LLT_SetTestResult(PB_FF_6_BW_2_FF_4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test PB_FF_6_BW_2_FF_4 failed!");
		LLT_SetTestResult(PB_FF_6_BW_2_FF_4, E_LLT_TEST_STATUS_FAILED);
	}
	

}
void	PB_FF_6_BW_2_FF_4_TEST13(void)
{
	XSTATUS status ;
	XCONNECTION xcon=0;
	int i=0;
	XDEBUG_DEFINE_FUNC(PB_FF_6_BW_2_FF_4_TEST13);

	status = LLT_SetSpeed(xcon, 6000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*15);

	for (i=0;i<5;i++)
	{
		status = LLT_SetSpeed(xcon, -2000);
		XERR_GO(status == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);

		status = LLT_SetSpeed(xcon, 0);
		XERR_GO(status == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*5);

		status = LLT_SetSpeed(xcon, 4000);
		XERR_GO(status == XSTATUS_OK);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*15);
	}

XDEBUG_EXIT_POINT_N:
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test PB_FF_6_BW_2_FF_4_TEST13 passed successfully");
		LLT_SetTestResult(PB_FF_6_BW_2_FF_4_TEST13, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test PB_FF_6_BW_2_FF_4_TEST13 failed!");
		LLT_SetTestResult(PB_FF_6_BW_2_FF_4_TEST13, E_LLT_TEST_STATUS_FAILED);
	}
	

}
void LLT_PDL_STOP_PB_Test12(void)
{
	XSTATUS status ;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STOP_PB_Test12);
	status = LLT_StopPlay(0/*xcon*/);
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_STOP_PB_Test12 passed successfully");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test12, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_STOP_PB_Test12 failed!");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test12, E_LLT_TEST_STATUS_FAILED);
	}
}
void LLT_PDL_STOP_PB_Test13(void)
{
	XSTATUS status ;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STOP_PB_Test13);
	status = LLT_StopPlay(0/*xcon*/);
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_STOP_PB_Test13 passed successfully");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test13, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_STOP_PB_Test13 failed!");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test13, E_LLT_TEST_STATUS_FAILED);
	}
}
void LLT_PDL_STOP_PB_Test12_2(void)
{
	XSTATUS status ;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STOP_PB_Test12_2);
	status = LLT_StopPlay(0/*xcon*/);
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_STOP_PB_Test12_2 passed successfully");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test12_2, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_STOP_PB_Test12_2 failed!");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test12_2, E_LLT_TEST_STATUS_FAILED);
	}
}
void LLT_PDL_STOP_PB_Test13_2(void)
{
	XSTATUS status ;
	XDEBUG_DEFINE_FUNC(LLT_PDL_STOP_PB_Test13_2);
	status = LLT_StopPlay(0/*xcon*/);
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_STOP_PB_Test13_2 passed successfully");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test13_2, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_STOP_PB_Test13_2 failed!");
		LLT_SetTestResult(LLT_PDL_STOP_PB_Test13_2, E_LLT_TEST_STATUS_FAILED);
	}
}
XSTATUS	PB_FORWARD(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig, char *filename, XLONG position, XH_SEEK_MODE mode, char *fileName)
{
	XSTATUS status ;
	XDEBUG_DEFINE_FUNC(PB_FORWARD);
	/*status = LLT_StartPlay(xcon, programDescriptor, demux, decoder, streamConfig, fileName,0,XH_SEEK_START,(XLONG)1000);	
	XERR_GO(status == XSTATUS_OK);*/
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*60);

	status = LLT_SetSpeed(xcon, 2000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);

	status = LLT_SetSpeed(xcon, 6000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*15);

	status = LLT_SetSpeed(xcon, 12000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);

	status = LLT_SetSpeed(xcon, 30000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);

XDEBUG_EXIT_POINT_N:
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test PB_FORWARD passed successfully");
		
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test PB_FORWARD failed!");
		
	}
	return status;	

}
XSTATUS	PB_BACKWARD(XCONNECTION xcon, XH_PROGRAM_DESCRIPTOR * programDescriptor, XULONG demux, XULONG decoder, XL_STREAM_CONFIG * streamConfig, char *filename, XLONG position, XH_SEEK_MODE mode, char *fileName)
{
	/******************REWIND from the END*****************/
	XSTATUS status ;
	XDEBUG_DEFINE_FUNC(PB_BACKWARD);
	status = LLT_SetSpeed(xcon, -1000);	
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*60);

	status = LLT_SetSpeed(xcon, -2000);	
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);

	status = LLT_SetSpeed(xcon, -6000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*15);

	status = LLT_SetSpeed(xcon,-12000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);

	status = LLT_SetSpeed(xcon, -30000);
	XERR_GO(status == XSTATUS_OK);
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*10);

XDEBUG_EXIT_POINT_N:
	if (status == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test PB_BACKWARD passed successfully");
		
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test PB_BACKWARD failed!");
		
	}
	return status;	
}
void LLT_PDL_LOOP10_ASSET4(void)
{
	int i=0;
	XSTATUS xstatus = XSTATUS_OK;	
	XDEBUG_DEFINE_FUNC(LLT_PDL_LOOP10_ASSET4);
		X_NDS_OS_Time_Delay(30 * X_NDS_OS_Time_Tick_Per_Sec());
	for (i=0;i<10;i++)
	{   		
		/*XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_LOOP3_ASSET4 %d seconds passed",0);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);
		XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_LOOP3_ASSET4 %d seconds passed",30);*/
		xstatus=LLT_PDL_STR_ASSET4_Part(/*int sec2Wait,XBOOL eof*/);
		XERR_GO(xstatus == XSTATUS_OK);				
	}
XDEBUG_EXIT_POINT_N:
	dir("A:","*");

	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_1(0u, "i = %d Test LLT_PDL_LOOP3_ASSET4 passed successfully",i);
		LLT_SetTestResult(LLT_PDL_LOOP10_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "i = %d Test LLT_PDL_LOOP3_ASSET4 failed!",i);
		LLT_SetTestResult(LLT_PDL_LOOP10_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}
	
	

}
void LLT_PDL_LOOP3_ASSET4(void)
{
	int i=0;
	XSTATUS xstatus = XSTATUS_OK;	
	XDEBUG_DEFINE_FUNC(LLT_PDL_LOOP3_ASSET4);
	for (i=0;i<3;i++)
	{   		
		/*XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_LOOP3_ASSET4 %d seconds passed",0);
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()*30);
		XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_LOOP3_ASSET4 %d seconds passed",30);*/
		xstatus=LLT_PDL_STR_ASSET4_Part(/*int sec2Wait,XBOOL eof*/);
		XERR_GO(xstatus == XSTATUS_OK);				
	}
XDEBUG_EXIT_POINT_N:
	dir("A:","*");

	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_1(0u, "i = %d Test LLT_PDL_LOOP3_ASSET4 passed successfully",i);
		LLT_SetTestResult(LLT_PDL_LOOP3_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "i = %d Test LLT_PDL_LOOP3_ASSET4 failed!",i);
		LLT_SetTestResult(LLT_PDL_LOOP3_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}
	


}
void LLT_PDL_ASSET4_after_45_sec_RBT(void)
{
	int i=0;
	XSTATUS xstatus = XSTATUS_OK;	
	XDEBUG_DEFINE_FUNC(LLT_PDL_LOOP3_ASSET4);
	
	xstatus=LLT_PDL_STR_ASSET4_Part(/*int sec2Wait,XBOOL eof*/);
	XERR_GO(xstatus == XSTATUS_OK);				
	
XDEBUG_EXIT_POINT_N:
	dir("A:","*");

	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_1(0u, "i = %d Test LLT_PDL_ASSET4_after_45_sec_RBT passed successfully",i);
		LLT_SetTestResult(LLT_PDL_ASSET4_after_45_sec_RBT, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "i = %d Test LLT_PDL_ASSET4_after_45_sec_RBT failed!",i);
		LLT_SetTestResult(LLT_PDL_ASSET4_after_45_sec_RBT, E_LLT_TEST_STATUS_FAILED);
	}
	
	

}
void LLT_PDL_LOOP2_ASSET4(void)
{
	int i=0;
	XSTATUS xstatus = XSTATUS_OK;	
	XDEBUG_DEFINE_FUNC(LLT_PDL_LOOP2_ASSET4);
	for (i=0;i<2;i++)
	{   		
		XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_LOOP2_ASSET4 %d seconds passed",0);
		X_NDS_OS_Time_Delay(30 * X_NDS_OS_Time_Tick_Per_Sec());
		XDEBUG_HIGH_REPORT_1(0u,"LLT_PDL_LOOP2_ASSET4 %d seconds passed",30);
		xstatus=LLT_PDL_STR_ASSET4_Part(/*int sec2Wait,XBOOL eof*/);
		XERR_GO(xstatus == XSTATUS_OK);				
	}
XDEBUG_EXIT_POINT_N:
	dir("A:","*");

	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_1(0u, "i = %d Test LLT_PDL_LOOP2_ASSET4 passed successfully",i);
		LLT_SetTestResult(LLT_PDL_LOOP2_ASSET4, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_1(0u, "i = %d Test LLT_PDL_LOOP2_ASSET4 failed!",i);
		LLT_SetTestResult(LLT_PDL_LOOP2_ASSET4, E_LLT_TEST_STATUS_FAILED);
	}
	
	

}
XSTATUS LLT_PDL_STR_ASSET4_Part(/*int sec2Wait,XBOOL eof*/)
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
	XBOOL eof=XFALSE;
	
	 
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_ASSET4_Part);	
	strcpy(filename,"A:\\ASSET4\\ASSET4.STR");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	InitXconArray();
	/*xstatus=FSTests_OpenFile(filename,&handleLocal,mode);
	xstatus=XTVFS_GetSize(handleLocal,&maxOffset);*/
	xstatus=XTVFS_stat(filename, &info);	
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
	if(sizeLow<325187924)
	{
		offsetFile= sizeLow+188;
		lengthFile= 325187924-sizeLow;
		sprintf(length,"%lX",lengthFile);
		sprintf(offset,"%lX",offsetFile);
	}
	else
	{
		XDEBUG_HIGH_REPORT_2(0u,"The file was full downloaded already lengthFile=%s offsetFile=%s ",length,offset);		
		return XSTATUS_OK;	
	}
	/*if(sizeLow>325187924)
		XDEBUG_ASSERT_ZERO("User Requested LLT Reboot");*/
	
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
	xstatus=FSM_PDL_InitFSM(&xcon,30/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);

	if(eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		XERR_GO(xstatus == XSTATUS_OK);

		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		XERR_GO(xstatus == XSTATUS_OK);
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, fsm_nfy_running);
		XERR_GO(xstatus == XSTATUS_OK);
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		XERR_GO(xstatus == XSTATUS_OK);
	}
	
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);

	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
XDEBUG_EXIT_POINT_N:
	dir("A:","*");
	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_STR_ASSET4_Part passed successfully");
		//LLT_SetTestResult(LLT_PDL_STR_ASSET4_Part, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_STR_ASSET4_Part failed!");
		//LLT_SetTestResult(LLT_PDL_STR_ASSET4_Part, E_LLT_TEST_STATUS_FAILED);
	}
	
	return xstatus;	
}
void LLT_PDL_ASSET4_APPEND(void)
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
	XBOOL eof=XFALSE;
	
	 
	XDEBUG_DEFINE_FUNC(LLT_PDL_ASSET4_APPEND);	
	strcpy(filename,"A:\\ASSET4\\ASSET4.STR");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	InitXconArray();
	/*xstatus=FSTests_OpenFile(filename,&handleLocal,mode);
	xstatus=XTVFS_GetSize(handleLocal,&maxOffset);*/
	xstatus=XTVFS_stat(filename, &info);	
	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
	if(sizeLow<325187924)
	{
		offsetFile= sizeLow+188;
		lengthFile= 325187924-sizeLow;
		sprintf(length,"%lX",lengthFile);
		sprintf(offset,"%lX",offsetFile);
	}
	else
	{
		XDEBUG_HIGH_REPORT_2(0u,"The file was full downloaded already lengthFile=%s offsetFile=%s ",length,offset);		
		LLT_SetTestResult(LLT_PDL_ASSET4_APPEND, E_LLT_TEST_STATUS_PASSED);
		return;
	}
	/*if(sizeLow>325187924)
		XDEBUG_ASSERT_ZERO("User Requested LLT Reboot");*/
	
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
					    {
						
						LLT_SetTestResult(LLT_PDL_ASSET4_APPEND, E_LLT_TEST_STATUS_FAILED);
						return;
			
						}
	xstatus=FSM_PDL_InitFSM(&xcon,70/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);

	if(eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		XERR_GO(xstatus == XSTATUS_OK);

		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		XERR_GO(xstatus == XSTATUS_OK);
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, fsm_nfy_running);
		XERR_GO(xstatus == XSTATUS_OK);
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		XERR_GO(xstatus == XSTATUS_OK);
	}
	
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	

	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
XDEBUG_EXIT_POINT_N:
	dir("A:","*");
	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_ASSET4_APPEND passed successfully");
		LLT_SetTestResult(LLT_PDL_ASSET4_APPEND, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_ASSET4_APPEND failed!");
		LLT_SetTestResult(LLT_PDL_ASSET4_APPEND, E_LLT_TEST_STATUS_FAILED);
	}
	
}
XSTATUS LLT_PDL_STR_ASSET4_Part_And_PB(void)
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
	XBOOL eof=XFALSE;
	
	 
	XDEBUG_DEFINE_FUNC(LLT_PDL_STR_ASSET4_Part);	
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
	xstatus=FSM_PDL_InitFSM(&xcon,30/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);

	if(eof)
	{
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, fsm_nfy_eof);
		XERR_GO(xstatus == XSTATUS_OK);

		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
		XERR_GO(xstatus == XSTATUS_OK);
	}
	else
	{
		xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, fsm_nfy_running);
		XERR_GO(xstatus == XSTATUS_OK);
		xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon, NULL);
		XERR_GO(xstatus == XSTATUS_OK);
	}
	
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);
	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);
	/*Playback the asset that was partially downloaded*/
	xstatus = LLT_PDL_START_PB_ASSET4();
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = wait_till_finished(/*msg.fsm->xcon*/);
	XERR_GO(xstatus == XSTATUS_OK);

	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
XDEBUG_EXIT_POINT_N:
	dir("A:","*");
	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_STR_ASSET4_Part passed successfully");
		//LLT_SetTestResult(LLT_PDL_STR_ASSET4_Part, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_STR_ASSET4_Part failed!");
		//LLT_SetTestResult(LLT_PDL_STR_ASSET4_Part, E_LLT_TEST_STATUS_FAILED);
	}
	
	return xstatus;	
}
void LLT_Reboot_Test12(void)
{
    volatile int i;
XDEBUG_DEFINE_FUNC(LLT_Reboot_Test12)
//#ifdef VXWORKS
//	//LLT_SetTestResult(LLT_Reboot, E_LLT_TEST_STATUS_PASSED);
//	XDEBUG_HIGH_REPORT_0(0u, "ResetSTB!!!!!!!!!!!"); 
//	ResetSTB();
//#else
    /* Give some time to flush debug */
	LLT_SetTestResult(LLT_Reboot_Test12, E_LLT_TEST_STATUS_PASSED);
	LLT_SetResume(LLT_PDL_START_PB_Test12_2);
	
	
    X_NDS_OS_Time_Delay(45 * X_NDS_OS_Time_Tick_Per_Sec());
	XDEBUG_ASSERT_ZERO("User Requested LLT Reboot");
    /* First try division by 0 */
    i = 5;
    i/=(i-5);

    /* Now try an unaligned pointer deference */
    i = 5;
    i = *(int *)i;

    /* Null ptr deference */
    i = 0;
    i = *(int *)i;
//#endif
    return;
}
void LLT_Reboot_Test13(void)
{
    volatile int i;
XDEBUG_DEFINE_FUNC(LLT_Reboot_Test13)
#ifdef VXWORKS
	//LLT_SetTestResult(LLT_Reboot, E_LLT_TEST_STATUS_PASSED);
	XDEBUG_HIGH_REPORT_0(0u, "ResetSTB!!!!!!!!!!!"); 
	ResetSTB();
#else
    /* Give some time to flush debug */
	LLT_SetTestResult(LLT_Reboot_Test13, E_LLT_TEST_STATUS_PASSED);
	LLT_SetResume(LLT_PDL_START_PB_Test13_2);
	
	
    X_NDS_OS_Time_Delay(45 * X_NDS_OS_Time_Tick_Per_Sec());
	XDEBUG_ASSERT_ZERO("User Requested LLT Reboot");
    /* First try division by 0 */
    i = 5;
    i/=(i-5);

    /* Now try an unaligned pointer deference */
    i = 5;
    i = *(int *)i;

    /* Null ptr deference */
    i = 0;
    i = *(int *)i;
#endif
    return;
}
void LLT_PDL_TRAILOR_APPEND(void)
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

	XDEBUG_DEFINE_FUNC(LLT_PDL_TRAILOR_APPEND);	
	strcpy(filename,"A:\\TRAILOR\\5D9.STR");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	InitXconArray();
	/*xstatus=FSTests_OpenFile(filename,&handleLocal,mode);
	xstatus=XTVFS_GetSize(handleLocal,&maxOffset);*/
	xstatus=XTVFS_stat(filename, &info);
	XERR_GO(xstatus == XSTATUS_OK);

	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
	if(sizeLow>=84993672)
	{
	  LLT_SetTestResult(LLT_PDL_TRAILOR_APPEND, E_LLT_TEST_STATUS_PASSED);
	  return;
	}
	offsetFile= sizeLow+188;

	lengthFile= 84993672-sizeLow;
	sprintf(length,"%lX",lengthFile);
	sprintf(offset,"%lX",offsetFile);
						
	XDEBUG_HIGH_REPORT_2(0u," lengthFile=%s offsetFile=%s ",length,offset);		
	InitPdlTestParam(itemExtInfo,
						"A:\\TRAILOR",
						"http://10.201.251.211/trailor.nff",
						"A:\\TRAILOR\\5D9.STR",						
						"false",
						"true",
						offset/*"BC"*/,
						length/*"1361F954"*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus=FSM_PDL_InitFSM(&xcon,0/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);
	
	
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon,NULL /*fsm_nfy_eof*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, NULL);
	XERR_GO(xstatus == XSTATUS_OK);
		
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
XDEBUG_EXIT_POINT_N:
	dir("A:","*");
	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_TRAILOR_APPEND passed successfully");
		LLT_SetTestResult(LLT_PDL_TRAILOR_APPEND, E_LLT_TEST_STATUS_PASSED);
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_TRAILOR_APPEND failed!");
		LLT_SetTestResult(LLT_PDL_TRAILOR_APPEND, E_LLT_TEST_STATUS_FAILED);
	}
	
	
}
XSTATUS LLT_PDL_TRAILOR_APPEND_NOT_TEST()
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

	XDEBUG_DEFINE_FUNC(LLT_PDL_TRAILOR_APPEND);	
	strcpy(filename,"A:\\TRAILOR\\5D9.STR");
	mode = XFS_MODE_RDWR+XFS_MODE_WRITE+XFS_MODE_CREATE+XFS_MODE_DFS;
	InitXconArray();
	/*xstatus=FSTests_OpenFile(filename,&handleLocal,mode);
	xstatus=XTVFS_GetSize(handleLocal,&maxOffset);*/
	xstatus=XTVFS_stat(filename, &info);
	XERR_GO(xstatus == XSTATUS_OK);

	XI64GetLong(&info.st_size, &sizeHigh, &sizeLow);
	if(sizeLow>=84993672)
		return 0;
	offsetFile= sizeLow+188;

	lengthFile= 84993672-sizeLow;
	sprintf(length,"%lX",lengthFile);
	sprintf(offset,"%lX",offsetFile);
						
	XDEBUG_HIGH_REPORT_2(0u," lengthFile=%s offsetFile=%s ",length,offset);		
	InitPdlTestParam(itemExtInfo,
						"A:\\TRAILOR",
						"http://10.201.251.211/trailor.nff",
						"A:\\TRAILOR\\5D9.STR",						
						"false",
						"true",
						offset/*"BC"*/,
						length/*"1361F954"*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus=FSM_PDL_InitFSM(&xcon,60/*sec2Wait*/); 	
	XERR_GO(xstatus == XSTATUS_OK);
	
	
	xstatus = HARM_TEST_PDL_RegisterNfyEOF(xcon,NULL /*fsm_nfy_eof*/);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyRunning(xcon, /*NULL*/fsm_nfy_running);
	XERR_GO(xstatus == XSTATUS_OK);
		
	xstatus = HARM_TEST_PDL_RegisterNfyError(xcon, fsm_nfy_error);
	XERR_GO(xstatus == XSTATUS_OK);

	xstatus = HARM_TEST_PDL_RegisterNfyFinished(xcon,fsm_nfy_finished);
	XERR_GO(xstatus == XSTATUS_OK);	

	xstatus = PDL_API_Start_Complete_DL(itemExtInfo,xcon);
	XERR_GO(xstatus == XSTATUS_OK);

	XDEBUG_HIGH_REPORT_1(0u,"!!!!!!! FINISHED!!!!!!!!!=%d ",XSTATUS_OK);
XDEBUG_EXIT_POINT_N:
	dir("A:","*");
	if (xstatus == XSTATUS_OK)
	{
		XDEBUG_MILESTONE_0(0u, "Test LLT_PDL_TRAILOR_APPEND passed successfully");
		
	}
	else
	{
		XDEBUG_ERROR_0(0u, "Test LLT_PDL_TRAILOR_APPEND failed!");
		
	}
	
	return xstatus;	
}
