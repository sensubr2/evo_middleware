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
*  File Name           : messageparser.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file is the responsable to parser the dequeue received message from the 
*					   : COMM. After the parsing the relevant functions are called according to the 
*					   : message.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/messageparser.cpp $ $Author: Obental $
*$Date: 7/20/05 9:01p $ $Modtime: 2/08/05 11:21a $
*$Revision: 1 $ $Workfile: messageparser.cpp $
*$History: messageparser.cpp $ 	File history, VSS format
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
 * *****************  Version 10  *****************
 * User: Swaksman     Date: 10/28/03   Time: 12:59p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC
 * Fix the shift problem inside the send generic message to logtool.
 * 
 * *****************  Version 9  *****************
 * User: Swaksman     Date: 2/09/03    Time: 4:17p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Put DESInit into SendMessageToCommunicationDLL.
 * 
 * *****************  Version 8  *****************
 * User: Swaksman     Date: 9/19/02    Time: 10:30a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * add LOG_TOOL_MESSAGE to dll message parser.
 * 
 * *****************  Version 7  *****************
 * User: Swaksman     Date: 9/19/02    Time: 9:40a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Add SendMessageToCommunicationDLL.
 * 
 * *****************  Version 6  *****************
 * User: Swaksman     Date: 6/10/02    Time: 1:11p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set generic activities.
 * 
 * *****************  Version 5  *****************
 * User: Swaksman     Date: 11/14/01   Time: 12:43p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set file headers to fit VSS.
*/

#include "stdafx.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "raspmessageparser.h"
#include "PRAmessageparser.h"
#include "PCDESTest.h"
//processes handlers.
extern NDS_HANDLE						DequeueParser_handle;
extern NDS_HANDLE						PCRespond_Handle;

extern NDS_OS_MAIN_FUNCTION			MessageParserTask;

#define FS_LOW_TEST_APP		50

extern int FSTestsMessageParser(message_item item);
extern int FileTransferMessageParser(message_item item);
extern XSTATUS PlayRecordMessageParser(message_item item);

/* For RVizen Handling*/
XSTATUS XAnalyzerParser(message_item item);



int flag=1;	
/*for the com test, Tzvi 17_10_2000*/


XTVCOMSTATUS MessageParser(void)
{
//	unsigned long dequeueindex;
	HANDLE eventhan;
	message_item item;
	unsigned long getmessage;
	int i;
//	char *tmpStr;
	while(flag)
	{
		if(!(NDS_OS_Get_Message  (DequeueParser_handle,&getmessage)==NDS_OS_STATUS_OK))
		{
			flag=0;
			continue;
		}
		if (!getmessage)
		{
			flag=0;
			continue;
		}
		if(PC2IRDDequeueItem(&item)!=XTVCOM_SUCCESS)
			exit(1);
		switch (item.app_id)
		{
		case PRA_app_id:
			PRAparser(item);
			break;
		case FS_TEST_MESSAGE_RESPOND: //1:/*testing API call*/
			flag=FSTestsMessageParser(item);
			break;
		case RASP_MESSAGE_RESPOND: //2:
			RASPparser(item);
			break;
		case FILETRANSFER_MESSAGE_RESPOND: //4:
			if(FileTransferMessageParser(item)==X_ERROR)
				flag=0;
			break;
		case PLAY_RECORD_MESSAGE_RESPOND: //5:
			if(PlayRecordMessageParser(item)==X_ERROR)
				flag=0;
			break;
		case XANALYZER_MESSAGE_RESPOND: //10:/* RVizen Maintenance */
			if(XAnalyzerParser(item)==X_ERROR)
				flag=0;
			break;
		case FS_LOW_TEST_APP:
			if(getGSynchronize())/*return answer to the caller app (synchronize)*/
			{/*need to implement the return message*/
				i=0;
			//	tmpStr=(char*)&item.data[0];
			//	for(;i<MSG_LEN;i++)
			//		gDataString[i]=tmpStr[i];
			//	gDataString[i-1]=NULL;
				item.data[item.length]=NULL;
				setGDataString((char*)item.data);
				setGEndOfCommand(1);
				eventhan=getEventHandle();
				SetEvent(eventhan);
			}
			break;
		case GENERIC_MSG_ID:
			if((item.add1 & SYN_MSG) == SYN_MSG)
			{
				if(getGSynchronize())/*return answer to the caller app (synchronize)*/
				{
					item.data[item.length]=NULL;
					setGDataString((char*)item.data);
					eventhan=getEventHandle();
					SetEvent(eventhan);
				}
			}
			if((item.add1 & SYN_MSG_END) == SYN_MSG_END)
			{
				if(getGSynchronize())/*return answer to the caller app (synchronize)*/
				{
					setGEndOfCommand(1);
					item.data[item.length]=NULL;
					setGDataString((char*)item.data);
					eventhan=getEventHandle();
					SetEvent(eventhan);
				}
			}
			if((item.add1 & CALL_CB_FUNC) == CALL_CB_FUNC)
			{
				if(getGCallBackFunc()!=NULL)
					getGCallBackFunc()(item.add2,(void*)item.data,item.length);
			}
			if((item.add1 & LOG_TOOL_MSG) == LOG_TOOL_MSG)
			{
				SEND_DBNLog_MsgARGS((char)((item.add2>>8)&0x000000ff),(char)(item.add2&0x000000ff),"%s",(char*)item.data);
			}
			break;
		case 102:
			exit(1);
			break;
		default:
			NDS_OS_Time_Delay (100);
			break;
		}
	}
	incClosedTasks();
	return XTVCOM_FAILURE;
}


/*static void MessageParserTask(void				   *dummy)*/
void MessageParserTask(void				   *dummy)
{
	XTVCOMSTATUS fs;
	fs=MessageParser();
}

int __stdcall SendMessageToCommunicationDLL(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data)
{
	XSTATUS  status=X_OK;
	int      i;
	XULONG   blockSize = 0;
	message  msg;

	msg.app_id  = app_id;
	msg.add1    = add1;
	msg.add2    = add2;
	msg.counter = 0;
	msg.length  = length;
	
	for (i=0; i<(int)(msg.length); i++)
	{
		msg.data[i] = *(data + i);
	}

	switch(app_id)
	{
	case DES_PARSER_ID:
		if(add1==INITIALIZE_PC_DES_SIM)
		{
			blockSize = atol((char*)msg.data);
			status = DES_Init(blockSize);
		}
		else
		{
			status = DES_Parser(msg);
		}
		break;

	case LOG_TOOL_MESSAGE:
		SEND_DBNLog_MsgARGS((char)add1,(char)add2,(char*)data);
		break;

	default:
		SEND_DBNLog_MsgARGS(2,5,"SendMessageToCommunicationDLL received default message %d",app_id);
		break;
	}

	return status;
}
