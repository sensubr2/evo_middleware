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
*  File Name           :  wm_rwm.h
*  Description         :  API's for accessing the RWM module           *
*..Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _WM_RWM_H
#define _WM_RWM_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

#define RWMX_IMAGE_ALPHA_LENGTH         1
#define RWMX_IMAGE_INDEX_LENGTH         4
#define RWMX_IMAGE_HEIGHT_LENGTH        4
#define RWMX_IMAGE_WIDTH_LENGTH         4
#define RWMX_IMAGE_FORMAT_LENGTH        1

/* As per the RWM design docs, the data_length of alpha is 1-byte, so set max as 255 */
#define RWM_VALIDATE_IMAGE_ALPHA_VALUE(a_value,err_val) {if(a_value > 255){err_val = WM_STATUS_INVALID_PARAMS;}}
#define RWM_VALIDATE_IMAGE_INDEX_VALUE(ii_value,err_val) //if((ii_value != current_idx) || (ii_value != current_idx + 1)) ii_value = 0
/* Currently RWM supports 720p image generation alone, so verified the value */
#define RWM_VALIDATE_IMAGE_HEIGHT_VALUE(h_value,err_val) {if(h_value != 720){err_val = WM_STATUS_INVALID_PARAMS;}}
#define RWM_VALIDATE_IMAGE_WIDTH_VALUE(w_value,err_val) {if(w_value != 1280){err_val = WM_STATUS_INVALID_PARAMS;}}
#define RWM_VALIDATE_IMAGE_FORMAT_VALUE(if_value,err_val) {if((if_value != RWMX_FORMAT_PNG) && (if_value != RWMX_FORMAT_PIXMAP)){err_val = WM_STATUS_INVALID_PARAMS;}}

#define RWM_WILDCARD_ENTRY          0xFFFFFFFF
typedef enum _wm_rwm_screen_type_
{
    RWM_SCREEN_TYPE_INVALID,
    RWM_SCREEN_TYPE_STB,
    RWM_SCREEN_TYPE_TRANSCODE,
    RWM_SCREEN_TYPE_MAX
}WM_RWM_SCREEN_TYPE;

typedef struct _wm_rwm_image_prop_
{
    uint32_t alpha;
    uint32_t image_index;
    uint32_t height;
    uint32_t width;
    uint32_t format;
}WM_RWM_IMAGE_PROP;

WM_STATUS WmRwm_PlaneInitCompleted(void);

WM_STATUS WmRwm_ProcessPresentationID(uint32_t event, void* payload, WM_PL_SYNC_RETURN* ret_pl);

WM_STATUS WmRwm_ProcessNewImageArrived(uint32_t event, void* payload);

WM_STATUS WmRwm_PostNewImageArrived(uint32_t pres_id);

WM_STATUS WmRwm_PostPresentationIdRequest(uint32_t xconnection, uint32_t* pres_id);

WM_STATUS WmRwm_EnableRapidWaterMarking(uint32_t   wm_new_state);

WM_STATUS WmRwm_DisableRapidWaterMarking(uint32_t   wm_new_state);

WM_STATUS WmRwm_TermWaterMarking(void);

WM_STATUS WmRwm_Restart(void);

WM_STATUS WmRWM_SetupRapidWatermarking(void);

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _WM_RWM_H */


