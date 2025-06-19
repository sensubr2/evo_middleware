/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * systemui_configparser.c
  * ============================
  */

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apihdtv.h"
#include "apidld.h"
#include "apievent.h"
#include "apiusrio.h"
#include "apirtc.h"
#include "apioig.h"
#include "apierror.h"
#include "apimodem.h"
#include "apinvram.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"
#include "content_util.h"
#include "ucos.h"

#include "systemutil_common.h"
#include "system_common.h"
#include "systemconfig.h"



/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/*msp header*/
#include "msptypes.h"
#include "mspif.h"
#include "api_upnp.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif

/* Girgit */
#include "gimtypes.h"

/*appmgr header files*/
#include "appmgr.h"
#include "appmgrevent.h"

/* AppEngine */
#include "appbase.h"
#include "states.h"
#include "parental.h"
#include "transportstream.h"
#include "istorage.h"
#include "data2ird.h"
#include "dvbsim.h"
#include "blocked.h"
#include "videoguard.h"
#include "context.h"
#include "system.h"

#include "systemui_configurations.h"
#include "systemui_logger.h"

static STATUS ParseMuteConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config);
static STATUS ParseVolumeBarConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config);
static STATUS ParseAnimationConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config);
static STATUS ParseVolumeLevelDisplayConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config);

#ifdef ENABLE_DEBUG_PRINT_CONFIGURATION
static void PrintMuteConfiguration(SYSTEMUI_CONFIGURATION *config);
static void PrintVolumeBarConfiguration(SYSTEMUI_CONFIGURATION *config);
static void PrintAnimationConfiguration(SYSTEMUI_CONFIGURATION *config);
#endif /* ENABLE_DEBUG_PRINT_CONFIGURATION */

STATUS SYSTEMUICONFIG_ParseDefaultConfig(SYSTEMUI_CONFIGURATION *config)
{
    SYSTEM_STATUS stat = SYSTEMCONFIG_STATUS_OK;
    SYSTEMCONFIG_HANDLE cfg_file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    STATUS ret_status = OK;

    do
    {
        if (config == NULL)
        {
            EPGE_ERROR_DBG(("SYSTEMUICONFIG_ParseDefaultConfig FAILED"));
            break;
        }
        /* initialize systemconfig API */
        stat = SYSTEMCONFIG_Init();

        if (stat != SYSTEMCONFIG_STATUS_OK)
        {
            EPGE_ERROR_DBG(("SYSTEMCONFIG_Init FAILED stat[0x%X]", stat));
            break;
        }

        /* open nativesystemui.cfg file */
        stat = SYSTEMCONFIG_OpenFile("nativesystemui.cfg", &cfg_file_handle);
        if (stat != SYSTEMCONFIG_STATUS_OK)
        {
            EPGE_ERROR_DBG(("SYSTEMUICONFIG_ParseDefaultConfig FAILED TO OPEN nativesystemui.cfg"));
            (void)SYSTEMCONFIG_Term();
            break;
        }

        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "NATIVE_SYSTEM_UI",
                                                                   "TYPE",
                                                                   &config->type))
        {
            EPGE_DBG(("SYSTEMUICONFIG_ParseDefaultConfig NATIVE_SYSTEM_UI TYPE[%d]",
                                                config->type));
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEMUICONFIG_ParseDefaultConfig FAILED NATIVE_SYSTEM_UI TYPE"));
            config->type = SYSTEMUI_RENDER_TYPE_2D;
        }

        ret_status = ParseVolumeBarConfiguration(cfg_file_handle, config);
        if (ret_status != OK)
        {
            EPGE_ERROR_DBG(("SYSTEMUICONFIG_ParseDefaultConfig ParseVolumeBarConfiguration FAILED"));
        }

        ret_status = ParseMuteConfiguration(cfg_file_handle, config);
        if (ret_status != OK)
        {
            EPGE_ERROR_DBG(("SYSTEMUICONFIG_ParseDefaultConfig ParseMuteConfiguration FAILED"));
        }

        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "NATIVE_SYSTEM_UI",
                                                                   "ANIM_ENABLED",
                                                                   &config->is_anim_enabled))
        {
            EPGE_DBG(("SYSTEMUICONFIG_ParseDefaultConfig ANIM_ENABLED[%d]",
                                                config->is_anim_enabled));
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEMUICONFIG_ParseDefaultConfig FAILED NATIVE_SYSTEM_UI ANIM_ENABLED"));
            config->is_anim_enabled = FALSE;
        }

        if (config->is_anim_enabled == TRUE)
        {
            ret_status = ParseAnimationConfiguration(cfg_file_handle, config);
            if (ret_status != OK)
            {
                EPGE_ERROR_DBG(("SYSTEMUICONFIG_ParseDefaultConfig ParseAnimationConfiguration FAILED"));
            }
        }

