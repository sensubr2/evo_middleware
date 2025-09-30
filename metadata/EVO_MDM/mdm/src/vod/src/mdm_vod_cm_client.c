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
*  Task/Module Name     : VOD client for Cache Manager of MDM
*  File Name            : mdm_vod_cm_client.c
*  Author               : Satish A/Deepa M
*  Originated           : 23/07/2014
*
*  Description          : This file will have all the VOD client MDM implementation
*                         for cache manager - for managing VOD DB downloading,
*                         storing to storage, updations, deletions of all cache
*                         management - VOD DB & TNL Caching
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
#include"bfs.h"
#include"zlib_ofs_port.h"
#include"ca_core.h"
#ifdef ZLIB_MULTI_FS_SUPPORT
#include "zlib_fs_port.h"
#endif

#include "xtvtypes.h"
#include "device.h"
#include "xtv1_037.h"
#include "ucos.h"


/* MDM API Includes */
#include "apitype.h"
#include "apiprov.h"
#include "apimdm.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"
#include "api_ffs.h"
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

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
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_utils.h"
#include "mdm_vod_cm_client.h"
#include "mdm_log.h"

#define NUMBER_OF_MILLISECONDS_PER_SEC   (1000)
#define OFS_INVALID_OBJECT_HANDLE (0xFFFFFFFF)
#define MAX_UNCOMPRESSED_DB_FILE_SIZE (20*1024*1024) /* Max size is 20MB */
#define BYTE_PER_MB (1024*1024)
#define SET_RCMD_DB_DLD_REQ(params) (f_is_recommend_db_dld_required = params)
#define IS_RCMD_DB_DLD_REQ()  f_is_recommend_db_dld_required
#define SET_RCMD_DB_FILE_INUSE(params) (f_new_recommenddb_file_in_use = params)
#define GET_RCMD_DB_FILE_INUSE() f_new_recommenddb_file_in_use
#define SET_RCMD_DB_DLD_INPROGRESS(params) (f_is_recommend_db_dld_in_progress = params)
#define IS_RCMD_DB_DLD_INPROGRESS() f_is_recommend_db_dld_in_progress


static MDM_TNL_CONFIG_PARAMS f_tnl_config_params;

static uint8_t*  f_stb_currency_code = NULL;

static uint8_t*  f_stb_recommendserv_aliasId = NULL;

static uint8_t*  f_stb_cdnserv_aliasId = NULL;

static uint32_t f_max_file_retry_count = 0U;

static bool f_is_recommend_db_dld_required = false;

static bool f_is_recommend_db_dld_in_progress = false;

static uint32_t f_mdm_feature_recommendations = 0U;

static MDM_TNL_INT_STATE f_tnl_source_status;

static MDM_TNL_METADATA_STATE f_mdm_tnl_metadata_state;

static MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ* f_mdm_tnl_metadata_req_params;

static uint32_t f_data_error_retried_count = 0U;

static uint32_t f_tnl_num_url_retrieval_value = 0U;

static bool f_tnl_updated_cfg_params_available = false;

static bool f_tnl_is_storage_spinned_down = false;

static MDM_TNL_IMG_DOWNLOADED_DETAILS f_tnl_downloaded_details = {0};

static bool f_is_caching_inprogress = false;

static bool f_db_validation_pending = false;

/* Waiting for delete directory async response */
static bool f_pending_for_del_dir_response = false;

/* To determine secondary session is required */
static bool f_toc_and_imagecaching_inprogress = false;

/* To determine file complete notification from CM has to be handled or not.
It is not to be handled in client initiating TOC & image collection without DB collection */
static bool f_db_download_in_progress = false;

/*To determine the catalog reuest is successful atleast once after boot up */
static bool f_catalog_id_available = false;

/*To determine whether randomisation value required for setting VOD DB monitoring */
static bool f_is_randomisation_required = false;

/*To determine whether fixed timer value set for monitoring */
static bool f_is_fixed_update_time_set = false;

/*To determine whether randomised timer value set for monitoring */
static bool f_is_randomised_update_time_set = false;

/*To determine whether TOT is available */
static bool f_is_tot_time_set = false;

/* To determine whether the TOT availabilty handling is for invalid / valid DB */
static bool f_valid_db_file_exists = false;

/* To determine whether on demand query is in progress */
static bool f_ondemand_request_in_progress = false;

/* To determine whether VOD DB for on demand query is acquired */
static bool f_ondemand_request_db_acquired = false;

/* To determine whether VOD DB is in retrying mode in BG session */
static bool f_index_file_retrying = false;

/*To determine whether TOT is available */
static bool f_is_tot_available = false;
/*Flag to delete the ENC directory on boot up*/
static uint32_t f_del_enc_dir_on_bootup =0;
/* this will hold all diagnostics information about Thumbnail caching */
/*lint -save -e64 */
static const int8_t *f_tnl_diagnostics_info = "\
Total Image count        :%u\n\
Dwnld  Image count       :%u\n\
Failed Image count       :%u\n\
Image Last cached Date   :%u-%u-%u\n\
Image Last cached Time   :%u:%u:%u\n\
Schema version           :%u\n\
HDD State                :%u\n\
Metadata state           :%u\n\
Unique Row Id            :%u\n\
Spin down status         :%s\n\
TNL Downloaded Status    :%s\n\
";

static const int8_t *f_vod_diagnostics_info = "\
ENC DB Schema version    :%u\n\
ENC DB Version           :%u\n\
ENC File Name            :%s\n\
ENC Download Status      :%s\n\
ENC compressed DB size   :%u\n\
ENC Uncompressed DB size :%u\n\
ENC Last Update Check On :%u-%u-%u %u:%u:%u\n\
ENC Last Cached Date     :%u-%u-%u\n\
ENC Last Cached Time     :%u:%u:%u\n\
ENC Next Update Date     :%u-%u-%u\n\
ENC Next Update Time     :%u:%u:%u\n\
Ctrl File Schema Version :%u\n\
Ctrl File Version        :%u\n\
UXP File Name	          :%s\n\
UXP Download Status	  :%s\n\
UXP DB Size              :%u\n\
UXP Last Cached Date	  :%u-%u-%u\n\
UXP Last Cached Time     :%u:%u:%u\n\
Catalogue Id             :%s\n\
Bouquet Id               :%s\n\
Region Id                :%s\n\
";

/*lint -restore */

static uint8_t* f_tnl_image_directory_name  = NULL;

static uint8_t* f_tnl_toc_directory_name    = NULL;


#if (! (defined (ENABLE_FEATURE_EXT2_SUPPORT) || (defined (ENABLE_FEATURE_EXTx_SUPPORT))))
static uint8_t f_vod_url_slash_char[1] = {'\\'};
#else
static uint8_t f_vod_url_slash_char[1] = {'/'};
#endif

/* Assigning the value based on the storage type */
#define URL_SLASH_CHAR       f_vod_url_slash_char

static uint8_t f_vod_default_recom_serv_url[MDM_TNL_RECOMM_SERVER_NAME_MAX_LENGTH]    = {'\0'};

/* This variable store the random number generated by randomisation algorithum , while setting the Random Alaram on boot up */
static uint32_t f_random_number = 0U;
/* storage directory path of Thumbnail Caching */
#define MDM_TNL_IMAGE_DIRECTORY_NAME    (f_tnl_image_directory_name)

#define MDM_TNL_TOC_DIRECTORY_NAME      (f_tnl_toc_directory_name)

static uint8_t  f_new_db_file_name[MDM_VOD_DB_NAME_LENGTH] = {0};

/* Index value to define the recommendation file name*/
static uint8_t  f_new_recommenddb_file_in_use = 0U;

static    MDM_VOD_DB_CONTROL_FILE_PARAMS  f_vod_db_control_file_params = {0};

uint8_t f_hash_string[MDM_TNL_SIZE_OF_HASH + 1] = {0};

static MDM_VOD_UXP_DB_INFO           f_uxp_db_info = {0};

MDM_CM_FILE_DETAILS f_tnl_file_details;

/* Database download status callback to MDM clients */
static MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN f_dp_client_download_status_callback[MAX_SUPPORTED_CLIENTS];

extern int ZLibUncompressFile(FILE *source, FILE *dest);

/********** STATIC Function Declarations *************/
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

static MDM_INT_STATUS  MDM_TNL_AddRecord(
                            void*               toc_record_info,
                            void*               client_data);

static MDM_INT_STATUS MDM_TNL_SetConfigParams(
                                void * event_payload);

static MDM_INT_STATUS  MDM_TNL_ReadConfigDB(
                        MDM_VOD_CONTROL_FILE_SCHEMA* db_schema,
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
                                MDM_VOD_CONTROL_FILE_SCHEMA* cfg_schema,
                                uint32_t            no_of_schema,
                                MDM_CM_ACTION_TYPE  update_type);

static MDM_INT_STATUS  MDM_TNL_CopyTNLCfgFiletoVODCfgFile(
                                MDM_VOD_CONTROL_FILE_SCHEMA* cfg_schema);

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
                                        MDM_VOD_CONTROL_FILE_SCHEMA*     cfg_info,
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

static MDM_INT_STATUS MDM_TNL_UpdateIndexConfigParams(MDM_CM_SESSION_HANDLE session_handle,
                                                      bool* chunk_acq_complete_status);

static MDM_INT_STATUS MDM_TNL_IsIndexFileVersionChanged(
                                    uint8_t* file_name,
                                    uint8_t* version_changed);

static void* MDM_TNL_GetNextRecord(void);

static MDM_INT_STATUS MDM_TNL_InitiateBGCaching(
                                    bool version_file_acquired,
                                    bool only_create_session,
                                    bool vod_db_download_required);

static MDM_INT_STATUS MDM_TNL_RequestOOBMediaPath(void);

static MDM_INT_STATUS MDM_TNL_RetrieveAssetUrl(void);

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

static MDM_INT_STATUS MDM_TNL_ValidateDBFiles(void *event_payload);

static MDM_INT_STATUS MDM_TNL_DeleteCache(void);

static MDM_INT_STATUS MDM_TNL_BuildCache(void);

static MDM_INT_STATUS MDM_TNL_OpenDBFiles(void);

static MDM_INT_STATUS MDM_TNL_ProcessCatalogueIdAvailabilty(void *event_payload);

static void MDM_TNL_SourceStatusCallback(MDM_CM_INT_STATE status);

static MDM_INT_STATUS MDM_TNL_ProcessCacheConfiguration(void * event_payload);

static MDM_INT_STATUS MDM_TNL_RandomServerRequest( uint8_t *random_time_set, uint32_t rand_time);

static void MDM_TNL_RandomNumberGenerator(uint32_t *rand_time);

static MDM_INT_STATUS MDM_TNL_ProcessOOBPathAvailability(void *event_payload);

static MDM_INT_STATUS MDM_TNL_RetryOnDataError(
                                                 uint32_t    event,
                                                 void*       event_payload);

static MDM_INT_STATUS MDM_TNL_HandleCfgFileAvailability(void* event_payload);

static MDM_INT_STATUS MDM_TNL_HandleUpdates(void);

static void MDM_TNL_HandleStorageStatusBasedOnMetadataState(void);

static void MDM_TNL_NotificationFromCM(
                            void* data,
                            MDM_CM_NOTIFY_CLIENT_TYPE notify_type);

static void MDM_TNL_RestartCollection(void);

static MDM_INT_STATUS MDM_TNL_StartImageCollection(void);

static MDM_INT_STATUS MDM_TNL_UpdateDownloadStatus_cbk(
                                            void*                       toc_data,
                                            MDM_IMAGE_DOWNLOAD_STATUS   update_download_status);

static MDM_INT_STATUS MDM_TNL_UpdateRecordStatus(
                                         MDM_IMAGE_DOWNLOAD_STATUS  old_image_dl_status,
                                         MDM_IMAGE_DOWNLOAD_STATUS  new_image_dl_status,
                                         MDM_CM_SESSION_TYPE        session_type);

static MDM_INT_STATUS MDM_TNL_ParseControlFile(uint8_t* config_buffer,
                                               MDM_VOD_DB_CONTROL_FILE_PARAMS* vod_config_params);

static MDM_INT_STATUS ParseControlFileDBFileInfo(uint32_t idx,
                                                 SYSTEMUTIL_JSON_Item vod_json_file_item,
                                                 MDM_VOD_DB_FILE_DATA *vod_file_data);

static MDM_INT_STATUS MDM_TNL_VODDB_UnCompress(void);

static MDM_INT_STATUS MDM_TNL_HandleDBComplete(void *data);

static MDM_INT_STATUS MDM_TNL_ProcessSiLangChange(void *ev_payload);

static MDM_INT_STATUS MDM_TNL_InitAssetConfigParams(void);

static MDM_INT_STATUS MDM_TNL_ProcessAssetConfigForDBDownload(void * event_payload);

static void MDM_TNL_InitHandlers(void);

static void MDM_TNL_ClientNotifyDBStatus(uint8_t * db_file_name,
                                         API_MDM_VOD_DB_STATUS db_status,
                                         API_MDM_VOD_DB_UPDATE_REASON failure_reason,
                                         uint32_t error_code);

static MDM_INT_STATUS MDM_TNL_StartMonitoringVODDBUpdates(void);

static MDM_INT_STATUS MDM_TNL_RequestVODDB(uint32_t session_handle,
                                            bool vod_db_download_required,
                                            bool on_cfg_avail);

static MDM_INT_STATUS MDM_TNL_AllocateMemForIndexConfigParams(void);

static MDM_INT_STATUS MDM_TNL_RequestCfgFile(void);

static void MDM_TNL_UpdateConfigOnDBDownload(void);

static void MDM_TNL_UpdateNextDBUpdateTime(void);

static MDM_INT_STATUS MDM_TNL_ValidateDB(void);

static MDM_INT_STATUS MDM_TNL_ProcessAssetConfigForRecommendDBDownload(void *event_payload);

static MDM_INT_STATUS MDM_TNL_RequestRecommendDB(void * event_payload);

static MDM_INT_STATUS MDM_TNL_SetOnDemandFileInfo(
                             MDM_CM_FILE_SESSION_INFO* file_session_info, void* event_payload);

static void MDM_TNL_GenRecommendServURL(uint8_t* url, uint8_t screen);

static void MDM_TNL_GetRecommendServerInfo(uint8_t* url);

static STATUS CreateServerRootURL(OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url);

static uint8_t* MDM_TNL_GetRecommendServUrl(
                void*                   data,
                MDM_CM_SESSION_TYPE    session_type);

static MDM_INT_STATUS MDM_TNL_HandleRecommendDBStatus(void *data);

static MDM_INT_STATUS MDM_TNL_HandleHttpHeaderForRecommendDB(void *data);

static MDM_INT_STATUS MDM_TNL_HandleHttpHeaderForENCDB(void *data);

static MDM_INT_STATUS MDM_TNL_ValidateRecommendDB(MDM_CM_FILE_SESSION_INFO* file_session_info);

static void  MDM_TNL_ClientNotifyRecommendDBStatus(uint8_t * db_file_name,
                                          API_MDM_VOD_DB_STATUS db_status,
                                          API_MDM_VOD_DB_UPDATE_REASON failure_reason,
                                          uint32_t error_code);

static void MDM_TNL_IsTocBuildingRequired( bool*    is_toc_required);

static void MDM_TNL_HandleIndexFileDownloadFailure(MDM_CM_CLIENT_TYPE_STATUS *file_acquired);

static void MDM_TNL_ProcessOnDemandRequest(void);

static void MDM_TNL_StartMonitoringVODAndImageCollection(uint32_t session_handle);

static void MDM_TNL_CancelAlarm(void);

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

        /* initialize callback handler list. */
        MDM_TNL_InitHandlers();

        MDM_LOG_FATAL(("tnl DB registration failed"));
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_InitHandlers
 *****************************************************************************/
 /*!
 *  \brief          This function is used to initialize
 *                  f_dp_client_download_status_callback list to null.
 *
 *  \return         void
 *
 *****************************************************************************/
