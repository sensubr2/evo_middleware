/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  GirgitManager                                       *
*  Task/Module Name    :  persistencecontroller                               *
*  File Name           :  persistencecontroller.c                             *
*  Author              :  Prithvi Ramakrishnan                                *
*  Originated          :                                                      *
*                                                                             *
*  Description         :                                                      *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:           $$Author:                   $$Date:                 $ *
*                                                                             *
*******************************************************************************/

#include "gimtypes.h"
#include "gimadapter.h"
#include "gimutil.h"
#include "girgitmanager.h"
#include "girgitcontrol.h"
#include "gimutil.h"
#include "girgitconfig.h"
#include "loaderfactory.h"
#include "girgitparser.h"
#include "skinloader.h"
#include "skincatalogloader.h"
#include "updatemanager.h"
#include "persistencecontroller.h"

#if (defined _DEBUG  || defined WIN32)
    #define GiM_DBG(params)  GiM_PERSISTENCECONTROLLER_DBG(params)
#else
    #define GiM_DBG(params)
#endif

#define RESIDENT_THEME_CATALOG_URL          GiM_GetResidentThemeCatalogURL()
#define PERSISTENCE_LOCATION                DATA_SOURCE_FFS

/* number of file open count */
static USHORT file_open_count = 0;

static ULONG  f_pc_handle = 0;

/* Skin list populated to service get list request */
static PERSISTENCE_SKIN_LIST f_skin_list  = {0};

static PERSISTENCECONTROLLER_STATE f_pc_state;

static persistencecontrollerStatusHandlerCbk f_persistencecontroller_status_cbk = NULL;

static UBYTE f_persistence_location = DATA_SOURCE_LAST;

static UBYTE f_persistence_skin_catalog_url[GiM_MAX_URI_SIZE] = {0};

static UBYTE f_persistence_master_theme_catalog_url[GiM_MAX_URI_SIZE] = {0};

static void notifyPersistenceControllerCbk(PERSISTENCE_NOTIFICATION notification,ULONG payload);

static void setPrimaryState(E_PRIMARY_STATE state);

static void setSecondaryState(E_SECONDARY_STATE state);

static GiM_STATUS initCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload);

static GiM_STATUS initializeResidentCatalogs(ULONG file_size, UBYTE *file_data);

static GiM_STATUS initializeResidentMasterThemeCatalog(ULONG file_size, UBYTE *file_data);

static GiM_STATUS initializeResidentSkinCatalog(ULONG file_size, UBYTE *file_data);

/* Update Resident catalog with user selected skins from NVRAM */
static void updateActiveResidentThemeInfo(void);

static UBYTE getNumberOfPersistedUpdates(void);

static GiM_STATUS read_ctrl_validlist(ULONG payload);

static GiM_STATUS addValidSkinToList(SKIN_CATALOG_ENTRY *catalog_info);

static ULONG getSupportedResolutions(void);

static GiM_STATUS getFileDataToPersist(_in_ SKIN_LOADER* skin_loader,_out_ UBYTE** file_data,_out_ ULONG* file_size);

#ifdef FEATURE_GIRGIT_PERSISTENCE

static ULONG f_temp_catalog_index = GiM_INVLID_HANDLE;

static UBYTE f_config_url[GiM_MAX_URI_SIZE] = {0};

static UBYTE f_file_path[GiM_MAX_FILE_NAME_LENGTH];

static BOOLEAN f_persist_create_space_done = FALSE;

static BOOLEAN f_persist_delete_unsused_skin = FALSE;

static ULONG f_current_file_index = 0, f_current_resolution_index = 0, f_current_platform_index = 0 ;

/* ************************** */
/* Static functions for Skin Catalog */
/* ************************** */

/* read from file resident / saved and fill the catalog table */
static GiM_STATUS initializePersistedSkinCatalogTableFromFileData(ULONG file_handle,ULONG file_size, UBYTE *file_data);

/* Create catalog file for the first time */
static GiM_STATUS createDefaultCatalogFile(void);

/* Get empty index in catalog table */
static LONG getFreeIndexInCatalogTable(void);

/* Check if skin id present in catalog table */
static LONG getIndexOfSkinInCatalog(E_GiM_SKIN_CATEGORY skin_type, ULONG *storage_type);

/* When GID changes invalidate persisted skins & update header */
static void invalidateSavedSkinCatalog(SKIN_CATALOG *skin_catalog,E_GiM_SKIN_CATEGORY skin_type);

static GiM_STATUS persistSkin(GiM_LOADER *gim_loader);

static GiM_STATUS persistSkinHandler(E_GiM_NOTIFICATION reason, ULONG payload);

static GiM_STATUS storeFiles(void);

/* check if skin persistable type, then check if save catalog file exists, else create */
static BOOLEAN isSkinPersistable(E_GiM_SKIN_CATEGORY skin_type);

static GiM_STATUS persistControlFile(_in_ ULONG file_handle,UBYTE* config_url);

static GiM_STATUS persistConfigFile(_in_ ULONG file_handle);

/* get a unique control file name */
static void makeControlFileName(UBYTE *theme_name, UBYTE *file_url);

/* get a unique config file name */
static void makeConfigFileName(UBYTE *theme_name, UBYTE *file_name);

/* persist resource files */
static GiM_STATUS persistResourceFiles(void);

/* At init or when no space, delete invalid persisted skins */
static GiM_STATUS deleteInvalidSkins(void);

static GiM_STATUS deleteSkinWrapper(GiM_LOADER *gim_loader);

/* Deletes all files for a skin entry in persistence */
static GiM_STATUS deleteSkin(void);

/* Action to be taken after delete, to delete next skin, or inform completion */
static GiM_STATUS deleteDone(void);


static GiM_STATUS deleteSkinCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload);

/* **************************** */
/* Static functions for Theme Catalog */
/* **************************** */

static GiM_STATUS initializePersistedMasterThemeCatalogTableFromFileData(ULONG file_size, UBYTE *file_data);
#ifdef PERSIST_SKIN_CATALOG
static UBYTE getFreeIndexOfThemeCatalogInMTC(UBYTE mtc_location);

static UBYTE getIndexofThemeCatalogInMTC(ULONG theme_catalog_id);

static void setNextInvalidThemeCatalogIndex(void);

static BOOLEAN isThemeCatalogPersistable(void);

static GiM_STATUS persistThemeCatalog(GiM_LOADER *gim_loader);

static GiM_STATUS persistThemeCatalogHandler(E_GiM_NOTIFICATION reason, ULONG payload);

static GiM_STATUS deleteThemeCatalogWrapper(GiM_LOADER *gim_loader);

static GiM_STATUS deleteThemeCatalog(void);

static GiM_STATUS deleteInvalidThemeCatalogs(void);

static GiM_STATUS deleteThemeCatalogCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload);

static E_DATA_SOURCE getDataSource(GIRGIT_LOCATOR girgit_locator);
#endif

static GiM_STATUS persistCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload);

static GiM_STATUS deleteCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload);

static GiM_STATUS tdtCallbackHandler(E_GiM_NOTIFICATION reason, ULONG payload);

static GiM_STATUS resourcefile_persist_handler(ULONG payload);

static GiM_STATUS resourcefile_delete_handler(ULONG payload, SKIN_CONFIG* skin_config);

static GiM_STATUS deleteResourceFiles(SKIN_CONFIG* skin_config);

static GiM_STATUS handleTimeNotificationForSkinCatalog(void);

static GiM_STATUS handleTimeNotificationForThemeCatalog(void);

static void FreeSkinConfig(SKIN_CONFIG* skin_config);

static GiM_STATUS readSkinCatalog(UBYTE* file_data, ULONG file_size,SKIN_CATALOG *skin_catalog);

static BOOLEAN isGiMFile(UBYTE *file_name);
#endif


/*******************************************************************************************************
                                External Functions
*******************************************************************************************************/

GiM_STATUS PERSISTENCECONTROLLER_Init(_in_ persistencecontrollerStatusHandlerCbk status_handler)
{
    GiM_STATUS status       = GiM_ERROR;
    ULONG      file_handle  = 0;

    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_Init()"));
    GiM_DBG(("PERSISTENCECONTROLLER_Init :: status_handler = 0x%x", status_handler));

    setPrimaryState(PRIMARY_STATE_INIT);
    setSecondaryState(INIT_STATE_LAST);

    if (NULL != status_handler)
    {
        f_persistencecontroller_status_cbk =  status_handler;
    }

    f_pc_handle = GiMUtil_GenerateHandle();

    GiM_DBG(("PERSISTENCECONTROLLER_Init :: opening the Resident catalog URL"));
    if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile((UBYTE*)RESIDENT_THEME_CATALOG_URL,
                    (UBYTE*) "r", 0, f_pc_handle,PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
    {
        GiM_DBG(("PERSISTENCECONTROLLER_Init : GIM_FILESYSTEM_OpenFile failed"));
        status = GiM_ERROR;
        setPrimaryState(PRIMARY_STATE_INVALID);
    }
    else
    {
        f_persistence_location = PERSISTENCE_LOCATION;
        GIM_FILESYSTEM_makeFileURLfromFileName(f_persistence_location,(UBYTE*)"skin_catalog.bin",f_persistence_skin_catalog_url);
        GIM_FILESYSTEM_makeFileURLfromFileName(f_persistence_location,(UBYTE*)"master_theme_catalog.bin",f_persistence_master_theme_catalog_url);
        setSecondaryState(INIT_STATE_OPEN_RESIDENT_THEME_CATALOG_FILE);
    }

    GiM_DBG(("PERSISTENCECONTROLLER_Init :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_Init()"));

    return status;
}

void PERSISTENCECONTROLLER_UnInit(void)
{
    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_UnInit()"));
    GiM_DBG(("PERSISTENCECONTROLLER_UnInit :: "));

    if (NULL != f_persistencecontroller_status_cbk)
    {
        f_persistencecontroller_status_cbk = NULL;
        setPrimaryState(PRIMARY_STATE_INVALID);
    }

    GiM_DBG(("PERSISTENCECONTROLLER_UnInit :: "));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_UnInit()"));
}

GiM_STATUS PERSISTENCECONTROLLER_GetListOfUpdates(void)
{
    GiM_STATUS  status        = GiM_ERROR;
    UBYTE       skin_index    = 0;
    UBYTE       catalog_index = 0;
    ULONG       file_handle   = 0;

    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_GetListOfUpdates()"));
    GiM_DBG(("PERSISTENCECONTROLLER_GetListOfUpdates :: "));

    if (0 >= (f_skin_list.no_of_control = getNumberOfPersistedUpdates()))
    {
        GiM_DBG(("PERSISTENCECONTROLLER_GetListOfUpdates : No of skin Zero"));
        status  = GiM_ERROR;
    }
    else if (GiM_OK != GiM_Malloc(sizeof(GIRGIT_CONTROL) * f_skin_list.no_of_control,
                                  (void**)(&f_skin_list.control_list)))
    {
        GiM_FATAL_DBG(("PERSISTENCECONTROLLER_GetListOfUpdates : Malloc failed"));
        status  = GiM_ERROR;
    }
    else
    {
        setSecondaryState(GET_UPDATE_LIST_LAST);
        setPrimaryState(PRIMARY_STATE_GET_UPDATE_LIST);

        file_open_count = 0;

        for(catalog_index = 0; catalog_index < DATA_SOURCE_LAST; catalog_index++)
        {
            for (skin_index = 0; skin_index < GiM_MAX_SKIN; skin_index++)
            {
                if(VALID_ACTIVE == f_pc_state.skin_catalog[catalog_index].catalog_info[skin_index].skin_status)
                {
                    if(catalog_index == DATA_SOURCE_FLASH)
                    {
                        status = addValidSkinToList(&f_pc_state.skin_catalog[catalog_index].catalog_info[skin_index]);
                        if(status != GiM_OK)
                        {
                            f_skin_list.no_of_control--;
                        }
                    }
                    else if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_pc_state.skin_catalog[catalog_index].catalog_info[skin_index].ctrl_uri,
                                    (UBYTE*) "r",  0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                     {
                        /* Ignoring errors to get best effort results */
                        GiM_DBG(("PERSISTENCECONTROLLER_GetListOfUpdates : GIM_FILESYSTEM_OpenFile failed %s", GiMLOG_Status(status)));
                        /* No need to wait for this file notification */
                        f_skin_list.no_of_control--;
                        if (f_skin_list.no_of_control == file_open_count)
                        {
                            setSecondaryState(SECONDARY_STATE_DONE);
                            GiM_DBG(("addValidSkinToList :: Success in getting all %d control entries",
                                                            f_skin_list.no_of_control));

                            GiM_Free((void **)(&f_skin_list.control_list));
                            f_skin_list.no_of_control = 0;
                        }
                    }
                }
            }
        }

        status = GiM_OK;
    }

    GiM_DBG(("PERSISTENCECONTROLLER_GetListOfUpdates :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_GetListOfUpdates()"));

    return status;
}

#ifdef FEATURE_GIRGIT_PERSISTENCE
GiM_STATUS PERSISTENCECONTROLLER_Persist(_in_ ULONG loader_id)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER *loader  = NULL;

    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_Persist ::"));
    GiM_DBG(("PERSISTENCECONTROLLER_Persist :: loader_id = 0x%x", loader_id));

    status = LOADERFACTORY_GetLoader(loader_id, &loader);
    if((GiM_OK == status) && (NULL != loader))
    {
        GiM_DBG(("PERSISTENCECONTROLLER_Persist :: loader_type = %s", GiMLOG_LoaderType(loader->loader_type)));
        switch(loader->loader_type)
        {
            case LOADER_SKIN:
                    status = persistSkin(loader);
                break;

            default:
                break;
        }
    }
    else
    {
        GiM_DBG(("PERSISTENCECONTROLLER_Persist :: Invalid loader ID [0x%x], status [%s]", loader_id, GiMLOG_Status(status)));
    }

    GiM_DBG(("PERSISTENCECONTROLLER_Persist :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_Persist ::"));
    return status;
}

GiM_STATUS PERSISTENCECONTROLLER_Delete(_in_ ULONG loader_id)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_LOADER *loader  = NULL;

    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_Delete()"));
    GiM_DBG(("PERSISTENCECONTROLLER_Delete :: loader_id = 0x%x", loader_id));

    status = LOADERFACTORY_GetLoader(loader_id, &loader);
    if((GiM_OK == status) && (NULL != loader))
    {
        GiM_DBG(("PERSISTENCECONTROLLER_Delete :: loader_type = %d", loader->loader_type));
        switch(loader->loader_type)
        {
            case LOADER_SKIN:
                    status = deleteSkinWrapper(loader);
                break;

            default:
                break;
        }
    }
    else
    {
        GiM_DBG(("PERSISTENCECONTROLLER_Delete :: Invalid loader ID [] status []", loader_id, status));
    }
    GiM_DBG(("PERSISTENCECONTROLLER_Delete :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_Delete ::"));
    return status;
}

