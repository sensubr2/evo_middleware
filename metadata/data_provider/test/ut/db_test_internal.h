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
#ifndef ENABLE_LEGACY_VSOAPI_SUPPORT
#include "db_client_api.h"
#include "dp_common.h"
#include "service_internal.h"
#endif
#if 0
#include "pkn_query.h"
#endif
/* VWSS includes */
#include "vwss_api.h"
#include "vwss_diag.h"
#include "vws_common.h"
#include "vws_json.h"

#include "sqlite3.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "dp_db_util.h"

#include "dpa_json.h"

#define TEST_BOQUET_ID (0xDBDB)
#define MAX_QUERY_SIZE          256


extern DIAG_LOG_uiSegmentId_t   g_db_cuint_logging_id;

extern void CoreDebug(const char *msg_str, ...);

/**
 * EOK macro if not already defined */
#ifndef EOK
#define EOK   0
#endif

/**
 * Macros to check function return codes
 */
 #ifndef ERR_IS_OK
#define ERR_IS_OK(err_no)    ((err_no) == EOK)
#endif
#ifndef ERR_IS_NOTOK
#define ERR_IS_NOTOK(err_no) (!ERR_IS_OK((err_no)))
#endif

#define DB_MAX_CLIENTS          10

#define DB_CUNIT_EVENT         (0x48000000 + 0x35)
#define DB_CUNIT_Trigger_SUITE (0x48000000 + 0x36)

#define CUNIT_DSA_SUITE_REGISTER(cunit_suite_no,suite_num) \
                snprintf(cunit_suite_no,sizeof(cunit_suite_no),"suite");

/* Use this macro for SUCCESS or NO_DATA_FOUND cases */
#define SYSTEM_STATUS_OK_OR_NO_DATA(return_status) \
        (return_status == DP_API_STATUS_SUCCESS_NO_DATA \
            || SYSTEM_STATUS_IS_OK(return_status))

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
void Test_01_21_DPA(void);
void Test_01_22_DPA(void);
void Test_01_23_DPA(void);
void Test_01_24_DPA(void);
void Test_01_25_DPA(void);
void Test_01_26_DPA(void);
void Test_01_27_DPA(void);

/* DP Service 3rd party services Packer Test Cases */
void Test_01_28_DPA(void);
void Test_01_29_DPA(void);
void Test_01_30_DPA(void);
void Test_01_31_DPA(void);
void Test_01_32_DPA(void);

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
void Test_02_22_DPA(void);
void Test_02_23_DPA(void);
void Test_02_24_DPA(void);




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
void Test_05_00_DPA(void);
void Test_05_01_DPA(void);
void Test_05_02_DPA(void);
void Test_05_03_DPA(void);
void Test_05_04_DPA(void);
void Test_05_05_DPA(void);
void Test_05_06_DPA(void);
void Test_05_07_DPA(void);
void Test_05_08_DPA(void);
void Test_05_09_DPA(void);
void Test_05_10_DPA(void);
void Test_05_11_DPA(void);
void Test_05_12_DPA(void);
void Test_05_13_DPA(void);
void Test_05_14_DPA(void);
void Test_05_15_DPA(void);
void Test_05_16_DPA(void);
void Test_05_17_DPA(void);
void Test_05_18_DPA(void);
void Test_05_19_DPA(void);
void Test_05_20_DPA(void);
void Test_05_21_DPA(void);
void Test_05_22_DPA(void);
void Test_05_23_DPA(void);
void Test_05_24_DPA(void);
void Test_05_25_DPA(void);
void Test_05_26_DPA(void);
void Test_05_27_DPA(void);
void Test_05_28_DPA(void);
void Test_05_29_DPA(void);
void Test_05_30_DPA(void);
void Test_05_31_DPA(void);
void Test_05_32_DPA(void);
void Test_05_33_DPA(void);
void Test_05_34_DPA(void);
void Test_05_35_DPA(void);
void Test_05_36_DPA(void);
void Test_05_37_DPA(void);
void Test_05_38_DPA(void);
void Test_05_39_DPA(void);
void Test_05_40_DPA(void);
void Test_05_41_DPA(void);
void Test_05_42_DPA(void);
void Test_05_43_DPA(void);
void Test_05_44_DPA(void);
void Test_05_45_DPA(void);
void Test_05_46_DPA(void);
void Test_05_47_DPA(void);
void Test_05_48_DPA(void);
void Test_05_49_DPA(void);
void Test_05_50_DPA(void);
void Test_05_51_DPA(void);
void Test_05_52_DPA(void);
void Test_05_53_DPA(void);
void Test_05_54_DPA(void);
void Test_05_55_DPA(void);
void Test_05_56_DPA(void);
void Test_05_57_DPA(void);
void Test_05_58_DPA(void);
void Test_05_59_DPA(void);
void Test_05_60_DPA(void);
void Test_05_61_DPA(void);
void Test_05_62_DPA(void);
void Test_05_63_DPA(void);
void Test_05_64_DPA(void);
void Test_05_65_DPA(void);
void Test_05_66_DPA(void);
void Test_05_67_DPA(void);
void Test_05_68_DPA(void);
void Test_05_69_DPA(void);
void Test_05_70_DPA(void);
#ifdef ENABLE_SYNC_AND_GO
void Test_05_71_DPA(void);
void Test_05_72_DPA(void);
void Test_05_73_DPA(void);
void Test_05_74_DPA(void);
void Test_05_75_DPA(void);
void Test_05_76_DPA(void);
void Test_05_77_DPA(void);
void Test_05_78_DPA(void);
void Test_05_79_DPA(void);
void Test_05_80_DPA(void);
void Test_05_81_DPA(void);
#endif

