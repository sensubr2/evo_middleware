/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:       AllocateBlocks.c
	Author:     Semion Zak

	Description:  API for Disk fragmentation test.

	Last changed by $Author: Obental $
	$Modtime: 2/08/05 11:21a $
	$Revision: 1 $
	History:    $History: allocateblocks.c $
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
 * User: Szak         Date: 7/05/01    Time: 8:52a
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * \n at the debug output line end
 * 
 * *****************  Version 12  *****************
 * User: Szak         Date: 6/06/01    Time: 3:54p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 10  *****************
 * User: Szak         Date: 4/22/01    Time: 1:27p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * use po_seek in place of XtvFs_Seek
 * 
 * *****************  Version 9  *****************
 * User: Szak         Date: 4/15/01    Time: 4:26p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * EXTENTion
 * 
 * *****************  Version 8  *****************
 * User: Szak         Date: 1/28/01    Time: 3:00p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XtvfsSeek return value fix
 * 
 * *****************  Version 7  *****************
 * User: Szak         Date: 12/18/00   Time: 1:12p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * XDBG_Printf 
 * 
 * *****************  Version 6  *****************
 * User: Szak         Date: 12/11/00   Time: 1:56p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Get rid of Byte
 * 
 * *****************  Version 5  *****************
 * User: Szak         Date: 11/29/00   Time: 9:43a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * Add GetMaxLBA
 * 
 * *****************  Version 4  *****************
 * User: Szak         Date: 11/13/00   Time: 11:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * XTVFS_GetContiguousAllocatedBlocks fix + fragment disk tool +
 * partitioning merge from CAD1/Devided
 * 
 * *****************  Version 3  *****************
 * User: Szak         Date: 11/01/00   Time: 10:58a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * Check bloks added
 * 
 * *****************  Version 2  *****************
 * User: Szak         Date: 10/31/00   Time: 10:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsH
 * 64 bits file size checked with little files
****************************************************************************/

#include "xtvfs.h"
#include "pcdisk.h"
#include <stdio.h>
#include <assert.h>
#include "AllocateBlocks.h"
#include "extent.h"

XTVFSSTATUS XTVFS_GetClasterSize( char* drive, XLONG* size)
{
	if(!size)
		return(XTVFS_ERROR);
	*size = pc_cluster_size(drive);
	if(*size)
		return(XTVFS_SUCCEED);
	else
		return(XTVFS_ERROR);
}

XTVFSSTATUS XTVFS_GetMinLba ( xtvfsFile handle, LBA *lba)
{
	PC_FILE *	pfile;
	pfile = pc_fd2file(handle, 0);
	if(!pfile)
		return XTVFS_ERROR;
	*lba = pfile->pobj->pdrive->firstclblock + pfile->pobj->pdrive->partition_base;
		return(XTVFS_SUCCEED);
}


XTVFSSTATUS XTVFS_AllocateBlocks ( xtvfsFile handle,XI64* numbytes, LBA lba)
{
	int			tempreturn;
	PC_FILE *	pfile;
	long		start_cluster, high;
/*	long		temp; */
	XI64		possible_extention, xlba_offset, xlba_size;
	XTVFSSTATUS ret;	  
	unsigned int ext_handle;
	unsigned long lba_offset, lba_size;
	LBA			lba1;
	
	pfile = pc_fd2file(handle, 0);
	if(!pfile)
		return XTVFS_ERROR;
	start_cluster = pc_sec2cluster(pfile->pobj->pdrive, lba - pfile->pobj->pdrive->partition_base);
	if(!start_cluster) 
		return XTVFS_ERROR;
	tempreturn = pc_sec2index(pfile->pobj->pdrive, lba - pfile->pobj->pdrive->partition_base);
	if(tempreturn){
		XDBG_Printf("\n not on cluster boundary %d\n", tempreturn); 
		return XTVFS_ERROR;
	}
	XI64ShiftR(&xlba_offset, &pfile->fptr, 9);
	XI64GetLong(&xlba_offset, &high, &lba_offset);
	if(!po_extend_file(handle, numbytes , start_cluster, PC_FIXED_FIT, FALSE, &possible_extention))
		return(XTVFS_ERROR);
	lba1 = pc_cl2sector(pfile->pobj->pdrive,pfile->fptr_cluster) + pfile->pobj->pdrive->partition_base; /*FAT32*/
	assert(lba == lba1);

	XI64ShiftR(&xlba_size, &possible_extention, 9);
	XI64GetLong(&xlba_size, &high, &lba_size);

//	ret = XTVFS_Seek(handle,numbytes,PSEEK_CUR, &possible_extention);
	ret = po_lseek(handle,numbytes,PSEEK_CUR, &possible_extention);
	ext_handle = GetExtHandle(handle);
	ExtentAdd(								/* Add extent in process of writing */
		ext_handle,			/* returned by ExtentWriteFileOpen */
		lba_offset,						/* offset in file in sectors */
		lba,							/* LBA on disk */
		lba_size						/* block size */
		);
	return ret; 
}


XTVFSSTATUS XTVFS_CheckBlocks (XI64* numbytes, LBA lba)
{
	long		cluster;
	DDRIVE*		pdrive;
	XI64		xoffset, cluster_size;
	CLUSTERTYPE next;
	int			tempreturn;

	pdrive = pc_drno2dr(0);
	if(!pdrive) 
		return XTVFS_E_DEVICE;
	cluster = pc_sec2cluster(pdrive, lba - pdrive->partition_base);
	if(!cluster) 
		return XTVFS_ERROR;
	tempreturn = pc_sec2index(pdrive, lba - pdrive->partition_base);
	if(tempreturn){
		XDBG_Printf("\n not on cluster boundary %d\n", tempreturn); 
		return XTVFS_ERROR;
	}
	XI64SetLong(&cluster_size, 0, pdrive->bytespcluster);
	for(XI64SetLong(&xoffset, 0, 0); XI64GE(numbytes, &xoffset); XI64Add(&xoffset, &xoffset, &cluster_size)){
		if(!pc_faxx(pdrive, cluster++, &next) || next)
			  return(XTVFS_ERROR);
	}
	return(XTVFS_SUCCEED);

}
long XTVFS_GetMaxLBA()
{
	DDRIVE*		pdrive;
	long		cluster;

	pdrive = pc_drno2dr(0);
	if(!pdrive) 
		return XTVFS_E_DEVICE;
	cluster = (pdrive->maxfindex - 1) * pdrive->secpalloc  +
				pdrive->firstclblock + pdrive->partition_base - 1;
	return cluster;
}
