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

#include "system_common.h"
#include "systemlocator.h"
#include "systemtime.h"

#include "msm_mfs.h"
#include "mfs_storage.h"
#include "msm_mfs_internal.h"
#include "mfs_low_internal.h"
#include "mfs_disk_man.h"
#include "mfs_algebra.h"
#include "mfs_util.h"
#include "mfs_reboot.h"
#include "mfs_gc.h"

#include "porting.h"
#include "xtvfsapi.h"
#include "xtvtypes.h"
#include "xi64_conversion.h"
#include "nds/xstd.h"

#include "meta_mfs.h"
#include "meta_def.h"
#include "msm_pfm.h"
#include "msm_acq.h"
#include "msm_acq_mfs.h"

#include "systemutil_libc.h" /* for the qsort function */

/* Do not put any includes after #include "MFS_cunit_switch.h" */
#ifdef MFS_ENABLE_MOCK
#include "MFS_cunit_switch.h"
#endif

/******************************************************************************\
  \Definitions
\******************************************************************************/

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_REBOOT_FILE_ID, "MFS_REBOOT");

/******************************************************************************\
  \Constants
\******************************************************************************/

#define MFS_REBOOT_MAX_SHRECS_TO_CHECK      10

#define MFS_REBOOT_MAX_SHRECS_TO_BE_DELETED 10

/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
static SYSTEM_STATUS MFSREBOOT_CheckShrecsValidity (MFS_STORAGE_DB_CONTEXT_ID           dbConId);

static SYSTEM_STATUS MFSREBOOT_CheckShrec (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                           MFS_STORAGE_SHREC_DATA               shrecData,
                                           XBOOL                                isShrecWithDir);

static SYSTEM_STATUS MFSREBOOT_CheckShrecImportStatus (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                      MFS_STORAGE_SHREC_DATA            shrecData,
                                                      const  XCHAR                     *pDirPath,
                                                      XI64                             *pEndTime,
                                                      XI64                             *pEndOffset);


static SYSTEM_STATUS MFSREBOOT_CleanupOpenShrec (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_SHREC_DATA            *pShrecData,
                                                 const XUCHAR                      *pDirPath);


static SYSTEM_STATUS MFSREBOOT_CheckShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_SHREC_DATA             shrecData,
                                                 MFS_STORAGE_VFILE_DATA             *pArrVfileData,
                                                 int                                numVfiles,
                                                 XI64                               endShrecTime,
                                                 XI64                               endShrecOffset);

static SYSTEM_STATUS MFSREBOOT_HandlePendingDeleteShrec(MFS_STORAGE_DB_CONTEXT_ID           dbConId);

static SYSTEM_STATUS MFSREBOOT_ForceDeleteShrec (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_ENTITY_ID              shrecId);

static SYSTEM_STATUS MFSREBOOT_DiskCleanup (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            int                                 numShrecs,
                                            const MFS_STORAGE_SHREC_DATA           *pShrecData,
                                            XBOOL                              *pShrecWithDir);

static SYSTEM_STATUS MFSREBOOT_HandleCorruptedShrec (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                     MFS_STORAGE_ENTITY_ID              shrecId,
                                                     const  XCHAR                      *pDirPath,
                                                     XBOOL                              bDirExist);

static SYSTEM_STATUS MFSREBOOT_CheckSegmentCorruption (MFS_STORAGE_DB_CONTEXT_ID              dbConId,
                                                       MFS_STORAGE_SHREC_DATA                 shrecData,
                                                       const MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData,
                                                       int                                    numSegs,
                                                       XBOOL                                 *pIsValid);

static SYSTEM_STATUS MFSREBOOT_DeleteTempVfiles(MFS_STORAGE_DB_CONTEXT_ID           dbConId);


static SYSTEM_STATUS MFSREBOOT_CheckShrecGarbageCollection (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                            MFS_STORAGE_SHREC_DATA               *shrecData,
                                                            const MFS_STORAGE_SHREC_SEGMENT_DATA     *segs,
                                                            int                                   segNum);

SYSTEM_STATUS MFSREBOOT_InitializeGCRecovery(MFS_STORAGE_DB_CONTEXT_ID          dbConId);

static int32_t MFSREBOOT_ShrecCompare (const void *pShrecData1, const void *pShrecData2);

static XBOOL MFSREBOOT_DirBinarySearch (const char                          *dir,
                                        unsigned int                   allocatedDirLen,
                                        const MFS_STORAGE_SHREC_DATA  *pShrecData,
                                        const int                      numSegs,
                                        int                           *pShrecIndex);

static bool IsRecordingDirName(const char* name);

static SYSTEM_STATUS MFSREBOOT_CheckAcqStatus(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              const MFS_STORAGE_SHREC_DATA *pShrecData,
                                              const XCHAR *pDirPath,
                                              bool *isCorrupted);

/******************************************************************************\
 \MODULE-LEVEL DATA
\******************************************************************************/


static MFS_STORAGE_REFERENCE_VFILE  *pArrVfilesRef = NULL;
static int                          arrVfilesRefLen = 0;
static XBOOL                        bResetAllRefCalled = XFALSE;

static MFS_STORAGE_GC_HISTORY_DATA  gGcrRecoveryData;
static XBOOL                        gIsGcrRecoveryNeeded = XFALSE;
/******************************************************************************\
  \Functions bodies
\******************************************************************************/


/*----------------------------------------------------------------------------*\
  mfs_reboot.h functions
 \*----------------------------------------------------------------------------*/

/*===========================================================================*/
SYSTEM_STATUS MFS_RebootRecovery(void)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MFS_RebootRecovery");
    XDEBUG_TRACE1_0("Starts");

    sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
    XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
#ifndef CUNIT_PFM_MOCKS
        sysStatus = MFSREBOOT_HandlePendingDeleteShrec(dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSREBOOT_HandlePendingDeleteShrec failed");
#endif

        sysStatus = MFSREBOOT_InitializeGCRecovery(dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSREBOOT_InitializeGCRecovery failed");

        sysStatus = MFSREBOOT_CheckShrecsValidity (dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSREBOOT_CheckShrecsValidity failed");

        sysStatus = MFS_STORAGE_RemoveGCHistoryData(dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_RemoveGCHistoryData failed");

        /* Delete all the temporary vfiles */
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFSREBOOT_DeleteTempVfiles(dbConId);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSREBOOT_DeleteTempVfiles failed");
        }
    }

    sysStatus = MFS_STORAGE_FinalizeStartupStmts();
    XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_FinalizeStartupStmts failed");

    XDEBUG_TRACE1_0("End");

    return sysStatus;
}

/*----------------------------------------------------------------------------*\
  msm_mfs.h functions
 \*----------------------------------------------------------------------------*/

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_IsExist(SYSTEMLOCATOR_Handle        shrec_locator,
                                    bool                    *pIsExist)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               shrecId;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    XBOOL                               bXExist = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_IsExist");
    XDEBUG_TRACE1_0("Starts ...");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    /* no need to acquire the semaphore here since there is no access to the
       data structure.
    */

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_IsEntityExist (dbConId, shrecId, &bXExist);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_IsEntityExist failed (sysStatus=%d) for shrecId=%#x",sysStatus,shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pIsExist = ( (bXExist == XTRUE) ? true : false );
        XDEBUG_TRACE1_2("shrecId=%#x, isExist=%d", shrecId, *pIsExist);
    }

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_GetInfo (SYSTEMLOCATOR_Handle            shrec_locator,
                                     MSM_MFS_SHREC_INFO             *pShrec_info)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               shrecId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_SHREC_DATA              shrecData;
    XI64                                endTime;
    XI64                                endByte;
#ifdef MFS_XDEBUG
    MFS_HEX64                           buff1;
