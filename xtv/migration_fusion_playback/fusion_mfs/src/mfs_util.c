#include <string.h>
#include <stdlib.h>

#include "system_common.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemconfig.h"
#include "pdm_fs.h"

#include "msm_mfs.h"
#include "msm_mfs_internal.h"
#include "mfs_low_internal.h"
#include "mfs_disk_man.h"
#include "mfs_algebra.h"
#include "mfs_util.h"
#include "mfs_gc.h"
#include "xtvfsapi.h"
#include "msm_util.h"
#include "msm_control.h"

#include "meta_mfs.h"
#include "meta_def.h"

#ifdef MFS_ENABLE_MOCK
#include "MFS_cunit_switch.h"
#define MetaMfsDeleteMDIPFiles MetaMfsDeleteMDIPFiles_switch
#endif

XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MFS_UTIL_FILE_ID, "MFS_UTIL");

static XI64         mfsInvalidVal64;


#define MFS_UTIL_ENTITY_NAME_FORMAT_TYPE_DEFAULT    0U  /* always latest type */
#define MFS_UTIL_ENTITY_NAME_FORMAT_TYPE_1ST        1U  /* original type without Disk UID */

#define MFS_UTIL_MAX_VFLIST_DEFAULT                         2U
#define MFS_UTIL_MAX_VFLIST_VFILES_DEFAULT                  1U
#define MFS_UTIL_SHREC_CACHE_MINIMUM                        6U
#define MFS_UTIL_VFILE_CACHE_MINIMUM                        3U

#define MFS_CONFIG_FILE_NAME "fusion_mfs.cfg"
#define MFS_CFG_GENERAL_SECTION "GENERAL"
#define MFS_CFG_GEN_ENTITY_NAME_TYPE_VAL "EntityNameFormatType" /* type of name entity/locator */
#define MFS_CFG_BACKUP_POLICY_VAL "BackupPolicy" /* Do we do backups */

#define MFS_CFG_VFLIST_SECTION "VFLISTS"
#define MFS_CFG_VFLIST_MAX_LISTS_VAL "MaxLists" /* max number of supported VFLists */
#define MFS_CFG_VFLIST_MAX_VFILES_VAL "MaxVFiles" /* max number of supported vfiles in each VFList */

#define MFS_CFG_MEMORY_PARAMS_SECTION "MEMORY_PARAMS"
#define MFS_CFG_MEMORY_PARAMS_MAX_SHREC_CACHE "MAX_SHREC_CACHE"
#define MFS_CFG_MEMORY_PARAMS_MAX_VFILE_CACHE "MAX_VFILE_CACHE"
#define MFS_CFG_MEMORY_PARAMS_EXTRA_SHREC_CACHE "EXTRA_SHREC_CACHE"
#define MFS_CFG_MEMORY_PARAMS_EXTRA_VFILE_CACHE "EXTRA_VFILE_CACHE"

/* system common cfg values */
#define MFS_SYSCFG_MAX_MEDIA_CONN_SECTION "MAX_MEDIA_CONNECTIONS"
#define MFS_SYSCFG_MAX_LOCAL_RECORDINGS_VAL "MAX_LOCAL_RECORDINGS"
#define MFS_SYSCFG_MAX_LOCAL_PLAYBACKS_VAL "MAX_LOCAL_PLAYBACKS"
#define MFS_SYSCFG_MAX_PLAYBACKS_TO_NETWORK_VAL "MAX_PLAYBACKS_TO_NETWORK"
#define MFS_SYSCFG_MAX_SUBSTITUTED_PLAYBACKS_VAL "MAX_SUBSTITUTED_PLAYBACKS"
#define MFS_SYSCFG_MAX_TRANSCODING_VAL "MAX_TRANSCODINGS"


/* entity name/locator format type. 0=latest, 1=1st, 2=2nd etc */
static uint32_t f_entityNameFormatType = MFS_UTIL_ENTITY_NAME_FORMAT_TYPE_DEFAULT;

static MFS_UTIL_CONFIG_DATA mfs_util_config_data;

#define MFS_UTIL_SHREC_PREFIX   's'

#define MFS_UTIL_VFILE_PREFIX   'v'

#define MFS_UTIL_STR_SEPARATOR  ':'

static XBOOL MFSUTIL_HexCharToBin(char hex, uint8_t *bin);

static SYSTEM_STATUS MFSUTIL_TruncateVfile (MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                            MFS_STORAGE_ENTITY_ID             vfileId,
                                            XI64                              startTime,
                                            XI64                              startByte,
                                            XI64                              truncOffset,
                                            XI64                              truncTime);


void MFSUTIL_Init(void)
{
  /* Initalalize the invalid value variable */
  XI64SetLong(&mfsInvalidVal64, 0x7fffffff, 0xffffffff);

}

/*===========================================================================*/
XBOOL MFSUTIL_IsInvalid64 (XI64 val64)
{
    XBOOL     bIsInvalid = XFALSE;

    if (XI64Equal(&val64, &mfsInvalidVal64))
    {
        bIsInvalid = XTRUE;
    }

    return bIsInvalid;
}


