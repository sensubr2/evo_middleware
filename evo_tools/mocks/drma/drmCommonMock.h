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
 * drmCommonMock.h
 * ============================
 *
 * @Author - GitHub Copilot
 * @Created date - 27-06-2025
 *
 * @brief This file contains the Mock class header file for GTest L1 Test cases
    for vgc_drm.h file. It uses Unique class object to handle C to CPP call transition.
 */

#ifndef DRM_MOCK_HEADER
#define DRM_MOCK_HEADER

#include <gtest/gtest.h>
#include <gmock/gmock.h>
#include <iostream>
#include "EvoMockBase.h"

#ifdef __cplusplus
extern "C" {
#endif

#include "vgc_drm.h"

#ifdef __cplusplus
}
#endif

using namespace ::testing;

/**
 * @class drmCommonMock
 * @brief Mock class for all public APIs in vgc_drm.h
 */
class drmCommonMock : public EvoModuleMock
{
public:
    virtual ~drmCommonMock(){}

    // Mock APIs for vgc_drm.h public functions
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_Init, (), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_Term, (), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_SetObjectClientNotify, (VGC_DRM_HANDLE obj_handle, VGC_DRM_ClientNotify *pNotify), ());
    MOCK_METHOD(int32_t, VGC_DRM_SetObjectInfoNotify, (uint32_t obj_handle, VGC_DRM_ObjectInfoNotify *p_info_notification), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_SetObjectClientData, (VGC_DRM_HANDLE obj_handle, void *client_data), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_GetObjectClientData, (VGC_DRM_HANDLE obj_handle, void **p_client_data), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_CreateObject, (VGC_DRM_HANDLE *obj_handle), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_DestroyObject, (VGC_DRM_HANDLE obj_handle), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_GetStatus, (VGC_DRM_HANDLE obj_handle, uint32_t *status_flags, uint32_t *extended_status), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_AssignSessionObject, (VGC_DRM_HANDLE obj_handle, VGC_DRM_HANDLE session_obj_handle), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_Prepare, (VGC_DRM_HANDLE obj_handle), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetAssetId, (VGC_DRM_HANDLE obj_handle, uint8_t *asset_id), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetOperation, (VGC_DRM_HANDLE obj_handle, int32_t operation), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetTemplateId, (VGC_DRM_HANDLE obj_handle, uint32_t id_type, uint32_t template_id), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetExpirationDate, (VGC_DRM_HANDLE obj_handle, uint32_t exp_date), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetPackageType, (VGC_DRM_HANDLE obj_handle, uint8_t pack_type), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetDisplayProtectionInfo, (VGC_DRM_HANDLE obj_handle, uint8_t protection_flags, uint8_t cgmsa_value), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetBusinessRules, (VGC_DRM_HANDLE obj_handle, uint8_t *buf, uint32_t length), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetOfferInfo, (VGC_DRM_HANDLE obj_handle, uint8_t *offer_packet, uint32_t pack_length), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetToken, (VGC_DRM_HANDLE obj_handle, uint32_t token_type, uint8_t *token, uint32_t token_length), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetLocalLicense, (VGC_DRM_HANDLE obj_handle, uint8_t *local_license, uint32_t length), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetPartialLocalLicense, (VGC_DRM_HANDLE obj_handle, const uint8_t *partial_license, uint32_t length), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_SetCaInfo, (VGC_DRM_HANDLE obj_handle, uint8_t *ca_info, uint32_t length), ());
    MOCK_METHOD(VGC_DRM_STATUS, VGC_DRM_License_GetLocalLicenseLength, (VGC_DRM_HANDLE obj_handle, uint32_t *length), ());
};

#endif /* DRM_MOCK_HEADER */