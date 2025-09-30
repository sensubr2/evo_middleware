/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     : Cache Manager Interface for MDM
*  File Name            : mdm_tnl_cm_client.c
*  Author               : Pooja S
*  Originated           : 22/01/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for cache manager - for downloading, managing downloads,
*                         storing to storage, updations, deletions of all cache
*                         management - TNL images and data
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */
/* ANSI includes */
#include <string.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "system_common.h"
#include "systemalarm.h"
#include "systemutil_json.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "apiofs.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "dbengine_api.h"
#include "systemtime.h"

/* External includes */
#include "content_util.h"

/* MDM API Includes */
#include "apimdm.h"

/*lint -save -e760 -e309 -e547  -e762*/
#include "deviceman.h"
#include "x37_common.h"
#include "sam.h"
/*lint -restore */

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_storage.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_mda_http.h"
#include "mdm_utils.h"
#include "mdm_tnl_cm_client.h"
#include "mdm_log.h"

static MDM_TNL_CONFIG_PARAMS f_tnl_config_params;

static MDM_TNL_METADATA_STATE f_mdm_tnl_metadata_state;

static MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ* f_mdm_tnl_metadata_req_params;

static MDM_TNL_IMG_DOWNLOADED_DETAILS f_tnl_downloaded_details = {0};

static MDM_TNL_INT_PROGRESS_DETAILS f_tnl_int_progress_details = {0};

extern MDM_DB_HASH_KEY_TYPE f_db_hash_key_type;

/* this will hold all diagnostics information about Thumbnail caching */
/*lint -save -e64 */
static const int8_t *f_diagnostics_info =
"  **************************************************** \n \
 *               THUMBNAIL FEATURE INFO             * \n \
 **************************************************** \n \
 Downloaded status     :%s\n  Total Image count     :%u\n  Dwnld  Image count    :%u\n  Failed Image count    :%u\n \
 Last cached Date      :%u-%u-%u\n  Last cached Time      :%u:%u:%u\n  Caching Start Date      :%u-%u-%u\n \
 Caching Start Time      :%u:%u:%u\n  TOC Version           :%u\n  Region Id             :%s\n \
 Catalogue Id          :%s\n  Bouquet Id            :%s\n  Schema version        :%u\n  HDD State             :%u\n \
 Ethernet  State       :%u\n  Metadata state        :%u\n  Unique Row Id         :%u\n  Spin down status      :%s\n \
 **************************************************** \n";
/*lint -restore */

static uint8_t* f_tnl_image_directory_name  = NULL;

static uint8_t* f_tnl_toc_directory_name    = NULL;

/* storage directory path of Thumbnail Caching */
#define MDM_TNL_IMAGE_DIRECTORY_NAME    (f_tnl_image_directory_name)

#define MDM_TNL_TOC_DIRECTORY_NAME      (f_tnl_toc_directory_name)

/* max record read to get hashkey type */
#define MDM_TNL_MAX_TOC_RECORD_CHECK    5

uint8_t f_hash_string[MDM_TNL_SIZE_OF_HASH + 1] = {0};

MDM_CM_FILE_DETAILS f_tnl_file_details;

static uint8_t* MDM_TNL_GetHashKey(
                        void*               hash_info,
                        MDM_CM_SESSION_TYPE session_type);

static void* MDM_TNL_RetrieveFileAssets(
                                    void*               hash_info,
                                    MDM_CM_SESSION_TYPE session_type);

static MDM_INT_STATUS MDM_TNL_UpdateIndexRecordForImageAttributes(
                            void*                       toc_record_info,
                            uint32_t                    image_size,
                            MDM_IMAGE_DOWNLOAD_STATUS   image_status,
                            MDM_CM_SESSION_TYPE         session_type);

static uint32_t MDM_TNL_GetFileSize(
                        void *toc_record_info,MDM_CM_SESSION_TYPE session_type);

static uint8_t* MDM_TNL_GetUrl(
                void*                   url_hash_key_info,
                MDM_CM_SESSION_TYPE    session_type);

static MDM_INT_STATUS  MDM_TNL_FreeTocRecord(
                            void*                   free_data,
                            MDM_CM_FREE_DATA_TYPE   free_data_type);

static MDM_INT_STATUS MDM_TNL_MarkAllRecordsForDelete(
                                            void*               client_data,
                                            MDM_CM_MARK_RECORD  toc_mark_status);

static MDM_INT_STATUS  MDM_TNL_DeleteNonUpdatableRecord(
                            void*               toc_record_info,
                            uint8_t*            client_data);

static MDM_INT_STATUS  MDM_TNL_AddRecord(
                            void*               toc_record_info,
                            void*               client_data);

static MDM_INT_STATUS MDM_TNL_SetConfigParams(
                                void * event_payload);

static MDM_INT_STATUS  MDM_TNL_ReadConfigDB(
                        MDM_TNL_CFG_SCHEMA* db_schema,
                        uint32_t*           no_of_schemas );

static MDM_INT_STATUS MDM_TNL_InitConfigParamsForTNLAcquisition(
                            uint32_t session_handle);

static MDM_INT_STATUS  MDM_TNL_HandleCachingCompletedNotification(
                                MDM_CM_IMG_DL_COMPLETED* payload);

static MDM_INT_STATUS MDM_TNL_ActionAlarmHandler(
                                    MDM_PL_EV_ALARM *payload);

static MDM_INT_STATUS MDM_TNL_RetrieveRecordStatus(
                        void*                   toc_record_info,
                        MDM_CM_RECORD_STATUS*   record_status,
                        MDM_CM_SESSION_TYPE        session_type);

static MDM_INT_STATUS  MDM_TNL_UpdateRecordInCfgFile(
                                MDM_TNL_CFG_SCHEMA *cfg_schema,
                                uint32_t            no_of_schema,
                                MDM_CM_ACTION_TYPE  update_type);

static MDM_INT_STATUS  MDM_TNL_SetOnDemandInfo(
                            MDM_CM_FG_SESSION_INFO* fg_session);

static MDM_INT_STATUS MDM_TNL_UpdateUserImageRequestInfo(
                                uint32_t                    session_handle,
                                MDM_REQUEST_ASSET_INFO *    req_info,
                                uint8_t *                   data_ptr,
                                uint8_t *                   unaligned_data_ptr,
                                uint32_t                    image_size,
                                uint32_t                    ip_ref_index);

static MDM_INT_STATUS MDM_TNL_GetContentBasedOnType(void ** output_data,
                                                    void * input_data,
                                                    MDM_CM_CONTENT_TYPE req_type,
                                                    uint32_t session_handle);

static MDM_TNL_CONFIG_STATUS MDM_TNL_RetrieveConfigParamStatus(
                                        MDM_INT_REGION_INFO*    region_config_info,
                                        MDM_TNL_CFG_SCHEMA*     cfg_info,
                                        uint32_t                no_of_schemas);

static MDM_INT_STATUS MDM_TNL_IsGivenParamMatched(
                        MDM_CM_FILTER_PARAM*        user_given_param,
                        MDM_TOC_COLLECTION_DATA*    existing_toc_params);

static MDM_INT_STATUS  MDM_TNL_UpdateRecordInIndexFile(
                            void*               toc_record_info,
                            MDM_CM_SESSION_TYPE    session_type);

static MDM_INT_STATUS MDM_TNL_CreateMetadataDataset(
                                    uint32_t                     num_of_items,
                                    API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                    API_MDM_MetadataSet_Handle   *p_metadata_handle);

static MDM_INT_STATUS MDM_TNL_UpdateIndexConfigParams(
                                    MDM_CM_SESSION_HANDLE session_handle,
                                    bool* chunk_acq_complete_status);

static MDM_INT_STATUS MDM_TNL_IsIndexFileVersionChanged(
                                    uint8_t* file_name,
                                    uint8_t* version_changed);

static void* MDM_TNL_GetNextRecord(void);

static MDM_INT_STATUS MDM_TNL_InitiateBGCaching(
                                    bool version_file_acquired,
                                    bool only_create_session);

static MDM_INT_STATUS MDM_TNL_RequestOOBMediaPath(void);

static MDM_INT_STATUS MDM_TNL_RetrieveAssetUrl(uint8_t* url_data);

static MDM_INT_STATUS MDM_TNL_CreateMetadataParamsForCatalogueId(
                                             SYSTEMSTRING_Handle*                    bouquet_id,
                                             SYSTEMSTRING_Handle*                    version,
                                             MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  metadata_asset_info);

static MDM_INT_STATUS MDM_TNL_RequestCatalogeId(void);

static MDM_INT_STATUS MDM_TNL_CreateMetadataParamsForOOBMediaPath(
                                            SYSTEMSTRING_Handle*                    region_id,
                                            MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  metadata_asset_info);

static MDM_INT_STATUS MDM_TNL_RetrieveRowIDFromDB(void);

static void  MDM_TNL_StorageCallbkHandler(
                            MDM_STORAGE_TYPE storage_type,
                            MDM_STORAGE_STATE storage_state,
                            MDM_STORAGE_EVENT storage_event);

static MDM_INT_STATUS MDM_TNL_GetHashKeyType (void);

static MDM_INT_STATUS MDM_TNL_ValidateDBFiles(void *event_payload);

static MDM_INT_STATUS MDM_TNL_DeleteCache(void);

static MDM_INT_STATUS MDM_TNL_BuildCache(void);

static MDM_INT_STATUS MDM_TNL_OpenDBFiles(void);

static MDM_INT_STATUS MDM_TNL_ProcessCatalogueIdAvailabilty(void *event_payload);

static void MDM_TNL_SourceStatusCallback(MDM_CM_INT_STATE status);

static MDM_INT_STATUS MDM_TNL_ProcessCacheConfiguration(void * event_payload);

static MDM_INT_STATUS MDM_TNL_RandomServerRequest(uint8_t *random_time_set);

static MDM_INT_STATUS MDM_TNL_ProcessOOBPathAvailability(void *event_payload);

static MDM_INT_STATUS MDM_TNL_RetryOnDataError(
                                                 uint32_t    event,
                                                 void*       event_payload);

static MDM_INT_STATUS MDM_TNL_HandleCfgFileAvailability(void* event_payload);

static MDM_INT_STATUS MDM_TNL_ReadFile(void);

static MDM_INT_STATUS MDM_TNL_ParseCfgFile(
                                        uint8_t*                    config_buffer,
                                        MDM_TNL_CONFIG_FILE_PARAMS* tnl_config_params);

static MDM_INT_STATUS MDM_TNL_HandleUpdates(void);

static void MDM_TNL_HandleStorageStatusBasedOnMetadataState(void);

static void MDM_TNL_NotificationFromCM(
                            void* data,
                            MDM_CM_NOTIFY_CLIENT_TYPE notify_type);

static MDM_INT_STATUS MDM_TNL_HandleHttpHeaderForTOC(void *data);

static void MDM_TNL_RestartCollection(void);

static MDM_INT_STATUS MDM_TNL_StartImageCollection(void);

static MDM_INT_STATUS MDM_TNL_UpdateDownloadStatus_cbk(
                                            void*                       toc_data,
                                            MDM_IMAGE_DOWNLOAD_STATUS   update_download_status);

static MDM_INT_STATUS MDM_TNL_UpdateRecordStatus(
                                            MDM_IMAGE_DOWNLOAD_STATUS  old_image_dl_status,
                                            MDM_IMAGE_DOWNLOAD_STATUS  new_image_dl_status,
                                            MDM_CM_SESSION_TYPE        session_type);

static void MDM_TNL_IsTocBuildingRequired( bool*    is_toc_required);


/*****************************************************************************
 *  Function Name : MDM_TNL_Init
 *****************************************************************************/
 /*!
 *  \brief          This function is used to register Thumbnail with Sqlite
 *                  the handle returned by Sqlite will be further used to
 *                  create TOC/CFG database files
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_TNL_Init(void)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_Init");
    MDM_LOG_FN_ENTRY();

    if( MDM_INT_STATUS_OK != MDM_DBE_Register(
                                MDM_DBE_CLIENT_TYPE_TNL,
                                &f_tnl_config_params.tnl_dbe_handle))
    {
        status = MDM_INT_STATUS_NOT_OK;
        MDM_LOG_FATAL(("tnl DB registration failed"));
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_RetrieveRowIDFromDB
  *****************************************************************************/
  /*!
  *  \brief          This function will retrieve the row ID stored in the
  *                  Index file after the db files are validated.
  *
  *  \param[in]     None.
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RetrieveRowIDFromDB(void)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    uint32_t                    row_count = 0U;
    DBE_BIND_INFO               bind_info = {0};
    MDM_DBE_BIND                bind_value[1];
    MDM_TNL_TOC_SCHEMA          dbe_toc_data = {0};
    MDM_DBE_RETRIVAL_INFO       retrieve_info = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_RetrieveRowIDFromDB");
    MDM_LOG_FN_ENTRY();

    MDM_DBE_GetRowCountWithoutLock(
                         f_tnl_config_params.tnl_toc_db_handle,
                         &row_count,
                         (uint16_t)MDM_DB_TNL_ROWCNT);
    if(row_count)
    {
        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = row_count - 1;

        bind_info.binds = bind_value;
        bind_info.num_binds = 1;

             /* bind image status flag key */
        mdm_status = MDM_DBE_ExecBind(
                              f_tnl_config_params.tnl_toc_db_handle,
                              &bind_info,
                              (uint16_t)MDM_DB_TNL_GET_DATA_START_INDEX);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
            retrieve_info.output_data   = &dbe_toc_data;

            MDM_DBE_Execute(
                           f_tnl_config_params.tnl_dbe_handle,
                           f_tnl_config_params.tnl_toc_db_handle,
                           (uint16_t)MDM_DB_TNL_GET_DATA_START_INDEX,
                           &retrieve_info);

            MDM_LOG_INFO1(("Last Row ID: %d", dbe_toc_data.unique_row_id));

            f_tnl_config_params.unique_row_id = dbe_toc_data.unique_row_id;

            /* free the memory which is allocated in sql callback*/
            MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
            dbe_toc_data.download_url = NULL;
        }

        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = (uint32_t)MDM_IMAGE_STATUS_DOWNLOADED;

        bind_info.binds = bind_value;
        bind_info.num_binds = 1;

        /* update all downloaded details during box boot up */
        if(MDM_INT_STATUS_OK == MDM_DBE_ExecBind(
                                      f_tnl_config_params.tnl_toc_db_handle,
                                      &bind_info,
                                      (uint16_t)MDM_DB_TNL_ROWCNT_BY_STATUS))
        {
            /* reset all variables value */
            memset(&dbe_toc_data, 0x00, sizeof(MDM_TNL_TOC_SCHEMA));

            retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
            retrieve_info.output_data   = &dbe_toc_data;

            /* execute a query to get a record based on max downloaded time */
            MDM_DBE_Execute(
                           f_tnl_config_params.tnl_dbe_handle,
                           f_tnl_config_params.tnl_toc_db_handle,
                           (uint16_t)MDM_DB_TNL_DATA_BY_MAX_DOWNLOADED_TIME,
                           &retrieve_info);

            /* free the url memory which is allocated in sql callback*/
            MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
            dbe_toc_data.download_url = NULL;

            /* get success row count */
            MDM_DBE_GetRowCountWithoutLock(
                            f_tnl_config_params.tnl_toc_db_handle,
                            &f_tnl_downloaded_details.success_count,
                            (uint16_t)MDM_DB_TNL_ROWCNT_BY_STATUS);

            /* assign all downloaded information in box boot up */
            f_tnl_downloaded_details.total_image_count  = row_count;
            f_tnl_downloaded_details.failure_count      = row_count - f_tnl_downloaded_details.success_count;
            f_tnl_downloaded_details.last_download_time = dbe_toc_data.download_time;

            MDM_LOG_INFO1(("Reboot Total img:%u success count:%u failure:%u download time:%u",
                                        f_tnl_downloaded_details.total_image_count,
                                        f_tnl_downloaded_details.success_count,
                                        f_tnl_downloaded_details.failure_count,
                                        f_tnl_downloaded_details.last_download_time));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_ProcessCacheConfiguration
  *****************************************************************************/
  /*!
  *  \brief          This function will initiate the process of requesting catalogue
  *                  id and OOB media path if there is change in the configuration
  *                  parameters set by Application.
  *                  this function will be called in two instances:
  *                  1. Once application sets the config params with MDM and
  *                     if db file validation is success
  *                  2. Once application sets the config params with MDM and
  *                     if db file validation fails, then after the cache is deleted.
  *
  *  \param[in]     event_payload.- Config params set by application
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ProcessCacheConfiguration(void * event_payload)
{
    MDM_TNL_ASSET_CONFIG_INFO*      config_payload  = NULL;
    MDM_TNL_CFG_SCHEMA              config_schema   = {0};
    MDM_INT_STATUS                  status          = MDM_INT_STATUS_OK;
    MDM_TNL_CONFIG_STATUS           config_status   = MDM_CONFIG_NO_CHANGES;
    uint32_t                        no_of_schemas   = 0U;
    MDM_CLIENT_PENDING_LIST *       pending_list    = NULL;
    bool                            spin_down       = false;
    uint8_t                         random_time_set = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessCacheConfiguration");
    MDM_LOG_FN_ENTRY();

    config_payload  = (MDM_TNL_ASSET_CONFIG_INFO *)event_payload;

    do
    {
        if(NULL == (config_payload = (MDM_TNL_ASSET_CONFIG_INFO *)event_payload))
        {
            MDM_LOG_ERROR(("Received event_payload is NULL"));
            break;
        }
        if( (f_tnl_config_params.random_server_req) &&
          (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime))
        {

            status = MDM_TNL_RandomServerRequest(&random_time_set);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Setting random time for server request failed"));
            }
            else if(random_time_set)
            {
                /* timer has set. so, waiting for timer callback and do work now */
                MDM_LOG_INFO1(("Box boot up timer has set"));
                /* Turning random ser req vaiable false , so that it will set only once on box boot up */
                /* It will be made true only on boot up or when cache wil be deleted*/
                f_tnl_config_params.random_server_req = false;
                break;
            }
        }

        /* check whether TNL collection is going or not. if it not going, then copy the application data
         * and put it into pending list. if it is already TNL collection is going, then existing flow will
         * take care of 
         * Also if deletion of RMD data is in progress, we are making sure that TNL is added to pending list
         * If TNL is not added in pending list, the deletion TNL download will continue and also deletion will
         * go in parallel loop. Hence adding TNL to pending list
         */
        if( (MDM_CLIENT_Common_Get_DeletionInProgressState() &&
            (MDM_CM_GetCurrentClientType( ) == MDM_CM_CLIENT_TYPE_TNL)) ||
            ((MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_TNL) &&
            (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_UNDEF)))
        {
            if(MDM_CLIENT_Common_IsPresentInPendingList(MDM_CM_CLIENT_TYPE_TNL) == false)
            {
                MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CLIENT_PENDING_LIST),
                                    (void**)&pending_list);
                if(NULL != pending_list)
                {
                    pending_list->client_type   = MDM_CM_CLIENT_TYPE_TNL;
                    pending_list->user_tag      = 0U;
                    MDM_CLIENT_Common_AddToPendingList(pending_list);
                }
            }

            MDM_LOG_INFO1(("%u feature is already going on. So TNL kept in pending list", MDM_CM_GetCurrentClientType( )));
            break;
        }

        MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_TNL);

        f_tnl_downloaded_details.download_status = MDM_TNL_DOWNLOAD_STATUS_INPROGRES;
        /* Sometime download time is not getting proper value because by default SYSTEMTIME api is return 1970 . Hence when BG caching
        start, trying to set the cach start time once again*/
        SYSTEMTIME_GetLocalTime(&f_tnl_downloaded_details.download_start_time);

        if(f_tnl_int_progress_details.tnl_is_storage_spinned_down)
        {
            /* request HDD to Spin up to handle the change in configuration parameters */
            MDM_SE_ChangeStorageStatus(spin_down);

            f_tnl_int_progress_details.tnl_is_storage_spinned_down = false;
        }

        if (MDM_STORAGE_STATE_ON != f_tnl_config_params.storage_state)
        {
            f_mdm_tnl_metadata_state = MDM_TNL_AWAITING_STORAGE_TO_BE_ON_FOR_CACHING;
            break;
        }

        /* read all cfg rows for comparision. By comparing existing cfg only
        * we will come to know  the application given region id
        * is new/changed/existing */
        status = MDM_TNL_ReadConfigDB(&config_schema, &no_of_schemas);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Reading Config DB failed"));
            break;
        }

        /* get the given region id status like new/existing/changed */
        config_status  = MDM_TNL_RetrieveConfigParamStatus(
                                                         config_payload->region_config_info,
                                                         &config_schema,
                                                         no_of_schemas);

        if (MDM_CONFIG_INVALID == config_status)
        {
            MDM_LOG_INFO1(("Invalid Region ID or Catalogue ID or Bouquet Id set"));

            spin_down = true;

            /* request HDD to Spin down */
            MDM_SE_ChangeStorageStatus(spin_down);

            f_tnl_int_progress_details.tnl_is_storage_spinned_down = true;
        }
        else if(MDM_CONFIG_CHANGED_FOR_CATALOGUE_ID == config_status)
        {
            MDM_LOG_INFO1(("delete the cache when there is a change in catalogue id"));
            MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
            MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);

            f_tnl_config_params.tnl_toc_db_handle = NULL;
            f_tnl_config_params.tnl_cfg_db_handle = NULL;

            MDM_TNL_DeleteCache();
            break;
        }
        else if(MDM_CONFIG_CHANGED_FOR_BOUQUET_ID == config_status)
        {
            if(MDM_CM_INVALID_SESSION_HANDLE == f_tnl_config_params.metadata_session_handle)
            {
                status = MDM_CM_CreateSession(
                                         MDM_CM_CLIENT_TYPE_TNL,
                                         MDM_CM_SESSION_TYPE_METADATA,
                                         &f_tnl_config_params.metadata_session_handle);
                if(MDM_INT_STATUS_OK != status)
                {
                    MDM_LOG_FATAL(("Cannot create Metadata session handle"));
                    break;
                }
            }
            strncpy((char*) f_tnl_config_params.tnl_cg_schema.region_id,
                    (char*)config_payload->region_config_info->region_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);

            strncpy((char*) f_tnl_config_params.tnl_cg_schema.bouquet_id,
                    (char*)config_payload->region_config_info->bouquet_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);
            strncpy(
                    (char*)f_tnl_config_params.tnl_cg_schema.version,
                    (char*)config_payload->region_config_info->version,
                    MDM_INT_MAX_LOCALIZATION_LEN);

            status = MDM_TNL_RequestCatalogeId();
        }
        else if(MDM_CONFIG_ADDED == config_status || MDM_CONFIG_NO_CHANGES == config_status)
        {
            if(MDM_CM_INVALID_SESSION_HANDLE == f_tnl_config_params.metadata_session_handle)
            {
                status = MDM_CM_CreateSession(
                                                 MDM_CM_CLIENT_TYPE_TNL,
                                                 MDM_CM_SESSION_TYPE_METADATA,
                                                 &f_tnl_config_params.metadata_session_handle);
            }
            if(MDM_INT_STATUS_OK == status)
            {
                if(MDM_CONFIG_ADDED == config_status)
                {
                    f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
                }

                strncpy((char*) f_tnl_config_params.tnl_cg_schema.region_id,
                        (char*)config_payload->region_config_info->region_id,
                        MDM_INT_MAX_LOCALIZATION_LEN);

                strncpy((char*) f_tnl_config_params.tnl_cg_schema.bouquet_id,
                        (char*)config_payload->region_config_info->bouquet_id,
                        MDM_INT_MAX_LOCALIZATION_LEN);
                strncpy(
                        (char*)f_tnl_config_params.tnl_cg_schema.version,
                        (char*)config_payload->region_config_info->version,
                        MDM_INT_MAX_LOCALIZATION_LEN);

                /* Request for catalogue Id */
                if(MDM_INVALID_CATALOGUE_ID == f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id[0])
                {
                    MDM_LOG_INFO1(("Request for catalogue id"));
                    status = MDM_TNL_RequestCatalogeId();
                }
                else
                {
                    strncpy(
                        (char*)f_tnl_config_params.tnl_cg_schema.catalogue_id,
                        (char*)f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id,
                        MDM_INT_MAX_LOCALIZATION_LEN);
                    MDM_LOG_INFO1(("Request for OOB media path"));
                    status = MDM_TNL_RequestOOBMediaPath();
                }
            }
            else
            {
                MDM_LOG_ERROR(("Creating CM session failed"));
            }
        }
    }while(false);

     MDM_LOG_FN_EXIT(status);
     return(status);
 }

