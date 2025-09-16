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
 
  Last changed by $Author: Szak $
  $Modtime: 7/29/04 14:00 $
  $Revision: 1 $
****************************************************************************/
#ifndef __KERNEL__
#include <string.h>
#include <limits.h>

#else
#include <linux/string.h>

#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "xtvfsutil.h"
#include "xtvhdwrap.h"
#include "xtvfspower.h"
#include "xtvfs.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfsutil.c",XFS)
/* size in bytes of all 4 partition table entries and the signature */
/* This will be used in memcpy in order to ensure that we will not cause a memory corruption, in case compiler will add some padding */
#define XTVFS_SIZE_OF_PARTITION_TABLE 66
/* size in bytes of an entry in the partition table*/
#define XTVFS_SIZE_OF_ENTRY_IN_PARTITION_TABLE 16

/* The address of the MBR copy */
#define MBR_COPY_LBA 32 


static void FreeBlock(BLKBUFF* pbuf)
{
	pc_free_buf(pbuf, TRUE);
}
/** @brief the function reads an MBR block from the disk.

	@param [in] diskno the disk identifier
	@param [in] ppbuf a pointer to a block pointer
	@param [in] blockno the number of the block to read
	
	@return XTVFS_SUCCEED if and only if the operation was successful.
*/
static XTVFSSTATUS ReadMBR(int diskno,BLKBUFF** ppbuf, int blockno)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	int			mbr_read_status ; 
	int			bufTaken = FALSE ;
	BLKBUFF		*buf;
	XDEBUG_DEFINE_FUNC(ReadMBR);

	/* Grab some working space   */
	pc_scratch_blk(&buf);
	XDEBUG_ASSERT( NULL != buf ) ; 
	XERR_CHECK_RAISE(NULL != buf, status, XTVFS_E_NO_MEM); 
	bufTaken = TRUE ; 

	/* With MSD scheme ppartno and diskno are the same, so we use diskno instead of ppartno */
	mbr_read_status = devio_read(diskno, blockno , buf->data , 1, TRUE) ; 
	XERR_CHECK_RAISE( 0 != mbr_read_status, status, XTVFS_ERROR); 

	*ppbuf = buf;
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT 
	if ( TRUE == bufTaken) {
		FreeBlock(buf);
	}
	set_errno(status);
	return status;
}

/** @brief the function writes both MBR and its backup to the disk.

	@param [in] diskno the disk identifier
	@param [in] ppbuf a pointer to a block pointer
	
	@return XTVFS_SUCCEED if and only if the operation was successful.
*/
static XTVFSSTATUS WriteMBR(int diskno,BLKBUFF* pbuf)
{
	int devio_write_status ; 
	XTVFSSTATUS status = XTVFS_ERROR; 

	XDEBUG_DEFINE_FUNC(WriteMBR) ;

	/* Write block zero   */
	/* With MSD scheme ppartno and diskno are the same, so we use diskno instead of ppartno */
	devio_write_status = devio_write(diskno, 0 , pbuf->data , 1, TRUE) ; 
	XERR_CHECK_RAISE(0 != devio_write_status, status, XTVFS_ERROR); 

	/* Write a copy of the partition table */
	/* With MSD scheme ppartno and diskno are the same, so we use diskno instead of ppartno */
	devio_write_status = devio_write(diskno, MBR_COPY_LBA , pbuf->data , 1, TRUE) ; 
	XERR_CHECK_RAISE(0 != devio_write_status, status, XTVFS_ERROR); 

	status = XTVFS_SUCCEED  ;
XDEBUG_EXIT_POINT
	return status;
}

