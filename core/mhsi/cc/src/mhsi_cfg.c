/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :MHSI
*  Task/Module Name    :Configuration
*  File Name           :mhsi_cfg.c
*  Author              :Sairam G
*  Originated          :19/07/2010
*
*  Description         :Configurations for MHSI Component.
*
******************************************************************************/
/* ANSI includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdio.h>
#include <string.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"

/* API Includes */
#include "apimhc.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/* Intermodule includes */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_log.h"
#include "mhsi_cc_partition.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"

#define MHSI_CFG_DUAL_MEMORY             (2U)
#define MHSI_CFG_KB_TO_BYTES             (1024U)
#define MHSI_CFG_ACQUISITION_DIRECTORY   "/mhsi_db/"

extern bool f_mhsi_cc_partition_clear_on_available;
static MHSI_CFG_ALL_INFO f_mhsi_cfg_params;
bool f_cfg_storage_info;
bool f_cfg_min_depth;

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
#define MHSI_CFG_PATH_MAX_VALUE 32
uint8_t  mhsi_cfg_path[MHSI_CFG_PATH_MAX_VALUE];
uint32_t mhsi_total_memory;
#endif

/******************************************************************************
 *  Function Name : MHSI_ReadConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function initializes the configuration parameters of MHSI.
 *
 *  \param[in]     void
 *  \param[out]    void
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CFG_ReadConfigValues(void)
{
    MHSI_CFG_ALL_INFO   mhsi_cfg_params;
    MHSI_INT_STATUS     status = MHSI_INT_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    MHSI_INT_FILE_TYPE  file_type = MHSI_INT_FILE_TYPE_SERVICE;
    uint32_t            source_type;
    bool                flag = false;
    uint8_t             total_memory[MHSI_CFG_STORAGE_KEY_SIZE];
    uint8_t             path[MHSI_CFG_STORAGE_KEY_SIZE];
#ifdef MHSI_FS_POSIX_USED
    uint8_t             dcmp_path[MHSI_CFG_STORAGE_KEY_SIZE];
    uint8_t             temp_path[MHSI_CFG_STORAGE_KEY_SIZE];
#endif
    uint8_t             size[MHSI_CFG_STORAGE_KEY_SIZE];
    uint8_t             partition_type[MHSI_CFG_STORAGE_KEY_SIZE];
    uint8_t             tmp_char_arr_1[MHSI_CFG_STORAGE_KEY_SIZE];
    uint8_t             tmp_char_arr_2[MHSI_CFG_STORAGE_KEY_SIZE];
    uint8_t             ii;
    uint32_t            string_len = 0U;
    bool                is_valid_app_pid = false;

    MHSI_DECLARE_FUNCTION("MHSI_CFG_ReadConfigValues");
    MHSI_LOG_FN_ENTRY();

    memset(&mhsi_cfg_params, 0, sizeof(MHSI_CFG_ALL_INFO));

    sys_status = SYSTEMCONFIG_OpenFile(
                                       (char*)MHSI_CONFIG_FILE,
                                       &config_handle);

    if (sys_status != SYSTEMCONFIG_STATUS_OK)
    {
        MHSI_LOG_FATAL(("Failed to open config file"));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        do
        {
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     MAX_EVENT_DB_HOURS,
                                                     &(mhsi_cfg_params.config_db_hours.max_event_db_hours)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_EVENT_DB_HOURS"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     MAX_EXT_EVENT_DB_HOURS,
                                                     &(mhsi_cfg_params.config_db_hours.max_ext_evt_db_hours)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_EXT_EVENT_DB_HOURS"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }


            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     MIN_EVENT_DB_HOURS,
                                                     &(mhsi_cfg_params.config_db_hours.min_event_db_hours)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MIN_EVENT_DB_HOURS"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                f_cfg_min_depth = true;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     MIN_EXT_EVENT_DB_HOURS,
                                                     &(mhsi_cfg_params.config_db_hours.min_ext_evt_db_hours)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MIN_EXT_EVENT_DB_HOURS"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     ENABLE_GROUP_DB,
                                                    &(mhsi_cfg_params.config_db_hours.enable_group_db)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer ENABLE_GROUP_DB"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     BINXML_SCHEMA_DYNAMIC,
                                                     &(mhsi_cfg_params.binxml_schema_dynamic)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer BINXML_SCHEMA_DYNAMIC"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     MHSI_INTERMEDIATE_SERV_DB,
                                                     &(mhsi_cfg_params.use_intermediate_serv_db)))
            {
                MHSI_LOG_FATAL(("Failed to get config bool MHSI_INTERMEDIATE_SERV_DB"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SCHEDULE_DEPTH_CONFIG,
                                                     MHSI_STATIC_STRING_DB,
                                                     &(mhsi_cfg_params.use_static_string_db)))
            {
                MHSI_LOG_WARN(("Failed to get config bool MHSI_STATIC_STRING_DB"));
                mhsi_cfg_params.use_static_string_db = false;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     CACHE_CONFIG,
                                                     MHSI_INTERMEDIATE_SERV_DB_FOR_SVC_CACHE,
                                                     &(mhsi_cfg_params.use_intermediate_serv_db_for_svc_cache)))
            {
                MHSI_LOG_FATAL(("Failed to get config bool MHSI_INTERMEDIATE_SERV_DB_FOR_SVC_CACHE"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     RMD_DB_CONFIG,
                                                     MHSI_USE_RMD_DB,
                                                     &(mhsi_cfg_params.use_rmd_db)))
            {
                MHSI_LOG_WARN(("Failed to get config bool MHSI_USE_RMD_DB"));
                mhsi_cfg_params.use_rmd_db = false;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     RMD_DB_CONFIG,
                                                     MHSI_USE_RMD_STRING_DB,
                                                     &(mhsi_cfg_params.use_rmd_string_db)))
            {
                MHSI_LOG_WARN(("Failed to get config bool MHSI_USE_RMD_STRING_DB"));
                mhsi_cfg_params.use_rmd_string_db = false;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     STRING_DB_CONFIG,
                                                     MHSI_DEFAULT_LANG_STRING_DB_SUPPORT,
                                                     &(mhsi_cfg_params.def_lang_string_db_suport)))
            {
                MHSI_LOG_WARN(("Failed to get config bool MHSI_DEFAULT_LANG_STRING_DB_SUPPORT"));
                mhsi_cfg_params.def_lang_string_db_suport = false;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SOURCE_CONFIG,
                                                     MHSI_USE_SERVICE_KEY_AS_REF,
                                                     &(mhsi_cfg_params.use_service_key_reference)))
            {
                MHSI_LOG_FATAL(("Failed to get config bool MHSI_USE_SERVICE_KEY_AS_REF"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SEARCH_CONFIGURATION,
                                                     MHSI_SORT_BY_LCN_OVER_SERVICE_INDEX,
                                                     &(mhsi_cfg_params.sort_by_lcn_over_serice_index)))
            {
                MHSI_LOG_FATAL(("Failed to get config bool MHSI_SORT_BY_LCN_OVER_SERVICE_INDEX"));
                mhsi_cfg_params.sort_by_lcn_over_serice_index = false; 
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SEARCH_CONFIGURATION,
                                                     SEARCH_TEMP_DB_SIZE,
                                                     &(mhsi_cfg_params.search_temp_db_size)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer SEARCH_TEMP_DB_SIZE"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK ==
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SOURCE_CONFIG,
                                                     MHSI_SOURCE_TYPE,
                                                     &source_type))
            {
                switch(source_type)
                {
                    case MHSI_INT_FILE_SOURCE_TYPE_MHC:
                    {
                        mhsi_cfg_params.source_type = MHSI_INT_FILE_SOURCE_TYPE_MHC;
                    }
                    break;

                    default:
                    {
                        MHSI_LOG_ERROR(("Source Type Not Handled"));
                    }
                    break;
                }
                MHSI_LOG_INFO1(("MHSI_SOURCE_TYPE %u", mhsi_cfg_params.source_type));
            }
            else
            {
                MHSI_LOG_FATAL(("Failed to get config integer MHSI_SOURCE_TYPE"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     MHC_CONFIG,
                                                     MHSI_VALID_APP_PID,
                                                     &is_valid_app_pid))
            {
                MHSI_LOG_FATAL(("Failed to get boolean value MHSI_VALID_APP_PID"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Read Application PID and ID only if the value MHSI_VALID_APP_PID_AND_ID is true */
            if (true == is_valid_app_pid)
            {
#ifdef ENABLE_MHSI_DROID_SUPPORT
                /* MHSI_APPLICATION_DROID_PID will be defined in project config */
                mhsi_cfg_params.application_pid = MHSI_APPLICATION_DROID_PID;
#else
                if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MHC_CONFIG,
                                                         MHSI_APPLICATION_PID,
                                                         &(mhsi_cfg_params.application_pid)))
                {
                    MHSI_LOG_FATAL(("Failed to get config integer MHSI_APPLICATION_PID"));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
#endif
                MHSI_LOG_INFO1(("MHSI_CFG_ReadConfigValues MHSI_APPLICATION_PID 0x%X\n", mhsi_cfg_params.application_pid));
            }
            else
            {
                MHSI_LOG_INFO1(("Not reading MHSI_APPLICATION_PID as the flag MHSI_VALID_APP_PID is set to false"));
                mhsi_cfg_params.application_pid = MHC_API_INVALID_PID;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHC_CONFIG,
                                                     MHSI_APPLICATION_ID,
                                                     &(mhsi_cfg_params.application_id)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MHSI_APPLICATION_ID"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                                    SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                                 MHC_CONFIG,
                                                                 MHSI_APPLICATION_BLOCK_SIZE,
                                                                (uint32_t *)&(mhsi_cfg_params.app_block_size)))
            {
                MHSI_LOG_INFO1(("Failed to get config integer MHSI_APPLICATION_BLOCK_SIZE"));
                mhsi_cfg_params.app_block_size = 0;
            }

            string_len = MHSI_MAX_APPLICATION_NAME_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               MHC_CONFIG,
                                               MHSI_APPLICATION_NAME,
                                               &string_len,
                                               (char *)&(mhsi_cfg_params.application_name[0])))
            {
                MHSI_LOG_FATAL(("Failed to get MHSI_APPLICATION_NAME"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHC_CONFIG,
                                                     MHC_APP_CONTAINER_ACQUISITION_TIMEOUT,
                                                     &(mhsi_cfg_params.app_container_acq_timeout)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MHC_APP_CONTAINER_ACQUISITION_TIMEOUT"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHSI_MAX_FILE_CONFIG,
                                                     MHSI_GET_MAX_FILE_CONFIG,
                                                     &(mhsi_cfg_params.max_files_to_be_acquired_at_a_time)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MHSI_MAX_FILE_CONFIG"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                MHSI_LOG_INFO1(("max_file_to_be_acquired %u ",mhsi_cfg_params.max_files_to_be_acquired_at_a_time));
            }


            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_PRICE_INFO_OCCURRENCES,
                                                     &(mhsi_cfg_params.max_occ_info.max_price_occurrence)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_PRICE_INFO_OCCURRENCES"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_AUDIO_OCCURRENCES,
                                                     &(mhsi_cfg_params.max_occ_info.max_audio_occurrence)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_AUDIO_OCCURRENCES"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_SUBTITLE_OCCURRENCES,
                                                     &(mhsi_cfg_params.max_occ_info.max_subtitle_occurrence)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_SUBTITLE_OCCURRENCES"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_PARENTAL_RATING_OCCURRENCES,
                                                     &(mhsi_cfg_params.max_occ_info.max_par_rating_occurrence)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_PARENTAL_RATING_OCCURRENCES"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_GROUP_OCCURRENCES,
                                                     &(mhsi_cfg_params.max_occ_info.max_group_occurrence)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_GROUP_OCCURRENCES"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_EVENT_TITLE_OCCURRENCES,
                                                     &(mhsi_cfg_params.max_occ_info.max_title_occurrence)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_EVENT_TITLE_OCCURRENCES"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_EVENT_SYNOPSIS_OCCURRENCES,
                                                     &(mhsi_cfg_params.max_occ_info.max_synopsis_occurrence)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_EVENT_SYNOPSIS_OCCURRENCES"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Read DB column configuration for max services */
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MAX_OCCURRENCES_CONFIG,
                                                     MAX_NUM_SERVICES_SUPPORTED,
                                                     &(mhsi_cfg_params.max_services)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MAX_NUM_SERVICES_SUPPORTED"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     MHSI_DD_CONFIG,
                                                     MHSI_KEEP_FILES_DECOMPRESSED,
                                                     &(mhsi_cfg_params.keep_always_decompressed)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MHSI_KEEP_FILES_DECOMPRESSED"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHSI_STORAGE_PARTITION_TYPE_CONFIG,
                                                     MHSI_STORAGE_PARTITION_CONFIG,
                                                     &(mhsi_cfg_params.storage_partition_type)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer MHSI_STORAGE_PARTITION_TYPE_CONFIG"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Read DB column configuration for service DB */
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     DB_COLUMN_CONFIGURATION,
                                                     SERVICE_DB,
                                                     &(mhsi_cfg_params.service_db_columns)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer SERVICE_DB"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }

            /* Read Schedule Storage Config */
            if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SCHEDULE_STORAGE_INFO,
                                                     NUMBER_OF_SCHEDULE_STORAGE_INFO,
                                                     &(mhsi_cfg_params.storage.num_info)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer NUMBER_OF_SCHEDULE_STORAGE_INFO"));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                f_cfg_storage_info = true;
            }

            if(mhsi_cfg_params.storage.num_info > MHSI_MAX_NUM_SCHEDULE_STORAGE_CONFIG)
            {
                MHSI_LOG_FATAL(("Can't handle %u storage partitions - maximum is %u",
                                mhsi_cfg_params.storage.num_info,
                                MHSI_MAX_NUM_SCHEDULE_STORAGE_CONFIG));
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                mhsi_cfg_params.is_multiple_memory = (mhsi_cfg_params.storage.num_info > 1U);
            }

            for(ii = 0U; ii < mhsi_cfg_params.storage.num_info; ii++)
            {
                string_len = MHSI_MAX_FILE_PATH_LENGTH;

                (void)snprintf((char *)total_memory,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_STORAGE_TOTAL_MEMORY,ii);
                (void)snprintf((char *)path,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_STORAGE_PATH,ii);
                (void)snprintf((char *)size,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_STORAGE_SIZE,ii);
                (void)snprintf((char *)partition_type,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_STORAGE_PARTITION_TYPE,ii);
                (void)snprintf((char *)tmp_char_arr_1,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_STORAGE_FILE_SYSTEM,ii);
                (void)snprintf((char *)tmp_char_arr_2,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_STORAGE_MAX_NUM_SEG,ii);

#ifdef MHSI_FS_POSIX_USED
                (void)snprintf((char *)dcmp_path,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_DCMP_STORAGE_PATH,ii);

                (void)snprintf((char *)temp_path,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",MHSI_TEMP_STORAGE_PATH,ii);

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   SCHEDULE_STORAGE_INFO,
                                                   (char *)dcmp_path,
                                                   &string_len,
                                                   (char *)&(mhsi_cfg_params.storage.info[ii].dcmp_path[0])))
                {
                    MHSI_LOG_FATAL(("Failed to get config string %s",dcmp_path));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                string_len = MHSI_MAX_FILE_PATH_LENGTH;


                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   SCHEDULE_STORAGE_INFO,
                                                   (char *)temp_path,
                                                   &string_len,
                                                   (char *)&(mhsi_cfg_params.storage.info[ii].temp_path[0])))
                {
                    MHSI_LOG_WARN(("Failed to get config string %s",temp_path));
                    strncpy((char *)mhsi_cfg_params.storage.info[ii].temp_path, "\0", MHSI_MAX_FILE_PATH_LENGTH);
                }

                string_len = MHSI_MAX_FILE_PATH_LENGTH;
