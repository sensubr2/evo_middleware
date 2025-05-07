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
*  Task/Module Name    :Directory Db
*  File Name           :mhsi_cc_directory_db.c
*  Author              :Pooja S
*  Originated          :20/04/2010
*
*  Description         :Handling of Directory.db File
*
******************************************************************************/

/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemstring.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/* MHSI API Includes  */
#include "apimhsi.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_sdal_if.h"
#include "mhsi_qc_iftocc.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_fmgr_if.h"
#include "mhsi_cc_directory_db.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_log.h"

bool f_is_dir_db_monitoring_enabled = true;

extern char f_mhsi_collection_changed_preferred_language[MHSI_MAX_LANG_BYTES];

static MHSI_LIST_INFO* f_mhsi_directory_db_cb_file_list = NULL;

/* directory.db file information */
MHSI_DIRECTORY_FILE_INFO f_mhsi_directory_file_info;

static void MHSI_CC_DirectoryDbCallback(
                            MHSI_QC_DIRECTORY_DB_INFO *directory_db_info);

static void MHSI_CC_GetFileType(
                            uint32_t           usage,
                            MHSI_INT_FILE_TYPE *file_type);

static MHSI_INT_STATUS MHSI_CC_SelectPrefLangForFileCollection(
                            uint8_t num_of_langs_in_db,
                            char*   lang_list_from_db,
                            char*   preferred_lang);

static bool MHSI_CC_Is_File_Compressed(char *filename);

#ifdef TEST_CODE
void printlist(void);
#endif /* TEST_CODE */

static MHSI_INT_STATUS MHSI_CheckForMaxDBConfig(
                                         uint32_t           current_date_time,
                                         uint32_t           new_file_start_date_time,
                                         MHSI_INT_FILE_TYPE file_type);

/******************************************************************************
 *  Function Name : MHSI_CC_ResetDirectoryFile
 *****************************************************************************/
 /*!
 *  \brief         This interface will initialise the direcory.db file list
 *
 *  \pre           Either MW has requested MHSI to Initialise ot Terminate
 *
 *  \post          directory file structure is initialised to default values
 *****************************************************************************/