static void MDM_TNL_InitHandlers(void)
{
    uint32_t indx = 0;

    for(indx = 0; indx < MAX_SUPPORTED_CLIENTS; indx++)
    {
        f_dp_client_download_status_callback[indx] = NULL;
    }
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_RetrieveRowIDFromDB
  *****************************************************************************/
  /*!
  *  \brief          This function will retrieve the row ID stored in the
  *                  Index file(TNL_TOC.DB) after the db files are validated.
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
  *  Function Name : MDM_TNL_AllocateMemForIndexConfigParams
  *****************************************************************************/
  /*!
  *  \brief          This function will allocate memory for index config params for asset request
  *
  *  \param[in]     None.
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_AllocateMemForIndexConfigParams(void)
{
    uint32_t                file_path_size  = 0U;
    MDM_INT_STATUS          status          = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_AllocateMemForIndexConfigParams");
    MDM_LOG_FN_ENTRY();

    if (TRUE == MDM_CLIENT_Common_IsSuffixReq())
    {
       file_path_size = (strlen((char*)f_tnl_config_params.thumbnail_config.index_config.mediainfo_path) + 15 + MDM_TNL_MAX_SUFFIX_URL_LENGTH);
    }
    else
    {
       file_path_size = (strlen((char*)f_tnl_config_params.thumbnail_config.index_config.mediainfo_path) + 15);
    }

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

    status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_HTTP_DATA_FOR_ASSET_REQ),
                                    (void**)&(f_tnl_config_params.tnl_index_config_params));
    if(MDM_INT_STATUS_OK != status)
    {
        MDM_LOG_FATAL(("memory alloc failed for src_data"));
    }
     else
    {
        status = MDM_CTRL_AllocateMemory(
                                            file_path_size,
                                            (void **)&f_tnl_config_params.tnl_index_config_params->data_to_be_acquired);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_index_config_params);
            f_tnl_config_params.tnl_index_config_params = NULL;
            MDM_LOG_ERROR(("Failed to Allocate a Memory while retrieveing urlpath"));

        }
    }
     MDM_LOG_FN_EXIT(status);

     return (status);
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
    uint8_t                         db_file_storage_path[MDM_TNL_MAX_TOC_FILE_NAME_LENGTH] = {0};
    MDM_TNL_ASSET_CONFIG_INFO*      config_payload  = NULL;
    MDM_VOD_CONTROL_FILE_SCHEMA     config_schema   = {0};
    MDM_INT_STATUS                  status          = MDM_INT_STATUS_OK;
    MDM_TNL_CONFIG_STATUS           config_status   = MDM_CONFIG_NO_CHANGES;
    SYSTEMTIME_TIMEDATE             systemtime = 0xFFFFFFFF;
    uint32_t                        no_of_schemas   = 0U;
    MDM_CLIENT_PENDING_LIST *       pending_list    = NULL;
    bool                            spin_down       = false;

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

        /* check whether TNL collection is going or not. if it not going, then copy the application data
         * and put it into pending list. if it is already TNL collection is going, then existing flow will
         * take care of 
         * Also if deletion of RMD data is in progress, we are making sure that TNL is added to pending list
         * If TNL is not added in pending list, the deletion TNL download will continue and also deletion will
         * go in parallel loop. Hence adding TNL to pending list
         */
        if((MDM_CLIENT_Common_Get_DeletionInProgressState() &&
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

        f_tnl_config_params.random_server_req = true;

        if(TRUE == f_ondemand_request_in_progress)
        {
            status = MDM_SE_AnaylseStorage(f_tnl_config_params.thumbnail_config.common.toc_storage_type);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_ERROR(("Disk is not active;"));
                f_ondemand_request_in_progress = false;
                MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED,
                                            API_MDM_VOD_DB_UPDATE_STORAGE_FAILED,0);
                break;
            }
        }

        if(f_tnl_is_storage_spinned_down)
        {
            /* request HDD to Spin up to handle the change in configuration parameters */
            MDM_SE_ChangeStorageStatus(spin_down);

            f_tnl_is_storage_spinned_down = false;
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

            f_tnl_is_storage_spinned_down = true;
        }
        else if(MDM_CONFIG_CHANGED_FOR_CATALOGUE_ID == config_status)
        {
            /* DB file name to be deleted */
            sprintf(
                 (char *)db_file_storage_path,
                 "%s://%s%s%s",
                 f_tnl_config_params.thumbnail_config.common.image_storage_type,
                 MDM_TNL_TOC_DIRECTORY_NAME,
                 URL_SLASH_CHAR,
                 f_tnl_config_params.vod_control_file_schema.db_file_name);

            /* Close the DB before we delete it. */
            if (f_tnl_config_params.tnl_vod_db_handle)
            {
                MDM_DBE_CloseDB(f_tnl_config_params.tnl_vod_db_handle);
                f_tnl_config_params.tnl_vod_db_handle = NULL;
            }
            /* Notify client that DB is to be deleted */
            MDM_TNL_ClientNotifyDBStatus(db_file_storage_path, API_MDM_VOD_DB_DELETED,
                API_MDM_VOD_DB_UPDATE_REASON_UNDEF,0);

            /* Delete VOD DB file */
            status = MDM_SE_DeleteData(db_file_storage_path);

            /* Reset the db and image download status */
            f_tnl_config_params.vod_control_file_schema.db_download_status = false;
            f_tnl_config_params.vod_control_file_schema.image_download_status = false;
            MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);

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
            strncpy((char*) f_tnl_config_params.vod_control_file_schema.region_id,
                    (char*)config_payload->region_config_info->region_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);

            strncpy((char*) f_tnl_config_params.vod_control_file_schema.bouquet_id,
                    (char*)config_payload->region_config_info->bouquet_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);
            strncpy(
                    (char*)f_tnl_config_params.vod_control_file_schema.version,
                    (char*)config_payload->region_config_info->version,
                    MDM_INT_MAX_LOCALIZATION_LEN);
            /* Update the bouquet id immediately into cfg */
            MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);
            status = MDM_TNL_RequestCatalogeId();
        }
        else if (MDM_CONFIG_SI_LANG_CHANGED == config_status)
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
            strncpy((char*) f_tnl_config_params.vod_control_file_schema.region_id,
                (char*)config_payload->region_config_info->region_id,
                MDM_INT_MAX_LOCALIZATION_LEN);

            strncpy((char*) f_tnl_config_params.vod_control_file_schema.bouquet_id,
                    (char*)config_payload->region_config_info->bouquet_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);
            strncpy(
                    (char*)f_tnl_config_params.vod_control_file_schema.version,
                    (char*)config_payload->region_config_info->version,
                    MDM_INT_MAX_LOCALIZATION_LEN);

            /* Should not go with secondary session on lang change if TOC & image caching in rogress */
            f_toc_and_imagecaching_inprogress = false;

            if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.tnl_bg_session)
            {
                MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
                f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
            }
            /* DB file name to be deleted */
            sprintf(
                 (char *)db_file_storage_path,
                 "%s://%s%s%s",
                 f_tnl_config_params.thumbnail_config.common.image_storage_type,
                 MDM_TNL_TOC_DIRECTORY_NAME,
                 URL_SLASH_CHAR,
                 f_tnl_config_params.vod_control_file_schema.db_file_name);

            /* Close the DB before we delete it. */
            if (f_tnl_config_params.tnl_vod_db_handle)
            {
                MDM_DBE_CloseDB(f_tnl_config_params.tnl_vod_db_handle);
                f_tnl_config_params.tnl_vod_db_handle = NULL;
            }


            /* Notify client that DB is to be deleted */
            MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name, API_MDM_VOD_DB_DELETED,
                API_MDM_VOD_DB_UPDATE_SI_LANG_CHANGED,0);

            /* Delete VOD DB file */
            status = MDM_SE_DeleteData(db_file_storage_path);

            /* Reset the db and image download status */
            f_tnl_config_params.vod_control_file_schema.db_download_status = false;
            f_tnl_config_params.vod_control_file_schema.image_download_status = false;

            MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);


            /* Place a request for new db according to the new language */
            if (MDM_INVALID_CATALOGUE_ID ==  f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id[0]  && false == f_catalog_id_available )
            {
                status = MDM_TNL_RequestCatalogeId();
            }
            else if (NULL == f_tnl_config_params.thumbnail_config.index_config.mediainfo_path)
            {
                if(MDM_INVALID_CATALOGUE_ID !=  f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id[0] )
                {
                    strncpy(
                        (char*)f_tnl_config_params.vod_control_file_schema.catalogue_id,
                        (char*)f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id,
                        MDM_INT_MAX_LOCALIZATION_LEN);
                }

                MDM_LOG_INFO1(("Request for OOB media path"));
                status = MDM_TNL_RequestOOBMediaPath();
            }
            else
            {
                status = MDM_TNL_RequestCfgFile();
            }
        }
        else if((MDM_CONFIG_ADDED == config_status ) || (NULL == f_tnl_config_params.thumbnail_config.index_config.mediainfo_path))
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

                f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;


                strncpy((char*) f_tnl_config_params.vod_control_file_schema.region_id,
                        (char*)config_payload->region_config_info->region_id,
                        MDM_INT_MAX_LOCALIZATION_LEN);

                strncpy((char*) f_tnl_config_params.vod_control_file_schema.bouquet_id,
                        (char*)config_payload->region_config_info->bouquet_id,
                        MDM_INT_MAX_LOCALIZATION_LEN);
                strncpy(
                        (char*)f_tnl_config_params.vod_control_file_schema.version,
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
                        (char*)f_tnl_config_params.vod_control_file_schema.catalogue_id,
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
        else if(MDM_CONFIG_NO_CHANGES == config_status)
        {
            SYSTEMTIME_GetTime(&systemtime);
            /* Whithout any config change if we entered here before catalog_id acquired, go for catalog request This can occur very rarely where
            * we are in the random delay and Bouquet id change happened to one without catalog and then revert back to old bouquet */
           if (MDM_INVALID_CATALOGUE_ID ==  f_tnl_config_params.vod_control_file_schema.catalogue_id[0])
            {
                strncpy((char*) f_tnl_config_params.vod_control_file_schema.region_id,
                    (char*)config_payload->region_config_info->region_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);

                strncpy((char*) f_tnl_config_params.vod_control_file_schema.bouquet_id,
                    (char*)config_payload->region_config_info->bouquet_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);
                strncpy(
                    (char*)f_tnl_config_params.vod_control_file_schema.version,
                    (char*)config_payload->region_config_info->version,
                    MDM_INT_MAX_LOCALIZATION_LEN);
                status = MDM_TNL_RequestCatalogeId();
            }
            else if (NULL == f_tnl_config_params.thumbnail_config.index_config.mediainfo_path)
            {
                strncpy(
                    (char*)f_tnl_config_params.vod_control_file_schema.catalogue_id,
                    (char*)f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);

                MDM_LOG_INFO1(("Request for OOB media path"));
                status = MDM_TNL_RequestOOBMediaPath();
            }
            else if ((config_schema.db_download_status == FALSE) ||
                     (f_ondemand_request_in_progress == TRUE) ||
                    ((config_schema.next_update_time <= systemtime) ||
                      (config_schema.enc_db_download_time <
                      (systemtime -  (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime / NUMBER_OF_MILLISECONDS_PER_SEC)))))
            {
                /* If the cache is invalid - expired or no DB - Fetch the ctrl file immediately*/
                MDM_LOG_INFO1(("next update time is already past or its and On demand fetch"));
                MDM_TNL_RequestCfgFile();
            }
            else
            {
                /* If there is no change in the version or  next update time is future
                 * start monitoring
                 */
                MDM_LOG_INFO1(("No changes, go for Monitoring"));
                MDM_TNL_UpdateNextDBUpdateTime();

                MDM_TNL_StartMonitoringVODDBUpdates();

                if (config_schema.image_download_status == FALSE)
                {
                    /* If next update time is future and image download status is false means reboot happened while image caching in progress
                     * Then we should go for TOC & Image collection without downloading vod DB which is handled in  MDM_TNL_RequestVODDB
                     * Here CFG request is not required as we already have the DB in HDD */
                    status= MDM_TNL_AllocateMemForIndexConfigParams();
                    if(MDM_INT_STATUS_OK == status)
                    {
                        MDM_TNL_RequestVODDB(f_tnl_config_params.tnl_bg_session, false, false);
                    }
                }
            }
        }
    }while(false);

     MDM_LOG_FN_EXIT(status);
     return(status);
 }

 /*****************************************************************************
  *  Function Name : MDM_TNL_ValidateDBFiles
  *****************************************************************************/
  /*!
  *  \brief          Validate Index File. It will check, whether all files are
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
    MDM_VOD_CONTROL_FILE_SCHEMA      config_schema   = {0};
    uint32_t                no_of_schemas   = 0U;
    uint32_t                cfg_file_row_count   = 0U,
                            index_file_row_count = 0U;
    uint32_t                quota_available_size = 0U;
    uint8_t                 storage_file_name[MDM_TNL_MAX_TOC_FILE_NAME_LENGTH] = {0};
    uint32_t                num_of_schemas  = 0;
    uint8_t                 db_not_valid    = true;
    uint8_t                 enc_migration    = false;
    SYSTEMTIME_TIMEDATE     systemtime = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_ValidateDBFiles");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* For Ext2 support we need to check the storage status and set the storage state here */
        if(f_tnl_config_params.storage_state != MDM_STORAGE_STATE_ON)
        {
            status = MDM_SE_AnaylseStorage(f_tnl_config_params.thumbnail_config.common.toc_storage_type);
             if(MDM_INT_STATUS_OK == status)
            {
                MDM_LOG_INFO1(("MDM_STORAGE_STATE_ON"));
                f_tnl_config_params.storage_state = MDM_STORAGE_STATE_ON;
            }
        }
        if(f_del_enc_dir_on_bootup)
        {
           MDM_LOG_INFO1(("delete the ENC dir on boot up hence invalidating the db on boot up"));
           /* setting variable to ZERO , because want to delete the directory only once on boot up*/
           f_del_enc_dir_on_bootup = 0;
           /* breaking the loop hence skipping validation of DB */
           break;
        }
        /* like hdd://MDMTNL\\filename */
        sprintf(
            (char *)storage_file_name,
            "%s://%s%s%s",
            f_tnl_config_params.thumbnail_config.common.toc_storage_type,
            MDM_TNL_TOC_DIRECTORY_NAME,
            URL_SLASH_CHAR,
            MDM_VOD_CFG_DB_FILE_NAME);

        /* open the storage cfg file */
        if(MDM_INT_STATUS_OK != (status = MDM_DBE_IsFilePresent(storage_file_name)))
        {
            MDM_LOG_WARN(("vod cfg file not present storage"));
            /* like hdd://MDMTNL\\filename */
                sprintf(
                    (char *)storage_file_name,
                    "%s://%s%s%s",
                    f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                    MDM_TNL_TOC_DIRECTORY_NAME,
                    URL_SLASH_CHAR,
                    MDM_TNL_CFG_DB_FILE_NAME);
                if(MDM_INT_STATUS_OK != (status = MDM_DBE_IsFilePresent(storage_file_name)))
                {
                    MDM_LOG_WARN(("tnl cfg file not present storage"));
                   break;
                }
                else if(MDM_INT_STATUS_OK == status)
                {
                    MDM_LOG_INFO1(("copy tnl cfg to vod cfg file "));
                    /*If  vod cfg is not found and tnl cfg is found, then it is a migration scenario. The db is valid, copy the relevant data from tnl cfg to vod cfg*/
                    status == MDM_TNL_CopyTNLCfgFiletoVODCfgFile(&f_tnl_config_params.vod_control_file_schema);
                    if(MDM_INT_STATUS_OK == status)
                    {
                        enc_migration = true;
                    }
                    else
                    {
                        break;
                    }

                }
        }

        sprintf(
            (char *)storage_file_name,
            "%s://%s%s%s",
            f_tnl_config_params.thumbnail_config.common.toc_storage_type,
            MDM_TNL_TOC_DIRECTORY_NAME,
            URL_SLASH_CHAR,
            MDM_TNL_TOC_DB_FILE_NAME);

        /* open the storage toc file */
        if(MDM_INT_STATUS_OK != (status = MDM_DBE_IsFilePresent(storage_file_name)))
        {
            MDM_LOG_WARN(("toc file not present storage"));
              if(TRUE == f_tnl_config_params.req_toc_and_image_caching)
               {
                  /* For the Box enable with MDM_REQ_TOC_AND_IMAGE_CACHING need TOC DB hence
                    if not present break the loop*/
                   break;
               }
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
                /* check schema version */
                if((f_tnl_config_params.thumbnail_config.common.schema_version !=
                                config_schema.file_schema_version) ||
                     (f_tnl_config_params.thumbnail_config.common.schema_version !=
                                config_schema.db_schema_version))
                {
                    if(!enc_migration)
                    {
                    MDM_LOG_INFO1(("Version changed [mdm.cfg]:%u [db file]:%u [db schema]:%u",
                                                        f_tnl_config_params.thumbnail_config.common.schema_version,
                                                        config_schema.file_schema_version, config_schema.db_schema_version));
                    }
                   else
                   {
                            MDM_LOG_INFO1(("vod cfg is not found and tnl cfg is found. db is valid"));
                            db_not_valid = false;
                            MDM_LOG_INFO1(("Migration Scenario. no corruption in db"));
                   }
                }
                else
                {
                    /* 1. no corruption in db
                     * 2. no changes in schema version
                     */
                    db_not_valid = false;
                MDM_LOG_INFO1(("no corruption in cfg db"));
                }
            }
         }
         /* Only for project need Image caching Index file validation required*/
          if((TRUE == f_tnl_config_params.req_toc_and_image_caching)&&(false == db_not_valid))
          {
             /*Index File validation*/
             status = MDM_DBE_GetRowCountWithoutLock(
                                  f_tnl_config_params.tnl_toc_db_handle,
                                  &index_file_row_count,
                                  (uint16_t)MDM_DB_TNL_ROWCNT);
              if((MDM_INT_STATUS_OK == status ) && (index_file_row_count))
              {
                db_not_valid = false;
              }
              else
              {
                db_not_valid = true;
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

    if(db_not_valid)
    {
         if(f_tnl_config_params.tnl_toc_db_handle)
        {
            MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
            f_tnl_config_params.tnl_toc_db_handle = NULL;
        }
        if(f_tnl_config_params.tnl_cfg_db_handle)
        {
            MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);
            f_tnl_config_params.tnl_cfg_db_handle = NULL;
        }
         MDM_LOG_INFO1(("db validation failed, hence delete"));
         /* Invalid DB / no DB -  Set the unique randomisation flag if configured */
        f_is_randomisation_required = true;
        f_valid_db_file_exists = false;
        status = MDM_TNL_DeleteCache();
    }
    else
    {
        f_valid_db_file_exists = true;
        /* retrieve the data from cfg db and update in to cache */
        MDM_TNL_ReadConfigDB(&f_tnl_config_params.vod_control_file_schema, &num_of_schemas);

        /* Valid DB availability/ Subsequent boot */
        SYSTEMTIME_GetTime(&systemtime);
        if(systemtime == 0)
        {
            if(f_tnl_config_params.vod_control_file_schema.db_download_status == TRUE)
            {
                if(strncmp((const char *)f_tnl_config_params.vod_control_file_schema.lang,(const char *) f_tnl_config_params.lang, MDM_LANG_CODE_LEN) == 0)
                {
                   MDM_LOG_INFO1(("Notify DB availabilty to Client %s",f_tnl_config_params.vod_control_file_schema.db_file_name));

                   MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name, API_MDM_VOD_DB_DOWNLOADED,
                       API_MDM_VOD_DB_UPDATE_REASON_UNDEF,0);
                }
            }

             MDM_LOG_INFO1(("Register for TOT"));
            (void)CORE_RegisterNotifyTimeAvailable(MDM_TNL_TimeAvailable);
        }
        else
        {
            f_is_tot_available = true; /* As TOT is already available */
            /* If Valid DB, the randomisation timer should be based on the configured value */
            f_is_randomisation_required = true;

            /* If cache is latest - go for monitoring */
            /* Condition check for cache expiry added by Astro is causing DataProvider open DB failure as DP don't know
            * DB name since we blocked this notifcation on boot up.If versions are same we won't even request for new DB, 
            * time being f_del_enc_dir_on_bootup check is added to avoid the problem  */  
            if((f_del_enc_dir_on_bootup == 0) ||  (f_tnl_config_params.vod_control_file_schema.enc_db_download_time >
                (systemtime -  (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime / NUMBER_OF_MILLISECONDS_PER_SEC))))            
            {
                MDM_LOG_INFO1(("Latest Cache go for Monitoring"));
                /* If already DB exists in the boot up notify DB file path  to Data Provider */
                if(f_tnl_config_params.vod_control_file_schema.db_download_status == TRUE)
                {
                    /* If reboot happens immediately after language change DB deletion and CFG update didn't happen */
                    if(strncmp((const char *)f_tnl_config_params.vod_control_file_schema.lang,(const char *)f_tnl_config_params.lang, MDM_LANG_CODE_LEN) == 0)
                    {
                            MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name, API_MDM_VOD_DB_DOWNLOADED,
                            API_MDM_VOD_DB_UPDATE_REASON_UNDEF,0);
                    }
                }
            }
            else
            {
                MDM_LOG_INFO1(("Cache has expired go for acquisition"));
            }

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
    }
    MDM_LOG_FN_EXIT(status);
    return (status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_TimeAvailable
  *****************************************************************************/
  /*!
  *  \brief          This function is the callback function register with RTC to notify when Time is availabel
  *                  On Notification this function post MDM_INT_EV_TOT_AVAILABLE .
  *  \param[in]       none
  *****************************************************************************/

 void MDM_TNL_TimeAvailable(const NDS_TIME *nds_time)
 {
     uint32_t                    msg_event = 0U;
     nds_time = nds_time;
     if(!f_is_tot_time_set)
     {
        f_is_tot_time_set = true;
        msg_event = MDM_INT_EV_TOT_AVAILABLE;
        MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);
        MDM_SET_CLIENT_TYPE(msg_event, (uint8_t)MDM_CM_CLIENT_TYPE_TNL);
        MDM_PostEventToMDM(msg_event, NULL, 0U);
     }
 }

 /*****************************************************************************
  *  Function Name : MDM_TNL_DeleteCache
  *****************************************************************************/
  /*!
  *  \brief          This function delete all thumbnail information like Directory,
  *                  Index file & Config and proceed with configuration set
  *                  by Application. It stops any active session with cache manager
  *					 and initiate the Caching process.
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

    /* clear the data content */
    f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete = 0;
    f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc = 0;
    f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead = 0;
    f_tnl_config_params.unique_row_id = 0;

    f_tnl_config_params.tnl_toc_db_handle = NULL;
    f_tnl_config_params.tnl_cfg_db_handle = NULL;

    /* Delete TNL Cfg file */
    sprintf(
             (char *)db_file_name,
             "%s://%s%s%s",
             f_tnl_config_params.thumbnail_config.common.toc_storage_type,
             MDM_TNL_TOC_DIRECTORY_NAME,
             URL_SLASH_CHAR,
             MDM_VOD_CFG_DB_FILE_NAME);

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
             MDM_TNL_TOC_DIRECTORY_NAME,
             URL_SLASH_CHAR,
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
        /* Waiting for MDM_SE_DeleteDirectoryAsync response */
        f_pending_for_del_dir_response = true;

        /* if alaram has registerd, then cancel that as well */
        MDM_TNL_CancelAlarm();

        if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.tnl_bg_session)
        {
            MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
            f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
        }
    }

    f_is_caching_inprogress = false;

    /* reset all tnl downloaded information */
    memset(&f_tnl_downloaded_details, 0x00, sizeof(MDM_TNL_IMG_DOWNLOADED_DETAILS));

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_BuildCache
  *****************************************************************************/
  /*!
  *  \brief           This function creates the root tnl directory(MDMTNL), sub directories,
  *                   the VOD config and index file and initiate the Caching process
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
    SYSTEMTIME_TIMEDATE       systemtime = 0;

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
             sprintf((char *)localarray,"%s://%s%s%d", storage_type, MDM_TNL_IMAGE_DIRECTORY_NAME, URL_SLASH_CHAR, loop);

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
         memset(&f_tnl_config_params.vod_control_file_schema, 0, sizeof(MDM_VOD_CONTROL_FILE_SCHEMA));

         if(MDM_INT_STATUS_OK != (status = MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_ADD)))
         {
             MDM_LOG_FATAL(("Failed to insert data into cfg db"));
             break;
         }


        /* Valid DB availability/ Subsequent boot */
        SYSTEMTIME_GetTime(&systemtime);
        if(systemtime == 0)
        {
            MDM_LOG_INFO1(("Register for TOT"));
            (void)CORE_RegisterNotifyTimeAvailable(MDM_TNL_TimeAvailable);
        }
        else
        {
            f_is_tot_available = true; /*As TOT is already available */
             if(MDM_INT_STATUS_OK != (status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config)))
             {
                 MDM_LOG_FATAL(("Failed process configuration"));
                 break;
             }
        }
        f_tnl_num_url_retrieval_value = f_tnl_config_params.thumbnail_config.common.max_toc_req_cnt;

    }while(false);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_OpenDBFiles
  *****************************************************************************/
  /*!
  *  \brief         Opening the VOD cfg and index file in HDD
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


        if( 0U == strcasecmp(f_tnl_config_params.thumbnail_config.common.toc_storage_type,"linuxfs"))
        {
          sprintf(
             (char *)storage_file_name,
             "%s%s%s%s",
              URL_SLASH_CHAR,
             MDM_TNL_TOC_DIRECTORY_NAME,
             URL_SLASH_CHAR,
             MDM_TNL_TOC_DB_FILE_NAME);
        }
        else
        {

         sprintf(
             (char *)storage_file_name,
             "ofs://%s://%s%s%s",
             f_tnl_config_params.thumbnail_config.common.toc_storage_type,
             MDM_TNL_TOC_DIRECTORY_NAME,
             URL_SLASH_CHAR,
             MDM_TNL_TOC_DB_FILE_NAME);
        }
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

        if( 0U == strcasecmp(f_tnl_config_params.thumbnail_config.common.toc_storage_type,"linuxfs"))
        {
            sprintf(
            (char *)storage_file_name,
            "%s%s%s%s",
            URL_SLASH_CHAR,
            MDM_TNL_TOC_DIRECTORY_NAME,
            URL_SLASH_CHAR,
            MDM_VOD_CFG_DB_FILE_NAME);
        }
        else
        {

            sprintf(
            (char *)storage_file_name,
            "ofs://%s://%s%s%s",
            f_tnl_config_params.thumbnail_config.common.toc_storage_type,
            MDM_TNL_TOC_DIRECTORY_NAME,
            URL_SLASH_CHAR,
            MDM_VOD_CFG_DB_FILE_NAME);
        }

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
                MDM_LOG_INFO1((" metadata prop :%d arr_index:%d",
                    f_tnl_config_params.mdm_metadata_set_info->metadata_property_list[arr_index],arr_index));
            }
            else
            {
                temp_metadata_index = (uint32_t)((int32_t)p_metadata_list[metadata_index] -
                                     (int32_t)1000); /* MDM_MRDVR_OFFSET*/

                arr_index = (uint32_t)((int32_t)(temp_metadata_index)/MDM_BITS_IN_UINT);
                property_index = (uint32_t)((int32_t)(temp_metadata_index)%MDM_BITS_IN_UINT);

                f_tnl_config_params.mdm_metadata_set_info->metadata_property_list[arr_index + 2] |=
                                 1 << property_index; /* MDM_MRDVR_ARRAY_INDEX_OFFSET*/
                MDM_LOG_INFO1((" metadata prop :%d arr_index:%d",
                    f_tnl_config_params.mdm_metadata_set_info->metadata_property_list[arr_index + 2],arr_index));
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
        if(f_tnl_source_status != MDM_TNL_INT_STATE_SUSPEND)
        {
            /* just create only session handle */
            MDM_TNL_InitiateBGCaching(false, true, false);

            f_mdm_tnl_metadata_state = MDM_TNL_REQ_FOR_CATALOGUE_ID_IN_PROGRESS;

            status  = MDM_Utils_CreateString(
                                        (uint8_t *)"eng",
                                        f_tnl_config_params.vod_control_file_schema.bouquet_id,
                                        &sysstr_region_handle);

            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Failed to create region id system string"));
                break;
            }
            num_of_filter_params++;

            if (MDM_INVALID_VERSION != f_tnl_config_params.vod_control_file_schema.version[0])
            {
                status  = MDM_Utils_CreateString(
                                    (uint8_t *)"eng",
                                    (uint8_t *)f_tnl_config_params.vod_control_file_schema.version,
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
                if(MDM_INT_STATUS_NOT_OK == status)
                {
                    MDM_LOG_FATAL(("Requesting metaata failed for Catalogue Id 0x%X",status));
                }
                else
                {
                    f_catalog_id_available = false;
                    /* If there is a bouquet_id change from valid to inavlid  and  then to valid this has to be set with false for
                     * further processing from catalog id availabilty */
                    f_is_caching_inprogress = false;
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
            *    be started from pending list and f_tnl_source_status has not been updated as MDM_TNL_INT_STATE_SUSPEND
            *    because TNL did not created metadata session with CM at very first box boot up time.
            *    Here, TNL created BG session for rescue timer handling. Now, TNL will come to know
            *    CM is inactive by calling MDM_CM_RequestMetadata( ) and it will request for Spin down.
            *    In this case, Rescue timer may start if TNL did not get source callback with in 45 mins.
            *    Hence we are destroying BG session here */

            MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
            f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

            /* request HDD to Spin down */
            MDM_SE_ChangeStorageStatus(storage_to_be_spinned_down);

            f_tnl_is_storage_spinned_down = true;
        }
    }while(false);

    /* Destroy the session in case of api failure, so that relaunch of VOD will recover */
    if(MDM_INT_STATUS_OK != status)
    {
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
    }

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
    uint8_t                                     db_file_storage_path[MDM_TNL_MAX_TOC_FILE_NAME_LENGTH] = {0};
    API_MDM_ASSET_CONFIG_PARAMS *asset_config = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessCatalogueIdAvailabilty");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Reset the retry count */
        f_data_error_retried_count = 0;

        if((NULL != metadata_available_payload)
            && (f_tnl_config_params.storage_state != MDM_STORAGE_STATE_SUSPEND))
        {
            /* If application has set different config params while this request
             * was in progress, flush off the response and process the new config params
             */
            if(true == f_tnl_updated_cfg_params_available)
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

                f_tnl_updated_cfg_params_available = false;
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

                            if((MDM_INVALID_CATALOGUE_ID == f_tnl_config_params.vod_control_file_schema.catalogue_id[0]) ||
                                (!strcmp((char*)f_tnl_config_params.vod_control_file_schema.catalogue_id,(char*) catalogue_str)))
                            {
                                MDM_LOG_INFO1(("No Change in Catalogue Id"));
                            }
                            else
                            {
                                catalogue_id_changed = true;
                            }
                            f_catalog_id_available = true;
                            strncpy((char*)f_tnl_config_params.vod_control_file_schema.catalogue_id,(char*) catalogue_str,MDM_INT_MAX_LOCALIZATION_LEN);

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

                            if(true == IS_RCMD_DB_DLD_REQ())
                            {
                                asset_config = (API_MDM_ASSET_CONFIG_PARAMS *)event_payload;
                                asset_config->asset_property = f_uxp_db_info.uxp_request_params.asset_property;
                                asset_config->asset_type = f_uxp_db_info.uxp_request_params.asset_type;
                                SET_RCMD_DB_DLD_REQ(false);
                                mdm_status = MDM_TNL_ProcessAssetConfigForRecommendDBDownload(asset_config);
                                if(MDM_INT_STATUS_NOT_OK == mdm_status)
                                {
                                    MDM_LOG_FATAL(("Requesting Recommendation DB failed"));
                                }
                            }
                            /* If there is change in the catalogue id,
                             * flush off the data
                             */
                            if(catalogue_id_changed)
                            {
                                /* DB file name to be deleted */
                                sprintf(
                                     (char *)db_file_storage_path,
                                     "%s://%s%s%s",
                                     f_tnl_config_params.thumbnail_config.common.image_storage_type,
                                     MDM_TNL_TOC_DIRECTORY_NAME,
                                     URL_SLASH_CHAR,
                                     f_tnl_config_params.vod_control_file_schema.db_file_name);

                                /* Close the DB before we delete it. */
                                if (f_tnl_config_params.tnl_vod_db_handle)
                                {
                                    MDM_DBE_CloseDB(f_tnl_config_params.tnl_vod_db_handle);
                                    f_tnl_config_params.tnl_vod_db_handle = NULL;
                                }

                                /* Delete VOD DB file */
                                mdm_status = MDM_SE_DeleteData(db_file_storage_path);

                                /* Reset the db and image download status */
                                f_tnl_config_params.vod_control_file_schema.db_download_status = false;
                                f_tnl_config_params.vod_control_file_schema.image_download_status = false;
                                MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);
                            }

                            MDM_LOG_INFO1(("Request OOB Media path"));

                            /* Assume, Already TNL caching started and CM is in-progress of collection TOC
                             * In this case, if application again call config with different bouquet id, then
                             * TNL collect catalogue_id using new boquet and also there is no change in
                             * catalogue_id. So, TNL should not trigger CM for TOC collection.
                             * So, we are serializing TOC collection flow here
                             */
                            if(f_is_caching_inprogress == false)
                            {
                                /* mark tnl progress as true */
                                f_is_caching_inprogress = true;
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
    SYSTEMTIME_TIMEDATE             systemtime = 0;
     uint32_t                   next_update_time = 0;
    uint32_t                    cfg_retry_interval = 0U;
    uint32_t                    cfg_count = 0U;
    bool                        storage_to_be_spinned_down = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_RetryOnDataError");
    MDM_LOG_FN_ENTRY();

    if(f_tnl_source_status != MDM_TNL_INT_STATE_SUSPEND)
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
        if(true == f_tnl_updated_cfg_params_available)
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

            f_tnl_updated_cfg_params_available = false;
            f_data_error_retried_count = 0;

            mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
        }
        else
        {
            cfg_count = f_tnl_config_params.thumbnail_config.index_config.retry_count;
            cfg_retry_interval = f_tnl_config_params.thumbnail_config.index_config.retry_interval;

            MDM_LOG_INFO1(("Cfg: retry_count %u retry_interval %u data_error_retried_count %u for event 0x%X",
                                    cfg_count,cfg_retry_interval,f_data_error_retried_count, (event & MDM_TNL_EVENT_MASK)));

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
            if(f_data_error_retried_count != cfg_count)
            {
                if(MDM_INT_EV_CATALOGUE_ERROR == (event & MDM_TNL_EVENT_MASK))
                {
                     timer_events = MDM_TIMER_EVENTS_CHECK_FOR_CATALOGUE_DATA_ERROR;
                     /* In order to handle bouquet change while retries are going on this state has to be set properly */
                     f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_CATALOGUE_ID_REQUEST;

                }
                else if(MDM_INT_EV_OOB_DATA_ERROR == (event & MDM_TNL_EVENT_MASK))
                {
                     timer_events = MDM_TIMER_EVENTS_CHECK_FOR_OOB_DATA_ERROR;
                     f_mdm_tnl_metadata_state = MDM_TNL_PENDING_FOR_OOB_MEDIA_PATH_REQUEST;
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
                    mdm_status = MDM_Alarmset(
                                             cfg_retry_interval,
                                             (uint32_t)&f_tnl_config_params.alarm_payload,
                                             &f_tnl_config_params.alarm_handle,
                                             (SYSTEMALARM_Callback)MDM_AlarmCallback);
                    if (MDM_INT_STATUS_OK != mdm_status)
                    {
                         MDM_LOG_FATAL(("Failed to Set alaram for retrying "));
                    }
                    else
                    {
                         f_data_error_retried_count++;
                    }
                }
            }
            else if(f_data_error_retried_count == cfg_count)
            {
                f_is_fixed_update_time_set = false;
                f_is_randomised_update_time_set = false;
                MDM_LOG_INFO1(("Retries completed set the next update time"));
                MDM_TNL_UpdateNextDBUpdateTime();

                /* Before setting for updates, request HDD for Spin down */
                storage_to_be_spinned_down = true;

                /* If data request retried for configured value,
                 * reset the mdm state and set timer for update
                 */
                f_mdm_tnl_metadata_state = MDM_TNL_METADATA_STATE_COMPLETE;

                timer_events = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;

                f_data_error_retried_count = 0;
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

                    f_is_caching_inprogress = false;

                    /* destroy the CM session handle for TNL to avoid rescue timer callback from CM */
                    MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
                    f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

                    cfg_retry_interval = f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout;

                    if(f_tnl_config_params.vod_control_file_schema.next_update_time !=0 )
                    {
                         if(SYSTEMTIME_STATUS_OK ==SYSTEMTIME_GetTime(&systemtime))
                        {
                            if(systemtime < f_tnl_config_params.vod_control_file_schema.next_update_time)
                            {
                                next_update_time =( f_tnl_config_params.vod_control_file_schema.next_update_time - systemtime) * NUMBER_OF_MILLISECONDS_PER_SEC;
                                if(next_update_time < f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout )
                                {
                                    cfg_retry_interval = next_update_time ;
                                }
                            }
                        }
                    }

                    /* If it reaches max retries and still a failure, set the timer for update scenario timeout.*/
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

        f_tnl_is_storage_spinned_down = true;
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
 * \brief           Requesting OOB media path from CMDC server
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
        if(f_tnl_source_status != MDM_TNL_INT_STATE_SUSPEND)
        {
            /* just create only session handle */
            MDM_TNL_InitiateBGCaching(false, true, false);

            f_mdm_tnl_metadata_state = MDM_TNL_REQ_FOR_OOB_MEDIA_PATH_IN_PROGRESS;

            /*Convert the region to a sytem string and make a OOB request*/
            status  = MDM_Utils_CreateString(
                                            (uint8_t *)"eng",
                                            (uint8_t *)f_tnl_config_params.vod_control_file_schema.region_id,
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

    /* Destroy the session in case of api failure, so that relaunch of VOD will recover*/
    if(MDM_INT_STATUS_OK != status)
    {
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
    }

    /* If Source is inactive, spin down the disk */
    if(storage_to_be_spinned_down)
    {
        /*  Very first box boot up time, CHL got priority and it will do collection
         *  and TNL kept in pending list. In this time, if we remove ethernet,
         *  CM will post msg to CHL as collection completed. In this case, TNL collection will
         *  be started from pending list and f_tnl_source_status has not been updated as MDM_TNL_INT_STATE_SUSPEND
         *  because TNL did not created metadata session with CM at very first box boot up time.
         *  Here, TNL created BG session for rescue timer handling. Now, TNL will come to know
         *  CM is inactive by calling MDM_CM_RequestMetadata( ) and it will request for Spin down.
         *  In this case, Rescue timer may start if TNL did not get source callback with in 45 mins.
         *  Hence we are destroying BG session here */

         MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
         f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

        /* request HDD to Spin down */
        MDM_SE_ChangeStorageStatus(storage_to_be_spinned_down);
        f_tnl_is_storage_spinned_down = true;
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
    API_MDM_OOB_INFO                                oob_info_ptr = {0};
    API_MDM_DATA                                    mdm_data_ptr;
    SYSTEM_STATUS                                   sys_status = SYSTEMSTRING_STATUS_FAILED;
    uint32_t                                        num_of_metadata_properties = 0U;
    uint32_t                                        byte_length = 0U;
    uint32_t                                        actual_length = 0U;
    uint32_t                                        num_of_objects = 0U;
    uint32_t                                        start_index = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessOOBPathAvailability");
    MDM_LOG_FN_ENTRY();

    do
    {
        if((NULL == metadata_available_payload)
            || (f_tnl_config_params.storage_state == MDM_STORAGE_STATE_SUSPEND))
        {
            MDM_LOG_ERROR(("metadata_available_payload info is NULL"));
            break;
        }

        f_data_error_retried_count = 0;

        MDM_LOG_INFO1(("Config params available state %u",f_tnl_updated_cfg_params_available));

        /* If application has set different config params while this request
         * was in progress, flush off the response and process the new config params
         */
        if(true == f_tnl_updated_cfg_params_available)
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

            f_tnl_updated_cfg_params_available = false;

            mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);

            break;
        }
        do
        {
            metadata_obj_info.metadata_prop_type = API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER;
            metadata_obj_info.metadata_retrieval_type = API_MDM_RETRIEVAL_TYPE_OOB_TUNNEL;

            /* Retrieve the number of objects for OOB media path */
            mdm_status = MDM_CM_RetrieveAssetObjectCount(
                                                metadata_available_payload->session_handle,
                                                metadata_available_payload->client_src_handle,
                                                &metadata_obj_info,
                                                &num_of_objects);


            MDM_LOG_INFO1(("number of objects for OOB media path 0x%X",num_of_objects));

            if((MDM_INT_STATUS_OK != mdm_status) ||
                (num_of_objects == 0))
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                MDM_LOG_ERROR(("Retrieving objects for OOB media path failed"));
                break;
            }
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

            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Retrieving handles for OOB media path failed 0x%X",mdm_status));

                MDM_CTRL_FreeMemory(object_handle);
                object_handle = NULL;
                break;
            }
            num_of_metadata_properties = num_of_objects;

            metadata_in_params.num_of_elements = &num_of_metadata_properties;
            metadata_in_params.start_index = start_index;
            metadata_in_params.p_object_handle = object_handle;

            mdm_data_ptr.metadata_property_type = API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER;

            mdm_data_ptr.request_data_ptr.p_oob_info = &oob_info_ptr;
            mdm_data_ptr.request_data_ptr.p_oob_info->server_type =
                f_tnl_config_params.thumbnail_config.common.oob_server_type;

            metadata_out_params.p_data = &mdm_data_ptr;
            metadata_out_params.num_of_assets = &num_of_metadata_properties;

            /* Retrieve the metadata for OOB media */
            mdm_status = MDM_CM_RetrieveMetadata(
                                        metadata_available_payload->session_handle,
                                        metadata_available_payload->client_src_handle,
                                        &num_of_metadata_properties,
                                        &metadata_in_params,
                                        &metadata_out_params);
            if(MDM_INT_STATUS_OK != mdm_status)
                        {
                MDM_LOG_ERROR(("Failed to retrieve metadata"));
                break;
            }

            sys_status = SYSTEMSTRING_GetByteLength(
                            oob_info_ptr.url_path,
                                            SYSTEMSTRING_ENCODING_UTF8,
                                            &byte_length);
            if(SYSTEMSTRING_STATUS_OK != sys_status)
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;

                SYSTEMSTRING_Destroy(mdm_data_ptr.request_data_ptr.p_oob_info->url_path);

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

                SYSTEMSTRING_Destroy(mdm_data_ptr.request_data_ptr.p_oob_info->url_path);

                break;
            }
            memset(f_tnl_config_params.thumbnail_config.index_config.mediainfo_path, 0, (byte_length + 1));

            sys_status  = SYSTEMSTRING_GetBytes(
                        oob_info_ptr.url_path,
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        byte_length,
                                        &actual_length,
                                        f_tnl_config_params.thumbnail_config.index_config.mediainfo_path);

            if((SYSTEMSTRING_STATUS_OK != sys_status) ||
                (actual_length != byte_length))
            {
                    MDM_CTRL_FreeMemory(f_tnl_config_params.thumbnail_config.index_config.mediainfo_path);
                    f_tnl_config_params.thumbnail_config.index_config.mediainfo_path = NULL;

                SYSTEMSTRING_Destroy(mdm_data_ptr.request_data_ptr.p_oob_info->url_path);

                mdm_status = MDM_INT_STATUS_NOT_OK;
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
            SYSTEMSTRING_Destroy(mdm_data_ptr.request_data_ptr.p_oob_info->url_path);
        } while (false);

        /* Clean up the resources used. */
        MDM_CTRL_FreeMemory(object_handle);
        object_handle = NULL;

                            /* Clear response for the OOB Request */
        if (MDM_INT_STATUS_NOT_OK == MDM_CM_ClearMetadata(
                                                metadata_available_payload->session_handle,
                                                metadata_available_payload->client_src_handle,
                                                MDM_MDA_DESTROY_TYPE_BOTH))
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

        if (MDM_INT_STATUS_OK == mdm_status)
        {
            /* mark the status as complete once every thing get success */
           f_mdm_tnl_metadata_state = MDM_TNL_METADATA_STATE_COMPLETE;
           mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
        }
        else
        {
            /*
             * If On Demand request was in progress, cancel the resources allocated with it.
             */
            if(f_ondemand_request_in_progress)
            {
                f_ondemand_request_in_progress = false;

                /* If the On demand fetch timer is active, cancel the alarm */
                MDM_TNL_CancelAlarm();

                /* Restore back the retrial count */
                MDM_CM_UpdateConfigParams(
                                MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                                f_tnl_config_params.tnl_bg_session,
                                (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));
            }

            MDM_LOG_ERROR(("Retrieving metadata for OOB media path failed"));
            MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_STATUS_UNDEF, API_MDM_VOD_DB_UPDATE_OOB_FAILED,0);

            f_is_caching_inprogress = false;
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
 *                  to initiate backgrounnd caching. First the VOD Control file is requested
 *                  and if the control file version differs with the one available
 *                  in cache, the new version of VOD DB & URL's are downloaded.
 *
 * \param[in]       version_file_acquired - if false the config params set with CM
 *                          are for acquiring the version config file
 *                                          if true the config params set with CM
 *                          are for acquiring the media list file
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_InitiateBGCaching(bool version_file_acquired, bool only_create_session, bool vod_db_download_required)
{
    MDM_INT_STATUS               status             = MDM_INT_STATUS_OK;
    MDM_CM_FILTER_PARAM *        filter_params      = NULL;
    MDM_CM_FILTER_PARAM *        temp_params        = NULL;
    MDM_CM_FILTER_PARAM          del_params         = {0};
    uint32_t                     conf_retrial_count = 0UL;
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
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.hostavail= (f_stb_cdnserv_aliasId == NULL) ? false : true;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.host = f_stb_cdnserv_aliasId;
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
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.hostavail= (f_stb_cdnserv_aliasId == NULL) ? false : true;
            f_tnl_config_params.tnl_index_config_params->asset_dwld_data.host = f_stb_cdnserv_aliasId;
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

        /* Update the retrial count to 0 to avoid retrials during failure for
         * on demand DVOD DB fetch request
         */
        if(f_ondemand_request_in_progress)
        {
            MDM_CM_UpdateConfigParams(
                                MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                                f_tnl_config_params.tnl_bg_session,
                                (void*)(&conf_retrial_count));
        }

        if (vod_db_download_required)
        {
            status = MDM_CM_StartDownload(f_tnl_config_params.tnl_bg_session,
                MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Initiating BG TNL acquisition failed"));
                break;
            }
        }
        else
        {
            status = MDM_CM_InitiateTOCAndImageCollection(f_tnl_config_params.tnl_bg_session,
                f_tnl_config_params.vod_control_file_schema.db_file_name );
        }
    }while(false);

    /* Destroy the session in case of api failure, so that relaunch of VOD will recover */
    if(MDM_INT_STATUS_OK != status)
    {
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
    }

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
 *  Function Name : MDM_TNL_InitiateBGCachingForSecondarySession
 *****************************************************************************/
/*!
 * \brief           Create TNL BG secondary session with CM and set the configuration with CM
 *                  to initiate backgrounnd caching. Only the VOD Control file is requested
 *                  and if the control file version differs with the one available
 *                  in cache, the new version of VOD DB & URL's are downloaded
 *                  with the primary session itself. Secondary session is used only if primary session
 *                  is in use(in toc & image collection) and to download the ctrlfile alone.If there is no
 *                  change in DB, we won't disturb the primary session at all.
 *
 * \param[in]    None
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                     MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_InitiateBGCachingForSecondarySession()
{
    MDM_INT_STATUS                       status                 = MDM_INT_STATUS_OK;
    MDM_CM_FILTER_PARAM *           filter_params     = NULL;
    MDM_CM_FILTER_PARAM *           temp_params     = NULL;
    MDM_CM_FILTER_PARAM              del_params      = {0};


    MDM_DECLARE_FUNCTION("MDM_TNL_InitiateBGCachingForSecondarySession");
    MDM_LOG_FN_ENTRY();
    do
    {
        if(MDM_CM_INVALID_SESSION_HANDLE == f_tnl_config_params.tnl_bg_secondary_session)
        {
            status = MDM_CM_CreateSession(
                                        MDM_CM_CLIENT_TYPE_TNL,
                                        MDM_CM_SESSION_TYPE_TOC,
                                        &f_tnl_config_params.tnl_bg_secondary_session);

            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("tnl create Session failed"));
                break;
            }
            /* call this api to register callbacks and sql query index  with CM */
            status = MDM_TNL_InitConfigParamsForTNLAcquisition(f_tnl_config_params.tnl_bg_secondary_session);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_FATAL(("Init config params for acquisition failed"));
                break;
            }
        }
        else
        {
            /* Not expected in case of secondary session */
            MDM_LOG_FATAL(("Session handle is already there :0x%X", f_tnl_config_params.tnl_bg_secondary_session));
        }

        if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                                    sizeof(MDM_CM_FILTER_PARAM),
                                                    (void**)&filter_params))
        {
            MDM_LOG_FATAL(("memory alloc failed for filter_param"));
            break;
        }

        temp_params = filter_params;

        /* Delete old filters */
        filter_params->action_type  = MDM_CM_ACTION_TYPE_DELETE;
        del_params = *filter_params;
        MDM_CM_SetFilterParam(f_tnl_config_params.tnl_bg_secondary_session, &del_params, 1);

        filter_params->action_type = MDM_CM_ACTION_TYPE_ADD;
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.timeout =  f_tnl_config_params.thumbnail_config.index_config.retry_count;
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.buffer_to_ofs = true;
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.hostavail= false;
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.host = NULL;
        MDM_SET_FLAG(f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.req_type = MDM_MDA_HTTP_REQ_TYPE_START;

        MDM_SET_FLAG(f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);
        MDM_SET_FLAG(f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER);
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.max_buffer_size =
                f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.max_buffer_size;
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.alignment_size = 0;
        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.num_auto_redirect =
                            f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect;

        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.file_buffer_4k_unaligned =
                    f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned;

        f_tnl_config_params.tnl_secondary_session_params->asset_dwld_data.file_buffer =
            f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer;

        filter_params->source_data  = (void*)f_tnl_config_params.tnl_secondary_session_params;

        /* set all application config param with CM at once */
        status = MDM_CM_SetFilterParam(
                                            f_tnl_config_params.tnl_bg_secondary_session,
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
                                    f_tnl_config_params.tnl_bg_secondary_session,
                                    MDM_CM_DOWNLOAD_TYPE_CFG);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Initiating BG TNL acquisition failed"));
            break;
        }
    }while(false);
    /* Destroy the session in case of api failure, so that relaunch of VOD will recover */
    if(MDM_INT_STATUS_OK != status)
    {
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
  *  Function Name : MDM_TNL_RequestCfgFile
  *****************************************************************************/
 /*!
  * \brief           Requesting ctrlfile from ENC .
  *                    Note: Request will go with secondary session if primary session is busy in
  *                     the process of toc & image collection.
  *
  *  \param[in]   None
  *
  * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
  *                     MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RequestCfgFile()
{
    MDM_INT_STATUS          mdm_status      = MDM_STATUS_NOT_OK;
    uint32_t                         file_path_size   = 0U;

    MDM_DECLARE_FUNCTION("MDM_TNL_RequestCfgFile");
    MDM_LOG_FN_ENTRY();

    if( f_tnl_config_params.tnl_bg_secondary_session != MDM_CM_INVALID_SESSION_HANDLE)
    {
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_secondary_session);
        f_tnl_config_params.tnl_bg_secondary_session = MDM_CM_INVALID_SESSION_HANDLE;
    }

     if(f_toc_and_imagecaching_inprogress == false)
    {
        mdm_status = MDM_TNL_AllocateMemForIndexConfigParams();

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            memset(f_tnl_config_params.tnl_index_config_params->data_to_be_acquired, 0, file_path_size);

            sprintf(
                (char*)f_tnl_config_params.tnl_index_config_params->data_to_be_acquired,
                "%s/ctrlfile.json",
                f_tnl_config_params.thumbnail_config.index_config.mediainfo_path);

            if (TRUE == MDM_CLIENT_Common_IsSuffixReq())
            {
                MDM_TNL_AddParamToURI((uint8_t *)f_tnl_config_params.tnl_index_config_params->data_to_be_acquired);
            }
            MDM_LOG_INFO1((" Config file name :%s",f_tnl_config_params.tnl_index_config_params->data_to_be_acquired));

            mdm_status = MDM_TNL_InitiateBGCaching(false, false, true);
        }
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_WARN(("setting cache configuration failed"));
        }
    }
    else
    {
        file_path_size = (strlen((char*)f_tnl_config_params.thumbnail_config.index_config.mediainfo_path) + 15);
        if(NULL != f_tnl_config_params.tnl_secondary_session_params)
        {
            if(NULL != f_tnl_config_params.tnl_secondary_session_params->data_to_be_acquired)
            {
                MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_secondary_session_params->data_to_be_acquired);
                f_tnl_config_params.tnl_secondary_session_params->data_to_be_acquired = NULL;
            }
            MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_secondary_session_params);
            f_tnl_config_params.tnl_secondary_session_params = NULL;
        }

        mdm_status = MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_HTTP_DATA_FOR_ASSET_REQ),
                                        (void**)&(f_tnl_config_params.tnl_secondary_session_params));
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("memory alloc failed for src_data"));
        }
        else
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                                file_path_size,
                                                (void **)&f_tnl_config_params.tnl_secondary_session_params->data_to_be_acquired);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_secondary_session_params);
                f_tnl_config_params.tnl_secondary_session_params = NULL;
                MDM_LOG_ERROR(("Failed to Allocate a Memory while retrieveing urlpath"));
            }
        }

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            memset(f_tnl_config_params.tnl_secondary_session_params->data_to_be_acquired, 0, file_path_size);

            sprintf(
                (char*)f_tnl_config_params.tnl_secondary_session_params->data_to_be_acquired,
                "%s/ctrlfile.json",
                f_tnl_config_params.thumbnail_config.index_config.mediainfo_path);

            MDM_LOG_INFO1((" Config file name :%s",f_tnl_config_params.tnl_secondary_session_params->data_to_be_acquired));

            mdm_status = MDM_TNL_InitiateBGCachingForSecondarySession();
        }
        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            MDM_LOG_WARN(("setting cache configuration failed"));
        }

    }
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        f_tnl_config_params.tnl_index_file_type = MDM_TNL_INDEX_FILE_TYPE_CTRL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_UpdateNextDBUpdateTime
 *****************************************************************************/
/*!
 * \brief            Updates the next update time.
 *                     If there are no db updates, will update the config Db itself
 *
 *  \param[in]      none
 *
 * \return          None
 *****************************************************************************/
static void MDM_TNL_UpdateNextDBUpdateTime(void)
{
    SYSTEMTIME_TIMEDATE             systemtime = 0;
    uint32_t         rand_time      = 0U;

    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateNextDBUpdateTime");
    MDM_LOG_FN_ENTRY();

    /*this function is always called after TDT acqisition; so SYSTEMTIME_GetTime status is ignored*/
    SYSTEMTIME_GetTime(&systemtime);

    if(f_tnl_config_params.fixed_monitoring_time_reqd)
    {
        /* Error validation for next_update_time */

        /* Add the Random number with the next_update_time to avoid all the STB going
         * together to server for the ENC DB download*/
        MDM_LOG_INFO1(("f_is_randomisation_required %d system_time %d",f_is_randomisation_required,systemtime));

        /* Incase of invalid DB / cached expired , the randomisation should be based
         * on the configured value, subsequent monitoring should be fixed "Y" hours
         */
        if(f_is_randomisation_required == true)
        {
            if(f_is_randomised_update_time_set == false)
            {
                MDM_TNL_RandomNumberGenerator(&rand_time);
                rand_time = rand_time/NUMBER_OF_MILLISECONDS_PER_SEC;
                f_tnl_config_params.vod_control_file_schema.next_update_time = systemtime + rand_time;
                MDM_LOG_INFO1(("next_update_time:%u,rand_time %d",f_tnl_config_params.vod_control_file_schema.next_update_time,rand_time));
                f_random_number = 0;
                f_is_randomisation_required = false;
                f_is_randomised_update_time_set = true;
            }
        }
        else
        {
            /* If there is any change in Language/ Catalogue Id /On Demand VOD DB Query,
             * once the fixed next_update_time is set, there will be no change in the
             * in the next_update_time till box reboots
             */
            if(f_is_fixed_update_time_set == false)
            {
                if(!f_is_randomised_update_time_set)
                {
                    /* No randomisation required */
                    f_tnl_config_params.vod_control_file_schema.next_update_time +=
                                            (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime / NUMBER_OF_MILLISECONDS_PER_SEC);
                    f_is_fixed_update_time_set = true;
                }
            }
        }
        MDM_LOG_INFO1((" VOD DB next_update_time %u",f_tnl_config_params.vod_control_file_schema.next_update_time));
    }
    else
    {
        if(f_vod_db_control_file_params.next_update_time > (systemtime +  SYSTEMTIME_SECS_IN_DAY))
        {
            f_tnl_config_params.vod_control_file_schema.next_update_time = systemtime +  SYSTEMTIME_SECS_IN_DAY;
        }
        else if(f_vod_db_control_file_params.next_update_time < systemtime) /* Past Time */
        {
            f_tnl_config_params.vod_control_file_schema.next_update_time = systemtime + ( f_tnl_config_params.thumbnail_config.index_config.index_monitor_timeout / NUMBER_OF_MILLISECONDS_PER_SEC) ;
        }
        else
        {
            f_tnl_config_params.vod_control_file_schema.next_update_time = f_vod_db_control_file_params.next_update_time;
        }

        /* Add the Random number with the next_update_time To avoid all the STB going together to server for the ENC DB download*/
        MDM_TNL_RandomNumberGenerator(&rand_time);
        rand_time = rand_time/NUMBER_OF_MILLISECONDS_PER_SEC;
        MDM_LOG_INFO1(("next_update_time:%u,rand_time %d",f_tnl_config_params.vod_control_file_schema.next_update_time,rand_time));
        f_tnl_config_params.vod_control_file_schema.next_update_time += rand_time;
        f_random_number = 0;
    }

    /* Update the next update time in VOD_CFG.DB. If If db version changes,  VOD_CFG.DB will get updated with more details on download success */
    MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RequestVODDB
 *****************************************************************************/
/*!
 * \brief               Request for VOD DB or initiate TOC & Image Collection
 *
 *  \param[in]      session_handle - To determine to halt the primary session as we find DB update
 *                        with secondary session
 *
 *
 * \return             MDM_INT_STATUS_OK       if all filter params are set successfully
 *                        MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RequestVODDB(uint32_t session_handle,
                                           bool vod_db_download_required,
										   bool on_cfg_avail)
{
    char *                          temp_ptr;
    MDM_INT_STATUS        mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t file_path_size = 0;
    MDM_TNL_ALARM*  alarm_handle   = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_RequestVODDB");
    MDM_LOG_FN_ENTRY();

    do
    {

        if(vod_db_download_required)
        {
            f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB = f_vod_db_control_file_params.vod_file_data.file_size_in_bytes;

            /* Extracts the db file name from the url */
            temp_ptr = strrchr((const char *)f_vod_db_control_file_params.vod_file_data.file_uri, '/' ) ;
            if(temp_ptr == NULL)
            {
                    MDM_LOG_ERROR(("Failed to get db file name from file uri "));
                    break;
            }
            temp_ptr++;

            MDM_LOG_INFO1((" DB file name:%s", temp_ptr));
            if(strlen(temp_ptr) > MDM_VOD_DB_NAME_LENGTH)
            {
                    MDM_LOG_ERROR(("Exceeds db file name Length "));
                    break;
            }
            memset(f_new_db_file_name, 0x00, MDM_VOD_DB_NAME_LENGTH);
            memcpy(f_new_db_file_name, temp_ptr, (strlen(temp_ptr) ));

            memset(f_tnl_config_params.toc_param_data->toc_storage_path, 0X00, sizeof(f_tnl_config_params.toc_param_data->toc_storage_path));
            sprintf(
                        (char*)f_tnl_config_params.toc_param_data->toc_storage_path,
                        "%s://%s%s%s",
                       f_tnl_config_params.thumbnail_config.common.image_storage_type,
                       MDM_TNL_TOC_DIRECTORY_NAME,
                       URL_SLASH_CHAR,
                       f_new_db_file_name);

            MDM_CM_UpdateStoragePath(f_tnl_config_params.tnl_bg_session, f_tnl_config_params.toc_param_data->toc_storage_path);

            if(NULL != f_tnl_config_params.tnl_index_config_params->data_to_be_acquired)
            {
                MDM_CTRL_FreeMemory(f_tnl_config_params.tnl_index_config_params->data_to_be_acquired);
                f_tnl_config_params.tnl_index_config_params->data_to_be_acquired = NULL;
               if (TRUE == MDM_CLIENT_Common_IsSuffixReq())
               {
                   MDM_TNL_AddParamToURI(f_vod_db_control_file_params.vod_file_data.file_uri);
               }
            }

            file_path_size = (strlen((char *)f_vod_db_control_file_params.vod_file_data.file_uri) + 1);
            mdm_status = MDM_CTRL_AllocateMemory(file_path_size,
                                                (void **)&f_tnl_config_params.tnl_index_config_params->data_to_be_acquired);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Failed to Allocate Memory for [%s]",
                    f_vod_db_control_file_params.vod_file_data.file_uri));
                break;
            }

            memset(f_tnl_config_params.tnl_index_config_params->data_to_be_acquired, 0, file_path_size);
            memcpy(
                f_tnl_config_params.tnl_index_config_params->data_to_be_acquired,
                f_vod_db_control_file_params.vod_file_data.file_uri,
               file_path_size);

            MDM_LOG_INFO1(("Media info file name %s",f_tnl_config_params.tnl_index_config_params->data_to_be_acquired));

            MDM_LOG_INFO1(("file db version different HE version: %d stb db version:%d",
                f_vod_db_control_file_params.vod_file_data.db_version, f_tnl_config_params.vod_control_file_schema.db_version));

            /* For safer side before acquiring a new DB we are closing the DB */
            if(f_tnl_config_params.tnl_vod_db_handle)
            {
                MDM_DBE_CloseDB(f_tnl_config_params.tnl_vod_db_handle);
                f_tnl_config_params.tnl_vod_db_handle = NULL;
            }

            /* If the ctrlfile is downloded using secondary session then need to halt the primary session as well as secondary session */
            if(session_handle == f_tnl_config_params.tnl_bg_secondary_session)
            {
                MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_secondary_session);
                f_tnl_config_params.tnl_bg_secondary_session = MDM_CM_INVALID_SESSION_HANDLE;
                MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
                f_tnl_config_params.tnl_bg_session= MDM_CM_INVALID_SESSION_HANDLE;
            }
            f_db_download_in_progress = true;
        }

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

        memset(f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned, 0 ,
            (f_tnl_config_params.thumbnail_config.index_config.max_buffer_size + SAM_SECTOR_ALIGNMENT + 1));

        /*lint -save -e79 -e64 */
        f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer =
                            (uint8_t*)((unsigned int)f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned + \
                            SAM_SECTOR_ALIGNMENT - \
                            (((unsigned int)f_tnl_config_params.media_url_data.asset_dwld_data.file_buffer_4k_unaligned) % SAM_SECTOR_ALIGNMENT));
        /*lint -restore*/


        /* Reset all url_retrieval info */
        f_tnl_config_params.url_rertrieval_info.rec_index = 1;
        f_tnl_config_params.url_rertrieval_info.row_count = 0;
        f_tnl_config_params.url_rertrieval_info.row_count = 0;

        /* need to read the file as because version got changed */
        f_tnl_config_params.media_url_data.asset_dwld_data.read_from_file = true;

        /* reset the variable which are related to mlist file */
        f_tnl_config_params.media_url_data.asset_dwld_data.FileReadComplete =0;
        f_tnl_config_params.media_url_data.asset_dwld_data.iterLoc=0;
        f_tnl_config_params.media_url_data.asset_dwld_data.chunkRead=0;

        f_toc_and_imagecaching_inprogress = true;
        if((on_cfg_avail == FALSE) || (vod_db_download_required == TRUE) )
        {
            mdm_status = MDM_TNL_InitiateBGCaching(true, false, vod_db_download_required);

            if (mdm_status == MDM_INT_STATUS_OK)
            {
                /* If the request is for On Demand query, timer should be set as per the config value */
                MDM_LOG_INFO1(("f_ondemand_request_in_progress %u", f_ondemand_request_in_progress));
                if(f_ondemand_request_in_progress)
                {
                    mdm_status =  MDM_CTRL_AllocateMemory(
                                                sizeof(MDM_TNL_ALARM),
                                                (void**)&alarm_handle);
                    if(MDM_INT_STATUS_OK == mdm_status)
                    {
                        f_tnl_config_params.alarm_payload.client_type     = (uint32_t) MDM_CM_CLIENT_TYPE_TNL;
                        f_tnl_config_params.alarm_payload.client_user_tag = (uint32_t)alarm_handle;
                        alarm_handle->evt_msg         = (uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_ONDEMAND_VOD_DB_REQUEST;

                        f_tnl_config_params.alarm_handle = 0;

                        mdm_status = MDM_Alarmset(
                                                  f_tnl_config_params.ondemand_db_timeout_val,
                                                  (uint32_t)&f_tnl_config_params.alarm_payload,
                                                  &f_tnl_config_params.alarm_handle,
                                                  (SYSTEMALARM_Callback)MDM_AlarmCallback);

                        if(MDM_INT_STATUS_OK != mdm_status)
                        {
                            MDM_LOG_ERROR(("Setting alarm for on demand db request failed"));
                            MDM_CTRL_FreeMemory(alarm_handle);
                            alarm_handle = NULL;
                        }
                    }
                    else
                    {
                        MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_TNL_ALARM)));
                    }
                  }
            }
            else
            {
               MDM_LOG_ERROR((" InitiateBGCaching request failed"));
            }

            if(MDM_INT_STATUS_OK == mdm_status)
            {
                f_tnl_config_params.tnl_index_file_type = MDM_TNL_INDEX_FILE_TYPE_VOD;
            }
        }
        else
        {
            /*As DB is already available and just going for toc & image collectection start montioring on VOD DB */
            MDM_TNL_StartMonitoringVODDBUpdates();
            mdm_status = MDM_CM_InitiateTOCAndImageCollection(f_tnl_config_params.tnl_bg_session,
                            f_tnl_config_params.vod_control_file_schema.db_file_name );
        }
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_WARN(("setting cache configuration failed"));
        }
    }while(false);


    if(MDM_INT_STATUS_OK != mdm_status)
    {
        f_db_download_in_progress = false;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);

}



 /*****************************************************************************
 *  Function Name : MDM_TNL_HandleCfgFileAvailability
 *****************************************************************************/
