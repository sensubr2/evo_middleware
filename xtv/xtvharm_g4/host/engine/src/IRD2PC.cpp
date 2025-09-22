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
*  File Name           : IRD2PC.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file is responsable to init the receive queues and to wait
*					   : in an infinite loop for a message from com glue.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/IRD2PC.cpp $Author: SWaksman
*$Date: 7/20/05 9:01p $Modtime:
*$Revision: 1 $Workfile:
*$History: IRD2PC.cpp $ 	File history, VSS format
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
 * User: Obental      Date: 11/30/04   Time: 2:47p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/SRC
 * Add lenght input check. (line 102)
 * If we recieve illegal Mssage Length we must ignore message
 * 
 * *****************  Version 4  *****************
 * User: Swaksman     Date: 11/14/01   Time: 12:38p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set file headers to fit VSS.
*/

#include "stdafx.h"
#include<stdlib.h>
#include <string.h>
#include <stdio.h>

//processes handlers.
extern NDS_HANDLE						DequeueParser_handle;
extern NDS_HANDLE						PCRespond_Handle;


static int ExitFlag;

void setExitFlag(int exitflag)
{
	ExitFlag=exitflag;
}

static int recv_task_delay;
void set_recv_task_delay(int newDelay){recv_task_delay=newDelay;}

/*////////////////////////////////////////////////////////////////////////*/
/*Receives msg from the glue and advise that a new message has            */
/*being received
	Here the meaning is receive from IRD!														  */
/*////////////////////////////////////////////////////////////////////////*/
XTVCOMSTATUS StartRcvfromIRD(void){


	int i;
	int rest=0,dw;
	XUCHAR msg[MSG_LEN + 5*sizeof(XULONG)],*msgPtr;
	recv_task_delay=NORMAL_RECV_TASK_DELAY;
	
	memset(msg,0,MSG_LEN + 5*sizeof(XULONG));
	INTERNAL_MSG	message;

	XTVCOMSTATUS status;
	message_item msg_struct;
	while (ExitFlag==0)
	{
		msgPtr=&msg[0];
		status = NDS_GetCOMmsg(msgPtr);
		if (status == XTVCOM_SUCCESS){
			msg_struct.app_id = 0;
			msg_struct.length = 0;
			msg_struct.add1 = 0;
			msg_struct.add2 = 0;
			msg_struct.counter = 0;
			for(dw=0;dw<4;dw++)
			{
			msg_struct.app_id += msg[0+dw]<<(3-dw)*8;
			msg_struct.length += msg[4+dw]<<(3-dw)*8;
			msg_struct.add1 += msg[8+dw]<<(3-dw)*8;
			msg_struct.add2 += msg[12+dw]<<(3-dw)*8;
			msg_struct.counter += msg[16+dw]<<(3-dw)*8;
			}
			// check if the length is legal , (add by OBT)
			if ((msg_struct.length > MSG_LEN) || (msg_struct.length < 0))
			{
				//if lenght is not good - disregard message
				continue;
			}
			for (i=0; i<(int)(msg_struct.length); i++)
			{
				msg_struct.data[i] = msg[ 20 + i];
			}
			status = PC2IRDEnqueueItem(msg_struct/*PC_msg*/);
			message = NEW_MESSAGE;
			status = NDS_OS_Send_Message (DequeueParser_handle, message);
			if(status!=NDS_OS_STATUS_OK)
				exit(1);

		}
		NDS_OS_Time_Delay (recv_task_delay);
	}
	CloseHandle(getHCOM());
	incClosedTasks();
	return XTVCOM_SUCCESS;
}