void MHSI_CC_ResetDirectoryFile(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_ResetDirectoryFile");
    MHSI_LOG_FN_ENTRY();

    f_mhsi_directory_file_info.version = MHSI_INVALID_VERSION_NUMBER;
    f_mhsi_directory_file_info.file_handle = MHSI_INVALID_FILE_HANDLE;
    f_mhsi_directory_file_info.db_file_collection_status =
                            MHSI_CC_INT_FILE_NOT_ENABLED;
    f_mhsi_directory_file_info.directory_db_source_type =
                                                MHSI_INT_FILE_SOURCE_TYPE_START;
    f_mhsi_directory_file_info.directory_db_storage_partition_type = MHSI_API_STORAGE_PARTITION_TYPE_UNDEF;
    f_mhsi_directory_file_info.directory_db_storage_partition_indx = MHSI_CFG_STORAGE_INFO_INDX_INVALID;
    f_mhsi_directory_file_info.file_name[0] = '\0';

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

static bool MHSI_CC_Is_File_Compressed(char *filename)
{
    bool compressed = false;
    MHSI_CFG_INFO   config_info;

    /* Backward compatiiblity to support old projects */
    if(strstr((filename),".zlib") != NULL)  //|| strstr((filename),".xz") != NULL)
    {
        compressed = true;
    }
    else
    {
        MHSI_CFG_RetrieveInfo( MHSI_CONFIG_GET_MHSI_FILE_TYPE ,&config_info);
        if(config_info.file_type == MHSI_INT_DECOMPRESSION_MANAGER_TYPE_XZ)
        {
            compressed = true;
        }
        else // This should be the default value - if no compression type is passed in the mhsi.cfg
        {
            compressed = false;
        }
    }

    return compressed;
}

/******************************************************************************
 *  Function Name : MHSI_CC_DirectoryDbCallback
 *****************************************************************************/
 /*!
 *  \brief        This is the callback function that is called by QC everytime
 *                a row id details are found in the directory.db file.
 *                This is a sync call and the data can be stored on need basis.
 *                Here we store in a temp structure and later compare it with
 *                the existing info file data to find which files are modified,
 *                added or deleted to be acquired. First time, we acquire all files
 *
 *  \param[in]     directory_db_info - file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           MHSI is Initialised and Ready. Directory.db is acquired
 *
 *  \post          After directory.db is parsed and the file list will be formed
 *                 in chronological order.Depending  on the available memory the
 *                 file list will be generated and the files will be scheduled.
 *****************************************************************************/
static void MHSI_CC_DirectoryDbCallback(
                            MHSI_QC_DIRECTORY_DB_INFO *directory_db_info)
{
    MHSI_CC_FL_FILE_INFO*      new_file = NULL;
    MHSI_CFG_INFO              cfg_info;
    MHSI_INT_FILE_TYPE         file_type = MHSI_INT_FILE_TYPE_START;
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_OK;
    bool                       flag = false;
    MHSI_CONFIG_STORAGE_INFO    storage_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DirectoryDbCallback");
    MHSI_LOG_FN_ENTRY();

    directory_db_info = directory_db_info;

    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_FILES_TO_BE_ACQUIRED, &cfg_info);

    do
    {
        MHSI_CC_GetFileType(directory_db_info->usage, &file_type);
        MHSI_LOG_INFO3(("usage %u file_type 0x%X files_to_be_acquired 0x%X",
                           directory_db_info->usage,
                           file_type,
                           cfg_info.files_to_be_acquired));
        if((file_type & cfg_info.files_to_be_acquired) == 0U)
        {
            /*
             * If the incoming file type does not match with the one set by the
             * Middleware for acquisition, ignore the file
             */
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        if((f_mhsi_directory_db_cb_file_list->current_date_time == MHSI_INT_INVALID_TIME) &&
           ((file_type == MHSI_INT_FILE_TYPE_EVENT) ||
            (file_type == MHSI_INT_FILE_TYPE_STRING) ||
            (file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA) ||
            (file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING)))
        {
            f_mhsi_directory_db_cb_file_list->current_date_time =
                                            directory_db_info->start_date_time;

            MHSI_LOG_INFO3(("Current time (EPOCH) %ld",
            f_mhsi_directory_db_cb_file_list->current_date_time));
        }

        status = MHSI_CheckForMaxDBConfig(f_mhsi_directory_db_cb_file_list->current_date_time,
                                          directory_db_info->start_date_time,
                                          file_type);

        /* check if MW has configured this file for acquiring */
        if(status == MHSI_INT_STATUS_OK)
        {
            /* Pop a new node from free file collection list */
            new_file =
                (g_free_mhsi_file_collection_info.Pop)(&g_free_mhsi_file_collection_info);

            if(new_file != NULL)
            {
                strcpy(new_file->filename,directory_db_info->filename);
                strcpy(new_file->lang,directory_db_info->lang);
                new_file->version = directory_db_info->version;
                new_file->decompressed_size = directory_db_info->size;
                new_file->compressed_size = directory_db_info->compressed_size;
#ifdef MODULE_TEST_CODE
                new_file->actual_decompressed_size = directory_db_info->size;
                new_file->actual_compressed_size = directory_db_info->compressed_size;
#endif
                new_file->model_id = directory_db_info->model_id;
                new_file->file_type = file_type;
                new_file->key_start = directory_db_info->key_start;
                new_file->key_end = directory_db_info->key_end;
                new_file->schema_version = directory_db_info->schema_version;
                new_file->char_set = directory_db_info->char_set;
                new_file->file_handle = MHSI_INVALID_FILE_HANDLE;
                new_file->file_collection_status = MHSI_CC_INT_FILE_NOT_ENABLED;
                new_file->file_comparison = MHSI_CC_FILE_COMPARISON_START;
                new_file->qc_access_info = MHSI_CC_QC_FILE_ACCESS_INFO_START;
                new_file->lru_indentification_number = MHSI_INT_INVALID_NUMBER;

                if((new_file->file_type == MHSI_INT_FILE_TYPE_EVENT_BINXML) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_GROUP_BINXML) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_STATIC_BINXML) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_CONTENT_BINXML) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_SERVICE_BINXML) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_SERVICE) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_GROUP) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_STRINGS_STATIC) ||
                   (new_file->file_type == MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML))
                {
                    new_file->start_date_time = MHSI_INVALID_TIME;
                    new_file->end_date_time = MHSI_INVALID_TIME;
                }
                else
                {
                    new_file->start_date_time = directory_db_info->start_date_time;
                    new_file->end_date_time = directory_db_info->end_date_time;
                }

                /* Set as collect now */
                new_file->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                new_file->file_decmp_strategy = MHSI_CC_FILE_DECOMPRESSION_INFO_START;

                MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &cfg_info);
                new_file->source_type = cfg_info.source_type;

                (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_info);

                status = MHSI_CC_GetFilePriority(new_file);

                status = MHSI_CC_AddFileNodeToListInOrderByEndDateAndPriority(
                                   &f_mhsi_directory_db_cb_file_list->mhsi_file_list,
                                    new_file);

                MHSI_LOG_INFO1(("fn %s fl %s ds %u cs %u ft 0x%X p 0x%X sdt %ld edt %ld ks %d ke %d",
                                new_file->filename,
                                new_file->lang,
                                new_file->decompressed_size,
                                new_file->compressed_size,
                                new_file->file_type,
                                new_file->file_priority,
                                new_file->start_date_time,
                                new_file->end_date_time,
                                new_file->key_start,
                                new_file->key_end));

                MHSI_LOG_INFO3(("Total entries of file in Directory.db file %u",
                     f_mhsi_directory_db_cb_file_list->mhsi_file_list.item_count));

                if (false == MHSI_CC_Is_File_Compressed(new_file->filename))
                {

                    MHSI_SET_STATUS(new_file->file_decmp_strategy,
                          MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED);

                    /*Set compressed file size same as decompressed file size */
                    new_file->compressed_size = new_file->decompressed_size;

                }
            }
        }
    }while(flag);

    MHSI_LOG_FN_EXIT(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_AcquireDirectoryDbFile
 *****************************************************************************/
 /*!
 *  \brief          This interface will start the directory.db file acquisition.
 *
 *  \param[in]     directory_db_source_type - file source type
 *  \param[in]     directory_db_storage_type - file storage type
 *  \param[in]     retain_old_filename - flag to indicate if old filename has to be used
 *                 or new filename has to be generated.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_INT_STATUS_MHSI_NOT_INITIALIZED - MHSI is not
 *                 initialized.
 *
 *  \pre           MHSI is in running state
 *
 *  \post          Once the directory db is acquired, it will be be parsed and
 *                 the file list will be formed in chronological order.
 *                 Depending  on the available memory the file list will
 *                 be generated and the files will be scheduled.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_AcquireDirectoryDbFile(
                        MHSI_INT_FILE_SOURCE_TYPE directory_db_source_type,
                        MHSI_API_STORAGE_FILE_SYSTEM directory_db_storage_section,
                        bool retain_old_filename)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
    MHSI_CONFIG_STORAGE_INFO    storage_info;
    bool                        is_decompress_file = false;
    bool                        is_storage_file = true;
    bool                        monitor_enable = true;
    char  pref_lang_list[MHSI_MAX_LANG_BYTES] = {0};
    bool                        is_lang_changed = false;
    bool                        is_update_req = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_AcquireDirectoryDbFile");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_MIL(("Acquire Directory.db, file prev file collection status 0x%X",
        f_mhsi_directory_file_info.db_file_collection_status));

    is_update_req = MHSI_CC_IsUpdateReq();

    is_lang_changed = MHSI_CC_IsLanguageChanged();

    if(is_lang_changed)
    {
        /* if an update of lang change was pending, trigger them*/
        MHSI_CC_GetSiPreferenceLang(pref_lang_list);

        if(0U != strncmp(pref_lang_list, f_mhsi_collection_changed_preferred_language, sizeof(pref_lang_list)))
        {
            MHSI_CC_SetSiPreferenceLang(f_mhsi_collection_changed_preferred_language);
        }
    }

    /* trigger a fake update only if directory db has already been acquired/scheduled */
    if((is_update_req || is_lang_changed) &&
       (MHSI_INVALID_FILE_HANDLE != f_mhsi_directory_file_info.file_handle))
    {

        MHSI_LOG_EVENT(("Posting event MHSI_CC_EV_SI_CHECK_PENDING_TASKS"));

        MHSI_LOG_WARN(("Update done, considering pending tasks"));

        /* Post the Start event to MHSI Task */
        status = MHSI_PostEventToMhsiTask(
                                MHSI_CC_EV_SI_CHECK_PENDING_TASKS,
                                NULL,
                                0U);
        if(status == MHSI_INT_STATUS_NOT_OK)
        {
            MHSI_LOG_WARN(("MHSI_PostEventToMhsiTask failed"));
        }
    }
    else
    {
        /* dir db is not acquired yet, reset update and lang change flags */
        MHSI_CC_SetUpdateRequiredStatus(false);
        MHSI_CC_SetLanguagechangeStatus(false);

        /* otherwise go with normal monitoring of directory db */
        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_info);

        f_mhsi_directory_file_info.directory_db_source_type = directory_db_source_type;
        f_mhsi_directory_file_info.directory_db_storage_file_system = storage_info.file_system;
        f_mhsi_directory_file_info.directory_db_storage_partition_type = MHSI_API_STORAGE_PARTITION_TYPE_STATIC;
        f_mhsi_directory_file_info.directory_db_storage_partition_indx = MHSI_CFG_STORAGE_INFO_INDX_RAM;
        strcpy(f_mhsi_directory_file_info.file_name, MHSI_DIRECTORY_FILE_NAME);

        /* get the storage file name */
        if(false == retain_old_filename)
        {
            status = MHSI_GetFileName(
                                   f_mhsi_directory_file_info.file_name,
                                   f_mhsi_directory_file_info.directory_db_storage_partition_indx,
                                   f_mhsi_directory_file_info.storage_filename,
                                   is_decompress_file,
                                   is_storage_file);
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
            MHSI_LOG_INFO1(("Retaining old directory.db filenaname %s",f_mhsi_directory_file_info.storage_filename));
        }

        /* Acquire directory.db file first if not acquired */
        if(status == MHSI_INT_STATUS_OK)
        {
            if((MHSI_IS_STATUS_SET(f_mhsi_directory_file_info.db_file_collection_status,
                                MHSI_CC_INT_FILE_COLLECTED)) ||
                    (MHSI_IS_STATUS_SET(f_mhsi_directory_file_info.db_file_collection_status,
                                MHSI_CC_INT_FILE_MONITORING_COLLECTED)))
            {

                /* Start Monitoring of the directory.db file */
                /*
                 * The below piece of code has been added under switch to disable updates
                 * This is enabled only for FUSION as part fo WP1840
                 * This should be removed when Cogeco goes for Updates
                 */
                 MHSI_LOG_MIL(("monitoring for file %s flag %d",
                    f_mhsi_directory_file_info.storage_filename,monitor_enable));

                status = MHSI_CC_DirectoryDbMonitor(monitor_enable);
            }
            /* if the file is not collected, can be first time or retry */
            else if(!(MHSI_IS_STATUS_SET(f_mhsi_directory_file_info.db_file_collection_status,
                            MHSI_CC_INT_FILE_ENABLED)))
            {

                MHSI_LOG_INFO3(("updated directory file collection status 0x%X",
                        f_mhsi_directory_file_info.db_file_collection_status));

                /* acquire the directory.db file */
                status = MHSI_CC_SDAL_AcquireFile(
                                         f_mhsi_directory_file_info.directory_db_source_type,
                                         f_mhsi_directory_file_info.file_name,
                                         f_mhsi_directory_file_info.storage_filename,
                                         f_mhsi_directory_file_info.directory_db_storage_file_system,
                                         &f_mhsi_directory_file_info.file_handle);

                if(MHSI_INT_STATUS_OK == status)
                {
                    /* ULive01465718
                                  * Enabled not needed always */
                    status = MHSI_SetFileCollectionStatus(&f_mhsi_directory_file_info.db_file_collection_status,
                                                    MHSI_CC_INT_FILE_ENABLED);
                    status = MHSI_SetFileCollectionStatus(
                                &f_mhsi_directory_file_info.db_file_collection_status,
                                                MHSI_CC_INT_FILE_SCHEDULED);
                }

                MHSI_LOG_INFO3(("MHSI_CC_SDAL_AcquireFile status 0x%X file_handle 0x%X file collection status 0x%X",
                     status,
                     f_mhsi_directory_file_info.file_handle,
                     f_mhsi_directory_file_info.db_file_collection_status));
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }
        }
    }
    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_CancelDirectoryDbFileAcquisition
 *****************************************************************************/
 /*!
 *  \brief          This interface will stop the acquisition of the currently
 *.                 scheduled directory.db file
 *
 *  \param[in]     source_stopped - source is stopped
 *                                  As of now only when the Source is stopped,
 *                                  stopping acquisition of directory is possible.
 *                                  So thsi varailable is always true.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_CancelDirectoryDbFileAcquisition(bool source_stopped)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_CancelDirectoryDbFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Cancel Directory.db source_stopped %d file status 0x%X",
        source_stopped,
        f_mhsi_directory_file_info.db_file_collection_status));

    if(source_stopped)
    {
        /* Get the node which is scheduled */
        if(MHSI_IS_STATUS_SET(
                        f_mhsi_directory_file_info.db_file_collection_status,
                        MHSI_CC_INT_FILE_SCHEDULED))
        {
            /* Delete the file */
            status = MHSI_CC_FM_DeleteFile(
                                f_mhsi_directory_file_info.directory_db_storage_file_system,
                                f_mhsi_directory_file_info.storage_filename);

            if(MHSI_INT_STATUS_OK == status)
            {
                (void)MHSI_SetFileCollectionStatus(
                        &f_mhsi_directory_file_info.db_file_collection_status,
                                MHSI_CC_INT_FILE_DELETED);

                MHSI_LOG_INFO3(("Updated the file collection status as \
                  MHSI_CC_FILE_COLLECTION_STATUS_DELETED"));
            }
        }

        /* Clear the Directory.db file data */
        f_mhsi_directory_file_info.version = MHSI_INVALID_VERSION_NUMBER;
        f_mhsi_directory_file_info.file_handle = MHSI_INVALID_FILE_HANDLE;
        f_mhsi_directory_file_info.db_file_collection_status =
                                MHSI_CC_INT_FILE_NOT_ENABLED;
    }
    else
    {
        /* Currently directory db stop is not expected without stopping source */
        MHSI_LOG_ERROR(("Not Handled"));
    }
    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_DirectoryFileAcquisitionFailed
 *****************************************************************************/
 /*!
 *  \brief         This interface will handle the directory.db file colletion
 *                  failure
 *
 *  \param[in]     payload - handle, and reason for failure
 *
 *  \return        Returns the status of the request as bool.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Directory.db file collection was requested for acquisition
 *
 *  \post          Once the directory.db is cancelled, it is again requested
 *                 to acquire
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_DirectoryFileAcquisitionFailed(void* event_payload)
{
    MHSI_INT_STATUS            status;
    MHSI_CFG_INFO              cfg_info;
    MHSI_CC_FILE_FAILURE_PL*   file_collection_pl  =
                            (MHSI_CC_FILE_FAILURE_PL*)event_payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DirectoryFileAcquisitionFailed");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_ERROR(("Directory.db File Acquisition Failed - reason 0x%X",
                   file_collection_pl->reason));

    status = MHSI_SetFileCollectionStatus(
                    &f_mhsi_directory_file_info.db_file_collection_status,
                    MHSI_CC_INT_FILE_COLLECTION_FAILED);

    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &cfg_info);

    /* Before re-acquiring, cancel the file acquisition */
    status = MHSI_CC_SDAL_CancelFileAcquisition(
                      cfg_info.source_type,
                      file_collection_pl->file_handle);
    if(status == MHSI_INT_STATUS_OK)
    {
        /* file set for cancellation */
        status = MHSI_SetFileCollectionStatus(
                         &(f_mhsi_directory_file_info.db_file_collection_status),
                          MHSI_CC_INT_FILE_CANCELLING);
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_DirectoryFileAcquisitionCancelled
 *****************************************************************************/
 /*!
 *  \brief         This interface will handle the directory.db file cancellation
 *                  Always go for fresh acuisition as MHC does not have module
 *                  information with it on cancellation either first time
 *                  collection or monitoring
 *
 *  \param[in]      event_payload - Payload containing the handle and version
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Directory.db file is cancelled
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_DirectoryFileAcquisitionCancelled(const void *event_payload)
{
/*lint -e(715)*/
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool            flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DirectoryFileAcquisitionCancelled");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Directory.db file acquisition cancelled handle 0x%X reason 0x%X",
                ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->file_handle,
                ((MHSI_CC_FILE_COLLECETD_PL*)(event_payload))->reason));

    do
    {
        /*
         * Directory.db cancellation comes on Acuisiotn failure
         * The file should be deleted and then set NOT_ENABLED
         * previously we were exiting here on failure and directory.db was
         * never scheduled: From now its always a fresh directory.db on failure
         */
        status = MHSI_CC_FM_DeleteFile(
                f_mhsi_directory_file_info.directory_db_storage_file_system,
                f_mhsi_directory_file_info.storage_filename);

        /* file collection NOT enabled which resets all */
        status = MHSI_SetFileCollectionStatus(
               &f_mhsi_directory_file_info.db_file_collection_status,
               MHSI_CC_INT_FILE_NOT_ENABLED);


        /*
         * This means the file acquisition failed and there is a need
         * to re-acquire the file
         */

        MHSI_LOG_INFO1(("Directory.db Start Acquisition storage file name %s",
                    f_mhsi_directory_file_info.storage_filename));

        status = MHSI_CC_SDAL_AcquireFile(
                              f_mhsi_directory_file_info.directory_db_source_type,
                              f_mhsi_directory_file_info.file_name,
                              f_mhsi_directory_file_info.storage_filename,
                              f_mhsi_directory_file_info.directory_db_storage_file_system,
                              &f_mhsi_directory_file_info.file_handle);

        if(MHSI_INT_STATUS_OK == status)
        {
            /* ULive01465718 */
            /* file collection enabled */
            status = MHSI_SetFileCollectionStatus(
                        &f_mhsi_directory_file_info.db_file_collection_status,
                        MHSI_CC_INT_FILE_ENABLED);
            /* move to shceduled as well */
            status = MHSI_SetFileCollectionStatus(
                        &f_mhsi_directory_file_info.db_file_collection_status,
                        MHSI_CC_INT_FILE_SCHEDULED);
        }
    }while(flag);

    MHSI_LOG_FN_EXIT(status);

    return(status);
