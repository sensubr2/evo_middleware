/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Task
*  File Name         : moca_cfg.c
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       : This File used to read the moca configuration and save in global structure
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*system Includes */
#include "type.h"
#include "string.h"
#include <fcntl.h>
#include <sys/stat.h>
#include "errno.h"
#include <unistd.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif


#define MOCA_CONFIG_FILE                    "moca.cfg"
#define MOCA_DEFAULT_PASSWORD               "000000000000"

static MOCA_CONFIGURATION f_mocaConfig;
static MOCA_THREAD_PARAMS f_mocaThreadParams;
static MOCA_CONFIG_PARAMS f_mocaDefaultConfigParams;

/* Static Function Prototypes*/
static MOCA_STATUS ReadMOCAThreadParams(SYSTEMCONFIG_HANDLE config_handle);
static void GetMocaDefaultConfiguration(MOCA_CONFIGURATION *config_default);

/*******************************************************************************
 *  Function Name : MOCAReadConfigValues
 *  Description   : This function reads thread moca.cfg
 *  Parameters    :moca_config:global strcture to hold MOCA configuration
 *  Returns       :MOCA_STATUS_OK: If  moca.cfg read is success
                   MOCA_STATUS_NOT_OK:If  moca.cfg read is failed or file does not exist
 ******************************************************************************/