/*!
 * \brief           Processing the VOD Control file Availablity
 *
 *  \param[in]      event_payload - payload contating the MDA handle and CM session handle
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_HandleCfgFileAvailability(void* event_payload)
{
    MDM_INT_STATUS              	mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO* asset_info =
    (MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO*)event_payload;
    MDM_VOD_DB_CONTROL_FILE_PARAMS  vod_db_control_file_params = {0};
    bool                            vod_db_download_required = true;
    SYSTEMTIME_TIMEDATE             systemtime = 0;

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

        /* Storing the last access of CFG control file */
        SYSTEMTIME_GetTime(&systemtime);
        f_tnl_config_params.vod_control_file_schema.enc_last_update_check_time = systemtime;

        f_tnl_config_params.tnl_index_file_type = MDM_TNL_INDEX_FILE_TYPE_UNDEF;

        MDM_LOG_INFO1((" info file size:%d", asset_info->size));

        mdm_status = MDM_TNL_ParseControlFile(
                                        asset_info->data_ptr,
                                        &vod_db_control_file_params);

        if(MDM_INT_STATUS_NOT_OK == mdm_status)
        {
            mdm_status = MDM_CM_CloseDownload(asset_info->session_handle, asset_info->client_src_handle);
            MDM_LOG_ERROR(("Failed to parse config file"));
            MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_CFG_FAILED,0);
            /* Restore back the retrial count */
            MDM_CM_UpdateConfigParams(
                            MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                            f_tnl_config_params.tnl_bg_session,
                            (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));
            break;
        }
        mdm_status = MDM_CM_CloseDownload(
                                        asset_info->session_handle,
                                        asset_info->client_src_handle);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to Close Download Request"));
        }

         /* Copying the control file details to f_vod_db_control_file_params as it will get udpdated in cfg.db only on downloading valid DB */
        memcpy(&f_vod_db_control_file_params, &vod_db_control_file_params, sizeof(f_vod_db_control_file_params));

        if ((vod_db_control_file_params.file_schema_ver!= f_tnl_config_params.thumbnail_config.common.schema_version) ||
             (vod_db_control_file_params.vod_file_data.db_schema_ver != f_tnl_config_params.thumbnail_config.common.schema_version))
        {
            MDM_LOG_FATAL(("schema/format version different HE schema: %d stb schmea:%d",
                f_tnl_config_params.thumbnail_config.common.schema_version,vod_db_control_file_params.file_schema_ver));

            MDM_LOG_ERROR(("Failed to parse config file"));
            MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_CFG_FAILED,0);
            /* Restore back the retrial count */
            MDM_CM_UpdateConfigParams(
                            MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                            f_tnl_config_params.tnl_bg_session,
                            (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_WARN(("No BACKGROUND ACTIVITY will be resumed"));
            break;
        }

       /* For the project enable with Image caching. Need to check wether poster download is reached to threshold value or not
        If not marking the Image download status FALSE. so that Image caching should start even there is no change in config*/
       if(TRUE == f_tnl_config_params.req_toc_and_image_caching)
        {
           if(((f_tnl_downloaded_details.total_image_count *
           f_tnl_config_params.thumbnail_config.index_config.retry_percentage_value)/100) > f_tnl_downloaded_details.success_count)
           {
             f_tnl_config_params.vod_control_file_schema.image_download_status = false;
           }
        }
          /* Update the control file version in schema*/
          f_tnl_config_params.vod_control_file_schema.ctrl_file_version = vod_db_control_file_params.file_version;

        /* If the request is due to on demand query, no need to update the next_update_time */
        if((!f_ondemand_request_in_progress)  || (!f_tnl_config_params.fixed_monitoring_time_reqd))
        {
            /* Update the next update time based on new cfg value */
            MDM_TNL_UpdateNextDBUpdateTime();
        }

        /* We should go for MDM_TNL_RequestVODDB in the following cases :
         * 1) NO DB at all
         * 2) Version Updated
         * 3) If project need Image Caching enable then check the scenario.Powered off the box while image caching in progress and rebooted the box after
         *    next_update_time elapsed without any actual updates
         *    Note: f_toc_and_imagecaching_inprogress == false is required in case of next_update_time got elapsed while image caching in progess
         * (cfg requested with secondary session) and there are no actual updates
         */        
        if((f_tnl_config_params.vod_control_file_schema.db_download_status == false) ||
            (vod_db_control_file_params.vod_file_data.db_version != f_tnl_config_params.vod_control_file_schema.db_version))
        {
            MDM_LOG_INFO1(("change in version/db not downloaded download_status %u versions: %u %u",
                        f_tnl_config_params.vod_control_file_schema.db_download_status,
                        vod_db_control_file_params.vod_file_data.db_version,
                        f_tnl_config_params.vod_control_file_schema.db_version));
            /* Request for new VOD DB */
            mdm_status = MDM_TNL_RequestVODDB(asset_info->session_handle, vod_db_download_required, true);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Request DB failed"));
                break;
            }
        }
        else if(TRUE == f_tnl_config_params.req_toc_and_image_caching)
        {
             if((f_tnl_config_params.vod_control_file_schema.image_download_status == false) && (f_toc_and_imagecaching_inprogress == false))
             {
                 vod_db_download_required = false;
                 mdm_status = MDM_TNL_RequestVODDB(asset_info->session_handle, vod_db_download_required, true);
                if (MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("Request DB failed"));
                    break;
                }
             }
        }
        else
        {
            MDM_LOG_INFO1(("No change in version, set timer for updates"));

            /* Notify the existing DB info if there is no change in the version - With No Update*/
            if(f_ondemand_request_in_progress)
            {
                MDM_LOG_INFO1(("Notify client of existing db %s", f_tnl_config_params.vod_control_file_schema.db_file_name));
                MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name, API_MDM_VOD_DB_DOWNLOADED,
                    API_MDM_VOD_DB_UPDATE_NO_UPDATE,0);
                f_ondemand_request_in_progress = false;
            }

            MDM_TNL_StartMonitoringVODAndImageCollection(asset_info->session_handle);
        }
    }while(false);

    if(MDM_INT_STATUS_NOT_OK == mdm_status)
    {
        if(f_ondemand_request_in_progress)
        {
            f_ondemand_request_db_acquired = false;
            f_ondemand_request_in_progress = false;
        }

        /* If the On demand fetch timer is active, cancel the alarm */
        MDM_TNL_CancelAlarm();

        /* Start VOD updates monitoring and Background Image collection */
        MDM_TNL_StartMonitoringVODAndImageCollection(asset_info->session_handle);
    }

    MDM_CTRL_FreeMemory(asset_info->data_ptr);


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleTOTAvailability
 *****************************************************************************/
