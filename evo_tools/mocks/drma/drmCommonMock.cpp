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
 * drmCommonMock.cpp
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock Class and Test class for GTest L1 Test cases
    for DRM API's. It uses Unique class object to handle C to CPP call transition.
 */

#include "drmCommonMock.h"

extern "C" {

/* Mock Function Implementation */
VGC_DRM_STATUS VGC_DRM_Init(void)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_Init());
}

VGC_DRM_STATUS VGC_DRM_Term(void)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_Term());
}

VGC_DRM_STATUS VGC_DRM_SetObjectClientNotify(VGC_DRM_HANDLE obj_handle, VGC_DRM_ClientNotify *pNotify)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_SetObjectClientNotify(obj_handle, pNotify));
}

int32_t VGC_DRM_SetObjectInfoNotify(uint32_t obj_handle, VGC_DRM_ObjectInfoNotify *p_info_notification)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_SetObjectInfoNotify(obj_handle, p_info_notification));
}

VGC_DRM_STATUS VGC_DRM_SetObjectClientData(VGC_DRM_HANDLE obj_handle, void *client_data)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_SetObjectClientData(obj_handle, client_data));
}

VGC_DRM_STATUS VGC_DRM_GetObjectClientData(VGC_DRM_HANDLE obj_handle, void **p_client_data)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_GetObjectClientData(obj_handle, p_client_data));
}

VGC_DRM_STATUS VGC_DRM_License_CreateObject(VGC_DRM_HANDLE *obj_handle)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_CreateObject(obj_handle));
}

VGC_DRM_STATUS VGC_DRM_License_DestroyObject(VGC_DRM_HANDLE obj_handle)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_DestroyObject(obj_handle));
}

VGC_DRM_STATUS VGC_DRM_License_GetStatus(VGC_DRM_HANDLE obj_handle, uint32_t *status_flags, uint32_t *extended_status)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_GetStatus(obj_handle, status_flags, extended_status));
}

VGC_DRM_STATUS VGC_DRM_License_AssignSessionObject(VGC_DRM_HANDLE obj_handle, VGC_DRM_HANDLE session_obj_handle)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_AssignSessionObject(obj_handle, session_obj_handle));
}

VGC_DRM_STATUS VGC_DRM_License_Prepare(VGC_DRM_HANDLE obj_handle)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_Prepare(obj_handle));
}

VGC_DRM_STATUS VGC_DRM_License_SetAssetId(VGC_DRM_HANDLE obj_handle, uint8_t *asset_id)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetAssetId(obj_handle, asset_id));
}

VGC_DRM_STATUS VGC_DRM_License_SetOperation(VGC_DRM_HANDLE obj_handle, int32_t operation)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetOperation(obj_handle, operation));
}

VGC_DRM_STATUS VGC_DRM_License_SetTemplateId(VGC_DRM_HANDLE obj_handle, uint32_t id_type, uint32_t template_id)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetTemplateId(obj_handle, id_type, template_id));
}

VGC_DRM_STATUS VGC_DRM_License_SetExpirationDate(VGC_DRM_HANDLE obj_handle, uint32_t exp_date)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetExpirationDate(obj_handle, exp_date));
}

VGC_DRM_STATUS VGC_DRM_License_SetPackageType(VGC_DRM_HANDLE obj_handle, uint8_t pack_type)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetPackageType(obj_handle, pack_type));
}

VGC_DRM_STATUS VGC_DRM_License_SetDisplayProtectionInfo(VGC_DRM_HANDLE obj_handle, uint8_t protection_flags, uint8_t cgmsa_value)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetDisplayProtectionInfo(obj_handle, protection_flags, cgmsa_value));
}

VGC_DRM_STATUS VGC_DRM_License_SetBusinessRules(VGC_DRM_HANDLE obj_handle, uint8_t *buf, uint32_t length)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetBusinessRules(obj_handle, buf, length));
}

VGC_DRM_STATUS VGC_DRM_License_SetOfferInfo(VGC_DRM_HANDLE obj_handle, uint8_t *offer_packet, uint32_t pack_length)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetOfferInfo(obj_handle, offer_packet, pack_length));
}

VGC_DRM_STATUS VGC_DRM_License_SetToken(VGC_DRM_HANDLE obj_handle, uint32_t token_type, uint8_t *token, uint32_t token_length)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetToken(obj_handle, token_type, token, token_length));
}

VGC_DRM_STATUS VGC_DRM_License_SetLocalLicense(VGC_DRM_HANDLE obj_handle, uint8_t *local_license, uint32_t length)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetLocalLicense(obj_handle, local_license, length));
}

VGC_DRM_STATUS VGC_DRM_License_SetPartialLocalLicense(VGC_DRM_HANDLE obj_handle, const uint8_t *partial_license, uint32_t length)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetPartialLocalLicense(obj_handle, partial_license, length));
}

VGC_DRM_STATUS VGC_DRM_License_SetCaInfo(VGC_DRM_HANDLE obj_handle, uint8_t *ca_info, uint32_t length)
{
    return (GetInstance<drmCommonMock>().VGC_DRM_License_SetCaInfo(obj_handle, ca_info, length));
}

VGC_DRM_STATUS VGC_DRM_License_GetLocalLicenseLength(VGC_DRM_HANDLE obj_handle, uint32_t *length)
{
    return (GetInstance<DRMA_vgc_drmMock>().VGC_DRM_License_GetLocalLicenseLength(obj_handle, length));
}

|