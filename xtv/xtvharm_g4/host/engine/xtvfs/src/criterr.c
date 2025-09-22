/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:       Criterr.c
	Author:     Semion Zak

	Description:  critical error handler.

	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: criterr.c $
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
 * *****************  Version 12  *****************
 * User: Szak         Date: 11/28/01   Time: 7:13p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 11  *****************
 * User: Szak         Date: 11/27/01   Time: 4:22p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 11/27/01   Time: 12:44p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 64 bits file size checked with little files
****************************************************************************/
#include <stdio.h>
#include <string.h>
#include <pcdisk.h>


char *med_st[] = 
{ 
    "", "BAD_FORMAT",
    "CRERR_NO_CARD", "CRERR_BAD_CARD", "CRERR_CHANGED_CARD",
    "CRERR_CARD_FAILURE", "CRERR_ID_ERROR" ,"CRERR_ECC_ERROR" 
};

#define tstshow(X) tm_printf(X)


static void tstshow2(PFCHAR str1, PFCHAR str2)
{
char buf[80];
    strcpy(buf, str1);
    strcat(buf, str2);
    tstshow(buf);
}



XHddLow_ERROR_REACTION  critical_error_handler(int driveno, int media_status, dword sector)
{

DDRIVE *pdr;
int needs_flush;
	tstshow("Disk critical error. ");
    pdr = mem_drives_structures+driveno;
    if (pdr->fat_is_dirty || pc_test_all_fil(pdr))
        needs_flush = TRUE;
    else
        needs_flush = FALSE;

    tstshow2("Media status == ", med_st[media_status]);
    tstshow2("Volume == ", (PFCHAR)(pdr->volume_label));
    if (needs_flush)
        tstshow("Volume is dirty");
    else
        tstshow("Volume is clean");
    tstshow2("Serial number :", (PFCHAR)(pdr->drv_serial_number));
  return (CRITICAL_ERROR_ABORT);
}



