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
*  File Name           : RASPmessageparser.h
*  Author              : Tzvi Gerstl
*  Originated          : 30/07/01 
*
*  Description         : For each action in add1 are called the relevant set of functions.
*					   : 
*					   : In this file the ELU and the F2P are imported from the IRD.
*					   : As well these files are compared with the created files in the Host (PC).
*					   :			
*					   : The communication module was developed for the Harmonizer tool(RASP/XTVFS), but it is 
*					   : a general module that gives the ability to comunicate the Target(IRD) and the
*					   : Host (PC).
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 8:44p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/inc/RASPmessageparser.h $Author: SWaksman
*$Date: 7/20/05 8:44p $Modtime:
*$Revision: 1 $Workfile:
*$History: RASPmessageparser.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 8:44p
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
 #ifndef _raspmessageparser
#define _raspmessageparser

typedef enum
{
	XTVPARS_SUCCESS = 0,  				/* success								*/
	XTVPARS_FAILURE,					/* general failure						*/
	XTVPARS_INCORRECT_STATUS
	/* Add more error return codes here, as needed. */
} XTVPARS_STATUS;

XTVPARS_STATUS RASPparser(message_item item);

#endif /*_raspmessageparser*/