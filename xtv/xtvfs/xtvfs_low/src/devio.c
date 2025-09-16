/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: devio.c $    $Revision: 38 $
  VSS last change:    $Author: Obeneliy $    $Date: 7/03/04 12:41 $    $Modtime: 7/03/04 12:41 $
  
\*****************************************************************************/


/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* devio functions
*
*
*/
#ifndef __KERNEL__
#include <assert.h>
#include <limits.h>
#include <string.h>
#else
static const unsigned long ULONG_MAX = (unsigned long)(-1L);
#include <linux/string.h>
#endif/* __KERNEL__*/


#include "xporting.h"
#include "xtvdisk.h"
#include "root_dir_cpy.h"
#include "xtvfs.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("devio.c",XFS)

/* This is a callback function for disk access*/
static DevioDiskAccessCB s_DiskAccessCallback = NULL ; 

extern const char *xtvfs_low_ver_version_str;

/* static variables for low level call backs */
static int			 s_bTicksInitialised[MAX_NUM_DISKS];
static unsigned long s_SleepTicks[MAX_NUM_DISKS] ; /* ticks to sleep between read retries */	
static unsigned long s_MaxErrorTicks[MAX_NUM_DISKS] ;

#ifndef SLEEP_MSEC
#define SLEEP_MSEC 500             /* mSec */ /* Sleep time between read retries from the same copy (polling mechanism) */
#endif

#ifndef MAX_READ_TIME
#define MAX_READ_TIME 30           /* Sec */  /* Maximum time of read retries from the same copy (duration of polling mechanism)
                                       which equal to the disk's maximum read recovery process time */
#endif


static dword s_LastErrorTime[MAX_NUM_DISKS] ;
static int	s_WaitErrorTimeout[MAX_NUM_DISKS];		/* If we should wait MAX_READ_TIME after error */

typedef enum lba_dir_type_t
{
	LBA_DIR_TYPE_UNKNOWN = 0,
	LBA_DIR_TYPE_NOT_DIR, 
	LBA_DIR_TYPE_ROOT,
	LBA_DIR_TYPE_REGULAR
} LBA_DIR_TYPE;


static XSTATUS DirWriteFix4kBlk(int ppartno, XSECTOR blockno, unsigned char * buf, 
									XUSHORT nToWrite, LBA_DIR_TYPE *lbaDirType);
#ifdef FUSION
static XSTATUS RegularDirWriteFix4kBlk(int ppartno, XSECTOR sector, unsigned char * buf,
                                             XUSHORT nToWrite, LBA_DIR_TYPE *lbaDirType);
#endif /* ifdef FUSION */     

