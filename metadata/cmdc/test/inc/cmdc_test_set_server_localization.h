#ifndef _CMDC_TEST_SET_SERVER_LOCALIZATION_H
#define _CMDC_TEST_SET_SERVER_LOCALIZATION_H

void test_cmdc_set_server_location_invalidParam_cunit(void);
void test_cmdc_set_server_location_noCmdcInit_cunit(void);
void test_cmdc_set_server_location_noNull_cunit(void);
void test_cmdc_set_server_location_Null_cunit(void);
void test_cmdc_set_server_location_twice_cunit(void);

void test_cmdc_set_server_details_invalidParam_cunit(void);
void test_cmdc_set_server_details_noCmdcInit_cunit(void);
void test_cmdc_set_server_details_noNull_cunit(void);
void test_cmdc_set_server_details_Null_cunit(void);
void test_cmdc_set_server_details_twice_cunit(void);

void test_cmdc_set_localization_nullParam_cunit(void);
void test_cmdc_set_localization_noCmdcInit_cunit(void);
void test_cmdc_set_localization_success_cunit(void);

void test_cmdc_set_clientInfo_invalidParam_cunit(void);
void test_cmdc_set_clientInfo_noCmdcInit_cunit(void);
void test_cmdc_set_clientInfo_success_cunit(void);

#endif
