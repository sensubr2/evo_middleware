/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Dynamic Lite                                        *
*  Task/Module Name    :  Dynamic Lite Main                                   *
*  File Name           :  dynamiclite.c                                       *
*  Author              :  Ashish Gupta                                        *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                  *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.40  $$Author:   ashishg   $$Date:   apr 25 2011 15:57:44  $ *
*                                                                             *
******************************************************************************/
#include <string.h>

#include "dltypes.h"
#include "dynamiclite.h"
#ifdef FEATURE_NGBH_SUPPORT
#include "dljsonconvert.h"
#endif
#include "dlparser.h"
#include "dldatabase.h"
#include "dlfile.h"
#include "dlutil.h"
#include "dlpersist.h"
#include "dllog.h"

#if (defined _DEBUG || defined WIN32)
    #define DL_DBG(params)  DL_DLPERSIST_DBG(params)
#else
    #define DL_DBG(params)
#endif

#ifdef FEATURE_TMPFS_SUPPORT
/* Added for TMPFS */
extern DL_STORAGE_INFO_CONFIG g_storage_info;
#endif /* FEATURE_TMPFS_SUPPORT */

/*------------------------ Static Variables ----------------------*/
static USHORT f_persisted_iframe_zone_id = DL_INVALID_ZONE_ID;

static USHORT f_persisted_video_zone_id = DL_INVALID_ZONE_ID;

static USHORT f_persisted_iframe_asset_id = DL_INVALID_ASSET_ID;

static DL_PERSISTENCE_CATALOG f_ad_catalog = {0};

static BOOLEAN f_is_ad_catalog_created = FALSE;

static ULONG f_lock_count = 0;

/*------------------------ Static Declarations ----------------------*/
/* Function to persist Ad Asset in FFS */
static DL_STATUS PersistAdAsset( DL_ASSET *dl_asset);

static UBYTE GetFreeIndexInAdCatalogTable(void);

static DL_STATUS PersistAdMetaData(DL_CONTROL_MODULE *control_module_base);

static DL_STATUS PersistAdAssetData(void);

static DL_STATUS CreateDefaultCatalogFile(void);

static BOOLEAN IsMetaDataUpdated(DL_CONTROL_MODULE *control_module_base);

static BOOLEAN IsAssetDataUpdated(void);

static void UpdateCatalogWithPersistedIFrame(void);

static DL_STATUS UpdateAdCatalog(void);
/*------------------------ Function Definations ----------------------*/

void DLPERSIST_Init(void)
{
    ULONG ad_catalog_objtag = 0;
    ULONG ad_catalog_size = 0;
#if defined (FEATURE_NGBH_SUPPORT) || defined (FEATURE_ADS_DIRECTORY_SUPPORT)
    OFS_DIRECTORY_PARAMS dir_params = {0};
    OFS_DIRECTORY_ACTION action = CREATE_DIRECTORY;

    dir_params.create_dir.pdir_create_path = DL_FFS_SCHEMA;

    DL_DBG(("DLPERSIST_Init: CreateDirectory[%s]",dir_params.create_dir.pdir_create_path));
    if (DL_OK == DLFILE_OFSDirectoryAction(action, dir_params))
    {
        DL_DBG(("DLPERSIST_Init: CreateDirectory success"));
    }
    else
    {
        DL_DBG(("DLPERSIST_Init: CreateDirectory failed or file already is existing"));
    }
#endif

    if(DL_OK == DLFILE_OFSOpen(DL_CATALOG_NAME, &ad_catalog_objtag, &ad_catalog_size, "r"))
    {
        f_is_ad_catalog_created = TRUE;
        DLFILE_OFSRead(ad_catalog_objtag, (UBYTE*)&f_ad_catalog, &ad_catalog_size);
        DLFILE_OFSClose(ad_catalog_objtag);
    }
    else if(DL_OK == DLFILE_OFSOpen(DL_LEGACY_CATALOG_NAME,&ad_catalog_objtag,&ad_catalog_size,"r"))
    {
        DLFILE_OFSClose(ad_catalog_objtag);
        CreateDefaultCatalogFile();
    }

    UpdateAdCatalog();

#ifdef _DEBUG
{
    UBYTE catalog_index = 0;

    for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
    {
        if(f_ad_catalog.catalog_data[catalog_index].entry_status != EMPTY)
        {
            DL_DBG(("catalog_index = %d \t entry_status = %d \t module_type = %d \t module_sub_type = %d \t module_id = %d \t module_name = %s",
                catalog_index,f_ad_catalog.catalog_data[catalog_index].entry_status,f_ad_catalog.catalog_data[catalog_index].module_type,
                f_ad_catalog.catalog_data[catalog_index].module_sub_type,f_ad_catalog.catalog_data[catalog_index].module_id,f_ad_catalog.catalog_data[catalog_index].module_name));
        }
    }
}
#endif
}
#ifdef FEATURE_ADS_DIRECTORY_SUPPORT
void DLPERSIST_DeletePersistedAdData(void)
{
       OFS_DIRECTORY_PARAMS dir_params = {0};
       OFS_DIRECTORY_ACTION action = REMOVE_DIRECTORY;

       dir_params.remove_dir.pdir_delete_path = DL_FFS_SCHEMA;
       DL_DBG(("DLPERSIST_CleanPersistedData: DeleteDirectory[%s]",dir_params.create_dir.pdir_create_path));
       if (DL_OK == DLFILE_OFSDirectoryAction(action, dir_params))
       {
           DL_DBG(("DLPERSIST_CleanPersistedData: DeleteDirectory success"));
       }
       else
       {
           DL_DBG(("DLPERSIST_CleanPersistedData: DeleteDirectory failed or directory not existing"));
       }
       f_is_ad_catalog_created = FALSE;
       memset(&f_ad_catalog,0,sizeof(DL_PERSISTENCE_CATALOG));
}
#endif
DL_STATUS DLPERSIST_SetPersistedIframeZoneID(USHORT zone_id)
{
    f_persisted_iframe_zone_id = zone_id;
    DL_DBG(("DLPERSIST_SetPersistedIframeZoneID zone_id [0x%x]",f_persisted_iframe_zone_id));
    return DL_OK;
}

