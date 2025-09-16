/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: XTVFS configuration constants

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


#ifndef _XTVFS_Config_H_
#define _XTVFS_Config_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/**********************************************************
 *    Disk / Partitions configuration constants           *
 **********************************************************/
/* The Data partition size relatively to the total disk space (percentage) */
#define DATA_STREAM_RATIO			2
/* Additional constant disk space for the Data partition */
#ifndef ADD_CONST_DATA_PAR_SIZE
#define ADD_CONST_DATA_PAR_SIZE     5120	/* MBytes */     /* 5*1024^3/1000^2 */
#define ADD_CONST_DATA_PAR_SIZE_DEFAULT		/* For debug purposes */
#endif

/* Size of data fat memory cache buffer (refer to (x:\xtvfs\FAT memory buffer cache size.xls) to
    determine the correct value) 
[GR@NDS] The number for 80G drives and above are constant: DFAT_SIZE = 448
*/
#define DFAT_SIZE					448

/* Size of stream fat memory cache buffer (refer to (x:\xtvfs\FAT memory buffer cache size.xls) to
    determine the correct value) 
	[GR@NDS] The number for 80G drives and above are constant: XFAT_SIZE = 448
*/
#define XFAT_SIZE					448

/**********************************************************
 *    Hidden disk space constants				          *
 **********************************************************/

/* RESERVED_SPACE - amount of disk to reserve for xPush */
#ifndef HIDE_DISK				/* no use of build flag - use defualt values */
#define USER_SPACE_MARGIN			0			/* MBytes */
/* 55 Gi = 55 * 1024^3 
Conversion to MBytes 55 *1024 */
#define RESERVED_SPACE				56320  	/* MBytes */ 
#else  /* hide disk defined, use user defined value */
#define USER_SPACE_MARGIN			0			/* MBytes */
#define RESERVED_SPACE				(HIDE_DISK * 1000)		/* MBytes */
#endif	/* HIDE_DISK */
/* TOTAL_RELEASED_SPACE - total amount of disk to release for xPush */
/* This number is the sum of all releases */
#ifndef RELEASE_DISK				/* no use of build flag - use defualt values */
#define TOTAL_RELEASED_SPACE		(RESERVED_SPACE-USER_SPACE_MARGIN) 	/* MBytes */
#else  /* RELEASE disk defined, use user defined value */
#define TOTAL_RELEASED_SPACE				(RELEASE_DISK * 1000)		/* MBytes */
#endif	/* RELEASE_DISK */


/**********************************************************
 *    Stream files' configuration constants               *
 **********************************************************/
/* Maximum stream files opened for writing at the same time*/
/* 2 Tuners */
#define STR_WRITE					2

/* Maximum stream files opened for reading at the same time */
#define STR_READ					1

/* Maximum stream files opened for chop / chop&save (including splitting) at the same time*/
#define STR_CUT 					2

/* Maximum stream files which will be the result of chop&save action (the new files) at the same time */
#define STR_DIVIDED					1

/* Maximum stream files opened for USB transfer at the same time */
#define STR_USB						0

/* Spair stream handles */
#define STR_SPAIR					1

/* The total stream files which can be opened at the same time WITHOUT the spairs (used as a
     threshold to print debug warning) */
#define STR_OPENED					(STR_WRITE + STR_READ + STR_CUT + STR_DIVIDED + STR_USB)

/* The total stream files which can be opened at the same time */
#define STR_MAX_OPENED				(STR_OPENED + STR_SPAIR)

/* The maximum number of opened instances of the same stream file at the same time (linked files).
    i.e. write + read + cut = 3.
   MUST be no greater than STR_MAX_OPENED */
#define STR_MAX_LINKED				3

/* Extent table size. **MUST** be an integer multiply of data cluster size !!!, because the code
    use this fact when cutting unnecessary Extent tables */
#define EXT_TABLE_SIZE				1*(64*512)


/**********************************************************
 *    Data files' configuration constants                 *
 **********************************************************/
/* Maximum number of opened files at the same time (data & stream files) */
#define MAX_OPENED_FILES			200

/* Number of blocks in the buffers' pool */
/* !!! we need to check how does this number affects the performance. Maybe it can be reduced to
    save memory */
#define BUFFERS_POOL_BLOCKS			(MAX_OPENED_FILES*2)


/**********************************************************
 *    Deletion task configuration constants               *
 **********************************************************/
/* Deletion task default priority */
#define DEL_TASK_PRIORITY                    X_NDS_OS_PRIORITY_34

/* Deletion task minimum sleep time between deletions (if there are a lot of messages are waiting in the queue) */
#define DEL_TASK_SLEEP_TIME_BETWEEN_DEL      2000   /* mSec */

/* Deletion task work time */
#define DEL_TASK_WORK_TIME                   15     /* mSec */

/* Deletion task minimum number of clusters to free in one period of work time */
#define DEL_TASK_MIN_FREED_CLUSTERS          15     /* clusters */

/* If defined, do anti lube channeling random seeks */
/*
#define ANTI_LUBE_CHAN_RANDOM_SEEKS
*/

/* platform dependent Roll Forward number. Should be less then 10 */

#ifndef XTVFS_RF
#define XTVFS_RF 0
#endif

/**********************************************************
 *    Memory buffer alignment					          *
 **********************************************************/
#define BUFFER_ALIGNMENT					 32		/* memory buffer address should be aligned to 4
													   i.e.: address must be an integer multiply of 4 */

/**********************************************************
 *    XTVFS Init timeout (Sec) 					          *
 **********************************************************/
#ifndef XTVFS_INIT_TIMEOUT
#ifndef XTVFS_INIT_TIMEOUT_MAKE		
	/* Timeout was not defined as a build flag */
#define XTVFS_INIT_TIMEOUT        120 /* Sec */
#define XTVFS_INIT_TIMEOUT_CONFIG   /* For what.com string */
#else  
	/* Timeout was defined as a build flag */
#define XTVFS_INIT_TIMEOUT        XTVFS_INIT_TIMEOUT_MAKE /* Sec */
#endif /* XTVFS_INIT_TIMEOUT_MAKE */
#endif /* XTVFS_INIT_TIMEOUT */

/* hidden space calculations */
#include "hidden_space_calc.h"


#endif  /* _XTVFS_Config_H_ */

