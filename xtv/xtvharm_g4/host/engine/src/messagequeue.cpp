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
*  File Name           : messagequeue.cpp
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file is responsable for the queues managment for the received and sent 
*					   : messages.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/src/messagequeue.cpp $Author: SWaksman
*$Date: 7/20/05 9:01p $Modtime:
*$Revision: 1 $Workfile:
*$History: messagequeue.cpp $ 	File history, VSS format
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
 * User: Swaksman     Date: 12/16/01   Time: 1:31p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * For labeling generic version.
 * 
 * *****************  Version 3  *****************
 * User: Swaksman     Date: 11/14/01   Time: 1:37p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/SRC
 * Set headers for the VSS.
*/

#include "stdafx.h"
#include<string.h>
#include<stdlib.h>


//processes handlers.
extern NDS_HANDLE						DequeueParser_handle;
extern NDS_HANDLE						PCRespond_Handle;

void						   *IRD2PCSem;

message_item PC2IRDmessage_queue[QUEUE_MSG_SIZE];

message_item IRD2PCmessage_queue[QUEUE_MSG_SIZE];

static unsigned long PC2IRDenqueueindex;
static unsigned long PC2IRDdequeueindex;
static unsigned long IRD2PCenqueueindex;
static unsigned long IRD2PCdequeueindex;

static short PC2IRDoverload;/*Flag that indicate if enqueue overloading un dequeue message.*/ 
static short IRD2PCoverload;/*Flag that indicate if enqueue overloading un dequeue message.*/ 

/*Initialize queue*/
void InitializeQueue(void)
{
	PC2IRDoverload=0;
	IRD2PCoverload=0;
	PC2IRDenqueueindex=0;
	PC2IRDdequeueindex=0;
	IRD2PCenqueueindex=0;
	IRD2PCdequeueindex=0;
/*	if (NDS_OS_CreateSemaphore(&IRD2PCSem, 0) != NDS_OS_STATUS_OK){
		exit(1);
	}
	if (NDS_OS_ReleaseSemaphore(IRD2PCSem) != NDS_OS_STATUS_OK){
		exit(1);
	}*/
}


/*******************************PC2IRD functions**************************************/

/*Return the PC2IRD enqueue index.*/
unsigned long GetPC2IRDEnqueueIndex(void){return PC2IRDenqueueindex;}

/*Return the PC2IRD dequeue index.*/
unsigned long GetPC2IRDDequeueIndex(void){return PC2IRDdequeueindex;}

/*Inserting PC2IRD message item into the queue*/
XTVCOMSTATUS PC2IRDEnqueueItem(message_item item)
{
	while(PC2IRDenqueueindex==PC2IRDdequeueindex && PC2IRDoverload)
	{
		NDS_OS_Time_Delay (250);
	}
	PC2IRDmessage_queue[PC2IRDenqueueindex].app_id=item.app_id;
	PC2IRDmessage_queue[PC2IRDenqueueindex].length=item.length;
	PC2IRDmessage_queue[PC2IRDenqueueindex].add1=item.add1;
	PC2IRDmessage_queue[PC2IRDenqueueindex].add2=item.add2;
	PC2IRDmessage_queue[PC2IRDenqueueindex].counter=item.counter;
	memcpy(PC2IRDmessage_queue[PC2IRDenqueueindex].data,item.data,item.length/*MSG_LEN*/);
	PC2IRDenqueueindex++;
	PC2IRDenqueueindex=PC2IRDenqueueindex&(QUEUE_MSG_SIZE-1);
	PC2IRDoverload=1;
	return XTVCOM_SUCCESS;
}

