/*****************************************************************************
*Filename: PCCONF.H - RTFS tuning constants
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

#define RTFS_SHARE        0  /* Set to 0 to disable file share modes saves ~0.5 K */


typedef unsigned short int UNICODE;
//#define FILENAMESIZE    256

#define NUM_USERS         10  /* Maximum # of tasks that may use the file
                                system */

#define NBLKBUFFS        100  /* Number of blocks in the buffer pool. Uses 532
                                bytes per block. Impacts performance during
                                directory traversals Since disk Reads on
                                Sandisk is very fast we can keep this low
                                (must be at least 1) */

#define NUSERFILES       50  /* Maximum Number of open Files */

/* NEC, increase size of FAT in memory to 64K */
#define FAT_BUFFER_SIZE  64  /* Size of the internal FAT buffer in 512 byte
                                chunks (ie 12 = 12 * 512 bytes. We statically
                                allocate arrays based on this in pc_memry.c
                                Small values should be OK in the Sandisk
                                environment since IO is fast. Note that
                                reducing the Buffer size will increase the
                                amount of fat flushing. Must be at least 1. */

//#define EMAXPATH        260  /* Maximum path length. Change if you like */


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
/* DEVICES -- NUMBER OF UNITS                            */
/* ***************************************************** */

#define N_TRUE_IDE_ATA_UNITS  2




/* ***************************************************** */
/* PREERASE                                              */
/* ***************************************************** */
#define PREERASE_ON_DELETE    0  /* If 1. pre-erase when files are deleted */
#define PREERASE_ON_ALLOC     0  /* If 1. pre-erase when files are extended
                                    with alloc_contiguous_clusters and 
                                    the pre-erase option is selected */
#define PREERASE_ON_FORMAT    0  /* If 1. pre-erase when volume is formatted */
#define USE_PREERASE_SECTORS  (PREERASE_ON_DELETE|PREERASE_ON_ALLOC|PREERASE_ON_FORMAT)


/* ***************************************************** */
/* DERIVED CONSTANTS                                     */
/* ***************************************************** */


#define FIRST_TRUE_IDE_ATA_UNIT  (0 )

/* Number of drives to support A:,B:,C: .... */
#define NDRIVES    ( N_TRUE_IDE_ATA_UNITS )

#if (!NDRIVES)
#error No drives enabled in PCCONF.H (e.g. USE_FLOPPY, etc)
#endif

/* Directory Object Needs. Conservative guess is One CWD per user per drive +
   One per file + one per User for directory traversal */
/* This is calculated... do not change */
#define NFINODES   (32 + NUM_USERS*NDRIVES + NUM_USERS + NUSERFILES)
#define NDROBJS    (32 + NUM_USERS*NDRIVES + NUM_USERS + NUSERFILES)

/* Must be in contigous mode for memory mapped mode */

#endif  /* __PCCONF__ */