/** @brief the function writes both Boot Sector and its backup to the disk.

	@param [in] ppartno the disk identifier
	@param [in] pBootSector a pointer to a block pointer
	@param [in] isFourKLayout 1 if is 4K layout, otherwise 0.
	
	@return XTVFS_SUCCEED if and only if the operation was successful.
*/
XTVFSSTATUS WriteBootSector(int ppartno,byte* pBootSector,int isFourKLayout)
{
	int 			devio_write_status ; 
	unsigned long  	boot_sector_backup ;
	XTVFSSTATUS 	status = XTVFS_ERROR; 

	XDEBUG_DEFINE_FUNC(WriteBootSector) ;

	/* Write sector zero   */
	devio_write_status = devio_write(ppartno, 0 , pBootSector , 1, FALSE) ; 
	XERR_CHECK_RAISE(0 != devio_write_status, status, XTVFS_ERROR); 

	if (TRUE == isFourKLayout) 
	{
		boot_sector_backup = BOOT_SECTOR_4K_LAYOUT_BACKUP ;
	} 
	else 
	{
		boot_sector_backup = BOOT_SECTOR_BACKUP ; 
	}
	/* Write a copy of the boot sector */
	devio_write_status = devio_write(ppartno,  boot_sector_backup , &(pBootSector[0]), 1, FALSE);
	XERR_CHECK_RAISE(0 != devio_write_status, status, XTVFS_ERROR); 

	status = XTVFS_SUCCEED  ;
XDEBUG_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetPtable(int diskno, BLKBUFF** ppbuf, PTABLE* ptable,
						int shouldSucceed, int isInvisible)
/*!<
  \Description: Reads partition table. If fails, writes to sector 0 default 
	(full disk partition) partition table and returns it to user. The table is 
	correct, not depending on write success or failure. 
  \Parameters: 
      \- diskno        : in : disk number
      \- ppbuf         : out: sector 0 content, buffer should be freed by user
      \- ptable        : out: partition table
      \- shouldSucceed : in : if 1, build partition table in case of error,
							  if 0, return error  in case of error
	  \- isInvisible	: in : 1, if the partition should be invisible when mounted under Windows,						  
  \Returns: XTVFS_E_PARTITION if the failed to calculate partition table, 
			XTVFS_SUCCEED othervice.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XTVFSSTATUS	orig_mbr_read_status;
	XTVFSSTATUS	copy_mbr_read_status;
	int			isOrigMbrValid = FALSE ; 
	int			isCopyMbrValid = FALSE ; 
	XUCHAR      *pbuf;
    int         ppartno;
	XDEBUG_DEFINE_FUNC(GetPtable); 
	XDEBUG_LOW_REPORT_5(0u,"ENTER: diskno=%d,ppbuf=%p,ptable=%p,shouldSucceed=%d,isInvisible=%d ",
		diskno,
		ppbuf,
		ptable,
		shouldSucceed,
		isInvisible
		); 


	/* set "error" values */
	ptable->signature	= 0;
	*ppbuf				= 0;

	orig_mbr_read_status = ReadMBR(diskno,ppbuf,0);
	if(XTVFS_SUCCEED == orig_mbr_read_status){
		/* ReadMBR succeed */
		/* Copy the table to a word aligned buffer   */
		pbuf = (*ppbuf)->data + 0x1be; /* The info starts at buf[1be] */
		memcpy(ptable, pbuf, XTVFS_SIZE_OF_PARTITION_TABLE);
		if( (MBR_SIGNATURE == to_WORD (( byte *)&ptable->signature)) ||
					(INVISIBLE_MBR_SIGNATURE == to_WORD (( byte *)&ptable->signature))) {
			/* Partition signature is OK */
			isOrigMbrValid = TRUE ; 
		} else {
			/* Partition signature is wrong */
			XDEBUG_ERROR_3(0u,"diskno=%d, partition table copy signature is wrong (0x%x instead of 0xAA55/0x2727), isInvisible = %d",
				diskno,
				to_WORD (( byte *)&ptable->signature), isInvisible);
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_WARN , " Signature is Wrong !!!!!");
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_SECTOR_0, XDAT_STATUS_WARN,to_WORD (( byte *)&ptable->signature));
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_SECTOR_0, "Partition Signature is Wrong");

		}
		FreeBlock(*ppbuf); 
	} else {
		XDEBUG_WARNING_0(0u,"Original MBR read failed"); 
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_WARN , " Read failed !!!!!");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_SECTOR_0, XDAT_STATUS_WARN,status);
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_SECTOR_0, "Read sector 0 failed");
	}

	copy_mbr_read_status = ReadMBR(diskno,ppbuf,MBR_COPY_LBA);
	if(XTVFS_SUCCEED == copy_mbr_read_status){
		/* ReadMBR succeed */
		/* Copy the table to a word aligned buffer   */
		pbuf = (*ppbuf)->data + 0x1be; /* The info starts at buf[1be] */
		memcpy(ptable, pbuf, XTVFS_SIZE_OF_PARTITION_TABLE);
		if( (MBR_SIGNATURE == to_WORD (( byte *)&ptable->signature)) ||
				(INVISIBLE_MBR_SIGNATURE == to_WORD (( byte *)&ptable->signature))) {
			/* Partition signature is OK */
			isCopyMbrValid = TRUE ; 
		}  else {
			/* Partition signature is wrong */
			XDEBUG_ERROR_3(0u,"diskno=%d, partition table copy signature is wrong (0x%x instead of 0xAA55/0x2727), isInvisible = %d",
				diskno,
				to_WORD (( byte *)&ptable->signature), isInvisible);
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_WARN , " Signature is Wrong !!!!!");
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_SECTOR_0, XDAT_STATUS_WARN,to_WORD (( byte *)&ptable->signature));
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_SECTOR_0, "Partition copy Signature is Wrong");

		}
		FreeBlock(*ppbuf); 
	}
	else {
		XDEBUG_WARNING_0(0u,"Copy of MBR read failed"); 
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_WARN , " copy Read failed !!!!!");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_SECTOR_0, XDAT_STATUS_WARN,status);
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_SECTOR_0, "Read sector 0 copy failed");
	}
	
	/* if disk is not formatted or corrupted (signature not valid), do not try to recover */
	if ( (XTVFS_SUCCEED == orig_mbr_read_status) && (FALSE == isOrigMbrValid)) {
		XERR_RAISE(status, XTVFS_E_PARTITION); 
	}
	/* With MSD scheme ppartno and diskno are the same, so we use diskno instead of ppartno */
	ppartno = diskno;
	if (TRUE == isOrigMbrValid) {
		if (FALSE == isCopyMbrValid) {
			/* write both sectors - copy from original to the backup MBR
				We are writing both sectors in this case for maintenance purposes.
				We assume that this will reduce the probability of both sectors to be bad.
			*/
			XDEBUG_WARNING_0(0u,"Recovering MBR copy from original MBR"); 
			status = XtvfsSectorCpy(ppartno, MBR_COPY_LBA, 0, TRUE);
			XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_E_HARDWARE) ;
			status = XtvfsSectorCpy(ppartno, 0, 0, TRUE);
			XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_E_HARDWARE) ;
		}
	} else {
		if (TRUE == isCopyMbrValid) {
			/* write both sectors - copy from backup to original 
				We are writing both sectors in this case for maintenance purposes.
				We assume that this will reduce the probability of both sectors to be bad.
			*/
			XDEBUG_WARNING_0(0u,"Recovering MBR from copy"); 
			status = XtvfsSectorCpy(ppartno, 0, MBR_COPY_LBA, TRUE);
			XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_E_HARDWARE) ;
			status = XtvfsSectorCpy(ppartno, MBR_COPY_LBA, MBR_COPY_LBA, TRUE);
			XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_E_HARDWARE) ;

		}
	}

	/* if the original is a bad sector, and the copy is not valid or bad sector,
	 repair according to old scheme. Meaning that it is assumed that it is 512 
	 bytes layout. This will recover the drives that had old scheme */
	if ((XTVFS_ERROR == orig_mbr_read_status) && (FALSE == isCopyMbrValid) ) {
		if(shouldSucceed ||(XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_PARTITION_TABLE)){
			XDEBUG_WARNING_0(0u,"Trying to Recover MBR"); 
            /*If we did not find the corresponding ppart,exit with error*/
	        XERR_GO(MAX_NUM_PHYS_PARTS > ppartno);
			status = XtvfsMakePartitionInPtable(diskno,ppartno, ptable, NULL, FALSE,FALSE, isInvisible);
			XERR_GO(XTVFS_SUCCEED == status);
		} else {
			XDEBUG_WARNING_0(0u,"ReadMBR failed, no recovery allowed");
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_ERR , " Recovery is disabled !!!!!");
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_SECTOR_0, XDAT_STATUS_FAIL,0);
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_SECTOR_0, "Partition table recovery is disabled");
			XERR_RAISE(status, XTVFS_E_PARTITION); 
		}
	}
	/* If we got here then either:
		- MBR was read from original location, or
		- MBR was read from backup location and written successfully to original, or
		- calculated MBR was written successfully to the disk
		we should be able to re-read it. if it will fail - return with error */
	status = ReadMBR(diskno,ppbuf,0); 
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_0(0u,"Can not read MBR");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_ERR , " Recovery failed!!!!!");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_SECTOR_0, XDAT_STATUS_FAIL,0);
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_SECTOR_0, "Partition table recovery failed");
		XERR_RAISE(status, status); 
	} else {
		/* If we got here it means that we read a valid MBR. Otherwise the function 
			would exit above with an error */
		pbuf = (*ppbuf)->data + 0x1be; /* The info starts at buf[1be] */
		memcpy(ptable, pbuf, XTVFS_SIZE_OF_PARTITION_TABLE);
		if (FALSE == isOrigMbrValid) {
			XDEBUG_WARNING_0(0u,"Recoverey succeeded"); 
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_SECTOR_0, E_XDAT_LOG_LEVEL_WARN , " Recoverey succeeded");
			XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_SECTOR_0, XDAT_STATUS_WARN,0);
			XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_SECTOR_0, "Partition Table was recovered");
		}
		FreeBlock(*ppbuf); 
	}

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_4(0u,"EXIT: status=0x%x,first partition start=%lu,first partition size=%lu, signature=0x%x",
	status,
	ptable->ents[0].r_sec,
	ptable->ents[0].p_size,
	ptable->signature
	); 
	if (XTVFS_SUCCEED != status) {
		ptable->signature = 0 ; 
	}
	set_errno(status);
	return status;

}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS SetPtable(int diskno,BLKBUFF* ppbuf, PTABLE* ptable, int isInvisible)
/*!<
  \Description: Adds correct signature to the partition table and writes it
				to sector 0 of the disk.
  \Parameters: 
      \- ppbuf : out: content of the sector 0
      \- ptable : in/out: partition table
    \- isInvisible : in:  1, if the partition should be invisible when mounted under Windows 
  \Returns: XTVFS_SUCCEED on success,  XTVFS_E_ACCESS, if format is not allowed, 
            XTVFS_ERROR, for other error 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat = XTVFS_ERROR;
	XUCHAR      *pbuf;
	XDEBUG_DEFINE_FUNC(SetPtable); 
	XDEBUG_LOW_REPORT_3(0u,"Enter: diskno=%d, ppbuf=%p, ptable=%p", diskno, ppbuf, ptable);

	/* set signature */
	fr_WORD( (byte *)&(ptable->signature), (word)(isInvisible ? INVISIBLE_MBR_SIGNATURE : MBR_SIGNATURE) );


	/* Copy the table to a word alligned buffer   */
	pbuf = ppbuf->data + 0x1be; /* The info starts at buf[1be] */
	/* make sure that the compiler compiles the partition table entry to the correct size */
	XDEBUG_ASSERT(sizeof(PTABLE_ENTRY) == XTVFS_SIZE_OF_ENTRY_IN_PARTITION_TABLE); 
	/* The use of a constant in the memcpy is made in order to ensure that we will not cause a memory corruption */
	memcpy(pbuf, ptable, XTVFS_SIZE_OF_PARTITION_TABLE);

	XERR_CHECK_RAISE(TRUE == GET_DISK_FORMAT_ALLOWED(diskno), stat, XTVFS_E_ACCESS); 

	stat = WriteMBR(diskno,ppbuf);
	XERR_GO(XTVFS_SUCCEED == stat)  ;

	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit:stat=0x%x",stat); 
	set_errno(stat);
	return stat;
}

