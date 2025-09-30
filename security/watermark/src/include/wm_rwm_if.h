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

#ifndef _WM_RWM_IF_H
#define _WM_RWM_IF_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

WM_STATUS WmRwm_IF_HandleInitCompleted(void);

WM_STATUS WmRwm_IF_GetImageInfo(uint32_t pres_id, uint8_t* img_ptr, uint32_t* p_img_comp_size);

WM_STATUS WmRwm_IF_GetPresentationID(uint8_t* buff, uint32_t buff_length, uint32_t* bytes_copied);

WM_STATUS WmRwm_IF_GetImagePropertiesInfo(uint32_t pres_id, WM_RWM_IMAGE_PROP* prop_data);

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _WM_RWM_IF_H */