void init_disk_devio_data(int diskno)
/*!<
  \Description: Init the devio data structures of given disks/s.
  \Parameters: 
      \- diskno : in, disk number
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(init_disk_devio_data) /* automatically added */ 
   /* if (MAX_NUM_DISKS == diskno) init all disks' data because it's XTVFS initialization */
   if(MAX_NUM_DISKS == diskno){
	   memset(s_LastErrorTime,0,sizeof(s_LastErrorTime));
	   memset(s_WaitErrorTimeout,0,sizeof(s_WaitErrorTimeout));
	   memset(s_bTicksInitialised,0,sizeof(s_bTicksInitialised));
	   memset(s_SleepTicks,0,sizeof(s_SleepTicks));
	   memset(s_MaxErrorTicks,0,sizeof(s_MaxErrorTicks));
   }
   else if(IS_VALID_DISK_NUMBER(diskno)){
	   /*Init given disk's data */
	   s_LastErrorTime[diskno] = 0;
	   s_WaitErrorTimeout[diskno] = 0;
	   s_bTicksInitialised[diskno] = 0;
	   s_SleepTicks[diskno] = 0;
	   s_MaxErrorTicks[diskno] = 0;
   }
   else{
	   /*diskno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS::init_disk_devio_data Given diskno(= %d) is out of range. !!!!! ", diskno);
   }

}

/*---------------------------------------------------------------------------*/
void SetWaitErrorTimeout(int ppartno,int waitErrorTimeout)  
/*!<
  \Description: Enable\Disable the I/O timeout mechanism
  \Parameters: 
      \- ppartno          : in, physical partition number
      \- waitErrorTimeout : in, boolean, 1 = wait, 0 = don't wait
  \Returns: None. 
  \*---------------------------------------------------------------------------*/
{
	int diskno = PPARTNO_TO_DISKNO(ppartno);
	XDBG_Printf ("\nXTVFS::SetWaitErrorTimeout: diskno = %d, ppartno = %d, waitErrorTimeout = %d\n", diskno,ppartno,waitErrorTimeout);
	s_WaitErrorTimeout[diskno] = waitErrorTimeout;
}

/*---------------------------------------------------------------------------*/
static int DiskPossiblyInErrorTimeout(int diskno)
/*!<
  \Description: Check/set the indication whether additional I/O retries are required (required if there 
                 are disk I/Os within the defined timeout time starting from any bad I/O (this I/O is 
				 not required to be retried) )
  	1. If first bad disk I/O - just set to error state by remembering the time. This starts the timeout counting.
	    No further disk I/O retries are required (fuction returns 0).
	2. If disk was already in error state:
	2.1 If timeout has expired, no further disk I/O retures are required. Disk is bad. Function returns 0.
	2.2 Timeout still not expired - sleep for s_SleepTicks, disk I/O retry is required - function returns 1.
  \Parameters: 
      \- diskno : disk number. 
  \Returns: 1 if additional I/O retires are required, 0 otherwise.
\*---------------------------------------------------------------------------*/
{
	dword	             cur_time;
	int	 	             ret;

	/* calculate "constants" only once */
	if(!s_bTicksInitialised[diskno]){
		s_bTicksInitialised[diskno] = 1;
		s_SleepTicks[diskno] = SLEEP_MSEC * X_NDS_OS_Time_Tick_Per_Sec() / 1000; /* ticks to sleep between read retries */	
		s_MaxErrorTicks[diskno] = MAX_READ_TIME * X_NDS_OS_Time_Tick_Per_Sec();
	}

	/* If timeout mechanism disabled, exit */
	if(!s_WaitErrorTimeout[diskno]) {
		return 0;
	}
	if(s_LastErrorTime[diskno]){	
		/* Already was in error */
		cur_time = X_NDS_OS_Get_Time_In_Ticks();

		/* Check if timer overflow */
		if(cur_time < s_LastErrorTime[diskno])	{
			cur_time += ULONG_MAX - s_LastErrorTime[diskno];
		} else { 
			cur_time -=  s_LastErrorTime[diskno];
		}
		/* Check if timeout has expired */
		if(cur_time < s_MaxErrorTicks[diskno]){
			/* No, delay and return 1 (retry is required) */
			X_NDS_OS_Time_Delay(s_SleepTicks[diskno]);
			ret = 1;
		} else {
			/* Yes, no more delays are required, return 0 (no more retries are required) */
			s_LastErrorTime[diskno] = 0; /* error time expired */
			ret = 0;
		}
	} else{		
		/* First error (s_LastErrorTime == 0), delay this IO and return 1 (retry is required) */
		s_LastErrorTime[diskno] = X_NDS_OS_Get_Time_In_Ticks(); /* error time started */
		X_NDS_OS_Time_Delay(s_SleepTicks[diskno]);
		ret		= 1;
		cur_time	= 0;              /* For the debug print, time = 0 indicates start retries */
	}
	XDBG_Printf ("XTVFS::DiskPossiblyInErrorTimeout = %d: elapsed time = %u (mSec),diskno = %d\n",
		ret, cur_time*1000/X_NDS_OS_Time_Tick_Per_Sec(),diskno);

	return ret;
}

/*---------------------------------------------------------------------------*/
static void DiskOK (int diskno)
/*!<
  \Description: Disk returned data. Reset disk possibly in error indication. 
  \Parameters: 
      \- diskno   : in, disk number. 
  \Returns: None. 
\*---------------------------------------------------------------------------*/
{
	s_LastErrorTime[diskno] = 0;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS devio_open(int diskno,PTABLE *ptable)
/*!<
  \Description: Read the partition table of the given disk  . 
  \Parameters: 
      \- diskno      : in, disk number. 
      \- ptable      : in, pointer to the disk's partition table. 
  \Returns: None. 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS ret_val = XTVFS_E_ARGUMENT;
	XDEBUG_DEFINE_FUNC(devio_open);

	XDEBUG_LOW_REPORT_1(0u,"devio_open Started diskno = %d", diskno);
	XERR_GO(ptable);
	XERR_GO(IS_VALID_DISK_NUMBER(diskno));

	XDEBUG_LOW_REPORT_1(0u, "XTVFS: %s;  ", xtvfs_low_ver_version_str);
	ret_val = ext_partition_init(diskno,ptable);
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_2(0u,"devio_open Ended. diskno = %d,stat = %d", diskno,ret_val);
	return(ret_val);
}

int devio_read(int ppartno, XSECTOR blockno, byte * buf, dword n_to_read, int raw) /* __fn__ */
{
	XSTATUS             res;
	unsigned long       refTime, passedTime;
	ROOT_DIR_CPY_STATUS cstat;
	int                 diskno ;
	PHPARTITION			*phpart;
	MSD_DEVICE_ID			msd_dev_id;
	XDEBUG_DEFINE_FUNC(devio_read); 

	phpart = pc_getpprt(ppartno,FALSE);
	msd_dev_id = phpart->msd_dev_id;

	if (NULL != s_DiskAccessCallback) {
		(*s_DiskAccessCallback)(ppartno, blockno,  buf, n_to_read, DEVIO_ACCESS_TYPE_READ) ; 
	}	

    diskno = PPARTNO_TO_DISKNO(ppartno);
	assert(((unsigned long)buf % BUFFER_ALIGNMENT) == 0);

#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS 
	/* Reset DiskAccess counter */
	ResetDiskAccessCounter(diskno);
#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */

	if(!raw) {		/* map to partition */
		if(X_OK != MapLba(ppartno, &blockno, n_to_read)) {
			XDEBUG_ERROR_4(0u," XTVFS::devio_read !!!!!! diskno = %d,ppartno = %d,devio_read("XSECTOR_FORMAT_STRING", %lu): MapLba failed !!!!!!", diskno,ppartno,blockno, n_to_read);
			return FALSE;
		}
	}

	/* Read the current up-down power count */
	assert(XTVFS_GetPpartTotalLba(ppartno) > blockno);
	/* try the read */
	OS_CLAIM_DRIVE_IO(diskno)
	/* Take time to check that command time is not very long */
	refTime = XtvCurrentTime();
	XDEBUG_ASSERT( ((XUSHORT) n_to_read) == n_to_read); 
	res = MSD_HIGH_Read(msd_dev_id, blockno, buf, (XUSHORT) n_to_read);
/*	assert(!res);*/
	if (timePassed (refTime, IO_TIME_TH, &passedTime)) {
		XDEBUG_ERROR_6(0u,"XTVFS::devio_read MSD_HIGH_Read msd_dev_id=%lu, diskno = %d, ppartno = %d, blockno = "XSECTOR_FORMAT_STRING", n_to_read = %lu took %lu (mSec) !!!!!",
			msd_dev_id, diskno,ppartno, blockno, n_to_read, passedTime);
		if (X_OK == res) { 
			/* Print only if no error and timeout has expired */ 
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE , " MSD_HIGH_Read disk = %d, blockno = "XSECTOR_FORMAT_STRING", n_to_read = %d took %u (mSec) !!!!!",
				diskno, blockno, n_to_read, passedTime);
		}
	}
#ifdef DEBUG_LOW
	XDBG_Printf ("\n diskno = %d,ppartno = %d,MSD_HIGH_Read("XSECTOR_FORMAT_STRING", %d) = %d %c \n", diskno,ppartno,blockno, n_to_read, res, *buf);
#endif /*DEBUG_LOW*/

	if (X_OK != res) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_ERR ," MSD_HIGH_Read failed, sector = "XSECTOR_FORMAT_STRING", n_to_read = %d, took = %u mSec !!!!!",	
			blockno, n_to_read, passedTime);
		cstat = RootDirCpyReadFixBlk(ppartno, blockno, buf, n_to_read);
		if(cstat){
			/* Failed reading the sector. If timeout mechanism is enabled, do it */
			while(DiskPossiblyInErrorTimeout(diskno)){
				XDEBUG_ASSERT( ((XUSHORT) n_to_read) == n_to_read); 
				res = MSD_HIGH_Read(msd_dev_id, blockno, buf, (XUSHORT)n_to_read);
				if (X_OK == res) {
					break;
				}
				cstat = RootDirCpyReadFixBlk(ppartno, blockno, buf, n_to_read);
				if(!cstat) {
					break;
				}
			}
			if ((X_OK != res) && cstat){ 
				OS_RELEASE_DRIVE_IO(diskno)
				/* IO failed, If we got a power condition try again */
				XDEBUG_ERROR_5(0u," XTVFS::devio_read !!!!!! diskno = %d, ppartno = %d, devio_read("XSECTOR_FORMAT_STRING", %lu): MSD_HIGH_Read failed, res = %d,  !!!!!!",
							 diskno,ppartno,blockno, n_to_read, res);
				return(FALSE);
			}
			else {
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE ," devio_io_Read sector was recovered by DiskPossiblyInErrorTimeout");
			}
		}
		else {
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE ," devio_io_Read sector was recovered by RootDirCpyReadFixBlk");
		}
	}
	DiskOK (diskno);
	OS_RELEASE_DRIVE_IO(diskno)
	return(TRUE);

}

