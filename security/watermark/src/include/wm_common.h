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
*  File Name           :  wm_common.h
*  Description         :  API's for accessing the civolution module           *
*..Author              :  dchellam
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _WM_COMMON_H
#define _WM_COMMON_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

WATERMARK_STATE_INFO* GetWmStateInfo(void);

WM_STATUS WmCommon_ProcessResolutionChange(uint32_t event, void* payload);

/*initalization of the graphics part of watermark*/
WM_STATUS WmCommon_ProcessPlaneInit(uint32_t event, void* payload);

void* WmCommon_GetWmPlaneId(void);

WM_STATUS WmCommon_ProcessPlaneDestroy(uint32_t event, void* payload);

WM_MODEL WmCommonGetWatermarkingtype(void);

WM_STATUS WmCommon_ProcessInitCompleted(uint32_t event, void* payload);

WM_STATUS WmCommon_ProcessEnableWatermarking (uint32_t event, void* payload);

WM_STATUS WmCommon_ProcessDisableWatermarking (uint32_t event, void* payload);

WM_STATUS WmCommon_ProcessWmModelChange(uint32_t event, void* payload);

#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _WM_COMMON_H */