#ifdef ENABLE_DEBUG_PRINT_CONFIGURATION
        PrintMuteConfiguration(config);
        PrintVolumeBarConfiguration(config);

        if (config->is_anim_enabled == TRUE)
        {
            PrintAnimationConfiguration(config);
        }
#endif /* ENABLE_DEBUG_PRINT_CONFIGURATION */

        /* close config file */
        (void)SYSTEMCONFIG_CloseFile(cfg_file_handle);

        /* terminate systemconfig API */
        (void)SYSTEMCONFIG_Term();

    } while (0);

    return ret_status;
}

static STATUS ParseVolumeBarConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config)
{
    STATUS status = ERROR;
    uint32_t path_len = SYSTEMUI_IMAGE_PATH_LEN;
    SYSTEMUI_IMAGE *vol_images = NULL;
    uint32_t total_no_of_images = 0;
    uint32_t loop_count = 0;
    uint8_t vol_section_file_name[SYSTEMUI_IMAGE_PATH_LEN] = {0};

    EPGE_ENTRY_DBG(("ParseVolumeBarConfiguration"));
    do
    {
        /*NOT MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                "TYPE",
                                                &config->vol_config.type))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION TYPE[%d]", config->vol_config.type));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION TYPE not provided setting it to horizontal"));
            config->vol_config.type = SYSTEMUI_VOLUME_DISPLAY_TYPE_HORIZONTAL;
        }
        /*NOT MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "GLOBAL_ALPHA",
                                                                   (uint32_t *)&config->vol_config.global_alpha))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION GLOBAL_ALPHA[%d]",
                                                config->vol_config.global_alpha));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION GLOBAL_ALPHA"));
            config->vol_config.global_alpha = SYSTEMUI_DEFAULT_GLOBAL_ALPHA;
        }

        /*NOT MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "TIMEOUT_SEC",
                                                                   (uint32_t *)&config->vol_config.timeout))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION TIMEOUT_SEC[%d]",
                                                config->vol_config.timeout));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION TIMEOUT_SEC"));
            config->vol_config.timeout = SYSTEMUI_DEFAULT_SCREEN_TIMEOUT;
        }

        /*NOT MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "BAR_COLOR",
                                                                   &config->vol_config.bar_color))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION BAR_COLOR[0x%X]",
                                                config->vol_config.bar_color));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION BAR_COLOR"));
            config->vol_config.bar_color = SYSTEMUI_DEFAULT_PBAR_BAR_COLOR;
        }

        /*NOT MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "SELECT_COLOR",
                                                                   &config->vol_config.select_color))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION SELECT_COLOR[0x%X]",
                                                config->vol_config.select_color));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION SELECT_COLOR"));
            config->vol_config.select_color = SYSTEMUI_DEFAULT_PBAR_SELECT_COLOR;
        }

        /*MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "X",
                                                                   (uint32_t *)&config->vol_config.x_pos))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION X[%d]",
                                                config->vol_config.x_pos));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION X POS"));
            break;
        }

        /*MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "Y",
                                                                   (uint32_t *)&config->vol_config.y_pos))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION Y POS[%d]",
                                                config->vol_config.y_pos));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION Y POS"));
            break;
        }

        /*MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "WIDTH",
                                                                   (uint32_t *)&config->vol_config.width))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION WIDTH[%d]",
                                                config->vol_config.width));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION WIDTH"));
            break;
        }

        /*MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "HEIGHT",
                                                                   (uint32_t *)&config->vol_config.height))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION HEIGHT[%d]",
                                                config->vol_config.height));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION HEIGHT"));
            break;
        }

        /*MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                                "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                "BG_IMAGE",
                                                &path_len,
                                                (char *)config->vol_config.bg_image.image_path))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION BG_IMAGE[%s] Length[%d]",
                                                config->vol_config.bg_image.image_path,
                                                path_len));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION BG_IMAGE"));
            break;
        }

       /*MANDATORY*/
       if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                  "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                  "BAR_X_POS",
                                                                  (uint32_t *)&config->vol_config.bar_x_pos))
       {
           EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION BAR_X_POS[%d]",
                                               config->vol_config.bar_x_pos));
       }
       else
       {
           EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION BAR_X_POS"));
           break;
       }

       /*MANDATORY*/
       if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                  "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                  "BAR_Y_POS",
                                                                  (uint32_t *)&config->vol_config.bar_y_pos))
       {
           EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION BAR_Y_POS[%d]",
                                               config->vol_config.bar_y_pos));
       }
       else
       {
           EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION BAR_Y_POS"));
           break;
       }

       /*MANDATORY*/
       if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                  "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                  "BAR_WIDTH",
                                                                  (uint32_t *)&config->vol_config.bar_width))
       {
           EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION BAR_WIDTH[%d]",
                                               config->vol_config.bar_width));
       }
       else
       {
           EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION BAR_WIDTH"));
           break;
       }
       /*NOT MANDATORY*/
       if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                  "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                  "BAR_HEIGHT",
                                                                  (uint32_t *)&config->vol_config.bar_height))
       {
           EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION BAR_HEIGHT[%d]",
                                               config->vol_config.bar_height));
       }
       else
       {
           EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION BAR_HEIGHT"));
       }
       /*NOT MANDATORY*/
       if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                  "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                  "MAX_VOLUME_LEVEL",
                                                                  &config->vol_config.max_volume_level))
       {
           EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION MAX_VOLUME_LEVEL[%d]",
                                               config->vol_config.max_volume_level));
       }
       else
       {
           EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION MAX_VOLUME_LEVEL"));
           config->vol_config.max_volume_level = SYSTEMUI_DEFAULT_MAX_VOLUME_LEVEL;
       }

       /*NOT MANDATORY*/
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                   "TOTAL_NO_OF_IMAGE",
                                                                   &total_no_of_images))
        {
            EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION TOTAL_NO_OF_IMAGE[%d]",
                                                total_no_of_images));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION TOTAL_NO_OF_IMAGE"));
            total_no_of_images = 0;
            config->vol_config.display_config.cfg.images.total_no_image = total_no_of_images;
        }

        if (total_no_of_images > 0)
        {
            vol_images = (SYSTEMUI_IMAGE *) APIMalloc(sizeof(SYSTEMUI_IMAGE) * total_no_of_images);

            if (vol_images != NULL)
            {
                for (loop_count = 0; loop_count < total_no_of_images; loop_count++)
                {
#ifdef SAFEC_LIB_SUPPORT
                    memset_s(vol_section_file_name, (size_t)SYSTEMUI_IMAGE_PATH_LEN, 0, (size_t)SYSTEMUI_IMAGE_PATH_LEN);
#else
                    memset(vol_section_file_name, 0, (size_t)SYSTEMUI_IMAGE_PATH_LEN);
#endif /* SAFEC_LIB_SUPPORT */
                    snprintf(vol_section_file_name, (size_t)SYSTEMUI_IMAGE_PATH_LEN, "IMAGE_%d", loop_count);
                    path_len = SYSTEMUI_IMAGE_PATH_LEN;

                    if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                                            "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                            vol_section_file_name,
                                                            &path_len,
                                                            vol_images[loop_count].image_path))
                    {
                        EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION SEC[%s] val[%s] path_len[%d]",
                                                            vol_section_file_name,
                                                            vol_images[loop_count].image_path,
                                                            path_len));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION SEC[%s]",
                                                        vol_section_file_name));
                        APIFree(vol_images);
                        vol_images = NULL;
                        total_no_of_images = 0;
                        break;
                    }

                    snprintf(vol_section_file_name, SYSTEMUI_IMAGE_PATH_LEN, "IMAGE_%d_CONDITION", loop_count);

                    if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                               "VOLUME_BAR_SCREEN_CONFIGURATION",
                                                                               vol_section_file_name,
                                                                               (uint32_t *)&vol_images[loop_count].render_condition))
                    {
                        EPGE_DBG(("ParseVolumeBarConfiguration VOLUME_BAR_SCREEN_CONFIGURATION SEC[%s] val[%d]",
                                                            vol_section_file_name,
                                                            vol_images[loop_count].render_condition));
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("ParseVolumeBarConfiguration FAILED VOLUME_BAR_SCREEN_CONFIGURATION SEC[%s]",
                                                        vol_section_file_name));
                        APIFree(vol_images);
                        vol_images = NULL;
                        total_no_of_images = 0;
                        break;
                    }
                }

                config->vol_config.display_config.cfg.images.images = vol_images;
                config->vol_config.display_config.cfg.images.total_no_image = total_no_of_images;
            }
        }

        /*Fetch Volume Number*/
        ParseVolumeLevelDisplayConfiguration(cfg_file_handle, config);
        status = OK;
    } while(0);

    EPGE_DBG(("ParseVolumeBarConfiguration cfg_file_handle[0x%X] status[0x%X]", cfg_file_handle, status));

    EPGE_EXIT_DBG(("ParseVolumeBarConfiguration"));
    return status;
}

