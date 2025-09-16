/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: XTVFS FSInfo handling code

  	Project:		XTV
	Module:			XTVFS
    File:       FSInfo.c
    Author:     Elad Dinur
  ===========================================================================
  VSS file:    $Workfile: FSInfo.c $    $Revision: 1 $
  VSS last change:    $Author: Edinur $    $Date:  $    $Modtime: $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfsapi.h"
#include "xtvtypes.h"
#include "xtvfs.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("FSInfo.c",XFS)

#define XTVFS_PARTITION_LABEL_SET (0x72538383)
#define INDEFINITE	(0xFFFFFFFF)
#define PARTITION_LABEL_SIGNATURE_OFFSET (4)
#define PARTITION_LABEL_OFFSET (8)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int GetFsInfoSector(int fsInfoCopyNumber);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XTVFSSTATUS XtvfsWritePartitionLabel(int ppartno, char * label) 
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	int			write_res = FALSE;
	LPARTITION 	*plpart;	
	XTVFSSTATUS stats_arr[3] = {XTVFS_ERROR, XTVFS_ERROR, XTVFS_ERROR};
	BLKBUFF		*pblk_array[3];
	int 		i = -1;
	BLKBUFF 	*correct_pblk = NULL, *current_pblk = NULL; 
	BLOCKT		correct_blockno = 0;

	XDEBUG_DEFINE_FUNC(XtvfsWritePartitionLabel);
	XDEBUG_LOW_REPORT_2(0u, "Enter: ppartno=%d,label=%s",ppartno,label);
	
	plpart = pc_prtno2prt(ppartno, DATA_PARTITION, FALSE);

	/* get fs info from all three (orig, backup, 4k backup), in order to update also the bloks in XTVFS cache. */	
	stats_arr[0] = pc_read_blk(plpart, XTVFS_FSINFO_SECTOR_ORIGINAL, &pblk_array[0]);
	stats_arr[1] = pc_read_blk(plpart, XTVFS_FSINFO_SECTOR_BACKUP, &pblk_array[1]);
	stats_arr[2] = pc_read_blk(plpart, XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT, &pblk_array[2]);

	XERR_CHECK_RAISE( (stats_arr[0] == XTVFS_SUCCEED) 
						||(stats_arr[1] == XTVFS_SUCCEED) 
						||(stats_arr[2] == XTVFS_SUCCEED), status, XTVFS_E_HARDWARE); 

	/* Chose the first readable by this order: orig, backup, 4k backup */
	if (stats_arr[0] == XTVFS_SUCCEED){
		correct_pblk = pblk_array[0] ; 
	}else if(stats_arr[1] == XTVFS_SUCCEED){
		correct_pblk = pblk_array[1] ;
	}else{ /* stats_arr[3] == XTVFS_SUCCEED  cause of the XERR_CHECK_RAISE above */
		correct_pblk = pblk_array[2] ; 
	}

	/* Write the label in all three copies */
	/* If block is not in the cache, to avoid copy from the correct block in the cache
		to the cache block corresponding bad sector, we use a trick:
		1. change the LBA field in the correct block to the LBA of the bad sector.
		2. write the block
		3. change the LBA field back to the correct number 
	*/	
	status = XTVFS_ERROR;		
	for (i=0; i<3; i++){
		if (stats_arr[i] == XTVFS_SUCCEED){
			/* In this case, we want to modify the block in the cache and then write it*/
			current_pblk = pblk_array[i];
		} else {
			/* In this case, the block is not in the cache. So we temporary use the correct block */
			correct_blockno = correct_pblk->blockno; 
			correct_pblk->blockno = GetFsInfoSector(i);
			current_pblk = correct_pblk;
		}
		SetPartitionLabelInFSInfoSec (current_pblk->data, label);
		if (TRUE == pc_write_blk(current_pblk)) {
			/* We want to return XTVFS_SUCCEED if at least 1 of the 3 copies been written successfully */
			write_res = TRUE;
		}
		if (stats_arr[i] != XTVFS_SUCCEED){
			/* correct_pblk should remain in the cache with its original blockno */
			correct_pblk->blockno = correct_blockno;
		}
	}

	XERR_CHECK_RAISE(write_res, status, XTVFS_E_HARDWARE); 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	for (i=0; i<3; i++){
		if (stats_arr[i] == XTVFS_SUCCEED){
			pc_free_buf(pblk_array[i], 0);
		}
	}
	XDEBUG_LOW_REPORT_1(0u, "Exit: status=0x%x",status);
	return status; 
}

