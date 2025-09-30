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
*  Task/Module Name     : Channel logo Client
*  File Name            : mdm_chl_cm_client.c
*  Author               : Sirajbabu S
*  Originated           : 22/01/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for Channel logo download - This file will take care of
*                         starting Cache Manager for channel logo & image retry
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 */
/* ANSI includes */
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include <stdlib.h>

#ifdef SAFEC_LIB_SUPPORT
#include "safe_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemutil_xml.h"
#include "systemalarm.h"


/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
#include "apiofs.h"
/*lint +e760 */

/* MDM API Includes */
#include "apimdm.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "content_util.h"
#include "mdm_mda_interface.h"
#include "mdm_client_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_utils.h"
#include "x37_deviceman.h"
#include "mdm_storage.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_log.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132  */

/* buffer will hold the hash value */
uint8_t g_hash_string[MDM_CHL_SIZE_OF_HASH] = {0};

/* buffer will hold the hash_key & file size of the corresponding hash_key*/
MDM_CM_FILE_DETAILS g_chl_file_details;

MDM_INT_STATUS MDM_CHL_XmlCallback(void * service_details);

MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL record_info = {0};

/* this strucuture will hold all variable which are used to do toc/image collection */
static MDM_CHL_CONFIG_PARAMS   f_chl_config_param = {0};

/* structure will be holding the tuning information about CHL I way */
static API_MDM_SVC_DESC_INFO    f_svc_desc_info = {0};

static uint8_t*                 f_chl_image_directory_name  = NULL;

static uint8_t*                 f_chl_toc_directory_name    = NULL;

/* storage directory path of channel logo */
#define MDM_CHL_IMAGE_DIRECTORY_NAME    (f_chl_image_directory_name)

#define MDM_CHL_TOC_DIRECTORY_NAME      (f_chl_toc_directory_name)

/* Function Header <START> */
static void* MDM_CHL_GetNextRecord(void);

static bool MDM_CHL_ChkDBCorruption(void);

static bool MDM_CHL_IsDBFilesPresent(void);

static MDM_INT_STATUS MDM_CHL_DeleteCache(void);

static MDM_INT_STATUS MDM_CHL_OpenDBFiles(void);

static MDM_INT_STATUS MDM_CHL_ValidateDBFiles(void);

static MDM_INT_STATUS MDM_CHL_RetrieveRowIdFromDB(void);

static MDM_INT_STATUS MDM_CHL_BuildDirInfrastructure(void);

static MDM_INT_STATUS MDM_CHL_SetCfgFileDataToCM(void);

static uint32_t MDM_CHL_GetFileSize(
                        void*   toc_record_info, MDM_CM_SESSION_TYPE session_type );

static void MDM_CHL_GetOnDemandInfo(
                        MDM_CM_FG_SESSION_INFO* fg_session);

static void* MDM_CHL_RetrieveFileAssets(
                            void*               toc_record_info,
                            MDM_CM_SESSION_TYPE session_type);

static uint8_t* MDM_CHL_GetUrl(
                        void*               hash_info,
                        MDM_CM_SESSION_TYPE session_type);

static uint8_t* MDM_CHL_GetFileName(
                        void                    *hash_info,
                        MDM_CM_SESSION_TYPE      session_type);

static uint8_t MDM_CHL_IsInstanceMatched(
                                MDM_CM_FILTER_PARAM*        user_given_param,
                                MDM_TOC_COLLECTION_DATA*    existing_toc_params);

static MDM_INT_STATUS MDM_CHL_SetConfigParams(
                                    MDM_CHL_ASSET_CONFIG_INFO * config_payload);

static MDM_INT_STATUS MDM_CHL_UpdateFileInfo(
                                void*                       toc_record_info,
                                uint32_t                    image_size,
                                MDM_IMAGE_DOWNLOAD_STATUS   image_status,
                                MDM_CM_SESSION_TYPE         session_type);

static MDM_INT_STATUS  MDM_CHL_FreeData(
                                void *                  free_data,
                                MDM_CM_FREE_DATA_TYPE   free_data_type);

static MDM_INT_STATUS MDM_CHL_MarkForDelete(
                                MDM_CHL_CLIENT_DATA*    client_data,
                                MDM_CM_MARK_RECORD      toc_mark_status);

static MDM_INT_STATUS  MDM_CHL_AddRecord(
                                void * toc_record_info,
                                void * client_data);

static MDM_INT_STATUS MDM_CHL_ProcessCacheConfiguration(
                                MDM_CHL_ASSET_CONFIG_INFO * event_payload,
                                uint8_t *                   is_any_change_in_region);

static MDM_INT_STATUS  MDM_CHL_RemoveCacheData(
                                        MDM_CM_FILTER_PARAM * filter_params,
                                        MDM_REGION_ID_STATUS  region_status,
                                        API_MDM_INSTANCE      instance);

static MDM_INT_STATUS  MDM_CHL_AddCacheData(
                                        MDM_CM_FILTER_PARAM *   filter_params,
                                        MDM_CHL_CONFIG_INFO *   localization_info);

static MDM_INT_STATUS MDM_CHL_EvaluateCacheConfiguration(
                                        MDM_CHL_ASSET_CONFIG_INFO * config_payload,
                                        MDM_CM_FILTER_PARAM *       filter_params,
                                        uint8_t*                    is_config_set);

static MDM_INT_STATUS  MDM_CHL_ReadConfigDB(
                                MDM_CHL_CFG_SCHEMA** db_schema,
                                uint32_t* no_of_schemas );

static MDM_INT_STATUS MDM_CHL_SetInitialConfig(
                                uint32_t session_handle);

static MDM_INT_STATUS  MDM_CHL_BGCacheCompleteHandler(
                                MDM_CM_IMG_DL_COMPLETED* payload);

static MDM_INT_STATUS MDM_CHL_ActionAlarmHandler(
                                MDM_PL_EV_ALARM *payload);

static MDM_INT_STATUS MDM_CHL_GetRecordStatus(
                                void*                   toc_record_info,
                                MDM_CM_RECORD_STATUS*   record_status,
                                MDM_CM_SESSION_TYPE     session_type);

static MDM_INT_STATUS  MDM_CHL_UpdateCfgFile(
                                MDM_CHL_CFG_SCHEMA *cfg_schema,
                                uint32_t            no_of_schema,
                                MDM_CM_ACTION_TYPE  update_type);

static MDM_INT_STATUS MDM_CHL_GetAllMimeTypeInfo(
                                uint8_t **mime_type_info);


static MDM_INT_STATUS MDM_CHL_UpdateUserImageRequestInfo(
                                        uint32_t                    session_handle,
                                        MDM_REQUEST_ASSET_INFO *    req_info,
                                        uint8_t *                   data_ptr,
                                        uint8_t *                   unaligned_data_ptr,
                                        uint32_t                    image_size,
                                        uint32_t                    ip_ref_index);

static MDM_INT_STATUS MDM_CHL_GetContentBasedOnType(void** output_data,
                                                    void* input_data,
                                                    MDM_CM_CONTENT_TYPE req_type,
                                                    uint32_t session_handle);

static MDM_REGION_ID_STATUS MDM_CHL_GetRegionStatus(
                                        API_MDM_INSTANCE    instance,
                                        void*               chl_param,
                                        MDM_CHL_CFG_SCHEMA  *cfg_info,
                                        uint32_t            no_of_schemas);

static MDM_INT_STATUS MDM_CHL_GetMemoryForFilter(
                                        MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ**   chl2_src_data,
                                        MDM_CHL_CLIENT_DATA**                    client_data);

static MDM_INT_STATUS  MDM_CHL_UpdateRecordIndexFile(
                                        void*               toc_record_info,
                                        MDM_CM_SESSION_TYPE session_type);

static MDM_INT_STATUS MDM_CHL_ConfigureRandomServerReq(
                                        uint8_t *random_time_set);

static SYSTEM_STATUS MDM_CHL_CreateServiceLocatror(
                                        MDM_IP_SERVICE_REF*     triplet_info,
                                        SYSTEMLOCATOR_Handle*   values );

static void MDM_CHL_SourceStatusCallback(MDM_CM_INT_STATE status);

static void MDM_CHL_NotificationFromCM(
                                void *                      data,
                                MDM_CM_NOTIFY_CLIENT_TYPE   notify_type);

static MDM_INT_STATUS MDM_CHL_HandleHttpHeaderForTOC(void *data);

static void MDM_CHL_RestartCollection(void);

static MDM_INT_STATUS MDM_CHL_StartImageDownload(void);

static MDM_INT_STATUS MDM_CHL_UpdateDownloadStatus_cbk(
                                            void*                       toc_data,
                                            MDM_IMAGE_DOWNLOAD_STATUS   update_download_status);

static MDM_INT_STATUS  MDM_CHL_DeleteNonUpdatableRecord(
                            void*               toc_record_info,
                            uint8_t*            client_data);

static MDM_INT_STATUS MDM_CHL_UpdateRecordStatus(
                                            MDM_IMAGE_DOWNLOAD_STATUS  old_image_dl_status,
                                            MDM_IMAGE_DOWNLOAD_STATUS  new_image_dl_status,
                                            MDM_CM_SESSION_TYPE        session_type);

static void MDM_CHL_IsTocBuildingRequired( bool*    is_toc_required);

static void MDM_CHL_RandomNumberGenerator(uint32_t *rand_time);


/* XML API <START> */
#ifdef CMCF_CHL_XML_PARSING
static void* MDM_CHL_GetNodeMemory(
                            uint32_t size);

static SYSTEM_STATUS MDM_CHL_FreeNode(
                            void* mdm_alloc_ptr);

static SYSTEMUTIL_XML_Node_t MDM_CHL_GetElement(
                                    SYSTEMUTIL_XML_Element_t element,
                                    const uint8_t*           tag_name);

static const uint8_t* MDM_CHL_GetChildElementValue(
                                    SYSTEMUTIL_XML_Node_t   nodeptr,
                                    const uint8_t*          name);

static const uint8_t * MDM_CHL_GetNodeValueByAttribute(
                                    SYSTEMUTIL_XML_NamedNodeMap_t   attribute_list,
                                    const uint8_t*                  attribute);

static MDM_INT_STATUS MDM_CHL_LoadDocument(const uint8_t*  xmlFile );

static SYSTEMUTIL_XML_Node_t MDM_CHL_NodeGetChildNode(
                                    SYSTEMUTIL_XML_Node_t nodeptr,
                                    const uint8_t* localname);
#endif

static MDM_INT_STATUS MDM_CHL_IsFileVersionChanged(
                                    const uint8_t * xmlFile,
                                    uint8_t *       version_changed);

#ifdef ENABLE_LINUXFS_SUPPORT
static MDM_INT_STATUS MDM_CHL_Mountstorage(UBYTE *mount_path);
#endif /*ENABLE_LINUXFS_SUPPORT*/

/* XML API <END> */

/* Function Header <END> */

/*****************************************************************************
 *  Function Name : MDM_CHL_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for channel Logo events. This api will call
 *                  corresponding function based on received  message event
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
MDM_INT_STATUS MDM_CHL_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_EV_ONDEMAND_REQUEST* od_payload;
    MDM_CM_FG_SESSION_INFO      fg_session = {0};
    MDM_PL_STORAGE_STATUS*      pl_storage;
    MDM_CHL_ALARM*              alarm_handle = NULL;
    MDM_PL_EV_ALARM             alarm_payload = {0};
    uint8_t                     spin_down_require = false;
    uint8_t                     is_any_change_in_region = false;
    uint8_t                     is_pending_action_failed = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_ProcessMsg");
    MDM_LOG_FN_ENTRY();

    do
    {
        MDM_LOG_INFO1(("logo msg:0x%x",event));

        if(NULL == event_payload)
        {
            MDM_LOG_FATAL(("event_payload is NULL"));
            break;
        }

        /* extract only 16 bits to get exact event */
        switch(MDM_GET_EVENT(event))
        {
            case MDM_INT_EV_ASSET_CONFIG:
            {
#ifdef ENABLE_LINUXFS_SUPPORT
                MDM_CHL_Mountstorage(f_chl_config_param.cfg_info.common.db_path);
#endif /* ENABLE_LINUXFS_SUPPORT */
                mdm_status = MDM_CHL_SetConfigParams(event_payload);
                if(MDM_INT_STATUS_OK == mdm_status )
                {
                    mdm_status = MDM_CHL_StartImageDownload( );
                }
                else
                {
                    MDM_LOG_WARN(("Set config failed"));
                }
            }
            break;

            case MDM_INT_EV_START_IMAGE_COLLECTION:
            {
                MDM_CHL_StartImageDownload( );
            }
            break;

            case MDM_INT_EV_TOC_IMAGE_DOWNLOAD_COMPLETED:
            {
                mdm_status = MDM_CHL_BGCacheCompleteHandler(event_payload);
            }
            break;

            case MDM_INT_EV_ONDEMAND_REQUEST:
            {
                od_payload  = event_payload;

                fg_session.req_asset_info = od_payload->req_info;

                MDM_CHL_GetOnDemandInfo(&fg_session);

                if( MDM_INT_STATUS_OK == MDM_CM_SetFilterParam(
                                                        od_payload->session_handle,
                                                        &fg_session,
                                                        1))
                {
                    mdm_status = MDM_CM_StartDownload(
                                            od_payload->session_handle,
                                            MDM_CM_DOWNLOAD_TYPE_UNDEF);
                }
            }
            break;

            case MDM_INT_EV_DESTROY_ONDEMAND_REQUEST:
            {
                mdm_status = MDM_CM_DestroyOnDemandData(event_payload);
            }
            break;

            case MDM_INT_EV_ALARM:
            {
                mdm_status = MDM_CHL_ActionAlarmHandler(event_payload);
            }
            break;

            case MDM_INT_EV_STORAGE_STATUS:
            {
                pl_storage = event_payload;

                /* inform cm about storage active/inactive status */
                mdm_status = MDM_CM_ProcessClientEvent(
                                        MDM_CM_EVENT_INFO_TYPE_STORAGE,
                                        pl_storage->storage_status);

                if( (MDM_INT_STATUS_OK == mdm_status) &&            
                    (MDM_SOURCE_STORAGE_STATUS_INACTIVE == pl_storage->storage_status))
                {
                    /* Before notifying XTV we destroy the CHL session and close DB handles. This is to handle
                        'format disk through EPG' scenario with EXT2 FS support where XTV tries to unmount the
                        partition (/mnt/db in case of EXT2) before formatting. If the DB handles are not released
                        here, then the unmount fails*/

                    MDM_CM_DestroySession(f_chl_config_param.bg_session_handle);
                    f_chl_config_param.bg_session_handle = MDM_CM_INVALID_SESSION_HANDLE;

                    MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);
                    MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);

                    f_chl_config_param.toc_db_handle = NULL;
                    f_chl_config_param.cfg_db_handle = NULL;

                    if ((MDM_STORAGE_STATE)pl_storage->sub_storage_state == MDM_STORAGE_STATE_SUSPEND ||
                        (MDM_STORAGE_STATE)pl_storage->sub_storage_state == MDM_STORAGE_STATE_DISCONNECT)
                    {
                        /* notify to xtv */
                        mdm_status = MDM_SE_AcknowledgeStorage(
                                                    f_chl_config_param.cfg_info.common.toc_storage_type,(MDM_STORAGE_STATE)pl_storage->sub_storage_state);
                    }
                    
                }

                /* store the storage status which is required during OnDemand */
                if(MDM_SOURCE_STORAGE_STATUS_INACTIVE == pl_storage->storage_status)
                {
                    /* reset db validation flag. because next hdd insertion, again we have to check db validation
                     * Because user may insert another hdd */
                    MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_VALIDATE_DB_DONE);

                    f_chl_config_param.storage_state = MDM_STORAGE_STATUS_INACTIVE;
                }
                else
                {
                    f_chl_config_param.storage_state = MDM_STORAGE_STATUS_ACTIVE;
                }
            }
            break;

            case MDM_INT_EV_VALIDATE_DB_FILE:
            {
                if (f_chl_config_param.storage_state != MDM_STORAGE_STATUS_ACTIVE)
                {
                    f_chl_config_param.storage_state = MDM_STORAGE_STATUS_ACTIVE;
                }
                mdm_status = MDM_CHL_ValidateDBFiles( );
                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    /* if db validation success, then process all stored user information */
                    mdm_status = MDM_CHL_ProcessCacheConfiguration(f_chl_config_param.localization_info, &is_any_change_in_region);
                    if (MDM_INT_STATUS_OK == mdm_status)
                    {
                        /* added for PDLLite boxes, when STB moves to PVR state */
                        mdm_status = MDM_CM_StartDownload(f_chl_config_param.bg_session_handle,
                                                        MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);
                    }
                    else
                    {
                        MDM_LOG_FATAL(("Failed process configuration"));
                    }
                }
            }
            break;

            case MDM_INT_EV_DELETE_DIR_COMPLETE:
            {
                mdm_status = MDM_CHL_BuildDirInfrastructure( );
            }
            break;

            case MDM_INT_EV_STORAGE_PENDING_ACTIVITES:
            {
                MDM_LOG_INFO1(("storage awaiting status:%u", f_chl_config_param.chl_awaiting_status));

                if(MDM_CHL_STORAGE_AWAITING_FOR_DOWNLOAD_START == f_chl_config_param.chl_awaiting_status)
                {
                    mdm_status = MDM_CM_StartDownload(
                                            f_chl_config_param.bg_session_handle,
                                            MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);

                    /* if start download failed, then spin down the HDD */
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        spin_down_require = true;
                    }
                }
                else if(MDM_CHL_STORAGE_AWAITING_FOR_CONFIG == f_chl_config_param.chl_awaiting_status)
                {
                    if(MDM_INT_STATUS_OK == MDM_CHL_ValidateDBFiles( ))
                    {
                        /* While MDM getting application configuration, MDM will check, whether storage is active or not
                         * if it is not active, then MDM will mark status as MDM_CHL_STORAGE_AWAITING_FOR_CONFIG it will
                         * wait until MDM gets notiification from Storage(XTV). Once got a notification, MDM will start
                         * the process of configuration which was set by application and start the download */
                        MDM_CHL_ProcessCacheConfiguration(f_chl_config_param.localization_info, &is_any_change_in_region);
                        if(true == is_any_change_in_region)
                        {
                            if(MDM_INT_SOURCE_STATUS_INACTIVE == MDM_CM_RetrieveSourceStatus( ))
                            {
                                f_chl_config_param.chl_collection_status = MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES;
                                MDM_LOG_INFO1(("Source is inactive download_type:%u", f_chl_config_param.chl_collection_status));
                            }
                            else
                            {
                                /* if start download failed, then spin down the HDD */
                                if( MDM_INT_STATUS_OK != MDM_CM_StartDownload(
                                                                f_chl_config_param.bg_session_handle,
                                                                MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES))
                                {
                                    spin_down_require = true;
                                }
                            }
                        }
                    }
                    else
                    {
                    /*  set this flag to update chl_awaiting_status when DB Validation fails  */
                        MDM_LOG_ERROR((" set is_pending_action_failed flag to true "));
                        is_pending_action_failed = true;
                    }
                }
                else if(MDM_CHL_STORAGE_AWAITING_TO_RESTART_COLLECTION == f_chl_config_param.chl_awaiting_status)
                {
                    mdm_status = MDM_CHL_ValidateDBFiles( );

                    if(MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_DB_CORRUPTED))
                    {
                        /* once db corrupted, then all rescue process will be handled by  MDM_CHL_ValidateDBFiles */
                        MDM_LOG_ERROR(("db corrupted found by rescue timer"));
                    }
                    else
                    {
                        mdm_status = MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&alarm_handle);

                        if(NULL != alarm_handle)
                        {
                            f_chl_config_param.alarm_payload.client_type     = (uint32_t) MDM_CM_CLIENT_TYPE_CHL;
                            f_chl_config_param.alarm_payload.client_user_tag = (uint32_t)alarm_handle;
                            alarm_handle->evt_msg                            = (uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
                            alarm_handle->session_handle                     = (uint32_t)MDM_CM_INVALID_SESSION_HANDLE;

                            /* post timer after 300 milli seconds. once the timer fired, the UPDATE flow
                             * will be taken and continued */
#ifdef ENABLE_LP64_SUPPORT
                            mdm_status = MDM_Alarmset(MDM_CHL_MAX_RESCUE_TIMER_TIMEOUT,
                                                      (uintptr_t)&f_chl_config_param.alarm_payload,
                                                      &f_chl_config_param.alarm_handle,
                                                      (SYSTEMALARM_Callback)MDM_AlarmCallback);

#else
                            mdm_status = MDM_Alarmset(MDM_CHL_MAX_RESCUE_TIMER_TIMEOUT,
                                                      (uint32_t)&f_chl_config_param.alarm_payload,
                                                      &f_chl_config_param.alarm_handle,
                                                      (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */
                        }
                    }
                }
                else if(MDM_CHL_STORAGE_AWAITING_ACTION_ALARM_TIMER == f_chl_config_param.chl_awaiting_status)
                {
                    MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&alarm_handle);
                    if(NULL != alarm_handle)
                    {
                        alarm_handle->evt_msg           = (uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
                        alarm_handle->session_handle    = (uint32_t)MDM_CM_INVALID_SESSION_HANDLE;
                        alarm_payload.handle            = f_chl_config_param.alarm_handle;
                        alarm_payload.user_tag          = (uint32_t)alarm_handle;

                        mdm_status = MDM_CHL_ActionAlarmHandler(&alarm_payload);
                    }
                }
                else
                {
                    /* nop */
                    MDM_LOG_ERROR(("Invalid chl waiting status for storage:%u",
                                                    f_chl_config_param.chl_awaiting_status));
                }
                /* in PDLLite box, STORAGE_PENDING_ACTIVITES event is posted
                 * when HDD/USB is in ACTIVE state, but DBValidation fails as STB
                 * wil not be in PVR mode. Reset the flag to validate DB when
                 * STB goes to PVR mode */
                if (!is_pending_action_failed)
                {
                    f_chl_config_param.chl_awaiting_status = MDM_CHL_STORAGE_AWAITING_UNDEF;
                }
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("***INVALID msg posted to LOGO ****"));
            }
            break;
        }

    } while(false);

    /* if anything failed, then spin down the HDD */
    if(f_chl_config_param.is_storage_hdd && spin_down_require)
    {
        MDM_LOG_INFO1(("spin down requested"));
        MDM_SE_ChangeStorageStatus(MDM_CHL_STORAGE_SPIN_DOWN);
        f_chl_config_param.spin_down_status = true;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_SetConfigParams
 *****************************************************************************/
 /*!
 *  \brief          This function used to store the localization info in data
 *                  structure which is given by application. we have to
 *                  store all application information, because once format
 *                  done, again application wont set config params. so, this
 *                  function will does that work.
 *                  1. Store applocation config info
 *                  2. validate db if hdd active & validate is pending
 *                  3. process application config if hdd enabled
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *  \param[in]      payload_size    - size of event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_SetConfigParams(
                                        MDM_CHL_ASSET_CONFIG_INFO * config_payload)
{
    MDM_INT_STATUS              status = MDM_INT_STATUS_OK;
    MDM_CLIENT_PENDING_LIST *   pending_list    = NULL;

    MDM_DECLARE_FUNCTION("MDM_CHL_SetConfigParams");
    MDM_LOG_FN_ENTRY();

    if( (NULL == config_payload) || (NULL == config_payload->data_config) ||
        (NULL == config_payload->config_info))
    {
        MDM_LOG_ERROR(("Payload is NULL"));
        status = MDM_INT_STATUS_INVALID_PARAM;
    }
    else
    {
        /* copy the asset config struct in to global cache, don't free this memory */
        if(NULL == f_chl_config_param.localization_info)
        {
            status = MDM_INT_STATUS_NOT_OK;

            if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CHL_ASSET_CONFIG_INFO),
                                            (void**)&f_chl_config_param.localization_info))
            {
                MDM_LOG_ERROR(("memory allocation failed size:%u", sizeof(MDM_CHL_ASSET_CONFIG_INFO)));
            }
            else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CHL_CONFIG_INFO),
                                    (void**)&f_chl_config_param.localization_info->config_info))
            {
                MDM_LOG_ERROR(("memory allocation failed size:%u", sizeof(MDM_CHL_CONFIG_INFO)));
                MDM_CTRL_FreeMemory(f_chl_config_param.localization_info);
                f_chl_config_param.localization_info = NULL;
            }
            else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                                sizeof(API_MDM_MEDIA_CONFIG_PARAMS),
                                                (void**)&f_chl_config_param.localization_info->data_config))
            {
                MDM_LOG_ERROR(("memory allocation failed size:%u", sizeof(API_MDM_MEDIA_CONFIG_PARAMS)));
                MDM_CTRL_FreeMemory(f_chl_config_param.localization_info->config_info);
                MDM_CTRL_FreeMemory(f_chl_config_param.localization_info);
                f_chl_config_param.localization_info = NULL;
            }
            else
            {
                status = MDM_INT_STATUS_OK;
            }
        }

        if(config_payload->num_localization > 1)
        {
            MDM_LOG_FATAL(("received num_localization [%d] should be equal to 1 always", config_payload->num_localization));
            status = MDM_INT_STATUS_NOT_OK;
        }

        if( (MDM_INT_STATUS_OK == status) &&
            ( (0U != memcmp(  f_chl_config_param.localization_info->config_info,
                                config_payload->config_info,
                                sizeof(MDM_CHL_CONFIG_INFO))) ||
              (0U != memcmp(  f_chl_config_param.localization_info->data_config,
                                config_payload->data_config,
                                sizeof(API_MDM_MEDIA_CONFIG_PARAMS)))))
        {
            f_chl_config_param.localization_info->num_localization =  config_payload->num_localization;

            memcpy(
                f_chl_config_param.localization_info->config_info,
                config_payload->config_info,
                sizeof(MDM_CHL_CONFIG_INFO));

             memcpy(
                 f_chl_config_param.localization_info->data_config,
                 config_payload->data_config,
                 sizeof(API_MDM_MEDIA_CONFIG_PARAMS));

            if( (API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == config_payload->data_config->asset_config.asset_property) &&
                (API_MDM_LOCALIZATION_INFO_REGION_ID  == config_payload->config_info->type))
            {
                /* mark this as II way */
                f_chl_config_param.chl_type = MDM_CHL_TYPE_II_WAY;
            }
            else
            {
                /* mark this as I way */
                f_chl_config_param.chl_type = MDM_CHL_TYPE_I_WAY;
            }

            /* check whether CHL collection is going or not. if it not going, then copy the application data and
             * put it into pending list. if it is already CHL collection is going, then existing flow will take care of */
            if( (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_CHL) &&
                (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_UNDEF))
            {
                if(MDM_CLIENT_Common_IsPresentInPendingList(MDM_CM_CLIENT_TYPE_CHL) == false)
                {
                    MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_CLIENT_PENDING_LIST),
                                        (void**)&pending_list);
                    if(NULL != pending_list)
                    {
                        pending_list->client_type   = MDM_CM_CLIENT_TYPE_CHL;
                        pending_list->user_tag      = 0U;
                        MDM_CLIENT_Common_AddToPendingList(pending_list);
                        MDM_LOG_INFO1(("%u feature is already going on. CHL kept in pending list",MDM_CM_GetCurrentClientType()));
                    }
                }

                /* open db file to serve on Demand Query even though other feature is alredy runing */
                if(MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state)
                {
                    /*
                    * Use case of handling CHL re-caching while TNL is ongoing triggered using Bouquet ID update is not handled.
                    * Close the DB files properly along with DBE handles, memory allocated, etc before reopening DB files.
                    * Currently since all DB files are open, openDB fails and not starting CHL collection again, needs a reboot to solve this issue.
                    */
                    MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);
                    MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);

                    f_chl_config_param.toc_db_handle = NULL;
                    f_chl_config_param.cfg_db_handle = NULL;

                    MDM_CHL_OpenDBFiles( );
                }

                MDM_LOG_INFO1(("%u feature is already going on. So CHL kept in pending list", MDM_CM_GetCurrentClientType( )));
                /* mark as not ok as we are not going to start CHL collection now */
                status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_CHL);
            }
        }
        else
        {
            MDM_LOG_INFO1(("No change in the app config"));
            /* mark the status as NOT_OK incase of there is no change in app configuration.
             * otherwise caller of this api will start download */
            status = MDM_INT_STATUS_NOT_OK;
        }
    }

    if(config_payload)
    {
        MDM_CTRL_FreeMemory(config_payload->config_info);
        config_payload->config_info = NULL;

        MDM_CTRL_FreeMemory(config_payload->data_config);
        config_payload->data_config = NULL;
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_ProcessCacheConfiguration
 *****************************************************************************/
/*!
 * \brief           Fucntion used to set application params to CM to collect
 *                  TOC and images.This api will check, whether given param is
 *                  already there in cfg or not. If not is not there, then given
 *                  param will be consider as NEW. Otherwise, given param will be
 *                  compared with existing cfg param. if there is any change
 *                  then, client has to call CM to remove existing one and then only
 *                  call as NEW for modified one.
 *
 * \param[in]       config_payload ->   reference will hold all information
 *                                      which CM requires to collect toc and images
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_ProcessCacheConfiguration(
                                        MDM_CHL_ASSET_CONFIG_INFO * config_payload,
                                        uint8_t *                   is_any_change_in_region)
{
    MDM_INT_STATUS              status          = MDM_INT_STATUS_NOT_OK;
    MDM_CM_FILTER_PARAM *       filter_params   = NULL;
    MDM_CM_FILTER_PARAM *       temp_params     = NULL;
    MDM_CLIENT_PENDING_LIST *   pending_list    = NULL;
    uint32_t                    loop_index;
    uint8_t                     random_time_set = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_ProcessCacheConfiguration");
    MDM_LOG_FN_ENTRY();

    do
    {
        if( (NULL == config_payload) || (NULL == is_any_change_in_region))
        {
            MDM_LOG_ERROR(("Invalid input"));
            break;
        }

        *is_any_change_in_region = false;

        /* If its a bootup,generate the random number with the limit specified in
         * the config.This avoids multiple request to the server at a time. */
        if( (f_chl_config_param.random_server_req) &&
            (f_chl_config_param.cfg_info.index_config.random_server_reqtime) &&
            (!f_chl_config_param.is_box_boot))
        {
            /* mark as false as we are going to set timer now */
            f_chl_config_param.random_server_req = false;

            if(MDM_INT_STATUS_OK != MDM_CHL_ConfigureRandomServerReq(&random_time_set))
            {
                MDM_LOG_FATAL(("Setting random time for server request failed"));
                break;
            }
            else if(random_time_set)
            {
                /* mark status as timer set. */
                MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_TIMER_SET);
                /* timer has set. so, waiting for timer callback and do work now */
                MDM_LOG_INFO1(("Box boot up timer has set"));
                break;
            }
            else
            {
                /* nop */
            }
        }

        /* check whether CHL collection is going or not. if it not going, then copy the application data and
         * put it into pending list. if it is already CHL collection is going, then existing flow will take care of */
        if( (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_CHL) &&
            (MDM_CM_GetCurrentClientType( ) != MDM_CM_CLIENT_TYPE_UNDEF))
        {
            if(MDM_CLIENT_Common_IsPresentInPendingList(MDM_CM_CLIENT_TYPE_CHL) == false)
            {
                MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_CLIENT_PENDING_LIST),
                                    (void**)&pending_list);
                if(NULL != pending_list)
                {
                    pending_list->client_type   = MDM_CM_CLIENT_TYPE_CHL;
                    pending_list->user_tag      = 0U;
                    MDM_CLIENT_Common_AddToPendingList(pending_list);
                }
            }

            MDM_LOG_INFO1(("%u feature is already going on. So CHL kept in pending list", MDM_CM_GetCurrentClientType( )));
            /* mark as not ok as we are not going to start CHL collection now */
            status = MDM_INT_STATUS_NOT_OK;
            break;
        }
        else
        {
            MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_CHL);
        }

        /* if session handle is invalid, then create session. This is like very first box boot up */
        if(MDM_CM_INVALID_SESSION_HANDLE == f_chl_config_param.bg_session_handle)
        {
            if(MDM_INT_STATUS_OK == MDM_CM_CreateSession(
                                                MDM_CM_CLIENT_TYPE_CHL,
                                                MDM_CM_SESSION_TYPE_TOC,
                                                &f_chl_config_param.bg_session_handle))
            {
                /* call this api to register callbacks and sql query index
                 * with CM */
                if(MDM_INT_STATUS_OK != MDM_CHL_SetInitialConfig(f_chl_config_param.bg_session_handle))
                {
                    MDM_LOG_ERROR(("Set Initial config failed"));
                    break;
                }
            }
            else
            {
                MDM_LOG_FATAL(("chl create Session failed"));
                break;
            }
        }
        else
        {
            /* we can use the same session handle for more than one filters*/
            MDM_LOG_INFO1(("Session handle is already there :0x%X", f_chl_config_param.bg_session_handle));
        }

        /* allocate memory for filters  */
        if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CM_FILTER_PARAM) * config_payload->num_localization,
                                            (void**)&filter_params))
        {
            MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_CM_FILTER_PARAM) * config_payload->num_localization));
            break;
        }
        memset(filter_params, 0x00, sizeof(MDM_CM_FILTER_PARAM) * config_payload->num_localization);

        /* take the backup for free, after set_config is done with CM */
        temp_params = filter_params;

        status  = MDM_CHL_EvaluateCacheConfiguration(config_payload, filter_params, is_any_change_in_region);
        if(MDM_INT_STATUS_OK == status)
        {
            /* In next box boot up, we would have called this api once hdd connected successfully.
             * That time we added all config.db information to cache manager to identify any
             * changes/removal on existing param. Again the same api will be called by application.
             * That time we should allow the config if there is any changes.
             * we should not allow the duplicate config with CM */
            if(*is_any_change_in_region)
            {
                /* set all application config param with CM at once */
                status = MDM_CM_SetFilterParam(
                                        f_chl_config_param.bg_session_handle,
                                        temp_params,
                                        config_payload->num_localization);
            }
            else
            {
                if( (f_chl_config_param.is_storage_hdd) &&
                    (false  == f_chl_config_param.spin_down_status) &&
                    (true   == f_chl_config_param.is_update_timer))
                {
                    MDM_LOG_INFO1(("spin down requested"));
                    /* request HDD to Spin down to handle the change in configuration parameters */
                    MDM_SE_ChangeStorageStatus(MDM_CHL_STORAGE_SPIN_DOWN);
                    f_chl_config_param.spin_down_status = true;
                }
            }

            /* incase of region id removal, client data memory will be allocated in
             * MDM_CHL_RemoveCacheData( ) and client data will be filled. CM required
             * client data to mark his data strucuture as removed. once configured with
             * CM we have to free the client data memory. */
            for(loop_index = 0U; loop_index < config_payload->num_localization; ++loop_index)
            {
                if(MDM_CM_ACTION_TYPE_REMOVE == temp_params[loop_index].action_type)
                {
                    MDM_CTRL_FreeMemory(temp_params[loop_index].client_data);
                    temp_params[loop_index].client_data = NULL;
                }
            }

            /* free the allocated memory for filter param */
            MDM_CTRL_FreeMemory(temp_params);
            temp_params = NULL;
        }
        else
        {
            /* free the memory if it is allocated inside MDM_CHL_AddCacheData( ) */
            MDM_CTRL_FreeMemory(temp_params->client_data);
            temp_params->client_data = NULL;
            if(temp_params->source_data)
            {
                MDM_CTRL_FreeMemory(
                        ((MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*)temp_params->source_data)->info.svc_list_data);
                ((MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*)temp_params->source_data)->info.svc_list_data = NULL;
            }

            MDM_CTRL_FreeMemory(temp_params->source_data);
            temp_params->source_data = NULL;

            /* free the allocated memory for filter param */
            MDM_CTRL_FreeMemory(temp_params);
            temp_params = NULL;

            MDM_LOG_ERROR(("Set config is failed..."));
            break;
        }
    } while(false);

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_EvaluateCacheConfiguration
 *****************************************************************************/
