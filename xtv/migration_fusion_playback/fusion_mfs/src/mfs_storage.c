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
#include "systemconfig.h"
#include "mfs_storage.h"
#include "mfs_storage_wrapper.h"
#include "msm_mfs_internal.h"
#include "mfs_util.h"
#include "mfs_low_internal.h"

#include "porting.h"
#include "pdm_fs.h"


XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_STORAGE_FILE_ID, "MFS_STORAGE");

/******************************************************************************\
  \Definitions
\******************************************************************************/
typedef struct MFS_STORAGE_SHREC_CACHE_
{
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    MFS_STORAGE_SHREC_DATA                cachedShrecData;
    int                                    attachCount;
}MFS_STORAGE_SHREC_CACHE;

typedef struct MFS_STORAGE_VFILE_CACHE_
{
    MFS_STORAGE_DB_CONTEXT_ID           dbConId;
    MFS_STORAGE_VFILE_DATA                cachedVfileData;
    int                                    attachCount;
}MFS_STORAGE_VFILE_CACHE;


static uint32_t  f_MaxShrecCache;
static uint32_t  f_MaxVfileCache;

/******************************************************************************\
  \Constants
\******************************************************************************/
#define MFS_SCHEMA_MAJOR_VERSION 1
#define MFS_SCHEMA_MINOR_VERSION 3

#define REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus)   RequestStorageSem(&(semStatus), &(sysStatus))

#define RELEASE_STORAGE_SEMAPHORE(semStatus)     ReleaseStorageSem(&(semStatus))
#define VALUE_NOT_VALID (UINT32_MAX)
/******************************************************************************\
  \Functions prototypes
\******************************************************************************/
static SYSTEM_STATUS MFSDB_MountShrecData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                          MFS_STORAGE_ENTITY_ID entityId);


static SYSTEM_STATUS MFSDB_MountVfileData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                          MFS_STORAGE_ENTITY_ID entityId);

static SYSTEM_STATUS MFSDB_InitCachedShrecArr(void);

static SYSTEM_STATUS MFSDB_InitCachedVfileArr(void);

static void MFSDB_FreeCachedShrecArr(void);

static void MFSDB_FreeCachedVfileArr(void);

static SYSTEM_STATUS MFSDB_FindShrecInCache(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID                shrecId,
                                            MFS_STORAGE_SHREC_CACHE              **ppShrecCache);

static SYSTEM_STATUS MFSDB_FindVfileInCache(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID                vfileId,
                                            MFS_STORAGE_VFILE_CACHE             **ppVfileCache);

static SYSTEM_STATUS MFSDB_ReleaseShrecData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID                shrecId);

static SYSTEM_STATUS MFSDB_ReleaseVfileData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID                vfileId);

static SYSTEM_STATUS MFSDB_SetShrecProperties(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                              const MFS_STORAGE_ENTITY_ID          entityId,
                                              const MFS_STORAGE_PROP_DATA         *pPropArray,
                                              int                                  arrLen);

static SYSTEM_STATUS MFSDB_SetVfileProperties(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                              const MFS_STORAGE_ENTITY_ID          entityId,
                                              const MFS_STORAGE_PROP_DATA         *pPropArray,
                                              int                                  arrLen);

static SYSTEM_STATUS MFSDB_UpdateShrecDataInCache(MFS_STORAGE_SHREC_DATA             *pShrecData,
                                                  const MFS_STORAGE_PROP_DATA        *pPropArray,
                                                  int                                  arrLen);

static SYSTEM_STATUS MFSDB_UpdateVfileDataInCache(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                  MFS_STORAGE_VFILE_DATA             *pVfileData,
                                                  const MFS_STORAGE_PROP_DATA         *pPropArray,
                                                  int                                  arrLen);

static SYSTEM_STATUS MFSDB_CopyShrecData(MFS_STORAGE_SHREC_DATA *pShrecDataTarget,
                                 const MFS_STORAGE_SHREC_DATA *pShrecDataOrigin);

static SYSTEM_STATUS MFSDB_CopyVfileData(MFS_STORAGE_VFILE_DATA *pVfileDataTarget,
                                 const MFS_STORAGE_VFILE_DATA *pVfileDataOrigin);

static MFS_STORAGE_ENTITY_ID MFSDB_VFListFindVFListIdByVfileId(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                     MFS_STORAGE_ENTITY_ID vfileId, uint32_t *pIndex);


/* These two functions are needed for WP 569 (Disk spindown) in order to make sure
 * that disk is active when we access it.
 */
static void MFSDB_RequestDisk(void);
static void MFSDB_ReleaseDisk(void);

static void RequestStorageSem(int *semStatus, SYSTEM_STATUS *sysStatus);
static void ReleaseStorageSem(int *semStatus);

/******************************************************************************\
 \MODULE-LEVEL DATA
\******************************************************************************/

/* Semaphore for global variables */
static void *mfs_storage_semaphore;

static MFS_STORAGE_SHREC_CACHE    *CachedShrecArr = NULL;
static MFS_STORAGE_VFILE_CACHE    *CachedVfileArr = NULL;

static XBOOL                    isSemInitialized = XFALSE;
static XBOOL                    isDbInitialized = XFALSE;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)
static char *MSM_MFS_INTERNAL_ENTITY_TYPE_STR[] =
{
    "ENTITY_TYPE_INVALID",
    "ENTITY_TYPE_SHREC",
    "ENTITY_TYPE_VFILE",
    "ENTITY_TYPE_VFLIST"
};
#endif

static  int  storageRequestVfileDataCount = 0;
static  int  storageRequestShrecDataCount = 0;

#if 0
static  PDM_FS_NotifyHandle pdmHandle;
static  XBOOL isRegisteredWithPdm=XFALSE;
#endif


/* (currently supported RB configs VFL=2 VF=1, VFL=6 VF=256) */
#define MFS_STORAGE_DEFAULT_VFLISTS_MAX        2U /* default max lists (1 live, 1 playback) per supported client (3) */
#define MFS_STORAGE_DEFAULT_VFLIST_MAX_VFILES  1U /* default max vfiles per list */

/* init with defaults - expected to override defaults with config file */
static uint32_t f_vflists_max = MFS_STORAGE_DEFAULT_VFLISTS_MAX;
static uint32_t f_vflist_max_vfiles = MFS_STORAGE_DEFAULT_VFLIST_MAX_VFILES;
static MFS_BACKUP_POLICY_TYPE backup_policy  = MFS_BACKUP_POLICY_NONE;

/* VFList data */
static MFS_STORAGE_VFLIST_DATA *fp_vflists = NULL;
static uint32_t *fp_SortIndex = NULL;

static SYSTEM_STATUS MFSDB_VFListArr_Alloc(void);
static void MFSDB_VFListArr_Free(void);
static void MFSDB_InitVFListArr(void);
static void MFSDB_ResetVFList(MFS_STORAGE_VFLIST_DATA *pVFListData);
static uint32_t f_vflist_seq_id = 0xC0000000U; /* starting id, easier for debug - id is allowed to start from 1 */
static MFS_STORAGE_VFLIST_DATA* MFSDB_VFListAssignSlot(MFS_STORAGE_ENTITY_ID *pId, uint32_t *pIndex);
static MFS_STORAGE_VFLIST_DATA*    MFSDB_VFListGetIndex(MFS_STORAGE_ENTITY_ID id, uint32_t *pIndex);

/* functions to get the configured max values */
uint32_t MFS_STORAGE_VFListGetMax(void) { return f_vflists_max; }
uint32_t MFS_STORAGE_VFListGetMaxVfiles(void) { return f_vflist_max_vfiles; }
uint32_t* MFS_STORAGE_VFListGetSortIndex(void) { return fp_SortIndex; }
MFS_BACKUP_POLICY_TYPE MFS_STORAGE_BackupPolicy(void) { return backup_policy; }


/* imported vfile_locator and ref_locator */
static SYSTEMLOCATOR_Handle f_last_imported_ref_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
static SYSTEMLOCATOR_Handle f_last_imported_vfile_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
static MFS_STORAGE_DB_CONTEXT_ID f_last_imported_dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
static MFS_STORAGE_ENTITY_ID f_last_imported_vfileId = MFS_STORAGE_ENTITY_ID_INVALID;

static SYSTEM_STATUS MFSDB_StoreVfileRefLocator(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                MFS_STORAGE_ENTITY_ID vfileId,
                                                MFS_STORAGE_ENTITY_ID shrecId,
                                                SYSTEMLOCATOR_Handle ref_locator);

static void MFSDB_DeleteVfileRefLocator(MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID vfileId);
static void MFSDB_ClearVfileRefLocator(void);

/******************************************************************************\
  \Functions bodies
\******************************************************************************/

static void RequestStorageSem(int *semStatus, SYSTEM_STATUS *sysStatus)
{
    XDEBUG_DEFINE_FUNC_INFO("RequestStorageSem");
    *semStatus = NDS_OS_RequestSemaphore(mfs_storage_semaphore);
    if (NDS_OS_STATUS_OK != *semStatus)
    {
        XDEBUG_ERR1_1("request semaphore failed with status=%d",*semStatus);
        *sysStatus = MSM_MFS_STATUS_ERROR;
    }
    MFSDB_RequestDisk();
}

static void ReleaseStorageSem(int *semStatus)
{
    XDEBUG_DEFINE_FUNC_INFO("ReleaseStorageSem");
    if (*semStatus == NDS_OS_STATUS_OK)
    {
        *semStatus = NDS_OS_ReleaseSemaphore(mfs_storage_semaphore);
        if (*semStatus != NDS_OS_STATUS_OK)
        {
            XDEBUG_ERR1_1("release semaphore failed with status=%d",*semStatus);
        }
    }
    MFSDB_ReleaseDisk();
}

/*----------------------------------------------------------------------------*\
  mfs_storage.h functions
\*----------------------------------------------------------------------------*/

SYSTEM_STATUS MFS_STORAGE_Init(void)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    const MFS_UTIL_CONFIG_DATA *p_data_cfg=NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_Init");
    XDEBUG_TRACE1_0("start..");

    if (!isSemInitialized)
    {
        if (NDS_OS_CreateSemaphore (&mfs_storage_semaphore, 1) != NDS_OS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR1_0(" failed to create the mfs_storage semaphore !");
        } else {
            isSemInitialized = XTRUE;
        }
    }
    else
    {
        XDEBUG_WARN1_0("Called while semaphore is already initialized");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* get config overrides */
    {
        sysStatus = MFSUTIL_GetConfigData();
    }
    else
    {
        XDEBUG_ERR1_1("Failed with creating a semaphore [ status=%d ]",sysStatus);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* alloc vflists */
    {
        p_data_cfg = MFS_UTIL_GetDataCfg();

        f_vflists_max = p_data_cfg->vflist_max;
        f_vflist_max_vfiles = p_data_cfg->vflist_max_vfiles;
        f_MaxShrecCache = p_data_cfg->max_shrec_cache;
        f_MaxVfileCache = p_data_cfg->max_vfile_cache;
        backup_policy = p_data_cfg->backup_policy;

        sysStatus = MFSDB_VFListArr_Alloc();
    }
    else
    {
        XDEBUG_ERR1_1("Failed upon MFSUTIL_GetConfigData [ status=%d ]",sysStatus);
    }

    return sysStatus;
}

XBOOL MFS_STORAGE_GetIsDbInitalized(void)
{
    return isDbInitialized;
}

SYSTEM_STATUS MFS_STORAGE_InitDatabase(void)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_InitDatabase");
    XDEBUG_TRACE1_0("start..");

    if (!isDbInitialized)
    {
        mfsStatus = MFS_STORAGE_WRAPPER_Init();

        if (mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR1_1("Failed to init MFS_STORAGE_WRAPPER status=%d",mfsStatus);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFSDB_InitCachedShrecArr();
            XDEBUG_IF_ERROR_0(sysStatus, "MFSDB_InitCachedShrecArr failed");
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            sysStatus = MFSDB_InitCachedVfileArr();
            XDEBUG_IF_ERROR_0(sysStatus, "MFSDB_InitCachedVfileArr failed");
        }

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            MFSDB_InitVFListArr();

#if 0
            if (MFS_DISKMAN_GetIsZapper())
            {
                sysStatus = PDM_FS_RegisterStateListener((uint8_t *)MFS_DEFAULT_RAM_PARTITION, NULL, &pdmHandle);
            }
            else
            {
                sysStatus = PDM_FS_RegisterStateListener((uint8_t *)MFS_DEFAULT_DATA_PARTITION, NULL, &pdmHandle);
            }
            XDEBUG_IF_ERROR_0(sysStatus, "PDM_FS_RegisterStateListener failed");
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                isRegisteredWithPdm = XTRUE;
                sysStatus = MSM_MFS_STATUS_OK;
            }
#else
    XDEBUG_ERR1_1("FUSION MIGRATION: %s not supported\n",__func__);
#endif

            isDbInitialized = XTRUE;
        }
    }
    else
    {
        XDEBUG_WARN1_0("Called while DB is already initialized");
    }

    return sysStatus;
}

