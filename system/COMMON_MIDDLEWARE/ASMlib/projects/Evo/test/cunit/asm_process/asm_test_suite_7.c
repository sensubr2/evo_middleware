/*
    Copyright (c) NDS Limited 2006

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

/******************************************************************************\
  \Include files
\******************************************************************************/
#include "asm_test_debug.h"
#include "asm_test_vgv.h"
#include "asm_test_suites.h"
#include "asm_test_utils.h"
#include "asm_test_common.h"
#include "asmlib_sd_common.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_record_info.h"
#include "asm_test_msm.h"
#include "asm_test_itc.h"
#include "asm_deviceman.h"

#include "sysinit_api.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

#define ASMLIB_TEST_DEBUG_PRINT_BUFFER(buff, size, max_size, debug_level) {\
	uint8_t *head = (uint8_t*)(buff);	\
	uint8_t * tail = (uint8_t*)(buff) + (((size) > (max_size)) ? (max_size) : (size)) ;	\
	while ((head + 10) <= tail) { \
	ASM_TEST_LOG_##debug_level##_10("%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x", \
			head[0],head[1],head[2],head[3],head[4],head[5],head[6],head[7],head[8],head[9]); \
		head += 10;\
	} \
	switch (tail - head) { \
		case 1:\
			ASM_TEST_LOG_##debug_level##_1("%02x",\
				head[0]);\
			break;\
		case 2:\
			ASM_TEST_LOG_##debug_level##_2("%02x %02x",\
				head[0], head[1]);\
			break;\
		case 3:\
			ASM_TEST_LOG_##debug_level##_3("%02x %02x %02x",\
				head[0], head[1], head[2]);\
			break;\
		case 4:\
			ASM_TEST_LOG_##debug_level##_4("%02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3]);\
			break;\
		case 5:\
			ASM_TEST_LOG_##debug_level##_5("%02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4]);\
			break;\
		case 6:\
			ASM_TEST_LOG_##debug_level##_6("%02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5]);\
			break;\
		case 7:\
			ASM_TEST_LOG_##debug_level##_7("%02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6]);\
			break;\
		case 8:\
			ASM_TEST_LOG_##debug_level##_8("%02x %02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6], head[7]);\
			break;\
		case 9:\
			ASM_TEST_LOG_##debug_level##_9("%02x %02x %02x %02x %02x %02x %02x %02x %02x",\
				head[0], head[1], head[2], head[3], head[4], head[5], head[6], head[7], head[8]);\
			break;\
		default:\
			break;\
	} \
	ASM_TEST_LOG_##debug_level##_0("[End Of Buff]");\
} 

#define ASM_TEST4_MAX_ENTRIES 5U

typedef struct _ASM_TEST_MSM_DATA_SAVED_MSG
{
	uint32_t	   data_length;
	uint8_t		   *pData;
}ASM_TEST_MSM_DATA_SAVED_MSG;

typedef struct ASM_TEST_ACTIVITY_RESPONSE_DATA_TAG_
{
  MCM_MEDIACONN_ACTIVITY_TYPE activity_type;
  ASM_DEVICEMAN_Activity activity;
} ASM_TEST_ACTIVITY_RESPONSE_DATA;

#define ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE (8192U)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static uint8_t AsmMsmStubsGlobalBuffer[ASM_MSM_STUBS_MAX_ASSIGNMENTS][ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_7(void);
static int asmTestSuiteCleanup_7(void);

static void asmTest7_0(void);
static void asmTest7_1(void);
static void asmTest7_1a(void);
static void asmTest7_1b(void);
static void asmTest7_1c(void);
static void asmTest7_2(void);
static void asmTest7_2a(void);
/*static void asmTest7_2b(void);*/
static void asmTest7_2c(void);
static void asmTest7_2d_1(void);
static void asmTest7_2d_2(void);
static void asmTest7_2d_2a(void);
static void asmTest7_2d_3(void);
static void asmTest7_3(void);
static void asmTest7_3a(void);
static void asmTest7_3b(void);
static void asmTest7_3c(void);
static void asmTest7_4(void);
static void asmTest7_4a(void);
static void asmTest7_4b(void);
static void asmTest7_5(void);
static void asmTest7_6(void);
static void asmTest7_7(void);
static void asmTest7_8(void);
static void asmTest7_9(void);
static void asmTest7_10(void);
static void asmTest7_11(void);
static void asmTest7_12(void);
static void asmTest7_13(void);
static void asmTest7_14(void);
static void asmTest7_15(void);
static void asmTest7_16(void);
static void asmTest7_17(void);
static void asmTest7_18(void);
static void asmTest7_18a(void);
static void asmTest7_19(void);
static void asmTest7_19a(void);
static void asmTest7_19b(void);
static void asmTest7_20(void);
static void asmTest7_21(void);
static void asmTest7_22(void);
static void asmTest7_23(void);
static void asmTest7_24(void);
static void asmTest7_25(void);
static void asmTest7_26(void);
static void asmTest7_27(void);

static void asmTest7_99(void);

static void asmTest7_test_rsi_data_not_saved(void);
static void asmTest7_test_saved_rsi_data(ASMLIB_SD_SIGNALING_DATA_EXT *expected_data_saved,
										 ASMLIB_SD_POINT_TYPE expected_point_type_mask);
static void asmTest7_test_saved_append_data(ASMLIB_SD_SIGNALING_DATA_EXT *expected_data_saved,
											ASMLIB_SD_POINT_TYPE expected_point_type_mask);

static void asmTestSuiteSaveDataCallback_7(ASM_COMMON_SESSION_HANDLE hSession,
										   uint32_t				data_length,
										   uint8_t	   			*pData,
										   xint64_t				position_by_time);

static void asmTest7_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel);

static SYSTEM_STATUS AsmTestParseUchar(
     uint8_t **pData, 
	 uint32_t *data_length,
     uint8_t *p_one_uchar);
static SYSTEM_STATUS AsmTestParseUlong(
     uint8_t **pData, 
	 uint32_t *data_length,
     uint32_t *p_one_ulong);
static SYSTEM_STATUS AsmTestParseXI64(
									  uint8_t **pData, 
									  uint32_t *data_length,
									  xint64_t *p_one_xi64);

