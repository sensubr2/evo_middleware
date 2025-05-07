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
*  Task/Module Name    : MHSI Collection and Updates Handler
*  File Name           : mhsi_cc_collection.h
*  Author              : RameshBabu P
*  Originated          : 10/05/2010
*
*  Description         : Handles the collection and updates MHSI data.
*
******************************************************************************/

#ifndef __INC_MHSI_COLLECTION_AND_UPDATES_HANDLER__
#define __INC_MHSI_COLLECTION_AND_UPDATES_HANDLER__

/*! \file mhsi_cc_collection.h
 *  \brief  Internal header file for MHSI updates handler. Handles the MHSI
 *          collection and updates.
 *          Need to add more comments (RAMESH - TODO)
 */

#include "mhsi_qc_iftocc.h"
/******************************************************************************
##############################################################
#                                 Defines                                     #
##############################################################
******************************************************************************/

/* Invalid version Number */
#define MHSI_INVALID_VERSION_NUMBER                      (0xFFU)

/* Invalid time */
#define MHSI_INT_INVALID_TIME                           (0xFFFFFFFFU)

#define MHSI_CC_ISO_LANGUAGE_CODE_NUMBER_CHARS          (4U)

typedef uint32_t MHSI_CC_QC_FILE_ACCESS_INFO;

#define MHSI_CC_QC_FILE_ACCESS_INFO_START                           (0x00000000U)

#define MHSI_CC_QC_FILE_ACCESS_INFO_LOCKED                          (0x00000001U)
                                    /* File is in use by QC */

#define MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_GAIN_MEMORY  (0x00000002U)
                                    /* CC has requested QC to release the file, so that once the
                                     * same is released, some memory can be gained for update
                                     */

#define MHSI_CC_QC_FILE_ACCESS_INFO_REQUESTED_UNLOCK_TO_DELETE_FILES (0x00000004U)
                                    /* CC has requested QC to release the file, so that once the
                                     * same is released, the file can be deleted to gain memory for update
                                     */

#define MHSI_CC_QC_FILE_ACCESS_INFO_LOCK_NOT_POSSIBLE                (0x00000008U)
                                    /* CC has requested QC to release the file for
                                     * gaining memory, then the same file cannot be
                                     * again requested by QC
                                     */

#define MHSI_CC_QC_FILE_ACCESS_INFO_END                             (0xFFFFFFFFU)


/* Reasons why a full update was signalled. */
typedef uint32_t MHSI_CC_UPDATION_TYPE_REASON;

/* Change in decompression strategy */
#define MHSI_CC_UPDATION_TYPE_REASON_DECOMPRESSION_STRAT_CHANGE  (0x00000001)

/* The schedule windows have moved */
#define MHSI_CC_UPDATION_TYPE_REASON_ROLL_FORWARD                (0x00000002)

/* update in the service information */
#define MHSI_CC_UPDATION_TYPE_REASON_SERVICE_UPDATE              (0x00000004)

/* Change in the binxml */
#define MHSI_CC_UPDATION_TYPE_REASON_BINXML_UPDATE               (0x00000008)

/* The language has changed */
#define MHSI_CC_UPDATION_TYPE_REASON_LANGUAGE_CHANGE             (0x00000010)


typedef uint32_t MHSI_CC_FILE_DECOMPRESSION_INFO;

#define MHSI_CC_FILE_DECOMPRESSION_INFO_START                      (0x00000000U)

#define MHSI_CC_FILE_DECOMPRESSION_INFO_TRANSMISSION_NOT_COMPRESSED (0x00000001U)
                                    /*
                                     * Strategy used if headend transmits the file
                                     * without compression
                                     */

#define MHSI_CC_FILE_DECOMPRESSION_INFO_KEEP_ALWAYS_DECOMPRESSED   (0x00000002U)
                                    /*
                                     * Strategy used if enough memory is available
                                     * to keep the file decompressed
                                     */

#define MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSING         (0x00000004U)
                                    /* Strategy used if the file is in decompressing mode */

#define MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_COMPRESSED            (0x00000008U)
                                    /* Set if file is kept compressed */

#define MHSI_CC_FILE_DECOMPRESSION_INFO_FILE_DECOMPRESSED          (0x00000010U)
                                    /* Set if file is kept decompressed */

#define MHSI_CC_FILE_DECOMPRESSION_INFO_DECOMPRESS_AFTER_COLLECTION   (0x00010000U)
                                    /*
                                     * The file has to be decompressed after
                                     * collection: other wise it has to be
                                     * decompressed during replacement or not
                                     * which will be decided by the other flags
                                     * for Config A & B
                                     */