MOCA_STATUS MOCA_ReadConfigValues(void)
{
    MOCA_STATUS   return_status = MOCA_STATUS_CFG_READ_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_NOT_OK;
    SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    MOCA_CONFIGURATION config_default;

    memset_s((void *)(&config_default),(rsize_t)sizeof(MOCA_CONFIGURATION),
                  0,(rsize_t)sizeof(MOCA_CONFIGURATION));

    memset_s((void *)(&f_mocaConfig),(rsize_t)sizeof(MOCA_CONFIGURATION),
                  0,(rsize_t)sizeof(MOCA_CONFIGURATION));

    if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_OpenFile(
                                (char *)MOCA_CONFIG_FILE,
                                &config_handle))))
    {
        MOCA_LOG_ERROR(("SYSTEMCONFIG_OpenFile('%s') failed with 0x%08X",
                MOCA_CONFIG_FILE, return_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = MOCA_STATUS_FILE_OPEN_FAILED;
    }
    else
    {
        do
        {
            /* Read Default Values */
            GetMocaDefaultConfiguration(&config_default);
            /*Mandatory Parameters */
            if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                "MOCA_2_0_CONFIGURATION",
                                                "MOCA_CFG_SPEC_VERSION",
                                                &f_mocaConfig.moca_version))))
            {
                MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_SPEC_VERSION') " \
                    "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));
                return_status = MOCA_STATUS_CFG_ERROR;
                break;
            }

            if(XMOCA_SPEC_VERSION_2_0 != f_mocaConfig.moca_version)
            {
                return_status = MOCA_STATUS_CFG_ERROR;
                MOCA_LOG_ERROR(("MOCA version is invalid in moca.cfg"));
                break;
            }

            if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                "MOCA_2_0_CONFIGURATION",
                                                "MOCA_CFG_FREQ_BAND",
                                                &f_mocaConfig.xmoca_config.operatingBand))))
            {
                MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_FREQ_BAND') " \
                    "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));
                return_status = MOCA_STATUS_CFG_ERROR;
                break;
            }

            if((f_mocaConfig.xmoca_config.operatingBand != XMOCA_FREQUENCY_BAND_E ) &&
                (f_mocaConfig.xmoca_config.operatingBand != XMOCA_FREQUENCY_BAND_F ))
            {
                MOCA_LOG_ERROR(("Invalid MOCA_CFG_FREQ_BAND')"));
                return_status = MOCA_STATUS_CFG_ERROR;
                break;
            }

            if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                config_handle,
                                                "MOCA_2_0_CONFIGURATION",
                                                "MOCA_CFG_DEFAULT_FREQ",
                                                &f_mocaConfig.xmoca_config.channelFrequency))))
            {
                MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_DEFAULT_FREQ') " \
                    "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));
                return_status = MOCA_STATUS_CFG_ERROR;
                break;
            }

            if(MOCA_IsValidChannelFrequency(f_mocaConfig.xmoca_config.channelFrequency) == FALSE)
            {
                MOCA_LOG_ERROR(("Invalid MOCA_CFG_DEFAULT_FREQ')"));
                return_status = MOCA_STATUS_CFG_ERROR;
                break;
            }
            else
            {
                f_mocaDefaultConfigParams.frequency = f_mocaConfig.xmoca_config.channelFrequency;
                f_mocaDefaultConfigParams.lof = f_mocaConfig.xmoca_config.channelFrequency;

                /*Reading Optional Parameters */
                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_PWD_STATUS",
                                                    &f_mocaConfig.passwd_status))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_PWD_STATUS') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));
                    f_mocaConfig.passwd_status = config_default.passwd_status;
                }
                f_mocaDefaultConfigParams.password_status = f_mocaConfig.passwd_status;

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_PWD_SIZE",
                                                    &f_mocaConfig.xmoca_config.passwordLength))))
                {
                    f_mocaConfig.xmoca_config.passwordLength = config_default.xmoca_config.passwordLength;
                    memcpy_s((void*)f_mocaConfig.xmoca_config.password, f_mocaConfig.xmoca_config.passwordLength,
                        (const void*)config_default.xmoca_config.password,f_mocaConfig.xmoca_config.passwordLength );
                }
                else if((f_mocaConfig.xmoca_config.passwordLength >= MOCA_MIN_PASSWORD_LENGTH) &&
                    (f_mocaConfig.xmoca_config.passwordLength <=MOCA_MAX_PASSWORD_LENGTH))
                {
                    if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetStringValue(
                                                        config_handle,
                                                        "MOCA_2_0_CONFIGURATION",
                                                        "MOCA_CFG_PWD",
                                                        &f_mocaConfig.xmoca_config.passwordLength,
                                                        (char*)f_mocaConfig.xmoca_config.password))))
                    {
                        MOCA_LOG_ERROR(("SYSTEMCONFIG_GetStringValue('%s', 'MOCA_CFG_PWD') " \
                            "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));
                        return_status = MOCA_STATUS_CFG_ERROR;
                        break;
                    }
                    else
                    {
                        if(strlen((char *)f_mocaConfig.xmoca_config.password) < \
                                    f_mocaConfig.xmoca_config.passwordLength)
                        {
                            return_status = MOCA_STATUS_CFG_ERROR;
                            break;
                        }
                    }
                }
                else
                {
                        MOCA_LOG_ERROR(("Invalid MOCA_CFG_PWD_SIZE"));
                        return_status = MOCA_STATUS_CFG_ERROR;
                        break;
                }

                f_mocaDefaultConfigParams.password_length = f_mocaConfig.xmoca_config.passwordLength;
                memcpy_s((void *)f_mocaDefaultConfigParams.password,f_mocaDefaultConfigParams.password_length,
                         (const void*)f_mocaConfig.xmoca_config.password,f_mocaDefaultConfigParams.password_length);

                /* Password and Password length must be read from moca.cfg and reset based on password status flag*/
                if(f_mocaConfig.passwd_status == MOCA_PASS_DISABLED)
                {
                    f_mocaConfig.xmoca_config.passwordLength = 0;
                }
                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_NC_PREFERRED",
                                                    &f_mocaConfig.xmoca_config.isPreferredNC))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_NC_PREFERRED') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));
                    f_mocaConfig.xmoca_config.isPreferredNC = MOCA_CONFIG_UNDEFINED;
                }

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_BRIDGE_STATUS",
                                                    &f_mocaConfig.xmoca_config.enableBridging))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_BRIDGE_STATUS') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.xmoca_config.enableBridging = config_default.xmoca_config.enableBridging;
                }
                f_mocaDefaultConfigParams.bridge_status = (UBYTE)f_mocaConfig.xmoca_config.enableBridging;

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_NODE_TYPE",
                                                    &f_mocaConfig.node_type))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_NODE_TYPE') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.node_type = config_default.node_type;
                }

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_DEVICE_TYPE",
                                                    &f_mocaConfig.xmoca_config.deviceType))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_DEVICE_TYPE') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.xmoca_config.deviceType = config_default.xmoca_config.deviceType;
                }

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_SINGLE_FREQ",
                                                    &f_mocaConfig.xmoca_config.isSingleChannel))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_SINGLE_FREQ') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.xmoca_config.isSingleChannel = config_default.xmoca_config.isSingleChannel;
                }

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_BEACON_PWR",
                                                    (uint32_t*)&f_mocaConfig.xmoca_config.txBeaconPowerLevel))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_BEACON_PWR') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.xmoca_config.txBeaconPowerLevel = config_default.xmoca_config.txBeaconPowerLevel;
                }


                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_BEACON_CHANNEL",
                                                    &f_mocaConfig.xmoca_config.beaconChannel))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_BEACON_CHANNEL') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));
                }

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_TABOO_MASK",
                                                    &f_mocaConfig.xmoca_config.tabooMask))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_TABOO_MASK') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.xmoca_config.tabooMask = config_default.xmoca_config.tabooMask;
                }

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_TABOO_START",
                                                    &f_mocaConfig.xmoca_config.tabooStart))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_TABOO_START') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.xmoca_config.tabooStart = config_default.xmoca_config.tabooStart;
                }

                if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                                    config_handle,
                                                    "MOCA_2_0_CONFIGURATION",
                                                    "MOCA_CFG_RST_NW_ON_BOOT",
                                                    &f_mocaConfig.moca_reset_on_boot))))
                {
                    MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_CFG_RST_NW_ON_BOOT') " \
                        "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

                    f_mocaConfig.moca_reset_on_boot = config_default.moca_reset_on_boot;
                }

                MOCA_LOG_INFO(("\n\t******* MOCA Config ********"
                "\n\tdeviceType:         %#x"
                "\n\tchannelFrequency:   %#x"
                "\n\tisSingleChannel:    %#x"
                "\n\toperatingBand:      %#x"
                "\n\tbeaconChannel:      %#x"
                "\n\tisPreferredNC:      %#x"
                "\n\tenableBridging:     %#x"
                "\n\tmoca node_type:     %#x"
                "\n\tpasswordLength:     %#x"
                "\n\tpassword:           [%s]"
                "\n\tpassword Status:    %#x"
                "\n\ttxBeaconPowerLevel: %#x"
                "\n\ttabooStart:         %#x"
                "\n\ttabooMask:          %#x"
                "\n\t*************************",
                f_mocaConfig.xmoca_config.deviceType,
                f_mocaConfig.xmoca_config.channelFrequency,
                f_mocaConfig.xmoca_config.isSingleChannel,
                f_mocaConfig.xmoca_config.operatingBand,
                f_mocaConfig.xmoca_config.beaconChannel,
                f_mocaConfig.xmoca_config.isPreferredNC,
                f_mocaConfig.xmoca_config.enableBridging,
                f_mocaConfig.node_type,
                f_mocaConfig.xmoca_config.passwordLength,
                f_mocaConfig.xmoca_config.password,
                f_mocaConfig.passwd_status,
                f_mocaConfig.xmoca_config.txBeaconPowerLevel,
                f_mocaConfig.xmoca_config.tabooStart,
                f_mocaConfig.xmoca_config.tabooMask));

                /* Read Thread parameters for MOCA Task*/
                return_status= ReadMOCAThreadParams(config_handle);
            }
        }while(FALSE);

        /* Close the system config */
        if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_CloseFile(
                                    config_handle))))
        {
            MOCA_LOG_WARN(("SYSTEMCONFIG_CloseFile('%s') failed with 0x%08X",
                    MOCA_CONFIG_FILE, sys_status));
            return_status = MOCA_STATUS_FILE_CLOSE_FAILED;
        }
    }
    MOCA_LOG_FN_EXIT(("return Status: %d",return_status));
    return return_status;
}