USHORT DLPERSIST_GetPersistedIframeZoneID(void)
{
    DL_DBG(("DLPERSIST_GetPersistedIframeZoneID zone_id [0x%x]",f_persisted_iframe_zone_id));
    return f_persisted_iframe_zone_id;
}

DL_STATUS DLPERSIST_SetPersistedVideoZoneID(USHORT zone_id)
{
    f_persisted_video_zone_id = zone_id;
    DL_DBG(("DLPERSIST_SetPersistedVideoZoneID zone_id [0x%x]",f_persisted_video_zone_id));
    return DL_OK;
}

USHORT DLPERSIST_GetPersistedVideoZoneID(void)
{
    DL_DBG(("DLPERSIST_GetPersistedVideoZoneID zone_id [0x%x]",f_persisted_video_zone_id));
    return f_persisted_video_zone_id;
}

USHORT DLPERSIST_GetPersistedIFrameAssetID(void)
{
    DL_DBG(("DLPERSIST_GetPersistedIFrameAssetID asset_id [0x%x]",f_persisted_iframe_asset_id));
    return f_persisted_iframe_asset_id;
}

ULONG DLPERSIST_GetLockCount(void)
{
    DL_DBG(("DLPERSIST_GetLockCount: f_lock_count = %d", f_lock_count));
    return f_lock_count;
}

void DLPERSIST_SetLockCount(BOOLEAN is_locked)
{
    if (TRUE == is_locked)
    {
        f_lock_count++;
    }
    else
    {
        f_lock_count--;
    }

    DL_DBG(("DLPERSIST_SetLockCount: f_lock_count = %d", f_lock_count));
}

BOOLEAN DLPERSIST_IsAdDataUpdated(DL_CONTROL_MODULE *control_module_base)
{
    BOOLEAN is_updated = FALSE;
    DL_DBG(("DLPERSIST_IsAdDataUpdated"));

    if(control_module_base != NULL)
    {
        is_updated = IsMetaDataUpdated(control_module_base);
        is_updated |= IsAssetDataUpdated();
    }

   DL_DBG(("DLPERSIST_IsAdDataUpdated is_updated[0x%x]",is_updated));
   return is_updated;
}

DL_STATUS DLPERSIST_PersistAdData(DL_CONTROL_MODULE *control_module_base)
{
    DL_STATUS status = DL_OK;
    DL_DBG(("DLPERSIST_PersistAdData control_module_base = 0x%x",control_module_base));

    if((control_module_base != NULL) && (0 == DLPERSIST_GetLockCount()))
    {
        if(IsMetaDataUpdated(control_module_base))
        {
            if(f_is_ad_catalog_created == FALSE)
            {
                CreateDefaultCatalogFile();
            }
            status |= PersistAdMetaData(control_module_base);
#ifdef FEATURE_NGBH_SUPPORT
            DLJSONCONVERT_ProcessAdsData();
#endif
        }

        if(IsAssetDataUpdated())
        {
            status |=PersistAdAssetData();
            DL_UpdateEPGAdsNvramData();
        }
    }

    DL_DBG(("DLPERSIST_PersistAdData : status = [%d]",status));
    return status;
}