#define MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_COMPRESSED            (0x00020000U)

#define MHSI_CC_FILE_DECOMPRESSION_INFO_MOVE_DECOMPRESSED          (0x00040000U)

#define MHSI_CC_FILE_DECOMPRESSION_INFO_END                        (0xFFFFFFFFU)

#define MHSI_CC_GET_PARTITION_MEM_INFO(list,indx)                   (&(list)->partitions_list.partition_mem_info[(indx)])

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
#define MHSI_MAX_FAILED_INFO 5
#endif

/*! @} */


/******************************************************************************
###############################################################################
#              Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup mhsi_cc_collection_enums
 * @{
 */

/*!
 *  \brief  This enumerates the various file collection strategies
 */
typedef enum MHSI_CC_FILE_STRATEGY_TAG
{
    MHSI_CC_FILE_STRATEGY_START                         = (0x00000000),

    MHSI_CC_FILE_STRATEGY_COLLECT_NOW                   = (0x00000001),
                                         /*
                                          * Current List/Updation List: All the files to
                                          * be collected are marked with this strategy
                                          */
    MHSI_CC_FILE_STRATEGY_COLLECT_AFTER_UPDATION        = (0x00000002),
                                          /*
                                          * Updation List:
                                          * Partial Update: All the files that can be collected
                                          * once enough memory is available
                                          * Full Update: All the max depth files
                                          */
    MHSI_CC_FILE_STRATEGY_USE_CURRENT_LIST_FILE         = (0x00000003),
                                        /* Updation List: If there is no change
                                         * in the file during updation and the file is collected
                                         */
    MHSI_CC_FILE_STRATEGY_TO_BE_COLLECTED               = (0x00000004),
                                        /* Updation List: Once there is an update, all the files
                                         * are marked as "To Be Collected". Based on the memory
                                         * availability, the files can be marked to appropraie
                                         * strategy
                                         */
    MHSI_CC_FILE_STRATEGY_DELETE_FILE_TO_GAIN_MEMEORY   = (0x00000005),
                                         /* Current List: When during updation, enough memory is
                                          * not availble to collect the updated segment OR
                                          * enough memory is not available for replacing the files
                                          */
    MHSI_CC_FILE_STRATEGY_COLLECTED_AND_REPLACED        = (0x00000006),
                                         /* Updation List: Once the files are replaced in \
                                          * the current list.
                                          */
    MHSI_CC_FILE_STRATEGY_COLLECTED_AND_TO_BE_REPLACED  = (0x00000007),
                                         /* Updation List: Once the entire segment is collected and
                                          * Collection module is waiting for the QC to release the
                                          * current list files for replacing.
                                          */
    MHSI_CC_FILE_STRATEGY_COLLECTED_AND_NOT_REPLACED    = (0x00000008),
                                         /* Updation List: The file marked with this strategy
                                          * is collected but since the entire segment
                                          * is not collected, this cannot be replaced
                                          * in the current list
                                          */

    MHSI_CC_FILE_STRATEGY_END                           = (0xFFFFFFFF)
}MHSI_CC_FILE_STRATEGY;


/*!
 *  \brief  This enumerates the various file comparison strategies to find out the
 *          exact change in the file during updates
 */
typedef enum MHSI_CC_FILE_COMPARISON_TAG
{
    MHSI_CC_FILE_COMPARISON_START                           = (0x00000000),

    MHSI_CC_FILE_COMPARISON_NONE                            = (0x00000001),
                                         /* This is used for initialisation */
    MHSI_CC_FILE_COMPARISON_NOT_PRESENT                     = (0x00000002),
                                         /* No Comparison available, this is new file */
    MHSI_CC_FILE_COMPARISON_CHANGED                         = (0x00000003),
                                         /* There is a change in the file */
    MHSI_CC_FILE_COMPARISON_NOT_CHANGED                     = (0x00000004),
                                         /* There is no change in the file*/
    MHSI_CC_FILE_COMPARISON_ADDED                           = (0x00000005),
                                         /* This is a new file which has been added */

    MHSI_CC_FILE_COMPARISON_END                             = (0xFFFFFFFF)
}MHSI_CC_FILE_COMPARISON;

/*! @} */


/*!
 *  \brief  This enumerates the list files loading status
 */
