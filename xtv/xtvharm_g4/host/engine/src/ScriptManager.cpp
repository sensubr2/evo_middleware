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
*  Task/Module Name    :
*  File Name           : ScriptManager.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : The file is a script parser task, that able to read script,
*					   : parse it, and return results till the end of the script.
*					   : Then the task ends.
*					   :			
*					   : The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*					   : a general module that gives the ability to comunicate the Target(IRD) and the
*					   : Host (PC).
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:01p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/ScriptManager.cpp $Author: SWaksman
*$Date: 7/20/05 9:01p $Modtime:
*$Revision: 1 $Workfile:
*$History: ScriptManager.cpp $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:01p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 9  *****************
 * User: Shrosenb     Date: 5/10/04    Time: 12:43p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC
 * plu file verification
 * 
 * *****************  Version 8  *****************
 * User: Shrosenb     Date: 5/09/04    Time: 6:14p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC
 * support for GetTSPayload
 * 
 * *****************  Version 7  *****************
 * User: Swaksman     Date: 9/19/02    Time: 9:39a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Correct English.
 * 
 * *****************  Version 6  *****************
 * User: Swaksman     Date: 2/26/02    Time: 3:30p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * 
 * *****************  Version 5  *****************
 * User: Swaksman     Date: 11/15/01   Time: 9:44a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set header to be VSS compliant.
*/


#include "stdafx.h"
#include<stdio.h>
#include<conio.h>
#include<stdlib.h>
#include<memory.h> 

#include "XtvTypes.h"
#include "interface.h"
#include "raspldi.h"
#include "TranslatorToHigh.h"
#include "compare.h"


extern NDS_OS_MAIN_FUNCTION			ScriptTask;





#define MAX_LINE_LENGTH			300

HANDLE scriptEveHan;//The handle that waits for the answer from the IRD (via the fsmessageparser
				//module.

static char gResultStr[MSG_LEN];

XSTATUS PlayFromFile(char *path);

XSTATUS FSTestScript(char *scriptLine,int &inlineIndex);

XSTATUS getString(char *scriptLine,char *resString,int &inlineIndex)
{
	char logStr[150];
	int i;
	XSTATUS res_stat;
	while(scriptLine[inlineIndex]==' ')inlineIndex++;
	if(scriptLine[inlineIndex]=='\"')
	{
		inlineIndex++;
		i=0;
		while(scriptLine[inlineIndex]!='\"')resString[i++]=scriptLine[inlineIndex++]; 
		resString[i]=NULL;
		inlineIndex++;
		res_stat=X_OK;
	}
	else
	{
		sprintf(logStr,"String has to start with \"!");
		SEND_DBNLog_MsgARGS(2,5,logStr);
		getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
		res_stat=X_ERROR;
	}
	while(scriptLine[inlineIndex]==' ')inlineIndex++;
	return res_stat;
}

