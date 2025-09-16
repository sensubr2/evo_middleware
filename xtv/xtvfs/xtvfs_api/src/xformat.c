/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

   	Project:	XTV
	Module:		XTVFS
    File:       XFormat.c
 
  Description:  XTVFS disk format  

  ===========================================================================
  VSS file:    $Workfile: xformat.c $    $Revision: 74 $
  VSS last change:    $Author: Szak $    $Date: 8/05/04 11:01 $    $Modtime: 7/29/04 14:01 $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <limits.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "xtvfs.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "xtvfsutil.h"
#ifdef FREE_SPACE
#include "freespace.h"
#endif /* FREE_SPACE */
#include "inout.h"
#include "xtvfs_xdebug.h"
#include "xtvfs_ATA_Wrapper_low.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xformat.c", XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static unsigned long FTIME_;
static XtvfsInternalDiskFormatNotificationCb s_internal_disk_format_notification_cb = NULL ; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
XTVFSSTATUS XTVFS_RequestInternalDiskFormatNotification(XtvfsInternalDiskFormatNotificationCb cb)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_RequestInternalDiskFormatNotification); 
	XDEBUG_APIENTER_1(0u,"cb=%p",cb); 
	/* A call back may be registered only once. Calling this function twice leads to error */
	XERR_CHECK_RAISE(NULL == s_internal_disk_format_notification_cb,status, XTVFS_ERROR); 
	
	s_internal_disk_format_notification_cb = cb; 
	
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status ; 
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Format(char *PpartPath)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	int handle ; 
	int bag_created = FALSE; 
	int formatExWasCalled = FALSE ; 
	
	XDEBUG_DEFINE_FUNC(XTVFS_Format);
	XDEBUG_APIENTER_1(0u,"PpartPath=%s",PpartPath); 

	/*Init XTVFS if needed */
	if ( !XtvFsInitialised() ) {
		if (IsPpartPathInternalDisk(PpartPath) == TRUE ) {
			status = XTVFS_InitOnly();
			XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_E_INIT); 
			status = BindAndMountInternalDisk(FALSE); 
			XERR_GO(XTVFS_SUCCEED == status);
		} else {
			XERR_RAISE(status,XTVFS_E_INIT); 
		}
	} else {
		if (IsPpartPathInternalDisk(PpartPath) == TRUE ) {
			if(MAX_NUM_PHYS_PARTS == FindLetterInPpartMap(*PpartPath)){
				status = BindAndMountInternalDisk(FALSE); 
				XERR_GO(XTVFS_SUCCEED == status);
			}
		}
	}

	status = XTVFS_CreatePpartInfoBag(PpartPath,&handle); 
	XERR_GO_P(XTVFS_SUCCEED,status); 
	bag_created = TRUE ; 

	/* The callback on the notification of formatting, should be called by formatEx. 
	     However, As we need to call the callback also if XTVFS_Format has failed, we also need to call the callback even if FormatEx was not called
	      due to error in the above code.  We use a variable to indicate if FormatEx was called, or XTVFS_Format should call the callback */
	formatExWasCalled = TRUE ; 
	status = XTVFS_FormatEx(PpartPath,handle);
	XERR_GO_P(XTVFS_SUCCEED,status); 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (TRUE == bag_created) {
		XTVFS_DestroyPpartInfoBag(handle); 
	}
	if ((FALSE == formatExWasCalled) && (NULL != s_internal_disk_format_notification_cb) && (TRUE == IsPpartPathInternalDisk(PpartPath))) {
		s_internal_disk_format_notification_cb(status); 
	}
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status ; 
}