/*===========================================================================*/
void MFSUTIL_SetInvalid64 (XI64    *pVal64)
{
    *pVal64 = mfsInvalidVal64;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetVfileBoundaries(MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                         const MFS_STORAGE_VFILE_DATA       *pVfileData,
                                         XI64 *start, XI64 *end)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA  shrecData;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff1;
#endif
    XBOOL                   bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetVfileBoundaries");

    /* Check if the start time is valid */
    XI64Set(start, &(pVfileData->vfileMdiStartTime));
    if(MFSUTIL_IsInvalid64(*start))
    {
        XDEBUG_WARN1_1(" record didn't start: start time=%s",
            MFS_UTIL_XI64ToChar(start, buff1));

        sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
    /* If end time is invalid, it means that the vfile is recording
    and so get the actual shrec end time which is also the vfile end time.
        */
        XI64Set(end, &(pVfileData->vfileMdiEndTime));
        if(MFSUTIL_IsInvalid64(*end))
        {

            sysStatus = MFS_STORAGE_GetShrecData(dbConId, pVfileData->vfileShrecId, &shrecData);
            XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x", pVfileData->vfileShrecId);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFSUTIL_GetPhysicalEnd (dbConId, &shrecData, bStoreMdiIndex, end, NULL);
                XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_GetPhysicalEnd dbConId=%d, shrecID=%#x", dbConId, shrecData.shrecId);
            }
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetVfileBytesBoundaries(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                              const MFS_STORAGE_VFILE_DATA        *pVfileData,
                                              XI64                                *start,
                                              XI64                                *end)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA      shrecData;
#ifdef MFS_XDEBUG
    MFS_HEX64                   buff1;
#endif
    XBOOL                       bStoreMdiIndex = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetVfileBoundaries");

    /* Check if the start bytes is valid */
    XI64Set(start, &(pVfileData->vfileMdiStartBytes));

    if(MFSUTIL_IsInvalid64(*start))
    {
        XDEBUG_WARN1_3(" record didn't start: start bytes=%s (vfileID=%#x, dbConId=%d)",
            MFS_UTIL_XI64ToChar(start, buff1),
            pVfileData->vfileId,
            dbConId);

        sysStatus = MSM_MFS_STATUS_RECORD_NOT_STARTED;
    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Check if end bytes is invalid */
        XI64Set(end, &(pVfileData->vfileMdiEndBytes));

        if(MFSUTIL_IsInvalid64(*end))
        {
            sysStatus = MFS_STORAGE_GetShrecData(dbConId, pVfileData->vfileShrecId, &shrecData);
            XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%d",
                pVfileData->vfileShrecId, dbConId);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                sysStatus = MFSUTIL_GetPhysicalEnd (dbConId, &shrecData, bStoreMdiIndex, NULL, end);
                XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_GetPhysicalEnd failed for shrecID=%#x, dbConId=%d",
                    shrecData.shrecId, dbConId);
            }
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetUnitsFromRefPoint(MSM_REF_POINT refPoint, MSM_UNIT *units)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetUnitsFromRefPoint");

    switch (refPoint)
    {
    case MSM_REF_POINT_VSTART:
    case MSM_REF_POINT_VEND:
    case MSM_REF_POINT_VORIGIN:
    case MSM_REF_POINT_LIVE:
        *units = MSM_UNIT_V_OFFSET;
        break;

    case MSM_REF_POINT_POSITION:
        *units = MSM_UNIT_ABS_POSITION;
        break;
    default:
        status = MSM_MFS_STATUS_INVALID_RELATIVE;
        XDEBUG_ERR2_1("Invalid refPoint param %d", refPoint);
        break;
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetVfileShrecId (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                       MFS_STORAGE_ENTITY_ID              vfileId,
                                       MFS_STORAGE_ENTITY_ID             *pShrecId)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_VFILE_DATA  vfileData;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetVfileShrecId");

    sysStatus = MFS_STORAGE_GetVfileData(dbConId, vfileId, &vfileData);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pShrecId = vfileData.vfileShrecId;
        XDEBUG_TRACE1_3("ShrecId=%#x for Vfile=%#x, dbConId=%d", *pShrecId, vfileId, dbConId);
    }

    else
    {
        XDEBUG_ERR2_3("MFS_STORAGE_GetVfileData failed for vfileId=%#x, dbConId=%d, status=%d",
            vfileId, dbConId, sysStatus);
        *pShrecId = MFS_STORAGE_ENTITY_ID_INVALID;
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_IsShrecRecordStarted (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                            MFS_STORAGE_ENTITY_ID                 shrecId,
                                            XBOOL                                *isStarted)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA      shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_IsShrecRecordStarted");

    sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData for shrecId=%#x, dbConId=%d", shrecId, dbConId);

    if (XI64Equal0(&(shrecData.shrecMdiEndTime)))
    {
        *isStarted = XFALSE;
    }
    else
    {
        *isStarted = XTRUE;
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetShrecIdByShrecLocator (SYSTEMLOCATOR_Handle      shrecLocator,
                                                MFS_STORAGE_ENTITY_ID    *pShrecId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    SYSTEMLOCATOR_Type locator_type = SYSTEMLOCATOR_TYPE_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetShrecIdByShrecLocator");
    XDEBUG_TRACE2_1(" is starting for shrecLoc=%d", shrecLocator);

    sysStatus = SYSTEMLOCATOR_GetType(shrecLocator, &locator_type);
    XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_GetType failed for shrec locator %d", shrecLocator);

    if (!SYSTEM_STATUS_IS_OK(sysStatus) || (SYSTEMLOCATOR_TYPE_SHREC != locator_type))
    {
        sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
        XDEBUG_ERR2_2("wrong loc type for shrec locator=%d type=%d", shrecLocator, locator_type);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = SYSTEMLOCATOR_GetIntegerProperty(shrecLocator, SYSTEMLOCATOR_PROPID_I_ITEM_ID, (uint32_t *)pShrecId);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_TRACE2_2("SYSTEMLOCATOR_GetIntegerProperty returned shrecId=%#x for shrec locator %#x",
                *pShrecId, shrecLocator);
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1("SYSTEMLOCATOR_GetIntegerProperty failed for shrec locator %d",
                shrecLocator);
        }
    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetVfileIdByVfileLocator (SYSTEMLOCATOR_Handle      vfileLocator,
                                                MFS_STORAGE_ENTITY_ID    *pVfileId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    SYSTEMLOCATOR_Type locator_type = SYSTEMLOCATOR_TYPE_INVALID;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetVfileIdByVfileLocator");
    XDEBUG_TRACE1_1(" Starts for vfileLoc=%d", vfileLocator);

    sysStatus = SYSTEMLOCATOR_GetType(vfileLocator, &locator_type);
    XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_GetType failed for Vfile locator %d", vfileLocator);

    if (!SYSTEM_STATUS_IS_OK(sysStatus) || (SYSTEMLOCATOR_TYPE_VFILE != locator_type))
    {
        sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
        XDEBUG_ERR2_2("wrong loc type for Vfile locator=%d type=%d", vfileLocator, locator_type);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = SYSTEMLOCATOR_GetIntegerProperty(vfileLocator, SYSTEMLOCATOR_PROPID_I_ITEM_ID, (uint32_t *)pVfileId);

        if (SYSTEM_STATUS_IS_OK(sysStatus))
        {
            XDEBUG_TRACE1_2("SYSTEMLOCATOR_GetIntegerProperty returned vfileId=%#x for vfile locator %d",
                *pVfileId,
                vfileLocator);
        }
        else
        {
            sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
            XDEBUG_ERR2_1("SYSTEMLOCATOR_GetIntegerProperty failed for vfile locator %d", vfileLocator);
        }

    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetShrecIdByVfileLocator (SYSTEMLOCATOR_Handle      vfileLocator,
                                                MFS_STORAGE_ENTITY_ID    *pShrecId)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_FILE_NAME        vfileName;
    MFS_STORAGE_ENTITY_ID    vfileId, shrecId;


    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetShrecIdByVfileLocator");
    XDEBUG_TRACE1_1(" Starts for vfileLoc=%d", vfileLocator);

    if (SYSTEMLOCATOR_GetStringProperty(vfileLocator,
        SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,
        MFS_LOW_MAX_FILE_NAME,
        (uint8_t *)vfileName) != SYSTEMLOCATOR_STATUS_OK)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1("SYSTEMLOCATOR_GetStringProperty failed for vfile locator %d",
            vfileLocator);
    }
    else
    {
        XDEBUG_TRACE1_2("SYSTEMLOCATOR_GetStringProperty returned vfileName = %s for vfile locator %d",
            vfileName,
            vfileLocator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetIDByName (vfileName, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE, &vfileId, &shrecId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetIDByName for vfile name=%s ", vfileName);

    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pShrecId = shrecId;
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetDbConIdByShrecLocator (SYSTEMLOCATOR_Handle                   shrecLocator,
                                                MFS_STORAGE_DB_CONTEXT_ID            *pDbConId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_FILE_NAME   shrecName;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetDbConIdByShrecLocator");

    if (SYSTEMLOCATOR_GetStringProperty(shrecLocator,
        SYSTEMLOCATOR_PROPID_S_SHARED_RECORD,
        MFS_LOW_MAX_FILE_NAME,
        (uint8_t *)shrecName) != SYSTEMLOCATOR_STATUS_OK)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1("SYSTEMLOCATOR_GetStringProperty failed for shrecLocator %d",
            shrecLocator);
    }
    else
    {
        XDEBUG_TRACE1_2("SYSTEMLOCATOR_GetStringProperty returned shrecName = %s for shrec locator %d",
            shrecName,
            shrecLocator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByName (shrecName, pDbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetDbConIdByName for shrecName=%s ", shrecName);
    }

    return(sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetDbConIdByVfileLocator (SYSTEMLOCATOR_Handle                   vfileLocator,
                                                MFS_STORAGE_DB_CONTEXT_ID            *pDbConId)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_FILE_NAME   vfileName;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetDbConIdByVfileLocator");

    if (SYSTEMLOCATOR_GetStringProperty(vfileLocator,
        SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,
        MFS_LOW_MAX_FILE_NAME,
        (uint8_t *)vfileName) != SYSTEMLOCATOR_STATUS_OK)
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1("SYSTEMLOCATOR_GetStringProperty failed for vfile locator %d",
            vfileLocator);
    }
    else
    {
        XDEBUG_TRACE1_2("SYSTEMLOCATOR_GetStringProperty returned vfileName = %s for vfile locator %d",
            vfileName,
            vfileLocator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByName (vfileName, pDbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_GetDbConIdByName for vfileName=%s ", vfileName);
    }

    return(sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_CreateShrecLocator(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                         MFS_STORAGE_ENTITY_ID        shrecId,
                                         SYSTEMLOCATOR_Handle       *pShrecLocator)

{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    MFS_LOW_FILE_NAME   shrecName;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_CreateShrecLocator");

    status = MFSUTIL_CreateEntityName(dbConId, shrecId, shrecId,
        MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, shrecName);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL,SYSTEMLOCATOR_TYPE_SHREC,
            pShrecLocator) != SYSTEMLOCATOR_STATUS_OK)
        {
            XDEBUG_ERR1_0("failed to create a shrec locator");
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* store the shrec name in the shrec locator. */
        if (SYSTEMLOCATOR_SetStringProperty(*pShrecLocator,
            SYSTEMLOCATOR_PROPID_S_SHARED_RECORD, (uint8_t *)shrecName)!= SYSTEMLOCATOR_STATUS_OK)
        {
            XDEBUG_ERR1_2(" failed to set the name = %s in the shrec locator = %d",
                shrecName, *pShrecLocator);
            status = MSM_MFS_STATUS_ERROR;
        }
    }
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* store the shrec id in the shrec locator. */
        if (SYSTEMLOCATOR_SetIntegerProperty(*pShrecLocator,
            SYSTEMLOCATOR_PROPID_I_ITEM_ID, (uint32_t)shrecId) != SYSTEMLOCATOR_STATUS_OK)
        {
            XDEBUG_ERR1_2(" failed to set the id = %#x in the shrec locator = %d",
                shrecId, *pShrecLocator);
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    return status;
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_CreateVfileLocator(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                         MFS_STORAGE_ENTITY_ID        vfileId,
                                         MFS_STORAGE_ENTITY_ID        shrecId,
                                         SYSTEMLOCATOR_Handle       *pVfileLocator)
{
    SYSTEM_STATUS        sysStatus = MSM_MFS_STATUS_OK;
    MFS_LOW_FILE_NAME   vfileName;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_CreateVfileLocator");

    sysStatus = MFSUTIL_CreateEntityName(dbConId, vfileId, shrecId,
                                         MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
                                         vfileName);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_CreateEntityName failed for vfileID=%#x", vfileId);


    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL,
            SYSTEMLOCATOR_TYPE_VFILE,
            pVfileLocator) != SYSTEMLOCATOR_STATUS_OK)
        {
            XDEBUG_ERR1_0(" failed to create the vfile locator");
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_1(" vfile locator created, locator handle=%d",
            *pVfileLocator);

        /* store the vfile name in the system locator */
        if (SYSTEMLOCATOR_SetStringProperty(*pVfileLocator,
            SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE,
            (uint8_t *)vfileName)!= SYSTEMLOCATOR_STATUS_OK)
        {
            XDEBUG_ERR1_2(" failed to set the name = %s in the vfile locator = %d",
                vfileName, *pVfileLocator);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2(" succeeded to set the name = %s in the vfile locator = %d",
            vfileName, *pVfileLocator);

        if (SYSTEMLOCATOR_SetIntegerProperty(*pVfileLocator,
                                             SYSTEMLOCATOR_PROPID_I_ITEM_ID,
                                             (uint32_t)vfileId)!= SYSTEMLOCATOR_STATUS_OK)
        {
            XDEBUG_ERR1_2(" failed to set the name = %s in the vfile locator = %d",
                vfileName,
                *pVfileLocator);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_IsDirExist (const XCHAR  *pDirPath,
                                  XBOOL  *pDirExist)
{
    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    Nboolean                 b_dir = 0;
    XTVFSSTATUS              fs_stat = XTVFS_SUCCEED;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_IsDirExist");

    XDEBUG_TRACE1_1(" pDirPath = %s", pDirPath);

    *pDirExist = XTRUE;

    /* first of all, check that the directory of the shrec exists. */
    fs_stat = XTVFS_IsDir((char*)pDirPath, &b_dir);
    if((fs_stat != XTVFS_SUCCEED))
    {
        XDEBUG_TRACE1_1(" XTVFS_IsDir failed for path %s, so the directory doesn't exist !", pDirPath);
        *pDirExist = XFALSE;
    }
    else
    {
        if(b_dir == 0)
        {
            XDEBUG_ERR2_1(" %s exists but isn't a directory !", pDirPath);
            *pDirExist = XFALSE;
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_MakeDir (const XCHAR  *pDirPath)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    XTVFSSTATUS   fsStatus = XTVFS_SUCCEED;
    XBOOL         bDirExist = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_MakeDir");
    XDEBUG_TRACE1_1("dir path: %s", pDirPath);

  /* create the directory of the shrec */
    if (XTVFS_MkDir((char*)pDirPath) == XTVFS_SUCCEED)
    {
        XDEBUG_TRACE2_1("Succeeded to create the directory with path: %s",pDirPath);
    }
    else
    {
        /* check if it failed because that the directory already exists.
           It can occur if after a power failure, the DB was lost. In this case,
           delete the directory and try to create it again.
        */
        sysStatus = MFSUTIL_IsDirExist ((XCHAR *)pDirPath,
                                    &bDirExist);
        XDEBUG_IF_ERROR_1(sysStatus, " MFSUTIL_IsDirExist failed for path %s !",
                    pDirPath);

        if(bDirExist == XTRUE)
        {
            XDEBUG_WARN1_1("dir %s already exists, remove it and create the new one.", pDirPath);

            if ((fsStatus = XTVFS_RmDir((char*)pDirPath)) != XTVFS_SUCCEED)
            {
                XDEBUG_ERR2_2("failed to remove dir %s, status=%d", pDirPath, fsStatus);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
            else
            {
                if (XTVFS_MkDir((char*)pDirPath) == XTVFS_SUCCEED)
                {
                    XDEBUG_TRACE1_1("Succeeded to create the directory with path: %s",pDirPath);
                }
                else
                {
                    XDEBUG_ERR1_1("Failed to create the directory with path: %s even after remove it", pDirPath);
                    sysStatus = MSM_MFS_STATUS_CAN_NOT_CREATE_SHREC;
                }
            }
        }

        else
        {
            XDEBUG_ERR1_1("Failed to create the directory with path: %s", pDirPath);
            sysStatus = MSM_MFS_STATUS_CAN_NOT_CREATE_SHREC;
        }
    }

    return (sysStatus);
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetStreamNameInDir (const XCHAR            *pDirPath,
                                          MFS_LOW_FILE_NAME     strName)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    XTVFSSTATUS              xtvfsStatus = XTVFS_SUCCEED;
    xtvfsStatusObject        statobj;
    char                     streamPath[MFS_LOW_MAX_PATH_SIZE];
    XBOOL                    strFileFound = XFALSE;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_FindStreamFileInDir");
    XDEBUG_TRACE1_1(" pDirPath = %s", pDirPath);

    if( (pDirPath == NULL) || (strName == NULL) )
    {
        XDEBUG_WARN1_0("null pointer !");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }
    else
    {
        /* Can we assume that the dir path comes without / at the end ???? */
        (void)snprintf(streamPath, MFS_LOW_MAX_FILE_NAME, "%s/*.str", pDirPath);

        xtvfsStatus = XTVFS_GFirst( &statobj, streamPath);

        while(xtvfsStatus == XTVFS_SUCCEED)
        {
            XDEBUG_TRACE1_2("FileName=%s, longName=%s", statobj.filename, statobj.lfname);

            if (strFileFound == XTRUE)
            {
                XDEBUG_ERR1_1(" more than one stream file in dir %s", pDirPath);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }
            else
            {
                strFileFound = XTRUE;

                *strName = '\0'; /* Put a null at the start of the string and then we can use strncat. */
                (void) strncat((char *)strName, statobj.lfname, sizeof(MFS_LOW_FILE_NAME) -1U);
            }

            xtvfsStatus = XTVFS_GNext(&statobj);
        }
        xtvfsStatus = XTVFS_GDone(&statobj);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus) && (strFileFound == XFALSE))
    {
        XDEBUG_ERR1_1(" no stream file found in dir %s", pDirPath);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return (sysStatus);

}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_BuildDirPath (MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                    const XCHAR                    *pPartition,
                                    const XCHAR                    *pDirName,
                                    XCHAR                        *pDirPath)
{
    SYSTEM_STATUS                sysStatus = MSM_MFS_STATUS_OK;
    SYSTEMCOMMON_DEVICE_HANDLE    deviceHandle;
    MFS_LOW_FILE_PATH           mountPointStr;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_BuildDirPath");
    XDEBUG_TRACE1_3(" dbConId=%d, partition=%s, dirName=%s", dbConId, pPartition, pDirName);

    //sysStatus = MFS_DISKMAN_GetDeviceHandleByDbConId(dbConId, &deviceHandle);

    /*if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetPartitionRootDir(deviceHandle, (XCHAR*)pPartition, mountPointStr);
    }*/

    memcpy(mountPointStr, "A:", sizeof(MFS_LOW_FILE_PATH ));

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* add slash at the end of the returned path from the PDM.
           The direction of the slash depends on the platform and so
           we should know which slash should be added '/' or '\'.
        */

        mountPointStr[sizeof(mountPointStr) - 1U] = '\0'; /* mountPountStr may not be NULL terminated. */

#if 0
        sysStatus = MFSUTILS_CheckAddSlash((char *)mountPointStr, sizeof(mountPointStr));
#endif

        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTILS_CheckAddSlash failed for mountPointStr=%s", mountPointStr);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus)) /* append dir to mount point */
    {
        sprintf((char *)pDirPath, "%s\\%s", mountPointStr, pDirName);

        XDEBUG_TRACE1_1(" returned dirPath=%s", pDirPath);
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_BuildDBPath (    const XCHAR                    *pPartition,
                                    const XCHAR                    *pDirName,
                                    const XCHAR                    *pStreamName,
                                    XCHAR                        *pDBPath)
{
    SYSTEM_STATUS    sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_BuildDBPath");
    XDEBUG_TRACE1_3(" partition=%s, dirName=%s, streamName=%s", pPartition, pDirName, pStreamName);

    /* the path which is store in the shrec table is build as follow:
       "partiton:dirName:streamName"
     */
    sprintf((char *)pDBPath, "%s%c%s%c%s", pPartition, MFS_UTIL_STR_SEPARATOR, pDirName, MFS_UTIL_STR_SEPARATOR, pStreamName);
    XDEBUG_TRACE1_1(" DB path = %s", pDBPath);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_BreakDBPath (const XCHAR                *pDBPath,
                                   XCHAR                    *pPartition,
                                   XCHAR                    *pDirName,
                                   XCHAR                    *pStreamName)
{
    SYSTEM_STATUS    sysStatus = MSM_MFS_STATUS_OK;
    unsigned int  dbPathLen, partitionLen, dirLen, streamLen;
    unsigned int  i, separatorCount;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_BreakDBPath");

    dbPathLen = strlen((char *)pDBPath);
    partitionLen = 0U;
    dirLen = 0U;
    streamLen = 0U;
    separatorCount = 0U;

    for(i=0U; ((i < dbPathLen) && SYSTEM_STATUS_IS_OK(sysStatus)); i++)
    {
        if (MFS_UTIL_STR_SEPARATOR == (char)pDBPath[i])
        {
            if(separatorCount == 0U)
            {
                partitionLen = i;
            }
            else if (separatorCount == 1U)
            {
                /* take into account the separator which comes between
                   the partition and the dir name
                 */
                dirLen = i - (partitionLen + 1U);
            }
            else
            {
                XDEBUG_ERR2_1(" there should be only 2 separator characteres: dbPath=%s", pDBPath);
                sysStatus = MSM_MFS_STATUS_ERROR;
            }

            separatorCount++;
        }

        if ((i == (dbPathLen-1U)) && (separatorCount == 2U))
        {
            /* take into account the separator charactere which comes
               after the partition and after the dir name
             */
            streamLen = dbPathLen - ((partitionLen+1U) + (dirLen+1U));
        }
    }
    if((i == dbPathLen) && (separatorCount == 2U))
    {
        char* dirNamePos = (char*)pDBPath + partitionLen + 1;
        char* streamNamePos = (char*)pDBPath + partitionLen + dirLen + 2;

        strncpy((char *)pPartition, (const char *)pDBPath, partitionLen);
        *(pPartition + partitionLen) = '\0';

        strncpy((char *)pDirName, (const char *)dirNamePos, dirLen);
        *(pDirName + dirLen) = '\0';

        strncpy((char *)pStreamName, (const char *)(streamNamePos), streamLen);
        *(pStreamName + streamLen) = '\0';

        XDEBUG_TRACE1_4(" DB path=%s: partition=%s, dirName=%s, streamName=%s",
            pDBPath, pPartition, pDirName, pStreamName);
    }
    else
    {
        XDEBUG_ERR2_1(" wrong dbPath: dbPath=%s", pDBPath);
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetPfileDirByShrecId (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                            MFS_STORAGE_ENTITY_ID                 shrecId,
                                            MFS_LOW_FILE_PATH                     dir_path)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA      shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetPfileDirByShrecId");
    XDEBUG_TRACE1_2("start shrecId=%#x, dbConId=%d", shrecId, dbConId);

    sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%d",
        shrecId, dbConId);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDirPathFromDBPath(dbConId, (const XCHAR  *)shrecData.pfilePath, (XCHAR*)dir_path);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDirPathFromDBPath failed for path=%s",
            shrecData.pfilePath);
    }
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Full path=%s, dir_path=%s",shrecData.pfilePath, dir_path );
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetPfileStreamFileByShrecId (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                                   MFS_STORAGE_ENTITY_ID                 shrecId,
                                                   MFS_LOW_FILE_PATH                     filePath)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA      shrecData;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetPfileStreamFileByShrecId");
    XDEBUG_TRACE1_2("start shrecId=%#x, dbConId=%d", shrecId, dbConId);


    sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);

    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrec=%#x, dbConId=%d",
        shrecId, dbConId);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_GetFullPathFromDBPath (dbConId, (const XCHAR *)shrecData.pfilePath,
                                                    sizeof(MFS_LOW_FILE_PATH), filePath);

        XDEBUG_IF_ERROR_3(sysStatus, " MFSUTIL_GetFullPathFromDBPath failed. dbConId=%d, shrecId=%#x, dbPath=%s",
             dbConId, shrecId, shrecData.pfilePath);
    }
    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetDirPathFromDBPath (MFS_STORAGE_DB_CONTEXT_ID    dbConId,
                                            const XCHAR                    *pDBpath,
                                            XCHAR                        *pDirPath)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;

    static uint8_t                    partition[MFS_LOW_MAX_PATH_SIZE];
    char                            dirName[MFS_LOW_MAX_FILE_NAME];
    char                            streamName[MFS_LOW_MAX_FILE_NAME];

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetDirPathFromDBPath");
    XDEBUG_TRACE1_1(" dbPath = %s", pDBpath);

    sysStatus = MFSUTIL_BreakDBPath (pDBpath, (XCHAR *)partition, (XCHAR *)dirName, (XCHAR *)streamName);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_BreakDBPath failed, dbPath=%s", pDBpath);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_BuildDirPath (dbConId, (const XCHAR *)partition, (XCHAR *)dirName, (XCHAR *)pDirPath);
        XDEBUG_IF_ERROR_3(sysStatus, "MFSUTIL_BuildDirPath failed, dbConId=%d, partition=%s, dirName=%s",
            dbConId, partition, dirName);
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetDirPathFromFullPath (const XCHAR  *pFullPath,
                                              XCHAR        *pDirPath)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                       bFoundSlash = XFALSE;
    int                         i;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetDirPathFromFullPath");
    XDEBUG_TRACE1_1(" is starting for path = %s ...", pFullPath);

    strcpy((char *)pDirPath,(const char *)pFullPath);

    /* truncate the stream file from the path
       the full path is: /mountPoint/dir/streamFile
    */
    i = (int)strlen((char*)pDirPath) - 1;
    while((i >= 0) && (bFoundSlash == XFALSE))
    {
        /* Looking for / or \ */
        if (   (pDirPath[i] == '\\')
            || (pDirPath[i] == '/'))
        {
            bFoundSlash = XTRUE;
        }
        else
        {
            i--;
        }
    }
    if(bFoundSlash == XTRUE)
    {
        pDirPath[i] = '\0';
        XDEBUG_TRACE2_1(" succeeded (dir path=%s)",
            pDirPath);
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_ERROR;
        XDEBUG_ERR2_1(" failed: dir path from full path=%s",
            pFullPath);
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetFullPathFromDBPath (MFS_STORAGE_DB_CONTEXT_ID   dbConId,
                                             const XCHAR                *pDBpath,
                                             unsigned int                fullPathLen,
                                             XCHAR                        *pFullPath)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;

    static uint8_t                    partition[MFS_LOW_MAX_PATH_SIZE];
    char                            dirName[MFS_LOW_MAX_FILE_NAME];
    char                            streamName[MFS_LOW_MAX_FILE_NAME];

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetDirPathFromDBPath");
    XDEBUG_TRACE1_1(" dbPath = %s", pDBpath);

    sysStatus = MFSUTIL_BreakDBPath ((const XCHAR *)pDBpath, (XCHAR *)partition, (XCHAR *)dirName, (XCHAR *)streamName);
    XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_BreakDBPath failed, dbPath=%s", pDBpath);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_BuildDirPath (dbConId, (const XCHAR *)partition, (XCHAR *)dirName, (XCHAR *)pFullPath);
        XDEBUG_IF_ERROR_3(sysStatus, "MFSUTIL_BuildDirPath failed, dbConId=%d, partition=%s, dirName=%s",
            dbConId, partition, dirName);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTILS_CheckAddSlash((char*)pFullPath, fullPathLen);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTILS_CheckAddSlash failed, fullPath=%s",
            pFullPath);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        strcat((char*)pFullPath, streamName);
        XDEBUG_TRACE1_1(" fullPath = %s", pFullPath);
    }

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_CreateEntityName (MFS_STORAGE_DB_CONTEXT_ID        dbConId,
                                        MFS_STORAGE_ENTITY_ID           entityId,
                                        MFS_STORAGE_ENTITY_ID           entityShrecId,
                                        MSM_MFS_INTERNAL_ENTITY_TYPE    entityType,
                                        MFS_LOW_FILE_NAME               entityName)
{
    SYSTEM_STATUS        sysStatus = MSM_MFS_STATUS_OK;
    MFS_DISK_UID        mfsDiskUId;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_CreateEntityName");
    XDEBUG_TRACE1_3("Starts: ID=%#x, shrecID=%#x, type=%d", entityId, entityShrecId, entityType);

    sysStatus = MFS_DISKMAN_GetDiskUIdByDBConId(dbConId, mfsDiskUId);
    XDEBUG_IF_ERROR_1(sysStatus, "MFS_DISKMAN_GetDiskUIdByDBConId failed dbConId=%d", dbConId);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* the shrec name is "s"+string of shrecId+":"+mfsDiskUid */
        switch (entityType)
        {
        case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
            {
                if (MFS_UTIL_ENTITY_NAME_FORMAT_TYPE_1ST == f_entityNameFormatType) /* without disk UID */
                {
                    (void)snprintf((char*)entityName, MFS_LOW_MAX_FILE_NAME, "%c%u",
                        MFS_UTIL_SHREC_PREFIX, (unsigned int)entityId);
                }
                else /* latest version */
                {
                    (void)snprintf((char*)entityName, MFS_LOW_MAX_FILE_NAME, "%c%u%c%s",
                        MFS_UTIL_SHREC_PREFIX, (unsigned int)entityId,
                        MFS_UTIL_STR_SEPARATOR, mfsDiskUId);
                }

                break;
            }

        /* the vfile name is "v"+string of vfileID+"s"+string of shrecId+":"+mfsDiskUid */
        case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
            {
                if (MFS_UTIL_ENTITY_NAME_FORMAT_TYPE_1ST == f_entityNameFormatType) /* without disk UID */
                {
                    (void)snprintf((char*)entityName, MFS_LOW_MAX_FILE_NAME, "%c%u%c%u",
                        MFS_UTIL_VFILE_PREFIX, (unsigned int)entityId,
                        MFS_UTIL_SHREC_PREFIX, (unsigned int)entityShrecId);
                }
                else /* latest version */
                {
                    (void)snprintf((char*)entityName, MFS_LOW_MAX_FILE_NAME, "%c%u%c%u%c%s",
                        MFS_UTIL_VFILE_PREFIX, (unsigned int)entityId,
                        MFS_UTIL_SHREC_PREFIX, (unsigned int)entityShrecId,
                        MFS_UTIL_STR_SEPARATOR, mfsDiskUId);
                }

                break;
            }

        default:
            {
                XDEBUG_ERR2_1(" wrong entity type: %d", entityType);
                sysStatus = MSM_MFS_STATUS_ERROR;
                break;
            }
        }
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_1(" succeeded: %s", (char*)entityName);
    }

    return sysStatus;

}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetFileTypeByName (const MFS_LOW_FILE_NAME  entityName,
                                         MFS_LOW_FILE_TYPE       *pFileType)
{
    SYSTEM_STATUS           sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetFileTypeByName");

    switch ((char)entityName[0])
    {
    case MFS_UTIL_SHREC_PREFIX:
        *pFileType = MFS_LOW_FILE_TYPE_SHREC;
        break;

    case MFS_UTIL_VFILE_PREFIX:
        *pFileType = MFS_LOW_FILE_TYPE_VFILE;
        break;

    default:
        *pFileType = MFS_LOW_FILE_TYPE_DATA;
        break;
    }


    XDEBUG_TRACE1_2("name=%s, fileType=%d", entityName, *pFileType);

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetIDByName (const MFS_LOW_FILE_NAME         entityName,
                                   MSM_MFS_INTERNAL_ENTITY_TYPE    entityType,
                                   MFS_STORAGE_ENTITY_ID          *pEntityId,
                                   MFS_STORAGE_ENTITY_ID          *pShrecId)
{
    SYSTEM_STATUS    sysStatus = MSM_MFS_STATUS_ERROR;
    const char      *shrecPos = NULL;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetIDByName");

    XDEBUG_TRACE2_2("name=%s, type=%d", entityName, entityType);

    switch (entityType)
    {
    case MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC:
        {
            if (MFS_UTIL_SHREC_PREFIX != (char)entityName[0])
            {
                XDEBUG_ERR2_2(" entity type doesn't match the name: type=%d, name=%s", entityType, entityName);
            }
            else
            {
                /* the shrec name is 's' + shrecID + ':' + diskUid.   Note that disk uid may be missing for the locator from old versions
                So after the shrec prefix, the shrec ID is until the ':' or until \0 */

                *pEntityId = (MFS_STORAGE_ENTITY_ID)strtoul((char*)&entityName[1], NULL, 10);
                *pShrecId = *pEntityId;

                sysStatus = MSM_MFS_STATUS_OK;
            }

            break;
        }

    case MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE:
        {
            if (MFS_UTIL_VFILE_PREFIX != (char)entityName[0])
            {
                XDEBUG_ERR2_2(" entity type doesn't match the name: type=%d, name=%s",entityType, entityName);
            }
            /* vfile name is 'v' + vfileID + 's' + shrecID + ':' + diskUid.   Note that diskUid may be missing for old locators
            so first of all, find the vfile id: calculate its length
            by searching until the shrec prefix. after that find the shec id which
            is until the ':' which indicates the beginning of the diskUid string.
            */
            else
            {
                shrecPos = strchr((char*)entityName, MFS_UTIL_SHREC_PREFIX);
                if (shrecPos == NULL)
                {
                    XDEBUG_ERR2_1("Cannot find shrec prefix in vfile entity name %s", entityName);
                }
                else
                {
                    *pEntityId = (MFS_STORAGE_ENTITY_ID)strtoul((char*)&entityName[1], NULL, 10);
                    *pShrecId = (MFS_STORAGE_ENTITY_ID)strtoul((char*)&shrecPos[1], NULL, 10);

                    sysStatus = MSM_MFS_STATUS_OK;
                }
            }
            break;
        }

    default:
        XDEBUG_ERR2_1("Invalid entity type: entityType=%d", entityType);
        break;
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetDbConIdByName (const MFS_LOW_FILE_NAME   entityName,
                                          MFS_STORAGE_DB_CONTEXT_ID *dbConId)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;
    MFS_DISK_UID    mfsDiskUid;
    const char      *pos;
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetDbConIdByName");

    /* the name is sId:diskUid for a shrec name or vIdsId:diskUid for a vfile name */
    pos = strchr((char*)entityName, MFS_UTIL_STR_SEPARATOR);

    //megha: commenting below; only primary db id to be returned
    /*if (NULL != pos)
    {
        memset(mfsDiskUid, 0, sizeof(mfsDiskUid));
        strncpy((char *)mfsDiskUid, pos+1, sizeof(mfsDiskUid)-1U);

        sysStatus = MFS_DISKMAN_GetDBConIdByDiskUId(mfsDiskUid, dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, " MFS_DISKMAN_GetDBConIdByDiskUId failed entityName=%s", entityName);
    }
    else*/
    {
        *dbConId = 0;
        XDEBUG_TRACE1_1("UID prefix : not found in entityName:%s, returning primary dbConId", entityName);
    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetPhysicalEnd (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                      const MFS_STORAGE_SHREC_DATA         *pShrecData,
                                      XBOOL                                 bStoreMdiIndex,
                                      XI64                                 *pEndTime,
                                      XI64                                 *pEndOffset)
{
    SYSTEM_STATUS                       sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                               bIsInvalid64 = XFALSE;
    XBOOL                                bReqTime = XFALSE;
    /* It contains the MDI position in time (msec) and byte */
    MFS_LOW_POSITION                    mdiRecCurPos;
#ifdef MFS_XDEBUG
    MFS_HEX64                           buff1, buff2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetPhysicalEnd");
    XDEBUG_TRACE1_2(" dbConId=%d, shrecId=%#x", dbConId, pShrecData->shrecId);

    if (pEndTime != NULL)
    {
        /* in use if it is needed to call
          MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition
         */
        bReqTime = XTRUE;
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        bIsInvalid64 = MFSUTIL_IsInvalid64(pShrecData->shrecMdiEndTime);

        /* if shrec end = invalid, it means that the shrec is recording.
        So, take the end from the actual MDI record position.
        */
        if (bIsInvalid64 == XTRUE)
        {
            sysStatus = MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition(dbConId, pShrecData,
                                                                     bStoreMdiIndex,
                                                                     &mdiRecCurPos,
                                                                     bReqTime);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                XDEBUG_TRACE1_3(" actual MDI position: time = %s(msec), offset=%s(bytes), bStoreMdiIndex=%d",
                    MFS_UTIL_XI64ToChar(&mdiRecCurPos.time64, buff1),
                    MFS_UTIL_XI64ToChar(&mdiRecCurPos.offset, buff2),
                    bStoreMdiIndex);

                if (pEndTime != NULL)
                {
                    *pEndTime   = mdiRecCurPos.time64;
                }
                if (pEndOffset != NULL)
                {
                    *pEndOffset = mdiRecCurPos.offset;
                }
            }
        }
        else /* If shrec end != invalid, it means that the shrec doesn't record currently  */
        {
            if (pEndTime != NULL)
            {
                *pEndTime = pShrecData->shrecMdiEndTime;
            }
            if (pEndOffset != NULL)
            {
                *pEndOffset = pShrecData->shrecMdiEndBytes;
            }
        }
    }

    return (sysStatus);
}

SYSTEM_STATUS  MFSUTIL_SetVfileStart (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                      MFS_STORAGE_ENTITY_ID                 vfileId,
                                      const XI64                        *startTime,
                                      const XI64                        *startByte)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    MFS_STORAGE_PROP_DATA           aPropData[2];
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff1, buff2;
#endif
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_SetVfileStart");

    XDEBUG_TRACE1_3("vfileId=%#x, startTime=%s, startByte=%s",
        vfileId,
        MFS_UTIL_XI64ToChar(startTime, buff1),
        MFS_UTIL_XI64ToChar(startByte, buff2));

    aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_VFILE_MDI_START_TIME;
    aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XI64;
    XI64Set(&aPropData[0].propValue.xi64Val, startTime);

    aPropData[1].propId = (XUSHORT)MFS_STORAGE_PROP_VFILE_MDI_START_BYTES;
    aPropData[1].propType = MFS_STORAGE_PROPERTY_TYPE_XI64;
    XI64Set(&aPropData[1].propValue.xi64Val, startByte);

    status = MFS_STORAGE_SetProperties(dbConId, vfileId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE, aPropData, 2);

    XDEBUG_IF_ERROR_4(status, "failed to set vstart for vfileID=%#x, dbConId=%d to time=%s, byte=%s",
        vfileId,
        dbConId,
        MFS_UTIL_XI64ToChar(startTime, buff1),
        MFS_UTIL_XI64ToChar(startByte, buff2));

    return status;
}

SYSTEM_STATUS  MFSUTIL_SetVfileEnd (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                    MFS_STORAGE_ENTITY_ID                 vfileId,
                                    const XI64                            *endTime,
                                    const XI64                            *endByte)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    MFS_STORAGE_PROP_DATA           aPropData[2];
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff1, buff2;
#endif
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_SetVfileEnd");

    XDEBUG_TRACE1_4("vfileId=%#x, dbConId=%d, endTime=%s, endByte=%s",
        vfileId, dbConId,
        MFS_UTIL_XI64ToChar(endTime, buff1),
        MFS_UTIL_XI64ToChar(endByte, buff2));

    aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_VFILE_MDI_END_TIME;
    aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XI64;
    XI64Set(&aPropData[0].propValue.xi64Val, endTime);

    aPropData[1].propId = (XUSHORT)MFS_STORAGE_PROP_VFILE_MDI_END_BYTES;
    aPropData[1].propType = MFS_STORAGE_PROPERTY_TYPE_XI64;
    XI64Set(&aPropData[1].propValue.xi64Val, endByte);

    status = MFS_STORAGE_SetProperties(dbConId, vfileId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE, aPropData, 2);

    XDEBUG_IF_ERROR_4(status, "failed to set vend for vfileID=%#x, dbConId=%d to time=%s, byte=%s",
        vfileId, dbConId,
        MFS_UTIL_XI64ToChar(endTime, buff1),
        MFS_UTIL_XI64ToChar(endByte, buff2));

    return status;
}

SYSTEM_STATUS  MFSUTIL_SetShrecEnd (MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                    MFS_STORAGE_ENTITY_ID                 shrecId,
                                    const XI64                            *endTime,
                                    const XI64                            *endByte)
{
    SYSTEM_STATUS              status  = MSM_MFS_STATUS_OK;
    MFS_STORAGE_PROP_DATA      aPropData[2];
#ifdef MFS_XDEBUG
    MFS_HEX64                  buff1, buff2;
#endif
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_SetShrecEnd");

    XDEBUG_TRACE1_4("shrecId=%#x,dbConId=%d, endTime=%s, endByte=%s",
        shrecId, dbConId,
        MFS_UTIL_XI64ToChar(endTime, buff1),
        MFS_UTIL_XI64ToChar(endByte, buff2));

    aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_SHREC_MDI_END_TIME;
    aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XI64;
    XI64Set(&aPropData[0].propValue.xi64Val, endTime);

    aPropData[1].propId = (XUSHORT)MFS_STORAGE_PROP_SHREC_MDI_END_BYTES;
    aPropData[1].propType = MFS_STORAGE_PROPERTY_TYPE_XI64;
    XI64Set(&aPropData[1].propValue.xi64Val, endByte);

    status = MFS_STORAGE_SetProperties(dbConId, shrecId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, aPropData, 2);

    XDEBUG_IF_ERROR_4(status, "failed to set end for shrecID=%#x, dbConId=%d to time=%s, byte=%s",
        shrecId, dbConId,
        MFS_UTIL_XI64ToChar(endTime, buff1),
        MFS_UTIL_XI64ToChar(endByte, buff2));

    return status;
}

SYSTEM_STATUS  MFSUTIL_SetShrecStatus (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                       MFS_STORAGE_ENTITY_ID                shrecId,
                                       MFS_STORAGE_ENTITY_STATUS            shrecStatus)
{
    SYSTEM_STATUS              status  = MSM_MFS_STATUS_OK;
    MFS_STORAGE_PROP_DATA      aPropData[1];
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_SetShrecStatus");

    XDEBUG_TRACE1_3("shrecId=%#x, dbConId=%d, shrecStatus=%d", shrecId, dbConId, shrecStatus);

    aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_SHREC_STATUS;
    aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XULONG;
    aPropData[0].propValue.xulongVal = (XULONG)shrecStatus;

    status = MFS_STORAGE_SetProperties(dbConId, shrecId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, aPropData, 1);

    XDEBUG_IF_ERROR_3(status, "failed to set shrecStatus for shrecID=%#x, dbConId=%d to status=%d",
        shrecId, dbConId, shrecStatus);

    return status;
}

SYSTEM_STATUS  MFSUTIL_SetShrecGCNeeded (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                         MFS_STORAGE_ENTITY_ID                shrecId,
                                         XBOOL                                isGCCheckNeeded)
{
    SYSTEM_STATUS              status  = MSM_MFS_STATUS_OK;
    MFS_STORAGE_PROP_DATA      aPropData[1];
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_SetShrecGCNeeded");

    XDEBUG_TRACE1_3("shrecId=%#x, dbConId=%d, isGcNeeded=%d",
        shrecId, dbConId, isGCCheckNeeded);

    aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_SHREC_IS_GC_NEEDED;
    aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XULONG;
    aPropData[0].propValue.xulongVal = (XULONG)isGCCheckNeeded;

    status = MFS_STORAGE_SetProperties(dbConId, shrecId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, aPropData, 1);

    XDEBUG_IF_ERROR_3(status, "failed to set isGCNeeded for shrecID=%#x, dbConId=%d to value=%d",
        shrecId, dbConId, isGCCheckNeeded);

    return status;
}


SYSTEM_STATUS  MFSUTIL_SetShrecAcqStatus (MFS_STORAGE_DB_CONTEXT_ID            dbConId,
                                          MFS_STORAGE_ENTITY_ID                shrecId,
                                          MSM_MFS_ACQ_STATUS                acqStatus)
{
    SYSTEM_STATUS              status  = MSM_MFS_STATUS_OK;
    MFS_STORAGE_PROP_DATA      aPropData[1];
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_SetShrecAcqStatus");

    XDEBUG_TRACE1_3("shrecId=%#x, dbConId=%d, acqStatus=%d", shrecId, dbConId, acqStatus);

    aPropData[0].propId = (XUSHORT)MFS_STORAGE_PROP_SHREC_ACQ_STATUS;
    aPropData[0].propType = MFS_STORAGE_PROPERTY_TYPE_XULONG;
    aPropData[0].propValue.xulongVal = (XULONG)acqStatus;

    status = MFS_STORAGE_SetProperties(dbConId, shrecId, MSM_MFS_INTERNAL_ENTITY_TYPE_SHREC, aPropData, 1);

    XDEBUG_IF_ERROR_3(status, "failed to set shrecAcqStatus for shrecID=%#x, dbConId=%d to acqStatus=%d",
        shrecId, dbConId, acqStatus);

    return status;
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_AllocateShrecSegmentsArray (MFS_STORAGE_DB_CONTEXT_ID               dbConId,
                                                  MFS_STORAGE_ENTITY_ID                shrecId,
                                                  MFS_STORAGE_SHREC_SEGMENT_DATA     **ppShrecSegData,
                                                  int                                 *pNumSegs,
                                                  XBOOL                               *pbuffAllocated)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_AllocateShrecSegmentsArray");
    XDEBUG_TRACE2_2(" shrecId=%#x, dbConId=%d", shrecId, dbConId);

    *pbuffAllocated  = XFALSE;
    *pNumSegs = 0;

    /* Get the information about all segs (sorted by start time) */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetSegmentsOfShrecOrderedByTime(dbConId, shrecId, 0, NULL, pNumSegs, ppShrecSegData, pbuffAllocated);

        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetSegmentsOfShrecOrderedByTime failed for shrecId=%#x, dbConId=%d",
                        shrecId, dbConId);
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_CheckPositionTimeInShrecSegments(int                                   numSegs,
                                                       const MFS_STORAGE_SHREC_SEGMENT_DATA    *pShrecSegData,
                                                       XI64                                  positionTime,
                                                       XBOOL                                *pIsGc,
                                                       int                                  *pSegmentIndex)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;
    XBOOL          bFound;
    int            i;
#ifdef MFS_XDEBUG
    MFS_HEX64                           buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_CheckPositionTimeInShrecSegments");
    XDEBUG_TRACE2_1(" starts for position=%s",
            MFS_UTIL_XI64ToChar(&positionTime, buff));

    i=0;
    bFound = XFALSE;

    if (pIsGc == NULL)
    {
        XDEBUG_ERR2_0(" pIsGc is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (pSegmentIndex == NULL)
    {
        XDEBUG_ERR2_0(" pSegmentIndex is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        while ((i<numSegs) && (bFound == XFALSE))
        {
            if (XI64GR(&(pShrecSegData[i].segStartTime), &positionTime))
            {
                bFound = XTRUE;
                *pSegmentIndex = i;
                *pIsGc = XTRUE;
            }
            else if (XI64GE(&(pShrecSegData[i].segEndTime), &positionTime))
            {
                bFound = XTRUE;
                *pSegmentIndex = i;
                *pIsGc = XFALSE;
            }
            else
            {
                i++;
            }
        }

        if (bFound == XFALSE)
        {
            XDEBUG_ERR2_1(" failed for position=%s",
                MFS_UTIL_XI64ToChar(&positionTime, buff));
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_CheckPositionBytesInShrecSegments(int                                   numSegs,
                                                        const MFS_STORAGE_SHREC_SEGMENT_DATA *pShrecSegData,
                                                        XI64                                  positionBytes,
                                                        XBOOL                                 *pIsGc,
                                                        int                                   *pSegmentIndex)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;
    XBOOL          bFound = XFALSE;
    XBOOL          isGc = XFALSE;
    int            segIndex=0;
    int            i=0;
#ifdef MFS_XDEBUG
    MFS_HEX64      buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_CheckPositionBytesInShrecSegments");
    XDEBUG_TRACE2_1(" starts for position=%s",
            MFS_UTIL_XI64ToChar(&positionBytes, buff));

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        while ((i<numSegs) && (bFound == XFALSE))
        {
            if (XI64GR(&(pShrecSegData[i].segStartBytes), &positionBytes))
            {
                bFound = XTRUE;
                segIndex = i;
                isGc = XTRUE;
            }
            else if (XI64GE(&(pShrecSegData[i].segEndBytes), &positionBytes))
            {
                bFound = XTRUE;
                segIndex = i;
                isGc = XFALSE;
            }
            else
            {
                i++;
            }
        }

        if (bFound == XFALSE)
        {
            XDEBUG_ERR2_1(" failed for position=%s",
                MFS_UTIL_XI64ToChar(&positionBytes, buff));
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
        else
        {
            if (pIsGc != NULL)
            {
                *pIsGc = isGc;
            }

            if (pSegmentIndex != NULL)
            {
                *pSegmentIndex = segIndex;
            }
        }
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetVfileContentBoundaries (const MFS_STORAGE_VFILE_DATA         *pVfileData,
                                                 int                                   numSegs,
                                                 const MFS_STORAGE_SHREC_SEGMENT_DATA *pShrecSegData,
                                                 XI64                           *pVStartContentBytes,
                                                 XI64                           *pVEndContentBytes,
                                                 XI64                           *pVStartContentTime,
                                                 XI64                           *pVEndContentTime,
                                                 int                            *pVstartSegIndex,
                                                 int                            *pVendSegIndex)
{
    SYSTEM_STATUS  sysStatus = MSM_MFS_STATUS_OK;
    XI64                           vStartContentBytes;
    XI64                           vEndContentBytes;
    XI64                           vStartContentTime;
    XI64                           vEndContentTime;
    int                            vStartSegIndex;
    int                            vEndSegIndex;
#ifdef MFS_XDEBUG
    MFS_HEX64                           buff;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetVfileContentBoundaries");
    XDEBUG_TRACE2_1(" starts for vfileId=%#x", pVfileData->vfileId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_CheckPositionBytesInShrecSegments(numSegs,
                                                               pShrecSegData,
                                                               pVfileData->vfileMdiStartBytes,
                                                               NULL,
                                                               &vStartSegIndex);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_CheckPositionBytesInShrecSegments failed for numSegs=%d, vstart=%s",
                    numSegs,
                    MFS_UTIL_XI64ToChar(&pVfileData->vfileMdiStartBytes, buff));
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus =  MFSUTIL_CheckPositionBytesInShrecSegments (numSegs,
                                                                pShrecSegData,
                                                                pVfileData->vfileMdiEndBytes,
                                                                NULL,
                                                                &vEndSegIndex);
        XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_CheckPositionBytesInShrecSegments failed for numSegs=%d, vend=%s",
                    numSegs,
                    MFS_UTIL_XI64ToChar(&pVfileData->vfileMdiEndBytes, buff));
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* if segStart > vstart => content start = segStart */
        if (XI64GR(&pShrecSegData[vStartSegIndex].segStartBytes, &pVfileData->vfileMdiStartBytes))
        {
            XI64Set(&vStartContentBytes, &pShrecSegData[vStartSegIndex].segStartBytes);
            XI64Set(&vStartContentTime, &pShrecSegData[vStartSegIndex].segStartTime);
        }
        else /* segStart <= vstart => content start = vstart */
        {
            XI64Set(&vStartContentBytes, &pVfileData->vfileMdiStartBytes);
            XI64Set(&vStartContentTime, &pVfileData->vfileMdiStartTime);
        }

        /* if vend <= segStart => content end = prevSegEnd */
        if(XI64GE(&pShrecSegData[vEndSegIndex].segStartBytes, &pVfileData->vfileMdiEndBytes))
        {
            XI64Set(&vEndContentBytes, &pShrecSegData[(vEndSegIndex-1)].segEndBytes);
            XI64Set(&vEndContentTime, &pShrecSegData[(vEndSegIndex-1)].segEndTime);
        }
        else /* vEnd > segStart => content end = vend */
        {
            XI64Set(&vEndContentBytes, &pVfileData->vfileMdiEndBytes);
            XI64Set(&vEndContentTime, &pVfileData->vfileMdiEndTime);
        }

        if (pVStartContentBytes != NULL)
        {
            XI64Set(pVStartContentBytes, &vStartContentBytes);
        }
        if (pVEndContentBytes != NULL)
        {
            XI64Set(pVEndContentBytes, &vEndContentBytes);
        }
        if (pVStartContentTime != NULL)
        {
            XI64Set(pVStartContentTime, &vStartContentTime);
        }
        if (pVEndContentTime != NULL)
        {
            XI64Set(pVEndContentTime, &vEndContentTime);
        }
        if (pVstartSegIndex != NULL)
        {
            *pVstartSegIndex = vStartSegIndex;
        }
        if (pVendSegIndex != NULL)
        {
            *pVendSegIndex = vEndSegIndex;
        }
    }

    return (sysStatus);

}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_VfileIsCompleteHole (const MFS_STORAGE_VFILE_DATA          *pVfileData,
                                           int                                    numSegs,
                                           const MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData,
                                           XBOOL                                 *pIsCompleteHole)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    int           i;
    bool          isVfileEndInsideSegment;
    bool          isVfileStartInsideSegment;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_VfileIsCompleteHole");

    *pIsCompleteHole = XTRUE;

    if (pVfileData == NULL)
    {
        XDEBUG_ERR2_0(" pVfileData is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (pShrecSegData == NULL)
    {
        XDEBUG_ERR2_0(" pShrecSegData is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if (pIsCompleteHole == NULL)
    {
        XDEBUG_ERR2_0(" pIsEmpty is NULL");
        sysStatus = MSM_MFS_STATUS_ERROR;
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE2_1(" starts for vfileId=%#x",
                pVfileData->vfileId);

        i=0;

        while ((i<numSegs) && (*pIsCompleteHole == XTRUE))
        {
            isVfileStartInsideSegment = XI64GR(&(pVfileData->vfileMdiEndBytes), &(pShrecSegData[i].segStartBytes));
            isVfileEndInsideSegment   = XI64GR(&(pShrecSegData[i].segEndBytes), &(pVfileData->vfileMdiStartBytes));
            /* if (vstart < segEnd) and (vEnd > segStart). so the vfile is not empty since it
               contains at least a part of the relevant segment.
             */
            if ( isVfileStartInsideSegment && isVfileEndInsideSegment )
            {
                *pIsCompleteHole = XFALSE;
            }
            else
            {
                i++;
            }
        }

        if (*pIsCompleteHole == XTRUE)
        {
            XDEBUG_TRACE2_1(" the vfile (id=%#x) is a complete hole", pVfileData->vfileId);
        }

    }

    return (sysStatus);
}

/****************************************************************************/
XBOOL MFSUTIL_IsIntersected(const XI64 *start1, const XI64 *end1,
                            const XI64 *start2, const XI64 *end2)
{
    XBOOL res = XFALSE;

    bool isEnd1AfterStart2 = XI64GR(end1, start2);
    bool isEnd2AfterStart1 = XI64GR(end2, start1);

    if (isEnd1AfterStart2 && isEnd2AfterStart1)
    {
        res = XTRUE;
    }

    return res;
}

/*===========================================================================*/
XBOOL MFSUTILS_CheckSegmentsOverlapping(const MFS_STORAGE_SHREC_SEGMENT_DATA  *pShrecSegData,
                                                int                            numSegs)
{
    XBOOL               res = XFALSE;
    int                 i = 0;

    while((i<(numSegs-1)) && (res == XFALSE))
    {
        res = MFSUTIL_IsIntersected(&pShrecSegData[i].segStartTime, &pShrecSegData[i].segEndTime,
                                    &pShrecSegData[(i+1)].segStartTime, &pShrecSegData[(i+1)].segEndTime);

        i++;
    }

    return (res);
}

/*===========================================================================*/
XBOOL MFSUTILS_CheckSegsInShrecBound(MFS_STORAGE_SHREC_DATA                 shrecData,
                                      MFS_STORAGE_SHREC_SEGMENT_DATA         shrecSegData,
                                     int                                    segIndex,
                                     int                                    numSegs,
                                     XBOOL                                 *pBCallTruncate)
{
    XBOOL            res = XTRUE;
#ifdef MFS_XDEBUG
    MFS_HEX64               buff1;
    MFS_HEX64               buff2;
#endif
    XI64            zero64;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTILS_CheckSegsInShrecBound");

    XI64SetLong(&zero64, 0, 0U);

    /* check that the seg start is >= 0 */
    if (!XI64GE(&shrecSegData.segStartTime, &zero64))
    {
        res = XFALSE;
        XDEBUG_ERR2_3(" start of seg (segId=%#x) =  %s isn't >= 0. shrecId=%#x",
            shrecSegData.segmentId,
            MFS_UTIL_XI64ToChar(&shrecSegData.segStartTime, buff1),
            shrecData.shrecId);

    }

    /* if the start of the seg >= end of the shrec,
       a segment update is needed by calling the truncation function
       unless this is the first segment since in such a case there is
       no segment at all in the shrec boundaries and so the shrec is corrupted.
     */
    if (XI64GE(&shrecSegData.segStartTime, &shrecData.shrecMdiEndTime))
    {
        if(segIndex == 0)
        {
            res = XFALSE;
            XDEBUG_ERR2_3(" start of 1st seg = %s >= shrecEnd = %s. shrecId=%#x",
                MFS_UTIL_XI64ToChar(&shrecSegData.segStartTime, buff1),
                MFS_UTIL_XI64ToChar(&shrecData.shrecMdiEndTime, buff2),
                shrecData.shrecId);

        }
        else
        {
            *pBCallTruncate = XTRUE;
        }
    }
    /* if the start is in the shrec boundaries but not the end and this is not the last segment,
       an update is needed. If this is the last segment, the end should be invalid.
    */
    if (XI64GR(&shrecSegData.segEndTime, &shrecData.shrecMdiEndTime))
    {
        if (segIndex < (numSegs-1))
        {
            *pBCallTruncate = XTRUE;
        }
        else
        {
            if (MFSUTIL_IsInvalid64(shrecSegData.segEndTime) == XFALSE)
            {
                res = XFALSE;
                XDEBUG_ERR2_2(" end of last seg = %s != invalid. shrecId=%#x",
                    MFS_UTIL_XI64ToChar(&shrecSegData.segEndTime, buff1),
                    shrecData.shrecId);
            }
        }
    }

    return (res);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTILS_CheckAddSlash(char *pStr, unsigned int allocatedStrLength)
{
    SYSTEM_STATUS   sysStatus = MSM_MFS_STATUS_OK;
    unsigned int strLength;
    unsigned int postionOfLastChar;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTILS_CheckSegsInShrecBound");

    strLength = strlen(pStr);

    postionOfLastChar = strLength - 1U;

    if (   (pStr[postionOfLastChar] != '\\')
        && (pStr[postionOfLastChar] != '/'))
    {
        if((strLength + 1U) < allocatedStrLength)
        {
            pStr[strLength]      = '\\';
            pStr[strLength + 1U] = '\0';
        }
        else
        {
            XDEBUG_ERR2_1(" pStr=%s is too long to add a slash at the end", pStr);

            sysStatus = MSM_MFS_STATUS_ERROR;
        }
    }

    return sysStatus;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_ValidateRunLevelState(void)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_ValidateRunLevelState");

    if (MSM_IsReady() == XFALSE)
    {
        status = MSM_MFS_STATUS_NOT_READY;
        XDEBUG_ERR2_0("MSM_IsReady returned false. Current run level is not PVR");
    }

    return status;
}

/*===========================================================================*/
char* MFS_UTIL_XI64ToChar(const XI64* ptarget, char* buff)
{
    XLONG  high;
    XULONG low;

    if(ptarget)
    {
        XI64GetLong(ptarget, &high, &low);
        sprintf(buff,"%08x_%08x", (unsigned int)high, (unsigned int)low);
        /*
        If there are leading 0s, point to the last one.
        */
        if (*buff == '0')
        {
            while (*(++buff) == '0')
            {
                ;
            }
            --buff;
        }
    }
    else
    {
        strcpy(buff, "00");
    }

    return buff;
}

/*===========================================================================*/
char* MFS_UTIL_XI64ToCharWithLeadingZeros(const XI64* ptarget, char* buff)
{
    XLONG  high;
    XULONG low;

    if(ptarget)
    {
        XI64GetLong(ptarget, &high, &low);
        sprintf(buff,"%08x_%08x", (unsigned int)high, (unsigned int)low);
        /*
        If there are leading 0s, point to the last one.
        */
    }
    else
    {
        strcpy(buff, "00");
    }

    return buff;
}

/*===========================================================================*/
SYSTEM_STATUS MFSMemAlloc (XULONG      size,
                           void      **ppBuffer)
{
    SYSTEM_STATUS       sysStatus = MSM_MFS_STATUS_OK;

    sysStatus = MSMUTL_memAlloc((uint32_t)size, ppBuffer);

    if (!SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *ppBuffer   = NULL;
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_OK;
    }

    return(sysStatus);
}

/*===========================================================================*/
void MFSMemFree  (void      **ppBuffer)
{
    SYSTEM_STATUS       sysStatus;

    XDEBUG_DEFINE_FUNC_INFO("MFSMemFree");

    sysStatus = MSMUTL_memFree(ppBuffer);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *ppBuffer   = NULL;
    }
    else
    {
        XDEBUG_IF_ERROR_0(sysStatus, " failed !");
    }
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_CreateVFListLocator(MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                          MFS_STORAGE_ENTITY_ID        VFListId,
                                          SYSTEMLOCATOR_Handle       *pVFListLocator)
{
    SYSTEM_STATUS status = MSM_MFS_STATUS_OK;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_CreateVFListLocator");

    if (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_VFLIST,
        pVFListLocator) != SYSTEMLOCATOR_STATUS_OK)
    {
        XDEBUG_ERR1_0("failed to create a VFList locator");
        status = MSM_MFS_STATUS_ERROR;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* store the VFList id in the VFList locator. */
        if (SYSTEMLOCATOR_SetIntegerProperty(*pVFListLocator,
            SYSTEMLOCATOR_PROPID_I_ITEM_ID, (uint32_t)VFListId) != SYSTEMLOCATOR_STATUS_OK)
        {
            XDEBUG_ERR1_2("failed to set the id = %#x in the VFList locator = %#x",
                VFListId, *pVFListLocator);
            status = MSM_MFS_STATUS_ERROR;
        }
    }

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetVFListIdByVFListLocator (SYSTEMLOCATOR_Handle   vfile_list_locator,
                                                 MFS_STORAGE_ENTITY_ID  *pVFListId)
{

    SYSTEM_STATUS            sysStatus = MSM_MFS_STATUS_OK;
    uint32_t                vfileId = 0U;
    SYSTEMLOCATOR_Type      locator_type = SYSTEMLOCATOR_TYPE_INVALID;
    SYSTEMLOCATOR_Protocol  locator_protocol;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetVFListIdByVFListLocator");
    XDEBUG_TRACE1_1("Starts for VFListLoc=%d", vfile_list_locator);

    sysStatus = SYSTEMLOCATOR_GetType(vfile_list_locator, &locator_type);
    XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_GetType failed for VFList locator %d", vfile_list_locator);

    if (!SYSTEM_STATUS_IS_OK(sysStatus) || (SYSTEMLOCATOR_TYPE_VFLIST != locator_type))
    {
        sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
        XDEBUG_ERR2_2("wrong loc type for VFList locator=%d type=%d", vfile_list_locator, locator_type);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = SYSTEMLOCATOR_GetProtocol(vfile_list_locator, &locator_protocol);
        XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_GetProtocol failed for VFList locator %d", vfile_list_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus) && (SYSTEMLOCATOR_PROTOCOL_LOCAL != locator_protocol))
    {
        sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
        XDEBUG_ERR2_2("wrong loc protocol for VFList locator=%d protocol=%d", vfile_list_locator, locator_protocol);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = SYSTEMLOCATOR_GetIntegerProperty(vfile_list_locator, SYSTEMLOCATOR_PROPID_I_ITEM_ID, &vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "SYSTEMLOCATOR_GetIntegerProperty VFList locator=%d", vfile_list_locator);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        *pVFListId = (MFS_STORAGE_ENTITY_ID)vfileId;
        sysStatus = MSM_MFS_STATUS_OK;
        XDEBUG_TRACE1_2("vfileId=%#x for VFList locator %d", vfileId, vfile_list_locator);
    }
    else
    {
        sysStatus = MSM_MFS_STATUS_INVALID_LOCATOR;
    }

    return sysStatus;
}



/*===========================================================================*/
void MFSUTIL_hex2bin(const char *p_hex, uint32_t hex_len, uint8_t *p_buf, uint32_t buf_len, uint32_t *bin_len)
{
    /* If hex_len = UINT32_MAX then the function will stop when a null terminator is found in p_hex or the bin_len is reached. */

    uint8_t val = 0U;
    uint32_t len = 0U;
    uint8_t nibble;
    XBOOL retValHigherNibble;
    XBOOL retValLowerNibble;

    if (NULL != bin_len)
    {
        *bin_len = 0U;
    }

    if ((NULL != p_hex) && (NULL != p_buf))
    {
        while (((len + 1U) < hex_len) && (*bin_len < buf_len)) /* +1 means we will have 2 nibles which make up a byte */
        {
            retValHigherNibble = MFSUTIL_HexCharToBin(*p_hex, &nibble);

            val = (uint8_t)(nibble << 4); /* shift the nibble left so we have 0x?0*/
            p_hex++;
            len++;

            retValLowerNibble = MFSUTIL_HexCharToBin(*p_hex, &nibble);

            val |= nibble; /* now we have 0x?? */
            p_hex++;
            len++;

            if ((retValHigherNibble == XTRUE) && (retValLowerNibble == XTRUE))
            {
                /* Now add the byte to the buffer and move to the next position in the buffer. */
                *p_buf = val;

                p_buf++;
                (*bin_len)++;
            }
            else
            {
                /* No Hex value in one or both nibbles */

                break;
            }
        }
    }
}

/*===========================================================================*/
static XBOOL MFSUTIL_HexCharToBin(char hex, uint8_t *bin)
{
    XBOOL conversionOk = XTRUE;

    if ((hex >= 'a') && (hex <= 'f'))
    {
        *bin = ((uint8_t)hex - (uint8_t)'a') + 10U;
    }
    else if ((hex >= 'A') && (hex <= 'F'))
    {
        *bin = ((uint8_t)hex - (uint8_t)'A') + 10U;
    }
    else if ((hex >= '0') && (hex <= '9'))
    {
        *bin = ((uint8_t)hex - (uint8_t)'0');
    }
    else
    {
        *bin = 0U;
        conversionOk = XFALSE;
    }

    return conversionOk;
}

SYSTEM_STATUS MFSUTIL_GetConfigData(void)
{
    SYSTEM_STATUS sysStatus = MSM_MFS_STATUS_OK;
    SYSTEM_STATUS cfgStat = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE configFileHandle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t configValue;
    uint32_t extra_shrec_cache = 0U;
    uint32_t extra_vfile_cache = 0U;
    uint32_t max_local_recordings = 0U;
    uint32_t max_local_playbacks = 0U;
    uint32_t max_playbacks_to_network = 0U;
    uint32_t max_substituted_playbacks = 0U;
    uint32_t max_transcodings = 0;
    bool override_max_shrec_cache = false;
    bool override_max_vfile_cache = false;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetConfigData");

    /* inititalization */
    mfs_util_config_data.vflist_max = MFS_UTIL_MAX_VFLIST_DEFAULT;
    mfs_util_config_data.vflist_max_vfiles = MFS_UTIL_MAX_VFLIST_VFILES_DEFAULT;
    mfs_util_config_data.max_shrec_cache = 0U;
    mfs_util_config_data.max_vfile_cache = 0U;
    mfs_util_config_data.max_open_sessions = 0U;
    mfs_util_config_data.backup_policy = MFS_BACKUP_POLICY_NONE;

    (void)max_playbacks_to_network;


    /* Open config file */
    cfgStat = SYSTEMCONFIG_OpenFile(MFS_CONFIG_FILE_NAME, &configFileHandle);

    if (!SYSTEM_STATUS_IS_OK(cfgStat))
    {
        XDEBUG_ERR1_1("Failed to open %s", MFS_CONFIG_FILE_NAME);
        sysStatus = MSM_MFS_STATUS_ERROR; /* config must always be present */
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* Get format type of entity name/locator to create */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_GENERAL_SECTION, MFS_CFG_GEN_ENTITY_NAME_TYPE_VAL, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
            f_entityNameFormatType = configValue;
        }
        else
        {
            XDEBUG_WARN1_3("Unable read section: %s, key: %s. Using default=%d.",
                MFS_CFG_GENERAL_SECTION, MFS_CFG_GEN_ENTITY_NAME_TYPE_VAL, f_entityNameFormatType);
        }

        /* Get optional backup policy of MFS. */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_GENERAL_SECTION, MFS_CFG_BACKUP_POLICY_VAL, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
             mfs_util_config_data.backup_policy = (MFS_BACKUP_POLICY_TYPE) configValue;
        }
        else
        {
            XDEBUG_WARN1_3("Unable read optional section: %s, key: %s. Using default=%d",
                    MFS_CFG_GENERAL_SECTION, MFS_CFG_BACKUP_POLICY_VAL, mfs_util_config_data.backup_policy);
        }

        /* Get max number of supported VFLists */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_VFLIST_SECTION, MFS_CFG_VFLIST_MAX_LISTS_VAL, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
            mfs_util_config_data.vflist_max = configValue;
        }
        else
        {
            XDEBUG_WARN1_3("Unable read section: %s, key: %s. Using default=%d.",
                MFS_CFG_VFLIST_SECTION, MFS_CFG_VFLIST_MAX_LISTS_VAL,  mfs_util_config_data.vflist_max);
        }

        /* Get max number of supported vfiles in each VFList */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_VFLIST_SECTION, MFS_CFG_VFLIST_MAX_VFILES_VAL, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
             mfs_util_config_data.vflist_max_vfiles = configValue;
        }
        else
        {
            XDEBUG_WARN1_3("Unable read section: %s, key: %s. Using default=%d.",
                MFS_CFG_VFLIST_SECTION, MFS_CFG_VFLIST_MAX_VFILES_VAL, mfs_util_config_data.vflist_max_vfiles);
        }

        /* Get optional max number of shrec cache. Overrides any max cache calculations. */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_MAX_SHREC_CACHE, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
             override_max_shrec_cache = true;
             mfs_util_config_data.max_shrec_cache = configValue;
        }
        else
        {
            XDEBUG_TRACE1_2("Unable read optional section: %s, key: %s. Calculating it based on other config settings.",
                MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_MAX_SHREC_CACHE);
        }

        /* Get optional max number of vfile cache.  Overrides any max cache calculations. */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_MAX_VFILE_CACHE, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
             override_max_vfile_cache = true;
             mfs_util_config_data.max_vfile_cache = configValue;
        }
        else
        {
            XDEBUG_TRACE1_2("Unable read optional section: %s, key: %s. Calculating it based on other config settings.",
                MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_MAX_VFILE_CACHE);
        }


        /* Get optional extra number of shrec cache */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_EXTRA_SHREC_CACHE, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
             extra_shrec_cache = configValue;
        }
        else
        {
            XDEBUG_TRACE1_3("Unable read optional section: %s, key: %s. Using default=%d.",
                MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_EXTRA_SHREC_CACHE, extra_shrec_cache);
        }

        /* Get optional extra number of vfile cache */
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_EXTRA_VFILE_CACHE, &configValue);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
             extra_vfile_cache = configValue;
        }
        else
        {
            XDEBUG_TRACE1_3("Unable read optional section: %s, key: %s. Using default=%d.",
                MFS_CFG_MEMORY_PARAMS_SECTION, MFS_CFG_MEMORY_PARAMS_EXTRA_VFILE_CACHE, extra_vfile_cache);
        }
    }

    if (SYSTEMCONFIG_HANDLE_INVALID != configFileHandle) /* close MFS.CFG */
    {
        cfgStat = SYSTEMCONFIG_CloseFile(configFileHandle);
        XDEBUG_IF_ERROR_1(cfgStat, "SYSTEMCONFIG_CloseFile Failed fileHandle=%p", configFileHandle);
    }


    /* check if any additional playback cache must be allocated for substitution playbacks */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        configFileHandle = SYSTEMCONFIG_HANDLE_INVALID;
        cfgStat = SYSTEMCONFIG_OpenFile("systemcommon.cfg", &configFileHandle);
        XDEBUG_IF_ERROR_0(cfgStat, "SYSTEMCONFIG_OpenFile(system_common.cfg) failed");

        if (!SYSTEM_STATUS_IS_OK(cfgStat))
        {
            sysStatus = MSM_MFS_STATUS_ERROR; /* config must always be present */
        }
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_SUBSTITUTED_PLAYBACKS_VAL, &configValue);
        XDEBUG_IF_ERROR_3(cfgStat, "Failed to read section: %s, key: %s from config file. Using default=%d.",
            MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_SUBSTITUTED_PLAYBACKS_VAL, max_substituted_playbacks);

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
            max_substituted_playbacks = configValue;
        }

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
            cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_LOCAL_RECORDINGS_VAL, &configValue);
            XDEBUG_IF_ERROR_3(cfgStat, "Failed to read section: %s key: %s from config file. Default %d.",
                MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_LOCAL_RECORDINGS_VAL, max_local_recordings);

            if (SYSTEM_STATUS_IS_OK(cfgStat))
            {
                max_local_recordings = configValue;
            }
        }

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
            cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_LOCAL_PLAYBACKS_VAL, &configValue);
            XDEBUG_IF_ERROR_3(cfgStat, "Failed to read section: %s key: %s from config file. Default %d.",
                MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_LOCAL_PLAYBACKS_VAL, max_local_playbacks);

            if (SYSTEM_STATUS_IS_OK(cfgStat))
            {
                max_local_playbacks = configValue;
            }
        }

#if defined (HOME_NETWORK_STREAMING_SERVER)
        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
            cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_PLAYBACKS_TO_NETWORK_VAL, &configValue);
            XDEBUG_IF_ERROR_3(cfgStat, "Failed to read section: %s key: %s from config file. Default %d.",
                MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_PLAYBACKS_TO_NETWORK_VAL, max_playbacks_to_network);

            if (SYSTEM_STATUS_IS_OK(cfgStat))
            {
                max_playbacks_to_network = configValue;
            }
        }
#endif /* HOME_NETWORK_STREAMING_SERVER */

        if (SYSTEM_STATUS_IS_OK(cfgStat))
        {
            cfgStat = SYSTEMCONFIG_GetIntegerValue(configFileHandle, MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_TRANSCODING_VAL, &configValue);
            XDEBUG_IF_ERROR_3(cfgStat, "Failed to read section: %s key: %s from config file. Default %d.",
                MFS_SYSCFG_MAX_MEDIA_CONN_SECTION, MFS_SYSCFG_MAX_TRANSCODING_VAL, max_transcodings);

            if (SYSTEM_STATUS_IS_OK(cfgStat))
            {
                max_transcodings = configValue;
            }
        }

        XDEBUG_TRACE1_1("max_transcodings=%u",max_transcodings);

    }


    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (false == override_max_shrec_cache)  /* if no fixed mfs.cfg override. Calculate max shrec cache */
        {
            /* one shrec cached per recording session */
            mfs_util_config_data.max_shrec_cache = (max_local_recordings * 2U); /* double for overlapping recordings */

            /* Add the mfs configured extra (include PDL downloads) */
            mfs_util_config_data.max_shrec_cache += extra_shrec_cache;

            XDEBUG_TRACE1_3("max_local_recordings=%u, extra_shrec_cache=%u, max_shrec_cache=%u",
            max_local_recordings, extra_shrec_cache, mfs_util_config_data.max_shrec_cache);
        }

        if (false == override_max_vfile_cache)  /* if no fixed mfs.cfg override. Calculate max vfile cache */
        {
            /* one vfile cached per playback session */
            mfs_util_config_data.max_vfile_cache = max_local_playbacks;
            mfs_util_config_data.max_vfile_cache += max_playbacks_to_network;

            /* AdSmart substitutions - Add one extra for starting/ending overlap */
            mfs_util_config_data.max_vfile_cache += ((max_substituted_playbacks > 0U) ? (max_substituted_playbacks + 1U) : 0U);

            /* Transcoding */
            mfs_util_config_data.max_vfile_cache += max_transcodings;

#if defined (HOME_NETWORK_SIDELOADING)
            /* Add transcodes for sideloading (destinations) and one extra as a recording may be awaiting permission */
            mfs_util_config_data.max_vfile_cache += ((max_transcodings > 0U) ? ((max_transcodings) + 1U) : 0U);

            /* add minimum for sideload content transfer */
            mfs_util_config_data.max_vfile_cache += 2U;
#endif

            if (false == override_max_shrec_cache)
            {
                /* Add max vfile cache to max shrec cache as caching a vfile also caches the shrec if not already done. */
                mfs_util_config_data.max_shrec_cache += mfs_util_config_data.max_vfile_cache;
            }

            /* Add the mfs configured extra vfiles (without new separate shrecs) */
            mfs_util_config_data.max_vfile_cache += extra_vfile_cache;

            XDEBUG_TRACE1_5("max_local_playbacks=%u, max_playbacks_to_network=%u, max_substituted_playbacks=%u, extra_vfile_cache=%u, max_vfile_cache=%u",
                    max_local_playbacks, max_playbacks_to_network, max_substituted_playbacks, extra_vfile_cache, mfs_util_config_data.max_vfile_cache);
        }


        /* enforce shrec cache minimum */
        if (mfs_util_config_data.max_shrec_cache < MFS_UTIL_SHREC_CACHE_MINIMUM)
        {
            XDEBUG_TRACE1_2("Shrec cache size (%u) is below minimum. Increasing to %u.", mfs_util_config_data.max_shrec_cache, MFS_UTIL_SHREC_CACHE_MINIMUM);
            mfs_util_config_data.max_shrec_cache = MFS_UTIL_SHREC_CACHE_MINIMUM;
        }

        /* enforce vfile cache minimum */
        if (mfs_util_config_data.max_vfile_cache < MFS_UTIL_VFILE_CACHE_MINIMUM)
        {
            XDEBUG_TRACE1_2("vfile cache size (%u) is below minimum. Increasing to %u.", mfs_util_config_data.max_vfile_cache, MFS_UTIL_VFILE_CACHE_MINIMUM);
            mfs_util_config_data.max_vfile_cache = MFS_UTIL_VFILE_CACHE_MINIMUM;
        }


        /* Calculate max open sessions (sum of both vfiles and shrecs for recording and playback) */
        mfs_util_config_data.max_open_sessions = mfs_util_config_data.max_shrec_cache + mfs_util_config_data.max_vfile_cache;

        XDEBUG_TRACE1_3("max_shrec_cache=%u, max_vfile_cache=%u, max_open_sessions=%u",
                    mfs_util_config_data.max_shrec_cache, mfs_util_config_data.max_vfile_cache, mfs_util_config_data.max_open_sessions);
    }

    if (SYSTEMCONFIG_HANDLE_INVALID != configFileHandle)
    {
        cfgStat = SYSTEMCONFIG_CloseFile(configFileHandle);
        XDEBUG_IF_ERROR_1(cfgStat, "SYSTEMCONFIG_CloseFile Failed fileHandle=%p", configFileHandle);
    }

    return (sysStatus);
}



SYSTEM_STATUS MFSUTIL_GetPartitionRootDir(SYSTEMCOMMON_DEVICE_HANDLE deviceHandle,
                                    const XCHAR *pPartition, MFS_LOW_FILE_PATH dir_path)
{
    SYSTEM_STATUS                sysStatus;
    uint32_t                     strlength;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetPartitionRootDir");

    /* get the mount point from PDM according to the partition */
    sysStatus = MFS_DISKMAN_GetMountPoint(deviceHandle, (uint8_t *)pPartition, (uint8_t*)dir_path, sizeof(MFS_LOW_FILE_PATH ));

    dir_path[sizeof(MFS_LOW_FILE_PATH ) -1U] = '\0'; /* dir_path may not be NULL terminated. */

    XDEBUG_IF_ERROR_2(sysStatus, " MFS_DISKMAN_GetMountPoint failed deviceHandle=%d, partition=%s !",
        deviceHandle, pPartition);


    /* even if the PDM call returned a success status,
       perfrom several sanity check on the returned mount point
    */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        strlength = strlen((char*)dir_path);

        if (strlength == 0U)
        {
            XDEBUG_ERR1_1("PDM returned an empty string. mount_point_str = %s", dir_path);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }

        /* take as security 23 characteres for
        what is coming after the mount point: /dirName/streamName.
        dirName maybe between 1 and 11 characteres (depends if it is legacy or fusion).
        streamName maybe between 5 and 10 characteres. (also depends if it is legacy or fusion).
        */
        else if (strlength >= (MFS_LOW_MAX_PATH_SIZE - 23U))
        {
            XDEBUG_ERR1_1("PDM returned a too long string. String length = %u", strlength);
            sysStatus = MSM_MFS_STATUS_ERROR;
        }
        else
        {
            XDEBUG_TRACE2_1(" succeeded to get the mount point from PDM: %s", dir_path);
            sysStatus = MSM_MFS_STATUS_OK;
        }
    }

    return sysStatus;
}


/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetShrecParentDirByShrecId (MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                            MFS_STORAGE_ENTITY_ID shrecId,
                                            MFS_LOW_FILE_PATH dir_path)
{
    SYSTEM_STATUS               sysStatus = MSM_MFS_STATUS_OK;
    MFS_STORAGE_SHREC_DATA      shrecData;
    SYSTEMCOMMON_DEVICE_HANDLE    deviceHandle;
    static uint8_t                partition[MFS_LOW_MAX_PATH_SIZE];
    uint8_t                        dirName[MFS_LOW_MAX_FILE_NAME];
    char                        streamName[MFS_LOW_MAX_FILE_NAME];


    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetPfileDirByShrecId");
    XDEBUG_TRACE1_2("start shrecId=%#x, dbConId=%d", shrecId, dbConId);

    sysStatus = MFS_STORAGE_GetShrecData(dbConId, shrecId, &shrecData);
    XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%d",
        shrecId, dbConId);

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_BreakDBPath ((XCHAR *)shrecData.pfilePath, (XCHAR *)partition, (XCHAR *)dirName, (XCHAR *)streamName);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_BreakDBPath failed, dbPath=%s", shrecData.pfilePath);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_DISKMAN_GetDeviceHandleByDbConId(dbConId, &deviceHandle);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* get the mount point from PDM according to the partition */
        sysStatus = MFS_DISKMAN_GetMountPoint(deviceHandle, partition, (uint8_t*) dir_path, sizeof(MFS_LOW_FILE_PATH));
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_DISKMAN_GetMountPoint failed deviceHandle=%d, partition=%s !",
            deviceHandle, partition);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        XDEBUG_TRACE1_2("Full path=%s, dir_path=%s",shrecData.pfilePath, dir_path );
    }

    return (sysStatus);
}
/*===========================================================================*/
const MFS_UTIL_CONFIG_DATA* MFS_UTIL_GetDataCfg(void)
{
    return  (&mfs_util_config_data);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_ResetShrecDirectory(MFS_STORAGE_SHREC_DATA const *shrecData, MFS_STORAGE_DB_CONTEXT_ID dbConId)
{
    SYSTEM_STATUS     status;
    XTVFSSTATUS       xtvfsstat;
    MFS_LOW_FILE_NAME pAVfilePath;
    MFS_LOW_FILE_NAME pShrecPath;
    MFS_LOW_FILE_NAME pStreamName;
    META_STATUS       metaStatus;
    xtvfsFile         handle;
    XI64              zero64;
    XTVFSSTATUS       xtvfsstatTemp;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_ResetShrecDirectory");

    XI64SetLong(&zero64, 0, 0U);

    XDEBUG_TRACE1_2("shrecData->pfilePath=[%s], dbConId=[%#x]", shrecData->pfilePath, dbConId);

    /* Get the path to the Stream file there must only be one stream in a Shrec. */

    /* convert the DB format string to a URL path */
    status = MFSUTIL_GetDirPathFromDBPath(dbConId, shrecData->pfilePath, pShrecPath);

    XDEBUG_IF_ERROR_0(status, "MFSUTIL_GetDirPathFromDBPath failed");

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Now we have the path to the Shrec in filesystem format get the full path of the stream file. */
        status = MFSUTIL_GetStreamNameInDir(pShrecPath, pStreamName);

        if (SYSTEM_STATUS_IS_OK(status))
        {
            /* An AV file STREAM.STR does exist in the Shrec directory. */
            snprintf((char*)pAVfilePath, MFS_LOW_MAX_FILE_NAME, "%s/%s", pShrecPath, pStreamName);
            /* Now to truncate the length of the Stream File to zero. */
            XDEBUG_TRACE1_1("pAVfilePath=[%s]", pAVfilePath);

            /* Opening the file in truncate mode deletes all the data when it is opened. */

            xtvfsstat = XTVFS_Open((char*)pAVfilePath, XFS_MODE_VFS|XFS_MODE_RDWR|XFS_MODE_TRUNCATE, NULL, &handle);

            if (xtvfsstat == XTVFS_SUCCEED)
            {
                xtvfsstat = XTVFS_SetSize(handle, &zero64);

                if (xtvfsstat != XTVFS_SUCCEED)
                {
                    XDEBUG_ERR2_0( "XTVFS_SetSize failed");
                }

                /* Now it has been truncated to zero close it. Truncation happens because we opened the file with XFS_MODE_TRUNCATE. */
                xtvfsstatTemp = XTVFS_Close(handle);

                if (xtvfsstat != XTVFS_SUCCEED)
                {
                    xtvfsstat = xtvfsstatTemp;
                }
            }

            if(xtvfsstat != XTVFS_SUCCEED)
            {
                /* The file failed to open or close. As the file exists this is a major problem. */
                XDEBUG_ERR2_2( "Failed to truncate the Stream file.  xtvfsstat=[%d], Shrec Status=[%d]", xtvfsstat, shrecData->shrecStatus);
                status = MSM_MFS_STATUS_ERROR;
            }
        }
        else
        {
            XDEBUG_TRACE1_0("MFSUTIL_GetStreamNameInDir failed, stream file missing");
            status = MSM_MFS_STATUS_OK; /* This is not a fail case so reset status */
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Now we need to check if the index has been imported. */
        if (shrecData->shrecStatus != MFS_STORAGE_ENTITY_STATUS_IMPORT_SUCCESS)
        {
            XDEBUG_TRACE1_0("The index file have not been imported");
            /* As the index has not been imported we need to remove any metadata. */

            metaStatus = MetaMfsDeleteMDIPFiles((META_FILE_DIR)pShrecPath);

            if (metaStatus != META_SUCCESS)
            {
                XDEBUG_ERR2_2("Failed to delete MDI files (dirPath=%s), status=%d", pShrecPath, metaStatus);
                status = MSM_MFS_STATUS_ERROR;
            }
            else
            {
                XDEBUG_TRACE1_1("MDI Files deleted for pShrecPath=%s", pShrecPath);
            }
        }
    }
    return status;
}

SYSTEM_STATUS  MFSUTIL_TruncateShrec(MFS_STORAGE_DB_CONTEXT_ID dbConId, MFS_STORAGE_ENTITY_ID shrecId, XI64 endByte, XI64 endTime)
{
    MFS_STORAGE_VFILE_DATA                arrVfileData[MSM_MFS_MAX_VFILES_OF_SHREC];
    MFS_STORAGE_VFILE_DATA               *pArrVfileData;
    int                                   numVfilesTruncate;
#ifdef MFS_XDEBUG
    MFS_HEX64                             buff, buff2;
#endif
    SYSTEM_STATUS                         sysStatus;
    XBOOL                                 bIsAllocated = XFALSE;
    int                                   i;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_TruncateShrec");

    sysStatus = MFSUTIL_SetShrecEnd(dbConId, shrecId, &endTime, &endByte);
    XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecEnd failed");

    /* mark the shrec as partially truncated */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_SetShrecStatus(dbConId, shrecId, MFS_STORAGE_ENTITY_STATUS_PARTIALLY_TRUNCATED);
        XDEBUG_IF_ERROR_0(sysStatus, "MFSUTIL_SetShrecStatus failed");
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSGC_TruncateShrecSegment(dbConId, shrecId, &endTime, &endByte);
        XDEBUG_IF_ERROR_2(sysStatus, "MFSGC_TruncateShrecSegment failed for shrecId=%#x, dbConId=%d",
            shrecId, dbConId);
    }

    /* truncate the vfiles which are affected by the shrec truncation */
    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFS_STORAGE_GetNumShrecVfilesToTruncate(dbConId,shrecId, endByte, &numVfilesTruncate);
        XDEBUG_IF_ERROR_2(sysStatus, " MFS_STORAGE_GetNumShrecVfilesToTruncate failed for shrecId=%#x, dbConId=%d",
            shrecId, dbConId);
    }

    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        /* allocate memory if array is not enough */
        if ( numVfilesTruncate > MSM_MFS_MAX_VFILES_OF_SHREC)
        {
            sysStatus = MFSMemAlloc (((XULONG)numVfilesTruncate * sizeof(MFS_STORAGE_VFILE_DATA)),(void**)(&pArrVfileData));

            XDEBUG_IF_ERROR_1(sysStatus, " failed to Allocate a buffer of %d vfile data !", numVfilesTruncate);

            if (SYSTEM_STATUS_IS_OK(sysStatus))
            {
                /* remember that we allocated it so we will know to free it afterwards */
                bIsAllocated = XTRUE;
            }
        }
        else
        {
            pArrVfileData = arrVfileData;
        }
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        if (numVfilesTruncate >0)
        {
            sysStatus = MFS_STORAGE_GetShrecVfilesToTruncate(dbConId, shrecId,
                endByte,
                numVfilesTruncate,
                pArrVfileData);

            XDEBUG_IF_ERROR_1(sysStatus, " MFS_STORAGE_GetShrecVfilesToTruncate failed: shrecId=%#x !",
                shrecId);
        }
    }
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        for(i=0; i<numVfilesTruncate; i++)
        {

            sysStatus = MFSUTIL_TruncateVfile (dbConId, pArrVfileData[i].vfileId,
                pArrVfileData[i].vfileMdiStartTime,
                pArrVfileData[i].vfileMdiStartBytes,
                                             endByte,
                                             endTime);

            XDEBUG_IF_WARN_3(sysStatus, " MFSUTIL_TruncateVfile failed: vfileID=%#x, endByte=%s, endTime=%s !",
                pArrVfileData[i].vfileId,
                MFS_UTIL_XI64ToChar(&endByte, buff),
                MFS_UTIL_XI64ToChar(&endTime, buff2));
        }
    }


    /* if there was an allocation, free it*/
    if (bIsAllocated == XTRUE)
    {
        /* Free allocated array */
        MFSMemFree ((void**)(&pArrVfileData));
    }

    return (sysStatus);
}

