/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  File:       PcPrint10.c
  Author:     Semion Zak

  Description:  XTVFS disk format

  Last changed by $Author: Obental $
  $Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  $History: PcPrint10.c $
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
 * User: Swaksman     Date: 9/09/02    Time: 3:04p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/OS_Porting/Win/src
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 11/28/01   Time: 3:12p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Test
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 1/01/01    Time: 11:31a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/PC/SRC
 * return to printf in place of o_printf
****************************************************************************/
 
#include <stdio.h>
typedef void* V10[10];

int NDS_OS_Print10(char* format, V10 parm)
{
		return printf ( 
				format, 
				parm[0], parm[1], parm[2], parm[3], parm[4], 
				parm[5], parm[6], parm[7], parm[8], parm[9] );

}

char* XDBG_gets(char* X)
{
	return gets(X);
}