XTVFSSTATUS checkUpdatePartitionType(PTABLE_ENTRY *pPart_ent, int isInvisible)
/*!<
  \Description: Update correct type to the partition table.
  \Parameters: 
      \- pPart_ent : in: partition table entry
    \- isInvisible : in:  1, if the partition should be invisible when mounted under Windows 
  \Returns: XTVFS_SUCCEED if was made update , else - if no need to update return XTVFS_ERROR.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat = XTVFS_SUCCEED;
	int			partitionType;
	XDEBUG_DEFINE_FUNC(checkUpdatePartitionType); 
	XDEBUG_LOW_REPORT_1(0u,"Enter: update Partition Type, isInvisible = %d", isInvisible);

	partitionType = pPart_ent->p_typ;
	
	/* update type */
	pPart_ent->p_typ = isInvisible ? INVISIBLE_PARTITION_TYPE : 0x04 ; // change type
	if(partitionType != pPart_ent->p_typ){
		XDEBUG_LOW_REPORT_2(0u,"type was 0x%x and change to be 0x%x ", partitionType, pPart_ent->p_typ);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"no need update. type = 0x%x", partitionType);
		stat = XTVFS_ERROR;
	}

	return stat;
}
XTVFSSTATUS checkUpdateBootSectorSignature(byte	*pBootSector, int isInvisible)
/*!<
  \Description: Update correct signature to the boot sector of partition.
  \Parameters: 
      \- ptable : in: partition table
    \- isInvisible : in:  1, if the partition should be invisible when mounted under Windows 
  \Returns: XTVFS_SUCCEED on success,  
            XTVFS_ERROR, if no need update.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat = XTVFS_ERROR;
	int			bootSectorSignature;
	XDEBUG_DEFINE_FUNC(checkUpdateBootSectorSignature); 
	XDEBUG_LOW_REPORT_1(0u,"Enter: update BootSector Signature, isInvisible = %d", isInvisible);
	
	XERR_GO(pBootSector != NULL);
	bootSectorSignature = pBootSector[BOOT_SECTOR_SIGNATURE_OFFSET];

	/* update signature */
	fr_WORD( &(pBootSector[BOOT_SECTOR_SIGNATURE_OFFSET]), (word)(isInvisible ? INVISIBLE_BOOT_SECTOR_SIGNATURE : BOOT_SECTOR_SIGNATURE));//change signature

	if(bootSectorSignature != pBootSector[BOOT_SECTOR_SIGNATURE_OFFSET]){
		XDEBUG_LOW_REPORT_2(0u,"boot sector signature was 0x%x and change to be 0x%x ", bootSectorSignature, pBootSector[BOOT_SECTOR_SIGNATURE_OFFSET]);
		stat = XTVFS_SUCCEED;
	}
	else
	{	
		XDEBUG_LOW_REPORT_1(0u,"no need update. boot sector signature = 0x%x ", bootSectorSignature);
	}

