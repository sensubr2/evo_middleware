/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/


/******************************************************************************\
  \Include files
\******************************************************************************/
#include <string.h>

#include "mfs_util.h"
#include "system_common.h"
#include "mfs_storage.h"
#include "mfs_storage_wrapper.h"
#include "msm_mfs_internal.h"
#include "mfs_low_internal.h"
#include "mfs_disk_man.h"

#include "porting.h"
#include "pdm_fs.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_DISK_MAN_FILE_ID, "MFS_DISK_MAN");

/* Disk Descriptor */
typedef struct MFS_DISKMAN_DISK_DESC_
{
    SYSTEMCOMMON_DEVICE_HANDLE          deviceHandle;
    MFS_DISK_UID                        mfsDiskUid;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
}MFS_DISKMAN_DISK_DESC;

/******************************************************************************\
  \Constants
\******************************************************************************/

#define MFS_DISKMAN_MAX_DISK_SUPPORTED 2

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

static SYSTEM_STATUS MFSDISKMAN_allocatedDiskDesc(MFS_DISKMAN_DISK_DESC  **ppDiskDesc);

static SYSTEM_STATUS MFSDISKMAN_releaseDiskDesc(SYSTEMCOMMON_DEVICE_HANDLE  deviceHandle);

static SYSTEM_STATUS MFSDISKMAN_getDiskDescByHandle(SYSTEMCOMMON_DEVICE_HANDLE      deviceHandle,
                                                    MFS_DISKMAN_DISK_DESC         **ppDiskDesc);

static SYSTEM_STATUS MFSDISKMAN_initDiskDesc(SYSTEMCOMMON_DEVICE_HANDLE    deviceHandle,
                                             MFS_DISKMAN_DISK_DESC        *pDiskDesc);

static SYSTEM_STATUS MFSDISKMAN_GetDeviceHandleByDbConId (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                          SYSTEMCOMMON_DEVICE_HANDLE         *pDeviceHandle);

static SYSTEM_STATUS MFSDISKMAN_GetDbConIdByDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE      deviceHandle,
                                                          MFS_STORAGE_DB_CONTEXT_ID      *pDbConId);

static SYSTEM_STATUS MFSDISKMAN_ConvertPdmUidToMfsUid (const PDM_FS_UID      *pPdmDiskUid,
                                                       MFS_DISK_UID          mfsDiskUid);

static SYSTEM_STATUS MFSDISKMAN_ConvertMfsUidToPdmUid (const MFS_DISK_UID mfsDiskUid,
                                                       PDM_FS_UID *pPdmDiskUid);

static int MFSDISKMAN_mfsUidCompare (const MFS_DISK_UID     mfsDiskUId1,
                                     const MFS_DISK_UID     mfsDiskUId2);

static void MFSDISKMAN_SetDiskUid (const MFS_DISK_UID       srcMfsDiskUid,
                                   MFS_DISK_UID             destMfsDiskUId);

/******************************************************************************\
 \MODULE-LEVEL DATA
\******************************************************************************/

static MFS_DISKMAN_DISK_DESC    diskDescArr[MFS_DISKMAN_MAX_DISK_SUPPORTED];
static XBOOL f_isZapper = XFALSE;

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  external functions
\*----------------------------------------------------------------------------*/


XBOOL MFS_DISKMAN_GetIsZapper(void)
{
    return (f_isZapper);
}

/* Function will detect if the box is a zapper by checking if it was manufactured without an internal disk.
   If Shared Planner Client is supported but box has no internal disk and no external disks
   can be connected, it is a pure zapper box and the database should be created at Active
   runlevel on RAM FS.  If there is an internal disk or an external disk can be connected
   then MFS will wait until PVR runlevel before creating the database. */
SYSTEM_STATUS MFS_DISKMAN_DetectIsZapper(XBOOL *pIsZapper)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;

