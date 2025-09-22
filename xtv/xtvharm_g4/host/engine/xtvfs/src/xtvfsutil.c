/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV 
	Module:			XTVFS
	File:			XtvFsUtil.c
	Author:			Semion Zak
	Date:			11/06/2000

	Description:	FDisk, Format and ScanDisc utils
					FDisk:  partitionType isn't implemented yet 

  Last changed by $Author: Obental $
  $Modtime: 2/08/05 11:21a $
  $Revision: 1 $
  $History: xtvfsutil.c $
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
 * User: Swaksman     Date: 9/09/02    Time: 3:25p
 * Created in $/XTV/XTVHarmonizer/UserInterface/GUI/MFC/XtvFsPcLib/XTVFS/src
 * 
 * *****************  Version 34  *****************
 * User: Szak         Date: 2/07/02    Time: 5:44p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * Make Multi happy with (void)
 * 
 * *****************  Version 33  *****************
 * User: Szak         Date: 2/05/02    Time: 11:57a
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * PC <--> STB disc transfer without prepearing / posttransform 
 * 
 * *****************  Version 32  *****************
 * User: Szak         Date: 12/31/01   Time: 6:12p
 * Updated in $/XTV/XTV_2_0/Modules/xtvfs/src
 * get avay ST wornings
 * 
 * *****************  Version 31  *****************
 * User: Szak         Date: 12/25/01   Time: 7:23p
 * Updated in $/NEW/Modules/XTVFS/src
 * 
 * *****************  Version 29  *****************
 * User: Szak         Date: 6/18/01    Time: 5:24p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * set clear flug in in XtvfsScanPartition
 * 
 * *****************  Version 28  *****************
 * User: Szak         Date: 6/18/01    Time: 3:05p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Flush sat in XtvfsScanPartition
 * 
 * *****************  Version 27  *****************
 * User: Szak         Date: 6/18/01    Time: 2:23p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * Less wornings
 * 
 * *****************  Version 26  *****************
 * User: Szak         Date: 6/06/01    Time: 3:55p
 * Updated in $/XTV/XTV_0_5/Modules/XTVFS/Common/Src
 * From Ver.8.01.b
 * 
 * *****************  Version 28  *****************
 * User: Szak         Date: 5/23/01    Time: 6:42p
 * Updated in $/XTV/XTV_0_5/Experiment/8/xtvfs/Common/Src
 * 
 * *****************  Version 25  *****************
 * User: Szak         Date: 12/14/00   Time: 2:37p
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Init / Flush / Dirty stuff checked on PC
 * 
 * *****************  Version 24  *****************
 * User: Szak         Date: 12/05/00   Time: 9:57a
 * Updated in $/Backup/Modules/XTVFSX/Common/Src
 * Integer IO size
 * 
 * *****************  Version 23  *****************
 * User: Szak         Date: 11/20/00   Time: 1:50p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsUtil
 * NDS-XTV - MSky21 : The First format on PC fail.
 * bug: partition number i value was changed by mistake in LBA translation
 * Fix: use local variable scale in place of i
 * 
 * *****************  Version 22  *****************
 * User: Szak         Date: 11/19/00   Time: 2:55p
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsUtil
 * Clean up non existing errors
 * 
 * *****************  Version 21  *****************
 * User: Szak         Date: 11/13/00   Time: 11:01a
 * Updated in $/XTV/XTVFS/XTVFSX/XtvFsUtil
 * XTVFS_GetContiguousAllocatedBlocks fix + fragment disk tool +
 * partitioning merge from CAD1/Devided

****************************************************************************/
#include "pcdisk.h"
#include "XtvFsUtil.h"
#include "XtvHdWrap.h"
#include <string.h> 
#ifdef _MSC_VER
//#include <assert.h>
#endif 

unsigned long GetPartitionSize( PTABLE_ENTRY *ents )
{ 
	unsigned long temp;

	temp = to_DWORD((byte *)&(ents->p_size) );
	/* Convert from sectors ( 512 bytes ) to MBytes ( 1024 * 1024 ) Bytes */
	return ( temp / 2 );
}


XSTATUS XtvfsGetDriveCount(int* pdriveCount)
{
	*pdriveCount = 1;
	return X_OK;
}

void FreeBlock0(BLKBUFF* pbuf)
{
    pc_free_buf(pbuf, TRUE);
}

XSTATUS ReadBlock0(BLKBUFF** ppbuf)
{
    BLKBUFF *buf;
    /* Grab some working space   */
    buf = pc_scratch_blk();
    if (!buf)
        return X_ERROR;
    
    /* Read block zero   */
    if (!devio_read(0, 0 , buf->data , 1, TRUE)){
		FreeBlock0(buf);
		return X_ERROR;
	}
	*ppbuf = buf;
	return X_OK;
}

XSTATUS WriteBlock0(BLKBUFF* pbuf)
{
    /* Write block zero   */
    if (!devio_write(0, 0 , pbuf->data , 1, TRUE)){
		return X_ERROR;
	}
	return X_OK;
}


