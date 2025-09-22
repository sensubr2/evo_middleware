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
*  File Name           : COM.H
*  Author              : Shlomo Waksman
*  Originated          : 30/07/01 
*
*  Description         : This file includes all the relelvant files for the host/target communication.
*					   : In this file are also defined the Host and target status definition.This 
*					   : status are relevant to each specific tool e.g. RASP Harmonizer or FS 
*					   : Harmonizer,then if another tool needs more status definition these needs to  
*					   : be added here.
*					   :			
*					   : The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*					   : a general module that gives the ability to comunicate the Target(IRD) and the
*					   : Host (PC).
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 8:33p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/inc/COM.H $Author: SWaksman
*$Date: 7/20/05 8:33p $Modtime:
*$Revision: 1 $Workfile:
*$History: COM.H $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 8:33p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 3  *****************
 * User: Swaksman     Date: 11/15/01   Time: 11:01a
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * Set header to be VSS compliant.
*/

#ifndef _COM_H_INC
#define _COM_H_INC

/*include files*/
#include "XtvTypes.h"

#define CPPUser
#include "engine.h"

#ifndef _PORTING_INCLUDE
#define _PORTING_INCLUDE
#include "porting.h"
#endif

#include "portwin.h"
#include "PCcom.h"
#include "messagequeue.h"
#include "messageparser.h"
#include "PCcomGlue.h"
#include "IRD2PC.h"
#include "PC2IRD.h"
#include "FileTransfer.h"

#define SEND_DBNLog
#include "Dbnlmsgs.h"

typedef unsigned char	    UBYTE;

extern XUCHAR                   PCStatus;
extern XUCHAR                   IRDStatus;


/*IRD STATUS DEFINITION*/
#define IRD_READY               19; /*The IRD is ready to be init*/
#define IRD_RELAX               20; /*Waiting for PC orders.     */
#define IRD_DATA_RECEIVED		21;
#define IRD_FILTERING			22;
#define IRD_FILTERING_FINISHED	23;
#define IRD_SENDING_F2P         24;
#define IRD_F2P_SEND_FINISH     25;

/*PC STATUS DEFINITION*/
#define PC_READY				40; /*The PC is ready to be init*/
#define PC_RELAX                41; /*Waiting for USER orders.  */
#define PC_FILTERING			42;
#define PC_FILTERING_FINISHED	43;
#define PC_COMPARING_ELU        44;
#define PC_COMPARING_F2P        45;
#define PC_FINISH_ELU_COMPARE   46;  
#define PC_FINISH_F2P_COMPARE   47; 




typedef void __stdcall tCBfn  (char * LogStr);
typedef tCBfn *PtCBfn ;

#endif
