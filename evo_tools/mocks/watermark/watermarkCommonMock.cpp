/*
 * Copyright (c) Synamedia Limited 2025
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
 * watermarkCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for wm_api.h file. It uses Unique class object to handle C to CPP call transition.
 */

#include "watermarkCommonMock.h"

extern "C" {

/* Mock Function Implementation */
WM_STATUS WaterMark_Init(void)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_Init());
}
WM_STATUS WaterMark_Terminate(void)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_Terminate());
}
WM_STATUS WaterMark_API_Trigger_Wm(uint32_t param)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_Trigger_Wm(param));
}
WM_STATUS WaterMark_API_Enable_Wm(uint32_t param)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_Enable_Wm(param));
}
WM_STATUS WaterMark_API_Disable_Wm(uint32_t param)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_Disable_Wm(param));
}
WM_STATUS WaterMark_API_Notify_Time_Available(uint32_t param)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_Notify_Time_Available(param));
}
WM_STATUS WaterMark_API_GetPresentationID(uint8_t* buff, uint32_t buff_length, uint32_t* bytes_copied)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_GetPresentationID(buff, buff_length, bytes_copied));
}
WM_STATUS WaterMark_API_SetUniqueIdentifier(uint32_t unique_id)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_SetUniqueIdentifier(unique_id));
}
WM_STATUS WaterMark_API_CivolDynamicUpdate(uint8_t wm_index)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_CivolDynamicUpdate(wm_index));
}
WM_STATUS WaterMark_API_UpdateComponentStatus(void *payload)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_UpdateComponentStatus(payload));
}
WM_STATUS WaterMark_API_Set_Watermarking_Model(WM_MODEL new_wm_model)
{
    return (GetInstance<watermarkCommonMock>().WaterMark_API_Set_Watermarking_Model(new_wm_model));
}

}