XTVFSSTATUS XTVFS_FormatEx(char *PpartPath, int handle)
{
	XTVFSSTATUS			status = XTVFS_ERROR;
	int				    diskno= -1 ;
	int					ppartno= -1;
	int					is_fourK; 
	XBOOL				semTaken = XFALSE ; 
	XBOOL				timeOutSet = XFALSE ; 
	XBOOL				format_started = XFALSE; 
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
	SECTOR_SIZE_INFO 	sector_info;
	XUSHORT				physicalSectorSize;
	XSECTOR 			disk_size;
#endif
	XDEBUG_DEFINE_FUNC(XTVFS_FormatEx);
	XDEBUG_APIENTER_2(0u, "PpartPath=%s, handle=%d", PpartPath, handle); 

	XERR_CHECK_RAISE(XtvFsInitialised(), status, XTVFS_E_INIT); 

	/* The following method call gets the ppartno for the given PpartPath.
	   I the PpartPath is not bound, then the call will fail.*/
	XERR_CHECK_RAISE(NULL != pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT), status, XTVFS_E_ARGUMENT); 
	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle), status, XTVFS_E_ARGUMENT); 

	format_started = XTRUE ; 

	In(ppartno)
	semTaken = XTRUE; 

	/* If disk is mounted, unmount it*/
	if (IS_OPEN_PPART(ppartno)) {
		status = XTVFS_UnMountWithoutLock(ppartno, TRUE) ; /* Unmount the disk as if the disk was actually extracted*/
		XERR_GO(XTVFS_SUCCEED == status); 
	}	

	SetWaitErrorTimeout(ppartno,XFS_IO_TIMEOUT >= XFS_IO_TIMEOUT_ONLY_IN_RECOVERY);
	timeOutSet = XTRUE ; 

	XtvfsSetState(ppartno,XTVFS_STATE_FORMAT_IN_PROCESS);

	diskno = PPARTNO_TO_DISKNO(ppartno); 
		/* 
			Check here how to handle 4k drive. If 4k drive is supported then
			format the drive for 4k layout. Formatting 4k layout means 4k
			bytes alignment of partition start and files start as well as 
			making any backup to be on a different 4k physical sector. 
			If Parameter bag is set to format 4k , just do it. 
			Otherwise check the disk geometry 
		*/
		is_fourK = XtvfsGetIsFourKPartitionLayout(handle); 
#ifdef XTVSER_FEATURE_SUPPORT_4K_DRIVE
		/* if parameter bag is not set to 4k and 4k drive is supported,
			check the sector size reported by the disk */
		if (!is_fourK) {
			status = ATA_GetDiskSectorInfo(pc_getpprt(ppartno,FALSE)->msd_dev_id, &sector_info);
			if (status == XSTATUS_OK) {
				/* verify that the disk drive is configured as expected in XTV. 
					Meaning, logical (interface) sector size is 512 bytes. And "Sector Alignment" 
					(see ATA specification) is default (0) */
				XDEBUG_ASSERT(0 == sector_info.sectorAligment);
				XDEBUG_ASSERT(512 == sector_info.bytesPerLogicalSector);
				if (4096 == sector_info.bytesPerPhysicalSector) {
					is_fourK = TRUE;
				}
			}
			/* 
			   In HDI platforms ATA passthrough may not be supported so 
			   the physical sector size is given in XHddLowOpen.
			   In such cases XHDDLOWATA_STUB is defined and XHddLowExecATACommand
			   is a stub that returns an error.
			 */
			else {
				physicalSectorSize = GetDiskPhyisicalSectorSize(diskno);
				if (physicalSectorSize == 4096) {
					is_fourK = TRUE;
				}
				
				XDEBUG_WARNING_1(0u, "ATA passthrough failed, "
					"GetDiskPhyisicalSectorSize returned size %d", physicalSectorSize); 
			}

			/*large disks > 2TB will always be 4K */
			if (!is_fourK)
			{
				disk_size = GetDiskTotalLba(diskno);
				if (disk_size > ULONG_MAX)
				{
					XDEBUG_WARNING_0(0u,"Huge disk. 4k layout");
					is_fourK = TRUE;
				}
			}

			if (is_fourK == TRUE) {
				 /* Set also pbag for XtvfsFormatPartition below */
				status =  XTVFS_SetPpartInfoFourKPartitionLayout(handle);
				XERR_GO(XTVFS_SUCCEED == status);
			}
		}