/*!
 * \brief           This function used to check whether any region id is changed
 *                  or added or removed. If it changes/removed/added, then this
 *                  function will inform cache manager about changes
 *
 * \param[in]       config_payload -> reference will hold the all information
 *                                    which CM requires to collect toc and images
 *
 * \param[in/out]   filter_params -> all cachec data will be filled in this reference
 *                                   and which will be set to CM
 *
 * \param[in/out]   is_config_set -> this refence will tell to caller, whether config
 *                                   has set or not
 *                                  ( this will be fales in case of region id not chnaged
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_EvaluateCacheConfiguration(
                                            MDM_CHL_ASSET_CONFIG_INFO * config_payload,
                                            MDM_CM_FILTER_PARAM *       filter_params,
                                            uint8_t*                    is_config_set)
{
    MDM_INT_STATUS          status          = MDM_INT_STATUS_NOT_OK;
    uint32_t                loop_index      = 0U;
    uint32_t                temp_region_id  = MDM_INVALID_REGION_ID;
    MDM_CHL_CFG_SCHEMA *    config_schema   = NULL;
    uint32_t                no_of_schemas   = 0U;
    MDM_REGION_ID_STATUS    region_status;
    MDM_CHL_CONFIG_INFO *   localization_config;
    MDM_CM_FILTER_PARAM *   temp_filter_params;

    MDM_DECLARE_FUNCTION("MDM_CHL_EvaluateCacheConfiguration");
    MDM_LOG_FN_ENTRY();

    if( (NULL == config_payload) ||
        (NULL == filter_params) ||
        (NULL == is_config_set))
    {
        MDM_LOG_ERROR(("Invalid input param"));
    }
    else
    {
        if(!f_chl_config_param.is_box_boot)
        {
            /* read all cfg rows for comparision. By comparing existing cfg only
             * we will come to know  the application given region id
             * is new/changed/existing */
            MDM_CHL_ReadConfigDB(&config_schema, &no_of_schemas);
        }

        status = MDM_INT_STATUS_OK;
        temp_filter_params = filter_params;

        /* have a loop based on number of filter set by application */
        for(loop_index = 0U; loop_index < config_payload->num_localization; ++loop_index)
        {
            filter_params = temp_filter_params + loop_index;

            /* using local variable to improve performace by avoid lengthy access everywhere */
            localization_config = &(config_payload->config_info[loop_index]);

            /* check for channel logo type. if the type is region id, then it will be channel logo II way */
            if( (API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == config_payload->data_config->asset_config.asset_property) &&
                (API_MDM_LOCALIZATION_INFO_REGION_ID  == localization_config->type))
            {
                /* assign only once based on checking invalid type */
                if( MDM_CHL_TYPE_UNDEF == f_chl_config_param.chl_type)
                {
                    /* mark this as II way */
                    f_chl_config_param.chl_type = MDM_CHL_TYPE_II_WAY;
                }

                temp_region_id = localization_config->info.region_id;

                /* get the given region id status like new/existing/changed */
                region_status = MDM_CHL_GetRegionStatus(
                                                localization_config->instance,
                                                (void*)&temp_region_id,
                                                config_schema,
                                                no_of_schemas);

                if(MDM_REGION_ID_NO_CHANGES != region_status)
                {
                    if( (MDM_REGION_ID_REMOVED == region_status) ||
                        (MDM_REGION_ID_CHANGED == region_status))
                    {
                        MDM_CHL_RemoveCacheData(filter_params, region_status, localization_config->instance);

                        if(MDM_REGION_ID_CHANGED == region_status)
                        {   /* change the region status as added. so that only it will add new region info */
                            region_status = MDM_REGION_ID_ADDED;
                        }
                    }
                    /* this is new region to collect */
                    if(MDM_REGION_ID_ADDED == region_status)
                    {
                        MDM_CHL_AddCacheData(filter_params, localization_config);
                    }

                    *is_config_set = true;
                }
                else
                {
                    MDM_LOG_INFO1(("No changes in region"));
                }
            }
            /* if type is DESC, then it should be channel logo I way */
            else if( (API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO == config_payload->data_config->asset_config.asset_property) &&
                     (API_MDM_LOCALIZATION_INFO_SVC_DELIVERY_DESCRIPTOR  == localization_config->type))
            {
                /* assign only once based on checking invalid type */
                if( MDM_CHL_TYPE_UNDEF == f_chl_config_param.chl_type)
                {
                    /* mark this as I way */
                    f_chl_config_param.chl_type = MDM_CHL_TYPE_I_WAY;
                }
                /* get the given region id status like new/existing/changed */
                region_status = MDM_CHL_GetRegionStatus(
                                                API_MDM_INSTANCE_UNDEF,
                                                (void *)&(localization_config->info.svc_desc_info),
                                                config_schema,
                                                no_of_schemas);

                if(MDM_REGION_ID_NO_CHANGES != region_status)
                {
                    if(MDM_REGION_ID_CHANGED == region_status)
                    {
                        MDM_CHL_RemoveCacheData(filter_params, region_status, localization_config->instance);
                        region_status = MDM_REGION_ID_ADDED;

                    }
                    if(MDM_REGION_ID_ADDED == region_status)
                    {
                        MDM_CHL_AddCacheData(filter_params, localization_config);
                    }

                    *is_config_set = true;
                }
            }
            else
            {
                MDM_LOG_WARN(("Wrong config for CHL prop:%d type:%d",
                                    config_payload->data_config->asset_config.asset_property,
                                    localization_config->type));
            }
        }
        /* free the allocated memory for all cfg record */
        if(config_schema)
        {
            for(loop_index = 0U; loop_index < no_of_schemas; ++loop_index)
            {
                /* free the memory which has allocated for mime type in sql callback */
                if(NULL != config_schema[loop_index].mime_type)
                {
                    MDM_CTRL_FreeMemory(config_schema[loop_index].mime_type);
                    config_schema[loop_index].mime_type = NULL;
                }
            }

            MDM_CTRL_FreeMemory(config_schema);
            config_schema = NULL;
        }
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_RemoveCacheData
 *****************************************************************************/
