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
  * systemui_configuration.h
  * ============================
  */

#ifndef __SYSTEMUI_CONFIGURATION_H__
#define __SYSTEMUI_CONFIGURATION_H__

#define SYSTEMUI_IMAGE_PATH_LEN 50
#define SYSTEMUI_DEFAULT_GLOBAL_ALPHA 255
#define SYSTEMUI_DEFAULT_SCREEN_TIMEOUT 10000
#define SYSTEMUI_DEFAULT_PBAR_BAR_COLOR 0xFFFF0000
#define SYSTEMUI_DEFAULT_PBAR_SELECT_COLOR 0xFF000000
#define SYSTEMUI_DEFAULT_MAX_VOLUME_LEVEL 100
#define SYSTEMUI_SECS_TO_MS 1000

#define SYSTEMUI_MUTE_PLANE "NSUI_MUTE_PLANE"
#define SYSTEMUI_VOLUME_PLANE "NSUI_VOL_PLANE"

#define INVALID_TIMER_ID 0xFFFFFFFF
#define SYSTEMUI_VOL_NO_IMAGE_PATH "/NDS/apps/systemui/volumeNum"

/* SystemUI render types */
typedef enum _SYSTEMUI_RENDER_TYPE
{
    SYSTEMUI_RENDER_TYPE_2D, /* Uses Native 2D rendering */
    SYSTEMUI_RENDER_TYPE_XEGL /* Uses Native XEGL rendering, Currently not supported */
} SYSTEMUI_RENDER_TYPE;

/* SystemUI display */
typedef enum _SYSTEMUI_DISPLAY_TYPE
{
    SYSTEMUI_DISPLAY_TYPE_IMAGE, /* Uses the support image types */
    SYSTEMUI_DISPLAY_TYPE_GLYPH /* Uses the font glyph details, Currently not supported */
} SYSTEMUI_DISPLAY_TYPE;

/* Volume progress Bar display type */
typedef enum _SYSTEMUI_VOLUME_DISPLAY_TYPE
{
    SYSTEMUI_VOLUME_DISPLAY_TYPE_HORIZONTAL, /* Display progress bar horizontaly */
    SYSTEMUI_VOLUME_DISPLAY_TYPE_VERTICAL /* Display progress bar vertically  */
} SYSTEMUI_VOLUME_DISPLAY_TYPE;

/* SystemUI configures the image location and its render condition */
typedef struct _SYSTEMUI_IMAGE
{
    UBYTE image_path[SYSTEMUI_IMAGE_PATH_LEN]; /*Path of the image file location*/
    SHORT render_condition;  /*
                              * On what condition it has to be rendered
                              * If -1, render immediately
                              */
} SYSTEMUI_IMAGE;

/* SystemUI configures to display the volume bar images at various steps */
typedef struct _SYSTEMUI_VOLUME_IMAGE_CONFIGS
{
    USHORT total_no_image;
    SYSTEMUI_IMAGE *images;
} SYSTEMUI_VOLUME_IMAGE_CONFIGS;

/* SystemUI configures to display the volume bar */
typedef struct _SYSTEMUI_VOLUME_DISPLAY_CONFIG
{
    SYSTEMUI_DISPLAY_TYPE display_type;
    union
    {
        SYSTEMUI_VOLUME_IMAGE_CONFIGS images;
    }cfg;
} SYSTEMUI_VOLUME_DISPLAY_CONFIG;

typedef struct _SYSTEMUI_LEVEL_DISPLAY_CONFIG
{
    BOOLEAN is_enabled;
    LONG x_pos;
    LONG y_pos;
} SYSTEMUI_LEVEL_DISPLAY_CONFIG;

/* SystemUI configures for volume bar template 1*/
typedef struct _SYSTEMUI_VOLUME_CONFIGURATION
{
    LONG x_pos;
    LONG y_pos;
    LONG width;
    LONG height;

    ULONG bar_color; /* Bar color in A8R8G8B8*/
    ULONG select_color; /* Select color in A8R8G8B8*/
    LONG max_volume_level; /* Used to compute the steps */

    ULONG bar_x_pos; /* Progress bar x pos */
    ULONG bar_y_pos; /* Progress bar y pos */
    ULONG bar_width; /* Progress bar width */
    ULONG bar_height; /* Progress bar height */
    SYSTEMUI_VOLUME_DISPLAY_TYPE type;
    ULONG global_alpha; /* Transparency of the volume bar */
    LONG timeout; /* Timeout of the volume bar */

    SYSTEMUI_IMAGE bg_image;
    SYSTEMUI_VOLUME_DISPLAY_CONFIG display_config;
    SYSTEMUI_LEVEL_DISPLAY_CONFIG level_display_config;
} SYSTEMUI_VOLUME_CONFIGURATION;

/* SystemUI configures for mute template 1*/
typedef struct _SYSTEMUI_MUTE_CONFIGURATION
{
    ULONG x_pos;
    ULONG y_pos;
    ULONG width;
    ULONG height;

    ULONG global_alpha; /* Transparency of the mute icon */
    LONG timeout; /* Timeout of the mute icon */

    SYSTEMUI_IMAGE bg_image;
    SYSTEMUI_IMAGE icon;
} SYSTEMUI_MUTE_CONFIGURATION;

/* SystemUI configures for animation */
typedef struct _SYSTEMUI_ANIM_CONFIGURATION
{
    SYSTEMUI_IMAGE *image;
    USHORT width;
    USHORT height;
    USHORT duration;
    USHORT total_no_image;
} SYSTEMUI_ANIM_CONFIGURATION;

/* SystemUI configurations*/
typedef struct _SYSTEMUI_CONFIGURATION
{
    SYSTEMUI_RENDER_TYPE type;
    BOOLEAN is_anim_enabled;
    SYSTEMUI_VOLUME_CONFIGURATION vol_config;
    SYSTEMUI_MUTE_CONFIGURATION mute_config;
    SYSTEMUI_ANIM_CONFIGURATION anim_config;
} SYSTEMUI_CONFIGURATION;

STATUS SYSTEMUICONFIG_ParseDefaultConfig(SYSTEMUI_CONFIGURATION *config);
void SYSTEMUI_StopVolumeBarTimer(void);
STATUS SYSTEMUI_StartVolumebarTimer(void);
SYSTEMUI_CONFIGURATION * SYSTEMUI_GetUXSettings(void);
BOOLEAN SYSTEMUI_IsInitialized(void);

#endif /* __SYSTEMUI_CONFIGURATION_H__ */

