/*****************************************************************************
*  Copyright (c) 2010       : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :Configuration
*  File Name           :pvr_cfg.h
*  Author              :
*  Originated          :
*
*  Description         :Configurations for PPVR Component.
*
******************************************************************************/
#ifndef _PVR_CFG_CFG_
#define _PVR_CFG_CFG_

#include "dp_query.h"


#define DBP_FILE_NAME_LENGTH            (64)
#define MAX_STORAGE_OPTION_LEN          (8)

#define MIGRATION_FLAG_LENGTH           (8)
#define PVR_CONFIG_FILE                 "db_pvr.cfg"

#define PVR_DB_GENERAL                  "PVR_GENERAL"
#define PVR_DB_SCHEMA_VERSION           "SCHEMA_VERSION"
#define PVR_DB_TOTAL_ALLOWED_DB_SIZE    "TOTAL_ALLOWED_DB_SIZE"
#define PVR_DB_FILE_NAME                "PVR_DB_FILE_NAME"
#define PVR_DB_READ_HANDLE_SIZE         "PVR_DB_READ_HANDLE_SIZE"
#define FORCEFUL_DB_MIGRATION           "FORCEFUL_DB_MIGRATION"

#define PVR_MEM_CONFIG                  "PVR_MEM_CONFIG"
#define PVR_MEM_POOL_NAME               "PVR_MEM_POOL_NAME"
#define PVR_MEM_POOL_SIZE               "PVR_MEM_POOL_SIZE"

#define PVR_DB_SETTINGS                 "PVR_DB_SETTINGS"
#define PVR_DB_STORAGE_FORMAT           "PVR_DB_STORAGE_FORMAT"
#define PVR_DB_PARTITION_SIZE           "PVR_DB_PARTITION_SIZE"

#define PVR_DB_PLANNER_INDEXING         "PVR_DB_PLANNER_TABLE_INDEXING"
#define PVR_DB_TRANSCODE_INDEXING       "PVR_DB_TRANSCODE_TABLE_INDEXING"
#define SIGNUP_DB_SIGNUP_INDEXING       "SIGNUP_DB_SIGNUP_TABLE_INDEXING"

#define SIGNUP_DB_GENERAL               "SIGNUP_DB_GENERAL"
#define SIGNUP_DB_SCHEMA_VERSION        "SIGNUP_DB_SCHEMA_VERSION"
#define SIGNUP_DB_TOTAL_ALLOWED_DB_SIZE "SIGNUP_DB_TOTAL_ALLOWED_DB_SIZE"
#define SIGNUP_DB_FILE_NAME             "SIGNUP_DB_FILE_NAME"
#define SIGNUP_DB_READ_HANDLE_SIZE      "SIGNUP_DB_READ_HANDLE_SIZE"

#define SIGNUP_DB_SETTINGS              "SIGNUP_DB_SETTINGS"
#define SIGNUP_DB_STORAGE_FORMAT        "SIGNUP_DB_STORAGE_FORMAT"
#define SIGNUP_DB_PARTITION_SIZE        "SIGNUP_DB_PARTITION_SIZE"


#define CDVR_CACHE_SETTINGS             "CDVR_CACHE_SETTINGS"
#define CDVR_CACHE_REQUEST_ITEM_LIMIT   "CDVR_CACHE_REQUEST_ITEM_LIMIT"
#define CDVR_CACHE_MAX_TOTAL_RESULTS    "CDVR_CACHE_MAX_TOTAL_RESULTS"
#define CDVR_CACHE_RETRY_TIMEOUT        "CDVR_CACHE_RETRY_TIMEOUT"
#define CDVR_CACHE_MAX_NUM_RETRIES      "CDVR_CACHE_MAX_NUM_RETRIES"

#define MAX_DP_DB_INDEXES               (20)
#define MAX_STR_LEN                     (64)
#define MAX_NUM_PG_RATINGS              (5)
#define MAX_NUM_AUDIO_FORMATS           (10)
#define MAX_NUM_VIDEO_FORMATS           (5)
#define MAX_NUM_CHANNEL_TYPES           (30)

/* Override in CORE_CONFIGURATION_DEFINES if num genre required more than 20 */
#ifndef DP_CONFIG_MAX_NUM_GENRE
#define MAX_NUM_GENRE                   (20)
#else /* !DP_CONFIG_MAX_NUM_GENRE */
#define MAX_NUM_GENRE                   (DP_CONFIG_MAX_NUM_GENRE)
#endif /* DP_CONFIG_MAX_NUM_GENRE */

/* Override in CORE_CONFIGURATION_DEFINES if num subgenre required more than 20 */
#ifndef DP_CONFIG_MAX_NUM_SUB_GENRE
#define MAX_NUM_SUB_GENRE               (20)
#else /* !DP_CONFIG_MAX_NUM_SUB_GENRE */
#define MAX_NUM_SUB_GENRE               (DP_CONFIG_MAX_NUM_SUB_GENRE)
#endif /* DP_CONFIG_MAX_NUM_SUB_GENRE */