static int GetFsInfoSector(int fsInfoCopyNumber)
{
	switch ( fsInfoCopyNumber ) {
		case 0: 
			return XTVFS_FSINFO_SECTOR_ORIGINAL;
		case 1: 
			return XTVFS_FSINFO_SECTOR_BACKUP;
		case 2:
			return XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT;		
	}
	assert(0);

	return -1;
}

XTVFSSTATUS XtvfsReadPartitionLabel(int ppartno, char * label) 
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	BLOCKT		correct_blockno = 0;
	int 		idx ; 
	byte 		*buffer ;  
	BLKBUFF 	*correct_pblk = NULL; 
	BLKBUFF		*pblk_array[3];
	XTVFSSTATUS stat1= XTVFS_ERROR, stat2= XTVFS_ERROR,stat3= XTVFS_ERROR;
	LPARTITION 	*plpart;
	int			diskno= -1 ;
	struct 		pcblk0 bl0;
	unsigned long boot_sector_backup ; 
	
	XDEBUG_DEFINE_FUNC(XtvfsReadPartitionLabel);
	XDEBUG_LOW_REPORT_2(0u, "Enter: ppartno=%d,label=%p",ppartno,label);
	plpart = pc_prtno2prt(ppartno, DATA_PARTITION, FALSE);
	diskno = PPARTNO_TO_DISKNO(ppartno); 

	if (!IS_OPEN_PPART(ppartno)) {
		status = pc_init_partition_geometry(diskno); 
		XERR_GO(XTVFS_SUCCEED == status);
	}
		
	/* Read partition label from the FSInfo Sector. If bad sector is found in the one of the FSInfo sectors,
		we write them all. We could have wrote them all each read, but we wish to avoid too many writes. 
		
		This is done because we assume that bad sectors can occur in sectors that were not written to for a long time.
		We assume that the probability it will happen in both sectors in the same time is low, so when we identify a basd sector
		we write both of the sectors down.
	*/
	stat1 = pc_read_blk(plpart, XTVFS_FSINFO_SECTOR_ORIGINAL, &pblk_array[0]);
	stat2 = pc_read_blk(plpart, XTVFS_FSINFO_SECTOR_BACKUP, &pblk_array[1]);
	stat3 = pc_read_blk(plpart, XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT,&pblk_array[2]);

	XERR_CHECK_RAISE( (stat1 == XTVFS_SUCCEED) 
						||(stat2 == XTVFS_SUCCEED) 
						||(stat3 == XTVFS_SUCCEED), status, XTVFS_E_HARDWARE); 

	/* get fs info from one of three. Chose the first readable by this order: orig, backup, 4k backup */
	if (stat1 == XTVFS_SUCCEED){
		correct_pblk = pblk_array[0] ; 
	}else if(stat2 == XTVFS_SUCCEED){
		correct_pblk = pblk_array[1] ;
	}else{ /* stat3 == XTVFS_SUCCEED  cause of the XERR_CHECK_RAISE above */
		correct_pblk = pblk_array[2] ; 
	}

#ifdef FUSION
	if ( TRUE == pc_getpprt(ppartno,FALSE)->isFourKLayout ){
		/* in FUSION, if we are 4k layout write might fail:
		    assuming there a bad sector in FSINFO - the whole 4k block is bad.
		    recover with write of one sector would fail (cause bda do read of 4k before write)
		    therefore , if write failed we need to overwrite of the whole 4k block.
		    for more info , see CQ 1067862. 
	       */
	    XDEBUG_ERROR_0(0u, "missing support for 4k block recovery");
		assert(0 == 1);
		XERR_RAISE(status,XTVFS_ERROR);
	}