/*Taking out PC2IRD item from the queue*/
XTVCOMSTATUS PC2IRDDequeueItem(message_item *item)
{
	while(PC2IRDenqueueindex==PC2IRDdequeueindex && (!PC2IRDoverload))
	{
		NDS_OS_Time_Delay (250);
	}
	item->app_id=PC2IRDmessage_queue[PC2IRDdequeueindex].app_id;
	item->length=PC2IRDmessage_queue[PC2IRDdequeueindex].length;
	item->add1=PC2IRDmessage_queue[PC2IRDdequeueindex].add1;
	item->add2=PC2IRDmessage_queue[PC2IRDdequeueindex].add2;
	item->counter=PC2IRDmessage_queue[PC2IRDdequeueindex].counter;
	memcpy(item->data,PC2IRDmessage_queue[PC2IRDdequeueindex].data,item->length/*MSG_LEN*/);
	PC2IRDdequeueindex++;
	PC2IRDdequeueindex=PC2IRDdequeueindex&(QUEUE_MSG_SIZE-1);
	PC2IRDoverload=0;
	return XTVCOM_SUCCESS;
}

/*******************************IRD2PC functions**************************************/

/*Return the IRD2PC enqueue index.*/
unsigned long GetIRD2PCEnqueueIndex(void){return IRD2PCenqueueindex;}

/*Return the IRD2PC dequeue index.*/
unsigned long GetIRD2PCDequeueIndex(void){return IRD2PCdequeueindex;}

/*Inserting IRD2PC message item into the queue*/
XTVCOMSTATUS IRD2PCEnqueueItem(message_item item)
{
	int time_out=0;
	while(IRD2PCenqueueindex==IRD2PCdequeueindex && IRD2PCoverload)
	{
		/* in order to prevent infinte loop, there will be a counter for the time_out */
		/* when we reach 1 minute delay (loop counter = 240), we will clean up the queue */
		/* and continue as if it was empty */
		NDS_OS_Time_Delay (250);
		if (time_out++ > 240) /* 240 * 250 msec = 1 min */
		{
			message_item temp_item;
			IRD2PCDequeueItem(&temp_item); /* deque whatever is keeping me busy */
			/* throw it away */
		}
	}
	
	IRD2PCmessage_queue[IRD2PCenqueueindex].app_id=item.app_id;
	IRD2PCmessage_queue[IRD2PCenqueueindex].length=item.length;
	IRD2PCmessage_queue[IRD2PCenqueueindex].add1=item.add1;
	IRD2PCmessage_queue[IRD2PCenqueueindex].add2=item.add2;
	IRD2PCmessage_queue[IRD2PCenqueueindex].counter=item.counter;
	memcpy(IRD2PCmessage_queue[IRD2PCenqueueindex].data,item.data,item.length/*MSG_LEN*/);
	IRD2PCenqueueindex++;
	IRD2PCenqueueindex=IRD2PCenqueueindex&(QUEUE_MSG_SIZE-1);
	IRD2PCoverload=1;
	
	NDS_OS_Send_Message (PCRespond_Handle,100/*previndex*/);
	return XTVCOM_SUCCESS;
}

/*Taking out IRD2PC item from the queue*/
XTVCOMSTATUS IRD2PCDequeueItem(message_item *item)
{
	int time_out=0;
	while(IRD2PCenqueueindex==IRD2PCdequeueindex && (!IRD2PCoverload))
	{
		/* in order to prevent infinte loop, there will be a counter for the time_out */
		/* when we reach 1 minute delay (loop counter = 240), we will clean up the queue */
		/* and continue as if it was empty */
		NDS_OS_Time_Delay (250);
		if (time_out++ > 240) /* 240 * 250 msec = 1 min */
		{
			/* we've waited for a minute, nothing can be done. */
			return (XTVCOM_FAILURE);
		}
	}
	item->app_id=IRD2PCmessage_queue[IRD2PCdequeueindex].app_id;
	item->length=IRD2PCmessage_queue[IRD2PCdequeueindex].length;
	item->add1=IRD2PCmessage_queue[IRD2PCdequeueindex].add1;
	item->add2=IRD2PCmessage_queue[IRD2PCdequeueindex].add2;
	item->counter=IRD2PCmessage_queue[IRD2PCdequeueindex].counter;
	memcpy(item->data,IRD2PCmessage_queue[IRD2PCdequeueindex].data,item->length/*MSG_LEN*/);
	IRD2PCdequeueindex++;
	IRD2PCdequeueindex=IRD2PCdequeueindex&(QUEUE_MSG_SIZE-1);
	IRD2PCoverload=0;
	return XTVCOM_SUCCESS;
}
