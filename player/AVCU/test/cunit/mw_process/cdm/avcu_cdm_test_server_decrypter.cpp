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

static uint32_t *g_avcu_cdm_test_decrypter_user_data = (uint32_t *) 0xAABBCCDD;

static SYSTEMUTIL_SYNC_Sem_t g_avcu_cdm_test_decrypter_sem_genkey;
static SYSTEMUTIL_SYNC_Sem_t g_avcu_cdm_test_decrypter_sem_updatekey;

/* for memman */
extern MEMMAN_API_MemoryPoolHandle *avcu_cdm_server_memory_pool;

class TestCdmDecrypter
{
private:
    AVCU_CDM_API_INSTANCE_HANDLE m_cdmInstanceHandle;

    AVCU_CDM_API_DECRYPTER_HANDLE m_CdmDecrypterHandle_1;
    AVCU_CDM_API_DECRYPTER_HANDLE m_CdmDecrypterHandle_2;
    AVCU_CDM_API_DECRYPTER_HANDLE m_CdmDecrypterHandle_3;

private:
    SYSTEM_STATUS TestCdmDecrypter_Init(void);
    SYSTEM_STATUS TestCdmDecrypter_Term(void);

    SYSTEM_STATUS TestCdmDecrypter_CreateDecrypter( const uint8_t *pinitData,
                                                    uint32_t initDataLen,
                                                    AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle);
    SYSTEM_STATUS TestCdmDecrypter_AddKid(          AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle);
    SYSTEM_STATUS TestCdmDecrypter_UpdateKey(       AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle,
                                                    const uint8_t *p_lic_resp,
                                                    uint32_t lic_resp_len);
    SYSTEM_STATUS TestCdmDecrypter_DestroyDecrypter(AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle);
    SYSTEM_STATUS TestCdmDecrypter_KeyRemoveTest(void);

public:
    TestCdmDecrypter();
    SYSTEM_STATUS TestCdmDecrypter_ExecuteAllTests(void);
};

TestCdmDecrypter::TestCdmDecrypter()
{
    m_cdmInstanceHandle     = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    m_CdmDecrypterHandle_1  = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    m_CdmDecrypterHandle_2  = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
    m_CdmDecrypterHandle_3  = AVCU_CDM_API_INSTANCE_HANDLE_ILLEGAL;
}


SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_Init(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_Init");

    avcuTestCdm_UpdateStringLengths();

    AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_avcu_cdm_test_decrypter_sem_genkey, false, 0U));

    AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemInit(&g_avcu_cdm_test_decrypter_sem_updatekey, false, 0U));

    /* This would call AVCU_CDM_KeyTable_Init() */
    AVCU_CDM_TEST_TRY(AVCU_CDM_API_Init());

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_Term(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_Term");

    AVCU_CDM_TEST_TRY(AVCU_CDM_API_Term());

    AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_avcu_cdm_test_decrypter_sem_updatekey));

    AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemDestroy(&g_avcu_cdm_test_decrypter_sem_genkey));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_CreateDecrypter(const uint8_t *pinitData,
                                                                uint32_t initDataLen,
                                                                AVCU_CDM_API_DECRYPTER_HANDLE *pCdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_AddKid");

    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_CreateDecrypterInstance(m_cdmInstanceHandle,
                                                                (const uint8_t *) MEDIA_KEY_SYSTEM_CLEARKEY_NAME,
                                                                pinitData,
                                                                initDataLen,
                                                                (const uint8_t *) AVCU_CDM_TEST_APPDATA_1,
                                                                AVCU_CDM_TEST_APPDATA_1_LEN,
                                                                pCdmDecrypterHandle ) );

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_AddKid(        AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_AddKid");

    /* This would call AVCU_CDM_KeyTable_Add() */
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_GenerateKey(            CdmDecrypterHandle,
                                                                (const void *) g_avcu_cdm_test_decrypter_user_data,
                                                                avcuSvrTestCdm_KeyRun_CB) );

    //AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemRelTimedWait(&g_avcu_cdm_test_decrypter_sem_genkey, AVCU_CDM_TEST_SEM_TIMEOUT));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_UpdateKey(     AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle,
                                                                const uint8_t *p_lic_resp,
                                                                uint32_t lic_resp_len)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_UpdateKey");

    /* This would call AVCU_CDM_KeyTable_UpdateKey() */
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_MediaKeyUpdate(         CdmDecrypterHandle,
                                                                (const void *) g_avcu_cdm_test_decrypter_user_data,
                                                                avcuSvrTestCdm_KeyUpdate_CB,
                                                                p_lic_resp,
                                                                lic_resp_len) );

    //AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemRelTimedWait(&g_avcu_cdm_test_decrypter_sem_updatekey, AVCU_CDM_TEST_SEM_TIMEOUT));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_DestroyDecrypter(AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_DestroyDecrypter");

    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_MediaKeyClose(CdmDecrypterHandle));

    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_MediaKeyRemove(CdmDecrypterHandle));

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_KeyRemoveTest(void)
{
    SYSTEM_STATUS status                                    = AVCU_CDM_API_STATUS_OK;
    uint32_t *p_ciphertext                                  = ( uint32_t *)AVCU_CDM_TEST_LARGE_DATA;
    uint32_t ciphertext_len                                 = AVCU_CDM_TEST_LARGE_DATA_LEN;
    uint32_t cleartext[AVCU_CDM_TEST_LARGE_DATA_LEN/4]      = {};
    uint8_t iv_data[VGC_DRM_HARDENING_IV_SIZE]              = AVCU_CDM_TEST_IV_1;
    ACVU_CDM_RAW_DATA iv                                    = { iv_data, VGC_DRM_HARDENING_IV_SIZE };
    uint8_t lic1_kid1_data[AVCU_CDM_TEST_LICENSE_1_KID_SZ]  = AVCU_CDM_TEST_LICENSE_1_KID_1;
    uint8_t lic1_kid2_data[AVCU_CDM_TEST_LICENSE_1_KID_SZ]  = AVCU_CDM_TEST_LICENSE_1_KID_2;
    uint8_t lic2_kid2_data[AVCU_CDM_TEST_LICENSE_2_KID_SZ]  = AVCU_CDM_TEST_LICENSE_2_KID_2;
    const ACVU_CDM_RAW_DATA lic1_kid1                       = { lic1_kid1_data, AVCU_CDM_TEST_LICENSE_1_KID_SZ };
    const ACVU_CDM_RAW_DATA lic1_kid2                       = { lic1_kid2_data, AVCU_CDM_TEST_LICENSE_1_KID_SZ };
    const ACVU_CDM_RAW_DATA lic2_kid2                       = { lic2_kid2_data, AVCU_CDM_TEST_LICENSE_2_KID_SZ };

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_KeyRemoveTest");

    /* Create decrypter 1 */
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_CreateDecrypter(     (const uint8_t *) AVCU_CDM_TEST_INITDATA_1,
                                                            AVCU_CDM_TEST_INITDATA_1_LEN,
                                                            &m_CdmDecrypterHandle_1 ) );
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_AddKid(              m_CdmDecrypterHandle_1));
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_UpdateKey(           m_CdmDecrypterHandle_1,
                                                            (const uint8_t *) AVCU_CDM_TEST_LICENSE_RESPONSE_1_KIDS_ALL,
                                                            strlen(AVCU_CDM_TEST_LICENSE_RESPONSE_1_KIDS_ALL)));

    /* Create decrypter 2 */
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_CreateDecrypter(     (const uint8_t *) AVCU_CDM_TEST_INITDATA_2,
                                                            AVCU_CDM_TEST_INITDATA_2_LEN,
                                                            &m_CdmDecrypterHandle_2 ) );
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_AddKid(              m_CdmDecrypterHandle_2));
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_UpdateKey(           m_CdmDecrypterHandle_2,
                                                            (const uint8_t *) AVCU_CDM_TEST_LICENSE_RESPONSE_2B_KIDS_ALL,
                                                            strlen(AVCU_CDM_TEST_LICENSE_RESPONSE_2B_KIDS_ALL)));
    /* Create decrypter 3 */
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_CreateDecrypter(     (const uint8_t *) AVCU_CDM_TEST_INITDATA_3,
                                                            AVCU_CDM_TEST_INITDATA_3_LEN,
                                                            &m_CdmDecrypterHandle_3 ) );
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_AddKid(              m_CdmDecrypterHandle_3));
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_UpdateKey(           m_CdmDecrypterHandle_3,
                                                            (const uint8_t *) AVCU_CDM_TEST_LICENSE_RESPONSE_3B_KIDS_ALL,
                                                            strlen(AVCU_CDM_TEST_LICENSE_RESPONSE_3B_KIDS_ALL)));

    /* Destroy decrypter 3 having common kids */
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_DestroyDecrypter(m_CdmDecrypterHandle_3));

    /* Check decrypt data is working with common key lic1_kid1 */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(      AVCU_CDM_TEST_AVCU_SESSION_ID_1,
                                                            &lic1_kid1,
                                                            (const uint8_t *) p_ciphertext,
                                                            ciphertext_len,
                                                            &iv,
                                                            (uint8_t *) cleartext),
                                                            AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(                           !g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called,
                                                            g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called,
                                                            g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Check decrypt data is working with common key lic1_kid2 */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(      AVCU_CDM_TEST_AVCU_SESSION_ID_1,
                                                            &lic2_kid2,
                                                            (const uint8_t *) p_ciphertext,
                                                            ciphertext_len,
                                                            &iv,
                                                            (uint8_t *) cleartext),
                                                            AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(                           !g_avcu_cdm_mock_vgc_drm_control.b_unset_clearkey_called,
                                                            g_avcu_cdm_mock_vgc_drm_control.b_set_clearkey_called,
                                                            g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Destroy decrypter 2 */
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_DestroyDecrypter(m_CdmDecrypterHandle_2));

    /* Common key removal should not affect */
    /* Check decrypt data is working with common key lic1_kid2 */
    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(      AVCU_CDM_TEST_AVCU_SESSION_ID_1,
                                                            &lic1_kid2, (const uint8_t *) p_ciphertext,
                                                            ciphertext_len,
                                                            &iv,
                                                            (uint8_t *) cleartext),
                                                            AVCU_CDM_API_STATUS_OK);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(                           g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    /* Destroy decrypter 1 */
    AVCU_CDM_TEST_TRY(TestCdmDecrypter_DestroyDecrypter(m_CdmDecrypterHandle_1));

    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(      AVCU_CDM_TEST_AVCU_SESSION_ID_1,
                                                            &lic1_kid1,
                                                            (const uint8_t *) p_ciphertext,
                                                            ciphertext_len,
                                                            &iv,
                                                            (uint8_t *) cleartext),
                                                            AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(                           !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);


    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(      AVCU_CDM_TEST_AVCU_SESSION_ID_1,
                                                            &lic1_kid2,
                                                            (const uint8_t *) p_ciphertext,
                                                            ciphertext_len,
                                                            &iv,
                                                            (uint8_t *) cleartext),
                                                            AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(                           !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    AVCU_CDM_Mock_VGC_DRM_InitCtrlData();
    AVCU_CDM_TEST_TRY_STRICT(AVCU_CDM_API_DecryptData(      AVCU_CDM_TEST_AVCU_SESSION_ID_1,
                                                            &lic2_kid2,
                                                            (const uint8_t *) p_ciphertext,
                                                            ciphertext_len,
                                                            &iv,
                                                            (uint8_t *) cleartext),
                                                            AVCU_CDM_API_STATUS_ERROR);
    AVCU_CDM_CHECK_TRUE_ALL_ARGS(                           !g_avcu_cdm_mock_vgc_drm_control.b_hw_decrypt_called);

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);
    return status;
}


