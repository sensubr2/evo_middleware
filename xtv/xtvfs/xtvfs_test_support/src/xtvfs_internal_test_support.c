/*****************************************************************************\
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Implementation details: Implementation of functionality defined in device_access_test_support.h
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>


/* project include files */
#include "xtvfs_internal_test_support.h"
#include "xtvfs_xdebug.h"
#include "xtvfstest.h"
#include "xtvdisk.h"
#include "xtvfsutil.h"
#include "freespace.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_internal_test_support.c",XFS) 


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* following variable used to the location of boot sector for cunit testing */
static int s_emu_boot_sector_location[4] = {64,64,64,64};

/* following variable used to disable ATA pass through for cunit testing */
static int s_emu_ATA_pass_through_supported[4] = {1,1,1,1};

/* following variable used to force O_DIRECT for cunit testing */
static int s_force_O_DIRECT[4] = {0,0,0,0};

/* following variable used to force differnt disk size for cunit testing */
static XSECTOR s_Total_LBA[4] = {0,0,0,0};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XTVFSSTATUS XtvfsMountLite(char *PpartPath); 
static XTVFSSTATUS XtvfsUnMountLite(char *PpartPath,int b_DiskExtracted); 


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/



/* This function will set the s_emu_ATA_pass_through_supported[devIndex] flag which will be used to block
	ATA pass through functionality in platform\lnx\src\ctvhdlinuc.c 
	Please note that device index is the one used in xtvhdlinux.c  */
XTVFSSTATUS XITS_block_ATA_support(char* pDevName, int block)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	s_emu_ATA_pass_through_supported[devIndex] = !block;
	return 0;
}

int XITS_is_ATA_support_blocked(char* pDevName)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	return !s_emu_ATA_pass_through_supported[devIndex];
}

XTVFSSTATUS XITS_set_spt_to_63(char* pDevName)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	s_emu_boot_sector_location[devIndex] = 63;
	return 0;
}

XTVFSSTATUS XITS_set_spt_to_64(char* pDevName)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	s_emu_boot_sector_location[devIndex] = 64;
	return 0;
}

int XITS_get_boot_sector_address(char* pDevName)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);

	return s_emu_boot_sector_location[devIndex];
}

XTVFSSTATUS XITS_Set_force_O_DIRECT(char* pDevName, int enable)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	s_force_O_DIRECT[devIndex] = enable;
	return 0;
}

int XITS_Get_force_O_DIRECT(char* pDevName)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	return s_force_O_DIRECT[devIndex];
}

int XITS_Set_Total_LBA_emulation(char* pDevName, XSECTOR totalLba)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	s_Total_LBA[devIndex] = totalLba;
	return 0;
}

int XITS_Reset_Total_LBA_emulation(char* pDevName)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	s_Total_LBA[devIndex] = 0;
	return 0;
}

XSECTOR XITS_Get_emulated_Total_LBA(char* pDevName)
{
	int devIndex = XITS_get_device_index_by_name(pDevName);
	
	return s_Total_LBA[devIndex];
}

/*
	This function returns device index which is equavlent to ppartno, as the similar calculation is done in bind.
	It can be sued in tests for storing device specific information.
	It is also assumed that /dev/sda is binded to "A", /dev/sbd to "B", etc.
*/
int XITS_get_device_index_by_name(char* pDevName)
{
	/* Get index from the index letter in the name e.g. /dev/sda */
		return (pDevName[7] - 'a');
}

int XITS_IsDriveLetterNotInUse(char * drive_letter)
{
	return 	(FindLetterInPpartMap(*drive_letter) == MAX_NUM_PHYS_PARTS)	;
}

XTVFSSTATUS XITS_GetDriveLetterForDeviceName(char * device_name, char * drive_letter)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XSTATUS xstatus = XSTATUS_ERROR;
	MSD_DEVICE_ID msd_dev_id ; 
	int idx;
	PHPARTITION * phpart ; 
	XDEBUG_DEFINE_FUNC(XITS_GetDriveLetterForDeviceName); 
	xstatus = MSD_HIGH_GetIdFromString(device_name,&msd_dev_id); 
	if (XSTATUS_OK == xstatus) {
		for (idx = 0 ; idx < MAX_NUM_PHYS_PARTS ; ++idx) {
			phpart = pc_getpprt(idx, FALSE); 
			if ((NULL != phpart) && (phpart->msd_dev_id == msd_dev_id) ) {
				strcpy(drive_letter, phpart->ppart_letter);  
				status = XTVFS_SUCCEED;
				break ; 
			}
		}
		XDEBUG_ASSERT(idx < MAX_NUM_PHYS_PARTS); 
	}

	return status ; 
}

