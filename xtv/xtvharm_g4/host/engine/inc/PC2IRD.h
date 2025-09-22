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
*  File Name			: PC2IRD.h
*  Author				: Shlomo Waksman
*  Originated			: 30/07/01 
*						:
*  Description			: This file is responsible for the respondes of the pc to 
*						: results that has came from the IRD.
*						:			
*						: The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*						: a general module that gives the ability to comunicate the Target(IRD) and the
*						: Host (PC).
*						:
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 8:35p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/inc/PC2IRD.h $Author: SWaksman
*$Date: 7/20/05 8:35p $Modtime:
*$Revision: 1 $Workfile:
*$History: PC2IRD.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 8:35p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 11/15/01   Time: 11:02a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * Set header to be VSS compliant.
*/


/*functions*/
#include <PCcom.h>



/*Sends a messge to the PC. May be called from any task*/
XTVCOMSTATUS SendMsg2IRD(XULONG app_id,XULONG length,XULONG add1,XULONG add2,XUCHAR *data);

/*Sends a message from the queue to the com port for the PC*/
XTVCOMSTATUS PC2IRDMessageRespond(void);

/*Inits the IRDtoPC com. Called in the PCtoIRD_Task.*/
XTVCOMSTATUS PC2IRDInit(void);

/*NDS_GetCOMmsg(PC_msg.action,PC_msg.length,PC_msg.add1,PC_msg.add2,PC_msg.counter,PC_msg.data);*/


