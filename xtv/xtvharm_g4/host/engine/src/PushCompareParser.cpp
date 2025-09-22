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
*  File Name           : PushCompareParser.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file is the parser of the file transferring operations.
*					   : Responsable to manage the file transferring includes the
*					   : management of file transferring through RS232.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/PushCompareParser.cpp $Author: SWaksman
*$Date: 7/20/05 9:01p $Modtime:
*$Revision: 1 $Workfile:
*$History: PushCompareParser.cpp $ 	File history, VSS format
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
 * *****************  Version 8  *****************
 * User: Swaksman     Date: 12/16/01   Time: 1:31p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * For labeling generic version.
 * 
 * *****************  Version 6  *****************
 * User: Swaksman     Date: 11/14/01   Time: 1:53p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set file headers to fit VSS.
*/

#include "stdafx.h"
#include<string.h>
#include<stdlib.h>
#include<stdio.h>
#include "xtvfsapi.h"
//#include "FileTransfer.h"
#include "FileTransferEngine.h"






extern int IsServerUp;



/*int FSTestsMessageParser(message_item item);*/

static FILE *PCFile;
static XULONG chunksCounter;
static XULONG blocksIndex;	//the location in the file in units of MSG_LEN*QUEUE_MSG_SIZE
							//for re-seeking.