void asmTest7_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity);

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_7[] = {
	{ "[7.0] Init MCM and ASM session", asmTest7_0 },
	{ "[7.1] Create record session", asmTest7_1 },
	{ "[7.2] Destroy record session1", asmTest7_4 },
	{ "[7.3] Create record session", asmTest7_1 },
	{ "[7.4] Send spot signal and save RSI out and in", asmTest7_2 },
	{ "[7.5] Destroy record session1", asmTest7_4 },
	{ "[7.6] Create record session", asmTest7_1 },
	{ "[7.7] Send 2 spots and save RSI out in|out and in", asmTest7_3 },
	{ "[7.8] Destroy record session1", asmTest7_4 },
	{ "[7.9] Create record session", asmTest7_1 },
	{ "[7.10] Send S1 miss rules and full S2: save only S2", asmTest7_5 },
	{ "[7.11] Destroy record session1", asmTest7_4 },
	{ "[7.12] Create record session", asmTest7_1 },
	{ "[7.13] Send S1 miss splice and full S2: save only S2", asmTest7_6 },
	{ "[7.14] Destroy record session1", asmTest7_4 },
	{ "[7.15] Create record session", asmTest7_1 },
	{ "[7.16] Send S1 miss index-out and full S2: save only S2", asmTest7_7 },
	{ "[7.17] Destroy record session1", asmTest7_4 },
	{ "[7.18] Create record session", asmTest7_1 },
	/*{ "[7.19] Send S1 miss splice-in and full S2: save only S2", asmTest7_8 },- irrelevant after splice_in triggered right after the RASP event*/
	{ "[7.20] Destroy record session1", asmTest7_4 },
	{ "[7.21] Disable dynamic", asmTest7_11 },
	{ "[7.22] Create record session", asmTest7_1c },
	{ "[7.23] Send S1 - not save", asmTest7_13 },
	{ "[7.24] Enable dynamic", asmTest7_12 },
	{ "[7.25] Destroy record session1", asmTest7_4 },

	/*---- record exceptions ---- */

	{ "[7.26] Create record session when create_index returns error status", asmTest7_1a },
	{ "[7.27] Send spot1 and check RSI out and in are NOT saved", asmTest7_2c},	/* try to save data - no crash happens (doesn't save when index is not open) */
	{ "[7.28] Destroy record session1", asmTest7_4 },

	{ "[7.29] Create record session", asmTest7_1 },
	{ "[7.30] Try to save spot when save_data returns error status", asmTest7_9 }, /* check there are no crashes*/
	{ "[7.30.0] Try to save another spot - should not save", asmTest7_3c }, /* check there are no crashes*/
	{ "[7.31] Destroy record session1", asmTest7_4 },

	{ "[7.32] Create record session", asmTest7_1 },
	{ "[7.33] Destroy record session when close_index returns error status", asmTest7_4a}, /* mark as closed anyway and don't crash */	

	{ "[7.34] Create record session when register to RASP returns error status", asmTest7_1b},
	{ "[7.35] Destroy record session1", asmTest7_4 },

	{ "[7.28] Create record session", asmTest7_1 },
	{ "[7.29] Destroy record session when unregister RASP returns error status", asmTest7_4b}, /* mark as unregistered anyway */


	/* check playback of background recording (WP428) */
/*	{ "[7.50] Create record session ", asmTest7_1a },
	{ "[7.51] Create playback session ", asmTest7_14 },
	{ "[7.52] Send signal spot and check record saved RSI out and in", asmTest7_3a },	
	{ "[7.53] Check playback playlist is empty ", asmTest7_15 },
	{ "[7.54] Send MDI spot and check playback playlist is M-S-M", asmTest7_16 },	
	{ "[7.55] check record has no playlist ", asmTest7_17 },	
	{ "[7.56] Destroy record session1", asmTest7_4 },
	{ "[7.57] Destroy playback session", asmTest7_18 },
*/

	/* check exception handling of background recording (WP427) */
	{ "[7.60.0] Set MSM record last position to 0 ", asmTest7_17 },
	{ "[7.60] Create record session ", asmTest7_1 },
	{ "[7.61] Send spot1 and check saved RSI out and in", asmTest7_2 },	
	{ "[7.62] MCM stop-free ", asmTest7_14 },
	{ "[7.63] Set MSM record last position ", asmTest7_16 },
	{ "[7.64] MCM prepare-run", asmTest7_15 },
	{ "[7.65] Send spot2 and check saves RSI include packet number and time offset with exception reset offset", asmTest7_2a },	
	{ "[7.66] Destroy record session", asmTest7_4 },

	/* S1|S2:  save s1_out, stop-free, restart, send s1_in|S2_out, check that only s2 is saved (s1 data is cleaned out)*/
	{ "[7.67] Set MSM record last position to 0 ", asmTest7_17 },
	{ "[7.68] Create record session ", asmTest7_1 },
	{ "[7.69] Send spot1_out and check saved RSI out", asmTest7_3a },	
	{ "[7.70] MCM stop-free ", asmTest7_14 },
	{ "[7.71] Set MSM record last position ", asmTest7_16 },
	{ "[7.72] MCM prepare-run", asmTest7_15 },
	{ "[7.73] Send spot1_in and spot2_out and check saves only spot2_out", asmTest7_3b },	
	{ "[7.74] Destroy record session", asmTest7_4 },

	/* disable dynamic in the middle of spot, check that spot is saved */
	{ "[7.75] Create record session", asmTest7_1 },
	{ "[7.76] Send S1 out - save", asmTest7_18 },
	{ "[7.77] Disable dynamic", asmTest7_11 },
	{ "[7.78] Send S1 in - save", asmTest7_18a },
	{ "[7.79] Send S2 - not save", asmTest7_3c },
	{ "[7.80] Enable dynamic", asmTest7_12 },
	{ "[7.81] Send S3 - save", asmTest7_19 },/* enableStrategy=true*/
	{ "[7.82] Destroy record session1", asmTest7_4 },

	/* Test Spots with less than 10 seconds main inbetween */
	{ "[7.83] Create record session", asmTest7_1 },
	{ "[7.84] Send Spot1 and Spot2 with 10Sec main inbetween", asmTest7_24 },
	{ "[7.85] Destroy record session", asmTest7_4 },

	/* Test for overlapping splice points */
	
	{ "[7.85a] Create record session", asmTest7_1 },
	{ "[7.85b] Send spot 210 R, S and Index out and save", asmTest7_2d_1 },
	{ "[7.85c] Send spot 201 R, S and Index out, check not saved as it overlaps 210", asmTest7_19a },
	{ "[7.85d] Send spot 210 Index in and save", asmTest7_2d_2 },
	{ "[7.85e] Send spot 202 R, S and Index out and save", asmTest7_2d_3 },
	{ "[7.85f] Destroy record session", asmTest7_4 },

	/* As above but with missing RASP for overlapping splice point - seems to reveal another latent bug - so comment out until
	behaviour fully understood / fixed - ref MSCQ2111611
	
	{ "[7.85m] Create record session", asmTest7_1 },
	{ "[7.85n] Send spot 210 R, S & Index out and save", asmTest7_2d_1 },
	{ "[7.85o] Send spot 201 R, S & Ommit Index out, check not saved as it overlaps 210", asmTest7_19b }, // omits the RASP 
	{ "[7.85p] Send spot 210 Index in and save - rasp should be discarded as prev RASP not sent", asmTest7_2d_2a},
	{ "[7.85q] Send spot 202 R, S & Index out and save", asmTest7_2d_3 },
	{ "[7.85r] Destroy record session", asmTest7_4 },*/
	
	/*
	{ "[7.67] Create record session ", asmTest7_1a },
	{ "[7.68] Send spot1 and check saved RSI out and in", asmTest7_2 },	
	{ "[7.69] Send spot2 rules ", asmTest7_17 },	
	{ "[7.70] MCM stop-free ", asmTest7_14 },
	{ "[7.71] MCM prepare-run", asmTest7_15},
	{ "[7.72] Send spot2 splice and check saves RSI out and in", asmTest7_18 },	
	{ "[7.73] Destroy record session", asmTest7_4 },
*/
	{ "[7.86] Terminate MCM and ASM session", asmTest7_99 },

	/* change config file with strategy=0, test record: enable,save,disable,save,enable,save */
	{ "[7.87] Shutdown", asmTest7_22 },
	{ "[7.88] Change config file to enable strategy=0", asmTest7_20 },
	{ "[7.89] init - prepare - run", asmTest7_23 },
	{ "[7.90] Init MCM and ASM session", asmTest7_0 },
	{ "[7.91] Create record session", asmTest7_1 },
	{ "[7.92] Send S1 out - save", asmTest7_18 },
	{ "[7.93] Disable dynamic", asmTest7_11 },
	{ "[7.94] Send S1 in - save", asmTest7_18a },
	{ "[7.95] Send S2 - not save", asmTest7_3c },
	{ "[7.96] Enable dynamic", asmTest7_12 },
	{ "[7.97] Send S3 - not save", asmTest7_19a },/* enableStrategy=false*/
	{ "[7.98] Destroy record session1", asmTest7_4 },
	{ "[7.99] Terminate MCM and ASM session", asmTest7_99 },
	{ "[7.100] Shutdown", asmTest7_22 },
	{ "[7.101] Restore config file", asmTest7_21 },
	{ "[7.102] init - prepare - run", asmTest7_23 },
	{ "[7.103] Init MCM and ASM session", asmTest7_0 },

	{ "[7.104] Terminate MCM and ASM session", asmTest7_99 },

	/* change config file with enable recording adsmart cues = 1, test record: enable,save,disable,save,enable,save */
	{ "[7.105] Shutdown", asmTest7_22 },
	{ "[7.106] Change config file to enable recording adsmart cues = 1", asmTest7_26},
	{ "[7.107] init - prepare - run", asmTest7_23 },
	{ "[7.108] Init MCM and ASM session", asmTest7_0 },
	{ "[7.109] Create record session", asmTest7_1 },
	{ "[7.110] Send S1 out - save", asmTest7_18 },
	{ "[7.111] Disable dynamic", asmTest7_11 },
	{ "[7.112] Send S1 in - save", asmTest7_18a },
	{ "[7.113] Send spot S2 R,S and Index and save", asmTest7_19 },
	{ "[7.114] Enable dynamic", asmTest7_12 },
	{ "[7.115] Send spot S3 R,S and Index and save", asmTest7_25},
	{ "[7.116] Destroy record session1", asmTest7_4 },
	{ "[7.117] Terminate MCM and ASM session", asmTest7_99 },
	{ "[7.118] Shutdown", asmTest7_22 },
	{ "[7.119] Restore config file", asmTest7_27},
	{ "[7.120] init - prepare - run", asmTest7_23 },
	{ "[7.121] Init MCM and ASM session", asmTest7_0 },

	{ "[7.122] Terminate MCM and ASM session", asmTest7_99 },

	

};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