SYSTEM_STATUS MFS_STORAGE_ActivateDbContext(SYSTEMCOMMON_DEVICE_HANDLE              deviceHandle,
                                            MFS_STORAGE_DB_CONTEXT_ID            *pDbConId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_ActivateDbContext");

    mfsStatus = MFS_STORAGE_WRAPPER_InitDbContext(MFS_SCHEMA_MAJOR_VERSION,
                                                  MFS_SCHEMA_MINOR_VERSION,
                                                  MFS_STORAGE_VFILE_BASE,
                                                  MFS_STORAGE_SHREC_BASE,
                                                  deviceHandle,
                                                  pDbConId);

    if (mfsStatus != MFS_STATUS_OK)
    {
        XDEBUG_ERR1_1("Failed to init MFS_STORAGE_WRAPPER status=%d",mfsStatus);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_2("deviceHandle=%d, dbConId=%d",deviceHandle, *pDbConId);
    }

    return(sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_ReleaseDbContext (MFS_STORAGE_DB_CONTEXT_ID         dbConId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_ReleaseDbContext");

    mfsStatus = MFS_STORAGE_WRAPPER_ReleaseDbContext(dbConId);

    if (mfsStatus != MFS_STATUS_OK)
    {
        XDEBUG_ERR1_2("MFS_STORAGE_WRAPPER_ReleaseDbContext failed dbConId=%d, status=%d", dbConId, mfsStatus);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        XDEBUG_TRACE1_1("MFS_STORAGE_WRAPPER_ReleaseDbContext succeeded dbConId=%d",dbConId);
    }

    return(sysStatus);

}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_Term(void)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_Term");
    XDEBUG_TRACE1_0("Start..");

    if (isDbInitialized == XFALSE)
    {
        if (XTRUE == isSemInitialized)
        {
            NDS_OS_DestroySemaphore (mfs_storage_semaphore);
            isSemInitialized = XFALSE;
        }
        else
        {
            XDEBUG_WARN1_0("Called while sem is not initialized");
        }

        /* free VFList memory */
        MFSDB_VFListArr_Free();
        MFSDB_FreeCachedShrecArr();
        MFSDB_FreeCachedVfileArr();

    } else {
        XDEBUG_ERR2_0("Called while DB is not terminated");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_TermDatabase(void)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS       pdmStatus = PDM_FS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_Term");
    XDEBUG_TRACE1_0("Start..");

    if (XTRUE == isDbInitialized)
    {
        mfsStatus = MFS_STORAGE_WRAPPER_Term();
        if (mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR1_1("Failed to terminate MFS_STORAGE_WRAPPER status=%d",mfsStatus);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        isDbInitialized = XFALSE;
#if 0
        /* Unregister with PDM */
        if (isRegisteredWithPdm == XTRUE)
        {
            pdmStatus = PDM_FS_UnregisterStateListener(pdmHandle);
            XDEBUG_IF_ERROR_0(pdmStatus, "PDM_FS_UnregisterStateListener failed");
            if (pdmStatus == PDM_FS_STATUS_OK)
            {
                isRegisteredWithPdm = XFALSE;
            }
        }
        else
        {
            XDEBUG_WARN1_0("Was not registered with PDM");
        }
#else
    XDEBUG_ERR1_1("FUSION MIGRATION: %s not supported\n",__func__);
#endif

    }
    else
    {
        XDEBUG_WARN1_0("Called while DB is not initialized");
    }
    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetNewEntityId(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                         const MSM_MFS_INTERNAL_ENTITY_TYPE    entityType,
                                         MFS_STORAGE_ENTITY_ID    *pNewEntityId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetNewEntityId");


    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch(entityType)
        {
        case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
            mfsStatus = MFS_STORAGE_WRAPPER_GetNextShrecId(dbConId, pNewEntityId);
            if (mfsStatus != MFS_STATUS_OK)
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_0("MFS_STORAGE_WRAPPER_GetNextShrecId failed !");
            }
            break;
        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
            mfsStatus = MFS_STORAGE_WRAPPER_GetNextVfileId(dbConId, pNewEntityId);
            if (mfsStatus != MFS_STATUS_OK)
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_0("MFS_STORAGE_WRAPPER_GetNextShrecId failed !");
            }
            break;

        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFLIST:
            {
                if (NULL == MFSDB_VFListAssignSlot(pNewEntityId, NULL))
                {
                    XDEBUG_ERR2_0("MFSDB_VFListAssignSlot failed");
                    sysStatus = MSM_MFS_STATUS_ERROR;
                }

                break;
            }

        default:
            XDEBUG_ERR2_1("Invalid entity type: entityType=%d", entityType);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_TRACE1_2("new entity for %s,= %#x", MSM_MFS_INTERNAL_ENTITY_TYPE_STR[entityType], *pNewEntityId);
        }

    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}



/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_CreateShrecEntity(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                            const MFS_STORAGE_SHREC_DATA       *pShrecData)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_CreateShrecEntity");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_CreateShrecEntity(dbConId, pShrecData);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_CreateShrecEntity failed !");
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_CreateVfileEntity(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                            const MFS_STORAGE_VFILE_DATA        *pVfileData)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_CreateVfileEntity");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_CreateVfileEntity(dbConId, pVfileData);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_CreateVfileEntity failed !");
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_DeleteShrec(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                      const MFS_STORAGE_ENTITY_ID            shrecId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DeleteShrec");
    XDEBUG_TRACE1_1("Start shrecId=%#x", shrecId);

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_DeleteShrec(dbConId, shrecId);
        if (mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_DeleteShrec failed for shrecId=%#x", shrecId);
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);

}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_DeleteVfile(MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                      const MFS_STORAGE_ENTITY_ID            vfileId,
                                      const MFS_STORAGE_ENTITY_ID            vfileShrecId,
                                      XBOOL                                *bDeleteShrec)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DeleteEntity");
    XDEBUG_TRACE1_3("Start dbConId=%d, vfileId=%#x, shrecId=%#x", dbConId, vfileId, vfileShrecId);

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_DeleteVfile(dbConId, vfileId, vfileShrecId, bDeleteShrec);
        if (mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_DeleteVfile failed for vfileID=%#x, shrecId=%#x", vfileId, vfileShrecId);
            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {   /* if the vfile deleted was the last imported one and stored in mem - clear it. */
        MFSDB_DeleteVfileRefLocator(dbConId, vfileId);
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_SetProperties(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                        const MFS_STORAGE_ENTITY_ID            entityId,
                                        MSM_MFS_INTERNAL_ENTITY_TYPE        entityType,
                                        const MFS_STORAGE_PROP_DATA            *pPropArray,
                                        int                                    arrLen)
{

    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_SetProperties");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        switch (entityType)
        {
        case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
            XDEBUG_TRACE1_1("set Shrec=%#x properties", entityId);
            sysStatus = MFSDB_SetShrecProperties(dbConId, entityId, pPropArray, arrLen);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_SetShrecProperties failed for entityId=%#x !", entityId);
            break;
        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
            XDEBUG_TRACE1_1("set vfile=%#x properties", entityId);
            sysStatus = MFSDB_SetVfileProperties(dbConId, entityId, pPropArray, arrLen);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_SetVfileProperties failed for entityId=%#x !", entityId);
            break;

        default:
            XDEBUG_ERR2_1("wrong entityType=%d", entityType);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetShrecData(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                       const MFS_STORAGE_ENTITY_ID            shrecId,
                                       MFS_STORAGE_SHREC_DATA                *pShrecData)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_SHREC_CACHE            *pShrecCache;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetShrecData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    storageRequestShrecDataCount++;
    XDEBUG_TRACE1_2("storageRequestShrecDataCount = %d, total = %d",
        storageRequestShrecDataCount,
        storageRequestShrecDataCount+storageRequestVfileDataCount);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSDB_FindShrecInCache(dbConId, shrecId, &pShrecCache);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))/*the shrec is cached*/
    {
        XDEBUG_TRACE1_1("shrec %d is cached - get data from cache", shrecId);

        sysStatus = MFSDB_CopyShrecData(pShrecData,&(pShrecCache->cachedShrecData));
        XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_CopyShrecData failed for shrecId=%#x !", shrecId);
    }
    else /*Shrec isn't cached */
    {
        XDEBUG_TRACE1_1("shrec %d isn't cached, get data from DB ", shrecId);

        sysStatus = MSM_MFS_STATUS_OK;

        mfsStatus = MFS_STORAGE_WRAPPER_GetShrecData(dbConId, shrecId,pShrecData);
        if(mfsStatus != MFS_STATUS_OK)
        {
            if (mfsStatus == MFS_STATUS_ENTITY_NOT_FOUND)
            {
                XDEBUG_ERR2_1("MFS_STORAGE_WRAPPER_GetShrecData failed for shrecId=%#x (not found)", shrecId);
                sysStatus = MSM_MFS_STATUS_OBJECT_NOT_FOUND;
            } else
            {
                XDEBUG_ERR2_1("MFS_STORAGE_WRAPPER_GetShrecData failed for shrecId=%#x !", shrecId);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);
    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetVfileData(MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                       const MFS_STORAGE_ENTITY_ID    vfileId,
                                       MFS_STORAGE_VFILE_DATA        *pVfileData)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFILE_CACHE            *pVfileCache;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetVfileData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    storageRequestVfileDataCount++;
    XDEBUG_TRACE3_2("storageRequestVfileDataCount = %d, total = %d",
        storageRequestVfileDataCount,
        storageRequestShrecDataCount+storageRequestVfileDataCount);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSDB_FindVfileInCache(dbConId, vfileId, &pVfileCache);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))/*the shrec is cached*/
    {
        XDEBUG_TRACE3_1("vfile %d is cached - get data from cache", vfileId);

        sysStatus = MFSDB_CopyVfileData(pVfileData, &pVfileCache->cachedVfileData);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_CopyVfileData failed for vfileID=%#x !", vfileId);
    }
    else /*Vfile isn't cached */
    {
        XDEBUG_TRACE1_1("vfile %d isn't cached, get data from DB ", vfileId);

        sysStatus = MSM_MFS_STATUS_OK;

        mfsStatus = MFS_STORAGE_WRAPPER_GetVFileData(dbConId, vfileId,pVfileData);
        if(mfsStatus != MFS_STATUS_OK)
        {
            if (mfsStatus == MFS_STATUS_ENTITY_NOT_FOUND)
            {
                XDEBUG_ERR2_1("MFS_STORAGE_WRAPPER_GetVFileData failed for vfileID=%#x (not found)", vfileId);
                sysStatus = MSM_MFS_STATUS_OBJECT_NOT_FOUND;
            } else
            {
                XDEBUG_ERR2_1("MFS_STORAGE_WRAPPER_GetVFileData failed for vfileID=%#x !", vfileId);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
       }

    RELEASE_STORAGE_SEMAPHORE(semStatus);
    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_StartUsingEntity(MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                           MFS_STORAGE_ENTITY_ID            entityId,
                                           MSM_MFS_INTERNAL_ENTITY_TYPE     entityType)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_StartUsingEntity");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Start entityType=%s, entityId=%#x", MSM_MFS_INTERNAL_ENTITY_TYPE_STR[entityType], entityId);

        switch(entityType)
        {
        case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
            sysStatus = MFSDB_MountShrecData(dbConId, entityId);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_MountShrecData failed for shrecId=%#x !", entityId);
            break;
        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
            sysStatus = MFSDB_MountVfileData(dbConId, entityId);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_MountVfileData failed for vfileID=%#x !", entityId);
            break;

        default:
            XDEBUG_ERR2_1("Invalid Type: entityType=%d", entityType);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_EndUsingEntity(MFS_STORAGE_DB_CONTEXT_ID      dbConId,
                                         MFS_STORAGE_ENTITY_ID            entityId,
                                         MSM_MFS_INTERNAL_ENTITY_TYPE   entityType)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_EndUsingEntity");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Start entityId=%s, entityId=%#x", MSM_MFS_INTERNAL_ENTITY_TYPE_STR[entityType], entityId);

        switch(entityType)
        {
        case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
            sysStatus = MFSDB_ReleaseShrecData(dbConId, entityId);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_ReleaseShrecData failed for shrecId=%#x !", entityId);
            break;
        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
            sysStatus = MFSDB_ReleaseVfileData(dbConId, entityId);
            XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_ReleaseVfileData failed for vfileID=%#x !", entityId);
            break;

        default:
            XDEBUG_ERR2_1("Invalid Type: entityType=%d", entityType);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);
    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetEntityTypeById(MFS_STORAGE_ENTITY_ID entityId,
                                            MSM_MFS_INTERNAL_ENTITY_TYPE *pEntityType)
{
    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetEntityTypeById");

    if (entityId < MFS_STORAGE_VFILE_BASE)
    {
        *pEntityType = MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC;
    }
    else
    {
        *pEntityType = MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE;
    }

    XDEBUG_TRACE1_2("entityId=%#x, EntityType=%s",entityId, MSM_MFS_INTERNAL_ENTITY_TYPE_STR[*pEntityType]);

    return MSM_MFS_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_PrintShrecDataHeader(void)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_PrintShrecDataHeader");

    XDEBUG_TRACE1_0(" ID        EndTime            EndBytes           Name");
    XDEBUG_TRACE1_0(" --------  -----------------  -----------------  ----");

    return(sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_PrintVfileDataHeader(void)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_PrintVfileDataHeader");

    XDEBUG_TRACE1_0(" ID       StartTime         EndTime           StartBytes        EndBytes             OriginTime      Name");
    XDEBUG_TRACE1_0(" -------- ----------------- ----------------- ----------------- ----------------- -----------------  ----");

    return(sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_PrintShrecData(const MFS_STORAGE_SHREC_DATA *pShrecData)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
#ifdef MFS_XDEBUG
    MFS_HEX64 buf1,buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_PrintShrecData");

    if (pShrecData == NULL)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("got NULL parameter");
    }
    else
    {
        XDEBUG_TRACE1_5("S:%08X %s %s %s %d",
            pShrecData->shrecId,
            MFS_UTIL_XI64ToCharWithLeadingZeros(&(pShrecData->shrecMdiEndTime), buf1),
            MFS_UTIL_XI64ToCharWithLeadingZeros(&(pShrecData->shrecMdiEndBytes), buf2),
            pShrecData->pfilePath,
            pShrecData->shrecStatus);
    }

    return(sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_PrintVfileData(const MFS_STORAGE_VFILE_DATA *pVFileData)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
#ifdef MFS_XDEBUG
    MFS_HEX64 buf1, buf2, buf3, buf4;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_WRAPPER_PrintVfileData");

    if (pVFileData == NULL)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("got NULL parameter");
    }
    else
    {
        XDEBUG_TRACE1_7("V:%08X %s %s %s %s %s %d",
            pVFileData->vfileId,
            MFS_UTIL_XI64ToCharWithLeadingZeros(&(pVFileData->vfileMdiStartTime), buf1),
            MFS_UTIL_XI64ToCharWithLeadingZeros(&(pVFileData->vfileMdiEndTime), buf2),
            MFS_UTIL_XI64ToCharWithLeadingZeros(&(pVFileData->vfileMdiStartBytes), buf3),
            MFS_UTIL_XI64ToCharWithLeadingZeros(&(pVFileData->vfileMdiEndBytes), buf4),
            ((pVFileData->isTemp == XFALSE)?"   NOT TEMP":"   TEMP"),
            pVFileData->vfileStatus);
    }

    return(sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetOverlappingVfilesInfo(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                   const MFS_STORAGE_ENTITY_ID            vfileId,
                                                   int                                   *numOverlappingVfiles,
 MFS_STORAGE_VFILE_BYTES_INFO    *pVFileBytesInfo)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetOverlappingVfilesInfo");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetOverlappingVfilesInfo(dbConId,
                                                                 vfileId,
                                                                 numOverlappingVfiles,
                                                                 pVFileBytesInfo);
        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_GetOverlappingVfilesInfo failed for vfileID=%#x", vfileId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetNumForRequestById(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                               MFS_STORAGE_ENTITY_ID        entityId,
                                               MFS_STORAGE_REQUEST_TYPE     reqType,
                                               int                         *pNumEntities)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetNumForRequestById");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetNumForRequestById(dbConId, entityId, reqType, pNumEntities);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_GetNumForRequestById failed for reqType=%d, entityID=%#x", reqType, entityId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetNumForRequest(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                           MFS_STORAGE_REQUEST_TYPE                reqType,
                                           int                                   *pNumEntities)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetNumForRequest");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_GetNumForRequest(dbConId, reqType, pNumEntities);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_1(" MFS_STORAGE_GetNumForRequest failed for reqType=%d", reqType);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetShrecsToBeDeleted(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                               int                                   *numShrecsToBeDeleted,
                                               MFS_STORAGE_SHREC_TO_DELETE_INFO       *pShrecsToBeDeleted)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetShrecsToBeDeleted");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_GetShrecsToBeDeleted(dbConId,
                                                            numShrecsToBeDeleted,
                                                            pShrecsToBeDeleted);
        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_GetShrecsToBeDeleted failed !");

            sysStatus = MSM_MFS_STATUS_ERROR;
        }

    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_IsShrecToBeDeleted (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                              const MFS_STORAGE_ENTITY_ID        shrecId,
                                              XBOOL                               *bDeleteShrec)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_IsShrecToBeDeleted");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_IsShrecToBeDeleted(dbConId,
                                                           shrecId,
                                                           bDeleteShrec);
        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_IsShrecToBeDeleted failed for shrecId=%#x dbConId=%d !",
                shrecId,
                dbConId);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_StoreGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                              const MFS_STORAGE_GC_HISTORY_DATA    *pGCHistoryData)
{

    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_StoreGCHistoryData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_StoreGCHistoryData (dbConId, pGCHistoryData);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_StoreGCHistoryData failed for shrecId=%#x !",
                pGCHistoryData->shrecId);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetGCHistoryData (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                            MFS_STORAGE_GC_HISTORY_DATA            *pGCHistoryData,
                                            XBOOL                                *pIsDataFound)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetGCHistoryData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    *pIsDataFound = XFALSE;

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetGCHistoryData (dbConId, pGCHistoryData);

        if((mfsStatus != MFS_STATUS_OK) && (mfsStatus != MFS_STATUS_ENTITY_NOT_FOUND))
        {
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_GetGCHistoryData failed");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        if (mfsStatus == MFS_STATUS_OK)
        {
            *pIsDataFound = XTRUE;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_RemoveGCHistoryData(MFS_STORAGE_DB_CONTEXT_ID              dbConId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_RemoveGCHistoryData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_RemoveGCHistoryData(dbConId);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_0("MFS_STORAGE_WRAPPER_RemoveGCHistoryData failed");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetTempVfiles(MFS_STORAGE_DB_CONTEXT_ID              dbConId,
                                        int                         numTempVfiles,
                                        MFS_STORAGE_VFILE_DATA     *pVfileDataArr)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetTempVfiles");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_GetTempVfiles (dbConId, numTempVfiles, pVfileDataArr);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_GetTempVfiles failed !");
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

#ifdef CUNIT_METADATA_MOCKS
/*  The function can be used to dump db.   Commented for gcov */
/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_DumpDb(MFS_STORAGE_DB_CONTEXT_ID            dbConId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DumpDb");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_DumpDb(dbConId);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_DumpDb failed !");

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}
#endif /* #ifdef CUNIT_METADATA_MOCKS */

/*----------------------------------------------------------------------------*\
mfs_storage.c local functions
\*----------------------------------------------------------------------------*/


/*===========================================================================*/
static SYSTEM_STATUS MFSDB_MountShrecData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                          MFS_STORAGE_ENTITY_ID entityId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    MFS_STORAGE_SHREC_CACHE         *pShrecCache;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_MountShrecData");

    sysStatus = MFSDB_FindShrecInCache(dbConId, entityId, &pShrecCache);

    if (!SYSTEM_STATUS_IS_OK(sysStatus)) /*shrec not cached yet*/
    {
        sysStatus = MFSDB_FindShrecInCache(dbConId, MFS_STORAGE_ENTITY_ID_INVALID, &pShrecCache);

        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_0("shrec Cache is full");
        }
        else
        {
            mfsStatus = MFS_STORAGE_WRAPPER_GetShrecData(dbConId, entityId, &(pShrecCache->cachedShrecData));
            if(mfsStatus != MFS_STATUS_OK)
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_GetShrecData failed for shrecId=%#x", entityId);
            }
            pShrecCache->attachCount++;
            XDEBUG_TRACE1_2("Allocate new place in cache for shrec=%#x attachCount=%d",entityId,pShrecCache->attachCount);

        }
    } else /* Shrec is already cached */
    {
        pShrecCache->attachCount++;
        XDEBUG_TRACE1_2("shrecId=%#x already cached. attachCount=%d",entityId ,pShrecCache->attachCount);
    }

    return (sysStatus);

}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_MountVfileData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                          MFS_STORAGE_ENTITY_ID entityId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    MFS_STORAGE_VFILE_CACHE          *pVfileCache;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_MountVfileData");

    sysStatus = MFSDB_FindVfileInCache(dbConId, entityId, &pVfileCache);

    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSDB_FindVfileInCache(dbConId, MFS_STORAGE_ENTITY_ID_INVALID, &pVfileCache);

        if (!SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_ERR2_0("vfile Cache is full");
        }
        else
        {
            mfsStatus = MFS_STORAGE_WRAPPER_GetVFileData(dbConId, entityId, &pVfileCache->cachedVfileData);
            if (MFS_STATUS_OK == mfsStatus)
            {
                XDEBUG_TRACE1_2("Mount VfileData shrec=%#x vfile=%#x",pVfileCache->cachedVfileData.vfileShrecId, pVfileCache->cachedVfileData.vfileId);
                pVfileCache->attachCount++;
            }
            else
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_TRACE1_1("MFS_STORAGE_WRAPPER_GetVFileData failed for vfileID=%#x",entityId);
            }
        }
    } else /* Vfile is already cached */
    {
        pVfileCache->attachCount++;
        XDEBUG_TRACE1_2("vfileId=%#x already cached. attachCount=%d",entityId ,pVfileCache->attachCount);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSDB_MountShrecData(dbConId, pVfileCache->cachedVfileData.vfileShrecId); /*We need the shrec of the vfile in cache too - e.g. for path.*/
        XDEBUG_IF_ERROR_1(sysStatus, "MFSDB_MountShrecData failed for shrecId=%#x !", pVfileCache->cachedVfileData.vfileShrecId);
    }

    return (sysStatus);
}
/*===========================================================================*/

