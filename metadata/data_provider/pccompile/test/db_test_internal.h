#ifndef __DB_TEST_INTERNAL_H__
#define __DB_TEST_INTERNAL_H__

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <ucos.h>
#include <semaphore.h>
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemlang.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemutil_dlist.h"
#include "systemutil_ctx.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "memman_api.h"
#include "memman.h"
#include "locator.h"

#include "type.h"
#include "xtvtypes.h"
#include "device.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicdb.h"
#include "apidbm.h"
#include "apievent.h"
#include "cdbcomn.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_common.h"
#include "service_internal.h"
#include "pkn_query.h"

/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vws_common.h"
#include "vws_json.h"

#include "dpa_json.h"

#define TEST_BOQUET_ID (0xDBDB)
#define MAX_QUERY_SIZE          256


extern DIAG_LOG_uiSegmentId_t   g_db_cuint_logging_id;

extern void CoreDebug(const char *msg_str, ...);

#define DB_MAX_CLIENTS          10

#define DB_CUNIT_EVENT         (0x48000000 + 0x35)
#define DB_CUNIT_Trigger_SUITE (0x48000000 + 0x36)

#define CUNIT_DSA_SUITE_REGISTER(cunit_suite_no,suite_num) \
                snprintf(cunit_suite_no,sizeof(cunit_suite_no),"suite");

void ProcessCunitListener(void *data);
void DB_Test_Harness_cunit_application(USHORT n_suites, USHORT suite_from, USHORT suite_to);
void DSA_Run_Tests(void);
void DSA_Set_Result_Format(char* test_suite_no);
BOOLEAN addTestSuite_DSA_Test_Harness(USHORT n_suites, USHORT suite_from, USHORT suite_to);

void * DB_CUNIT_Task(void * payload);

CU_ErrorCode DB_CUNIT_Suite1(void);
CU_ErrorCode DB_CUNIT_Suite2(void);


void Test_01_01_DP_Init(void);
void Test_01_02_DP_Init_Again(void);
void Test_01_03_DP_Term(void);
void Test_01_04_DP_Term_Again(void);
void Test_01_05_DP_CreateClient(void);
void Test_01_06_DP_MaxCreateClient(void);
void Test_01_07_DP_CheckEventLocks(void);
void Test_01_08_DP_CheckPKNGetStatement(void);

/* bookmark db test cases */
void Test_insert_bookmark(void);
void Test_delete_bookmark(void);

/* bookmark native packer test cases */
void Test_GetLastBookmarkIdForProgram ();
void test_get_book_info();
void Testbookmark_count();
void PKR_JSON_TEST_SUITE_FOR_GET_BOOKMARKS();

void Test_02_01_DBS_BasicPopulation(void);
void Test_03_01_DBS_BasicPopulation(void);
void Test_04_01_DBS_BasicPopulation(void);

/* DP Service JSON Packer Test Cases */
void Test_01_01_DPA(void);
void Test_01_02_DPA(void);
void Test_01_03_DPA(void);
void Test_01_04_DPA(void);
void Test_01_05_DPA(void);
void Test_01_06_DPA(void);
void Test_01_07_DPA(void);
void Test_01_08_DPA(void);
void Test_01_09_DPA(void);
void Test_01_10_DPA(void);
void Test_01_11_DPA(void);
void Test_01_12_DPA(void);
void Test_01_13_DPA(void);
void Test_01_14_DPA(void);
void Test_01_15_DPA(void);
void Test_01_16_DPA(void);
void Test_01_17_DPA(void);
void Test_01_18_DPA(void);
void Test_01_19_DPA(void);
void Test_01_20_DPA(void);

/* DP Content JSON Packer Test Cases */
void Test_02_01_DPA(void);
void Test_02_02_DPA(void);
void Test_02_03_DPA(void);
void Test_02_04_DPA(void);
void Test_02_05_DPA(void);
void Test_02_06_DPA(void);
void Test_02_07_DPA(void);
void Test_02_08_DPA(void);
void Test_02_09_DPA(void);
void Test_02_10_DPA(void);
void Test_02_11_DPA(void);
void Test_02_12_DPA(void);
void Test_02_13_DPA(void);
void Test_02_14_DPA(void);
void Test_02_15_DPA(void);
void Test_02_16_DPA(void);
void Test_02_17_DPA(void);
void Test_02_18_DPA(void);
void Test_02_19_DPA(void);
void Test_02_20_DPA(void);
void Test_02_21_DPA(void);

/* DP Content Facet JSON Packer Test Cases */
void Test_03_01_DPA(void);
void Test_03_02_DPA(void);
void Test_03_03_DPA(void);

/* bookmark json packer test cases */
void Test_04_01_bookmark(void);
void Test_04_02_bookmark(void);
void Test_04_03_bookmark(void);
void Test_04_04_bookmark(void);
void Test_04_05_bookmark(void);

/*DPA PPS Query test cases*/
void Test_05_01_DPA(void);
void Test_05_02_DPA(void);
void Test_05_03_DPA(void);
void Test_05_04_DPA(void);
void Test_05_05_DPA(void);

/*DPA Service Recommendatio Query test cases*/
void Test_06_01_DPA(void);
void Test_06_02_DPA(void);
void Test_06_03_DPA(void);
void Test_06_04_DPA(void);
void Test_06_05_DPA(void);
void Test_06_06_DPA(void);
void Test_06_07_DPA(void);

#endif /* __DB_TEST_INTERNAL_H__ */