void asmTest7_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity)
{
  ASM_TEST_ACTIVITY_RESPONSE_DATA activity_response_data;
  
  DIAG_DECLARE_FUNCTION("asmTest7_RequestMCMActivityNotification");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
		sizeof(activity_response_data), &activity_response_data);
  
  CU_ASSERT_EQUAL_FATAL(activity_response_data.activity,activity);
  CU_ASSERT_EQUAL_FATAL(activity_response_data.activity_type, activity_type);
  ASM_TEST_LOG_LOW_REPORT_2("received notification of activity response. activity_type = %d, activity = %d", activity_type, activity);
}

/*===========================================================================*/

static void asmTest7_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_0");
	
	ASM_TEST_LOG_FN_ENTRY();
	
	InitAndRegisterMCM();
	InitASMSession();
	
	return;
}
/*===========================================================================*/
static void asmTest7_1(void)
{
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_1");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_Time_DelayMilli(250U);
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_point_type_mask = E_ASMLIB_SD_POINT_APPEND_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_APPEND_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 0);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 0);
	asmTest7_test_saved_append_data(&expected_data_saved,
		E_ASMLIB_SD_POINT_APPEND_POINT);

	return;
}
/*===========================================================================*/
static void asmTest7_1a(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_1a");
	ASM_TEST_LOG_FN_ENTRY();
	
	ASM_TEST_LOG_LOW_REPORT_0("ASM SESSION TESTS WITH ERROR PARAMS START!!!");
	AsmMsmStubsSetMSMIndexReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_ERROR,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK);
	
	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_Time_DelayMilli(250U);
	
	AsmMsmStubsSetMSMIndexReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK);
	
	return;
}
/*===========================================================================*/
static void asmTest7_1b(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_1b");
	ASM_TEST_LOG_FN_ENTRY();
	
	AsmMsmStubsSetMSMRASPReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_ERROR,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_ERROR,
		MSM_INDEXER_STATUS_OK);
	
	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_Time_Delay(1U);
	
	AsmMsmStubsSetMSMRASPReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK);
	
	return;
}
static void asmTest7_1c(void)
{
	/* no append point saved because dynamic is disabled */
	DIAG_DECLARE_FUNCTION("asmTest7_1c");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	asmTest7_test_rsi_data_not_saved();

	return;
}

/*===========================================================================*/
/*===========================================================================*/
/* sending one full normal spot */
static void asmTest7_2(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_2");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	 expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

}

static void asmTest7_2a(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x03,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
			0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
			/* data format */ 0x01,
			/* data length */ 0xF0,0x06,
			/* descriptor tag */ 0x01,
			/* descriptor length */ 0x04,
			/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_2a");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_DelayMilli(500U);
	
	// Si1
	
	// Io2
	/* send index out (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = (E_ASMLIB_SD_POINT_OUT_POINT);
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 3;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,193113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=(E_ASMLIB_SD_POINT_OUT_POINT);
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 1200);  /* 500 + 700*/
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 160); /* 50 + 110 */
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,193113124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
 

	// Ii2
	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 3;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,195813124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 1300); /* 600 + 700*/
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 190); /* 80 + 110 */
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,195813124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);


	AsmMsmStubsClearAssignmentData();

}

#if 0
static void asmTest7_2b(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_2b");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 0);
	nPacketNumber = i32_to_xint64_t(0, 0);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);


	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 30);
	nPacketNumber = i32_to_xint64_t(0, 100);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600); /* 500 + 100*/
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80); /* 50 + 30 */
	 expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

	AsmMsmStubsClearAssignmentData();
}
#endif
/*===========================================================================*/
/* check that saving fails (in mpl) */
static void asmTest7_2c(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest7_2c");

	ASM_TEST_LOG_FN_ENTRY();

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is NOT saved */
	asmTest7_test_rsi_data_not_saved();

}

/* sending spot 210 rules, splice and index out, save & check */
static void asmTest7_2d_1(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x30,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_2d_1");

	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(210U));
	ASM_TEST_Time_Delay(1U);

	ASM_ATM_STUB_Notify(210U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(210U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 0x30;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,0x052074C4);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,0x052074C4);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
}

/* sending spot 210 index in, save & check */
static void asmTest7_2d_2(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x30,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_2d_2");

	ASM_TEST_LOG_FN_ENTRY();

	/* send index in (should be sent after splice_in) */
	ASM_TEST_Time_Delay(5U);
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,0x0549A7A4);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	 expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,0x0549A7A4);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

}

static void asmTest7_2d_2a(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest7_2d_2a");

	ASM_TEST_LOG_FN_ENTRY();

	/* send index in (should be sent after splice_in) */
	ASM_TEST_Time_Delay(5U);
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is NOT saved */
	asmTest7_test_rsi_data_not_saved();

}