DL_STATUS DLPERSIST_GetPersistedAssetInfo(_in_ USHORT zone_id, _out_ DL_AD_ASSET_INFO* asset_info)
{
    DL_STATUS status = DL_ERROR;
    UBYTE catalog_index = 0;

    if (NULL != asset_info)
    {
        for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
        {
            if((f_ad_catalog.catalog_data[catalog_index].entry_status == VALID) &&
                (f_ad_catalog.catalog_data[catalog_index].module_type == DL_MODULE_TYPE_RESOURCE))
            {
                if ((zone_id == DLPERSIST_GetPersistedVideoZoneID()) && (strstr(f_ad_catalog.catalog_data[catalog_index].module_name,".ts")))
                {
                    strcpy((char*)asset_info->asset_data.video_asset_path, (char*)DL_FFS_SCHEMA);
                    strcat((char*)asset_info->asset_data.video_asset_path,
                        (char*)f_ad_catalog.catalog_data[catalog_index].module_name);
                    asset_info->zone_id = DLPERSIST_GetPersistedVideoZoneID();
                    asset_info->asset_type = DL_ASSET_TYPE_VIDEO;
                    DL_DBG(("DLAPIGetAdAsset :: video_asset_path = %s", asset_info->asset_data.video_asset_path));
                    status = DL_OK;
                    break;
                }
                else if ((zone_id == DLPERSIST_GetPersistedIframeZoneID()) && (strstr(f_ad_catalog.catalog_data[catalog_index].module_name,".mpeg")))
                {
                    strcpy((char*)asset_info->asset_data.image_asset_path, (char*)DL_FFS_SCHEMA);
                    strcat((char*)asset_info->asset_data.image_asset_path,
                        (char*)f_ad_catalog.catalog_data[catalog_index].module_name);
                    asset_info->zone_id = DLPERSIST_GetPersistedIframeZoneID();
                    asset_info->asset_id = f_ad_catalog.catalog_data[catalog_index].module_id;
                    asset_info->asset_type = DL_ASSET_TYPE_IMAGE;
                    DL_DBG(("DLAPIGetAdAsset :: image_asset_path = %s", asset_info->asset_data.image_asset_path));
                    status = DL_OK;
                    break;
                }
            }
        }
    }
    else
    {
        DL_ERROR_DBG(("DLPERSIST_GetPersistedAssetInfo: Invalid parameters"));
    }

    return status;
}


DL_STATUS DLPERSIST_GetAdMetaData(DL_CONTROL_MODULE *control_module_base)
{
    DL_STATUS status = DL_ERROR;
    DL_CONTROL_MODULE_TYPE module_type;
    UBYTE catalog_index = 0;
    ULONG ad_asset_ffs_objtag = 0;
    UBYTE valid_meta_data_files = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};

    if(control_module_base != NULL)
    {
        for(module_type = DL_CONTROL_MODULE_TYPE_ADT;module_type < DL_CONTROL_MODULE_TYPE_MAX;module_type++)
        {
            for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
            {
                if((f_ad_catalog.catalog_data[catalog_index].entry_status == VALID) &&
                    (f_ad_catalog.catalog_data[catalog_index].module_type == DL_MODULE_TYPE_CONTROL) &&
                    (f_ad_catalog.catalog_data[catalog_index].module_sub_type == control_module_base[module_type].module_type))
                {
                    strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
                    strcat((char*)file_path,(char*)f_ad_catalog.catalog_data[catalog_index].module_name);
                    status = DLFILE_OFSOpen(file_path, &ad_asset_ffs_objtag, &control_module_base[module_type].module_size, "r");
                    if(status == DL_OK)
                    {
                        status = DLUTIL_Malloc(control_module_base[module_type].module_size,(void**)&control_module_base[module_type].module_data);
                        if(status == DL_OK)
                        {
                            status = DLFILE_OFSRead(ad_asset_ffs_objtag, control_module_base[module_type].module_data, &control_module_base[module_type].module_size);
                            if(status == DL_OK)
                            {
                                control_module_base[module_type].module_version = f_ad_catalog.catalog_data[catalog_index].module_id;
                                valid_meta_data_files++;
                            }
                            else
                            {
                                DLUTIL_Free((void**)&control_module_base[module_type].module_data);
                            }
                        }
                        status |= DLFILE_OFSClose(ad_asset_ffs_objtag);
                    }
                    break;
                }
            }
        }
     }

    DL_DBG(("DLPERSIST_GetAdMetaData : status = [%d]",status));
    return status;
}


DL_STATUS DLPERSIST_GetResidentAdMetaData(DL_CONTROL_MODULE *control_module)
{
    DL_STATUS status                        = DL_OK;
    ULONG default_objtag                    = 0;
    UBYTE module_type                       = DL_CONTROL_MODULE_TYPE_ADT;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};

    if(control_module != NULL)
    {
        for (; module_type < DL_CONTROL_MODULE_TYPE_MAX; module_type++)
        {
            strcpy((char*)file_path, (char*)DL_FILE_SCHEMA);
            strcat((char*)file_path, (char*)control_module[module_type].module_name);
            status = DLFILE_OFSOpenSync(file_path, &default_objtag,
                                            &control_module[module_type].module_size, "r",
                                            &(control_module[module_type].module_data));
            if (status == DL_OK)
            {
                control_module[module_type].module_version = 0;
                DLFILE_OFSClose(default_objtag);
            }
        }
    }
    return status;
}