/*!
 * \brief           Processing the TOT file Availablity
 *
 *  \param[in]      event_payload - payload contating the MDA handle and CM session handle
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_HandleTOTAvailability(void)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t                quota_available_size = 0U;
    uint32_t                num_of_schemas  = 0;
    SYSTEMTIME_TIMEDATE     systemtime = 0;
    void*                   event_payload;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleTOTAvailability");
    MDM_LOG_FN_ENTRY();

    SYSTEMTIME_GetTime(&systemtime);
    if(systemtime)
    {
        /* If TOT callback was registered when DB validation was success, check for Cache expiry details */
        if(f_valid_db_file_exists == true)
        {
            /* If Valid DB, the randomisation timer should be based on the configured value */
            f_is_randomisation_required = true;

            /* retrieve the data from cfg db and update in to cache */
            MDM_TNL_ReadConfigDB(&f_tnl_config_params.vod_control_file_schema, &num_of_schemas);

            /* If cache is latest - go for monitoring */
            if(f_tnl_config_params.vod_control_file_schema.enc_db_download_time >
                (systemtime -  (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime / NUMBER_OF_MILLISECONDS_PER_SEC)))
            {
                MDM_LOG_INFO1(("Latest Cache go for Monitoring"));
                if(f_tnl_config_params.vod_control_file_schema.db_download_status == TRUE)
                {
                    /* If reboot happens immediately after language change DB deletion and CFG update didn't happen */
                    if(strncmp((const char *)f_tnl_config_params.vod_control_file_schema.db_file_name,(const char *) f_tnl_config_params.lang, MDM_LANG_CODE_LEN) != 0)
                    {
                         /* Here it need some logic to be added for setting random alarm.*/
                         /* TO DO*/
                    }
                }
            }
            else
            {
                MDM_LOG_INFO1(("Cache has expired go for acquisition"));
            }

            MDM_TNL_RetrieveRowIDFromDB();

            MDM_LOG_FATAL(("calling storage_dir get size"));
            mdm_status = MDM_SE_GetQuotaAvailable(&quota_available_size, MDM_TNL_SAM_CLIENT_ID);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("MDM quota failed return status %d", mdm_status));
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

                    if(mdm_status == MDM_INT_STATUS_OK)
                    {
                        event_payload = (MDM_TNL_ASSET_CONFIG_INFO*)f_tnl_config_params.tnl_asset_config;
                        if(MDM_INT_STATUS_OK != (mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config)))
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
        else
        {
            /* Initai BG */
            mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed process configuration"));
            }
        }
    }
    else
    {
        MDM_LOG_FATAL(("Failed Getting system time"));
    }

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
    MDM_INT_STATUS               mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_EV_ONDEMAND_REQUEST*  od_payload;
    MDM_CM_FG_SESSION_INFO       fg_session = {0};
    MDM_PL_STORAGE_STATUS*       pl_storage;
    API_MDM_VOD_DB_UPDATE_REASON failure_reason = API_MDM_VOD_DB_UPDATE_REASON_UNDEF;
    API_MDM_ASSET_CONFIG_PARAMS *asset_config = NULL;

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
                failure_reason = ((event & MDM_TNL_EVENT_MASK) == MDM_INT_EV_CATALOGUE_ERROR ?
                    API_MDM_VOD_DB_UPDATE_CATALOGUE_FAILED : API_MDM_VOD_DB_UPDATE_OOB_FAILED);
                MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_STATUS_UNDEF, failure_reason,0);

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
                    MDM_TNL_ClientNotifyDBStatus(NULL,  API_MDM_VOD_DB_DELETED,  API_MDM_VOD_DB_UPDATE_STORAGE_FAILED,0);

                    MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
                    MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);
                    MDM_DBE_CloseDB(f_tnl_config_params.tnl_vod_db_handle);

                    f_tnl_config_params.tnl_toc_db_handle = NULL;
                    f_tnl_config_params.tnl_cfg_db_handle = NULL;
                    f_tnl_config_params.tnl_vod_db_handle = NULL;
                    /* notify to xtv */
                    mdm_status = MDM_SE_AcknowledgeStorage(
                                                f_tnl_config_params.thumbnail_config.common.image_storage_type, (MDM_STORAGE_STATE)pl_storage->sub_storage_state);
                }

                if( MDM_SOURCE_STORAGE_STATUS_ACTIVE == pl_storage->storage_status)
                {
                    f_tnl_config_params.storage_state = MDM_STORAGE_STATE_ON;
                }
                else if (MDM_SOURCE_STORAGE_STATUS_INACTIVE == pl_storage->storage_status)
                {
                    f_tnl_config_params.storage_state = MDM_STORAGE_STATE_SUSPEND;
                }
                else
                {
                    MDM_LOG_ERROR(("storage_status:%d",pl_storage->storage_status));
                }
            }
            break;

            case MDM_INT_EV_DELETE_DIR_COMPLETE:
            {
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

            case MDM_INT_EV_SET_SI_LANG:
            {
                mdm_status = MDM_TNL_ProcessSiLangChange(event_payload);
            }
            break;

            case MDM_INT_EV_REQUEST_DB_DOWNLOAD:
            {
                asset_config = (API_MDM_ASSET_CONFIG_PARAMS*)event_payload;

                mdm_status = MDM_TNL_ProcessAssetConfigForDBDownload(event_payload);
                if(MDM_INT_STATUS_OK == mdm_status && f_mdm_feature_recommendations
                    && ((API_MDM_ASSET_PROP_TYPE_CACHED_RECOMMENDATION == asset_config->asset_property) ||
                    (API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == asset_config->asset_property)))
                {
                    if(false == IS_RCMD_DB_DLD_INPROGRESS())
                    {
                        if(MDM_INVALID_CATALOGUE_ID != f_tnl_config_params.vod_control_file_schema.catalogue_id[0])
                        {
                            f_uxp_db_info.uxp_request_params.asset_property = 0U;
                            f_uxp_db_info.uxp_request_params.asset_type = 0U;
                            SET_RCMD_DB_DLD_REQ(false);
                            mdm_status = MDM_TNL_ProcessAssetConfigForRecommendDBDownload(event_payload);
                        }
                        else
                        {
                            /* When there is no catalog id, request params(event_payload) needs to be filled,
                               so that this payload will be used when requesting UXP DB, once catalog ID is acquired.*/
                            f_uxp_db_info.uxp_request_params.asset_property = asset_config->asset_property;
                            f_uxp_db_info.uxp_request_params.asset_type = asset_config->asset_type;
                            SET_RCMD_DB_DLD_REQ(true);
                        }
                    }
                }
            }
            break;
            case MDM_INT_EV_TOT_AVAILABLE:
            {
                 MDM_LOG_INFO1((" MDM_INT_EV_TOT_AVAILABLE"));
                 f_is_tot_available = true;
                 mdm_status = MDM_TNL_HandleTOTAvailability();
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
            status = MDM_TNL_InitAssetConfigParams();
            if(MDM_INT_STATUS_OK != status )
            {
                MDM_LOG_FATAL(("Failed to Allocate Initialise asset_config"));
                break;
            }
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
                    f_db_validation_pending = true;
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
        MDM_TNL_CancelAlarm();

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
 * \brief           API used to get all config record information (Vod_Cfg.DB)
 *
 * \param[in]       db_schema       all config information will be stored in this reference
 * \param[in]       no_of_schemas   This will tell,how many config records are present
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_ReadConfigDB(
                                    MDM_VOD_CONTROL_FILE_SCHEMA *     db_schema,
                                    uint32_t*               no_of_schemas )
{
    MDM_INT_STATUS          status      = MDM_INT_STATUS_NOT_OK;
    MDM_DBE_RETRIVAL_INFO   retrieve_info = {0};
    MDM_VOD_CONTROL_FILE_SCHEMA      dbe_cfg_data = {0};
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

            memcpy(&db_schema[loop_index], &dbe_cfg_data, sizeof(MDM_VOD_CONTROL_FILE_SCHEMA));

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
    uint32_t                    aliasid_len = MDM_STB_ALIASID_LENGTH;
    uint32_t                    currency_code_len = MDM_STB_CURRENCY_LENGTH;
    MDM_STORAGE_TYPE            storage_type = MDM_STORAGE_TYPE_UNDEF;
    uint32_t                    quota_high_val = 0;
    uint32_t                    quota_low_val = 0;
    uint32_t                    toc_and_image_caching = MDM_DEFAULT_REQ_TOC_AND_IMAGE_CACHING;
    uint32_t                    toc_update_time = 0;
    uint32_t                    tnl_enc_directory_name_length = MDM_TNL_ENC_DIRECTORY_NAME_MAX_LENGTH;
    char                        tnl_enc_directory_name[MDM_TNL_ENC_DIRECTORY_NAME_MAX_LENGTH] = {0};
    uint32_t                    tnl_enc_directory_path_name_legth = MDM_TNL_ENC_DIRECTORY_PATH_MAX_LENGTH;
    char                        tnl_enc_directory_path_name[MDM_TNL_ENC_DIRECTORY_PATH_MAX_LENGTH] = {0};
    uint32_t                    recomm_serv_len = MDM_TNL_RECOMM_SERVER_NAME_MAX_LENGTH;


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

        f_tnl_num_url_retrieval_value = f_tnl_config_params.thumbnail_config.common.max_toc_req_cnt;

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

        if (SYSTEMCONFIG_STATUS_OK !=
                    SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                 MDM_TNL_CSN_FEATURE_CONFIG,
                                                 MDM_TNL_CSN_FEATURE_RECOMMENATIONS,
                                                 &f_mdm_feature_recommendations))
        {
            MDM_LOG_FATAL(("Failed to get feature recommendations value from config file"));
            f_mdm_feature_recommendations = 0U;
        }
        else
        {
            if(f_mdm_feature_recommendations)
            {
                if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory (
                                            MDM_STB_CURRENCY_LENGTH,
                                            (void **)&f_stb_currency_code))
                {
                    MDM_LOG_FATAL(("Allocation for stb currency code failed"));
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetStringValue(config_handle,
                                                            MDM_TNL_CSN_FEATURE_CONFIG,
                                                            MDM_TNL_CSN_CURRENCY_TYPE,
                                                            &currency_code_len,
                                                            (char *)f_stb_currency_code))
                {
                    MDM_LOG_FATAL(("Failed to get stb currency code value"));
                    break;
                }

                if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory (
                                            MDM_STB_ALIASID_LENGTH,
                                            (void **)&f_stb_recommendserv_aliasId))
                {
                    MDM_LOG_FATAL(("Allocation for stb alias id failed"));
                    MDM_CTRL_FreeMemory(f_stb_currency_code);
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetStringValue(config_handle,
                                                            MDM_TNL_CSN_FEATURE_CONFIG,
                                                            MDM_TNL_CSN_RCMD_ALIASID,
                                                            &aliasid_len,
                                                            (char *)f_stb_recommendserv_aliasId))
                {
                    MDM_LOG_FATAL(("Failed to get stb alias id value"));
                    break;
                }
                /* Re-initializing the  aliasid_len */
                aliasid_len = MDM_STB_ALIASID_LENGTH;

                if (MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory (
                                            MDM_STB_ALIASID_LENGTH,
                                            (void **)&f_stb_cdnserv_aliasId))
                {
                    MDM_LOG_FATAL(("Allocation for MDM_TNL_CSN_CDN_ALIASID failed"));
                    MDM_CTRL_FreeMemory(f_stb_currency_code);
                    MDM_CTRL_FreeMemory(f_stb_recommendserv_aliasId);
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetStringValue(config_handle,
                                                            MDM_TNL_CSN_FEATURE_CONFIG,
                                                            MDM_TNL_CSN_CDN_ALIASID,
                                                            &aliasid_len,
                                                            (char *)f_stb_cdnserv_aliasId))
                {
                    MDM_LOG_FATAL(("Failed to get MDM_TNL_CSN_CDN_ALIASID value"));
                    MDM_CTRL_FreeMemory(f_stb_cdnserv_aliasId);
                    /* Since this is not mandatory configuration, this read failure need not be considered as failure */
                    f_stb_cdnserv_aliasId = NULL;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_MAX_FILE_RETRY_COUNT,
                                                         &f_max_file_retry_count))
                {
                    MDM_LOG_FATAL(("Failed to get max file retry value from config file"));
                    break;
                }
            }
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
                                                         MDM_TNL_CSN_DB_SCHEMA_VERSION,
                                                         &f_tnl_config_params.thumbnail_config.common.db_schema_version))
        {
            MDM_LOG_FATAL(("Failed to get db_schema_version"));
            break;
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
                                                         MDM_TNL_CSN_INDEX_RETRIAL_MULTIPLIER_VAL,
                                                         &f_tnl_config_params.thumbnail_config.index_config.indx_retrial_multiplier_value))
        {
            MDM_LOG_ERROR(("Failed to get indx_retrial_multiplier_value value"));
            /* Set the default value as 1 */
            f_tnl_config_params.thumbnail_config.index_config.indx_retrial_multiplier_value = 1;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_FIXED_MONITORING_TIME_FLAG,
                                                         &f_tnl_config_params.fixed_monitoring_time_reqd))
        {
            MDM_LOG_FATAL(("Failed to get fixed_monitoring_time_reqd value - Default value is false"));

            /* By default the value will be false */
            f_tnl_config_params.fixed_monitoring_time_reqd = false;
        }

        if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_TNL_CSN_FEATURE_CONFIG,
                                                         MDM_TNL_CSN_ONDEMAND_DB_FETCH_TIMEOUT_VAL,
                                                         &f_tnl_config_params.ondemand_db_timeout_val))
        {
            MDM_LOG_FATAL(("Failed to get ondemand_db_timeout_val - Default value is 0"));

            /* By default the value will be 0 */
            f_tnl_config_params.ondemand_db_timeout_val = 0;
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
            MDM_LOG_WARN(("Failed to get MDM_TNL_CSN_OOB_SERVER_TYPE - MDM_VOD_TNL_OOB_SERVER_TYPE value from config file hence default value of 24 is considered"));

            f_tnl_config_params.thumbnail_config.common.oob_server_type = MDM_DEFAULT_OOB_SERVER_TYPE;
        }

        if (SYSTEMCONFIG_STATUS_OK ==
                                  SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                               MDM_TNL_CSN_FEATURE_CONFIG,
                                                               MDM_TNL_CSN_REQ_TOC_AND_IMAGE_CACHING,
                                                               &toc_and_image_caching))
        {
            f_tnl_config_params.req_toc_and_image_caching = (bool)toc_and_image_caching;
        }
        else
        {
            MDM_LOG_WARN(("Failed to get MDM_REQ_TOC_AND_IMAGE_CACHING value from config file "));
            f_tnl_config_params.req_toc_and_image_caching = (bool)MDM_DEFAULT_REQ_TOC_AND_IMAGE_CACHING;
        }

        if (SYSTEMCONFIG_STATUS_OK ==
                                  SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                               MDM_TNL_CSN_FEATURE_CONFIG,
                                                               MDM_TNL_TOC_UPDATE_TIME,
                                                               &toc_update_time))
        {
           f_tnl_config_params.toc_update_time = toc_update_time;
        }
        else
        {
            MDM_LOG_INFO1(("TOC update time is not configured"));
           f_tnl_config_params.toc_update_time = 0;
        }

        if (SYSTEMCONFIG_STATUS_OK ==
                                  SYSTEMCONFIG_GetStringValue(config_handle,
                                                      MDM_TNL_CSN_FEATURE_CONFIG,
                                                      MDM_TNL_CSN_TNL_ENC_DIRECTORY_NAME,
                                                      &tnl_enc_directory_name_length,
                                                      &tnl_enc_directory_name[0]))
        {
            MDM_LOG_INFO1(("TNL ENC directory name is configured as %s",tnl_enc_directory_name));
        }
        else
        {
            sprintf((char*)&tnl_enc_directory_name, "%s", MDM_TNL_COMMON_DIRECTORY_NAME);
            MDM_LOG_INFO1(("TNL ENC directory name is not configured hence default name is taken as %s",tnl_enc_directory_name));
        }

      if (SYSTEMCONFIG_STATUS_OK ==
                                  SYSTEMCONFIG_GetStringValue(config_handle,
                                                      MDM_TNL_CSN_FEATURE_CONFIG,
                                                      MDM_TNL_CSN_TNL_ENC_DIRECTORY_PATH,
                                                      &tnl_enc_directory_path_name_legth,  
                                                      &tnl_enc_directory_path_name[0]))
        {
            MDM_LOG_INFO1(("TNL ENC directory name is configured as %s",tnl_enc_directory_path_name));
        }
        else
        {
            if(f_tnl_config_params.thumbnail_config.common.image_storage_type[0] == 'l')
            {
                MDM_LOG_FATAL(("TNL ENC directory path is not configured - To download DB in TMPFS this config is required")); 
             break;
            }
            
        }

        if (SYSTEMCONFIG_STATUS_OK ==
                                  SYSTEMCONFIG_GetStringValue(config_handle,
                                                      MDM_TNL_CSN_FEATURE_CONFIG,
                                                      MDM_TNL_CSN_TNL_DEFAULT_RECOMM_SERV_URL,
                                                      &recomm_serv_len,  
                                                      &f_vod_default_recom_serv_url[0]))
        {
            f_vod_default_recom_serv_url[recomm_serv_len] = '\0';
            MDM_LOG_INFO1((" Default recommendation  server url  is %s",f_vod_default_recom_serv_url));
        }
   

        if (SYSTEMCONFIG_STATUS_OK !=
                                   SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                MDM_TNL_CSN_FEATURE_CONFIG,
                                                                MDM_TNL_CSN_DELETE_ENC_DIR_ON_BOOTUP,
                                                                &f_del_enc_dir_on_bootup))
         {
             MDM_LOG_INFO1(("TNL ENC DIR delete on boot up value is not found"));
             f_del_enc_dir_on_bootup = 0;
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
        else if(f_tnl_config_params.thumbnail_config.common.image_storage_type[0] == 'l')
        {
            storage_type = MDM_STORAGE_TYPE_TMPFS;
            /* incase of linuxfs, "/" has to copied as slash char */
            strncpy(&f_vod_url_slash_char,URL_SLASH_CHAR_LINUXFS,sizeof(f_vod_url_slash_char));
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
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

        /* Client should give client_id to OFS if storage type is hdd */
        if(f_tnl_config_params.thumbnail_config.common.toc_storage_type[0] == 'h')
        {
            /* 3 bytes for client id + 1 byte for NULL instertion and 1 more byte for '//' */
            MDM_CTRL_AllocateMemory(
                    (strlen(tnl_enc_directory_name) + 3 + 2), (void**)&f_tnl_toc_directory_name);

            if(NULL == f_tnl_toc_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen(tnl_enc_directory_name) + 3 + 1)));
                break;
            }
            /* directory looks hdd://7//MDMTNL\ */
            sprintf((char*)f_tnl_toc_directory_name, "%d//%s", MDM_TNL_SAM_CLIENT_ID, tnl_enc_directory_name);
        }
        else if(f_tnl_config_params.thumbnail_config.common.toc_storage_type[0] == 'l')
        {

            /*length of path + length of directory + 1 - null*/
            MDM_CTRL_AllocateMemory(
                    (strlen(tnl_enc_directory_name)  + strlen(tnl_enc_directory_path_name)  + 1), (void**)&f_tnl_toc_directory_name);

            if(NULL == f_tnl_toc_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen(tnl_enc_directory_name)  + strlen(tnl_enc_directory_path_name)  + 1)));
                break;
            }
            /* directory looks hdd://7//MDMTNL\ */
            sprintf((char*)f_tnl_toc_directory_name, "%s%s", tnl_enc_directory_path_name, tnl_enc_directory_name);
        }
        else
        {
            /* if the storage type is not hdd, default name is considered. configured path is not considered */
            f_tnl_toc_directory_name = (uint8_t*)MDM_TNL_COMMON_DIRECTORY_NAME;
        }

        /* Client should give client_id to OFS if storage type is hdd */
        if(f_tnl_config_params.thumbnail_config.common.image_storage_type[0] == 'h')
        {
            /* 3 bytes for client id + 1 byte for NULL instertion and 1 more byte for '//' */
            MDM_CTRL_AllocateMemory(
                    (strlen(tnl_enc_directory_name) + 3 + 2), (void**)&f_tnl_image_directory_name);

            if(NULL == f_tnl_image_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen(tnl_enc_directory_name) + 3 + 1)));
                break;
            }
            sprintf((char*)f_tnl_image_directory_name, "%d//%s", MDM_TNL_SAM_CLIENT_ID, tnl_enc_directory_name);
       }
       else if(f_tnl_config_params.thumbnail_config.common.toc_storage_type[0] == 'l')
       {

            /*length of path + length of directory + 1 - null*/
            MDM_CTRL_AllocateMemory(
                    (strlen(tnl_enc_directory_name)  + strlen(tnl_enc_directory_path_name)  + 1), (void**)&f_tnl_image_directory_name);

            if(NULL == f_tnl_image_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen(tnl_enc_directory_name)  + strlen(tnl_enc_directory_path_name)  + 1)));
                break;
            }
            /* directory looks hdd://7//MDMTNL\ */
            sprintf((char*)f_tnl_image_directory_name, "%s%s", tnl_enc_directory_path_name, tnl_enc_directory_name);
        }
        else
        {
            /* if the storage type is not hdd, default name is considered. configured path is not considered */
            f_tnl_image_directory_name = (uint8_t*)MDM_TNL_COMMON_DIRECTORY_NAME;
        }

        MDM_LOG_INFO1(("Directory Name Image:%s Toc:%s", f_tnl_image_directory_name, f_tnl_toc_directory_name));
        status = MDM_INT_STATUS_OK;

    }while(false);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RandomNumberGenerator
 *****************************************************************************/
 /*!
 *  \brief         This function generate the Random number based on subscriber_id
 *
 *  \return         rand_time - Random number
 *
 *****************************************************************************/