void ScriptParser()
{
	char scriptPath[100];
	FILE *scrFile,*tmpFile;
	SPECIFIC_CHECKING_INFO sfi;
	char scriptLine[MAX_LINE_LENGTH];
	char logStr[150];
	char tmpStr[150],tmpStr2[150],tmpStr3[150];
	char kindofcomp[50];
	XUCHAR msg_data[MSG_LEN];
	long timeOut=0;
	int inlineIndex=0,lineIndex=0,i=0;
	long sleepTime=0,seekPosition=0,seekMode=0,playSpeed=1000,speedMode=0;
	long delay;
	int res,dw;
	RASP_EVENT pids[32];	/* ignore terminology differences between DVB & DSS */
	XSTATUS ret_val;
	strcpy(scriptPath,getScriptPath());
	scrFile = fopen(scriptPath,"rt");
	if(!scrFile)
	{
		sprintf(logStr,"Fail to open the script file :%s.",scriptPath);
		SEND_DBNLog_MsgARGS(2,5,logStr);
		getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
		return;
	}
	delay = NDS_OS_Time_Tick_Per_Sec();		/* ticks for second */
	if(!delay)
		delay = 1;

	scriptEveHan= CreateEvent(
		NULL,         // pointer to security attributes
		FALSE,		  // flag for manual-reset event
		FALSE,		  // flag for initial state
		"scriptEventHandle"        // pointer to event-object name
	);

	while(!feof(scrFile))
	{
		inlineIndex=0;
		memset(scriptLine,0,MAX_LINE_LENGTH);
		if(fgets(scriptLine,MAX_LINE_LENGTH,scrFile)==NULL && ferror(scrFile))
		{
			sprintf(logStr,"Fail to read the line num %d from the script file :%s, error num: %d.",lineIndex,scriptPath,ferror(scrFile));
			SEND_DBNLog_MsgARGS(2,5,logStr);
			getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			lineIndex++;
			continue;
		}
		lineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(scriptLine[inlineIndex]==';' || scriptLine[inlineIndex]=='#')	
			continue;
		else if(!memcmp(&scriptLine[inlineIndex],"send_rasp_pids",14/*sizeof("send_rasp_pids")*/))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			if(getString(scriptLine,tmpStr,inlineIndex)==X_ERROR)
				continue;
			for (int i=0;i<32;i++)
			{
				pids[i].pid=0x2000;
				pids[i].event_descriptor=0;
				pids[i].packet_number=0;
				pids[i].PCR=0;
				pids[i].reserved=0;
				pids[i].timer=0;
			}
			tmpFile = fopen(tmpStr,"rb");
			if(fread(pids,sizeof(pids[0]),32,tmpFile)==0)
			{
				sprintf(logStr,"Fail to open the pids file :%s.",tmpStr);
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			}
			fclose(tmpFile);
			i=0;
			while(pids[i++].pid != 0x2000);
			if(pids[i-2].pid != 0x1ffd)	
			{
				pids[i-1].pid = 0x1ffd;							/* SHLOMI ADDED */
				pids[i-1].event_descriptor = PCR_FLAG;			/* SHLOMI ADDED */
			}
			SEND_DBNLog_MsgARGS(10,3,"XTVHARM - Waiting for events from the Target.");
		}
		else if(!memcmp(&scriptLine[inlineIndex],"copy_h2t",8))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			if(getString(scriptLine,tmpStr,inlineIndex)==X_ERROR)
				continue;
			if(getString(scriptLine,tmpStr2,inlineIndex)==X_ERROR)
				continue;
			TransferFile_Through_Socket(tmpStr,tmpStr2,PUT_FILE);
		}
		else if(!memcmp(&scriptLine[inlineIndex],"copy_t2h",8))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			if(getString(scriptLine,tmpStr,inlineIndex)==X_ERROR)
				continue;
			if(getString(scriptLine,tmpStr2,inlineIndex)==X_ERROR)
				continue;
			TransferFile_Through_Socket(tmpStr,tmpStr2,GET_FILE);
		}

		else if(!memcmp(&scriptLine[inlineIndex],"compare_files",13))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			if(getString(scriptLine,kindofcomp,inlineIndex)==X_ERROR)
				continue;
			if(getString(scriptLine,tmpStr,inlineIndex)==X_ERROR)
				continue;
			strcpy(tmpStr3,tmpStr);
			if(!strcmp(kindofcomp,"Binary comparing"))
			{
				sfi.kindOfChecking=BINARY_COMPARING;
				strcat(tmpStr3,".bin_log");
				if(getString(scriptLine,tmpStr2,inlineIndex)==X_ERROR)
					continue;
				ret_val=CheckFiles(tmpStr,tmpStr2,tmpStr3,sfi);
			}
			else if(!strcmp(kindofcomp,"Events comparing"))
			{
				sfi.kindOfChecking=COMPARE_EVENT;
				strcat(tmpStr3,".eve_log");
				if(getString(scriptLine,tmpStr2,inlineIndex)==X_ERROR)
					continue;
			}
			else if(!strcmp(kindofcomp,"Ticks checking"))
			{
				sfi.kindOfChecking=CHECK_TICK;
				sfi.BitRate=(unsigned int)atol(&scriptLine[inlineIndex]);
				while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
				while(scriptLine[inlineIndex]==' ')inlineIndex++;
				sfi.PacketError=(unsigned char)atol(&scriptLine[inlineIndex]);
				strcat(tmpStr3,".tick_log");
			}
			else if(!strcmp(kindofcomp,"Payload Validation (PLU)"))
			{
				sfi.kindOfChecking = CHECK_PAYLOADS;
				strcat(tmpStr3,".pluLog");
				if(getString(scriptLine, tmpStr2, inlineIndex)==X_ERROR)
					continue;
			}
			else
			{
				sprintf(logStr,"Not a valid checking!");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
				continue;
			}
			ret_val = CheckFiles(tmpStr,tmpStr2,tmpStr3,sfi);
			if(ret_val==X_OK)
			{
				sprintf(logStr,"The checking operation has returned OK status.");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			}
			else if(ret_val==X_ERROR)
			{
				sprintf(logStr,"The checking operation has failed.");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			}
		}
		
		else if(!memcmp(&scriptLine[inlineIndex],"sleep",5))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			while(scriptLine[inlineIndex]==' ')inlineIndex++;
			sleepTime=atol(&scriptLine[inlineIndex]);
			NDS_OS_Time_Delay (sleepTime*delay/1000);
			sprintf(logStr,"Sleeping now for %d milisec!",sleepTime);
			SEND_DBNLog_MsgARGS(2,5,logStr);
			getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
		}

		else if(!memcmp(&scriptLine[inlineIndex],"print",5/*sizeof("print")*/))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			if(getString(scriptLine,logStr,inlineIndex)==X_ERROR)
				continue;
			SEND_DBNLog_MsgARGS(2,5,logStr);
			getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
		}
		else if(!memcmp(&scriptLine[inlineIndex],"playstart",9))
		{
			/*if(isPlay)
			{
				sprintf(logStr,"Already playing!!");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
				continue;
			}*/
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			if(getString(scriptLine,tmpStr,inlineIndex)==X_ERROR)
				continue;
			if(PlayFromFile(tmpStr)==X_ERROR)
			{
				sprintf(logStr,"Execution failed!!");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
				continue;
			}
			else
			{
				sprintf(logStr,"Playing from the ply file: %s.",tmpStr);
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			/*	isPlay=1;*/
			}
		}
		else if(!memcmp(&scriptLine[inlineIndex],"playstop",8))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			res=SendMessageToIRD(5,1,6,0,(XUCHAR*)logStr,1);
			if(!logStr[0] || res)
			{
				sprintf(logStr,"Execution failed!!");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
				continue;
			}
			else
			{
				sprintf(logStr,"Stopped the playing from the ply file: %s.",tmpStr);
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			/*	isPlay=0;*/
			}
		}
		else if(!memcmp(&scriptLine[inlineIndex],"playseek",8))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			while(scriptLine[inlineIndex]==' ')inlineIndex++;
			seekPosition=atol(&scriptLine[inlineIndex]);
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			while(scriptLine[inlineIndex]==' ')inlineIndex++;
			seekMode=atol(&scriptLine[inlineIndex]);
			for(dw=0;dw<4;dw++)
			{
				msg_data[dw+ 0] =(XUCHAR) (seekPosition>>(3-dw)*8)&0x000000ff;
				msg_data[dw+ 4] =(XUCHAR) (seekMode>>(3-dw)*8)&0x000000ff;
			}
			res=SendMessageToIRD(5,MSG_LEN,7,0,msg_data,1);
			if(res)
			{
				sprintf(logStr,"Execution failed!!");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
				continue;
			}
			else
			{
				sprintf(logStr,"Seek %d milliseconds.",seekPosition);
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			}
		}
		else if(!memcmp(&scriptLine[inlineIndex],"playspeed",9))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			while(scriptLine[inlineIndex]==' ')inlineIndex++;
			playSpeed=atol(&scriptLine[inlineIndex]);
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			while(scriptLine[inlineIndex]==' ')inlineIndex++;
			speedMode=atol(&scriptLine[inlineIndex]);
			for(dw=0;dw<4;dw++)
			{
				msg_data[dw+ 0] =(XUCHAR) (playSpeed>>(3-dw)*8)&0x000000ff;
				msg_data[dw+ 4] =(XUCHAR) (speedMode>>(3-dw)*8)&0x000000ff;
			}
			res=SendMessageToIRD(5,MSG_LEN,8,0,msg_data,1);
			if(res)
			{
				sprintf(logStr,"Execution failed!!");
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
				continue;
			}
			else
			{
				sprintf(logStr,"Play speed %d.",playSpeed);
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			}
		}
		else if(!memcmp(&scriptLine[inlineIndex],"fstest",6))
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			while(scriptLine[inlineIndex]==' ')inlineIndex++;
			if(scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)
				res=FSTestScript(scriptLine,inlineIndex);// has to relate the result also there is sending to the log at the func.
		}

		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(!memcmp(&scriptLine[inlineIndex],"syn",3))	//Expect answer.
		{
			while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
			timeOut=atol(&scriptLine[inlineIndex]);
			if(WaitForSingleObject(scriptEveHan,timeOut)==WAIT_TIMEOUT)
			{
				sprintf(logStr,"Timeout passed while executing line number:%d.",lineIndex-1);
				SEND_DBNLog_MsgARGS(2,5,logStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
			}
			else
			{
				if(gResultStr[0] != NULL)
				{
					SEND_DBNLog_MsgARGS(2,5,gResultStr);
					getGlobalScriptManipulatingObj()->AddScriptRecord(gResultStr);
				}
			}
		}
		
	}
	fclose(scrFile);
	sprintf(logStr,"The script file :%s has been finished to be read and then closed.",scriptPath);
	SEND_DBNLog_MsgARGS(2,5,logStr);
	getGlobalScriptManipulatingObj()->AddScriptRecord(logStr);
}
			