#endif

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   SCHEDULE_STORAGE_INFO,
                                                   (char *)path,
                                                   &string_len,
                                                   (char *)&(mhsi_cfg_params.storage.info[ii].path[0])))
                {
                    MHSI_LOG_FATAL(("Failed to get config string %s",path));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    SCHEDULE_STORAGE_INFO,
                                                    (char *)size,
                                                    &(mhsi_cfg_params.storage.info[ii].size)))
                {
                    MHSI_LOG_FATAL(("Failed to get config integer %s",size));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    SCHEDULE_STORAGE_INFO,
                                                    (char *)partition_type,
                                                    (uint32_t*)&(mhsi_cfg_params.storage.info[ii].partition_type)))
                {
                    MHSI_LOG_FATAL(("Failed to get config integer %s",partition_type));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    SCHEDULE_STORAGE_INFO,
                                                    (char *)tmp_char_arr_1,
                                                    (uint32_t*)&(mhsi_cfg_params.storage.info[ii].file_system)))
                {
                    MHSI_LOG_FATAL(("Failed to get config integer %s",tmp_char_arr_1));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    SCHEDULE_STORAGE_INFO,
                                                    (char *)tmp_char_arr_2,
                                                    (uint32_t*)&(mhsi_cfg_params.storage.info[ii].max_num_segments)))
                {
                    MHSI_LOG_FATAL(("Failed to get config integer %s",tmp_char_arr_1));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }

                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                    SCHEDULE_STORAGE_INFO,
                                                    (char *)total_memory,
                                                    &(mhsi_cfg_params.storage.info[ii].total_memory)))
                {
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_IBSI_RMD)
                    MHSI_LOG_FATAL(("Failed to get config integer %s",total_memory));
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
#else
                    mhsi_cfg_params.storage.info[ii].total_memory = mhsi_cfg_params.storage.info[ii].size;