#endif 	

	/* if one of three is bad - write them all */
	if ((stat1 != XTVFS_SUCCEED) || (stat2 != XTVFS_SUCCEED) ||(stat3 != XTVFS_SUCCEED)){

		correct_blockno = correct_pblk->blockno; /* save blockno of correct_pblk */

		correct_pblk->blockno = XTVFS_FSINFO_SECTOR_ORIGINAL ; 
		if (0 == pc_write_blk(correct_pblk)) {
			XERR_RAISE(status, XTVFS_E_HARDWARE); 
		}	
		correct_pblk->blockno = XTVFS_FSINFO_SECTOR_BACKUP ; 
		if (0 == pc_write_blk(correct_pblk)) {
			XERR_RAISE(status, XTVFS_E_HARDWARE); 
		}
		correct_pblk->blockno = XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT ; 
		if (0 == pc_write_blk(correct_pblk)) {
			XERR_RAISE(status, XTVFS_E_HARDWARE); 
		}
	}
	buffer = correct_pblk->data;

	if( to_DWORD(&buffer[PARTITION_LABEL_SIGNATURE_OFFSET]) == XTVFS_PARTITION_LABEL_SET) {
		for (idx=0; idx < XTVFS_MAX_DISK_LABEL_NAME ; ++idx) {
			label[idx] = (char) buffer[PARTITION_LABEL_OFFSET+idx]; 
		}
		label[XTVFS_MAX_DISK_LABEL_NAME] = 0U ; 
	} else {
		/* The label was never set, but if the partition is XTVFS formatted, we'll return OK + empty label */
		label[0] = 0U;
		status = pc_gblk0((word) ppartno, 0UL, &bl0);	
		if (XTVFS_E_HARDWARE == status) {
			/* We have bad sector in BOOT sector. Try read the BOOT sector backup */
			boot_sector_backup = (FALSE == pc_getpprt(ppartno,FALSE)->isFourKLayout)? BOOT_SECTOR_BACKUP : BOOT_SECTOR_4K_LAYOUT_BACKUP ; 
			status = pc_gblk0((word) ppartno, boot_sector_backup, &bl0 );
		}
		XERR_CHECK_RAISE(XTVFS_SUCCEED == status, status, XTVFS_ERROR);
	}

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT

	if (correct_blockno){ /* if was set, restore original blockno of correct_pblk*/
		correct_pblk->blockno = correct_blockno;
	}
	if (XTVFS_SUCCEED == stat1) {
		pc_free_buf(pblk_array[0], 0);
	}
	if (XTVFS_SUCCEED == stat2) {
		pc_free_buf(pblk_array[1], 0);
	}
	if (XTVFS_SUCCEED == stat3) {
		pc_free_buf(pblk_array[2], 0);
	}
	XDEBUG_LOW_REPORT_2(0u, "Exit: status=0x%x, label=%s",status,label);
	return status; 
}

/* Set values to INDEFINITE in order to cause XTVFS to calculate them during init time 
(to prevent the writes to this sector during run time). 
FSInfo is the second sector (sector number 1)*/
void CalculateDefaultValuesFSInfoSec(byte *b)
{
	/* fill the given block with default data according to the FAT32 specification, and write it to the designated sectors in the disk*/
	pc_memfill(&b[0], 512, '\0');
	fr_DWORD( &(b[0]), (dword) 0x41615252ul);
	fr_DWORD( &(b[0x01e4]), (dword) FSINFOSIG);                  /* magic number */
	fr_DWORD( &(b[0x01e8]), (dword)INDEFINITE);                  /* next free cluster hint */
	fr_DWORD( &(b[0x01ec]), (dword)INDEFINITE);					/* Most recently allocated cluster */
	fr_DWORD( &(b[0x01f0]), (dword)INDEFINITE);	/* Most recently allocated cluster for stream */
	fr_WORD( &(b[0x01fe]), (word)0xaa55);
}

void SetPartitionLabelInFSInfoSec (byte *b, char* label)
{
	/* Set the XTVFS label signature which indicate that the label was written by XTVFS */
	fr_DWORD(&b[PARTITION_LABEL_SIGNATURE_OFFSET], XTVFS_PARTITION_LABEL_SET); 

	/* Set the label */
	strncpy((char*)(&b[PARTITION_LABEL_OFFSET]), label, XTVFS_MAX_DISK_LABEL_NAME);
}

XTVFSSTATUS WriteDefaultValuesFSInfoSec(int ppartno, byte *b)
{ 
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(WriteDefaultValuesFSInfoSec); 

	/* write to all three - original, backup and 4k backup */
	if (0 == devio_write(ppartno, (dword) XTVFS_FSINFO_SECTOR_ORIGINAL, &(b[0]), 1, FALSE) ) {
		XERR_RAISE(status , XTVFS_ERROR);	
	}	
	if (0 == devio_write(ppartno, (dword) XTVFS_FSINFO_SECTOR_BACKUP, &(b[0]), 1, FALSE) ) {
		XERR_RAISE(status , XTVFS_ERROR);	
	}	
	if (0 == devio_write(ppartno, (dword) XTVFS_FSINFO_SECTOR_FOUR_K_LAYOUT, &(b[0]), 1, FALSE) ) {
		XERR_RAISE(status , XTVFS_ERROR);	
	}	

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	return status ; 
}

/* Set the default values in FsInfo sector + the label.
    Assumption: The buffer size is sector & up
*/
void SetValuesInFSInfoSec(byte *FsInfoBuf, char* label)
{
	CalculateDefaultValuesFSInfoSec(FsInfoBuf); 	
	SetPartitionLabelInFSInfoSec(FsInfoBuf,label);
}

