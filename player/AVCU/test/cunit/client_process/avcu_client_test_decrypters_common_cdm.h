/*
    Copyright (c) NDS Limited 2016

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef _AVCU_CLIENT_TEST_DECRYPTERS_COMMON_CDM_H_
#define _AVCU_CLIENT_TEST_DECRYPTERS_COMMON_CDM_H_

#include "avcu_client_test_cdm_common_cli_svr.h"

/* Functions */
SYSTEM_STATUS avcuClientTestCdm_ChkIfApiShouldReturnOkOrErr(
    INP AVCU_CDM_TEST_DATA_LEN_RESULT *p_mediaKeySystem_s, AVCU_CDM_TEST_DATA_LEN_RESULT *pinitData_s, AVCU_CDM_TEST_DATA_LEN_RESULT *p_appData_s);


SYSTEM_STATUS avcuClientTestCdm_CreateDecrypterInstance(
    INP char *g_p_avcuClientTestCdm_TestCaseName,
    INP uint32_t g_avcuClientTestCdm_TestCaseIter,
    INP AVCU_CDM_API_INSTANCE_HANDLE CdmInstanceHandle,
    INP uint32_t mediakeysystem_idx, uint32_t initdata_idx, uint32_t appdata_idx, uint32_t test_case_idx, uint32_t decryp_handle_idx, SYSTEM_STATUS expected_status,
    INP AVCU_CDM_TEST_DATA_LEN_RESULT *p_mediaKeySystem_s, AVCU_CDM_TEST_DATA_LEN_RESULT *pinitData_s, AVCU_CDM_TEST_DATA_LEN_RESULT *p_appData_s,
    INP AVCU_CDM_API_DECRYPTER_HANDLE last_decryp_handle,
    OUTP AVCU_CDM_API_DECRYPTER_HANDLE *p_decryp_handle);

#endif /* #ifndef _AVCU_CLIENT_TEST_DECRYPTERS_COMMON_CDM_H_ */