static void MDM_TNL_RandomNumberGenerator(uint32_t *rand_time)
{
    uint32_t         subscriber_identity      = 0U;
    uint32_t         r_time      = 0U;

    MDM_DECLARE_FUNCTION("MDM_TNL_RandomNumberGenerator");

   subscriber_identity = MDM_CLIENT_Common_GetSubscriberIdentity();
   srand(subscriber_identity);
   r_time = (uint32_t)rand();
   MDM_LOG_INFO1(("rand_value:%d",r_time));
   r_time = (uint32_t)(r_time % (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime) );
   *rand_time = r_time;

   MDM_LOG_INFO1(("rand_time:%u random_server_reqtime: %u",*rand_time,f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime));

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
static MDM_INT_STATUS MDM_TNL_RandomServerRequest(uint8_t *random_time_set, uint32_t rand_time)
{
    MDM_INT_STATUS   mdm_status     = MDM_INT_STATUS_NOT_OK;
    MDM_TNL_ALARM*   alarm_handle   = NULL;


    MDM_DECLARE_FUNCTION("MDM_TNL_RandomServerRequest");
    MDM_LOG_FN_ENTRY();

    if(NULL != random_time_set)
    {
        *random_time_set = false;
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
                                     cfg_retry_interval,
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
            if(f_tnl_config_params.tnl_bg_session == session_handle)
            {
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
                status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CM_BG_SESSION_INFO),
                                    (void**)&f_tnl_config_params.bg_secondary_session_info);
                if(MDM_INT_STATUS_OK != status)
                {
                    MDM_LOG_FATAL(("Failed to Allocate memory for bg_secondary_session_info"));
                    break;
                }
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
                                MDM_VOD_DB_STORAGE_PATH_LENGTH,
                                (void**)&toc_param_data.toc_storage_path);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Failed to Allocate memory for toc_param_data.toc_storage_path"));
            break;
        }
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
            http_info->hostavail= (f_stb_cdnserv_aliasId == NULL) ? false : true;
            http_info->host = f_stb_cdnserv_aliasId;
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
                    bg_download_info.download_toc_info[loop_index] = (uint32_t)(db_retrival_info + loop_index);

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
                if(f_tnl_config_params.tnl_bg_session == session_handle)
                {
                    *(f_tnl_config_params.bg_session_info) = bg_download_info;
                }
                else
                {
                    *(f_tnl_config_params.bg_secondary_session_info) = bg_download_info;
                }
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
        /* No need of else case after the above else if since anyway hash_key is iniitalized to 0 and
                    and we have the hask_key 0 check below   */
        if(0 == hash_key)
        {
            MDM_LOG_ERROR(("Generating hash failed:status %d  for url %s", status,tnl_record_info));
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
 *  \brief          This api will be called by CM to get file size. Based on this,
 *                  client will query sqlite and get record and return the size to
 *                  CM.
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
                            dbe_toc_data.unique_row_id % f_tnl_config_params.thumbnail_config.common.max_no_of_directories,
                            URL_SLASH_CHAR,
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
                            dbe_toc_data.unique_row_id % f_tnl_config_params.thumbnail_config.common.max_no_of_directories,
                            URL_SLASH_CHAR,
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

                    /* Not Implementing the Changes affected Logic
                                        Here..If Required, then port the changes from
                                         the mdm_tnl_cm_client.c, MDM_TNL_UpdateIndexRecordForImageAttributes() */
                }
            }
        }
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
 *  \brief          This api used to do manipulation on VOD_CFG.db like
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
                                MDM_VOD_CONTROL_FILE_SCHEMA* cfg_schema,
                                uint32_t            no_of_schema,
                                MDM_CM_ACTION_TYPE  update_type)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO       bind_info;
    MDM_DBE_BIND*       bind_value  = NULL;
    uint32_t            num_bind    = MDM_BIND_ELEMENT_17 + 1;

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
            bind_value[MDM_BIND_ELEMENT_0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_0].value.integer = cfg_schema->file_schema_version;

            bind_value[MDM_BIND_ELEMENT_1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_1].value.integer = cfg_schema->db_schema_version;

            bind_value[MDM_BIND_ELEMENT_2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_2].value.integer = cfg_schema->db_version;

            bind_value[MDM_BIND_ELEMENT_3].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_3].value.string  = (char*)cfg_schema->region_id;
            bind_value[MDM_BIND_ELEMENT_3].length        = strlen((char*)cfg_schema->region_id);

            bind_value[MDM_BIND_ELEMENT_4].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_4].value.string  = (char*)cfg_schema->catalogue_id;
            bind_value[MDM_BIND_ELEMENT_4].length        = strlen((char*)cfg_schema->catalogue_id);

            bind_value[MDM_BIND_ELEMENT_5].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_5].value.string  = (char*)cfg_schema->bouquet_id;
            bind_value[MDM_BIND_ELEMENT_5].length        = strlen((char*)cfg_schema->bouquet_id);

            bind_value[MDM_BIND_ELEMENT_6].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_6].value.string  = (char*)cfg_schema->version;
            bind_value[MDM_BIND_ELEMENT_6].length        = strlen((char*)cfg_schema->version);

            bind_value[MDM_BIND_ELEMENT_7].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_7].value.string  = (char*)cfg_schema->lang;
            bind_value[MDM_BIND_ELEMENT_7].length        = strlen((char*)cfg_schema->lang);

            bind_value[MDM_BIND_ELEMENT_8].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_8].value.string  = (char*)cfg_schema->db_file_name;
            bind_value[MDM_BIND_ELEMENT_8].length        = strlen((char*)cfg_schema->db_file_name);

            bind_value[MDM_BIND_ELEMENT_9].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_9].value.integer = cfg_schema->next_update_time;

            bind_value[MDM_BIND_ELEMENT_10].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_10].value.integer = cfg_schema->image_download_status;

            bind_value[MDM_BIND_ELEMENT_11].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_11].value.integer = cfg_schema->db_download_status;

            bind_value[MDM_BIND_ELEMENT_12].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_12].value.integer = cfg_schema->enc_db_download_time;

            bind_value[MDM_BIND_ELEMENT_13].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_13].value.integer = cfg_schema->ctrl_file_version;

            bind_value[MDM_BIND_ELEMENT_14].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_14].value.integer = cfg_schema->toc_build_time;

            bind_value[MDM_BIND_ELEMENT_15].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_15].value.integer = cfg_schema->enc_compressedDB_file_size;

            bind_value[MDM_BIND_ELEMENT_16].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_16].value.integer = cfg_schema->enc_uncompressedDB_file_size;

            bind_value[MDM_BIND_ELEMENT_17].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_17].value.integer = cfg_schema->enc_last_update_check_time;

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
        num_bind = MDM_BIND_ELEMENT_17 + 1;

        mdm_status = MDM_CTRL_AllocateMemory(
                            sizeof(MDM_DBE_BIND) * num_bind,
                            (void**)&bind_value);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            bind_value[MDM_BIND_ELEMENT_0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_0].value.integer = cfg_schema->file_schema_version;

            bind_value[MDM_BIND_ELEMENT_1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_1].value.integer = cfg_schema->db_schema_version;

            bind_value[MDM_BIND_ELEMENT_2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_2].value.integer = cfg_schema->db_version;

            bind_value[MDM_BIND_ELEMENT_3].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_3].value.string  = (char*)cfg_schema->region_id;
            bind_value[MDM_BIND_ELEMENT_3].length        = strlen((char*)cfg_schema->region_id);

            bind_value[MDM_BIND_ELEMENT_4].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_4].value.string  = (char*)cfg_schema->catalogue_id;
            bind_value[MDM_BIND_ELEMENT_4].length        = strlen((char*)cfg_schema->catalogue_id);

            bind_value[MDM_BIND_ELEMENT_5].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_5].value.string  = (char*)cfg_schema->bouquet_id;
            bind_value[MDM_BIND_ELEMENT_5].length        = strlen((char*)cfg_schema->bouquet_id);

            bind_value[MDM_BIND_ELEMENT_6].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_6].value.string  = (char*)cfg_schema->version;
            bind_value[MDM_BIND_ELEMENT_6].length        = strlen((char*)cfg_schema->version);

            bind_value[MDM_BIND_ELEMENT_7].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_7].value.string  = (char*)cfg_schema->lang;
            bind_value[MDM_BIND_ELEMENT_7].length        = strlen((char*)cfg_schema->lang);

            bind_value[MDM_BIND_ELEMENT_8].type          = MDM_BIND_TYPE_STRING;
            bind_value[MDM_BIND_ELEMENT_8].value.string  = (char*)cfg_schema->db_file_name;
            bind_value[MDM_BIND_ELEMENT_8].length        = strlen((char*)cfg_schema->db_file_name);

            bind_value[MDM_BIND_ELEMENT_9].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_9].value.integer = cfg_schema->next_update_time;

            bind_value[MDM_BIND_ELEMENT_10].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_10].value.integer = cfg_schema->image_download_status;

            bind_value[MDM_BIND_ELEMENT_11].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_11].value.integer = cfg_schema->db_download_status;

            bind_value[MDM_BIND_ELEMENT_12].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_12].value.integer = cfg_schema->enc_db_download_time;

            bind_value[MDM_BIND_ELEMENT_13].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_13].value.integer = cfg_schema->ctrl_file_version;

            bind_value[MDM_BIND_ELEMENT_14].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_14].value.integer = cfg_schema->toc_build_time;

            bind_value[MDM_BIND_ELEMENT_15].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_15].value.integer = cfg_schema->enc_compressedDB_file_size;

            bind_value[MDM_BIND_ELEMENT_16].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_16].value.integer = cfg_schema->enc_uncompressedDB_file_size;

            bind_value[MDM_BIND_ELEMENT_17].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[MDM_BIND_ELEMENT_17].value.integer = cfg_schema->enc_last_update_check_time;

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
 *  Function Name : MDM_TNL_CopyTNLCfgFiletoVODCfgFile
 *****************************************************************************/
 /*!
 *  \brief          This api is used to copy VOD_CFG.db from TNL_CFG.db
 *
 *
 *  \param[in]      cfg_schema      -> refernce will hold the config.db information
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_TNL_CopyTNLCfgFiletoVODCfgFile(
                                MDM_VOD_CONTROL_FILE_SCHEMA* cfg_schema)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO       bind_info;
    MDM_DBE_BIND*       bind_value  = NULL;
    uint32_t            num_bind    = MDM_BIND_ELEMENT_17 +1;
    uint8_t         storage_file_name[MDM_TNL_MAX_TOC_FILE_NAME_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_CopyTNLCfgFiletoVODCfgFile");
    MDM_LOG_FN_ENTRY();


    if( 0U == strcasecmp(f_tnl_config_params.thumbnail_config.common.toc_storage_type,"linuxfs"))
    {
        sprintf((char *)storage_file_name, "%s%s%s%s",
        URL_SLASH_CHAR,
        MDM_TNL_TOC_DIRECTORY_NAME,
        URL_SLASH_CHAR,
        MDM_VOD_CFG_DB_FILE_NAME);
    }
    else
    {

        sprintf((char *)storage_file_name,
        "ofs://%s://%s%s%s",
        f_tnl_config_params.thumbnail_config.common.toc_storage_type,
        MDM_TNL_TOC_DIRECTORY_NAME,
        URL_SLASH_CHAR,
        MDM_VOD_CFG_DB_FILE_NAME);
    }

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
        return (mdm_status);

    }



    mdm_status = MDM_CTRL_AllocateMemory(
                        sizeof(MDM_DBE_BIND) * num_bind,
                        (void**)&bind_value);

    /* Bind the appropriate data field from control file schema to vod_cfg.db */
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        bind_value[MDM_BIND_ELEMENT_0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_0].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_1].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_1].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_2].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_2].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_3].type          = MDM_BIND_TYPE_STRING;
        bind_value[MDM_BIND_ELEMENT_3].value.string  = (char*)cfg_schema->region_id;
        bind_value[MDM_BIND_ELEMENT_3].length        = strlen((char*)cfg_schema->region_id);

        bind_value[MDM_BIND_ELEMENT_4].type          = MDM_BIND_TYPE_STRING;
        bind_value[MDM_BIND_ELEMENT_4].value.string  = (char*)cfg_schema->catalogue_id;
        bind_value[MDM_BIND_ELEMENT_4].length        = strlen((char*)cfg_schema->catalogue_id);

        bind_value[MDM_BIND_ELEMENT_5].type          = MDM_BIND_TYPE_STRING;
        bind_value[MDM_BIND_ELEMENT_5].value.string  = (char*)cfg_schema->bouquet_id;
        bind_value[MDM_BIND_ELEMENT_5].length        = strlen((char*)cfg_schema->bouquet_id);

        bind_value[MDM_BIND_ELEMENT_6].type          = MDM_BIND_TYPE_STRING;
        bind_value[MDM_BIND_ELEMENT_6].value.string  = (char*)cfg_schema->version;
        bind_value[MDM_BIND_ELEMENT_6].length        = strlen((char*)cfg_schema->version);

        bind_value[MDM_BIND_ELEMENT_7].type          = MDM_BIND_TYPE_STRING;
        bind_value[MDM_BIND_ELEMENT_7].value.string  = NULL;
        bind_value[MDM_BIND_ELEMENT_7].length        = 0;

        bind_value[MDM_BIND_ELEMENT_8].type          = MDM_BIND_TYPE_STRING;
        bind_value[MDM_BIND_ELEMENT_8].value.string  = NULL;
        bind_value[MDM_BIND_ELEMENT_8].length        = 0;

        bind_value[MDM_BIND_ELEMENT_9].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_9].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_10].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_10].value.integer = cfg_schema->image_download_status;

        bind_value[MDM_BIND_ELEMENT_11].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_11].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_12].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_12].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_13].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_13].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_14].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_14].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_15].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_15].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_16].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_16].value.integer = 0;

        bind_value[MDM_BIND_ELEMENT_17].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[MDM_BIND_ELEMENT_17].value.integer = 0;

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

    if ( ( MDM_IS_FLAG_SET(f_tnl_config_params.tnl_index_config_params->asset_dwld_data.req_type, MDM_MDA_HTTP_REQ_TYPE_CHUNK) ) &&
       (session_handle != f_tnl_config_params.tnl_bg_secondary_session))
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
 *  \brief          Retrieves the next record Media URL from the VOD database file
 *                  stored in HDD.
 *
 *  \param[in]      None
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
    uint8_t             storage_file_name[MDM_VOD_DB_STORAGE_PATH_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_GetNextRecord");
    MDM_LOG_FN_ENTRY();

    if(!f_tnl_config_params.tnl_vod_db_handle)
    {


    if( 0U == strcasecmp(f_tnl_config_params.thumbnail_config.common.image_storage_type,"linuxfs"))
    {
        sprintf((char *)storage_file_name, "%s%s%s%s",
        URL_SLASH_CHAR,
        MDM_TNL_TOC_DIRECTORY_NAME,
        URL_SLASH_CHAR,
        f_tnl_config_params.vod_control_file_schema.db_file_name);
    }
    else
    {
        sprintf(
        (char *)storage_file_name,
        "ofs://%s://%s%s%s",
        f_tnl_config_params.thumbnail_config.common.image_storage_type,
        MDM_TNL_TOC_DIRECTORY_NAME,
        URL_SLASH_CHAR,
        f_tnl_config_params.vod_control_file_schema.db_file_name);
    }

       if( MDM_INT_STATUS_OK != MDM_DBE_OpenDB(
                                             f_tnl_config_params.tnl_dbe_handle,
                                             (uint8_t*)storage_file_name,
                                             MDM_DBE_FILE_TYPE_VOD,
                                             &f_tnl_config_params.tnl_vod_db_handle))
       {
             MDM_LOG_FATAL(("toc DB open failed dbe_hndl:%u f_name:%s db_hndl:%x",
                                                     f_tnl_config_params.tnl_dbe_handle,
                                                     storage_file_name,
                                                     f_tnl_config_params.tnl_toc_db_handle));
       }
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        mdm_status = MDM_TNL_RetrieveAssetUrl();
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Retrieving record from HDD failed"));
        }
        else
        {
            MDM_LOG_INFO1(("url_info %s",f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer));
            url_data = f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer;
            MDM_LOG_INFO1(("url_data 0x%X",url_data));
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
    SYSTEMTIME_TIMEDATE             systemtime;


    MDM_DECLARE_FUNCTION("MDM_TNL_IsIndexFileVersionChanged");
    MDM_LOG_FN_ENTRY();

    file_name = file_name;

    SYSTEMTIME_GetTime(&systemtime);

    /* Restricted TOC creation  on every DB updates within 3 hrs  to improve performance */
    if( (f_tnl_config_params.vod_control_file_schema.toc_build_time == 0) ||
         ( (systemtime - f_tnl_config_params.vod_control_file_schema.toc_build_time ) >  f_tnl_config_params.toc_update_time))
    {
        *version_changed = true;
    }
    else
    {
        *version_changed = false;
    }

    MDM_LOG_INFO1(("version_changed %d",*version_changed));
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/* Masking the PClint as the variables are used for debug */
/*lint -save -e550 */
/*****************************************************************************
 *  Function Name : MDM_TNL_RetrieveAssetUrl
 *****************************************************************************/
 /*!
 *  \brief          Retrieves the URL from the VOD Database - Content table.
 *                  This function reads each row from the VOD database
 *                  and reads 'media_uri' and stores in a buffer. For First
 *                  Record, allocate memory also.
 *
 *  \param[out]      None
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
 static MDM_INT_STATUS MDM_TNL_RetrieveAssetUrl(void)
{
    MDM_INT_STATUS			mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_DBE_RETRIVAL_INFO   retrieve_info = {0};
    DBE_BIND_INFO           bind_info       = {0};
    MDM_DBE_BIND            bind_value[1];
    SYSTEMTIME_TIMEDATE             systemtime;
    uint32_t                num_binds       = 1;

    MDM_DECLARE_FUNCTION("MDM_TNL_RetrieveAssetUrl");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* if First Record: Calculate the max URL length and Allocate memory
        for max URL Length  */
        if(f_tnl_config_params.url_rertrieval_info.rec_index == 1)
        {
            mdm_status = MDM_DBE_GetRowCount(
                f_tnl_config_params.tnl_vod_db_handle,
                &f_tnl_config_params.url_rertrieval_info.row_count,
                (uint16_t)MDM_DB_VOD_CONTENT_ROWCNT);

            MDM_LOG_INFO1(("number of rows 0x%X status 0x%X", f_tnl_config_params.url_rertrieval_info.row_count, mdm_status));

            if((MDM_INT_STATUS_OK != mdm_status) || (f_tnl_config_params.url_rertrieval_info.row_count == 0))
            {
                break;
            }
            mdm_status = MDM_DBE_GetMaxDataLength(
                f_tnl_config_params.tnl_vod_db_handle,
                &f_tnl_config_params.url_rertrieval_info.max_media_url_len,
                (uint16_t)MDM_DB_VOD_CONTENT_GET_MAX_MEDIAURL_LEN);

            if((MDM_INT_STATUS_OK != mdm_status) || (f_tnl_config_params.url_rertrieval_info.max_media_url_len == 0))
            {
                MDM_LOG_ERROR((" Get max url length failed:%d", mdm_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }

            if(f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer != NULL)
            {
                MDM_CTRL_FreeMemory(f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);
            }
            mdm_status = MDM_CTRL_AllocateMemory(
                                   (f_tnl_config_params.url_rertrieval_info.max_media_url_len + 1) *
                                   (TNL_URL_RETRIEVAL_AT_TIME),  /* +1 for null byte */
                                   (void **)&f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR((" Allocating max index request url buffer failed:%d", mdm_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }

        if(f_tnl_config_params.url_rertrieval_info.rec_index <= f_tnl_config_params.url_rertrieval_info.row_count)
        {
            /* +1 for null byte */
            memset(f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer, 0x00,
                f_tnl_config_params.url_rertrieval_info.max_media_url_len + 1);

            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = f_tnl_config_params.url_rertrieval_info.rec_index;

            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            /* bind rec index */
            mdm_status = MDM_DBE_ExecBind(
            f_tnl_config_params.tnl_vod_db_handle,
            &bind_info,
            (uint16_t)MDM_DB_VOD_CONTENT_GET_MEDIAURL_DATA);

            if(MDM_INT_STATUS_OK  != mdm_status)
            {
                MDM_LOG_ERROR((" MDM_DBE_ExecBind failed:%d", mdm_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
            retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_VOD;
            retrieve_info.output_data   = f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer;

            mdm_status =	MDM_DBE_Execute(
            f_tnl_config_params.tnl_dbe_handle,
            f_tnl_config_params.tnl_vod_db_handle,
            (uint16_t)MDM_DB_VOD_CONTENT_GET_MEDIAURL_DATA,
            &retrieve_info );
            if(MDM_INT_STATUS_OK  != mdm_status)
            {
                    MDM_LOG_ERROR((" GET MEDIAURL DATA failed with status:%d", mdm_status));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
            }
            if(!(strlen(( const char *)f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer) == 0))
            {
                break;
            }
            else
            {
                /* In case of empty string we should go for next record. */
                MDM_LOG_INFO1(("Empty string"));
                if(f_tnl_config_params.url_rertrieval_info.rec_index < f_tnl_config_params.url_rertrieval_info.row_count)
                {
                    f_tnl_config_params.url_rertrieval_info.rec_index++;
                }
                else
                {
                    /* In case of empty string for last record. */
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }
            }

        }
        else
        {
            break;
        }
    }while(TRUE);

    if((f_tnl_config_params.url_rertrieval_info.rec_index > f_tnl_config_params.url_rertrieval_info.row_count) || (mdm_status != MDM_INT_STATUS_OK))
    {
        /* Update the toc_build_time after all urls are read */
        if(f_tnl_config_params.toc_update_time && (f_tnl_config_params.url_rertrieval_info.rec_index > f_tnl_config_params.url_rertrieval_info.row_count))
        {
            SYSTEMTIME_GetTime(&systemtime);

            f_tnl_config_params.vod_control_file_schema.toc_build_time = systemtime;
            MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);
        }        /* all urls are read or error occured */
        MDM_LOG_INFO1(("All URLS are read or Error occured "));
        /* Reset all url_retrieval info */
        f_tnl_config_params.url_rertrieval_info.rec_index = 1;
        f_tnl_config_params.url_rertrieval_info.row_count = 0U;
        f_tnl_config_params.url_rertrieval_info.max_media_url_len = 0U;

        MDM_CTRL_FreeMemory(f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer);
        f_tnl_config_params.media_url_data.asset_dwld_data.url_buffer = NULL;

        MDM_DBE_CloseDB(f_tnl_config_params.tnl_vod_db_handle);
        f_tnl_config_params.tnl_vod_db_handle = NULL;
    }
    else
    {
        /* Increment to next record index */
        f_tnl_config_params.url_rertrieval_info.rec_index++;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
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
    bool                        spin_down       = true;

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

        /* Unlike as in TNL percentage calculation will happen and TNL cashing will be retry again depend upon percentage of poster download. In
        VOD DB based TNL caching here not trying again because when ENC DB download happen anyway TNL caching will start again*/


        /* destroy the CM session handle for TNL to avoid rescue timer callback from CM */
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;

        f_is_caching_inprogress = false;
        f_toc_and_imagecaching_inprogress = false;

        /* Project not Enable with Image Caching, statistic of  total_image_count,success_count, last cached time will remain same as
        * it is on boot up ,Hence not updating on complete notification because it is overriding it */
         if(TRUE == f_tnl_config_params.req_toc_and_image_caching)
         {
            f_tnl_config_params.vod_control_file_schema.image_download_status = true;
            f_tnl_downloaded_details.total_image_count          = payload->total_image_cnt;
            f_tnl_downloaded_details.success_count              = payload->downloaded_image_cnt;
            f_tnl_downloaded_details.failure_count              = payload->total_image_cnt - payload->downloaded_image_cnt;
            SYSTEMTIME_GetLocalTime(&f_tnl_downloaded_details.last_download_time);
         }

        mdm_status = MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);

        /* Once the caching activity is completed, request HDD for Spin down */
        MDM_SE_ChangeStorageStatus(spin_down);

        f_tnl_is_storage_spinned_down = true;

        MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_UNDEF);
        MDM_CLIENT_Common_StartPendingCollection( );

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ProcessOnDemandRequest
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever the timer expires for On Demand
 *                  fetch request.
 *
 *  \param[in]      None
 *
 *  \return         None
 *
 *****************************************************************************/
static void MDM_TNL_ProcessOnDemandRequest(void)
{
    SYSTEMTIME_TIMEDATE             systemtime = 0xFFFFFFFF;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessOnDemandRequest");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("f_ondemand_request_db_acquired %u", f_ondemand_request_db_acquired));

    /* Once the timer expires and the db is still not available, notify the
     * client about the last cached DB if its not expired
     */
    if(!f_ondemand_request_db_acquired)
    {
        SYSTEMTIME_GetTime(&systemtime);
        if((f_tnl_config_params.vod_control_file_schema.db_download_status) &&
            (f_tnl_config_params.vod_control_file_schema.enc_db_download_time >
                      (systemtime -  (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime / NUMBER_OF_MILLISECONDS_PER_SEC))))
        {
            MDM_LOG_INFO1(("Notify client of existing db %s", f_tnl_config_params.vod_control_file_schema.db_file_name));
            MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name, API_MDM_VOD_DB_DOWNLOADED,
                    API_MDM_VOD_DB_UPDATE_NO_UPDATE,0);
        }
        else
        {
            MDM_LOG_INFO1(("On Demand timer Expired - valid DB not present or expired"));
        }
    }
    else
    {
        /* It will get handled once the db is acquired */
        MDM_LOG_INFO1(("On Demand timer Expired - DB not yet acquired"));
    }
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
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
                    f_is_fixed_update_time_set = false;
                    f_is_randomised_update_time_set = false;

                    if(f_tnl_is_storage_spinned_down)
                    {
                        /* request HDD for Spin up */
                        MDM_SE_ChangeStorageStatus(spin_down);

                        f_tnl_is_storage_spinned_down = false;
                    }

                    if (MDM_STORAGE_STATE_ON != f_tnl_config_params.storage_state)
                    {
                        f_mdm_tnl_metadata_state = MDM_TNL_AWAITING_STORAGE_TO_BE_ON_FOR_CACHING;
                    }
                    else
                    {
                        mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
                    }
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

                    if(f_tnl_is_storage_spinned_down)
                    {
                        /* request HDD for Spin up */
                        MDM_SE_ChangeStorageStatus(spin_down);

                        f_tnl_is_storage_spinned_down = false;
                    }

                    if (MDM_STORAGE_STATE_ON != f_tnl_config_params.storage_state)
                    {
                        f_mdm_tnl_metadata_state = MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_UPDATES;
                    }
                    else
                    {
                        MDM_TNL_HandleUpdates();
                    }
                    f_tnl_num_url_retrieval_value = f_tnl_config_params.thumbnail_config.common.max_toc_update_req_cnt;
                }
                break;

                case MDM_TIMER_EVENTS_CHECK_FOR_ONDEMAND_VOD_DB_REQUEST:
                {
                    MDM_LOG_INFO1(("MDM_TIMER_EVENTS_CHECK_FOR_ONDEMAND_VOD_DB_REQUEST - handle Alaram for on demand query"));
                    MDM_TNL_ProcessOnDemandRequest();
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
        if (MDM_INVALID_CATALOGUE_ID ==  f_tnl_config_params.tnl_asset_config->region_config_info->catalogue_id[0]  && false == f_catalog_id_available )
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

    tnl_collection_status = f_tnl_config_params.vod_control_file_schema.image_download_status;

    MDM_LOG_INFO1(("tnl_collection_status:%d",tnl_collection_status));
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);

    return (tnl_collection_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsDataBaseLoaded
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever application want to know
 *                  VOD database is completely loaded or not.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  true  - if database is completely loaded.
 *                  false - otherwise
 *****************************************************************************/
bool MDM_TNL_IsDataBaseLoaded(void)
{
     bool vod_db_download_status = false;

    MDM_DECLARE_FUNCTION("MDM_TNL_IsDataBaseLoaded");
    MDM_LOG_FN_ENTRY();

    vod_db_download_status = f_tnl_config_params.vod_control_file_schema.db_download_status;

    MDM_LOG_INFO1(("vod_db_download_status:%d",vod_db_download_status));
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);

    return (vod_db_download_status);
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
            *output_data = (uint32_t *)f_tnl_num_url_retrieval_value;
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
    /* If project does not enable with Image caching.Poster request has to go to server directley to download it,
      instead of searching in Index file */
    if(TRUE == f_tnl_config_params.req_toc_and_image_caching)
    {
       fg_session->force_to_go_ondemand = FALSE;
    }
    else
    {
       fg_session->force_to_go_ondemand = TRUE;
    }
    memset(&http_info, 0x00, sizeof(MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD));
    http_info.num_auto_redirect = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect;
    http_info.timeout = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.timeout;
    http_info.buffer_to_ofs = true;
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
 *                  like region/catalogue Id exist in cfg (VOD_CFG.DB)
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
                                        MDM_VOD_CONTROL_FILE_SCHEMA *     cfg_info,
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
                    (char*)f_tnl_config_params.vod_control_file_schema.region_id,
                    (char*)region_config_info->region_id,
                    MDM_INT_MAX_LOCALIZATION_LEN);
            }
        }

        if (strncmp((const char *)cfg_info->lang,(const char *)f_tnl_config_params.lang, MDM_LANG_CODE_LEN) != 0)
        {
            config_status = MDM_CONFIG_SI_LANG_CHANGED;
            break;
        }
        else if (region_config_info->bouquet_id[0] == MDM_INVALID_BOUQUET_ID)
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
                if (0 != strcmp((char *)cfg_info[row_index].bouquet_id,(char *)region_config_info->bouquet_id))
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
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    static MDM_STORAGE_STATE    last_storage_state = 0; /* To ignore two storage state notifications in case of ext2 support */

    MDM_DECLARE_FUNCTION("MDM_TNL_StorageCallbkHandler");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("storage_type:%d storage_state:%d", storage_type,storage_state));

    if(storage_type == MDM_STORAGE_TYPE_HDD)
    {
        switch (storage_state)
        {
            case MDM_STORAGE_STATE_PVR:		/* hdd is connected */
            {

                msg_event   = MDM_INT_EV_VALIDATE_DB_FILE;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                MDM_PostEventToMDM(msg_event, NULL, 0);
            }
            break;

            case MDM_STORAGE_STATE_DISCONNECT:	/* hdd is removed */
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

            case MDM_STORAGE_STATE_RELEASE_ACCESS:	/* hdd is released in case of warm reboot */
            {

                f_tnl_config_params.storage_state = MDM_STORAGE_STATE_SUSPEND;

                MDM_TNL_ClientNotifyDBStatus(NULL,	API_MDM_VOD_DB_DELETED,  API_MDM_VOD_DB_UPDATE_STORAGE_FAILED,0);

                MDM_DBE_CloseDB(f_tnl_config_params.tnl_toc_db_handle);
                MDM_DBE_CloseDB(f_tnl_config_params.tnl_cfg_db_handle);
                MDM_DBE_CloseDB(f_tnl_config_params.tnl_vod_db_handle);

                f_tnl_config_params.tnl_toc_db_handle = NULL;
                f_tnl_config_params.tnl_cfg_db_handle = NULL;
                f_tnl_config_params.tnl_vod_db_handle = NULL;

                /* Ack to xtv in same call back context */
                mdm_status = MDM_SE_AcknowledgeStorage(
                f_tnl_config_params.thumbnail_config.common.image_storage_type, MDM_STORAGE_STATE_RELEASE_ACCESS);

            }
            break;


            case MDM_STORAGE_STATE_ON:
            {
                if(last_storage_state != MDM_STORAGE_STATE_ON)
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
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Unknown storage state event is received"));
            }
            break;
        }
        last_storage_state = storage_state;
        switch (storage_event)
        {
            case MDM_STORAGE_EVENT_DELDIR_SUCCESS:
            {
                msg_event = MDM_INT_EV_DELETE_DIR_COMPLETE;
                f_pending_for_del_dir_response = false;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW);
                MDM_PostEventToMDM(msg_event, NULL, 0U);
            }
            break;

            case MDM_STORAGE_EVENT_DELDIR_FAILED:
            {
                /* suspend cache manager incase of directory delete failed */
                msg_event = MDM_INT_EV_STORAGE_STATUS;
                f_pending_for_del_dir_response = false;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                pl_storage.storage_status   = MDM_SOURCE_STORAGE_STATUS_INACTIVE;
                pl_storage.sub_storage_state = MDM_STORAGE_STATE_UNDEF;


                MDM_PostEventToMDM(msg_event, &pl_storage, sizeof(pl_storage));
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Unknown sorage_event event:%d is received",storage_event));
            }
            break;
        }
   }
   else if(storage_type == MDM_STORAGE_TYPE_TMPFS)
    {
        switch (storage_event)
        {

            case MDM_STORAGE_EVENT_DELDIR_SUCCESS:
            {
                msg_event = MDM_INT_EV_DELETE_DIR_COMPLETE;
                f_pending_for_del_dir_response = false;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_TNL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW);
                MDM_PostEventToMDM(msg_event, NULL, 0U);

                break;
            }
            default:
            {
                MDM_LOG_ERROR(("Unknown sorage_event event:%d is received",storage_event));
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
        f_tnl_source_status = MDM_TNL_INT_STATE_SUSPEND;
    }
    else
    {
        f_tnl_source_status = MDM_TNL_INT_STATE_RUNNING;

        /* In case of monitor time set and the ethernet is plugged out/in, the storage should not be
         * spinned up , it should happen only if there are any OOB or catalogue request.*/
        if (MDM_TNL_METADATA_STATE_COMPLETE != f_mdm_tnl_metadata_state)
        {
            if(f_tnl_is_storage_spinned_down)
            {
                /* request HDD for Spin up */
                MDM_SE_ChangeStorageStatus(storage_to_be_spinned_down);

                f_tnl_is_storage_spinned_down = false;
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
    SYSTEMTIME_CLOCK_CALENDAR   clockcalendar = {0},encNextUpdateTime = {0},encLastCachedTime = {0}, encLastUpdateCheckTime = {0}, uxpLastCacheTime = {0};
    SYSTEMTIME_TIMEDATE   systemtime = 0U;
    uint32_t                    copied_size = 0U;
    int8_t *diag_start_header = {"***************** THUMBNAIL FEATURE INFO START *************** \n"};
    int8_t *diag_end_header =   {"***************** THUMBNAIL FEATURE INFO END ***************** \n"};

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
                                            &clockcalendar);
        }
        if(f_tnl_config_params.vod_control_file_schema.next_update_time)
        {
            systemtime = f_tnl_config_params.vod_control_file_schema.next_update_time;
            SYSTEMTIME_UtcToLocal(&systemtime);
            SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime,&encNextUpdateTime);
        }
        if(f_tnl_config_params.vod_control_file_schema.enc_db_download_time)
        {
            systemtime = f_tnl_config_params.vod_control_file_schema.enc_db_download_time;
            SYSTEMTIME_UtcToLocal(&systemtime);
            SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime,&encLastCachedTime);
        }
        if(f_tnl_config_params.vod_control_file_schema.enc_last_update_check_time)
        {
            systemtime = f_tnl_config_params.vod_control_file_schema.enc_last_update_check_time;
            SYSTEMTIME_UtcToLocal(&systemtime);
            SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime,&encLastUpdateCheckTime);
        }
        if(f_uxp_db_info.uxp_db_download_time)
        {
            systemtime = f_uxp_db_info.uxp_db_download_time;
            SYSTEMTIME_UtcToLocal(&systemtime);
            SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime,&uxpLastCacheTime);
        }

        copied_size += snprintf(
                        (char*)downloaded_buffer + copied_size,                                   /* destination buffer. dump all details into this */
                        buffer_size - copied_size,                                                /* only 'n' will be copied into buffer */
                        (const char*)diag_start_header);

        if(f_tnl_config_params.req_toc_and_image_caching)
        {
            copied_size += snprintf(
                            (char*)downloaded_buffer + copied_size,                                                              /* destination buffer. dump all details into this */
                            buffer_size - copied_size,                                                                           /* only 'n' will be copied into buffer */
                            (const char*)f_tnl_diagnostics_info,                                                                 /* buffer will hold the format specifier of diagnostics info */
                            f_tnl_downloaded_details.total_image_count,                                                          /* total Records present in TOC */
                            f_tnl_downloaded_details.success_count,                                                              /* no of images are downloaded successfully */
                            f_tnl_downloaded_details.failure_count,                                                              /* no of images are failed to download */
                            clockcalendar.day,clockcalendar.month,clockcalendar.year,                                            /* at what data last cache happend for tnl */
                            clockcalendar.hour,clockcalendar.minute,clockcalendar.second,                                        /* at what time last cache happend for tnl 24Hrs format */
                            f_tnl_config_params.thumbnail_config.common.schema_version,                                          /* schema version of db files */
                            f_tnl_config_params.storage_state,                                                                   /* what is the staus of storage */
                            f_mdm_tnl_metadata_state,                                                                            /* what is the status of metadata */
                            f_tnl_config_params.unique_row_id,                                                                   /* used to find how frequent changes are happening in HE */
                            f_tnl_is_storage_spinned_down?("Yes"):("No"),                                                        /* did TNL request spin down to XTV or not */
                            f_tnl_config_params.vod_control_file_schema.image_download_status?("COMPLETED"):("NOT COMPLETED"));  /* Image Caching is over or not */
        }

        copied_size += snprintf(
                        (char*)downloaded_buffer + copied_size,                                                             /* destination buffer. dump all details into this */
                        buffer_size - copied_size,                                                                          /* only 'n' will be copied into buffer */
                        (const char*)f_vod_diagnostics_info,                                                                    /* buffer will hold the format specifier of diagnostics info */
                        f_tnl_config_params.vod_control_file_schema.db_schema_version,                                      /*ENC DB Schema version */
                        f_tnl_config_params.vod_control_file_schema.db_version,                                             /*ENC DB Version*/
                        f_tnl_config_params.vod_control_file_schema.db_file_name,                                           /* ENC DB File Name*/
                        f_tnl_config_params.vod_control_file_schema.db_download_status?("Downloaded") :("Not Downloaded"),  /* ENC Download Status */
                        f_tnl_config_params.vod_control_file_schema.enc_compressedDB_file_size,                             /* ENC compressed DB size */
                        f_tnl_config_params.vod_control_file_schema.enc_uncompressedDB_file_size,                           /* ENC uncompressed DB size */
                        encLastUpdateCheckTime.day,encLastUpdateCheckTime.month,encLastUpdateCheckTime.year,                /*ENC Last Cached Date */
                        encLastUpdateCheckTime.hour,encLastUpdateCheckTime.minute,encLastUpdateCheckTime.second,            /*ENC Last Cached Time */
                        encLastCachedTime.day,encLastCachedTime.month,encLastCachedTime.year,                               /*ENC Last Cached Date */
                        encLastCachedTime.hour,encLastCachedTime.minute,encLastCachedTime.second,                           /*ENC Last Cached Time */
                        encNextUpdateTime.day,encNextUpdateTime.month,encNextUpdateTime.year,                               /*ENC Next Update Date */
                        encNextUpdateTime.hour,encNextUpdateTime.minute,encNextUpdateTime.second,                           /*ENC Next Update Time*/
                        f_tnl_config_params.vod_control_file_schema.file_schema_version,                                    /* Control File Schema Version */
                        f_tnl_config_params.vod_control_file_schema.ctrl_file_version,                                      /* Control File Version */
                        f_uxp_db_info.uxp_db_download_status?f_uxp_db_info.uxp_db_file_name : ("Not Available"),            /* UXP DB File Name*/
                        f_uxp_db_info.uxp_db_download_status?("Downloaded") :("Not Downloaded"),                            /* UXP Download Status */
                        f_uxp_db_info.uxp_db_file_size,                                                                     /* UXP DB File Size*/
                        uxpLastCacheTime.day,uxpLastCacheTime.month,uxpLastCacheTime.year,                                  /*UXP Last Cached Date */
                        uxpLastCacheTime.hour,uxpLastCacheTime.minute,uxpLastCacheTime.second,                              /*UXP Last Cached Time */
                        f_tnl_config_params.vod_control_file_schema.catalogue_id,                                           /* Catalogue Id  */
                        f_tnl_config_params.vod_control_file_schema.bouquet_id,                                             /* bouquet id */
                        f_tnl_config_params.vod_control_file_schema.region_id);                                             /* what region application asked mdm to collect images */

        copied_size += snprintf(
                        (char*)downloaded_buffer + copied_size,                                   /* destination buffer. dump all details into this */
                        buffer_size - copied_size,                                                /* only 'n' will be copied into buffer */
                        (const char*)diag_end_header);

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
 *  Function Name : MDM_TNL_UpdateConfigOnDBDownload
 *****************************************************************************/
 /*!
 *  \brief             Updates the CFG DB once the DB is downloaded successfully.
 *
 *  \param[in]              none
 *
 *  \return                  None
 *
 *****************************************************************************/
