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
#include "mfs_init.h"
#include "mfs_storage.h"
#include "msm_mfs_internal.h"
#include "mfs_low_internal.h"
#include "mfs_algebra.h"
#include "mfs_util.h"
#include "mfs_gc.h"
#include "mfs_disk_man.h"
#include "mfs_serialize.h"

#include "porting.h"
#include "xtvfsapi.h"
#include "xtvtypes.h"
#include "nds/xstd.h"


#include "meta_def.h"
#include "meta_mfs.h"

#include "msm_pfm.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

/* Do not put any includes after #include "MFS_cunit_switch.h" */
#ifdef MFS_ENABLE_MOCK
#include "MFS_cunit_switch.h"
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_MSM_MFS_FILE_ID, "MSM_MFS");

/* Descriptor of an active entity. It can be a shrec or a vfile, the descriptor
   is generic for both of them
*/
typedef struct
{
    MSM_MFS_HANDLE                  readHandle;                 /* The read handle of the entity.
                                                                   Several different clients can use it.*/

    MSM_MFS_HANDLE                  writeHandle;                /* The write handle of the entity.
                                                                   Only 1 client at the same time can use it.*/

    MFS_STORAGE_ENTITY_ID           entityId;                   /* The entity ID, given by MFS Storage. */

    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType;                 /* The entity type (shrec or vfile) */

    XULONG                          numOfHighLevelClients;      /* Number of clients in the high level
                                                                   which has opened/created the entity */

    XBOOL                           bUsedByMfsLow;              /* Boolean which says if MFS LOW still
                                                                    use this entity */

    XBOOL                           bToBeDeleted;                /* Boolean which says if MFS was requested
                                                                    to delete the entity. */

    SYSTEMLOCATOR_Handle            shrecLocatorHandle;         /* When the descriptor is of a vfile,
                                                                    the locator handle of the vfile's shrec
                                                                    is created when GetShrec is called and
                                                                    stored in this field.
                                                                  */

    XBOOL                           bIsAppend;                  /* Boolean which says if the entity is open
                                                                  for append. */

    MFS_STORAGE_DB_CONTEXT_ID           dbConId; /* DB context ID. Needed to call mfs_storage */

}MSM_MFS_ENTITY_DESC;


/******************************************************************************\
  \Constants
\******************************************************************************/

/* This is the maximum number of active entity which can be in the entity descriptor
   array. If more active entities are needed, dynamic memory allocation is needed.
 */
#define MSM_MFS_MAX_CONST_NUM_ENTITIES  40 /* TBD. The specific value should be decided */

/* The prefix for the directry name of fusion */
#define MSM_MFS_DIR_PREFIX     "S"

#define MSM_MFS_PDL_INDEX_DIR   "index"

#define MSM_MFS_STREAM_NAME     "STREAM.STR"

#define MSM_MFS_MAX_LISTENER_CLIENTS     10

#define REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus)    RequestMfsHighSemaphore(&(semStatus), &(sysStatus))

#define RELEASE_MSM_MFS_SEMAPHORE(semStatus)    ReleaseMfsHighSemaphore(&(semStatus))


/******************************************************************************\
  \Functions prototypes
\******************************************************************************/

static SYSTEM_STATUS MFSHI_AllocateDesc(MSM_MFS_ENTITY_DESC  **ppEntity_desc);

static SYSTEM_STATUS MFSHI_GetDescByHandle (MSM_MFS_HANDLE   entityHandle,
                                            MSM_MFS_ENTITY_DESC   **ppEntityDesc);


static SYSTEM_STATUS MFSHI_GetDescById (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                        MFS_STORAGE_ENTITY_ID               entityId,
                                        MSM_MFS_INTERNAL_ENTITY_TYPE        entityType,
                                        MSM_MFS_ENTITY_DESC              **ppEntityDesc);

static SYSTEM_STATUS MFSHI_ReleaseDescByHandle (MSM_MFS_HANDLE entityHandle);


static SYSTEM_STATUS MFSHI_ReleaseDescById (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                            MFS_STORAGE_ENTITY_ID           entityId,
                                            MSM_MFS_INTERNAL_ENTITY_TYPE    entityType);

static SYSTEM_STATUS MFSHI_ReleaseDescriptor (MSM_MFS_ENTITY_DESC *pEntityDesc);

static SYSTEM_STATUS MFSHI_OpenEntity (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                       MFS_STORAGE_ENTITY_ID                entityId,
                                       MSM_MFS_FILE_PERMISSION              filePermission,
                                       MSM_MFS_INTERNAL_ENTITY_TYPE         entityType,
                                       MSM_MFS_VFILE_HANDLE                *pEntityHandle);

static SYSTEM_STATUS MFSHI_CreateDirName ( MFS_STORAGE_ENTITY_ID        entityId,
                                           uint8_t                     *pDirName);

static SYSTEM_STATUS MFSHI_CloneVfile (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                       MFS_STORAGE_ENTITY_ID                vfileId,
                                       unsigned long                        options,
                                       MSM_MFS_VFILE_HANDLE                 *pNewVfileHandle);

static SYSTEM_STATUS MFSHI_GetVfileDurationById(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                const MFS_STORAGE_VFILE_DATA        *pVFileData,
                                                XI64                                *pDuration);

static SYSTEM_STATUS MFSHI_DeleteVfileEntity(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                             const MFS_STORAGE_VFILE_DATA       *pVfileData);

static SYSTEM_STATUS MFSHI_DeleteShrecEntity(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                             MFS_STORAGE_ENTITY_ID              shrecId);

static SYSTEM_STATUS MFSHI_CheckAndDeleteShrec(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                               MFS_STORAGE_ENTITY_ID                shrecId);
static SYSTEM_STATUS MFSHI_CreateDirName ( MFS_STORAGE_ENTITY_ID        entityId,
                                           uint8_t                     *pDirName);

static SYSTEM_STATUS MFSHI_Trim(MSM_MFS_VFILE_HANDLE    vfile_handle,
                               MSM_VFILE_POSITION       requested_offset,
                               MSM_REF_POINT            relative_to,
                               MSM_VFILE_POSITION       *pNew_offset,
                               XBOOL isStart);

static SYSTEM_STATUS MFSHI_Extend(MSM_MFS_VFILE_HANDLE  vfile_handle,
                                 MSM_VFILE_POSITION     requested_offset,
                                 MSM_MFS_REQUEST_MODE   mode,
                                 MSM_REF_POINT          relative_to,
                                 MSM_VFILE_POSITION    *pNew_offset,
                                 XBOOL isStart);

static SYSTEM_STATUS MFSHI_PrepareBoundaryChange(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                 const MFS_STORAGE_VFILE_DATA       *pVFileData,
                                                MSM_VFILE_POSITION                   requested_offset,
                                                MSM_UNIT                            *units,
                                                XI64                                *newVfileOffset,
                                                XI64                                *newByteOffset);

static SYSTEM_STATUS MFSHI_CreateVfile (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                        const MSM_MFS_PRIVATE_DATA          *pPrivate_data,
                                        MSM_MFS_ENTITY_DESC                **ppCreatedVfileDesc);


/* this function should be called when the msmMfsSemaphore is locked in order to
   protect the data structure
*/
static SYSTEM_STATUS MFSHI_shrecIsAppend (SYSTEMLOCATOR_Handle      shrec_locator,
                                           XBOOL                       *pIsAppend);


static SYSTEM_STATUS MFSHI_DeleteShrecRowAndFiles (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                   MFS_STORAGE_ENTITY_ID                shrecId);


static SYSTEM_STATUS MFSHI_Shrec_Create(const SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                        const MSM_MFS_PRIVATE_DATA       *pPrivate_data,
                                        const uint8_t                    *pPartition,
                                        MSM_MFS_SHREC_HANDLE             *pShrec_handle,
                                        MFS_SHREC_TYPE                    shrecType);

static SYSTEM_STATUS MFSHI_CreateDownloadVFile (SYSTEMCOMMON_DEVICE_HANDLE   diskHandle,
                                              uint32_t                     options,
                                              const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                              const uint8_t               *pPartition,
                                              MSM_MFS_VFILE_HANDLE        *pVFile_handle,
                                              MFS_SHREC_TYPE              shrecType);

static SYSTEM_STATUS MFSHI_Shrec_CreateVfile (MSM_MFS_SHREC_HANDLE          shrec_handle,
                                              uint32_t                      options,
                                              const MSM_MFS_PRIVATE_DATA    *pPrivate_data,
                                              MSM_MFS_VFILE_HANDLE          *pVFile_handle);

static SYSTEM_STATUS MFSHI_Shrec_Close (MSM_MFS_SHREC_HANDLE shrec_handle);

static SYSTEM_STATUS MFSHI_CreateShrecSubDir(MSM_MFS_SHREC_HANDLE shrecHandle, const char *subDirName);


/* APIs used for legacy event migration */
#ifdef LEGACY_MIGRATION

static SYSTEM_STATUS MFSHI_CreateLegacyShrec(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                             const XUCHAR                   *pDBPath,
                                             const XI64                     *pEntryEndTime,
                                             const XI64                     *pEntryEndBytes,
                                             MFS_STORAGE_ENTITY_ID          *pShrecId);


static SYSTEM_STATUS MFSHI_CreateLegacyVfile(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                             MFS_STORAGE_ENTITY_ID           shrecId,
                                             const XI64                     *pEntryStartTime,
                                             const XI64                     *pEntryStartBytes,
                                             const XI64                     *pEntryEndTime,
                                             const XI64                     *pEntryEndBytes,
                                             MSM_MFS_VFILE_HANDLE           *pVfile_handle);
/* end of APIs for legacy event migration */

#endif

static void RequestMfsHighSemaphore(int *semStatus, SYSTEM_STATUS *sysStatus);
static void ReleaseMfsHighSemaphore(int *semStatus);

static SYSTEM_STATUS MFSHI_DeleteVFList(MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID VFListId);

static SYSTEM_STATUS MFSHI_CloneVfileData(MFS_STORAGE_DB_CONTEXT_ID vfileDbConId,
                                          MFS_STORAGE_VFILE_DATA *pVfileData,
                                          XBOOL isTemp,
                                          XBOOL bKeepRecState);

static SYSTEM_STATUS MFSHI_VFListAddVfile(MFS_STORAGE_ENTITY_ID VFListId,
                                         MFS_STORAGE_DB_CONTEXT_ID vfileDbConId,
                                         const MFS_STORAGE_VFILE_DATA *pVfileData,
                                         uint32_t vfile_index);

static SYSTEM_STATUS MFSHI_GetSpan(SYSTEMLOCATOR_Handle vfile_locator,
                                    const MSM_POSITION *pPosition,
                                    MSM_UNITS units,
                                    bool *pIsGc,
                                    xint64_t *pStartBytes,
                                    xint64_t *pStartTime,
                                    xint64_t *pEndBytes,
                                    xint64_t *pEndTime,
                                    MSM_MFS_REQUEST_STATUS *pReqStatus);

/******************************************************************************\
 \MODULE-LEVEL DATA
\******************************************************************************/

/* Array of entity descriptors. If there is a need to more descriptors
   than MSM_MFS_MAX_CONST_NUM_ENTITIES in parallel, a dynamic memory
   allocation is needed.
*/
static MSM_MFS_ENTITY_DESC  msmMfsEntityDescArray [MSM_MFS_MAX_CONST_NUM_ENTITIES];

/* Semaphore for global variables */
static void *msmMfsSemaphore;


static MSM_MFS_HANDLE  lastUsedReadHandle;  /* The last handle which was used for
                                                  read permissions. Each time a
                                                  shrec/vfile will be opened for read
                                                  it will get this number. */

static MSM_MFS_HANDLE  lastUsedWriteHandle;  /* The last handle which was used for
                                                  read&write permissions. Each time a
                                                  shrec/vfile will be opened for write
                                                  it will get this number. */

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
static char *MSM_MFS_FILE_PERMISSION_STR[] =
{
    "FILE_PERMISSION_UNDEF",
    "FILE_PERMISSION_WRITE",
    "FILE_PERMISSION_READ",
};
#endif

static MSM_MFS_DELETE_SHREC_LISTENER listener[MSM_MFS_MAX_LISTENER_CLIENTS];

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

static void RequestMfsHighSemaphore(int *semStatus, SYSTEM_STATUS *sysStatus)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestMfsHighSemaphore");
        *semStatus = NDS_OS_RequestSemaphore(msmMfsSemaphore);
        if (*semStatus != NDS_OS_STATUS_OK)
        {
            XDEBUG_ERR1_1("request semaphore failed with status=%d",*semStatus);
            *sysStatus = MSM_MFS_STATUS_ERROR;
        }
}

static void ReleaseMfsHighSemaphore(int *semStatus)
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseMfsHighSemaphore");

    if (*semStatus == NDS_OS_STATUS_OK)
    {
        *semStatus = NDS_OS_ReleaseSemaphore(msmMfsSemaphore);
        if (*semStatus != NDS_OS_STATUS_OK)
        {
            XDEBUG_ERR1_1("release semaphore failed with status=%d",*semStatus);
        }
    }
}

