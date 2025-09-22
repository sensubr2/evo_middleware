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
*  File Name			: PCcomglue.h
*  Author				: Shlomo Waksman
*  Originated			: 30/07/01 
*						:
*  Description			: This header includes prototypes of the port init/send/recv handlers.
*						:			
*						: The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*						: a general module that gives the ability to comunicate the Target(IRD) and the
*						: Host (PC).
*						:
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 3 $$Author: Swaksman $$Date: 11/15/01 11:02a $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC/PCcomglue.h $Author: SWaksman
*$Date: 11/15/01 11:02a $Modtime:
*$Revision: 3 $Workfile:
*$History: PCcomglue.h $ 	File history, VSS format
 * 
 * *****************  Version 3  *****************
 * User: Swaksman     Date: 11/15/01   Time: 11:02a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * Set header to be VSS compliant.
*/

/*semaphores*/
/*void				   *HWsemaphore;*/

/*functions*/

/*inits the port*/
XTVCOMSTATUS COM_init(void);

int PortChange(void);

XTVCOMSTATUS setTargetIPAddress(char *ip);

void setComPort(int ComPort);

extern "C"
{
/*gets a message from the port, the message is stored in the msg_struct.*/
XTVCOMSTATUS NDS_GetCOMmsg(XUCHAR *msg);
}
/*send a message to the port*/
XTVCOMSTATUS NDS_SendCOMmsg(XULONG app_id,
							XULONG lenght,
							XULONG add1,
							XULONG add2,
							XULONG counter,
							XUCHAR *data);


const HANDLE getHCOM();