/* sending spot 202 rules, splice and index out, save & check */
static void asmTest7_2d_3(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x22,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_2d_3");

	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(202U));

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(202U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 90);
	nPacketNumber = i32_to_xint64_t(0, 1000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 0x30;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0, 0x05651EE4);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 1000);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 90);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0, 0x05651EE4);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
}

/* sending two full b2b normal spots */
static void asmTest7_3(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	uint8_t		  expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
			0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
			/* data format */ 0x01,
			/* data length */ 0xF0,0x06,
			/* descriptor tag */ 0x01,
			/* descriptor length */ 0x04,
			/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_3");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// R1
	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So1
	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	// Io1
	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

	ASM_TEST_Time_Delay(20U);

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);
	
	// Si1
	
	// Ii1, Io2
	/* send index in_out (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_out_point is saved correctly */
	expected_point_type_mask = (E_ASMLIB_SD_POINT_IN_POINT | E_ASMLIB_SD_POINT_OUT_POINT);
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	expected_data_saved.p_index_event.point_type=(E_ASMLIB_SD_POINT_OUT_POINT | E_ASMLIB_SD_POINT_IN_POINT);
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
 
	// Si2
	// Ii2
	/* send index_in */
	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 800);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 201;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,90513124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 800);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,90513124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	

}

/* send S1_out */
static void asmTest7_3a(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
//	uint8_t		  expected_rules_payload2[56] = {
//		/* data format */ 0x00,
//		/* data length */ 0xF0,0x2C,
//		/* version */ 0x00,
//		/* avail id */0x00,0x00,0x00,0x21,
//		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
//		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
//		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
//		/* data format */ 0x01,
//		/* data length */ 0xF0,0x06,
//		/* descriptor tag */ 0x01,
//		/* descriptor length */ 0x04,
//		/* encoding profile */ 0x08,0xFF,0x23,0xFF
//	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_3a");

	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// R1
	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So1
	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	// Io1
	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

}

/* send S1_in and S2_out, only S2_out saved*/
static void asmTest7_3b(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	uint8_t		  expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_3b");

	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	ASM_TEST_Time_Delay(19U);

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);

	// Si1

	// Ii1, Io2
	/* send index in_out (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that only out_point of S2 is saved */
	expected_point_type_mask = (E_ASMLIB_SD_POINT_OUT_POINT);
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=(E_ASMLIB_SD_POINT_OUT_POINT);
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, (600+700));//+700
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, (80+110)); //+110
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
}

/* send S2_out check it is not saved (due to previous errors in save) */
static void asmTest7_3c(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	
	DIAG_DECLARE_FUNCTION("asmTest7_3c");

	ASM_TEST_LOG_FN_ENTRY();

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(202U));

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(202U));
	ASM_TEST_Time_DelayMilli(500U);

	// Io2
	/* send index out (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that S2_out is not saved */
	asmTest7_test_rsi_data_not_saved();

}

/* Send S1 miss rules and full S2: save only S2 */
static void asmTest7_5(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	uint8_t		  expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
			0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
			/* data format */ 0x01,
			/* data length */ 0xF0,0x06,
			/* descriptor tag */ 0x01,
			/* descriptor length */ 0x04,
			/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_5");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// So1
	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	// Io1
	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* out_point is not saved (missing rules) */

	ASM_TEST_Time_Delay(20U);

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);
	
	// Si1
	
	// Ii1, Io2
	/* send index out */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 33;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
 
	// Si2
	// Ii2
	/* send index_in */
	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 800);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 201;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,90513124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 800);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,90513124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	

}

/* Send S1 miss splice and full S2: save only S2 */
static void asmTest7_6(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	uint8_t		  expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
			0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
			/* data format */ 0x01,
			/* data length */ 0xF0,0x06,
			/* descriptor tag */ 0x01,
			/* descriptor length */ 0x04,
			/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_6");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// R1
	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// Io1
	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* out_point is not saved (missing splice_out) */

	ASM_TEST_Time_Delay(20U);

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);
	
	// Si1
	
	// Ii1, Io2
	/* send index out */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 33;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
 
	// Si2
	// Ii2
	/* send index_in */
	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 800);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 201;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,90513124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 800);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,90513124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	

}
/* Send S1 miss index_out and full S2: save only S2 */
static void asmTest7_7(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	uint8_t		  expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
			0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
			/* data format */ 0x01,
			/* data length */ 0xF0,0x06,
			/* descriptor tag */ 0x01,
			/* descriptor length */ 0x04,
			/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_7");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// R1
	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So1
	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	/* out_point is not saved (missing index_out) */
	ASM_TEST_Time_Delay(20U);
	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);
	
	// Si1
	
	// Ii1, Io2
	/* send index out */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 33;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
 
	// Si2
	// Ii2
	/* send index_in */
	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 800);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 201;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,90513124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 800);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,90513124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	

}

/* Send S1 miss splice_in and full S2: save only S2 */
static void asmTest7_8(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	uint8_t		  expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
			0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
			/* data format */ 0x01,
			/* data length */ 0xF0,0x06,
			/* descriptor tag */ 0x01,
			/* descriptor length */ 0x04,
			/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_8");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// R1
	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So1
	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	// Io1
	/* send index out */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* check that S1 out_point is saved */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

	/* short delay in order to send next index before splice_in arrives */
	ASM_TEST_Time_Delay(5U);

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);
	
	ASM_TEST_Time_DelayMilli(250U);
	
	// Ii1, Io2
	/* send index in_out */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that only S2 out_point is saved correctly, and S1 in not */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 33;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
 
	ASM_TEST_Time_Delay(20U); /* to give time for S1 splice_in to arrive before S2 splice_in */

	// Si2
	// Ii2
	/* send index_in */
	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 800);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 201;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,90513124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 800);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,90513124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	

}

/* try to call save_data API when create_index failed */
static void asmTest7_9(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_9");
	
	ASM_TEST_LOG_FN_ENTRY();

	AsmMsmStubsSetMSMIndexReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_ERROR,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK);

	/* check that doesnt save data */
	asmTest7_2c();

	AsmMsmStubsSetMSMIndexReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK);

	//SaveDataWithErrorRecord1();
}

/*===========================================================================*/
static void asmTest7_4(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_4");
	
	ASM_TEST_LOG_FN_ENTRY();

	StopAndDestroyRecord1();

	ASM_TEST_Time_Delay(1U);

	return;
}

/*===========================================================================*/
static void asmTest7_4a(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_4a");
	
	ASM_TEST_LOG_FN_ENTRY();

	AsmMsmStubsSetMSMIndexReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_ERROR,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK); 

	//StopAndDestroyRecord1WithMPLError();
	StopAndDestroyRecord1();

	AsmMsmStubsSetMSMIndexReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK);
	return;
}

/*===========================================================================*/
static void asmTest7_4b(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_4b");
	
	ASM_TEST_LOG_FN_ENTRY();

	AsmMsmStubsSetMSMRASPReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_ERROR,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_ERROR);

	StopAndDestroyRecord1();

	ASM_TEST_Time_Delay(1U);

	AsmMsmStubsSetMSMRASPReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK);
	return;
}

static void asmTest7_11(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest7_11");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 0U;

	ASM_VGV_STUBS_NotifySubscriberConfigUpdate();

	ASM_TEST_Time_DelayMilli(250U);

}

