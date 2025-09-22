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
*  Task/Module Name    : Rasp Chip Simulator
*  File Name           : RASPstubs.c
*  Author              : Tzvi Gerstl
*  Originated          : 20/07/01  01:07:00
*
*  Description         : This file contains stub functions to be able to use the 
*					   : rasp chip simulation stand alone (without the metatadata
*					   : and Verifier) 
*                      
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:42p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/raspchip/src/RASPstubs.cpp $Author:
*$Date: 7/20/05 9:42p $Modtime:
*$Revision: 1 $Workfile:
*$History: RASPstubs.cpp $ 	File history, VSS format                                  
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:42p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/raspchip/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Shrosenb     Date: 11/15/04   Time: 3:37p
 * Created in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspChip/Src
 * for revised rasp chip
 * 
 * *****************  Version 2  *****************
 * User: Shrosenb     Date: 5/09/04    Time: 6:18p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspChip
 * support for GetTSPayload
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/20/01    Time: 11:43a
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/RaspChip
 * 
 * *****************  Version 1  *****************
 * User: Tgerstl      Date: 7/20/01    Time: 1:48a
 * Created in $/XTV/XTVHarmonizer/Modules/RASP/PC/SRC
 * Functions:
 * sendEcmToVerifier - Sends ECM to the Verifier (CA driver)
 * RecTestApp - starts the test application*/

#include "stdafx.h"
#include "ndstypes.h"
#include "RaspChip.h"
#include "Raspldi.h"


XSTATUS RecTestApp(char *metaDirName, char *mpegFileName, char *F2PFile, char *lowEventsFile, char *lowPayloadsFile, RASP_EVENT *pidList)
{
	return (X_OK);
}