typedef enum MHSI_CC_LIST_LOADING_STATUS_TAG
{
    MHSI_CC_LIST_LOADING_STATUS_START                            = (0x00000000),

    MHSI_CC_LIST_LOADING_STATUS_LOADING_NOT_STARTED              = (0x00000001),
                    /* The file acquisition not yet started - used for initilisation */
    MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB             = (0x00000002),
                    /* Directory. db is set for acquisition */
    MHSI_CC_LIST_LOADING_STATUS_LOADING_DIRECTORY_DB_COMPLETED   = (0x00000003),
                    /* Directory. db acquisition completed */
    MHSI_CC_LIST_LOADING_STATUS_LOADING_FILES                    = (0x00000004),
                    /* File Acquisition is Requested - First Time Collection or during Updates */
    MHSI_CC_LIST_LOADING_STATUS_LOADING_COMPLETED                = (0x00000005),
                    /* File acquisition completed */
    MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPING                 = (0x00000006),
                    /* The file acquisition is requested to be stopped */
    MHSI_CC_LIST_LOADING_STATUS_LOADING_STOPPED                  = (0x00000007),
                    /* The file acquisition is stopped */

    MHSI_CC_LIST_LOADING_STATUS_END                              = (0xFFFFFFFF)
}MHSI_CC_LIST_LOADING_STATUS;


typedef enum MHSI_CC_UPDATION_STATE_TAG
{
    MHSI_CC_UPDATION_STATE_INITIAL                                                          = (0x00000000),

    MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_LOADING                                        = (0x00000001),
                                        /* The file acquisition from the current list is requested to stop */
    MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_QC_ACCESS                                      = (0x00000002),
                                        /* The QC access for the files in current list is requested to be released */
    MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_QC_ACCESS_STOP                          = (0x00000003),
                                        /* The QC is yet to release the files in the current lis */
    MHSI_CC_UPDATION_STATE_DECIDE_UPDATE_LIST_LOADING_WITH_FREE_MEMORY                      = (0x00000004),
                                        /* Deciding whether the updated files can be acquired with available free memory */
    MHSI_CC_UPDATION_STATE_STOP_QC_ACCESS_TO_GAIN_MEMORY                                    = (0x00000005),
                                        /* Decide if releasing the files(config B) can gain enough memory for update */
    MHSI_CC_UPDATION_STATE_DECIDE_FILES_TO_BE_DELETED_TO_GAIN_MEMORY                        = (0x00000006),
                                        /* Deciding Files to be deleted to gain memory for acquiring updated files */
    MHSI_CC_UPDATION_STATE_STOP_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS                       = (0x00000007),
                                        /* Request the QC to release the files that have to be deleted to gain memory */
    MHSI_CC_UPDATION_STATE_WAITING_FOR_CURRENT_LIST_REQUIRED_FILES_QC_ACCESS_STOP           = (0x00000008),
                                        /* The QC is yet to release the required files in the current lis */
    MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST_REQUIRED_FILES_TO_GAIN_MEMORY                = (0x00000009),
                                        /* Delete the files to gain memory for acquiring updated files */
    MHSI_CC_UPDATION_STATE_LOADING_UPDATION_LIST                                            = (0x0000000A),
                                        /* Loading updated files with the available memory */
    MHSI_CC_UPDATION_STATE_DECIDE_IF_REPLACE_LIST_REQUIRED                                  = (0x0000000B),
                                        /* Decide whether to replace current list or not when a partition is forced unavailable during updates. */
    MHSI_CC_UPDATION_STATE_WAITING_FOR_PARTITION_AVAILABLE                                  = (0x0000000C),
                                        /* waiting for partition to collect files during partial update */
    MHSI_CC_UPDATION_STATE_WAITING_FOR_UPDATION_LIST_QC_ACCESS_STOP                         = (0x0000000D),
                                        /* The QC is yet to release the files in the update list */
    MHSI_CC_UPDATION_STATE_UPDATE_UPDATED_LIST_TO_CURRENT_LIST                              = (0x0000000E),
                                        /* Update the updated files from the updation list to the current list once collected */
    MHSI_CC_UPDATION_STATE_DELETE_CURRENT_LIST                                              = (0x0000000F),
                                        /* Delete the current list */
    MHSI_CC_UPDATION_STATE_MOVE_LIST_FROM_UPDATION_TO_CURRENT                               = (0x00000010),
                                        /* Mark the Uodation list as Current list */
    MHSI_CC_UPDATION_STATE_STOP_UPDATION_LIST_LOADING                                       = (0x00000011),
                                        /* If there is update during Updates, there is a need to stop the updation list loading */
    MHSI_CC_UPDATION_STATE_COMPLETE                                                         = (0x00000012),
                                        /* The Updation is Complete */

    MHSI_CC_UPDATION_STATE_END                                                              = (0xFFFFFFFF)
}MHSI_CC_UPDATION_STATE;