static void asmTest7_12(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest7_12");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 1U;

	ASM_VGV_STUBS_NotifySubscriberConfigUpdate();

	ASM_TEST_Time_DelayMilli(250U);

}

/* sending one full normal spot, but not saved (disabled) */
static void asmTest7_13(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
//	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_13");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

//	/* test that out_point is saved correctly */
//	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
//	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
//	expected_data_saved.match_id = 2;
//	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
//	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,85113124);
//	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
//	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
//	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
//	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
//	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,85113124);
//	*expected_data_saved.p_rules_event.payload_length=56;
//	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	asmTest7_test_rsi_data_not_saved();


	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 60);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

//	/* test that in_point is saved correctly */
//	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
//	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
//	expected_data_saved.match_id = 2;
//	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
//	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
//	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
//	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
//	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 60);
//	 expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
//	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	asmTest7_test_rsi_data_not_saved();
	

}


static void asmTest7_14(void)
{
	MCM_MEDIACONN_HANDLE  mcHandle = GetRecord1McConnection();

	DIAG_DECLARE_FUNCTION("asmTest7_14");
							
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(mcHandle));
	asmTest7_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
                                                   ASM_DEVICEMAN_UNDEF);

  ASM_TEST_TRY(ASM_DEVICEMAN_Free(mcHandle, ASM_DEVICEMAN_ActivityPrepareASM));
  asmTest7_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

  AsmMsmStubsCallCloseListenerClbk();
  AsmMsmStubsCallRaspFreeListenerClbk();

  /* Add 1 second delay to allow ASM state machine to complete close before continuing */
  ASM_TEST_Time_DelayMilli(250U);

}

static void asmTest7_15(void)
{
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;
	MCM_MEDIACONN_HANDLE  mcHandle = GetRecord1McConnection();

	DIAG_DECLARE_FUNCTION("asmTest7_15");
							
	ASM_TEST_LOG_FN_ENTRY();

    ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(mcHandle, ASM_DEVICEMAN_ActivityPrepareASM));
    asmTest7_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

    ASM_TEST_TRY(ASM_DEVICEMAN_Run(mcHandle));
    asmTest7_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);

	/* check that append point is saved into MDI */
	ASM_TEST_Time_DelayMilli(250U);
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_point_type_mask = E_ASMLIB_SD_POINT_APPEND_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_APPEND_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 700);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	asmTest7_test_saved_append_data(&expected_data_saved,
		E_ASMLIB_SD_POINT_APPEND_POINT);

}


static void asmTest7_16(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest7_16");
							
	ASM_TEST_LOG_FN_ENTRY();
	nPts = i64zero;
	nPositionOffset = i32_to_xint64_t(0, 110);
	nPacket = i32_to_xint64_t(0, 700);
	nDuration = i64zero;

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
							ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
							ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
							nPts, nPositionOffset, nPacket, nDuration, 
							returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

}

static void asmTest7_17(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t nPositionOffset = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest7_17");
							
	ASM_TEST_LOG_FN_ENTRY();
	nPts = i64zero;
	nPositionOffset = i32_to_xint64_t(0, 0);
	nPacket = i32_to_xint64_t(0, 0);
	nDuration = i64zero;

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,
							ASM_INDEX_EVENT_TYPE_APPEND_EVENT,
							ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
							nPts, nPositionOffset, nPacket, nDuration, 
							returnAssignHandle, MSM_INDEXER_STATUS_OK, 0U);

}

/* sending S1 out - check it is saved */
static void asmTest7_18(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_18");

	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,85113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

}
/* Send S2 : save S2 */
static void asmTest7_19(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	uint8_t		  expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x21,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_19");

	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);

	// Si1

	// So2
	/* send index out */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 33;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

	// Si2
	// Ii2
	/* send index_in */
	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 800);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 201;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,90513124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 800);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,90513124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);


}

/* Send S2 : S2 not saved */
static void asmTest7_19a(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest7_19a");

	ASM_TEST_LOG_FN_ENTRY();

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);

	// So2
	/* send index out */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is not saved */
	asmTest7_test_rsi_data_not_saved();

}

/* as above but missing RASP for the overlapping splice point that is supposed to be discarded */
static void asmTest7_19b(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest7_19a");

	ASM_TEST_LOG_FN_ENTRY();

	// R2
	/* send rules 201 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	// So2
	/* send splice out 201 (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(500U);

	// So2
	/* do NOT send index out */

	/* test that out_point is not saved */
	asmTest7_test_rsi_data_not_saved();

}

/*===========================================================================*/
static void asmTest7_20(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest7_20");
	ASM_TEST_LOG_FN_ENTRY();

	/* backup current asmlib config file */
	rtn = rename (STD_CONFIG_NAME, BAK_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("backup asmlib config file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

	(void)unlink(STD_CONFIG_NAME);

	/* set asmlib config file with enable strategy=0 */
	rtn = rename (ENABLE_FALSE_CONFIG_NAME, STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("rename asmlib enable_false_config returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);
}

/*===========================================================================*/
static void asmTest7_21(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest7_21");
	ASM_TEST_LOG_FN_ENTRY();

	rtn = rename (STD_CONFIG_NAME, ENABLE_FALSE_CONFIG_NAME);

	ASM_TEST_LOG_LOW_REPORT_1("rename asmlib config to enable_false_config file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

	(void)unlink(STD_CONFIG_NAME);

	/* restore backed-up config files */
	rtn = rename (BAK_CONFIG_NAME, STD_CONFIG_NAME);

	ASM_TEST_LOG_LOW_REPORT_1("restore asmlib config file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

}

/*===========================================================================*/
static void asmTest7_22(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest7_22");

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, 1234));
	asmTest7_RunLevelRequestNotification(SYSINIT_RunLevelRequestShutdown);
	ASM_TEST_Time_Delay(1U);
}


/*===========================================================================*/
static void asmTest7_23(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest7_23");

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, 1234));
	asmTest7_RunLevelRequestNotification(SYSINIT_RunLevelRequestInitialise);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, 1234));
	asmTest7_RunLevelRequestNotification(SYSINIT_RunLevelRequestPrepare);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestActive, 1234));
	asmTest7_RunLevelRequestNotification(SYSINIT_RunLevelRequestActive);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestPVR, 1234));
	asmTest7_RunLevelRequestNotification(SYSINIT_RunLevelRequestPVR);
}