GiM_STATUS PERSISTENCECONTROLLER_GetListOfThemeCatalogs(PERSISTENCE_THEMECATALOG_LIST *p_catalog_list)
{
    GiM_STATUS  status        = GiM_ERROR;
    UBYTE       mtc_index     = 0;
    UBYTE       catalog_index = 0;
    UBYTE       catalog_count = 0;

    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_GetListOfThemeCatalogs()"));
    GiM_DBG(("PERSISTENCECONTROLLER_GetListOfThemeCatalogs :: p_catalog_list = 0x%x", p_catalog_list));

    if(NULL != p_catalog_list)
    {
        for( mtc_index = 0; mtc_index < DATA_SOURCE_LAST; mtc_index++)
        {
            for(catalog_index = 0; catalog_index < GiM_MAX_THEME_CATALOG_ENTRY; catalog_index++)
            {
                if(EMPTY != f_pc_state.master_theme_catalog[mtc_index].catalog_info[catalog_index].themecatalog_status)
                {
                    p_catalog_list->catalog_info[catalog_count].src_location = f_pc_state.master_theme_catalog[mtc_index].catalog_info[catalog_index].src_location;
                    p_catalog_list->catalog_info[catalog_count].locator.mode = GIRGIT_LOCATE_MODE_URI_REF;
                    status = GiM_StrLen(f_pc_state.master_theme_catalog[mtc_index].catalog_info[catalog_index].themecatalog_uri,
                            (USHORT *)&p_catalog_list->catalog_info[catalog_count].locator.loc.uri.uriLen);
                    if((GiM_OK == GiM_OK) && (p_catalog_list->catalog_info[catalog_count].locator.loc.uri.uriLen > 0))
                    {
                        status = GiM_MemCpy(p_catalog_list->catalog_info[catalog_count].locator.loc.uri.URI,
                                    f_pc_state.master_theme_catalog[mtc_index].catalog_info[catalog_index].themecatalog_uri,
                                    p_catalog_list->catalog_info[catalog_count].locator.loc.uri.uriLen);
                        if(GiM_OK == status)
                        {
                            catalog_count += 1;
                        }
                    }
                }
            }
        }
        p_catalog_list->no_of_themecatalogs = catalog_count;
    }
    else
    {
        GiM_DBG(("PERSISTENCECONTROLLER_GetListOfThemeCatalogs :: <Null pointer has been passed>"));
    }

    GiM_DBG(("PERSISTENCECONTROLLER_GetListOfThemeCatalogs :: No. of ThemeCatalog persisted = %d", catalog_count));
    GiM_DBG(("PERSISTENCECONTROLLER_GetListOfThemeCatalogs :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_GetListOfThemeCatalogs()"));

    return status;
}

GiM_STATUS PERSISTENCECONTROLLER_HandleTimeNotification(void)
{
    GiM_STATUS status       = GiM_ERROR;

    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_HandleTimeNotification()"));
    GiM_DBG(("PERSISTENCECONTROLLER_HandleTimeNotification :: "));

    status = handleTimeNotificationForSkinCatalog();
    if(GiM_ASYNCHRONOUS != status)
    {
        status = handleTimeNotificationForThemeCatalog();
    }

    GiM_DBG(("PERSISTENCECONTROLLER_HandleTimeNotification :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_HandleTimeNotification()"));
    return status;
}

/* This API returns information about EPG Update if available in the STB.
 * Logic as follows:
 *      1. Read the GID from resident_theme_catalog.bin.
 *       2. Open skin_catalog.bin and read control file URL.
 *       3. Open control file and read GID and skin_config.bin file URL.
 *           - Check if it's GID matches with the GID obtained in Step 1. If it does not match return ERROR.
 *       4. Read EPG Update URL from skin_config.bin (it's nothing but the TestApp.fdr's URL)
 *       5. Read other data (is_compressed and uncompressed_size), populate and return gim_epg_update_info.
 */
 GiM_STATUS PERSISTENCECONTROLLER_GetEpgUpdateInfo(GiM_EPG_UDPATE_INFO* gim_epg_update_info)
{
    GiM_STATUS gim_status = GiM_ERROR;
    UBYTE persistence_skin_catalog_url[GiM_MAX_URI_SIZE];
    GiM_TAG file_handle = 0;
    ULONG file_size = 0;
    UBYTE* file_data = NULL;
    SKIN_CATALOG skin_catalog;
    GIRGIT_CONTROL girgit_control;
    GIRGIT_CONFIG girgit_config;

    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_GetEpgUpdateInfo() ::"));

    GIM_FILESYSTEM_makeFileURLfromFileName(PERSISTENCE_LOCATION,(UBYTE*)"skin_catalog.bin", persistence_skin_catalog_url);

    /* Open resident_theme_catalog.bin to read GID and Project Version of the Base Image */
    gim_status = GIM_FILESYSTEM_OpenFile_Sync(RESIDENT_THEME_CATALOG_URL, (UBYTE*)"r", &file_data, &file_size, &file_handle);
    if(gim_status == GiM_OK)
    {
        /* Parse resident_theme_catalog.bin - Store GID and Project Version in girgit_control */
        gim_status = GIRGITPARSER_ParseControlContent(file_data, file_size, &girgit_control);
        GIM_FILESYSTEM_CloseFile(file_handle);
        if(gim_status == GiM_OK)
        {
            /* Open skin_catalog.bin to locate the control file URL */
            gim_status = GIM_FILESYSTEM_OpenFile_Sync(persistence_skin_catalog_url, (UBYTE*)"r", &file_data, &file_size, &file_handle);
            if(gim_status == GiM_OK)
            {   
                /* Read control file URL and store it in skin_catalog */
                gim_status = readSkinCatalog(file_data, file_size, &skin_catalog);
                GiM_Free((void**)&file_data);
                GIM_FILESYSTEM_CloseFile(file_handle);

                /* Proceed further only if GID and Project Version match.
                 * This is to handle a case where there is an EU available, and later on a new OTA image is applied.
                 * In this case, while booting up, the Fdr in the new OTA image should be booted, not the EU one.
                 */
                if((gim_status == GiM_OK) && 
                    (((THEME_INFO*)girgit_control.control.skin_catalog_control.skin_info)[0].skin_control.project_info.project_id == skin_catalog.header.GID_id) &&
                    (((THEME_INFO*)girgit_control.control.skin_catalog_control.skin_info)[0].skin_control.project_info.project_version == skin_catalog.header.GID_version))
                {
                    int skin_index = 0;
                    for (skin_index = 0; skin_index < GiM_MAX_SKIN; skin_index++)
                    {
                        if((VALID_ACTIVE == skin_catalog.catalog_info[skin_index].skin_status) &&
                            (SKIN_BASE_EPG_UPDATE == skin_catalog.catalog_info[skin_index].skin_type))
                        {
                            /* Read the control file to get skin_config.bin location */
                            gim_status = GIM_FILESYSTEM_OpenFile_Sync(skin_catalog.catalog_info[skin_index].ctrl_uri, (UBYTE*)"r", &file_data,&file_size,&file_handle);
                            if(gim_status == GiM_OK)
                            {
                                /* Parse the control file and store the skin_config.bin location in girgit_control */
                                gim_status = GIRGITPARSER_ParseControlContent(file_data, file_size, &girgit_control);
                                GiM_Free((void**)&file_data);
                                GIM_FILESYSTEM_CloseFile(file_handle);
                                
                                if(gim_status == GiM_OK) {
                                    /* Read skin_config.bin */
                                    gim_status = GIM_FILESYSTEM_OpenFile_Sync(girgit_control.control.skin_control.girgit_locator.loc.uri.URI, (UBYTE*)"r", &file_data, &file_size, &file_handle);
                                    if(gim_status == GiM_OK)
                                    {
                                        /* Parse skin_config.bin and read it into girgit_config */
                                        gim_status = GIRGITPARSER_ParseConfigContent(file_data, file_size, &girgit_config);
                                        GiM_Free((void**)&file_data);
                                        GIM_FILESYSTEM_CloseFile(file_handle);
                                        
                                        if(gim_status == GiM_OK) 
                                        {
                                            /* Get the App URL from skin_config (that contains App Name) and girgit_control (contains the base folder name) */
                                            gim_status = UPDATEMANAGER_PopulateEpgUpdateInfo(&girgit_config.config.skin_config, girgit_control.control.skin_control.girgit_locator.loc.uri.URI, gim_epg_update_info);
                                        }                               
                                    }
                                }
                            }
                            break;
                        }
                        else
                        {
                            gim_status = GiM_ERROR;
                        }
                    }
                    if(gim_status == GiM_ERROR)
                    {
                        if((GIRGIT_CONTROL_SKIN_CATALOG == girgit_control.type) &&
                           (NULL != girgit_control.control.skin_catalog_control.skin_info)){
                            GiM_Free((void**)&girgit_control.control.skin_catalog_control.skin_info);
                        }
                    }
                }   
                else
                {
                    if((GIRGIT_CONTROL_SKIN_CATALOG == girgit_control.type) &&
                       (NULL != girgit_control.control.skin_catalog_control.skin_info)){
                        GiM_Free((void**)&girgit_control.control.skin_catalog_control.skin_info);
                    }
                    gim_status = GiM_ERROR;
                    GiM_ERROR_DBG(("PERSISTENCECONTROLLER_GetEpgUpdateInfo :: Invalid Skin Catalog"));                  
                }
            }
            else 
            {
                if((GIRGIT_CONTROL_SKIN_CATALOG == girgit_control.type) &&
                       (NULL != girgit_control.control.skin_catalog_control.skin_info)){
                    GiM_Free((void**)&girgit_control.control.skin_catalog_control.skin_info);
                }
                GiM_ERROR_DBG(("PERSISTENCECONTROLLER_GetEpgUpdateInfo :: Error opening the file [%s]", persistence_skin_catalog_url));
            }
        }
    }
    else 
    {
        GiM_ERROR_DBG(("PERSISTENCECONTROLLER_GetEpgUpdateInfo :: Error opening the file [%s]", RESIDENT_THEME_CATALOG_URL));
    }
    return gim_status;
}

#endif

GiM_STATUS PERSISTENCECONTROLLER_CallBackHandler(_in_ E_GiM_NOTIFICATION reason,_in_ ULONG handle,_in_ ULONG payload)
{
    GiM_ENTRY_DBG(("PERSISTENCECONTROLLER_CallBackHandler()"));
    GiM_DBG(("PERSISTENCECONTROLLER_CallBackHandler :: reason = %s \t handle = 0x%x \t payload = 0x%x",
        GiMLOG_Notification(reason), handle, payload));

    if((reason == NOTIFICATION_FILE) && (handle == f_pc_handle))
    {
        GiM_DBG(("PERSISTENCECONTROLLER_CallBackHandler :: secondary_state = %s", GiMLOG_SecondaryState(f_pc_state.secondary_state)));
        if(f_pc_state.secondary_state <= INIT_STATE_LAST)
        {
            initCallBackHandler(reason,payload);
        }
#ifdef FEATURE_GIRGIT_PERSISTENCE
        else if(f_pc_state.secondary_state <= PERSIST_LAST)
        {
            persistCallBackHandler(reason,payload);
        }
        else if(f_pc_state.secondary_state <= DELETE_LAST)
        {
            deleteCallBackHandler(reason,payload);
        }
        else if(f_pc_state.secondary_state <= GET_UPDATE_LIST_LAST)
        {
            read_ctrl_validlist(payload);
        }
        else if(f_pc_state.secondary_state <= HANDLE_TDT_LAST)
        {
            tdtCallbackHandler(reason,payload);
        }
#endif
        if (0 != payload)
        {
            GiM_Free((void**)&((GiM_FILE_LIST_ENTRY*)payload)->file_data);
        }
    }

    GiM_DBG(("PERSISTENCECONTROLLER_CallBackHandler "" status = %s", GiMLOG_Status(GiM_OK)));
    GiM_EXIT_DBG(("PERSISTENCECONTROLLER_CallBackHandler()"));

    return GiM_OK;
}

/*******************************************************************************************************
                                Internal Functions
*******************************************************************************************************/
static void notifyPersistenceControllerCbk(PERSISTENCE_NOTIFICATION notification,ULONG payload)
{
    GiM_DBG(("notifyPersistenceControllerCbk :: notification = %s", GiMLOG_PCNotification(notification)));
    if(f_persistencecontroller_status_cbk != NULL)
    {
       f_persistencecontroller_status_cbk(notification,payload);
    }
    GiM_DBG(("notifyPersistenceControllerCbk :: "));
}

static void setPrimaryState(E_PRIMARY_STATE state)
{
    GiM_DBG(("setPrimaryState :: setting the priamary state to - %s", GiMLOG_primaryState(state)));
    f_pc_state.primary_state = state;
}

static void setSecondaryState(E_SECONDARY_STATE state)
{
    E_PRIMARY_STATE temp_state = f_pc_state.primary_state;
    PERSISTENCE_INIT_PAYLOAD payload = {0};
#ifdef FEATURE_GIRGIT_PERSISTENCE
    GiM_LOADER* current_loader = f_pc_state.current_loader;
#endif

    GiM_DBG(("setSecondaryState :: setting the secondary state to - %s", GiMLOG_SecondaryState(state)));
    f_pc_state.secondary_state = state;

    switch(f_pc_state.secondary_state)
    {
        case SECONDARY_STATE_DONE:
            setPrimaryState(PRIMARY_STATE_IDLE);
            f_pc_state.current_loader = NULL;
            f_pc_state.current_catalog_index = GiM_MAX_SKIN;

            if(temp_state == PRIMARY_STATE_INIT)
            {
                payload.init_status = GiM_OK;
                payload.cfg_info.project_id  =  f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_id;
                payload.cfg_info.project_version = f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_version;
                payload.cfg_info.supported_resolutions = getSupportedResolutions();
                notifyPersistenceControllerCbk(PERSISTENCE_NOTIFY_INIT_DONE, (ULONG)&payload);
            }
#ifdef FEATURE_GIRGIT_PERSISTENCE
            else if(temp_state == PRIMARY_STATE_PERSIST)
            {
                if(NULL != current_loader)
                {
                    current_loader->gimHandler(NOTIFICATION_PERSISTED,
                                                current_loader->loader_handle,
                                                (ULONG)f_config_url);
                    GiM_MemSet(f_config_url,0,GiM_MAX_URI_SIZE);
                    GiM_MemSet(f_file_path,0,GiM_MAX_FILE_NAME_LENGTH);
                }
            }
            else if(temp_state == PRIMARY_STATE_DELETE)
            {
                if(NULL != current_loader)
                {
                    current_loader->gimHandler(NOTIFICATION_PERSISTED_DELETED,
                                                            current_loader->loader_handle, (ULONG) GiM_OK);
                }
            }
            else if(temp_state == PRIMARY_STATE_HANDLE_TDT)
            {
                notifyPersistenceControllerCbk(PERSISTENCE_NOTIFY_TDT_DONE,(ULONG) GiM_OK);
            }
#endif
            else if(temp_state == PRIMARY_STATE_GET_UPDATE_LIST)
            {
                notifyPersistenceControllerCbk(PERSISTENCE_NOTIFY_LIST_DONE, (ULONG) &f_skin_list);
            }
            break;

        case SECONDARY_STATE_ERROR:
            setPrimaryState(PRIMARY_STATE_IDLE);
            f_pc_state.current_loader = NULL;
            f_pc_state.current_catalog_index = GiM_MAX_SKIN;

            if(temp_state == PRIMARY_STATE_INIT)
            {
                setPrimaryState(PRIMARY_STATE_INVALID);

                payload.init_status = GiM_ERROR;

                notifyPersistenceControllerCbk(PERSISTENCE_NOTIFY_INIT_DONE, (ULONG)&payload);
            }
#ifdef FEATURE_GIRGIT_PERSISTENCE
            else if(temp_state == PRIMARY_STATE_PERSIST)
            {
                if(NULL != current_loader)
                {
                    current_loader->gimHandler(NOTIFICATION_PERSISTED,
                                                current_loader->loader_handle, (ULONG) NULL);
                    GiM_MemSet(f_config_url,0,GiM_MAX_URI_SIZE);
                    GiM_MemSet(f_file_path,0,GiM_MAX_FILE_NAME_LENGTH);
                }

            }
            else if(temp_state == PRIMARY_STATE_DELETE)
            {
                if(NULL != current_loader)
                {
                    /* Delete Failed .... but treating it as success */
                    current_loader->gimHandler(NOTIFICATION_PERSISTED_DELETED,
                                                            current_loader->loader_handle, (ULONG) GiM_OK);
                }
            }
            else if(temp_state == PRIMARY_STATE_HANDLE_TDT)
            {
                notifyPersistenceControllerCbk(PERSISTENCE_NOTIFY_TDT_DONE,(ULONG) GiM_ERROR);
            }
#endif
            else if(temp_state == PRIMARY_STATE_GET_UPDATE_LIST)
            {
                notifyPersistenceControllerCbk(PERSISTENCE_NOTIFY_LIST_DONE, (ULONG) NULL);
            }
            break;

        default:
            break;
    }
}