DL_STATUS DLPERSIST_UpdateAdDatabaseWithPersistedAssetInfo(void)
{
    DL_STATUS status = DL_OK;
    ULONG ad_asset_ffs_objtag = 0;
    ULONG ad_asset_size = 0;
    UBYTE catalog_index = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};

    for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
    {
        if ((f_ad_catalog.catalog_data[catalog_index].entry_status == VALID) &&
            (f_ad_catalog.catalog_data[catalog_index].module_type == DL_MODULE_TYPE_RESOURCE) &&
            (f_ad_catalog.catalog_data[catalog_index].module_sub_type == DL_MODULE_TYPE_AD_IMAGE))
       {
            strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
            strcat((char*)file_path,(char*)f_ad_catalog.catalog_data[catalog_index].module_name);
            if(DL_OK == DLFILE_OFSOpen(file_path, &ad_asset_ffs_objtag, &ad_asset_size, "r"))
            {
                DLFILE_OFSClose(ad_asset_ffs_objtag);
                if(DL_OK != DLDATABASE_UpdateAssetInfo(f_ad_catalog.catalog_data[catalog_index].module_id,DL_ASSET_FETCH_STATUS_PERSISTED,
                                                                     NULL))
                {
                    f_ad_catalog.catalog_data[catalog_index].entry_status = INVALID;
                    DL_DBG(("DLPERSIST_UpdateAdDatabaseWithPersistedAssetInfo :: Asset not in the Ad DB... Deleting Asset id = 0x%x  module_name = %s",
                        f_ad_catalog.catalog_data[catalog_index].module_id,f_ad_catalog.catalog_data[catalog_index].module_name));
                    DLFILE_OFSDelete(file_path);
                }
                else
                {
                    DL_DBG(("DLPERSIST_UpdateAdDatabaseWithPersistedAssetInfo :: successfully updated path for Asset id = 0x%x module_name = %s",
                        f_ad_catalog.catalog_data[catalog_index].module_id,f_ad_catalog.catalog_data[catalog_index].module_name));
                }
            }
            DLUTIL_MemSet(file_path, 0, DL_MAX_FILENAME_LENGTH);
       }
    }

    DL_DBG(("DLPERSIST_UpdateAdDatabaseWithPersistedAssetInfo : status = [%d]",status));
    return status;
}

DL_STATUS DLPERSIST_DeleteFile(UBYTE* file_path)
{
    DL_STATUS status = DL_ERROR;
    UBYTE catalog_index = 0;
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};

    if (NULL != file_path)
    {
        if (0 == DLPERSIST_GetLockCount())
        {
            status = DL_OK;
            DLFILE_OFSDelete(file_path);
        }
        else
        {
            DL_DBG(("DLPERSIST_DeleteFile : file_path = [%s]",file_path));
            strcpy((char*)file_name, (char*)(file_path + strlen(DL_FFS_SCHEMA)));
            DL_DBG(("DLPERSIST_DeleteFile : file_name = [%s]",file_name));
            for (catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
            {
                if ((f_ad_catalog.catalog_data[catalog_index].entry_status == VALID) &&
                    (f_ad_catalog.catalog_data[catalog_index].module_type == DL_MODULE_TYPE_RESOURCE))
                {
                    if (0 == strcmp(f_ad_catalog.catalog_data[catalog_index].module_name,file_name))
                    {
                        f_ad_catalog.catalog_data[catalog_index].entry_status = INVALID;
                        status = DL_OK;
                        break;
                    }
                }
            }
        }
    }
    else
    {
        DL_ERROR_DBG(("DLPERSIST_DeleteFile: Invalid parameters"));
    }

    DL_DBG(("DLPERSIST_DeleteFile : status = [%d]",status));
    return status;
}


static DL_STATUS UpdateAdCatalog(void)
{
    DL_STATUS status = DL_OK;
    ULONG ad_catalog_objtag = 0;
    ULONG ad_catalog_size = 0;
    ULONG ad_asset_ffs_objtag = 0;
    ULONG ad_asset_size = 0;
    UBYTE catalog_index = 0;
    BOOLEAN is_catalog_updated = FALSE;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};

    for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
    {
        if ((f_ad_catalog.catalog_data[catalog_index].entry_status == VALID) &&
            (f_ad_catalog.catalog_data[catalog_index].module_type == DL_MODULE_TYPE_RESOURCE) &&
            (f_ad_catalog.catalog_data[catalog_index].module_sub_type == DL_MODULE_TYPE_AD_IMAGE))
       {
            strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
            strcat((char*)file_path,(char*)f_ad_catalog.catalog_data[catalog_index].module_name);
            if(DL_OK == DLFILE_OFSOpen(file_path, &ad_asset_ffs_objtag, &ad_asset_size, "r"))
            {
                DLFILE_OFSClose(ad_asset_ffs_objtag);
            }
            else
            {
                f_ad_catalog.catalog_data[catalog_index].entry_status = INVALID;
                is_catalog_updated = TRUE;
                DL_DBG(("UpdateAdCatalog :: Asset not in the FFS... Asset id = 0x%x  module_name = %s",
                    f_ad_catalog.catalog_data[catalog_index].module_id,f_ad_catalog.catalog_data[catalog_index].module_name));
            }
            DLUTIL_MemSet(file_path, 0, DL_MAX_FILENAME_LENGTH);
       }
       else if ((f_ad_catalog.catalog_data[catalog_index].entry_status == INVALID))
       {
            is_catalog_updated = TRUE;
       }
    }

    if(is_catalog_updated == TRUE)
    {
        DLPERSIST_DeleteInvalidAdAssets();
        status = DLFILE_OFSOpen(DL_CATALOG_NAME, &ad_catalog_objtag, &ad_catalog_size, "r+");
        status |= DLFILE_OFSWrite(ad_catalog_objtag, (const UBYTE *)&f_ad_catalog, sizeof(DL_PERSISTENCE_CATALOG));
        status |= DLFILE_OFSClose(ad_catalog_objtag);
    }

    DL_DBG(("UpdateAdCatalog : status = [%d]",status));
    return status;
}