#if defined(HOME_NETWORK_SHARED_PLANNER_CLIENT) && !defined(PVR_EXTERNAL_DISK)
    uint32_t diskSize;
    static XBOOL done_once = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_DetectIsZapper");

    if (XFALSE == done_once) /* just do the detection once at start up */
    {
        sysStatus = PDM_FS_GetManufacturedDiskSize(&diskSize);
        XDEBUG_IF_ERROR_0(sysStatus, "PDM_FS_GetManufacturedDiskSize failed");

        /* if manufactured disk size is zero then it is a zapper box possibly with external disk */
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            f_isZapper = ((0U == diskSize) ? XTRUE : XFALSE);
        }

        done_once = XTRUE;
    }
#endif /* HOME_NETWORK_SHARED_PLANNER_CLIENT */

    *pIsZapper = f_isZapper;

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_InitPrimaryDisk(void)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    SYSTEMCOMMON_DEVICE_HANDLE          deviceHandle;
    MFS_DISKMAN_DISK_DESC              *pDiskDesc;
    int                                 i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_InitPrimaryDisk");
    XDEBUG_TRACE1_0("Starts.");

    /* Initialize the disk descriptor */
    for (i=0; i<MFS_DISKMAN_MAX_DISK_SUPPORTED; i++)
    {
        diskDescArr[i].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
        diskDescArr[i].deviceHandle = SYSTEMCOMMON_DEVICE_HANDLE_INVALID;
    }

    /* initialize the DB and the DB context of the primary disk */
    sysStatus = MFS_DISKMAN_GetPrimaryDeviceHandle(&deviceHandle);
    XDEBUG_IF_ERROR_0(sysStatus, " MFS_DISKMAN_GetPrimaryDeviceHandle failed");

    /* no need to call here the function MFSDISKMAN_allocatedDiskDesc
       because that the primary disk is always the first in the descriptor.
     */
    pDiskDesc = &diskDescArr[0];

    /* Init the db context of the storage and get the dbConId back */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSDISKMAN_initDiskDesc(deviceHandle, pDiskDesc);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSDISKMAN_initDiskDesc failed (deviceHandle=%d)",
            deviceHandle);
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_GetPrimaryDBConId(MFS_STORAGE_DB_CONTEXT_ID          *pDbConId)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_GetPrimaryDBConId");
    XDEBUG_TRACE1_0("Starts.");

    if(diskDescArr[0].dbConId == MFS_STORAGE_DB_CONTEXT_ID_INVALID)
    {
        XDEBUG_ERR1_0(" Primary db context ID wasn't still initialized !");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        *pDbConId = diskDescArr[0].dbConId;
        XDEBUG_TRACE1_1("returns dbConId of the primary disk = %d", *pDbConId);
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_ActivateDisk(SYSTEMCOMMON_DEVICE_HANDLE      deviceHandle)
{

    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_DISKMAN_DISK_DESC              *pDiskDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_ActivateDisk");
    XDEBUG_TRACE1_0("Starts.");

    /* Get a free disk descriptor */
    sysStatus = MFSDISKMAN_allocatedDiskDesc(&pDiskDesc);
    XDEBUG_IF_ERROR_1(sysStatus, " MFSDISKMAN_allocatedDiskDesc failed (deviceHandle=%d)",
            deviceHandle);

    /* Init the db context of the storage and get the dbConId back */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSDISKMAN_initDiskDesc(deviceHandle, pDiskDesc);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSDISKMAN_initDiskDesc failed (deviceHandle=%d)",
            deviceHandle);

    }
    return (sysStatus);

}

