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
*  File Name           : PC2IRD.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This files is responsable to send the serial messages to the PC. To init 
*					   : the COM and be ready to send the messages.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/PC2IRD.cpp $Author: SWaksman
*$Date: 7/20/05 9:01p $Modtime:
*$Revision: 1 $Workfile:
*$History: PC2IRD.cpp $ 	File history, VSS format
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
 * *****************  Version 3  *****************
 * User: Swaksman     Date: 11/14/01   Time: 1:40p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set file headers to fit VSS.
*/

#include "stdafx.h"
#include <string.h>
#include <stdlib.h>

/*IRD to PC task (before was static)*/
extern NDS_OS_MAIN_FUNCTION	PCtoIRD_Task;

//processes handlers.
extern NDS_HANDLE						DequeueParser_handle;
extern NDS_HANDLE						PCRespond_Handle;

/*Counter of the sent message to the PC*/
UBYTE IRD_MsgCounter;
/*******************************************************************************************/
/*PC2IRDMessageRespond()                                                                   */
/*This function receives an internal message that a new message needs to be sent to the PC.*/
/*The function gets out the msg. from the queue and send it								   */
/*It is required to generalizate the flag to permit to close the respond thread.           */
/*******************************************************************************************/

XTVCOMSTATUS PC2IRDMessageRespond(){
	//unsigned long RespondDequeueIndex;
	message_item IRD_RespondMsg;
	int flag=1;
	INTERNAL_MSG		message;
	XTVCOMSTATUS status;
	while(flag)
	{
		if(!(NDS_OS_Get_Message  (PCRespond_Handle, &message)==NDS_OS_STATUS_OK))
			flag=0;
		if (!message)
		{
			flag=0;
			continue;
		}
		if(IRD2PCDequeueItem(&IRD_RespondMsg)!=XTVCOM_SUCCESS)
			return XTVCOM_FAILURE;	
		
	/*	THERE IS A PROBLEM SHORT AND UNSIGNED LONG.
		WILL BE CHANGED BY SHLOMI
		RespondDequeueIndex = GetIRD2PCDequeueIndex();
		
		if(RespondDequeueIndex != message)
			return XTVCOM_FAILURE;
		exit(1);*/
		status = NDS_SendCOMmsg(IRD_RespondMsg.app_id,
								IRD_RespondMsg.length,
								IRD_RespondMsg.add1,
								IRD_RespondMsg.add2,
								IRD_RespondMsg.counter,
								IRD_RespondMsg.data);
	}
	incClosedTasks();
	return XTVCOM_FAILURE;
}

/*******************************************************************************************/
/*SendMsg2IRD                                                                               */
/*This function is called when any layer wants to send a message to the PC. This function  */
/*inserts the message into the queue and sends an internal message that a new message for  */
/*the PC needs to be sent.                              								   */
/*******************************************************************************************/

XTVCOMSTATUS SendMsg2IRD(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data)
{
	message_item	IRD_msg;
	XTVCOMSTATUS	status;
	int             i;
	IRD_msg.app_id = app_id;
	IRD_msg.add1 = add1;
	IRD_msg.add2 = add2;
	IRD_MsgCounter++;
	IRD_msg.counter = IRD_MsgCounter;
	IRD_msg.length=length;

	if (length==0)
		memset(IRD_msg.data, 0, sizeof(IRD_msg.data));
	else
	{
		if (data == NULL)
			return XTVCOM_FAILURE;
		for (i=0; i<(int)(IRD_msg.length); i++)
		{
			IRD_msg.data[i] = *(data + i);
		}
	}

	status = IRD2PCEnqueueItem(IRD_msg);
	return status;
}


XTVCOMSTATUS PC2IRDInit(void){
	IRD_MsgCounter = 0;
	return(XTVCOM_SUCCESS);
}


void PCtoIRD_Task(void	*dummy){
	XTVCOMSTATUS  status;
	status = PC2IRDInit();
	status = PC2IRDMessageRespond();
}