static void MDM_TNL_UpdateConfigOnDBDownload(void)
{
    SYSTEMTIME_TIMEDATE systemtime = 0;
    MDM_DECLARE_FUNCTION("MDM_TNL_UpdateConfigOnDBDownload");
    MDM_LOG_FN_ENTRY();

    SYSTEMTIME_GetTime(&systemtime);
    f_tnl_config_params.vod_control_file_schema.db_download_status = true;

    f_tnl_config_params.vod_control_file_schema.file_schema_version = f_vod_db_control_file_params.file_schema_ver;
    f_tnl_config_params.vod_control_file_schema.ctrl_file_version = f_vod_db_control_file_params.file_version;
    f_tnl_config_params.vod_control_file_schema.db_schema_version = f_vod_db_control_file_params.vod_file_data.db_schema_ver;
    f_tnl_config_params.vod_control_file_schema.db_version= f_vod_db_control_file_params.vod_file_data.db_version;

    memcpy( f_tnl_config_params.vod_control_file_schema.lang,
          f_vod_db_control_file_params.vod_file_data.lang,
          sizeof(f_vod_db_control_file_params.vod_file_data.lang));

    memcpy(f_tnl_config_params.vod_control_file_schema.db_file_name, f_new_db_file_name, sizeof(f_tnl_config_params.vod_control_file_schema.db_file_name));

    f_tnl_config_params.vod_control_file_schema.image_download_status = false;
    /* Update the ENC download time*/
    f_tnl_config_params.vod_control_file_schema.enc_db_download_time = systemtime;
    MDM_LOG_INFO1(("DB download time updated %u",f_tnl_config_params.vod_control_file_schema.enc_db_download_time));
    MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema, 1, MDM_CM_ACTION_TYPE_UPDATE);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_VODDB_UnCompress
 *****************************************************************************/
 /*!
 *  \brief             This function will uncompress the downloaded VOD db and
 *                     Update the storage path and database file name with
 *					   uncompressed file name.
 *
 *  \param[in]		   none
 *
 *  \return            Returns the status of the request as MDM_INT_STATUS.
 *                          possible values are
 *                          MDM_INT_STATUS_OK - Success.
 *                          MDM_INT_STATUS_NOT_OK - Uncompression failed.
 *
 *****************************************************************************/

static MDM_INT_STATUS MDM_TNL_VODDB_UnCompress(void)
{
    uint8_t             uncompressed_db_file_name[MDM_VOD_DB_NAME_LENGTH] = {0};
    uint8_t             uncompressed_db_storage_path[MDM_VOD_DB_STORAGE_PATH_LENGTH] = {0};
    uint8_t             compressed_db_storage_path[MDM_VOD_DB_STORAGE_PATH_LENGTH] = {0};
    uint8_t *           file_name_ptr = NULL;
    FILE *              compressed_file_ptr = NULL;
    FILE *              uncompressed_file_ptr = NULL;
    MDM_INT_STATUS      status = MDM_INT_STATUS_NOT_OK;
#ifdef ZLIB_MULTI_FS_SUPPORT
    ZLIB_PORT_FILE_INFO zlib_input_fp_info = {0};
    ZLIB_PORT_FILE_INFO zlib_output_fp_info = {0};
#endif

    MDM_DECLARE_FUNCTION("MDM_TNL_VODDB_UnCompress");
    MDM_LOG_FN_ENTRY();

    /* Uncompressed db file name should be .db not .zlib  Replace zlib with db extension */
    file_name_ptr = (uint8_t *)strstr((const char *)f_new_db_file_name, "zli");

    if(file_name_ptr != NULL)
    {
        strncpy((char *)uncompressed_db_file_name,
            (const char *)f_new_db_file_name,
            file_name_ptr - f_new_db_file_name);
        sprintf((char *)(uncompressed_db_file_name+(file_name_ptr - f_new_db_file_name)), "%s","db");

        /* Open the compressed DB */
        sprintf((char *) compressed_db_storage_path,
            "%s://%s%s%s",
            f_tnl_config_params.thumbnail_config.common.image_storage_type,
            MDM_TNL_TOC_DIRECTORY_NAME,
            URL_SLASH_CHAR,
            f_new_db_file_name);

        compressed_file_ptr = OFS_WRAP_Open(compressed_db_storage_path, READONLY);

        if(compressed_file_ptr != NULL)
        {
            /* Open the uncompressed DB */
            sprintf((char *) uncompressed_db_storage_path,
                "%s://%s%s%s",
                f_tnl_config_params.thumbnail_config.common.image_storage_type,
                MDM_TNL_TOC_DIRECTORY_NAME,
                URL_SLASH_CHAR,
                uncompressed_db_file_name );

            uncompressed_file_ptr = OFS_WRAP_Open((const uint8_t *)uncompressed_db_storage_path, READWRITE_WRITE_FROM_BEGINNING);
            if(uncompressed_file_ptr != NULL)
            {

#ifdef ZLIB_MULTI_FS_SUPPORT
                zlib_input_fp_info.fp = compressed_file_ptr;
                zlib_input_fp_info.scheme= ZLIB_OFS_FILE_SCHEME;

                zlib_output_fp_info.fp = uncompressed_file_ptr;
                zlib_output_fp_info.scheme= ZLIB_OFS_FILE_SCHEME;

                status = (MDM_STATUS)ZLibUncompressFile( (void*)&zlib_input_fp_info, (void*)&zlib_output_fp_info );
#else
                status = (MDM_STATUS)ZLibUncompressFile(compressed_file_ptr, uncompressed_file_ptr);
#endif

                if(status != OK) /* Z_OK ==> 0 */
                {
                    OFS_WRAP_Close(uncompressed_file_ptr);
                    /* Delete the DB file which was created & is empty */
                    MDM_SE_DeleteData(uncompressed_db_storage_path);

                    MDM_LOG_FATAL(("Uncompress failed: Status = %d, File = 0x%x, OutFile = 0x%x",
                        status, compressed_file_ptr, uncompressed_file_ptr));
                }
                else
                {
                    /* Uncompress the DB only if the size < 20MB */
                    if (((OFS_FILE_INFO *)uncompressed_file_ptr)->size < MAX_UNCOMPRESSED_DB_FILE_SIZE)
                    {
                        memset(f_new_db_file_name, 0x00, sizeof(f_new_db_file_name));
                        memcpy(f_new_db_file_name, uncompressed_db_file_name, sizeof(f_new_db_file_name));

                        /* Update the storage path with uncompressed db file names */
                        memset(f_tnl_config_params.toc_param_data->toc_storage_path, 0X00, sizeof(f_tnl_config_params.toc_param_data->toc_storage_path));
                        memcpy(f_tnl_config_params.toc_param_data->toc_storage_path, uncompressed_db_storage_path, sizeof(uncompressed_db_storage_path));
                        MDM_CM_UpdateStoragePath(f_tnl_config_params.tnl_bg_session, f_tnl_config_params.toc_param_data->toc_storage_path);

                        /* Updating the compressed and Uncompressed new downloaded DB size */
                        f_tnl_config_params.vod_control_file_schema.enc_compressedDB_file_size = f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB;
                        f_tnl_config_params.vod_control_file_schema.enc_uncompressedDB_file_size = ((OFS_FILE_INFO *)uncompressed_file_ptr)->size;

                        f_tnl_config_params.thumbnail_config.index_config.media_file_size_in_KB = ((OFS_FILE_INFO *)uncompressed_file_ptr)->size;
                        MDM_LOG_INFO1(("Uncompress success: Status = %d, File = %s, size = %d",
                            status, uncompressed_file_ptr, ((OFS_FILE_INFO *)uncompressed_file_ptr)->size));
                        OFS_WRAP_Close(uncompressed_file_ptr);
                    }
                    else
                    {
                        MDM_LOG_ERROR(("UnCompressing DB Failed as it exceeds %d MB data", (MAX_UNCOMPRESSED_DB_FILE_SIZE/BYTE_PER_MB)));
                        OFS_WRAP_Close(uncompressed_file_ptr);
                        status = MDM_INT_STATUS_NOT_OK;
                    }
                }
            }
            else
            {
                MDM_LOG_ERROR(("OFS_WRAP_Open failed for UnCompressed DB"));
            }
            OFS_WRAP_Close(compressed_file_ptr);
        }
        else
        {
            MDM_LOG_ERROR(("OFS_WRAP_Open failed for Compressed DB"));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Not Zlib Compressed File name:%s",f_tnl_config_params.vod_control_file_schema.db_file_name));
    }

    if(status == OK)
    {
        /* Delete the compressed .zli file as we uncompressed the db */
        MDM_SE_DeleteData(compressed_db_storage_path);
    }
    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ValidateDB
 *****************************************************************************/
 /*!
 *  \brief             This function will generates the checksum using md5
 *                      algorithm and validates with the checksum present in VOD DB
 *
 *  \param[in]		   none
 *
 *  \return            Returns the status of the request as MDM_INT_STATUS.
 *                          possible values are
 *                          MDM_INT_STATUS_OK - Success.
 *                          MDM_INT_STATUS_NOT_OK - validation failed.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ValidateDB(void)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    Md5Ctx              md5_context = {{0}};
    OBJ_TAG             obj_handle = OFS_INVALID_OBJECT_HANDLE;
    uint8_t             *pbuffer = NULL;
    uint8_t             digest[16] = {0};
    uint8_t             * pchecksum;
    uint8_t             ctrl_file_checksum[16] = {0};
    uint8_t             temp_buf[2] = {0,0};
    uint16_t            cnt = 0;
    uint8_t             compressed_db_storage_path[MDM_VOD_DB_STORAGE_PATH_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_ValidateDB");
    MDM_LOG_FN_ENTRY();

        sprintf((char *) compressed_db_storage_path,
                "%s://%s%s%s",
                f_tnl_config_params.thumbnail_config.common.image_storage_type,
                MDM_TNL_TOC_DIRECTORY_NAME,
                URL_SLASH_CHAR,
                f_new_db_file_name);
    /* Open the VOD DB to generate checksum using MD% algorithm */
    mdm_status = MDM_SE_Open(
                            (UBYTE *)compressed_db_storage_path,
                            (uint8_t *)"r",
                            &obj_handle);
    MDM_LOG_INFO1(("MDM_TNL_ValidateDB: size %u & compressed_db_storage_path [%s] & mdm_status %d",
    f_vod_db_control_file_params.vod_file_data.file_size_in_bytes, compressed_db_storage_path, mdm_status));

    if((MDM_INT_STATUS_OK == mdm_status) && (f_vod_db_control_file_params.vod_file_data.file_size_in_bytes))
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                           (f_vod_db_control_file_params.vod_file_data.file_size_in_bytes), /* size in bytes */
                           (void **)&pbuffer);
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        mdm_status = MDM_SE_Read(
                        obj_handle,
                        pbuffer,
                        f_vod_db_control_file_params.vod_file_data.file_size_in_bytes );

    }
    else
    {
        MDM_LOG_ERROR(("Validation failed"));
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        memset(digest, 0x00, 16);
        CORE_Md5Init((void *) &md5_context);
        CORE_Md5Update((void*)&md5_context, pbuffer,  f_vod_db_control_file_params.vod_file_data.file_size_in_bytes , 0);
        CORE_Md5Final(digest, (void*)&md5_context);

        /* Converting 32 byte checksum hexdecimalstring to 16 byte value */
        pchecksum = f_vod_db_control_file_params.vod_file_data.checksum;
        for(; cnt <16; cnt++)
        {
                sprintf((char *)temp_buf, "0x%c%c", pchecksum[0], pchecksum[1]);
                ctrl_file_checksum[cnt] = strtoul((const char *)temp_buf, NULL , 16);
                pchecksum += 2 * sizeof(uint8_t);
        }

        /* MD5 genrated checksum has to be matched with the checksum present in VOD DB*/
        if(memcmp(digest, ctrl_file_checksum, 16) == 0)
        {
            MDM_LOG_INFO1(("Checksum Validation Success"));
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            MDM_LOG_ERROR(("Checksum Validation failed"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    if (pbuffer != NULL)
    {
        /* Free the memory allocated for validation */
        MDM_CTRL_FreeMemory((void *)pbuffer);
    }

    if ( (obj_handle != OFS_INVALID_OBJECT_HANDLE) && (MDM_INT_STATUS_OK != MDM_SE_Close(obj_handle)) )
    {
        MDM_LOG_ERROR(("Failed to close the file"));
    }







    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleDBComplete
 *****************************************************************************/
 /*!
 *  \brief             This function will be called by CM to notify DB downloaded.
 *                     It will take the decision to uncompress the given db and update
 *                     db download status. Notifies the Data Provider with db download status.
 *
 *  \param[in]		   Void * data - File Acquired status
 *
 *  \return            Returns the status of the request as MDM_INT_STATUS.
 *                          possible values are
 *                          MDM_INT_STATUS_OK - Success.
 *                          MDM_INT_STATUS_NOT_OK - Uncompression failed.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_HandleDBComplete(void *data)
{
    MDM_INT_STATUS       status = MDM_INT_STATUS_OK;
    bool                 file_acquired = *((bool *)data); /* data has to be decided */
    uint8_t             db_storage_path[MDM_VOD_DB_STORAGE_PATH_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleDBComplete");
    MDM_LOG_FN_ENTRY();

    if (file_acquired)
    {
        f_tnl_config_params.tnl_index_file_type = MDM_TNL_INDEX_FILE_TYPE_UNDEF;

        /* Validate the checksum on downloaded file (xxx.zli) */
        status = MDM_TNL_ValidateDB();
            if (MDM_INT_STATUS_OK != status)
            {
            /* Notify Checksum failed */
                MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name,
                    API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_CHECKSUM_FAILED,0);
            }

        /* Uncompress the db if it is compressed */
        if ((MDM_INT_STATUS_OK == status) &&
            (strcmp((const char *)f_vod_db_control_file_params.vod_file_data.compression_schema,"NONE") != 0))
        {
            status = MDM_TNL_VODDB_UnCompress();
            if (MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_INFO1(("MDM_TNL_HandleDBComplete: uncompress failed [%s]", f_tnl_config_params.vod_control_file_schema.db_file_name));
                /* Notify Uncompress failed */
                MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name,
                        API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_UNCOMPRESS_FAILED,0);
            }
        }

        if (MDM_INT_STATUS_OK == status)
        {
            MDM_TNL_ClientNotifyDBStatus(f_new_db_file_name,
                    API_MDM_VOD_DB_DOWNLOADED, API_MDM_VOD_DB_UPDATE_REASON_UNDEF,0);
            MDM_LOG_INFO1(("MDM_TNL_HandleDBComplete: Notify DB [%s]", f_new_db_file_name));

            sprintf((char *) db_storage_path,
                "%s://%s%s%s",
                f_tnl_config_params.thumbnail_config.common.image_storage_type,
                MDM_TNL_TOC_DIRECTORY_NAME,
                URL_SLASH_CHAR,
                f_tnl_config_params.vod_control_file_schema.db_file_name);

            MDM_SE_DeleteData(db_storage_path);
            MDM_LOG_INFO1(("MDM_TNL_HandleDBComplete: delete old DB storage path [%s]", db_storage_path));

            /* After deletion of old DB only, we will update the config DB with new DB info */
            MDM_TNL_UpdateConfigOnDBDownload();

            /* Once the DB is replaced and notified for On Demand request,
             * cancel the alarm if valid
             */
            if(f_ondemand_request_in_progress)
            {
                f_ondemand_request_db_acquired = true;
                f_ondemand_request_in_progress = false;

                MDM_LOG_INFO1(("On demand fetch alarm %u", f_tnl_config_params.alarm_handle));

                /* If the On demand fetch timer is active, cancel the alarm */
                MDM_TNL_CancelAlarm();

                /* Restore back the retrial count */
                MDM_CM_UpdateConfigParams(
                                MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                                f_tnl_config_params.tnl_bg_session,
                                (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));
            }
        }
        else
        {
            sprintf((char *) db_storage_path,
                "%s://%s%s%s",
                f_tnl_config_params.thumbnail_config.common.image_storage_type,
                MDM_TNL_TOC_DIRECTORY_NAME,
                URL_SLASH_CHAR,
                f_new_db_file_name);

            /* As the uncompression failed we can keep the old DB  */
            MDM_SE_DeleteData(db_storage_path);
            MDM_LOG_INFO1(("MDM_TNL_HandleDBComplete: [Failed case] delete storage path [%s]", db_storage_path));

            memset(db_storage_path,0x00, sizeof(db_storage_path));

            /* Failure to get new DB, update storage path of old DB  */
            sprintf((char *) db_storage_path,
                "%s://%s%s%s",
                f_tnl_config_params.thumbnail_config.common.image_storage_type,
                MDM_TNL_TOC_DIRECTORY_NAME,
                URL_SLASH_CHAR,
                f_tnl_config_params.vod_control_file_schema.db_file_name);

            memset(f_tnl_config_params.toc_param_data->toc_storage_path,
                0x00, sizeof(f_tnl_config_params.toc_param_data->toc_storage_path));

            memcpy(f_tnl_config_params.toc_param_data->toc_storage_path,
                db_storage_path, (sizeof(f_tnl_config_params.toc_param_data->toc_storage_path) ));

            /* Next update time has to be updated in failure case also */
            MDM_TNL_UpdateRecordInCfgFile(&f_tnl_config_params.vod_control_file_schema,
                1, MDM_CM_ACTION_TYPE_UPDATE);

            if(f_ondemand_request_in_progress)
            {
                f_ondemand_request_db_acquired = false;
                f_ondemand_request_in_progress = false;

                /* If the On demand fetch timer is active, cancel the alarm */
                MDM_TNL_CancelAlarm();
            }
            /* Restore back the retrial count */
            MDM_CM_UpdateConfigParams(
                            MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                            f_tnl_config_params.tnl_bg_session,
                            (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));
            MDM_SE_ChangeStorageStatus(true);

            f_is_caching_inprogress = false;

            f_tnl_is_storage_spinned_down = true;

        }
        MDM_TNL_StartMonitoringVODDBUpdates();
    }
    else
    {
        /* Not required to be handled as db_download_status will be false until
        it is downloaded successfully */
        MDM_LOG_ERROR(("file not acquired"));
    }
    MDM_LOG_FN_EXIT(status);

    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleIndexFileDownloadFailure
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to inform the client that there
 *                  has been download failure
 *                  Randomised timer will be set if the failure is first time,
 *                  on subsequent failures the timer will be of fixed hours and
 *                  the HDD will be spinned down for Primary session
 *
 *  \param[in]      file_acquired - Download status
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_TNL_HandleIndexFileDownloadFailure(MDM_CM_CLIENT_TYPE_STATUS *file_acquired)
{
    SYSTEMTIME_TIMEDATE     systemtime = 0;
    MDM_CM_TOC_INFO*        toc_session_info = NULL;
    uint32_t                session_handle = MDM_CM_INVALID_SESSION_HANDLE;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleIndexFileDownloadFailure");
    MDM_LOG_FN_ENTRY();
    do
    {
        toc_session_info = (MDM_CM_TOC_INFO*)file_acquired->data;
        if(NULL == toc_session_info)
        {
            MDM_LOG_ERROR(("toc_session_info is null"));
            break;
        }
        /* If the on demand request fails and the alarm is active, cancel the alarm
         * start the monitoring timer and notify previous db availability
         */
        MDM_LOG_INFO1(("f_ondemand_request_in_progress %u", f_ondemand_request_in_progress));
        if(f_ondemand_request_in_progress)
        {
            f_ondemand_request_db_acquired = false;
            f_ondemand_request_in_progress = false;

            /* If the On demand fetch timer is active, cancel the alarm */
            MDM_TNL_CancelAlarm();

            if(file_acquired->error_status == ERR_OFS_DNS_NAME_RESOLVE_ERROR)
            {
                MDM_LOG_INFO1(("notify client file download failure as API_MDM_VOD_DB_UPDATE_DNS_ERROR"));
                MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_DNS_ERROR, 0);
            }

            else if(f_tnl_config_params.vod_control_file_schema.db_download_status == false)
            {
                MDM_LOG_INFO1(("notify client file download failure"));
                MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_DLD_FAILED,
                        toc_session_info->response_code);
            }
            else
            {
                /* Notify the old db if exists and not expired */
                MDM_LOG_INFO1(("notify client %s", f_tnl_config_params.vod_control_file_schema.db_file_name));
                SYSTEMTIME_GetTime(&systemtime);
                if((f_tnl_config_params.vod_control_file_schema.db_download_status) &&
                    (f_tnl_config_params.vod_control_file_schema.enc_db_download_time >
                          (systemtime -  (f_tnl_config_params.thumbnail_config.index_config.random_server_reqtime / NUMBER_OF_MILLISECONDS_PER_SEC))))
                {
                    MDM_TNL_ClientNotifyDBStatus(f_tnl_config_params.vod_control_file_schema.db_file_name, API_MDM_VOD_DB_DOWNLOADED,
                                API_MDM_VOD_DB_UPDATE_NO_UPDATE,0);
                }
                else
                {
                    MDM_LOG_INFO1(("notify client file download failure as cache has expired"));
                        MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_DLD_FAILED, 0);
                }
            }

            /* Restore back the retrial count */
            MDM_CM_UpdateConfigParams(
                            MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                            f_tnl_config_params.tnl_bg_session,
                            (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));

            /* Update the session handle with BG session */
            session_handle = f_tnl_config_params.tnl_bg_session;
        }
        else
        {
            f_tnl_config_params.tnl_index_file_type = MDM_TNL_INDEX_FILE_TYPE_UNDEF;

            if(f_tnl_config_params.vod_control_file_schema.db_download_status == false)
            {
                    MDM_TNL_ClientNotifyDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_DLD_FAILED,
                            toc_session_info->response_code);
            }

            MDM_TNL_UpdateNextDBUpdateTime();

            session_handle= file_acquired->session_handle;

            MDM_LOG_INFO1(("File download error"));
        }

        MDM_TNL_StartMonitoringVODAndImageCollection(session_handle);
    } while(false);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsTocBuildingRequired
 *****************************************************************************/
 /*!
 *  \brief          This function read the value MDM_REQ_TOC_AND_IMAGE_CACHING value from configuration file and return True
 *                  if Box required TOC and Image Caching else it return False
 *  \param[in/out]  is_toc_required - returns true/false
 *
 *****************************************************************************/