static STATUS ParseMuteConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config)
{
    STATUS status = ERROR;
    uint32_t path_len = SYSTEMUI_IMAGE_PATH_LEN;

    EPGE_ENTRY_DBG(("ParseMuteConfiguration"));

    do
    {
        /*NOT MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "MUTE_SCREEN_CONFIGURATION",
                                                                   "GLOBAL_ALPHA",
                                                                   &config->mute_config.global_alpha))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION GLOBAL_ALPHA[%d]",
                                                config->mute_config.global_alpha));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION GLOBAL_ALPHA"));
            config->mute_config.global_alpha = SYSTEMUI_DEFAULT_GLOBAL_ALPHA;
        }

        /*NOT MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "MUTE_SCREEN_CONFIGURATION",
                                                                   "TIMEOUT_SEC",
                                                                   &config->mute_config.timeout))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION TIMEOUT_SEC[%d]",
                                                config->mute_config.timeout));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION TIMEOUT_SEC"));
            config->mute_config.timeout = SYSTEMUI_DEFAULT_SCREEN_TIMEOUT;
        }

        /*MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "MUTE_SCREEN_CONFIGURATION",
                                                                   "X",
                                                                   &config->mute_config.x_pos))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION X[%d]",
                                                config->mute_config.x_pos));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION X POS"));
            break;
        }

        /*MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "MUTE_SCREEN_CONFIGURATION",
                                                                   "Y",
                                                                   &config->mute_config.y_pos))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION Y[%d]",
                                                config->mute_config.y_pos));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION Y POS"));
            break;
        }

        /*MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "MUTE_SCREEN_CONFIGURATION",
                                                                   "WIDTH",
                                                                   &config->mute_config.width))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION WIDTH[%d]",
                                                config->mute_config.width));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION WIDTH"));
            break;
        }

        /*MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "MUTE_SCREEN_CONFIGURATION",
                                                                   "HEIGHT",
                                                                   &config->mute_config.height))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION HEIGHT[%d]",
                                                config->mute_config.height));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION HEIGHT"));
            break;
        }

        /*MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                                "MUTE_SCREEN_CONFIGURATION",
                                                "BG_IMAGE",
                                                &path_len,
                                                config->mute_config.bg_image.image_path))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION BG_IMAGE[%s] path_len[%d]",
                                                config->mute_config.icon.image_path, path_len));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION BG_IMAGE"));
            break;
        }

        /*MANDATORY*/
        path_len = SYSTEMUI_IMAGE_PATH_LEN;
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                                "MUTE_SCREEN_CONFIGURATION",
                                                "ICON",
                                                &path_len,
                                                config->mute_config.icon.image_path))
        {
            EPGE_DBG(("ParseMuteConfiguration MUTE_SCREEN_CONFIGURATION ICON[%s] path_len[%d]",
                                                config->mute_config.icon.image_path, path_len));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseMuteConfiguration FAILED MUTE_SCREEN_CONFIGURATION ICON"));
            break;
        }
        status = OK;
    } while(0);

    EPGE_DBG(("ParseMuteConfiguration cfg_file_handle[0x%X] status[0x%X]", cfg_file_handle, status));

    EPGE_EXIT_DBG(("ParseMuteConfiguration"));

    return status;
}

