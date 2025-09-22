/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  Author:      Semion Zak

  Description:  

  Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  History:    $History: datetime.c $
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
 * *****************  Version 3  *****************
 * User: Szak         Date: 12/25/01   Time: 7:21p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 11/28/01   Time: 3:13p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
********************************************************************************/
#include <stdlib.h> 
#include "xtvfs.h"
#include "pcdisk.h"
#include "tdate.h"
/* calculate date and time of the last change for file */
static XSTATUS DateTime(FINODE* pinode, TDATE_TIME* ptime)
{
	XSTATUS	stat;
	TDATE_GREGORIAN gtime;
	gtime.year	= (XUSHORT)((pinode->fdate >> 9) + 1980);		/* 4 digit year (e.g 2002) */
	gtime.month	= (XUCHAR)((pinode->fdate >> 5) & 0xF);      /* 1(Jan)-12(Dec) */
	gtime.day	= (XUCHAR)((pinode->fdate & 0x1F) << 1);		/* 1-31 */
	gtime.hours	= (XUCHAR)(pinode->ftime >> 11) ;			/* 0-23 */
	gtime.mins	= (XUCHAR)((pinode->ftime >> 5) & 0x3F);		/* 0-59 */
	gtime.secs	= (XUCHAR)((pinode->ftime & 0x1F) << 1);		/* 0-59 */
	gtime.wkday	= 0;		/* 0(Sun)-6(Sat) */
	gtime.milli	= 0;		/* 0-999 */
	stat = TDATE_FromGregorian(&gtime, ptime);
	return stat;
}

#define TIME_TRESHOLD 10000L
/* true, if last change time of files differs more then TIME_TRESHOLD milisecs */
int DateTimeDifferent(FINODE* pinode1, FINODE* pinode2)
{
	TDATE_TIME	time1, time2;
	XSTATUS		stat;
	XLONG		dif;
	int			ret = 0;

	stat = DateTime(pinode1, &time1);
	if(X_OK != stat)
		return 0;
	stat = DateTime(pinode2, &time2);
	if(X_OK != stat)
		return 0;
	dif = TDATE_Diff(time1, time2);
		if(labs(dif) > TIME_TRESHOLD){
			ret = 1;
		  XDBG_Printf("\n DateTimeDifferent: %lu %lu \n", time1.time, time2.time);
		}
	return ret;
}