static BOOLEAN IsMetaDataUpdated(DL_CONTROL_MODULE *control_module_base)
{
    BOOLEAN is_updated = FALSE;
    BOOLEAN is_found = FALSE;
    BOOLEAN valid_catalog_entry = FALSE;
    DL_CONTROL_MODULE_TYPE module_type;
    UBYTE catalog_index = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};
    ULONG ad_catalog_objtag = 0;
    ULONG ad_catalog_size = 0;

    if(control_module_base != NULL)
    {
        if ((NULL != DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_IMAGE, DL_ASSET_FETCH_STATUS_ALL)) ||
            (NULL != DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_VIDEO, DL_ASSET_FETCH_STATUS_ALL)))
        {
            for(module_type = DL_CONTROL_MODULE_TYPE_ADT;
			((module_type < DL_CONTROL_MODULE_TYPE_MAX));module_type++)
            {
                if (control_module_base[module_type].module_version != DL_INVALID_MODULE_VERSION)
                {
                    for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
                    {
                        if((f_ad_catalog.catalog_data[catalog_index].entry_status == VALID) &&
                            (f_ad_catalog.catalog_data[catalog_index].module_type == DL_MODULE_TYPE_CONTROL) &&
                            (f_ad_catalog.catalog_data[catalog_index].module_sub_type == control_module_base[module_type].module_type))
                        {
                            if(f_ad_catalog.catalog_data[catalog_index].module_id != control_module_base[module_type].module_version)
                            {
                                is_updated = TRUE;
                            }
                            is_found = TRUE;
                            break;
                        }
                    }

                    if(is_found == FALSE)
                    {
                        is_updated = TRUE;
                    }

                    if(is_updated == TRUE)
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            DL_DBG(("IsMetaDataUpdated :: There are no persistable assets in the Ad database.. No need to persist Meatadata"));
            is_updated = FALSE;

            /* Deleting exisiting persisted metadata if any.....*/
            for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
            {
                if(f_ad_catalog.catalog_data[catalog_index].entry_status == VALID)
                {
                    strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
                    strcat((char*)file_path,(char*)f_ad_catalog.catalog_data[catalog_index].module_name);
                    DLFILE_OFSDelete((const UBYTE *)file_path);

                    f_ad_catalog.catalog_data[catalog_index].entry_status  = EMPTY;

                    valid_catalog_entry = TRUE;
                }
            }

            if(valid_catalog_entry)
            {
                DLFILE_OFSOpen(DL_CATALOG_NAME, &ad_catalog_objtag, &ad_catalog_size, "r+");
                DLFILE_OFSWrite(ad_catalog_objtag, (const UBYTE *)&f_ad_catalog, sizeof(DL_PERSISTENCE_CATALOG));
                DLFILE_OFSClose(ad_catalog_objtag);
            }
        }
     }

    DL_DBG(("IsMetaDataUpdated : is_updated = [%d]",is_updated));
    return is_updated;
}

static BOOLEAN IsAssetDataUpdated(void)
{
    BOOLEAN is_updated = FALSE;
    DL_ASSET *dl_asset = NULL;

    dl_asset =  DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_IMAGE, DL_ASSET_FETCH_STATUS_ACQUIRED);
    if (NULL == dl_asset)
    {
        dl_asset =  DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_VIDEO, DL_ASSET_FETCH_STATUS_ACQUIRED);
    }

    if(dl_asset != NULL)
    {
         is_updated = TRUE;
    }

    DL_DBG(("IsAssetDataUpdated : is_updated = [%d]",is_updated));
    return is_updated;
}

