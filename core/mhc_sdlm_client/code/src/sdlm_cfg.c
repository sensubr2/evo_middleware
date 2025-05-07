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
*  Project Name        : MHC SDLM Client
*  Task/Module Name    : MHC SDLm Clien configurations
*  File Name           :sdlm_cfg.c
*  Author              :SHIV KEDIA
*  Originated          :19/08/2016
*
*  Description         :Configurations for MHC SDLM Component.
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
#include "apisdlm.h"

#include "safe_lib.h"

/* Intermodule includes */
#include "sdlm_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_log.h"
#include "sdlm_cc_internal.h"

#define STRING_LENGTH_256B           256

static SDLM_CFG_ALL_INFO f_sdlm_cfg_params;

/*!
 * \brief set based on sdlm cfg value of MHC_VALID_APP_PID.
 *  MHC_VALID_APP_PID = true Enables MHC collection
 *  MHC_VALID_APP_PID = false Disables MHC collection
 */
static bool f_enable_mhc_collection = true;

static SDLM_IP_DOWNLOAD_CFG f_sdlm_ip_cfg = { 0 };

static SDLM_IMAGE_DETAILS_CFG f_sdlm_image_cfg = {0};

static SDLM_FACTORY_PACKAGE_LIST f_sdlm_factory_packages_cfg = {0};


/******************************************************************************
 *  Function Name : SDLM_ReadConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function initializes the configuration parameters of SDLM.
 *
 *  \param[in]     void
 *  \param[out]    void
 *
 *****************************************************************************/