/*******************************************************************************
 *  Function Name : ReadMOCAThreadParams
 *  Description   : This function reads thread params from moca.cfg
 *  Parameters    :moca_config:global strcture to hold MOCA configuration
                  :config_handle: SystemConfig file handle
 *  Returns       : MOCA_STATUS_OK: If  moca.cfg has thread params
                    MOCA_STATUS_NOT_OK:If  moca.cfg has no thread params
 ******************************************************************************/

static MOCA_STATUS ReadMOCAThreadParams(SYSTEMCONFIG_HANDLE config_handle)
{
    MOCA_STATUS   return_status = MOCA_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEMCONFIG_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY(("ReadMOCAThreadParams"));
    memset_s((void *)(&f_mocaThreadParams),(rsize_t)sizeof(MOCA_THREAD_PARAMS),
                  0,(rsize_t)sizeof(MOCA_THREAD_PARAMS));
    if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "MOCA_THREAD_CONFIGURATION",
                                        "MOCA_THREAD_PRIORITY",
                                        &f_mocaThreadParams.task_priority))))
    {
        MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_THREAD_PRIORITY') " \
            "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = MOCA_STATUS_CFG_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK((sys_status = SYSTEMCONFIG_GetIntegerValue(
                                        config_handle,
                                        "MOCA_THREAD_CONFIGURATION",
                                        "MOCA_THREAD_STACK_SIZE",
                                        &f_mocaThreadParams.task_stack_size))))
    {
        MOCA_LOG_ERROR(("SYSTEMCONFIG_GetIntegerValue('%s', 'MOCA_THREAD_STACK_SIZE') " \
            "failed with 0x%08X", MOCA_CONFIG_FILE, sys_status));

        /* This statement is to avoid empty block in case of release mode */
        return_status = MOCA_STATUS_CFG_ERROR;
    }
    else
    {
        MOCA_LOG_INFO(("Moca thread Params in moca.cfg are Prio:%d & Stack:%d\n",
                f_mocaThreadParams.task_priority,f_mocaThreadParams.task_stack_size));
        MOCA_SetHelperState(MOCA_STATUS_CFG_READ_OK);
    }

    MOCA_LOG_FN_EXIT(("status:0x%x",return_status));
    return return_status;
}