static SYSTEM_STATUS MFSDB_InitCachedShrecArr(void)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    uint32_t i;
    uint32_t sizeInBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_InitCachedShrecArr");

    XDEBUG_TRACE1_1(" f_MaxShrecCache=%d", f_MaxShrecCache);
    if (f_MaxShrecCache == 0U)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_IF_ERROR_0(sysStatus, "f_MaxShrecCache value is 0U! can't allocate memory!");
    }
    /* allocating shrec cache array */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sizeInBytes = (uint32_t) sizeof(MFS_STORAGE_SHREC_CACHE) * f_MaxShrecCache;

        sysStatus = MFSMemAlloc( (XULONG)sizeInBytes, (void**)&CachedShrecArr);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (CachedShrecArr != NULL))
    {
        for(i=0U; i< f_MaxShrecCache; i++ )
        {
            CachedShrecArr[i].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
            CachedShrecArr[i].cachedShrecData.shrecId = MFS_STORAGE_ENTITY_ID_INVALID;
            CachedShrecArr[i].attachCount = 0;
        }
    }

    return sysStatus;
}
/*===========================================================================*/

static void MFSDB_FreeCachedShrecArr(void)
{
    uint32_t i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_FreeCachedShrecArr");

    XDEBUG_TRACE1_1(" CachedShrecArr=%p", CachedShrecArr);

    if (CachedShrecArr != NULL)
    {
        for(i=0U; i< f_MaxShrecCache; i++ )
        {
            CachedShrecArr[i].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
            CachedShrecArr[i].cachedShrecData.shrecId = MFS_STORAGE_ENTITY_ID_INVALID;
            CachedShrecArr[i].attachCount = 0;
        }
    }

    if (CachedShrecArr != NULL)
    {
        MFSMemFree((void**)(&CachedShrecArr)); /* free any allocated storage */
        CachedShrecArr = NULL;
    }

}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_InitCachedVfileArr(void)
{
    SYSTEM_STATUS         sysStatus = MSM_MFS_STATUS_OK;
    uint32_t              i;
    uint32_t              sizeInBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_InitCachedVfileArr");
    XDEBUG_TRACE1_1(" f_MaxVfileCache=%d", f_MaxVfileCache);

    XDEBUG_TRACE1_1("Number of allocated playbacks is %u", f_MaxVfileCache);

    /* Allocate the cache and initialize it */
    sizeInBytes = f_MaxVfileCache * (uint32_t)sizeof(MFS_STORAGE_VFILE_CACHE);

    sysStatus = MFSMemAlloc( (XULONG)sizeInBytes, (void**)(&CachedVfileArr));

    XDEBUG_IF_ERROR_0(sysStatus, "Failed to allocate space for playback cache");

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (CachedVfileArr != NULL))
    {
        for(i=0U; i< f_MaxVfileCache; i++ )
        {
            CachedVfileArr[i].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
            CachedVfileArr[i].cachedVfileData.vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
            CachedVfileArr[i].attachCount = 0;
        }
    }

    return sysStatus;
}