/*!
 * \brief           Function used to inform CM about removal of region(s)
 *
 * \param[in]       filter_params -> all cachec data will be filled in this reference
 *                                   and which will be set to CM
 * \param[in]       region_status -> region status like  REMOVED/CHANGED
 * \param[in]       instance      -> instance of particular region
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS  MDM_CHL_RemoveCacheData(
                                        MDM_CM_FILTER_PARAM * filter_params,
                                        MDM_REGION_ID_STATUS  region_status,
                                        API_MDM_INSTANCE      instance)
{
    MDM_INT_STATUS          status          = MDM_INT_STATUS_NOT_OK;
    MDM_CHL_CLIENT_DATA *   client_data     = NULL;
    MDM_CHL_CFG_SCHEMA      cfg_schema      = {0};

    MDM_DECLARE_FUNCTION("MDM_CHL_RemoveCacheData");
    MDM_LOG_FN_ENTRY();

    if(NULL == filter_params)
    {
        MDM_LOG_INFO1(("Invalid param"));
    }
    else if(MDM_CHL_TYPE_II_WAY == f_chl_config_param.chl_type)
    {
        if(MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory(
                                                sizeof(MDM_CHL_CLIENT_DATA),
                                                (void**)&client_data))
        {
            filter_params->source_data  = NULL;
            filter_params->client_data  = (void*)client_data;

            /* fill client data for channel logo */
            client_data->instance = instance;

            /* ************** CAUTION **************
            * incase of region id change, client should inform two things to CM
            * 1. Inform CM to remove old one which is changed ( has to happen at first )
            * 2. Inform CM to add new region.
            */
            if( (MDM_REGION_ID_REMOVED == region_status) ||
                (MDM_REGION_ID_CHANGED == region_status))
            {
                filter_params->action_type  = MDM_CM_ACTION_TYPE_REMOVE;
                cfg_schema.instance         = (int32_t)instance;

                /* remove a record from cfg.db */
                MDM_CHL_UpdateCfgFile(&cfg_schema, 1, MDM_CM_ACTION_TYPE_REMOVE);

                MDM_LOG_INFO1(("Region Id Removed ins:%d",instance));
                status = MDM_INT_STATUS_OK;

                if(MDM_REGION_ID_CHANGED == region_status)
                {
                    /* inform CM to remove old region id records and images at first */
                    if(MDM_INT_STATUS_OK != MDM_CM_SetFilterParam(
                                                        f_chl_config_param.bg_session_handle,
                                                filter_params,
                                                        1))
                    {
                        MDM_LOG_ERROR(("set config with CM failed"));
                        status = MDM_INT_STATUS_NOT_OK;
                    }

                    /* in case of changed case, we are going to add another filter.
                     * so we have to free an instance memory here */
                    MDM_CTRL_FreeMemory(client_data);
                    filter_params->client_data = NULL;
                }
            }
        }
    }
    else if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
    {
        filter_params->action_type  = MDM_CM_ACTION_TYPE_DELETE;
        filter_params->source_data  = NULL;
        filter_params->client_data  = (void*)NULL;
        status                      = MDM_INT_STATUS_OK;

        /* inform CM to free memory of channel logo I way which is set during add */
        if(MDM_INT_STATUS_OK != MDM_CM_SetFilterParam(
                                            f_chl_config_param.bg_session_handle,
                                            filter_params,
                                            1))
        {
            MDM_LOG_ERROR(("set config with CM failed"));
                                status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_AddCacheData
 *****************************************************************************/
/*!
 * \brief           Function used to inform CM about new filter to collect toc/images
 *
 * \param[in]       filter_params     -> All cachec data will be filled in this reference
 *                                       and which will be set to CM
 * \param[in]       localization_info -> reference will hold instance/desc info
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS  MDM_CHL_AddCacheData(
                                MDM_CM_FILTER_PARAM *   filter_params,
                                MDM_CHL_CONFIG_INFO *   localization_info)
{
    MDM_INT_STATUS                          status          = MDM_INT_STATUS_NOT_OK;
    MDM_CHL_CLIENT_DATA *                   client_data     = NULL;
    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ * chl2_src_data   = NULL;
    MDM_CHL_CFG_SCHEMA                      cfg_schema      = {0};
    MDM_MHC_DATA_FOR_SERVICE_LIST *         chl1_src_data   = NULL;

    MDM_DECLARE_FUNCTION("MDM_CHL_AddCacheData");
    MDM_LOG_FN_ENTRY();

    if(MDM_INT_STATUS_OK != MDM_CHL_GetAllMimeTypeInfo(&cfg_schema.mime_type))
    {
        MDM_LOG_FATAL(("failed to get MIME type"));
    }
    else if(MDM_CHL_TYPE_II_WAY == f_chl_config_param.chl_type)
    {
        if(MDM_INT_STATUS_OK ==  MDM_CHL_GetMemoryForFilter(&chl2_src_data, &client_data))
        {
            /* fill src data for channel logo */
            chl2_src_data->asset_info_request_type              = MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO;
            chl2_src_data->info.svc_list_data->region_id        = localization_info->info.region_id;
            if(f_chl_config_param.enhanced_channel_logo)
            {
                chl2_src_data->info.svc_list_data->reqd_media_type  = API_MDM_MEDIA_TYPE_ENHANCED_CHANNEL_LOGO;
            }
            else {
            chl2_src_data->info.svc_list_data->reqd_media_type  = API_MDM_MEDIA_TYPE_CHANNEL_LOGO;
            }
            chl2_src_data->info.svc_list_data->mime_type_cnt    = f_chl_config_param.cfg_info.common.mime_type_cnt;
            chl2_src_data->info.svc_list_data->mime_type        = f_chl_config_param.cfg_info.common.mime_type;
            chl2_src_data->info.svc_list_data->retry_count      = f_chl_config_param.cfg_info.index_config.cmdc_retry_count;

            /* fill client data for channel logo */
            client_data->instance = localization_info->instance;

            cfg_schema.instance         = (int32_t)localization_info->instance;
            cfg_schema.region_id        = localization_info->info.region_id;
            cfg_schema.schema_version   = f_chl_config_param.cfg_info.common.schema_version;

            if(!f_chl_config_param.is_box_boot)
            {
                /* insert a record into cfg.db */
                MDM_CHL_UpdateCfgFile(&cfg_schema, 1, MDM_CM_ACTION_TYPE_ADD);
            }

            filter_params->action_type = MDM_CM_ACTION_TYPE_ADD;
            filter_params->source_data  = (void*)chl2_src_data;
            filter_params->client_data  = (void*)client_data;
            status                      = MDM_INT_STATUS_OK;

            MDM_LOG_INFO1(("New Region Id Added Reg:%u ins:%d",
                                    localization_info->info.region_id, localization_info->instance));
        }
    }
    else if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
    {
        /* allocate memory for filters  */
        if(MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_MHC_DATA_FOR_SERVICE_LIST),
                                            (void**)&chl1_src_data))
        {
            /* fill src details for channal logo I way */
            chl1_src_data->mime_type_cnt    = f_chl_config_param.cfg_info.common.mime_type_cnt;
            chl1_src_data->mime_type        = f_chl_config_param.cfg_info.common.mime_type;
            chl1_src_data->reqd_media_type  = API_MDM_MEDIA_TYPE_CHANNEL_LOGO;
            chl1_src_data->service_desc     = localization_info->info.svc_desc_info;

            filter_params->action_type      = MDM_CM_ACTION_TYPE_ADD;
            filter_params->source_data      = (void*)chl1_src_data;
            filter_params->client_data      = (void*)NULL;

            cfg_schema.schema_version   = f_chl_config_param.cfg_info.common.schema_version;
            cfg_schema.sid              = localization_info->info.svc_desc_info.service_id;
            cfg_schema.tsid             = localization_info->info.svc_desc_info.ts_id;
            cfg_schema.onid             = localization_info->info.svc_desc_info.network_id;

            if(!f_chl_config_param.is_box_boot)
            {
                /* insert a record into cfg.db */
                MDM_CHL_UpdateCfgFile(&cfg_schema, 1, MDM_CM_ACTION_TYPE_ADD);
            }

            /* update new region info into local buffer */
            f_svc_desc_info = localization_info->info.svc_desc_info;
            status          = MDM_INT_STATUS_OK;
        }
    }
    else
    {
        MDM_LOG_ERROR(("chl type:%u", f_chl_config_param.chl_type));
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_ReadConfigDB
 *****************************************************************************/
/*!
 * \brief           Function used to get all config record information from cfg.db
 *
 * \param[in/out]   db_schema       all config information will be stored in this reference
 * \param[in/out]   no_of_schemas   This will tell,how many config records are present
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS  MDM_CHL_ReadConfigDB(
                                MDM_CHL_CFG_SCHEMA **   db_schema,
                                uint32_t *              no_of_schemas )
{
    MDM_INT_STATUS          status          = MDM_INT_STATUS_NOT_OK;
    uint32_t                row_count       = 0U;
    uint32_t                loop_index      = 0U;
    MDM_CHL_CFG_SCHEMA*     cfg_schema      = NULL;
    MDM_DBE_BIND            bind_value[1];
    DBE_BIND_INFO           bind_info;
    MDM_DBE_RETRIVAL_INFO   retrieve_info;
    MDM_CHL_CFG_SCHEMA      dbe_cfg_data;

    MDM_DECLARE_FUNCTION("MDM_CHL_ReadConfigDB");
    MDM_LOG_FN_ENTRY();

    if( (NULL != db_schema) && (NULL != no_of_schemas))
    {
        /* initialize proper value */
        *no_of_schemas  = 0U;
        *db_schema      = NULL;

        status = MDM_DBE_GetRowCount(
                            f_chl_config_param.cfg_db_handle,
                            &row_count,
                            (uint16_t)MDM_DB_CFG_ROWCNT);

        if( (MDM_INT_STATUS_OK == status) && row_count)
        {
            if( MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory(
                                                        sizeof(MDM_CHL_CFG_SCHEMA) * row_count,
                                                        (void**)&cfg_schema))
            {
                cfg_schema->mime_type = NULL;

                    /* as below code is common, we are moving it outside for loop
                     * for performance issue */
                    bind_value[0].type  = MDM_BIND_TYPE_INTEGER;
                    bind_info.binds     = bind_value;
                    bind_info.num_binds = 1;

                    retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_CFG;
                    retrieve_info.output_data   = &dbe_cfg_data;

                    for(loop_index = 0U; loop_index < row_count; ++loop_index)
                    {
                        bind_value[0].value.integer = loop_index;

                        if( MDM_INT_STATUS_OK != MDM_DBE_ExecBind(
                                                    f_chl_config_param.cfg_db_handle,
                                                    &bind_info,
                                                    (uint16_t)MDM_DB_CFG_GET_START_INDEX))
                        {
                            MDM_LOG_ERROR(("Bind failed"));
                            status = MDM_INT_STATUS_NOT_OK;
                            break;
                        }

                        if( MDM_INT_STATUS_OK != MDM_DBE_Execute(
                                                        f_chl_config_param.dbe_handle,
                                                        f_chl_config_param.cfg_db_handle,
                                                        (uint16_t)MDM_DB_CFG_GET_START_INDEX,
                                                        &retrieve_info ))
                        {
                            MDM_LOG_ERROR(("Execute failed"));
                            status = MDM_INT_STATUS_NOT_OK;
                            break;
                        }
                        memcpy(&cfg_schema[loop_index], &dbe_cfg_data, sizeof(MDM_CHL_CFG_SCHEMA));
                        MDM_LOG_INFO1(("Region Id:%u ins:%u", cfg_schema[loop_index].region_id, cfg_schema[loop_index].instance));
                    }

                    /* assign proper value incase of only success */
                    if(MDM_INT_STATUS_OK == status)
                    {
                        /* assign the all result */
                        *db_schema = cfg_schema;
                        *no_of_schemas = row_count;
                    }
                    else
                    {
                        /* free the allocated memory for cfg schema incase of failure */
                        MDM_CTRL_FreeMemory(cfg_schema->mime_type);
                        MDM_CTRL_FreeMemory(cfg_schema);
                        cfg_schema = NULL;
                    }
            }
            else
            {
                MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_CHL_CFG_SCHEMA) * row_count));
            }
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
 *  Function Name : MDM_CHL_ReadConfiguration
 *****************************************************************************/
 /*!
 *  \brief          Read all config information from mdm.cfg which are
 *                  releated to channel logo.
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
MDM_INT_STATUS MDM_CHL_ReadConfiguration(
                            SYSTEMCONFIG_HANDLE         config_handle,
                            API_MDM_RETRIEVAL_SOURCE*   index_source_type,
                            API_MDM_RETRIEVAL_SOURCE*   image_source_type)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_NOT_OK;
    uint32_t        storage_type_len = MDM_MAX_STORAGE_TYPE_LEN;
    uint32_t        image_storage_type_len = MDM_MAX_STORAGE_TYPE_LEN;
    uint32_t        ffs_db_path_len = MDM_MAX_DB_PATH_LEN;
    uint32_t        file_scheme_len = MDM_MAX_FILE_SCHEME_LEN;
    uint32_t        mime_type_length = 0U;
    uint32_t        temp_mime_length = MDM_MAX_MIME_TYPE_LENGTH_IN_CFG;
    uint32_t        quota_high_val = 0;
    uint32_t        quota_low_val = 0;
    uint32_t *      temp_memory;
    int8_t *        temp_mime_type_cfg = NULL;
    uint8_t         loop_index;
    int8_t          mime_type_name[MDM_MAX_MIME_TYPE_LENGTH_IN_CFG] = {0};

    MDM_DECLARE_FUNCTION("MDM_CHL_ReadConfiguration");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MDM_CHL_CSN_FEATURE_CONFIG,
                                                     MDM_CHL_CSN_MAX_SIZE_OF_IMAGES,
                                                     &f_chl_config_param.cfg_info.common.max_size_of_image))
        {
            MDM_LOG_FATAL(("Failed to get max_size_of_image value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_TOC_REQ_AT_TIME,
                                                         &f_chl_config_param.cfg_info.common.max_toc_req_cnt))
        {
            MDM_LOG_FATAL(("Failed to get service_max_value asset value from config file"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_MAX_DELETE_COUNT,
                                                         &f_chl_config_param.cfg_info.common.max_record_del_cnt))
        {
            MDM_LOG_FATAL(("Failed to get max_record_del_cnt asset value from config file"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_MAX_NUM_OF_IMAGES,
                                                         &f_chl_config_param.cfg_info.common.max_num_of_images))
        {
            MDM_LOG_FATAL(("Failed to get max_num_of_images value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_MAX_NUM_RETRY,
                                                         &f_chl_config_param.cfg_info.common.max_num_of_retry))
        {
            MDM_LOG_FATAL(("Failed to get max_num_of_retry value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_REQ_AT_TIME,
                                                         &f_chl_config_param.cfg_info.common.max_image_req_cnt))
        {
            MDM_LOG_FATAL(("Failed to get max_request value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetIntegerValue(
                                                     config_handle,
                                                     MDM_CHL_CSN_FEATURE_CONFIG,
                                                     MDM_CHL_CSN_MAX_CLIENT_REQUEST,
                                                     &f_chl_config_param.cfg_info.common.max_on_deman_request))
        {
            MDM_LOG_FATAL(("Failed to get max_on_deman_request"));
            break;
        }
        /* Allocate Memory for Storage Type */
        else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                    MDM_MAX_STORAGE_TYPE_LEN,
                                    (void **)&f_chl_config_param.cfg_info.common.toc_storage_type))
        {
            MDM_LOG_FATAL(("malloc failed size:%u", MDM_MAX_STORAGE_TYPE_LEN));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetStringValue(config_handle,
                                                    MDM_CHL_CSN_FEATURE_CONFIG,
                                                    MDM_CHL_CSN_TOC_STORAGE_TYPE,
                                                    &storage_type_len,
                                                    (char *)f_chl_config_param.cfg_info.common.toc_storage_type))
        {
            MDM_LOG_FATAL(("Failed to get Storage type value"));
            break;
        }
        /* Allocate Memory for Storage Type */
        else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                    MDM_MAX_STORAGE_TYPE_LEN,
                                    (void **)&f_chl_config_param.cfg_info.common.image_storage_type))
        {
            MDM_LOG_FATAL(("malloc failed size:%u", MDM_MAX_STORAGE_TYPE_LEN));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetStringValue(config_handle,
                                                    MDM_CHL_CSN_FEATURE_CONFIG,
                                                    MDM_CHL_CSN_IMAGE_STORAGE_TYPE,
                                                    &image_storage_type_len,
                                                    (char *)f_chl_config_param.cfg_info.common.image_storage_type))
        {
            MDM_LOG_FATAL(("Failed to get Storage type value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_SCHEMA_VERSION,
                                                         &f_chl_config_param.cfg_info.common.schema_version))
        {
            MDM_LOG_FATAL(("Failed to get schema_version"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_SOURCE_TYPE,
                                                         (uint32_t *)&f_chl_config_param.cfg_info.download_source.download_source_type))
        {
            MDM_LOG_FATAL(("Failed to get download_source_type value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_INDEX_MONITOR_TIMEOUT,
                                                         &f_chl_config_param.cfg_info.index_config.index_monitor_timeout))
        {
            MDM_LOG_FATAL(("Failed to get index_monitor_timeout value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_RANDOM_SERVER_REQ_TIME,
                                                         (uint32_t *)&f_chl_config_param.cfg_info.index_config.random_server_reqtime))
        {
            MDM_LOG_FATAL(("Failed to get random_server_reqtime value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_INDEX_ERROR_TIMEOUT,
                                                         &f_chl_config_param.cfg_info.index_config.index_error_timeout))
        {
            MDM_LOG_FATAL(("Failed to get index_error_timeout value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_MAX_INDEX_CMDC_RETRY,
                                                         &f_chl_config_param.cfg_info.index_config.cmdc_retry_count))
        {
            MDM_LOG_FATAL(("Failed to get toc_retry_count value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_MAX_INDEX_CMDC_RETRY_INTERVAL,
                                                         &f_chl_config_param.cfg_info.index_config.cmdc_retry_interval))
        {
            MDM_LOG_FATAL(("Failed to get cmdc_retry_interval value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_RETRY_PERCENTAGE_VALUE,
                                                         &f_chl_config_param.cfg_info.index_config.retry_percentage_value))
        {
            MDM_LOG_FATAL(("Failed to get retry_percentage_value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_BUFFER_SIZE_IN_KB,
                                                         (uint32_t *)&f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.max_buffer_size))
        {
            MDM_LOG_FATAL(("Failed to get alignment_size value"));
            break;
        }

        else if(SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                MDM_CHL_CSN_FEATURE_CONFIG,
                                                MDM_CHL_CSN_HOG_TIMEOUT,
                                                (uint32_t *)&f_chl_config_param.cfg_info.index_config.avoid_hog_timeout))
        {
            MDM_LOG_FATAL(("Failed to get hog timeout"));
            break;
        }

        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_HTTP_ALIGNMENT_SIZE,
                                                         (uint32_t *)&f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.alignment_size))
        {
            MDM_LOG_FATAL(("Failed to get max_buffer_size value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_INDEX_FILE_SOURCE_TYPE,
                                                         (uint32_t *)&f_chl_config_param.cfg_info.index_config.index_source_type))
        {
            MDM_LOG_FATAL(("Failed to get index_source_type value"));
            break;
        }
        else if(SYSTEMCONFIG_STATUS_OK !=
                              SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                           MDM_CHL_CSN_FEATURE_CONFIG,
                                                           MDM_CHL_CSN_INDEX_FILE_RETRIEVAL_TYPE,
                                                           (uint32_t *)&f_chl_config_param.cfg_info.common.retrieval_mode))
        {
            MDM_LOG_FATAL(("Failed to get retrieval mode"));
            break;
        }
        /* read MIME type count */
        else if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_MAX_MIME_TYPE_COUNT,
                                                         (uint32_t *)&f_chl_config_param.cfg_info.common.mime_type_cnt))
        {
            MDM_LOG_FATAL(("MIME TYPE count read failed"));
            break;
        }
        else if(!f_chl_config_param.cfg_info.common.mime_type_cnt)
        {
            MDM_LOG_FATAL(("MIME type count is 0"));
            break;
        }
        else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(MDM_MAX_MIME_TYPE_LENGTH_IN_CFG,(void**)&temp_mime_type_cfg))
        {
            MDM_LOG_FATAL(("memory allocation failed for MIME cfg"));
            break;
        }
        else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                            (sizeof(uint32_t *) * (f_chl_config_param.cfg_info.common.mime_type_cnt)),
                                            (void**)&f_chl_config_param.cfg_info.common.mime_type))
        {
            MDM_LOG_FATAL(("memory allocation failed for MIME type"));
            break;
        }
        else if (SYSTEMCONFIG_STATUS_OK !=
                SYSTEMCONFIG_GetIntegerValue(config_handle,
                                             MDM_CHL_CSN_FEATURE_CONFIG,
                                             MDM_CHL_CSN_CONFIG_QUOTA_HIGH,
                                             (uint32_t *)&quota_high_val))
        {
            MDM_LOG_FATAL(("config_quota read high failed"));
            break;
        }
        else if (SYSTEMCONFIG_STATUS_OK !=
                SYSTEMCONFIG_GetIntegerValue(config_handle,
                                             MDM_CHL_CSN_FEATURE_CONFIG,
                                             MDM_CHL_CSN_CONFIG_QUOTA_LOW,
                                             (uint32_t *)&quota_low_val))
        {
            MDM_LOG_FATAL(("config_quota read low failed"));
            break;
        }

         if (SYSTEMCONFIG_STATUS_OK != 
                    SYSTEMCONFIG_GetStringValue(config_handle,
                                                MDM_CHL_CSN_FEATURE_CONFIG,
                                                MDM_CHL_CSN_DB_PATH,
                                                &ffs_db_path_len,
                                                (char *)f_chl_config_param.cfg_info.common.db_path))
        {
            MDM_LOG_WARN(("Failed to read MDM_CHL_CSN_DB_PATH, setting default value"));
            memcpy(f_chl_config_param.cfg_info.common.db_path, MDM_CHL_BFS_DEFAULT_PATH_PREFIX, sizeof(MDM_CHL_BFS_DEFAULT_PATH_PREFIX));
        }
 
         if (SYSTEMCONFIG_STATUS_OK != 
                    SYSTEMCONFIG_GetStringValue(config_handle,
                                                MDM_CHL_CSN_FEATURE_CONFIG,
                                                MDM_CHL_CSN_FILE_SCHEME_TAG,
                                                &file_scheme_len,
                                                (char *)f_chl_config_param.cfg_info.common.file_scheme))
        {
            MDM_LOG_WARN(("Failed to read MDM_CHL_CSN_FILE_SCHEME_TAG, setting default value"));
            memcpy(f_chl_config_param.cfg_info.common.file_scheme, MDM_CHL_BFS_DEFAULT_FILE_SCHEME, sizeof(MDM_CHL_BFS_DEFAULT_FILE_SCHEME));
        }
 
        if(SYSTEMCONFIG_STATUS_OK !=  SYSTEMCONFIG_GetIntegerValue(
                                              config_handle,
                                              MDM_CHL_CSN_FEATURE_CONFIG,
                                              MDM_CHL_IMAGE_DOWNLOAD_HOG_TIME,
                                              (uint32_t *)&f_chl_config_param.cfg_info.common.image_dwld_hog_timeout))
        {
            f_chl_config_param.cfg_info.common.image_dwld_hog_timeout = MDM_CHL_DEFAULT_IMAGE_DOWNLOAD_HOG_TIME;
            MDM_LOG_WARN(("Failed to get hog timeout for image. continue with default"));
        }

      /* Its an optional configuration for enhanced channel logo */
         if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MDM_CHL_CSN_FEATURE_CONFIG,
                                                         MDM_CHL_CSN_ENHANCED_LOGO,
                                                         &f_chl_config_param.enhanced_channel_logo))
        {
            f_chl_config_param.enhanced_channel_logo = 0;
            MDM_LOG_WARN(("Enhanced channel logo is not supported"));

        }

        f_chl_config_param.cfg_info.common.config_quota = u32_to_xuint64_t(quota_high_val,quota_low_val);

        MDM_LOG_INFO1 (("sourceType=%d",f_chl_config_param.cfg_info.download_source.download_source_type));

        if(API_MDM_RETRIEVAL_SOURCE_HTTP == f_chl_config_param.cfg_info.download_source.download_source_type)
        {
            if(SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                             MDM_CHL_CSN_FEATURE_CONFIG,
                                                             MDM_CHL_CSN_HTTP_TIMEOUT_VAL,
                                                             &f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.timeout))
            {
                MDM_LOG_FATAL(("Failed to get http timeout value"));
                break;
            }

            if(SYSTEMCONFIG_STATUS_OK !=
                                SYSTEMCONFIG_GetIntegerValue(
                                                     config_handle,
                                                     MDM_CHL_CSN_FEATURE_CONFIG,
                                                     MDM_CHL_CSN_HTTP_NUM_AUTOREDIRECTION,
                                                     &f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.num_auto_redirect))
            {
                MDM_LOG_FATAL(("Failed to get num_auto_redirect value"));
                break;
            }
        }


        for(loop_index = 0U; loop_index < f_chl_config_param.cfg_info.common.mime_type_cnt; ++loop_index)
        {
            memset(temp_mime_type_cfg, 0x00, MDM_MAX_MIME_TYPE_LENGTH_IN_CFG);

            (void)snprintf((char *)mime_type_name, MDM_MAX_MIME_TYPE_LENGTH_IN_CFG, "%s_%d",MDM_CHL_CSN_MIME_TYPE, loop_index);

            if(SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetStringValue(config_handle,
                                                        MDM_CHL_CSN_FEATURE_CONFIG,
                                                        (const char *)mime_type_name,
                                                        &temp_mime_length,
                                                        (char *)temp_mime_type_cfg))
            {
                MDM_LOG_FATAL(("Failed to get MIME type:%s",mime_type_name));
                break;
            }

            /* extra one byte for '/0' char */
            mime_type_length = strlen((const char *)temp_mime_type_cfg) + 1;

            if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(mime_type_length,(void**)&temp_memory))
            {
                MDM_LOG_FATAL(("memory allocation failed for MIME type"));
                break;
            }

            memset(temp_memory, 0x00, mime_type_length);
            memcpy((void*)temp_memory, (void*)temp_mime_type_cfg, (mime_type_length-1));
            f_chl_config_param.cfg_info.common.mime_type[loop_index] = (uint32_t)temp_memory;
            MDM_LOG_INFO1(("MIME TYPE:%s",f_chl_config_param.cfg_info.common.mime_type[loop_index]));
        }

        f_chl_config_param.image_retry_cnt   = f_chl_config_param.cfg_info.common.max_num_of_retry;
        *image_source_type  = f_chl_config_param.cfg_info.download_source.download_source_type;
        *index_source_type  = f_chl_config_param.cfg_info.index_config.index_source_type;

        MDM_LOG_INFO1 (("CHL index sourceType=%d,  image sourceType=%d ",
                *index_source_type,*image_source_type));

        /* initialize to default value */
        f_chl_config_param.bg_session_handle    = MDM_CM_INVALID_SESSION_HANDLE;
        f_chl_config_param.chl_type             = MDM_CHL_TYPE_UNDEF;
        f_chl_config_param.is_box_boot          = true;
        f_chl_config_param.localization_info    = NULL;
        f_chl_config_param.row_unique_val       = 1U;
        f_chl_config_param.boot_up_mask_value   |= (uint32_t)MDM_CHL_CFG_READ_DONE;
        f_chl_config_param.random_server_req    = true;
        f_chl_config_param.storage_state        = MDM_STORAGE_STATUS_ACTIVE;
        f_chl_config_param.is_storage_hdd       = false;

        if((f_chl_config_param.cfg_info.common.toc_storage_type[0] == 'h') ||
           (f_chl_config_param.cfg_info.common.image_storage_type[0] == 'h'))
        {
            /* mark the storage as true. using this only CHL will handle spin up/down usecases */
            f_chl_config_param.is_storage_hdd = true;
            if (MDM_INT_STATUS_OK != MDM_SE_Register(MDM_STORAGE_TYPE_HDD, MDM_CHL_StorageCallback))
            {
                MDM_LOG_FATAL(("Failed to register storage callback"));
                break;
            }
        }

        /* Client should give client_id to OFS if storage type is hdd */
        if(f_chl_config_param.cfg_info.common.toc_storage_type[0] == 'h')
        {
            /* 3 bytes for client id + 1 byte for NULL instertion and 1 more byte for '//' */
            MDM_CTRL_AllocateMemory(
                    (strlen(MDM_CHL_COMMON_DIRECTORY_NAME) + 3 + 2), (void**)&f_chl_toc_directory_name);

            if(NULL == f_chl_toc_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen("MDMCL") + 3 + 1)));
                break;
            }
            /* directory looks hdd://8//MDMCL\ */
            sprintf((char *)f_chl_toc_directory_name, "%d//%s", MDM_CHL_SAM_CLIENT_ID, MDM_CHL_COMMON_DIRECTORY_NAME);
        }
        else
        {
            f_chl_toc_directory_name = (uint8_t*)MDM_CHL_COMMON_DIRECTORY_NAME;
        }

        /* Client should give client_id to OFS if storage type is hdd */
        if(f_chl_config_param.cfg_info.common.image_storage_type[0] == 'h')
        {
            /* 3 bytes for client id + 1 byte for NULL instertion and 1 more byte for '//' */
            MDM_CTRL_AllocateMemory(
                    (strlen(MDM_CHL_COMMON_DIRECTORY_NAME) + 3 + 2), (void**)&f_chl_image_directory_name);

            if(NULL == f_chl_image_directory_name)
            {
                MDM_LOG_FATAL(("allocation failed size:%u", (strlen("MDMCL") + 3 + 1)));
                break;
            }
            sprintf((char *)f_chl_image_directory_name, "%d//%s", MDM_CHL_SAM_CLIENT_ID, MDM_CHL_COMMON_DIRECTORY_NAME);
        }
        else
        {
            f_chl_image_directory_name = (uint8_t*)MDM_CHL_COMMON_DIRECTORY_NAME;
        }

        MDM_LOG_INFO1(("Directory Name Image:%s Toc:%s", f_chl_image_directory_name, f_chl_toc_directory_name));

        /* Hence all cfg read is success, mark the return status as OK */
        status = MDM_INT_STATUS_OK;

    }while(false);

    if(NULL != temp_mime_type_cfg)
    {
        MDM_CTRL_FreeMemory(temp_mime_type_cfg);
        temp_mime_type_cfg = NULL;
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_SetInitialConfig
 *****************************************************************************/
/*!
 * \brief           API used to set common information to CM which will be uses to download
 *                  toc and images for all filters
 *
 * \param[in]       session_handle  unique handle which is used to communicate with CM
 *
 * \return          MDM_INT_STATUS_OK       if all filter params are set successfully
 *                  MDM_INT_STATUS_NOT_OK   any failure like memory alloc failed
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_SetInitialConfig(
                                    uint32_t session_handle)
{
    MDM_INT_STATUS              status              = MDM_INT_STATUS_NOT_OK;
    uint32_t                    loop_index          = 0;
    MDM_CHL_TOC_SCHEMA*         toc_schema          = NULL;
    MDM_DBE_RETRIVAL_INFO*      image_retrival_info = NULL;
    MDM_CM_FILTER_PARAM         filter_params = {0};
    MDM_CM_TOC_PARAM            toc_param_data;
    MDM_CM_BG_SESSION_INFO      bg_download_info;
    uint8_t*                    image_directory_name;
    MDM_CHL_ONE_TIME_CONFIG_PARAM * one_time_config;

    MDM_DECLARE_FUNCTION("MDM_CHL_SetInitialConfig");
    MDM_LOG_FN_ENTRY();

    one_time_config = &f_chl_config_param.one_time_config;

    /* check one variable if null or not. if null, it should be first box boot up.
     * other wise we destroyed session and create a session. that time we should
     * use the existing memory instead of free & allocate one more time
     */
    if(NULL == f_chl_config_param.one_time_config.http_info)
    {
    /* allocate memory for http schema */
    if( MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                                sizeof(MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD),
                                                    (void**)&one_time_config->http_info))
    {
        MDM_LOG_FATAL(("malloc failed to fill HTTP info size:%u", sizeof(MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD)));
    }
    else if ( MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_DBE_RETRIVAL_INFO),
                                                (void**)&one_time_config->db_retrival_info))
    {
        MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_DBE_RETRIVAL_INFO)));
    }
    /* Sometime CM has to delete some record. that time CM will talk with database to
     * get record. So, toc record memory will be allocated by client and give it CM for
     * delete operation only which will be filled by database engine */
    else if(MDM_INT_STATUS_OK != (status = MDM_CTRL_AllocateMemory(
                                                        sizeof(MDM_CHL_TOC_SCHEMA),
                                                            (void**)&one_time_config->db_retrival_info->output_data)))
    {
        MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_DBE_RETRIVAL_INFO)));
    }
    /* allocate memory based on simultaneous image download */
    else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                        sizeof(uint32_t*) * f_chl_config_param.cfg_info.common.max_image_req_cnt,
                                            (void**)&one_time_config->download_toc_info))
    {
        MDM_LOG_FATAL(("memory allo failed size:%u",
                            sizeof(uint32_t*) * f_chl_config_param.cfg_info.common.max_image_req_cnt));
    }
    /* allocate memory based on database engine schema to get record*/
    else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_DBE_RETRIVAL_INFO) * f_chl_config_param.cfg_info.common.max_image_req_cnt,
                                                (void**)&one_time_config->image_retrival_info))
    {
        MDM_LOG_FATAL(("malloc failed size:%u",
                                sizeof(MDM_DBE_RETRIVAL_INFO) * f_chl_config_param.cfg_info.common.max_image_req_cnt));
    }
    /* allocated memory based on no.of image * toc schema. CM can download 'n' images
     * simultaneously. We have to allocated memory for all toc record and give it to CM
     * Using the allocated memory, CM will fetch record from database engine and start its
     * download. The valid memory will be filled by database engine*/
    else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CHL_TOC_SCHEMA) * f_chl_config_param.cfg_info.common.max_image_req_cnt,
                                                (void**)&one_time_config->toc_schema))
    {
        MDM_LOG_FATAL(("malloc failed size:%u",
                                sizeof(MDM_CHL_TOC_SCHEMA) * f_chl_config_param.cfg_info.common.max_image_req_cnt));
    }
    else
    {
            status = MDM_INT_STATUS_OK;
        }
    }
    else
    {
        /* mark the status as OK. Because we are going to use existing memory which is allocated previously */
        status = MDM_INT_STATUS_OK;
    }

    if(MDM_INT_STATUS_OK == status)
    {
        image_directory_name = (uint8_t*)MDM_CHL_IMAGE_DIRECTORY_NAME;

        /* fill all user param at only once*/
        toc_param_data.max_toc_request_count            = f_chl_config_param.cfg_info.common.max_toc_req_cnt;
        toc_param_data.max_record_del_cnt               = f_chl_config_param.cfg_info.common.max_record_del_cnt;
        toc_param_data.storage_type                     = f_chl_config_param.cfg_info.common.toc_storage_type;
        toc_param_data.retrieval_type                   = f_chl_config_param.cfg_info.index_config.index_source_type;
        toc_param_data.retrieval_mode                   = (MDM_TOC_RETRIEVAL_MODE)f_chl_config_param.cfg_info.common.retrieval_mode;
        toc_param_data.del_query_stmt                   = (uint16_t)MDM_DB_DELETE_ROW_BY_STATUS_FLAG;
        toc_param_data.dbe_handle                       = f_chl_config_param.dbe_handle;
        toc_param_data.db_file_handle                   = f_chl_config_param.toc_db_handle;
        toc_param_data.row_count_stmt                   = (uint16_t)MDM_DB_ROWCNT;
        toc_param_data.row_count_by_status_stmt         = (uint16_t)MDM_DB_ROWCNT_BY_STATUS_FLAG;
        toc_param_data.toc_record_for_del               = one_time_config->db_retrival_info;
        toc_param_data.quota_size                       = f_chl_config_param.quota_available_size;
        toc_param_data.set_alram_for_toc_creation       = true;
        toc_param_data.timeout_val                      = f_chl_config_param.cfg_info.index_config.avoid_hog_timeout;
        one_time_config->db_retrival_info->db_file_type = MDM_DBE_FILE_TYPE_TOC;

         /* fill all params which are needs download images */
        bg_download_info.max_image_request_count        = f_chl_config_param.cfg_info.common.max_image_req_cnt;
        bg_download_info.query_statement                = (uint16_t)MDM_DB_GET_DATA_STATUS_FLAG;
        bg_download_info.url_cbk                        = (MDM_CM_GET_URL_CB )MDM_CHL_GetUrl;
        bg_download_info.image_retrieval_type           = f_chl_config_param.cfg_info.download_source.download_source_type;
        bg_download_info.storage_type                   = f_chl_config_param.cfg_info.common.image_storage_type;
        bg_download_info.mda_download_info              = one_time_config->http_info;
        bg_download_info.download_toc_info              = one_time_config->download_toc_info;
        bg_download_info.img_dwld_hog_timeout_val       = f_chl_config_param.cfg_info.common.image_dwld_hog_timeout;

         /* fill http information */
        one_time_config->http_info->num_auto_redirect =
                                    f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.num_auto_redirect;
        one_time_config->http_info->timeout = f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.timeout;
        MDM_SET_FLAG(one_time_config->http_info->req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);
        MDM_SET_FLAG(one_time_config->http_info->req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);
        MDM_SET_FLAG(one_time_config->http_info->req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER);

        one_time_config->http_info->buffer_to_ofs = true;
        one_time_config->http_info->hostavail = false;
        one_time_config->http_info->host = NULL;
        one_time_config->http_info->max_buffer_size =
                f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.max_buffer_size;
        one_time_config->http_info->alignment_size = f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.alignment_size;

        /* assigning into local variable for fast & readability */
        image_retrival_info = one_time_config->image_retrival_info;
        toc_schema          = one_time_config->toc_schema;

         for( loop_index = 0U; loop_index < f_chl_config_param.cfg_info.common.max_image_req_cnt; ++loop_index)
         {
             /* assign allocated memory to each pointer */
#ifdef ENABLE_LP64_SUPPORT
             bg_download_info.download_toc_info[loop_index] = (uintptr_t)(image_retrival_info + loop_index);
#else
             bg_download_info.download_toc_info[loop_index] = (uint32_t)(image_retrival_info + loop_index);
#endif /* ENABLE_LP64_SUPPORT */
             image_retrival_info[loop_index].db_file_type = MDM_DBE_FILE_TYPE_TOC;
             image_retrival_info[loop_index].output_data = (toc_schema + loop_index);
         }

         filter_params.toc_param_data    = toc_param_data;
         filter_params.bg_download_info  = bg_download_info;

         /* register all callback with CM */
         filter_params.schema_cbk.hash_cbk                      = (MDM_CM_GET_HASH_KEY_CB) MDM_CHL_GetFileName;
         filter_params.schema_cbk.get_file_size_cbk             = (MDM_CM_GET_FILE_SIZE_CB) MDM_CHL_GetFileSize;
         filter_params.schema_cbk.mark_toc_record_cbk           = (MDM_CM_MARK_RECORD_CB) MDM_CHL_UpdateFileInfo;
         filter_params.schema_cbk.free_data_cbk                 = (MDM_CM_FREE_VALUES_CB) MDM_CHL_FreeData;
         filter_params.schema_cbk.mark_all_removed_cbk          = (MDM_CM_MARK_ALL_AS_REMOVED_CB) MDM_CHL_MarkForDelete;
         filter_params.schema_cbk.add_record_cbk                = (MDM_CM_ADD_RECORD_CB) MDM_CHL_AddRecord;
         filter_params.schema_cbk.get_record_status_cbk         = (MDM_CM_GET_RECORD_STATUS_CB) MDM_CHL_GetRecordStatus;
         filter_params.schema_cbk.filter_param_matched_cbk      = (MDM_CM_IS_SAME_FILTER_PARAM_CB) MDM_CHL_IsInstanceMatched;
         filter_params.schema_cbk.update_record_cbk             = (MDM_CM_UPDATE_RECORD_CB)MDM_CHL_UpdateRecordIndexFile;
         filter_params.schema_cbk.is_version_changed_cbk        = (MDM_CM_GET_VERSION_STATUS_CB)MDM_CHL_IsFileVersionChanged;
         filter_params.schema_cbk.get_next_record_cbk           = (MDM_CM_GET_NEXT_RECORD_CB)MDM_CHL_GetNextRecord;
         filter_params.schema_cbk.source_status_cbk             = (MDM_CM_NOTIFY_SOURCE_STATUS_CB)MDM_CHL_SourceStatusCallback;
         filter_params.schema_cbk.get_data_cbk                  = (MDM_CM_GET_CONTENT_CB)MDM_CHL_GetContentBasedOnType;
         filter_params.schema_cbk.client_notification_cbk       = (MDM_CM_NOTIFY_CLIENT_CB)MDM_CHL_NotificationFromCM;
         filter_params.schema_cbk.update_download_status_cbk    = (MDM_CM_UPDATE_DOWNLOAD_CB)MDM_CHL_UpdateDownloadStatus_cbk;
         filter_params.schema_cbk.update_record_status          = (MDM_CM_UPDATE_RECORD_STATUS_CB)MDM_CHL_UpdateRecordStatus;
         filter_params.schema_cbk.is_toc_building_required_cbk  = (MDM_CM_IS_TOC_BUILDING_REQUIRED_CB)MDM_CHL_IsTocBuildingRequired;

         status = MDM_CM_SetInitialConfig( session_handle, &filter_params, image_directory_name);
    }

    if(MDM_INT_STATUS_OK != status)
    {
        /* free all allocated memory here and NULL check is not required as
         * we are handling NULL check inside FreeMemory( ) api */
        MDM_CTRL_FreeMemory(one_time_config->http_info);
        MDM_CTRL_FreeMemory(one_time_config->download_toc_info);
        MDM_CTRL_FreeMemory(one_time_config->image_retrival_info);
        MDM_CTRL_FreeMemory(one_time_config->toc_schema);
        if(NULL != one_time_config->db_retrival_info)
        {
            MDM_CTRL_FreeMemory(one_time_config->db_retrival_info->output_data);
        }
        MDM_CTRL_FreeMemory(one_time_config->db_retrival_info);
        memset(one_time_config, 0x00, sizeof(MDM_CHL_ONE_TIME_CONFIG_PARAM));
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_RandomNumberGenerator
 *****************************************************************************/
 /*!
 *  \brief         This function generate the Random number based on subscriber_id
 *
 *  \return         rand_time - Random number
 *
 *****************************************************************************/

static void MDM_CHL_RandomNumberGenerator(uint32_t *rand_time)
{
    uint32_t         subscriber_identity      = 0U;
    uint32_t         r_time      = 0U;

    MDM_DECLARE_FUNCTION("MDM_CHL_RandomNumberGenerator");

   subscriber_identity = MDM_CLIENT_Common_GetSubscriberIdentity();

   srand(subscriber_identity);
   r_time = (uint32_t)rand();
   MDM_LOG_INFO1(("rand_value:%u",r_time));

   r_time = (uint32_t)(r_time % (f_chl_config_param.cfg_info.index_config.random_server_reqtime));
   
   *rand_time = r_time;

   MDM_LOG_INFO1(("rand_time:%u random_server_reqtime: %u",*rand_time,f_chl_config_param.cfg_info.index_config.random_server_reqtime));

}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetRecordStatus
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
static MDM_INT_STATUS MDM_CHL_GetRecordStatus(
                                    void*                   toc_record_info,
                                    MDM_CM_RECORD_STATUS*   record_status,
                                    MDM_CM_SESSION_TYPE     session_type)
{
    MDM_IP_SERVICE_REF      triplet     = {0};
    MDM_INT_STATUS          status      = MDM_INT_STATUS_NOT_OK;
    MDM_DBE_BIND            bind_value[4];
    uint32_t                num_binds   = 4;
    DBE_BIND_INFO           bind_info;
    MDM_DBE_RETRIVAL_INFO   retrieve_info;
    MDM_CHL_TOC_SCHEMA      dbe_toc_data;
    MDM_CHL_TOC_SCHEMA*     toc_schema = NULL;
    uint8_t *               image_uri       = NULL;
    uint32_t                temp_record_status = (uint32_t)MDM_CM_RECORD_STATUS_UNDEF;
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL   *record = toc_record_info;
    uint32_t                image_mask =  API_MDM_ASSET_IMAGE_MASK_RESET;



    MDM_DECLARE_FUNCTION("MDM_CHL_GetRecordStatus");
    MDM_LOG_FN_ENTRY();

    do
    {
        if( (NULL == record_status) ||
            (NULL == toc_record_info))
        {
            MDM_LOG_ERROR(("Invalid input param"));
            break;
        }
        else if(MDM_CM_SESSION_TYPE_TOC == session_type)
        {
            record = toc_record_info;
            image_mask =  record->image_mask;
            status = MDM_Utils_GetServiceIdentifier(record->dvb_triplet,&triplet);
        }
        else if(MDM_CM_SESSION_TYPE_FG == session_type)
        {
            triplet = *((MDM_IP_SERVICE_REF *)toc_record_info);
            image_mask =  record->image_mask;
        }
        else if(MDM_CM_SESSION_TYPE_BG == session_type)
        {

            toc_schema = (MDM_CHL_TOC_SCHEMA *) ((MDM_DBE_RETRIVAL_INFO *)toc_record_info)->output_data;

            /* toc_schema can never be NULL  */
            triplet.onid = toc_schema->onid;
            triplet.tsid = toc_schema->tsid;
            triplet.sid = toc_schema->sid;
            triplet.image_mask = toc_schema->image_type;
            image_mask = toc_schema->image_type;

            MDM_LOG_INFO1(("Record ONID:%u TSID:%u SID:%u image_mask=%u ", triplet.onid, triplet.tsid, triplet.sid, image_mask));
        }
        else
        {
            MDM_LOG_ERROR(("invalid session type:%d", session_type));
            break;
        }

        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = triplet.onid;

        bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[1].value.integer = triplet.tsid;

        bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[2].value.integer = triplet.sid;

        bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[3].value.integer = image_mask;


        bind_info.num_binds = num_binds;
        bind_info.binds     = bind_value;

        /* bind image status flag key */
        if(MDM_INT_STATUS_OK != MDM_DBE_ExecBind(
                                            f_chl_config_param.toc_db_handle,
                                            &bind_info,
                                            (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET))
        {
            MDM_LOG_INFO1(("bind failed"));
            break;
        }

        /* memset the struct. */
        memset(&dbe_toc_data, 0x00, sizeof(MDM_CHL_TOC_SCHEMA));

        retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
        retrieve_info.output_data   = &dbe_toc_data;

        /* execute a qury to get record if it is present */
        if(MDM_INT_STATUS_OK != MDM_DBE_Execute(
                                         f_chl_config_param.dbe_handle,
                                         f_chl_config_param.toc_db_handle,
                                         (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET,
                                         &retrieve_info))
        {
            MDM_LOG_INFO1(("execute failed"));
            break;
        }

        status = MDM_INT_STATUS_OK;

        /* if any one of this is not zero, then record is present */
        if(dbe_toc_data.onid || dbe_toc_data.tsid || dbe_toc_data.sid)
        {
            MDM_LOG_INFO1(("Record is present in TOC"));

            if(MDM_CM_SESSION_TYPE_TOC == session_type)
            {
                status = MDM_Utils_DecodeSystemString(
                                        record->media_info[0].uri,
                                        &image_uri);

                if(MDM_INT_STATUS_OK != status)
                {
                    MDM_LOG_ERROR(("MDM uri decoding failed:status %d", status));
                    break;
                }
                else
                {
                    if(dbe_toc_data.activation_dateTime != record->activation_dateTime)
                    {
                        temp_record_status |= (uint32_t)MDM_CM_RECORD_STATUS_UPDATE;
                        MDM_LOG_INFO1(("data time changed Old:%u new:%u", dbe_toc_data.activation_dateTime, record->activation_dateTime));
                    }
                    else if(strcmp((char*)dbe_toc_data.download_url, (char*)image_uri))
                    {
                        temp_record_status |= (uint32_t)MDM_CM_RECORD_STATUS_UPDATE;
                        MDM_LOG_INFO1(("URL changed Old:%s new:%s", dbe_toc_data.download_url, image_uri));
                    }
                    else
                    {
                        temp_record_status |= (uint32_t)MDM_CM_RECORD_STATUS_NO_CHANGE;
                    }
                }
            }
            else if (MDM_CM_SESSION_TYPE_BG == session_type  )
            {
               temp_record_status |= (uint32_t)MDM_CM_RECORD_STATUS_NO_CHANGE;
               MDM_LOG_INFO1(("MDM_CM_SESSION_TYPE_BG and MDM_CM_RECORD_STATUS_NO_CHANGE temp_record_status = %u ", temp_record_status));
            }
            else
            {
                if(dbe_toc_data.asset_size)
                {
                   MDM_LOG_INFO1(("Image already downloaded"));
                   temp_record_status |= (uint32_t)MDM_CM_RECORD_STATUS_NO_CHANGE;
                }
                else
                {
                    MDM_LOG_INFO1(("Image not downloaded"));
                    temp_record_status |= (uint32_t)MDM_CM_RECORD_STATUS_UPDATE;
                }
            }
        }
        else
        {
            MDM_LOG_INFO1(("New Record ONID:%u TSID:%u SID:%u", triplet.onid, triplet.tsid, triplet.sid));
            temp_record_status |= (uint32_t)MDM_CM_RECORD_STATUS_NEW;
        }

        /* free the memory which is allocated in sql callback */
        MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
        dbe_toc_data.download_url = NULL;

        /* assign the result value */
        *record_status = (MDM_CM_RECORD_STATUS)temp_record_status;
    } while(false);

    MDM_CTRL_FreeMemory(image_uri);

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_IsInstanceMatched
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to check whether given param
 *                  is matached or not. Because CM will be maintaing void* for all
 *                  client info. so client is the only one can interpret the void*
 *                  so, CM client will compare both void* and tell to CM, whether param
 *                  is matched or not. based on this CM, will mark its internal structure
 *                  and does operartion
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
static uint8_t MDM_CHL_IsInstanceMatched(
                                MDM_CM_FILTER_PARAM*        user_given_param,
                                MDM_TOC_COLLECTION_DATA*    existing_toc_params)
{
    MDM_CHL_CLIENT_DATA*    client_data1 = NULL;
    MDM_CHL_CLIENT_DATA*    client_data2 = NULL;
    uint8_t                 param_matched = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_IsInstanceMatched");
    MDM_LOG_FN_ENTRY();

    client_data1    = user_given_param->client_data;
    client_data2    = existing_toc_params->client_data;

    /* if client data is null,then it must be CHL I way */
    if(NULL == client_data1)
    {
        /* we are going to have only one record for CHL I way.
         * so, we can return as matched */
        param_matched = true;
    }
    else if(client_data1->instance == client_data2->instance)
    {
        /* Channel logo II way can have multiple regions. so we have to
         * compare and tell param matched accordingly*/
        MDM_LOG_INFO1(("Param Matached Ins:%u", client_data2->instance));
        param_matched = true;
    }

    MDM_LOG_FN_EXIT(param_matched);
    return (param_matched);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetUrl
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
static uint8_t* MDM_CHL_GetUrl(
                        void*               hash_info,
                        MDM_CM_SESSION_TYPE session_type)
{
    uint8_t*                url             = NULL;
    MDM_CHL_TOC_SCHEMA*     toc_schema      = NULL;
    MDM_DBE_BIND            bind_value[4];
    MDM_IP_SERVICE_REF      ip_service_ref;
    DBE_BIND_INFO           bind_info;
    uint32_t                num_binds       = 4;
    MDM_DBE_RETRIVAL_INFO   retrieve_info;
    MDM_CHL_TOC_SCHEMA      dbe_toc_data = {0};

    MDM_DECLARE_FUNCTION("MDM_CHL_GetUrl");
    MDM_LOG_FN_ENTRY();

    if(NULL != hash_info)
    {
        if(MDM_CM_SESSION_TYPE_BG == session_type)
        {
            toc_schema = ((MDM_DBE_RETRIVAL_INFO* )hash_info)->output_data;
            url = toc_schema->download_url;
            MDM_LOG_INFO1(("URL:%x", url));
        }
        else if((MDM_CM_SESSION_TYPE_FG == session_type) &&
                (MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state))
        {
            ip_service_ref = *((MDM_IP_SERVICE_REF*)hash_info);

            MDM_LOG_INFO1(("ONID:%u TSID:%u SID:%u IMAGE_MASK:%u", ip_service_ref.onid, ip_service_ref.tsid, ip_service_ref.sid,ip_service_ref.image_mask));

            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = ip_service_ref.onid;

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = ip_service_ref.tsid;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = ip_service_ref.sid;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = ip_service_ref.image_mask;


            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            if(MDM_INT_STATUS_OK == MDM_DBE_ExecBind(
                                            f_chl_config_param.toc_db_handle,
                                            &bind_info,
                                            (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET))
            {
                retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                retrieve_info.output_data   = &dbe_toc_data;

                /* execute a qury to get particular record and from that extract url */
                if(MDM_INT_STATUS_OK == MDM_DBE_Execute(
                                                 f_chl_config_param.dbe_handle,
                                                 f_chl_config_param.toc_db_handle,
                                                 (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET,
                                                 &retrieve_info))
                {
                    /* url memory is freed inside CM */
                    url = dbe_toc_data.download_url;
                    MDM_LOG_INFO1(("URL:%x", dbe_toc_data.download_url));
                }
            }
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (url);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetFileSize
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to get fil size.Client should
 *                  interpret the void* and get ONID/TSID/SID. Based on this,
 *                  client will query sqlite and get record and return the size to
 *                  CM
 *
 *  \param[in]      hash_info    -> reference will hold triplet information
 *  \param[in]      session_type -> type of session as to TOC or BG image download.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static uint32_t MDM_CHL_GetFileSize(
                            void *toc_record_info, MDM_CM_SESSION_TYPE session_type)
{
    MDM_IP_SERVICE_REF          triplet;
    MDM_DBE_BIND                bind_value[4];
    uint32_t                    num_binds = 4;
    uint32_t                    asset_size = 0;
    DBE_BIND_INFO               bind_info;
    MDM_DBE_RETRIVAL_INFO       retrieve_info;
    MDM_CHL_TOC_SCHEMA          dbe_toc_data ={0};
    MDM_CHL_TOC_SCHEMA*         toc_data ={0};
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL   *record;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetFileSize");
    MDM_LOG_FN_ENTRY();


    if (MDM_CM_SESSION_TYPE_TOC == session_type)
    {
        record = toc_record_info;

        if( MDM_INT_STATUS_OK == MDM_Utils_GetServiceIdentifier(record->dvb_triplet,&triplet))
        {
            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = triplet.onid;

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = triplet.tsid;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = triplet.sid;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = record->image_mask;


            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            if(MDM_INT_STATUS_OK == MDM_DBE_ExecBind(
                                                f_chl_config_param.toc_db_handle,
                                                &bind_info,
                                                (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET))
            {
                retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                retrieve_info.output_data   = &dbe_toc_data;

                /* execute a qury to get particular record and from that extract asset_size */
                if(MDM_INT_STATUS_OK == MDM_DBE_Execute(
                                                 f_chl_config_param.dbe_handle,
                                                 f_chl_config_param.toc_db_handle,
                                                 (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET,
                                                 &retrieve_info))
                {
                    MDM_LOG_INFO1(("File Size:%u", dbe_toc_data.asset_size));
                }
            }
            /* free the memory which is allocated in sql callback */
            MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
            dbe_toc_data.download_url = NULL;
            asset_size = dbe_toc_data.asset_size;
        }
        else
        {
            MDM_LOG_ERROR(("Triplet decoding failed:status"));
        }
    }
    else if (MDM_CM_SESSION_TYPE_BG == session_type)
    {
        toc_data = ((MDM_DBE_RETRIVAL_INFO *)toc_record_info)->output_data;
        asset_size = toc_data->asset_size;
    }
    else
    {
         MDM_LOG_ERROR(("session type 0x%x", session_type));
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (asset_size);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetFileName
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
static uint8_t* MDM_CHL_GetFileName(
                            void                *hash_info,
                            MDM_CM_SESSION_TYPE session_type)
{
    uint8_t*            hash_key = NULL;
    MDM_CHL_TOC_SCHEMA* toc_schema;
    MDM_IP_SERVICE_REF  triplet = {0};
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL   *record = hash_info;
    MDM_DBE_BIND        bind_value[4];
    uint32_t            num_binds = 4;
    DBE_BIND_INFO       bind_info;
    MDM_CHL_TOC_SCHEMA  dbe_toc_data ={0};
    MDM_DBE_RETRIVAL_INFO   retrieve_info;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetFileName");
    MDM_LOG_FN_ENTRY();

    if(hash_info)
    {
        mdm_status = MDM_INT_STATUS_OK;

        memset(g_hash_string, 0x00, sizeof(g_hash_string));

        if(MDM_CM_SESSION_TYPE_BG == session_type)
        {
            toc_schema = ((MDM_DBE_RETRIVAL_INFO *)hash_info)->output_data;
            triplet.onid = toc_schema->onid;
            triplet.tsid = toc_schema->tsid;
            triplet.sid  = toc_schema->sid;
            triplet.image_mask  = toc_schema->image_type;
        }
        else if( (MDM_CM_SESSION_TYPE_FG == session_type) &&
                 (MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state))
        {
            triplet = *((MDM_IP_SERVICE_REF *)hash_info);
        }
        else if(MDM_CM_SESSION_TYPE_TOC == session_type)
        {
            mdm_status = MDM_Utils_GetServiceIdentifier(record->dvb_triplet,&triplet);
            triplet.image_mask = record->image_mask;

            if(mdm_status != MDM_INT_STATUS_OK)
            {
                MDM_LOG_ERROR(("MDM triplet decoding failed:status %d", mdm_status));
            }
        }
        else
        {
            MDM_LOG_ERROR(("Invalid session type:%u", session_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;

            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = triplet.onid;

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = triplet.tsid;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = triplet.sid;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = triplet.image_mask;

            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            if(MDM_INT_STATUS_OK == MDM_DBE_ExecBind(
                                            f_chl_config_param.toc_db_handle,
                                            &bind_info,
                                            (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET))
            {
                /* memset the struct. */
                memset(&dbe_toc_data, 0x00, sizeof(MDM_CHL_TOC_SCHEMA));

                retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                retrieve_info.output_data   = &dbe_toc_data;

                /* execute a qury to get record if it is present */
                if(MDM_INT_STATUS_OK == MDM_DBE_Execute(
                                                f_chl_config_param.dbe_handle,
                                                f_chl_config_param.toc_db_handle,
                                                (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET,
                                                &retrieve_info))
                {
                    mdm_status = MDM_INT_STATUS_OK;
                    if(MDM_CHL_TYPE_II_WAY == f_chl_config_param.chl_type)
                    {
                        sprintf((char *)g_hash_string, "%08X", dbe_toc_data.row_id);
                        hash_key = g_hash_string;
                    }
                    else if( (MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type) &&
                             (dbe_toc_data.download_url))
                    {
                        /* channel logo one way urls will be like below in XML
                         * file://MDMCL/xxx.png. But CM is common for TNL,CHL I & II way.
                         * if we give the same url which is present in XML, then CM also
                         * will does one more strcpy. finally url look like
                         * file://MDMCL\file://MDMCL/1.jpg. It will lead more pbm.
                         * so, Here we are truncating to give only image name instead entire URL */
                        sprintf((char *)g_hash_string, "%s", strlen("file://MDMCL/") + dbe_toc_data.download_url);
                        hash_key = g_hash_string;
                    }
                    else
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                        hash_key = NULL;
                    }
                }

                /* free the memory which is allocated in sql callback */
                MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                dbe_toc_data.download_url = NULL;
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (hash_key);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_UpdateFileInfo
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to mark toc record based on
 *                  given params.let say, image donwloaded by CM, then this api
 *                  will be called by CM to update the image size,and download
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
static MDM_INT_STATUS MDM_CHL_UpdateFileInfo(
                                    void*                       toc_record_info,
                                    uint32_t                    image_size,
                                    MDM_IMAGE_DOWNLOAD_STATUS   image_status,
                                    MDM_CM_SESSION_TYPE         session_type)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_OK;
    DBE_BIND_INFO   bind_info;
    MDM_DBE_BIND*   bind_value      = NULL;
    uint32_t        num_bind        = 6;
    uint16_t        query_statement = (uint16_t)MDM_DB_UPDATE_RECORD;
    MDM_IP_SERVICE_REF  triplet = {0};
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL   *record = toc_record_info;
    uint8_t *               image_uri       = NULL;
    MDM_CHL_TOC_SCHEMA*     toc_schema      = NULL;
    uint32_t                line_changes = 0U;

    MDM_DECLARE_FUNCTION("MDM_CHL_UpdateFileInfo");
    MDM_LOG_FN_ENTRY();

    if(NULL == toc_record_info)
    {
        MDM_LOG_ERROR(("invalid input"));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    else if(MDM_CM_SESSION_TYPE_TOC == session_type)
    {
        mdm_status = MDM_Utils_GetServiceIdentifier(record->dvb_triplet,&triplet);
        triplet.image_mask = record->image_mask;

        if(mdm_status != MDM_INT_STATUS_OK)
        {
            MDM_LOG_ERROR(("MDM triplet decoding failed:status %d",mdm_status));
        }
    }
    else if(MDM_CM_SESSION_TYPE_BG == session_type)
    {
        toc_schema = ((MDM_DBE_RETRIVAL_INFO *)toc_record_info)->output_data;
        triplet.onid = toc_schema->onid;
        triplet.tsid = toc_schema->tsid;
        triplet.sid = toc_schema->sid;
        triplet.image_mask = toc_schema->image_type;
        image_uri = toc_schema->download_url;
        MDM_LOG_INFO1(("Record ONID:%u TSID:%u SID:%u image_mask=%u image_uri=%s ", triplet.onid, triplet.tsid, triplet.sid, triplet.image_mask, image_uri));

    }
    else if(MDM_CM_SESSION_TYPE_FG == session_type)
    {
        triplet = *((MDM_IP_SERVICE_REF *)toc_record_info);
    }
    else
    {
        MDM_LOG_INFO1(("Invalid marking type:%u",session_type));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                                    sizeof(MDM_DBE_BIND) * num_bind,
                                    (void**)&bind_value);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = image_size;

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = (uint32_t)image_status;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = triplet.onid;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = triplet.tsid;

            bind_value[4].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[4].value.integer = triplet.sid;

            bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[5].value.integer = triplet.image_mask;

            bind_info.num_binds = num_bind;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            mdm_status = MDM_DBE_ExecBind(
                                    f_chl_config_param.toc_db_handle,
                                    &bind_info,
                                    query_statement);

            /* free the allocated memory for bind */
            MDM_CTRL_FreeMemory(bind_value);
            bind_value = NULL;

            if(MDM_INT_STATUS_OK == mdm_status)
            {
                /* execute a qury to update asset_size and image downloaded status */
                mdm_status = MDM_DBE_Execute(
                                     f_chl_config_param.dbe_handle,
                                     f_chl_config_param.toc_db_handle,
                                     query_statement,
                                     NULL);
            }

            if(MDM_CM_SESSION_TYPE_BG == session_type)
            {
               MDM_LOG_INFO1(("inside MDM_CM_SESSION_TYPE_BG... "));


               MDM_DBE_GetChangedLinecountExecute(
                                            f_chl_config_param.toc_db_handle,
                                            query_statement,
                                            &line_changes);
               MDM_LOG_INFO1(("Executed MDM_DBE_GetChangedLinecountExecute and line_changes value = %u ", (line_changes)));


               /* If Failed to Update the Status of the Record, then delete the Row to avoid the repeated Query Issue */
               if(!line_changes)
               {
                  MDM_LOG_INFO1(("Invoking MDM_CHL_DeleteNonUpdatableRecord for image_uri= %s ", image_uri));


       		      /* delete the record based on URL...Do not concern about Return value */
                  MDM_CHL_DeleteNonUpdatableRecord (toc_record_info,image_uri);
                  mdm_status = MDM_INT_STATUS_NON_UPDATABLE_RECORD_DELETED;
               }
            }
        }
        else
        {
            MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_DBE_BIND) * num_bind));
        }
    }
    else
    {
        MDM_LOG_FATAL(("malloc failed size:%u",
                        sizeof(MDM_DBE_BIND) * num_bind));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_FreeData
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
static MDM_INT_STATUS  MDM_CHL_FreeData(
                                void *                  free_data,
                                MDM_CM_FREE_DATA_TYPE   free_data_type)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CHL_TOC_SCHEMA *        toc_schema;
    MDM_DBE_RETRIVAL_INFO *     retrival_info;
    MDM_TOC_COLLECTION_DATA *   toc_collection_data;
    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ * chl2_src_data;

    MDM_DECLARE_FUNCTION("MDM_CHL_FreeData");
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
        else if(MDM_CM_FREE_DATA_TYPE_CLIENT_DATA == free_data_type)
        {
            toc_collection_data = free_data;

            /* channel logo one way. because for one way client data is set as NULL by client */
            if(NULL == toc_collection_data->client_data)
            {
                /* free the source data for CHL I way */
                MDM_CTRL_FreeMemory(toc_collection_data->source_data);
                toc_collection_data->source_data = NULL;
                mdm_status = MDM_INT_STATUS_OK;
            }
            else
            {
                /* free the client data for CHL II way */
                MDM_CTRL_FreeMemory(toc_collection_data->client_data);
                toc_collection_data->client_data = NULL;

                chl2_src_data = toc_collection_data->source_data;
                if(chl2_src_data)
                {
                    if( (MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO == chl2_src_data->asset_info_request_type) &&
                        (NULL != chl2_src_data->info.svc_list_data))
                    {
                        MDM_LOG_INFO1(("client data free"));
                        MDM_CTRL_FreeMemory(chl2_src_data->info.svc_list_data);
                        chl2_src_data->info.svc_list_data = NULL;
                        MDM_CTRL_FreeMemory(chl2_src_data);
                        chl2_src_data = NULL;
                        toc_collection_data->source_data = NULL;
                        mdm_status = MDM_INT_STATUS_OK;
                    }
                    else
                    {
                        MDM_LOG_ERROR(("Invalid request type:%u", chl2_src_data->asset_info_request_type));
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("NULL pointer passed to free"));
                }
            }
        }
        else if(MDM_CM_FREE_DATA_TYPE_FG_URL == free_data_type)
        {
            MDM_CTRL_FreeMemory(free_data);
            free_data = NULL;
        }
        else
        {
            MDM_LOG_INFO1(("Invalid free type passed:%u", free_data_type));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_MarkForDelete
 *****************************************************************************/
 /*!
 *  \brief          CM will call this api to mark all the record as REMOVED before
 *                  going to update. Because some time there could be record
 *                  removal from server side and to identify that,CM will mark
 *                  all the records and those status will be reset as DOWNLOADED/NOT DOWNLOADED
 *                  based on image size.
 *
 *  \param[in]      client_data     -> this will hold the instance
 *  \param[in]      toc_mark_status -> It is image status like DOWNLOADED/NOT DOWNLOADED
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_MarkForDelete(
                                    MDM_CHL_CLIENT_DATA*    client_data,
                                    MDM_CM_MARK_RECORD      toc_mark_status)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO   bind_info;
    MDM_DBE_BIND    bind_value[2];
    uint32_t        num_bind        = 2;
    uint16_t        query_statement = (uint16_t)MDM_DB_SET_STATUS_FLAG;
    uint16_t        image_dl_status = (uint16_t)MDM_IMAGE_STATUS_REMOVED;

    MDM_DECLARE_FUNCTION("MDM_CHL_MarkForDelete");
    MDM_LOG_FN_ENTRY();

    /* incase CM wants to remove the REMOVE status from all records, then load the proper
     * query statement and value which we have reset in toc record */
    if(MDM_CM_RESET_REMOVE == toc_mark_status)
    {
        query_statement = (uint16_t)MDM_DB_RESET_STATUS_FLAG;
        image_dl_status = ~image_dl_status;
    }

    bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
    bind_value[0].value.integer = image_dl_status;
    bind_value[1].type          = MDM_BIND_TYPE_INTEGER;

    /* this client_data will be valid incase of channel logo II way only.
     * so by default mark instance as zero and this instance will be updated
     * with valida value incase of channel logo II way */
    if(client_data)
    {
        /*lint -save -e571 */
        bind_value[1].value.integer = (uint32_t)(client_data->instance);
        /*lint -restore */
    }
    else
    {
        bind_value[1].value.integer = 0;
    }

    bind_info.num_binds = num_bind;
    bind_info.binds     = bind_value;

    /* bind image status flag key */
    mdm_status = MDM_DBE_ExecBind(
                            f_chl_config_param.toc_db_handle,
                            &bind_info,
                            query_statement);

    if(MDM_INT_STATUS_OK == mdm_status)
    {   /* execute a qury to mark all records as removed */
       mdm_status = MDM_DBE_Execute(
                             f_chl_config_param.dbe_handle,
                             f_chl_config_param.toc_db_handle,
                             query_statement,
                             NULL);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_AddRecord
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
static MDM_INT_STATUS  MDM_CHL_AddRecord(
                                    void * toc_record_info,
                                    void * client_data)
{
    MDM_INT_STATUS      mdm_status      = MDM_INT_STATUS_NOT_OK;
    DBE_BIND_INFO       bind_info;
    MDM_DBE_BIND*       bind_value      = NULL;
    uint32_t            num_bind        = 10;
    uint16_t            query_statement = (uint16_t)MDM_DB_INSERT;
    uint8_t *           image_uri       = NULL;
    MDM_IP_SERVICE_REF  triplet;
    MDM_CHL_CLIENT_DATA* chl_client_data = client_data;
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL   *record = toc_record_info;

    MDM_DECLARE_FUNCTION("MDM_CHL_AddRecord");
    MDM_LOG_FN_ENTRY();


    if(NULL == toc_record_info)
    {
        MDM_LOG_ERROR(("Invalid input client_data:0x%X toc:0x%X",
                                    chl_client_data, toc_record_info ));
    }
    else if(MDM_INT_STATUS_OK != MDM_Utils_DecodeSystemString(
                                                        record->media_info[0].uri,
                                                        &image_uri))
    {
        MDM_LOG_ERROR(("MDM uri decoding failed:status %d",mdm_status));
    }
    else if(MDM_INT_STATUS_OK != MDM_Utils_GetServiceIdentifier(
                                                    record->dvb_triplet,
                                                    &triplet))
    {
        MDM_LOG_ERROR(("MDM triplet decoding failed:status %d",mdm_status));
    }
    else if(MDM_INT_STATUS_OK ==  MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_DBE_BIND) * num_bind,
                                            (void**)&bind_value))
    {
        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = triplet.onid;

        bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[1].value.integer = triplet.tsid;

        bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[2].value.integer = triplet.sid;

        bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[3].value.integer = record->image_mask;

        bind_value[4].type          = MDM_BIND_TYPE_STRING;
        bind_value[4].value.string  = (char*)image_uri;
        bind_value[4].length        = strlen((char*)image_uri);

        bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[5].value.integer = 0U;

        bind_value[6].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[6].value.integer = (uint32_t)MDM_IMAGE_STATUS_NOT_DOWNLOADED;

        bind_value[7].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[7].value.integer = (uint32_t)record->activation_dateTime;

        bind_value[8].type          = MDM_BIND_TYPE_INTEGER;

        if(NULL != chl_client_data)
        {
            /*lint -save -e571 */
            /* This  must be channel logo II way and extract valid instance from client data */
            bind_value[8].value.integer = (uint32_t)chl_client_data->instance;
            /*lint -restore */
        }
        else
        {
            /* This  must be channel logo I way and we dont require instance and so mark it 0 */
            bind_value[8].value.integer = 0U;
            /* For the channel logo one way, all images will be there as a part of software.
             * so, image downloading is not at all required. henceforth, we are makring
             * image download status as downloaded here .But we have to form the toc by parsing
             * xml content. This xml also will be there as a part of softeare */
            bind_value[6].value.integer = (uint32_t)MDM_IMAGE_STATUS_DOWNLOADED;
        }

        bind_value[9].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[9].value.integer = f_chl_config_param.row_unique_val;

        MDM_LOG_INFO1(("Add unique row:%u", f_chl_config_param.row_unique_val));

        /* increment unique row id */
        ++f_chl_config_param.row_unique_val;

        bind_info.num_binds = num_bind;
        bind_info.binds     = bind_value;

        /* bind image status flag key */
        mdm_status = MDM_DBE_ExecBind(
                                f_chl_config_param.toc_db_handle,
                                &bind_info,
                                query_statement);

        /* free the allocated memory for bind */
        MDM_CTRL_FreeMemory(bind_value);
        bind_value = NULL;

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            /* execute a qury to insert record into toc */
            mdm_status = MDM_DBE_Execute(
                                     f_chl_config_param.dbe_handle,
                                     f_chl_config_param.toc_db_handle,
                                     query_statement,
                                     NULL);
        }
    }
    else
    {
        MDM_LOG_FATAL(("malloc failed size:%u",
                        sizeof(MDM_DBE_BIND) * num_bind));
    }

    MDM_CTRL_FreeMemory(image_uri);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_UpdateRecordIndexFile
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
static MDM_INT_STATUS  MDM_CHL_UpdateRecordIndexFile(
                                    void*               toc_record_info,
                                    MDM_CM_SESSION_TYPE session_type)
{
    MDM_INT_STATUS      mdm_status      = MDM_INT_STATUS_NOT_OK;
    DBE_BIND_INFO       bind_info;
    MDM_DBE_BIND*       bind_value      = NULL;
    uint32_t            num_bind        = 9;
    uint16_t            query_statement = (uint16_t)MDM_DB_UPDATE_STATUS_FLAG_BY_HASH;
    uint8_t *           image_uri       = NULL;
    MDM_IP_SERVICE_REF  triplet;
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL   *record = toc_record_info;
    uint32_t            line_changes = 0U;

    MDM_DECLARE_FUNCTION("MDM_CHL_UpdateRecordIndexFile");
    MDM_LOG_FN_ENTRY();

    if( (NULL == toc_record_info) ||
        (MDM_CM_SESSION_TYPE_TOC != session_type))
    {
        MDM_LOG_ERROR(("Invalid input session_type:u", session_type));
    }
    else if(MDM_INT_STATUS_OK != MDM_Utils_DecodeSystemString(
                                                        record->media_info[0].uri,
                                                        &image_uri))
    {
        MDM_LOG_ERROR(("MDM uri decoding failed:status %d",mdm_status));
    }
    else if(MDM_INT_STATUS_OK != MDM_Utils_GetServiceIdentifier(
                                                    record->dvb_triplet,
                                                    &triplet))
    {
        MDM_LOG_ERROR(("MDM triplet decoding failed:status %d",mdm_status));
    }
    else if(MDM_INT_STATUS_OK ==  MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_DBE_BIND) * num_bind,
                                            (void**)&bind_value))
    {

        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = 0;/* update asset size as 0 because of url change */

        bind_value[1].type          = MDM_BIND_TYPE_INTEGER;

        if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
        {
            /* For the channel logo one way, all images will be there as a part of software.
             * so, image downloading is not at all required. henceforth, we are makring
             * image download status as downloaded here .But we have to form the toc by parsing
             * xml content. This xml also will be there as a part of softeare */
            bind_value[1].value.integer = (uint32_t)MDM_IMAGE_STATUS_DOWNLOADED;
        }
        else
        {
            bind_value[1].value.integer = (uint32_t)MDM_IMAGE_STATUS_NOT_DOWNLOADED;
        }

        bind_value[2].type          = MDM_BIND_TYPE_STRING;
        bind_value[2].value.string  = (char*)image_uri;
        bind_value[2].length        = strlen((char*)image_uri);

        bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[3].value.integer = record->activation_dateTime;

        /* we have logo for service 'X' and its row id 'n'. whenever application ask url for service 'X',
         * MDM will be giving hdd://MDMCL/n. and this url will be given to Graphics driver and image will
         * be opend via ofs and cached in graphics memory. whenever logo got changed for the same service 'X'
         * again mdm will be giving hdd://MDMCL/n. In this case, graphics will not go to ofs to retrieve new
         * image. because the same url image is already cached in graphics cache with decoded. In this case,
         * graphics will be showing old image. To avaoid this case, MDM is increasing row id and this will
         * be considered as new image in graphics as MDM changed row id. in this case graphics will get url
         *  hdd://MDMCL/n1 from MDM and it will show new image via ofs */
        bind_value[4].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[4].value.integer = f_chl_config_param.row_unique_val++;

        bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[5].value.integer = triplet.onid;

        bind_value[6].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[6].value.integer = triplet.tsid;

        bind_value[7].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[7].value.integer = triplet.sid;

        bind_value[8].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[8].value.integer = record->image_mask;

        bind_info.num_binds = num_bind;
        bind_info.binds     = bind_value;

        /* bind image status flag key */
        mdm_status = MDM_DBE_ExecBind(
                                    f_chl_config_param.toc_db_handle,
                                    &bind_info,
                                    query_statement);

        /* free the allocated memory for bind */
        MDM_CTRL_FreeMemory(bind_value);
        bind_value = NULL;

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            /* execute a qury to update new url and asset size */
            mdm_status = MDM_DBE_Execute(
                                     f_chl_config_param.dbe_handle,
                                     f_chl_config_param.toc_db_handle,
                                     query_statement,
                                     NULL);
        }

        if(MDM_CM_SESSION_TYPE_BG == session_type)
        {


           MDM_DBE_GetChangedLinecountExecute(
                                            f_chl_config_param.toc_db_handle,
                                            query_statement,
                                            &line_changes);
           MDM_LOG_INFO1(("Executed MDM_DBE_GetChangedLinecountExecute and line_changes value = %u ", (line_changes)));



           /* If Failed to Update the Status of the Record, then delete the Row to avoid the repeated Query Issue */
            if(!line_changes)
            {
            	/* delete the record based on URL */
               MDM_LOG_INFO1(("Invoking MDM_CHL_DeleteNonUpdatableRecord for image_uri= %s ", image_uri));

                /* delete the record based on URL...Do not concern about Return value */
               MDM_CHL_DeleteNonUpdatableRecord (toc_record_info,image_uri);
            }
         }
    }
    else
    {
        MDM_LOG_FATAL(("malloc failed size:%u",
                        sizeof(MDM_DBE_BIND) * num_bind));
    }

    MDM_CTRL_FreeMemory(image_uri);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_UpdateCfgFile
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
static MDM_INT_STATUS  MDM_CHL_UpdateCfgFile(
                                        MDM_CHL_CFG_SCHEMA *cfg_schema,
                                        uint32_t            no_of_schema,
                                        MDM_CM_ACTION_TYPE  update_type)
{
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO       bind_info;
    MDM_DBE_BIND*       bind_value  = NULL;
    uint32_t            num_bind    = 9;
    uint32_t            loop_index  = 0U;
    uint16_t            query_statement;

    MDM_DECLARE_FUNCTION("MDM_CHL_UpdateCfgFile");
    MDM_LOG_FN_ENTRY();

    if(MDM_CM_ACTION_TYPE_ADD == update_type)
    {
        mdm_status = MDM_CTRL_AllocateMemory(
                                sizeof(MDM_DBE_BIND) * num_bind,
                                (void**)&bind_value);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = cfg_schema->schema_version;

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = cfg_schema->region_id;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = cfg_schema->onid;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = cfg_schema->tsid;

            bind_value[4].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[4].value.integer = cfg_schema->sid;

            bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[5].value.integer = (uint32_t)cfg_schema->instance;

            bind_value[6].type          = MDM_BIND_TYPE_STRING;
            bind_value[6].value.string  = (char*)cfg_schema->mime_type;
            bind_value[6].length        = strlen((char*)cfg_schema->mime_type);

            bind_value[7].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[7].value.integer = cfg_schema->download_status;

            bind_value[8].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[8].value.integer = f_chl_config_param.xml_details.xml_version;

            bind_info.num_binds = num_bind;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            mdm_status = MDM_DBE_ExecBind(
                                    f_chl_config_param.cfg_db_handle,
                                    &bind_info,
                                    (uint16_t)MDM_DB_CFG_INSERT);

            /* free the allocated memory for bind */
            MDM_CTRL_FreeMemory(bind_value);

            if( MDM_INT_STATUS_OK == mdm_status)
            {
                /* execute a qury to add new record into cfg */
                mdm_status = MDM_DBE_Execute(
                                         f_chl_config_param.dbe_handle,
                                         f_chl_config_param.cfg_db_handle,
                                         (uint16_t)MDM_DB_CFG_INSERT,
                                         NULL);
            }
        }
        else
        {
            MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_DBE_BIND) * num_bind));
        }
    }
    else if(MDM_CM_ACTION_TYPE_UPDATE == update_type)
    {
        /* update the collection status into cfg. application may required
           collection status for fast navigation */

        num_bind = 2;

        if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
        {
            query_statement = (uint16_t)MDM_DB_CFG_UPDATE_STATUS;
        }
        else
        {
            query_statement = (uint16_t)MDM_DB_CFG_UPDATE_BY_INSTANCE;
        }

        mdm_status = MDM_CTRL_AllocateMemory(
                                  sizeof(MDM_DBE_BIND) * num_bind,
                                  (void**)&bind_value);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = 1; /* mark collection status as true */

            bind_info.num_binds         = num_bind;
            bind_info.binds             = bind_value;

            for(loop_index = 0U; loop_index < no_of_schema; ++loop_index)
            {
                if(MDM_CHL_TYPE_II_WAY == f_chl_config_param.chl_type)
                {
                    bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
                    bind_value[1].value.integer = (uint32_t)cfg_schema[loop_index].instance;
                }
                else if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
                {
                    bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
                    bind_value[1].value.integer = f_chl_config_param.xml_details.xml_version;
                }
                else
                {
                    MDM_LOG_ERROR(("Invalid chl type pased:%u", f_chl_config_param.chl_type));
                    break;
                }

                /* bind image status flag key */
                if( MDM_INT_STATUS_OK != MDM_DBE_ExecBind(
                                                    f_chl_config_param.cfg_db_handle,
                                                    &bind_info,
                                                    query_statement))
                {
                    MDM_LOG_ERROR(("bind failed"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }
                if( MDM_INT_STATUS_OK != MDM_DBE_Execute(
                                                 f_chl_config_param.dbe_handle,
                                                 f_chl_config_param.cfg_db_handle,
                                                 query_statement,
                                                 NULL))
                {
                    MDM_LOG_ERROR(("bind failed"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }
            }
            /* free the allocated memory for bind */
            MDM_CTRL_FreeMemory(bind_value);
        }
        else
        {
            MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_DBE_BIND) * num_bind));
        }
    }
    else if(MDM_CM_ACTION_TYPE_REMOVE == update_type)
    {
        mdm_status = MDM_INT_STATUS_OK;
        if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
        {
            /* incase of I way, we will have only one record. so we can delete those record
             * with out doing bind */
            query_statement = (uint16_t)MDM_DB_CFG_DELETE;
            num_bind        = 0U;
        }
        else
        {
            /* remove particular record from cfg using instance incase of CHL II WAY */
            num_bind        = 1;
            query_statement = (uint16_t)MDM_DB_CFG_DELETE_BY_INSTANCE;
        }

        if(num_bind)
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                  sizeof(MDM_DBE_BIND) * num_bind,
                                  (void**)&bind_value);

            if(MDM_INT_STATUS_OK == mdm_status)
            {
                bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
                bind_value[0].value.integer = (uint32_t)cfg_schema->instance;

                bind_info.num_binds         = num_bind;
                bind_info.binds             = bind_value;

                /* bind image status flag key */
                mdm_status = MDM_DBE_ExecBind(
                                        f_chl_config_param.cfg_db_handle,
                                        &bind_info,
                                        query_statement);

                /* free the allocated memory for bind */
                MDM_CTRL_FreeMemory(bind_value);
            }
            else
            {
                MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_DBE_BIND) * num_bind));
            }
        }
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            /* execute a query to delete record */
            mdm_status = MDM_DBE_Execute(
                                     f_chl_config_param.dbe_handle,
                                     f_chl_config_param.cfg_db_handle,
                                     query_statement,
                                     NULL);
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_OpenDBFiles
 *****************************************************************************/
 /*!
 *  \brief          This api used to init Channel logo. During this api call,
 *                  it will register handle from db and using that handle it
 *                  will create TOC/CFG database
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_CHL_OpenDBFiles(void)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_NOT_OK;
    uint8_t         toc_file_name[MDM_CHL_MAX_TOC_FILE_NAME_LENGTH
                                        + MDM_OFS_TAG_LENGTH] = {0};
    uint8_t         cfg_file_name[MDM_CHL_MAX_TOC_FILE_NAME_LENGTH
                                        + MDM_OFS_TAG_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_CHL_OpenDBFiles");
    MDM_LOG_FN_ENTRY();

    /*lint -save -e718 -e746 -e737 */
    /* incase of ffs, open db file in bfs */
    if( 0U == strcasecmp(f_chl_config_param.cfg_info.common.toc_storage_type,"ffs"))
    {
        sprintf((char *)toc_file_name, "%s%s", f_chl_config_param.cfg_info.common.db_path, MDM_CHL_BFS_TOC_FILE);
        sprintf((char *)cfg_file_name, "%s%s", f_chl_config_param.cfg_info.common.db_path, MDM_CHL_BFS_CONFIG_FILE);
    }
    else
    {
        sprintf(
            (char *)toc_file_name,
            "ofs://%s://%s%s%s",
            f_chl_config_param.cfg_info.common.toc_storage_type,
            MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
            MDM_TOC_DB_FILE_NAME);

        sprintf(
            (char *)cfg_file_name,
            "ofs://%s://%s%s%s",
            f_chl_config_param.cfg_info.common.toc_storage_type,
            MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
            MDM_CFG_DB_FILE_NAME);
    }/*lint -restore */

    if((NULL == f_chl_config_param.dbe_handle) &&
        ( MDM_INT_STATUS_OK != MDM_DBE_Register(
                                    MDM_DBE_CLIENT_TYPE_CHL,
                                    &f_chl_config_param.dbe_handle)))
    {
        MDM_LOG_FATAL(("chl DB registration failed"));
    }
    else if( MDM_INT_STATUS_OK != MDM_DBE_OpenDB(
                                        f_chl_config_param.dbe_handle,
                                        (uint8_t*)toc_file_name,
                                        MDM_DBE_FILE_TYPE_TOC,
                                        &f_chl_config_param.toc_db_handle))
    {
        MDM_LOG_FATAL(("toc DB open failed dbe_hndl:%u f_name:%s db_hndl:%x",
                                        f_chl_config_param.dbe_handle,
                                        toc_file_name,
                                        f_chl_config_param.toc_db_handle));
    }
    else if( MDM_INT_STATUS_OK != MDM_DBE_OpenDB(
                                        f_chl_config_param.dbe_handle,
                                        (uint8_t*)cfg_file_name,
                                        MDM_DBE_FILE_TYPE_CFG,
                                        &f_chl_config_param.cfg_db_handle))
    {
        MDM_LOG_FATAL(("CFG DB open failed dbe_hndl:%u f_name:%s db_hndl:%x",
                                        f_chl_config_param.dbe_handle,
                                        cfg_file_name,
                                        f_chl_config_param.cfg_db_handle));
    }
    else
    {
        status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_BGCacheCompleteHandler
 *****************************************************************************/
 /*!
 *  \brief          This api will be called once all image collection over by CM.
 *                  It will check, whether 50% images are downloaded or not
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
static MDM_INT_STATUS  MDM_CHL_BGCacheCompleteHandler(
                                    MDM_CM_IMG_DL_COMPLETED* payload)
{
    MDM_INT_STATUS              mdm_status      = MDM_INT_STATUS_OK;
    MDM_CHL_ALARM*              alarm_handle    = NULL;
    MDM_TIMER_EVENTS            timer_events    = MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
    uint32_t                    timeout         =  f_chl_config_param.cfg_info.index_config.index_monitor_timeout;
    MDM_CHL_CFG_SCHEMA*         cfg_schema      = NULL;
    uint32_t                    no_of_schemas   = 0U;
    uint32_t                    loop_index;
    uint32_t                    max_toc_file_size = 0U;
    uint32_t                    max_cfg_file_size = 0U;
    char                        tmp_db_file_name[MDM_CHL_MAX_STROAGE_FILE_LENGTH] = {0};
    char                        storage_file_name[MDM_CHL_MAX_STROAGE_FILE_LENGTH] = {0};


    MDM_DECLARE_FUNCTION("MDM_CHL_BGCacheCompleteHandler");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Total Rows:%u Completed_Rows:%u",
                                    payload->total_image_cnt,
                                    payload->downloaded_image_cnt));

    /* Check for percentage calculation with mdm.cfg value */
    if( ( (payload->total_image_cnt *
                f_chl_config_param.cfg_info.index_config.retry_percentage_value) / 100) > payload->downloaded_image_cnt)
    {
        MDM_LOG_INFO1(("Morethan %d percentage Asset Failed to Download",
                            f_chl_config_param.cfg_info.index_config.retry_percentage_value));

        /* set a timer for retry after some time */
        if(f_chl_config_param.image_retry_cnt)
        {
            --f_chl_config_param.image_retry_cnt;

            timeout         = f_chl_config_param.cfg_info.index_config.index_error_timeout;
            timer_events    = MDM_TIMER_EVENTS_RETRY_IMAGES;

            MDM_LOG_INFO1(("Img Retry started"));
        }
        else
        {
            /* retry is over & set timer for monitor */
            MDM_LOG_INFO1(("Retry is Over"));
        }
    }

    f_chl_config_param.collection_status = true;
    f_chl_config_param.is_update_timer   = false;

    /* call this api to update the collection status info into cfg.db */
    if(MDM_TIMER_EVENTS_CHECK_FOR_UPDATES == timer_events)
    {
        /* re-initialize retry count */
        f_chl_config_param.image_retry_cnt = f_chl_config_param.cfg_info.common.max_num_of_retry;

        MDM_CHL_ReadConfigDB(&cfg_schema, &no_of_schemas);

        mdm_status = MDM_CHL_UpdateCfgFile(
                                        cfg_schema,
                                        no_of_schemas,
                                        MDM_CM_ACTION_TYPE_UPDATE);

        for(loop_index = 0U; loop_index < no_of_schemas; ++loop_index)
        {
            /* free the memory which has allocated for mime type in sql callback */
            if(NULL != cfg_schema[loop_index].mime_type)
            {
                MDM_CTRL_FreeMemory(cfg_schema[loop_index].mime_type);
                cfg_schema[loop_index].mime_type = NULL;
            }
        }
        if(NULL != cfg_schema)
        {
            MDM_CTRL_FreeMemory(cfg_schema);
            cfg_schema = NULL;
        }

        /*lint -save -e718 -e746 -e737 */
        /* incase of hdd, we dont have any restriction to create a file.
         * But incase of FFS, we should say destination file size while
         * creating file itself */
        if( 0U == strcasecmp(f_chl_config_param.cfg_info.common.toc_storage_type,"ffs"))
        {
            /* close all database before copying into storage */
            MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);
            MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);

            f_chl_config_param.toc_db_handle = NULL;
            f_chl_config_param.cfg_db_handle = NULL;

            sprintf((char *)tmp_db_file_name, "%s%s%s",
                        f_chl_config_param.cfg_info.common.file_scheme,
                        f_chl_config_param.cfg_info.common.db_path,
                        MDM_CHL_BFS_TOC_FILE);
            sprintf(storage_file_name,"%s://%s%s%s",
                        f_chl_config_param.cfg_info.common.toc_storage_type,
                        MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                        MDM_TOC_DB_FILE_NAME);

            max_toc_file_size = MDM_CHL_MAX_TOC_SIZE_IN_STORAGE;
            max_cfg_file_size = MDM_CHL_MAX_CFG_SIZE_IN_STORAGE;

            /* copy bfs toc to storage */
            MDM_Utils_CopyFile(tmp_db_file_name, storage_file_name, max_toc_file_size);

            sprintf((char *)tmp_db_file_name, "%s%s%s",
                        f_chl_config_param.cfg_info.common.file_scheme,
                        f_chl_config_param.cfg_info.common.db_path, 
                        MDM_CHL_BFS_CONFIG_FILE);
            sprintf(storage_file_name,"%s://%s%s%s",
                        f_chl_config_param.cfg_info.common.toc_storage_type,
                        MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                        MDM_CFG_DB_FILE_NAME);

            /* copy bfs cfg to storage */
            MDM_Utils_CopyFile(tmp_db_file_name, storage_file_name, max_cfg_file_size);

            /* open the db file for further operation */
            MDM_CHL_OpenDBFiles( );
        } /*lint -restore */

        if(f_chl_config_param.is_storage_hdd)
        {
            MDM_LOG_INFO1(("spin down requested"));
            /* Once the caching activity is completed, request HDD for Spin down */
            MDM_SE_ChangeStorageStatus(MDM_CHL_STORAGE_SPIN_DOWN);
            f_chl_config_param.spin_down_status = true;
            f_chl_config_param.is_update_timer = true;
        }
    }

    /* if the total image count & downloaded image count is zero, then this msg
     * sent by CM to handle Ethernet removal. In this case, CHL should register
     * least time for ethernet retry. It should not go for update timer. */
    if( (0U == payload->total_image_cnt) &&
        (0U == payload->downloaded_image_cnt))
    {
        timeout = MDM_CHL_MAX_SOURCE_INACTIVE_RETRY_TIMER_VALUE;
        /* cancel the previous alarm. Otherwise We will get two callbacks
         * that will lead more problems */
        if(f_chl_config_param.alarm_handle)
        {
            SYSTEMALARM_Cancel(f_chl_config_param.alarm_handle);
        }

        MDM_LOG_INFO1(("Ethernet removed cbk from CM"));
    }

    f_chl_config_param.alarm_handle = 0;

    if (MDM_INT_SOURCE_STATUS_ACTIVE == MDM_CM_RetrieveSourceStatus() || (f_chl_config_param.chl_type == MDM_CHL_TYPE_I_WAY))
    {
        /* delete the session handle to avoid callback from CM for rescue once collection is Over*/
        MDM_CM_DestroySession(f_chl_config_param.bg_session_handle);
        f_chl_config_param.bg_session_handle = MDM_CM_INVALID_SESSION_HANDLE;

        mdm_status =  MDM_CTRL_AllocateMemory( sizeof(MDM_CHL_ALARM), (void**)&alarm_handle);
        if (MDM_INT_STATUS_OK == mdm_status)
        {
            f_chl_config_param.alarm_payload.client_type     = MDM_GET_CLIENT_TYPE(payload->session_handle);
            f_chl_config_param.alarm_payload.client_user_tag = (uint32_t)alarm_handle;
            alarm_handle->evt_msg                            = (uint32_t)timer_events;
            alarm_handle->session_handle                     = payload->session_handle;

            /* Set Timeout, to initiate Housekeeping/retry mode. */
#ifdef ENABLE_LP64_SUPPORT
            mdm_status = MDM_Alarmset(
                                timeout,
                                (uintptr_t)&f_chl_config_param.alarm_payload,
                                &f_chl_config_param.alarm_handle,
                                (SYSTEMALARM_Callback)MDM_AlarmCallback);
#else
            mdm_status = MDM_Alarmset(
                                timeout,
                                (uint32_t)&f_chl_config_param.alarm_payload,
                                &f_chl_config_param.alarm_handle,
                                (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */

            MDM_LOG_INFO1(("alarm handle:%u", f_chl_config_param.alarm_handle));

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed to Set alaram for Housekeeping Mode "));

                /* free the allocated memory for timer. Because timer itself got failed
                 * to register, then we should free the memory which we have allocated for
                 * timer. Otherwise it will lead memory leak */
                MDM_CTRL_FreeMemory(alarm_handle);
            }
            else
            {
                /* mark status as timer set as we have set wakeup timer successfully */
                MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_TIMER_SET);

                /* mark the current client type as UNKNOWN soon as current collection got over */
                MDM_CM_SetCurrentClientType(MDM_CM_CLIENT_TYPE_UNDEF);

                MDM_CLIENT_Common_StartPendingCollection( );
            }
        }
        else
        {
            MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_CHL_ALARM)));
        }
    }
    else
    {
        /* collection status wil be UNDEF, update the status */
        f_chl_config_param.chl_collection_status = MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES;
        mdm_status = MDM_INT_STATUS_SOURCE_INACTIVE;
        MDM_LOG_FATAL(("source not in active state"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_ActionAlarmHandler
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever we got response from timer
 *                  Timer trigger for both things like IMAGE RETRY/ TOC & IMAGE UPDATE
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
static MDM_INT_STATUS MDM_CHL_ActionAlarmHandler(MDM_PL_EV_ALARM *payload)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CHL_ALARM*          pl_alarm = NULL;
    MDM_CM_DOWNLOAD_TYPE    download_type = MDM_CM_DOWNLOAD_TYPE_UNDEF;
    uint8_t                 is_any_change_in_region;

    MDM_DECLARE_FUNCTION("MDM_CHL_ActionAlarmHandler");
    MDM_LOG_FN_ENTRY();

    if((NULL == payload) || (0U == payload->user_tag))
    {
        MDM_LOG_ERROR(("Alarm payload/Usertag is NULL 0X%X", payload));
    }
    else if(f_chl_config_param.alarm_handle != payload->handle)
    {
        MDM_LOG_ERROR(("Alarm Handle is not matched CHL:%u Timer:%u",
                f_chl_config_param.alarm_handle,
                payload->handle));
    }
    else if(SYSTEMALARM_HANDLE_ILLEGAL == payload->handle)
    {
        MDM_LOG_ERROR(("Illegal alram handle passed"));
    }
    else
    {
        pl_alarm = (MDM_CHL_ALARM *) payload->user_tag;

        /* during wake from timer, we should check, whether hdd is spin down
         * or not. if it is spin down, then we should call spin up to do HDD activites.
         * durning update case only we will spin down HDD. so enough to check during Update case
         * but not on retry case as we are not calling spin down HDD */
        if((uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_UPDATES == pl_alarm->evt_msg)
        {
            if(f_chl_config_param.is_storage_hdd && f_chl_config_param.spin_down_status)
            {
                MDM_LOG_INFO1(("spin Up requested"));
                /* request HDD to Spin up to handle the change in configuration parameters */
                MDM_SE_ChangeStorageStatus(MDM_CHL_STORAGE_SPIN_UP);
                f_chl_config_param.spin_down_status = false;
            }
        }
        if(MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state)
        {
            mdm_status = MDM_CHL_ProcessCacheConfiguration(f_chl_config_param.localization_info, &is_any_change_in_region);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                /* reset the timer set value */
                MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_TIMER_SET);

                pl_alarm->session_handle = f_chl_config_param.bg_session_handle;

                if((uint32_t)MDM_TIMER_EVENTS_RETRY_IMAGES == pl_alarm->evt_msg)
                {
                    download_type = MDM_CM_DOWNLOAD_TYPE_IMAGES;
                    MDM_LOG_INFO1(("Alaram for image Retry"));
                }
                else if( ((uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_UPDATES == pl_alarm->evt_msg) ||
                         ((uint32_t)MDM_TIMER_EVENTS_FOR_RANDOM_SERVER == pl_alarm->evt_msg))
                {
                    download_type = MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES;
                    MDM_LOG_INFO1(("Alaram for montior"));

                    MDM_SET_SESSION_TYPE(pl_alarm->session_handle, MDM_CM_SESSION_TYPE_TOC);
                }
                else
                {
                    MDM_LOG_INFO1(("Alaram for invalid msg:%u", pl_alarm->evt_msg));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }

                if( (MDM_INT_STATUS_OK == mdm_status) &&
                    ((MDM_CM_DOWNLOAD_TYPE_IMAGES == download_type) ||
                    (MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES == download_type)))
                {
                    if(MDM_INT_SOURCE_STATUS_INACTIVE == MDM_CM_RetrieveSourceStatus( ))
                    {
                        f_chl_config_param.chl_collection_status = download_type;
                        MDM_LOG_INFO1(("Source is inactive download_type:%u",
                                                    f_chl_config_param.chl_collection_status));
                    }
                    else
                    {
                        mdm_status = MDM_CM_StartDownload(pl_alarm->session_handle, download_type);
                    }
                }
            }
            else
            {
                MDM_LOG_ERROR(("process cache config failed"));
            }

            /* reset the alaram handle to avoid further handling */
            f_chl_config_param.alarm_handle = 0U;
        }
        else
        {
            f_chl_config_param.chl_awaiting_status = MDM_CHL_STORAGE_AWAITING_ACTION_ALARM_TIMER;
            MDM_LOG_INFO1(("waiting for storage to on and need to call action alarm handled"));
        }
    }

    f_chl_config_param.is_update_timer = false;

    MDM_CTRL_FreeMemory(pl_alarm);
    pl_alarm = NULL;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_IsBGCacheComplete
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
bool MDM_CHL_IsBGCacheComplete(void)
{
    bool col_status = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_IsBGCacheComplete");
    MDM_LOG_FN_ENTRY();

    col_status = f_chl_config_param.collection_status;

    MDM_LOG_INFO1(("col_status:%d",col_status));

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return col_status;
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetAllMimeTypeInfo
 *****************************************************************************/
 /*!
 *  \brief          During the box boot up, MIME type will read from mdm.cfg
 *                  All this MIME type will be maintained in cfg. Then only during
 *                  the next box boot up, we can know, whether MIME type has changed
 *                  or not.So, this api will be called during config record instertion
 *                  and they will get all MIME type in single buffer and this MIME type
 *                  will be insterted into config file.
 *                  let say we are supporting below listed three MIME types
 *
 *                 image/jpeg  image/png  image/gif
 *
 *                 This api will concatenate all mime type and gives us in single buffer
 *
 *                 image/jpeg~image/png~image/gif
 *                 Here, MIME type is seperated by ~ symbol
 *
 *                 Very first time only it will do all this concatenate work and all. after
 *                 that it will keep the the same memory and will be used for next time calls.
 *
 *  \param[out]    mime_type_info-> all mime type will be filled in this buffer
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK   - if given asset type is not matched/wrong
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_GetAllMimeTypeInfo(uint8_t **mime_type_info)
{
    uint32_t        mime_length = 0U;
    uint32_t        loop_index = 0U;
    uint8_t *       temp_memory;
    MDM_INT_STATUS  status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetAllMimeTypeInfo");
    MDM_LOG_FN_ENTRY();

    if(mime_type_info)
    {
        *mime_type_info = NULL;

        /* f_chl_config_param.all_mime_type -> this variable will have all mime type.
         * and mime type will be separated by ~. like
         * let say mdm is supporting 3 MIME types as below.
         *
         * 1. image/jpeg 2.image/png  3.image/gif.
         *
         * and all mime type will be treated as one buffer for fast reading
         * and navigation from sql. so ,the MIME type will be formed as
         *
         * image/jpeg~image/png~image/gif
         */
        if(NULL == f_chl_config_param.all_mime_type)
        {
            for(loop_index = 0U; loop_index < f_chl_config_param.cfg_info.common.mime_type_cnt; ++loop_index)
            {
                /* 1 byte for mime type seperator */
                mime_length += strlen((const char*)f_chl_config_param.cfg_info.common.mime_type[loop_index]) + 1;
            }

            /* Allocate Memory for mime type for only once */
            if(MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory (mime_length,(void**)&temp_memory))
            {
                memset(temp_memory, 0x00, mime_length);

                f_chl_config_param.all_mime_type = temp_memory;

                for(loop_index = 0U; loop_index < f_chl_config_param.cfg_info.common.mime_type_cnt; ++loop_index)
                {
                    if(loop_index)
                    {
                        (void)strcat((char*)temp_memory,"~");
                    }
                    (void)strcat((char*)temp_memory,(char*)f_chl_config_param.cfg_info.common.mime_type[loop_index]);
                }

                *mime_type_info = f_chl_config_param.all_mime_type;

                status = MDM_INT_STATUS_OK;
            }
            else
            {
                MDM_LOG_FATAL(("malloc failed for MIME type"));
            }
        }
        else
        {
            /* give the pointer which has all mime type already */
            *mime_type_info = f_chl_config_param.all_mime_type;
            status = MDM_INT_STATUS_OK;
        }
    }
    else
    {
        MDM_LOG_ERROR(("Given pointer is NULL"));
    }

    MDM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_UpdateUserImageRequestInfo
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
static MDM_INT_STATUS MDM_CHL_UpdateUserImageRequestInfo(
                                            uint32_t                    session_handle,
                                            MDM_REQUEST_ASSET_INFO *    req_info,
                                            uint8_t *                   data_ptr,
                                            uint8_t *                   unaligned_data_ptr,
                                            uint32_t                    image_size,
                                            uint32_t                    ip_ref_index)
{
    API_MDM_PL_DATA_ACQUIRED    payload_data_acquired;
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_IP_SERVICE_REF *        ip_service_ref = NULL;

    MDM_DECLARE_FUNCTION("MDM_CHL_UpdateUserImageRequestInfo");
    MDM_LOG_FN_ENTRY();

    do
    {
        if( (NULL == req_info->data_payload) ||
            (NULL == req_info->locator_details) ||
            (0U   == req_info->num_locator))
        {
            MDM_LOG_INFO1(("Request Info is NULL,Request has been destroyed by client"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        req_info->data_payload[req_info->req_complete].locator_details.locator_type =
                                                                        req_info->locator_type;

        ip_service_ref = (MDM_IP_SERVICE_REF *)req_info->locator_details[ip_ref_index];

        MDM_LOG_INFO1(("Image acquired ONID:%u TSID:%u SID:%u",
                        ip_service_ref->onid,
                        ip_service_ref->tsid,
                        ip_service_ref->sid ));

        strncpy(
            (char *)req_info->data_payload[req_info->req_complete].locator_details.type.content.content_id,
            (const char *)ip_service_ref->content_identifier,
            MDM_MAX_PROGRAM_ID_SIZE);

        if (NULL != data_ptr)
        {
            req_info->data_payload[req_info->req_complete].data = data_ptr;
            ip_service_ref->unaligned_data = unaligned_data_ptr;
        }
        else
        {
            MDM_LOG_INFO1(("No Image present for OnDemand"));
             ip_service_ref->unaligned_data = NULL;
        }

        req_info->data_payload[req_info->req_complete].size = image_size;

        req_info->req_complete += 1;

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
                //call the listener
                req_info->listener(
                                req_info->user_context,
                                session_handle,
                                API_MDM_EVENT_DATA_UNAVAILABLE,
                                &payload_data_acquired);
            }
            else
            {
                req_info->listener(
                                req_info->user_context,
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
 *  Function Name : MDM_CHL_GetContentBasedOnType
 *****************************************************************************/
 /*!
 *  \brief          This function used to get the required based on the req type specified.
 *                  The inpt data and the output data  depends on the type on content requested for.
 *
 *  \param[in]      output_data  ->  the data requested for the specified type
 *  \param[in]      input_data   ->  the required data to extract requested content
 *  \param[in]      req_type     ->  the type of request made to get the input data
 *  \param[in]      session_handle   ->  for future use.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_GetContentBasedOnType(void ** output_data,
                                                    void * input_data,
                                                    MDM_CM_CONTENT_TYPE req_type,
                                                    uint32_t session_handle)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_OK;
    MDM_IP_SERVICE_REF *        ip_service_ref = NULL;
    MDM_CM_CONTENT_TYPE_UNALIGN_INFO* data_info;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetContentBasedOnType");
    MDM_LOG_FN_ENTRY();

    switch (req_type)
    {
        case MDM_CM_CONTENT_TYPE_UNALIGNED_DATA:
        {
            data_info = (MDM_CM_CONTENT_TYPE_UNALIGN_INFO*)input_data;
            ip_service_ref = (MDM_IP_SERVICE_REF *)data_info->req_info->locator_details[data_info->req_index];
            *output_data = ip_service_ref->unaligned_data;
        }
        break;

        case MDM_CM_CONTENT_TYPE_NUM_DATA_RETRIEVAL:
        {
            *output_data = (uint32_t *)f_chl_config_param.cfg_info.common.max_toc_req_cnt;
        }
        break;

        default: break;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetOnDemandInfo
 *****************************************************************************/
 /*!
 *  \brief          This function used to fill the all ondemand information before
 *                  calling startdownload. Because to do Ondemand preocess, CM need
 *                  some information like callback to interpret the structure and
 *                  directory name and stroge type if image got downloaded with storage
 *                  flag as true
 *
 *  \param[in]      fg_session  - In this refernce only, we have fill all the Ondemand
 *                                information
 *
 *****************************************************************************/
static void MDM_CHL_GetOnDemandInfo(
                            MDM_CM_FG_SESSION_INFO* fg_session)
{
    static MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD http_info;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetOnDemandInfo");
    MDM_LOG_FN_ENTRY();

    fg_session->retrieval_type          = f_chl_config_param.cfg_info.download_source.download_source_type;
    fg_session->toc_storage_type        = f_chl_config_param.cfg_info.common.toc_storage_type;
    fg_session->image_storage_type      = f_chl_config_param.cfg_info.common.image_storage_type;
    fg_session->directroy_name          = (uint8_t*)MDM_CHL_IMAGE_DIRECTORY_NAME;
    fg_session->dbe_handle              = f_chl_config_param.dbe_handle;
    fg_session->db_file_handle          = f_chl_config_param.toc_db_handle;
    fg_session->update_payload_cbk      = (MDM_CM_UPDATE_APP_CB) MDM_CHL_UpdateUserImageRequestInfo;
    fg_session->url_cbk                 = (MDM_CM_GET_URL_CB )MDM_CHL_GetUrl;
    fg_session->file_details_cbk        = (MDM_CM_GET_FILE_DETAILS_CB) MDM_CHL_RetrieveFileAssets;
    fg_session->mark_toc_record_cbk     = (MDM_CM_MARK_RECORD_CB) MDM_CHL_UpdateFileInfo;
    fg_session->get_record_status_cbk   = (MDM_CM_GET_RECORD_STATUS_CB) MDM_CHL_GetRecordStatus;
    fg_session->free_data_cbk           = (MDM_CM_FREE_VALUES_CB) MDM_CHL_FreeData;
    fg_session->get_data_cbk            = (MDM_CM_GET_CONTENT_CB)MDM_CHL_GetContentBasedOnType;
    fg_session->mda_download_info       = NULL;

    http_info.num_auto_redirect = f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.num_auto_redirect;
    http_info.timeout = f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.timeout;

    MDM_SET_FLAG(http_info.req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER);
    MDM_SET_FLAG(http_info.req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT);

    http_info.buffer_to_ofs = true;
    http_info.hostavail = false;
    http_info.host = NULL;

    http_info.max_buffer_size =
         f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.max_buffer_size;

    http_info.alignment_size = f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.alignment_size;

    fg_session->alignment_size = f_chl_config_param.cfg_info.download_source.source_info.mda_http_cfg_info.alignment_size;

    fg_session->mda_download_info = &http_info;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetRegionStatus
 *****************************************************************************/
 /*!
 *  \brief          This function will check, whether given region/instance
 *                  is there in existing cfg or not.
 *
 *  \param[in]      instance        - to check in cfg
 *  \param[in]      chl_param       - It will be region id incase of CHL II WAY
 *                                  - It will be SERVICE_DESC incase of CHL I WAY
 *  \param[in]      f_chl_config_paramcfg_info        - reference will hold all existing config.db information
 *  \param[in]      no_of_schemas   - no of config records are present in reference
 *
 *  \return
 *                  MDM_REGION_ID_ADDED -> given region/instance in not there
 *                  MDM_REGION_ID_REMOVED -> given region/instance has to be removed
 *                  MDM_REGION_ID_CHANGED -> given region id change case
 *                  MDM_REGION_ID_NO_CHANGES-> there is no change for the given region/instance
 *****************************************************************************/
static MDM_REGION_ID_STATUS MDM_CHL_GetRegionStatus(
                                        API_MDM_INSTANCE    instance,
                                        void *              chl_param,
                                        MDM_CHL_CFG_SCHEMA* cfg_info,
                                        uint32_t            no_of_schemas)
{
    uint32_t                row_index        = 0U;
    MDM_REGION_ID_STATUS    region_id_status = MDM_REGION_ID_UNDEF;
    uint32_t                region_id;
    API_MDM_SVC_DESC_INFO * triplet_info = NULL;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetRegionStatus");
    MDM_LOG_FN_ENTRY();

    /* this is the very first boox boot up. so, add all existing config param
     * with CM as ADDED. so that we will know whether any param changed or not while
     * application calls set config */
    if( (f_chl_config_param.is_box_boot) ||
        (MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_TIMER_SET)))
    {
        MDM_LOG_INFO1(("Box boot up Region added mask:%u", f_chl_config_param.boot_up_mask_value));
        region_id_status = MDM_REGION_ID_ADDED;
    }
    else
    {
            /* check, for the below condition
         * 1. New region
         * 2. Region Removed
         * 3. Region updated
         */
        for(row_index = 0U; row_index < no_of_schemas; ++ row_index)
        {
            MDM_LOG_INFO1(("cfg Ins:%u reg:%u", cfg_info[row_index].instance, cfg_info[row_index].region_id));

            if(  cfg_info &&
                (MDM_CHL_TYPE_II_WAY == f_chl_config_param.chl_type) &&
                (cfg_info[row_index].instance == (int32_t)instance))
            {
                /* get region id from chl param */
                region_id = *((uint32_t*)chl_param);

                MDM_LOG_INFO1(("Appg Ins:%u reg:%u", instance, region_id));

                /* region id changed */
                if(region_id != cfg_info[row_index].region_id)
                {
                    /* this could be consider as region id removal as region id is INVALID */
                    if(MDM_INVALID_REGION_ID == region_id)
                    {
                        region_id_status = MDM_REGION_ID_REMOVED;
                        MDM_LOG_INFO1(("Region Id Removed Old:%u ins:%u", cfg_info[row_index].region_id, instance));
                    }
                    else
                    {
                        MDM_LOG_INFO1(("Region Id changed Old:%u New:%u ins:%u",
                                                    cfg_info[row_index].region_id,
                                                    region_id,
                                                    instance));
                        /* this could be consider as region id changed */
                        region_id_status = MDM_REGION_ID_CHANGED;
                    }
                }
                else
                {
                   region_id_status = MDM_REGION_ID_NO_CHANGES;
                }
                break;
            }
            else if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
            {
                /*lint -e826 */
                triplet_info = (API_MDM_SVC_DESC_INFO *)chl_param;
                if(NULL != triplet_info)
                {
                    if( (triplet_info->service_id   == f_svc_desc_info.service_id) &&
                        (triplet_info->ts_id        == f_svc_desc_info.ts_id) &&
                        (triplet_info->network_id   == f_svc_desc_info.network_id))
                    {
                        /* no changes */
                        region_id_status = MDM_REGION_ID_NO_CHANGES;
                        break;
                    }
                    else
                    {
                        /* consider this case as region id changed */
                        region_id_status = MDM_REGION_ID_CHANGED;
                    }
                }
            }
        }
        if(row_index == no_of_schemas)
        {
            region_id_status = MDM_REGION_ID_ADDED;
        }
    }

    MDM_LOG_FN_EXIT(region_id_status);
    return (region_id_status);
}
/*lint +e826 */

/*****************************************************************************
 *  Function Name : MDM_CHL_RetrieveFileAssets
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to retrieve the file
 *                  info based on the hash key
 *
 *  \param[in]      hash_info    -> this void* will changed based on FG/BG
 *  \param[in]      session_type -> will be FG/BG. because based on FG/BG given void*
 *                                       will be different
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *****************************************************************************/
static void* MDM_CHL_RetrieveFileAssets(
                                void*               toc_record_info,
                                MDM_CM_SESSION_TYPE session_type)
{
    MDM_DBE_BIND                bind_value[4];
    uint32_t                    num_binds = 4;
    DBE_BIND_INFO               bind_info = {0};
    MDM_DBE_RETRIVAL_INFO       retrieve_info = {0};
    MDM_CHL_TOC_SCHEMA          dbe_toc_data = {0};
    MDM_IP_SERVICE_REF          triplet_info;
    MDM_CM_FILE_DETAILS *       chl_file_details = NULL;
    uint8_t                     file_name[MDM_MAX_STORAGE_FILE_LENGTH] = {0};
    OFS_OBJECT_ATTRIBUTES       objectattr;

    MDM_DECLARE_FUNCTION("MDM_CHL_RetrieveFileAssets");
    MDM_LOG_FN_ENTRY();

    if(toc_record_info)
    {
        if( (MDM_CM_SESSION_TYPE_FG == session_type) &&
            (MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state))
        {
            triplet_info = *((MDM_IP_SERVICE_REF *)toc_record_info);

            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = triplet_info.onid;

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = triplet_info.tsid;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = triplet_info.sid;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = triplet_info.image_mask;

            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            /* bind image status flag key */
            if(MDM_INT_STATUS_OK == MDM_DBE_ExecBind(
                                            f_chl_config_param.toc_db_handle,
                                            &bind_info,
                                            (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET))
            {
                retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                retrieve_info.output_data   = &dbe_toc_data;

                /* execute a qury to get particular record and from that extract url */
                if(MDM_INT_STATUS_OK == MDM_DBE_Execute(
                                                 f_chl_config_param.dbe_handle,
                                                 f_chl_config_param.toc_db_handle,
                                                 (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET,
                                                 &retrieve_info))
                {
                    if( (0U != dbe_toc_data.row_id ) &&
                        (NULL != dbe_toc_data.download_url))
                    {
                        if(MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type)
                        {
                            sprintf((char*)file_name, "%s", dbe_toc_data.download_url);

                            objectattr.object_size.data[0] = 0U;

                            /* check whether file is present in directory or not */
                            APIOfsGetObjectAttributes(file_name, &objectattr);

                            /* get image size */
                            g_chl_file_details.file_size = (uint32_t)objectattr.object_size.data[0];

                            /* channel logo one way urls will be like below in XML
                             * file://MDMCL/xxx.png. But CM is common for TNL,CHL I & II way.
                             * if we give the same url which is present in XML, then CM also
                             * will does one more strcpy. finally url look like
                             * file://MDMCL\file://MDMCL/1.jpg. It will lead more pbm.
                             * So, Here we are truncating to give only image name instead entire URL */
                            sprintf((char *)g_hash_string, "%s", strlen("file://MDMCL/") + dbe_toc_data.download_url);
                        }
                        else
                        {
                            g_chl_file_details.file_size = dbe_toc_data.asset_size;
                            sprintf((char *)g_hash_string, "%08X", dbe_toc_data.row_id);
                        }

                        g_chl_file_details.hash_key = g_hash_string;

                        chl_file_details = &g_chl_file_details;

                        MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                    }
                }
            }
        }
        else
        {
            MDM_LOG_ERROR(("Invalid CM Session type %u",session_type));
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (chl_file_details);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetMemoryForFilter
 *****************************************************************************/
 /*!
 *  \brief          This function will be used to allocate a filter to set
 *                  application params to CM
 *
 *  \param[in]      chl2_src_data   - memory will be allocated for this reference at here
 *                                      to fill the channel logo src data
 *  \param[in]      client_data     - memory will be allocated for this reference at here
 *                                      to fill client data
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_GetMemoryForFilter(
                                    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ**   chl2_src_data,
                                    MDM_CHL_CLIENT_DATA**                     client_data)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetMemoryForFilter");
    MDM_LOG_FN_ENTRY();

    if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                            sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ),
                            (void**)chl2_src_data))
    {
        MDM_LOG_FATAL(("memory alloc failed for src_data"));
    }
    else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CHL_CLIENT_DATA),
                                            (void**)client_data))
    {
        /* free the already allocated memory incase of failure */
        MDM_CTRL_FreeMemory(*chl2_src_data);
        *chl2_src_data = NULL;
        MDM_LOG_FATAL(("memory alloc failed for client data"));
    }
    else if(MDM_INT_STATUS_OK != MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_CMDC_DATA_FOR_SERVICE_LIST),
                                        (void**)&((*chl2_src_data)->info.svc_list_data)))
    {
        /* free the already allocated memory incase of failure */
        MDM_CTRL_FreeMemory(*chl2_src_data);
        MDM_CTRL_FreeMemory(*client_data);
        *chl2_src_data  = NULL;
        *client_data    = NULL;
        MDM_LOG_FATAL(("memory alloc failed for client data"));
    }
    else
    {
        status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_RetrieveRowIdFromDB
 *****************************************************************************/
 /*!
 *  \brief          This function will update the row ID stored in the
 *                  Index file. This function has to be called
 *                  at Boot up time  abd row_unique_val variable  will be
 *                  updated for further operation
 *
 *  \param[in]     None.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_RetrieveRowIdFromDB(void)
{
    MDM_INT_STATUS              mdm_status;
    uint32_t                    row_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_CHL_RetrieveRowIdFromDB");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_DBE_GetRowCountWithoutLock(
                f_chl_config_param.toc_db_handle,
                &row_count,
                (uint16_t)MDM_DB_GET_MAX_ROW_ID_VALUE);
    f_chl_config_param.row_unique_val = row_count + 1;

    MDM_LOG_INFO1(("Last Row ID: %d", f_chl_config_param.row_unique_val));
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_ValidateDBFiles
 *****************************************************************************/
 /*!
 *  \brief          Validate Index File.It will check, whether all files are
 *                  valid or corrupted.
 *
 *                  valid -> compare all stored db information with mdm.cfg information
 *                           like schema_version
 *
 *                     if no change:
 *                         it will continue download with user config details if requested
 *                         Otherwise it will be waiting for user config request
 *
 *                     if changed/corrupted:
 *                         delete all cache information and waiting for client request for
 *                         downloading. if already requested, the using those details it
 *                         download
 *
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully/ already db validation done.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred/db corrupted.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_ValidateDBFiles(void)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_NOT_OK;
    uint32_t        quota_available_size = 0U;

    MDM_DECLARE_FUNCTION("MDM_CHL_ValidateDBFiles");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("boot up mask:%u", f_chl_config_param.boot_up_mask_value));

    /* we will know the storage path from cfg only. if that read it self is not over then,
     * we have to wait until cfg read is done */
    if( ( !( MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_CFG_READ_DONE))) ||
           ( MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_DB_CORRUPTED)))
    {
        MDM_LOG_WARN(("chl cfg read is not done & validate db is peding"));
    }
    else if( MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_VALIDATE_DB_DONE))
    {
        MDM_LOG_INFO1(("Validation is already done."));
        /* db validation is already over. not required to do one more time */
        status = MDM_INT_STATUS_OK;
    }
    else if(!MDM_CHL_IsDBFilesPresent( ))
    {
        MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_DB_CORRUPTED);
        /* clear all the index file,config file and the images */
        MDM_LOG_ERROR(("DB files are not present"));
        MDM_CHL_DeleteCache( );
    }
    else if(MDM_CHL_ChkDBCorruption( ))
    {
        MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_DB_CORRUPTED);
        /* clear all the index file,config file and the images */
        MDM_CHL_DeleteCache( );
        MDM_LOG_INFO1(("db files are corrupted"));
    }
    else
    {
        MDM_LOG_INFO1(("db validation success"));
        status = MDM_INT_STATUS_OK;

        /* update the last row id after box boot up */
        MDM_CHL_RetrieveRowIdFromDB( );
        if (f_chl_config_param.is_box_boot)
        {
            if (f_chl_config_param.is_storage_hdd)
            {
                status = MDM_SE_GetQuotaAvailable(&quota_available_size, MDM_CHL_SAM_CLIENT_ID);

                if (MDM_INT_STATUS_OK == status)
                {
                    MDM_LOG_INFO1((" toc_param_data.quota_available_size :%d quota_available_size:%u",  f_chl_config_param.quota_available_size,quota_available_size));
                    if (0 < (quota_available_size-(MDM_CHL_DB_TOC_FILE_SIZE + MDM_CHL_DB_CFG_FILE_SIZE + MDM_CHL_RESERVED_QUOTA_BUFFER)))
                    {
                        f_chl_config_param.quota_available_size = quota_available_size -
                                                                       (MDM_CHL_DB_TOC_FILE_SIZE + MDM_CHL_DB_CFG_FILE_SIZE + MDM_CHL_RESERVED_QUOTA_BUFFER);

                    }
                    else
                    {
                        MDM_LOG_FATAL(("Failed quota configuration %u",
                            (quota_available_size -(MDM_CHL_DB_TOC_FILE_SIZE + MDM_CHL_DB_CFG_FILE_SIZE + MDM_CHL_RESERVED_QUOTA_BUFFER))));
                        status = MDM_INT_STATUS_NOT_OK;

                    }
                }
            }

            MDM_LOG_INFO1(("loading existing cfg.db params"));
            MDM_CHL_SetCfgFileDataToCM( );
            f_chl_config_param.is_box_boot = false;
            MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_FIRST_BOX_BOOT_UP);
        }
        MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_VALIDATE_DB_DONE);
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_IsDBFilesPresent
 *****************************************************************************/
 /*!
 *  \brief          This function used to check whether toc/cfg db files are present
 *                  in storage(hdd/flash) or not.
 *
 *  \return         true -> if toc & cfg files are present in storage
 *                  false -> if toc or cfg file is not present in storage
 *****************************************************************************/
static bool MDM_CHL_IsDBFilesPresent(void)
{
    uint8_t storage_file_name[MDM_CHL_MAX_TOC_FILE_NAME_LENGTH] = {0};
    bool    db_file_present = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_IsDBFilesPresent");
    MDM_LOG_FN_ENTRY();

    /* close all db file before open. assume the below use case,
     * we opend db file and db file validation is success and mdm is busy
     * with collecting toc and images. in this case, if we remove the storage(hdd)
     * and insert again, then the same api will be called for verification. that time,
     * open db will be failed and it will remove all images and toc information.
     * if any valid index there, then close db will close. Otherwise it wont go for close
     * if it has invalid file index. This can happen in DVRLite
     */
    MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);

    MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);

    f_chl_config_param.toc_db_handle = NULL;
    f_chl_config_param.cfg_db_handle = NULL;

    /* like hdd://MDMCL\\filename */
    /* like ffs://MDMCL\\filename */
    sprintf(
        (char *)storage_file_name,
        "%s://%s%s%s",
        f_chl_config_param.cfg_info.common.toc_storage_type,
        MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
        MDM_CFG_DB_FILE_NAME);

    /* open the storage cfg file */
    if(MDM_INT_STATUS_OK == MDM_DBE_IsFilePresent(storage_file_name))
    {
        sprintf(
            (char *)storage_file_name,
            "%s://%s%s%s",
            f_chl_config_param.cfg_info.common.toc_storage_type,
            MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
            MDM_TOC_DB_FILE_NAME);

        /* open the storage toc file */
        if(MDM_INT_STATUS_OK == MDM_DBE_IsFilePresent(storage_file_name))
        {
            db_file_present = true;
        }
        else
        {
            MDM_LOG_WARN(("%s file not present", storage_file_name));
        }
    }
    else
    {
        MDM_LOG_WARN(("%s file not present", storage_file_name));
    }

    MDM_LOG_FN_EXIT(db_file_present);
    return(db_file_present);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_ChkDBCorruption
 *****************************************************************************/
 /*!
 *  \brief          This function used to check whether toc/cfg db files
 *                  are corrupted or any schmea version changed or not
 *
 *  \return         true -> if db file corrupted or schmea version changed
 *                  false -> db files are valid and no schema version changes
 *****************************************************************************/
static bool MDM_CHL_ChkDBCorruption(void)
{
    MDM_INT_STATUS          status          = MDM_INT_STATUS_NOT_OK;
    uint32_t                row_count       = 0U;
    uint32_t                no_of_schemas   = 0U;
    MDM_CHL_CFG_SCHEMA *    cfg_schema      = NULL;
    uint32_t                loop_index;
    uint32_t                schema_version;
    char                    tmp_db_file_name[MDM_CHL_MAX_STROAGE_FILE_LENGTH] = {0};
    char                    storage_file_name[MDM_CHL_MAX_STROAGE_FILE_LENGTH] = {0};
    bool                    db_flush_require = true;

    MDM_DECLARE_FUNCTION("MDM_CHL_ChkDBCorruption");
    MDM_LOG_FN_ENTRY();

    /*lint -save -e718 -e746 -e737 */
    if( 0U == strcasecmp(f_chl_config_param.cfg_info.common.toc_storage_type,"ffs"))
    {
        /* incase all validation success, then move files from storage to RAM */
        /* copy storage toc to bfs */
        sprintf((char *)tmp_db_file_name, "%s%s%s",
                    f_chl_config_param.cfg_info.common.file_scheme,
                    f_chl_config_param.cfg_info.common.db_path,
                    MDM_CHL_BFS_TOC_FILE);
        sprintf(storage_file_name,"%s://%s%s%s",
                    f_chl_config_param.cfg_info.common.toc_storage_type,
                    MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                    MDM_TOC_DB_FILE_NAME);
        MDM_Utils_CopyFile(storage_file_name, tmp_db_file_name, 0U);

        /* copy storage cfg to bfs */
        sprintf((char *)tmp_db_file_name, "%s%s%s",
                    f_chl_config_param.cfg_info.common.file_scheme,
                    f_chl_config_param.cfg_info.common.db_path,
                    MDM_CHL_BFS_CONFIG_FILE);
        sprintf(storage_file_name,"%s://%s%s%s",
                    f_chl_config_param.cfg_info.common.toc_storage_type,
                    MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
                    MDM_CFG_DB_FILE_NAME);
        MDM_Utils_CopyFile(storage_file_name, tmp_db_file_name, 0U);
    }/*lint -restore */

    MDM_CHL_OpenDBFiles( );

    /*Config Index File validation*/
     status = MDM_DBE_GetRowCountWithoutLock(
                            f_chl_config_param.toc_db_handle,
                            &row_count,
                            (uint16_t)MDM_DB_ROWCNT);

    if( (status == MDM_INT_STATUS_OK) && (row_count))
    {
        /*Config Index File validation*/
        status = MDM_DBE_GetRowCount(
                         f_chl_config_param.cfg_db_handle,
                         &row_count,
                         (uint16_t)MDM_DB_CFG_ROWCNT);

        if((MDM_INT_STATUS_OK == status ) && (0U != row_count))
        {
            /* cfg file validation*/
            status = MDM_CHL_ReadConfigDB(&cfg_schema, &no_of_schemas);

            if((MDM_INT_STATUS_OK == status) && (NULL != cfg_schema))
            {
                schema_version = cfg_schema[0].schema_version;

                /* load xml version here */
                f_chl_config_param.xml_details.xml_version = cfg_schema[0].xml_version;

                for(loop_index = 0U; loop_index < no_of_schemas; ++loop_index)
                {
                    /* free the memory which has allocated for mime type in sql callback */
                    if(NULL != cfg_schema[loop_index].mime_type)
                    {
                        MDM_CTRL_FreeMemory(cfg_schema[loop_index].mime_type);
                        cfg_schema[loop_index].mime_type = NULL;
                    }
                }
                MDM_CTRL_FreeMemory(cfg_schema);
                cfg_schema = NULL;

                MDM_LOG_INFO1(("xml_version:%u", f_chl_config_param.xml_details.xml_version));

                /* check schema version */
                if(f_chl_config_param.cfg_info.common.schema_version != schema_version)
                {
                    MDM_LOG_INFO1(("Version changed [mdm.cfg]:%u [db file]:%u",
                                                        f_chl_config_param.cfg_info.common.schema_version,
                                                        schema_version));
                }
                else
                {
                    /* 1. no corruption in db
                    * 2. no changes in schema version
                    */
                    db_flush_require = false;
                    MDM_LOG_INFO1(("no corruption in db"));
                }
            }
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return(db_flush_require);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_SetCfgFileDataToCM
 *****************************************************************************/
 /*!
 *  \brief          This api used to load all config data from cfg.db and form user
 *                  request. Once user request formation is done, this api will register
 *                  all existing cfg.db data with CM. so that, we could find whether
 *                  any config details changed or not during application configuration
 *                  Otherwise, CM will failed remove incase of application config
 *                  details are really changed
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_SetCfgFileDataToCM(void)
{
    MDM_INT_STATUS              status          = MDM_INT_STATUS_NOT_OK;
    MDM_CHL_CFG_SCHEMA *        config_schema   = NULL;
    MDM_CHL_ASSET_CONFIG_INFO   config_payload  = {0};
    MDM_CHL_CONFIG_INFO *       localization_config;
    uint32_t                    no_of_schemas   = 0U;
    SYSTEMLANG_ISO639           language;
    uint8_t                     loop_index;
    uint8_t                     is_any_change_in_region = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_SetCfgFileDataToCM");
    MDM_LOG_FN_ENTRY();

    status = MDM_CHL_ReadConfigDB(&config_schema, &no_of_schemas);

    if( (MDM_INT_STATUS_OK == status) && (NULL != config_schema))
    {
        if( MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory(
                                            sizeof(API_MDM_MEDIA_CONFIG_PARAMS),
                                            (void **) &config_payload.data_config))
        {
            memset(config_payload.data_config, 0x00, sizeof(API_MDM_MEDIA_CONFIG_PARAMS));

            if( MDM_INT_STATUS_OK == MDM_CTRL_AllocateMemory(
                                                    sizeof(MDM_CHL_CONFIG_INFO) * no_of_schemas,
                                                    (void **) &config_payload.config_info))
            {
                memset(config_payload.config_info, 0x00, sizeof(MDM_CHL_CONFIG_INFO) * no_of_schemas);

                /* fill all the user details */
                config_payload.num_localization                         = no_of_schemas;
                config_payload.data_config->asset_config.asset_property = API_MDM_ASSET_PROP_TYPE_CHANNEL_LOGO;
                config_payload.data_config->asset_config.asset_type     = API_MDM_ASSET_TYPE_IMAGE;

                SYSTEMLANG_MapIso639((const uint8_t *)"eng", &language);

                for(loop_index = 0U; loop_index < no_of_schemas; ++loop_index)
                {
                    /* using local variable to improve performace by avoid lengthy access everywhere */
                    localization_config = &(config_payload.config_info[loop_index]);

                    if(0U != config_schema[loop_index].region_id)
                    {
                        /* this is for channel logo II way */
                        localization_config->type           = API_MDM_LOCALIZATION_INFO_REGION_ID;
                        localization_config->instance       = (API_MDM_INSTANCE)config_schema[loop_index].instance;
                        localization_config->info.region_id = config_schema[loop_index].region_id;
                    }
                    else
                    {
                        /* this is for channel logo I way */
                        localization_config->type           = API_MDM_LOCALIZATION_INFO_SVC_DELIVERY_DESCRIPTOR;
                        localization_config->info.svc_desc_info.service_id  = config_schema[loop_index].sid;
                        localization_config->info.svc_desc_info.ts_id       = config_schema[loop_index].tsid;
                        localization_config->info.svc_desc_info.network_id  = config_schema[loop_index].onid;
                    }
                }

                status = MDM_CHL_ProcessCacheConfiguration(&config_payload, &is_any_change_in_region);

                /* free the allocated memory for first time box boot up*/
                MDM_CTRL_FreeMemory(config_payload.data_config);
                MDM_CTRL_FreeMemory(config_payload.config_info);
            }
            else
            {
                MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_CHL_CONFIG_INFO) * no_of_schemas));
                MDM_CTRL_FreeMemory(config_payload.data_config);
                config_payload.data_config = NULL;
            }
        }
        else
        {
            MDM_LOG_FATAL(("malloc failed size:%u", sizeof(API_MDM_MEDIA_CONFIG_PARAMS)));
        }
    }
    if(NULL != config_schema)
    {
        MDM_CTRL_FreeMemory(config_schema->mime_type);
        MDM_CTRL_FreeMemory(config_schema);
        config_schema = NULL;
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_ConfigureRandomServerReq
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
static MDM_INT_STATUS MDM_CHL_ConfigureRandomServerReq(
                                        uint8_t *random_time_set)
{
    MDM_INT_STATUS   mdm_status     = MDM_INT_STATUS_NOT_OK;
    uint32_t         rand_time      = 0U;
    MDM_CHL_ALARM*   alarm_handle   = NULL;

    MDM_DECLARE_FUNCTION("MDM_CHL_ConfigureRandomServerReq");
    MDM_LOG_FN_ENTRY();

    if(NULL != random_time_set)
    {
        *random_time_set = false;

        if (MDM_CLIENT_Common_GetSubscriberType() != MDM_INVALID_SUBSCRIBER_TYPE)
        {
            MDM_CHL_RandomNumberGenerator(&rand_time);
        }
        else
        {
            rand_time = ((uint32_t)rand() % f_chl_config_param.cfg_info.index_config.random_server_reqtime);
        }

        MDM_LOG_INFO1(("rand_time:%d",rand_time));

        mdm_status = MDM_INT_STATUS_OK;

        if(rand_time)
        {
            mdm_status =  MDM_CTRL_AllocateMemory(
                                        sizeof(MDM_CHL_ALARM),
                                        (void**)&alarm_handle);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                memset(&f_chl_config_param.alarm_payload, 0x00, sizeof(MDM_ALARM_PAYLOAD));

                f_chl_config_param.alarm_payload.client_type     = (uint32_t) MDM_CM_CLIENT_TYPE_CHL;
                f_chl_config_param.alarm_payload.client_user_tag = (uint32_t)alarm_handle;
                alarm_handle->evt_msg                            = (uint32_t)MDM_TIMER_EVENTS_FOR_RANDOM_SERVER;

#ifdef ENABLE_LP64_SUPPORT
                mdm_status = MDM_Alarmset(rand_time,
                                          (uintptr_t)&f_chl_config_param.alarm_payload,
                                          &f_chl_config_param.alarm_handle,
                                          (SYSTEMALARM_Callback)MDM_AlarmCallback);
#else
                mdm_status = MDM_Alarmset(rand_time,
                                          (uint32_t)&f_chl_config_param.alarm_payload,
                                          &f_chl_config_param.alarm_handle,
                                          (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */

                MDM_LOG_INFO1(("alarm handle:%u", f_chl_config_param.alarm_handle));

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
                MDM_LOG_FATAL(("malloc failed size:%u", sizeof(MDM_CHL_ALARM)));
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
 *  Function Name : MDM_CHL_ActionDeleteCache
 *****************************************************************************/
 /*!
 *  \brief          This function delete all logo information like Directory,
 *                  Index file & Config
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_DeleteCache(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    uint8_t         localarray[MDM_CHL_MAX_DIRECTORY_PATH_LENGTH] ={0};
    uint8_t         tmp_db_file_name[MDM_CHL_MAX_STROAGE_FILE_LENGTH] = {0};
    uint8_t         storage_file_name[MDM_CHL_MAX_TOC_FILE_NAME_LENGTH] = {0};

    MDM_DECLARE_FUNCTION("MDM_CHL_DeleteCache");
    MDM_LOG_FN_ENTRY();

    /* close all db handles if opend */
    MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);
    MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);

    f_chl_config_param.toc_db_handle = NULL;
    f_chl_config_param.cfg_db_handle = NULL;

    /*lint -save -e718 -e746 -e737 */
    /* incase of ffs, open db file in bfs */
    if( 0U == strcasecmp(f_chl_config_param.cfg_info.common.toc_storage_type,"ffs"))
    {
        /* Remove temporary config files  */
        sprintf((char *)tmp_db_file_name,"%s%s%s",
                    f_chl_config_param.cfg_info.common.file_scheme,
                    f_chl_config_param.cfg_info.common.db_path,
                    MDM_CHL_BFS_TOC_FILE);

        mdm_status = MDM_SE_DeleteData(tmp_db_file_name);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_WARN(("Failed to Delete %s file from the BFS", tmp_db_file_name));
        }

       /* Remove File from the BFS */
        sprintf((char *)tmp_db_file_name,"%s%s%s",
                    f_chl_config_param.cfg_info.common.file_scheme,
                    f_chl_config_param.cfg_info.common.db_path,
                    MDM_CHL_BFS_CONFIG_FILE);

        mdm_status = MDM_SE_DeleteData(tmp_db_file_name);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_WARN(("Failed to Delete %s File from the BFS", tmp_db_file_name));
        }
    }/*lint -restore */

    sprintf((char *)storage_file_name,"%s://%s%s%s",
            f_chl_config_param.cfg_info.common.toc_storage_type,
            MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
            MDM_CFG_DB_FILE_NAME);

    /* delete cfg file from storage(ffs/hdd)*/
    mdm_status = MDM_SE_DeleteData(storage_file_name);
    if(MDM_INT_STATUS_NOT_OK == mdm_status)
    {
        MDM_LOG_ERROR(("cfg.db deletion failed"));
    }

    sprintf((char *)storage_file_name,"%s://%s%s%s",
            f_chl_config_param.cfg_info.common.toc_storage_type,
            MDM_CHL_TOC_DIRECTORY_NAME,URL_SLASH_CHAR,
            MDM_TOC_DB_FILE_NAME);

    /* delete toc file from storage(ffs/hdd) */
    mdm_status = MDM_SE_DeleteData(storage_file_name);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("toc.db deletion failed"));
    }

    sprintf((char *)localarray,
                      "%s://%s",
                      f_chl_config_param.cfg_info.common.toc_storage_type,
                      MDM_CHL_TOC_DIRECTORY_NAME);

    /* if we delete MDMCL, it will delete all images which are present inside MDMCL */
    mdm_status = MDM_SE_DeleteDirectoryAsync(localarray, MDM_CHL_StorageCallback);
    if (MDM_INT_STATUS_OK == mdm_status)
    {
        /* if alaram has registerd, then cancel that as well */
        if(f_chl_config_param.alarm_handle)
        {   /* cancel the timer */
            SYSTEMALARM_Cancel(f_chl_config_param.alarm_handle);

            /* if memory has given for alaram, then free those memory*/
            if(f_chl_config_param.alarm_payload.client_user_tag)
            {
                MDM_CTRL_FreeMemory((void*)f_chl_config_param.alarm_payload.client_user_tag);
                f_chl_config_param.alarm_payload.client_user_tag = 0U;
            }
            /* reset the alaram handle to avaoid further handling */
            f_chl_config_param.alarm_handle = 0U;
        }

        if(MDM_CM_INVALID_SESSION_HANDLE != f_chl_config_param.bg_session_handle)
        {
            MDM_CM_DestroySession(f_chl_config_param.bg_session_handle);
            f_chl_config_param.bg_session_handle = MDM_CM_INVALID_SESSION_HANDLE;
        }

        f_chl_config_param.boot_up_mask_value   = (uint32_t)MDM_CHL_CFG_READ_DONE;
        f_chl_config_param.collection_status    = false;
        f_chl_config_param.is_box_boot          = false;
        f_chl_config_param.chl_collection_status= MDM_CM_DOWNLOAD_TYPE_UNDEF;
        f_chl_config_param.is_update_timer      = false;
        /* reset xml details for channel logo I way */
        memset(&f_chl_config_param.xml_details, 0x00, sizeof(MDM_CHL_XML_DETAILS));
    }
    else if (MDM_INT_STATUS_STORAGE_INACTIVE == mdm_status)
    {
        /* added for PDLLite boxes, if STB is not in PVR mode reset the boot_up_mask */
        MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_DB_CORRUPTED);
    }
    else
    {
        MDM_LOG_FATAL(("delete MDMCL directory status:0x%x",mdm_status));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_BuildDirInfrastructure
 *****************************************************************************/
 /*!
 *  \brief          This function used to create directory for channel logo
 *                  and proceed with set configuration. Once all function calls are
 *                  success, then this api will start index file download with CM
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_BuildDirInfrastructure(void)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t        quota_available_size = 0U;
    uint8_t         localarray[MDM_CHL_MAX_DIRECTORY_PATH_LENGTH] ={0};
    uint8_t         is_any_change_in_region = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_BuildDirInfrastructure");
    MDM_LOG_FN_ENTRY();

    sprintf((char *)localarray,
                      "%s://%s",
                      f_chl_config_param.cfg_info.common.toc_storage_type,
                      MDM_CHL_TOC_DIRECTORY_NAME);

    /* create MDMCL directory */
    mdm_status = MDM_SE_CreateDirectory(localarray);
    if(MDM_INT_STATUS_OK == mdm_status)
    {
        mdm_status = MDM_CHL_OpenDBFiles( );
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            if (f_chl_config_param.is_storage_hdd)
            {
                mdm_status = MDM_SE_GetQuotaAvailable(&quota_available_size, MDM_CHL_SAM_CLIENT_ID);

                if (MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("MDM get quota failed return status %d", mdm_status));
                }
                else
                {
                    MDM_LOG_INFO1((" toc_param_data.quota_size :%x %x",
                                quota_available_size,f_chl_config_param.cfg_info.common.config_quota  ));

                    if (quota_available_size > xuint64_t_low(&f_chl_config_param.cfg_info.common.config_quota))
                    {
                        f_chl_config_param.quota_available_size = xuint64_t_low(&f_chl_config_param.cfg_info.common.config_quota) -
                                                                 (MDM_CHL_DB_TOC_FILE_SIZE + MDM_CHL_DB_CFG_FILE_SIZE + MDM_CHL_RESERVED_QUOTA_BUFFER);
                        MDM_LOG_INFO1((" toc_param_data.quota_size :%x",  f_chl_config_param.quota_available_size  ));

                    }
                    else
                    {
                        f_chl_config_param.quota_available_size = quota_available_size -(MDM_CHL_DB_TOC_FILE_SIZE + MDM_CHL_DB_CFG_FILE_SIZE + MDM_CHL_RESERVED_QUOTA_BUFFER);

                    }
                }
            }
            if (MDM_INT_STATUS_OK == mdm_status)
            {
                /* reset the corrupted status */
                MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_DB_CORRUPTED);

                /* set status as validation done */
                MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_VALIDATE_DB_DONE);

                mdm_status = MDM_CHL_ProcessCacheConfiguration(f_chl_config_param.localization_info, &is_any_change_in_region);

                if (MDM_INT_STATUS_OK == mdm_status)
                {
                    f_chl_config_param.row_unique_val = 1U;

                    MDM_LOG_INFO1(("unique row:%u", f_chl_config_param.row_unique_val));

                    if(MDM_INT_SOURCE_STATUS_INACTIVE == MDM_CM_RetrieveSourceStatus( ))
                    {
                        f_chl_config_param.chl_collection_status = MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES;
                        MDM_LOG_INFO1(("Source is inactive download_type:%u", f_chl_config_param.chl_collection_status));
                    }
                    else
                    {
                        mdm_status = MDM_CM_StartDownload(
                                                f_chl_config_param.bg_session_handle,
                                                MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);
                    }
                }
                else
                {
                    MDM_LOG_FATAL(("Failed process configuration"));
                }
            }
        }
    }
    else
    {
        MDM_LOG_FATAL(("Failed to create MDMCL directory"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_IsFileVersionChanged
 *****************************************************************************/
 /*!
 *  \brief          This function will be called by CM to check the version of
 *                  XML.
 *
 *  \param[in]      xmlFile         - file name of xml which we got from source
 *  \param[out]     version_changed - which will say, whether xml file version got changed or not
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_IsFileVersionChanged(
                                        const uint8_t*  xmlFile,
                                        uint8_t*        version_changed)
{
    MDM_INT_STATUS                  status          = MDM_INT_STATUS_NOT_OK;
#ifdef CMCF_CHL_XML_PARSING
    SYSTEMUTIL_XML_Element_t        xml_element     = NULL;
    const uint8_t *                 temp_version_number = NULL;
#endif
    uint32_t                        version_number  = 0U;
    UBYTE *                         data_buffer = NULL;
    OBJ_TAG                         object_tag = 0U;
    ULONG                           size;

    MDM_DECLARE_FUNCTION("MDM_CHL_IsFileVersionChanged");
    MDM_LOG_FN_ENTRY();

#ifdef CMCF_CHL_XML_PARSING
    if(!MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_XML_PARSING_INPROGRESS))
    {

        if(NULL != f_chl_config_param.xml_details.chl_doc)
        {
            MDM_LOG_INFO1(("free the old doc data"));

            /* free the old document data */
            SYSTEMUTIL_XML_Document_free(f_chl_config_param.xml_details.chl_doc);
            f_chl_config_param.xml_details.chl_doc = NULL;
        }

        if( (NULL == xmlFile) ||
            (NULL == version_changed))
        {
            MDM_LOG_ERROR(("Invalid input params file:%u", xmlFile));
        }
        /* read the xml version */
        else if( (NULL == f_chl_config_param.xml_details.chl_context) &&
                 ( SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_CTX_ContextCreate(
                                        &f_chl_config_param.xml_details.chl_context,
                                        MDM_CHL_GetNodeMemory,
                                        MDM_CHL_FreeNode,
                                        NULL,
                                        NULL)))
        {
            MDM_LOG_ERROR(("create context failed"));
        }
        else if( MDM_INT_STATUS_OK != MDM_CHL_LoadDocument(xmlFile) )
        {
            MDM_LOG_ERROR(("Load doc failed"));
        }
        else if( NULL == (xml_element = SYSTEMUTIL_XML_Document_getElementById(
                                                                        f_chl_config_param.xml_details.chl_doc,
                                                                        (const uint8_t*)"ChannelLogos")))
        {
            MDM_LOG_ERROR(("get channelLogos elements failed"));
        }
        else
        {
            temp_version_number = SYSTEMUTIL_XML_Element_getAttribute(xml_element, (const uint8_t*)"version");
            version_number = MDM_Utils_Atoi((char*)temp_version_number);

            MDM_LOG_INFO1(("XML version:%u", version_number));

            *version_changed = false;

            if( (!f_chl_config_param.xml_details.xml_version) ||
                (f_chl_config_param.xml_details.xml_version != version_number))
            {
                *version_changed = true;

                MDM_LOG_INFO1(("XML version changed old:%u new:%u",
                                        f_chl_config_param.xml_details.xml_version,
                                        version_number));
                /* update the new version */
                f_chl_config_param.xml_details.xml_version = version_number;
            }
            else
            {
                MDM_LOG_INFO1(("No change in XML version"));
            }
            status  = MDM_INT_STATUS_OK;
        }
        /* calculate no of services are present in XML if version read success */
        if(MDM_INT_STATUS_OK == status)
        {
            if(NULL != f_chl_config_param.xml_details.service_list)
            {
                SYSTEMUTIL_XML_NodeList_free(f_chl_config_param.xml_details.service_list);
                f_chl_config_param.xml_details.service_list = NULL;
                f_chl_config_param.xml_details.num_services_in_xml = 0U;
                f_chl_config_param.xml_details.num_services_parsed = 0U;
            }

            f_chl_config_param.xml_details.service_list = SYSTEMUTIL_XML_Document_getElementsByTagName(
                                                                        f_chl_config_param.xml_details.chl_doc,
                                                                        (const uint8_t*)"channelLogo");
            if( NULL != f_chl_config_param.xml_details.service_list)
            {
                f_chl_config_param.xml_details.num_services_in_xml = SYSTEMUTIL_XML_NodeList_length(f_chl_config_param.xml_details.service_list);

                MDM_LOG_INFO1(("No of services in xml:%u",
                                                f_chl_config_param.xml_details.num_services_in_xml));
            }
            else
            {
                MDM_LOG_ERROR(("get channelLogo elements failed"));
            }
        }
         MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_XML_PARSING_INPROGRESS);
    }
    else
    {
        *version_changed = true;
    }
#else

    if(!MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_XML_PARSING_INPROGRESS))
    {
        /* open a xml file in "r" mode */
        if(OK != APIOfsObjectOpenSync(xmlFile, (UBYTE *)"r", &data_buffer, &size, &object_tag))
        {
            MDM_LOG_ERROR(("failed to open :%s in sync", xmlFile));
        }
        /* get the xml version from file */
        else if(MDM_INT_STATUS_OK == MDM_XML_GetVersion(data_buffer, size, &version_number))
        {
            if( (!f_chl_config_param.xml_details.xml_version) ||
                (f_chl_config_param.xml_details.xml_version != version_number))
            {
                *version_changed = true;

                MDM_LOG_INFO1(("XML version changed old:%u new:%u",
                                        f_chl_config_param.xml_details.xml_version,
                                        version_number));
                /* update the new version */
                f_chl_config_param.xml_details.xml_version      = version_number;
                f_chl_config_param.xml_details.xml_buffer_size  = size;
                f_chl_config_param.xml_details.xml_buffer       = data_buffer;
                f_chl_config_param.xml_details.xml_parsed_size  = 0U;

                MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_XML_PARSING_INPROGRESS);
            }
            else
            {
                MDM_LOG_INFO1(("No change in XML version"));
            }
        }
        else
        {
            /* nop */
        }
    }
    else
    {
        *version_changed = true;
    }

    /* close the file if open */
    if(0U != object_tag)
    {
        APIOfsObjectClose(object_tag);
    }

#endif /* CMCF_CHL_XML_PARSING */

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetNextRecord
 *****************************************************************************/
 /*!
 *  \brief          This function will be called by CM to get records from XML file
 *                  The return value will be valid incase of record is present in XML.
 *                  if all record has read by CM, then NULL will be returned
 *
 *  \param[in]      none
 *
 *  \return         void * -> if read is success
 *                  NULL   -> record read is over from XML
 *****************************************************************************/
static void* MDM_CHL_GetNextRecord(void)
{
    void*                           rt_record       = NULL;
#ifdef CMCF_CHL_XML_PARSING
    MDM_INT_STATUS                  status          = MDM_INT_STATUS_NOT_OK;
    SYSTEMUTIL_XML_NamedNodeMap_t   attribute_list  = NULL;
    SYSTEMUTIL_XML_Node_t           node            = NULL;
    const uint8_t *                 node_value      = NULL;
    SYSTEMUTIL_XML_Node_t           element_node    = NULL;
    MDM_IP_SERVICE_REF              triplet_info;
#endif

    MDM_DECLARE_FUNCTION("MDM_CHL_GetNextRecord");
    MDM_LOG_FN_ENTRY();

#ifdef CMCF_CHL_XML_PARSING
    while(f_chl_config_param.xml_details.num_services_parsed < f_chl_config_param.xml_details.num_services_in_xml)
    {
        if(NULL != record_info.media_info[0].uri)
        {
            SYSTEMSTRING_Destroy(record_info.media_info[0].uri);
        }

        if(record_info.dvb_triplet)
        {
            SYSTEMLOCATOR_Delete(record_info.dvb_triplet);
        }

        /* assign default value by doing memeset */
        memset(&record_info, 0x00, sizeof(record_info));

        if( NULL != (node = SYSTEMUTIL_XML_NodeList_item(
                                                f_chl_config_param.xml_details.service_list,
                                                f_chl_config_param.xml_details.num_services_parsed)))
        {
            rt_record = &record_info;

            if( NULL == (node_value = MDM_CHL_GetChildElementValue(node, (const uint8_t*)"activationDateTime")))
            {
                MDM_LOG_ERROR(("failed to extract date and time"));
            }
            else
            {
                MDM_LOG_INFO1(("activationDateTime:%s", node_value));

                record_info.activation_dateTime = (uint16_t)MDM_Utils_Atoi((char*)node_value);
            }

            if( NULL == (element_node = MDM_CHL_GetElement((SYSTEMUTIL_XML_Element_t)node, (const uint8_t*)"StaticImageFileDetailsType")))
            {
                MDM_LOG_ERROR(("failed to extract dvbtriplet"));
            }
            if( NULL == (node_value = MDM_CHL_GetChildElementValue(element_node, (const uint8_t*)"sourcefilename")))
            {
                MDM_LOG_ERROR(("failed to extract date and time"));
            }
            else
            {
                MDM_LOG_INFO1(("XML url:%s", node_value));

                status = MDM_Utils_CreateString(
                                (uint8_t *)"eng",
                                (uint8_t*)node_value,
                                (&(record_info.media_info[0].uri)));

                if(MDM_INT_STATUS_OK != status)
                {
                    MDM_LOG_ERROR(("failed to create system string for URL"));
                }
            }

            if( NULL == (element_node = MDM_CHL_GetElement((SYSTEMUTIL_XML_Element_t)node, (const uint8_t*)"dvbTriplet")))
            {
                MDM_LOG_ERROR(("failed to extract dvbtriplet"));
            }
            else if( NULL == (attribute_list = SYSTEMUTIL_XML_Node_getAttributes(element_node)))
            {
                MDM_LOG_ERROR(("failed to extract dvbtriplet attribute"));
            }
            else
            {
                node_value = MDM_CHL_GetNodeValueByAttribute(attribute_list, (const uint8_t*)"networkId");
                triplet_info.onid = (uint16_t)MDM_Utils_Atoi((char*)node_value);

                node_value = MDM_CHL_GetNodeValueByAttribute(attribute_list, (const uint8_t*)"tsId");
                triplet_info.tsid = (uint16_t)MDM_Utils_Atoi((char*)node_value);

                node_value = MDM_CHL_GetNodeValueByAttribute(attribute_list, (const uint8_t*)"serviceId");
                triplet_info.sid = (uint16_t)MDM_Utils_Atoi((char*)node_value);

                if(MDM_INT_STATUS_OK != MDM_CHL_CreateServiceLocatror(
                                                    &triplet_info,
                                                    &(record_info.dvb_triplet)))
                {
                    MDM_LOG_ERROR(("create locator failed"));
                }
                else
                {
                    /* we got one record and then quit loop */
                    status = MDM_INT_STATUS_OK;
                }
                MDM_LOG_INFO1(("ONID:%u TSID:%u SID:%u", triplet_info.onid, triplet_info.tsid, triplet_info.sid));
            }
        }
        else
        {
            MDM_LOG_ERROR(("failed to read next node xml"));
        }

        if(NULL != attribute_list)
        {
            SYSTEMUTIL_XML_NamedNodeMap_free(attribute_list);
            attribute_list = NULL;
        }

        ++f_chl_config_param.xml_details.num_services_parsed;

        /* we got a valid record. so we quit loop. otherwise we can get another record from xml */
        if(MDM_INT_STATUS_OK == status)
        {
            break;
        }
    }
    if (f_chl_config_param.xml_details.num_services_parsed == f_chl_config_param.xml_details.num_services_in_xml)
    {
        MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_XML_PARSING_INPROGRESS);
    }

#else
    if(MDM_INT_STATUS_OK == MDM_XML_GetNextRecord(
                                    f_chl_config_param.xml_details.xml_buffer,
                                    f_chl_config_param.xml_details.xml_buffer_size,
                                    (MDM_Utils_RECORD_CB)MDM_CHL_XmlCallback,
                                    &(f_chl_config_param.xml_details.xml_parsed_size)))
    {
        MDM_LOG_INFO1(("got record"));
        rt_record = &record_info;
    }
    else
    {
        MDM_LOG_INFO1(("xml read over"));
        MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_XML_PARSING_INPROGRESS);
    }