XDEBUG_EXIT_POINT
	return stat;
}


static XHddLow_DRIVE_INFO sDriveInfo[MAX_NUM_DISKS];

/* This array role is for remembering that that this disk was already opened 
   and not call again XHOpen & Init_disk_power_state in case of XtvFsUnInit. In the future this thing will be managed
   by the Reg. layer. Notice that we should allow calling XHOpen & Init_disk_power_state again
   if the disk was detached*/
static int s_opened[MAX_NUM_DISKS] = {0};


XTVFSSTATUS XtvfsUtilOpenDisk(int diskno)
{
	XDEBUG_DEFINE_FUNC(XtvfsUtilOpenDisk) /* automatically added */ 
	XTVFSSTATUS ret = XTVFS_SUCCEED;

    if(s_opened[diskno]){
		return ret;
	}
	sDriveInfo[diskno].StructureSize = sizeof(XHddLow_DRIVE_INFO);
	ret =  XHOpen(diskno);
	if(XTVFS_SUCCEED != ret){
		XDEBUG_ERROR_1(0u,"XTVFS::XtvfsUtilOpenDisk XHOpen failed, ret = %d !!!!!", ret);
	}
	else{
		s_opened[diskno] = 1;
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY		
		/* In Foxtel, we should call Init_disk_power_state for the internal disk only, and not for the flash. */
		if ( 0 == diskno) {
#endif			
			ret = Init_disk_power_state(diskno);
			if(XTVFS_SUCCEED != ret){
				XDEBUG_ERROR_1(0u,"XTVFS::XtvfsUtilOpenDisk Init_disk_power_state failed ret = %d !!!!!", ret);
			}
#ifdef XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY		
		}
#endif
	}
	set_errno(ret);
	return ret;
}