/*===========================================================================*/

static void MFSDB_FreeCachedVfileArr(void)
{
    uint32_t i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_FreeCachedVfileArr");

    XDEBUG_TRACE1_1("CachedVfileArr=%p", CachedShrecArr);

    if ( CachedVfileArr != NULL )
    {
        for(i=0U; i< f_MaxVfileCache; i++ )
        {
            CachedVfileArr[i].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
            CachedVfileArr[i].cachedVfileData.vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
            CachedVfileArr[i].attachCount = 0;
        }
    }
    if (CachedVfileArr != NULL)
    {
        MFSMemFree((void**)(&CachedVfileArr)); /* free any allocated storage */
        CachedVfileArr = NULL;
    }

}
/*===========================================================================*/
static SYSTEM_STATUS MFSDB_FindShrecInCache(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID shrecId,
                                            MFS_STORAGE_SHREC_CACHE  **ppShrecCache)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    uint32_t                        i=0U;
    XBOOL                           isFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_FindShrecInCache");

    /* The function is called with a valid shrecId in the case
       that the shrec is already cached and with an invalid shrecId
       if the shrec isn't cached in order to get a cache space.
     */

    if (shrecId == MFS_STORAGE_ENTITY_ID_INVALID)
    {
        do
        {
            if (CachedShrecArr[i].cachedShrecData.shrecId == shrecId)
            {
                isFound = XTRUE;
                CachedShrecArr[i].dbConId = dbConId;
                *ppShrecCache = &(CachedShrecArr[i]);
            }
            i++;

        } while((i<f_MaxShrecCache) && (XFALSE == isFound));

    }

    else
    {
        do
        {
            if (  (CachedShrecArr[i].cachedShrecData.shrecId == shrecId)
                && (CachedShrecArr[i].dbConId == dbConId))
            {
                isFound = XTRUE;
                *ppShrecCache = &(CachedShrecArr[i]);
            }
            i++;

        } while((i<f_MaxShrecCache) && (XFALSE == isFound));
    }

    if (XFALSE == isFound)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_TRACE1_2("Shrec (id=%#x) of dbConId=%d not in Cache",
            shrecId,
            dbConId);
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_FindVfileInCache(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID                vfileId,
                                            MFS_STORAGE_VFILE_CACHE              **ppVfileCache)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    uint32_t                        i=0U;
    XBOOL                           isFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_FindVfileInCache");

    /* The function is called with a valid vfileId in the case
       that the vfile is already cached and with an invalid vfileId
       if the vfile isn't cached in order to get a cache space.
     */

    if (vfileId == MFS_STORAGE_ENTITY_ID_INVALID)
    {
        do
        {
            if (CachedVfileArr[i].cachedVfileData.vfileId == vfileId)
            {
                isFound = XTRUE;
                CachedVfileArr[i].dbConId = dbConId;
                *ppVfileCache = &(CachedVfileArr[i]);
            }
            i++;

        } while((i<f_MaxVfileCache) && (XFALSE == isFound));

    }

    else
    {
        do
        {
            if (   (CachedVfileArr[i].cachedVfileData.vfileId == vfileId)
                && (CachedVfileArr[i].dbConId == dbConId))
            {
                isFound = XTRUE;
                *ppVfileCache = &(CachedVfileArr[i]);
            }
            i++;

        } while((i<f_MaxVfileCache) && (XFALSE == isFound));
    }

    if (XFALSE == isFound)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_TRACE1_2("Vfile (id=%#x) of dbConId=%d not in Cache",
            vfileId,
            dbConId);
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_ReleaseShrecData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID shrecId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_CACHE            *pShrecCache;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_ReleaseShrecData");

    sysStatus = MFSDB_FindShrecInCache(dbConId, shrecId, &pShrecCache);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pShrecCache->attachCount--;

        if (0 == pShrecCache->attachCount)
        {
            XDEBUG_TRACE1_1("Attach count=0 Release shrecId %#x from Cache",
                shrecId);
            pShrecCache->cachedShrecData.shrecId = MFS_STORAGE_ENTITY_ID_INVALID;
            pShrecCache->dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
        }
        else
        {
            XDEBUG_TRACE1_2("Attach count=%d, don't release shrecId %#x", pShrecCache->attachCount, shrecId);
        }

    }
    else
    {
        XDEBUG_WARN1_1("ShrecId %#x not in cache, do nothing",
            shrecId);

        sysStatus = MSM_MFS_STATUS_OK;
    }
    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_ReleaseVfileData(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            MFS_STORAGE_ENTITY_ID vfileId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_CACHE            *pVfileCache;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_ReleaseVfileData");

    sysStatus = MFSDB_FindVfileInCache(dbConId, vfileId, &pVfileCache);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVfileCache->attachCount--;

        if (0 == pVfileCache->attachCount)
        {
            XDEBUG_TRACE1_1("Attach count=0 Release vfileId %#x from Cache", vfileId);
            pVfileCache->cachedVfileData.vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
            pVfileCache->dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
        }
        else
        {
            XDEBUG_TRACE1_2("Attach count=%d, don't release vfileId %#x", pVfileCache->attachCount, vfileId);
        }

        sysStatus = MFSDB_ReleaseShrecData(dbConId, pVfileCache->cachedVfileData.vfileShrecId); /*Release the shrec of the vfile*/
        XDEBUG_IF_ERROR_2(sysStatus, " MFSDB_ReleaseShrecData failed for shrecId=%#x of vfileID=%#x !", pVfileCache->cachedVfileData.vfileShrecId, vfileId);
    }
    else
    {
        XDEBUG_WARN1_1("VfileId %#x not in cache, do nothing", vfileId);
        sysStatus = MSM_MFS_STATUS_OK;
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_SetShrecProperties(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                              const MFS_STORAGE_ENTITY_ID          entityId,
                                              const MFS_STORAGE_PROP_DATA        *pPropArray,
                                              int                                  arrLen)
{
    MFS_STATUS                        mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_CACHE            *pShrecCache;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_SetShrecProperties");

    sysStatus = MFSDB_FindShrecInCache(dbConId, entityId, &pShrecCache);

    if (SYSTEM_STATUS_IS_OK(sysStatus))/*the shrec is cached*/
    {
        XDEBUG_TRACE1_1("shrecId %#x is cached - update in cache", entityId);

        sysStatus = MFSDB_UpdateShrecDataInCache(&(pShrecCache->cachedShrecData), pPropArray, arrLen);
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_TRACE1_1("Call to Set Shrec Data for shrecId=%#x", entityId);

            mfsStatus = MFS_STORAGE_WRAPPER_SetShrecData(dbConId, &(pShrecCache->cachedShrecData));
            if(mfsStatus != MFS_STATUS_OK)
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_SetShrecData failed for shrecId=%#x", entityId);
            }
        }
        else
        {
            XDEBUG_ERR2_1("failed to update data in cache for shrecId=%#x, data might be inconsistent",
                entityId);
        }

    }
    else /*Shrec isn't cached */
    {
        sysStatus = MSM_MFS_STATUS_OK;

        mfsStatus = MFS_STORAGE_WRAPPER_SetShrecProperties(dbConId, entityId, pPropArray, arrLen);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_SetShrecProperties failed for shrecId=%#x", entityId);
        }

    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_SetVfileProperties(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                              const MFS_STORAGE_ENTITY_ID          entityId,
                                              const MFS_STORAGE_PROP_DATA         *pPropArray,
                                              int                                  arrLen)
{
    MFS_STATUS                        mfsStatus = MFS_STATUS_OK;
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_CACHE            *pVfileCache;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_SetVfileProperties");

    sysStatus = MFSDB_FindVfileInCache(dbConId, entityId, &pVfileCache);

    if (SYSTEM_STATUS_IS_OK(sysStatus))/*the vfile is cached*/
    {
        XDEBUG_TRACE1_1("vfileId %#x is cached - update in cache", entityId);

        sysStatus = MFSDB_UpdateVfileDataInCache(dbConId, &pVfileCache->cachedVfileData, pPropArray, arrLen);
        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_TRACE1_1("call Set Vfile Data status=%d", sysStatus);

            mfsStatus = MFS_STORAGE_WRAPPER_SetVFileData(dbConId, &pVfileCache->cachedVfileData);
            if(mfsStatus != MFS_STATUS_OK)
            {
                XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_SetVFileData failed for vfileID=%#x",
                    entityId);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
        else
        {
            XDEBUG_ERR2_1("failed to update data in cache (vfileID=%#x), data might be inconsistent", entityId);
        }

    }
    else /*Vfile isn't cached */
    {
        sysStatus = MSM_MFS_STATUS_OK;

        mfsStatus = MFS_STORAGE_WRAPPER_SetVfileProperties(dbConId, entityId, pPropArray, arrLen);
        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_SetVfileProperties failed for vfileID=%#x",
                entityId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_UpdateShrecDataInCache(MFS_STORAGE_SHREC_DATA             *pShrecData,
                                                  const MFS_STORAGE_PROP_DATA         *pPropArray,
                                                  int                                  arrLen)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int            i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_UpdateShrecDataInCache");

    for (i=0; (i < arrLen) && SYSTEM_STATUS_IS_OK(sysStatus) ; i++)
    {
        switch(pPropArray[i].propId)
        {
        case MFS_STORAGE_PROP_SHREC_ID:
            XDEBUG_ERR2_0("Can't update field MFS_STORAGE_PROP_SHREC_ID");
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;

        case MFS_STORAGE_PROP_SHREC_MDI_END_TIME:
            XI64Set(&(pShrecData->shrecMdiEndTime), &(pPropArray[i].propValue.xi64Val));
            XDEBUG_TRACE1_1("Update SHREC_MDI_END_TIME in cache for shrecId=%#x",
                pShrecData->shrecId);
            break;

        case MFS_STORAGE_PROP_SHREC_MDI_END_BYTES:
            XI64Set(&(pShrecData->shrecMdiEndBytes), &(pPropArray[i].propValue.xi64Val));
            XDEBUG_TRACE1_1("Update SHREC_MDI_END_BYTES in cache for shrecId=%#x",
                pShrecData->shrecId);
            break;

        case MFS_STORAGE_PROP_SHREC_PFILE_PATH:
            XDEBUG_ERR2_0("Can't update field MFS_STORAGE_PROP_SHREC_PFILE_PATH");
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;

        case MFS_STORAGE_PROP_SHREC_STATUS:
            pShrecData->shrecStatus = (MFS_STORAGE_ENTITY_STATUS)pPropArray[i].propValue.xulongVal;
            XDEBUG_TRACE1_1("Update SHREC_STATUS in cache for shrecId=%#x",
                pShrecData->shrecId);
            break;

        case MFS_STORAGE_PROP_SHREC_TYPE:
            pShrecData->shrecType = (MFS_SHREC_TYPE)pPropArray[i].propValue.xulongVal;
            XDEBUG_TRACE1_2("Update SHREC_TYPE in cache for shrecId=%#x to value %u",
                pShrecData->shrecId, pShrecData->shrecType);
            break;

        case MFS_STORAGE_PROP_SHREC_IS_GC_NEEDED:
            pShrecData->isGCNeeded = (XBOOL)pPropArray[i].propValue.xulongVal;
            XDEBUG_TRACE1_2("Update SHREC_IS_GC_NEEDED in cache for shrecId=%#x to value %u",
                pShrecData->shrecId, pShrecData->isGCNeeded);
            break;

        case MFS_STORAGE_PROP_SHREC_ACQ_STATUS:
            pShrecData->acqStatus = (MSM_MFS_ACQ_STATUS)pPropArray[i].propValue.xulongVal;
            XDEBUG_TRACE1_1("Update ACQ_STATUS in cache for shrecId=%#x",
                pShrecData->shrecId);
            break;

        default:
            XDEBUG_ERR2_1("Unknown property=%d", pPropArray[i].propId);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_UpdateVfileDataInCache(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                  MFS_STORAGE_VFILE_DATA             *pVfileData,
                                                  const MFS_STORAGE_PROP_DATA         *pPropArray,
                                                  int                                  arrLen)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    int            i;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_UpdateVfileDataInCache");

    for (i=0; (i < arrLen) && SYSTEM_STATUS_IS_OK(sysStatus) ; i++)
    {
        switch(pPropArray[i].propId)
        {
        case MFS_STORAGE_PROP_VFILE_ID:
            XDEBUG_ERR2_0("Can't update field MFS_STORAGE_PROP_VFILE_ID");
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;

        case MFS_STORAGE_PROP_VFILE_SHREC_ID:
            XDEBUG_ERR2_0("Can't update field MFS_STORAGE_PROP_VFILE_SHREC_ID");
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;

        case MFS_STORAGE_PROP_VFILE_MDI_START_TIME:
            XI64Set(&(pVfileData->vfileMdiStartTime), &(pPropArray[i].propValue.xi64Val));
            XDEBUG_TRACE1_1("Update VFILE_MDI_START_TIME in cache for vfileID=%#x", pVfileData->vfileId);
            break;

        case MFS_STORAGE_PROP_VFILE_MDI_END_TIME:
            XI64Set(&(pVfileData->vfileMdiEndTime), &(pPropArray[i].propValue.xi64Val));
            XDEBUG_TRACE1_1("Update VFILE_MDI_END_TIME in cache for vfileID=%#x", pVfileData->vfileId);
            break;

        case MFS_STORAGE_PROP_VFILE_MDI_START_BYTES:
            XI64Set(&(pVfileData->vfileMdiStartBytes), &(pPropArray[i].propValue.xi64Val));
            XDEBUG_TRACE1_1("Update VFILE_MDI_START_BYTES in cache for vfileID=%#x", pVfileData->vfileId);
            break;

        case MFS_STORAGE_PROP_VFILE_MDI_END_BYTES:
            XI64Set(&(pVfileData->vfileMdiEndBytes), &(pPropArray[i].propValue.xi64Val));
            XDEBUG_TRACE1_1("Update VFILE_MDI_END_BYTES in cache for vfileID=%#x", pVfileData->vfileId);
            break;

        case MFS_STORAGE_PROP_VFILE_IS_TEMP:
            XDEBUG_ERR2_0("Can't update field MFS_STORAGE_PROP_VFILE_IS_TEMP");
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;

        case MFS_STORAGE_PROP_VFILE_STATUS:
            pVfileData->vfileStatus = (MFS_STORAGE_ENTITY_STATUS)pPropArray[i].propValue.xulongVal;
            XDEBUG_TRACE1_1("Update VFILE_STATUS in cache for vfileID=%#x", pVfileData->vfileId);
            break;

        default:
            XDEBUG_ERR2_1("Unknown property=%d", pPropArray[i].propId);
            sysStatus = MSM_MFS_STATUS_ERROR;
            break;
        }
    }

    /* Notify the MFS_LOW module that vfile data has changed */
    MFS_LOW_INTERNAL_NotifyVfileChanged(dbConId, pVfileData->vfileId);

    return (sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_CopyShrecData(MFS_STORAGE_SHREC_DATA *pShrecDataTarget,
                                         const MFS_STORAGE_SHREC_DATA *pShrecDataOrigin)
{
    SYSTEM_STATUS    sysStatus = MSM_MFS_STATUS_OK;

    memcpy(pShrecDataTarget, pShrecDataOrigin, sizeof(MFS_STORAGE_SHREC_DATA));

    return(sysStatus);
}

/*===========================================================================*/
static SYSTEM_STATUS MFSDB_CopyVfileData(MFS_STORAGE_VFILE_DATA *pVfileDataTarget,
                                         const MFS_STORAGE_VFILE_DATA *pVfileDataOrigin)
{
    SYSTEM_STATUS    sysStatus = MSM_MFS_STATUS_OK;

    memcpy(pVfileDataTarget, pVfileDataOrigin, sizeof(MFS_STORAGE_VFILE_DATA));

    return(sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetGCVfileList(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                         MFS_STORAGE_ENTITY_ID                 shrecId,
                                         int                                *numVfiles,
                                         MFS_GC_SEGMENT_INFO                *pVFileInfo)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetGCVfileList");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetGCVfileList(dbConId,
                                                        shrecId,
                                                        numVfiles,
                                                        pVFileInfo);
        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_GetGCVfileLists failed for shrecId=%#x", shrecId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetShrecsToCheck (MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                            int                                    numShrecToCheck,
                                            MFS_STORAGE_SHREC_DATA               *pArrayShrecData)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetShrecsToCheck");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetShrecsToCheck(dbConId, numShrecToCheck, pArrayShrecData);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_GetShrecsToCheck failed for numShrecToCheck=%d",
                        numShrecToCheck);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                          MFS_STORAGE_ENTITY_ID      shrecId,
                                          int                        numShrecVfiles,
                                          MFS_STORAGE_VFILE_DATA     *pArrayVfileData,
                                          int                        *pActualNumShrecVfiles,
                                          MFS_STORAGE_VFILE_DATA     **ppArrayVfileData,
                                          XBOOL                      *pIsAllocated)
{
    SYSTEM_STATUS                   sysStatus           = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus           = MFS_STATUS_OK;
    int                             semStatus           = NDS_OS_STATUS_OK;
    int                             actualNum           = 0;
    MFS_STORAGE_VFILE_DATA          *pNewArrayVfileData = NULL;
    XBOOL                           isAllocated         = XFALSE;
    uint32_t                        sizeInBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetShrecVfiles");

    if ((NULL != pIsAllocated) && (NULL != pActualNumShrecVfiles) && (NULL != ppArrayVfileData))
    {
        *pIsAllocated = XFALSE;
        *pActualNumShrecVfiles = 0;
        *ppArrayVfileData = NULL;

        if ((NULL != pArrayVfileData) && (numShrecVfiles > 0))
        {
            pNewArrayVfileData = pArrayVfileData; /* use caller allocated storage if available */
        }
        else  /* if no caller allocated storage allocate some */
        {
            if (numShrecVfiles <= 0) /* if caller did not suggest a size */
            {
                numShrecVfiles = 6; /* use default */
            }

            sizeInBytes = (uint32_t)numShrecVfiles * (uint32_t)sizeof(MFS_STORAGE_VFILE_DATA);

            sysStatus = MFSMemAlloc((XULONG)sizeInBytes, (void**)(&pNewArrayVfileData));

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                isAllocated = XTRUE;
            }
        }
    }
    else
    {
        XDEBUG_ERR1_0("MFS_STORAGE_WRAPPER_GetShrecVfiles invalid params");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            mfsStatus = MFS_STORAGE_WRAPPER_GetShrecVfiles(dbConId,
                                                           shrecId,
                                                           numShrecVfiles,
                                                           pNewArrayVfileData,
                                                           &actualNum);

            if (MFS_STATUS_INSUFFICIENT_STORAGE == mfsStatus) /* more items than expected */
            {
                if (XTRUE == isAllocated)
                {
                    MFSMemFree((void**)(&pNewArrayVfileData)); /* free any allocated storage */
                    isAllocated = XFALSE;
                }

                /* get the number of vfiles */
                mfsStatus = MFS_STORAGE_WRAPPER_GetNumForRequestById(dbConId, shrecId,
                    MFS_STORAGE_REQUEST_TYPE_SHREC_VFILES, &numShrecVfiles);

                if (MFS_STATUS_OK != mfsStatus)
                {
                    XDEBUG_ERR2_3(" MFS_STORAGE_WRAPPER_GetNumForRequestById failed for reqType=%d, dbConId=%d, entityID=%#x",
                        MFS_STORAGE_REQUEST_TYPE_SHREC_VFILES, dbConId, shrecId);

                    sysStatus = MSM_MFS_STATUS_ERROR;
                }
                else /* alloc enough memory for all the vfiles */
                {
                    sizeInBytes = (uint32_t)numShrecVfiles * (uint32_t)sizeof(MFS_STORAGE_VFILE_DATA);

                    sysStatus = MFSMemAlloc((XULONG)sizeInBytes, (void**)(&pNewArrayVfileData));

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        isAllocated = XTRUE;

                        /* get all the vfile data */
                        mfsStatus = MFS_STORAGE_WRAPPER_GetShrecVfiles (dbConId,
                                                                        shrecId,
                                                                        numShrecVfiles,
                                                                        pNewArrayVfileData,
                                                                        &actualNum);

                        if (MFS_STATUS_OK != mfsStatus)
                        {
                            XDEBUG_ERR2_3(" MFS_STORAGE_WRAPPER_GetShrecVfiles failed for dbConId=%d, shrecId=%#x, numShrecVfiles=%d",
                                        dbConId, shrecId, numShrecVfiles);

                            sysStatus = MSM_MFS_STATUS_ERROR;
                        }
                    }
                }
            }
            else if (mfsStatus != MFS_STATUS_OK)
            {
                XDEBUG_WARN1_1(" MFS_STORAGE_WRAPPER_GetShrecVfiles failed for shrecId=%#x", shrecId);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
            else
            {
                /* OK got some results */
            }
        }

        RELEASE_STORAGE_SEMAPHORE(semStatus);
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* if all OK return results */
    {
        *pActualNumShrecVfiles = actualNum;

        if ((XTRUE == isAllocated) && (0 == actualNum))
        {
            MFSMemFree((void**)(&pNewArrayVfileData)); /* free any allocated storage */
        }
        else /* return result data */
        {
            *ppArrayVfileData = pNewArrayVfileData;
            *pIsAllocated = isAllocated;
        }
    }
    else /* on error free memory */
    {
        if (XTRUE == isAllocated)
        {
            MFSMemFree((void**)(&pNewArrayVfileData)); /* free any allocated storage */
        }
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetNumShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                      MFS_STORAGE_ENTITY_ID                shrecId,
                                                      XI64                                 shrecEndBytes,
                                                      int                                 *pNumShrecVfiles)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetNumShrecVfilesToTruncate");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetNumShrecVfilesToTruncate(dbConId, shrecId,
                                                                    shrecEndBytes,
                                                                    pNumShrecVfiles);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_3(" MFS_STORAGE_WRAPPER_GetNumShrecVfilesToTruncate failed for shrecId=%#x, dbConId=%d, shrecEndBytes=%s",
                        shrecId,
                        dbConId,
                        MFS_UTIL_XI64ToChar(&shrecEndBytes, buff));

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetShrecVfilesToTruncate(MFS_STORAGE_DB_CONTEXT_ID           dbConId,
                                                   MFS_STORAGE_ENTITY_ID                 shrecId,
                                                   XI64                                  shrecEndBytes,
                                                   int                                   numShrecVfiles,
                                                   MFS_STORAGE_VFILE_DATA               *pArrayVfileData)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetShrecVfilesToTruncate");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetShrecVfilesToTruncate(dbConId, shrecId,
                                                                 shrecEndBytes,
                                                                 numShrecVfiles,
                                                                 pArrayVfileData);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_4(" MFS_STORAGE_WRAPPER_GetShrecVfilesToTruncate failed for shrecId=%#x, dbConId=%d, shrecEndBytes=%s, numShrecVfiles=%d",
                        shrecId, dbConId,
                        MFS_UTIL_XI64ToChar(&shrecEndBytes, buff),
                        numShrecVfiles);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_SetStatusVfilesWithoutShrec (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                       MFS_STORAGE_ENTITY_STATUS            vfileStatus)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_SetStatusVfilesWithoutShrec");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_SetStatusVfilesWithoutShrec(dbConId, vfileStatus);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_SetStatusVfilesWithoutShrec, dbConId=%d failed for vfileStatus=%d",dbConId, vfileStatus);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_SetStatusShrecVfiles (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                MFS_STORAGE_ENTITY_ID                shrecId,
                                                MFS_STORAGE_ENTITY_STATUS            vfileStatus)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                             semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_SetStatusShrecVfiles");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_SetStatusShrecVfiles(dbConId, shrecId, vfileStatus);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_3(" MFS_STORAGE_WRAPPER_SetStatusShrecVfiles failed for shrecId=%#x, dbConId=%d, vfileStatus=%d",
                shrecId,
                dbConId,
                vfileStatus);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetAllVfilesWithRef (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                               int                                    numVfiles,
                                               MFS_STORAGE_REFERENCE_VFILE           *pArrayRefVfile)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetAllVfiles");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetAllVfilesWithRef(dbConId, numVfiles,
                                                            pArrayRefVfile);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_GetAllVfiles (dbConId=%d) failed (numVfiles=%d) !",
                dbConId, numVfiles);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_DeleteAllVfilesByStatus (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                   MFS_STORAGE_ENTITY_STATUS            vfileStatus)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DeleteAllVfilesByStatus");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_DeleteAllVfilesByStatus(dbConId, vfileStatus);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_DeleteAllVfilesByStatus (dbConId=%d) failed (vfileStatus=%d) !",
                dbConId, vfileStatus);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_DeleteAllShrecsByStatus (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                   MFS_STORAGE_ENTITY_STATUS            shrecStatus)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DeleteAllVfilesByStatus");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_DeleteAllShrecsByStatus(dbConId, shrecStatus);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_DeleteAllShrecsByStatus (dbConId=%d) failed (shrecStatus=%d) !",
                dbConId, shrecStatus);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_IsEntityExist (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                         MFS_STORAGE_ENTITY_ID                entityId,
                                         XBOOL                               *pBExist)
{

    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;
    MSM_MFS_INTERNAL_ENTITY_TYPE    entityType = MSM_MFS_INTERNAL_ENTITY_TYPE_INVALID;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_IsEntityExist");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetEntityTypeById(entityId, &entityType);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_IsEntityExist(dbConId, entityId,
                                                      entityType,
                                                      pBExist);

        if(mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_3(" MFS_STORAGE_WRAPPER_IsEntityExist failed (dbConId=%d, entityId=%#x, entityType=%d) !",
                dbConId,
                entityId,
                entityType);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_CreateShrecSegment(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                             MFS_STORAGE_SHREC_SEGMENT_DATA        *pShrecSegData)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_CreateShrecSegment");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_CreateShrecSegment(dbConId, pShrecSegData);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_CreateShrecSegment failed (dbConId=%d) !", dbConId);
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_UpdateShrecSegmentData (MFS_STORAGE_DB_CONTEXT_ID                dbConId,
                                                  const MFS_STORAGE_SHREC_SEGMENT_DATA *pShrecSegData)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_UpdateShrecSegmentData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_UpdateShrecSegmentData (dbConId, pShrecSegData);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_UpdateShrecSegmentData failed (dbConId=%d) !", dbConId);
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_DeleteShrecSegmentById (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                  MFS_STORAGE_ENTITY_ID                segmentId)
{

    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DeleteShrecSegmentById");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_DeleteShrecSegmentById (dbConId, segmentId);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_DeleteShrecSegmentById failed (dbConId=%d)!", dbConId);
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_DeleteAllSegmentsOfShrec (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                                    MFS_STORAGE_ENTITY_ID                shrecId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DeleteShrecSegmentById");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_DeleteAllSegmentsOfShrec (dbConId, shrecId);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_2(" MFS_STORAGE_WRAPPER_DeleteAllSegmentsOfShrec failed (dbConId=%d, shrecId=%d) !",
                dbConId, shrecId);
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_GetSegmentsOfShrecOrderedByTime(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                          MFS_STORAGE_ENTITY_ID              shrecId,
                                                          int                                numSegments,
                                                          MFS_STORAGE_SHREC_SEGMENT_DATA     *pShrecSegData,
                                                          int                                *pActualNumSegments,
                                                          MFS_STORAGE_SHREC_SEGMENT_DATA     **ppShrecSegData,
                                                          XBOOL                              *pIsAllocated)
{

    SYSTEM_STATUS                  sysStatus         = MSM_MFS_STATUS_OK;
    MFS_STATUS                     mfsStatus         = MFS_STATUS_OK;
    int                            semStatus         = NDS_OS_STATUS_OK;
    int                            actualNum         = 0;
    MFS_STORAGE_SHREC_SEGMENT_DATA *pNewShrecSegData = NULL;
    XBOOL                          isAllocated       = XFALSE;
    uint32_t                       sizeInBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetSegmentsOfShrecOrderedByTime");

    if ((NULL != pIsAllocated) && (NULL != pActualNumSegments) && (NULL != ppShrecSegData))
    {
        *pIsAllocated = XFALSE;
        *pActualNumSegments = 0;
        *ppShrecSegData = NULL;

        if ((NULL != pShrecSegData) && (numSegments > 0)) /* try caller allocated buf first */
        {
            pNewShrecSegData = pShrecSegData; /* use caller allocated storage if available */
        }
        else  /* if no caller allocated storage allocate some */
        {
            if (numSegments <= 0) /* if caller did not suggest a size */
            {
                numSegments = 6; /* use default */
            }

            sizeInBytes = (uint32_t)numSegments * (uint32_t)sizeof(MFS_STORAGE_SHREC_SEGMENT_DATA);

            sysStatus = MFSMemAlloc((XULONG)sizeInBytes, (void**)(&pNewShrecSegData));

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                isAllocated = XTRUE;
            }
        }
    }
    else
    {
       XDEBUG_ERR1_0("MFS_STORAGE_GetSegmentsOfShrecOrderedByTime invalid params");
       sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            mfsStatus = MFS_STORAGE_WRAPPER_GetSegmentsOfShrecOrderedByTime (dbConId,
                                                                             shrecId,
                                                                             numSegments,
                                                                             pNewShrecSegData,
                                                                             &actualNum);

            if (MFS_STATUS_INSUFFICIENT_STORAGE == mfsStatus) /* more items than expected */
            {
                if (XTRUE == isAllocated)
                {
                    MFSMemFree((void**)(&pNewShrecSegData)); /* free any allocated storage */
                    isAllocated = XFALSE;
                }

                /* Get number of segments in the shrec */
                mfsStatus = MFS_STORAGE_WRAPPER_GetNumForRequestById(dbConId, shrecId,
                    MFS_STORAGE_REQUEST_TYPE_SHREC_SEGMENTS, &numSegments);

                if (MFS_STATUS_OK != mfsStatus)
                {
                    XDEBUG_ERR2_3(" MFS_STORAGE_WRAPPER_GetNumForRequestById failed for reqType=%d, dbConId=%d, entityID=%#x",
                        MFS_STORAGE_REQUEST_TYPE_SHREC_SEGMENTS, dbConId,shrecId);

                    sysStatus = MSM_MFS_STATUS_ERROR;
                }
                else /* alloc enough memory for all the segments */
                {
                    sizeInBytes = (uint32_t)numSegments * (uint32_t)sizeof(MFS_STORAGE_SHREC_SEGMENT_DATA);

                    sysStatus = MFSMemAlloc((XULONG)sizeInBytes, (void**)(&pNewShrecSegData));

                    if (SYSTEM_STATUS_IS_OK(sysStatus))
                    {
                        isAllocated = XTRUE;

                        /* get all the segments */
                        mfsStatus = MFS_STORAGE_WRAPPER_GetSegmentsOfShrecOrderedByTime (dbConId,
                                                                            shrecId,
                                                                            numSegments,
                                                                            pNewShrecSegData,
                                                                            &actualNum);

                        if (MFS_STATUS_OK != mfsStatus)
                        {
                            XDEBUG_ERR2_3(" MFS_STORAGE_WRAPPER_GetSegmentsOfShrecOrderedByTime failed for dbConId=%d, shrecId=%#x, numSegments=%d",
                                        dbConId, shrecId, numSegments);

                            sysStatus = MSM_MFS_STATUS_ERROR;
                        }
                    }
                }
            }
            else if(mfsStatus != MFS_STATUS_OK)
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_1(" MFS_STORAGE_WRAPPER_GetSegmentsOfShrecOrderedByTime failed for shrecId=%#x", shrecId);
            }
            else
            {
                /* OK got some results */
            }
        }

        RELEASE_STORAGE_SEMAPHORE(semStatus);
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* if all OK return results */
    {
        *pActualNumSegments = actualNum;

        if ((XTRUE == isAllocated) && (0 == actualNum))
        {
            MFSMemFree((void**)(&pNewShrecSegData)); /* free any allocated storage */
        }
        else /* return result data */
        {
            *ppShrecSegData = pNewShrecSegData;
            *pIsAllocated = isAllocated;
        }
    }
    else /* on error free memory */
    {
        if (XTRUE == isAllocated)
        {
            MFSMemFree((void**)(&pNewShrecSegData)); /* free any allocated storage */
        }
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_BeginDBTransaction(MFS_STORAGE_DB_CONTEXT_ID dbConId, bool isInternal)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;


    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_BeginDBTransaction");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_BeginDBTransaction (dbConId, isInternal);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_BeginDBTransaction failed !");
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_EndDBTransaction(MFS_STORAGE_DB_CONTEXT_ID dbConId, bool isInternal)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_EndDBTransaction");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_EndDBTransaction (dbConId, isInternal);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_EndDBTransaction failed !");
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_RollbackDBTransaction(MFS_STORAGE_DB_CONTEXT_ID dbConId, bool isInternal)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                    semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_RollbackDBTransaction");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus =MFS_STORAGE_WRAPPER_RollbackDBTransaction (dbConId, isInternal);
        if(mfsStatus != MFS_STATUS_OK)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_0(" MFS_STORAGE_WRAPPER_RollbackDBTransaction failed !");
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_FinalizeStartupStmts(void)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_FinalizeStartupStmts");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_FinalizeStartupStmts();

        if (mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_0("MFS_STORAGE_WRAPPER_FinalizeStartupStmts failed");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFS_STORAGE_ClearAllTables(MFS_STORAGE_DB_CONTEXT_ID        dbConId)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS                      mfsStatus = MFS_STATUS_OK;
    int                                semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_ClearAllTables");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_ClearAllTables(dbConId);

        if (mfsStatus != MFS_STATUS_OK)
        {
            XDEBUG_ERR2_0("MFS_STORAGE_WRAPPER_ClearAllTables failed");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/*===========================================================================*/

static void MFSDB_RequestDisk(void)
{
    SYSTEM_STATUS status = PDM_FS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFSDB_RequestDisk");

#if 0
    status = PDM_FS_SetForcedRequest(pdmHandle, true);
    XDEBUG_IF_ERROR_0(status, "PDM_FS_SetForcedRequest failed");
#else
    XDEBUG_ERR1_1("FUSION MIGRATION: %s not supported\n",__func__);
#endif
}

/*===========================================================================*/
static void MFSDB_ReleaseDisk(void)
{
    SYSTEM_STATUS status = PDM_FS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFSDB_ReleaseDisk");

#if 0
    status = PDM_FS_SetForcedRequest(pdmHandle, false);
    XDEBUG_IF_ERROR_0(status, "PDM_FS_SetForcedRequest failed");
#else
    XDEBUG_ERR1_1("FUSION MIGRATION: %s not supported\n",__func__);
#endif
}


/*===========================================================================*/
static void MFSDB_ResetVFList(MFS_STORAGE_VFLIST_DATA *pVFListData)
{
    void *ptr = NULL;

    if (NULL != pVFListData)
    {
        ptr = pVFListData->pVFData; /* save ptr */

        memset(pVFListData, 0, sizeof(MFS_STORAGE_VFLIST_DATA));

        if (NULL != ptr)
        {
            pVFListData->pVFData = ptr; /* restore ptr */
            memset(ptr, 0, sizeof(MFS_STORAGE_VFLIST_VFILE_DATA) * (size_t)f_vflist_max_vfiles);

            /* MFS_STORAGE_ENTITY_ID_INVALID is zero so vfileId is initialised */
        }
    }
}


static void MFSDB_VFListArr_Free(void)
{
    uint32_t i;

    if (NULL != fp_SortIndex)
    {
        MFSMemFree((void**)(&fp_SortIndex));
        fp_SortIndex = NULL;
    }

    if (NULL != fp_vflists)
    {
        for (i=0U; i<f_vflists_max; i++)
        {
            if (NULL != fp_vflists[i].pVFData)
            {
                MFSMemFree((void**)(&fp_vflists[i].pVFData));
                fp_vflists[i].pVFData = NULL;
            }
        }

        MFSMemFree((void**)(&fp_vflists));
        fp_vflists = NULL;
    }
}

static void MFSDB_InitVFListArr(void)
{
    uint32_t i;

    if (NULL != fp_vflists)
    {
        for (i=0U; i<f_vflists_max; i++)
        {
            MFSDB_ResetVFList(&fp_vflists[i]);
        }
    }
}

static SYSTEM_STATUS MFSDB_VFListArr_Alloc(void)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    uint32_t i;
    uint32_t sizeInBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_VFListArr_Alloc");

    XDEBUG_TRACE1_2("f_vflists_max=%d, f_vflist_max_vfiles=%d", f_vflists_max, f_vflist_max_vfiles);

    sizeInBytes = (uint32_t)sizeof(uint32_t) * f_vflist_max_vfiles;

    sysStatus = MFSMemAlloc((XULONG)sizeInBytes, (void**)&fp_SortIndex);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sizeInBytes = (uint32_t)sizeof(MFS_STORAGE_VFLIST_DATA) * f_vflists_max;

        sysStatus = MFSMemAlloc((XULONG)sizeInBytes, (void**)&fp_vflists);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        for (i=0U; i<f_vflists_max; i++) /* init all mem ptrs to NULL */
        {
            fp_vflists[i].pVFData = NULL;
        }
    }

    for (i=0U; (i<f_vflists_max) && SYSTEM_STATUS_IS_OK(sysStatus); i++)
    {
        sizeInBytes = (uint32_t)sizeof(MFS_STORAGE_VFLIST_VFILE_DATA) * f_vflist_max_vfiles;

        sysStatus = MFSMemAlloc((XULONG)sizeInBytes, (void**)(&fp_vflists[i].pVFData));
    }

    if (!SYSTEM_STATUS_IS_OK(sysStatus))/* if something failed clean up */
    {
        MFSDB_VFListArr_Free();
    }

    XDEBUG_IF_ERROR_0(sysStatus, "MFSDB_VFListArr_Alloc failed");

    return sysStatus;
}