int XITS_IsDeviceMounted(char * drive_letter) 
{
	int ppartno ;
	XDEBUG_DEFINE_FUNC(XITS_IsDeviceMounted); 

	if (NULL == pc_parseppart(&ppartno,drive_letter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Drive letter not bound"); 
	}

	return IS_OPEN_PPART(ppartno); 
}

XTVFSSTATUS XITS_MountLite(char *PpartPath)
{
	XTVFSSTATUS status ; 
	XtvfsWriteProtectEnable(TRUE); 
	status = XtvfsMountLite(PpartPath); 
	XtvfsWriteProtectEnable(FALSE); 
	return status ; 
}
/* 
    preform minimal mount operation (no scanning and fixing files) 
    it is called by XITS_MountLite under XtvfsWriteProtectEnable,
    mean there is no write to the disk - no recovery.
*/
static XTVFSSTATUS XtvfsMountLite(char *PpartPath) 
{
	XTVFSSTATUS status = XTVFS_ERROR;
	int    ppartno;
	PHPARTITION *phypart;
	XDEBUG_DEFINE_FUNC(XtvfsMountLite); 
	
	XDEBUG_LOW_REPORT_1(0u, "Enter: PpartPath=%s",PpartPath); 

	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	status = pc_init_partition_geometry(ppartno); 
	XERR_GO(XTVFS_SUCCEED == status);
	
	phypart = pc_getpprt(ppartno,FALSE);
	if(!phypart ) {
		XDEBUG_ERROR_1(0u,"physical partition(= %d) is not supported",ppartno);
		return XTVFS_E_DEVICE;
	}
	phypart->ppart_state = MOUNT_PARTITION;
    /* 
       in cunit - XTVFS_Mount is preformed with timeout.
       because pc_ppart_init regards the timeout,
       for case we're running in cunit we need to reset it so it wont fail the mount
    */
	XtvfsTimeOutSet(ppartno,XTVFS_INIT_TIMEOUT);
	status = pc_ppart_init(ppartno);
	/*Set state back to bound in case the mount failed*/
	if(XTVFS_SUCCEED != status){
		UnInitPpart(ppartno);
		phypart->ppart_state = BOUND_PARTITION;
	}
	XERR_GO(XTVFS_SUCCEED == status);

    /* The init of free space was added in order to support DATS_PrintFreelist operation
       (init of known_free_clusters) 
    */

	/* Count (and save) the free clusters on Data and Stream partition */
	pc_ifree(ppartno,DATA_PARTITION);

	/* If free space manager enabled, initialize it */
#ifdef FREE_SPACE
	FreeSpaceInit(ppartno);
	LinkFreeSpace(ppartno);
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
	FreeSpaceCheck(ppartno,1);
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
#else
	/* The known free clusters of the stream partition is calculated by 
       FreeSpaceManager if it exists */
	pc_ifree(ppartno,STREAM_PARTITION);
#endif  /* FREE_SPACE */

	status = XTVFS_SUCCEED ; 
	
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit:status=0x%x",status); 
	return status ; 
}


XTVFSSTATUS XITS_UnMountLite(char *PpartPath,int b_DiskExtracted)
{
	XTVFSSTATUS status ; 
	XtvfsWriteProtectEnable(TRUE); 
	status = XtvfsUnMountLite(PpartPath, b_DiskExtracted); 
	XtvfsWriteProtectEnable(FALSE); 
	return status ; 
}

static XTVFSSTATUS XtvfsUnMountLite(char *PpartPath,int b_DiskExtracted)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	int    ppartno;
	XDEBUG_DEFINE_FUNC(XtvfsUnMountLite); 
	XDEBUG_LOW_REPORT_1(0u, "Enter: PpartPath=%s",PpartPath); 

	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	status = XTVFS_UnMountWithoutLock(ppartno, b_DiskExtracted); 
	XERR_GO (XTVFS_SUCCEED == status) ; 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit:status=0x%x",status); 
	return status ; 
}