#endif
    XBOOL                               bContinue = XTRUE;
    XBOOL                               bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_GetInfo");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Starting for shrecId=%#x, dbConId=%d", shrecId, dbConId);

         /* Get the shrec data and print it */
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId,&shrecData);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%d", shrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch (shrecData.shrecStatus)
        {
        case MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED:
        case MFS_STORAGE_ENTITY_STATUS_RECORDING:
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED:
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_FAILED:
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_ABORTED:
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS:
            pShrec_info->shrec_state = E_MSM_MFS_SHREC_STATE_NOT_AFFECTED;
            break;

        case MFS_STORAGE_ENTITY_STATUS_PARTIALLY_TRUNCATED:
            pShrec_info->shrec_state = E_MSM_MFS_SHREC_STATE_PARTIALLY_TRUNCATED;
            break;

        case MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED:
        case MFS_STORAGE_ENTITY_STATUS_CORRUPTED:
            pShrec_info->shrec_state = E_MSM_MFS_SHREC_STATE_CORRUPTED;
            /* if the shrec is corrupted, there is no need to return its end time.
               So set bContinue to XFALSE.
             */
            bContinue = XFALSE;
            MFSUTIL_SetInvalid64 (&endTime);
            break;

        default:
            XDEBUG_ERR2_3("Invalid shrec status: %d for shrecId=%#x, dbConId=%d ",
                shrecData.shrecStatus,
                shrecId,
                dbConId);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }


    if (sysStatus == MSM_MFS_STATUS_OBJECT_NOT_FOUND)
    {
        XDEBUG_TRACE1_0("Setting vfile status to NOT_EXIST");
        pShrec_info->shrec_state = E_MSM_MFS_SHREC_STATE_NOT_EXIST;
        bContinue = XFALSE;
        MFSUTIL_SetInvalid64 (&endTime);
        sysStatus = MSM_MFS_STATUS_OK;
    }


    /* return the endTime only if the shrec is not corrupted
       or fully truncated, which means that bContinue = XTRUE
     */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (bContinue == XTRUE))
    {
        /* if BDL and not imported */
        if ((MFS_SHREC_TYPE_BDL == shrecData.shrecType) && (MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS != shrecData.shrecStatus))
        {
            MFSUTIL_SetInvalid64(&endTime); /* set end time invalid */
        }
        else
        {
            sysStatus = MFSUTIL_GetPhysicalEnd(dbConId, &shrecData, bStoreMdiIndex, &endTime, &endByte);
            XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_GetPhysicalEnd failed for dbConId=%d, shrecId=%#x", dbConId, shrecData.shrecId);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64_to_xint64_t(&endTime, &pShrec_info->shrec_end_position);

        XDEBUG_TRACE1_3("Shrec=%#x, dbConId=%d, return time=%s",
            shrecId, dbConId,
            MFS_UTIL_XI64ToChar(&endTime, buff1));
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_IsExist(SYSTEMLOCATOR_Handle        vfile_locator,
                                    bool                       *pIsExist)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               vfileId;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    XBOOL                               bXExist = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_IsExist");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    /* no need to acquire the semaphore here since there is no access to the
       data structure.
    */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed for vfileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed for vfileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_IsEntityExist (dbConId, vfileId, &bXExist);
        XDEBUG_IF_ERROR_3(sysStatus, "MFS_STORAGE_IsEntityExist failed (sysStatus=%d) for vfileId=%#x, dbConId=%d",
            sysStatus, vfileId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pIsExist = ( (bXExist == XTRUE) ? true : false );

        XDEBUG_TRACE1_3("vfileId=%#x, dbConId=%d, isExist=%d", vfileId, dbConId, *pIsExist);
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_VFile_GetInfo (SYSTEMLOCATOR_Handle            vfile_locator,
                                     MSM_MFS_VFILE_INFO             *pVfile_info)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               vfileId   = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId   = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_VFILE_DATA              vfileData;
    MFS_STORAGE_SHREC_DATA              shrecData;
    XI64                                vfileEndTime;
    XI64                                vfileEndBytes;
    XI64                                vfileDurationXi64;
    XI64                                vfileSizeXi64;
    XI64                                invalid64;
#ifdef MFS_XDEBUG
    MFS_HEX64                           buff1, buff2, buff3;
#endif
    XBOOL                               bContinue = XTRUE;
    XBOOL                               bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_GetInfo");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed for vfileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed for vfileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Starting for vfileId=%#x, dbConId=%d", vfileId, dbConId);

         /* Get the vfile data and print it */
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileId=%#x, dbConId=%d", vfileId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch (vfileData.vfileStatus)
        {
        case MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED:
        case MFS_STORAGE_ENTITY_STATUS_RECORDING:   /* Actually this state must never happen for vfile */
            pVfile_info->vfile_state = E_MSM_MFS_VFILE_STATE_NOT_AFFECTED;
            break;
        case MFS_STORAGE_ENTITY_STATUS_PARTIALLY_TRUNCATED:
            pVfile_info->vfile_state = E_MSM_MFS_VFILE_STATE_PARTIALLY_TRUNCATED;
            break;
        case MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED:
        case MFS_STORAGE_ENTITY_STATUS_CORRUPTED:
            pVfile_info->vfile_state = E_MSM_MFS_VFILE_STATE_CORRUPTED;

            /* if the vfile is corrupted/fully truncated, there is no
               need to return its start time and duration.
               So set bContinue to XFALSE.
             */
            bContinue = XFALSE;
            MFSUTIL_SetInvalid64 (&invalid64);
            XI64_to_xint64_t(&invalid64, &pVfile_info->vfile_start_time);
            XI64_to_xint64_t(&invalid64, &pVfile_info->vfile_duration);
            XI64_to_xint64_t(&invalid64, &pVfile_info->vfile_size_bytes);
            break;
        default:
            XDEBUG_ERR2_3("Invalid vfile Status: %d for vfileId=%#x, dbConId=%d ",
                vfileData.vfileStatus,
                vfileId, dbConId);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }
    if (sysStatus == MSM_MFS_STATUS_OBJECT_NOT_FOUND)
    {
        XDEBUG_TRACE1_0("Setting vfile status to NOT_EXIST");
        pVfile_info->vfile_state = E_MSM_MFS_VFILE_STATE_NOT_EXIST;
        bContinue = XFALSE;
        MFSUTIL_SetInvalid64 (&invalid64);
        XI64_to_xint64_t(&invalid64, &pVfile_info->vfile_start_time);
        XI64_to_xint64_t(&invalid64, &pVfile_info->vfile_duration);
        XI64_to_xint64_t(&invalid64, &pVfile_info->vfile_size_bytes);
        sysStatus = MSM_MFS_STATUS_OK;
    }


    /* update the vfile start in the vfile info struct
       from the vfile data
     */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (bContinue == XTRUE))
    {
        XI64_to_xint64_t(&vfileData.vfileMdiStartTime, &pVfile_info->vfile_start_time);

        /* If recording is not started for this vfile - set duration and size to 0 */
        if (MFSUTIL_IsInvalid64(vfileData.vfileMdiStartTime) == XTRUE)
        {
            XI64SetLong(&vfileDurationXi64, 0, 0U);
            XI64SetLong(&vfileSizeXi64, 0, 0U);
            bContinue = XFALSE;
        }
    }

    /* calculate the vfile duration and the vfile size from the end in vfileData
       unless the value is invalid. In this case use shrecEnd.  */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (bContinue == XTRUE))
    {
        XBOOL isEndTimeInvalid  = MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime);
        XBOOL isEndBytesInvalid = MFSUTIL_IsInvalid64(vfileData.vfileMdiEndBytes);

        if (!isEndTimeInvalid && !isEndBytesInvalid)
        {
            /* Everything is OK. */
            XI64Set(&vfileEndTime, &vfileData.vfileMdiEndTime);
            XI64Set(&vfileEndBytes, &vfileData.vfileMdiEndBytes);

            XI64Sub(&vfileDurationXi64, &vfileEndTime, &vfileData.vfileMdiStartTime);
            XI64Sub(&vfileSizeXi64, &vfileEndBytes, &vfileData.vfileMdiStartBytes);
        }
        else
        {
            sysStatus = MFS_STORAGE_GetShrecData(dbConId, vfileData.vfileShrecId, &shrecData);

            XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%d", vfileData.vfileShrecId, dbConId);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* if BDL and not imported - set zero duration/size */
                if ((MFS_SHREC_TYPE_BDL == shrecData.shrecType) && (MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS != shrecData.shrecStatus))
                {
                    XI64SetLong(&vfileDurationXi64, 0, 0U);
                    sysStatus = MFSUTIL_GetPhysicalEnd(dbConId, &shrecData, bStoreMdiIndex, NULL, &vfileEndBytes);

                    XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_GetPhysicalEnd failed for dbConId=%d, shrecId=%#x", dbConId, vfileData.vfileShrecId);
                }
                else
                {
                    sysStatus = MFSUTIL_GetPhysicalEnd(dbConId, &shrecData, bStoreMdiIndex, &vfileEndTime, &vfileEndBytes);

                    XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_GetPhysicalEnd failed for dbConId=%d, shrecId=%#x", dbConId, vfileData.vfileShrecId);

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        XI64Sub(&vfileDurationXi64, &vfileEndTime, &vfileData.vfileMdiStartTime);
                    }
                }

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    XI64Sub(&vfileSizeXi64, &vfileEndBytes, &vfileData.vfileMdiStartBytes);
                }
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64_to_xint64_t(&vfileDurationXi64, &pVfile_info->vfile_duration);
        XI64_to_xint64_t(&vfileSizeXi64, &pVfile_info->vfile_size_bytes);

        XDEBUG_TRACE1_6("VfileId=%#x, dbConId=%d, return state=%d, start time=%s, duration=%s, size in bytes=%s",
            vfileId, dbConId,
            pVfile_info->vfile_state,
            MFS_UTIL_XI64ToChar(&vfileData.vfileMdiStartTime, buff1),
            MFS_UTIL_XI64ToChar(&vfileDurationXi64, buff2),
            MFS_UTIL_XI64ToChar(&vfileSizeXi64, buff3));
    }


    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_VFile_ResetAllReferences(void)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    int                                 numAllVfiles;
    int                                 i;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_ResetAllReferences");

    XDEBUG_TRACE1_0("Starting");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    bResetAllRefCalled = XTRUE;

    /* EED TO DO WP 931:
       For the moment the assumption is that the recovery process is done for the primary disk only.
       There is a Wp for cleanup and recovery of external disk.
     */

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNumForRequest(dbConId, MFS_STORAGE_REQUEST_TYPE_ALL_VFILES, &numAllVfiles);

        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetNumForRequest (reqType=%d) failed for dbConId=%d",
            MFS_STORAGE_REQUEST_TYPE_ALL_VFILES, dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* check that the array of reference vfiles isn't already allocated*/
        if(arrVfilesRefLen != 0)
        {
            XDEBUG_WARN1_0(" array of reference vfiles is already allocated, free it and reallocate it !");

            /* Free allocated array */
            MFSMemFree ((void**)(&pArrVfilesRef));
            arrVfilesRefLen = 0;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (numAllVfiles > 0)
        {
            sysStatus = MFSMemAlloc ((XULONG)numAllVfiles * sizeof(MFS_STORAGE_REFERENCE_VFILE),
                (void**)(&pArrVfilesRef));
            XDEBUG_IF_ERROR_1(sysStatus, " failed to Allocate a buffer of %d vfile IDs", numAllVfiles);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* remember that we allocated it so we will know to free it afterwards */
                arrVfilesRefLen = numAllVfiles;
            }

            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_STORAGE_GetAllVfilesWithRef (dbConId, numAllVfiles,
                                                             pArrVfilesRef);
            }
            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                for(i=0; i<numAllVfiles; i++)
                {
                    pArrVfilesRef[i].referenceCount = 0;
                }
            }
        } else
        {
            XDEBUG_TRACE1_1("the ref array wasn't allocated since numAllVfiles = %d", numAllVfiles);
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_VFile_IncrementReference(SYSTEMLOCATOR_Handle          vfile_locator)
{
    SYSTEM_STATUS                sysStatus = MSM_MFS_STATUS_OK;
    int                          i;
    MFS_STORAGE_ENTITY_ID        vfileId;
    XBOOL                        bFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_IncrementReference");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (arrVfilesRefLen == 0)
        {
            XDEBUG_ERR2_0("Array of reference vfiles is not allocated !");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        else
        {
            sysStatus =  MFSUTIL_GetVfileIdByVfileLocator (vfile_locator,
                                                          &vfileId);

        XDEBUG_TRACE1_1("vfileId=%#x", vfileId);
    }

    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        for(i=0; ((i<arrVfilesRefLen) && (bFound == XFALSE)) ; i++)
        {
            if (pArrVfilesRef[i].vfileId == vfileId)
            {
                bFound = XTRUE;

                pArrVfilesRef[i].referenceCount ++;
                XDEBUG_TRACE1_2(" vfileId=%#x, refCount=%d",
                    vfileId,
                    pArrVfilesRef[i].referenceCount);
            }
        }
        if (bFound != XTRUE)
        {
            XDEBUG_ERR2_1 (" vfile (vfileId=%#x) wasn't found !",
                vfileId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_VFile_DeleteAllUnReferenced(void)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA              vfileData;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    int                                 i;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_DeleteAllUnReferenced");

    XDEBUG_TRACE1_0("Starting");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if ((arrVfilesRefLen == 0) && (bResetAllRefCalled == XFALSE))
        {
            XDEBUG_ERR2_0(" array of reference vfiles is not allocated !");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        else if ((arrVfilesRefLen == 0) && (bResetAllRefCalled == XTRUE))
        {
            XDEBUG_TRACE1_0(" the array of ref was not allocated because there is no vfile !");
            bResetAllRefCalled = XFALSE;
        }

        else
        {
            for(i=0; i<arrVfilesRefLen; i++)
            {
                if (pArrVfilesRef[i].referenceCount == 0)
                {
                    sysStatus = MFS_STORAGE_GetVfileData(dbConId, pArrVfilesRef[i].vfileId, &vfileData);
                    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileId=%#x, dbConId=%d",
                        pArrVfilesRef[i].vfileId, dbConId);

                    if(SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        sysStatus = MFS_HIGH_INTERNAL_DeleteVfile (dbConId, &vfileData);
                        XDEBUG_IF_ERROR_2(sysStatus, " MFS_HIGH_INTERNAL_DeleteVfile failed for vfileId=%#x, dbConId=%d",
                            vfileData.vfileId, dbConId);
                    }
                }
            }

            /* Free allocated array */
            bResetAllRefCalled = XFALSE;
            arrVfilesRefLen = 0;
            MFSMemFree ((void**)(&pArrVfilesRef));
        }
    }

    return(sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_DeleteAllCorrupted(void)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_DeleteAllCorrupted");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    /* no need to acquire the semaphore here since there is no access
       to the data structure.
     */

    XDEBUG_TRACE1_0("Starting");

    /* in order to remove all the corrupted vfiles,
       remove all the fully truncated vfiles first
       (since this is considered as a corrupted vfile by the client)
       and remove after that the corrupted vfiles.
     */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_DeleteAllVfilesByStatus (dbConId, MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED);

    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_DeleteAllVfilesByStatus (dbConId, MFS_STORAGE_ENTITY_STATUS_CORRUPTED);
    }

    /* check now if the vfile deletions caused shrecs to be marked "toBeDeleted",
       delete them and notify the clients.
     */
   if(SYSTEM_STATUS_IS_OK(sysStatus))
   {
       sysStatus = MFSREBOOT_HandlePendingDeleteShrec(dbConId);
       XDEBUG_IF_ERROR_1(sysStatus, " MFSREBOOT_HandlePendingDeleteShrec failed for dbConId=%d!", dbConId);
   }

   if(SYSTEM_STATUS_IS_OK(sysStatus))
   {
       sysStatus = MFS_STORAGE_DeleteAllShrecsByStatus (dbConId, MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED);
   }

   if(SYSTEM_STATUS_IS_OK(sysStatus))
   {
       sysStatus = MFS_STORAGE_DeleteAllShrecsByStatus (dbConId, MFS_STORAGE_ENTITY_STATUS_CORRUPTED);
   }

   return (sysStatus);
}


/*----------------------------------------------------------------------------*\
local functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_CheckShrecsValidity (MFS_STORAGE_DB_CONTEXT_ID           dbConId)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK; /*function status*/
    XBOOL                    bIsShrecDataAllocated = XFALSE;
    XBOOL                    bIsShrecWithDirAllocated = XFALSE;
    MFS_STORAGE_SHREC_DATA  *pShrecData = NULL;
    XBOOL                   *pShrecWithDir = NULL;
    int                      numShrecsToCheck = 0;
    int                      j;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CheckShrecsValidity");

    XDEBUG_TRACE1_0("Starts");

    /* Get all the shrecs to check and check it in loop. */
    sysStatus = MFS_STORAGE_GetNumForRequest(dbConId, MFS_STORAGE_REQUEST_TYPE_ALL_SHRECS,&numShrecsToCheck);

    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetNumForRequest (reqType=%d) failed, dbConId=%d ",
        MFS_STORAGE_REQUEST_TYPE_ALL_SHRECS, dbConId);

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (numShrecsToCheck > 0))
    {
        size_t structSize =  sizeof(MFS_STORAGE_SHREC_DATA);

        sysStatus = MFSMemAlloc ((XULONG)numShrecsToCheck * structSize, (void**)&pShrecData);

        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR1_1(" failed to Allocate a buffer of %d shrec data !", numShrecsToCheck);
        }
        else
        {
            /* remember that we allocated it so we will know to free it afterwards */
            bIsShrecDataAllocated = XTRUE;

            sysStatus = MFSMemAlloc (((XULONG)numShrecsToCheck * sizeof(XBOOL)),
                (void**)(&pShrecWithDir));

            if (!SYSTEM_STATUS_IS_OK(sysStatus))
            {
                XDEBUG_ERR1_1(" failed to Allocate a buffer of %d booleans !", numShrecsToCheck);
            }
            else
            {
                /* remember that we allocated it so we will know to free it afterwards */
                bIsShrecWithDirAllocated = XTRUE;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (numShrecsToCheck >0))
    {
        XDEBUG_TRACE3_0(" calls getShrecsToCheck");

        sysStatus = MFS_STORAGE_GetShrecsToCheck (dbConId, numShrecsToCheck, pShrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecsToCheck failed: numShrecsToCheck=%d !",
            numShrecsToCheck);
    }

    /* It was decided by SKY that legacy directories as well as fusion
        directories should be cleaned up.
       So to avoid deletion of all the legacy directories before migration
       the cleanup process is avoided if the MFS DB is empty
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus) && (numShrecsToCheck >0))
    {
        sysStatus = MFSREBOOT_DiskCleanup(dbConId, numShrecsToCheck, pShrecData,pShrecWithDir);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSREBOOT_DiskCleanup failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Check the shrecs one by one. */
        for (j=0; j<numShrecsToCheck; j++)
        {
            XDEBUG_TRACE3_1(" calls CheckShrec for shrec #%d", j);
            sysStatus = MFSREBOOT_CheckShrec (dbConId, pShrecData[j], pShrecWithDir[j]);
        }
    }

    /* Ask mfs_storage to mark all the vfiles which are wihtout shrec to corrupted */
    sysStatus = MFS_STORAGE_SetStatusVfilesWithoutShrec (dbConId, MFS_STORAGE_ENTITY_STATUS_CORRUPTED);
    XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_SetStatusVfilesWithoutShrec failed");

    /* if there was an allocation, free it*/
    if (bIsShrecDataAllocated == XTRUE)
    {
        /* Free allocated array */
        MFSMemFree ((void**)(&pShrecData));
    }

     /* if there was an allocation, free it*/
    if (bIsShrecWithDirAllocated == XTRUE)
    {
        /* Free allocated array */
        MFSMemFree ((void**)(&pShrecWithDir));
    }

    XDEBUG_TRACE1_0(" ends");

    return MSM_MFS_STATUS_OK;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_CheckShrec (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                           MFS_STORAGE_SHREC_DATA               shrecData,
                                           XBOOL                                isShrecWithDir)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                    bShrecTestValid = XTRUE;
    XBOOL                    bIsTimeInvalid = XFALSE;
    XBOOL                    bIsBytesInvalid = XFALSE;
    XBOOL                    bIsEndInvalid = XFALSE;
    XI64                     endTime;
    XI64                     endOffset;
    int                      numSegs;
    int                      numVfiles;
    MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData = NULL;
    XUCHAR                           dirPath[MFS_LOW_MAX_PATH_SIZE];
#ifdef MFS_XDEBUG
    MFS_HEX64                buff1, buff2;
#endif
    MFS_STORAGE_VFILE_DATA      arrVfilesData[MSM_MFS_MAX_VFILES_OF_SHREC];
    MFS_STORAGE_VFILE_DATA      *pArrVfileData = NULL;
    XBOOL                       bSegBuffAllocated = XFALSE;
    XBOOL                       bVfileBuffAllocated = XFALSE;
    bool isCorrupted = false;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CheckShrec");

    XDEBUG_TRACE1_0(" starts");

    XI64Set(&endTime, &shrecData.shrecMdiEndTime);
    XI64Set(&endOffset, &shrecData.shrecMdiEndBytes);

    /* first of all, check if the shrec is already marked as
    fully truncated or corrupted. In those cases, just mark its
    vfiles as well (it should be already done) and do nothing else.
    */
    if ((shrecData.shrecStatus == MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED)
        || (shrecData.shrecStatus == MFS_STORAGE_ENTITY_STATUS_CORRUPTED))
    {
        XDEBUG_TRACE1_3("shrecId=%#x, dbConId=%d, is already marked as problematic, status=%d",
            shrecData.shrecId, dbConId,
            shrecData.shrecStatus);

        sysStatus = MFS_STORAGE_SetStatusShrecVfiles (dbConId, shrecData.shrecId, shrecData.shrecStatus);
        XDEBUG_IF_ERROR_3(sysStatus, "MFS_STORAGE_SetStatusShrecVfiles(%d) failed for shrecId=%#x, dbConId=%d",
            shrecData.shrecStatus, shrecData.shrecId, dbConId);
    }
    else
    {
        if (isShrecWithDir == XTRUE)
        {
            /* if the directory exists, get it. */
            sysStatus =  MFSUTIL_GetDirPathFromDBPath (dbConId, shrecData.pfilePath,(XCHAR*)dirPath);

            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetDirPathFromDBPath failed for path=%s, dbConId=%d",
                shrecData.pfilePath, dbConId);
        }
        else
        {
            /* if the directory doesn't exist, mark the shrec and all its vfiles corrupted */
            bShrecTestValid = XFALSE;
            XDEBUG_ERR2_2(" dbConId=%d, shrec Id=%#x doesn't have a directory! Mark it corrupted.",
                dbConId, shrecData.shrecId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_GetShrecVfiles (dbConId,
                                            shrecData.shrecId,
                                            MSM_MFS_MAX_VFILES_OF_SHREC,
                                            arrVfilesData,
                                            &numVfiles,
                                            &pArrVfileData,
                                            &bVfileBuffAllocated);

            XDEBUG_IF_ERROR_3(sysStatus, " MFS_STORAGE_GetShrecVfiles failed: dbConId=%d, shrecId=%#x, numVfiles=%d !",
                dbConId,
                shrecData.shrecId,
                numVfiles);

            /* check that the shrec has at least one vfile. If not, mark it corrupted */
            if (SYSTEM_STATUS_IS_OK(sysStatus) && (0 == numVfiles))
            {
                bShrecTestValid = XFALSE;
            }
        }


        if (SYSTEM_STATUS_IS_OK(sysStatus) && (bShrecTestValid == XTRUE))
        {
            /* get the shrec segment in order to check their validity */
            sysStatus = MFS_STORAGE_GetSegmentsOfShrecOrderedByTime(
                dbConId, shrecData.shrecId, 0, NULL, &numSegs, &pShrecSegData, &bSegBuffAllocated);

            XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetSegmentsOfShrecOrderedByTime failed for shrecId=%#x, dbConId=%d",
                shrecData.shrecId, dbConId);

            if ( SYSTEM_STATUS_IS_OK(sysStatus) && (numSegs == 0))
            {
                bShrecTestValid = XFALSE;
                XDEBUG_ERR2_2("shrec (id=%#x, dbConId=%d) has no segments. mark it corrupted",
                    shrecData.shrecId, dbConId);
            }
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (bShrecTestValid == XTRUE)
            && (shrecData.shrecType != MFS_SHREC_TYPE_PDL)
            && (shrecData.shrecType != MFS_SHREC_TYPE_BDL)
            && (shrecData.shrecType != MFS_SHREC_TYPE_SSDL)
            && (shrecData.shrecType != MFS_SHREC_TYPE_STREAM_ONLY))
        {
            sysStatus = MFSREBOOT_CheckSegmentCorruption (dbConId, shrecData, pShrecSegData, numSegs, &bShrecTestValid);

            XDEBUG_IF_ERROR_2(sysStatus, " MFSREBOOT_CheckSegmentCorruption failed for shrec Id=%d, dbConId=%d !",
                shrecData.shrecId, dbConId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (bShrecTestValid == XTRUE))
        {
            switch (shrecData.shrecType)
            {
            case MFS_SHREC_TYPE_PDL:
                XDEBUG_TRACE3_2("calls CheckShrecImportStatus for shrec #%d, dbConId=%d", shrecData.shrecId, dbConId);
                sysStatus = MFSREBOOT_CheckShrecImportStatus (dbConId, shrecData, (XCHAR *)dirPath, &endTime, &endOffset);
                XDEBUG_IF_ERROR_2(sysStatus, "MFSREBOOT_CheckShrecImportStatus failed for shrec Id=%d, dbConId=%d!",
                    shrecData.shrecId, dbConId);
                break;

            case MFS_SHREC_TYPE_REGULAR:
            case MFS_SHREC_TYPE_LEGACY:
            /* if the shrec wasn't already identified as corrupted,
                * check if there is a valid end time in the DB for this shrec */

                bIsTimeInvalid = MFSUTIL_IsInvalid64(shrecData.shrecMdiEndTime);
                bIsBytesInvalid = MFSUTIL_IsInvalid64(shrecData.shrecMdiEndBytes);

                /* if the shrec end is invalid, it means that the shrec was in an
                open state before the reboot.
                In this case, check the shrec files, its vfiles and call PFM in order to
                synchronize the entire MSM for this shrec.
                */
                if((bIsTimeInvalid == XTRUE) || (bIsBytesInvalid == XTRUE))
                {
                /* If one of them is invalid but not both of them, it's an
                * error but take into account that both of them are invalid.
                    */
                    bIsEndInvalid = XTRUE;

                    if (!((bIsTimeInvalid == XTRUE) && (bIsBytesInvalid == XTRUE)))
                    {
                        XDEBUG_WARN1_4("shrec Id=%#x, dbConId=%d, end time = %s, end bytes = %s",
                            shrecData.shrecId, dbConId,
                            MFS_UTIL_XI64ToChar(&shrecData.shrecMdiEndTime, buff1),
                            MFS_UTIL_XI64ToChar(&shrecData.shrecMdiEndBytes, buff2));
                    }

                    /* Check if this is a legacy shrec. In this case this is an error since
                        a legacy shrec should always have a valid end offset.
                     */
                    if(shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
                    {
                        XDEBUG_ERR2_3("Legacy shrec Id=%#x should have valid end: end time = %s, end bytes = %s",
                            shrecData.shrecId,
                            MFS_UTIL_XI64ToChar(&shrecData.shrecMdiEndTime, buff1),
                            MFS_UTIL_XI64ToChar(&shrecData.shrecMdiEndBytes, buff2));

                        bShrecTestValid = XFALSE;
                    }
                }

                break;

            case MFS_SHREC_TYPE_BDL:
                XDEBUG_TRACE3_2("call CheckShrecImportStatus for shrec #%d, dbConId=%d", shrecData.shrecId, dbConId);
                sysStatus = MFSREBOOT_CheckShrecImportStatus (dbConId, shrecData, (XCHAR *)dirPath, &endTime, &endOffset);
                XDEBUG_IF_ERROR_2(sysStatus, "MFSREBOOT_CheckShrecImportStatus failed for shrec Id=%d, dbConId=%d!",
                    shrecData.shrecId, dbConId);

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    XDEBUG_TRACE3_2("MFSREBOOT_CheckAcqStatus for shrec #%d, dbConId=%d", shrecData.shrecId, dbConId);
                    sysStatus = MFSREBOOT_CheckAcqStatus(dbConId, &shrecData, (XCHAR*)dirPath, &isCorrupted);
                    XDEBUG_IF_ERROR_2(sysStatus, "MFSREBOOT_CheckAcqStatus failed for shrec Id=%d, dbConId=%d!",
                        shrecData.shrecId, dbConId);

                    if (SYSTEM_STATUS_IS_OK(sysStatus) && (true == isCorrupted))
                    {
                        /* set shrec as bad/invalid to set shrec and all vfiles as corrupted */
                        bShrecTestValid = XFALSE;
                    }
                }
                break;

             case MFS_SHREC_TYPE_SSDL:
                XDEBUG_TRACE3_2("MFS_SHREC_TYPE_SSDL shrec #%d, dbConId=%d", shrecData.shrecId, dbConId);
                break;

             case MFS_SHREC_TYPE_STREAM_ONLY:
                 XDEBUG_TRACE1_2("MFS_SHREC_TYPE_STREAM_ONLY shrec #%d, dbConId=%d", shrecData.shrecId, dbConId);
                 break;

             default:
                bShrecTestValid = XFALSE;
                XDEBUG_ERR2_1("Invalid shrec type %d", shrecData.shrecType);
                break;
            }
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (bShrecTestValid == XTRUE))
        {
            XDEBUG_TRACE3_0(" calls CheckShrecVfiles ");
            /* now that the shrec data was checked and is valid, check its vfile data. */
            sysStatus = MFSREBOOT_CheckShrecVfiles (dbConId,
                                                    shrecData,
                                                    pArrVfileData,
                                                    numVfiles,
                                                    endTime, endOffset);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSREBOOT_CheckShrecVfiles failed for shrecId=%#x, dbConId=%d",
                shrecData.shrecId, dbConId);

            /* if it's a regular shrec and was in an open state before the reboot, the whole MSM
            should be synchronized.
            */
            if (   SYSTEM_STATUS_IS_OK(sysStatus)
                && (shrecData.shrecType == MFS_SHREC_TYPE_REGULAR)
                && ((bIsEndInvalid == XTRUE) || (shrecData.shrecStatus == MFS_STORAGE_ENTITY_STATUS_RECORDING)))
            {
                sysStatus = MFSREBOOT_CleanupOpenShrec (dbConId, &shrecData, dirPath);
            }

            /* if it's a PDL/BDL shrec and the endTime and endOffset are different
            than the actual shrec end in the DB, update the DB.
            */
            if ((shrecData.shrecType == MFS_SHREC_TYPE_PDL) || (shrecData.shrecType == MFS_SHREC_TYPE_BDL))
            {
                if (!XI64Equal(&endTime, &shrecData.shrecMdiEndTime))
                {
                    sysStatus = MFSUTIL_SetShrecEnd(dbConId, shrecData.shrecId, &endTime, &endOffset);
                    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_SetShrecEnd failed for shrecId=%d",
                        shrecData.shrecId);
                }
            }
        }

        /* Check if check for new GC holes is needed */
        if (   SYSTEM_STATUS_IS_OK(sysStatus)
            && (bShrecTestValid == XTRUE)
            && (shrecData.shrecType != MFS_SHREC_TYPE_LEGACY))
        {
            sysStatus = MFSREBOOT_CheckShrecGarbageCollection(dbConId,&shrecData, pShrecSegData, numSegs);
            XDEBUG_IF_ERROR_2(sysStatus, "CheckShrecGarbageCollection failed for shrecId=%#x, dbConId=%d",
                shrecData.shrecId, dbConId);
        }

        /* if the shrec was declared invalid, handle it to mark it as corrupted. */
        if(bShrecTestValid == XFALSE)
        {
            sysStatus = MFSREBOOT_HandleCorruptedShrec (dbConId, shrecData.shrecId, (XCHAR *)dirPath, isShrecWithDir);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSREBOOT_HandleCorruptedShrec failed for shrecId=%#x, dbConId=%d",
                shrecData.shrecId, dbConId);
        }
    }

    /* if there was an allocation, free it*/
    if (bSegBuffAllocated == XTRUE)
    {
        MFSMemFree ((void**)(&pShrecSegData));
    }

    if (bVfileBuffAllocated == XTRUE)
    {
        MFSMemFree ((void**)(&pArrVfileData));
    }

    XDEBUG_TRACE1_0(" ends");

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_CheckShrecImportStatus (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                                      MFS_STORAGE_SHREC_DATA            shrecData,
                                                      const  XCHAR                     *pDirPath,
                                                      XI64                             *pEndTime,
                                                      XI64                             *pEndOffset)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    META_STATUS              metaStatus;
    XI64                     defaultShrecEnd;
    MFS_LOW_POSITION         endPosition;
    XBOOL                    bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CheckShrecImportStatus");
    XDEBUG_TRACE1_0(" starts");

    /* initialise the default end for the shrec type - should match what is in MFSHI_Shrec_Create() */
    if (MFS_SHREC_TYPE_BDL == shrecData.shrecType)
    {
        MFSUTIL_SetInvalid64(&defaultShrecEnd);
    }
    else
    {
        XI64SetLong(&defaultShrecEnd, 0, 0U);
    }

    switch (shrecData.shrecStatus)
    {
    case MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED:
    case MFS_STORAGE_ENTITY_STATUS_IMPORT_FAILED:
    case MFS_STORAGE_ENTITY_STATUS_IMPORT_ABORTED:
        XI64Set(pEndTime, &defaultShrecEnd);
        XI64Set(pEndOffset, &defaultShrecEnd);
        break;

    case MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS:

        if (MFS_SHREC_TYPE_BDL != shrecData.shrecType) /* only update ends for PDL not BDL. */
        {
            /* in the case that the end shrec is a invalid value in the DB, set it to the actual one.
               no need to handle the case that the endTime is valid, because the endTime an endOffset were
               already set to the end value of the DB in the function checkShrec which called the current
               function.
             */
            if (XTRUE == MFSUTIL_IsInvalid64(shrecData.shrecMdiEndTime))
            {
                sysStatus = MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition(dbConId, &shrecData, bStoreMdiIndex, &endPosition, XTRUE);
                XDEBUG_IF_ERROR_2(sysStatus, "GetMdiCurrentRecordPosition failed for shrecId=%#x, dbConId=%d",
                        shrecData.shrecId, dbConId);

                XI64Set(pEndTime, &endPosition.time64);
                XI64Set(pEndOffset, &endPosition.offset);
            }
        }

        break;

    case MFS_STORAGE_ENTITY_STATUS_IMPORT_RUNNING:
        /* In this case, change the status to not started and delete all the post processed files. */
        sysStatus = MFSUTIL_SetShrecStatus(dbConId, shrecData.shrecId, MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetShrecData failed for shrec %#x, dbConId=%d",
            shrecData.shrecId, dbConId);

        XI64Set(pEndTime, &defaultShrecEnd);
        XI64Set(pEndOffset, &defaultShrecEnd);

        metaStatus = MetaMfsDeleteMDIPFiles((META_FILE_DIR)pDirPath);
        if (metaStatus != META_SUCCESS)
        {
            XDEBUG_ERR2_2("Failed to delete MDI files (dirPath=%s), status=%d", pDirPath, metaStatus);
        }
        else
        {
            XDEBUG_TRACE1_1("MDI Files deleted for dirPath=%s", pDirPath);
        }

        break;

    default:
        XDEBUG_ERR2_3("Invalid shrec status: %d for shrecId=%#x, dbConId=%d ",
            shrecData.shrecStatus,
            shrecData.shrecId,
            dbConId);
        sysStatus = MSM_MFS_STATUS_ERROR;
        break;
    }

    XDEBUG_TRACE1_0(" ends");

    return (sysStatus);
}