int FileTransferMessageParser(message_item item)
{
	HANDLE eventhan;
	int i,isDir;
	long dw,filesize;
	char *filename=(char*)&item.data[2];
	static tindex=0;
	XUCHAR data[MSG_LEN];
	XULONG readSize;
	memset(data,0,MSG_LEN);
	//char *tmpStr;				
	switch(item.add1)
	{
	case 10:
		if(!item.add2)
		{
			isDir=item.data[0];
			getGlobalFileManipulatingObj()->AddFileOrDir((char*)item.data,(int)item.length);
		}
		else
		{
			getGlobalFileManipulatingObj()->NumFileAndDir((char*)item.data);
			setGEndOfCommand(1);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		break;
	case 20:
		IsServerUp=(int)item.add2;
		//getGlobalFileManipulatingObj()->SendServerIP((unsigned char)item.data[0],(unsigned char)item.data[1],(unsigned char)item.data[2],(unsigned char)item.data[3]);
		break;
	case 30:    //  ST workaround
		if(item.add2 == 1)			//Target to Host OK.
			{
				getGlobalFileManipulatingObj()->RefreshHostExplorer("Target to Host finished successfuly.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fget finished successfuly.");
			}
		else if(item.add2 == 2)		//Target to Host FAIL.
			{
				getGlobalFileManipulatingObj()->RefreshHostExplorer("Failing in transfering Target to Host.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fget failed.");
			}
		else if(item.add2 == 3)		//Host to Target OK.
			{
				getGlobalFileManipulatingObj()->RefreshTargetExplorer("Host to Target finished successfuly.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fput finished successfuly.");
			}
		else if(item.add2 == 4)		//Host to Target FAIL.
			{
				getGlobalFileManipulatingObj()->RefreshTargetExplorer("Failing in transfering Host to Target.");
				SEND_DBNLog_MsgARGS(2,5,"NDS_fput failed.");
			}
		break;
	case 40:
		if(item.add2 == 1)			//Delete Target file OK.
			{
				getGlobalFileManipulatingObj()->RefreshTargetExplorer("Target file deleted successfuly.");
				SEND_DBNLog_MsgARGS(2,5,"Delete Target file finished successfuly.");
			}
		else if(item.add2 == 0)			//Delete Target file FAIL.
			{
				getGlobalFileManipulatingObj()->RefreshTargetExplorer("Failing in deleting Target file.");
				SEND_DBNLog_MsgARGS(2,5,"Failing in deleting Target file.");
			}
		break;
	case 100:
		i=0;
	//	SEND_DBNLog_MsgARGS(10,2,"%s",(char*)item.data);
		if(getGSynchronize())/*return answer to the caller app (synchronize)*/
		{
			if (item.add2)
				setGEndOfCommand(1);
			i=0;
		//	memset(gDataString,0,sizeof(gDataString));
		//	tmpStr=(char*)&item.data[0];
		//	for(;i<(int)item.length;i++)
		//		gDataString[i]=item.data[i];	//tmpStr[i];
		//	gDataString[i]=NULL;
			item.data[item.length]=NULL;
			setGDataString((char*)item.data);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		break;
	case 101:
		if(getGSynchronize())/*return answer to the caller app (synchronize)*/
		{/*need to implement the return message*/
		/*	i=0;
			tmpStr=(char*)&item.data[0];
			for(;i<MSG_LEN;i++)
				gDataString[i]=tmpStr[i];
			gDataString[i-1]=NULL;
			eventhan=getEventHandle();
			SetEvent(eventhan);*/
		}
		break;
	case 102:/*Init the file for read and write opertions*/

		if(getGSynchronize())/*return answer to the caller app (synchronize)*/
		{/*need to implement the return message*/
		/*	i=0;
			tmpStr=(char*)&item.data[0];
			for(;i<MSG_LEN;i++)
				gDataString[i]=tmpStr[i];
			gDataString[i-1]=NULL;
			eventhan=getEventHandle();
			SetEvent(eventhan);*/
		}
		break;

	case 200:/*File transferring over serial port*/
		
		switch(getPutGet())
		{
		case PUT_FILE:
			if(item.add2 & START_TRANSFERRING)
			{
				SEND_DBNLog_MsgARGS(10,5,"Starting file transferring PC->IRD.");
				set_recv_task_delay(900);   /* 57600/8/(MSG_LEN*QUEUE_MSG_SIZE)~=1 second for waiting before the next response. */
				blocksIndex=0;	
				PCFile=fopen(getTransferFilePath(LOCAL_FILE),"rb");
				fseek(PCFile,0,SEEK_SET);
			}
			if(item.add2 & ERROR_TRANSFERRING)
			{
				/*blocksIndex--;
				fseek(PCFile,blocksIndex*(MSG_LEN*QUEUE_MSG_SIZE),SEEK_SET);*/
				fclose(PCFile);
				return X_ERROR;
			}
			if(item.add2 & LAST_CHUNK)
			{
				fclose(PCFile);
				set_recv_task_delay(NORMAL_RECV_TASK_DELAY);
				if(item.add2==chunksCounter-1) //acknowledgment that everything passed.
				{
					
					getGlobalFileManipulatingObj()->RefreshTargetExplorer("Host to Target finished successfuly.");
					SEND_DBNLog_MsgARGS(10,5,"File transferring PC->IRD was successfully finished.");
					return X_OK;
				}
				else	//error occurred.
					return X_ERROR;
			}
			if(!(item.add2 & (START_TRANSFERRING | ERROR_TRANSFERRING | LAST_CHUNK)))
			{
				getGlobalFileManipulatingObj()->IncProgressBar();
			}


			blocksIndex++;
			chunksCounter=0;
			while(chunksCounter<QUEUE_MSG_SIZE)
			{
				readSize=fread(data,1,MSG_LEN,PCFile);
				if(readSize<MSG_LEN)
				{
					if(!feof(PCFile))//error occurred.
					{
						fclose(PCFile);
						return X_ERROR;
					}
					chunksCounter+=LAST_CHUNK;
				}
				//very bad delay
				//NDS_OS_Time_Delay (50);
				
				SendMsg2IRD(4,readSize,210,chunksCounter,data);

				//NDS_OS_Time_Delay (2000);
				

				chunksCounter++;
			}
			break;
		case GET_FILE:
			if(item.add2 & START_TRANSFERRING)
			{
				SEND_DBNLog_MsgARGS(10,5,"Starting file transferring IRD->PC.");
				filesize=0;
				for(dw=0;dw<4;dw++)
					filesize += item.data[dw]<<(3-dw)*8;
				getGlobalFileManipulatingObj()->SetIRDFileSize(filesize);
				blocksIndex=0;
				chunksCounter=0;
				set_recv_task_delay(20);
				PCFile=fopen(getTransferFilePath(LOCAL_FILE),"wb");
				SendMsg2IRD(4,0,200,0 /*just for triggering the IRD*/,data);
			}
			else if(chunksCounter == (item.add2 & 0xfff))
			{
				if(item.length)
					fwrite(item.data,1,item.length,PCFile);
				chunksCounter++;
				if(item.add2 & LAST_CHUNK)
				{
					if(item.add2 & FILE_CLOSED)
					{
						fclose(PCFile);
						set_recv_task_delay(NORMAL_RECV_TASK_DELAY);
						getGlobalFileManipulatingObj()->RefreshHostExplorer("Target to Host finished successfuly.");
						SEND_DBNLog_MsgARGS(10,5,"File transferring IRD->PC was successfully finished.");
					}
					else
						SendMsg2IRD(4,0,200,item.add2,data);
				}
				else if(chunksCounter == QUEUE_MSG_SIZE)
				{
					blocksIndex++;
					chunksCounter=0;
					getGlobalFileManipulatingObj()->IncProgressBar();
					SendMsg2IRD(4,0,200,0,data);
				}
			}	
			else		//error occurred.
			{
			/*	fseek(PCFile,blocksIndex*(MSG_LEN*QUEUE_MSG_SIZE),SEEK_SET);
				SendMsg2IRD(4,0,200,ERROR_TRANSFERRING,data);*/
				fclose(PCFile);
				return X_ERROR;
			}

			break;
		}
		break;

		/* TF_LONG_MSG_DIR_ITEMS */
        case 500:  /* Data transfer */
            WriteData(BUFFER_ID_DIR_INFO,(const char*)item.data,item.length,item.add2);
            break;

		/* TF_LONG_MSG_FILE */
		case 510:  /* Data transfer */
            WriteData(BUFFER_ID_FILE_TRANSFER,(const char*)item.data,item.length,item.add2);
            break;

        case 550:
		i=0;
		if(getGSynchronize())/*return answer to the caller app (synchronize)*/
		{
			//if (item.add2)
				setGEndOfCommand(1);
	
			item.data[item.length]=0;
			setGDataString((char*)item.data);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		break;

	}
	return X_OK;
}