static MFS_STORAGE_VFLIST_DATA* MFSDB_VFListAssignSlot(MFS_STORAGE_ENTITY_ID *pId, uint32_t *pIndex)
{
    uint32_t i;
    uint32_t id;
    uint32_t slot_index;
    bool is_unused;
    MFS_STORAGE_VFLIST_DATA *pVFListData = NULL;

    /* get new id and check it is not already used. */

    id = f_vflist_seq_id + 1U; /* Next id to try is one more than the last one */


    /* loop looking for a available slot to use and to check the id is not already in use. */
    do
    {
        is_unused = true; /* assume id is unused */

        if (0U == id) /* skip 0 as invalid */
        {
            id++;
        }

        for (i=0U; i<f_vflists_max; i++) /* loop around list at least once */
        {
            /* look for an available slot and set pVFListData pointer when found */
            if ((0U == fp_vflists[i].VFListId) && (NULL == pVFListData))
            {
                pVFListData = &fp_vflists[i];  /* found an available slot */
                slot_index = i;
            }

            if (id == fp_vflists[i].VFListId) /* if id is already in use */
            {
                id++; /* add one for the next id */
                is_unused = false; /* reset flag to try again with new id */
                break; /* break out of the list loop and try again with new id */
            }
        }

    } while (false == is_unused); /* search the lists again if the id is in use */


    if (NULL != pVFListData) /* if slot available use the id */
    {
        if (NULL != pIndex)
        {
            *pIndex = slot_index;
        }

        if (NULL != pId)
        {
            *pId = (MFS_STORAGE_ENTITY_ID)id;
        }

        f_vflist_seq_id = id;
        pVFListData->VFListId = id;
    }

    return (pVFListData);
}

