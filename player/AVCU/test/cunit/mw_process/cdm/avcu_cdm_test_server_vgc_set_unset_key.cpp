/*
  Copyright (c) NDS Limited 2016

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the license that you have entered into with NDS Limited.
  Use of this material without an express license from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#ifdef __cplusplus
extern "C"
{
#endif
    /* includes of c header files */
#include <stdio.h>
#include "diag.h"
#include "diag_log.h"
#include "systemstring.h"
#include "systemlang.h"
#include "memman_api.h"

#include "avcu_cdm_api.h"
#include "avcu_cdm_server.h"
#include "avcu_cdm_server_ipc.h"
#include "avcu_cdm_common.h"
#include "avcu_test_common.h"
#include "avcu_test_common_cdm.h"
#include "avcu_cdm_test_common.hpp"
#include "avcu_cdm_test_server_api.h"
#include "vgc_drm_hardening.h"
#include "avcu_cdm_vgc_mocks.h"

#ifdef __cplusplus
}
#endif


/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_TEST_DEFINE_LOGGING_ID

/* AVCU CDM segment ID for DIAG */
#define AVCU_CDM_DIAG_SEG_ID    AVCU_TEST_LoggingId

#define AVCU_CDM_NUM_TIMES_TO_EXECUTE_DECRYPT_DATA      1


static void avcuSvrTestCdm_KeyRun_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen);

static void avcuSvrTestCdm_KeyUpdate_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen);

//static uint8_t *g_licenseRequestData;
static uint32_t g_licenseRequestLen;

static uint32_t *g_avcu_cdm_test_vgc_set_unset_key_user_data = (uint32_t *) 0xAABBCCDD;

static SYSTEMUTIL_SYNC_Sem_t sem_keyrun;

class TestCdmVgcSetUnsetKey
{
private:
    AVCU_CDM_API_INSTANCE_HANDLE m_cdmInstanceHandle;
    AVCU_CDM_API_DECRYPTER_HANDLE m_CdmDecrypterHandle;

private:
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_Init(void);
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_Term(void);
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_CreateKeyTable(void);
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_DestroyKeyTable(void);
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_SimplePassCaseWith2Keys(void);
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_InvalidInputTest(void);
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_UnsetKeyTest(void);

public:
    TestCdmVgcSetUnsetKey();
    SYSTEM_STATUS TestCdmVgcSetUnsetKey_ExecuteAllTests(void);
};

TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey()
{
    m_cdmInstanceHandle  = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    m_CdmDecrypterHandle = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
}


SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_Init");

    avcuTestCdm_UpdateStringLengths();

    AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&sem_keyrun, false, 0U));

    /* This would call AVCU_CDM_KeyTable_Init() */
    AVCU_CDM_TEST_TRY(AVCU_CDM_API_Init());

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_Term(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_Term");

    AVCU_CDM_TEST_TRY(AVCU_CDM_API_Term());

    AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&sem_keyrun));


    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_CreateKeyTable(void)
{
    SYSTEM_STATUS status    = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_CreateKeyTable");

    /* This would call CreateVgcDrmObject() and CreateKeyTable() */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, NULL, &m_cdmInstanceHandle));
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(g_avcu_cdm_mock_vgc_drm_control.b_create_obj_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_set_service_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_prepare_service_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called);

    /* This would call PrepareVgcDrmService() */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_CreateDecrypterInstance(m_cdmInstanceHandle,
                                                                (const uint8_t *) MEDIA_KEY_SYSTEM_CLEARKEY_NAME,
                                                                (const uint8_t *) AVCU_CDM_TEST_INITDATA_2,
                                                                AVCU_CDM_TEST_INITDATA_2_LEN,
                                                                (const uint8_t *) AVCU_CDM_TEST_APPDATA_1,
                                                                AVCU_CDM_TEST_APPDATA_1_LEN,
                                                                &m_CdmDecrypterHandle ) );
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_create_obj_called,
                                g_avcu_cdm_mock_vgc_drm_control.b_set_service_called,
                                g_avcu_cdm_mock_vgc_drm_control.b_prepare_service_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called);


    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();

    /* This would call AVCU_CDM_KeyTable_Add() */
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_GenerateKey(            m_CdmDecrypterHandle,
                                                                (const void *) g_avcu_cdm_test_vgc_set_unset_key_user_data,
                                                                avcuSvrTestCdm_KeyRun_CB) );
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_create_obj_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_set_service_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_prepare_service_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called,
                                !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called);

    /* AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemRelTimedWait(&sem_keyrun, AVCU_CDM_TEST_SEM_TIMEOUT)); */

    /* This would call AVCU_CDM_KeyTable_UpdateKey() */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_MediaKeyUpdate(         m_CdmDecrypterHandle,
                                                                (const void *) g_avcu_cdm_test_vgc_set_unset_key_user_data,
                                                                avcuSvrTestCdm_KeyUpdate_CB,
                                                                (const uint8_t *) AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D,
                                                                strlen(AVCU_CDM_TEST_LICENSE_RESPONSE_2_KIDS_A_D)) );
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called);


    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_DestroyKeyTable(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_DestroyKeyTable");

    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_MediaKeyClose(m_CdmDecrypterHandle));

    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_MediaKeyRemove(m_CdmDecrypterHandle));

    /* This will call DestroyVgcDrmObject() */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_DestroyInstance(m_cdmInstanceHandle));
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(g_avcu_cdm_mock_vgc_drm_control.b_destroy_obj_called);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_SimplePassCaseWith2Keys(void)
{
    SYSTEM_STATUS status                                    = AVCU_CDM_API_STATUS_OK;
    uint32_t *p_ciphertext                                  = ( uint32_t *)AVCU_CDM_TEST_LARGE_DATA;
    uint32_t ciphertext_len                                 = AVCU_CDM_TEST_LARGE_DATA_LEN;
    uint32_t cleartext[AVCU_CDM_TEST_LARGE_DATA_LEN/4]      = {};
    uint32_t iter                                           = 0U;
    uint8_t iv_data[VGC_DRM_HARDENING_IV_SIZE]              = AVCU_CDM_TEST_IV_1;
    uint8_t lic2_kid1_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]  = AVCU_CDM_TEST_LICENSE_2_KID_1;
    uint8_t lic2_kid2_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]  = AVCU_CDM_TEST_LICENSE_2_KID_2;
    ACVU_CDM_RAW_DATA iv                                    = { iv_data, VGC_DRM_HARDENING_IV_SIZE };
    const ACVU_CDM_RAW_DATA lic2_kid1                       = { lic2_kid1_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };
    const ACVU_CDM_RAW_DATA lic2_kid2                       = { lic2_kid2_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };


    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_SimplePassCaseWith2Keys");

    /* Set key should be called only once */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid2, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Pass case */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Now unset key and set key - both should not be called as key is already set in VGC */
    for(iter = 0; iter < AVCU_CDM_NUM_TIMES_TO_EXECUTE_DECRYPT_DATA; iter++)
    {
        /* Pass case */
        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid2, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        /* Pass case */
        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_InvalidInputTest(void)
{
    SYSTEM_STATUS status                                                = AVCU_CDM_API_STATUS_OK;
    uint32_t *p_ciphertext                                              = ( uint32_t *)AVCU_CDM_TEST_LARGE_DATA;
    uint32_t ciphertext_len                                             = AVCU_CDM_TEST_LARGE_DATA_LEN;
    uint32_t cleartext[AVCU_CDM_TEST_LARGE_DATA_LEN/4]                  = {};
    uint8_t iv_data[VGC_DRM_HARDENING_IV_SIZE]                          = AVCU_CDM_TEST_IV_1;
    uint8_t lic2_kid1_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]              = AVCU_CDM_TEST_LICENSE_2_KID_1;
    uint8_t lic2_kid_non_existant_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]  = AVCU_CDM_TEST_LICENSE_2_KID_NON_EXISTANT;
    ACVU_CDM_RAW_DATA iv                                                = { iv_data, VGC_DRM_HARDENING_IV_SIZE };
    const ACVU_CDM_RAW_DATA lic2_kid1                                   = { lic2_kid1_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };
    const ACVU_CDM_RAW_DATA lic2_kid_non_existant                       = { lic2_kid_non_existant_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_InvalidInputTest");

    /* Fail: wrong AVCU session */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_NON_EXISTANT, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Fail: non-existant kid */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid_non_existant, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Fail: NULL buffer for input data */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) NULL, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Fail: 0 buffer len for input data */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, 0U, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Fail: NULL input buffer and 0 buffer len for input data */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) NULL, 0U, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Fail: NULL &iv */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, NULL, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Fail: NULL buffer for storing clear key data */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, NULL), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Fail: All inputs wrong */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_NON_EXISTANT, &lic2_kid_non_existant, (const uint8_t *) NULL, 0, NULL, NULL), AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