static STATUS ParseAnimationConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config)
{
    STATUS status = ERROR;
    uint32_t path_len = SYSTEMUI_IMAGE_PATH_LEN;
    uint32_t loop = 0;
    uint8_t file_name[SYSTEMUI_IMAGE_PATH_LEN] = {0};

    EPGE_ENTRY_DBG(("ParseAnimationConfiguration"));

#ifdef FEATURE_ANIMAGIK
    daVinciAnimagik_CreateDefaultClient();
#endif /*FEATURE_ANIMAGIK*/

    do
    {
        /*NON MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "ANIM_CONFIGURATION",
                                                                   "ANIM_WIDTH",
                                                                   &config->anim_config.width))
        {
            EPGE_DBG(("ParseAnimationConfiguration ANIM_CONFIGURATION ANIM_WIDTH[%d]",
                                                config->anim_config.width));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseAnimationConfiguration FAILED ANIM_CONFIGURATION ANIM_WIDTH"));
            config->anim_config.width = 0;
        }

        /*NON MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "ANIM_CONFIGURATION",
                                                                   "ANIM_HEIGHT",
                                                                   &config->anim_config.height))
        {
            EPGE_DBG(("ParseAnimationConfiguration ANIM_CONFIGURATION ANIM_HEIGHT[%d]",
                                                config->anim_config.height));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseAnimationConfiguration FAILED ANIM_CONFIGURATION ANIM_HEIGHT"));
            config->anim_config.height = 0;
        }

        /*MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "ANIM_CONFIGURATION",
                                                                   "ANIM_DURATION",
                                                                   &config->anim_config.duration))
        {
            EPGE_DBG(("ParseAnimationConfiguration ANIM_CONFIGURATION ANIM_DURATION[%d]",
                                                config->anim_config.duration));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseAnimationConfiguration FAILED ANIM_CONFIGURATION ANIM_DURATION"));
            config->anim_config.duration = 1000;
        }

        /*MANDATORY*/
        if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "ANIM_CONFIGURATION",
                                                                   "TOTAL_NO_OF_ANIM_IMAGE",
                                                                   &config->anim_config.total_no_image))
        {
            EPGE_DBG(("ParseAnimationConfiguration ANIM_CONFIGURATION TOTAL_NO_OF_ANIM_IMAGE[%d]",
                                                config->anim_config.total_no_image));
        }
        else
        {
            EPGE_ERROR_DBG(("ParseAnimationConfiguration FAILED ANIM_CONFIGURATION TOTAL_NO_OF_ANIM_IMAGE"));
            break;
        }

        if (config->anim_config.total_no_image == 0)
        {
            EPGE_ERROR_DBG(("ParseAnimationConfiguration FAILED Invalid No Of Image"));
            break;
        }

        config->anim_config.image = (SYSTEMUI_IMAGE *) APIMalloc(sizeof(SYSTEMUI_IMAGE) * config->anim_config.total_no_image);

        if (config->anim_config.image == NULL)
        {
            EPGE_ERROR_DBG(("ParseAnimationConfiguration FAILED Allocation Failed"));
            break;
        }

        for (loop = 0; loop  < config->anim_config.total_no_image; loop++)
        {
#ifdef SAFEC_LIB_SUPPORT
            memset_s(file_name, (size_t)SYSTEMUI_IMAGE_PATH_LEN, 0, (size_t)SYSTEMUI_IMAGE_PATH_LEN);
#else
            memset(file_name, 0, (size_t)SYSTEMUI_IMAGE_PATH_LEN);
#endif /* SAFEC_LIB_SUPPORT */
            snprintf(file_name, (size_t)SYSTEMUI_IMAGE_PATH_LEN, "ANIM_IMAGE_%d", loop);
            path_len = SYSTEMUI_IMAGE_PATH_LEN;

            /*MANDATORY*/
            if (SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetStringValue(cfg_file_handle,
                                                    "ANIM_CONFIGURATION",
                                                    file_name,
                                                    &path_len,
                                                    config->anim_config.image[loop].image_path))
            {
                EPGE_DBG(("ParseAnimationConfiguration ANIM_CONFIGURATION file_name[%s] ANIM_IMAGE[%s] path_len[%d]",
                                                    file_name,
                                                    config->anim_config.image[loop].image_path,
                                                    path_len));
            }
            else
            {
                EPGE_ERROR_DBG(("ParseAnimationConfiguration FAILED MUTE_SCREEN_CONFIGURATION ANIM_IMAGE"));
                config->anim_config.total_no_image = 0;
                APIFree(config->anim_config.image);
                config->anim_config.image = NULL;
                break;
            }
        }

        status = OK;
    } while(0);

    EPGE_DBG(("ParseAnimationConfiguration cfg_file_handle[0x%X] status[0x%X]", cfg_file_handle, status));

    EPGE_EXIT_DBG(("ParseAnimationConfiguration"));

    return status;
}