/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_DeactivateDisk(SYSTEMCOMMON_DEVICE_HANDLE        deviceHandle)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_DeactivateDisk");
    XDEBUG_TRACE1_0("Starts.");

    /* Get a free disk descriptor */
    sysStatus = MFSDISKMAN_releaseDiskDesc(deviceHandle);
    XDEBUG_IF_ERROR_1(sysStatus, " MFSDISKMAN_allocatedDiskDesc failed (deviceHandle=%d)",
            deviceHandle);

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_GetDBConIdByDiskUId(const MFS_DISK_UID                    mfsDiskUId,
                                               MFS_STORAGE_DB_CONTEXT_ID            *pDbConId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    XBOOL               bFound = XFALSE;
    int                 i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_GetDBConIdByDiskUId");
    XDEBUG_TRACE1_0("Starts.");

    for (i=0; (i<MFS_DISKMAN_MAX_DISK_SUPPORTED) && (bFound == XFALSE); i++)
    {
        if(MFSDISKMAN_mfsUidCompare(diskDescArr[i].mfsDiskUid, mfsDiskUId) == 0)
        {
            *pDbConId = diskDescArr[i].dbConId;
            bFound = XTRUE;
        }
    }

    if(bFound == XFALSE)
    {
        XDEBUG_ERR2_1(" failed to find a descriptor with diskUId=%s! ", mfsDiskUId);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_3(" dbConId=%d returned for diskUid=%s (desc #%d)", *pDbConId, mfsDiskUId, i);
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_GetDiskUIdByDBConId(MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                               MFS_DISK_UID                 mfsDiskUId)
{

    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    XBOOL               bFound = XFALSE;
    int                 i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_GetDBConIdByDiskUId");
    XDEBUG_TRACE1_0("Starts.");

    for (i=0; (i<MFS_DISKMAN_MAX_DISK_SUPPORTED) && (bFound == XFALSE); i++)
    {
        if(diskDescArr[i].dbConId == dbConId)
        {
            MFSDISKMAN_SetDiskUid (diskDescArr[i].mfsDiskUid, mfsDiskUId);
            bFound = XTRUE;
        }
    }

    if(bFound == XFALSE)
    {
        XDEBUG_ERR2_1(" failed to find a descriptor with dbConId=%d! ", dbConId);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_GetDeviceHandleByDbConId(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                    SYSTEMCOMMON_DEVICE_HANDLE         *pDeviceHandle)
{
    return (MFSDISKMAN_GetDeviceHandleByDbConId(dbConId, pDeviceHandle));
}

/*===========================================================================*/
SYSTEM_STATUS  MFS_DISKMAN_GetDbConIdByDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE     deviceHandle,
                                                     MFS_STORAGE_DB_CONTEXT_ID     *pDbConId)
{
    return(MFSDISKMAN_GetDbConIdByDeviceHandle (deviceHandle,pDbConId));
}

/*===========================================================================*/
SYSTEM_STATUS MFS_DISKMAN_ConvertPdmDiskUidToMfsFormat(const PDM_FS_UID     *pPdmDiskUid,
                                                       MFS_DISK_UID         mfsDiskUid)
{
    return(MFSDISKMAN_ConvertPdmUidToMfsUid (pPdmDiskUid, mfsDiskUid));
}

/*===========================================================================*/
SYSTEM_STATUS MFS_DISKMAN_ConvertMfsDiskUidToPdmFormat(const MFS_DISK_UID mfsDiskUid,
                                                       PDM_FS_UID *pPdmDiskUid)
{
    return(MFSDISKMAN_ConvertMfsUidToPdmUid (mfsDiskUid, pPdmDiskUid));
}


/*===========================================================================*/
/* Wrapping to the functions PDM_FS_DevGetMountPoint and PDM_FS_GetMountPoint */
SYSTEM_STATUS  MFS_DISKMAN_GetMountPoint (SYSTEMCOMMON_DEVICE_HANDLE    deviceHandle,
                                          const uint8_t                 *partition,
                                          uint8_t                       *mountPoint,
                                          size_t                        bufferSize)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_GetMountPoint");

    if(deviceHandle == SYSTEMCOMMON_DEVICE_HANDLE_INVALID)
    {
        if (MFS_DISKMAN_GetIsZapper()) /* if zapper get RAM partition */
        {
            sysStatus = PDM_FS_GetMountPoint((uint8_t*)MFS_DEFAULT_RAM_PARTITION, mountPoint, bufferSize);

            mountPoint[bufferSize-1U] = 0U; /* PDM_FS_GetMountPoint uses strncpy so a null maybe be missing. */

            XDEBUG_IF_ERROR_1(sysStatus, "PDM_FS_GetMountPoint failed for (RAM) partition=%s !", partition);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* append the sub dir "/mfs" */
                uint32_t mountPointLength = (uint32_t)strlen((char*)mountPoint);

                uint32_t sizeToCopy = (bufferSize - mountPointLength) - 1U; /* -1U for the null */

                if (sizeToCopy > 0U)
                {
                    strncat((char*)mountPoint, MFS_DEFAULT_RAM_PARTITON_SUBDIR, (size_t)sizeToCopy);
                }
            }
        }
        else
        {
            sysStatus = PDM_FS_GetMountPoint(partition, mountPoint, bufferSize);
            XDEBUG_IF_ERROR_1(sysStatus, " PDM_FS_GetMountPoint failed for partition=%s !", partition);
        }
    }
    else
    {
        sysStatus = PDM_FS_DevGetMountPoint(deviceHandle, partition, mountPoint, bufferSize);
        XDEBUG_IF_ERROR_2(sysStatus, " PDM_FS_DevGetMountPoint failed for deviceHandle=%d, partition=%s !",
            deviceHandle, partition);
    }

    return sysStatus;
}


/*===========================================================================*/
/* Wrapping to the function PDM_FS_GetPrimaryDevice */
SYSTEM_STATUS MFS_DISKMAN_GetPrimaryDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE *pDeviceHandle)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_GetPrimaryDeviceHandle");

    if (MFS_DISKMAN_GetIsZapper()) /* if zapper */
    {
        *pDeviceHandle = SYSTEMCOMMON_DEVICE_HANDLE_INVALID;
    }
    else
    {
#ifdef MFS_MULTIPLE_DISK_SUPPORTED
        sysStatus = PDM_FS_GetPrimaryDevice(pDeviceHandle);
        XDEBUG_IF_ERROR_0(sysStatus, " PDM_FS_GetPrimaryDevice failed !");
#else
        *pDeviceHandle = SYSTEMCOMMON_DEVICE_HANDLE_INVALID;
#endif
    }

    XDEBUG_TRACE1_1(" returned %d", *pDeviceHandle);

    return sysStatus;
}