/*****************************************************************************
 *  Function Name : MDM_TNL_GetHashKeyType
 *****************************************************************************/
 /*!
 *  \brief          read first 5 records from TOC and identifies Hash key generator technique
 *                  Added for backward compatibility, from 16 bit to 32 bit hashkey generator
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request successful i.e Valid  DB
 *                  MDM_INT_STATUS_NOT_OK - Unknown error i.e. invalid DB
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_GetHashKeyType (void)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    uint32_t                hash_key = 0;
    uint32_t                loop_index = 0;
    uint32_t                count_hashkey_16 = 0;
    uint32_t                count_hashkey_32 = 0;
    DBE_BIND_INFO           bind_info = {0};
    MDM_DBE_BIND            bind_value[1];
    MDM_TNL_TOC_SCHEMA      dbe_toc_data = {0};
    MDM_DBE_RETRIVAL_INFO   retrieve_info = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_GetHashKeyType");
    MDM_LOG_FN_ENTRY();

    /* loop 5 times to get the hash key generator type. 5 is just a blind value taken */
    for (loop_index = 0; loop_index < MDM_TNL_MAX_TOC_RECORD_CHECK; loop_index++)
    {
        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = loop_index;

        bind_info.binds = bind_value;
        bind_info.num_binds = 1;

        /* bind image status flag key */
        mdm_status = MDM_DBE_ExecBind(
                                f_tnl_config_params.tnl_toc_db_handle,
                                &bind_info,
                                (uint16_t)MDM_DB_TNL_GET_DATA_START_INDEX);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
            retrieve_info.output_data   = &dbe_toc_data;

            mdm_status = MDM_DBE_Execute(
                        f_tnl_config_params.tnl_dbe_handle,
                        f_tnl_config_params.tnl_toc_db_handle,
                        (uint16_t)MDM_DB_TNL_GET_DATA_START_INDEX,
                        &retrieve_info);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
            MDM_LOG_INFO1(("URL : %s", dbe_toc_data.download_url));

            /* get hash key from 16bit generator & compare */
            f_db_hash_key_type = MDM_DB_HASH_KEY_16;

            hash_key = MDM_UtilsGetHash(dbe_toc_data.download_url);

            (dbe_toc_data.hash_key == hash_key) ? count_hashkey_16++ :
                                                (f_db_hash_key_type = MDM_DB_HASH_KEY_32);

            MDM_LOG_INFO1(("16 Bit Hash: Unsigned:%u   Signed:%d\n", hash_key,hash_key));

            /* on error, get hash key from 32 bit generator & compare */
            if (f_db_hash_key_type == MDM_DB_HASH_KEY_32)
            {
                hash_key = MDM_UtilsGetHash(dbe_toc_data.download_url);

                (dbe_toc_data.hash_key == hash_key) ? count_hashkey_32++ :
                                                    (mdm_status=MDM_INT_STATUS_NOT_OK);
                MDM_LOG_INFO1(("32 Bit Hash: Unsigned:%u   Signed:%d\n", hash_key,hash_key));
            }
            /* free the memory which is allocated in sql callback*/
            MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
            dbe_toc_data.download_url = NULL;
            }

            if (mdm_status == MDM_INT_STATUS_NOT_OK)
            {
                /* break in case of MDM error and delete cache data */
                MDM_LOG_INFO1(("Status not OK. Break and return "));
                break;
            }
        }
    } /* end for loop */

    if (loop_index < MDM_TNL_MAX_TOC_RECORD_CHECK)
    {
        /* if TNL are less, better to have clean DB */
        mdm_status = MDM_INT_STATUS_NOT_OK;
        MDM_LOG_INFO1(("Less than 5 records.. Reset DB "));
    }
    else if (mdm_status == MDM_INT_STATUS_OK)
    {
        (count_hashkey_16 > count_hashkey_32) ? (f_db_hash_key_type = MDM_DB_HASH_KEY_16) :
                                                (f_db_hash_key_type = MDM_DB_HASH_KEY_32);
        MDM_LOG_INFO1(("Hash Key Generator: %d", f_db_hash_key_type));
    }
    MDM_LOG_INFO1(("HashKey Format: %d, 16Bit Count:%d, 32Bit Count:%d",
                    f_db_hash_key_type, count_hashkey_16, count_hashkey_32));
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_ValidateDBFiles
  *****************************************************************************/
  /*!
  *  \brief          Validate Index File.It will check, whether all files are
  *                  valid or corrupted.
  *
  *  \param[in]      event_payload -> Config params set by application
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ValidateDBFiles(void *event_payload)
{
    MDM_INT_STATUS          status          = MDM_INT_STATUS_NOT_OK;
    MDM_TNL_CFG_SCHEMA      config_schema   = {0};
    uint32_t                no_of_schemas   = 0U;
    uint32_t                config_schema_version = 0U;
    uint32_t                cfg_file_row_count   = 0U,
                            index_file_row_count = 0U;
    uint32_t                quota_available_size = 0U;
    uint8_t                 storage_file_name[MDM_TNL_MAX_TOC_FILE_NAME_LENGTH] = {0};
    uint32_t                num_of_schemas  = 0;
    uint8_t                 db_not_valid    = true;
    uint8_t                 bopen_file      = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_ValidateDBFiles");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* like hdd://MDMTNL\\filename */
        sprintf(
            (char *)storage_file_name,
            "%s://%s%s%s",
            f_tnl_config_params.thumbnail_config.common.toc_storage_type,
            MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
            MDM_TNL_CFG_DB_FILE_NAME);

        /* open the storage cfg file */
        if(MDM_INT_STATUS_OK != (status = MDM_DBE_IsFilePresent(storage_file_name)))
        {
            MDM_LOG_WARN(("cfg file not present storage"));
            break;
        }

        sprintf(
            (char *)storage_file_name,
            "%s://%s%s%s",
            f_tnl_config_params.thumbnail_config.common.toc_storage_type,
            MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
            MDM_TNL_TOC_DB_FILE_NAME);

        /* open the storage toc file */
        if(MDM_INT_STATUS_OK != (status = MDM_DBE_IsFilePresent(storage_file_name)))
        {
            MDM_LOG_WARN(("toc file not present storage"));
            break;
        }

        /* close all db file before open. assume the below use case,
         * we opend db file and db file validation is success and mdm is busy
         * with collecting toc and images. in this case, if we remove the storage(hdd)
         * and insert again, then the same api will be called for verification. that time,
         * open db will be failed and it will remove all images and toc information.
         * if any valid index there, then close db will close. Otherwise it wont go for close
         * if it has invalid file index. This can happen in DVRLite
         */

        MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
        MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);

        f_tnl_config_params.tnl_toc_db_handle = NULL;
        f_tnl_config_params.tnl_cfg_db_handle = NULL;

        if(MDM_INT_STATUS_OK != (status = MDM_TNL_OpenDBFiles()))
        {
            MDM_LOG_FATAL(("MDM opendb files failed return status %d", status));
            break;
        }

        /* mark file open status as true. because if any change we go for directory
         * deletion, that time we should close all the file before goes to deletion
         */
        bopen_file = true;

        /*Index File validation*/
        status = MDM_DBE_GetRowCountWithoutLock(
                             f_tnl_config_params.tnl_toc_db_handle,
                             &index_file_row_count,
                             (uint16_t)MDM_DB_TNL_ROWCNT);
        if((MDM_INT_STATUS_OK == status ) && (index_file_row_count))
        {
            /*Config File validation*/
            status = MDM_DBE_GetRowCount(
                                 f_tnl_config_params.tnl_cfg_db_handle,
                                 &cfg_file_row_count,
                                 (uint16_t)MDM_DB_TNL_CFG_ROWCNT);
            if((MDM_INT_STATUS_OK == status ) && (cfg_file_row_count))
            {
                /* Config file data validation*/
                status = MDM_TNL_ReadConfigDB(&config_schema, &no_of_schemas);
                if(MDM_INT_STATUS_OK == status)
                {
                    config_schema_version = config_schema.schema_version;

                    /* check schema version */
                    if(f_tnl_config_params.thumbnail_config.common.schema_version !=
                                    config_schema_version)
                    {
                        MDM_LOG_INFO1(("Version changed [mdm.cfg]:%u [db file]:%u",
                                                            f_tnl_config_params.thumbnail_config.common.schema_version,
                                                            config_schema_version));
                    }
                    else
                    {
                        /* 1. no corruption in db
                         * 2. no changes in schema version
                         */
                        db_not_valid = false;
                        MDM_LOG_INFO1(("no corruption in db"));
                    }
                }
            }
        }
    }while(false);

    if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.tnl_bg_session)
    {
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
    }

    if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.metadata_session_handle)
    {
        MDM_CM_DestroySession(f_tnl_config_params.metadata_session_handle);
        f_tnl_config_params.metadata_session_handle = MDM_CM_INVALID_SESSION_HANDLE;
    }

    /* this is to identify 16bit or 32 bit hashing mechanish. Code added to fix box sluggish issue on roll forward from PDL3-REPG
    i.e from 16bit hash key generator to 32-bit hash key */
    if(!db_not_valid)
    {
        if(index_file_row_count >= MDM_TNL_MAX_TOC_RECORD_CHECK)
        {
          if (MDM_INT_STATUS_OK != MDM_TNL_GetHashKeyType())
          {
            /* if MDM_TNL_GetHashKeyType() returns error, mark db as corrupted */
            db_not_valid = true;
          }
        }
        else
        {
            /* if MDM_TNL_GetHashKeyType() returns error, mark db as corrupted */
            db_not_valid = true;
        }
        MDM_LOG_INFO1(("DB validity: %d",db_not_valid));
    }

    if(db_not_valid)
    {
         if(bopen_file)
         {
             MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
             MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);

             f_tnl_config_params.tnl_toc_db_handle = NULL;
             f_tnl_config_params.tnl_cfg_db_handle = NULL;
         }
         MDM_LOG_INFO1(("db validation failed, hence delete"));

         status = MDM_TNL_DeleteCache();
    }
    else
    {
        MDM_LOG_INFO1(("db validation success"));

        MDM_TNL_RetrieveRowIDFromDB();

        MDM_LOG_FATAL(("calling storage_dir get size"));


        status = MDM_SE_GetQuotaAvailable(&quota_available_size, MDM_TNL_SAM_CLIENT_ID);

        if (MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("MDM quota failed return status %d", status));

        }
        else
        {
            MDM_LOG_INFO1((" toc_param_data.quota_size :%u %u  %u Reserved Suze:%u",\
                                f_tnl_config_params.quota_available_size,
                                quota_available_size,
                                xuint64_t_low(&f_tnl_config_params.thumbnail_config.common.config_quota),
                                (MDM_DB_TOC_FILE_SIZE + MDM_DB_CFG_FILE_SIZE + MDM_RESERVED_QUOTA_BUFFER)));

            if(0 < (quota_available_size -(MDM_DB_TOC_FILE_SIZE + MDM_DB_CFG_FILE_SIZE + MDM_RESERVED_QUOTA_BUFFER)))
            {
                f_tnl_config_params.quota_available_size = quota_available_size -
                                                                (MDM_DB_TOC_FILE_SIZE + MDM_DB_CFG_FILE_SIZE + MDM_RESERVED_QUOTA_BUFFER);

                MDM_LOG_INFO1((" toc_param_data.quota_available_size :%d",  f_tnl_config_params.quota_available_size));

                if(status == MDM_INT_STATUS_OK)
                {
                   /* retrieve the data from cfg db and update in to cache */
                   MDM_TNL_ReadConfigDB(&f_tnl_config_params.tnl_cg_schema, &num_of_schemas);

                   if(MDM_INT_STATUS_OK != (status = MDM_TNL_ProcessCacheConfiguration(event_payload)))
                   {
                      MDM_LOG_FATAL(("Failed process configuration"));
                   }
                }
            }
            else
            {
                MDM_LOG_FATAL(("Failed quota configuration %u",(quota_available_size -(MDM_DB_TOC_FILE_SIZE + MDM_DB_CFG_FILE_SIZE +MDM_RESERVED_QUOTA_BUFFER))));

            }

        }
    }
    MDM_LOG_FN_EXIT(status);
    return (status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_DeleteCache
  *****************************************************************************/
  /*!
  *  \brief          This function delete all thumbnail information like Directory,
  *                  Index file & Config and proceed with configuration set
  *                  bt Application and initiate the Caching process
  *
  *  \param[in]       none
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_DeleteCache(void)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_NOT_OK;
    uint8_t         localarray[MDM_TNL_MAX_DIRECTORY_PATH_LENGTH + 10] = {0};
    uint8_t         db_file_name[MDM_TNL_MAX_TOC_FILE_NAME_LENGTH] = {0};

     MDM_DECLARE_FUNCTION("MDM_TNL_DeleteCache");
     MDM_LOG_FN_ENTRY();

    if (!f_tnl_int_progress_details.is_dir_del_in_progress )
    {
        f_tnl_int_progress_details.is_dir_del_in_progress = true;
        /* clear the data content */
        f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete = 0;
        f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc = 0;
        f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead = 0;
        f_tnl_config_params.unique_row_id = 0;

        /* Delete TNL Cfg file */
        sprintf(
                 (char *)db_file_name,
                 "%s://%s%s%s",
                 f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                 MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                 MDM_TNL_CFG_DB_FILE_NAME);

        mdm_status = MDM_SE_DeleteData(db_file_name);
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_INFO1(("Deleting cfg db %s failed",db_file_name));
        }

        /* Delete TNL Index file */
        sprintf(
                 (char *)db_file_name,
                 "%s://%s%s%s",
                 f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                 MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                 MDM_TNL_TOC_DB_FILE_NAME);

        mdm_status = MDM_SE_DeleteData(db_file_name);
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_INFO1(("Deleting toc db %s failed",db_file_name));
        }

        /* Delete MDMTNL Directory */
        sprintf(
             (char *)localarray,
             "%s://%s",
             f_tnl_config_params.thumbnail_config.common.image_storage_type,
             MDM_TNL_TOC_DIRECTORY_NAME);

        mdm_status = MDM_SE_DeleteDirectoryAsync(localarray,MDM_TNL_StorageCallbkHandler);
        if (MDM_INT_STATUS_OK != mdm_status) /* If directory not present also, XTV returns OK */
        {
            MDM_LOG_FATAL(("delete MDMCL directory status:0x%x",mdm_status));
        }
        else
        {
            /* if alaram has registerd, then cancel that as well */
            if(f_tnl_config_params.alarm_handle)
            {
                SYSTEMALARM_Cancel(f_tnl_config_params.alarm_handle);

                /* if memory has given for alaram, then free those memory*/
                if(f_tnl_config_params.alarm_payload.client_user_tag)
                {
                    MDM_CTRL_FreeMemory((void*)f_tnl_config_params.alarm_payload.client_user_tag);
                    f_tnl_config_params.alarm_payload.client_user_tag = 0U;
                }
                /* reset the alaram handle to avaoid further handling */
                f_tnl_config_params.alarm_handle = 0U;
            }

            if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.tnl_bg_session)
            {
                MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
                f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
            }
        }

        f_tnl_int_progress_details.is_caching_inprogress = false;
        f_tnl_config_params.tnl_cg_schema.download_status = false;
        /* After deleting cache need to start the Random Alarm once again*/
        f_tnl_config_params.random_server_req = true;

        /* reset all tnl downloaded information */
        memset(&f_tnl_downloaded_details, 0x00, sizeof(MDM_TNL_IMG_DOWNLOADED_DETAILS));
    }
    else
    {
        MDM_LOG_ERROR(("Directory deletion in progress"));
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_BuildCache
  *****************************************************************************/
  /*!
  *  \brief           This function creates the root tnl directory,sub directories,
  *                   the config and index file and initiate the Caching process
  *
  *  \param[in]         None
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_BuildCache(void)
{
    MDM_INT_STATUS            status = MDM_INT_STATUS_OK;
    uint8_t                   localarray[MDM_TNL_MAX_DIRECTORY_PATH_LENGTH] = {0};
    uint8_t*                  storage_type = NULL;
    uint16_t                  loop;
    uint32_t                  quota_available_size = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_BuildCache");
    MDM_LOG_FN_ENTRY();

    do
    {
         storage_type = f_tnl_config_params.thumbnail_config.common.image_storage_type;
         sprintf((char *)localarray,"%s://%s", storage_type, MDM_TNL_TOC_DIRECTORY_NAME);

         status = MDM_SE_CreateDirectory(localarray);
         if(MDM_INT_STATUS_OK != status)
         {
             MDM_LOG_FATAL(("Failed to create MDMTN directory, status 0x%X", status));
             break;
         }

        /* To support creating of sub directories to reduce the num of files in a single folder such
         *  that the retrieval of a file inside a dir is suppose to be faster compared to huge number of files
         * in a single dir.
         */
         for(loop = 0; loop <f_tnl_config_params.thumbnail_config.common.max_no_of_directories; ++loop)
         {
            sprintf((char *)localarray,"%s://%s%s%d", storage_type, MDM_TNL_IMAGE_DIRECTORY_NAME,URL_SLASH_CHAR, loop);

            status = MDM_SE_CreateDirectory(localarray);
            if(MDM_INT_STATUS_OK != status)
             {
                MDM_LOG_FATAL(("Failed to create MDMTN directory, loop %d, status 0x%X", loop, status));
                 status = MDM_INT_STATUS_NOT_OK;
                 break;
             }
         }

         if(MDM_INT_STATUS_OK != (status = MDM_TNL_OpenDBFiles()))
         {
             MDM_LOG_FATAL(("MDM opendb files failed return status %d", status));
             break;
         }

        status = MDM_SE_GetQuotaAvailable(&quota_available_size, MDM_TNL_SAM_CLIENT_ID);

        if (MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("MDM get quota files failed return status %d", status));
            break;
        }

        MDM_LOG_INFO1((" toc_param_data.quota_size :%x", f_tnl_config_params.quota_available_size,f_tnl_config_params.thumbnail_config.common.config_quota ));


        if (quota_available_size > xuint64_t_low(&f_tnl_config_params.thumbnail_config.common.config_quota))
        {
            f_tnl_config_params.quota_available_size = xuint64_t_low(&f_tnl_config_params.thumbnail_config.common.config_quota) -
                                                             (MDM_DB_TOC_FILE_SIZE + MDM_DB_CFG_FILE_SIZE + MDM_RESERVED_QUOTA_BUFFER);
        }
        else
        {
            f_tnl_config_params.quota_available_size = quota_available_size -(MDM_DB_TOC_FILE_SIZE + MDM_DB_CFG_FILE_SIZE + MDM_RESERVED_QUOTA_BUFFER);
        }

         MDM_LOG_INFO1((" toc_param_data.quota_size :%d %d",  f_tnl_config_params.quota_available_size,quota_available_size  ));

         /* reset the values to zero, build new cfg db file */
         memset(&f_tnl_config_params.tnl_cg_schema, 0, sizeof(MDM_TNL_CFG_SCHEMA));

         if(MDM_INT_STATUS_OK != (status = MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.tnl_cg_schema, 1, MDM_CM_ACTION_TYPE_ADD)))
         {
             MDM_LOG_FATAL(("Failed to insert data into cfg db"));
             break;
         }

         if(MDM_INT_STATUS_OK != (status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config)))
         {
             MDM_LOG_FATAL(("Failed process configuration"));
             break;
         }

         f_tnl_int_progress_details.tnl_num_url_retrieval_value = f_tnl_config_params.thumbnail_config.common.max_toc_req_cnt;

    }while(false);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

 /*****************************************************************************
  *  Function Name : MDM_MDXCIM_OpenDBFiles
  *****************************************************************************/
  /*!
  *  \brief         Opening the cfg and index file in HDD
  *
  *  \param[in]     None
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_OpenDBFiles(void)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_NOT_OK;
    uint8_t         storage_file_name[MDM_TNL_MAX_TOC_FILE_NAME_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_OpenDBFiles");
    MDM_LOG_FN_ENTRY();

    do
    {
         if(f_tnl_config_params.tnl_toc_db_handle)
         {
            MDM_LOG_ERROR(("DB files are already opened"));
            break;
         }

         sprintf(
             (char *)storage_file_name,
             "ofs://%s://%s%s%s",
             f_tnl_config_params.thumbnail_config.common.toc_storage_type,
             MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
             MDM_TNL_TOC_DB_FILE_NAME);

         if( MDM_INT_STATUS_OK != MDM_DBE_OpenDB(
                                             f_tnl_config_params.tnl_dbe_handle,
                                             (uint8_t*)storage_file_name,
                                             MDM_DBE_FILE_TYPE_TOC,
                                             &f_tnl_config_params.tnl_toc_db_handle))
         {
             MDM_LOG_FATAL(("toc DB open failed dbe_hndl:%u f_name:%s db_hndl:%x",
                                                     f_tnl_config_params.tnl_dbe_handle,
                                                     storage_file_name,
                                                     f_tnl_config_params.tnl_toc_db_handle));
             break;
         }

        memset(storage_file_name, 0x00, MDM_TNL_MAX_TOC_FILE_NAME_LENGTH);

         sprintf(
             (char *)storage_file_name,
             "ofs://%s://%s%s%s",
             f_tnl_config_params.thumbnail_config.common.toc_storage_type,
             MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
             MDM_TNL_CFG_DB_FILE_NAME);

         if( MDM_INT_STATUS_OK != MDM_DBE_OpenDB(
                                             f_tnl_config_params.tnl_dbe_handle,
                                             (uint8_t*)storage_file_name,
                                             MDM_DBE_FILE_TYPE_CFG,
                                             &f_tnl_config_params.tnl_cfg_db_handle))
         {
             MDM_LOG_FATAL(("CFG DB open failed dbe_hndl:%u f_name:%s db_hndl:%x",
                                                         f_tnl_config_params.tnl_dbe_handle,
                                                         storage_file_name,
                                                         f_tnl_config_params.tnl_cfg_db_handle));
             break;
         }
         status = MDM_INT_STATUS_OK;
    }while(false);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_CreateMetadataDataset
  *****************************************************************************/
  /*!
  *  \brief          Creates metadata set based on the properties for the catalogue
  *                    Id and the OOB media path request
  *
  *  \param[in]        num_of_items       -  Number Of Items in the Metadata List
  *  \param[in]        p_metadata_list    -  List Of Defined Properties
  *  \param[out]      p_metadata_handle  - Metadatahandle to the set created
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_CreateMetadataDataset(
                                     uint32_t                     num_of_items,
                                     API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                     API_MDM_MetadataSet_Handle   *p_metadata_handle)
{
    MDM_INT_STATUS                 mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t                       metadata_index = 0,
                                   property_index = 0,
                                   arr_index = 0,
                                   temp_metadata_index = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateDatasetHandle");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Allocate a Memory for New MetaData Info Structure
         * The memory will be freed as and when the response for the metadata property is received
                */
        mdm_status = MDM_CTRL_AllocateMemory(
                                             sizeof(MDM_CLIENT_METADATA_SET_INFO),
                                             (void **) &f_tnl_config_params.mdm_metadata_set_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Allocate memory for metadata_set_info"));
            break;
        }

        /* Memset the Structure */
        memset(f_tnl_config_params.mdm_metadata_set_info, 0, sizeof(MDM_CLIENT_METADATA_SET_INFO));

        f_tnl_config_params.mdm_metadata_set_info->num_of_metadata_properties = num_of_items;
        f_tnl_config_params.mdm_metadata_set_info->next                       = NULL;
        f_tnl_config_params.mdm_metadata_set_info->metadata_handle[0]         = API_MDM_INVALID_HANDLE;

        MDM_LOG_INFO1((" num of metatada items :%d",num_of_items));

        /* Store metadata properties */
        for(metadata_index = 0; metadata_index < num_of_items; metadata_index++)
        {
            property_index = arr_index = 0U;

            /* Check for MetaData Index */
            if(p_metadata_list[metadata_index] < (API_MDM_METADATA_PROPERTIES)1000) /* MDM_MRDVR_OFFSET*/
            {
                arr_index = (uint32_t)((int32_t)(p_metadata_list[metadata_index])/MDM_BITS_IN_UINT);
                property_index = (uint32_t)((int32_t)(p_metadata_list[metadata_index])%MDM_BITS_IN_UINT);

                f_tnl_config_params.mdm_metadata_set_info->metadata_property_list[arr_index] |= 1 << property_index;
                MDM_LOG_INFO1((" metadata prop :%d arr_index:%d",f_tnl_config_params.mdm_metadata_set_info->metadata_property_list[arr_index],arr_index));
            }
            else
            {
                temp_metadata_index = (uint32_t)((int32_t)p_metadata_list[metadata_index] -
                                     (int32_t)1000); /* MDM_MRDVR_OFFSET*/

                arr_index = (uint32_t)((int32_t)(temp_metadata_index)/MDM_BITS_IN_UINT);
                property_index = (uint32_t)((int32_t)(temp_metadata_index)%MDM_BITS_IN_UINT);

                f_tnl_config_params.mdm_metadata_set_info->metadata_property_list[arr_index + 2] |=
                                 1 << property_index; /* MDM_MRDVR_ARRAY_INDEX_OFFSET*/
                MDM_LOG_INFO1((" metadata prop :%d arr_index:%d",f_tnl_config_params.mdm_metadata_set_info->metadata_property_list[arr_index + 2],arr_index));
            }
        }

        /*lint -save -e545 */
        *p_metadata_handle =
             (API_MDM_MetadataSet_Handle)&f_tnl_config_params.mdm_metadata_set_info->metadata_handle;

        MDM_LOG_INFO1((" metatada handle :0x%X",*p_metadata_handle));
    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_CreateMetadataParamsForCatalogueId
  *****************************************************************************/
 /*!
  * \brief           Function used to form config and filter params for requesting
  *                  Catalogue id
  *
  *  \param[in]      bouquet_id           -  Bouquet id
  *  \param[in]      version              -  version
  *  \param[out]     metadata_asset_info  - metadata structure which will be set
  *                         with the appropriate config and filter params
  *
  * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
  *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_CreateMetadataParamsForCatalogueId(
                                             SYSTEMSTRING_Handle*                    bouquet_id,
                                             SYSTEMSTRING_Handle*                    version,
                                             MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  metadata_asset_info)
{
    MDM_INT_STATUS                          status = MDM_INT_STATUS_OK;
    API_MDM_METADATA_PROPERTIES             metadata_list;
    API_MDM_MetadataSet_Handle              metadata_handle = API_MDM_INVALID_HANDLE;

    MDM_DECLARE_FUNCTION("MDM_TNL_CreateMetadataParamsForCatalogueId");
    MDM_LOG_FN_ENTRY();

    metadata_asset_info->asset_info_request_type =
                                        MDM_MDA_REQUEST_TYPE_METADATA_INFO;

    metadata_asset_info->info.metadata_info->metadata_req_type =
                                 MDM_CMDC_METADATA_REQUEST_TYPE_CATALOGUE_ID_FOR_TNL;

    metadata_list = API_MDM_METADATA_CATALOGUE_ID;

    status = MDM_TNL_CreateMetadataDataset(
                                             1,
                                             &metadata_list,
                                             &metadata_handle);
    if(MDM_INT_STATUS_OK == status)
    {

        metadata_asset_info->info.metadata_info->metadata_set_info = f_tnl_config_params.mdm_metadata_set_info;

        metadata_asset_info->info.metadata_info->p_config_params.config_type = API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.metadata_handle = metadata_handle;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.retrieval_source = API_MDM_RETRIEVAL_SOURCE_CMDC;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.retrieval_type = API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.p_dataset_id = NULL;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.user_tag = 0;

        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].filter_type = API_MDM_FILTER_TYPE_REGION_ID;
        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].config_info.num_of_values = 1;
        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].config_info.type = API_MDM_SET_TYPE_SET;
        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].config_info.p_config_value= (void *)bouquet_id;

        /* There are instances where Application sets only Region Id as filter param */
        if(SYSTEMSTRING_NULL_HANDLE != *version)
        {
            metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[1].filter_type = API_MDM_FILTER_TYPE_VERSION;
            metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[1].config_info.num_of_values = 1;
            metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[1].config_info.type = API_MDM_SET_TYPE_SET;
            metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[1].config_info.p_config_value = (void *)version;
            metadata_asset_info->info.metadata_info->p_filter_sort_params.num_filters = 2;
        }
        else
        {
            metadata_asset_info->info.metadata_info->p_filter_sort_params.num_filters = 1;
        }

        /*
         * Set the config_flag with CHANGE_CONFIG_PARAM & CHANGE_FILTER_PARAM to
         *  config & set the Filter param
         */
        MDM_SET_FLAG(metadata_asset_info->info.metadata_info->config_flag, MDM_MDA_FLAG_CHANGE_CONFIG_PARAM);
        MDM_SET_FLAG(metadata_asset_info->info.metadata_info->config_flag, MDM_MDA_FLAG_CHANGE_FILTER_PARAM);
     }
     else
     {
         MDM_LOG_FATAL(("Failed to create metadata set for config and filter params"));
     }

     MDM_LOG_FN_EXIT(status);
     return(status);
 }

 /*****************************************************************************
  *  Function Name : MDM_TNL_RequestCatalogeId
  *****************************************************************************/
 /*!
  * \brief           Requesting catalogue Id to CMDC server
  *
  *  \param[in]      None
  *
  * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
  *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RequestCatalogeId(void)
{
    MDM_INT_STATUS                          status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Handle                     sysstr_region_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle                     sysstr_version_handle = SYSTEMSTRING_NULL_HANDLE;
    MDM_METADATA_INFO                       metadata_params;
    uint16_t                                num_of_filter_params = 0;
    bool                                    storage_to_be_spinned_down = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_RequestCatalogeId");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Request for catalogue Id */
        if(f_tnl_int_progress_details.tnl_source_status != MDM_TNL_INT_STATE_SUSPEND)
        {
            /* just create only session handle */
            MDM_TNL_InitiateBGCaching(false, true);

            f_mdm_tnl_metadata_state = MDM_TNL_REQ_FOR_CATALOGUE_ID_IN_PROGRESS;
            status  = MDM_Utils_CreateString(
                                        (uint8_t *)"eng",
                                        f_tnl_config_params.tnl_cg_schema.bouquet_id,
                                        &sysstr_region_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create region id system string"));
                break;
            }
            num_of_filter_params++;

            if (MDM_INVALID_VERSION != f_tnl_config_params.tnl_cg_schema.version[0])
            {
                status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)f_tnl_config_params.tnl_cg_schema.version,
                                     &sysstr_version_handle);
                if (MDM_INT_STATUS_OK != status)
                {
                    MDM_LOG_FATAL(("Failed to create version system string"));
                    break;
                }
                num_of_filter_params++;
            }

            status = MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ),
                                        (void**)&f_mdm_tnl_metadata_req_params);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("memory alloc failed for f_mdm_tnl_metadata_req_params"));
                break;
            }

            memset(f_mdm_tnl_metadata_req_params,0,sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ));

            status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST),
                                            (void**)&(f_mdm_tnl_metadata_req_params->info.metadata_info));
            if (MDM_INT_STATUS_OK != status)
            {
                /* free the already allocated memory incase of failure */
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                f_mdm_tnl_metadata_req_params = NULL;
                MDM_LOG_FATAL(("memory alloc failed for metadata_info"));
                break;
            }

            memset(f_mdm_tnl_metadata_req_params->info.metadata_info,0,sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST));

            status = MDM_CTRL_AllocateMemory(
                                            (num_of_filter_params * sizeof(API_MDM_FILTER_CONFIG_PARAMS)),
                                            (void**)&(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params));
            if (MDM_INT_STATUS_OK != status)
            {
                /* free the already allocated memory incase of failure */
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                f_mdm_tnl_metadata_req_params = NULL;
                MDM_LOG_FATAL(("memory alloc failed for metadata_info"));
                break;
            }

            memset(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params,
                    0, num_of_filter_params * sizeof(API_MDM_FILTER_CONFIG_PARAMS));

            status = MDM_TNL_CreateMetadataParamsForCatalogueId(
                                                        &sysstr_region_handle,
                                                        &sysstr_version_handle,
                                                        f_mdm_tnl_metadata_req_params);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Creating Metadata params failed for Catalogue Id 0x%X",status));
                break;
            }

            metadata_params.retrieval_mode = MDM_TOC_RETRIEVAL_MODE_CHUNK;
            metadata_params.event_handler_type = MDM_EVENT_HANDLER_TYPE_EVENT_POSTING;
            metadata_params.metadata_retrieval_source = API_MDM_RETRIEVAL_SOURCE_CMDC;
            metadata_params.metadata_info = (void*)f_mdm_tnl_metadata_req_params;
            metadata_params.source_status_callback = MDM_TNL_SourceStatusCallback;
            metadata_params.cm_client_callback = NULL;

            status = MDM_CM_SetCacheConfigurationForMetadata(
                                                        f_tnl_config_params.metadata_session_handle,
                                                        &metadata_params);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Requesting metadata failed for Catalogue Id 0x%X",status));
            }
            else
            {
                status = MDM_CM_RequestMetadata(f_tnl_config_params.metadata_session_handle);
                if(MDM_INT_STATUS_SOURCE_INACTIVE == status)
                {
                    f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_CATALOGUE_ID_REQUEST;
                    storage_to_be_spinned_down = true;
                }
                else if(MDM_INT_STATUS_NOT_OK == status)
                {
                    MDM_LOG_FATAL(("Requesting metaata failed for Catalogue Id 0x%X",status));
                }
            }

            SYSTEMSTRING_Destroy(sysstr_region_handle);
            if(SYSTEMSTRING_NULL_HANDLE != sysstr_version_handle)
            {
                SYSTEMSTRING_Destroy(sysstr_version_handle);
            }
        }
        else
        {
             f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_CATALOGUE_ID_REQUEST;
             storage_to_be_spinned_down = true;
        }

        /* If Source is inactive, spin down the disk */
        if(storage_to_be_spinned_down)
        {
           /*   Very first box boot up time, CHL got priority and it will do collection
            *    and TNL kept in pending list. In this time, if we remove ethernet,
            *    CM will post msg to CHL as collection completed. In this case, TNL collection will
            *    be started from pending list and tnl_source_status has not been updated as MDM_TNL_INT_STATE_SUSPEND
            *    because TNL did not created metadata session with CM at very first box boot up time.
            *    Here, TNL created BG session for rescue timer handling. Now, TNL will come to know
            *    CM is inactive by calling MDM_CM_RequestMetadata( ) and it will request for Spin down.
            *    In this case, Rescue timer may start if TNL did not get source callback with in 45 mins.
            *    Hence we are destroying BG session here */

            MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
            f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

            /* request HDD to Spin down */
            MDM_SE_ChangeStorageStatus(storage_to_be_spinned_down);

            f_tnl_int_progress_details.tnl_is_storage_spinned_down = true;
        }
    }while(false);

    MDM_LOG_FN_EXIT(status);
    return(status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_ProcessCatalogueIdAvailabilty
  *****************************************************************************/
 /*!
  * \brief           Retrieving catalogue Id details from CMDC once the response is available
  *
  *  \param[in]      event_payload - payload contating the MDA handle and CM session handle
  *
  * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
  *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ProcessCatalogueIdAvailabilty(void *event_payload)
{
    MDM_INT_STATUS                              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_EV_METADATA_AVAILABLE*               metadata_available_payload =
                                 (MDM_PL_EV_METADATA_AVAILABLE*)event_payload;
    MDM_MDA_METADATA_OBJECT_INFO                metadata_obj_info = {0};
    API_MDM_Object_Handle                       object_handle;
    MDM_MDA_METADATA_OBJECT_HANDLE_INFO         object_handle_info = {0};
    MDM_MDA_IN_METADATA_RETRIEVAL               metadata_in_params = {0};
    MDM_MDA_OUT_METADATA_RETRIEVAL              metadata_out_params = {0};
    uint32_t                                    num_of_objects = 0U;
    uint32_t                                    start_index = 0U;
    uint32_t                                    num_of_metadata_properties = 0U;
    uint8_t *                                   catalogue_str = NULL;
    bool                                        catalogue_id_changed = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessCatalogueIdAvailabilty");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Reset the retry count */
        f_tnl_int_progress_details.data_error_retried_count = 0;

        if((NULL != metadata_available_payload)
            && (f_tnl_config_params.storage_state != MDM_STORAGE_STATE_SUSPEND))
        {
            /* If application has set different config params while this request
             * was in progress, flush off the response and process the new config params
             */
            if(true == f_tnl_int_progress_details.tnl_updated_cfg_params_available)
            {
                /* Clear response for the Catalogue ID Request */
                mdm_status = MDM_CM_ClearMetadata(
                                     metadata_available_payload->session_handle,
                                     metadata_available_payload->client_src_handle,
                                     MDM_MDA_DESTROY_TYPE_BOTH);
                if(MDM_INT_STATUS_NOT_OK == mdm_status)
                {
                    MDM_LOG_WARN(("clearing response for catalogue id failed"));
                }

                if(NULL!= f_tnl_config_params.mdm_metadata_set_info)
                {
                    MDM_CTRL_FreeMemory(f_tnl_config_params.mdm_metadata_set_info);
                    f_tnl_config_params.mdm_metadata_set_info = NULL;
                }

                if(NULL != f_mdm_tnl_metadata_req_params)
                {
                    MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params);
                    MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                    MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                    f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params = NULL;
                    f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                    f_mdm_tnl_metadata_req_params = NULL;
                }

                f_tnl_int_progress_details.tnl_updated_cfg_params_available = false;
                mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
            }
            else
            {
                metadata_obj_info.metadata_prop_type = API_MDM_METADATA_CATALOGUE_ID;
                metadata_obj_info.metadata_retrieval_type = API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID;

                /* Retrieve number of objects available for Catalogue Id */
                mdm_status = MDM_CM_RetrieveAssetObjectCount(
                                             metadata_available_payload->session_handle,
                                             metadata_available_payload->client_src_handle,
                                             &metadata_obj_info,
                                             &num_of_objects);
                if((MDM_INT_STATUS_OK == mdm_status) &&
                    (num_of_objects != 0))
                {
                    MDM_LOG_INFO1((" Num of objects for catalogue Id :0x%X",num_of_objects));

                    object_handle_info.metadata_property = API_MDM_METADATA_CATALOGUE_ID;
                    object_handle_info.metadata_retrieval_type =
                                                API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID;
                    object_handle_info.num_handle_requested = num_of_objects;
                    object_handle_info.start_index = start_index;

                    /* Retrieve handles for the number of objects available for Catalogue Id */
                    mdm_status = MDM_CM_RetrieveAssetObjectHandles(
                                         metadata_available_payload->session_handle,
                                         metadata_available_payload->client_src_handle,
                                         &object_handle_info,
                                         &num_of_objects,
                                         &object_handle);
                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        MDM_LOG_INFO1((" object handle for catalogue Id :0x%X",object_handle));
                        num_of_metadata_properties = 1;

                        metadata_in_params.num_of_elements = &num_of_metadata_properties;
                        metadata_in_params.start_index = start_index;
                        metadata_in_params.p_object_handle = &object_handle;
                        metadata_in_params.start_index = 0;
                        metadata_in_params.num_of_elements = &num_of_objects;

                        mdm_status = MDM_CTRL_AllocateMemory(
                                                         sizeof(API_MDM_DATA),
                                                         (void**)&(metadata_out_params.p_data));
                        if(MDM_INT_STATUS_OK == mdm_status)
                        {
                            mdm_status = MDM_CTRL_AllocateMemory(
                                                               sizeof(API_MDM_CATALOGUE_ID),
                                                               (void **)&(metadata_out_params.p_data->request_data_ptr.p_catalogue_id));
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_FATAL(("Failed to Allocate memory for catalogue handle"));
                                MDM_CTRL_FreeMemory(metadata_out_params.p_data);
                                metadata_out_params.p_data = NULL;
                                break;
                            }
                        }
                        else
                        {
                             MDM_LOG_FATAL(("Failed to Allocate memory for catalogue handle"));
                             break;
                        }
                        metadata_out_params.num_of_assets = &num_of_metadata_properties;
                        metadata_out_params.p_data->metadata_property_type = API_MDM_METADATA_CATALOGUE_ID;

                        /* Retrieve Catalogue Id string */
                        mdm_status = MDM_CM_RetrieveMetadata(
                                                 metadata_available_payload->session_handle,
                                                 metadata_available_payload->client_src_handle,
                                                 &num_of_metadata_properties,
                                                 &metadata_in_params,
                                                 &metadata_out_params);
                        if(MDM_INT_STATUS_OK == mdm_status)
                        {
                            mdm_status = MDM_Utils_DecodeSystemString(
                                            metadata_out_params.p_data->request_data_ptr.p_catalogue_id->catalogue_id,
                                            &catalogue_str);
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_ERROR(("Failed to Decode System String"));
                                break;
                            }

                            if((MDM_INVALID_CATALOGUE_ID == f_tnl_config_params.tnl_cg_schema.catalogue_id[0]) ||
                                (!strcmp((char*)f_tnl_config_params.tnl_cg_schema.catalogue_id,(char*) catalogue_str)))
                            {
                                MDM_LOG_INFO1(("No Change in Catalogue Id"));
                            }
                            else
                            {
                                catalogue_id_changed = true;
                            }

                            strncpy((char*)f_tnl_config_params.tnl_cg_schema.catalogue_id,(char*) catalogue_str,MDM_INT_MAX_LOCALIZATION_LEN);

                            MDM_LOG_INFO1(("Catalogue ID: %s ", catalogue_str));

                            MDM_CTRL_FreeMemory(catalogue_str);
                            catalogue_str = NULL;

                            SYSTEMSTRING_Destroy(metadata_out_params.p_data->request_data_ptr.p_catalogue_id->catalogue_id);
                            MDM_LOG_INFO1(("Clear the response for catalogue id"));

                            if(NULL != metadata_out_params.p_data)
                            {
                                if(NULL != metadata_out_params.p_data->request_data_ptr.p_catalogue_id)
                                {
                                    MDM_CTRL_FreeMemory(metadata_out_params.p_data->request_data_ptr.p_catalogue_id);
                                    metadata_out_params.p_data->request_data_ptr.p_catalogue_id = NULL;
                                }
                                MDM_CTRL_FreeMemory(metadata_out_params.p_data);
                                metadata_out_params.p_data = NULL;
                            }
                            /* Clear response for the Catalogue ID Request */
                            mdm_status = MDM_CM_ClearMetadata(
                                                 metadata_available_payload->session_handle,
                                                 metadata_available_payload->client_src_handle,
                                                 MDM_MDA_DESTROY_TYPE_BOTH);
                            if(MDM_INT_STATUS_NOT_OK == mdm_status)
                            {
                                MDM_LOG_WARN(("clearing response for catalogue id failed"));
                            }

                            if(NULL!= f_tnl_config_params.mdm_metadata_set_info)
                            {
                                MDM_CTRL_FreeMemory(f_tnl_config_params.mdm_metadata_set_info);
                                f_tnl_config_params.mdm_metadata_set_info = NULL;
                            }

                            if(NULL != f_mdm_tnl_metadata_req_params)
                            {
                                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params);
                                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                                f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params = NULL;
                                f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                                f_mdm_tnl_metadata_req_params = NULL;
                            }

                            f_mdm_tnl_metadata_state = MDM_TNL_METADATA_STATE_COMPLETE;

                            /* If there is change in the catalogue id,
                             * flush off the data
                             */
                            if(catalogue_id_changed)
                            {
                                MDM_LOG_INFO1(("delete the cache when there is a change in catalogue id"));

                                MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
                                MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);

                                f_tnl_config_params.tnl_toc_db_handle = NULL;
                                f_tnl_config_params.tnl_cfg_db_handle = NULL;

                                MDM_TNL_DeleteCache();
                            }
                            else
                            {
                                MDM_LOG_INFO1(("Request OOB Media path"));

                                /* Assume, Already TNL caching started and CM is in-progress of collection TOC
                                 * In this case, if application again call config with different bouquet id, then
                                 * TNL collect catalogue_id using new boquet and also there is no change in
                                 * catalogue_id. So, TNL should not trigger CM for TOC collection.
                                 * So, we are serializing TOC collection flow here
                                 */
                                if(f_tnl_int_progress_details.is_caching_inprogress == false)
                                {
                                    /* mark tnl progress as true */
                                    f_tnl_int_progress_details.is_caching_inprogress = true;
                                    mdm_status = MDM_TNL_RequestOOBMediaPath();
                                    if(MDM_INT_STATUS_NOT_OK == mdm_status)
                                    {
                                        MDM_LOG_FATAL(("Requesting OOB media path failed"));
                                    }
                                }
                                else
                                {
                                    MDM_LOG_INFO1(("******* TNL is already Inprogress********"));
                                }
                            }
                        }
                        else
                        {
                            MDM_LOG_ERROR(("Retrieving metadata for catalogue id failed"));

                            /* free the memory which was alloacted to retrieve catalogue */
                            if(NULL != metadata_out_params.p_data)
                            {
                                if(NULL != metadata_out_params.p_data->request_data_ptr.p_catalogue_id)
                                {
                                    MDM_CTRL_FreeMemory(metadata_out_params.p_data->request_data_ptr.p_catalogue_id);
                                    metadata_out_params.p_data->request_data_ptr.p_catalogue_id = NULL;
                                    }
                                MDM_CTRL_FreeMemory(metadata_out_params.p_data);
                                metadata_out_params.p_data = NULL;
                            }
                        }
                    }
                    else
                    {
                        MDM_LOG_ERROR(("Retrieving catalogue id handles failed 0x%X",mdm_status));
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("Retrieving catalogue id objevts failed"));
                }
            }
        }
        else
        {
            MDM_LOG_ERROR(("metadata_available_payload is NULL or HDD is suspended - 0x%X, %d",
                                metadata_available_payload,
                                f_tnl_config_params.storage_state));
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_RetryOnDataError
  *****************************************************************************/
 /*!
  * \brief           Retry the request for catalogue ID/OOB Media path depending on the
  *                  retry periods set in the config on Failure notification
  *
  * \param[in]       event          - retry for catalogue Id/ OOB Media path
  * \param[in]       event_payload  - payload contating the MDA handle and CM session handle
  *
  * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
  *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RetryOnDataError(
                                     uint32_t    event,
                                     void*       event_payload)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_TNL_ALARM*              alarm_handle    = NULL;
    MDM_TIMER_EVENTS            timer_events    = MDM_TIMER_EVENTS_UNDEF;
    MDM_PL_EV_METADATA_ERROR*   payload = (MDM_PL_EV_METADATA_ERROR*)event_payload;
    uint32_t                    cfg_retry_interval = 0U;
    uint32_t                    cfg_count = 0U;
    bool                        storage_to_be_spinned_down = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_RetryOnDataError");
    MDM_LOG_FN_ENTRY();

    if(f_tnl_int_progress_details.tnl_source_status != MDM_TNL_INT_STATE_SUSPEND)
    {
        /* Clear response for the failure Request */
        mdm_status = MDM_CM_ClearMetadata(
                             payload->session_handle,
                             payload->client_src_handle,
                             MDM_MDA_DESTROY_TYPE_BOTH);
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_WARN(("clearing response for data request failure failed for event 0x%X",(event & MDM_TNL_EVENT_MASK)));
        }

        /* If application has set different config params while the retry
         * was in progress, reset the retry counter and process the new config params
         */
        if(true == f_tnl_int_progress_details.tnl_updated_cfg_params_available)
        {
            if(NULL!= f_tnl_config_params.mdm_metadata_set_info)
            {
                MDM_CTRL_FreeMemory(f_tnl_config_params.mdm_metadata_set_info);
                f_tnl_config_params.mdm_metadata_set_info = NULL;
            }

            if(NULL != f_mdm_tnl_metadata_req_params)
            {
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params);
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params = NULL;
                f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                f_mdm_tnl_metadata_req_params = NULL;
            }

            f_tnl_int_progress_details.tnl_updated_cfg_params_available = false;
            f_tnl_int_progress_details.data_error_retried_count = 0;

            mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
        }
        else
        {
            cfg_count = f_tnl_config_params.thumbnail_config.index_config.retry_count;
            cfg_retry_interval = f_tnl_config_params.thumbnail_config.index_config.retry_interval;

            MDM_LOG_INFO1(("Cfg: retry_count %u retry_interval %u data_error_retried_count %u for event 0x%X",
                                    cfg_count,cfg_retry_interval,f_tnl_int_progress_details.data_error_retried_count, (event & MDM_TNL_EVENT_MASK)));

            /* free the allocated memory before requesting catalogue/OOB again during retry*/
            if(NULL != f_tnl_config_params.mdm_metadata_set_info)
            {
                MDM_CTRL_FreeMemory(f_tnl_config_params.mdm_metadata_set_info);
                f_tnl_config_params.mdm_metadata_set_info = NULL;
            }

            if(NULL != f_mdm_tnl_metadata_req_params)
            {
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params);
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params = NULL;
                f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                f_mdm_tnl_metadata_req_params = NULL;
            }

            /* Set an alarm for retrying the request */
            if(f_tnl_int_progress_details.data_error_retried_count != cfg_count)
            {
                if(MDM_INT_EV_CATALOGUE_ERROR == (event & MDM_TNL_EVENT_MASK))
                {
                     timer_events = MDM_TIMER_EVENTS_CHECK_FOR_CATALOGUE_DATA_ERROR;
                }
                else if(MDM_INT_EV_OOB_DATA_ERROR == (event & MDM_TNL_EVENT_MASK))
                {
                     timer_events = MDM_TIMER_EVENTS_CHECK_FOR_OOB_DATA_ERROR;
                }

                mdm_status = MDM_CTRL_AllocateMemory(
                                     sizeof(MDM_TNL_ALARM),
                                     (void**)&alarm_handle);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("Failed to Allocate memory for alarm handle"));
                }
                else
                {
                    f_tnl_config_params.alarm_payload.client_type = MDM_GET_CLIENT_TYPE(payload->session_handle);
                    f_tnl_config_params.alarm_payload.client_user_tag  = (uint32_t)alarm_handle;

                    alarm_handle->evt_msg           = (uint32_t)timer_events;
                    alarm_handle->session_handle    = payload->session_handle;

                    f_tnl_config_params.alarm_handle = 0;

                    /* Set Timeout for retry mode. */
#ifdef ENABLE_LP64_SUPPORT
                    mdm_status = MDM_Alarmset(
                                             cfg_retry_interval,
                                             (uintptr_t)&f_tnl_config_params.alarm_payload,
                                             &f_tnl_config_params.alarm_handle,
                                             (SYSTEMALARM_Callback)MDM_AlarmCallback);

#else
                    mdm_status = MDM_Alarmset(
                                             cfg_retry_interval,
                                             (uint32_t)&f_tnl_config_params.alarm_payload,
                                             &f_tnl_config_params.alarm_handle,
                                             (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */
                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                         MDM_LOG_FATAL(("Failed to Set alaram for retrying "));
                    }
                    else
                    {
                         f_tnl_int_progress_details.data_error_retried_count++;
                    }
                }
            }
            else if(f_tnl_int_progress_details.data_error_retried_count == cfg_count)
            {
                /* Before setting for updates, request HDD for Spin down */
                storage_to_be_spinned_down = true;

                /* If data request retried for configured value,
                 * reset the mdm state and set timer for update
                 */
                f_mdm_tnl_metadata_state = MDM_TNL_METADATA_STATE_COMPLETE;

                timer_events = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;

                f_tnl_int_progress_details.data_error_retried_count = 0;
                mdm_status = MDM_CTRL_AllocateMemory(
                                     sizeof(MDM_TNL_ALARM),
                                     (void**)&alarm_handle);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("Failed to Allocate memory for alarm handle"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
                else
                {
                    f_tnl_config_params.alarm_payload.client_type      = MDM_GET_CLIENT_TYPE(payload->session_handle);
                    f_tnl_config_params.alarm_payload.client_user_tag  = (uint32_t)alarm_handle;
                    alarm_handle->evt_msg           = (uint32_t)timer_events;
                    alarm_handle->session_handle    = payload->session_handle;

                    f_tnl_config_params.alarm_handle = 0;

                    f_tnl_int_progress_details.is_caching_inprogress = false;

                    /* destroy the CM session handle for TNL to avoid rescue timer callback from CM */
                    MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
                    f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

                    /* If it reaches max retries and still a failure, set the timer for update scenario timeout.*/
#ifdef ENABLE_LP64_SUPPORT
                    mdm_status = MDM_Alarmset(
                                     f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout,
                                     (uintptr_t)&f_tnl_config_params.alarm_payload,
                                     &f_tnl_config_params.alarm_handle,
                                     (SYSTEMALARM_Callback)MDM_AlarmCallback);
#else
                    mdm_status = MDM_Alarmset(
                                     f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout,
                                     (uint32_t)&f_tnl_config_params.alarm_payload,
                                     &f_tnl_config_params.alarm_handle,
                                     (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */

                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                         MDM_LOG_FATAL(("Failed to Set alaram for update "));
                    }

                    MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_UNDEF);
                    MDM_CLIENT_Common_StartPendingCollection( );

                }
            }
        }
    }
    else
    {
        /* Clear response for the failure Request */
        mdm_status = MDM_CM_ClearMetadata(
                             payload->session_handle,
                             payload->client_src_handle,
                             MDM_MDA_DESTROY_TYPE_BOTH);
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_WARN(("clearing response for data request failure failed for event 0x%X",(event & MDM_TNL_EVENT_MASK)));
        }

        if(MDM_INT_EV_CATALOGUE_ERROR == (event & MDM_TNL_EVENT_MASK))
        {
             f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_CATALOGUE_ID_REQUEST;
        }
        else if(MDM_INT_EV_OOB_DATA_ERROR == (event & MDM_TNL_EVENT_MASK))
        {
            f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_OOB_MEDIA_PATH_REQUEST;
        }

        /* If Source is inactive, spin down the disk */
        storage_to_be_spinned_down = true;
    }

    if(storage_to_be_spinned_down)
    {
        /* request HDD to Spin down */
        MDM_SE_ChangeStorageStatus(storage_to_be_spinned_down);

        f_tnl_int_progress_details.tnl_is_storage_spinned_down = true;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_CreateMetadataParamsForOOBMediaPath
 *****************************************************************************/
/*!
 * \brief           Function used to create dataset for requesting OOB media path
 *
 * \param[in]       region_id           - region id
 * \param[in]       metadata_asset_info - metadata structure which will be set
  *                         with the appropriate config and filter params
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_CreateMetadataParamsForOOBMediaPath(
                                            SYSTEMSTRING_Handle*                    region_id,
                                            MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  metadata_asset_info)
{
    MDM_INT_STATUS                          status = MDM_INT_STATUS_OK;
    API_MDM_METADATA_PROPERTIES             metadata_list;
    API_MDM_MetadataSet_Handle              metadata_handle = API_MDM_INVALID_HANDLE;

    MDM_DECLARE_FUNCTION("MDM_TNL_CreateMetadataParamsForOOBMediaPath");
    MDM_LOG_FN_ENTRY();

    metadata_asset_info->asset_info_request_type =
                                        MDM_MDA_REQUEST_TYPE_METADATA_INFO;

    metadata_asset_info->info.metadata_info->metadata_req_type =
                                 MDM_CMDC_METADATA_REQUEST_TYPE_OOB_INFO_FOR_TNL;

    metadata_list = API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER;

    status = MDM_TNL_CreateMetadataDataset(
                                            1,
                                            &metadata_list,
                                            &metadata_handle);
    if(MDM_INT_STATUS_OK == status)
    {

        metadata_asset_info->info.metadata_info->metadata_set_info = f_tnl_config_params.mdm_metadata_set_info;

        metadata_asset_info->info.metadata_info->p_config_params.config_type = API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.metadata_handle = metadata_handle;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.retrieval_source = API_MDM_RETRIEVAL_SOURCE_CMDC;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.retrieval_type = API_MDM_RETRIEVAL_TYPE_OOB_TUNNEL;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.p_dataset_id = NULL;
        metadata_asset_info->info.metadata_info->p_config_params.config_details.config_params.user_tag = 0;

        metadata_asset_info->info.metadata_info->p_filter_sort_params.num_filters = 1;
        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].filter_type = API_MDM_FILTER_TYPE_LOCATION_ID;
        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].config_info.num_of_values = 1;
        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].config_info.type = API_MDM_SET_TYPE_SET;
        metadata_asset_info->info.metadata_info->p_filter_sort_params.p_filter_params[0].config_info.p_config_value = (void *)region_id;

        /*
         * Set the config_flag with CHANGE_CONFIG_PARAM & CHANGE_FILTER_PARAM to
         *  config & set the Filter param
         */
        MDM_SET_FLAG(metadata_asset_info->info.metadata_info->config_flag, MDM_MDA_FLAG_CHANGE_CONFIG_PARAM);
        MDM_SET_FLAG(metadata_asset_info->info.metadata_info->config_flag, MDM_MDA_FLAG_CHANGE_FILTER_PARAM);
     }
    else
    {
        MDM_LOG_FATAL(("Creating metadatset for OOB media path failed"));
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RequestOOBMediaPath
 *****************************************************************************/
/*!
 * \brief           Requesting OOB media path to CMDC server
 *
 *  \param[in]      None
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RequestOOBMediaPath(void)
{
    MDM_INT_STATUS      status = MDM_INT_STATUS_OK;
    SYSTEMSTRING_Handle sysstr_region_handle = SYSTEMSTRING_NULL_HANDLE;
    MDM_METADATA_INFO   metadata_params;
    bool                storage_to_be_spinned_down = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_RequestOOBMediaPath");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(f_tnl_int_progress_details.tnl_source_status != MDM_TNL_INT_STATE_SUSPEND)
        {
            /* just create only session handle */
            MDM_TNL_InitiateBGCaching(false, true);

            f_mdm_tnl_metadata_state = MDM_TNL_REQ_FOR_OOB_MEDIA_PATH_IN_PROGRESS;

            /*Convert the region to a sytem string and make a OOB request*/
            status  = MDM_Utils_CreateString(
                                            (uint8_t *)"eng",
                                            (uint8_t *)f_tnl_config_params.tnl_cg_schema.region_id,
                                            &sysstr_region_handle);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create region id system string"));
                break;
            }

            status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ),
                                    (void**)&f_mdm_tnl_metadata_req_params);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("memory alloc failed for f_mdm_tnl_metadata_req_params"));
                break;
            }

            memset(f_mdm_tnl_metadata_req_params,0,sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ));

            status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST),
                                (void**)&(f_mdm_tnl_metadata_req_params->info.metadata_info));
            if (MDM_INT_STATUS_OK != status)
            {
                /* free the already allocated memory incase of failure */
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                f_mdm_tnl_metadata_req_params = NULL;
                MDM_LOG_FATAL(("memory alloc failed for metadata_info"));
                break;
            }

            memset(f_mdm_tnl_metadata_req_params->info.metadata_info,0,sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST));

             status = MDM_CTRL_AllocateMemory(
                            (1 * sizeof(API_MDM_FILTER_CONFIG_PARAMS)),
                            (void**)&(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params));
            if (MDM_INT_STATUS_OK != status)
            {
                /* free the already allocated memory incase of failure */
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                f_mdm_tnl_metadata_req_params = NULL;
                MDM_LOG_FATAL(("memory alloc failed for metadata_info"));
                break;
            }

            memset(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params,
                    0, 1 * sizeof(API_MDM_FILTER_CONFIG_PARAMS));

            status = MDM_TNL_CreateMetadataParamsForOOBMediaPath(
                                                            &sysstr_region_handle,
                                                            f_mdm_tnl_metadata_req_params);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create metadata params for OOB media path"));
                break;
            }
            metadata_params.retrieval_mode = MDM_TOC_RETRIEVAL_MODE_CHUNK;
            metadata_params.event_handler_type = MDM_EVENT_HANDLER_TYPE_EVENT_POSTING;
            metadata_params.metadata_retrieval_source = API_MDM_RETRIEVAL_SOURCE_CMDC;
            metadata_params.metadata_info = (void*)f_mdm_tnl_metadata_req_params;
            metadata_params.source_status_callback = MDM_TNL_SourceStatusCallback;

            MDM_LOG_INFO1(("Set config params with CM for OOB request"));
            status = MDM_CM_SetCacheConfigurationForMetadata(
                                                            f_tnl_config_params.metadata_session_handle,
                                                            &metadata_params);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to set cache config for metadata to CM"));
            }
            else
            {
                MDM_LOG_INFO1(("Request OOB details"));

                status = MDM_CM_RequestMetadata(f_tnl_config_params.metadata_session_handle);
                if(MDM_INT_STATUS_SOURCE_INACTIVE == status)
                {
                    f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_OOB_MEDIA_PATH_REQUEST;
                    storage_to_be_spinned_down = true;
                }
                else if(MDM_INT_STATUS_NOT_OK == status)
                {
                    MDM_LOG_FATAL(("Requesting metadata failed for OOB media Info 0x%X",status));
                }
            }

            SYSTEMSTRING_Destroy(sysstr_region_handle);

            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to request metadata to CM"));
                break;
            }
        }
        else
        {
             f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_OOB_MEDIA_PATH_REQUEST;
             storage_to_be_spinned_down = true;
        }
    }while(false);

    /* If Source is inactive, spin down the disk */
    if(storage_to_be_spinned_down)
    {
        /*  Very first box boot up time, CHL got priority and it will do collection
         *  and TNL kept in pending list. In this time, if we remove ethernet,
         *  CM will post msg to CHL as collection completed. In this case, TNL collection will
         *  be started from pending list and tnl_source_status has not been updated as MDM_TNL_INT_STATE_SUSPEND
         *  because TNL did not created metadata session with CM at very first box boot up time.
         *  Here, TNL created BG session for rescue timer handling. Now, TNL will come to know
         *  CM is inactive by calling MDM_CM_RequestMetadata( ) and it will request for Spin down.
         *  In this case, Rescue timer may start if TNL did not get source callback with in 45 mins.
         *  Hence we are destroying BG session here */

         MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
         f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

        /* request HDD to Spin down */
        MDM_SE_ChangeStorageStatus(storage_to_be_spinned_down);
        f_tnl_int_progress_details.tnl_is_storage_spinned_down = true;
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ProcessOOBPathAvailability
 *****************************************************************************/
/*!
 * \brief           Retrieveing the OOB media path details from CMDC server once
 *                  the response is available
 *
 *  \param[in]      event_payload - payload contating the MDA handle and CM session handle
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ProcessOOBPathAvailability(void *event_payload)
{
    MDM_INT_STATUS                                  mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_EV_METADATA_AVAILABLE*                   metadata_available_payload =
                                (MDM_PL_EV_METADATA_AVAILABLE*)event_payload;
    MDM_MDA_METADATA_OBJECT_INFO                    metadata_obj_info;
    API_MDM_Object_Handle*                          object_handle;
    MDM_MDA_METADATA_OBJECT_HANDLE_INFO             object_handle_info = {0};
    MDM_MDA_IN_METADATA_RETRIEVAL                   metadata_in_params = {0};
    MDM_MDA_OUT_METADATA_RETRIEVAL                  metadata_out_params = {0};
    API_MDM_OOB_INFO*                               oob_info_ptr = NULL;
    API_MDM_DATA                                    mdm_data_ptr;
    SYSTEM_STATUS                                   sys_status = SYSTEMSTRING_STATUS_FAILED;
    uint32_t                                        num_of_metadata_properties = 0U;
    uint32_t                                        byte_length = 0U;
    uint32_t                                        actual_length = 0U;
    uint32_t                                        num_of_objects = 0U;
    uint32_t                                        file_path_size = 0U;
    uint32_t                                        start_index = 0;
    bool                                            version_file_acquired = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessOOBPathAvailability");
    MDM_LOG_FN_ENTRY();

    do
    {
        f_tnl_int_progress_details.data_error_retried_count = 0;

        if((NULL != metadata_available_payload)
            && (f_tnl_config_params.storage_state != MDM_STORAGE_STATE_SUSPEND))
        {
            MDM_LOG_INFO1(("Config params available state %u",f_tnl_int_progress_details.tnl_updated_cfg_params_available));

            /* If application has set different config params while this request
             * was in progress, flush off the response and process the new config params
             */
            if(true == f_tnl_int_progress_details.tnl_updated_cfg_params_available)
            {
                /* Clear response for the OOB request */
                mdm_status = MDM_CM_ClearMetadata(
                                     metadata_available_payload->session_handle,
                                     metadata_available_payload->client_src_handle,
                                     MDM_MDA_DESTROY_TYPE_BOTH);
                if(MDM_INT_STATUS_NOT_OK == mdm_status)
                {
                    MDM_LOG_WARN(("clearing response for OOB failed"));
                }

                if(NULL!= f_tnl_config_params.mdm_metadata_set_info)
                {
                    MDM_CTRL_FreeMemory(f_tnl_config_params.mdm_metadata_set_info);
                    f_tnl_config_params.mdm_metadata_set_info = NULL;
                }

                if(NULL != f_mdm_tnl_metadata_req_params)
                {
                    MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params);
                    MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                    MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                    f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params = NULL;
                    f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                    f_mdm_tnl_metadata_req_params = NULL;
                }

                f_tnl_int_progress_details.tnl_updated_cfg_params_available = false;

                mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
            }
            else
            {
                metadata_obj_info.metadata_prop_type = API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER;
                metadata_obj_info.metadata_retrieval_type = API_MDM_RETRIEVAL_TYPE_OOB_TUNNEL;

                /* Retrieve the number of objects for OOB media path */
                mdm_status = MDM_CM_RetrieveAssetObjectCount(
                                                    metadata_available_payload->session_handle,
                                                    metadata_available_payload->client_src_handle,
                                                    &metadata_obj_info,
                                                    &num_of_objects);
                if((MDM_INT_STATUS_OK == mdm_status) &&
                    (num_of_objects != 0))

                {
                    MDM_LOG_INFO1(("number of objects for OOB media path 0x%X",num_of_objects));
                    mdm_status = MDM_CTRL_AllocateMemory(
                                        (num_of_objects * sizeof(API_MDM_Object_Handle)),
                                        (void **)&object_handle);
                    if(MDM_INT_STATUS_NOT_OK == mdm_status)
                    {
                        MDM_LOG_ERROR(("Failed to allocate memory for metadata handles for OOB media path"));
                        break;
                    }
                    object_handle_info.metadata_property = API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER;
                    object_handle_info.metadata_retrieval_type = API_MDM_RETRIEVAL_TYPE_OOB_TUNNEL;
                    object_handle_info.num_handle_requested = num_of_objects;
                    object_handle_info.start_index = start_index;

                    /* Retrieve the handles for the number of objects for OOB media path */
                    mdm_status = MDM_CM_RetrieveAssetObjectHandles(
                                                    metadata_available_payload->session_handle,
                                                    metadata_available_payload->client_src_handle,
                                                    &object_handle_info,
                                                    &num_of_objects,
                                                    object_handle);
                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        num_of_metadata_properties = num_of_objects;

                        metadata_in_params.num_of_elements = &num_of_metadata_properties;
                        metadata_in_params.start_index = start_index;
                        metadata_in_params.p_object_handle = object_handle;

                        mdm_data_ptr.metadata_property_type = API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER;

                        mdm_status = MDM_CTRL_AllocateMemory(
                                                            sizeof(API_MDM_OOB_INFO),
                                                            (void **)&oob_info_ptr);
                        if(MDM_INT_STATUS_OK != mdm_status)
                        {
                            MDM_LOG_ERROR(("Failed to Allocate a Memory while retrieveing urlpath"));
                            break;
                        }
                        mdm_data_ptr.request_data_ptr.p_oob_info = oob_info_ptr;
                        mdm_data_ptr.request_data_ptr.p_oob_info->server_type = f_tnl_config_params.thumbnail_config.common.oob_server_type;

                        metadata_out_params.p_data = &mdm_data_ptr;
                        metadata_out_params.num_of_assets = &num_of_metadata_properties;

                        /* Retrieve the metadata for OOB media */
                        mdm_status = MDM_CM_RetrieveMetadata(
                                                    metadata_available_payload->session_handle,
                                                    metadata_available_payload->client_src_handle,
                                                    &num_of_metadata_properties,
                                                    &metadata_in_params,
                                                    &metadata_out_params);
                        if(MDM_INT_STATUS_OK == mdm_status)
                        {
                            sys_status = SYSTEMSTRING_GetByteLength(
                                                            oob_info_ptr->url_path,
                                                            SYSTEMSTRING_ENCODING_UTF8,
                                                            &byte_length);
                            if(SYSTEMSTRING_STATUS_OK != sys_status)
                            {
                                MDM_LOG_ERROR(("Failed to get byte length"
                                             "for urlpath status:0x%X",mdm_status));
                                break;
                            }

                            if(NULL != f_tnl_config_params.thumbnail_config.index_config.mediainfo_path)
                            {
                                MDM_CTRL_FreeMemory(f_tnl_config_params.thumbnail_config.index_config.mediainfo_path);
                                f_tnl_config_params.thumbnail_config.index_config.mediainfo_path = NULL;
                            }

                            mdm_status = MDM_CTRL_AllocateMemory((byte_length+1),
                                                            (void **)&f_tnl_config_params.thumbnail_config.index_config.mediainfo_path);
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_ERROR(("Failed to Allocate a Memory while retrieveing urlpath"));
                                break;
                            }
                            memset(f_tnl_config_params.thumbnail_config.index_config.mediainfo_path, 0, (byte_length + 1));

                            sys_status  = SYSTEMSTRING_GetBytes(
                                                        oob_info_ptr->url_path,
                                                        SYSTEMSTRING_ENCODING_UTF8,
                                                        byte_length,
                                                        &actual_length,
                                                        f_tnl_config_params.thumbnail_config.index_config.mediainfo_path);

                            if((SYSTEMSTRING_STATUS_OK != sys_status) ||
                                (actual_length != byte_length))
                            {
                                MDM_LOG_ERROR(("Failed to get byte length"
                                                  " for image uri status:0x%X",mdm_status));
                                break;
                            }

                            f_tnl_config_params.thumbnail_config.index_config.mediainfo_path[byte_length] = '\0';
                            MDM_LOG_INFO1(("url_org_str %s for the type of %d",
                                f_tnl_config_params.thumbnail_config.index_config.mediainfo_path,
                                mdm_data_ptr.request_data_ptr.p_oob_info->server_type));

                            MDM_LOG_INFO1(("retrial count %d",
                                metadata_out_params.p_data->request_data_ptr.p_oob_info->retry_count));

                            f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count =
                                            metadata_out_params.p_data->request_data_ptr.p_oob_info->retry_count;

                            f_tnl_config_params.toc_param_data->index_file_retrial_count =
                                            metadata_out_params.p_data->request_data_ptr.p_oob_info->retry_count;

                            /* Once the OOB is acquired, the retrial count to be updated to CM */
                            MDM_CM_UpdateConfigParams(
                                            MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                                            f_tnl_config_params.tnl_bg_session,
                                            (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));

                            file_path_size = (strlen((char*)f_tnl_config_params.thumbnail_config.index_config.mediainfo_path) + 26);

                            SYSTEMSTRING_Destroy(mdm_data_ptr.request_data_ptr.p_oob_info->url_path);

                            if(NULL != f_tnl_config_params.tnl_index_config_params)
                            {
                                if(NULL != f_tnl_config_params.tnl_index_config_params->data_to_be_acquired)
                                {
                                    MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_index_config_params->data_to_be_acquired);
                                    f_tnl_config_params.tnl_index_config_params->data_to_be_acquired = NULL;
                                }
                                MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_index_config_params);
                                f_tnl_config_params.tnl_index_config_params = NULL;
                            }

                            mdm_status = MDM_CTRL_AllocateMemory(
                                                            sizeof(MDM_HTTP_DATA_FOR_ASSET_REQ),
                                                            (void**)&(f_tnl_config_params.tnl_index_config_params));
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                MDM_LOG_FATAL(("memory alloc failed for src_data"));
                            }
                            else
                            {
                                mdm_status = MDM_CTRL_AllocateMemory(
                                                                    file_path_size,
                                                                    (void **)&f_tnl_config_params.tnl_index_config_params->data_to_be_acquired);
                                if(MDM_INT_STATUS_OK != mdm_status)
                                {
                                    MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_index_config_params);
                                    f_tnl_config_params.tnl_index_config_params = NULL;
                                    MDM_LOG_ERROR(("Failed to Allocate a Memory while retrieveing urlpath"));
                                    break;
                                }
                            }
                            memset(f_tnl_config_params.tnl_index_config_params->data_to_be_acquired, 0, file_path_size);

                            sprintf(
                                    (char*)f_tnl_config_params.tnl_index_config_params->data_to_be_acquired,
                                    "%s/mediaInfo_%s.json",
                                    f_tnl_config_params.thumbnail_config.index_config.mediainfo_path,
                                    f_tnl_config_params.tnl_cg_schema.catalogue_id);

                            MDM_LOG_INFO1((" Config file name :%s",f_tnl_config_params.tnl_index_config_params->data_to_be_acquired));

                            MDM_CTRL_FreeMemory(object_handle);
                            object_handle = NULL;


                            MDM_CTRL_FreeMemory(oob_info_ptr);

                            /* Clear response for the OOB Request */
                            mdm_status = MDM_CM_ClearMetadata(
                                                metadata_available_payload->session_handle,
                                                metadata_available_payload->client_src_handle,
                                                MDM_MDA_DESTROY_TYPE_BOTH);
                            if(MDM_INT_STATUS_NOT_OK == mdm_status)
                            {
                                MDM_LOG_WARN(("clearing response for OOB media path failed"));
                            }

                            if(NULL!= f_tnl_config_params.mdm_metadata_set_info)
                            {
                                MDM_CTRL_FreeMemory(f_tnl_config_params.mdm_metadata_set_info);
                                f_tnl_config_params.mdm_metadata_set_info = NULL;
                            }

                            if(NULL != f_mdm_tnl_metadata_req_params)
                            {
                                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params);
                                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
                                MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
                                f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params = NULL;
                                f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
                                f_mdm_tnl_metadata_req_params = NULL;
                            }

                            /* mark the status as complete once every thing get success */
                            f_mdm_tnl_metadata_state = MDM_TNL_METADATA_STATE_COMPLETE;

                            mdm_status = MDM_TNL_InitiateBGCaching(version_file_acquired, false);
                            if(MDM_INT_STATUS_NOT_OK == mdm_status)
                            {
                                MDM_LOG_WARN(("setting cache configuration failed"));
                            }
                        }
                        else
                        {
                            MDM_LOG_ERROR(("Retrieving metadata for OOB media path failed"));
                            MDM_CTRL_FreeMemory(oob_info_ptr);

                            MDM_CTRL_FreeMemory(object_handle);
                            object_handle = NULL;
                        }
                    }
                    else
                    {
                        MDM_LOG_ERROR(("Retrieving handles for OOB media path failed 0x%X",mdm_status));

                        MDM_CTRL_FreeMemory(object_handle);
                        object_handle = NULL;
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("Retrieving objects for OOB media path failed"));
                }
            }
        }
        else
        {
            MDM_LOG_ERROR(("metadata_available_payload info is NULL"));
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_InitiateBGCaching
 *****************************************************************************/
/*!
 * \brief           Create TNL BG session with CM and set the configuration with CM
 *                  to initiate backgrounnd caching. First the config file is requested and
 *                  if the config file version differs with the one available
 *                  in cache, the new version of URL's are downloaded
 *
 * \param[in]       version_file_acquired - if false the config params set with CM
 *                          are for acquiring the version config file
 *                                          if true the config params set with CM
 *                          are for acquiring the media list file
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_InitiateBGCaching(bool version_file_acquired, bool only_create_session)
{
    MDM_INT_STATUS                  status          = MDM_INT_STATUS_OK;
    MDM_CM_FILTER_PARAM *           filter_params   = NULL;
    MDM_CM_FILTER_PARAM *           temp_params     = NULL;
    MDM_CM_FILTER_PARAM             del_params      = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_InitiateBGCaching");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* if session handle is invalid, then create session. This is like very first box boot up */
        if(MDM_CM_INVALID_SESSION_HANDLE == f_tnl_config_params.tnl_bg_session)
        {
            status = MDM_CM_CreateSession(
                                        MDM_CM_CLIENT_TYPE_TNL,
                                        MDM_CM_SESSION_TYPE_TOC,
                                        &f_tnl_config_params.tnl_bg_session);

            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("tnl create Session failed"));
                break;
            }
            /* call this api to register callbacks and sql query index  with CM */
            status = MDM_TNL_InitConfigParamsForTNLAcquisition(f_tnl_config_params.tnl_bg_session);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Init config params for acquisition failed"));
                break;
            }
        }
        else
        {
            /* we can use the same session handle for more than one filters*/
            MDM_LOG_INFO1(("Session handle is already there :0x%X", f_tnl_config_params.tnl_bg_session));
        }

        if(only_create_session)
        {
            MDM_LOG_INFO1(("create session successful"));
            break;
        }
        if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                                    sizeof(MDM_CM_FILTER_PARAM),
                                                    (void**)&filter_params))
        {
            MDM_LOG_FATAL(("memory alloc failed for filter_param"));
            break;
        }

        temp_params = filter_params;

        if(!version_file_acquired)
        {
            /* Delete old filters */
            filter_params->action_type  = MDM_CM_ACTION_TYPE_DELETE;
            del_params = *filter_params;
            MDM_CM_SetFilterParam(f_tnl_config_params.tnl_bg_session, &del_params, 1);

            filter_params->action_type = MDM_CM_ACTION_TYPE_ADD;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.timeout =  f_tnl_config_params.thumbnail_config.index_config.retry_count;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.buffer_to_ofs = true;
            /* Host is not required for TNL */
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.hostavail= false;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.host = NULL;
            MDM_SET_FLAG(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type = MDM_MDA_HTTP_REQ_TYPE_START;

            MDM_SET_FLAG(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);
            MDM_SET_FLAG(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER);
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.max_buffer_size =
                    f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.max_buffer_size;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.alignment_size = 0;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.num_auto_redirect =
                                f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect;

            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.file_buffer_4k_unaligned =
                        f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned;

            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.file_buffer =
                f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer;

            filter_params->source_data  = (void*)f_tnl_config_params.tnl_index_config_params;
        }
        else
        {
            filter_params->action_type  = MDM_CM_ACTION_TYPE_DELETE;
            del_params = *filter_params;

            MDM_CM_SetFilterParam(f_tnl_config_params.tnl_bg_session, &del_params, 1);
            filter_params->action_type = MDM_CM_ACTION_TYPE_ADD;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.timeout =  f_tnl_config_params.thumbnail_config.index_config.retry_count;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.buffer_to_ofs = true;
            /* Host is not required for TNL */
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.hostavail= false;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.host = NULL;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type = MDM_MDA_HTTP_REQ_TYPE_START;
            MDM_SET_FLAG(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);
            MDM_SET_FLAG(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);
            MDM_SET_FLAG(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER);
            MDM_SET_FLAG(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_CHUNK);
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.max_buffer_size =
                f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.max_buffer_size;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.alignment_size =
                f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.alignment_size;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.num_auto_redirect =
                f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect;

            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.file_buffer_4k_unaligned =
            f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned;

            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.file_buffer =
            f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer;

            filter_params->source_data  = (void*)f_tnl_config_params.tnl_index_config_params;
        }

        /* set all application config param with CM at once */
        status = MDM_CM_SetFilterParam(
                                            f_tnl_config_params.tnl_bg_session,
                                            temp_params,
                                            1);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Setting config failed"));
            break;
        }

        /* free the allocated memory for filter param */
        MDM_CTRL_FreeMemory(temp_params);
        temp_params = NULL;

        filter_params = NULL;

        status = MDM_CM_StartDownload(
                                    f_tnl_config_params.tnl_bg_session,
                                    MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Initiating BG TNL acquisition failed"));
            break;
        }
    }while(false);

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_AllocateMemForConfigRead
 *****************************************************************************/
