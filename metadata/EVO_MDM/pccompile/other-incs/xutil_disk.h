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


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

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
PUBFUNC XSTATUS XUTIL_DISK_CleanUpProcess(XCATHANDLE cat_handle);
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

#endif /* _XUTIL_DISK_H_ */
