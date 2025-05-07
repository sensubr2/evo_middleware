/*****************************************************************************
* Copyright (c) 2010  : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        : MHSI
*  Task/Module Name    : MHSI Collection and updates Handler
*  File Name           : mhsi_cc_collection.c
*  Author              : RameshBabu P
*  Originated          : 10/05/2010
*
*  Description         : Handles the MHSI collection and updates.
*
******************************************************************************/

/* ANSI Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <stdlib.h>
#include <time.h>
#include <dirent.h>
#include <sys/types.h>
#include <sys/stat.h>

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* CMCF Includes */
#include "system_common.h"
#include "systemitc_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"

/* SafeC includes */
#ifdef ENABLE_SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#endif

/* API Includes */
#include "apimhsi_event.h"
#include "systemitc_api.h"
#include "dbengine_api.h"
#include "locator.h"

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
#include "apirtc.h"
#endif

/* Inter Module */
#include "mhsi_internal.h"
#include "mhsi_cfg.h"
#include "mhsi_cc_iftoqc.h"
#include "mhsi_cc_internal.h"

#include "mhsi_qc_iftocc.h"
#include "mhsi_qc_internal.h"
#include "mhsi_cc_utility.h"
#include "mhsi_cc_collection.h"
#include "mhsi_cc_fmgr_if.h"
#include "mhsi_cc_file_loader.h"
#include "mhsi_cc_directory_db.h"
#include "mhsi_cc_depth_decider.h"
#include "mhsi_cc_partition.h"
#include "mhsi_log.h"
#include "mhsi_memman.h"
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
#include "ibsi.h"
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
#include "mhsi_extended.h"
#endif


/* Maximum number of files can be requested by CC at once to QC for release */
#define MAX_MHSI_FILES_TO_BE_RELEASED   (20U)

#ifdef ENABLE_IBSI_SUPPORT
#define MHSI_BASIC_DIRECTORY_DB_COLUMN_FILE_NAME "d_filename"
#else
#define MHSI_BASIC_DIRECTORY_DB_COLUMN_FILE_NAME "filename"
#endif /* ENABLE_IBSI_SUPPORT */

/*!
 * \brief  Array of file info nodes which will be pushed into mhsi free stack.
 */
static MHSI_CC_FL_FILE_INFO f_mhsi_file_list_info[MHSI_MAXIMUM_NUMBER_FILES];

/*!
 * \brief Storage of directory.db name which is acquired.
 */
char f_collected_directory_db_storage_name[MHSI_MAX_FILE_NAME_LENGTH];

/*!
 * \brief  List of updated files to be collected, will be used as current list
 */
MHSI_LIST_INFO f_mhsi_current_file_list_info;

/*!
 * \brief  List of updated files to be collected, will be used during updates
 */
MHSI_LIST_INFO f_mhsi_updates_file_list_info;

/*!
 * \brief  List of updated files to be collected, will be used when updates
 * happening during updates
 */
MHSI_LIST_INFO f_mhsi_updates_during_updates_file_info;

/*!
 * \brief  updates handler.
 */
MHSI_CC_UPDATION_HANDLER f_mhsi_cc_updates_handler;

/*!
 * \brief Deletion list.
 * Files that couldn't be deleted due to a non-available partition will be added to this list.
 * And once the partition is available it will be deleted
 */
MHSI_LIST_INFO        f_mhsi_cc_delete_file_list_info;

/*!
 * \brief  Stack holds the free file info nodes
 */
MHSI_STACK g_free_mhsi_file_collection_info;

/*!
 * \brief  variable to check if an update is necessary or not for lang change or dynamic config case.
 */
bool f_is_update_necessary = false;

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
MHSI_CC_STOP_REASON f_mhsi_stop_reason = MHSI_STOP_REASON_INVALID;
static bool f_is_old_db_notified = false;
static bool f_update_in_progress = false;
#endif

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO

#if (defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_INFINITE_UX_SUPPORT))
#define MHSI_IBSI_DAIG_HEADER_START  "****** IBSI DIAGNOSTICS INFO START(Middleware) ******\n"
#define MHSI_IBSI_DAIG_HEADER_END    "****** IBSI DIAGNOSTICS INFO END(Middleware) ******\n"
#else
#define MHSI_IBSI_DAIG_HEADER_START  "*********** MHSI DIAGNOSTICS INFO START ***********\n"
#define MHSI_IBSI_DAIG_HEADER_END    "*********** MHSI DIAGNOSTICS INFO END ***********\n"
#endif

static const UBYTE *f_mhsi_diagnostics_info_start = (UBYTE *) MHSI_IBSI_DAIG_HEADER_START;
static const UBYTE *f_mhsi_diag_update_list_start = (UBYTE *)"\n ************* UPDATES LIST **************\n ";
static const UBYTE *f_mhsi_diag_updates_during_updates_list_start = (UBYTE *)"\n *********** UPDATES DURING UPDATES LIST ************\n ";
static const UBYTE *f_mhsi_failure_diagnostics_info_start = (UBYTE *)"*********** MHSI FAILURE DIAGNOSTICS INFO  START***********\n";
static const UBYTE *f_mhsi_failure_diagnostics_info_end = (UBYTE *)"*********** MHSI FAILURE DIAGNOSTICS INFO END***********\n";
static const UBYTE *f_mhsi_diagnostics_info_end = (UBYTE *) MHSI_IBSI_DAIG_HEADER_END;

extern uint8_t  mhsi_cfg_path[32];
extern uint32_t mhsi_total_memory;
#define MHSI_RICH_DATA  "rich_meta_data-strings-segment"
#define MHSI_RICH_DATA_REP  "r_m_d-s-s"

#endif

#ifdef TEST_CODE
void printfileloaderlist(MHSI_LIST_INFO *list_info);
#endif

static bool MHSI_CC_Collection_IsBinXMLFile(MHSI_INT_FILE_TYPE file_type);

static void MHSI_CC_Collection_InvalidateList(
                                    MHSI_LIST_INFO *mhsi_list,
                                    bool            push_list_to_free_list);

static void MHSI_CC_Collection_FileLoaderStateChangeCallback(
                            MHSI_LIST_INFO* mhsi_list_info,
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE file_loader_state);

static void MHSI_CC_Collection_AddNodesToCurrentlistForNewFiles(
                                    MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

static void MHSI_CC_Collection_MarkFilesToBeDeletedToGainMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_CC_FL_FILE_INFO*   current_file_node,
                                    uint32_t*               memory_gained);

static void MHSI_CC_Collection_FU_MarkAllFilesInUpdationListToCollect(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

static void MHSI_CC_Collection_FU_MarkAllCollectedFilesAsLockNotPossibleForQC(
                                    const MHSI_LIST_INFO *current_list);

static void MHSI_CC_Collection_PU_DecideFilesToBeDeletetedToGainMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

static void MHSI_CC_Collection_PU_CompareListAfterFileDeletion(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

static void MHSI_CC_Collection_PU_UpdateCollectionStatusToCurrentList(
                                    const MHSI_LIST_INFO* mhsi_list_info);

static MHSI_INT_STATUS MHSI_CC_Collection_DeleteCollectedFiles(
                                    const MHSI_LIST_INFO* mhsi_file_list,
                                    MHSI_INT_FILE_TYPE type);


static MHSI_INT_STATUS MHSI_CC_Collection_HandleUpdates(
                                    const MHSI_LIST_INFO *mhsi_list_info,
                                    bool lang_changed);

static MHSI_INT_STATUS MHSI_CC_Collection_CheckIfFullScheduleUpdate(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list,
                                    MHSI_CC_UPDATION_TYPE_REASON *updation_reason);

static MHSI_INT_STATUS MHSI_CC_Collection_StopCurrentListRequiredFilesQCAccess(
                                    const MHSI_LIST_INFO *current_list);


static MHSI_INT_STATUS MHSI_CC_Collection_DeleteCurrentListRequiredFilesToGainMemory(
                                    const MHSI_LIST_INFO *current_list);

static MHSI_INT_STATUS MHSI_CC_Collection_MarkFilesToBeReleasedForGainingRequiredMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    uint32_t        partition_index,
                                    bool            release_all_files,
                                    uint32_t        memory_required_for_update,
                                    uint32_t       *memory_gained_by_releasing_files);

static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideFilesToBeDeletetedToGainMemory(
                                    const MHSI_LIST_INFO* current_list,
                                    const MHSI_LIST_INFO* updation_list);

static MHSI_INT_STATUS MHSI_CC_Collection_FU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                            const MHSI_LIST_INFO*   current_list,
                                            const MHSI_LIST_INFO*   updation_list,
                                            uint32_t                min_depth_index,
                                            uint32_t                partition_index,
                                            uint32_t                memory_required_to_do_updation,
                                            uint32_t                memory_available_to_do_updation);

static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideFilesToBeReleasedToGainMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

static MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideFilesToBeReleasedToGainMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

static MHSI_INT_STATUS MHSI_CC_Collection_PU_CheckIfAnyFilesAreYetToBeReleasedByQC(
                                    const MHSI_LIST_INFO *current_list);

static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideMemoryToBeGainedForKeepingSameNumOfNodes(
                                    const MHSI_LIST_INFO*   current_list,
                                    const MHSI_LIST_INFO*   updation_list,
                                    uint32_t          update_list_start_node_index,
                                    uint32_t          update_list_end_node_index,
                                    uint32_t          memory_available_to_do_updation);

static MHSI_INT_STATUS MHSI_CC_Collection_FU_DeleteCurrentList(
                                    MHSI_LIST_INFO *current_list);

static MHSI_INT_STATUS MHSI_CC_Collection_FU_MoveListFromUpdationToCurrent(void);

static MHSI_INT_STATUS MHSI_CC_Collection_PU_HandleUpdationSubSequence(void);

static MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideUpdateListLoadingWithFreeMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);


static MHSI_INT_STATUS MHSI_CC_Collection_PU_CheckIfUpdateListCollectionCompleted(
                                    const MHSI_LIST_INFO *updation_list);

static MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideFilesToBeReleasedForReplacingUpdatedFile(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

MHSI_INT_STATUS MHSI_CC_Collection_PU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                    const MHSI_LIST_INFO* current_list,
                                    uint32_t        memory_to_be_retailed_in_current_list);

static MHSI_INT_STATUS MHSI_CC_Collection_PU_UpdateUpdatedFilesToCurrentList(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list);

static MHSI_INT_STATUS MHSI_CC_Collection_PU_DeleteRemovedFilesFromCurrentList(
                                    MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO*   updation_list);

static MHSI_INT_STATUS MHSI_CC_Collection_HandleUpdatesDuringUpdates(
                                    MHSI_LIST_INFO *updates_during_updates_list,
                                    bool lang_changed);

static void MHSI_CC_Collection_FindUpdationType(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list,
                                    MHSI_CC_UPDATION_TYPE *updation_type,
                                    MHSI_CC_UPDATION_TYPE_REASON *updation_reason,
                                    bool *is_language_changed,
                                    bool lang_changed);

static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideUpdateListLoadingWithFreeMemory(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list);

static MHSI_INT_STATUS MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                    const MHSI_LIST_INFO*         updation_list,
                                    MHSI_CC_UPDATION_TYPE   updation_type);

static void MHSI_CC_Collection_MergeLists(
                                    MHSI_LIST_INFO *current_updation_list,
                                    MHSI_LIST_INFO *new_updation_list);

static void MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                    MHSI_LIST_INFO* current_updation_list,
                                    MHSI_LIST_INFO* updated_updation_list);

static void MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                    MHSI_LIST_INFO *current_updation_list,
                                    MHSI_LIST_INFO *updated_updation_list,
                                    MHSI_CC_UPDATION_TYPE updation_type);

static void MHSI_CC_Collection_StopList(MHSI_LIST_INFO* file_list_to_stop,
                                    bool            is_source_stopped);

static void MHSI_CC_SetSegmentReplacementInProgress(bool replacement_state);

static MHSI_INT_STATUS MHSI_CC_Collection_IsAnyFileLockedByQC(
                                                    const MHSI_LIST_INFO *current_list,
                                                    MHSI_CC_QC_FILE_ACCESS_INFO qc_access_info,
                                                    MHSI_INT_FILE_TYPE type);
static int MHSI_QC_HandleDirDBVersionDiff_Callback(void *pContext,
                                                              int num_line,
                                                              char** parameter_array,
                                                              char** param);

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
static void MHSI_CC_Serialize_Diagnostic_information(MHSI_CC_FL_FILE_INFO *collection_file_pointer,
                                                                            UBYTE *diaginfo_buffer, USHORT buffer_size);
char *MHSI_CC_Replace_String(const char *s, char *old_str, char *rep_str);

#endif

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)

static MHSI_INT_STATUS GetOldDirectoryDBName(char* old_dir_name);

static void MHSI_QC_CloseOldDB(MHSI_CC_STOP_REASON reason);

static void MHSI_QC_CloseAllDB(void);

static void MHSI_CC_Update_Collection_Status();

static MHSI_INT_STATUS GetCurrentDirectoryDBName(char* current_dir_name);

static void MHSI_QC_HandleLangChange(char* old_file_name );

#endif /* defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) */

static MHSI_INT_STATUS GetDirectoryVersion(char *file_name, int *dir_ver);

static MHSI_INT_STATUS ValidateFileData(MHSI_LIST_INFO *mhsi_list, char *source_file_name,
                                    char *destination_file_name, int file_cmp_size, int file_dcomp_size);

bool f_is_lang_changed = false;

char f_mhsi_collection_changed_preferred_language[MHSI_MAX_LANG_BYTES];

static bool f_release_for_replace = false;

static bool f_segment_replacement_mutex_locked = false;

/* Store Thread id and count of g_mhsi_cc_file_access_mutex */
static uint32_t f_mhsi_tid = 0U;
static uint32_t f_mhsi_tid_cnt = 0U;

extern bool f_is_dir_db_monitoring_enabled;

extern SYSTEMUTIL_THR_Mutex_t g_mhsi_segment_replacement_mutex;

/* This will be used by CC & QC to lock and unlock the semaphore */
extern SYSTEMUTIL_THR_Mutex_t g_mhsi_cc_file_access_mutex;

/* directory.db file information */
extern MHSI_DIRECTORY_FILE_INFO f_mhsi_directory_file_info;

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
extern void MjdToYMD(USHORT mjd, USHORT *year, UBYTE *month, UBYTE *day);
#endif

/*******************************************************************************
* Function Name: MHSI_CC_IsUpdateReq
*******************************************************************************/
/*!
* @brief
*
* @param[in] MHSI_CC_IsUpdateReq(void
*
* @retval    true if update is required.
*            false otherwise.
*******************************************************************************/
bool MHSI_CC_IsUpdateReq(void)
{
    return f_is_update_necessary;
}

/*******************************************************************************
* Function Name: MHSI_CC_SetUpdateRequiredStatus
*******************************************************************************/
/*!
* @brief    Set if update is required.
*
* @param[in] update_req
*
*******************************************************************************/
void MHSI_CC_SetUpdateRequiredStatus(bool update_req)
{
    f_is_update_necessary = update_req;
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_IsCollectionPending
 *****************************************************************************/
 /*!
 *  \brief         Checks if any files are pending for download
 *
 *  \return        Returns true or false depending if there are any
 *                 files pending for download.
 *
 *****************************************************************************/
bool MHSI_CC_Collection_IsCollectionPending(void)
{
    bool is_collection_pending = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_IsCollectionPending");
    MHSI_LOG_FN_ENTRY();

    if ((MHSI_CC_LIST_COLLECTION_STATE_COLLECTING == f_mhsi_current_file_list_info.file_list_collection_state) ||
        (MHSI_CC_LIST_COLLECTION_STATE_COLLECTING == f_mhsi_updates_file_list_info.file_list_collection_state))
    {
        is_collection_pending = true;
    }

    MHSI_LOG_FN_EXIT((uint32_t)is_collection_pending);
    return is_collection_pending;
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_Reset
 *****************************************************************************/
 /*!
 *  \brief         This interface will initialise the file list
 *
 *  \pre           Either MW has requested MHSI to Initialise ot Terminate
 *
 *  \post          file structure is initialised to default values
 *****************************************************************************/
void MHSI_CC_Collection_Reset(void)
{
    uint8_t loop_index;
    MHSI_CFG_ALL_INFO* information;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_Reset");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&information);

    /* Initialse File List and Push it into the stack */
    for(loop_index = 0U; loop_index < MHSI_MAXIMUM_NUMBER_FILES; loop_index++)
    {
        f_mhsi_file_list_info[loop_index].file_handle = MHSI_INVALID_FILE_HANDLE;
        f_mhsi_file_list_info[loop_index].file_type = MHSI_INT_FILE_TYPE_START;
        f_mhsi_file_list_info[loop_index].version = MHSI_INVALID_VERSION_NUMBER;
        f_mhsi_file_list_info[loop_index].file_collection_status =
                                                MHSI_CC_INT_FILE_NOT_ENABLED;
        f_mhsi_file_list_info[loop_index].qc_access_info =
                                                MHSI_CC_QC_FILE_ACCESS_INFO_START;
        f_mhsi_file_list_info[loop_index].file_decmp_strategy = MHSI_CC_FILE_DECOMPRESSION_INFO_START;

        f_mhsi_file_list_info[loop_index].filename[0] = '\0';
        f_mhsi_file_list_info[loop_index].cmp_storage_filename[0] = '\0';

        /* push all the files into stack */
        if ( g_free_mhsi_file_collection_info.Push != NULL )
        {
            (g_free_mhsi_file_collection_info.Push)(&g_free_mhsi_file_collection_info,
                           &f_mhsi_file_list_info[loop_index]);
        }
    }

    f_mhsi_current_file_list_info.current_date_time = 0U;
    f_mhsi_current_file_list_info.partitions_list.num_partitions= 0U;
    if(NULL != f_mhsi_current_file_list_info.partitions_list.partition_mem_info)
    {
        MHSI_MemFree(f_mhsi_current_file_list_info.partitions_list.partition_mem_info);
        f_mhsi_current_file_list_info.partitions_list.partition_mem_info = NULL;
    }
    f_mhsi_current_file_list_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;
    f_mhsi_current_file_list_info.dependent_notifications.num_notifications = 0U;
    f_mhsi_current_file_list_info.dependent_notifications.notification_mask = 0U;
    f_mhsi_current_file_list_info.dependent_notifications.segment_available = false;


    f_mhsi_updates_file_list_info.current_date_time = 0U;
    f_mhsi_updates_file_list_info.partitions_list.num_partitions= 0U;
    if(NULL != f_mhsi_updates_file_list_info.partitions_list.partition_mem_info)
    {
        MHSI_MemFree(f_mhsi_updates_file_list_info.partitions_list.partition_mem_info);
        f_mhsi_updates_file_list_info.partitions_list.partition_mem_info = NULL;
    }
    f_mhsi_updates_file_list_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;
    f_mhsi_updates_file_list_info.dependent_notifications.num_notifications = 0U;
    f_mhsi_updates_file_list_info.dependent_notifications.notification_mask = 0U;
    f_mhsi_updates_file_list_info.dependent_notifications.segment_available = false;


    f_mhsi_updates_during_updates_file_info.current_date_time = 0U;
    f_mhsi_updates_during_updates_file_info.current_date_time = 0U;
    f_mhsi_updates_during_updates_file_info.partitions_list.num_partitions= 0U;
    if(NULL != f_mhsi_updates_during_updates_file_info.partitions_list.partition_mem_info)
    {
        MHSI_MemFree(f_mhsi_updates_during_updates_file_info.partitions_list.partition_mem_info);
        f_mhsi_updates_during_updates_file_info.partitions_list.partition_mem_info = NULL;
    }
    f_mhsi_updates_during_updates_file_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;
    f_mhsi_updates_during_updates_file_info.dependent_notifications.num_notifications = 0U;
    f_mhsi_updates_during_updates_file_info.dependent_notifications.notification_mask = 0U;
    f_mhsi_updates_during_updates_file_info.dependent_notifications.segment_available = false;


    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_Initialise
 *****************************************************************************/
 /*!
 *  \brief         This interface will initialise the file list
 *
 *  \post          file structure is initialised
 *****************************************************************************/
void MHSI_CC_Collection_Initialise(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_Initialise");
    MHSI_LOG_FN_ENTRY();

    /* Initialise File Stack */
    MHSI_StackInitialise(&g_free_mhsi_file_collection_info);

    MHSI_CC_Collection_Reset();

    MHSI_ListInitialise(&(f_mhsi_current_file_list_info.mhsi_file_list));
    MHSI_ListInitialise(&(f_mhsi_updates_file_list_info.mhsi_file_list));
    MHSI_ListInitialise(&(f_mhsi_updates_during_updates_file_info.mhsi_file_list));
    MHSI_ListInitialise(&(f_mhsi_cc_delete_file_list_info.mhsi_file_list));

    /* Reset Directory.db File List */
    MHSI_CC_ResetDirectoryFile();

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_Terminate
 *****************************************************************************/
 /*!
 *  \brief         This interface will reset the file stack and initialise the
 *                 file list with default values
 *
 *  \pre           MHSI is initialised and Ready.
 *
 *  \post          MHSI CC collection terminated
 *****************************************************************************/
void MHSI_CC_Collection_Terminate(void)
{

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_Terminate");
    MHSI_LOG_FN_ENTRY();

    /* Reset File Stack */
    g_free_mhsi_file_collection_info.Push = NULL;
    g_free_mhsi_file_collection_info.Pop = NULL;
    g_free_mhsi_file_collection_info.top = NULL;
    g_free_mhsi_file_collection_info.item_count = 0U;

    MHSI_CC_Collection_Reset();

    if(NULL != f_mhsi_current_file_list_info.partitions_list.partition_mem_info)
    {
        MHSI_MemFree(f_mhsi_current_file_list_info.partitions_list.partition_mem_info);
        f_mhsi_current_file_list_info.partitions_list.partition_mem_info = NULL;
        f_mhsi_current_file_list_info.partitions_list.num_partitions = 0U;
    }

    if(NULL != f_mhsi_updates_file_list_info.partitions_list.partition_mem_info)
    {
        MHSI_MemFree(f_mhsi_updates_file_list_info.partitions_list.partition_mem_info);
        f_mhsi_updates_file_list_info.partitions_list.partition_mem_info = NULL;
        f_mhsi_updates_file_list_info.partitions_list.num_partitions = 0U;
    }

    if(NULL != f_mhsi_updates_during_updates_file_info.partitions_list.partition_mem_info)
    {
        MHSI_MemFree(f_mhsi_updates_during_updates_file_info.partitions_list.partition_mem_info);
        f_mhsi_updates_during_updates_file_info.partitions_list.partition_mem_info = NULL;
        f_mhsi_updates_during_updates_file_info.partitions_list.num_partitions = 0U;
    }


    /* Reset Directory.db File List */
    MHSI_CC_ResetDirectoryFile();

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_InvalidateList
 *****************************************************************************/
 /*!
 *  \brief         This function will invalidate the list by re-initialising the
 *                 file list with default values
 *
 *  \param[in]     mhsi_list_info - list to be invalidated
 *  \param[in]     push_list_to_free_list - if true, the list nodes from the list
 *                 will be removed and pushed back to stack
 *
 *  \pre           MHSI is initialised and Ready.
 *
 *  \post          file structure is initialised to default values
*****************************************************************************/
static void MHSI_CC_Collection_InvalidateList(
                                            MHSI_LIST_INFO *mhsi_list,
                                            bool            push_list_to_free_list)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_InvalidateList");
    MHSI_LOG_FN_ENTRY();

    /*
     * Assign the first index value to NULL, as this is character array. Memset
     * is not required here as assigning NULL itself does not give anything
     * even if tried to retrieve.
     */
    mhsi_list->preferred_language[0] = '\0';

    mhsi_list->current_date_time            = 0U;

    mhsi_list->partitions_list.num_partitions = 0U;
    if(NULL != mhsi_list->partitions_list.partition_mem_info)
    {
        MHSI_MemFree(mhsi_list->partitions_list.partition_mem_info);
        mhsi_list->partitions_list.partition_mem_info = NULL;
    }

    mhsi_list->dependent_notifications.num_notifications = 0U;
    mhsi_list->dependent_notifications.notification_mask = 0U;
    mhsi_list->dependent_notifications.segment_available = false;

    /* Set loading status not started */
    mhsi_list->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;

    if(push_list_to_free_list)
    {
        MHSI_CC_Collection_PushFileToFreeList(&(mhsi_list->mhsi_file_list));
    }

    MHSI_ListInitialise(&(mhsi_list->mhsi_file_list));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_StartCollection
 *****************************************************************************/
 /*!
 *  \brief         This interface will start the MHSI collection
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           MHSI is initialised and Ready
 *
 *  \post          File collection will be  initiated if not started already
 *                 or will resume from the point it was stopped
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_StartCollection(void)
{
    MHSI_INT_STATUS            status       = MHSI_INT_STATUS_NOT_OK;
    MHSI_CFG_INFO              source_cfg_info;
    MHSI_CONFIG_STORAGE_INFO   storage_cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_StartCollection");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("current list loading status 0x%X",f_mhsi_current_file_list_info.loading_status));

    /*
      * First time collection - if the current list loading not yet started ,
      * acquire directory db
      */
    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);

    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

    if(MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED == f_mhsi_current_file_list_info.loading_status)
    {
        status = MHSI_CC_AcquireDirectoryDbFile(source_cfg_info.source_type, storage_cfg_info.file_system, false);
        f_mhsi_current_file_list_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB;
    }
    else
    {
        /* ULive01465718 - SI Loss when there is multiple sections of AC.
               *  On Bharti LAB HE, where they have MARATHI SI , we are getting 2 sections for AC. In this case, if directory.DB is acquired before
               *  acquiring all the sections of AC, directory.DB acquisition will fail because of AC acquisition is not completed.
               *  To resolve this, whenever AC is acquired we will check whether directory. DB needs to be acquired or not, if not it has to be acquired.
               */
        if(MHSI_CC_IsDirectoryToBeCollected())
        {
            /*
                     * if for any reason directory db acquisition fails,
                     * then it has to be retried as soon as source state
                     * moves to running
                     */
            status = MHSI_CC_AcquireDirectoryDbFile(source_cfg_info.source_type,
                                           storage_cfg_info.file_system,
                                           false);
        }
        /*
              * if the current list loading was ongoing and if Application
              * Container version changed then resume the file acquisition form where
              * it had suspended
              */
        status = MHSI_CC_fileloader_ResumeFileAcquisition();
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_StopCollection
 *****************************************************************************/
 /*!
 *  \brief         This function will be triggered by MW when the MHSI data has to
 *                 be removed.
 *                 This function will stop the file acquisition if already in progress
 *                 and also delete the already collected files and push the nodes to the
 *                 free list.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           MHSI is initialised and Ready and is in Running state.
 *                 Files can be either Collected/Scheduled state
 *
 *  \post          Files will be deleted and MHSI will be stopped
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_StopCollection(void)
{
    MHSI_LIST_INFO*            file_list_to_stop = NULL;
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_NOT_OK;
    bool                       is_source_stopped = true;
    MHSI_CONFIG_STORAGE_INFO   storage_cfg_info;
    uint32_t                   ii;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_StopCollection");
    MHSI_LOG_FN_ENTRY();

    /*
    * This lock is added to avoid decompression failure / memory underflow problems
    * during language change. SO, that if a file is requested by QC then CC will
    * wait the operaiton to be completed.
    */
    if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Locking the File Acces Mutex"));
    }

    /* check which list is using file loader and stop the appropriate list */
    if(MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES == f_mhsi_current_file_list_info.loading_status)
    {
        file_list_to_stop = &f_mhsi_current_file_list_info;
        MHSI_CC_Collection_StopList(file_list_to_stop,
                                    is_source_stopped);
    }

    if( MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES == f_mhsi_updates_file_list_info.loading_status)
    {
        file_list_to_stop = &f_mhsi_updates_file_list_info;
        MHSI_CC_Collection_StopList(file_list_to_stop,
                                    is_source_stopped);
    }

    if(MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES == f_mhsi_updates_during_updates_file_info.loading_status)
    {
        file_list_to_stop = &f_mhsi_updates_during_updates_file_info;
        MHSI_CC_Collection_StopList(file_list_to_stop,
                                    is_source_stopped);
    }

    if(NULL == file_list_to_stop)
    {
        MHSI_LOG_INFO3(("No List is being loaded by file loader"));
    }

    f_mhsi_current_file_list_info.loading_status =
                                MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;

    strncpy(f_mhsi_current_file_list_info.db_language_list, "", MHSI_MAX_LANG_BYTES);

    MHSI_CC_SetPrefLanguage("");

    /* Cancel Directory Db Acquisition */
    status = MHSI_CC_CancelDirectoryDbFileAcquisition(is_source_stopped);

    status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_updates_file_list_info,
                                                    MHSI_INT_FILE_TYPE_ALL);

    MHSI_CC_Collection_PushFileToFreeList(&f_mhsi_updates_file_list_info.mhsi_file_list);

    f_mhsi_updates_file_list_info.loading_status =
                            MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;

    status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_updates_during_updates_file_info,
                                                     MHSI_INT_FILE_TYPE_ALL);
    MHSI_CC_Collection_PushFileToFreeList(
                                    &(f_mhsi_updates_during_updates_file_info.mhsi_file_list));

    f_mhsi_updates_during_updates_file_info.loading_status =
                            MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;

    /* Clear the updation information */
    if(f_mhsi_cc_updates_handler.sequence_index != MHSI_CC_UPDATION_STATE_INITIAL)
    {
        f_mhsi_cc_updates_handler.current_list = NULL;
        f_mhsi_cc_updates_handler.updation_list = NULL;
        f_mhsi_cc_updates_handler.sequence_index = MHSI_CC_UPDATION_STATE_INITIAL;
        f_mhsi_cc_updates_handler.partial_update_sub_sequence_index =
                                                    MHSI_CC_UPDATION_STATE_INITIAL;
    }

    /* Delete the current directory database file */
    if(f_collected_directory_db_storage_name[0] != '\0')
    {
        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

        status =
            MHSI_CC_FM_DeleteFile(
                storage_cfg_info.file_system,
                f_collected_directory_db_storage_name);

    }

    /* Only current list can be locked by QC so stop qc access */
    MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_STOPPING_QC_ACCESS);

    MHSI_CC_Collection_FU_MarkAllCollectedFilesAsLockNotPossibleForQC(&f_mhsi_current_file_list_info);

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    MHSI_QC_CloseAllDB();
#else
    /*
       * Assign the first index value to zero, as this is character array.
       * Memset  is not required here as assigning zero itself does not give anything even if tried to retrieve.
       */
    f_collected_directory_db_storage_name[0] = '\0';

    /* Release all the files locked by QC */
    status = MHSI_QC_IFToCC_ReleaseFiles(
                                                MHSI_QC_IFTOCC_RELEASE_ALL_FILES,
                                                NULL);

    MHSI_LOG_INFO1(("Release file status 0x%X", status));

    if(MHSI_INT_STATUS_ASYNC == status)
    {
        /* Wait for QC to release the files */
        MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP);
        status = MHSI_CC_Collection_IsAnyFileLockedByQC(&f_mhsi_current_file_list_info,
                                                        MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE,
                                                        MHSI_INT_FILE_TYPE_ALL);
    }

    if (MHSI_INT_STATUS_OK == status)
    {
        MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_STOPPED);

        status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_current_file_list_info,
                                                          MHSI_INT_FILE_TYPE_ALL);

        /* Call the below sequence to reset the Storages */
        for(ii = 0U;
            ii < f_mhsi_current_file_list_info.partitions_list.num_partitions;
            ii++)
        {
            MHSI_CC_PARTITION_SetClearOnAvailable(ii);
        }

        MHSI_CC_Collection_InvalidateList(&f_mhsi_current_file_list_info,
                                          true);

        MHSI_CC_UpdateMWState();
    }
    else
    {
        MHSI_LOG_ERROR(("QC Release all files failed status %d", status));
    }

    if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("UnLocking the File Acces Mutex"));
    }

    MHSI_LOG_FN_EXIT(status);
#endif
    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FileCollectionCallback
 *****************************************************************************/
 /*!
 *  \brief         This callback will be initiated when a file is collected
 *                 Current List : If the strategy is "always keep decompressed",
 *                                decompress the same and delete the compressed
 *                                file. Otherwise retain the file as compressed
 *                                Notify QC that the file is acquired.
 *                                Notify the registered listener
 *                 Update :       Partial Update: Once all the related segments are
 *                                collected , check
 *                              1. if by deleting the same segments(to be replaced) from the
 *                                 acquired, check current list ,will gain enough
 *                                 memory to replace the decompressed segments from the updation list
 *                                 to the current list, then delete the segment from the current list
 *                                 and move the segment from the updation list to the current list
 *                                 if the file from the current ist is not locked by QC.
 *                                 If the current list file is locked by QC, request for releasing the
 *                                 same and move the segment from the updation list to current once released.
 *                              2. if by deleting the same segments(to be replaced) from the current list
 *                                 will not gain enough memory to replace the decompressed segments from the
 *                                 updation list, then check if some files from the current list
 *                                 can be deleted to gain the meory for the replacement
 *
 *  \param[in]     mhsi_list_info - list details from which file is acquired
 *  \param[in]     file_collection_ptr - file details of the acquired file
 *
 *  \pre           MHSI file collection is started and file is collected
 *
 *  \post          file collection status is notified to QC
 *                 In case of update, the next sequence will be decided
 *****************************************************************************/
static void MHSI_CC_Collection_FileCollectionCallback(
                    const MHSI_LIST_INFO*       mhsi_list_info,
                    MHSI_CC_FL_FILE_INFO* file_collection_ptr)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;
    char  decompressed_file_name[MHSI_MAX_FILE_NAME_LENGTH]={0};
    bool  is_decompress_file = true;
    bool  is_storage_file = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FileCollectionCallback");
    MHSI_LOG_FN_ENTRY();

    if(file_collection_ptr!= NULL)
    {
        MHSI_LOG_INFO1(("File %s collected",file_collection_ptr->cmp_storage_filename));

        partition_mem_info =
            &(mhsi_list_info->partitions_list.partition_mem_info[file_collection_ptr->temp_storage_partition_indx]);

        if(MHSI_IS_STATUS_SET(file_collection_ptr->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTED))
        {
            MHSI_LOG_INFO1(("Collection success"));
            if(!(MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                            MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
            {
                MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                               MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_COMPRESSED);
            }
            /* Notify file collection status only if it is current list */
            if(mhsi_list_info == &f_mhsi_current_file_list_info)
            {
                if(MHSI_IS_STATUS_SET(file_collection_ptr->file_decmp_strategy,
                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                {
                    /*If the file is transmitted by the headend as compressed, then
                    * get the decompressed filename, decompress the file and delete the
                    * compressed file.
                    * If it is not compressed then there is no need to decompress
                    */
                    MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);

                    status = MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy(file_collection_ptr);

                    if(MHSI_INT_STATUS_OK != status)
                    {
                        MHSI_LOG_ERROR(("Decompression failed for %s",file_collection_ptr->filename));
                    }
                    else
                    {

                       /* Even for files that are not compressed when transmitted, we treat the file size same
                        * as the decompressed size. Therefore the adding of decompressed size to storage memory below
                        * is done for both 1. compressed file that are now decompressed and 2. file which are not
                        * compressed when transmitted
                        */
                        partition_mem_info->file_storage_memory_used += file_collection_ptr->decompressed_size;

                        MHSI_SET_STATUS(file_collection_ptr->file_decmp_strategy,
                                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);
                        MHSI_LOG_MIL(("Decompression successful for File: %s, decmp_size:%u, total partition mem used: %u",
                                       file_collection_ptr->filename,
                                       file_collection_ptr->decompressed_size,
                                       partition_mem_info->file_storage_memory_used));
                    }
                }
                else
                {
                    /* Once the file is collected, the compressed
                     * size needs to be added to the File Storage Memory Used if
                     * the file startegy is to "Keep Compressed"
                     */
                    partition_mem_info->file_storage_memory_used += file_collection_ptr->compressed_size;
                }

                if(MHSI_INT_STATUS_OK == status)
                {
                    MHSI_CC_UpdateFileStatusToClients(file_collection_ptr, MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);
                }
                else
                {
                    /* get the decompressed file name  */
                    status = MHSI_GetFileName(
                                 file_collection_ptr->cmp_storage_filename,
                                 file_collection_ptr->temp_storage_partition_indx,
                                 decompressed_file_name,
                                 is_decompress_file,
                                 is_storage_file);

                    MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE, decompressed_file_name);
                }
            }
            else if(mhsi_list_info == &f_mhsi_updates_file_list_info)
            {
                MHSI_LOG_INFO1(("File acquired for update list: %s", file_collection_ptr->filename));
                /* Once the updated file is collected, the compressed
                 * size needs to be added to the File Storage Memory Used
                 */
                partition_mem_info->file_storage_memory_used += file_collection_ptr->compressed_size;

                /* for Partial Update: Once all the related segments are acquired, check
                 * 1. if by deleting the same segments(to be replaced) from the current list ,
                 *     will gain enough memory to replace the decompressed segments from the
                 *    updation list to the current list, then delete the segment from the current list
                 *    and move the segment from the updation list to the current list
                 *    if the file from the current ist is not locked by QC.
                 *    If the current list file is locked by QC, request for releasing the
                 *     same and move the segment from the updation list to current once released.
                 * 2. if by deleting the same segments(to be replaced) from the current list
                 *    will not gain enough memory to replace the decompressed segments from the
                 *    updation list, then check if some files from the current list
                 *    can be deleted to gain the meory for the replacement
                 */
                if(MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                    f_mhsi_cc_updates_handler.updation_type)
                {
                    if(f_mhsi_cc_updates_handler.sequence_index ==
                                        MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST)
                    {
                        MHSI_LOG_MIL(("Updated File collected (PU) %s status 0x%X 0x%X",
                                        file_collection_ptr->cmp_storage_filename,
                                        file_collection_ptr->file_collection_status,
                                        &file_collection_ptr->file_collection_status));

                        /* check if the related segments for the file collected, are
                         * already collected or not
                         */
                        status = MHSI_CC_Collection_PU_DecideFilesToBeUpdatedToCurrentList(
                                                f_mhsi_cc_updates_handler.current_list,
                                                f_mhsi_cc_updates_handler.updation_list,
                                                file_collection_ptr);

                        if(status == MHSI_INT_STATUS_OK)
                        {
                            MHSI_LOG_INFO1(("PU Go For Replace"));
                            status = MHSI_CC_Collection_PU_ReplaceUpdatedFilesToCurrentList(
                                                f_mhsi_cc_updates_handler.current_list,
                                                f_mhsi_cc_updates_handler.updation_list);
                        }
                        else if(status == MHSI_INT_STATUS_CURRENT_FILE_LIST_ACQUISITION_NOT_STOPPED)
                        {
                            MHSI_LOG_INFO3(("File Replacement not possible As Current List "
                                            "acquisition has not stopped"));
                        }
                        else
                        {
                            /* Entire segment not yet updated so no action till completed */
                        }
                    }
                }
            }
            else
            {
                /* To avoid Misra warning (Rule 14.10) */
            }
        }
        else if(MHSI_IS_STATUS_SET(file_collection_ptr->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTION_FAILED))
        {
            if(mhsi_list_info == &f_mhsi_current_file_list_info)
            {
                /* Inform the Listener the file collection status as failed only for the current list */
                MHSI_CC_Collection_ScheduleUpdateToListener(
                                  file_collection_ptr,
                                  MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT,
                                  NULL);
            }
        }
        else
        {
            /* Entire segment not yet updated so no action till completed */
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_DecideFileCollectionCalback
 *****************************************************************************/
 /*!
 *  \brief         This function returns the appropriate file collection calback
 *                     collection
 *
 *  \param[in]     None
 *
 *  \return        Returns the file collection calback based on the
 *                     configuration set
 *
 *****************************************************************************/
static void MHSI_CC_Collection_DecideFileCollectionCalback(const MHSI_LIST_INFO* mhsi_list_info,
                                                           MHSI_CC_FL_FILE_INFO* file_collection_ptr)
{
    MHSI_CC_FILE_LOADER_FILE_COLLECTION_CALLBACK file_coll_callback = NULL;
    MHSI_CFG_ALL_INFO*                           information;

    file_collection_ptr = file_collection_ptr;

    MHSI_CFG_RetrieveAllInfo(&information);

    if(information->is_multiple_memory)
    {
        file_coll_callback = MHSI_CC_Collection_MM_FileCollectionCallback;
    }
    else
    {
        file_coll_callback = MHSI_CC_Collection_FileCollectionCallback;
    }

    file_coll_callback(mhsi_list_info,
                       file_collection_ptr);

    return ;
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FileLoaderStateChangeCallback
 *****************************************************************************/
 /*!
 *  \brief         This callback will be initiated when the file loader state is
 *                 updated
 *
 *  \param[in]     mhsi_list_info - list details for which the file loader state
 *                                  has changed
 *  \param[in]     file_loader_state - changed file loader state
 *
 *  \pre           MHSI is initialised and Ready
 *
 *  \post          Depending on the file loader state, appropriate actions
 *                 will be taken care by Collection Module
 *****************************************************************************/
static void MHSI_CC_Collection_FileLoaderStateChangeCallback(
                            MHSI_LIST_INFO* mhsi_list_info,
                            MHSI_CC_FILE_LOADER_COLLECTION_STATE file_loader_state)
{
    MHSI_CC_FILE_LOADER_STATE_CHANGED_PL payload;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FileLoaderStateChangeCallback");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Updated File Loader State: 0x%X", file_loader_state));

    payload.mhsi_list_info = mhsi_list_info;
    payload.file_loader_state = file_loader_state;

    /* Post the event to MHSI Task */
    (void)MHSI_PostEventToMhsiTask(
                        MHSI_CC_EV_FILE_LOADER_STATE_CHANGED,
                        &payload,
                        (uint32_t)sizeof(payload));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FileLoaderStateUpdated
 *****************************************************************************/
 /*!
 *  \brief         This function will be called whenever there is a change in the
 *                 file loader state
 *
 *  \param[in]     event_payload -  Payload has the list details for which the
 *                                  file loader state has changed along withe
 *                                  changed file loader state
 *
 *  \pre           MHSI is initialised and Ready
 *
 *  \post          Collection module updates its current list status accordingly
 *                 In case of updates, the next sequence is decided
 *****************************************************************************/
void MHSI_CC_Collection_FileLoaderStateUpdated(void *event_payload)
{
    MHSI_CC_FILE_LOADER_STATE_CHANGED_PL *payload =
                            (MHSI_CC_FILE_LOADER_STATE_CHANGED_PL *)event_payload;
    MHSI_LIST_INFO*                       mhsi_list_info;
    MHSI_INT_STATUS                       status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CFG_INFO                         source_cfg_info;
    MHSI_CONFIG_STORAGE_INFO              storage_cfg_info;
    bool                                  call_updation_handler = false;
    MHSI_CC_INT_STATE                     mhsi_current_int_state;
    uint32_t                              ii;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FileLoaderStateUpdated");
    MHSI_LOG_FN_ENTRY();

    mhsi_list_info = payload->mhsi_list_info;

    MHSI_LOG_MIL(("Updates handler sequence_index %u, file loader state: %u",
                    f_mhsi_cc_updates_handler.sequence_index,
                    payload->file_loader_state));

    if((f_mhsi_cc_updates_handler.sequence_index != MHSI_CC_UPDATION_STATE_INITIAL) &&
     (f_mhsi_cc_updates_handler.sequence_index != MHSI_CC_UPDATION_STATE_COMPLETE))
    {
        /* File Loader state comes here only during Update collection */
        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                                   &storage_cfg_info);
        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);

        /* File loader state updated during Updates */
        MHSI_LOG_INFO2(("file_loader_state %u",payload->file_loader_state));

        /* File loader state changed during updation */
        switch(payload->file_loader_state)
        {
            case MHSI_CC_FILE_LOADER_COLLECTION_STATE_COMPLETED:
            {
                if(f_mhsi_cc_updates_handler.sequence_index ==
                                MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST)
                {
                    if(f_mhsi_cc_updates_handler.updation_list == mhsi_list_info)
                    {
                        mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED;

                        if(f_mhsi_cc_updates_handler.updation_type ==
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                        {
                            /* Full Update */
                            /*
                             * 1. If atleast minimum depth files were acquired, then
                             *    MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS -
                             *    Stop the current list, mark the update list as
                             *    current list and go for the scheduling for the current list.
                             * 2. If the minimum depth files are not yet acquired,
                             *     MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
                             *    try again with the free memory for the remaining
                             *    min depth files
                             */
                            if(f_mhsi_cc_updates_handler.replace_current_list)
                            {
                                f_mhsi_cc_updates_handler.sequence_index =
                                                MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS;
                            }
                            else
                            {
                                f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                            }
                            call_updation_handler = true;
                        }
                        else
                        {
                            /* Partial Update */
                            /*
                             * If no Subsequence is active, which means that all the files
                             * set for acquiring are acquired and replaced to the current list;
                             * So check if there are any updated files in the Updation list
                             * to be acquired
                             * If the subsequence is active, the file loader complete status will be taken care of
                             * once the files are replcaed,
                             */
                            MHSI_LOG_INFO3(("f_mhsi_cc_updates_handler.partial_update_sub_sequence_index %u",
                                            f_mhsi_cc_updates_handler.partial_update_sub_sequence_index));

                            if(f_mhsi_cc_updates_handler.partial_update_sub_sequence_index ==
                                    MHSI_CC_UPDATION_STATE_INITIAL)
                            {
                                /* The file collected status is updated in the current list */
                                MHSI_CC_Collection_PU_UpdateCollectionStatusToCurrentList(mhsi_list_info);

                                status = MHSI_CC_Collection_PU_CheckIfUpdateListCollectionCompleted(
                                                f_mhsi_cc_updates_handler.updation_list);

                                /*
                                 * 1. If all the updated files are collected, then
                                 *    MHSI_CC_UPDATION_STATE_COMPLETE -
                                 *    Delete the updation List
                                 *    Mark the Partial Update as Completed
                                 * 2. If some of the updated files are yet to be acquired,
                                 *    MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
                                 *    try again with the free memory for the remaining
                                 *    updated files
                                 */
                                if(MHSI_INT_STATUS_OK == status)
                                {
                                    f_mhsi_cc_updates_handler.sequence_index =
                                                            MHSI_CC_UPDATION_STATE_COMPLETE;
                                }
                                else
                                {
                                    f_mhsi_cc_updates_handler.sequence_index =
                                            MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                                }
                                call_updation_handler = true;
                            }
                        }
                    }
                    else
                    {
                        MHSI_LOG_ERROR(("Invalid Move"));
                    }
                }
                else
                {
                    MHSI_LOG_ERROR(("Invalid Move"));
                }
            }
            break;

            case MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED:
            {
                if(f_mhsi_cc_updates_handler.sequence_index ==
                                MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING)
                {
                    if(f_mhsi_cc_updates_handler.current_list == mhsi_list_info)
                    {
                        MHSI_LOG_MIL(("Cur List Loading Stopped for Updation, type: updates 0x%X updates_over_updates 0x%X",
                            f_mhsi_cc_updates_handler.updation_type,
                            f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates));

                        if(
                            (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type) &&
                            ((MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates) ||
                            (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)))
                        {
                            /* Update               : FULL Update
                             * Update_during_updates: Full/ Partial Udate
                             * --> 1. delete updation list and make updates_during_updates_list
                             *        as updation list
                             *     2.Start Full Update from the beginning
                             *     3. Enable directory.db monitoring
                             */
                            MHSI_LOG_INFO1(("Delete Updation List and Mark Updates_over_updates "
                                "list as new updation list"));

                            MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list);

                            MHSI_LOG_INFO1(("Start Full Schedule Update"));

                            /* Even if the new updation type is PARTIAL,
                             * consider it as FULL update because previous full update
                             * was not started
                             */
                            f_mhsi_cc_updates_handler.updation_type =
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;

                            call_updation_handler = true;

                            MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));
                            /* Enable the directory.db monitoring */
                            status = MHSI_CC_AcquireDirectoryDbFile(
                                                    source_cfg_info.source_type,
                                                    storage_cfg_info.file_system,
                                                    f_mhsi_cc_updates_handler.is_user_lang_change);
                        }
                        else if(
                                (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type) &&
                                ((MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates) ||
                                (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)))
                        {
                            /* Update               : Partial Update
                             * Update_during_updates: Full/ Partial Udate
                             * --> 1. delete updation list and make updates_during_updates_list
                             *        as updation list
                             *     2. If Update_during_updates is Full Update, start
                             *        Full update from beginning otherwise start
                             *        Partial update from the beginning
                             *     3. Enable directory.db monitoring
                             */
                            MHSI_LOG_INFO1(("Delete Updation List and Mark Updates_over_updates "
                                "list as new updation list"));

                            MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list);

                            if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                            {
                                MHSI_LOG_INFO1(("Start Full Schedule Update"));
                                f_mhsi_cc_updates_handler.updation_type =
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;
                            }
                            else
                            {
                                MHSI_LOG_INFO1(("Start Partial Update"));
                                f_mhsi_cc_updates_handler.updation_type =
                                            MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE;
                            }

                            call_updation_handler = true;
                            MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                            /* Enable the directory.db monitoring */
                            status = MHSI_CC_AcquireDirectoryDbFile(
                                                    source_cfg_info.source_type,
                                                    storage_cfg_info.file_system,
                                                    f_mhsi_cc_updates_handler.is_user_lang_change);
                        }
                        else
                        {
                            /* Full Update - Once all the file collection from the current
                             * list is stoppped, the  collection of the updated files will be
                             * initiated
                             *
                             * Partial Update - If the memory is not enough to collect
                             * atleast one segment, the file collection from the current
                             * list is stopped to gain the memory
                             */

                            mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED;
                            f_mhsi_cc_updates_handler.sequence_index = MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                            call_updation_handler = true;
                        }
                    }
                    else
                    {
                        MHSI_LOG_ERROR(("Invalid Move"));
                    }
                }
                else if(f_mhsi_cc_updates_handler.sequence_index ==
                                MHSI_CC_UPDATION_STATE_STOP_UPDATION_LIST_LOADING)
                {
                    if(f_mhsi_cc_updates_handler.updation_list == mhsi_list_info)
                    {
                        MHSI_LOG_INFO1(("Updation List Loading Stopped for Updates During Updates"));

                        if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type)
                        {
                            if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                            {
                                MHSI_LOG_INFO1(("Delete all the collected files in the updation list"));

                                /* Delete all the collected files in the updation list */
                                status = MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                                    f_mhsi_cc_updates_handler.updation_list,
                                                    MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE);

                                MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list);

                                MHSI_LOG_INFO1(("Start Full Schedule Update"));

                                f_mhsi_cc_updates_handler.updation_type =
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;

                                call_updation_handler = true;
                            }
                            else if(MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                            {
                                MHSI_LOG_INFO1(("Merge List and Start Full Schedule Update"));

                                /* Even though the new update is Partial, consider the
                                 * same as Full Update as the previous Full Update was
                                 * not completed
                                 */
                                MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                            f_mhsi_cc_updates_handler.updation_list,
                                            f_mhsi_cc_updates_handler.updates_during_updates_list,
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE);

                                call_updation_handler = true;
                            }
                            else
                            {
                                /* file loader stopped due to partition un-available. */
                                /* notify finished for all unavailable partitions */
                                MHSI_CC_PARTITION_DynamicPartitionsFinished(true);

                                f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST;
                                call_updation_handler = true;
                            }
                            MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                            /* Enable the directory.db monitoring */
                            status = MHSI_CC_AcquireDirectoryDbFile(
                                                            source_cfg_info.source_type,
                                                            storage_cfg_info.file_system,
                                                            f_mhsi_cc_updates_handler.is_user_lang_change);
                        }
                        else
                        {
                            if(MHSI_CC_UPDATION_STATE_INITIAL ==
                                        f_mhsi_cc_updates_handler.partial_update_sub_sequence_index)
                            {
                                if(
                                    (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates) ||
                                    (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates))
                                {
                                    MHSI_LOG_INFO1(("Delete the collected and un-replaced files "
                                        "from the updation list"));

                                    /* Delete all the collected and not replaced files
                                     * in the updation list
                                     */
                                    status = MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                                    f_mhsi_cc_updates_handler.updation_list,
                                                    f_mhsi_cc_updates_handler.updation_type);
                                    if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                                    {
                                        MHSI_LOG_INFO1(("Delete updation list"));

                                        MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list);

                                        MHSI_LOG_INFO1(("Start the Full Schedule update "));

                                        /* Start the full updation sequence */
                                        f_mhsi_cc_updates_handler.updation_type =
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;

                                        call_updation_handler = true;
                                    }
                                    else
                                    {

                                        MHSI_LOG_INFO1(("Merge List and Start Partial Schedule Update"));

                                        MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list,
                                                MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE);

                                        MHSI_LOG_INFO1(("Merge updation list with the new updation list"));

                                        call_updation_handler = true;
                                    }

                                    MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                                    /* Enable the directory.db monitoring */
                                    status = MHSI_CC_AcquireDirectoryDbFile(
                                                                    source_cfg_info.source_type,
                                                                    storage_cfg_info.file_system,
                                                                    f_mhsi_cc_updates_handler.is_user_lang_change);
                                }
                            }
                        }
                    }
                    else
                    {
                        MHSI_LOG_ERROR(("Invalid Move"));
                    }
                }
                else if(f_mhsi_cc_updates_handler.sequence_index ==
                                MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST)
                {
                    /* all files acquisition stopped due to partition not available. */

                    mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED;

                    /*
                    * if FU: go to replace list required
                    * if PU: go to replace only if sub-sequence is not in progress
                    */
                    if(f_mhsi_cc_updates_handler.partial_update_sub_sequence_index ==
                          MHSI_CC_UPDATION_STATE_INITIAL)
                    {
                        f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DECIDE_IF_REPLACE_LIST_REQUIRED;
                        call_updation_handler = true;
                    }
                }
                else
                {
                    MHSI_LOG_ERROR(("Invalid Move"));
                }
            }
            break;

            case MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED_DUE_TO_UPDATE:
            {
                if(
                    (f_mhsi_cc_updates_handler.updation_type ==
                                MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE) &&
                     (f_mhsi_cc_updates_handler.sequence_index ==
                                MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST))
                {
                    /*
                     * Current list file collection stopped by fileLoader to handle
                     * the new update file collection
                     */
                    if(f_mhsi_cc_updates_handler.current_list == mhsi_list_info)
                    {
                        MHSI_LOG_INFO3(("File loader Stopped for current list due to update"));
                        mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED;
                    }

                    MHSI_LOG_INFO3(("Files to be replaced on Current list stopped"));

                    status = MHSI_CC_Collection_PU_ReplaceUpdatedFilesToCurrentList(
                                                f_mhsi_cc_updates_handler.current_list,
                                                f_mhsi_cc_updates_handler.updation_list);
                }
                else
                {
                    MHSI_LOG_ERROR(("Invalid Move"));
                }
            }
            break;

            default:
            {
                MHSI_LOG_INFO3(("File Loader State 0x%X not handled", payload->file_loader_state));
            }
            break;
        }

        if(call_updation_handler)
        {
            (void)MHSI_CC_Collection_HandleUpdationSequences();
        }
    }
    else
    {
        /* File Loader state comes here only during first time collection */
        switch(payload->file_loader_state)
        {
            case MHSI_CC_FILE_LOADER_COLLECTION_STATE_STARTED:
            {
                mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES;
            }
            break;

            case MHSI_CC_FILE_LOADER_COLLECTION_STATE_COMPLETED:
            {
                mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED;
#ifdef TEST_CODE

                BFS_PrintAllBFSFilesInfo();
#endif

                MHSI_LOG_INFO1(("Mem Cfg for Current List After Updation:"));

                MHSI_CC_Collection_MM_PrintListMemoryStatus(mhsi_list_info);

                (void)MHSI_CC_Collection_MM_CheckListAndScheduleFiles(mhsi_list_info);

                if(MHSI_CC_LIST_COLLECTION_STATE_COMPLETE == mhsi_list_info->file_list_collection_state)
                {
                    /* All files have been collected, so dynamic partitions can now be released */
                    MHSI_CC_PARTITION_DynamicPartitionsFinished(false);

                    /*
                     * The max compressed segment size should have been locked by
                     * First time collection inorder to utilize that for decompressing
                     * the last segment. This can be unlocked now as the collection
                     * is completed:  Now, the entire additional memory is available
                     * for QC to get files
                     */
                    for(ii = 0U; ii < mhsi_list_info->partitions_list.num_partitions; ii++)
                    {
                        mhsi_list_info->partitions_list.partition_mem_info[ii].memory_taken_from_additional = 0U;
                    }
                }
                MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate(MHSI_INT_FILE_LIST_STATUS_COMPLETED);
            }
            break;

            case MHSI_CC_FILE_LOADER_COLLECTION_STATE_FAILED:
            {
                /*
                 * On failure there is no need to assign any status, because file
                 * loader will continue to acquire files.
                 * But Just assign the status and revert it to loading files for
                 * understanding which does not cause any problem. and it is
                 * easy for collection to understand wat is the schedule status
                 * and what to inform to the client.
                 */
                MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate(MHSI_INT_FILE_LIST_STATUS_FAILED);
            }
            break;

            case MHSI_CC_FILE_LOADER_COLLECTION_STATE_STOPPED:
            {
                /* Notify any registered listeners that dynamic partition usage has been stopped */
                MHSI_CC_PARTITION_DynamicPartitionsFinished(true);

                 mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED;

                MHSI_CC_GetInternalState(&mhsi_current_int_state);
                if(mhsi_current_int_state == MHSI_CC_INT_STATE_RUNNING)
                {
                    /*
                     * File loading has been stopped for the current list due to a partition
                     * becoming unavailable, but file acquisition is still active. Check whether
                     * there are any files which can still be acquired into other partitions.
                     */
                    (void)MHSI_CC_Collection_MM_CheckListAndScheduleFiles(mhsi_list_info);
                }
                else
                {
                    /*
                     * The max compressed segment size should have been locked by
                     * First time collection inorder to utilize that for decompressing
                     * the last segment. This should be unlocked here as the 1st time collection
                     * is stopped for updates or MHSI itself is stopped
                     * If it is updates, that memory will be locked by updates for acquisition
                     */
                    for(ii = 0U; ii < mhsi_list_info->partitions_list.num_partitions; ii++)
                    {
                        mhsi_list_info->partitions_list.partition_mem_info[ii].memory_taken_from_additional = 0U;
                    }
                }
            }
            break;

            default:
            {
                MHSI_LOG_INFO3(("File Loader State 0x%X not handled", payload->file_loader_state));
            }
            break;
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_HandleFirstTimeCollection
 *****************************************************************************/
 /*!
 *  \brief         This will initiate the file collection on every bootup
 *
 *  \param[in]     mhsi_list_info - MHSI file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory.db file is acquired, parsed and the file list to
 *                 be acquired is ready
 *
 *  \post          Depending on the collection type, the files are acquired
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_HandleFirstTimeCollection(const MHSI_LIST_INFO *mhsi_list_info)
{
    MHSI_INT_STATUS               status;
    MHSI_COLLECTION_CONFIG_PARAMS collection_config_params;
    MHSI_CFG_INFO                 information;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_HandleFirstTimeCollection");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_PARTITION_RequestAllPartitions();

    f_mhsi_current_file_list_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES;
    f_mhsi_current_file_list_info.file_list_collection_state = MHSI_CC_LIST_COLLECTION_STATE_COLLECTING;

    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED, &information);

    /* File Collection type :-
     * MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES - This decides how many files
     * can be set for acquisition at one shot. This depends on the number of
     * filters available
     *
     * MHSI_COLLECTION_BASED_ON_SEGMENT - The collection is segment-wise(segments
     * having same end-time and priority) are scheduled at one shot
     */
    collection_config_params.mhsi_collection_type =
                                        MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES;

    collection_config_params.max_num_files_for_acquisition = information.max_files_to_be_acquired_at_a_time;

    collection_config_params.mhsi_cc_file_state_callbk =
                                        MHSI_CC_Collection_FileLoaderStateChangeCallback;

    collection_config_params.mhsi_cc_file_collection_state_callbk =
                                        MHSI_CC_Collection_DecideFileCollectionCalback;

    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_IMMEDIATE_RETRIAL_ACQUISITION_FLAG,
                          &information);
    collection_config_params.mhsi_immediate_acquisition_retrial = information.immediate_retrial;

    MHSI_LOG_MIL(("File Acquisition Started with collection type 0x%X num_of_files 0x%X",
                collection_config_params.mhsi_collection_type,
                collection_config_params.max_num_files_for_acquisition));

    /* Collect the files in the list */
    status = MHSI_CC_fileloader_StartFilesAcquisition(
                                                mhsi_list_info,
                                                &collection_config_params);

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/*******************************************************************************
* Function Name: MHSI_CC_UpdateNewPartitionInCurrList
*******************************************************************************/
/*!
* @brief    Update partition info from updated list info current list.
*
* @param[] curr_list
* @param[] upd_list
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
static void MHSI_CC_UpdateNewPartitionInCurrList(MHSI_LIST_INFO *curr_list,
                                                 const MHSI_LIST_INFO *upd_list)
{
    MHSI_CC_PARTITION_MEMORY_INFO *temp_mem_info = NULL;
    const MHSI_CC_PARTITION_MEMORY_INFO *temp_upd_mem_info = NULL;
    uint32_t total_curr_memory, total_upd_memory;
    uint32_t ii;
    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateNewPartitionInCurrList");
    MHSI_LOG_FN_ENTRY();

    if(upd_list->partitions_list.num_partitions > curr_list->partitions_list.num_partitions)
    {
        MHSI_LOG_INFO1(("Increase in partitions"));

        /* save the current paritition list */
        temp_mem_info = curr_list->partitions_list.partition_mem_info;

        curr_list->partitions_list.partition_mem_info = (MHSI_CC_PARTITION_MEMORY_INFO*)MHSI_MemMalloc(upd_list->partitions_list.num_partitions *
                                                                                        sizeof(MHSI_CC_PARTITION_MEMORY_INFO));

        /* copy new partition info */
        (void)memset(curr_list->partitions_list.partition_mem_info,
                     0,
                     (sizeof(MHSI_CC_PARTITION_MEMORY_INFO) * upd_list->partitions_list.num_partitions));

        memcpy(&(curr_list->partitions_list.partition_mem_info[0]),
               upd_list->partitions_list.partition_mem_info,
               (sizeof(MHSI_CC_PARTITION_MEMORY_INFO) * upd_list->partitions_list.num_partitions));

        /* restore the initial partitions info values only for older partitions */
        memcpy(&(curr_list->partitions_list.partition_mem_info[0]),
               temp_mem_info,
               (sizeof(MHSI_CC_PARTITION_MEMORY_INFO) * curr_list->partitions_list.num_partitions));


        curr_list->partitions_list.num_partitions = upd_list->partitions_list.num_partitions;

        MHSI_MemFree(temp_mem_info);
    }
    else
    {
        MHSI_LOG_INFO1(("No increase in partitions. Update existing partition variables."));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(upd_list);

        for(ii = 0U; ii < upd_list->partitions_list.num_partitions; ii++)
        {
            temp_mem_info = &curr_list->partitions_list.partition_mem_info[ii];
            temp_upd_mem_info = &upd_list->partitions_list.partition_mem_info[ii];

            total_curr_memory = temp_mem_info->additional_memory +
                                temp_mem_info->file_storage_memory_allocated +
                                temp_mem_info->reserved_memory;

            total_upd_memory = temp_upd_mem_info->additional_memory +
                               temp_upd_mem_info->file_storage_memory_allocated +
                               temp_upd_mem_info->reserved_memory;

            temp_mem_info->additional_memory += (total_upd_memory - total_curr_memory);
        }

        MHSI_LOG_INFO1(("New current list memory variables."));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(curr_list);
    }
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_DirectoryDBAcquired
 *****************************************************************************/
 /*!
 *  \brief         After directroy db is acquired, this function will post ann event
 *                 to MHSI task so that the directory.db can be processed
 *
 *  \param[in]     directory_db_storage_filename - Stored directory.db file name
 *
 *  \param[in]     retain_dir_db - use existing directory db or not
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           MHSI is in running state
 *
 *  \post         Directory.db is parsed.The list of files from the directory.db
 *                are acquired based on the configuration
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_DirectoryDBAcquired
                        (const char* directory_db_storage_filename,
                        bool retain_dir_db,
                        bool lang_changed)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
    MHSI_LIST_INFO              *mhsi_list_info = NULL;
    MHSI_CFG_INFO               source_cfg_info;
    bool                        monitor_directory_db    = true;
    bool                        assert_flag = false;
    MHSI_CONFIG_STORAGE_INFO    storage_cfg_info;
    uint32_t                    ii;
    uint32_t                    num_partitions = 0U;
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
    char *db_name = NULL;
    char old_dir_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    MHSI_INT_STATUS db_status = MHSI_INT_STATUS_NOT_OK;
    int dir_ver = 0xFFFFFFFF;
#endif

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_DirectoryDBAcquired");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_MIL(("Directory.db Acquired file name %s", directory_db_storage_filename));

#ifdef MODULE_TEST_CODE
    {
        int test_file_size;
        BFS_API_GetFileSize(directory_db_storage_filename, &test_file_size);
        MHSI_LOG_WARN(("%s File size: bfs %u",
                       directory_db_storage_filename,
                       test_file_size));
    }
#endif

    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);

    if(!retain_dir_db)
    {
        /* Delete the directory database file from the current list */
        if(f_collected_directory_db_storage_name[0] != '\0')
        {
            status = MHSI_CC_FM_DeleteFile(
                                        storage_cfg_info.file_system,
                                        f_collected_directory_db_storage_name);
        }

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)

        f_is_old_db_notified = false;

        if((db_status = GetOldDirectoryDBName(old_dir_name)) == MHSI_INT_STATUS_OK)
        {

           /*
            * Update over update case.
            * directory.db update is received - before receiving any segments for the
            * previous directory db.
            * Close the prev to prev DB now.
            */
           if(true == f_update_in_progress)
           {
             MHSI_LOG_INFO1(("Update over update..Closing previous to previous DB"));

             MHSI_QC_CloseOldDB(MHSI_STOP_REASON_DIR_DB_UPDATE);
           }

           /* Update is in progress */
           f_update_in_progress = true;
       }
       else if(((db_status = GetDirectoryVersion(f_collected_directory_db_storage_name,&dir_ver)) == MHSI_INT_STATUS_OK) &&
            (dir_ver == 0))
       {     
            /* This is required for update over update with directory 0 as previous to previous DB */
            f_update_in_progress = true;
       }
#endif

        strncpy(f_collected_directory_db_storage_name,
                directory_db_storage_filename,
                (sizeof(f_collected_directory_db_storage_name) - 1U));
        f_collected_directory_db_storage_name[MHSI_MAX_FILE_NAME_LENGTH - 1U] = 0;

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)

       strcat((char *)storage_cfg_info.path, (const char *)storage_cfg_info.dcmp_path);

       db_name = strrchr (directory_db_storage_filename, '/');

       strcat((char *)storage_cfg_info.path, (const char *)(db_name+1));

       status = MHSI_CC_FM_CopyFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,
                                     (uint8_t *)directory_db_storage_filename,
                                     (uint8_t *)storage_cfg_info.path,
                                     MHSI_CC_FILE_SIZE_NOT_AVAILABLE);

#if defined(ENABLE_EXTENDED_MHSI_SUPPORT)
       MHSI_NotifyDBStatusUpdate((db_name+1), MHSI_DB_OPEN, MHSI_DIR_DB_BASIC);
#else
       IBSI_NotifyDBStatusUpdate((db_name+1), IBSI_DB_OPEN, IBSI_DIR_DB_BASIC);
#endif
       f_is_old_db_notified = false;
#endif
    }

    if(f_mhsi_current_file_list_info.loading_status ==
                        MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB)
    {
        mhsi_list_info = &f_mhsi_current_file_list_info;
    }
    else
    {

        MHSI_LOG_INFO2(("Loading status of updation list 0x%X update_seq 0x%X",
                f_mhsi_updates_file_list_info.loading_status,
                f_mhsi_cc_updates_handler.sequence_index));

        /*
         * Directory.db acquired for First Update or
         * Directory.db acquired after previous Update completion
        */
        if(
           ((f_mhsi_updates_file_list_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED) ||
            (f_mhsi_updates_file_list_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED)) &&
            (f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_INITIAL))
        {
            /* Initialize the values to '\0' */
            mhsi_list_info = &f_mhsi_updates_file_list_info;
            MHSI_LOG_MIL(("Its an Update, loading_status: %u", f_mhsi_updates_file_list_info.loading_status));
        }
        else
        {
            MHSI_LOG_MIL(("UPDATES DURING UPDATES Loading status of updation list 0x%X, Updates during updates list 0x%X, cur seq index: %u",
                    f_mhsi_updates_file_list_info.loading_status,
                    f_mhsi_updates_during_updates_file_info.loading_status,
                    f_mhsi_cc_updates_handler.sequence_index));

            if(
                (f_mhsi_updates_during_updates_file_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED) ||
                (f_mhsi_updates_during_updates_file_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED))
            {
                mhsi_list_info = &f_mhsi_updates_during_updates_file_info;
            }
            else
            {
                /* Directory DB collection not possible when updates during updation is being hanlded */
                MHSI_LOG_FATAL(("**********************NOT EXPECTED WHEN UPDATES DURING UPDATES IN PROGRESS**********************"));
                assert_flag = assert_flag; /* This is just to solve misra warning */
            }
        }
    }

    if(mhsi_list_info != NULL)
    {
        /* Request QC to parse the Directory.db */
        status = MHSI_CC_ParseDirectoryDBAndUpdateFileList(mhsi_list_info, directory_db_storage_filename);

        if(MHSI_INT_STATUS_OK == status)
        {
            MHSI_CC_PARTITION_GetNumPartitions(&num_partitions);

            mhsi_list_info->partitions_list.num_partitions = num_partitions;

            if(NULL != mhsi_list_info->partitions_list.partition_mem_info)
            {
                MHSI_MemFree(mhsi_list_info->partitions_list.partition_mem_info);
            }

            mhsi_list_info->partitions_list.partition_mem_info = (MHSI_CC_PARTITION_MEMORY_INFO*)MHSI_MemMalloc(num_partitions *
                                                                                            sizeof(MHSI_CC_PARTITION_MEMORY_INFO));

            if(NULL == mhsi_list_info->partitions_list.partition_mem_info)
            {
                mhsi_list_info->partitions_list.num_partitions = 0U;
                MHSI_LOG_ERROR(("Memory allocation failed for partitions list"));
            }
            else
            {
                (void)memset(mhsi_list_info->partitions_list.partition_mem_info,
                             0,
                             (num_partitions * sizeof(MHSI_CC_PARTITION_MEMORY_INFO)));

                status = MHSI_CC_DecideDepth(mhsi_list_info);
                if(MHSI_INT_STATUS_OK == status)
                {
                    if(mhsi_list_info == &f_mhsi_current_file_list_info)
                    {
                        f_mhsi_current_file_list_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB_COMPLETED;
                        f_mhsi_current_file_list_info.file_list_collection_state = MHSI_CC_LIST_COLLECTION_STATE_COLLECTING;

                        /* During First Time Collection
                         * The max compressed segment should be locked until the collection is either stopped or completed
                         * Otherwise if QC utilizes the entire reserved and aditional memory, box will not find
                         * memory to decompress the last segment
                         * memory_taken_from_additional will be made to zero once
                         * either the collection is stopped or completed
                         */
                        for(ii = 0U; ii < f_mhsi_current_file_list_info.partitions_list.num_partitions; ii++)
                        {
                            f_mhsi_current_file_list_info.partitions_list.partition_mem_info[ii].memory_taken_from_additional =
                            f_mhsi_current_file_list_info.partitions_list.partition_mem_info[ii].max_cmp_segment_size;
                        }

                        MHSI_CC_ScheduleUpdateToListenerOnUpdateType(MHSI_API_NOTIFICATION_UPDATE_TYPE_FULL);

                        (void)MHSI_CC_Collection_MM_CheckListAndScheduleFiles(mhsi_list_info);

                    }
                    else if (mhsi_list_info == &f_mhsi_updates_file_list_info)
                    {
                        f_mhsi_updates_file_list_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB_COMPLETED;

                        /*
                        *  Partitions may have increased for lang change or dynamic config.
                        *  So assign any nee partition info to existing list.
                        */
                        MHSI_CC_UpdateNewPartitionInCurrList(&f_mhsi_current_file_list_info,
                                                             &f_mhsi_updates_file_list_info);

                        status = MHSI_CC_Collection_HandleUpdates(&f_mhsi_updates_file_list_info, lang_changed);
                    }
                    else if(mhsi_list_info == &f_mhsi_updates_during_updates_file_info)
                    {
                        /* Incase of updates during updates do not enable the directory db monitoring
                         * till we merge/make single updation list, once updation list is ready then
                         * we will enable the monitoring again
                         */
                        f_mhsi_updates_during_updates_file_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB_COMPLETED;

                        /*
                        *  Partitions may have increased for lang change or dynamic config.
                        *  So assign any nee partition info to existing list.
                        */
                        MHSI_CC_UpdateNewPartitionInCurrList(&f_mhsi_current_file_list_info,
                                                             &f_mhsi_updates_during_updates_file_info);

                        MHSI_CC_UpdateNewPartitionInCurrList(&f_mhsi_updates_file_list_info,
                                                             &f_mhsi_updates_during_updates_file_info);

                        monitor_directory_db = false;
                        status = MHSI_CC_Collection_HandleUpdatesDuringUpdates(&f_mhsi_updates_during_updates_file_info, lang_changed);

                    }
                    else
                    {
                        /* To avoid MISRA Warning Rule 14.10 */
                    }
                }
                else if(MHSI_INT_STATUS_BASIC_MEMORY_UNAVAILABLE == status)
                {
                    /* Reset the list loading state */
                    mhsi_list_info->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;

                    MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate(
                                MHSI_INT_FILE_LIST_STATUS_BASIC_MEMORY_UNAVAILABLE);
                }
                else
                {
                    /* avoid warning */
                }
            }
        }
        else
        {
            MHSI_LOG_WARN(("Update Ignored: Loading Satus 0x%X", mhsi_list_info->loading_status));
        }
    }

    if(monitor_directory_db)
    {
        /*lint -e(550)*/
        status = MHSI_CC_AcquireDirectoryDbFile(source_cfg_info.source_type,
                                                storage_cfg_info.file_system,
                                                retain_dir_db);
        /*lint -save -e(550)*/
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/*******************************************************************************
* Function Name: MHSI_CC_Collection_UpdateFilesLockForQCStatus
*******************************************************************************/
/*!
* @brief    Lock/Un-lock string files for language change.
*
* @param[in] current_list       - current list
* @param[in] is_lock_possible   - true to lock files. false otherwise
*
*******************************************************************************/
static void MHSI_CC_Collection_UpdateFilesLockForQCStatus(
                                                const MHSI_LIST_INFO *current_list,
                                                MHSI_INT_FILE_TYPE file_type,
                                                bool is_lock_possible)
{
    MHSI_CC_FL_FILE_INFO* current_file_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_UpdateFilesLockForQCStatus");
    MHSI_LOG_FN_ENTRY();

    current_file_info = (void *)current_list->mhsi_file_list.head;

    while(current_file_info != NULL)
    {
        if(MHSI_IS_STATUS_SET(
                            current_file_info->file_collection_status,
                            MHSI_CC_INT_FILE_COLLECTED) &&
          (current_file_info->file_type == file_type))
        {
            if(is_lock_possible)
            {
                MHSI_SET_STATUS(
                                current_file_info->qc_access_info,
                                MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE);
            }
            else
            {
                MHSI_RESET_STATUS(
                                current_file_info->qc_access_info,
                                MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE);
            }
        }
        current_file_info = current_file_info->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}



/******************************************************************************
 *  Function Name : MHSI_CC_Collection_QCAccessStopped
 *****************************************************************************/
 /*!
 *  \brief         This function will be initiated once QC releases the access
 *                 for the files requested
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Files are collected and all the files locked by QC are requested
 *                 for release
 *
 *  \post          Collected Files will be deleted and MHSI will be stopped
 *                 In case of updation next sequence will be triggered.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_QCAccessStopped(void)
{
    MHSI_INT_STATUS   status = MHSI_INT_STATUS_OK;
    MHSI_CC_INT_STATE mhsi_cc_int_state;
    bool              continue_updation_seq = true;
    MHSI_CFG_INFO     source_cfg_info;
    MHSI_CONFIG_STORAGE_INFO   storage_cfg_info;
    uint32_t          ii;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_QCAccessStopped");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_GetInternalState(&mhsi_cc_int_state);

    /* If waiting for QC stop then delete the files and move to stopped */
    if(mhsi_cc_int_state == MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP)
    {
        MHSI_LOG_INFO1(("QC Access Stopped mhsi_cc_int_state %d", mhsi_cc_int_state));

        status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_current_file_list_info,
                                                         MHSI_INT_FILE_TYPE_ALL);

        MHSI_CC_Collection_PushFileToFreeList(
                                            &(f_mhsi_current_file_list_info.mhsi_file_list));

        MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_STOPPED);

        /* MHSI is stopped: So, Delete fails: */
        /* Call the below sequence to reset the Storages */
                /* Call the below sequence to reset the Storages */
        for(ii = 0U;
            ii < f_mhsi_current_file_list_info.partitions_list.num_partitions;
            ii++)
            {
                MHSI_CC_PARTITION_SetClearOnAvailable(ii);
            }


        MHSI_CC_UpdateMWState();

        f_mhsi_current_file_list_info.loading_status =
                                MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;
    }
    else if(MHSI_CC_IsLanguageChanged())
    {
        /* qc access was stopped to perform a language change*/
        MHSI_LOG_INFO1(("QC Access Stopped for Lang change mhsi_cc_int_state %d", mhsi_cc_int_state));

        /* Lock all the files locked by QC */
        MHSI_CC_Collection_UpdateFilesLockForQCStatus(&f_mhsi_current_file_list_info, MHSI_INT_FILE_TYPE_STRING,true);

        MHSI_CC_Collection_UpdateFilesLockForQCStatus(&f_mhsi_current_file_list_info, MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING,true);

        MHSI_LOG_INFO1(("All string files marked lock not possible"));

        /* delete all string files */
        status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_current_file_list_info,
                                                         MHSI_INT_FILE_TYPE_STRING);

        if(status == MHSI_INT_STATUS_OK)
        {
            /* perviously, all string files would have been locked. now un-lock them */
            MHSI_CC_Collection_UpdateFilesLockForQCStatus(&f_mhsi_current_file_list_info, MHSI_INT_FILE_TYPE_STRING, false);

            /* delete all rich_meta_data files */
            status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_current_file_list_info,
                                                         MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING);
            if(status == MHSI_INT_STATUS_OK)
            {
                /* perviously, all rich_meta_data files would have been locked. now un-lock them */
                MHSI_CC_Collection_UpdateFilesLockForQCStatus(&f_mhsi_current_file_list_info, MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING, false);
            }

            /* trigger a directory db acquired flow(fake) for language change */
            status = MHSI_CC_Collection_DirectoryDBAcquired(
                                        f_collected_directory_db_storage_name, true, true);

            /* once the update process has begun, un-set language change needed flag */
            MHSI_CC_SetLanguagechangeStatus(false);
        }
    }
    else
    {
        MHSI_LOG_INFO1(("QC Access Stopped sequence 0x%X", f_mhsi_cc_updates_handler.sequence_index));

        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);

        switch(f_mhsi_cc_updates_handler.sequence_index)
        {
            case MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP:
            {
                if(
                    (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                            f_mhsi_cc_updates_handler.updation_type) &&
                    (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                            f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates))
                {
                    /* Update               : Full Update
                     * Update_during_updates: Full Update
                     * --> 1. delete all collected files from the updation list
                     *     2  delete updation list and make updates_during_updates_list
                     *        as updation list
                     *     2. Start Full update from beginning
                     *     3. Enable directory.db monitoring
                     */
                    MHSI_LOG_INFO1(("Delete Collected files from the updation list"));

                    /* Delete all collected files from the updation list */
                    status = MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                        f_mhsi_cc_updates_handler.updation_list,
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates);

                    MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list);

                    MHSI_LOG_INFO1(("Start Full Schedule Update"));

                    f_mhsi_cc_updates_handler.updation_type =
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;

                    continue_updation_seq = true;
                    MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                    /* Enable the directory.db monitoring */
                    status = MHSI_CC_AcquireDirectoryDbFile(
                                            source_cfg_info.source_type,
                                            storage_cfg_info.file_system,
                                            f_mhsi_cc_updates_handler.is_user_lang_change);
                }
                else
                {
                    /*
                     * The QC access for the Current list files was requested to stop
                     * so as to delete the files to gain memory
                     */
                    f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY;
                }
            }
            break;

            case MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP:
            {
                /*
                 * Full Update
                 * The QC access for the Current list files was requested to stop
                 * so that the current list can be deleted and the updated list
                 * can be moved as Current list and the acquisition can be continued
                 */
                f_mhsi_cc_updates_handler.sequence_index =
                                MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST;
            }
            break;

            case MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST:
            {
                /*
                 * Partial Update -
                 * The QC access for the Current list files was requested to
                 * stop so that the updated files can be replaced to the current list
                 */
                if(f_mhsi_cc_updates_handler.partial_update_sub_sequence_index ==
                            MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS)
                {
                    (void)MHSI_CC_Collection_PU_HandleUpdationSubSequence();
                    continue_updation_seq = false;
                }
            }
            break;

            case MHSI_CC_UPDATION_STATE_COMPLETE:
            {
                /*
                 * Partial Update -
                 * The QC access for the Current list files was requested to
                 * stop so that some of the unwanted files from the current list
                 * can be deleted
                 */
            }
            break;

            default:
            {
                MHSI_LOG_ERROR(("QC Access Stopped Not Expected"));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }

        if(continue_updation_seq)
        {
            (void)MHSI_CC_Collection_HandleUpdationSequences();
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PushFileToFreeList
 *****************************************************************************/
 /*!
 *  \brief         This interface will
 *                 Remove all the file nodes from the list and push back to stack
 *
 *  \param[in]     file_list - file list
 *
 *****************************************************************************/
void MHSI_CC_Collection_PushFileToFreeList(MHSI_LIST* file_list)
{
    MHSI_CC_FL_FILE_INFO*      collection_file_ptr = NULL;
    MHSI_CC_FL_FILE_INFO*      temp_ptr = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PushFileToFreeList");

    collection_file_ptr = (void *)(file_list->head);

    while(collection_file_ptr != NULL)
    {
        temp_ptr = collection_file_ptr->next;

        MHSI_LOG_INFO3(("file %s status 0x%X",
                       collection_file_ptr->filename,
                       collection_file_ptr->file_collection_status));

        (void)MHSI_CC_Collection_RemoveFileFromList(
                                            file_list,
                                            collection_file_ptr);

        collection_file_ptr = temp_ptr;
    }
}


/******************************************************************************
 *
 *  Function Name  MHSI_CC_Collection_RetrieveFileDetailsReqdByQC
 *  Description    This function will return the file details required by QC
 *
 *  Param[IN]      mhsi_get_file_info - file info based on which the file
 *                  file should be retrieved
 *  Param[OUT]     file_info - structure containing the file info for required
 *                  file
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *                   MHSI_INT_STATUS_INVALID_PARAMETER - File type requested not
 *                       found.
 *                   MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE - Memory not available
 *                       to decompress the file requested
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_RetrieveFileDetailsReqdByQC(
                                     const MHSI_CC_GET_FILE* mhsi_get_file_info,
                                     MHSI_CC_FILE_INFO* file_info)
{
    char                  decompressed_file_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    MHSI_LIST_INFO*       file_list_info;
    MHSI_CC_FL_FILE_INFO* collection_file_ptr;
    MHSI_CC_FL_FILE_INFO* file_to_be_retrieved = NULL; /* File requested by QC */
    MHSI_CC_FL_FILE_INFO* lru_file_ptr = NULL; /* Least Recently Used file ptr */
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_NOT_OK;
    MHSI_INT_STATUS       return_status = MHSI_INT_STATUS_NOT_OK;
    uint32_t              memory_available = 0U;
    uint32_t              lru_number = MHSI_INT_INVALID_NUMBER;
    uint32_t              file_index_no = MHSI_INT_INVALID_NUMBER;
    bool                  is_file_decompressed = false;
    bool                  exit_loop = true;
    bool                  is_decompress_file = true;
    bool                  is_storage_file = false;
    bool                  mutex_locked = false;
    bool                  flag = false;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;
    MHSI_CFG_INFO                   config_info;
    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_RetrieveFileDetailsReqdByQC");
    MHSI_LOG_FN_ENTRY();

    do
    {
        if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("Locking the File Acces Mutex"));
            break;
        }
        mutex_locked = true;
        /*
         * Check whether the required file is collected or not
         */
        return_status = MHSI_CC_IsRequestedFileAvailableForQC(
                                                       &file_to_be_retrieved,
                                                       mhsi_get_file_info,
                                                       &file_index_no);

        if((return_status == MHSI_INT_STATUS_OK) || ((return_status == MHSI_INT_STATUS_FILE_NOT_FOUND) &&
            (file_to_be_retrieved != NULL)))
        {
            file_list_info = &f_mhsi_current_file_list_info;

            /*
             * File should be in decompressed state. Do not return if it is in
             * decompressing state.
             */
            if((!(MHSI_IS_STATUS_SET(
                                  file_to_be_retrieved->qc_access_info,
                                  MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE))) &&
               (!(MHSI_IS_STATUS_SET(
                                  file_to_be_retrieved->file_decmp_strategy,
                                  MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING))))
            {

                if (!(MHSI_IS_STATUS_SET(file_to_be_retrieved->file_decmp_strategy,
                            MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
                {
                    /* get the decompressed file name  */
                    status = MHSI_GetFileName(
                             file_to_be_retrieved->cmp_storage_filename,
                             file_to_be_retrieved->storage_partition_indx,
                             file_info->decompressed_filename,
                             is_decompress_file,
                             is_storage_file);
                }
                else
                {
                    /*For files which are not compressed, let the decompressed name be
                    the storage name itself*/
                    strcpy(file_info->decompressed_filename,file_to_be_retrieved->cmp_storage_filename);
                }

                MHSI_LOG_INFO2(("Storage_name %s Decompressed File Name %s Decomp %u comp %u",
                                     file_to_be_retrieved->cmp_storage_filename,
                                     file_info->decompressed_filename,
                                     file_to_be_retrieved->decompressed_size,
                                     file_to_be_retrieved->compressed_size));

                file_info->file_size = file_to_be_retrieved->decompressed_size;

                partition_mem_info =
                    &(file_list_info->partitions_list.partition_mem_info[file_to_be_retrieved->storage_partition_indx]);
                /*
                 * Config A: File is expected to keep always decompressed. Never
                 * expected go inside this if condition.
                 * Config B: File is acquired but not decompressed. So, decompress &
                 * give the file if the memory is available.
                 */
                if((!(MHSI_IS_STATUS_SET(file_to_be_retrieved->file_decmp_strategy,
                        MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))) &&
                        (!(MHSI_IS_STATUS_SET(file_to_be_retrieved->file_decmp_strategy,
                        MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))))
                {
                    memory_available = (partition_mem_info->reserved_memory +
                                        partition_mem_info->additional_memory) -
                                       (partition_mem_info->reserv_addi_mem_used +
                                        partition_mem_info->memory_taken_from_additional);
                    MHSI_LOG_INFO3(("Mem_avail %u file_size %u res %u addi %u res_add_used %u mem_add %u",
                                    memory_available,
                                    file_to_be_retrieved->decompressed_size,
                                    partition_mem_info->reserved_memory,
                                    partition_mem_info->additional_memory,
                                    partition_mem_info->reserv_addi_mem_used,
                                    partition_mem_info->memory_taken_from_additional));
                    if(file_to_be_retrieved->decompressed_size <= memory_available)
                    {
                        MHSI_LOG_INFO3(("Enough memory available to deocmpress file"));
                        /* Enough memory avialable to decompress the file */
                        status = MHSI_INT_STATUS_OK;
                        is_file_decompressed = false;
                    }
                    else
                    {
                        MHSI_LOG_INFO2(("Enough memory not available to decompress file"));
                        (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
                        while(exit_loop)
                        {
                            /* Dont have enough memory to decompress the file */
                            collection_file_ptr =
                                    (void *)(file_list_info->mhsi_file_list.head);
                            lru_file_ptr = NULL;
                            while(collection_file_ptr != NULL)
                            {
                                /*
                                 * Find the file which is least recently use by QC
                                 * No need to check for whether file decompressed or not,
                                 * because we are checking for locked or not
                                 */
                                MHSI_LOG_INFO2(("File %s LRU %u Decomp_stra 0x%X qc_acce_info 0x%X",
                                    collection_file_ptr->filename,
                                    collection_file_ptr->lru_indentification_number,
                                    collection_file_ptr->file_decmp_strategy,
                                    collection_file_ptr->qc_access_info));
                                if((collection_file_ptr->lru_indentification_number !=
                                                                      MHSI_INT_INVALID_NUMBER) &&
                                   (!(MHSI_IS_STATUS_SET(collection_file_ptr->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))) &&
                                   (MHSI_IS_STATUS_SET(collection_file_ptr->file_decmp_strategy,
                                                     MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)) &&
                                   (!(MHSI_IS_STATUS_SET(collection_file_ptr->qc_access_info,
                                                          MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED))))
                                {
                                    if(lru_number >= collection_file_ptr->lru_indentification_number)
                                    {
                                        /* Finding the Least recently used file  */
                                        lru_number = collection_file_ptr->lru_indentification_number;
                                        lru_file_ptr = collection_file_ptr;
                                    }
                                }
                                collection_file_ptr = collection_file_ptr->next;
                            }

                            if(lru_file_ptr != NULL)
                            {
                                partition_mem_info =
                                    &(file_list_info->partitions_list.partition_mem_info[lru_file_ptr->storage_partition_indx]);
                                MHSI_LOG_INFO2(("This file will deleted %s",
                                                lru_file_ptr->filename));
                                /*
                                 * Least recently used file found. This should give
                                 * enough memory for the file to be decompressed
                                 */
                                (void)MHSI_GetFileName(
                                                    lru_file_ptr->cmp_storage_filename,
                                                    lru_file_ptr->storage_partition_indx,
                                                    decompressed_file_name,
                                                    is_decompress_file,
                                                    is_storage_file);

                                status = MHSI_CC_FM_DeleteFile(
                                                    lru_file_ptr->storage_file_system,
                                                    decompressed_file_name);
                                if(status == MHSI_INT_STATUS_OK)
                                {
                                    /*
                                     * File has got deleted successfully. Recalculate
                                     * the free memory available. Is the file is deleted
                                     * successfully then only say that the file is not decompressed.
                                     */
                                    MHSI_RESET_STATUS(lru_file_ptr->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);
                                    lru_file_ptr->lru_indentification_number =
                                                            MHSI_INT_INVALID_NUMBER;
                                    lru_number = MHSI_INT_INVALID_NUMBER;
                                    partition_mem_info->reserv_addi_mem_used -=
                                                    lru_file_ptr->decompressed_size;
                                    memory_available = (partition_mem_info->reserved_memory +
                                                        partition_mem_info->additional_memory) -
                                                       (partition_mem_info->reserv_addi_mem_used +
                                                        partition_mem_info->memory_taken_from_additional);
                                    MHSI_LOG_INFO3(("2 Mem_avail %u file_size %u res %u addi %u res_add_used %u mem_add %u",
                                                    memory_available,
                                                    file_to_be_retrieved->decompressed_size,
                                                    partition_mem_info->reserved_memory,
                                                    partition_mem_info->additional_memory,
                                                    partition_mem_info->reserv_addi_mem_used,
                                                    partition_mem_info->memory_taken_from_additional));
                                    if(file_to_be_retrieved->decompressed_size <= memory_available)
                                    {
                                        status = MHSI_INT_STATUS_OK;
                                        exit_loop = false;
                                    }
                                }
                                else
                                {
                                    MHSI_LOG_ERROR(("Delete File Failed %s",
                                                    lru_file_ptr->cmp_storage_filename));
                                    /*!
                                     * File Deletion Failed: So, we are not gaining
                                     * memory from this file. Its an error
                                     */
                                }
                            }
                            else
                            {
                                MHSI_LOG_INFO1(("All the files are locked by QC, expecting QC to release"));
                                /*
                                 * It means there are no files locked by QC and No
                                 * memory avilable also.
                                 */
                                status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                                exit_loop = false;
                            }
                        }
                        (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);
                        if(status == MHSI_INT_STATUS_OK)
                        {
                            is_file_decompressed = false;
                        }
                    }
                }
                else
                {
                    /*
                     * File is kept decompressed or file is not meant to be decompressed
                     */
                    if((MHSI_IS_STATUS_SET(file_to_be_retrieved->file_decmp_strategy,
                                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)) ||
                       (MHSI_IS_STATUS_SET(file_to_be_retrieved->file_decmp_strategy,
                                           MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
                    {
                        MHSI_LOG_INFO3(("File %s already decompressed(or not to be decompressed)",
                                                            decompressed_file_name));
                        is_file_decompressed = true;
                        status = MHSI_INT_STATUS_OK;
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_NOT_OK;
                        MHSI_LOG_ERROR(("File %s not decompressed: Comp name %s",
                                                        decompressed_file_name,
                                                        file_to_be_retrieved->cmp_storage_filename));
                    }
                }
                if(status == MHSI_INT_STATUS_OK)
                {
                    if(!is_file_decompressed)
                    {

                        MHSI_SET_STATUS(
                                    file_to_be_retrieved->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING);

                        /*
                         * Lock the memory before going for decompression - Becoz
                         * while decompression if update comes acquires any file and
                         * if replacement happens meanwhile, we will end up in
                         * adding memory to reserv_addi_mem_used in both places here
                         * and in updates. which will cause decompression failures
                         * and nothing will work.
                         */
                        (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
                        partition_mem_info->reserv_addi_mem_used += file_to_be_retrieved->decompressed_size;
                        (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);

                        /*
                         * Decompress the file if it is not decompressed.
                         * Config A should never enter into this.
                         */
                        MHSI_CFG_RetrieveInfo( MHSI_CONFIG_GET_MHSI_FILE_TYPE ,&config_info);

                        /* Decompress the file */
                        status = MHSI_CC_FM_DecompressFile(
                                        config_info.file_type,
                                        file_to_be_retrieved->storage_file_system,
                                        file_to_be_retrieved->cmp_storage_filename,
                                        file_info->decompressed_filename);
#ifdef MODULE_TEST_CODE
                        {
                            int test_file_size;
                            BFS_API_GetFileSize(file_info->decompressed_filename, &test_file_size);
                            if(file_to_be_retrieved->actual_decompressed_size != test_file_size)
                            {
                                MHSI_LOG_WARN(("%s Difference in decomp file size: Org %u bfs %u",
                                               file_info->decompressed_filename,
                                               file_to_be_retrieved->actual_decompressed_size,
                                               test_file_size));
                            }
                            else
                            {
                                MHSI_LOG_INFO1(("%s Sizes are same Org %u BFS %u",
                                    file_info->decompressed_filename,
                                    file_to_be_retrieved->actual_decompressed_size,
                                    test_file_size));
                            }
                        }
#endif

                        MHSI_RESET_STATUS(file_to_be_retrieved->file_decmp_strategy,
                                       MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING);

                        if(status != MHSI_INT_STATUS_OK)
                        {
                            /* the reserved additional memory has to be reduced
                             * back as the decompression failed. This case is
                             * not expected: its a bug if it really happens */
                            (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
                            partition_mem_info->reserv_addi_mem_used -= file_to_be_retrieved->decompressed_size;
                            (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);
                            MHSI_LOG_ERROR(("Decompression failed comp file name %s decomp_status 0x%X\n",
                                           file_to_be_retrieved->cmp_storage_filename,
                                           status));
                        }
                        else
                        {
                            MHSI_SET_STATUS(file_to_be_retrieved->file_decmp_strategy,
                                              MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);
                        }
                        file_to_be_retrieved->lru_indentification_number = MHSI_GetUniqueLRUNumber();
                    }

                    if(status == MHSI_INT_STATUS_OK)
                    {
                        /* Give all the information required for QC */
                        file_info->char_set = file_to_be_retrieved->char_set;
                        file_info->start_date_time = file_to_be_retrieved->start_date_time;
                        file_info->end_date_time = file_to_be_retrieved->end_date_time;

                        /* To Be removed */
                        if(MHSI_IS_STATUS_SET(file_to_be_retrieved->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
                        {
                            file_info->file_always_kept_decompressed = true;
                        }
                        else
                        {
                            file_info->file_always_kept_decompressed = false;
                        }
                        file_info->key_start = file_to_be_retrieved->key_start;
                        file_info->key_end = file_to_be_retrieved->key_end;
                        file_info->file_index = file_index_no;
                        file_info->storage_file_system = file_to_be_retrieved->storage_file_system;
                        MHSI_SET_STATUS(
                                        file_to_be_retrieved->qc_access_info,
                                        MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED);

                        MHSI_LOG_INFO3(("File locked by QC %s", file_info->decompressed_filename));
                    }
                }
            }
            else
            {
                status = MHSI_INT_STATUS_NOT_OK;
                MHSI_LOG_INFO3(("File is either locked by QC 0x%X or in Decompressing State 0x%X",
                                    file_to_be_retrieved->qc_access_info,
                                    file_to_be_retrieved->file_decmp_strategy));
            }
            if(((return_status == MHSI_INT_STATUS_OK) || (return_status == MHSI_INT_STATUS_FILE_NOT_FOUND)) &&
                (status == MHSI_INT_STATUS_OK))
            {
                return_status = return_status;
            }
            else
            {
                if(status != MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE)
                {
                    return_status = MHSI_INT_STATUS_NOT_OK;
                }
                else
                {
                    return_status = MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE;
                }
            }
        }
        else
        {
            /* The file is not available. can not do anything */
            MHSI_LOG_INFO1(("The File Requested is not available file_type 0x%X date %u status 0x%X file_to_retrieve 0x%X",
                             mhsi_get_file_info->file_type,
                             mhsi_get_file_info->file_details.date_and_time,
                             status,
                             file_to_be_retrieved));
        }
    }while(flag);

    if(mutex_locked)
    {
        if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("UnLocking the File Acces Mutex"));
        }
    }

    MHSI_LOG_FN_EXIT(return_status);

    return(return_status);
}

/******************************************************************************
 *
 *  Function Name  MHSI_CC_Collection_IsBinXMLFile
 *  Description    This function will check if the input file type is either
 *                 BinXML.
 *
 *  Param[IN]      file_type - BinXML schema.
 *
 *  \return        boolean: true if it is a schema file
 *                          false otherwise
 *
 ******************************************************************************/
static bool MHSI_CC_Collection_IsBinXMLFile(MHSI_INT_FILE_TYPE file_type)
{

    bool ret_val = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_IsBinXMLFile");
    MHSI_LOG_FN_ENTRY();

    if( (MHSI_INT_FILE_TYPE_EVENT_BINXML == file_type) ||
        (MHSI_INT_FILE_TYPE_GROUP_BINXML == file_type) ||
        (MHSI_INT_FILE_TYPE_CONTENT_BINXML == file_type) ||
        (MHSI_INT_FILE_TYPE_SERVICE_BINXML == file_type) ||
        (MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML  == file_type) ||
        (MHSI_INT_FILE_TYPE_STATIC_BINXML  == file_type) ||
        (MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML == file_type))
    {
        ret_val = true;
    }

    MHSI_LOG_FN_EXIT((uint32_t)ret_val);

    return (ret_val);
}
/******************************************************************************
 *
 *  Function Name  MHSI_CC_Collection_HandleReleaseFile
 *  Description    If all the files requested by CC are realeased by QC,
 *                 event is posted to inform that the QC access is stopped for
 *                 all the requested files
 *                 If the file was requested to release so as to gain memory,
 *                 the same is deleted
 *
 *  Param[IN]      file_name_released - file released by QC
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_HandleReleaseFile(
                                          const char* file_name_released)
{
    MHSI_CC_FL_FILE_INFO *collection_file_pointer = NULL;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_NOT_OK;
    char                  decompressed_file_name[MHSI_MAX_FILE_NAME_LENGTH]={0};
    MHSI_CC_INT_STATE     mhsi_current_int_state;
    bool                  check_for_qc_stop_event_posting = false;
    bool                  atleast_one_to_be_released = false;
    bool                  is_decompress_file = true;
    bool                  is_storage_file = false;
    bool                  found_file = false;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_HandleReleaseFile");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("file released by QC %s", file_name_released));

    MHSI_CC_GetInternalState(&mhsi_current_int_state);

    collection_file_pointer =
        (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);

    while(collection_file_pointer != NULL)
    {
        if (!(MHSI_IS_STATUS_SET(collection_file_pointer->file_decmp_strategy,
                MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))

        {
            /* get the decompressed file name  */
            status = MHSI_GetFileName(collection_file_pointer->cmp_storage_filename,
                     collection_file_pointer->storage_partition_indx,
                     decompressed_file_name,
                     is_decompress_file,
                     is_storage_file);

            if(strcmp(file_name_released, decompressed_file_name) == 0)
            {
                found_file = true;
            }
        }
        else
        {
            /*file is not compressed, so compare with storage name*/
            if (strcmp(file_name_released, collection_file_pointer->cmp_storage_filename) == 0)
            {
                found_file = true;
            }
        }

        if(found_file)
        {
            /* Reset the file locked status */
            MHSI_RESET_STATUS(
                            collection_file_pointer->qc_access_info,
                            MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED);

            /*!
             * Delete the Decompressed file, If file is not kept Always Decompressed
             * and the release is requested to gain memory or to delete the file
             */
            if((!MHSI_IS_STATUS_SET(
                               collection_file_pointer->file_decmp_strategy,
                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)) &&
                ((MHSI_IS_STATUS_SET(
                            collection_file_pointer->qc_access_info,
                            MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY)) ||
                (MHSI_IS_STATUS_SET(
                            collection_file_pointer->qc_access_info,
                            MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES))))
            {
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                MHSI_QC_CloseOldDB(MHSI_STOP_REASON_DIR_DB_UPDATE);
                status = MHSI_INT_STATUS_OK;
#else
                /* Delete the decompressed file */
                status = MHSI_CC_FM_DeleteFile(
                                    collection_file_pointer->storage_file_system,
                                    decompressed_file_name);
#endif

                if(status == MHSI_INT_STATUS_OK)
                {
                    MHSI_RESET_STATUS(
                                collection_file_pointer->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

                    MHSI_RESET_STATUS(
                                collection_file_pointer->qc_access_info,
                                MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY);

                    partition_mem_info =
                        &(f_mhsi_current_file_list_info.partitions_list.partition_mem_info[collection_file_pointer->temp_storage_partition_indx]);
                    /* Do not reset MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES
                     * as this will be used in future to delete the compressed file */
                    /*!
                     * This File is not kept always decompressed. So, we need to
                     * update the the reserved & additional memory used
                     */
                    (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
                    partition_mem_info->reserv_addi_mem_used -=
                                     collection_file_pointer->decompressed_size;
                    (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);

                    MHSI_LOG_INFO3(("Released file %s deleted reserv_addi_mem_used %u",
                                    collection_file_pointer->filename,
                                    partition_mem_info->reserv_addi_mem_used));
                }
            }

            MHSI_LOG_INFO3(("current state 0x%X main seq 0x%X sub sequence 0x%X",
                            mhsi_current_int_state,
                            f_mhsi_cc_updates_handler.sequence_index,
                            f_mhsi_cc_updates_handler.partial_update_sub_sequence_index));

            /* If CC requested to release the file then check whether all
             * requested files are released. If all the files are
             * released post qc stopped event to MHSI task.
             */
            if((mhsi_current_int_state == MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP) ||
               (f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP) ||
               (f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP) ||
               (f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_COMPLETE) ||
               ((f_mhsi_cc_updates_handler.sequence_index == MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST) &&
               (f_mhsi_cc_updates_handler.partial_update_sub_sequence_index ==
                                        MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS)))
            {
                MHSI_LOG_INFO3(("QC stop notification required"));
                check_for_qc_stop_event_posting = true;
            }
            status = MHSI_INT_STATUS_OK;
            break;
        }
        else
        {
            if(
                (MHSI_IS_STATUS_SET(
                            collection_file_pointer->qc_access_info,
                            MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)) &&
                ((MHSI_IS_STATUS_SET(
               collection_file_pointer->qc_access_info,
                MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY)) ||
               (MHSI_IS_STATUS_SET(
                collection_file_pointer->qc_access_info,
                    MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES)) ||
                (mhsi_current_int_state == MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP) ||
                (mhsi_current_int_state == MHSI_CC_INT_STATE_STOPPING_QC_ACCESS)))

            {
                MHSI_LOG_INFO3(("file yet to be released %s",collection_file_pointer->filename));
                /* Some files to be released */
                atleast_one_to_be_released = true;
            }
        }
        if( collection_file_pointer->next ==
         ((MHSI_CC_FL_FILE_INFO*)(f_mhsi_current_file_list_info.mhsi_file_list.head)))
        {
            collection_file_pointer->next = NULL;
        }
        collection_file_pointer = collection_file_pointer->next;
    }

    MHSI_LOG_INFO3(("check_for_qc_stop_event_posting %u atleast_one_to_be_released %u",
                        check_for_qc_stop_event_posting,
                        atleast_one_to_be_released));

    /*
     * check if there is any file yet to be released by QC
     */
    if((check_for_qc_stop_event_posting) &&
        (!atleast_one_to_be_released) &&
        (collection_file_pointer != NULL))
    {
        /* Move to next node as it is already processed */
        collection_file_pointer = collection_file_pointer->next;

        /* continue the file list from where it is stopped */
        while(collection_file_pointer != NULL)
        {
            MHSI_LOG_INFO1(("fn %s qc_ac 0x%X",
                            collection_file_pointer->filename,
                            collection_file_pointer->qc_access_info));
            if(
                (MHSI_IS_STATUS_SET(
                    collection_file_pointer->qc_access_info,
                    MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)) &&
                ((MHSI_IS_STATUS_SET(
                    collection_file_pointer->qc_access_info,
                    MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY)) ||
                (MHSI_IS_STATUS_SET(
                    collection_file_pointer->qc_access_info,
                    MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES)) ||
                (mhsi_current_int_state == MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP) ||
                (mhsi_current_int_state == MHSI_CC_INT_STATE_STOPPING_QC_ACCESS)))

            {
                MHSI_LOG_INFO1(("file yet to be released %s",collection_file_pointer->filename));
                    /* Some files to be released */
                    atleast_one_to_be_released = true;
                break;
            }
            collection_file_pointer = collection_file_pointer->next;
        }

        /* If all the requested files are released post an event */
        if(!atleast_one_to_be_released)
        {
            MHSI_LOG_INFO1(("All files released so post the event MHSI_CC_EV_QC_STOPPED"));
            /* Post the event to MHSI Task */
            status = MHSI_PostEventToMhsiTask(
                                MHSI_CC_EV_QC_STOPPED,
                                NULL,
                                0U);
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *
 *  Function Name  MHSI_CC_Collection_DeleteCollectedFiles
 *  Description    This function will delete all the collected files once the
 *                 source is stopped
 *
 *  Param[in]      mhsi_file_list - the list from which the collected files
 *                                  should be deleted
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *  \pre           Source is stopped, all the scheduled files are cancelled
 *
 *  \post          All the Collected Files are deleted.
 ******************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_DeleteCollectedFiles(const MHSI_LIST_INFO* mhsi_file_list,
                                                                MHSI_INT_FILE_TYPE type)
{
    MHSI_CC_FL_FILE_INFO*  collection_file_pointer = NULL;
    MHSI_INT_STATUS        status = MHSI_INT_STATUS_OK;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;
    MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT event_segment;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_DeleteCollectedFiles");
    MHSI_LOG_FN_ENTRY();

    collection_file_pointer =
        (void *)(mhsi_file_list->mhsi_file_list.head);

    while(collection_file_pointer != NULL)
    {
        if((MHSI_INT_FILE_TYPE_ALL == type) || (collection_file_pointer->file_type == type))
        {
            partition_mem_info =
                &(mhsi_file_list->partitions_list.partition_mem_info[collection_file_pointer->temp_storage_partition_indx]);

            MHSI_LOG_INFO3(("file %s file_status 0x%X lock_status 0x%X",
                           collection_file_pointer->cmp_storage_filename,
                           collection_file_pointer->file_collection_status,
                           collection_file_pointer->qc_access_info));

            if(MHSI_IS_STATUS_SET(
                              collection_file_pointer->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTED))
            {
                status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                    collection_file_pointer,
                                                    true,
                                                    true);

                if(status == MHSI_INT_STATUS_OK)
                {
                    if(MHSI_IS_STATUS_SET(
                               collection_file_pointer->file_decmp_strategy,
                               MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                    {
                        /*
                         * After the file is deleted, update the file storage memory used
                         */
                        partition_mem_info->file_storage_memory_used -= collection_file_pointer->decompressed_size;
                    }
                    else
                    {
                        /*
                         * After the file is deleted, update the file storage memory used
                         */
                        partition_mem_info->file_storage_memory_used -= collection_file_pointer->compressed_size;
                        if(
                            MHSI_IS_STATUS_SET(
                                           collection_file_pointer->file_decmp_strategy,
                                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
                        {
                            MHSI_RESET_STATUS(
                                    collection_file_pointer->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

                            /*
                             * If the decompressed file is deleted from the current list
                             * then the reserved_addtional memory should be updated
                             */
                            if(mhsi_file_list == &f_mhsi_current_file_list_info)
                            {

                                /*!
                                 * This File is not kept always decompressed. So, we need to
                                 * update the the reserved & additional memory used
                                */
                                (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
                                partition_mem_info->reserv_addi_mem_used -=
                                             collection_file_pointer->decompressed_size;
                                (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);
                            }
                        }
                    }

                    /*
                     * If the current list is being completely stopped,
                     * notify listener of deletion of all files.
                      */
                    if(mhsi_file_list == &f_mhsi_current_file_list_info)
                    {
                        if(MHSI_INT_FILE_TYPE_STRING == type)
                        {
                            if((MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTED)) &&
                               (!MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
                            {
                                (void)MHSI_SetFileCollectionStatus(
                                             &(collection_file_pointer->file_collection_status),
                                             MHSI_CC_INT_FILE_COLLECTION_NOTIFIED);
                            }

                            event_segment.event_type = 0U;
                            MHSI_SET_STATUS(
                                    event_segment.event_type,
                                    MHSI_API_SCHEDULE_INFO_EVENT_TYPE_STRING);

                            event_segment.epoch_start_date_time = collection_file_pointer->start_date_time;
                            event_segment.epoch_end_date_time = collection_file_pointer->end_date_time;

                            MHSI_CC_ScheduleUpdateToListenerOnSegmentUpdate(MHSI_INT_FILE_TYPE_STRING,
                                                                           collection_file_pointer->lang,
                                                                           MHSI_CC_FILE_COLLECTION_STATUS_DELETED,
                                                                           &event_segment,
                                                                           true);

                           MHSI_CC_UpdateFileStatusToQC(
                                             collection_file_pointer->file_type,
                                             collection_file_pointer->start_date_time,
                                             collection_file_pointer->end_date_time,
                                             collection_file_pointer->key_start,
                                             collection_file_pointer->key_end,
                                             MHSI_CC_FILE_COLLECTION_STATUS_DELETED);
                        }
                        else
                        {
                            MHSI_CC_UpdateFileStatusToClients(collection_file_pointer,
                                                              MHSI_CC_FILE_COLLECTION_STATUS_DELETED);
                        }
                        MHSI_LOG_INFO3(("Updated the file collection status as MHSI_CC_FILE_COLLECTION_STATUS_DELETED"));
                    }
                }
            }
        }
        collection_file_pointer = collection_file_pointer->next;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/**************************************************************************************
 *
 *  Function Name    MHSI_CC_Collection_RemoveFileFromList
 *  Description      This function is called to remove a file from the list
 *                   Reset the structure allocated to this file.
 *                   Push the file back to the free pool.
 *
 *  Param[IN]        file_list - file list from which the file needs to be removed
 *  Param[IN]        curr_file_info - file node to be removed
 *
 *  \return          Returns the status of the request as MHSI_INT_STATUS.
 *                   possible values are
 *                   MHSI_INT_STATUS_OK - Request executed successfully.
 *                   MHSI_INT_STATUS_NOT_OK - Request failed
 *
 *************************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_RemoveFileFromList(
                                        MHSI_LIST* file_list,
                                        MHSI_CC_FL_FILE_INFO  *curr_file_info)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_RemoveFileFromList");
    MHSI_LOG_FN_ENTRY();

    file_list = file_list;

    if ( curr_file_info != NULL )
    {
        curr_file_info->file_handle = MHSI_INVALID_FILE_HANDLE;
        curr_file_info->file_type   = MHSI_INT_FILE_TYPE_START;
        curr_file_info->version     = MHSI_INVALID_VERSION_NUMBER;
        curr_file_info->file_collection_status =
                                      MHSI_CC_INT_FILE_NOT_ENABLED;
        curr_file_info->file_strategy = MHSI_CC_FILE_STRATEGY_START;
        curr_file_info->qc_access_info =
                                      MHSI_CC_QC_FILE_ACCESS_INFO_START;
        curr_file_info->file_decmp_strategy = MHSI_CC_FILE_DECOMPRESSION_INFO_START;

        curr_file_info->filename[0] = '\0';
        curr_file_info->cmp_storage_filename[0] = '\0';

        status = file_list->RemoveGiven(
                                        file_list,
                                        (void*)curr_file_info);

        if(status == MHSI_INT_STATUS_OK)
        {
            /* Push the list back to the stack */
            (g_free_mhsi_file_collection_info.Push)
                (&g_free_mhsi_file_collection_info,
                curr_file_info);

            MHSI_LOG_INFO3(("The node is pushed back"));
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/**************************************************************************************
 *
 *  Function Name    MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy
 *  Description      This function will delete the collected file based on the
 *                   decompresion strategy. If the file strategy is
 *                   MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED, the
 *                   decompressed file will be deleted otherwise the compressed file
 *                   will be deleted
 *
 *  Param[in]        collection_file_node - the file node to be deleted
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 possible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Request failed
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(MHSI_CC_FL_FILE_INFO*  file_node,
                                                                            bool check_partition,
                                                                            bool add_to_delete_list)
{
    MHSI_INT_STATUS        status = MHSI_INT_STATUS_NOT_OK;
    char                   dcmp_file_name[MHSI_MAX_FILE_NAME_LENGTH];
    bool                   is_decompress_file = true;
    bool                   is_storage_file = false;
    bool                   is_partition_available = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy");
    MHSI_LOG_FN_ENTRY();

    if(file_node != NULL)
    {
        MHSI_LOG_INFO3(("file %s file_status 0x%X lock_status 0x%X decomp_stra 0x%X",
                       file_node->cmp_storage_filename,
                       file_node->file_collection_status,
                       file_node->qc_access_info,
                       file_node->file_decmp_strategy));

        if(!(MHSI_IS_STATUS_SET(
                         file_node->qc_access_info,
                         MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)))
        {
            is_partition_available = MHSI_CC_PARTITION_IsPartitionAvailable(file_node->temp_storage_partition_indx);

            /* delete only if partition is available in case check_partition is true */
            if((!check_partition)||
               (is_partition_available))
            {
                /* If the file is compressed or not transmitted compressed (eg: binxml schema files),
                 * then delete the file
                 */
                if(MHSI_IS_STATUS_SET(
                           file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_COMPRESSED) ||
                   MHSI_IS_STATUS_SET(
                           file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED))
                {
                    status = MHSI_CC_FM_DeleteFile(
                                        file_node->storage_file_system,
                                        file_node->cmp_storage_filename);
                }
                /* If the file is decompressed or not transmitted compressed, delete the decompressed file */
                if(MHSI_IS_STATUS_SET(
                           file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED) &&
                   !(MHSI_IS_STATUS_SET(
                           file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED)))
                {
                    /* get the decompressed file name */
                    status = MHSI_GetFileName(
                                 file_node->cmp_storage_filename,
                                 file_node->temp_storage_partition_indx,
                                 dcmp_file_name,
                                 is_decompress_file,
                                 is_storage_file);

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                    MHSI_QC_CloseOldDB(MHSI_STOP_REASON_DIR_DB_UPDATE);
                    status = MHSI_INT_STATUS_OK;
#else
                    /* Delete the file */
                    status = MHSI_CC_FM_DeleteFile(
                                        file_node->storage_file_system,
                                        dcmp_file_name);

#endif
                }

                if(MHSI_INT_STATUS_OK == status)
                {
                    status = MHSI_SetFileCollectionStatus(
                                &file_node->file_collection_status,
                                MHSI_CC_INT_FILE_DELETED);
                }
                else
                {
                    MHSI_LOG_ERROR(("File Deletion Failed %s", file_node->cmp_storage_filename));
                }
            }
            else
            {
                if(true == add_to_delete_list)
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                     MHSI_LOG_WARN(("Adding file %s to delete list", file_node->cmp_storage_filename));
                     /* Add file node to deletion list. will be deleted once the partition is available */
                     MHSI_CC_Collection_MM_AddNodeToDeleteFileList(&f_mhsi_cc_delete_file_list_info,
                                                                   file_node);
                }
            }
        }
        else
        {
            /* This is just to make sure that the file status is proper */
            MHSI_LOG_ERROR(("How come the file %s is locked qc access info %d",
                              file_node->cmp_storage_filename,
                              file_node->qc_access_info));
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_CheckIfFullScheduleUpdate
 *****************************************************************************/
 /*!
 *  \brief         Will Check whether the update is full Schedule update or
 *                 only partial Segment update
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *  \param[out]    updation_reason - Reason for update
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files
 *
 *  \post          Depending on the update type, the update sequence will be executed
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_CheckIfFullScheduleUpdate(
                                                const MHSI_LIST_INFO *current_list,
                                                const MHSI_LIST_INFO *updation_list,
                                                MHSI_CC_UPDATION_TYPE_REASON *updation_reason)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   current_file_node;
    MHSI_CC_FL_FILE_INFO*   updation_file_node;
    bool                    service_file_update = false;
    bool                    event_file_update = false;
    MHSI_CFG_ALL_INFO       *all_Cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_CheckIfFullScheduleUpdate");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&all_Cfg_info);

    /*
     * Any mismatch in the decompression strategy in current list and
     * updation list should be considered as a FULL Update
     */
    if(((current_list->keep_databases_decompressed == true) &&
        (updation_list->keep_databases_decompressed == false)) ||
        ((current_list->keep_databases_decompressed == false) &&
        (updation_list->keep_databases_decompressed == true)))
    {
        status = MHSI_INT_STATUS_OK;
        *updation_reason |= MHSI_CC_UPDATION_TYPE_REASON_DECOMPRESSION_STRAT_CHANGE;
    }
    else
    {
        current_file_node = (void *)current_list->mhsi_file_list.head;

        /*
         * If the end time of the first event segment of current list is not same as of the
         * end time of the first event segment of the updation list - it is Full
         * Schedule update
         * The service and Binxml updates also should be considered as full update
         * as the changes in those files leads to some irregular behaviour or crashes
         */
        while(NULL != current_file_node)
        {
            updation_file_node = (void *)updation_list->mhsi_file_list.head;

            while(NULL != updation_file_node)
            {
                if(current_file_node->file_type == updation_file_node->file_type)
                {
                    if(current_file_node->file_type == MHSI_INT_FILE_TYPE_EVENT)
                    {
                        if(current_file_node->end_date_time !=
                                updation_file_node->end_date_time)
                        {
                            status = MHSI_INT_STATUS_OK;
                            *updation_reason |= MHSI_CC_UPDATION_TYPE_REASON_ROLL_FORWARD;
                            if(current_file_node->version != updation_file_node->version)
                            {
                                event_file_update = true;
                            }
                        }
                    }
                    else if(MHSI_INT_FILE_TYPE_SERVICE == current_file_node->file_type)
                    {
                        if(current_file_node->version != updation_file_node->version)
                        {
                            service_file_update = true;
                            *updation_reason |= MHSI_CC_UPDATION_TYPE_REASON_SERVICE_UPDATE;
                        }
                    }
                    else if(MHSI_CC_Collection_IsBinXMLFile(current_file_node->file_type))
                    {
                        if (current_file_node->version != updation_file_node->version)
                        {
                            status = MHSI_INT_STATUS_OK;
                            *updation_reason |= MHSI_CC_UPDATION_TYPE_REASON_BINXML_UPDATE;
                        }
                    }
                    else
                    {
                        /* MISRA */
                    }
                    break;
                }
                updation_file_node = updation_file_node->next;
            }

            if((status == MHSI_INT_STATUS_OK) ||
               (current_file_node->file_type == MHSI_INT_FILE_TYPE_EVENT))
            {
                /*
                 * MHSI_INT_STATUS_OK: It is a full update. Dont loop further
                 * MHSI_INT_FILE_TYPE_EVENT:  The Last option to check for version
                 *      change, dont loop further.
                 */
                break;
            }
            current_file_node = current_file_node->next;
        }

        /* if there was a service DB update accompanied by an event db update,
         * consider it a full update.
         * Only service DB updates do not qualify as a full update as offer ids
         * can be added or deleted from a service without a change in event info
         */
        if((true == service_file_update)&&
           (true == event_file_update))
        {
            status = MHSI_INT_STATUS_OK;
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/*******************************************************************************
* Function Name: MHSI_CC_Collection_FindUpdationType
*******************************************************************************/
/*!
* @brief         Will find the updation type is full update or
*                only partial update
*
* @param[in]     current_list - MHSI current file list
* @param[in]     updation_list - MHSI updation file list
* @param[out]    updation_type - updation type
* @param[out]    updation_reason - updation reason
* @param[out]    is_language_changed - during updation is preffered lang changed.
* @param[in]     lang_changed - has language change been triggered from client.
*
* @retval        None
*******************************************************************************/
static void MHSI_CC_Collection_FindUpdationType(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list,
                                    MHSI_CC_UPDATION_TYPE *updation_type,
                                    MHSI_CC_UPDATION_TYPE_REASON *updation_reason,
                                    bool *is_language_changed,
                                    bool lang_changed)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FindUpdationType");
    MHSI_LOG_FN_ENTRY();

    if(lang_changed)
    {
        MHSI_LOG_MIL(("Partial Schedule Update Due to Language Change by User"));
        *updation_type = MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE;
        *is_language_changed = true;
    }
    else
    {
        /* Find the type of change */
        if(strcmp(current_list->preferred_language,
                  updation_list->preferred_language) != 0)
        {
            /* During updates preferred language is changed -
             * Currently language change from HE is handled as full update
             * TBD - Need to handle correctly by deleting only lang depended files.
             */
            MHSI_LOG_INFO1(("Full Schedule Update Due to Language Change"));
            *updation_type = MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;
            *updation_reason |= MHSI_CC_UPDATION_TYPE_REASON_LANGUAGE_CHANGE;
            *is_language_changed = true;
        }
        else
        {
            *is_language_changed = false;

            /*
             * Decide based on the segment end time of the current and update list
             * whether its a full or partial update.
             * This will decide the sequence for the Updation
             */
            status = MHSI_CC_Collection_CheckIfFullScheduleUpdate(
                                        current_list,
                                        updation_list,
                                        updation_reason);

            if(MHSI_INT_STATUS_OK == status)
            {
                *updation_type = MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;
            }
            else
            {
                *updation_type = MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE;
            }
        }
    }
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MarkFilesToBeDeletedToGainMemory
 *****************************************************************************/
 /*!
 *  \brief         Based on the provided node, the files will be marked as
 *                 "To Be Deleted" in the current list.
 *                 All the segments related to the node to be deleted, should also
 *                 be considered for deletion
 *                 Example: If the string database for day 1 is marked to be deleted,
 *                          then event database for the same also should be considered
 *                          for deletion
 *
 *  \param[in]     current_list - current list
 *  \param[in]     current_file_node - strat node of the current list for deletion
 *  \param[out]    memory_gained - memory that will be gained after deleting the files
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go for updates.
 *
 *  \post          Files to be deleted for gaining memory are marked "To Be Deleted"
 *                 If these files are locked by QC, it is requested to release the
 *                 same. Once all these files are released, same can be deleted
 *                 and depending on the memory gained, the files will be scheduled
 *
 *****************************************************************************/
static void MHSI_CC_Collection_MarkFilesToBeDeletedToGainMemory(
                                                const MHSI_LIST_INFO*       current_list,
                                                const MHSI_CC_FL_FILE_INFO* current_file_node,
                                                uint32_t*             memory_gained)
{
    MHSI_CC_FL_FILE_INFO*   current_list_node = NULL;
    MHSI_CC_FL_FILE_INFO*   prev_file_node = NULL;
    uint32_t                memory_gain = 0U;
    bool                    delete_this_node_onwards = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MarkFilesToBeDeletedToGainMemory");
    MHSI_LOG_FN_ENTRY();

    current_list_node = (void *)current_list->mhsi_file_list.head;

    while(current_list_node != NULL)
    {
        MHSI_LOG_INFO3(("current_list_node->File_Type 0x%X decomp_size %u"
                        "file_collection_status 0x%X file_strategy %u",
                         current_list_node->file_type,
                         current_list_node->decompressed_size,
                         current_list_node->file_collection_status,
                         current_list_node->file_strategy));

        /*
         * Once the node from where all the nodes to be marked as deleted is found
         * in the list, start the marking from that node onwards
         */
        if((current_file_node == current_list_node) ||
            (delete_this_node_onwards))
        {
            delete_this_node_onwards = true;

            if(
            (MHSI_IS_STATUS_SET(
                               current_list_node->file_collection_status,
                               MHSI_CC_INT_FILE_COLLECTED)) &&
            (current_list_node->file_strategy != MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY))
            {
                /*
                 * If the node from where all the nodes to be marked as deleted is Event/String
                 *  and the previous node is related to the segment, then the
                 * previous node should also be considered for deletion
                 * Example: If String database for day-1 is marked to be deleted,
                 * there is no point in restoring the event database for same day
                 */
                if(
                    (current_list_node->file_type == MHSI_INT_FILE_TYPE_STRING) ||
                    (current_list_node->file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING) ||
                    (current_list_node->file_type == MHSI_INT_FILE_TYPE_EVENT))
                {
                    if((prev_file_node != NULL) &&
                        (prev_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY))
                    {
                        if((current_list_node->end_date_time == prev_file_node->end_date_time) &&
                           (current_list_node->file_priority == prev_file_node->file_priority))
                        {
                            if(MHSI_IS_STATUS_SET(
                                       prev_file_node->file_decmp_strategy,
                                       MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                            {
                                memory_gain += prev_file_node->decompressed_size;
                            }
                            else
                            {
                                memory_gain += prev_file_node->compressed_size;
                            }
                            prev_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY;
                        }
                    }
                }
                if(MHSI_IS_STATUS_SET(
                                   current_list_node->file_decmp_strategy,
                                   MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                {
                    memory_gain += current_list_node->decompressed_size;
                }
                else
                {
                    memory_gain += current_list_node->compressed_size;
                }
                current_list_node->file_strategy = MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY;
            }
        }
        prev_file_node = current_list_node;
        current_list_node = current_list_node->next;
    }

    /* Total memory that can be gained after deleting the files marked to be deleted */
    *memory_gained = memory_gain;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_HandleUpdates
 *****************************************************************************/
 /*!
 *  \brief         This will handle the updation
 *
 *  \param[in]     mhsi_list_info - MHSI file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory.db file is updated, parsed and the file list to
 *                 be acquired is ready
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_HandleUpdates(const MHSI_LIST_INFO *mhsi_list_info, bool lang_changed)
{
    MHSI_LIST_COMPARISION_INFO      comparsion_info;
    MHSI_INT_STATUS                 status = MHSI_INT_STATUS_OK;
    MHSI_COLLECTION_CONFIG_PARAMS   collection_config_params;
    MHSI_CFG_INFO                   config_info;
    MHSI_CC_UPDATION_TYPE           updation_type;
    MHSI_CC_UPDATION_TYPE_REASON    updation_reason = 0u;
    bool                            is_language_changed;
    bool                            update_list_based_comparison = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_HandleUpdates");
    MHSI_LOG_FN_ENTRY();

    /* Files are updated */
    if(mhsi_list_info == &f_mhsi_updates_file_list_info)
    {
        f_mhsi_cc_updates_handler.current_list    = &f_mhsi_current_file_list_info;
        f_mhsi_cc_updates_handler.updation_list   = &f_mhsi_updates_file_list_info;
        f_mhsi_cc_updates_handler.partial_update_sub_sequence_index =
                            MHSI_CC_UPDATION_STATE_INITIAL;
        f_mhsi_cc_updates_handler.updation_type = MHSI_CC_UPDATION_TYPE_START;
        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates =
                                                        MHSI_CC_UPDATION_TYPE_START;
        f_mhsi_cc_updates_handler.is_user_lang_change = false;

        MHSI_CC_Collection_FindUpdationType(
                                        f_mhsi_cc_updates_handler.current_list,
                                        f_mhsi_cc_updates_handler.updation_list,
                                        &updation_type,
                                        &updation_reason,
                                        &is_language_changed,
                                        lang_changed);

        if(updation_type == MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
        {
            MHSI_LOG_MIL(("Full Schedule Update has arrived. is_language_changed 0x%X",
                          is_language_changed));

            MHSI_CC_PARTITION_RequestAllPartitions();

            /* Mark all the files in the Updation list as "To be collected" */
            MHSI_CC_Collection_FU_MarkAllFilesInUpdationListToCollect(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updation_list);

            f_mhsi_cc_updates_handler.updation_type = MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;
            f_mhsi_cc_updates_handler.sequence_index  = MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING;
            f_mhsi_cc_updates_handler.replace_current_list = false;

            if(MHSI_CC_UPDATION_TYPE_REASON_ROLL_FORWARD == (updation_reason & MHSI_CC_UPDATION_TYPE_REASON_ROLL_FORWARD))
            {
                MHSI_CC_ScheduleUpdateToListenerOnUpdateType(MHSI_API_NOTIFICATION_UPDATE_TYPE_FULL);
            }


        }
        else
        {
            /*
             * Check for valid update - either some of the files should be
             * modified/ newly added/ some of the files are removed when
             * compared to the current list
             * There might be a case, that files are being collected in the
             * the current list and there is Application container version change,
             *  but with no valid change.
             * Example: If update happens with the same set of the files with
             *          no change but the files are not yet collected in the
             *          current list.
             */

            if(is_language_changed)
            {
                MHSI_LOG_INFO1(("Copying %s to current %s",f_mhsi_cc_updates_handler.updation_list->preferred_language,
                f_mhsi_cc_updates_handler.current_list->preferred_language));

                strncpy(f_mhsi_cc_updates_handler.current_list->preferred_language,
                        f_mhsi_cc_updates_handler.updation_list->preferred_language,
                        MHSI_API_ISO_LANG_CODE_LENGTH);
            }

            MHSI_CC_Collection_CompareLists(
                                    f_mhsi_cc_updates_handler.current_list,
                                    f_mhsi_cc_updates_handler.updation_list,
                                    update_list_based_comparison,
                                    &comparsion_info);

            if((comparsion_info.changed_files_in_updation_list != 0U) ||
               (comparsion_info.removed_files_in_current_list != 0U) ||
               (comparsion_info.added_files_in_updation_list != 0U))
            {
                /* Request for partitions to be kept awake */
                MHSI_CC_PARTITION_RequestAllPartitions();

                update_list_based_comparison = true;

                /* check for the actual changes */
                MHSI_CC_Collection_CompareLists(
                                    f_mhsi_cc_updates_handler.current_list,
                                    f_mhsi_cc_updates_handler.updation_list,
                                    update_list_based_comparison,
                                    &comparsion_info);

                /*
                 * Along with some valid changes in the schdeule, If there
                 * is also a change in the schedule depth, new nodes
                 * will be added to the Current list OR
                 * If there is a change in the schedule depth, new nodes
                 * will be added to the Current list and the File acquisition
                 * will be started if already not in progress.
                 * The Updation list nodes should be pushed back to the list
                 */
                MHSI_LOG_INFO3(("Total Files Added 0x%X",comparsion_info.added_files_in_updation_list));

                if(comparsion_info.added_files_in_updation_list != 0U)
                {
                    MHSI_CC_Collection_AddNodesToCurrentlistForNewFiles(
                                f_mhsi_cc_updates_handler.current_list,
                                f_mhsi_cc_updates_handler.updation_list);
                }

                if((comparsion_info.changed_files_in_updation_list == 0U) &&
                   (comparsion_info.removed_files_in_current_list == 0U) &&
                   (comparsion_info.added_files_in_updation_list != 0U))
                {
                    MHSI_LOG_INFO1(("Updates Due To Change in the Schedule Depth"));

                    /* Delete the updation list */
                    MHSI_LOG_INFO2(("Pushing the Updation list to Free list"));

                    /*
                     * Assign the update list loading status as LOADING NOT STARTED,
                     * as it was set as DIRECTORY_DB_COMPLETED. So, that the next
                     * updated will be accepted into to update list.
                     * This has to be done as we are going to collect the updation
                     * list and so no body else will update it to either NOT STARTED
                     * or COMPLETED.
                     */
                    f_mhsi_cc_updates_handler.updation_list->loading_status =
                                    MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;
                    MHSI_CC_Collection_PushFileToFreeList(
                               &(f_mhsi_cc_updates_handler.updation_list->mhsi_file_list));

                    f_mhsi_cc_updates_handler.updation_list   = NULL;
                    f_mhsi_cc_updates_handler.sequence_index  = MHSI_CC_UPDATION_STATE_INITIAL;
                    f_mhsi_cc_updates_handler.updation_type   = MHSI_CC_UPDATION_TYPE_START;
                    f_mhsi_cc_updates_handler.is_user_lang_change = (lang_changed)?true:false;

                    /* In complete always start current list loading */
                    if(f_mhsi_cc_updates_handler.current_list->loading_status !=
                        MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES)
                    {
                        collection_config_params.mhsi_collection_type =
                                                            MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES;

                        MHSI_CFG_RetrieveInfo(
                                                MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED,
                                                &config_info);

                        collection_config_params.max_num_files_for_acquisition =
                                                            config_info.max_files_to_be_acquired_at_a_time;

                        collection_config_params.mhsi_cc_file_state_callbk =
                                                            MHSI_CC_Collection_FileLoaderStateChangeCallback;

                        collection_config_params.mhsi_cc_file_collection_state_callbk =
                                                            MHSI_CC_Collection_DecideFileCollectionCalback;

                        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_IMMEDIATE_RETRIAL_ACQUISITION_FLAG,
                                              &config_info);
                        collection_config_params.mhsi_immediate_acquisition_retrial = config_info.immediate_retrial;

                        MHSI_LOG_INFO1(("Start the file acquisition for the newly added files"));

                        status = MHSI_CC_fileloader_StartFilesAcquisition(
                                        f_mhsi_cc_updates_handler.current_list,
                                        &collection_config_params);
                    }
                }
                else
                {
                    MHSI_LOG_INFO1(("Memory Config for Current List Before Partial Update: "));
                    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

                    MHSI_LOG_MIL(("Partial Schedule Update has arrived."));

                    f_mhsi_cc_updates_handler.sequence_index  =
                                MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;

                    f_mhsi_cc_updates_handler.updation_type =
                                MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE;
                }

                MHSI_CC_ScheduleUpdateToListenerOnUpdateType(MHSI_API_NOTIFICATION_UPDATE_TYPE_PARTIAL);
            }
            else
            {
                /*
                 * If there is no change - Neither files added/removed/updated,
                 * clear the Updation handler
                 */
                MHSI_LOG_INFO1(("No updates"));
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                MHSI_QC_CloseOldDB(MHSI_STOP_REASON_DIR_DB_UPDATE);
#endif
                /* no updates */
                f_mhsi_cc_updates_handler.updation_list->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;

                /* Push the nodes bask to free list as there are no updates */
                MHSI_LOG_INFO2(("Pushing the UPdation list to Free list"));
                MHSI_CC_Collection_PushFileToFreeList(
                            &(f_mhsi_cc_updates_handler.updation_list->mhsi_file_list));

                f_mhsi_cc_updates_handler.current_list    = NULL;
                f_mhsi_cc_updates_handler.updation_list   = NULL;
                f_mhsi_cc_updates_handler.sequence_index  = MHSI_CC_UPDATION_STATE_INITIAL;
                f_mhsi_cc_updates_handler.updation_type   = MHSI_CC_UPDATION_TYPE_START;
            }
        }

        if((f_mhsi_cc_updates_handler.updation_type == MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE) ||
            (f_mhsi_cc_updates_handler.updation_type == MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE))
        {
            (void)MHSI_CC_Collection_HandleUpdationSequences();
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_StopCurrentListRequiredFilesQCAccess
 *****************************************************************************/
 /*!
 *  \brief         Not enough free memory available for updates so some files need
 *                 to be released to gain memory or there might be a need to delete
 *                 some files from the current list. So before deletion for
 *                 these files qc access should be stopped if they are locked.
 *                 MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS
 *
 *  \param[in]     mhsi_list_info - MHSI file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go updates. so some
 *                 files either should be released/to be deleted.
 *
 *  \post          QC access should be stopped for the required files.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_StopCurrentListRequiredFilesQCAccess(
                                                    const MHSI_LIST_INFO *current_list)
{
    /* Need to handle properly by allocating memory once partition is created for MHSI */
    MHSI_QC_RELEASE_FILE_INFO   release_file_list[MAX_MHSI_FILES_TO_BE_RELEASED];
    MHSI_CC_FL_FILE_INFO*       file_node;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;
    MHSI_INT_STATUS             prev_release_status = MHSI_INT_STATUS_OK;
    uint32_t                    number_of_files_to_release = 0U;
    bool                        is_decompress_file = true;
    bool                        is_storage_file = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_StopCurrentListRequiredFilesQCAccess");
    MHSI_LOG_FN_ENTRY();

    memset(release_file_list, 0, (sizeof(MHSI_QC_RELEASE_FILE_INFO) * MAX_MHSI_FILES_TO_BE_RELEASED));

    file_node = (void *)current_list->mhsi_file_list.head;

    while(file_node != NULL)
    {
        MHSI_LOG_INFO3(("File name %s file_strategy %u qc access %u",
            file_node->filename,
                   file_node->file_strategy,
                        file_node->qc_access_info));

        /*
         * If the file to be deleted is locked by qc, request qc to release the same
         */
        if(
            ((file_node->file_strategy ==
                   MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY) &&
            (!MHSI_IS_STATUS_SET(
                             file_node->qc_access_info,
                             MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES))) ||
             (MHSI_IS_STATUS_SET(
                             file_node->qc_access_info,
                             MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY)))
        {
            if(MHSI_IS_STATUS_SET(
                             file_node->qc_access_info,
                             MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED))
            {
                /* get the decompressed file name  */
                status = MHSI_GetFileName(
                             file_node->cmp_storage_filename,
                             file_node->storage_partition_indx,
                             release_file_list[number_of_files_to_release].file_name,
                             is_decompress_file,
                             is_storage_file);

                /*
                 * There can be a case where a file is requested to be released
                 * to gain memory(only the decompressed will be deleted on released)
                 * and at the same time the same can be marked to be deleted
                 * to gain memory(even the compressed needs to be deleted)
                 */
                if((file_node->file_strategy == MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY) ||
                   (!MHSI_IS_STATUS_SET(
                                     file_node->qc_access_info,
                                     MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY)))
                {
                    MHSI_SET_STATUS(
                                     file_node->qc_access_info,
                                     MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES);
                }
                MHSI_LOG_INFO3(( "File to be released %s", release_file_list[number_of_files_to_release].file_name));

                release_file_list[number_of_files_to_release].file_type = file_node->file_type;

                number_of_files_to_release++;
            }

            MHSI_LOG_INFO1(("File to be %s For gain %s qc_acc %u file_stra %u\n",
                            ((MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY ==file_node->file_strategy)? "deleted" : "released"),
                            file_node->filename,
                            file_node->qc_access_info,
                            file_node->file_strategy));

            if(file_node->file_strategy ==
                   MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY)
            {
                MHSI_SET_STATUS(file_node->qc_access_info,
                                MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE);
            }
        }
        file_node = file_node->next;

        /*
         * If the limit of releasing 20 files is reached, request QC to release
         * the 20 files, and then go for another set of files
         * While releasing any of the set(of 20's) of files, if the response is ASYNC,
         * then the return status of the function should be async.
         */
        if(((file_node == NULL ) && (number_of_files_to_release > 0U)) ||
            (number_of_files_to_release == MAX_MHSI_FILES_TO_BE_RELEASED))
        {

           status = MHSI_QC_IFToCC_ReleaseFiles(
                                                    number_of_files_to_release,
                                                    release_file_list);

           MHSI_LOG_INFO3(("Total number of files to be released from the current list %u ",
                            number_of_files_to_release));

            if(number_of_files_to_release == MAX_MHSI_FILES_TO_BE_RELEASED)
            {
                if(status == MHSI_INT_STATUS_ASYNC)
                {
                    prev_release_status = status;
                }
                number_of_files_to_release = 0U;
            }
        }
    }

    if(prev_release_status == MHSI_INT_STATUS_ASYNC)
    {
        status = prev_release_status;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/* ULive01465718 */
/******************************************************************************
 *  Function Name : MHSI_CC_Collection_IsAnyFileLockedByQC
 *****************************************************************************/
 /*!
 *  \brief        If any file is locked by QC then return NOT OK
 *
 *  \param[in]     mhsi_list_info - MHSI file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - None of the files locked
 *                 MHSI_INT_STATUS_NOT_OK - One of the files locked
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go updates. so some
 *                 files either should be released/to be deleted.
 *
 *  \post          QC access should be stopped for the required files.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_IsAnyFileLockedByQC(
                                                    const MHSI_LIST_INFO *current_list,
                                                    MHSI_CC_QC_FILE_ACCESS_INFO qc_access_info,
                                                    MHSI_INT_FILE_TYPE type)
{
    MHSI_CC_FL_FILE_INFO*       file_node;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_IsAnyFileLockedByQC");
    MHSI_LOG_FN_ENTRY();

    file_node = (MHSI_CC_FL_FILE_INFO*)(void *)current_list->mhsi_file_list.head;

    while(file_node != NULL)
    {
        if((MHSI_INT_FILE_TYPE_ALL == type) || (file_node->file_type == type))
        {
            MHSI_LOG_INFO3(("File name %s file_strategy %u qc access %u",
                file_node->filename,
                       file_node->file_strategy,
                            file_node->qc_access_info));
            if((MHSI_IS_STATUS_SET(
                             file_node->qc_access_info,
                             qc_access_info)) &&
               (MHSI_IS_STATUS_SET(
                             file_node->qc_access_info,
                             MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)))
            {
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
            file_node = file_node->next;
        }

    }
    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_CompareLists
 *****************************************************************************/
 /*!
 *  \brief         This function will compare the new list and existing list details.
 *                 and will decide the files being added, changed,not changed and
 *                 deleted.
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *  \param[in]     update_lists_based_comparison - decides whether to update the
 *                 file starategy and comparsion info in the updation file list.
 *  \param[out]     comparsion_info - gives information about what are the changes
 *                 between the two lists.
 *
 *  \pre           directory.db file is updated and updation file list is generated.
 *
 *  \post          based on the comparison results action will be taken.
 *****************************************************************************/
void MHSI_CC_Collection_CompareLists(
                                     const MHSI_LIST_INFO *current_list,
                                     const MHSI_LIST_INFO *updation_list,
                                     bool update_lists_based_comparison,
                                     MHSI_LIST_COMPARISION_INFO *comparsion_info)
{
    MHSI_CC_FL_FILE_INFO* file_node;
    MHSI_CC_FILE_COMPARISON file_comparison;
    MHSI_CC_FL_FILE_INFO* matched_file_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_CompareLists");
    MHSI_LOG_FN_ENTRY();

    /* Assign all the values to 0 */
    comparsion_info->changed_files_in_updation_list = 0U;
    comparsion_info->not_changed_files_in_updation_list = 0U;
    comparsion_info->added_files_in_updation_list = 0U;
    comparsion_info->removed_files_in_current_list = 0U;

    /* Take new list files one by one and compare with old list to find what
     * are the files added, changed and not changed
     */

    file_node = (void *)updation_list->mhsi_file_list.head;

    while(file_node != NULL)
    {
        file_comparison = MHSI_CC_Collection_GetFileChangeInfo(
                                    current_list,
                                    file_node,
                                    &matched_file_node);

        MHSI_LOG_INFO3(("updated file name %s file_comparison 0x%x",
                                        file_node->filename,
                                        file_comparison));

        switch (file_comparison)
        {
            case MHSI_CC_FILE_COMPARISON_CHANGED:
            {
                comparsion_info->changed_files_in_updation_list++;
                if(update_lists_based_comparison)
                {
                    /*
                     * During Partial update, once a set of segments are acquired
                     * and replaced, MHSI again compares the list to move forward
                     * with the next set. In this case, the files which are already
                     * collected but not replaced because the entire segment was
                     * not collected should not be marked as
                     * MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED
                     */
                    if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED)
                    {
                        MHSI_LOG_INFO3(("The file %s is already collected but not replaced since the entire segment was not collected",
                                        file_node->filename));
                    }
                    else
                    {
                        file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                        file_node->file_comparison = MHSI_CC_FILE_COMPARISON_CHANGED;
                    }
                }
            }
            break;

            case MHSI_CC_FILE_COMPARISON_NOT_PRESENT:
            {
                /* Here MHSI_CC_FILE_COMPARISON_NOT_PRESENT means MHSI_CC_FILE_COMPARISON_ADDED */
                comparsion_info->added_files_in_updation_list++;
                if(update_lists_based_comparison)
                {
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                    file_node->file_comparison = MHSI_CC_FILE_COMPARISON_ADDED;
                    MHSI_LOG_INFO1(("File added %s",file_node->filename));
                }
            }
            break;

            case MHSI_CC_FILE_COMPARISON_NOT_CHANGED:
            {
                if(update_lists_based_comparison)
                {
                    /* if the file is collected in current list then only we can
                     * use the existing file else case is similar to file changed
                     * so set comparison as changed and set file strategy as
                     * collect now.
                     */
                    if(MHSI_IS_STATUS_SET(
                           matched_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_COLLECTED))
                    {
                        /* if the current file is always decompressed and updation
                         * file is not always decompressed then we can not use
                         * the file, so it is same as changed */
                        if((MHSI_IS_STATUS_SET(
                               matched_file_node->file_decmp_strategy,
                               MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)) &&
                               (!(MHSI_IS_STATUS_SET(
                               file_node->file_decmp_strategy,
                               MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))))
                        {
                            file_node->file_comparison = MHSI_CC_FILE_COMPARISON_CHANGED;
                            file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                            comparsion_info->changed_files_in_updation_list++;
                        }
                        else
                        {
                            /* Other than case 2 */
                            file_node->file_comparison = MHSI_CC_FILE_COMPARISON_NOT_CHANGED;
                            file_node->file_strategy = MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE;
                            comparsion_info->not_changed_files_in_updation_list++;

                        }
                        MHSI_LOG_INFO3(("file name %s strategy %d",
                                        file_node->filename,
                                        file_node->file_strategy));
                    }
                    else
                    {
                        file_node->file_comparison = MHSI_CC_FILE_COMPARISON_CHANGED;
                        file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                        comparsion_info->changed_files_in_updation_list++;
                    }
                }
                else
                {
                    comparsion_info->not_changed_files_in_updation_list++;
                }
            }
            break;

            default:
            break;
        }

        file_node = file_node->next;
    }

    /*
     * Compare the current list with the updated list
     * to find how many files are removed in updates
     */
    file_node = (void *)current_list->mhsi_file_list.head;

    while(file_node != NULL)
    {
        file_comparison = MHSI_CC_Collection_GetFileChangeInfo(
                                updation_list,
                                file_node,
                                &matched_file_node);

        switch (file_comparison)
        {
            case MHSI_CC_FILE_COMPARISON_NOT_PRESENT:
            {
                /* just find how many files are removed */
                comparsion_info->removed_files_in_current_list++;
            }
            break;

            default:
            break;
        }
        file_node = file_node->next;
    }

    file_node = (void *)updation_list->mhsi_file_list.head;

#ifdef TEST_CODE

    while(file_node != NULL)
    {
        MHSI_LOG_INFO1(("file name %s strategy %x compare %x",
                                        file_node->filename,
                                        file_node->file_strategy,
                                        file_node->file_comparison));
        file_node = file_node->next;
    }
#endif

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_GetFileChangeInfo
 *****************************************************************************/
 /*!
 *  \brief         Go through list to find what is the change happened for the
 *                 given node
 *
 *  \param[in]     list - MHSI List
 *  \param[in]     file_info - MHSI file information
 *  \param[out]    matched_file_node - matched file nodes address.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory.db file is updated and updation file list is generated.
 *
 *  \post          will get the matched file node to take action in updates.
 *****************************************************************************/
MHSI_CC_FILE_COMPARISON MHSI_CC_Collection_GetFileChangeInfo(
                                    const MHSI_LIST_INFO*       list,
                                    const MHSI_CC_FL_FILE_INFO* file_info,
                                    MHSI_CC_FL_FILE_INFO** matched_file_node)
{
    MHSI_CC_FL_FILE_INFO*   collection_file_pointer;
    MHSI_CC_FILE_COMPARISON file_comparison_status = MHSI_CC_FILE_COMPARISON_NOT_PRESENT;
    bool same_lang = false;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int indicator = 0;
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_GetFileChangeInfo");
    MHSI_LOG_FN_ENTRY();

    *matched_file_node = NULL;

    collection_file_pointer = (void *)list->mhsi_file_list.head;

    while(collection_file_pointer != NULL)
    {
        /* Check to Find the file uniquely */
        if((file_info->file_type == collection_file_pointer->file_type) &&
           (file_info->end_date_time == collection_file_pointer->end_date_time))
        {
            if((MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true) &&
               (file_info->file_type == MHSI_INT_FILE_TYPE_STRING))
            {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                if(ERR_IS_OK(strncmp_s((const char *)file_info->lang, strnlen_s(file_info->lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS),
                   (const char *)collection_file_pointer->lang, strnlen_s(collection_file_pointer->lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS), &indicator)) &&
                   (indicator == 0))
#else
                if(strncmp((const char*)file_info->lang, (const char*)collection_file_pointer->lang, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS-1)) == 0)
#endif
                {
                    if(file_info->version == collection_file_pointer->version)
                    {
                        file_comparison_status = MHSI_CC_FILE_COMPARISON_NOT_CHANGED;
                    }
                    else
                    {
                        /* the file is updated */
                        file_comparison_status = MHSI_CC_FILE_COMPARISON_CHANGED;
                    }
                }
                else
                {
                    collection_file_pointer = collection_file_pointer->next;
                    continue;
                }
                *matched_file_node = collection_file_pointer;
                break;
            }
            else
            {
                same_lang = (0U == strncmp(file_info->lang, collection_file_pointer->lang,strlen(file_info->lang)))?true:false;
                /* No change in the file */
                if((file_info->version == collection_file_pointer->version) &&
                   (true == same_lang))
                {
                    file_comparison_status = MHSI_CC_FILE_COMPARISON_NOT_CHANGED;
                }
                else
                {
                    /* the file is updated */
                    file_comparison_status = MHSI_CC_FILE_COMPARISON_CHANGED;
                }
                *matched_file_node = collection_file_pointer;
                break;
            }
        }
        collection_file_pointer = collection_file_pointer->next;
    }
    MHSI_LOG_FN_EXIT(file_comparison_status);

    return (file_comparison_status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_GetScheduleDepthAvailable
 *****************************************************************************/
 /*!
 *  \brief             Get The Max Schedule Depth Colleted in Current list for
 *                     the requested File Type.
 *
 * \param[in]          schedule_info_type - file type for which the schedule
 *                     depth is requested
 *
 * \param[out]         schedule_depth_info - schedule depth info. will be updated
 *                     only for schedule info types having start date time and
 *                     end date time. For example, group will not have start
 *                     date time and end date time.
 *                     The schedule_depth_info value will indicate the depth
 *                     upto which is now available for queries. It does not include
 *                     segments or databases which are currently being fetched
 *                     (not yet available) or have been deleted.
 *
 *  \return            Returns the status of the request as MHSI_INT_STATUS.
 *                     posssible values are
 *                     MHSI_INT_STATUS_OK - Request executed successfully.
 *                     MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 * \pre                MHSI was initialized and ready.
 *
 * \post               Schedule depth information retreived successfully.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_GetScheduleDepthAvailable(
                              MHSI_API_SCHEDULE_INFO_TYPE   schedule_info_type,
                              MHSI_API_SCHEDULE_DEPTH_INFO* schedule_depth_info)
{
    MHSI_CC_FL_FILE_INFO* file_node;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_NOT_OK;
    uint32_t              schedule_depth_start_date_time = 0U;
    uint32_t              schedule_depth_end_date_time = 0U;
    uint32_t              segment_end_date_time = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_GetScheduleDepthAvailable");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Failed to lock file access mutex"));
    }
    else
    {
        file_node = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);

        switch(schedule_info_type)
        {
            case MHSI_API_SCHEDULE_INFO_TYPE_EVENT:
            {
                while(file_node != NULL)
                {
                    if((MHSI_IS_STATUS_SET(file_node->file_type,
                                          MHSI_INT_FILE_TYPE_EVENT)) ||
                       (MHSI_IS_STATUS_SET(file_node->file_type,
                                          MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING)) ||
                       (MHSI_IS_STATUS_SET(file_node->file_type,
                                          MHSI_INT_FILE_TYPE_STRING)))
                    {
                        MHSI_LOG_INFO2(("File name %s start %u end %u status 0x%X %u %u",
                                         file_node->filename,
                                         file_node->start_date_time,
                                         file_node->end_date_time,
                                         file_node->file_collection_status,
                                         schedule_depth_start_date_time,
                                         schedule_depth_end_date_time));
                        if(MHSI_IS_STATUS_SET(
                                              file_node->file_collection_status,
                                              MHSI_CC_INT_FILE_COLLECTED))
                        {
                            if(schedule_depth_start_date_time == 0U)
                            {
                                schedule_depth_start_date_time = file_node->start_date_time;
                            }
                            if(segment_end_date_time != file_node->end_date_time)
                            {
                                segment_end_date_time = file_node->end_date_time;
                            }
                            else
                            {
                                schedule_depth_end_date_time = file_node->end_date_time;
                            }
                        }
                        else
                        {
                            /*!
                             * No need to go through the loop as Complete Schedule
                             * Depth is not collected
                             */
                            break;
                        }
                    }
                    file_node = file_node->next;
                }
                if(schedule_depth_end_date_time != 0U)
                {
                    schedule_depth_info->schedule_start_date_time =
                                                     schedule_depth_start_date_time;
                    schedule_depth_info->schedule_end_date_time =
                                                       schedule_depth_end_date_time;
                    status = MHSI_INT_STATUS_OK;
                }
                else
                {
                    status = MHSI_INT_STATUS_SCHEDULE_INFO_UNAVAILABLE;
                    MHSI_LOG_INFO1(("Event Schedule is not available"));
                }
            }
            break;

            case MHSI_API_SCHEDULE_INFO_TYPE_GROUP:
            {
                status = MHSI_INT_STATUS_SCHEDULE_INFO_UNAVAILABLE;
                MHSI_LOG_INFO1(("Group Schedule is not available"));
            }
            break;

            default:
            {
                MHSI_LOG_ERROR(("File Type Not Handled %u", schedule_info_type));
            }
            break;
        }

        if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("Failure in UnLocking File Acces Mutex"));
        }
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}

/*******************************************************************************
* Function Name: MHSI_CC_Collection_HandleDependencyNotifications
*******************************************************************************/
/*!
* @brief    Checks whether any dependency notifications have been sent to client
*           for the current list and sends notifications accordingly.
*
 *  \param[in]  is_seg0_complete - true if a complete event segment0 is available.
*
*******************************************************************************/
static void MHSI_CC_Collection_HandleDependencyNotifications(bool is_seg0_complete)
{
    MHSI_CFG_ALL_INFO*                   information;
    MHSI_CC_FL_FILE_INFO*                file_node = NULL;
    uint32_t                             notification_indx;
    MHSI_CC_DEPENDANT_NOTIFICATIONS      *list_notfcn;
    MHSI_CFG_DEPENDENCY_NOTIFICATIONS    cfg_notfcn;
    uint32_t                             dependency_mask = 0U;

    MHSI_QC_DECLARE_FUNCTION("MHSI_CC_Collection_HandleDependencyNotifications");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&information);

    list_notfcn = &f_mhsi_current_file_list_info.dependent_notifications;

    MHSI_LOG_INFO1(("list.num_notifications = %d, cfg.num_notifications %d",
                    list_notfcn->num_notifications,
                    information->num_dependency_notifications));

     /*
     * notifications will always be given in order of appearance in cfg file.
     * Hence start from the last notified index. Also no notification will
     * be sent twice.
     */
    if(list_notfcn->num_notifications < information->num_dependency_notifications)
    {
        if(false == list_notfcn->segment_available)
        {
            list_notfcn->segment_available = is_seg0_complete;
        }

        for(notification_indx = list_notfcn->num_notifications;
            notification_indx < information->num_dependency_notifications;
            notification_indx++)
        {
            cfg_notfcn = information->dependency_notifications[notification_indx];

            MHSI_LOG_INFO1(("list notification_mask = 0x%X, notification = %d",
                            list_notfcn->notification_mask, cfg_notfcn.notification_type));

            /* notify only if not already notified. */
            if(0U == MHSI_IS_STATUS_SET(list_notfcn->notification_mask,
                                        (uint32_t)((uint32_t)1U << cfg_notfcn.notification_type)))
            {
                file_node = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);

                while((file_node != NULL))
                {

                    MHSI_LOG_INFO3(("file_type 0x%X", file_node->file_type));

                    if(MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                       MHSI_CC_INT_FILE_COLLECTED))
                    {
                        dependency_mask |= file_node->file_type;
                    }

                    /* Move to the next Node */
                    file_node = file_node->next;
                }

                MHSI_LOG_INFO1(("dependency_mask = 0x%X, cfg dependency = 0x%X",
                                dependency_mask, cfg_notfcn.dependency));

                /* if all dependencies are satisfied, notify to client */
                if(cfg_notfcn.dependency == (dependency_mask & cfg_notfcn.dependency))
                {
                    /* For extended info notification we should have atleast seg0. */
                    if((false == list_notfcn->segment_available) &&
                       (MHSI_INT_FILE_LIST_STATUS_EXTENDED_INFO_AVAILABLE ==
                                                (MHSI_INT_FILE_LIST_STATUS)cfg_notfcn.notification_type))
                    {
                        MHSI_LOG_INFO1(("Not sending extended info because segment not complete"));
                    }
                    else
                    {
                        MHSI_LOG_INFO1(("Send notification %d to client", cfg_notfcn.notification_type));
                        MHSI_SET_STATUS(list_notfcn->notification_mask,
                                        (uint32_t)((uint32_t)1U << cfg_notfcn.notification_type));
                        list_notfcn->num_notifications++;

                        MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate(
                             (MHSI_INT_FILE_LIST_STATUS)cfg_notfcn.notification_type);
                    }
                }
            }
        }
    }
    MHSI_LOG_FN_EXIT(0);
}

/******************************************************************************
 * Function Name : MHSI_CC_Collection_ScheduleUpdateToListener
 *****************************************************************************/
/*!
 * \brief              Inform Listener about Segment Updates
 *                     1. File collection is notified Segment by Segment
 *                     2. File Deletion is notified File by File
 *                     3. Notify for each file failure immediately
 *                     4. Notify even if one of the file is timed out
 *                     Notify Listener as Timed out if a files fails to acquire.
 *                     Notify Listener as segment updated in the following cases
 *                     Lets say the segment has two files Event, String
 *                     Event        String
 *                     Time Out     Collected
 *                     Collected    Time Out
 *                     Collected    Collected
 *
 *  \param[in]         update_node - the file node details
 *  \param[in]         file_status - collected or deleted
 *  \param[out]        is_seg_updt_notified - has a notification on
 *                     segment update been notified.
 *
 * \pre                Registration should have been done already
 *
 * \post               Informs Listener on Segment Updates
 *
 * Please do not change the below function as it is handling so many use cases
 * and it has many edge cases also covered in notifications even though its big
 * Do not change without prior notification to the designer
 *****************************************************************************/
void MHSI_CC_Collection_ScheduleUpdateToListener(
                                             const MHSI_CC_FL_FILE_INFO*    update_node,
                                             MHSI_CC_FILE_STATUS            file_status,
                                             bool                           *is_seg_updt_notified)
{
    MHSI_CC_FL_FILE_INFO*                file_node = NULL;
    MHSI_CC_FL_FILE_INFO*                prev_file_node = NULL;
    MHSI_CC_FL_FILE_INFO*                next_file_node = NULL;
    MHSI_CC_FL_FILE_INFO*                time_out_node = NULL;
    MHSI_CC_FL_FILE_INFO*                svc_db_node = NULL;

    MHSI_API_SCHEDULE_INFO_EVENT_SEGMENT event_segment;
    MHSI_API_SCHEDULE_INFO_EVENT_TYPE    sch_info_type = MHSI_API_SCHEDULE_INFO_EVENT_TYPE_START;
    MHSI_API_SCHEDULE_INFO_EVENT_TYPE    time_out_sch_info_type = MHSI_API_SCHEDULE_INFO_EVENT_TYPE_START;
    uint32_t                             segment_start_date_time = MHSI_INVALID_TIME;
    uint32_t                             segment_end_date_time = MHSI_INVALID_TIME;
    MHSI_CC_FILE_STATUS                  send_file_status = MHSI_CC_FILE_COLLECTION_STATUS_START;
    char                                 iso_lang_code[MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    bool                                 segment_complete = false;
    bool                                 notify_listener = false;
    bool                                 timeout_notify_listener = false;
    bool                                 exit_from_list = false;
    bool                                 is_service_acq = false;
    bool                                 is_service_binxml_acq = false;
    bool                                 is_service_group_binxml_acq = false;
    MHSI_CFG_ALL_INFO*                   information;
    uint32_t                             svc_db_version = MHSI_INVALID_VERSION_NUMBER;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_ScheduleUpdateToListener");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO2(("update_node->file_type 0x%X file_status %d", update_node->file_type, file_status));

    MHSI_CFG_RetrieveAllInfo(&information);

    file_node = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);

    while((file_node != NULL))
    {
        if(((MHSI_INT_FILE_TYPE_SERVICE_BINXML == update_node->file_type)||
           (MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML == update_node->file_type)) &&
           (file_node->file_type == update_node->file_type))
        {
            if(file_status == MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED)
            {
            (void)MHSI_SetFileCollectionStatus(&(file_node->file_collection_status),
                                           MHSI_CC_INT_FILE_COLLECTION_NOTIFIED);
            }
        }
        file_node = file_node->next;
    }

    file_node = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);

    while((file_node != NULL) && (!exit_from_list))
    {
        MHSI_LOG_INFO3(("update_node->file_type 0x%X file_node->file_type 0x%X",
                                    update_node->file_type,
                                    file_node->file_type));
        next_file_node = file_node->next;
        switch(update_node->file_type)
        {
            case MHSI_INT_FILE_TYPE_SERVICE:
            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
            {
                if(file_node->file_type == MHSI_INT_FILE_TYPE_SERVICE)
                {
                    svc_db_node = file_node;
                    svc_db_version = file_node->version;
                    MHSI_LOG_INFO1(("Service_DB version = %d",svc_db_version));

                    if(((file_status == MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)) &&
                        (MHSI_IS_STATUS_SET(file_node->file_decmp_strategy,
                                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))))
                    {
                        is_service_acq = true;

                        /* We wont check for binxml_schema type because static schema is not encouraged in future */
                        if(((is_service_binxml_acq)||
                           (!(MHSI_IS_STATUS_SET(information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG))))
                           &&
                           ((is_service_group_binxml_acq)||
                           (!(MHSI_IS_STATUS_SET(information->service_db_columns, MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG)))))
                        {
                            notify_listener = true;
                            segment_complete = true;
                            /* Exit from list as we have only one service db file */
                            exit_from_list = true;
                        }
                    }
                    else
                    if(((file_status == MHSI_CC_FILE_COLLECTION_STATUS_DELETED) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_DELETED)))
                       )
                    {
                        notify_listener = true;
                        segment_complete = true;
                        /* Exit from list as we have only one service db file */
                        exit_from_list = true;
                        MHSI_LOG_INFO1(("Notify Service Database to Listner"));
                    }
                    else
                    if ((file_status == MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT) &&
                       (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                          MHSI_CC_INT_FILE_COLLECTION_FAILED)))
                    {
                        time_out_node = file_node;
                        timeout_notify_listener = true;
                        exit_from_list = true;
                        MHSI_LOG_INFO1(("Notify Service Database to Listner"));
                    }
                    else
                    {
                        exit_from_list = true;
                    }
                }
                else if(file_node->file_type == MHSI_INT_FILE_TYPE_SERVICE_BINXML)
                {
                    if(((file_status == MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTION_NOTIFIED))))
                    {
                        is_service_binxml_acq = true;

                        if((is_service_acq)
                        &&
                        ((is_service_group_binxml_acq)||
                        (!(MHSI_IS_STATUS_SET(information->service_db_columns, MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG)))))
                        {
                            notify_listener = true;
                            segment_complete = true;
                            /* Exit from list as we have only one service db file */
                            exit_from_list = true;
                        }
                    }
                    else
                    {
                        exit_from_list = true;
                    }
                }
                else if(file_node->file_type == MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML)
                {
                    if(((file_status == MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTION_NOTIFIED))))
                    {
                        is_service_group_binxml_acq = true;

                        if((is_service_acq)
                        &&
                        ((is_service_binxml_acq)||
                         (!(MHSI_IS_STATUS_SET(information->service_db_columns, MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG)))))
                        {
                            notify_listener = true;
                            segment_complete = true;
                            /* Exit from list as we have only one service db file */
                            exit_from_list = true;
                        }
                    }
                    else
                    {
                        exit_from_list = true;
                    }
                }
                else
                {
                    /* Misra PC Lint*/
                }
            }
            break;

            case MHSI_INT_FILE_TYPE_EVENT:
            case MHSI_INT_FILE_TYPE_STRING:
            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
            {
                if((file_node->file_type == MHSI_INT_FILE_TYPE_EVENT) ||
                   (file_node->file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING) ||
                   (file_node->file_type == MHSI_INT_FILE_TYPE_STRING))
                {
                    if((file_status == MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED) ||
                       (file_status == MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT))
                    {
                        if(segment_end_date_time != file_node->end_date_time)
                        {
                            segment_complete = false;
                            prev_file_node = file_node;
                            segment_start_date_time = file_node->start_date_time;
                            segment_end_date_time = file_node->end_date_time;
                        }
                        else
                        {
                            /*
                             * we should not exit when a segment is completed
                             * as its possible that one of the 1st segment file is not collected
                             * and is collected after acquiring all the files
                             * so, we should proceed here and notify all the segments now
                             */
                            segment_complete = true;
                        }
                        if(MHSI_IS_STATUS_SET(
                                              file_node->file_collection_status,
                                              MHSI_CC_INT_FILE_COLLECTED))
                        {
                            switch(file_node->file_type)
                            {
                                case MHSI_INT_FILE_TYPE_EVENT:
                                {
                                    if(!(MHSI_IS_STATUS_SET(
                                                  file_node->file_collection_status,
                                                  MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
                                    {
                                        MHSI_SET_STATUS(
                                                sch_info_type,
                                                MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC);
                                        notify_listener = true;
                                    }
                                }
                                break;

                                case MHSI_INT_FILE_TYPE_STRING:
                                {
                                    if(!(MHSI_IS_STATUS_SET(
                                                  file_node->file_collection_status,
                                                  MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
                                    {
                                        MHSI_SET_STATUS(
                                                sch_info_type,
                                                MHSI_API_SCHEDULE_INFO_EVENT_TYPE_STRING);
                                        memcpy(iso_lang_code,
                                               file_node->lang,
                                               MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                                        notify_listener = true;
                                    }
                                }
                                break;

                                case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                                {
                                    if(!(MHSI_IS_STATUS_SET(
                                                  file_node->file_collection_status,
                                                  MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
                                    {
                                        MHSI_SET_STATUS(
                                                sch_info_type,
                                                MHSI_API_SCHEDULE_INFO_EVENT_TYPE_RMD_STRING);
                                        memcpy(iso_lang_code,
                                               file_node->lang,
                                               MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                                        notify_listener = true;
                                    }
                                }
                                break;

                                default:
                                {
                                    MHSI_LOG_ERROR(("Not Expected 0x%X", file_node->file_type));
                                }
                                break;
                            }

                            if(((prev_file_node != NULL) &&
                               (MHSI_IS_STATUS_SET(prev_file_node->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTED)) &&
                               (!MHSI_IS_STATUS_SET(prev_file_node->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))||
                               ((MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTED) &&
                                !MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)) &&
                               ((prev_file_node != NULL) &&
                               (MHSI_IS_STATUS_SET(prev_file_node->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTION_FAILED) ||
                                MHSI_IS_STATUS_SET(prev_file_node->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTED)))))
                            {
                                notify_listener = true;
                            }
                            else
                            {
                                notify_listener = false;
                            }
                        }
                        else if(MHSI_IS_STATUS_SET(
                                              file_node->file_collection_status,
                                              MHSI_CC_INT_FILE_COLLECTION_FAILED))
                        {
                            /*
                             * Cross check with time as well to notify time out only for that
                             * specific segment file not for all files which are timed out
                             * as we are not monitoring time out notifications only the updated
                             */
                            if((file_status == MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT) &&
                               (time_out_node == NULL) &&
                               (file_node->file_type == update_node->file_type) &&
                               (file_node->end_date_time == update_node->end_date_time))
                            {
                                switch(file_node->file_type)
                                {
                                    case MHSI_INT_FILE_TYPE_EVENT:
                                    {
                                        MHSI_SET_STATUS(
                                                time_out_sch_info_type,
                                                MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC);
                                    }
                                    break;

                                    case MHSI_INT_FILE_TYPE_STRING:
                                    {
                                        MHSI_SET_STATUS(
                                                time_out_sch_info_type,
                                                MHSI_API_SCHEDULE_INFO_EVENT_TYPE_STRING);
                                        memcpy(iso_lang_code,
                                               file_node->lang,
                                               MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                                    }
                                    break;

                                    case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                                    {
                                        MHSI_SET_STATUS(
                                                time_out_sch_info_type,
                                                MHSI_API_SCHEDULE_INFO_EVENT_TYPE_RMD_STRING);
                                        memcpy(iso_lang_code,
                                               file_node->lang,
                                               MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                                    }
                                    break;

                                    default:
                                    {
                                        MHSI_LOG_ERROR(("Not Expected 0x%X", file_node->file_type));
                                    }
                                    break;
                                }
                                time_out_node = file_node;
                                timeout_notify_listener = true;
                            }
                            if((prev_file_node != NULL) &&
                               MHSI_IS_STATUS_SET(prev_file_node->file_collection_status,
                                                  MHSI_CC_INT_FILE_COLLECTED) &&
                               !(MHSI_IS_STATUS_SET(
                                                  prev_file_node->file_collection_status,
                                                  MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
                            {
                                notify_listener = true;
                            }
                            else
                            {
                                notify_listener = false;
                            }
                        }
                        else
                        {
                            notify_listener = false;
                            /*
                             * Do not exit untill you find the timed out file
                             * as the failed file has to be notified immediately
                             * irrespective of the previous file state
                             */
                            if((file_status == MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT) &&
                               (time_out_node == NULL))
                            {
                                exit_from_list = false;
                                MHSI_LOG_INFO3(("Proceed further"
                                                "as to reach the timed out file"));
                            }
                            else
                            {
                                exit_from_list = true;
                                MHSI_LOG_INFO3(("Could not Proceed further"
                                                "as one of the file before this segment is not collected"
                                                "This is for matching Get File Request"));
                            }
                        }
                    }
                    /*
                     * If the file is deleted inform to listener immediately.
                     */
                    else if(file_status == MHSI_CC_FILE_COLLECTION_STATUS_DELETED)
                    {
                        if(file_node->end_date_time == update_node->end_date_time)
                        {
                            if(segment_end_date_time != file_node->end_date_time)
                            {
                                segment_start_date_time = file_node->start_date_time;
                                segment_end_date_time = file_node->end_date_time;
                            }

                            if(MHSI_IS_STATUS_SET(
                                                  file_node->file_collection_status,
                                                  MHSI_CC_INT_FILE_DELETED))
                            {
                                switch(file_node->file_type)
                                {
                                    case MHSI_INT_FILE_TYPE_EVENT:
                                    {
                                        if(MHSI_IS_STATUS_SET(
                                                      file_node->file_collection_status,
                                                      MHSI_CC_INT_FILE_COLLECTION_NOTIFIED))
                                        {
                                            MHSI_SET_STATUS(
                                                    sch_info_type,
                                                    MHSI_API_SCHEDULE_INFO_EVENT_TYPE_BASIC);
                                            notify_listener = true;
                                            send_file_status = file_status;
                                        }
                                    }
                                    break;

                                    case MHSI_INT_FILE_TYPE_STRING:
                                    {
                                        if(MHSI_IS_STATUS_SET(
                                                      file_node->file_collection_status,
                                                      MHSI_CC_INT_FILE_COLLECTION_NOTIFIED))
                                        {
                                            MHSI_SET_STATUS(
                                                    sch_info_type,
                                                    MHSI_API_SCHEDULE_INFO_EVENT_TYPE_STRING);
                                            memcpy(iso_lang_code,
                                                   file_node->lang,
                                                   MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                                            notify_listener = true;
                                            send_file_status = file_status;
                                        }
                                    }
                                    break;

                                    case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                                    {
                                        if(MHSI_IS_STATUS_SET(
                                                      file_node->file_collection_status,
                                                      MHSI_CC_INT_FILE_COLLECTION_NOTIFIED))
                                        {
                                            MHSI_SET_STATUS(
                                                    sch_info_type,
                                                    MHSI_API_SCHEDULE_INFO_EVENT_TYPE_RMD_STRING);
                                            memcpy(iso_lang_code,
                                                   file_node->lang,
                                                   MHSI_API_ISO_LANGUAGE_CODE_NUMBER_CHARS);
                                            notify_listener = true;
                                            send_file_status = file_status;
                                        }
                                    }
                                    break;

                                    default:
                                    {
                                        MHSI_LOG_ERROR(("Not Expected 0x%X", file_node->file_type));
                                    }
                                    break;
                                }
                                /*
                                 * This is to check whether all the current segment
                                 * files are deleted or not. If deleted listener should
                                 * be notified.
                                 */
                                if((next_file_node == NULL) ||
                                   (segment_end_date_time != next_file_node->end_date_time))
                                {
                                    segment_complete = true;
                                    exit_from_list  = true;
                                }
                            }
                            else
                            {
                                /*!
                                 * Exit because a file in a segment is not deleted.
                                 * If it is deleted it will be taken care in above Loop.
                                 */
                                /* Making sure that listener will not be notified */
                                notify_listener = false;
                                exit_from_list  = true;
                                MHSI_LOG_INFO3(("Could not Inform Listener as all "
                                                "files in the segment are not deleted"));
                            }
                        }
                        /*
                         * Else: The files in the list are not of the segment
                         *       deleted.
                         */
                    }
                    else
                    {
                        /* To avoid Misra warning (Rule 14.10) */
                    }
                }
            }
            break;

            case MHSI_INT_FILE_TYPE_GROUP:
            case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
            {
                if(file_node->file_type == update_node->file_type)
                {
                    if(((file_status == MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)))||
                       ((file_status == MHSI_CC_FILE_COLLECTION_STATUS_DELETED) &&
                        (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_DELETED)))
                       )
                    {
                        notify_listener = true;
                        segment_complete = true;
                        /* Exit from list as we have only one group db file */
                        exit_from_list = true;
                    }
                    else
                    if ((file_status == MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT) &&
                       (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                          MHSI_CC_INT_FILE_COLLECTION_FAILED)))
                    {
                        time_out_node = file_node;
                        timeout_notify_listener = true;
                        exit_from_list = true;
                    }
                    else
                    {
                        /* To avoid Misra warning (Rule 14.10) */
                    }
                    MHSI_LOG_INFO1(("Notify Group Database to Listner"));
                }
                if ((true == notify_listener) && (MHSI_CC_FILE_COLLECTION_STATUS_DELETED == file_status))
                {
                    send_file_status = file_status;
                }
            }
            break;

            default:
            {
                MHSI_LOG_INFO3(("File Type Not Handled 0x%X", update_node->file_type));
            }
            break;
        }

        MHSI_LOG_INFO2(("Notify %u segment_complete %u time_out_node 0x%X time_out_node %u",
                            notify_listener,
                            segment_complete,
                            time_out_node,
                            timeout_notify_listener));
        if(((notify_listener) && (segment_complete)) || (time_out_node))
        {
             /* Time out should be notified for each file immediately */
            if(time_out_node && timeout_notify_listener)
            {
                event_segment.epoch_start_date_time = segment_start_date_time;
                event_segment.event_type = time_out_sch_info_type;
                event_segment.epoch_end_date_time = segment_end_date_time;
                /*
                 * use send_file_status inorder to avoid modifications to
                 * the file status given by colection
                 */
                send_file_status = file_status;
                MHSI_LOG_INFO1(("Inform Listener on Timeout %s file_status %u DT %u",
                                 time_out_node->filename,
                                 send_file_status,
                                 update_node->end_date_time));

                /* There are separate listener for service acquisition therefore
                   Separate notifications is required */
                if ((update_node->file_type == MHSI_INT_FILE_TYPE_SERVICE) ||
                    (update_node->file_type == MHSI_INT_FILE_TYPE_SERVICE_BINXML)||
                    (update_node->file_type == MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML))
                {
                    MHSI_CC_ServiceAcquisitionUpdateToListener(send_file_status,
                                                               svc_db_version);
                }
                else
                {
                    MHSI_CC_ScheduleUpdateToListenerOnSegmentUpdate(update_node->file_type,
                                                                   iso_lang_code,
                                                                   send_file_status,
                                                                   &event_segment,
                                                                   timeout_notify_listener);
                }
                timeout_notify_listener = false;
            }
            /*!
             * This will be the one starts notifying for all
             * segments further from the current segment
             * No need of resetting if the files are deleted
             */
            if(notify_listener)
            {
                if((file_status == MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED) ||
                   (file_status == MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT))
                {
                    /*
                     * use send_file_status inorder to avoid modifications to
                     * the file status given by colection
                     */
                    send_file_status = MHSI_CC_FILE_COLLECTION_STATUS_UPDATED;
                }


                /* Separate listeners are registered for service acquisition,
                   therefore update them separately */
                if ((update_node->file_type == MHSI_INT_FILE_TYPE_SERVICE) ||
                    (update_node->file_type == MHSI_INT_FILE_TYPE_SERVICE_BINXML)||
                    (update_node->file_type == MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML))
                {
                    if((MHSI_IS_STATUS_SET(svc_db_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)) &&
                       (!MHSI_IS_STATUS_SET(svc_db_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)) &&
                       (MHSI_IS_STATUS_SET(svc_db_node->file_decmp_strategy,
                                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
                    {
                        (void)MHSI_SetFileCollectionStatus(
                                     &(svc_db_node->file_collection_status),
                                     MHSI_CC_INT_FILE_COLLECTION_NOTIFIED);

                        send_file_status = file_status;

                        (void)MHSI_SetFileCollectionStatus(
                                     &(svc_db_node->file_collection_status),
                                     MHSI_CC_INT_FILE_COLLECTION_NOTIFIED);

                        MHSI_LOG_INFO1(("Inform Listener on Service Acquisition, file_status %u version %u",
                                         send_file_status,
                                         svc_db_version));
                        MHSI_CC_ServiceAcquisitionUpdateToListener(send_file_status,
                                                                   svc_db_version);
                    }
                }
                else
                {
                    /*!
                     * Check for Prev and current node is avilable or not, then only
                     * make this as notified. Because for group Prev is not available
                     */
                    if((NULL != prev_file_node) &&
                       (MHSI_IS_STATUS_SET(prev_file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)) &&
                       (!MHSI_IS_STATUS_SET(prev_file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
                    {
                        (void)MHSI_SetFileCollectionStatus(
                                     &(prev_file_node->file_collection_status),
                                     MHSI_CC_INT_FILE_COLLECTION_NOTIFIED);
                    }
                    if((MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)) &&
                       (!MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTION_NOTIFIED)))
                    {
                        (void)MHSI_SetFileCollectionStatus(
                                     &(file_node->file_collection_status),
                                     MHSI_CC_INT_FILE_COLLECTION_NOTIFIED);
                    }

                    /* Inform Listeners on each Segment Updates */
                    event_segment.event_type = sch_info_type;
                    event_segment.epoch_start_date_time = segment_start_date_time;
                    event_segment.epoch_end_date_time = segment_end_date_time;

                    MHSI_LOG_INFO1(("Inform Listener on Segment Update file_status %u DT %u",
                                     send_file_status,
                                     update_node->end_date_time));

                    MHSI_CC_ScheduleUpdateToListenerOnSegmentUpdate(update_node->file_type,
                                                                   iso_lang_code,
                                                                   send_file_status,
                                                                   &event_segment,
                                                                   notify_listener);
                    if(NULL != is_seg_updt_notified)
                    {
                        *is_seg_updt_notified = true;
                    }
                }
            }
        }
        else
        {
            MHSI_LOG_INFO3(("Do not Notify Listener Notify %u Segment_Complete %u exit_from_list %u",
                             notify_listener,
                             segment_complete,
                             exit_from_list));
        }
        /* Move to the next Node */
        file_node = file_node->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_IsRequestedFileAvailableForQC
 *****************************************************************************/
 /*!
 *  \brief         This function checks if the file requested by QC is available
 *                 and returns the pointer to the file info if available
 *
 *  \param[in]     mhsi_get_file_info : File info requested by QC
 *  \param[in]     file_to_be_retrieved : file pointer for the requested file
 *  \param[out]    file_index_no : the index of the file
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *                 MHSI_INT_STATUS_FILE_FAILED - If the requested file is timed
 *                  out and prev and current are not failed. Can be returned
 *                  either requested by date time or index.
 *                 MHSI_INT_STATUS_FILE_NOT_FOUND - Requested File is not in List,
 *                  Either 0th segment File or Last Segment File will be returned
 *                  if file requested is date time based. File should not be
 *                  returned if the request is by Index
 *                 MHSI_INT_STATUS_FILE_PREVIOUS_NOT_COLLECTED - Previous Segment
 *                  Files are not Collected, File should not be returned
 *                 MHSI_INT_STATUS_FILE_NOT_COLLECTED - File requested is not
 *                  Collected, File should not be returned.
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_IsRequestedFileAvailableForQC(
                                     MHSI_CC_FL_FILE_INFO**  file_to_be_retrieved,
                                     const MHSI_CC_GET_FILE* mhsi_get_file_info,
                                     uint32_t *file_index_no)
{
    MHSI_CC_FL_FILE_INFO* collection_file_ptr = NULL;
    /*
     * This is to store the segment node to return if nothing matches and the
     * requested time is more than the list end time
     */
    MHSI_CC_FL_FILE_INFO* last_segment_file_ptr = NULL;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_NOT_OK;
    uint32_t              file_index = 0U;
    uint32_t              first_file_in_segment_time = 0U;
    uint32_t              requested_date_time = 0U;
    bool                  check_for_segment_complete = false;
    bool                  file_found = false;
    bool                  previous_or_current_segment_fail = false;
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    char preferred_lang[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS] ={0};
#endif
    char lang[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int indicator = 0;
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    MHSI_DECLARE_FUNCTION("MHSI_CC_IsRequestedFileAvailableForQC");
    MHSI_LOG_FN_ENTRY();

    collection_file_ptr =
            (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);

#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    MHSI_CC_GetPrefLanguage(preferred_lang);
#endif
    /*
     * Loop should fail either the list becomes NULL or if any of the file in a
     * segment is not collected.
     */
    while((collection_file_ptr != NULL) && (!previous_or_current_segment_fail))
    {
        MHSI_LOG_INFO1(("%s S %u E %u Typ 0x%X DS 0x%X cs 0x%X GT 0x%X RT %u DT %u Ptr 0x%X",
                                collection_file_ptr->filename,
                                collection_file_ptr->start_date_time,
                                collection_file_ptr->end_date_time,
                                collection_file_ptr->file_type,
                                collection_file_ptr->file_decmp_strategy,
                                collection_file_ptr->file_collection_status,
                                mhsi_get_file_info->file_type,
                                mhsi_get_file_info->request_type,
                                mhsi_get_file_info->file_details.date_and_time,
                                collection_file_ptr));

        /*
         * Handling the requested file type
         */
        switch(mhsi_get_file_info->file_type)
        {
            case MHSI_INT_FILE_TYPE_SERVICE:
            case MHSI_INT_FILE_TYPE_GROUP:
            case MHSI_INT_FILE_TYPE_EVENT_BINXML:
            case MHSI_INT_FILE_TYPE_GROUP_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
            case MHSI_INT_FILE_TYPE_STATIC_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
            {
                if((mhsi_get_file_info->file_type == collection_file_ptr->file_type) &&
                   (MHSI_IS_STATUS_SET(collection_file_ptr->file_collection_status, MHSI_CC_INT_FILE_COLLECTED)))
                {
                    file_found = true;
                    *file_to_be_retrieved = collection_file_ptr;
                    file_index++;
                    status = MHSI_INT_STATUS_OK;
                    MHSI_LOG_INFO3(("The requested file found 0x%X", *file_to_be_retrieved));
                }
            }
            break;

            case MHSI_INT_FILE_TYPE_EVENT:
            case MHSI_INT_FILE_TYPE_STRING:
            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
            case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
            case MHSI_INT_FILE_TYPE_STATIC:
            case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
            {
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
                if((collection_file_ptr->file_type == MHSI_INT_FILE_TYPE_STRING) &&
                    (mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_STRING) &&
                    (mhsi_get_file_info->file_type == collection_file_ptr->file_type))
                {
                    if(collection_file_ptr->lang[0] == preferred_lang[0] &&
                        collection_file_ptr->lang[1] == preferred_lang[1] &&
                        collection_file_ptr->lang[2] == preferred_lang[2])
                    {
                        file_index++;
                    }
                    else
                    {
                        collection_file_ptr = collection_file_ptr->next;
                        continue;
                    }
                }
                else
#endif
                {
                    if((MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true) &&
                       (collection_file_ptr->file_type == MHSI_INT_FILE_TYPE_STRING) &&
                       (mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_STRING))
                    {
                        if (mhsi_get_file_info->lang_type == MHSI_INT_FILE_TYPE_LANG_DEFAULT)
                        {
                            MHSI_CC_GetDefaultLanguage(lang);
                        }
                        else
                        {
                            MHSI_CC_GetPrefLanguage(lang);
                        }
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        if(ERR_IS_OK(strncmp_s((const char *)lang, strnlen_s(lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS),
                           (const char *)collection_file_ptr->lang, strnlen_s(collection_file_ptr->lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS), &indicator)) &&
                           (indicator == 0))
#else
                        if(strncmp((const char*)lang, (const char*)collection_file_ptr->lang, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS-1)) == 0)
#endif
                        {
                            file_index++;
                        }
                        else
                        {
                            collection_file_ptr = collection_file_ptr->next;
                            continue;
                        }
                    }
                    else
                    {
                        /* This is to return the file index, which will be used by QC to avoid index calls to CC */
                        if(mhsi_get_file_info->file_type == collection_file_ptr->file_type)
                        {
                            file_index++;
                        }
                    }
                }
                switch(mhsi_get_file_info->request_type)
                {
                    case MHSI_INT_FILE_INFO_BASED_ON_DATE_TIME:
                    {
                        /*
                         * The below condition is to return the file if QC
                         * requests for a time which is before 0th segment.
                         * And also it handles only for event & string files,
                         * which may need to enhanced in future if required.
                         */
                        if(!requested_date_time &&
                              (((mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_EVENT) ||
                                (mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING) ||
                                (mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_STRING)) &&
                               ((collection_file_ptr->file_type == MHSI_INT_FILE_TYPE_EVENT) ||
                                (collection_file_ptr->file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING) ||
                                (collection_file_ptr->file_type == MHSI_INT_FILE_TYPE_STRING))))
                        {
                            if(mhsi_get_file_info->file_details.date_and_time
                                                                < collection_file_ptr->start_date_time)
                            {
                                requested_date_time = collection_file_ptr->start_date_time;
                                status = MHSI_INT_STATUS_FILE_NOT_FOUND;
                            }
                            else
                            {
                                requested_date_time = mhsi_get_file_info->file_details.date_and_time;
                            }
                        }
                        /*
                         * Requested file date time should match with the one in
                         * file list & should be of same file type & also should
                         * be collected.
                         */
                        if((requested_date_time >=
                                            collection_file_ptr->start_date_time) &&
                           (requested_date_time <
                                            collection_file_ptr->end_date_time))
                        {
                            if(mhsi_get_file_info->file_type == collection_file_ptr->file_type)
                            {
                                if(MHSI_IS_STATUS_SET(
                                               collection_file_ptr->file_collection_status,
                                               MHSI_CC_INT_FILE_COLLECTED))
                                {
                                    file_found = true;
                                    *file_to_be_retrieved = collection_file_ptr;
                                    if(status != MHSI_INT_STATUS_FILE_NOT_FOUND)
                                    {
                                        status = MHSI_INT_STATUS_OK;
                                    }
                                    MHSI_LOG_INFO3(("The requested file found 0x%X", *file_to_be_retrieved));
                                }
                                else
                                {
                                    /* Failed should be returned only if the requested file has failed */
                                    if(MHSI_IS_STATUS_SET(collection_file_ptr->file_collection_status,
                                                                             MHSI_CC_INT_FILE_COLLECTION_FAILED))
                                    {
                                        previous_or_current_segment_fail = true;
                                        status = MHSI_INT_STATUS_FILE_FAILED;
                                        break;
                                    }
                                }
                            }
                        }
                        else
                        {
                            if(mhsi_get_file_info->file_type == collection_file_ptr->file_type)
                            {
                                last_segment_file_ptr = collection_file_ptr;
                                MHSI_LOG_INFO3(("Finding Requested file 0x%X coll_sta 0x%X",
                                                 last_segment_file_ptr,
                                                 last_segment_file_ptr->file_collection_status));
                            }
                        }
                        /*!
                          * The below condition is to make sure not to give file
                          * to QC until all the previous and current segment
                          * files are acquired
                          */
                        if(requested_date_time >= collection_file_ptr->start_date_time)
                        {
                            /*
                             * If any file in current or in previous segment is
                             * not collected then do not give the file to QC.
                             * The file of the same segment can be in failed or
                             * collected state.
                             */
                            if((MHSI_IS_STATUS_SET(
                                           collection_file_ptr->file_collection_status,
                                           MHSI_CC_INT_FILE_COLLECTED)) ||
                                (MHSI_IS_STATUS_SET(
                                            collection_file_ptr->file_collection_status,
                                            MHSI_CC_INT_FILE_COLLECTION_FAILED)))
                            {
                                if(first_file_in_segment_time != collection_file_ptr->end_date_time)
                                {
                                    MHSI_LOG_INFO3(("First file in a Segment"));
                                    first_file_in_segment_time = collection_file_ptr->end_date_time;
                                    check_for_segment_complete = true;
                                }
                                else
                                {
                                    MHSI_LOG_INFO3(("One segment completed"));
                                    check_for_segment_complete = false;
                                }
                            }
                            else
                            {
                                /*
                                 * Stop finding file is to exit the loop
                                 */
                                previous_or_current_segment_fail = true;
                                if((requested_date_time >=
                                                    collection_file_ptr->start_date_time) &&
                                   (requested_date_time <
                                                    collection_file_ptr->end_date_time))
                                {
                                    /*
                                     * Not collected to be returned only if any of the
                                     * requested segment file is not collected
                                     */
                                    status = MHSI_INT_STATUS_FILE_NOT_COLLECTED;
                                }
                                else
                                {
                                    /*
                                     * Previous wil be returned only when the previous
                                     * segment files are not collected to the requested
                                     */
                                    status = MHSI_INT_STATUS_FILE_PREVIOUS_NOT_COLLECTED;
                                }
                                MHSI_LOG_INFO2(("Previous or Current Segement file is not collected:"
                                                "So File will not be returned coll sta 0x%X",
                                                collection_file_ptr->file_collection_status));
                            }
                        }
                    }
                    break;

                    case MHSI_INT_FILE_INFO_BASED_ON_KEY:
                    {
                        if(IS_KEY_WITHIN_SEGMENT_BOUNDARY(mhsi_get_file_info->file_details.key,
                                                          collection_file_ptr->key_start,
                                                          collection_file_ptr->key_end,
                                                          mhsi_get_file_info->file_type))
                        {
                            if((mhsi_get_file_info->file_type == collection_file_ptr->file_type) &&
                                (MHSI_IS_STATUS_SET(
                                               collection_file_ptr->file_collection_status,
                                               MHSI_CC_INT_FILE_COLLECTED)))
                            {
                                file_found = true;
                                *file_to_be_retrieved = collection_file_ptr;
                                status = MHSI_INT_STATUS_OK;
                                MHSI_LOG_INFO3(("The requested file found 0x%X", *file_to_be_retrieved));
                            }
                        }
                        /*!
                          * The below condition is to make sure not to give a file
                          * to QC until all the previous and current segment
                          * files are acquired
                          */
                        if((MHSI_IS_STATUS_SET(
                                       collection_file_ptr->file_collection_status,
                                       MHSI_CC_INT_FILE_COLLECTED)) ||
                            (MHSI_IS_STATUS_SET(
                                        collection_file_ptr->file_collection_status,
                                        MHSI_CC_INT_FILE_COLLECTION_FAILED)))
                        {
                            if(first_file_in_segment_time != collection_file_ptr->end_date_time)
                            {
                                MHSI_LOG_INFO3(("First file in a Segment"));
                                first_file_in_segment_time = collection_file_ptr->end_date_time;
                                check_for_segment_complete = true;
                            }
                            else
                            {
                                MHSI_LOG_INFO3(("One segment completed"));
                                check_for_segment_complete = false;
                            }
                        }
                        else
                        {
                            previous_or_current_segment_fail = true;
                            MHSI_LOG_INFO2(("Previous or Current Segement file is not collected:"
                                            "So File will not be returned coll sta 0x%X",
                                            collection_file_ptr->file_collection_status));
                            status = MHSI_INT_STATUS_FILE_NOT_COLLECTED;
                        }
                    }
                    break;

                    case MHSI_INT_FILE_INFO_BASED_ON_INDEX:
                    {
                        /*
                         * The index of the requested file type has to be returned
                         * Ex: If 3 string Files are present. If the reuqested
                         * index is 2 and file type is String. Then the 2nd string
                         * file in the string files has to be returned.
                         */
                        if(mhsi_get_file_info->file_type == collection_file_ptr->file_type)
                        {
                            /*
                             * This is to return as NOT_FOUND if the file index requested is not in the list
                             */
                            status = MHSI_INT_STATUS_FILE_NOT_FOUND;
                        }

                        if((mhsi_get_file_info->file_details.file_index == file_index) &&
                           (!file_found))
                        {
                            if(MHSI_IS_STATUS_SET(
                                                   collection_file_ptr->file_collection_status,
                                                   MHSI_CC_INT_FILE_COLLECTED))
                            {
                                if (mhsi_get_file_info->file_type != collection_file_ptr->file_type)
                                {
                                    MHSI_LOG_ERROR(("Preventing returning file of type %u instead of type %u", collection_file_ptr->file_type, mhsi_get_file_info->file_type));
                                }
                                else
                                {
                                    file_found = true;
                                    *file_to_be_retrieved = collection_file_ptr;
                                    status = MHSI_INT_STATUS_OK;
                                    MHSI_LOG_INFO3(("Requested File Found"));
                                    MHSI_LOG_INFO3(("The requested file found 0x%X", *file_to_be_retrieved));
                                }
                            }
                            else
                            {
                                if(MHSI_IS_STATUS_SET(collection_file_ptr->file_collection_status,
                                                                         MHSI_CC_INT_FILE_COLLECTION_FAILED))
                                {
                                    previous_or_current_segment_fail = true;
                                    status = MHSI_INT_STATUS_FILE_FAILED;
                                    break;
                                }
                            }
                        }
                        if(file_index <= mhsi_get_file_info->file_details.file_index)
                        {
                            if((mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_EVENT) ||
                               (mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING) ||
                               (mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_STRING))
                            {
                                if((MHSI_IS_STATUS_SET(
                                               collection_file_ptr->file_collection_status,
                                               MHSI_CC_INT_FILE_COLLECTED)) ||
                                    (MHSI_IS_STATUS_SET(
                                                collection_file_ptr->file_collection_status,
                                                MHSI_CC_INT_FILE_COLLECTION_FAILED)))
                                {
                                    if(first_file_in_segment_time != collection_file_ptr->end_date_time)
                                    {
                                        MHSI_LOG_INFO3(("First file in a Segment"));
                                        first_file_in_segment_time = collection_file_ptr->end_date_time;
                                        check_for_segment_complete = true;
                                    }
                                    else
                                    {
                                        MHSI_LOG_INFO3(("One segment completed"));
                                        check_for_segment_complete = false;
                                    }
                                }
                                else
                                {
                                    previous_or_current_segment_fail = true;
                                    if(mhsi_get_file_info->file_details.file_index == file_index)
                                    {
                                        status = MHSI_INT_STATUS_FILE_NOT_COLLECTED;
                                    }
                                    else
                                    {
                                        status = MHSI_INT_STATUS_FILE_PREVIOUS_NOT_COLLECTED;
                                    }
                                    MHSI_LOG_INFO2(("Previous or Current Segement file is not collected: "
                                                                    "So File will not be returned"));
                                }
                            }
                            else
                            {
                                /* The requested file is not a Event / String File  */
                                MHSI_LOG_INFO3(("Requested File is not Evt/Stg File"));
                            }
                        }
                        else
                        {
                            /* Requested File is not under the requested File index */
                           MHSI_LOG_INFO3(("File will not be found"));
                        }
                    }
                    break;

                    default:
                    {
                        MHSI_LOG_ERROR(("Request type is not handled"));
                        status = MHSI_INT_STATUS_INVALID_PARAMETER;
                    }
                    break;
                }
            }
            break;

            default:
            {
                MHSI_LOG_ERROR(("Invalid File Type %d", mhsi_get_file_info->file_type));
            }
            break;
        }

        MHSI_LOG_INFO2(("previous_or_current_segment_fail %u check_for_segment_complete %u file_found %u",
                            previous_or_current_segment_fail,
                            check_for_segment_complete,
                            file_found));
        /* Check this only if the requested file matches */
        if((!previous_or_current_segment_fail))
        {
            /*
             * If the we have come through all the files in a segment and the file
             * is found, then only return the file.
             */
            if((!check_for_segment_complete) && (file_found))
            {
                *file_index_no = file_index;
                MHSI_LOG_INFO2(("File requested is available"));
                break;
            }
            else
            {
                /* RMD DBs have lesser priority than event and string DBs. Also it is not being considered as a segment.
                 * So no need for check_for_segment_complete to update the file_index_no */
                 if(file_found &&  (mhsi_get_file_info->file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING))
                 {
                     *file_index_no = file_index;
                     break;
                 }
                MHSI_LOG_INFO2(("Checking for the segment complete:"));
                /*!
                 * Should go and check for Segment complete if the file matches
                 * Or need to loop around as the file is not fouind yet
                 */
            }
        }
        /* Move to next node */
        collection_file_ptr = collection_file_ptr->next;
    }

    /*
     * The below condition is to return the last segment file if the requested
     * file time is more than the last one. last_segment_file_ptr is assigned
     * only when the file is requested by date time
     */
    if((last_segment_file_ptr != NULL) &&
       (!file_found && !previous_or_current_segment_fail))
    {
        /* The below condition is to return the file only when it is collected */
        if(MHSI_IS_STATUS_SET(last_segment_file_ptr->file_collection_status,
                                    MHSI_CC_INT_FILE_COLLECTED) &&
           (requested_date_time > last_segment_file_ptr->end_date_time))
        {
            /* Update Index, Node accordingly: Index must be the last Index only */
            *file_to_be_retrieved = last_segment_file_ptr;
            *file_index_no = file_index;
            status = MHSI_INT_STATUS_FILE_NOT_FOUND;
            MHSI_LOG_INFO1(("Returning the last segment file node, as nothing has been found Index %u", *file_index_no));
        }
    }

    if( MHSI_INT_INVALID_NUMBER ==  *file_index_no)
    {
        MHSI_LOG_ERROR(("ERROR in Request processing as Invalid File index number"));
    }

    if(*file_to_be_retrieved != NULL)
    {
        if(!MHSI_CC_PARTITION_IsPartitionAvailable((*file_to_be_retrieved)->storage_partition_indx))
        {
            MHSI_LOG_WARN(("File %s can not be used for query since partition %d is un-available",
                           (*file_to_be_retrieved)->filename,
                           (*file_to_be_retrieved)->storage_partition_indx));

            *file_to_be_retrieved = NULL;
            status = MHSI_INT_STATUS_NOT_OK;

            MHSI_CC_PARTITION_DumpDetails();
        }
    }

    MHSI_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_DeleteCurrentListRequiredFilesToGainMemory
 *****************************************************************************/
 /*!
 *  \brief         Enough memory was not available for updates so some files were
 *                 marked to be deleted from the current list to gain memory.
 *                 This function deletes such files from the current list once
 *                 the file access for the same is stopped by QC
 *
 *  \param[in]     current_list - current list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           QC access stopped for the required files.
 *
 *  \post          Delete the required files to gain memory.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_DeleteCurrentListRequiredFilesToGainMemory(
                    const MHSI_LIST_INFO *current_list)
{
    MHSI_CC_FL_FILE_INFO*   file_node;
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_DeleteCurrentListRequiredFilesToGainMemory");
    MHSI_LOG_FN_ENTRY();

    file_node = (void *)current_list->mhsi_file_list.head;
    while(file_node != NULL)
    {
        partition_mem_info =
            &(current_list->partitions_list.partition_mem_info[file_node->storage_partition_indx]);

        /* Delete the files to gain memory */
        if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY)
        {
            if(!(MHSI_IS_STATUS_SET(
                             file_node->qc_access_info,
                             MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)))
            {

                status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                file_node,
                                                true,
                                                true);

                if(status == MHSI_INT_STATUS_OK)
                {
                    MHSI_CC_UpdateFileStatusToClients(file_node,
                                                      MHSI_CC_FILE_COLLECTION_STATUS_DELETED);

                    if(MHSI_IS_STATUS_SET(
                               file_node->file_decmp_strategy,
                               MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                    {
                        /* Update the used file memory after deleting the file*/
                        partition_mem_info->file_storage_memory_used -= file_node->decompressed_size;
                    }
                    else
                    {
                        /* Update the file memory after deleting the file*/
                        partition_mem_info->file_storage_memory_used -= file_node->compressed_size;

                        if(
                            MHSI_IS_STATUS_SET(
                                           file_node->file_decmp_strategy,
                                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
                        {
                            MHSI_RESET_STATUS(
                                    file_node->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

                            /*!
                             * This File is not kept always decompressed. So, we need to
                             * update the the reserved & additional memory used
                            */
                            (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
                            partition_mem_info->reserv_addi_mem_used -=
                                         file_node->decompressed_size;
                            (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);
                        }
                    }
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_START;
                }
            }
            else
            {
                MHSI_LOG_ERROR(("How come the file %s is locked qc access info %d",
                                  file_node->cmp_storage_filename,
                                  file_node->qc_access_info));
            }
        }
        file_node = file_node->next;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/* ---------------Full Schedule Update ------------------------------*/
/*
 * Mark all the files in the updation list as "To Be collected"
 *
 * MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
 *      Stop the current list loading if it is loading
 *
 * MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY -
 *      If memory available to go for updates for all/ some files lying in the minimum depth
 *      range   Next sequence - MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST
 *      If enough memory can be gained by releasing file locked by QC or releasing locked
 *      files along with deleting some of the current list files, release the
 *      the locked files : Next sequence - MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY
 *      If memory is not available      Next sequence -
 *      MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY
 *
 * MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY -
 *      Decide if releasing the files can gain enough memorty for update.If not
 *      decide the files to be deleted additionally from the current list to gain memory
 *      Next Sequence - MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS
 *
 * MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY -
 *      a. Mark current list files lying in max depth range.to be deleted to gain memory
 *         If this is not enough go to step (b)
 *      b. check if memory can be gained by atleast keeping the
 *         same number of segments in Current and update list.
 *     Next sequence - MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS
 *
 * MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS -
 *      a. If the files marked to be deleted are locked by QC or files that are
 *         marked to be released for gaining memory for updates, request QC to
 *         release the same. Once all the files are released
 *     Next sequence - MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY
 *
 * MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY -
 *       Delete the files marked to be deleted for gaining memory
 *       Next sequence - MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
 *
 * MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST -
 *      a.Start the fie acquisition for files marked as "To Be collected".
 *      b.Once the file acquisition is completed, if the all the files lying in
 *        the range of minimum depth are not acquired   Next sequence -
 *        MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
 *        If all the file acquisition for the minimunm depth is completed   Next
 *        sequence  - MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS
 *
 * MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS -
*       Once the updated files lying in the minimum depth are collected, so the
*       updation list should be marked as the current list. For this
*       stop the current list QC access if any.
*       Once the QC access is stopped   Next sequence - MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST
 *
 * MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST -
*       Delete the current list   Next sequence - MHSI_CC_UPDATION_STATE_MOVE_LIST_FROM_UPDATION_TO_CURRENT
 *
 * MHSI_CC_UPDATION_STATE_MOVE_LIST_FROM_UPDATION_TO_CURRENT
 *      Move the the Updation list to the current list.
 *      Inform QC about the file collection status
 *      Next sequence - MHSI_CC_UPDATION_STATE_COMPLETE
 *
 * MHSI_CC_UPDATION_STATE_COMPLETE -
 * Updated Files lying in the range of minimum depth collection completed
 * Start collecting the remaining set of files from the current list
 */
/* ------------------------------------------------------------------------*/

/* ---------------Partial  Schedule Update ------------------------------*/
/*
*   If the update is only due to increase in the schedule depth then add the
*   nodes in th current list for the newly added files
*   Next sequence - MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST otherwise
*   Next sequence - MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
*
* MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY -
*      a.if free memory available to acquire atleast one segment
*        Next sequence - MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST
*      b.If memory is not available even for acquiring one segment and if
*        file loader is not stopped
*        Next sequence - MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
*      c.If memory is not available even for acquiring one segment and if
*        file loader is already stopped check if enough memory gained by releasing files
*        locked by QC.
         Next Sequence - MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY
*      d.If memory is not available even for acquiring one segment and if
*        file loader is already stopped
*        Next sequence - MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY
*
* MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
*      Stop the current list loading if it is loading.
*      Once stopped move to Next sequence - MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
*
* MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY -
*      Decide if releasing the files can gain enough memorty for update.If not
*      decide the files to be deleted additionally from the current list to gain memory
*      Next Sequence - MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS
*
* MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY -
*      a. Check if memory can be gained by deleting the collected files from the current
*         list to collect atleast one segment. Mark the segments as "To be deletd"
*         Next sequence - MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS
*
* MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS -
*      a. If the files marked to be deleted are locked by QC, request QC to
*         release the same. Once all the files are released
*         Next sequence - MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY
*
* MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY -
*       Delete the files marked to be deleted for gaining memory
*       Next sequence - MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
*
*
* MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST -
*      a.Start the fie acquisition for files marked as "To Be collected".
*      b.Once all the related segments are acquired, check
*        1. if by deleting the same segments from the current list
*           will gain enough memory to replace the decompressed segments from the
*           updation list.
*        2. if by deleting the same segments from the current list will
*           not gain nough memory to replace the decompressed segments from
*           the updation list then check if some files from the current list
*           can be deleted to gain the memory
*      c.If the files marked to be deleted
*        1 Not locked by QC delete the same and move the updated segments to the
*          current list and decompress
*
*        2.If the files marked to be deleted are locked, request QC to release the files .
*          If the status for the file release is ASYNC, maintain a partial sub sequence
*          MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS.
*          Once the files are released, handle deletion
*          same and move the updated segments to the current list and decompress
*          in this sub sequence. The partial Subsequence is marked as INITIAL
*          If the releasing of the files is SYNC, there is no need of any Partial Sub sequence
*      d.Inform QC about the file collection status
*        If there are still some files pending to be acquired
*        Next sequence - MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY
*        If all files from the updation list are acquired
*        Next sequence - MHSI_CC_UPDATION_STATE_COMPLETE.
*
* MHSI_CC_UPDATION_STATE_COMPLETE -
*   Updation Completed
*   The unwanted files from the current list should be deleted
*   Delete the Updation list
*/


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_HandleUpdationSequences
 *****************************************************************************/
 /*!
 *  \brief         will take care handling the updation sequences.
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory.db file is updated and some changes found so
 *                 handle the updation sequences.
 *
 *  \post          Depending on the type of update and sequence,
 *                 the updated files will be collected
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_HandleUpdationSequences(void)
{
    MHSI_COLLECTION_CONFIG_PARAMS   collection_config_params;
    MHSI_CFG_INFO                   config_info;
    MHSI_CFG_ALL_INFO               *all_cfg_info;
    MHSI_INT_STATUS                 status = MHSI_INT_STATUS_OK;
    bool                            move_to_next_sequence_now = true;
    MHSI_CFG_INFO                   source_cfg_info;
    MHSI_CONFIG_STORAGE_INFO        storage_cfg_info;
    bool                            is_source_stopped = false;
    bool                            push_to_free_list = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_HandleUpdationSequences");
    MHSI_LOG_FN_ENTRY();

    if((f_mhsi_cc_updates_handler.current_list == NULL) ||
        (f_mhsi_cc_updates_handler.updation_list == NULL) ||
        (f_mhsi_cc_updates_handler.sequence_index <= MHSI_CC_UPDATION_STATE_INITIAL) ||
        (f_mhsi_cc_updates_handler.sequence_index > MHSI_CC_UPDATION_STATE_COMPLETE))
    {
        MHSI_LOG_ERROR(("Updation sequence handling not possible List: 0x%X 0x%X Seq: 0x%X",
                        f_mhsi_cc_updates_handler.current_list,
                        f_mhsi_cc_updates_handler.updation_list,
                        f_mhsi_cc_updates_handler.sequence_index));
    }
    else
    {
        while(move_to_next_sequence_now)
        {
            status = MHSI_INT_STATUS_OK;
            MHSI_LOG_MIL(("Updates handler sequence index %d",f_mhsi_cc_updates_handler.sequence_index));

            switch (f_mhsi_cc_updates_handler.sequence_index)
            {
                case MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING"));

                    if(f_mhsi_cc_updates_handler.current_list->loading_status ==
                        MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES)
                    {
                        f_mhsi_cc_updates_handler.current_list->loading_status =
                            MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPING;

                        /* Stop the loading */
                        status = MHSI_CC_fileloader_StopFilesAcquisition(
                                                f_mhsi_cc_updates_handler.current_list,
                                                is_source_stopped);

                        if(status == MHSI_INT_STATUS_ASYNC)
                        {
                            /* File loader state callback will trigger the next
                             * sequence to happen
                             */
                            move_to_next_sequence_now = false;
                        }
                        else
                        {
                            f_mhsi_cc_updates_handler.sequence_index =
                                MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                        }
                    }
                    else
                    {
                        f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                    }
                }
                break;

                case MHSI_CC_UPDATION_STATE_STOP_UPDATION_LIST_LOADING:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_STOP_UPDATION_LIST_LOADING"));

                    f_mhsi_cc_updates_handler.updation_list->loading_status =
                            MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPING;

                    /* Stop the loading */
                    if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                    {
                        MHSI_LOG_INFO1(("Full Schedule update, stop acquisition of all scheduled files"));
                        status = MHSI_CC_fileloader_StopFilesAcquisition(
                                            f_mhsi_cc_updates_handler.updation_list,
                                            push_to_free_list);
                    }
                    else
                    {
#ifdef MHSI_UPDT_OVER_UPDT_OPTIMIZE_ACQUISITION
                        /* Stop acquisition of files which are scheduled and either modified OR need to be cancelled
                           due to other high priority segments (max parallel request limit) */
                        MHSI_LOG_INFO1(("Partial Schedule update, stop acquisition of all modified and unnecessary scheduled files"));
                        status = MHSI_CC_fileloader_StopAllModifiedFileAcquisition(
                                            f_mhsi_cc_updates_handler.updation_list,
                                            f_mhsi_cc_updates_handler.updates_during_updates_list);
#else
                        status = MHSI_CC_fileloader_StopFilesAcquisition(
                                            f_mhsi_cc_updates_handler.updation_list,
                                            push_to_free_list);
#endif
                    }

                    if(status == MHSI_INT_STATUS_ASYNC)
                    {
                        /* File loader state callback will trigger the next
                         * sequence to happen
                         */
                        move_to_next_sequence_now = false;
                    }
                    else
                    {
                        f_mhsi_cc_updates_handler.updation_list->loading_status =
                            MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED;

                        MHSI_LOG_INFO1(("Updation List Loading Stopped for Updates During Updates"));

                        if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type)
                        {
                            if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                            {
                                MHSI_LOG_INFO1(("Delete all the collected files in the updation list"));

                                /* Delete all the collected files in the updation list */
                                status = MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                                    f_mhsi_cc_updates_handler.updation_list,
                                                    f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates);

                                MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list);

                                MHSI_LOG_INFO1(("Start Full Schedule Update"));

                                f_mhsi_cc_updates_handler.updation_type =
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;

                            }
                            else if(MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                            {
                                MHSI_LOG_INFO1(("Merge List and Start Full Schedule Update"));

                                MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                        f_mhsi_cc_updates_handler.updation_list,
                                        f_mhsi_cc_updates_handler.updates_during_updates_list,
                                        MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE);
                            }
                            else
                            {
                                /* notify finished for all unavailable partitions */
                                MHSI_CC_PARTITION_DynamicPartitionsFinished(true);

                                MHSI_LOG_WARN(("Wait for partition_available for partial update to proceed"));

                                f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE;

                                move_to_next_sequence_now = false;
                            }


                            (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                                                       &storage_cfg_info);

                            MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);
                            MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                            /* Enable the directory.db monitoring */
                            status = MHSI_CC_AcquireDirectoryDbFile(
                                                            source_cfg_info.source_type,
                                                            storage_cfg_info.file_system,
                                                            f_mhsi_cc_updates_handler.is_user_lang_change);
                        }
                        else
                        {
                            if(MHSI_CC_UPDATION_STATE_INITIAL ==
                                        f_mhsi_cc_updates_handler.partial_update_sub_sequence_index)
                            {
                                if(
                                    (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates) ||
                                    (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates))
                                {
                                    MHSI_LOG_INFO1(("Delete the collected and un-replaced files "
                                        "from the updation list"));

                                    /* Delete all the collected and not replaced files
                                     * in the updation list
                                     */
                                    status = MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                                    f_mhsi_cc_updates_handler.updation_list,
                                                    f_mhsi_cc_updates_handler.updation_type);

                                    if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                                    {
                                        MHSI_LOG_INFO1(("Delete updation list"));

                                        MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list);

                                        MHSI_LOG_INFO1(("Start the Full Schedule update "));

                                        /* Start the full updation sequence */
                                        f_mhsi_cc_updates_handler.updation_type =
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;
                                    }
                                    else
                                    {
                                        MHSI_LOG_INFO1(("Merge List and Start Partial Schedule Update"));

                                        MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                                f_mhsi_cc_updates_handler.updation_list,
                                                f_mhsi_cc_updates_handler.updates_during_updates_list,
                                                MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE);
                                    }

                                    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

                                    MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);
                                    MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                                    /* Enable the directory.db monitoring */
                                    status = MHSI_CC_AcquireDirectoryDbFile(
                                                                    source_cfg_info.source_type,
                                                                    storage_cfg_info.file_system,
                                                                    f_mhsi_cc_updates_handler.is_user_lang_change);
                                }
                                else
                                {
                                    /* updation stooped due to partition un-available*/
                                    /* notify finished for all unavailable partitions */
                                    MHSI_CC_PARTITION_DynamicPartitionsFinished(true);

                                    /* updation will resume when partition will becomes available */
                                    f_mhsi_cc_updates_handler.sequence_index =
                                                MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE;
                                    move_to_next_sequence_now = false;
                                }
                            }
                            else
                            {
                                /* The sequence should not proceed even though
                                 * the update is stopped as the relpacement of
                                 * the acquired files is in progress */
                                MHSI_LOG_INFO1(("\nDue to UPDUUP we have to wait ***\n"));
                                move_to_next_sequence_now = false;
                                status = MHSI_INT_STATUS_OK;
                            }
                        }
                    }
                }
                break;

                case MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY:
                {
                    /* in case some of the partitions have become un-available. report usage. */
                    MHSI_CC_PARTITION_DynamicPartitionsFinished(true);

                    MHSI_CFG_RetrieveAllInfo(&all_cfg_info);

                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY updation_type %d",
                        f_mhsi_cc_updates_handler.updation_type));
                    /* File access mutex should be locked as the memory
                     * calculations are done inside to colelct updated files
                     * which should not affect get file from QC where memory is
                     * taken there based on the calculation only again
                     */
                    (void)MHSI_LockFileAcessMutex();

                    if(f_mhsi_cc_updates_handler.updation_type ==
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                    {

                        if(false == all_cfg_info->is_multiple_memory)
                        {
                            status = MHSI_CC_Collection_FU_DecideUpdateListLoadingWithFreeMemory(
                                                f_mhsi_cc_updates_handler.current_list,
                                                f_mhsi_cc_updates_handler.updation_list);
                        }
                        else
                        {

                            status = MHSI_CC_Collection_MM_FU_DecideUpdateListLoadingWithFreeMemory(
                                                f_mhsi_cc_updates_handler.current_list,
                                                f_mhsi_cc_updates_handler.updation_list);
                        }
                        if(status == MHSI_INT_STATUS_OK)
                        {
                            MHSI_LOG_INFO1(("Enough free memory available to acquire updates"));
                            f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST;
                        }
                        else if(status == MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN)
                        {
                            /*
                             * if the additional memory used to decompress the files,
                             * is enough for the updation, request QC to release the same
                             * to gain memory for collecting updated files
                             */
                            f_mhsi_cc_updates_handler.sequence_index =
                                   MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY;
                        }
                        else if(status == MHSI_INT_STATUS_BASIC_MEMORY_UNAVAILABLE)
                        {
                            MHSI_LOG_ERROR(("No partition with free memory available! Configuration error!!!"));
                            f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY;
                        }
                        else
                        {
                            MHSI_LOG_ERROR(("Not enough free memory in update partition. Delete files from end"));
                            f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY;
                        }
                    }
                    else
                    {
                        if(false == all_cfg_info->is_multiple_memory)
                        {
                            status = MHSI_CC_Collection_PU_DecideUpdateListLoadingWithFreeMemory(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updation_list);
                        }
                        else
                        {

                            status = MHSI_CC_Collection_MM_PU_DecideUpdateListLoadingWithFreeMemory(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updation_list);
                        }


                        if(status == MHSI_INT_STATUS_OK)
                        {
                            f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST;
                        }
                        else if(status == MHSI_INT_STATUS_NOT_OK)
                        {
                            /* the files are marked as deleted so files need to be released */
                            f_mhsi_cc_updates_handler.sequence_index =
                                MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY;
                        }
                        else if(status == MHSI_INT_STATUS_ASYNC)
                        {
                             f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING;
                        }
                        else if(status == MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN)
                        {
                            /*
                             * if the additional memory used to decompress the files,
                             * is enough for the updation, request QC to release the same
                             * to gain memory for collecting updated files
                             */
                            f_mhsi_cc_updates_handler.sequence_index =
                                   MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY;
                        }
                        else if(status == MHSI_INT_STATUS_PARTITION_UNAVAILABLE_NONE_SCHEDULED)
                        {
                            MHSI_LOG_WARN(("Wait for partition to become available to proceed update"));
                            f_mhsi_cc_updates_handler.sequence_index =
                                   MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE;
                            move_to_next_sequence_now = false;
                        }
                        else if(status == MHSI_INT_STATUS_MEMORY_NOT_AVAILABLE)
                        {
                            MHSI_LOG_ERROR(("Update partition not available and not enough memory in non-update partition."));
                            MHSI_LOG_WARN(("Wait for partition to become available to proceed update"));
                            f_mhsi_cc_updates_handler.sequence_index =
                                   MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE;
                            move_to_next_sequence_now = false;
                        }
                        else
                        {
                            /* To avoid Misra warning (Rule 14.10) */
                        }
                    }
                    MHSI_LOG_INFO1(("UnLocking the File Acces Mutex"));

                    (void)MHSI_UnlockFileAcessMutex();
#ifdef TEST_CODE
                    printfileloaderlist(f_mhsi_cc_updates_handler.updation_list);
#endif
                }
                break;

                case MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY update_type %d",
                                            f_mhsi_cc_updates_handler.updation_type));

                    if(f_mhsi_cc_updates_handler.updation_type ==
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                    {
                        status = MHSI_CC_Collection_FU_DecideFilesToBeReleasedToGainMemory(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updation_list);
                        if(MHSI_INT_STATUS_OK == status)
                        {
                            f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS;
                        }
                        else if (status == MHSI_INT_STATUS_UPDATE_UPDATION_LIST_TO_CURRENT_LIST)
                        {
                            f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS;
                        }
                        else
                        {
                            /* to avoid Misra warning */
                        }
                    }
                    else
                    {
                        status = MHSI_CC_Collection_PU_DecideFilesToBeReleasedToGainMemory(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updation_list);
                        if(MHSI_INT_STATUS_OK == status)
                        {
                            f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS;
                        }
                    }
                }
                break;

                case MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY update_type %d",
                                            f_mhsi_cc_updates_handler.updation_type));

                    if(f_mhsi_cc_updates_handler.updation_type ==
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                    {
                        status = MHSI_CC_Collection_FU_DecideFilesToBeDeletetedToGainMemory(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updation_list);
                        if(MHSI_INT_STATUS_OK == status)
                        {
                            f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS;
                        }
                        else if (status == MHSI_INT_STATUS_UPDATE_UPDATION_LIST_TO_CURRENT_LIST)
                        {
                            f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS;
                        }
                        else
                        {
                            /* to avoid Misra warning */
                        }
                    }
                    else
                    {
                        MHSI_CC_Collection_PU_DecideFilesToBeDeletetedToGainMemory(
                                        f_mhsi_cc_updates_handler.current_list,
                                        f_mhsi_cc_updates_handler.updation_list);

                        f_mhsi_cc_updates_handler.sequence_index =
                                     MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS;
                    }
                }
                break;

                case MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS"));

                    status = MHSI_CC_Collection_StopCurrentListRequiredFilesQCAccess(f_mhsi_cc_updates_handler.current_list);

                    /* If status is async wait for all the files to be released */
                    if(status == MHSI_INT_STATUS_ASYNC)
                    {
                        /* Once all the files are released next sequence will be triggered */
                        f_mhsi_cc_updates_handler.sequence_index =
                            MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP;

                        move_to_next_sequence_now = false;
                        status = MHSI_INT_STATUS_OK;
                    }
                    else
                    {
                        /* All the files are released by QC so proceed to next seq */
                        f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY;
                    }
                }
                break;

                case MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY"));

                    status = MHSI_CC_Collection_DeleteCurrentListRequiredFilesToGainMemory(
                                            f_mhsi_cc_updates_handler.current_list);

                    /* in case some of the partitions have become un-available. report usage. */
                    MHSI_CC_PARTITION_DynamicPartitionsFinished(true);

                    if(f_mhsi_cc_updates_handler.updation_type ==
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                    {
                        if(MHSI_CC_UPDATION_TYPE_START ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                        {
                            /* Move to next sequence */
                            f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                        }
                        else if(MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                        {
                            /* Update               : Full Update
                             * Update_during_updates: Partial Update
                             * --> 1. delete all collected files and not replaced
                             *        files from the updation list
                             *     2  merge updation list and updates_during_updates list
                             *     2. Start Full update from beginning
                             *     3. Enable directory.db monitoring
                             */
                            MHSI_LOG_INFO1(("Merge List and Start Full Schedule Update"));

                            /* Even though the new update type is partial update,
                             * consider it as full update since the previous one was not completed
                             */
                            MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                    f_mhsi_cc_updates_handler.updation_list,
                                    f_mhsi_cc_updates_handler.updates_during_updates_list,
                                    MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE);

                            (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

                            MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);
                            MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                            /* Enable the directory.db monitoring */
                            status = MHSI_CC_AcquireDirectoryDbFile(
                                                    source_cfg_info.source_type,
                                                    storage_cfg_info.file_system,
                                                    f_mhsi_cc_updates_handler.is_user_lang_change);
                        }
                        else
                        {
                            /* To avoid Misra warning */
                        }
                    }
                    else
                    {
                        if(MHSI_CC_UPDATION_TYPE_START ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                        {
                            /*
                             * Once the files in the current list are deleted,
                             * check if file in the Update list, marked as
                             * "USE FROM CURRENT" are the one deleted.
                             * These files in the Update list should be marked as
                             * "Collect After Update"
                             */
                            MHSI_CC_Collection_PU_CompareListAfterFileDeletion(
                                                        f_mhsi_cc_updates_handler.current_list,
                                                        f_mhsi_cc_updates_handler.updation_list);
                            /* Start the updation sequence */
                            f_mhsi_cc_updates_handler.sequence_index =
                                MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;

                        }
                        else if(
                                (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates) ||
                               (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates))
                        {
                            /* Update               : Full Update
                             * Update_during_updates: Full/Partial Update
                             * --> 1. delete all collected files and not replaced
                             *        files from the updation list
                             *     2  merge updation list and updates_during_updates list
                             *     2. Start Full/Partial update from beginning
                             *     3. Enable directory.db monitoring
                             */

                            /* Delete all the collected and not replaced files
                             * in updation_list.
                             */
                            status = MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                                    f_mhsi_cc_updates_handler.updation_list,
                                                    f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates);

                            if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                            {
                                /* Move updates_during_updates_list to updation list */
                                *f_mhsi_cc_updates_handler.updation_list =
                                        *f_mhsi_cc_updates_handler.updates_during_updates_list;

                                f_mhsi_updates_during_updates_file_info.loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;

                                MHSI_CC_Collection_InvalidateList(
                                        f_mhsi_cc_updates_handler.updates_during_updates_list,
                                        push_to_free_list);

                                /* Start the Full Update sequence */
                                f_mhsi_cc_updates_handler.updation_type =
                                            MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;

                                /* Start the updation sequence */
                                f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;

                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates =
                                                MHSI_CC_UPDATION_TYPE_START;
                            }
                            else
                            {
                                MHSI_LOG_INFO1(("Merge List and Start Partial Schedule Update"));

                                MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                            f_mhsi_cc_updates_handler.updation_list,
                                            f_mhsi_cc_updates_handler.updates_during_updates_list,
                                            MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE);
                            }

                            (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
                            MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);
                            MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                            /* Enable the directory.db monitoring */
                            status = MHSI_CC_AcquireDirectoryDbFile(
                                                    source_cfg_info.source_type,
                                                    storage_cfg_info.file_system,
                                                    f_mhsi_cc_updates_handler.is_user_lang_change);
                        }
                        else
                        {
                            /* To avoid Misra warning */
                        }
                    }
                }
                break;

                case MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS"));

                    /*
                     * Imp Task: Set the segment replacement to true
                     *  and lock the segment replacement Mutex
                     * This should be set because on replacement if
                     * QC try to request for any file should be awaited
                     * until teh file get replaced - otherwide the user
                     * will be returned with in info: which is not accepted
                     */
                    if(!f_segment_replacement_mutex_locked)
                    {
                        f_segment_replacement_mutex_locked = true;
                        MHSI_CC_SetSegmentReplacementInProgress(true);
                        MHSI_LockSegmentReplacementMutex();
                    }

                    /*
                     * Files should be marked as lock not possible before askign
                     * QC to release all files.
                     */
                    MHSI_CC_Collection_FU_MarkAllCollectedFilesAsLockNotPossibleForQC(
                                f_mhsi_cc_updates_handler.current_list);

                    status = MHSI_QC_IFToCC_ReleaseFiles(MHSI_QC_IFTOCC_RELEASE_ALL_FILES, NULL);

                    MHSI_LOG_INFO1(("MHSI_QC_IFToCC_ReleaseFiles status 0x%X",status));

                    /* If status is asyn wait for all the files to be released */
                    if(status == MHSI_INT_STATUS_ASYNC)
                    {
                        /* once all the files are released next sequence will be triggered */
                        f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP;

                        /* ULive01465718
                                            * If any file is released synchronously but returned async for that we will not post
                                            * QC access stopped event. So CC will be in waiting state forever, so after async,
                                            * we need to check whether all the files are released or not */
                        status = MHSI_CC_Collection_IsAnyFileLockedByQC(f_mhsi_cc_updates_handler.current_list,
                                                                        MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE,
                                                                        MHSI_INT_FILE_TYPE_ALL);
                    }

                    /* ULive01465718 */
                    if(MHSI_INT_STATUS_OK == status)
                    {
                        /* All the files are released by QC so proceed to next seq */
                        f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST;
                    }
                    else
                    {

                        if(f_segment_replacement_mutex_locked)
                        {
                            /* Unlock the Segment Replacement Mutex to allow QC to proceed
                             * in requesting files */
                            f_segment_replacement_mutex_locked = false;
                            MHSI_CC_SetSegmentReplacementInProgress(false);
                            MHSI_UnLockSegmentReplacementMutex();
                        }

                        MHSI_LOG_WARN(("Current seq 0x%X", f_mhsi_cc_updates_handler.sequence_index));
                        move_to_next_sequence_now = false;
                        status = MHSI_INT_STATUS_OK;
                    }
#ifdef TEST_CODE
                    printfileloaderlist(f_mhsi_cc_updates_handler.updation_list);
#endif
                }
                break;

                case MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST"));

                    if(!f_segment_replacement_mutex_locked)
                    {
                        f_segment_replacement_mutex_locked = true;
                        MHSI_CC_SetSegmentReplacementInProgress(true);
                        MHSI_LockSegmentReplacementMutex();
                    }

                    status = MHSI_CC_Collection_FU_DeleteCurrentList(f_mhsi_cc_updates_handler.current_list);

                    f_mhsi_cc_updates_handler.sequence_index =
                                MHSI_CC_UPDATION_STATE_MOVE_LIST_FROM_UPDATION_TO_CURRENT;
                }
                break;

                case MHSI_CC_UPDATION_STATE_MOVE_LIST_FROM_UPDATION_TO_CURRENT:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_MOVE_LIST_FROM_UPDATION_TO_CURRENT"));

                    status = MHSI_CC_Collection_FU_MoveListFromUpdationToCurrent();


                    if(status != MHSI_INT_STATUS_OK)
                    {
                        MHSI_LOG_ERROR(("Moving from Updation LIst to Current List FAILED"));
                    }

                    f_mhsi_cc_updates_handler.sequence_index = MHSI_CC_UPDATION_STATE_COMPLETE;
                    f_mhsi_cc_updates_handler.updation_list = NULL;

#ifdef TEST_CODE
                    printfileloaderlist(f_mhsi_cc_updates_handler.current_list);
#endif
                }
                break;

                case MHSI_CC_UPDATION_STATE_DECIDE_IF_REPLACE_LIST_REQUIRED:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_DECIDE_IF_REPLACE_LIST_REQUIRED"));
                    /* file loader is stopped during collecting updation files.
                       check and replace current list if possible.*/
                        status = MHSI_CC_Collection_MM_IsReplaceListRequired();

                        if(MHSI_INT_STATUS_OK != status)
                        {
                            if(f_mhsi_cc_updates_handler.updation_type ==
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                            {
                                /* update partition is still available while files were being collected */
                                f_mhsi_cc_updates_handler.sequence_index =
                                    MHSI_CC_UPDATION_STATE_STOP_UPDATION_LIST_LOADING;
                            }
                            else
                            {
                                /* In partial update, all files for non-update partitions haven't ben acquired yet,
                                 * so updante any files that haven't been decompressed yet
                                 * and contiune update acquisition after partition arrives.
                                 */
                                MHSI_CC_Collection_MM_PU_UpdateUpdatedFilesToCurrentList(
                                                        f_mhsi_cc_updates_handler.current_list,
                                                        f_mhsi_cc_updates_handler.updation_list);

                                f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST;
                                MHSI_LOG_INFO1(("Continue acquiring files for partial update."));

                                move_to_next_sequence_now = true;
                            }
                        }
                        else
                        {
                            if(f_mhsi_cc_updates_handler.updation_type ==
                                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                            {
                                /*replace current list */

                                f_mhsi_cc_updates_handler.replace_current_list = true;
                                f_mhsi_cc_updates_handler.sequence_index =
                                       MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS;
                            }
                            else
                            {
                                /* either update paritition became unavailable while files were being collected,
                                 * or min depth files have been collected,
                                 * update any files that haven't been decompressed yet
                                 * and contiune update acquisition after partition arrives.
                                 */
                                 MHSI_CC_Collection_MM_PU_UpdateUpdatedFilesToCurrentList(
                                                        f_mhsi_cc_updates_handler.current_list,
                                                        f_mhsi_cc_updates_handler.updation_list);

                                f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE;
                                move_to_next_sequence_now = false;

                                MHSI_LOG_INFO1(("Wait for partition to arrive before continuing further acquisition"));
                            }
                        }
                }
                break;

                case MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST"));

                    collection_config_params.mhsi_collection_type =
                                                        MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES;

                    MHSI_CFG_RetrieveInfo(
                                            MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED,
                                            &config_info);

                    collection_config_params.max_num_files_for_acquisition =
                                            config_info.max_files_to_be_acquired_at_a_time;


                    collection_config_params.mhsi_cc_file_state_callbk =
                                                        MHSI_CC_Collection_FileLoaderStateChangeCallback;

                    collection_config_params.mhsi_cc_file_collection_state_callbk =
                                                        MHSI_CC_Collection_DecideFileCollectionCalback;
                    /* For updates list missing file has to be retried  */
                    collection_config_params.mhsi_immediate_acquisition_retrial = true;

                    f_mhsi_cc_updates_handler.updation_list->loading_status =
                        MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES;
                    f_mhsi_cc_updates_handler.updation_list->file_list_collection_state =
                        MHSI_CC_LIST_COLLECTION_STATE_COLLECTING;
#ifdef TEST_CODE
                    printfileloaderlist(f_mhsi_cc_updates_handler.updation_list);
#endif
                    status = MHSI_CC_fileloader_StartFilesAcquisition(
                                        f_mhsi_cc_updates_handler.updation_list,
                                        &collection_config_params);

                    /* Once all the files in the updation list is completed next
                     * sequence will be triggered from callback
                     */
                    move_to_next_sequence_now = false;
                }
                break;

                case MHSI_CC_UPDATION_STATE_COMPLETE:
                {
                    MHSI_LOG_INFO1(("seq MHSI_CC_UPDATION_STATE_COMPLETE"));

                    /* Notify that all dynamic partitions can now be made unavailable if necessary. */
                    MHSI_CC_PARTITION_DynamicPartitionsFinished(false);

                    if(f_mhsi_cc_updates_handler.updation_type ==
                                MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE)
                    {

                        /* In complete always start current list loading */
                        if(f_mhsi_cc_updates_handler.current_list->loading_status !=
                            MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES)
                        {
                            (void)MHSI_CC_Collection_MM_ScheduleRemainingFiles(f_mhsi_cc_updates_handler.current_list);
                        }
                        status = MHSI_INT_STATUS_OK;
                    }
                    else
                    {
#ifdef TEST_CODE
                        printfileloaderlist(f_mhsi_cc_updates_handler.current_list);
                        printfileloaderlist(f_mhsi_cc_updates_handler.updation_list);
#endif /* TEST_CODE */

                        status = MHSI_CC_Collection_PU_DeleteRemovedFilesFromCurrentList(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updation_list);

                        if(MHSI_INT_STATUS_OK == status)
                        {
                            /* Delete the updation list */
                            MHSI_CC_Collection_InvalidateList(
                                   f_mhsi_cc_updates_handler.updation_list,
                                   true);
                        }
#ifdef TEST_CODE
                        BFS_PrintAllBFSFilesInfo();
#endif /* TEST_CODE */
                    }
                    MHSI_LOG_INFO1(("Update is Finished :"));
                    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

#ifdef TEST_CODE
                    BFS_PrintAllBFSFilesInfo();
#endif                    /* break the loop as updation is done completed */
                    move_to_next_sequence_now = false;

                    if(status == MHSI_INT_STATUS_OK)
                    {
                        MHSI_CC_ScheduleUpdateToListenerOnCollectionStatusUpdate(MHSI_INT_FILE_LIST_STATUS_COMPLETED);
                        /*
                         * If the status is not OK means some of the files needs
                         * to be released by QC. Once all the files are released,
                         * the same sequence will be initiated and the files will
                         * be released
                         */

                        /* Also reset all the updation handler values */
                        f_mhsi_cc_updates_handler.current_list = NULL;
                        f_mhsi_cc_updates_handler.updation_list = NULL;
                        f_mhsi_cc_updates_handler.sequence_index = MHSI_CC_UPDATION_STATE_INITIAL;
                    }
                }
                break;

                default:
                break;
            }

            MHSI_LOG_INFO1(("move_to_next_sequence_now %d status %d",
                           move_to_next_sequence_now,
                           status));
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_AddNodesToCurrentlistForNewFiles
 *****************************************************************************/
 /*!
 *  \brief         Add the additional files from the updation list to the
 *                 current list
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \pre          directory database version changed, need to collect updated
 *                files,
 *
 *****************************************************************************/
static void MHSI_CC_Collection_AddNodesToCurrentlistForNewFiles(
                                            MHSI_LIST_INFO*         current_list,
                                            const MHSI_LIST_INFO*   updation_list)
{
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    MHSI_CC_FL_FILE_INFO*   new_file = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_AddNodesToCurrentlistForNewFiles");
    MHSI_LOG_FN_ENTRY();

    update_file_node = (void *)updation_list->mhsi_file_list.head;

    while(update_file_node != NULL)
    {
        if(update_file_node->file_comparison == MHSI_CC_FILE_COMPARISON_ADDED)
        {
            /* Pop a new node from free file collection list */
            new_file =
                (g_free_mhsi_file_collection_info.Pop)(&g_free_mhsi_file_collection_info);

            if(new_file != NULL)
            {
                strcpy(new_file->filename,update_file_node->filename);
                strcpy(new_file->lang,update_file_node->lang);
                (new_file->cmp_storage_filename)[0] = '\0';
                new_file->version = update_file_node->version;
                new_file->decompressed_size = update_file_node->decompressed_size;
                new_file->compressed_size = update_file_node->compressed_size;
                new_file->model_id = update_file_node->model_id;
                new_file->file_type = update_file_node->file_type;
                new_file->key_start = update_file_node->key_start;
                new_file->key_end = update_file_node->key_end;
                new_file->schema_version = update_file_node->schema_version;
                new_file->char_set = update_file_node->char_set;
                new_file->file_handle = update_file_node->file_handle;
                new_file->file_collection_status = update_file_node->file_collection_status;
                new_file->file_comparison = update_file_node->file_comparison;
                new_file->qc_access_info = update_file_node->qc_access_info;
                new_file->start_date_time = update_file_node->start_date_time;
                new_file->end_date_time = update_file_node->end_date_time;
                new_file->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                new_file->file_priority = update_file_node->file_priority;
                new_file->source_type = update_file_node->source_type;
                new_file->storage_partition_type = update_file_node->storage_partition_type;
                new_file->storage_partition_indx = update_file_node->storage_partition_indx;
                new_file->temp_storage_partition_indx = update_file_node->temp_storage_partition_indx;
                new_file->storage_file_system = update_file_node->storage_file_system;
                new_file->file_decmp_strategy = update_file_node->file_decmp_strategy;

                (void)MHSI_CC_AddFileNodeToListInOrderByEndDateAndPriority(
                                    &(current_list->mhsi_file_list),
                                    new_file);

                MHSI_LOG_INFO1(("Added File %s to current list",update_file_node->filename));
            }
        }
        update_file_node = update_file_node->next;
    }

#ifdef TEST_CODE
    printfileloaderlist(current_list);
#endif /* TEST_CODE */
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MarkFilesToBeReleasedForGainingRequiredMemory
 *****************************************************************************/
 /*!
 *  \brief         This function will mark the files to be released for gaining the
 *                 the required memory for updates.
 *                 If releasing the files does not gain enough memory then some of the
 *                 files from the current list must be deleted along with these files.
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     release_all_files -
 *                  true - release all files in additional memory irrespective
 *                      of the memory required for update
 *                  false - release only the required memory based on the
 *                      request given inmemory_required_for_update
 *  \param[in]     memory_required_for_update - required memory to go for updates
 *  \param[out]    memory_gained_by_releasing_files - memory gained by releasing the files
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files depending on the update type
 *
 *  \post          If releasing the files does not gain enough memory then some of the
 *                 files from the current list must be deleted along with these files.
*****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_MarkFilesToBeReleasedForGainingRequiredMemory(
                                                const MHSI_LIST_INFO *current_list,
                                                uint32_t        partition_index,
                                                bool            release_all_files,
                                                uint32_t        memory_required_for_update,
                                                uint32_t       *memory_gained_by_releasing_files)
{
    MHSI_CC_FL_FILE_INFO*   current_file_node;
    MHSI_CC_FL_FILE_INFO*   temp_file_node;
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    char                    decompressed_file_name[MHSI_MAX_FILE_NAME_LENGTH];
    uint32_t                unique_number = 0U;
    uint32_t                additional_memory_to_be_gained = 0U;
    bool                    is_decompress_file = true;
    bool                    is_storage_file = false;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MarkFilesToBeReleasedForGainingRequiredMemory");
    MHSI_LOG_FN_ENTRY();

    /*
     * calculate the additional memory to be considered for releasing the files
     */
    partition_mem_info = &(current_list->partitions_list.partition_mem_info[partition_index]);
    additional_memory_to_be_gained =
                            (partition_mem_info->additional_memory -
                             partition_mem_info->memory_taken_from_additional);

    /* Delete the unlocked Decompressed Files to gain memory if any */
    current_file_node = (void *)current_list->mhsi_file_list.head;
    while(current_file_node != NULL)
    {
        if(
            (!MHSI_IS_STATUS_SET(
                                current_file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)) &&
            ((!MHSI_IS_STATUS_SET(
                                current_file_node->qc_access_info,
                                MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)) &&
             (MHSI_IS_STATUS_SET(
                                current_file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))))
        {
            (void)MHSI_GetFileName(
                                current_file_node->cmp_storage_filename,
                                current_file_node->storage_partition_indx,
                                decompressed_file_name,
                                is_decompress_file,
                                is_storage_file);

            status = MHSI_CC_FM_DeleteFile(
                                            current_file_node->storage_file_system,
                                            decompressed_file_name);

            MHSI_RESET_STATUS(
                                current_file_node->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

            partition_mem_info->reserv_addi_mem_used -= current_file_node->decompressed_size;

            *memory_gained_by_releasing_files += current_file_node->decompressed_size;

            if(((*memory_gained_by_releasing_files >= memory_required_for_update) ||
                (*memory_gained_by_releasing_files > additional_memory_to_be_gained)) &&
                (!release_all_files))
            {
                /* Do not return OK if the release all files is set: becoz if OK
                * is returned from here files will nto released below.
                * we want to release all files in additional memory at any cost
                * in partial update as that memory is for updates */
                status = MHSI_INT_STATUS_OK;
                break;
            }
        }
        current_file_node = current_file_node->next;
    }

    /* Mark the files "To be Released" based on "lru" and size */
    while(status != MHSI_INT_STATUS_OK)
    {
        unique_number = MHSI_INT_INVALID_NUMBER;
        current_file_node = (void *)current_list->mhsi_file_list.head;
        temp_file_node = NULL;
        while(current_file_node != NULL)
        {
            /* Check for Locked Files and not yet set to to_be_unlock*/
            if(
                (current_file_node->lru_indentification_number != MHSI_INT_INVALID_NUMBER) &&
                ((MHSI_IS_STATUS_SET(
                                    current_file_node->qc_access_info,
                                    MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)) &&
                  (!MHSI_IS_STATUS_SET(
                                    current_file_node->qc_access_info,
                                    MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY))))
            {
                if(unique_number > current_file_node->lru_indentification_number)
                {
                    unique_number = current_file_node->lru_indentification_number;
                    temp_file_node = current_file_node;
                }
            }
            current_file_node = current_file_node->next;
        }

        if(temp_file_node != NULL)
        {
            if(
                (!MHSI_IS_STATUS_SET(
                            temp_file_node->file_decmp_strategy,
                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)) &&
                 (MHSI_IS_STATUS_SET(
                           temp_file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
            {
                MHSI_SET_STATUS(
                            temp_file_node->qc_access_info,
                            MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY);

                MHSI_LOG_INFO3(("file requested to be released %s",temp_file_node->filename));

                /* to calculate the memory gained used use dcompressed size */
                *memory_gained_by_releasing_files += temp_file_node->decompressed_size;
            }
            /* Only the entire additional memory can be considered for the updates.
             * So the memory can be gained by releasing the files only to gain
             * back the additional memory
             */
            if((!release_all_files) &&
               (*memory_gained_by_releasing_files >= memory_required_for_update))
            {
                status = MHSI_INT_STATUS_OK;
            }
            if(*memory_gained_by_releasing_files > partition_mem_info->additional_memory)
            {
                /* Even after releasing the files, the memory is not enough for updates
                 * Some files from the current list needs to be deleted
                 */
                if(*memory_gained_by_releasing_files > partition_mem_info->additional_memory)
                {
                    *memory_gained_by_releasing_files = partition_mem_info->additional_memory;
                }
                status = MHSI_INT_STATUS_NOT_OK;
                break;
            }
        }
    }

    /*
     * Once the files are marked to be released to gain memory, the memory
     * can be considered as locked for updates
     */
    if(status == MHSI_INT_STATUS_OK)
    {
        partition_mem_info->memory_taken_from_additional += *memory_gained_by_releasing_files;
    }
    else
    {
        partition_mem_info->memory_taken_from_additional = *memory_gained_by_releasing_files;
    }

    if((release_all_files) &&
        (status != MHSI_INT_STATUS_NOT_OK))
    {
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_LOG_INFO3(("memory_required_for_update %u memory_gained_by_releasing_files %u ",
        memory_required_for_update,*memory_gained_by_releasing_files));

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_MarkAllFilesInUpdationListToCollect
 *****************************************************************************/
 /*!
 *  \brief         This function will mark all the files in the updation list as
 *                 "To Be collected"
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files
 *
 *  \post          If enough memory available for collecting min depth files then
 *                 continue with the acquisition
*****************************************************************************/
static void MHSI_CC_Collection_FU_MarkAllFilesInUpdationListToCollect(
                                                const MHSI_LIST_INFO *current_list,
                                                const MHSI_LIST_INFO *updation_list)
{
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    MHSI_CC_FL_FILE_INFO*   file_node;
        /* Init to 1 to acquire atleast a segment if nothing is acquired in boot up */
    uint32_t                number_of_hours_acquired_in_currentlist = 1U;
    uint32_t                number_of_hours_tobe_acquired_in_updatelist = 0U;
    uint32_t                segment_end_time = MHSI_INVALID_TIME;
    bool                    flag = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_MarkAllFilesInUpdationListToCollect");
    MHSI_LOG_FN_ENTRY();

    update_file_node = (void *)updation_list->mhsi_file_list.head;

    file_node = (void *)current_list->mhsi_file_list.head;

    /*
     * If current list is stopped then always replace the update list when the same
     * number of files acuired in current list. This is to handle
     *  1. Full Update during box bootup
     *  2. CIG restart with different segment size during box bootup
     * So, the below condition makes sure that Full Update is replaced as and when
     * the same number of hours acquired in update list
     */
    MHSI_LOG_INFO1(("FU current list loading status 0x%X", current_list->loading_status));
    if(current_list->loading_status != MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED)
    {
        /* Find out How many hours is acquired in current list */
        while(NULL != file_node)
        {
            MHSI_LOG_INFO1(("FU current list %s coll sta %u End %u Start %u",
                                        file_node->filename,
                                        file_node->file_collection_status,
                                        file_node->end_date_time,
                                        file_node->start_date_time));
            if(MHSI_INVALID_TIME != file_node->end_date_time)
            {
                if(MHSI_IS_STATUS_SET(file_node->file_collection_status,
                                      MHSI_CC_INT_FILE_COLLECTED))
                {
                    if(segment_end_time != file_node->end_date_time)
                    {
                        segment_end_time = file_node->end_date_time;
                        /* +1 is to round off as the difference is always a second less ex: 19-10 = 9 */
                        number_of_hours_acquired_in_currentlist += (file_node->end_date_time - file_node->start_date_time + 1);
                    }
                }
                else
                {
                    if(segment_end_time == file_node->end_date_time)
                    {
                        number_of_hours_acquired_in_currentlist -= (file_node->end_date_time - file_node->start_date_time + 1);
                    }
                    /* break the loop as a file in a segment is not collected */
                    break;
                }
            }
            file_node = file_node->next;
        }

        MHSI_LOG_INFO1(("FU Hours acquired in cu list %u", number_of_hours_acquired_in_currentlist));

        file_node = (void *)updation_list->mhsi_file_list.head;
        segment_end_time = MHSI_INVALID_TIME;
        while(NULL != file_node)
        {
            MHSI_LOG_INFO1(("FU update list %s coll sta %u End %u Start %u",
                                        file_node->filename,
                                        file_node->file_collection_status,
                                        file_node->end_date_time,
                                        file_node->start_date_time));
            if(1U == number_of_hours_acquired_in_currentlist)
            {
                /* This is to add atleast a segment for acuisition */
                number_of_hours_acquired_in_currentlist = (file_node->end_date_time - file_node->start_date_time + 1);
            }

            if((segment_end_time != file_node->end_date_time) &&
               (MHSI_INVALID_TIME != file_node->end_date_time))
            {
                segment_end_time = file_node->end_date_time;
                /* +1 is to round off, as the difference is always a second less ex: 19-10 = 9 */
                number_of_hours_tobe_acquired_in_updatelist += (file_node->end_date_time - file_node->start_date_time + 1);
                if((number_of_hours_acquired_in_currentlist < number_of_hours_tobe_acquired_in_updatelist) && flag)
                {
                    number_of_hours_acquired_in_currentlist = number_of_hours_tobe_acquired_in_updatelist;
                }
                flag = false;

            }

            /* Acquire as many hours as acquired in current list */
            if(number_of_hours_acquired_in_currentlist < number_of_hours_tobe_acquired_in_updatelist)
            {
                file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
            }
            else
            {
                file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
            }

            file_node = file_node->next;
        }
        MHSI_LOG_INFO1(("FU Acq in cu %u Hours to be acquired in up list %u", number_of_hours_acquired_in_currentlist, number_of_hours_tobe_acquired_in_updatelist));
    }
    else
    {
        /*
         * Mark all the files as "To Be Collected"
         * In further sequences, depending on the memory availabilty
         * the files will be collected
         */
        while(update_file_node != NULL)
        {
            update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
            update_file_node = update_file_node->next;
        }
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_DecideUpdateListLoadingWithFreeMemory
 *****************************************************************************/
 /*!
 *  \brief         This function will check whether enough memory available
 *                 is available to collect some or entire updated files lying in
 *                 the range of minimum depth, without deleting any file from the
 *                 current list
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files
 *
 *  \post          If enough memory available for collecting min depth files then
 *                 continue with the acquisition
 *                 If not, try to delete some of the files in the current list to
 *                 gain memory for collecting min depth files
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideUpdateListLoadingWithFreeMemory(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   file_node;
    uint32_t                memory_required_todo_updation = 0U;
    uint32_t                available_memory_for_updation = 0U;
    uint32_t                memory_used_by_updation_list = 0U;
    uint32_t                additional_memory_used = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_DecideUpdateListLoadingWithFreeMemory");
    MHSI_LOG_FN_ENTRY();

    /* Get the available free memory */
    status = MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                        current_list,
                                                        current_list->partitions_list.num_partitions - 1U,
                                                        &available_memory_for_updation,
                                                        &additional_memory_used);

    /*
     * The memory used for collecting the updated files(from the additional free memory)
     * should not be considered as free memory.
     * Files which are already considered for acquisition before stopping qc should be
     * taken as memory used up by updation
     */
    file_node = (void *)updation_list->mhsi_file_list.head;
    while(file_node != NULL)
    {
        if((MHSI_IS_STATUS_SET(file_node->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTED)) ||
           (MHSI_IS_STATUS_SET(file_node->file_collection_status,
                              MHSI_CC_INT_FILE_NOT_ENABLED) &&
           (file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)))
        {
            memory_used_by_updation_list += file_node->compressed_size;
        }
        file_node = file_node->next;
    }

    MHSI_LOG_INFO1(("FU Free Memory in current_list:"));
    MHSI_CC_Collection_MM_PrintListMemoryStatus(current_list);

    available_memory_for_updation -= memory_used_by_updation_list;

    if(status == MHSI_INT_STATUS_OK)
    {
        /* None of the files from the updation list are scheduled */
        if(updation_list->loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB_COMPLETED)
        {
            /*
             * Check if the entire files in "Min depth" or some of the min depth
             * files can be schedule be with available free memory
             */
            file_node = (void *)updation_list->mhsi_file_list.head;
            MHSI_LOG_INFO1(("FU Fn %s stra %u coll_sta 0x%X com_si %u",
                        file_node->filename,
                        file_node->file_strategy,
                        file_node->file_collection_status,
                        file_node->compressed_size));
            while(file_node != NULL)
            {
                if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
                {
                    /* to collect the updated files consider only compressed size */
                    if(
                        (((memory_required_todo_updation) + (file_node->compressed_size)) >
                                available_memory_for_updation)||
                        (file_node->file_priority < MHSI_INT_FILE_PRIORITY_LEVEL1_LOW))
                    {
                        if(file_node->file_priority < MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
                        {
                            /*
                             * This means min depth files can be acquired with
                             * available free memory. so after entire file
                             * collection is completed, the updation list can be
                             * replaced to the current list and the acquisition
                             * can continue from the current list
                             */
                            f_mhsi_cc_updates_handler.replace_current_list = true;
                        }
                        break;
                    }
                    else
                    {
                        memory_required_todo_updation += file_node->compressed_size;
                        file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                        status = MHSI_INT_STATUS_OK;
                    }
                }
                file_node = file_node->next;
            }

            MHSI_LOG_INFO1(("Memory required for Updation %u",memory_required_todo_updation));

            /*
             * There might be a case if there is a update with schedule depth
             * less than the set in the config
             * Example: The config file : basic files : 168 hours (7 days)
             *          Update:           basice files: 48 hours ( 2 days)
             * So once all the files are acquired, the updation list can be
             * replaced to the current list
             */
            if(file_node == NULL)
            {
                f_mhsi_cc_updates_handler.replace_current_list = true;
                status = MHSI_INT_STATUS_OK;
            }

            /*
             * If enough free memory is not available to collect minimum depth files
             * and if the additional memory used for decompressing the files,
             * then the memory can be gained by releasing the files.for collecting
             * the minimum depth files
             */
            if((f_mhsi_cc_updates_handler.replace_current_list != true) &&
                (additional_memory_used > 0U))
            {
                status = MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN;
            }

            /*
             * Mark the rest of the files marked "MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED" strategy
             * to MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION
             */
            while(file_node != NULL)
            {
                if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
                {
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
                }
                file_node = file_node->next;
            }
        }
        else
        {
            /*
             * Initialise the status so that if enough memory is not available to
             * collect even a single file, the next sequence will decide the files
             * to be deleted to gain memory
             */
            status = MHSI_INT_STATUS_NOT_OK;

            /* Some of the Min depth files are acquired */
            /*
             * Go through the Update list for "MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION"
             * Change the strategy for the entire files in the min depth to "MHSI_CC_FILE_STRATEGY_COLLECT_NOW"
             * Even if enough memory is available , only the Min Depth files should be
             * scheduled
             */
            file_node = (void *)updation_list->mhsi_file_list.head;
            while(file_node != NULL)
            {
                if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION)
                {
                    if(file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
                    {
                        /* Min depth */
                        MHSI_LOG_INFO1(("memory_required_todo_updation %u file_node->compressed_size %u "
                                        "available_memory_for_updation %u",
                                        memory_required_todo_updation,
                                        file_node->compressed_size,
                                        available_memory_for_updation));
                        memory_required_todo_updation += file_node->compressed_size;
                        if(memory_required_todo_updation <= available_memory_for_updation)
                        {
                            file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                            status = MHSI_INT_STATUS_OK;
                        }
                        else
                        {
                            break;
                        }
                    }
                    else
                    {
                        /*
                         * Enough memory is available to collect  minimum depth
                         */
                        MHSI_LOG_INFO2(("Entered into Max depth"));

                        f_mhsi_cc_updates_handler.replace_current_list = true;
                        break;
                    }
                }
                file_node = file_node->next;
            }
            if(file_node == NULL)
            {
                /*
                 * There might be a case if there is a update with schedule depth
                 * less than the set in the config
                 * Example: The config file : basic files : 168 hours (7 days)
                 *          Update:           basice files: 48 hours ( 2 days)
                 * So once all the files are acquired, the updation list can be
                 * replaced to the current list
                 */
                f_mhsi_cc_updates_handler.replace_current_list = true;
                status = MHSI_INT_STATUS_OK;
            }
        }
    }
    else
    {
        MHSI_LOG_WARN(("No free memory available for updation"));

        /*
         * if the additional memory is used to decompress the files,
         * request QC to release the same so that some files
         */
        if(additional_memory_used > 0U)
        {
            status = MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN;
        }
         /*
         * Mark all the files with strategy "collect now" to
         * "collect after updation" and move forward to either release some files
         * or delete some files from the current list to gain memory
         */
        file_node = (void *)updation_list->mhsi_file_list.head;
        while(file_node != NULL)
        {
            if(file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
            {
                file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
            }
            file_node = file_node->next;
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_DecideFilesToBeReleasedToGainMemory
 *****************************************************************************/
 /*!
 *  \brief         If enough free memory is not available to collect minimum
 *                 depth files and memory can be gained by releasing some of the
 *                 files therby deleting the decompressed files which were decompressed
 *                 on the fly (strategy is to "keep as compressed" and decompress
 *                 as and when requested by QC).
 *                 Even if doing this , enough memory cannot be gained, then
 *                 decide files from the current list that needs to be deleted
 *                 and request QC to release the same
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go updates.
 *
 *  \post          files to be deleted should be decided to get enough memory
 *                 to for updates.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideFilesToBeReleasedToGainMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list)
{
    MHSI_CC_FL_FILE_INFO* update_file_node;
    MHSI_CFG_INFO         config_info;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_NOT_OK;
    uint32_t              update_list_current_node_index = 0U;
    uint32_t              update_list_start_node_index = 0U;
    uint32_t              memory_required_to_do_updation = 0U;
    uint32_t              memory_gained_by_releasing_files = 0U;
    uint32_t              memory_available_to_do_updation = 0U;
    uint32_t              additional_memory_used = 0U;
    uint32_t              memory_used_by_updation_list = 0U;
    uint32_t              update_list_end_node_index = 0U;


    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_DecideFilesToBeReleasedToGainMemory");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveInfo(
                          MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED,
                          &config_info);

    MHSI_LOG_INFO1(("Max files to be acquired %d",config_info.max_files_to_be_acquired_at_a_time));

    /* Get the available free memory */
    status = MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                        current_list,
                                                        current_list->partitions_list.num_partitions - 1U,
                                                        &memory_available_to_do_updation,
                                                        &additional_memory_used);

    MHSI_LOG_INFO1(("Available free Memory %u", memory_available_to_do_updation));

    /*
     * The memory used for collecting the updated files(from the additional free memory)
     * should not be considered as free memory
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if((MHSI_IS_STATUS_SET(update_file_node->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTED)) ||
           (MHSI_IS_STATUS_SET(update_file_node->file_collection_status,
                              MHSI_CC_INT_FILE_NOT_ENABLED) &&
           (update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)))
        {
            memory_used_by_updation_list += update_file_node->compressed_size;
        }
        update_file_node = update_file_node->next;
    }

    memory_available_to_do_updation -= memory_used_by_updation_list;

    MHSI_LOG_INFO1(("total memory used up by updation list %u",memory_used_by_updation_list));

    /*
     * 1.Memory Required - Check the memory required for acquiring
     *   either (max files to be acquired) OR (min depth) whichever
     *   is minimum for the files marked as "collect after updation".
     *   in the updation list by calculating their compressed size
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        /* keeps track of the update list node */
        update_list_current_node_index++;

        MHSI_LOG_INFO1(("Update file Node strategy 0x%X priority 0x%X",
                    update_file_node->file_strategy,update_file_node->file_priority));

        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION)
        {
                /* Max depth */
            if(update_file_node->file_priority < MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
            {
                /*
                 * If the files to be acquired covers the entire min depth,
                 * then after acquiring the same, the updation list can be
                 * replaced with the current list
                 */
                 /* SAI: it should not be done here */
                f_mhsi_cc_updates_handler.replace_current_list = false;
                /* Marks the end node of the files to be acquired in updation list */
                update_list_end_node_index = update_list_current_node_index;
                break;
            }
            else
            {
                update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;

                if(update_list_start_node_index == 0U)
                {
                    /* Marks the start node of the files to be acquired in updation list */
                    update_list_start_node_index = update_list_current_node_index;
                }
                memory_required_to_do_updation += update_file_node->compressed_size;
            }
        }
        update_file_node = update_file_node->next;
    }

    memory_required_to_do_updation -= memory_available_to_do_updation;

    MHSI_LOG_INFO1(("Memory required for updation %u", memory_required_to_do_updation));

    status = MHSI_CC_Collection_MarkFilesToBeReleasedForGainingRequiredMemory(
                                                                            current_list,
                                                                            current_list->partitions_list.num_partitions - 1U,
                                                                            (bool)false,
                                                                            memory_required_to_do_updation,
                                                                            &memory_gained_by_releasing_files);

    memory_available_to_do_updation = memory_gained_by_releasing_files - memory_used_by_updation_list;

    MHSI_LOG_INFO1(("FU Mem_gained %u Mem_used %u Avail_Mem %u",
                        memory_gained_by_releasing_files,
                        memory_used_by_updation_list,
                        memory_available_to_do_updation));

    /*
     * If by releasing the files cannot gain memory,some of the files from the
     * current list needs to be marked to be deleted
     */
    if(status != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_INFO3(("Releasing Files not enough to gain memory for updation "
                        "Need to delete some files from the current list"));

        status = MHSI_CC_Collection_FU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                                current_list,
                                                updation_list,
                                                update_list_end_node_index,
                                                current_list->partitions_list.num_partitions - 1U,
                                                memory_required_to_do_updation,
                                                memory_available_to_do_updation);
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_DecideFilesToBeDeletetedToGainMemory
 *****************************************************************************/
 /*!
 *  \brief         If enough free memory is not available to collect minimum
 *                 depth files so some files from the current list needs
 *                 to be deleted, this function will decide what are the files
 *                 to be deleted to gain enough memory to go for updates.
 *                 MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY
 *                 1.Memory Required: Check the memory required by calculating
 *                   the compressed size of either (max files to be acquired) OR
 *                   (min depth) whichever is minimum for the files marked as
 *                   "collect after updation".in the updation list
 *                 2.Memory Gain: if enough memory can be gained by deleting
 *                   max depth files of current list, mark them as to be deleted
 *                   If not, check if memory can be gained by atleast keeping the
 *                    same number of segments in Current and update list
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go updates.
 *
 *  \post          files to be deleted should be decided to get enough memory
 *                 to for updates.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideFilesToBeDeletetedToGainMemory(
                                            const MHSI_LIST_INFO* current_list,
                                            const MHSI_LIST_INFO* updation_list)
{
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    MHSI_CC_FL_FILE_INFO*   current_list_file_node;
    MHSI_INT_STATUS         status                                      = MHSI_INT_STATUS_NOT_OK;
    uint32_t                memory_available_to_do_updation             = 0U;
    uint32_t                memory_required_to_do_updation              = 0U;
    uint32_t                memory_used_by_updation_list                = 0U;
    uint32_t                files_marked_to_be_collected                = 0U;
    uint32_t                update_list_start_node_index                = 0U;
    uint32_t                update_list_current_node_index              = 0U;
    uint32_t                update_list_end_node_index                  = 0U;
    uint32_t                additional_memory_used                      = 0U;
    MHSI_CFG_INFO           config_info;
    MHSI_CFG_ALL_INFO       *all_cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_DecideFilesToBeDeletetedToGainMemory");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&all_cfg_info);

    MHSI_CFG_RetrieveInfo(
                          MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED,
                          &config_info);

    MHSI_LOG_INFO1(("Max files to be acquired %d",config_info.max_files_to_be_acquired_at_a_time));


    MHSI_LOG_INFO3(("Before Deleting files from current list:"));
    current_list_file_node = (void *)current_list->mhsi_file_list.head;
    while(current_list_file_node != NULL)
    {
        MHSI_LOG_INFO3(("Node info : name %s, "
                        "partition_type %d, "
                        "partition_indx %d, "
                        "strategy = %d",
                        current_list_file_node->filename,
                        current_list_file_node->storage_partition_type,
                        current_list_file_node->storage_partition_indx,
                        current_list_file_node->file_strategy));

        current_list_file_node = current_list_file_node->next;
    }

    /*
     * 1.Memory Required - Check the memory required for acquiring
     *   either (max files to be acquired) OR (min depth) whichever
     *   is minimum for the files marked as "collect after updation".
     *   in the updation list by calculating their compressed size
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {

        /* keeps track of the update list node */
        update_list_current_node_index++;

        MHSI_LOG_INFO1(("Update file Node strategy 0x%X priority 0x%X",
                    update_file_node->file_strategy,update_file_node->file_priority));

        if((update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION) ||
           (update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED))
        {
            if(
                (update_file_node->file_priority < MHSI_INT_FILE_PRIORITY_LEVEL1_LOW) ||
                (files_marked_to_be_collected >= config_info.max_files_to_be_acquired_at_a_time))
            {
                /* Max depth */
                if(update_file_node->file_priority < MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
                {
                    /*
                     * If the files to be acquired covers the entire min depth,
                     * then after acquiring the same, the updation list can be
                     * replaced with the current list
                     */
                    f_mhsi_cc_updates_handler.replace_current_list = true;
                }
                /* Marks the end node of the files to be acquired in updation list */
                update_list_end_node_index = update_list_current_node_index;
                break;
            }
            else
            {
                if(update_list_start_node_index == 0U)
                {
                    /* Marks the start node of the files to be acquired in updation list */
                    update_list_start_node_index = update_list_current_node_index;
                }

                if(true == all_cfg_info->is_multiple_memory)
                {
                    MHSI_LOG_INFO1(("Adding memory for %s",update_file_node->filename));
                    /* for files that stay in update parition after replacing list, only decompressed size is enough*/
                    /* for other files, its decompressed + compressed */
                    if(update_file_node->storage_partition_indx != (updation_list->partitions_list.num_partitions - 1U))
                    {
                        memory_required_to_do_updation += (update_file_node->decompressed_size + update_file_node->compressed_size);
                    }
                    else
                    {
                        memory_required_to_do_updation += update_file_node->compressed_size;
                    }
                }
                else
                {
                    memory_required_to_do_updation += update_file_node->compressed_size;
                }

                files_marked_to_be_collected++;
            }
        }
        update_file_node = update_file_node->next;
    }


    /* Schedule will be deleted from the end only in the
        last partition("update partition") */
    (void)MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                        current_list,
                                                        current_list->partitions_list.num_partitions - 1U,
                                                        &memory_available_to_do_updation,
                                                        &additional_memory_used);

    MHSI_LOG_INFO1(("Available free Memory %u in partition index %d",memory_available_to_do_updation,
                                                                     current_list->partitions_list.num_partitions - 1U));

    /*
     * The memory used for collecting the updated files(from the additional free memory)
     * should not be considered as free memory
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if(MHSI_IS_STATUS_SET(update_file_node->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTED))
        {
            memory_used_by_updation_list += update_file_node->compressed_size;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_INFO1(("total memory used up by updation list %u",memory_used_by_updation_list));

    memory_available_to_do_updation -= memory_used_by_updation_list;

    MHSI_LOG_INFO1(("Total Available free Memory %u",memory_available_to_do_updation));
    MHSI_LOG_INFO1(("Memory required to do updation %u",memory_required_to_do_updation));

    if(memory_available_to_do_updation >= memory_required_to_do_updation)
    {
        MHSI_LOG_INFO1(("Enough Free Memory available to do updation"));
        status = MHSI_INT_STATUS_OK;
    }

    if(MHSI_INT_STATUS_NOT_OK == status)
    {
        /*
         * 2.Memory Gain: if enough memory can be gained by deleting
         * max depth files of current list, mark them as to be deleted
         * If not, check if memory can be gained by atleast keeping the
         * same number of segments in Current and update list
         */
        MHSI_LOG_INFO1(("Delete Max depth files from current list to gain memory"));

        status = MHSI_CC_Collection_FU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                                current_list,
                                                updation_list,
                                                update_list_end_node_index,
                                                current_list->partitions_list.num_partitions - 1U,
                                                memory_required_to_do_updation,
                                                memory_available_to_do_updation);
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_MarkFilesToBeDeletetedToGainRequiredMemory
 *****************************************************************************/
 /*!
 *  \brief         if enough memory can be gained by deleting max depth files of
 *                 current list, mark them as to be deleted
 *                 If not, check if memory can be gained by atleast keeping the
 *                 same number of segments in Current and update list
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *  \param[in]     min_depth_index - end node index for the file to be collected
 *  \param[in]     memory_required_to_do_updation - Memory required for updation
 *  \param[in]     memory_available_to_do_updation - Memory available for updation
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go updates.
 *
 *  \post          files to be deleted should be decided to get enough memory
 *                 to for updates.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_FU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                            const MHSI_LIST_INFO*   current_list,
                                            const MHSI_LIST_INFO*   updation_list,
                                            uint32_t                min_depth_index,
                                            uint32_t                partition_index,
                                            uint32_t                memory_required_to_do_updation,
                                            uint32_t                memory_available_to_do_updation)
{
    MHSI_CC_FL_FILE_INFO*   current_file_node;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    uint32_t mem_to_gain_by_deleting_min_depth_files = 0U;
    uint32_t min_depth_mem_to_be_kept_in_current_list = 0U;
    uint32_t current_file_memory = 0U;
    uint32_t current_list_current_node_index = 0U;
    uint32_t current_list_min_depth_memory = 0U;
    uint32_t max_depth_mem_to_be_kept_in_current_list = 0U;
    uint32_t current_node_max_depth_memory = 0U;
    uint32_t memory_gained = 0U;
    uint32_t update_list_start_node_index = 0U;
    uint32_t current_list_max_depth_memory = 0U;
    bool gain_memory_for_keeping_same_num_of_nodes = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_MarkFilesToBeDeletetedToGainRequiredMemory");
    MHSI_LOG_FN_ENTRY();

    /*
     * Calculate the total memory used by the minimum depth files in the
     * current list
     */
    current_file_node = (void *)current_list->mhsi_file_list.head;
    while(current_file_node != NULL)
    {
        if(MHSI_IS_STATUS_SET(
                               current_file_node->file_collection_status,
                               MHSI_CC_INT_FILE_COLLECTED))
        {
            if((current_file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)&&
              (current_file_node->storage_partition_indx == partition_index))
            {
                /* Min depth */
                if(MHSI_IS_STATUS_SET(
                           current_file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                {
                    current_list_min_depth_memory += current_file_node->decompressed_size;
                }
                else
                {
                    current_list_min_depth_memory += current_file_node->compressed_size;
                }
            }
            else
            {
                break;
            }
        }
        current_file_node = current_file_node->next;
    }

    current_list_max_depth_memory =
                (current_list->partitions_list.partition_mem_info[partition_index].file_storage_memory_used - current_list_min_depth_memory);

    /*
     * Decide how many files from the current list lying in the
     * max depth range can be deleted to gain the memory
     */
    if(current_list_max_depth_memory >
                    (memory_required_to_do_updation - memory_available_to_do_updation))
    {
        max_depth_mem_to_be_kept_in_current_list =
                        (current_list_max_depth_memory -
                        (memory_required_to_do_updation - memory_available_to_do_updation));
    }
    else
    {
        /* Delete the entire max depth files */
        max_depth_mem_to_be_kept_in_current_list = 0U;
    }

    /*
     * Check if enough memory can be gained by deleting max depth files from
     * current list
     */
    current_file_node = (void *)current_list->mhsi_file_list.head;
    while(current_file_node != NULL)
    {
        if(MHSI_IS_STATUS_SET(
                               current_file_node->file_collection_status,
                               MHSI_CC_INT_FILE_COLLECTED))
        {
            /* Max Depth */
            if((current_file_node->file_priority < MHSI_INT_FILE_PRIORITY_LEVEL1_LOW) &&
               (current_file_node->storage_partition_indx == partition_index))
            {
                if(MHSI_IS_STATUS_SET(
                           current_file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                {
                    current_node_max_depth_memory += current_file_node->decompressed_size;
                }
                else
                {
                    current_node_max_depth_memory += current_file_node->compressed_size;
                }

                if(current_node_max_depth_memory > max_depth_mem_to_be_kept_in_current_list)
                {
                    break;
                }
            }
        }
        current_file_node = current_file_node->next;
    }

    /*
     * if file node is not null delete the nodes from file_node
     * If the node to be deleted is String and if the prev node is of the same
     * segment, start deleting from the previous node
    */
    if(current_file_node != NULL)
    {
        MHSI_CC_Collection_MarkFilesToBeDeletedToGainMemory(
                                                        current_list,
                                                        current_file_node,
                                                        &memory_gained);

        memory_available_to_do_updation += memory_gained;
    }

    MHSI_LOG_INFO1(("memory_available_to_do_updation after deleting max depth files %u"
                    "memory_required_to_do_updation %u",
                memory_available_to_do_updation,
                memory_required_to_do_updation));

    if(memory_available_to_do_updation >= memory_required_to_do_updation)
    {
        MHSI_LOG_INFO1(("Enough Memory available for updation after deleting max depth files"));

        status = MHSI_INT_STATUS_OK;
    }

    if(MHSI_INT_STATUS_NOT_OK == status)
    {
        MHSI_LOG_INFO1(("Enough Memory not available for updation after deleting max depth files"));

        mem_to_gain_by_deleting_min_depth_files =
                                (memory_required_to_do_updation -
                                 memory_available_to_do_updation);

        MHSI_LOG_INFO1(("mem_to_gain_by_deleting_min_depth_files %u current_list_min_depth_memory %u",
                            mem_to_gain_by_deleting_min_depth_files,
                            current_list_min_depth_memory));

        /* Example:
         *                                  min depth      max files = 2
         *                                    |
         * Current:     1   2   3   4   5   6 |  7   8
         * Update:      1   2   3   4   5   6 |  7   8
         *
         * Memory needs to be gained for 1-2, first need to try if by deleting (3-6)
         * in the current list can be enough. If not try now to gain memory by
         * deleting files so as to keep the same number of segments in Updation and Current List
         */
        min_depth_mem_to_be_kept_in_current_list =
                        (current_list_min_depth_memory - mem_to_gain_by_deleting_min_depth_files);

        current_file_memory = 0U;

        current_file_node = (void *)current_list->mhsi_file_list.head;
        while(current_file_node != NULL)
        {
            current_list_current_node_index++;

            if(MHSI_IS_STATUS_SET(
                       current_file_node->file_collection_status,
                       MHSI_CC_INT_FILE_COLLECTED))
            {
                if(current_file_node->storage_partition_indx == partition_index)
                {
                    if(MHSI_IS_STATUS_SET(
                                     current_file_node->file_decmp_strategy,
                                      MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                    {
                        current_file_memory += current_file_node->decompressed_size;
                    }
                    else
                    {
                        current_file_memory += current_file_node->compressed_size;
                    }

                    MHSI_LOG_INFO1(("current_file_memory %u min_depth_mem_to_be_kept_in_current_list %u",
                                    current_file_memory,
                                    min_depth_mem_to_be_kept_in_current_list));
                    if(current_file_memory > min_depth_mem_to_be_kept_in_current_list)
                    {
                        break;
                    }
                }
            }
            current_file_node = current_file_node->next;
        }

        /*
         * (current_list_current_node_index <= update_list_start_node_index) :
         * while trying to gain memory, if by chance there is a need to delete
         * the file from the current list beyond the update start node
         * then the best thing is to mark the update list as current list
         * and go for current list loading
         * Example:
         *                                  min depth      max files = 2
         *                                    |
         * Current:     1   2   3   4   5   6 |  7   8
         * Update:      1   2   3   4   5   6 |  7   8
         *
         * Memory needs to be gained for 3-4, if by deleting (5-6)
         * in the current list cannot gain enough memory.
         * And there is a chance that memory can be gained by deleteing 3-4
         * from the current list, then the best thing is to mark the updation list
         * as Current list and go with the file acquisition
         */

        /* (current_list_current_node_index < min_depth_index):
         * Example:
         *                                  min depth      max files = 2
         *                                    |
         * Current:     1   2   3   4   5   6 |  7   8
         * Update:      1   2   3   4   5   6 |  7   8
         *
         * Memory needs to be gained for 3-4, if by deleting (5-6)
         * in the current list cannot gain enough memory.
         * And there is a chance that memory can be gained by deleteing 4
         * from the current list, then it is better to retain the same
         * number of nodes in both Current and Updation list
         */
        MHSI_LOG_INFO1(("current_list_current_node_index %u "
                        "update_list_start_node_index %u "
                        "min_depth_index %u",
                        current_list_current_node_index,
                        update_list_start_node_index,
                        min_depth_index));
        if(current_list_current_node_index <= update_list_start_node_index)
        {
            /* Update the updation list to the current list */
            status = MHSI_INT_STATUS_UPDATE_UPDATION_LIST_TO_CURRENT_LIST;
        }
        else if(current_list_current_node_index < min_depth_index)
        {
            /* try keeping same nodes */
            gain_memory_for_keeping_same_num_of_nodes = true;
        }
        else
        {
            if(current_file_node != NULL)
            {
                MHSI_CC_Collection_MarkFilesToBeDeletedToGainMemory(
                                                        current_list,
                                                        current_file_node,
                                                        &memory_gained);
                MHSI_LOG_INFO1(("memory_gained %u", memory_gained));
                memory_available_to_do_updation += memory_gained;
                status = MHSI_INT_STATUS_OK;
            }
        }

        if(gain_memory_for_keeping_same_num_of_nodes)
        {
            /*
             * Enough memory is not available for collecting minimum depth files or
             * max_files_to_be_acquired_at_a_time even after deleting max depth files in the
             * current list, So try now to gain memory by deleting files in the current list
             * so as to keep the same number of nodes both in Updation and in Current List
             */
              MHSI_LOG_INFO1(("Memory to be gained for same num of segments"));

              status = MHSI_CC_Collection_FU_DecideMemoryToBeGainedForKeepingSameNumOfNodes(
                                        current_list,
                                        updation_list,
                                        update_list_start_node_index,
                                        min_depth_index,
                                        memory_available_to_do_updation);
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_DecideMemoryToBeGainedForKeepingSameNumOfNodes
 *****************************************************************************/
 /*!
 *  \brief         Decide the files to be deleted from the current list so as to,
 *                 maintain the same numbe of segments in Updationa and Current list
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *  \param[in]     update_list_start_node_index - start node index for the file to be collected
 *  \param[in]     update_list_end_node_index - end node index for the file to be collected
 *  \param[in]     memory_available_to_do_updation - available memory
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed
 *
 *  \post          Some of the files are marked as deleted. Once all the files
 *                 marked to be deleted are deleted, the file acquisiton will
 *                 continue
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_FU_DecideMemoryToBeGainedForKeepingSameNumOfNodes(
                                    const MHSI_LIST_INFO*   current_list,
                                    const MHSI_LIST_INFO*   updation_list,
                                    uint32_t                update_list_start_node_index,
                                    uint32_t                update_list_end_node_index,
                                    uint32_t                memory_available_to_do_updation)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   current_file_node;
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    uint32_t                list_current_node_index = 0U;
    uint32_t                curent_list_min_depth_mem_from_start_node = 0U;
    uint32_t                total_memory_for_updation = 0U;
    uint32_t                current_file_memory = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_DecideMemoryToBeGainedForKeepingSameNumOfNodes");
    MHSI_LOG_FN_ENTRY();

    /*
     * Get the total memory used in the current list in the range
     * of start and end node of the updated nodes marked to be collected
     */
    current_file_node = (void *)current_list->mhsi_file_list.head;
    while(current_file_node != NULL)
    {
        list_current_node_index++;

        if((list_current_node_index >= update_list_start_node_index) &&
            (list_current_node_index <= update_list_end_node_index))
        {
            if(MHSI_IS_STATUS_SET(
                       current_file_node->file_collection_status,
                       MHSI_CC_INT_FILE_COLLECTED))
            {
                if(current_file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_LOW)
                {
                    /* Min depth */
                    if(MHSI_IS_STATUS_SET(
                                     current_file_node->file_decmp_strategy,
                                      MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                    {
                        curent_list_min_depth_mem_from_start_node =
                                            current_file_node->decompressed_size;
                    }
                    else
                    {
                        curent_list_min_depth_mem_from_start_node =
                                            current_file_node->compressed_size;
                    }
                }
                else
                {
                    MHSI_LOG_ERROR(("This should not happen as this will be excuted for min depth files"));
                }
            }
        }
        current_file_node = current_file_node->next;
    }

    total_memory_for_updation = (memory_available_to_do_updation +
                                 curent_list_min_depth_mem_from_start_node);

    /* Check based on the memory availability how many same number of segments
     * can be kept in Updation and Current list
     *                              min depth
     *                                 |
     * Current List -----1  2  3  4    |  5  6
     * Update List ------1  2  3  4    |  5  6
     *
     * If to collect files 1,2,3 of update list , even by deleting upto file 4 (from end)
     *  of current list is not enough , then check if files 1,2,3 of current list
     * and file 1,2 of updation list can be collected with available memory
     * If not then check if files 1,2, of current list
     * and file 1,2 of updation list can be collected with available memory and so on...
     */
    list_current_node_index = 0U;
    current_file_memory = 0U;

    current_file_node = (void *)current_list->mhsi_file_list.head;
    update_file_node = (void *)updation_list->mhsi_file_list.head;

    while((current_file_node != NULL) && (update_file_node != NULL))
    {
        list_current_node_index++;
        if((list_current_node_index >= update_list_start_node_index) &&
            (list_current_node_index <= update_list_end_node_index))
        {
            if(
                (MHSI_IS_STATUS_SET(
                       current_file_node->file_collection_status,
                       MHSI_CC_INT_FILE_COLLECTED)) &&
                (current_file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_LOW))
            {
                /* Min depth */
                if(MHSI_IS_STATUS_SET(
                                     current_file_node->file_decmp_strategy,
                                      MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                {
                    current_file_memory +=
                                        current_file_node->decompressed_size;
                }
                else
                {
                    current_file_memory +=
                                        current_file_node->compressed_size;
                }

                if(current_file_memory > total_memory_for_updation)
                {
                    status = MHSI_INT_STATUS_NOT_OK;
                    break;
                }
            }
            if(
                (update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION) &&
                (update_file_node->file_priority >= MHSI_INT_FILE_PRIORITY_LEVEL1_LOW))
            {
                /* Min depth */
                current_file_memory += update_file_node->compressed_size;
                if(current_file_memory >= total_memory_for_updation)
                {
                    status = MHSI_INT_STATUS_OK;
                    break;
                }
            }
        }
        current_file_node = current_file_node->next;
        update_file_node = update_file_node->next;
    }

    /*
     * If it is not possible even to keep even one file from updation list, it
     * is better to Update the updation list to the current list and go for
     * Current list loading
     */
    if((status == MHSI_INT_STATUS_OK) && (list_current_node_index == update_list_start_node_index))
    {
        /* Update the updation list to the current list */
        status = MHSI_INT_STATUS_UPDATE_UPDATION_LIST_TO_CURRENT_LIST;
    }
    else
    {
        while(current_file_node != NULL)
        {
            if(MHSI_IS_STATUS_SET(
                           current_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_COLLECTED))
            {
                current_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY;
            }
            current_file_node = current_file_node->next;
        }
        f_mhsi_cc_updates_handler.replace_current_list = true;
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_MarkAllCollectedFilesAsLockNotPossibleForQC
 *****************************************************************************/
 /*!
 *  \brief         Once the current list files are requested to be released to QC,
 *                 during this even if QC request for any of the files, the same
 *                 should not be given
 *                 This function will mark all the collected files as "Lock Not possible"
 *
 *  \param[in]     current_list - current list to be deleted
 *
 *  \pre           Updated files lying in minimum depth are collected. CC has
 *                 requested QC to release the current list files
 *
 *  \post          The current list files requested to be relased by QC are released
 *****************************************************************************/
static void MHSI_CC_Collection_FU_MarkAllCollectedFilesAsLockNotPossibleForQC(
                                                const MHSI_LIST_INFO *current_list)
{
    MHSI_CC_FL_FILE_INFO* current_file_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_MarkAllCollectedFilesAsLockNotPossibleForQC");
    MHSI_LOG_FN_ENTRY();

    current_file_info = (void *)current_list->mhsi_file_list.head;

    while(current_file_info != NULL)
    {
        if(MHSI_IS_STATUS_SET(
                            current_file_info->file_collection_status,
                            MHSI_CC_INT_FILE_COLLECTED))
        {
            MHSI_SET_STATUS(
                            current_file_info->qc_access_info,
                            MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE);
        }
        current_file_info = current_file_info->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_DeleteCurrentList
 *****************************************************************************/
 /*!
 *  \brief         This function deletes all the current list file info
 *
 *  \param[in]     current_list - current list to be deleted
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Updated files lying in minimum depth are collected
 *
 *  \post          the current list is deleted and the updation list is marked
 *                 as current list and the remaining files are set for acquisition
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_FU_DeleteCurrentList(
                                                    MHSI_LIST_INFO *current_list)
{
    MHSI_CC_FL_FILE_INFO* current_file_info;
    MHSI_CC_FL_FILE_INFO* temp_file_info;
    MHSI_INT_STATUS       status = MHSI_INT_STATUS_OK;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_DeleteCurrentList");
    MHSI_LOG_FN_ENTRY();

    current_file_info = (void *)current_list->mhsi_file_list.head;

    while(current_file_info != NULL)
    {
        temp_file_info = current_file_info->next;

        /*
         * There might be case where some of the current list files have
         * been deleted to gain memory for updates
         */
        if((MHSI_IS_STATUS_SET(
                                current_file_info->file_collection_status,
                                MHSI_CC_INT_FILE_COLLECTED)) &&
            (!MHSI_IS_STATUS_SET(
                                current_file_info->file_collection_status,
                                MHSI_CC_INT_FILE_DELETED)))
        {
            status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                current_file_info,
                                                false,
                                                true);
            if(status == MHSI_INT_STATUS_OK)
            {
                /*
                 * Listener should be notified of deletion, because there could be a case where box does
                 * not have enough memory so, we might have deleted some files in minimum depth
                 * also to acquire them later.
                 */
                MHSI_CC_UpdateFileStatusToClients(current_file_info,
                                                  MHSI_CC_FILE_COLLECTION_STATUS_DELETED);

                if((!MHSI_IS_STATUS_SET(
                                       current_file_info->file_decmp_strategy,
                                       MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)) &&
                   (MHSI_IS_STATUS_SET(
                                       current_file_info->file_decmp_strategy,
                                       MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
                {
                    MHSI_RESET_STATUS(
                            current_file_info->file_decmp_strategy,
                            MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

                    /*!
                     * This File is not kept always decompressed. So, we need to
                     * update the the reserved_additional memory used
                    */
                    (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);

                    partition_mem_info =
                        &(f_mhsi_current_file_list_info.partitions_list.partition_mem_info[current_file_info->storage_partition_indx]);

                    partition_mem_info->reserv_addi_mem_used -= current_file_info->decompressed_size;

                    (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);
                }
            }
        }

        status = MHSI_CC_Collection_RemoveFileFromList(
                                        &current_list->mhsi_file_list,
                                        current_file_info);

        current_file_info = temp_file_info;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_FU_MoveListFromUpdationToCurrent
 *****************************************************************************/
 /*!
 *  \brief         Move the from updation to current.
 *                 MHSI_CC_UPDATION_STATE_MOVE_LIST_FROM_UPDATION_TO_CURRENT
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Updation list files fully collected or partially collected.
 *
 *  \post          List will be moved to current and collection will happen.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_FU_MoveListFromUpdationToCurrent(void)
{
    MHSI_CC_FL_FILE_INFO*    current_file_info;
    MHSI_INT_STATUS          status = MHSI_INT_STATUS_OK;
    MHSI_CFG_INFO            source_cfg_info;
    MHSI_CONFIG_STORAGE_INFO storage_cfg_info;
    bool                     push_to_free_list = false;
    bool                     val = false;
    uint32_t                 ii;
    MHSI_CC_PARTITION_MEMORY_INFO *temp_mem_info;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_FU_MoveListFromUpdationToCurrent");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.updation_list);

    /* Mark updates_during_updates_list as updation list */
    temp_mem_info = f_mhsi_cc_updates_handler.current_list->partitions_list.partition_mem_info;

    *f_mhsi_cc_updates_handler.current_list = *f_mhsi_cc_updates_handler.updation_list;

    f_mhsi_cc_updates_handler.updation_list->partitions_list.partition_mem_info = temp_mem_info;

    MHSI_LOG_INFO1(("FU Min Depth Replacement"));

    MHSI_CC_Collection_InvalidateList(
                            f_mhsi_cc_updates_handler.updation_list,
                            push_to_free_list);


    /* reset the memory used for updation from the additional memory */
    for(ii = 0U; ii < f_mhsi_cc_updates_handler.current_list->partitions_list.num_partitions; ii++)
    {
        f_mhsi_cc_updates_handler.current_list->partitions_list.partition_mem_info[ii].memory_taken_from_additional = 0U;
    }

    current_file_info = (void *)f_mhsi_cc_updates_handler.current_list->mhsi_file_list.head;

    while(current_file_info != NULL)
    {
        if((current_file_info->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION) ||
           (current_file_info->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED))
        {
            current_file_info->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
        }
        else if(MHSI_IS_STATUS_SET(current_file_info->file_collection_status,
                              MHSI_CC_INT_FILE_COLLECTED))
        {
            MHSI_LOG_INFO1(("File %s collected with dcmp_strategy 0X%X.",
                            current_file_info->cmp_storage_filename,
                            current_file_info->file_decmp_strategy));

            /* if the file has been moved whilst in its compressed state, or
               if the file hasn't been decompressed yet in its final destination -
               decompress it now. */
            if((MHSI_IS_STATUS_SET(current_file_info->file_decmp_strategy,
                                   MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED))||
               (!MHSI_IS_STATUS_SET(current_file_info->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
            {
                MHSI_SET_STATUS(current_file_info->file_decmp_strategy,
                    MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION);

                status = MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy(current_file_info);

                if(status != MHSI_INT_STATUS_OK)
                {
                    MHSI_LOG_ERROR(("Failed to decompress file %s from parition %d to %d",
                                    current_file_info->filename,
                                    current_file_info->temp_storage_partition_indx,
                                    current_file_info->storage_partition_indx));
                }
                else
                {
                    partition_mem_info =
                        &(f_mhsi_cc_updates_handler.current_list->partitions_list.partition_mem_info[current_file_info->temp_storage_partition_indx]);

                        if((MHSI_IS_STATUS_SET(current_file_info->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)) &&
                           (MHSI_IS_STATUS_SET(current_file_info->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
                        {
                            MHSI_LOG_INFO1(("File is Keep Always Decomp"));
                            partition_mem_info->file_storage_memory_used -=
                                            current_file_info->compressed_size;

                            partition_mem_info->file_storage_memory_used +=
                                            current_file_info->decompressed_size;
                        }
                        else
                        {
                            MHSI_LOG_INFO1(("File is not Keep Always Decomp"));
                        }

                    if(!MHSI_IS_STATUS_SET(current_file_info->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED))
                    {
                        MHSI_RESET_STATUS(current_file_info->file_decmp_strategy,
                                          MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED);
                    }
                }
            }

            if((MHSI_IS_STATUS_SET(current_file_info->file_decmp_strategy,
                                MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))&&
               (!MHSI_IS_STATUS_SET(current_file_info->file_decmp_strategy,
                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
            {
                MHSI_LOG_ERROR(("File %s should heve been decompressed by now. dcmp stratgy = 0x%x",
                                 current_file_info->cmp_storage_filename,
                                 current_file_info->file_decmp_strategy));
            }

            MHSI_LOG_INFO1(("File collected - now move to final destination"));

            temp_mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(
                                            f_mhsi_cc_updates_handler.current_list,
                                            current_file_info->temp_storage_partition_indx);

            partition_mem_info = MHSI_CC_GET_PARTITION_MEM_INFO(f_mhsi_cc_updates_handler.current_list,
                                                        current_file_info->storage_partition_indx);

            status = MHSI_CC_Collection_MoveFile(current_file_info,
                                                 temp_mem_info,
                                                 partition_mem_info);

            if(status != MHSI_INT_STATUS_OK)
            {
                MHSI_LOG_ERROR(("Failed to move file %s from parition %d to %d",
                                current_file_info->filename,
                                current_file_info->temp_storage_partition_indx,
                                current_file_info->storage_partition_indx));
            }

            MHSI_CC_UpdateFileStatusToClients(current_file_info, MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);
        }
        else
        {
            MHSI_LOG_WARN(("File %s neither collected nor set to be scheduled", current_file_info->filename));
        }
        current_file_info = current_file_info->next;
    }

    MHSI_LOG_INFO1(("Full Update memory details for current list"));
    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

    /* Update               : Full Update
     * Update_during_updates: Full/Partial Update
     * --> 1. Delete updation list and make updates_during_updates_list as updation list.
     *     2. Start Full/Partial update from beginning
     *     3. Enable directory.db monitoring
     */

    if(
        (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates) ||
        (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates))
    {
        /* Mark updates_during_updates_list as updation list */
        *f_mhsi_cc_updates_handler.updation_list =
                *f_mhsi_cc_updates_handler.updates_during_updates_list;

        MHSI_CC_Collection_InvalidateList(
                        f_mhsi_cc_updates_handler.updates_during_updates_list,
                        push_to_free_list);

        f_mhsi_cc_updates_handler.updates_during_updates_list = NULL;

        /* Start the full updation sequence */
        f_mhsi_cc_updates_handler.sequence_index =
                     MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;

        if(MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
        {
            f_mhsi_cc_updates_handler.updation_type = MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE;
        }
        else
        {
            f_mhsi_cc_updates_handler.updation_type = MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;
        }

        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates =
                                            MHSI_CC_UPDATION_TYPE_START;

        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);
        MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

        /* Enable the directory.db monitoring */
        status = MHSI_CC_AcquireDirectoryDbFile( source_cfg_info.source_type,
                                                 storage_cfg_info.file_system,
                                                 f_mhsi_cc_updates_handler.is_user_lang_change);
    }
    else
    {
        /*
         * The max compressed segment size should be locked by collection inorder
         * to utilize that for decompressing the last segment. After replacement
         * the full update becomes the normal collection and so locking the max
         * compressed size is required
         * There is no need to lock if there is any update during update as that
         * will be handled by the update
         */

        for(ii = 0U; ii < f_mhsi_cc_updates_handler.current_list->partitions_list.num_partitions; ii++)
        {
            f_mhsi_cc_updates_handler.current_list->partitions_list.partition_mem_info[ii].memory_taken_from_additional =
            f_mhsi_cc_updates_handler.current_list->partitions_list.partition_mem_info[ii].max_cmp_segment_size;
        }
        f_mhsi_cc_updates_handler.sequence_index = MHSI_CC_UPDATION_STATE_COMPLETE;
        f_mhsi_cc_updates_handler.updation_list = NULL;
    }

    if(f_segment_replacement_mutex_locked)
    {
        f_segment_replacement_mutex_locked = false;
        MHSI_CC_SetSegmentReplacementInProgress(val);
        MHSI_UnLockSegmentReplacementMutex();
    }
    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_DecideUpdateListLoadingWithFreeMemory
 *****************************************************************************/
 /*!
 *  \brief         Decide the files to be collected in the updation list based on the
 *                 available memory
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go updates.
 *
 *  \post          If enough memory available for atleast one sement then will go for
 *                 updation, otherwise some collected files from the current list
 *                 needs to be deleted for the same.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideUpdateListLoadingWithFreeMemory(
                                            const MHSI_LIST_INFO*   current_list,
                                            const MHSI_LIST_INFO*   updation_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    MHSI_LIST_COMPARISION_INFO  comparsion_info;
    uint32_t                memory_required_todo_updation = 0U;
    uint32_t                available_memory_for_updation = 0U;
    uint32_t                memory_used_by_updation_list = 0U;
    uint32_t                additional_memory_used = 0U;
    uint32_t                prev_node_end_time                      = 0U;
    uint32_t                update_file_size                        = 0U;
    MHSI_INT_FILE_PRIORITY  prev_file_priority                      = MHSI_INT_FILE_PRIORITY_START;
    bool                    update_list_comparison = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_DecideUpdateListLoadingWithFreeMemory");
    MHSI_LOG_FN_ENTRY();

    /*
     * If enough mem not available even for acquiring one segment the current file
     * acquisition is stopped. Once the file loading is stopped, the file list
     * needs to be compared for the actual change because there might be a case,
     * some of the files having the file strategy MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE
     * because they were being acquired have to be changed now to
     * MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED because the file acquisition has been stopped.
     *
     */
    if(MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_list->loading_status)
    {
        MHSI_CC_Collection_CompareLists(
                                        current_list,
                                        updation_list,
                                        update_list_comparison,
                                        &comparsion_info);
    }

    (void)MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                        current_list,
                                                        current_list->partitions_list.num_partitions - 1U,
                                                        &available_memory_for_updation,
                                                        &additional_memory_used);

   /*
     * Partial Update: The files in the updation list which are collected but not replaced
     *                 cannot be considered as free memory from updation list
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED)
        {
            memory_used_by_updation_list += update_file_node->compressed_size;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_INFO1(("PU Free Memory:"));
    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

    available_memory_for_updation -= memory_used_by_updation_list;

    /*
     * Decide the files to be collected in the updation list based on the
     * available memory
     * Check, if atleast one segment can be scheduled with the available memory
     * If not delete the collected files from the current list to gain the memory
     * for collecting atleast one segmant
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        MHSI_LOG_INFO1(("PU Fn %s stra %u coll_sta 0x%X com_si %u",
                        update_file_node->filename,
                        update_file_node->file_strategy,
                        update_file_node->file_collection_status,
                        update_file_node->compressed_size));
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
        {
            /*
             * Priority is considerd along with end time because to differentiate
             * between the segments as there might be a case where though the end
             * time of the file is same but the priority is different.
             * Example: Extended DB can have the same end Time as of Event and String File
             * but it cannot be considered as part of the segment for collection
             */
            if((prev_node_end_time != 0U) &&
               (prev_file_priority != MHSI_INT_FILE_PRIORITY_START) &&
                ((prev_node_end_time != update_file_node->end_date_time) ||
                 (prev_file_priority != update_file_node->file_priority)))
            {
                break;
            }
            memory_required_todo_updation += update_file_node->compressed_size;
            prev_file_priority = update_file_node->file_priority;
            prev_node_end_time = update_file_node->end_date_time;

            update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_INFO1(("PU Mem_req %u Avail_mem %u",
                        memory_required_todo_updation,
                        available_memory_for_updation));
    if(memory_required_todo_updation > available_memory_for_updation)
    {
        MHSI_LOG_INFO2(("enough memory not available for updation for even one segment"));

        /*
         * if the additional memory is used to decompress the files,
         * request QC to release the same so that some files
         */
        if((additional_memory_used > 0U) && (additional_memory_used >= memory_required_todo_updation))
        {
            status = MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN;
        }
        else
        {
            /*
             * If enough mem not available even for acquiring one segment -
             * and if Fileloader is not stopped, stop the same so that some memory can be gained
             *
             */
             MHSI_LOG_INFO3(("Current File Loader state %u",current_list->loading_status));

            if(
                (MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_list->loading_status) ||
                ((MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED == current_list->loading_status)))
            {
                if(additional_memory_used > 0U)
                {
                    status = MHSI_INT_STATUS_STOP_QC_ACCESS_FOR_MEM_GAIN;
                }
                else
                {
                    MHSI_LOG_INFO3(("Some of the files needs to be deleted from the current list to gain memory "));
                    status = MHSI_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                MHSI_LOG_INFO3(("File loader needs to be stopped"));

                status = MHSI_INT_STATUS_ASYNC;
            }
        }
    }
    else
    {
        MHSI_LOG_INFO1(("Enough memory available for acquiring atleast one segment"));

        /*
         * Now check if more than 1 segment can be acquired with free memory
         * mark the same as "Collect Now"
         */
        while(update_file_node != NULL)
        {
            MHSI_LOG_INFO2(("file name %s strategy 0x%X",
                        update_file_node->filename,
                        update_file_node->file_strategy));
            if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
            {
                update_file_size += update_file_node->compressed_size;
                if(update_file_size > (available_memory_for_updation - memory_required_todo_updation))
                {
                    break;
                }
                update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
            }
            update_file_node = update_file_node->next;
        }

        /* Mark the remaining files as "Collect after updation" */
        MHSI_LOG_INFO2(("For rest of the files mark as collect after updation"));
        while(update_file_node != NULL)
        {
            MHSI_LOG_INFO2(("file name %s strategy 0x%X",
                            update_file_node->filename,
                            update_file_node->file_strategy
                            ));
            /* Mark the rest of the nodes as "MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION" */
            if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
            {
                MHSI_LOG_INFO2(("update file name %s set as after updation", update_file_node->filename));
                update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
            }
            update_file_node = update_file_node->next;
        }
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_DecideFilesToBeReleasedToGainMemory
 *****************************************************************************/
 /*!
 *  \brief         If enough free memory is not available to collect minimum
 *                 depth files and memory can be gained by releasing some of the
 *                 files therby deleting the decompressed files which were decompressed
 *                 on the fly (strategy is to "keep as compressed" and decompress
 *                 as and when requested by QC).
 *                 Even if doing this , enough memory cannot be gained, then
 *                 decide files from the current list that needs to be deleted
 *                 and request QC to release the same
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go updates.
 *
 *  \post          files to be deleted should be decided to get enough memory
 *                 to for updates.
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideFilesToBeReleasedToGainMemory(
                                    const MHSI_LIST_INFO *current_list,
                                    const MHSI_LIST_INFO *updation_list)
{
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    uint32_t                memory_used_by_updation_list            = 0U;
    uint32_t                memory_to_be_kept_in_current_list       = 0U;
    uint32_t                available_memory_for_updation           = 0U;
    uint32_t                memory_required_todo_updation           = 0U;
    uint32_t                prev_node_end_time                      = 0U;
    uint32_t                additional_memory_used                  = 0U;
    uint32_t                memory_gained_by_releasing_files        = 0U;
    MHSI_INT_FILE_PRIORITY  prev_file_priority                      = MHSI_INT_FILE_PRIORITY_START;


    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_DecideFilesToBeDeletetedToGainMemory");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                        current_list,
                                                        current_list->partitions_list.num_partitions - 1U,
                                                        &available_memory_for_updation,
                                                        &additional_memory_used);

   /*
     * Partial Update: The files in the updation list which are collected but not replaced
     *                 cannot be considered as free memory from updation list
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED)
        {
            memory_used_by_updation_list += update_file_node->compressed_size;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_INFO1(("Partial update memory stats"));
    MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

    /*
     * Decide the files to be collected in the updation list based on the
     * available memory
     * Check, if atleast one segment can be scheduled with the available memory
     * If not delete the collected files from the current list to gain the memory
     * for collecting atleast one segment
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)
        {
            /*
             * Priority is considerd along with end time because to differentiate
             * between the segments as there might be a case where though the end
             * time of the file is same but the priority is different.
             * Example: Extended DB can have the same end Time as of Event and String File
             * but it cannot be considered as part of the segment
             */
            if((prev_node_end_time != 0U) &&
               (prev_file_priority != MHSI_INT_FILE_PRIORITY_START) &&
                ((prev_node_end_time != update_file_node->end_date_time) ||
                 (prev_file_priority != update_file_node->file_priority)))
            {
                break;
            }
            memory_required_todo_updation += update_file_node->compressed_size;
            prev_file_priority = update_file_node->file_priority;
            prev_node_end_time = update_file_node->end_date_time;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_INFO3(("Required memory %u",memory_required_todo_updation));

    status = MHSI_CC_Collection_MarkFilesToBeReleasedForGainingRequiredMemory(
                                                current_list,
                                                current_list->partitions_list.num_partitions - 1U,
                                                (bool)true,
                                                0U,
                                                &memory_gained_by_releasing_files);


    /* sai: discuss with pooja to change this: better to have it as equal to???*/
    available_memory_for_updation +=
                    (memory_gained_by_releasing_files - memory_used_by_updation_list);

    MHSI_LOG_INFO1(("PU Mem_gained %u Mem_used %u Avail_Mem %u",
                        memory_gained_by_releasing_files,
                        memory_used_by_updation_list,
                        available_memory_for_updation));

    if(available_memory_for_updation >= memory_required_todo_updation)
    {
        status = MHSI_INT_STATUS_OK;
    }
    else
    {
        memory_to_be_kept_in_current_list =
            (memory_required_todo_updation - available_memory_for_updation);

        MHSI_LOG_INFO3(("Memory to be retained in the current list %u",
                                memory_to_be_kept_in_current_list));
        MHSI_LOG_INFO1(("PU Going to Delete Files"));
        status = MHSI_CC_Collection_PU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                                    current_list,
                                                    memory_to_be_kept_in_current_list);
    }

    /* change the file status to collect now --> to be collected for the files which are set now */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        MHSI_LOG_INFO2(("file name %s strategy 0x%X",
                    update_file_node->filename,
                    update_file_node->file_strategy));
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)
        {
            update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_DecideFilesToBeDeletetedToGainMemory
 *****************************************************************************/
 /*!
 *  \brief         This will decide the files to be deleted from the current list
 *                 to gain memory for atleast one segment
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *  \param[in]     memory_required_todo_updation - memory required
 *  \param[in]     available_memory_for_updation - available memory
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go for partial updates.
 *
 *  \post          If enough memory available for atleast one sement then will go for
 *                 updation, otherwise some collected files from the current list
 *                 needs to be deleted for the same.
 *****************************************************************************/
static void MHSI_CC_Collection_PU_DecideFilesToBeDeletetedToGainMemory(
                                            const MHSI_LIST_INFO*   current_list,
                                            const MHSI_LIST_INFO*   updation_list)
{
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    uint32_t                memory_used_by_updation_list            = 0U;
    uint32_t                memory_to_be_kept_in_current_list       = 0U;
    uint32_t                available_memory_for_updation           = 0U;
    uint32_t                memory_required_todo_updation           = 0U;
    uint32_t                prev_node_end_time                      = 0U;
    uint32_t                additional_memory_used                  = 0U;
    MHSI_INT_FILE_PRIORITY  prev_file_priority                      = MHSI_INT_FILE_PRIORITY_START;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_DecideFilesToBeDeletetedToGainMemory");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                current_list,
                                                current_list->partitions_list.num_partitions - 1U,
                                                &available_memory_for_updation,
                                                &additional_memory_used);

    MHSI_LOG_INFO1(("Free Memory for update %u",available_memory_for_updation));

        partition_mem_info =
            &(current_list->partitions_list.partition_mem_info[current_list->partitions_list.num_partitions - 1U]);

   /*
     * Partial Update: The files in the updation list which are collected but not replaced
     *                 cannot be considered as free memory from updation list
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED)
        {
            memory_used_by_updation_list += update_file_node->compressed_size;
        }
        update_file_node = update_file_node->next;
    }

    available_memory_for_updation -= memory_used_by_updation_list;

    MHSI_LOG_INFO1(("Memory available for update %u memory_used_by_updation_list %u",
                    available_memory_for_updation,
                    memory_used_by_updation_list));

    /*
     * Decide the files to be collected in the updation list based on the
     * available memory
     * Check, if atleast one segment can be scheduled with the available memory
     * If not delete the collected files from the current list to gain the memory
     * for collecting atleast one segment
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)
        {
            /*
             * Priority is considerd along with end time because to differentiate
             * between the segments as there might be a case where though the end
             * time of the file is same but the priority is different.
             * Example: Extended DB can have the same end Time as of Event and String File
             * but it cannot be considered as part of the segment
             */
            if((prev_node_end_time != 0U) &&
               (prev_file_priority != MHSI_INT_FILE_PRIORITY_START) &&
                ((prev_node_end_time != update_file_node->end_date_time) ||
                 (prev_file_priority != update_file_node->file_priority)))
            {
                break;
            }
            memory_required_todo_updation += update_file_node->compressed_size;
            prev_file_priority = update_file_node->file_priority;
            prev_node_end_time = update_file_node->end_date_time;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_INFO3(("Required memory %u",memory_required_todo_updation));

    MHSI_LOG_INFO3(("Available free Memory %d Required memory %u",
                            available_memory_for_updation,
                            memory_required_todo_updation));

    memory_to_be_kept_in_current_list =
                    ((partition_mem_info->file_storage_memory_used) -
                    (memory_required_todo_updation - available_memory_for_updation));

    MHSI_LOG_INFO3(("Memory to be retained in the current list %u",
                            memory_to_be_kept_in_current_list));

    (void)MHSI_CC_Collection_PU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                                    current_list,
                                                    memory_to_be_kept_in_current_list);

    /* change the file status to collect now --> to be collected for the files which are set now */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        MHSI_LOG_INFO2(("file name %s strategy 0x%X",
                    update_file_node->filename,
                    update_file_node->file_strategy));
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW)
        {
            update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_DecideFilesToBeReleasedForReplacingUpdatedFile
 *****************************************************************************/
 /*!
 *  \brief         This function will decide the files to be released by QC(if any)
 *                 so that the updated file can be replaced to the current list
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, files are acquired
 *
 *  \post          will decide whether the files should be replace in current list
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideFilesToBeReleasedForReplacingUpdatedFile(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   update_file_node = NULL;
    MHSI_CC_FL_FILE_INFO*   current_file_node = NULL;
    uint32_t                total_mem_reqd_for_updating_updated_files = 0U;
    uint32_t                memory_available_for_gaining_in_current_list = 0U;
    uint32_t                memory_required_to_be_gained_by_deleting_files = 0U;
    uint32_t                memory_used_by_updation_list    = 0U;
    uint32_t                memory_to_be_kept_in_current_list = 0U;
    uint32_t                memory_available_for_updating_files = 0U;
    uint32_t                additional_memory_used = 0U;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int                     indicator = 0;
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_DecideFilesToBeReleasedForReplacingUpdatedFile");
    MHSI_LOG_FN_ENTRY();

    (void)MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                current_list,
                                                current_list->partitions_list.num_partitions - 1U,
                                                &memory_available_for_updating_files,
                                                &additional_memory_used);

    MHSI_LOG_INFO1(("Free Memory for update %u",memory_available_for_updating_files));

    /*
     * Partial Update: The files in the updation list with the following strategy
     *                 cannot be considered as free memory from updation list
     *                 as the file collection for the same is going on with the
     *                 available meory
     *                 ----Files which are set for collection
     *                 ----Files which are collected but not replaced
     *                 ----Files which are collected and waiting to be replaced once
     *                     QC access is stopped
     */
    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        if((update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_NOW) ||
            (update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED) ||
            (update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED))
        {
            memory_used_by_updation_list += update_file_node->compressed_size;
        }
        update_file_node = update_file_node->next;
    }

    memory_available_for_updating_files -= memory_used_by_updation_list;

    MHSI_LOG_INFO1(("Total Memory available for update %u",memory_available_for_updating_files));

    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        /* Check the memory required for decompressing the updated collected files */
        if(
            MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED ==
                                update_file_node->file_strategy)
        {
            /*
             * Need to consider only decompressed size as compressed file
             * is already stored
             */
            if(MHSI_IS_STATUS_SET(
                       update_file_node->file_decmp_strategy,
                       MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
            {
                total_mem_reqd_for_updating_updated_files +=
                                    update_file_node->decompressed_size;
            }

            current_file_node = (void *)current_list->mhsi_file_list.head;
            while(current_file_node != NULL)
            {
                if((update_file_node->file_type == current_file_node->file_type) &&
                    (update_file_node->end_date_time == current_file_node->end_date_time))
                {
                    if((MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true) &&
                       (update_file_node->file_type == MHSI_INT_FILE_TYPE_STRING))
                    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        if(ERR_IS_OK(strncmp_s((const char *)update_file_node->lang, strnlen_s(update_file_node->lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS),
                           (const char *)current_file_node->lang, strnlen_s(current_file_node->lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS), &indicator)) &&
                           (indicator != 0))
#else
                        if(strncmp((const char*)update_file_node->lang, (const char*)current_file_node->lang, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS-1)) != 0)
#endif
                        {
                            current_file_node = current_file_node->next;
                            continue;
                        }
                    }
                    /*
                     * If the file has been newly added, the node will be present
                     * in the current list
                     */
                    if(MHSI_IS_STATUS_SET(current_file_node->file_collection_status,
                                          MHSI_CC_INT_FILE_COLLECTED))
                    {
                        /*
                         * Memory can be made available by deleting the existing
                         * file from the current list
                         */
                        if(MHSI_IS_STATUS_SET(
                                   current_file_node->file_decmp_strategy,
                                   MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                        {
                            memory_available_for_updating_files +=
                                                current_file_node->decompressed_size;
                        }
                        else
                        {
                            memory_available_for_updating_files +=
                                                current_file_node->compressed_size;
                        }
                        current_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY;
                    }
                    status = MHSI_INT_STATUS_OK;
                    break;
                }
                current_file_node = current_file_node->next;
            }
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_INFO3(("Memory required for replacing the updated files %u",total_mem_reqd_for_updating_updated_files));

    MHSI_LOG_INFO3(("Total Memory available for replacing the files %u",memory_available_for_updating_files));

    /*
     * Once the current list fles are marked to be deleted , check if after
     * deleting the same, if memory is enough for the files to be replaced
     * from the updated list
     */
     if(total_mem_reqd_for_updating_updated_files > memory_available_for_updating_files)
     {
         MHSI_LOG_INFO3(("enough Memory not available for replacing the file "));

        memory_required_to_be_gained_by_deleting_files =
                (total_mem_reqd_for_updating_updated_files - memory_available_for_updating_files);

         MHSI_LOG_INFO3(("Memory to be gained by deleting the files from current list %u",
                        memory_required_to_be_gained_by_deleting_files));

        /* Get the available memory */
        current_file_node = (void *)current_list->mhsi_file_list.head;
        while(current_file_node != NULL)
        {
            if(
                (MHSI_IS_STATUS_SET(current_file_node->file_collection_status,
                                   MHSI_CC_INT_FILE_COLLECTED)) &&
                (current_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY))
            {
                if(MHSI_IS_STATUS_SET(
                                   current_file_node->file_decmp_strategy,
                                   MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                {
                    memory_available_for_gaining_in_current_list += current_file_node->decompressed_size;
                }
                else
                {
                    memory_available_for_gaining_in_current_list += current_file_node->compressed_size;
                }
            }
            current_file_node = current_file_node->next;
        }

        memory_to_be_kept_in_current_list =
                    (memory_available_for_gaining_in_current_list -
                    memory_required_to_be_gained_by_deleting_files);

        status = MHSI_CC_Collection_PU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                                    current_list,
                                                    memory_to_be_kept_in_current_list);
     }
     else
     {
           MHSI_LOG_INFO3(("enough Memory available for replacing the file"));
     }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_MarkFilesToBeDeletetedToGainRequiredMemory
 *****************************************************************************/
 /*!
 *  \brief         This function will mark the files to be deleted to gain the required
 *                  memory
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     memory_to_be_retailed_in_current_list - deleting the nodes from
 *                 the current list with retaining nodes with the memory mentioned
 *                 by this parameter
 *
 *  \pre           directory database version changed, need to collect updated
 *                 files, enough memory not available to go for partial updates.
 *
 *  \post          If enough memory available for atleast one sement then will go for
 *                 updation, otherwise some collected files from the current list
 *                 needs to be deleted for the same.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_PU_MarkFilesToBeDeletetedToGainRequiredMemory(
                                                    const MHSI_LIST_INFO* current_list,
                                                    uint32_t        memory_to_be_retailed_in_current_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    MHSI_CC_FL_FILE_INFO*   current_file_node = NULL;
    uint32_t                total_file_memory = 0U;
    uint32_t                memory_gained = 0U;


    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_CompareListAfterFileDeletion");
    MHSI_LOG_FN_ENTRY();

    current_file_node = (void *)current_list->mhsi_file_list.head;
    while(current_file_node != NULL)
    {
        if(
            (MHSI_IS_STATUS_SET(
                          current_file_node->file_collection_status,
                          MHSI_CC_INT_FILE_COLLECTED)) &&
            (current_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY))
        {
            if(MHSI_IS_STATUS_SET(
                           current_file_node->file_decmp_strategy,
                           MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
            {
                total_file_memory += current_file_node->decompressed_size;
            }
            else
            {
                total_file_memory += current_file_node->compressed_size;
            }

            if(total_file_memory > memory_to_be_retailed_in_current_list)
            {
                break;
            }
        }
        current_file_node = current_file_node->next;
    }

    /* After gaining the memory, mark the node as "to be deleted" */
    if(current_file_node != NULL)
    {
        MHSI_CC_Collection_MarkFilesToBeDeletedToGainMemory(
                                                    current_list,
                                                    current_file_node,
                                                    &memory_gained);
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_CompareListAfterFileDeletion
 *****************************************************************************/
 /*!
 *  \brief         Once some of the files from the current list are deleted either
 *                 to gain memory for collection of updated files or for gaining
 *                 memory to replace the updated files to the current list,
 *                 there might be a chance that some of the file in the Update list,
 *                 marked as "USE FROM CURRENT" is deleted from the current list.
 *                 This function checks for this and these files in the Update
 *                 list are marked as "Collect After Update"
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *****************************************************************************/
static void MHSI_CC_Collection_PU_CompareListAfterFileDeletion(
                                                const MHSI_LIST_INFO *current_list,
                                                const MHSI_LIST_INFO *updation_list)
{
    MHSI_CC_FL_FILE_INFO*   current_list_node;
    MHSI_CC_FL_FILE_INFO*   update_list_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_CompareListAfterFileDeletion");
    MHSI_LOG_FN_ENTRY();

    /*
     * Once the files marked "To Be Deleted" in the current list are deleted
     * there might be a chance that some of the file in the Update list, marked as
     * "USE FROM CURRENT" is deleted from the current list.
     * So now these files in the Update list should be marked as "Collect After Update"
     * "COLLECTED AND REPLACED" should also be checked as its possible that some
     * of the files which are collected and replaced can be deleted for acquiring
     * update. thsi is possible only when current segment gets acquired earlier than
     * previous segment and the current segment is the last segment.
     */
    update_list_node = (void *)updation_list->mhsi_file_list.head;

    while(update_list_node != NULL)
    {
        if((update_list_node->file_strategy == MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE) ||
           (update_list_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED))
        {
            current_list_node = (void *)current_list->mhsi_file_list.head;
            while(current_list_node != NULL)
            {
                if(current_list_node->file_type == update_list_node->file_type)
                {
                    if(strcmp(current_list_node->filename, update_list_node->filename) == 0)
                    {
                        /*
                         * If the file is found in the current list but is already deleted,
                         * change the strategy in the updation list as "collect after updation"
                         * since the file in the current list is deleted while gaining memory
                         */
                        if(MHSI_IS_STATUS_SET(
                                            current_list_node->file_collection_status,
                                            MHSI_CC_INT_FILE_DELETED))
                        {
                            MHSI_LOG_INFO3(("File %s Deleted for gaining memory should be marked to be collected",
                                        current_list_node->filename));
                            update_list_node->file_strategy =
                                        MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION;
                        }
                        break;
                    }
                }
                current_list_node = current_list_node->next;
            }
        }
        update_list_node = update_list_node->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_HandleUpdationSubSequence
 *****************************************************************************/
 /*!
 *  \brief         will take care handling the partial updation sub sequence
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory.db file is updated and some changes found so
 *                 handle the updation sequences.
 *
 *  \post
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_HandleUpdationSubSequence(void)
{
    MHSI_INT_STATUS           status = MHSI_INT_STATUS_OK;
    MHSI_CFG_INFO             source_cfg_info;
    MHSI_CONFIG_STORAGE_INFO  storage_cfg_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_HandleUpdationSubSequence");
    MHSI_LOG_FN_ENTRY();

    if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Locking the File Acces Mutex FAILED"));
    }
    else
    {
        /* Delete the files from the current list marked "to be deleted" */
        status = MHSI_CC_Collection_DeleteCurrentListRequiredFilesToGainMemory(
                                    f_mhsi_cc_updates_handler.current_list);

        /*
         * Once the files in the current list are deleted,
         * check if file in the Update list, marked as
         * "USE FROM CURRENT" are the one deleted.
         * These files in the Update list should be marked as
         * "Collect After Update"
         */
        MHSI_CC_Collection_PU_CompareListAfterFileDeletion(
                                    f_mhsi_cc_updates_handler.current_list,
                                                        f_mhsi_cc_updates_handler.updation_list);

        if(MHSI_INT_STATUS_OK == status)
        {
            /*
             * Once the files are deleted to gain memory for replaing the file
             * check if the file can be replaced to the current list
             */
            status = MHSI_CC_Collection_PU_UpdateUpdatedFilesToCurrentList(
                        f_mhsi_cc_updates_handler.current_list,
                        f_mhsi_cc_updates_handler.updation_list);

            if(status == MHSI_INT_STATUS_OK)
            {
                if(f_segment_replacement_mutex_locked)
                {
                    /* Unlock the Segment Replacement Mutex to allow QC to proceed
                     * in requesting files */
                    f_segment_replacement_mutex_locked = false;
                    MHSI_CC_SetSegmentReplacementInProgress(false);
                    MHSI_UnLockSegmentReplacementMutex();
                }
                /*
                 * Check if there are some files yet to be be released by QC.
                 * If there are none - check if all the files set for acquisition are
                 * acquired
                 */
                status = MHSI_CC_Collection_PU_CheckIfAnyFilesAreYetToBeReleasedByQC(
                                                    f_mhsi_cc_updates_handler.current_list);
                if(status == MHSI_INT_STATUS_OK)
                {
                    /* Reset the Partial Update Subsequence */
                    f_mhsi_cc_updates_handler.partial_update_sub_sequence_index =
                                            MHSI_CC_UPDATION_STATE_INITIAL;

                    if(MHSI_CC_UPDATION_TYPE_START==
                                    f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                    {
                        /*
                         * if all the files set for acquisition is completed, then
                         * check if there any files to be collected in the updation
                         * list
                         */
                        if(f_mhsi_cc_updates_handler.updation_list->loading_status ==
                                MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED)
                        {
                            /* The file collected status is updated in the current list */
                            MHSI_CC_Collection_PU_UpdateCollectionStatusToCurrentList(
                                                f_mhsi_cc_updates_handler.updation_list);

                            status = MHSI_CC_Collection_PU_CheckIfUpdateListCollectionCompleted(
                                            f_mhsi_cc_updates_handler.updation_list);
                            if(MHSI_INT_STATUS_OK == status)
                            {
                                f_mhsi_cc_updates_handler.updation_list->file_list_collection_state =
                                                                MHSI_CC_LIST_COLLECTION_STATE_COMPLETE;
                                f_mhsi_cc_updates_handler.sequence_index =
                                                        MHSI_CC_UPDATION_STATE_COMPLETE;
                            }
                            else
                            {
                                f_mhsi_cc_updates_handler.sequence_index =
                                        MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                            }
                            (void)MHSI_CC_Collection_HandleUpdationSequences();
                        }
                        else
                        {
                            MHSI_LOG_INFO3(("Some of the files are yet to be acquired"));
                        }
                    }
                    else if(
                            (MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates) ||
                            (MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE ==
                                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates))
                    {
                        /* Delete all the collected and not replaced files
                         * in the updation list
                         */
                        status = MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                                    f_mhsi_cc_updates_handler.updation_list,
                                                    f_mhsi_cc_updates_handler.updation_type);

                        if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                            f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
                        {
                            MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                    f_mhsi_cc_updates_handler.updation_list,
                                                    f_mhsi_cc_updates_handler.updates_during_updates_list);
                            /* Start the full updation sequence */
                            f_mhsi_cc_updates_handler.updation_type =
                                    MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE;
                        }
                        else
                        {
                            MHSI_LOG_INFO1(("Merge List and Start Partial Schedule Update"));

                            MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                    f_mhsi_cc_updates_handler.updation_list,
                                    f_mhsi_cc_updates_handler.updates_during_updates_list,
                                    MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE);
                        }

                        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

                        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);
                        MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                        /* Enable the directory.db monitoring */
                        status = MHSI_CC_AcquireDirectoryDbFile(
                                                        source_cfg_info.source_type,
                                                        storage_cfg_info.file_system,
                                                        f_mhsi_cc_updates_handler.is_user_lang_change);
                    }
                    else
                    {
                        /* To avoid Misra warning (Rule 14.10) */
                    }
                }
                else
                {
                    MHSI_LOG_INFO3(("Some of the files are yet to be released"));
                }
            }
            else
            {
                /* some of the files are yet to be replaced */
                MHSI_LOG_INFO3(("Some of the files are yet to be replaced"));
            }

            if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
            {
                MHSI_LOG_ERROR(("UnLocking the File Acces Mutex FAILED"));
            }
        }
    }
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_DecideFilesToBeUpdatedToCurrentList
 *****************************************************************************/
 /*!
 *  \brief         This function will check if the related segments for the
 *                 collected file are completed
 *                 If all are collected, the updated file will be replaced in the
 *                 current list. Otherwise this will be replaced when all the
 *                 related segments are collected
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *  \param[in]     file_collection_ptr - collected node
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, files are acquired
 *
 *  \post          will decide whether the files should be replace in current list
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideFilesToBeUpdatedToCurrentList(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list,
                                                MHSI_CC_FL_FILE_INFO*   file_collection_ptr)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_FL_FILE_INFO*   current_file_node = NULL;
    MHSI_CC_FL_FILE_INFO*   prev_file_node = NULL;
    bool                    is_segment_completed = true;
    MHSI_CC_FL_FILE_INFO*   file_node = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_DecideFilesToBeUpdatedToCurrentList");
    MHSI_LOG_FN_ENTRY();

    /* check if the segments related to the file acquired are collected
     * or not
     *            order in file list        collection status
     *
     * example 1: service                ->  collected
     *            string -0              ->  not collected
     *            event -0               ->  not collected
     *            is_segment_completed = true -> entire segment collected
     *
     * example 2: string-0              ->  collected
     *            event-0               ->  not collected
     *            is_segment_completed = false -> entire segment not collected
     *
     * example 3: string-0              ->  collected already
     *            event-0               ->  collected
     *            is_segment_completed = true -> entire segment collected
     *
     * example 4: string-0              ->  not collected
     *            event-0               ->  collected
     *            is_segment_completed = false  -> entire segment not collected
     *
     * example 5: string-0              ->  collected
     *            event-0               ->  collected already
     *            is_segment_completed = true -> entire segment collected
     */

    current_file_node = (void *)updation_list->mhsi_file_list.head;
    while(current_file_node != NULL)
    {
        if(MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true)
        {
            /*
             * For Services and Group database, since the end_date_time is MHSI_INVALID_TIME
             * the file can be replaced to the current list as and when acquired
             *
             * RMD String database is not a part of segment
             *
             */
            if((file_collection_ptr == current_file_node) &&
               ((current_file_node->end_date_time == MHSI_INVALID_TIME) ||
               (current_file_node->file_type  == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING)))
            {
                is_segment_completed = true;
                break;
            }
            /* As we have 2 string DBS and 1 event DB to be collected in this configuration we */
            /* need to check if all files in the segment are collected before setting */
            /* is_segment_completed as true */
            if((current_file_node != file_collection_ptr) &&
               (current_file_node->end_date_time == file_collection_ptr->end_date_time) &&
               (current_file_node->file_priority == file_collection_ptr->file_priority))
            {
                if((current_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED) &&
                   (current_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE))
                {
                    is_segment_completed = false;
                    break;
                }
            }
        }
        else
        {
            if(
               (file_collection_ptr == current_file_node) ||
               (!is_segment_completed))
            {
                is_segment_completed = false;

                /*
                 * For Services and Group database, since the end_date_time is MHSI_INVALID_TIME
                 * the file can be replaced to the current list as and when acquired
                 *
                 * RMD String database is not a part of segment
                 *
                 */
                if((file_collection_ptr == current_file_node) &&
                    ((current_file_node->end_date_time == MHSI_INVALID_TIME) ||
                    (current_file_node->file_type  == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING)) )
                {
                    is_segment_completed = true;

                    /* For Group,Service.db and RMD , no need to check for Segment completion */
                    prev_file_node = NULL;
                    break;
                }

               if((NULL != prev_file_node) &&
                  (prev_file_node->end_date_time == current_file_node->end_date_time) &&
                  (prev_file_node->file_priority == current_file_node->file_priority))
                {
                    if(file_collection_ptr != current_file_node)
                    {
                        MHSI_LOG_INFO3(("Curr Node Strategy 0x%X",current_file_node->file_strategy));
                        if((current_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE) &&
                           (current_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED))
                        {
                            is_segment_completed = false;
                        }
                        else
                        {
                           MHSI_LOG_INFO3(("Curr Node: All related Segments are completed"));
                           is_segment_completed = true;
                        }
                        break;
                    }
                    else
                    {
                        MHSI_LOG_INFO3(("Prev Node Strategy 0x%X",current_file_node->file_strategy));
                        if((prev_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE) &&
                            (prev_file_node->file_strategy != MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED))
                        {
                            is_segment_completed = false;
                        }
                        else
                        {
                            MHSI_LOG_INFO3(("Prev Node: All related Segments are completed"));
                            is_segment_completed = true;
                        }
                        break;
                    }
                }
            }
        }
        prev_file_node = current_file_node;
        current_file_node = current_file_node->next;
    }

    MHSI_LOG_INFO3(("segment complete status %d",is_segment_completed));

    /*
     * Even though the Segment is completed, replace the files only if the
     * Current list acquisition is stopped.
     * Scenario: First time collection is in progress and Partial Update happens
     * Example:
     *        current list file set for acquisition    serv.db    event-0_1.db
     *        update list file set for acquisition     serv.db    event-0_2.db
     * In this case, File loader cancels "event-0_1.db" as it is no longer required
     * Since "serv.db" is same it continues to get acquire and handle is moved
     * to the new list. If the file acquired is replaced to the current list,
     * file loader considers that there is still some file to be scheduled and hence
     * never continues with the rest of the file
     */
    if(is_segment_completed)
    {
        if(MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true)
        {
            /* On segment complete we need to mark all the files in the segment */
            /* of currently collcted file as MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED */
            file_node = (void *)updation_list->mhsi_file_list.head;
            while(file_node != NULL)
            {
                if(((file_node == file_collection_ptr) && 
                    (file_node->file_strategy != MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE)) ||
                   ((file_node->end_date_time == file_collection_ptr->end_date_time) &&
                    (file_node->file_priority == file_collection_ptr->file_priority)))
                {
                    file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED;
                    if((MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_list->loading_status) ||
                       (MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED == current_list->loading_status))
                    {
                        status = MHSI_INT_STATUS_OK;
                        MHSI_LOG_INFO3(("Entire segment completed"));
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_CURRENT_FILE_LIST_ACQUISITION_NOT_STOPPED;
                        MHSI_LOG_INFO3(("Entire segment completed but cannot be replaced ",
                                    "because current list is still in use"));
                    }
                }
                file_node = file_node->next;
            }
        }
        else
        {
            if(NULL != current_file_node)
            {
                if(MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE != current_file_node->file_strategy)
                {
                    current_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED;

                    if((MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_list->loading_status) ||
                        (MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED == current_list->loading_status))
                    {
                        status = MHSI_INT_STATUS_OK;
                        MHSI_LOG_INFO3(("Entire segment completed"));
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_CURRENT_FILE_LIST_ACQUISITION_NOT_STOPPED;
                        MHSI_LOG_INFO3(("Entire segment completed but cannot be replaced "
                                        "because current list is still in use"));
                    }
                }
            }
            if(NULL != prev_file_node)
            {
                if(MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE != prev_file_node->file_strategy)
                {
                    prev_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED;
                    if((MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_list->loading_status) ||
                        (MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED == current_list->loading_status))
                    {
                        status = MHSI_INT_STATUS_OK;
                        MHSI_LOG_INFO3(("Entire segment completed"));
                    }
                    else
                    {
                        status = MHSI_INT_STATUS_CURRENT_FILE_LIST_ACQUISITION_NOT_STOPPED;
                        MHSI_LOG_INFO3(("Entire segment completed but cannot be replaced ",
                                    "because current list is still in use"));
                    }
                }
            }
        }
    }
    else
    {
        MHSI_LOG_INFO3(("Entire segment not completed"));
        file_collection_ptr->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED;
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_UpdateRecalculateMemoryInCurrentList
 *****************************************************************************/
 /*!
 *  \brief         Once the updated file which is not stored as decompressed, is
 *                 replaced in the current list, the reserved memory , additional
 *                 and memory taken from additional shoudl be updated accordingly
 *                 WARNING: Memory taken from additional is made to additional
 *                  memory if the additional goes less than the additional, which
 *                  can happen incase of huge variation in segment size
 *
 *  \param[in]     current_list - MHSI current file list
 *
 *  \pre           Updated Segment replaced in current list
 *
 *  \post          All current list varaibles should be recalculated
 *
 *****************************************************************************/
void MHSI_CC_Collection_PU_UpdateRecalculateMemoryInCurrentList(
                                                const MHSI_LIST_INFO *current_list)
{
    MHSI_CC_FL_FILE_INFO* temp_file_node;
    MHSI_CFG_ALL_INFO*    cfg_info;
    uint32_t              first_max_evt_db_size = 0U;
    uint32_t              second_max_evt_db_size = 0U;
    uint32_t              max_ext_evt_db_decomp_size = 0U;
    uint32_t              total_memory_size = 0U;
    uint32_t              reserved_search_result_memory = 0U;
    MHSI_CONFIG_STORAGE_INFO storage_info;
    uint32_t              ii;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;
    uint32_t                    used_memory = 0U;
    uint32_t                    free_memory = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_UpdateReservedMemoryInCurrentList");
    MHSI_LOG_FN_ENTRY();


    for(ii = 0U; ii < current_list->partitions_list.num_partitions; ii++)
    {
        MHSI_LOG_INFO3(("Calculating memory for partition %d",ii));

        partition_mem_info = &(current_list->partitions_list.partition_mem_info[ii]);

        temp_file_node = (void *)(current_list->mhsi_file_list.head);

        while(temp_file_node != NULL)
        {
            if(temp_file_node->temp_storage_partition_indx == ii)
            {
                if(temp_file_node->file_type == MHSI_INT_FILE_TYPE_EVENT)
                {
                    if(first_max_evt_db_size < temp_file_node->decompressed_size)
                    {
                        second_max_evt_db_size = first_max_evt_db_size;
                        first_max_evt_db_size  = temp_file_node->decompressed_size;
                    }
                    else if(second_max_evt_db_size < temp_file_node->decompressed_size)
                    {
                        second_max_evt_db_size = temp_file_node->decompressed_size;
                    }
                    else
                    {
                        /* To avoid Misra warnings */
                    }
                }
                else if(temp_file_node->file_type == MHSI_INT_FILE_TYPE_STRING_EXTENSION)
                {
                    if(max_ext_evt_db_decomp_size < temp_file_node->decompressed_size)
                    {
                        max_ext_evt_db_decomp_size = temp_file_node->decompressed_size;
                    }
                }
                else
                {
                    /* To avoid Misra warnings */
                }
            }
            temp_file_node = temp_file_node->next;

        }

        MHSI_LOG_INFO1(("Reserved Memory before file replacement %u",partition_mem_info->reserved_memory));

        (void)MHSI_CFG_RetrieveScheduleStorageInfo(ii,
                                                   &storage_info);
        MHSI_CFG_RetrieveAllInfo(&cfg_info);

        (void)MHSI_CC_FM_GetFileSystemStatistics(
                                           MHSI_CFG_STORAGE_INFO_INDX_RAM,
                                           storage_info.file_system,
                                           &total_memory_size,
                                           &used_memory,
                                           &free_memory);

        MHSI_LOG_INFO1(("storage_info.size %d, total_memory_size %d", storage_info.size, total_memory_size));
        if(storage_info.size < total_memory_size)
        {
            total_memory_size = storage_info.size;
        }


        reserved_search_result_memory = cfg_info->search_temp_db_size;

        total_memory_size -= (reserved_search_result_memory +
                              MHSI_CC_DIRDB_RESERVED_MEMORY_SIZE);

        partition_mem_info->reserved_memory = first_max_evt_db_size +
                                        second_max_evt_db_size +
                                        max_ext_evt_db_decomp_size;
        partition_mem_info->additional_memory = total_memory_size -
                                         (partition_mem_info->file_storage_memory_allocated +
                                          partition_mem_info->reserved_memory);

        if(partition_mem_info->additional_memory < partition_mem_info->memory_taken_from_additional)
        {
            partition_mem_info->memory_taken_from_additional = partition_mem_info->additional_memory;
        }
        MHSI_LOG_INFO1(("Reserved Memory after file replacement %u total %u addi %u",
                            partition_mem_info->reserved_memory,
                            total_memory_size,
                            partition_mem_info->additional_memory));

    }
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_ReplaceUpdatedFilesToCurrentList
 *****************************************************************************/
 /*!
 *  \brief         If all the segments related to the file acquired are collected
 *                 this function will replace the collected files to the cuirrent list
 *                 If the files in the current list are locked by QC, CC will request
 *                 to relase the same. Once these files are released, they are
 *                 deleted from the current list and then
 *                 replace the updated files to the current list.
 *                 while replacing these files, there might be that some of the
 *                 collected files are deleted from the current list to gain memory
 *                 for replacing; in this case need to check if the same files are
 *                 marked as "USE FROM CURRENT"; if this is the case then these
 *                 files in the Update list should be marked as
 *                 "Collect After Update"
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed for Partial Update and
 *                 updated files are acquired
 *
 *  \post          the updated files are replaced in the Current list
 *
 *****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_PU_ReplaceUpdatedFilesToCurrentList(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    bool            mutex_locked = false;
    bool            flag = false;
    MHSI_CFG_ALL_INFO       *all_cfg_info;


    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_ReplaceUpdatedFilesToCurrentList");
    MHSI_LOG_FN_ENTRY();

    MHSI_CFG_RetrieveAllInfo(&all_cfg_info);

    /* Once the enitre segment is collected, decide the files to be released
     * for updating the updated files to the current list
     */
    do
    {
        if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("Locking the File Acces Mutex"));
            break;
        }
        mutex_locked = true;

        status = MHSI_CC_Collection_PU_DecideFilesToBeReleasedForReplacingUpdatedFile(
                                                        current_list,
                                                        updation_list);

        if(status == MHSI_INT_STATUS_OK)
        {
            /*
             * all the segments related to the file acquired are collected
             * and the files to be replaced are marked "To Be Deleted"
             */
            if(f_mhsi_cc_updates_handler.partial_update_sub_sequence_index ==
                                MHSI_CC_UPDATION_STATE_INITIAL)
            {
                MHSI_LOG_INFO3(("Stop QC acces for Replacing the files"));

                status = MHSI_CC_Collection_StopCurrentListRequiredFilesQCAccess(
                                                            current_list);

                if(!f_segment_replacement_mutex_locked)
                {
                    /*
                     * Imp Task: Set the segment replacement to true
                     *  and lock the segment replacement Mutex
                     * This should be set because on replacement if
                     * QC try to request for any file should be awaited
                     * until teh file get replaced - otherwide the user
                     * will be returned with in info: which is not accepted
                     */
                    f_segment_replacement_mutex_locked = true;
                    MHSI_CC_SetSegmentReplacementInProgress(true);
                    MHSI_LockSegmentReplacementMutex();
                }
                /* If status is async wait for all the files to be released */
                if(status == MHSI_INT_STATUS_ASYNC)
                {
                    f_mhsi_cc_updates_handler.partial_update_sub_sequence_index =
                            MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS;

                    /* ULive01465718
                                        * If any file is released synchronously but returned async for that we will not post
                                        * QC access stopped event. So CC will be in waiting state forever, so after async,
                                        * we need to check whether all the files are released or not */

                    status = MHSI_CC_Collection_IsAnyFileLockedByQC(f_mhsi_cc_updates_handler.current_list,
                                                                    MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE,
                                                                    MHSI_INT_FILE_TYPE_ALL);
                }

                if(MHSI_INT_STATUS_OK == status)
                {
                    /* Reset the seq index as  all files are released synchronously */
                    f_mhsi_cc_updates_handler.partial_update_sub_sequence_index =
                                    MHSI_CC_UPDATION_STATE_INITIAL;
                    /*
                     * If all the files locked by QC are released, delete
                     * the files marked as "To Be Deleted", and then
                     * replace the updated files to the current list
                     */
                    status = MHSI_CC_Collection_DeleteCurrentListRequiredFilesToGainMemory(
                                f_mhsi_cc_updates_handler.current_list);

                    /*
                     * Once the files in the current list are deleted,
                     * check if file in the Update list, marked as
                     * "USE FROM CURRENT" are the one deleted.
                     * These files in the Update list should be marked as
                     * "Collect After Update"
                     */
                    MHSI_CC_Collection_PU_CompareListAfterFileDeletion(
                                        f_mhsi_cc_updates_handler.current_list,
                                        f_mhsi_cc_updates_handler.updation_list);

                    MHSI_LOG_INFO3(("Replace the files"));

                    if(MHSI_INT_STATUS_OK == status)
                    {
                         MHSI_LOG_INFO3(("Replace the files to the current list"));

                         /* Move the updated files to the current list
                          * and  decompress the same
                          */

                        if(false == all_cfg_info->is_multiple_memory)
                        {
                            status = MHSI_CC_Collection_PU_UpdateUpdatedFilesToCurrentList(
                                    f_mhsi_cc_updates_handler.current_list,
                                    f_mhsi_cc_updates_handler.updation_list);
                        }
                        else
                        {
                            status = MHSI_CC_Collection_MM_PU_UpdateUpdatedFilesToCurrentList(
                                    f_mhsi_cc_updates_handler.current_list,
                                    f_mhsi_cc_updates_handler.updation_list);
                        }

                        if(status == MHSI_INT_STATUS_OK)
                        {
                            if(f_segment_replacement_mutex_locked)
                            {
                                /* The below local variable is required as in PU
                                 * the replacement does not happen in a single
                                 * sequence */
                                f_segment_replacement_mutex_locked = false;
                                MHSI_CC_SetSegmentReplacementInProgress(false);
                                MHSI_UnLockSegmentReplacementMutex();
                                /* segment replacement should be reset as segment
                                 * has been replaced in current list - So, Qc
                                 * will get chance now and take the file */
                            }
                            MHSI_LOG_INFO3(("Updation List loading Status %u",f_mhsi_cc_updates_handler.updation_list->loading_status));
                            f_mhsi_cc_updates_handler.partial_update_sub_sequence_index =
                                            MHSI_CC_UPDATION_STATE_INITIAL;

                            if(f_mhsi_cc_updates_handler.updation_list->loading_status ==
                                        MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED)
                            {
                                /*
                                 * While the updated files were being replaced to the
                                 * current list, the entire file collection was completed,
                                 * check if any of the updated files are yet to be
                                 * collected
                                 */
                                status = MHSI_CC_Collection_PU_CheckIfUpdateListCollectionCompleted(
                                        f_mhsi_cc_updates_handler.updation_list);
                                if(MHSI_INT_STATUS_OK == status)
                                {
                                    f_mhsi_cc_updates_handler.sequence_index =
                                                            MHSI_CC_UPDATION_STATE_COMPLETE;
                                }
                                else
                                {
                                    f_mhsi_cc_updates_handler.sequence_index =
                                            MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;
                                }
                                (void)MHSI_CC_Collection_HandleUpdationSequences();
                            }
                        }
                        else
                        {
                            MHSI_LOG_WARN(("Error while replacing the files to the currentr list"));
                        }
                    }
                    else
                    {
                        MHSI_LOG_WARN(("Deletion of files from the current list failed"));
                    }
                }
                else
                {
                    MHSI_LOG_WARN(("Wait for QC to release files"));
                    if(f_segment_replacement_mutex_locked)
                    {
                        /* The below local variable is required as in PU
                         * the replacement does not happen in a single
                         * sequence */
                        MHSI_CC_SetSegmentReplacementInProgress(false);

                        f_segment_replacement_mutex_locked = false;
                        MHSI_UnLockSegmentReplacementMutex();
                        /* segment replacement should be reset as segment
                         * has been replaced in current list - So, Qc
                         * will get chance now and take the file */
                    }
                }
            }
            else
            {
                /* Already some files are in the process of getting moved to the
                 * current list so just release the files marked to be deleted
                 * for the segment collected
                 */
                status = MHSI_CC_Collection_StopCurrentListRequiredFilesQCAccess(f_mhsi_cc_updates_handler.current_list);
            }
        }
    }while(flag);

    if(mutex_locked)
    {
        if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("UnLocking the File Acces Mutex"));
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_CheckIfAnyFilesAreYetToBeReleasedByQC
 *****************************************************************************/
 /*!
 *  \brief         Will Check whether all the segments intended to be released by QC
 *                 are released
 *
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, updated files are collected
 *
 *  \post          If all the updated files to be replaced to the current list
 *                 are replaced, file collection for the remaining files will
 *                 be continued, otherwise the Partial update is marked complete
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_CheckIfAnyFilesAreYetToBeReleasedByQC(
                                            const MHSI_LIST_INFO *current_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    MHSI_CC_FL_FILE_INFO*   current_file_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_CheckIfAnyFilesAreYetToBeReleasedByQC");
    MHSI_LOG_FN_ENTRY();

    current_file_node = (void *)current_list->mhsi_file_list.head;

    while(NULL != current_file_node)
    {
        /* check if any of the file (updated and collected) is yet to be released
         * by QC
         */
        if(
            (MHSI_IS_STATUS_SET(
                          current_file_node->file_collection_status,
                          MHSI_CC_INT_FILE_COLLECTED)) &&
            (MHSI_IS_STATUS_SET(
                             current_file_node->qc_access_info,
                             MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES)))
        {
            status = MHSI_INT_STATUS_NOT_OK;
            break;
        }
        current_file_node = current_file_node->next;
    }
    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_CheckIfUpdateListCollectionCompleted
 *****************************************************************************/
 /*!
 *  \brief         Once one set of Updated files are acquired for Patial Update,
 *                 this function will check if there are any Updated Files Yet to be
 *                 scheduled
 *
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           directory database version changed, updated files are acquired
 *
 *  \post          will decide the next sequence of the updation.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_CheckIfUpdateListCollectionCompleted(
                                                const MHSI_LIST_INFO *updation_list)
{
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    MHSI_CC_FL_FILE_INFO*   update_file_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_CheckIfUpdateListCollectionCompleted");
    MHSI_LOG_FN_ENTRY();

    update_file_node = (void *)updation_list->mhsi_file_list.head;
    while(update_file_node != NULL)
    {
        /* check if any of the updated file is yet to be acquired */
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION)
        {
            MHSI_LOG_INFO2(("update file name %s", update_file_node->filename));
            /* Changing this from collect now to to be collected as this will be modified to collect now, if mem is available */
            update_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
            status = MHSI_SetFileCollectionStatus(
                      &(update_file_node->file_collection_status),
                        MHSI_CC_INT_FILE_NOT_ENABLED);
            status = MHSI_INT_STATUS_NOT_OK;
        }

        /* if atleast one file hasn't been collected(maybe due to partition not available)
         * do not notify update completed
         */
        if(update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED)
        {
            status = MHSI_INT_STATUS_NOT_OK;
        }
        update_file_node = update_file_node->next;
    }


    if(MHSI_INT_STATUS_NOT_OK == status)
    {
        MHSI_LOG_WARN(("Partial Update not complete yet."));
    }
    else
    {
        MHSI_LOG_MIL(("Partial Update Complete"));
    }

    MHSI_LOG_FN_EXIT(status);

    return (status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_UpdateUpdatedFilesToCurrentList
 *****************************************************************************/
 /*!
 *  \brief         The collected updated files will be updated to the current list
 *
 *  \param[in]     current_list - Current MHSI file information
 *  \param[in]     updation_list - Update MHSI file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_UpdateUpdatedFilesToCurrentList(
                                                const MHSI_LIST_INFO *current_list,
                                                const MHSI_LIST_INFO *updation_list)
{
    MHSI_CC_FL_FILE_INFO*   updation_file_info;
    MHSI_CC_FL_FILE_INFO*   current_file_info;
    MHSI_CFG_ALL_INFO       *cfg_info;
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_OK;
    char                    decompressed_file_name[MHSI_MAX_FILE_NAME_LENGTH];
    bool                    is_decompress_file = true;
    bool                    is_storage_file = false;
    MHSI_CC_PARTITION_MEMORY_INFO *current_partition_mem_info; /* This is for current list */
    MHSI_CC_PARTITION_MEMORY_INFO *update_partition_mem_info; /* This is for update list */
    MHSI_CFG_INFO                   config_info;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    int                      indicator = 0;
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_UpdateUpdatedFilesToCurrentList");
    MHSI_LOG_FN_ENTRY();

    updation_file_info = (void *)updation_list->mhsi_file_list.head;

        MHSI_LOG_INFO1(("Memory Config for Current List Before PU Replace: "));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(current_list);
        MHSI_LOG_INFO1(("Memory Config for Updation List Before PU Replace: "));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(updation_list);

    /* If enough memory is available to update the updated file to the current list
     * and the current list file is deleted, then update the updated file to the current list
     */
    while(updation_file_info != NULL)
    {
        if(updation_file_info->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED)
        {
            current_file_info = (void *)current_list->mhsi_file_list.head;

            while(current_file_info != NULL)
            {
                MHSI_LOG_INFO3(("file name %s cdcmps %d coll_sta 0x%X ucol 0x%X udcmps %d ufs %d file_comp %d",
                                current_file_info->cmp_storage_filename,
                                current_file_info->file_decmp_strategy,
                                current_file_info->file_collection_status,
                                updation_file_info->file_collection_status,
                                updation_file_info->file_decmp_strategy,
                                updation_file_info->file_strategy,
                                updation_file_info->file_comparison));

                /* This will be problem when movement is supported */
                current_partition_mem_info =
        &(f_mhsi_cc_updates_handler.current_list->partitions_list.partition_mem_info[current_file_info->storage_partition_indx]);
                update_partition_mem_info =
        &(f_mhsi_cc_updates_handler.updation_list->partitions_list.partition_mem_info[current_file_info->temp_storage_partition_indx]);


                /* Check to Find the file uniquely */
                if((current_file_info->file_type == updation_file_info->file_type) &&
                    (current_file_info->end_date_time == updation_file_info->end_date_time))
                {
                    if((MHSI_CFG_IsDefaultLangStringDbToBeCollected() == true) &&
                       (updation_file_info->file_type == MHSI_INT_FILE_TYPE_STRING))
                    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        if(ERR_IS_OK(strncmp_s((const char *)updation_file_info->lang, strnlen_s(updation_file_info->lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS),
                           (const char *)current_file_info->lang, strnlen_s(current_file_info->lang, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS), &indicator)) &&
                           (indicator != 0))
#else
                        if(strncmp((const char*)updation_file_info->lang, (const char*)current_file_info->lang, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS-1)) != 0)
#endif
                        {
                            current_file_info = current_file_info->next;
                            continue;
                        }
                    }
                    /*
                     * Update the updated file to current list, if the related file
                     * from the current list is deleted or if the updated file is a
                     * new file to be added in the current list(increase in schedule depth)
                     */
                    if(
                        (!MHSI_IS_STATUS_SET(
                                            current_file_info->file_collection_status,
                                             MHSI_CC_INT_FILE_COLLECTED))||
                        (MHSI_IS_STATUS_SET(
                                    current_file_info->file_collection_status,
                                    MHSI_CC_INT_FILE_DELETED)))
                    {
                        switch(current_file_info->file_type)
                        {
                            case MHSI_INT_FILE_TYPE_STRING:
                            case MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING:
                            case MHSI_INT_FILE_TYPE_STRING_EXTENSION:
                            case MHSI_INT_FILE_TYPE_STRINGS_STATIC:
                            /* continue to below cases */
                            /*lint -fallthrough*/
                            case MHSI_INT_FILE_TYPE_SERVICE:
                            case MHSI_INT_FILE_TYPE_EVENT:
                            case MHSI_INT_FILE_TYPE_GROUP:
                            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION:
                            case MHSI_INT_FILE_TYPE_STATIC:
                            case MHSI_INT_FILE_TYPE_EVENT_BINXML:
                            case MHSI_INT_FILE_TYPE_GROUP_BINXML:
                            case MHSI_INT_FILE_TYPE_CONTENT_EXTENSION_BINXML:
                            case MHSI_INT_FILE_TYPE_STATIC_BINXML:
                            case MHSI_INT_FILE_TYPE_CONTENT_BINXML:
                            case MHSI_INT_FILE_TYPE_SERVICE_BINXML:
                            case MHSI_INT_FILE_TYPE_SERVICE_GROUP_BINXML:
                            default:
                            {

                                MHSI_LOG_INFO3(("file name %s cdcmps %d udcmps %d ufs %d",
                                                current_file_info->cmp_storage_filename,
                                                current_file_info->file_decmp_strategy,
                                                updation_file_info->file_decmp_strategy,
                                                updation_file_info->file_strategy));

                                if(!(MHSI_IS_STATUS_SET(updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED))&&
                                     (MHSI_IS_STATUS_SET(
                                            updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED)))
                                {
                                    /* get the decompressed file name  */
                                    status = MHSI_GetFileName(
                                                 updation_file_info->cmp_storage_filename,
                                                 updation_file_info->storage_partition_indx,
                                                 decompressed_file_name,
                                                 is_decompress_file,
                                                 is_storage_file);

                                    MHSI_SET_STATUS(
                                                    updation_file_info->file_decmp_strategy,
                                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING);

                                    MHSI_CFG_RetrieveInfo( MHSI_CONFIG_GET_MHSI_FILE_TYPE ,&config_info);

                                    /* Decompress the file */
                                    status = MHSI_CC_FM_DecompressFile(
                                                config_info.file_type,
                                                updation_file_info->storage_file_system,
                                                updation_file_info->cmp_storage_filename,
                                                decompressed_file_name);
#ifdef MODULE_TEST_CODE
                                    {
                                        int test_file_size;
                                        BFS_API_GetFileSize(decompressed_file_name, &test_file_size);
                                        if(updation_file_info->actual_decompressed_size != test_file_size)
                                        {
                                            MHSI_LOG_WARN(("%s Difference in decomp file size: Org %u bfs %u",
                                                           decompressed_file_name,
                                                           updation_file_info->actual_decompressed_size,
                                                           test_file_size));
                                        }
                                        else
                                        {
                                            MHSI_LOG_INFO1(("%s Sizes are same Org %u BFS %u",
                                                decompressed_file_name,
                                                updation_file_info->actual_decompressed_size,
                                                test_file_size));
                                        }
                                    }
#endif

                                    MHSI_RESET_STATUS(
                                                    updation_file_info->file_decmp_strategy,
                                                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING);

                                    if(status!= MHSI_INT_STATUS_OK)
                                    {
                                        MHSI_LOG_ERROR(("Decompression failed comp file name %s decomp_status 0x%X\n",
                                               updation_file_info->cmp_storage_filename,
                                               status));
                                    }
                                    else
                                    {
                                        MHSI_SET_STATUS(updation_file_info->file_decmp_strategy,
                                                           MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);
                                        /* Delete the compressed file */
                                        status = MHSI_CC_FM_DeleteFile(
                                                updation_file_info->storage_file_system,
                                                updation_file_info->cmp_storage_filename);

                                        MHSI_RESET_STATUS(updation_file_info->file_decmp_strategy,
                                                          MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_COMPRESSED);
                                    }
                                }
                                else
                                {
                                    if(MHSI_IS_STATUS_SET(updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED))
                                    {
                                        MHSI_SET_STATUS(updation_file_info->file_decmp_strategy,
                                                        MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);
                                    }
                                    MHSI_LOG_INFO1(("No need to decompress the file %s",current_file_info->cmp_storage_filename));
                                }


                                MHSI_LOG_INFO1(("Memory Config for Current List After Updation: "));
                                MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

                                /* Updation List - Once the updated file is updated
                                 * to the current list compressed file size
                                 * needs to be subtracted
                                 */
                                update_partition_mem_info->file_storage_memory_used -=
                                                                updation_file_info->compressed_size;

                                if(MHSI_IS_STATUS_SET(
                                            updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                {
                                    /*
                                     * Updating Current list variables -
                                     * file_storage_memory_allocated -> decrementing by the decompressed size
                                     *                                  of the file to be replaced in current list
                                     *                               -> incrementing by the decomp size of the
                                     *                                  file replaced
                                    */

                                    current_partition_mem_info->file_storage_memory_allocated -=
                                                                    current_file_info->decompressed_size;

                                    current_partition_mem_info->file_storage_memory_allocated +=
                                                                    updation_file_info->decompressed_size;

                                    current_partition_mem_info->file_storage_memory_used +=
                                                                    updation_file_info->decompressed_size;
                                }
                                else
                                {
                                    /*
                                     * Updating Current list variables -
                                     * file_storage_memory_allocated -> depending on the startegy
                                     *                                  of the list the memory allocated
                                     *                                  is updated.
                                    */

                                    if(MHSI_IS_STATUS_SET(
                                            current_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                    {
                                        current_partition_mem_info->file_storage_memory_allocated -=
                                                                    current_file_info->decompressed_size;
                                    }
                                    else
                                    {
                                        current_partition_mem_info->file_storage_memory_allocated -=
                                                                    current_file_info->compressed_size;
                                    }

                                    if(MHSI_IS_STATUS_SET(
                                            updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                    {
                                        current_partition_mem_info->file_storage_memory_allocated +=
                                                                    updation_file_info->decompressed_size;
                                        current_partition_mem_info->file_storage_memory_used +=
                                                                    updation_file_info->decompressed_size;

                                    }
                                    else
                                    {
                                        current_partition_mem_info->file_storage_memory_allocated +=
                                                                    updation_file_info->compressed_size;
                                        current_partition_mem_info->file_storage_memory_used +=
                                                                    updation_file_info->compressed_size;
                                    }
                                }


                                /* If the additonal memory was used for updation,
                                 * the same should be restored back after the replacement is done
                                 */
                                MHSI_LOG_INFO1(("PU CUrrent list stats"));
                                MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);

                                /*
                                 * is_memry_used_from_fs_for_updates -> Set if
                                 * the memory is taken from file storage allocated
                                 * is_memry_used_from_add_for_updates - > Set if
                                 * the memory is taken from additional memory
                                 * the priority should always be given to file
                                 * storage memory and then only to additional
                                 * memory when reducing the memory: And also it
                                 * should be considered that it can have a
                                 * problem on the otherside: so WARNED.
                                 */
                                if(current_partition_mem_info->is_memry_used_from_fs_for_updates)
                                {
                                    if((current_partition_mem_info->file_storage_memory_allocated -
                                            current_partition_mem_info->file_storage_memory_used) <
                                                updation_file_info->compressed_size)
                                    {
                                        if(current_partition_mem_info->is_memry_used_from_add_for_updates)
                                        {
                                            current_partition_mem_info->memory_taken_from_additional -=
                                                    (updation_file_info->compressed_size -
                                                        (current_partition_mem_info->file_storage_memory_allocated -
                                                            current_partition_mem_info->file_storage_memory_used));
                                        }
                                        else
                                        {
                                            MHSI_LOG_FATAL(("PU This is not expected"));
                                        }
                                    }

                                }
                                else
                                {
                                    current_partition_mem_info->memory_taken_from_additional -=
                                                            updation_file_info->compressed_size;
                                }

                                current_file_info->version = updation_file_info->version;

                                current_file_info->decompressed_size = updation_file_info->decompressed_size;
                                current_file_info->compressed_size = updation_file_info->compressed_size;

#ifdef MODULE_TEST_CODE
                                current_file_info->actual_decompressed_size = updation_file_info->actual_decompressed_size;
                                current_file_info->actual_compressed_size = updation_file_info->actual_compressed_size;
#endif
                                /*
                                 * On Partial Update the segment is re-generated
                                 * hence the start_date_time is modified to the time
                                 * when it is re-generated
                                 */
                                current_file_info->start_date_time =  updation_file_info->start_date_time;

                                current_file_info->key_start=  updation_file_info->key_start;
                                current_file_info->key_end = updation_file_info->key_end;

                                current_file_info->schema_version=  updation_file_info->schema_version;

                                current_file_info->char_set = updation_file_info->char_set;

                                /* copy stored file name to updation list file info */
                                strcpy(current_file_info->filename,updation_file_info->filename);
                                strcpy(current_file_info->cmp_storage_filename,updation_file_info->cmp_storage_filename);
                                strcpy(current_file_info->lang,updation_file_info->lang);

                                current_file_info->file_handle = updation_file_info->file_handle;

                                current_file_info->source_type = updation_file_info->source_type;
                                current_file_info->storage_partition_type = updation_file_info->storage_partition_type;
                                current_file_info->storage_partition_indx = updation_file_info->storage_partition_indx;
                                current_file_info->storage_file_system = updation_file_info->storage_file_system;
                                current_file_info->file_priority = updation_file_info->file_priority;

                                current_file_info->file_collection_status = updation_file_info->file_collection_status;

                                current_file_info->file_strategy = MHSI_CC_FILE_STRATEGY_COLLECT_NOW;
                                current_file_info->file_comparison = MHSI_CC_FILE_COMPARISON_NONE;
                                current_file_info->qc_access_info = MHSI_CC_QC_FILE_ACCESS_INFO_START;
                                current_file_info->file_decmp_strategy = updation_file_info->file_decmp_strategy;


                                updation_file_info->file_strategy =
                                                                    MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED;

                                /*
                                 * Once the updated file is replaced, the additional memory should
                                 * be restored back to its original value
                                 * 1. If the updated file size is more than than the current, then
                                 *    the additional memory is used for the collection/replacement, so
                                 *    this should be restored back once the file is updated and replaced
                                 * 2. If the updated file size is lessthan the current, then the
                                 *    additional memory should be updated since the file allocated
                                 *    memory will be reduced by the updated file size
                                 */
                                MHSI_LOG_INFO3(("Additinal Mem:"
                                             "additional_mem %u  current_file_size %u updated_file_size %u",
                                             current_partition_mem_info->additional_memory,
                                             updation_file_info->decompressed_size,
                                             current_file_info->decompressed_size));

                                MHSI_CFG_RetrieveAllInfo(&cfg_info);

                                /*
                                 * When all the files are kept decompressed, the entire additional
                                 * memory can be considered as free
                                 */
                                if(current_list->keep_databases_decompressed)
                                {
                                    if(MHSI_IS_STATUS_SET(
                                            updation_file_info->file_decmp_strategy,
                                            MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                                    {
                                        if(updation_file_info->decompressed_size > current_file_info->decompressed_size)
                                        {
                                            current_partition_mem_info->additional_memory -=
                                                                    (updation_file_info->decompressed_size - current_file_info->decompressed_size);
                                        }
                                        else
                                        {
                                            current_partition_mem_info->additional_memory +=
                                                                    (current_file_info->decompressed_size - updation_file_info->decompressed_size);
                                        }
                                    }
                                }
                                else
                                {
                                    /*
                                     * For the config where some of the databases are decompressed on the fly
                                     * as and when required, the reserved memory is considered as maximum of
                                     * two decompressed databases which are kept as compressed
                                     * If there is any change in the decompressed size of the updated database,
                                     * the reserved memory should be re-calculated as the previous databse may have been
                                     * considered for the reserved memory calculation
                                     */
                                    MHSI_CC_Collection_PU_UpdateRecalculateMemoryInCurrentList(
                                                        f_mhsi_cc_updates_handler.current_list);
                                }

                                MHSI_LOG_INFO1(("Memory Config for Current List After PU Replace: "));
                                MHSI_CC_Collection_MM_PrintListMemoryStatus(current_list);
                                MHSI_LOG_INFO1(("Memory Config for Updation List After PU Replace: "));
                                MHSI_CC_Collection_MM_PrintListMemoryStatus(updation_list);

                                if (MHSI_INT_STATUS_OK == status)
                                {
                                    MHSI_LOG_INFO1(("Notify clients for file %s", current_file_info->filename));
                                    MHSI_CC_UpdateFileStatusToClients(current_file_info, MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);
                                }

                                MHSI_LOG_INFO1(("File %s is replaced in the current",
                                                    current_file_info->filename));

                                status = MHSI_INT_STATUS_OK;
                            }
                            break;
                        }
                    }
                    else
                    {
                        MHSI_LOG_INFO3(("The file in the current list is not yet deleted"));
                        status = MHSI_INT_STATUS_NOT_OK;
                    }
                    /* break the loop as file is found */
                    break;
                }
                current_file_info = current_file_info->next;
            }
        }
        updation_file_info = updation_file_info->next;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_DeleteRemovedFilesFromCurrentList
 *****************************************************************************/
 /*!
 *  \brief         The unwanted files from the current list will be deleted
 *
 *  \param[in]     current_list - Current MHSI file information
 *  \param[in]     updation_list - Update MHSI file information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_PU_DeleteRemovedFilesFromCurrentList(
                                                MHSI_LIST_INFO*         current_list,
                                                const MHSI_LIST_INFO*   updation_list)
{
    MHSI_CC_FL_FILE_INFO*       updation_file_info;
    MHSI_CC_FL_FILE_INFO*       current_file_info;
    MHSI_CC_FL_FILE_INFO*       temp_current_file_info;
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info = NULL;
    MHSI_CC_PARTITION_MEMORY_INFO *updated_partition_mem_info = NULL;

    /* Need to handle properly by allocating memory once partition is created for MHSI */
    MHSI_QC_RELEASE_FILE_INFO   release_file_list[MAX_MHSI_FILES_TO_BE_RELEASED];
    uint32_t                    number_of_files_to_release = 0U;
    uint32_t                    ii;
    bool                        is_decompress_file = true;
    bool                        is_storage_file = false;


    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_DeleteRemovedFilesFromCurrentList");
    MHSI_LOG_FN_ENTRY();

    memset(release_file_list, 0, (sizeof(MHSI_QC_RELEASE_FILE_INFO) * MAX_MHSI_FILES_TO_BE_RELEASED));

        MHSI_LOG_INFO1(("Memory Config for Current List Before Updation: "));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(current_list);
        MHSI_LOG_INFO1(("Memory Config for Updation List Before Updation: "));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(updation_list);

    /* After the Partial Update is complete, remove all the files present in the
     * current list but not available in the updation list(Due to schedule depth change )
     */
    current_file_info = (void *)current_list->mhsi_file_list.head;
    while(current_file_info != NULL)
    {
        temp_current_file_info = current_file_info->next;
        updation_file_info = (void *)updation_list->mhsi_file_list.head;

        while(updation_file_info != NULL)
        {
            if(current_file_info->file_type == updation_file_info->file_type)
            {
                if(strcmp(current_file_info->filename, updation_file_info->filename) == 0)
                {
                    break;
                }
            }
            updation_file_info = updation_file_info->next;
        }
        if(updation_file_info == NULL)
        {
            MHSI_LOG_INFO3(( "File collection status 0x%X",current_file_info->file_collection_status));

            /* The file from the current lisr does not exist in the Updation list
             * so can be removed
             */
            if((MHSI_IS_STATUS_SET(
                                current_file_info->file_collection_status,
                                MHSI_CC_INT_FILE_COLLECTED)) &&
                (!MHSI_IS_STATUS_SET(
                                current_file_info->file_collection_status,
                                MHSI_CC_INT_FILE_DELETED)))
            {
                MHSI_LOG_INFO3(("File qc access 0x%X",current_file_info->qc_access_info));

                if(
                    (MHSI_IS_STATUS_SET(
                                    current_file_info->qc_access_info,
                                    MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED)) &&
                    (!MHSI_IS_STATUS_SET(
                                    current_file_info->qc_access_info,
                                    MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES)))
                {
                    if(number_of_files_to_release == MAX_MHSI_FILES_TO_BE_RELEASED)
                    {
                        MHSI_LOG_WARN(("The limit for releasing the files is reached...Cannot move forward"));
                        break;
                    }

                    release_file_list[number_of_files_to_release].file_type = current_file_info->file_type;

                    status = MHSI_GetFileName(
                                         current_file_info->cmp_storage_filename,
                                         current_file_info->storage_partition_indx,
                                         release_file_list[number_of_files_to_release].file_name,
                                         is_decompress_file,
                                         is_storage_file);

                    MHSI_SET_STATUS(
                                     current_file_info->qc_access_info,
                                     MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES);

                    MHSI_LOG_INFO3(( "File to be released %s", release_file_list[number_of_files_to_release].file_name));

                    number_of_files_to_release++;

                    MHSI_SET_STATUS(
                                 current_file_info->qc_access_info,
                                 MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE);
                }
                else
                {
                    status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                current_file_info,
                                                false,
                                                true);

                    if(status == MHSI_INT_STATUS_OK)
                    {
                        partition_mem_info =
                            &(current_list->partitions_list.partition_mem_info[current_file_info->storage_partition_indx]);

                        if(MHSI_IS_STATUS_SET(
                                   current_file_info->file_decmp_strategy,
                                   MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED))
                        {
                           partition_mem_info->file_storage_memory_used -= current_file_info->decompressed_size;
                        }
                        else
                        {
                            partition_mem_info->file_storage_memory_used -= current_file_info->compressed_size;

                            if(
                                MHSI_IS_STATUS_SET(
                                       current_file_info->file_decmp_strategy,
                                       MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
                            {
                                MHSI_RESET_STATUS(
                                        current_file_info->file_decmp_strategy,
                                        MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

                                /*!
                                 * This File is not kept always decompressed. So, we need to
                                 * update the the reserved & additional memory used
                                */
                                (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);
                                partition_mem_info->reserv_addi_mem_used -=
                                             current_file_info->decompressed_size;
                                (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);
                            }
                        }

                        MHSI_CC_UpdateFileStatusToClients(current_file_info,
                                                          MHSI_CC_FILE_COLLECTION_STATUS_DELETED);

                        MHSI_LOG_INFO1(("File %s removed from current list",current_file_info->filename));

                        status = MHSI_CC_Collection_RemoveFileFromList(
                                                                        &(current_list->mhsi_file_list),
                                                                        current_file_info);
                    }
                }
            }
        }
        current_file_info = temp_current_file_info;
    }

   MHSI_LOG_INFO3(("total number of files to be released %d ",number_of_files_to_release));

    if(number_of_files_to_release > 0U)
    {
        status = MHSI_QC_IFToCC_ReleaseFiles(
                        number_of_files_to_release,
                        release_file_list);

        if(status == MHSI_INT_STATUS_OK)
        {
            current_file_info = (void *)current_list->mhsi_file_list.head;
            while(current_file_info != NULL)
            {
                temp_current_file_info = current_file_info->next;

                if(MHSI_IS_STATUS_SET(
                                     current_file_info->qc_access_info,
                                     MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES))
                {
                    status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                current_file_info,
                                                true,
                                                true);

                    if(status == MHSI_INT_STATUS_OK)
                    {
                        if(
                            MHSI_IS_STATUS_SET(
                                               current_file_info->file_decmp_strategy,
                                               MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
                        {
                            MHSI_RESET_STATUS(
                                                current_file_info->file_decmp_strategy,
                                                MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED);

                            /*!
                             * This File is not kept always decompressed. So, we need to
                             * update the the reserved & additional memory used
                            */
                            (void)SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_mem_calc_mutex);

                            partition_mem_info =
                            &(current_list->partitions_list.partition_mem_info[current_file_info->storage_partition_indx]);

                            partition_mem_info->reserv_addi_mem_used -=
                                         current_file_info->decompressed_size;
                            (void)SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_mem_calc_mutex);
                        }

                        MHSI_CC_UpdateFileStatusToClients(current_file_info,
                                                          MHSI_CC_FILE_COLLECTION_STATUS_DELETED);

                        status = MHSI_CC_Collection_RemoveFileFromList(
                                                                        &(current_list->mhsi_file_list),
                                                                        current_file_info);
                    }
                }
                current_file_info = temp_current_file_info;
            }
        }
    }
    else
    {
        /*
         * Once the updation is completed, the updation list memory should be
         * moved to the current list
         */

        for(ii = 0U; ii < current_list->partitions_list.num_partitions; ii++)
        {
            updated_partition_mem_info = &(updation_list->partitions_list.partition_mem_info[ii]);
            partition_mem_info = &(current_list->partitions_list.partition_mem_info[ii]);

            partition_mem_info->file_storage_memory_allocated = updated_partition_mem_info->file_storage_memory_allocated;
            partition_mem_info->additional_memory = updated_partition_mem_info->additional_memory;
            partition_mem_info->reserved_memory = updated_partition_mem_info->reserved_memory;
            partition_mem_info->memory_taken_from_additional = 0U;
        }
        status = MHSI_INT_STATUS_OK;

        MHSI_LOG_INFO1(("Memory Config for Current List After Updation: "));
        MHSI_CC_Collection_MM_PrintListMemoryStatus(f_mhsi_cc_updates_handler.current_list);
    }

    MHSI_LOG_FN_EXIT(status);
    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_PU_UpdateCollectionStatusToCurrentList
 *****************************************************************************/
 /*!
 *  \brief         The updates the file loader collection status to the current
 *                 list
 *
 *  \param[in]     mhsi_list_info - updation list
 *
 *****************************************************************************/
static void MHSI_CC_Collection_PU_UpdateCollectionStatusToCurrentList(
                                            const MHSI_LIST_INFO* mhsi_list_info)
{
    MHSI_CC_FL_FILE_INFO* current_list;
    MHSI_CC_FL_FILE_INFO* updation_list;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_PU_UpdateCollectionStatusToCurrentList");
    MHSI_LOG_FN_ENTRY();

    updation_list = (void *)(mhsi_list_info->mhsi_file_list.head);

    while(updation_list != NULL)
    {
        /*
         * There might be a scenario where only one file of the segment is collected
         * and hence not replaced in the current list. So, there is no need to
         * update collection status in current list
         */
        if((updation_list->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED) &&
            (MHSI_IS_STATUS_SET(updation_list->file_collection_status,
                                   MHSI_CC_INT_FILE_COLLECTED)))
        {
            current_list = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);
            while(current_list != NULL)
            {
                MHSI_LOG_INFO2(("C file_name %s %s coll_sta 0x%X Loader file_name %s %s coll_sta 0x%X fl_stra %u",
                                current_list->filename,
                                current_list->cmp_storage_filename,
                                current_list->file_collection_status,
                                updation_list->filename,
                                updation_list->cmp_storage_filename,
                                updation_list->file_collection_status,
                                updation_list->file_strategy
                                ));
                if(strcmp(current_list->filename, updation_list->filename) == 0)
                {
                    current_list->file_collection_status = updation_list->file_collection_status;
                    break;
                }
                current_list = current_list->next;
            }
        }
        updation_list = updation_list->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MHSI_CC_Collection_HandleUpdatesDuringUpdates
 *****************************************************************************/
 /*!
 *  \brief         This will handle the update during update sequence
 *
 *  \param[in]     updates_during_updates_list - MHSI list information
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *  \pre           Updates are in progress
 *
 *  \post          Depending on the new updation type, the latest updated files
 *                 will be collected
 *****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_HandleUpdatesDuringUpdates(
                                MHSI_LIST_INFO *updates_during_updates_list,
                                bool lang_changed)
{
    MHSI_INT_STATUS                 status = MHSI_INT_STATUS_OK;
    MHSI_LIST_COMPARISION_INFO      comparsion_info;
    MHSI_CFG_INFO                   source_cfg_info;
    MHSI_CONFIG_STORAGE_INFO        storage_cfg_info;
    MHSI_CC_UPDATION_TYPE_REASON    updation_reason = 0u;
    bool                            is_language_changed;
    bool                            compare_updation_list = false;
    bool                            assert_flag = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_HandleUpdatesDuringUpdates");
    MHSI_LOG_FN_ENTRY();

    if((f_mhsi_cc_updates_handler.current_list == NULL) || (f_mhsi_cc_updates_handler.updation_list == NULL))
    {
        status = MHSI_INT_STATUS_NOT_OK;
        MHSI_LOG_FATAL(("HOW COME THIS FUNCTION CALLED WHEN UPDATION IS NOT HAPPENING"));
        assert_flag = assert_flag;/* This is just to solve misra warning */
    }
    else
    {
        MHSI_CC_PARTITION_RequestAllPartitions();

        f_mhsi_cc_updates_handler.updates_during_updates_list = updates_during_updates_list;
        f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates =
                                                    MHSI_CC_UPDATION_TYPE_START;
        f_mhsi_cc_updates_handler.is_user_lang_change = false;

        (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);

        MHSI_CFG_RetrieveInfo(MHSI_CONFIG_GET_SOURCE_TO_BE_USED, &source_cfg_info);

        /*
         * On going updation sequence can be any of the following sequences only, because
         * only these sequences can be in waiting state. All other sequences will be
         * immediately moving from one sequence to another sequence.
         * MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
         * MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP
         * MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP
         * MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST
         */

        /* Compare with the updation list to find what type of updation it is,
         * Small description mentioning what has to be done for updates during updates.
         * Following use cases to be handled.
         *
         * 1. Full Update => Full Update
         *     If min depth is collected in updation list
         *      replace the current list with updation list, change updates_during_updates_list as
         *      updation_list and do the full updation sequence from the begining.
         *     Else
         *      Discard the collected files in the updation_list, change updates_during_updates_list as
         *      updation_list and do the full updation sequence from the begining.
         *
         * 2. Partial Update => Full Update
         *     Stop collection
         *     If some files are collected and it can be replaced replace it, otherwise
         *     delete the files. change updates_during_updates_list as
         *     updation_list and do the full updation sequence from the begining.
         *
         * 3. Full Update => Partial Update
         *     If min depth is collected in updation list
         *      replace the current list with updation list, change updates_during_updates_list as
         *      updation_list and do the partial updation sequence from the begining.
         *     Else
         *      Delete the files in updation list which are changed. merge updation_list and
         *      updates_during_updates list and make new updation_list and start the full
         *      updates from the begining.
         *
         * 4. Partial Update => Partial Update
         *     Stop collection.
         *     If some files are collected and it can be replaced replace it, otherwise
         *     just delete the files(no need to keep the file even if it is not changed in the
         *     updates_during_updates list, this is just to avoid the file collection priority in
         *     chronological order).
         *     merge the lists and do partial update from the begining.
         */

        /* FULL UPDATE => FULL UPDATE
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
         *  (Full updates has come, so stopping the file loading.)
         *  1. Wait for the file loading to stop.
         *  2. After stopped delete updation list and make updates_during_updates_list as updation list.
         *  3. Start the full updation sequence from the begining.
         *  4. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP
         *  (Min depth not collected, gaining memory to collect some files in min depth.)
         *  1. Wait for QC access to stop for the required files.
         *  2. Delete all the collected files in updation list.
         *  3. Delete updation list and make updates_during_updates_list as updation list.
         *  4. Start the full updation sequence from the begining.
         *  5. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP
         *  (All min depth files are collected, stopping current list qc access to put the min depth into current list.)
         *  1. Wait for QC access to stop.
         *  2. Do the normal full updates sequence till replacing the current list with updation list.
         *     Do not start collecting from current list.
         *  3. Delete updation list and make updates_during_updates_list as updation list.
         *  4. Start the full updation sequence from the begining.
         *  5. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST
         *  (Not yet minimum depth files are collected.)
         *  1. Stop the loading.
         *  2. After stopped delete all the collected files in updation list.
         *  3. Delete updation list and make updates_during_updates_list as updation list.
         *  4. Start the full updation sequence from the begining.
         *  5. Enable the directory.db monitoring.
         */

        /* PARTIAL UPDATE => FULL UPDATE
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
         *  (To collect some files in updation there is no memory, so stopping
         *  current list to calculate the memory availability correclty, this sequence
         *  will come before collecting any files in the partial updation list.)
         *  1. Wait for the file loading to stop.
         *  2. Delete updation list and make updates_during_updates_list as updation list.
         *  3. Start the full updation sequence from the begining.
         *  4. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP
         *  (To collect modified files in updation list we are trying to delete some files from current list).
         *  1. Wait for QC access to stop for the required files.
         *  2. Delete the current list files which are planned to be deleted to gain memory after qc access stopped.
         *  3. Delete all the collected and not replaced files in updation_list.
         *  4. Move the updates_during_updates_list to updation list.
         *  5. Start the full updation sequence from the begining.
         *  6. Enable the directory.db monitoring.
         *
         * MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP will not come for partial updates.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST
         *  1. Stop the loading.
         *  2. After stopped check for subsequnece, if sub sequence is there wait
         *     for the subsequence to complete. (in the sub seq the files which can be
         *     replaced should be replaced to current list).
         *  3. Delete all the collected and not replaced files in updation_list.
         *  4. Delete updation list and make updates_during_updates_list as updation list.
         *  5. Start the full updation sequence from the begining.
         *  6. Enable the directory.db monitoring.
         */

        /* FULL UPDATE => PARTIAL UPDATE
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
         *  Stopping current list to start the updation list collection.
         *  1. Wait for the file loading to stop.
         *  2. After stopped delete updation list and make updates_during_updates_list as updation list.
         *  3. Start the FULL updation sequence from the begining. (even though we got partial update,
         *     because previous full update was not started consider it as FULL update)
         *  4. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP
         *  (Min depth not collected, gaining memory to collect some files in min depth.)
         *  1. Wait for QC access to stop for the required files.
         *  2. Delete the current list files which are planned to be deleted
         *     to gain memory after qc access stopped. Compare the updation list and updates during updates list
         *     and delete the modified collected files in updation list.
         *  3. Merge updates_during_updates list to updation_list.
         *  4. Start the FULL updation sequence from the begining. (even though we got partial update,
         *     because previous full update was not completed we do a FULL update)
         *  5. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP
         *  Minium depth collected.
         *  1. Wait for QC access to stop.
         *  2. After QC access stopped, Do the normal full updates sequence till replacing
         *     the current list with updation list. Do not start collecting from current list.
         *  3. Delete updation list and make updates_during_updates_list as updation list.
         *  4. Start the partial updation sequence from the begining.
         *  5. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST
         *  Collecting minimum depth files.
         *  1. Stop the loading.
         *  2. After collection stopped, Compare the updation list and updates during updates list
         *     and delete the modified collected files in updation list.
         *  3. Merge updates_during_updates list to updation_list.
         *  4. Start the FULL updation sequence from the begining. (even though we got partial update,
         *     because previous full update was not completed so we do a FULL update)
         *  5. Enable the directory.db monitoring.
         */

        /* PARTIAL UPDATE => PARTIAL UPDATE
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING
         *  (To collect some files in updation list there is no memory, so stopping
         *  current list to calculate the memory availability correclty, this sequence
         *  will come before collecting any files in the partial updation list.)
         *  1. Wait for the file loading to stop.
         *  2. After stopped delete updation list and make updates_during_updates_list as updation list.
         *  3. Start the partial updation sequence from the begining.
         *  4. Enable the directory.db monitoring.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP
         *  (To collect modified files in updation list we are trying to delete some files from current list).
         *  1. Wait for QC access to stop for the required files.
         *  2. Delete the current list files which are planned to be deleted to gain memory after qc access stopped.
         *  3. Delete all the collected and not replaced files in updation_list.
         *  4. Merge updates_during_updates list to updation_list.
         *  5. Start the partial updation sequence from the begining.
         *  6. Enable the directory.db monitoring.
         *
         * MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP will not come for partial updates.
         *
         * If updation sequence is MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST
         *  1. Stop the loading.
         *  2. After stopped check for subsequnece, if sub sequence is there wait
         *     for the subsequence to complete. (in the sub seq the files which can be
         *     replaced should be replaced to current list).
         *  3. Delete all the collected and not replaced files in updation_list.
         *  3. Merge updates_during_updates list to updation_list.
         *  4. Start the partial updation sequence from the begining.
         *  5. Enable the directory.db monitoring.
         */

        /* Find the new updation type */
        MHSI_CC_Collection_FindUpdationType(
                        f_mhsi_cc_updates_handler.updation_list,
                        f_mhsi_cc_updates_handler.updates_during_updates_list,
                        &(f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates),
                        &updation_reason,
                        &is_language_changed,
                        lang_changed);

        MHSI_LOG_MIL(("Updation Types: Current updation type 0x%X New updation type 0x%X",
                f_mhsi_cc_updates_handler.updation_type,
                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates));

        MHSI_LOG_INFO1(("Current Update Sequence Index 0x%X",f_mhsi_cc_updates_handler.sequence_index));

        if(MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE ==
                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates)
        {
            /* Mark all the files in the Updation list as "Collect Now" */
            MHSI_CC_Collection_FU_MarkAllFilesInUpdationListToCollect(
                                            f_mhsi_cc_updates_handler.current_list,
                                            f_mhsi_cc_updates_handler.updates_during_updates_list);

            /* Update               : Full /PartialUpdate
             * Update_during_updates: Full
             * --> 1. Stop Loading of Updation list.
             *     2. After loading is stopped, compare updation and updates_during_updates
             *        list and delete the modified collected files in updation list
             *     3. Merge updates_during_updates list to updation_list
             *     4. Start the FULL updation sequence from the begining
             *     5. Enable directory.db monitoring
             */
            if((MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST ==
                            f_mhsi_cc_updates_handler.sequence_index) ||
               (MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE ==
                            f_mhsi_cc_updates_handler.sequence_index))
            {
                /* Stop the current update list loading */
                f_mhsi_cc_updates_handler.sequence_index =
                        MHSI_CC_UPDATION_STATE_STOP_UPDATION_LIST_LOADING;

                (void)MHSI_CC_Collection_HandleUpdationSequences();
            }
        }
        else
        {
            f_mhsi_cc_updates_handler.is_user_lang_change = lang_changed?true:false;

            strncpy(f_mhsi_cc_updates_handler.current_list->preferred_language,
                    f_mhsi_cc_updates_handler.updates_during_updates_list->preferred_language,
                    MHSI_API_ISO_LANG_CODE_LENGTH);

            strncpy(f_mhsi_cc_updates_handler.updation_list->preferred_language,
                    f_mhsi_cc_updates_handler.updates_during_updates_list->preferred_language,
                    MHSI_API_ISO_LANG_CODE_LENGTH);

            MHSI_CC_Collection_CompareLists(
                                    f_mhsi_cc_updates_handler.updation_list,
                                    f_mhsi_cc_updates_handler.updates_during_updates_list,
                                    compare_updation_list,
                                    &comparsion_info);

            if((comparsion_info.changed_files_in_updation_list != 0U) ||
               (comparsion_info.removed_files_in_current_list != 0U) ||
               (comparsion_info.added_files_in_updation_list != 0U))
            {
                if((MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST ==
                            f_mhsi_cc_updates_handler.sequence_index) ||
               (MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE ==
                            f_mhsi_cc_updates_handler.sequence_index))
                {
                    /* Stop the current update list loading */
                    f_mhsi_cc_updates_handler.sequence_index =
                            MHSI_CC_UPDATION_STATE_STOP_UPDATION_LIST_LOADING;

                    (void)MHSI_CC_Collection_HandleUpdationSequences();
                }
            }
            else
            {
                MHSI_LOG_INFO1(("No updates in Updates During Updates"));

                /* Push the nodes bask to free list as there are no updates */
                MHSI_LOG_INFO2(("Pushing the file nodes to Free list"));

                MHSI_CC_Collection_PushFileToFreeList(
                            &(f_mhsi_cc_updates_handler.updates_during_updates_list->mhsi_file_list));

                f_mhsi_cc_updates_handler.updates_during_updates_list = NULL;

                /* Reset the updation type for updates during updates */
                f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates =
                                                MHSI_CC_UPDATION_TYPE_START;

                /* Reset the loading status for updates during updates  */
                f_mhsi_updates_during_updates_file_info.loading_status =
                                                MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED;
                            MHSI_LOG_INFO1(("f_mhsi_cc_updates_handler.is_user_lang_change = %d", f_mhsi_cc_updates_handler.is_user_lang_change));

                /* If there are no updates , enable the directory.db monitoring */
                status = MHSI_CC_AcquireDirectoryDbFile(source_cfg_info.source_type,
                                                        storage_cfg_info.file_system,
                                                        f_mhsi_cc_updates_handler.is_user_lang_change);
            }
        }
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList
 *****************************************************************************/
 /*!
 *  \brief         This function will delete the collected files from the
 *                 Updation List based on the updation type
 *                 Full Update: Delete all the collected files from the updation list
 *                 Partial Update: Delete only the collected and Un-replaced files
 *
 *  \param[in]     updation_list - updation list
 *  \param[in]     updation_type - updation type
 *
 *
*****************************************************************************/
static MHSI_INT_STATUS MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList(
                                                const MHSI_LIST_INFO*   updation_list,
                                                MHSI_CC_UPDATION_TYPE   updation_type)
{
    MHSI_CC_FL_FILE_INFO*   update_file_node;
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_DeleteCollectedFilesFromUpdationList");
    MHSI_LOG_FN_ENTRY();

    update_file_node = (void *)updation_list->mhsi_file_list.head;

    /*
     * Full Update: Delete all the collected files from the updation list
     * Partial Update: Delete none
     */
    while(update_file_node != NULL)
    {
        if( ((MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE == updation_type) &&
            (MHSI_IS_STATUS_SET(
                                update_file_node->file_collection_status,
                                MHSI_CC_INT_FILE_COLLECTED))) ||
            ((MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE == updation_type) &&
            (MHSI_IS_STATUS_SET(
                                update_file_node->file_collection_status,
                                MHSI_CC_INT_FILE_COLLECTED)) &&
             (update_file_node->file_strategy == MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED)))
        {
            MHSI_LOG_INFO1(("File %s collection status  0x%X file_startegy 0x%X",
                        update_file_node->cmp_storage_filename,
                        update_file_node->file_collection_status,
                        update_file_node->file_strategy));

            status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                update_file_node,
                                                true,
                                                true);

            if(status == MHSI_INT_STATUS_OK)
            {
                partition_mem_info = &(updation_list->partitions_list.partition_mem_info[update_file_node->temp_storage_partition_indx]);
                partition_mem_info->file_storage_memory_used -= update_file_node->compressed_size;
            }
        }
        update_file_node = update_file_node->next;
    }

    MHSI_LOG_FN_EXIT(status);

    return(status);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MergeLists
 *****************************************************************************/
 /*!
 *  \brief         This function will compare the new list and existing list details.
 *                 and will create one final updation list for the collection
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \pre           directory.db file is updated and updation file list is generated.
 *
 *  \post          The updated files will be collected based onthe updation type
 *****************************************************************************/
static void MHSI_CC_Collection_MergeLists(
                                            MHSI_LIST_INFO *current_updation_list,
                                            MHSI_LIST_INFO *new_updation_list)
{
    MHSI_CC_FL_FILE_INFO*   new_updation_list_file_node;
    MHSI_CC_FL_FILE_INFO*   current_updation_list_file_node;
    MHSI_INT_STATUS         status = MHSI_INT_STATUS_NOT_OK;
    bool                    push_to_free_list = false;
    MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;
    MHSI_LIST_COMPARISION_INFO      comparsion_info;
    bool same_lang = false;
    bool update_list_comparison = true;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MergeLists");
    MHSI_LOG_FN_ENTRY();

#ifdef TEST_CODE
    MHSI_LOG_INFO1(("Merge List: Current Updation List"));
    printfileloaderlist(current_updation_list);

    MHSI_LOG_INFO1(("Merge List: New Updation List"));
    printfileloaderlist(new_updation_list);
#endif

    current_updation_list = current_updation_list;
    /*
     * Delete the modified collected files from the current updation list
     */
    new_updation_list_file_node = (void *)new_updation_list->mhsi_file_list.head;

    while(new_updation_list_file_node != NULL)
    {
        current_updation_list_file_node = (void *)current_updation_list->mhsi_file_list.head;

        while(current_updation_list_file_node != NULL)
        {
            /* Check to Find the file uniquely */
            if((new_updation_list_file_node->file_type == current_updation_list_file_node->file_type) &&
               (new_updation_list_file_node->end_date_time == current_updation_list_file_node->end_date_time))
            {
                same_lang = (0 != strncmp(new_updation_list_file_node->lang,
                                 current_updation_list_file_node->lang,
                                 sizeof(new_updation_list_file_node->lang)))?false:true;

                /* different version or different lang means we need to acquire file */
                if((new_updation_list_file_node->version != current_updation_list_file_node->version) ||
                   (false == same_lang))
                {
                    /*
                     * Only if the file is collected but not yet replaced in the
                     * current list, delete the same
                     */
                    if(MHSI_IS_STATUS_SET(
                           current_updation_list_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_COLLECTED))
                    {
                        MHSI_LOG_INFO1(("MERge To Delete %s stra 0x%X",
                                            current_updation_list_file_node->filename,
                                            current_updation_list_file_node->file_strategy));
                        if(current_updation_list_file_node->file_strategy ==
                                MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED)
                        {
                            MHSI_LOG_INFO1(("MERge Deleting %s stra 0x%X",
                                        current_updation_list_file_node->filename,
                                        current_updation_list_file_node->file_strategy));
                            status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                    current_updation_list_file_node,
                                                    true,
                                                    true);

                            status = MHSI_SetFileCollectionStatus(
                                      &(current_updation_list_file_node->file_collection_status),
                                        MHSI_CC_INT_FILE_NOT_ENABLED);
                        }
                        else if((current_updation_list_file_node->file_strategy ==
                                MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED)||
                                (current_updation_list_file_node->file_strategy ==
                                MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE))
                        {
                            /*
                             * Reset the file status to NOT_ENABLED so this file
                             * will not be considered for deleting as this is
                             * already replaced in current list.
                             * We are setting this becoz, a new
                             * version of the file is arrived and the this file
                             * is ALREADY replaced to the current list.
                             */
                            MHSI_LOG_INFO1(("MERge Set NOT_ENABLED to %s stra 0x%X",
                                    current_updation_list_file_node->filename,
                                    current_updation_list_file_node->file_strategy));
                            status = MHSI_SetFileCollectionStatus(
                                      &(current_updation_list_file_node->file_collection_status),
                                        MHSI_CC_INT_FILE_NOT_ENABLED);
                        }
                        else
                        {
                            /*
                             * The files which are not set with
                             * MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED
                             * or MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED
                             * strategy should be deleted
                             * If it is partial update any of these must be set
                             * if the file is collected, if file is in collecting
                             * state it will be taken care by file loader
                             * In case of Full update as none of the states are
                             * set, files should be delete if they are in
                             * collected state
                             */
                             /* we should think of changing this by considering
                              * all the other conditions, instead checking each
                              * condition*/
                        }
                    }
                }
                else
                {
                    MHSI_LOG_MIL(("File %s is not modified so copy the details "
                            "from the current list to the new list, file_collection_status: %d, strategy: %d",
                            current_updation_list_file_node->filename,
                            current_updation_list_file_node->file_collection_status,
                            current_updation_list_file_node->file_strategy));
                    /*
                     * If the version is same:
                     *    If the file is colected: Delete the unreplaced file in
                     *      updation list and change the strategy to be collected
                     *    If the file is not collcted: do not change anything,
                     *      lets copy as it is from current updation list
                     */

                    if(MHSI_IS_STATUS_SET(
                           current_updation_list_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_COLLECTED))
                    {
                        strcpy(new_updation_list_file_node->cmp_storage_filename,current_updation_list_file_node->cmp_storage_filename);
                        /*
                         * Increase the file storage memory of the new updation list
                         * by "compressed file size" of the file copied to the new
                         * updation list
                         */
                        partition_mem_info =
                            &(new_updation_list->partitions_list.partition_mem_info[current_updation_list_file_node->temp_storage_partition_indx]);

                        partition_mem_info->file_storage_memory_used += current_updation_list_file_node->compressed_size;
                    }
#ifdef MHSI_UPDT_OVER_UPDT_OPTIMIZE_ACQUISITION
                    /* If MHSI_UPDT_OVER_UPDT_OPTIMIZE_ACQUISITION is not defined, below condition will
                       never be true as all the scheduled file will be cancelled first then the lists shall
                       be merged */
                    else if(MHSI_IS_STATUS_SET(
                           current_updation_list_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_SCHEDULED))
                    {
                        MHSI_LOG_MIL(("scheduled file, copy file handle:0x%x to new_lists: 0x%x",
                                        current_updation_list_file_node->file_handle,
                                        new_updation_list_file_node->file_handle));
                        strcpy(new_updation_list_file_node->cmp_storage_filename,current_updation_list_file_node->cmp_storage_filename);
                        new_updation_list_file_node->file_handle = current_updation_list_file_node->file_handle;
                    }
#endif
                    else
                    {
                        /* MISRA */
                    }

                    /* copy the file collection strategy details to the new current list */
                    new_updation_list_file_node->file_collection_status = current_updation_list_file_node->file_collection_status;
                    /*
                     * If during the update the file is collected and replaced in the current list
                     * and the file is not modified in updates_during_updates, the strategy has to be updated
                     * to MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE
                     */
                    if(MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED == current_updation_list_file_node->file_strategy)
                    {
                        new_updation_list_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE;
                    }
                    else if(MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED == current_updation_list_file_node->file_strategy)
                    {
                        /* make the collection status to NOT_ENABLED as we do not know what was before */
                        /* As this file has tobe colected: need to set as NOT_ENABLED */
                        status = MHSI_SetFileCollectionStatus(
                                          &(new_updation_list_file_node->file_collection_status),
                                            MHSI_CC_INT_FILE_NOT_ENABLED);
                        new_updation_list_file_node->file_strategy = MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED;
                    }
                    else
                    {
                        new_updation_list_file_node->file_strategy = current_updation_list_file_node->file_strategy;/* misra */
                    }
                    new_updation_list_file_node->file_comparison = current_updation_list_file_node->file_comparison;
                    new_updation_list_file_node->qc_access_info = current_updation_list_file_node->qc_access_info;
                    new_updation_list_file_node->file_decmp_strategy = current_updation_list_file_node->file_decmp_strategy;

                    /*
                     * Reset the collection status of the updation list file once
                     * the file details are moved to the new updation list.
                     * This is done so that collected files other than
                     * these files need to be deleted
                     * Ex: Decrease in the Schedule Depth
                     */
                    status = MHSI_SetFileCollectionStatus(
                                      &(current_updation_list_file_node->file_collection_status),
                                        MHSI_CC_INT_FILE_NOT_ENABLED);

                }
                break;
            }
            current_updation_list_file_node = current_updation_list_file_node->next;
        }
        new_updation_list_file_node = new_updation_list_file_node->next;
    }

    /* Incase if there are some extra collected files in the current updation list,
     * the same should be deleted
     * Ex: Decrease in the Schedule Depth
     */
    current_updation_list_file_node = (void *)current_updation_list->mhsi_file_list.head;

    while(current_updation_list_file_node != NULL)
    {
        if(MHSI_IS_STATUS_SET(
                           current_updation_list_file_node->file_collection_status,
                           MHSI_CC_INT_FILE_COLLECTED))
        {
            MHSI_LOG_INFO1(("MERge At End Deleting %s stra 0x%X",
                    current_updation_list_file_node->filename,
                    current_updation_list_file_node->file_strategy));
            status = MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(
                                                current_updation_list_file_node,
                                                true,
                                                true);
            if(status == MHSI_INT_STATUS_OK)
            {
                partition_mem_info =
                    &(current_updation_list->partitions_list.partition_mem_info[current_updation_list_file_node->temp_storage_partition_indx]);

                partition_mem_info->file_storage_memory_used -=
                                        current_updation_list_file_node->compressed_size;
            }
        }
        current_updation_list_file_node = current_updation_list_file_node->next;
    }

    MHSI_LOG_INFO1(("Delete the current updation list"));

    /* Delete the current updation list */
    MHSI_CC_Collection_PushFileToFreeList(
                                   &(current_updation_list->mhsi_file_list));

    MHSI_LOG_INFO1(("Memory Config for Current Updation List: "));
    MHSI_CC_Collection_MM_PrintListMemoryStatus(current_updation_list);

    /* Mark updates_during_updates_list as updation list */
    partition_mem_info = current_updation_list->partitions_list.partition_mem_info;
    /*
    * The below if condition is to handle pu over pu with all files change:
    * If this is not done all files will be collected irrespective of memory
    */
    if(MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED == current_updation_list->loading_status)
    {
        MHSI_LOG_INFO1(("PU over PU with all files modified: Compare again"));
        MHSI_CC_Collection_CompareLists(
                                        current_updation_list,
                                        new_updation_list,
                                        update_list_comparison,
                                        &comparsion_info);
    }

    *current_updation_list = *new_updation_list;

    new_updation_list->partitions_list.partition_mem_info = partition_mem_info;

    MHSI_CC_Collection_InvalidateList(
                                new_updation_list,
                                push_to_free_list);

    MHSI_LOG_INFO1(("Memory Config for Updates Updation List: "));
    MHSI_CC_Collection_MM_PrintListMemoryStatus(current_updation_list);

#ifdef TEST_CODE
    MHSI_LOG_INFO1(("New List after merging"));
    printfileloaderlist(current_updation_list);
#endif

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList
 *****************************************************************************/
 /*!
 *  \brief         This function will delete the current updation list and mark the
 *                 new updation list as the final updation list and will resume the
 *                 collection.
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \pre           directory.db file is updated and updation file list is generated.
 *
 *  \post          The updated files will be collected based on the updation type
 *****************************************************************************/
static void MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList(
                                                MHSI_LIST_INFO*   current_updation_list,
                                                MHSI_LIST_INFO*   updated_updation_list)
{
    bool push_to_free_list = false;
    MHSI_CC_PARTITION_MEMORY_INFO *temp_mem_info;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_ReplaceCurrentUpdationListWithUpdatedList");
    MHSI_LOG_FN_ENTRY();

    /* Delete Current Updation list */
    MHSI_CC_Collection_PushFileToFreeList(&(current_updation_list->mhsi_file_list));

    /* Mark updates_during_updates_list as updation list */
    temp_mem_info = current_updation_list->partitions_list.partition_mem_info;

    *current_updation_list = *updated_updation_list;

    updated_updation_list->partitions_list.partition_mem_info = temp_mem_info;

    current_updation_list->file_list_collection_state = MHSI_CC_LIST_COLLECTION_STATE_START;
    /* Invalidate the Updates_during_updates list */
    MHSI_CC_Collection_InvalidateList(
                                        updated_updation_list,
                                        push_to_free_list);

    updated_updation_list = NULL;

    f_mhsi_cc_updates_handler.sequence_index =
            MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;

    f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates =
                    MHSI_CC_UPDATION_TYPE_START;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList
 *****************************************************************************/
 /*!
 *  \brief         This function will compare the new Updation list and with the
 *                 existing updation list and will create one final updation list
 *                 for the collection.
 *                 The new updation sequence will be decided
 *
 *  \param[in]     current_list - MHSI current file list
 *  \param[in]     updation_list - MHSI updation file list
 *
 *  \pre           directory.db file is updated and updation file list is generated.
 *
 *  \post          The updated files will be collected based on the updation type
 *****************************************************************************/
static void MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList(
                                                MHSI_LIST_INFO *current_updation_list,
                                                MHSI_LIST_INFO *updated_updation_list,
                                                MHSI_CC_UPDATION_TYPE updation_type)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_MergeCurrentUpdationListWithUpdatedList");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Compare and Merge updation list"));

    current_updation_list = current_updation_list;
    updated_updation_list = updated_updation_list;
    /* Compare the updation list and updates during updates list
     * and delete the modified collected files in updation list.
     * Merge updates_during_updates list to updation_list
     */
    MHSI_CC_Collection_MergeLists(
                                  current_updation_list,
                                  updated_updation_list);

    f_mhsi_cc_updates_handler.updation_type = updation_type;

    /* Start the full updation sequence */
    f_mhsi_cc_updates_handler.sequence_index =
                MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY;

    f_mhsi_cc_updates_handler.updation_type_for_updates_during_updates =
                    MHSI_CC_UPDATION_TYPE_START;

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MHSI_CC_Collection_StopList
 *****************************************************************************/
 /*!
 *  \brief         This function stops the file acquisition and changes loading
 *                  status
 *
 *  \param[in]     file_list_to_stop - list to be stopped
 *  \param[in]     is_source_stopped - source is being stopped or not
 *****************************************************************************/
static void MHSI_CC_Collection_StopList(MHSI_LIST_INFO* file_list_to_stop,
                                        bool            is_source_stopped)
{
    file_list_to_stop->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPING;

    /* Source is already stopped, so file loader stop will happen synchrosnously */
    (void)MHSI_CC_fileloader_StopFilesAcquisition(
                                                    (const MHSI_LIST_INFO* )file_list_to_stop,
                                                    is_source_stopped);

    file_list_to_stop->loading_status = MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED;

}

/******************************************************************************
 *  Function Name : MHSI_CC_UpdateFileStatusToClients
 *****************************************************************************/
 /*!
 *  \brief         This function notifies clients on file status change
 *
 *  \param[in]     file_collection_ptr - file ndoe to which there is an update
 *****************************************************************************/
void MHSI_CC_UpdateFileStatusToClients(const MHSI_CC_FL_FILE_INFO* file_collection_ptr,
                                       MHSI_CC_FILE_STATUS file_collection_status)
{
    bool is_seg_updt_sent = false;

    MHSI_DECLARE_FUNCTION("MHSI_CC_UpdateFileStatusToClients");

    /* Update the file collected status to QC */
    MHSI_CC_UpdateFileStatusToQC(
                      file_collection_ptr->file_type,
                      file_collection_ptr->start_date_time,
                      file_collection_ptr->end_date_time,
                      file_collection_ptr->key_start,
                      file_collection_ptr->key_end,
                      file_collection_status);


    if(MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED == file_collection_status)
    {
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        /* Close old directory db if any active */
        MHSI_QC_CloseOldDB(MHSI_STOP_REASON_DIR_DB_UPDATE);
#endif

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
        IBSI_NotifyDBStatusUpdate((char *)file_collection_ptr->filename, IBSI_DB_OPEN, IBSI_DIR_DB_BASIC);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        MHSI_NotifyDBStatusUpdate((char *)file_collection_ptr->filename, MHSI_DB_OPEN, MHSI_DIR_DB_BASIC);
#endif
    }

    /* Inform the Listener the file collection status */
    if(MHSI_CC_FILE_COLLECTION_STATUS_DELETED == file_collection_status)
    {
        MHSI_CC_Collection_ScheduleUpdateToListener(
                          file_collection_ptr,
                          file_collection_status,
                          NULL);
    }
    else
    {

        MHSI_CC_Collection_ScheduleUpdateToListener(
                          file_collection_ptr,
                          file_collection_status,
                          &is_seg_updt_sent);
    }

    /*
    * Send and notifications which depend on a combination of files.
    * If a notification has been sent in the above call, it means all
    * segments until then have been collected.
    */
    MHSI_CC_Collection_HandleDependencyNotifications(is_seg_updt_sent);
}

/******************************************************************************
 *  Function Name : MHSI_LockFileAcessMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used to lock the File access.
 *                  This should be locked while replacing the file by CC
 *                  and while accessing files by QC.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_LockFileAcessMutex(void)
{
    SYSTEM_STATUS lock_status = SYSTEMUTIL_STATUS_FAILED;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_LockFileAcessMutex");

    MHSI_LOG_INFO2(("Trying Lock For FileAcessMutex by %u", SYSTEMUTIL_THR_GetTid()));

    if(SYSTEMUTIL_THR_GetTid() == f_mhsi_tid)
    {
        f_mhsi_tid_cnt++;
        MHSI_LOG_INFO2(("Lock Mutex f_mhsi_tid %u Cnt is %u", f_mhsi_tid, f_mhsi_tid_cnt));
        lock_status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        lock_status = SYSTEMUTIL_THR_MutexLock(&g_mhsi_cc_file_access_mutex);
        if(SYSTEMUTIL_STATUS_OK == lock_status)
        {
            f_mhsi_tid = SYSTEMUTIL_THR_GetTid();
            MHSI_LOG_INFO2(("LOck Mutex is Locked"));
            f_mhsi_tid_cnt = 1U;
        }
    }

    if(SYSTEMUTIL_STATUS_OK == lock_status)
    {
        MHSI_LOG_INFO2(("Got Lock For FileAcessMutex"));
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}


/******************************************************************************
 *  Function Name : MHSI_UnlockFileAcessMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used to Unlock the File access.
 *                  This should be Unlocked after replacing the file by CC
 *                  and after getting file by QC.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MHSI_INT_STATUS MHSI_UnlockFileAcessMutex(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    SYSTEM_STATUS unlock_status = SYSTEMUTIL_STATUS_FAILED;

    MHSI_DECLARE_FUNCTION("MHSI_UnlockFileAcessMutex");

    MHSI_LOG_INFO2(("Trying UnLock For FileAcessMutex by %u", SYSTEMUTIL_THR_GetTid()));

    if(f_mhsi_tid_cnt != 1U)
    {
        f_mhsi_tid_cnt--;
        unlock_status = SYSTEMUTIL_STATUS_OK;
        MHSI_LOG_INFO2(("Lock Mutex Cnt is %u", f_mhsi_tid_cnt));
    }
    else
    {
        f_mhsi_tid_cnt = 0U;
        f_mhsi_tid = 0U;
        unlock_status = SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_cc_file_access_mutex);
        MHSI_LOG_INFO2(("Lock Mutex is released"));
    }

    if(SYSTEMUTIL_STATUS_OK == unlock_status)
    {
        MHSI_LOG_INFO2(("Got UnLock For FileAcessMutex"));
        status = MHSI_INT_STATUS_OK;
    }

    return status;
}


/******************************************************************************
 *  Function Name : MHSI_LockSegmentReplacementMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used while creating the db_slot.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
void MHSI_LockSegmentReplacementMutex(void)
/******************************************************************************/
{
    MHSI_DECLARE_FUNCTION("MHSI_LockSegmentReplacementMutex");

    MHSI_LOG_INFO2(("Trying Lock For GlobalBlockMutex"));
    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexLock(&g_mhsi_segment_replacement_mutex))
    {
        MHSI_LOG_INFO2(("Got Lock For GlobalBlockMutex"));
    }
}


/******************************************************************************
 *  Function Name : MHSI_UnLockSegmentReplacementMutex
 *****************************************************************************/
 /*!
 *  @brief          Mutex used while creating the db_slot.
 *
 *  @return         Returns the status of the request as MHSI_INT_STATUS.
 *                  Possible values are
 *                  MHSI_INT_STATUS_OK - Request executed successfully.
 *                  MHSI_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
void MHSI_UnLockSegmentReplacementMutex(void)
/******************************************************************************/
{
    MHSI_DECLARE_FUNCTION("MHSI_UnLockSegmentReplacementMutex");

    MHSI_LOG_INFO2(("Trying UnLock For GlobalBlockMutex"));
    if(SYSTEMUTIL_STATUS_OK ==
                SYSTEMUTIL_THR_MutexUnlock(&g_mhsi_segment_replacement_mutex))
    {
        MHSI_LOG_INFO2(("Got UnLock For GlobalBlockMutex"));
    }
}


/******************************************************************************
 *  Function Name : MHSI_CC_IsSegmentReplacementInProgress
 *****************************************************************************/
 /*!
 *  \brief          This funtion returns the state of segment replacement in CC
 *
 *  \return         Returns the status of the request as MHSI_INT_STATUS.
 *                  possible values are
 *                  true - Replacement in progress.
 *                  false - Currently there are no replacement in progress.
 *
 *****************************************************************************/
bool MHSI_CC_IsSegmentReplacementInProgress(void)
{
    return f_release_for_replace;
}


/******************************************************************************
 *  Function Name : MHSI_CC_SetSegmentReplacementInProgress
 *****************************************************************************/
 /*!
 *  \brief          This funtion sets the state of segment replacement in CC
 *
 *  \param          replacement_state -
 *                      true - if segment replacement is going to start
 *                      false - if segment replacement has been finished
 *
 *****************************************************************************/
static void MHSI_CC_SetSegmentReplacementInProgress(bool replacement_state)
{
    f_release_for_replace = replacement_state;
}

/******************************************************************************
*  Function Name : MHSI_CC_Collection_GetCurrentListPreferredLanguage
*****************************************************************************/
/*!
*  \brief          This function retrieves the preferred language from current list
*
*  \param[out]      preferred_lang - language details
*
*
*****************************************************************************/
void MHSI_CC_Collection_GetCurrentListPreferredLanguage(char* current_preferred_lang)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_GetCurrentListPreferredLanguage");
    MHSI_LOG_FN_ENTRY();

    strncpy(current_preferred_lang,
            f_mhsi_current_file_list_info.preferred_language,
            MHSI_API_ISO_LANG_CODE_LENGTH);

    MHSI_LOG_INFO3(("language set %s.", current_preferred_lang));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

/******************************************************************************
*  Function Name : MHSI_CC_Collection_StopQCAccessAndChangeLang
*****************************************************************************/
/*!
*  \brief          This function stops QC access
*
*  \param[in]     type - type of file that should be stopped from QC access
*
*****************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_StopQCAccessAndChangeLang(void)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CC_DEPENDANT_NOTIFICATIONS      *list_notfcn;
    MHSI_QC_RELEASE_FILE_INFO   release_file_list[MAX_MHSI_FILES_TO_BE_RELEASED];
    uint32_t                    number_of_files_to_release = 0U;
    MHSI_CC_FL_FILE_INFO*       file_node;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_StopQCAccessAndChangeLang");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Stop qc access for all string files"));

    /* Release all string files from db list */
    memset(release_file_list, 0, (sizeof(MHSI_QC_RELEASE_FILE_INFO) * MAX_MHSI_FILES_TO_BE_RELEASED));

    file_node = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);
    while(file_node != NULL)
    {
        if(file_node->file_type == MHSI_INT_FILE_TYPE_STRING
             || file_node->file_type == MHSI_INT_FILE_TYPE_RICH_META_DATA_STRING)
        {
            release_file_list[number_of_files_to_release].file_type = file_node->file_type;

            status = MHSI_GetFileName(
                                 file_node->cmp_storage_filename,
                                 file_node->storage_partition_indx,
                                 release_file_list[number_of_files_to_release].file_name,
                                 true,
                                 false);

            number_of_files_to_release++;
        }
        file_node = file_node->next;
    }


    if(number_of_files_to_release > 0U)
    {
        status = MHSI_QC_IFToCC_ReleaseFiles(number_of_files_to_release, release_file_list);
    }

    MHSI_LOG_INFO1(("String files expected to be released"));

    if(MHSI_INT_STATUS_ASYNC == status)
    {
        MHSI_LOG_INFO1(("Status ASYNC, waiting for release"));

        /* Wait for QC to release the files */
        status = MHSI_CC_Collection_IsAnyFileLockedByQC(&f_mhsi_current_file_list_info,
                                                        MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE,
                                                        MHSI_INT_FILE_TYPE_STRING);
    }
    else if(MHSI_INT_STATUS_OK != status)
    {
        MHSI_QC_LOG_FATAL(("MHSI_QC_DeleteDBList failed."
                           " file type: MHSI_INT_FILE_TYPE_STRING"));
        status = MHSI_INT_STATUS_NOT_OK;
    }
    else
    {
        MHSI_QC_LOG_INFO1(("string files released."));
    }

    if(MHSI_INT_STATUS_OK == status)
    {
        MHSI_LOG_INFO1(("Status OK, deleting files"));

        /* Lock all the files locked by QC */
        MHSI_CC_Collection_UpdateFilesLockForQCStatus(&f_mhsi_current_file_list_info, MHSI_INT_FILE_TYPE_STRING,true);

        MHSI_LOG_INFO1(("All string files marked lock not possible"));

        /* Delete string files */
        status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_current_file_list_info,
                                                         MHSI_INT_FILE_TYPE_STRING);

        /* Update lock-for-QC status */
        MHSI_CC_Collection_UpdateFilesLockForQCStatus(&f_mhsi_current_file_list_info, MHSI_INT_FILE_TYPE_STRING,false);

        if(status == MHSI_INT_STATUS_OK)
        {
            list_notfcn = &f_mhsi_current_file_list_info.dependent_notifications;

            if(list_notfcn->num_notifications > 0U)
            {
                MHSI_RESET_STATUS(list_notfcn->notification_mask,
                                (uint32_t)((uint32_t)1U << MHSI_INT_FILE_LIST_STATUS_EXTENDED_INFO_AVAILABLE));
                list_notfcn->num_notifications--;
                MHSI_LOG_INFO1(("list_notfcn->num_notifications: %d",list_notfcn->num_notifications));
            }

            /* Reset language-changed status */
            MHSI_CC_SetLanguagechangeStatus(false);

            /* Trigger Partial update for config change */
            status = MHSI_CC_Collection_DirectoryDBAcquired(
                                        f_collected_directory_db_storage_name, true, true);
        }
    }
    else
    {
        MHSI_LOG_ERROR(("QC Release all files failed status %d", status));
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}

/*******************************************************************************
* Function Name: MHSI_CC_TriggerFakeUpdate
*******************************************************************************/
/*!
* @brief     Trigger a fake update in MHSI for lang change and/or
*            config change scenarios.
*
* @param[in] MHSI_CC_TriggerFakeUpdate(void
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_CC_TriggerFakeUpdate(void)
{
    MHSI_INT_STATUS             status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_TriggerFakeUpdate");
    MHSI_LOG_FN_ENTRY();

    /* Handle update only if Update-over-Update is not in progress */
    if((f_mhsi_updates_during_updates_file_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED) ||
      (f_mhsi_updates_during_updates_file_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED))
    {
        /* Handle language change first which considers config change as well */
        if(MHSI_CC_IsLanguageChanged())
        {
            status = MHSI_CC_Collection_ChangeSILanguage();
        }
        else if(MHSI_CC_IsUpdateReq())
        {
            /* Reset Update requireed flag */
            MHSI_CC_SetUpdateRequiredStatus(false);

            /* Disable monitoring for directory.db */
            /* only if an update is already in progress */
            if(f_mhsi_updates_file_list_info.loading_status == MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES)
            {
                status = MHSI_CC_DirectoryDbMonitor(false);

                MHSI_LOG_INFO1(("monitoring for file %s stopped with status 0x%X",
                                f_mhsi_directory_file_info.storage_filename,status));
            }
            else
            {
                MHSI_LOG_INFO1(("Not disabling directory.db monitor."));
            }

            /* Trigger Partial update for config change */
            status = MHSI_CC_Collection_DirectoryDBAcquired(
                                        f_collected_directory_db_storage_name, true, false);
        }
        else
        {
            /* MISRA */
        }
    }
    else
    {
        MHSI_LOG_WARN(("Update Over Update in progress, will handle Lang change later"));
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}


/*******************************************************************************
* Function Name: MHSI_CC_IsLanguageChanged
*******************************************************************************/
/*!
* @brief     Check if language was changed
*
* @param[in] MHSI_CC_IsLanguageChanged(void
*
* @retval    true if language was changed.
*******************************************************************************/
bool MHSI_CC_IsLanguageChanged(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_IsLanguageChanged");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Is Lang Changed? %d", f_is_lang_changed));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
    return f_is_lang_changed;
}


/*******************************************************************************
* Function Name: MHSI_CC_SetLanguagechangeStatus
*******************************************************************************/
/*!
* @brief    Set/unset language changed status
*
* @param[in] is_changed
*
*******************************************************************************/
void MHSI_CC_SetLanguagechangeStatus(bool is_changed)
{
    MHSI_DECLARE_FUNCTION("MHSI_CC_SetLanguagechangeStatus");
    MHSI_LOG_FN_ENTRY();

    f_is_lang_changed = is_changed;

    MHSI_LOG_INFO1(("Setting Is Lang Changed to %d", f_is_lang_changed));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}




/*******************************************************************************
* Function Name: MHSI_CC_Collection_ChangeSILanguage
*******************************************************************************/
/*!
* @brief    Perform a Language change:
*                       - select the preferred language from the list and directory.db
*                       - stop directory db monitoring so that any update frm stream is
*                               blocked temporarily
*                       - stop QC access for all event and string files
*
* @param[in] MHSI_CC_Collection_ChangeSILanguage(void
*
* @retval    Returns the status of the request as MHSI_INT_STATUS.
*            possible values are
*            MHSI_INT_STATUS_OK - Request executed successfully.
*******************************************************************************/
MHSI_INT_STATUS MHSI_CC_Collection_ChangeSILanguage(void)
{
    MHSI_INT_STATUS status = MHSI_API_STATUS_NOT_OK;
    char  pref_lang_list[MHSI_MAX_LANG_BYTES] = {0};
    char  preferred_language[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    char  existing_pref_lang[MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS] = {0};
    uint32_t compare = 0U;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Collection_ChangeSILanguage");
    MHSI_LOG_FN_ENTRY();

    MHSI_CC_GetSiPreferenceLang(pref_lang_list);
    MHSI_CC_GetPrefLanguage(existing_pref_lang);

    MHSI_LOG_INFO1(("db_language_list %s.", f_mhsi_current_file_list_info.db_language_list));

    status = MHSI_CC_SelectPrefLang(pref_lang_list,
                           f_mhsi_current_file_list_info.db_language_list,
                           preferred_language,
                           strlen(f_mhsi_current_file_list_info.db_language_list)/(MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U));

    MHSI_LOG_INFO1(("selected preferred_language is %s.", preferred_language));

    /* Check if the user selected language is same as existing one */
    if(0U != strncmp(existing_pref_lang, preferred_language, MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U))
    {
        MHSI_LOG_INFO1(("Changing SI language to: %s",preferred_language));
        compare = strncmp(existing_pref_lang,
                  f_mhsi_current_file_list_info.db_language_list,
                  (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U));

        /* If user language is not present in DB, check if the default language is not existing one.*/
        if(status == MHSI_INT_STATUS_OK || 0U != compare)
        {
            /* Disable monitoring for directory.db */
            status = MHSI_CC_DirectoryDbMonitor(false);

            MHSI_LOG_INFO3(("monitoring for file dir DB stopped with status 0x%X",status));

            /* Stop QC access and proceed for update */
            status = MHSI_CC_Collection_StopQCAccessAndChangeLang();

            MHSI_LOG_WARN(("QC access stopped with status 0x%X", status));
        }
        else
        {
            /* User selected language not found and box language is same as first language in the db.*/
            /* So, not changing the language */
            MHSI_LOG_INFO1(("Not changing the language as default language is the existing one"));
            MHSI_CC_SetLanguagechangeStatus(false);
            status = MHSI_INT_STATUS_OK;
        }
    }
    else
    {
        MHSI_LOG_INFO1(("Not changing SI language. New SI language is same as existing one."));
        MHSI_CC_SetLanguagechangeStatus(false);
        status = MHSI_INT_STATUS_OK;
    }

    MHSI_LOG_FN_EXIT(status);
    return status;
}

#ifdef MHSI_DECOMP_TEST_CODE
void GetDecompressionSize(char* filename, uint32_t *size);
void GetDecompressionSize(char* filename, uint32_t *size)
{
    MHSI_CC_FL_FILE_INFO *file_ptr = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);
    bool file_found = false;

    while(file_ptr)
    {
        if(!strcmp(file_ptr->cmp_storage_filename, filename))
        {
            *size = file_ptr->decompressed_size;
            file_found = true;
            break;
        }
        file_ptr = file_ptr->next;
    }

    if(!file_found)
    {
        file_ptr = (void *)(f_mhsi_updates_file_list_info.mhsi_file_list.head);
        while(file_ptr)
        {
            if(!strcmp(file_ptr->cmp_storage_filename, filename))
            {
                *size = file_ptr->decompressed_size;
                file_found = true;
                break;
            }
            file_ptr = file_ptr->next;
        }
    }
    if(!file_found)
    {
        MHSI_LOG_INFO1(("Its not possible that a file is not found in list %s",
                            filename));
    }
}
#endif

#ifdef TEST_CODE
void printfileloaderlist(MHSI_LIST_INFO *list_info)
{
    MHSI_CC_FL_FILE_INFO* collection_file_pointer = NULL;

    MHSI_DECLARE_FUNCTION("printfileloaderlist");
    MHSI_LOG_FN_ENTRY();

   collection_file_pointer =
        (void *)(void *)list_info->mhsi_file_list.head;

    while(collection_file_pointer != NULL)
    {
        MHSI_LOG_INFO1(("name %s, status 0x%X, file strategy %d, decomp strategy %d"
                        "file comparison %d, file QC Acccess Info %d, file_hdl: 0x%X, cmp filename: %s",
                       collection_file_pointer->filename,
                       collection_file_pointer->file_collection_status,
                       collection_file_pointer->file_strategy,
                       collection_file_pointer->file_decmp_strategy,
                       collection_file_pointer->file_comparison,
                       collection_file_pointer->qc_access_info,
                       collection_file_pointer->file_handle,
                       collection_file_pointer->cmp_storage_filename));

        collection_file_pointer = collection_file_pointer->next;
    }

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

#endif
#ifdef LISTENER_TEST_CODE
static void test_fileloader_stop(void)
{
    MHSI_INT_STATUS status;

    status = MHSI_CC_fileloader_StopFilesAcquisition(&f_mhsi_current_file_list_info, false);
}


static void test_fileloader_start(void)
{
    MHSI_INT_STATUS status;
    MHSI_COLLECTION_CONFIG_PARAMS collection_config_params;

    collection_config_params.mhsi_collection_type =
                                        MHSI_COLLECTION_BASED_ON_SEGMENT;

    collection_config_params.mhsi_cc_file_state_callbk =
                                        MHSI_CC_Collection_FileLoaderStateChangeCallback;

    collection_config_params.mhsi_cc_file_collection_state_callbk =
                                        MHSI_CC_Collection_FileCollectionCallback;

    /* Collect the files in the list */
    status = MHSI_CC_fileloader_StartFilesAcquisition(
                                &(f_mhsi_current_file_list_info),
                                &collection_config_params);
}


void MHSI_Get_Dirdb(void)
{
    MHSI_INT_STATUS status;
    MHSI_COLLECTION_CONFIG_PARAMS collection_config_params;

    MHSI_DECLARE_FUNCTION("MHSI_Get_Dirdb");
    MHSI_LOG_FN_ENTRY();

    status = MHSI_CC_ParseDirectoryDBAndUpdateFileList(&f_mhsi_updates_file_list_info);

    MHSI_LOG_INFO3(("Parse DIRDB sta %u", status));

    collection_config_params.max_num_files_for_acquisition = 3;

    collection_config_params.mhsi_collection_type =
                                        MHSI_COLLECTION_BASED_ON_NUMBER_OF_FILES;

    collection_config_params.mhsi_cc_file_state_callbk =
                                        MHSI_CC_Collection_FileLoaderStateChangeCallback;

    collection_config_params.mhsi_cc_file_collection_state_callbk =
                                        MHSI_CC_Collection_FileCollectionCallback;

    status = MHSI_CC_fileloader_StartFilesAcquisition(
                                             &f_mhsi_updates_file_list_info,
                                             &collection_config_params);

   MHSI_LOG_INFO3(("Start File Acq sta %u", status));

    MHSI_LOG_FN_EXIT(status);
}

MHSI_CC_FL_FILE_INFO file_list[12];

void test_listener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                   MHSI_API_SCHEDULE_INFO*             schedule_info);

/* The below function is for testing calbacks */

/* call this function in MHSI_API_Start at the end, so it can be tested on bootup */
void MHSI_Init_FileListAndCalBacks(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_Init_FileListAndCalBacks");
    MHSI_LOG_FN_ENTRY();

    strcpy(file_list[0].filename, "service");
    file_list[0].file_type = MHSI_INT_FILE_TYPE_SERVICE;
    file_list[0].start_date_time = 0xFFFFFFFF;
    file_list[0].end_date_time = 0xFFFFFFFF;
    file_list[0].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[0].next = &file_list[1];

    strcpy(file_list[1].filename, "group");
    file_list[1].file_type = MHSI_INT_FILE_TYPE_GROUP;
    file_list[1].start_date_time = 0xFFFFFFFF;
    file_list[1].end_date_time = 0xFFFFFFFF;
    file_list[1].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[1].next = &file_list[2];

    strcpy(file_list[2].filename, "event1");
    file_list[2].file_type = MHSI_INT_FILE_TYPE_EVENT;
    file_list[2].start_date_time = 0x00000001;
    file_list[2].end_date_time = 0x00000010;
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[2].next = &file_list[3];

    strcpy(file_list[3].filename, "string1");
    file_list[3].file_type = MHSI_INT_FILE_TYPE_STRING;
    strcpy(file_list[3].lang, "eng");
    file_list[3].start_date_time = 0x00000001;
    file_list[3].end_date_time = 0x00000010;
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[3].next = &file_list[4];

    strcpy(file_list[4].filename, "event2");
    file_list[4].file_type = MHSI_INT_FILE_TYPE_EVENT;
    file_list[4].start_date_time = 0x00000011;
    file_list[4].end_date_time = 0x00000020;
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[4].next = &file_list[5];

    strcpy(file_list[5].filename, "string2");
    file_list[5].file_type = MHSI_INT_FILE_TYPE_STRING;
    strcpy(file_list[5].lang, "eng");
    file_list[5].start_date_time = 0x00000011;
    file_list[5].end_date_time = 0x00000020;
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[5].next = &file_list[6];

    strcpy(file_list[6].filename, "event3");
    file_list[6].file_type = MHSI_INT_FILE_TYPE_EVENT;
    file_list[6].start_date_time = 0x00000021;
    file_list[6].end_date_time = 0x00000030;
    file_list[6].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[6].next = &file_list[7];

    strcpy(file_list[7].filename, "string3");
    file_list[7].file_type = MHSI_INT_FILE_TYPE_STRING;
    strcpy(file_list[7].lang, "eng");
    file_list[7].start_date_time = 0x00000021;
    file_list[7].end_date_time = 0x00000030;
    file_list[7].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[7].next = &file_list[8];

    strcpy(file_list[8].filename, "event4");
    file_list[8].file_type = MHSI_INT_FILE_TYPE_EVENT;
    file_list[8].start_date_time = 0x00000031;
    file_list[8].end_date_time = 0x00000040;
    file_list[8].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[8].next = &file_list[9];

    strcpy(file_list[9].filename, "string4");
    file_list[9].file_type = MHSI_INT_FILE_TYPE_STRING;
    strcpy(file_list[9].lang, "eng");
    file_list[9].start_date_time = 0x00000031;
    file_list[9].end_date_time = 0x00000040;
    file_list[9].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[9].next = &file_list[10];

    strcpy(file_list[10].filename, "event5");
    file_list[10].file_type = MHSI_INT_FILE_TYPE_EVENT;
    file_list[10].start_date_time = 0x00000041;
    file_list[10].end_date_time = 0x00000050;
    file_list[10].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[10].next = &file_list[11];

    strcpy(file_list[11].filename, "string5");
    file_list[11].file_type = MHSI_INT_FILE_TYPE_STRING;
    strcpy(file_list[11].lang, "eng");
    file_list[11].start_date_time = 0x00000041;
    file_list[11].end_date_time = 0x00000050;
    file_list[11].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[11].next = NULL;

    f_mhsi_current_file_list_info.mhsi_file_list.head = (MHSI_LINKABLE *)file_list;

    MHSI_LOG_INFO1(("Registering Listener"));

    MHSI_API_RegisterScheduleInfoListener(
                        test_listener,
                        MHSI_API_SCHEDULE_INFO_TYPE_EVENT | MHSI_API_SCHEDULE_INFO_TYPE_GROUP);

    /*
     * All Files are collected
     */
    MHSI_LOG_INFO1(("Service Collected"));
    file_list[0].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[0],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Group Collected"));
    file_list[1].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[1],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event1 Collected"));
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[2],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String1 Collected"));
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[3],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event2 Collected"));
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[4],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String2 Collected"));
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event3 Collected"));
    file_list[6].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[6],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String3 Collected"));
    file_list[7].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[7],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event4 Collected"));
    file_list[8].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[8],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String4 Collected"));
    file_list[9].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[9],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event5 Collected"));
    file_list[10].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[10],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String5 Collected"));
    file_list[11].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[11],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);



    /*
     * 2nd Segment string is Failed
     */
    MHSI_LOG_INFO1(("2nd Segment String is Failed"));
    file_list[0].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[1].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[6].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[7].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[8].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[9].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[10].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[11].file_collection_status = MHSI_CC_INT_FILE_START;


    MHSI_LOG_INFO1(("Service Collected"));
    file_list[0].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[0],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Group Collected"));
    file_list[1].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[1],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event1 Collected"));
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[2],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String1 Collected"));
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[3],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event2 Collected"));
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[4],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String2 Failed"));
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_COLLECTION_FAILED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT);

    MHSI_LOG_INFO1(("Event3 Collected"));
    file_list[6].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[6],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String3 Collected"));
    file_list[7].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[7],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event4 Collected"));
    file_list[8].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[8],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String4 Collected"));
    file_list[9].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[9],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event5 Collected"));
    file_list[10].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[10],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String5 Collected"));
    file_list[11].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[11],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    /*
     * 2nd Segment string is NOT Collected
     */
    MHSI_LOG_INFO1(("2nd Segment String is Not Collected"));
    file_list[0].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[1].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[6].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[7].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[8].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[9].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[10].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[11].file_collection_status = MHSI_CC_INT_FILE_START;


    MHSI_LOG_INFO1(("Service Collected"));
    file_list[0].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[0],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Group Collected"));
    file_list[1].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[1],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event1 Collected"));
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[2],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String1 Collected"));
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[3],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event2 Collected"));
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[4],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String2 Not Collected"));
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_SCHEDULED;
#if 0 /* Should not inform listener as still its in scheudled stage */
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT);
#endif /* #if 0*/

    MHSI_LOG_INFO1(("Event3 Collected"));
    file_list[6].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[6],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String3 Collected"));
    file_list[7].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[7],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event4 Collected"));
    file_list[8].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[8],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String4 Collected"));
    file_list[9].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[9],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("Event5 Collected"));
    file_list[10].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[10],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String5 Collected"));
    file_list[11].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[11],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    /* 2nd string gets collected at end */
    MHSI_LOG_INFO1(("String2 Collected"));
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT);

    /* Testing Updates for 2nd segment*/
    MHSI_LOG_INFO1(("Time out for second segment second file but 1st is still not collected"));
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[6].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[7].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[8].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[9].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[10].file_collection_status = MHSI_CC_INT_FILE_START;
    file_list[11].file_collection_status = MHSI_CC_INT_FILE_START;

    MHSI_LOG_INFO1(("Event1 Collected"));
    file_list[2].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[2],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    MHSI_LOG_INFO1(("String1 Failed"));
    file_list[3].file_collection_status = MHSI_CC_INT_FILE_COLLECTION_FAILED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[3],
                            MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT);

    MHSI_LOG_INFO1(("String2 Timed Out"));
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_COLLECTION_FAILED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT);

    MHSI_LOG_INFO1(("Event2 Collected"));
    file_list[4].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);

    file_list[5].file_collection_status = MHSI_CC_INT_FILE_START;
    MHSI_LOG_INFO1(("String2 Timed Out"));
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_COLLECTION_FAILED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_TIME_OUT);

    MHSI_LOG_INFO1(("String2 Collected"));
    file_list[5].file_collection_status = MHSI_CC_INT_FILE_COLLECTED;
    MHSI_CC_Collection_ScheduleUpdateToListener(
                            &file_list[5],
                            MHSI_CC_FILE_COLLECTION_STATUS_COLLECTED);
}


void test_listener(MHSI_API_SCHEDULE_INFO_NOTIFICATION schedule_info_notification,
                   MHSI_API_SCHEDULE_INFO*             schedule_info)
{

    MHSI_DECLARE_FUNCTION("test_listener");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_INFO1(("Listener Received"));

    switch(schedule_info_notification)
    {
        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED:
        {
            MHSI_LOG_INFO1(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_UPDATED"));
            if(schedule_info != NULL)
            {
                MHSI_LOG_INFO1(("Info Type %s",
                                (schedule_info->schedule_info_type == MHSI_API_SCHEDULE_INFO_TYPE_EVENT)?
                                    "MHSI_API_SCHEDULE_INFO_TYPE_EVENT":"MHSI_API_SCHEDULE_INFO_TYPE_GROUP"
                                ));
                if(schedule_info->schedule_info.evt_segment_info != NULL)
                {
                    MHSI_LOG_INFO1(("Event Type %u Start 0x%X End 0x%X Lang %s",
                                    schedule_info->schedule_info.evt_segment_info->event_type,
                                    schedule_info->schedule_info.evt_segment_info->epoch_start_date_time,
                                    schedule_info->schedule_info.evt_segment_info->epoch_end_date_time,
                                    schedule_info->schedule_info.evt_segment_info->iso_lang_code));
                }
            }
            else
            {
                MHSI_LOG_INFO1(("schedule info is NULL"));
            }
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED:
        {
            MHSI_LOG_INFO1(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_DELETED"));
            if(schedule_info != NULL)
            {
                MHSI_LOG_INFO1(("Info Type %s",
                                (schedule_info->schedule_info_type == 1)?"MHSI_API_SCHEDULE_INFO_TYPE_EVENT":"MHSI_API_SCHEDULE_INFO_TYPE_GROUP"
                                ));
                if(schedule_info->schedule_info.evt_segment_info != NULL)
                {
                    MHSI_LOG_INFO1(("Event Type %u Start 0x%X End 0x%X Lang %s",
                                    schedule_info->schedule_info.evt_segment_info->event_type,
                                    schedule_info->schedule_info.evt_segment_info->epoch_start_date_time,
                                    schedule_info->schedule_info.evt_segment_info->epoch_end_date_time,
                                    schedule_info->schedule_info.evt_segment_info->iso_lang_code));
                }
            }
            else
            {
                MHSI_LOG_INFO1(("schedule info is NULL"));
            }
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT:
        {
            MHSI_LOG_INFO1(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_FILE_COLLECTION_TIME_OUT"));
            if(schedule_info != NULL)
            {
                MHSI_LOG_INFO1(("Info Type %s",
                                (schedule_info->schedule_info_type == 1)?"MHSI_API_SCHEDULE_INFO_TYPE_EVENT":"MHSI_API_SCHEDULE_INFO_TYPE_GROUP"
                                ));
                if(schedule_info->schedule_info.evt_segment_info != NULL)
                {
                    MHSI_LOG_INFO1(("Event Type %u Start 0x%X End 0x%X Lang %s",
                                    schedule_info->schedule_info.evt_segment_info->event_type,
                                    schedule_info->schedule_info.evt_segment_info->epoch_start_date_time,
                                    schedule_info->schedule_info.evt_segment_info->epoch_end_date_time,
                                    schedule_info->schedule_info.evt_segment_info->iso_lang_code));
                }
            }
            else
            {
                MHSI_LOG_INFO1(("schedule info is NULL"));
            }
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED:
        {
            MHSI_LOG_INFO1(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_FAILED"));
            if(schedule_info != NULL)
            {
                MHSI_LOG_INFO1(("Info Type %s",
                                (schedule_info->schedule_info_type == 1)?"MHSI_API_SCHEDULE_INFO_TYPE_EVENT":"MHSI_API_SCHEDULE_INFO_TYPE_GROUP"
                                ));
                if(schedule_info->schedule_info.evt_segment_info != NULL)
                {
                    MHSI_LOG_INFO1(("Event Type %u Start 0x%X End 0x%X Lang %s",
                                    schedule_info->schedule_info.evt_segment_info->event_type,
                                    schedule_info->schedule_info.evt_segment_info->epoch_start_date_time,
                                    schedule_info->schedule_info.evt_segment_info->epoch_end_date_time,
                                    schedule_info->schedule_info.evt_segment_info->iso_lang_code));
                }
            }
            else
            {
                MHSI_LOG_INFO1(("schedule info is NULL"));
            }
        }
        break;

        case MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED:
        {
            MHSI_LOG_INFO1(("MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED"));
            if(schedule_info != NULL)
            {
                MHSI_LOG_INFO1(("Info Type %s",
                                (schedule_info->schedule_info_type == 1)?"MHSI_API_SCHEDULE_INFO_TYPE_EVENT":"MHSI_API_SCHEDULE_INFO_TYPE_GROUP"
                                ));
                if(schedule_info->schedule_info.evt_segment_info != NULL)
                {
                    MHSI_LOG_INFO1(("Event Type %u Start 0x%X End 0x%X Lang %s",
                                    schedule_info->schedule_info.evt_segment_info->event_type,
                                    schedule_info->schedule_info.evt_segment_info->epoch_start_date_time,
                                    schedule_info->schedule_info.evt_segment_info->epoch_end_date_time,
                                    schedule_info->schedule_info.evt_segment_info->iso_lang_code));
                }
            }
            else
            {
                MHSI_LOG_INFO1(("schedule info is NULL"));
            }
        }
        break;

        default:
        {
            MHSI_LOG_INFO1(("Event is not handled 0x%X", schedule_info_notification));
        }
        break;
    }
}
#endif /* TEST_CODE */

#ifdef MHSI_GLOBAL_DATA_PRINT
void MHSI_Print_CollectionLists(void)
{
    MHSI_DECLARE_FUNCTION("MHSI_Print_CollectionLists");
    MHSI_LOG_FN_ENTRY();

    MHSI_LOG_FATAL(("MHSI: Going to print Collection list files"));
    MHSI_LOG_FATAL(("MHSI: Going to print Current Collection list files"));
    MHSI_Print_CollectionListFiles(&f_mhsi_current_file_list_info);
    MHSI_LOG_FATAL(("MHSI: Going to print Update Collection list files"));
    MHSI_Print_CollectionListFiles(&f_mhsi_updates_file_list_info);
    MHSI_LOG_FATAL(("MHSI: Going to print Update During Updates Collection list files"));
    MHSI_Print_CollectionListFiles(&f_mhsi_updates_during_updates_file_info);
    MHSI_LOG_FATAL(("MHSI: Printed Lists"));
}
void MHSI_Print_CollectionListFiles(MHSI_LIST_INFO *list_info)
{
    MHSI_CC_FL_FILE_INFO* collection_file_pointer = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_Print_CollectionListFiles");
    MHSI_LOG_FN_ENTRY();

   collection_file_pointer =
        (void *)list_info->mhsi_file_list.head;

    while(collection_file_pointer != NULL)
    {
        MHSI_LOG_FATAL(("name %s cmp %s, status 0x%X file strategy %d decomp strategy %d"
                        "file comparison %d file QC Acccess Info %d",
                       collection_file_pointer->filename,
                       collection_file_pointer->cmp_storage_filename,
                       collection_file_pointer->file_collection_status,
                       collection_file_pointer->file_strategy,
                       collection_file_pointer->file_decmp_strategy,
                       collection_file_pointer->file_comparison,
                       collection_file_pointer->qc_access_info));

        collection_file_pointer = collection_file_pointer->next;
    }
    MHSI_LOG_FATAL(("List Variables are LoadSta %u Res %u Add %u Fil_Allc %u Keep %u Max_Cmp %u FS_Use %u MEM_Add %u Res_Us %u Is_A %u IS_F %u",
                    list_info->loading_status,
                    list_info->reserved_memory,
                    list_info->additional_memory,
                    list_info->file_storage_memory_allocated,
                    list_info->keep_databases_decompressed,
                    list_info->max_cmp_segment_size,
                    list_info->file_storage_memory_used,
                    list_info->memory_taken_from_additional,
                    list_info->reserv_addi_mem_used,
                    list_info->is_memry_used_from_add_for_updates,
                    list_info->is_memry_used_from_fs_for_updates));

    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);
}

void MHSI_PrintGlobalDataInMHSI(void)
{
    MHSI_Print_CollectionLists();
    MHSI_Print_mhch_stats();
    MHSI_Print_MHCH_Int_Stats();
    MHSI_Print_FileLoader_Stats();
    MHSI_Print_State_MGMT_Variables();
}
#endif

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT) || defined(ENABLE_EXTENDED_MHSI_SUPPORT)

static void MHSI_CC_Update_Collection_Status()
{
    MHSI_INT_STATUS            status = MHSI_INT_STATUS_NOT_OK;
    uint32_t                   ii;
    MHSI_CC_INT_STATE          mhsi_cc_int_state = MHSI_CC_INT_STATE_START;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Update_Collection_Status");
    MHSI_LOG_FN_ENTRY();

    f_collected_directory_db_storage_name[0] = '\0';

    /* Release all the files locked by QC */
    status = MHSI_QC_IFToCC_ReleaseFiles(
                                                MHSI_QC_IFTOCC_RELEASE_ALL_FILES,
                                                NULL);

    MHSI_LOG_INFO1(("Release file status 0x%X", status));

    if(MHSI_INT_STATUS_ASYNC == status)
    {
        /* Wait for QC to release the files */
        MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_WAITING_FOR_QC_STOP);
        status = MHSI_CC_Collection_IsAnyFileLockedByQC(&f_mhsi_current_file_list_info,
                                                        MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE,
                                                        MHSI_INT_FILE_TYPE_ALL);
    }

    if (MHSI_INT_STATUS_OK == status)
    {
        MHSI_CC_GetInternalState(&mhsi_cc_int_state);
        MHSI_LOG_INFO1(("current state 0x%X", mhsi_cc_int_state));

        /*
         * MHSI CC state might be changed to MHSI_CC_INT_STATE_STARTING_SOURCE or
         * MHSI_CC_INT_STATE_RUNNING if MHSI_QC_HandleLangChange delayed. So
         * checking only for MHSI_CC_INT_STATE_STOPPING_QC_ACCESS to move to stopped.
         */
        if (MHSI_CC_INT_STATE_STOPPING_QC_ACCESS == mhsi_cc_int_state)
        {
            MHSI_CC_UpdateInternalState(MHSI_CC_INT_STATE_STOPPED);
            MHSI_LOG_INFO1(("updated state to MHSI_CC_INT_STATE_STOPPED"));
        }

        status = MHSI_CC_Collection_DeleteCollectedFiles(&f_mhsi_current_file_list_info,
                                                          MHSI_INT_FILE_TYPE_ALL);

        /* Call the below sequence to reset the Storages */
        for(ii = 0U;
            ii < f_mhsi_current_file_list_info.partitions_list.num_partitions;
            ii++)
        {
            MHSI_CC_PARTITION_SetClearOnAvailable(ii);
        }

        MHSI_CC_Collection_InvalidateList(&f_mhsi_current_file_list_info,
                                          true);

        MHSI_CC_UpdateMWState();
    }
    else
    {
        MHSI_LOG_ERROR(("QC Release all files failed status %d", status));
    }

    if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("UnLocking the File Acces Mutex"));
    }

    MHSI_LOG_FN_EXIT(status);
}


/******************************************************************************
 *  Function Name : GetOldDirectoryDBName
 *****************************************************************************/
 /*!
 *  \brief         After directroy db is acquired, this function will return the old directory
 *                 name so that we can send 'closed' call to all the users. esp., dCTAP.
 *
 *  \param[out]    old_dir_name
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - Either this is the first directory db
 *                                          which means, there is no 'old' or some
 *                                          error in the directory name format.
 *
 *  \pre           MHSI is in running state
 *
 *  \post         Directory.db is parsed.The list of files from the directory.db
 *                are acquired based on the configuration
 *****************************************************************************/
static MHSI_INT_STATUS GetOldDirectoryDBName(char* old_dir_name)
{
    char *ptr_underscore = NULL, *db_name = NULL;
    int ver_no = 0;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    if (f_collected_directory_db_storage_name[0] != '\0')
    {
        db_name = strrchr (f_collected_directory_db_storage_name, '/');
        db_name++; /* Move 1 forward to skip '/' */
        ptr_underscore = strstr(db_name, "_");

        if (ptr_underscore)
        {
            ver_no = strtol(ptr_underscore+1, NULL, 10);

            if (ver_no > 0)
            {
                ver_no--;

                snprintf(old_dir_name,strlen(db_name)-strlen(ptr_underscore)+1, "%s", db_name);
                sprintf(old_dir_name, "%s%s%d%s", old_dir_name,"_",ver_no,".db");
                old_dir_name[strlen(old_dir_name)+1] = '\0';
                status = MHSI_INT_STATUS_OK;
            }
        }
    }
       return status;
}

static MHSI_INT_STATUS GetCurrentDirectoryDBName(char* current_dir_name)
{
    char *db_name = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    if (f_collected_directory_db_storage_name[0] != '\0')
    {

        db_name = strrchr (f_collected_directory_db_storage_name, '/');
        sprintf(current_dir_name, "%s", db_name+1);
        status = MHSI_INT_STATUS_OK;
     }
       return status;
}

/*******************************************************************************
 *  Function Name : MHSI_QC_CloseOldDB
 ******************************************************************************/
 /*!
 *  \brief          This function sends the close notification to dCTAP.
 *
 *  \param[in]      stop reason, directory db update or language change
 *
 *  \return         None
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
static void MHSI_QC_CloseOldDB(MHSI_CC_STOP_REASON reason)
{
    char old_dir_name[MHSI_MAX_FILE_NAME_LENGTH];

    MHSI_DECLARE_FUNCTION("MHSI_QC_CloseOldDB");

    f_mhsi_stop_reason = reason;
    f_update_in_progress = false; // One segment is acquired; OR No segment changed;

    MHSI_LOG_INFO1(("f_is_old_db_notified=%d f_mhsi_stop_reason=%d",
            f_is_old_db_notified, f_mhsi_stop_reason));

    if ( !f_is_old_db_notified  && ( GetOldDirectoryDBName(old_dir_name) == MHSI_INT_STATUS_OK))
    {
        f_is_old_db_notified  = true;

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
        IBSI_NotifyDBStatusUpdate(old_dir_name, IBSI_DB_CLOSE, IBSI_DIR_DB_BASIC);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        MHSI_NotifyDBStatusUpdate(old_dir_name, MHSI_DB_CLOSE, MHSI_DIR_DB_BASIC);
#endif
    }
    else
    {
        MHSI_LOG_INFO1(("GetOldDirectoryDBName returns error"));
    }
}


static void MHSI_QC_CloseAllDB(void)
{
    char current_dir_name[MHSI_MAX_FILE_NAME_LENGTH];

    MHSI_DECLARE_FUNCTION("MHSI_QC_CloseAllDB");

    f_mhsi_stop_reason = MHSI_STOP_REASON_LANG_CHANGE;

    /* Close old directory db if any present before closing current directory db */
    MHSI_QC_CloseOldDB(f_mhsi_stop_reason);

    if ( GetCurrentDirectoryDBName(current_dir_name) == MHSI_INT_STATUS_OK )
    {
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
        IBSI_NotifyDBStatusUpdate(current_dir_name, IBSI_DB_CLOSE, IBSI_DIR_DB_BASIC);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
        MHSI_NotifyDBStatusUpdate(current_dir_name, MHSI_DB_CLOSE, MHSI_DIR_DB_BASIC);
#endif
    }
    else
    {
        MHSI_LOG_INFO1(("GetCurrentDirectoryDBName returns error"));
        /* Before collecting the new directory DB on langauage change or manual tune 
          if mhsi stop is called, then mhsi state has to be updated properly */
        MHSI_CC_Update_Collection_Status();
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_HandleDirDBVersionDiff_Callback
 ******************************************************************************/
 /*!
 *  \brief          CALLBACK FUNCTION
 *
 *  \param[in]    inline with sqlite3_exec()
 *
 *  \return         0, so that sqlite will cotinue with the query execution.
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
static int MHSI_QC_HandleDirDBVersionDiff_Callback(void *pContext,
                                                              int num_line,
                                                              char** parameter_array,
                                                              char** param)
{

    static char full_file_name[MHSI_MAX_FILE_NAME_LENGTH];
    MHSI_CONFIG_STORAGE_INFO    storage_cfg_info;

    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
    sprintf(full_file_name,"%s%s%s",storage_cfg_info.path,storage_cfg_info.dcmp_path,parameter_array[0]);

    MHSI_CC_FM_DeleteFile(MHSI_API_STORAGE_FILE_SYSTEM_POSIX_INTERFACE,full_file_name);

    return 0;
}

void MHSI_QC_HandleCloseDB(char* old_file_name )
{
    MHSI_DECLARE_FUNCTION("MHSI_QC_HandleCloseDB");

    MHSI_LOG_INFO1(("old_file_name=%s f_mhsi_stop_reason=%d",old_file_name,f_mhsi_stop_reason));

    if(f_mhsi_stop_reason == MHSI_STOP_REASON_DIR_DB_UPDATE)
    {
        MHSI_QC_HandleDirDBVersionDiff(old_file_name);
    }
    else if(f_mhsi_stop_reason == MHSI_STOP_REASON_LANG_CHANGE)
    {
        MHSI_QC_HandleLangChange(old_file_name);
    }
}

/*******************************************************************************
 *  Function Name : MHSI_QC_HandleDirDBVersionDiff
 ******************************************************************************/
 /*!
 *  \brief          This function tries to find the difference between the 2 versions of directory.db
 *
 *  \param[in]    old directory name
 *
 *  \return         None
 *
 *  \pre             None.
 *
 *  \post            None.
 *
 *  \note            For IB Profile.
 ******************************************************************************/
void MHSI_QC_HandleDirDBVersionDiff(char* old_file_name )
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    DBENGINE_API_DbContext* db_handle = NULL;

    static char query_string[MHSI_MAX_FILE_NAME_LENGTH*2]; /* Keep it static so that stack memory is not used */
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    char *pErrMsg = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_HandleDirDBVersionDiff");
    MHSI_QC_LOG_FN_ENTRY();

    if (( db_status = DBENGINE_API_Open(
                            old_file_name,
                            &db_handle)) == DBENGINE_API_STATUS_OK)
    {
        sprintf(query_string, "ATTACH '%s' AS new;", f_collected_directory_db_storage_name);

        if ( ( db_status = DBENGINE_API_Exec(
                                    db_handle,
                                    query_string,
                                    NULL,
                                    NULL,
                                    NULL)) != DBENGINE_API_STATUS_OK)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec attach Error"));
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }

        /* SELECT d_filename FROM Directory WHERE d_filename NOT IN (SELECT d_filename FROM new.Directory); */

        sprintf(query_string, "SELECT "MHSI_BASIC_DIRECTORY_DB_COLUMN_FILE_NAME" FROM Directory WHERE "MHSI_BASIC_DIRECTORY_DB_COLUMN_FILE_NAME" NOT IN (SELECT "MHSI_BASIC_DIRECTORY_DB_COLUMN_FILE_NAME" FROM new.Directory);");

        if ( ( db_status = DBENGINE_API_Exec(
                                    db_handle,
                                    query_string,
                                    MHSI_QC_HandleDirDBVersionDiff_Callback,
                                    NULL,
                                    &pErrMsg)) != DBENGINE_API_STATUS_OK)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec query Error, db_status: %d pErrMsg: %s", db_status, (pErrMsg != NULL) ? pErrMsg : ""));
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }

        if (( db_status = DBENGINE_API_Close(db_handle)) != DBENGINE_API_STATUS_OK)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Close Error"));
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }
    }
    else
    {
        MHSI_QC_LOG_FATAL(("DBENGINE_API_Open Error"));
    }

    MHSI_QC_LOG_FN_EXIT(status);
}

static void MHSI_QC_HandleLangChange(char* old_file_name )
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    DBENGINE_API_DbContext* db_handle = NULL;

    static char query_string[MHSI_MAX_FILE_NAME_LENGTH*2]; /* Keep it static so that stack memory is not used */
    SYSTEM_STATUS db_status = DBENGINE_API_STATUS_ERROR;
    char *pErrMsg = NULL;

    MHSI_QC_DECLARE_FUNCTION("MHSI_QC_HandleLangChange");
    MHSI_QC_LOG_FN_ENTRY();

    if (( db_status = DBENGINE_API_Open(
                            old_file_name,
                            &db_handle)) == DBENGINE_API_STATUS_OK)
    {

        /* SELECT d_filename FROM Directory WHERE d_filename NOT IN (SELECT d_filename FROM new.Directory); */

        sprintf(query_string, "SELECT "MHSI_BASIC_DIRECTORY_DB_COLUMN_FILE_NAME" FROM Directory;");

        if ( ( db_status = DBENGINE_API_Exec(
                                    db_handle,
                                    query_string,
                                    MHSI_QC_HandleDirDBVersionDiff_Callback,
                                    NULL,
                                    &pErrMsg)) != DBENGINE_API_STATUS_OK)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Exec query Error, db_status: %d pErrMsg: %s", db_status, (pErrMsg != NULL) ? pErrMsg : ""));
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }

        if (( db_status = DBENGINE_API_Close(db_handle)) != DBENGINE_API_STATUS_OK)
        {
            MHSI_QC_LOG_FATAL(("DBENGINE_API_Close Error"));
        }
        else
        {
            status = MHSI_INT_STATUS_OK;
        }
    }
    else
    {
        MHSI_QC_LOG_FATAL(("DBENGINE_API_Open Error"));
    }

    MHSI_CC_Update_Collection_Status();

    MHSI_QC_LOG_FN_EXIT(status);
}

#ifdef FEATURE_MEDIA_GATEWAY
MHSI_INT_STATUS MHSI_CC_GetCurrentFileListInfo(MHSI_API_CURRENT_FILE_LIST_INFO *list_info,
                                                    uint32_t *number_of_db_infos_copied, unsigned char* pref_language)
{
    MHSI_CC_FL_FILE_INFO* collection_file_pointer = NULL;
    int str_operation_ret_status = EOK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_GetCurrentFileListInfo");
    MHSI_LOG_FN_ENTRY();

    if ((list_info == NULL) || (number_of_db_infos_copied== NULL) || (pref_language == NULL))
    {
        return (MHSI_INT_STATUS_NOT_OK);
    }

    if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Failed to lock file access mutex"));
    }
    else
    {
        collection_file_pointer = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);
        *number_of_db_infos_copied = 0;
        while (collection_file_pointer != NULL)
        {
            /* If db file type is not MHSI_INT_FILE_TYPE_STRING
             * OR db file language is same as pref_language
             * THEN add the entry list_info.
            */
            if ((collection_file_pointer->file_type != MHSI_INT_FILE_TYPE_STRING) ||
                ((ERR_IS_OK(strcmp_s((char*)collection_file_pointer->lang, \
                (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U), \
                (const char *)pref_language, &str_operation_ret_status))) && \
                (!str_operation_ret_status)))
            {
                strcpy_s(list_info[*number_of_db_infos_copied].filename, MHSI_MAX_FILE_NAME_LENGTH,
                                        collection_file_pointer->filename);
                if (MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status,
                        MHSI_CC_INT_FILE_COLLECTED) && \
                        MHSI_IS_STATUS_SET(collection_file_pointer->file_decmp_strategy,
                        MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED))
                {
                    list_info[*number_of_db_infos_copied].file_collection_status =
                        MHSI_API_SCHEDULE_INFO_NOTIFICATION_SCHEDULE_COMPLETED;
                }
                else
                {
                    list_info[*number_of_db_infos_copied].file_collection_status =
                        MHSI_API_SCHEDULE_INFO_NOTIFICATION_SEGMENT_START;
                }
                MHSI_LOG_INFO1(("MHSI_CC_GetCurrentFileListInfo Name %s status 0x%x",
                               collection_file_pointer->filename,
                               collection_file_pointer->file_collection_status));

                *number_of_db_infos_copied +=1;
            }
            else
            {
                MHSI_LOG_ERROR(("MHSI_CC_GetCurrentFileListInfo : File %s is not" \
                    "of pref_lang(%s) type, file lang is of [%s] type", \
                    collection_file_pointer->filename, pref_language, \
                    collection_file_pointer->lang));
            }
            collection_file_pointer = collection_file_pointer->next;
        }

        if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("Failure in UnLocking File Acces Mutex"));
        }
    }
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);

    return MHSI_INT_STATUS_OK;
}

/*******************************************************************************
 *  Function Name : MHSI_CC_NotifyDBStatusUpdate
 ******************************************************************************/
 /*!
 *  \brief         This function notifies IBSI/MHSI client about DB status(open).
 *                 If DB file type is string, its lang type is of box_language
 *                 type, file collection status is collected and its decompressed.
 *
 *  \param[in]     current box langauage(box_language)
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - if input param is NULL or mutex
 *                                          access fails.
 *
 * \pre            Client don't have update of DB status (box_language type files).
 *
 * \post           if request executed properly then IBSI/MHSI clients
 *                 holds db(string db files) status.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_NotifyDBStatusUpdate(char* box_language)
{
    MHSI_CC_FL_FILE_INFO* collection_file_pointer = NULL;
    int str_operation_ret_status = EOK;
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
    char active_dir_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
#endif

    MHSI_DECLARE_FUNCTION("MHSI_CC_NotifyDBStatusUpdate");
    MHSI_LOG_FN_ENTRY();

    if (box_language == NULL)
    {
        return (MHSI_INT_STATUS_NOT_OK);
    }

    if(MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Failed to lock file access mutex"));
    }
    else
    {
#ifdef FEATURE_MGW_MULTI_LANG_DB_DOWNLOAD_SUPPORT
        status = MHSI_CC_GetActiveDirectoryName(active_dir_name);

        if (status == MHSI_INT_STATUS_OK)
        {
            IBSI_NotifyDBStatusUpdate(active_dir_name,IBSI_DB_LANG_CHANGE, IBSI_DIR_DB_BASIC);
        }
#endif

        collection_file_pointer = (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);
        while (collection_file_pointer != NULL)
        {
            /* If db file type is MHSI_INT_FILE_TYPE_STRING
             * AND db file language is same as box lang
             * AND db file collection status is MHSI_CC_INT_FILE_COLLECTED
             * AND db file dcmp strategy is MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED
             * THEN notify DB status update to clients.
            */
            if ((collection_file_pointer->file_type == MHSI_INT_FILE_TYPE_STRING) &&
                (0 == (strncmp((char*)collection_file_pointer->lang, box_language, (MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS - 1U)))) && \
                (MHSI_IS_STATUS_SET(collection_file_pointer->file_collection_status, \
                    MHSI_CC_INT_FILE_COLLECTED)) && \
                (MHSI_IS_STATUS_SET(collection_file_pointer->file_decmp_strategy,
                    MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED)))
            {
#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
                IBSI_NotifyDBStatusUpdate((char *)collection_file_pointer->filename, \
                        IBSI_DB_OPEN, IBSI_DIR_DB_BASIC);
#elif defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                MHSI_NotifyDBStatusUpdate((char *)collection_file_pointer->filename, \
                    MHSI_DB_OPEN, MHSI_DIR_DB_BASIC);
#endif
            }
            collection_file_pointer = collection_file_pointer->next;
        }
        if(MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("Failure in UnLocking File Acces Mutex"));
        }
    }
    MHSI_LOG_FN_EXIT(MHSI_INT_STATUS_OK);

    return MHSI_INT_STATUS_OK;
}

#endif

#endif

static MHSI_INT_STATUS ValidateFileData(MHSI_LIST_INFO *mhsi_list, char *source_file_name,
                                        char *destination_file_name, int file_cmp_size, int file_dcomp_size)
{
    MHSI_CC_FL_FILE_INFO *collection_file_pointer = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
    char *sub_string = NULL;
#endif

    MHSI_DECLARE_FUNCTION("ValidateFileData");

    collection_file_pointer = (void *)(mhsi_list->mhsi_file_list.head);

    while (collection_file_pointer != NULL)
    {
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        if (EOK == strstr_s((char *)source_file_name,strnlen_s((char *)source_file_name, MHSI_MAX_FILE_NAME_LENGTH),
                            collection_file_pointer->filename,strnlen_s((char *)collection_file_pointer->filename,
                            MHSI_MAX_FILE_NAME_LENGTH),&sub_string))
#else
        if(strstr(source_file_name,collection_file_pointer->filename))
#endif
        {
            if ((collection_file_pointer->compressed_size == file_cmp_size) &&
                     (collection_file_pointer->decompressed_size == file_dcomp_size))
            {
                status = MHSI_INT_STATUS_OK;
            }
            else
            {
                MHSI_LOG_ERROR(("Error in file size validation: %s %d %d %d %d", source_file_name,
                                    collection_file_pointer->compressed_size, file_cmp_size,
                                    collection_file_pointer->decompressed_size, file_dcomp_size));
                status = MHSI_INT_STATUS_NOT_OK;
            }
            break;
        }
        collection_file_pointer = collection_file_pointer->next;
    }
    return status;
}

MHSI_INT_STATUS MHSI_CC_ValidateFileData(char *source_file_name, char *destination_file_name, int file_cmp_size, int file_dcomp_size)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    MHSI_DECLARE_FUNCTION("MHSI_CC_ValidateFileData");

    if (MHSI_LockFileAcessMutex() != MHSI_INT_STATUS_OK)
    {
        MHSI_LOG_ERROR(("Failed to lock file access mutex"));
    }
    else
    {
        if (f_mhsi_current_file_list_info.loading_status >= MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES)
        {
            status = ValidateFileData(&f_mhsi_current_file_list_info, source_file_name, destination_file_name, file_cmp_size, file_dcomp_size);
        }

        if ((status != MHSI_INT_STATUS_OK) && (f_mhsi_updates_file_list_info.loading_status >= MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES))
        {
            status = ValidateFileData(&f_mhsi_updates_file_list_info, source_file_name, destination_file_name, file_cmp_size, file_dcomp_size);
        }

        if ((status != MHSI_INT_STATUS_OK) &&
            (f_mhsi_updates_during_updates_file_info.loading_status >= MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES))
        {
            status = ValidateFileData(&f_mhsi_updates_during_updates_file_info, source_file_name, destination_file_name,
                                        file_cmp_size, file_dcomp_size);
        }

        if (MHSI_UnlockFileAcessMutex() != MHSI_INT_STATUS_OK)
        {
            MHSI_LOG_ERROR(("Failure in UnLocking File Acces Mutex"));
        }
    }
    return status;
}

static MHSI_INT_STATUS GetDirectoryVersion(char *file_name, int *dir_ver)
{
    char *ptr_underscore = NULL;
    char *db_name = NULL;
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;

    if (file_name[0] != '\0')
    {
        db_name = strrchr (file_name, '/');
        db_name++; /* Move 1 forward to skip '/' */
        ptr_underscore = strstr(db_name, "_");

        if (ptr_underscore)
        {
            *dir_ver = strtol(ptr_underscore+1, NULL, 10);
            status = MHSI_INT_STATUS_OK;
        }
    }
    return status;
}

/*******************************************************************************
 *  Function Name : MHSI_CC_GetActiveDirectoryName
 ******************************************************************************/
 /*!
 *  \brief         This function returns active/current collected directory db name
 *                 active_dir_name length should be MHSI_MAX_FILE_NAME_LENGTH (128)
 *
 *  \param[out]    directory db name(active_dir_name)
 *
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK - if directory db is not acuired yet or
 *                                          some error in the directory name format.
 *
 * \pre            active_dir_name is empty.
 *
 * \post           if request executed properly then active_dir_name will
 *                 hold current active directory name.
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_GetActiveDirectoryName(char* active_dir_name)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_NOT_OK;
    char *db_name;

    MHSI_DECLARE_FUNCTION("MHSI_CC_GetActiveDirectoryName");
    MHSI_LOG_FN_ENTRY();

    if ((f_collected_directory_db_storage_name[0] != '\0')
        && (active_dir_name != NULL))
    {
        /*The global varibale(f_collected_directory_db_storage_name) here has
        DB name along with path (like:-/tmp/mhsi/directory_0.db) so separating
        out the DB name in below statement*/
        db_name = strrchr (f_collected_directory_db_storage_name, '/');

        /*The variable db_name here has the db name along with '/'
        (like-/directory_0.db) so separating the same in below statment.*/
        memcpy(active_dir_name, db_name+1, MHSI_MAX_FILE_NAME_LENGTH);

        MHSI_LOG_INFO1(("Active Directory.db is %s", active_dir_name));
        status = MHSI_INT_STATUS_OK;
    }
    else
    {
        MHSI_LOG_ERROR(("ERROR : Dir DB file is not acquired yet or active_dir_name is NULL"));
    }
    MHSI_LOG_FN_EXIT(status);

    return status;
}

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
/*******************************************************************************
 *  Function Name : MHSI_CC_Get_Diagnostic_info
 ******************************************************************************/
 /*!
 *  \brief         This function collects the MHSI config path based on the platform
                      and collecting MHSI DBs info list used for diagnostics screen
 *  \param[out]    diaginfo_buffer
 *..\param[in]     type - List type current, update or update duing update list
 *  \return        Returns the status of the request as MHSI_INT_STATUS.
 *                 posssible values are
 *                 MHSI_INT_STATUS_OK - Request executed successfully.
 *                 MHSI_INT_STATUS_NOT_OK -
 *
 ******************************************************************************/
MHSI_INT_STATUS MHSI_CC_Get_Diagnostic_info(MHSI_CC_DIAG_LIST_TYPE type,
                                                            UBYTE *diaginfo_buffer, USHORT buffer_size)
{
    MHSI_INT_STATUS status = MHSI_INT_STATUS_OK;
    MHSI_CC_FL_FILE_INFO *collection_file_pointer = NULL;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Get_Diagnostic_info");
    MHSI_LOG_FN_ENTRY();



        switch(type){
        case MHSI_DIAG_LIST_TYPE_CURR:
            collection_file_pointer =
                (void *)(f_mhsi_current_file_list_info.mhsi_file_list.head);
                MHSI_CC_Serialize_Diagnostic_information(collection_file_pointer,diaginfo_buffer,buffer_size);
            break;
#ifdef NEVER
        case MHSI_DIAG_LIST_TYPE_UPDATES:
            collection_file_pointer =
                (void *)(f_mhsi_updates_file_list_info.mhsi_file_list.head);
            if(collection_file_pointer != NULL){
                snprintf((char*)diaginfo_buffer,buffer_size,(char*)f_mhsi_diag_update_list_start);
                MHSI_CC_Serialize_Diagnostic_information(collection_file_pointer,diaginfo_buffer,buffer_size);
            }
            break;
        case MHSI_DIAG_LIST_TYPE_UPDATES_DURING_UPDATES:
            collection_file_pointer =
                (void *)(f_mhsi_updates_during_updates_file_info.mhsi_file_list.head);
            if(collection_file_pointer != NULL){
                snprintf((char*)diaginfo_buffer,buffer_size,(char*)f_mhsi_diag_updates_during_updates_list_start);
                MHSI_CC_Serialize_Diagnostic_information(collection_file_pointer,diaginfo_buffer,buffer_size);
            }
            break;
#endif /* NEVER */
        default:
            status = MHSI_INT_STATUS_NOT_OK;
            MHSI_LOG_ERROR(("ERROR : Invalid List type"));
            break;
        }
    return status;
}

#define SIZE_IN_KB(SIZE)                        (SIZE / 1024)
#ifdef ENABLE_SAFEC_LIB_SUPPORT
        /* Allow strncmp_s only when s1 length is equal to s2 length */
#define IS_SAME_FILE(FILE1, FILE2, s1_len, s2_len, indicator) \
            (((s1_len = strnlen_s((char *)FILE1, MHSI_MAX_FILE_NAME_LENGTH)) == (s2_len = strnlen_s((char *)FILE2, MHSI_MAX_FILE_NAME_LENGTH))) \
             && (ERR_IS_OK(strncmp_s((char *)FILE1, s1_len, (char *)FILE2, s2_len, &indicator)) && (indicator == 0)))
#else
#define IS_SAME_FILE(FILE1, FILE2, s1_len, s2_len, indicator) \
            (0 == strncmp((char *)FILE1, (char *)FILE2, MHSI_MAX_FILE_NAME_LENGTH))
#endif /* ENABLE_SAFEC_LIB_SUPPORT */

static void MHSI_CC_Serialize_Diagnostic_information(MHSI_CC_FL_FILE_INFO *collection_file_pointer,
                                                     UBYTE *diaginfo_buffer, USHORT buffer_size)
{
    UBYTE string_time[30];
    NDS_TIME nds_time;
    char *new_filename=NULL;
    char old_str[36]=MHSI_RICH_DATA;
    char rep_str[16]=MHSI_RICH_DATA_REP;
    uint32_t memory_size=0;
    ANSI_TIME ansi_time;
    int i=0;
    MHSI_CC_FILE_FAILURE_DIAG mhsi_acquisition_failure;
    DIR                         *dirp = NULL;
    struct dirent               *entry = NULL;
    struct stat                 st = {0};
    MHSI_CONFIG_STORAGE_INFO    storage_cfg_info = {0};
    char                        current_dir_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    char                        rmd_db_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    char                        file_name[MHSI_MAX_FILE_NAME_LENGTH] = {0};
    MHSI_CC_FL_FILE_INFO        *tmp_cptr = NULL;
    bool                        is_active_file = false;
    uint32_t                    file_size = 0;
    int                         indicator = 0;
    USHORT                      buffer_index = 0;
    size_t                      s1_len = 0;
    size_t                      s2_len = 0;
    int                         curr_dir_ver = 0xFFFFFFFF;
    int                         mon_dir_ver = 0xFFFFFFFF;

    MHSI_DECLARE_FUNCTION("MHSI_CC_Serialize_Diagnostic_information");
    MHSI_LOG_FN_ENTRY();

    if (buffer_index < buffer_size)
    {
        buffer_index += snprintf((char *)diaginfo_buffer,
                            buffer_size, (char *)f_mhsi_diagnostics_info_start);
    }

    MHSI_CC_FM_GetUsedMemory((char *)&(mhsi_cfg_path[0]),&memory_size);

    if (buffer_index < buffer_size)
    {
        buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                            (buffer_size - buffer_index),
                            "Memory : Total %d KB Used %u KB\n",
                            SIZE_IN_KB(mhsi_total_memory), SIZE_IN_KB(memory_size));
    }

    if ((buffer_index < buffer_size) &&
        (MHSI_INT_STATUS_OK == GetDirectoryVersion(f_collected_directory_db_storage_name, &curr_dir_ver)) &&
        (MHSI_INT_STATUS_OK == GetDirectoryVersion(f_mhsi_directory_file_info.storage_filename, &mon_dir_ver)))
    {
        buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                 (buffer_size - buffer_index),
                                 "Version: Basic[%d, %d]\n",
                                 curr_dir_ver, mon_dir_ver);
    }

#if defined(ENABLE_EXTENDED_MHSI_SUPPORT) || (defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_INFINITE_UX_SUPPORT))
    /* 1. Ignore loading_status so that diagnostics info shown during collection also.
     * 2. Parse through "/tmp/mhsi/dcmp" folder and compare agains collection_file_pointer.
     * 3. Add "*" Prefix for the files other than basic directory db
     *    (RMD files and old files which are not deleted) indicates the files not yet deleted.
     */
    (void)MHSI_CFG_RetrieveScheduleStorageInfo(MHSI_CFG_STORAGE_INFO_INDX_RAM, &storage_cfg_info);
    strcat((char *)storage_cfg_info.path, (const char *)storage_cfg_info.dcmp_path);

    /* open the directory "/tmp/mhsi/dcmp" */
    dirp = opendir(storage_cfg_info.path);
    if (NULL == dirp)
    {
        MHSI_LOG_ERROR(("Failed opening directory"));
    }
    else
    {
        (void)GetCurrentDirectoryDBName(current_dir_name);
        RMD_GetCurrentDirectoryDBName(rmd_db_name);
        while (NULL != (entry = readdir(dirp)))
        {
            MHSI_LOG_INFO3(("getting the file name: %s",entry->d_name));
            if (IS_SAME_FILE(entry->d_name, ".", s1_len, s2_len, indicator) ||
                IS_SAME_FILE(entry->d_name, "..", s1_len, s2_len, indicator))
            {
                MHSI_LOG_INFO3(("Skipping empty directory"));
            }
            else if ((current_dir_name[0] != '\0') &&
                    IS_SAME_FILE(entry->d_name, current_dir_name, s1_len, s2_len, indicator))
            {
                MHSI_LOG_INFO3(("Skipping current directory file"));
            }
            else if ((rmd_db_name[0] != '\0') &&
                    IS_SAME_FILE(entry->d_name, rmd_db_name, s1_len, s2_len, indicator))
            {
                MHSI_LOG_INFO3(("Skipping RMD directory file"));
            }
            else
            {
                is_active_file = false;
                tmp_cptr = collection_file_pointer;

                /* Check whether the file present with mhsi */
                while (NULL != tmp_cptr)
                {
                    if (IS_SAME_FILE(entry->d_name, tmp_cptr->filename, s1_len, s2_len, indicator))
                    {
                        /* active file */
                        is_active_file = true;
                        break;
                    }
                    tmp_cptr = tmp_cptr->next;
                }

                if (is_active_file)
                {
                    new_filename = MHSI_CC_Replace_String(tmp_cptr->filename, old_str, rep_str);
                    file_size = tmp_cptr->decompressed_size;
                    APIAnsiTimeTypeToNdsTime((ULONG*)&tmp_cptr->end_date_time, &nds_time);
                    APIConvertNdsTimeToAnsiTime(&nds_time, (struct tm *)&ansi_time);
                }
                else
                {
                    new_filename = MHSI_CC_Replace_String(entry->d_name, old_str, rep_str);

                    /* Get file created time from stat */
                    snprintf(file_name, MHSI_MAX_FILE_NAME_LENGTH, "%s%s",
                        storage_cfg_info.path, entry->d_name);
                    if (stat(file_name, &st))
                    {
                        MHSI_LOG_WARN(("Error in getting the file stat : %s",file_name));
                        /* No need to break. Its ok to show wrong date */
                        file_size = 0;
#ifdef ENABLE_SAFEC_LIB_SUPPORT
                        memset_s((void *)&ansi_time, sizeof(ansi_time), 0, sizeof(ansi_time));
#else
                        memset((void *)&ansi_time, 0, sizeof(ansi_time));
#endif /* ENABLE_SAFEC_LIB_SUPPORT */
                    }
                    else
                    {
                        file_size = (uint32_t)st.st_size;
                        ansi_time = *(gmtime(&st.st_ctime));
                        APICorrectToLocalTime(&ansi_time); /* Add local timeoffset */
                    }
                }

                /* In MJD date starts from 1900, hence 0 means year 1900 */
                ansi_time.tm_year += 1900;
                ansi_time.tm_mon += 1;
                (void)sprintf((char *)string_time,
                            "%d-%d-%d %d:%d:%d",
                            ansi_time.tm_year,ansi_time.tm_mon,ansi_time.tm_mday,
                            ansi_time.tm_hour,ansi_time.tm_min,ansi_time.tm_sec);

                if (NULL != new_filename)
                {
                    if (buffer_index < buffer_size)
                    {
#if defined(ENABLE_EXTENDED_MHSI_SUPPORT)
                        buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index), "%s%s / %s / %dKB\n",
                                (!is_active_file ? "* " : ""),
                                new_filename, string_time, SIZE_IN_KB(file_size));
#elif (defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_INFINITE_UX_SUPPORT))
                        buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index), "%s%s / %dKB / %s\n",
                                (!is_active_file ? "* " : ""),
                                new_filename, SIZE_IN_KB(file_size), string_time);
#endif
                    }
                    free(new_filename);
                }
            }
        }
        (void)closedir(dirp);
    }
#else
    while(collection_file_pointer != NULL && f_mhsi_current_file_list_info.loading_status==MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED){

        new_filename = MHSI_CC_Replace_String(collection_file_pointer->filename,old_str,rep_str);
        APIAnsiTimeTypeToNdsTime((ULONG*)&collection_file_pointer->end_date_time,&nds_time);
        APIConvertNdsTimeToAnsiTime(&nds_time, (struct tm *)&ansi_time);
        /* In MJD date starts from 1900, hence 0 means year 1900 */
        ansi_time.tm_year += 1900;
        ansi_time.tm_mon += 1;
       (void)sprintf((char *)string_time,"%d-%d-%d %d:%d:%d", ansi_time.tm_year,ansi_time.tm_mon,ansi_time.tm_mday,ansi_time.tm_hour,ansi_time.tm_min,ansi_time.tm_sec);

        if(new_filename!=NULL)
        {
            if (buffer_index < buffer_size)
            {
                buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                    (buffer_size - buffer_index),"%s / %s  / %d KB \n",\
                new_filename,string_time,SIZE_IN_KB(collection_file_pointer->decompressed_size));
            }
            free(new_filename);
        }

        collection_file_pointer = collection_file_pointer->next;
    }
#endif /* ENABLE_EXTENDED_MHSI_SUPPORT */

    MHSI_CC_Get_Failure_info((MHSI_CC_FILE_FAILURE_DIAG *)&mhsi_acquisition_failure);
    if(mhsi_acquisition_failure.failure_count > 0)
    {
        if (buffer_index < buffer_size)
        {
            buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index),
                                (char *)f_mhsi_failure_diagnostics_info_start);
        }
        for(i=0;i<mhsi_acquisition_failure.failure_count;i++)
        {
            if(mhsi_acquisition_failure.failed_info[i].filename[i] != '\0' )
            {
                if (buffer_index < buffer_size)
                {
                    buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                        (buffer_size - buffer_index),
                                        "%s / %s / %d  \n",\
                                        mhsi_acquisition_failure.failed_info[i].filename,
                                        mhsi_acquisition_failure.failed_info[i].failed_time,
                                        mhsi_acquisition_failure.failed_info[i].reason);
                }
            }
        }
        if (buffer_index < buffer_size)
        {
            buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                                (buffer_size - buffer_index),
                                (char *)f_mhsi_failure_diagnostics_info_end);
        }
    }
    if (buffer_index < buffer_size)
    {
        buffer_index += snprintf((char *)&diaginfo_buffer[buffer_index],
                            (buffer_size - buffer_index),
                            (char *)f_mhsi_diagnostics_info_end);
    }
}

char *MHSI_CC_Replace_String(const char *s, char *old_str, char *rep_str)
{
    char *ret;
    int i, count = 0;
    int replen = strlen(rep_str);
    int oldlen = strlen(old_str);

if((*s !='\0')&&(*old_str!='\0'))
{
    for (i = 0; s[i] != '\0'; i++)
    {
        if (strstr(&s[i], old_str) == &s[i])
        {
            count++;
            i += oldlen - 1;
        }
    }
    ret = (char *)malloc(i + count * (replen - oldlen)+1);
    if (ret == NULL)
        return NULL;
    i = 0;
    while (*s)
    {
        if (strstr(s, old_str) == s) //compare the substring with the newstring
        {
            strcpy(&ret[i], rep_str);
            i += replen; //adding newlength to the new string
            s += oldlen;//adding the same old length the old string
        }
        else
            {
        ret[i++] = *s++;
    }
    ret[i] = '\0';
   }
}
else
{
    ret = (char *)malloc(strlen(s)+1);
    if (ret == NULL)
    return NULL;
    strcpy(ret,s);
}
    return ret;
}
#endif