/*!
 *  \brief          This function will be used to allocate memory for TNL config node
 *
 *  \param[in]      size  -> config file size
 *
 *  \return         void * -> allocated memory buffer will be returned
 *****************************************************************************/
static void *MDM_TNL_AllocateMemForConfigRead(uint32_t size)
{
    void*   mdm_alloc_ptr = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_AllocateMemForConfigRead");
    MDM_LOG_FN_ENTRY();

    (void)MDM_CTRL_AllocateMemory(size, (void**)&mdm_alloc_ptr);

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);

    return (mdm_alloc_ptr);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_FreeMem
 *****************************************************************************/
/*!
 *  \brief          This function will be used to free the memory used for
 *                  which was allocated for reading config
 *
 *  \param[in]      mdm_alloc_ptr  -> memory ptr to be freed
 *
 *  \return         SYSTEM_STATUS ->
 *                              OK if success
 *                              NOT_OK if failure
 *****************************************************************************/
static SYSTEM_STATUS MDM_TNL_FreeMem(void* mdm_alloc_ptr)
{
    SYSTEM_STATUS sys_status = NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_FreeMem");
    MDM_LOG_FN_ENTRY();

    if(MDM_INT_STATUS_OK == MDM_CTRL_FreeMemory(mdm_alloc_ptr))
    {
        sys_status = OK;
    }

    MDM_LOG_FN_EXIT(sys_status);
    return (sys_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ParseCfgFile
 *****************************************************************************/
/*!
 * \brief           Parses the config file which is in json format
 *
 *  \param[in]      config_buffer - json file buffer having the config file details
 *  \param[out]     tnl_config_params - parsed config params from the config file
 *
 * \return          MDM_INT_STATUS_OK       parsing all params are success
 *                  MDM_INT_STATUS_NOT_OK   parsing or context creation failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ParseCfgFile(
                                        uint8_t*                    config_buffer,
                                        MDM_TNL_CONFIG_FILE_PARAMS* tnl_config_params)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS               status = SYSTEMUTIL_STATUS_FAILED;
    SYSTEMUTIL_CTX_Context      tnl_context = NULL;
    SYSTEMUTIL_JSON_Item        tnl_json_obj = NULL;
    SYSTEMUTIL_JSON_Item        tnl_json_object_1 = NULL,
                                tnl_json_object_2 = NULL;
    char                        *file_format = NULL,
                                *file_version = NULL,
                                *total_urls = NULL,
                                *max_url_len = NULL,
                                *row_delimiter = NULL,
                                *total_file_size = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_ParseCfgFile");
    MDM_LOG_FN_ENTRY();

    do
    {
        status = SYSTEMUTIL_CTX_ContextCreate(
                                        &tnl_context,
                                        MDM_TNL_AllocateMemForConfigRead,
                                        MDM_TNL_FreeMem,
                                        NULL,
                                        NULL);
        if(SYSTEMUTIL_STATUS_OK != status)
        {
            MDM_LOG_ERROR(("create context failed"));
            break;
        }
        else
        {
            tnl_json_obj = SYSTEMUTIL_JSON_Parse((char*)config_buffer, tnl_context);
            if(!tnl_json_obj)
            {
                MDM_LOG_FATAL(("parsing file failed for 0x%X",config_buffer));
                break;
            }
            else
            {
                tnl_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_obj, (char*)"file_info");
                if(NULL == tnl_json_object_1)
                {
                    MDM_LOG_ERROR(("getting item for file_info failed"));
                    break;
                }
                else
                {
                    tnl_json_object_2 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_object_1, "file_format");
                    if(NULL == tnl_json_object_2)
                    {
                        MDM_LOG_ERROR(("getting item for file_format failed"));
                        break;
                    }
                    else
                    {
                        file_format = (char *)SYSTEMUTIL_JSON_Item_GetString(tnl_json_object_2);
                        tnl_config_params->file_format = MDM_Utils_Atoi((char*) file_format);
                        MDM_LOG_INFO1(("file_format %u",tnl_config_params->file_format));

                        tnl_json_object_2 = NULL;

                        tnl_json_object_2 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_object_1, "file_version");
                        if(NULL == tnl_json_object_2)
                        {
                            MDM_LOG_ERROR(("getting item for file_version failed"));
                            break;
                        }
                        else
                        {
                            file_version = (char *)SYSTEMUTIL_JSON_Item_GetString(tnl_json_object_2);
                            tnl_config_params->file_version = MDM_Utils_Atoi((char*)file_version);
                            MDM_LOG_INFO1(("file_version %u",tnl_config_params->file_version));
                        }

                        tnl_json_object_1 = tnl_json_object_2 = NULL;

                        tnl_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_obj, (char*)"media_info");
                        if(NULL == tnl_json_object_1)
                        {
                            MDM_LOG_ERROR(("getting item for media_info failed"));
                            break;
                        }
                        else
                        {
                            tnl_json_object_2 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_object_1, "total_number_of_urls");
                            if(NULL == tnl_json_object_2)
                            {
                                MDM_LOG_ERROR(("getting item for total_number_of_urls failed"));
                                break;
                            }
                            else
                            {
                                total_urls = (char *)SYSTEMUTIL_JSON_Item_GetString(tnl_json_object_2);
                                tnl_config_params->total_num_of_urls = MDM_Utils_Atoi((char*)total_urls);
                                MDM_LOG_INFO1(("total_urls %u",tnl_config_params->total_num_of_urls));

                                tnl_json_object_2 = NULL;

                                tnl_json_object_2 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_object_1, "maximum_url_length");
                                if(NULL == tnl_json_object_2)
                                {
                                    MDM_LOG_ERROR(("getting item for maximum_url_length failed"));
                                    break;
                                }
                                else
                                {
                                    max_url_len = (char *)SYSTEMUTIL_JSON_Item_GetString(tnl_json_object_2);
                                    tnl_config_params->max_url_len = MDM_Utils_Atoi((char*)max_url_len);
                                    MDM_LOG_INFO1(("max_url_len %u",tnl_config_params->max_url_len));
                                }

                                tnl_json_object_2 = NULL;

                                tnl_json_object_2 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_object_1, "row_delimeter");
                                if(NULL == tnl_json_object_2)
                                {
                                    MDM_LOG_ERROR(("getting item for row_delimeter failed"));
                                    break;
                                }
                                else
                                {
                                    row_delimiter = (char *)SYSTEMUTIL_JSON_Item_GetString(tnl_json_object_2);
                                    tnl_config_params->row_delimiter = MDM_Utils_Atoi((char*)row_delimiter);
                                    MDM_LOG_INFO1(("row_delimiter %u",tnl_config_params->row_delimiter));

                                    tnl_json_object_2 = NULL;

                                    tnl_json_object_2 = SYSTEMUTIL_JSON_Object_GetItem(tnl_json_object_1, "file_size_in_bytes");
                                    if(NULL == tnl_json_object_2)
                                    {
                                        MDM_LOG_ERROR(("getting item for file_size_in_bytes failed"));
                                        break;
                                    }
                                    else
                                    {
                                        total_file_size = (char *)SYSTEMUTIL_JSON_Item_GetString(tnl_json_object_2);
                                        tnl_config_params->file_size_in_bytes= MDM_Utils_Atoi((char*)total_file_size);
                                        MDM_LOG_INFO1(("total_file_size %u",tnl_config_params->file_size_in_bytes));
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
        if(tnl_json_obj)
        {
            SYSTEMUTIL_JSON_Item_Delete(tnl_json_obj);
        }
        if(tnl_context)
        {
            SYSTEMUTIL_CTX_ContextDestroy(tnl_context);
        }

        mdm_status = MDM_INT_STATUS_OK;
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleCfgFileAvailability
 *****************************************************************************/
/*!
 * \brief           Processing the config file
 *
 *  \param[in]      event_payload - payload contating the MDA handle and CM session handle
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_HandleCfgFileAvailability(void* event_payload)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO* asset_info =
                        (MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO*)event_payload;
    MDM_TNL_ALARM*              alarm_handle    = NULL;
    MDM_TIMER_EVENTS            timer_events    = MDM_TIMER_EVENTS_UNDEF;
    MDM_TNL_CONFIG_FILE_PARAMS  tnl_config_params = {0};
    uint32_t                    file_path_size = 0U;
    uint8_t                     mlist_file[MDM_TNL_STROAGE_URL_LENGTH] = {0};
    uint8_t                     temp_url_ptr_1[MDM_TNL_STROAGE_URL_LENGTH + 25] = {0};
    bool                        version_file_acquired = true;
    bool                        spin_down = true;
    uint32_t                    caching_start_time = 0U;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleCfgFileAvailability");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(f_tnl_config_params.storage_state == MDM_STORAGE_STATE_SUSPEND)
        {
            mdm_status = MDM_CM_CloseDownload(asset_info->session_handle, asset_info->client_src_handle);
            MDM_LOG_INFO1(("HDD is suspended, avoid HDD read/write, mdm_status 0x%X", mdm_status));
            break;
        }

        sprintf((char*)temp_url_ptr_1,"/mediaList_%s.nds",f_tnl_config_params.tnl_cg_schema.catalogue_id);

        MDM_LOG_INFO1((" info file size:%d", asset_info->size));


        mdm_status = MDM_TNL_ParseCfgFile(
                                        asset_info->data_ptr,
                                        &tnl_config_params);
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            mdm_status = MDM_CM_CloseDownload(asset_info->session_handle, asset_info->client_src_handle);
            MDM_LOG_ERROR(("Failed to parse config file"));
            break;
        }

        mdm_status = MDM_CM_CloseDownload(
                                        asset_info->session_handle,
                                        asset_info->client_src_handle);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Close Download Request"));
        }

        /* If number of images is not the same as the images that are configured
         * through mdm.cfg, then proceed with the values that are confiured in mdm.cfg.
         */
        if (tnl_config_params.total_num_of_urls != f_tnl_config_params.thumbnail_config.common.max_num_of_images)
        {
            MDM_LOG_INFO1(("URLS different HE max num urls: %d stb max num urls:%d",
                        f_tnl_config_params.thumbnail_config.common.max_num_of_images,tnl_config_params.total_num_of_urls));
        }

        MDM_LOG_INFO1(("URLS different HE max num urls: %d stb max num urls:%d url_length:%d",
                    f_tnl_config_params.thumbnail_config.common.max_num_of_images,tnl_config_params.total_num_of_urls,
                    tnl_config_params.max_url_len));

        if (tnl_config_params.file_format != f_tnl_config_params.thumbnail_config.common.schema_version)
        {
            MDM_LOG_FATAL(("schema/format version different HE schema: %d stb schmea:%d",
                f_tnl_config_params.thumbnail_config.common.schema_version,tnl_config_params.file_format));
            MDM_LOG_WARN(("No BACKGROUND ACTIVITY will be resumed"));
            break;
        }

        if ((tnl_config_params.file_version != f_tnl_config_params.tnl_cg_schema.toc_version) ||
            (f_tnl_config_params.tnl_cg_schema.download_status == false))
        {

            f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB = tnl_config_params.file_size_in_bytes;
            if(tnl_config_params.file_version != f_tnl_config_params.tnl_cg_schema.toc_version)
            {
                MDM_LOG_INFO1(("file version different HE version: %d stb toc version:%d",
                   tnl_config_params.file_version,f_tnl_config_params.tnl_cg_schema.toc_version));

                MDM_LOG_INFO1(("Update config file for Config Params"));

                f_tnl_config_params.tnl_cg_schema.schema_version = tnl_config_params.file_format;
                f_tnl_config_params.tnl_cg_schema.toc_version = tnl_config_params.file_version;
                f_tnl_config_params.tnl_cg_schema.download_status = false;

                MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.tnl_cg_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);
            }

            sprintf(
                        (char*)mlist_file,
                        "%s://%s%s%s",
                       f_tnl_config_params.thumbnail_config.common.image_storage_type,
                       MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                       MDM_TNL_MEDIA_LIST_NAME);
            MDM_SE_DeleteData(mlist_file);

            if(NULL != f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned)
            {
                MDM_CTRL_FreeMemory(f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned);
                f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned = NULL;
            }
            mdm_status = MDM_CTRL_AllocateMemory(
                               (f_tnl_config_params.thumbnail_config.index_config.max_buffer_size + SAM_SECTOR_ALIGNMENT + 1), /* + 1 is for the null byte, which is required in fetch URL */
                               (void **)&f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR((" Allocating max file buffer failed:%d",f_tnl_config_params.thumbnail_config.index_config.max_buffer_size));
                break;
            }

            memset(f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned, 0 ,(f_tnl_config_params.thumbnail_config.index_config.max_buffer_size + SAM_SECTOR_ALIGNMENT + 1));

            /*lint -save -e79 -e64 */
            f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer =
                                (uint8_t*)((uintptr_t)f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned + \
                                SAM_SECTOR_ALIGNMENT - \
                                (((uintptr_t)f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned) % SAM_SECTOR_ALIGNMENT));
            /*lint -restore*/

            MDM_LOG_INFO1(("max_index_file_request %d, max_url_length %d, max_num_urls %d, max_images %d, 0x%X 0x%X\n",
                                f_tnl_config_params.thumbnail_config.index_config.max_index_file_request,
                                tnl_config_params.max_url_len,
                                tnl_config_params.total_num_of_urls,
                                f_tnl_config_params.thumbnail_config.common.max_num_of_images,
                                f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned,
                                f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer));

            f_tnl_config_params.media_url_data.asset_dwld_data.max_url_length = tnl_config_params.max_url_len;


            /* CM is reading record and remove ethernet. In this case, mlist file read will not be completed.
             * again TNL will start the update. In this case we need to free the url_buffer */
            MDM_CTRL_FreeMemory(f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);
            f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer = NULL;

            mdm_status = MDM_CTRL_AllocateMemory(
                                   ((tnl_config_params.max_url_len + 1) *
                                   (TNL_URL_RETRIEVAL_AT_TIME)),  /* +1 for null byte */
                                   (void **)&f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR((" Allocating max index request url buffer failed:%d"));
                break;
            }
            MDM_LOG_INFO1(("file version different HE version: %d stb toc version:%d",
                tnl_config_params.file_version,f_tnl_config_params.tnl_cg_schema.toc_version));

            file_path_size = (strlen((char*)f_tnl_config_params.thumbnail_config.index_config.mediainfo_path) + 25);

            memset(f_tnl_config_params.tnl_index_config_params->data_to_be_acquired, 0, file_path_size);

            strncpy(
                    (char*)f_tnl_config_params.tnl_index_config_params->data_to_be_acquired,
                    (char*)f_tnl_config_params.thumbnail_config.index_config.mediainfo_path,
                    file_path_size);


            strcat((char*)f_tnl_config_params.tnl_index_config_params->data_to_be_acquired,(char*)temp_url_ptr_1);

            MDM_LOG_INFO1(("Media info file name %s",f_tnl_config_params.tnl_index_config_params->data_to_be_acquired));

            /* need to read the file as because version got changed */
            f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file = true;

            /* close the mlist handle if it is valid */
            if(f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle)
            {
                MDM_SE_Close(f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);
                f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle = 0U;
            }

            /* reset the variable which are related to mlist file */
            f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete =0;
            f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc=0;
            f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead=0;

            mdm_status = MDM_TNL_InitiateBGCaching(version_file_acquired, false);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_WARN(("setting cache configuration failed"));
            }
        }
        else
        {
            /* If there is no change in the version, request HDD for Spin down */
            MDM_SE_ChangeStorageStatus(spin_down);

            f_tnl_int_progress_details.is_caching_inprogress = false;

            f_tnl_int_progress_details.tnl_is_storage_spinned_down = true;

            MDM_LOG_INFO1(("No change in version, set timer for updates"));

            timer_events = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;

            mdm_status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_TNL_ALARM),
                                    (void**)&alarm_handle);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Allocate memory for alarm handle"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                f_tnl_config_params.alarm_payload.client_type      = MDM_GET_CLIENT_TYPE(asset_info->session_handle);
                f_tnl_config_params.alarm_payload.client_user_tag  = (uint32_t)alarm_handle;
                alarm_handle->evt_msg           = (uint32_t)timer_events;
                alarm_handle->session_handle    = asset_info->session_handle;

                f_tnl_config_params.alarm_handle = 0;

                /* destroy the CM session handle for TNL to avoid rescue timer callback from CM */
                MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
                f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

                /* If it reaches max retries and still a failure, set the timer for update scenario timeout.*/