static GiM_STATUS initCallBackHandler(E_GiM_NOTIFICATION reason, ULONG payload)
{
    GiM_STATUS           status          = GiM_ERROR;
    GiM_FILE_LIST_ENTRY *file_entry      = NULL;
#ifdef FEATURE_GIRGIT_PERSISTENCE
    GiM_TAG              file_handle     = 0;
    LONG skin_index = 0;
    GIRGIT_CONTROL girgit_control;
    GiM_ISO639 system_language = {{0}};
    BOOLEAN    is_lang_same = FALSE;
#endif

    if(NOTIFICATION_FILE == reason)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;
        if(NULL != file_entry)
        {
            switch(f_pc_state.secondary_state)
            {
                case INIT_STATE_OPEN_RESIDENT_THEME_CATALOG_FILE:

                    if(GiM_OK == (status = initializeResidentCatalogs(file_entry->file_size, file_entry->file_data)))
                    {
#ifdef FEATURE_GIRGIT_PERSISTENCE
                        if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url,(UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            status = GiM_ERROR;
                        }
                        else
                        {
                            setSecondaryState(INIT_STATE_OPEN_PERSISTED_SKIN_CATALOG_FILE);
                        }
#endif
                    }
                    else
                    {
                        GiM_HandleBaseThemeLoadFailure();
                    }
                    break;

#ifdef FEATURE_GIRGIT_PERSISTENCE
                case INIT_STATE_OPEN_PERSISTED_SKIN_CATALOG_FILE:
                    if(GiM_OK == (status = initializePersistedSkinCatalogTableFromFileData(file_entry->file_handle,file_entry->file_size, file_entry->file_data)))
                    {
                        /* check for persisted language pack*/
                        for (skin_index = 0; skin_index < GiM_MAX_SKIN; skin_index++)
                        {
                            if((VALID_ACTIVE == f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_index].skin_status) &&
                                (SKIN_LANGUAGE_PACK == f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_index].skin_type))
                            {
                                f_pc_state.current_catalog_index = skin_index;
                                if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_index].ctrl_uri,(UBYTE*) "r", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
                                {
                                    status = GiM_ERROR;
                                }
                                else
                                {
                                    setSecondaryState(INIT_STATE_OPEN_PERSISTED_LANGUAGE_PACK_CONTROL_FILE);
                                }
                                break;
                            }
                        }

                        /* No LP persisted*/
                        if(skin_index >= GiM_MAX_SKIN)
                        {
                            if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_master_theme_catalog_url,(UBYTE*) "r", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
                            {
                                status = GiM_ERROR;
                            }
                            else
                            {
                                setSecondaryState(INIT_STATE_OPEN_PERSISTED_MASTER_THEME_CATALOG_FILE);
                            }
                        }
                    }
                    else
                    {
                        status = GiM_MemSet(&f_pc_state.skin_catalog[f_persistence_location],0,sizeof(SKIN_CATALOG));
                    }
                    break;

                case INIT_STATE_OPEN_PERSISTED_LANGUAGE_PACK_CONTROL_FILE:
                    if (GiM_OK == (status = GIRGITPARSER_ParseControlContent(file_entry->file_data,file_entry->file_size,&girgit_control)))
                    {
                        GIRGITMANAGER_GetLanguage(&system_language);

                        GiMUtil_CompareLanguage(system_language,girgit_control.control.skin_control.lang_code,&is_lang_same);
                        if(is_lang_same == FALSE)
                        {
                            f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_status = INVALID;
                        }
                        else
                        {
                            GIRGITMANAGER_SetImageMirrorType(girgit_control.control.skin_control.image_mirror_type);
                        }
                    }

                    if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_master_theme_catalog_url,(UBYTE*) "r", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
                    {
                        status = GiM_ERROR;
                    }
                    else
                    {
                        setSecondaryState(INIT_STATE_OPEN_PERSISTED_MASTER_THEME_CATALOG_FILE);
                    }
                    break;

                case INIT_STATE_OPEN_PERSISTED_MASTER_THEME_CATALOG_FILE:
                    if(GiM_OK == (status = initializePersistedMasterThemeCatalogTableFromFileData(file_entry->file_size, file_entry->file_data)))
                    {
                        setSecondaryState(INIT_STATE_DELETE_INVALID_ENTRIES);
                        f_pc_state.current_catalog_index = 0;
                        status = deleteInvalidSkins();
                    }
                    break;
#endif
                default:
                    break;
            }
        }
    }

    if(status == GiM_OK)
    {
        setSecondaryState(SECONDARY_STATE_DONE);
    }
    else if(status == GiM_ERROR)
    {
        setSecondaryState(SECONDARY_STATE_ERROR);
    }
    else if(status == GiM_ASYNCHRONOUS)
    {
        status = GiM_OK;
    }

    return status;
}

/* Initializes Resident skin and mater theme catalog */
static GiM_STATUS initializeResidentCatalogs(ULONG file_size, UBYTE *file_data)
{
    GiM_STATUS status = GiM_ERROR;

    if((0 != file_size) && (NULL != file_data))
    {
        if(GiM_OK == (status = initializeResidentMasterThemeCatalog(file_size, file_data)))
        {
            if(GiM_OK == (status = initializeResidentSkinCatalog(file_size, file_data)))
            {
                updateActiveResidentThemeInfo();
            }
        }
    }
    return status;
}

static GiM_STATUS initializeResidentMasterThemeCatalog(ULONG file_size, UBYTE *file_data)
{
    GiM_STATUS status = GiM_ERROR;
    GIRGIT_HEADER catalog_header = {0};
    ULONG header_size = 0;
    USHORT url_len = 0;

    status = GIRGITPARSER_ParseHeaderContent(file_data,file_size,&catalog_header,&header_size);
    if(GiM_OK == status)
    {
        f_pc_state.master_theme_catalog[DATA_SOURCE_FLASH].header.syntax_ver = catalog_header.syntax_version;
        f_pc_state.master_theme_catalog[DATA_SOURCE_FLASH].header.no_of_entries = GiM_MAX_THEME_CATALOG_ENTRY;

        f_pc_state.master_theme_catalog[DATA_SOURCE_FLASH].catalog_info[0].themecatalog_id = catalog_header.file_version;
        f_pc_state.master_theme_catalog[DATA_SOURCE_FLASH].catalog_info[0].themecatalog_status = VALID_ACTIVE;
        f_pc_state.master_theme_catalog[DATA_SOURCE_FLASH].catalog_info[0].start_time = 0x00000000;
        f_pc_state.master_theme_catalog[DATA_SOURCE_FLASH].catalog_info[0].end_time = 0xFFFFFFFF;
        if(GiM_OK == (status = GiM_StrLen((UBYTE*)RESIDENT_THEME_CATALOG_URL, (USHORT *)&url_len)))
        {
            status = GiM_MemCpy(f_pc_state.master_theme_catalog[DATA_SOURCE_FLASH].catalog_info[0].themecatalog_uri,
                RESIDENT_THEME_CATALOG_URL, url_len);
        }
    }

    return status;
}

static GiM_STATUS initializeResidentSkinCatalog(ULONG file_size, UBYTE *file_data)
{
    GiM_STATUS status = GiM_ERROR;
    GIRGIT_CONTROL girgit_control = {0};
    UBYTE skin_index = 0;
    THEME_INFO *theme_info = NULL;
    SKIN_CONTROL skin_control = {0};

    status = GIRGITPARSER_ParseControlContent(file_data, file_size, &girgit_control);

    if ((GiM_OK == status) && (GIRGIT_CONTROL_SKIN_CATALOG == girgit_control.type) && (girgit_control.control.skin_catalog_control.skin_type == SKIN_DERIVED_THEME))
    {
        f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.no_of_entries = girgit_control.control.skin_catalog_control.num_skins;

        theme_info = (THEME_INFO*)girgit_control.control.skin_catalog_control.skin_info;
        if(theme_info != NULL)
        {
            for(skin_index = 0; skin_index < f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.no_of_entries; skin_index++)
            {
                skin_control = theme_info[skin_index].skin_control;
                f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].skin_type = skin_control.project_info.project_type;
                if(skin_control.project_info.project_type == SKIN_BASE_THEME)
                {
                    /* filling the heder part */
                    f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_id = skin_control.project_info.project_id;
                    f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_version = skin_control.project_info.project_version;

                    f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].skin_status = VALID_ACTIVE;
                }
                else
                {
                    f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].skin_status = VALID_INACTIVE;
                }
                f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].start_time = skin_control.project_info.start_time;
                f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].end_time = skin_control.project_info.end_time;
                f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].skin_id = skin_control.project_info.skin_id;
                f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].persistedResolutions = skin_control.project_info.resolution_modified;
                status |= GiM_MemCpy(f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[skin_index].ctrl_uri,
                                skin_control.girgit_locator.loc.uri.URI,
                                skin_control.girgit_locator.loc.uri.uriLen);
            }
            GiM_Free((void **)&girgit_control.control.skin_catalog_control.skin_info);
        }
    }
    return status;
}

/* Update Resident catalog with user selected skins from NVRAM */
static void updateActiveResidentThemeInfo(void)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_NVRAM_THEME_INFO nv_theme_info = {0};
    ULONG count = 0;

    GiM_DBG(("updateActiveResidentThemeInfo :: "));

    if (GiM_OK != (status = GiM_NvramGetThemeInfo(&nv_theme_info)))
    {
        GiM_DBG(("updateActiveResidentThemeInfo : GiM_NvramGetThemeInfo failed %s", GiMLOG_Status(status)));
        status = GiM_ERROR;
    }
    else
    {
        for (count = 0; count < f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.no_of_entries; count++)
        {
            /* Validate the current theme / base / base du */
            if (f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[count].skin_id == nv_theme_info.theme_id)
            {
                f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[count].skin_status = VALID_ACTIVE;
            }
        }
        status = GiM_OK;
    }
    GiM_DBG(("updateActiveResidentThemeInfo :: status = %s", GiMLOG_Status(status)));
}

static UBYTE getNumberOfPersistedUpdates(void)
{
    UBYTE skin_index = 0;
    UBYTE catalog_index = 0;
    UBYTE no_updates = 0;

    GiM_DBG(("getNumberOfPersistedUpdates :: "));

    /* Blind search, since logic is done at add persist */

    for(catalog_index = 0; catalog_index < DATA_SOURCE_LAST; catalog_index++)
    {
        for (skin_index = 0; skin_index < GiM_MAX_SKIN; skin_index++)
        {
            if (VALID_ACTIVE == f_pc_state.skin_catalog[catalog_index].catalog_info[skin_index].skin_status)
            {
                no_updates++;
            }

        }
    }

    GiM_DBG(("getNumberOfPersistedUpdates :: no_updates = %d", no_updates));
    return no_updates;
}

static GiM_STATUS read_ctrl_validlist(ULONG payload)
{
    GiM_FILE_LIST_ENTRY     *file_entry     = NULL;
    GiM_STATUS               status         = GiM_ERROR;

    GiM_DBG(("read_ctrl_validlist :: payload = 0x%x",payload));

    if(payload != 0)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;

        if (GiM_OK != (status = GIRGITPARSER_ParseControlContent(file_entry->file_data,
                                        file_entry->file_size,
                                        &f_skin_list.control_list[file_open_count])))
        {
            f_skin_list.no_of_control--;
            GiM_DBG(("read_ctrl_validlist :: GIRGITPARSER_ParseControlContent failed 0x%x", status));
        }
        else
        {
            file_open_count++;
            GiM_DBG(("read_ctrl_validlist :: GIRGITPARSER_ParseControlContent : persisted file name - %s", file_entry->file_url));
        }
    }
    else
    {
        f_skin_list.no_of_control--;
        GiM_ERROR_DBG(("read_ctrl_validlist : Payload is NULL"));
    }

    if (f_skin_list.no_of_control == file_open_count)
    {
        setSecondaryState(SECONDARY_STATE_DONE);
        GiM_DBG(("read_ctrl_validlist :: Success in getting all %d control entries",
                                        f_skin_list.no_of_control));

        GiM_Free((void **)(&f_skin_list.control_list));
        f_skin_list.no_of_control = 0;
    }
    else
    {
        /* wait for open of more files */
    }

    GiM_DBG(("read_ctrl_validlist :: status = %s", GiMLOG_Status(status)));
    return GiM_OK;
}

static GiM_STATUS addValidSkinToList(SKIN_CATALOG_ENTRY *catalog_info)
{
    GiM_STATUS status = GiM_ERROR;
    USHORT uri_length = 0;

    if(catalog_info != NULL)
    {
        f_skin_list.control_list[file_open_count].type = GIRGIT_CONTROL_SKIN;
        f_skin_list.control_list[file_open_count].control.skin_control.girgit_action = GIRGIT_ACTION_LOAD_THEME;
        f_skin_list.control_list[file_open_count].control.skin_control.update_mode = GIRGIT_UPDATE_MODE_FORCE;

        f_skin_list.control_list[file_open_count].control.skin_control.project_info.project_type = catalog_info->skin_type;
        f_skin_list.control_list[file_open_count].control.skin_control.project_info.skin_id = catalog_info->skin_id;
        f_skin_list.control_list[file_open_count].control.skin_control.project_info.project_id= f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_id;;
        f_skin_list.control_list[file_open_count].control.skin_control.project_info.project_version= f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_version;;
        f_skin_list.control_list[file_open_count].control.skin_control.project_info.resolution_modified = catalog_info->persistedResolutions;
        f_skin_list.control_list[file_open_count].control.skin_control.project_info.start_time = catalog_info->start_time;
        f_skin_list.control_list[file_open_count].control.skin_control.project_info.end_time = catalog_info->end_time;

        f_skin_list.control_list[file_open_count].control.skin_control.girgit_locator.mode = GIRGIT_LOCATE_MODE_URI_REF;
        status = GiM_StrLen(catalog_info->ctrl_uri,&uri_length);
        f_skin_list.control_list[file_open_count].control.skin_control.girgit_locator.loc.uri.uriLen = uri_length;
        status |= GiM_MemCpy(f_skin_list.control_list[file_open_count].control.skin_control.girgit_locator.loc.uri.URI,
                 catalog_info->ctrl_uri,
                f_skin_list.control_list[file_open_count].control.skin_control.girgit_locator.loc.uri.uriLen);
        if (status == GiM_OK)
        {
            file_open_count++;
            if (f_skin_list.no_of_control == file_open_count)
            {
                setSecondaryState(SECONDARY_STATE_DONE);
                GiM_DBG(("addValidSkinToList :: Success in getting all %d control entries",
                                                f_skin_list.no_of_control));

                GiM_Free((void **)(&f_skin_list.control_list));
                f_skin_list.no_of_control = 0;
            }
        }
    }
    return status;
}

static ULONG getSupportedResolutions(void)
{
    UBYTE catalog_index = 0;
    ULONG resolution = RESOLUTION_NONE;

    for(catalog_index = 0; catalog_index < GiM_MAX_SKIN;catalog_index++)
    {
        if(f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[catalog_index].skin_type == SKIN_BASE_THEME)
        {
            resolution = f_pc_state.skin_catalog[DATA_SOURCE_FLASH].catalog_info[catalog_index].persistedResolutions;
            break;
        }
    }
    return resolution;
}

#ifdef FEATURE_GIRGIT_PERSISTENCE
GiM_STATUS PERSISTENCECONTROLLER_ClearPersistedData(void)
{
    GiM_STATUS status =  GiM_ERROR;
    GiM_FFS_FILES_INFO files_info = {0};
    UBYTE numOfFiles = 0;
    UBYTE file_name[GiM_MAX_FILE_NAME_LENGTH];
    GiM_EPG_UDPATE_INFO gim_epg_update_info;
    
    status = GiM_GetFFSFileList(&files_info);
    if(status == GiM_OK)
    {
       if(PERSISTENCECONTROLLER_GetEpgUpdateInfo(&gim_epg_update_info) == GiM_OK)
       {
            GiM_DBG(("PERSISTENCECONTROLLER_ClearPersistedData -> Removing Persisted Epg Update Fdr: %s", gim_epg_update_info.app_url));
            GIM_FILESYSTEM_RemoveFile_Sync((UBYTE *)gim_epg_update_info.app_url);
       }
       else
       {
            GiM_DBG(("PERSISTENCECONTROLLER_ClearPersistedData -> Persisted Epg Update Fdr Name not found. Removing default name - ffs://TestApp.fdr"));
            GIM_FILESYSTEM_RemoveFile_Sync((UBYTE *)"ffs://TestApp.fdr");
       }
      
       for(numOfFiles = 0; numOfFiles < files_info.no_of_files ; numOfFiles++)
       {
           GiM_DBG(("PERSISTENCECONTROLLER_ClearPersistedData -> FFS File[%d]: %s", numOfFiles, files_info.p_file_names[numOfFiles].file_name));
           if(isGiMFile(files_info.p_file_names[numOfFiles].file_name))
           {
                
               GiM_MemSet(file_name, 0, GiM_MAX_FILE_NAME_LENGTH);
               GiM_StrCpy(file_name, (UBYTE *)"ffs:/");
               GiM_StrCat(file_name, files_info.p_file_names[numOfFiles].file_name);

               GiM_DBG(("PERSISTENCECONTROLLER_ClearPersistedData -> Removing FFS File: %s", file_name));

               GIM_FILESYSTEM_RemoveFile_Sync(file_name);
           }
       }  
       GiM_Free((void**)&files_info.p_file_names);
    }
    return status;
}