#define CFG_VALUE                          "VALUE"
#define CFG_NAME                           "NAME"
#define PARENTAL_RATING                    "PARENTAL_RATING"
#define AUDIO_FORMAT                       "AUDIO_FORMAT"
#define VIDEO_FORMAT                       "VIDEO_FORMAT"
#define CHANNEL_TYPE                       "CHANNEL_TYPE"
#define GENRE                              "GENRE"
#define SUBGENRE                           "SUBGENRE"
#define MAX_NUM_OF_PG_VALUES               "MAX_NUM_OF_PG_VALUES"
#define MAX_NUM_OF_AUDIO_FORMAT_VALUES     "MAX_NUM_OF_AUDIO_FORMAT_VALUES"
#define MAX_NUM_OF_VIDEO_FORMAT_VALUES     "MAX_NUM_OF_VIDEO_FORMAT_VALUES"
#define MAX_NUM_OF_CHANNEL_TYPE_VALUES     "MAX_NUM_OF_CHANNEL_TYPE_VALUES"
#define MAX_NUM_OF_GENRE_VALUES            "MAX_NUM_OF_GENRE_VALUES"
#define MAX_NUM_OF_SUBGENRE                "MAX_NUM_OF_SUBGENRE"
#define INDEX_COUNT                        "NUM_OF_INDEXES"
#define INDEX_PREFIX                       "INDEX"

#define MAX_NUM_CONTENT_ADVISORY           (4)
#define CONTENT_ADVISORY                   "CONTENT_ADVISORY"
#define MAX_NUM_OF_CONTENT_ADVISORY_VALUES "MAX_NUM_OF_CONTENT_ADVISORY_VALUES"

#define DBP_SERIES_EPISODE_DELIMITER_LENGTH      (8)
#define DBP_SERIES_PREFIX1_EPISODE_DELIMITER    "SERIES_PREFIX1_EPISODE_DELIMITER"
#define DBP_SERIES_PREFIX2_EPISODE_DELIMITER    "SERIES_PREFIX2_EPISODE_DELIMITER"

typedef struct _ref_lib_settings_
{
    UBYTE name[MAX_STR_LEN];
    ULONG value;
}REF_LIB_CFG_SETTINGS;

typedef struct _ref_lib_configurations_
{
    REF_LIB_CFG_SETTINGS par_rat[MAX_NUM_PG_RATINGS];
    REF_LIB_CFG_SETTINGS audio_format[MAX_NUM_AUDIO_FORMATS];
    REF_LIB_CFG_SETTINGS video_format[MAX_NUM_VIDEO_FORMATS];
    REF_LIB_CFG_SETTINGS channel_types[MAX_NUM_CHANNEL_TYPES];
    REF_LIB_CFG_SETTINGS genre_values[MAX_NUM_GENRE];
    REF_LIB_CFG_SETTINGS sub_genre_values[MAX_NUM_GENRE][MAX_NUM_SUB_GENRE];
    REF_LIB_CFG_SETTINGS content_advisory[MAX_NUM_CONTENT_ADVISORY];
    ULONG max_num_pg_ratings;
    ULONG max_num_audio_formats;
    ULONG max_num_video_formats;
    ULONG max_num_channel_types;
    ULONG max_num_genre_settings;
    ULONG max_num_sub_genre_settings[MAX_NUM_GENRE];
    ULONG max_num_content_advisory;
}REF_LIB_CONFIGURATIONS;

typedef enum _ref_lib_cfg_type_
{
    REF_LIB_CFG_PARENTAL_RATING,
    REF_LIB_CFG_AUDIO_FORMAT,
    REF_LIB_CFG_VIDEO_FORMAT,
    REF_LIB_CFG_CHANNEL_TYPE,
    REF_LIB_CFG_CONTENT_ADVISORY,
    REF_LIB_CFG_LAST_VALUE
}REF_LIB_CFG_TYPE;

extern REF_LIB_CONFIGURATIONS g_ref_lib_configurations;

typedef struct _indexing_cfg_
{
    USHORT value;            /*The column index of one of planner,signup
                              or transcode tables. Valid values are
                              EMD_PLANNER_PROP or EMD_SIGNUP_PROP
                              or EMD_TRANSCODE_PROP as defined in
                              dp_db_planner.h*/
    DBP_DB_TYPE db_type;    /*when 'value' is set incorrectly,
                              this is set to 'PVRDB_DB_TYPE_MAX'*/
}INDEXING_CFG;

/* Structure which defines all PPVR configurations */
typedef struct _pvr_configurations_
{
    ULONG   schema_version;     /* Identifies the PVR schema to be used */
    UBYTE   db_file_name[DBP_FILE_NAME_LENGTH];     /* PVR file name length */
    UBYTE   storage_format[MAX_STORAGE_OPTION_LEN];
    ULONG   partition_size;
    /* identifies number of read handles */
    ULONG   number_of_read_handles;
    USHORT  number_of_indexes;
    INDEXING_CFG indexes[MAX_DP_DB_INDEXES];
    USHORT  series_prefix1_episode_delimiter;
    UBYTE   series_prefix2_episode_delimiter[DBP_SERIES_EPISODE_DELIMITER_LENGTH]; 
} PVR_CONFIGURATIONS;

typedef struct _db_migration_config
{
    UBYTE   forceful_db_migration[MIGRATION_FLAG_LENGTH];     /* true or false flag from cfg file for forceful db migration */
} DB_MIGRATION_CONFIG;


extern PVR_CONFIGURATIONS g_pvr_configurations;
extern PVR_CONFIGURATIONS g_signup_configurations;
extern DB_MIGRATION_CONFIG g_db_migration_config;


#endif /* _PVR_CFG_CFG_ */

