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
*  Task/Module Name    :File Loader
*  File Name           :mhsi_cc_fileloader.c
*  Author              :Pooja S
*  Originated          :20/04/2010
*
*  Description         :Managing the file collection
*                       Initialising the file structure
*                       Handling file collection
*
******************************************************************************/

/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <stdlib.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Inc */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemstring.h"

/* MHSI API Includes  */
#include "apimhsi.h"

/* API includes */
#include "locator.h"
#include "apirtc.h"

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"
#include "mhsi_cc_sdal_if.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_fmgr_if.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_log.h"

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
#include "apirtc.h"
#endif
/*!
 * \brief  Information about the structure of different lists in FileLoader
 */
MHSI_FILE_LOADER_LIST_INFO f_mhsi_file_loader_info;

/*!
 * \brief  Number of files set for acquisition at any point of time
 */
static uint32_t f_files_set_for_acquisition = 0U;

static void MHSI_CC_fileloader_UpdateFileLoaderState(
                                        MHSI_CC_FILE_LOADER_COLLECTION_STATE file_loader_state,
                                        bool notify_client);

static MHSI_INT_STATUS MHSI_CC_fileloader_ContinueFileAcquisition(void);

static MHSI_INT_STATUS MHSI_CC_fileloader_StopAllFileAcquisition(
                                        const MHSI_LIST* list);

static MHSI_INT_STATUS MHSI_CC_fileloader_RemoveScheduledFiles(
                                        const MHSI_LIST* file_list);

static MHSI_INT_STATUS MHSI_CC_fileloader_CheckIfFileHasToBeRetriedForAcqusition(
                                        MHSI_INT_FILE_TYPE file_type,
                                        bool acquisition_retry);

static MHSI_INT_STATUS MHSI_CC_fileloader_CompareUpdateAndCurrentList(void);

static MHSI_INT_STATUS MHSI_CC_fileloader_ScheduleFiles(void);

static bool MHSI_CC_fileloader_IsAnyFileScheduled(const MHSI_LIST* list);

static bool MHSI_CC_fileloader_IsAnyFileAvailableByFileState(
                                                          const MHSI_LIST* list,
                                                          MHSI_CC_INT_FILE_STATUS file_state);

static bool MHSI_CC_fileloader_IsAnyFileToBeScheduled(const MHSI_LIST* list);

static bool MHSI_CC_fileloader_IsAnyFileFailed(const MHSI_LIST* mhsi_list);

static void MHSI_CC_fileloader_SetRetryStatusToFailedFiles(const MHSI_LIST* current_mhsi_list);

static MHSI_INT_STATUS MHSI_CC_fileloader_cancelFile(MHSI_CC_FL_FILE_INFO* file_node,
                                                     bool *is_file_cancelling);

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
MHSI_CC_FILE_FAILURE_DIAG file_acquisition_failure = {0};
extern uint8_t  mhsi_cfg_path[32];
extern char *MHSI_CC_Replace_String(const char *s, char *old_str, char *rep_str);
#endif

/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_Reset
 *****************************************************************************/
 /*!
 *  \brief         This interface will initialise the file loader structure
 *
 *  \pre           MHSI is initialised and Ready
 *
 *  \post          Fileloader structure is initiased
 *****************************************************************************/