XSTATUS GetPtable(BLKBUFF** ppbuf, PTABLE* ptable)
{
	XSTATUS res;
    XUCHAR *pbuf;
	res = ReadBlock0(ppbuf);
	pbuf = (*ppbuf)->data + 0x1be; /* The info starts at buf[1be] */
	if(X_ERROR == res){
#ifdef _MSC_VER
		memset(pbuf, 0, sizeof(PTABLE));
#else
		pc_free_buf(*ppbuf, TRUE);
		return X_ERROR;
#endif
	}
	/* Copy the table to a word alligned buffer   */
	copybuff(ptable, pbuf, sizeof(PTABLE));
	if(0xAA55 == to_WORD (( byte *)&ptable->signature))
		return X_OK;
	pc_free_buf(*ppbuf, TRUE);
	return XTVFS_E_PARTITION;
}

XSTATUS SetPtable(BLKBUFF* ppbuf, PTABLE* ptable)
{
	XSTATUS res;
    XUCHAR *pbuf;
	if(!FormatAllowed()){
		set_errno(XTVFS_E_ACCESS);
		return XTVFS_E_ACCESS;
	}
	/* Copy the table to a word alligned buffer   */
	pbuf = ppbuf->data + 0x1be; /* The info starts at buf[1be] */
	copybuff(pbuf, ptable, sizeof(PTABLE));

	res = WriteBlock0(ppbuf);
	if(X_ERROR == res)
		return X_ERROR;
	return X_OK;
}


XSTATUS XtvfsGetPartitionInfo(int driveno, int* partitionCount, XULONG partitionSize[4], XTVFS_PARTITION_TYPE partitionType[4]) /* partition size in kilobaytes */
{
    BLKBUFF *buf;
    PTABLE part;
    int i;
	XSTATUS res;

	res = GetPtable(&buf, &part);
	if(X_ERROR == res)
		return X_ERROR;

	if (to_WORD((byte *) &part.signature)  ==  0xAA55){
		/* Read through the partition table.  */
		for (i = 0; i < 4; i++){
			if ( part.ents[i].p_typ ){
				partitionSize[i] = GetPartitionSize( &part.ents[i]);
			}
			else 
				break;
		}
		*partitionCount = i;
		res = X_OK;
	}
	else
		*partitionCount = 0;

	FreeBlock0(buf);
	return X_OK;
}


#define MAX_DRIVES_COUNT 1
static XHddLow_DRIVE_INFO sDriveInfo[MAX_DRIVES_COUNT];
XSTATUS XtvfsUtilOpen(int driveno)
{
	_pc_memory_init();
	sDriveInfo[driveno].StructureSize = sizeof(XHddLow_DRIVE_INFO);
	return XHOpen(driveno, &sDriveInfo[driveno]);
}

XSTATUS XtvfsUtilClose(int driveno)
{
	return XHClose(1); /* free XTVFSH resources */
	return X_OK;
}

XUCHAR GetMediaDescriptor(int driveno)
{
	return sDriveInfo[driveno].MediaDescriptor;
}

XUCHAR GetAllocationUnit(int driveno)
{
	return sDriveInfo[driveno].AllocationUnit;
}

XSTATUS GetDiskGeometry(int driveno, int* pheadsCount, int* psecPtrack, int* pcylCount, XULONG* ptotalLba)
{
	if(driveno >= MAX_DRIVES_COUNT)
		return X_ERROR;
	*pheadsCount = sDriveInfo[driveno].NumHeads;
	*psecPtrack	 = sDriveInfo[driveno].SecPTrack;
	*pcylCount   = sDriveInfo[driveno].NumCylinders;
	*ptotalLba	 = sDriveInfo[driveno].TotalLba;
	return X_OK;
}

/*
XULONG GetDiskSize( int driveno)
{
	int headsCount, secPtrack, cylCount;
	GetDiskGeometry(&headsCount, &secPtrack, &cylCount);
	return ( headsCount * secPtrack * cylCount ) / 2 ;
}
*/