static DL_STATUS PersistAdMetaData(DL_CONTROL_MODULE *control_module_base)
{
    DL_STATUS status = DL_ERROR;
    DL_CONTROL_MODULE_TYPE module_type;
    UBYTE catalog_index = 0;
    ULONG ad_catalog_objtag = 0;
    ULONG ad_catalog_size = 0;
    BOOLEAN update_metadata =FALSE;
    ULONG ad_metadata_ffs_objtag = 0;
    ULONG ad_metadata_module_size = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};
    UBYTE *applicable_campaign_data = NULL;
    ULONG applicable_campaign_size = 0;
    UBYTE *module_data = NULL;

    if(control_module_base != NULL)
    {
        status = DL_OK;
        for(module_type = DL_CONTROL_MODULE_TYPE_ADT;
		((status == DL_OK) && (module_type < DL_CONTROL_MODULE_TYPE_MAX));module_type++)
        {
            if (control_module_base[module_type].module_version != DL_INVALID_MODULE_VERSION)
            {
                update_metadata = FALSE;
                for(catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES;catalog_index++)
                {
                    if((f_ad_catalog.catalog_data[catalog_index].entry_status == VALID) &&
                        (f_ad_catalog.catalog_data[catalog_index].module_type == DL_MODULE_TYPE_CONTROL) &&
                        (f_ad_catalog.catalog_data[catalog_index].module_sub_type == control_module_base[module_type].module_type))
                    {
                        if(f_ad_catalog.catalog_data[catalog_index].module_id != control_module_base[module_type].module_version)
                        {
                            update_metadata = TRUE;
                        }
                        break;
                    }
                }

                if((update_metadata == TRUE) || (catalog_index == DL_MAX_NUM_PERSISTED_FILES))
                {
                    DL_DBG(("PersistAdMetaData :: module_type = %d is modified.... persisting",module_type));

                    if(catalog_index == DL_MAX_NUM_PERSISTED_FILES)
                    {
                        catalog_index = GetFreeIndexInAdCatalogTable();
                    }

                    if(catalog_index < DL_MAX_NUM_PERSISTED_FILES)
                    {
                        strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
                        strcat((char*)file_path,(char*)control_module_base[module_type].module_name);
                        DLFILE_OFSDelete((const UBYTE *)file_path);

                        ad_metadata_module_size = control_module_base[module_type].module_size;
                        module_data = control_module_base[module_type].module_data;

                        if (module_type == DL_CONTROL_MODULE_TYPE_CAMPAIGN)
                        {
                            status = DLDATABASE_PopulatePersistableCampaign(module_data, ad_metadata_module_size,
                                &applicable_campaign_data, &applicable_campaign_size);
                            module_data = applicable_campaign_data;
                            ad_metadata_module_size = applicable_campaign_size;
                        }

                        status = DLFILE_OFSOpen(file_path, &ad_metadata_ffs_objtag, &ad_metadata_module_size, "w");
                        status |= DLFILE_OFSWrite(ad_metadata_ffs_objtag, module_data, ad_metadata_module_size);
                        status |= DLFILE_OFSClose(ad_metadata_ffs_objtag);

                        if (module_type == DL_CONTROL_MODULE_TYPE_CAMPAIGN)
                        {
                            status = DLUTIL_Free((void**)&applicable_campaign_data);
                        }

                        if (status == DL_OK)
                        {
                            f_ad_catalog.catalog_data[catalog_index].entry_status = VALID;
                            f_ad_catalog.catalog_data[catalog_index].module_type = DL_MODULE_TYPE_CONTROL;
                            f_ad_catalog.catalog_data[catalog_index].module_sub_type = control_module_base[module_type].module_type;
                            f_ad_catalog.catalog_data[catalog_index].module_id = control_module_base[module_type].module_version;
                            strcpy((char *)f_ad_catalog.catalog_data[catalog_index].module_name,(char *)control_module_base[module_type].module_name);

                            status = DLFILE_OFSOpen(DL_CATALOG_NAME, &ad_catalog_objtag, &ad_catalog_size, "r+");
                            status |= DLFILE_OFSWrite(ad_catalog_objtag, (const UBYTE *)&f_ad_catalog, sizeof(DL_PERSISTENCE_CATALOG));
                            status |= DLFILE_OFSClose(ad_catalog_objtag);
                            if(status  != DL_OK)
                            {
                               DL_ERROR_DBG(("PersistAdMetaData : Not able to Update Catalog File with New Entry"));
                               DLFILE_OFSDelete((const UBYTE *)file_path);
                            }
                        }
                        else
                        {
                            DL_ERROR_DBG(("PersistAdMetaData : Not able to persist ad metadata"));
                        }
                    }
                    else
                    {
                        DL_ERROR_DBG(("PersistAdMetaData : Not able to find free entry in the Ad catalog"));
                    }
                }
                else
                {
                    DL_DBG(("PersistAdMetaData :: module_type = %d is not modified",module_type));
                }
            }
          }
    }

    DL_DBG(("PersistAdMetaData : status = [%d]",status));
    return status;
}

static DL_STATUS PersistAdAssetData(void)
{
    DL_STATUS status = DL_OK;
    DL_ASSET *dl_asset = NULL;

    do
    {
        dl_asset =  DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_IMAGE, DL_ASSET_FETCH_STATUS_ACQUIRED);
        if (NULL == dl_asset)
        {
            dl_asset = DLDATABASE_GetPersistableAsset(DL_ASSET_TYPE_VIDEO, DL_ASSET_FETCH_STATUS_ACQUIRED);
        }

        if(dl_asset != NULL)
        {
             status = PersistAdAsset(dl_asset);
        }
    }while((status == DL_OK) && (dl_asset != NULL));

    DL_DBG(("PersistAdAssetData : status = [%d]",status));
    return status;
}

static DL_STATUS CreateDefaultCatalogFile(void)
{
    DL_STATUS status = DL_ERROR;
    ULONG ad_catalog_objtag = 0;
    ULONG ad_catalog_size = sizeof(DL_PERSISTENCE_CATALOG);

    status = DLFILE_OFSOpen(DL_CATALOG_NAME, &ad_catalog_objtag, &ad_catalog_size, "w+");
    if(status == DL_OK)
    {
        f_ad_catalog.syntax_ver = 0;
        status = DLUTIL_MemSet(&f_ad_catalog.catalog_data, 0, sizeof(DL_PERSISTENCE_CATALOG_DATA)*DL_MAX_NUM_PERSISTED_FILES);
        UpdateCatalogWithPersistedIFrame();
        status |= DLFILE_OFSWrite(ad_catalog_objtag, (const UBYTE *)&f_ad_catalog,ad_catalog_size);
        status |= DLFILE_OFSClose(ad_catalog_objtag);
        f_is_ad_catalog_created = TRUE;
    }
    return status;
}

