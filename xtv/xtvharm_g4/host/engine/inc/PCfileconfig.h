/*****************************************************************************
*  Copyright (c) 2001  : NDS - News Digital Systems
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
*  File Name           : PCfileconfig.h
*  Author              : Shlomo Waksman
*  Originated          : 22/09/01 
*
*  Description         : High speed data transfering API 
*					   : Related to document XT-T109 (section 5.2).
*                      : Vendors implementation.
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
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/inc/PCfileconfig.h $Author: SWaksman
*$Date: 7/20/05 8:44p $Modtime:
*$Revision: 1 $Workfile:
*$History: PCfileconfig.h $ 	File history, VSS format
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
 * *****************  Version 3  *****************
 * User: Swaksman     Date: 2/26/02    Time: 4:11p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * 
 * *****************  Version 2  *****************
 * User: Swaksman     Date: 12/16/01   Time: 1:19p
 * Updated in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * NEC parallel port DLL in.
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 11/11/01   Time: 6:49p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/COMMUNICATION.DLL/INC
 * File transferring through com port. homogenous msg len
 * 
 * *****************  Version  *****************
 * User: SWaksman       Date: 22/09/01    Time: 2:16p
 * Updated in $/XTV
 * Added new file header style

*******************************************************************************/



/******************** TYPE DEFINITIONS ****************************************/

/******************** LOCAL FUNCTION PROTOTYPES *******************************/

/******************** MODULE-LEVEL DATA ***************************************/

/******************** GLOBAL FUNCTIONS ****************************************/
#ifdef __cplusplus
extern "C"
{
#endif

/******************************************************************************************\
|
| NDS_connect
|
| This function connects the client to th host. 
|
| IN:	void
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
XSTATUS NDS_connect();

/******************************************************************************************\
|
| NDS_disconnect
|
| This function disconnects the client from the host. 
|
| IN:	void
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
XSTATUS NDS_disconnect();

/******************************************************************************************\
|
| NDS_fget
|
| This function copies a file from the host's distantfile to a localfile. 
|
| IN:	localfile - path of the local file. 
|		distantfile - path of the distant file.
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
XSTATUS NDS_fget(const char *localfile, const char *distantfile);

/******************************************************************************************\
|
| NDS_fput
|
| This function copies a file from the localfile to the host's distantfile. 
|
| IN:	localfile - path of the local file. 
|		distantfile - path of the distant file.
|
| OUT:	X_OK / X_ERROR.		  
|
\******************************************************************************************/
XSTATUS NDS_fput(const char *localfile, const char *distantfile);

#ifdef __cplusplus
}
#endif