#endif /* CMCF_CHL_XML_PARSING */

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (rt_record);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_XmlCallback
 *****************************************************************************/
 /*!
 *  \brief          This function will be registered with  MDM utils,
 *                  to get a next single record based on image mask provided,
 *                  by application while configuring MDM.
 *
 *  \param[in]      service_details -  This is a structure which is keeping onis,
 *                  tsid,sid,image mask,activation time and url details.
 *
 *  \return         MDM_INT_STATUS
 *****************************************************************************/
MDM_INT_STATUS MDM_CHL_XmlCallback(void* service_details)
{
    SERVICE_LOGO_INFO * service_logo_info = service_details;
    MDM_IP_SERVICE_REF  triplet_info;
    MDM_INT_STATUS      mdm_status  = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CHL_XmlCallback");
    MDM_LOG_FN_ENTRY();

    if(service_logo_info)
    {
        MDM_LOG_INFO1(("onid:%u tsid:%u sid:%u url:%s time:%u image_type:%u",
                    service_logo_info->onid,
                    service_logo_info->tsid,
                    service_logo_info->sid,
                    service_logo_info->url,
                    service_logo_info->activation_dateTime,
                    service_logo_info->sub_type));

        triplet_info.onid   = service_logo_info->onid;
        triplet_info.tsid   = service_logo_info->tsid;
        triplet_info.sid    = service_logo_info->sid;

        if((uint32_t)(f_chl_config_param.localization_info->data_config->minor_type.asset_details.image_sub_type.image_type) &
           (uint32_t)(service_logo_info->sub_type))
        {
            if(MDM_INT_STATUS_OK != MDM_CHL_CreateServiceLocatror(
                                                &triplet_info,
                                                &(record_info.dvb_triplet)))
            {
                MDM_LOG_ERROR(("create locator failed"));
            }
            else if(MDM_INT_STATUS_OK != MDM_Utils_CreateString(
                                                    (uint8_t *)"eng",
                                                    (uint8_t*)service_logo_info->url,
                                                    (&(record_info.media_info[0].uri))))
            {
                MDM_LOG_ERROR(("failed to create system string for URL"));
                SYSTEMLOCATOR_Delete(record_info.dvb_triplet);
            }
            else
            {
                record_info.activation_dateTime = service_logo_info->activation_dateTime;
                record_info.image_mask = service_logo_info->sub_type;
                mdm_status = MDM_INT_STATUS_OK;
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

#ifdef CMCF_CHL_XML_PARSING
/*****************************************************************************
 *  Function Name : MDM_CHL_NodeGetChildNode
 *****************************************************************************/
/*!
 *  \brief     This function will extract the first child node based on given
 *             child name node
 *
 *  \param[in]      nodeptr -> parent node <parent>
 *  \param[in]      child_node_name -> which node we want to extract under parent node
 *
 *  \return         SYSTEMUTIL_XML_Node_t -> child node will be returned
 *****************************************************************************/
static SYSTEMUTIL_XML_Node_t MDM_CHL_NodeGetChildNode(
                                        SYSTEMUTIL_XML_Node_t   nodeptr,
                                        const uint8_t*          child_node_name)
{
    SYSTEMUTIL_XML_Node_t   test_node;
    const uint8_t*          test_name;

    MDM_DECLARE_FUNCTION("MDM_CHL_NodeGetChildNode");
    MDM_LOG_FN_ENTRY();

    test_node = SYSTEMUTIL_XML_Node_getFirstChild(nodeptr);

    while (test_node != NULL)
    {
        test_name = SYSTEMUTIL_XML_Node_getNodeName(test_node);

        if (test_name != NULL)
        {
            if (strcmp((const char*)test_name, (const char *)child_node_name) == 0)
            {
                break;
            }
        }

        test_node = SYSTEMUTIL_XML_Node_getNextSibling(test_node);
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return test_node;
}

/*****************************************************************************
 *  Function Name : MDM_CHL_IsFileVersionChanged
 *****************************************************************************/
 /*!
 *  \brief          This function will be called by CM to check the version of
 *                  XML.
 *
 *  \param[in]      xmlFile         - file name of xml which we got from source &
 *                                    which we need to open as well
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_LoadDocument(const uint8_t*  xmlFile)
{
    MDM_INT_STATUS  status = MDM_INT_STATUS_NOT_OK;
    UBYTE *         file_base = NULL;
    OBJ_TAG         object_tag;
    ULONG           size;

    MDM_DECLARE_FUNCTION("MDM_CHL_LoadDocument");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("xmlFile:%s", xmlFile));

    if(OK != APIOfsObjectOpenSync(xmlFile, (UBYTE *)"r", &file_base, &size, &object_tag))
    {
        MDM_LOG_ERROR(("failed to open obj in sync"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_ParseBuffer(
                                                (const uint8_t *) file_base,
                                                &(f_chl_config_param.xml_details.chl_doc),
                                                f_chl_config_param.xml_details.chl_context))
    {
        MDM_LOG_ERROR(("xml parse buffer failed "));
    }
    else
    {
        status = MDM_INT_STATUS_OK;
        if(OK != APIOfsObjectClose(object_tag))
        {
            MDM_LOG_ERROR(("ofs obj close failed"));
        }
    }

    MDM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetNodeValueByAttribute
 *****************************************************************************/
/*!
 *  \brief     This function is used to extract the attribute value of given node
 *
 *              example <node_list attribute1="90" attribute2="17" attribute3="86"/>
 *
 *  \param[in]      attribute_list  -> node which we want to extract attribute (like <node_list> )
 *  \param[in]      attribute       -> attribute name which we want to extract like(attribute1)
 *
 *  \return         uint8_t -> attribute value will be returned in string format
 *****************************************************************************/
static const uint8_t * MDM_CHL_GetNodeValueByAttribute(
                                    SYSTEMUTIL_XML_NamedNodeMap_t   attribute_list,
                                    const uint8_t*                  attribute)
{
    const uint8_t *         node_value = NULL;
    SYSTEMUTIL_XML_Node_t   attribute_node;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetNodeValueByAttribute");
    MDM_LOG_FN_ENTRY();

    if(NULL == (attribute_node = SYSTEMUTIL_XML_NamedNodeMap_getNamedItem(
                                                                    attribute_list,
                                                                    attribute)))
    {
        MDM_LOG_ERROR(("get %s failed",attribute));

    }
    else if( NULL == (node_value = SYSTEMUTIL_XML_Node_getNodeValue(attribute_node)))
    {
        MDM_LOG_ERROR(("get node value failed"));
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (node_value);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetChildElementValue
 *****************************************************************************/
/*!
 *  \brief     This function will be used to get the value of given node
 *
 *             The following function assumes a node structure of the following sort:
 *             <parent>
 *                 <element_1>Text1</element_1>
 *                 <element_2>Text2</element_2>
 *                 <element_3>Text3</element_3>
 *             </parent>
 *
 *  \param[in]      nodeptr -> immediate parent node <parent>
 *  \param[in]      nodeptr -> text of node which we want to extract like <element_1>
 *
 *  \return         uint8_t* -> value of the <element_1> node
 *****************************************************************************/
static const uint8_t* MDM_CHL_GetChildElementValue(
                                    SYSTEMUTIL_XML_Node_t   nodeptr,
                                    const uint8_t*          name)
{
    SYSTEMUTIL_XML_Node_t node;
    SYSTEMUTIL_XML_Node_t child_node;
    const uint8_t*        value = NULL;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetChildElementValue");
    MDM_LOG_FN_ENTRY();

    node = MDM_CHL_NodeGetChildNode(nodeptr, name);

    if (node != NULL)
    {
        if (SYSTEMUTIL_XML_Node_getNodeType(node) == eELEMENT_NODE)
        {
            child_node = SYSTEMUTIL_XML_Node_getFirstChild((SYSTEMUTIL_XML_Node_t)node);

            if (child_node != NULL)
            {
                if (SYSTEMUTIL_XML_Node_getNodeType(child_node) == eTEXT_NODE)
                {
                    value = SYSTEMUTIL_XML_Node_getNodeValue(child_node);
                }
            }
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return value;
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetElement
 *****************************************************************************/
/*!
 *  \brief          we will be having more child nodes under a parent. Using this
 *                  function, we can extract any one of the child under a parent
 *
 *  \param[in]      element  -> parent node
 *  \param[in]      tag_name -> the child node tag_name which we want.
 *
 *  \return         SYSTEMUTIL_XML_Node_t -> child node will be returned based on given tag
 *****************************************************************************/
static SYSTEMUTIL_XML_Node_t MDM_CHL_GetElement(
                                        SYSTEMUTIL_XML_Element_t element,
                                        const uint8_t*           tag_name)
{
    SYSTEMUTIL_XML_Node_t       element_node    = NULL;
    SYSTEMUTIL_XML_NodeList_t   element_node_list;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetElement");
    MDM_LOG_FN_ENTRY();

    if( NULL == (element_node_list = SYSTEMUTIL_XML_Element_getElementsByTagName(
                                                                                element,
                                                                                tag_name)))
    {
        MDM_LOG_ERROR(("failed to read tag"));
    }
    else if( NULL == (element_node = SYSTEMUTIL_XML_NodeList_item(
                                                            element_node_list,
                                                            0)))
    {
        MDM_LOG_ERROR(("failed to read node list item"));
    }
    SYSTEMUTIL_XML_NodeList_free(element_node_list);

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (element_node);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetNodeMemory
 *****************************************************************************/
/*!
 *  \brief          This function will be called by xml util to get memory for
 *                  all xml nodes
 *
 *  \param[in]      size  -> xml node size
 *
 *  \return         void * -> allocated memory buffer will be returned
 *****************************************************************************/
static void *MDM_CHL_GetNodeMemory(uint32_t size)
{
    void*   mdm_alloc_ptr = NULL;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetNodeMemory");
    MDM_LOG_FN_ENTRY();

    MDM_CTRL_AllocateMemory(size, (void**)&mdm_alloc_ptr);

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (mdm_alloc_ptr);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_FreeNode
 *****************************************************************************/
/*!
 *  \brief          This function will be called by xml util to free the xml memory
 *                  which was allocated previously
 *
 *  \param[in]      mdm_alloc_ptr  -> xml node memory
 *
 *  \return         SYSTEM_STATUS ->
 *                              OK if success
 *                              NOT_OK if failure
 *****************************************************************************/
static SYSTEM_STATUS MDM_CHL_FreeNode(void* mdm_alloc_ptr)
{
    SYSTEM_STATUS sys_status = NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CHL_FreeNode");
    MDM_LOG_FN_ENTRY();

    if(MDM_INT_STATUS_NOT_OK == MDM_CTRL_FreeMemory(mdm_alloc_ptr))
    {
        sys_status = OK;
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
    return (sys_status);
}
#endif

/*****************************************************************************
 *  Function Name : MDM_CHL_CreateServiceLocatror
 *****************************************************************************/
/*!
 *  \brief          This function used to create service locator based on given
 *                  onid, tsid and sid
 *
 *  \param[in]      triplet_info  -> parent node
 *  \param[out]     values -> the child node tag_name which we want.
 *
 *  \return         MDM_INT_STATUS_OK -> if successful creation of system string
 *                  MDM_INT_STATUS_NOT_OK -> error case
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_CreateServiceLocatror (
                                        MDM_IP_SERVICE_REF*     triplet_info,
                                        SYSTEMLOCATOR_Handle*   values )
{
    SYSTEMLOCATOR_Handle    sys_locator_handle;
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CHL_CreateServiceLocatror");
    MDM_LOG_FN_ENTRY();

    if(SYSTEMLOCATOR_STATUS_OK !=
                        SYSTEMLOCATOR_CreateEmpty(
                                SYSTEMLOCATOR_PROTOCOL_DVB,
                                SYSTEMLOCATOR_TYPE_SERVICE,
                                &sys_locator_handle))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
    }
    else if (SYSTEMLOCATOR_SetIntegerProperty(sys_locator_handle,
                            SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,
                            (uint32_t)triplet_info->onid) != SYSTEMLOCATOR_STATUS_OK)
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }

    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                        (uint32_t)triplet_info->onid))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                        (uint32_t)triplet_info->tsid))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else if (SYSTEMLOCATOR_STATUS_OK !=
                SYSTEMLOCATOR_SetIntegerProperty(
                        sys_locator_handle,
                        SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                        (uint32_t)triplet_info->sid))
    {
        MDM_LOG_ERROR(("SYSTEMLOCATOR_SetIntegerProperty failed"));
    }
    else
    {
        *values = sys_locator_handle;
        mdm_status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
   return mdm_status;
}

/*****************************************************************************
 *  Function Name : MDM_CHL_StorageCallback
 *****************************************************************************/
 /*!
 *  \brief          This function delete all logo information like Directory,
 *                  Index file & Config and proceed with set configuration
 *
 *  \param[in]       payload - which has asset property and it may be logo
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
void  MDM_CHL_StorageCallback(
                        MDM_STORAGE_TYPE    storage_type,
                        MDM_STORAGE_STATE   storage_state,
                        MDM_STORAGE_EVENT   storage_event)
{
    uint32_t                    msg_event;
    MDM_PL_STORAGE_STATUS       pl_storage;

    MDM_DECLARE_FUNCTION("MDM_CHL_StorageCallback");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("storage_type:%d storage_state:%d",
                        storage_type,
                        storage_state));

    if (MDM_STORAGE_TYPE_HDD == storage_type)
    {
        switch(storage_state)
        {
            case MDM_STORAGE_STATE_PVR: /* hdd is connected */
            {
                msg_event = MDM_INT_EV_VALIDATE_DB_FILE;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_CHL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                MDM_PostEventToMDM(msg_event, NULL, 0U);
            }
            break;

            case MDM_STORAGE_STATE_DISCONNECT: /* hdd is removed */
            case MDM_STORAGE_STATE_SUSPEND:    /* hdd is going to get formated */
            case MDM_STORAGE_STATE_OFF:
            {
                msg_event = MDM_INT_EV_STORAGE_STATUS;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_CHL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                pl_storage.storage_status = MDM_SOURCE_STORAGE_STATUS_INACTIVE;
                pl_storage.sub_storage_state = storage_state;  

                MDM_PostEventToMDM(msg_event, &pl_storage, sizeof(pl_storage));
            }
            break;

            case MDM_STORAGE_STATE_ON:
            {
                msg_event = MDM_INT_EV_STORAGE_STATUS;

                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_CHL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

                /* post message to mdm to mark storage status as active */
                pl_storage.storage_status   = MDM_SOURCE_STORAGE_STATUS_ACTIVE;

                /* post this message to CM. so that Session status will be marked as RUNNING */
                MDM_PostEventToMDM(msg_event, &pl_storage, sizeof(pl_storage));

                /* we should not access any globle variable in XTV callback as faced below issue
                 * earlier chl_awaiting_status was used and posted corresponding msg to mdm task.
                 * but we faced time sync issue b/w mdm and xtv. Assume, MDM wokeup from update
                 * timer and it requested spin up. In this time storage_state is MDM_STORAGE_STATUS_INACTIVE.
                 * then mdm will try to set chl_awaiting_status as MDM_CHL_STORAGE_AWAITING_FOR_DOWNLOAD_START.
                 * before seting waiting status, xtv gave SPIN up notification. In thise case, if we use
                 * chl_awaiting_status here, we will not post any msg as MDM did not set value of chl_awaiting_status.
                 * To avoid this stuck, we are posting message to mdm task
                 */
                msg_event = MDM_INT_EV_STORAGE_PENDING_ACTIVITES;
                MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_CHL);
                MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW);
                MDM_PostEventToMDM(msg_event, NULL, 0);
            }
            break;

            default:
                break;
        }
    }

    switch (storage_event)
    {
        case MDM_STORAGE_EVENT_DELDIR_SUCCESS:
        {
            msg_event = MDM_INT_EV_DELETE_DIR_COMPLETE;

            MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_CHL);
            MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_LOW);
            MDM_PostEventToMDM(msg_event, NULL, 0U);
        }
        break;

        case MDM_STORAGE_EVENT_DELDIR_FAILED:
        {
            /* suspend cache manager incase of directory delete failed */
            msg_event = MDM_INT_EV_STORAGE_STATUS;

            MDM_SET_CLIENT_TYPE(msg_event, (uint32_t)MDM_CM_CLIENT_TYPE_CHL);
            MDM_SET_PRIORITY(msg_event, (uint32_t)MDM_EVENT_PRIORITY_TYPE_HIGH);

            pl_storage.storage_status   = MDM_SOURCE_STORAGE_STATUS_INACTIVE;

            /* hdd suspend case */
            MDM_PostEventToMDM(msg_event, &pl_storage, sizeof(pl_storage));
        }
        break;

        default:
            break;
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetMetaData
 *****************************************************************************/
 /*!
 *  \brief          This API will return url/url list for the corresponding
 *                  service/service list which has given. Memory of the url will be
 *                  allocated by client and also caller responsiblity to
 *                  free the memory of URL( url size could be MAX_PATH_LEN).
 *
 *  \param[in]    : number_of_services      This will tell, no of services are present inside
 *                                          service_info reference
 *
 *  \param[in/out]: API_MDM_SERVICE_INFO    Reference will have service/service list
 *                                          to get url/url list
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_CHL_GetMetaData(
                            API_MDM_METADATA_CONFIG *   data_config,
                            API_MDM_METADATA_INFO *     data_acq_info)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_NOT_OK;
    uint32_t                loop_index  = 0U;
    uint32_t                num_binds   = 4;
    MDM_DBE_BIND            bind_value[4];
    DBE_BIND_INFO           bind_info;
    MDM_DBE_RETRIVAL_INFO   retrieve_info;
    MDM_CHL_TOC_SCHEMA      dbe_toc_data  = {0};
    CU_CONTENT_TYPE         type;
    CU_CONTENT_SOURCE       source;
    SYSTEM_STATUS           status = SYSTEMLOCATOR_STATUS_FAILED;
    API_MDM_DATA_INFO *     data_info;
    SERVICE_REF             serv_ref;

    MDM_DECLARE_FUNCTION("MDM_CHL_GetMetaData");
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
    else if( (NULL == f_chl_config_param.dbe_handle) ||
             (NULL == f_chl_config_param.toc_db_handle))
    {
        MDM_LOG_ERROR(("db file not initialised"));
    }
    else if(!( MDM_SE_IsStorageActive(f_chl_config_param.cfg_info.common.toc_storage_type) &&
               MDM_SE_IsStorageActive(f_chl_config_param.cfg_info.common.image_storage_type)))
    {
        MDM_LOG_ERROR(("Storage is not active"));
    }
    else
    {
        mdm_status  = MDM_INT_STATUS_OK;
        data_info   = data_acq_info->data_info;

        for(loop_index = 0U; loop_index < data_acq_info->num_locators; ++loop_index)
        {
            status = CU_GetContentType(data_info[loop_index].locator_details.type.content.content_id,&type);
            if (OK != status )
            {
                 MDM_LOG_ERROR(("failed to Get content type %x",status));
                 mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                 break;
            }

            status = CU_GetContentSource(data_info[loop_index].locator_details.type.content.content_id,&source);
            if (OK != status )
            {
                 MDM_LOG_ERROR(("failed to Get content source %x",status));
                 mdm_status = MDM_INT_STATUS_INVALID_PARAM;
                 break;
            }

            if( (CU_CONTENT_TYPE_SERVICE != type) ||
                (CU_CONTENT_SOURCE_LOCAL != source))
            {
                MDM_LOG_ERROR(("Invalid type has given type:%u source:%u",type,source));
                break;
            }
            status = CU_GetContentReference(data_info[loop_index].locator_details.type.content.content_id,
                                            CU_GET_REF_TYPE_SERVICE_REF,
                                            &serv_ref,
                                            sizeof(serv_ref));
            if (OK != status )
            {
                 MDM_LOG_ERROR(("MDM failed to decode service ref from CU %x",status));
                 break;
            }

            MDM_LOG_INFO1(("Request info ONID:%u TSID:%u SID:%u IMAGE_MASK:%u",
                                                serv_ref.original_network_id,
                                                serv_ref.transport_stream_id,
                                                serv_ref.service_id,
                                                data_config->image_mask));

            bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[0].value.integer = serv_ref.original_network_id;

            bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[1].value.integer = serv_ref.transport_stream_id;

            bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[2].value.integer = serv_ref.service_id;

            bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
            bind_value[3].value.integer = data_config->image_mask;

            bind_info.num_binds = num_binds;
            bind_info.binds     = bind_value;

            if(NULL == data_info[loop_index].data)
            {
                MDM_LOG_ERROR(("null pointer passed"));
            }
            /* bind image status flag key */
            else if(MDM_INT_STATUS_OK == MDM_DBE_ExecBind(
                                                f_chl_config_param.toc_db_handle,
                                                &bind_info,
                                                (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET))
            {
                /* initialise the variable which we are going to use only */
                dbe_toc_data.asset_size     = 0U;
                dbe_toc_data.download_url   = NULL;

                retrieve_info.db_file_type  = MDM_DBE_FILE_TYPE_TOC;
                retrieve_info.output_data   = &dbe_toc_data;

                /* execute a qury to get particular record and from that extract asset_size */
                if(MDM_INT_STATUS_OK == MDM_DBE_Execute(
                                                 f_chl_config_param.dbe_handle,
                                                 f_chl_config_param.toc_db_handle,
                                                 (uint16_t)MDM_DB_GET_DATA_BY_TRIPLET,
                                                 &retrieve_info))
                {
                    /* incase of CHL I way, toc asset_size will be zero. Because all images
                     * are built in image. */
                    if( (MDM_CHL_TYPE_I_WAY == f_chl_config_param.chl_type) &&
                        (NULL != dbe_toc_data.download_url))
                    {
                        if(NULL != dbe_toc_data.download_url)
                        {
                            sprintf(
                                 (char *)data_info[loop_index].data,
                                 (char *)dbe_toc_data.download_url);
                            MDM_LOG_INFO1(("MDM url:%s", data_info[loop_index].data));
                        }
                    }
                    else if( (MDM_CHL_TYPE_II_WAY == f_chl_config_param.chl_type) &&
                             (dbe_toc_data.asset_size != 0U ))
                    {
                       /* in CHL II way, we should download all images and asset size should will be updated
                        * once image got stored into storage. so we must check asset size */
                       sprintf(
                            (char *)data_info[loop_index].data,
                            "%s://%s%s%08X",
                            f_chl_config_param.cfg_info.common.image_storage_type,
                            MDM_CHL_IMAGE_DIRECTORY_NAME,URL_SLASH_CHAR,
                            dbe_toc_data.row_id);
                       MDM_LOG_INFO1(("MDM url:%s", data_info[loop_index].data));
                    }
                    else
                    {
                        /* update client data size as Zero. So that they will understand this
                         * particular url failure */
                        data_info[loop_index].size = 0U;
                       MDM_LOG_INFO1(("NO URL"));
                    }
                    /* free the memory which has allocated in sql callback */
                    MDM_CTRL_FreeMemory(dbe_toc_data.download_url);
                }
            }
            else
            {
                /* nothing to do */
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_SourceStatusCallback
 *****************************************************************************/
 /*!
 *  \brief          Handles the source status change notification.
 *                  If request for Images or toc and images is pending because of source
 *                  being unvailable at the time of request, the same should be
 *                  resumed once the source is active
 *
 *  \param[in]       status - source status - active/inactive
 *
 *  \return         NONE
 *
 *****************************************************************************/
static void MDM_CHL_SourceStatusCallback(MDM_CM_INT_STATE status)
{
    MDM_DECLARE_FUNCTION("MDM_CHL_SourceStatusCallback");
    MDM_LOG_FN_ENTRY();

    if(MDM_CM_INT_STATE_SUSPEND == status)
    {
        MDM_LOG_INFO1(("CHL suspended because of source"));
    }
    else
    {
        MDM_LOG_INFO1(("CHL collection status for source:%u", f_chl_config_param.chl_collection_status));

        if( (f_chl_config_param.chl_collection_status == MDM_CM_DOWNLOAD_TYPE_IMAGES) ||
            (f_chl_config_param.chl_collection_status == MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES))
        {
            if(f_chl_config_param.is_storage_hdd && f_chl_config_param.spin_down_status)
            {
                MDM_LOG_INFO1(("spin Up requested"));
                /* request HDD to Spin up to handle the change in configuration parameters */
                MDM_SE_ChangeStorageStatus(MDM_CHL_STORAGE_SPIN_UP);
                f_chl_config_param.spin_down_status = false;
            }
            if(MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state)
            {
                MDM_CM_StartDownload(
                                f_chl_config_param.bg_session_handle,
                                f_chl_config_param.chl_collection_status);

                /* reset the collection as we have taken action for Ethernet removal */
                f_chl_config_param.chl_collection_status = MDM_CM_DOWNLOAD_TYPE_UNDEF;
            }
            else
            {
                f_chl_config_param.chl_awaiting_status = MDM_CHL_STORAGE_AWAITING_FOR_DOWNLOAD_START;
                MDM_LOG_INFO1(("waiting for storage to on and need to start download"));
            }
        }
        else
        {
            MDM_LOG_INFO1(("Not required to do collection collection status:%u",
                                                    f_chl_config_param.chl_collection_status));
        }
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_NotificationFromCM
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by CM to inform the client's IDLE
 *                  time out. This api will be registered with CM during start download
 *                  and this api will wait for IDLE time upto 45 mins. If it reaches the
 *                  45 mins, then CHL got struck somewhere. so, restart the entire CHL
 *                  collection
 *
 *  \param[in]      data - This void* will be holding the IDLE timeout of CHL
 *
 *  \param[in]      notify_type - this is for rescue timer handling
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_CHL_NotificationFromCM(
                                void *                      data,
                                MDM_CM_NOTIFY_CLIENT_TYPE   notify_type)
{
    ULONG no_activity_time = 0U;
    MDM_CM_CLIENT_TYPE_STATUS    *file_acquired;
    MDM_INT_STATUS       mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_CHL_NotificationFromCM");
    MDM_LOG_FN_ENTRY();

    if(NULL != data)
    {
        switch(notify_type)
        {
            case MDM_CM_NOTIFY_CLIENT_TYPE_RESCUE_TIMER:
            {
                no_activity_time = *((ULONG*)data);

                MDM_LOG_INFO1(("CHL did not do any activities for the past %lu secs", no_activity_time));

                /* if there is no activity for the past 45 mins, we will restart the entire CHL collection */
                if(no_activity_time >= MDM_CHL_MAX_IDLE_TIMEOUT)
                {
                    MDM_LOG_ERROR(("Restarting CHL collection"));
                    MDM_CHL_RestartCollection( );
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
                    mdm_status = MDM_CHL_HandleHttpHeaderForTOC(file_acquired);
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
 *  Function Name : MDM_CHL_HandleHttpHeaderForTOC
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
static MDM_INT_STATUS MDM_CHL_HandleHttpHeaderForTOC(void *data)
{
    MDM_INT_STATUS       status = MDM_INT_STATUS_OK;
    MDM_CM_TOC_INFO*     toc_session_info = NULL;
    MDM_CM_CLIENT_TYPE_STATUS    *header_acquired = (MDM_CM_CLIENT_TYPE_STATUS*)data; /* data has to be decided */
    uint32_t responsecode = 0;

    MDM_DECLARE_FUNCTION("MDM_CHL_HandleHttpHeaderForTOC");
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
 *  Function Name : MDM_CHL_RestartCollection
 *****************************************************************************/
 /*!
 *  \brief  This api used to restart the entire CHL collection. If this api called
 *          then CHL is struck somewhere for the past 45 mins (MDM_CHL_MAX_RESCUE_TIMER_TIMEOUT).
 *          This api will be registered with CM during start download and this api will wait for
 *          IDLE time upto 45 mins. If it reaches the 45 mins, then CHL got struck somewhere.
 *          so, restart the entire CHL collection. This api needs to do complete clean up activities.
 *
 *          1. Cancel the timer if it is registered
 *          2. Free the cmdc data which was allocated for TOC
 *          3. Close the database(for db clean up activity).Because we need to validate the db as well
 *          4. register timer re-start CHL collection. This will act like UPDATE timer case
 *          5. Should not delete the Background session handle here. Because if the retry failed, still we will get
 *             notification from CM to restart CHL collection
 *
 *  \return         void
 *****************************************************************************/
static void MDM_CHL_RestartCollection(void)
{
    MDM_CHL_ALARM*  alarm_handle = NULL;
    MDM_INT_STATUS  mdm_status  = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_CHL_RestartCollection");
    MDM_LOG_FN_ENTRY();

    /* if alaram is registerd, then cancel that as well */
    if(f_chl_config_param.alarm_handle)
    {
        SYSTEMALARM_Cancel(f_chl_config_param.alarm_handle);

        /* if memory has given for alaram, then free those memory*/
        if(f_chl_config_param.alarm_payload.client_user_tag)
        {
            MDM_CTRL_FreeMemory((void*)f_chl_config_param.alarm_payload.client_user_tag);
            f_chl_config_param.alarm_payload.client_user_tag = 0U;
        }
        /* reset the alaram handle to avaoid further handling */
        f_chl_config_param.alarm_handle = 0U;
    }

    /* close the db . because the error could be related to database as well.*/
    MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);
    MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);

    f_chl_config_param.toc_db_handle = NULL;
    f_chl_config_param.cfg_db_handle = NULL;

    /* mark status as timer set. so that we can start download with cache manager */
    MDM_SET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_TIMER_SET);

    /* reset the validation done flag. so that we can validate db once again */
    MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_VALIDATE_DB_DONE);

    /* call cm to clear all kind of internal data structure memory (linked list) */
    MDM_CM_ClearSessionData(f_chl_config_param.bg_session_handle);

    /* reset xml details for channel logo I way */
    memset(&f_chl_config_param.xml_details, 0x00, sizeof(MDM_CHL_XML_DETAILS));

    if(f_chl_config_param.is_storage_hdd && f_chl_config_param.spin_down_status)
    {
        MDM_LOG_INFO1(("spin Up requested"));
        /* request HDD to Spin up to handle the change in configuration parameters */
        MDM_SE_ChangeStorageStatus(MDM_CHL_STORAGE_SPIN_UP);
        f_chl_config_param.spin_down_status = false;
    }
    if(MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state)
    {
        mdm_status = MDM_CHL_ValidateDBFiles( );

        if(MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_DB_CORRUPTED))
        {
            /* once db corrupted, then all rescue process will be handled by  MDM_CHL_ValidateDBFiles */
            MDM_LOG_ERROR(("db corrupted found by rescue timer"));
        }
        else
        {
            mdm_status = MDM_CTRL_AllocateMemory(sizeof(MDM_CHL_ALARM), (void**)&alarm_handle);

            if(NULL != alarm_handle)
            {
                f_chl_config_param.alarm_payload.client_type     = (uint32_t) MDM_CM_CLIENT_TYPE_CHL;
                f_chl_config_param.alarm_payload.client_user_tag = (uint32_t)alarm_handle;
                alarm_handle->evt_msg                            = (uint32_t)MDM_TIMER_EVENTS_CHECK_FOR_UPDATES;
                alarm_handle->session_handle                     = (uint32_t)MDM_CM_INVALID_SESSION_HANDLE;

                /* post timer after 300 milli seconds. once the timer fired, the UPDATE flow
                 * will be taken and continued */
#ifdef ENABLE_LP64_SUPPORT
                mdm_status = MDM_Alarmset(MDM_CHL_MAX_RESCUE_TIMER_TIMEOUT,
                                          (uintptr_t)&f_chl_config_param.alarm_payload,
                                          &f_chl_config_param.alarm_handle,
                                          (SYSTEMALARM_Callback)MDM_AlarmCallback);

#else
                mdm_status = MDM_Alarmset(MDM_CHL_MAX_RESCUE_TIMER_TIMEOUT,
                                          (uint32_t)&f_chl_config_param.alarm_payload,
                                          &f_chl_config_param.alarm_handle,
                                          (SYSTEMALARM_Callback)MDM_AlarmCallback);
#endif /* ENABLE_LP64_SUPPORT */
            }
        }
    }
    else
    {
        f_chl_config_param.chl_awaiting_status = MDM_CHL_STORAGE_AWAITING_TO_RESTART_COLLECTION;
        MDM_LOG_INFO1(("waiting for storage to on and need to ReStart entire collection"));
    }

    /* for pc lint warning */
    mdm_status = mdm_status;
    MDM_LOG_FN_EXIT(mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_StartImageDownload
 *****************************************************************************/
 /*!
 *  \brief  This api is used to start the CHL collection with CM. This api will take
 *          care of all use cases like source(Ethernet) status(active/Inactive),
 *          Storage(HDD) status(active/Inactive). This will be called below situations
 *
 *          1. Application configured all input and there is no active feature runing with CM
 *          2. MDM_CLIENT_Common_StartPendingCollection ( ) will post a msg to CHL if it is
 *             scheduled in pending list due to some other feature(like TNL) took priority.
 *****************************************************************************/
static MDM_INT_STATUS MDM_CHL_StartImageDownload(void)
{
    MDM_INT_STATUS  status  = MDM_INT_STATUS_NOT_OK;
    uint8_t         is_any_change_in_region = false;

    MDM_DECLARE_FUNCTION("MDM_CHL_StartImageDownload");
    MDM_LOG_FN_ENTRY();

    /* CHL has registerd timer for update and in this case, CHL Region id got changed.
     * So, before start timer, we should cancel the updat timer. Otherwise muliple instance
     * will be started from CHL client side */
    if(f_chl_config_param.alarm_handle)
    {   /* cancel the timer */
        SYSTEMALARM_Cancel(f_chl_config_param.alarm_handle);

        /* if memory has given for alaram, then free those memory*/
        if(f_chl_config_param.alarm_payload.client_user_tag)
        {
            MDM_CTRL_FreeMemory((void*)f_chl_config_param.alarm_payload.client_user_tag);
            f_chl_config_param.alarm_payload.client_user_tag = 0U;
        }
        /* reset the alaram handle to avaoid further handling */
        f_chl_config_param.alarm_handle = 0U;
    }

    if(f_chl_config_param.is_storage_hdd && f_chl_config_param.spin_down_status)
    {
        MDM_LOG_INFO1(("spin Up requested"));
        /* request HDD to Spin up to handle the change in configuration parameters */
        MDM_SE_ChangeStorageStatus(MDM_CHL_STORAGE_SPIN_UP);
        f_chl_config_param.spin_down_status = false;
    }

    if( (MDM_STORAGE_STATUS_INACTIVE != f_chl_config_param.storage_state) &&
        (MDM_INT_STATUS_OK == MDM_SE_AnaylseStorage(f_chl_config_param.cfg_info.common.toc_storage_type)))
    {
        status = MDM_CHL_ValidateDBFiles( );
        if(MDM_INT_STATUS_OK == status)
        {
            status = MDM_CHL_ProcessCacheConfiguration(
                                f_chl_config_param.localization_info,&is_any_change_in_region);

            /* very first box boot up time, CHL will set all existing cfg param with CM through MDM_CHL_SetCfgFileDataToCM( )
             * Anyway, CHL should check with CMDC for any service list changes. so force fully we are asking CHL to
             * start logo collection by using boot up mask */
            if( (MDM_INT_STATUS_OK == status) && (false == is_any_change_in_region) &&
                (!(MDM_IS_FLAG_SET(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_FIRST_BOX_BOOT_UP))))
            {
                /* if there is no changes in region, then return the status as NOT_OK.
                 * if we return OK, then caller of this api will start download unnecessarily.
                 * To avoid that , return status is being returned as NOT_OK */
                status = MDM_INT_STATUS_NOT_OK;
                MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_FIRST_BOX_BOOT_UP);
            }
        }
    }
    else
    {
        /* storage should be accesed after SAM init .
         * delay this activity untill notification */
        f_chl_config_param.storage_state        = MDM_STORAGE_STATUS_INACTIVE;
        f_chl_config_param.chl_awaiting_status  = MDM_CHL_STORAGE_AWAITING_FOR_CONFIG;
        status = MDM_INT_STATUS_NOT_OK;
    }

    if(MDM_INT_STATUS_OK == status)
    {
        if(MDM_INT_SOURCE_STATUS_INACTIVE == MDM_CM_RetrieveSourceStatus( ))
        {
            f_chl_config_param.chl_collection_status = MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES;
            MDM_LOG_INFO1(("Source is inactive download_type:%u", f_chl_config_param.chl_collection_status));
        }
        else
        {
            status = MDM_CM_StartDownload(
                                    f_chl_config_param.bg_session_handle,
                                    MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES);

            /* if start download failed, then spin down the HDD */
            if(MDM_INT_STATUS_OK != status)
            {
                MDM_LOG_ERROR(("CM Start download failed "));
            }
        }
    }

    MDM_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *  Function Name : MDM_CHL_UpdateDownloadStatus_cbk
 *****************************************************************************/
 /*!
 *  \brief          This function is used to update the status_flags from
 *                  MDM_IMAGE_STATUS_REMOVED To MDM_IMAGE_STATUS_TO_BE_DELETED
 *                  based on ONID,TSID,SID and image type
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
static MDM_INT_STATUS MDM_CHL_UpdateDownloadStatus_cbk(
                                            void*                       toc_data,
                                            MDM_IMAGE_DOWNLOAD_STATUS   update_download_status)
{
    MDM_CHL_TOC_SCHEMA* toc_schema;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_DBE_BIND        bind_value[6];
    uint32_t            num_binds = 6;
    DBE_BIND_INFO       bind_info;
    uint32_t            status_flags;
    uint16_t            image_dl_status = (uint16_t)MDM_IMAGE_STATUS_REMOVED;
    uint16_t            query_statement = (uint16_t)MDM_DB_UPDATE_RECORD;

    MDM_DECLARE_FUNCTION("MDM_CHL_UpdateDownloadStatus_cbk");
    MDM_LOG_FN_ENTRY();

    if(toc_data)
    {
        toc_schema = ((MDM_DBE_RETRIVAL_INFO *)toc_data)->output_data;

        bind_value[0].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[0].value.integer = toc_schema->asset_size;

        status_flags = toc_schema->status_flags;

        /* Reset the REMOVE status from staus_flags */
        status_flags = status_flags & (~image_dl_status);

        /* set the TO BE DELETED status. so that cache manager will take next record to delete */
        status_flags = status_flags | ((uint16_t)update_download_status);

        bind_value[1].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[1].value.integer = (uint32_t)status_flags;

        bind_value[2].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[2].value.integer = toc_schema->onid;

        bind_value[3].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[3].value.integer = toc_schema->tsid;

        bind_value[4].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[4].value.integer = toc_schema->sid;

        bind_value[5].type          = MDM_BIND_TYPE_INTEGER;
        bind_value[5].value.integer = toc_schema->image_type;

        bind_info.num_binds = num_binds;
        bind_info.binds     = bind_value;

        /* bind image status flag key */
        mdm_status = MDM_DBE_ExecBind(
                                f_chl_config_param.toc_db_handle,
                                &bind_info,
                                query_statement);

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            /* execute a qury to update asset_size and image downloaded status */
            mdm_status = MDM_DBE_Execute(
                                 f_chl_config_param.dbe_handle,
                                 f_chl_config_param.toc_db_handle,
                                 query_statement,
                                 NULL);
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_CHL_DeleteNonUpdatableRecord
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
static MDM_INT_STATUS MDM_CHL_DeleteNonUpdatableRecord(
                                            void*    toc_record_info,
                                            uint8_t*  image_uri)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO   bind_info = {0};
    MDM_DBE_BIND    bind_value[1];
    uint32_t        num_bind        = 1;
    uint16_t        query_statement = (uint16_t)MDM_DB_DELETE_ROW_BY_DOWNLOAD_URL;

    MDM_DECLARE_FUNCTION("MDM_CHL_DeleteNonUpdatableRecord");
    MDM_LOG_FN_ENTRY();

    bind_value[0].type          = MDM_BIND_TYPE_STRING;
    bind_value[0].value.string  = image_uri;
    bind_value[0].length        = strlen(image_uri);

    MDM_LOG_INFO1(("----> DELETE RECORD of %s\n",image_uri));


    bind_info.num_binds = num_bind;
    bind_info.binds     = bind_value;


        /* bind image status flag key */
    mdm_status = MDM_DBE_ExecBind(
                     f_chl_config_param.toc_db_handle,
                    &bind_info,
                    query_statement);


    if(MDM_INT_STATUS_OK == mdm_status)
    {
        /* execute a qury to delete row based on download url */
        mdm_status = MDM_DBE_Execute(
                     f_chl_config_param.dbe_handle,
                     f_chl_config_param.toc_db_handle,
                     query_statement,
                     NULL);
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_UpdateRecordStatus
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
static MDM_INT_STATUS MDM_CHL_UpdateRecordStatus(
                                            MDM_IMAGE_DOWNLOAD_STATUS  old_image_dl_status,
                                            MDM_IMAGE_DOWNLOAD_STATUS  new_image_dl_status,
                                            MDM_CM_SESSION_TYPE        session_type)
{
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_INVALID_PARAM;
    DBE_BIND_INFO   bind_info;
    MDM_DBE_BIND    bind_value[2];
    uint32_t        num_bind        = 2;
    uint16_t        query_statement = (uint16_t)MDM_DB_UPDATE_RECORD_STATUS;

    MDM_DECLARE_FUNCTION("MDM_CHL_UpdateRecordStatus");
    MDM_LOG_FN_ENTRY();

    /* incase CM wants to remove the REMOVE status from all records, then load the proper
     * query statement and value which we have reset in toc record */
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
                                f_chl_config_param.toc_db_handle,
                                &bind_info,
                                query_statement);

        if(MDM_INT_STATUS_OK == mdm_status)
        {   /* execute a qury to mark all records as download failed */
           mdm_status = MDM_DBE_Execute(
                                 f_chl_config_param.dbe_handle,
                                 f_chl_config_param.toc_db_handle,
                                 query_statement,
                                 NULL);
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_IsTocBuildingRequired
 *****************************************************************************/
 /*!
 *  \brief          This function is callback register with cache Manager
 *                  It is handled in VOD Client .Here in CHL client it is a stub .
 *  \param[in/out]  is_toc_required - returns true/false
 *
 *****************************************************************************/
static void MDM_CHL_IsTocBuildingRequired(bool*    is_toc_required)
{

   *is_toc_required = TRUE;

}

#ifdef ENABLE_LINUXFS_SUPPORT
static MDM_INT_STATUS MDM_CHL_Mountstorage(UBYTE *mount_path)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    STORAGE_PARTITIONS_INFO partition_info = {0};
    FS_MOUNT_OPTIONS_INFO mount_data = {0};
    uint32_t mount_fs_size = 1; /*Expictly set default value to 1*/
    uint32_t mount_flag = FS_MOUNT_OPTION_NONE;
    uint8_t partition_size[MAX_FS_MOUNT_OPTION_INFO_LENGTH] = {0};
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;

    if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_OpenFile(
                (char*)MDM_CONFIG_FILE,
                &config_handle))
    {
        if (SYSTEMCONFIG_STATUS_OK != 
                SYSTEMCONFIG_GetIntegerValue(config_handle,
                    MDM_CHL_CSN_FEATURE_CONFIG,
                    MDM_CHL_CSN_MOUNT_FS_SIZE,
                    (uint32_t *)&mount_fs_size))
        {
            MDM_LOG_WARN(("Failed to read MDM_CHL_CSN_MOUNT_FS_SIZE, using default value mount_fs_size = %d",mount_fs_size));
        }

        if (SYSTEMCONFIG_STATUS_OK != SYSTEMCONFIG_CloseFile(config_handle))
        {
            MDM_LOG_FATAL(("Failed to close config file"));
        }
    }

    partition_info.fs_type = OFS_STORAGE_TYPE_TMP_FS;   /* Storage type is TMPFS */
    mount_flag = FS_MOUNT_READ_WRITE;                   /* Read and write flag for mount */
    (void)snprintf((char *)partition_size, MAX_FS_MOUNT_OPTION_INFO_LENGTH, "size=%dm", mount_fs_size);
#ifdef SAFEC_LIB_SUPPORT
    strncpy_s((char *)mount_data.size, MAX_FS_MOUNT_OPTION_INFO_LENGTH, (char *)partition_size, strlen(partition_size));
#else
    strncpy((char *)mount_data.size, (char *)partition_size, strlen(partition_size));   /* Setting the size to mount data */
#endif /* SAFEC_LIB_SUPPORT */
    mount_data.options = FS_MOUNT_OPTION_MEM_SIZE;      /* As we are setting only size as option, i am setting flag to mem size */

    if (OK == APIMountStoragePartition(mount_path, &partition_info, mount_flag, &mount_data))
    {
        mdm_status = MDM_INT_STATUS_OK;
    }
    MDM_LOG_INFO1(("MDM_CHL_Mountstorage, mount path = [%s] : mdm_status = [%d]", mount_path, mdm_status));
}
#endif

#ifdef MDM_MOCK_ENABLED

void Test_GetRowCount(uint32_t *row_count, MDM_FILE_TYPE file_type)
{
    MDM_INT_STATUS      status      = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("Test_GetRowCount");
    MDM_LOG_FN_ENTRY();

    if(row_count)
    {
        *row_count = 0U;

        if(file_type == MDM_FILE_TYPE_BFS_TOC)
        {
            status = MDM_DBE_GetRowCount(
                                f_chl_config_param.toc_db_handle,
                                row_count,
                                MDM_DB_ROWCNT);
        }
        else
        {
            status = MDM_DBE_GetRowCount(
                                f_chl_config_param.cfg_db_handle,
                                row_count,
                                MDM_DB_CFG_ROWCNT);
        }
    }

    MDM_LOG_FN_EXIT(status);
}

void Test_GetMonitorAlaramHandle(uint32_t *monitor_handle)
{
    MDM_DECLARE_FUNCTION("Test_GetMonitorAlaramHandle");
    MDM_LOG_FN_ENTRY();

    *monitor_handle = f_chl_config_param.alarm_handle;

    MDM_LOG_INFO1(("Alarm Handle:%u",f_chl_config_param.alarm_handle));

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

void Test_CleanProcess( )
{

    MDM_DBE_CONFIG  dbe_config = {0};
    uint32_t        session_handle;
    MDM_LOCALIZATION_INFO*  localization_info;
    MDM_LOCALIZATION_INFO*  temp_next;

    MDM_DECLARE_FUNCTION("Test_CleanProcess");
    MDM_LOG_FN_ENTRY();

#if 1
    MDM_DBE_Execute(
             f_chl_config_param.dbe_handle,
             f_chl_config_param.cfg_db_handle,
             MDM_DB_CFG_DELETE,
             NULL);

    MDM_DBE_Execute(
             f_chl_config_param.dbe_handle,
             f_chl_config_param.toc_db_handle,
             MDM_DB_DELETE,
             NULL);

    session_handle =
            MDM_GET_SESSION_HANDLE(
                        MDM_CM_CLIENT_TYPE_CHL,
                        MDM_CM_SESSION_TYPE_TOC,
                        0x00,0x00,0x00);

    if(MDM_INT_STATUS_OK == MDM_CM_DestroySession(session_handle))
    {
        f_chl_config_param.bg_session_handle = MDM_CM_INVALID_SESSION_HANDLE;
    }

    f_chl_config_param.row_unique_val = 1U;

    localization_info = f_chl_config_param.localization_info;

    while(localization_info)
    {
        temp_next = localization_info->next;
        MDM_CTRL_FreeMemory(localization_info->data_config);
        MDM_CTRL_FreeMemory(localization_info->config_info);
        MDM_CTRL_FreeMemory(localization_info);
        localization_info = temp_next;
    }

    f_chl_config_param.localization_info = NULL;

#else

    MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);

    MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);

    MDM_DBE_Term( );

    dbe_config.max_number_of_db_files = 2;

    MDM_DBE_Init(&dbe_config);

    MDM_CHL_OpenDBFiles( );
#endif /* if 0 */

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


void Test_CleanAllDB( )
{

    MDM_DBE_CONFIG  dbe_config = {0};
    MDM_LOCALIZATION_INFO*  localization_info;
    MDM_LOCALIZATION_INFO*  temp_next;

    MDM_DECLARE_FUNCTION("Test_CleanAllDB");
    MDM_LOG_FN_ENTRY();

    MDM_DBE_CloseDB(f_chl_config_param.cfg_db_handle);
    MDM_DBE_CloseDB(f_chl_config_param.toc_db_handle);

    f_chl_config_param.toc_db_handle = NULL;
    f_chl_config_param.cfg_db_handle = NULL;

    MDM_RESET_FLAG(f_chl_config_param.boot_up_mask_value, (uint32_t)MDM_CHL_VALIDATE_DB_DONE);

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}



void Test_SetMaxRecordCount(uint32_t max_record)
{
    MDM_DECLARE_FUNCTION("Test_SetMaxRecordCount");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

void Test_Retrive_data( void* service_info,
                        void* retrieve_info)
{
}

void Test_GetRetryAlaramHandle(uint32_t *retry_handle)
{

    MDM_DECLARE_FUNCTION("Test_GetRetryAlaramHandle");
    MDM_LOG_FN_ENTRY();

    *retry_handle = f_chl_config_param.alarm_handle;

    MDM_LOG_INFO1(("retry_handle:%u",f_chl_config_param.alarm_handle));

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}
void Test_CHL_SetBoxBootUpType(bool box_boot_up_type)
{
    f_chl_config_param.is_box_boot = box_boot_up_type;

    if(box_boot_up_type)
    {
        f_chl_config_param.bg_session_handle = MDM_CM_INVALID_SESSION_HANDLE;
    }
}

void Test_CHL_ChangeConfigParams(bool IsOneWay)
{
    f_chl_config_param.chl_type = MDM_CHL_TYPE_UNDEF;

    if(IsOneWay)
    {
        f_chl_config_param.cfg_info.index_config.index_source_type = API_MDM_RETRIEVAL_SOURCE_MHC;
        f_chl_config_param.cfg_info.common.retrieval_mode = 2;

        memset(f_chl_config_param.cfg_info.common.toc_storage_type, 0x00, MDM_MAX_STORAGE_TYPE_LEN);

        memset(f_chl_config_param.cfg_info.common.image_storage_type, 0x00, MDM_MAX_STORAGE_TYPE_LEN);

        sprintf(f_chl_config_param.cfg_info.common.toc_storage_type, "%s","ffs");
        sprintf(f_chl_config_param.cfg_info.common.image_storage_type, "%s","file");

    }
    else
    {
        f_chl_config_param.cfg_info.index_config.index_source_type = API_MDM_RETRIEVAL_SOURCE_CMDC;
        f_chl_config_param.cfg_info.common.retrieval_mode = 1;

        memset(f_chl_config_param.cfg_info.common.toc_storage_type, 0x00, MDM_MAX_STORAGE_TYPE_LEN);

        memset(f_chl_config_param.cfg_info.common.image_storage_type, 0x00, MDM_MAX_STORAGE_TYPE_LEN);

        sprintf(f_chl_config_param.cfg_info.common.toc_storage_type, "%s","hdd");
        sprintf(f_chl_config_param.cfg_info.common.image_storage_type, "%s","hdd");
    }
}

void Test_CHL_FreeXmlDocument(void)
{
    MDM_LOCALIZATION_INFO*  localization_info;
    MDM_LOCALIZATION_INFO*  temp_next;

#ifdef CMCF_CHL_XML_PARSING
    if(NULL != f_chl_config_param.xml_details.service_list)
    {
        SYSTEMUTIL_XML_NodeList_free(f_chl_config_param.xml_details.service_list);
        f_chl_config_param.xml_details.service_list = NULL;
        f_chl_config_param.xml_details.num_services_in_xml = 0U;
        f_chl_config_param.xml_details.num_services_parsed = 0U;
    }

    if(NULL != f_chl_config_param.xml_details.chl_doc)
    {
        /* free the old document data */
        SYSTEMUTIL_XML_Document_free(f_chl_config_param.xml_details.chl_doc);
        f_chl_config_param.xml_details.chl_doc = NULL;
    }
#endif /* CMCF_CHL_XML_PARSING */

}

#endif /* MDM_MOCK_ENABLED */

