/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:       Criterr.c
	Author:     Semion Zak

	Description:  critical error handler.

	Last changed by $Author: Szak $
	$Modtime: 7/29/04 14:00 $
	$Revision: 1 $
	History:    $History: criterr.c $
 * 
 * *****************  Version 1  *****************
 * User: Szak         Date: 8/04/04    Time: 16:25
 * Created in $/Tree/MODULES/XTVSer/XTVFS_Ph3.2/ertfs/src
 * 
 * *****************  Version 18  *****************
 * User: Szak         Date: 6/25/03    Time: 2:02p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE_Phase3/XTVSer/XTVFS/src
 * 
 * *****************  Version 16  *****************
 * User: Szak         Date: 3/03/03    Time: 2:18p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS/src
 * From XTVFS_FS
 * 
 * *****************  Version 19  *****************
 * User: Szak         Date: 12/17/02   Time: 16:16
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_RB/src
 * wrong media status print bug
 * 
 * *****************  Version 18  *****************
 * User: Szak         Date: 11/26/02   Time: 9:11
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_RB/src
 * XTVFS_FS
 * 
 * *****************  Version 17  *****************
 * User: Szak         Date: 11/07/02   Time: 17:18
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_CS/src
 * Ver.RB.25
 * 
 * *****************  Version 17  *****************
 * User: Szak         Date: 9/30/02    Time: 3:40p
 * Updated in $/Tree/ENVIRONMENTS/Sky+/NEC_OpenTV_PACE/XTVSer/XTVFS_RB/src
 * fix tstshow2
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 5/28/02    Time: 5:22p
 * Updated in $/NEW/Modules/XTVFS/src
 * from XTVFSCN
 * 
 * *****************  Version 15  *****************
 * User: Szak         Date: 5/12/02    Time: 9:44a
 * Updated in $/NEW/Modules/XTVFSCN/src
 * 
 * *****************  Version 13  *****************
 * User: Szak         Date: 4/04/02    Time: 6:08p
 * Updated in $/NEW/Modules/XTVFS/src
 * no conflict with nec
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
#ifndef __KERNEL__
#include <stdio.h>
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"


char *med_st[] = 
{ 
    "", "BAD_FORMAT",
    "CRERR_NO_CARD", "CRERR_BAD_CARD", "CRERR_CHANGED_CARD",
    "CRERR_CARD_FAILURE", "CRERR_ID_ERROR" ,"CRERR_ECC_ERROR" 
};

#define tstshow(X) tm_printf(X)

static void tstshow2(PFCHAR str1, PFCHAR str2)
{
    tstshow(str1);
    tstshow(str2);
}



XHddLow_ERROR_REACTION  critical_error_handler(int diskno, int media_status, dword sector)
{
	LPARTITION	*plpart;
	int			needs_flush;
	int			med_st_size = sizeof(med_st)/sizeof(char*);
    int			ppartno;

	tm_printf_2("\n SZ@NDS: !!!!! Disk %d critical error. !!!!!\n",diskno);

	/* Loop over all physical partitions of this disk */
	for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS ; ppartno++){
		if(PPARTNO_TO_DISKNO(ppartno) == diskno){
			plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
			if(plpart){
				tm_printf_2("\n ppartno == %d :\n",ppartno);
				if (plpart->fat_is_dirty || pc_test_all_fil(ppartno)) {
					needs_flush = TRUE;
				} else {
					needs_flush = FALSE;
				}
				if(media_status < med_st_size) {
					tstshow2("Media status == %d",med_st[media_status]);
				} else {
					XDBG_Printf("\n  media_status = %d",media_status);
				}
				XDBG_Printf("\n sector = %u = 0x%x", sector, sector);
				if (needs_flush) {
					tstshow("Volume is dirty");
				} else {
					tstshow("Volume is clean");
				}
			}
		}
	}
  return (XHddLow_ABORT);
}



