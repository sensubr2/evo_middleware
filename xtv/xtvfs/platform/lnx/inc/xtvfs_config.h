/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: xtvfs_config.h
  Module: XTVFS
  Author: S Zak
  Description: Configuration file for XTVFS running on a linux platform.  Contains
    various constants defined to regulate things like memory buffer alignment, 
    timeout, hidden disk space, etc.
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
#define ADD_CONST_DATA_PAR_SIZE     0*1000 /* MBytes */
#define ADD_CONST_DATA_PAR_SIZE_DEFAULT    /* For debug purposes */
#endif

/* Size of data fat memory cache buffer (refer to (x:\xtvfs\FAT memory buffer cache size.xls) to
    determine the correct value) */
#define DFAT_SIZE					448

/* Size of stream fat memory cache buffer (refer to (x:\xtvfs\FAT memory buffer cache size.xls) to
    determine the correct value) */
#define XFAT_SIZE					448

/**********************************************************
 *    Hidden disk space constants				          *
 **********************************************************/

/* RESERVED_SPACE - amount of disk to reserve for xPush */
#ifndef HIDE_DISK				/* no use of build flag - use defualt values */
#define USER_SPACE_MARGIN			0			/* MBytes */
#define RESERVED_SPACE				0			/* MBytes */
#else  /* hide disk defined, use user defined value */
#define USER_SPACE_MARGIN			0			/* MBytes */
#define RESERVED_SPACE				(HIDE_DISK * 1000)		/* MBytes */
#endif	/* HIDE_DISK */
/* TOTAL_RELEASED_SPACE - total amount of disk to release for xPush */
/* This number is the sum of all releases */

#ifndef RELEASE_DISK				/* no use of build flag - use defualt values */
 #define TOTAL_RELEASED_SPACE				0			/* MBytes */
 #else  /* RELEASE disk defined, use user defined value */
 #define TOTAL_RELEASED_SPACE				(RELEASE_DISK * 1000)		/* MBytes */
 #endif	/* RELEASE_DISK */


/**********************************************************
 *    Stream files' configuration constants               *
 **********************************************************/
/* Maximum stream files opened for writing at the same time*/

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
#ifdef XTVSER_FEATURE_SUPPORT_4SR
#define STR_WRITE					(4+MAX_NUMBER_OF_TRANSCODER_SESSIONS)
#elif XTVSER_FEATURE_NSR
#define STR_WRITE					(XTVSER_FEATURE_NSR+MAX_NUMBER_OF_TRANSCODER_SESSIONS) /*nsr*/
#else
#define STR_WRITE					(2+MAX_NUMBER_OF_TRANSCODER_SESSIONS) /*2sr*/
#endif
#else
#ifdef XTVSER_FEATURE_SUPPORT_4SR
#define STR_WRITE					4
#elif XTVSER_FEATURE_NSR
#define STR_WRITE					XTVSER_FEATURE_NSR /*nsr*/
#else
#define STR_WRITE					2 /*2sr*/
#endif	
#endif
/* Maximum stream files opened for reading at the same time */
#define STR_READ					1

/* Maximum stream files opened for chop / chop&save (including splitting) at the same time*/
#define STR_CUT 					2

/* Maximum stream files which will be the result of chop&save action (the new files) at the same time */
#define STR_DIVIDED					1

/* Maximum stream files opened for USB transfer at the same time */
#define STR_USB						0

/* Maximum stream files opened for copying files */
#ifdef XTVSER_FEATURE_HDD_EXTENDER
/* Expansion disk project has a feature of copying file from internal disk to external disk. 2 is for source & destination files. */
#define STR_COPY					2
#else
#define STR_COPY					0
#endif

/* Spair stream handles */
#define STR_SPAIR					1

/* The total stream files which can be opened at the same time WITHOUT the spairs (used as a
     threshold to print debug warning) */
#define STR_OPENED					(STR_WRITE + STR_READ + STR_CUT + STR_DIVIDED + STR_USB + STR_COPY)

/* The total stream files which can be opened at the same time */
#define STR_MAX_OPENED				(STR_OPENED + STR_SPAIR)