typedef enum MHSI_CC_UPDATION_TYPE_TAG
{
    MHSI_CC_UPDATION_TYPE_START                             = (0x00000000),

    MHSI_CC_UPDATION_TYPE_FULL_SCHEDULE_UPDATE              = (0x00000001),
                                        /* Full Schedule Update */
    MHSI_CC_UPDATION_TYPE_PARTIAL_SCHEDULE_UPDATE           = (0x00000002),
                                        /* Partial Update */

    MHSI_CC_UPDATION_TYPE_END                               = (0xFFFFFFFF)
}MHSI_CC_UPDATION_TYPE;


typedef enum MHSI_CC_LIST_COLLECTION_STATE_TAG
{
    MHSI_CC_LIST_COLLECTION_STATE_START         = 0,

    MHSI_CC_LIST_COLLECTION_STATE_COLLECTING    = 1,

    MHSI_CC_LIST_COLLECTION_STATE_COMPLETE      = 2,

    MHSI_CC_LIST_COLLECTION_STATE_END           = (0xFFFFFFFF)
} MHSI_CC_LIST_COLLECTION_STATE;

/*!
 *  \brief  This enumerates the various file comparison strategies to find out the
 *          exact change in the file during updates
 */
typedef enum MHSI_CC_STOP_QC_ACCESS_TAG
{
    MHSI_CC_STOP_QC_ACCESS_START                           = (0x00000000),

    MHSI_CC_STOP_QC_ACCESS_EXCLUDE_NONE                    = (0x00000001),
                                         /* Stop complete QC Access */
    MHSI_CC_STOP_QC_ACCESS_EXCLUDE_GRP_SVC                 = (0x00000002),
                                         /* Stop QC access other than group and service related files */

    MHSI_CC_STOP_QC_ACCESS_END                             = (0xFFFFFFFF)
}MHSI_CC_STOP_QC_ACCESS;


/*! @} */

typedef enum MHSI_CC_STOP_REASON_TAG
{
    MHSI_STOP_REASON_INVALID = 0x0,
    MHSI_STOP_REASON_DIR_DB_UPDATE = 0x1,
    MHSI_STOP_REASON_LANG_CHANGE = 0x2,
    MHSI_STOP_REASON_HOME_TRANSPONDER_CHANGE = 0x3 /* as of now, unused. */
}MHSI_CC_STOP_REASON;

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
typedef enum MHSI_CC_DIAG_LIST_TYPE_TAG
{
    MHSI_DIAG_LIST_TYPE_INVALID = 0x0,
    MHSI_DIAG_LIST_TYPE_CURR = 0x1,
    MHSI_DIAG_LIST_TYPE_UPDATES = 0x2,
    MHSI_DIAG_LIST_TYPE_UPDATES_DURING_UPDATES = 0x3
}MHSI_CC_DIAG_LIST_TYPE;
#endif

/******************************************************************************
###############################################################################
#                                 Data Structures.                            #
###############################################################################
******************************************************************************/
/*! \ingroup mhch_cc_collection_structs
  * @{
  */

typedef struct MHSI_CC_PARTITION_MEMORY_INFO_TAG
{
    uint32_t file_storage_memory_allocated;     /* File storage memory should be used for collection */
    uint32_t reserved_memory;                   /* Memory reserved for decompressing the compressed files */
    uint32_t additional_memory;                 /* Additional Memory */
    uint32_t file_storage_memory_used;          /* File storage memory used */
    uint32_t reserv_addi_mem_used;              /* Memory used from additional and Additional Memory */
    uint32_t memory_taken_from_additional;      /* Memory taken from additional memory for updation */
    uint32_t max_cmp_segment_size;              /* Reserving max comp seg size for decompressing the last segment */
    bool is_memry_used_from_add_for_updates;    /* memory used for updates from additional */
    bool is_memry_used_from_fs_for_updates;     /* memory used for updates from file storage [possible in update over update] */
} MHSI_CC_PARTITION_MEMORY_INFO;

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
typedef struct MHSI_CC_MEMORY_DIAG_INFO_TAG
{
    uint32_t total_memory_size;                      /* total memory size allocated to MHSI */
    MHSI_CC_PARTITION_MEMORY_INFO partion_info;    /* partition info of MHSI */
} MHSI_CC_MNEMORY_DIAG_INFO;
#endif

typedef struct MHSI_CC_PARTITION_MEMORY_LIST
{
       uint32_t num_partitions;
       MHSI_CC_PARTITION_MEMORY_INFO *partition_mem_info;
} MHSI_CC_FILE_LIST_PARTITIONS;


