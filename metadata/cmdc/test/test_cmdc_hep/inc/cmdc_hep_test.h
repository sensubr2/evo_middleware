/*
   Copyright (c) NDS Limited 2012

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#ifndef _CMDC_HEP_TEST_H
#define _CMDC_HEP_TEST_H

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <net/if.h>
#include <arpa/inet.h>
#include <semaphore.h>
#include <time.h>
#include "diag_log.h"
#include "time.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "systemlang.h"
#include <nds/xnet.h>
#include "stdint.h"
#include <memman.h>
#include <memman_api.h>

#include "CUnit.h"
#include "Automated.h"
#include "Basic.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "semaphore.h"

#include "cmdc_hep_api.h"
#include "cmdc_hep_encoder_api.h"
#include "cmdc_hep_encoder.h"

extern MEMMAN_API_MemoryPoolHandle *SYSTEMLOCATOR_memoryPool;
extern MEMMAN_API_MemoryPoolHandle *SYSTEMSTRING_PoolHandle;

extern DIAG_LOG_uiSegmentId_t      g_cmdc_hep_diag_test_id;

#define CMDC_HEP_TEST_DECLARE_FUNC(a)          DIAG_DECLARE_FUNCTION(a) ; do { DIAG_LOG_FN_ENTRY(g_cmdc_hep_diag_test_id) ; } while(0)
#define CMDC_HEP_TEST_DEBUG(a)                 DIAG_LOG_INFO(g_cmdc_hep_diag_test_id,a)
#define CMDC_HEP_TEST_ERROR(a)                 DIAG_LOG_ERROR(g_cmdc_hep_diag_test_id,a)
#define CMDC_HEP_TEST_WARN(a)                  DIAG_LOG_WARN(g_cmdc_hep_diag_test_id,a)
#define CMDC_HEP_TEST_FUNC_EXIT(a)             do { DIAG_LOG_FN_EXIT(g_cmdc_hep_diag_test_id,a) ;}while(0)
#define CMDC_HEP_TEST_PRINT(a)                 printf("%s\n", a)

#define CMDC_HEP_TEST_COMPONENT_NAME           "CMDC_HEPTestApp"

#define CMDC_HEP_RESPONSE_WAIT_TIME            200U

#define TEST_CMDC_HEP_MAX_SYSLOC_STRING_SIZE   128U

#define TEST_CMDC_HEP_STATUS_OK                CMDC_HEP_API_STATUS_OK
#define TEST_CMDC_HEP_STATUS_FAILED            CMDC_HEP_API_STATUS_FAILED

typedef SYSTEMSTRING_Handle TEST_CMDC_HEP_STRING_TYPE;

SYSTEM_STATUS TEST_WaitForHEPResponse(int timeout);
int cmdc_hep_init_suite (void);
int cmdc_hep_clean_suite(void);
void test_cmdc_hep_sem_init(void);
void test_cmdc_hep_sem_destroy(void);
void test_cmdc_hep_sem_lock(int expectedStatus);
void test_cmdc_hep_sem_unlock(void);

SYSTEM_STATUS test_cmdc_hep_GetStringFromHandle(TEST_CMDC_HEP_STRING_TYPE hdl, uint8_t **string);
SYSTEM_STATUS cmdc_hep_set_device_info(uint8_t *deviceIdStr, uint8_t *householdIdStr, uint32_t deviceIdType);
void test_cmdc_hep_server_set(void);
void test_get_cmdc_hep_server_with_drm(uint8_t* out_str);
void cmdc_hep_test_init_all(void);
void cmdc_hep_test_init_withInvalidServerInfo(void);
void cmdc_hep_test_init_withInvalidDeviceInfo(void);
void cmdc_hep_test_destroy_request_response(CMDC_HEP_API_ClientHandle_t client_handle, CMDC_HEP_API_RequestHandle_t request_handle);
void cmdc_hep_test_destroy_all(void);
void cmdc_hep_response_listener_Cb(CMDC_HEP_API_NotifyResponse_t *response);
void cmdc_hep_test_retrieve_error_response(CMDC_HEP_API_NotifyResponse_t *response);
void cmdc_hep_test_print_error_response(void);
void cmdc_hep_test_mem_check_start(void);
void cmdc_hep_test_mem_check_end(void);
void cmdc_hep_test_main(CU_pSuite pSuite);
void assert_systemString(SYSTEMSTRING_Handle strHandle, char *charString);
void cmdc_hep_test_destroy_error_response(void);

CU_ErrorCode cmdc_hep_test_add_test_suite_init_term(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_reg_unreg(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_set_server_location(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_set_device_info(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_purchase_request(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_get_purchase_response(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_create_viewed_event(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_perform_request(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_destroy_request(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_destroy_response(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_server_error_handling(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_json_request_create(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_authorization_check_request(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_setting_filter_configuration(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_purchaseoptions_request(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_purchasetransaction_request(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_invalidParametersToAPIs(CU_pSuite pSuite);
CU_ErrorCode cmdc_hep_test_add_test_suite_purchasehistory_request(CU_pSuite pSuite);


#endif /* _CMDC_HEP_TEST_H */