static void UpdateCatalogWithPersistedIFrame(void)
{
    DL_STATUS status = DL_ERROR;
    ULONG ad_catalog_objtag = 0;
    ULONG ad_catalog_size = 0;
    UBYTE *catalog_data = NULL;

    status = DLFILE_OFSOpen(DL_LEGACY_CATALOG_NAME,&ad_catalog_objtag,&ad_catalog_size,"r");
    if(status == DL_OK)
    {
        status = DLUTIL_Malloc(ad_catalog_size, (void**)&catalog_data);
        if(status == DL_OK)
        {
            status = DLFILE_OFSRead(ad_catalog_objtag, catalog_data, &ad_catalog_size);
            if((status == DL_OK) && (catalog_data[0] == TRUE))
            {
                f_ad_catalog.catalog_data[0].entry_status = VALID;
                f_ad_catalog.catalog_data[0].module_type = DL_MODULE_TYPE_RESOURCE;
                f_ad_catalog.catalog_data[0].module_sub_type = DL_MODULE_TYPE_AD_IMAGE;
                memcpy(&f_ad_catalog.catalog_data[0].module_id,&catalog_data[ad_catalog_size - 4], DL_32_BIT_UNSIGNED_INT_DATA_TYPE_BYTES);
                strcpy((char *)f_ad_catalog.catalog_data[0].module_name,DL_LEGACY_FFS_IFRAME_URL);
                f_persisted_iframe_asset_id = f_ad_catalog.catalog_data[0].module_id;
            }
            DLUTIL_Free((void**)&catalog_data);
        }
        DLFILE_OFSClose(ad_catalog_objtag);
        DLFILE_OFSDelete(DL_LEGACY_CATALOG_NAME);
    }
}