void MHSI_CC_fileloader_Reset(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_Reset");
    MHSI_LOG_FN_ENTRY();

    f_mhsi_file_loader_info.current_list_cfg_params.mhsi_collection_type =
                                            MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES;

    f_mhsi_file_loader_info.current_list_cfg_params.max_num_files_for_acquisition =
                                            0U;

    f_mhsi_file_loader_info.current_list_cfg_params.mhsi_cc_file_state_callbk =
                                            NULL;

    f_mhsi_file_loader_info.current_list_cfg_params.mhsi_cc_file_collection_state_callbk =
                                            NULL;

    f_mhsi_file_loader_info.new_list_cfg_params.mhsi_collection_type =
                                            MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES;

    f_mhsi_file_loader_info.new_list_cfg_params.max_num_files_for_acquisition =
                                            0U;

    f_mhsi_file_loader_info.new_list_cfg_params.mhsi_cc_file_state_callbk =
                                            NULL;

    f_mhsi_file_loader_info.new_list_cfg_params.mhsi_cc_file_collection_state_callbk =
                                            NULL;

    f_mhsi_file_loader_info.current_file_collection_state =
                                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_NOT_STARTED;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/**************************************************************************************
 *
 *  Function Name  : MHSI_CC_fileloader_StartFilesAcquisition
 *  Description    : This function will start the acquisition of the files from the
 *                   current list if first time collection.
 *                   For updates, the files from the updated list will be acquired
 *
 *  Param[IN]      : list  - MHSI list
 *                   collection_config_params - collection configuration
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *************************************************************************************/
MHSI_INT_STATUS MHSI_CC_fileloader_StartFilesAcquisition(
                                    const MHSI_LIST_INFO*                mhsi_file_list,
                                    const MHSI_COLLECTION_CONFIG_PARAMS* collection_config_params)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool            notify_client = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_StartFilesAcquisition");
    MHSI_LOG_FN_ENTRY();

    /*!
     * Check whether file loader is still acquiring Current list or not:
     * If it is, file loader will take the update list into new list
     */
    if (f_mhsi_file_loader_info.current_mhsi_list_ptr == NULL)
    {
        /* first time collection */
        f_mhsi_file_loader_info.current_mhsi_list_ptr = (MHSI_LIST_INFO*)mhsi_file_list;

        f_mhsi_file_loader_info.current_list_cfg_params.mhsi_collection_type =
                                 collection_config_params->mhsi_collection_type;

        /* This will be useful only if colection type is based on Number of Files */
        f_mhsi_file_loader_info.current_list_cfg_params.max_num_files_for_acquisition =
                         collection_config_params->max_num_files_for_acquisition;

        f_mhsi_file_loader_info.current_list_cfg_params.mhsi_cc_file_collection_state_callbk =
                        collection_config_params->mhsi_cc_file_collection_state_callbk;

        f_mhsi_file_loader_info.current_list_cfg_params.mhsi_cc_file_state_callbk =
                            collection_config_params->mhsi_cc_file_state_callbk;

        f_mhsi_file_loader_info.current_list_cfg_params.mhsi_immediate_acquisition_retrial =
                            collection_config_params->mhsi_immediate_acquisition_retrial;

        MHSI_CC_fileloader_UpdateFileLoaderState(
                                MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED,
                                notify_client);
        MHSI_LOG_MIL(("Current list is NULL: new is 0x%X", f_mhsi_file_loader_info.update_mhsi_list_ptr));

        status = MHSI_CC_fileloader_ContinueFileAcquisition();
    }
    else if(f_mhsi_file_loader_info.update_mhsi_list_ptr == NULL)
    {
        /* Update */
        f_mhsi_file_loader_info.update_mhsi_list_ptr = (MHSI_LIST_INFO*)mhsi_file_list;

        f_mhsi_file_loader_info.new_list_cfg_params.mhsi_collection_type =
                                 collection_config_params->mhsi_collection_type;

        /* This will be useful only if colection type is based on Number of Files */
        f_mhsi_file_loader_info.new_list_cfg_params.max_num_files_for_acquisition =
                         collection_config_params->max_num_files_for_acquisition;

        f_mhsi_file_loader_info.new_list_cfg_params.mhsi_cc_file_collection_state_callbk =
                        collection_config_params->mhsi_cc_file_collection_state_callbk;

        f_mhsi_file_loader_info.new_list_cfg_params.mhsi_cc_file_state_callbk =
                            collection_config_params->mhsi_cc_file_state_callbk;

        f_mhsi_file_loader_info.new_list_cfg_params.mhsi_immediate_acquisition_retrial =
                            collection_config_params->mhsi_immediate_acquisition_retrial;

        MHSI_LOG_MIL(("New List has Come, But Current In Progress"));

        MHSI_CC_fileloader_UpdateFileLoaderState(
                                MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING_CURRENT_LIST,
                                notify_client);

        /*
         * Compare the current and updation list and check which file needs to
         * be set for acquisition and which files needs to be cancelled
         */
        status = MHSI_CC_fileloader_CompareUpdateAndCurrentList();
    }
    else
    {
        MHSI_LOG_ERROR(("Starting File Acquisition not possible: Current 0x%X New 0x%X",
                f_mhsi_file_loader_info.current_mhsi_list_ptr,
                f_mhsi_file_loader_info.update_mhsi_list_ptr));
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_StopFileAcquisition
 *****************************************************************************/
 /*!
 *  \brief         This interface will stop the file acquisition
 *
 *  \param[in]     mhsi_file_list -   file list
 *  \param[in]     is_source_stopped - if source is already stopped, delete the
 *                                     files in the process of acquisition
 *                                     if source not yet stopped, cancel all the
 *                                     files set for acquisition
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *  \pre           MHSI is initialised and Ready. Files are scheduled
 *
 *  \post          Files scheduled will be deleted
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_fileloader_StopFilesAcquisition(
                            const MHSI_LIST_INFO* mhsi_file_list,
                            bool is_source_stopped)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool notify_client = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_StopFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    if(is_source_stopped)
    {
        /* incase of source stopped file loader action will synchronous
         * so need to notify client
         */
        if(mhsi_file_list == f_mhsi_file_loader_info.current_mhsi_list_ptr)
        {
            MHSI_CC_fileloader_UpdateFileLoaderState(
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING,
                            notify_client);
        }

        /* Remove the Partially acquired files from the list */
        status = MHSI_CC_fileloader_RemoveScheduledFiles(
                            &(mhsi_file_list->mhsi_file_list));

        if((MHSI_INT_STATUS_OK == status) &&
           (mhsi_file_list == f_mhsi_file_loader_info.current_mhsi_list_ptr))
        {
            MHSI_CC_fileloader_UpdateFileLoaderState(
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED,
                            notify_client);
        }
        f_files_set_for_acquisition = 0U;
    }
    else
    {
        status = MHSI_CC_fileloader_StopAllFileAcquisition(
                                &(mhsi_file_list->mhsi_file_list));
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_FileAcquired
 *****************************************************************************/
 /*!
 *  \brief         This interface will be called when segment/file is acquired.
 *                 The file status will be updated and remaining files will be
 *                 set for acquisition if there are no more files set for
 *                 acquisition
 *
 *  \param[in]     event_payload - Payload containing the handle and version of the
 *                                 file collected
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory.db file is acquired and some of the segments are collected
 *
 *  \post          Remaining segments if any are scheduled for acquisition
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_fileloader_FileAcquired(void * event_payload)
{
    MHSI_INT_STATUS                 status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FILE_COLLECETD_PL* file_collection_pl  =
                                    (MHSI_CC_FILE_COLLECETD_PL*)event_payload;
    MHSI_CC_INT_STATE               mhsi_current_int_state;
    MHSI_LIST_INFO*                 mhsi_list_ptr;
    MHSI_COLLECTION_CONFIG_PARAMS*  list_cfg_params;
    MHSI_CC_FL_FILE_INFO *          collection_file_pointer;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_FileAcquired");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO3(("handle 0x%X reason 0x%X version 0x%X",
                   file_collection_pl->file_handle,
                   file_collection_pl->reason,
                   file_collection_pl->version));

    MHSI_CC_GetInternalState(&mhsi_current_int_state);

    /*
     * When a new list is given to file loader, file loader moves the required
     * handles to new list and cancels the rest in current list. So, go through
     * the list and identify in which list the acquired file is present and
     * inform the respective list callback.
     */

    if(f_mhsi_file_loader_info.current_file_collection_state !=
                MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING_CURRENT_LIST)
    {
        /* Current List */
        mhsi_list_ptr = f_mhsi_file_loader_info.current_mhsi_list_ptr;
        list_cfg_params = &(f_mhsi_file_loader_info.current_list_cfg_params);
    }
    else
    {
        MHSI_LOG_WARN(("UPDATE LIST"));
        /* Update List */
        mhsi_list_ptr = f_mhsi_file_loader_info.update_mhsi_list_ptr;
        list_cfg_params = &(f_mhsi_file_loader_info.new_list_cfg_params);
    }

    if(NULL == mhsi_list_ptr)
    {
        MHSI_LOG_ERROR(("List ptr = NULL, file state changed after collection stopped."));
    }
    else
    {
        collection_file_pointer = (void *)(mhsi_list_ptr->mhsi_file_list.head);

        if((MHSI_CC_INT_STATE_STOPPED == mhsi_current_int_state) ||
          (MHSI_CC_INT_STATE_STOPPING_SOURCE == mhsi_current_int_state))
        {
            /*
             * If the file is acquired while the Source is being stopped or
             * is already stopped, the the file should be deleted
             */
            while(collection_file_pointer != NULL)
            {
                if(collection_file_pointer->file_handle ==
                                        file_collection_pl->file_handle)
                {
                   status = MHSI_CC_FM_DeleteFile(
                                           collection_file_pointer->storage_file_system,
                                           collection_file_pointer->cmp_storage_filename);

                    MHSI_LOG_MIL(("File %s deleted since source is stopped",collection_file_pointer->filename));

                    status = MHSI_SetFileCollectionStatus(
                                            &collection_file_pointer->file_collection_status,
                                            MHSI_CC_INT_FILE_DELETED);
                    break;
                }
                collection_file_pointer = collection_file_pointer->next;
            }
            status = MHSI_INT_STATUS_NOT_OK;
        }
        else
        {
            while(collection_file_pointer != NULL)
            {
                MHSI_LOG_INFO3(("File handle 0x%X file_hdl 0x%X storage name %s file collection status 0x%X size:%u",
                                 collection_file_pointer->file_handle,
                                 file_collection_pl->file_handle,
                                 collection_file_pointer->cmp_storage_filename,
                                 collection_file_pointer->file_collection_status,
                                 collection_file_pointer->compressed_size));

                if(collection_file_pointer->file_handle ==
                                    file_collection_pl->file_handle)
                {
                    /*
                     * If the file was scheduled for collection , then update
                     * the status as Collected
                     */
                    if(MHSI_IS_STATUS_SET(
                                    collection_file_pointer->file_collection_status,
                                    MHSI_CC_INT_FILE_SCHEDULED))
                    {
#ifdef MODULE_TEST_CODE
                    {
                        int test_file_size;
                        BFS_API_GetFileSize(collection_file_pointer->cmp_storage_filename, &test_file_size);
                        if(collection_file_pointer->actual_compressed_size != test_file_size)
                        {
                            MHSI_LOG_WARN(("%s Difference in file size: Org %u bfs %u",
                                           collection_file_pointer->cmp_storage_filename,
                                           collection_file_pointer->compressed_size,
                                           test_file_size));
                        }
                        else
                        {
                            MHSI_LOG_INFO1(("%s Sizes are same Org %u BFS %u",
                                collection_file_pointer->cmp_storage_filename,
                                collection_file_pointer->compressed_size,
                                test_file_size));
                        }
                    }
#endif
                        MHSI_LOG_MIL(("File Acquired %s start_time:%u end_time:%u key_start:%u key_end:%u size: %u, dcmp_size:%u",
                                       collection_file_pointer->cmp_storage_filename,
                                       collection_file_pointer->start_date_time,
                                       collection_file_pointer->end_date_time,
                                       collection_file_pointer->key_start,
                                       collection_file_pointer->key_end,
                                       collection_file_pointer->compressed_size,
                                       collection_file_pointer->decompressed_size));

                        /* file collected */
                        status = MHSI_SetFileCollectionStatus(
                            &(collection_file_pointer->file_collection_status),
                            MHSI_CC_INT_FILE_COLLECTED);
                        /*
                         * Notify Collection Module about the file collected
                         * so that the file can be decompressed/ kept as compressed
                         * depending on the strategy and file acquired notification
                         * can be sent to QC
                         */
                        if(list_cfg_params->mhsi_cc_file_collection_state_callbk)
                        {
                            list_cfg_params->mhsi_cc_file_collection_state_callbk(
                                                        mhsi_list_ptr,
                                                        collection_file_pointer);
                        }

                        if(!MHSI_IS_STATUS_SET(
                                            MHSI_CC_INT_FILE_CANCELLING,
                                            collection_file_pointer->file_collection_status))
                        {
                            /* Once collected, cancel the file acquisition */
                            status = MHSI_CC_SDAL_CancelFileAcquisition(
                                       collection_file_pointer->source_type,
                                       collection_file_pointer->file_handle);

                            if(status == MHSI_INT_STATUS_OK)
                            {
                                /* file set for cancellation */
                                status = MHSI_SetFileCollectionStatus(
                                    &(collection_file_pointer->file_collection_status),
                                    MHSI_CC_INT_FILE_CANCELLING);
                            }
                        }
                    }
                    else
                    {
                        MHSI_LOG_WARN(("File %s acquired but was not scheduled; current collection state 0x%X",
                            collection_file_pointer->cmp_storage_filename,
                            collection_file_pointer->file_collection_status));
                    }
                    break;
                }
                collection_file_pointer = collection_file_pointer->next;
            }
        }

        if (status != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_WARN(("Some problem with File: handle 0x%X reason 0x%X version 0x%X, using list: %s",
                           file_collection_pl->file_handle,
                           file_collection_pl->reason,
                           file_collection_pl->version,
                           ((mhsi_list_ptr == f_mhsi_file_loader_info.current_mhsi_list_ptr)?"Current":"Update")));
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_FileAcquisitionFailed
 *****************************************************************************/
 /*!
 *  \brief          This interface will re-start the file acquisition.after the
 *                  file status returned by SDAL is Failed - be it timeout or
 *                  collection failed.
 *                  The Timeout has to be notified only for the current list.
 *
 *  \param[in]      event_payload -
 *                  handle and reason for the file acquisition failure
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           file/segment is scheduled for acquisition
 *
 *  \post          The file/segment failed for collection is scheduled again
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_fileloader_FileAcquisitionFailed(void* event_payload)
{
    MHSI_INT_STATUS                 status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FILE_FAILURE_PL*        file_collection_failure_pl  =
                                        (MHSI_CC_FILE_FAILURE_PL*)event_payload;
    MHSI_CC_FL_FILE_INFO*           temp_file_node = NULL;
    MHSI_LIST_INFO*                 mhsi_list_ptr = NULL;
    MHSI_COLLECTION_CONFIG_PARAMS*  list_cfg_params = NULL;
    uint8_t                         use_list = MHSI_USE_CURRENT_LIST;
    bool                            file_cancel_found = false;
#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
    static USHORT mhsi_count = 0;
    USHORT mhsi_index=0;
    char rep_str[16]="";
    char *new_filename=NULL; /* new file name */
    NDS_TIME mhsi_time;
    ANSI_TIME ansi_time;
#endif
    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_FileAcquisitionFailed");
    MHSI_LOG_FN_ENTRY();

    /*
     * File collection failure can happen only if timeout is happening or
     * the file is removed from HE, in this case directory db will be
     * updated. So keep trying to collect the file from here. If there is a
     * change in directory db updation will take care of it.
     */
    /*
     * When File collection failure happens it can be either in curren list or
     * new list. This is possible after merging the list if the file is moved to
     * new list and it fails before stopping the current list, so need to check
     * in both lists if they are present
     */
    while(!file_cancel_found)
    {
        switch(use_list)
        {
            case MHSI_USE_CURRENT_LIST:
            {
                if (NULL != f_mhsi_file_loader_info.current_mhsi_list_ptr)
                {
                    temp_file_node  =
                        (void *)(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list.head);
                    /* Current List */
                    mhsi_list_ptr   = f_mhsi_file_loader_info.current_mhsi_list_ptr;
                    list_cfg_params = &(f_mhsi_file_loader_info.current_list_cfg_params);
                }
            }
            break;

            case MHSI_USE_NEW_LIST:
            {
                if (NULL != f_mhsi_file_loader_info.update_mhsi_list_ptr)
                {
                    temp_file_node  =
                        (void *)(f_mhsi_file_loader_info.update_mhsi_list_ptr->mhsi_file_list.head);
                    /* Update List */
                    mhsi_list_ptr   = f_mhsi_file_loader_info.update_mhsi_list_ptr;
                    list_cfg_params = &(f_mhsi_file_loader_info.new_list_cfg_params);
                }
            }
            break;

            default:
            {
                temp_file_node = NULL;
                /*
                 * This case wont come into picture.
                 * But to exit the loop we need to set this as true here
                 */
                file_cancel_found = true;
                MHSI_LOG_INFO3(("Not Handled"));
            }
            break;
        }

        while(temp_file_node != NULL)
        {
            if(temp_file_node->file_handle == file_collection_failure_pl->file_handle)
            {
                file_cancel_found = true;
                MHSI_LOG_INFO1(("File Acquisition Failed File Name %s - Reason 0x%X",
                                        temp_file_node->cmp_storage_filename,
                                        file_collection_failure_pl->reason));
#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
        mhsi_index = mhsi_count%MHSI_MAX_FAILED_INFO;
        new_filename = MHSI_CC_Replace_String((const char *)temp_file_node->cmp_storage_filename,(char *)mhsi_cfg_path,(char *)rep_str);
                    if(new_filename!=NULL)
                    {
            strcpy(file_acquisition_failure.failed_info[mhsi_index].filename,new_filename);
                        free(new_filename);
            file_acquisition_failure.failed_info[mhsi_index].reason = file_collection_failure_pl->reason;
            APIGetLocalNdsCurrentTime(&mhsi_time);
            APIConvertNdsTimeToAnsiTime(&mhsi_time, (struct tm *)&ansi_time);
            ansi_time.tm_year += 1900;
            ansi_time.tm_mon += 1;
            (void)sprintf((char *)file_acquisition_failure.failed_info[mhsi_index].failed_time,"%d-%d-%d %d:%d:%d", ansi_time.tm_year,ansi_time.tm_mon,ansi_time.tm_mday,ansi_time.tm_hour,ansi_time.tm_min,ansi_time.tm_sec);
            file_acquisition_failure.failure_count = mhsi_count >MHSI_MAX_FAILED_INFO?MHSI_MAX_FAILED_INFO:mhsi_index;
            mhsi_count++;
                    }
#endif
                status = MHSI_SetFileCollectionStatus(
                                        &temp_file_node->file_collection_status,
                                        MHSI_CC_INT_FILE_COLLECTION_FAILED);

                if(list_cfg_params && list_cfg_params->mhsi_cc_file_collection_state_callbk)
                {
                    list_cfg_params->mhsi_cc_file_collection_state_callbk(
                                                                mhsi_list_ptr,
                                                                temp_file_node);
                }

                if(!MHSI_IS_STATUS_SET(
                                    MHSI_CC_INT_FILE_CANCELLING,
                                    temp_file_node->file_collection_status))
                {
                    /* Cancel the file if its not cancelled */
                    /* Once collected, cancel the file acquisition */
                    /* Before re-acquiring, cancel the file acquisition */
                    status = MHSI_CC_SDAL_CancelFileAcquisition(
                               temp_file_node->source_type,
                               temp_file_node->file_handle);

                    if(status == MHSI_INT_STATUS_OK)
                    {
                        /* file set for cancellation */
                        status = MHSI_SetFileCollectionStatus(
                            &(temp_file_node->file_collection_status),
                            MHSI_CC_INT_FILE_CANCELLING);
                    }
                }
                break;
            }
            temp_file_node = temp_file_node->next;
        }
        use_list++;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_FileAcquisitionCancelled
 *****************************************************************************/
 /*!
 *  \brief         This interface will decide whetehr to re-acquire the files
 *                 when SDAL notifies CC about the status of file acquisition
 *                 being cancelled - this can happen if
 *                 1. The File has been collected , so there is no need to
 *                    re-acquire the file
 *                 2. The file was cancelled in case of acquisition failure/timeout
 *                    In this case this file has to re-acquired
 *
 *  \param[in]     event_payload - Payload containing the handle and version
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Notification to SDAL for file cancellation was provided
 *
 *  \post          file is cancelled
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_fileloader_FileAcquisitionCancelled(void *event_payload)
{
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FILE_CANCELLED_PL* file_cancel_pl  =
                            (MHSI_CC_FILE_CANCELLED_PL*)event_payload;
    MHSI_CC_FL_FILE_INFO *     collection_file_pointer = NULL;
    uint8_t                    use_list = MHSI_USE_CURRENT_LIST;
    bool                       file_cancel_found = false;
    bool                       acquistion_retry = false;
    bool                       notify_client = true;
    bool                       is_any_file_tobescheduled = false;
    bool                       is_any_file_cancelling = false;
    bool                       is_any_file_scheduled = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_FileAcquisitionCancelled");
    MHSI_LOG_FN_ENTRY();

    while(!file_cancel_found)
    {
        switch(use_list)
        {
            case MHSI_USE_CURRENT_LIST:
            {
                if (NULL != f_mhsi_file_loader_info.current_mhsi_list_ptr)
                {
                    collection_file_pointer =
                        (void *)(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list.head);
                }
                else
                {
                    MHSI_LOG_ERROR(("f_mhsi_file_loader_info.current_mhsi_list_ptr == NULL"));
                    collection_file_pointer = NULL;
                }
            }
            break;

            case MHSI_USE_NEW_LIST:
            {
                
                if (NULL != f_mhsi_file_loader_info.update_mhsi_list_ptr)
                {

                    collection_file_pointer =
                        (void *)(f_mhsi_file_loader_info.update_mhsi_list_ptr->mhsi_file_list.head);
                }
                else
                {
                    MHSI_LOG_ERROR(("f_mhsi_file_loader_info.update_mhsi_list_ptr == NULL"));
                    collection_file_pointer = NULL;
                }
            }
            break;

            default:
            {
                collection_file_pointer = NULL;
                /*
                 * This case wont come into picture.
                 * But to exit the loop we need to set this as true here
                 */
                file_cancel_found = true;
                MHSI_LOG_INFO3(("Not Handled"));
            }
            break;
        }

        while(collection_file_pointer != NULL)
        {
            if(collection_file_pointer->file_handle ==
                                    file_cancel_pl->file_handle)
            {
                file_cancel_found = true;
                status = MHSI_SetFileCollectionStatus(
                                        &collection_file_pointer->file_collection_status,
                                        MHSI_CC_INT_FILE_CANCELLED);

                MHSI_LOG_MIL(("File %s cancelled, file_handle: 0x%X",
                                  collection_file_pointer->filename,
                                  collection_file_pointer->file_handle));


                /* Decrement the number of files set for acquisition */
                f_files_set_for_acquisition--;

                MHSI_LOG_INFO1(("Number of files scheduled 0x%X", f_files_set_for_acquisition));
                /*
                 * Files which were cancelled because of acquisition failure
                 * should be deleted.and retried again
                 * This also handles the file collected in current list
                 * but being cancelled before collecting it.due to update
                 */
                if(!(MHSI_IS_STATUS_SET(
                                    collection_file_pointer->file_collection_status,
                                    MHSI_CC_INT_FILE_COLLECTED)))
                {
                    status = MHSI_CC_FM_DeleteFile(
                                collection_file_pointer->storage_file_system,
                                collection_file_pointer->cmp_storage_filename);
                }

                MHSI_LOG_INFO1(("use_list %u current loading state %u",
                            use_list,
                            f_mhsi_file_loader_info.current_file_collection_state));

                /*
                 * Collection Stopped is updated when File Loader is Stopped
                 * and all the scheduled files are cancelled.
                 * The File Loader state is Updated as STOPPED only when
                 * all the scheduled files are cancelled.
                 *
                 * MHSI_CC_FILE_LOADER_COLLECTION_STATE_WAITING_FOR_CANCELLATION state shall NOT be set
                 * if MHSI_UPDT_OVER_UPDT_OPTIMIZE_ACQUISITION is NOT defined which means we'll first cancel all 
                 * the schedule files before merging update and update_during_update list. In case of
                 * MHSI_UPDT_OVER_UPDT_OPTIMIZE_ACQUISITION, unchanged scheduled files are NOT cancelled therefore
                 * some files could still be in schedule state and we want to deal with them differently here.
                 * To do this we wait for any file which is in MHSI_CC_INT_FILE_CANCELLING state instead of
                 * MHSI_CC_INT_FILE_SCHEDULED. The cancelling state shall be assigned for modified scheduled files
                 * (basically the files changed in update_over_update list) in 
                 * MHSI_CC_fileloader_StopAllModifiedFileAcquisition
                 */
                if((use_list == MHSI_USE_CURRENT_LIST) &&
                   ((f_mhsi_file_loader_info.current_file_collection_state ==
                                MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING) ||
                   (f_mhsi_file_loader_info.current_file_collection_state ==
                                MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING_CURRENT_LIST) ||
                   (f_mhsi_file_loader_info.current_file_collection_state ==
                                MHSI_CC_FILE_LOADER_COLLECTION_STATE_WAITING_FOR_CANCELLATION)))
                {
                    MHSI_LOG_INFO1(("Current File loader State %u file collection status 0x%X",
                            f_mhsi_file_loader_info.current_file_collection_state,
                            collection_file_pointer->file_collection_status));

                    if(!(MHSI_IS_STATUS_SET(
                                    collection_file_pointer->file_collection_status,
                                    MHSI_CC_INT_FILE_COLLECTED)))
                    {
                        status = MHSI_SetFileCollectionStatus(
                                            &(collection_file_pointer->file_collection_status),
                                            MHSI_CC_INT_FILE_NOT_ENABLED);
                    }

                    /*
                     * Continue with new list only if all the files present in
                     * current list which are not required are cancelled
                     */

                    if (f_mhsi_file_loader_info.current_file_collection_state ==
                               MHSI_CC_FILE_LOADER_COLLECTION_STATE_WAITING_FOR_CANCELLATION)
                    {
                        is_any_file_cancelling = MHSI_CC_fileloader_IsAnyFileAvailableByFileState(
                                                      &(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list),
                                                      MHSI_CC_INT_FILE_CANCELLING);
                        if(!is_any_file_cancelling)
                        {
                            MHSI_LOG_MIL(("All the files are cancelled, moving to STOP to proceed further"));
                            MHSI_CC_fileloader_UpdateFileLoaderState(
                                    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED,
                                    notify_client);
                        }
                    }
                    else
                    {
                        is_any_file_scheduled =
                            MHSI_CC_fileloader_IsAnyFileScheduled(
                                        &(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list));

                        if(!is_any_file_scheduled)
                        {
                            if(f_mhsi_file_loader_info.current_file_collection_state ==
                                MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING_CURRENT_LIST)
                            {
                                MHSI_CC_fileloader_UpdateFileLoaderState(
                                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED_DUE_TO_UPDATE,
                                        notify_client);
                                MHSI_LOG_MIL(("Current List Stopped and going for scheduling"
                                                 "Update list but as current list only"));
                                MHSI_CC_fileloader_UpdateFileLoaderState(
                                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED,
                                        notify_client);
                                (void)MHSI_CC_fileloader_ContinueFileAcquisition();
                            }
                            else
                            {
                                MHSI_CC_fileloader_UpdateFileLoaderState(
                                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED,
                                        notify_client);
                            }
                        }
                    }
                }
                else
                {
                    MHSI_LOG_INFO1(("File %s status 0x%X ",
                                  collection_file_pointer->filename,
                                  collection_file_pointer->file_collection_status));

                    /*
                     * If file was cancelled because it was not acquired then retry again
                     * if its a basic event file and String file.
                     * All other files are marked as FAILED and will be retried
                     * for acquisition once all mandatory files(event and String)
                     * are collected
                     */
                    if((!(MHSI_IS_STATUS_SET(
                                          collection_file_pointer->file_collection_status,
                                          MHSI_CC_INT_FILE_COLLECTED))))
                    {
                        if(use_list == MHSI_USE_CURRENT_LIST)
                        {
                            acquistion_retry =
                                        f_mhsi_file_loader_info.current_list_cfg_params.mhsi_immediate_acquisition_retrial;
                        }
                        else if(use_list == MHSI_USE_NEW_LIST)
                        {
                            acquistion_retry =
                                        f_mhsi_file_loader_info.new_list_cfg_params.mhsi_immediate_acquisition_retrial;

                        }
                        else
                        {
                            /* To avoid Misra warning (Rule 14.10) */
                        }

                        status = MHSI_CC_fileloader_CheckIfFileHasToBeRetriedForAcqusition(
                                        collection_file_pointer->file_type,
                                        acquistion_retry);
                        if(MHSI_INT_STATUS_OK == status)
                        {
                            /*
                             * Set the file to ENABLE_RETRY, if the file has
                             * to be retried immediately
                             */
                            MHSI_LOG_INFO1(("File state to ENABLE_RETRY as it has to be scheduled again"));
                            (void)MHSI_SetFileCollectionStatus(
                                &(collection_file_pointer->file_collection_status),
                                MHSI_CC_INT_FILE_RETRY_ENABLED);
                        }
                        status = MHSI_CC_fileloader_ContinueFileAcquisition();
                    }
                    else
                    {
                        /*
                         * Collection Completed is updated only when all the collected files
                         * are cancelled and no file is pending to be acquired
                         */
                        if(use_list == MHSI_USE_CURRENT_LIST)
                        {
                            is_any_file_scheduled =
                                MHSI_CC_fileloader_IsAnyFileScheduled(
                                            &(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list));
                            if(!is_any_file_scheduled)
                            {
                                is_any_file_tobescheduled =
                                    MHSI_CC_fileloader_IsAnyFileToBeScheduled(
                                                &(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list));
                            }
                            if((!is_any_file_scheduled && !is_any_file_tobescheduled) &&
                                (f_mhsi_file_loader_info.current_file_collection_state !=
                                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_SUSPENDED))
                            {
                                MHSI_CC_fileloader_UpdateFileLoaderState(
                                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_COMPLETED,
                                        notify_client);
                            }
                            else
                            {
                                /*
                                 * Once the file is cancelled (after being collected)
                                 * the next file should be set for acquisition
                                 * Otherwise next file will be scheduled only when all
                                 * the files set for acquisition are acquired and cancelled,
                                 * which increases the total acquisition times
                                 */
                                status = MHSI_CC_fileloader_ContinueFileAcquisition();
                            }
                        }
                        /*!
                         * Else is not required because Update List never be completed here
                         */
                    }
                }
                break;
            }
            collection_file_pointer = collection_file_pointer->next;
        }
        use_list++;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_IsAnyFileFailed
 *****************************************************************************/
 /*!
 *  \brief         This function checks if any files are failed and returns.
 *
 *  \param[in]     mhsi_list - Mhsi File List
 *
 *  \return        Returns the status of the request as bool.
 *                 posssible values are
 *                 true - one of the files is failed.
 *                 false - None of the files are failed.
 *
 *****************************************************************************/
static bool MHSI_CC_fileloader_IsAnyFileFailed(const MHSI_LIST* mhsi_list)
{
    MHSI_CC_FL_FILE_INFO*  collection_file_pointer = NULL;
    bool                   is_any_file_failed = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_IsAnyFileFailed");
    MHSI_LOG_FN_ENTRY();

    collection_file_pointer = (void *)(mhsi_list->head);

    while(collection_file_pointer)
    {
        if(MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTION_FAILED))
        {
            is_any_file_failed = true;
            break;
        }
        collection_file_pointer = collection_file_pointer->next;
    }

    MHSI_LOG_FN_EXIT(is_any_file_failed);
    return (is_any_file_failed);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_SetRetryStatusToFailedFiles
 *****************************************************************************/
 /*!
 *  \brief         This function checks if any files are failed and resets the
 *                  state to Retry so that the files will be retried at the
 *                  end of the list
 *
 *****************************************************************************/
static void MHSI_CC_fileloader_SetRetryStatusToFailedFiles(const MHSI_LIST* current_mhsi_list)
{
    MHSI_CC_FL_FILE_INFO*  collection_file_pointer = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_ResetFailedFilesStatus");
    MHSI_LOG_FN_ENTRY();

    collection_file_pointer =
        (void *)(current_mhsi_list->head);

    while(collection_file_pointer)
    {
        if((MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTION_FAILED)) &&
           (!MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                              MHSI_CC_INT_FILE_SCHEDULED)))
        {
            /* Set the file state to NOT_ENABLED as it has to be scheduled again */
            MHSI_LOG_INFO1(("%s File state to ENABLE_RETRY as it has to be scheduled again",
                            collection_file_pointer->filename));
            (void)MHSI_SetFileCollectionStatus(
                            &(collection_file_pointer->file_collection_status),
                            MHSI_CC_INT_FILE_RETRY_ENABLED);
        }
        else
        {
            MHSI_LOG_INFO1(("File %s coll_sta 0x%X file_strategy %u",
                             collection_file_pointer->filename,
                             collection_file_pointer->file_collection_status,
                             collection_file_pointer->file_strategy));
        }
        collection_file_pointer = collection_file_pointer->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_ScheduleFiles
 *****************************************************************************/
 /*!
 *  \brief         This function schedules the files based on segment wise or on number of files.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                    posssible values are
 *                    MHSI_INT_STATUS_OK - Atleast one file is scheduled or file loader is suspended.
 *                    MHSI_INT_STATUS_NOT_OK - None of the files are scheduled.
 *
 *  \pre           directory.db file is acquired and some of the segments are collected
 *
 *  \post          Remaining segments if any are scheduled for acquisition
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_fileloader_ScheduleFiles(void)
{
    MHSI_CC_FL_FILE_INFO*  collection_file_pointer = NULL;
    MHSI_INT_STATUS        status = MHSI_INT_STATUS_NOT_OK;
    uint32_t               last_file_end_date_time = 0U;
    MHSI_INT_FILE_PRIORITY last_file_priority = MHSI_INT_FILE_PRIORITY_START;
    bool                   first_time_collection = true;
    bool                   schedule_file = false;
    bool                   is_decompress_file = false;
    bool                   is_storage_file = true;
    bool                   notify_client = false;
    bool                   continue_loop = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_ScheduleFiles");
    MHSI_LOG_FN_ENTRY();

    collection_file_pointer =
    (void *)(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list.head);

    do
    {
        if(f_mhsi_file_loader_info.current_list_cfg_params.mhsi_collection_type
                                == MHSI_COLLECTION_BASED_ON_SEGMENT)
        {
            /* Segment based Scheduling only if no files are scheduled*/
            if(f_files_set_for_acquisition != 0U)
            {
                status = MHSI_INT_STATUS_OK;
                /* Do not schedule anything fi any files are scheduled */
                break;
            }
        }
        while(collection_file_pointer)
        {
            /*
             * If the status is in NOT_ENABLED means COLLECTED wont be set.
             * So, no need to check for !COLLECTED. File should be retried even
             * if the file is in ENABLE_RETRY state.
             */
            MHSI_LOG_INFO2(("File %s coll_sta 0x%X file_set %u config %u file_strategy %u",
                          collection_file_pointer->filename,
                          collection_file_pointer->file_collection_status,
                          f_files_set_for_acquisition,
                          f_mhsi_file_loader_info.current_list_cfg_params.max_num_files_for_acquisition,
                          collection_file_pointer->file_strategy));
            if((MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                                   MHSI_CC_INT_FILE_NOT_ENABLED) ||
                MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                                   MHSI_CC_INT_FILE_RETRY_ENABLED)) &&
               (collection_file_pointer->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW))
            {
                /* This segment based code is not tested. it needs to be tested */
                if(f_mhsi_file_loader_info.current_list_cfg_params.mhsi_collection_type
                                == MHSI_COLLECTION_BASED_ON_SEGMENT)
                {
                    if(first_time_collection)
                    {
                        /* This contion is to request for the first file in a segment */
                        last_file_end_date_time = collection_file_pointer->end_date_time;
                        last_file_priority = collection_file_pointer->file_priority;
                        schedule_file = true;
                        first_time_collection = false;
                    }
                    else
                    {
                        if((last_file_end_date_time == collection_file_pointer->end_date_time) &&
                            (last_file_priority == collection_file_pointer->file_priority))
                        {
                            /* This condition is to move to the next file in a segment */
                            schedule_file = true;
                        }
                        else
                        {
                            /* One Segment has already been scheduled. So, break the loop */
                            schedule_file = false;
                        }
                    }
                }
                else if(f_mhsi_file_loader_info.current_list_cfg_params.mhsi_collection_type
                                == MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES)
                {
                    if(f_files_set_for_acquisition <
                            f_mhsi_file_loader_info.current_list_cfg_params.max_num_files_for_acquisition)
                    {
                        /* Schedule until the max config is not used */
                        schedule_file = true;
                    }
                    else
                    {
                        /* Break the loop as we have already scheduled the files upto the max config */
                        schedule_file = false;
                    }
                }
                else
                {
                    /* To avoid Misra warning (Rule 14.10) */
                }

                /* Now schedule the file */
                if(schedule_file)
                {
                    MHSI_LOG_MIL(("Start the collection for file %s type 0x%X",
                        collection_file_pointer->filename,
                        collection_file_pointer->file_type));

                    /* file collection enabled */
                    status = MHSI_SetFileCollectionStatus(
                           &(collection_file_pointer->file_collection_status),
                           MHSI_CC_INT_FILE_ENABLED);

                    /* Always acquire to temp partition,
                       temp storage partition = storage partition for first time collection
                    */
                    status = MHSI_GetFileName(
                                 collection_file_pointer->filename,
                                 collection_file_pointer->temp_storage_partition_indx,
                                 collection_file_pointer->cmp_storage_filename,
                                 is_decompress_file,
                                 is_storage_file);

                    status = MHSI_CC_SDAL_AcquireFile(
                                         collection_file_pointer->source_type,
                                         collection_file_pointer->filename,
                                         collection_file_pointer->cmp_storage_filename,
                                         collection_file_pointer->storage_file_system,
                                         &(collection_file_pointer->file_handle));

                    if(status == MHSI_INT_STATUS_OK)
                    {
                        (void)MHSI_SetFileCollectionStatus(
                                    &(collection_file_pointer->file_collection_status),
                                    MHSI_CC_INT_FILE_SCHEDULED);
                        f_files_set_for_acquisition++;
                        MHSI_LOG_INFO1(("File requested %s",
                                      collection_file_pointer->filename));
                    }
                    else
                    {
                        /*
                         * Set the state to NOT_ENABLED and Move the File Loader to suspend
                         * as the file is not found by SDAL. Wait for the AC version change.
                         */
                        (void)MHSI_SetFileCollectionStatus(
                                    &(collection_file_pointer->file_collection_status),
                                    MHSI_CC_INT_FILE_NOT_ENABLED);
                        MHSI_CC_fileloader_UpdateFileLoaderState(
                                MHSI_CC_FILE_LOADER_COLLECTION_STATE_SUSPENDED,
                                notify_client);
                        /*
                         * OK should be returned here, otherwise NOT_OK will be considered as
                         * Nothing is left to schedule by File Loader.
                         */
                        MHSI_LOG_INFO2(("File requested Failed: So suspended %s",
                                      collection_file_pointer->filename));
                        status = MHSI_INT_STATUS_OK;
                        break;
                    }
                }
                else
                {
                    /* It comes only when there are some files scheduled */
                    MHSI_LOG_INFO3(("Max Files already requested files_set %u max_files %u file_status 0x%X",
                                    f_files_set_for_acquisition,
                                    f_mhsi_file_loader_info.current_list_cfg_params.max_num_files_for_acquisition,
                                    collection_file_pointer->file_collection_status));
                    status = MHSI_INT_STATUS_OK;
                    break;
                }
            }
            collection_file_pointer = collection_file_pointer->next;
        }
    }while(continue_loop);

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_ContinueFileAcquisition
 *****************************************************************************/
 /*!
 *  \brief         This interface will continue with the remaining segment/file
 *                 acquisition for MHSI.
 *                 File Loader informs Failed Notifications only on completing
 *                 the list: All the files in the list which are set to
 *                 COLLECT_NOW shouold either be in Collected or failed state.
 *                 Then only the Failed Notification is sent to collection.
 *                 Before that even if the number of files set for acquisition
 *                 are less than the max_number_of_files to be used, file loader
 *                 does not notify Failed and does not request for the file
 *                 which was failed.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory.db file is acquired and some of the segments are collected
 *
 *  \post          Remaining segments if any are scheduled for acquisition
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_fileloader_ContinueFileAcquisition(void)
{
    MHSI_LIST*             current_mhsi_list;
    MHSI_INT_STATUS        status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_INT_STATE      mhsi_current_int_state;
    bool                   is_any_file_failed = false;
    bool                   is_any_file_scheduled = false;
    bool                   notify_client = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_ContinueFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_GetInternalState(&mhsi_current_int_state);

    current_mhsi_list = &(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list);

    MHSI_LOG_INFO3(("files set for collection %u allowed max files  %u",
                            f_files_set_for_acquisition,
                            f_mhsi_file_loader_info.current_list_cfg_params.max_num_files_for_acquisition));

    if((f_mhsi_file_loader_info.current_file_collection_state !=
                      MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING) &&
        (f_mhsi_file_loader_info.current_file_collection_state !=
                      MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED) &&
        (f_mhsi_file_loader_info.current_file_collection_state !=
                      MHSI_CC_FILE_LOADER_COLLECTION_STATE_SUSPENDED))
    {
        status = MHSI_CC_fileloader_ScheduleFiles();
        if(status == MHSI_INT_STATUS_NOT_OK) /* It means All the files scheduled */
        {
            is_any_file_failed = MHSI_CC_fileloader_IsAnyFileFailed(current_mhsi_list);
            is_any_file_scheduled = MHSI_CC_fileloader_IsAnyFileScheduled(current_mhsi_list);
            /* If is_any_file_scheduled OK means all the files are scheduled and cancelled */
            MHSI_LOG_INFO3(("is_any_file_failed %u is_any_file_scheduled %u",
                                    is_any_file_failed,
                                    is_any_file_scheduled));
            if(is_any_file_failed && !is_any_file_scheduled) /* some files are failed */
            {
                MHSI_CC_fileloader_UpdateFileLoaderState(
                                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_FAILED,
                                        notify_client);
                /*
                 * Move the file loader to STARTED to progress in scheduling
                 */
                MHSI_CC_fileloader_UpdateFileLoaderState(
                                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED,
                                        notify_client);

                /* Reset the Failed Files status to NOT_ENABLED before retry */
                MHSI_CC_fileloader_SetRetryStatusToFailedFiles(current_mhsi_list);

                status = MHSI_CC_fileloader_ScheduleFiles();
            }
            else
            {
                /*
                 * If none of the files been failed means all the files which
                 * are given for scheduling with collect now are collected OR
                 * there could be few files failed and few in collecting state
                 * so, wait till the list completes
                 */
                if(!is_any_file_scheduled)
                {
                    MHSI_CC_fileloader_UpdateFileLoaderState(
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_COMPLETED,
                            notify_client);
                }
                else
                {
                    status = MHSI_INT_STATUS_OK;
                }
            }
        }
    }
    else
    {
        MHSI_LOG_ERROR(("Collection Status 0x%X",
                         f_mhsi_file_loader_info.current_file_collection_state));
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *
 *  Function Name  : MHSI_CC_fileloader_ResumeFileAcquisition
 *
 *  Description    : This function will resume the file acquisition if previously
 *                   was not initiated because of Suspended Source/change in AC version
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_fileloader_ResumeFileAcquisition(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    bool            notify_client = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_ResumeFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    /*
      * If the acquisition was stopped because the Source was suspended/ there was
      * a change in the AC version, then the file collection should be resumed if :
      * 1. File Loader Colection State is not STOPPING/STOPPED AND
      * 2. If all the previous files scheduled are completed
      */
    MHSI_LOG_INFO1(("Collection Status 0x%X",
                     f_mhsi_file_loader_info.current_file_collection_state));
    if((f_mhsi_file_loader_info.current_file_collection_state !=
                       MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING) &&
         (f_mhsi_file_loader_info.current_file_collection_state !=
                       MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED))
    {
        if(f_mhsi_file_loader_info.current_file_collection_state ==
                       MHSI_CC_FILE_LOADER_COLLECTION_STATE_SUSPENDED)
        {
            MHSI_CC_fileloader_UpdateFileLoaderState(
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED,
                            notify_client);
            /*
             * Continue with the other file/segment acquisition only if
             * the previous file which were scheduled for acquisition are
             * collected
             */
            /* Continue with the other files */
            status = MHSI_CC_fileloader_ContinueFileAcquisition();
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *
 *  Function Name    MHSI_CC_fileloader_IsAnyFileScheduled
 *
 *  Description      This function checks if any file is scheduled
 *
 *  Param[IN]        list  - list to be searched for the file status
 *
 *  \return          Returns the status of the request as bool.
 *                   posssible values are
 *                   true - one of the files is scheduled.
 *                   false - None of the files are scheduled.
 *
 ******************************************************************************/
static bool MHSI_CC_fileloader_IsAnyFileScheduled(
                                                          const MHSI_LIST* list)
{
    bool                  is_any_file_scheduled = false;
    MHSI_CC_FL_FILE_INFO* temp_file_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_IsAnyFileScheduled");
    MHSI_LOG_FN_ENTRY();

    temp_file_node = (void *)(list->head);

    while(temp_file_node != NULL)
    {
        /* check if any of of the file is still in Scheduled state */
        if(MHSI_IS_STATUS_SET(
                            temp_file_node->file_collection_status,
                            MHSI_CC_INT_FILE_SCHEDULED))
        {
            MHSI_LOG_INFO3(("Scheduled File Addr 0x%X Val 0x%X handle 0x%X, name:%s, strategy: %d, coll_status:%d",
                            &temp_file_node->file_collection_status,
                            temp_file_node->file_collection_status,
                            temp_file_node->file_handle,
                            temp_file_node->filename,
                            temp_file_node->file_strategy,
                            temp_file_node->file_collection_status));
            /* atleast one segment is still scheduled */
            is_any_file_scheduled = true;
            MHSI_LOG_INFO3(("Scheduled File  %s yet to be cancelled",
                           temp_file_node->cmp_storage_filename));
            break;
        }
        temp_file_node = temp_file_node->next;
    }

    MHSI_LOG_FN_EXIT(is_any_file_scheduled);

    return(is_any_file_scheduled);
}

/******************************************************************************
 *
 *  Function Name    MHSI_CC_fileloader_IsAnyFileAvailableByFileState
 *
 *  Description      This function checks if any file is present with the given state.
 *                   If yes then it returns true else false.
 *
 *  Param[IN]        list  - list to be searched for the file status
 *
 *  \return          Returns the status of the request as bool.
 *                   posssible values are
 *                   true - one of the files is present with given file state.
 *                   false - None of the file is present with given file state
 *
 ******************************************************************************/
static bool MHSI_CC_fileloader_IsAnyFileAvailableByFileState(
                                                          const MHSI_LIST* list,
                                                          MHSI_CC_INT_FILE_STATUS file_state)
{
    bool                  is_any_file_scheduled = false;
    MHSI_CC_FL_FILE_INFO* temp_file_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_IsAnyFileAvailableByFileState");
    MHSI_LOG_FN_ENTRY();

    temp_file_node = (void *)(list->head);

    while(temp_file_node != NULL)
    {
        /* check if any of of the file is still in Scheduled state */
        if(MHSI_IS_STATUS_SET(
                            temp_file_node->file_collection_status,
                            file_state))
        {
            MHSI_LOG_INFO1(("Found file with state: %d, Name: %s, File Addr 0x%X Val 0x%X handle 0x%X",
                            file_state,
                            temp_file_node->cmp_storage_filename,
                            &temp_file_node->file_collection_status,
                            temp_file_node->file_collection_status,
                            temp_file_node->file_handle));
            /* atleast one segment is still scheduled */
            is_any_file_scheduled = true;
            break;
        }
        temp_file_node = temp_file_node->next;
    }

    MHSI_LOG_FN_EXIT(is_any_file_scheduled);

    return(is_any_file_scheduled);
}

/******************************************************************************
 *
 *  Function Name    MHSI_CC_fileloader_IsAnyFileToBeScheduled
 *  Description      This function will checks is any file which is set for
 *                      collect now should not be collected or scheduled.
 *                      Nothing should be in NOT_ENABLED state.
 *  Param[IN]        list  - list to be searched for the file status
 *
 *  \return          Returns the status of the request as bool.
 *                   posssible values are
 *                   true - one of the files yet to be scheduled.
 *                   false - None of the files are to be scheduled.
 *
 ******************************************************************************/
static bool MHSI_CC_fileloader_IsAnyFileToBeScheduled(
                                                      const MHSI_LIST* list)
{
    bool                  is_any_file_tobescheduled = false;
    MHSI_CC_FL_FILE_INFO* temp_file_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_IsAnyFileToBeScheduled");
    MHSI_LOG_FN_ENTRY();

    temp_file_node = (void *)(list->head);

    while(temp_file_node != NULL)
    {
        /* check if any of of the file is still in Scheduled state */
        if((temp_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW) &&
           ((!MHSI_IS_STATUS_SET(
                           temp_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_COLLECTED)) &&
            (!MHSI_IS_STATUS_SET(
                           temp_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_SCHEDULED))))
        {
            MHSI_LOG_INFO3(("File file_collection_status 0x%X handle 0x%X",
                            temp_file_node->file_collection_status,
                            temp_file_node->file_handle));
            /* atleast one segment is still scheduled */
            is_any_file_tobescheduled = true;
            MHSI_LOG_INFO3(("Scheduled File  %s yet to be cancelled",
                           temp_file_node->cmp_storage_filename));
            break;
        }
        temp_file_node = temp_file_node->next;
    }

    MHSI_LOG_FN_EXIT(is_any_file_tobescheduled);

    return(is_any_file_tobescheduled);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_UpdateFileLoaderState
 *****************************************************************************/
 /*!
 *  \brief          This function will set the file loader state and also inform
 *                  the collection module about the same
 *
 *  \param[in]      file_loader_state - updated state
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MHSI_CC_fileloader_UpdateFileLoaderState(
                        MHSI_CC_FILE_LOADER_COLLECTION_STATE file_loader_state,
                        bool notify_client)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_UpdateFileLoaderState");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("File Loader State: Prev 0x%X New 0x%X",
                f_mhsi_file_loader_info.current_file_collection_state,
                file_loader_state));

    switch(file_loader_state)
    {
        case MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED:
        case MHSI_CC_FILE_LOADER_COLLECTION_STATE_FAILED:
        case MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED:
        {
            MHSI_LOG_INFO1(("MHSI_CC_fileloader_UpdateFileLoaderState STARTED"));
            MHSI_ASSIGN_STATUS(
                            f_mhsi_file_loader_info.current_file_collection_state,
                            file_loader_state);
        }
        break;

        case MHSI_CC_FILE_LOADER_COLLECTION_STATE_COMPLETED:
        {
            if(f_mhsi_file_loader_info.current_file_collection_state ==
                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED)
            {
                MHSI_LOG_INFO1(("MHSI_CC_fileloader_UpdateFileLoaderState COMPLETED"));
                MHSI_ASSIGN_STATUS(
                            f_mhsi_file_loader_info.current_file_collection_state,
                            file_loader_state);
            }
        }
        break;

        case MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED_DUE_TO_UPDATE:
        {
            if(f_mhsi_file_loader_info.current_file_collection_state ==
                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING_CURRENT_LIST)
            {
                MHSI_ASSIGN_STATUS(
                            f_mhsi_file_loader_info.current_file_collection_state,
                            file_loader_state);
                MHSI_LOG_INFO1(("MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED_DUE_TO_UPDATE"));
            }
        }
        break;

        default:
        {
            /* notify client only if state is completed or stopped */
            notify_client = false;
            MHSI_ASSIGN_STATUS(
                            f_mhsi_file_loader_info.current_file_collection_state,
                            file_loader_state);
        }
        break;
    }

    if(notify_client)
    {
        /* Inform Collection Module about the file loader state */
        if(f_mhsi_file_loader_info.current_list_cfg_params.mhsi_cc_file_state_callbk)
        {
            f_mhsi_file_loader_info.current_list_cfg_params.mhsi_cc_file_state_callbk(
                                f_mhsi_file_loader_info.current_mhsi_list_ptr,
                                file_loader_state);
        }
        if(f_mhsi_file_loader_info.new_list_cfg_params.mhsi_cc_file_state_callbk)
        {
            f_mhsi_file_loader_info.new_list_cfg_params.mhsi_cc_file_state_callbk(
                                f_mhsi_file_loader_info.update_mhsi_list_ptr,
                                file_loader_state);
        }
    }

    if((file_loader_state == MHSI_CC_FILE_LOADER_COLLECTION_STATE_COMPLETED) ||
        (file_loader_state == MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED))
    {
        MHSI_LOG_MIL(("Current List Ptr is made to NULL"));
        f_mhsi_file_loader_info.current_mhsi_list_ptr = NULL;
    }
    else if(file_loader_state ==
                    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED_DUE_TO_UPDATE)
    {
        /*!
         * Current List has been successfully stopped
         * Copy the New List to current List
         */
        f_mhsi_file_loader_info.current_mhsi_list_ptr =
                                f_mhsi_file_loader_info.update_mhsi_list_ptr;
        /* Copy all the CFG to Current: New List has become current list now */
        f_mhsi_file_loader_info.current_list_cfg_params=
                                f_mhsi_file_loader_info.new_list_cfg_params;
        f_mhsi_file_loader_info.new_list_cfg_params.mhsi_cc_file_state_callbk =
                                NULL;
        /* New List ahs become Current now. Make the New as NULL */
        f_mhsi_file_loader_info.update_mhsi_list_ptr = NULL;
        MHSI_LOG_MIL(("Current List Ptr is changes to Update List ptr"));
    }
    else
    {
        /* To avoid Misra warning (Rule 14.10) */
    }


    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/**************************************************************************************
 *
 *  Function Name  : MHSI_CC_fileloader_StopAllFileAcquisition
 *  Description    : This function will stop the acquisition of all the files
 *                   by requesting to SDAL for the same
 *
 *  Param[IN]  :     list  - MHSI list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *************************************************************************************/
static MHSI_INT_STATUS MHSI_CC_fileloader_StopAllFileAcquisition(const MHSI_LIST* list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    MHSI_CC_FL_FILE_INFO*   collection_file_pointer;
    bool                    is_any_file_cancel_requested = false;
    bool                    notify_client = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_StopAllFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    collection_file_pointer = (void *)(list->head);

    MHSI_CC_fileloader_UpdateFileLoaderState(
                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPING,
                        notify_client);

    while(collection_file_pointer != NULL)
    {
        if(MHSI_IS_STATUS_SET(
                            collection_file_pointer->file_collection_status,
                            MHSI_CC_INT_FILE_SCHEDULED))
        {
            /* Cancel only the if it is not cancelling */
            if(!(MHSI_IS_STATUS_SET(
                            collection_file_pointer->file_collection_status,
                            MHSI_CC_INT_FILE_CANCELLING)))
            {
                /* Cancel the file acquisition */
                status = MHSI_CC_SDAL_CancelFileAcquisition(
                           collection_file_pointer->source_type,
                               collection_file_pointer->file_handle);
                if(status == MHSI_INT_STATUS_OK)
                {
                    status = MHSI_SetFileCollectionStatus(
                                    &collection_file_pointer->file_collection_status,
                                   MHSI_CC_INT_FILE_CANCELLING);
                    if (MHSI_INT_STATUS_OK == status)
                    {
                        is_any_file_cancel_requested = true;
                    }
                }
            }
        }
        collection_file_pointer = collection_file_pointer->next;
    }

    /*
     * If any of the scheduled file is set for cancellation, update the
     * file loader state as stopping. Once all the files are cancelled, the state
     * will be moved to Stopped
     */
    if(is_any_file_cancel_requested)
    {
        status = MHSI_INT_STATUS_ASYNC;
    }
    else
    {
        /* set notify client as false as it is synchronous call */
        notify_client = false;
        MHSI_CC_fileloader_UpdateFileLoaderState(
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED,
                            notify_client);
    }
    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/**************************************************************************************
 *
 *  Function Name  : MHSI_CC_fileloader_cancelFile
 *  Description    : This function will request cancelling of the given file if it is not in 
 *                   CANCELLING state.
 *
 *  Param[IN]      : file_node  - File to be cancelled.
 *  Param[OUT]     : is_file_cancelling - true if any file cancelled,false otherwise.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *************************************************************************************/
static MHSI_INT_STATUS MHSI_CC_fileloader_cancelFile(MHSI_CC_FL_FILE_INFO* file_node,
                                                     bool *is_file_cancelling)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_cancelFile");
    MHSI_LOG_FN_ENTRY();

    if(!(MHSI_IS_STATUS_SET(
                    file_node->file_collection_status,
                    MHSI_CC_INT_FILE_CANCELLING)))
    {
        /* Cancel the file acquisition */
        MHSI_LOG_INFO1(("Cancelling file: %s",
                     file_node->filename));
        *is_file_cancelling = true;
        status = MHSI_CC_SDAL_CancelFileAcquisition(
                   file_node->source_type,
                       file_node->file_handle);
        if(status == MHSI_INT_STATUS_OK)
        {
            status = MHSI_SetFileCollectionStatus(
                            &file_node->file_collection_status,
                           MHSI_CC_INT_FILE_CANCELLING);
        }
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/**************************************************************************************
 *
 *  Function Name  : MHSI_CC_fileloader_StopAllModifiedFileAcquisition
 *  Description    : This function will cancel all the scheduled files from existing 
 *                   list IF:
 *                   - File is modified in updated list
 *                   - File is lower priority then then the one in new list that is to 
 *                     be scheduled but maximum parallel requests are already over.
 *                   Other scheduled files will remain scheduled.
 *
 *  Param[IN]      : list  - Pointer to existing file list.
 *  Param[IN]      : new_list - Pointer to New file list.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *************************************************************************************/
MHSI_INT_STATUS MHSI_CC_fileloader_StopAllModifiedFileAcquisition(const MHSI_LIST_INFO *list,
                                                                  const MHSI_LIST_INFO *new_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    bool                    is_any_file_cancelling = false;
    bool                    notify_client = true;
    MHSI_CC_FL_FILE_INFO*   matched_file_node;
    MHSI_CC_FILE_COMPARISON file_comparison;
    uint32_t                max_parallel_requests = 0U;
    MHSI_CC_FL_FILE_INFO*   new_list_file_node;
    bool                    cancel_file = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_StopAllModifiedFileAcquisition");
    MHSI_LOG_FN_ENTRY();

    max_parallel_requests = f_mhsi_file_loader_info.new_list_cfg_params.max_num_files_for_acquisition;
    new_list_file_node = (void *)(new_list->mhsi_file_list.head);

    MHSI_CC_fileloader_UpdateFileLoaderState(
                        MHSI_CC_FILE_LOADER_COLLECTION_STATE_WAITING_FOR_CANCELLATION,
                        notify_client);

    while(new_list_file_node != NULL)
    {
        cancel_file = false;

        file_comparison = MHSI_CC_Collection_GetFileChangeInfo(
                                list,
                                new_list_file_node,
                                &matched_file_node);

        if (MHSI_CC_FILE_COMPARISON_CHANGED == file_comparison)
        {
            max_parallel_requests--;

            MHSI_LOG_INFO1(("File modified new:%s , old: %s [coll_status: %u]",
                                 new_list_file_node->filename,
                                 matched_file_node->filename,
                                 matched_file_node->file_collection_status));
            if(MHSI_IS_STATUS_SET(
                            matched_file_node->file_collection_status,
                            MHSI_CC_INT_FILE_SCHEDULED))
            {
                cancel_file = true;
            }
        }
        else if (MHSI_CC_FILE_COMPARISON_NOT_CHANGED == file_comparison)
        {
            if(MHSI_IS_STATUS_SET(
                            matched_file_node->file_collection_status,
                            MHSI_CC_INT_FILE_COLLECTED) &&
               (MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED == matched_file_node->file_strategy))
            {
                MHSI_LOG_INFO1(("Reducing filter, since this file [%s] shall be deleted",
                                 matched_file_node->filename));
                max_parallel_requests--;
            }
        }
        else if (MHSI_CC_FILE_COMPARISON_ADDED == file_comparison)
        {
            max_parallel_requests--;
        }
        else
        {
            /* MISRA */
        }

        if (true == cancel_file)
        {
            MHSI_LOG_INFO1(("Cancelling scheduled file: %s , strategy: %u,",
                                 matched_file_node->filename,
                                 matched_file_node->file_strategy));
            status = MHSI_CC_fileloader_cancelFile(
                                    matched_file_node, 
                                    &is_any_file_cancelling);

        }

        MHSI_LOG_INFO1(("max_parallel_requests: %u",
                                 max_parallel_requests));
        if (max_parallel_requests == 0U)
        {
            break;
        }

        new_list_file_node = new_list_file_node->next;
    }

    /* Cancel all the scheduled files (if any) since all our parallel requests have been occupied */
    if ((max_parallel_requests == 0U) &&
        (matched_file_node != NULL) )
    {
        matched_file_node = matched_file_node->next;

        while (matched_file_node != NULL)
        {
            if(MHSI_IS_STATUS_SET(
                            matched_file_node->file_collection_status,
                            MHSI_CC_INT_FILE_SCHEDULED))
            {
                MHSI_LOG_INFO1(("Cancelling scheduled file: %s because higher priority files to be scheduled",
                                 matched_file_node->filename));
                status = MHSI_CC_fileloader_cancelFile(
                                    matched_file_node,
                                    &is_any_file_cancelling);
            }

            matched_file_node = matched_file_node->next;
        }
    }

    /*
     * If any of the scheduled file is set for cancellation, update the
     * file loader state as stopping. Once all the files are cancelled, the state
     * will be moved to Stopped
     */
    if(is_any_file_cancelling)
    {
        MHSI_LOG_INFO1(("MHSI_INT_STATUS_ASYNC"));
        status = MHSI_INT_STATUS_ASYNC;
    }
    else
    {
        /* set notify client as false as it is synchronous call */
        notify_client = false;
        MHSI_LOG_INFO1(("Update file loader state to MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED"));
        MHSI_CC_fileloader_UpdateFileLoaderState(
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED,
                            notify_client);
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_RemoveScheduledFiles
 *****************************************************************************/
 /*!
 *  \brief         This interface will
 *                 1. Delete all the files that are scheduled for acquisition
 *
 *  \param[in]     file_list - file list
 *
 *  \pre           MHSI is initialised and Ready. Files are scheduled
 *
 *  \post          Files scheduled will be deleted
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_fileloader_RemoveScheduledFiles(const MHSI_LIST* file_list)
{
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_OK;
    MHSI_CC_FL_FILE_INFO*      collection_file_ptr = NULL;
    MHSI_CC_FL_FILE_INFO*      temp_ptr = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_RemoveScheduledFiles");
    MHSI_LOG_FN_ENTRY();

    if(NULL != file_list)
    {
        collection_file_ptr = (void *)(file_list->head);

        while(collection_file_ptr != NULL)
        {
            temp_ptr = collection_file_ptr->next;

            MHSI_LOG_INFO1(("file %s status 0x%X",
                collection_file_ptr->filename,
                collection_file_ptr->file_collection_status));


            /* Get the node which is scheduled */
            if(
                MHSI_IS_STATUS_SET(
                            collection_file_ptr->file_collection_status,
                            MHSI_CC_INT_FILE_SCHEDULED) &&
               (!(MHSI_IS_STATUS_SET(
                            collection_file_ptr->file_collection_status,
                            MHSI_CC_INT_FILE_COLLECTED))))
            {
                /* Delete the file released */
                status = MHSI_CC_FM_DeleteFile(
                                    collection_file_ptr->storage_file_system,
                                    collection_file_ptr->cmp_storage_filename);

                if(MHSI_INT_STATUS_OK == status)
                {
                    status = MHSI_SetFileCollectionStatus(
                                &collection_file_ptr->file_collection_status,
                                MHSI_CC_INT_FILE_DELETED);
                }
                else
                {
                    MHSI_LOG_INFO1(("file %s deletion failed status %d",
                        collection_file_ptr->cmp_storage_filename,
                        status));

                        /* File deletion can fail if the file is not
                         * yet opened by the source start writing
                         * so set the status as OK.
                         */
                        status = MHSI_INT_STATUS_OK;
                }
            }
            collection_file_ptr = temp_ptr;
        }
    }
    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *
 *  Function Name  : MHSI_CC_fileloader_CheckIfFileHasToBeRetriedForAcqusition
 *
 *  Description    : This function will check if the given file type has to be
 *                   acquired immediately(basic event and string ) or can be
 *                   acquired after all mandatory files are acquired
 *  Param[IN]  :     file_type  - Type of the file
 *                   acquisition_retry - Indicates if the missed segment has to
 *                   be retried for acquisition immediately. *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_fileloader_CheckIfFileHasToBeRetriedForAcqusition(
                                            MHSI_INT_FILE_TYPE file_type,
                                            bool acquisition_retry)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_CheckIfFileHasToBeRetriedForAcqusition");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_PARAMS(("File Type 0x%X",file_type));

    if(acquisition_retry)
    {
        switch(file_type)
        {
            case MHSI_INT_FILE_TYPE_SERVICE:
            case MHSI_INT_FILE_TYPE_EVENT:
            case MHSI_INT_FILE_TYPE_STRING:
            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION:
            case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
            {
                status = MHSI_INT_STATUS_OK;
            }
            break;

            case MHSI_INT_FILE_TYPE_EVENT_BINXML:
            case MHSI_INT_FILE_TYPE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
            case MHSI_INT_FILE_TYPE_STATIC_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_GROUP:
            case MHSI_INT_FILE_TYPE_STATIC:
            case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
            {
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;

            default:
            break;
        }
    }
    else
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_LOG_INFO1(("File retry not required file type %u acquisition_retry %d",
            file_type,acquisition_retry));
    }

    /* Now the retry is taken care in MHSI_CC_fileloader_ContinueFileAcquisition() */

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_fileloader_CompareUpdateAndCurrentList
 *****************************************************************************/
 /*!
 *  \brief         This interface will
 *                 1. Cancel the files that are scheduled for acquisition which
 *                      are not required for new List
 *                 2. Move the required file handles from Current list to New List
 *                 3. TBD - Sairam: Segment Based file loading should be handled
 *                          Currently, its based on Number of files based
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *  \pre           MHSI is initialised and Ready. Files are scheduled in current
 *                  list
 *
 *  \post          Files scheduled will be cancelled if not required
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_fileloader_CompareUpdateAndCurrentList(void)
{
    MHSI_CC_FL_FILE_INFO* current_list;
    MHSI_CC_FL_FILE_INFO* new_list;
    uint32_t              max_files_set_for_acquisition;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_NOT_OK;
    bool                  atleast_one_scheduled = false;
    bool                  notify_client = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_fileloader_CompareUpdateAndCurrentList");
    MHSI_LOG_FN_ENTRY();

    new_list     = (void *)(f_mhsi_file_loader_info.update_mhsi_list_ptr->mhsi_file_list.head);
    max_files_set_for_acquisition = f_mhsi_file_loader_info.new_list_cfg_params.max_num_files_for_acquisition;

    MHSI_LOG_INFO3(("Max Files set for Acquisiton %u", max_files_set_for_acquisition));
    while((new_list != NULL) && (max_files_set_for_acquisition))
    {
        /* Check for the files set for Collect NOW Only */
        if(new_list->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)
        {
            /*!
             * Reduce this as we should acquire only the max files set for
             * acquisition
             */
            max_files_set_for_acquisition--;
            current_list =
                (void *)(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list.head);
            while(current_list != NULL)
            {
                /*!
                 * Check for the files scheduled from current list and compare
                 * with the update list. If any file is already from current
                 * list and if it needs to be collected in update list, then
                 * move the file handle to the update list. If not it will be
                 * cancelled now.
                 */
                if(MHSI_IS_STATUS_SET(current_list->file_collection_status,
                                      MHSI_CC_INT_FILE_SCHEDULED))
                {
                    MHSI_LOG_INFO1(("NewList file Name %s CurList file name %s [coll status: %d]",
                                     new_list->filename,
                                     current_list->filename,
                                     current_list->file_collection_status));
                    if(strcmp(new_list->filename, current_list->filename) == 0)
                    {
                        /*!
                         * The same file is already scheduled in current list.
                         * So, Assign the handle to the current list.
                         */
                        /*!
                         * atleast_one_scheduled should not be made true here
                         * as the scheduled file collection status will be set to
                         * NOT_ENABLED. So, there wont be a file scheduled in
                         * current list when collection status is changed.
                         * There was a problem that the last file in current list
                         * is moved to update list and update list is given to
                         * file loader. in that case, file loader moves that last
                         * file to update list but does not start the update liast
                         * as we made atleast_one_scheduled to true even after
                         * moving the file to update list
                         */
                        MHSI_LOG_MIL(("File Moved to Update List %s",
                                         current_list->filename));
                        new_list->file_handle = current_list->file_handle;
                        new_list->file_collection_status =
                                        current_list->file_collection_status;
                        strcpy(new_list->cmp_storage_filename, current_list->cmp_storage_filename);
                        current_list->file_handle = MHSI_INVALID_FILE_HANDLE;
                        /*!
                         * Move file collection status to NOT Enabled as we
                         * are not giong to use this further
                         */
                        MHSI_LOG_INFO1(("Current Coll Status 0x%x New Coll Stat 0x%x",
                                        current_list->file_collection_status,
                                        new_list->file_collection_status));
                        (void)MHSI_SetFileCollectionStatus(
                                        &(current_list->file_collection_status),
                                        MHSI_CC_INT_FILE_NOT_ENABLED);
                        MHSI_LOG_INFO1(("Current Coll Status 0x%X New Coll Stat 0x%X Addr 0x%X 0x%X",
                                        current_list->file_collection_status,
                                        new_list->file_collection_status,
                                        &(current_list->file_collection_status),
                                        &(new_list->file_collection_status)));
                        status = MHSI_INT_STATUS_OK;
                        break;
                    }
                }
                current_list = current_list->next;
            }
        }
        new_list = new_list->next;
    }
    current_list = (void *)(f_mhsi_file_loader_info.current_mhsi_list_ptr->mhsi_file_list.head);
    while(current_list != NULL)
    {
        /*!
         * Cancel all the files which are not required from the current list
         */
        if(MHSI_IS_STATUS_SET(current_list->file_collection_status,
                              MHSI_CC_INT_FILE_SCHEDULED))
        {
            if(!(MHSI_IS_STATUS_SET(current_list->file_collection_status,
                              MHSI_CC_INT_FILE_CANCELLING)))
            {
                /* File is scheduled but does not match with new list */
                status = MHSI_CC_SDAL_CancelFileAcquisition(
                                           current_list->source_type,
                                           current_list->file_handle);
                if(status == MHSI_INT_STATUS_OK)
                {
                    (void)MHSI_SetFileCollectionStatus(
                        &(current_list->file_collection_status),
                        MHSI_CC_INT_FILE_CANCELLING);
                }
                MHSI_LOG_INFO1(("SDAL File %S Cancel Status 0x%X",
                                 current_list->filename,
                                 status));
            }
            atleast_one_scheduled = true;
        }
        current_list = current_list->next;
    }
    /*!
     * Move the state to Stopped due to update, if no files are to be
     * cancelled in the current list.
     * Timing Issue: There could be a problem where some files are colected
     * and application container changed. So, the rest of the files fails
     * and will be changed to NOT_ENABLED state. So, in this case, there are
     * no files in acquiring state or in cancelling state but still Current
     * file loade list exists.
     * This case should be handled by checking for both cases where if
     * nothing are scheduled and are in cancelling state. lets Go For
     * continue File acquisition from here itself.
     */
    if(!atleast_one_scheduled)
    {
        MHSI_LOG_INFO1(("There are no files to Cancel: All files Handles moved to Update List"));
        MHSI_CC_fileloader_UpdateFileLoaderState(
                    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED_DUE_TO_UPDATE,
                    notify_client);
        MHSI_CC_fileloader_UpdateFileLoaderState(
                    MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED,
                    notify_client);

        /* If no file is set for cancellation and also not scheduled
         * the file loader should continue with the new list acquisition
         */
        MHSI_LOG_INFO1(("There are no files set for acquisition: Continue with Updated List"));

        status = MHSI_CC_fileloader_ContinueFileAcquisition();
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


#ifdef LISTENR_TEST_CODE
void MHSI_FileLoaderTest(void)
{
    MHSI_Get_Dirdb();
}
#endif

#ifdef MHSI_GLOBAL_DATA_PRINT
void MHSI_Print_FileLoader_Stats(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_Print_FileLoader_Stats");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_FATAL(("Files Set %u Collection State %u C Max %u Type %u Retrial %u Ptr 0x%X U Max %u Type %u Retrial %u Ptr 0x%X",
                    f_files_set_for_acquisition,
                    f_mhsi_file_loader_info.current_file_collection_state,
                    f_mhsi_file_loader_info.current_list_cfg_params.max_num_files_for_acquisition,
                    f_mhsi_file_loader_info.current_list_cfg_params.mhsi_collection_type,
                    f_mhsi_file_loader_info.current_list_cfg_params.mhsi_immediate_acquisition_retrial,
                    f_mhsi_file_loader_info.current_mhsi_list_ptr,
                    f_mhsi_file_loader_info.new_list_cfg_params.max_num_files_for_acquisition,
                    f_mhsi_file_loader_info.new_list_cfg_params.mhsi_collection_type,
                    f_mhsi_file_loader_info.new_list_cfg_params.mhsi_immediate_acquisition_retrial,
                    f_mhsi_file_loader_info.update_mhsi_list_ptr));
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}
#endif

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
void MHSI_CC_Get_Failure_info(MHSI_CC_FILE_FAILURE_DIAG *failure_data)
{
    memcpy(failure_data,&file_acquisition_failure,sizeof(MHSI_CC_FILE_FAILURE_DIAG));
}

#endif