/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_CleanupOpenShrec (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_SHREC_DATA            *pShrecData,
                                                 const XUCHAR                      *pDirPath)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    SYSTEM_STATUS            createLocStatus = MSM_MFS_STATUS_OK;
    XTVFSSTATUS              fsStatus;
    XUCHAR                   truncResult;
    SYSTEMLOCATOR_Handle     shrecLocatorHandle;
    XI64                     safetyFactorTime;
    XI64                     endBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CleanupOpenShrec");

    XDEBUG_TRACE1_2(" starts for shrecId=%#x, dbConId=%d", pShrecData->shrecId, dbConId);

    sysStatus = MFSUTIL_CreateShrecLocator(dbConId, pShrecData->shrecId, &shrecLocatorHandle);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_CreateShrecLocator failed for shrecID=%#x",
                    pShrecData->shrecId);

    createLocStatus = sysStatus;

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* when the function come back, check if the result is
           fully truncated or not. Check also if the shrec status was
           already updated, it could be done by the function MFS_LOW_MGMT_Truncate
           if it was called. See Yonatan's sequence.
        */
        XI64SetLong(&safetyFactorTime, 0, 0U);
        MFSUTIL_SetInvalid64 (&endBytes);

        sysStatus = PFM_RebootCleanup(shrecLocatorHandle,
                                      &safetyFactorTime,
                                      &endBytes,
                                      &truncResult);
    }

    XDEBUG_TRACE3_0(" PFM_RebootCleanup returned");
    /* if the truncation is full, update the shrec and its vfiles
       since the function MFS_LOW_MGMT_Truncate was probably not called.
       Furthermore, remove the whole directory since it will be deleted
       later by the client.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (truncResult == E_PFM_TRUNCATION_FULL)
        {
            sysStatus = MFSUTIL_SetShrecStatus(dbConId, pShrecData->shrecId, MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecStatus failed");

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_STORAGE_SetStatusShrecVfiles (dbConId, pShrecData->shrecId, MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED);
                XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_SetStatusShrecVfiles failed for shrecId %#x, dbConId=%d",
                    pShrecData->shrecId, dbConId);

            }

            if ((fsStatus = XTVFS_RmDir((char*)pDirPath)) != XTVFS_SUCCEED)
            {
                XDEBUG_ERR2_2("failed to remove dir %s, status=%d", pDirPath, fsStatus);
            }
        }
    }

    /* Retrieve updated shrec data after truncation */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, pShrecData->shrecId, pShrecData);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_GetShrecData failed");
    }

    /* if the shrec status is still RECORDING then must reset it to NOT_AFFECTED */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (pShrecData->shrecStatus == MFS_STORAGE_ENTITY_STATUS_RECORDING))
    {
        sysStatus = MFSUTIL_SetShrecStatus(dbConId, pShrecData->shrecId, MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecStatus failed");
    }

    if (SYSTEM_STATUS_IS_OK(createLocStatus))
    {
        sysStatus = SYSTEMLOCATOR_Delete(shrecLocatorHandle);
        XDEBUG_IF_ERROR_1(sysStatus, " SYSTEMLOCATOR_Delete failed for shrecLoc %d !",
            shrecLocatorHandle);
    }

    XDEBUG_TRACE1_0(" ends");

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_CheckShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_SHREC_DATA             shrecData,
                                                 MFS_STORAGE_VFILE_DATA             *pArrVfileData,
                                                 int                                numVfiles,
                                                 XI64                               endShrecTime,
                                                 XI64                               endShrecOffset)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_PROP_DATA       aPropData[2];
    int                         propArrLen;
    XBOOL                       bIsAllocated = XFALSE;
    XBOOL                       bVfileTestValid = XTRUE;
    XBOOL                       bIsTimeInvalid;
    XBOOL                       bIsBytesInvalid;
    XBOOL                       bIsShrecTimeInvalid;
    XBOOL                       bIsShrecOffsetInvalid;
    int                         bIsVfileEndTimeGreaterThanStart;
    int                         bIsVfileEndBytesGreaterThanStart;
    bool                        isVfileEndInsideShrec;
    bool                        isVfileBytesEndInsideShrecOffset;

