/*****************************************************************************\
  Copyright (c) NDS Limited 2005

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
  \Purpose: Disk print header file
  \*****************************************************************************/

#ifndef _DISKPRINT_H_
#define _DISKPRINT_H_

/*****************************************************************************\
  \Include files
  \*****************************************************************************/

/*****************************************************************************\
  \Definitions
  \*****************************************************************************/

/* Standalone, and earlier versions with broken header */
#define XDEBUG_DISK_EVENT		int
#define XDEBUG_EVENT_MOUNT	0x1
#define XDEBUG_EVENT_UMOUNT	0x2

/* Unless specified, we only support D2D on 40+ GB disks (legacy Sky requirement, I think) */
#ifndef DISK_PRINT_MIN_SIZE
#define DISK_PRINT_MIN_SIZE (0x00000008u)				 /* ~35GB disk */
#endif											 /* DISK_PRINT_MIN_SIZE */
#define	MIN_DISK_SIZE_HIGH	((int)DISK_PRINT_MIN_SIZE)
#define	MIN_DISK_SIZE_LOW		0x00000000u

/* General log file defines */
#define	MAX_FILE_SIZE_IN_MB		50u								 /* max log file size in MB */
#define MAX_FILE_SIZE_IN_BYTES			(MAX_FILE_SIZE_IN_MB * 1024u * 1024u )
#define	MAX_DISK_FILES			40u									 /* No more then 40 * MAX_FILE_SIZE (for now 2GB) */

#define	LOOP_EXTRA_SIZE			2u									 /* Loop of files will have 2 more - so we can tell how is first */
#define	HIGH_TO_MB			4096u										 /* 4*1024 */
#define	LOW_TO_MB			1048576u									 /* 1024*1024 */
#define	SPACE_FOR_LOG		0.01										 /* 1% of the disk space is for logs */

#ifdef XDEBUG_CONFIG_SUPPORT_DISK_PRINT
extern XDBG_FS_HANDLE Log_File_Handle;	/* log file handle */
#endif

 /* Wait-Time out in milliseconds */
 #define XDEBUG_WAIT_DEVICE_TIMEOUT 	30000
/*****************************************************************************\
  \Functions prototypes
  \*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize the module.
  @return void
  */
PUBFUNC void    DISKPRINT_Local_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Main thread
  @return void [never returns]
  */
PUBFUNC void    DISKPRINT_FlushMemMain(void *v);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Dump the post mortem buffer
  @return void
  */
PUBFUNC void    DISKPRINT_Abnormal_Dump(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks that the data stored in the PM area is consistant
  @return void
  */
PUBFUNC void    DISKPRINT_check_sanity(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the outupt disk (not currently supported)
  @return void
  */
PUBFUNC XSTATUS DISKPRINT_SetOutputDisk(const char *diskname, XBOOL enabled);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set the outupt disk (not currently supported)
  @return void
  */
PUBFUNC XSTATUS DISKPRINT_GetFileName(char *filename, int number);
PUBFUNC XSTATUS DISKPRINT_GetConfigFileName(char *filename);
/*===========================================================================*/
PUBFUNC void    DISKPRINT_Disk_Reg(void);

#endif											 /* _DISKPRINT_H_ */
