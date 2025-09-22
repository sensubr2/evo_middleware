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
*  File Name           : RecTestApp.h
*  Author              : David Salis
*  Originated          : 25/06/01
*
*  Description         : Metadata recording header file
*                      :
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision: 1 $$Author: Obental $$Date: 7/20/05 9:29p $
*
******************************************************************************/

/****************************************************************
*							VSS									*
*****************************************************************
*$Archive: /XTV/XTVHarmonizer/HarmG4/Host/engine/raspchip/inc/RecTestApp.h $Author:
*$Date: 7/20/05 9:29p $Modtime:
*$Revision: 1 $Workfile:
*$History: RecTestApp.h $ 	File history, VSS format
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:29p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/raspchip/inc
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Shrosenb     Date: 11/15/04   Time: 3:37p
 * Created in $/XTV/XTVHarmonizer/UserInterface/Communication.dll/RaspChip/Inc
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
 * *****************  Version 3  *****************
 * User: Dsalis       Date: 7/15/01    Time: 2:22p
 * Updated in $/XTV/XTVHarmonizer/Environment/PC/MetaConsole/MetaRecordPlay/Inc
 * Added new file header style.
******************************************************************************/

#include "ndstypes.h"
#include "xtvtypes.h"
#include "Raspldi.h"

/* Define max # of scrambled elementary streams */
#define MAX_SCR_STREAMS 6  

typedef enum
{
	ENGLISH,
	HEBREW
} STREAM_LANG;


typedef enum
{
	PAT=(NDS_USHORT) 0,
	CAT=(NDS_USHORT) 1,
	EMMs=(NDS_USHORT) 2,
	VIDEO=(NDS_USHORT) 3,
	AUDIO=(NDS_USHORT) 4,
	ECMs=(NDS_USHORT) 5,
	PCR=(NDS_USHORT) 6,
	NULPKT=(NDS_USHORT) 7
} PID_TYPE;

typedef struct
{
	NDS_USHORT		espid;
    PID_TYPE		pType;
	STREAM_LANG		sLang;
	NDS_USHORT		ecmpid;
} PMT_ES_STREAM;

typedef struct
{
	int progNumber;
	PMT_ES_STREAM PmtEsStreams[6];
} PMT;



XSTATUS RecTestApp(char *metaDirName, char *mpegFileName, char *F2PFile, char *lowEventsFile, char *lowPayloadsFile, RASP_EVENT *pidList);
XSTATUS PlayTestApp(char *metaDirName, char *mpegFileName, char *lowEventsFile, char *F2PFile, RASP_EVENT *pidList);

PMT CreatePmt(int progNumber, RASP_EVENT *pidList);