#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1, buff2, buff3, buff4;
#endif
    int                         i;
    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CheckShrecVfiles");

    XDEBUG_TRACE1_0(" starts");

    if (NULL != pArrVfileData)
    {
        /* perfrom a sanity check on all the vfiles */
        for (i=0; i<numVfiles; i++)
        {
            bIsTimeInvalid = MFSUTIL_IsInvalid64(pArrVfileData[i].vfileMdiStartTime);
            bIsBytesInvalid = MFSUTIL_IsInvalid64(pArrVfileData[i].vfileMdiStartBytes);

            bVfileTestValid = XTRUE;
            sysStatus = MSM_MFS_STATUS_OK;

            /* if the vfile is already marked as fully truncated or
               corrupted, do nothing.
            */
            if (   (pArrVfileData[i].vfileStatus == MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED)
                || (pArrVfileData[i].vfileStatus == MFS_STORAGE_ENTITY_STATUS_CORRUPTED))
            {
                XDEBUG_TRACE1_3("vfile Id=%#x, dbConId=%d, is already marked as problematic status=%d",
                                pArrVfileData[i].vfileId,
                                dbConId,
                                pArrVfileData[i].vfileStatus);
            }
            /* check if the vstart is valid. If not mark the vfile as corrupted */
            else if ((bIsTimeInvalid == XTRUE) || (bIsBytesInvalid == XTRUE))
            {
                XDEBUG_ERR2_4("vfile Id=%#x, dbConId=%d, start time = %s, start bytes = %s. Mark it corrupted !",
                                    pArrVfileData[i].vfileId,
                                    dbConId,
                                    MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiStartTime, buff1),
                                    MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiStartBytes, buff2));

                bVfileTestValid = XFALSE;
            }
            else
            {
                /* for a PDL/BDL/SSDL shrec, always set the end time and bytes to the vfile if the end
                   is different than the actual one.
                */
                if ((shrecData.shrecType == MFS_SHREC_TYPE_PDL) ||
                    (shrecData.shrecType == MFS_SHREC_TYPE_BDL) ||
                    (shrecData.shrecType == MFS_SHREC_TYPE_SSDL)||
                    (shrecData.shrecType == MFS_SHREC_TYPE_STREAM_ONLY))
                {
                    if (!XI64Equal(&endShrecTime, &pArrVfileData[i].vfileMdiEndTime))
                    {
                        sysStatus = MFSUTIL_SetVfileEnd(dbConId, pArrVfileData[i].vfileId,
                                &endShrecTime, &endShrecOffset);
                        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetVfileEnd failed");

                        if (XFALSE == MFSUTIL_IsInvalid64(endShrecTime)) /* if end not invalid check start */
                        {
                            /* The start should be always less or equal to the end. */
                            if (XI64GR(&pArrVfileData[i].vfileMdiStartTime, &endShrecTime))
                            {
                                XDEBUG_ERR2_4("vfile Id=%#x, dbConId=%d, start time = %s, endShrecTime = %s. Mark it corrupted !",
                                        pArrVfileData[i].vfileId,
                                        dbConId,
                                        MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiStartTime, buff1),
                                        MFS_UTIL_XI64ToChar(&endShrecTime, buff2));

                                bVfileTestValid = XFALSE;
                            }
                        }
                    }
                }
                else
                {
                    bIsVfileEndTimeGreaterThanStart = XI64GR(&pArrVfileData[i].vfileMdiEndTime, &pArrVfileData[i].vfileMdiStartTime);
                    bIsVfileEndBytesGreaterThanStart = XI64GR(&pArrVfileData[i].vfileMdiEndBytes, &pArrVfileData[i].vfileMdiStartBytes);

                    /* check if vEnd = invalid. In this case update it with the
                   shrecEnd value. If the shrecEnd is also invalid, there will be
                   a truncate which will update the end, so do nothing for the moment.
                    */
                    bIsTimeInvalid = MFSUTIL_IsInvalid64(pArrVfileData[i].vfileMdiEndTime);
                    bIsBytesInvalid = MFSUTIL_IsInvalid64(pArrVfileData[i].vfileMdiEndBytes);

                    if ((bIsTimeInvalid == XTRUE) || (bIsBytesInvalid == XTRUE))
                    {
                        bIsShrecTimeInvalid = MFSUTIL_IsInvalid64(endShrecTime);
                        bIsShrecOffsetInvalid = MFSUTIL_IsInvalid64(endShrecOffset);

                        if (!((bIsTimeInvalid == XTRUE) && (bIsBytesInvalid == XTRUE)))
                        {
                            XDEBUG_WARN1_4("vfile Id=%#x, dbConId=%d, end time = %s, end bytes = %s",
                                        pArrVfileData[i].vfileId,
                                        dbConId,
                                        MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndTime, buff1),
                                        MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndBytes, buff2));
                        }

                        /* update the vfile end with the shrec end if the shrec end is a valid
                           value. If not do nothing there will be a truncate later which will
                           update the vend also.
                        */
                        if(!bIsShrecTimeInvalid && !bIsShrecOffsetInvalid)
                        {
                            sysStatus = MFSUTIL_SetVfileEnd(dbConId, pArrVfileData[i].vfileId,
                                &endShrecTime, &endShrecOffset);
                            XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetVfileEnd failed");
                        }

                        /* In the case of a legacy shrec, the vfile end should always be valid. */
                        if(shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
                        {
                            XDEBUG_ERR2_3(" Vfile(Id=%#x) is corrupted, legacy should always have a valid end: endT=%s, endB=%s !",
                                    pArrVfileData[i].vfileId,
                                    MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndTime, buff1),
                                    MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndBytes, buff2));

                            bVfileTestValid = XFALSE;
                        }

                    }

                    /* In the case that vfile end is a valid value, check that vfile end <= shrec end.
                       Otherwise, set vfile end to shrec end if this is a regular shrec since it could
                       be because a power failure during a truncation operation after that the shrec was
                       truncated but before the truncation of the vfile. However in the case of a legacy
                       shrec if it occurs this is a corruption.
                     */
                    else
                    {
                        isVfileEndInsideShrec = XI64GR(&pArrVfileData[i].vfileMdiEndTime, &endShrecTime);
                        isVfileBytesEndInsideShrecOffset = XI64GR(&pArrVfileData[i].vfileMdiEndBytes, &endShrecOffset);

                        if( isVfileEndInsideShrec || isVfileBytesEndInsideShrecOffset)
                        {
                            if(shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
                            {
                                XDEBUG_ERR2_5("Vfile(Id=%#x) is corrupted: vend > shrec end: vEndT=%s, vEndB=%s, sEndT=%s, sEndB=%s !",
                                        pArrVfileData[i].vfileId,
                                        MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndTime, buff1),
                                        MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndBytes, buff2),
                                        MFS_UTIL_XI64ToChar(&endShrecTime, buff2),
                                        MFS_UTIL_XI64ToChar(&endShrecOffset, buff2));

                                bVfileTestValid = XFALSE;
                            }
                            /* Regular shrec (not PDL/BDL/SSDL or Legacy) */
                            else
                            {
                                sysStatus = MFSUTIL_SetVfileEnd(dbConId, pArrVfileData[i].vfileId,
                                    &endShrecTime, &endShrecOffset);
                                XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetVfileEnd failed");
                            }

                        }
                    }

                    /* check that vend is greater than vstart. Otherwise mark the vfile as corrupted. */


                    if ( !bIsVfileEndTimeGreaterThanStart || !bIsVfileEndBytesGreaterThanStart )
                    {
                        bVfileTestValid = XFALSE;

                        XDEBUG_ERR2_6("vfile Id=%#x, dbConId=%d, startTime=%s, startBytes=%s, EndTime=%s, EndBytes=%s. Mark it corrupted !",
                            pArrVfileData[i].vfileId,
                            dbConId,
                            MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiStartTime, buff1),
                            MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiStartBytes, buff2),
                            MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndTime, buff3),
                            MFS_UTIL_XI64ToChar(&pArrVfileData[i].vfileMdiEndBytes, buff4));
                    }
                }
            }

            if (bVfileTestValid == XFALSE)
            {
                propArrLen = 1;

                aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_VFILE_STATUS;
                aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XULONG;
                aPropData[0].propValue.xulongVal = (XULONG)MFS_STORAGE_ENTITY_STATUS_CORRUPTED;

                sysStatus = MFS_STORAGE_SetProperties(dbConId, pArrVfileData[i].vfileId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
                    aPropData,
                    propArrLen);
                XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_SetProperties failed to set the status for vfileID %#x, dbConId=%d !",
                    pArrVfileData[i].vfileId,
                    dbConId);
            }
        }
    }

     /* if there was an allocation, free it*/
    if (bIsAllocated == XTRUE)
    {
        /* Free allocated array */
        MFSMemFree ((void**)(&pArrVfileData));
    }

    XDEBUG_TRACE1_0(" ends");
    return (sysStatus);
}