#ifdef ENABLE_LP64_SUPPORT
                mdm_status = MDM_Alarmset(
                                    f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout,
                                    (uintptr_t)&f_tnl_config_params.alarm_payload,
                                    &f_tnl_config_params.alarm_handle,
                                    (SYSTEMALARM_Callback)MDM_AlarmCallback);
#else
                mdm_status = MDM_Alarmset(
                                    f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout,
                                    (uint32_t)&f_tnl_config_params.alarm_payload,
                                    &f_tnl_config_params.alarm_handle,
                                    (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */

                if (MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("Failed to Set alaram for update Mode "));
                }
                else
                {
                    caching_start_time = f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout/1000;
                    SYSTEMTIME_GetLocalTime(&f_tnl_downloaded_details.download_start_time);
                    /* check download time is valid or not. Because by default SYSTEMTIME api is returning 1970. This will mislead the
                     meaning of download start time */
                    if(f_tnl_downloaded_details.download_start_time)
                    {
                     /* On Diag it display when will be the caching star*/
                      SYSTEMTIME_AddSeconds(&f_tnl_downloaded_details.download_start_time,caching_start_time);
                    }
                }

                MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_UNDEF);
                MDM_CLIENT_Common_StartPendingCollection( );
            }
        }
    }while(false);

    MDM_CTRL_FreeMemory(asset_info->data_ptr);


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for thumbnail events. This function will call
 *                  corresponding handlers based on event
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_EV_ONDEMAND_REQUEST* od_payload;
    MDM_CM_FG_SESSION_INFO      fg_session = {0};
    MDM_PL_STORAGE_STATUS*      pl_storage;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessMsg");
    MDM_LOG_FN_ENTRY();

    do
    {
        MDM_LOG_INFO1(("TNL msg:0x%x",event));

        if(NULL == event_payload)
        {
            MDM_LOG_FATAL(("event_payload is NULL"));
            break;
        }

        /* extract only 16 bits to get exact event */
        switch(event & MDM_TNL_EVENT_MASK)
        {
            case MDM_INT_EV_ASSET_CONFIG:
            {
                mdm_status = MDM_TNL_SetConfigParams(event_payload);
                if(MDM_INT_STATUS_OK != mdm_status )
                {
                    MDM_LOG_ERROR(("Set config failed"));
                }
            }
            break;

            case MDM_INT_EV_CATALOGUE_ID_AVAILABLE:
            {
                mdm_status = MDM_TNL_ProcessCatalogueIdAvailabilty(event_payload);
                if(MDM_INT_STATUS_OK != mdm_status )
                {
                    MDM_LOG_ERROR(("Processing catalogue id failed"));
                }
            }
            break;

            case MDM_INT_EV_OOB_DATA_ACQUIRED:
            {
                mdm_status = MDM_TNL_ProcessOOBPathAvailability(event_payload);
                if(MDM_INT_STATUS_OK != mdm_status )
                {
                    MDM_LOG_ERROR(("Processing OOB mdia path failed"));
                }
            }
            break;

            case MDM_INT_EV_CATALOGUE_ERROR:
            case MDM_INT_EV_OOB_DATA_ERROR:
            {
                mdm_status = MDM_TNL_RetryOnDataError(event,event_payload);
                if(MDM_INT_STATUS_OK != mdm_status )
                {
                    MDM_LOG_ERROR(("Data Retrial failed"));
                }
            }
            break;

            case MDM_INT_EV_ALARM:
            {
                mdm_status = MDM_TNL_ActionAlarmHandler(event_payload);
            }
            break;

            case MDM_INT_EV_FILE_DOWNLOAD_SUCCESS:
            {
                mdm_status = MDM_TNL_HandleCfgFileAvailability(event_payload);
                if(MDM_INT_STATUS_OK != mdm_status )
                {
                    MDM_LOG_ERROR(("HAndling config file availability failed"));
                }
            }
            break;

            case MDM_INT_EV_TOC_IMAGE_DOWNLOAD_COMPLETED:
            {
                mdm_status = MDM_TNL_HandleCachingCompletedNotification(event_payload);
            }
            break;

            case MDM_INT_EV_ONDEMAND_REQUEST:
            {
                od_payload  = event_payload;

                fg_session.req_asset_info = od_payload->req_info;

                MDM_TNL_SetOnDemandInfo(&fg_session);

                MDM_CM_SetFilterParam(
                                    od_payload->session_handle,
                                    &fg_session,
                                    1);

                mdm_status = MDM_CM_StartDownload(
                                            od_payload->session_handle,
                                            MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);

            }
            break;

            case MDM_INT_EV_DESTROY_ONDEMAND_REQUEST:
            {
                mdm_status = MDM_CM_DestroyOnDemandData(event_payload);
            }
            break;

            case MDM_INT_EV_STORAGE_STATUS:
            {
                pl_storage = event_payload;

                /* inform cm about storage active/inactive status */
                mdm_status = MDM_CM_ProcessClientEvent(
                                        MDM_CM_EVENT_INFO_TYPE_STORAGE,
                                        pl_storage->storage_status);

                if (((MDM_STORAGE_STATE)pl_storage->sub_storage_state == MDM_STORAGE_STATE_SUSPEND ||
                        (MDM_STORAGE_STATE)pl_storage->sub_storage_state == MDM_STORAGE_STATE_DISCONNECT)
                    && (MDM_SOURCE_STORAGE_STATUS_INACTIVE == pl_storage->storage_status))                                  
                {
                    /* Before notifying XTV we destroy the TNL session and close DB handles. This is to handle
                        'format disk through EPG' scenario with EXT2 FS support where XTV tries to unmount the
                        partition (/mnt/db in case of EXT2) before formatting. If the DB handles are not released
                        here, then the unmount fails*/
                    MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
                    f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

                    MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
                    MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);
                    MDM_SE_Close(f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);

                    f_tnl_config_params.tnl_toc_db_handle = NULL;
                    f_tnl_config_params.tnl_cfg_db_handle = NULL;
                    f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle = 0U;

                    /* notify to xtv */                   
                    mdm_status = MDM_SE_AcknowledgeStorage(
                                                        f_tnl_config_params.thumbnail_config.common.image_storage_type,(MDM_STORAGE_STATE)pl_storage->sub_storage_state);                                 
                }

                if( MDM_SOURCE_STORAGE_STATUS_ACTIVE == pl_storage->storage_status)
                {
                    f_tnl_config_params.storage_state = MDM_STORAGE_STATE_ON;
                }
                else if (MDM_SOURCE_STORAGE_STATUS_INACTIVE == pl_storage->storage_status)
                {
                    f_tnl_config_params.storage_state = MDM_STORAGE_STATE_SUSPEND;
                    f_tnl_int_progress_details.is_dir_del_in_progress = false;
                }
                else
                {
                    MDM_LOG_ERROR(("storage_status:%d",pl_storage->storage_status));
                }
            }
            break;

            case MDM_INT_EV_DELETE_DIR_COMPLETE:
            {
                f_tnl_int_progress_details.is_dir_del_in_progress = false;
                mdm_status = MDM_TNL_BuildCache();
            }
            break;

            case MDM_INT_EV_VALIDATE_DB_FILE:
            {
                /* ignore if the VALIDATE triggered from xinit/storage before ASSET_CONFIG call from EPG/Engine */
                if(f_tnl_config_params.tnl_asset_config)
                {
                    mdm_status = MDM_TNL_ValidateDBFiles(f_tnl_config_params.tnl_asset_config);
                }
            }
            break;

            case MDM_INT_EV_STORAGE_PENDING_ACTIVITES:
            {
                MDM_LOG_INFO1(("storage awaiting status MDM_INT_EV_STORAGE_PENDING_ACTIVITES"));
                MDM_TNL_HandleStorageStatusBasedOnMetadataState();
            }
            break;


            case MDM_INT_EV_START_IMAGE_COLLECTION:
            {
                mdm_status = MDM_TNL_StartImageCollection();
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("***INVALID msg posted ****"));
            }
            break;
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_SetConfigParams
 *****************************************************************************/