static STATUS ParseVolumeLevelDisplayConfiguration(SYSTEMCONFIG_HANDLE cfg_file_handle, SYSTEMUI_CONFIGURATION *config)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ParseVolumeLevelDisplayConfiguration"));
    do
    {
        if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                   "VOLUME_LEVEL_CONFIGURATION",
                                                                   "DISPLAY_VOLUME_LEVEL",
                                                                   &config->vol_config.level_display_config.is_enabled))
        {
            EPGE_DBG(("VOLUME LEVEL[%d]", config->vol_config.level_display_config.is_enabled));
        }
        else
        {
            EPGE_ERROR_DBG(("FAILED DISPLAY_VOLUME_LEVEL DISPLAY_VOLUME_LEVEL"));
            config->vol_config.level_display_config.is_enabled = FALSE;
        }
        if (config->vol_config.level_display_config.is_enabled == TRUE)
        {
             /*MANDATORY*/
            if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                  "VOLUME_LEVEL_CONFIGURATION",
                                                                  "VOLUME_LEVEL_X_POS",
                                                                  (uint32_t *)&config->vol_config.level_display_config.x_pos))
            {
                EPGE_DBG(("VOLUME_LEVEL_CONFIGURATION VOLUME_LEVEL_X_POS[%d]", config->vol_config.level_display_config.x_pos));
            }
            else
            {
                EPGE_ERROR_DBG(("FAILED VOLUME_LEVEL_CONFIGURATION VOLUME_LEVEL_X_POS"));
                break;
            }
            /*MANDATORY*/
            if ( SYSTEMCONFIG_STATUS_OK == SYSTEMCONFIG_GetIntegerValue(cfg_file_handle,
                                                                  "VOLUME_LEVEL_CONFIGURATION",
                                                                  "VOLUME_LEVEL_Y_POS",
                                                                  (uint32_t *)&config->vol_config.level_display_config.y_pos))
            {
                EPGE_DBG(("VOLUME_LEVEL_CONFIGURATION VOLUME_LEVEL_Y_POS[%d]",
                                               config->vol_config.level_display_config.y_pos));
            }
            else
            {
                EPGE_ERROR_DBG(("FAILED VOLUME_LEVEL_CONFIGURATION VOLUME_LEVEL_Y_POS"));
                break;
            }
        }
        status = OK;
    } while(0);

    EPGE_DBG(("cfg_file_handle[0x%X] status[0x%X]", cfg_file_handle, status));

    EPGE_EXIT_DBG(("ParseVolumeLevelDisplayConfiguration"));

    return status;
}