SDLM_INT_STATUS SDLM_CFG_ReadConfigValues(void)
{
    SDLM_CFG_ALL_INFO   sdlm_cfg_params;
    SDLM_INT_STATUS     status = SDLM_INT_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE config_handle;
    bool                flag = false;
    bool                is_valid_app_pid = false;
    uint32_t            string_len = 0U;
    uint32_t            module_block_size = 0;
    uint32_t        pkgIndex =0;
    uint8_t temp_str[SDLM_MAX_IMAGE_NAME_LENGTH] = {0};

    SDLM_DECLARE_FUNCTION("SDLM_CFG_ReadConfigValues");
    SDLM_LOG_FN_ENTRY();

    memset_s((void *)&sdlm_cfg_params,sizeof(SDLM_CFG_ALL_INFO),0,sizeof(SDLM_CFG_ALL_INFO));
    memset_s((void *)temp_str,SDLM_MAX_IMAGE_NAME_LENGTH,0,SDLM_MAX_IMAGE_NAME_LENGTH);


    sys_status = SYSTEMCONFIG_OpenFile(
                                       (char*)SDLM_CONFIG_FILE,
                                       &config_handle);

    if (sys_status != SYSTEMCONFIG_STATUS_OK)
    {
        SDLM_LOG_FATAL(("Failed to open config file"));
        status = SDLM_INT_STATUS_NOT_OK;
    }
    else
    {
        do
        {
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     MHC_CONFIG,
                                                     SDLM_VALID_APP_PID,
                                                     &is_valid_app_pid))
            {
                SDLM_LOG_FATAL(("Failed to get boolean value SDLM_VALID_APP_PID"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            /* Read Application PID and ID only if the value SDLM_VALID_APP_PID_AND_ID is true */
            if (true == is_valid_app_pid)
            {
                f_enable_mhc_collection = true;
                if (SYSTEMCONFIG_STATUS_OK !=
                            SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                         MHC_CONFIG,
                                                         SDLM_APPLICATION_PID,
                                                         &(sdlm_cfg_params.application_pid)))
                {
                    SDLM_LOG_FATAL(("Failed to get config integer SDLM_APPLICATION_PID"));
                    status = SDLM_INT_STATUS_NOT_OK;
                    break;
                }
                SDLM_LOG_INFO(("SDLM_CFG_ReadConfigValues SDLM_APPLICATION_PID 0x%X\n", sdlm_cfg_params.application_pid));
            }
            else
            {
                f_enable_mhc_collection = false;
                SDLM_LOG_INFO(("Not reading SDLM_APPLICATION_PID as the flag SDLM_VALID_APP_PID is set to false"));
                sdlm_cfg_params.application_pid = MHC_API_INVALID_PID;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHC_CONFIG,
                                                     SDLM_APPLICATION_ID,
                                                     &(sdlm_cfg_params.application_id)))
            {
                SDLM_LOG_FATAL(("Failed to get config integer SDLM_APPLICATION_ID"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            string_len = SDLM_MAX_APPLICATION_NAME_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               MHC_CONFIG,
                                               SDLM_APPLICATION_NAME,
                                               &string_len,
                                               (char *)&(sdlm_cfg_params.application_name[0])))
            {
                SDLM_LOG_FATAL(("Failed to get SDLM_APPLICATION_NAME"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHC_CONFIG,
                                                     MHC_APP_CONTAINER_ACQUISITION_TIMEOUT,
                                                     &(sdlm_cfg_params.app_container_acq_timeout)))
            {
                SDLM_LOG_FATAL(("Failed to get config integer MHC_APP_CONTAINER_ACQUISITION_TIMEOUT"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            string_len = SDLM_MAX_FILE_PATH_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               SDLM_CONFIGURATION,
                                               SDLM_STORAGE_PATH,
                                               &string_len,
                                               (char *)&(sdlm_cfg_params.storage_path[0])))
            {
                SDLM_LOG_FATAL(("Failed to get SDLM_STORAGE_PATH"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            string_len = SDLM_MAX_APPLICATION_TABLE_NAME_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               SDLM_CONFIGURATION,
                                               SDLM_APP_TABLE_NAME,
                                               &string_len,
                                               (char *)&(sdlm_cfg_params.app_table_name[0])))
            {
                SDLM_LOG_FATAL(("Failed to get SDLM_STORAGE_PATH"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SDLM_CONFIGURATION,
                                                     SDLM_ENABLE_CLOUD_SYNC,
                                                     &(sdlm_cfg_params.sdlm_cloudsync_flag)))
            {
                SDLM_LOG_FATAL(("Failed to get boolean value SDLM_ENABLE_CLOUD_SYNC"));
                sdlm_cfg_params.sdlm_cloudsync_flag = false;
            }

            string_len = SDLM_MAX_FILE_PATH_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               SDLM_CONFIGURATION,
                                               SDLM_FLASH_PACKAGE_PATH,
                                               &string_len,
                                               (char *)&(sdlm_cfg_params.sdlm_flash_package_path[0])))
            {
                SDLM_LOG_FATAL(("Failed to get SDLM_FLASH_PACKAGE_PATH"));
                strncpy_s ((char *)&(sdlm_cfg_params.sdlm_flash_package_path[0]), string_len, DEFAULT_FLASH_PACKAGE_PATH, strnlen_s(DEFAULT_FLASH_PACKAGE_PATH, STRING_LENGTH_256B));
            }

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     MHC_CONFIG,
                                                     SDLM_MODULE_BLOCK_SIZE,
                                                     &module_block_size ))
            {
                SDLM_LOG_FATAL(("Failed to get config integer SDLM_MODULE_BLOCK_SIZE"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }
            sdlm_cfg_params.app_block_size = (uint16_t)module_block_size;

            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetBooleanValue(config_handle,
                                                     SDLM_IP_DOWNLOAD_CONFIGURATION,
                                                     SDLM_ENABLE_IP_DOWNLOAD,
                                                     &(f_sdlm_ip_cfg.enable_ip_download)))
            {
                SDLM_LOG_FATAL(("Failed to get boolean value SDLM_VALID_APP_PID"));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }

            /* Should we consider other projects which dont need this feature and may not have this in the config file!!!! */
            string_len = SDLM_MAX_IMAGE_NAME_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               SDLM_IMAGE_DETAILS,
                                               SDLM_MAIN_IMAGE_NAME,
                                               &string_len,
                                               (char *)&(f_sdlm_image_cfg.mainImage[0])))
            {
                SDLM_LOG_WARN(("Failed to get SDLM_MAIN_IMAGE_NAME taking default value"));
                strncpy_s ((char *)&(f_sdlm_image_cfg.mainImage[0]), string_len, MAIN_IMAGE_DEFAULT, strnlen_s(MAIN_IMAGE_DEFAULT, STRING_LENGTH_256B));
            }

            string_len = SDLM_MAX_IMAGE_NAME_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               SDLM_IMAGE_DETAILS,
                                               SDLM_BL2_IMAGE_NAME,
                                               &string_len,
                                               (char *)&(f_sdlm_image_cfg.BL2Image[0])))
            {
                SDLM_LOG_WARN(("Failed to get SDLM_BL2_IMAGE_NAME taking default value"));
                strncpy_s ((char *)&(f_sdlm_image_cfg.BL2Image[0]), string_len, BL2_IMAGE_DEFAULT, strnlen_s(BL2_IMAGE_DEFAULT, STRING_LENGTH_256B));
            }

            string_len = SDLM_MAX_IMAGE_NAME_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               SDLM_IMAGE_DETAILS,
                                               SDLM_BL2CFG_IMAGE_NAME,
                                               &string_len,
                                               (char *)&(f_sdlm_image_cfg.BL2CFGImage[0])))
            {
                SDLM_LOG_WARN(("Failed to get SDLM_BL2CFG_IMAGE_NAME taking default value"));
                strncpy_s ((char *)&(f_sdlm_image_cfg.BL2CFGImage[0]), string_len, BL2CFG_IMAGE_DEFAULT, strnlen_s(BL2CFG_IMAGE_DEFAULT, STRING_LENGTH_256B));
            }

            string_len = SDLM_MAX_IMAGE_NAME_LENGTH;
            if (SYSTEMCONFIG_STATUS_OK !=
                   SYSTEMCONFIG_GetStringValue(config_handle,
                                               SDLM_IMAGE_DETAILS,
                                               SDLM_BL3_IMAGE_NAME,
                                               &string_len,
                                               (char *)&(f_sdlm_image_cfg.BL3Image[0])))
            {
                SDLM_LOG_WARN(("Failed to get SDLM_BL3_IMAGE_NAME taking default value"));
                strncpy_s ((char *)&(f_sdlm_image_cfg.BL3Image[0]), string_len, BL3_IMAGE_DEFAULT, strnlen_s(BL3_IMAGE_DEFAULT, STRING_LENGTH_256B));
            }

            /* Read SDLM IP Download config only if its enabled*/
            if (true == f_sdlm_ip_cfg.enable_ip_download )
            {
                string_len = SDLM_MAX_PACKAGE_ID_LENGTH;
                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   SDLM_IP_DOWNLOAD_CONFIGURATION,
                                                   SDLM_IP_PACKAGE_ID,
                                                   &string_len,
                                                   (char *)&(f_sdlm_ip_cfg.package_id[0])))
                {
                    SDLM_LOG_FATAL(("Failed to get SDLM_IP_PACKAGE_ID"));
                    status = SDLM_INT_STATUS_NOT_OK;
                    break;
                }

                string_len = SDLM_MAX_PACKAGE_VESRION_LENGTH;
                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   SDLM_IP_DOWNLOAD_CONFIGURATION,
                                                   SDLM_IP_PACKAGE_VERSION,
                                                   &string_len,
                                                   (char *)&(f_sdlm_ip_cfg.package_version[0])))
                {
                    SDLM_LOG_FATAL(("Failed to get SDLM_IP_PACKAGE_VERSION"));
                    status = SDLM_INT_STATUS_NOT_OK;
                    break;
                }

                string_len = SDLM_MAX_PACKAGE_URL_LENGTH;
                if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   SDLM_IP_DOWNLOAD_CONFIGURATION,
                                                   SDLM_IP_PACKAGE_URL,
                                                   &string_len,
                                                   (char *)&(f_sdlm_ip_cfg.package_url[0])))
                {
                    SDLM_LOG_FATAL(("Failed to get SDLM_IP_PACKAGE_URL"));
                    status = SDLM_INT_STATUS_NOT_OK;
                    break;
                }
                SDLM_LOG_INFO(("sdlm.cfg read, pkg_id:%s pkg_ver:%s pkg_url:%s ",
                    f_sdlm_ip_cfg.package_id, f_sdlm_ip_cfg.package_version,
                    f_sdlm_ip_cfg.package_url));

            }
            else
            {
                SDLM_LOG_INFO(("In sdlm.cfg, set SDLM_ENABLE_IP_DOWNLOAD as true to enable IP Download"));
            }

                /* Read the number of factory packages and its name */
            if (SYSTEMCONFIG_STATUS_OK !=
                        SYSTEMCONFIG_GetIntegerValue(config_handle,
                                                     SDLM_FACTORY_FLASH_PACKAGES,
                                                     SDLM_NUMBER_OF_FACTORY_PACKAGES,
                                                     &f_sdlm_factory_packages_cfg.numAvailablePackages))
            {
                SDLM_LOG_FATAL(("Failed to get SDLM_NUMBER_OF_FACTORY_PACKAGES, assigning default as no packages "));
                f_sdlm_factory_packages_cfg.numAvailablePackages = 0;
            }
            SDLM_LOG_INFO(("NumAvailablePackages in sdlmcfg = %d", f_sdlm_factory_packages_cfg.numAvailablePackages));
            if(f_sdlm_factory_packages_cfg.numAvailablePackages > SDLM_MAX_FLASH_FACTORY_PACKAGES)
            {
                SDLM_LOG_FATAL(("NumAvailablePackages is more than max supported flash factory packages "));
                status = SDLM_INT_STATUS_NOT_OK;
                break;
            }
            for(pkgIndex=0;pkgIndex<f_sdlm_factory_packages_cfg.numAvailablePackages;pkgIndex++)
            {
               string_len = SDLM_MAX_IMAGE_NAME_LENGTH;
               sprintf((char*) temp_str, "%s%d", SDLM_FLASH_PACKAGE,pkgIndex);
               SDLM_LOG_INFO((" sdlm.cfg read, pkgIndex:%d temp pkgFileName:%s ", pkgIndex, temp_str));
               if (SYSTEMCONFIG_STATUS_OK !=
                       SYSTEMCONFIG_GetStringValue(config_handle,
                                                   SDLM_FACTORY_FLASH_PACKAGES,
                                                   temp_str,
                                                   &string_len,
                                                   (char *)&(f_sdlm_factory_packages_cfg.factoryPackages[pkgIndex].factoryPackageName)))
                {
                    SDLM_LOG_FATAL(("Failed to get SDLM_IP_PACKAGE_URL"));
                    status = SDLM_INT_STATUS_NOT_OK;
                    break;
                }
                SDLM_LOG_INFO(("sdlm.cfg read, pkgIndex:%d pkgFileName:%s ", pkgIndex, f_sdlm_factory_packages_cfg.factoryPackages[pkgIndex].factoryPackageName));
            }

        }while(flag);

        sys_status = SYSTEMCONFIG_CloseFile(config_handle);
    }

    SDLM_CFG_AssignConfigValues(&sdlm_cfg_params);

    SDLM_LOG_FN_EXIT(status);
    return (status);
}