void ScriptTask(void *dummy){
	ScriptParser();
}



XSTATUS PlayFromFile(char *path)
{
	FILE *playFile;
	XUCHAR msg_data[MSG_LEN];
	long val[15];
	int dw;
	int res;
	playFile = fopen(path,"r");

	rewind(playFile);
	fread(val,sizeof(long),15,playFile);

	for(dw=0;dw<4;dw++)
	{
		msg_data[dw+ 8] =(XUCHAR) (val[6]   /*esta*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+12] =(XUCHAR) (val[2]   /*esna*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+16] =(XUCHAR) (val[4]   /*espa*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+20] =(XUCHAR) (val[0]   /*ecma*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+24] =(XUCHAR) (val[11]  /*sida*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+28] =(XUCHAR) (val[13]  /*tida*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+32] =(XUCHAR) (val[8]   /*nida*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+36] =(XUCHAR) (val[7]   /*estv*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+40] =(XUCHAR) (val[3]   /*esnv*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+44] =(XUCHAR) (val[5]   /*espv*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+48] =(XUCHAR) (val[1]   /*ecmv*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+52] =(XUCHAR) (val[12]  /*sidv*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+56] =(XUCHAR) (val[14]  /*tidv*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+60] =(XUCHAR) (val[9]   /*nidv*/>>(3-dw)*8)&0x000000ff;
		msg_data[dw+64] =(XUCHAR) (val[10]  /*pcr */>>(3-dw)*8)&0x000000ff;
	}
	fread(&msg_data[70],sizeof(XUCHAR),100,playFile);

	res=fclose(playFile);
	res=SendMessageToIRD(5,MSG_LEN,5,0,msg_data,1);
	if(!msg_data[0] || res)
		return X_ERROR;
	return X_OK;
}