/* Get File info from BFS and store in FFS */
static DL_STATUS PersistAdAsset(DL_ASSET *dl_asset)
{
    DL_STATUS status = DL_OK;
    UBYTE *ad_asset_data = NULL;
    ULONG ad_asset_size = 0;
    UBYTE catalog_index = 0;
    ULONG ad_catalog_size = 0;
    ULONG ad_asset_ffs_objtag = 0;
    ULONG ad_asset_bfs_objtag = 0;
    ULONG ad_catalog_objtag = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};
    UBYTE file_name[DL_MAX_FILENAME_LENGTH] = {0};

    if (dl_asset != NULL)
    {
       

       
#ifndef FEATURE_TMPFS_SUPPORT /*sunilsas: for epg ads*/
                       strcpy((char*)file_name,(char *)DL_BFS_SCHEMA);
                       strcat((char*)file_name,(char *)DL_BFS_PARTITION); 
#else
                       strcpy((char*)file_name,(char *)DL_TMPFS_SCHEMA);
                       strcat((char*)file_name,(char *)g_storage_info.path_name);

#endif /* FEATURE_TMPFS_SUPPORT */
        if ((DL_ASSET_TYPE_IMAGE == dl_asset->asset_type) && (dl_asset->asset.image_asset != NULL))
        {
            strncat((char *)file_name, (char *)dl_asset->asset.image_asset->file_name,
                dl_asset->asset.image_asset->file_name_length);
        }
        else if ((DL_ASSET_TYPE_VIDEO == dl_asset->asset_type) && (dl_asset->asset.video_asset != NULL))
        {
            strncat((char *)file_name, (char *)dl_asset->asset.video_asset->file_name,
                dl_asset->asset.video_asset->file_name_length);
        }
        else
        {
            status = DL_ILLEGAL_PARAMETER;
            DL_DBG(("PersistAdAsset : Invalid parameters"));
        }

        if (DL_OK == status)
        {
            DL_DBG(("PersistAdAsset :: Persisting Ad Asset ID[0x%x] Name[%s]",dl_asset->asset_id,file_name));
        /* Read BFS data */
            status = DLFILE_OFSOpen(file_name,&ad_asset_bfs_objtag,&ad_asset_size,"r");
        if (DL_OK == status)
        {
            status = DLUTIL_Malloc(ad_asset_size, (void**)&ad_asset_data);
            if (status == DL_OK)
            {
                status |= DLFILE_OFSRead(ad_asset_bfs_objtag, ad_asset_data, &ad_asset_size);
            }
            else
            {
               DL_ERROR_DBG(("PersistAdAsset : Malloc Failed size[%u]",ad_asset_size));
            }
            status |= DLFILE_OFSClose(ad_asset_bfs_objtag);
            DL_DBG(("PersistAdAsset : BFS Closed status[%d]",status));

            /* Invalid Catalog, Update Iframe in FFS and then make Catalog Valid */
            if (status == DL_OK)
            {
                if(DL_MAX_NUM_PERSISTED_FILES > (catalog_index = GetFreeIndexInAdCatalogTable()))
                {
                    f_ad_catalog.catalog_data[catalog_index].entry_status = INVALID;
                    f_ad_catalog.catalog_data[catalog_index].module_type = DL_MODULE_TYPE_RESOURCE;
                    f_ad_catalog.catalog_data[catalog_index].module_sub_type = DL_MODULE_TYPE_AD_IMAGE;
                    f_ad_catalog.catalog_data[catalog_index].module_id = dl_asset->asset_id;

#ifdef FEATURE_TMPFS_SUPPORT /* TMPFS support for Ads */
                    strcpy((char *)f_ad_catalog.catalog_data[catalog_index].module_name,
                                (char *)file_name + strlen(DL_TMPFS_SCHEMA) + strlen(g_storage_info.path_name));
#else
                    strcpy((char *)f_ad_catalog.catalog_data[catalog_index].module_name,
                                (char *)file_name + strlen(DL_BFS_SCHEMA) + strlen(DL_BFS_PARTITION));
#endif /* FEATURE_TMPFS_SUPPORT */

                    status = DLFILE_OFSOpen(DL_CATALOG_NAME, &ad_catalog_objtag, &ad_catalog_size, "r+");
                    status |= DLFILE_OFSWrite(ad_catalog_objtag, (const UBYTE *)&f_ad_catalog, sizeof(DL_PERSISTENCE_CATALOG));
                    status |= DLFILE_OFSClose(ad_catalog_objtag);
                    if(status == DL_OK)
                    {
                        strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
                        strcat((char*)file_path,(char*)f_ad_catalog.catalog_data[catalog_index].module_name);
                        status = DLFILE_OFSOpen(file_path, &ad_asset_ffs_objtag, &ad_asset_size, "w");
                        status |= DLFILE_OFSWrite(ad_asset_ffs_objtag, ad_asset_data, ad_asset_size);
                        status |= DLFILE_OFSClose(ad_asset_ffs_objtag);
                        if(status == DL_OK)
                        {
                            f_ad_catalog.catalog_data[catalog_index].entry_status = VALID;
                            /* Open catalog again to make catalog VALID */
                            status = DLFILE_OFSOpen(DL_CATALOG_NAME, &ad_catalog_objtag, &ad_catalog_size, "r+");
                            status |= DLFILE_OFSWrite(ad_catalog_objtag, (const UBYTE *)&f_ad_catalog, sizeof(DL_PERSISTENCE_CATALOG));
                            status |= DLFILE_OFSClose(ad_catalog_objtag);
                            if(status == DL_OK)
                            {
                                /* IFrame successfully updated in FFS. Remove IFrame from BFS */
                                    status = DLFILE_OFSDelete(file_name);
                                    status |= DLDATABASE_UpdateAssetInfo(dl_asset->asset_id,
                                                DL_ASSET_FETCH_STATUS_PERSISTED,
                                                NULL);
                            }
                            else
                            {
                                f_ad_catalog.catalog_data[catalog_index].entry_status = INVALID;
                                DL_ERROR_DBG(("PersistAdAsset : Not able to update Catalog File"));
                            }
                        }
                        else
                        {
                            DL_ERROR_DBG(("PersistAdAsset : Not able to persist ad asset"));
                        }
                    }
                    else
                    {
                       f_ad_catalog.catalog_data[catalog_index].entry_status = EMPTY;
                       DL_ERROR_DBG(("PersistAdAsset : Not able to Update Catalog File with New Entry"));
                    }
                }
                else
                {
                    DL_ERROR_DBG(("PersistAdAsset : No free entries available in the ad catalog"));
                }
                DLUTIL_Free((void **)&ad_asset_data);
            }
            else
            {
                DL_ERROR_DBG(("PersistAdAsset : Not able get ad asset data from BFS"));
            }
        }
        else
        {
           DL_ERROR_DBG(("PersistAdAsset : Not able to Open Ad Asset from BFS"));
        }
    }
    }
    else
    {
        status = DL_ILLEGAL_PARAMETER;
        DL_DBG(("PersistAdAsset : Invalid parameters"));
    }
    DL_DBG(("PersistAdAsset : status = [%d]",status));
    return status;
}

/* Get empty index in saved catalog table */
static UBYTE GetFreeIndexInAdCatalogTable(void)
{
    UBYTE catalog_index = 0;
    UBYTE found_index = DL_MAX_NUM_PERSISTED_FILES;

    DL_DBG(("GetFreeIndexInAdCatalogTable :: "));

    for (catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES; catalog_index++)
    {
        if (EMPTY == f_ad_catalog.catalog_data[catalog_index].entry_status)
        {
            found_index = catalog_index;
            break;
        }
    }

    DL_DBG(("GetFreeIndexInAdCatalogTable :: catalog_index = %d", catalog_index));
    return found_index;
}

void DLPERSIST_DeleteInvalidAdAssets(void)
{
    UBYTE catalog_index = 0;
    UBYTE file_path[DL_MAX_FILENAME_LENGTH] = {0};

    for (catalog_index = 0; catalog_index < DL_MAX_NUM_PERSISTED_FILES; catalog_index++)
    {
        if (f_ad_catalog.catalog_data[catalog_index].entry_status == INVALID)
        {
            strcpy((char*)file_path,(char*)DL_FFS_SCHEMA);
            strcat((char*)file_path,(char*)f_ad_catalog.catalog_data[catalog_index].module_name);
            DLFILE_OFSDelete(file_path);
            DLUTIL_MemSet(&file_path, 0, DL_MAX_FILENAME_LENGTH);
            f_ad_catalog.catalog_data[catalog_index].entry_status = EMPTY;
        }
    }
}