/*===========================================================================*/
static void asmTest7_24(void)
{

	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;

	uint32_t expected_rules_payload_length;
	uint8_t expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */  0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */ 0x00,0x00,0x00,0x01,
		/* payload */0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */0x01,
		/* data length */0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};

	uint8_t expected_rules_payload2[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x03,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_24");
							
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_LOG_LOW_REPORT_0("Send Rules for Spot1");
	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* Rules for spot1 */
	/* Send Rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* Splice for spot1 */
	/* Send splice out (splice in will be sent automatically after 10sec (= splice duration)) */
	ASM_TEST_LOG_LOW_REPORT_0("Send Splice for Spot1");
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_DelayMilli(500U);
	ASM_TEST_LOG_LOW_REPORT_0("Send Index out for Spot1");
	/* Index out for spot1 */
	/* send index out (should be sent before splice in) */
	nPosition = i32_to_xint64_t(0, 50);
	nPacketNumber = i32_to_xint64_t(0, 500);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
	ASM_TEST_LOG_LOW_REPORT_0("Check OUT-POINT is saved for Spot1");
	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 1;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,4113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,900000); //10 sec spot
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 500);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 50);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,4113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	ASM_TEST_Time_Delay(3U);	

	/* Send rules for spot2 */
	ASM_TEST_LOG_LOW_REPORT_0("Send Rules for Spot2 (<10sec main inbetween)");
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(9U));
	ASM_ATM_STUB_Notify(1U, 0U);
	/* Send splice for spot2 */
	ASM_TEST_LOG_LOW_REPORT_0("Send Splice for Spot2");
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(9U));
	ASM_TEST_Time_DelayMilli(500U);

	ASM_TEST_Time_Delay(3U);
	/* Send index in for spot1 */
	ASM_TEST_LOG_LOW_REPORT_0("Send Index in for Spot1");
	nPosition = i32_to_xint64_t(0, 60);
	nPacketNumber = i32_to_xint64_t(0, 550);
	AsmMsmStubsSetRaspData(nPosition, nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
	ASM_TEST_LOG_LOW_REPORT_0("Check IN-POINT (Full Spot) is saved for spot1");
	/* Test that full spot is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 1;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,5013124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 550);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 60);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,5013124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

	ASM_TEST_LOG_LOW_REPORT_0("Send Index out for Spot2");
	/* Send the index out for spot 2 */
	nPosition = i32_to_xint64_t(0, 70);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out point is not saved */
	ASM_TEST_LOG_LOW_REPORT_0("Check OUT-POINT NOT saved for Spot2");
	asmTest7_test_rsi_data_not_saved();

	ASM_TEST_LOG_LOW_REPORT_0("Send Index out for Spot2");

	/* Send index in for spot2 */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 750);
	AsmMsmStubsSetRaspData(nPosition, nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that full spot is not saved */
	ASM_TEST_LOG_LOW_REPORT_0("Check IN-POINT (Full Spot) NOT saved for Spot2");
	asmTest7_test_rsi_data_not_saved();
	ASM_TEST_Time_DelayMilli(250U);
	ASM_TEST_LOG_LOW_REPORT_0("Send Rules for Spot3");

	/* Rules for spot3 */
	/* Send rules */
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload2;
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(250U);	
	ASM_TEST_LOG_LOW_REPORT_0("Send Splice for Spot3");
	/* Splice for spot 3*/
	/* Send splice out (splice in will be send automatically after 30sec (= splice duration) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_DelayMilli(500U);	
	
	/* Index out for spot3 */
	/* Send index out */
	ASM_TEST_LOG_LOW_REPORT_0("Send Index out for Spot3");
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 850);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
	ASM_TEST_LOG_LOW_REPORT_0("Check OUT-POINT is saved for Spot3");
	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 3;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,193113124);	
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000); /* 30 sec spot */
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 850);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,193113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
	
	ASM_TEST_Time_DelayMilli(250U);
	ASM_TEST_LOG_LOW_REPORT_0("Send Index in for Spot3");
	/* Send index in for spot3 */
	nPosition = i32_to_xint64_t(0, 140);
	nPacketNumber = i32_to_xint64_t(0, 950);
	AsmMsmStubsSetRaspData(nPosition, nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);
	ASM_TEST_LOG_LOW_REPORT_0("Check IN-POINT (Full Spot) is saved for Spot3");
	/* Test that full spot is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 3;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,195813124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 950);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 140);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,195813124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);
}

/* sending S2 in - check it is saved */
static void asmTest7_18a(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x02,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_18a");

	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 80);
	nPacketNumber = i32_to_xint64_t(0, 600);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,87813124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 600);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 80);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,87813124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

}
/*===========================================================================*/
/* sending one full normal spot */
static void asmTest7_25(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASMLIB_SD_SIGNALING_DATA_EXT expected_data_saved;
	/* rules2 */
	uint32_t      expected_rules_payload_length;
	uint8_t		  expected_rules_payload[56] = {
		/* data format */ 0x00,
		/* data length */ 0xF0,0x2C,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x03,
		/* payload */ 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF,
	};
	ASMLIB_SD_RAP_INDEX_DATA  expected_index_rap_before_splice;
	xint64_t      expected_splice_point_pts;
	xint64_t      expected_duration;
	ASMLIB_SD_POINT_TYPE expected_point_type_mask;

	DIAG_DECLARE_FUNCTION("asmTest7_25");
							
	ASM_TEST_LOG_FN_ENTRY();

	expected_data_saved.event_type_mask=ASM_SESSION_EVENT_TYPE_UNDEF;
	expected_data_saved.p_index_event.rap_before_splice=&expected_index_rap_before_splice;
	expected_data_saved.p_rules_event.payload_length=&expected_rules_payload_length;
	expected_data_saved.p_rules_event.rules_payload=expected_rules_payload;
	expected_data_saved.p_splice_event.duration=&expected_duration;
	expected_data_saved.p_splice_event.splice_point_pts=&expected_splice_point_pts;

	/* send rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* send splice out (splice_in will be sent automatically after 30000milli (=splice duration) ) */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_DelayMilli(500U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 110);
	nPacketNumber = i32_to_xint64_t(0, 800);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that out_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.event_type_mask = (ASM_SESSION_EVENT_TYPE_SPLICE_EVENT | ASM_SESSION_EVENT_TYPE_INDEX_EVENT | ASM_SESSION_EVENT_TYPE_RULES_EVENT);
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,193113124);
	*expected_data_saved.p_splice_event.duration = i32_to_xint64_t(0,2700000);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_OUT_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 800);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 110);
	expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,193113124);
	*expected_data_saved.p_rules_event.payload_length=56;
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

	ASM_TEST_Time_DelayMilli(250U);
	/* send index in (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 140);
	nPacketNumber = i32_to_xint64_t(0, 1100);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(250U);

	/* test that in_point is saved correctly */
	expected_point_type_mask = E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.event_type_mask = ASM_SESSION_EVENT_TYPE_INDEX_EVENT;
	expected_data_saved.match_id = 2;
	expected_data_saved.p_splice_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	*expected_data_saved.p_splice_event.splice_point_pts = i32_to_xint64_t(0,195813124);
	expected_data_saved.p_index_event.point_type=E_ASMLIB_SD_POINT_IN_POINT;
	expected_data_saved.p_index_event.rap_before_splice->packet_number=i32_to_xint64_t(0, 1100);
	expected_data_saved.p_index_event.rap_before_splice->time_offset=i32_to_xint64_t(0, 140);
	 expected_data_saved.p_index_event.rap_before_splice->pts=i32_to_xint64_t(0,195813124);
	asmTest7_test_saved_rsi_data(&expected_data_saved,expected_point_type_mask);

}

/*===========================================================================*/
static void asmTest7_26(void)
{
    int  rtn;
    
    DIAG_DECLARE_FUNCTION("asmTest7_26");
    ASM_TEST_LOG_FN_ENTRY();
    
    /* backup current asmlib config file */
    rtn = rename (STD_CONFIG_NAME, BAK_CONFIG_NAME);
    ASM_TEST_LOG_LOW_REPORT_1("backup asmlib config file returned %d ", rtn);
    ASM_CHECK_TRUE(rtn==0);
    
    (void)unlink(STD_CONFIG_NAME);
    
    /* set asmlib config file with enable recording adsmart cues = 1 */
    rtn = rename (ENABLE_RECORDING_CUES_CONFIG_NAME, STD_CONFIG_NAME);
    ASM_TEST_LOG_LOW_REPORT_1("rename asmlib enable_recording_adsmart_cues_config returned %d ", rtn);
    ASM_CHECK_TRUE(rtn==0);
}