XTVFSSTATUS XtvfsUtilCloseDisk(int diskno)
{
	XTVFSSTATUS status = XTVFS_SUCCEED; 
	XHClose(diskno); /* free XTVFSH resources */
#ifdef MODERN_PLATFORM
	/*Set flag to 0, enabling calling driver's functions(XHOpen & Init_disk_power_state) for this diskno
	  since XtvfsUtilCloseDisk is called when disk is to be out */
	s_opened[diskno] = 0;
	XHddLowClose(pc_getpprt(diskno,FALSE)->msd_dev_id); 
#endif
	return status ; 
}

/*Return the disk info - reg layer simulation*/
XHddLow_DRIVE_INFO *XtvfsGetDiskInfo(int diskno)
{
	return &sDriveInfo[diskno];
}
/*Set the disk info - reg layer simulation*/
void XtvfsSetDiskInfo(XHddLow_DRIVE_INFO *info,int diskno)
{
	sDriveInfo[diskno] = *info;
}

XTVFSSTATUS XtvfsUtilClosePpart(int ppartno,int disk_extracted)
{
    int         res;

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION)) ;     /* Grab exclusive access to the disk */
	if (FALSE == disk_extracted) {
		pc_flush_all_fil(ppartno);
	}
	res = pc_ppartfree(ppartno, FALSE);
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));

	if(res) {
		return XTVFS_SUCCEED;
	}
	return XTVFS_ERROR;
}