int devio_write (int ppartno, XSECTOR blockno, byte * buf, dword n_to_write, int raw) /* __fn__ */
{
	XSTATUS             stat;
	unsigned long       refTime;
	unsigned long       passedTime;
	ROOT_DIR_CPY_STATUS cstat;
	int                 diskno = PPARTNO_TO_DISKNO(ppartno);
	PHPARTITION			*phpart;
	MSD_DEVICE_ID		msd_dev_id;
	LBA_DIR_TYPE		lba_dir_type = LBA_DIR_TYPE_UNKNOWN;
	XDEBUG_DEFINE_FUNC(devio_write); 

	phpart = pc_getpprt(ppartno,FALSE);
	msd_dev_id = phpart->msd_dev_id;

	if (NULL != s_DiskAccessCallback) {
		(*s_DiskAccessCallback)(ppartno, blockno,  buf, n_to_write, DEVIO_ACCESS_TYPE_WRITE_NO_VERIFY) ; 
	}

	if (isXtvfsWriteProtectEnable()) {
		return(TRUE);
	}
    
	assert(((unsigned long)buf % BUFFER_ALIGNMENT) == 0);

#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS 
	/* Reset DiskAccess counter */
	ResetDiskAccessCounter(diskno);
#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */

	if(!raw) {		/* map to partition */
		if(X_OK != MapLba(ppartno, &blockno, n_to_write)) {
			return FALSE;
		}
	}
    
	assert(XTVFS_GetPpartTotalLba(ppartno) > blockno);

	OS_CLAIM_DRIVE_IO(diskno)
	/* try the write */
	/*if (ide_io(drive_lun, blockno, buf, n_to_write , WRITING, raw))  SZak */
	/* Take time to check that command time is not very long */
	refTime = XtvCurrentTime();
	XDEBUG_ASSERT( ((XUSHORT) n_to_write) == n_to_write); 
	stat = MSD_HIGH_Write(msd_dev_id, blockno, buf, (XUSHORT)n_to_write);
	if (timePassed (refTime, IO_TIME_TH, &passedTime)) {
		XDEBUG_ERROR_5(0u,"XTVFS::devio_write , MSD_HIGH_Write diskno = %d,ppartno = %d, blockno = "XSECTOR_FORMAT_STRING", n_to_write = %lu took %lu (mSec) !!!!!",
			diskno,ppartno, blockno, n_to_write, passedTime);
        XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE ," MSD_HIGH_Write diskno = %d,ppartno = %d, blockno = "XSECTOR_FORMAT_STRING", n_to_write = %d took %u (mSec) !!!!!",
			diskno,ppartno, blockno, n_to_write, passedTime);
	}