/*===========================================================================*/
/* Wrapping to the function PDM_FS_DevGetUID */
SYSTEM_STATUS MFS_DISKMAN_GetMfsUidByDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE  devHandle,
                                                   MFS_DISK_UID               mfsDiskUid)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_DISKMAN_GetMfsUidByDeviceHandle");

    if ((MFS_DISKMAN_GetIsZapper()) && (SYSTEMCOMMON_DEVICE_HANDLE_INVALID == devHandle) )
    {
        MFSDISKMAN_SetDiskUid((uint8_t*)MFS_DISK_UID_RAM_FS, mfsDiskUid); /*mfsDiskUid = MFS_DISK_UID_RAM_FS*/
        XDEBUG_TRACE1_0("external disk functionality unsupported, return RAM_FS disk UID.");
    }
    else
    {
        MFSDISKMAN_SetDiskUid((uint8_t*)MFS_DISK_UID_INVALID, mfsDiskUid); /*mfsDiskUid = MFS_DISK_UID_INVALID*/
        XDEBUG_TRACE1_0(" external disk functionality unsupported, return invalid disk UID.");
#if 0
#ifdef MFS_MULTIPLE_DISK_SUPPORTED
        PDM_FS_UID  pdmDiskUid = 0;

        sysStatus = PDM_FS_DevGetUID(devHandle, &pdmDiskUid);
        XDEBUG_IF_ERROR_0(sysStatus, " PDM_FS_DevGetUID failed !");

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFSDISKMAN_ConvertPdmUidToMfsUid(&pdmDiskUid, mfsDiskUid);
            XDEBUG_IF_ERROR_0(sysStatus, " MFSDISKMAN_ConvertPdmUidToMfsUid failed !");
        }