static MFS_STORAGE_VFLIST_DATA* MFSDB_VFListGetIndex(MFS_STORAGE_ENTITY_ID id, uint32_t *pIndex)
{
    MFS_STORAGE_VFLIST_DATA *pVFListData = NULL;
    uint32_t i;

    if ((MFS_STORAGE_ENTITY_ID_INVALID != id) && (fp_vflists != NULL))
    {

        for (i=0U; i<f_vflists_max; i++)
        {
            if (fp_vflists[i].VFListId == (uint32_t)id)
            {
                if (NULL != pIndex)
                {
                    *pIndex = i;
                }

                pVFListData = &fp_vflists[i];
                break;
            }
        }
    }

    return (pVFListData);
}

static MFS_STORAGE_ENTITY_ID MFSDB_VFListFindVFListIdByVfileId(MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID vfileId, uint32_t *pIndex)
{
    MFS_STORAGE_VFLIST_DATA *pVFListData = NULL;
    uint32_t i = 0U, j = 0U;
    MFS_STORAGE_ENTITY_ID id = MFS_STORAGE_ENTITY_ID_INVALID;

    if ((MFS_STORAGE_ENTITY_ID_INVALID != vfileId) &&
        (MFS_STORAGE_DB_CONTEXT_ID_INVALID != dbConId)) /* if not invalid */
    {
        for (i=0U; i<f_vflists_max; i++)
        {
            pVFListData = &fp_vflists[i];

            if (MFS_STORAGE_ENTITY_ID_INVALID != pVFListData->VFListId)
            {
                for (j=0U; j<pVFListData->vfile_count; j++)
                {
                    if ((vfileId == pVFListData->pVFData[j].vfileId) && (dbConId == pVFListData->pVFData[j].dbConId))
                    {
                        id = pVFListData->VFListId;
                        *pIndex = j;
                        i = f_vflists_max;    /* set to max to exit outer loop */
                        break;
                    }
                }
            }
        }
    }

    return (id);
}