#endif
		if (is_fourK) {
			XDEBUG_WARNING_0(0u,"Formatting 4k layout");
		}
	if(!VOLUME_IS_PARTITION(diskno)){
		status = XtvfsMakePartitionInPtable(diskno,ppartno, 0, 0, is_fourK,TRUE,
				 	 	 	 	 	 	 	 XTVFS_GetPpartInfoInvisible(handle));
		XERR_GO(XTVFS_SUCCEED == status);
		XDEBUG_WARNING_0(0u,"Formatting disk based");
	}
	else {
		XDEBUG_WARNING_0(0u,"Formatting partition based");
	}
	
	status = pc_init_partition_geometry(diskno); 
	XERR_GO(XTVFS_SUCCEED == status);
	status = XtvfsFormatPartition(diskno, ppartno, handle);
	XERR_GO(XTVFS_SUCCEED == status);


	status = XTVFS_Mount(PpartPath); 
	XERR_GO(XTVFS_SUCCEED == status); 
	XtvfsSetState(ppartno,XTVFS_STATE_WORKING);

	status = XTVFS_SUCCEED ; 

XDEBUG_EXIT_POINT

	if (XTRUE == timeOutSet) {
		SetWaitErrorTimeout(ppartno,XFS_IO_TIMEOUT >= XFS_IO_TIMEOUT_ALWAYS);
	}

	if ((XTVFS_SUCCEED != status) && (XTRUE == format_started)) {
			XtvfsSetState(ppartno,XTVFS_STATE_FORMAT_FAILED);
	}
	
	if (XTRUE == semTaken) {
		Out(ppartno,"XTVFS_Format",  FTIME_);
	}
	/* notify the listeners about Format termination*/
	if (( NULL != s_internal_disk_format_notification_cb) && (TRUE == IsPpartPathInternalDisk(PpartPath))) {
		s_internal_disk_format_notification_cb(status); 
	}
	XDEBUG_APIEXIT_1(0u, "status=0x%x", status); 
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPartitionVisibility( char *pPartPath, XBOOL visible)
{

	XTVFSSTATUS 		status = XTVFS_ERROR, status_read_boot = XTVFS_ERROR;
	int 				diskno= -1 ;
	int 				ppartno= -1;
	BLKBUFF 			*pbuf;
	XBOOL				semTaken = XFALSE;
	XBOOL				unMounted = XFALSE;  
	byte				*BootSector = NULL;
	BLKBUFF 			*BootSectorBuffer = NULL;
	PTABLE				ptable;

	XDEBUG_DEFINE_FUNC(XTVFS_SetPartitionVisibility);
	XDEBUG_APIENTER_1(0u, "PpartPath=%s", pPartPath); 


	/* The following method call gets the ppartno for the given PpartPath.
	   If the PpartPath is not bound, then the call will fail.*/
	XERR_CHECK_RAISE(NULL != pc_parseppart( &ppartno, pPartPath, ILLEGAL_CONTEXT), status, XTVFS_E_ARGUMENT); 

	/* If disk is unmounted, mount it*/
	if (!IS_OPEN_PPART(ppartno)) {
		status = XTVFS_Mount(pPartPath) ; /* Unmount the disk as if the disk was actually extracted*/
		XERR_GO(XTVFS_SUCCEED == status); 
		unMounted = XTRUE;
	}

	In(ppartno)
	semTaken = XTRUE; 
	status = GetPtable(0, &pbuf, &ptable, 0, !visible);
	XERR_GO(status == XTVFS_SUCCEED);
	status = checkUpdatePartitionType(&ptable.ents[0], !visible); // change type
	if(status == XTVFS_SUCCEED){
		diskno = PPARTNO_TO_DISKNO(ppartno);	
		status = SetPtable(diskno,pbuf, &ptable, !visible); // update MBR
		XERR_GO(status == XTVFS_SUCCEED);
	}
	status_read_boot = pc_read_boot_sector(ppartno, &BootSectorBuffer);
	XERR_GO(status_read_boot == XTVFS_SUCCEED);
	BootSector = BootSectorBuffer->data;
	XERR_GO( NULL != BootSector);
	status = checkUpdateBootSectorSignature(BootSector, !visible);
	if(status == XTVFS_SUCCEED){
		status = WriteBootSector(ppartno, BootSector, pc_getpprt(ppartno,FALSE)->isFourKLayout) ;
		XERR_GO(status == XTVFS_SUCCEED);
	}
	status = XTVFS_SUCCEED;
	/* Flush the linux cache in order to have everything in the disk, including the new values for visibility. */
	po_flush_partition(ppartno);	
	XDEBUG_LOW_REPORT_0(0u, "After flushing the Linux Cache");

XDEBUG_EXIT_POINT

	if (XTRUE == semTaken) {
		Out(ppartno,"XTVFS_SetPartitionVisibility",  FTIME_);
	}
	if (XTRUE == unMounted) {
		XTVFS_UnMount( pPartPath, 0);
	}
	if( status_read_boot == XTVFS_SUCCEED ){	
		pc_free_buf(BootSectorBuffer, TRUE);
	}
	XDEBUG_APIEXIT_1(0u, "status=0x%x", status); 
	return status;
	
}