#ifdef DEBUG_LOW
	XDBG_Printf ("\nXTVFS::devio_write: diskno = %d,ppartno = %d,MSD_HIGH_Write("XSECTOR_FORMAT_STRING", %d) = %d %c \n",diskno,ppartno, blockno, n_to_write, stat, *buf);
#endif /*DEBUG_LOW*/
	if(stat){ /* write failed */
		
		/* try recover 4k block of root /regular dir */
		stat = DirWriteFix4kBlk(ppartno, blockno, buf, (XUSHORT)n_to_write, &lba_dir_type);
		if(stat){ /* dir recovery failed */
			/* Failed writing the sector. If timeout mechanism is enabled, do it */
			while( (stat != X_OK) && DiskPossiblyInErrorTimeout(diskno) ){
				XDEBUG_ASSERT( ((XUSHORT) n_to_write) == n_to_write); 
				stat = MSD_HIGH_Write(msd_dev_id, blockno, buf, (XUSHORT)n_to_write);
				if(stat){ /* write failed - try recover 4k block of root / regular dir */
					stat = DirWriteFix4kBlk(ppartno, blockno, buf, (XUSHORT)n_to_write, &lba_dir_type);
				}
			}
			if (stat == X_OK){
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE ," devio_io_Write sector was recovered by DiskPossiblyInErrorTimeout");
			}
		}
	}
	if (MOUNT_PARTITION == phpart->ppart_state){ /* avoid root dir copy update on format */
		cstat = RootDirCpyUpdateCopy(ppartno, blockno, buf, n_to_write);
		if(cstat && cstat != ROOT_DIR_CPY_STATUS_NOT_ROOT){
			XDEBUG_WARNING_4(0u,"XTVFS::devio_write : diskno = %d,ppartno = %d,root dir sector "XSECTOR_FORMAT_STRING", was not copied cstat = %d !!!",diskno,ppartno,blockno, cstat);
		}
	}

	if (X_OK == stat) {
		DiskOK(diskno);
	}else{
		/* pc = drno_to_controller(driveno); SZak */
		XDEBUG_ERROR_4(0u,"SZ@NDS devio_write :diskno = %d,ppartno = %d, MSD_HIGH_Write failed, lba = "XSECTOR_FORMAT_STRING", n_to_write = %lu !!!!!",
			diskno,ppartno,blockno,n_to_write); 
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_ERR ," MSD_HIGH_Write failed, lba = "XSECTOR_FORMAT_STRING", n_to_write = %d took %u (mSec) !!!!!",
			blockno,n_to_write, passedTime); 
	}
	OS_RELEASE_DRIVE_IO(diskno);		
	return(!stat); /* if stat = X_OK , return TRUE. else FALSE */
}


