/*
    Copyright (c) NDS Limited 2009

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#ifndef MFS_DISK_MAN_H_
#define MFS_DISK_MAN_H_


#include "xtvtypes.h"
#include "mfs_common.h"
#include "msm_mfs.h"
#include "mfs_storage.h"


/* The max length of the disk UID depends on the max length of the PDM DISK UID.
   The max length of the PDM Disk UID is SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN when it is defined.
*/
#ifdef SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN
    #define  MFS_DISK_UID_MAX_LEN  (((uint32_t)SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN * 2U)+1U)
#else
    #define  MFS_DISK_UID_MAX_LEN  (32U+1U)
#endif

#define  MFS_DISK_UID_INVALID   "disk_uid_invalid"
#define  MFS_DISK_UID_RAM_FS    "disk_uid_ram_fs"

/* MFS_DISK_UID is the result of the conversion of
   the PDM disk UID into an hexa string
 */
typedef  uint8_t  MFS_DISK_UID[MFS_DISK_UID_MAX_LEN];

SYSTEM_STATUS MFS_DISKMAN_DetectIsZapper(XBOOL *pIsZapper);
XBOOL MFS_DISKMAN_GetIsZapper(void);

SYSTEM_STATUS  MFS_DISKMAN_InitPrimaryDisk(void);

SYSTEM_STATUS  MFS_DISKMAN_GetPrimaryDBConId(MFS_STORAGE_DB_CONTEXT_ID      *pDbConId);

SYSTEM_STATUS  MFS_DISKMAN_ActivateDisk(SYSTEMCOMMON_DEVICE_HANDLE      deviceHandle);

SYSTEM_STATUS  MFS_DISKMAN_DeactivateDisk(SYSTEMCOMMON_DEVICE_HANDLE    deviceHandle);

SYSTEM_STATUS  MFS_DISKMAN_GetDBConIdByDiskUId(const MFS_DISK_UID                mfsDiskUId,
                                               MFS_STORAGE_DB_CONTEXT_ID        *pDbConId);

SYSTEM_STATUS  MFS_DISKMAN_GetDiskUIdByDBConId(MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                               MFS_DISK_UID                 mfsDiskUId);

SYSTEM_STATUS  MFS_DISKMAN_GetDeviceHandleByDbConId(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                    SYSTEMCOMMON_DEVICE_HANDLE         *pDeviceHandle);

SYSTEM_STATUS  MFS_DISKMAN_GetDbConIdByDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE     deviceHandle,
                                                     MFS_STORAGE_DB_CONTEXT_ID     *pDbConId);

SYSTEM_STATUS MFS_DISKMAN_ConvertPdmDiskUidToMfsFormat(const PDM_FS_UID     *pPdmDiskUid,
                                                       MFS_DISK_UID         mfsDiskUid);

SYSTEM_STATUS MFS_DISKMAN_ConvertMfsDiskUidToPdmFormat(const MFS_DISK_UID mfsDiskUid,
                                                       PDM_FS_UID         *pPdmDiskUid);

/* Wrapping to the functions PDM_FS_DevGetMountPoint and PDM_FS_GetMountPoint */
SYSTEM_STATUS  MFS_DISKMAN_GetMountPoint (SYSTEMCOMMON_DEVICE_HANDLE    deviceHandle,
                                          const uint8_t                *partition,
                                          uint8_t                      *mountPoint,
                                          size_t                        bufferSize);

/* Wrapping to the function PDM_FS_GetPrimaryDevice */
SYSTEM_STATUS MFS_DISKMAN_GetPrimaryDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE    *pDeviceHandle);

/* Wrapping to the function PDM_FS_DevGetUID */
SYSTEM_STATUS MFS_DISKMAN_GetMfsUidByDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE  devHandle,
                                                   MFS_DISK_UID               mfsDiskUid);


#endif

