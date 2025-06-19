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
  * systemui_render.c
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
#include "systemui_render.h"
#include "systemui_util.h"
#include "systemui_logger.h"

#define X_OFFSET_FOR_VOLUME_IMAGE 29
#define Y_OFFSET_FOR_VOLUME_IMAGE 28
#define VOLUME_LEVEL_IMAGE_PATH_LEN 128

static void* f_mute_plane_handle = NULL;
static void* f_volume_plane_handle = NULL;
static DavinciCanvas** f_volume_canvas = NULL;
static DavinciCanvas* f_volume_bg_canvas = NULL;
static DavinciCanvas* f_volume_level_no_canvas = NULL;
static DavinciCanvas* f_volume_plane_canvas = NULL;
static DavinciCanvas* f_mute_plane_canvas = NULL;
static ULONG f_volume_total_no_canvas = 0;

static void* CreatePlane(UBYTE* name, SHORT x, SHORT y, SHORT plane_width, SHORT plane_height, LONG global_alpha);
static STATUS ComputeHorizontalVolumePlane(SHORT volume_level);
static STATUS ComputeVerticalVolumePlane(SHORT volume_level);

static void* CreatePlane(UBYTE* name, SHORT x, SHORT y, SHORT plane_width, SHORT plane_height, LONG global_alpha)
{
    DavinciPlaneParams plane_param = {NULL};
    void  *plane_handle = NULL;

    EPGE_ENTRY_DBG(("CreatePlane"));
    EPGE_DBG(("CreatePlane name[%s] X[%d] Y[%d] width[%d] height[%d] galpha[%d]",
                            name, x, y, plane_width, plane_height, global_alpha));
    plane_param.name = name;
    plane_param.visible = FALSE;
    plane_param.type = PLANE_TYPE_SURFACE;
    plane_param.globalAlpha = SYSTEMUI_DEFAULT_GLOBAL_ALPHA;
    plane_param.size.height = plane_height;
    plane_param.size.width = plane_width;

    /*blit the whole image*/
    plane_param.inputWindow.x= 0;
    plane_param.inputWindow.y = 0;
    plane_param.inputWindow.height = plane_height;
    plane_param.inputWindow.width = plane_width;

    /*to this viewport on the screen*/
    plane_param.outputWindow.x = x;
    plane_param.outputWindow.y = y;
    plane_param.outputWindow.height = plane_height;
    plane_param.outputWindow.width = plane_width;

    plane_param.appID = (void *)DAVINCI_APP_ID_COVERT_FP;
    if (APIDavinci_CreatePlane(&plane_param, &plane_handle) != ERR_DAVINCI_OK)
    {
        plane_handle = NULL;
        EPGE_ERROR_DBG(("CreatePlane APIDavinci_CreatePlane Failed"));
    }
    EPGE_DBG(("CreatePlane name[%s] plane_handle[0x%X]",
                            name, plane_handle));
    EPGE_EXIT_DBG(("CreatePlane"));
    return plane_handle;
}

