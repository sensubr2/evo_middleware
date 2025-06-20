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
  * systemui_anim.c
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

#ifdef FEATURE_ANIMAGIK
#include "axtype.h"
#include "axaniminterface.h"
#include "dv3animhost.h"
#endif

#include "systemui_configurations.h"
#include "systemui_render.h"
#include "systemui_util.h"
#include "systemui_anim.h"
#include "systemui_logger.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"
#endif /* SAFEC_LIB_SUPPORT */

#ifdef FEATURE_ANIMAGIK
#define ANIMATION_FPS    24
#define ANIMATION_BG_COLOR  0x00000000
#define ANIMAGIK_INPUT_IMAGE_SIZE   sizeof(AX_IMAGE_STRUCT)
#define ANIMAGIK_INVALID_ANIM_TAG   NULL
#define INVALID_ANIM_CLIENT_HANDLE  NULL
#define INVALID_ANIMATOR    NULL

typedef struct _systemui_animation_
{
    AX_IMAGE_STRUCT *frame_cfg;
    AX_EFFECT_LIST effect_list;
    AX_ANIMATOR tag;
    void *plane_id;
    BOOLEAN is_created;
    SHORT no_frames;
    BOOLEAN is_animation_on;
}SYSTEMUI_Animation;

static SYSTEMUI_Animation f_sys_anim;

static STATUS CreateAnimationPlane(void  **plane_id, ULONG x_pos, ULONG y_pos, ULONG planeWidth, ULONG planeHeight);
static STATUS CreateAnimagikAnimation(ULONG x_pos, ULONG y_pos, ULONG width, ULONG height);
static STATUS CreateAnimation(LONG x_pos, LONG y_pos, ULONG width, ULONG height);
static STATUS ShowAnimation(void);
static STATUS HideAnimation(void);

STATUS SYSTEMUIANIM_Create(void)
{
    STATUS status = ERROR;
    DavinciCanvas *canvas = NULL;
    SHORT loop = 0;
    LONG height = 0, width = 0;
    SYSTEMUI_CONFIGURATION * settings_config = NULL;
    UBYTE *image_data = NULL;
    LONG file_size = 0;
    int32_t error_code = ERR_DAVINCI_FAILED;

    EPGE_ENTRY_DBG(("SYSTEMUIANIM_Create"));
    settings_config = SYSTEMUI_GetUXSettings();

    if ((settings_config->is_anim_enabled == FALSE)
                    || (f_sys_anim.is_created == TRUE))
    {
        EPGE_ERROR_DBG(("SYSTEMUIANIM_Create Animation not enabled/Created is_anim_enabled[%d] is_created[%d]",
                                settings_config->is_anim_enabled,
                                f_sys_anim.is_created));
        EPGE_EXIT_DBG(("SYSTEMUIANIM_Create"));
        return OK;
    }

    f_sys_anim.frame_cfg = APIMalloc(ANIMAGIK_INPUT_IMAGE_SIZE * settings_config->anim_config.total_no_image);
    if (f_sys_anim.frame_cfg == NULL)
    {
        EPGE_ERROR_DBG(("SYSTEMUIANIM_Create Allocation Failed"));
        EPGE_EXIT_DBG(("SYSTEMUIANIM_Create"));
        return status;
    }

    for (loop = 0; loop < settings_config->anim_config.total_no_image; loop++)
    {
        status = SYSTEMUIUTIL_GetImageData(settings_config->anim_config.image[loop].image_path, &image_data, (uint32_t *)&file_size);
        if ((status == ERR_DAVINCI_OK) && (image_data != NULL) && (file_size != 0))
        {
            if ((settings_config->anim_config.height != 0)
                    && (settings_config->anim_config.width != 0))
            {
                width = settings_config->anim_config.width;
                height = settings_config->anim_config.height;
            }

            error_code = APIDavinci_CreateCanvasFromImageData ((UBYTE *)"DYNAMIC_MEMORY", image_data, file_size, &canvas);
            if ((error_code == ERR_DAVINCI_OK) && (canvas != NULL))
            {
                APIDavinci_GetRealCanvasDimensions(canvas, &width, &height);
                f_sys_anim.frame_cfg[loop].bitmapWidth = (AX_INT16) width;
                f_sys_anim.frame_cfg[loop].bitmapHeight = (AX_INT16) height;
                f_sys_anim.frame_cfg[loop].pixelFormat = 0;
                f_sys_anim.frame_cfg[loop].bitmap = canvas;
                f_sys_anim.frame_cfg[loop].userData = NULL;
                f_sys_anim.frame_cfg[loop].inputRect.height = (AX_INT32)height;
                f_sys_anim.frame_cfg[loop].inputRect.width = (AX_INT32)width;
                f_sys_anim.frame_cfg[loop].inputRect.x = 0;
                f_sys_anim.frame_cfg[loop].inputRect.y = 0;
                f_sys_anim.no_frames++;
                f_sys_anim.is_created = TRUE;
            }
            else
            {
                EPGE_ERROR_DBG(("SYSTEMUIANIM_Create DV3 Failed icon[%s] image_data[0x%X] file_size[%d]",
                                        settings_config->anim_config.image[loop].image_path,
                                        image_data,
                                        file_size));
                status = ERROR;
            }
            APIFree(image_data);
        }
        else
        {
            EPGE_ERROR_DBG(("SYSTEMUIUTIL_GetImageData status[%d]", status));
        }
        image_data = NULL;
        file_size = 0;
    }

    if (f_sys_anim.is_created == TRUE)
    {
        status = CreateAnimation(-1, -1, width, height);
    }
    else
    {
        EPGE_ERROR_DBG(("Canvas not created f_sys_anim.is_created[%d]", f_sys_anim.is_created));
    }

    EPGE_EXIT_DBG(("SYSTEMUIANIM_Create"));

    return status;
}