/*===========================================================================*/
SYSTEM_STATUS MFSUTIL_GetVfileIdAndDbConIdWithVfileLoc(SYSTEMLOCATOR_Handle vfile_locator, MFS_STORAGE_ENTITY_ID *vfileId, MFS_STORAGE_DB_CONTEXT_ID *dbConId)
{
    SYSTEM_STATUS             sysStatus;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetVfileDataAndDbConIdWithVfileLoc");
    XDEBUG_TRACE1_1("vfile_locator=[%#x]", vfile_locator);

    /* check if the vfile locator is actually a stored reference locator and if so replace with a vfile locator */
    sysStatus = MFS_STORAGE_GetVfileLocWithRefLoc(&vfile_locator);
    XDEBUG_IF_ERROR_1(sysStatus, "MFS_STORAGE_GetVfileLocWithRefLoc failed with vfileLoc=%d", vfile_locator);

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetVfileIdByVfileLocator (vfile_locator, vfileId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetVfileIdByVfileLocator failed with vfileLoc=%d", vfile_locator);
    }

    if(SYSTEM_STATUS_IS_OK(sysStatus))
    {
        sysStatus = MFSUTIL_GetDbConIdByVfileLocator (vfile_locator, dbConId);
        XDEBUG_IF_ERROR_1(sysStatus, "MFSUTIL_GetDbConIdByVfileLocator failed with vfileLoc=%d", vfile_locator);
    }

    return sysStatus;
}