/*DPA Service Recommendatio Query test cases*/
void Test_06_01_DPA(void);
void Test_06_02_DPA(void);
void Test_06_03_DPA(void);
void Test_06_04_DPA(void);
void Test_06_05_DPA(void);
void Test_06_06_DPA(void);
void Test_06_07_DPA(void);

/*DPA UPM HH Query testcase*/
void Test_07_01_DPA(void);

/*DPA UPM UserProfile Query testcase*/
void Test_08_01_DPA(void);

#ifdef ENABLE_REF_API_SUPPORT
/* RefApi - Agg Library Planner listing testcases */
void Test_01_01_REF_LIB_DPA(void); /* Full planner list */
void Test_01_02_REF_LIB_DPA(void); /* Invalid HTTP Method */
void Test_01_03_REF_LIB_DPA(void); /* Invalid URL */

/* Filter and sort related tests */
void Test_01_04_REF_LIB_DPA(void); /* Filter bookingType=event */
void Test_01_05_REF_LIB_DPA(void); /* Filter bookingType=manual */
void Test_01_06_REF_LIB_DPA(void); /* Filter bookingType with multiple valid values */
void Test_01_07_REF_LIB_DPA(void); /* Filter bookingType with multiple invalid values */
void Test_01_08_REF_LIB_DPA(void); /* Filter bookingType with multiple invalid values */
void Test_01_09_REF_LIB_DPA(void); /* Sort by title in ascending order */
void Test_01_10_REF_LIB_DPA(void); /* Sort by title in ascending order */
void Test_01_11_REF_LIB_DPA(void); /* Sort by date in ascending order */
void Test_01_12_REF_LIB_DPA(void); /* Sort by date in descending order */
void Test_01_13_REF_LIB_DPA(void); /* Sort by type in ascending order */
void Test_01_14_REF_LIB_DPA(void); /* Sort by type in descending order */
void Test_01_15_REF_LIB_DPA(void); /* Filter recordingState with multiple valid values */
void Test_01_16_REF_LIB_DPA(void); /* Filter recordingState with multiple valid values */
void Test_01_17_REF_LIB_DPA(void); /* Filter recordingState with multiple invalid values */
void Test_01_18_REF_LIB_DPA(void); /* Filter recordingState with multiple invalid values */
void Test_01_19_REF_LIB_DPA(void); /* Filter recordingState with single valid value but incorrect filter name */
void Test_01_20_REF_LIB_DPA(void); /* Filter recordingContentState with single valid value */
void Test_01_21_REF_LIB_DPA(void); /* Filter recordingContentState with multiple valid values */
void Test_01_22_REF_LIB_DPA(void); /* Filter recordingContentState with multiple values & incorrect filter name */
void Test_01_23_REF_LIB_DPA(void); /* Filter 'embed' with valid value */
void Test_01_24_REF_LIB_DPA(void); /* Filter 'embed' with invalid value */
void Test_01_25_REF_LIB_DPA(void); /* Filter 'embed' with incorrect filter name */
void Test_01_26_REF_LIB_DPA(void); /* Multiple filters with valid values */
void Test_01_27_REF_LIB_DPA(void); /* Multiple filters with valid values */
void Test_01_28_REF_LIB_DPA(void); /* Multiple filters with valid values */
void Test_01_29_REF_LIB_DPA(void); /* Multiple filters with valid values */
void Test_01_30_REF_LIB_DPA(void); /* Multiple filters with invalid values */
void Test_01_31_REF_LIB_DPA(void); /* Multiple filters with invalid values */