XTVFSSTATUS XtvfsFormatPartition(int diskno, int ppartno, int handle)
{
	return XtvfsFormatPartitionPartial(diskno, ppartno, ALL_ONE, handle, NULL);
}

XTVFSSTATUS XtvfsFormatPartitionPartial(int diskno, int ppartno, int formatMask, int handle, struct pcblk0 *pbl0)
{
	XSECTOR      partition_size;
	XSECTOR      disk_size;
	int          nibs_per_entry;
	int          n_cyls;
	int          n_heads;
	int          sec_ptrack;
	BLKBUFF      *buf;
	int          ret_val;
	byte         secpalloc = 0;
	dword        secpfat;
	PTABLE       ptable;
	XSECTOR      partitionStart;
	dword		 tmp_partition_size;
	XTVFSSTATUS  stat = XTVFS_ERROR;
	int			 bufAllocated = FALSE ; 
	int			 b_full_format = (formatMask == ALL_ONE);
	int          rel_ppartno = 0;/*Indicates the entry of the data in the partition table.Currently is 0, but in multi part version it could be different*/
	XTVFS_PARTITION_FORMAT_TYPE partition_type ; 	
	int 		 isInvisible;
	XDEBUG_DEFINE_FUNC(XtvfsFormatPartitionPartial); 

	XDEBUG_LOW_REPORT_5(0u,"started, diskno=%d, ppartno=%d, formatMask=0x%x, handle=%d, pbl0=%p",diskno,ppartno,formatMask,handle,pbl0);  

	/* If format is not allowed, exit with error (only when full format is required) */
	if(b_full_format && !GET_DISK_FORMAT_ALLOWED(diskno)) {
		XERR_RAISE(stat, XTVFS_E_ACCESS); 
	}

	/* Get disk geometry information (number of heads, number of sectors per track, number of
	   cylinders and disk size (in sectors) */
	GetDiskGeometry(diskno, &n_heads, &sec_ptrack, &n_cyls, &disk_size);

	/*partition-based disk*/
	if(VOLUME_IS_PARTITION(diskno)){  /* take info from disk driver */
		partition_size = disk_size;
		partitionStart = 0;
		secpalloc = 64;

	}
	else
	{ /*disk-based disk cannot be > 2TB */
		/* Start by assuming failure */
		ret_val = FALSE;            
		/* Get disk's Partitions table. 
		   If succeeded, buf is a pointer to allocated scratch memory block. 
		   If not succeeded, the scratch memory block is freed by the function. */
		isInvisible = (INVALID_PPART_INFO_BAG_HANDLE != handle) ? XTVFS_GetPpartInfoInvisible(handle) : 0;
		stat = GetPtable(diskno, &buf, &ptable, 1, isInvisible) ;
		XERR_GO(XTVFS_SUCCEED == stat);
		bufAllocated = TRUE ; 

		/* Check routine argument : partition number(ppartno) - Is partition exist (if yes, the partition's
		   file system type (FAT16, FAT32 ..) must be != 0 ).
		   If there is a problem, exit with error (but don't forget to free the scratch block) */
		stat = XTVFS_E_PARTITION; 
		XERR_GO(ptable.ents[rel_ppartno].p_typ); 
		/* Get from Partition table : Partition size (in sectors) , Partition Start LBA */

		/*this is disk based so size & start will always be < 32bits*/
		partition_size = (dword)to_DWORD((byte *)&(ptable.ents[rel_ppartno].p_size));
		partitionStart = (dword)to_DWORD((byte *)&(ptable.ents[rel_ppartno].r_sec));
		/* Need to know Cluster size and Sector size. This sizes are depending on the media type.
		   Check if media is HD */
		if(GetMediaDescriptor(ppartno)==0xf8){		
			/* Yes, media is HD. */
			/* Set Cluster size to 64 sectors (32Kbytes) */
			secpalloc = 64;
		} else {  
			/* No, media is not HD. */
			XERR_RAISE(stat, XTVFS_ERROR); 
		}
	} /*end disk-base disk*/

	/* Calculate FAT size (in sectors) */
	secpfat = x_fat_size(  (word)32 /* reserved */, (word)secpalloc, (word)2 /*numfats*/, 
		                   partition_size, &nibs_per_entry);
	/* Is FAT32 format ? */
	if (nibs_per_entry == 8) {
		/* yes, FAT32 Format */
		/* Supply parameter block FMTPARMS for formatting */
		FMTPARMS fmt;
        
		strcpy(&fmt.oemname[0], OEM_NAME);
		fmt.secpalloc =      (unsigned char)  secpalloc;    /* Cluster size (in sectors) */
		fmt.secreserved =    (unsigned short) 32;           /* Number of reserved sectors */
		fmt.numfats     =    (unsigned char)  2;            /* Number of FATs */
		fmt.fmttype     =    FMT_FAT32;                     /* FAT32 */
		fmt.secpfat     =    (dword)         secpfat;       /* FAT size (in sectors) */
		fmt.numroot     =    (unsigned short) 0;            /* Number of root sectors */
		fmt.mediadesc   =    (unsigned char)  0xF8;         /* Media type */
		fmt.secptrk     =    (unsigned short) sec_ptrack;   /* Track size (in sectors) */

		fmt.numhead     =    (unsigned short) n_heads;

		
		fmt.numcyl = (unsigned short)Divide64BitBy32(partition_size, ((dword)n_heads * sec_ptrack));

		fmt.physical_drive_no =  (unsigned char) ppartno ;  /* Physical partition number */
		fmt.binary_volume_label = BIN_VOL_LABEL;            /* Binary volume label */
		strcpy(fmt.text_volume_label, STR_VOL_LABEL);       /* Text volume label */
		/*partitionStart:  for disk based will be always < 2TR 
		                         for partition based = 0                  */
		fmt.numhide = (dword)partitionStart;                       
		fmt.FormatMode = formatMask;                       /* Partition start sector */
		/* If the ppart info bag handle is valid, it means that we are in a regular format scenario.
			Otherwise, we are in a recovery scenario - We are trying to recalculate the relevant boot sector parameters. 
		*/
		if (INVALID_PPART_INFO_BAG_HANDLE != handle) {
			fmt.update_modification_time = XtvfsGetUpdateModificationTime(handle);
			partition_type = XtvfsGetPartitionType(handle);
			fmt.isDataOnlyPartition = (XTVFS_PARTITION_TYPE_DATA_ONLY == partition_type) ? TRUE : FALSE; 
			fmt.const_additional_data_partition_size = XtvfsGetAdditionalConstDataSize(handle); 
			fmt.isFourKLayout = XtvfsGetIsFourKPartitionLayout(handle); 
			strncpy(fmt.partition_label, XtvfsGetPpartInfoPartitionLabel(handle), XTVFS_MAX_DISK_LABEL_NAME);
			fmt.partition_label[XTVFS_MAX_DISK_LABEL_NAME]='\0';
			fmt.isInvisible = XTVFS_GetPpartInfoInvisible(handle); 
		} else {
			fmt.update_modification_time = pc_getpprt(ppartno, FALSE)->update_modification_time ; 
			fmt.isDataOnlyPartition = pc_getpprt(ppartno, FALSE)->isDataOnlyPartition ; 
			fmt.const_additional_data_partition_size = pc_getpprt(ppartno, FALSE)->AdditionalConstData;
			fmt.isFourKLayout = pc_getpprt(ppartno, FALSE)->isFourKLayout ; 
			memset(&fmt.partition_label,0,sizeof(fmt.partition_label));
			fmt.isInvisible = (ptable.ents[rel_ppartno].p_typ == INVISIBLE_PARTITION_TYPE) ? 1 : 0;
		}

		/* 
			In the code below we separate two situation - 
			1. Where the partition is not data only and not 4k and smaller than 2TB - this means old layout.
			2. Where the partition is data only or 4k layout .
			

			In case 1, we round down the size of the partition (as it will be written in the boot sector),
			 from which we calculate maxfindex as it was in older layout. 
			
			In case 2, we do not round down in order to eliminate any meaning for the number of heads and 
			sectors per track of a disk.

		*/
		if ((FALSE == fmt.isDataOnlyPartition) && (FALSE == fmt.isFourKLayout) && (fmt.ltotsecs <= ULONG_MAX) ){

			/*use the 32 bit variable to avoid division of 64bit in kernel*/
			tmp_partition_size = (dword)partition_size;
			fmt.ltotsecs = (tmp_partition_size/((dword)n_heads * sec_ptrack)) *  ((dword)n_heads * sec_ptrack);

		} else {
			fmt.ltotsecs = partition_size; 
		}
		/* Format the partition (and make its file system) */
		ret_val = pc_mkfs(ppartno, &fmt , pbl0);

		if(ret_val) {
			/* Partition format succeeded */
#ifdef FREE_SPACE
			if( (b_full_format || (formatMask & XFS_PARTIAL_FORMAT_VFAT)) && (FALSE == fmt.isDataOnlyPartition ) ){
				/* If Free Space Manager is enabled, this is the time to init
				the free space in the formatted partition (only when full format was required or VFAT format) */
				FreeSpaceInit(ppartno);
			}
#endif
		}
		else {
			/* Partition format failed */
			XERR_RAISE(stat, XTVFS_ERROR); 
		}
	}else {
		/* No FAT32 format */
		/* A code to deal with FAT12 & FAT16 was deleted from here. To see it refer to 
		   Revision 64 of the file */
		/* Exit with error */
		XERR_RAISE(stat, XTVFS_ERROR); 
	}

	stat = XTVFS_SUCCEED ; 

XDEBUG_EXIT_POINT

	if (TRUE == bufAllocated) {
		/* Free the scratch memory block (that was allocated by GetPtable function) */
		buf->blockno = (BLOCKT) -1;
		pc_free_buf(buf, TRUE);
	}

	set_errno(stat);
	return(stat);
} 
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
dword x_fat_size(word nreserved, word cluster_size, word n_fat_copies, XSECTOR volume_size,
					   int *nibs_per_entry) 
