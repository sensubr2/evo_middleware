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
*  File Name           : fsmessageparser.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file is the parser of the file system testing operations.
*					   : Responsable to manage the responses of the file system test application.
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

#include "stdafx.h"
#include<string.h>
#include<stdlib.h>
#include<stdio.h>
#include "xtvfsapi.h"

int FSTestsMessageParser(message_item item)
{


	HANDLE eventhan;
	char respondStr[MSG_LEN];
	int i;
	static tindex=0;

	switch(item.add1)
	{
	case 100:
		i=0;
		SEND_DBNLog_MsgARGS(10,2,"%s",(char*)item.data);
		if(getGSynchronize())/*return answer to the caller app (synchronize)*/
		{
			if (item.add2)
				setGEndOfCommand(1);
			i=0;
			item.data[item.length]=NULL;
			setGDataString((char*)item.data);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		break;
	case 101:
		if(getGSynchronize())/*return answer to the caller app (synchronize)*/
		{/*need to implement the return message*/
			i=0;
			item.data[item.length]=NULL;
			setGDataString((char*)item.data);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		break;
	case 102:/*Init the file for read and write opertions*/

		if(getGSynchronize())/*return answer to the caller app (synchronize)*/
		{/*need to implement the return message*/
			i=0;
			item.data[item.length]=NULL;
			setGDataString((char*)item.data);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}
		break;

	case 200:/* Response for synchronized to the Target ! */
		if(item.add2)
		{
			respondStr[0]=1;//success
			setGDataString(respondStr);
			setGEndOfCommand(1);
			eventhan=getEventHandle();
			SetEvent(eventhan);
		}

	case 500:
			
		// This message is received from the TARGET when running the 
		// File-System Automation tests. The data field contains the
		// current test number that should be displayed on the GUI.

		// Run the Message CallBack function in the Harmonizer Dlg
		// that will display the test number to the GUI Message Box.
        if(getMsgCBFunc()!=NULL)
		    getMsgCBFunc()((void *)item.data, item.add1);

		break;
  	
	}
	return 1;
}