#endif
                }
                MHSI_LOG_INFO2(("Storage index %d : path = %s, size = %d, partition_type = %d, tmp_char_arr_1 = %d, tmp_char_arr_2 = %d",
                                                    ii,
                                                    mhsi_cfg_params.storage.info[ii].path,
                                                    mhsi_cfg_params.storage.info[ii].size,
                                                    mhsi_cfg_params.storage.info[ii].partition_type,
                                                    mhsi_cfg_params.storage.info[ii].file_system,
                                                    mhsi_cfg_params.storage.info[ii].max_num_segments));
#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
        strcpy((char *)mhsi_cfg_path,(const char *)mhsi_cfg_params.storage.info[0].path);
        mhsi_total_memory = mhsi_cfg_params.storage.info[0].total_memory;
#endif
            }

#ifdef ENABLE_IBSI_DECOMPRESSION_TYPE_XZ
            mhsi_cfg_params.file_type = MHSI_INT_DECOMPRESSION_MANAGER_TYPE_XZ;
#else /* Evo IBSI */
            mhsi_cfg_params.file_type = MHSI_INT_DECOMPRESSION_MANAGER_TYPE_ZLIB;
#endif

            status = MHSI_INT_STATUS_NOT_OK;

            /* dependency notifications */
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                SCHEDULE_NOTIFICATION_DEPENDENCIES,
                                                NUM_DEPENDENCIES,
                                                &(mhsi_cfg_params.num_dependency_notifications)))
            {
                MHSI_LOG_FATAL(("Failed to get config integer %s",NUM_DEPENDENCIES));
            }
            else if(MHSI_CFG_MAX_NUM_DEPENDENCY_NOTIFICATIONS < mhsi_cfg_params.num_dependency_notifications)
            {
                MHSI_LOG_ERROR(("NUM_DEPENDENCIES : CFG value %d > supported in code %d",
                                mhsi_cfg_params.num_dependency_notifications,
                                MHSI_CFG_MAX_NUM_DEPENDENCY_NOTIFICATIONS));
            }
            else
            {
                if(mhsi_cfg_params.num_dependency_notifications == 0U)
                {
                    MHSI_LOG_INFO1(("NUM_DEPENDENCIES = 0"));
                    status = MHSI_INT_STATUS_OK;
                }
                else
                {
                    for(ii = 0U; ii < mhsi_cfg_params.num_dependency_notifications; ii++)
                    {
                        (void)snprintf((char *)tmp_char_arr_1,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",NOTIFICATION_TYPE_KEY,ii);
                        (void)snprintf((char *)tmp_char_arr_2,MHSI_CFG_STORAGE_KEY_SIZE,"%s_%d",NOTIFICATION_DEPENDENCY_KEY,ii);

                        if (SYSTEMCONFIG_STATUS_OK !=
                               SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                            SCHEDULE_NOTIFICATION_DEPENDENCIES,
                                                            (char *)tmp_char_arr_1,
                                                            &(mhsi_cfg_params.dependency_notifications[ii].notification_type)))
                        {
                            MHSI_LOG_FATAL(("Failed to get config integer %s",tmp_char_arr_1));
                        }
                        else if(SYSTEMCONFIG_STATUS_OK !=
                               SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                            SCHEDULE_NOTIFICATION_DEPENDENCIES,
                                                            (char *)tmp_char_arr_2,
                                                            &(mhsi_cfg_params.dependency_notifications[ii].dependency)))
                        {
                            MHSI_LOG_FATAL(("Failed to get config integer %s",tmp_char_arr_2));
                        }
                        else
                        {
                            status = MHSI_INT_STATUS_OK;
                        }
                    }
                }
            }

        }while(flag);



        sys_status = SYSTEMCONFIG_CloseFile(config_handle);
        /* This is to set the files to acquire based on the min depth configured*/
        mhsi_cfg_params.default_files_to_be_acquired = 0U;
        while(!flag)
        {
            switch(file_type)
            {
                case MHSI_INT_FILE_TYPE_SERVICE:
                {
                    mhsi_cfg_params.default_files_to_be_acquired |= file_type;
                }
                break;

                case MHSI_INT_FILE_TYPE_EVENT:
                case MHSI_INT_FILE_TYPE_STRING:
                case MHSI_INT_FILE_TYPE_RICH_META_DATA:
                case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                {
                    if(false == mhsi_cfg_params.use_rmd_db
                                && file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA)
                    {
                        MHSI_LOG_WARN(("***Change Config File To acquire RMD DB***"));
                        break;
                    }
                    if(false == mhsi_cfg_params.use_rmd_string_db
                                && file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING)
                    {
                        MHSI_LOG_WARN(("***Change Config File To acquire RMD String DB***"));
                        break;
                    }
                    if((mhsi_cfg_params.config_db_hours.max_event_db_hours) &&
                       (mhsi_cfg_params.config_db_hours.max_event_db_hours >=
                        mhsi_cfg_params.config_db_hours.min_event_db_hours))
                    {
                        mhsi_cfg_params.default_files_to_be_acquired |= file_type;
                    }
                    else
                    {
                        MHSI_LOG_ERROR(("***Change Config File To acquire Event DB***"));
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_GROUP:
                {
                    if(mhsi_cfg_params.config_db_hours.enable_group_db)
                    {
                        mhsi_cfg_params.default_files_to_be_acquired |= file_type;
                    }
                    else
                    {
                        MHSI_LOG_WARN(("***Change Config File To acquire Group DB***"));
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
                {
                    if((mhsi_cfg_params.config_db_hours.max_ext_evt_db_hours) &&
                       ((mhsi_cfg_params.config_db_hours.max_ext_evt_db_hours) >=
                        (mhsi_cfg_params.config_db_hours.min_ext_evt_db_hours)))
                    {
                        mhsi_cfg_params.default_files_to_be_acquired |= file_type;
                    }
                    else
                    {
                        MHSI_LOG_WARN(("***Change Config File To acquire ExtEvt DB***"));
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_EVENT_BINXML:
                case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
                case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
                case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
                {
                    if (mhsi_cfg_params.binxml_schema_dynamic)
                    {
                        mhsi_cfg_params.default_files_to_be_acquired |= file_type;
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_GROUP_BINXML:
                {
                    if ((mhsi_cfg_params.binxml_schema_dynamic) &&
                        (mhsi_cfg_params.config_db_hours.enable_group_db))
                    {
                        mhsi_cfg_params.default_files_to_be_acquired |= file_type;
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
                {
                    if(true == mhsi_cfg_params.use_static_string_db
                        && file_type == MHSI_INT_FILE_TYPE_STRINGS_STATIC)
                    {
                        mhsi_cfg_params.default_files_to_be_acquired |= file_type;
                    }
                }
                break;

                case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION:
                case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
                case MHSI_INT_FILE_TYPE_STATIC:
                case MHSI_INT_FILE_TYPE_STATIC_BINXML:
                {
                    MHSI_LOG_INFO3(("0x%X: No requirement of acquiring these files Currently",
                                         file_type));
                }
                break;

                default:
                {
                    flag = true;
                    MHSI_LOG_INFO1(("Need to add this file types in CC: Files to Acquire 0x%X & PID %u",
                                     mhsi_cfg_params.default_files_to_be_acquired,
                                     mhsi_cfg_params.application_pid));
                }
                break;
            }
            /* Initially at Service: Move to Next File Type */
            file_type <<= 1;
        }
        mhsi_cfg_params.files_to_be_acquired = mhsi_cfg_params.default_files_to_be_acquired;

    }


    /* This has to be removed once it is moved to mhsi.cfg */
#ifdef MHSI_FS_POSIX_USED
    mhsi_cfg_params.immediate_retrial = false;
#else
    mhsi_cfg_params.immediate_retrial = true;
#endif

    MHSI_CFG_AssignConfigValues(&mhsi_cfg_params);

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CFG_AssignConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function assigns the values read from config file.
 *
 *  \param[in]     MHSI_CFG_ALL_INFO mhsi_cfg_params - configuration info
 *
 *****************************************************************************/
void MHSI_CFG_AssignConfigValues(const MHSI_CFG_ALL_INFO *mhsi_cfg_params)
{
    f_mhsi_cfg_params = *mhsi_cfg_params;
}


/******************************************************************************
 *  Function Name : MHSI_CFG_RetrieveInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns the information that is requested from
 *                 config file.
 *
 *  \param[in]     MHSI_CONFIG config_to_retrieve - configuration info to be
 *                     retrieved
 *  \param[out]    void* information - Info should be updated into the pointer
 *                     given
 *
 *****************************************************************************/

void MHSI_CFG_RetrieveInfo(MHSI_CONFIG config_to_retrieve, MHSI_CFG_INFO* information)
{
    MHSI_DECLARE_FUNCTION("MHSI_CFG_RetrieveInfo");
    MHSI_LOG_FN_ENTRY();

    switch(config_to_retrieve)
    {
        case MHSI_CONFIG_GET_FILES_TO_BE_ACQUIRED:
        {
            information->files_to_be_acquired = f_mhsi_cfg_params.files_to_be_acquired;
        }
        break;

        case MHSI_CONFIG_GET_SOURCE_TO_BE_USED:
        {
            information->source_type = f_mhsi_cfg_params.source_type;
        }
        break;

        case MHSI_CONFIG_GET_CONFIG_DB_HOURS:
        {
            information->config_db_hours.max_event_db_hours   = f_mhsi_cfg_params.config_db_hours.max_event_db_hours;
            information->config_db_hours.max_ext_evt_db_hours = f_mhsi_cfg_params.config_db_hours.max_ext_evt_db_hours;

            information->config_db_hours.min_event_db_hours   = f_mhsi_cfg_params.config_db_hours.min_event_db_hours;
            information->config_db_hours.enable_group_db = f_mhsi_cfg_params.config_db_hours.enable_group_db;
            information->config_db_hours.min_ext_evt_db_hours = f_mhsi_cfg_params.config_db_hours.min_ext_evt_db_hours;
        }
        break;

        case MHSI_CONFIG_GET_MAX_SEARCH_RESULTS:
        {
            information->search_temp_db_size = f_mhsi_cfg_params.search_temp_db_size;
        }
        break;

        case MHSI_CONFIG_GET_MHSI_APPLICATION_PID:
        {
            information->application_pid = f_mhsi_cfg_params.application_pid;
        }
        break;

        case MHSI_CONFIG_GET_MHSI_APPLICATION_ID:
        {
            information->application_id = f_mhsi_cfg_params.application_id;

        }
        break;

        case MHSI_CONFIG_GET_MHSI_APPLICATION_BLOCK_SIZE:
        {
            information->app_block_size = f_mhsi_cfg_params.app_block_size;

        }
        break;

        case MHSI_CONFIG_GET_KEEP_ALWAYS_DECOMPRESSED:
        {
            information->keep_always_decompressed = f_mhsi_cfg_params.keep_always_decompressed;
        }
        break;

        case MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED:
        {
            information->max_files_to_be_acquired_at_a_time = f_mhsi_cfg_params.max_files_to_be_acquired_at_a_time;
        }
        break;

        case MHSI_CONFIG_GET_BINXML_SCHEMA_DYNAMIC:
        {
            information->binxml_schema_dynamic = f_mhsi_cfg_params.binxml_schema_dynamic;
        }
        break;

        case MHSI_CONFIG_GET_IMMEDIATE_RETRIAL_ACQUISITION_FLAG:
        {
            information->immediate_retrial = f_mhsi_cfg_params.immediate_retrial;
        }
        break;

        case MHSI_CONFIG_GET_MAX_OCCURRENCE_INFO:
        {
            information->max_occ_info.max_price_occurrence      = f_mhsi_cfg_params.max_occ_info.max_price_occurrence;
            information->max_occ_info.max_audio_occurrence      = f_mhsi_cfg_params.max_occ_info.max_audio_occurrence;
            information->max_occ_info.max_subtitle_occurrence   = f_mhsi_cfg_params.max_occ_info.max_subtitle_occurrence;
            information->max_occ_info.max_par_rating_occurrence = f_mhsi_cfg_params.max_occ_info.max_par_rating_occurrence;
            information->max_occ_info.max_group_occurrence      = f_mhsi_cfg_params.max_occ_info.max_group_occurrence;
            information->max_occ_info.max_title_occurrence      = f_mhsi_cfg_params.max_occ_info.max_title_occurrence;
            information->max_occ_info.max_synopsis_occurrence   = f_mhsi_cfg_params.max_occ_info.max_synopsis_occurrence;
        }
        break;

        case MHSI_CONFIG_GET_STORAGE_PARTITION_TYPE:
        {
            information->storage_partition_type = f_mhsi_cfg_params.storage_partition_type;
        }
        break;

        case MHSI_CONFIG_GET_MHSI_APPLICATION_NAME:
        {
            strncpy((char *)&information->application_name[0], (char *)&f_mhsi_cfg_params.application_name[0], MHSI_MAX_APPLICATION_NAME_LENGTH);
        }
        break;

        case MHSI_CONFIG_GET_MHSI_FILE_TYPE:
        {
            information->file_type = f_mhsi_cfg_params.file_type;
        }

        default:
        {
            MHSI_LOG_ERROR(("Nothing To DO"));
        }
        break;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CFG_RetrieveAllInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns all the configuration information
 *
 *  \param[out]    void* information - Info should be updated into the pointer
 *                     given
 *
 *****************************************************************************/
void MHSI_CFG_RetrieveAllInfo(MHSI_CFG_ALL_INFO** information)
{
    *information = &f_mhsi_cfg_params;
}


/******************************************************************************
 *  Function Name : MHSI_CFG_RetrieveOccurrenceInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns Occurrence the configuration information
 *
 *  \param[out]     MHSI_CFG_MAX_OCCURRENCE_INFO max_occ_info - occurrence configuration
 *                     to be retrieved
 *
 *****************************************************************************/
void MHSI_CFG_RetrieveOccurrenceInfo(MHSI_CFG_MAX_OCCURRENCE_INFO  *max_occ_info)
{
    max_occ_info->max_price_occurrence      = f_mhsi_cfg_params.max_occ_info.max_price_occurrence;
    max_occ_info->max_audio_occurrence      = f_mhsi_cfg_params.max_occ_info.max_audio_occurrence;
    max_occ_info->max_subtitle_occurrence   = f_mhsi_cfg_params.max_occ_info.max_subtitle_occurrence;
    max_occ_info->max_par_rating_occurrence = f_mhsi_cfg_params.max_occ_info.max_par_rating_occurrence;
    max_occ_info->max_group_occurrence      = f_mhsi_cfg_params.max_occ_info.max_group_occurrence;
    max_occ_info->max_title_occurrence      = f_mhsi_cfg_params.max_occ_info.max_title_occurrence;
    max_occ_info->max_synopsis_occurrence   = f_mhsi_cfg_params.max_occ_info.max_synopsis_occurrence;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_RetrieveIntermediateServDBInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns info about service db status
 *
 *  \param[out]     bool - Intermediate Service DB info status
 *
 *****************************************************************************/
bool MHSI_CFG_RetrieveIntermediateServDBInfo(void)
{
    bool use_db = false;

    /* Currently we use the intermediate service database for releative search
     * queries but it can also be used to look up the service cache information
     * if configured to do so (although not fully implemented). */
    if ((true == f_mhsi_cfg_params.use_intermediate_serv_db) ||
        (true == f_mhsi_cfg_params.use_intermediate_serv_db_for_svc_cache))
    {
        use_db = true;
    }
    return use_db;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_GetMaxServicesInLineUp
 *****************************************************************************/
 /*!
 *  \brief         This function returns the maximum number of services in
 *                 the service line up.
 *
 *  \return        uint32_t - Max number of services in line up.
 *
 *****************************************************************************/
uint32_t MHSI_CFG_GetMaxServicesInLineUp(void)
{
    return f_mhsi_cfg_params.max_services;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_UsingServiceKeyReference
 *****************************************************************************/
 /*!
 *  \brief         This function returns whether MHSI is configured to use the
 *                 XSI service key as service reference. By default this is false
 *                 and will mean the DVB triplet is used as the service reference.
 *
 *  \return        bool - true if using service key reference.
 *
 *****************************************************************************/
bool MHSI_CFG_UsingServiceKeyReference(void)
{
    return f_mhsi_cfg_params.use_service_key_reference;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_SortByLCNOverServiceIndex
 *****************************************************************************/
 /*!
 *  \brief         This function returns whether MHSI is configured to use the
 *                 LCN as the parameter to sort the serah results when two results 
 *                 have same start time.By default this is false
 *
 *  \return        bool - true if using service key reference.
 *
 *****************************************************************************/
bool MHSI_CFG_SortByLCNOverServiceIndex(void)
{
    return f_mhsi_cfg_params.sort_by_lcn_over_serice_index;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_IsDefaultLangStringDbSupported
 *****************************************************************************/
 /*!
 *  \brief         This function returns whether MHSI is configured to
 *                 collect default lang string dbs.
 *                 By default this is false.
 *
 *  \return        bool - true if config is enabled 
 *                        else false.
 *
 *****************************************************************************/
bool MHSI_CFG_IsDefaultLangStringDbSupported(void)
{
    return f_mhsi_cfg_params.def_lang_string_db_suport;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_IsDefaultLangStringDbToBeCollected
 *****************************************************************************/
 /*!
 *  \brief         This function returns whether MHSI is configured to
 *                 collect default lang string dbs.
 *                 By default this is false.
 *
 *  \return        bool - true if config is enabled and pref lang is not 
 *                        same as default else false.
 *
 *****************************************************************************/
bool MHSI_CFG_IsDefaultLangStringDbToBeCollected(void)
{
    bool collect = false;
    char pref_lang[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    char default_language[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int indicator = 0;
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    if(f_mhsi_cfg_params.def_lang_string_db_suport == true)
    {
        MHSI_CC_GetDefaultLanguage(default_language);
        MHSI_CC_GetPrefLanguage(pref_lang);
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if(ERR_IS_OK(strncmp_s((const char *)pref_lang, strnlen_s(pref_lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS),
           (const char *)default_language, strnlen_s(default_language, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS), &indicator)) &&
           (indicator != 0))
#else
        if(strncmp((const char*)pref_lang, (const char*)default_language, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS-1)) != 0)
#endif
        {
            collect = true;
        }
    }
    return collect;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_RetrieveIntermediateServDBPathInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns path information about service DB
 *
 *  \param[out]     char * - Path information for intermediate service DB
 *
 *****************************************************************************/
void MHSI_CFG_RetrieveIntermediateServDBPathInfo(char *path)
{
    MHSI_CONFIG_STORAGE_INFO svc_db_storage_info;
    if(MHSI_INT_STATUS_OK == MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                                                  &svc_db_storage_info))
    {
        strncpy(path,(char*)svc_db_storage_info.path,MHSI_MAX_FILE_PATH_LENGTH);
    }
}

/*******************************************************************************
* Function Name: MHSI_CFG_IsPartitionOverrideAllowed
*******************************************************************************/
/*!
* @brief    Check conditions for allowing override of partition info.
*           only a superset of existing partitions is allowed
*
* @param[] sch_acq_info
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static bool MHSI_CFG_IsPartitionOverrideAllowed(const MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO* sch_acq_info)
{
    bool allowed = true;
    uint32_t storage_indx = 0U;
    uint32_t is_equal = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CFG_IsPartitionOverrideAllowed");
    MHSI_LOG_FN_ENTRY();

    if(!f_cfg_storage_info)
    {
        if(sch_acq_info->num_of_schedule_config > f_mhsi_cfg_params.storage.num_info)
        {
            for(storage_indx = 0U; storage_indx < f_mhsi_cfg_params.storage.num_info; storage_indx++)
            {
                MHSI_LOG_WARN(("comparing %s with %s .",
                                f_mhsi_cfg_params.storage.info[storage_indx].path,
                                sch_acq_info->schedule_depth_info[storage_indx].storage_path));

                is_equal = strncmp((char *)f_mhsi_cfg_params.storage.info[storage_indx].path,
                              (char *)sch_acq_info->schedule_depth_info[storage_indx].storage_path,
                              (strlen((const char*)f_mhsi_cfg_params.storage.info[storage_indx].path)- strlen(MHSI_CFG_ACQUISITION_DIRECTORY)));
                if(0U != is_equal)
                {
                    MHSI_LOG_WARN(("storage override allowed = false"));
                    allowed = false;
                    break;
                }
            }

            if(allowed)
            {
                MHSI_LOG_WARN(("storage override allowed = true"));
                /* we need to perform an update if new space is available */
                MHSI_CC_SetUpdateRequiredStatus(true);
            }
        }
        else
        {
            MHSI_LOG_WARN(("storage override allowed = true"));
        }
    }
    else
    {
        MHSI_LOG_WARN(("storage override allowed = true"));
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return allowed;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_OverrideConfigInfo
 *****************************************************************************/
 /*!
 *  \brief         This function overrides schedule storage information already read from the mhsi.cfg.
 *
 *  \param[in]     MHSI_CONFIG_OVERRIDE *override_info  - Config information to override.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CFG_OverrideConfigInfo(const MHSI_API_ACQUISITION_CONFIG* override_info)
{
    MHSI_INT_STATUS     status = MHSI_INT_STATUS_OK;
    uint8_t             storage_indx = 0U;
    uint32_t            num_partitions = 0U;
    MHSI_CC_INT_STATE          mhsi_current_int_state;
    MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO *sched_acqu_info;
    MHSI_DECLARE_FUNCTION("MHSI_CFG_OverrideConfigInfo");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_GetInternalState(&mhsi_current_int_state);

    switch(override_info->config_param_type)
    {
        case MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS:
        {
            MHSI_LOG_INFO1(("Overriding Schedule Depth Hours old = %d, new = %d",
                            f_mhsi_cfg_params.config_db_hours.max_event_db_hours,
                            override_info->config_param_info.max_schedule_depth_hours));

            if((override_info->config_param_info.max_schedule_depth_hours >
                f_mhsi_cfg_params.config_db_hours.max_event_db_hours))
            {
                MHSI_LOG_WARN(("Update necessary for change in MAX_SCHEDULE_DEPTH_HOURS"));
                MHSI_CC_SetUpdateRequiredStatus(true);
            }

            if(status == MHSI_INT_STATUS_OK)
            {
                /* If max schedule depth & min scheduled depth set to 0 then we've to only acquire
                   Service DB */
                if ((override_info->config_param_info.max_schedule_depth_hours < f_mhsi_cfg_params.config_db_hours.min_event_db_hours) &&
                    (override_info->config_param_info.max_schedule_depth_hours != 0U))
                {
                    status = MHSI_INT_STATUS_INVALID_PARAMETER;
                    MHSI_LOG_ERROR(("Max depth %d < Min depth %d",override_info->config_param_info.max_schedule_depth_hours,
                                                                  f_mhsi_cfg_params.config_db_hours.min_event_db_hours));
                }
                else
                {
                    f_mhsi_cfg_params.config_db_hours.max_event_db_hours =
                                override_info->config_param_info.max_schedule_depth_hours;
                }
            }
        }
        break;

        case MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS:
        {
            MHSI_LOG_INFO1(("Overriding Min Schedule Depth Hours, old = %d, new = %d",
                            f_mhsi_cfg_params.config_db_hours.min_event_db_hours,
                            override_info->config_param_info.min_schedule_depth_hours));

            if((override_info->config_param_info.min_schedule_depth_hours >
                f_mhsi_cfg_params.config_db_hours.min_event_db_hours) &&
               (!f_cfg_min_depth))
            {
                MHSI_LOG_WARN(("Update necessary for change in MIN_SCHEDULE_DEPTH_HOURS"));
                MHSI_CC_SetUpdateRequiredStatus(true);
            }

            f_mhsi_cfg_params.config_db_hours.min_event_db_hours =
                            override_info->config_param_info.min_schedule_depth_hours;

            f_cfg_min_depth = false;
        }
        break;

        case MHSI_API_CONFIG_PARAM_TYPE_PID:
        {
            MHSI_LOG_INFO1(("Overriding Application PID"));
            f_mhsi_cfg_params.application_pid= override_info->config_param_info.pid;
        }
        break;

        case MHSI_API_CONFIG_PARAM_TYPE_STORAGE_INFO:
        {
            MHSI_LOG_INFO1(("Overriding Storage Info"));

            if(NULL == override_info->config_param_info.schedule_acquisition_info)
            {
                status = MHSI_INT_STATUS_INVALID_PARAMETER;
                MHSI_LOG_ERROR(("Schedule acquisition info is NULL"));
            }
            else
            {
                sched_acqu_info = override_info->config_param_info.schedule_acquisition_info;

                if(MHSI_MAX_NUM_SCHEDULE_STORAGE_CONFIG <
                    sched_acqu_info->num_of_schedule_config)
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                    MHSI_LOG_ERROR(("Number of Schedule Config %d Exceeds max limit %d",
                                    sched_acqu_info->num_of_schedule_config,
                                    MHSI_MAX_NUM_SCHEDULE_STORAGE_CONFIG));
                }
                else
                {
                    if(MHSI_CFG_IsPartitionOverrideAllowed(sched_acqu_info))
                    {
                        num_partitions = f_mhsi_cfg_params.storage.num_info;

                        f_mhsi_cfg_params.storage.num_info =
                            sched_acqu_info->num_of_schedule_config;

                        f_mhsi_cfg_params.is_multiple_memory = (sched_acqu_info->num_of_schedule_config > 1U);

                        for(storage_indx = 0U; storage_indx < f_mhsi_cfg_params.storage.num_info; storage_indx++)
                        {
                            if((0U == override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].storage_size) ||
                               (MHSI_API_STORAGE_FILE_SYSTEM_START == override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].mhsi_storage_file_system) ||
                               (MHSI_API_STORAGE_FILE_SYSTEM_LASTVALUE == override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].mhsi_storage_file_system) ||
                               (MHSI_API_STORAGE_PARTITION_TYPE_UNDEF == override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].partition_type) ||
                               (MHSI_API_STORAGE_PARTITION_TYPE_LASTVALUE == override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].partition_type))
                            {
                                status = MHSI_INT_STATUS_INVALID_PARAMETER;
                                MHSI_LOG_ERROR(("Invailid storage parameters: index %d, size = %d, fs = %d, type = %d",
                                                storage_indx,
                                                override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].storage_size,
                                                override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].mhsi_storage_file_system,
                                                override_info->config_param_info.schedule_acquisition_info->schedule_depth_info[storage_indx].partition_type
                                                ));
                                break;
                            }
                            MHSI_LOG_INFO3(("Setting info on partition indx %d: "
                                            "path = %s, type = %d, FS = %d, size = %d, max_seg = %d",
                                             storage_indx,
                                             sched_acqu_info->schedule_depth_info[storage_indx].storage_path,
                                             sched_acqu_info->schedule_depth_info[storage_indx].partition_type,
                                             sched_acqu_info->schedule_depth_info[storage_indx].mhsi_storage_file_system,
                                             sched_acqu_info->schedule_depth_info[storage_indx].storage_size,
                                             sched_acqu_info->schedule_depth_info[storage_indx].max_num_segments));

                            if(MHSI_API_STORAGE_PARTITION_TYPE_STATIC ==
                                sched_acqu_info->schedule_depth_info[storage_indx].partition_type)
                            {
                                /* Compare override max seg value with the one in the cfg file.
                                   Only for STATIC partitions for now. */
                                if(f_mhsi_cfg_params.storage.info[storage_indx].max_num_segments
                                    < sched_acqu_info->schedule_depth_info[storage_indx].max_num_segments)
                                {
                                    MHSI_LOG_WARN(("Max num segments in STATIC partition %d exceeds previous limit %d",
                                                    sched_acqu_info->schedule_depth_info[storage_indx].max_num_segments,
                                                    f_mhsi_cfg_params.storage.info[storage_indx].max_num_segments));
                                }
                            }

                            f_mhsi_cfg_params.storage.info[storage_indx].max_num_segments =
                                sched_acqu_info->schedule_depth_info[storage_indx].max_num_segments;

                            /* assign and convert file size to bytes. */
                            f_mhsi_cfg_params.storage.info[storage_indx].size =
                                sched_acqu_info->schedule_depth_info[storage_indx].storage_size;
                            f_mhsi_cfg_params.storage.info[storage_indx].size =
                                (MHSI_CFG_KB_TO_BYTES * f_mhsi_cfg_params.storage.info[storage_indx].size);

                            f_mhsi_cfg_params.storage.info[storage_indx].partition_type =
                                sched_acqu_info->schedule_depth_info[storage_indx].partition_type;
                            f_mhsi_cfg_params.storage.info[storage_indx].file_system =
                                sched_acqu_info->schedule_depth_info[storage_indx].mhsi_storage_file_system;

                            (void)strncpy((char *)f_mhsi_cfg_params.storage.info[storage_indx].path,
                                          (char *)sched_acqu_info->schedule_depth_info[storage_indx].storage_path,
                                          sizeof(f_mhsi_cfg_params.storage.info[storage_indx].path));

                            /* check if the path ends with a '/', if not, append '/' after the path.*/
                            if('/' ==
                                f_mhsi_cfg_params.storage.info[storage_indx].path[strlen((char*)f_mhsi_cfg_params.storage.info[storage_indx].path) - 1U])
                            {
                                /* skip the '/' if path already ends with '/' */
                                (void)strncat((char *)f_mhsi_cfg_params.storage.info[storage_indx].path,
                                              MHSI_CFG_ACQUISITION_DIRECTORY + 1,
                                              sizeof(f_mhsi_cfg_params.storage.info[storage_indx].path));
                            }
                            else
                            {
                                (void)strncat((char *)f_mhsi_cfg_params.storage.info[storage_indx].path,
                                             MHSI_CFG_ACQUISITION_DIRECTORY,
                                             sizeof(f_mhsi_cfg_params.storage.info[storage_indx].path));
                            }
                        }

                        if(MHSI_INT_STATUS_OK == status)
                        {
                            if(num_partitions < sched_acqu_info->num_of_schedule_config)
                            {
                                f_mhsi_cc_partition_clear_on_available = true;
                            }
                            /* Store partitions info. */
                            status = MHSI_CC_PARTITION_SetPartitions(&f_mhsi_cfg_params.storage);
                            f_cfg_storage_info = false;
                        }
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_NOT_OK;
                        MHSI_LOG_ERROR(("Storage Info Override failed. New storage configuration should be a superset."));
                    }
                }
            }
        }
        break;

        default:
        {
            status = MHSI_INT_STATUS_INVALID_PARAMETER;
            MHSI_LOG_ERROR(("Invalid Override Type"));
        }
        break;
    }

    if((override_info->config_param_type == MHSI_API_CONFIG_PARAM_TYPE_MAX_SCHEDULE_DEPTH_HOURS) ||
       (override_info->config_param_type == MHSI_API_CONFIG_PARAM_TYPE_MIN_SCHEDULE_DEPTH_HOURS))
    {
        if ((f_mhsi_cfg_params.config_db_hours.max_event_db_hours == 0U) &&
            (f_mhsi_cfg_params.config_db_hours.min_event_db_hours == 0U))
        {
            /* Max schedule depth & min scheduled depth set to 0
               set files_to_be_acquired for SERVICE DB (Service DB, service binxml) only. */
            f_mhsi_cfg_params.files_to_be_acquired = MHSI_INT_FILE_TYPE_SERVICE;
            if(f_mhsi_cfg_params.binxml_schema_dynamic)
            {
                f_mhsi_cfg_params.files_to_be_acquired |= MHSI_INT_FILE_TYPE_SERVICE_BINXML |
                                                          MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML;
            }
        }
        else
        {
            /* Restore with default files */
            f_mhsi_cfg_params.files_to_be_acquired = f_mhsi_cfg_params.default_files_to_be_acquired;
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return status;
}

/******************************************************************************
 *  Function Name : MHSI_CFG_RetrieveScheduleStorageInfo
 *****************************************************************************/
 /*!
 *  \brief         This function retreives schedule storage information for a given storage type and index.
 *
 *  \param[in]     uint32_t indx - The storage index.
 *
 *  \param[out]    MHSI_CONFIG_STORAGE_INFO *storage_info - The storage info thus found. This is read only.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_INT_STATUS_OK - Request executed successfully.
 *                          MHSI_INT_STATUS_INFO_NOT_FOUND - Information not found.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CFG_RetrieveScheduleStorageInfo(
                                                     uint32_t indx,
                                                     MHSI_CONFIG_STORAGE_INFO *storage_info)
{
    MHSI_INT_STATUS     status = MHSI_INT_STATUS_INFO_NOT_FOUND;

    MHSI_DECLARE_FUNCTION("MHSI_CFG_RetrieveScheduleStorageInfo");
    MHSI_LOG_FN_ENTRY();

    if(indx < f_mhsi_cfg_params.storage.num_info)
    {
        *storage_info = f_mhsi_cfg_params.storage.info[indx];
        status = MHSI_INT_STATUS_OK;
    }
    else
    {
        MHSI_LOG_ERROR(("Storage Info not found: indx = %d",indx));
    }
    MHSI_LOG_FN_EXIT(status);

    return status;
}