/******************************************************************************
 *  Function Name : SDLM_CFG_AssignConfigValues
 *****************************************************************************/
 /*!
 *  \brief         This function assigns the values read from config file.
 *
 *  \param[in]     SDLM_CFG_ALL_INFO sdlm_cfg_params - configuration info
 *
 *****************************************************************************/
void SDLM_CFG_AssignConfigValues(const SDLM_CFG_ALL_INFO *sdlm_cfg_params)
{
    f_sdlm_cfg_params = *sdlm_cfg_params;
}


/******************************************************************************
 *  Function Name : SDLM_CFG_RetrieveInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns the information that is requested from
 *                 config file.
 *
 *  \param[in]     SDLM_CONFIG config_to_retrieve - configuration info to be
 *                     retrieved
 *  \param[out]    void* information - Info should be updated into the pointer
 *                     given
 *
 *****************************************************************************/

void SDLM_CFG_RetrieveInfo(SDLM_CONFIG config_to_retrieve, SDLM_CFG_INFO* information)
{
    SDLM_DECLARE_FUNCTION("SDLM_CFG_RetrieveInfo");
    SDLM_LOG_FN_ENTRY();

    switch(config_to_retrieve)
    {
        case SDLM_CONFIG_GET_SDLM_APPLICATION_PID:
        {
            information->application_pid = f_sdlm_cfg_params.application_pid;
        }
        break;

        case SDLM_CONFIG_GET_SDLM_APPLICATION_ID:
        {
            information->application_id = f_sdlm_cfg_params.application_id;

        }
        break;

        case SDLM_CONFIG_GET_SDLM_APPLICATION_NAME:
        {
            strncpy((char *)&information->application_name[0], (char *)&f_sdlm_cfg_params.application_name[0], SDLM_MAX_APPLICATION_NAME_LENGTH);
        }
        break;

        case SDLM_CONFIG_GET_STORAGE_PATH:
        {
            strncpy((char *)&information->storage_path[0], (char *)&f_sdlm_cfg_params.storage_path[0], SDLM_MAX_FILE_PATH_LENGTH);
        }
        break;

        case SDLM_CONFIG_GET_APPLICATION_TABLE_NAME:
        {
            strncpy((char *)&information->app_table_name[0], (char *)&f_sdlm_cfg_params.app_table_name[0], SDLM_MAX_APPLICATION_TABLE_NAME_LENGTH);
        }
        break;

        case SDLM_CONFIG_GET_SDLM_BLOCK_SIZE:
        {
            information->app_block_size = f_sdlm_cfg_params.app_block_size;
        }
        break;

        case SDLM_CONFIG_GET_SDLM_ENABLE_CLOUD_SYNC:
        {
            information->sdlm_cloudsync_flag = f_sdlm_cfg_params.sdlm_cloudsync_flag;
        }
        break;

        default:
        {
            SDLM_LOG_ERROR(("Nothing To DO"));
        }
        break;
    }

    SDLM_LOG_FN_EXIT(SDLM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : SDLM_CFG_RetrieveAllInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns all the configuration information
 *
 *  \param[out]    void* information - Info should be updated into the pointer
 *                     given
 *
 *****************************************************************************/
void SDLM_CFG_RetrieveAllInfo(SDLM_CFG_ALL_INFO** information)
{
    *information = &f_sdlm_cfg_params;
}

/******************************************************************************
 *  Function Name : SDLM_CFG_GetValidAppPID
 *****************************************************************************/
 /*!
 *  \brief         This function returns the SDLM_VALID_APP_PID configuration
 *
 *  \param    none
 *  \return    true/false - To enable/disable mhc collection as per configuration
 *
 *****************************************************************************/
bool SDLM_CFG_GetValidAppPID ( void )
{
    return f_enable_mhc_collection;
}

/******************************************************************************
 *  Function Name : SDLM_CFG_RetrieveIPDownloadInfo
 *****************************************************************************/
 /*!
 *  \brief         This function returns all the SDLM IP Download information
 *
 *  \param[out]    void* information - Info should be updated into the pointer
 *                     given
 *
 *****************************************************************************/
void SDLM_CFG_RetrieveIPDownloadInfo(SDLM_IP_DOWNLOAD_CFG** information)
{
    *information = &f_sdlm_ip_cfg;
}

/******************************************************************************
 *  Function Name : SDLM_CFG_RetrieveImageDetails
 *****************************************************************************/
 /*!
 *  \brief         This function returns all the SDLM Image details info
 *
 *  \param[out]    void* information - Info should be updated into the pointer
 *                     given
 *
 *****************************************************************************/
void SDLM_CFG_RetrieveImageDetails(SDLM_IMAGE_DETAILS_CFG** information)
{
    *information = &f_sdlm_image_cfg;
}

/******************************************************************************
 *  Function Name : SDLM_CFG_RetrieveFactoryPackageDetails
 *****************************************************************************/
 /*!
 *  \brief         This function returns all the available factory package detail info
 *
 *  \param[out]    void* information - Info should be updated into the pointer
 *                     given
 *
 *****************************************************************************/
void SDLM_CFG_RetrieveFactoryPackageDetails(SDLM_FACTORY_PACKAGE_LIST** information)
{
    *information = &f_sdlm_factory_packages_cfg;
}