STATUS SYSTEMUIANIM_Destroy(void)
{
    SYSTEMUI_CONFIGURATION *settings_config = NULL;
    SHORT loop = 0;
    STATUS status = OK;

    EPGE_ENTRY_DBG(("SYSTEMUIANIM_Destroy"));

    settings_config = SYSTEMUI_GetUXSettings();
    if (settings_config->is_anim_enabled == FALSE)
    {
        EPGE_ERROR_DBG(("SYSTEMUIANIM_Destroy Animation not enabled"));
        EPGE_EXIT_DBG(("SYSTEMUIANIM_Destroy"));
        return status;
    }

    if (f_sys_anim.frame_cfg != NULL)
    {
        for (loop = 0; loop < settings_config->anim_config.total_no_image; loop++)
        {
            status = APIDavinci_DestroyCanvas((DavinciCanvas **)&f_sys_anim.frame_cfg[loop].bitmap);
            EPGE_DBG(("APIDavinci_DestroyCanvas %d", status));
            f_sys_anim.frame_cfg[loop].bitmap = NULL;
        }

        if (f_sys_anim.plane_id != NULL)
        {
            if (APIDavinci_DestroyPlane(f_sys_anim.plane_id) != ERR_DAVINCI_OK)
            {
                EPGE_ERROR_DBG(("APIDavinci_DestroyPlane failed"));
            }
            f_sys_anim.plane_id = NULL;
        }

        APIFree(f_sys_anim.frame_cfg);
        f_sys_anim.frame_cfg = NULL;
        f_sys_anim.no_frames = 0;
    }
    f_sys_anim.is_created = FALSE;
    EPGE_EXIT_DBG(("SYSTEMUIANIM_Destroy"));
    return status;
}

STATUS SYSTEMUIANIM_SetVisible(BOOLEAN visibility)
{
    SYSTEMUI_CONFIGURATION *settings_config = NULL;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("SYSTEMUIANIM_SetVisible"));

    do /*Not a real loop*/
    {
        settings_config = SYSTEMUI_GetUXSettings();
        if (settings_config == NULL)
        {
            status = ERROR;
            EPGE_ERROR_DBG(("SYSTEMUIANIM_SetVisible SYSTEMUI_GetUXSettings failed"));
            break;
        }

        if ((settings_config->is_anim_enabled == FALSE) || (f_sys_anim.is_created == FALSE))
        {
            EPGE_ERROR_DBG(("SYSTEMUIANIM_SetVisible Animation not enabled or created is_anim_enabled [%d] is_created[%d]",
                            settings_config->is_anim_enabled,
                            f_sys_anim.is_created));
            status = OK;
            break;
        }

        if (visibility == TRUE)
        {
            status = ShowAnimation();
        }
        else
        {
            status = HideAnimation();
        }
    } while (0);
    EPGE_DBG(("SYSTEMUIANIM_SetVisible status[0x%X]", status));

    EPGE_EXIT_DBG(("SYSTEMUIANIM_SetVisible"));
    return status;
}

