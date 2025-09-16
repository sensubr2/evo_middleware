/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  File:       dir.c
  Author:      Semion Zak

  Description:  Disk catalog output.

  Last changed by $Author: Szak $
	$Modtime: 10/08/03 12:46p $
  $Revision: 19 $
  History:    $History: dir.c $
 * 
 * *****************  Version 19  *****************
 * User: Szak         Date: 10/08/03   Time: 12:49p
 * Updated in $/Tree/MODULES/XTVSer/XTVFS/XTVFS_API/src
 * 
 * *****************  Version 16  *****************
 * User: Szak         Date: 6/13/02    Time: 5:33p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 6/12/02    Time: 5:38p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * Ver.12.00.A
 * 
 * *****************  Version 14  *****************
 * User: Szak         Date: 4/04/02    Time: 6:08p
 * Updated in $/NEW/Modules/XTVFS/src
 * no conflict with nec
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
#define MAXDEPTH	1

#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvfs.h"
#include "xporting.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_file.c",XFS)

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int XtvDirEnumcb(char *path,xtvfsStatusObject *pstat)
{
	XDEBUG_DEFINE_FUNC(XtvDirEnumcb)
	long			high;
	unsigned long	low;
	int				day, month, year, sec, min, hour;
	
	XI64GetLong(&pstat->fsize, &high, &low);
	
	day		= pstat->fdate & 0x1F;
	month	= (pstat->fdate >> 5) & 0xF;
	year	= (pstat->fdate >> 9) + 1980;
	sec		= (pstat->ftime & 0x1F) << 1;
	min		= (pstat->ftime >> 5) & 0x3F;
	hour	= (pstat->ftime >> 11);
	XDEBUG_ERROR_10(XDEBUG_RAW_MSG_FLAG,"%15s : %10s : %ld : %10lu : %d.%d.%d : %d/%d/%d ",
		path, pstat->lfname, high, low, hour, min, sec, day, month, year);
	if(pstat->fattribute & ADIRENT) {
		XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG," D");
        XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DIR, E_XDAT_LOG_LEVEL_TRACE ," %15s : %10s : %d : %10u : %d.%d.%d : %d/%d/%d  D",
		path, pstat->lfname, high, low, hour, min, sec, day, month, year);
	}
	else {
		/* need to print full text as XDAT always append CR to printed text */
        XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DIR, E_XDAT_LOG_LEVEL_TRACE ," %15s : %10s : %d : %10u : %d.%d.%d : %d/%d/%d ",
		path, pstat->lfname, high, low, hour, min, sec, day, month, year);
	}
	X_NDS_OS_Time_Delay(2);  /* delay for proper print out */
	return XTVFS_SUCCEED;
}


static void DirEx(char* root, char* PATTERN, int context)
{
	XDEBUG_DEFINE_FUNC(DirEx)

    XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DIR, E_XDAT_LOG_LEVEL_TRACE ,"       Name      : Long Name : Size(high:low) : Time : Date : Directory\n");
	XDEBUG_ERROR_0(XDEBUG_RAW_MSG_FLAG, "       Name      : Long Name : Size(high:low) : Time : Date : Directory\n");
	XTVFS_EnumerateEx(root, XTVFS_MATCH_DIR | XTVFS_MATCH_FILES , PATTERN, MAXDEPTH, context, XtvDirEnumcb);
	pc_mem_check();

}

void dir(char* root, char* PATTERN)
{
	int context = GetUserContext();
	DirEx(root, PATTERN, context);
}