/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_HandlePendingDeleteShrec(MFS_STORAGE_DB_CONTEXT_ID           dbConId)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;  /*function status*/
    int                                 numShrecsToBeDeleted;
    MFS_STORAGE_SHREC_TO_DELETE_INFO    aShrecInfo[MFS_REBOOT_MAX_SHRECS_TO_BE_DELETED];
    MFS_STORAGE_SHREC_TO_DELETE_INFO   *pShrecInfo;
    XBOOL                               bIsAllocated;
    int                                 j;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_HandlePendingDeleteShrec");
    XDEBUG_TRACE1_0(" Starts");

    bIsAllocated = XFALSE;

    /* Delete all shrecs that have no vfiles */

    /* First see how many such shrecs there are to allocate array to get the
    list of shrecs to be deleted */
    sysStatus = MFS_STORAGE_GetNumForRequest(dbConId, MFS_STORAGE_REQUEST_TYPE_SHRECS_TO_DELETE,
        &numShrecsToBeDeleted);


    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetNumForRequest (reqType=%d) failed, dbConId=%d",
        MFS_STORAGE_REQUEST_TYPE_SHRECS_TO_DELETE, dbConId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* allocate memory if array is not enough */
        if ( numShrecsToBeDeleted > MFS_REBOOT_MAX_SHRECS_TO_BE_DELETED)
        {
            sysStatus = MFSMemAlloc((XULONG)numShrecsToBeDeleted * sizeof(MFS_STORAGE_SHREC_TO_DELETE_INFO),
                (void**)(&pShrecInfo));
            XDEBUG_IF_ERROR_1(sysStatus, " failed to Allocate a buffer of %d shrec info !", numShrecsToBeDeleted);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* remember that we allocated it so we will know to free it afterwards */
                bIsAllocated = XTRUE;
            }
        }
        else
        {
            pShrecInfo = aShrecInfo;
        }
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* only delete shrecs if there are shrecs to delete */
        if (numShrecsToBeDeleted >0)
        {
            sysStatus = MFS_STORAGE_GetShrecsToBeDeleted(dbConId,
                                                         &numShrecsToBeDeleted,
                                                         pShrecInfo);
            XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetShrecsToBeDeleted failed, dbConId=%d !", dbConId);
        }
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Go one by one and delete the files of the shrec */
        for (j=0; j<numShrecsToBeDeleted; j++)
        {
            sysStatus = MFSREBOOT_ForceDeleteShrec (dbConId, pShrecInfo[j].shrecId);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSREBOOT_ForceDeleteShrec failed");
        }
        sysStatus = MSM_MFS_STATUS_OK;
    }
    /* NOTE: The above deletes all shrecs whose last vfiles has been deleted.
    Should we delete here the shrecs which never had any vfile created? */

    /* if there was an allocation, free it*/
    if (bIsAllocated == XTRUE)
    {
        /* Free allocated array */
        MFSMemFree ((void**)(&pShrecInfo));
    }
    /* TBD - what if some of the deletions above were unsuccessful?
    should we keep this info before we free it*/

    XDEBUG_TRACE1_0(" Ends");
    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_ForceDeleteShrec (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                 MFS_STORAGE_ENTITY_ID              shrecId)
{
    SYSTEM_STATUS               status = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_ForceDeleteShrec");
    XDEBUG_TRACE1_2("Starts shrecId=%#x, dbConId=%d", shrecId, dbConId);

    status = MFS_HIGH_INTERNAL_DeleteShrecRowAndFiles (dbConId, shrecId);

    return status;
}