GiM_STATUS PERSISTENCECONTROLLER_DeleteSkinBySkinCategory(E_GiM_SKIN_CATEGORY skin_type)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_TAG file_handle = 0;
    ULONG file_size = 0;
    UBYTE* file_data = NULL;
    SKIN_CATALOG *skin_catalog = &f_pc_state.skin_catalog[f_persistence_location];

    status = GIM_FILESYSTEM_OpenFile_Sync(f_persistence_skin_catalog_url, (UBYTE*)"r+", &file_data, &file_size, &file_handle);
    if(status == GiM_OK)
    {   
        /* Read control file URL and store it in skin_catalog */
        status = readSkinCatalog(file_data, file_size, skin_catalog);
        GiM_Free((void**)&file_data);
        if(status == GiM_OK)
        {
            invalidateSavedSkinCatalog(skin_catalog,skin_type);            
            if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_handle,
                                    0, (UBYTE *) skin_catalog,
                                    (sizeof(skin_catalog->header)+
                                    sizeof(skin_catalog->catalog_info)))))
            {
                GiM_DBG(("PERSISTENCECONTROLLER_DeleteSkinBySkinCategory :GIM_FILESYSTEM_WriteFile failed %s", GiMLOG_Status(status)));
            }
        }
        GIM_FILESYSTEM_CloseFile(file_handle);
    }   
    return status;
}

static GiM_STATUS persistSkinHandler(E_GiM_NOTIFICATION reason, ULONG payload)
{
    GiM_STATUS               status          = GiM_ERROR;
    GiM_FILE_LIST_ENTRY     *file_entry      = NULL;
    ULONG                    offset          = 0;
    GiM_TAG                 file_handle      = 0;
    UBYTE config_url[GiM_MAX_URI_SIZE] = {0};
    ULONG skin_catalog_size = (sizeof(SKIN_CATALOG_HEADER) + sizeof(SKIN_CATALOG_ENTRY) * GiM_MAX_SKIN);

    if(NOTIFICATION_FILE == reason)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;
        if(NULL != file_entry)
        {
            switch (f_pc_state.secondary_state)
            {
                case PERSIST_SKIN_OPEN_CATALOG_FILE:
                    if (0 == file_entry->file_size)
                    {
                        /* File does not exist, create */
                        if (GiM_OK != createDefaultCatalogFile())
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("persistCallBackHandler : createDefaultCatalogFile failed"));
                        }
                        else
                        {
                            /* Open file in write mode, will delete old file and create new */
                            if( GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url, (UBYTE*) "w", skin_catalog_size,
                                                    f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                            {
                                GiM_DBG(("persistSkinHandler :: [%s] file open failed - status = %s",
                                    f_persistence_skin_catalog_url, GiMLOG_Status(status)));
                            }
                            else
                            {
                                setSecondaryState(PERSIST_SKIN_CREATE_CATALOG_FILE);
                            }
                        }
                    }
                    else
                    {
                        /* Write index table data */
                        offset = sizeof(SKIN_CATALOG_HEADER) + (sizeof(SKIN_CATALOG_ENTRY) * f_pc_state.current_catalog_index);
                        if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, offset,
                                            (UBYTE *) &f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index],
                                            sizeof(SKIN_CATALOG_ENTRY))))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("persistCallBackHandler:GIM_FILESYSTEM_WriteFile failed - %s", GiMLOG_Status(status)));
                        }
                        else if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].ctrl_uri,
                            (UBYTE*) "w", 255, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("persistCallBackHandler :Failed create control file - %s", GiMLOG_Status(status)));
                        }
                        else
                        {
                            setSecondaryState(PERSIST_SKIN_PERSIST_CONTROL_FILE);
                        }
                    }
                    break;

                case PERSIST_SKIN_CREATE_CATALOG_FILE:
                    /* Write header & copy table data */
                    if(GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, 0,
                           (UBYTE *) &f_pc_state.skin_catalog[f_persistence_location].header,
                           sizeof(SKIN_CATALOG_HEADER))))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistCallBackHandler : GIM_FILESYSTEM_WriteFile failed - %s", GiMLOG_Status(status)));
                    }
                    /* write table data */
                    else if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle,
                                          sizeof(SKIN_CATALOG_HEADER),
                                          (UBYTE *) f_pc_state.skin_catalog[f_persistence_location].catalog_info,
                                          sizeof(SKIN_CATALOG_ENTRY) * GiM_MAX_SKIN)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistCallBackHandler : GIM_FILESYSTEM_WriteFile failed - %s", GiMLOG_Status(status)));
                    }
                    else if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].ctrl_uri,
                        (UBYTE*) "w", 255,f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistCallBackHandler :Failed create control file - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        setSecondaryState(PERSIST_SKIN_PERSIST_CONTROL_FILE);
                    }
                    break;

                case PERSIST_SKIN_PERSIST_CONTROL_FILE:
                    /* write control data to file */
                    if (GiM_OK != (status = persistControlFile(file_entry->file_handle,config_url)))
                    {
                        status = GiM_ERROR;
                    }
                    else if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(config_url,(UBYTE*) "w",
                                                                        ((SKIN_LOADER*)f_pc_state.current_loader->loader)->skin_config->config_bin.skin_cfg_binary_data_len,
                                                                        f_pc_handle,PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistCallBackHandler :Failed create config file - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        GiM_MemCpy(f_config_url,config_url,GiM_MAX_URI_SIZE);
                        GiMUtil_GetFilePath(config_url,f_file_path);
                        setSecondaryState(PERSIST_SKIN_PERSIST_CONFIG_FILE);
                    }
                    break;

                case PERSIST_SKIN_PERSIST_CONFIG_FILE:
                    /* write config data to file */
                    if (GiM_OK != (status = persistConfigFile(file_entry->file_handle)))
                    {
                        status = GiM_ERROR;
                    }
                    else if (GiM_ASYNCHRONOUS != (status =  persistResourceFiles()))
                    {
                        status = GiM_ERROR;
                    }
                    else
                    {
                        setSecondaryState(PERSIST_SKIN_PERSIST_RESOURCE_FILES);
                    }
                    break;

                case PERSIST_SKIN_PERSIST_RESOURCE_FILES:
                    if (GiM_ERROR != (status =  resourcefile_persist_handler(payload)))
                    {
                        status = GiM_ASYNCHRONOUS;
                    }
                    break;

                case PERSIST_SKIN_UPDATE_CATALOG_FILE:
                    /* Make the SKIN Valid in Catalog File */
                    GiM_DBG(("persistCallBackHandler : Success in writing catlog entry,"
                                                " control and config resource files"));
                    f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_status = VALID_ACTIVE;
                    offset = sizeof(SKIN_CATALOG_HEADER) + (sizeof(SKIN_CATALOG_ENTRY) * f_pc_state.current_catalog_index);
                    if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, offset,
                                        (UBYTE *) &f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index],
                                        sizeof(SKIN_CATALOG_ENTRY))))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistCallBackHandler:GIM_FILESYSTEM_WriteFile failed - %s", GiMLOG_Status(status)));
                    }
                    break;
                default:
                    break;
            }
        }
        else
        {
            GiM_DBG(("persistCallBackHandler :: NULL file entry list"));
        }
    }
    else if(NOTIFICATION_STATUS == reason)
    {
        status = (GiM_STATUS)payload;
        switch (f_pc_state.secondary_state)
        {
            case PERSIST_SKIN_PERSIST_RESOURCE_FILES:
                if(status == GiM_OK)
                {
                    /* Done creating resource files */
                    if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url,
                                       (UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistCallBackHandler : GIM_FILESYSTEM_OpenFile failed - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        setSecondaryState(PERSIST_SKIN_UPDATE_CATALOG_FILE);
                    }
                }
                break;
            default:
                break;
        }
    }

    return status;
}

#ifdef PERSIST_SKIN_CATALOG

static BOOLEAN isThemeCatalogPersistable(void)
{
    return FALSE;
}

static void setNextInvalidThemeCatalogIndex(void)
{
    for(; (f_pc_state.current_thcatalog_index < GiM_MAX_THEME_CATALOG_ENTRY); f_pc_state.current_thcatalog_index++)
    {
        if(INVALID == f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_status)
        {
            break;
        }
    }
}

static E_DATA_SOURCE getDataSource( GIRGIT_LOCATOR girgit_locator)
{
    GiM_STATUS    status        = GiM_ERROR;
    E_DATA_SOURCE data_source   = DATA_SOURCE_LAST;

    if(girgit_locator.mode != GIRGIT_LOCATE_MODE_URI_REF)
    {
        data_source = DATA_SOURCE_DSMCC;
    }
    else
    {
        status = GIM_FILESYSTEM_GetDataSource(girgit_locator.loc.uri.URI, &data_source);
    }

    return data_source;
}

static UBYTE getFreeIndexOfThemeCatalogInMTC(UBYTE mtc_location)
{
    UBYTE catalog_index = GiM_MAX_THEME_CATALOG_ENTRY;
    UBYTE catalog_count = 0;

    for(catalog_count = 0; catalog_count < GiM_MAX_THEME_CATALOG_ENTRY; catalog_count++)
    {
        if(EMPTY == f_pc_state.master_theme_catalog[mtc_location].catalog_info[catalog_count].themecatalog_status)
        {
            catalog_index = catalog_count;
            break;
        }
    }
    return catalog_index;
}

static UBYTE getIndexofThemeCatalogInMTC(ULONG theme_catalog_id)
{
    UBYTE found_index= GiM_MAX_THEME_CATALOG_ENTRY;
    UBYTE mtc_index = 0;
    UBYTE catalog_index = 0;

    for(mtc_index = 0; mtc_index < DATA_SOURCE_LAST; mtc_index++)
    {
        for(catalog_index = 0; catalog_index < GiM_MAX_THEME_CATALOG_ENTRY; catalog_index++)
        {
            if(((VALID_ACTIVE == f_pc_state.master_theme_catalog[mtc_index].catalog_info[catalog_index].themecatalog_status) ||
                (VALID_INACTIVE == f_pc_state.master_theme_catalog[mtc_index].catalog_info[catalog_index].themecatalog_status)) &&
                (theme_catalog_id == f_pc_state.master_theme_catalog[mtc_index].catalog_info[catalog_index].themecatalog_id))
            {
                found_index = catalog_index;
                break;
            }
        }
    }

    return found_index;
}
static GiM_STATUS persistThemeCatalogHandler(E_GiM_NOTIFICATION reason, ULONG payload)
{
    GiM_STATUS               status            = GiM_ERROR;
    GiM_FILE_LIST_ENTRY     *file_entry        = NULL;
    ULONG                    offset            = 0;
    GiM_TAG                  file_handle       = 0;
    THEME_CATALOG_LOADER *theme_catalog_loader = NULL;
    ULONG master_theme_catalog_size = (sizeof(MASTER_THEME_CATALOG_HEADER) + sizeof(MASTER_THEME_CATALOG_ENTRY)* GiM_MAX_THEME_CATALOG_ENTRY);

    if(NOTIFICATION_FILE == reason)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;

        if(NULL != file_entry)
        {
            switch(f_pc_state.secondary_state)
            {
                case PERSIST_THEME_CATALOG_OPEN_MASTER_THEME_CATALOG_FILE:
                    if(0 == file_entry->file_size)
                    {
                        /* Open file in write mode, will delete old file and create new */
                        f_pc_state.master_theme_catalog[f_persistence_location].header.syntax_ver    = CATALOG_SYNTAX_VERSION;
                        f_pc_state.master_theme_catalog[f_persistence_location].header.no_of_entries = GiM_MAX_THEME_CATALOG_ENTRY;

                        if ( GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_master_theme_catalog_url,
                                                    (UBYTE*) "w", master_theme_catalog_size, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            GiM_DBG(("persistThemeCatalogHandler :: [%s] file open failed - status = %s",
                                f_persistence_master_theme_catalog_url, GiMLOG_Status(status)));
                        }
                        else
                        {
                            setSecondaryState(PERSIST_THEME_CATALOG_CREATE_MASTER_THEME_CATALOG_FILE);
                        }
                    }
                    else
                    {
                        offset = sizeof(MASTER_THEME_CATALOG_HEADER) + (sizeof(MASTER_THEME_CATALOG_ENTRY) * f_pc_state.current_thcatalog_index);
                        if((0 == file_entry->file_size) && (NULL == file_entry->file_data))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("persistThemeCatalogHandler : <open persistent theme index catalog file failed> status = %s", GiMLOG_Status(status)));
                        }
                        else
                        {
                            /* Write only catalog Info as header is already persisted (and will the same) */
                            if(GiM_OK != GIM_FILESYSTEM_WriteFile(file_entry->file_handle, offset,
                                        (UBYTE *)&f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index],
                                        sizeof(MASTER_THEME_CATALOG_ENTRY)))
                            {
                                status = GiM_ERROR;
                                GiM_DBG(("persistThemeCatalogHandler :: <GIM_FILESYSTEM_WriteFile failed for ThIdx catalogInfo> status = %s", GiMLOG_Status(status)));
                            }
                            else
                            {
                                if(GiM_ASYNCHRONOUS != (status =
                                    GIM_FILESYSTEM_OpenFile(f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_uri,
                                    (UBYTE*) "w", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                                {
                                    status = GiM_ERROR;
                                    GiM_DBG(("persistThemeCatalogHandler :: <Not able to open the file [%s]> status  = %s",
                                        f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_uri, status));
                                }
                                else
                                {
                                    setSecondaryState(PERSIST_THEME_CATALOG_PERSIST_THEME_CATALOG_FILE);
                                }
                            }
                        }
                    }
                    break;

                case PERSIST_THEME_CATALOG_CREATE_MASTER_THEME_CATALOG_FILE:
                    /* Write Header + catalog Info */
                    if(GiM_OK != GIM_FILESYSTEM_WriteFile(file_entry->file_handle, 0,
                                (UBYTE *)&f_pc_state.master_theme_catalog[f_persistence_location].header,
                                sizeof(MASTER_THEME_CATALOG_HEADER)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistThemeCatalogHandler :: <GIM_FILESYSTEM_WriteFile failed for ThIdx header> status = %s", GiMLOG_Status(status)));
                    }
                    else if(GiM_OK != GIM_FILESYSTEM_WriteFile(file_entry->file_handle, sizeof(MASTER_THEME_CATALOG_HEADER),
                                (UBYTE *)&f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index],
                                sizeof(MASTER_THEME_CATALOG_ENTRY)* GiM_MAX_THEME_CATALOG_ENTRY))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistThemeCatalogHandler :: <GIM_FILESYSTEM_WriteFile failed for ThIdx catalogInfo> status = %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_uri,
                                (UBYTE*) "w",0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("persistThemeCatalogHandler :: <Not able to open the file [%s]> status  = %s",
                                f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_uri, status));
                        }
                        else
                        {
                            GiM_MemCpy(f_config_url,f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_uri,GiM_MAX_URI_SIZE);
                            setSecondaryState(PERSIST_THEME_CATALOG_PERSIST_THEME_CATALOG_FILE);
                        }
                    }
                    break;

                case PERSIST_THEME_CATALOG_PERSIST_THEME_CATALOG_FILE:
                    theme_catalog_loader = (THEME_CATALOG_LOADER *)f_pc_state.current_loader->loader;
                    if(GiM_OK != GIM_FILESYSTEM_WriteFile(file_entry->file_handle, 0,
                                        theme_catalog_loader->theme_catalog_bin.theme_catalog_data,
                                        theme_catalog_loader->theme_catalog_bin.theme_catalog_data_len))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persistThemeCatalogHandler :: <GIM_FILESYSTEM_WriteFile failed for ThIdx> status = %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_master_theme_catalog_url,
                            (UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            status = GiM_ERROR;
                        }
                        else
                        {
                            setSecondaryState(PERSIST_THEME_CATALOG_UPDATE_MASTER_THEME_CATALOG_FILE);
                        }
                    }
                    break;

                case PERSIST_THEME_CATALOG_UPDATE_MASTER_THEME_CATALOG_FILE:
                        f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_status = VALID_ACTIVE;
                        if(GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, sizeof(MASTER_THEME_CATALOG_HEADER),
                                        (UBYTE *)&f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index],
                                        sizeof(MASTER_THEME_CATALOG_ENTRY))))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("persistThemeCatalogHandler : <GIM_FILESYSTEM_WriteFile failed for ThIdx catalogInfo update> status = %s", GiMLOG_Status(status)));
                        }
                    break;

                default:
                    break;
            }
        }
    }

    return status;
}