/*---------------------------------------------------------------------------*/
/*!<
  \Description: try recover the the 4k block of the dir sector.
  			 called in case MSD_HIGH_Write failed.   
  \Parameters: 
      \- ppartno 	in: ppart number
      \- blockno	 in: sector to write to
      \- buf 	  	in: pointer to buffer - the content to write
      \- nToWrite    in: num sectors to write
      \- lbaDirType  in/out: see LBA_DIR_TYPE. 
                          if it's LBA_DIR_TYPE_UNKNOWN - try to recover and update the dir type (out param) 
                          else, we try to recover according to dir type.
    
  \Returns: 
    XSTATUS_OK 		if manage to recover. 
    XSTATUS_ERROR	on other error
\*---------------------------------------------------------------------------*/
static XSTATUS DirWriteFix4kBlk(int ppartno, XSECTOR blockno, unsigned char * buf, 
									XUSHORT nToWrite, LBA_DIR_TYPE *lbaDirType){

	XSTATUS             	stat = X_ERROR;
	ROOT_DIR_CPY_STATUS 	cstat;
	XDEBUG_DEFINE_FUNC(DirWriteFix4kBlk); 

	/* try recovery root dir */
	if ( (*lbaDirType == LBA_DIR_TYPE_UNKNOWN) 
	   ||(*lbaDirType == LBA_DIR_TYPE_ROOT)){
		
		cstat = RootDirCpyWriteFix4kBlk(ppartno, blockno, buf, nToWrite);
		if (cstat != ROOT_DIR_CPY_STATUS_NOT_ROOT){ /* is root dir  */
			*lbaDirType = LBA_DIR_TYPE_ROOT;
			if (cstat == ROOT_DIR_CPY_STATUS_OK){
				stat = X_OK;
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE ," devio_io_Write sector was recovered by RootDirCpyWriteFix4kBlk");
			}
		}
	}