/*******************************************************************************
 *  Function Name : GetMocaDefaultConfiguration
 *  Description   : This function reads the default MOCA configuration.
 *  Parameters    : config_default: Pointer to global moca structure
 *  Returns       : none
 ******************************************************************************/

static void GetMocaDefaultConfiguration(MOCA_CONFIGURATION *config_default)
{
    config_default->moca_version = XMOCA_SPEC_VERSION_2_0;
    config_default->passwd_status = MOCA_PASS_DISABLED;

    config_default->xmoca_config.deviceType = XMOCA_DEVICE_NORMAL;
    config_default->xmoca_config.channelFrequency = MOCA_CHANNEL_FREQUENCY_UNDEF;
    config_default->xmoca_config.isSingleChannel = FALSE;
    config_default->xmoca_config.operatingBand = MOCA_FREQUENCY_BAND_UNDEF;
    config_default->xmoca_config.beaconChannel = 0;
    config_default->xmoca_config.isPreferredNC = 0;
    config_default->xmoca_config.enableBridging = 0;
    config_default->xmoca_config.passwordLength = MOCA_MIN_PASSWORD_LENGTH;
    memcpy_s((void *)&config_default->xmoca_config.password,(rsize_t)MOCA_MIN_PASSWORD_LENGTH,
            (const void*)MOCA_DEFAULT_PASSWORD,(rsize_t)MOCA_MIN_PASSWORD_LENGTH);
    config_default->xmoca_config.txBeaconPowerLevel = (int32_t)XMOCA_BEACON_BACKOFF_NONE;
    config_default->xmoca_config.tabooStart = (uint32_t)0;
    config_default->xmoca_config.tabooMask = (uint32_t)0;
    config_default->node_type = MOCA_NODE_TERMINAL;
    config_default->moca_reset_on_boot = TRUE;
}