static void MDM_TNL_IsTocBuildingRequired(bool*    is_toc_required)
{
    MDM_DECLARE_FUNCTION("MDM_TNL_IsTocBuildingRequired");
    *is_toc_required = TRUE;
    if(FALSE == f_tnl_config_params.req_toc_and_image_caching)
    {
      *is_toc_required = FALSE;
    }
    MDM_LOG_INFO1(("is_toc_required %d", *is_toc_required));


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
 *  \param[in]      notify_type - this is for rescue timer handling/db complete
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_TNL_NotificationFromCM(void *                      data,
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
                /* No need to handle the rescue timer event as TNL and Image Caching is disabled */
                /* TODO: This need to be handled in a proper way i.e., either by destroying the session or etc as part of the MDM refactoring */
                if(TRUE == f_tnl_config_params.req_toc_and_image_caching)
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
                else
                {
                    /* Don't take any action */
                    MDM_LOG_WARN(("No need to handle the rescue timer event as TNL and Image Caching is disabled"));
                }
            }
            break;

            case MDM_CM_NOTIFY_CLIENT_TYPE_FILE_COMPLETE:
            {
                file_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data;
                if(MDM_CM_SESSION_TYPE_TOC == MDM_GET_SESSION_TYPE(file_acquired->session_handle))
                {
                    if(file_acquired->session_handle == f_tnl_config_params.tnl_bg_session)
                    {
                        /* Process only if we are waiting for db download */
                        if((f_tnl_config_params.vod_control_file_schema.db_download_status == false) || (f_db_download_in_progress == true))
                        {
                            f_db_download_in_progress = false;
                            (void)MDM_TNL_HandleDBComplete(&file_acquired->acquired_status);
                        }
                    }
                    f_index_file_retrying = false;
                }
                else if(MDM_CM_SESSION_TYPE_FILE == MDM_GET_SESSION_TYPE(file_acquired->session_handle))
                {
                   (void)MDM_TNL_HandleRecommendDBStatus(file_acquired);
                    /* destroy the file session */
                    mdm_status = MDM_CM_DestroySession(file_acquired->session_handle);
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_WARN(("Destroying metadata session failed"));
                    }
                    file_acquired->session_handle = MDM_CM_INVALID_SESSION_HANDLE;
                }
            }
            break;

            case MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED:
            {
                MDM_LOG_INFO1(("TNL MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED"));
                file_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data;
                if(MDM_CM_SESSION_TYPE_TOC == MDM_GET_SESSION_TYPE(file_acquired->session_handle))
                {
                    /* For HTTP errors - 404 & 403 or max retrials tried, go for monitoring */
                    if(file_acquired->acquired_status == false)
                    {
                        MDM_TNL_HandleIndexFileDownloadFailure(file_acquired);
                        f_index_file_retrying = false;
                        f_db_download_in_progress = false;
                    }
                    else
                    {
                        MDM_LOG_INFO1(("Retrial Mode ON"));
                        f_index_file_retrying = true;
                    }
                }
                else if(MDM_CM_SESSION_TYPE_FILE == MDM_GET_SESSION_TYPE(file_acquired->session_handle))
                {
                   (void)MDM_TNL_HandleRecommendDBStatus(file_acquired);
                    /* destroy the file session */
                    mdm_status = MDM_CM_DestroySession(file_acquired->session_handle);
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_WARN(("Destroying metadata session failed"));
                    }
                    file_acquired->session_handle = MDM_CM_INVALID_SESSION_HANDLE;
                }
            }
            break;
            case MDM_CM_NOTIFY_CLIENT_TYPE_HEADER_DATA_ACQUIRED:
            {
                file_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data;
                if(MDM_CM_SESSION_TYPE_FILE == MDM_GET_SESSION_TYPE(file_acquired->session_handle))
                {
                    mdm_status = MDM_TNL_HandleHttpHeaderForRecommendDB(file_acquired);
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_WARN(("failed handling http header for recommendation"));
                    }
                }
                else if(MDM_CM_SESSION_TYPE_TOC == MDM_GET_SESSION_TYPE(file_acquired->session_handle))
                {
                    mdm_status = MDM_TNL_HandleHttpHeaderForENCDB(file_acquired);
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_WARN(("failed handling http header for ENC"));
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
 *          4. Close the database(for db clean up activity). Because we need to validate the db as well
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

    f_is_caching_inprogress = false;

    /* if timer is registered and still this api called, then there is issue. so
     * we must restart the TNL collection */

    /* if alaram is registerd, then cancel that as well */
    MDM_TNL_CancelAlarm();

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

            if (!f_tnl_config_params.tnl_cfg_db_handle)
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
                if( (f_is_tot_available) &&
                    (MDM_TNL_REQ_FOR_CATALOGUE_ID_IN_PROGRESS != f_mdm_tnl_metadata_state) &&
                    (MDM_TNL_REQ_FOR_OOB_MEDIA_PATH_IN_PROGRESS != f_mdm_tnl_metadata_state))
                {
                    status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
                }
                else
                {
                    f_tnl_updated_cfg_params_available = true;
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
 *  Function Name : MDM_TNL_InitAssetConfigParams
 *****************************************************************************/
 /*!
 *  \brief              Allocate and Initialise Asset config data.
 *
 *  \param[in]          void
 *
 *  \return             MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *  *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_InitAssetConfigParams(void)
{
    MDM_INT_STATUS              status          = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_InitAssetConfigParams");
    MDM_LOG_FN_ENTRY();
    do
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
    }while(false);

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ProcessSiLangChange
 *****************************************************************************/
 /*!
 *  \brief  		Stores the box SI Language in a global variable
 *
 *  \param[in]      void * ev_payload -> carries language to be set.
 *
 *  \return         none
 *  *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ProcessSiLangChange(void * ev_payload)
{
    bool is_si_language_changed = false;
    MDM_INT_STATUS    mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessSiLangChange");

    MDM_LOG_INFO1(("MDM_TNL_ProcessSiLangChange :%s\n", f_tnl_config_params.lang));

    if ((0 != f_tnl_config_params.lang[0]) &&
        (f_tnl_config_params.tnl_asset_config != NULL) &&
        (0 != strcmp((const char *)f_tnl_config_params.lang, (const char *)ev_payload)))
    {
        is_si_language_changed = true;
    }
    else
    {
        is_si_language_changed = false;
    }

    memset(f_tnl_config_params.lang, 0x00, sizeof(f_tnl_config_params.lang));
    memcpy(f_tnl_config_params.lang, ev_payload, MDM_LANG_CODE_LEN );

    /* For project enable with fixed time monitoring DB download not needed on language change.
       DB download will happen in next on Demand launch or on expiry of timer  */
    if(f_tnl_config_params.fixed_monitoring_time_reqd == false)
    {
       if((f_is_tot_available)&&(is_si_language_changed))
       {
           /* Clear the timer */
           MDM_TNL_CancelAlarm();

           if(MDM_INT_STATUS_OK != (
               mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config)))
           {
               MDM_LOG_FATAL(("Failed process configuration"));
           }
        }
    }

    MDM_LOG_INFO1(("MDM_TNL_ProcessSiLangChange :%s\n", f_tnl_config_params.lang));
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : ParseControlFileDBFileInfo
 *****************************************************************************/
 /*!
 *  \brief          Parses each database 'files' object information in control file.
 *
 *  \param[in]      idx = Index of file array
 *                        vod_json_file_item = file array.
 * \param[out]      vod_file_data - Parsed data.
 *
 *  \return         MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *  *
 *****************************************************************************/
static MDM_INT_STATUS ParseControlFileDBFileInfo(uint32_t idx,
                                                 SYSTEMUTIL_JSON_Item vod_json_file_item,
                                                 MDM_VOD_DB_FILE_DATA *vod_file_data)
{
    SYSTEMUTIL_JSON_Item        vod_json_object_1 = NULL,
                                json_array_index_item = NULL;
    char                        *json_string_item = NULL;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("ParseControlFileDBFileInfo");
    do
    {
        json_array_index_item = SYSTEMUTIL_JSON_Array_GetItem(vod_json_file_item, idx);
        if(NULL == json_array_index_item)
        {
            MDM_LOG_ERROR(("getting json_array_index_item for file_info failed"));
            break;
        }

        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, (char*)"catalogueID");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item catalogueID failed"));
            break;
        }
       vod_file_data->catalogue_id =  SYSTEMUTIL_JSON_Item_GetUInt32(vod_json_object_1);
        MDM_LOG_INFO1(("catalogue_id %u",vod_file_data->catalogue_id));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "dbSchemaVersion");
        if(NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting Item dbSchemaVersion failed"));
            break;
        }
        vod_file_data->db_schema_ver = SYSTEMUTIL_JSON_Item_GetUInt32(vod_json_object_1);
        MDM_LOG_INFO1(("db_schema_ver %u",vod_file_data->db_schema_ver));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "version");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item version failed"));
            break;
        }
        vod_file_data->db_version= SYSTEMUTIL_JSON_Item_GetUInt32(vod_json_object_1);
        MDM_LOG_INFO1(("db_version %u",vod_file_data->db_version));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "language");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item language failed"));
            break;
        }
        json_string_item = (char *)SYSTEMUTIL_JSON_Item_GetString(vod_json_object_1);
        memcpy(vod_file_data->lang,json_string_item,strlen(json_string_item));
        MDM_LOG_INFO1(("lang %s",vod_file_data->lang));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "fileSize");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item fileSize failed"));
            break;
        }
        vod_file_data->file_size_in_bytes = SYSTEMUTIL_JSON_Item_GetUInt32(vod_json_object_1);
        MDM_LOG_INFO1(("fileSize %u", vod_file_data->file_size_in_bytes));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "checksum");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item checksum failed"));
            break;
        }
        json_string_item = (char *)SYSTEMUTIL_JSON_Item_GetString(vod_json_object_1);
        memcpy(vod_file_data->checksum, json_string_item, strlen(json_string_item));
        MDM_LOG_INFO1(("checksum %s",vod_file_data->checksum));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "compressionScheme");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item compression_schema failed"));
            break;
        }
        json_string_item = (char *)SYSTEMUTIL_JSON_Item_GetString(vod_json_object_1);
        memcpy(vod_file_data->compression_schema, json_string_item, strlen(json_string_item));
        MDM_LOG_INFO1(("compression_schema %s",vod_file_data->compression_schema));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "encoding");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item encoding failed"));
            break;
        }
        json_string_item = (char *)SYSTEMUTIL_JSON_Item_GetString(vod_json_object_1);
        memcpy(vod_file_data->encoding, json_string_item, strlen(json_string_item));
        MDM_LOG_INFO1(("encoding %s",vod_file_data->encoding));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(json_array_index_item, "fileUri");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item fileUri failed"));
            break;
        }
        json_string_item = (char *)SYSTEMUTIL_JSON_Item_GetString(vod_json_object_1);
        memcpy(vod_file_data->file_uri, json_string_item, strlen(json_string_item));
        MDM_LOG_INFO1(("file_uri %s",vod_file_data->file_uri));

        mdm_status = MDM_INT_STATUS_OK;
    }while(false);

    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ParseControlFile
 *****************************************************************************/
 /*!
 *  \brief           Parses the control file & gets the 'file' info for the matching db schema version,
 *                   'catalougeId' & 'Metadata Lang'.
 *
 *  \param[in]       config_buffer = Config file to be parsed.
 *
 * \param[out]       vod_config_params - Parsed data.
 *
 *  \return          MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *  *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ParseControlFile(uint8_t* config_buffer,
                                               MDM_VOD_DB_CONTROL_FILE_PARAMS* vod_config_params)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS              temp_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS               status = SYSTEMUTIL_STATUS_FAILED;
    uint16_t                    files_array_size;
    uint16_t                    idx;
    SYSTEMUTIL_CTX_Context      vod_context = NULL;
    SYSTEMUTIL_JSON_Item        vod_json_obj = NULL;
    SYSTEMUTIL_JSON_Item        vod_json_object_1 = NULL,
                                json_array_item = NULL;
    bool                        matched = FALSE;
    xuint64_t                   value64;

    MDM_DECLARE_FUNCTION("MDM_TNL_ParseControlFile");
    MDM_LOG_FN_ENTRY();

    do
    {
        status = SYSTEMUTIL_CTX_ContextCreate(&vod_context,
                                        MDM_TNL_AllocateMemForConfigRead,
                                        MDM_TNL_FreeMem,
                                        NULL,
                                        NULL);
        if(SYSTEMUTIL_STATUS_OK != status)
        {
            MDM_LOG_ERROR(("create context failed"));
            break;
        }

        vod_json_obj = SYSTEMUTIL_JSON_Parse((char*)config_buffer, vod_context);
        if (NULL == vod_json_obj)
        {
            MDM_LOG_ERROR(("parsing control file failed for 0x%X",config_buffer));
            break;
        }

        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(vod_json_obj, (char*)"ctrlFileSchemaVersion");
        if(NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting item ctrlFileSchemaVersion failed"));
            break;
        }
        vod_config_params->file_schema_ver =  SYSTEMUTIL_JSON_Item_GetUInt32(vod_json_object_1);
        MDM_LOG_INFO1(("file_schema_ver %u",vod_config_params->file_schema_ver));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(vod_json_obj, "ctrlFileVersion");
        if(NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting ctrlFileVersion item failed"));
            break;
        }
        vod_config_params->file_version =  SYSTEMUTIL_JSON_Item_GetUInt32(vod_json_object_1);
        MDM_LOG_INFO1(("file_version %u",vod_config_params->file_version));


        vod_json_object_1 = SYSTEMUTIL_JSON_Object_GetItem(vod_json_obj, "nextUpdateTime");
        if (NULL == vod_json_object_1)
        {
            MDM_LOG_ERROR(("getting nextUpdateTime item failed"));
            break;
        }
       value64 =  SYSTEMUTIL_JSON_Item_GetUInt64(vod_json_object_1);
        vod_config_params->next_update_time =  value64 / 1000;
        MDM_LOG_INFO1(("next_update_time %u",vod_config_params->next_update_time));


        json_array_item = SYSTEMUTIL_JSON_Object_GetItem(vod_json_obj, "files");
        if (NULL == json_array_item)
        {
            MDM_LOG_ERROR(("getting DB files array item failed"));
            break;
        }

        files_array_size = SYSTEMUTIL_JSON_Array_GetSize(json_array_item);
        MDM_LOG_INFO1(("files_array_size %d ", files_array_size));
        vod_config_params->file_data_array_size = files_array_size;

        for (idx = 0; idx < files_array_size; idx++)
        {
            memset(&vod_config_params->vod_file_data, 0x00, sizeof(vod_config_params->vod_file_data));
            temp_status = ParseControlFileDBFileInfo(idx,
                                    json_array_item, &vod_config_params->vod_file_data);
            if (MDM_INT_STATUS_NOT_OK == temp_status )
            {
                MDM_LOG_ERROR(("getting DB item index in array item failed"));
                break;
            }
            else
             {
                if (( vod_config_params->vod_file_data.catalogue_id ==  MDM_Utils_Atoi((char *)f_tnl_config_params.vod_control_file_schema.catalogue_id)) &&
                    ( vod_config_params->vod_file_data.db_schema_ver ==  f_tnl_config_params.thumbnail_config.common.db_schema_version) &&
                    (strcmp((const char *)vod_config_params->vod_file_data.lang, (const char *)f_tnl_config_params.lang) == 0) )
                {
                    MDM_LOG_INFO1(("Found the matching DB file at index %d ",idx));
                    matched = TRUE;
                    break;
                }
            }
        }
        if((matched ==TRUE ) && (temp_status == MDM_INT_STATUS_OK))
        {
            mdm_status = MDM_INT_STATUS_OK;
        }
    }while(false);

    if(vod_json_obj)
    {
        SYSTEMUTIL_JSON_Item_Delete(vod_json_obj);
    }
    if(vod_context)
    {
        SYSTEMUTIL_CTX_ContextDestroy(vod_context);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RegisterDownloadStatusCallback
 *****************************************************************************/
 /*!
 *  \brief               Callback funtion registered for getting Download status.
 *
 *  \param[in]           db_clbk - callback function to be rgistered for download status.
 *
 *
 *  \return              MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *  *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_RegisterDownloadStatusCallback(MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN db_clbk)
{
    uint32_t indx = 0;
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_RegisterDownloadStatusCallback");
    MDM_LOG_FN_ENTRY();

    for(indx = 0; indx < MAX_SUPPORTED_CLIENTS; indx++)
    {
        if(NULL == f_dp_client_download_status_callback[indx])
        {
            f_dp_client_download_status_callback[indx] = db_clbk;

            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
    }

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Registering Download status callback Handler ERROR: No free slot found"));
    }

    return(mdm_status);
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
                                   MDM_TNL_TOC_DIRECTORY_NAME,
                                   URL_SLASH_CHAR,
                                   dbe_toc_data.unique_row_id % f_tnl_config_params.thumbnail_config.common.max_no_of_directories,
                                   URL_SLASH_CHAR,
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
static MDM_INT_STATUS MDM_TNL_UpdateDownloadStatus_cbk(void*                       toc_data,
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
    status_flags = status_flags | update_download_status;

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
                    MDM_DB_TNL_UPDATE_DOWNLOAD_STATUS);

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        /* execute a qury to mark all records as removed for the particular instance */
        mdm_status = MDM_DBE_Execute(
                     f_tnl_config_params.tnl_dbe_handle,
                     f_tnl_config_params.tnl_toc_db_handle,
                     MDM_DB_TNL_UPDATE_DOWNLOAD_STATUS,
                     NULL);
    }

    /* Not checking if the Rows Got really Updated.
         If the check is Required, then port the changes from
         mdm_tnl_cm_client.c....MDM_TNL_UpdateDownloadStatus_cbk  */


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
    /* This callback is introuced to avoid repeated quey firing in case of quota full issue.
        an extra query is added to reset all record status to DOWNLOAD_FAILED.
        Quota size was mocked and tested in Viasat.  */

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
  *  Function Name : MDM_TNL_ProcessAssetConfigForDBDownload
  *****************************************************************************/
  /*!
  *  \brief          This function will initiate the process of requesting catalogue
  *                  id and OOB media path if catalog id is invalid.
  *                  this function will be called in one instances:
  *                  1. Application sets the asset config params with MDM requesting
  *                     to download the DB file explicitly.
  *
  *  \param[in]     event_payload.- Asset Config params set by application
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ProcessAssetConfigForDBDownload(void * event_payload)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    API_MDM_ASSET_CONFIG_PARAMS *asset_config = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessAssetConfigForDBDownload");
    MDM_LOG_FN_ENTRY();

    asset_config = (API_MDM_ASSET_CONFIG_PARAMS *)event_payload;

    MDM_LOG_INFO1(("f_index_file_retrying %d",f_index_file_retrying));
    if(f_index_file_retrying)
    {
        MDM_LOG_INFO1(("BG session is retrying, destroy this seesion and go for On demand fetch"));
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
        f_index_file_retrying = false;

        /* Update the next update time only if the Control file is bein retried
         * In case of VOD DB retrial, the nect_update_time is already updated
         * on Ctrl file acquisition
         */
        if(f_tnl_config_params.tnl_index_file_type == MDM_TNL_INDEX_FILE_TYPE_CTRL)
        {
            MDM_TNL_UpdateNextDBUpdateTime();
            f_tnl_config_params.tnl_index_file_type = MDM_TNL_INDEX_FILE_TYPE_UNDEF;
        }
    }
    /* Destroy the session if there is no caching in progress */
    if(false == f_ondemand_request_in_progress && false == f_is_caching_inprogress
                                             && false == f_db_download_in_progress)
    {
        if(MDM_CM_INVALID_SESSION_HANDLE != f_tnl_config_params.tnl_bg_session)
        {
            MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
            f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
        }
    }
    /* We should not trigger the explicit request while we are waiting for the async response for delete cache*/
    if ((f_tnl_config_params.tnl_bg_session == MDM_CM_INVALID_SESSION_HANDLE) &&  (f_pending_for_del_dir_response ==  false))
    {
        MDM_LOG_INFO1(("Initiate DB Download"));

         /* Clears the monitoring timer on Explicit request */
         MDM_TNL_CancelAlarm();

        f_ondemand_request_db_acquired = false;
        f_ondemand_request_in_progress = true;

        if(MDM_INT_STATUS_OK != (mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config)))
        {
            MDM_LOG_FATAL(("Failed process configuration for On Demand"));
            f_ondemand_request_in_progress = false;

            /* Restore back the retrial count */
            MDM_CM_UpdateConfigParams(
                            MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT,
                            f_tnl_config_params.tnl_bg_session,
                            (void*)(&f_tnl_config_params.thumbnail_config.index_config.medialist_retrial_count));
        }
    }
    else
    {
        mdm_status = MDM_INT_STATUS_OK;
        MDM_LOG_INFO1(("DB Download in progress !!! with Session[0x%x]",f_tnl_config_params.tnl_bg_session));
    }

    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ClientNotifyDBStatus
 *****************************************************************************/
 /*!
 *  \brief            Notifies Failure state with valid reason for failure.
 *
 *  \param[in]        uint8_t * -  db_file_name
 *                    db_status - vod DB download state.
 *                    failure_reason - reason for failure.
 *
 *
 *  \return           none
 *  *
 *****************************************************************************/
static void  MDM_TNL_ClientNotifyDBStatus(uint8_t * db_file_name,
                                          API_MDM_VOD_DB_STATUS db_status,
                                          API_MDM_VOD_DB_UPDATE_REASON failure_reason,
                                          uint32_t error_code)
{
    uint8_t db_file_path[MDM_VOD_DB_STORAGE_PATH_LENGTH]  = {0};
    uint32_t indx = 0;
    API_MDM_DOWNLOAD_STATUS_DATA dld_status_data = {{0}};

    MDM_DECLARE_FUNCTION("MDM_TNL_ClientNotifyDBStatus");

    if (NULL != db_file_name)
    {
        sprintf(
             (char *)db_file_path,
             "%s://%s%s%s",
             f_tnl_config_params.thumbnail_config.common.image_storage_type,
             MDM_TNL_TOC_DIRECTORY_NAME,
             URL_SLASH_CHAR,
             db_file_name);
        MDM_LOG_INFO1(("Notify DB file path:%s ", db_file_path));
    }

    dld_status_data.asset_config_params.asset_type = API_MDM_ASSET_TYPE_METADATA;
    dld_status_data.asset_config_params.asset_property= API_MDM_ASSET_PROP_TYPE_ASSET_METADATA;
    dld_status_data.data.vod_db_info.db_status = db_status;
    /*  In case of timeout set failure reason as API_MDM_VOD_DB_UPDATE_NO_SERVER_RESPONSE */
    if(1 == error_code)
    {
        failure_reason = API_MDM_VOD_DB_UPDATE_NO_SERVER_RESPONSE;
    }

    dld_status_data.data.vod_db_info.failure_reason = failure_reason;
    dld_status_data.data.vod_db_info.db_file_name = db_file_path;
    dld_status_data.data.vod_db_info.error_code = error_code;
    MDM_LOG_INFO1(("Notify db_status :%d,failure_reason = %X,error_code = %X ", db_status,failure_reason,error_code));
    for(indx = 0; indx < MAX_SUPPORTED_CLIENTS; indx++)
    {
        /* notify DB file path  to Data Provider */
        if(f_dp_client_download_status_callback[indx] != NULL)
        {
            f_dp_client_download_status_callback[indx](&dld_status_data);
        }
    }

    return;
}