/*----------------------------------------------------------------------------*\
  msm_mfs.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/

SYSTEM_STATUS MSM_MFS_Init(void)
{
    return MSM_MFS_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Term(void)
{
    return MSM_MFS_STATUS_OK;
}



/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_Create(const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                   const uint8_t              *pPartition,
                                   MSM_MFS_SHREC_HANDLE       *pShrec_handle)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    int                 semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_Create");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_Shrec_Create(SYSTEMCOMMON_DEVICE_HANDLE_INVALID,
                                      pPrivate_data, pPartition,
                                      pShrec_handle, MFS_SHREC_TYPE_REGULAR);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_Shrec_Create failed ");
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_Create_By_Disk(SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                           const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                           const uint8_t              *pPartition,
                                           MSM_MFS_SHREC_HANDLE       *pShrec_handle)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    int                 semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_Create_By_Disk");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_Shrec_Create(diskHandle, pPrivate_data,
                                       pPartition, pShrec_handle, MFS_SHREC_TYPE_REGULAR);

        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_Shrec_Create failed, diskHandle=%d ", diskHandle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_CreateLocator (MSM_MFS_SHREC_HANDLE   shrec_handle,
                                           SYSTEMLOCATOR_Handle  *pShrec_locator)
{
    SYSTEM_STATUS          sysStatus = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pShrecDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_CreateLocator");
    XDEBUG_TRACE1_0(" is starting ...");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (pShrec_locator == NULL)
    {
        XDEBUG_ERR2_0("pShrec_locator NULL pointer as out parametr");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for shrecHandle=%d", shrec_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC != pShrecDesc->entityType))
        {
            XDEBUG_ERR2_1("Invalid shrec handle=%d", shrec_handle);
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_CreateShrecLocator(pShrecDesc->dbConId, pShrecDesc->entityId, pShrec_locator);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_CreateShrecLocator failed for shrecId=%#x", pShrecDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/

SYSTEM_STATUS MSM_MFS_Shrec_CreateVfile (MSM_MFS_SHREC_HANDLE        shrec_handle,
                                        uint32_t                     options,
                                        const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                        MSM_MFS_VFILE_HANDLE        *pVFile_handle)
{
    SYSTEM_STATUS          sysStatus = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_CreateVfile");
    XDEBUG_TRACE1_0("Starting");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_Shrec_CreateVfile(shrec_handle, options, pPrivate_data, pVFile_handle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


static SYSTEM_STATUS MFSHI_Shrec_CreateVfile (MSM_MFS_SHREC_HANDLE          shrec_handle,
                                              uint32_t                      options,
                                              const MSM_MFS_PRIVATE_DATA    *pPrivate_data,
                                              MSM_MFS_VFILE_HANDLE          *pVFile_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK, tempStatus;
    MSM_MFS_ENTITY_DESC             *pShrecDesc;
    MSM_MFS_ENTITY_DESC             *pVfileDesc;
    MFS_STORAGE_VFILE_DATA           vfileData;
    XBOOL                           inTransaction = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_Shrec_CreateVfile");
    XDEBUG_TRACE1_0("Starting");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);

        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
            XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed: shrecHandle=%d", shrec_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(pShrecDesc->dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_CreateVfile(pShrecDesc->dbConId, pPrivate_data, &pVfileDesc);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_CreateVfile failed for shrecHandle=%d, dbConId=%#x", shrec_handle, pShrecDesc->dbConId);
    }


    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* set the output param */
        *pVFile_handle = pVfileDesc->writeHandle;

        /* create the vfile entity with all its data */
        vfileData.vfileId = pVfileDesc->entityId;
        vfileData.vfileShrecId = pShrecDesc->entityId;
        vfileData.isTemp = (options & (MSM_MFS_VCREATE_OPT_TEMP|MSM_MFS_VCREATE_OPT_QUERY)) ? XTRUE : XFALSE;

        MFSUTIL_SetInvalid64 (&(vfileData.vfileMdiStartTime));
        MFSUTIL_SetInvalid64 (&(vfileData.vfileMdiEndTime));
        MFSUTIL_SetInvalid64 (&(vfileData.vfileMdiStartBytes));
        MFSUTIL_SetInvalid64 (&(vfileData.vfileMdiEndBytes));
        vfileData.vfileStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;

        sysStatus = MFS_STORAGE_CreateVfileEntity(pVfileDesc->dbConId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_CreateVfileEntity failed for vfileID=%#x, dbConId=%#x",
            vfileData.vfileId, pVfileDesc->dbConId);
    }

    if (inTransaction == XTRUE)
    {
        if(SYSTEM_STATUS_IS_OK(sysStatus)) {
            tempStatus = MFS_STORAGE_EndDBTransaction(pShrecDesc->dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, " MFS_STORAGE_EndDBTransaction failed");
            if (!SYSTEM_STATUS_IS_OK(tempStatus))
            {
                sysStatus = tempStatus;
            }
        } else {
            tempStatus = MFS_STORAGE_RollbackDBTransaction(pShrecDesc->dbConId, true);
        }

        inTransaction = XFALSE;
    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_CreateLocator (MSM_MFS_VFILE_HANDLE     vfile_handle,
                                           SYSTEMLOCATOR_Handle    *pVfile_locator)
{
    SYSTEM_STATUS          sysStatus = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC    *pVfileDesc = NULL;
    MFS_STORAGE_ENTITY_ID  shrecId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_CreateLocator");
    XDEBUG_TRACE1_1(" is starting for vfileHandle=%#x...", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (pVfile_locator == NULL)
    {
        XDEBUG_ERR2_0("pVfile_locator NULL pointer as out parametr");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_handle=%#x", vfile_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE != pVfileDesc->entityType))
        {
            XDEBUG_ERR2_1("Invalid vfile handle=%d", vfile_handle);
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileShrecId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileShrecId failed for vfileID=%#x", pVfileDesc->entityId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_CreateVfileLocator(pVfileDesc->dbConId,
                                               pVfileDesc->entityId,
                                               shrecId,
                                               pVfile_locator);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_CreateVfileLocator failed for vfileID=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_StartRecordingSession (MSM_MFS_VFILE_HANDLE vfile_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA          vfileData;
    MFS_STORAGE_SHREC_DATA          shrecData;
    MSM_MFS_ENTITY_DESC            *pVfileDesc;
    XI64                            actualPendTime;
    XI64                            actualPendOffset;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff1, buff2;
#endif
    XBOOL                           bStoreMdiIndex = XTRUE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_StartRecording");
    XDEBUG_TRACE1_1("is starting vfileHandle=%#x", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    /* First of all check if the client calls with a write handle.
       If not, it doesn't have the required permissions to create
       a locator for the shrec.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus) && (!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(vfile_handle)))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        XDEBUG_ERR2_1(" wrong permissions: vfileHandle=%#x", vfile_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);

        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_handle);
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x ", pVfileDesc->entityId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (MFSUTIL_IsInvalid64(vfileData.vfileMdiStartTime) == XFALSE)
        {
            XDEBUG_ERR2_0("Vfile already started recording");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pVfileDesc->dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecID=%#x", vfileData.vfileShrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            XDEBUG_ERR1_3(" Can't start recording of a vfile from a legacy shrec: shrecType=%d, shrecId=%#x, vfileId=%#x",
                shrecData.shrecType, shrecData.shrecId, vfileData.vfileId);
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetPhysicalEnd (pVfileDesc->dbConId,
                                             &shrecData,
                                             bStoreMdiIndex,
                                            &actualPendTime,
                                            &actualPendOffset);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetPhysicalEnd failed for dbConId=%#x, shrecID=%#x",
            pVfileDesc->dbConId, shrecData.shrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3("vfileId=%#x, actual Pend position: time = %s(msec), offset=%s(bytes)",
            pVfileDesc->entityId,
            MFS_UTIL_XI64ToChar(&actualPendTime, buff1),
            MFS_UTIL_XI64ToChar(&actualPendOffset, buff2));

        /* set the start time and bytes and the origin of the vfile with the actual P-end position. */
        sysStatus = MFSUTIL_SetVfileStart(pVfileDesc->dbConId, pVfileDesc->entityId, &actualPendTime, &actualPendOffset);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_SetVfileStart failed for vfileID=%#x", pVfileDesc->entityId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* check if vfile is in a list and update start info */
    {
        MFS_STORAGE_DB_CONTEXT_ID VFListDbConId;
        MFS_STORAGE_ENTITY_ID VFListId = MFS_STORAGE_ENTITY_ID_INVALID;
        uint32_t vfile_index = 0U;
        MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;

        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&VFListDbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_VFListGetVFListId (pVfileDesc->dbConId,
                                                       pVfileDesc->entityId,
                                                       &VFListId,
                                                       &vfile_index);

            if (MSM_MFS_STATUS_OBJECT_NOT_FOUND == sysStatus) /* if not part of list - all OK */
            {
                sysStatus = MSM_MFS_STATUS_OK;
            }
            /* if in a list allow recording to start and update list info */
            else
            {
                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    sysStatus = MFS_STORAGE_VFListGetVFData(VFListId, vfile_index, &VFListVFData);
                    XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVFData failed for entityId=%#x vfile_index=%d",
                        VFListId, vfile_index);

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        /* store original vfile mdi start time */
                        XI64Set(&VFListVFData.origMdiStartTime, &actualPendTime);
                        XI64Set(&VFListVFData.origMdiStartBytes, &actualPendOffset);
                        XDEBUG_TRACE1_2("VFListId=%#x vfile_index=%d start updated.", VFListId, vfile_index);

                        /* Set VFList vfile data in list */
                        sysStatus = MFS_STORAGE_VFListSetVFData(VFListId, vfile_index, &VFListVFData);
                        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListSetVFData failed for entityId=%#x vfile_index=%d",
                            VFListId, vfile_index);
                    }
                }
                else /* some other error */
                {
                    XDEBUG_ERR2_0("MFS_STORAGE_VFListGetVFListId failed.");
                }
            }
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_ResumeRecordingSession (MSM_MFS_VFILE_HANDLE vfile_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA          vfileData;
    MFS_STORAGE_SHREC_DATA          shrecData;
    MSM_MFS_ENTITY_DESC            *pVfileDesc;
    XI64                            invalid64;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_ResumeRecordingSession");
    XDEBUG_TRACE1_1("Starting for vfile handle=%d", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    /* First of all check if the client calls with a write handle.
       If not, it doesn't have the required permissions to create
       a locator for the shrec.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus) && (!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(vfile_handle)))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        XDEBUG_ERR2_1(" wrong permissions: vfileHandle=%#x", vfile_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x ", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileId=%#x", pVfileDesc->entityId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pVfileDesc->dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x",
            vfileData.vfileShrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            XDEBUG_ERR1_4(" Can't resume recording according to shrecType=%d, vfileHandle=%#x, vfileId=%#x, shrecId=%#x",
                shrecData.shrecType, vfile_handle, pVfileDesc->entityId, shrecData.shrecId);
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(XTRUE == MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime))
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("vfile %#x is already recording", pVfileDesc->entityId);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        MFSUTIL_SetInvalid64(&invalid64);
        sysStatus = MFSUTIL_SetVfileEnd(pVfileDesc->dbConId, pVfileDesc->entityId, &invalid64, &invalid64);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetVfileEnd failed");
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_StopRecordingSession (MSM_MFS_VFILE_HANDLE vfile_handle)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MFS_STORAGE_SHREC_DATA      shrecData;
    MSM_MFS_ENTITY_DESC         *pVfileDesc;
    XI64                        vfileEndTime;
    XI64                        vfileEndOffset;
    XBOOL                       bStoreMdiIndex = XTRUE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_StopRecordingSession");
    XDEBUG_TRACE1_1(" is starting for vfileHandle=%#x", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    /* First of all check if the client calls with a write handle.
       If not, it doesn't have the required permissions to create
       a locator for the shrec.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus) && (!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(vfile_handle)))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        XDEBUG_ERR2_1(" wrong permissions: vfileHandle=%#x", vfile_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus," MFS_STORAGE_GetVfileData failed for vfileId=%#x", pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime) == XFALSE)
        {
            XDEBUG_WARN1_0("Session already stopped");
            sysStatus = MSM_MFS_STATUS_VFILE_RECORD_SESSION_NOT_ACTIVE;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pVfileDesc->dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus," MFS_STORAGE_GetShrecData failed for shrecID=%#x !", vfileData.vfileShrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* get the end of the recording and update the vfile DB data */
        sysStatus = MFSUTIL_GetPhysicalEnd (pVfileDesc->dbConId, &shrecData, bStoreMdiIndex, &vfileEndTime, &vfileEndOffset);
        XDEBUG_IF_ERROR_2(sysStatus," MFSUTIL_GetPhysicalEnd failed for dbConId=%#x, vfileID=%#x",
            pVfileDesc->dbConId, pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetVfileEnd(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileEndTime, &vfileEndOffset);
        XDEBUG_IF_ERROR_0(sysStatus,"MFSUTIL_SetVfileEnd failed");
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_IsRecording (MSM_MFS_VFILE_HANDLE   vfile_handle,
                                         bool                  *pIsRecording)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MSM_MFS_ENTITY_DESC         *pVfileDesc;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_IsRecording");
    XDEBUG_TRACE1_1(" vfileHandle=%#x", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus," MFS_STORAGE_GetVfileData failed for vfileId=%#x, dbConId=%#x",
                    pVfileDesc->dbConId,  pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime))
        {
            *pIsRecording = true;
        }
        else
        {
            *pIsRecording = false;
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_Close (MSM_MFS_VFILE_HANDLE vfile_handle)
{

    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pVfile_desc;
    MFS_STORAGE_VFILE_DATA          vfileData;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_Close");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    /* find the descriptor for the specified vfile.  */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfile_desc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1("MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("vfileHandle=%#x, vfileId=%#x", vfile_handle, pVfile_desc->entityId);

        sysStatus = MFS_STORAGE_GetVfileData(pVfile_desc->dbConId, pVfile_desc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "Failed to get vfile data, VfileId - %#x", pVfile_desc->entityId);
    }


    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* check if the counter is already 0 before decreasing it */
        if(pVfile_desc->numOfHighLevelClients == 0U)
        {
            XDEBUG_WARN1_1(" can't decrease more numOfHighLevelClients for vfile %#x",
                vfile_handle);
        }
        else
        {
            /* decrement the number of high level clients */
            pVfile_desc->numOfHighLevelClients --;
        }

        /* check if this vfile is still used by an high level client or by MFS Low.
        If not, close the entity in storage and release the descriptor. */
        if((pVfile_desc->numOfHighLevelClients == 0U)
            && (pVfile_desc->bUsedByMfsLow == XFALSE))
        {
#ifdef MFS_DEBUG
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_STORAGE_PrintVfileDataHeader();
                XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_PrintVfileDataHeader failed");
            }
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_STORAGE_PrintVfileData(&vfileData);
                XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_PrintVfileData failed");
            }
#endif /* MFS_DEBUG */

            XDEBUG_TRACE1_2(" num of high level client = %d for vfileId %#x",
                pVfile_desc->numOfHighLevelClients,
                pVfile_desc->entityId);

            if (pVfile_desc->bToBeDeleted == XTRUE)
            {
                XDEBUG_TRACE1_1("Vfile=%#x is marked to deleted", pVfile_desc->entityId);

                if(SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    sysStatus = MFSHI_DeleteVfileEntity(pVfile_desc->dbConId, &vfileData);
                    XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_DeleteVfileEntity failed vfileID=%#x", vfileData.vfileId);
                }
            }
            else
            {
                sysStatus = MFSHI_ReleaseDescByHandle (vfile_handle);
                XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_ReleaseDescByHandle failed for vfileHandle=%#x",vfile_handle);
            }
        }
        else
        {
            XDEBUG_TRACE1_2(" num of high level clients=%d / bUsedByMfsLow=%d",
                pVfile_desc->numOfHighLevelClients,
                pVfile_desc->bUsedByMfsLow);

            /* if the write handle then close it so it can be reopened if a read handle is still open */
            if (pVfile_desc->writeHandle == vfile_handle)
            {
                pVfile_desc->writeHandle = MSM_MFS_HANDLE_ILLEGAL;
            }
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_Close (MSM_MFS_SHREC_HANDLE shrec_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_Close");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_Shrec_Close(shrec_handle);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_Shrec_Close failed for shrec_handle=%#x", shrec_handle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);
    return sysStatus;
}

static SYSTEM_STATUS MFSHI_Shrec_Close (MSM_MFS_SHREC_HANDLE shrec_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pShrecDesc;
    MFS_STORAGE_ENTITY_ID           shrecId;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_Shrec_Close");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for shrecHandle=%#x", shrec_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2(" is starting with shrecHandle=%#x, shrecId=%#x", shrec_handle, pShrecDesc->entityId);

        /* check if the counter is already 0 before decreasing it */
        if(pShrecDesc->numOfHighLevelClients == 0U)
        {
            XDEBUG_WARN1_1(" can't decrease more numOfHighLevelClients for shrec %#x",
                pShrecDesc->entityId);
        }
        else
        {
            /* decrement the number of high level clients */
            pShrecDesc->numOfHighLevelClients --;
        }

        /* check if this shrec is still used by an high level client or by MFS Low.
        If not, close the entity in storage and release the descriptor. */
        if(    (pShrecDesc->numOfHighLevelClients == 0U)
            && (pShrecDesc->bUsedByMfsLow == XFALSE))
        {

#ifdef MFS_DEBUG
            MFS_STORAGE_SHREC_DATA          shrecData;
            /* Get the shrec data and print it */
            sysStatus = MFS_STORAGE_GetShrecData(pShrecDesc->dbConId, pShrecDesc->entityId,&shrecData);
            XDEBUG_IF_WARN_1(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x", pShrecDesc->entityId);
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_STORAGE_PrintShrecDataHeader();
                XDEBUG_IF_WARN_1(sysStatus, " MFS_STORAGE_PrintShrecDataHeader failed for shrecId=%#x", pShrecDesc->entityId);
            }
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_STORAGE_PrintShrecData(&shrecData);
                XDEBUG_IF_WARN_1(sysStatus, " MFS_STORAGE_PrintShrecData failed for shrecId=%#x", pShrecDesc->entityId);
            }
#endif /* MFS_DEBUG */

            shrecId = pShrecDesc->entityId;
            dbConId = pShrecDesc->dbConId;

            sysStatus = MFSHI_ReleaseDescByHandle (shrec_handle);
            XDEBUG_IF_WARN_1(sysStatus, " MFSHI_ReleaseDescByHandle failed for shrecHandle=%#x", shrec_handle);

            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* Check if shrec marked to delete & delete it */
                sysStatus = MFSHI_CheckAndDeleteShrec(dbConId, shrecId);
                XDEBUG_IF_WARN_2(sysStatus, " MFSHI_CheckAndDeleteShrec failed for shrecId=%#x, dbConId=%#x",
                        shrecId, dbConId);
            }
        }
        else
        {
            XDEBUG_TRACE1_2("Num of high level clients=%d / b_used_by_mfs_low=%d",
                pShrecDesc->numOfHighLevelClients,
                pShrecDesc->bUsedByMfsLow);

            /* if the write handle then close it so it can be reopened if a read handle is still open */
            if (pShrecDesc->writeHandle == shrec_handle)
            {
                pShrecDesc->writeHandle = MSM_MFS_HANDLE_ILLEGAL;
            }
        }

    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_0("Succeeded !");
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_Clone_By_Handle (MSM_MFS_VFILE_HANDLE          original_vfile_handle,
                                             uint32_t                      options,
                                             const MSM_MFS_PRIVATE_DATA   *pNew_private_data,
                                             MSM_MFS_VFILE_HANDLE         *pNew_vfile_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pVfileDesc;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_Clone_By_Handle");
    XDEBUG_TRACE1_2(" is starting with org vfileHandle=%#x, options=%d", original_vfile_handle, options);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (original_vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_1("MFSHI_GetDescByHandle failed with org vfileHandle=%#x",
                original_vfile_handle);
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_CloneVfile(pVfileDesc->dbConId, pVfileDesc->entityId, (unsigned long)options, pNew_vfile_handle);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_CloneVfile failed for vfileID=%#x", pVfileDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_Clone_By_Locator (SYSTEMLOCATOR_Handle           original_vfile_locator,
                                              uint32_t                       options,
                                              const MSM_MFS_PRIVATE_DATA    *pNew_private_data,
                                              MSM_MFS_VFILE_HANDLE          *pNew_vfile_handle)
{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId;
    MFS_STORAGE_ENTITY_ID                orgVfileId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_Clone_By_Locator");
    XDEBUG_TRACE1_2(" is starting with org vfileLoc=%d, options=%d", original_vfile_locator, options);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* get the vfile Id from the locator. The vfile ID is necessary in order
           to call the local function MFSHI_CloneVfile()
        */
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (original_vfile_locator, &orgVfileId);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetVfileIdByVfileLocator failed with locator=%d", original_vfile_locator);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (original_vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed with locator=%d", original_vfile_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_CloneVfile(dbConId, orgVfileId, (unsigned long)options, pNew_vfile_handle);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_CloneVfile failed for org vfileID=%#x, dbConId=%#x", orgVfileId, dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetDuration_By_Locator (const SYSTEMLOCATOR_Handle           vfile_locator,
                                                    xint64_t                                *pDuration)
{

    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    int                                 semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               vfileId;
    MFS_STORAGE_VFILE_DATA              vfileData;
    XI64                                vfileDuration;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_Clone_By_Locator");
    XDEBUG_TRACE1_1(" is starting with vfileLoc=%d", vfile_locator);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* get the vfile ID from the locator. This is necessary in order
           to call MFS Algebra to make the calculation.
        */
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetVfileIdByVfileLocator with vfileLoc=%d", vfile_locator);
        }
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileLoc=%d", vfile_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileID=%#x", vfileId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetVfileDurationById(dbConId, &vfileData, &vfileDuration);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSHI_GetVfileDurationById failed for vfileID=%#x, dbConId=%#x",
            vfileData.vfileId, dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("vfileId=%#x returns duration=%s", vfileId,
            MFS_UTIL_XI64ToChar(&vfileDuration, buff1));
        XI64_to_xint64_t(&vfileDuration, pDuration);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetDuration_By_Handle (const MSM_MFS_VFILE_HANDLE        vfile_handle,
                                                   xint64_t                         *pDuration)
{

    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MSM_MFS_ENTITY_DESC        *pVfileDesc;
    XI64                        vfileDuration;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_GetDuration_By_Handle");
    XDEBUG_TRACE1_1(" is starting for vfileHandle=%#x ", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_TRACE1_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x ", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileID=%#x", pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetVfileDurationById(pVfileDesc->dbConId, &vfileData, &vfileDuration);
        XDEBUG_IF_ERROR_2(sysStatus," MFSHI_GetVfileDurationById failed for vfileID=%#x, dbConId=%#x ",
            vfileData.vfileId,
            pVfileDesc->dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("vfileId=%#x returns duration=%s", pVfileDesc->entityId,
            MFS_UTIL_XI64ToChar(&vfileDuration, buff1));
        XI64_to_xint64_t(&vfileDuration, pDuration);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS   MSM_MFS_Shrec_Open (SYSTEMLOCATOR_Handle        shrec_locator,
                                    MSM_MFS_SHREC_HANDLE       *pShrec_handle)
{

    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID                shrecId;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_Open");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("shrecLoc=%d, shrecId=%#x ", shrec_locator, shrecId);

        sysStatus = MFSHI_OpenEntity (dbConId, shrecId,
            E_MSM_MFS_FILE_PERMISSION_READ,
            MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC,
            pShrec_handle);

        XDEBUG_IF_ERROR_2(sysStatus, " MFSHI_OpenEntity failed for shrecId=%#x, dbConId=%#x", shrecId, dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS   MSM_MFS_Vfile_Open (SYSTEMLOCATOR_Handle                vfile_locator,
                                    MSM_MFS_FILE_PERMISSION             file_permission,
                                    MSM_MFS_VFILE_HANDLE               *pVFile_handle)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    int                                 semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               vfileId;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_Open");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdAndDbConIdWithVfileLoc(vfile_locator, &vfileId, &dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3(" is starting with vfileLoc=%d, vfileId=%#x, dbConId=%#x", vfile_locator, vfileId, dbConId);

        sysStatus = MFSHI_OpenEntity (dbConId, vfileId,
            file_permission,
            MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
            pVFile_handle);

        XDEBUG_IF_ERROR_2(sysStatus, " MFSHI_OpenEntity failed for vfileID=%#x, dbCOnId=%#x ", vfileId, dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_Delete(SYSTEMLOCATOR_Handle         vfile_locator)
{

    SYSTEM_STATUS             sysStatus = MSM_MFS_STATUS_OK;
    int                       semStatus = NDS_OS_STATUS_OK;

    MFS_STORAGE_ENTITY_ID     vfileId;
    MFS_STORAGE_VFILE_DATA    vfileData;
    MFS_STORAGE_DB_CONTEXT_ID dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_Delete");
    XDEBUG_TRACE2_1(" is starting with vfileLoc=%d", vfile_locator);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdAndDbConIdWithVfileLoc(vfile_locator, &vfileId, &dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Get the vfile data in order to call MFSHI_DeleteVfileEntity */
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfile %#x", vfileId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("vfileLoc=%d, vfileId=%#x", vfile_locator, vfileId);
        sysStatus = MFSHI_DeleteVfileEntity(dbConId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_DeleteVfileEntity failed for vfileID=%#x", vfileData.vfileId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_ConvertTimeToOffset (MSM_MFS_SHREC_HANDLE   shrec_handle,
                                                 SYSTEMTIME_TIMEDATE    time_to_convert,
                                                 xint64_t              *pShrec_time_offset)
{
    SYSTEM_STATUS          sysStatus = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA shrecData;
    MSM_MFS_ENTITY_DESC   *pShrecDesc;
    XI64                   absTime;
    XBOOL                  isStarted;
#ifdef MFS_XDEBUG
    MFS_HEX64              buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_ConvertTimeToOffset");
    XDEBUG_TRACE2_2(" is starting for shrecHandle=%#x, UTC time=%d", shrec_handle, time_to_convert);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for shrecHandle=%#x", shrec_handle);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pShrecDesc->dbConId, pShrecDesc->entityId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecId=%#x",
                    pShrecDesc->entityId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_IsShrecRecordStarted(pShrecDesc->dbConId, pShrecDesc->entityId, &isStarted);
        if (SYSTEM_STATUS_IS_OK(sysStatus) && (isStarted == XFALSE))
        {
            sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
            XDEBUG_WARN1_1(" ShrecId %#x recording is not started", pShrecDesc->entityId);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {

        sysStatus = MFS_ALGEBRA_ConvertUtcTimeToAbsTime(pShrecDesc->dbConId, &shrecData,
            time_to_convert,
            &absTime);
        XDEBUG_IF_ERROR_3(sysStatus, " MFS_ALGEBRA_ConvertUtcTimeToAbsTime failed: dbConId=%#x, shrecId=%#x, UTC=%d",
            pShrecDesc->dbConId, pShrecDesc->entityId, time_to_convert);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(XI64_to_xint64_t(&absTime, pShrec_time_offset) != 0)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0(" failed to convert the time from XI64 to xint64_t");
        }
        else
        {
            XDEBUG_TRACE1_3(" shrecId=%#x, UTC time=%d converted to absTime=%s",
                pShrecDesc->entityId,
                time_to_convert,
                MFS_UTIL_XI64ToChar(&absTime, buff));
        }
    }


    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_ConvertOffsetToTime (MSM_MFS_SHREC_HANDLE   shrec_handle,
                                                 xint64_t               shrec_offset_to_convert,
                                                 SYSTEMTIME_TIMEDATE   *pTime)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    int                     semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC    *pShrecDesc;
    MFS_STORAGE_SHREC_DATA  shrecData;
    XI64                    shrecStartBound;
    XI64                    shrecEndBound;
    XI64                    absTime;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff;
#endif
    XBOOL                   isStarted;
    XBOOL                   bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_ConvertOffsetToTime");

    xint64_t_to_XI64(&shrec_offset_to_convert, &absTime);

    XDEBUG_TRACE1_2("Starting for shrecHandle=%#x, absTime=%s",
        shrec_handle,
        MFS_UTIL_XI64ToChar(&absTime, buff));

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for shrecHandle=%#x", shrec_handle);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_IsShrecRecordStarted(pShrecDesc->dbConId, pShrecDesc->entityId, &isStarted);
        if (SYSTEM_STATUS_IS_OK(sysStatus) && (isStarted == XFALSE))
        {
            sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
            XDEBUG_WARN1_1(" ShrecId %#x recording is not started", pShrecDesc->entityId);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pShrecDesc->dbConId, pShrecDesc->entityId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecId=%#x",
            pShrecDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64SetLong(&shrecStartBound, 0, 0U);
        sysStatus = MFSUTIL_GetPhysicalEnd (pShrecDesc->dbConId, &shrecData, bStoreMdiIndex, &shrecEndBound, NULL);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetPhysicalEnd failed for dbConId=%#x, shrecId=%#x",
            pShrecDesc->dbConId, shrecData.shrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {

        sysStatus = MFS_ALGEBRA_ConvertAbsTimeToUtcTime(pShrecDesc->dbConId, &shrecData,
                                            shrecStartBound,
                                            shrecEndBound,
                                            absTime,
                                            pTime);
        XDEBUG_IF_ERROR_3(sysStatus, "MFS_ALGEBRA_ConvertAbsTimeToUtcTime failed: dbConId=%#x, shrecId=%#x, absTime=%s",
            pShrecDesc->dbConId, shrecData.shrecId,
            MFS_UTIL_XI64ToChar(&absTime, buff));
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_4( "MFS_ALGEBRA_ConvertAbsTimeToUtcTime returned: dbConId=%#x, shrecId=%#x, absTime=%s, utc=%d",
            pShrecDesc->dbConId, shrecData.shrecId,
            MFS_UTIL_XI64ToChar(&absTime, buff),
            *pTime);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetStart (MSM_MFS_VFILE_HANDLE  vfile_handle,
                                      MSM_REF_POINT         relative_to,
                                      MSM_VFILE_POSITION       *pVfile_start)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC         *pVfileDesc;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MSM_VFILE_POSITION          curPos;
    XI64                        offset64;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_GetStart");

    XDEBUG_TRACE1_2(" vfile_handle %d, relative_to %d...",
        vfile_handle, relative_to);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfile_handle %#x",
                vfile_handle);

        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x",
            pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        curPos.offset = 0;
        curPos.relative_to = MSM_REF_POINT_VSTART;

        sysStatus = MSM_ALGEBRA_VFile_ConvertPosition(pVfileDesc->dbConId, &vfileData,
            curPos,
            relative_to,
            pVfile_start);
        XDEBUG_IF_ERROR_2(sysStatus, "MSM_ALGEBRA_VFile_ConvertPosition failed: vfileID=%#x, relative_to=%d",
            vfileData.vfileId,
            relative_to);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        xint64_t_to_XI64(&pVfile_start->offset, &offset64);
            XDEBUG_TRACE1_3("MSM_ALGEBRA_VFile_ConvertPosition returned: vfileID=%#x, relative_to=%d, v-start=%s",
                pVfileDesc->entityId,
                relative_to,
                MFS_UTIL_XI64ToChar(&offset64, buff));
        }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetEnd (MSM_MFS_VFILE_HANDLE    vfile_handle,
                                    MSM_REF_POINT           relative_to,
                                    MSM_VFILE_POSITION         *pVfile_end)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC        *pVfileDesc;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MSM_VFILE_POSITION          curPos;
    XI64                        offset64;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_GetEnd");

    XDEBUG_TRACE1_2("vfile_handle %#x, relative_to %d...",
        vfile_handle,
        relative_to);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfile_handle %#x",
                vfile_handle);

        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x",
            pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        curPos.offset = 0;
        curPos.relative_to = MSM_REF_POINT_VEND;

        sysStatus = MSM_ALGEBRA_VFile_ConvertPosition(pVfileDesc->dbConId, &vfileData,
            curPos,
            relative_to,
            pVfile_end);

        XDEBUG_IF_ERROR_2(sysStatus, "MSM_ALGEBRA_VFile_ConvertPosition failed: vfileID=%#x, relative_to=%d",
            vfileData.vfileId,
            relative_to);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(xint64_t_to_XI64(&pVfile_end->offset, &offset64) != 0)
        {
            XDEBUG_WARN1_0(" failed to convert the vend offset from xint64_t to XI64");
        }
        else
        {

            XDEBUG_TRACE1_3("MSM_ALGEBRA_VFile_ConvertPosition returned: vfileId=%#x, relative_to=%d, v-end=%s",
                pVfileDesc->entityId,
                relative_to,
                MFS_UTIL_XI64ToChar(&offset64, buff));
        }
    }


    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetShrec (MSM_MFS_VFILE_HANDLE      vfile_handle,
                                      SYSTEMLOCATOR_Handle     *pShrec_locator)
{

    SYSTEM_STATUS                sysStatus = MSM_MFS_STATUS_OK;
    int                          semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC         *pVfileDesc;
    MFS_STORAGE_ENTITY_ID        shrecId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_GetShrec");
    XDEBUG_TRACE1_1(" is starting for vfileHandle=%#x", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Find the decriptor of the specified vfile */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle for vfileHandle=%#x", vfile_handle);
        }
    }

    /* If the vfile was found, check if this function was already called and so
       if there is already a locator of the shrec. If the locator was already
       created by this function, just return it and don't create a new one.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* if the locator handle in the vfile desc is a valid value, just return it. */
        if(pVfileDesc->shrecLocatorHandle != SYSTEMLOCATOR_ILLEGAL_HANDLE)
        {
            *pShrec_locator = pVfileDesc->shrecLocatorHandle;
        }

        /* If the handle is an illegal value, it means that the locator was not
        created by this function. So, create one.
        */
        else
        {
        /* In order to create the locator, the shrec name and id are necessary.
        Take it from the Storage.
            */
            sysStatus = MFSUTIL_GetVfileShrecId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileShrecId failed for vfileId=%#x", pVfileDesc->entityId);

            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFSUTIL_CreateShrecLocator(pVfileDesc->dbConId, shrecId, &(pVfileDesc->shrecLocatorHandle));
                *pShrec_locator = pVfileDesc->shrecLocatorHandle;
            }
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetSizeBytes(MSM_MFS_VFILE_HANDLE        vfile_handle,
                                         MSM_MFS_SIZE_OPERATIONS     op_size,
                                         xint64_t           *pTotal_bytes,
                                         xint64_t           *pShared_bytes)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MSM_MFS_ENTITY_DESC         *pVfileDesc;
    XI64                        totalBytes;
    XI64                        sharedBytes;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff, buff2;
#endif
    XBOOL                       isInvalid64;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_GetSizeBytes");
    XDEBUG_TRACE1_2(" is starting for vfileHandle=%#x, op=%d", vfile_handle, op_size);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(((op_size == E_MSM_MFS_SIZE_OPERATIONS_TOTAL) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
        && (pTotal_bytes == NULL))
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0(" got a NULL pointer in the 1st out parameter");
    }

    if(((op_size == E_MSM_MFS_SIZE_OPERATIONS_SHARED) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
        && (pShared_bytes == NULL))
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0(" got a NULL pointer in the 2nd out parameter");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_handle);
        }
    }


    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfile %#x", pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        isInvalid64 = MFSUTIL_IsInvalid64(vfileData.vfileMdiStartTime);

        if (isInvalid64 == XTRUE)
        {
            XDEBUG_ERR2_1("Recording of vfile %#x didn't start", pVfileDesc->entityId);
            sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
        }
        /* if the start time is valid, call MFS_ALGEBRA to perform the calculation */
        else
        {
            sysStatus = MFS_ALGEBRA_GetVfileVolumeBytes (pVfileDesc->dbConId, &vfileData,
                op_size,
                &totalBytes,
                &sharedBytes);

            XDEBUG_TRACE1_3("vfileId=%#x, total=%s, shared=%s",  pVfileDesc->entityId,
                MFS_UTIL_XI64ToChar(&totalBytes, buff),
                MFS_UTIL_XI64ToChar(&sharedBytes, buff2));
        }
    }

    /* convert the returned values to xint64_t */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(    ((op_size == E_MSM_MFS_SIZE_OPERATIONS_TOTAL) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
            && (pTotal_bytes != NULL))
        {
            XI64_to_xint64_t(&totalBytes, pTotal_bytes);
        }

        if(    ((op_size == E_MSM_MFS_SIZE_OPERATIONS_SHARED) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
            && (pShared_bytes != NULL))
        {
            XI64_to_xint64_t(&sharedBytes, pShared_bytes);
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetListSizeBytes(const SYSTEMLOCATOR_Handle    *pVfile_locators,
                                             unsigned int                  num_locators,
                                             MSM_MFS_LIST_SIZE_OPERATIONS  operation,
                                             xint64_t                      *pTotal_bytes)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    XI64                            totalBytes;
    XBOOL                           bufAllocated = XFALSE;
    MFS_STORAGE_ENTITY_ID           *pVfileIdsArray;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId, tempDbConId;
    unsigned int           i;
#ifdef MFS_XDEBUG
    MFS_HEX64              buff1;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_GetListSizeBytes");
    XDEBUG_TRACE1_0(" is starting ...");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    /* check in and out parameters. if there is an error in one of them,
       no need to check the others.
    */
    if(pVfile_locators == NULL)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0(" got a NULL pointer in the in parameter");
    }

    if(num_locators == 0U)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1(" got a wrong number of locators: %u",  num_locators);
    }

    if(pTotal_bytes == NULL)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0(" got a NULL pointer in the out parameter");

    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSMemAlloc (((XULONG)num_locators * sizeof(MFS_STORAGE_ENTITY_ID)) , (void**)(&pVfileIdsArray));
        XDEBUG_IF_ERROR_1(sysStatus, "MFSMemAlloc failed to allocate pVfileIdsArray of length %d", num_locators);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        bufAllocated = XTRUE;
    }


    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (pVfile_locators[0], &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed for vfileLoc = %d", pVfile_locators[0]);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        for (i=0U; i<num_locators; i++)
        {
            sysStatus = MFSUTIL_GetVfileIdByVfileLocator (pVfile_locators[i],
                &pVfileIdsArray[i]);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed for vfileLoc = %d", pVfile_locators[i]);

            sysStatus = MFSUTIL_GetDbConIdByVfileLocator (pVfile_locators[i], &tempDbConId);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed for vfileLoc = %d", pVfile_locators[i]);

            if(SYSTEM_STATUS_IS_OK(sysStatus) && (tempDbConId != dbConId))
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_2(" the vfile are not all from the same disk (tempDbConId=%#x, dbConId=%#x) !!",
                    tempDbConId, dbConId);
            }
        }
    }


    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_ALGEBRA_GetVfileTotalVolumeBytes (dbConId, pVfileIdsArray,
            num_locators,
            operation,
            &totalBytes);

        XDEBUG_IF_ERROR_2(sysStatus, "MFS_ALGEBRA_GetVfileTotalVolumeBytes failed (numLocators=%d, op=%d)", num_locators, operation);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_1("returns %s", MFS_UTIL_XI64ToChar(&totalBytes, buff1));
        XI64_to_xint64_t(&totalBytes, pTotal_bytes);
    }

    /* release the buffer if it was allocated previously */
    if(bufAllocated == XTRUE)
    {
        MFSMemFree ((void**)(&pVfileIdsArray));
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_VFile_Convert(const SYSTEMLOCATOR_Handle              vfile_locator,
                                    MSM_UNITS                               from_unit,
                                    MSM_REF_POINT                           from_ref_point,
                                    MSM_UNITS                               to_units,
                                    MSM_REF_POINT                           to_ref_point,
                                    MSM_POSITION                           *pPosition)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MFS_STORAGE_ENTITY_ID       vfileId;
    XBOOL                       isInvalid;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_Convert");
    XDEBUG_TRACE1_0(" is starting ...");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetVfileIdByVfileLocator failed for vfileLoc=%d", vfile_locator);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetDbConIdByVfileLocator failed for vfileLoc=%d", vfile_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_5(" vfileId=%#x, fromUnit=%d, fromRefPoint=%d, to_unit=%d, toRefPoint=%d",
            vfileId,
            from_unit,
            from_ref_point,
            to_units,
            to_ref_point);

        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileId=%#x, dbConId=%#x", vfileId, dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        isInvalid = MFSUTIL_IsInvalid64(vfileData.vfileMdiStartTime);

        if(isInvalid == XTRUE)
        {
            XDEBUG_ERR2_1("Record didn't start for vfile %#x", vfileId);
            sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
        }
        else
        {
            sysStatus = MSM_ALGEBRA_VFile_Convert(dbConId, &vfileData,
                from_unit,
                from_ref_point,
                to_units,
                to_ref_point,
                pPosition);

            XDEBUG_IF_ERROR_5(sysStatus, "MSM_ALGEBRA_VFile_Convert failed: vfileID=%#x,fromUnit=%d, fromRefPoint=%d, to_unit=%d, toRefPoint=%d",
                vfileData.vfileId,
                from_unit,
                from_ref_point,
                to_units,
                to_ref_point);
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}
/*===========================================================================*/

SYSTEM_STATUS MSM_MFS_Vfile_IsCompleteHole (MSM_MFS_VFILE_HANDLE        vfile_handle,
                                            bool                       *pIsCompleteHole)
{

    SYSTEM_STATUS                    sysStatus = MSM_MFS_STATUS_OK;
    int                              semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pVfileDesc;
    MFS_STORAGE_VFILE_DATA           vfileData;
    int                              numSegs;
    MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData = NULL;
    XBOOL                            bBuffAllocated = XFALSE;
    XBOOL                            isCompleteHole;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_IsEmpty");
    XDEBUG_TRACE1_1(" starts for vfile handle=%d", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if( pIsCompleteHole == NULL)
    {
        XDEBUG_ERR2_0(" pIsEmpty is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x ", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileId=%#x", pVfileDesc->entityId);
    }


    /* Get the information about all segs (sorted by start time) */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetSegmentsOfShrecOrderedByTime(pVfileDesc->dbConId, vfileData.vfileShrecId, 0, NULL, &numSegs, &pShrecSegData, &bBuffAllocated);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetSegmentsOfShrecOrderedByTime for shrecId=%#x, dbConId=%#x", vfileData.vfileShrecId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_VfileIsCompleteHole (&vfileData, numSegs, pShrecSegData, &isCompleteHole);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_VfileIsEmpty for vfileId=%#x", vfileData.vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(isCompleteHole == XTRUE)
        {
            *pIsCompleteHole = true;
        }
        else
        {
            *pIsCompleteHole = false;
        }
    }

    if(bBuffAllocated == XTRUE)
    {
        MFSMemFree ((void**)(&pShrecSegData));
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_Append (SYSTEMLOCATOR_Handle    shrec_locator,
                                    MSM_MFS_SHREC_HANDLE    *pShrec_handle)
{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID                shrecId;
    MSM_MFS_ENTITY_DESC                 *pShrecDesc;
    MFS_STORAGE_SHREC_DATA               shrecData;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId;
    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_Append");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x",
            shrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            XDEBUG_ERR1_3(" Can't append according to shrecType=%d, shrecLoc=%d, shrecId=%#x",
                shrecData.shrecType, shrec_locator, shrecId);
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        }
    }



    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3(" is starting for shrecLoc=%d, shrecId=%#x, dbConId=%#x", shrec_locator, shrecId, dbConId);

        sysStatus = MFSHI_OpenEntity (dbConId, shrecId,
                                    E_MSM_MFS_FILE_PERMISSION_WRITE,
                                    MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC,
                                    pShrec_handle);

        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_OpenEntity failed for shrecId=%#x, dbConId=%#x", shrecId, dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (*pShrec_handle, &pShrecDesc);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_GetDescByHandle failed for shrecHandle=%#x (shrecId=%#x)", *pShrec_handle, shrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pShrecDesc->bIsAppend = XTRUE;
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_Append (SYSTEMLOCATOR_Handle     vfile_locator,
                                    MSM_MFS_VFILE_HANDLE    *pVFile_handle)


{
    SYSTEM_STATUS                        sysStatus = MSM_MFS_STATUS_OK;
    int                                  semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC                 *pVfileDesc;
    MFS_STORAGE_ENTITY_ID                vfileId;
    MFS_STORAGE_DB_CONTEXT_ID            dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_Append");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetVfileIdByVfileLocator failed for vfile locator = %d...",
                vfile_locator);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed for vfileLoc=%d.",
                vfile_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3("vfileLocator = %d, vfileId=%#x, dbConId=%#x", vfile_locator, vfileId, dbConId);

        sysStatus = MFSHI_OpenEntity (dbConId, vfileId,
                                    E_MSM_MFS_FILE_PERMISSION_WRITE,
                                    MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
                                    pVFile_handle);

        XDEBUG_IF_ERROR_2(sysStatus, " MFSHI_OpenEntity failed for vfileID=%#x, dbConId=%#x", vfileId, dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (*pVFile_handle, &pVfileDesc);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSHI_GetDescByHandle failed for vfileHandle=%#x (vfileID=%#x)", *pVFile_handle, vfileId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVfileDesc->bIsAppend = XTRUE;
    }


    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_CloneSegment (MSM_MFS_SHREC_HANDLE              shrec_handle,
                                          MSM_VFILE_POSITION                start_segment_offset,
                                          MSM_VFILE_POSITION                end_segment_offset,
                                          uint32_t                          options,
                                          MSM_MFS_REQUEST_MODE              mode,
                                          const MSM_MFS_PRIVATE_DATA       *pPrivate_data,
                                          MSM_MFS_VFILE_HANDLE  *           pVFile_handle)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK, tempStatus;
    int                         semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC        *pVfileDesc;
    MSM_MFS_ENTITY_DESC        *pShrecDesc;
    XI64                        start, end,  requestedStart, requestedEnd, startByte, endByte;
    MFS_STORAGE_SHREC_DATA      shrecData;
    MFS_STORAGE_VFILE_DATA      vfileData;
    XBOOL                       inTransaction = XFALSE;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1, buff2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_CloneSegment");

    xint64_t_to_XI64(&start_segment_offset.offset, &requestedStart);
    xint64_t_to_XI64(&end_segment_offset.offset, &requestedEnd);

    XDEBUG_TRACE1_7("Start: shrec_handle=%#x, start_segment_offset: relative=%d/offset=%s, end_segment_offset: relative=%d/offset=%s, opt=%d, mode=%d",
        shrec_handle,
        start_segment_offset.relative_to,
        MFS_UTIL_XI64ToChar(&requestedStart, buff1),
        end_segment_offset.relative_to,
        MFS_UTIL_XI64ToChar(&requestedEnd, buff2),
        options,
        mode);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
            XDEBUG_ERR2_1("MFSHI_GetDescByHandle failed for shrec_handle=%#x", shrec_handle);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pShrecDesc->dbConId, pShrecDesc->entityId, &shrecData);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%#x",
            pShrecDesc->entityId, pShrecDesc->dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            XDEBUG_ERR1_2(" Can't clone a segment of a legacy shrec: shrecType=%d, shrecId=%#x",
                shrecData.shrecType, shrecData.shrecId);
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        }
    }

    /* For garbage collection find here the max possible range in case of best effort */

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSGC_GetMaxCloneRange(pShrecDesc->dbConId, pShrecDesc->entityId,
            &requestedStart, &requestedEnd,
            &start, &end);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSGC_GetMaxCloneRange failed for shrecId=%#x", pShrecDesc->entityId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XI64GR(&start, &requestedStart))
        {
            if (mode == E_MSM_MFS_REQUEST_MODE_BEST_EFFORT)
            {
                XDEBUG_TRACE1_3("Requested start is beyond valid segment: start=%s, requestedStart=%s, mode=%d",
                    MFS_UTIL_XI64ToChar(&start, buff1),
                    MFS_UTIL_XI64ToChar(&requestedStart, buff2),
                    mode);

                requestedStart = start;
            }
            else
            {
                sysStatus = MSM_MFS_STATUS_GC_HOLE_REACHED;
                XDEBUG_ERR2_3("Requested start is beyond valid segment: start=%s, requestedStart=%s, mode=%d",
                    MFS_UTIL_XI64ToChar(&start, buff1),
                    MFS_UTIL_XI64ToChar(&requestedStart, buff2),
                    mode);
            }
        }
        if (XI64GR(&requestedEnd, &end))
        {
            if (mode == E_MSM_MFS_REQUEST_MODE_BEST_EFFORT)
            {
                XDEBUG_TRACE2_3("Requested end is beyond valid segment: end=%s, requestedEnd=%s, mode=%d",
                    MFS_UTIL_XI64ToChar(&end, buff1),
                    MFS_UTIL_XI64ToChar(&requestedEnd, buff2),
                    mode);

                requestedEnd = end;
            }
            else
            {
                sysStatus = MSM_MFS_STATUS_GC_HOLE_REACHED;
                XDEBUG_ERR2_3("Requested end is beyond valid segment: end=%s, requestedEnd=%s, mode=%d",
                    MFS_UTIL_XI64ToChar(&end, buff1),
                    MFS_UTIL_XI64ToChar(&requestedEnd, buff2),
                    mode);
            }
        }
    }

    /* Update the new boundaries of the vfile */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSALG_ConvertAbsTimeToBytes(pShrecDesc->dbConId, &shrecData,
            requestedStart, &startByte);
        XDEBUG_IF_ERROR_3(sysStatus, "MFSALG_ConvertAbsTimeToBytes failed: dbConId=%#x, shrecId=%#x, absTime=%s",
            pShrecDesc->dbConId,shrecData.shrecId, MFS_UTIL_XI64ToChar(&requestedStart, buff1));

    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSALG_ConvertAbsTimeToBytes(pShrecDesc->dbConId, &shrecData,
            requestedEnd, &endByte);
        XDEBUG_IF_ERROR_3(sysStatus, "MFSALG_ConvertAbsTimeToBytes failed: dbConId=%#x, shrecId=%#x, absTime=%s",
            pShrecDesc->dbConId, shrecData.shrecId, MFS_UTIL_XI64ToChar(&requestedEnd, buff1));
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(pShrecDesc->dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }


    /* If all checks are ok then create vfile and update the fields */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_CreateVfile(pShrecDesc->dbConId, pPrivate_data, &pVfileDesc);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_CreateVfile failed ");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pVFile_handle = pVfileDesc->writeHandle;

        /* create the vfile entity with all its data */
        vfileData.vfileId = pVfileDesc->entityId;
        vfileData.vfileShrecId = pShrecDesc->entityId;
        vfileData.isTemp = (options & (MSM_MFS_VCREATE_OPT_TEMP|MSM_MFS_VCREATE_OPT_QUERY)) ? XTRUE : XFALSE;

        XI64Set (&(vfileData.vfileMdiStartTime), &requestedStart);
        XI64Set (&(vfileData.vfileMdiEndTime), &requestedEnd);
        XI64Set (&(vfileData.vfileMdiStartBytes), &startByte);
        XI64Set (&(vfileData.vfileMdiEndBytes), &endByte);
        vfileData.vfileStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;

        sysStatus = MFS_STORAGE_CreateVfileEntity(pVfileDesc->dbConId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateVfileEntity failed for vfileID=%#x", vfileData.vfileId);
    }

    if (inTransaction == XTRUE)
    {
        if(SYSTEM_STATUS_IS_OK(sysStatus)) {
            tempStatus = MFS_STORAGE_EndDBTransaction(pShrecDesc->dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, " MFS_STORAGE_EndDBTransaction failed");
            if (!SYSTEM_STATUS_IS_OK(tempStatus))
            {
                sysStatus = tempStatus;
            }
        } else {
            tempStatus = MFS_STORAGE_RollbackDBTransaction(pShrecDesc->dbConId, true);
        }

        inTransaction = XFALSE;
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_TrimStart (MSM_MFS_VFILE_HANDLE vfile_handle,
                                       MSM_VFILE_POSITION       requested_offset,
                                       MSM_REF_POINT          relative_to,
                                       MSM_VFILE_POSITION    *pNew_offset)
{
    return MFSHI_Trim(vfile_handle, requested_offset, relative_to, pNew_offset, XTRUE);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_TrimEnd (MSM_MFS_VFILE_HANDLE   vfile_handle,
                                     MSM_VFILE_POSITION     requested_offset,
                                     MSM_REF_POINT        relative_to,
                                     MSM_VFILE_POSITION  *pNew_offset)

{
    return MFSHI_Trim(vfile_handle, requested_offset, relative_to, pNew_offset, XFALSE);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_ExtendStart (MSM_MFS_VFILE_HANDLE   vfile_handle,
                                         MSM_VFILE_POSITION     requested_offset,
                                         MSM_MFS_REQUEST_MODE    mode,
                                         MSM_REF_POINT        relative_to,
                                         MSM_VFILE_POSITION  *pNew_offset)
{
    return MFSHI_Extend(vfile_handle, requested_offset, mode, relative_to, pNew_offset, XTRUE);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_ExtendEnd (MSM_MFS_VFILE_HANDLE vfile_handle,
                                       MSM_VFILE_POSITION       requested_offset,
                                       MSM_MFS_REQUEST_MODE    mode,
                                       MSM_REF_POINT          relative_to,
                                       MSM_VFILE_POSITION     *pNew_offset)
{
    return MFSHI_Extend(vfile_handle, requested_offset, mode, relative_to, pNew_offset, XFALSE);
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Vfile_GetMaxExtendBoundaries (MSM_MFS_VFILE_HANDLE    vfile_handle,
                                                    MSM_REF_POINT           relative_to,
                                                    MSM_VFILE_POSITION     *pMax_vfile_start,
                                                    MSM_VFILE_POSITION     *pMax_vfile_end)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    int                     semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC    *pVfileDesc;
    MFS_STORAGE_VFILE_DATA  vfileData;
    MFS_STORAGE_SHREC_DATA  shrecData;
    XI64                    start, end,  vfileStart, vfileEnd, shrecStart, shrecEnd;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff1;
#endif
    XBOOL                   bStoreMdiIndex = XTRUE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Vfile_GetMaxExtendBoundaries");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    XDEBUG_TRACE1_2("vfile_handle %#x relative_to %d", vfile_handle, relative_to);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfile_handle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileId=%#x, dbConId=%#x",
            vfileData.vfileId, pVfileDesc->dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pVfileDesc->dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%#x",
            vfileData.vfileShrecId, pVfileDesc->dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileBoundaries(pVfileDesc->dbConId, &vfileData, &vfileStart, &vfileEnd);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetVfileBoundaries failed: vfileID=%#x", vfileData.vfileId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetPhysicalEnd(pVfileDesc->dbConId, &shrecData, bStoreMdiIndex, &shrecEnd, NULL);
        XI64SetLong(&shrecStart, 0, 0U);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSGC_GetMaxCloneRange(pVfileDesc->dbConId, vfileData.vfileShrecId,
            &shrecStart, &shrecEnd,
            &start, &end);
        XI64Set(&start, MIN64(&vfileStart, &start));
        XI64Set(&end, MAX64(&vfileEnd, &end));
        XDEBUG_IF_ERROR_1(sysStatus, "MFSGC_GetMaxCloneRange failed entityId=%#x", pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSALG_ConvertAbsTimeToVfileTime(pVfileDesc->dbConId, &vfileData, start, relative_to, pMax_vfile_start);
        XDEBUG_IF_ERROR_2(sysStatus, "ConvertAbsTimeToVfileTime failed for start=%s entityId=%#x",
            MFS_UTIL_XI64ToChar(&start, buff1),
            pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSALG_ConvertAbsTimeToVfileTime(pVfileDesc->dbConId, &vfileData, end, relative_to, pMax_vfile_end);
        XDEBUG_IF_ERROR_2(sysStatus, "ConvertAbsTimeToVfileTime failed for end=%s entityId=%#x",
            MFS_UTIL_XI64ToChar(&end, buff1),
            pVfileDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_VFile_ChangeToPermanent(MSM_MFS_VFILE_HANDLE  vfile_handle)
{
    SYSTEM_STATUS                sysStatus = MSM_MFS_STATUS_OK;
    int                          semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_PROP_DATA        aPropData[1];
    MSM_MFS_ENTITY_DESC         *pVfileDesc;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_ChangeToPermanent");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus) && (!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(vfile_handle)))
    {
        sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        XDEBUG_ERR2_1(" wrong permissions for vfileHandle=%#x", vfile_handle);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);

        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1("MFSHI_GetDescByHandle failed for vfile_handle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("vfileHandle=%#x, vfileId=%#x", vfile_handle, pVfileDesc->entityId);

        aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_VFILE_IS_TEMP;
        aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XBOOL;
        aPropData[0].propValue.xboolVal = XFALSE;

        sysStatus = MFS_STORAGE_SetProperties(pVfileDesc->dbConId, pVfileDesc->entityId, pVfileDesc->entityType, aPropData, 1);
        XDEBUG_IF_ERROR_2(sysStatus, "Failed to update DB vfile entry, vfile=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_RegisterDeleteListener (MSM_MFS_DELETE_SHREC_LISTENER   DeleteShrecListener)
{
    SYSTEM_STATUS   status = MSM_MFS_STATUS_OK;
    int             i;
    XBOOL           bFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_RegisterDeleteListener");

    XDEBUG_TRACE1_1("listener=%p", DeleteShrecListener);

    for (i = 0; ((i < MSM_MFS_MAX_LISTENER_CLIENTS) && (bFound == XFALSE)) ; i++)
    {
        if (listener[i] == NULL)
        {
            listener[i] = DeleteShrecListener;
            bFound = XTRUE;
        }
    }

    if (bFound == XFALSE)
    {
        status = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("no more available listener");
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_Shrec_UnregisterDeleteListener (MSM_MFS_DELETE_SHREC_LISTENER DeleteShrecListener)
{
    SYSTEM_STATUS   status = MSM_MFS_STATUS_OK;
    int             i;
    XBOOL           bFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_RegisterDeleteListener");

    XDEBUG_TRACE1_1("listener=%p", DeleteShrecListener);

    for (i = 0; ((i < MSM_MFS_MAX_LISTENER_CLIENTS) && (bFound == XFALSE)) ; i++)
    {
        if (listener[i] == DeleteShrecListener)
        {
            listener[i] = NULL;
            bFound = XTRUE;
        }
    }

    if (bFound == XFALSE)
    {
        status = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("Listener is not registered");
    }

    return status;
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_OpenDBTransaction (void)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;

#ifdef LEGACY_MIGRATION
    MFS_STORAGE_DB_CONTEXT_ID   dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_OpenDBTransaction");
    XDEBUG_TRACE1_0("Starting");

    sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
    XDEBUG_IF_ERROR_0(sysStatus, " MFS_DISKMAN_GetPrimaryDBConId failed");

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, false);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_BeginDBTransaction failed.");
    }

#else
    sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;
#endif

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_CloseDBTransaction (void)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;

#ifdef LEGACY_MIGRATION
    MFS_STORAGE_DB_CONTEXT_ID   dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CloseDBTransaction");
    XDEBUG_TRACE1_0("Starting");

    sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
    XDEBUG_IF_ERROR_0(sysStatus, " MFS_DISKMAN_GetPrimaryDBConId failed");

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_EndDBTransaction(dbConId, false);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_EndDBTransaction failed.");
    }

#else
    sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;
#endif

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_CreateNewEntry (const uint8_t               *pDirName,
                                                    const uint8_t               *pPartitionName,
                                                    MSM_MFS_VFILE_HANDLE        *pVfile_handle)
{

    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;

#ifdef LEGACY_MIGRATION

    MFS_STORAGE_ENTITY_ID       shrecId;
    MFS_LOW_POSITION            startPosition;
    MFS_LOW_POSITION            endPosition;
    MFS_STORAGE_DB_CONTEXT_ID   dbConId;
    uint8_t                     dirPath[MFS_LOW_MAX_PATH_SIZE];
    uint8_t                     dbPath[MFS_LOW_MAX_PATH_SIZE];
    MFS_LOW_FILE_NAME           strName;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateNewEntry");
    XDEBUG_TRACE1_1("directory name: %s", pDirName);

    sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
    XDEBUG_IF_ERROR_0(sysStatus, " MFS_DISKMAN_GetPrimaryDBConId failed");

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_BuildDirPath (dbConId, (const XCHAR *)pPartitionName, (const XCHAR *)pDirName, (XCHAR *)dirPath);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_BuildDirPath failed for partition=%s, dir=%s.", pPartitionName, pDirName);
    }

    /* ask MDI what is the start time/bytes and end time/bytes
      of the recorded legacy event.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_LOW_INTERNAL_GetMdiRecordingBoundaries (dirPath,
                                                                &startPosition,
                                                                &endPosition);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_LOW_INTERNAL_GetMdiRecordingBoundaries failed for dirPath=%s.", dirPath);
    }

   /* find the stream name in the directory and build
      the DB path.
    */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetStreamNameInDir((const XCHAR *)dirPath, strName);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_FindStreamFileInDir failed for dirPath=%s",
            dirPath);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_BuildDBPath ((const XCHAR *)pPartitionName,
                                         (const XCHAR *)pDirName,
                                         (const XCHAR *)strName,
                                         (XCHAR *)dbPath);
        XDEBUG_IF_ERROR_3(sysStatus, " MFSUTIL_BuildDBPath failed. partition=%s, dirName=%s, strName=%s",
            pPartitionName, pDirName, strName);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Create the shrec for the legacy recording */
        sysStatus = MFSHI_CreateLegacyShrec(dbConId, dbPath, &(endPosition.time64), &(endPosition.offset), &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_CreateLegacyShrec failed for dbPath=%s.", dbPath);
    }

    /* Create the vfile */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_CreateLegacyVfile(dbConId, shrecId,
                                            &(startPosition.time64),
                                            &(startPosition.offset),
                                            &(endPosition.time64),
                                            &(endPosition.offset),
                                            pVfile_handle);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_CreateLegacyVfile failed for shrecId=%#x.", shrecId);
    }

#else

    sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;
    *pVfile_handle = MSM_MFS_HANDLE_ILLEGAL;

#endif

    return (sysStatus);
}


/*----------------------------------------------------------------------------*\
msm_mfs_internal.h functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
SYSTEM_STATUS MFS_HIGH_INTERNAL_Init(void)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;   /*function status*/
    int            i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_HIGH_INTERNAL_Init");

    XDEBUG_TRACE1_0("Starting");

    /* Create semaphore - init value - available */
    if (NDS_OS_CreateSemaphore (&msmMfsSemaphore, 1) != NDS_OS_STATUS_OK)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    for (i = 0; i < MSM_MFS_MAX_CONST_NUM_ENTITIES; i++)
    {
        msmMfsEntityDescArray[i].readHandle = MSM_MFS_HANDLE_ILLEGAL;
        msmMfsEntityDescArray[i].writeHandle = MSM_MFS_HANDLE_ILLEGAL;
        msmMfsEntityDescArray[i].entityId = MFS_STORAGE_ENTITY_ID_INVALID;
        msmMfsEntityDescArray[i].entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;
        msmMfsEntityDescArray[i].numOfHighLevelClients = 0U;
        msmMfsEntityDescArray[i].bUsedByMfsLow = XFALSE;
        msmMfsEntityDescArray[i].bToBeDeleted = XFALSE;
        msmMfsEntityDescArray[i].shrecLocatorHandle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
        msmMfsEntityDescArray[i].bIsAppend = XFALSE;
        msmMfsEntityDescArray[i].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    }


    lastUsedWriteHandle = 0U;
    lastUsedReadHandle = 0x80000000;

    for (i = 0; i < MSM_MFS_MAX_LISTENER_CLIENTS; i++)
    {
        listener[i] = NULL;
    }

    MFSUTIL_Init();

    return (sysStatus);
}

SYSTEM_STATUS MFS_HIGH_INTERNAL_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MFS_HIGH_INTERNAL_Term");

    XDEBUG_TRACE1_0("Starting");

    NDS_OS_DestroySemaphore (msmMfsSemaphore);

    return MSM_MFS_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_INTERNAL_entityInUse(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                           MFS_STORAGE_ENTITY_ID                entity_id,
                                           MSM_MFS_INTERNAL_ENTITY_TYPE         entityType)
{

    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pEntityDesc;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_INTERNAL_entityInUse");
    XDEBUG_TRACE1_1("entityId=%#x", entity_id);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor according to the given entity id. */
        sysStatus = MFSHI_GetDescById (dbConId, entity_id, entityType, &pEntityDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1(" MFSHI_GetDescById failed for entityId=%#x", entity_id);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pEntityDesc->bUsedByMfsLow = XTRUE;

        XDEBUG_TRACE1_2(" succeeded to update the descriptor with id=%#x: b_used_by_mfs_low=%d ",
            entity_id,
            pEntityDesc->bUsedByMfsLow);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_INTERNAL_releaseUseEntity(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                MFS_STORAGE_ENTITY_ID               entity_id,
                                                MSM_MFS_INTERNAL_ENTITY_TYPE        entityType)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC        *pEntityDesc;
    MFS_STORAGE_VFILE_DATA      vfileData;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_INTERNAL_releaseUseEntity");
    XDEBUG_TRACE1_1(" is starting entity_id=%#x",entity_id);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor according to the given entity id. */
        sysStatus = MFSHI_GetDescById (dbConId, entity_id, entityType, &pEntityDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_TRACE1_1(" MFSHI_GetDescById failed for entity_id=%#x",entity_id);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pEntityDesc->bUsedByMfsLow = XFALSE;
        /* check if this entity is still used by an high level client.
        If not, check if it should be deleted. */
        if(pEntityDesc->numOfHighLevelClients == 0U)
        {
            switch (pEntityDesc->entityType)
            {
            case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
                /* The call to MFSHI_ReleaseDescById was common for shrec and vfile (after the if/else).
                   But it caused a bug (CQ405222 in multisite) because that MFSHI_CheckAndDeleteShrec was
                   called before MFSHI_ReleaseDescById and MFSHI_CheckAndDeleteShrec called MFSHI_DeleteShrecEntity
                   which called MFSHI_ReleaseDescById in the case it needed to delete the shrec and the desc was
                   still open.
                   So MFSHI_ReleaseDescById has to be called before MFSHI_CheckAndDeleteShrec and so we had to
                   duplicate this call for vfile and shrec in order to call it before MFSHI_CheckAndDeleteShrec.
                   */
                sysStatus = MFSHI_ReleaseDescById (dbConId, entity_id, pEntityDesc->entityType);
                XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_ReleaseDescById failed for entityID=%#x", entity_id);

                /* Check if shrec marked to delete & delete it */
                sysStatus = MFSHI_CheckAndDeleteShrec(dbConId, entity_id);
                XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_CheckAndDeleteShrec failed for shrecId=%#x", entity_id);
                break;

            case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
                if (XTRUE == pEntityDesc->bToBeDeleted)
                {
                    /* Get the vfile data in order to call MFSHI_DeleteVfileEntity */
                    sysStatus = MFS_STORAGE_GetVfileData(dbConId, entity_id, &vfileData);
                    XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetVfileData failed for vfile=%#x, dbConId=%#x",
                        entity_id, dbConId);

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        XDEBUG_TRACE1_1("This vfile is marked to delete - deleting vfile=%#x", entity_id);
                        sysStatus = MFSHI_DeleteVfileEntity(dbConId, &vfileData);
                        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_DeleteVfileEntity failed for vfileID=%#x", vfileData.vfileId);
                    }
                }

                sysStatus = MFSHI_ReleaseDescById (dbConId, entity_id, pEntityDesc->entityType);
                XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_ReleaseDescById failed for entityID=%#x", entity_id);
                break;

            default:
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR1_1("wrong entityType=%d", entityType);
                break;
            }
        }
        else
        {
            XDEBUG_TRACE1_2("num of high level clients=%d / b_used_by_mfs_low=%d",
                pEntityDesc->numOfHighLevelClients,
                pEntityDesc->bUsedByMfsLow);
        }

    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_INTERNAL_getIdAndFileTypeByName (const MFS_LOW_FILE_NAME               entityName,
                                                       MFS_STORAGE_ENTITY_ID                *pEntityId,
                                                       MFS_STORAGE_DB_CONTEXT_ID            *pDbConId,
                                                       MFS_STORAGE_ENTITY_ID                *pShrecId,
                                                       MFS_LOW_FILE_TYPE                    *pFileType)
{
    SYSTEM_STATUS                   sysStatus;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_INTERNAL_getIdAndTypeByName");
    XDEBUG_TRACE1_1(" is starting: name=%s", entityName);

    sysStatus = MFSUTIL_GetFileTypeByName(entityName, pFileType);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetFileTypeByName failed with name=%s", entityName);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(*pFileType == MFS_LOW_FILE_TYPE_SHREC)
        {
            entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC;
        }
        else if( *pFileType == MFS_LOW_FILE_TYPE_VFILE )
        {
            entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE;
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_INVALID_NAME;
            XDEBUG_ERR2_1(" this is not an mfs entity (shrec or vfile): file type=%d",
                *pFileType);
        }
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetIDByName (entityName, entityType, pEntityId, pShrecId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetIDByName failed with name=%s entityType=%d", entityName, entityType);
    }

    /* Get the dbConId needed to call mfs_storage */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByName (entityName, pDbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetDbConIdByName failed for name=%s!", entityName);
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_INTERNAL_shrecIsAppend (SYSTEMLOCATOR_Handle      shrec_locator,
                                              XBOOL                       *pIsAppend)
{
    SYSTEM_STATUS     sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_CONTROL_Shrec_IsAppend");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_shrecIsAppend (shrec_locator,pIsAppend);

        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_1(" MFSHI_shrecIsAppend failed for shrec loc %d...",
                shrec_locator);
        }
        else
        {
            XDEBUG_TRACE1_2(" returned for shrec locator %d, pIsAppend=%d...",
                shrec_locator,
                *pIsAppend);
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MFS_HIGH_INTERNAL_DeleteShrecRowAndFiles (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                        MFS_STORAGE_ENTITY_ID               shrecId)
{
    return MFSHI_DeleteShrecRowAndFiles(dbConId, shrecId);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_HIGH_INTERNAL_DeleteVfile (MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                             const MFS_STORAGE_VFILE_DATA  *pVfileData)
{
    return MFSHI_DeleteVfileEntity(dbConId, pVfileData);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_HIGH_INTERNAL_CheckCloseDescOfDeactDisk (MFS_STORAGE_DB_CONTEXT_ID            dbConId)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC     *pEntityDesc;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_HIGH_INTERNAL_CheckCloseDescOfDeactDisk");
    XDEBUG_TRACE1_1("dbConId = %#x", dbConId);

    for (i=0; i<MSM_MFS_MAX_CONST_NUM_ENTITIES ; i++)
    {
        pEntityDesc = &msmMfsEntityDescArray[i];
        if(pEntityDesc->dbConId == dbConId)
        {
            XDEBUG_WARN1_2(" the descriptor #%d was supposed to be already closed by the higher client (dbConId=%#x) !",
                i, pEntityDesc->dbConId);

            sysStatus = MFSHI_ReleaseDescriptor(pEntityDesc);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_ReleaseDescriptor failed for entityId=%#x", pEntityDesc->entityId);
        }
    }

    return sysStatus;
}

/*----------------------------------------------------------------------------*\
local functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
/* TBD: add a dynamic desc allocation by using MFS_MemAlloc if there is no
decriptor free in the array.
*/
static SYSTEM_STATUS MFSHI_AllocateDesc(MSM_MFS_ENTITY_DESC   **ppEntityDesc)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                    bFound = XFALSE;
    MSM_MFS_ENTITY_DESC     *pEntityDesc;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_AllocateDesc");
    XDEBUG_TRACE1_0(" is starting ...");

    for (i=0; (i<MSM_MFS_MAX_CONST_NUM_ENTITIES) && (bFound == XFALSE); i++)
    {
        pEntityDesc = &msmMfsEntityDescArray[i];
        if(   (pEntityDesc->readHandle == MSM_MFS_HANDLE_ILLEGAL)
            && (pEntityDesc->writeHandle == MSM_MFS_HANDLE_ILLEGAL))
        {
            *ppEntityDesc = pEntityDesc;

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
static SYSTEM_STATUS MFSHI_GetDescByHandle (MSM_MFS_HANDLE           entityHandle,
                                            MSM_MFS_ENTITY_DESC   **ppEntityDesc)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                    bFound = XFALSE;
    MSM_MFS_ENTITY_DESC     *pEntityDesc;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_GetDescByHandle");
    XDEBUG_TRACE1_1(" is starting with handle=%#x", entityHandle);

    if (MSM_MFS_HANDLE_ILLEGAL != entityHandle)
    {
        /* search for the descriptor with the specified handle.
           The handle could be a write or a read, so check both
        */
        if(MSM_MFS_INTERNAL_IS_WRITE_HANDLE(entityHandle))
        {
            for (i=0; (i<MSM_MFS_MAX_CONST_NUM_ENTITIES) && (bFound == XFALSE); i++)
            {
                pEntityDesc = &msmMfsEntityDescArray[i];
                if(pEntityDesc->writeHandle == entityHandle)
                {
                    *ppEntityDesc = pEntityDesc;
                    bFound = XTRUE;
                }
            }
        }

        if(MSM_MFS_INTERNAL_IS_READ_HANDLE(entityHandle))
        {
            for (i=0; (i<MSM_MFS_MAX_CONST_NUM_ENTITIES) && (bFound == XFALSE); i++)
            {
                pEntityDesc = &msmMfsEntityDescArray[i] ;
                if(pEntityDesc->readHandle == entityHandle)
                {
                    *ppEntityDesc = pEntityDesc;
                    bFound = XTRUE;
                }
            }
        }
    }

    /* for the moment failed the function but in the future, dynammic
       descriptor allocation will be added (TBD)*/
    if(bFound == XFALSE)
    {
        XDEBUG_ERR2_0(" failed to find the specified descriptor! ");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_3("succeeded to find the specified descriptor! type=%d id=%#x db=%#x",
            pEntityDesc->entityType, pEntityDesc->entityId, pEntityDesc->dbConId);
    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_GetDescById (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                        MFS_STORAGE_ENTITY_ID               entityId,
                                        MSM_MFS_INTERNAL_ENTITY_TYPE        entityType,
                                        MSM_MFS_ENTITY_DESC             **ppEntityDesc)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC     *pEntityDesc;
    XBOOL                    bFound = XFALSE;
    int                      i;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_GetDescById");
    XDEBUG_TRACE1_3("is starting for dbConId=%#x entityID=%#x entityType=%d", dbConId, entityId, entityType);

    if ((MFS_STORAGE_ENTITY_ID_INVALID != entityId) &&
        (MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID != entityType) &&
        (MFS_STORAGE_DB_CONTEXT_ID_INVALID != dbConId))
    {
        /* search for the descriptor with the specified id.
           If it is found, return it.
        */
        for (i=0; i<MSM_MFS_MAX_CONST_NUM_ENTITIES; i++)
        {
            pEntityDesc = &msmMfsEntityDescArray[i];

            if ((pEntityDesc->entityId == entityId) &&
                (pEntityDesc->entityType == entityType) &&
                (pEntityDesc->dbConId == dbConId))
            {
                *ppEntityDesc = pEntityDesc;
                bFound = XTRUE;
                break;
            }
        }
    }

    /* for the moment failed the function but in the future, will be added search
       in the dynamic descriptors allocated (TBD)*/
    if(bFound == XFALSE)
    {
        XDEBUG_TRACE1_3("failed to find a descriptor for the entityID=%#x, dbConId=%#x, entityType=%d", entityId, dbConId, entityType);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_3("succeeded to find a descriptor for the entityID=%#x, dbConId=%#x, entityType=%d", entityId, dbConId, entityType);

    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_ReleaseDescByHandle (MSM_MFS_HANDLE        entityHandle)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC     *pEntityDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_ReleaseDescByHandle");
    XDEBUG_TRACE1_1(" is starting for handle=%#x.", entityHandle);

    sysStatus = MFSHI_GetDescByHandle (entityHandle, &pEntityDesc);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for handle=%#x", entityHandle);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_ReleaseDescriptor(pEntityDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_ReleaseDescriptor failed for entityId=%#x", pEntityDesc->entityId);
    }

    return sysStatus;
}


/*===========================================================================*/
static SYSTEM_STATUS MFSHI_ReleaseDescById (MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                            MFS_STORAGE_ENTITY_ID           entityId,
                                            MSM_MFS_INTERNAL_ENTITY_TYPE    entityType)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC     *pEntityDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_ReleaseDescById");
    XDEBUG_TRACE1_1(" is starting for entityID=%#x", entityId);

    sysStatus = MFSHI_GetDescById (dbConId, entityId, entityType, &pEntityDesc);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescById failed for entityID=%#x", entityId);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_ReleaseDescriptor(pEntityDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_ReleaseDescriptor failed for entityId=%#x", entityId);
    }

    return sysStatus;
}


/*===========================================================================*/
static SYSTEM_STATUS MFSHI_CreateDirName (MFS_STORAGE_ENTITY_ID        entityId,
                                          uint8_t                      *pDirName)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CreateDirName");

    XDEBUG_TRACE1_1("starting with entityID=%#x", entityId);

    (void)sprintf((char *)pDirName, "%s%lu", MSM_MFS_DIR_PREFIX, entityId);
    XDEBUG_TRACE1_1(" dir name: %s", pDirName);

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_CloneVfile (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                       MFS_STORAGE_ENTITY_ID                vfileId,
                                       unsigned long                        options,
                                       MSM_MFS_VFILE_HANDLE                 *pNewVfileHandle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK, tempStatus;
    MFS_STORAGE_ENTITY_ID           clonedVfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    MSM_MFS_ENTITY_DESC             *pClonedVfileDesc;
    MFS_STORAGE_VFILE_DATA          vfileData;
    XBOOL                           bNewTemp = XFALSE;
    XBOOL                           bKeepRecState = XFALSE;
    XBOOL                           inTransaction = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CloneVfile");

    if(((options & MSM_MFS_VCREATE_OPT_TEMP) || (options & MSM_MFS_VCREATE_OPT_QUERY)))
    {
        bNewTemp = XTRUE;
    }

    if(options & MSM_MFS_VCREATE_OPT_KEEP_REC)
    {
        bKeepRecState = XTRUE;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileData failed for vfileId=%#x, dbConId=%#x", vfileId, dbConId);
    }
    XDEBUG_TRACE1_4("Starting: vfileID=%#x, shrecId=%#x, bNewTemp=%d, bKeepRecState=%d", vfileId, vfileData.vfileShrecId, bNewTemp, bKeepRecState);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {   /* vfileData is resused and will hold the cloned vfile data after this call */
        sysStatus = MFSHI_CloneVfileData(dbConId, &vfileData, bNewTemp, bKeepRecState);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_CloneVfileData failed");

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            clonedVfileId = vfileData.vfileId;
        }
    }

    if (inTransaction == XTRUE)
    {
        if(SYSTEM_STATUS_IS_OK(sysStatus)) {
            tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, " MFS_STORAGE_EndDBTransaction failed");
            if (!SYSTEM_STATUS_IS_OK(tempStatus))
            {
                sysStatus = tempStatus;
            }
        } else {
            tempStatus = MFS_STORAGE_RollbackDBTransaction(dbConId, true);
        }

        inTransaction = XFALSE;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /*  increment the global counter of the write
         *  handles and gives the handle to the vfile.
         */
        *pNewVfileHandle = lastUsedWriteHandle ++;

        /* allocate a MFS High descriptor for this shrec entity */
        sysStatus = MFSHI_AllocateDesc (&pClonedVfileDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_AllocateDesc failed (vfileID=%#x)", clonedVfileId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* update the information into the descriptor */
        pClonedVfileDesc->writeHandle = *pNewVfileHandle;
        pClonedVfileDesc->entityId = clonedVfileId;
        pClonedVfileDesc->dbConId = dbConId;
        pClonedVfileDesc->entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE;
        pClonedVfileDesc->numOfHighLevelClients = 1U;
    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_OpenEntity (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                       MFS_STORAGE_ENTITY_ID                entityId,
                                       MSM_MFS_FILE_PERMISSION              filePermission,
                                       MSM_MFS_INTERNAL_ENTITY_TYPE         entityType,
                                       MSM_MFS_VFILE_HANDLE               *pEntityHandle)
{

    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA          vfileData;
    MFS_STORAGE_SHREC_DATA          shrecData;
    MSM_MFS_ENTITY_DESC     *pEntityDesc;
    bool exists = false;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_OpenEntity");
    XDEBUG_TRACE1_3(" is starting: entityId=%#x, permissions=%d, type=%d", entityId, filePermission, entityType);

    /* check if there is already a descriptor for this shrec. */
    sysStatus = MFSHI_GetDescById (dbConId, entityId, entityType, &pEntityDesc);

    /* if there is no a descriptor for this shrec, allocate one. */
    if(!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch (entityType)
        {
        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
            sysStatus = MFS_STORAGE_GetVfileData(dbConId, entityId, &vfileData);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", entityId);
            break;

        case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
            sysStatus = MFS_STORAGE_GetShrecData(dbConId, entityId, &shrecData);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for shrecId=%#x", entityId);
            break;

        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST:
            {
                sysStatus = MFS_STORAGE_VFListExists(dbConId, entityId, &exists);
                XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_VFListExists failed");

                if (SYSTEM_STATUS_IS_OK(sysStatus) && (false == exists))
                {
                    sysStatus = MSM_MFS_STATUS_ERROR;
                    XDEBUG_IF_ERROR_0(sysStatus, "VFList doesn't exist");
                }

                break;
            }

        default:
            XDEBUG_ERR2_1("invalid entity type: entityType=%d", entityType);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }


        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_1("Entity could't found in storage, EntityID[%#x]", entityId);
        }
        else
        {
            sysStatus = MFSHI_AllocateDesc (&pEntityDesc);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_AllocateDesc failed for entityId=%#x", entityId);
        }


        /* if a descriptor was successfully allocated,
        get a handle according to the requested permission.*/
        if(SYSTEM_STATUS_IS_OK(sysStatus))
        {
            if(filePermission == E_MSM_MFS_FILE_PERMISSION_WRITE)
            {
                *pEntityHandle = lastUsedWriteHandle ++;
                pEntityDesc->writeHandle = *pEntityHandle;
            }
            else if(filePermission == E_MSM_MFS_FILE_PERMISSION_READ)
            {
                *pEntityHandle = lastUsedReadHandle ++;
                pEntityDesc->readHandle = *pEntityHandle;
            }
            else
            {
                XDEBUG_ERR2_1(" wrong file permission: file permission=%d",
                    filePermission);

                sysStatus = MSM_MFS_STATUS_INVALID_PERMISSION_TYPE;
            }
        }

        /* if the requested permission was valid,
        continue and update the rest of the descriptor.
        Finally, since the descriptor wasn't open,
        the entity is not open neither in storage, so open it.
        */
        if(SYSTEM_STATUS_IS_OK(sysStatus))
        {
            pEntityDesc->entityId = entityId;
            pEntityDesc->dbConId = dbConId;
            pEntityDesc->entityType = entityType;
            pEntityDesc->numOfHighLevelClients = 1U;
        }

    }
    /* if there is already a descriptor, check if the shrec is requested
       with write permission and if there is already a client with write
       permission.In this case this is an error. However, if the request
       is read and there is already a read handle, just return it.
    */
    else
    {
        if(filePermission == E_MSM_MFS_FILE_PERMISSION_WRITE)
        {
            if(pEntityDesc->writeHandle == MSM_MFS_HANDLE_ILLEGAL)
            {
                *pEntityHandle = lastUsedWriteHandle ++;
                pEntityDesc->writeHandle = *pEntityHandle;
            }
            else
            {
                sysStatus = MSM_MFS_STATUS_ALREADY_OPEN_IN_WRITE;

                XDEBUG_ERR2_1(" entity already opened with write permissions, requested permission=%s",
                    MSM_MFS_FILE_PERMISSION_STR[filePermission]);
            }
        }
        else if (filePermission == E_MSM_MFS_FILE_PERMISSION_READ)
        {
            if(pEntityDesc->readHandle == MSM_MFS_HANDLE_ILLEGAL)
            {
                *pEntityHandle = lastUsedReadHandle ++;
                pEntityDesc->readHandle = *pEntityHandle;
            }
            else
            {
                *pEntityHandle = pEntityDesc->readHandle;
            }
        }
        else
        {
            XDEBUG_ERR2_1(" wrong file permission: file permission=%d",
                filePermission);

            sysStatus = MSM_MFS_STATUS_INVALID_PERMISSION_TYPE;
        }

        /* if the requested permission was valid,
        increment the num of users, the rest was already updated.
        No need to open it in storage since it was already open.
        */
        if(SYSTEM_STATUS_IS_OK(sysStatus))
        {
            pEntityDesc->numOfHighLevelClients ++;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("succeeded: entityID=%#x, handle = %#x",
            entityId,
            *pEntityHandle);
    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_GetVfileDurationById(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                const MFS_STORAGE_VFILE_DATA *pVFileData,
                                                XI64 *pDuration)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    XI64                    start, end;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_GetVfileDurationById");

    sysStatus = MFSUTIL_GetVfileBoundaries(dbConId, pVFileData, &start, &end);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* calculate total time: EndTime - StartTime */
        XI64Sub(pDuration, &end, &start);

        XDEBUG_TRACE1_3("Duration=%s, for vfileid=%#x, dbConId=%#x",
            MFS_UTIL_XI64ToChar(pDuration, buff), pVFileData->vfileId, dbConId);
    }
    else
    {
        XDEBUG_ERR2_2("MFSUTIL_GetVfileBoundaries failed. vfileId=%#x, dbConId=%#x",
            pVFileData->vfileId, dbConId);
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_DeleteVfileEntity(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                             const MFS_STORAGE_VFILE_DATA  *pVfileData)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    SYSTEM_STATUS            tempStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC     *pVfileDesc;
    XBOOL                    bDeleteShrec = XFALSE;
    XBOOL                    bVfileDeleted = XFALSE;
    MFS_GC_SEGMENT_INFO      removedSegment;
    XBOOL                    inTransaction = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_DeleteVfileEntity");
    XDEBUG_TRACE1_2(" is starting vfileId=%#x, dbConId=%#x", pVfileData->vfileId, dbConId);

    /* check if there is a descriptor for this vfile.
       if there is a descriptor, it's OK only if MFS Low use it,
       but if there are still high level clients which use it
       this is an error.
       MFS Low could still use it if MDI still didn't close the
       session for example.
    */
    sysStatus = MFSHI_GetDescById (dbConId, pVfileData->vfileId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE, &pVfileDesc);

    /* if the descriptor still exists, there are two posibilities
       either a high level client still uses it or MFS Low still uses it.*/
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(pVfileDesc->numOfHighLevelClients > 0U)
        {
            XDEBUG_WARN1_1("there are still %d clients which use the vfile marked to delete later.",
                pVfileDesc->numOfHighLevelClients);

            pVfileDesc->bToBeDeleted = XTRUE;
        }
        else if(pVfileDesc->bUsedByMfsLow == XTRUE)
        {
            pVfileDesc->bToBeDeleted = XTRUE;
        }
        /* if no one uses it but the descriptor stills alive,
        there was a bug, but continue release it and delete
        the entity in storage.*/
        else
        {
            XDEBUG_WARN1_3("the vfile descriptor (vfileId=%#x) was supposed to be released: numOfHighLevelClients=%d, bUsedByMfsLow=%d.",
                pVfileData->vfileId,
                pVfileDesc->numOfHighLevelClients,
                pVfileDesc->bUsedByMfsLow);

            sysStatus = MFSHI_ReleaseDescById (dbConId, pVfileData->vfileId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE);
            XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_ReleaseDescById failed for vfileID=%#x", pVfileData->vfileId);

            sysStatus = MFS_STORAGE_DeleteVfile(dbConId, pVfileData->vfileId, pVfileData->vfileShrecId, &bDeleteShrec);
            XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_DeleteVfile failed for vfileID=%#x", pVfileData->vfileId);

            bVfileDeleted = XTRUE;  /* This is needed for GC */

            /* Even if MFS_STORAGE_DeleteEntity failed, there is nothing to do
            so continue. */
            sysStatus = MSM_MFS_STATUS_OK;
        }
    }
    /* If there is no descriptor for the vfile, delete it in storage and
       decrease the number of vfiles in its shrec info       */
    else
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;

        sysStatus = MFSUTIL_SetShrecGCNeeded(dbConId, pVfileData->vfileShrecId, XTRUE);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_SetShrecGCNeeded(TRUE) failed for shrecId=%#x", pVfileData->vfileShrecId);

        sysStatus = MFS_STORAGE_DeleteVfile(dbConId, pVfileData->vfileId, pVfileData->vfileShrecId, &bDeleteShrec);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_DeleteVfile failed for vfileID=%#x", pVfileData->vfileId);

        bVfileDeleted = XTRUE;  /* This is needed for GC */

        sysStatus = MSM_MFS_STATUS_OK;
    }

    /* if Storage returned that the shrec shouldbe deleted
       (no more vfiles on this shrec), delete also the shrec,
    */
    if((SYSTEM_STATUS_IS_OK(sysStatus)) && (bDeleteShrec == XTRUE))
    {
        sysStatus = MFSHI_CheckAndDeleteShrec(dbConId, pVfileData->vfileShrecId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_CheckAndDeleteShrec failed for shrecId=%#x", pVfileData->vfileShrecId);
    }

    if (inTransaction == XTRUE)
    {
        tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(tempStatus, " MFS_STORAGE_EndDBTransaction failed");
        if (SYSTEM_STATUS_IS_OK(sysStatus) && !SYSTEM_STATUS_IS_OK(tempStatus))
        {
            sysStatus = tempStatus;
        }
        inTransaction = XFALSE;
    }

    if((bDeleteShrec == XFALSE) && (bVfileDeleted == XTRUE))
    {
        removedSegment.startTime = pVfileData->vfileMdiStartTime;
        removedSegment.startBytes = pVfileData->vfileMdiStartBytes;
        removedSegment.endTime = pVfileData->vfileMdiEndTime;
        removedSegment.endBytes = pVfileData->vfileMdiEndBytes;

        sysStatus = MFSGC_CheckNewHoles(dbConId, pVfileData->vfileShrecId, &removedSegment);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSGC_CheckNewHoles failed for shrecId=%#x", pVfileData->vfileShrecId);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFSUTIL_SetShrecGCNeeded(dbConId, pVfileData->vfileShrecId, XFALSE);
            XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_SetShrecGCNeeded(FALSE) failed for shrecId=%#x", pVfileData->vfileShrecId);
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_DeleteShrecEntity(MFS_STORAGE_DB_CONTEXT_ID          dbConId,
                                             MFS_STORAGE_ENTITY_ID              shrecId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC        *pShrecDesc;
    XBOOL                       bShrecDeleted = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_DeleteShrecEntity");
    XDEBUG_TRACE1_2(" is starting shrecId=%#x, dbConId=%#x", shrecId, dbConId);

    /* check if there is a descriptor for the shrec. If yes, it is valid only
       because that MFS Low uses the shrec. In this case, just remember
       that it should be deleted. If not, delete the shrec entity in
       storage and the shrec files.
    */
    sysStatus = MFSHI_GetDescById (dbConId, shrecId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, &pShrecDesc);

    /* If there is a descriptor, check if the shrec is used by
       MFS Low or not. */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(pShrecDesc->numOfHighLevelClients > 0U)
        {
            XDEBUG_WARN1_1(" there are still %d clients which use the shrec, not deleting shrec",
                pShrecDesc->numOfHighLevelClients);

            bShrecDeleted = XFALSE;
        }
        else if(pShrecDesc->bUsedByMfsLow == XTRUE)
        {
            XDEBUG_WARN1_1("mfsLow still using the shrec, not deleting shrec ",
                pShrecDesc->numOfHighLevelClients);

            bShrecDeleted = XFALSE;
        }
        /* if no one uses it but the descriptor stills alive,
        there was a bug, but release it and continue.*/
        else
        {
            XDEBUG_WARN1_3(" the descriptor (id=%#x) was supposed to be released: numOfHighLevelClients=%d, bUsedByMfsLow=%d.",
                shrecId,
                pShrecDesc->numOfHighLevelClients,
                pShrecDesc->bUsedByMfsLow);

            sysStatus = MFSHI_ReleaseDescById (dbConId, shrecId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC);
            XDEBUG_IF_WARN_1(sysStatus, " MFSHI_ReleaseDescById failed for shrecId=%#x", shrecId);

            bShrecDeleted = XTRUE;
        }
    }
    /* if there is no descriptor, delete the shrec */
    else
    {
        bShrecDeleted = XTRUE;

        sysStatus = MSM_MFS_STATUS_OK;
    }

    /* calls MFS Low in order to delete MDI files, stream file
    and directory. Then calls all the delete shrec callback functions.
    */
    if(bShrecDeleted == XTRUE)
    {
        sysStatus = MFSHI_DeleteShrecRowAndFiles (dbConId, shrecId);
    }

    return (sysStatus);
}


/*===========================================================================*/
/*check if shrec is marked to be deleted and delete it*/
static SYSTEM_STATUS MFSHI_CheckAndDeleteShrec(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                               MFS_STORAGE_ENTITY_ID                shrecId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    XBOOL               bDeleteShrec = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CheckAndDeleteShrec");
    XDEBUG_TRACE1_1(" is starting shrecId=%#x", shrecId);

    sysStatus = MFS_STORAGE_IsShrecToBeDeleted(dbConId, shrecId, &bDeleteShrec);
    XDEBUG_IF_WARN_1(sysStatus, " MFS_STORAGE_IsShrecToBeDeleted failed for shrecId=%#x", shrecId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (bDeleteShrec == XTRUE)
        {
            XDEBUG_TRACE1_1("shrec=%#x is marked to be deleted", shrecId);

            sysStatus = MFSHI_DeleteShrecEntity(dbConId, shrecId);
            XDEBUG_IF_WARN_1(sysStatus, " MFSHI_DeleteShrecEntity failed for shrecId=%#x", shrecId);
        }
    }

    return(sysStatus);
}

/*===========================================================================*/
static  SYSTEM_STATUS MFSHI_Trim(MSM_MFS_VFILE_HANDLE   vfile_handle,
                         MSM_VFILE_POSITION     requested_offset,
                         MSM_REF_POINT          relative_to,
                         MSM_VFILE_POSITION     *pNew_offset,
                         XBOOL isStart)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    int                     semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA  vfileData;
    MFS_STORAGE_SHREC_DATA  shrecData;
    XI64                    start, end, absOffset, newBytePos, tmp64;
    MSM_MFS_ENTITY_DESC    *pVfileDesc;
    XBOOL                   isReserved = XFALSE;
    MSM_UNIT                units;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff1, buff2, buff3;
#endif
    MFS_GC_SEGMENT_INFO     removedSegment;
    XBOOL                   startGreaterAbsOffset;
    XBOOL                   absOffsetGreaterEnd;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_Trim");
    xint64_t_to_XI64(&requested_offset.offset, &tmp64);
    XDEBUG_TRACE1_5("Start: vfileHandle=%#x, reqOffset: relTo=%d / offset=%s, new relTo=%d, isStart=%d",
        vfile_handle,
        requested_offset.relative_to,
        MFS_UTIL_XI64ToChar(&tmp64, buff1),
        relative_to,
        isStart);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(vfile_handle))
        {
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
            XDEBUG_ERR2_1(" wrong permissions: vfileHandle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_GetDescByHandle failed for vfile_handle=%#x", vfile_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileID=%#x", pVfileDesc->entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pVfileDesc->dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecID=%#x", vfileData.vfileShrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            XDEBUG_ERR2_3(" Can't trim a vfile from a legacy shrec: shrecType=%d, shrecId=%#x, vfileId=%#x",
                shrecData.shrecType, shrecData.shrecId, vfileData.vfileId);
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_PrepareBoundaryChange(pVfileDesc->dbConId,
                                                &vfileData,
                                                requested_offset,
                                                &units,
                                                &absOffset,
                                                &newBytePos);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_PrepareBoundaryChange failed: vfileHandle=%#x",
            vfile_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (isStart == XFALSE)
        {
            /* For TrimEnd we must check that we are not recording */
           if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                if (MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime) == XTRUE)
                {
                    XDEBUG_ERR2_0("Record is still in progress.");
                    sysStatus = MSM_MFS_STATUS_ERROR;
                }
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Validate vfile bounds */
        sysStatus = MFSUTIL_GetVfileBoundaries(pVfileDesc->dbConId, &vfileData, &start, &end);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetVfileBoundaries failed: vfileID=%#x", vfileData.vfileId);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            startGreaterAbsOffset = XI64GR(&start, &absOffset);
            absOffsetGreaterEnd   = XI64GR(&absOffset, &end);

            if (startGreaterAbsOffset || absOffsetGreaterEnd)
            {
                sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
                XDEBUG_ERR2_4("Out of vfile bounds: vfileID=%#x, vstart=%s, vend=%s, absOffset=%s",
                    vfileData.vfileId,
                    MFS_UTIL_XI64ToChar(&start, buff1),
                    MFS_UTIL_XI64ToChar(&end, buff2),
                    MFS_UTIL_XI64ToChar(&absOffset, buff3));
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (isStart == XTRUE)
        {
            removedSegment.startTime = vfileData.vfileMdiStartTime;
            removedSegment.startBytes = vfileData.vfileMdiStartBytes;
            removedSegment.endTime = absOffset;
            removedSegment.endBytes = newBytePos;
        } else
        {
            removedSegment.startTime = absOffset;
            removedSegment.startBytes = newBytePos;
            removedSegment.endTime = vfileData.vfileMdiEndTime;
            removedSegment.endBytes = vfileData.vfileMdiEndBytes;
        }

        sysStatus = MFS_LOW_INTERNAL_Check_Offset_Reserved(pVfileDesc->dbConId, pVfileDesc->entityId,
            removedSegment.startBytes, removedSegment.endBytes,
            &isReserved);
        XDEBUG_IF_ERROR_3(sysStatus, " MFS_LOW_INTERNAL_Check_Offset_Reserved failed: vfileID=%#x, dbConId=%#x, newBytePos=%s",
            pVfileDesc->entityId, pVfileDesc->dbConId, MFS_UTIL_XI64ToChar(&newBytePos, buff1));

        if (isReserved == XTRUE)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0("The trimmed area is reserved for playback");
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetShrecGCNeeded(pVfileDesc->dbConId, vfileData.vfileShrecId, XTRUE);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_SetShrecGCNeeded(TRUE) failed for shrecId=%#x, dbConId=%#x",
            vfileData.vfileShrecId, pVfileDesc->dbConId);

        if (isStart == XTRUE)
        {
            sysStatus = MFSUTIL_SetVfileStart(pVfileDesc->dbConId, pVfileDesc->entityId, &absOffset, &newBytePos);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_SetVfileStart failed for vfileID=%#x ", pVfileDesc->entityId);
        } else
        {
            sysStatus = MFSUTIL_SetVfileEnd(pVfileDesc->dbConId, pVfileDesc->entityId, &absOffset, &newBytePos);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_SetVfileEnd failed for vfileID=%#x ", pVfileDesc->entityId);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSGC_CheckNewHoles(pVfileDesc->dbConId, vfileData.vfileShrecId, &removedSegment);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSGC_CheckNewHoles failed for shrecId=%#x, dbConId=%#x",
            vfileData.vfileShrecId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetShrecGCNeeded(pVfileDesc->dbConId, vfileData.vfileShrecId, XFALSE);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_SetShrecGCNeeded(FALSE) failed for shrecId=%#x, dbConId=%#x",
            vfileData.vfileShrecId, pVfileDesc->dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSALG_ConvertAbsTimeToVfileTime(pVfileDesc->dbConId, &vfileData,
            absOffset,
            relative_to,
            pNew_offset);

        XDEBUG_IF_ERROR_4(sysStatus, " MFSALG_ConvertAbsTimeToVfileTime failed: vfileID=%#x, dbConId=%#x,  absOffset=%s, relativeTo=%d ",
            vfileData.vfileId, pVfileDesc->dbConId,
            MFS_UTIL_XI64ToChar(&absOffset, buff1),
            relative_to);

    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_Extend(MSM_MFS_VFILE_HANDLE      vfile_handle,
                           MSM_VFILE_POSITION     requested_offset,
                           MSM_MFS_REQUEST_MODE   mode,
                           MSM_REF_POINT          relative_to,
                           MSM_VFILE_POSITION    *pNew_offset,
                           XBOOL                  isStart)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    int                     semStatus = NDS_OS_STATUS_OK;
    XI64                    vfileStart, vfileEnd, absOffset, newBytePos, minStart, maxEnd, tmp64;
    MSM_MFS_ENTITY_DESC     *pVfileDesc;
    MFS_STORAGE_VFILE_DATA  vfileData;
    MSM_UNIT                units;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff1, buff2, buff3, buff4, buff5;
#endif
    MFS_STORAGE_SHREC_DATA  shrecData;
    MSM_VFILE_POSITION      position;
    MFS_STORAGE_DB_CONTEXT_ID VFListDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_ENTITY_ID VFListId = MFS_STORAGE_ENTITY_ID_INVALID;
    uint32_t vfile_index = 0U, vfile_count = 0U;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_Extend");
    xint64_t_to_XI64(&requested_offset.offset, &tmp64);
    XDEBUG_TRACE1_6(" is starting for vfileHandle=%#x, reqOffset: relTo=%d / offset=%s, mode=%d, new RelTo=%d, isStart=%d",
        vfile_handle,
        requested_offset.relative_to,
        MFS_UTIL_XI64ToChar(&tmp64, buff1),
        mode,
        relative_to,
        isStart);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if(!MSM_MFS_INTERNAL_IS_WRITE_HANDLE(vfile_handle))
        {
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
            XDEBUG_ERR2_1(" wrong permissions: vfileHandle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_handle);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileID=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(pVfileDesc->dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%#x",
            vfileData.vfileShrecId, pVfileDesc->dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (shrecData.shrecType == MFS_SHREC_TYPE_LEGACY)
        {
            XDEBUG_ERR1_3(" Can't extend a vfile from a legacy shrec: shrecType=%d, shrecId=%#x, vfileId=%#x",
                shrecData.shrecType, shrecData.shrecId, vfileData.vfileId);
            sysStatus = MSM_MFS_STATUS_NO_PERMISSIONS;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetUnitsFromRefPoint(requested_offset.relative_to, &units);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetUnitsFromRefPoint failed for ref point=%d", requested_offset.relative_to);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Convert the requested offset to absolute position */
        sysStatus = MSM_ALGEBRA_VFile_ConvertPosition(pVfileDesc->dbConId, &vfileData,
            requested_offset,
            MSM_REF_POINT_POSITION,
            &position);
        xint64_t_to_XI64(&requested_offset.offset, &tmp64);
        XDEBUG_IF_ERROR_4(sysStatus, "MSM_ALGEBRA_VFile_ConvertPosition failed for vfileId=%#x, dbConId=%#x, reqOffset: refPoint=%d / offset=%s",
            vfileData.vfileId, pVfileDesc->dbConId,
            requested_offset.relative_to,
            MFS_UTIL_XI64ToChar(&tmp64, buff1));

        xint64_t_to_XI64(&position.offset, &absOffset);
    }

    /* For ExtendEnd we must check that we are not recording */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (isStart == XFALSE)
        {
            if (MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime) == XTRUE)
            {
                XDEBUG_ERR2_0("Record is still in progress.");
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
    }


    /* check if vfile is in a list and prevent extend.  Client is expected to extend it before adding it to a list. */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&VFListDbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_VFListGetVFListId (pVfileDesc->dbConId,
                                                       pVfileDesc->entityId,
                                                       &VFListId,
                                                       &vfile_index);

            if (MSM_MFS_STATUS_OBJECT_NOT_FOUND == sysStatus) /* if not part of list */
            {
                sysStatus = MSM_MFS_STATUS_OK; /* all OK - allow extend */
            }
            else
            {
                if (SYSTEM_STATUS_IS_OK(sysStatus)) /* part of a list so fail */
                {
                    if (0U == vfile_index) /* if first - check it is the only one */
                    {
                        sysStatus = MFS_STORAGE_VFListGetVfileCount(VFListId,
                                                                    &vfile_count);

                        if (SYSTEM_STATUS_IS_OK(sysStatus))
                        {
                            if (1U == vfile_count)
                            {
                                XDEBUG_TRACE1_2("Only one in VFList=%#x allow extend of vfile=%#x", VFListId, pVfileDesc->entityId);
                            }
                            else /* fail if not 1 in list */
                            {
                                XDEBUG_ERR2_2("more than one in VFList=%#x, vfile_count=%d.", VFListId, vfile_count);
                                sysStatus = MSM_MFS_STATUS_ERROR;
                            }
                        }
                    }
                    else
                    {
                        XDEBUG_ERR2_2("vfile is in VFList=%#x, index=%d.", VFListId, vfile_index);
                        sysStatus = MSM_MFS_STATUS_ERROR;
                    }
                }
                else
                {
                    XDEBUG_ERR2_0("MFS_STORAGE_VFListGetVFListId failed.");
                }
            }
        }
    }

    /* Validate the new position */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Validate vfile bounds */
        sysStatus = MFSUTIL_GetVfileBoundaries(pVfileDesc->dbConId, &vfileData, &vfileStart, &vfileEnd);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileBoundaries failed for vfileID=%#x, dbConId=%#x",
            vfileData.vfileId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (isStart == XTRUE)
        {
            sysStatus = MFSGC_GetMaxCloneRange(pVfileDesc->dbConId, vfileData.vfileShrecId,
                &absOffset, &vfileEnd,
                &minStart, &maxEnd);
            /* Make sure that we dont shrink into the vfile */
            XI64Set(&minStart, MIN64(&vfileStart, &minStart));
        } else
        {
            sysStatus = MFSGC_GetMaxCloneRange(pVfileDesc->dbConId, vfileData.vfileShrecId,
                &vfileStart, &absOffset,
                &minStart, &maxEnd);
            /* Make sure that we dont shrink into the vfile */
            XI64Set(&maxEnd, MAX64(&vfileEnd, &maxEnd));
        }
        XDEBUG_IF_ERROR_2(sysStatus, "MFSGC_GetMaxCloneRange failed for vfileId=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* If this is best effort then check if adjustement of request is needed */
        if (mode != E_MSM_MFS_REQUEST_MODE_EXACT)
        {
            if ((isStart == XTRUE) )
            {
                if (XI64GR(&minStart, &absOffset))
                {
                    XDEBUG_TRACE2_2("Adjusting requested start offset: minStart=%s, absOffset=%s",
                        MFS_UTIL_XI64ToChar(&minStart, buff1),
                        MFS_UTIL_XI64ToChar(&absOffset, buff2));

                    absOffset = minStart;
                }
            }
            else
            {
                if (XI64GR(&absOffset, &maxEnd))
                {
                    XDEBUG_TRACE2_2("Adjusting requested end offset: maxEnd=%s, absOffset=%s",
                        MFS_UTIL_XI64ToChar(&maxEnd, buff1),
                        MFS_UTIL_XI64ToChar(&absOffset, buff2));

                    absOffset = maxEnd;
                }
            }
        }

        if (isStart == XTRUE)  /* This is ExtendStart */
        {
            if (XI64GR(&absOffset, &vfileStart))
            {
                sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
            }
            else if (XI64GR(&minStart, &absOffset))
            {
                sysStatus = MSM_MFS_STATUS_GC_HOLE_REACHED;
            }
            else
            {
                /* requested extend is valid  */
            }
        }
        else  /* This is ExtendEnd */
        {
            if(XI64GR(&vfileEnd, &absOffset))
            {
                sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;
            }
            else if (XI64GR(&absOffset, &maxEnd))
            {
                sysStatus = MSM_MFS_STATUS_GC_HOLE_REACHED;
            }
            else
            {
                /* requested extend is valid  */
            }
        }

        if (! SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_6("Wrong position for expand: isStart=%d, start=%s, minStart=%s, end=%s, maxEnd=%s, absOffset=%s",
                isStart,
                MFS_UTIL_XI64ToChar(&vfileStart, buff1),
                MFS_UTIL_XI64ToChar(&minStart, buff2),
                MFS_UTIL_XI64ToChar(&vfileEnd, buff3),
                MFS_UTIL_XI64ToChar(&maxEnd, buff4),
                MFS_UTIL_XI64ToChar(&absOffset, buff5));
        }
    }

    /* At this point we know the new boundary in time - get it also in bytes */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Get the new vstart/vend in absolute bytes */
        sysStatus = MFSALG_ConvertAbsTimeToBytes(pVfileDesc->dbConId, &shrecData, absOffset, &newBytePos);

        XDEBUG_IF_ERROR_4(sysStatus, "MFSALG_ConvertAbsTimeToBytes failed for vfileID=%#x (shrecId=%#x, dbConId=%#x), absTime=%s",
            pVfileDesc->entityId, shrecData.shrecId, pVfileDesc->dbConId, MFS_UTIL_XI64ToChar(&absOffset, buff1));
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Set the new position in the database */
        if(isStart == XTRUE)
        {
            sysStatus = MFSUTIL_SetVfileStart(pVfileDesc->dbConId, pVfileDesc->entityId, &absOffset, &newBytePos);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_SetVfileStart failed for vfileID=%#x, dbConId=%#x ",
                pVfileDesc->entityId, pVfileDesc->dbConId);
        }
        else
        {
            sysStatus = MFSUTIL_SetVfileEnd(pVfileDesc->dbConId, pVfileDesc->entityId, &absOffset, &newBytePos);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_SetVfileEnd failed for vfileID=%#x, dbConId=%#x",
                pVfileDesc->entityId, pVfileDesc->dbConId);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSALG_ConvertAbsTimeToVfileTime(pVfileDesc->dbConId, &vfileData,
            absOffset,
            relative_to,
            pNew_offset);

        XDEBUG_IF_ERROR_4(sysStatus, "MFSALG_ConvertAbsTimeToVfileTime failed for vfileID=%#x, dbConId=%#x, absOffset=%s, relative_to=%d",
            vfileData.vfileId, pVfileDesc->dbConId,
            MFS_UTIL_XI64ToChar(&absOffset, buff1),
            relative_to);
    }

    /* if part of list update VFList data */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MFS_STORAGE_ENTITY_ID_INVALID != VFListId) && (XTRUE == isStart))
    {
        MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;

        sysStatus = MFS_STORAGE_VFListGetVFData(VFListId, vfile_index, &VFListVFData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVFData failed for VFListId=%#x vfile_index=%d",
            VFListId, vfile_index);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XI64Set(&VFListVFData.origMdiStartTime, &absOffset);
            XI64Set(&VFListVFData.origMdiStartBytes, &newBytePos);

            /* Set VFList vfile data in list */
            sysStatus = MFS_STORAGE_VFListSetVFData(VFListId, vfile_index, &VFListVFData);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListSetVFData failed for VFListId=%#x vfile_index=%d",
                VFListId, vfile_index);
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_PrepareBoundaryChange(MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                          const MFS_STORAGE_VFILE_DATA *pVFileData,
                                          MSM_VFILE_POSITION     requested_offset,
                                          MSM_UNIT               *units,
                                          XI64                   *newVfileOffset,
                                          XI64                   *newByteOffset)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA  shrecData;
    MSM_VFILE_POSITION      position;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff1;
#endif
    XI64                    tmp64;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_PrepareBoundaryChange");

    sysStatus = MFSUTIL_GetUnitsFromRefPoint(requested_offset.relative_to, units);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetUnitsFromRefPoint failed for ref point=%d", requested_offset.relative_to);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, pVFileData->vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%#x",
            pVFileData->vfileShrecId, dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Convert the requested offset to absolute position */
        sysStatus = MSM_ALGEBRA_VFile_ConvertPosition(dbConId, pVFileData,
            requested_offset,
            MSM_REF_POINT_POSITION,
            &position);
        xint64_t_to_XI64(&requested_offset.offset, &tmp64);
        XDEBUG_IF_ERROR_4(sysStatus, "MSM_ALGEBRA_VFile_ConvertPosition failed for vfileId=%#x, dbConId=%#x, reqOffset: refPoint=%d / offset=%s",
            pVFileData->vfileId, dbConId,
            requested_offset.relative_to,
            MFS_UTIL_XI64ToChar(&tmp64, buff1));
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        xint64_t_to_XI64(&position.offset, newVfileOffset);

        /* Get the new vstart in absolute bytes */
        sysStatus = MFSALG_ConvertAbsTimeToBytes(dbConId, &shrecData,
            *newVfileOffset,
            newByteOffset);

        XDEBUG_IF_ERROR_4(sysStatus, "MFSALG_ConvertAbsTimeToBytes failed for vfileID=%#x (shrecId=%#x, dbConId=%#x), absTime=%s",
            pVFileData->vfileId,
            shrecData.shrecId, dbConId,
            MFS_UTIL_XI64ToChar(newVfileOffset, buff1));
    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_CreateVfile (MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                 const MSM_MFS_PRIVATE_DATA      *pPrivate_data,
                                 MSM_MFS_ENTITY_DESC            **ppCreatedVfileDesc)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;
    MFS_STORAGE_ENTITY_ID           vfileId;
    MSM_MFS_HANDLE                  vfileHandle=0U;
    MSM_MFS_ENTITY_DESC             *pVfileDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CreateVfile");
    XDEBUG_TRACE1_0(" is starting");


    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Create a vfile entity in the mfs storage.
        There will be all the shrec information which should be persistent
        */
        entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE;

        sysStatus = MFS_STORAGE_GetNewEntityId(dbConId, entityType, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetNewEntityId failed for entityType=%d, dbConId=%#x",
            entityType, dbConId);

    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
    /*
    increment the global counter of the write
    handles and gives the handle to the vfile.
        */
        vfileHandle = lastUsedWriteHandle ++;

        /* allocate a MFS High descriptor for this shrec entity */
        sysStatus = MFSHI_AllocateDesc(&pVfileDesc);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_AllocateDesc failed !");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_1(" succeeded to allocate a descriptor with handle = %#x",
            vfileHandle);

        /* update the information into the descriptor */
        pVfileDesc->writeHandle = vfileHandle;
        pVfileDesc->entityId = vfileId;
        pVfileDesc->dbConId = dbConId;
        pVfileDesc->entityType = entityType;
        pVfileDesc->numOfHighLevelClients = 1U;

        /*update return parameter with*/
        *ppCreatedVfileDesc = pVfileDesc;

    }

    return sysStatus;
}

SYSTEM_STATUS  MFS_LOW_SRVS_IsSameShrec(SYSTEMLOCATOR_Handle    shrecLocator,
                                        SYSTEMLOCATOR_Handle    vfileLocator,
                                        bool *pIsSameShrec)
{
    SYSTEM_STATUS                    status = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID            shrecId1, shrecId2;
    MFS_STORAGE_DB_CONTEXT_ID        dbConId1, dbConId2;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_IsSameShrec");

    *pIsSameShrec = false;

    status = MFSUTIL_GetDbConIdByVfileLocator (vfileLocator, &dbConId1);
    XDEBUG_IF_ERROR_0(status, "MFSUTIL_GetDbConIdByVfileLocator failed !");

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDbConIdByShrecLocator (shrecLocator, &dbConId2);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_GetDbConIdByShrecLocator failed !");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecIdByShrecLocator(shrecLocator, &shrecId1);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_GetShrecIdByShrecLocator failed !");
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecIdByVfileLocator(vfileLocator, &shrecId2);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_GetShrecIdByVfileLocator failed !");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if((shrecId1 == shrecId2) && (dbConId1 == dbConId2))
        {
            *pIsSameShrec = true;
        }
        XDEBUG_TRACE1_3("shrec1=%#x, shrec2=%#x, Returning %d", shrecId1, shrecId2, *pIsSameShrec);
    }

    return status;
}


SYSTEM_STATUS  MFS_LOW_SRVS_GetVfileEnd(SYSTEMLOCATOR_Handle vfileLocator,
                                        xint64_t *pEndTime,
                                        xint64_t *pEndByte,
                                        bool *pIsRecording)
{
    SYSTEM_STATUS                   status = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID           vfileId;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;
    MFS_STORAGE_VFILE_DATA          vfileData;
    MFS_STORAGE_SHREC_DATA          shrecData;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff1, buff2;
#endif
    XI64                            endTime, endBytes;
    XBOOL                           bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_GetVfileEnd");

    status = MFSUTIL_GetVfileIdByVfileLocator (vfileLocator, &vfileId);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = MSM_MFS_STATUS_INVALID_LOCATOR;
        XDEBUG_ERR2_1(" MFSUTIL_GetVfileIdByVfileLocator failed for vfileLoc=%d",
            vfileLocator);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDbConIdByVfileLocator (vfileLocator, &dbConId);
        XDEBUG_IF_ERROR_1(status, " MFSUTIL_GetDbConIdByVfileLocator failed for vfileId=%#x", vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(status, " MFS_STORAGE_GetVfileData failed for vfileId=%#x, dbConId=%#x", vfileId, dbConId);
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (!MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime))
        {
            endTime = vfileData.vfileMdiEndTime;
            endBytes = vfileData.vfileMdiEndBytes;
            *pIsRecording = false;
        }
        else
        {
            *pIsRecording = true;

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MFS_STORAGE_GetShrecData(dbConId, vfileData.vfileShrecId, &shrecData);
                XDEBUG_IF_ERROR_1(status, " MFS_STORAGE_GetVfileData failed for shrecId=%#x", vfileData.vfileShrecId);

                if (SYSTEM_STATUS_IS_OK(status))
                {
                    status = MFSUTIL_GetPhysicalEnd(dbConId, &shrecData, bStoreMdiIndex, &endTime, &endBytes);
                    XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetPhysicalEnd failed (shrecId=%#x, dbConId=%#x)",
                        shrecData.shrecId, dbConId);
                }
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        XI64_to_xint64_t(&endTime, pEndTime);
        XI64_to_xint64_t(&endBytes, pEndByte);

        XDEBUG_TRACE1_5("vfileId=%#x, dbConId=%#x, return time=%s, bytes=%s, isRec=%d", vfileId, dbConId,
            MFS_UTIL_XI64ToChar(&endTime, buff1),
            MFS_UTIL_XI64ToChar(&endBytes, buff2),
            *pIsRecording);
    }
    return status;
}

SYSTEM_STATUS  MFS_LOW_SRVS_GetShrecEnd(SYSTEMLOCATOR_Handle    shrecLocator,
                                        xint64_t *pEndTime,
                                        xint64_t *pEndByte)
{
    SYSTEM_STATUS               status = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID       shrecId;
    MFS_STORAGE_DB_CONTEXT_ID   dbConId;
    MFS_STORAGE_SHREC_DATA      shrecData;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1, buff2;
#endif
    XI64                        endTime, endBytes;
    XBOOL                       bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_GetShrecEnd");

    status = MFSUTIL_GetShrecIdByShrecLocator(shrecLocator, &shrecId);
    XDEBUG_IF_ERROR_0(status, " MFSUTIL_GetShrecIdByShrecLocator failed !");

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDbConIdByShrecLocator (shrecLocator, &dbConId);
        XDEBUG_IF_ERROR_0(status, " MFSUTIL_GetDbConIdByShrecLocator failed !");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
        XDEBUG_IF_ERROR_2(status, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%#x",
            shrecId, dbConId);
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetPhysicalEnd(dbConId, &shrecData, bStoreMdiIndex, &endTime, &endBytes);
        XDEBUG_IF_ERROR_2(status, " MFSUTIL_GetPhysicalEnd failed for dbConId=%#x, shrecId=%#x",
            dbConId, shrecData.shrecId);
    }
    if (! SYSTEM_STATUS_IS_OK(status))
    {
        XDEBUG_ERR2_0("MFSUTIL_GetPhysicalEnd failed");
    } else
    {
        XI64_to_xint64_t(&endTime, pEndTime);
        XI64_to_xint64_t(&endBytes, pEndByte);

        XDEBUG_TRACE1_4("Shrec=%#x, dbConId=%#x, return time=%s, bytes=%s", shrecId, dbConId,
            MFS_UTIL_XI64ToChar(&endTime, buff1),
            MFS_UTIL_XI64ToChar(&endBytes, buff2));
    }

    return status;
}


/*===========================================================================*/
/* this function should be called when the msmMfsSemaphore is locked in order to
protect the data structure
*/
static SYSTEM_STATUS MFSHI_shrecIsAppend (SYSTEMLOCATOR_Handle      shrec_locator,
                                          XBOOL                       *pIsAppend)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID       shrecId;
    MSM_MFS_ENTITY_DESC        *pShrecDesc;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_shrecIsAppend");

    sysStatus =  MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
    XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetShrecIdByShrecLocator failed for shrecLoc=%d", shrec_locator);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetDbConIdByShrecLocator failed for shrecLoc=%d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescById (dbConId, shrecId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, &pShrecDesc);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_GetDescById failed for shrecId=%#x", shrecId);

    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pIsAppend = pShrecDesc->bIsAppend;
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_DeleteShrecRowAndFiles (MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                                   MFS_STORAGE_ENTITY_ID        shrecId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_DELETE_SHREC_INFO   deleteShrecInfo;
    int                         i;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_DeleteShrecRowAndFiles");

    /* the flow should continue even if a step failed. */

    sysStatus = MFS_LOW_INTERNAL_Delete_ShrecFiles(dbConId, shrecId);
    XDEBUG_IF_ERROR_1(sysStatus, " MFS_LOW_INTERNAL_Delete_ShrecFiles failed for shrecId=%#x", shrecId);

    sysStatus = MFS_STORAGE_DeleteAllSegmentsOfShrec (dbConId, shrecId);
    XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_DeleteAllSegmentsOfShrec failed for shrecId=%#x", shrecId);

    sysStatus = MFS_STORAGE_DeleteShrec(dbConId, shrecId);
    XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_DeleteShrec failed for shrecId=%#x", shrecId);

    deleteShrecInfo.pPrivate_data = NULL;
    sysStatus  = MFSUTIL_CreateShrecLocator(dbConId, shrecId, &(deleteShrecInfo.shrec_locator));
    for (i = 0; i < MSM_MFS_MAX_LISTENER_CLIENTS ; i++)
    {
        if (listener[i] != NULL)
        {
            (*listener[i])(&deleteShrecInfo);
        }
    }
    if (SYSTEMLOCATOR_Delete(deleteShrecInfo.shrec_locator) != SYSTEMLOCATOR_STATUS_OK)
    {
        XDEBUG_ERR2_1("SYSTEMLOCATOR_Delete failed for shrecId=%#x", shrecId);
    }

    return sysStatus;
}

static SYSTEM_STATUS MFSHI_Shrec_Create(const SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                        const MSM_MFS_PRIVATE_DATA       *pPrivate_data,
                                        const uint8_t                    *pPartition,
                                        MSM_MFS_SHREC_HANDLE             *pShrec_handle,
                                        MFS_SHREC_TYPE                    shrecType)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK, tempStatus;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType;
    MFS_STORAGE_ENTITY_ID           entityId;
    MFS_LOW_FILE_NAME               entityName;
    MSM_MFS_HANDLE                  entityHandle=0U;
    MFS_STORAGE_SHREC_DATA          shrecData;
    MFS_STORAGE_SHREC_SEGMENT_DATA  shrecSegData;
    MSM_MFS_ENTITY_DESC            *pEntityDesc;
    static uint8_t                  dirPath[MFS_LOW_MAX_PATH_SIZE];
    char                            dirName[MFS_LOW_MAX_FILE_NAME];
    XBOOL                           inTransaction = XFALSE;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;
    XDEBUG_DEFINE_FUNC_INFO("MFSHI_Shrec_Create");

    XDEBUG_TRACE1_0("Start");

    sysStatus = MFSUTIL_ValidateRunLevelState();

    if (NULL == pShrec_handle)
    {
        XDEBUG_ERR2_0("pShrecHandle NULL pointer as out parameter");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        *pShrec_handle = MSM_MFS_SHREC_HANDLE_ILLEGAL;
    }


    /*
       Create a shrec entity in the mfs storage.
       There will be all the shrec information which should be persistent
    */
    entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC;

    /* Get the dbConId needed to call mfs_storage */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* if the disk handle is invalid, it means that the function
           MSM_MFS_Shrec_Create was called and so the meaning it
           to the primary disk
         */
        if(diskHandle == SYSTEMCOMMON_DEVICE_HANDLE_INVALID)
        {
            sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
            XDEBUG_IF_ERROR_0(sysStatus, " MFS_DISKMAN_GetPrimaryDBConId failed !");
        }
        else
        {
            sysStatus = MFS_DISKMAN_GetDbConIdByDeviceHandle (diskHandle, &dbConId);
            XDEBUG_IF_ERROR_0(sysStatus, " MFS_DISKMAN_GetDBConIdByDiskUId failed !");
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNewEntityId(dbConId, entityType, &entityId);
        XDEBUG_IF_ERROR_0(sysStatus, " failed to ge a new entity ID");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* create the path of the directory: /mount_point/Sid */
        sysStatus = MFSHI_CreateDirName (entityId, (uint8_t *)dirName);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_CreateDirName failed for entityID=%#x", entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_BuildDirPath (dbConId, (const XCHAR *)pPartition, (const XCHAR *)dirName, (XCHAR *)dirPath);
    }

    /* create the directory.
       The function checks if a directory with the name already exists.
       In this case, the existant directory is removed and the new dir is created.
    */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_MakeDir ((XCHAR *)dirPath);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_MakeDir failed for dir = %s", dirPath);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* create the name of the shrec entity */
        sysStatus = MFSUTIL_CreateEntityName (dbConId, entityId, /* the id of the shrec*/
            MFS_STORAGE_ENTITY_ID_INVALID, /*needed only when creating a vfile name. */
            entityType,
            entityName);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_CreateEntityName failed for ID=%#x", entityId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* increment the global counter of the write
        handles and gives the handle to the shrec */
        entityHandle = lastUsedWriteHandle ++;
        *pShrec_handle = entityHandle;

        /* allocate a MFS High descriptor for this shrec entity */
        sysStatus = MFSHI_AllocateDesc(&pEntityDesc);
        XDEBUG_IF_ERROR_0(sysStatus, " MFSHI_AllocateDesc failed !");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* update the information into the descriptor */
        pEntityDesc->writeHandle = entityHandle;
        pEntityDesc->entityId = entityId;
        pEntityDesc->entityType = entityType;
        pEntityDesc->numOfHighLevelClients = 1U;
        pEntityDesc->dbConId = dbConId;

        /* create the path of the stream file to store it
        in MFS_Storage.
        */
        sysStatus = MFSUTIL_BuildDBPath ((const XCHAR *)pPartition,
                                         (const XCHAR *)dirName,
                                          (XCHAR *)MSM_MFS_STREAM_NAME,
                                          (XCHAR *)shrecData.pfilePath);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_BuildDBPath failed for dirPath=%s", dirPath);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        shrecData.shrecId = entityId;
        /* shrecData.pfilePath is already set earlier */

        /* set the end of the shrec to 0 until mfsLow
        notifies that the connection is running.
        */

        switch (shrecType)
        {
        case MFS_SHREC_TYPE_PDL:
            shrecData.shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED;
            shrecData.acqStatus = MSM_MFS_ACQ_STATUS_UNDEF;
            XI64SetLong(&shrecData.shrecMdiEndTime, 0, 0U);
            XI64SetLong(&shrecData.shrecMdiEndBytes, 0, 0U);
            break;

        case MFS_SHREC_TYPE_BDL:
            shrecData.shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED;
            shrecData.acqStatus = MSM_MFS_ACQ_STATUS_EMPTY;
            MFSUTIL_SetInvalid64(&shrecData.shrecMdiEndTime);
            MFSUTIL_SetInvalid64(&shrecData.shrecMdiEndBytes);
            break;

        case MFS_SHREC_TYPE_STREAM_ONLY:
            shrecData.shrecStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;
            shrecData.acqStatus = MSM_MFS_ACQ_STATUS_UNDEF;
            MFSUTIL_SetInvalid64(&shrecData.shrecMdiEndTime);
            MFSUTIL_SetInvalid64(&shrecData.shrecMdiEndBytes);
            break;

        case MFS_SHREC_TYPE_SSDL:
        default:
            shrecData.shrecStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;
            shrecData.acqStatus = MSM_MFS_ACQ_STATUS_UNDEF;
            XI64SetLong(&shrecData.shrecMdiEndTime, 0, 0U);
            XI64SetLong(&shrecData.shrecMdiEndBytes, 0, 0U);
            break;
        }

        shrecData.shrecType = shrecType;
        shrecData.isGCNeeded = XFALSE;

        sysStatus = MFS_STORAGE_CreateShrecEntity(dbConId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateShrecEntity failed for shrecID=%#x", shrecData.shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        shrecSegData.segShrecId = shrecData.shrecId;
        XI64SetLong(&shrecSegData.segStartTime, 0, 0U);
        XI64SetLong(&shrecSegData.segStartBytes, 0, 0U);
        MFSUTIL_SetInvalid64(&shrecSegData.segEndTime);
        MFSUTIL_SetInvalid64(&shrecSegData.segEndBytes);

        sysStatus = MFS_STORAGE_CreateShrecSegment(dbConId, &shrecSegData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateShrecSegment failed for shrecID=%#x", shrecData.shrecId);
    }

    if (inTransaction == XTRUE)
    {
        if(SYSTEM_STATUS_IS_OK(sysStatus)) {
            tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, " MFS_STORAGE_EndDBTransaction failed");
            if (!SYSTEM_STATUS_IS_OK(tempStatus))
            {
                sysStatus = tempStatus;
            }
        } else {
            tempStatus = MFS_STORAGE_RollbackDBTransaction(dbConId, true);
        }

        inTransaction = XFALSE;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Succeeded to create a shrec entity: ID=%#x, and a shrecSegment id=%d !", entityId, shrecSegData.segmentId);
    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_CreateDownloadVFile (SYSTEMCOMMON_DEVICE_HANDLE   diskHandle,
                                              uint32_t                     options,
                                              const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                              const uint8_t               *pPartition,
                                              MSM_MFS_VFILE_HANDLE        *pVFile_handle,
                                              MFS_SHREC_TYPE              shrecType)
{

    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    MSM_MFS_SHREC_HANDLE   shrecHandle;
    XI64                   zero64;
    MSM_MFS_ENTITY_DESC    *pVfileDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CreateDownloadVFile");
    XDEBUG_TRACE1_1("Start shrecType=%d", shrecType);

    status = MFSHI_Shrec_Create(diskHandle, NULL, pPartition, &shrecHandle, shrecType);
    XDEBUG_IF_ERROR_0(status, "MFSHI_Shrec_Create failed");

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSHI_Shrec_CreateVfile(shrecHandle, options, NULL, pVFile_handle);
        XDEBUG_IF_ERROR_0(status, "MFSHI_Shrec_CreateVfile failed");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSHI_GetDescByHandle (*pVFile_handle, &pVfileDesc);
        XDEBUG_IF_ERROR_1(status, "MFSHI_GetDescByHandle failed for vfile_handle=%#x", *pVFile_handle);
    }

    /* if PDL/BDL set vfile start to zero.  Leave SSDL as invalid */
    if (SYSTEM_STATUS_IS_OK(status) && ((MFS_SHREC_TYPE_PDL == shrecType) || (MFS_SHREC_TYPE_BDL == shrecType) || (MFS_SHREC_TYPE_STREAM_ONLY ==shrecType)))
    {
        XI64SetLong(&zero64, 0, 0U);
        status = MFSUTIL_SetVfileStart(pVfileDesc->dbConId, pVfileDesc->entityId, &zero64, &zero64);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_SetVfileStart failed for vfileID=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    /* if PDL/BDL create the "index" sub directory */
    if (SYSTEM_STATUS_IS_OK(status) && ((MFS_SHREC_TYPE_PDL == shrecType) || (MFS_SHREC_TYPE_BDL == shrecType)))
    {
        status = MFSHI_CreateShrecSubDir(shrecHandle, MSM_MFS_PDL_INDEX_DIR);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSHI_Shrec_Close(shrecHandle);
    }

    XDEBUG_TRACE1_1("End with status %#x", status);
    return status;
}

static SYSTEM_STATUS MFSHI_CreateShrecSubDir(MSM_MFS_SHREC_HANDLE shrecHandle, const char *subDirName)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    MFS_LOW_FILE_PATH      dirPath;
    unsigned long          dirPathLen;
    unsigned long          strTempLen;
    MSM_MFS_ENTITY_DESC    *shrecDesc;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CreateShrecSubDir");

    if (NULL == subDirName)
    {
        XDEBUG_ERR1_0("subDirName NULL");
        status = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        status = MFSHI_GetDescByHandle (shrecHandle, &shrecDesc);
        XDEBUG_IF_ERROR_0(status, "getDescByHandle failed");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetPfileDirByShrecId(shrecDesc->dbConId, shrecDesc->entityId, dirPath);
        XDEBUG_IF_ERROR_1(status, "MFSUTIL_GetPfileDirByShrecId failed for shrecId=%#x", shrecDesc->entityId);
    }

    if (SYSTEM_STATUS_IS_OK(status) && (NULL != subDirName))
    {
        /* check that the dir string is big enough to add the index directory in the path */
        dirPathLen = strlen((char *)dirPath);
        strTempLen = MFS_LOW_MAX_PATH_SIZE - dirPathLen;

        if(strTempLen <= ((XULONG)strlen(subDirName)+1U))
        {
            XDEBUG_ERR1_1("failed to create an index directory, dir path too small !: dirPath=%s",
                dirPath);
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    if(SYSTEM_STATUS_IS_OK(status) && (NULL != subDirName))
    {
        status = MFSUTILS_CheckAddSlash((char *)dirPath, MFS_LOW_MAX_PATH_SIZE);

        strcat ((char *)dirPath, subDirName);

        if (XTVFS_MkDir((char *)dirPath) == XTVFS_SUCCEED)
        {
            XDEBUG_TRACE1_1(" succeeded to create directory with index path: %s", dirPath);
        }
        else
        {
            XDEBUG_ERR1_1("Failed to create the directory with path: %s", dirPath);
            status = MSM_MFS_STATUS_CAN_NOT_CREATE_SHREC;
        }
    }

    XDEBUG_TRACE1_1("End with status %#x", status);
    return status;
}





/* Functions for migration */
#ifdef LEGACY_MIGRATION
/*===========================================================================*/
static SYSTEM_STATUS MFSHI_CreateLegacyShrec(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                             const XUCHAR                   *pDBPath,
                                             const XI64                     *pEntryEndTime,
                                             const XI64                     *pEntryEndBytes,
                                             MFS_STORAGE_ENTITY_ID          *pShrecId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA          shrecData;
    MFS_STORAGE_SHREC_SEGMENT_DATA  shrecSegData;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CreateLegacyShrec");
    XDEBUG_TRACE1_0("Start");

     /*
       Create a shrec entity in the mfs storage.
       There will be all the shrec information which should be persistent
    */
    sysStatus = MFS_STORAGE_GetNewEntityId(dbConId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, pShrecId);
    XDEBUG_IF_ERROR_0(sysStatus, " failed to ge a new entity ID");

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        shrecData.shrecId = *pShrecId;
        /* shrecData.pfilePath is already set earlier */

        XI64Set(&shrecData.shrecMdiEndTime, pEntryEndTime);
        XI64Set(&shrecData.shrecMdiEndBytes, pEntryEndBytes);

        shrecData.shrecStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;
        shrecData.shrecType = MFS_SHREC_TYPE_LEGACY;
        shrecData.isGCNeeded = XFALSE;
        shrecData.acqStatus = MSM_MFS_ACQ_STATUS_UNDEF;

        strcpy((char *)shrecData.pfilePath, (char *)pDBPath);

        sysStatus = MFS_STORAGE_CreateShrecEntity(dbConId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateShrecEntity failed for shrecID=%#x", shrecData.shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        shrecSegData.segShrecId = shrecData.shrecId;
        XI64SetLong(&shrecSegData.segStartTime, 0, 0U);
        XI64SetLong(&shrecSegData.segStartBytes, 0, 0U);
        MFSUTIL_SetInvalid64(&shrecSegData.segEndTime);
        MFSUTIL_SetInvalid64(&shrecSegData.segEndBytes);

        sysStatus = MFS_STORAGE_CreateShrecSegment(dbConId, &shrecSegData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateShrecSegment failed for shrecID=%#x", shrecData.shrecId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Succeeded to create a shrec entity: ID=%#x, and a shrecSegment id=%d !", shrecData.shrecId, shrecSegData.segmentId);
    }

    return (sysStatus);
}


/*===========================================================================*/
static SYSTEM_STATUS MFSHI_CreateLegacyVfile(MFS_STORAGE_DB_CONTEXT_ID       dbConId,
                                             MFS_STORAGE_ENTITY_ID           shrecId,
                                             const XI64                     *pEntryStartTime,
                                             const XI64                     *pEntryStartBytes,
                                             const XI64                     *pEntryEndTime,
                                             const XI64                     *pEntryEndBytes,
                                             MSM_MFS_VFILE_HANDLE           *pVfile_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK, tempStatus;
    int                             semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC             *pVfileDesc;
    MFS_STORAGE_VFILE_DATA           vfileData;
    XBOOL                           inTransaction = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CreateLegacyVfile");
    XDEBUG_TRACE1_0("Starting");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }

    /* If all checks are ok then create vfile and update the fields */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_CreateVfile(dbConId, NULL, &pVfileDesc);

        XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_CreateVfile failed");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pVfile_handle = pVfileDesc->writeHandle;

        /* create the vfile entity with all its data */
        vfileData.vfileId = pVfileDesc->entityId;
        vfileData.vfileShrecId = shrecId;
        vfileData.isTemp = XFALSE;

        XI64Set (&(vfileData.vfileMdiStartTime), pEntryStartTime);
        XI64Set (&(vfileData.vfileMdiEndTime), pEntryEndTime);
        XI64Set (&(vfileData.vfileMdiStartBytes), pEntryStartBytes);
        XI64Set (&(vfileData.vfileMdiEndBytes), pEntryEndBytes);
        vfileData.vfileStatus = MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;

        sysStatus = MFS_STORAGE_CreateVfileEntity(pVfileDesc->dbConId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateVfileEntity failed for vfileID=%#x", vfileData.vfileId);
    }

    if (inTransaction == XTRUE)
    {
        if(SYSTEM_STATUS_IS_OK(sysStatus)) {
            tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, " MFS_STORAGE_EndDBTransaction failed");
            if (!SYSTEM_STATUS_IS_OK(tempStatus))
            {
                sysStatus = tempStatus;
            }
        } else {
            tempStatus = MFS_STORAGE_RollbackDBTransaction(dbConId, true);
        }

        inTransaction = XFALSE;
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return(sysStatus);

}
#endif
/* End of Functions for migration */

/**************************   New functions for PDL   *****************************/


SYSTEM_STATUS MSM_MFS_CreateImportVFile(uint32_t                    options,
                                        const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                        const uint8_t              *pPartition,
                                        MSM_MFS_VFILE_HANDLE       *pVFile_handle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateImportVFile");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* SYSTEMCOMMON_DEVICE_HANDLE_INVALID means that the shrec is created
           by default on the primary disk since the current function was called
           and not MSM_MFS_CreateImportVFileByDisk.
         */
        status = MFSHI_CreateDownloadVFile (SYSTEMCOMMON_DEVICE_HANDLE_INVALID,
                                          options,
                                          pPrivate_data,
                                          pPartition,
                                          pVFile_handle,
                                          MFS_SHREC_TYPE_PDL);

        XDEBUG_IF_ERROR_0(status, "MFSHI_CreateDownloadVFile failed !");
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MSM_MFS_CreateImportVFileByDisk (SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                              uint32_t                     options,
                                              const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                              const uint8_t               *pPartition,
                                              MSM_MFS_VFILE_HANDLE        *pVFile_handle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateImportVFileByDisk");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* SYSTEMCOMMON_DEVICE_HANDLE_INVALID means that the shrec is created
           by default on the primary disk since the current function was called
           and not MSM_MFS_CreateImportVFileByDisk.
         */
        status = MFSHI_CreateDownloadVFile (diskHandle,
                                          options,
                                          pPrivate_data,
                                          pPartition,
                                          pVFile_handle,
                                          MFS_SHREC_TYPE_PDL);

        XDEBUG_IF_ERROR_1(status, "MFSHI_CreateDownloadVFile failed for diskHandle=%d!", diskHandle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MFS_LOW_GetWorkingDir(MSM_MFS_VFILE_HANDLE vfileHandle,
                                    MFS_LOW_FILE_PATH *workingDir)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC    *pVfileDesc;
    MFS_STORAGE_ENTITY_ID  shrecId;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_GetWorkingDir");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    /* find the descriptor for the specified vfile.  */
    status = MFSHI_GetDescByHandle (vfileHandle, &pVfileDesc);
    XDEBUG_IF_ERROR_1(status, "getDescByHandle failed for vfile_handle=%#x", vfileHandle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetVfileShrecId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId);
        XDEBUG_IF_ERROR_2(status, "getVfileShrecId failed for vfileId=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetPfileDirByShrecId(pVfileDesc->dbConId, shrecId, *workingDir);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetPfileDirByShrecId failed for shrecId=%#x dbConId=%#x",
            shrecId, pVfileDesc->dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MFS_LOW_GetPathForIndex(MSM_MFS_VFILE_HANDLE vfileHandle,
                                      MFS_LOW_FILE_PATH *indexPath)
{
    SYSTEM_STATUS  status = MSM_MFS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_GetPathForIndex");

    status = MFS_LOW_GetWorkingDir(vfileHandle, indexPath);
    XDEBUG_IF_ERROR_0(status, "MFS_LOW_GetWorkingDir failed");

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTILS_CheckAddSlash((char *)*indexPath, sizeof(MFS_LOW_FILE_PATH));
        strcat ((char *)*indexPath, MSM_MFS_PDL_INDEX_DIR);
    }

    return status;
}

SYSTEM_STATUS  MFS_LOW_GetContentFileInfo(MSM_MFS_VFILE_HANDLE vfileHandle,
                                          MFS_LOW_FILE_PATH *contentPath, XI64 * pOffset)
{
    MSM_MFS_ENTITY_DESC       *pVfileDesc;
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK;
    int                       semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID     shrecId;
    XTVFSFileStatus           file_info;
#ifdef MFS_XDEBUG
    MFS_HEX64                 buff;
#endif
    XTVFSSTATUS               fsStatus;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_GetContentFileInfo");

    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    /* find the descriptor for the specified vfile.  */
    status = MFSHI_GetDescByHandle (vfileHandle, &pVfileDesc);
    XDEBUG_IF_ERROR_1(status, "getDescByHandle failed for vfile_handle=%#x", vfileHandle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetVfileShrecId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId);
        XDEBUG_IF_ERROR_2(status, "getVfileShrecId failed for vfileId=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetPfileStreamFileByShrecId(pVfileDesc->dbConId, shrecId, *contentPath);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetPfileStreamFileByShrecId failed for shrecId=%#x, dbConId=%#x",
            shrecId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        fsStatus = XTVFS_stat((char *)*contentPath, &file_info);
        if (fsStatus != XTVFS_SUCCEED)
        {
            XDEBUG_WARN2_2("XTVFS_stat failed for file %s with stat %d", *contentPath, fsStatus);
            /* status = MSM_MFS_STATUS_ERROR; */
            /* TBD - we must differentiate here the NOT_EXIST error and other real errors */
            XI64SetLong(pOffset, 0, 0U);
        }
        else
        {
            *pOffset = file_info.st_size;
        }
    }
    XDEBUG_TRACE1_1("End.  Size=%s", MFS_UTIL_XI64ToChar(pOffset, buff));

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

/* Notifies MFS that the import is complete and vend, pend must be updated */
SYSTEM_STATUS  MFS_LOW_CompleteImport(MSM_MFS_VFILE_HANDLE vfileHandle)
{
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC       *pVfileDesc;
    MFS_STORAGE_ENTITY_ID     shrecId;
    MFS_STORAGE_SHREC_DATA    shrecData;
    XBOOL                     bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_CompleteImport");

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* find the descriptor for the specified vfile.  */
        status = MFSHI_GetDescByHandle (vfileHandle, &pVfileDesc);
        XDEBUG_IF_ERROR_1(status, "getDescByHandle failed for vfile_handle=%#x", vfileHandle);
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecDataFromVfileId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId, &shrecData);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (shrecData.shrecStatus == MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS)
        {
            status = MFSUTIL_SetEndPosition(pVfileDesc->dbConId, shrecId, pVfileDesc->entityId, &shrecData, bStoreMdiIndex);
        }
        else
        {
            XDEBUG_WARN2_2("Import is not completed for shrecId=%#x. Import status =%d", shrecData.shrecId, shrecData.shrecStatus);
        }
    }

    return status;
}

SYSTEM_STATUS MSM_MFS_ImportProcessStarted(MSM_MFS_VFILE_HANDLE vfile_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA          vfileData;
    MSM_MFS_ENTITY_DESC            *pVfileDesc;
    XI64                            invalid64;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_ImportProcessStarted");
    XDEBUG_TRACE1_1("Starting for vfile handle=%d", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* find the descriptor for the specified vfile.  */
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1("MFSHI_GetDescByHandle failed for vfileHandle=%#x ", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(pVfileDesc->dbConId, pVfileDesc->entityId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetVfileData failed for vfileId=%#x dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        MFSUTIL_SetInvalid64(&invalid64);
        sysStatus = MFSUTIL_SetShrecEnd(pVfileDesc->dbConId, vfileData.vfileShrecId, &invalid64, &invalid64);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecEnd failed");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (XFALSE == MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime))
        {
            sysStatus = MFSUTIL_SetVfileEnd(pVfileDesc->dbConId, pVfileDesc->entityId, &invalid64, &invalid64);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecEnd failed");
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

SYSTEM_STATUS MSM_MFS_ImportProcessEnded(MSM_MFS_VFILE_HANDLE vfile_handle)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_ImportProcessEnded");

    XDEBUG_TRACE1_1(" vfileHandle = %d", vfile_handle);

    return MFS_LOW_CompleteImport(vfile_handle);
}

SYSTEM_STATUS MSM_MFS_ImportGetExpectedDuration(MSM_MFS_VFILE_HANDLE vfile_handle,
                                                xint64_t            *pExpected_duration)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    META_STATUS                 metaStatus;
    MFS_STORAGE_SHREC_DATA      shrecData;
    MSM_MFS_ENTITY_DESC         *pVfileDesc;
    MFS_LOW_FILE_PATH           dirPath;
    MFS_LOW_POSITION            current_position;
    MFS_STORAGE_ENTITY_ID       shrecId;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff;
#endif
    XBOOL                       saveMDIindex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_ImportGetExpectedDuration");
    XDEBUG_TRACE2_1(" is starting for vfileHandle=%#x", vfile_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(pExpected_duration == NULL)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("NULL output param");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVfileDesc);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1(" MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_handle);
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetShrecDataFromVfileId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId, &shrecData);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (shrecData.shrecType != MFS_SHREC_TYPE_PDL)
        {
            XDEBUG_ERR2_2("Wrong shrec type=%d in shrec %#x", shrecData.shrecType, shrecId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetDirPathFromDBPath (pVfileDesc->dbConId, shrecData.pfilePath,(XCHAR*)dirPath);

        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetDirPathFromDBPath failed for path=%s, dbConId=%#x",
            shrecData.pfilePath, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        metaStatus = MetaMfsGetCurrentRecordPosition((META_FILE_DIR)dirPath, saveMDIindex, &current_position.time64, &current_position.offset);
        if (META_SUCCESS != metaStatus)
        {
            XDEBUG_ERR2_0("MetaMfsGetCurrentRecordPosition failed");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XI64_to_xint64_t(&current_position.time64, pExpected_duration);
        XDEBUG_TRACE1_2("Expected duration for vfileId=%#x is %s",
                pVfileDesc->entityId,
            MFS_UTIL_XI64ToChar(&current_position.time64, buff));
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

SYSTEM_STATUS  MFS_LOW_GetIndexImportStatus(MSM_MFS_VFILE_HANDLE vfileHandle,
                                            MSM_MFS_INDEX_IMPORT_STATUS *importStatus)
{
    MSM_MFS_ENTITY_DESC       *pVfileDesc;
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK;
    int                       semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID     shrecId;
    MFS_STORAGE_SHREC_DATA    shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_GetIndexImportStatus");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    /* find the descriptor for the specified vfile.  */
    status = MFSHI_GetDescByHandle (vfileHandle, &pVfileDesc);
    XDEBUG_IF_ERROR_1(status, "getDescByHandle failed for vfile_handle=%#x", vfileHandle);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecDataFromVfileId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId, &shrecData);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        switch (shrecData.shrecStatus)
        {
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED:
            *importStatus = MSM_MFS_INDEX_IMPORT_NOT_STARTED;
            break;
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_RUNNING:
            *importStatus = MSM_MFS_INDEX_IMPORT_RUNNING;
            break;
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_FAILED:
            *importStatus = MSM_MFS_INDEX_IMPORT_FAILED;
            break;
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_ABORTED:
            *importStatus = MSM_MFS_INDEX_IMPORT_ABORTED;
            break;
        case MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS:
            *importStatus = MSM_MFS_INDEX_IMPORT_SUCCESS;
            break;
        default:
            *importStatus = MSM_MFS_INDEX_IMPORT_NOT_STARTED;
            XDEBUG_WARN1_2("Unappropriate shrec status %d in PDL shrec %#x",
                shrecData.shrecStatus, shrecData.shrecId);
            break;
        }
        XDEBUG_TRACE1_2("Return import status=%d for vfileId=%#x", *importStatus, pVfileDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS  MFS_LOW_SetIndexImportStatus(MSM_MFS_VFILE_HANDLE vfileHandle,
                                            MSM_MFS_INDEX_IMPORT_STATUS importStatus)
{
    MSM_MFS_ENTITY_DESC       *pVfileDesc;
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK;
    int                       semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID     shrecId;
    MFS_STORAGE_SHREC_DATA    shrecData;
    MFS_STORAGE_ENTITY_STATUS shrecStatus=MFS_STORAGE_ENTITY_STATUS_NOT_AFFECTED;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SetIndexImportStatus");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    /* find the descriptor for the specified vfile.  */
    status = MFSHI_GetDescByHandle (vfileHandle, &pVfileDesc);
    XDEBUG_IF_ERROR_1(status, "getDescByHandle failed for vfile_handle=%#x", vfileHandle);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecDataFromVfileId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId, &shrecData);
    }
    if(SYSTEM_STATUS_IS_OK(status))
    {
        if ((shrecData.shrecType != MFS_SHREC_TYPE_PDL) && (shrecData.shrecType != MFS_SHREC_TYPE_BDL))
        {
            XDEBUG_ERR2_1("shrecId=%#x is not of PDL or BDL type", shrecData.shrecId);
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        switch (importStatus)
        {
        case MSM_MFS_INDEX_IMPORT_NOT_STARTED:
            shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED;
            break;
        case MSM_MFS_INDEX_IMPORT_RUNNING:
            shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_RUNNING;
            break;
        case MSM_MFS_INDEX_IMPORT_FAILED:
            shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_FAILED;
            break;
        case MSM_MFS_INDEX_IMPORT_ABORTED:
            shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_ABORTED;
            break;
        case MSM_MFS_INDEX_IMPORT_SUCCESS:
            shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS;
            break;
        default:
            status = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("Wrong input status %d", importStatus);
            break;
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_SetShrecStatus(pVfileDesc->dbConId, shrecId, shrecStatus);
        XDEBUG_IF_ERROR_2(status, "MFS_STORAGE_GetShrecData failed for shrec %#x, dbConId=%#x",
            shrecId, pVfileDesc->dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS  MFS_LOW_SRVS_IsSameVfile(MSM_MFS_VFILE_HANDLE  vfileHandle1,
                                        MSM_MFS_VFILE_HANDLE  vfileHandle2,
                                        bool *pIsSame)
{
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK;
    int                       semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC       *desc1;
    MSM_MFS_ENTITY_DESC       *desc2;
    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SRVS_IsSameVfile");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    *pIsSame = false;

    status = MFSHI_GetDescByHandle (vfileHandle1, &desc1);
    XDEBUG_IF_ERROR_1(status, "MFSHI_GetDescByHandle failed for handle1=%d", vfileHandle1);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSHI_GetDescByHandle (vfileHandle2, &desc2);
        XDEBUG_IF_ERROR_1(status, "MFSHI_GetDescByHandle failed for handle2=%d", vfileHandle2);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (desc1->entityId == desc2->entityId)
        {
            *pIsSame = true;
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSHI_ReleaseDescriptor (MSM_MFS_ENTITY_DESC *pEntityDesc)
{
    SYSTEM_STATUS   status = MSM_MFS_STATUS_OK;

    pEntityDesc->readHandle = MSM_MFS_HANDLE_ILLEGAL;
    pEntityDesc->writeHandle = MSM_MFS_HANDLE_ILLEGAL;

    if(pEntityDesc->shrecLocatorHandle != SYSTEMLOCATOR_ILLEGAL_HANDLE)
    {
        if (SYSTEMLOCATOR_Delete(pEntityDesc->shrecLocatorHandle) != SYSTEMLOCATOR_STATUS_OK)
        {
            status = MSM_MFS_STATUS_ERROR;
        }
        pEntityDesc->shrecLocatorHandle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    }

    pEntityDesc->entityId = MFS_STORAGE_ENTITY_ID_INVALID;
    pEntityDesc->dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    pEntityDesc->entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;
    pEntityDesc->numOfHighLevelClients = 0U;
    pEntityDesc->bUsedByMfsLow = XFALSE;
    pEntityDesc->bToBeDeleted = XFALSE;
    pEntityDesc->bIsAppend = XFALSE;

    return status;
}

SYSTEM_STATUS MSM_MFS_EmptyDatabase(void)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;

#ifdef LEGACY_MIGRATION
    MFS_STORAGE_DB_CONTEXT_ID dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_EmptyDatabase");
    XDEBUG_WARN2_0("Removing all content from all MFS tables");

    sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
    XDEBUG_IF_ERROR_0(sysStatus, " MFS_DISKMAN_GetPrimaryDBConId failed");

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_ClearAllTables(dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, " MFS_STORAGE_ClearAllTables failed");
    }

#else
    sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;
#endif

    return (sysStatus);
}


/**************************   New functions for BDL   *****************************/

SYSTEM_STATUS MSM_MFS_CreateBDLVFile(uint32_t                   options,
                                     const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                                     const uint8_t              *pPartition,
                                     MSM_MFS_VFILE_HANDLE       *pVFile_handle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateBDLVFile");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* SYSTEMCOMMON_DEVICE_HANDLE_INVALID means that the shrec is created
           by default on the primary disk since the current function was called
           and not MSM_MFS_CreateBDLVFileByDisk. */
        status = MFSHI_CreateDownloadVFile(SYSTEMCOMMON_DEVICE_HANDLE_INVALID,
                                        options,
                                        pPrivate_data,
                                        pPartition,
                                        pVFile_handle,
                                        MFS_SHREC_TYPE_BDL);

        XDEBUG_IF_ERROR_0(status, "MFSHI_CreateDownloadVFile failed !");
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MSM_MFS_CreateBDLVFileByDisk (SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                            uint32_t                    options,
                                            const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                            const uint8_t               *pPartition,
                                            MSM_MFS_VFILE_HANDLE        *pVFile_handle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateBDLVFileByDisk");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* SYSTEMCOMMON_DEVICE_HANDLE_INVALID means that the shrec is created
           by default on the primary disk. */
        status = MFSHI_CreateDownloadVFile(diskHandle,
                                        options,
                                        pPrivate_data,
                                        pPartition,
                                        pVFile_handle,
                                        MFS_SHREC_TYPE_BDL);

        XDEBUG_IF_ERROR_1(status, "MFSHI_CreateDownloadVFile failed for diskHandle=%d!", diskHandle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MSM_MFS_CreateStreamOnlyVFileByDisk (SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                                                   uint32_t                    options,
                                                   const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                                                   const uint8_t               *pPartition,
                                                   MSM_MFS_VFILE_HANDLE        *pVFile_handle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateStreamOnlyVFileByDisk");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* SYSTEMCOMMON_DEVICE_HANDLE_INVALID means that the shrec is created
           by default on the primary disk. */
        status = MFSHI_CreateDownloadVFile(diskHandle,
                                        options,
                                        pPrivate_data,
                                        pPartition,
                                        pVFile_handle,
                                        MFS_SHREC_TYPE_STREAM_ONLY);

        XDEBUG_IF_ERROR_1(status, "MFSHI_CreateDownloadVFile failed for diskHandle=%d!", diskHandle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}


SYSTEM_STATUS MSM_MFS_StreamOnlyComplete (MSM_MFS_VFILE_HANDLE vfileHandle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC   *pVfileDesc;
    MFS_STORAGE_ENTITY_ID  shrecId;
    MFS_STORAGE_SHREC_DATA shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_StreamOnlyComplete");
    XDEBUG_TRACE1_0("End");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* find the descriptor for the specified vfile.  */
        status = MFSHI_GetDescByHandle (vfileHandle, &pVfileDesc);
        XDEBUG_IF_ERROR_1(status, "getDescByHandle failed for vfile_handle=%#x", vfileHandle);
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecDataFromVfileId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId, &shrecData);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_SetEndPosition(pVfileDesc->dbConId, shrecId, pVfileDesc->entityId, &shrecData, XFALSE);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}



SYSTEM_STATUS MFS_LOW_GetAcquisitionStatus(SYSTEMLOCATOR_Handle vfile_locator,
                                           MSM_MFS_ACQ_STATUS *acquisitionStatus)
{
    MFS_STORAGE_DB_CONTEXT_ID dbConId;
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK;
    int                       semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID     shrecId;
    MFS_STORAGE_SHREC_DATA    shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_GetAcquisitionStatus");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecIdByVfileLocator (vfile_locator, &shrecId);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            status = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetShrecIdByVfileLocator with vfileLoc=%d", vfile_locator);
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(status, "MFSUTIL_GetDbConIdByVfileLocator with vfileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
        XDEBUG_IF_ERROR_1(status, "MFS_STORAGE_GetShrecData failed for shrec %#x", shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        *acquisitionStatus = shrecData.acqStatus;

        XDEBUG_TRACE1_2("Return acquisitionStatus=%d for shrecId=%#x", *acquisitionStatus, shrecData.shrecId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MFS_LOW_SetAcquisitionStatus(SYSTEMLOCATOR_Handle vfile_locator,
                                           MSM_MFS_ACQ_STATUS acquisitionStatus)
{
    MFS_STORAGE_DB_CONTEXT_ID dbConId;
    SYSTEM_STATUS             status = MSM_MFS_STATUS_OK;
    int                       semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID     shrecId;
    MFS_STORAGE_SHREC_DATA    shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_SetAcquisitionStatus");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecIdByVfileLocator (vfile_locator, &shrecId);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            status = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetShrecIdByVfileLocator with vfileLoc=%d", vfile_locator);
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(status, "MFSUTIL_GetDbConIdByVfileLocator with vfileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
        XDEBUG_IF_ERROR_1(status, "MFS_STORAGE_GetShrecData failed for shrec %#x", shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(status) && (shrecData.shrecType != MFS_SHREC_TYPE_BDL))
    {
        XDEBUG_ERR2_1("shrecId=%#x is not of BDL type", shrecData.shrecId);
        status = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_SetShrecAcqStatus(dbConId, shrecId, acquisitionStatus);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_SetShrecAcqStatus failed for shrec %#x, dbConId=%#x",
            shrecId, dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

/**************************   New functions for VFLists  *****************************/
SYSTEM_STATUS MSM_MFS_VFList_Create (uint32_t options, MSM_MFS_VFLIST_HANDLE *pVfile_list_handle)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pEntityDesc = NULL;
    MFS_STORAGE_ENTITY_ID           entityId;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;
    XBOOL isTemp = XFALSE;

    MSM_MFS_HANDLE                  entityHandle;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_Create");
    XDEBUG_TRACE1_0("Starting");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (NULL == pVfile_list_handle))
    {
        XDEBUG_ERR2_0("pVfile_list_handle NULL pointer as out parameter");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    /* only temp option supported */
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MSM_MFS_VCREATE_OPT_TEMP != options))
    {
        XDEBUG_ERR2_0("Invalid option");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* always on primary disk */
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNewEntityId(dbConId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST, &entityId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetNewEntityId failed for dbConId=%#x", dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        isTemp = (options & MSM_MFS_VCREATE_OPT_TEMP) ? XTRUE : XFALSE;

        sysStatus = MFS_STORAGE_CreateVFListEntity(dbConId, entityId, isTemp);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateVFListEntity failed for VFListId=%#x", entityId);
    }



    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* allocate a MFS High descriptor for this shrec entity */
        sysStatus = MFSHI_AllocateDesc(&pEntityDesc);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_AllocateDesc failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* increment the global counter of the write handles */
        entityHandle = lastUsedWriteHandle++;

        /* update the information into the descriptor */
        pEntityDesc->writeHandle = entityHandle;
        pEntityDesc->entityId = entityId;
        pEntityDesc->entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST;
        pEntityDesc->numOfHighLevelClients = 1U;
        pEntityDesc->dbConId = dbConId;

        *pVfile_list_handle = entityHandle;
    }


    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


/*===========================================================================*/

SYSTEM_STATUS MSM_MFS_VFList_CreateLocator (MSM_MFS_VFLIST_HANDLE vfile_list_handle,
                                            SYSTEMLOCATOR_Handle *pVfile_list_locator)
{
    SYSTEM_STATUS          sysStatus = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pVFListDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_CreateLocator");
    XDEBUG_TRACE1_0(" is starting ...");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (NULL == pVfile_list_locator)
    {
        XDEBUG_ERR2_0("pVfile_list_locator NULL pointer as out parameter");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_1("Invalid VFList handle=%d", vfile_list_handle);
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_CreateVFListLocator(pVFListDesc->dbConId, pVFListDesc->entityId, pVfile_list_locator);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_CreateVFListLocator failed for VFListId=%#x", pVFListDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


static SYSTEM_STATUS MFSHI_DeleteVFList(MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID VFListId)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MSM_MFS_ENTITY_DESC     *pVFListDesc = NULL;
    MFS_STORAGE_ENTITY_ID    vfileId;
    MFS_STORAGE_VFILE_DATA   vfileData;
    MFS_STORAGE_DB_CONTEXT_ID  vfileDbConId;
    uint32_t vfile_count = 0U;
    uint32_t i = 0U;
    bool delete_it = true;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_DeleteVFList");
    XDEBUG_TRACE1_1("is starting with VFListId=%#x", VFListId);

    sysStatus = MFSHI_GetDescById (dbConId, VFListId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST, &pVFListDesc);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (pVFListDesc->numOfHighLevelClients > 0U) /* if still in use */
        {
            pVFListDesc->bToBeDeleted = XTRUE;
            delete_it = false; /* don't delete it */

            XDEBUG_TRACE1_1("VFList marked for deletion numOfHighLevelClients=%d", pVFListDesc->numOfHighLevelClients);
        }
        else
        {
            XDEBUG_WARN1_2("the VFList descriptor (VFList=%#x) was supposed to be released: numOfHighLevelClients=%d",
                pVFListDesc->entityId,
                pVFListDesc->numOfHighLevelClients);

            sysStatus = MFSHI_ReleaseDescById (dbConId, VFListId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST); /* release it */
            XDEBUG_IF_ERROR_1(sysStatus, " MFSHI_ReleaseDescById failed for vfileID=%#x", VFListId);
        }
    }
    else /* not in use - safe to delete */
    {
        sysStatus = MSM_MFS_STATUS_OK;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (true == delete_it))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (VFListId, &vfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for entityId=%#x", VFListId);

        for (i = 0U; (i < vfile_count) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
        {
            sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (VFListId, i, &vfileDbConId, &vfileId);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
                VFListId, i);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* Get the vfile data to call MFSHI_DeleteVfileEntity */
                sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
                XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfile %#x", vfileId);
            }

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                XDEBUG_TRACE1_2("vfiledbConId=%#x, vfileId=%#x", vfileDbConId, vfileData.vfileId);
                sysStatus = MFSHI_DeleteVfileEntity(vfileDbConId, &vfileData);
                XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_DeleteVfileEntity failed for vfileID=%#x", vfileData.vfileId);
            }
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_VFListRemoveAllVfiles(VFListId);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListRemoveAllVfiles failed for dbConId=%#x VFListId=%#x",
                dbConId, VFListId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus)) /* refs check ? */
        {
            sysStatus = MFS_STORAGE_DeleteVFListEntity(dbConId, VFListId);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_DeleteVFListEntity failed for dbConId=%#x VFListId=%#x",
                dbConId, VFListId);
        }
    }

    return (sysStatus);
}

SYSTEM_STATUS MSM_MFS_VFList_Delete (SYSTEMLOCATOR_Handle vfile_list_locator)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID    VFListId;
    MFS_STORAGE_DB_CONTEXT_ID  dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_Delete");
    XDEBUG_TRACE1_1(" is starting with vfile_list_locator=%#x", vfile_list_locator);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVFListIdByVFListLocator (vfile_list_locator, &VFListId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVFListIdByVFListLocator failed with VFListLoc=%#x", vfile_list_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_DeleteVFList(dbConId, VFListId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_DeleteVFList failed VFListId=%#x", VFListId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MSM_MFS_VFList_AddVfile (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle vfile_locator)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC         *pVFListDesc = NULL;
    MFS_STORAGE_DB_CONTEXT_ID   vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_ENTITY_ID       vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_VFILE_DATA      vfileData;
    uint32_t vfile_count = 0U;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_AddVfile");
    XDEBUG_TRACE1_2("is starting with vfile_list_handle=%#x vfile_locator=%d", vfile_list_handle, vfile_locator);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* get last vfile in list and fail if still recording */
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (pVFListDesc->entityId, &vfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for VFListId=%#x", pVFListDesc->entityId);

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (vfile_count > 0U)) /* if list is not empty get data of last vfile */
        {
            sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, (vfile_count-1U), &vfileDbConId, &vfileId);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
                pVFListDesc->entityId, (vfile_count-1U));

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
                XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileData failed for vfileId=%#x, dbConId=%#x", vfileId, vfileDbConId);
            }

            /* if last vfile in list is recording fail addition of a new vfile */
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                if (XTRUE == MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime))
                {
                    XDEBUG_ERR2_0("Last vfile in list is recording");
                    sysStatus = MSM_MFS_STATUS_ERROR;
                }
            }
        }

        /* finished with ids of the vfile in list */
        vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
        vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed with vFileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &vfileDbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed with vFileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* check new vfile exists */
    {
        sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "Failed to get vfile data, VfileId - %#x", vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* vfile_count is the value before the add - so it is the new index */
        sysStatus = MFSHI_VFListAddVfile(pVFListDesc->entityId, vfileDbConId, &vfileData, vfile_count);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_VFListAddVfile failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, vfile_count);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MSM_MFS_VFList_GetVfileCount (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t *pVfile_count)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pVFListDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_GetVfileCount");
    XDEBUG_TRACE1_1("is starting with vfile_list_handle=%#x", vfile_list_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == pVfile_count)
    {
        XDEBUG_ERR2_0("pVfile_count is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (pVFListDesc->entityId, pVfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for entityId=%#x", pVFListDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MSM_MFS_VFList_RemoveVfile (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle vfile_locator)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pVFListDesc = NULL;
    MFS_STORAGE_ENTITY_ID    vfileId;
    MFS_STORAGE_DB_CONTEXT_ID  dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_RemoveVfile");
    XDEBUG_TRACE1_2("is starting with vfile_list_handle=%#x vfile_locator=%d", vfile_list_handle, vfile_locator);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed with vFileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed with vFileLoc=%d", vfile_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListRemoveVfile (pVFListDesc->entityId, dbConId, vfileId);
        XDEBUG_IF_ERROR_3(sysStatus, "MFS_STORAGE_VFListRemoveVfile failed for entityId=%#x dbConId=%#x vfileId=%#x",
            pVFListDesc->entityId, dbConId, vfileId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MSM_MFS_VFList_RemoveVfileByIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t vfile_index)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pVFListDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_RemoveVfileByIndex");
    XDEBUG_TRACE1_2("is starting with vfile_list_handle=%#x vfile_index=%d", vfile_list_handle, vfile_index);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListRemoveVfileByIndex (pVFListDesc->entityId, vfile_index);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListRemoveVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, vfile_index);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MSM_MFS_VFList_RemoveAllVfiles (MSM_MFS_VFLIST_HANDLE vfile_list_handle)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pVFListDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_RemoveAllVfiles");
    XDEBUG_TRACE1_1("is starting with vfile_list_handle=%#x", vfile_list_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListRemoveAllVfiles (pVFListDesc->entityId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListRemoveAllVfiles failed for entityId=%#x", pVFListDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MSM_MFS_VFList_OpenVfileByIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t vfile_index,
                                               MSM_MFS_FILE_PERMISSION file_permission,
                                               MSM_MFS_VFILE_HANDLE *pVfile_handle)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pVFListDesc = NULL;
    MFS_STORAGE_ENTITY_ID    vfileId;
    MFS_STORAGE_DB_CONTEXT_ID  dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_OpenVfileByIndex");
    XDEBUG_TRACE1_2("is starting with vfile_list_handle=%#x vfile_index=%d", vfile_list_handle, vfile_index);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == pVfile_handle)
    {
        XDEBUG_ERR2_0("pVfile_handle is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, vfile_index, &dbConId, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, vfile_index);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_OpenEntity (dbConId, vfileId,
            file_permission, /*  file_permission, */
            MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
            pVfile_handle);

        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_OpenEntity failed for dbConId=%#x, vfileID=%#x", dbConId, vfileId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MSM_MFS_VFList_GetVfileLocatorByIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, uint32_t vfile_index,
                                                     SYSTEMLOCATOR_Handle *pVfile_locator)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC   *pVFListDesc = NULL;
    MFS_STORAGE_ENTITY_ID    vfileId;
    MFS_STORAGE_DB_CONTEXT_ID  dbConId;
    MFS_STORAGE_ENTITY_ID       shrecId;


    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_GetVfileLocatorByIndex");
    XDEBUG_TRACE1_2("is starting with vfile_list_handle=%#x vfile_index=%d", vfile_list_handle, vfile_index);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == pVfile_locator)
    {
        XDEBUG_ERR2_0("pVfile_locator is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, vfile_index, &dbConId, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, vfile_index);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileShrecId(dbConId, vfileId, &shrecId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileShrecId failed for dbConId=%#x vfileID=%#x", dbConId, vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_CreateVfileLocator(dbConId, vfileId, shrecId, pVfile_locator);
        XDEBUG_IF_ERROR_3(sysStatus, "MFSUTIL_CreateVfileLocator failed for dbConId=%#x vfileID=%#x shrecId=%#x",
            dbConId, vfileId, shrecId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MSM_MFS_VFList_GetDuration (MSM_MFS_VFLIST_HANDLE vfile_list_handle, xint64_t *pDuration)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA      vfileData;
    MFS_STORAGE_ENTITY_ID       vfileId;
    MFS_STORAGE_DB_CONTEXT_ID   vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MSM_MFS_ENTITY_DESC         *pVFListDesc = NULL;
    XI64                        vfileDuration;
    XI64                        totalDuration;
    uint32_t i, vfile_count = 0U;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_GetDuration");
    XDEBUG_TRACE1_1("is starting for vfile_list_handle=%#x", vfile_list_handle);

    XI64SetLong(&totalDuration, 0, 0U);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (pVFListDesc->entityId, &vfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for VFListId=%#x", pVFListDesc->entityId);
    }

    for (i = 0U; (i < vfile_count) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
    {
        sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, i, &vfileDbConId, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, i);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x", vfileId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            /* if started */
            if (XFALSE == MFSUTIL_IsInvalid64(vfileData.vfileMdiStartTime))
            {
                sysStatus = MFSHI_GetVfileDurationById(vfileDbConId, &vfileData, &vfileDuration);
                XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_GetVfileDurationById failed for vfileID=%#x, dbConId=%#x",
                    vfileData.vfileId, vfileDbConId);

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    XDEBUG_TRACE1_3("vfileId=%#x, i=%d, duration=%s", vfileId, i,
                        MFS_UTIL_XI64ToChar(&vfileDuration, buff1));

                    /* total up */
                    XI64Add(&totalDuration, &totalDuration, &vfileDuration);
                }
            }
            else
            {
                XDEBUG_TRACE1_2("vfileId=%#x, i=%d, not started", vfileId, i);
                break; /* finish when one is found not started as it is the end of the list */
            }
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3("VFList=%#x, vfile_count=%d, duration=%s",
            pVFListDesc->entityId, vfile_count, MFS_UTIL_XI64ToChar(&totalDuration, buff1));

        XI64_to_xint64_t(&totalDuration, pDuration);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MSM_MFS_VFList_Convert(MSM_MFS_VFLIST_HANDLE     vfile_list_handle,
                                     MSM_UNITS                 from_unit,
                                     MSM_REF_POINT             from_ref_point,
                                     MSM_MFS_VFILE_HANDLE      from_vfile_handle,
                                     MSM_UNITS                 to_units,
                                     MSM_REF_POINT             to_ref_point,
                                     MSM_POSITION              *pPosition,
                                     uint32_t                  *pVfile_index)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    int                     semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC     *pVFListDesc = NULL;
    MSM_MFS_ENTITY_DESC     *pVfileDesc = NULL;
    MFS_STORAGE_DB_CONTEXT_ID vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_ENTITY_ID vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    uint32_t vfile_index = 0U;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_Convert");
    XDEBUG_TRACE1_1("is starting for vfile_list_handle=%#x", vfile_list_handle);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (NULL == pPosition) /* always required */
    {
        XDEBUG_ERR2_0("pPosition is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    /* index storage required if conversion to vfile units requested */
    if ((NULL == pVfile_index) && (to_units & (MSM_UNIT_V_OFFSET | MSM_UNIT_ABS_POSITION | MSM_UNIT_ABS_BYTES)))
    {
        XDEBUG_ERR2_0("pVfile_index is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    /* handle required if conversion from vfile unit requested */
    if ((MSM_MFS_HANDLE_ILLEGAL == from_vfile_handle) &&
        (from_unit & (MSM_UNIT_V_OFFSET | MSM_UNIT_ABS_POSITION | MSM_UNIT_ABS_BYTES)))
    {
        XDEBUG_ERR2_0("from_vfile_handle is illegal");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    /* cannot request both vfile and VFList units that use the same fields in MSM_POSITION */
    if (((to_units & MSM_UNIT_V_OFFSET) && (to_units & MSM_UNIT_VFLIST_OFFSET)) ||
        ((to_units & MSM_UNIT_ABS_POSITION) && (to_units & MSM_UNIT_VFLIST_ABS_POSITION)) ||
        ((to_units & MSM_UNIT_ABS_BYTES) && (to_units & MSM_UNIT_VFLIST_ABS_BYTES)))
    {
        XDEBUG_ERR2_0("illegal unit combination");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* get VFList */
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid VFList handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MSM_MFS_HANDLE_ILLEGAL != from_vfile_handle))  /* get Vfile data */
    {
        sysStatus = MFSHI_GetDescByHandle (from_vfile_handle, &pVfileDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile=%d", from_vfile_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE != pVfileDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid vfile handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            vfileDbConId = pVfileDesc->dbConId;
            vfileId = pVfileDesc->entityId;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MSM_ALGEBRA_VFList_Convert (pVFListDesc->dbConId,
                                                pVFListDesc->entityId,
                                                from_unit,
                                                from_ref_point,
                                                vfileDbConId,
                                                vfileId,
                                                to_units,
                                                to_ref_point,
                                                pPosition,
                                                &vfile_index);

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (to_units & (MSM_UNIT_V_OFFSET | MSM_UNIT_ABS_POSITION | MSM_UNIT_ABS_BYTES)))
        {
            *pVfile_index = vfile_index;
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
}

 SYSTEM_STATUS MSM_MFS_VFList_GetSizeBytes(MSM_MFS_VFLIST_HANDLE   vfile_list_handle,
                                           MSM_MFS_VFLIST_HANDLE   vfile_list_handle_to_compare_with,
                                           MSM_MFS_SIZE_OPERATIONS op_size,
                                           xint64_t                *pTotal_bytes,
                                           xint64_t                *pShared_bytes)
 {
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC         *pVFListDesc = NULL;
    MSM_MFS_ENTITY_DESC         *pCompVFListDesc = NULL;
    MFS_STORAGE_ENTITY_ID       compVFListId = MFS_STORAGE_ENTITY_ID_INVALID;
    XI64                        totalBytes;
    XI64                        sharedBytes;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_GetSizeBytes");
    XDEBUG_TRACE1_2(" is starting for vfileHandle=%#x, op=%d", vfile_list_handle, op_size);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    XI64SetLong(&totalBytes, 0, 0U);
    XI64SetLong(&sharedBytes, 0, 0U);

    if (((E_MSM_MFS_SIZE_OPERATIONS_TOTAL == op_size) || (E_MSM_MFS_SIZE_OPERATIONS_ALL == op_size))
        && (NULL == pTotal_bytes))
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("pTotal_bytes is NULL");
    }

    if ((E_MSM_MFS_SIZE_OPERATIONS_SHARED == op_size) || (E_MSM_MFS_SIZE_OPERATIONS_ALL == op_size))
    {
        if (NULL == pShared_bytes)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0("pShared_bytes is NULL");
        }

        if (MSM_MFS_VFLIST_HANDLE_ILLEGAL == vfile_list_handle_to_compare_with)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0("vfile_list_handle_to_compare_with is invalid");
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MSM_MFS_VFLIST_HANDLE_ILLEGAL != vfile_list_handle_to_compare_with))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle_to_compare_with, &pCompVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle_to_compare_with=%d", vfile_list_handle_to_compare_with);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pCompVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
        else
        {
            compVFListId = pCompVFListDesc->entityId;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_ALGEBRA_GetVFListVolumeBytes (pVFListDesc->dbConId,
                                                      pVFListDesc->entityId,
                                                      compVFListId,
                                                      op_size, &totalBytes, &sharedBytes);

        XDEBUG_TRACE1_3("VFList=%#x, total=%s, shared=%s", pVFListDesc->entityId,
                    MFS_UTIL_XI64ToChar(&totalBytes, buf1),
                    MFS_UTIL_XI64ToChar(&sharedBytes, buf2));
    }

    /* convert the returned values to xint64_t */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (((op_size == E_MSM_MFS_SIZE_OPERATIONS_TOTAL) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
            && (pTotal_bytes != NULL))
        {
            XI64_to_xint64_t(&totalBytes, pTotal_bytes);
        }

        if (((op_size == E_MSM_MFS_SIZE_OPERATIONS_SHARED) || (op_size == E_MSM_MFS_SIZE_OPERATIONS_ALL))
            && (pShared_bytes != NULL))
        {
            XI64_to_xint64_t(&sharedBytes, pShared_bytes);
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
 }



static SYSTEM_STATUS MFSHI_CloneVfileData(MFS_STORAGE_DB_CONTEXT_ID vfileDbConId,
                                          MFS_STORAGE_VFILE_DATA *pVfileData,
                                          XBOOL isTemp,
                                          XBOOL bKeepRecState)
 {
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID clonedVfileId;
    /* It contains the MDI position in time (msec) and byte */
    MFS_LOW_POSITION            mdiRecCurPos;
    XBOOL                       bStoreMdiIndex = XTRUE;
    MFS_STORAGE_SHREC_DATA      shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_CloneVfileData");

    sysStatus = MFS_STORAGE_GetNewEntityId(vfileDbConId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE, &clonedVfileId);
    XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_GetNewEntityId failed for TYPE_VFILE");

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVfileData->vfileId = clonedVfileId;
        pVfileData->isTemp = isTemp;

        /* check if the end_time is infinite.
        If this is the case, check if the clone should keep the
        rec state. If yes, leave the end time infinite
        If not, get the current MDI time and update it
        in the vfile clone info.
        If the end time isn't infinite, the original vfile already stopped to record.
        */
        if (MFSUTIL_IsInvalid64(pVfileData->vfileMdiEndTime) && (XFALSE == bKeepRecState))
        {
            sysStatus = MFS_STORAGE_GetShrecData(vfileDbConId, pVfileData->vfileShrecId, &shrecData);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed shrecId=%#x", pVfileData->vfileShrecId);

            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition(vfileDbConId, &shrecData,
                                                                    bStoreMdiIndex,
                                                                    &mdiRecCurPos,
                                                                    XTRUE);
                XDEBUG_IF_ERROR_2(sysStatus, "MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition failed dbConId=%#x, shrecId=%#x",
                    vfileDbConId, shrecData.shrecId);
            }

            /* if we have the actual position (time and offset) of MDI update it in storage for this vfile */
            if(SYSTEM_STATUS_IS_OK(sysStatus))
            {
                XI64Set(&pVfileData->vfileMdiEndTime, &mdiRecCurPos.time64);
                XI64Set(&pVfileData->vfileMdiEndBytes, &mdiRecCurPos.offset);
            }
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_CreateVfileEntity(vfileDbConId, pVfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateVfileEntity failed for clonedvfileID=%#x", pVfileData->vfileId);
    }

    return (sysStatus);
 }


static SYSTEM_STATUS MFSHI_VFListAddVfile(MFS_STORAGE_ENTITY_ID VFListId,
                                         MFS_STORAGE_DB_CONTEXT_ID vfileDbConId,
                                         const MFS_STORAGE_VFILE_DATA *pVfileData,
                                         uint32_t vfile_index)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFLIST_VFILE_DATA VFListVFData;
    XI64 newAbsTime, newAbsBytes, startTime, startBytes;
    MFS_STORAGE_ENTITY_ID vfileShrecId;
    MFS_STORAGE_ENTITY_ID vfileId;
    MFS_STORAGE_VFILE_DATA vfileData;

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_VFListAddVfile");

    vfileId = pVfileData->vfileId;

    sysStatus = MFS_STORAGE_VFListAddVfile(VFListId, vfileDbConId, vfileId);
    XDEBUG_IF_ERROR_3(sysStatus, "MFS_STORAGE_VFListAddVfile failed for entityId=%#x dbConId=%#x vfileId=%#x",
        VFListId, vfileDbConId, vfileId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        vfileShrecId = pVfileData->vfileShrecId;
        XI64SetLong(&newAbsTime, 0, 0U);
        XI64SetLong(&newAbsBytes, 0, 0U);
        XI64Set(&startTime, &pVfileData->vfileMdiStartTime);
        XI64Set(&startBytes, &pVfileData->vfileMdiStartBytes);

        /* if not first set absTime & absBytes based on previous absolute and duration/size */
        if (0U != vfile_index)
        {
            /* get previous vfile data in list */
            sysStatus = MFS_STORAGE_VFListGetVFData(VFListId, vfile_index-1U, &VFListVFData);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVFData failed for entityId=%#x vfile_index=%d",
                VFListId, vfile_index-1U);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* get previous vfile data */
                sysStatus = MFS_STORAGE_GetVfileData(VFListVFData.dbConId, VFListVFData.vfileId, &vfileData);
                XDEBUG_IF_ERROR_1(sysStatus, "Failed to get vfile data, VfileId - %#x", VFListVFData.vfileId);
            }

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* original duration = vfileMdiEndTime - origMdiStartTime (use orig in case it has been trimmed)*/
                XI64Sub(&newAbsTime, &vfileData.vfileMdiEndTime, &VFListVFData.origMdiStartTime);
                /* add previous abs time to get abs time of the new one */
                XI64Add(&newAbsTime, &VFListVFData.absTime, &newAbsTime);

                /* original size = vfileMdiEndBytes - origMdiStartBytes (use orig in case it has been trimmed)*/
                XI64Sub(&newAbsBytes, &vfileData.vfileMdiEndBytes, &VFListVFData.origMdiStartBytes);
                /* add previous abs bytes to get abs byte of the new one */
                XI64Add(&newAbsBytes, &VFListVFData.absBytes, &newAbsBytes);
            }
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            /* Get VFList vfile data in list */
            sysStatus = MFS_STORAGE_VFListGetVFData(VFListId, vfile_index, &VFListVFData);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVFData failed for entityId=%#x vfile_index=%d",
                VFListId, vfile_index);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus)) /* update the data */
        {
            /* update with new props */
            VFListVFData.vfileShrecId = vfileShrecId;
            /* store original vfile mdi start time */
            XI64Set(&VFListVFData.origMdiStartTime, &startTime);
            XI64Set(&VFListVFData.origMdiStartBytes, &startBytes);
            /* store new absolutes */
            XI64Set(&VFListVFData.absTime, &newAbsTime);
            XI64Set(&VFListVFData.absBytes, &newAbsBytes);

            /* Set VFList vfile data in list */
            sysStatus = MFS_STORAGE_VFListSetVFData(VFListId, vfile_index, &VFListVFData);
            XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListSetVFData failed for entityId=%#x vfile_index=%d",
                VFListId, vfile_index);
        }


        XDEBUG_TRACE1_4("Added vfile=%#x to VFList=%#x vfile_index=%d sysStatus=%#x", vfileId, VFListId, vfile_index, sysStatus);
    }

    return (sysStatus);
}


SYSTEM_STATUS MSM_MFS_VFList_Clone(MSM_MFS_VFLIST_HANDLE vfile_list_handle,
                                   uint32_t options,
                                   MSM_MFS_VFLIST_HANDLE *pNew_vfile_list_handle)
 {
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    SYSTEM_STATUS            tempStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    MSM_MFS_ENTITY_DESC         *pVFListDesc = NULL;
    MFS_STORAGE_DB_CONTEXT_ID   dbConId;
    MFS_STORAGE_ENTITY_ID       entityId;
    MSM_MFS_VFLIST_HANDLE       entityHandle = MSM_MFS_HANDLE_ILLEGAL;
    MSM_MFS_ENTITY_DESC         *pEntityDesc = NULL;

    uint32_t                    i;
    uint32_t                    vfile_count = 0U;
    MFS_STORAGE_DB_CONTEXT_ID   vfileDbConId;
    MFS_STORAGE_ENTITY_ID       vfileId;
    MFS_STORAGE_VFILE_DATA      vfileData;

    XBOOL                       inTransaction = XFALSE;
    XBOOL isTemp = XFALSE, bKeepRecState = XFALSE;
    bool exists = false;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_Clone");
    XDEBUG_TRACE1_2("is starting with vfile_list_handle=%#x options=%#x", vfile_list_handle, options);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == pNew_vfile_list_handle)
    {
        XDEBUG_ERR2_0("pNew_vfile_list_handle is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListExists(pVFListDesc->dbConId, pVFListDesc->entityId, &exists);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_VFListExists failed");

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (false == exists))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (pVFListDesc->entityId, &vfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for VFListId=%#x", pVFListDesc->entityId);
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* always on primary disk */
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    /* all vfiles may not always be on the same disk so more transactions maybe needed !!! */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNewEntityId(dbConId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST, &entityId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetNewEntityId failed for dbConId=%#x", dbConId);
    }

    /* give all vfiles same temp status */
    if ((options & MSM_MFS_VCREATE_OPT_TEMP) || (options & MSM_MFS_VCREATE_OPT_QUERY))
    {
        isTemp = XTRUE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_CreateVFListEntity(dbConId, entityId, isTemp);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateVFListEntity failed for VFListId=%#x", entityId);
    }


    for (i = 0U; (i < vfile_count) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
    {
        sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, i, &vfileDbConId, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, i);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileData failed for vfileId=%#x, dbConId=%#x", vfileId, dbConId);
        }

        /* if on last vfile in list allow the keep option */
        if ((i == (vfile_count - 1U)) && (options & MSM_MFS_VCREATE_OPT_KEEP_REC))
        {
            bKeepRecState = XTRUE;
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {   /* vfileData is resused and will hold the cloned vfile data after this call */
            sysStatus = MFSHI_CloneVfileData(vfileDbConId, &vfileData, isTemp, bKeepRecState);
            XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_CloneVfileData failed");
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus)) /* add to VFList */
        {
            sysStatus = MFSHI_VFListAddVfile(entityId, vfileDbConId, &vfileData, i);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_VFListAddVfile failed for entityId=%#x vfile_index=%d",
                entityId, i);
        }
    }


    if (inTransaction == XTRUE)
    {
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, "MFS_STORAGE_EndDBTransaction failed");
            if (!SYSTEM_STATUS_IS_OK(tempStatus))
            {
                sysStatus = tempStatus;
            }
        }
        else
        {
            tempStatus = MFS_STORAGE_RollbackDBTransaction(dbConId, true);
        }

        inTransaction = XFALSE;
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* increment the global counter of the write
        handles and gives the handle to the shrec */
        entityHandle = lastUsedWriteHandle++;

        /* allocate a MFS High descriptor for this shrec entity */
        sysStatus = MFSHI_AllocateDesc(&pEntityDesc);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSHI_AllocateDesc failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* update the information into the descriptor */
        pEntityDesc->writeHandle = entityHandle;
        pEntityDesc->entityId = entityId;
        pEntityDesc->entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST;
        pEntityDesc->numOfHighLevelClients = 1U;
        pEntityDesc->dbConId = dbConId;

        *pNew_vfile_list_handle = entityHandle;
    }


    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return (sysStatus);
 }


 SYSTEM_STATUS MSM_MFS_VFList_Open (SYSTEMLOCATOR_Handle    vfile_list_locator,
                                   MSM_MFS_FILE_PERMISSION  file_permission,
                                   MSM_MFS_VFLIST_HANDLE    *pVfile_list_handle)
 {
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    int                                 semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID               VFListId;
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_Open");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVFListIdByVFListLocator (vfile_list_locator, &VFListId);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetVFListIdByVFListLocator failed with VFListLoc=%d", vfile_list_locator);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_3("is starting with VFListLoc=%d, VFListId=%#x, dbConId=%#x", vfile_list_locator, VFListId, dbConId);

        sysStatus = MFSHI_OpenEntity (dbConId, VFListId,
            file_permission,
            MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST,
            pVfile_list_handle);

        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_OpenEntity failed for VFListId=%#x, dbConId=%#x", VFListId, dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;

 }

 SYSTEM_STATUS MSM_MFS_VFList_Close (MSM_MFS_VFLIST_HANDLE vfile_list_handle)
 {
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pVFListDesc = NULL;
    bool                            exists = false;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_Close");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    /* find the descriptor for the specified vfile.  */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
            XDEBUG_ERR2_1("MFSHI_GetDescByHandle failed for vfileHandle=%#x", vfile_list_handle);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("vfileHandle=%#x, vfileId=%#x", vfile_list_handle, pVFListDesc->entityId);

        sysStatus = MFS_STORAGE_VFListExists(pVFListDesc->dbConId, pVFListDesc->entityId, &exists);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_VFListExists failed");

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (false == exists))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* check if the counter is already 0 before decreasing it */
        if (0U == pVFListDesc->numOfHighLevelClients)
        {
            XDEBUG_WARN1_1("can't decrease numOfHighLevelClients for VFList %#x", vfile_list_handle);
        }
        else
        {
            /* decrement the number of high level clients */
            pVFListDesc->numOfHighLevelClients--;
        }

        /* check if this VFList is still used by an high level client.
           If not, close the entity in storage and release the descriptor. */
        if (0U == pVFListDesc->numOfHighLevelClients)
        {
            XDEBUG_TRACE1_2("num of high level client = %d for VFList %#x",
                pVFListDesc->numOfHighLevelClients,
                pVFListDesc->entityId);

            if (XTRUE == pVFListDesc->bToBeDeleted)
            {
                XDEBUG_TRACE1_1("VFList=%#x is marked to deleted", pVFListDesc->entityId);

                sysStatus = MFSHI_DeleteVFList(pVFListDesc->dbConId, pVFListDesc->entityId);
                XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_DeleteVFList failed VFListId=%#x", pVFListDesc->entityId);
            }
            else
            {
                sysStatus = MFSHI_ReleaseDescByHandle (vfile_list_handle);
                XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_ReleaseDescByHandle failed for vfile_list_handle=%#x", vfile_list_handle);
            }
        }
        else
        {
            XDEBUG_TRACE1_1("num of high level clients=%d", pVFListDesc->numOfHighLevelClients);

            /* if the write handle then close it so it can be reopened if a read handle is still open */
            if (pVFListDesc->writeHandle == vfile_list_handle)
            {
                pVFListDesc->writeHandle = MSM_MFS_HANDLE_ILLEGAL;
            }
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
 }


 SYSTEM_STATUS MSM_MFS_Shrec_GetDiskUID(SYSTEMLOCATOR_Handle shrec_locator, PDM_FS_UID *pDiskUid)
 {
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId;
    MFS_DISK_UID                    mfsDiskUid;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_GetDiskUID");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == pDiskUid)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("pDiskUid NULL");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetDiskUIdByDBConId(dbConId, mfsDiskUid);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_DISKMAN_GetDiskUIdByDBConId failed for dbConId=%#x", dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_ConvertMfsDiskUidToPdmFormat(mfsDiskUid, pDiskUid);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_DISKMAN_ConvertDiskMfsUidToPdmFormat failed for shrecLoc=%#x", shrec_locator);
    }


    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
 }


SYSTEM_STATUS MSM_MFS_Shrec_SetSourceLocator(MSM_MFS_SHREC_HANDLE shrec_handle, SYSTEMLOCATOR_Handle source_locator)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pShrecDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_SetSourceLocator");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for shrec_handle=%#x", shrec_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC != pShrecDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_SetShrecSource(pShrecDesc->dbConId, pShrecDesc->entityId, source_locator);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_SetShrecSource failed for shrec=%#x", pShrecDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


SYSTEM_STATUS MSM_MFS_Shrec_GetSourceLocator(MSM_MFS_SHREC_HANDLE shrec_handle, SYSTEMLOCATOR_Handle *source_locator)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pShrecDesc = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_Shrec_GetSourceLocator");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == source_locator)
    {
        XDEBUG_ERR2_0("NULL source_locator");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (shrec_handle, &pShrecDesc);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_GetDescByHandle failed for shrec_handle=%#x", shrec_handle);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC != pShrecDesc->entityType))
        {
            XDEBUG_ERR2_0("invalid handle");
            sysStatus = MSM_MFS_STATUS_INVALID_SHREC_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecSource(pShrecDesc->dbConId, pShrecDesc->entityId, source_locator);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecSource failed for shrec=%#x", pShrecDesc->entityId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


SYSTEM_STATUS MSM_MFS_VFList_GetLastVfileBySource (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle source_locator, SYSTEMLOCATOR_Handle *vfile_locator)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pVFListDesc = NULL;
    MFS_STORAGE_ENTITY_ID           last_vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_ENTITY_ID           last_vfileShrecId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID       last_vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_ENTITY_ID           vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID       vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    uint32_t i, vfile_count = 0U;
    MFS_STORAGE_VFILE_DATA          vfileData;
    uint32_t uri_size = 0U;
    bool match = false, exists = false;
    uint8_t uri_buffer[256];

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_GetLastVfileBySource");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == vfile_locator)
    {
        XDEBUG_ERR2_0("NULL vfile_locator");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
            XDEBUG_ERR2_1("invalid handle for vfile_list_handle=%#x", vfile_list_handle);
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListExists(pVFListDesc->dbConId, pVFListDesc->entityId, &exists);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_VFListExists failed");

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (false == exists))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (SYSTEMLOCATOR_NULL_HANDLE != source_locator))
    {
        sysStatus = SYSTEMLOCATOR_GetSize(source_locator, &uri_size);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (uri_size > sizeof(uri_buffer)))
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (uri_size > 0U))
        {
            sysStatus = SYSTEMLOCATOR_GetURI(source_locator, uri_size, uri_buffer);
            if (!SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (pVFListDesc->entityId, &vfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for VFListId=%#x", pVFListDesc->entityId);
    }

    for (i = 0U; (i < vfile_count) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
    {
        sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, i, &vfileDbConId, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, i);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileData failed for vfileId=%#x, dbConId=%#x", vfileId, vfileDbConId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_IsShrecSourceAMatch(vfileDbConId, vfileData.vfileShrecId, (char*)uri_buffer, &match);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_IsShrecSourceAMatch failed for shrec=%#x", vfileData.vfileShrecId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (true == match))
        {
            last_vfileDbConId = vfileDbConId;
            last_vfileId = vfileId;
            last_vfileShrecId = vfileData.vfileShrecId;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (MFS_STORAGE_ENTITY_ID_INVALID != last_vfileId)
        {
            sysStatus = MFSUTIL_CreateVfileLocator(last_vfileDbConId,
                                                   last_vfileId,
                                                   last_vfileShrecId,
                                                   vfile_locator);

            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_CreateVfileLocator failed for vfileID=%#x, dbConId=%#x",
               last_vfileId, last_vfileDbConId);
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_OBJECT_NOT_FOUND;
            XDEBUG_WARN2_2("source not found in VFList=%#x vfile_count=%d", pVFListDesc->entityId, vfile_count);
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


SYSTEM_STATUS MSM_MFS_VFList_GetShrecsBySource (MSM_MFS_VFLIST_HANDLE vfile_list_handle, SYSTEMLOCATOR_Handle source_locator, SYSTEMLOCATOR_Handle *shrec_locator_array, uint32_t *array_size)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pVFListDesc = NULL;
    SYSTEMLOCATOR_Handle            shrecLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    MFS_STORAGE_ENTITY_ID           vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID       vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    uint32_t i, j, vfile_count = 0U;
    MFS_STORAGE_VFILE_DATA          vfileData;
    uint32_t req_size = 0U, stored_count = 0U;
    uint32_t uri_size = 0U;
    bool match = false, exists = false;
    bool size_insufficient = false;
    uint8_t uri_buffer[256];

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_GetShrecsBySource");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    uri_buffer[0] = 0U;

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == array_size)
    {
        XDEBUG_ERR2_0("array_size NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
            XDEBUG_ERR2_1("invalid handle for vfile_list_handle=%#x", vfile_list_handle);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListExists(pVFListDesc->dbConId, pVFListDesc->entityId, &exists);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_VFListExists failed");

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (false == exists))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (SYSTEMLOCATOR_NULL_HANDLE != source_locator))
    {
        sysStatus = SYSTEMLOCATOR_GetSize(source_locator, &uri_size);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (uri_size > sizeof(uri_buffer)))
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (uri_size > 0U))
        {
            sysStatus = SYSTEMLOCATOR_GetURI(source_locator, uri_size, uri_buffer);
            if (!SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (pVFListDesc->entityId, &vfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for VFListId=%#x", pVFListDesc->entityId);
    }

    for (i = 0U; (i < vfile_count) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
    {
        sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, i, &vfileDbConId, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, i);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_GetVfileData(vfileDbConId, vfileId, &vfileData);
            XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_GetVfileData failed for vfileId=%#x, dbConId=%#x", vfileId, vfileDbConId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFS_STORAGE_IsShrecSourceAMatch(vfileDbConId, vfileData.vfileShrecId, (char*)uri_buffer, &match);
            XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_IsShrecSourceAMatch failed for shrec=%#x", vfileData.vfileShrecId);
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (true == match))
        {
            req_size++;

            if ((NULL != shrec_locator_array) && (stored_count < *array_size))
            {
                sysStatus = MFSUTIL_CreateShrecLocator(vfileDbConId, vfileData.vfileShrecId, &shrecLocator);

                if (SYSTEM_STATUS_IS_OK(sysStatus))
                {
                    match = false; /* reset the flag and search list to ensure the shrec is unique in the list */

                    for (j=0U; j<stored_count; j++)
                    {
                        sysStatus = SYSTEMLOCATOR_Compare(shrec_locator_array[j], shrecLocator, &match);

                        if (SYSTEM_STATUS_IS_OK(sysStatus) && (true == match)) /* if shrec already in list skip it */
                        {
                            sysStatus = SYSTEMLOCATOR_Delete(shrecLocator);
                            XDEBUG_IF_ERROR_0(sysStatus, "SYSTEMLOCATOR_Delete failed");
                            shrecLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;

                            break; /* finish search of shrec list */
                        }
                    }

                    /* add unique shrec locator to list */
                    if (SYSTEM_STATUS_IS_OK(sysStatus) && (false == match))
                    {
                        /* store handle */
                        shrec_locator_array[stored_count++] = shrecLocator;
                        shrecLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
                    }
                }
            }
            else /* size insufficient */
            {
                size_insufficient = true;
            }
        }
    }


    /* if insufficient storage or other error - delete any stored locators */
    if (!SYSTEM_STATUS_IS_OK(sysStatus) || (true == size_insufficient))
    {
        for (i = 0U; i < stored_count; i++)
        {
            if (SYSTEMLOCATOR_ILLEGAL_HANDLE != shrec_locator_array[i])
            {
                sysStatus = SYSTEMLOCATOR_Delete(shrec_locator_array[i]);
                XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_Delete failed i=%d", i);
            }
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (true == size_insufficient) /* storage insufficient return the required size */
        {
            *array_size = req_size;
            sysStatus = MSM_MFS_STATUS_INSUFFICIENT_STORAGE;
        }
        else /* return size and MFS status */
        {
            *array_size = stored_count;
            sysStatus = MSM_MFS_STATUS_OK;
        }
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
    }


    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


SYSTEM_STATUS MSM_MFS_VFList_GetVfileIndex (MSM_MFS_VFLIST_HANDLE vfile_list_handle, MSM_MFS_VFILE_HANDLE vfile_handle, uint32_t *pIndex, uint32_t *pVfile_count)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC             *pVFListDesc = NULL;
    MSM_MFS_ENTITY_DESC             *pVFileDesc = NULL;
    MFS_STORAGE_ENTITY_ID           vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_DB_CONTEXT_ID       vfileDbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    uint32_t i, vfile_count = 0U;
    bool found = false;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFList_GetVfileIndex");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (NULL == pIndex)
    {
        XDEBUG_ERR2_0("pIndex NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* get VFList Desc */
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_list_handle, &pVFListDesc);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST != pVFListDesc->entityType))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFLIST_HANDLE;
            XDEBUG_ERR2_1("invalid handle for vfile_list_handle=%#x", vfile_list_handle);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* get VFile Desc */
    {
        sysStatus = MFSHI_GetDescByHandle (vfile_handle, &pVFileDesc);
        if (!SYSTEM_STATUS_IS_OK(sysStatus) || (MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE != pVFileDesc->entityType))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_VFILE_HANDLE;
            XDEBUG_ERR2_1("invalid handle for vfile_handle=%#x", vfile_handle);
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_VFListGetVfileCount (pVFListDesc->entityId, &vfile_count);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_VFListGetVfileCount failed for entityId=%#x", pVFListDesc->entityId);
    }


    for (i = 0U; (i < vfile_count) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
    {
        sysStatus = MFS_STORAGE_VFListGetVfileIdByIndex (pVFListDesc->entityId, i, &vfileDbConId, &vfileId);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_VFListGetVfileByIndex failed for entityId=%#x vfile_index=%d",
            pVFListDesc->entityId, i);

        /* match vfile and get index */
        if (SYSTEM_STATUS_IS_OK(sysStatus) && (pVFileDesc->entityId == vfileId) && (pVFListDesc->dbConId == vfileDbConId))
        {
            *pIndex = i;
            found = true;
            XDEBUG_TRACE1_2("index=%d count=%d", i, vfile_count);
            break;
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (NULL != pVfile_count) /* if count requested */
        {
            *pVfile_count = vfile_count;
        }

        /* if OK but not found in list */
        if (false == found)
        {
            sysStatus = MSM_MFS_STATUS_OBJECT_NOT_FOUND;
            XDEBUG_WARN1_1("vfile not found. vfile_count=%d", vfile_count);
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

SYSTEM_STATUS MSM_MFS_IsSourceLocatorUpdateRequired(bool *isRequired)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;
    int             semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID dbConId;
    bool isUpdateReq = false;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_IsSourceLocatorUpdateRequired");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (NULL == isRequired)
    {
        XDEBUG_ERR2_0("isRequired NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* check just the primary */
        sysStatus = MFS_STORAGE_IsShrecSourceUpdReq(dbConId, &isUpdateReq);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            *isRequired = isUpdateReq;
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

/****************************   SHARED PLANNER code *************************************/

SYSTEM_STATUS MFS_LOW_ExportVfile(SYSTEMLOCATOR_Handle vfile_locator, uint8_t **buffer, uint32_t *bufferLength)
{
    SYSTEM_STATUS                   sysStatus   = MSM_MFS_STATUS_OK;
    int                             semStatus   = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID           vfileId;
    MFS_STORAGE_VFILE_DATA          vfileData;
    MFS_STORAGE_SHREC_DATA          shrecData;
    int                             segmentNum;
    XBOOL                           isAllocated = XFALSE;
    MFS_STORAGE_SHREC_SEGMENT_DATA *segmentData = NULL;
    MFS_STORAGE_DB_CONTEXT_ID       dbConId     = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    XBOOL                           vfileMdiStartTimeInvalid;
    XBOOL                           vfileMdiEndTimeInvalid;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_ExportVfile");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if ((NULL == buffer) || (NULL == bufferLength))
    {
        XDEBUG_ERR2_0("Invalid param buffer or bufferLength NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        if(!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1(" MFSUTIL_GetVfileIdByVfileLocator failed with vfileLoc=%d", vfile_locator);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetDbConIdByVfileLocator failed for vfileId=%#x", vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x ", vfileId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {

        vfileMdiStartTimeInvalid = MFSUTIL_IsInvalid64(vfileData.vfileMdiStartTime);
        vfileMdiEndTimeInvalid   = MFSUTIL_IsInvalid64(vfileData.vfileMdiEndTime);

        if (vfileMdiStartTimeInvalid || vfileMdiEndTimeInvalid)
        {
            XDEBUG_ERR2_0("Vfile is not completely recorded");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrecID=%#x", vfileData.vfileShrecId);
    }

    /* Get the list of shrec segments */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_AllocateShrecSegmentsArray(dbConId, shrecData.shrecId, &segmentData, &segmentNum, &isAllocated);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_AllocateShrecSegmentsArray failed for shrecId=%#x", shrecData.shrecId);
    }

    /* Serialize all the information into a buffer */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_SERIALIZE_SerializeData(&vfileData, &shrecData, segmentData, segmentNum, buffer, bufferLength);
        XDEBUG_TRACE1_2("MFSUTIL_SerializeData returned len=%d, buffer=%p", *bufferLength, *buffer);
    }

    if ((isAllocated == XTRUE) && (segmentData != NULL))
    {
        MFSMemFree((void**)(&segmentData));
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

SYSTEM_STATUS MFS_LOW_ExportReleaseBuffer(uint8_t **buffer)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_ExportReleaseBuffer");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (NULL == buffer)
    {
        XDEBUG_ERR2_0("Invalid param buffer NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        MFSMemFree((void**)buffer);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


SYSTEM_STATUS MFS_LOW_ImportVfile(SYSTEMLOCATOR_Handle ref_locator, const uint8_t *buffer, uint32_t bufferLength, MSM_MFS_VFILE_HANDLE *pVfile_handle)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK, tempStatus = MSM_MFS_STATUS_OK;
    int                      semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA   vfileData;
    MFS_STORAGE_SHREC_DATA   shrecData;
    int                      segmentNum = 0;
    MFS_STORAGE_SHREC_SEGMENT_DATA *segmentData = NULL;
    MFS_STORAGE_DB_CONTEXT_ID dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_ENTITY_ID shrecId = MFS_STORAGE_ENTITY_ID_INVALID;
    MFS_STORAGE_ENTITY_ID vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    int i;
    XBOOL inTransaction = XFALSE;
    SYSTEMLOCATOR_Type locator_type;
    static uint8_t dirPath[MFS_LOW_MAX_PATH_SIZE];
    char dirName[MFS_LOW_MAX_FILE_NAME];

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_ImportVfile");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    XDEBUG_TRACE1_1("Params buffer len=%d", bufferLength);

    if ((NULL == buffer) || (NULL == pVfile_handle))
    {
        XDEBUG_ERR2_0("Invalid param buffer or pVfile_handle NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* check ref_locator type and prevent a vfile locator being used */
    {
        sysStatus = SYSTEMLOCATOR_GetType(ref_locator, &locator_type);
        XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_GetType failed for ref_locator %d", ref_locator);

        if (SYSTEM_STATUS_IS_OK(sysStatus) && (SYSTEMLOCATOR_TYPE_VFILE == locator_type))
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_2("vfile locator passed as ref_locator=%d type=%d", ref_locator, locator_type);
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_SERIALIZE_DeSerializeData(buffer, bufferLength, &vfileData, &shrecData, &segmentData, &segmentNum);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_DeSerializeData failed");
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetPrimaryDBConId(&dbConId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_DISKMAN_GetPrimaryDBConId failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNewEntityId(dbConId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, &shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* create the path of the directory: /mount_point/Sid */
        sysStatus = MFSHI_CreateDirName(shrecId, (uint8_t *)dirName);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSHI_CreateDirName failed for shrecId=%#x", shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_BuildDirPath(dbConId, (const XCHAR *)MFS_DEFAULT_REC_PARTITION, (const XCHAR *)dirName, (XCHAR *)dirPath);
    }

    /* create the directory.
       The function checks if a directory with the name already exists.
       In this case, the existing directory is removed and the new dir is created.
    */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_MakeDir ((XCHAR *)dirPath);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_MakeDir failed for dir = %s", dirPath);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* create the path of the stream file to store it in MFS_Storage. */
        sysStatus = MFSUTIL_BuildDBPath ((const XCHAR *)MFS_DEFAULT_REC_PARTITION,
                                         (const XCHAR *)dirName,
                                         (XCHAR *)MSM_MFS_STREAM_NAME,
                                         (XCHAR *)shrecData.pfilePath);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_BuildDBPath failed for dirPath=%s", dirPath);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        shrecData.shrecId = shrecId;
        sysStatus = MFS_STORAGE_CreateShrecEntity(dbConId, &shrecData);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNewEntityId(dbConId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE, &vfileId);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_GetNewEntityId failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        vfileData.vfileId = vfileId;
        vfileData.vfileShrecId = shrecId;
        vfileData.isTemp = XTRUE; /* mark all imported vfiles as temp */

        sysStatus = MFS_STORAGE_CreateVfileEntity(dbConId, &vfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_CreateVfileEntity failed for vfileId=%#x", vfileId);
    }


    for (i=0; (i<segmentNum) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
    {
        segmentData[i].segShrecId = shrecId;
        sysStatus = MFS_STORAGE_CreateShrecSegment(dbConId, &segmentData[i]);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_CreateShrecSegment[%d] failed for shrecId=%#x", i, shrecId);
    }


    if (NULL != segmentData)
    {
        MFSMemFree((void**)(&segmentData));
    }

    if (inTransaction == XTRUE) /* if in a transaction complete it or rollback on error */
    {
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, "MFS_STORAGE_EndDBTransaction failed");
            if (!SYSTEM_STATUS_IS_OK(tempStatus))
            {
                sysStatus = tempStatus;
            }
        }
        else
        {
            tempStatus = MFS_STORAGE_RollbackDBTransaction(dbConId, true);
        }

        inTransaction = XFALSE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_StoreVfileRefLocator(dbConId, vfileId, shrecId, ref_locator);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_StoreNewRefLocVfileLocPair failed");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSHI_OpenEntity (dbConId, vfileId,
            E_MSM_MFS_FILE_PERMISSION_WRITE,  /* give write permissions */
            MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
            pVfile_handle);

        XDEBUG_IF_ERROR_2(sysStatus, "MFSHI_OpenEntity failed for vfileID=%#x, dbConId=%#x ", vfileId, dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


SYSTEM_STATUS MFS_LOW_GetWorkingParentDir(MSM_MFS_VFILE_HANDLE vfileHandle,
                                    MFS_LOW_FILE_PATH *workingParentDir)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_ENTITY_DESC    *pVfileDesc;
    MFS_STORAGE_ENTITY_ID  shrecId;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_GetWorkingParentDir");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    /* find the descriptor for the specified vfile.  */
    status = MFSHI_GetDescByHandle (vfileHandle, &pVfileDesc);
    XDEBUG_IF_ERROR_1(status, "getDescByHandle failed for vfile_handle=%#x", vfileHandle);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetVfileShrecId(pVfileDesc->dbConId, pVfileDesc->entityId, &shrecId);
        XDEBUG_IF_ERROR_2(status, "getVfileShrecId failed for vfileId=%#x, dbConId=%#x",
            pVfileDesc->entityId, pVfileDesc->dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetShrecParentDirByShrecId (pVfileDesc->dbConId, shrecId, *workingParentDir);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetShrecParentDirByShrecId failed for shrecId=%#x dbConId=%#x",
            shrecId, pVfileDesc->dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MFS_LOW_GetRootDir(MFS_LOW_FILE_PATH *rootDir) /* get dir on primary disk */
{
    return MFS_LOW_GetRootDir_By_Disk(SYSTEMCOMMON_DEVICE_HANDLE_INVALID, rootDir);
}

SYSTEM_STATUS MFS_LOW_GetRootDir_By_Disk(SYSTEMCOMMON_DEVICE_HANDLE diskHandle, MFS_LOW_FILE_PATH *rootDir)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    int                 semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_LOW_GetRootDir_By_Disk");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetPartitionRootDir(diskHandle, (XCHAR*)MFS_DEFAULT_REC_PARTITION, *rootDir);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetPartitionRootDir failed, diskHandle=%#x", diskHandle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}

SYSTEM_STATUS MSM_MFS_VFile_GetSpanEx (SYSTEMLOCATOR_Handle vfile_locator,
                                     const MSM_POSITION *pPosition,
                                     MSM_UNITS units,
                                     bool *pIsGc,
                                     xint64_t *pStartBytes,
                                     xint64_t *pStartTime,
                                     xint64_t *pEndBytes,
                                     xint64_t *pEndTime,
                                     MSM_MFS_REQUEST_STATUS *pReqStatus)
{

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_GetSpanEx");
    XDEBUG_TRACE1_0("Start");

    return MFSHI_GetSpan(vfile_locator,pPosition,units,pIsGc,pStartBytes,pStartTime,pEndBytes,pEndTime,pReqStatus);

}
SYSTEM_STATUS MSM_MFS_VFile_GetSpan (SYSTEMLOCATOR_Handle vfile_locator,
                                     const MSM_POSITION *pPosition,
                                     MSM_UNITS units,
                                     bool *pIsGc,
                                     xint64_t *pStartTime,
                                     xint64_t *pEndTime,
                                     MSM_MFS_REQUEST_STATUS *pReqStatus)
{

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_GetSpan");
    XDEBUG_TRACE1_0("Start");

    return MFSHI_GetSpan(vfile_locator,pPosition,units,pIsGc,NULL,pStartTime,NULL,pEndTime,pReqStatus);

}

static SYSTEM_STATUS MFSHI_GetSpan(SYSTEMLOCATOR_Handle vfile_locator,
                            const MSM_POSITION *pPosition,
                            MSM_UNITS units,
                            bool *pIsGc,
                            xint64_t *pStartBytes,
                            xint64_t *pStartTime,
                            xint64_t *pEndBytes,
                            xint64_t *pEndTime,
                            MSM_MFS_REQUEST_STATUS *pReqStatus)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;
    int             semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID dbConId;
    MFS_STORAGE_ENTITY_ID vfileId;
    MFS_STORAGE_VFILE_DATA vfileData;
    MSM_REF_POINT ref_point;
    MSM_POSITION pos;
    XI64  absPosition;
    XI64  startTime;
    XI64  startBytes;
    XI64  endTime;
    XI64  endBytes;
    XBOOL isGc = XFALSE;
    MFS_LOW_REQUEST_STATUS lowReqStat;
#ifdef MFS_XDEBUG
    MFS_HEX64 buf1;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_GetSpan");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if (units & (MSM_UNIT_VFLIST_OFFSET | MSM_UNIT_VFLIST_ABS_POSITION | MSM_UNIT_VFLIST_ABS_BYTES))
    {
        XDEBUG_ERR2_0("units not supported");
        sysStatus = MSM_MFS_STATUS_NOT_SUPPORTED;
    }
    if (NULL != pPosition)
    {
        memcpy(&pos, pPosition, sizeof(MSM_POSITION));
    }
    else
    {
        XDEBUG_ERR2_0("pPosition is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, &vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed for vfile locator=%#x", vfile_locator);
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed for vfile locator=%#x", vfile_locator);
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_STORAGE_GetVfileData failed for vfileID=%#x, dbConId=%d", vfileId, dbConId);
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus) && (MSM_UNIT_ABS_POSITION != units)) /* if not absolute position convert it */
    {
        ref_point = pos.vfile_offset_msec.relative_to;

        /* Convert to absolute position */
        sysStatus = MSM_ALGEBRA_VFile_Convert(dbConId, &vfileData,
            units, ref_point,
            MSM_UNIT_ABS_POSITION, MSM_REF_POINT_POSITION,
            &pos);

        XDEBUG_IF_ERROR_5(sysStatus, "MSM_ALGEBRA_VFile_Convert failed: vfileID=%#x, units=%d, ref_point=%d, to_unit=%d, toRefPoint=%d",
            vfileId, units, ref_point, MSM_UNIT_ABS_POSITION, MSM_REF_POINT_POSITION);
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        xint64_t_to_XI64(&pos.abs_position_msec, &absPosition);

        XDEBUG_TRACE1_3("dbConId=%d, vfileId=%#x, absPosition=%s",
                    dbConId, vfileId, MFS_UTIL_XI64ToChar(&absPosition, buf1));

        sysStatus = MFS_LOW_INTERNAL_Get_SpanEx(dbConId, &vfileData, absPosition, XFALSE, &isGc,
                                                 &startBytes, &startTime, &endBytes, &endTime, &lowReqStat);
        XDEBUG_IF_ERROR_2(sysStatus, "MFS_LOW_INTERNAL_Get_SpanEx failed for vfileID=%#x, dbConId=%d", vfileData.vfileId, dbConId);
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (NULL != pStartTime)
        {
            XI64_to_xint64_t(&startTime, pStartTime);
        }
        if (NULL != pStartBytes)
        {
            XI64_to_xint64_t(&startBytes, pStartBytes);
        }
        if (NULL != pEndTime)
        {
            XI64_to_xint64_t(&endTime, pEndTime);
        }
        if (NULL != pEndBytes)
        {
            XI64_to_xint64_t(&endBytes, pEndBytes);
        }
        if (NULL != pIsGc)
        {
            *pIsGc = ((XFALSE == isGc) ? false : true);
        }
        if (NULL != pReqStatus)
        {
            *pReqStatus = (MFS_LOW_REQUEST_STATUS)lowReqStat;
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);
    return sysStatus;
}

/**************************   New functions for Smooth Streaming Download   *****************************/


SYSTEM_STATUS MSM_MFS_CreateSmoothStreamingDownloadVFile(
                        uint32_t                    options,
                        const MSM_MFS_PRIVATE_DATA *pPrivate_data,
                        const uint8_t              *pPartition,
                        MSM_MFS_VFILE_HANDLE       *pVFile_handle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateSmoothStreamingDownloadVFile");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* SYSTEMCOMMON_DEVICE_HANDLE_INVALID means that the shrec is created
           by default on the primary disk since the current function was called
           and not MSM_MFS_CreateSmoothStreamingDownloadVFileByDisk.
         */
        status = MFSHI_CreateDownloadVFile (SYSTEMCOMMON_DEVICE_HANDLE_INVALID,
                                            options,
                                            pPrivate_data,
                                            pPartition,
                                            pVFile_handle,
                                            MFS_SHREC_TYPE_SSDL);

        XDEBUG_IF_ERROR_0(status, "MFSHI_CreateDownloadVFile failed !");
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MSM_MFS_CreateSmoothStreamingDownloadVFileByDisk (
                        SYSTEMCOMMON_DEVICE_HANDLE  diskHandle,
                        uint32_t                     options,
                        const MSM_MFS_PRIVATE_DATA  *pPrivate_data,
                        const uint8_t               *pPartition,
                        MSM_MFS_VFILE_HANDLE        *pVFile_handle)
{
    SYSTEM_STATUS          status = MSM_MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateSmoothStreamingDownloadVFileByDisk");
    XDEBUG_TRACE1_0("Start");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSHI_CreateDownloadVFile (diskHandle,
                                            options,
                                            pPrivate_data,
                                            pPartition,
                                            pVFile_handle,
                                            MFS_SHREC_TYPE_SSDL);

        XDEBUG_IF_ERROR_1(status, "MFSHI_CreateDownloadVFile failed for diskHandle=%d!", diskHandle);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MSM_MFS_VFile_RemoveContent(SYSTEMLOCATOR_Handle vfile_locator)
{
    SYSTEM_STATUS              status        = MSM_MFS_STATUS_OK;
    int                        semStatus;
    MFS_STORAGE_VFILE_DATA     vfileData;
    MFS_STORAGE_SHREC_DATA     shrecData;
    MFS_STORAGE_ENTITY_ID      vfileId;
    MFS_STORAGE_DB_CONTEXT_ID  dbConId;
    XBOOL                      inTransaction = XFALSE;
    XI64                       zeroXI64;
    MFS_STORAGE_ENTITY_STATUS  shrecStatus = MFS_STORAGE_ENTITY_STATUS_CORRUPTED;
    MFS_STORAGE_ENTITY_STATUS  vfileStatus = MFS_STORAGE_ENTITY_STATUS_CORRUPTED;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_RemoveContent");
    XDEBUG_TRACE1_1("vfile locator=%#x", vfile_locator);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);
    XDEBUG_IF_ERROR_0(status, "REQUEST_MSM_MFS_SEMAPHORE failed");

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_ValidateRunLevelState();
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_ValidateRunLevelState failed");
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* Get the vfile data so we can get the shrec */
        status = MFSUTIL_GetVfileIdAndDbConIdWithVfileLoc(vfile_locator, &vfileId, &dbConId);

        XDEBUG_IF_ERROR_0(status, "MFSUTIL_GetVfileDataAndDbConIdWithVfileLoc failed");
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);

        XDEBUG_IF_ERROR_1(status, "MFS_STORAGE_GetVfileData failed for vfile %#x", vfileId);
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* Now get the shrec data so we can check the shrec type. */
        status = MFS_STORAGE_GetShrecData(dbConId, vfileData.vfileShrecId, &shrecData);
        XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_GetShrecData failed");
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* We only support PDL bookings at the moment. */
        if (shrecData.shrecType != MFS_SHREC_TYPE_PDL)
        {
            status = MSM_MFS_STATUS_NOT_SUPPORTED;
            XDEBUG_IF_ERROR_0(status, "Shrec is not a PDL");
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        /* Store the reset Shrec status for use later as the function MFSUTIL_TruncateShrec
         * will set the Shrec status to MFS_STORAGE_ENTITY_STATUS_PARTIALLY_TRUNCATED which we don't want. */

        /* Now we need to check if the index has been imported. */
        if (shrecData.shrecStatus != MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS)
        {
            /* Set the status of the Shrec so the indexes get downloaded again. */
            shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_NOT_STARTED;
        }
        else
        {
            shrecStatus = MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS;
        }

        /* Store the vfileStatus as MFSUTIL_TruncateShrec() will call MFSUTIL_TruncateVfile()
         * which changes the status of the vFile which we don't want as it will get deleted if as call
         * to MSM_MFS_VFile_GetInfo() is made.
         */
        vfileStatus = vfileData.vfileStatus;
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(status, "MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
        /* If things go wrong we will rollback at the end of the function. */
    }

    /* Return the Shrec to the state before the AV file was downloaded. */
    if(SYSTEM_STATUS_IS_OK(status))
    {


        /* Truncate the AV file STREAM.STR to zero length. and remove the metadata if the index has not been imported. */
        status = MFSUTIL_ResetShrecDirectory(&shrecData, dbConId);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_ResetShrecDirectory failed");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Reset the shrec back to the initial state. Start and End's get set to zero. */
        XI64SetLong(&zeroXI64, 0, 0U);

        /* MFSUTIL_TruncateShrec will set the Shrec status to MFS_STORAGE_ENTITY_STATUS_PARTIALLY_TRUNCATED
         * therefore we will need to set it again. */
        status = MFSUTIL_TruncateShrec(dbConId, shrecData.shrecId, zeroXI64, zeroXI64);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_TruncateShrec failed");
    }

    /* We don't call MFSUTIL_SetShrecAcqStatus() because PDL don't use it. */

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* The original status will have been over written by the function MFSUTIL_TruncateShrec. So we need to set it again. */
        status = MFSUTIL_SetShrecStatus(dbConId, shrecData.shrecId, shrecStatus);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_SetShrecStatus failed");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* The original status will have been over written by the function MFSUTIL_TruncateVfile. So we need to set it again. */
        status = MFSUTIL_SetVfileStatus(dbConId, vfileId, vfileStatus);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_SetVfileStatus failed");
    }

    if (inTransaction == XTRUE)
    {
        SYSTEM_STATUS tempStatus;

        if(SYSTEM_STATUS_IS_OK(status))
        {
            tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, "MFS_STORAGE_EndDBTransaction failed");
        }
        else
        {
            /* we are in a failure case so ignore the tempStatus. */
            tempStatus = MFS_STORAGE_RollbackDBTransaction(dbConId, true);
            XDEBUG_IF_ERROR_0(tempStatus, "MFS_STORAGE_RollbackDBTransaction failed");
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}

SYSTEM_STATUS MSM_MFS_VFile_GetWorkingDirPath(MSM_MFS_VFILE_HANDLE  vfile_handle,
                                              uint32_t              buffer_size,
                                              uint8_t               *working_dir)
{
    SYSTEM_STATUS              status        = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_VFile_GetWorkingDirPath");
    XDEBUG_TRACE1_1("vfile handle=%#x", vfile_handle);

    if (buffer_size < MFS_MSM_MAX_PATH_BUFFER_SIZE)
    {
        status = MSM_MFS_STATUS_ERROR;
        XDEBUG_IF_ERROR_1(status, "Buffer size:%d, too small", buffer_size);
    }
    else
    {
        status = MFS_LOW_GetWorkingDir(vfile_handle,working_dir);
        XDEBUG_IF_ERROR_1(status, "MFS_LOW_GetWorkingDir failed for vfile handle=%x!", vfile_handle);
    }

    return status;
}

SYSTEM_STATUS MSM_MFS_GetWorkingDirPath(SYSTEMLOCATOR_Handle  locator,
                                        uint32_t              buffer_size,
                                        uint8_t               *working_dir)
{
    SYSTEM_STATUS               status = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_DB_CONTEXT_ID   dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
    MFS_STORAGE_ENTITY_ID       shrecId = MFS_STORAGE_ENTITY_ID_INVALID;
    SYSTEMLOCATOR_Type          locator_type = SYSTEMLOCATOR_TYPE_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_GetWorkingDirPath");
    XDEBUG_TRACE1_1("locator=%#x", locator);

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, status);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_ValidateRunLevelState();
    }

    if (SYSTEM_STATUS_IS_OK(status) && (buffer_size < MFS_MSM_MAX_PATH_BUFFER_SIZE))
    {
        status = MSM_MFS_STATUS_ERROR;
        XDEBUG_IF_ERROR_1(status, "Buffer size:%d, too small", buffer_size);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SYSTEMLOCATOR_GetType(locator, &locator_type);
        XDEBUG_IF_ERROR_1(status, "SYSTEMLOCATOR_GetType failed for locator %d", locator);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        switch (locator_type)
        {
        case SYSTEMLOCATOR_TYPE_SHREC:
            status = MFSUTIL_GetDbConIdByShrecLocator (locator, &dbConId);
            XDEBUG_IF_ERROR_1(status, "MFSUTIL_GetDbConIdByShrecLocator failed for locator %d", locator);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MFSUTIL_GetShrecIdByShrecLocator (locator, &shrecId);
                XDEBUG_IF_ERROR_1(status, "MFSUTIL_GetShrecIdByShrecLocator failed for locator %d", locator);
            }
            break;

        case SYSTEMLOCATOR_TYPE_VFILE:
            status = MFSUTIL_GetDbConIdByVfileLocator(locator, &dbConId);
            XDEBUG_IF_ERROR_1(status, "MFSUTIL_GetDbConIdByVfileLocator failed for locator %d", locator);

            if (SYSTEM_STATUS_IS_OK(status))
            {
                status = MFSUTIL_GetShrecIdByVfileLocator (locator, &shrecId);
                XDEBUG_IF_ERROR_1(status, "MFSUTIL_GetShrecIdByVfileLocator failed for locator %d", locator);
            }
            break;

        default:
            status = MSM_MFS_STATUS_ERROR;
            XDEBUG_IF_ERROR_1(status, "unsupported locator type=%d", locator_type);
            break;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_GetPfileDirByShrecId(dbConId, shrecId, working_dir);
        XDEBUG_IF_ERROR_2(status, "MFSUTIL_GetPfileDirByShrecId failed for shrecId=%#x dbConId=%#x",
            shrecId, dbConId);
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return status;
}


SYSTEM_STATUS MSM_MFS_CreateHolesInShrec (SYSTEMLOCATOR_Handle shrec_locator, const MSM_MFS_GC_HOLE_POSITION *gcHolePositions, uint32_t numHolePositions)
{
    SYSTEM_STATUS             sysStatus             = MSM_MFS_STATUS_OK;
    SYSTEM_STATUS             tempStatus            = MSM_MFS_STATUS_OK;
    int                       semStatus             = NDS_OS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA    shrecData;
    MFS_STORAGE_DB_CONTEXT_ID dbConId;
    MFS_STORAGE_ENTITY_ID     shrecId;
    MFS_GC_SEGMENT_INFO       newHole;
    uint32_t                  i;
    uint32_t                  errorReason = 0;
    XBOOL                     inTransaction         = XFALSE;

#ifdef MFS_XDEBUG
    MFS_HEX64               buf1, buf2, buf3, buf4, buf5, buf6;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MSM_MFS_CreateHolesInShrec");

    REQUEST_MSM_MFS_SEMAPHORE(semStatus, sysStatus);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_ValidateRunLevelState();
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetShrecIdByShrecLocator (shrec_locator, &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetShrecIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetDbConIdByShrecLocator (shrec_locator, &dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByShrecLocator failed for locator %d", shrec_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetShrecData failed for shrec %#x", shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Error checking section */
        if((shrecData.shrecType != MFS_SHREC_TYPE_PDL) || (shrecData.shrecStatus != MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS))
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_2( "Shrec type (%d) or status (%d) invalid ", shrecData.shrecType, shrecData.shrecStatus);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        for (i=0; i<numHolePositions; i++)
        {
            sysStatus = MSM_MFS_STATUS_OUT_OF_SHREC_BOUND;

            xint64_t_to_XI64(&gcHolePositions[i].startTime, &newHole.startTime);
            xint64_t_to_XI64(&gcHolePositions[i].endTime, &newHole.endTime);
            xint64_t_to_XI64(&gcHolePositions[i].startBytes, &newHole.startBytes);
            xint64_t_to_XI64(&gcHolePositions[i].endBytes, &newHole.endBytes);

            if (XI64GE(&newHole.startBytes, &newHole.endBytes))
            {
                errorReason = 1;
            }
            else if (XI64GE(&newHole.startTime, &newHole.endTime))
            {
                errorReason = 2;
            }
            else if (XI64Negative(&newHole.startTime))
            {
                errorReason = 5;
            }
            else if (XI64Negative(&newHole.startBytes))
            {
                errorReason = 6;
            }
            else
            {
                sysStatus = MSM_MFS_STATUS_OK;

                /* Because of the way MDI converts the time to byte we can get the case where time or bytes is greater than the shrec end.
                   So the fix was to clip the end of the hole to the shrec rather than reject it. */
                if (XI64GR(&newHole.endTime, &shrecData.shrecMdiEndTime))
                {
                    XDEBUG_TRACE1_1("Hole clipped newHole.endTime was %s", MFS_UTIL_XI64ToChar(&newHole.endTime, buf2));
                    XI64Set(&newHole.endTime,  &shrecData.shrecMdiEndTime);
                }

                if (XI64GR(&newHole.endBytes, &shrecData.shrecMdiEndBytes))
                {
                    XI64Set(&newHole.endBytes, &shrecData.shrecMdiEndBytes);
                    XDEBUG_TRACE1_1("Hole clipped newHole.endBytes was %s", MFS_UTIL_XI64ToChar(&newHole.endBytes, buf4));
                }

                XDEBUG_TRACE1_5("newHole (%d) startTime=%s endTime=%s startBytes=%s endBytes=%s",
                                    i,
                                    MFS_UTIL_XI64ToChar(&newHole.startTime, buf1),
                                    MFS_UTIL_XI64ToChar(&newHole.endTime, buf2),
                                    MFS_UTIL_XI64ToChar(&newHole.startBytes, buf3),
                                    MFS_UTIL_XI64ToChar(&newHole.endBytes, buf4));
            }

            if (sysStatus == MSM_MFS_STATUS_OUT_OF_SHREC_BOUND)
            {
                XDEBUG_ERR2_8("CreateHoles failed Hole=%d error=%d Time start=%s end=%s, Bytes start=%s end=%s. Shrec endTime=%s endBytes=%s",
                                                        i,
                                                        errorReason,
                                                        MFS_UTIL_XI64ToChar(&newHole.startTime,  buf1),
                                                        MFS_UTIL_XI64ToChar(&newHole.endTime,  buf2),
                                                        MFS_UTIL_XI64ToChar(&newHole.startBytes,  buf3),
                                                        MFS_UTIL_XI64ToChar(&newHole.endBytes, buf4),
                                                        MFS_UTIL_XI64ToChar(&shrecData.shrecMdiEndTime,   buf5),
                                                        MFS_UTIL_XI64ToChar(&shrecData.shrecMdiEndBytes,  buf6));
                break;
            }
        }
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_BeginDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(sysStatus, "MFS_STORAGE_BeginDBTransaction failed");
        inTransaction = XTRUE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetShrecGCNeeded(dbConId, shrecId, XTRUE);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_SetShrecGCNeeded XTRUE failed for shrecId=%#x, dbConId=%#x", shrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSGC_CreateHoles(dbConId, shrecId, gcHolePositions, numHolePositions);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSGC_CreateHoles failed for shrecId=%#x, dbConId=%#x", shrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetShrecGCNeeded(dbConId, shrecId, XFALSE);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSUTIL_SetShrecGCNeeded XFALSE failed for shrecId=%#x, dbConId=%#x", shrecId, dbConId);
    }

    if (XTRUE == inTransaction)
    {
        /* We are not going to role back the transaction one of the holes in the file could have been created. */

        tempStatus = MFS_STORAGE_EndDBTransaction(dbConId, true);
        XDEBUG_IF_ERROR_0(tempStatus, "MFS_STORAGE_EndDBTransaction failed");


        /* We only want to report the first failure */
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = tempStatus;
        }
    }

    RELEASE_MSM_MFS_SEMAPHORE(semStatus);

    return sysStatus;
}