static STATUS CreateAnimationPlane(void  **plane_id, ULONG x_pos, ULONG y_pos, ULONG planeWidth, ULONG planeHeight)
{
    STATUS ret = ERROR;
    DavinciPlaneParams planeParam = {NULL};

    EPGE_ENTRY_DBG(("CreateAnimationPlane"));

    planeParam.name = (UBYTE *)"LOADING_PLANE";
    planeParam.visible = FALSE;
    planeParam.zOrder = 1;
    planeParam.type = PLANE_TYPE_COLOR;
    planeParam.globalAlpha = 255;
    planeParam.size.height = planeHeight;
    planeParam.size.width = planeWidth;

    /*blit the whole image*/
    planeParam.inputWindow.x= 0;
    planeParam.inputWindow.y = 0;
    planeParam.inputWindow.height = (SHORT) planeHeight;
    planeParam.inputWindow.width = (SHORT) planeWidth;

    /*to this viewport on the screen*/
    planeParam.outputWindow.x = (SHORT) x_pos;
    planeParam.outputWindow.y = (SHORT) y_pos;
    planeParam.outputWindow.height = (SHORT) planeHeight;
    planeParam.outputWindow.width = (SHORT) planeWidth;

    planeParam.appID = (void *)DAVINCI_APP_ID_UNFREEZABLE;
    planeParam.color = ANIMATION_BG_COLOR;

    if (APIDavinci_CreatePlane(&planeParam, plane_id) == ERR_DAVINCI_OK)
    {
        ret = OK;
    }

    EPGE_EXIT_DBG(("CreateAnimationPlane"));
    return ret;
}

static STATUS CreateAnimagikAnimation(ULONG x_pos, ULONG y_pos, ULONG width, ULONG height)
{
    STATUS status = ERROR;
    AX_EFFECT_LIST effect_list = {0};
    AX_BASIC_ANIMATION anim_obj = {0};
    AX_ANIMATION_CONFIGURATION config = {{0}};
    AX_CLIENT_HANDLE clientHandle = INVALID_ANIM_CLIENT_HANDLE;
    AX_ANIMATOR animator = INVALID_ANIMATOR;
    SYSTEMUI_Animation *anim_data = &f_sys_anim;
    void *plane_id = NULL;
    SYSTEMUI_CONFIGURATION *settings_config = NULL;

    EPGE_ENTRY_DBG(("CreateAnimagikAnimation"));

    settings_config = SYSTEMUI_GetUXSettings();
    if (settings_config == NULL)
    {
        EPGE_ERROR_DBG(("SYSTEMUIANIM_SetVisible SYSTEMUI_GetUXSettings failed"));
        return status;
    }

#ifdef SAFEC_LIB_SUPPORT
    memset_s(&config, (rsize_t)(sizeof(AX_ANIMATION_CONFIGURATION)),
        0, (rsize_t)(sizeof(AX_ANIMATION_CONFIGURATION)));
#else /* ! SAFEC_LIB_SUPPORT */
    memset(&config, 0, sizeof(AX_ANIMATION_CONFIGURATION));
#endif /* SAFEC_LIB_SUPPORT */

    config.outputStartX = 0;
    config.outputStartY = 0;
    config.outputWidth = width;
    config.outputHeight = height;
    config.duration = settings_config->anim_config.duration/(ANIMATION_FPS/(LONG)anim_data->no_frames);
    config.loopPlayMode = AX_LOOP_PLAY_FORWARD;
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.loopCount = 0;
    config.retainFrame = AX_FALSE;

    EPGE_DBG(("CreateAnimagikAnimation x[%d] y[%d] w[%d] h[%d]", x_pos, y_pos, width, height));

    do /*Not a real loop*/
    {
        if (CreateAnimationPlane(&plane_id, x_pos, y_pos, width, height) != OK)
        {
            EPGE_DBG(("CreateAnimation: Creating Animation plane Failed"));
            break;
        }

        config.dstImage = davinciAnimagik_ConvertPlaneToAnimImage(plane_id);
        if (AX_CreateEffectList(&effect_list) != AX_OK)
        {
            EPGE_DBG(("CreateAnimation: AX_CreateEffectList Failed"));
            APIDavinci_DestroyPlane(plane_id);
            break;
        }

        if (AX_SetMultiFrameEffect(effect_list, anim_data->frame_cfg,
                (AX_UINT32)anim_data->no_frames) != AX_OK)
        {
            EPGE_DBG(("CreateAnimation: AX_SetMultiFrameEffect Failed"));
            APIDavinci_DestroyPlane(plane_id);
            break;
        }

        if (AX_CreateBasicAnimation(&anim_obj) != AX_OK)
        {
            EPGE_DBG(("CreateAnimation: AX_CreateBasicAnimation Failed"));
            APIDavinci_DestroyPlane(plane_id);
            break;
        }

        config.listEffect = effect_list;
        if (AX_ConfigureBasicAnimation(anim_obj, config) != AX_OK)
        {
            EPGE_DBG(("CreateAnimation: AX_ConfigureBasicAnimation Failed"));

            AX_DisposeAnimObj(anim_obj);
            APIDavinci_DestroyPlane(plane_id);
            break;
        }

        if (daVinci3_GetAnimClient(DEFAULT_WINDOW_MANAGER_CLIENT_ID, &clientHandle) != ERR_DAVINCI_OK)
        {
            EPGE_DBG(("CreateAnimation: AXHost_CreateAnimationClient Failed"));

            AX_DisposeAnimObj(anim_obj);
            APIDavinci_DestroyPlane(plane_id);
            break;
        }

        if (AX_CreateAnimator(&animator, clientHandle, anim_obj) != AX_OK)
        {
            EPGE_DBG(("CreateAnimation: AX_CreateAnimator Failed"));

            AX_DisposeAnimObj(anim_obj);
            APIDavinci_DestroyPlane(plane_id);
            break;
        }

        anim_data->tag = animator;
        anim_data->effect_list = effect_list;
        anim_data->plane_id = plane_id;
        status = OK;
    } while(0);

    EPGE_DBG(("CreateAnimagikAnimation EXIT [%d]", status));
    EPGE_EXIT_DBG(("CreateAnimagikAnimation"));

    return status;
}