#ifdef FUSION
	/* try recovery regular dir */
	if ( (*lbaDirType == LBA_DIR_TYPE_UNKNOWN) 
	   ||(*lbaDirType == LBA_DIR_TYPE_REGULAR)){
		
		stat = RegularDirWriteFix4kBlk(ppartno, blockno, buf, nToWrite, lbaDirType);
		if (stat == X_OK){
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_DEVIO, E_XDAT_LOG_LEVEL_TRACE ," devio_io_Write sector was recovered by RegularDirWriteFix4kBlk");
		}
	}
#endif /* ifdef FUSION */

	/* not root or dir */
	if (*lbaDirType == LBA_DIR_TYPE_UNKNOWN){
		*lbaDirType = LBA_DIR_TYPE_NOT_DIR;
	}
	return stat;	
}

#ifdef FUSION
/*---------------------------------------------------------------------------*/
/*!<
  \Description:  FUISON ONLY -Check if the block buffer is directory and that we're 4k layout. 
                     If yes, try to rebuild 4k block of the sector with xtvfs block cache and write it to disk. 

  			  called in case MSD_HIGH_Write failed and the sector to write is not of root (in devio_write). 
  			  
  background - in FUSION, if we are 4k layout, write might fail:
		      assuming there is a bad sector  - a whole 4k block is bad.
		      write to one of the block's sector will fail (due to pre-read of 4k in bda).
		      in case the whole directory's data is in xtvfs cache, there is possibility for recovery.
		      for more info see CQ1067862.	   
  \Parameters: 
      \- ppartno 	in: ppart number
      \- sector	 	in: sector to write to
      \- buf 	  	in: pointer to buffer - the content to write
      \- nToWrite    in: num sectors to write
      \- is_regular_dir  out: 1 if the sector is of regular dir, else 0
    
  \Returns: 
    XSTATUS_OK 			    if manage to recovery and write to root sector. 
    XSTATUS_ERROR			on other error
\*---------------------------------------------------------------------------*/
static XSTATUS RegularDirWriteFix4kBlk(int ppartno, XSECTOR sector, unsigned char * buf,
                                             XUSHORT nToWrite, LBA_DIR_TYPE *lbaDirType)
{
	XSTATUS				stat = XSTATUS_ERROR;
	PHPARTITION			*phpart;
	LPARTITION 			*plpart;
	XSECTOR      		fourk_start_sector, fourk_end_sector;		
	byte				*mem_buff;
	XSECTOR				cur_sector;
	BLKBUFF				*pblk;
	int					is_in_cache, is_recover;
	int					offset;
	XTVFSSTATUS			status;

	XDEBUG_DEFINE_FUNC(RegularDirWriteFix4kBlk);

	phpart = pc_getpprt(ppartno, FALSE);
	XERR_CHECK_RAISE_S(NULL != phpart , stat, XSTATUS_ERROR);
	/* if not 4k layout - no recovey */
	XERR_CHECK_RAISE_S(TRUE == phpart->isFourKLayout, stat, XSTATUS_ERROR);
	
	plpart = pc_prtno2prt(ppartno, DATA_PARTITION, TRUE); 
	XERR_CHECK_RAISE_S(NULL != plpart, stat, XSTATUS_ERROR);
	
	/* 
	     in FUSION, only xtvfs data - partition start/root/dir/FATs/EXT - goes throw devio_write.
	     need to check the sector is of a directory:
	     if we here --> its not root (was checked in devio_write)
	     if sector > root start block --> not partition start or FATs (both are located before root)
	     if not 4k aligned --> not FATs or EXT
	*/ 
	XERR_CHECK_RAISE_S(sector > phpart->rootblock, stat, XSTATUS_ERROR);
	XERR_CHECK_RAISE_S(nToWrite == 1, stat, XSTATUS_ERROR);

	/* till here we use XERR_CHECK_RAISE_S so no error will be printed.
	     now we know we are in case of: write fails, FUSION, 4k block size, regular directory .
	*/
	*lbaDirType = LBA_DIR_TYPE_REGULAR;
	XDEBUG_WARNING_1(0u,"try to recover 4k block of directory with xtvfs block cache. sector = "XSECTOR_FORMAT_STRING" ", sector);

	/* map sector to its 4k block start */
	fourk_start_sector = (sector >> 3) << 3 ; 

	mem_buff = pc_get_memory_buff(ppartno, 512*8); /* get zeroed 4k buffer */
	assert( mem_buff != NULL);
	XERR_CHECK_RAISE(mem_buff != NULL, stat, XSTATUS_ERROR);

	/* try to rebuild the 4k block of the sector .
       in case all sectors before the input sector are in xtvfs cache, we can recover: */
	cur_sector = fourk_start_sector;
	offset = 0;
	fourk_end_sector = fourk_start_sector + 7; /* inclusive */
	is_recover = FALSE;
	is_in_cache = TRUE;
	for(; (is_in_cache)&&(cur_sector <= fourk_end_sector); offset+= 512 , cur_sector++){
		
		if (cur_sector == sector){/* copy to buff the input sector's data */			
			memcpy(mem_buff + offset , buf, 512);
			is_recover = TRUE;
		}else{ /* try to recover other sectors with block cache */
			status = pc_alloc_blk(&pblk, plpart, cur_sector, &is_in_cache);/* is there MapLba in fusion ??????????? */
			if (status == XTVFS_SUCCEED){
				if (is_in_cache){			
					memcpy(mem_buff + offset, pblk->data, 512);
				}
				pc_free_buf(pblk,FALSE);
			}else{
				is_in_cache = FALSE;
			}
		}
	}
	XERR_CHECK_RAISE(is_recover == TRUE, stat, XSTATUS_ERROR);

	/* write the fixed 4k block of the sector  */
	stat = MSD_HIGH_Write(phpart->msd_dev_id, fourk_start_sector, mem_buff, 8);
	XERR_GO_P(stat, XSTATUS_OK);

XDEBUG_EXIT_POINT
	return stat;
}
#endif /* ifdef FUSION */

