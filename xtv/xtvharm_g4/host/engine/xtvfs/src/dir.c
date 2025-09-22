/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  File:       dir.c
  Author:      Semion Zak

  Description:  Disk catalog output.

  Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  History:    $History: dir.c $
 * 
 * *****************  Version 1  *****************
 * User: Obental      Date: 7/20/05    Time: 9:57p
 * Created in $/XTV/XTVHarmonizer/HarmG4/Host/engine/xtvfs/src
 * copy Host(GUI) files from ClearCase to SourceSafe
 * Version G4 4.0.6
 * Source: 
 * From Stream:       G4env_proj\G4env_proj_Integration
 * base line:             G4env_proj_07_20_2005_G4_406.4626
 * Selector: baseline:G4env_proj_07_20_2005_G4_406.4626@\SkyLA_PVOB
 * 
 * *****************  Version 1  *****************
 * User: Swaksman     Date: 9/09/02    Time: 3:24p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 13  *****************
 * User: Szak         Date: 12/25/01   Time: 7:23p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 12  *****************
 * User: Szak         Date: 11/28/01   Time: 2:36p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 11  *****************
 * User: Szak         Date: 10/16/01   Time: 9:57a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Defensive against "stream only change" bug
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 10/14/01   Time: 3:24p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * try to fix stream overwrite/append bug
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 6/26/01    Time: 2:42p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Depth 0
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 6/24/01    Time: 3:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Less wornings
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 6/20/01    Time: 8:14p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 6/20/01    Time: 10:33a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Directory indication, better format
 *
******************************************************************************/ 
#define MAXDEPTH	2

#include "XTVFSAPI.h"
#include "pcdisk.h"

int XtvDirEnumcb(char *path,xtvfsStatusObject *pstat)
{
	long			high;
	unsigned long	low;
	XI64GetLong(&pstat->fsize, &high, &low);
	XDBG_Printf("\n %15s : %10s : %d : %10u : %u : %u ",
		path, pstat->lfname, high, low, pstat->fdate, pstat->ftime);
	if(pstat->fattribute & ADIRENT)
		XDBG_Printf(" D");
	return XTVFS_SUCCEED;
}

void dir(char* root, char* PATTERN)
{

	XDBG_Printf("\n       Name      : Long Name : Size(high:low) : Date : Time : Directory");
//	pc_mem_check();
	XTVFS_Enumerate(root, XTVFS_MATCH_DIR | XTVFS_MATCH_FILES , PATTERN, MAXDEPTH, XtvDirEnumcb);
	pc_mem_check();

}
