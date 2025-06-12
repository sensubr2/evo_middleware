/* Helper functions */

#define AVCU_CDM_CLIENT_TEST

#include "avcu_test_common_cdm.h"
#include "avcu_client_test_decrypters_common_cdm.h"
#include "avcu_client_test_suites.h"
#include "systemutil_sync.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>
#include <CUnit.h>
#include <semaphore.h>
#include "diag.h"
#include "diag_log.h"
#include "memman_api.h"
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <spawn.h>
#include <contiguousmemory.h>
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <cmmapper.h>
#include "system_stream_types.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
AVCU_CDM_TEST_DECLARE_LOGGING_ID


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

SYSTEM_STATUS avcuClientTestCdm_ChkIfApiShouldReturnOkOrErr(
    INP AVCU_CDM_TEST_DATA_LEN_RESULT *p_mediaKeySystem_s, AVCU_CDM_TEST_DATA_LEN_RESULT *pinitData_s, AVCU_CDM_TEST_DATA_LEN_RESULT *p_appData_s)
{
    SYSTEM_STATUS expected_status;
    uint8_t expected_result;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_ChkIfApiShouldReturnOkOrErr");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    expected_result = (p_mediaKeySystem_s->result | pinitData_s->result | p_appData_s->result);

    if( expected_result == AVCU_CDM_TEST_PASS )
    {
        /* API should return success */
        expected_status = AVCU_CDM_API_STATUS_OK;
    }
    else
    {
        /* API should return error */
        expected_status = AVCU_CDM_API_STATUS_ERROR;
    }

    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, expected_status);

    return expected_status;
}

/* Helper function for create decrypter test */
SYSTEM_STATUS avcuClientTestCdm_CreateDecrypterInstance(
    INP char *g_p_avcuClientTestCdm_TestCaseName,
    INP uint32_t g_avcuClientTestCdm_TestCaseIter,
    INP AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle,
    INP uint32_t mediakeysystem_idx, uint32_t initdata_idx, uint32_t appdata_idx, uint32_t test_case_idx, uint32_t decryp_handle_idx, SYSTEM_STATUS expected_status,
    INP AVCU_CDM_TEST_DATA_LEN_RESULT *p_mediaKeySystem_s, AVCU_CDM_TEST_DATA_LEN_RESULT *pinitData_s, AVCU_CDM_TEST_DATA_LEN_RESULT *p_appData_s,
    INP AVCU_CDM_API_DECRYPTER_HANDLE last_decryp_handle,
    OUTP AVCU_CDM_API_DECRYPTER_HANDLE *p_decryp_handle)
{
    SYSTEM_STATUS status;
    AVCU_CDM_API_DECRYPTER_HANDLE CdmDecrypterHandle;

    DIAG_DECLARE_FUNCTION("avcuClientTestCdm_CreateDecrypterInstance");

    DIAG_LOG_FN_ENTRY(AVCU_CDM_TEST_LOGGING_ID);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("BEF_CREATE_DECR: mediakeysystem_idx: %d, initdata_idx: %d, appdata_idx: %d, test_case_idx: %d, decryp_handle_idx: %d, H: 0x%x, mks: 0x%x, idata: 0x%x, idatalen: %d, appdata: 0x%x, appdatalen: %d, exp_result: %s\n",
                                                    mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, decryp_handle_idx,
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) p_mediaKeySystem_s->data,
                                                    (const uint8_t *) pinitData_s->data,
                                                    pinitData_s->len,
                                                    p_appData_s->data,
                                                    p_appData_s->len,
                                                    (SYSTEM_STATUS_IS_OK(expected_status) ? "OK" : "ERR") ) );

    status = AVCU_CDM_API_CreateDecrypterInstance(CdmInstanceHandle,
                                                    (const uint8_t *) p_mediaKeySystem_s->data,
                                                    (const uint8_t *) pinitData_s->data,
                                                    pinitData_s->len,
                                                    (const uint8_t *) p_appData_s->data,
                                                    p_appData_s->len,
                                                    &CdmDecrypterHandle);

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("AFT_CREATE_DECR: mediakeysystem_idx: %d, initdata_idx: %d, appdata_idx: %d, test_case_idx: %d, decryp_handle_idx: %d, H: 0x%x, mks: %.15s, idata: %.10s, idatalen: %d, appdata: %.10s, appdatalen: %d, prevCdmDecrypterHandle: 0x%x, curCdmDecrypterHandle: 0x%x, exp_status: 0x%x, act_status: 0x%x, exp_result: %s, act_result: %s\n",
                                                    mediakeysystem_idx, initdata_idx, appdata_idx, test_case_idx, decryp_handle_idx,
                                                    CdmInstanceHandle,
                                                    (const uint8_t *) p_mediaKeySystem_s->data,
                                                    (const uint8_t *) pinitData_s->data,
                                                    pinitData_s->len,
                                                    p_appData_s->data,
                                                    p_appData_s->len,
                                                    last_decryp_handle,
                                                    CdmDecrypterHandle,
                                                    expected_status,
                                                    status,
                                                    (SYSTEM_STATUS_IS_OK(expected_status) ? "OK" : "ERR"),
                                                    (SYSTEM_STATUS_IS_OK(status) ? "OK" : "ERR") ) );

    DIAG_LOG_INFO(AVCU_CDM_TEST_LOGGING_ID, ("status(0x%x): expected_status: 0x%x", status, expected_status) );

    AVCU_CDM_CHECK_TRUE(status == expected_status);

    if(SYSTEM_STATUS_IS_OK(status))
    {
        switch(pinitData_s->behaviour)
        {
            case AVCU_CDM_TEST_INITDATA_RETURN_NULL_DECRYPTER:
                AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle == 0);
                break;

            case AVCU_CDM_TEST_INITDATA_RETURN_DIFF_DECRYPTER:
                AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle != 0);
                AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle != last_decryp_handle);
                break;

            case AVCU_CDM_TEST_INITDATA_RETURN_SAME_DECRYPTER:
                AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle != 0);
                AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle == last_decryp_handle);
                break;

            case AVCU_CDM_TEST_INITDATA_RETURN_ANY_NON_NULL:
                AVCU_CDM_CHECK_TRUE(CdmDecrypterHandle != 0);
                break;
        }
    }


E_EXIT:
    DIAG_LOG_FN_EXIT(AVCU_CDM_TEST_LOGGING_ID, status);

    *p_decryp_handle = CdmDecrypterHandle;

    return status;
}


/* ==================== Helper Functions ============= */