int devio_read_serial(int diskno, char *pserialno) /* __fn__ */
{
	int ret_val;
	
	ret_val = FALSE;
/*        OS_CLAIM_DRIVE_IO(diskno)*/
	/* ret_val = ide_read_serial(diskno, pserialno); SZak */
	ret_val = X_OK == MSD_HIGH_GetSerialNumber(pc_getpprt(diskno,FALSE)->msd_dev_id, pserialno);
/*        OS_RELEASE_DRIVE_IO(diskno)*/
	if (ret_val == FALSE) {
        XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_ERR , " read_serial failed !!!!!");
	}
	else {
        XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_TRACE , " read_serial succeeded, serial=%s",pserialno);
	}
	return(ret_val);
}


XTVFSSTATUS devio_RegisterDiskAccessCB(DevioDiskAccessCB callback)
{
	XTVFSSTATUS stat = XTVFS_SUCCEED ; 
	OS_CLAIM_FSCRITICAL();  
	if (NULL != s_DiskAccessCallback) {
		assert(NULL == s_DiskAccessCallback) ; 
		stat = XTVFS_ERROR ; 
	} else {
		s_DiskAccessCallback = callback ;
	}
	OS_RELEASE_FSCRITICAL();  
	return stat ; 
}

void devio_UnRegisterDiskAccessCB() 
{
	OS_CLAIM_FSCRITICAL();  
	s_DiskAccessCallback = NULL ; 
	OS_RELEASE_FSCRITICAL();  
}
 