/* Pagination related tests */
void Test_01_32_REF_LIB_DPA(void); /* Pagination request with default params */
void Test_01_33_REF_LIB_DPA(void); /* Pagination request with valid offset */
void Test_01_34_REF_LIB_DPA(void); /* Pagination request with valid offset (negative) */
void Test_01_35_REF_LIB_DPA(void); /* Pagination request with invalid offset */
void Test_01_36_REF_LIB_DPA(void); /* Pagination request with valid limit */
void Test_01_37_REF_LIB_DPA(void); /* Pagination request with invalid limit */
void Test_01_38_REF_LIB_DPA(void); /* Pagination request with invalid limit (negative) */
void Test_01_39_REF_LIB_DPA(void); /* Pagination request with valid locator */
void Test_01_40_REF_LIB_DPA(void); /* Pagination request with invalid locator */
void Test_01_41_REF_LIB_DPA(void); /* Pagination request with valid combination */
void Test_01_42_REF_LIB_DPA(void); /* Pagination request with invalid combination */
void Test_01_43_REF_LIB_DPA(void); /* Pagination request with invalid combination (negative limit) */

#ifdef ENABLE_SYNC_AND_GO
void Test_01_44_REF_LIB_DPA(void); /* Planner List 'embed' with valid value for transcode bookings */
void Test_01_45_REF_LIB_DPA(void); /* Planner List 'embed' filter with incorrect name */
void Test_01_46_REF_LIB_DPA(void); /* Planner List multiple filters along with transcodeBooking embed */
void Test_01_47_REF_LIB_DPA(void); /* Planner List - Use both event and transcode booking embed values */
#endif
void Test_01_48_REF_LIB_DPA(void); /* Planner List :PDL filters [Booking Type, Download and Content State]*/

void Test_01_49_REF_LIB_DPA(void); /* Planner List - Use the filter 'embed' with valid reminder value */
void Test_01_50_REF_LIB_DPA(void); /* Planner List - Use the filter 'embed' with invalid reminder value */
void Test_01_51_REF_LIB_DPA(void); /* Planner List - Use the filter 'embed' with valid reminder value but invalid method */
void Test_01_52_REF_LIB_DPA(void); /* Planner List - Use the filter 'season' with valid value */
void Test_01_53_REF_LIB_DPA(void); /* Planner List - Use the filter 'season' with multiple valid value with comma separated */
void Test_01_54_REF_LIB_DPA(void); /* Planner List - Use the filter 'season' with invalid value */
void Test_01_55_REF_LIB_DPA(void); /* Planner List - Use the filter 'season' with invalid value */
void Test_01_56_REF_LIB_DPA(void); /* Planner List - Use the filter 'season' with valid values and embed option */
void Test_01_57_REF_LIB_DPA(void); /* SignUp List - Valid and Invalid test cases */

/*Transcode state filter related tests*/
#ifdef ENABLE_SYNC_AND_GO
void Test_01_58_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with valid value for transcodeState */
void Test_01_59_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with multiple valid value for transcodeState */
void Test_01_60_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with invalid value for transcodeState */
void Test_01_61_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with valid value for transcodeState & valid booking type as event */
void Test_01_62_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with valid value for transcodeState & valid booking type as vod */
void Test_01_63_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with valid value for transcodeState & invalid booking type */
void Test_01_64_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with valid value for transcodeState & valid booking type.as event & vod */
void Test_01_65_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with invalid name */
void Test_01_66_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with valid value for transcodeState & embed filter as transcodeBooking */
void Test_01_67_REF_LIB_DPA(void); /* Use the filter 'transcodeState' with valid value & embed filter as transcodeBooking & booking type as event & vod */
#endif

/* Planner filter : Collapse [TRUE/FALSE] */
void Test_01_68_REF_LIB_DPA(void); /* Planner List - Invalid test scenrio w.r.t Collapse */
void Test_01_69_REF_LIB_DPA(void); /* Planner List - Success Test Cases with Collapse 'TRUE' */
void Test_01_70_REF_LIB_DPA(void); /* Planner List - Success Test Cases with Collapse 'FALSE' */