#else
        MFSDISKMAN_SetDiskUid((uint8_t*)MFS_DISK_UID_INVALID, mfsDiskUid); /*mfsDiskUid = MFS_DISK_UID_INVALID*/
        XDEBUG_TRACE1_0(" external disk functionality unsupported, return invalid disk UID.");
#endif
#endif
    }

    return sysStatus;
}

/*----------------------------------------------------------------------------*\
  local functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
static SYSTEM_STATUS MFSDISKMAN_allocatedDiskDesc(MFS_DISKMAN_DISK_DESC  **ppDiskDesc)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                    bFound = XFALSE;
    MFS_DISKMAN_DISK_DESC   *pDiskDesc;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_allocatedDiskDesc");
    XDEBUG_TRACE1_0("starts");

    for (i=0; (i<MFS_DISKMAN_MAX_DISK_SUPPORTED) && (bFound == XFALSE); i++)
    {
        pDiskDesc = &diskDescArr[i];
        if(pDiskDesc->dbConId == MFS_STORAGE_DB_CONTEXT_ID_INVALID)
        {
            *ppDiskDesc = pDiskDesc;
            bFound = XTRUE;
        }
    }

    if(bFound == XTRUE)
    {
        XDEBUG_TRACE1_0(" descriptor successfully allocated.");
    }
    /* TBD: add a dynamic allocation mechanism, For the moment return error */
    else
    {
        XDEBUG_ERR2_0(" failed to allocate descriptor! ");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDISKMAN_releaseDiskDesc(SYSTEMCOMMON_DEVICE_HANDLE  deviceHandle)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MFS_DISKMAN_DISK_DESC   *pDiskDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_releaseDiskDesc");
    XDEBUG_TRACE1_1("starts: deviceHandle=%d", deviceHandle);

    sysStatus = MFSDISKMAN_getDiskDescByHandle(deviceHandle,&pDiskDesc);
    XDEBUG_IF_ERROR_1(sysStatus, " MFSDISKMAN_allocatedDiskDesc failed (deviceHandle=%d)",
            deviceHandle);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Check that there is no descriptor still open in mfs high
           and no session in mfs low for this disk
           It should not occur since the MFS clients are supposed to close it before.

           Check first mfs low since closing a session in mfs low could trigger the closing
           of a mfs high descriptor.
         */
        sysStatus = MFS_LOW_INTERNAL_CheckCloseSessionOfDeactDisk (pDiskDesc->dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_LOW_INTERNAL_CheckCloseSessionOfDeactDisk failed (dbConId=%d)",
            pDiskDesc->dbConId);

        sysStatus = MFS_HIGH_INTERNAL_CheckCloseDescOfDeactDisk (pDiskDesc->dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_HIGH_INTERNAL_CheckCloseDescOfDeactDisk failed (dbConId=%d)",
            pDiskDesc->dbConId);

        sysStatus = MFS_STORAGE_ReleaseDbContext(pDiskDesc->dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_ReleaseDbContext failed (dbConId=%d)",
            pDiskDesc->dbConId);

        /* Anyway, even if mfs_storage failed, release the desc here */
        pDiskDesc->dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
        pDiskDesc->deviceHandle = SYSTEMCOMMON_DEVICE_HANDLE_INVALID;
    }

    return sysStatus;


}

