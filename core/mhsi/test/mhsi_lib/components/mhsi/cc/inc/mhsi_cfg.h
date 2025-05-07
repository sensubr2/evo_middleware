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
*  File Name           :mhsi_cfg.h
*  Author              :Sairam G
*  Originated          :19/07/2010
*
*  Description         :Configurations for MHSI Component.
*
******************************************************************************/


#ifndef __INC_MHSI_CFG__
#define __INC_MHSI_CFG__


#ifdef __cplusplus
extern "C" {
#endif

#include "apimhsi.h"


/*! @brief Maximum file path length. excludes the filename */
#define MHSI_MAX_FILE_PATH_LENGTH               (64U)

/*! @brief Maximum number of storage configuration supported */
#define MHSI_MAX_NUM_SCHEDULE_STORAGE_CONFIG    (5U)

/*! @brief Maximum size of key used to get storage params from cfg file */
#define MHSI_CFG_STORAGE_KEY_SIZE               (30U)

/*! @brief Maximum length an application name can have (including null character).
        (MHC_API_MAX_APPLICATION_NAME_LENGTH) */
#define MHSI_MAX_APPLICATION_NAME_LENGTH        (32U)

#define MHSI_CONFIG_FILE        "mhsi.cfg"

/*! MHSI Config File - Related */

#define MHSI_TASK_NAME           ("MHSI_TASK")

#define MHSI_SEARCH_TASK_NAME    ("MHSI_SEARCH_TASK")

/*!
 * Memory section name inside MHSI config file
 */
#define MEMORY_POOL_SECTION_NAME ("MEMORY_CONFIGURATION")

#define MEMORY_POOL_NAME         ("POOL_NAME")

#define MEMORY_POOL_SIZE         ("POOL_SIZE")

#define MHSI_MEMORY_SIZE         ("MHSI_MEMORY_SIZE")

/*!
 * Thread section name inside MHSI config file
 */
#define THREAD_SECTION_NAME      ("SYSTEMUTIL_THREAD")


/*!
 * Maximum occurrences inside MHSI config file
 */
#define MAX_OCCURRENCES_CONFIG          ("MAX_OCCURRENCES_CONFIG")

#define MAX_PRICE_INFO_OCCURRENCES      ("MAX_PRICE_INFO_OCCURRENCES")

#define MAX_AUDIO_OCCURRENCES           ("MAX_AUDIO_OCCURRENCES")

#define MAX_SUBTITLE_OCCURRENCES        ("MAX_SUBTITLE_OCCURRENCES")

#define MAX_PARENTAL_RATING_OCCURRENCES ("MAX_PARENTAL_RATING_OCCURRENCES")

#define MAX_GROUP_OCCURRENCES           ("MAX_GROUP_OCCURRENCES")

#define MAX_EVENT_TITLE_OCCURRENCES     ("MAX_EVENT_TITLE_OCCURRENCES")

#define MAX_EVENT_SYNOPSIS_OCCURRENCES  ("MAX_EVENT_SYNOPSIS_OCCURRENCES")

#define MAX_NUM_SERVICES_SUPPORTED      ("MAX_NUM_SERVICES_SUPPORTED")

/*!
 * Database Configuration name inside MHSI config file
 */
#define SCHEDULE_DEPTH_CONFIG    ("SCHEDULE_DEPTH_CONFIG")

#define MAX_EVENT_DB_HOURS       ("MAX_EVENT_DB_HOURS")

#define MAX_EXT_EVENT_DB_HOURS   ("MAX_EXT_EVENT_DB_HOURS")


#define MIN_EVENT_DB_HOURS       ("MIN_EVENT_DB_HOURS")

#define MIN_EXT_EVENT_DB_HOURS   ("MIN_EXT_EVENT_DB_HOURS")


#define ENABLE_GROUP_DB      ("ENABLE_GROUP_DB")

#define BINXML_SCHEMA_DYNAMIC    ("DYNAMIC_BINXML_SCHEMA")

#define MHSI_INTERMEDIATE_SERV_DB ("MHSI_INTERMEDIATE_SERV_DB")

/*!
 * Search Configuration
 */
#define SEARCH_CONFIGURATION     ("SEARCH_CONFIG")
/* Search memory for temp db configured from cfg file */
#define SEARCH_TEMP_DB_SIZE       ("SEARCH_TEMP_DB_SIZE")

/*!
 * Source Type
 */
#define SOURCE_CONFIG            ("SOURCE_CONFIG")

#define MHSI_SOURCE_TYPE         ("MHSI_SOURCE_TYPE")

/*!
 * Storage config
 */
#define SCHEDULE_STORAGE_INFO           ("SCHEDULE_STORAGE_INFO")

#define NUMBER_OF_SCHEDULE_STORAGE_INFO ("NUMBER_OF_SCHEDULE_STORAGE_INFO")

#define MHSI_STORAGE_PATH               ("MHSI_STORAGE_PATH")

#define MHSI_STORAGE_PARTITION_TYPE     ("MHSI_STORAGE_PARTITION_TYPE")

#define MHSI_STORAGE_FILE_SYSTEM        ("MHSI_STORAGE_FILE_SYSTEM")

#define MHSI_STORAGE_SIZE               ("MHSI_STORAGE_SIZE")

#define MHSI_STORAGE_MAX_NUM_SEG        ("MHSI_STORAGE_MAX_NUM_SEG")

/*!
 * DB config
 */
#define DB_COLUMN_CONFIGURATION           ("DB_COLUMN_CONFIGURATION")

#define SERVICE_DB                        ("SERVICE_DB")

/*!
* Customer config
*/
#define MHSI_MEMORY_CONFIG        ("MHSI_MEMORY_CONFIG")

#define MHSI_RICH_IN_MEMORY         ("MHSI_RICH_IN_MEMORY")

/*!
 * MHC Congiguration
 */
#define MHC_CONFIG               ("MHC_CONFIGURATION")

#define MHSI_APPLICATION_PID     ("MHC_APPLICATION_PID")

#define MHSI_APPLICATION_ID      ("MHC_APPLICATION_ID")

#define MHSI_APPLICATION_NAME    ("MHC_APPLICATION_NAME")

#define MHSI_VALID_APP_PID       ("MHC_VALID_APP_PID")

#define MHC_APP_CONTAINER_ACQUISITION_TIMEOUT   ("MHC_APP_CONTAINER_ACQUISITION_TIMEOUT")


/*!
 * Depthdecider Configuration
 */
#define MHSI_MAX_FILE_CONFIG       ("MHSI_MAX_FILE_CONFIG")

#define MHSI_GET_MAX_FILE_CONFIG   ("MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED")


/*!
 * Max File Configuration
 */
#define MHSI_DD_CONFIG           ("MHSI_DD_CONFIG")

#define MHSI_KEEP_FILES_DECOMPRESSED   ("KEEP_FILES_DECOMPRESSED")

/*!
 * Immediate Retrial Flag
 */
#define MHSI_CONFIG_GET_IMMEDIATE_RETRIAL ("MHSI_IMMEDIATE_RETRIAL_FLAG")

/*!
 * BFS Partition Type
 */
#define MHSI_STORAGE_PARTITION_TYPE_CONFIG ("MHSI_STORAGE_PARTITION_TYPE_CONFIG")

#define MHSI_STORAGE_PARTITION_CONFIG ("MHSI_STORAGE_PARTITION_CONFIG")



#define SCHEDULE_NOTIFICATION_DEPENDENCIES  ("SCHEDULE_NOTIFICATION_DEPENDENCIES")

#define NUM_DEPENDENCIES                    ("NUM_DEPENDENCIES")

#define NOTIFICATION_TYPE_KEY             ("NOTIFICATION_TYPE")

#define NOTIFICATION_DEPENDENCY_KEY         ("NOTIFICATION_DEPENDENCY")

#define MHSI_CFG_MAX_NUM_DEPENDENCY_NOTIFICATIONS   (1U)

/*!
 *  \brief  This enumerates the various service fields supported by MHSI
 */
typedef uint32_t MHSI_CONFIG_SERVICE_DB_FIELD;

#define MHSI_CONFIG_SERVICE_DB_FIELD_S_HANDLE       (0X00000001U)
#define MHSI_CONFIG_SERVICE_DB_FIELD_SERVICE_ID     (0X00000002U)
#define MHSI_CONFIG_SERVICE_DB_FIELD_TS_ID          (0X00000004U)
#define MHSI_CONFIG_SERVICE_DB_FIELD_NETWORK_ID     (0X00000008U)
#define MHSI_CONFIG_SERVICE_DB_FIELD_BINXML_FRAG    (0X00000010U)
#define MHSI_CONFIG_SERVICE_DB_FIELD_KEY            (0X00000020U)

#define MHSI_CONFIG_SERVICE_GROUP_DB_FIELD_BINXML_FRAG (0x00000400U)

/*!
 * Indexes of ram and disk paths
 */
#define MHSI_CFG_STORAGE_INFO_INDX_RAM   (0U)
#define MHSI_CFG_STORAGE_INFO_INDX_HDD   (1U)
#define MHSI_CFG_STORAGE_INFO_INDX_INVALID (0xFFFFFFFFU)
/*!
 * MHSI Config Params to retrieve
 */
typedef enum MHSI_CONFIG_TAG
{
    MHSI_CONFIG_START                                   = 0x00000000,

    MHSI_CONFIG_GET_FILES_TO_BE_ACQUIRED                = 0x00000001,
    MHSI_CONFIG_GET_CONFIG_DB_HOURS                     = 0x00000002,
    MHSI_CONFIG_GET_SOURCE_TO_BE_USED                   = 0x00000003,
    MHSI_CONFIG_GET_MAX_SEARCH_RESULTS                  = 0x00000004,
    MHSI_CONFIG_GET_MHSI_APPLICATION_PID                = 0x00000005,
    MHSI_CONFIG_GET_MHSI_APPLICATION_ID                 = 0x00000006,
    MHSI_CONFIG_GET_KEEP_ALWAYS_DECOMPRESSED            = 0x00000007,
    MHSI_CONFIG_GET_MAX_FILES_TO_BE_ACQUIRED            = 0x00000008,
    MHSI_CONFIG_GET_MAX_OCCURRENCE_INFO                 = 0x00000009,
    MHSI_CONFIG_GET_IMMEDIATE_RETRIAL_ACQUISITION_FLAG  = 0x0000000A,
    MHSI_CONFIG_GET_BINXML_SCHEMA_DYNAMIC               = 0x0000000B,
    MHSI_CONFIG_GET_STORAGE_PARTITION_TYPE		        = 0x0000000C,
    MHSI_CONFIG_GET_STORAGE_DETAILS                     = 0x0000000D,  /* Added */
    MHSI_CONFIG_GET_MHSI_APPLICATION_NAME               = 0x0000000E,
    MHSI_CONFIG_GET_MHSI_MAX_SERVICES                   = 0x0000000F,

    MHSI_CONFIG_END                                     = 0xFFFFFFFF
}MHSI_CONFIG;


/*!
    Priority between Grp and ExtEvt will be decided tomo????????????????
 */

/*!
 *  \brief –  Maximum occurance information Structure
 */
typedef struct MHSI_CFG_MAX_OCCURRENCE_INFO_TAG
{
    uint32_t max_price_occurrence;          /*!< maximum price occurrences */
    uint32_t max_audio_occurrence;          /*!< maximum audio occurrences */
    uint32_t max_subtitle_occurrence;       /*!< maximum subtitle occurrences */
    uint32_t max_par_rating_occurrence;     /*!< maximum parental rating occurrences */
    uint32_t max_group_occurrence;          /*!< maximum group occurrences */
    uint32_t max_title_occurrence;          /*!< maximum title occurrences */
    uint32_t max_synopsis_occurrence;       /*!< maximum synopsis occurrences */
}MHSI_CFG_MAX_OCCURRENCE_INFO;


typedef struct MHSI_CONFIG_DB_HOURS_TAG
{
    /* Max Configuration */
    uint32_t max_event_db_hours;
    uint32_t max_ext_evt_db_hours;
    /* Min Configuration */
    uint32_t min_event_db_hours;
    uint32_t min_ext_evt_db_hours;

	bool enable_group_db;
}MHSI_CONFIG_DB_HOURS;

/* Structure to hold single schedule storage configuration info */
typedef struct MHSI_CONFIG_STORAGE_INFO_TAG
{
    MHSI_API_STORAGE_PARTITION_TYPE partition_type; /* This tells the data storage partition_type */
    MHSI_API_STORAGE_FILE_SYSTEM file_system;       /* This says the storage file system */
    uint32_t size;                                  /* Size In KB */
    uint8_t  path[MHSI_MAX_FILE_PATH_LENGTH];       /* The storage path */
    uint32_t max_num_segments;                      /* The maximum number of segments that can be stored
                                                       in this storage path.*/
}MHSI_CONFIG_STORAGE_INFO;

/* Structure to hold all schedule storage configuration info */
typedef struct MHSI_CONFIG_STORAGE_TAG
{
    uint32_t num_info;
    MHSI_CONFIG_STORAGE_INFO info[MHSI_MAX_NUM_SCHEDULE_STORAGE_CONFIG];

}MHSI_CONFIG_STORAGE;

/* Structure to hold info that overrides existing read from the cfg file */
typedef struct MHSI_CONFIG_OVERRIDE_TAG
{
    MHSI_API_CONFIG_PARAM_TYPE   type;
    union
    {
        uint32_t pid;
        uint32_t max_schedule_depth_hours;
        MHSI_API_CONFIG_SCHEDULE_ACQUISITION_INFO *schedule_info;
    }info;

}MHSI_CONFIG_OVERRIDE;

typedef struct MHSI_CFG_DEPENDENCY_NOTIFICATIONS_TAG
{
    uint32_t notification_type;
    uint32_t dependency;
} MHSI_CFG_DEPENDENCY_NOTIFICATIONS;

/* This is used to get all the config info */
typedef struct MHSI_CFG_ALL_INFO_TAG
{
    /* File Storage info */
    MHSI_CONFIG_STORAGE storage;
    /* MHSI DB Configuration */
    MHSI_CONFIG_DB_HOURS config_db_hours;
    /* Maximum occurrences information */
    MHSI_CFG_MAX_OCCURRENCE_INFO  max_occ_info;
    /* Default Files to be acquired. read from cfg */
    MHSI_INT_FILE_TYPE default_files_to_be_acquired;
    /* Files to be acquired. Decided when depth is configured */
    MHSI_INT_FILE_TYPE files_to_be_acquired;
    /* Source to be used */
    MHSI_INT_FILE_SOURCE_TYPE source_type;
    /* Max Search Temp Db Size */
    uint32_t search_temp_db_size;
    /* MHSI Application PID */
    uint32_t application_pid;
    /* MHSI Application ID */
    uint32_t application_id;
    uint32_t max_files_to_be_acquired_at_a_time;
    /*BFS partition type to be used by MHSI*/
     uint32_t storage_partition_type;
    /* Keep Files Decompressed */
    bool keep_always_decompressed;
    /* Immediate Retrial Flag */
    bool immediate_retrial;
    /* Is Binxml schema dynamic*/
    bool binxml_schema_dynamic;
    /* Intermediate service database support for Relative Search */
    bool use_intermediate_serv_db;
    /* Rich in memory flag */
    bool is_multiple_memory;
    /* Service DB columns */
    uint32_t service_db_columns;
    /* Application Name */
    uint8_t application_name[MHSI_MAX_APPLICATION_NAME_LENGTH];
    /* number of dependency notifications */
    uint32_t num_dependency_notifications;
    /* Dependency notifications */
    MHSI_CFG_DEPENDENCY_NOTIFICATIONS dependency_notifications[MHSI_CFG_MAX_NUM_DEPENDENCY_NOTIFICATIONS];
    /* Maximum services supported */
    uint32_t max_services;
    /* Timeout value in seconds for application container acquisition by MHC */
    uint32_t app_container_acq_timeout;
}MHSI_CFG_ALL_INFO;

/* This is used to get any the config info required */
typedef union MHSI_CFG_INFO_TAG
{
    /* File Storage info */
    MHSI_CONFIG_STORAGE storage;
    /* MHSI DB Configuration */
    MHSI_CONFIG_DB_HOURS config_db_hours;
    /* Files to be acquired */
    MHSI_INT_FILE_TYPE files_to_be_acquired;
    /* Source to be used */
    MHSI_INT_FILE_SOURCE_TYPE source_type;
    /* Max Search Temp Db Size */
    uint32_t search_temp_db_size;
    /* MHSI Application PID */
    uint32_t application_pid;
    /* MHSI Application ID */
    uint32_t application_id;
    uint32_t max_files_to_be_acquired_at_a_time;
    /* Maximum occurrence information */
    MHSI_CFG_MAX_OCCURRENCE_INFO  max_occ_info;
    /* Keep Files Decompressed */
    bool keep_always_decompressed;
    /* Immediate Retrial Flag */
    bool immediate_retrial;
    /* Is Binxml schema dynamic*/
    bool binxml_schema_dynamic;
    /*BFS partition type to be used by MHSI*/
     uint32_t storage_partition_type;
    /* Application Name */
    uint8_t application_name[MHSI_MAX_APPLICATION_NAME_LENGTH];

}MHSI_CFG_INFO;


MHSI_INT_STATUS MHSI_CFG_ReadConfigValues(void);

void MHSI_CFG_AssignConfigValues(const MHSI_CFG_ALL_INFO *mhsi_cfg_params);

void MHSI_CFG_RetrieveInfo(
                           MHSI_CONFIG config_to_retrieve,
                           MHSI_CFG_INFO* information);

void MHSI_CFG_RetrieveAllInfo(MHSI_CFG_ALL_INFO** information);

void MHSI_CFG_RetrieveOccurrenceInfo(MHSI_CFG_MAX_OCCURRENCE_INFO  *max_occ_info);

bool MHSI_CFG_RetrieveIntermediateServDBInfo( void );

void MHSI_CFG_RetrieveIntermediateServDBPathInfo(char *path);

MHSI_INT_STATUS MHSI_CFG_OverrideConfigInfo(const MHSI_API_ACQUISITION_CONFIG *override);

MHSI_INT_STATUS MHSI_CFG_RetrieveScheduleStorageInfo(
                                                     uint32_t indx,
                                                     MHSI_CONFIG_STORAGE_INFO *storage_info);

#ifdef __cplusplus
}
#endif

#endif /* __INC_MHSI_CFG__ */