/*===========================================================================*/
static void asmTest7_27(void)
{
    int  rtn;
    
    DIAG_DECLARE_FUNCTION("asmTest7_27");
    ASM_TEST_LOG_FN_ENTRY();
    
    rtn = rename (STD_CONFIG_NAME, ENABLE_RECORDING_CUES_CONFIG_NAME);
    
    ASM_TEST_LOG_LOW_REPORT_1("rename asmlib config to enable_recording_adsmart_cues_config file returned %d ", rtn);
    ASM_CHECK_TRUE(rtn==0);
    
    (void)unlink(STD_CONFIG_NAME);
    
    /* restore backed-up config files */
    rtn = rename (BAK_CONFIG_NAME, STD_CONFIG_NAME);
    
    ASM_TEST_LOG_LOW_REPORT_1("restore asmlib config file returned %d ", rtn);
    ASM_CHECK_TRUE(rtn==0);

}

/*===========================================================================*/

static void asmTest7_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel)
{
	SYSINIT_API_RunLevelNotification newRunLevelNotification;

	DIAG_DECLARE_FUNCTION("asmTest7_RunLevelRequestNotification");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged_CALLED,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	CU_ASSERT_EQUAL_FATAL(newRunLevel, newRunLevelNotification);
	ASM_TEST_LOG_LOW_REPORT_2("Received runlevel=%d, requested runlevel=%d", newRunLevelNotification, newRunLevel);
}

/*===========================================================================*/
static void asmTest7_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest7_99");

	ASM_TEST_LOG_FN_ENTRY();

	UnregisterAndTermMCM();
	TermASMSession();
	return;
}
/*===========================================================================*/
void ASM_TEST_addSuite_7(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_7, asmTestSuiteCleanup_7); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_7)/sizeof(asmTestSuiteTestsArray_7[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_7[i].pName, asmTestSuiteTestsArray_7[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_7[testNumber].pName, asmTestSuiteTestsArray_7[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_7(void)
{
	DIAG_DECLARE_FUNCTION("asmTestSuiteInit_7");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_MSM_STUBS_Init();
	ASM_MSM_STUBS_RegisterForSaveDataCallback(asmTestSuiteSaveDataCallback_7);
	return 0; /* SUCCESS */
}


static void asmTestSuiteSaveDataCallback_7(ASM_COMMON_SESSION_HANDLE hSession,
										   uint32_t				data_length,
										   uint8_t	   			*pData,
										   xint64_t				position_by_time)
{	
	ASM_TEST_MSM_DATA_SAVED_MSG msg;
		
	DIAG_DECLARE_FUNCTION("asmTestSuiteSaveDataCallback_7");
	ASM_TEST_LOG_FN_ENTRY();

	msg.data_length = data_length;
	msg.pData=pData;
	
	ASM_TEST_LOG_LOW_REPORT_1("data_length=%u",data_length);

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_MSM_DATA_SAVED,(void*)&msg, sizeof(msg)));
}


/*===========================================================================*/
static int asmTestSuiteCleanup_7(void)
{
	DIAG_DECLARE_FUNCTION("asmTestSuiteCleanup_7");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_MSM_STUBS_Init();
	ASM_MSM_STUBS_RegisterForSaveDataCallback(NULL);
	return 0; /* SUCCESS */
}

static void asmTest7_test_rsi_data_not_saved(void)
{
	ASM_TEST_asyncEventQueue_noEventToRead(ASM_TEST_asyncEventQueue_getQueue());
}

static void asmTest7_test_saved_rsi_data(ASMLIB_SD_SIGNALING_DATA_EXT *expected_data_saved,
										 ASMLIB_SD_POINT_TYPE expected_point_type_mask)
{
	ASM_TEST_MSM_DATA_SAVED_MSG msg;
	uint32_t version;
	uint32_t data_format;
	uint32_t msg_data_length=0u;
	uint32_t saved_data_length=0u;
	uint32_t saved_rsi_mask=0u;
	uint32_t data_field_tag=0u;
	uint32_t data_field_len=0u;
	uint8_t      point_type;
	ASMLIB_SD_RAP_INDEX_DATA  rap_before_splice;
	xint64_t             splice_point_pts;
	xint64_t  duration;
	uint32_t data_actually_read_rsi_mask=E_ASMLIB_SD_RSI_TAG_INVALID;
	uint32_t in_match_id=0u;
	uint32_t out_match_id=0u;
	
	DIAG_DECLARE_FUNCTION("asmTest7_test_saved_rsi_data");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_MSM_DATA_SAVED, sizeof(msg), &msg);

	msg_data_length=msg.data_length;
	ASM_CHECK_TRUE(msg_data_length>=12); /* version, data_format and data_length */

	/* read version, check validity */
	ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &version)); 
	ASM_CHECK_TRUE(version==ASMLIB_SD_RECORD_FORMAT_VERSION);

	/* read data_format, check validity */
	ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &data_format)); 
	ASM_CHECK_TRUE(data_format==E_ASMLIB_SD_DATA_FORMAT_TAG_RSI);

	/* read saved_data_length, check validity */
	ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &saved_data_length)); 
	ASM_CHECK_TRUE(saved_data_length==msg_data_length);

	/* read mask */
	ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &saved_rsi_mask)); 
	
	ASM_CHECK_TRUE(((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_SPLICE)>0 && (expected_data_saved->event_type_mask & ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)>0)
		|| ((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_SPLICE)==0 && (expected_data_saved->event_type_mask & ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)==0));
	ASM_CHECK_TRUE(((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_RULES)>0 && (expected_data_saved->event_type_mask & ASM_SESSION_EVENT_TYPE_RULES_EVENT)>0)
		|| ((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_RULES)==0 && (expected_data_saved->event_type_mask & ASM_SESSION_EVENT_TYPE_RULES_EVENT)==0));
	ASM_CHECK_TRUE(((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_INDEX)>0 && (expected_data_saved->event_type_mask & ASM_SESSION_EVENT_TYPE_INDEX_EVENT)>0)
		|| ((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_INDEX)==0 && (expected_data_saved->event_type_mask & ASM_SESSION_EVENT_TYPE_INDEX_EVENT)==0));
	ASM_CHECK_TRUE(((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0 && (expected_point_type_mask & E_ASMLIB_SD_POINT_OUT_POINT)>0)
		|| ((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)==0 && (expected_point_type_mask & E_ASMLIB_SD_POINT_OUT_POINT)==0));
	ASM_CHECK_TRUE(((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0 && (expected_point_type_mask & E_ASMLIB_SD_POINT_IN_POINT)>0)
		|| ((saved_rsi_mask & E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)==0 && (expected_point_type_mask & E_ASMLIB_SD_POINT_IN_POINT)==0));

	while(msg_data_length>0) 
		{
			/* read data_field_tag, data_field_len */
			ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &data_field_tag)); 
			ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &data_field_len)); 
			switch(data_field_tag) 
			{
			case E_ASMLIB_SD_RSI_TAG_INDEX:
				ASM_CHECK_TRUE(data_field_len==24);
				ASM_TEST_TRY(AsmTestParseXI64(&msg.pData, &msg_data_length, &(rap_before_splice.pts)));
				ASM_CHECK_TRUE(rap_before_splice.pts==expected_data_saved->p_index_event.rap_before_splice->pts);
				
				ASM_TEST_TRY(AsmTestParseXI64(&msg.pData, &msg_data_length, &(rap_before_splice.packet_number)));
				ASM_CHECK_TRUE(rap_before_splice.packet_number==expected_data_saved->p_index_event.rap_before_splice->packet_number);
				
				ASM_TEST_TRY(AsmTestParseXI64(&msg.pData, &msg_data_length, &(rap_before_splice.time_offset)));
				ASM_CHECK_TRUE(rap_before_splice.time_offset==expected_data_saved->p_index_event.rap_before_splice->time_offset);
				
				data_actually_read_rsi_mask |= E_ASMLIB_SD_RSI_VALUE_INDEX;
				break;
			case E_ASMLIB_SD_RSI_TAG_MATCH_ID_IN:
				
				ASM_CHECK_TRUE(data_field_len==4);
				ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &in_match_id)); 
				data_actually_read_rsi_mask |= E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN;
				break;
			case E_ASMLIB_SD_RSI_TAG_MATCH_ID_OUT:
				ASM_CHECK_TRUE(data_field_len==4);
				ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &out_match_id)); 
				data_actually_read_rsi_mask |= E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT;
				break;
			case E_ASMLIB_SD_RSI_TAG_SPLICE:
				ASM_CHECK_TRUE(data_field_len==1+8+8);
				ASM_TEST_TRY(AsmTestParseUchar(&msg.pData,&msg_data_length, &point_type)); 
				ASM_CHECK_TRUE(expected_data_saved->p_splice_event.point_type==point_type);
				
				ASM_TEST_TRY(AsmTestParseXI64(&msg.pData, &msg_data_length,&(splice_point_pts)));
				ASM_CHECK_TRUE(*expected_data_saved->p_splice_event.splice_point_pts==splice_point_pts);
				
				ASM_TEST_TRY(AsmTestParseXI64(&msg.pData, &msg_data_length,&(duration)));
				ASM_CHECK_TRUE(*expected_data_saved->p_splice_event.duration==duration);
				
				data_actually_read_rsi_mask |= E_ASMLIB_SD_RSI_VALUE_SPLICE;
				break;

			case E_ASMLIB_SD_RSI_TAG_RULES:
				/* check that we are not getting out of bounds */
				ASM_CHECK_TRUE(msg_data_length>=data_field_len);
				ASM_CHECK_TRUE(data_field_len==*(expected_data_saved->p_rules_event.payload_length));
				/* compare payloads */
				ASM_TEST_LOG_LOW_REPORT_0("rules_payload");
				ASMLIB_TEST_DEBUG_PRINT_BUFFER(msg.pData, data_field_len, 1024u, HIGH_REPORT);
				ASM_TEST_LOG_LOW_REPORT_0("expected_rules_payload");
				ASMLIB_TEST_DEBUG_PRINT_BUFFER(expected_data_saved->p_rules_event.rules_payload, data_field_len, 1024u, HIGH_REPORT);
				
				ASM_CHECK_TRUE(memcmp(msg.pData,expected_data_saved->p_rules_event.rules_payload,data_field_len)==0);
				
				(msg.pData)+=data_field_len;
				(msg_data_length)-=data_field_len;

				data_actually_read_rsi_mask |= E_ASMLIB_SD_RSI_VALUE_RULES;

				break;
			default:
				break;
			}
		}
	ASM_CHECK_TRUE(saved_rsi_mask==data_actually_read_rsi_mask);

	return;
}
static void asmTest7_test_saved_append_data(ASMLIB_SD_SIGNALING_DATA_EXT *expected_data_saved,
										 ASMLIB_SD_POINT_TYPE expected_point_type_mask)
{
	ASM_TEST_MSM_DATA_SAVED_MSG msg;
	uint32_t version;
	uint32_t data_format;
	uint32_t msg_data_length=0u;
	uint32_t saved_data_length=0u;
	ASMLIB_SD_RAP_INDEX_DATA  rap_before_splice;

	DIAG_DECLARE_FUNCTION("asmTest7_test_saved_append_data");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_MSM_DATA_SAVED, sizeof(msg), &msg);

	msg_data_length=msg.data_length;
	ASM_CHECK_TRUE(msg_data_length==(12+16)); /* header + append data */

	/* read version, check validity */
	ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &version)); 
	ASM_CHECK_TRUE(version==ASMLIB_SD_RECORD_FORMAT_VERSION);

	/* read data_format, check validity */
	ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &data_format)); 
	ASM_CHECK_TRUE(data_format==E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND);

	/* read saved_data_length, check validity */
	ASM_TEST_TRY(AsmTestParseUlong(&msg.pData, &msg_data_length, &saved_data_length)); 
	ASM_CHECK_TRUE(saved_data_length==msg_data_length);

	/* read append data, check validity */
	ASM_TEST_TRY(AsmTestParseXI64(&msg.pData, &msg_data_length, &(rap_before_splice.packet_number)));
	ASM_CHECK_TRUE(rap_before_splice.packet_number==expected_data_saved->p_index_event.rap_before_splice->packet_number);

	ASM_TEST_TRY(AsmTestParseXI64(&msg.pData, &msg_data_length, &(rap_before_splice.time_offset)));
	ASM_CHECK_TRUE(rap_before_splice.time_offset==expected_data_saved->p_index_event.rap_before_splice->time_offset);


	return;

}