/*******************************************************************************
 *  Function Name : MOCA_GetMocaConfig
 *  Description   : This function get global MOCA configuration.
 *  Parameters    : moca_config: Pointer to be filled with global moca structure
 *  Returns       : MOCA_STATUS_NOT_OK:If moca init is passed
                    MOCA_STATUS_NOT_NOT_OK: If moca init is failed
 ******************************************************************************/

MOCA_STATUS MOCA_GetMocaConfig(MOCA_CONFIGURATION *moca_config)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    MOCA_LOG_FN_ENTRY("MOCA_GetMocaConfig");

    memcpy_s((void*)moca_config,(rsize_t)sizeof(MOCA_CONFIGURATION),
            (const void*)&f_mocaConfig,sizeof(MOCA_CONFIGURATION));
    status = MOCA_STATUS_OK;

    MOCA_LOG_FN_EXIT(("status: %d",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_GetMocaDefaultConfig
 *  Description   : This function get global MOCA default configuration.
 *  Parameters    : moca_default_config: Pointer to be filled with global moca default config structure
 *  Returns       : MOCA_STATUS_NOT_OK:If moca init is passed
                    MOCA_STATUS_NOT_NOT_OK: If moca init is failed
 ******************************************************************************/

MOCA_STATUS MOCA_GetMocaDefaultConfig(MOCA_CONFIG_PARAMS *moca_default_config)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    MOCA_LOG_FN_ENTRY("MOCA_GetMocaDefaultConfig");

    if(NULL != moca_default_config)
    {
        memcpy_s((void*)moca_default_config,(rsize_t)sizeof(MOCA_CONFIG_PARAMS),
                (const void*)&f_mocaDefaultConfigParams,sizeof(MOCA_CONFIG_PARAMS));
        status = MOCA_STATUS_OK;
    }
    MOCA_LOG_FN_EXIT(("status: %d",status));
    return status;
}


/*******************************************************************************
 *  Function Name : MOCA_SetMocaConfig
 *  Description   : This function Set global MOCA configuration.
 *  Parameters    : moca_config: Pointer to be filled with global moca structure
 *  Returns       : MOCA_STATUS_NOT_OK:If moca init is passed
                    MOCA_STATUS_NOT_NOT_OK: If moca init is failed
 ******************************************************************************/

MOCA_STATUS MOCA_SetMocaConfig(MOCA_CONFIGURATION *moca_config)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    MOCA_LOG_FN_ENTRY("MOCA_GetMocaConfig");

    memcpy_s((void*)&f_mocaConfig,(rsize_t)sizeof(MOCA_CONFIGURATION),
            (const void*)moca_config,sizeof(MOCA_CONFIGURATION));
    status = MOCA_STATUS_OK;

    MOCA_LOG_FN_EXIT(("status: %d",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_GetMocaThreadParams
 *  Description   : This function get global MOCA thread configuration.
 *  Parameters    : moca_config: Pointer to be filled with global moca thread structure
 *  Returns       : MOCA_STATUS_NOT_OK:If moca init is passed
                    MOCA_STATUS_NOT_NOT_OK: If moca init is failed
 ******************************************************************************/
MOCA_STATUS MOCA_GetMocaThreadParams(MOCA_THREAD_PARAMS *moca_thread_params)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    MOCA_LOG_FN_ENTRY("MOCA_GetMocaThreadParams");

    memcpy_s((void*)moca_thread_params,(rsize_t)sizeof(MOCA_THREAD_PARAMS),
            (const void*)&f_mocaThreadParams,sizeof(MOCA_THREAD_PARAMS));
    status = MOCA_STATUS_OK;

    MOCA_LOG_FN_EXIT(("status: %d",status));
    return status;
}


/*******************************************************************************
 *  Function Name : MOCA_CopyEPGConfig2MOCAConfig
 *  Description   : This function set global MOCA configuration with EPG config.
 *  Parameters    : moca_config: Pointer to get NVRAM sturucture sent from EPG
                    to Global moca configuration
 *  Returns       : NONE
 ******************************************************************************/

MOCA_STATUS MOCA_CopyEPGConfig2MOCAConfig(MOCA_CONFIG_PARAMS *moca_config)
{
    MOCA_STATUS status = MOCA_STATUS_OK;

    MOCA_LOG_FN_ENTRY("MOCA_CopyEPGConfig2MOCAConfig");
    if(NULL != moca_config)
    {
        /*Apply lof only if its within Range */
        if(MOCA_IsValidChannelFrequency((uint32_t)moca_config->lof) == TRUE)
        {
            f_mocaConfig.xmoca_config.channelFrequency = (uint32_t)moca_config->lof;
        }
        f_mocaConfig.xmoca_config.enableBridging = moca_config->bridge_status;

        if((moca_config->password_length >= MOCA_MIN_PASSWORD_LENGTH) &&
           (moca_config->password_length <=MOCA_MAX_PASSWORD_LENGTH))
        {
            f_mocaConfig.xmoca_config.passwordLength = (uint32_t)moca_config->password_length;
            memcpy_s((void *)&f_mocaConfig.xmoca_config.password,
                (rsize_t)moca_config->password_length,
                (const void*)moca_config->password,
                (rsize_t)moca_config->password_length);
        }
        else if(moca_config->password_length == 0)
        {
            f_mocaConfig.xmoca_config.passwordLength = 0;
        }
        MOCA_LOG_INFO(("\n\t******* MOCA Config in Activate/Re-Configure********"
        "\n\tdeviceType:         %#x"
        "\n\tchannelFrequency:   %#x"
        "\n\tisSingleChannel:    %#x"
        "\n\toperatingBand:      %#x"
        "\n\tbeaconChannel:      %#x"
        "\n\tisPreferredNC:      %#x"
        "\n\tenableBridging:     %#x"
        "\n\tmoca node_type:     %#x"
        "\n\tpasswordLength:     %#x"
        "\n\tpassword:           [%s]"
        "\n\tpassword Status:    %#x"
        "\n\ttxBeaconPowerLevel: %#x"
        "\n\ttabooStart:         %#x"
        "\n\ttabooMask:          %#x"
        "\n\t*************************",
        f_mocaConfig.xmoca_config.deviceType,
        f_mocaConfig.xmoca_config.channelFrequency,
        f_mocaConfig.xmoca_config.isSingleChannel,
        f_mocaConfig.xmoca_config.operatingBand,
        f_mocaConfig.xmoca_config.beaconChannel,
        f_mocaConfig.xmoca_config.isPreferredNC,
        f_mocaConfig.xmoca_config.enableBridging,
        f_mocaConfig.node_type,
        f_mocaConfig.xmoca_config.passwordLength,
        f_mocaConfig.xmoca_config.password,
        f_mocaConfig.passwd_status,
        f_mocaConfig.xmoca_config.txBeaconPowerLevel,
        f_mocaConfig.xmoca_config.tabooStart,
        f_mocaConfig.xmoca_config.tabooMask));
    }
    else
        status = MOCA_STATUS_NOT_OK;
    MOCA_LOG_FN_EXIT(("status: %d",status));
    return status;
}


/*******************************************************************************
 *  Function Name : MOCA_NotifyUpdateEPGConfigParams
 *  Description   : This function update global MOCA configuration of EPG config.
 *  Parameters    : currentFrequency: Current operating frequency.
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_NotifyUpdateMOCAConfigParams(uint32_t currentFrequency)
{
    uint32_t tempFreq;
    MOCA_LOG_FN_ENTRY(("MOCA_NotifyUpdateMOCAConfigParams Frequency: %d",currentFrequency));

    tempFreq = MOCA_CurFrequency2ChnlFrequency(currentFrequency);
    if(f_mocaConfig.xmoca_config.channelFrequency != tempFreq)
    {
        if(MOCA_IsValidChannelFrequency(tempFreq) == TRUE)
        {
            f_mocaConfig.xmoca_config.channelFrequency = tempFreq;
            MOCA_LOG_MILESTONE(("MOCA Configured frequency changed "));
        }
        else
        {
            MOCA_LOG_ERROR(("MOCA connected to invalid frequency "));
        }
    }
    else
    {
        MOCA_LOG_INFO(("MOCA Configured frequency not changed "));
    }
    MOCA_LOG_FN_EXIT((" "));
}

/*******************************************************************************
 *  Function Name : MOCA_ValidateConfigParams
 *  Description   : This function validates input configuration params.
 *  Parameters    : frequency, lof,passwd,passwdlen
 *  Returns       : MOCA_STATUS_OK on success, MOCA_STATUS_NOT_OK on failures
 ******************************************************************************/
MOCA_STATUS MOCA_ValidateConfigParams(MOCA_CONFIG_PARAMS *moca_config)
{
    MOCA_STATUS status = MOCA_STATUS_OK;

    MOCA_LOG_FN_ENTRY("MOCA_ValidateConfigParams");
    if(NULL != moca_config)
    {
        /*Apply lof only if its within Range */
        if(MOCA_IsValidChannelFrequency((uint32_t)moca_config->lof) == FALSE)
        {
            status = MOCA_STATUS_NOT_OK;
        }
        else if(moca_config->bridge_status > TRUE) /* bridge status can be TRUE/FALSE*/
        {
            status = MOCA_STATUS_NOT_OK;
        } /* Valid passwd length has to be between 12-17 and length will be
             zero in case passwd is disabled */
        else if(((moca_config->password_length < MOCA_MIN_PASSWORD_LENGTH) &&
                (moca_config->password_length != 0))  ||
                (moca_config->password_length > MOCA_MAX_PASSWORD_LENGTH))
        {
           status = MOCA_STATUS_NOT_OK;
        }
        MOCA_LOG_INFO(("\n\t******* MOCA_ValidateConfigParams ********"
        "\n\tchannelFrequency:   %lu"
        "\n\tenableBridging:     %u"
        "\n\tpasswordLength:     %lu"
        "\n\t*************************",
        moca_config->lof,
        moca_config->bridge_status,
        moca_config->password_length));
    }
    else
    {
        status = MOCA_STATUS_INVALID_PARAMS;
    }
    MOCA_LOG_FN_EXIT(("status: %d",status));
    return status;
}

/*******************************************************************************
 *  Function Name : MOCA_IsValidChannelFrequency
 *  Description   : This function validates the frequency against the given Band.
 *  Parameters    : channelFrequency - Frequency value read from config file
 *  Returns       : True - In case given frequency falls in the given BAND frequency range
                        False - In case given frequency is outside if the given BAND frequency range
 ******************************************************************************/

BOOLEAN MOCA_IsValidChannelFrequency(uint32_t channelFrequency)
{
    BOOLEAN isfreqInSetBand = FALSE;

    MOCA_LOG_FN_ENTRY("MOCA_IsValidChannelFrequency");

    switch(f_mocaConfig.xmoca_config.operatingBand)
    {
        case XMOCA_FREQUENCY_BAND_E:
            if( channelFrequency == XMOCA_CHANNEL_FREQUENCY_525MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_550MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_575MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_600MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_625MHZ)
            {
                isfreqInSetBand = TRUE;
            }
            break;
        case XMOCA_FREQUENCY_BAND_F:
            if( channelFrequency == XMOCA_CHANNEL_FREQUENCY_675MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_700MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_725MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_750MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_775MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_800MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_825MHZ ||
                channelFrequency == XMOCA_CHANNEL_FREQUENCY_850MHZ)
            {
                isfreqInSetBand = TRUE;
            }
            break;
        default:
            MOCA_LOG_ERROR(("Invalid MOCA Operating Band is set "));
            break;
    }

    MOCA_LOG_FN_EXIT(("isfreqInSetBand: %d",isfreqInSetBand));
    return isfreqInSetBand;
}

