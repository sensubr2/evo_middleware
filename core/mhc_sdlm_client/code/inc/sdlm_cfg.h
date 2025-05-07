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
*  Project Name        :MHC SDLM Client
*  Task/Module Name    :MHC SDLm Client Configurations
*  File Name           :sdlm_cfg.h
*  Author              :Shiv K
*  Originated          :21/08/2016
*
*  Description         :Configurations for MHC SDLM Client Component.
*
******************************************************************************/

#ifndef __INC_SDLM_CFG__
#define __INC_SDLM_CFG__

#ifdef __cplusplus
extern "C" {
#endif



/*! @brief Maximum file path length. excludes the filename */
#define SDLM_MAX_FILE_PATH_LENGTH               (64U)

/*! @brief Maximum length of Application Table name */
#define SDLM_MAX_APPLICATION_TABLE_NAME_LENGTH               (32U)

/*! @brief Maximum length an application name can have (including null character).
        (MHC_API_MAX_APPLICATION_NAME_LENGTH) */
#define SDLM_MAX_APPLICATION_NAME_LENGTH        (32U)

/*! @brief Maximum length of Package Id : 8byte + 1 null */
#define SDLM_MAX_PACKAGE_ID_LENGTH                (9U)
/*! @brief Maximum length of Package Version */
#define SDLM_MAX_PACKAGE_VESRION_LENGTH           (16U)
/*! @brief Maximum length of Package URL */
#define SDLM_MAX_PACKAGE_URL_LENGTH               (256U)
/*! @brief Maximum length of Image name */
#define SDLM_MAX_IMAGE_NAME_LENGTH                  (32U)

/* Max number of factory packages supported*/
#define SDLM_MAX_FLASH_FACTORY_PACKAGES          (5)

#define SDLM_CONFIG_FILE        "sdlm.cfg"

/*! SDLM Config File - Related */

#define SDLM_TASK_NAME           ("SDLM_TASK")

/*!
 * Memory section name inside SDLM config file
 */
#define MEMORY_POOL_SECTION_NAME ("MEMORY_CONFIGURATION")

#define MEMORY_POOL_NAME         ("POOL_NAME")

#define MEMORY_POOL_SIZE         ("POOL_SIZE")

#define SDLM_MEMORY_SIZE         ("SDLM_MEMORY_SIZE")

/*!
 * Thread section name inside SDLM config file
 */
#define THREAD_SECTION_NAME      ("SYSTEMUTIL_THREAD")


/*!
 * Maximum occurrences inside SDLM config file
 */
#define MAX_OCCURRENCES_CONFIG          ("MAX_OCCURRENCES_CONFIG")

/*!
 * SDLM configuration
 */
#define SDLM_CONFIGURATION              ("SDLM_CONFIGURATION")

#define SDLM_STORAGE_PATH               ("SDLM_STORAGE_PATH")

#define SDLM_APP_TABLE_NAME             ("SDLM_APPLICATION_TABLE_NAME")

#define SDLM_ENABLE_CLOUD_SYNC          ("SDLM_ENABLE_CLOUD_SYNC")

#define SDLM_FLASH_PACKAGE_PATH         ("SDLM_FLASH_PACKAGE_PATH")



/*!
 * MHC Congiguration
 */
#define MHC_CONFIG               ("MHC_CONFIGURATION")

#define SDLM_APPLICATION_PID     ("MHC_APPLICATION_PID")

#define SDLM_APPLICATION_ID      ("MHC_APPLICATION_ID")

#define SDLM_APPLICATION_NAME    ("MHC_APPLICATION_NAME")

#define SDLM_VALID_APP_PID       ("MHC_VALID_APP_PID")

#define MHC_APP_CONTAINER_ACQUISITION_TIMEOUT   ("MHC_APP_CONTAINER_ACQUISITION_TIMEOUT")

#define SDLM_MODULE_BLOCK_SIZE   ("MHC_MODULE_BLOCK_SIZE")


/*!
 * SDLM IP Download Configuration
 */
#define SDLM_IP_DOWNLOAD_CONFIGURATION ("SDLM_IP_DOWNLOAD_CONFIGURATION")

#define SDLM_ENABLE_IP_DOWNLOAD        ("SDLM_ENABLE_IP_DOWNLOAD")

#define SDLM_IP_PACKAGE_ID             ("SDLM_IP_PACKAGE_ID")

#define SDLM_IP_PACKAGE_VERSION        ("SDLM_IP_PACKAGE_VERSION")

#define SDLM_IP_PACKAGE_URL            ("SDLM_IP_PACKAGE_URL")


/*!
 * SDLM_IMAGE_DETAILS
 */
#define SDLM_IMAGE_DETAILS          ("SDLM_IMAGE_DETAILS")
#define SDLM_MAIN_IMAGE_NAME        ("MAIN_IMAGE_NAME")
#define SDLM_BL2_IMAGE_NAME         ("BL2_IMAGE_NAME")
#define SDLM_BL2CFG_IMAGE_NAME      ("BL2CFG_IMAGE_NAME")
#define SDLM_BL3_IMAGE_NAME         ("BL3_IMAGE_NAME")

#define MAIN_IMAGE_DEFAULT          "MAIN"
#define BL2_IMAGE_DEFAULT           "Loader"
#define BL2CFG_IMAGE_DEFAULT        "LoaderConfig"
#define BL3_IMAGE_DEFAULT           "Loader3"

/*!
 * Default values
 */
#define DEFAULT_FLASH_PACKAGE_PATH  "/OTT/Download/"

/*!
 * SDLM Factory packages configuration
 */
#define SDLM_FACTORY_FLASH_PACKAGES   ("SDLM_FACTORY_FLASH_PACKAGES")
#define SDLM_NUMBER_OF_FACTORY_PACKAGES ("SDLM_NUMBER_OF_FACTORY_PACKAGES")
#define SDLM_FLASH_PACKAGE ("SDLM_FLASH_PACKAGE")

/*!
 * SDLM Config Params to retrieve
 */
typedef enum SDLM_CONFIG_TAG
{
    SDLM_CONFIG_START                                   = 0x00000000,
    SDLM_CONFIG_GET_SDLM_APPLICATION_PID                = 0x00000001,
    SDLM_CONFIG_GET_SDLM_APPLICATION_ID                 = 0x00000002,
    SDLM_CONFIG_GET_SDLM_APPLICATION_NAME               = 0x00000003,
    SDLM_CONFIG_GET_APPLICATION_TABLE_NAME              = 0x00000004,
    SDLM_CONFIG_GET_STORAGE_PATH                        = 0x00000005,
    SDLM_CONFIG_GET_SDLM_BLOCK_SIZE                     = 0x00000006,
    SDLM_CONFIG_GET_SDLM_ENABLE_CLOUD_SYNC              = 0x00000007,
    SDLM_CONFIG_END                                     = 0xFFFFFFFF
}SDLM_CONFIG;


/* This is used to get all the config info */
typedef struct SDLM_CFG_ALL_INFO_TAG
{
    /* SDLM Application PID */
    uint32_t application_pid;
    /* SDLM Application ID */
    uint32_t application_id;
    /*BFS partition type to be used by SDLM*/
    /* Application Name */
    uint8_t application_name[SDLM_MAX_APPLICATION_NAME_LENGTH];
    /* Timeout value in seconds for application container acquisition by MHC */
    uint32_t app_container_acq_timeout;
    /* The storage path */
    uint8_t  storage_path[SDLM_MAX_FILE_PATH_LENGTH];
    /* Application Info Table Name */
    uint8_t  app_table_name[SDLM_MAX_APPLICATION_TABLE_NAME_LENGTH];
    uint16_t app_block_size;
    /* sdlm_cloudsynnc_flag decide whether sdlm sync with cloud is enabled or not */
    bool  sdlm_cloudsync_flag;
    /* sdlm_pkg_download_path points to the download path of the packages. */
    uint8_t sdlm_flash_package_path[SDLM_MAX_FILE_PATH_LENGTH];
}SDLM_CFG_ALL_INFO;

/* This is used to get any the config info required */
typedef union SDLM_CFG_INFO_TAG
{
    /* SDLM Application PID */
    uint32_t application_pid;
    /* SDLM Application ID */
    uint32_t application_id;
    uint32_t max_files_to_be_acquired_at_a_time;
     uint32_t storage_partition_type;
    /* Application Name */
    uint8_t application_name[SDLM_MAX_APPLICATION_NAME_LENGTH];
    /* The storage path */
    uint8_t  storage_path[SDLM_MAX_FILE_PATH_LENGTH];
    /* Application Info Table Name */
    uint8_t  app_table_name[SDLM_MAX_APPLICATION_TABLE_NAME_LENGTH];
    uint16_t app_block_size;
    /* sdlm_cloudsynnc_flag decide whether sdlm sync with cloud is enabled or not */
    bool  sdlm_cloudsync_flag;
}SDLM_CFG_INFO;

/* This is used to get IP download config info */
typedef struct SDLM_IP_DOWNLOAD_CFG_TAG
{
    /* Enable/Disable IP download from cfg */
    bool enable_ip_download;
    /* cmaf Package Id to download using IP */
    uint8_t  package_id[SDLM_MAX_PACKAGE_ID_LENGTH];
    /* cmaf Package Version */
    uint8_t  package_version[SDLM_MAX_PACKAGE_VESRION_LENGTH];
    /* cmaf Package URL to download using IP */
    uint8_t  package_url[SDLM_MAX_PACKAGE_URL_LENGTH];
}SDLM_IP_DOWNLOAD_CFG;

/* This is used by SDLM service and client to share a common naming convention for packages */
typedef struct SDLM_IMAGE_NAME_CFG_TAG
{
    uint8_t mainImage[SDLM_MAX_IMAGE_NAME_LENGTH];
    uint8_t BL2Image[SDLM_MAX_IMAGE_NAME_LENGTH];
    uint8_t BL2CFGImage[SDLM_MAX_IMAGE_NAME_LENGTH];
    uint8_t BL3Image[SDLM_MAX_IMAGE_NAME_LENGTH];
} SDLM_IMAGE_DETAILS_CFG;

/* array of factory package names */
typedef struct SDLM_FACTORY_PACKAGE_NAME_CFG_TAG
{
    uint8_t factoryPackageName[SDLM_MAX_IMAGE_NAME_LENGTH];

} SDLM_FACTORY_PACKAGE_NAME_CFG;

typedef struct SDLM_FACTORY_PACKAGE_LIST_TAG
{
    uint32_t numAvailablePackages;
    SDLM_FACTORY_PACKAGE_NAME_CFG factoryPackages[SDLM_MAX_FLASH_FACTORY_PACKAGES];

} SDLM_FACTORY_PACKAGE_LIST;


SDLM_INT_STATUS SDLM_CFG_ReadConfigValues(void);

void SDLM_CFG_AssignConfigValues(const SDLM_CFG_ALL_INFO *sdlm_cfg_params);

void SDLM_CFG_RetrieveInfo( SDLM_CONFIG config_to_retrieve,
                                                         SDLM_CFG_INFO* information);

void SDLM_CFG_RetrieveAllInfo(SDLM_CFG_ALL_INFO** information);

bool SDLM_CFG_GetValidAppPID ( void );

void SDLM_CFG_RetrieveIPDownloadInfo(SDLM_IP_DOWNLOAD_CFG** information);

void SDLM_CFG_RetrieveImageDetails(SDLM_IMAGE_DETAILS_CFG** information);

void SDLM_CFG_RetrieveFactoryPackageDetails(SDLM_FACTORY_PACKAGE_LIST** information);



#ifdef __cplusplus
}
#endif

#endif /* __INC_SDLM_CFG__ */