/*===========================================================================*/
/* checks name against valid recording directory name pattern.
   valid: S<number> in Fusion, R<number> & RB<number> in legacy. */
static bool IsRecordingDirName(const char* name)
{
    const char *pos = name;
    bool is_match = false;
    /* bool valid_prefix = false; */

    if (NULL != pos)
    {
        if (*pos == 'S')
        {
            pos++;
        }
        if (*pos == 'R')
        {
            pos++;
            if (*pos == 'B')
            {
                pos++;
                if (*pos == 'S')
                {
                    pos++;
                }
            }
        }

        is_match = true;
        do {
            if (!(((*pos >= '0') && (*pos <= '9'))
                 || ((*pos >= 'a') && (*pos <= 'f'))
                 || ((*pos >= 'A') && (*pos <= 'F'))))
            {
                is_match = false;
                break;
            }
            pos++;
        } while (*pos != '\0');
    }

    return (is_match);
}

/*===========================================================================*/

static SYSTEM_STATUS MFSREBOOT_DiskCleanup (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            int                                 numShrecs,
                                            const MFS_STORAGE_SHREC_DATA       *pShrecData,
                                            XBOOL                              *pShrecWithDir)
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_DiskCleanup");
#if 0
    char                            dir[MFS_LOW_MAX_PATH_SIZE];
    char                            parentDir[MFS_LOW_MAX_PATH_SIZE];
    XTVFSSTATUS                     xtvfsStatus;
    xtvfsStatusObject               statobj;
    int                             i, shrecIndex=0;
    XBOOL                           shrecFound;
    SYSTEMCOMMON_DEVICE_HANDLE      deviceHandle;

    Nboolean           isDir;
    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_DiskCleanup");
    XDEBUG_TRACE1_0("Starting");

    if ((numShrecs == 0) || (pShrecData == NULL))
    {
        XDEBUG_WARN2_0("No shrecs in DB");
        numShrecs = 0;
    }

    /* initialize the whole array of shrecWithDir. */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        for (i=0; i<numShrecs; i++)
        {
            pShrecWithDir[i] = XFALSE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_DISKMAN_GetDeviceHandleByDbConId(dbConId, &deviceHandle);
        XDEBUG_IF_ERROR_1(status, "MFS_DISKMAN_GetDeviceHandleByDbConId failed for dbConId=%d",dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_DISKMAN_GetMountPoint(deviceHandle, (uint8_t *)MFS_DEFAULT_REC_PARTITION, (uint8_t *)parentDir, MFS_LOW_MAX_PATH_SIZE);
        XDEBUG_IF_ERROR_2(status, "MFS_DISKMAN_GetMountPoint failed for RECORDING of deviceHandle=%d, dbConId=%d ",
            deviceHandle, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status) && (numShrecs > 0))
    {
        /* Calls qSort in order to sort the array of shrecs */
        status = SYSTEMUTIL_LIBC_qSort ((void*)pShrecData,
                                       (uint32_t)numShrecs,
                                       sizeof(MFS_STORAGE_SHREC_DATA),
                                       MFSREBOOT_ShrecCompare);

        XDEBUG_IF_ERROR_0(status, "SYSTEMUTIL_LIBC_qSort failed! ");
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Check all the directories one by one by using the binary search function in order to know
           which one appears in the DB and which one doesn't.
        */
        (void) snprintf(dir, MFS_LOW_MAX_PATH_SIZE, "%s/*", parentDir);

        xtvfsStatus = XTVFS_GFirst( &statobj, dir);

        while(xtvfsStatus == XTVFS_SUCCEED)
        {
            XDEBUG_TRACE1_2("FileName=%s, longName=%s", statobj.filename, statobj.lfname);

            /* reset the boolean shrecFound to XFALSE in order to
               check after that if DirBinarySearch returned XTRUE
             */
            shrecFound = XFALSE;
            (void) snprintf(dir, MFS_LOW_MAX_PATH_SIZE, "%s/%s", parentDir, statobj.lfname);

            shrecFound = MFSREBOOT_DirBinarySearch ((const char *)dir, MFS_LOW_MAX_PATH_SIZE, pShrecData, numShrecs,&shrecIndex);

            if (shrecFound == XTRUE)
            {
                XDEBUG_TRACE1_1("Matching shrec found for directory %s", dir);
                pShrecWithDir[shrecIndex] = XTRUE;
            }
            else
            {
                /* The shrec for the specific directory wasn't found.
                   So remove it. At the beginning only the fusion directories were
                   removed to avoid to lose a legacy content, but SKY decides that
                   we can cleanup all kind of directories.
                */
                if (IsRecordingDirName(statobj.lfname)) /* check dir name matches expected for recording */
                {
                    xtvfsStatus = XTVFS_IsDir(dir, &isDir);

                    if ((XTVFS_SUCCEED == xtvfsStatus) && (0 != isDir)) /* check it is a directory not a file */
                    {
                        XDEBUG_TRACE1_1("Removing directory %s", dir);
                        xtvfsStatus = XTVFS_RmDir(dir);
                    }
                }
            }

            xtvfsStatus = XTVFS_GNext(&statobj);
        }
        xtvfsStatus = XTVFS_GDone(&statobj);
    }

    XDEBUG_TRACE1_0("ends");
#else
    XDEBUG_ERR1_1("FUSION MIGRATION: %s not supported\n",__func__);
#endif
    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_HandleCorruptedShrec (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                                     MFS_STORAGE_ENTITY_ID              shrecId,
                                                     const  XCHAR                      *pDirPath,
                                                     XBOOL                              bDirExist)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    XTVFSSTATUS              fsStatus;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_HandleCorruptedShrec");
    XDEBUG_TRACE1_1("Starting, shrecId=%#x", shrecId);

    sysStatus = MFS_STORAGE_SetStatusShrecVfiles (dbConId, shrecId, MFS_STORAGE_ENTITY_STATUS_CORRUPTED);
    XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_SetStatusShrecVfiles failed for shrecID %#x", shrecId);

    sysStatus = MFSUTIL_SetShrecStatus(dbConId, shrecId, MFS_STORAGE_ENTITY_STATUS_CORRUPTED);
    XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecStatus failed");

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (bDirExist == XTRUE))
    {
        if ((fsStatus = XTVFS_RmDir((char*)pDirPath)) != XTVFS_SUCCEED)
        {
            XDEBUG_ERR2_2("failed to remove dir %s, status=%d", pDirPath, fsStatus);
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_CheckSegmentCorruption (MFS_STORAGE_DB_CONTEXT_ID              dbConId,
                                                       MFS_STORAGE_SHREC_DATA                 shrecData,
                                                       const MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData,
                                                       int                                    numSegs,
                                                       XBOOL                                 *pIsValid)
{
    SYSTEM_STATUS            status = MSM_MFS_STATUS_OK;
    XI64                     zero64;
    XBOOL                    bSegOverlap = XFALSE;
    XBOOL                    bSegsInShrec= XTRUE;
    XBOOL                    bCallTruncate = XFALSE;
    XBOOL                    bShrecIsLegacy = XFALSE;
    int                      segIndex;
#ifdef MFS_XDEBUG
    MFS_HEX64                           buff1;
    MFS_HEX64                           buff2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CheckSegmentCorruption");
    XDEBUG_TRACE1_2("Starting, shrecId=%#x, dbConId=%d", shrecData.shrecId, dbConId);

    XI64SetLong(&zero64, 0, 0U);

    if(shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
    {
        bShrecIsLegacy = XTRUE;

        if(numSegs > 1)
        {
            *pIsValid = XFALSE;
            XDEBUG_ERR2_2( "shrec id=%#x corrupted, too many segments (numSegs=%d) !",
                shrecData.shrecId,numSegs);
        }
    }

    for (segIndex = 0; ((segIndex < numSegs) && (*pIsValid == XTRUE)); segIndex ++)
    {
        /* First of all, check that  segStart < segEnd */
        if( XI64GE(&pShrecSegData[segIndex].segStartTime, &pShrecSegData[segIndex].segEndTime))
        {
            *pIsValid = XFALSE;
            XDEBUG_ERR2_5( "segment id=%#x, start=%s, end=%s. Segment corrupted (shrecId=%#x, dbConId=%d)",
                pShrecSegData[segIndex].segmentId,
                MFS_UTIL_XI64ToChar(&pShrecSegData[segIndex].segStartTime, buff1),
                MFS_UTIL_XI64ToChar(&pShrecSegData[segIndex].segEndTime, buff2),
                shrecData.shrecId,
                dbConId);
        }

        if(*pIsValid == XTRUE)
        {
            /* The function checks if the segment is in the shrec boundaries.
            If this is not the case, and it can be fixed,
            the function fixes it by calling the truncation function.
            */
            bSegsInShrec = MFSUTILS_CheckSegsInShrecBound(shrecData, pShrecSegData[segIndex], segIndex, numSegs, &bCallTruncate);
            if (bSegsInShrec == XFALSE)
            {
                *pIsValid = XFALSE;
                XDEBUG_ERR2_1(" MFSUTILS_CheckSegsInShrecBound returned segments not in shrec !!!, shrecId=%#x",
                    shrecData.shrecId);
            }
            else
            {
                if (bCallTruncate == XTRUE)
                {
                    if(bShrecIsLegacy == XTRUE)
                    {
                        XDEBUG_ERR2_1(" segment isn't in shrec boundaries (shrecId=%#x)!", shrecData.shrecId);
                        *pIsValid = XFALSE;
                    }
                    else
                    {
                        status = MFSGC_TruncateShrecSegment(dbConId, shrecData.shrecId,
                            &shrecData.shrecMdiEndTime,
                            &shrecData.shrecMdiEndBytes);

                        if (!SYSTEM_STATUS_IS_OK(status))
                        {
                            XDEBUG_ERR2_1(" MFSGC_TruncateShrecSegment failed for shrecId=%#x", shrecData.shrecId);
                            *pIsValid = XFALSE;
                        }
                    }
                }
            }
        }

        /* If there is another segment after the current one,
           check if there is an overlapping between them
         */
        if(    (*pIsValid == XTRUE)
            && ((segIndex+1)<numSegs)
            && (bShrecIsLegacy == XFALSE))
        {
            bSegOverlap = MFSUTIL_IsIntersected(&pShrecSegData[segIndex].segStartTime, &pShrecSegData[segIndex].segEndTime,
                &pShrecSegData[(segIndex+1)].segStartTime, &pShrecSegData[(segIndex+1)].segEndTime);

            if(bSegOverlap == XTRUE)
            {
                *pIsValid = XFALSE;
                XDEBUG_ERR2_4("MFSUTILS_CheckSegmentsOverlapping returned overlapping between the segments segId=%#x and segId=%#x, shrecId=%#x, dbConId=%d",
                    pShrecSegData[segIndex].segmentId,
                    pShrecSegData[(segIndex+1)].segmentId,
                    shrecData.shrecId,
                    dbConId);
            }
        }
    }

    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_DeleteTempVfiles (MFS_STORAGE_DB_CONTEXT_ID          dbConId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA     *pVfileDataArr = NULL;
    XBOOL                       bArrAllocated = XFALSE;
    int                         numTempVfiles;
    int                         i;
    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_DeleteTempVfiles");

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNumForRequest(dbConId, MFS_STORAGE_REQUEST_TYPE_TEMP_VFILES, &numTempVfiles);

        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetNumForRequest (reqType=%d) failed, dbConId=%d",
            MFS_STORAGE_REQUEST_TYPE_TEMP_VFILES,
            dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (numTempVfiles > 0))
    {
        sysStatus = MFSMemAlloc ((XULONG)numTempVfiles * sizeof(MFS_STORAGE_VFILE_DATA),
            (void**)(&pVfileDataArr));

        XDEBUG_IF_ERROR_1(sysStatus, " failed to Allocate a buffer of %d temp vfiles data", numTempVfiles);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (numTempVfiles > 0))
    {
        bArrAllocated = XTRUE;

        sysStatus = MFS_STORAGE_GetTempVfiles(dbConId, numTempVfiles, pVfileDataArr);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_GetTempVfiles failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (numTempVfiles > 0))
    {
        for (i=0; i<numTempVfiles; i++)
        {
            sysStatus = MFS_HIGH_INTERNAL_DeleteVfile (dbConId, &pVfileDataArr[i]);
            XDEBUG_IF_ERROR_2(sysStatus, " MFS_HIGH_INTERNAL_DeleteVfile failed for vfile id=%#x, dbConId",
                pVfileDataArr[i].vfileId, dbConId);
        }
    }

    if(bArrAllocated == XTRUE)
    {
        MFSMemFree ((void**)(&pVfileDataArr));
    }

    return (sysStatus);
}

static SYSTEM_STATUS MFSREBOOT_CheckShrecGarbageCollection (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                            MFS_STORAGE_SHREC_DATA               *shrecData,
                                                            const MFS_STORAGE_SHREC_SEGMENT_DATA *segs,
                                                            int                                   segNum)
{
    SYSTEM_STATUS         status = MSM_MFS_STATUS_OK;
    MFS_GC_SEGMENT_INFO   gcCheckArea;
    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CheckShrecGarbageCollection");

    if ((gIsGcrRecoveryNeeded == XTRUE) && (gGcrRecoveryData.shrecId == shrecData->shrecId))
    {
        /* Call the interrupted again */
        status = MFSGC_GCRRecovery(dbConId, &gGcrRecoveryData, segs, segNum);
        XDEBUG_IF_ERROR_2(status, "MFSGC_GCRRecovery failed for shrecId=%#x, dbConId=%d",
            shrecData->shrecId, dbConId);

        shrecData->isGCNeeded = XTRUE;

        status = MFS_STORAGE_RemoveGCHistoryData(dbConId);
        XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_RemoveGCHistoryData failed");

        gIsGcrRecoveryNeeded = XFALSE;
    }

    if (shrecData->isGCNeeded == XTRUE)
    {
        /* Update shrec data since the shrec end could be updated earlier */
        status = MFS_STORAGE_GetShrecData(dbConId, shrecData->shrecId, shrecData);
        XDEBUG_IF_ERROR_1(status, "GetShrecData failed for shrecId=%#x", shrecData->shrecId);

        XI64SetLong(&gcCheckArea.startTime, 0, 0U);
        XI64SetLong(&gcCheckArea.startBytes, 0, 0U);
        XI64Set(&gcCheckArea.endTime, &shrecData->shrecMdiEndTime);
        XI64Set(&gcCheckArea.endBytes, &shrecData->shrecMdiEndBytes);

        status = MFSGC_CheckNewHoles(dbConId, shrecData->shrecId, &gcCheckArea);
        XDEBUG_IF_ERROR_2(status, "MFSGC_CheckNewHoles failed for shrecId=%#x, dbConId=%d",
            shrecData->shrecId, dbConId);
    }

    return status;
}

SYSTEM_STATUS MFSREBOOT_InitializeGCRecovery(MFS_STORAGE_DB_CONTEXT_ID          dbConId)
{
    SYSTEM_STATUS     status = MSM_MFS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_InitializeGCRecovery");

    gIsGcrRecoveryNeeded = XFALSE;

    status = MFS_STORAGE_GetGCHistoryData(dbConId, &gGcrRecoveryData, &gIsGcrRecoveryNeeded);
    XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_GetGCHistoryData failed");

    XDEBUG_TRACE1_1("isGcrRecoveryNeeded=%d", gIsGcrRecoveryNeeded);

    return MSM_MFS_STATUS_OK;
}

static int32_t MFSREBOOT_ShrecCompare(const void *pShrecData1, const void *pShrecData2)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int32_t                     result;
    MFS_STORAGE_SHREC_DATA      *pShrecDataLocal1, *pShrecDataLocal2;
    char                        shrecDataDirPath1[MFS_LOW_MAX_PATH_SIZE];
    char                        shrecDataDirPath2[MFS_LOW_MAX_PATH_SIZE];
    MFS_STORAGE_DB_CONTEXT_ID   dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_ShrecCompare");

    pShrecDataLocal1 = (MFS_STORAGE_SHREC_DATA *)pShrecData1;
    pShrecDataLocal2 = (MFS_STORAGE_SHREC_DATA *)pShrecData2;

    XDEBUG_TRACE1_2(" compare shrecData1 path=%s shrecData2 path=%s",
        (char *)pShrecDataLocal1->pfilePath,
        (char *)pShrecDataLocal2->pfilePath);

    /* Build the dir paths from the DB paths within the shrecData.
       This is in order to compare it in the same way than MFSREBOOT_DirBinarySearch.
       (instead of comparing directly the DB path).

       TO DO: WP931
       for the moment dbConId of the primary disk is used by default.
       For external disk cleanup, the right dbConID should be used !!

    */

    sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
    XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");

    sysStatus = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR *)pShrecDataLocal1->pfilePath,
                                                   (XCHAR *)shrecDataDirPath1);

    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_WARN1_1("MFSUTIL_GetDirPathFromDBPath failed for DBpath=%s", pShrecDataLocal1->pfilePath);
        strcpy((char *)shrecDataDirPath1, (char *)pShrecDataLocal1->pfilePath);
    }

    sysStatus = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR *)pShrecDataLocal2->pfilePath,
                                                   (XCHAR *)shrecDataDirPath2);
    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_WARN1_1("MFSUTIL_GetDirPathFromDBPath failed for DBpath=%s", pShrecDataLocal2->pfilePath);
        strcpy((char *)shrecDataDirPath2, (char *)pShrecDataLocal2->pfilePath);
    }

    result = strcmp((char *)shrecDataDirPath1, (char *)shrecDataDirPath2);

    XDEBUG_TRACE1_1(" comparison result = %d",result);

    return(result);
}