static STATUS CreateAnimation(LONG x_pos, LONG y_pos, ULONG width, ULONG height)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("CreateAnimation"));
    EPGE_DBG(("CreateAnimation: Creating Animation x[%d] y[%d] w[%d] h[%d]", x_pos, y_pos, width, height));

    if (x_pos < 0 || y_pos < 0)
    {
        /*position at the middle of the screen*/
        x_pos = (APIDavinci_GetCurrentOSDWidth() >> 1) - (width >> 1);
        y_pos = (APIDavinci_GetCurrentOSDHeight() >> 1) - (height >> 1);
    }
    status = CreateAnimagikAnimation(x_pos, y_pos, width, height);

    EPGE_EXIT_DBG(("CreateAnimation"));
    return status;
}

static STATUS ShowAnimation(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("ShowAnimation"));

    if (AX_StartAnimator(f_sys_anim.tag) == AX_OK)
    {
        status = APIDavinci_SetVisibility(f_sys_anim.plane_id, TRUE);

        EPGE_DBG(("ShowAnimation APIDavinci_SetVisibility status[0x%X] plane_id[0x%X]", status, f_sys_anim.plane_id));
    }
    EPGE_DBG(("ShowAnimation status[0x%X]", status));

    EPGE_EXIT_DBG(("ShowAnimation"));
    return status;
}

static STATUS HideAnimation(void)
{
    STATUS status = ERROR;

    EPGE_ENTRY_DBG(("HideAnimation"));

    APIDavinci_SetVisibility(f_sys_anim.plane_id, FALSE);

    if (AX_StopAnimator(f_sys_anim.tag) == AX_OK)
    {
        status = OK;
    }
    EPGE_DBG(("HideAnimation status[0x%X]", status));

    EPGE_EXIT_DBG(("HideAnimation"));
    return status;
}
#else
STATUS SYSTEMUIANIM_Create(void)
{
    return ILLEGAL_FEATURE;
}

STATUS SYSTEMUIANIM_Destroy(void)
{
    return ILLEGAL_FEATURE;
}

STATUS SYSTEMUIANIM_SetVisible(BOOLEAN visibility)
{
    return ILLEGAL_FEATURE;
}

#endif /* FEATURE_ANIMAGIK */