/*!<
  \Description: Calculate FAT table size (in sectors)
  \Parameters:  
		\- nreserved      : in,  Reserved sectors
		\- cluster_size   : in,  Cluster size (in sectors)
		\- n_fat_copies   : in,  Number of copies of the FAT
		\- volume_size    : in,  Volume size (in sectors)
		\- nibs_per_entry : out, Nibs per fat entry (8 for FAT32, 8*4=32bits)
		                         If not FAT32 => 0.
  \Returns: FAT32 size (in sectors) .
\*---------------------------------------------------------------------------*/
{
	dword  fat_size=0;
	dword  tmp;
    
    /* Check if volume size is suitable for FAT32 (volume size >= 1048576 sectors) */
	if (volume_size > 1024) {

		/* FAT32 Format */
		/* The following computation is how Microsoft compute the FAT size. This is not an 
		   accurate computation, but it always gives a result that equal or bigger than the
		   needed size. The advantage in this formula is its simplicity. */
		tmp = (256 * (dword)cluster_size + (dword)n_fat_copies) / 2;
		fat_size = (dword)Divide64BitBy32((volume_size - nreserved + tmp - 1) , tmp);
		*nibs_per_entry = 8;
		return (fat_size);
	} else {
		/* A code to deal with FAT12 & FAT16 was deleted from here. To see it refer to 
		   Revision 64 of the file */
		/* Not FAT32 format. Return error */
		*nibs_per_entry = 0;
		return(fat_size);
	}
}
/*---------------------------------------------------------------------------*/

int IsPpartPathInternalDisk(char * PpartPath) 
{
	
	if (strlen(PpartPath) < 1) {
		return FALSE ; 
	}
	if ( ('A' ==  PpartPath[0]) || ('a' == PpartPath[0]) ) {
		return TRUE ;
	} else {
		return FALSE ; 
	}

}
