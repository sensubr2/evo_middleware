/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
  File:       CheckDiskInit.c
  Author:     Semion Zak

  Description:  Initial disk check: If it isn't shut down properly, call checkdisk.
				if it is impossible to fix - format it..

  Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  History:    $History: checkdiskinit.c $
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
 * User: Szak         Date: 2/07/02    Time: 5:43p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * Make Multi happy with (void)
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 11/28/01   Time: 6:13p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/Src
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 11/28/01   Time: 2:36p
 * Updated in $/XTV/XTV_2_0/Modules/XTVFS/Src
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 7/05/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * \n at the debug output line end
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 6/04/01    Time: 9:46a
 * Updated in $/XTV/XTV_0_5/Experiment/XTVFS/Common/Src
 * Claim logdrive
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 2/21/01    Time: 9:57a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 12/19/00   Time: 8:49a
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Debug prints
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 12/14/00   Time: 2:37p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Init / Flush / Dirty stuff checked on PC
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 12/10/00   Time: 4:49p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Add CheckDiskInit
*****************************************************************************/
#include "xtvfs.h"
#include "XtvFsUtil.h"
#include "pcdisk.h"
#include "portkern.h"

typedef enum disk_state{
	GOOD,
	BAD,
	VERY_BAD,
	PROGRAM_ERROR
}DISK_STATE;


DISK_STATE DiskState(void)
{
	DISK_STATE		ret;
	DDRIVE*			pdr;
	CLUSTERTYPE		value1;
	CLUSTERTYPE		clean_mask = 0x8000000, 
					error_mask = 0x4000000,
					ok_mask = clean_mask | error_mask;
    OS_CLAIM_LOGDRIVE(0);
	if(!pc_i_dskopen(0))	/* failed to mount disk */
		ret = VERY_BAD;
	else{
		pdr = pc_drno2dr(0);
		if(!pdr)
			ret = PROGRAM_ERROR;
		else if(!pc_faxx(pdr, 1, &value1))
			ret = VERY_BAD;	/* failed to read FAT */
		else if((value1 & ok_mask) != ok_mask)
			ret = BAD;
		else ret = GOOD;
	}
	OS_RELEASE_LOGDRIVE(0);
	return ret;
}

XTVFSSTATUS XTVFS_CheckDiskInit(void)
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	int			state;
	ret = XtvfsUtilOpen(0);
	if(ret != XTVFS_SUCCEED)
		return ret;
	state = DiskState();
/*	state = BAD;			//force scandisk */
	switch (state){
	case GOOD:
		break;
	case BAD:
		XDBG_Printf(" \n Bad disk state: Scanning..."); 
		ret = XtvfsScanPartition(0, 0, XTVFS_FIX);
		if(XTVFS_ERROR != ret){
			XDBG_Printf(" \n  Scan: OK\n"); 
			break;
		}
	case VERY_BAD:
		XDBG_Printf(" \n Very Bad disk state: Formating..."); 
		XtvfsCleanPartitionTable(0);
		XtvfsUtilClose(0);
		XtvfsUtilOpen(0);
		ret = XtvfsAddPartition(0, 0, XTVFS_DATA);
		ret = XtvfsFormatPartition(0, 0);
		if(XTVFS_SUCCEED == ret){
			XDBG_Printf(" \n  Format: OK\n"); 
			ret = XTVFS_FORMATED;
		}
		else {
			ret = XTVFS_ERROR;
			XDBG_Printf(" \n  Format: failed\n"); 
		}
	}
	XtvfsUtilClose(0);
	return ret;
}
