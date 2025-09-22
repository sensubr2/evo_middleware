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
*  Project Name			: XTV Harmonizer
*  Task/Module Name		:
*  File Name			: messagequeue.h
*  Author				: Shlomo Waksman
*  Originated			: 30/07/01 
*						:
*  Description			: This file is responsible for the queues managment for the received and sent 
*						: messages.
*						:			
*						: The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*						: a general module that gives the ability to comunicate the Target(IRD) and the
*						: Host (PC).
*						:
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 8:34p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/inc/messagequeue.h $Author: SWaksman
*$Date: 7/20/05 8:34p $Modtime:
*$Revision: 1 $Workfile:
*$History: messagequeue.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 8:34p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 4  *****************
 * User: Swaksman     Date: 12/16/01   Time: 1:30p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * For labeling generic version.
 * 
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 11/15/01   Time: 11:02a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * Set header to be VSS compliant.
*/
/*#include "XTVFSAPI.h"*/
/*#define QUEUESIZE						0x10 *The max size of the queue.*/



#include <PCcom.h>

typedef int						XTVCOMSTATUS;

typedef struct _message_item message_item;

/*Initialize queue*/
void InitializeQueue(void);

/*Checks if there is new messages at the queue
int IsNewItems(void);*/

/*******************************PC2IRD functions**************************************/

/*Return the PC2IRD enqueue index.*/
unsigned long GetPC2IRDEnqueueIndex(void);

/*Return the PC2IRD dequeue index.*/
unsigned long GetPC2IRDDequeueIndex(void);

/*Inserting PC2IRD message item into the queue*/
XTVCOMSTATUS PC2IRDEnqueueItem(message_item item);

/*Taking out PC2IRD item from the queue*/
XTVCOMSTATUS PC2IRDDequeueItem(message_item *item);

/*******************************IRD2PC functions**************************************/

/*Return the IRD2PC enqueue index.*/
unsigned long GetIRD2PCEnqueueIndex(void);

/*Return the IRD2PC dequeue index.*/
unsigned long GetIRD2PCDequeueIndex(void);

/*Inserting IRD2PC message item into the queue*/
XTVCOMSTATUS IRD2PCEnqueueItem(message_item item);

/*Taking out IRD2PC item from the queue*/
XTVCOMSTATUS IRD2PCDequeueItem(message_item *item);