SYSTEM_STATUS TestCdmDecrypter::TestCdmDecrypter_ExecuteAllTests(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("TestCdmDecrypter_ExecuteAllTests");

    TestCdmDecrypter_Init();

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 1);

    /* This would call CreateKeyTable() */
    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_CreateInstance(AVCU_CDM_TEST_AVCU_SESSION_ID_1, NULL, &m_cdmInstanceHandle));

    AVCU_CDM_MEMPOOL_INIT(avcu_cdm_server_memory_pool, 2);

    TestCdmDecrypter_KeyRemoveTest();

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_server_memory_pool, 2);

    AVCU_CDM_TEST_TRY(AVCU_CDM_Test_API_DestroyInstance(m_cdmInstanceHandle));

    AVCU_CDM_MEMPOOL_CHK(avcu_cdm_server_memory_pool, 1);

    TestCdmDecrypter_Term();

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

    //AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_avcu_cdm_test_decrypter_sem_genkey));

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

    //AVCU_CDM_TEST_TRY(SYSTEMUTIL_SYNC_SemPost(&g_avcu_cdm_test_decrypter_sem_updatekey));

    AVCU_CDM_DIAG_LOG_FN_EXIT(0U);
}


/* **********************************
 *  Test_CdmDecrypter
 * **********************************/
SYSTEM_STATUS Test_CdmDecrypter(void)
{
    SYSTEM_STATUS status = AVCU_CDM_API_STATUS_OK;
    TestCdmDecrypter iTestCdmDecrypter;

    AVCU_CDM_DIAG_LOG_FN_ENTRY("Test_CdmDecrypter");

    iTestCdmDecrypter.TestCdmDecrypter_ExecuteAllTests();

    AVCU_CDM_DIAG_LOG_FN_EXIT(status);

    return status;
}