int SectorSize(void){return 512;} 
/* partitionType isn't implemented yet */
XSTATUS XtvfsAddPartition(int driveno, XULONG partitionSize, XTVFS_PARTITION_TYPE partitionType) /* partition size in kilobaytes */
{
    BLKBUFF *buf;
    PTABLE part;
    int i = 0;
	XSTATUS res = X_OK;
	int headsCount, secPtrack, cylCount;
/*	int head, sec, cyl; */
	XULONG used_size = 0, free_size, disk_size;
	XULONG sectors_in_K = 1024 / SectorSize();
    byte  s_head = 1;
    dword  s_cyl = 0;
	word  sec = 1;

//	assert(sectors_in_K * SectorSize() == 1024);

	GetDiskGeometry(driveno, &headsCount, &secPtrack, &cylCount, &disk_size);
/*	used_size = secPtrack - 1; */
	/* translation */
	if(cylCount >= 1024){
		int scale = 255 / headsCount;
		headsCount  *= scale;
		cylCount	/= scale;
/*		disk_size = headsCount * cylCount * secPtrack;    wrong calculation */
	}
	res = GetPtable(&buf, &part);
	if(X_ERROR == res)
		return X_ERROR;
	/* No return X_ERROR; latter before FreeBlock0 */
	if (to_WORD((byte *) &part.signature)  ==  0xAA55){
		/* Read through the partition table  */
		for(i = 0; (i < 4 ) && part.ents[i].p_typ; i++){
			byte* pcylsec = (byte *) &part.ents[i].e_cyl;
			sec = (XUSHORT)pcylsec[0] & 0x3f;
			s_cyl = (pcylsec[0] >> 6) << 8;
			s_cyl |= pcylsec[1];
			s_head = part.ents[i].e_head;
		}
		if(i >= 4)
			return X_ERROR;
	}
	else
		fr_WORD( (byte *)&(part.signature), (word)0xaa55);
	if(i > 0 ){
		if(sec > secPtrack){
			sec -= secPtrack;
			if(++s_head >= headsCount){
				s_head -= headsCount;
				s_cyl++;
			}
		}
	}
	used_size = sec - 1 + secPtrack * (s_head + headsCount * s_cyl);
/*	disk_size = cylCount * headsCount * secPtrack;	SZak */
	if(disk_size <= used_size){
		res = X_ERROR;			/* No  space */
	} else{
		free_size = (disk_size - used_size) ;
		partitionSize = partitionSize * sectors_in_K;	/* in sectors */
		if((free_size < partitionSize) || (free_size == 0))
			res = X_ERROR;			/* No sufficient space */
		else {
			XULONG start, end, tmp;
		    word utemp, utemp2;
			start = used_size;
			part.ents[i].s_head = s_head;
			utemp = (word)((s_cyl & 0xff) << 8);   /* Low 8 bit to hi bite */
			utemp2 = (word)((s_cyl >> 2) & 0xc0);  /* Hi 2 bits to bits 6 + 7 */ 
			utemp |= utemp2;
			utemp |= sec;
			fr_WORD((byte *)&(part.ents[i].s_cyl), utemp);
			fr_DWORD((byte*)&part.ents[i].r_sec, start); 
			part.ents[i].boot	= 0;
			if(partitionSize == 0)
				partitionSize = free_size;
			if((partitionSize >> 11) >= 512) 
				part.ents[i].p_typ	= 0x0C;  /* FAT32 */
			else
				part.ents[i].p_typ	= 0x0E;  /* FAT16 */

			/* calculate partitition end */
			end = sec + partitionSize - 1;	
			tmp = end/secPtrack;			/* tracks count */
			sec = (word)(1 + end - tmp * secPtrack);
			end = tmp + s_head;
			tmp = end/headsCount;			/* cyls count */
			s_head = (byte)(end - tmp * headsCount);
			s_cyl += tmp;

			part.ents[i].e_head = s_head;

			utemp = (word)((s_cyl & 0xff) << 8);   /* Low 8 bit to hi bite */
			utemp2 = (word)((s_cyl >> 2) & 0xc0);  /* Hi 2 bits to bits 6 + 7 */ 
			utemp |= utemp2;
			utemp |= sec;
			fr_WORD((byte *)&(part.ents[i].e_cyl), utemp);

			fr_DWORD((byte*)&part.ents[i].p_size,partitionSize);
			res = SetPtable(buf, &part);
		}
	}
	FreeBlock0(buf);
	return res;
}

XSTATUS XtvfsDeletePartition(int driveno)
{
    BLKBUFF *buf;
    PTABLE part;
    int i = 0;
	XSTATUS res;

	if(!FormatAllowed()){
		set_errno(XTVFS_E_ACCESS);
		return XTVFS_E_ACCESS;
	}
	res = GetPtable(&buf, &part);
	if(X_ERROR == res)
		return X_ERROR;

	if (to_WORD((byte *) &part.signature)  ==  0xAA55){
		/* Read through the partition table  */
		while((i < 4 ) && part.ents[i].p_typ) 
			i++;
		if(i){
			part.ents[i - 1].p_typ  = 0;
			part.ents[i - 1].p_size = 0;
		}
		else
			res = X_ERROR;
	}
	else
		res = X_ERROR;
	if(res == X_OK)
		res = SetPtable(buf, &part);

	FreeBlock0(buf);
	return res;
}


XSTATUS XtvfsScanPartition(int driveno, int partitionNumber, XTV_SCAN_MODE scanMode)
{
	XtvfsChkDisk("b:", scanMode == XTVFS_FIX);	
	XtvfsChkDisk("a:", scanMode == XTVFS_FIX);	
	if(scanMode == XTVFS_FIX)
		SetClean();
	return X_OK;
}

XSTATUS XtvfsCleanPartitionTable(int driveno)
{
    BLKBUFF *buf;
    PTABLE part;
	XSTATUS res;

	res = GetPtable(&buf, &part);
	if(X_ERROR == res){
	    buf = pc_scratch_blk();
	    if (!buf)
		    return X_ERROR;
	}
	memset(&part, 0, sizeof(part));
	fr_WORD( (byte *)&(part.signature), (word)0xaa55);
	res = SetPtable(buf, &part);

	FreeBlock0(buf);
	return X_OK;
}