typedef struct MHSI_CC_DEPENDANT_NOTIFICATIONS_TAG
{
    bool segment_available;
    uint32_t notification_mask;
    uint32_t num_notifications;
} MHSI_CC_DEPENDANT_NOTIFICATIONS;



/*!
 *  \brief - MHSI list to add and remove the nodes
 */
typedef struct MHSI_LIST_INFO_TAG
{
    MHSI_LIST mhsi_file_list;
    char directory_db_storage_filename[MHSI_MAX_FILE_NAME_LENGTH];
    char preferred_language[4];
    uint32_t current_date_time;                 /* EPOCH time when the directory.db is acquired      */
    MHSI_CC_LIST_LOADING_STATUS loading_status; /* file loading status */
    MHSI_CC_LIST_COLLECTION_STATE file_list_collection_state;
    bool keep_databases_decompressed;           /* Database strategey */
    MHSI_CC_FILE_LIST_PARTITIONS  partitions_list; /* list of partitions and their memory details. */
    MHSI_CC_DEPENDANT_NOTIFICATIONS dependent_notifications;
    char db_language_list[MHSI_MAX_LANG_BYTES];
} MHSI_LIST_INFO;


/*!
 *  \brief –  File info structure
 */
typedef struct MHSI_CC_FL_FILE_INFO_TAG
{
    struct MHSI_CC_FL_FILE_INFO_TAG *next;
    uint32_t version;                            /* unique version for the file */
    uint32_t decompressed_size;                  /* decompressed size of the file in bytes */
    uint32_t compressed_size;                    /* compressed file size  in bytes */
#ifdef MODULE_TEST_CODE
    uint32_t actual_decompressed_size;                  /* test decompressed size of the file in bytes */
    uint32_t actual_compressed_size;                    /* tsting compressed file size  in bytes */
#endif
    uint32_t start_date_time;                    /* start date and time of the file */
    uint32_t end_date_time;                      /* end date and time of the file */
    uint32_t model_id;                           /* model id - This is unused as of now.*/
    MHSI_INT_FILE_TYPE file_type;               /* file type */
    uint32_t key_start;                          /* key start value */
    uint32_t key_end;                            /* key end value */
    uint32_t lru_indentification_number;         /* this is used to identify the least recenty used file*/
    int32_t schema_version;                     /* schema version */
    int32_t char_set;                           /* character set */
    char filename[MHSI_MAX_FILE_NAME_LENGTH]; /* file name */
    char lang[4];                                /* Null terminated language of the data in the file */

    MHSI_CC_HANDLE file_handle;                             /* valid file  handle */
    char cmp_storage_filename[MHSI_MAX_FILE_NAME_LENGTH];   /* storage file name */
    MHSI_INT_FILE_SOURCE_TYPE source_type;                  /* Source type */
    MHSI_API_STORAGE_FILE_SYSTEM storage_file_system;       /* Storage section */
    MHSI_API_STORAGE_PARTITION_TYPE storage_partition_type; /* storage partition type. filled by depth decider. */
    MHSI_API_STORAGE_PARTITION_TYPE temp_storage_partition_type; /* temporary storage partition type. filled during updates*/
    uint32_t storage_partition_indx;                        /* Storage partition index. updated only by depth decider. */
    uint32_t temp_storage_partition_indx;                   /* temporary Storage partition index.
                                                               initialised to storage_partition_indx by depth decider.
                                                               updated only during updates.
                                                               for FTC - remains same as storage_partition_indx;
                                                               File loader always collects files here.
                                                               Also delete files only from here.*/
    MHSI_INT_FILE_PRIORITY file_priority;                   /* file priority */
    MHSI_CC_INT_FILE_STATUS file_collection_status;         /* file collection status */
    MHSI_CC_FILE_STRATEGY file_strategy;                    /* file collection strategy */
    MHSI_CC_FILE_COMPARISON file_comparison;                /* File comparison */
    MHSI_CC_QC_FILE_ACCESS_INFO qc_access_info;             /* is the file being used by QC */
    MHSI_CC_FILE_DECOMPRESSION_INFO file_decmp_strategy;    /* is the file always kept decompressed */
} MHSI_CC_FL_FILE_INFO;

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
typedef struct MHSI_CC_DIAG_INFO_TAG
{
    char filename[MHSI_MAX_FILE_NAME_LENGTH]; /* file name */
    uint32_t end_date_time;                      /* end date and time of the file */
    uint32_t decompressed_size;                  /* decompressed size of the file in bytes */
    uint32_t compressed_size;                    /* compressed file size  in bytes */
    MHSI_CC_INT_FILE_STATUS file_collection_status;         /* file collection status */
    MHSI_CC_FILE_STRATEGY file_strategy;                    /* file collection strategy */ 
    MHSI_CC_QC_FILE_ACCESS_INFO qc_access_info;             /* is the file being used by QC */
    MHSI_CC_FILE_DECOMPRESSION_INFO file_decmp_strategy;    /* is the file always kept decompressed */
} MHSI_CC_DIAG_INFO;
#endif

