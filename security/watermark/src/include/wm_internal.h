/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Watermark                                           *
*  Task/Module Name    :  Watermark API's
*  File Name           :  wm_api.h
*  Description         :  API's for internal use
*  Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _WM_INTERNAL_H
#define _WM_INTERNAL_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
/* ZORDER value specifies the order of the plane within the watermark graphics client.
     Since we are using only one WM plane, we give it as zero */
#define WM_PLANE_ZORDER                         (0)
#define WM_PLANE_GLOBAL_ALPHA                   (255) /* default global alpha value is MAX:255  */
#define WM_PLANE_VISIBLE                        (true)
#define WM_PLANE_PLANETYPE                      (PLANE_TYPE_SURFACE) /* 1:PLANE_TYPE_SURFACE */

/* Faced the RWM watermark image artifacts on EPG screen, that would be more visible for the hackers to hack it. So to avoid this created separate client for
 * watermark and moved the z-order of watermark client to be behind EPG client. Civolution watermarking plane still be front of EPG plane, as there is
 * no wm artifacts found. */
#define WM_PLANE_APP_ID_FOR_RWM                 DAVINCI_APP_ID_WATERMARK_CLIENT_1 /* wm plane will be behind epg plane during composition */
#define WM_PLANE_APP_ID_FOR_CIVOLUTION          DAVINCI_APP_ID_WATERMARK_CLIENT_2 /* wm plane will be front of epg plane during composition */
#define WM_ONSCREEN_PLANE_NAME                  "WM_ONSCREEN_PLANE" /*Plane Name*/

#ifdef CIVOL_WATER_MARKING_USED
#define WM_BLIT_PARAM_MEM_BYTESPERPIXEL         (1)
#define WM_BLIT_PARAM_MEM_PIXELFORMAT           (DAVINCI_PIXEL_FORMAT_CLUT8) /* 1:DAVINCI_PIXEL_FORMAT_CLUT8 */
#endif/* CIVOL_WATER_MARKING_USED */

#if defined RWM_WATER_MARKING_USED
#define WM_BLIT_PARAM_MEM_BYTESPERPIXEL_BLIT_MODE      (4)
#define WM_BLIT_PARAM_MEM_PIXELFORMAT_ARGB32           (DAVINCI_PIXEL_FORMAT_ARGB32_PACKED) /* 2:DAVINCI_PIXEL_FORMAT_ARGB32_PACKED */
#endif /* RWM_WATER_MARKING_USED */

#define WM_BLIT_PARAM_BLITMODE                  (4)
#define WM_BLIT_PARAM_BLITPARAM                 (0)
#define WM_OVERLAY_PARAM_FORMAT                 (1)
#define WM_PALETTE_SIZE                         (1024)          /*palette size  */
#define WM_BLIT_PARAM_SRC_BFR                   DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM /*buffer type */
#define WM_BLIT_PARAM_DEST_BFR                  DAVINCI_BUFFER_TYPE_CANVAS

#define WM_CONVERT_MS_TO_MICS                    (1000)          /* 12.5Hz watermark update means once every 80000 microseconds.*/
#define WM_SURFACE_UPDATE_TIMEWRAP               (64000000)      /* 64 Secs Timewrap */
#define WM_DEFAULT_TIME_CODE                     (0x52b2f4d8)    /* default timecode is set till bootup time gets */

/* The below the bit mask defines for the state variable(WATERMARK_STATE).
   Use SET and RESET macro's to operate different status */
#define WM_STATE_CONFIGURED                (0x00000001)     /* 0-bit :: 1-configured, 0-idle : watermark instance */
#define WM_STATE_AWAITING_UNIQUE_ID        (0x00000002)     /* 1-bit :: 1-awating, 0-updated : unique ID */
#define WM_STATE_ENABLED_BY_SELF           (0x00000004)     /* 2-bit :: 1-enabled, 0-disabled : Internal status */
#define WM_STATE_ENABLED_BY_USER           (0x00000008)     /* 3-bit :: 1-enabled, 0-disabled : User status */

/* SET & RESET Macros to operate state variable */
#define WM_STATE_SET(_VAR_, _STATE_)                (_VAR_ = (_VAR_ | _STATE_))
#define WM_STATE_RESET(_VAR_, _STATE_)              (_VAR_ = (_VAR_ & ( ~ _STATE_)))

/* IS SET Macros to validate state variable */
#define WM_STATE_IS_SET(_VAR_, _STATE_)             (_VAR_&_STATE_)

/*******************************************************************************
 *                            Typedef enumerations                             *
 ******************************************************************************/

/*******************************************************************************
 *                            Typedefs                                         *
 ******************************************************************************/
typedef uint32_t        WATERMARK_STATE;

/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

typedef struct _watermark_state_info_
{
    int32_t         scrn_width;            /* screen width */
    int32_t         scrn_height;           /* screen height */
    void*           h_plane_id;            /* plane ID*/
    DavinciCanvas*  dest_canvas;           /* destination canvas */
    bool            is_plane_initialized;  /* whether the planeis created and initialized or not*/
    WATERMARK_STATE wm_state;              /* Watermark state holder, enum */
    WM_MODEL        wm_type;               /* Plane created for watermark type*/
} WATERMARK_STATE_INFO;

#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /*_WM_INTERNAL_H */

