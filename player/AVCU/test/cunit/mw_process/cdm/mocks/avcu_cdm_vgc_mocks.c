/*
Copyright (c) CISCO 2016

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <pthread.h>
#include <sys/wait.h>

#include <CUnit.h>
#include <Automated.h>

#include "diag.h"
#include "diag_log.h"
#include "systemlocator.h"
#include "avcu_cdm_config.h"
#include "avcu_cdm_api.h"
#include "memman_api.h"
#include "vgc_drm_hardening.h"
#ifdef CDM_ENABLE_VGCDRM
#include "vgc_session.h"
#include "vgc_drm_content.h"
#include "vg_cadrm_types.h"
#include "vgc_in.h"
#endif /* CDM_ENABLE_VGCDRM */
#include "avcu_cdm_vgc_mocks.h"
#include "avcu_cdm_common.h"
#include "avcu_test_common.h"
#include "avcu_test_common_cdm.h"
#include "avcu_cdm_mem.h"


/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

/* AVCU CDM segment ID for DIAG */
#define AVCU_CDM_DIAG_SEG_ID    AVCU_TEST_LoggingId

static uint32_t g_avcu_cdm_mock_vgc_num_keys_set = 0;

AVCU_CDM_MOCK_VGC_CTRL_TYPE g_avcu_cdm_mock_vgc_drm_control =
{
    .b_create_obj_status       = 1,
    .b_set_service_status      = 1,
    .b_prepare_service_status  = 1,
    .b_destroy_obj_status      = 1,
    .b_set_clearkey_status     = 1,
    .b_unset_clearkey_status   = 1,
    .b_hw_decrypt_status       = 1,

    .b_create_obj_called       = 0,
    .b_set_service_called      = 0,
    .b_prepare_service_called  = 0,
    .b_destroy_obj_called      = 0,
    .b_set_clearkey_called     = 0,
    .b_unset_clearkey_called   = 0,
    .b_hw_decrypt_called       = 0
};

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_InitCtrlData(void)
{
    g_avcu_cdm_mock_vgc_drm_control.b_create_obj_status         = 1;
    g_avcu_cdm_mock_vgc_drm_control.b_set_service_status        = 1;
    g_avcu_cdm_mock_vgc_drm_control.b_prepare_service_status    = 1;
    g_avcu_cdm_mock_vgc_drm_control.b_destroy_obj_status        = 1;
    g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_status       = 1;
    g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_status     = 1;
    g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_status         = 1;

    g_avcu_cdm_mock_vgc_drm_control.b_create_obj_called         = 0;
    g_avcu_cdm_mock_vgc_drm_control.b_set_service_called        = 0;
    g_avcu_cdm_mock_vgc_drm_control.b_prepare_service_called    = 0;
    g_avcu_cdm_mock_vgc_drm_control.b_destroy_obj_called        = 0;
    g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called       = 0;
    g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called     = 0;
    g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called         = 0;

    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_Init(void)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_Init");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_Term(void)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_Term");

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_CreateObject (VGC_DRM_HANDLE *obj_handle)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    static uint32_t s_num_times_createobj_called = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_CreateObject");

    g_avcu_cdm_mock_vgc_drm_control.b_create_obj_called         = 1;

    if(!g_avcu_cdm_mock_vgc_drm_control.b_create_obj_status)
    {
        status = VGC_DRM_STATUS_FAIL;
    }
    else if(obj_handle == NULL)
    {
        status = VGC_DRM_STATUS_FAIL;

        AVCU_CDM_DIAG_LOG_ERROR(("VGC: CreateObject: Failed"));
    }
    else
    {
        /* pass */
        *obj_handle = 0x22220000 + s_num_times_createobj_called;
        s_num_times_createobj_called++;

        AVCU_CDM_DIAG_LOG_INFO(("VGC: CreateObject: VO: 0x%x", *obj_handle));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_SetService(VGC_DRM_HANDLE obj_handle, int32_t service)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_SetService");

    g_avcu_cdm_mock_vgc_drm_control.b_set_service_called        = 1;

    if(!g_avcu_cdm_mock_vgc_drm_control.b_set_service_status)
    {
        status = VGC_DRM_STATUS_FAIL;
    }

    AVCU_CDM_DIAG_LOG_INFO(("VGC: SetService: VO: 0x%x, Service: %d", obj_handle, service));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_PrepareService(VGC_DRM_HANDLE obj_handle)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_PrepareService");

    g_avcu_cdm_mock_vgc_drm_control.b_prepare_service_called    = 1;

    if(!g_avcu_cdm_mock_vgc_drm_control.b_prepare_service_status)
    {
        status = VGC_DRM_STATUS_FAIL;
    }

    AVCU_CDM_DIAG_LOG_INFO(("VGC: PrepareService: VO: 0x%x", obj_handle));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_DestroyObject (VGC_DRM_HANDLE obj_handle)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_DestroyObject");

    g_avcu_cdm_mock_vgc_drm_control.b_destroy_obj_called        = 1;

    if(!g_avcu_cdm_mock_vgc_drm_control.b_destroy_obj_status)
    {
        status = VGC_DRM_STATUS_FAIL;
    }
    else
    {
        g_avcu_cdm_mock_vgc_num_keys_set = 0;
    }

    AVCU_CDM_DIAG_LOG_INFO(("VGC: DestroyObject: VO: 0x%x", obj_handle));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_SetClearKey(VGC_DRM_HANDLE obj_handle,
                                             VGC_DRM_ALGORITHM_TYPE algorithm,
                                             IN_ARRAY uint8_t const *p_clear_key,
                                             OUT uint32_t *p_key_handle)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;
    static uint32_t s_num_times_setclearkey_called = 0;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_SetClearKey");

    g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called       = 1;

    AVCU_CDM_DIAG_LOG_INFO_PRINT_HEX("p_clear_key: ", (uint8_t *) p_clear_key, VGC_DRM_HARDENING_IV_SIZE);

    if(!g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_status)
    {
        status = VGC_DRM_STATUS_FAIL;
    }
    else if( (p_key_handle == NULL) || (g_avcu_cdm_mock_vgc_num_keys_set >= VGC_DRM_HARDENING_MAX_CLEAR_KEYS) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC: SetClearKey Failed: VO: 0x%x, algo: %d, key: %p, num_keys_set: %d", obj_handle, algorithm, p_clear_key, g_avcu_cdm_mock_vgc_num_keys_set));

        status = VGC_DRM_STATUS_FAIL;
    }
    else
    {
        /* pass */
        *p_key_handle = 0x11110000 + s_num_times_setclearkey_called;
        s_num_times_setclearkey_called++;
        g_avcu_cdm_mock_vgc_num_keys_set++;

        AVCU_CDM_DIAG_LOG_INFO(("VGC: SetClearKey: VO: 0x%x, algo: %d, key: %p, num_keys_set: %d, VH: 0x%x", obj_handle, algorithm, p_clear_key, g_avcu_cdm_mock_vgc_num_keys_set, *p_key_handle));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_UnsetClearKey(VGC_DRM_HANDLE obj_handle, uint32_t key_handle)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_UnsetClearKey");

    g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called     = 1;

    if(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_status)
    {
        status = VGC_DRM_STATUS_FAIL;
    }
    else if(g_avcu_cdm_mock_vgc_num_keys_set == 0)
    {
        status = VGC_DRM_STATUS_FAIL;

        AVCU_CDM_DIAG_LOG_ERROR(("VGC: UnsetClearKey Failed: VO: 0x%x, VH: 0x%x, num_keys_set: %d", obj_handle, key_handle, g_avcu_cdm_mock_vgc_num_keys_set));
    }
    else
    {
        g_avcu_cdm_mock_vgc_num_keys_set--;

        AVCU_CDM_DIAG_LOG_INFO(("VGC: UnsetClearKey: VO: 0x%x, VH: 0x%x, num_keys_set: %d", obj_handle, key_handle, g_avcu_cdm_mock_vgc_num_keys_set));
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_HardwareDecrypt(VGC_DRM_HANDLE obj_handle,
                                                uint32_t key_handle,
                                                IN_ARRAY uint8_t const *p_ciphertext,
                                                uint32_t ciphertext_len,
                                                IN_ARRAY uint8_t const iv[VGC_DRM_HARDENING_IV_SIZE],
                                                OUT_ARRAY uint8_t *p_cleartext)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_FAIL;
    uint32_t idx = 0U;
    uint8_t *tempBuf = NULL;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_HardwareDecrypt");

    g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called         = 1;

    if(!g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_status)
    {
        /* do nothing */
    }
    else if( (p_ciphertext == NULL) || (((uint32_t) p_ciphertext & 0x3) != 0) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC: HardwareDecrypt: p_ciphertext is NULL or not 4 bytes aligned. VO: 0x%x, VH: 0x%x, p_ciphertext: 0x%x", obj_handle, key_handle, p_ciphertext));
    }
    else if( (p_cleartext == NULL) || (((uint32_t) p_cleartext & 0x3) != 0) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC: HardwareDecrypt: p_cleartext is NULL or not 4 bytes aligned. VO: 0x%x, VH: 0x%x, p_cleartext: 0x%x", obj_handle, key_handle, p_cleartext));
    }
    else if( (iv == NULL) || (((uint32_t) iv & 0x3) != 0) )
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC: HardwareDecrypt: iv is NULL or not 4 bytes aligned. VO: 0x%x, VH: 0x%x, iv: 0x%x", obj_handle, key_handle, iv));
    }
    else if(ciphertext_len == 0)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC: HardwareDecrypt: ciphertext_len cannot be 0"));
    }
    else if((tempBuf = (uint8_t *) AVCU_CDM_MEM_malloc(ciphertext_len)) == NULL)
    {
        AVCU_CDM_DIAG_LOG_ERROR(("VGC: HardwareDecrypt: temp buffer allocation failed"));
    }
    else
    {
        status = VGC_DRM_STATUS_OK;

        for(idx=0U ; idx < ciphertext_len; idx++)
        {
            *(tempBuf + idx) = ~(*p_ciphertext++);
        }

        for(idx=0U ; idx < ciphertext_len; idx++)
        {
            *p_cleartext++ = (*(tempBuf + idx));
        }
    }

    if(tempBuf)
    {
        (void) AVCU_CDM_MEM_free(tempBuf);
    }

    AVCU_CDM_DIAG_LOG_INFO(("VGC: HardwareDecrypt: VO: 0x%x, VH: 0x%x, len: %d", obj_handle, key_handle, ciphertext_len));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_HARDENING_SetContentProperties(VGC_DRM_HANDLE obj_handle, 
                            VGC_DRM_HARDENING_CONTENT_PARAMS* params)
{
    VGC_DRM_STATUS status = VGC_DRM_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("AVCU_CDM_Mock_VGC_DRM_HARDENING_SetContentProperties");
    
    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}

#ifdef CDM_ENABLE_VGCDRM

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_Init(void)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_Term(void)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_SetObjectClientNotify(VGC_DRM_HANDLE obj_handle, VGC_DRM_ClientNotify *pNotify)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Init(void)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Term(void)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_CreateObject(OUT VGC_DRM_HANDLE *obj_handle)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_DestroyObject(VGC_DRM_HANDLE obj_handle)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_SetOperationNotify(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_OperationNotify* pNotify)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_AssignLicenseByIdentifier(VGC_DRM_HANDLE obj_handle, const uint8_t *lic_identifier, uint32_t length)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Prepare(VGC_DRM_HANDLE obj_handle)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_Free(VGC_DRM_HANDLE obj_handle)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_GetStatus(VGC_DRM_HANDLE obj_handle, OUT uint32_t *status_flags, OUT uint32_t *reserved)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_GetDrmParameters(VGC_DRM_HANDLE obj_handle, VGC_DRM_CONTENT_DRIVERS_PARAMS* p_drv_params, VGC_DRM_CONTENT_OPERATION_PARAMS* p_op_params)
{
    return VGC_DRM_STATUS_OK;
}

VGC_DRM_STATUS AVCU_CDM_Mock_VGC_DRM_CONTENT_SetOperation(IN VGC_DRM_HANDLE obj_handle, int32_t operation)
{
    return VGC_DRM_STATUS_OK;
}

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Init(void)
{
    return VGC_DRM_STATUS_OK;

    //return VGC_SESSION_STATUS_OK;
}

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Term(void)
{
    return VGC_DRM_STATUS_OK;

    //return VGC_SESSION_STATUS_OK;
}

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_RegisterClient(VGC_SESSION_NOTIFICATION *client_callback,
                                                   VG_ULONG                 *client_id)
{
    return VGC_DRM_STATUS_OK;

    //return VGC_SESSION_STATUS_OK;
}

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_UnregisterClient(VG_ULONG client_id)
{
    return VGC_DRM_STATUS_OK;

    //return VGC_SESSION_STATUS_OK;
}

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Open(VG_ULONG client_id, 
                                         VG_ULONG desc_list_length,
                                         VG_UBYTE *desc_list,                              
                                         VG_ULONG *session_handle)
{
    return VGC_DRM_STATUS_OK;

   // return VGC_SESSION_STATUS_OK;
}

VG_STATUS AVCU_CDM_Mock_VGC_SESSION_Close(VG_ULONG session_handle)
{
    return VGC_DRM_STATUS_OK;

    //return VGC_SESSION_STATUS_OK;
}

#endif