/*!
 * \brief          Depending on the cofigurations set by Application,if there
 *                 is any change in the config params, the new config is set with CM.
 *
 * \param[in]       event_payload   reference will hold the all information
 *                                  which CM requires to collect toc and images
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_SetConfigParams(void * event_payload)
{
    MDM_TNL_ASSET_CONFIG_INFO*  config_payload  = NULL;
    MDM_INT_STATUS              status          = MDM_INT_STATUS_OK;
    MDM_CLIENT_PENDING_LIST *   pending_list    = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_SetConfigParams");
    MDM_LOG_FN_ENTRY();

    do
    {
        config_payload = (MDM_TNL_ASSET_CONFIG_INFO *)event_payload;

        if((NULL == config_payload) || (NULL == config_payload->data_config)
        || (NULL == config_payload->region_config_info))
        {
            MDM_LOG_ERROR(("Payload is NULL"));
            status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        MDM_LOG_INFO1(("num localisation %d %d",config_payload->num_localization,f_tnl_config_params.tnl_asset_config));
        if(config_payload->num_localization > 1)
        {
            MDM_LOG_FATAL(("received num_localization [%d] should be equal to 1 always", config_payload->num_localization));
        }

        /* copy the asset config struct in to global cache, don't free this memory */
        if(f_tnl_config_params.tnl_asset_config == NULL)
        {
            if(MDM_INT_STATUS_OK != (status = MDM_CTRL_AllocateMemory(
                                                     sizeof(MDM_TNL_ASSET_CONFIG_INFO),
                                                     (void **)&f_tnl_config_params.tnl_asset_config)))
            {
                MDM_LOG_FATAL(("Failed to Allocate memory for asset_data"));
                        break;
            }
            memset(f_tnl_config_params.tnl_asset_config, 0x00, sizeof(MDM_TNL_ASSET_CONFIG_INFO));

            if(MDM_INT_STATUS_OK != (status = MDM_CTRL_AllocateMemory(
                                                        sizeof(MDM_INT_REGION_INFO),
                                                        (void **)&f_tnl_config_params.tnl_asset_config->region_config_info)))
            {
                MDM_LOG_FATAL(("Failed to Allocate memory for region_info"));
                break;
            }
            memset(f_tnl_config_params.tnl_asset_config->region_config_info, 0x00, sizeof(MDM_INT_REGION_INFO));

            if(MDM_INT_STATUS_OK != (status = MDM_CTRL_AllocateMemory(
                                                        sizeof(API_MDM_MEDIA_CONFIG_PARAMS),
                                                        (void **) &f_tnl_config_params.tnl_asset_config->data_config)))
            {
                MDM_LOG_FATAL(("Failed to Allocate memory for asset_data"));
                break;
            }
            memset(f_tnl_config_params.tnl_asset_config->data_config, 0x00, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));
        }

        if( (config_payload->is_rescue_timer == false) &&
            !strcmp((char*)config_payload->region_config_info->catalogue_id,(char*)f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id)
            && !strcmp((char*)config_payload->region_config_info->region_id,(char*)f_tnl_config_params.tnl_asset_config->region_config_info->region_id)
            && (!strcmp((char*)config_payload->region_config_info->version,(char*)f_tnl_config_params.tnl_asset_config->region_config_info->version))
            && (!strcmp((char*)config_payload->region_config_info->bouquet_id,(char*)f_tnl_config_params.tnl_asset_config->region_config_info->bouquet_id)))
        {
            MDM_LOG_FATAL(("Same as previous configuration"));
            break;
        }
        else
        {
            /* If Randomisation is enable than after deleting the cache .On Diagnostic Reg_id, Boq_id and Cat_id  will be keep showing NULL
            till random alaram expire and BG caching starts , which mislead the USER*/
            strncpy((char*) f_tnl_config_params.tnl_cg_schema.region_id,(char*)config_payload->region_config_info->region_id,MDM_INT_MAX_LOCALIZATION_LEN);
            strncpy((char*) f_tnl_config_params.tnl_cg_schema.bouquet_id,(char*)config_payload->region_config_info->bouquet_id,MDM_INT_MAX_LOCALIZATION_LEN);
            strncpy((char*)f_tnl_config_params.tnl_cg_schema.version,(char*)config_payload->region_config_info->version,MDM_INT_MAX_LOCALIZATION_LEN);
        }

        /* fill all the user details */
        f_tnl_config_params.tnl_asset_config->num_localization = config_payload->num_localization;
        memcpy(f_tnl_config_params.tnl_asset_config->data_config, config_payload->data_config, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));

        memcpy(f_tnl_config_params.tnl_asset_config->region_config_info, config_payload->region_config_info, sizeof(MDM_INT_REGION_INFO));

        /* check whether TNL collection is going or not. if it not going, then copy the application data and
         * put it into pending list. if it is already TNL collection is going, then existing flow will take care of */
        if( (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_TNL) &&
            (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_UNDEF))
        {
            if(MDM_CLIENT_Common_IsPresentInPendingList(MDM_CM_CLIENT_TYPE_TNL) == false)
            {
                MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CLIENT_PENDING_LIST),
                                    (void**)&pending_list);
                if(NULL != pending_list)
                {
                    pending_list->client_type   = MDM_CM_CLIENT_TYPE_TNL;
                    pending_list->user_tag      = 0U;
                    MDM_CLIENT_Common_AddToPendingList(pending_list);
                }
            }

            /* open the db files. so that TNL can serve ondemand eventhough some other feature is runing */
            if( MDM_STORAGE_STATE_SUSPEND != f_tnl_config_params.storage_state)
            {
                if(NULL == f_tnl_config_params.tnl_toc_db_handle)
                {
                    MDM_TNL_OpenDBFiles( );
                    f_tnl_int_progress_details.db_validation_pending = true;
                    MDM_LOG_INFO1(("db validation is pending due to priority"));
                }
            }

            MDM_LOG_INFO1(("%u feature is already going on. So TNL kept in pending list", MDM_CM_GetCurrentClientType( )));
            /* mark as not ok as we are not going to start TNL collection now */
            status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* TNL has registerd timer for update and in this case, TNL bouquet id got changed.
         * So, before start timer, we should cancel the updat timer. Otherwise muliple instance
         * will be started from TNL client side */
        if(f_tnl_config_params.alarm_handle)
        {
            SYSTEMALARM_Cancel(f_tnl_config_params.alarm_handle);

            /* if memory has given for alaram, then free those memory*/
            if(f_tnl_config_params.alarm_payload.client_user_tag)
            {
                MDM_CTRL_FreeMemory((void*)f_tnl_config_params.alarm_payload.client_user_tag);
                f_tnl_config_params.alarm_payload.client_user_tag = 0U;
            }
            /* reset the alaram handle to avaoid further handling */
            f_tnl_config_params.alarm_handle = 0U;
        }
        status = MDM_TNL_StartImageCollection( );

    }while(false);

    if(NULL != config_payload)
    {
        MDM_CTRL_FreeMemory(config_payload->region_config_info);
        MDM_CTRL_FreeMemory(config_payload->data_config);
        config_payload->region_config_info  = NULL;
        config_payload->data_config         = NULL;
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ReadConfigDB
 *****************************************************************************/
/*!
 * \brief           API used to get all config record information
 *
 * \param[in]       db_schema       all config information will be stored in this reference
 * \param[in]       no_of_schemas   This will tell,how many config records are present
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_ReadConfigDB(
                                    MDM_TNL_CFG_SCHEMA*     db_schema,
                                    uint32_t*               no_of_schemas )
{
    MDM_INT_STATUS          status      = MDM_INT_STATUS_NOT_OK;
    MDM_DBE_RETRIVAL_INFO   retrieve_info = {0};
    MDM_TNL_CFG_SCHEMA      dbe_cfg_data = {0};
    uint32_t                row_count   = 0U;
    uint32_t                loop_index  = 0U;

    MDM_DECLARE_FUNCTION("MDM_TNL_ReadConfigDB");
    MDM_LOG_FN_ENTRY();

    if(db_schema && no_of_schemas
    && (f_tnl_config_params.storage_state != MDM_STORAGE_STATE_SUSPEND))
    {
        status = MDM_DBE_GetRowCount(
                            f_tnl_config_params.tnl_cfg_db_handle,
                            &row_count,
                            (uint16_t)MDM_DB_TNL_CFG_ROWCNT);

        MDM_LOG_INFO1(("number of rows 0x%X status 0x%X",row_count,status));

        if( (MDM_INT_STATUS_OK == status) && row_count)
        {
            retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_CFG;
            retrieve_info.output_data   = &dbe_cfg_data;

            MDM_DBE_Execute(
                    f_tnl_config_params.tnl_dbe_handle,
                    f_tnl_config_params.tnl_cfg_db_handle,
                    (uint16_t)MDM_DB_TNL_CFG_GET_DATA,
                    &retrieve_info );

            memcpy(&db_schema[loop_index], &dbe_cfg_data, sizeof(MDM_TNL_CFG_SCHEMA));

            *no_of_schemas = row_count;
        }
        else
        {
            MDM_LOG_ERROR(("Getting Row count failed status 0x%x row_count %u", status,row_count));
            *no_of_schemas = 0U;
        }
    }
    else
    {
        MDM_LOG_ERROR(("NULL param passed db_schema:0x%x no_of_schemas:0x%x", db_schema, no_of_schemas));
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}


/*****************************************************************************
 *  Function Name : MDM_TNL_ReadConfiguration
 *****************************************************************************/
 /*!
 *  \brief          Read all config information from mdm.cfg which are
 *                  releated to thumnail caching feature
 *
 *  \param[in]      config_handle     -> file handle of mdm.cfg
 *  \param[out]     index_source_type -> this value will be read from cfg and updated.
 *                                       based on this source, MDA will be initialized
 *  \param[out]     image_source_type -> this value will be read from cfg and updated.
 *                                       based on this source, MDA will be initialized
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - if failed to read value from cfg.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_ReadConfiguration(
                            SYSTEMCONFIG_HANDLE         config_handle,
                            API_MDM_RETRIEVAL_SOURCE*   index_source_type,
                            API_MDM_RETRIEVAL_SOURCE*   image_source_type)
{
    MDM_INT_STATUS              status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS               system_status;
    uint32_t                    storage_type_len = MDM_MAX_STORAGE_TYPE_LEN;
    MDM_STORAGE_TYPE            storage_type = MDM_STORAGE_TYPE_UNDEF;
    uint32_t                    quota_high_val = 0;
    uint32_t                    quota_low_val = 0;


    MDM_DECLARE_FUNCTION("MDM_TNL_ReadConfiguration");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MDM_TNL_CSN_FEATURE_CONFIG,
                                                     MDM_TNL_CSN_MAX_SIZE_OF_IMAGES,
                                                     &f_tnl_config_params.thumbnail_config.common.max_size_of_image))
        {
            MDM_LOG_FATAL(("Failed to get max_size_of_image value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_TOC_REQ_AT_TIME,
                                                         &f_tnl_config_params.thumbnail_config.common.max_toc_req_cnt))
        {
            MDM_LOG_FATAL(("Failed to get service_max_value asset value from config file"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                               SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                            MDM_TNL_CSN_FEATURE_CONFIG,
                                                            MDM_TNL_CSN_UPDATE_TOC_REQ_AT_TIME,
                                                            &f_tnl_config_params.thumbnail_config.common.max_toc_update_req_cnt))
        {
            MDM_LOG_FATAL(("Failed to get service_max_value asset value from config file"));
            break;
        }

        f_tnl_int_progress_details.tnl_num_url_retrieval_value = f_tnl_config_params.thumbnail_config.common.max_toc_req_cnt;

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_MAX_DELETE_COUNT,
                                                         &f_tnl_config_params.thumbnail_config.common.max_record_del_cnt))
        {
            MDM_LOG_FATAL(("Failed to get max_record_del_cnt asset value from config file"));
            break;
        }



        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_MAX_NUM_OF_IMAGES,
                                                         &f_tnl_config_params.thumbnail_config.common.max_num_of_images))
        {
            MDM_LOG_FATAL(("Failed to get max_num_of_images value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_MAX_NUM_RETRY,
                                                         &f_tnl_config_params.thumbnail_config.common.max_num_of_retry))
        {
            MDM_LOG_FATAL(("Failed to get max_num_of_retry value"));
            break;
        }

        f_tnl_config_params.image_retry_cnt = f_tnl_config_params.thumbnail_config.common.max_num_of_retry;

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_REQ_AT_TIME,
                                                         &f_tnl_config_params.thumbnail_config.common.max_image_req_cnt))
        {
            MDM_LOG_FATAL(("Failed to get max_request value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetIntegerValue(
                                                     config_handle,
                                                     MDM_TNL_CSN_FEATURE_CONFIG,
                                                     MDM_TNL_CSN_MAX_CLIENT_REQUEST,
                                                     &f_tnl_config_params.thumbnail_config.common.max_on_deman_request))
        {
            MDM_LOG_FATAL(("Failed to get max_on_deman_request"));
            break;
        }

        /* Allocate Memory for Storage Type */
        if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory (
                                    MDM_MAX_STORAGE_TYPE_LEN,
                                    (void **)&f_tnl_config_params.thumbnail_config.common.toc_storage_type))
        {
            MDM_LOG_FATAL(("Allocation for storage Type failed"));
            break;
        }

        if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory (
                                    MDM_MAX_STORAGE_TYPE_LEN,
                                    (void **)&f_tnl_config_params.thumbnail_config.common.image_storage_type))
        {
            MDM_LOG_FATAL(("Allocation for storage Type failed"));
            break;
        }


        if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetStringValue(config_handle,
                                                    MDM_TNL_CSN_FEATURE_CONFIG,
                                                    MDM_TNL_CSN_STORAGE_TYPE,
                                                    &storage_type_len,
                                                    (char *)f_tnl_config_params.thumbnail_config.common.toc_storage_type))
        {
            MDM_LOG_FATAL(("Failed to get Storage type value"));
            break;
        }

        strncpy(
                (char*)f_tnl_config_params.thumbnail_config.common.image_storage_type,
                (char*)f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                MDM_MAX_STORAGE_TYPE_LEN);

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_SCHEMA_VERSION,
                                                         &f_tnl_config_params.thumbnail_config.common.schema_version))
        {
            MDM_LOG_FATAL(("Failed to get schema_version"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_INDEX_RETRIAL_MULTIPLIER_VAL,
                                                         &f_tnl_config_params.thumbnail_config.index_config.indx_retrial_multiplier_value))
        {
            MDM_LOG_ERROR(("Failed to get indx_retrial_multiplier_value value - Default to 1"));
            /* Set the default value as 1 */
            f_tnl_config_params.thumbnail_config.index_config.indx_retrial_multiplier_value = 1;
        }


        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_SOURCE_TYPE,
                                                         (uint32_t *)&f_tnl_config_params.thumbnail_config.download_source.download_source_type))
        {
            MDM_LOG_FATAL(("Failed to get download_source_type value"));
            break;
        }

        *image_source_type = f_tnl_config_params.thumbnail_config.download_source.download_source_type;

        if(API_MDM_RETRIEVAL_SOURCE_HTTP ==
            f_tnl_config_params.thumbnail_config.download_source.download_source_type )
        {
            if (SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                             MDM_TNL_CSN_FEATURE_CONFIG,
                                                             MDM_TNL_CSN_HTTP_TIMEOUT_VAL,
                                                             &f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.timeout))
            {
                MDM_LOG_FATAL(("Failed to get http timeout value"));
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetIntegerValue(
                                                     config_handle,
                                                     MDM_TNL_CSN_FEATURE_CONFIG,
                                                     MDM_TNL_CSN_HTTP_NUM_AUTOREDIRECTION,
                                                     &f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect))
            {
                MDM_LOG_FATAL(("Failed to get num_auto_redirect value"));
                break;
            }


            if (SYSTEMCONFIG_STATUS_OK !=
                               SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        MDM_TNL_CSN_FEATURE_CONFIG,
                                        MDM_TNL_CSN_HTTP_BUFFER_SIZE_IN_BYTES,
                                        &f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.max_buffer_size))
            {
                MDM_LOG_FATAL(("Failed to get buffer_size value"));
                break;
            }


            if (SYSTEMCONFIG_STATUS_OK !=
                                      SYSTEMCONFIG_GetIntegerValue(
                                               config_handle,
                                               MDM_TNL_CSN_FEATURE_CONFIG,
                                               MDM_TNL_CSN_HTTP_ALIGNMENT_SIZE,
                                               &f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.alignment_size))
            {
                MDM_LOG_FATAL(("Failed to get alignment value"));
                break;
            }


        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_INDEX_MONITOR_TIMEOUT,
                                                         &f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout))
        {
            MDM_LOG_FATAL(("Failed to get index_monitor_timeout value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_RANDOM_SERVER_REQ_TIME,
                                                         (uint32_t *)&f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime))
        {
            MDM_LOG_FATAL(("Failed to get random_server_reqtime value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_INDEX_ERROR_TIMEOUT,
                                                         &f_tnl_config_params.thumbnail_config.index_config.index_error_timeout))
        {
            MDM_LOG_FATAL(("Failed to get index_error_timeout value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_MAX_INDEX_CMDC_RETRY,
                                                         &f_tnl_config_params.thumbnail_config.index_config.retry_count))
        {
            MDM_LOG_FATAL(("Failed to get toc_retry_count value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_MAX_INDEX_CMDC_RETRY_INTERVAL,
                                                         &f_tnl_config_params.thumbnail_config.index_config.retry_interval))
        {
            MDM_LOG_FATAL(("Failed to get cmdc_retry_interval value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_RETRY_PERCENTAGE_VALUE,
                                                         &f_tnl_config_params.thumbnail_config.index_config.retry_percentage_value))
        {
            MDM_LOG_FATAL(("Failed to get retry_percentage_value"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_INDEX_FILE_SOURCE_TYPE,
                                                         (uint32_t *)&f_tnl_config_params.thumbnail_config.index_config.index_source_type))
        {
            MDM_LOG_FATAL(("Failed to get index_source_type value"));
            break;
        }

        *index_source_type = f_tnl_config_params.thumbnail_config.index_config.index_source_type;


        if (SYSTEMCONFIG_STATUS_OK !=
                              SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                           MDM_TNL_CSN_FEATURE_CONFIG,
                                                           MDM_TNL_CSN_INDEX_FILE_SOURCE_TYPE,
                                                           (uint32_t *)&f_tnl_config_params.thumbnail_config.common.retrieval_mode))
        {
            MDM_LOG_FATAL(("Failed to get retrieval mode"));
            break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                              SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                           MDM_TNL_CSN_FEATURE_CONFIG,
                                                           MDM_TNL_CSN_MAX_NUM_OF_DIRECTORIES,
                                                           (uint32_t *)&f_tnl_config_params.thumbnail_config.common.max_no_of_directories))
        {
            MDM_LOG_FATAL(("Failed to get max num of directories"));
            break;
        }

        system_status = SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_BUFFER_SIZE_IN_KB,
                                                         (uint32_t *)&f_tnl_config_params.thumbnail_config.index_config.max_buffer_size);
        if(system_status != SYSTEMCONFIG_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to get max_buffer_size asset value from config file status 0x%X",system_status));
            break;
        }
        system_status = SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                MDM_TNL_CSN_FEATURE_CONFIG,
                                                MDM_TNL_CSN_HOG_TIMEOUT,
                                                (uint32_t *)&f_tnl_config_params.thumbnail_config.index_config.avoid_hog_timeout);
        if(system_status != SYSTEMCONFIG_STATUS_OK)
        {
            MDM_LOG_FATAL(("Failed to get hog timeout 0x%X",system_status));
            break;
        }

        system_status = SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                MDM_TNL_CSN_FEATURE_CONFIG,
                                                MDM_TNL_IMAGE_DOWNLOAD_HOG_TIME,
                                                (uint32_t *)&f_tnl_config_params.thumbnail_config.common.image_dwld_hog_timeout);
        if(system_status != SYSTEMCONFIG_STATUS_OK)
        {
            f_tnl_config_params.thumbnail_config.common.image_dwld_hog_timeout = MDM_TNL_DEFAULT_IMAGE_DOWNLOAD_HOG_TIME;
            MDM_LOG_WARN(("Failed to get hog timeout for image. continue with default"));
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                                  SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                               MDM_THUMBNAIL_FEATURE_CONFIG,
                                                               MDM_TNL_CSN_QUOTA_HIGH,
                                                               &quota_high_val))
        {
          MDM_LOG_FATAL(("Failed to get MDM_CLIENT_HDD_QUOTA_HIGH asset value from config file"));
          status = MDM_INT_STATUS_NOT_OK;
          break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                                  SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                               MDM_THUMBNAIL_FEATURE_CONFIG,
                                                               MDM_TNL_CSN_QUOTA_LOW,
                                                               &quota_low_val))
        {
          MDM_LOG_FATAL(("Failed to get MDM_CLIENT_HDD_QUOTA_LOW asset value from config file"));
          status = MDM_INT_STATUS_NOT_OK;
          break;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                                  SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                               MDM_THUMBNAIL_FEATURE_CONFIG,
                                                               MDM_TNL_CSN_OOB_SERVER_TYPE,
                                                               &f_tnl_config_params.thumbnail_config.common.oob_server_type))
        {
          MDM_LOG_WARN(("Failed to get MDM_TNL_CSN_OOB_SERVER_TYPE - MDM_TNL_OOB_SERVER_TYPE value from config file hence default value of 24 is considered"));

          f_tnl_config_params.thumbnail_config.common.oob_server_type = MDM_DEFAULT_OOB_SERVER_TYPE;
        }

        f_tnl_config_params.thumbnail_config.common.config_quota = u32_to_xuint64_t(quota_high_val,quota_low_val);

        if(f_tnl_config_params.thumbnail_config.common.image_storage_type[0] == 'h')
        {
            storage_type = MDM_STORAGE_TYPE_HDD;
        }
        else if(f_tnl_config_params.thumbnail_config.common.image_storage_type[0] == 'f')
        {
            storage_type = MDM_STORAGE_TYPE_FLASH;
        }
        else
        {
            MDM_LOG_FATAL(("Storage type did not match"));
            break;
        }

        if(MDM_INT_STATUS_OK != MDM_SE_Register(storage_type, MDM_TNL_StorageCallbkHandler))
        {
            MDM_LOG_FATAL(("TNL:Failed to register storage callback"));
            break;
        }

        f_tnl_config_params.tnl_asset_config = NULL;
        f_tnl_config_params.metadata_session_handle = MDM_CM_INVALID_SESSION_HANDLE;
        /* Initialize TNL BG session to Invalid handle */
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

        /* Client should give client_id to OFS if storage type is hdd */
        if(f_tnl_config_params.thumbnail_config.common.toc_storage_type[0] == 'h')
        {
            /* 3 bytes for client id + 1 byte for NULL instertion and 1 more byte for '//' */
            MDM_CTRL_AllocateMemory(
                    (strlen(MDM_TNL_COMMON_DIRECTORY_NAME) + 3 + 2), (void**)&f_tnl_toc_directory_name);

            if(NULL == f_tnl_toc_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen(MDM_TNL_COMMON_DIRECTORY_NAME) + 3 + 1)));
                break;
            }
            /* directory looks hdd://7//MDMTNL\ */
            sprintf((char*)f_tnl_toc_directory_name, "%d//%s", MDM_TNL_SAM_CLIENT_ID, MDM_TNL_COMMON_DIRECTORY_NAME);
        }
        else
        {
            f_tnl_toc_directory_name = (uint8_t*)MDM_TNL_COMMON_DIRECTORY_NAME;
        }

        /* Client should give client_id to OFS if storage type is hdd */
        if(f_tnl_config_params.thumbnail_config.common.image_storage_type[0] == 'h')
        {
            /* 3 bytes for client id + 1 byte for NULL instertion and 1 more byte for '//' */
            MDM_CTRL_AllocateMemory(
                    (strlen(MDM_TNL_COMMON_DIRECTORY_NAME) + 3 + 2), (void**)&f_tnl_image_directory_name);

            if(NULL == f_tnl_image_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen(MDM_TNL_COMMON_DIRECTORY_NAME) + 3 + 1)));
                break;
            }
            sprintf((char*)f_tnl_image_directory_name, "%d//%s", MDM_TNL_SAM_CLIENT_ID, MDM_TNL_COMMON_DIRECTORY_NAME);
        }
        else
        {
            f_tnl_image_directory_name = (uint8_t*)MDM_TNL_COMMON_DIRECTORY_NAME;
        }

        MDM_LOG_INFO1(("Directory Name Image:%s Toc:%s", f_tnl_image_directory_name, f_tnl_toc_directory_name));
        /* Turning random server req true, to start the random Alaram*/
        f_tnl_config_params.random_server_req = true;
        status = MDM_INT_STATUS_OK;

    }while(false);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RandomServerRequest
 *****************************************************************************/
 /*!
 *  \brief         This function if it on bootup, generates the random time in
 *                  between 0 to  limit of max value specified in the config file.
 *                  On timer elapse the set configuration which is given by user.
 *                  This is used to avoid to many request to same server.
 *
 *  \param[in]     event_payload - event_payload
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RandomServerRequest(
                                        uint8_t *random_time_set)
{
    MDM_INT_STATUS   mdm_status     = MDM_INT_STATUS_NOT_OK;
    uint32_t         rand_time      = 0U;
    uint32_t         dwnld_start_time      = 0U;
    MDM_TNL_ALARM*   alarm_handle   = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_RandomServerRequest");
    MDM_LOG_FN_ENTRY();

    if(NULL != random_time_set)
    {
        *random_time_set = false;

        rand_time = (uint32_t)((uint32_t)rand() % f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime);

        MDM_LOG_INFO1(("rand_time:%d",rand_time));

        mdm_status = MDM_INT_STATUS_OK;

        if(rand_time)
        {
            mdm_status =  MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_TNL_ALARM),
                                        (void**)&alarm_handle);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                f_tnl_config_params.alarm_payload.client_type     = (uint32_t) MDM_CM_CLIENT_TYPE_TNL;
                f_tnl_config_params.alarm_payload.client_user_tag = (uint32_t)alarm_handle;
                alarm_handle->evt_msg         = (uint32_t)MDM_TIMER_EVENTS_FOR_RANDOM_SERVER;

                f_tnl_config_params.alarm_handle = 0;

#ifdef ENABLE_LP64_SUPPORT
                mdm_status = MDM_Alarmset(
                                          rand_time,
                                          (uintptr_t)&f_tnl_config_params.alarm_payload,
                                          &f_tnl_config_params.alarm_handle,
                                          (SYSTEMALARM_Callback)MDM_AlarmCallback);
#else
                mdm_status = MDM_Alarmset(
                                          rand_time,
                                          (uint32_t)&f_tnl_config_params.alarm_payload,
                                          &f_tnl_config_params.alarm_handle,
                                          (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */

                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    *random_time_set = true;
                    dwnld_start_time = rand_time/1000;
                    SYSTEMTIME_GetLocalTime(&f_tnl_downloaded_details.download_start_time);
                    /* check download time is valid or not. Because by default SYSTEMTIME api is returning 1970. This will mislead the
                     meaning of download start time */
                    if(f_tnl_downloaded_details.download_start_time)
                    {
                      /* On Diag it display when will be the caching star*/
                      SYSTEMTIME_AddSeconds(&f_tnl_downloaded_details.download_start_time,dwnld_start_time);
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("Setting alarm for random server request time failed"));
                    MDM_CTRL_FreeMemory(alarm_handle);
                    alarm_handle = NULL;
                }
            }
            else
            {
                MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_TNL_ALARM)));
            }
        }
        else
        {
            MDM_LOG_INFO1(("Random timer is not set value:%u", rand_time));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_TNL_InitConfigParamsForTNLAcquisition
 *****************************************************************************/
/*!
 * \brief           Function used to set config params to CM which will be used
 *                   to download index and images for all filters.
 *                  e.g registering callbacks
 *
 * \param[in]       session_handle - unique handle which is used to communicate with CM
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_InitConfigParamsForTNLAcquisition(uint32_t session_handle)
{
    MDM_INT_STATUS                      status          = MDM_INT_STATUS_OK;
    MDM_TNL_TOC_SCHEMA*                 toc_schema      = NULL;
    MDM_CM_FILTER_PARAM                 filter_params   = {0};
    MDM_CM_TOC_PARAM                    toc_param_data  = {0};
    MDM_CM_BG_SESSION_INFO              bg_download_info = {0};
    MDM_DBE_RETRIVAL_INFO*              db_retrival_info = NULL;
    MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD*   http_info       = NULL;
    uint32_t                            loop_index      = 0U;
    uint32_t *                          temp_memory     = NULL;
    uint8_t*                            directory_name;

    MDM_DECLARE_FUNCTION("MDM_TNL_InitConfigParamsForTNLAcquisition");
    MDM_LOG_FN_ENTRY();


    do
    {
        /* check, whether memory has already allocated or not. if not, then allocated memory very
         * first time to hold the one time configuration details */
        if( NULL == f_tnl_config_params.toc_param_data)
        {
            status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CM_TOC_PARAM),
                                    (void**)&f_tnl_config_params.toc_param_data);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to Allocate memory for toc_param_data"));
                break;
            }

            status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CM_BG_SESSION_INFO),
                                    (void**)&f_tnl_config_params.bg_session_info);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to Allocate memory for bg_session_info"));
                break;
            }
        }
        else
        {
            /* we are going to re-use the existing allocated and filled configuration */
            status = MDM_INT_STATUS_OK;
            break;
        }

        /* fill all user param at only once*/
        toc_param_data.max_toc_request_count       = TNL_URL_RETRIEVAL_AT_TIME;
        toc_param_data.set_alram_for_toc_creation  = true;
        toc_param_data.timeout_val                 = f_tnl_config_params.thumbnail_config.index_config.avoid_hog_timeout;
        toc_param_data.index_file_retrial_count    = f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count;
        toc_param_data.index_file_timeout_val      = f_tnl_config_params.thumbnail_config.index_config.index_error_timeout;
        toc_param_data.indx_retrial_multiplier_value = f_tnl_config_params.thumbnail_config.index_config.indx_retrial_multiplier_value;
        toc_param_data.max_record_del_cnt          = f_tnl_config_params.thumbnail_config.common.max_record_del_cnt;
        toc_param_data.storage_type                = f_tnl_config_params.thumbnail_config.common.image_storage_type;
        toc_param_data.del_query_stmt              = (uint16_t)MDM_DB_TNL_DELETE_ROW_BY_STATUS_FLAG;
        toc_param_data.dbe_handle                  = f_tnl_config_params.tnl_dbe_handle;
        toc_param_data.db_file_handle              = f_tnl_config_params.tnl_toc_db_handle;
        toc_param_data.retrieval_type              = f_tnl_config_params.thumbnail_config.download_source.download_source_type;
        toc_param_data.retrieval_mode              = (MDM_TOC_RETRIEVAL_MODE)f_tnl_config_params.thumbnail_config.common.retrieval_mode;
        toc_param_data.row_count_stmt              = (uint16_t)MDM_DB_TNL_ROWCNT;
        toc_param_data.row_count_by_status_stmt    = (uint16_t)MDM_DB_TNL_ROWCNT_BY_STATUS;
        toc_param_data.quota_size                  = f_tnl_config_params.quota_available_size;

        /* fill all params which are needs download images */
        bg_download_info.max_image_request_count    = f_tnl_config_params.thumbnail_config.common.max_image_req_cnt;
        bg_download_info.query_statement            = (uint16_t)MDM_DB_TNL_GET_DATA_STATUS_FLAG;
        bg_download_info.url_cbk                    = (MDM_CM_GET_URL_CB )MDM_TNL_GetUrl;
        bg_download_info.image_retrieval_type       = f_tnl_config_params.thumbnail_config.download_source.download_source_type;;
        bg_download_info.storage_type               = f_tnl_config_params.thumbnail_config.common.image_storage_type;
        toc_param_data.toc_record_for_del           = NULL;
        bg_download_info.mda_download_info          = NULL;
        bg_download_info.img_dwld_hog_timeout_val   = f_tnl_config_params.thumbnail_config.common.image_dwld_hog_timeout;

        status = MDM_CTRL_AllocateMemory(
                                MDM_TNL_MAX_DIRECTORY_PATH_LENGTH,
                                (void**)&toc_param_data.toc_storage_path);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Failed to Allocate memory for toc_param_data.toc_storage_path"));
            break;
        }
        sprintf(
                 (char *) toc_param_data.toc_storage_path,
                 "%s://%s%s%s",
                 f_tnl_config_params.thumbnail_config.common.image_storage_type,
                 MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                 MDM_TNL_MEDIA_LIST_NAME);

        status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD),
                                (void**)&http_info);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Failed to Allocate memory for http_info"));
            break;
        }

        if(NULL != http_info)
        {
            memset(http_info,0x00,sizeof(MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD));
            http_info->buffer_to_ofs = true;
            /* Host is not required for TNL */
            http_info->hostavail= false;
            http_info->host = NULL;
            MDM_SET_FLAG(http_info->req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);
            MDM_SET_FLAG(http_info->req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);
            MDM_SET_FLAG(http_info->req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER);
            http_info->max_buffer_size = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.max_buffer_size;
            http_info->alignment_size = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.alignment_size;

            http_info->num_auto_redirect = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect;
            http_info->timeout = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.timeout;
            bg_download_info.mda_download_info = http_info;
        }
        else
        {
            MDM_LOG_FATAL(("failed to fill HTTP info"));
        }

        status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_DBE_RETRIVAL_INFO),
                                (void**)&db_retrival_info);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("memory allo failed for :MDM_DBE_RETRIVAL_INFO %u",
                                            sizeof(MDM_DBE_RETRIVAL_INFO)));
            MDM_CTRL_FreeMemory(http_info);
            http_info = NULL;
            break;
        }

        status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_TNL_TOC_SCHEMA),
                                    (void**)&db_retrival_info->output_data);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("memory allo failed for :MDM_TNL_TOC_SCHEMA %u",
                                            sizeof(MDM_TNL_TOC_SCHEMA)));
            MDM_CTRL_FreeMemory(db_retrival_info);
            MDM_CTRL_FreeMemory(http_info);
            db_retrival_info = NULL;
            http_info = NULL;
            break;
        }

        db_retrival_info->db_file_type  = MDM_DBE_FILE_TYPE_TOC;
        toc_param_data.toc_record_for_del = db_retrival_info;

        status = MDM_CTRL_AllocateMemory(
                                sizeof(uint32_t*) * f_tnl_config_params.thumbnail_config.common.max_image_req_cnt,
                                (void**)&temp_memory);

        if(NULL != temp_memory)
        {
            bg_download_info.download_toc_info = temp_memory;

            status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_DBE_RETRIVAL_INFO) * f_tnl_config_params.thumbnail_config.common.max_image_req_cnt,
                                    (void**)&db_retrival_info);

            if(NULL != db_retrival_info)
            {
                for( loop_index = 0U; loop_index < f_tnl_config_params.thumbnail_config.common.max_image_req_cnt; ++loop_index)
                {
                    /* assign allocated memory to each pointer */
#ifdef ENABLE_LP64_SUPPORT
                    bg_download_info.download_toc_info[loop_index] = (uintptr_t)(db_retrival_info + loop_index);
#else
                    bg_download_info.download_toc_info[loop_index] = (uint32_t)(db_retrival_info + loop_index);
#endif /* ENABLE_LP64_SUPPORT */

                    status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_TNL_TOC_SCHEMA),
                                            (void**)&toc_schema);
                    if(MDM_INT_STATUS_OK != status)
                    {
                        MDM_LOG_FATAL(("memory allo failed size:%u",sizeof(MDM_TNL_TOC_SCHEMA)));
                        MDM_CTRL_FreeMemory(db_retrival_info->output_data);
                        MDM_CTRL_FreeMemory(db_retrival_info);
                        MDM_CTRL_FreeMemory(http_info);
                        MDM_CTRL_FreeMemory(temp_memory);
                        db_retrival_info->output_data = NULL;
                        db_retrival_info = NULL;
                        http_info = NULL;
                        temp_memory = NULL;
                        break;
                    }
                    db_retrival_info[loop_index].db_file_type = MDM_DBE_FILE_TYPE_TOC;
                    db_retrival_info[loop_index].output_data = toc_schema;
                }

                /* store the all one time allocated configuration for future use */
                *(f_tnl_config_params.toc_param_data) = toc_param_data;
                *(f_tnl_config_params.bg_session_info) = bg_download_info;
            }
            else
            {
                MDM_CTRL_FreeMemory(toc_param_data.toc_record_for_del);
                toc_param_data.toc_record_for_del = NULL;

                MDM_CTRL_FreeMemory(bg_download_info.download_toc_info);
                bg_download_info.download_toc_info = NULL;

                MDM_LOG_FATAL(("memory allo failed size:%u",
                                        sizeof(MDM_TNL_TOC_SCHEMA) * f_tnl_config_params.thumbnail_config.common.max_image_req_cnt));
                break;
            }
        }
        else
        {
            MDM_LOG_FATAL(("memory allo failed size:%u",
                                    sizeof(uint32_t*) * f_tnl_config_params.thumbnail_config.common.max_image_req_cnt));
            MDM_CTRL_FreeMemory(db_retrival_info->output_data);
            MDM_CTRL_FreeMemory(db_retrival_info);
            MDM_CTRL_FreeMemory(http_info);
            db_retrival_info->output_data = NULL;
            db_retrival_info = NULL;
            http_info = NULL;
        }
    }while(false);

    if(MDM_INT_STATUS_OK == status)
    {
        directory_name = (uint8_t*)MDM_TNL_IMAGE_DIRECTORY_NAME;

        /* use the already stored common config */
        filter_params.toc_param_data    = *(f_tnl_config_params.toc_param_data);
        filter_params.bg_download_info  = *(f_tnl_config_params.bg_session_info);

        /* register all callback with CM */
        filter_params.schema_cbk.hash_cbk                       = (MDM_CM_GET_HASH_KEY_CB) MDM_TNL_GetHashKey;
        filter_params.schema_cbk.get_file_size_cbk              = (MDM_CM_GET_FILE_SIZE_CB) MDM_TNL_GetFileSize;
        filter_params.schema_cbk.mark_toc_record_cbk            = (MDM_CM_MARK_RECORD_CB) MDM_TNL_UpdateIndexRecordForImageAttributes;
        filter_params.schema_cbk.free_data_cbk                  = (MDM_CM_FREE_VALUES_CB) MDM_TNL_FreeTocRecord;
        filter_params.schema_cbk.mark_all_removed_cbk           = (MDM_CM_MARK_ALL_AS_REMOVED_CB) MDM_TNL_MarkAllRecordsForDelete;
        filter_params.schema_cbk.add_record_cbk                 = (MDM_CM_ADD_RECORD_CB) MDM_TNL_AddRecord;
        filter_params.schema_cbk.get_record_status_cbk          = (MDM_CM_GET_RECORD_STATUS_CB) MDM_TNL_RetrieveRecordStatus;
        filter_params.schema_cbk.filter_param_matched_cbk       = (MDM_CM_IS_SAME_FILTER_PARAM_CB) MDM_TNL_IsGivenParamMatched;
        filter_params.schema_cbk.update_record_cbk              = (MDM_CM_UPDATE_RECORD_CB)MDM_TNL_UpdateRecordInIndexFile;
        filter_params.schema_cbk.update_index_acq_params_cbk    = (MDM_CM_UPDATE_CONFIG_PARAMS_CB)MDM_TNL_UpdateIndexConfigParams;
        filter_params.schema_cbk.is_version_changed_cbk         = (MDM_CM_GET_VERSION_STATUS_CB)MDM_TNL_IsIndexFileVersionChanged;
        filter_params.schema_cbk.get_next_record_cbk            = (MDM_CM_GET_NEXT_RECORD_CB)MDM_TNL_GetNextRecord;
        filter_params.schema_cbk.client_notification_cbk        = (MDM_CM_NOTIFY_CLIENT_CB)MDM_TNL_NotificationFromCM;
        filter_params.schema_cbk.get_data_cbk                   = (MDM_CM_GET_CONTENT_CB)MDM_TNL_GetContentBasedOnType;
        filter_params.schema_cbk.update_download_status_cbk     = (MDM_CM_UPDATE_DOWNLOAD_CB)MDM_TNL_UpdateDownloadStatus_cbk;
        filter_params.schema_cbk.update_record_status           = (MDM_CM_UPDATE_RECORD_STATUS_CB)MDM_TNL_UpdateRecordStatus;
        filter_params.schema_cbk.is_toc_building_required_cbk   = (MDM_CM_IS_TOC_BUILDING_REQUIRED_CB)MDM_TNL_IsTocBuildingRequired;

        status = MDM_CM_SetInitialConfig(
                                    session_handle,
                                    &filter_params,
                                    directory_name);
    }
    else
    {
        /* free the allocated memory incase of any failure issue with memory allocation */
        MDM_CTRL_FreeMemory(f_tnl_config_params.toc_param_data);
        MDM_CTRL_FreeMemory(f_tnl_config_params.bg_session_info);

        f_tnl_config_params.toc_param_data = NULL;
        f_tnl_config_params.bg_session_info = NULL;
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RetrieveRecordStatus
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to get record status, like
 *                  the given record is new/duplicate/
 *                  existing->modified/existing->no change
 *
 *  \param[in]      toc_record_info -> reference will hold the toc record info
 *  \param[out]     record_status   -> reference will be filled by client like
 *                                      new/duplicate/existing->modified/existing->no change
 *  \param[in]      session_type    -> will be FG/BG. because based on FG/BG given void*
 *                                       will be different
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RetrieveRecordStatus(
                        void*                   toc_record_info,
                        MDM_CM_RECORD_STATUS*   record_status,
                        MDM_CM_SESSION_TYPE     session_type)
{
    MDM_INT_STATUS          status = MDM_INT_STATUS_OK;
    MDM_DBE_BIND            bind_value[1];
    DBE_BIND_INFO           bind_info = {0};
    MDM_DBE_RETRIVAL_INFO   retrieve_info = {0};
    MDM_TNL_TOC_SCHEMA      dbe_toc_data = {0};
    uint32_t                num_binds       = 1;
    uint32_t                hash_key = 0;
    uint8_t*                tnl_record_info = (uint8_t*)toc_record_info;
    MDM_TNL_TOC_SCHEMA*     toc_schema      = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_RetrieveRecordStatus");
    MDM_LOG_FN_ENTRY();

    do
    {
        memset(record_status,0x00,sizeof(MDM_CM_RECORD_STATUS));

        if(MDM_CM_SESSION_TYPE_TOC == session_type)
        {
            MDM_LOG_INFO1(("TOC  Session: "));
            hash_key = MDM_UtilsGetHash((char*)tnl_record_info);
        }
        else if(MDM_CM_SESSION_TYPE_BG == session_type)
        {
            MDM_LOG_INFO1(("BG Session: "));
            toc_schema = ((MDM_DBE_RETRIVAL_INFO* )toc_record_info)->output_data;
            tnl_record_info = (char*)toc_schema->download_url;
            hash_key = MDM_UtilsGetHash((char*)tnl_record_info);
        }
            if(0 == hash_key)
            {
                MDM_LOG_ERROR(("Generating hash failed:status %d", status));
                break;
            }

            MDM_LOG_INFO1(("hash key %u for url %s",hash_key, tnl_record_info));

            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = hash_key;

            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            status = MDM_DBE_ExecBind(
                        f_tnl_config_params.tnl_toc_db_handle,
                        &bind_info,
                        (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH);
            if(MDM_INT_STATUS_OK == status)
            {
                /* memset the struct. */
                memset(&dbe_toc_data,0x00,sizeof(MDM_TNL_TOC_SCHEMA));

                retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                retrieve_info.output_data   = &dbe_toc_data;

                /* execute a qury to get record if it is present */
                MDM_DBE_Execute(
                         f_tnl_config_params.tnl_dbe_handle,
                         f_tnl_config_params.tnl_toc_db_handle,
                         (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH,
                         &retrieve_info);

                MDM_LOG_INFO1(("dbe_toc_data.download_url %u",dbe_toc_data.download_url));

                /* if url is available, then record is present */
                if(dbe_toc_data.download_url)
                {
                    MDM_LOG_INFO1(("Record is present in TOC"));

                    MDM_LOG_INFO1(("dbe_toc_data.download_url %s record %s",
                                    dbe_toc_data.download_url,
                                    tnl_record_info));
                    if(strcmp((char*)dbe_toc_data.download_url, (char*)tnl_record_info))
                    {
                        *record_status = MDM_CM_RECORD_STATUS_DUPLICATE;

                        MDM_LOG_INFO1(("URL Old:%s new:%s", dbe_toc_data.download_url, tnl_record_info));
                    }
                    else
                    {
                        *record_status = MDM_CM_RECORD_STATUS_NO_CHANGE;
                    }

                    /* free the memory which is allocated in sql callback*/
                    MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                        dbe_toc_data.download_url = NULL;
                }
                else
                {
                    MDM_LOG_INFO1(("New Record : URI:%s",tnl_record_info));
                    *record_status = MDM_CM_RECORD_STATUS_NEW;
                }
            }
        MDM_LOG_INFO1(("Record Status: %d",*record_status));

    }while(false);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsGivenParamMatched
 *****************************************************************************/
 /*!
 *  \brief          For TNL this callback is dummy
 *
 *  \param[in]      user_given_param    -> new setting void* from client
 *  \param[in]      existing_toc_params -> existing void* of CM
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_IsGivenParamMatched(
                        MDM_CM_FILTER_PARAM*        user_given_param,
                        MDM_TOC_COLLECTION_DATA*    existing_toc_params)
{
    uint8_t param_matched = true;

    MDM_DECLARE_FUNCTION("MDM_TNL_IsGivenParamMatched");
    MDM_LOG_FN_ENTRY();

    user_given_param = user_given_param;
    existing_toc_params = existing_toc_params;

    MDM_LOG_FN_EXIT(param_matched);
    return (param_matched);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetUrl
 *****************************************************************************/
 /*!
 *  \brief          This api will extract URL depending on the session type
 *
 *  \param[in]      url_hash_key_info -> this void* will changed based on FG/BG
 *  \param[in]      session_type -> will be FG/BG. because based on FG/BG given void*
 *                                       will be different
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static uint8_t* MDM_TNL_GetUrl(
                        void*               url_hash_key_info,
                        MDM_CM_SESSION_TYPE session_type)
{
    MDM_TNL_TOC_SCHEMA*         toc_schema      = NULL;
    MDM_CONTENT_REF*            content_info;
    uint8_t*                    url             = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_GetUrl");
    MDM_LOG_FN_ENTRY();

    if(NULL != url_hash_key_info)
    {
        if(MDM_CM_SESSION_TYPE_BG == session_type)
        {
            toc_schema = ((MDM_DBE_RETRIVAL_INFO* )url_hash_key_info)->output_data;
            url = toc_schema->download_url;
            MDM_LOG_INFO1(("URL:%s", url));
        }
        else if(MDM_CM_SESSION_TYPE_FG == session_type)
        {
            content_info = (MDM_CONTENT_REF*)url_hash_key_info;
            url = content_info->image_uri;
            MDM_LOG_INFO1(("URL:%s", url));
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (url);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetFileSize
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to get file size.Based on this,
 *                  client will query sqlite and get record and return the size to
 *                  CM
 *
 *  \param[in]      hash_info    -> reference will hold triplet information
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static uint32_t MDM_TNL_GetFileSize(void *toc_record_info, MDM_CM_SESSION_TYPE session_type )
{
    MDM_INT_STATUS          status = MDM_INT_STATUS_OK;
    MDM_DBE_BIND            bind_value[1];
    uint32_t                num_binds       = 1;
    DBE_BIND_INFO           bind_info       = {0};
    MDM_DBE_RETRIVAL_INFO   retrieve_info   = {0};
    MDM_TNL_TOC_SCHEMA      dbe_toc_data    = {0};
    MDM_TNL_TOC_SCHEMA*     toc_data    = {0};
    uint8_t*                urls = NULL;
    uint32_t                hash_key = 0U;
    uint32_t                asset_size = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_GetFileSize");
    MDM_LOG_FN_ENTRY();

    do
    {

        if (MDM_CM_SESSION_TYPE_TOC == session_type)
        {
            urls = (uint8_t *)toc_record_info;
            hash_key = MDM_UtilsGetHash((char*)urls);
            if(0 == hash_key)
            {
                MDM_LOG_ERROR(("Generating hash failed:status %d", status));
                break;
            }

            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = hash_key;

            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            status = MDM_DBE_ExecBind(
                        f_tnl_config_params.tnl_toc_db_handle,
                        &bind_info,
                        (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH);
            if(MDM_INT_STATUS_OK == status)
            {
                retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                retrieve_info.output_data   = &dbe_toc_data;

                status = MDM_DBE_Execute(
                         f_tnl_config_params.tnl_dbe_handle,
                         f_tnl_config_params.tnl_toc_db_handle,
                         (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH,
                         &retrieve_info);

                /* free the memory which is allocated in sql callback*/
                MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                dbe_toc_data.download_url = NULL;

                MDM_LOG_INFO1(("File Size:%u", dbe_toc_data.asset_size));
                asset_size = dbe_toc_data.asset_size;
            }
        }
        else if (MDM_CM_SESSION_TYPE_BG == session_type)
        {
            toc_data = ((MDM_DBE_RETRIVAL_INFO* )toc_record_info)->output_data;
            asset_size = toc_data->asset_size;
        }
    }while(false);

    MDM_LOG_FN_EXIT(status);

    return (asset_size);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetHashKey
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to get hashKey
 *
 *  \param[in]      hash_info    -> this void* will changed based on FG/BG
 *  \param[in]      session_type -> will be FG/BG. because based on FG/BG given void*
 *                                       will be different
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static uint8_t*  MDM_TNL_GetHashKey(
                        void*               hash_info,
                        MDM_CM_SESSION_TYPE session_type)
{
    MDM_DBE_BIND                bind_value[1];
    uint32_t                    num_binds       = 1;
    DBE_BIND_INFO               bind_info = {0};
    MDM_DBE_RETRIVAL_INFO       retrieve_info = {0};
    MDM_TNL_TOC_SCHEMA          dbe_toc_data = {0};
    uint32_t                    hash_key = 0;
    MDM_TNL_TOC_SCHEMA*         toc_schema;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    uint8_t*                    image_url = NULL;
    MDM_CONTENT_REF*            content_info;

    MDM_DECLARE_FUNCTION("MDM_TNL_GetHashKey");
    MDM_LOG_FN_ENTRY();

    if(hash_info)
    {
        memset(f_hash_string, 0x00, sizeof(f_hash_string));

        MDM_LOG_INFO1(("CM Session type %u",session_type));
        if(MDM_CM_SESSION_TYPE_BG == session_type)
        {
            toc_schema = ((MDM_DBE_RETRIVAL_INFO* )hash_info)->output_data;
            image_url = toc_schema->download_url;
        }
        else if(MDM_CM_SESSION_TYPE_TOC == session_type)
        {
            image_url = (uint8_t*)hash_info;
        }
        else if(MDM_CM_SESSION_TYPE_FG == session_type)
        {
            content_info = (MDM_CONTENT_REF*)hash_info;
            image_url = content_info->image_uri;
        }
        else
        {
            MDM_LOG_ERROR(("Invalid Session type 0x%X", session_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            MDM_LOG_INFO1(("URL:%s", image_url));
            hash_key = MDM_UtilsGetHash((char*)image_url);
            if(0 == hash_key)
            {
                MDM_LOG_ERROR(("Generating hash failed"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                MDM_LOG_INFO1(("Hash key %u", hash_key));

                    bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
                    bind_value[0].value.integer = hash_key;

                    bind_info.num_binds = num_binds;
                    bind_info.binds     = bind_value;

                    /* bind image status flag key */
                mdm_status = MDM_DBE_ExecBind(
                                f_tnl_config_params.tnl_toc_db_handle,
                                &bind_info,
                                (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH);
                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                    retrieve_info.output_data   = &dbe_toc_data;

                    MDM_DBE_Execute(
                             f_tnl_config_params.tnl_dbe_handle,
                             f_tnl_config_params.tnl_toc_db_handle,
                             (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH,
                             &retrieve_info);

                    MDM_LOG_INFO1(("row id :%u", dbe_toc_data.unique_row_id));

                    sprintf((char *)f_hash_string,"%d%s%x",
                            dbe_toc_data.unique_row_id % f_tnl_config_params.thumbnail_config.common.max_no_of_directories,URL_SLASH_CHAR,
                            hash_key);

                    MDM_LOG_INFO1(("Hash string %s", f_hash_string));

                    /* free the memory which is allocated in sql callback*/
                    MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                        dbe_toc_data.download_url = NULL;
                }
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (f_hash_string);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RetrieveFileAssets
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to retrieve the file info based on the hash key
 *
 *  \param[in]      hash_info    -> this void* will changed based on FG/BG
 *  \param[in]      session_type -> will be FG/BG. because based on FG/BG given void*
 *                                       will be different
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static void* MDM_TNL_RetrieveFileAssets(
                                    void*               hash_info,
                                    MDM_CM_SESSION_TYPE session_type)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    uint8_t*                    image_url = NULL;
    MDM_CONTENT_REF*            content_info;
    MDM_DBE_BIND                bind_value[1];
    uint32_t                    num_binds       = 1;
    uint32_t                    hash_key = 0;
    DBE_BIND_INFO               bind_info = {0};
    MDM_DBE_RETRIVAL_INFO       retrieve_info = {0};
    MDM_TNL_TOC_SCHEMA          dbe_toc_data = {0};
    MDM_CM_FILE_DETAILS*        tnl_file_details = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_RetrieveFileAssets");
    MDM_LOG_FN_ENTRY();

    if(hash_info)
    {
        memset(f_hash_string, 0x00, sizeof(f_hash_string));

        MDM_LOG_INFO1(("CM Session type %u",session_type));
        if(MDM_CM_SESSION_TYPE_FG == session_type)
        {
            content_info = (MDM_CONTENT_REF*)hash_info;
            image_url = content_info->image_uri;
        }
        else
        {
            MDM_LOG_ERROR(("Invalid Session type 0x%X", session_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            MDM_LOG_INFO1(("URL:%s", image_url));
            hash_key = MDM_UtilsGetHash((char*)image_url);
            if(0 == hash_key)
            {
                MDM_LOG_ERROR(("Generating hash failed"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                MDM_LOG_INFO1(("Hash key %u", hash_key));

                    bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
                    bind_value[0].value.integer = hash_key;

                    bind_info.num_binds = num_binds;
                    bind_info.binds     = bind_value;

                    /* bind image status flag key */
                mdm_status = MDM_DBE_ExecBind(
                                f_tnl_config_params.tnl_toc_db_handle,
                                &bind_info,
                                (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH);
                if(MDM_INT_STATUS_OK == mdm_status)
                {

                    retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                    retrieve_info.output_data   = &dbe_toc_data;

                    MDM_DBE_Execute(
                             f_tnl_config_params.tnl_dbe_handle,
                             f_tnl_config_params.tnl_toc_db_handle,
                             (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH,
                             &retrieve_info);

                    MDM_LOG_INFO1(("row id :%u", dbe_toc_data.unique_row_id));

                    sprintf((char *)f_hash_string,"%d%s%x",
                            dbe_toc_data.unique_row_id % f_tnl_config_params.thumbnail_config.common.max_no_of_directories,URL_SLASH_CHAR,
                            hash_key);

                    f_tnl_file_details.file_size = dbe_toc_data.asset_size;
                    f_tnl_file_details.hash_key = f_hash_string;

                    tnl_file_details = &f_tnl_file_details;

                    MDM_LOG_INFO1(("File Details: Hash string %s file size %u", f_tnl_file_details.hash_key,f_tnl_file_details.file_size));

                    /* free the memory which is allocated in sql callback*/
                    MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                    dbe_toc_data.download_url = NULL;
                }
            }
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (tnl_file_details);

}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateIndexRecordForImageAttributes
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to mark toc record based on
 *                  given params.let say, image donwloaded by CM, then this api
 *                  will be called by CM to update the image sizea,and download
 *                  status into toc.
 *
 *  \param[in]      toc_record_info -> this void* will changed based on FG/BG
 *  \param[in]      image_size      -> if image downloaded it will be non zero. for
 *                                      failure/duplicate case, it will zero
 *  \param[in]      image_status      -> could be downloaded/failure/duplicate
 *  \param[in]      session_type      -> will be FG/BG. because based on FG/BG given void*
 *                                       will be different
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_UpdateIndexRecordForImageAttributes(
                            void*                       toc_record_info,
                            uint32_t                    image_size,
                            MDM_IMAGE_DOWNLOAD_STATUS   image_status,
                            MDM_CM_SESSION_TYPE         session_type)
{
    MDM_INT_STATUS      mdm_status      = MDM_INT_STATUS_OK;
    DBE_BIND_INFO       bind_info= {0};
    MDM_DBE_BIND*       bind_value      = NULL;
    uint32_t            num_bind        = 5;
    uint32_t            hash_key = 0;
    uint32_t            download_time = 0;
    uint32_t            line_changes = 0U;
    uint16_t            query_statement = (uint16_t)MDM_DB_TNL_UPDATE_RECORD;
    uint8_t*            image_uri;
    MDM_TNL_TOC_SCHEMA* toc_schema;
    MDM_CONTENT_REF*    content_info;
    MDM_TNL_TOC_SCHEMA  existing_toc_data = {0};
    MDM_DBE_RETRIVAL_INFO retrieve_info = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateIndexRecordForImageAttributes");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(toc_record_info)
        {
            MDM_LOG_INFO1(("CM Session type %u",session_type));
            if(MDM_CM_SESSION_TYPE_BG == session_type)
            {
                toc_schema = ((MDM_DBE_RETRIVAL_INFO* )toc_record_info)->output_data;
                image_uri = toc_schema->download_url;
                SYSTEMTIME_GetLocalTime(&download_time);
            }
            else if(MDM_CM_SESSION_TYPE_TOC == session_type)
            {
                image_uri = (uint8_t*)toc_record_info;
            }
            else if(MDM_CM_SESSION_TYPE_FG == session_type)
            {
                content_info = (MDM_CONTENT_REF*)toc_record_info;
                MDM_LOG_INFO1(("content_info 0x%X",content_info));
                image_uri = content_info->image_uri;
                SYSTEMTIME_GetLocalTime(&download_time);
            }
            else
            {
                MDM_LOG_ERROR(("Invalid Session type 0x%X", session_type));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            MDM_LOG_INFO1(("image_url %s",image_uri));

            hash_key = MDM_UtilsGetHash((char*)image_uri);
            if(0 == hash_key)
            {
                MDM_LOG_ERROR(("Generating hash failed"));
                break;
            }
            MDM_LOG_INFO1(("URL hash :%d 0x%X", hash_key,hash_key));

            mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_DBE_BIND) * num_bind,
                                (void**)&bind_value);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_DBE_BIND) * num_bind));
            }
            else
            {
                /* assume TNL is in monitoring and all the records are marked as REMOVED.
                 * Now, CM will inform to its client that, this record is present & there is
                 * no change in that record. In this case, this api will just reset REMOVED
                 * status from status flag. In this case, we should retain the download time
                 * Otherwise, download time will be reset as ZERO for that record during monitor case */
                if(MDM_CM_SESSION_TYPE_TOC == session_type)
                {
                    MDM_LOG_INFO1(("inside MDM_CM_SESSION_TYPE_TOC... "));
                    bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
                    bind_value[0].value.integer = hash_key;

                    bind_info.num_binds = 1U;
                    bind_info.binds     = bind_value;

                    /* bind image status flag key */
                    mdm_status = MDM_DBE_ExecBind(
                                    f_tnl_config_params.tnl_toc_db_handle,
                                    &bind_info,
                                    (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH);
                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                        retrieve_info.output_data   = &existing_toc_data;

                        MDM_DBE_Execute(
                                     f_tnl_config_params.tnl_dbe_handle,
                                     f_tnl_config_params.tnl_toc_db_handle,
                                     (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH,
                                     &retrieve_info);

                        /* retain the same download time for the particular record in toc */
                        download_time = existing_toc_data.download_time;

                        /* free the memory which is allocated in sql callback*/
                        MDM_CTRL_FreeMemory(existing_toc_data.download_url);
                        existing_toc_data.download_url = NULL;
                    }
                }

                bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
                bind_value[0].value.integer = image_size;

                bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
                bind_value[1].value.integer = (uint32_t)image_status;

                bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
                bind_value[2].value.integer = 0;

                bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
                bind_value[3].value.integer = download_time;

                bind_value[4].type          = MDM_BIND_TYPE_INTEGER;
                bind_value[4].value.integer = hash_key;

                bind_info.num_binds = num_bind;
                bind_info.binds     = bind_value;

                /* bind image status flag key */
                mdm_status = MDM_DBE_ExecBind(
                            f_tnl_config_params.tnl_toc_db_handle,
                            &bind_info,
                            query_statement);
                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    /* free the allocated memory for bind */
                    MDM_CTRL_FreeMemory(bind_value);
                        bind_value = NULL;

                    /* execute a qury to mark all records as removed for the particular instance */
                    mdm_status = MDM_DBE_Execute(
                                         f_tnl_config_params.tnl_dbe_handle,
                                         f_tnl_config_params.tnl_toc_db_handle,
                                         query_statement,
                                         NULL);

                    if(MDM_CM_SESSION_TYPE_BG == session_type)
                    {
                        MDM_LOG_INFO1(("inside MDM_CM_SESSION_TYPE_BG... "));

                        /* Get the Number of affected Rows */
                        MDM_DBE_GetChangedLinecountExecute(
                                            f_tnl_config_params.tnl_toc_db_handle,
                                            query_statement,
                                            &line_changes);
                        MDM_LOG_INFO1(("Executed MDM_DBE_GetChangedLinecountExecute and line_changes value = %u ", (line_changes)));

                        /* If Failed to Update the Status of the Record, then delete the Row to avoid the repeated Query Issue */
                        if(!line_changes)
                        {
                          /* delete the record based on URL */
                            MDM_LOG_INFO1(("Invoking MDM_TNL_DeleteNonUpdatableRecord for image_uri= %s ", image_uri));
                            MDM_TNL_DeleteNonUpdatableRecord (toc_record_info,image_uri);
                            mdm_status = MDM_INT_STATUS_NON_UPDATABLE_RECORD_DELETED;
                        }
                    } /* session type is BG */
                }
            }
        } /* if TOC_record_info */
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_TNL_FreeTocRecord
 *****************************************************************************/
 /*!
 *  \brief          while downloading asset, CM will request SQL to get record.
 *                  In that case, sql will allocated memory for url and some other
 *                  pointers and fill the information. As CM does not aware of
 *                  toc schema, CM will call client call back to free the allocated
 *                  memory in sql callback once image download completed
 *
 *  \param[in]      retrival_info   -> reference will hold the toc schema
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_FreeTocRecord(
                            void*                   free_data,
                            MDM_CM_FREE_DATA_TYPE   free_data_type)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_TNL_TOC_SCHEMA*     toc_schema;
    MDM_DBE_RETRIVAL_INFO*  retrival_info;
    MDM_CONTENT_REF*        content_details = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_FreeTocRecord");
    MDM_LOG_FN_ENTRY();

    if(free_data)
    {
        if(MDM_CM_FREE_DATA_TYPE_URL == free_data_type)
        {
            retrival_info = free_data;

            toc_schema = retrival_info->output_data;

            if(NULL != toc_schema->download_url)
            {
                MDM_LOG_INFO1(("Url free"));
                MDM_CTRL_FreeMemory(toc_schema->download_url);
                toc_schema->download_url = NULL;
                mdm_status = MDM_INT_STATUS_OK;
            }
        }
        else if(MDM_CM_FREE_DATA_TYPE_FG_DATA == free_data_type)
        {
            content_details = (MDM_CONTENT_REF *)free_data;
            MDM_CTRL_FreeMemory(content_details->image_uri);
            content_details->image_uri = NULL;
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            mdm_status = MDM_INT_STATUS_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_DeleteNonUpdatableRecord
 *****************************************************************************/
 /*!
 *  \brief          Call this API to delete repeated record
 *
 *  \param[in]      toc_record_info   ->
 *  \param[in]      image_uri    -> URI image to be deleted
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_DeleteNonUpdatableRecord (
                                            void*    toc_record_info,
                                            uint8_t*  image_uri)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO   bind_info = {0};
    MDM_DBE_BIND    bind_value[1];
    uint32_t        num_bind        = 1;
    uint16_t        query_statement = (uint16_t)MDM_DB_TNL_DELETE_ROW_BY_DOWNLOAD_URL;

    MDM_DECLARE_FUNCTION("MDM_TNL_DeleteNonUpdatableRecord");
    MDM_LOG_FN_ENTRY();

    bind_value[0].type          = MDM_BIND_TYPE_STRING;
    bind_value[0].value.string  = image_uri;
    bind_value[0].length        = strlen(image_uri);

    MDM_LOG_INFO1(("----> DELETE RECORD of %s\n",image_uri));


    bind_info.num_binds = num_bind;
    bind_info.binds     = bind_value;

        /* bind image status flag key */
    mdm_status = MDM_DBE_ExecBind(
                    f_tnl_config_params.tnl_toc_db_handle,
                    &bind_info,
                    query_statement);


    if(MDM_INT_STATUS_OK == mdm_status)
    {
        /* execute a qury to delete row based on download url */
        mdm_status = MDM_DBE_Execute(
                     f_tnl_config_params.tnl_dbe_handle,
                     f_tnl_config_params.tnl_toc_db_handle,
                     query_statement,
                     NULL);
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_TNL_MarkAllRecordsForDelete
 *****************************************************************************/
 /*!
 *  \brief          CM will call this api to mark all the record as REMOVED before
 *                  going to update. Because some time there could be record
 *                  removal from server side and to identify that,CM will mark
 *                  all the records and those status will be reset as DOWNLOADED/NOT DOWNLOADED
 *                  based on image size.
 *
 *  \param[in]      client_data   -> this will hold the instance
 *  \param[in]      toc_mark_status    -> status for deletion.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_MarkAllRecordsForDelete(
                                            void*               client_data,
                                            MDM_CM_MARK_RECORD  toc_mark_status)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO   bind_info = {0};
    MDM_DBE_BIND    bind_value[1];
    uint32_t        num_bind        = 1;
    uint16_t        query_statement = (uint16_t)MDM_DB_TNL_SET_STATUS_FLAG;
    uint16_t        image_dl_status = (uint16_t)MDM_IMAGE_STATUS_REMOVED;


    MDM_DECLARE_FUNCTION("MDM_TNL_MarkAllRecordsForDelete");
    MDM_LOG_FN_ENTRY();

    /* avoid PC Lint */
    client_data = client_data;

    /* incase CM wants to remove the REMOVE status from all records, then load the proper
     * query statement and value which we have reset in toc record
     */
    if(MDM_CM_RESET_REMOVE == toc_mark_status)
    {
        query_statement = (uint16_t)MDM_DB_TNL_RESET_STATUS_FLAG;
        image_dl_status = ~image_dl_status;
    }

    bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
    bind_value[0].value.integer = image_dl_status;

    bind_info.num_binds = num_bind;
    bind_info.binds     = bind_value;

        /* bind image status flag key */
    mdm_status = MDM_DBE_ExecBind(
                    f_tnl_config_params.tnl_toc_db_handle,
                    &bind_info,
                    query_statement);
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        /* execute a qury to mark all records as removed for the particular instance */
        mdm_status = MDM_DBE_Execute(
                     f_tnl_config_params.tnl_dbe_handle,
                     f_tnl_config_params.tnl_toc_db_handle,
                     query_statement,
                     NULL);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_AddRecord
 *****************************************************************************/
 /*!
 *  \brief          CM will call this api to insert a record into toc file
 *
 *  \param[in]      toc_record_info -> TOC record info like ONID/TSID/SID/URL...
 *  \param[in]      client_data     -> which will have instance incase of Channel logo II way
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_AddRecord(
                                    void*   toc_record_info,
                                    void*   client_data)
{
    MDM_INT_STATUS      mdm_status      = MDM_INT_STATUS_NOT_OK;
    DBE_BIND_INFO       bind_info = {0};
    MDM_DBE_BIND*       bind_value      = NULL;
    uint32_t            num_bind        = MDM_TNL_NUM_OF_BINDS_FOR_ADD_RECORD;
    uint32_t            hash_key = 0;
    uint16_t            query_statement = (uint16_t)MDM_DB_TNL_INSERT;
    uint8_t*            tnl_record_info = (uint8_t*)toc_record_info;

    MDM_DECLARE_FUNCTION("MDM_TNL_AddRecord");
    MDM_LOG_FN_ENTRY();

    client_data = client_data;

    do
    {
        if(NULL == toc_record_info)
        {
            MDM_LOG_ERROR(("Invalid input toc:0x%X",toc_record_info));
            break;
        }

        hash_key = MDM_UtilsGetHash((char*)tnl_record_info);
        if(0 == hash_key)
        {
            MDM_LOG_ERROR(("Generating hash failed:status %d", mdm_status ));
            break;
        }

        if(MDM_INT_STATUS_OK ==  MDM_CTRL_AllocateMemory(
                                                sizeof(MDM_DBE_BIND) * num_bind,
                                                (void**)&bind_value))
        {
            bind_value[0].type          = MDM_BIND_TYPE_STRING;
            bind_value[0].value.string  = (char*)tnl_record_info;
            bind_value[0].length        = strlen((char*)tnl_record_info);

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = hash_key;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = 0;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = (uint32_t)MDM_IMAGE_STATUS_NOT_DOWNLOADED;

            bind_value[4].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[4].value.integer = 0U;

            bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[5].value.integer = 0;

            f_tnl_config_params.unique_row_id++;

            bind_value[6].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[6].value.integer = f_tnl_config_params.unique_row_id;

            bind_info.num_binds = num_bind;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            mdm_status = MDM_DBE_ExecBind(
                        f_tnl_config_params.tnl_toc_db_handle,
                        &bind_info,
                        query_statement);

            /* free the allocated memory for bind */
            MDM_CTRL_FreeMemory(bind_value);
            bind_value = NULL;
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                /* execute a qury to mark all records as removed for the particular instance */
                MDM_DBE_Execute(
                         f_tnl_config_params.tnl_dbe_handle,
                         f_tnl_config_params.tnl_toc_db_handle,
                         query_statement,
                         NULL);

                mdm_status = MDM_INT_STATUS_OK;
            }
        }
        else
        {
            MDM_LOG_FATAL(("malloc failed size:%u",
                            sizeof(MDM_DBE_BIND) * num_bind));
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateRecordInIndexFile
 *****************************************************************************/
 /*!
 *  \brief          CM will call this api to to update the existing record incase
 *                  of URL change. Because we may encounter URL change during
 *                  monitor time.
 *
 *  \param[in]      toc_record_info -> TOC record info which will have new url information
 *  \param[in]      session_type      -> will be FG/BG. because based on FG/BG given void*
 *                                       will be different
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_UpdateRecordInIndexFile(
                            void*               toc_record_info,
                            MDM_CM_SESSION_TYPE    session_type)
{
    MDM_INT_STATUS      mdm_status      = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateRecordInIndexFile");
    MDM_LOG_FN_ENTRY();

    session_type = session_type;

    if(f_tnl_config_params.storage_state == MDM_STORAGE_STATE_SUSPEND)
    {
        MDM_LOG_ERROR(("HDD is suspended, avoid HDD read/write"));
    }
    else
    {
        /* Add the entry as new record */
        MDM_TNL_AddRecord(
                            toc_record_info,
                            NULL);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateRecordInCfgFile
 *****************************************************************************/
 /*!
 *  \brief          This api used to do manipulation on config.db like
 *                  insert/remove/update the config record
 *
 *                  MDM_CM_ACTION_TYPE_ADD     -> it will insert new record
 *                  MDM_CM_ACTION_TYPE_REMOVE  -> it will remove the existing record
 *                  MDM_CM_ACTION_TYPE_UPDATE  -> it will update the existing record like
 *                                              once image collection completed, then
 *                                             it will update the collection status on cfg
 *
 *  \param[in]      cfg_schema      -> refernce will hold the config.db information
 *  \param[in]      no_of_schema    -> no of records are present inside the reference
 *  \param[in]      update_type     -> MDM_CM_ACTION_TYPE_ADD/REMOVE/UPDATE
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_UpdateRecordInCfgFile(
                                MDM_TNL_CFG_SCHEMA* cfg_schema,
                                uint32_t            no_of_schema,
                                MDM_CM_ACTION_TYPE  update_type)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO       bind_info;
    MDM_DBE_BIND*       bind_value  = NULL;
    uint32_t            num_bind    = 7;

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateRecordInCfgFile");
    MDM_LOG_FN_ENTRY();

    no_of_schema = no_of_schema;

    if(MDM_CM_ACTION_TYPE_ADD == update_type)
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_DBE_BIND) * num_bind,
                                (void**)&bind_value);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = cfg_schema->schema_version;

            bind_value[1].type          = MDM_BIND_TYPE_STRING;
            bind_value[1].value.string  = (char*)cfg_schema->region_id;
            bind_value[1].length        = strlen((char*)cfg_schema->region_id);

            bind_value[2].type          = MDM_BIND_TYPE_STRING;
            bind_value[2].value.string  = (char*)cfg_schema->catalogue_id;
            bind_value[2].length        = strlen((char*)cfg_schema->catalogue_id);


            bind_value[3].type          = MDM_BIND_TYPE_STRING;
            bind_value[3].value.string  = (char*)cfg_schema->bouquet_id;
            bind_value[3].length        = strlen((char*)cfg_schema->bouquet_id);

            bind_value[4].type          = MDM_BIND_TYPE_STRING;
            bind_value[4].value.string  = (char*)cfg_schema->version;
            bind_value[4].length        = strlen((char*)cfg_schema->version);

            bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[5].value.integer = cfg_schema->download_status;

            bind_value[6].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[6].value.integer = (uint32_t)cfg_schema->toc_version;

            bind_info.num_binds = num_bind;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            mdm_status = MDM_DBE_ExecBind(
                            f_tnl_config_params.tnl_cfg_db_handle,
                            &bind_info,
                            (uint16_t)MDM_DB_TNL_CFG_INSERT);

            /* free the allocated memory for bind */
            MDM_CTRL_FreeMemory(bind_value);
            bind_value = NULL;
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                /* execute a qury to mark all records as removed for the particular instance */
                MDM_DBE_Execute(
                         f_tnl_config_params.tnl_dbe_handle,
                         f_tnl_config_params.tnl_cfg_db_handle,
                         (uint16_t)MDM_DB_TNL_CFG_INSERT,
                         NULL);
            }
        }
        else
        {
            MDM_LOG_ERROR(("malloc failed size:%u", sizeof(MDM_DBE_BIND) * num_bind));
        }
    }
    else if(MDM_CM_ACTION_TYPE_UPDATE == update_type)
    {
        num_bind = 7;
        mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_DBE_BIND) * num_bind,
                                (void**)&bind_value);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = cfg_schema->schema_version;

            bind_value[1].type          = MDM_BIND_TYPE_STRING;
            bind_value[1].value.string  = (char*)cfg_schema->region_id;
            bind_value[1].length        = strlen((char*)cfg_schema->region_id);

            bind_value[2].type          = MDM_BIND_TYPE_STRING;
            bind_value[2].value.string  = (char*)cfg_schema->catalogue_id;
            bind_value[2].length        = strlen((char*)cfg_schema->catalogue_id);


            bind_value[3].type          = MDM_BIND_TYPE_STRING;
            bind_value[3].value.string  = (char*)cfg_schema->bouquet_id;
            bind_value[3].length        = strlen((char*)cfg_schema->bouquet_id);

            bind_value[4].type          = MDM_BIND_TYPE_STRING;
            bind_value[4].value.string  = (char*)cfg_schema->version;
            bind_value[4].length        = strlen((char*)cfg_schema->version);

            bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[5].value.integer = cfg_schema->download_status;

            bind_value[6].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[6].value.integer = (uint32_t)cfg_schema->toc_version;

            bind_info.num_binds = num_bind;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            mdm_status = MDM_DBE_ExecBind(
                            f_tnl_config_params.tnl_cfg_db_handle,
                            &bind_info,
                            (uint16_t)MDM_DB_TNL_CFG_UPDATE);

            /* free the allocated memory for bind */
            MDM_CTRL_FreeMemory(bind_value);
            bind_value = NULL;
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                /* execute a qury to mark all records as removed for the particular instance */
                MDM_DBE_Execute(
                         f_tnl_config_params.tnl_dbe_handle,
                         f_tnl_config_params.tnl_cfg_db_handle,
                         (uint16_t)MDM_DB_TNL_CFG_UPDATE,
                         NULL);
            }
        }
        else
        {
            MDM_LOG_ERROR(("malloc failed size:%u", sizeof(MDM_DBE_BIND) * num_bind));
        }
    }
    else if(MDM_CM_ACTION_TYPE_REMOVE == update_type)
    {
        /* execute a query to delete record */
        mdm_status = MDM_DBE_Execute(
                                 f_tnl_config_params.tnl_dbe_handle,
                                 f_tnl_config_params.tnl_cfg_db_handle,
                                 (uint16_t)MDM_DB_TNL_CFG_DELETE_DB,
                                 NULL);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateIndexConfigParams
 *****************************************************************************/
 /*!
 *  \brief          This api used to do manipulation the index file parameters for
 *                  chunk retrieval
 *
 *  \param[out]     chunk_acq_complete_status - chunk completion status
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_UpdateIndexConfigParams( MDM_CM_SESSION_HANDLE session_handle,  bool* chunk_acq_complete_status)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateIndexConfigParams");
    MDM_LOG_FN_ENTRY();

    session_handle = session_handle; /* To Avoid Warning. This parameter is introduced for VOD client */
    if (MDM_IS_FLAG_SET(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_CHUNK))
    {
        *chunk_acq_complete_status = true;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetNextRecord
 *****************************************************************************/
 /*!
 *  \brief          Retrieves the next record from the media list file
 *                  stored in HDD
 *
 *  \param[in]      chunk_acq_complete_status - chunk completion status
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static void* MDM_TNL_GetNextRecord(void)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    void*               url_data = NULL;
    uint8_t             temp_url_ptr[MDM_TNL_STROAGE_URL_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_GetNextRecord");
    MDM_LOG_FN_ENTRY();

    if(!f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle)
    {
        sprintf((char*)temp_url_ptr,
                        "%s://%s%s%s",
                       f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                       MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                       MDM_TNL_MEDIA_LIST_NAME);

        mdm_status = MDM_SE_Open(
                            (UBYTE *)temp_url_ptr,
                            (UBYTE *)"r",
                            &f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to open %s",temp_url_ptr));
            f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle = 0U;
        }
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        mdm_status = MDM_TNL_RetrieveAssetUrl(
                    f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Retrieving record from HDD failed"));
        }
        else
        {
            MDM_LOG_INFO1(("url_info %d",f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer));
            url_data = f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer;
            MDM_LOG_INFO1(("url_data 0x%X",url_data));
        }

        if ( MDM_INT_STATUS_OK != mdm_status || (NULL == url_data))
        {
            MDM_SE_Close(f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to close"));
            }
            f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle = 0;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (url_data);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsIndexFileVersionChanged
 *****************************************************************************/
 /*!
 *  \brief          For TNL, this is a dummy callback for version change
 *
 *  \param[in]      file_name - version file change
 *  \param[out]     version_changed - always returns true
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_IsIndexFileVersionChanged(
                                                    uint8_t*    file_name,
                                                    uint8_t*    version_changed)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_IsIndexFileVersionChanged");
    MDM_LOG_FN_ENTRY();

    file_name = file_name;

    *version_changed = true;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ReadFile
 *****************************************************************************/
 /*!
 *  \brief          Reads the chunk of the URL data from the media list file
 *                  stored in the storage media
 *
 *  \param[in]      None
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ReadFile(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_ReadFile");
    MDM_LOG_FN_ENTRY();

    /* memory allocated with +1 for the null byte, required for URL delimiter */
    memset(f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer,
            0x00,
            f_tnl_config_params.thumbnail_config.index_config.max_buffer_size + 1);

   MDM_LOG_INFO1(("max_chunk_bytes %u media_file_size %u iterLoc %u",
        f_tnl_config_params.thumbnail_config.index_config.max_buffer_size,
        f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB,
        f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc));

    if(f_tnl_config_params.thumbnail_config.index_config.max_buffer_size >
        ((f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB -
        (f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc))))
    {
        f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead =
            (f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB -
             f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc);
    }
    else
    {
        f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead =
           f_tnl_config_params.thumbnail_config.index_config.max_buffer_size;
    }

    f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc =
        (f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc +
         f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead);

    f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_next = NULL;


    MDM_LOG_INFO1(("media_handle %u, chunkRead %d, max_chunk_range %d, FileReadComplete %d, iterloc %d",
                            f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle,
                            f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead,
                            f_tnl_config_params.thumbnail_config.index_config.max_buffer_size,
                            f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete,
                            f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc));

    if(MDM_INT_STATUS_OK != (mdm_status = MDM_SE_Read(
                            f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle,
                            f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer,
                            f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead)))
    {
        MDM_LOG_FATAL(("read failed, mdm_status %d", mdm_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/* Masking the PClint as the variables are used for debug */
/*lint -save -e550 */
/*****************************************************************************
 *  Function Name : MDM_TNL_RetrieveAssetUrl
 *****************************************************************************/
 /*!
 *  \brief          Retrieves the URL from the storage media.
 *                  This function reads the chunk(configurd per project) of data
 *                  from the media list file and stores in a buffer. As and when CM
 *                  requests for the URL, this function reads from the buffer and provides
 *                  the data. Once the chunk read is over, the next chunk is read
 *                  and so on it contines till all the chunks are read
 *
 *  \param[out]      url_data - url data
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RetrieveAssetUrl(uint8_t* url_data)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_OK;
    uint32_t        remaining_bytes = 0;
    uint32_t        req_buffer_len  = 0,
                    delimeter_len   = 0;
    uint32_t        loop_index      = 0;
    char            *result         = NULL,
                    *current_ptr    = NULL,
                    *url_ptr        = NULL;
    bool            url_found = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_RetrieveAssetUrl");
    MDM_LOG_FN_ENTRY();

    do
    {
        delimeter_len = strlen(URL_DELIMETER);

        MDM_LOG_INFO1(("Read complet %u iterLoc %u media_file_size %u",
            f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete,
            f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc,
            f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB));

        if(f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete &&
            (f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc == f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB))
        {
            url_data = NULL;

            MDM_CTRL_FreeMemory(f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);
            f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer = NULL;

            MDM_SE_Seek(OFS_SEEK_SET,0,f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);
            MDM_LOG_INFO1(("file read completed url_data NULL"));
            f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete =0;
            f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc=0;
            f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead=0;

            break; /* all urls are read */
        }

        /* Read a chunk of data from the media list file stored on HDD */
        if (f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file)
        {
            MDM_LOG_INFO1(("Read from file"));

            if(MDM_INT_STATUS_OK != (mdm_status = MDM_TNL_ReadFile()))
            {
                MDM_LOG_ERROR(("failed to read file"));
                break;
            }
            f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file= false;
        }
        memset(
                url_data,
                0x00,
                ((f_tnl_config_params.media_url_data.asset_dwld_data.max_url_length + 1) *
                   (TNL_URL_RETRIEVAL_AT_TIME)));


        MDM_LOG_INFO1(("max_index_file request %u",
                 TNL_URL_RETRIEVAL_AT_TIME));

        /* Extract the URL form the chunk of data retrieved from the mdedia list file */
        for(loop_index = 0; loop_index < TNL_URL_RETRIEVAL_AT_TIME; loop_index++)
        {
            current_ptr = (char*)(f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_next ? f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_next : f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer);
            result      = strstr(current_ptr, URL_DELIMETER);
            url_ptr     = (char*)url_data;

            MDM_LOG_INFO1(("current_ptr %u result %u url_ptr %u",
                 current_ptr,
                 result,
                 url_ptr));

            if(result == NULL)  /* incase of buffer ends, with partial delimeter / without delimeter */
            {
                f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file  = true;
                remaining_bytes = ((unsigned int)f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer +
                    f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead) - (unsigned int)current_ptr;

                if(f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc ==
                    f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB) /* lask chunk of the file, don't go back */
                {
                    f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete = 1;

                    if(remaining_bytes)
                    {
                        if(remaining_bytes > f_tnl_config_params.media_url_data.asset_dwld_data.max_url_length)
                        {
                            MDM_LOG_FATAL(("suspicious !!!!!!! - remaining_bytes %d, max_url_length %d",
                                                remaining_bytes,
                                                f_tnl_config_params.media_url_data.asset_dwld_data.max_url_length));
                        }
                        memcpy(url_ptr, current_ptr, remaining_bytes);
                        url_ptr[remaining_bytes] = 0;
                        url_found = true;

                        MDM_LOG_INFO1(("remaining_bytes %d, result %s", remaining_bytes, url_ptr));
                    }
                    MDM_SE_Seek(OFS_SEEK_SET, 0,f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);

                    break;
                }
                else
                {
                    /* seek backwards */
                    if(remaining_bytes)
                    {
                        f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc =
                            f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc - remaining_bytes;

                        MDM_SE_Seek(OFS_SEEK_SET, 0,f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);

                        MDM_SE_Seek(OFS_SEEK_SET, f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc,f_tnl_config_params.media_url_data.asset_dwld_data.media_list_file_handle);

                        if(MDM_INT_STATUS_OK != (mdm_status =  MDM_TNL_ReadFile())) /* again read from the file to fill all url buffers */
                        {
                            MDM_LOG_ERROR(("failed to read file"));

                            /* Reset the data */
                            f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete =0;
                            f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc=0;
                            f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead=0;
                            break;
                        }
                        f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file = false;
                        --loop_index; /* don't leave any slot as free */
                        continue;
                    }
                    else
                    {
                        MDM_LOG_ERROR(("00000000000 bytes"));
                    }
                }
                break;
            }
            else
            {
                req_buffer_len = (unsigned int)result - (unsigned int)current_ptr;

                if(req_buffer_len > f_tnl_config_params.media_url_data.asset_dwld_data.max_url_length)
                {
                    MDM_LOG_FATAL(("suspicious !!!!!!! - req_buffer_len %d, max_url_length %d",
                                        req_buffer_len,
                                        f_tnl_config_params.media_url_data.asset_dwld_data.max_url_length));
                }
                memcpy(url_ptr, current_ptr, req_buffer_len);
                url_ptr[req_buffer_len] = 0;

                url_found = true;

                MDM_LOG_INFO1(("req_buffer_len %d, result %s", req_buffer_len, url_ptr));

                MDM_LOG_INFO1(("limit %d, buffer %u chunk read %u ",
                    ((unsigned int)current_ptr + req_buffer_len + delimeter_len),
                    (unsigned int)f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer,
                    f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead));

                if(((unsigned int)current_ptr + req_buffer_len + delimeter_len) >= \
                        ((unsigned int)f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer + f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead))
                {
                    if(f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc == f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB)
                    {
                        f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file   = true;
                        f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete    = 1;
                        break;
                    }
                    MDM_LOG_INFO1(("buffer read completed, read from file"));

                    /* buffer ends, exactly with the delimeter, hence break it or continue to read from file */
                    if(MDM_INT_STATUS_OK != (mdm_status =  MDM_TNL_ReadFile())) /* again read from the file to fill all url buffers */
                    {
                        MDM_LOG_ERROR(("failed to read file"));

                        /* Reset the data */
                        f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete =0;
                        f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc=0;
                        f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead=0;
                        break;
                    }
                    f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file = false;
                }
                else
                {
                    MDM_LOG_INFO1(("point to next token"));
                    /* skip delimeter and point to nexr token */
                    f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_next =
                                        (uint8_t*)((uintptr_t)current_ptr + req_buffer_len + delimeter_len);
                }
            }
        }
        break;
    }while(false);

    MDM_LOG_INFO1(("mdm_status 0x%X url_found %u",mdm_status,url_found));

    if((MDM_INT_STATUS_OK == mdm_status) && (url_found))
    {
        MDM_LOG_INFO1(("url_data %s",url_data));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/*lint -restore */

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleCachingCompletedNotification
 *****************************************************************************/
 /*!
 *  \brief          This api will be called once all image caching over. Then
 *                  it will check, whether configure % images are downloaded or not
 *                  if downloaded, it will register timer for update
 *                  if not downloaded, it will register timer for image retry
 *
 *  \param[in]      payload      -> refernce will hold saession handle, total image count
 *                                  and no of images failure count
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_HandleCachingCompletedNotification(
                            MDM_CM_IMG_DL_COMPLETED* payload)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    MDM_TNL_ALARM*              alarm_handle    = NULL;
    MDM_TIMER_EVENTS            timer_events    = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    uint32_t                    timeout         =  f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout;
    bool                        spin_down       = true;
    bool                        is_timer_for_source = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleCachingCompletedNotification");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(f_tnl_config_params.storage_state == MDM_STORAGE_STATE_SUSPEND)
        {
            MDM_LOG_INFO1(("HDD is suspended, avoid HDD read/write"));
            break;
        }

        MDM_LOG_INFO1(("Total Rows:%u Completed_Rows:%u", payload->total_image_cnt, payload->downloaded_image_cnt));

        /* Check for percentage calculation with mdm.cfg value */
        if( ( (payload->total_image_cnt *
                    f_tnl_config_params.thumbnail_config.index_config.retry_percentage_value) / 100) > payload->downloaded_image_cnt)
        {
            MDM_LOG_INFO1(("Morethan %d percentage  Asset Failed to Download",
                                f_tnl_config_params.thumbnail_config.index_config.retry_percentage_value));

            if(f_tnl_config_params.image_retry_cnt)
            {
                --f_tnl_config_params.image_retry_cnt;

                timeout         = f_tnl_config_params.thumbnail_config.index_config.index_error_timeout;
                timer_events    = MDM_TIMER_EVENTS_RETRY_IMAGES;

                MDM_LOG_INFO1(("Img Retry started"));
            }
            else
            {
                 f_tnl_config_params.image_retry_cnt = f_tnl_config_params.thumbnail_config.common.max_num_of_retry;
                MDM_LOG_INFO1(("Retry is Over"));
            }
        }

        MDM_CTRL_AllocateMemory(
                        sizeof(MDM_TNL_ALARM),
                        (void**)&alarm_handle);

        f_tnl_config_params.alarm_payload.client_type      = MDM_GET_CLIENT_TYPE(payload->session_handle);
        f_tnl_config_params.alarm_payload.client_user_tag  = (uint32_t)alarm_handle;

        alarm_handle->evt_msg           = (uint32_t)timer_events;
        alarm_handle->session_handle    = payload->session_handle;

        /* if the total image count & downloaded image count is zero, then this msg
         * sent by CM to handle Ethernet removal. In this case, TNL should register
         * least time for ethernet retry. It should not go for update timer. */
        if( (0U == payload->total_image_cnt) &&
            (0U == payload->downloaded_image_cnt))
        {
            timeout = MDM_MAX_SOURCE_INACTIVE_RETRY_TIMER_VALUE;
            MDM_LOG_INFO1(("Set timer for Ethernet retry not for update"));

            /* cancel the previous alarm. Otherwise We will get two callbacks
             * that will lead more problems */
            if(f_tnl_config_params.alarm_handle)
            {
                SYSTEMALARM_Cancel(f_tnl_config_params.alarm_handle);
            }

            is_timer_for_source = true;
        }

        f_tnl_config_params.alarm_handle = 0;

        /* destroy the CM session handle for TNL to avoid rescue timer callback from CM */
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

        f_tnl_int_progress_details.is_caching_inprogress = false;

        /* Set Timeout, to initiate Housekeeping/retry mode. */
#ifdef ENABLE_LP64_SUPPORT
        mdm_status = MDM_Alarmset(
                            timeout,
                            (uintptr_t)&f_tnl_config_params.alarm_payload,
                            &f_tnl_config_params.alarm_handle,
                            (SYSTEMALARM_Callback)MDM_AlarmCallback);

#else
        mdm_status = MDM_Alarmset(
                            timeout,
                            (uint32_t)&f_tnl_config_params.alarm_payload,
                            &f_tnl_config_params.alarm_handle,
                            (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */

        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Set alaram for Housekeeping Mode "));
        }

        /* call this api to update the collection status info cfg */
        if(MDM_TIMER_EVENTS_CHECK_FOR_UPDATES == timer_events)
        {
           /* let say, during fresh box, MDM will be building TOC. in this case if we remove
            * ethernet we should not  mark download_status as true. Because this variable
            * will allow client for fast navigation. In this case, MDM really did not cache anything.
            * so comparing this variable & retaining the same value of download_status */
            if(!is_timer_for_source)
            {
                f_tnl_config_params.tnl_cg_schema.download_status   = true;
                f_tnl_downloaded_details.download_status         = MDM_TNL_DOWNLOAD_STATUS_COMPLETED;
                f_tnl_downloaded_details.total_image_count          = payload->total_image_cnt;
                f_tnl_downloaded_details.success_count              = payload->downloaded_image_cnt;
                f_tnl_downloaded_details.failure_count              = payload->total_image_cnt - payload->downloaded_image_cnt;
                SYSTEMTIME_GetLocalTime(&f_tnl_downloaded_details.last_download_time);
                SYSTEMTIME_GetLocalTime(&f_tnl_downloaded_details.download_start_time);
                /* check download time is valid or not. Because by default SYSTEMTIME api is returning 1970. This will mislead the
                     meaning of download start time */
                if(f_tnl_downloaded_details.download_start_time)
                {
                  /* On Diag it update when will be next Caching cycle will Kick -off*/
                  SYSTEMTIME_AddSeconds(&f_tnl_downloaded_details.download_start_time,(timeout/1000));
                }
            }

            mdm_status = MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.tnl_cg_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);

            /* Once the caching activity is completed, request HDD for Spin down */
            MDM_SE_ChangeStorageStatus(spin_down);

            f_tnl_int_progress_details.tnl_is_storage_spinned_down = true;

            MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_UNDEF);
            MDM_CLIENT_Common_StartPendingCollection( );
        }
        else
        {
            MDM_LOG_INFO1(("No records in CFG"));
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ActionAlarmHandler
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever we got response from timer
 *                  Timer trigger for both things like DATA ERROR ,IMAGE RETRY/ TOC & IMAGE UPDATE
 *
 *  \param[in]      payload -> which will have information like for what purpose
 *                              it got triggered like UPDATE/RETRY
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ActionAlarmHandler(MDM_PL_EV_ALARM *payload)
{
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_OK;
    MDM_TNL_ALARM*                  pl_alarm = NULL;
    bool                            spin_down = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_ActionAlarmHandler");
    MDM_LOG_FN_ENTRY();


    if(f_tnl_config_params.alarm_handle != payload->handle)
    {
        MDM_LOG_ERROR(("Alarm Handle is not matched TNL:%u Timer:%u",
                f_tnl_config_params.alarm_handle,
                payload->handle));
    }
    else if(SYSTEMALARM_HANDLE_ILLEGAL != payload->handle)
    {
        f_tnl_config_params.alarm_handle = 0;

        pl_alarm = (MDM_TNL_ALARM *) payload->user_tag;

        if(NULL != pl_alarm)
        {
            switch(pl_alarm->evt_msg)
            {
                case MDM_TIMER_EVENTS_CHECK_FOR_CATALOGUE_DATA_ERROR:
                {
                    MDM_LOG_INFO1(("MDM_TIMER_EVENTS_CHECK_FOR_CATALOGUE_DATA_ERROR - Request for catalogue Id"));
                    mdm_status = MDM_TNL_RequestCatalogeId();
                }
                break;

                case MDM_TIMER_EVENTS_CHECK_FOR_OOB_DATA_ERROR:
                {
                    MDM_LOG_INFO1(("MDM_TIMER_EVENTS_CHECK_FOR_OOB_DATA_ERROR - Request for OOB media path"));
                    mdm_status = MDM_TNL_RequestOOBMediaPath();
                }
                break;

                case MDM_TIMER_EVENTS_FOR_RANDOM_SERVER:
                {
                    MDM_LOG_INFO1(("MDM_TIMER_EVENTS_FOR_RANDOM_SERVER - handle Alaram for random server bootup"));
                    mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
                }
                break;

                case MDM_TIMER_EVENTS_RETRY_IMAGES:
                {
                    MDM_LOG_INFO1(("MDM_TIMER_EVENTS_RETRY_IMAGES - handle alarm for image Retry"));
                    mdm_status = MDM_CM_StartDownload(
                                                pl_alarm->session_handle,
                                                MDM_CM_DOWNLOAD_TYPE_IMAGES);
                }
                break;

                case MDM_TIMER_EVENTS_CHECK_FOR_UPDATES:
                {
                    MDM_LOG_INFO1(("Alarm for update expired"));

                    if(f_tnl_int_progress_details.tnl_is_storage_spinned_down)
                    {
                        /* request HDD for Spin up */
                        MDM_SE_ChangeStorageStatus(spin_down);

                        f_tnl_int_progress_details.tnl_is_storage_spinned_down = false;
                    }

                    if (MDM_STORAGE_STATE_ON != f_tnl_config_params.storage_state)
                    {
                        f_mdm_tnl_metadata_state = MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_UPDATES;
                    }
                    else
                    {
                        MDM_TNL_HandleUpdates();
                    }
                    f_tnl_int_progress_details.tnl_num_url_retrieval_value = f_tnl_config_params.thumbnail_config.common.max_toc_update_req_cnt;
                }
                break;

                default:
                {
                    MDM_LOG_INFO1(("Alaram for invalid msg:%u", pl_alarm->evt_msg));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
                break;
            }

            MDM_CTRL_FreeMemory(pl_alarm);
            pl_alarm = NULL;
        }
        else
        {
            MDM_LOG_WARN(("NULL pointer received from timer"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleUpdates
 *****************************************************************************/
 /*!
 *  \brief          This function will handle updates depending on the catalogue id availability
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  true  - if image collecton completed
 *                  false - if image collecton not completed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_HandleUpdates(void)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CLIENT_PENDING_LIST * pending_list    = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleUpdates");
    MDM_LOG_FN_ENTRY();

    /* check, whether any other feature is runing or not. if not runing, TNL can take path
     * and do TNL collection. Otherwise, TNL should be kept in pending list */
    if( (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_TNL) &&
        (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_UNDEF))
    {
        if(MDM_CLIENT_Common_IsPresentInPendingList(MDM_CM_CLIENT_TYPE_TNL) == false)
        {
            MDM_CTRL_AllocateMemory(
                                sizeof(MDM_CLIENT_PENDING_LIST),
                                (void**)&pending_list);
            if(NULL != pending_list)
            {
                pending_list->client_type   = MDM_CM_CLIENT_TYPE_TNL;
                pending_list->user_tag      = 0U;
                MDM_CLIENT_Common_AddToPendingList(pending_list);
            }
        }
        MDM_LOG_INFO1(("%u feature is already going on. So TNL kept in pending list", MDM_CM_GetCurrentClientType( )));
    }
    else
    {
        /* mark current feature as TNL. so that, TNL will get change to work as first priority */
        MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_TNL);
        mdm_status = MDM_INT_STATUS_OK;
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        if(MDM_INVALID_CATALOGUE_ID == f_tnl_config_params.tnl_cg_schema.catalogue_id[0])
        {
            MDM_LOG_INFO1(("Update: Request for catalogue id"));
            mdm_status = MDM_TNL_RequestCatalogeId();
        }
        else
        {
            MDM_LOG_INFO1(("Update: Request for OOB media path"));
            mdm_status = MDM_TNL_RequestOOBMediaPath();
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsDataCollected
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever application want to know
 *                  image collection completed or not. if image collection completed
 *                  then, they may do fast naviation.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  true  - if image collecton completed
 *                  false - if image collecton not completed
 *****************************************************************************/
bool MDM_TNL_IsDataCollected(void)
{
     bool tnl_collection_status = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_IsDataCollected");
    MDM_LOG_FN_ENTRY();

    tnl_collection_status = f_tnl_config_params.tnl_cg_schema.download_status;

    MDM_LOG_INFO1(("tnl_collection_status:%d",tnl_collection_status));
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);

    return (tnl_collection_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateUserImageRequestInfo
 *****************************************************************************/
 /*!
 *  \brief          This function will update the correspoding position of user
 *                  requested info with given data_ptr. if all requested information filled,
 *                  then inform the client by calling registered listrener.
 *
 *  \param[in]      session_handle  - session handle of OnDemand *
 *  \param[in]      req_info        - referrence which will hold all user requested info.
 *  \param[in]      data_ptr        - if it is NULL, asset download failed. else success
 *  \param[in]      image_size      - size of downloaded image
 *  \param[in]      ip_ref_index    - for this index only we got response
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_UpdateUserImageRequestInfo(
                                uint32_t                    session_handle,
                                MDM_REQUEST_ASSET_INFO *    req_info,
                                uint8_t *                   data_ptr,
                                uint8_t *                   unaligned_data_ptr,
                                uint32_t                    image_size,
                                uint32_t                    ip_ref_index)
{
    API_MDM_PL_DATA_ACQUIRED        payload_data_acquired;
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_OK;
    MDM_CONTENT_REF*                content_details = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateUserImageRequestInfo");
    MDM_LOG_FN_ENTRY();


    do
    {
        if((NULL == req_info->data_payload) ||
            (NULL == req_info->locator_details) ||
            (0U   == req_info->num_locator) || (req_info->req_complete >= req_info->num_locator))
        {
            MDM_LOG_INFO1(("Request Info is NULL, Request has been destroyed by client - 0x%X, 0x%X, %d %d",
                                    req_info->data_payload,
                                    req_info->locator_details,
                                    req_info->req_complete,
                                    req_info->num_locator));
            break;
        }

        req_info->data_payload[req_info->req_complete].locator_details.locator_type =
                                                                        req_info->locator_type;

        content_details = (MDM_CONTENT_REF *)req_info->locator_details[ip_ref_index];

        if (API_MDM_LOC_TYPE_CONTENT_IDENTIFIER == req_info->locator_type)
        {
            strncpy(
                (char*)req_info->data_payload[req_info->req_complete].locator_details.type.content.content_id,
                (char*)content_details->content_identifier,
                MDM_MAX_PROGRAM_ID_SIZE);
        }

        MDM_LOG_INFO1(("Image acquired for content:%u",content_details->content_identifier));


        if (NULL != data_ptr)
        {
            req_info->data_payload[req_info->req_complete].data = data_ptr;
            content_details->unaligned_data = unaligned_data_ptr;
            MDM_LOG_INFO1(("data -unaligned 0x%X, 0x%X,ip_ref_index:%d content_details:0x%x ",
                               unaligned_data_ptr,content_details->unaligned_data,ip_ref_index,content_details));

        }
        else
        {
            MDM_LOG_INFO1(("No Image present for OnDemand"));
            content_details->unaligned_data = NULL;
        }

        req_info->data_payload[req_info->req_complete].size = image_size;

        req_info->req_complete += 1;

        MDM_LOG_INFO1(("Image acquired size:%u",image_size));

        MDM_LOG_INFO1(("Images acquired %u total image %u",req_info->req_complete,req_info->num_locator));


        if (NULL == data_ptr)
        {
            req_info->data_unavailable = req_info->data_unavailable + 1;
        }

        if (1 == req_info->num_locator && NULL == data_ptr)
        {
            payload_data_acquired.data_info = req_info->data_payload;
            payload_data_acquired.num_locators = (uint16_t)req_info->num_locator;
            req_info->listener(req_info->user_context,
                          session_handle,
                          API_MDM_EVENT_DATA_UNAVAILABLE,
                          &payload_data_acquired);
        }
        else if (req_info->num_locator == req_info->req_complete)
        {
            payload_data_acquired.data_info = req_info->data_payload;
            payload_data_acquired.num_locators = (uint16_t)req_info->num_locator;

            if(req_info->data_unavailable == req_info->num_locator)
            {
                MDM_LOG_INFO1(("callback initiated for API_MDM_EVENT_DATA_UNAVAILABLE"));

                /* Initiate the listener */
                req_info->listener(req_info->user_context,
                                  session_handle,
                                  API_MDM_EVENT_DATA_UNAVAILABLE,
                                  &payload_data_acquired);
            }
            else
            {
                MDM_LOG_INFO1(("callback initiated for API_MDM_EVENT_DATA_AVAILABLE"));

                req_info->listener(req_info->user_context,
                                  session_handle,
                                  API_MDM_EVENT_DATA_AVAILABLE,
                                  &payload_data_acquired);
            }
        }
    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetContentBasedOnType
 *****************************************************************************/
 /*!
 *  \brief          This function used to get the required based on the req type specified.
 *                  The inpt data and the output data  depends on the type on content requested for.
 *
 *  \param[in]      output_data  ->  the data requested for the specified type
 *  \param[in]      input_data   ->  the required data to extract requested content
 *  \param[in]      session_type ->  for future use
 *  \param[in]      input_data   ->  specifies the type for which data is requested for.
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_GetContentBasedOnType(void ** output_data,
                                                    void * input_data,
                                                    MDM_CM_CONTENT_TYPE req_type,
                                                    uint32_t session_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_CONTENT_REF*            content_details = NULL;
    MDM_CM_CONTENT_TYPE_UNALIGN_INFO* data_info;

    MDM_DECLARE_FUNCTION("MDM_TNL_GetContentBasedOnType");
    MDM_LOG_FN_ENTRY();

    switch (req_type)
    {
        case MDM_CM_CONTENT_TYPE_UNALIGNED_DATA:
        {
            data_info = (MDM_CM_CONTENT_TYPE_UNALIGN_INFO*)input_data;
            content_details = (MDM_CONTENT_REF *)data_info->req_info->locator_details[data_info->req_index];
            *output_data = content_details->unaligned_data;
            MDM_LOG_INFO1(("data -unaligned 0x%X, 0x%x indx:%d",
                           *output_data,content_details->unaligned_data,data_info->req_index));

        }
        break;

        case MDM_CM_CONTENT_TYPE_NUM_DATA_RETRIEVAL:
        {
            *output_data = (uint32_t *)f_tnl_int_progress_details.tnl_num_url_retrieval_value;
        }
        break;
        default:
        {
             mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateRecordStatus
 *****************************************************************************/
 /*!
 *  \brief         CM will call this api to set all records status as
 *                  MDM_IMAGE_STATUS_DOWNLOAD_FAILED from
 *                  MDM_IMAGE_STATUS_NOT_DOWNLOADED
 *  \param[in]  client_data   -> this will hold the instance
 *  \param[in]  toc_mark_status    -> status for deletion.
 *
 *  \return       Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_UpdateRecordStatus(
                                            MDM_IMAGE_DOWNLOAD_STATUS  old_image_dl_status,
                                            MDM_IMAGE_DOWNLOAD_STATUS  new_image_dl_status,
                                            MDM_CM_SESSION_TYPE        session_type)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO   bind_info;
    MDM_DBE_BIND    bind_value[2];
    uint32_t        num_bind        = 2;
    uint16_t        query_statement = (uint16_t)MDM_DB_TNL_UPDATE_RECORD_STATUS;

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateRecordStatus");
    MDM_LOG_FN_ENTRY();

    /* Reset all the records from old_image_dl_status to new_image_dl_status
        this is done to avoid repeated query in quota full issue */
    if(MDM_CM_SESSION_TYPE_BG == session_type)
    {
        MDM_LOG_INFO1(("Update status from %d to %d",old_image_dl_status,new_image_dl_status));
        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = new_image_dl_status;

        bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[1].value.integer = old_image_dl_status;

        bind_info.num_binds = num_bind;
        bind_info.binds     = bind_value;

        /* bind image status flag key */
        mdm_status = MDM_DBE_ExecBind(
                                f_tnl_config_params.tnl_toc_db_handle,
                                &bind_info,
                                query_statement);

        if(MDM_INT_STATUS_OK == mdm_status)
        {   /* execute a qury to mark all records as download failed */
           mdm_status = MDM_DBE_Execute(
                                 f_tnl_config_params.tnl_dbe_handle,
                                 f_tnl_config_params.tnl_toc_db_handle,
                                 query_statement,
                                 NULL);
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_TNL_SetOnDemandInfo
 *****************************************************************************/
 /*!
 *  \brief          This function used to fill the all ondemand information before
 *                  initiang download to CM. Following info is registered with CM
 *                  to initiate the FG download:
 *                  Callback to interpret the structure,directory name
 *                  storage type, hhtp configuration info
 *
 *  \param[in]      fg_session  - FG session handle
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_SetOnDemandInfo(
                            MDM_CM_FG_SESSION_INFO* fg_session)
{
    MDM_INT_STATUS                      mdm_status  = MDM_INT_STATUS_OK;
    static MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD http_info;

    MDM_DECLARE_FUNCTION("MDM_TNL_SetOnDemandInfo");
    MDM_LOG_FN_ENTRY();

    fg_session->toc_storage_type    = f_tnl_config_params.thumbnail_config.common.toc_storage_type;
    fg_session->image_storage_type  = f_tnl_config_params.thumbnail_config.common.image_storage_type;
    fg_session->retrieval_type      = f_tnl_config_params.thumbnail_config.download_source.download_source_type;
    fg_session->directroy_name      = (uint8_t*)MDM_TNL_IMAGE_DIRECTORY_NAME;
    fg_session->dbe_handle          = f_tnl_config_params.tnl_dbe_handle;
    fg_session->db_file_handle      = f_tnl_config_params.tnl_toc_db_handle;
    fg_session->update_payload_cbk  = (MDM_CM_UPDATE_APP_CB) MDM_TNL_UpdateUserImageRequestInfo;
    fg_session->url_cbk             = (MDM_CM_GET_URL_CB )MDM_TNL_GetUrl;
    fg_session->file_details_cbk    = (MDM_CM_GET_FILE_DETAILS_CB) MDM_TNL_RetrieveFileAssets;
    fg_session->mark_toc_record_cbk = (MDM_CM_MARK_RECORD_CB) MDM_TNL_UpdateIndexRecordForImageAttributes;
    fg_session->get_record_status_cbk = (MDM_CM_GET_RECORD_STATUS_CB) MDM_TNL_RetrieveRecordStatus;
    fg_session->free_data_cbk       = (MDM_CM_FREE_VALUES_CB)MDM_TNL_FreeTocRecord;
    fg_session->get_data_cbk        = (MDM_CM_GET_CONTENT_CB)MDM_TNL_GetContentBasedOnType;
    fg_session->mda_download_info   = NULL;
    fg_session->alignment_size      = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.alignment_size;
    /* This variable used in Vod client , just to keep the same symmetry initialsing in TNL client as well. FALSE mean poster
     request first search in index file and if not found request has to go to server to download it*/
    fg_session->force_to_go_ondemand = FALSE;

    memset(&http_info, 0x00, sizeof(MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD));
    http_info.num_auto_redirect = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect;
    http_info.timeout = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.timeout;
    http_info.buffer_to_ofs = true;
    /* Host is not required for TNL */
    http_info.hostavail= false;
    http_info.host = NULL;
    http_info.max_buffer_size = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.max_buffer_size;
    http_info.alignment_size = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.alignment_size;

    MDM_SET_FLAG(http_info.req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);
    MDM_SET_FLAG(http_info.req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);

    fg_session->mda_download_info = &http_info;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RetrieveConfigParamStatus
 *****************************************************************************/
 /*!
 *  \brief          This function will check, whether application provided params
 *                  like region/catalogue Id exist in cfg
 *
 *  \param[in]      region_config_info - region cionfiguration details
 *  \param[in]      cfg_info           - reference will hold all existing config.db information
 *  \param[in]      no_of_schemas      - no of config records are present in reference
 *
 *  \return
 *                  MDM_REGION_ID_ADDED -> given region/instance in not there
 *                  MDM_REGION_ID_REMOVED -> given region/instance has to be removed
 *                  MDM_REGION_ID_CHANGED -> given region id change case
 *                  MDM_REGION_ID_NO_CHANGES-> there is no change for the given region/instance
 *****************************************************************************/
static MDM_TNL_CONFIG_STATUS MDM_TNL_RetrieveConfigParamStatus(
                                        MDM_INT_REGION_INFO*    region_config_info,
                                        MDM_TNL_CFG_SCHEMA*     cfg_info,
                                        uint32_t                no_of_schemas)
{
    uint32_t                row_index;
    MDM_TNL_CONFIG_STATUS   config_status = MDM_CONFIG_NO_CHANGES;
    static bool             valid_config_set_done = false;
    uint32_t                region_changed = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_RetrieveConfigParamStatus");
    MDM_LOG_FN_ENTRY();

    for(row_index = 0U; row_index < no_of_schemas; row_index++)
    {
        MDM_LOG_INFO1(("cfg Region Id:%s Catalogue ID:%s Bouquet Id %s Version %s",
                        cfg_info[row_index].region_id,
                        cfg_info[row_index].catalogue_id,
                        cfg_info[row_index].bouquet_id,
                        cfg_info[row_index].version));

        MDM_LOG_INFO1(("App Region Id:%s Catalogue ID:%s Bouquet Id %s Version %s",
            region_config_info->region_id,
            region_config_info->catalogue_id,
            region_config_info->bouquet_id,
            region_config_info->version));

        /* MDM_INVALID_CATALOGUE_ID,MDM_INVALID_REGION_ID,MDM_INVALID_VERSION is set to 0
         * region_config_info is memeset to
         * 0 in APIMdmConfigureDataAcquisitionParam.., so instead of strcmp.. do integer compare.
         */
        if ((region_config_info->region_id[0] == MDM_INVALID_REGION_ID) &&
            (region_config_info->catalogue_id[0] == MDM_INVALID_CATALOGUE_ID) &&
            (region_config_info->bouquet_id[0] == MDM_INVALID_BOUQUET_ID))
        {
            config_status = MDM_CONFIG_INVALID;
            break;
        }

        /* Update the new region Id set */
        if(region_config_info->region_id[0] != MDM_INVALID_REGION_ID)
        {
            region_changed = strcmp((char*)region_config_info->region_id,(char*)cfg_info[row_index].region_id);
            if(region_changed != 0)
            {
                strncpy(
                    (char*)f_tnl_config_params.tnl_cg_schema.region_id,
                    (char*)region_config_info->region_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);
            }
        }

        if (region_config_info->bouquet_id[0] == MDM_INVALID_BOUQUET_ID)
        {
            if ((region_config_info->catalogue_id[0] != MDM_INVALID_CATALOGUE_ID) &&
                (cfg_info[row_index].catalogue_id[0] != MDM_INVALID_CATALOGUE_ID) &&
                (!strcmp((char*)region_config_info->catalogue_id,(char*)cfg_info[row_index].catalogue_id)))
            {
                config_status = MDM_CONFIG_CHANGED_FOR_CATALOGUE_ID;
                break;
            }
        }
        else
        {
            if (cfg_info[row_index].bouquet_id[0] != MDM_INVALID_BOUQUET_ID)
            {
                if (0 != strcmp((char *)cfg_info[row_index].bouquet_id,(char *)region_config_info->bouquet_id) ||
                   (0 != strcmp((char *)cfg_info[row_index].version,(char *)region_config_info->version)))
                {
                    /* region id changed */
                    MDM_LOG_INFO1(("Bouquet Id changed Old:%s New:%s ",
                                                cfg_info[row_index].bouquet_id,
                                                region_config_info->bouquet_id));

                    config_status = MDM_CONFIG_CHANGED_FOR_BOUQUET_ID;

                    break;
                }
                else
                {
                    break;
                }
            }
        }
    }

    if((row_index == no_of_schemas) && (!valid_config_set_done))
    {
        config_status = MDM_CONFIG_ADDED;
        valid_config_set_done = true;
    }

    MDM_LOG_INFO1(("config_status:%u ",config_status));

    MDM_LOG_FN_EXIT(config_status);
    return (config_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleStorageStatusBasedOnMetadataState
 *****************************************************************************/
 /*!
 *  \brief          Depending on the metadata state , appropriate events will be posted to MDM task.
 *
 *  \param[in]      None
 *
 *  \return         None
 *
 *****************************************************************************/
static void MDM_TNL_HandleStorageStatusBasedOnMetadataState(void)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleStorageStatusBasedOnMetadataState");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("metadata_state:%d", f_mdm_tnl_metadata_state));

    switch(f_mdm_tnl_metadata_state)
    {
        case MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_UPDATES:
        {
            mdm_status = MDM_TNL_HandleUpdates();
        }
        break;

        case MDM_TNL_AWAITING_STORAGE_TO_BE_ON_FOR_CACHING:
        {
            mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);

        }
        break;

        case MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_CAT_REQ:
        {
            mdm_status = MDM_TNL_RequestCatalogeId();

        }
        break;

        case MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_OOB_REQ:
        {
            mdm_status = MDM_TNL_RequestOOBMediaPath();
        }
        break;

        default:
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        break;
    }

    /* for pc lint warning */
    mdm_status = mdm_status;
    MDM_LOG_FN_EXIT(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_StorageCallbkHandler
 *****************************************************************************/
 /*!
 *  \brief          This function to register callback with xtv to get the events
 *                  related to storage
 *
 *  \param[in]       payload - which has asset property and it may be logo or thumbnail
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
static void  MDM_TNL_StorageCallbkHandler(
                                    MDM_STORAGE_TYPE storage_type,
                                    MDM_STORAGE_STATE storage_state,
                                    MDM_STORAGE_EVENT storage_event)
{
    uint32_t                msg_event;
    MDM_PL_STORAGE_STATUS   pl_storage;

    MDM_DECLARE_FUNCTION("MDM_TNL_StorageCallbkHandler");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("storage_type:%d storage_state:%d", storage_type,storage_state));

    if(storage_type == MDM_STORAGE_TYPE_HDD)
    {
        switch (storage_state)
        {
            case MDM_STORAGE_STATE_PVR: /* hdd is connected */
            {

                msg_event   = MDM_INT_EV_VALIDATE_DB_FILE;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                MDM_PostEventToMDM(msg_event, NULL, 0);
            }
            break;

            case MDM_STORAGE_STATE_DISCONNECT: /* hdd is removed */
            case MDM_STORAGE_STATE_SUSPEND:
            case MDM_STORAGE_STATE_OFF:
            {

                msg_event   = MDM_INT_EV_STORAGE_STATUS;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                pl_storage.storage_status   = MDM_SOURCE_STORAGE_STATUS_INACTIVE;
                pl_storage.sub_storage_state = storage_state;                

                MDM_PostEventToMDM(msg_event, &pl_storage, sizeof(MDM_PL_STORAGE_STATUS));
            }
            break;

            case MDM_STORAGE_STATE_ON:
            {

                msg_event = MDM_INT_EV_STORAGE_STATUS;

                /* post message to mdm to mark storage status as active */
                pl_storage.storage_status = MDM_SOURCE_STORAGE_STATUS_ACTIVE;
                pl_storage.sub_storage_state = MDM_STORAGE_STATE_UNDEF; 

                MDM_LOG_INFO1(("Msg posted 0x%X",msg_event));
                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                MDM_PostEventToMDM(msg_event, &pl_storage,sizeof(MDM_PL_STORAGE_STATUS));


                msg_event = MDM_INT_EV_STORAGE_PENDING_ACTIVITES;
                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW);
                MDM_PostEventToMDM(msg_event, NULL, 0);
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Unknown storage state event is received"));
            }
            break;
        }

        switch (storage_event)
        {
            case MDM_STORAGE_EVENT_DELDIR_SUCCESS:
            {
                msg_event = MDM_INT_EV_DELETE_DIR_COMPLETE;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW);
                MDM_PostEventToMDM(msg_event, NULL, 0U);
            }
            break;

            case MDM_STORAGE_EVENT_DELDIR_FAILED:
            {
                /* suspend cache manager incase of directory delete failed */
                msg_event = MDM_INT_EV_STORAGE_STATUS;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                pl_storage.storage_status   = MDM_SOURCE_STORAGE_STATUS_INACTIVE;
                pl_storage.sub_storage_state = MDM_STORAGE_STATE_UNDEF; 

                /* hdd suspend case */
                MDM_PostEventToMDM(msg_event, &pl_storage, sizeof(pl_storage));
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Unknown sorage_event event is received"));
            }
            break;
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_SourceStatusCallback
 *****************************************************************************/
 /*!
 *  \brief          Handles the source status change notification.
 *                  If request for catalogue Id or OOB media path is pending because of source
 *                  being unvailable at the time of request, the same should be
 *                  resumed once the source is active
 *
 *  \param[in]       status - source status - active/inactive
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/

static void MDM_TNL_SourceStatusCallback(MDM_CM_INT_STATE status)
{
    bool storage_to_be_spinned_down = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_SourceStatusCallback");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("source status %u tnl_internal_state %u",status, f_mdm_tnl_metadata_state));

    if(MDM_CM_INT_STATE_SUSPEND == status)
    {
        f_tnl_int_progress_details.tnl_source_status = MDM_TNL_INT_STATE_SUSPEND;
    }
    else
    {
        f_tnl_int_progress_details.tnl_source_status = MDM_TNL_INT_STATE_RUNNING;

        /* In case of monitor time set and the ethernet is plugged out/in, the storage should not be
         * spinned up , it should happen only if there are any OOB or catalogue request.*/
        if (MDM_TNL_METADATA_STATE_COMPLETE != f_mdm_tnl_metadata_state)
        {
            if(f_tnl_int_progress_details.tnl_is_storage_spinned_down)
            {
                /* request HDD for Spin up */
                MDM_SE_ChangeStorageStatus(storage_to_be_spinned_down);

                f_tnl_int_progress_details.tnl_is_storage_spinned_down = false;
            }


            if (MDM_STORAGE_STATE_ON == f_tnl_config_params.storage_state)
            {
                if(f_mdm_tnl_metadata_state == MDM_TNL_PENDING_FOR_CATALOGUE_ID_REQUEST)
                {
                    (void)MDM_TNL_RequestCatalogeId();
                }
                else if(f_mdm_tnl_metadata_state == MDM_TNL_PENDING_FOR_OOB_MEDIA_PATH_REQUEST)
                {
                    (void)MDM_TNL_RequestOOBMediaPath();
                }
            }
            else
            {
                if(f_mdm_tnl_metadata_state == MDM_TNL_PENDING_FOR_CATALOGUE_ID_REQUEST)
                {
                    f_mdm_tnl_metadata_state = MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_CAT_REQ;
                }
                else if(f_mdm_tnl_metadata_state == MDM_TNL_PENDING_FOR_OOB_MEDIA_PATH_REQUEST)
                {
                    f_mdm_tnl_metadata_state = MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_OOB_REQ;
                }
            }
        }

    }
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetQuotaStatus
 *****************************************************************************/
 /*!
 *  \brief          Gets the available storage quota for the application.
 *
 *  \param[out]     quota_status - quota status
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_GetQuotaStatus(API_MDM_QUOTA_RESPONSE  * quota_status)
{
    MDM_INT_STATUS    status = MDM_INT_STATUS_OK;
    uint8_t           dir_path[10]={0};

    MDM_DECLARE_FUNCTION("MDM_MDXCIM_GetQuotaStatus");
    MDM_LOG_FN_ENTRY();

    sprintf(
            (char*)dir_path, "%s://",
            f_tnl_config_params.thumbnail_config.common.toc_storage_type);

    MDM_SE_GetQuotaStatus(dir_path,
                          &f_tnl_config_params.thumbnail_config.common.config_quota,
                           quota_status,
                           MDM_TNL_SAM_CLIENT_ID);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetDownloadedDetails
 *****************************************************************************/
 /*!
 *  \brief          This api will dump all downloaded details into given buffer.
 *
 *  \param[in/out]  downloaded_buffer - TNL downloaded details will be dumped into
 *                                      this buffer
 *
 *  \param[in]      buffer_size - size of downloaded_buffer
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_GetDownloadedDetails(
                            uint8_t *   downloaded_buffer,
                            uint32_t    buffer_size )
{
    MDM_INT_STATUS              status = MDM_INT_STATUS_NOT_OK;
    SYSTEMTIME_CLOCK_CALENDAR   last_cached_time = {0};
    SYSTEMTIME_CLOCK_CALENDAR   download_start_time = {0};
    uint32_t                    copied_size = 0U;

    MDM_DECLARE_FUNCTION("MDM_TNL_GetDownloadedDetails");
    MDM_LOG_FN_ENTRY();

    if((downloaded_buffer != NULL) && (0U != buffer_size))
    {
        /* check download time is valid or not. Because by default
         * SYSTEMTIME api is returning 1970. This will mislead the
         * meaning of last cached time */
        if(f_tnl_downloaded_details.last_download_time)
        {
            SYSTEMTIME_ConvertTimeDateToClockCalendar(
                                            f_tnl_downloaded_details.last_download_time,
                                            &last_cached_time);
        }
        if(f_tnl_downloaded_details.download_start_time)
        {
          SYSTEMTIME_ConvertTimeDateToClockCalendar(
                                            f_tnl_downloaded_details.download_start_time,
                                            &download_start_time);
        }
        copied_size = snprintf(
                        (char*)downloaded_buffer,                                   /* destination buffer. dump all details into this */
                        buffer_size,                                                /* only 'n' will be copied into buffer */
                        (const char*)f_diagnostics_info,                            /* buffer will hold the format specifier of diagnostics info */
                        f_tnl_config_params.tnl_cg_schema.download_status?("COMPLETED") :(f_tnl_downloaded_details.download_status == MDM_TNL_DOWNLOAD_STATUS_UNDEF)?("NOT STARTED"):("IN_PROGRESS"),  /* Caching is over or not */
                        f_tnl_downloaded_details.total_image_count,                 /* total Records present in TOC */
                        f_tnl_downloaded_details.success_count,                     /* no of images are downloaded successfully */
                        f_tnl_downloaded_details.failure_count,                     /* no of images are failed to download */
                        last_cached_time.day,last_cached_time.month,last_cached_time.year,   /* at what data last cache happend for tnl */
                        last_cached_time.hour,last_cached_time.minute,last_cached_time.second,/* at what time last cache happend for tnl 24Hrs format */
                        download_start_time.day,download_start_time.month,download_start_time.year,   /* at what data last cache happend for tnl */
                        download_start_time.hour,download_start_time.minute,download_start_time.second,/* at what time last cache happend for tnl 24Hrs format */
                        f_tnl_config_params.tnl_cg_schema.toc_version,              /* TOC version */
                        f_tnl_config_params.tnl_cg_schema.region_id,                /* what region application asked mdm to collect images */
                        f_tnl_config_params.tnl_cg_schema.catalogue_id,             /* Catalogue Id  */
                        f_tnl_config_params.tnl_cg_schema.bouquet_id,               /* bouquet id */
                        f_tnl_config_params.thumbnail_config.common.schema_version, /* schema version of db files */
                        f_tnl_config_params.storage_state,                          /* what is the staus of storage */
                        f_tnl_int_progress_details.tnl_source_status,               /* what is the status of Source */
                        f_mdm_tnl_metadata_state,                                   /* what is the status of metadata */
                        f_tnl_config_params.unique_row_id,                          /* used to find how frequent changes are happening in HE */
                        f_tnl_int_progress_details.tnl_is_storage_spinned_down?("Yes"):("No"));              /* did TNL request spin down to XTV or not */

        if(copied_size >= buffer_size)
        {
            /* give beep to caller for shortage of buffer size */
            MDM_LOG_FATAL(("!!!!!!!! Caller buffer size is less. Given size:%u string size:%u",
                                                        buffer_size,
                                                        copied_size));
        }

        status = MDM_INT_STATUS_OK;
        MDM_LOG_INFO1(("Diagnostic info:%s", downloaded_buffer));
    }
    else
    {
        MDM_LOG_ERROR(("Invalid data given size:%u buffer:0x%x", buffer_size, downloaded_buffer));
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_NotificationFromCM
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to inform the client's IDLE
 *                  time out. This api will be registered with CM during start download
 *                  and this api will wait for IDLE time upto 45 mins. If it reaches the
 *                  45 mins, then TNL got struck somewhere. so, restart the entire TNL
 *                  collection
 *
 *  \param[in]      data - This void* will be holding the IDLE timeout of TNL
 *
 *  \param[in]      notify_type - this is for rescue timer handling
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_TNL_NotificationFromCM(
                                void *                      data,
                                MDM_CM_NOTIFY_CLIENT_TYPE   notify_type)
{
    ULONG no_activity_time = 0U;
    MDM_CM_CLIENT_TYPE_STATUS    *file_acquired;
    MDM_INT_STATUS       mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_NotificationFromCM");
    MDM_LOG_FN_ENTRY();

    if(NULL != data)
    {
        switch(notify_type)
        {
            case MDM_CM_NOTIFY_CLIENT_TYPE_RESCUE_TIMER:
            {
                no_activity_time = *((ULONG*)data);

                MDM_LOG_INFO1(("TNL did not do any activities for the past %lu secs", no_activity_time));

                /* if there is no activity for the past 45 mins, we will restart the entire TNL collection */
                if(no_activity_time >= MDM_TNL_MAX_IDLE_TIMEOUT)
                {
                    MDM_LOG_ERROR(("Restarting TNL collection"));
                    MDM_TNL_RestartCollection( );
                }
            }
            break;

            case MDM_CM_NOTIFY_CLIENT_TYPE_FILE_COMPLETE:
            case MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED:
            {
                    MDM_LOG_INFO1(("Not Required to implement"));
            }
            break;

            case MDM_CM_NOTIFY_CLIENT_TYPE_HEADER_DATA_ACQUIRED:
            {
                file_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data;
                 if(MDM_CM_SESSION_TYPE_TOC == MDM_GET_SESSION_TYPE(file_acquired->session_handle))
                {
                    mdm_status = MDM_TNL_HandleHttpHeaderForTOC(file_acquired);
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_WARN(("failed handling http header for TOC"));
                    }
                }
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Illegal notify type passed from CM type:%u", notify_type));
            }
        }
    }
    else
    {
        MDM_LOG_ERROR(("NULL data passed from CM"));
    }
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleHttpHeaderForTOC
 *****************************************************************************/
 /*!
 *  \brief             This function will set the retry required or not based on http response code
 *
 *  \param[in]		   Void * data - Acquired status
 *
 *  \return            Returns the status of the request as MDM_INT_STATUS.
 *                          possible values are
 *                          MDM_INT_STATUS_OK - Success.
 *                          MDM_INT_STATUS_NOT_OK - Uncompression failed.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_HandleHttpHeaderForTOC(void *data)
{
    MDM_INT_STATUS       status = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*     toc_session_info = NULL;
    MDM_CM_CLIENT_TYPE_STATUS    *header_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data; /* data has to be decided */
    uint32_t responsecode = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleHttpHeaderForTOC");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == header_acquired)
        {
            MDM_LOG_ERROR(("header is null"));
            status  = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if (header_acquired->acquired_status)
        {
            toc_session_info = (MDM_CM_TOC_INFO*)header_acquired->data;
            if(NULL == toc_session_info)
            {
                MDM_LOG_ERROR(("file_session_info is null"));
                status  = MDM_INT_STATUS_NOT_OK;
                break;
            }

            responsecode = toc_session_info->response_code;
            switch(responsecode)
            {
                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_OK:
                {
                    toc_session_info->file_retry = false;
                    toc_session_info->download_status = true;
                }
                break;

                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_FORBIDDEN:
                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_NOT_FOUND:
                {
                    toc_session_info->file_retry = false;
                    toc_session_info->download_status = false;
                }
                break;

                default:
                {
                    toc_session_info->file_retry = true;
                    toc_session_info->download_status = false;
                }
            }
        }
        else
        {
            status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_ERROR(("header acquired status is false"));
        }
    }while(false);

    MDM_LOG_FN_EXIT(status);

    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RestartCollection
 *****************************************************************************/
 /*!
 *  \brief  This api used to restart the entire TNL collection. If this api called
 *          then TNL is struck somewhere for the past MDM_TNL_MAX_IDLE_TIMEOUT secs.
 *          time out. This api will be registered with CM during start download
 *          and this api will wait for IDLE time upto 45 mins. If it reaches the
 *          45 mins, then TNL got struck somewhere. so, restart the entire TNL
 *          collection. This api needs to do complete clean up activities.
 *
 *          1. Cancel the timer if it is registered
 *          2. Free the cmdc data which was allocated for catelogue id/oob
 *          3. Free the metadata session
 *          4. Close the database(for db clean up activity).Because we need to validate the db as well
 *          5. Do self post to TNL to re-start the collection based on recent configuration
 *          6. Should not delete the Background session handle here. Because if the retry failed, still we will get
 *             notification from CM for restart.
 *
 *  \return         void
 *****************************************************************************/
static void MDM_TNL_RestartCollection(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_TNL_ASSET_CONFIG_INFO   mdm_tnl_asset_config_info = {0};
    uint32_t                    msg_event = 0U;

    extern void MDM_CTRL_PrintMemoryLeak(void);

    MDM_DECLARE_FUNCTION("MDM_TNL_RestartCollection");
    MDM_LOG_FN_ENTRY();

    f_tnl_int_progress_details.is_caching_inprogress = false;

    /* if timer is registered and still this api called, then there is issue. so
     * we must restart the TNL collection */

    /* if alaram is registerd, then cancel that as well */
    if(f_tnl_config_params.alarm_handle)
    {
        SYSTEMALARM_Cancel(f_tnl_config_params.alarm_handle);

        /* if memory has given for alaram, then free those memory*/
        if(f_tnl_config_params.alarm_payload.client_user_tag)
        {
            MDM_CTRL_FreeMemory((void*)f_tnl_config_params.alarm_payload.client_user_tag);
            f_tnl_config_params.alarm_payload.client_user_tag = 0U;
        }
        /* reset the alaram handle to avaoid further handling */
        f_tnl_config_params.alarm_handle = 0U;
    }

    if(MDM_TNL_METADATA_STATE_COMPLETE != f_mdm_tnl_metadata_state)
    {
        MDM_LOG_WARN(("mdm struck in %d position", f_mdm_tnl_metadata_state));

        if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.metadata_session_handle)
        {
            /* Clear response for the Catalogue ID/OOB Request from CMDC */
            mdm_status = MDM_CM_DestroyMetadata(
                                        f_tnl_config_params.metadata_session_handle,
                                        MDM_MDA_DESTROY_TYPE_BOTH);

            if(MDM_INT_STATUS_NOT_OK == mdm_status)
            {
                MDM_LOG_WARN(("clearing response for catalogue id failed"));
            }
        }

        if(NULL != f_tnl_config_params.mdm_metadata_set_info)
        {
            MDM_CTRL_FreeMemory(f_tnl_config_params.mdm_metadata_set_info);
            f_tnl_config_params.mdm_metadata_set_info = NULL;
        }

        if(NULL != f_mdm_tnl_metadata_req_params)
        {
            MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params);
            MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params->info.metadata_info);
            MDM_CTRL_FreeMemory(f_mdm_tnl_metadata_req_params);
            f_mdm_tnl_metadata_req_params->info.metadata_info->p_filter_sort_params.p_filter_params = NULL;
            f_mdm_tnl_metadata_req_params->info.metadata_info = NULL;
            f_mdm_tnl_metadata_req_params = NULL;
        }
    }

    /* free all data related to metadata like catelogue id/OOB */
    if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.metadata_session_handle)
    {
        /* destroy the metadata session */
        mdm_status = MDM_CM_DestroySession(f_tnl_config_params.metadata_session_handle);
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_WARN(("Destroying metadata session failed"));
        }
        f_tnl_config_params.metadata_session_handle = MDM_CM_INVALID_SESSION_HANDLE;
    }

    /* close the db . because the error could be related to database as well.*/
    MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
    MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);

    f_tnl_config_params.tnl_toc_db_handle = NULL;
    f_tnl_config_params.tnl_cfg_db_handle = NULL;

    /* free the allocated memory for max url size */
    MDM_CTRL_FreeMemory(f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);
    f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer = NULL;


    /* self post to TNL to restart with application configured params */
    mdm_status = MDM_CTRL_AllocateMemory(
                                        sizeof(API_MDM_MEDIA_CONFIG_PARAMS),
                                        (void **) &mdm_tnl_asset_config_info.data_config);
    if (MDM_INT_STATUS_OK == mdm_status)
    {
        memset(mdm_tnl_asset_config_info.data_config, 0x00, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));
        mdm_status = MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_INT_REGION_INFO),
                                        (void **)&mdm_tnl_asset_config_info.region_config_info);
        if (MDM_INT_STATUS_OK == mdm_status)
        {
            memset(mdm_tnl_asset_config_info.region_config_info, 0x00, sizeof(MDM_INT_REGION_INFO));

            /* assign the total number of localization */
            mdm_tnl_asset_config_info.num_localization = f_tnl_config_params.tnl_asset_config->num_localization;

            /* copy the region info details */
            memcpy(
                mdm_tnl_asset_config_info.region_config_info,
                f_tnl_config_params.tnl_asset_config->region_config_info,
                sizeof(MDM_INT_REGION_INFO));

            mdm_tnl_asset_config_info.is_rescue_timer = true;

            /* copy the data config details */
            memcpy(
                mdm_tnl_asset_config_info.data_config,
                f_tnl_config_params.tnl_asset_config->data_config,
                sizeof(API_MDM_MEDIA_CONFIG_PARAMS));

            msg_event = MDM_INT_EV_ASSET_CONFIG;

            MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_LOW);

            /* set client type. so that it will be consumed by TNL */
            MDM_SET_CLIENT_TYPE(msg_event, (uint8_t)MDM_CM_CLIENT_TYPE_TNL);

            /* Post a msg to TNL to restart the collection */
            mdm_status = MDM_PostEventToMDM(
                                msg_event,
                                &mdm_tnl_asset_config_info,
                                sizeof(MDM_TNL_ASSET_CONFIG_INFO));
        }
    }

    /* incase of any error, free the allocated memory */
    if (MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_CTRL_FreeMemory(mdm_tnl_asset_config_info.data_config);
        MDM_CTRL_FreeMemory(mdm_tnl_asset_config_info.region_config_info);
    }

    MDM_LOG_FN_EXIT(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_StartImageCollection
 *****************************************************************************/
 /*!
 *  \brief  This api is used to start the TNL collection with CM. This api will take
 *          care of all use cases like source(Ethernet) status(active/Inactive),
 *          Storage(HDD) status(active/Inactive). This will be called below situations
 *
 *          1. Application configured all input and there is no active feature runing with CM
 *          2. MDM_CLIENT_Common_StartPendingCollection ( ) will post a msg to TNL if it is
 *             scheduled in pending list due to some other feature(like CHL) took priority.
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_StartImageCollection(void)
{
    MDM_INT_STATUS status;

    MDM_DECLARE_FUNCTION("MDM_TNL_StartImageCollection");
    MDM_LOG_FN_ENTRY();

    do
    {
        MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_TNL);

        status = MDM_SE_AnaylseStorage(f_tnl_config_params.thumbnail_config.common.toc_storage_type);
        if(MDM_INT_STATUS_OK == status)
        {

            /* Sometime, Ethernet will be INACTIVE while box bot up. In such a case, Validate db file
             * will get success and MDM request either CatalogeId or OOB. But as part of calling this
             * api MDM will get MDM_INT_STATUS_SOURCE_INACTIVE as source is INACTIVE and it will break.
             * But here nothing is to do with storage. so, we are marking storage state as ON well before that.
             */
            MDM_LOG_INFO1(("MDM_STORAGE_STATE_ON"));
            f_tnl_config_params.storage_state = MDM_STORAGE_STATE_ON;

            if ((!f_tnl_config_params.tnl_cfg_db_handle)
                ||(f_tnl_int_progress_details.db_validation_pending == true))
            {
                MDM_LOG_INFO1(("validating db files"));

                /* Proceed with validation on bootup */
                if(MDM_INT_STATUS_OK != MDM_TNL_ValidateDBFiles(f_tnl_config_params.tnl_asset_config))
                {
                    MDM_LOG_FATAL(("Validating db files failed"));
                    status = MDM_INT_STATUS_NOT_OK;
                    break;
                }
            }
            else
            {
                /* If catalogue id request/ OOB request is already in progress,
                 * buffer this request till the response for the same is acquired
                 */
                MDM_LOG_INFO1(("TNL metadata state %u",f_mdm_tnl_metadata_state));
                if(
                    (MDM_TNL_REQ_FOR_CATALOGUE_ID_IN_PROGRESS != f_mdm_tnl_metadata_state) &&
                    (MDM_TNL_REQ_FOR_OOB_MEDIA_PATH_IN_PROGRESS != f_mdm_tnl_metadata_state))
                {
                    status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
                }
                else
                {
                    f_tnl_int_progress_details.tnl_updated_cfg_params_available = true;
                }
            }
        }
        else
        {
            MDM_LOG_INFO1(("MDM_STORAGE_STATE_SUSPEND"));

            /* storage should be accesed after SAM init, delay this activity untill notification */
            f_tnl_config_params.storage_state = MDM_STORAGE_STATE_SUSPEND;
        }
    } while(false);

    MDM_LOG_FN_EXIT(status);
    return status;
}


/*****************************************************************************
 *  Function Name : MDM_TNL_GetMetaData
 *****************************************************************************/
 /*!
 *  \brief          This API will return local url for the corresponding
 *                  server URL provided. Memory of the url will be
 *                  allocated by client and also caller responsiblity to
 *                  free the memory of URL( url size could be MAX_PATH_LEN).
 *
 *  \param[in]    : data_config - input data for URL retrieval
 *  \param[out]   : data_acq_info - output data
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_TNL_GetMetaData(
                            API_MDM_METADATA_CONFIG *   data_config,
                            API_MDM_METADATA_INFO *     data_acq_info)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    MDM_DBE_BIND            bind_value[1];
    DBE_BIND_INFO           bind_info;
    MDM_DBE_RETRIVAL_INFO   retrieve_info;
    MDM_TNL_TOC_SCHEMA      dbe_toc_data  = {0};
    API_MDM_DATA_INFO*      data_info;
    uint32_t                hash_key = 0;
    uint32_t                loop_index  = 0U;
    uint32_t                num_binds   = 1;

    MDM_DECLARE_FUNCTION("MDM_TNL_GetMetaData");
    MDM_LOG_FN_ENTRY();

    if( (0U   == data_config) ||
        (NULL == data_acq_info)||
        (NULL == data_acq_info->data_info)||
        (0U   == data_acq_info->num_locators))
    {
        MDM_LOG_ERROR(("data_config:0x%x data_info:0x%X", data_config, data_acq_info));
    }
    else if(API_MDM_METADATA_TYPE_URL != data_config->metadata_type)
    {
        MDM_LOG_ERROR(("invalid metadata type:%u", data_config->metadata_type));
    }
    else if( (NULL == f_tnl_config_params.tnl_dbe_handle) ||
             (NULL == f_tnl_config_params.tnl_toc_db_handle))
    {
        MDM_LOG_ERROR(("db file not initialised"));
    }
    else if(!( MDM_SE_IsStorageActive(f_tnl_config_params.thumbnail_config.common.toc_storage_type) &&
               MDM_SE_IsStorageActive(f_tnl_config_params.thumbnail_config.common.image_storage_type)))
    {
        MDM_LOG_ERROR(("Storage is not active"));
    }
    else
    {
        mdm_status  = MDM_INT_STATUS_OK;
        data_info   = data_acq_info->data_info;

        for(loop_index = 0U; loop_index < data_acq_info->num_locators; ++loop_index)
        {
            MDM_LOG_INFO1(("Request info url:%s",data_info[loop_index].locator_details.type.image_url));

            if(NULL == data_info[loop_index].data)
            {
                MDM_LOG_ERROR(("null pointer passed"));
                mdm_status  = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                hash_key = MDM_UtilsGetHash((char*)data_info[loop_index].locator_details.type.image_url);
                if(0 == hash_key)
                {
                    MDM_LOG_ERROR(("Generating hash failed"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
                else
                {
                    MDM_LOG_INFO1(("Hash key %u", hash_key));

                    bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
                    bind_value[0].value.integer = hash_key;

                    bind_info.num_binds = num_binds;
                    bind_info.binds     = bind_value;

                    /* bind image status flag key */
                    mdm_status = MDM_DBE_ExecBind(
                                    f_tnl_config_params.tnl_toc_db_handle,
                                    &bind_info,
                                    (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH);
                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                        retrieve_info.output_data   = &dbe_toc_data;

                        MDM_DBE_Execute(
                                 f_tnl_config_params.tnl_dbe_handle,
                                 f_tnl_config_params.tnl_toc_db_handle,
                                 (uint16_t)MDM_DB_TNL_GET_DATA_BY_HASH,
                                 &retrieve_info);
                        if(dbe_toc_data.asset_size != 0)
                        {
                            sprintf((char*)data_info[loop_index].data,
                                   "%s://%s%s%d%s%x",
                                   f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                                   MDM_TNL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                                   dbe_toc_data.unique_row_id % f_tnl_config_params.thumbnail_config.common.max_no_of_directories,URL_SLASH_CHAR,
                                   hash_key);

                            data_info[loop_index].size = dbe_toc_data.asset_size;

                            MDM_LOG_INFO1(("File Details: local url %s file size %u", data_info[loop_index].data,data_info[loop_index].size));

                            /* free the memory which is allocated in sql callback*/
                            MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                            dbe_toc_data.download_url = NULL;
                        }
                        else
                        {
                            /* update client data size as Zero. So that they will understand this
                            * particular url failure */
                            data_info[loop_index].size = 0U;
                            mdm_status  = MDM_INT_STATUS_NOT_OK;
                            MDM_LOG_INFO1(("NO URL"));
                        }
                    }
                }
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateDownloadStatus_cbk
 *****************************************************************************/
 /*!
 *  \brief          This function is used to update the status_flags from
 *                  MDM_IMAGE_STATUS_REMOVED To MDM_IMAGE_STATUS_TO_BE_DELETED
 *                  based on hash key
 *
 *  \param[in]    : toc_data - it has information of a record which is present in TOC
 *  \param[in]    : update_download_status - image status which CM wants to be updated
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - update executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to executed/update record
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_UpdateDownloadStatus_cbk(
                                            void*                       toc_data,
                                            MDM_IMAGE_DOWNLOAD_STATUS   update_download_status)
{
    MDM_INT_STATUS          mdm_status      = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO           bind_info = {0};
    MDM_DBE_BIND            bind_value[2];
    uint32_t                num_bind        = 2;
    uint16_t                image_dl_status = (uint16_t)MDM_IMAGE_STATUS_REMOVED;
    MDM_TNL_TOC_SCHEMA *    toc_schema;
    uint8_t *               image_url = NULL;
    uint32_t                hash_key = 0;
    uint32_t                status_flags;
    uint32_t                line_changes = 0U;
    uint16_t                query_statement = (uint16_t)MDM_DB_TNL_UPDATE_DOWNLOAD_STATUS;

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateDownloadStatus_cbk");
    MDM_LOG_FN_ENTRY();

    toc_schema = ((MDM_DBE_RETRIVAL_INFO* )toc_data)->output_data;

    image_url = toc_schema->download_url;

    hash_key = MDM_UtilsGetHash((char*)image_url);

    MDM_LOG_INFO1(("Delete Record URL:%s", image_url));

    status_flags = toc_schema->status_flags;

    /* Reset the REMOVE status from staus_flags */
    status_flags = status_flags & (~image_dl_status);

    /* set the TO BE DELETED status. so that cache manager will take next record to delete */
    status_flags = status_flags | ((uint16_t)update_download_status);

    MDM_LOG_INFO1(("Delete Record URL:%s old status:%u New:%u",
                            image_url,
                            toc_schema->status_flags,
                            status_flags));

    bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
    bind_value[0].value.integer = status_flags;

    bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
    bind_value[1].value.integer = hash_key;

    bind_info.num_binds         = num_bind;
    bind_info.binds             = bind_value;

        /* bind image status flag key */
    mdm_status = MDM_DBE_ExecBind(
                    f_tnl_config_params.tnl_toc_db_handle,
                    &bind_info,
                    query_statement);

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        /* execute a qury to mark all records as removed for the particular instance */
        mdm_status = MDM_DBE_Execute(
                     f_tnl_config_params.tnl_dbe_handle,
                     f_tnl_config_params.tnl_toc_db_handle,
                     query_statement,
                     NULL);
    }


     /* No need to check any error status...since error status will be reflected in the value of line_changes itself */
     MDM_DBE_GetChangedLinecountExecute(
                                f_tnl_config_params.tnl_toc_db_handle,
                                query_statement,
                                &line_changes);
     MDM_LOG_INFO1(("Executed MDM_DBE_GetChangedLinecountExecute and line_changes value = %u ", (line_changes)));

     if(!line_changes)
     {
        /* delete the record based on URL */
        MDM_LOG_INFO1(("Invoking MDM_TNL_DeleteNonUpdatableRecord for image_url= %s ", image_url));

        /* No need to check for any return status...since we cannot do much based on return value */
        MDM_TNL_DeleteNonUpdatableRecord (toc_data,image_url);
      }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsDataBaseLoaded
 *****************************************************************************/
 /*!
 *  \brief          This api will tell whether vod db is downloaded/not. Here it is a stub.
 *                     Handled in vod client only
 *
 *  \param[in/out]  none
 *
 *  \return         TRUE/FALSE
 *****************************************************************************/
bool MDM_TNL_IsDataBaseLoaded(void)
{
    return (false);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RegisterDownloadStatusCallback
 *****************************************************************************/
 /*!
 *  \brief               Callback funtion registered for getting Download status.Here it is a stub.
 *                     Handled in vod client only
 *
 *  \param[in]           db_clbk - callback function to be rgistered for download status.
 *
 *
 *  \return              MDM_INT_STATUS_NOT_OK
 *  *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_RegisterDownloadStatusCallback(MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN db_clbk)
{
    db_clbk = db_clbk;

    return(MDM_INT_STATUS_NOT_OK);
}


/*****************************************************************************
 *  Function Name : MDM_TNL_IsTocBuildingRequired
 *****************************************************************************/
 /*!
 *  \brief          This function is callback register with cache Manager It is handled in VOD Client .Here in TNL client it is a stub .
 *  \param[in/out]  is_toc_required - returns true/false
 *
 *****************************************************************************/
static void MDM_TNL_IsTocBuildingRequired(bool*    is_toc_required)
{

   *is_toc_required = TRUE;

}