/* Planner filter : reminderState */
void Test_01_71_REF_LIB_DPA(void); /* Planner List - Invalid test scenario with incorrect reminderState */
void Test_01_72_REF_LIB_DPA(void); /* Planner List - Success Test Cases with correct reminderState */
#ifdef ENABLE_SYNC_AND_GO
void Test_01_73_REF_LIB_DPA(void); /* Planner List - Test the combination of filters */
#endif
void Test_01_74_REF_LIB_DPA(void); /* Planner List - Test the combination of filters - q search*/
#if defined (ENABLE_SYNC_AND_GO) && defined (FEATURE_SERIES_TRANSCODE_SUPPORT)
void Test_01_75_REF_LIB_DPA(void); /* Planner List - Test embed=transcodeBooking,seasonTranscodeBooking - Valid Combination*/
void Test_01_76_REF_LIB_DPA(void); /* Planner List - embed=seasonTranscodeBooking - Valid Combination*/
void Test_01_77_REF_LIB_DPA(void); /* Test embed=seasonTranscodeBookingss - InValid, should fail */
void Test_01_78_REF_LIB_DPA(void); /* Test Test embed=transcodeSeasonBooking with collapse true - Valid Combination */
void Test_01_79_REF_LIB_DPA(void); /* Test embed=transcodeSeasonBooking with collapse true - Invalid Test, should fail */
void Test_01_80_REF_LIB_DPA(void); /* Test embed=transcodeSeasonBooking with bookingType=season - Valid Test */
void Test_01_81_REF_LIB_DPA(void); /* Test embed=transcodeSeasonBooking with bookingType=season - Invalid Test, should fail */
#endif
void Test_01_82_REF_LIB_DPA(void); /* Test Test collapse=true and seriesFilter=onlySeries - valid test */
void Test_01_83_REF_LIB_DPA(void); /* Test collapse=true and seriesFilter=onlySeriessss - invalid test, should fail */
void Test_01_84_REF_LIB_DPA(void); /* Test "sort=-date,+title" date in descending and title in ascending if asset has same time, valid test */
void Test_01_85_REF_LIB_DPA(void); /* Test "sort=-date,-title" date in descending and title in descending if asset has same time, valid test */
void Test_01_86_REF_LIB_DPA(void); /*Test "bookingType=remote"  - valid test */
void Test_01_87_REF_LIB_DPA(void); /*Test "bookingType=remoteeeeeee"  - invalid test */
#ifdef ENABLE_REMOTE_OPERATOR_BOOKING
void Test_01_88_REF_LIB_DPA(void); /*Test "bookingType=remoteOperator"  - valid test */
void Test_01_89_REF_LIB_DPA(void); /*Test "bookingType=remoteOpppperator"  - invalid test */
#endif /* ENABLE_REMOTE_OPERATOR_BOOKING */
/* RefApi - user Profiles favoriteslisting testcases */
void Test_01_01_REF_USER_PROF_DPA(void); /* valid URl request */
void Test_01_02_REF_USER_PROF_DPA(void); /* Invalid HTTP Method */
void Test_01_03_REF_USER_PROF_DPA(void); /* Invalid URL */
void Test_01_04_REF_USER_PROF_DPA(void); /* Invalid URL */
void Test_01_05_REF_USER_PROF_DPA(void); /* Invalid user profile ID*/
void Test_01_06_REF_USER_PROF_BLK_DPA (void); /* valid URl request fro getting blocked channels*/


/*START /channels*/
void Test_01_01_REF_CHANNELS_DPA(void); /* 01 - Channel List - Correct Path /Channels */
void Test_01_02_REF_CHANNELS_DPA(void); /* 02 - Channel List - Correct path, but Path length is 0 */
void Test_01_03_REF_CHANNELS_DPA(void); /* 03 - Channel List - Path is NULL  */
void Test_01_04_REF_CHANNELS_DPA(void); /* 04 - Channel List - invalid method PUT */
void Test_01_05_REF_CHANNELS_DPA(void); /* 05 - Channel List - CallBack  NULL */
void Test_01_06_REF_CHANNELS_DPA(void); /* 06 - Channel List - Req Param  NULL */
void Test_01_07_REF_CHANNELS_DPA(void); /* 07 - Channel List - Valid request wrt pagination */
void Test_01_08_REF_CHANNELS_DPA(void); /* 08 - Channel List - Invalid request wrt pagination */
void Test_01_09_REF_VALID_CHANNELS_NO_QUERY_DPA(void); /* 09 Valid channel list /channels/{channelId} with no params */
void Test_01_10_REF_VALID_CHANNELS_VALID_QUERY_DPA(void); /* 09 Valid channel list /channels/{channelId} with query params */
void Test_01_11_REF_INVALID_CHANNELS_DPA(void);  /* 11 invalid Valid channel list /channels/{channelId}*/
/*END /channels*/