typedef struct MHSI_LIST_COMPARISION_INFO_TAG
{
    uint32_t changed_files_in_updation_list;        /* Number of files modified in updation list */
    uint32_t not_changed_files_in_updation_list;    /* Number of unchange files in updation list */
    uint32_t added_files_in_updation_list;          /* Number of new files in the updation list */
    uint32_t removed_files_in_current_list;         /* Number of files removed in the updation list */
} MHSI_LIST_COMPARISION_INFO;

typedef struct MHSI_CC_UPDATION_HANDLER_TAG
{
    MHSI_LIST_INFO *current_list;                              /* Current List during updates */
    MHSI_LIST_INFO *updation_list;                             /* Updation list having the information
                                                                * about the updated nodes
                                                                */
    MHSI_LIST_INFO *updates_during_updates_list;               /* List having the information
                                                                * about the updated nodes during
                                                                * updates
                                                                */
    MHSI_CC_UPDATION_STATE sequence_index;                    /* Sequences for the Updation to be executed */
    MHSI_CC_UPDATION_STATE partial_update_sub_sequence_index; /* Partial Sequences required for the
                                                               * Partial Updation to be executed
                                                               */
    MHSI_CC_UPDATION_TYPE updation_type;                       /* Type of Updation - Full or Partial */
    MHSI_CC_UPDATION_TYPE updation_type_for_updates_during_updates;
                                                               /* Type of Updation for updates during updates -
                                                                * Full or Partial
                                                                */
    bool is_user_lang_change;                                   /*indicates if this is a user triggered language change*/
    bool replace_current_list;                                 /* If true the updation list can be replaced
                                                                * to the current list and the acquisition
                                                                * can continue from the current list.
                                                                * If false, the files needs to acquired
                                                                * from the Updation list
                                                                */

}MHSI_CC_UPDATION_HANDLER;

typedef struct mhsi_directory_file_info
{
    char file_name [MHSI_MAX_FILE_NAME_LENGTH];
    char storage_filename[MHSI_MAX_FILE_NAME_LENGTH];
    MHSI_CC_HANDLE file_handle;
    uint32_t version;
    MHSI_INT_FILE_SOURCE_TYPE directory_db_source_type;
    MHSI_API_STORAGE_FILE_SYSTEM directory_db_storage_file_system;
    uint32_t    directory_db_storage_partition_indx;
    MHSI_API_STORAGE_PARTITION_TYPE directory_db_storage_partition_type;
    MHSI_CC_INT_FILE_STATUS db_file_collection_status;
} MHSI_DIRECTORY_FILE_INFO;

/*! @} */


/*!
******************************************************************************
##############################################################
#                               extern Variables.                          #
##############################################################
******************************************************************************/
/*! \ingroup
 * @{
 */
extern SYSTEMUTIL_THR_Mutex_t g_mhsi_cc_mem_calc_mutex;

extern MHSI_LIST_INFO f_mhsi_cc_delete_file_list_info;

extern MHSI_LIST_INFO f_mhsi_current_file_list_info;

extern MHSI_LIST_INFO f_mhsi_updates_file_list_info;

extern MHSI_LIST_INFO f_mhsi_updates_during_updates_file_info;

extern MHSI_CC_UPDATION_HANDLER f_mhsi_cc_updates_handler;

/*! @} */


/******************************************************************************
##############################################################
#                               Function prototypes.                          #
##############################################################
******************************************************************************/
/*! \ingroup mhch_cc_updates_handler_functions
 * @{
 */

void MHSI_CC_Collection_Initialise(void);

void MHSI_CC_Collection_Terminate(void);

bool MHSI_CC_Collection_IsCollectionPending(void);

void MHSI_CC_Collection_Reset(void);

MHSI_INT_STATUS MHSI_CC_Collection_StartCollection(void);

MHSI_INT_STATUS MHSI_CC_Collection_StopCollection(void);

MHSI_INT_STATUS MHSI_CC_Collection_HandleFirstTimeCollection(
                                    const MHSI_LIST_INFO *mhsi_list_info);

