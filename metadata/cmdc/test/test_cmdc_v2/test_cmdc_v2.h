/*
*
*    Copyright (c) NDS Limited 2011
*
*    P R O P R I E T A R Y & C O N F I D E N T I A L
*
*    The copyright of this code and related documentation together with
*    any other associated intellectual property rights are vested in
*    NDS Limited and may not be used except in accordance with the terms
*    of the licence that you have entered into with NDS Limited.
*    Use of this material without an express licence from NDS Limited
*    shall be an infringement of copyright and any other intellectual
*    property rights that may be incorporated with this material.
*
*/
#ifndef _TEST_CMDC_V2_H
#define _TEST_CMDC_V2_H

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

#include "CUnit.h"
#include "Automated.h"
#include "Basic.h"
#include "systemutil_thread.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "system_common.h"
#include "semaphore.h"

#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "cmdc_filter_sort.h"
#include "cmdc_property.h"
#define CMDC_TEST_SEM_TIMEOUT                                     150
#define CMDC_RESPONSE_WAIT_TIME                                   CMDC_TEST_SEM_TIMEOUT

#define CMDC_MALLOC(size)                                         malloc(size)



#define TEST_MAX_NUM_MEDIA_OBJECTS_PER_CONTENT                    2
#define TEST_MAX_NUM_DRM_OBJECTS_PER_CONTENT                      2
#define TEST_MAX_NUM_CREDIT_OBJECTS_PER_CONTENT                   2
#define TEST_MAX_NUM_GENRE_OBJECTS_PER_CONTENT                    2
#define TEST_MAX_NUM_WEBKEY_OBJECTS_PER_CONTENT                   2
#define TEST_MAX_NUM_MEDIA_OBJECTS_PER_CLASSIFICATION             2
#define TEST_MAX_NUM_KEYWORD_OBJECTS_PER_SUGGESTIONS              2
#define TEST_MAX_NUM_MATERIAL_OBJECTS_PER_CONTENT                 3
#define TEST_MAX_NUM_MEDIA_OBJECTS_PER_PROVIDER_GROUP             1
#define TEST_MAX_NUM_PARENTAL_RATING_OBJECTS_PER_MEDIA            1
#define TEST_MAX_NUM_MEDIA_OBJECTS_PER_SERVICE                    1
#define TEST_MAX_NUM_ABS_NDS_DELIVERY_OBJECTS_PER_SERVICE         1
#define TEST_MAX_NUM_SERVICE_GENRE_OBJECTS_PER_SERVICE            1
#define TEST_MAX_NUM_SRCADDRESS_OBJECTS_PER_OOBTUNNEL             1
#define TEST_MAX_NUM_DSTADDRESS_OBJECTS_PER_OOBTUNNEL             1
#define TEST_MAX_NUM_TABLE_OBJECTS_PER_OOBTUNNEL                  1

extern SYSTEM_STATUS CMDC_URLG_GenerateRequestURL_test(CMDC_API_Request_Handle request_handle,
                                                       uint8_t **pRequestURL);
extern SYSTEM_STATUS CMDC_URLG_FreeRequestURL_test(uint8_t *pRequestURL);
extern void cmdc_pb_test_init_all(CMDC_API_Client_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                           char *stbIdStr, char *householdIdStr);
extern void cmdc_pb_test_destroy_all(CMDC_API_Client_Handle clientHandle);
extern SYSTEM_STATUS CMDC_Update_SystemLocator(uint32_t cmdcSystemLocatorProtocol);
void cmdc_updateFreeMemory(void);
void cmdc_SetExpectedMemLeakSize(uint32_t expectedMemLeakSize);
SYSTEM_STATUS test_cmdc_GetStringFromHandle(SYSTEMSTRING_Handle  hdl, uint8_t **string);



int cmdc_test_init_suite(void);
int cmdc_test_clean_suite(void);
void cmdc_response_listener_Cb(CMDC_API_Notify_Response_t *response);
void urlgenerate(uint8_t *out_str, uint8_t *in_str);
void cmdc_pb_test_init_all(CMDC_API_Client_Handle *clientHandle, SYSTEMLANG_ISO639 *default_lang,
                           char *stbIdStr, char *householdIdStr);
void cmdc_pb_test_destroy_all(CMDC_API_Client_Handle clientHandle);

void cmdc_ExpectedMemLeakSize(uint32_t expectedMemLeakSize);


void cmdc_pb_destroy_request_response(CMDC_API_Client_Handle client_handle, CMDC_API_Request_Handle request_handle);
SYSTEM_STATUS Cmdc_GetStringFromHandle(SYSTEMSTRING_Handle hdl, uint8_t **string);
SYSTEM_STATUS TEST_WaitForResponse(int timeout);
SYSTEM_STATUS cmdc_pb_set_clientIdInfo(uint8_t *stbIdStr, uint8_t *householdIdStr);

CU_ErrorCode test_v2_cmdc_add_test_suite_property_related(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_request_configuration(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_filters_configuration(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_content_list_api(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_classification_api(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_ContentDetail(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_ContentOfferList(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_ServerStatus(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_CatalogueId(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_ContentDelivery(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_set_server_localisation_client_info(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_prop_collection(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_create_clone_destroy_request(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_register_unregister(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_SB_mock(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_property_id(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_filter_params(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_negative_response(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_content_suggestion(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_ProviderGroup(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_OfferContentList(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_ContentGroupMember(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_ResponseAPIs_NegativeCases(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_service_list_api(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_upgradesetparameter(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_market_api(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_content_recommendations(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_oob_config(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_OfferDetail(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_grid_list_api(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_time_offset(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_oob_configuration(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_set_unset_monitor_callback(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_cJSON_wrapper_tests(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_test_add_test_suite_set_device_info(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_pset(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_cmdc_availability_status(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_Util_SelectObjectsByCriteria_api(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_stateMachine(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_test_add_test_suite_set_communication_params(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_MultiwordSuggestion(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_chapter_api(CU_pSuite pSuite);
CU_ErrorCode cmdc_test_add_test_suite_json_request_create(CU_pSuite pSuite);
CU_ErrorCode cmdc_test_add_test_suite_invalidParametersToAPIs(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_test_add_test_suite_CMDCServerHealthAPI(CU_pSuite pSuite);
CU_ErrorCode test_v2_cmdc_add_test_suite_LabeledSuggestion(CU_pSuite pSuite);

#endif

