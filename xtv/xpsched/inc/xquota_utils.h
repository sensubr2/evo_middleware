/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: xquota.h $    $Revision: 4 $
  VSS last change:    $Author: Rnimrod $    $Date: 6/03/04 7:22p $    $Modtime: 6/03/04 7:18p $
  
\*****************************************************************************/


#ifndef XQUOTA_UTILS_H
#define XQUOTA_UTILS_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xquota_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define XSTATUS_PART_IS_QUOTA_TOTAL 2

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/** API for use within quota. The actual public API is in X37 */

/*===========================================================================*/
/** @brief Converts a part handle to a part entry structure pointer
  * @param[in] part The part handle
  * @param[out] entry pointer to a part entry structure pointer
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_PartHandle2PartEntry(	_in_ XQUOTA_PART_HANDLE part,
													_out_ XQUOTA_ENTRY **entry);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the quota type of a quota part
  * @param[in] part The part handle
  * @param[out] quotaID Pointer to a quota type
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_GetQuotaIDFromPart(_in_ XQUOTA_PART_HANDLE part,
												_out_ XQUOTA_ID *quotaID);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets the device handle of a quota part
  * @param[in] part The part handle
  * @param[out] devHandle Pointer to a device handle
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_GetDevHandleFromPart(	_in_ XQUOTA_PART_HANDLE part,
													_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Checks if the device consists of a single quota -
  * useful for quicker response on totals.
  * @param[in] devHandle Pointer to a device handle
  * @param[out] isSingle XTRUE if only one quota part exists on the device
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_IsSingleQuota(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
											_out_ XBOOL *isSingle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Locks the catalog
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_Lock(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Unlocks the catalog
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_Unlock(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Will assign an unused quota part structure
  * @param[in] devHandle device handle
  * @param[in] id Handle quota type
  * @param[out] partID Pointer to a part handle if successful
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_AllocatePart(	_in_ XULONG diskID,
											_in_ XQUOTA_ID id,
											_out_ XQUOTA_PART_HANDLE *partHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Will release a quota part structure
  * @param[in] partID The part handle
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_ReleasePart(_in_ XQUOTA_PART_HANDLE partHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clears all fields of the part record
  * @param[in] entry Pointer to the part record
  */
PUBFUNC void XQUOTA_ClearPartEntry(_in_ XQUOTA_ENTRY *entry);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Allocates a disk record structure
  * @param[in] devHandle Handle of device
  * @param[out] diskRef Pointer to th address of the new record
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_AllocateDisk(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
									_out_ XQUOTA_DISK_REFERENCE **diskRef);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Releases a disk record structure
  * @param[in] devHandle Handle of device
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_ReleaseDisk(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clears all fields of the disk record
  * @param[in] diskRef Pointer to the disk record
  */
PUBFUNC void XQUOTA_ClearDiskEntry(_in_ XQUOTA_DISK_REFERENCE *diskRef);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns the number of attached devices
  * @param[out] numDevices The number of attached devices
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_GetNumberOfDevices(_out_ int *numDevices);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clears the warning limit field in all quota parts
  */
PUBFUNC void XQUOTA_UTILS_ClearWarningLimits(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clears the used size field in all quota parts
  */
PUBFUNC void XQUOTA_UTILS_ClearUsedSize(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns the name of the specified quota type
  * @param[in] qtype The quota type identifier
  * @returns The name of the quota type
  */
PUBFUNC char *XQUOTA_UTILS_QuotaTypeName(XULONG qtype);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets a pointer the disk structure of index
  * @param[in] index The index of the structure
  * @param[out] diskRef Address of a pointer to the structure
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_GetDiskByIndex(_in_ XUSHORT theIndex,
											_out_ XQUOTA_DISK_REFERENCE **diskRef);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets a pointer to the disk part entry of index
  * @param[in] diskRef Pointer to a disk structure
  * @param[in] index The index of the structure
  * @param[out] entry Address of a pointer to the part structure
  * @returns XSTATUS
  */

PUBFUNC XSTATUS XQUOTA_UTILS_GetDiskEntryByIndex(_in_ XQUOTA_DISK_REFERENCE *diskRef,
												_in_ XUSHORT theIndex,
												_out_ XQUOTA_ENTRY **entry);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Gets a pointer to the disk entry of devHandle 
  * @param[in] devHandle Handle of device
  * @param[out] diskRef Pointer to the disk structure
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_DevHandle2DiskRef(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle,
												_out_ XQUOTA_DISK_REFERENCE **diskRef);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Displays the contents of the quota part records
  */
PUBFUNC void XQUOTA_UTILS_Display(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Converts diskLabel to device handle
  * @param[in] diskLabel string label of disk
  * @param[out] devHandle Handle of device
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_DiskLabel2DevHandle( _in_ XCHAR *diskLabel,
												_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Converts drive letter to device handle
  * @param[in] drvLetter Drive letter of disk
  * @param[out] devHandle Handle of device
  * @returns XSTATUS
  */
PUBFUNC XSTATUS XQUOTA_UTILS_DriveLetter2DevHandle( _in_ XCHAR *drvLetter,
												_out_ XDEVMAN_LOGICAL_DEVICE_HANDLE *devHandle);
/*===========================================================================*/

#ifdef XTVSER_FEATURE_HDD_EXTENDER

/*===========================================================================*/
/** @brief Clears all fields of the client entry
  * @param[in]Pointer to client record
  */
PUBFUNC void XQUOTA_ClearClient( _in_ XQUOTA_CLIENT* client);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Clears all fields of the client part
  * @param[in] Pointer to the client part record
  */
PUBFUNC void XQUOTA_ClearClientPart( _in_ XQUOTA_MONITOR_PART* part);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Sets/Resets the events to monitor of a part for a client
  * @param[in] Pointer to the client part record
  * @param[in] Pointer to the monitor part structure
  */
PUBFUNC XSTATUS XQUOTA_UTILS_SetMonitorEvents( _in_ XQUOTA_CLIENT* client,_in_ XQUOTA_MONITOR_PART* monitor_part);
/*===========================================================================*/

#endif

#endif