MHSI_INT_STATUS MHSI_CC_Collection_RetrieveFileDetailsReqdByQC(
                                    const MHSI_CC_GET_FILE*  mhsi_get_file_info,
                                    MHSI_CC_FILE_INFO*       file_info);

MHSI_INT_STATUS MHSI_CC_Collection_DirectoryDBAcquired
                        (const char* directory_db_storage_filename, bool retain_dir_db, bool lang_changed);

void MHSI_CC_Collection_PushFileToFreeList(MHSI_LIST* file_list);

MHSI_INT_STATUS MHSI_CC_Collection_QCAccessStopped(void);

void MHSI_CC_Collection_FileLoaderStateUpdated(void *event_payload);

MHSI_INT_STATUS MHSI_CC_Collection_GetScheduleDepthAvailable(
                                    MHSI_API_SCHEDULE_INFO_TYPE   schedule_info_type,
                                    MHSI_API_SCHEDULE_DEPTH_INFO* schedule_depth_info);

MHSI_INT_STATUS MHSI_CC_IsRequestedFileAvailableForQC(
                                    MHSI_CC_FL_FILE_INFO**  file_to_be_retrieved,
                                    const MHSI_CC_GET_FILE* mhsi_get_file_info,
                                    uint32_t *file_index_no);

MHSI_INT_STATUS MHSI_CC_Collection_HandleReleaseFile(
                                    const char*     file_name_released);

MHSI_INT_STATUS MHSI_CC_Collection_DeleteCollectedFileBasedOnDecompStrategy(MHSI_CC_FL_FILE_INFO*  file_node,
                                                                            bool check_partition,
                                                                            bool add_to_delete_list);

MHSI_INT_STATUS MHSI_CC_Collection_RemoveFileFromList(
                                    MHSI_LIST*            file_list,
                                    MHSI_CC_FL_FILE_INFO* curr_file_info);

void MHSI_CC_UpdateFileStatusToClients(const MHSI_CC_FL_FILE_INFO* file_collection_ptr,
                                       MHSI_CC_FILE_STATUS file_collection_status);

void MHSI_CC_Collection_ScheduleUpdateToListener(
                                             const MHSI_CC_FL_FILE_INFO*    update_node,
                                             MHSI_CC_FILE_STATUS            file_status,
                                             bool                           *is_seg_updt_notified);

MHSI_INT_STATUS MHSI_LockFileAcessMutex(void);

MHSI_INT_STATUS MHSI_UnlockFileAcessMutex(void);

void MHSI_CC_Collection_MM_AddNodeToDeleteFileList(
                                            MHSI_LIST_INFO       *delete_file_list,
                                            const MHSI_CC_FL_FILE_INFO *delete_file_node);

/* functions in mhsi_cc_colection_multimemory.c */
MHSI_INT_STATUS MHSI_CC_Collection_MM_ScheduleRemainingFiles(MHSI_LIST_INFO *file_list);

MHSI_INT_STATUS MHSI_CC_Collection_MM_CheckListAndScheduleFiles(MHSI_LIST_INFO *file_list_info);

MHSI_INT_STATUS MHSI_CC_Collection_MM_GetPartitionAvaliableMemoryInList(
                                                const MHSI_LIST_INFO *file_list,
                                                uint32_t        partition_index,
                                                uint32_t       *available_memory,
                                                uint32_t       *additional_memory_used);

MHSI_INT_STATUS MHSI_CC_Collection_MM_FU_DecideUpdateListLoadingWithFreeMemory(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list);

MHSI_INT_STATUS MHSI_CC_Collection_MM_PU_DecideUpdateListLoadingWithFreeMemory(
                                            const MHSI_LIST_INFO*   current_list,
                                            const MHSI_LIST_INFO*   updation_list);

MHSI_INT_STATUS MHSI_CC_Collection_MM_PU_UpdateUpdatedFilesToCurrentList(
                                                const MHSI_LIST_INFO *current_list,
                                                const MHSI_LIST_INFO *updation_list);

MHSI_INT_STATUS MHSI_CC_Collection_MM_DecompressBasedOnDecompStrategy(MHSI_CC_FL_FILE_INFO* file_collection_ptr);

MHSI_INT_STATUS MHSI_CC_Collection_MM_IsReplaceListRequired(void);

MHSI_INT_STATUS MHSI_CC_Collection_MoveFile(MHSI_CC_FL_FILE_INFO *file_info,
                                            MHSI_CC_PARTITION_MEMORY_INFO *temp_storage_partition,
                                            MHSI_CC_PARTITION_MEMORY_INFO *storage_partition);

void MHSI_CC_Collection_MM_HandlePartitionForcedUnavailable(uint32_t partition_index);