XUCHAR GetMediaDescriptor(int diskno)
{
	return sDriveInfo[diskno].MediaDescriptor;
}

XUCHAR GetAllocationUnit(int diskno)
{
	return sDriveInfo[diskno].AllocationUnit;
}
XSECTOR GetDiskTotalLba(int diskno)
{
	return sDriveInfo[diskno].TotalLba ;
}

#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
void SetDiskSectorSize(int diskno,XUSHORT sector_size)
{
	sDriveInfo[diskno].SectorSize = sector_size  ;
}
void SetDiskTotalLba(int diskno,XSECTOR total_sectors)
{
	sDriveInfo[diskno].TotalLba = total_sectors;
}
#endif

void SetDiskSecPTrack(int diskno,XULONG SecPTrack)
{
	sDriveInfo[diskno].SecPTrack = (unsigned char)SecPTrack;
}

XUSHORT GetDiskSectorSize(int diskno)
{
	return sDriveInfo[diskno].SectorSize  ;
}


XUSHORT GetDiskPhyisicalSectorSize(int diskno)
{
	XUSHORT physicalSectorSize = 0;

	XDEBUG_DEFINE_FUNC(GetDiskPhyisicalSectorSize);

	/* 
	   The Reserved[0] is the power of 2 of the sector size 
	   Only 512 HDD and 4k HDD are supported.
	   This function is not expected to be called if its value is 0.
	 */ 
	if(   (sDriveInfo[diskno].Reserved[0] != 0)
	   && (sDriveInfo[diskno].Reserved[0] != 9)
	   && (sDriveInfo[diskno].Reserved[0] != 12)) {
			XDEBUG_WARNING_1(0u,"sDriveInfo[diskno].Reserved[0] is %d and not 0, 9 or 12",
				sDriveInfo[diskno].Reserved[0]); 
			XDEBUG_ASSERT(0);
		}

	if (sDriveInfo[diskno].Reserved[0] > 0) {
		physicalSectorSize = 1;
		physicalSectorSize = physicalSectorSize << sDriveInfo[diskno].Reserved[0];
	}

	return physicalSectorSize;
}