static STATUS ComputeHorizontalVolumePlane(SHORT volume_level)
{
    STATUS ret_status = ERROR;
    LONG canvas_width = 0;
    LONG plane_canvas_height = 0;
    LONG plane_canvas_width = 0;
    LONG canvas_height = 0;
    ULONG blit_param = 0;
    TAG image_tag = NULL;
    SYSTEMUI_CONFIGURATION * config = SYSTEMUI_GetUXSettings();
    LONG x_pos = config->vol_config.bar_x_pos;
    LONG y_pos = config->vol_config.bar_y_pos;
    LONG temp_width = 0;

    if (f_volume_plane_handle != NULL)
    {
        ret_status = APIDavinci_OnscreenLock(0);
        if (ret_status == OK)
        {
            if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_plane_canvas, &plane_canvas_width, &plane_canvas_height))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_plane_canvas"));
            }

            if (OK != APIDavinci_ClearRect(f_volume_plane_canvas, 0 ,0, plane_canvas_width, plane_canvas_height))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_ClearRect failed f_volume_plane_canvas"));
            }

            if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_bg_canvas, &canvas_width, &canvas_height))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_bg_canvas"));
            }

            if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas, 0, 0,
                                        plane_canvas_width - 1,
                                        plane_canvas_height - 1,
                                        f_volume_bg_canvas, 0, 0,
                                        canvas_width - 1,
                                        canvas_height - 1,
                                        (ULONG)blit_param,
                                        (ULONG)BLITMODE_NO_TRANSPARENT, &image_tag))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_Blit_Ext failed f_volume_plane_canvas"));
            }

            /*TODO: if f_volume_total_no_canvas is more than or less than 4, it needs to be handled */
            if (volume_level >= (config->vol_config.display_config.cfg.images.images[3].render_condition * 4))
            {
                if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_canvas[3],
                                        &canvas_width, &canvas_height))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_canvas[3]"));
                }

                if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas,
                                            x_pos, y_pos,
                                            x_pos + canvas_width - 1, y_pos + canvas_height - 1,
                                            f_volume_canvas[3], 0, 0,
                                            canvas_width - 1,
                                            canvas_height - 1,
                                            (ULONG)blit_param, (ULONG)BLITMODE_TRANSPARENT_BLEND, &image_tag))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_Blit_Ext failed f_volume_canvas[3]"));
                }
            }
            else if (volume_level >= (config->vol_config.display_config.cfg.images.images[2].render_condition * 4))
            {
                if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_canvas[2], &canvas_width, &canvas_height))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_canvas[2]"));
                }

                if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas,
                                            x_pos, y_pos, x_pos + canvas_width - 1, y_pos + canvas_height - 1,
                                            f_volume_canvas[2], 0, 0,
                                            canvas_width - 1,
                                            canvas_height - 1,
                                            (ULONG)blit_param, (ULONG)BLITMODE_TRANSPARENT_BLEND, &image_tag))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_Blit_Ext failed f_volume_canvas[2]"));
                }
            }
            else if (volume_level >= (config->vol_config.display_config.cfg.images.images[1].render_condition * 4))
            {
                if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_canvas[1], &canvas_width, &canvas_height))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_canvas[1]"));
                }

                if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas,
                                           x_pos, y_pos, x_pos + canvas_width - 1, y_pos + canvas_height - 1,
                                            f_volume_canvas[1], 0, 0,
                                            canvas_width - 1,
                                            canvas_height - 1,
                                            (ULONG)blit_param, (ULONG)BLITMODE_TRANSPARENT_BLEND, &image_tag))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_Blit_Ext failed f_volume_canvas[1]"));
                }
            }
             else if (volume_level >= (config->vol_config.display_config.cfg.images.images[0].render_condition * 4))
            {
                if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_canvas[0], &canvas_width, &canvas_height))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_canvas[0]"));
                }

                if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas,
                                            x_pos, y_pos, x_pos + canvas_width - 1, y_pos + canvas_height - 1,
                                            f_volume_canvas[0], 0, 0,
                                            canvas_width - 1,
                                            canvas_height - 1,
                                            (ULONG)blit_param, (ULONG)BLITMODE_TRANSPARENT_BLEND, &image_tag))
                {
                    EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_Blit_Ext failed f_volume_canvas[0]"));
                }
            }

            if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_canvas[0], &canvas_width, &canvas_height))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_canvas[0]"));
            }

            if (OK != APIDavinci_SetBrushColorRGBA(f_volume_plane_canvas, config->vol_config.select_color))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_SetBrushColorRGBA failed f_volume_plane_canvas"));
            }

            if (OK != APIDavinci_FillRect(f_volume_plane_canvas,
                                        x_pos + canvas_width,
                                        y_pos+(canvas_height - (canvas_height/8))/2,
                                        config->vol_config.bar_width,
                                        canvas_height/8))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_FillRect failed bg"));
            }

            if (OK != APIDavinci_SetBrushColorRGBA(f_volume_plane_canvas, config->vol_config.bar_color))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_SetBrushColorRGBA failed bg color"));
            }

            temp_width = (volume_level*config->vol_config.bar_width)/config->vol_config.max_volume_level;

            if (OK != APIDavinci_FillRect(f_volume_plane_canvas,
                                    x_pos + canvas_width,
                                    y_pos + (canvas_height - (canvas_height/8))/2,
                                    temp_width >= config->vol_config.bar_width ? config->vol_config.bar_width : temp_width,
                                    canvas_height/8))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_FillRect failed fg"));
            }

            if (OK != APIDavinci_OnscreenUnlock())
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_OnscreenUnlock failed"));
            }
        }
    }

    return ret_status;
}