/* The maximum number of opened instances of the same stream file at the same time (linked files).
    i.e. write + read + cut = 3.
   MUST be no greater than STR_MAX_OPENED */
#ifndef XTVSER_STR_MAX_LINKED
#define STR_MAX_LINKED				3
#else
/* This macro introduced to extend MRDVR stream outs from 1 to 3, This macro should be defined in defines.mk of project config*/
#define STR_MAX_LINKED				XTVSER_STR_MAX_LINKED
#endif

/* Extent table size. **MUST** be an integer multiply of data cluster size !!!, because the code
    use this fact when cutting unnecessary Extent tables */
#define EXT_TABLE_SIZE				1*(64*512)


/**********************************************************
 *    Data files' configuration constants                 *
 **********************************************************/
/* Maximum number of opened files at the same time (data & stream files) */



#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
#ifdef XTVSER_FEATURE_SUPPORT_4SR
#define MAX_OPENED_FILES			(110 + 15*MAX_NUMBER_OF_TRANSCODER_SESSIONS)
#elif XTVSER_FEATURE_NSR
#define MAX_OPENED_FILES			(80+15*(XTVSER_FEATURE_NSR+MAX_NUMBER_OF_TRANSCODER_SESSIONS - 2)) /*nsr*/
#else
#define MAX_OPENED_FILES			(80 +15*MAX_NUMBER_OF_TRANSCODER_SESSIONS) /*2sr*/
#endif
#else /*Default values*/
#ifdef XTVSER_FEATURE_SUPPORT_4SR
#define MAX_OPENED_FILES			110
#elif XTVSER_FEATURE_NSR
#define MAX_OPENED_FILES			80+15*(XTVSER_FEATURE_NSR - 2) /*nsr*/
#else
#define MAX_OPENED_FILES			80 /*2sr*/
#endif
#endif



/* Number of blocks in the buffers' pool */
/* !!! we need to check how does this number affects the performance. Maybe it can be reduced to
    save memory */
#define BUFFERS_POOL_BLOCKS			(MAX_OPENED_FILES*2)


/**********************************************************
 *    Deletion task configuration constants               *
 **********************************************************/
/* Deletion task default priority */
#define DEL_TASK_PRIORITY                    X_NDS_OS_PRIORITY_65

/* Deletion task minimum sleep time between deletions (if there are a lot of messages are waiting in the queue) */
#define DEL_TASK_SLEEP_TIME_BETWEEN_DEL      2000   /* mSec */

/* Deletion task work time */
#define DEL_TASK_WORK_TIME                   10     /* mSec */


/* If defined, do anti lube channeling random seeks */
/*
#define ANTI_LUBE_CHAN_RANDOM_SEEKS
*/
/**********************************************************
 *    Memory buffer alignment					          *
 **********************************************************/
#define BUFFER_ALIGNMENT					 512		/* memory buffer address should be aligned to 512 (to support Linux's O_DIRECT)
													   i.e.: address must be an integer multiply of 512 */

/**********************************************************
 *    XTVFS Init timeout (Sec) 					          *
 **********************************************************/
#ifndef XTVFS_INIT_TIMEOUT
#ifndef XTVFS_INIT_TIMEOUT_MAKE
	/* Timeout was not defined as a build flag */
#define XTVFS_INIT_TIMEOUT        120 /* Sec . */
#define XTVFS_INIT_TIMEOUT_CONFIG   /* For what.com string */
#else
	/* Timeout was defined as a build flag */
#define XTVFS_INIT_TIMEOUT        XTVFS_INIT_TIMEOUT_MAKE /* Sec */
#endif /* XTVFS_INIT_TIMEOUT_MAKE */
#endif /* XTVFS_INIT_TIMEOUT */

/* platform dependent Roll Forward number. Should be less then 10 */
/*
#ifndef XTVFS_RF
#define XTVFS_RF 0
#endif
*/

/* hidden space calculations */
#include "hidden_space_calc.h"


#endif  /* _XTVFS_Config_H_ */

