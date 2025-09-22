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
*  File Name           : PlayRecordParser.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file is the parser of the play/record testing operations.
*					   : Responsable to manage the responses of the play/record test application.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/PlayRecordParser.cpp $Author: SWaksman
*$Date: 7/20/05 9:01p $Modtime:
*$Revision: 1 $Workfile:
*$History: PlayRecordParser.cpp $ 	File history, VSS format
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
 * *****************  Version 5  *****************
 * User: Shrosenb     Date: 6/02/04    Time: 1:35p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC
 * Added cases to the parser for live open/close
 * 
 * *****************  Version 4  *****************
 * User: Swaksman     Date: 11/14/01   Time: 1:50p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set file headers to fit VSS.
*/

#include "stdafx.h"
#include<string.h>
#include<stdlib.h>
#include<stdio.h>
#include "xtvfsapi.h"




XSTATUS PlayRecordMessageParser(message_item item)
{
	int i;
	HANDLE eventhan;
	char respondStr[MSG_LEN];
	memset(respondStr,0,MSG_LEN);
	switch(item.add1)
	{
	case 1:		/* init */
		break;
	case 2:		/* Terminiate*/
		break;
	case 3:/* Record Open*/
	case 4:/* Record Close*/
	case 5:/* Play Open */
	case 6:/* Play Close */
	case 7:/* Seek stream */
	case 8:/* Set speed */
	case 9:/* Live Open*/
	case 10:/* Live Close */
	case 11:/* Emm Start */
	case 12:/* Emm Stop */
	case 13:/* cut start */
    case 14:/* divide start */
	case 15:/* reset time base start */
    case 16:/* get duration start */
    case 17:/* divide to 2 start */
		if(item.add2)
		{
			respondStr[0]=1;//success ILYA chnaged this to 0 and below to 1 !!!
			setGDataString(respondStr);
			setGEndOfCommand(1);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		else
		{
			respondStr[0]=0;//failure
			setGDataString(respondStr);
			setGEndOfCommand(1);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		break;
    case 18:/* Get Position with return value from target as position*/
		if(item.add2)
		{
			setGDataString((char*)item.data);
			setGEndOfCommand(1);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		else
		{
			respondStr[0]=0xFFFFFFFF;//failure
			setGDataString(respondStr);
			setGEndOfCommand(1);
			eventhan=getEventHandle();
			SetEvent(eventhan);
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
	

	}
	return X_OK;
}