static STATUS ComputeVerticalVolumePlane (SHORT volume_level)
{
    STATUS ret_status = ERROR;
    LONG canvas_width = 0;
    LONG plane_canvas_height = 0;
    LONG plane_canvas_width = 0;
    LONG canvas_height = 0;
    ULONG blit_param = 0;
    TAG image_tag = NULL;
    SYSTEMUI_CONFIGURATION * config = SYSTEMUI_GetUXSettings();
    LONG x_pos = config->vol_config.bar_x_pos;
    LONG y_pos = config->vol_config.bar_y_pos;
    LONG temp_height = 0;
    UBYTE vol_num_img_name_path[VOLUME_LEVEL_IMAGE_PATH_LEN] = {0};
    int32_t loop_count;
    DavinciCanvas *temp_canvas;
    UBYTE *image_data = NULL;
    ULONG file_size = 0;

    if (f_volume_plane_handle != NULL)
    {
        ret_status = APIDavinci_OnscreenLock(0);
        if (ret_status == OK)
        {
            if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_plane_canvas, &plane_canvas_width, &plane_canvas_height))
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_GetRealCanvasDimensions failed f_volume_plane_canvas"));
            }

            EPGE_DBG(("APIDavinci_GetRealCanvasDimensions f_volume_plane_canvas W:[%d] H:[%d]", plane_canvas_width,plane_canvas_height));
            if (OK != APIDavinci_ClearRect(f_volume_plane_canvas, 0 ,0, plane_canvas_width, plane_canvas_height))
            {
                EPGE_ERROR_DBG(("APIDavinci_ClearRect failed f_volume_plane_canvas"));
            }

            if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_bg_canvas, &canvas_width, &canvas_height))
            {
                EPGE_ERROR_DBG(("APIDavinci_GetRealCanvasDimensions failed f_volume_bg_canvas"));
            }

            EPGE_DBG(("f_volume_bg_canvas W:[%d] H:[%d]", canvas_width, canvas_height));

            /*Blit main background image on to plane*/
            if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas,
                                          0, 0, plane_canvas_width - 1, plane_canvas_height - 1,
                                          f_volume_bg_canvas,
                                          0, 0, canvas_width - 1, canvas_height - 1,
                                         (ULONG)blit_param,
                                         (ULONG)BLITMODE_NO_TRANSPARENT, &image_tag))
            {
                EPGE_ERROR_DBG(("APIDavinci_Blit_Ext failed f_volume_plane_canvas"));
            }

            if (OK != APIDavinci_SetBrushColorRGBA(f_volume_plane_canvas, config->vol_config.bar_color))
            {
                EPGE_ERROR_DBG(("APIDavinci_SetBrushColorRGBA failed bg color"));
            }

            if (OK != APIDavinci_FillRect(f_volume_plane_canvas,
                                          config->vol_config.bar_x_pos,
                                          config->vol_config.bar_y_pos,
                                          config->vol_config.bar_width,
                                          config->vol_config.bar_height))
            {
                EPGE_ERROR_DBG(("APIDavinci_FillRect failed for f_volume_plane_canvas"));
            }

            /*Fill rect*/
            if (OK != APIDavinci_SetBrushColorRGBA(f_volume_plane_canvas, config->vol_config.select_color))
            {
                EPGE_ERROR_DBG(("APIDavinci_SetBrushColorRGBA failed bg color"));
            }

            EPGE_DBG(("volume_level:[%d]", volume_level));
            /*Converting it to multiple for 4*/
            volume_level = (volume_level + 3) & ~0x03;
            EPGE_DBG(("SYSUIUXHDLR_ComputeVolumePlane after rounding off to muliple of 4 vol:[%d]", volume_level));

            temp_height = (volume_level * config->vol_config.bar_height)/config->vol_config.max_volume_level;
            EPGE_DBG(("temp_height[%d]", temp_height));
            if (OK != APIDavinci_FillRect(f_volume_plane_canvas,
                                          config->vol_config.bar_x_pos,
                                          config->vol_config.bar_y_pos + config->vol_config.bar_height - temp_height,
                                          config->vol_config.bar_width,
                                          temp_height))
            {
                 EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_FillRect failed fg"));
            }
            EPGE_DBG(("SYSUIUXHDLR_ComputeVolumePlane f_volume_plane_canvas fill rect X[%d] Y[%d] W:[%d] H:[%d]",
                                          config->vol_config.bar_x_pos,
                                          config->vol_config.bar_y_pos + config->vol_config.bar_height - temp_height,
                                          config->vol_config.bar_width,
                                          temp_height));


            /*Display volume image according to the level*/
            for (loop_count = 3; loop_count < config->vol_config.display_config.cfg.images.total_no_image; loop_count--)
            {
                if (volume_level >= (config->vol_config.display_config.cfg.images.images[loop_count].render_condition))
                {
                    temp_canvas = f_volume_canvas[loop_count];
                    EPGE_DBG(("SYSUIUXHDLR_ComputeVolumePlane loop_count[%d] vol[%d] canvas[%p]",loop_count, volume_level, temp_canvas));
                    break;
                }
            }

            if (OK != APIDavinci_GetRealCanvasDimensions(temp_canvas, &canvas_width, &canvas_height))
            {
                EPGE_ERROR_DBG(("APIDavinci_GetRealCanvasDimensions failed f_volume_canvas[3]"));
            }
            EPGE_DBG(("SYSUIUXHDLR_ComputeVolumePlane f_volume_canvas[3] W:[%d] H:[%d]", canvas_width, canvas_height));
            if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas,
                                          X_OFFSET_FOR_VOLUME_IMAGE,
                                          Y_OFFSET_FOR_VOLUME_IMAGE,
                                          X_OFFSET_FOR_VOLUME_IMAGE + canvas_width - 1,
                                          Y_OFFSET_FOR_VOLUME_IMAGE + canvas_height - 1,
                                          temp_canvas,
                                          0, 0, canvas_width - 1,canvas_height - 1,
                                         (ULONG)blit_param, (ULONG)BLITMODE_TRANSPARENT_BLEND, &image_tag))
            {
                EPGE_ERROR_DBG(("APIDavinci_Blit_Ext failed f_volume_canvas[3]"));
            }

            /*Blit volume no.*/
            if (config->vol_config.level_display_config.is_enabled == TRUE)
            {
                sprintf(vol_num_img_name_path, "%s_%d.png", SYSTEMUI_VOL_NO_IMAGE_PATH, volume_level);
                EPGE_DBG(("vol_num_img_name_path[%s]", vol_num_img_name_path));
                ret_status = SYSTEMUIUTIL_GetImageData(vol_num_img_name_path, &image_data, &file_size);
                if ((image_data != NULL) && (file_size != 0))
                {
                    int32_t error_code = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", image_data, file_size,
                                                                          &f_volume_level_no_canvas);
                    if (f_volume_level_no_canvas == NULL)
                    {
                        EPGE_ERROR_DBG(("APIDavinci_CreateCanvasFromImageData Failed f_volume_level_no_canvas image_data[0x%X] file_size[%d]",
                                                vol_num_img_name_path,
                                                image_data,
                                                file_size));

                        APIDavinci_DestroyPlane(f_volume_plane_handle);
                        f_volume_plane_handle = NULL;
                    }
                    APIFree(image_data);

                    if (OK != APIDavinci_GetRealCanvasDimensions(f_volume_level_no_canvas, &canvas_width, &canvas_height))
                    {
                        EPGE_ERROR_DBG(("APIDavinci_GetRealCanvasDimensions failed f_volume_level_no_canvas"));
                    }

                    EPGE_DBG(("SYSUIUXHDLR_ComputeVolumePlane f_volume_level_no_canvas W:[%d] H:[%d]", canvas_width, canvas_height));
                    if (OK != APIDavinci_Blit_Ext(f_volume_plane_canvas,
                                                  config->vol_config.level_display_config.x_pos ,
                                                  config->vol_config.level_display_config.y_pos,
                                                  config->vol_config.level_display_config.x_pos + canvas_width - 1,
                                                  config->vol_config.level_display_config.y_pos + canvas_height - 1,
                                                  f_volume_level_no_canvas,
                                                  0, 0, canvas_width - 1,canvas_height - 1,
                                                  (ULONG)blit_param, (ULONG)BLITMODE_TRANSPARENT_BLEND, &image_tag))
                    {
                        EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_Blit_Ext failed f_volume_level_no_canvas"));
                    }
               }
            }
            if (OK != APIDavinci_OnscreenUnlock())
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_ComputeVolumePlane APIDavinci_OnscreenUnlock failed"));
            }
        }
    }

    return ret_status;
}