/*===========================================================================*/
static SYSTEM_STATUS MFSUTIL_TruncateVfile (MFS_STORAGE_DB_CONTEXT_ID         dbConId,
                                          MFS_STORAGE_ENTITY_ID             vfileId,
                                          XI64                              startTime,
                                          XI64                              startByte,
                                          XI64                              truncOffset,
                                          XI64                              truncTime)
{
    SYSTEM_STATUS                   sysStatus = MSM_MFS_STATUS_OK;
    XBOOL                           startByteGreaterThanTruncOffset;
    XBOOL                           startTimeGreaterThanTruncTime;
    MFS_STORAGE_ENTITY_STATUS       vFileStatus;
#ifdef MFS_XDEBUG
    MFS_HEX64                       buff1, buff2, buff3, buff4;
#endif
    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_TruncateVfile");

    sysStatus = MFSUTIL_SetVfileEnd(dbConId, vfileId, &truncTime, &truncOffset);

    XDEBUG_IF_ERROR_2(sysStatus, " MFSUTIL_SetVfileEnd failed(vfileId=%#x, dbConId=%d)", vfileId, dbConId);

    /* Check if the vfile should be marked as fully truncated or partially truncated */
    if (SYSTEM_STATUS_IS_OK(sysStatus))
    {
        startByteGreaterThanTruncOffset = XI64GE(&startByte, &truncOffset);
        startTimeGreaterThanTruncTime   = XI64GE(&startTime, &truncTime);

        /* if truncate point <= vstart: the vfile is fully truncated.
           check that it's true for both time and bytes. If this is true just for one
           of them this is an error but mark it anyway as fully truncated.
         */
        if (startByteGreaterThanTruncOffset || startTimeGreaterThanTruncTime)
        {
            /* check that both the 2 checks are true. If not this is an error. */
            if(!(startByteGreaterThanTruncOffset && startTimeGreaterThanTruncTime))
            {
                XDEBUG_WARN1_6(" Inconsistency for vfileID=%#x, dbConId=%d, startByte=%s, truncOffset=%s, startTime=%s, truncTime=%s",
                        vfileId,
                        dbConId,
                        MFS_UTIL_XI64ToChar(&startByte, buff1),
                        MFS_UTIL_XI64ToChar(&truncOffset, buff2),
                        MFS_UTIL_XI64ToChar(&startTime, buff3),
                        MFS_UTIL_XI64ToChar(&truncTime, buff4));
            }
            vFileStatus = MFS_STORAGE_ENTITY_STATUS_FULLY_TRUNCATED;
        }
        else
        {
            vFileStatus = MFS_STORAGE_ENTITY_STATUS_PARTIALLY_TRUNCATED;
        }

        sysStatus = MFSUTIL_SetVfileStatus(dbConId, vfileId, vFileStatus);

        XDEBUG_IF_ERROR_3(sysStatus, " MFSUTIL_SetVfileStatus failed to set the status (%d) for vfileID=%#x, dbConId=%d !",
            vFileStatus,
            vfileId,
            dbConId);
    }

    return (sysStatus);
}