/*===========================================================================*/
static SYSTEM_STATUS MFSDISKMAN_getDiskDescByHandle(SYSTEMCOMMON_DEVICE_HANDLE  deviceHandle,
                                                    MFS_DISKMAN_DISK_DESC  **ppDiskDesc)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MFS_DISKMAN_DISK_DESC   *pDiskDesc;
    XBOOL                    bFound = XFALSE;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_getDiskDescByHandle");
    XDEBUG_TRACE1_1("starts: deviceHandle=%d", deviceHandle);

    for (i=0; (i<MFS_DISKMAN_MAX_DISK_SUPPORTED) && (bFound == XFALSE); i++)
    {
        pDiskDesc = &diskDescArr[i];
        if(pDiskDesc->deviceHandle == deviceHandle)
        {
            bFound = XTRUE;
            *ppDiskDesc = pDiskDesc;
        }
    }

    if(bFound == XTRUE)
    {
        XDEBUG_TRACE1_2(" descriptor (deviceHandle=%d / dbCOnId=%d) found.", deviceHandle, pDiskDesc->dbConId);
    }
    /* TBD: add a dynamic allocation mechanism, For the moment return error */
    else
    {
        XDEBUG_ERR2_1(" failed to find descriptor with deviceHandle=%d! ", deviceHandle);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return sysStatus;

}

/*===========================================================================*/
static SYSTEM_STATUS MFSDISKMAN_initDiskDesc(SYSTEMCOMMON_DEVICE_HANDLE    deviceHandle,
                                             MFS_DISKMAN_DISK_DESC        *pDiskDesc)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;
    MFS_DISK_UID                    mfsDiskUid;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_initDiskDesc");
    XDEBUG_TRACE1_0("starts");

    /* Init the db context of the storage and get the dbConId back */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_ActivateDbContext(deviceHandle, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_ActivateDbContext failed (deviceHandle=%d)",
            deviceHandle);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetMfsUidByDeviceHandle (deviceHandle, mfsDiskUid);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_DISKMAN_GetMfsUidByDeviceHandle failed (deviceHandle=%d)",
            deviceHandle);

    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pDiskDesc->dbConId = dbConId;
        pDiskDesc->deviceHandle = deviceHandle;
        MFSDISKMAN_SetDiskUid (mfsDiskUid, pDiskDesc->mfsDiskUid); /* pDiskDesc->mfsDiskUid = mfsDiskUid;  */
    }

    return sysStatus;

}

/*=======================================================================================================*/
static SYSTEM_STATUS MFSDISKMAN_GetDeviceHandleByDbConId (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                          SYSTEMCOMMON_DEVICE_HANDLE         *pDeviceHandle)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MFS_DISKMAN_DISK_DESC   *pDiskDesc;
    XBOOL                    bFound = XFALSE;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_GetDeviceHandleByDbConId");
    XDEBUG_TRACE1_1("starts: dbConId=%d", dbConId);

    for (i=0; (i<MFS_DISKMAN_MAX_DISK_SUPPORTED) && (bFound == XFALSE); i++)
    {
        pDiskDesc = &diskDescArr[i];
        if(    (pDiskDesc->dbConId == dbConId)
            && (pDiskDesc->dbConId != MFS_STORAGE_DB_CONTEXT_ID_INVALID))
        {
            bFound = XTRUE;
            *pDeviceHandle = pDiskDesc->deviceHandle;
        }
    }

    if(bFound == XTRUE)
    {
        XDEBUG_TRACE1_2(" deviceHandle=%d for dbConId=%d", *pDeviceHandle, dbConId);
    }
    /* TBD: add a dynamic allocation mechanism, For the moment return error */
    else
    {
        XDEBUG_ERR2_1(" failed to find descriptor with dbConId=%d! ", dbConId);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return sysStatus;

}