STATUS SYSUIUXHDLR_PrepareMutePlane(SYSTEMUI_CONFIGURATION *config)
{
    int32_t error_code = ERR_DAVINCI_FAILED;
    UBYTE *image_data = NULL;
    ULONG file_size = 0;
    DavinciCanvas * icon_canvas = NULL;
    DavinciCanvas * bg_canvas = NULL;
    LONG canvas_width = 0;
    LONG canvas_height = 0;
    ULONG blit_param = 0;
    TAG image_tag = NULL;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SYSUIUXHDLR_PrepareMutePlane"));

    if ((config != NULL) && (f_mute_plane_handle == NULL))
    {
        status = SYSTEMUIUTIL_GetImageData(config->mute_config.bg_image.image_path, &image_data, &file_size);
        if ((image_data != NULL) && (file_size != 0))
        {
            error_code = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", image_data, file_size, &bg_canvas);
            if (bg_canvas != NULL)
            {
                APIDavinci_GetRealCanvasDimensions(bg_canvas, &canvas_width, &canvas_height);

                f_mute_plane_handle = CreatePlane(SYSTEMUI_MUTE_PLANE,
                                                            config->mute_config.x_pos,
                                                            config->mute_config.y_pos,
                                                            canvas_width,
                                                            canvas_height,
                                                            config->mute_config.global_alpha);
                if (f_mute_plane_handle != NULL)
                {
                    error_code = APIDavinci_CreateCanvas(SYSTEMUI_MUTE_PLANE,
                                                0,
                                                0,
                                                canvas_width,
                                                canvas_height,
                                                &f_mute_plane_canvas);
                    if ( error_code != ERR_DAVINCI_OK)
                    {
                        APIDavinci_DestroyPlane(f_mute_plane_handle);
                        f_mute_plane_handle = NULL;

                        APIDavinci_DestroyCanvas(&bg_canvas);
                        bg_canvas = NULL;
                        return error_code;
                    }
                }
                else
                {
                    APIDavinci_DestroyPlane(f_mute_plane_handle);
                    f_mute_plane_handle = NULL;

                    APIDavinci_DestroyCanvas(&bg_canvas);
                    bg_canvas = NULL;
                    error_code = ERR_DAVINCI_NOMEM;
                    return error_code;
                }

                status = APIDavinci_Blit_Ext(f_mute_plane_canvas, 0, 0,
                                            canvas_width - 1,
                                            canvas_height - 1,
                                            bg_canvas, 0, 0,
                                            canvas_width - 1,
                                            canvas_height - 1,
                                            (ULONG)blit_param, (ULONG)BLITMODE_NO_TRANSPARENT, &image_tag);
                APIDavinci_DestroyCanvas(&bg_canvas);
            }
            else
            {
                EPGE_ERROR_DBG(("CreatePlane_MutePlane DV3 Failed bg_image[%s] image_data[0x%X] file_size[%d]",
                                        config->mute_config.bg_image.image_path,
                                        image_data,
                                        file_size));
            }
            APIFree(image_data);
            image_data = NULL;
            file_size = 0;
        }
        else
        {
            EPGE_ERROR_DBG(("SYSUIUXHDLR_PrepareMutePlane SYSTEMUIUTIL_GetImageData Failed bg_image File[%s]",
                                    config->mute_config.bg_image.image_path));
            error_code = ERR_DAVINCI_IMAGE_DECODE;
            return error_code;
        }

        status = SYSTEMUIUTIL_GetImageData(config->mute_config.icon.image_path, &image_data, &file_size);
        if ((image_data != NULL) && (file_size != 0))
        {
            error_code = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", image_data, file_size, &icon_canvas);
            if (icon_canvas != NULL)
            {
                APIDavinci_GetRealCanvasDimensions(icon_canvas, &canvas_width, &canvas_height);
                status = APIDavinci_Blit_Ext(f_mute_plane_canvas, 0, (int)0,
                                            config->mute_config.width - 1,
                                            config->mute_config.height - 1,
                                            icon_canvas, 0, (int)0,
                                            (int)canvas_width - 1,
                                            (int)canvas_height - 1,
                                            (ULONG)blit_param, (ULONG)BLITMODE_TRANSPARENT_BLEND, &image_tag);

                APIDavinci_DestroyCanvas(&icon_canvas);
            }
            else
            {
                EPGE_ERROR_DBG(("CreatePlane_MutePlane DV3 Failed icon[%s] image_data[0x%X] file_size[%d]",
                                        config->mute_config.icon.image_path,
                                        image_data,
                                        file_size));
            }
            APIFree(image_data);
            image_data = NULL;
            file_size = 0;
        }
        else
        {
            EPGE_ERROR_DBG(("SYSUIUXHDLR_PrepareMutePlane SYSTEMUIUTIL_GetImageData Failed icon File[%s]",
                                    config->mute_config.icon.image_path));
            APIDavinci_DestroyPlane(f_mute_plane_handle);
            f_mute_plane_handle = NULL;

            APIDavinci_DestroyCanvas(&bg_canvas);
            bg_canvas = NULL;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SYSUIUXHDLR_PrepareMutePlane Already Plane Created f_mute_plane_handle[0x%X]", f_mute_plane_handle));
    }

    EPGE_EXIT_DBG(("SYSUIUXHDLR_PrepareMutePlane"));
    return OK;
}

STATUS SYSUIUXHDLR_PrepareVolumePlane(SYSTEMUI_CONFIGURATION *config)
{
    int32_t error_code = ERR_DAVINCI_FAILED;
    UBYTE *image_data = NULL;
    ULONG file_size = 0;
    LONG canvas_width = 0;
    LONG canvas_height = 0;
    STATUS status = ERROR;
    ULONG loop_count = 0;
    UBYTE *temp_path = NULL;

    EPGE_ENTRY_DBG(("SYSUIUXHDLR_PrepareVolumePlane"));

    if (config != NULL && f_volume_plane_handle == NULL)
    {
        f_volume_plane_handle = CreatePlane(SYSTEMUI_VOLUME_PLANE, config->vol_config.x_pos,
                                                    config->vol_config.y_pos,
                                                    config->vol_config.width,
                                                    config->vol_config.height,
                                                    config->vol_config.global_alpha);

        if (f_volume_plane_handle != NULL)
        {
            error_code = APIDavinci_CreateCanvas(SYSTEMUI_VOLUME_PLANE, 0, 0,
                                        config->vol_config.width,
                                        config->vol_config.height,
                                        &f_volume_plane_canvas);
            if ( error_code != ERR_DAVINCI_OK)
            {
                APIDavinci_DestroyPlane(f_volume_plane_handle);
                f_volume_plane_handle = NULL;
                return error_code;
            }

            status = SYSTEMUIUTIL_GetImageData(config->vol_config.bg_image.image_path, &image_data, &file_size);

            if ((image_data != NULL) && (file_size != 0))
            {
                error_code = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", image_data, file_size, &f_volume_bg_canvas);
                if (f_volume_bg_canvas == NULL)
                {
                    EPGE_ERROR_DBG(("CreatePlane_VolumePlane DV3 Failed bg_image[%s] image_data[0x%X] file_size[%d]",
                                            config->vol_config.bg_image.image_path,
                                            image_data,
                                            file_size));

                    APIDavinci_DestroyPlane(f_volume_plane_handle);
                    f_volume_plane_handle = NULL;
                }
                APIFree(image_data);
            }
            else
            {
                EPGE_ERROR_DBG(("SYSUIUXHDLR_PrepareVolumePlane SYSTEMUIUTIL_GetImageData Failed bg_image File[%s]",
                                        config->vol_config.bg_image.image_path));

                APIDavinci_DestroyPlane(f_volume_plane_handle);
                f_volume_plane_handle = NULL;
            }

            f_volume_total_no_canvas = config->vol_config.display_config.cfg.images.total_no_image;
            f_volume_canvas = (DavinciCanvas**) APIMalloc (sizeof(DavinciCanvas*) * f_volume_total_no_canvas);

            if (f_volume_canvas != NULL)
            {
                for (loop_count = 0; loop_count < config->vol_config.display_config.cfg.images.total_no_image; loop_count++)
                {
                    temp_path = config->vol_config.display_config.cfg.images.images[loop_count].image_path;

                    status = SYSTEMUIUTIL_GetImageData(temp_path, &image_data, &file_size);
                    if ((image_data != NULL) && (file_size != 0))
                    {
                        error_code = APIDavinci_CreateCanvasFromImageData("DYNAMIC_MEMORY", image_data, file_size, &f_volume_canvas[loop_count]);
                        if (f_volume_canvas[loop_count] != NULL)
                        {
                            APIDavinci_GetRealCanvasDimensions(f_volume_canvas[loop_count], &canvas_width, &canvas_height);
                        }
                        else
                        {
                            EPGE_ERROR_DBG(("CreatePlane_VolumePlane DV3 Failed bg_image[%s] image_data[0x%X] file_size[%d]",
                                                    temp_path, image_data, file_size));

                            APIDavinci_DestroyPlane(f_volume_plane_handle);
                            f_volume_plane_handle = NULL;
                        }
                        APIFree(image_data);
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("SYSUIUXHDLR_PrepareVolumePlane SYSTEMUIUTIL_GetImageData Failed bg_image File[%s]",
                                                temp_path));

                        APIDavinci_DestroyPlane(f_volume_plane_handle);
                        f_volume_plane_handle = NULL;
                    }
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("SYSUIUXHDLR_PrepareVolumePlane CreatePlane Failed"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("SYSUIUXHDLR_PrepareVolumePlane CreatePlane already created f_volume_plane_handle[0x%X]", f_volume_plane_handle));
    }

    EPGE_EXIT_DBG(("SYSUIUXHDLR_PrepareVolumePlane"));

    return status;
}

STATUS SYSUIUXHDLR_SetVisibleMutePlane(BOOLEAN visibility)
{
    STATUS ret_status = ERROR;

    EPGE_ENTRY_DBG(("SYSUIUXHDLR_SetVisibleMutePlane"));

    if (f_mute_plane_handle != NULL)
    {
        ret_status = APIDavinci_SetVisibility(f_mute_plane_handle, visibility);
    }

    EPGE_DBG(("SYSUIUXHDLR_SetVisibleMutePlane mute_plane_handle[0x%X] visibility[%d] ret_status[0x%X]",
                            f_mute_plane_handle, visibility, ret_status));

    EPGE_EXIT_DBG(("SYSUIUXHDLR_SetVisibleMutePlane"));
    return ret_status;
}

STATUS SYSUIUXHDLR_DestroyVolumePlane()
{
    ULONG loop_count = 0;

    EPGE_ENTRY_DBG(("SYSUIUXHDLR_DestroyVolumePlane"));

    for (loop_count = 0; loop_count < f_volume_total_no_canvas; loop_count++)
    {
        APIDavinci_DestroyCanvas(&f_volume_canvas[loop_count]);
        f_volume_canvas[loop_count] = NULL;
    }

    if (f_volume_canvas != NULL)
    {
        APIFree(f_volume_canvas);
        f_volume_canvas = NULL;
        f_volume_total_no_canvas = 0;
    }

    APIDavinci_DestroyCanvas(&f_volume_bg_canvas);
    f_volume_bg_canvas = NULL;

    APIDavinci_DestroyCanvas(&f_volume_plane_canvas);
    f_volume_plane_canvas = NULL;

    APIDavinci_DestroyPlane(f_volume_plane_handle);
    f_volume_plane_handle = NULL;

    EPGE_EXIT_DBG(("SYSUIUXHDLR_DestroyVolumePlane"));

    return OK;
}

STATUS SYSUIUXHDLR_DestroyMutePlane()
{
    EPGE_ENTRY_DBG(("SYSUIUXHDLR_DestroyMutePlane"));

    APIDavinci_DestroyCanvas(&f_mute_plane_canvas);
    f_mute_plane_canvas = NULL;

    APIDavinci_DestroyPlane(f_mute_plane_handle);
    f_mute_plane_handle = NULL;

    EPGE_EXIT_DBG(("SYSUIUXHDLR_DestroyMutePlane"));

    return OK;
}

STATUS SYSUIUXHDLR_ComputeVolumePlane(SHORT volume_level)
{
    STATUS ret_status = ERROR;
    SYSTEMUI_CONFIGURATION *config = SYSTEMUI_GetUXSettings();

    EPGE_ENTRY_DBG(("SYSUIUXHDLR_ComputeVolumePlane"));
    if(config->vol_config.type == SYSTEMUI_VOLUME_DISPLAY_TYPE_VERTICAL)
    {
        EPGE_DBG(("SYSUIUXHDLR_ComputeVolumePlane TYPE is VERTICAL"));
        ret_status = ComputeVerticalVolumePlane(volume_level);
    }
    else
    {
        EPGE_DBG(("SYSUIUXHDLR_ComputeVolumePlane TYPE is HORIZONTAL"));
        ret_status = ComputeHorizontalVolumePlane(volume_level);
    }

    EPGE_EXIT_DBG(("SYSUIUXHDLR_ComputeVolumePlane"));
    return ret_status;
}

STATUS SYSUIUXHDLR_DisplayVolumePlane(BOOLEAN visibility)
{
    STATUS status = ERROR;

    if (f_volume_plane_handle != NULL)
    {
        status = APIDavinci_SetVisibility(f_volume_plane_handle, visibility);
    }

    return status;
}


