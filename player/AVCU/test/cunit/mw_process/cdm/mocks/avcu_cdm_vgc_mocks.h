/*
   Copyright (c) Cisco 2016

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _AVCU_CDM_VGC_MOCKS_H_
#define _AVCU_CDM_VGC_MOCKS_H_

typedef struct AVCU_CDM_MOCK_VGC_CTRL_TAG
{
    /* return status */
    uint8_t  b_create_obj_status        : 1;
    uint8_t  b_set_service_status       : 1;
    uint8_t  b_prepare_service_status   : 1;
    uint8_t  b_destroy_obj_status       : 1;
    uint8_t  b_set_clearkey_status      : 1;
    uint8_t  b_unset_clearkey_status    : 1;
    uint8_t  b_hw_decrypt_status        : 1;

    uint8_t  b_create_obj_called        : 1;
    uint8_t  b_set_service_called       : 1;
    uint8_t  b_prepare_service_called   : 1;
    uint8_t  b_destroy_obj_called       : 1;
    uint8_t  b_set_clearkey_called      : 1;
    uint8_t  b_unset_clearkey_called    : 1;
    uint8_t  b_hw_decrypt_called        : 1;

} AVCU_CDM_MOCK_VGC_CTRL_TYPE;

extern AVCU_CDM_MOCK_VGC_CTRL_TYPE g_avcu_cdm_mock_vgc_drm_control;

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_InitCtrlData(void);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_Init(void);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_Term(void);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_CreateObject (VGC_DRM_HANDLE *obj_handle);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_SetService(VGC_DRM_HANDLE obj_handle, int32_t service);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_PrepareService(VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_DestroyObject (VGC_DRM_HANDLE obj_handle);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_SetClearKey(VGC_DRM_HANDLE obj_handle,
                                             VGC_DRM_ALGORITHM_TYPE algorithm,
                                             IN_ARRAY uint8_t const *p_clear_key,
                                             OUT uint32_t *p_key_handle);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_UnsetClearKey(VGC_DRM_HANDLE obj_handle, uint32_t key_handle);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_HardwareDecrypt(VGC_DRM_HANDLE obj_handle,
                                                uint32_t key_handle,
                                                IN_ARRAY uint8_t const *p_ciphertext,
                                                uint32_t ciphertext_len,
                                                IN_ARRAY uint8_t const iv[VGC_DRM_HARDENING_IV_SIZE],
                                                OUT_ARRAY uint8_t *p_cleartext);
VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_SetContentProperties(VGC_DRM_HANDLE obj_handle, 
                                                VGC_DRM_HARDENING_CONTENT_PARAMS* params);

#ifdef CDM_ENABLE_VGCDRM

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_Init(void);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_Term(void);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_SetObjectClientNotify(VGC_DRM_HANDLE obj_handle, VGC_DRM_ClientNotify *pNotify);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Init(void);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Term(void);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_CreateObject(OUT VGC_DRM_HANDLE *obj_handle);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_DestroyObject(VGC_DRM_HANDLE obj_handle);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_SetOperationNotify(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_OperationNotify* pNotify);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_AssignLicenseByIdentifier(VGC_DRM_HANDLE obj_handle, const uint8_t *lic_identifier, uint32_t length);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Prepare(VGC_DRM_HANDLE obj_handle);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Free(VGC_DRM_HANDLE obj_handle);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_GetStatus(VGC_DRM_HANDLE obj_handle, OUT uint32_t *status_flags, OUT uint32_t *reserved);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_GetDrmParameters(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params, VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params);

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_SetOperation(IN VGC_DRM_HANDLE obj_handle, int32_t operation);

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Init(void);

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Term(void);

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_RegisterClient(VGC_SESSION_NOTIFICATION *client_callback,
                                                   VG_ULONG                 *client_id);

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_UnregisterClient(VG_ULONG client_id);

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Open(VG_ULONG client_id, 
                                         VG_ULONG desc_list_length,
                                         VG_UBYTE *desc_list,                              
                                         VG_ULONG *session_handle);

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Close(VG_ULONG session_handle);

#endif /* CDM_ENABLE_VGCDRM */

#endif /* _AVCU_CDM_VGC_MOCKS_H_ */