SYSTEM_STATUS MFS_STORAGE_CreateVFListEntity(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                             MFS_STORAGE_ENTITY_ID VFListId,
                                             XBOOL isTemp)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pStoredVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_CreateVFListEntity");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pStoredVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pStoredVFListData)
        {
            /* assign creation values - (don't store it as they are all currently temp)
            pStoredVFListData->isTemp = isTemp; */
        }
        else
        {
            XDEBUG_ERR2_1("failed VFListId=%#x - no VFList", VFListId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }
    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListExists(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                       MFS_STORAGE_ENTITY_ID      VFListId,
                                       bool                       *pExists)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pExists = (NULL != MFSDB_VFListGetIndex(VFListId, NULL)) ? true : false;
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_GetVFListData(MFS_STORAGE_DB_CONTEXT_ID   dbConId,
                                        MFS_STORAGE_ENTITY_ID       VFListId,
                                        MFS_STORAGE_VFLIST_DATA     **ppVFListData)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pStoredVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetVFListData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pStoredVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pStoredVFListData)
        {
            *ppVFListData = pStoredVFListData; /* return pointer - safe whilst MFSH lock is held and MFSL doesn't use it. */
        }
        else
        {
            XDEBUG_ERR2_1("failed VFListId=%#x - no VFList", VFListId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MFS_STORAGE_VFListAddVfile (MFS_STORAGE_ENTITY_ID         VFListId,
                                          MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                          MFS_STORAGE_ENTITY_ID         vfileId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListAddVfile");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if ((NULL != pVFListData) && (MFS_STORAGE_ENTITY_ID_INVALID != vfileId))
        {
            if (pVFListData->vfile_count < f_vflist_max_vfiles)
            {
                pVFListData->pVFData[pVFListData->vfile_count].dbConId = dbConId;
                pVFListData->pVFData[pVFListData->vfile_count].vfileId = vfileId;
                pVFListData->vfile_count++;
            }
            else
            {
                XDEBUG_ERR2_2("failed VFListId=%#x vfileId=%#x - list full", VFListId, vfileId);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
        else
        {
            XDEBUG_ERR2_2("failed VFListId=%#x vfileId=%#x - no VFList", VFListId, vfileId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}




SYSTEM_STATUS MFS_STORAGE_VFListRemoveVfile (MFS_STORAGE_ENTITY_ID         VFListId,
                                             MFS_STORAGE_DB_CONTEXT_ID     dbConId,
                                             MFS_STORAGE_ENTITY_ID         vfileId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;
    uint32_t i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListRemoveVfile");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if ((NULL != pVFListData) && (MFS_STORAGE_ENTITY_ID_INVALID != vfileId))
        {
            sysStatus = MSM_MFS_STATUS_ERROR;

            for (i = 0U; i < pVFListData->vfile_count; i++)
            {
                /* find the vfile */
                if ((pVFListData->pVFData[i].vfileId == vfileId) && (pVFListData->pVFData[i].dbConId == dbConId))
                {
                    /* shift other vfiles down */
                    if ((i + 1U) < pVFListData->vfile_count)
                    {
                        memmove(&pVFListData->pVFData[i], &pVFListData->pVFData[i + 1U],
                            sizeof(MFS_STORAGE_VFLIST_VFILE_DATA) * ((size_t)pVFListData->vfile_count - (size_t)(i + 1U)));
                    }

                    pVFListData->vfile_count--; /* decrement count and clear the previously last item in list */
                    pVFListData->pVFData[pVFListData->vfile_count].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
                    pVFListData->pVFData[pVFListData->vfile_count].vfileId = MFS_STORAGE_ENTITY_ID_INVALID;

                    sysStatus = MSM_MFS_STATUS_OK;
                    break; /* finish */
                }
            }
        }
        else
        {
            XDEBUG_ERR2_2("failed VFListId=%#x vfileId=%#x", VFListId, vfileId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListRemoveVfileByIndex (MFS_STORAGE_ENTITY_ID VFListId,
                                                    uint32_t vfile_index)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListRemoveVfileByIndex");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if ((NULL != pVFListData) && (vfile_index < pVFListData->vfile_count))
        {
            /* shift other vfiles down */
            if ((vfile_index + 1U) < pVFListData->vfile_count)
            {
                memmove(&pVFListData->pVFData[vfile_index], &pVFListData->pVFData[vfile_index + 1U],
                    sizeof(MFS_STORAGE_VFLIST_VFILE_DATA) * ((size_t)pVFListData->vfile_count - (size_t)(vfile_index + 1U)));
            }

            pVFListData->vfile_count--; /* decrement count and clear the previously last item in list */
            pVFListData->pVFData[pVFListData->vfile_count].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
            pVFListData->pVFData[pVFListData->vfile_count].vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
        }
        else
        {
            XDEBUG_ERR2_2("failed VFListId=%#x vfile_index=%d", VFListId, vfile_index);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListRemoveAllVfiles (MFS_STORAGE_ENTITY_ID VFListId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;
    uint32_t i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListRemoveAllVfiles");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pVFListData)
        {
            for (i = 0U; i < pVFListData->vfile_count; i++)
            {
                pVFListData->pVFData[i].dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
                pVFListData->pVFData[i].vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
            }

            pVFListData->vfile_count = 0U;
        }
        else
        {
            XDEBUG_ERR2_1("failed VFListId=%#x - no VFList", VFListId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListGetVfileCount (MFS_STORAGE_ENTITY_ID    VFListId,
                                               uint32_t                 *pVfile_count)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListGetVfileCount");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pVFListData)
        {
            *pVfile_count = pVFListData->vfile_count;
        }
        else
        {
            XDEBUG_ERR2_1("failed VFListId=%#x - no VFList", VFListId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListGetVfileIdByIndex (MFS_STORAGE_ENTITY_ID      VFListId,
                                                 uint32_t                   vfile_index,
                                                 MFS_STORAGE_DB_CONTEXT_ID     *dbConId,
                                                 MFS_STORAGE_ENTITY_ID           *vfileId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA     *pVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListGetVfileIdByIndex");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pVFListData)
        {
            if (vfile_index < pVFListData->vfile_count)
            {
                *dbConId = pVFListData->pVFData[vfile_index].dbConId;
                *vfileId = pVFListData->pVFData[vfile_index].vfileId;
            }
            else
            {
                XDEBUG_ERR2_2("failed VFListId=%#x, vfile_index=%d - bad index", VFListId, vfile_index);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
        }
        else
        {
            XDEBUG_ERR2_2("failed VFListId=%#x, vfile_index=%d - no VFList", VFListId, vfile_index);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_DeleteVFListEntity(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                             MFS_STORAGE_ENTITY_ID  VFListId)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_DeleteVFListEntity");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pVFListData)
        {
            MFSDB_ResetVFList(pVFListData);
        }
        else
        {
            XDEBUG_ERR2_2("failed dbConId=%d, VFListId=%#x", dbConId, VFListId);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MFS_STORAGE_SetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                         MFS_STORAGE_ENTITY_ID shrecId,
                                         SYSTEMLOCATOR_Handle source_locator)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                 semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_SetShrecSource");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_SetShrecSource(dbConId, shrecId, source_locator);

        if (MFS_STATUS_OK != mfsStatus)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_2("MFS_STORAGE_WRAPPER_SetShrecSource failed dbConId=%d, shrecId=%#x", dbConId, shrecId);
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MFS_STORAGE_GetShrecSource(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                         MFS_STORAGE_ENTITY_ID shrecId,
                                         SYSTEMLOCATOR_Handle *p_source_locator)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                 semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetShrecSource");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_GetShrecSource(dbConId, shrecId, p_source_locator);

        if (MFS_STATUS_OK != mfsStatus)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_2("MFS_STORAGE_WRAPPER_GetShrecSource failed dbConId=%d, shrecId=%#x", dbConId, shrecId);
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_IsShrecSourceUpdReq(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              bool *isUpdateReq)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                 semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_IsShrecSourceUpdReq");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_IsShrecSourceUpdReq(dbConId, isUpdateReq);

        if (MFS_STATUS_OK != mfsStatus)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("MFS_STORAGE_WRAPPER_IsShrecSourceUpdReq failed dbConId=%d", dbConId);
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_IsShrecSourceAMatch(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                         MFS_STORAGE_ENTITY_ID shrecId,
                                         const char* source_locator_uri,
                                         bool *isMatch)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_STATUS          mfsStatus = MFS_STATUS_OK;
    int                 semStatus = NDS_OS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_IsShrecSourceAMatch");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        mfsStatus = MFS_STORAGE_WRAPPER_IsShrecSourceAMatch(dbConId, shrecId, source_locator_uri, isMatch);

        if (MFS_STATUS_OK != mfsStatus)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("MFS_STORAGE_WRAPPER_IsShrecSourceAMatch failed dbConId=%d", dbConId);
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MFS_STORAGE_VFListGetVFListId (MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                             MFS_STORAGE_ENTITY_ID        vfileId,
                                             MFS_STORAGE_ENTITY_ID        *VFListId,
                                             uint32_t                     *vfile_index)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_ENTITY_ID       listId = MFS_STORAGE_ENTITY_ID_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListGetVFListId");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        listId = MFSDB_VFListFindVFListIdByVfileId(dbConId, vfileId, vfile_index);

        if (MFS_STORAGE_ENTITY_ID_INVALID != listId)
        {
            *VFListId = listId;
            XDEBUG_TRACE1_2("vfile found in VFListId=%#x vfile_index=%d", listId, *vfile_index);
        }
        else
        {
            XDEBUG_TRACE1_2("vfile not found dbConId=%d, vfileId=%#x", dbConId, vfileId);
            sysStatus = MSM_MFS_STATUS_OBJECT_NOT_FOUND;
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}


SYSTEM_STATUS MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition (MFS_STORAGE_ENTITY_ID VFListId,
                                                                    const XI64 *pAbsTime,
                                                                    const XI64 *pAbsBytes,
                                                                    uint32_t *vfile_index,
                                                                    MFS_STORAGE_VFLIST_VFILE_DATA *pVFData)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;
    uint32_t i;
    uint32_t                    lastVfileContainingPosition = VALUE_NOT_VALID; /* This value is used to indicate not set. */
    XBOOL                       isInvalidStartTime;
    XBOOL                       isInvalidStartBytes;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListFindVfileMatchForAbsolutePosition");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    /* You can only call the function with pAbsTime or pAbsBytes set but not both.
       If neither of them are set that is ok. */
    if ((NULL == vfile_index) || ((NULL != pAbsTime) && (NULL != pAbsBytes)))
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("invalid params");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Parameters passed in are valid. */
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL == pVFListData)
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("no list VFListId=%#x", VFListId);
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {

        /* init status as absolute time before first vfile absolute time */
        sysStatus = MSM_MFS_STATUS_OUT_OF_VFILE_BOUND;


        /* The list is in order time order, step through the list until pAbTime or pAbsBytes reach the point where they pass the range. */

        for (i=0U; i<pVFListData->vfile_count; i++) /* find vfile index containing the absTime */
        {
            isInvalidStartTime = MFSUTIL_IsInvalid64(pVFListData->pVFData[i].origMdiStartTime);
            isInvalidStartBytes = MFSUTIL_IsInvalid64(pVFListData->pVFData[i].origMdiStartBytes);

            if (isInvalidStartTime || isInvalidStartBytes)
            {
                /* exit if not started recording - end of started vfile list */
                /* lastFoundVfileIndexInRange will not == i so we exit the loop. */
            }
            else if (NULL != pAbsTime)
            {
                /* if pAbsTime >= pVFListData->absTime[i] */
                if (XI64GE(pAbsTime, &pVFListData->pVFData[i].absTime))
                {
                    lastVfileContainingPosition = i; /* store index */
                    sysStatus = MSM_MFS_STATUS_OK; /* past at least one */
                }
            }
            else if (NULL != pAbsBytes)
            {
                /* if pAbsBytes >= pVFListData->absBytes[i] */
                if (XI64GE(pAbsBytes, &pVFListData->pVFData[i].absBytes))
                {
                    lastVfileContainingPosition = i; /* store index */
                    sysStatus = MSM_MFS_STATUS_OK; /* past at least one */
                }
            }
            else /* both NULL */
            {
                lastVfileContainingPosition = i; /* store index */
                sysStatus = MSM_MFS_STATUS_OK; /* past at least one */
            }

            /* If it has not been set above exit. */
            if (lastVfileContainingPosition != i)
            {
                /* pAbsTime or pAbsBytes must have reached the range end or we are not recording */
                XDEBUG_TRACE1_2("vfile_count=[%d]   i=[%d]", pVFListData->vfile_count, i);
                break;
            }
        }

        XDEBUG_IF_WARN_2(sysStatus, "no started vfile found matching reqs VFListId=%#x vfile_count=%d",
            VFListId, pVFListData->vfile_count);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (NULL != pVFData))
    {
        memcpy(pVFData, &pVFListData->pVFData[lastVfileContainingPosition], sizeof(MFS_STORAGE_VFLIST_VFILE_DATA));
        *vfile_index = lastVfileContainingPosition;
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListGetVFData(MFS_STORAGE_ENTITY_ID VFListId,
                                          uint32_t vfile_index,
                                          MFS_STORAGE_VFLIST_VFILE_DATA *pVFData)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListGetVFData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (NULL == pVFData)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("invalid params");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pVFListData)
        {
            if ((vfile_index < pVFListData->vfile_count) && (NULL != pVFData))
            {
                memcpy(pVFData, &pVFListData->pVFData[vfile_index], sizeof(MFS_STORAGE_VFLIST_VFILE_DATA));
                sysStatus = MSM_MFS_STATUS_OK;
            }
            else
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_2("invalid index VFListId=%#x vfile_index=%d", VFListId, vfile_index);
            }
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("no list VFListId=%#x", VFListId);
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListSetVFData(MFS_STORAGE_ENTITY_ID VFListId,
                                          uint32_t vfile_index,
                                          const MFS_STORAGE_VFLIST_VFILE_DATA *pVFData)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListSetVFData");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (NULL == pVFData)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_0("invalid params");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if (NULL != pVFListData)
        {
            if ((vfile_index < pVFListData->vfile_count) && (NULL != pVFData) &&
                (pVFData->dbConId == pVFListData->pVFData[vfile_index].dbConId) &&
                (pVFData->vfileId == pVFListData->pVFData[vfile_index].vfileId))
            {
                memcpy(&pVFListData->pVFData[vfile_index], pVFData, sizeof(MFS_STORAGE_VFLIST_VFILE_DATA));
                sysStatus = MSM_MFS_STATUS_OK;
            }
            else
            {
                sysStatus = MSM_MFS_STATUS_ERROR;
                XDEBUG_ERR2_2("invalid index VFListId=%#x vfile_index=%d", VFListId, vfile_index);
            }
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("no list VFListId=%#x", VFListId);
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

SYSTEM_STATUS MFS_STORAGE_VFListGetVFDataByVfileId(MFS_STORAGE_ENTITY_ID VFListId,
                                                   MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                   MFS_STORAGE_ENTITY_ID vfileId,
                                                   uint32_t *vfile_index,
                                                   MFS_STORAGE_VFLIST_VFILE_DATA *pVFData)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    int                         semStatus = NDS_OS_STATUS_OK;
    MFS_STORAGE_VFLIST_DATA    *pVFListData = NULL;
    uint32_t i;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_VFListGetVFDataByVfileId");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        pVFListData = MFSDB_VFListGetIndex(VFListId, NULL);

        if ((NULL != pVFListData) && (MFS_STORAGE_ENTITY_ID_INVALID != vfileId))
        {
            sysStatus = MSM_MFS_STATUS_OBJECT_NOT_FOUND;

            for (i = 0U; i < pVFListData->vfile_count; i++)
            {
                /* find the vfile */
                if ((pVFListData->pVFData[i].vfileId == vfileId) && (pVFListData->pVFData[i].dbConId == dbConId))
                {
                    if (NULL != pVFData)
                    {
                        memcpy(pVFData, &pVFListData->pVFData[i], sizeof(MFS_STORAGE_VFLIST_VFILE_DATA));
                    }

                    *vfile_index = i;
                    sysStatus = MSM_MFS_STATUS_OK;
                    break;
                }
            }

            XDEBUG_IF_WARN_2(sysStatus, "vfile not found VFListId=%#x vfileId=%#x", VFListId, vfileId);
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_ERROR;
            XDEBUG_ERR2_1("no list VFListId=%#x", VFListId);
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return (sysStatus);
}

/* Stores a reference locator associated with the vfile */
SYSTEM_STATUS MFS_STORAGE_StoreVfileRefLocator(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                               MFS_STORAGE_ENTITY_ID vfileId,
                                               MFS_STORAGE_ENTITY_ID shrecId,
                                               SYSTEMLOCATOR_Handle ref_locator)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    int semStatus = NDS_OS_STATUS_OK;

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSDB_StoreVfileRefLocator(dbConId, vfileId, shrecId, ref_locator);
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return sysStatus;
}

/* cleares the stored reference locator */
static void MFSDB_ClearVfileRefLocator(void)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_StoreVfileRefLocator");

    if (SYSTEMLOCATOR_ILLEGAL_HANDLE != f_last_imported_ref_locator)
    {
        sysStatus = SYSTEMLOCATOR_Delete(f_last_imported_ref_locator);
        XDEBUG_IF_ERROR_0(sysStatus, "SYSTEMLOCATOR_Delete failed for f_last_imported_ref_locator");
        f_last_imported_ref_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    }

    if (SYSTEMLOCATOR_ILLEGAL_HANDLE != f_last_imported_vfile_locator)
    {
        sysStatus = SYSTEMLOCATOR_Delete(f_last_imported_vfile_locator);
        XDEBUG_IF_ERROR_0(sysStatus, "SYSTEMLOCATOR_Delete failed for f_last_imported_vfile_locator");
        f_last_imported_vfile_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
        f_last_imported_dbConId = MFS_STORAGE_DB_CONTEXT_ID_INVALID;
        f_last_imported_vfileId = MFS_STORAGE_ENTITY_ID_INVALID;
    }
}

/* Stores a reference locator associated with the vfile. */
static SYSTEM_STATUS MFSDB_StoreVfileRefLocator(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                                MFS_STORAGE_ENTITY_ID vfileId,
                                                MFS_STORAGE_ENTITY_ID shrecId,
                                                SYSTEMLOCATOR_Handle ref_locator)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    SYSTEMLOCATOR_Handle vfile_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;

    XDEBUG_DEFINE_FUNC_INFO("MFSDB_StoreVfileRefLocator");

    if ((MFS_STORAGE_DB_CONTEXT_ID_INVALID != dbConId) && (MFS_STORAGE_ENTITY_ID_INVALID != vfileId) &&
        (MFS_STORAGE_ENTITY_ID_INVALID != shrecId))
    {
        MFSDB_ClearVfileRefLocator(); /* clear existing ref locator */
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR1_0("Invalid param");
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* clone for storage */
        sysStatus = SYSTEMLOCATOR_Clone(ref_locator, &f_last_imported_ref_locator);
        XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_Clone failed for ref_locator %#x", ref_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_CreateVfileLocator(dbConId, vfileId, shrecId, &vfile_locator);
        XDEBUG_IF_ERROR_3(sysStatus, "MFSUTIL_CreateVfileLocator failed for dbConId=%d vfileId=%d shrecId=%d", dbConId, vfileId, shrecId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        f_last_imported_dbConId = dbConId;
        f_last_imported_vfileId = vfileId;
        f_last_imported_vfile_locator = vfile_locator;
    }

    return sysStatus;
}

/* Deletes the stored reference locator for the vfile id */
static void MFSDB_DeleteVfileRefLocator(MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID vfileId)
{
    /* if the vfile matches the last imported one stored clear it */
    if ((MFS_STORAGE_DB_CONTEXT_ID_INVALID != dbConId) && (MFS_STORAGE_ENTITY_ID_INVALID != vfileId) &&
        (vfileId == f_last_imported_vfileId) && (dbConId == f_last_imported_dbConId))
    {
        MFSDB_ClearVfileRefLocator();
    }
}

/* Gets the vfile locator for a matching stored reference locator.
   If no match found the original locator is returned. */
SYSTEM_STATUS MFS_STORAGE_GetVfileLocWithRefLoc(SYSTEMLOCATOR_Handle *locator)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    int semStatus = NDS_OS_STATUS_OK;
    bool match = false;

    XDEBUG_DEFINE_FUNC_INFO("MFS_STORAGE_GetVfileLocWithRefLoc");

    REQUEST_STORAGE_SEMAPHORE(semStatus, sysStatus);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if ((NULL != locator) && (SYSTEMLOCATOR_ILLEGAL_HANDLE != *locator) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != f_last_imported_ref_locator) &&
            (SYSTEMLOCATOR_ILLEGAL_HANDLE != f_last_imported_vfile_locator))
        {
            sysStatus = SYSTEMLOCATOR_Compare(*locator, f_last_imported_ref_locator, &match);
            XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_Compare failed for %#x", *locator);

            if (SYSTEM_STATUS_IS_OK(sysStatus) && (true == match))
            {
                *locator = f_last_imported_vfile_locator;
            }
        }
    }

    RELEASE_STORAGE_SEMAPHORE(semStatus);

    return sysStatus;
}