SYSTEM_STATUS  MFSUTIL_SetVfileStatus (MFS_STORAGE_DB_CONTEXT_ID  dbConId,
                                              MFS_STORAGE_ENTITY_ID      vfileId,
                                              MFS_STORAGE_ENTITY_STATUS  vfileStatus)

{
    SYSTEM_STATUS                   sysStatus;
    MFS_STORAGE_PROP_DATA           aPropData;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_SetVfileStatus");

    aPropData.propId   = (XUSHORT)MFS_STORAGE_PROP_VFILE_STATUS;
    aPropData.propType = MFS_STORAGE_PROPERTY_TYPE_XULONG;

    aPropData.propValue.xulongVal = (XULONG)vfileStatus;

    sysStatus = MFS_STORAGE_SetProperties(dbConId, vfileId, MSM_MFS_INTERNAL_ENTITY_TYPE_VFILE,
                                          &aPropData,
                                          sizeof(aPropData)/sizeof(MFS_STORAGE_PROP_DATA));

    XDEBUG_IF_ERROR_3(sysStatus, " MFS_STORAGE_SetProperties failed to set the status (%d) for vfileID=%#x, dbConId=%d !",
        aPropData.propValue.xulongVal,
        vfileId,
        dbConId);

    return sysStatus;
}