static GiM_STATUS persistThemeCatalog(GiM_LOADER *gim_loader)
{
    GiM_STATUS              status                 = GiM_ERROR;
    THEME_CATALOG_LOADER   *theme_catalog_loader   = NULL;
    ULONG                   file_handle            = 0;
    USHORT                  theme_name_len         = 0;
    UBYTE                   theme_catalog_index    = 0;


    GiM_DBG(("persist_themeCatalog :: gim_loader = 0x%x", gim_loader));
    if(LOADER_THEME_CATALOG != gim_loader->loader_type)
    {
        GiM_DBG(("persist_themeCatalog :: Failed cannot persist non theme catalog"));
        status  = GiM_ERROR;
    }
    else if(NULL == (theme_catalog_loader = (THEME_CATALOG_LOADER *)gim_loader->loader))
    {
        GiM_DBG(("persist_themeCatalog :: Failed NULL theme catalog info"));
        status  = GiM_ERROR;
    }
    else if (FALSE == isThemeCatalogPersistable())
    {
        GiM_DBG(("persistSkin :: skin type should not be saved"));
        status  = GiM_NOT_SUPPORTED;
    }
    else if((theme_catalog_index = getIndexofThemeCatalogInMTC(theme_catalog_loader->theme_catalog_id)) < GiM_MAX_THEME_CATALOG_ENTRY)
    {
        status  = GiM_CATALOG_ALREADY_SAVED;
        GiM_DBG(("persist_themeCatalog :: theme catalog already saved"));
    }
    else if(GiM_MAX_THEME_CATALOG_ENTRY < (f_pc_state.current_thcatalog_index = getFreeIndexOfThemeCatalogInMTC(f_persistence_location)))
    {
        status = GiM_ERROR;
        GiM_DBG(("persist_themeCatalog"));
    }
    else
    {
        setPrimaryState(PRIMARY_STATE_PERSIST);
        setSecondaryState(PERSIST_LAST);

        f_pc_state.current_loader = gim_loader;

        status = GiM_MemSet(&f_pc_state.master_theme_catalog[f_persistence_location],0,sizeof(MASTER_THEME_CATALOG));
        if(GiM_ERROR == status)
        {
            GiM_DBG(("persist_themeCatalog :: Memset Error"));
        }

        if((GiM_OK == status) && (f_pc_state.current_thcatalog_index < GiM_MAX_THEME_CATALOG_ENTRY))
        {
            /* It is assumed that before persisting the new Theme Catalog, the previous catalog is removed */
            if(GiM_OK == GiM_StrLen(theme_catalog_loader->theme_catalog_bin.theme_catalog_file_name, &theme_name_len))
            {
                if(GiM_OK == GiM_MemCpy(f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_uri,
                    theme_catalog_loader->theme_catalog_bin.theme_catalog_file_name, theme_name_len))
                {
                    f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_id        = theme_catalog_loader->theme_catalog_id;
                    f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].start_time         = 0x00000000;
                    f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].end_time           = 0xFFFFFFFF;
                    f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_status  = INVALID;
                    f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].src_location         = getDataSource(theme_catalog_loader->theme_catalog_control.girgit_locator);

                    if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_master_theme_catalog_url,
                                                    (UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("persist_themeCatalog :Failed to open theme index catalog file - status = %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        setSecondaryState(PERSIST_THEME_CATALOG_OPEN_MASTER_THEME_CATALOG_FILE);
                    }
                }
            }
        }
    }

    GiM_DBG(("persist_themeCatalog :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS deleteThemeCatalogWrapper(GiM_LOADER *gim_loader)
{
    GiM_STATUS              status                 = GiM_ERROR;
    THEME_CATALOG_LOADER   *theme_catalog_loader   = NULL;

    GiM_DBG(("delete_themeCatalog :: gim_loader = 0x%x", gim_loader));
    if(LOADER_THEME_CATALOG != gim_loader->loader_type)
    {
        GiM_DBG(("delete_themeCatalog :: Failed cannot persist non theme catalog"));
        status  = GiM_ERROR;
    }
    else if(NULL == (theme_catalog_loader = (THEME_CATALOG_LOADER *)gim_loader->loader))
    {
        GiM_DBG(("delete_themeCatalog :: Failed NULL theme catalog info"));
        status  = GiM_ERROR;
    }
    else if(GiM_MAX_THEME_CATALOG_ENTRY <= (f_pc_state.current_thcatalog_index = getIndexofThemeCatalogInMTC(theme_catalog_loader->theme_catalog_id)))
    {
        status  = GiM_ERROR;
        GiM_DBG(("delete_themeCatalog :: theme catalog already removed"));
    }
    else
    {
        setPrimaryState(PRIMARY_STATE_DELETE);
        setSecondaryState(DELETE_LAST);

        f_pc_state.current_loader = gim_loader;
        if(GiM_ASYNCHRONOUS != (status = deleteThemeCatalog()))
        {
            setPrimaryState(PRIMARY_STATE_IDLE);
            GiM_DBG(("delete_themeCatalog :: Failed to open the file [%s] status = [%s]",
                f_persistence_master_theme_catalog_url, GiMLOG_Status(status)));
        }
    }

    GiM_DBG(("delete_themeCatalog :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS deleteThemeCatalog(void)
{
    GiM_STATUS status       = GiM_ERROR;
    ULONG      file_handle  = 0;

    f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_status = DELETE_FAILED;
    if(GiM_ASYNCHRONOUS !=
        (status = GIM_FILESYSTEM_RemoveFile(f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_uri,
        f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
    {
        status = GiM_ERROR;
    }
    else
    {
        setSecondaryState(DELETE_THEME_CATALOG_DELETE_CATALOG_FILE);
    }

    return status;
}

static GiM_STATUS deleteInvalidThemeCatalogs(void)
{
    GiM_STATUS     status              = GiM_OK;

    f_pc_state.current_thcatalog_index = 0;
    setNextInvalidThemeCatalogIndex();

    if(f_pc_state.current_thcatalog_index < GiM_MAX_THEME_CATALOG_ENTRY)
    {
        status = deleteThemeCatalog();
    }

    return status;
}

static GiM_STATUS deleteThemeCatalogCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload)
{
    GiM_STATUS               status         = GiM_ERROR;
    GiM_FILE_LIST_ENTRY     *file_entry     = NULL;
    GiM_TAG                  file_handle    = 0;

    GiM_DBG(("deleteCallBackHandler :: reason = %s \t payload = 0x%x", GiMLOG_Notification(reason), payload));
    if(reason == NOTIFICATION_FILE)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;
        if(NULL != file_entry)
        {
            GiM_DBG(("deleteCallBackHandler :: secondary state = %s", GiMLOG_SecondaryState(f_pc_state.secondary_state)));
            switch(f_pc_state.secondary_state)
            {
                case DELETE_THEME_CATALOG_DELETE_CATALOG_FILE:

                    f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[f_pc_state.current_thcatalog_index].themecatalog_status = EMPTY;
                    f_pc_state.master_theme_catalog[f_persistence_location].header.no_of_entries -= 1;

                    setNextInvalidThemeCatalogIndex();
                    if(f_pc_state.current_thcatalog_index < GiM_MAX_THEME_CATALOG_ENTRY)
                    {
                        deleteThemeCatalog();
                    }
                    else
                    {
                        /* Update Master Theme Catalog of the delete Theme catalogs */
                        if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_master_theme_catalog_url,
                                        (UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            status = GiM_ERROR;
                        }
                        else
                        {
                            setSecondaryState(DELETE_THEME_CATALOG_OPEN_MASTER_THEME_CATALOG_FILE);
                        }
                    }
                    break;

                case DELETE_THEME_CATALOG_OPEN_MASTER_THEME_CATALOG_FILE:
                    /* The Master theme catalog is opened for updating the themecatalog status */
                    if(GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, 0,
                                   (UBYTE *)&f_pc_state.master_theme_catalog[f_persistence_location].header, sizeof(MASTER_THEME_CATALOG_HEADER))))
                    {
                        status = GiM_ERROR;
                    }
                    else if(GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, sizeof(MASTER_THEME_CATALOG_HEADER),
                                    (UBYTE *)f_pc_state.master_theme_catalog[f_persistence_location].catalog_info,
                                    (sizeof(MASTER_THEME_CATALOG_ENTRY)*GiM_MAX_THEME_CATALOG_ENTRY))))
                    {
                        status = GiM_ERROR;
                    }
                    break;
                default:
                break;
            }
        }
    }

    return status;
}
#endif

static GiM_STATUS persistCallBackHandler(E_GiM_NOTIFICATION reason, ULONG payload)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_DBG(("persistCallBackHandler :: reason = %s \t payload", GiMLOG_Notification(reason), payload));

    if((f_pc_state.secondary_state >= PERSIST_SKIN_CREATE_CATALOG_FILE) &&
    (f_pc_state.secondary_state < PERSIST_SKIN_LAST))
    {
        status = persistSkinHandler(reason, payload);
    }
#ifdef PERSIST_SKIN_CATALOG
    else if((f_pc_state.secondary_state >= PERSIST_THEME_CATALOG_CREATE_MASTER_THEME_CATALOG_FILE) &&
            (f_pc_state.secondary_state < PERSIST_THEME_CATALOG_LAST))
    {
        status = persistThemeCatalogHandler(reason, payload);
    }
#endif

    if(status == GiM_ERROR)
    {
        /* create space and try persisting */
        if (FALSE == f_persist_create_space_done)
        {
            f_temp_catalog_index = f_pc_state.current_catalog_index;
            f_pc_state.current_catalog_index = 0;
            status = deleteInvalidSkins();
        }
    }

    if(status == GiM_OK)
    {
        setSecondaryState(SECONDARY_STATE_DONE);
    }
    else if(status == GiM_ERROR)
    {
        setSecondaryState(SECONDARY_STATE_ERROR);
    }
    else if(status == GiM_ASYNCHRONOUS)
    {
        status = GiM_OK;
    }

    GiM_DBG(("persistCallBackHandler :: status  = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS deleteSkinCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload)
{
    GiM_STATUS               status         = GiM_ERROR;
    GiM_FILE_LIST_ENTRY     *file_entry     = NULL;
    ULONG                    offset         = 0;
    GiM_TAG                  file_handle    = 0;
    static GIRGIT_CONTROL girgit_control = {0};
    static SKIN_CONFIG skin_config = {0};

    GiM_DBG(("deleteCallBackHandler :: reason = %s \t payload = 0x%x", GiMLOG_Notification(reason), payload));
    if(reason == NOTIFICATION_FILE)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;
        if(NULL != file_entry)
        {
            GiM_DBG(("deleteCallBackHandler :: secondary state = %s", GiMLOG_SecondaryState(f_pc_state.secondary_state)));
            switch (f_pc_state.secondary_state)
            {
                case DELETE_SKIN_OPEN_CATALOG_FILE:
                    offset = sizeof(SKIN_CATALOG_HEADER) + (sizeof(SKIN_CATALOG_ENTRY) * f_pc_state.current_catalog_index);
                    if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, offset,
                                        (UBYTE *) &f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index],
                                        sizeof(SKIN_CATALOG_ENTRY))))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("deleteCallBackHandler:GIM_FILESYSTEM_WriteFile failed - %s", GiMLOG_Status(status)));
                    }
                    else if (GiM_ASYNCHRONOUS != (status =
                        GIM_FILESYSTEM_OpenFile(f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].ctrl_uri,
                                                (UBYTE*) "r", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("deleteCallBackHandler : Failed GIM_FILESYSTEM_OpenFile control file - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        setSecondaryState(DELETE_SKIN_OPEN_CONTROL_FILE);
                    }
                    break;

                case DELETE_SKIN_OPEN_CONTROL_FILE:
                    if (GiM_OK != (status = GIRGITPARSER_ParseControlContent(file_entry->file_data,
                                                                             file_entry->file_size,
                                                                             &girgit_control)))
                    {
                        GiM_DBG(("deleteCallBackHandler : DELETE_SKIN_OPEN_CONTROL_FILE : Failed GIM_FILESYSTEM_OpenFile control file - %s", GiMLOG_Status(status)));

                        if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url,
                                       (UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("deleteCallBackHandler : GIM_FILESYSTEM_OpenFile failed - %s", GiMLOG_Status(status)));
                        }
                        else
                        {
                            setSecondaryState(DELETE_SKIN_UPDATE_CATALOG_FILE);
                        }
                    }
                    else if (GiM_ASYNCHRONOUS != (status =
                        GIM_FILESYSTEM_OpenFile(girgit_control.control.skin_control.girgit_locator.loc.uri.URI,
                                                (UBYTE*) "r", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("deleteCallBackHandler : Failed GIM_FILESYSTEM_OpenFile control file - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        GiMUtil_GetFilePath(girgit_control.control.skin_control.girgit_locator.loc.uri.URI,f_file_path);
                        setSecondaryState(DELETE_SKIN_OPEN_CONFIG_FILE);
                    }
                    break;

                case DELETE_SKIN_OPEN_CONFIG_FILE:
                    if (GiM_OK != (status = GIRGITCONFIG_ParseSkinConfigContent(file_entry->file_data,
                                                file_entry->file_size,
                                                &skin_config)))
                    {
                        if (GiM_ASYNCHRONOUS != (status =
                            GIM_FILESYSTEM_RemoveFile(girgit_control.control.skin_control.girgit_locator.loc.uri.URI,
                                                        f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("deleteCallBackHandler : GIM_FILESYSTEM_RemoveFile failed - %s", GiMLOG_Status(status)));
                        }
                        else
                        {
                            setSecondaryState(DELETE_SKIN_DELETE_CONFIG_FILE);
                        }
                    }
                    else if (GiM_ASYNCHRONOUS != (status =  deleteResourceFiles(&skin_config)))
                    {
                        status = GiM_ERROR;
                    }
                    else
                    {
                        setSecondaryState(DELETE_SKIN_DELETE_RESOURCE_FILES);
                    }
                    break;

                case DELETE_SKIN_DELETE_RESOURCE_FILES:
                    if (GiM_ERROR != (status =  resourcefile_delete_handler(payload,&skin_config)))
                    {
                        status = GiM_ASYNCHRONOUS;
                    }
                    break;

                case DELETE_SKIN_DELETE_CONFIG_FILE:
                    if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url,
                                       (UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("deleteCallBackHandler : GIM_FILESYSTEM_OpenFile failed - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        setSecondaryState(DELETE_SKIN_UPDATE_CATALOG_FILE);
                    }
                    break;

                case DELETE_SKIN_UPDATE_CATALOG_FILE:
                    /* Make the SKIN EMPTY in Catalog File */
                    GiM_DBG(("deleteCallBackHandler : Success in writing catlog entry,"
                                                " control and config resource files"));

                    f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_status = EMPTY;
                    offset = sizeof(SKIN_CATALOG_HEADER) +(sizeof(SKIN_CATALOG_ENTRY) * f_pc_state.current_catalog_index);
                    if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, offset,
                                        (UBYTE *) &f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index],
                                        sizeof(SKIN_CATALOG_ENTRY))))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("deleteCallBackHandler : GIM_FILESYSTEM_WriteFile failed - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        if (GiM_ASYNCHRONOUS != (status =
                                                GIM_FILESYSTEM_RemoveFile(f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].ctrl_uri,
                                                            f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                        {
                            status = GiM_ERROR;
                            GiM_DBG(("deleteCallBackHandler : GIM_FILESYSTEM_RemoveFile failed - %s", GiMLOG_Status(status)));
                        }
                        else
                        {
                            setSecondaryState(DELETE_SKIN_DELETE_CONTROL_FILE);
                        }
                    }
                    break;

                case DELETE_SKIN_DELETE_CONTROL_FILE:
                    status = GiM_OK;
                    break;

                default:
                    break;
            }
        }
    }
    else if(reason == NOTIFICATION_STATUS)
    {
        status = (GiM_STATUS)payload;
        GiM_DBG(("deleteCallBackHandler :: secondary state = %s", GiMLOG_SecondaryState(f_pc_state.secondary_state)));

        switch (f_pc_state.secondary_state)
        {
            case DELETE_SKIN_DELETE_RESOURCE_FILES:
                /* Done deleting resource files */
                FreeSkinConfig(&skin_config);
                GiM_MemSet(f_file_path,0,GiM_MAX_FILE_NAME_LENGTH);
                if(status == GiM_OK)
                {
                    if (GiM_ASYNCHRONOUS != (status =
                        GIM_FILESYSTEM_RemoveFile(girgit_control.control.skin_control.girgit_locator.loc.uri.URI,
                                                        f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                    {
                        status = GiM_ERROR;
                        GiM_DBG(("deleteCallBackHandler : GIM_FILESYSTEM_RemoveFile failed - %s", GiMLOG_Status(status)));
                    }
                    else
                    {
                        setSecondaryState(DELETE_SKIN_DELETE_CONFIG_FILE);
                    }
                }
                break;

            default:
                break;

        }
    }

    return status;
}

static void FreeSkinConfig(SKIN_CONFIG* skin_config)
{
    UBYTE resolution_iterator = 0;

    UBYTE platform_iterator = 0;
    if(skin_config != NULL)
    {
        if(skin_config->girgit_platform_info != NULL)
        {
            for(platform_iterator = 0; platform_iterator < skin_config->num_of_platforms; platform_iterator++)
            {
                if(skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info != NULL)
                {
                    for(resolution_iterator = 0; resolution_iterator < skin_config->girgit_platform_info[platform_iterator].num_of_resolutions; resolution_iterator++)
                    {
                        GiM_Free((void**)&(skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info[resolution_iterator].resolution_desc.girgit_file_list));
                    }
                    GiM_Free((void**)&(skin_config->girgit_platform_info[platform_iterator].girgit_file_list_info));
                }
            }
            GiM_Free((void**)&(skin_config->girgit_platform_info));
        }
    }
}

static GiM_STATUS deleteCallBackHandler(E_GiM_NOTIFICATION reason,ULONG payload)
{
    GiM_STATUS status = GiM_ERROR;

    if((f_pc_state.secondary_state >= DELETE_SKIN_OPEN_CATALOG_FILE) &&
        (f_pc_state.secondary_state < DELETE_SKIN_CATALOG_LAST))
    {
        status = deleteSkinCallBackHandler(reason, payload);
    }
#ifdef PERSIST_SKIN_CATALOG
    else if((f_pc_state.secondary_state >= DELETE_THEME_CATALOG_DELETE_CATALOG_FILE) &&
        (f_pc_state.secondary_state < DELETE_THEME_CATALOG_LAST))
    {
        status = deleteThemeCatalogCallBackHandler(reason, payload);
    }
#endif
    if((f_pc_state.primary_state == PRIMARY_STATE_INIT) && (status == GiM_ERROR))
    {
        status = GiM_OK;
    }
    else if(status == GiM_OK)
    {
        status = deleteDone();
    }

    if(status == GiM_OK)
    {
        setSecondaryState(SECONDARY_STATE_DONE);
    }
    else if(status == GiM_ERROR)
    {
        setSecondaryState(SECONDARY_STATE_ERROR);
    }
    else if(status == GiM_ASYNCHRONOUS)
    {
        status = GiM_OK;
    }

    GiM_DBG(("deleteCallBackHandler :: status = %s", GiMLOG_Status(status)));

    return status;
}

static GiM_STATUS handleTimeNotificationForSkinCatalog(void)
{
    GiM_STATUS status            = GiM_ERROR;
    ULONG      current_ansi_time = 0;
    ULONG      skin_count        = 0;
    BOOLEAN    update_catalog    = FALSE;
    GiM_TAG    file_handle       = 0;

    status = GiM_GetCurrentUTCTimeAsLong(&current_ansi_time);
    GiM_DBG(("PERSISTENCECONTROLLER_HandleTimeNotification :: GetCurrentUTCTimeAsLong status = %s", GiMLOG_Status(status)));

    for (skin_count = 0; skin_count < GiM_MAX_SKIN; skin_count++)
    {
        if ((VALID_ACTIVE == f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_count].skin_status)
        && (f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_count].end_time <= current_ansi_time))
        {
            f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_count].skin_status = INVALID;
            update_catalog = TRUE;
        }
    }

    GiM_DBG(("PERSISTENCECONTROLLER_HandleTimeNotification :: update_catalog = %s", GiMLOG_BooleanStatus(update_catalog)));
    if(TRUE == update_catalog)
    {
        if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url,
                                    (UBYTE*) "r+", 0, f_pc_handle,PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
        {
            status = GiM_ERROR;
        }
        else
        {
            setPrimaryState(PRIMARY_STATE_HANDLE_TDT);
            setSecondaryState(HANDLE_TDT_OPEN_SKIN_CATALOG_FILE);
        }
    }
    else
    {
        status = GiM_OK;
    }

    return status;
}

