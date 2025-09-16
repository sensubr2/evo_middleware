/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: ERTFS constants, influating memory allocation

  ===========================================================================
  VSS file:    $Workfile: ErtfsAlloc.h $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 18:05 $    $Modtime: 5/17/04 6:20 $
  
\*****************************************************************************/

#define SUBPROGECT_NAME		"ErtfsAllocStb"

/*Random crash seen when IN semaphore requested due to task limit reached.
* Project with features like PDL, transcoding should define XTVFS_MAX_TASKS_COUNT=40 in project defines or config, 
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
#define NBLKBUFFS        95  /* Number of blocks in the buffer pool. Uses 532
                                bytes per block. Impacts performance during
                                directory traversals Since disk Reads on
                                Sandisk is very fast we can keep this low
                                (must be at least 1) */

#define NUSERFILES       50  /* Maximum Number of open Files */
#endif /*LOW_MEM*/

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

#define MAX_DRIVES_COUNT 1 /* physical drives */