SYSTEM_STATUS MFSUTIL_SetEndPosition(MFS_STORAGE_DB_CONTEXT_ID             dbConId,
                                     MFS_STORAGE_ENTITY_ID                 shrecId,
                                     MFS_STORAGE_ENTITY_ID                 vfileId,
                                     const MFS_STORAGE_SHREC_DATA         *shrecData,
                                     XBOOL                                 bStoreMdiIndex)
{
    SYSTEM_STATUS          status;
    MFS_LOW_POSITION       currentPosition;

#ifdef MFS_XDEBUG
    MFS_HEX64                   buf1, buf2;
#endif

    XDEBUG_DEFINE_FUNC_INFO("MFSHI_SetEndPosition");

    status = MFS_LOW_INTERNAL_GetMdiCurrentRecordPosition(dbConId, shrecData, bStoreMdiIndex, &currentPosition, XTRUE);
    XDEBUG_IF_ERROR_2(status, "GetMdiCurrentRecordPosition failed for dbConId=%#x vfileId=%#x", dbConId, vfileId);

    /* if stream only set time to zero as no time is available */
    if (SYSTEM_STATUS_IS_OK(status) && (shrecData->shrecType == MFS_SHREC_TYPE_STREAM_ONLY))
    {
        XI64SetLong(&currentPosition.time64, 0L, 0UL);
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        XDEBUG_TRACE1_4("dbConId=%#x, vfileId=%#x, end time=%s, end offset=%s",
                dbConId, vfileId,
            MFS_UTIL_XI64ToChar(&currentPosition.time64, buf1),
            MFS_UTIL_XI64ToChar(&currentPosition.offset, buf2));

        status = MFSUTIL_SetShrecEnd(dbConId, shrecId, &currentPosition.time64, &currentPosition.offset);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_SetShrecEnd failed");
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFSUTIL_SetVfileEnd(dbConId, vfileId, &currentPosition.time64, &currentPosition.offset);
        XDEBUG_IF_ERROR_0(status, "MFSUTIL_SetVfileEnd failed");
    }

    return status;
}




SYSTEM_STATUS MFSUTIL_GetShrecDataFromVfileId(MFS_STORAGE_DB_CONTEXT_ID dbConId,
                                              MFS_STORAGE_ENTITY_ID     vfileId,
                                              MFS_STORAGE_ENTITY_ID*    shrecId,
                                              MFS_STORAGE_SHREC_DATA    *pShrecData)
{
    SYSTEM_STATUS          status;

    XDEBUG_DEFINE_FUNC_INFO("MFSUTIL_GetShrecDataFromVfileId");

    status = MFSUTIL_GetVfileShrecId(dbConId, vfileId, shrecId);
    XDEBUG_IF_ERROR_2(status, "getVfileShrecId failed for vfileId=%#x, dbConId=%#x", vfileId, dbConId);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = MFS_STORAGE_GetShrecData(dbConId, *shrecId, pShrecData);
        XDEBUG_IF_ERROR_2(status, "MFS_STORAGE_GetShrecData failed for shrecId=%#x, dbConId=%#x", *shrecId, dbConId);
    }

    return status;
}