XTVFSSTATUS GetDiskGeometry(int diskno, int* pheadsCount, int* psecPtrack, int* pcylCount, XSECTOR* ptotalLba)
{
	if(diskno >= MAX_NUM_DISKS) {
		set_errno(XTVFS_ERROR);
		return XTVFS_ERROR;
	}
	*pheadsCount = sDriveInfo[diskno].NumHeads;
	*psecPtrack	 = sDriveInfo[diskno].SecPTrack;
	*pcylCount   = sDriveInfo[diskno].NumCylinders;
	*ptotalLba	 = sDriveInfo[diskno].TotalLba;

	if(*pcylCount >= 1024) {
		int scale = 255 / *pheadsCount;
		*pheadsCount  *= scale;
	}

#ifdef DEBUG
	XDBG_Printf("SZ@NDS DiskGeometry: headsCount=%d, secPtrack=%d, cylCount=%d, disk_size= " XSECTOR_FORMAT_STRING "  \n",
				*pheadsCount, *psecPtrack, *pcylCount, *ptotalLba);
#endif
	set_errno(XTVFS_SUCCEED);
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XtvfsMakePartitionInPtable(int diskno,int ppartno, PTABLE* ppart,
		BLKBUFF** pbuf, int isFourKLayout, int perform_wipe, int isInvisible)
/*!<
  \Description: writes to sector 0 default (full disk partition) partition table 
				and returns it to user.Currently write partition 0 only.
				In multi-part - 1.Each partition can be created on any entry in ptable.
				                2.MAX_NUM_PHYS_PARTS indicates to create all partition.
  \Parameters: 
      \- diskno  : in, disk number
      \- ppartno : in, partition number
      \- ppart   : in/out: if ppart!=0, partition table will be written to ppart.  
      \- pbuf    : in/out: if pbuf != 0, *pbuf will be assigned to buffer with 
		  sector 0 content. The buffer should be freed by user.
	  \- isFourKLayout : in, TRUE if the layout is 4k
	  \- perform_wipe  : in, TRUE if we require writing zeros to the disk until the start of the partition
	  \- isInvisible	: in,  1, if the partition should be invisible when mounted under Windows
  \Returns:   \Returns: XTVFS_SUCCEED on success, XTVFS_ERROR, if write to disk failed 
  XTVFS_E_ACCESS, if format is not allowed, XTVFS_E_NO_MEM, no free buffers

\*---------------------------------------------------------------------------*/
{
	BLKBUFF		*buf;
	PTABLE		part;
	XTVFSSTATUS status = XTVFS_ERROR;
	int			headsCount = -1, secPtrack = -1, cylCount = -1; /* to discriminate uninitialised */
	XULONG		offset = 0, buffer_size_in_sec = 0,sectors_to_write = 0,
		        used_size = 0,free_size = 0;
	XSECTOR     disk_size = 0;
	int         s_head = 1;
	dword       s_cyl = 0;
	int         sec = 1;
	int			res;
	byte  		*mem_buff;
	XDEBUG_DEFINE_FUNC(XtvfsMakePartitionInPtable);
	
	/*avoid warning*/
	ARGSUSED_INT(ppartno);
	XDEBUG_LOW_REPORT_6(0u,"ENTER: diskno=%d,ppartno=%d,ppart=%p,pbuf=%p,isFourKLayout=%d,isInvisible=%d",
		diskno, 
		ppartno, 
		ppart,
		pbuf,
		isFourKLayout,
		isInvisible
		); 

	memset(&part, 0, sizeof(part)); 
	GetDiskGeometry(diskno, &headsCount, &secPtrack, &cylCount, &disk_size);
	XDEBUG_LOW_REPORT_5(0u,"headsCount=%d,secPtrack=%d,cylCount=%d,disk_size=,"XSECTOR_FORMAT_STRING" ,performWipe=%d",
				headsCount, 
				secPtrack, 
				cylCount, 
				disk_size,
				perform_wipe
				);
	/* If we are in a 4k layout, we start the partition at the address BOOT_SECTOR_LOCATION_4K (=64), which is aligned to 
		8 sectors (=4k), and we make the partition itself aligned to 8 sectors.

		If we are not in a 4k layout, we make the partition table the same as it was before the
		new layout. 
	*/
	
	if (isFourKLayout) {
		used_size = BOOT_SECTOR_LOCATION_4K ; 
	} else {
		used_size = secPtrack;
	}
	
	/* this code is called from GetPtable, which run only disks < 2TR */	
	assert (disk_size < ULONG_MAX); 
	free_size = ((dword)disk_size - used_size) ;

	PartitionCalculate(used_size, s_cyl, s_head, sec, free_size, secPtrack,
						headsCount, isInvisible, &part.ents[0]);

	pc_scratch_blk(&buf);   
	XDEBUG_ASSERT(NULL != buf); 
	XERR_CHECK_RAISE(NULL != buf, status, XTVFS_E_NO_MEM); 
	/* We wipe all of the disk before the start of the partition, in order to 
		avoid having two boot sectors on the disk when formatting a disk which
		has a boot sector at 63, with the new layout which has a boot sector at 64.
		We do this only if requested. 
	*/
	if (TRUE  == perform_wipe) {
		buffer_size_in_sec = used_size;
		if (buffer_size_in_sec > CLUSTER_SIZE/512){
			buffer_size_in_sec = CLUSTER_SIZE/512;
		}
		mem_buff = pc_get_memory_buff(ppartno, (int)buffer_size_in_sec*512); /* get zeroed buffer */
		assert( mem_buff != NULL);
		XERR_CHECK_RAISE(mem_buff != NULL, status, XTVFS_ERROR);

        res = CheckWriteAlignedFourK(0, used_size, isFourKLayout);
		XERR_GO(TRUE == res); 

		sectors_to_write = buffer_size_in_sec;
		for (offset = 0; (XULONG)offset < used_size; offset += sectors_to_write){
			if ((used_size - offset) < (XULONG)buffer_size_in_sec){
				sectors_to_write = used_size - offset;
			}
			res = devio_write(diskno, offset, mem_buff, sectors_to_write, TRUE); 
			XERR_GO(TRUE == res); 
		}
	}
	memset(buf->data,0,512); 
	status = SetPtable(diskno,buf, &part, isInvisible);
	XERR_GO(XTVFS_SUCCEED == status); 
	
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT	
	XDEBUG_LOW_REPORT_1(0u,"EXIT: status=0x%x",status);
	if(pbuf) {
		*pbuf = buf;
	} else { 
		pc_free_buf(buf, TRUE);
	}
	if(ppart) {
		memcpy(ppart, &part, sizeof(part));
	}
	
	set_errno(status);
	return status;
}



XTVFSSTATUS XtvfsScanPartition(int ppartno, XTV_SCAN_MODE scanMode)
{
	XDEBUG_DEFINE_FUNC(XtvfsScanPartition) /* automatically added */ 
	XTVFSSTATUS res, status = XTVFS_ERROR;
	PHPARTITION	*pphprt;

	pphprt = pc_getpprt(ppartno,TRUE);
	XERR_GO(NULL != pphprt); 
	
	status = XtvfsChkLpart(ppartno,DATA_PARTITION, scanMode == XTVFS_FIX);
	if (status != XTVFS_SUCCEED) {
		XDEBUG_ERROR_2(0u,"Exit: ppartno=%d data partition scan failed stat=0x%x",
							ppartno, status); 
	}
	if (!pphprt->isDataOnlyPartition) {
		res = XtvfsChkLpart(ppartno,STREAM_PARTITION, scanMode == XTVFS_FIX);
		if (res != XTVFS_SUCCEED) {
			XDEBUG_ERROR_2(0u,"Exit: ppartno=%d stream partition scan failed stat=0x%x",
								ppartno, res); 
		}
		status |= res;
	}
	
	po_flush_partition(ppartno);

XDEBUG_EXIT_POINT	
	return status;
}

/*
 CheckWriteAlignedFourK:
	if is_4k_layout check alignment of write offset and count. 

	Usage: called by format functions for checking their write operation.
	
	After format operation all initialized areas are expected to be readable with no bad sector.
	if write is no 4k aligned and there is a bad sector , 
	its 4k block might not be fully recovered --> in fusion the whole 4k block will remain bad !!!
	for more info see CQ1067862.
	parameters:
		in - startSec		   start offset
		in - sizeInSec	   	   size
		in - is4kLayout	   indicate if partition is 4k layout
	return TRUE on succeed, else FALSE.
*/
int CheckWriteAlignedFourK(XSECTOR startSec, dword sizeInSec, int is4kLayout){
	int ret = TRUE;
	XDEBUG_DEFINE_FUNC(CheckWriteAlignedFourK) 
	if (is4kLayout) { 
		assert((MODULO_64BIT(startSec,8)) == 0); /* start write offset is 4k aligned */
		XERR_CHECK_RAISE((startSec % 8) == 0, ret, FALSE);
		assert(sizeInSec % 8 == 0); /* sum write is 4k aligned */
		XERR_CHECK_RAISE((MODULO_64BIT(sizeInSec,8)) == 0, ret, FALSE);
	}
XDEBUG_EXIT_POINT	
	return ret;
}