/* RefApi - content instances test cases */
void Test_01_REF_CI_DPA(void); /* valid test case */
void Test_02_REF_CI_DPA(void); /* invalid path */
void Test_03_REF_CI_DPA(void); /* invalid path */
void Test_04_REF_CI_DPA(void); /* invalid path */
void Test_05_REF_CI_DPA(void); /* invalid method */
void Test_06_REF_CI_DPA(void); /* invalid method */
void Test_07_REF_CI_DPA(void); /* invalid path */
void Test_08_REF_CI_DPA(void); /* valid path */
void Test_09_REF_CI_DPA(void); /* invalid path */
void Test_10_REF_CI_DPA(void); /* invalid path */
void Test_11_REF_CI_DPA(void); /* invalid path */
void Test_12_REF_CI_DPA(void); /* Null validations */

/* RefApi - usb content listing test cases */
void Test_01_USB_CONTENT_LISTING_DPA(void); /* invalid request param path */
void Test_02_USB_CONTENT_LISTING_DPA(void); /* All invalid paramaters */
void Test_03_USB_CONTENT_LISTING_DPA(void);/*invalid json context*/
void Test_04_USB_CONTENT_LISTING_DPA(void);/*invalid POST*/
void Test_05_USB_CONTENT_LISTING_DPA(void);/*invalid limit query*/
void Test_06_USB_CONTENT_LISTING_DPA(void);/*invalid offset query*/
void Test_07_USB_CONTENT_LISTING_DPA(void);/*invalid offset & limit query*/
void Test_08_USB_CONTENT_LISTING_DPA(void);/*valid dir query*/
void Test_09_USB_CONTENT_LISTING_DPA(void);/*valid file query*/
void Test_10_USB_CONTENT_LISTING_DPA(void);/*invalid query name */

/* RefApi - GRID test cases */
#ifdef ENABLE_IBSI_SUPPORT
void Test_01_REF_GRID_DPA(void);/* 01 - Ref API valid grid query */
void Test_02_REF_GRID_DPA(void);/* 02 - Ref API valid grid query */
void Test_03_REF_GRID_DPA(void);/* 04 - Ref API grid query with negative duration*/
void Test_04_REF_GRID_DPA(void);/* 05 - Ref API grid query with negative limit*/
void Test_05_REF_GRID_DPA(void);/* 06 - Ref API valid pagination grid query */
void Test_06_REF_GRID_DPA(void);/* 07 - Ref API valid pagination grid query  with negative offset*/
void Test_07_REF_GRID_DPA(void);/* 08 - Ref API grid query  with invalid negative offset*/

/* RefApi - Content test cases*/
void Test_01_REF_CONTENT_DPA(void);/* 01 - Ref API valid content search query  with normal english string*/
void Test_02_REF_CONTENT_DPA(void);/* 02 - Ref API valid content search query  with  special character*/
void Test_03_REF_CONTENT_DPA(void);/* 03 - Ref API content search query with Invalid source*/
void Test_04_REF_CONTENT_DPA(void);/* 04 - Ref API content search query with empty  search string*/

#endif /* ENABLE_IBSI_SUPPORT */

#endif /* ENABLE_REF_API_SUPPORT */

#ifdef IP_REF_SI_CLIENT
void Test_01_REF_API_ProcessServiceListRequest(void);
void Test_02_REF_API_ProcessServiceListResponse_valid_payload(void);
void Test_03_REF_API_ProcessServiceListResponse_invalid_payload(void);
void Test_04_REF_API_ProcessServiceListResponse_http_code_204(void);
void Test_05_REF_API_ProcessServiceListResponse_http_code_400(void);
void Test_06_REF_API_ProcessServiceListResponse_http_code_404(void);
#endif

#ifdef ENABLE_INFINITE_UX_SUPPORT
void Test_01_MWBookingInfo(void);
void Test_02_MWBookingInfo(void);
void Test_03_MWBookingInfo(void);
void Test_04_MWBookingInfo(void);
void Test_05_MWBookingInfo(void);
void Test_06_MWBookingInfo(void);
void Test_07_MWBookingInfo(void);
void Test_08_MWBookingInfo(void);
void Test_09_MWBookingInfo(void);
void Test_10_MWBookingInfo(void);
void Test_11_MWBookingInfo(void);
void Test_12_MWBookingInfo(void);
void Test_13_MWBookingInfo(void);
void Test_14_MWBookingInfo(void);
void Test_15_MWBookingInfo(void);
void Test_16_MWBookingInfo(void);
void Test_17_MWBookingInfo(void);
#endif

#endif /* __DB_TEST_INTERNAL_H__ */