static SYSTEM_STATUS MFSDISKMAN_GetDbConIdByDeviceHandle (SYSTEMCOMMON_DEVICE_HANDLE      deviceHandle,
                                                          MFS_STORAGE_DB_CONTEXT_ID      *pDbConId)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MFS_DISKMAN_DISK_DESC   *pDiskDesc;
    XBOOL                    bFound = XFALSE;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_GetDeviceHandleByDbConId");
    XDEBUG_TRACE1_1("starts: deviceHandle=%d", deviceHandle);

    for (i=0; (i<MFS_DISKMAN_MAX_DISK_SUPPORTED) && (bFound == XFALSE); i++)
    {
        pDiskDesc = &diskDescArr[i];
        if(pDiskDesc->deviceHandle == deviceHandle)
        {
            bFound = XTRUE;
            *pDbConId = pDiskDesc->dbConId;
        }
    }

    if(bFound == XTRUE)
    {
        XDEBUG_TRACE1_2(" dbConId=%d for deviceHandle=%d ", *pDbConId, deviceHandle);
    }
    /* TBD: add a dynamic allocation mechanism, For the moment return error */
    else
    {
        XDEBUG_ERR2_1(" failed to find descriptor with deviceHandle=%d! ", deviceHandle);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return sysStatus;
}

/*=======================================================================================================*/
static SYSTEM_STATUS MFSDISKMAN_ConvertPdmUidToMfsUid (const PDM_FS_UID     *pPdmDiskUid,
                                                       MFS_DISK_UID         mfsDiskUid)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;
    uint32_t i, pdmDiskUidLen=0U;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_ConvertPdmUidToMfsUid");

    if ((pPdmDiskUid == NULL) || (mfsDiskUid == NULL))
    {
        XDEBUG_ERR2_0(" null pointer !");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pdmDiskUidLen = pPdmDiskUid->len;
        if( ((pdmDiskUidLen*2U)+1U) > MFS_DISK_UID_MAX_LEN)
        {
            XDEBUG_ERR2_1(" PDM Disk UID too big: pdmDiskUidLen=%d!", pdmDiskUidLen);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        for(i=0U ; i<pdmDiskUidLen ; i++)
        {
            uint8_t* posInDiskUid = mfsDiskUid+(2U*i);
            XDEBUG_TRACE1_2(" pdmDiskUID bytes #%d = %#x", i, pPdmDiskUid->bytes[i]);
            sprintf((char *)posInDiskUid, "%02x", pPdmDiskUid->bytes[i]);
        }

        XDEBUG_TRACE1_1(" returned mfsDiskUid = %s", mfsDiskUid);
    }

    return sysStatus;
}


/*=======================================================================================================*/
static SYSTEM_STATUS MFSDISKMAN_ConvertMfsUidToPdmUid (const MFS_DISK_UID mfsDiskUid,
                                                       PDM_FS_UID *pPdmDiskUid)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;
    uint32_t len = 0U;

    XDEBUG_DEFINE_FUNC_INFO("MFSDISKMAN_ConvertMfsUidToPdmUid");

    if ((pPdmDiskUid == NULL) || (mfsDiskUid == NULL))
    {
        XDEBUG_ERR2_0("null pointer");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Passing UINT32_MAX as the second parameter so it stops when the NULL is reached in mfsDiskUid. */
        MFSUTIL_hex2bin((char*)mfsDiskUid, UINT32_MAX, pPdmDiskUid->bytes, SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN, &len);

        if (len > SYSTEMUTIL_TBX_UID_BYTESARRAY_MAXLEN)
        {
            XDEBUG_ERR2_0("max length");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
        else
        {
            pPdmDiskUid->len = (uint8_t)len;
        }
    }

    return sysStatus;
}

/*===========================================================================*/
static int MFSDISKMAN_mfsUidCompare(const MFS_DISK_UID      mfsDiskUid1,
                                    const MFS_DISK_UID      mfsDiskUid2)
{
    int result;

    result = strcmp((char *)mfsDiskUid1, (char *)mfsDiskUid2);

    return result;
}

/*===========================================================================*/
static void MFSDISKMAN_SetDiskUid (const MFS_DISK_UID       srcMfsDiskUid,
                                   MFS_DISK_UID             destMfsDiskUId)
{
    strcpy((char *)destMfsDiskUId, (const char *)srcMfsDiskUid);
    return;
}