static GiM_STATUS handleTimeNotificationForThemeCatalog(void)
{
    GiM_STATUS status              = GiM_ERROR;
    ULONG      current_ansi_time   = 0;
    ULONG      catalog_index       = 0;
    BOOLEAN    update_mtc_catalog  = FALSE;
    GiM_TAG    file_handle         = 0;


    status = GiM_GetCurrentUTCTimeAsLong(&current_ansi_time);
    GiM_DBG(("PERSISTENCECONTROLLER_HandleTimeNotification :: GetCurrentUTCTimeAsLong status = %s", GiMLOG_Status(status)));

    for(catalog_index = 0; catalog_index < GiM_MAX_THEME_CATALOG_ENTRY; catalog_index++)
    {
        if((f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[catalog_index].end_time < current_ansi_time) &&
            (f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[catalog_index].themecatalog_status == VALID_ACTIVE))
        {
            f_pc_state.master_theme_catalog[f_persistence_location].catalog_info[catalog_index].themecatalog_status = INVALID;
            update_mtc_catalog = TRUE;
        }
    }

    if(TRUE == update_mtc_catalog)
    {
        if(GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_master_theme_catalog_url,
                                    (UBYTE*) "r+", 0, f_pc_handle,PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
        {
            status = GiM_ERROR;
        }
        else
        {
            setPrimaryState(PRIMARY_STATE_HANDLE_TDT);
            setSecondaryState(HANDLE_TDT_OPEN_THEME_CATALOG_FILE);
        }
    }
    else
    {
        status = GiM_OK;
    }
    return status;
}

static GiM_STATUS tdtCallbackHandler(E_GiM_NOTIFICATION reason,ULONG payload)
{
    GiM_FILE_LIST_ENTRY     *file_entry     = NULL;
    GiM_STATUS              status = GiM_ERROR;

    GiM_DBG(("tdtCallbackHandler :: reason = %s \t payload = 0x%x",
                GiMLOG_Notification(reason), payload));

    if(NOTIFICATION_FILE == reason)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;

        if(file_entry != NULL)
        {
            switch (f_pc_state.secondary_state)
            {
                case HANDLE_TDT_OPEN_SKIN_CATALOG_FILE:
                    if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, sizeof(SKIN_CATALOG_HEADER),
                                            (UBYTE *) f_pc_state.skin_catalog[f_persistence_location].catalog_info,
                                            sizeof(SKIN_CATALOG_ENTRY) * GiM_MAX_SKIN)))
                    {
                        GiM_DBG(("tdtCallbackHandler:GIM_FILESYSTEM_WriteFile failed %s",GiMLOG_Status(status)));
                    }
                    else
                    {
                        status = handleTimeNotificationForThemeCatalog();
                    }
                    break;

                case HANDLE_TDT_OPEN_THEME_CATALOG_FILE:
                    if(GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle,sizeof(MASTER_THEME_CATALOG_HEADER),
                        (UBYTE *)f_pc_state.master_theme_catalog[f_persistence_location].catalog_info,
                        sizeof(MASTER_THEME_CATALOG_ENTRY) * GiM_MAX_THEME_CATALOG_ENTRY)))
                    {
                        GiM_DBG(("tdtCallbackHandler:GIM_FILESYSTEM_WriteFile failed %s",GiMLOG_Status(status)));
                    }
                    break;

                default:
                    break;

            }
        }
        else
        {
            GiM_ERROR_DBG(("tdtCallbackHandler :: NULL file entry list"));
        }
    }

    if(status == GiM_ASYNCHRONOUS)
    {

    }
    else if(status == GiM_OK)
    {
        setSecondaryState(SECONDARY_STATE_DONE);
    }
    else
    {
        setSecondaryState(SECONDARY_STATE_ERROR);
    }

    GiM_DBG(("tdtCallbackHandler :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS persistSkin(GiM_LOADER *gim_loader)
{
    GiM_STATUS               status          = GiM_ERROR;
    SKIN_LOADER             *skin_loader     = NULL;
    LONG                     skin_index      = 0;
    GiM_NVRAM_THEME_INFO     nv_theme_info   = {0};
    ULONG                    storage_type    = 0;

    GiM_ENTRY_DBG(("persistSkin()"));
    GiM_DBG(("persistSkin :: gim_loader = 0x%x", gim_loader));

    if (LOADER_SKIN != gim_loader->loader_type)
    {
        GiM_DBG(("persistSkin :: Failed cannot persist non skin"));
        status  = GiM_ERROR;
    }
    else if (NULL == (skin_loader = (SKIN_LOADER*)(gim_loader->loader)))
    {
        GiM_DBG(("persistSkin :: Failed NULL skin info"));
        status  = GiM_ERROR;
    }
    else if (FALSE == isSkinPersistable(skin_loader->skin_category))
    {
        GiM_DBG(("persistSkin :: skin type should not be saved"));
        status  = GiM_NOT_SUPPORTED;
    }
    else if ((skin_index = getIndexOfSkinInCatalog(skin_loader->skin_category, &storage_type)) < GiM_MAX_SKIN)
    {
        if(GiMUtil_isSkinPersisted(&skin_loader->skin_control.girgit_locator) == FALSE){
            GiM_DBG(("persistSkin :: another skin already persisted for same skin category.... deleting existing skin"));
            setPrimaryState(PRIMARY_STATE_PERSIST);
            f_pc_state.current_loader = gim_loader;
            f_pc_state.current_catalog_index = skin_index;
            f_persist_delete_unsused_skin = TRUE;
            status = deleteSkin();
        }
        else 
        {
            GiM_DBG(("persistSkin :: skin already persisted"));

            if(DATA_SOURCE_FLASH == storage_type)
            {
                /* it's a resident theme - Theme ID needs to be stored in the NVRAM */
                nv_theme_info.theme_id = skin_loader->skin_control.project_info.skin_id;
                status = GiM_NvramPutThemeInfo((void *)&nv_theme_info);
                if(GiM_OK != status)
                {
                    GiM_DBG(("persistSkin :: NVRAM write failed"));
                }
                else
                {
                    skin_loader->persistedResolutions = skin_loader->skin_control.project_info.resolution_modified;
                    skin_loader->applied_time = f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_index].persisted_time;
                    status  = GiM_CATALOG_ALREADY_SAVED;
                }
            }
            else if((skin_loader->acquiredResolutions &
                    f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_index].persistedResolutions)!= skin_loader->acquiredResolutions)
            {
                setPrimaryState(PRIMARY_STATE_PERSIST);
                f_pc_state.current_loader = gim_loader;
                f_pc_state.current_catalog_index = skin_index;
                f_persist_delete_unsused_skin = TRUE;
                status = deleteSkin();
            }
            else
            {
                skin_loader->persistedResolutions = f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_index].persistedResolutions;
                skin_loader->applied_time = f_pc_state.skin_catalog[f_persistence_location].catalog_info[skin_index].persisted_time;
                status  = GiM_CATALOG_ALREADY_SAVED;
            }
        }
    }
    /* Check for free space in catalog table */
    else if (GiM_MAX_SKIN <= (f_pc_state.current_catalog_index = getFreeIndexInCatalogTable()))
    {
        GiM_DBG(("persist_skin :: No free entry in table - failed %d", f_pc_state.current_catalog_index));
        status  = GiM_NO_MEMORY;
    }
    else
    {
        setPrimaryState(PRIMARY_STATE_PERSIST);
        setSecondaryState(PERSIST_LAST);

        f_pc_state.current_loader = gim_loader;

        GiM_DBG(("persistSkin :: creating control file name"));
        makeControlFileName(skin_loader->skin_config->skin_name,
                            f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].ctrl_uri);

        f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_type = skin_loader->skin_category;
        f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].start_time = skin_loader->skin_control.project_info.start_time;
        f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].end_time = skin_loader->skin_control.project_info.end_time;
        GiM_GetCurrentUTCTimeAsLong(&f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].persisted_time);
        f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_id = skin_loader->skin_control.project_info.skin_id;
        f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].persistedResolutions = skin_loader->acquiredResolutions;

        /* At this time if system shuts down, it will try to delete this entry */
        f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_status = INVALID;

        f_persist_create_space_done = FALSE;
        f_persist_delete_unsused_skin = FALSE;

        status = storeFiles();
        if(status != GiM_ASYNCHRONOUS)
        {
            setPrimaryState(PRIMARY_STATE_IDLE);
        }
    }

    GiM_DBG(("persistSkin :: status = %s", GiMLOG_Status(status)));
    return status;
}

