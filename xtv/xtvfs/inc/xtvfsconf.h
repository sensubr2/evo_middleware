/*****************************************************************************
*Filename: XtvFsConf (before PCCONF.H) - RTFS tuning constants
*
*
* EBS - RTFS (Real Time File Manager)
*
* Copyright Peter Van Oudenaren, 1993
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*
* Description:
*   This file contains tuning constants for configuring RTFS.
*   It is included by pcdisk.h.
*
****************************************************************************/

#ifndef __PCCONF__
#define __PCCONF__ 1


/* The following five constants when set to 0 selectively exclude portions
   of RTFS to save executable image size  */

/* Note: After we implemented VFAT we learned that Microsoft patented
   the Win95 VFS implementation. US PATENT # 5,758,352.
   Leaving VFAT set to zero will exclude potential patent infringment
   problems.
   3-19-99
*/

typedef unsigned short int UNICODE;

/*Random crash seen when IN semaphore requested due to task limit reached.
* Project with features like PDL, transcoding should define XTVFS_MAX_TASKS_COUNT = 40 in project defines or config, 
* because number of task using file system are more then 20.
* It will increase the footprint by ~ 150 * (XTVFS_MAX_TASKS_COUNT - 20) bytes.~
*/
#ifndef XTVFS_MAX_TASKS_COUNT 
#define XTVFS_MAX_TASKS_COUNT         20  /* Maximum # of tasks that may use the file system */
#endif

#define NUM_USERS		XTVFS_MAX_TASKS_COUNT	

#ifdef LOW_MEM
#define NBLKBUFFS        60  /* Number of blocks in the buffer pool. Uses 532
                                bytes per block. Impacts performance during
                                directory traversals Since disk Reads on
                                Sandisk is very fast we can keep this low
                                (must be at least 1) */

#define NUSERFILES       40  /* Maximum Number of open Files */
#else
#define NBLKBUFFS        BUFFERS_POOL_BLOCKS  
								/* Number of blocks in the buffer pool. Uses 532
                                bytes per block. Impacts performance during
                                directory traversals Since disk Reads on
                                Sandisk is very fast we can keep this low
                                (must be at least 1) */

#define NUSERFILES       MAX_OPENED_FILES  
								/* Maximum Number of open Files */
#endif /*LOW_MEM*/



/* ***************************************************** */
/* DEVICES                                               */
/* ***************************************************** */

#define USE_IDE_MODE2			0 /* if 1 uses asynch mode 2 transfers */


/* If both host disk and poor man's nfs use the RAMDISK interface so
   we must turn on ramdisk support (true ramdisk is not available
   while the others are in use. (to be fixed for nfs)  */

#define USE_IDE_INTERRUPTS      1  /* if one use ide interrupt. Else poll */
#define USE_IDE_MEMMODE         1  /* if one use memory mapped mode Else IO */


/* ***************************************************** */
/* DEVICES -- DEFINITIONS                            */
/* ***************************************************** */

/* DVRLite project has only 1 disk (only external. no internal disk). Thus we don't ask about DVRLite here. */
#if defined (XTVSER_FEATURE_USE_INTERNAL_FLASH_MEMORY) || defined (XTVSER_FEATURE_HDD_EXTENDER)
/* Number of disks to support */
#define MAX_NUM_DISKS   2
/* Number of physical partitions to support A:,B:,C: .... */
#define MAX_NUM_PHYS_PARTS   2
#else
#define MAX_NUM_DISKS   1
#define MAX_NUM_PHYS_PARTS   1
#endif 


/*Number of copies for each fat.(The second is for backup)*/
#define NUM_FATS_IN_LOGIC_PART 2
typedef enum{
	DATA_PARTITION = 0,
	STREAM_PARTITION = 1,
	MAX_NUM_LOGIC_PARTS = 2 /*Maximum lparts number in physical partition(stream & data*/
} LPART_TYPE; 

char* GetPartitionString(LPART_TYPE lpart_type) ; 

#if (!MAX_NUM_PHYS_PARTS)
#error No drives enabled in PCCONF.H (e.g. USE_FLOPPY, etc)
#endif

/* Directory Object Needs. Conservative guess is One CWD per user per partition(In VGDRM - We have one CWD per user) +
   One per file + one per User for directory traversal */
/* This is calculated... do not change */
#define NFINODES   (32 + NUM_USERS*MAX_NUM_PHYS_PARTS + NUM_USERS + NUSERFILES)
#define NDROBJS    (32 + NUM_USERS*MAX_NUM_PHYS_PARTS + NUM_USERS + NUSERFILES)

/* Must be in contigous mode for memory mapped mode */

#endif  /* __PCCONF__ */