/*lint -save -e(715)*/
}


/******************************************************************************
 *  Function Name : MHSI_CC_DirectoryFileAcquired
 *****************************************************************************/
 /*!
 *  \brief         This interface will handle the direcctor db data
 *
 *  \param[in]     payload - Payload containing the handle and version
 *
 *  \return        Returns the status of the request as bool.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Directory.db file is collected
 *
 *  \post          QC has parsed the directory.db file and the file list
 *                 structure is initialised based on end_date_time, priority,
 *                 language preference and the memory available.
 *                 Monitoring of directory.db file is initiated
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_DirectoryFileAcquired(void* payload)
{
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_INT_STATE          mhsi_current_int_state;
    MHSI_CC_FILE_COLLECETD_PL* file_collection_pl  =
                          (MHSI_CC_FILE_COLLECETD_PL*)payload;
    bool                       flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DirectoryFileAcquired");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Directory.db Acquired"));

    MHSI_CC_GetInternalState(&mhsi_current_int_state);

    do
    {
        if((MHSI_CC_INT_STATE_RUNNING != mhsi_current_int_state) &&
            (MHSI_CC_INT_STATE_SUSPENDING_SOURCE != mhsi_current_int_state))
        {
            MHSI_LOG_ERROR(("Invalid state 0x%X", mhsi_current_int_state));
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }

        MHSI_LOG_MIL(("Directory DB acquired at %s . prev ver:%d, new ver:%d",
                       f_mhsi_directory_file_info.storage_filename,
                       f_mhsi_directory_file_info.version,
                       file_collection_pl->version));

        f_mhsi_directory_file_info.version = file_collection_pl->version;

        if(MHSI_IS_STATUS_SET(f_mhsi_directory_file_info.db_file_collection_status,
                           MHSI_CC_INT_FILE_MONITORING))
        {
            /* Update the file status */
            status = MHSI_SetFileCollectionStatus(
                        &f_mhsi_directory_file_info.db_file_collection_status,
                        MHSI_CC_INT_FILE_MONITORING_COLLECTED);
        }
        else
        {
            /* Update the file status */
            status = MHSI_SetFileCollectionStatus(
                        &f_mhsi_directory_file_info.db_file_collection_status,
                        MHSI_CC_INT_FILE_COLLECTED);
        }

        MHSI_LOG_INFO3(("version 0x%X updated file state 0x%X",
                    f_mhsi_directory_file_info.version,
                    f_mhsi_directory_file_info.db_file_collection_status));

        status = MHSI_CC_Collection_DirectoryDBAcquired(
                                    f_mhsi_directory_file_info.storage_filename, false, false);
    }while(flag);

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *
 *  Function Name  : MHSI_CC_AddFileNodeToListInOrderByEndDateAndPriority
 *  Description    : This function will parse the directory database and add
 *                   files in the list.
 *
 *  Param[IN]      : mhsi_file_list - mhsi file list in which the file nodes
 *                   to be added.
 *  Param[IN]      : directory_db_storage_filename - directory db to be parsed
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ***************************************************************************/
MHSI_INT_STATUS MHSI_CC_ParseDirectoryDBAndUpdateFileList(
                                MHSI_LIST_INFO* mhsi_file_list,
                                const char* directory_db_storage_filename)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_NOT_OK;
    MHSI_QC_IFTOCC_DIR_CRITERIA request_criteria;
    char list_of_languages[MHSI_MAX_LANG_BYTES] = {0};
    MHSI_QC_DIR_LANG_INFO lang_info_list;
    char                  preferred_language[4] = {0};
    char default_language[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    SYSTEMTIME_TIMEDATE systemtime;
    MHSI_CONFIG_STORAGE_INFO   storage_cfg_info;
    uint8_t num_lang_bytes = 0U;
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    uint8_t num_of_languages = 0U;
    uint8_t lang_idx = 0U;
    char *temp_list_of_lang = list_of_languages;
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

    MHSI_DECLARE_FUNCTION("MHSI_CC_ParseDirectoryDBAndUpdateFileList");
    MHSI_LOG_FN_ENTRY();

    /*
     * Request QC to Parse the directory database to get the information
     * of the other files.
     * MHSI_CC_DirectoryDbCallback() will be called by QC everytime
     * a rowid details are found in the directory.db file
     */
    f_mhsi_directory_db_cb_file_list = mhsi_file_list;

#ifdef TEST_CODE
    BFS_PrintAllBFSFilesInfo();
#endif

    MHSI_LOG_INFO3(("Requesting QC to parse the Directory.db file %s",
                                                directory_db_storage_filename));

    request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_UNIQUE_LANG_LIST;
    request_criteria.directory_db_callback = NULL;
    /* Copy the latest directory.db storage name to parse */
    request_criteria.directory_db_name = (char*)directory_db_storage_filename;
    lang_info_list.lang_list = (char *)list_of_languages;
    request_criteria.element.lang_list = &lang_info_list;

    status =  MHSI_QC_IFToCC_GetLanguages(&request_criteria);
    if(status == MHSI_INT_STATUS_OK)
    {
        num_lang_bytes = request_criteria.element.lang_list->num_of_languages * 3U;
        if(num_lang_bytes < MHSI_MAX_LANG_BYTES)
        {
            memcpy(mhsi_file_list->db_language_list,
                   request_criteria.element.lang_list->lang_list,
                   (request_criteria.element.lang_list->num_of_languages * 3U));

            mhsi_file_list->db_language_list[num_lang_bytes] = '\0';
        }
        else
        {
            memcpy(mhsi_file_list->db_language_list,
                   request_criteria.element.lang_list->lang_list,
                   MHSI_MAX_LANG_BYTES);
            mhsi_file_list->db_language_list[MHSI_MAX_LANG_BYTES- 1U] = '\0';
        }

        MHSI_LOG_INFO1((" db_language_list %s.",mhsi_file_list->db_language_list));

        status = MHSI_CC_SelectPrefLangForFileCollection(
                                                    request_criteria.element.lang_list->num_of_languages,
                                                    request_criteria.element.lang_list->lang_list,
                                                    preferred_language);
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        num_of_languages = request_criteria.element.lang_list->num_of_languages;
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

        MHSI_LOG_MIL(("Preferred Language for file collection %s",preferred_language));
    }

    if(status == MHSI_INT_STATUS_OK)
    {
        /*
         * Set the Current date and time if TDT is acquired
         * If TDT is not acquired - the date_time of first file is the reference
         */
        if(SYSTEMTIME_STATUS_OK == SYSTEMTIME_GetTime(&systemtime))
        {
            f_mhsi_directory_db_cb_file_list->current_date_time = systemtime;
            MHSI_LOG_INFO3(("SYSTEMTIME_GetTime (EPOCH) %ld",
                    f_mhsi_directory_db_cb_file_list->current_date_time));
        }
        else
        {
            f_mhsi_directory_db_cb_file_list->current_date_time = MHSI_INT_INVALID_TIME;
        }
        MHSI_LOG_INFO1(("Current Time (EPOCH) %ld",
                f_mhsi_directory_db_cb_file_list->current_date_time));

        MHSI_LOG_INFO1(("Parse Directory.db for language Independent Files"));

        request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
        request_criteria.directory_db_callback = MHSI_CC_DirectoryDbCallback;
        request_criteria.element.language = NULL;
        status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);

        MHSI_LOG_INFO1(("Parsing Directory.db for language Independent Files Completed"));

#ifdef TEST_CODE
        printlist();
#endif /* TEST_CODE */

        MHSI_LOG_INFO1(("Parse Directory.db for language Dependent Files for lang %s", preferred_language));
        strcpy(f_mhsi_directory_db_cb_file_list->preferred_language, preferred_language);

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        for (lang_idx=0; ((lang_idx < num_of_languages) && (temp_list_of_lang)); lang_idx++)
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/
        {
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
            memset(preferred_language, 0x0, (sizeof(preferred_language)));
            strncpy(preferred_language, temp_list_of_lang, 3U);
            preferred_language[3] = '\0';
            temp_list_of_lang += 3;
#endif /*FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT*/

            request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
            request_criteria.element.language = preferred_language;
            status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);

            if(MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true)
            {
                MHSI_CC_GetDefaultLanguage(default_language);
                request_criteria.request_type = MHSI_QC_DIR_REQUEST_TYPE_GET_RECORDS_FOR_LANG;
                request_criteria.element.language = default_language;
                status =  MHSI_QC_IFToCC_GetDirRecords(&request_criteria);
            }
            MHSI_LOG_INFO1(("Parse Directory.db for language Dependent Files Completed"));
        }

