/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/
#ifndef _XUTIL_DISK_H_
#define _XUTIL_DISK_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xtvser_common.h"
#include "xtv1_037.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*!< @brief Callback function to component which checks whether file is in the component's db
			NOTE: Supports internal disk only (no external disk support)*/

typedef XSTATUS (*CHECK_IS_IN_DB_FUNC) (_in_  XCHAR * disk_label, 
									 _in_  XUCHAR * file_name, 
									 _out_ XBOOL * is_file_in_db);

/*!< @brief Callback function for preparing the component before performing ghost file cleanup */
typedef void (*PRE_CLEANUP_PROCESS_FUNC) (void);

/*!< @brief Callback function to be called after performing ghost file cleanup */
typedef void (*POST_CLEANUP_PROCESS_FUNC) (void);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/** @brief Initialize the XUTIL_DISK module
  * @returns XSTATUS
  */
PUBFUNC void XUTIL_DISK_Init(void);
/*===========================================================================*/
/*===========================================================================*/
/** @brief terminate the XUTIL_DISK module
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XUTIL_DISK_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Processes messages for XUTIL_DISK
  * @param[in] pMsg Pointer to the message
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XUTIL_DISK_ReceiveMessage (XMSG *pMsg);
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxSizeByBitrate(XDURATION duration,
													  XULONG max_bitrate,
													  XULONG ave_bitrate,
													  XULONG* size _out_);
/*!<
  \Description: use bit rate calculation to compute program size in kilobytes
  \Parameters:
		In:
			duration:		duration in seconds
			max_bitrate:	bits per second (maximum)
			ave_bitrate:	bits per second (average)
		Out:
			size:			size in KB
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxDurationByBitrate (XULONG size,
														   XULONG max_bitrate,
														   XULONG ave_bitrate,
														   XDURATION *duration _out_);
/*!<
  \Description: compute approximate duration by disk size & bitrate
				use bit rate calculation to compute program size in seconds
  \Parameters:
		In:
			size:			size in KB
			max_bitrate:	bits per second (maximum)
			ave_bitrate:	bits per second (average)
		Out:
			duration:		duration in seconds

  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_RegisterCleanupProcess(_in_ PRE_CLEANUP_PROCESS_FUNC pre_cleanup_func,
												  _in_ CHECK_IS_IN_DB_FUNC is_in_db_func,
												  _in_ POST_CLEANUP_PROCESS_FUNC post_cleanup_func);
/*!<
  \Description: Registration function for components which participate in the cleanup process, 
				i.e they store file names in their DB's
  \Parameters:
		In: Pointer to function	

  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_CleanUpProcess(void);
/*!<
  \Description: Start the DiskCleanUpProcess with stopping all Xconn
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_PrintDiskContent(void);
/*!<
  \Description: Printf disk content
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/*FOR DEBUG PURPOSES ONLY */
PUBFUNC XSTATUS XUTIL_DISK_DisplayDiskSizes (void);
/*!<
  \Description: display disk sizes
  \Parameters:
  \Returns:
\*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the size of the drive referred to by devHandle
  * @param[in] drvString The letter of the drive
  * @param[out] size Pointer to the size of the drive
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XUTIL_DriveSizeInKB (_in_ XCHAR *drvString,
									_out_ XULONG *size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the free size of the drive referred to by devHandle
  * @param[in] drvString The letter of the drive
  * @param[out] size Pointer to the free size of the drive
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XUTIL_DriveFreeSizeInKB (_in_ XCHAR *drvString,
											_out_ XULONG *size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the used size of the drive referred to by devHandle
  * @param[in] drvString The letter of the drive
  * @param[out] size Pointer to the used size of the drive
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XUTIL_DriveUsedSizeInKB (_in_ XCHAR *drvString,
											_out_ XULONG *size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Prints the contents of the drive referred to by devHandle
  * @param[in] drvString The letter of the drive
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XUTIL_DRIVE_PrintDiskContent(_in_ XCHAR *drvString);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Displays the sizes of all drives
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XUTIL_DRIVE_DisplayDiskSizes (void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Formats Logical device
  * @returns XSTATUS
  */
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PUBFUNC XSTATUS XUTIL_FormatLogicalDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceHandle,_in_ XULONG Capability_Flag );
#endif
/*===========================================================================*/

#endif /* _XUTIL_DISK_H_ */