static XBOOL MFSREBOOT_DirBinarySearch (const char                    *dir,
                                        unsigned int                   allocatedDirLen,
                                        const MFS_STORAGE_SHREC_DATA  *pShrecData,
                                        const int                      numSegs,
                                        int                           *pShrecIndex)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                           bFound = XFALSE;
    int                             left, right, middle, compRes;
    char                            shrecDataDirPath[MFS_LOW_MAX_PATH_SIZE];
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;



    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_DirBinarySearch");

    left = 0;
    right = numSegs-1;

    /* TO DO: WP931
       for the moment dbConId of the primary disk is used by default.
       For external disk cleanup, the right dbConID should be used !!

    */
    sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
    XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");

    while ((left <= right) && (bFound == XFALSE))
    {
        middle = (left + right) / 2;
        /* Build the dir path from the DB path within the shrecData.
           This is in order to compare it to the given dir path.
         */
        sysStatus = MFSUTIL_GetDirPathFromDBPath (dbConId, (const XCHAR *)pShrecData[middle].pfilePath,
                                                   (XCHAR *)shrecDataDirPath);
        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_WARN1_1("MFSUTIL_GetDirPathFromDBPath failed for DBpath=%s", pShrecData[middle].pfilePath);
            strcpy((char *)shrecDataDirPath, (char *)pShrecData[middle].pfilePath);
        }

        compRes = strcmp((char *)shrecDataDirPath, (char *)dir);

        if (compRes == 0)
        {
            *pShrecIndex = middle;
            bFound = XTRUE;
        }
        else if (compRes > 0)
        {
            right = middle - 1;
        }
        else
        {
            left = middle + 1;
        }
    }

    XDEBUG_TRACE1_2(" result of binary search for dir %s is %d", (char *)dir, bFound);

    return (bFound);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSREBOOT_CheckAcqStatus(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              const MFS_STORAGE_SHREC_DATA *pShrecData,
                                              const XCHAR *pDirPath,
                                              bool *isCorrupted)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ACQ_STATUS newAcqStatus = MSM_MFS_ACQ_STATUS_UNDEF;

    XDEBUG_DEFINE_FUNC_INFO("MFSREBOOT_CheckAcqStatus");

    XDEBUG_TRACE3_3("shrecId=%#x, dbConId=%d, acqStatus=%d", pShrecData->shrecId, dbConId, pShrecData->acqStatus);

    *isCorrupted = false;

    /* if in progress we need to check the data acquired to see what the real acquisition status is */
    if (MSM_MFS_ACQ_STATUS_IN_PROGRESS == pShrecData->acqStatus)
    {
        XDEBUG_TRACE1_2("calling MSM_ACQ_ShrecRebootRecovery shrecId=%#x, dbConId=%d", pShrecData->shrecId, dbConId);

        /* call MSM_ACQ to check on chunk status to decide if the shrec is empty, partial, completed or corrupted */
        sysStatus = MSM_ACQ_ShrecRebootRecovery((char*)pDirPath, &newAcqStatus);
        XDEBUG_IF_ERROR_2(sysStatus, "MSM_ACQ_ShrecRebootRecovery failed for shrecId=%#x, dbConId=%d",
            pShrecData->shrecId, dbConId);

        if (SYSTEM_STATUS_IS_OK(sysStatus)) /* update the with the new acquisition status */
        {
            if (MSM_MFS_ACQ_STATUS_CORRUPTED == newAcqStatus)
            {
                *isCorrupted = true; /* set shrec as corrupted */
                XDEBUG_TRACE1_2("BDL shrec corrupted shrecId=%#x, dbConId=%d", pShrecData->shrecId, dbConId);
            }

            /* update the acq status */
            sysStatus = MFSUTIL_SetShrecAcqStatus(dbConId, pShrecData->shrecId, newAcqStatus);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_SetShrecAcqStatus failed for shrecId=%#x, dbConId=%d",
                pShrecData->shrecId, dbConId);
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_ERROR; /* convert MSM_ACQ to MSM_MFS status */
        }
    }

    return sysStatus;
}