/* Test more than 2 keys */
SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_UnsetKeyTest(void)
{
    SYSTEM_STATUS status                                                = AVCU_CDM_API_STATUS_OK;
    uint32_t *p_ciphertext                                              = (uint32_t *) AVCU_CDM_TEST_LARGE_DATA;
    uint32_t ciphertext_len                                             = AVCU_CDM_TEST_LARGE_DATA_LEN;
    uint32_t cleartext[AVCU_CDM_TEST_LARGE_DATA_LEN/4]                  = {};
    uint32_t iter                                                       = 0U;
    uint8_t iv_data[VGC_DRM_HARDENING_IV_SIZE]                          = AVCU_CDM_TEST_IV_1;
    uint8_t lic2_kid1_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]              = AVCU_CDM_TEST_LICENSE_2_KID_1;
    uint8_t lic2_kid2_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]              = AVCU_CDM_TEST_LICENSE_2_KID_2;
    uint8_t lic2_kid3_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]              = AVCU_CDM_TEST_LICENSE_2_KID_3;
    uint8_t lic2_kid4_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]              = AVCU_CDM_TEST_LICENSE_2_KID_4;
    uint8_t lic2_kid_non_existant_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]  = AVCU_CDM_TEST_LICENSE_2_KID_NON_EXISTANT;
    ACVU_CDM_RAW_DATA iv                                                = { iv_data, VGC_DRM_HARDENING_IV_SIZE };
    const ACVU_CDM_RAW_DATA lic2_kid1                                   = { lic2_kid1_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };
    const ACVU_CDM_RAW_DATA lic2_kid2                                   = { lic2_kid2_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };
    const ACVU_CDM_RAW_DATA lic2_kid3                                   = { lic2_kid3_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };
    const ACVU_CDM_RAW_DATA lic2_kid4                                   = { lic2_kid4_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };
    const ACVU_CDM_RAW_DATA lic2_kid_non_existant                       = { lic2_kid_non_existant_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };


    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_UnsetKeyTest");

    /* set atleast two keys in vgc, so that next time we can test for unset key */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(!g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid2, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS( !g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* this will definitely perform unset key */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid3, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    for(iter = 0; iter < 3; iter++)
    {
        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid2, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid3, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);
    }

    for(iter = 0; iter < 3; iter++)
    {
        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid2, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid3, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid4, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);
    }

    for(iter = 0; iter < 3; iter++)
    {
        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid1, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid2, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid3, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid4, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_OK);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

        AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
        AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(AVCU_CDM_TEST_AVCU_SESSION_ID_1, &lic2_kid_non_existant, (const uint8_t *) p_ciphertext, ciphertext_len, &iv, (uint8_t *) cleartext), AVCU_CDM_API_STATUS_ERROR);
        AVCU_CDM_CHECK_TRUE_ALL_ARGS( !g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called, !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);
    }

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS TestCdmVgcSetUnsetKey::TestCdmVgcSetUnsetKey_ExecuteAllTests(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmVgcSetUnsetKey_ExecuteAllTests");

    TestCdmVgcSetUnsetKey_Init();

    TestCdmVgcSetUnsetKey_CreateKeyTable();
    TestCdmVgcSetUnsetKey_SimplePassCaseWith2Keys();
    TestCdmVgcSetUnsetKey_DestroyKeyTable();

    TestCdmVgcSetUnsetKey_CreateKeyTable();
    TestCdmVgcSetUnsetKey_InvalidInputTest();
    TestCdmVgcSetUnsetKey_DestroyKeyTable();

    TestCdmVgcSetUnsetKey_CreateKeyTable();
    TestCdmVgcSetUnsetKey_UnsetKeyTest();
    TestCdmVgcSetUnsetKey_DestroyKeyTable();

    TestCdmVgcSetUnsetKey_CreateKeyTable();
    TestCdmVgcSetUnsetKey_DestroyKeyTable();
    TestCdmVgcSetUnsetKey_Term();

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

static void avcuSvrTestCdm_KeyRun_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("avcuSvrTestCdm_KeyRun_CB");

    AVCU_CDM_DIAG_LOG_INFO(("avcuSvrTestCdm_KeyRun_CB(): CdmDecrypterHandle: 0x%x, eventType: %d, licenseRequestData: 0x%x (%.10s), %d",
        cdmDecrypterHandle, eventType, licenseRequestData, licenseRequestData, licenseRequestLen) );

    //memcpy(g_licenseRequestData, licenseRequestData, licenseRequestLen);
    g_licenseRequestLen = licenseRequestLen;

    //AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&sem_keyrun));

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
}

static void avcuSvrTestCdm_KeyUpdate_CB(
                            AVCU_CDM_API_DECRYPTER_HANDLE cdmDecrypterHandle,
                            const void *userData,
                            AVCU_CDM_API_EventType eventType,
                            const uint8_t *licenseRequestData,
                            uint32_t licenseRequestLen)
{
    AVCU_CDM_DIAG_LOG_FN_ENTRY("avcuSvrTestCdm_KeyUpdate_CB");

    AVCU_CDM_DIAG_LOG_INFO(("avcuSvrTestCdm_KeyUpdate_CB(): CdmDecrypterHandle: 0x%x, eventType: %d, licenseRequestData: 0x%x (%.10s), %d",
        cdmDecrypterHandle, eventType, licenseRequestData, licenseRequestData, licenseRequestLen) );

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
}


/* **********************************
 *  Test_CdmVgcSetUnsetKey
 * **********************************/
SYSTEM_STATUS Test_CdmVgcSetUnsetKey(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    TestCdmVgcSetUnsetKey iTestCdmDecrypter;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("Test_CdmVgcSetUnsetKey");

    iTestCdmDecrypter.TestCdmVgcSetUnsetKey_ExecuteAllTests();

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}