XSTATUS FSTestScript(char *scriptLine,int &inlineIndex)
{
	int tmpIndex;
	char syn=0;
	memset(gResultStr,0,MSG_LEN);
	XULONG app_id=1,length=0,add1=0,add2=0,timeOut=15000;
	if(!memcmp(&scriptLine[inlineIndex],"format",6))
	{
		add1=1;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"style",5))
	{
		add1=2;
		length=1;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		gResultStr[0]=atoi(&scriptLine[inlineIndex]);
	}
	else if(!memcmp(&scriptLine[inlineIndex],"mkdir",5))
	{
		add1=3;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
				return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"create",5))
	{
		add1=4;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
				return X_ERROR;
		gResultStr[50]=atoi(&scriptLine[inlineIndex]);
		length=55;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"seek",4))
	{
		add1=5;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "0000000000001234" for xtvfs64
		if(getString(scriptLine,&gResultStr[70],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=75;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"write",5))
	{
		add1=6;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[65],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=80;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"read",4))
	{
		add1=7;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[65],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=80;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"close",5))
	{
		add1=8;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"rmdir",5))
	{
		add1=9;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"delfile",7))
	{
		add1=10;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"rename",6))
	{
		add1=11;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;
		length=100;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"setdir",6))
	{
		add1=12;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"script",6))
	{
		add1=13;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[5],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=10;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"tree",4))
	{
		add1=14;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=55;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"fill",4))
	{
		add1=15;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=5;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"read_mpeg",9))
	{
		add1=16;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=55;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"open",4))
	{
		add1=17;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[65],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=80;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"createfiles",11))
	{
		add1=18;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[10],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[20],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=30;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"invhan",11))
	{
		add1=19;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		length=10;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"gfirst",6))
	{
		add1=20;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
				return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"gnext",5))
	{
		add1=21;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"gdone",5))
	{
		add1=22;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"multithread",11))
	{
		add1=23;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
				return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"isdir",5))
	{
		add1=24;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
				return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"stat",4))
	{
		add1=25;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
				return X_ERROR;
		length=inlineIndex-tmpIndex;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"freelba",7))
	{
		add1=26;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "0000000000001234" for xtvfs64 
		length=70;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"allocatedlba",12))
	{
		add1=27;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "0000000000001234" for xtvfs64
		if(getString(scriptLine,&gResultStr[70],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "0000000000001234" for xtvfs64
		length=90;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"lbatest",7))
	{
		add1=28;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[70],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "0000000000001234" for xtvfs64
		length=90;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"record",6))
	{
		add1=29;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[70],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		if(getString(scriptLine,&gResultStr[90],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=110;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"play",4))
	{
		add1=30;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
			return X_ERROR;
		if(getString(scriptLine,&gResultStr[50],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "0000000000001234" for xtvfs64
		if(getString(scriptLine,&gResultStr[70],inlineIndex)==X_ERROR)
			return X_ERROR;			//has to be in the format "1234" for atoi
		length=90;
	}
	else if(!memcmp(&scriptLine[inlineIndex],"scan",4))
	{
		add1=31;
		while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
		while(scriptLine[inlineIndex]==' ')inlineIndex++;
		tmpIndex=inlineIndex;
		if(getString(scriptLine,gResultStr,inlineIndex)==X_ERROR)
				return X_ERROR;
		length=inlineIndex-tmpIndex;
	}

	// ---------- this paragraph has to be generic --------------------------------
	while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
	while(scriptLine[inlineIndex]==' ')inlineIndex++;
	if(!memcmp(&scriptLine[inlineIndex],"syn",3))	
		syn=1;//Expect answer.
	while(scriptLine[inlineIndex]!=' ' && scriptLine[inlineIndex]!='\n' && scriptLine[inlineIndex]!='\0' && inlineIndex<MAX_LINE_LENGTH)inlineIndex++;
	while(scriptLine[inlineIndex]==' ')inlineIndex++;
	if(SendMessageToIRD(app_id,length,add1,add2,(XUCHAR*)gResultStr,syn)==0)
	{
		if(gResultStr[0] != NULL && syn)
			{
				SEND_DBNLog_MsgARGS(2,5,gResultStr);
				getGlobalScriptManipulatingObj()->AddScriptRecord(gResultStr);
			}
	}
	else 
	{
		sprintf(gResultStr,"The opreation failed to be send to the STB!!");
		SEND_DBNLog_MsgARGS(2,5,gResultStr);
		getGlobalScriptManipulatingObj()->AddScriptRecord(gResultStr);
		return X_ERROR;
	}	//error report
		//-----------------------------------------------------------------------------
	return X_OK;
}