static SYSTEM_STATUS AsmTestParseUchar(
     uint8_t **pData, 
	 uint32_t *data_length,
     uint8_t *p_one_uchar)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("AsmTestParseUchar");

	if (*data_length<=0) 
	{
		stat=ASM_COMMON_STATUS_FAILURE;
	}
	else
	{
		*p_one_uchar = *(*pData);
		(*pData)+=1;
		(*data_length)-=1;
	}

	return stat;
	
}

static SYSTEM_STATUS AsmTestParseUlong(
     uint8_t **pData, 
	 uint32_t *data_length,
     uint32_t *p_one_ulong)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
    int i;
    
	DIAG_DECLARE_FUNCTION("AsmTestParseUlong");

    *p_one_ulong = 0u;
    
    for (i=0; i<4; i++)
    {
		stat = AsmTestParseUchar(pData, data_length,&oneChar); 
		if(!SYSTEM_STATUS_IS_OK(stat))
		{
			break;
		}
		*p_one_ulong <<= 8;
		*p_one_ulong += oneChar;
		
    }

    return stat;
}

static SYSTEM_STATUS AsmTestParseXI64(
									  uint8_t **pData, 
									  uint32_t *data_length,
									  xint64_t *p_one_xi64)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint32_t low=0u;
	uint32_t high=0u;
    
	DIAG_DECLARE_FUNCTION("AsmTestParseXI64");

    SD_XI64SetLong(p_one_xi64, 0, 0);
    
	stat = AsmTestParseUlong(pData,data_length, &high); 
	if(SYSTEM_STATUS_IS_OK(stat))
	{
		stat = AsmTestParseUlong(pData, data_length, &low); 
	}

	SD_XI64SetLong(p_one_xi64, high, low);
		
    return stat;
}