void MHSI_CC_Collection_MM_HandlePartitionAvailable(uint32_t partition_index);

void MHSI_CC_Collection_MM_HandlePartitionUnavailable(uint32_t partition_index);

void MHSI_CC_Collection_MM_PrintListMemoryStatus(const MHSI_LIST_INFO *file_list);

void MHSI_CC_Collection_MM_FileCollectionCallback(
                    const MHSI_LIST_INFO* mhsi_list_info,
                    MHSI_CC_FL_FILE_INFO* file_collection_ptr);

void MHSI_CC_Collection_GetCurrentListPreferredLanguage(char* current_preferred_lang);

void MHSI_CC_Collection_CompareLists(
                                     const MHSI_LIST_INFO *current_list,
                                     const MHSI_LIST_INFO *updation_list,
                                     bool update_lists_based_comparison,
                                     MHSI_LIST_COMPARISION_INFO *comparsion_info);

void MHSI_CC_Collection_PU_UpdateRecalculateMemoryInCurrentList(
                                                const MHSI_LIST_INFO *current_list);

MHSI_INT_STATUS MHSI_CC_Collection_PU_DecideFilesToBeUpdatedToCurrentList(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list,
                                                MHSI_CC_FL_FILE_INFO*   file_collection_ptr);

MHSI_INT_STATUS MHSI_CC_Collection_HandleUpdationSequences(void);

MHSI_INT_STATUS MHSI_CC_Collection_PU_ReplaceUpdatedFilesToCurrentList(
                                                const MHSI_LIST_INFO*   current_list,
                                                const MHSI_LIST_INFO*   updation_list);

MHSI_INT_STATUS MHSI_CC_Collection_StopQCAccessAndChangeLang(void);

MHSI_INT_STATUS MHSI_CC_TriggerFakeUpdate(void);

MHSI_INT_STATUS MHSI_CC_Collection_ChangeSILanguage(void);

bool MHSI_CC_IsLanguageChanged(void);

void MHSI_CC_SetLanguagechangeStatus(bool is_changed);

MHSI_CC_FILE_COMPARISON MHSI_CC_Collection_GetFileChangeInfo(
                                    const MHSI_LIST_INFO* list,
                                    const MHSI_CC_FL_FILE_INFO* file_info,
                                    MHSI_CC_FL_FILE_INFO** matched_file_node);

#if defined(ENABLE_IBSI_SUPPORT) && defined(ENABLE_REF_API_SUPPORT)
void MHSI_QC_HandleDirDBVersionDiff(char* old_file_name);
#ifdef FEATURE_MEDIA_GATEWAY
MHSI_INT_STATUS MHSI_CC_GetCurrentFileListInfo(MHSI_API_CURRENT_FILE_LIST_INFO *list_info,
                                                    uint32_t *number_of_db_infos_copied, unsigned char* pref_language);

MHSI_INT_STATUS MHSI_CC_NotifyDBStatusUpdate(char* box_language);
#endif
#endif
MHSI_INT_STATUS MHSI_CC_ValidateFileData(char *source_file_name, char *destination_file_name, int file_cmp_size, int file_dcomp_size);

MHSI_INT_STATUS MHSI_CC_GetActiveDirectoryName(char* active_dir_name);

#ifdef FEATURE_MHSI_DIAGNOSTICS_INFO
MHSI_INT_STATUS MHSI_CC_Get_Diagnostic_info(MHSI_CC_DIAG_LIST_TYPE type,
                                                            UBYTE *diaginfo_buffer, USHORT buffer_size);

typedef struct MHSI_CC_FILE_FAILURE_INFO_TAG
{
    char filename[MHSI_MAX_FILE_NAME_LENGTH];   /* storage file name */
    MHSI_CC_FILE_COLLECTION_STATUS_REASON reason;
    UBYTE failed_time[30];
}MHSI_CC_FILE_FAILURE_INFO;

typedef struct MHSI_CC_FILE_FAILURE_DIAG_TAG
{
    uint32_t  failure_count;                      /* total memory size allocated to MHSI */
    MHSI_CC_FILE_FAILURE_INFO failed_info[MHSI_MAX_FAILED_INFO];    /* partition info of MHSI */
} MHSI_CC_FILE_FAILURE_DIAG;

void MHSI_CC_Get_Failure_info(MHSI_CC_FILE_FAILURE_DIAG *failure_data);

STATUS MhsiFailureTimetoISO8601(NDS_TIME *nds_time,UBYTE *isotime);

#endif

/*! @} */

#endif /* __INC_MHSI_COLLECTION_AND_UPDATES_HANDLER__ */