/*****************************************************************************
 *  Function Name : MDM_TNL_StartMonitoringVODDBUpdates
 *****************************************************************************/
 /*!
 *  \brief               Starts monitoring for VOD DB updates.
 *
 *  \param[in]       None
 *
 *
 *  \return             MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *  *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_StartMonitoringVODDBUpdates(void)
{
    MDM_INT_STATUS                  mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEMTIME_TIMEDATE				systemtime;
    uint32_t                        next_update_time = 0;
    uint8_t  rand_time_set = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_StartMonitoringVODDBUpdates");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMTIME_STATUS_OK ==SYSTEMTIME_GetTime(&systemtime))
    {
        /* If the next_update_time has been elapsed, request for the Control File Immediately */
        if(f_tnl_config_params.vod_control_file_schema.next_update_time  < systemtime)
        {
            MDM_LOG_INFO1(("Monitoring Timer expired "));
            f_is_fixed_update_time_set = false;
            f_is_randomised_update_time_set = false;
            mdm_status = MDM_TNL_ProcessCacheConfiguration(f_tnl_config_params.tnl_asset_config);
        }
        else
        {
            next_update_time =( f_tnl_config_params.vod_control_file_schema.next_update_time - systemtime) * NUMBER_OF_MILLISECONDS_PER_SEC;
            MDM_LOG_INFO1(("Timer set for next_update_time %u",next_update_time));

            mdm_status = MDM_TNL_RandomServerRequest(&rand_time_set, next_update_time);
        }
    }
    return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ProcessAssetConfigForRecommendDBDownload
 *****************************************************************************/
 /*!
 *  \brief          Application sets the asset config params with MDM requesting
 *                     to download the DB file explicitly.
 *
 *  \param[in]     event_payload.- Asset Config params set by application
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ProcessAssetConfigForRecommendDBDownload(void *event_payload)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    API_MDM_ASSET_CONFIG_PARAMS *asset_config = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_ProcessAssetConfigForRecommendDBDownload");
    MDM_LOG_FN_ENTRY();

    asset_config = (API_MDM_ASSET_CONFIG_PARAMS *)event_payload;

    if(MDM_INT_STATUS_OK != (mdm_status = MDM_TNL_RequestRecommendDB(asset_config)))
    {
        MDM_LOG_FATAL(("Failed process configuration"));
        SET_RCMD_DB_DLD_INPROGRESS(false);
        f_uxp_db_info.uxp_property_type = 0U;
        f_uxp_db_info.uxp_request_params.asset_property = 0U;
        f_uxp_db_info.uxp_request_params.asset_type = 0U;
    }
    else
    {
        MDM_LOG_INFO1(("Recommendation DB Download in progress !!!"));
    }

    return mdm_status;
}

 /*****************************************************************************
  *  Function Name : MDM_TNL_RequestRecommendDB
  *****************************************************************************/
  /*!
  *  \brief          Request for Recommendation DB download.
  *
  *  \param[in]     event_payload.- Config params set by application
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_RequestRecommendDB(void * event_payload)
{
    MDM_INT_STATUS                  status          = MDM_INT_STATUS_OK;
    MDM_CM_FILE_SESSION_INFO        file_session_info = {0};
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    uint32_t                session_handle;
    API_MDM_ASSET_CONFIG_PARAMS *asset_config = NULL;

    MDM_DECLARE_FUNCTION("MDM_TNL_RequestRecommendDB");
    MDM_LOG_FN_ENTRY();

    do
    {
        status = MDM_CM_CreateSession(
                                    MDM_CM_CLIENT_TYPE_TNL,
                                    MDM_CM_SESSION_TYPE_FILE,
                                    &session_handle);

        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("tnl create Session failed"));
            break;
        }

        asset_config = (API_MDM_ASSET_CONFIG_PARAMS *)event_payload;

        SET_RCMD_DB_DLD_INPROGRESS(true);
        f_uxp_db_info.uxp_property_type = asset_config->asset_property;

        /* Fresh boot up delete old recommendation DB's*/
        if(!GET_RCMD_DB_FILE_INUSE())
        {
            /* Delete file if exists*/
            sprintf(
                    (char*)file_name,
                    "%s://%s%s%s",
                    f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                    MDM_TNL_IMAGE_DIRECTORY_NAME,
                    URL_SLASH_CHAR,MDM_RCMD_DB_FILE_NAME_1);
            /* Delete file if exists*/
            status = MDM_SE_DeleteData(file_name);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_ERROR(("Failed to delete old rcmd1 db"));
            }

            /* Delete file if exists*/
            sprintf(
                    (char*)file_name,
                    "%s://%s%s%s",
                f_tnl_config_params.thumbnail_config.common.toc_storage_type,
                MDM_TNL_IMAGE_DIRECTORY_NAME,
                URL_SLASH_CHAR,MDM_RCMD_DB_FILE_NAME_2);

            /* Delete file if exists*/
            status = MDM_SE_DeleteData(file_name);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_ERROR(("Failed to delete old rcmd2 db"));
            }
        }

        status = MDM_TNL_SetOnDemandFileInfo(&file_session_info,asset_config);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_LOG_FATAL(("Setting on demand info failed"));
            break;
        }

        status = MDM_CM_SetFilterParam(
                            session_handle,
                            &file_session_info,
                            1);
        if(MDM_INT_STATUS_OK != status)
        {
            MDM_CTRL_FreeMemory(file_session_info.req_file_info.path);
            MDM_CTRL_FreeMemory(file_session_info.file_name);
            MDM_LOG_FATAL(("Setting on demand info with cm failed"));
            break;
        }

        status = MDM_CM_StartDownload(
                                    session_handle,
                                    MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);

        if(MDM_INT_STATUS_OK != status)
        {
            MDM_CTRL_FreeMemory(file_session_info.req_file_info.path);
            MDM_CTRL_FreeMemory(file_session_info.file_name);
            MDM_LOG_WARN(("Recommendation DB download failed"));
        }
    }while(false);

     MDM_LOG_FN_EXIT(status);
     return(status);
 }


 /*****************************************************************************
  *  Function Name : MDM_TNL_SetOnDemandFileInfo
  *****************************************************************************/
  /*!
  *  \brief          This function used to fill the all ondemand information before
  *                  initiang download to CM. Following info is registered with CM
  *                  to initiate the FG download:
  *                  Callback to interpret the structure,directory name
  *                  storage type, http configuration info
  *
  *  \param[in]      fg_session  - FG session handle
  *
  *  \return         Returns the status of the request as MDM_INT_STATUS.
  *                  possible values are
  *                  MDM_INT_STATUS_OK - Request executed successfully.
  *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
  *
  *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_SetOnDemandFileInfo(
                         MDM_CM_FILE_SESSION_INFO* file_session_info, void* event_payload)
{
    MDM_INT_STATUS                      mdm_status  = MDM_INT_STATUS_OK;
    static MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD   http_info_file;
    API_MDM_ASSET_CONFIG_PARAMS *asset_config = NULL;
    ULONG screen = MDM_RECOMMENDED_SCREEN;

    MDM_DECLARE_FUNCTION("MDM_TNL_SetOnDemandFileInfo");
    MDM_LOG_FN_ENTRY();

    asset_config = (API_MDM_ASSET_CONFIG_PARAMS *)event_payload;

    mdm_status = MDM_CTRL_AllocateMemory(
                                MDM_MAX_RCMD_URI_LENGTH,
                                (void **)&file_session_info->req_file_info.path);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        file_session_info->req_file_info.path = NULL;
        MDM_LOG_ERROR(("Failed to Allocate a Memory while retrieveing urlpath"));
    }
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        memset(file_session_info->req_file_info.path, 0, MDM_MAX_RCMD_URI_LENGTH);

        if(API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION == asset_config->asset_property)
        {
            screen = MDM_RECOMMENDED_PROMO_SCREEN;
        }

        MDM_TNL_GenRecommendServURL(file_session_info->req_file_info.path, screen);
        if(NULL != file_session_info->req_file_info.path)
        {
            MDM_LOG_INFO1((" Config file name :%s",file_session_info->req_file_info.path));
        }
        mdm_status = MDM_CTRL_AllocateMemory(
                                    MDM_RECOMMENDED_DB_NAME_LENGTH,
                                    (void **)&file_session_info->file_name);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_CTRL_FreeMemory(file_session_info->req_file_info.path);
            file_session_info->file_name= NULL;
            MDM_LOG_ERROR(("Failed to Allocate a Memory while retriving file name"));
        }
        else
        {
            memset(file_session_info->file_name, 0, MDM_RECOMMENDED_DB_NAME_LENGTH);
            if((0 == GET_RCMD_DB_FILE_INUSE()) || (2 == GET_RCMD_DB_FILE_INUSE()))
            {
                sprintf((char*)file_session_info->file_name,"%s",MDM_RCMD_DB_FILE_NAME_1);
            }
            else
            {
                sprintf((char*)file_session_info->file_name,"%s",MDM_RCMD_DB_FILE_NAME_2);
            }

            file_session_info->file_storage_type= f_tnl_config_params.thumbnail_config.common.toc_storage_type;
            file_session_info->retrieval_type      = f_tnl_config_params.thumbnail_config.download_source.download_source_type;
            file_session_info->directroy_name      = (uint8_t*)MDM_TNL_IMAGE_DIRECTORY_NAME;
            file_session_info->file_retrial_count = f_max_file_retry_count;
            file_session_info->req_file_info.acquistion_mask= 2U;
            file_session_info->file_retry = false;
            file_session_info->is_header_acquired = false;
            file_session_info->download_status = false;
            file_session_info->response_code = 0;
            file_session_info->content_length = 0;
            file_session_info->url_cbk= (MDM_CM_GET_URL_CB)MDM_TNL_GetRecommendServUrl;
            file_session_info->client_notification_cbk        = (MDM_CM_NOTIFY_CLIENT_CB)MDM_TNL_NotificationFromCM;
            file_session_info->mda_download_info   = NULL;
            file_session_info->alignment_size      = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.alignment_size;

            memset(&http_info_file,0x00,sizeof(MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD));
            http_info_file.num_auto_redirect = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.num_auto_redirect;
            http_info_file.timeout = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.timeout;
            http_info_file.buffer_to_ofs = true;
            http_info_file.hostavail= true;
            http_info_file.host = f_stb_recommendserv_aliasId;
            http_info_file.max_buffer_size = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.max_buffer_size;
            http_info_file.alignment_size = f_tnl_config_params.thumbnail_config.download_source.source_info.mda_http_cfg_info.alignment_size;
            MDM_SET_FLAG(http_info_file.req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);
            MDM_SET_FLAG(http_info_file.req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);
            MDM_SET_FLAG(http_info_file.req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER);

            file_session_info->mda_download_info = &http_info_file;
        }
    }
     MDM_LOG_FN_EXIT(mdm_status);
     return (mdm_status);
 }

 /*****************************************************************************
  *  Function Name : MDM_TNL_GetRecommendServerInfo
  *****************************************************************************/
  /*!
  *  \brief            Gets the recommendation server Address
  *
  *  \param[in]        url
  *
  *
  *  \return           Returns none
  *  *
  *****************************************************************************/
 static void MDM_TNL_GetRecommendServerInfo(uint8_t *url)
 {
    MDM_INT_STATUS                      mdm_status  = MDM_INT_STATUS_OK;
    PROVISION_INFORMATION prov_info = {{0}};
    OCT_SERVER_INFORMATION_EX oct_server_info_ex = {{0,}};

    MDM_DECLARE_FUNCTION("MDM_TNL_GetRecommendServerInfo");
    MDM_LOG_FN_ENTRY();

    prov_info.server_name_list_ex.oct_server_info_ex = &oct_server_info_ex;
    prov_info.server_name_list_ex.size = 1;
    prov_info.server_name_list_ex.index = 0;

    mdm_status = APIGetProvisionInformation(RCMD_SERVER_INFO, &prov_info);

    if (MDM_INT_STATUS_OK == mdm_status)
    {
        mdm_status = CreateServerRootURL(prov_info.server_name_list_ex.oct_server_info_ex,url);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Failed to create server url"));
        }
    }
    else
    {
        MDM_LOG_INFO1(("OCT table is not available So using default recommendation server URL from CFG file"));
        if(f_vod_default_recom_serv_url[0] != '\0')
        {
            mdm_status = MDM_INT_STATUS_OK;
                    strcpy(url, &f_vod_default_recom_serv_url[0]);       
        }
   }
     MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
     return ;
 }

/*******************************************************************************
 *
 *  Function Name : CreateServerRootURL
 *  Description   : This function creates the NPVR related server locations
 *                    URL from the parameters passed
 *                        in oct_server_info_ex
 *  Parameters    : IN : OCT_SERVER_INFORMATION_EX  *oct_server_info_ex ,TAG srv_tag
 *  Changes       : NONE
 *  Returns       : status = NOT_OK incase of error
 *                  status = OK incase of success
 *
 ******************************************************************************/
static STATUS CreateServerRootURL(OCT_SERVER_INFORMATION_EX *oct_server_info_ex,UBYTE *url)
{
    MDM_INT_STATUS                      mdm_status  = MDM_INT_STATUS_OK;
    USHORT server_addr_len;
    UBYTE *server_FQDN_or_ip = NULL;

    MDM_DECLARE_FUNCTION("CreateServerRootURL");
    MDM_LOG_FN_ENTRY();

    server_FQDN_or_ip = strlen((char *)(oct_server_info_ex->server))?oct_server_info_ex->server:oct_server_info_ex->server_ip_address;

    if(!strlen((char *)oct_server_info_ex->protocol))
    {
        /*If protocol is not passed, consider the default protocol as "http" */
       strcpy((char *)oct_server_info_ex->protocol,"http");
    }

    if(strlen((char *)(oct_server_info_ex->port)) > 0)
    {
        server_addr_len = snprintf((char *)url,MDM_MAX_SERVER_PATH_LENGTH,"%s://%s:%s",
                                                             oct_server_info_ex->protocol,
                                                             server_FQDN_or_ip,
                                                             oct_server_info_ex->port);
    }
    else
    {
        server_addr_len = snprintf((char *)url,MDM_MAX_SERVER_PATH_LENGTH,"%s://%s",
                                                             oct_server_info_ex->protocol,
                                                             server_FQDN_or_ip);
    }

    if(server_addr_len < MDM_MAX_SERVER_PATH_LENGTH)
    {
        MDM_LOG_INFO1(("URL created: %s",url));
        mdm_status  = MDM_INT_STATUS_OK;
    }
    else
    {
        MDM_LOG_INFO1(("Passed URL length %u exceeding the max allowed length: %u", server_addr_len,MDM_MAX_SERVER_PATH_LENGTH));
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return(mdm_status);
}


 /*****************************************************************************
   *  Function Name : MDM_TNL_GetRecommendServUrl
   *****************************************************************************/
   /*!
   *  \brief          This api will extract URL depending on the session type
   *
   *  \param[in]      data -> void* pointer will cahnge based on FILE/FG/BG.
   *  \param[in]      session_type -> will be FILE/FG/BG. because based on FILE/FG/BG given void*
   *                                       will be different
   *
   *  \return         Returns the pointer to url.
   *
   *****************************************************************************/
static uint8_t* MDM_TNL_GetRecommendServUrl(
                          void*               data,
                          MDM_CM_SESSION_TYPE session_type)
{
    MDM_CM_FILE_SESSION_INFO*     file_session_info = NULL;
    uint8_t*                    url             = NULL;
    MDM_DECLARE_FUNCTION("MDM_TNL_GetRecommendServUrl");
    MDM_LOG_FN_ENTRY();

    if(NULL != data)
    {
        if(MDM_CM_SESSION_TYPE_FILE== session_type)
        {
            file_session_info= (MDM_CM_FILE_SESSION_INFO*)data;
            switch(file_session_info->response_code)
            {
                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_OK:
                {
                //                      nothing to be done
                }
                break;

                default:
                {
                    url = file_session_info->req_file_info.path;
                    memset(url, 0, MDM_MAX_RCMD_URI_LENGTH);
                    /*On coming out of standby, if PROMO(Screen3) response is NOT_OK, it should not go for SCREEN2 Request.
                      It should go to Screen2 request only when screen1 request fails.*/
                    if ((f_uxp_db_info.uxp_property_type != API_MDM_ASSET_PROP_TYPE_CACHED_PROMO_RECOMMENDATION))
                    {
                        MDM_TNL_GenRecommendServURL(url, MDM_RECOMMENDED_DEFAULT_SCREEN);
                    }
                }
            }
          MDM_LOG_INFO1(("URL:%s", url));
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (url);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleRecommendDBStatus
 *****************************************************************************/
 /*!
 *  \brief             This function will be called by CM to notify DB downloaded.
 *                     It will take the decision to uncompress the given db and update
 *                     db download status. Notifies the Data Provider with db download status.
 *
 *  \param[in]		   Void * data - File Acquired status
 *
 *  \return            Returns the status of the request as MDM_INT_STATUS.
 *                          possible values are
 *                          MDM_INT_STATUS_OK - Success.
 *                          MDM_INT_STATUS_NOT_OK - Uncompression failed.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_HandleRecommendDBStatus(void *data)
{
    MDM_INT_STATUS       status = MDM_INT_STATUS_OK;
    MDM_CM_FILE_SESSION_INFO*     file_session_info = NULL;
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    MDM_CM_CLIENT_TYPE_STATUS    *file_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data; /* data has to be decided */
    SYSTEMTIME_TIMEDATE   systemtime = 0U;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleRecommendDBStatus");
    MDM_LOG_FN_ENTRY();
    do
    {
        if(NULL == file_acquired)
        {
            MDM_LOG_ERROR(("header is null"));
            status  = MDM_INT_STATUS_NOT_OK;
            break;
        }

        file_session_info = (MDM_CM_FILE_SESSION_INFO*)file_acquired->data;
        if(NULL == file_session_info)
        {
            MDM_LOG_ERROR(("file_session_info is null"));
            status  = MDM_INT_STATUS_NOT_OK;
            break;
        }

        if (file_acquired->acquired_status)
        {
            status = MDM_TNL_ValidateRecommendDB(file_session_info);
            if (MDM_INT_STATUS_OK != status)
            {
                /* Notify Checksum failed */
                MDM_TNL_ClientNotifyRecommendDBStatus(file_session_info->file_name,
                        API_MDM_VOD_DB_DOWNLOAD_FAILED, API_MDM_VOD_DB_UPDATE_CHECKSUM_FAILED,0);
            }

            if (MDM_INT_STATUS_OK == status)
            {
                /* Updating the UXP details if the download is success */
                memcpy(f_uxp_db_info.uxp_db_file_name, file_session_info->file_name, strlen((const char *)file_session_info->file_name));
                f_uxp_db_info.uxp_db_download_status = true;
                f_uxp_db_info.uxp_db_file_size = file_session_info->file_size;
                SYSTEMTIME_GetTime(&systemtime);
                f_uxp_db_info.uxp_db_download_time = systemtime;

                MDM_TNL_ClientNotifyRecommendDBStatus(file_session_info->file_name,
                        API_MDM_VOD_DB_DOWNLOADED, API_MDM_VOD_DB_UPDATE_REASON_UNDEF,0);
            }
        }
        else
        {


            if(file_acquired->error_status == ERR_OFS_DNS_NAME_RESOLVE_ERROR)
            {
                MDM_LOG_INFO1(("notify client file download failure as API_MDM_VOD_DB_UPDATE_DNS_ERROR"));

                MDM_TNL_ClientNotifyRecommendDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED,
                                API_MDM_VOD_DB_UPDATE_DNS_ERROR, 0);
            }
            else
            {
                MDM_TNL_ClientNotifyRecommendDBStatus(NULL, API_MDM_VOD_DB_DOWNLOAD_FAILED,
                                API_MDM_VOD_DB_UPDATE_DLD_FAILED,file_session_info->response_code);
            }
            MDM_LOG_ERROR(("file acquired status is false"));

        }

        SET_RCMD_DB_DLD_INPROGRESS(false);

        /* Free the memory allocated for url and DB file name*/
        MDM_CTRL_FreeMemory(file_session_info->req_file_info.path);
        MDM_CTRL_FreeMemory(file_session_info->file_name);
        if(0 != GET_RCMD_DB_FILE_INUSE())
        {
            /* Delete file which is not in use if exists*/
            if(1 == GET_RCMD_DB_FILE_INUSE())
            {
                sprintf(
                    (char*)file_name,
                    "%s://%s%s%s",
                    file_session_info->file_storage_type,
                    file_session_info->directroy_name,
                    URL_SLASH_CHAR,MDM_RCMD_DB_FILE_NAME_1);
                SET_RCMD_DB_FILE_INUSE(2);

            }
            else if (2 == GET_RCMD_DB_FILE_INUSE())
            {
                sprintf(
                    (char*)file_name,
                    "%s://%s%s%s",
                    file_session_info->file_storage_type,
                    file_session_info->directroy_name,
                    URL_SLASH_CHAR,MDM_RCMD_DB_FILE_NAME_2);
                SET_RCMD_DB_FILE_INUSE(1);
            }
            status = MDM_SE_DeleteData(file_name);
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_ERROR(("Failed to delete old Recommendation db"));
            }
        }
        else
        {
            SET_RCMD_DB_FILE_INUSE(1);
        }

    }while(false);
    MDM_LOG_FN_EXIT(status);

    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_HandleHttpHeaderForRecommendDB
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
static MDM_INT_STATUS MDM_TNL_HandleHttpHeaderForRecommendDB(void *data)
{
    MDM_INT_STATUS       status = MDM_INT_STATUS_OK;
    MDM_CM_FILE_SESSION_INFO*     file_session_info = NULL;
    MDM_CM_CLIENT_TYPE_STATUS    *header_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data; /* data has to be decided */
    uint32_t responsecode = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleHttpHeaderForRecommendDB");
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
            file_session_info = (MDM_CM_FILE_SESSION_INFO*)header_acquired->data;
            if(NULL == file_session_info)
            {
                MDM_LOG_ERROR(("file_session_info is null"));
                status  = MDM_INT_STATUS_NOT_OK;
                break;
            }

            responsecode = file_session_info->response_code;
            if(responsecode >= 500 && responsecode <= 599)
            {
                responsecode = 500U;
            }
            switch(responsecode)
            {
                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_OK:
                {
                    file_session_info->file_retry = false;
                    file_session_info->download_status = true;
                }
                break;

                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_SERVER_ERROR:
                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_FORBIDDEN:
                case MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_NOT_FOUND:
                {
                    file_session_info->file_retry = true;
                    file_session_info->download_status = false;
                }
                break;

                default:
                {
                    file_session_info->file_retry = false;
                    file_session_info->download_status = false;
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
 *  Function Name : MDM_TNL_HandleHttpHeaderForENCDB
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
static MDM_INT_STATUS MDM_TNL_HandleHttpHeaderForENCDB(void *data)
{
    MDM_INT_STATUS       status = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*     toc_session_info = NULL;
    MDM_CM_CLIENT_TYPE_STATUS    *header_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data; /* data has to be decided */
    uint32_t responsecode = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_HandleHttpHeaderForENCDB");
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
 *  Function Name : MDM_TNL_ValidateRecommendDB
 *****************************************************************************/
 /*!
 *  \brief             This function will check actual size and content length sent is received correctly or not for Recommendation DB
 *
 *  \param[in]		file_session_info
 *
 *  \return            Returns the status of the request as MDM_INT_STATUS.
 *                          possible values are
 *                          MDM_INT_STATUS_OK - Success.
 *                          MDM_INT_STATUS_NOT_OK - validation failed.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_TNL_ValidateRecommendDB(MDM_CM_FILE_SESSION_INFO* file_session_info)
{
    MDM_INT_STATUS       mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_TNL_ValidateRecommendDB");
    MDM_LOG_FN_ENTRY();

    if(file_session_info->file_size != file_session_info->content_length)
    {
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/*****************************************************************************
 *  Function Name : MDM_TNL_GenRecommendServURL
 *****************************************************************************/
 /*!
 *  \brief             This function will generate the url based on screen id
 *
 *  \param[in]		file_session_info
  *  \param[in]       screen - screen will change based on http response code
 *
 *  \return           none
 *
 *****************************************************************************/
static void MDM_TNL_GenRecommendServURL(uint8_t* url, uint8_t screen)
{
    uint8_t server_url[MDM_MAX_SERVER_PATH_LENGTH] = {0};
    uint32_t buffer_end_pos = 0;
    uint32_t clientid = 0;

    MDM_DECLARE_FUNCTION("MDM_TNL_GenRecommendServURL");
    MDM_LOG_FN_ENTRY();

    if(NULL != url)
    {
        MDM_TNL_GetRecommendServerInfo(server_url);

        if(server_url != NULL && strlen((const char*)server_url))
        {
            buffer_end_pos += sprintf((char*)&url[buffer_end_pos],"%s",server_url);

            if(0 != screen)
            {
                buffer_end_pos+= sprintf((char*)&url[buffer_end_pos],"/uxp/screen/%d",screen);
            }

            if(NULL != f_tnl_config_params.lang && strlen((const char*)f_tnl_config_params.lang))
            {
                buffer_end_pos += sprintf((char*)&url[buffer_end_pos],"/db?lang=%s",f_tnl_config_params.lang);
            }

            if(NULL != f_tnl_config_params.vod_control_file_schema.bouquet_id && strlen((const char*)f_tnl_config_params.vod_control_file_schema.bouquet_id))
            {
                buffer_end_pos +=  sprintf((char*)&url[buffer_end_pos],"&region=%s",f_tnl_config_params.vod_control_file_schema.bouquet_id);
            }

            clientid = MDM_CLIENT_Common_GetSubscriberIdentity();
            if(0 != clientid)
            {
                buffer_end_pos+= sprintf((char*)&url[buffer_end_pos],"&clientId=%u",clientid);
            }

            if(NULL != f_tnl_config_params.vod_control_file_schema.catalogue_id && strlen((const char*)f_tnl_config_params.vod_control_file_schema.catalogue_id))
            {
                buffer_end_pos += sprintf((char*)&url[buffer_end_pos],"&catalogueId=%s",f_tnl_config_params.vod_control_file_schema.catalogue_id);
            }

            if(NULL != f_stb_currency_code && strlen((const char*)f_stb_currency_code))
            {
                buffer_end_pos += sprintf((char*)&url[buffer_end_pos],"&currency=%s",f_stb_currency_code);
            }
        }
        MDM_LOG_INFO1(("URL:%s", url));
    }

    return;
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ClientNotifyRecommendDBStatus
 *****************************************************************************/
 /*!
 *  \brief            Notifies Failure state with valid reason for failure.
 *
 *  \param[in]        uint8_t * -  db_file_name
 *                    db_status - Recommendation DB download state.
 *                    failure_reason - reason for failure.
 *
 *
 *  \return           none
 *  *
 *****************************************************************************/
static void  MDM_TNL_ClientNotifyRecommendDBStatus(uint8_t * db_file_name,
                                          API_MDM_VOD_DB_STATUS db_status,
                                          API_MDM_VOD_DB_UPDATE_REASON failure_reason,
                                          uint32_t error_code)
{
    uint8_t db_file_path[MDM_RCMD_DB_STORAGE_PATH_LENGTH]  = {0};
    uint32_t indx = 0;
    API_MDM_DOWNLOAD_STATUS_DATA dld_status_data = {{0}};

    MDM_DECLARE_FUNCTION("MDM_TNL_ClientNotifyRecommendDBStatus");
    MDM_LOG_FN_ENTRY();

    if (NULL != db_file_name)
    {
        sprintf(
             (char *)db_file_path,
             "%s://%s%s%s",
             f_tnl_config_params.thumbnail_config.common.image_storage_type,
             MDM_TNL_TOC_DIRECTORY_NAME,
             URL_SLASH_CHAR,
             db_file_name);
        MDM_LOG_INFO1(("Notify DB file path:%s ", db_file_path));
    }

    dld_status_data.asset_config_params.asset_type = API_MDM_ASSET_TYPE_METADATA;
    dld_status_data.asset_config_params.asset_property= f_uxp_db_info.uxp_property_type;
    dld_status_data.data.vod_db_info.db_status = db_status;
    /*  In case of timeout set failure reason as API_MDM_VOD_DB_UPDATE_NO_SERVER_RESPONSE */
    if(1 == error_code)
    {
        failure_reason = API_MDM_VOD_DB_UPDATE_NO_SERVER_RESPONSE;
    }
    dld_status_data.data.vod_db_info.failure_reason = failure_reason;
    dld_status_data.data.vod_db_info.db_file_name = db_file_path;
    dld_status_data.data.vod_db_info.error_code = error_code;

    MDM_LOG_INFO1(("Notify db_status :%d,failure_reason = %d,error_code = %d ", db_status,failure_reason,error_code));
    for(indx = 0; indx < MAX_SUPPORTED_CLIENTS; indx++)
    {
        /* notify DB file path  to Data Provider */
        if(f_dp_client_download_status_callback[indx] != NULL)
        {
            f_dp_client_download_status_callback[indx](&dld_status_data);
        }
    }

    return;
}

/*****************************************************************************
 *  Function Name : MDM_TNL_StartMonitoringVODAndImageCollection
 *****************************************************************************/
 /*!
 *  \brief            Destroys the background session and restart VOD monitoring and image collection
 *
 *  \param[in]        uint32_t - session_handle
 *
 *  \return           none
 *  *
 *****************************************************************************/
static void MDM_TNL_StartMonitoringVODAndImageCollection(uint32_t session_handle)
{
    MDM_DECLARE_FUNCTION("MDM_TNL_StartMonitoringVODAndImageCollection");
    MDM_LOG_INFO1(("session_handle: 0x%x  tnl_bg_secondary_session: 0x%x ", session_handle, f_tnl_config_params.tnl_bg_secondary_session));

    /* Destroy the CM session handle for TNL to avoid rescue timer callback from CM */
    if(session_handle == f_tnl_config_params.tnl_bg_secondary_session)
    {
        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_secondary_session);
        f_tnl_config_params.tnl_bg_secondary_session = MDM_CM_INVALID_SESSION_HANDLE;
    }
    else
    {
        /* If there is no change in the version, request HDD for Spin down
         * only if there is no ongoing background activity
         */
        MDM_SE_ChangeStorageStatus(true);

        f_is_caching_inprogress = false;

        f_tnl_is_storage_spinned_down = true;

        MDM_CM_DestroySession(f_tnl_config_params.tnl_bg_session);
        f_tnl_config_params.tnl_bg_session = MDM_CM_INVALID_SESSION_HANDLE;
    }

    MDM_TNL_StartMonitoringVODDBUpdates();
    MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_UNDEF);
    MDM_CLIENT_Common_StartPendingCollection( );
}

/*****************************************************************************
 *  Function Name : MDM_TNL_CancelAlarm
 *****************************************************************************/
 /*!
 *  \brief            Cancels the system alaram and reset the alarm handle if it is valid
 *
 *  \return           none
 *  *
 *****************************************************************************/
static void MDM_TNL_CancelAlarm(void)
{
    MDM_DECLARE_FUNCTION("MDM_TNL_CancelAlarm");

    if(f_tnl_config_params.alarm_handle)
    {
        MDM_LOG_INFO1(("Canceling Alarm handle: %d ", f_tnl_config_params.alarm_handle));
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
}