#ifdef TEST_CODE
            printlist();
#endif /* TEST_CODE */

        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
        status = MHSI_CC_FM_RoundOfTheFileSizesInFileList(
                                                          MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                                          storage_cfg_info.file_system,
                                                          f_mhsi_directory_db_cb_file_list);

        MHSI_LOG_INFO3(("Parsing Directory.db completed"));
    }
    else
    {
        MHSI_LOG_ERROR(("Parsing Directory Db not possible sta 0x%X", status));
    }

    f_mhsi_directory_db_cb_file_list = NULL;

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *
 *  Function Name  : MHSI_CC_AddFileNodeToListInOrderByEndDateAndPriority
 *  Description    : This function will add a node in mhsi file collection list
 *                   in order based on end day , end time.and file priority
 *
 *  Param[IN/OUT]  : **head_node- Head node ptr's address
 *                              to update the head node address.
 *  Param[IN]      : *new_file_node- New node to be added
 *                   in order based on end day , end time.and priority
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ***************************************************************************/
MHSI_INT_STATUS MHSI_CC_AddFileNodeToListInOrderByEndDateAndPriority(
                                            MHSI_LIST* list,
                                            MHSI_CC_FL_FILE_INFO *new_file_node)
{
    MHSI_CC_FL_FILE_INFO *temp_file_node;
    MHSI_CC_FL_FILE_INFO *prev_file_node = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_AddFileNodeToListInOrderByEndDateAndPriority");
    MHSI_LOG_FN_ENTRY();

    if((new_file_node != NULL) && (list != NULL))
    {
        temp_file_node = (void *)(list->head);

        while(temp_file_node != NULL)
        {
            /* adding of node should be based on end_date_time
             * and file priority
             */
            if((temp_file_node->file_priority) == (new_file_node->file_priority))
            {
                if((temp_file_node->end_date_time) >= (new_file_node->end_date_time))
                {
                    break;
                }
            }
            else if((temp_file_node->file_priority) < (new_file_node->file_priority))
            {
                break;
            }
            else
            {
                /* To avoid Misra warning (Rule 14.10) */
            }

            prev_file_node = temp_file_node;
            temp_file_node = temp_file_node->next;
        }

        /* head node is null or Only one node in list */
        if(prev_file_node == NULL)
        {
            list->head = (void *)new_file_node;
            new_file_node->next = temp_file_node;
        }
        else
        {
            prev_file_node->next = new_file_node;
            new_file_node->next = temp_file_node;
        }

        status = MHSI_INT_STATUS_OK;
        list->item_count += 1U;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_IsDirectoryDbFileHandle
 *****************************************************************************/
 /*!
 *  \brief          This interface will check if the given handle is of
 *.                 directory.db file
 *
 *  \param[in]     file_handle
 *
 *  \return        Returns the status of the request as bool.
 *                 possible values are
 *                 true - Given handle matches with the collected directory.db file
 *                 false - Given handle does not match with the collected
 *                         directory.db file
 *****************************************************************************/
bool MHSI_CC_IsDirectoryDbFileHandle(uint32_t file_handle)
{
    bool return_status = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_IsDirectoryDbFileHandle");
    MHSI_LOG_FN_ENTRY();

    if(f_mhsi_directory_file_info.file_handle == (MHSI_CC_HANDLE)file_handle)
    {
        return_status = true;
    }

    MHSI_LOG_FN_EXIT((uint32_t)return_status);

    return(return_status);
}


/******************************************************************************
 *
 *  Function Name  : MHSI_CC_GetFilePriority
 *
 *  Description    : This function will retrieve the file priority based on file type
 *
 *  Param[IN/OUT]  :  *new_file :  for updating the file priority based on the file type
 *
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_GetFilePriority(
                                        MHSI_CC_FL_FILE_INFO*      new_file)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CFG_INFO information;

    MHSI_DECLARE_FUNCTION("MHSI_CC_GetFilePriority");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_CONFIG_DB_HOURS, &information);
    MHSI_LOG_INFO3(("MHSI_CC_GetFilePriority start_date_time %ld ,filename %s  ",new_file->start_date_time, new_file->filename));

    switch(new_file->file_type)
    {
        case MHSI_INT_FILE_TYPE_SERVICE:
        case MHSI_INT_FILE_TYPE_EVENT_BINXML:
        case MHSI_INT_FILE_TYPE_GROUP_BINXML:
        case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
        case MHSI_INT_FILE_TYPE_STATIC_BINXML:
        case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
        case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
        case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
        {
            new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL1_HIGH;
            MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_SERVICE...***** %d",new_file->file_priority));
        }
        break;

        /* Give same priority to Evt and Strings */
        case MHSI_INT_FILE_TYPE_EVENT:
        case MHSI_INT_FILE_TYPE_STRING:
        {
            if((f_mhsi_directory_db_cb_file_list->current_date_time >= new_file->start_date_time)&&
                (f_mhsi_directory_db_cb_file_list->current_date_time <= new_file->end_date_time))
            {
                new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM;
                MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_EVENT Segment 0...***** %d",new_file->file_priority));
            }
            else
            {
                if(new_file->start_date_time > (f_mhsi_directory_db_cb_file_list->current_date_time +
                                  (information.config_db_hours.min_event_db_hours * MHSI_SECONDS_IN_HOUR)))
                {
                    /*Max depth evt and string DB*/
                    new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL2_NORMAL;
                }
                else
                {
                        /*Min depth evt & string DB*/
                        new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL1_NORMAL;
                }
            }
            MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_EVENT & string...***** %d",new_file->file_priority ));
        }
        break;

        /* Assuming that there can be only Group file */
        /* Give same priority to Grp and ExtEvt */
        case MHSI_INT_FILE_TYPE_GROUP:
        {
            if(information.config_db_hours.enable_group_db)
            {
                new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL1_MEDIUM;
            }
            MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_GROUP...***** %d",new_file->file_priority ));
        }
        break;

        case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
        {
            new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL2_MEDIUM;
            MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_STRINGS_STATIC...***** %d",new_file->file_priority ));
        }
        break;

        case MHSI_INT_FILE_TYPE_RICH_META_DATA:
        case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
        {
            if((f_mhsi_directory_db_cb_file_list->current_date_time >= new_file->start_date_time)&&
               (f_mhsi_directory_db_cb_file_list->current_date_time <= new_file->end_date_time))
            {
               new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL1_NORMAL;
               MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING Segment 0...***** %d",new_file->file_priority));
            }
            else
            {
               if(new_file->start_date_time > (f_mhsi_directory_db_cb_file_list->current_date_time +
                                 (information.config_db_hours.min_event_db_hours * MHSI_SECONDS_IN_HOUR)))
               {
                   /*Max depth evt and string DB*/
                   new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL2_LOW;
               }
               else
               {
                       /*Min depth evt & string DB*/
                       new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL2_NORMAL;
               }
            }
            MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING..***** %d",new_file->file_priority ));
        }
        break;

        case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
        {
            if(new_file->start_date_time > (f_mhsi_directory_db_cb_file_list->current_date_time +
                                  (information.config_db_hours.min_ext_evt_db_hours * MHSI_SECONDS_IN_HOUR)))
            {
            /*Max depth Ext event DB*/
                new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL2_LOW;
            }
            else
            {
            /*Min depth Ext evt DB*/
                new_file->file_priority = MHSI_INT_FILE_PRIORITY_LEVEL1_LOW;
            }
            MHSI_LOG_INFO1(("MHSI_INT_FILE_TYPE_STRING_EXTENSION...***** %d",new_file->file_priority));
        }
        break;

        default:
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

MHSI_INT_STATUS MHSI_CC_SelectPrefLang(
                                    char*   pref_lang_list,
                                    char*   db_lang_list,
                                    char*   preferred_lang,
                                    uint8_t num_of_langs_in_db)
{
    char*           pref_lang_ptr;
    char*           db_lang_ptr;
    uint8_t         lang_count          = 0U;
    MHSI_INT_STATUS status              = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_SelectPrefLang");
    MHSI_LOG_FN_ENTRY();

    pref_lang_ptr = pref_lang_list;

    db_lang_ptr = db_lang_list;

    MHSI_LOG_INFO1(("current pref lang %s .",pref_lang_ptr));
    MHSI_LOG_INFO1(("lang_list_from_db %s .",db_lang_list));

   /*
    * Compare the first preferred language set by application with the list
    * of the languages found in the files from directory.db.If matched with any
    * the same is set as the Preferred language for file collection.
    * If not, go for the next preferred language set by application and so on...
    * If none of the preferred matches with the one available in directory.db,
    * go with the first language available in directory.db
    */

    while(pref_lang_ptr[0] != '\0')
    {
        while(lang_count < num_of_langs_in_db)
        {
            if(strncmp((const char*)db_lang_ptr, (const char*)pref_lang_ptr, 3U) == 0)
            {
                status = MHSI_INT_STATUS_OK;
                break;
            }
            else
            {
                db_lang_ptr+=3;
                lang_count++;
            }
        }
        if(status == MHSI_INT_STATUS_OK)
        {
            strncpy(preferred_lang, pref_lang_ptr,3U);
            preferred_lang[3] = '\0';
            MHSI_LOG_INFO1(("selected preferred language %s",preferred_lang));
            break;
        }
        else
        {
            pref_lang_ptr+=3;
            lang_count = 0U;
            db_lang_ptr = db_lang_list;
        }
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}

/*****************************************************************************
 *
 *  Function Name  : MHSI_CC_SelectPrefLangForFileCollection
 *  Description    : This function will select the language with which the files
 *                   have to be acquired based on the list of languages provided by
 *                   QC after passing the directory.db
 *                   Any one of the file language matches with the language set
 *                   by middleware, is selected as the language for the collection
 *
 *  Param[IN]      : num_of_langs_in_db - Num of languages available in Dir.db
 *  Param[IN]      : lang_list_from_db - List of the languages available in Dir.db
 *  Param[OUT]     : preferred_lang  - Language Selected for file collection
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_SelectPrefLangForFileCollection(
                                                    uint8_t num_of_langs_in_db,
                                                    char*   lang_list_from_db,
                                                    char*   preferred_lang)
{
    MHSI_INT_STATUS status              = MHSI_INT_STATUS_NOT_OK;
    char            current_preferred_lang[MHSI_MAX_LANG_BYTES];

    MHSI_DECLARE_FUNCTION("MHSI_CC_SelectPrefLangForFileCollection");
    MHSI_LOG_FN_ENTRY();

    if(num_of_langs_in_db != 0U)
    {
        MHSI_CC_GetSiPreferenceLang(current_preferred_lang);

        MHSI_LOG_INFO1(("Num lang in db %d .",num_of_langs_in_db));

        status = MHSI_CC_SelectPrefLang(current_preferred_lang, lang_list_from_db, preferred_lang, num_of_langs_in_db);

        if(status == MHSI_INT_STATUS_NOT_OK)
        {
            /*
             * If none of the preferred language matches,
             * return the first language found in directory.db
             */
            strncpy(preferred_lang, lang_list_from_db,3U);
            preferred_lang[3] = '\0';
            status = MHSI_INT_STATUS_OK;
            MHSI_LOG_INFO1(("selected preferred language %s",preferred_lang));
        }

        MHSI_CC_SetPrefLanguage(preferred_lang);
    }
    else
    {
        MHSI_LOG_ERROR(("No languages found in Directory.db"));
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}


/******************************************************************************
 *
 *  Function Name  : MHSI_CheckForMaxDBConfig
 *
 *  Description    : This function will retrieve the file priority based on file type
 *
 *  Param[IN]  :     current_date_time         - current time (E POCH time in sec's)
 *  Param[IN]  :     new_file_start_date_time  - Start time of the file
 *  Param[IN]  :     file_type                 - file type of the file
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CheckForMaxDBConfig(
                                         uint32_t           current_date_time,
                                         uint32_t           new_file_start_date_time,
                                         MHSI_INT_FILE_TYPE file_type)
{
    MHSI_INT_STATUS      status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CONFIG          config_to_retrieve;
    MHSI_CFG_INFO        information;

    MHSI_DECLARE_FUNCTION("MHSI_CheckForMaxDBConfig");
    MHSI_LOG_FN_ENTRY();

    config_to_retrieve = MHSI_CONFIG_GET_CONFIG_DB_HOURS;
    MHSI_CFG_RetrieveInfo(config_to_retrieve, &information);

    switch(file_type)
    {
        case MHSI_INT_FILE_TYPE_SERVICE:
        case MHSI_INT_FILE_TYPE_EVENT_BINXML:
        case MHSI_INT_FILE_TYPE_GROUP_BINXML:
        case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
        case MHSI_INT_FILE_TYPE_STATIC_BINXML:
        case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
        case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
        case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
        {
            status = MHSI_INT_STATUS_OK;
        }
        break;

        case MHSI_INT_FILE_TYPE_EVENT:
        case MHSI_INT_FILE_TYPE_STRING:
        case MHSI_INT_FILE_TYPE_RICH_META_DATA:
        case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
        {
            if((current_date_time + (information.config_db_hours.max_event_db_hours * MHSI_SECONDS_IN_HOUR)) > new_file_start_date_time)
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_LOG_INFO3(("This File falls out of the MAX Config"));
            }
        }
        break;

        case MHSI_INT_FILE_TYPE_GROUP:
        {
            status = MHSI_INT_STATUS_OK;
        }
        break;

        case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
        {
            status = MHSI_INT_STATUS_OK;
        }
        break;

        case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
        {
            if((current_date_time + (information.config_db_hours.max_ext_evt_db_hours * MHSI_SECONDS_IN_HOUR)) > new_file_start_date_time)
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_LOG_INFO3(("This File falls out of the MAX Config"));
            }
        }
        break;

        default:
        {
            MHSI_LOG_INFO3(("This File Type Not handled"));
        }
        break;
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_GetFileType
 *****************************************************************************/
 /*!
 *  @brief          This function converts the usage broadcasted to API file type
 *
 *  @param[in]      usage - file type broadcasted
 *  @param[out]     *file_type - mhsi api filetype.
 *
 *  @return         None
 *
 *****************************************************************************/
static void MHSI_CC_GetFileType(
                        uint32_t           usage,
                        MHSI_INT_FILE_TYPE *file_type)
/******************************************************************************/
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_GetFileType");
    MHSI_LOG_FN_ENTRY();
    MHSI_LOG_PARAMS(("usage %d", usage));

    switch(usage)
    {
        case MHSI_SPEC_FILE_USAGE_SERVICE:
        {
            *file_type = MHSI_INT_FILE_TYPE_SERVICE;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_EVENT:
        {
            *file_type = MHSI_INT_FILE_TYPE_EVENT;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_STRING:
        {
            *file_type = MHSI_INT_FILE_TYPE_STRING;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_GROUP:
        {
            *file_type = MHSI_INT_FILE_TYPE_GROUP;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_CONTENT_EXTENSION:
        {
            *file_type = MHSI_INT_FILE_TYPE_CONTENT_EXTENSION;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_STRING_EXTENSION:
        {
            *file_type = MHSI_INT_FILE_TYPE_STRING_EXTENSION;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_STATIC:
        {
            *file_type = MHSI_INT_FILE_TYPE_STATIC;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_STRINGS_STATIC:
        {
            *file_type = MHSI_INT_FILE_TYPE_STRINGS_STATIC;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_EVENT_BINXML:
        {
            *file_type = MHSI_INT_FILE_TYPE_EVENT_BINXML;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_GROUP_BINXML:
        {
            *file_type = MHSI_INT_FILE_TYPE_GROUP_BINXML;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_CONTENT_BINXML:
        {
            *file_type = MHSI_INT_FILE_TYPE_CONTENT_BINXML;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_SERVICE_BINXML:
        {
            *file_type = MHSI_INT_FILE_TYPE_SERVICE_BINXML;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_SERVICE_GROUP_BINXML:
        {
            *file_type = MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_RICH_META_DATA:
        {
            *file_type = MHSI_INT_FILE_TYPE_RICH_META_DATA;
        }
        break;

        case MHSI_SPEC_FILE_USAGE_RICH_META_DATA_STRING:
        {
            *file_type = MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING;
        }
        break;

        default:
        {
            *file_type = MHSI_INT_FILE_TYPE_INVALID ;
            MHSI_LOG_INFO1(("This case is not handled:"
                               " Needs to be added, usage %d", usage));
        }
        break;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/* ULive01465718 */
/******************************************************************************
 *
 *  Function Name  : MHSI_CC_IsDirectoryToBeCollected
 *
 *  Description    : This function will tell file collection status of directory.db
 *
 *  Param[IN]  :     current_date_time         - current time (E POCH time in sec's)
 *  Param[IN]  :     new_file_start_date_time  - Start time of the file
 *  Param[IN]  :     file_type                 - file type of the file
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ******************************************************************************/
bool MHSI_CC_IsDirectoryToBeCollected(void)
{
    bool collect_directory = false;

    if(MHSI_IS_STATUS_SET(
                    f_mhsi_directory_file_info.db_file_collection_status,
                    MHSI_CC_INT_FILE_NOT_ENABLED))
    {
        collect_directory = true;
    }

    return collect_directory;
}

/*******************************************************************************
* Function Name: MHSI_CC_DirectoryDbMonitor
*******************************************************************************/
/*!
* @brief     Monitor enable/Disable for directory.db
*
* @param[in] is_enable  true to enable. false to disable.
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*            MHSI_INT_STATUS_NOT_OK - Otherwise
*******************************************************************************/
MHSI_INT_STATUS MHSI_CC_DirectoryDbMonitor(bool is_enable)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_DirectoryDbMonitor");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_CC_SDAL_Monitor(f_mhsi_directory_file_info.file_handle,
                                  is_enable,
                                  f_mhsi_directory_file_info.directory_db_source_type,
                                  f_mhsi_directory_file_info.storage_filename);

    MHSI_LOG_MIL(("monitor %s for file %s with status 0x%X",
                 (is_enable?"true":"false"), f_mhsi_directory_file_info.storage_filename,status));

    if(is_enable)
    {
        status = MHSI_SetFileCollectionStatus(
                            &f_mhsi_directory_file_info.db_file_collection_status,
                            MHSI_CC_INT_FILE_MONITORING);

        MHSI_LOG_INFO1(("Dir DB monitoring set with status 0x%X", status));
    }
    else
    {
        status = MHSI_SetFileCollectionStatus(
                            &f_mhsi_directory_file_info.db_file_collection_status,
                            MHSI_CC_INT_FILE_MONITORING_DISABLED);

        MHSI_LOG_INFO1(("Dir DB monitoring reset with status 0x%X", status));
    }

    f_is_dir_db_monitoring_enabled = is_enable;

    MHSI_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_CC_IsLangChangeAllowedNow
*******************************************************************************/
/*!
* @brief    Check if lang change can be performed immediately.
*
* @param[in] preferred_si_languages
*
* @retval    true if language change can be performed now.
*            false otherwise
*******************************************************************************/
bool MHSI_CC_IsLangChangeAllowedNow(const char* preferred_si_languages)
{
    bool is_allowed = false;

    MHSI_CC_SetLanguagechangeStatus(true);

    strncpy(f_mhsi_collection_changed_preferred_language,
            preferred_si_languages,
            (sizeof(f_mhsi_collection_changed_preferred_language) - 1U));

    /*
    * if directory db monitoring has been stopped for updates during updates,
    * lang change can not be performed immediately, but has to wait for
    * the list merge to complete
    */
    if(f_is_dir_db_monitoring_enabled)
    {
        is_allowed = true;
    }

    return is_allowed;
}

#ifdef TEST_CODE

void printlist(void)
{
    MHSI_CC_FL_FILE_INFO *temp_file_node;

    MHSI_DECLARE_FUNCTION("printlist");
    MHSI_LOG_FN_ENTRY();

    temp_file_node = f_mhsi_directory_db_cb_file_list->mhsi_file_list.head;

    MHSI_LOG_INFO3(("File List"));


    while(temp_file_node != NULL)
    {
        MHSI_LOG_INFO1(("File Name %s file_type 0x%X handle 0x%X End time 0x%X Comp size 0x%X Decomp size 0x%X collection_status 0x%X",
        temp_file_node->filename,temp_file_node->file_type, temp_file_node->file_handle,
        temp_file_node->end_date_time,temp_file_node->compressed_size,
        temp_file_node->decompressed_size,temp_file_node->file_collection_status));

        temp_file_node = temp_file_node->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);

}
#endif