/* delete only current loader_id */
static GiM_STATUS deleteSkinWrapper(GiM_LOADER *gim_loader)
{
    GiM_STATUS      status          = GiM_ERROR;
    SKIN_LOADER*    skin_loader     = NULL;
    ULONG           storage_type    = 0;
    GiM_NVRAM_THEME_INFO     nv_theme_info   = {0};

    GiM_ENTRY_DBG(("deleteSkinWrapper()"));
    GiM_DBG(("deleteSkinWrapper :: gim_loader = 0x%x", gim_loader));

    if (LOADER_SKIN != gim_loader->loader_type)
    {
        GiM_DBG(("deleteSkinWrapper :: Failed cannot persist non skin"));
        status  = GiM_ERROR;
    }
    else if (NULL == (skin_loader = (SKIN_LOADER*)(gim_loader->loader)))
    {
        GiM_DBG(("deleteSkinWrapper :: Failed NULL skin info"));
        status  = GiM_ERROR;
    }
    else if ((f_pc_state.current_catalog_index =
              getIndexOfSkinInCatalog(skin_loader->skin_category, &storage_type)) >= GiM_MAX_SKIN)
    {
        GiM_DBG(("deleteSkinWrapper :: Skin not found in saved catalog table "));
        status  = GiM_OK;
    }
    else if(storage_type == DATA_SOURCE_FLASH)
    {
        if(skin_loader->skin_category == SKIN_DERIVED_THEME)
        {
            nv_theme_info.theme_id = 0;
            status = GiM_NvramPutThemeInfo((void *)&nv_theme_info);
            if(GiM_OK != status)
            {
                GiM_DBG(("deleteSkinWrapper :: NVRAM write failed"));
            }
        }
        else
        {
            status = GiM_OK;
        }
    }
    else
    {
        setPrimaryState(PRIMARY_STATE_DELETE);
        setSecondaryState(DELETE_LAST);

        f_pc_state.current_loader = gim_loader;

        status = deleteSkin();
        if(status != GiM_ASYNCHRONOUS)
        {
            setPrimaryState(PRIMARY_STATE_IDLE);
        }
    }

    GiM_DBG(("deleteSkinWrapper :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("deleteSkinWrapper()"));
    return status;
}

static GiM_STATUS persistControlFile(_in_ ULONG file_handle,UBYTE* config_url)
{
    GiM_STATUS status = GiM_ERROR;
    SKIN_LOADER *skin_loader = NULL;
    UBYTE data[255] = {0};
    UBYTE file_name[GiM_MAX_URI_SIZE] = {0};
    UBYTE offset = 0;
    USHORT url_len = 0;

    GiM_ENTRY_DBG(("persistControlFile()"));
    GiM_DBG(("persistControlFile :: file_handle = 0x%x \t config_url = %s", file_handle, config_url));
    GiM_DBG(("persistControlFile :: current_loader = 0x%x", f_pc_state.current_loader));

    if(f_pc_state.current_loader != NULL)
    {
        skin_loader = (SKIN_LOADER*)f_pc_state.current_loader->loader;

        if(skin_loader != NULL)
        {
            *(data+offset) = (GIRGIT_CONTENT_UPDATE_CTRL & 0xFF);
            offset += sizeof(UBYTE);

            /* Syntax Version */
            *(data+offset) = 0;
            offset += sizeof(UBYTE);

            /* File Version */
            *(data+offset) = 0;
            offset += sizeof(ULONG);

            *(data+offset) = (skin_loader->skin_control.girgit_action & 0xFF);
            offset += sizeof(UBYTE);

            *(data+offset) = (skin_loader->skin_control.update_mode & 0xFF);
            offset += sizeof(UBYTE);

            GiMUtil_GetLongFromByteArray((UBYTE*)&(skin_loader->skin_control.cfg_version),(data+offset));
            offset += sizeof(ULONG);

            if(skin_loader->skin_control.girgit_action == GIRGIT_ACTION_LOAD_LANGUAGE_PACK)
            {
                GiM_MemCpy(data+offset,skin_loader->skin_control.lang_code.lang,sizeof(GiM_ISO639));
                offset += sizeof(GiM_ISO639);

                *(data+offset) = (skin_loader->skin_control.image_mirror_type & 0xFF);
                offset += sizeof(UBYTE);
            }

            /* Proj info Syntax Version */
            *(data+offset) = 0;
            offset += sizeof(UBYTE);

            *(data+offset) = (skin_loader->skin_control.project_info.project_type & 0xFF);
            offset += sizeof(UBYTE);

            GiMUtil_GetLongFromByteArray((UBYTE*)&(skin_loader->skin_control.project_info.project_id),(data+offset));
            offset += sizeof(ULONG);

            GiMUtil_GetLongFromByteArray((UBYTE*)&(skin_loader->skin_control.project_info.project_version),(data+offset));
            offset += sizeof(ULONG);

            GiMUtil_GetLongFromByteArray((UBYTE*)&(skin_loader->skin_control.project_info.skin_id),(data+offset));
            offset += sizeof(ULONG);

            GiMUtil_GetShortFromByteArray((UBYTE*)&(skin_loader->skin_control.project_info.resolution_modified),(data+offset));
            offset += sizeof(USHORT);

            GiMUtil_GetLongFromByteArray((UBYTE*)&(skin_loader->skin_control.project_info.start_time),(data+offset));
            offset += sizeof(ULONG);

            GiMUtil_GetLongFromByteArray((UBYTE*)&(skin_loader->skin_control.project_info.end_time),(data+offset));
            offset += sizeof(ULONG);

            /* girgitlocator Syntax Version */
            *(data+offset) = 0;
            offset += sizeof(UBYTE);

            *(data+offset) = (GIRGIT_LOCATE_MODE_URI_REF & 0xFF);
            offset += sizeof(UBYTE);

            GiM_DBG(("persistControlFile :: creating config file name"));
            makeConfigFileName(skin_loader->skin_config->skin_name, file_name);
            GIM_FILESYSTEM_makeFileURLfromFileName(f_persistence_location, file_name, config_url);
            GiM_DBG(("persistControlFile :: URL name = %s", config_url));

            GiM_StrLen(config_url, &url_len);

            *(data+offset) = (UBYTE)url_len;
            offset += sizeof(UBYTE);

            GiM_MemCpy(data+offset,config_url,url_len);
            offset += url_len;
        }

       status = GIM_FILESYSTEM_WriteFile(file_handle,0,data,offset);
       if(GiM_ERROR == status)
       {
            GiM_ERROR_DBG(("persistControlFile :: GIM_FILESYSTEM_WriteFile - write error : status = %s", GiMLOG_Status(status)));
       }
    }

    GiM_DBG(("persistControlFile :: status = %s", GiMLOG_Status(status)));
    GiM_EXIT_DBG(("persistControlFile()"));

    return status;
}

static GiM_STATUS persistConfigFile(_in_ ULONG file_handle)
{
    GiM_STATUS status = GiM_ERROR;
    SKIN_LOADER *skin_loader = NULL;

    GiM_DBG(("persistConfigFile :: file_handle = 0x%x", file_handle));

    if(f_pc_state.current_loader != NULL)
    {
        skin_loader = (SKIN_LOADER*)f_pc_state.current_loader->loader;

        if(skin_loader != NULL)
        {
            status = GIM_FILESYSTEM_WriteFile(file_handle, 0,
                                (UBYTE *) skin_loader->skin_config->config_bin.skin_cfg_binary_data,
                                skin_loader->skin_config->config_bin.skin_cfg_binary_data_len);
            if(GiM_ERROR == status)
            {
                GiM_ERROR_DBG(("persistConfigFile :: GIM_FILESYSTEM_WriteFile - write failure : status = %s", GiMLOG_Status(status)));
            }
        }
    }

    GiM_DBG(("persistConfigFile :: status = %s", GiMLOG_Status(status)));
    return status;
}

/* fill the catalog table */
static GiM_STATUS initializePersistedSkinCatalogTableFromFileData(ULONG file_handle,ULONG file_size, UBYTE *file_data)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: file_size = 0x%x, file_data = 0x%x", file_size, file_data));

    if((0 == file_size) && (NULL == file_data))
    {
        status = GiM_OK;
        GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: Error opening the file [%s]", f_persistence_skin_catalog_url));
        GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: DU/Themes will not be able to load - only base theme is loaded"));
    }
    else
    {
        if (file_size < (sizeof(SKIN_CATALOG_HEADER)))
        {
            GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: file size is less than header"));
            status = GiM_ERROR;
        }
        else if (GiM_OK != GiM_MemCpy(&f_pc_state.skin_catalog[f_persistence_location].header,
                                      file_data, sizeof(SKIN_CATALOG_HEADER)))
        {
            GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: GiM_MemCpy failed"));
            status = GiM_ERROR;
        }
        else if ((file_size < (sizeof(SKIN_CATALOG_HEADER) +
                 (sizeof(SKIN_CATALOG_ENTRY) * f_pc_state.skin_catalog[f_persistence_location].header.no_of_entries)) ||
                 (f_pc_state.skin_catalog[f_persistence_location].header.no_of_entries > GiM_MAX_SKIN)))
        {
            GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: size of file incorrect"));
            status = GiM_ERROR;
        }
        else if (GiM_OK != GiM_MemCpy(f_pc_state.skin_catalog[f_persistence_location].catalog_info,
                           file_data + sizeof(SKIN_CATALOG_HEADER),
                           sizeof(SKIN_CATALOG_ENTRY) * f_pc_state.skin_catalog[f_persistence_location].header.no_of_entries))
        {
            GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: GiM_MemCpy failed"));
            status = GiM_ERROR;
        }
        else
        {
            GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: data copied from file to table"));
            status = GiM_OK;
        }

        if(GiM_OK == status)
        {
            /* Check GID matches */
            if((f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_version != f_pc_state.skin_catalog[f_persistence_location].header.GID_version) ||
                (f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_id != f_pc_state.skin_catalog[f_persistence_location].header.GID_id))
            {
                GiM_DBG(("initializePersistedSkinCatalogTableFromFileData : GID not matching, invalidate entries "));
                invalidateSavedSkinCatalog(&f_pc_state.skin_catalog[f_persistence_location],SKIN_MAX_CATEGORIES); /* Invalidate expired skins */
                if (GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_handle,
                                        0, (UBYTE *) &f_pc_state.skin_catalog[f_persistence_location],
                                        (sizeof(f_pc_state.skin_catalog[f_persistence_location].header)+
                                        sizeof(f_pc_state.skin_catalog[f_persistence_location].catalog_info)))))
                {
                    status = GiM_OK;
                    GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :GIM_FILESYSTEM_WriteFile failed %s", GiMLOG_Status(status)));
                }
            }
        }
    }

    GiM_DBG(("initializePersistedSkinCatalogTableFromFileData :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS initializePersistedMasterThemeCatalogTableFromFileData(ULONG file_size, UBYTE *file_data)
{
    GiM_STATUS status = GiM_ERROR;

    if((0 != file_size) && (NULL != file_data))
    {
        if(file_size < (sizeof(MASTER_THEME_CATALOG_HEADER)))
        {
            GiM_DBG(("InitializePersistedMasterThemeCatalogTableFromFileData :: file size is less than header"));
        }
        else if(GiM_OK != (status = GiM_MemCpy(&f_pc_state.master_theme_catalog[f_persistence_location].header,file_data,sizeof(MASTER_THEME_CATALOG_HEADER))))
        {
            GiM_DBG(("InitializePersistedMasterThemeCatalogTableFromFileData :: GiM_MemCpy failed"));
        }
        else if((file_size < (sizeof(MASTER_THEME_CATALOG_HEADER) +
               (sizeof(MASTER_THEME_CATALOG_ENTRY) * f_pc_state.master_theme_catalog[f_persistence_location].header.no_of_entries))) ||
               (f_pc_state.master_theme_catalog[f_persistence_location].header.no_of_entries > GiM_MAX_THEME_CATALOG_ENTRY))
        {
            GiM_DBG(("InitializePersistedMasterThemeCatalogTableFromFileData :: size of file incorrect"));
        }
        else if (GiM_OK != (status = GiM_MemCpy(&f_pc_state.master_theme_catalog[f_persistence_location].catalog_info,
                                                file_data + sizeof(MASTER_THEME_CATALOG_HEADER),
                                                (sizeof(MASTER_THEME_CATALOG_ENTRY) * f_pc_state.master_theme_catalog[f_persistence_location].header.no_of_entries))))
        {
            GiM_DBG(("InitializePersistedMasterThemeCatalogTableFromFileData :: GiM_MemCpy failed"));
        }
        else
        {
            GiM_DBG(("InitializePersistedMasterThemeCatalogTableFromFileData :: data copied from file to table"));
            status = GiM_OK;
        }
#ifdef PERSIST_SKIN_CATALOG
        if(GiM_OK == status)
        {
            status = deleteInvalidThemeCatalogs();
        }
#endif
    }
    else
    {
        /* Open Skin catalog Data */
        status = GiM_OK;
        GiM_DBG(("InitializePersistedMasterThemeCatalogTableFromFileData :: Error opening the file [%s], file_size = [0x%x], file_data = [0x%x]",
                    f_persistence_master_theme_catalog_url, file_size, file_data));
    }


    GiM_DBG(("fillMTCTableFromFileData :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS storeFiles(void)
{
    GiM_STATUS      status      = GiM_ERROR;
    ULONG           file_handle = 0;

    GiM_DBG(("storeFiles :: "));
    if (GiM_ASYNCHRONOUS != (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url,
                                   (UBYTE*) "r+", 0, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
    {
        status = GiM_ERROR;
        GiM_DBG(("persistCallBackHandler : GIM_FILESYSTEM_OpenFile failed - %s", GiMLOG_Status(status)));
    }
    else
    {
        setSecondaryState(PERSIST_SKIN_OPEN_CATALOG_FILE);
    }

    GiM_DBG(("storeFiles :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS deleteSkin(void)
{
    GiM_STATUS status       = GiM_ERROR;
    ULONG      file_handle  = 0;

    GiM_DBG(("deleteSkin :: "));

    f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_status = DELETE_FAILED;

    if (GiM_ASYNCHRONOUS == (status = GIM_FILESYSTEM_OpenFile(f_persistence_skin_catalog_url,
                                    (UBYTE*) "r+", 0, f_pc_handle,PERSISTENCECONTROLLER_CallBackHandler,&file_handle)))
    {
        setSecondaryState(DELETE_SKIN_OPEN_CATALOG_FILE);
    }

    GiM_DBG(("deleteSkin :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS deleteDone(void)
{
    GiM_STATUS status = GiM_ERROR;

    GiM_DBG(("deleteDone ::"));

    GiM_DBG(("deleteDone :: primary state = %s", GiMLOG_primaryState(f_pc_state.primary_state)));
    if(f_pc_state.primary_state == PRIMARY_STATE_INIT)
    {
        status = deleteInvalidSkins();
    }
    else if(f_pc_state.primary_state == PRIMARY_STATE_PERSIST)
    {
        if(f_persist_delete_unsused_skin == TRUE)
        {
            status = persistSkin(f_pc_state.current_loader);
            if(status != GiM_ASYNCHRONOUS)
            {
                setPrimaryState(PRIMARY_STATE_PERSIST);
                setSecondaryState(SECONDARY_STATE_ERROR);
            }
        }
        else 
        {
            status = deleteInvalidSkins();
            if (GiM_OK == status)
            {
                f_persist_create_space_done = TRUE;
                f_pc_state.current_catalog_index = f_temp_catalog_index;
                storeFiles();
            }
        }
    }
    else
    {
      status = GiM_OK;
    }

    GiM_DBG(("deleteDone :: statys = %s", GiMLOG_Status(status)));
    return status;
}

/* check if skin persistable type */
static BOOLEAN isSkinPersistable(E_GiM_SKIN_CATEGORY skin_type)
{
    BOOLEAN is_skin_savable = FALSE;

    GiM_DBG(("isSkinPersistable :: skin_type = %s",GiMLOG_ProjectType(skin_type)));

    //Epg Update (EU), Language Pack and Derived Theme should always be persisted
    if ((SKIN_DERIVED_THEME == skin_type) ||(SKIN_LANGUAGE_PACK == skin_type) ||(SKIN_BASE_EPG_UPDATE == skin_type))
    {
        is_skin_savable = TRUE;
    }
    else if ((SKIN_BASE_DU == skin_type) || (SKIN_THEME_DU == skin_type) || (SKIN_EPG_UPDATE_DU== skin_type))
    {
        if (TRUE == GiM_IsDUSavable())
        {
            is_skin_savable = TRUE;
        }
    }

    GiM_DBG(("isSkinPersistable :: is_skin_savable = %s",GiMLOG_BooleanStatus(is_skin_savable)));
    return is_skin_savable;
}

/* Create catalog file for the first time */
static GiM_STATUS createDefaultCatalogFile(void)
{
    GiM_STATUS status = GiM_OK;

    GiM_DBG(("createDefaultCatalogFile :: "));

    f_pc_state.skin_catalog[f_persistence_location].header.syntax_ver    = CATALOG_SYNTAX_VERSION;
    f_pc_state.skin_catalog[f_persistence_location].header.GID_version   = f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_version;
    f_pc_state.skin_catalog[f_persistence_location].header.GID_id        = f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_id;
    f_pc_state.skin_catalog[f_persistence_location].header.no_of_entries = GiM_MAX_SKIN;

    return status;
}

/* Get empty index in saved catalog table */
static LONG getFreeIndexInCatalogTable(void)
{
    LONG index = 0;
    LONG found_index = GiM_MAX_SKIN;

    GiM_DBG(("getFreeIndexInCatalogTable :: "));

    for (index = 0; index < GiM_MAX_SKIN; index++)
    {
        if (EMPTY == f_pc_state.skin_catalog[f_persistence_location].catalog_info[index].skin_status)
        {
            found_index = index;
            break;
        }
    }

    GiM_DBG(("getFreeIndexInCatalogTable :: index = %d", index));
    return found_index;
}

/* Check if skin id present in catalog table */
static LONG getIndexOfSkinInCatalog(E_GiM_SKIN_CATEGORY skin_type, ULONG *storage_type)
{
    LONG catalog_index = 0;
    LONG skin_index = 0;
    LONG found_index = GiM_MAX_SKIN;

    GiM_DBG(("getIndexOfSkinInCatalog :: skin_type = %s", GiMLOG_ProjectType(skin_type)));

    for (catalog_index = 0; catalog_index < DATA_SOURCE_LAST; catalog_index++)
    {
        for (skin_index = 0; skin_index < GiM_MAX_SKIN; skin_index++)
        {
            if((EMPTY != f_pc_state.skin_catalog[catalog_index].catalog_info[skin_index].skin_status)&&
                (skin_type == f_pc_state.skin_catalog[catalog_index].catalog_info[skin_index].skin_type))
            {
                found_index = skin_index;
                *storage_type = catalog_index;
                break;
            }
        }
    }

    GiM_DBG(("getIndexOfSkinInCatalog :: found_index = %d", found_index));
    return found_index;
}

/* get a unique control file name */
static void makeControlFileName(UBYTE *theme_name, UBYTE *file_url)
{
    UBYTE add_control[] = "_control.bin";
    UBYTE file_name[GiM_MAX_URI_SIZE] = {0};
    USHORT str_len = 0, str_len_prefix = 0,str_len_sufix = 0;
    UBYTE file_prefix[] = "gim_";

    GiM_DBG(("makeControlFileName :: theme_name = %s", theme_name));

    GiM_StrLen(theme_name, &str_len);
    GiM_StrLen(file_prefix, &str_len_prefix);
    GiM_StrLen(add_control, &str_len_sufix);

    GiM_StrCpy(file_name, file_prefix);
    GiM_StrCat(file_name, theme_name);

    if (GiM_MAX_URI_SIZE > (str_len + str_len_prefix + str_len_sufix))
    {
        GiM_StrCat(file_name, add_control);
    }
    else
    {
        GiM_MemCpy((file_name + GiM_MAX_URI_SIZE-1) - str_len_sufix,
                    add_control, str_len_sufix);
    }

    file_name[GiM_MAX_URI_SIZE - 1] = 0;

    GIM_FILESYSTEM_makeFileURLfromFileName(f_persistence_location,file_name,file_url);

    GiM_DBG(("makeControlFileName :: file_url = %s", file_url));

}

/* get a unique config file name */
static void makeConfigFileName(UBYTE *theme_name, UBYTE *file_name)
{
    UBYTE add_config[] = "_skin_cfg.bin";
    USHORT str_len = 0, str_len_prefix = 0,str_len_sufix = 0;
    UBYTE file_prefix[] = "gim_";
    
    GiM_DBG(("makeConfigFileName :: theme_name = %s", theme_name));

    GiM_StrLen(theme_name, &str_len);
    GiM_StrLen(file_prefix, &str_len_prefix);
    GiM_StrLen(add_config, &str_len_sufix);


    GiM_StrCpy(file_name, file_prefix);
    GiM_StrCat(file_name, theme_name);

    if (GiM_MAX_URI_SIZE > (str_len + str_len_prefix + str_len_sufix ))
    {
        GiM_StrCat(file_name, add_config);
    }
    else
    {
        GiM_MemCpy((file_name + GiM_MAX_URI_SIZE-1) - str_len_sufix,
                    add_config, str_len_sufix);
    }
    file_name[GiM_MAX_URI_SIZE - 1] = 0;

    GiM_DBG(("makeConfigFileName :: file_name = %s", file_name));

}

static GiM_STATUS resourcefile_persist_handler(ULONG payload)
{
    GiM_STATUS status = GiM_ERROR;
    GiM_FILE_LIST_ENTRY     *file_entry = NULL;
    ULONG                   file_handle = 0;
    SKIN_LOADER *skin_loader = (SKIN_LOADER*)f_pc_state.current_loader->loader;
    UBYTE       file_name[GiM_MAX_FILE_NAME_LENGTH]  = {0};
    UBYTE   *file_data = NULL;
    ULONG   file_size = 0;

    GiM_DBG(("resourcefile_persist_handler :: payload = 0x%x", payload));

    file_entry = (GiM_FILE_LIST_ENTRY*)payload;
     /* write resource data to file */
    if(file_entry != NULL)
    {
        status = getFileDataToPersist(skin_loader,&file_data, &file_size);

        if(status == GiM_OK)
        {
            if(GiM_OK != (status = GIM_FILESYSTEM_WriteFile(file_entry->file_handle, 0,file_data,file_size)))
            {
                GiM_DBG(("resourcefile_persist_handler :: GIM_FILESYSTEM_WriteFile failed %s", GiMLOG_Status(status)));
            }
            else
            {
                SKINLOADER_getResourceFileToLoad(skin_loader->skin_config,file_name,
                    f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].persistedResolutions,
                    &f_current_platform_index,&f_current_resolution_index,&f_current_file_index,f_file_path);

                if(file_name[0] != '\0')
                {
                    status = getFileDataToPersist(skin_loader,&file_data, &file_size);

                    if(status == RP_OK)
                    {
                        status = GIM_FILESYSTEM_OpenFile(file_name,(UBYTE*) "w", file_size, f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle);
                        if(status != GiM_ASYNCHRONOUS)
                        {
                             GiM_DBG(("resourcefile_persist_handler :: GIM_FILESYSTEM_OpenFile failed %s", GiMLOG_Status(status)));
                        }
                    }
                }                
            }
        }
    }
    else
    {
        GiM_DBG(("resourcefile_persist_handler :: NULL file list entry"));
    }

    if (GiM_ASYNCHRONOUS != status)
    {
        /*Stop persisting */
        if (GiM_OK == status)
        {
            GiM_DBG(("resourcefile_persist_handler :: Success all resources persisted"));
        }
        else
        {
            GiM_DBG(("resourcefile_persist_handler :: Error occured, stop persisting status 0x%x", status));
        }
        persistCallBackHandler(NOTIFICATION_STATUS,status);
    }

    GiM_DBG(("resourcefile_persist_handler :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS resourcefile_delete_handler(ULONG payload, SKIN_CONFIG* skin_config)
{
    GiM_STATUS              status = GiM_ERROR;
    GiM_FILE_LIST_ENTRY     *file_entry = NULL;
    ULONG file_handle = 0;
    UBYTE       file_name[GiM_MAX_FILE_NAME_LENGTH]  = {0};

    GiM_DBG(("resourcefile_delete_handler ::skin_config = 0x%x \t payload = 0x%x",skin_config, payload));

    if(payload != 0)
    {
        file_entry = (GiM_FILE_LIST_ENTRY*)payload;

        if (GiM_ERROR == file_entry->file_size)
        {
            status = GiM_ERROR;
            GiM_DBG(("resourcefile_delete_handler :: Error occured, stop deleting status 0x%x", status));
        }
        else
        {
            status = GiM_OK;

            SKINLOADER_getResourceFileToLoad(skin_config,file_name,
                f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].persistedResolutions,
                &f_current_platform_index,&f_current_resolution_index,&f_current_file_index,f_file_path);

            if(file_name[0] != '\0')
            {
                if(GiM_ASYNCHRONOUS != (status =
                GIM_FILESYSTEM_RemoveFile(file_name,f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
                {
                    GiM_DBG(("resourcefile_delete_handler :: delete failed for %s status %s", file_name,GiMLOG_Status(status)));
                }
            }
            else
            {
                GiM_DBG(("resourcefile_delete_handler :: Success all resources deleted"));
                deleteCallBackHandler(NOTIFICATION_STATUS,status);
            }
        }
    }

    GiM_DBG(("resourcefile_delete_handler :: status = %s", GiMLOG_Status(status)));
    return status;
}

static GiM_STATUS deleteResourceFiles(SKIN_CONFIG* skin_config)
{
    ULONG file_handle = 0;
    GiM_STATUS status = GiM_ERROR;
    UBYTE       file_name[GiM_MAX_FILE_NAME_LENGTH]  = {0};

    GiM_DBG(("deleteResourceFiles :: skin_config = 0x%x", skin_config));

    if((skin_config != NULL) && (skin_config->girgit_platform_info != NULL))
    {
        f_current_platform_index =0;
        f_current_file_index = 0;
        f_current_resolution_index = 0;

        SKINLOADER_getResourceFileToLoad(skin_config,file_name,
            f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].persistedResolutions,
            &f_current_platform_index,&f_current_resolution_index,&f_current_file_index,f_file_path);

        if(file_name[0] != '\0')
        {
            if(GiM_ASYNCHRONOUS != (status =
                     GIM_FILESYSTEM_RemoveFile(file_name,f_pc_handle, PERSISTENCECONTROLLER_CallBackHandler, &file_handle)))
            {
                GiM_DBG(("deleteResourceFiles :: delete failed status %s", GiMLOG_Status(status)));
            }
        }
        else
        {
            /* no files to delete */
            status = GiM_ERROR;
        }
    }

    GiM_DBG(("deleteResourceFiles :: status = %s", GiMLOG_Status(status)));
    return status;
}

/* gets file data from skin cfg if compressed data availabe else from resource pool */
static GiM_STATUS getFileDataToPersist(_in_ SKIN_LOADER* skin_loader,_out_ UBYTE** file_data,_out_ ULONG* file_size){
    
    GiM_STATUS status = GiM_ERROR;

    if(skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].compressed_data != NULL){
        *file_data = skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].compressed_data;
        *file_size = skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].compressed_size;
        status = GiM_OK;        
    }else{
        status = RPAPIGetDataFromResourcePack(skin_loader->resource_pool_handle,
                    skin_loader->skin_config->girgit_platform_info[f_current_platform_index].girgit_file_list_info[f_current_resolution_index].resolution_desc.girgit_file_list[f_current_file_index-1].resource_pack_handle,
                    file_data, file_size);      
    }
    return status;
}
/* create resource files to persist */
static GiM_STATUS persistResourceFiles(void)
{
    ULONG file_handle = 0;
    GiM_STATUS status = GiM_ERROR;
    SKIN_LOADER *skin_loader = NULL;
    UBYTE       file_name[GiM_MAX_FILE_NAME_LENGTH]  = {0};
    UBYTE   *file_data = NULL;
    ULONG   file_size = 0;

    GiM_DBG(("persistResourceFiles :: "));

    if(f_pc_state.current_loader != NULL)
    {
        skin_loader = (SKIN_LOADER*)f_pc_state.current_loader->loader;

        if((skin_loader != NULL) && (skin_loader->skin_config->girgit_platform_info  != NULL))
        {
            f_current_platform_index = 0;
            f_current_file_index = 0;
            f_current_resolution_index = 0;

           SKINLOADER_getResourceFileToLoad(skin_loader->skin_config,file_name,
                f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].persistedResolutions,
                &f_current_platform_index,&f_current_resolution_index,&f_current_file_index,f_file_path);

            if(file_name[0] != '\0')
            {
                status = getFileDataToPersist(skin_loader,&file_data, &file_size);

                if(status == GiM_OK)
                {
                    /* check if the first resource file exists*/
                    status = GIM_FILESYSTEM_OpenFile(file_name, (UBYTE*) "w", file_size, f_pc_handle,PERSISTENCECONTROLLER_CallBackHandler, &file_handle);
                }
                else
                {
                    status = GiM_ERROR;
                }
            }
            else
            {
                status = GiM_ERROR;
            }
        }
        else
        {
            status = GiM_ERROR;
        }
    }

    GiM_DBG(("persistResourceFiles :: status = %s", GiMLOG_Status(status)));
    return status;
}

/* At init or when no space, delete invalid persisted skins */
static GiM_STATUS deleteInvalidSkins(void)
{
    GiM_STATUS  status = GiM_OK;

    GiM_DBG(("deleteInvalidSkins :: "));

    for(;f_pc_state.current_catalog_index < GiM_MAX_SKIN; f_pc_state.current_catalog_index++)
    {
        status = GiM_OK;
        if((INVALID ==  f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_status) ||
           (DELETE_FAILED == f_pc_state.skin_catalog[f_persistence_location].catalog_info[f_pc_state.current_catalog_index].skin_status))
        {
            status = deleteSkin();
        }

        if(status == GiM_ASYNCHRONOUS)
        {
            /* Delete Skin initiated..... wait for delete completion for the current skin*/
            break;
        }
    }

    GiM_DBG(("deleteInvalidSkins :: status = %s", GiMLOG_Status(status)));
    return status;
}

static void invalidateSavedSkinCatalog(SKIN_CATALOG *skin_catalog,E_GiM_SKIN_CATEGORY skin_type)
{
    ULONG   count = 0;

    GiM_DBG(("invalidateSavedSkinCatalog :: "));

    for (count = 0; count < GiM_MAX_SKIN; count++)
    {
        if((skin_catalog->catalog_info[count].skin_status != EMPTY) &&
            ((skin_type == SKIN_MAX_CATEGORIES) || (skin_type == skin_catalog->catalog_info[count].skin_type)))
        {
            skin_catalog->catalog_info[count].skin_status = INVALID;
        }
    }

    /* Update new GID */
    skin_catalog->header.GID_id      = f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_id;
    skin_catalog->header.GID_version = f_pc_state.skin_catalog[DATA_SOURCE_FLASH].header.GID_version;

    GiM_DBG(("invalidateSavedSkinCatalog :: "));
}

static GiM_STATUS readSkinCatalog(UBYTE* file_data, ULONG file_size,SKIN_CATALOG *skin_catalog){

    GiM_STATUS status = GiM_ERROR;
    
    if((file_size > 0) && (NULL != file_data) && (skin_catalog !=NULL)) {
        if (file_size < (sizeof(SKIN_CATALOG_HEADER)))
        {
            GiM_DBG(("readSkinCatalog :: file size is less than header"));
            status = GiM_ERROR;
        }
        else if (GiM_OK != GiM_MemCpy(&skin_catalog->header,
                                      file_data, sizeof(SKIN_CATALOG_HEADER)))
        {
            GiM_DBG(("readSkinCatalog :: GiM_MemCpy failed"));
            status = GiM_ERROR;
        }
        else if ((file_size < (sizeof(SKIN_CATALOG_HEADER) +
                 (sizeof(SKIN_CATALOG_ENTRY) * skin_catalog->header.no_of_entries)) ||
                 (skin_catalog->header.no_of_entries > GiM_MAX_SKIN)))
        {
            GiM_DBG(("readSkinCatalog :: size of file incorrect"));
            status = GiM_ERROR;
        }
        else if (GiM_OK != GiM_MemCpy(skin_catalog->catalog_info,
                           file_data + sizeof(SKIN_CATALOG_HEADER),
                           sizeof(SKIN_CATALOG_ENTRY) * skin_catalog->header.no_of_entries))
        {
            GiM_DBG(("readSkinCatalog :: GiM_MemCpy failed"));
            status = GiM_ERROR;
        }
        else
        {
            GiM_DBG(("readSkinCatalog :: data copied from file to table"));
            status = GiM_OK;
        }
    }
    return status;
}


/* Returns TRUE if:
 *      - File name begins with "/gim_". The "/" indicates that the file is present directly in FFS (/mnt/flash).
 *      - There is no other "/" in the file name (if another / is present it means that the file is present in a sub directory in /mnt/flash). 
 * Examples:
 *      - TRUE:  "/gim_DU_CompletePVR_1456221094_colors_1280x720.bin"
 *      - FALSE: "/subdir/gim_DU_CompletePVR_1456221094_colors_1280x720.bin" (file is present in a subdirectory)
 *      - FALSE: "/xyz_gim_DU_CompletePVR_1456221094_colors_1280x720.bin" (file name does not start with /gim_)
 */
static BOOLEAN isGiMFile(UBYTE *file_name)
{
    BOOLEAN is_gim_file = FALSE;
    UBYTE* temp = NULL;

    /* There should be only one "/" character in the file name and that
     * too it should be the first character.
     */
    if(GiM_StrrChr(file_name,'/',&temp) == GiM_OK)
    {
        if(temp == file_name)
        {   
            /* The file name should start with "/gim_" */
            if(GiM_StrStr(file_name, (UBYTE *)"/gim_", &temp) == GiM_OK)
            {
                if(temp == file_name)
                {
                    is_gim_file = TRUE;
                }
            }
        }
    }
    return is_gim_file;
}
#endif