#ifdef ENABLE_DEBUG_PRINT_CONFIGURATION
static void PrintMuteConfiguration(SYSTEMUI_CONFIGURATION *config)
{
    syslog(LOG_INFO, "PrintMuteConfiguration ICON [%s]", config->mute_config.icon.image_path);
    syslog(LOG_INFO, "PrintMuteConfiguration BG_IMAGE [%s]", config->mute_config.bg_image.image_path);

    syslog(LOG_INFO, "PrintMuteConfiguration height [%d]", config->mute_config.height);
    syslog(LOG_INFO, "PrintMuteConfiguration width [%d]", config->mute_config.width);
    syslog(LOG_INFO, "PrintMuteConfiguration Y[%d]", config->mute_config.y_pos);
    syslog(LOG_INFO, "PrintMuteConfiguration X [%d]", config->mute_config.x_pos);

    syslog(LOG_INFO, "PrintMuteConfiguration GLOBAL_ALPHA global_alpha[%d]", config->mute_config.global_alpha);
    syslog(LOG_INFO, "PrintMuteConfiguration TIMEOUT_SEC [%d]", config->mute_config.timeout);
}

static void PrintVolumeBarConfiguration(SYSTEMUI_CONFIGURATION *config)
{
    uint32_t loop_count = 0;

    syslog(LOG_INFO, "PrintVolumeBarConfiguration GLOBAL_ALPHA global_alpha[%d]", config->vol_config.global_alpha);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration TIMEOUT_SEC [%d]", config->vol_config.timeout);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration X [%d]", config->vol_config.x_pos);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration Y [%d]", config->vol_config.y_pos);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration width [%d]", config->vol_config.width);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration height [%d]", config->vol_config.height);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration BG_IMAGE [%s]", config->vol_config.bg_image.image_path);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration BAR_COLOR [0x%X]", config->vol_config.bar_color);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration SELECT_COLOR [0x%X]", config->vol_config.select_color);

    syslog(LOG_INFO, "PrintVolumeBarConfiguration BAR_X_POS [%d]", config->vol_config.bar_x_pos);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration BAR_Y_POS [%d]", config->vol_config.bar_y_pos);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration BAR_WIDTH [%d]", config->vol_config.bar_width);
    syslog(LOG_INFO, "PrintVolumeBarConfiguration MAX_VOLUME_LEVEL [%d]", config->vol_config.max_volume_level);

    for ( loop_count = 0; loop_count < config->vol_config.display_config.cfg.images.total_no_image; loop_count++ )
    {
        if (config->vol_config.display_config.cfg.images.images[loop_count].image_path)
        {
            syslog(LOG_INFO, "PrintVolumeBarConfiguration NAME[%d] image_path[%s]",
                            loop_count,
                            config->vol_config.display_config.cfg.images.images[loop_count].image_path);
        }
    }
}

static void PrintAnimationConfiguration(SYSTEMUI_CONFIGURATION *config)
{
    int32_t loop = 0;

    syslog(LOG_INFO, "PrintAnimationConfiguration WIDTH [%d]", config->anim_config.width);
    syslog(LOG_INFO, "PrintAnimationConfiguration HEIGHT [%d]", config->anim_config.height);
    syslog(LOG_INFO, "PrintAnimationConfiguration DURATION [%d]", config->anim_config.duration);
    syslog(LOG_INFO, "PrintAnimationConfiguration TOTAL_NO_OF_ANIM_IMAGE [%d]", config->anim_config.total_no_image);

    for (loop = 0; loop < config->anim_config.total_no_image; loop++)
    {
        syslog(LOG_INFO, "PrintAnimationConfiguration IMAGE [%s]", config->anim_config.image[loop].image_path);
    }
}

#endif /* ENABLE_DEBUG_PRINT_CONFIGURATION */

