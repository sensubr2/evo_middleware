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
#include "asm_playlist.h"
#include "asm_test_msm.h"
#include "asmlib_sd_signaling_info.h"
#include "asm_test_mfs.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

#define ASM_TEST4_MAX_ENTRIES 12U
#define ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE (8192U)
#define PROMO_BUFFER_MAX_LEN 100

typedef struct _ASM_TEST_PLAYLIST_UPDATE_DATA
{
	uint32_t m_nTestNum;
}ASM_TEST_PLAYLIST_UPDATE_DATA;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static ASM_COMMON_PLAYLIST_ENTRY_ID nCreatedEntries[2U][ASM_TEST4_MAX_ENTRIES];
static unsigned nEntriesCounter[2U] = {0U, 0U};

static uint8_t AsmMsmStubsGlobalBuffer[ASM_MSM_STUBS_MAX_ASSIGNMENTS][ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_6(void);
static int asmTestSuiteCleanup_6(void);

static void asmTest6_0(void);
static void asmTest6_1(void);
static void asmTest6_1a(void);
static void asmTest6_2(void);
static void asmTest6_3(void);
static void asmTest6_4(void);
static void asmTest6_5(void);
static void asmTest6_6(void);
static void asmTest6_8(void);
static void asmTest6_7(void);
static void asmTest6_9(void);
static void asmTest6_10(void);
static void asmTest6_11(void);
static void asmTest6_12(void);
static void asmTest6_13(void);
static void asmTest6_14(void);
static void asmTest6_15(void);
static void asmTest6_16(void);
static void asmTest6_17(void);
static void asmTest6_17a(void);
static void asmTest6_18(void);
static void asmTest6_18a(void);
static void asmTest6_19(void);
static void asmTest6_20(void);
static void asmTest6_21(void);
static void asmTest6_22(void);
static void asmTest6_23(void);
static void asmTest6_24(void);
static void asmTest6_25(void);
static void asmTest6_26(void);
static void asmTest6_27(void);
static void asmTest6_28(void);
static void asmTest6_29(void);
static void asmTest6_30(void);
static void asmTest6_31(void);
static void asmTest6_32(void);
static void asmTest6_33(void);
static void asmTest6_34(void);
static void asmTest6_35(void);
static void asmTest6_36(void);
static void asmTest6_37(void);
static void asmTest6_38(void);
static void asmTest6_39(void);
static void asmTest6_39a(void);
static void asmTest6_40(void);
static void asmTest6_41(void);
static void asmTest6_42(void);
static void asmTest6_43(void);
static void asmTest6_44(void);
static void asmTest6_45(void);
static void asmTest6_46(void);
static void asmTest6_47(void);
static void asmTest6_48(void);
static void asmTest6_49(void);
static void asmTest6_50(void);
static void asmTest6_51(void);
static void asmTest6_52(void);
static void asmTest6_53(void);
static void asmTest6_54(void);
static void asmTest6_55(void);
static void asmTest6_56(void);
static void asmTest6_57(void);
static void asmTest6_58(void);
static void asmTest6_59(void);
static void asmTest6_60(void);
static void asmTest6_70(void);
static void asmTest6_70a(void);
static void asmTest6_71(void);
static void asmTest6_72(void);
static void asmTest6_72a(void);
static void asmTest6_72b(void);
static void asmTest6_72c(void);
static void asmTest6_72d(void);
static void asmTest6_72e(void);
static void asmTest6_73(void);
static void asmTest6_74(void);
static void asmTest6_75(void);
static void asmTest6_75a(void);
static void asmTest6_75b(void);
static void asmTest6_75c(void);
static void asmTest6_76(void);
static void asmTest6_76a(void);
static void asmTest6_77(void);
static void asmTest6_77a(void);
static void asmTest6_78(void);
static void asmTest6_80(void);
static void asmTest6_81(void);
static void asmTest6_82(void);
static void asmTest6_98(void);
static void asmTest6_99(void);

static void ASM_TEST_6_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
	ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID, const void* pUserData);

static void asmTest6_test_first_transition(uint32_t pts_point_low, uint32_t nLocatorCongig, 
	uint32_t nLocatorEventID, ASM_COMMON_SESSION_HANDLE hSession, uint32_t nSessionEntriesPos,
	ASM_COMMON_PLAYLIST_ENTRY_TYPE eFirstEntryType);

static void asmTest6_test_second_transition(uint32_t pts_point_low, uint32_t ad_duration, 
	uint32_t nLocatorCongig, uint32_t nLocatorEventID, ASM_COMMON_SESSION_HANDLE hSession,
	uint32_t nSessionEntriesPos, ASM_COMMON_PLAYLIST_ENTRY_TYPE eSecondEntryType);

static void asm_test6_add_entry(uint32_t nPos, ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID);

static void ASM_TEST_6_FetchListener(ASM_COMMON_SESSION_HANDLE hSession, 
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus,  SYSTEM_STATUS nStatus,
	ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID, const void* pUserData);

static void ASM_TEST_6_CancellationCallback(ASM_COMMON_SESSION_HANDLE hSession, 
	SYSTEM_STATUS nStatus, const void* pUserData);

static void ASM_TEST6_LookAheadStoppedClbk(ASM_COMMON_SESSION_HANDLE hSession, 
	SYSTEM_STATUS nStatus, const void* pUserData);

static void	PrepareSkipScenario(void);
static void	PrepareLiveCampaignScenario(void);
static void	PrepareLiveCampaignBackwardScenario(void);

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_6[] = {
	{ "[6.0] Init MCM and ASM", asmTest6_0 },
	{ "[6.1] Create playback session", asmTest6_1 },
 	{ "[6.2] Destroy playback session", asmTest6_2 },
	{ "[6.3] Create playback session", asmTest6_1 },
	{ "[6.4] Fetch by position Scen1", asmTest6_3 },
	{ "[6.5] Fetch Next Scen1", asmTest6_4 },
	{ "[6.6] Fetch Next2 Scen1", asmTest6_5 },
	{ "[6.7] Fetch Prev Scen1", asmTest6_6 },
	{ "[6.7b] Fetch Prev2 Scen1", asmTest6_7 },
	{ "[6.8] Destroy playback session", asmTest6_2 },
	{ "[6.9] Check All instances are destroyed", asmTest6_98},
	{ "[6.10] Create playback session", asmTest6_1 },
	{ "[6.11] Fetch by position Scen2", asmTest6_8 },
	{ "[6.12] Fetch Next Scen2", asmTest6_9 },
	{ "[6.13] Fetch Next2 Scen2", asmTest6_10 },
	{ "[6.14] Fetch Prev Scen2", asmTest6_11 },
	{ "[6.15] Fetch Prev2 Scen2", asmTest6_12 },
	{ "[6.18] Destroy playback session", asmTest6_2 },
	{ "[6.19] Check All instances are destroyed", asmTest6_98},
	{ "[6.20] Create playback session", asmTest6_1 },
	{ "[6.21] Fetch by position Scen3", asmTest6_13 },
	{ "[6.22] Fetch Next Scen3", asmTest6_14 },
	{ "[6.23] Fetch Next2 Scen3", asmTest6_15 },
	{ "[6.24] Fetch Prev Scen3", asmTest6_16 },
	{ "[6.25] Destroy playback session", asmTest6_2 },
	{ "[6.26] Check All instances are destroyed", asmTest6_98},
	{ "[6.27] Create playback session", asmTest6_1 },
 	{ "[6.28] Fetch by position No subst file", asmTest6_17 },
  	{ "[6.29] Fetch Next No subst file", asmTest6_18 },
  	{ "[6.30] Fetch Prev No subst file", asmTest6_19 },
	{ "[6.31] Destroy playback session", asmTest6_2 },
	{ "[6.32] Check All instances are destroyed", asmTest6_98},
	{ "[6.33] Create playback session", asmTest6_1 },
	{ "[6.34] Fetch by position Scen1, cancel fetch before MSM answer", asmTest6_20 },
	{ "[6.35] Fetch by position Scen1 cancel fetch before ATM answer", asmTest6_21 },
	{ "[6.36] Fetch by position Scen1 cancel fetch late", asmTest6_22 },
	{ "[6.37] Destroy playback session", asmTest6_2 },
	{ "[6.38] Check All instances are destroyed", asmTest6_98},
	{ "[6.39] Create playback session", asmTest6_1 },
	{ "[6.40] Fetch by position Scen2 cancel fetch before MSM answer", asmTest6_23 },
	{ "[6.41] Fetch by position Scen2 cancel fetch late", asmTest6_24 },
	{ "[6.42] Destroy playback session", asmTest6_2 },
	{ "[6.43] Check All instances are destroyed", asmTest6_98},
	{ "[6.44] Create playback session", asmTest6_1 },
	{ "[6.45] Prepare first playlist part Scen4", asmTest6_25 },
	{ "[6.46] FetchByPos at Main3 Scen4", asmTest6_26 },
	{ "[6.47] FetchNext at Main3 Scen4", asmTest6_27 },
	{ "[6.48] FetchPrev at Main3 Scen4", asmTest6_28 },
	{ "[6.49] FetchPrev at Main2 Scen4", asmTest6_29 },
	{ "[6.50] Destroy playback session", asmTest6_2 },
	{ "[6.51] Check All instances are destroyed", asmTest6_98},
	{ "[6.52] Create playback session", asmTest6_1 },
	{ "[6.53] Prepare first playlist part Scen5", asmTest6_30 },
	{ "[6.54] FetchByPos at Main2 Scen5", asmTest6_31 },
	{ "[6.55] FetchNext at Main2 Scen5", asmTest6_32 },
	{ "[6.56] Destroy playback session", asmTest6_2 },
	{ "[6.57] Check All instances are destroyed", asmTest6_98},
	{ "[6.58] Create playback session", asmTest6_1 },
	{ "[6.59] Prepare first playlist part Scen6", asmTest6_30 },
	{ "[6.60] FetchByPos at S3 Scen6", asmTest6_33 },
	{ "[6.61] FetchNext at S3 and FetchPrev at S3 Scen6", asmTest6_34 }, 
	{ "[6.62] FetchNext at Main3 Scen6", asmTest6_35 },
	{ "[6.63] FetchPrev at Main2_second Scen6 not in buffer", asmTest6_36 },
	{ "[6.64] FetchNext at Main2_first Scen6 IN buffer", asmTest6_37 },
	{ "[6.65] Destroy playback session", asmTest6_2 },
	{ "[6.66] Check All instances are destroyed", asmTest6_98},
	{ "[6.67] Create playback session", asmTest6_1 },
	{ "[6.68] Prepare first playlist part Scen7", asmTest6_38 },
	{ "[6.69] Look ahead to S2 until no data", asmTest6_39 },
	{ "[6.70] Look ahead change directions", asmTest6_40 },
	{ "[6.71] Look ahead Stop", asmTest6_41 },
	{ "[6.72] Destroy playback session", asmTest6_2 },
	{ "[6.73] Check All instances are destroyed", asmTest6_98},
	{ "[6.74] Create playback session", asmTest6_1 },
	{ "[6.75] Prepare first playlist part Scen8", asmTest6_38 },
	{ "[6.76] Prepare second playlist part Scen8", asmTest6_42 },
	{ "[6.77] Look ahead from first part to S3 Scen8", asmTest6_43 },
	{ "[6.78] Look ahead Merge Scen8", asmTest6_44 },
	{ "[6.79] Look ahead to S5 Scen8", asmTest6_45 },
	{ "[6.80] Look ahead Stop Scen8", asmTest6_41 }, 
	{ "[6.81] Look ahead Start from S1 Scen8", asmTest6_46 }, 
	{ "[6.82] Try Fetch - error", asmTest6_47 },
	{ "[6.83] Look ahead until no data Scen8", asmTest6_48 },
	{ "[6.84] Look ahead Stop Scen8", asmTest6_41 },
	{ "[6.85] Destroy playback session", asmTest6_2 },
	{ "[6.86] Check All instances are destroyed", asmTest6_98},
	{ "[6.87] Create playback session", asmTest6_1 },
	{ "[6.88] Prepare first playlist part Scen9", asmTest6_49 },
	{ "[6.89] Prepare second playlist part Scen9", asmTest6_50 },
	{ "[6.90] Look ahead from second part backward until merge merge Scen9", asmTest6_51 },
	{ "[6.91] Look ahead backward until BOF", asmTest6_52 },
	{ "[6.92] GetEntryByPos test", asmTest6_56 },
	{ "[6.93] Look ahead Stop Scen9", asmTest6_41 },
	{ "[6.94] Destroy playback session", asmTest6_2 },
	{ "[6.95] Check All instances are destroyed", asmTest6_98},
	{ "[6.96] Create playback session", asmTest6_1 },
	{ "[6.97] Start long Fetch operation", asmTest6_53 },
	{ "[6.98] Destroy playback session", asmTest6_2 },
	{ "[6.99] Clear stubs", asmTest6_54 },
	{ "[6.100] Check All instances are destroyed", asmTest6_98},
	{ "[6.101] Create playback session", asmTest6_1 },
	{ "[6.102] Start Look ahead operation", asmTest6_55 },
	{ "[6.103] Destroy playback session", asmTest6_2 },
	{ "[6.104] Clear stubs", asmTest6_54 },
	{ "[6.105] Check All instances are destroyed", asmTest6_98},
	{ "[6.106] Create playback session", asmTest6_1 },
	{ "[6.107] Call Fetch and LookAhead APIs with illegal parameters", asmTest6_57 },
	{ "[6.108] Destroy playback session", asmTest6_2 },
	{ "[6.109] Clear stubs", asmTest6_54 },
	{ "[6.110] Check All instances are destroyed", asmTest6_98},
	{ "[6.111] Create playback session", asmTest6_1 },
	{ "[6.112] Check Skipped events", asmTest6_58},
	{ "[6.113] Destroy playback session", asmTest6_2 },
	{ "[6.114] Clear stubs", asmTest6_54 },
	{ "[6.115] Check All instances are destroyed", asmTest6_98},
	{ "[6.116] Create playback session with non existing index file", asmTest6_1a },
	{ "[6.117] Fetch by position (not read from MSM)", asmTest6_17a },
	{ "[6.118] Fetch Next (not read from MSM)", asmTest6_18a },
	{ "[6.119] Fetch Prev (not read from MSM)", asmTest6_19 },
	{ "[6.120] Destroy playback session", asmTest6_2 },
	{ "[6.121] Check All instances are destroyed", asmTest6_98},
	{ "[6.122] Disable dynamic", asmTest6_59},
	{ "[6.123] Create playback session when dynamic is disabled", asmTest6_1},
	{ "[6.124] Fetch by position (not read from MSM)", asmTest6_17a },
	{ "[6.125] Fetch Next (not read from MSM)", asmTest6_18a },
	{ "[6.126] Fetch Prev (not read from MSM)", asmTest6_19 },
	{ "[6.127] Enable dynamic", asmTest6_60},
	{ "[6.128] Destroy playback session", asmTest6_2 },
	{ "[6.129] Check All instances are destroyed", asmTest6_98},

	/* playback exceptions WP417 */
	{ "[6.130] Create playback session", asmTest6_1},
	{ "[6.131] Fetch by position - error reading from MDI", asmTest6_70},
 	{ "[6.132] FetchNext from BOF", asmTest6_71},
 	{ "[6.133] FetchNext from Main", asmTest6_72},
	{ "[6.134] FetchPrev from Main", asmTest6_73},
	{ "[6.135] Destroy playback session", asmTest6_2},
	{ "[6.136] Check All instances are destroyed", asmTest6_98},

	{ "[6.137] Create playback session", asmTest6_1},
	{ "[6.138] Fetch by position - parsing error data corrupted", asmTest6_70a},
	{ "[6.139] FetchNext from BOF", asmTest6_71},
	{ "[6.140] FetchNext from Main", asmTest6_72},
	{ "[6.141] FetchPrev from Main", asmTest6_73},
	{ "[6.142] Destroy playback session", asmTest6_2},
	{ "[6.143] Check All instances are destroyed", asmTest6_98},

	{ "[6.144] Create playback session", asmTest6_1},
	{ "[6.145] Fetch by position - S1_out OK, S1_in error", asmTest6_74},
	{ "[6.146] FetchNext from BOF", asmTest6_71},
	{ "[6.147] FetchNext from Main", asmTest6_72},
	{ "[6.148] FetchPrev from Main", asmTest6_73},
	{ "[6.149] Destroy playback session", asmTest6_2},
	{ "[6.150] Check All instances are destroyed", asmTest6_98},

	{ "[6.151] Create playback session", asmTest6_1 },
	{ "[6.152] Fetch by position Scen3 creates -M1-S1-M2-", asmTest6_13 },
	{ "[6.153] Fetch Next Scen3", asmTest6_14 },
	{ "[6.154] Fetch Next2 Scen3", asmTest6_15 },
	{ "[6.155] Fetch Next Error from MDI", asmTest6_75 },
 	{ "[6.156] Fetch Next from M2 - no data", asmTest6_72a },
 	{ "[6.157] Fetch by position of eof - return M2", asmTest6_76 },
	{ "[6.158] Destroy playback session", asmTest6_2 },
	{ "[6.159] Check All instances are destroyed", asmTest6_98},

	/* Create playlist: --M1--|--S1--|--M2--curpos--|--S2--|--M3-- (S1 starts after BOF and S2_in ends before EOF) */
	/* Then error happens. FetchPrev from S1 returns Main, then FetchPrev - BOF, FetchNext from S2 returns Main, then fetch next - no data */
	{ "[6.160] Create playback session", asmTest6_1 },
	{ "[6.161] Fetch by position. Scenario -M1-|-S1-|-M2-curpos-|S2|-M3-", asmTest6_77 },
	{ "[6.162] Fetch Next Scen2. Scenario -M1-|-S1-|-M2-curpos-|S2|-M3-", asmTest6_78 },
	{ "[6.164] Fetch Next Error from MDI", asmTest6_75a },
 	{ "[6.165] Fetch Next from M3 - no data", asmTest6_72b },
 	{ "[6.166] Fetch by position of eof - return M3", asmTest6_76a },
	{ "[6.167] Fetch Prev from M1 returns BOF", asmTest6_72c },
	{ "[6.168] Destroy playback session", asmTest6_2 },
	{ "[6.169] Check All instances are destroyed", asmTest6_98},

	/* Create playlist: |--S1--|--Main--curpos--|--S2--| (S1 starts at BOF and S2_in ends at EOF) */
	/* Then error happens. FetchPrev from S1 returns BOF, FetchNext from S2 returns no data */
	{ "[6.170] Create playback session", asmTest6_1 },
	{ "[6.171] Fetch by position inside M2. Scenario |-S1-|-M2-curpos-|S2|", asmTest6_77a },
	{ "[6.172] Fetch Next from M2. Scenario |-S1-|-M2-curpos-|S2|", asmTest6_78 },
	{ "[6.174] Fetch Next from S2, Error from MDI", asmTest6_75b },
	{ "[6.175] Fetch Next from S2 - no data", asmTest6_72d },
	{ "[6.176] Fetch by position of eof - return S2", asmTest6_76a },
	{ "[6.177] Fetch Prev from S1 returns BOF", asmTest6_72e },
	{ "[6.178] Destroy playback session", asmTest6_2 },
	{ "[6.179] Check All instances are destroyed", asmTest6_98},

	/* unknown entries */
	{ "[6.180] Create playback session", asmTest6_1 },
	{ "[6.181] Prepare first playlist part Scen4", asmTest6_25 },/* |--S2--|--Main2--|-unknown--|--Main3--|--S4--| */
	{ "[6.182] FetchByPos at Main3 Scen4", asmTest6_26 },
 	{ "[6.183] FetchNext at Main3 Scen4", asmTest6_27 },
	{ "[6.184] Fetch Next from S4 - Error from MDI", asmTest6_75c },/* BOF-Main1-|--S2--|--Main2--|--S4--|--M3-- */
	{ "[6.185] Destroy playback session", asmTest6_2 },
	{ "[6.186] Check All instances are destroyed", asmTest6_98},

	/* lookahead */

	/* playback exception notifications from VRM to ATM (forced skipped repot from VRM) */
	{ "[6.187] Create playback session", asmTest6_1 },
	{ "[6.188] Fetch by position Scen3 creates -M1-S1-M2-", asmTest6_13 },
	{ "[6.189] Fetch Next Scen3", asmTest6_14 },
	{ "[6.190] Report exception on S1 from VRM", asmTest6_80 },
	{ "[6.191] Destroy playback session", asmTest6_2 },
	{ "[6.192] Check All instances are destroyed", asmTest6_98},

	/* record buffer updated notifications - WP428 */
	{ "[6.193] Create playback session", asmTest6_1 },
	{ "[6.194] Prepare first playlist part Scen7", asmTest6_38 },
	{ "[6.195] Look ahead to S2 until near to record (no data and then data updated)", asmTest6_39a },
	{ "[6.196] Destroy playback session", asmTest6_2 },
	{ "[6.197] Check All instances are destroyed", asmTest6_98},

	/* Live campaigns tests  */
	{ "[6.198] Create playback session", asmTest6_1 },
	{ "[6.199] Live campaigns forward scenario", asmTest6_81 },
	{ "[6.200] Destroy playback session", asmTest6_2 },
	
	{ "[6.201] Create playback session", asmTest6_1 },
	{ "[6.202] Live campaigns backward scenario", asmTest6_82 },
	{ "[6.203] Destroy playback session", asmTest6_2 },
	{ "[6.204] Check All instances are destroyed", asmTest6_98},

	{ "[6.299] Terminate MCM and ASM", asmTest6_99 }
};



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
void ASM_TEST_addSuite_6(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_6, asmTestSuiteCleanup_6); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_6)/sizeof(asmTestSuiteTestsArray_6[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_6[i].pName, asmTestSuiteTestsArray_6[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_6[testNumber].pName, asmTestSuiteTestsArray_6[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_6(void)
{
	ASM_MSM_STUBS_Init();
	ASM_MFS_STUBS_Init();
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_6(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/

static void ASM_TEST_6_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									 const void* pUserData)
{

	ASM_TEST_PLAYLIST_UPDATED_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST_6_PlaylistUpdateCallback");

	msg.m_hSession = hSession;
	msg.m_nBeforeTransitionEntryID = nBeforeTransitionEntryID;
	msg.m_nAfterTransitionEntryID = nAfterTransitionEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED,(void*)&msg, sizeof(msg)));
}

static void asm_test6_add_entry(uint32_t nPos, ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID)
{
	unsigned int i = 0;
	bool bFound = false;

	for (i=0U; i<nEntriesCounter[nPos]; i++)
	{
		if(nCreatedEntries[nPos][i] == nEntryID)
		{
			bFound = true;
			break;
		}
	}

	if(bFound == false)
	{
		nCreatedEntries[nPos][nEntriesCounter[nPos]] = nEntryID;//tbd-problem
		nEntriesCounter[nPos]++;
	}
}

static void asmTest6_test_first_transition(uint32_t pts_point_low, 
										   uint32_t nLocatorCongig, 
										   uint32_t nLocatorEventID, 
										   ASM_COMMON_SESSION_HANDLE hSession, 
										   uint32_t nSessionEntriesPos,
										   ASM_COMMON_PLAYLIST_ENTRY_TYPE eFirstEntryType)
{
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	xint64_t pts_point;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;

	DIAG_DECLARE_FUNCTION("asmTest6_test_first_transition");

	pts_point = i32_to_xint64_t(0, pts_point_low);

	ASMTestCreateEventLocator(nLocatorCongig, nLocatorEventID, &hEventLocator);
	ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(hSession, msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == eFirstEntryType);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	if (eFirstEntryType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
		ASM_CHECK_TRUE(info.m_OutPoint.m_nPTS == pts_point);
	}
	else
	{
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	}

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(hSession, msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,info.m_EntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == i64zero);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(hSession, 
		msg.m_nBeforeTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == eFirstEntryType);
	if (eFirstEntryType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	}
	else
	{
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	}


	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,transition.m_AfterTransitionEntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);
	
	ASM_CHECK_TRUE((transition.m_BeforeTransitionEntryOutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	if (eFirstEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
	{
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryOutPoint.m_nPTS == pts_point);
	}

	ASM_CHECK_TRUE((transition.m_AfterTransitionEntryInPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == i64zero);

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == pts_point);
	
	asm_test6_add_entry(nSessionEntriesPos,transition.m_BeforeTransitionEntryData.m_nEntryId);
	asm_test6_add_entry(nSessionEntriesPos,transition.m_AfterTransitionEntryData.m_nEntryId);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(hSession, 
		msg.m_nAfterTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == eFirstEntryType);
	if (eFirstEntryType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	}
	else
	{
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	}

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,transition.m_AfterTransitionEntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);
	
	ASM_CHECK_TRUE((transition.m_BeforeTransitionEntryOutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	if (eFirstEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
	{
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryOutPoint.m_nPTS == pts_point);
	}

	ASM_CHECK_TRUE((transition.m_AfterTransitionEntryInPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == i64zero);

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == pts_point);
	
	ASM_TEST_TRY(SYSTEMLOCATOR_Delete(hEventLocator));

	return;
}


static void asmTest6_test_second_transition(uint32_t pts_point_low, 
											uint32_t ad_duration, 
											uint32_t nLocatorCongig, 
											uint32_t nLocatorEventID, 
											ASM_COMMON_SESSION_HANDLE hSession,
											uint32_t nSessionEntriesPos,
											ASM_COMMON_PLAYLIST_ENTRY_TYPE eSecondEntryType)
{
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	xint64_t pts_point;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	xint64_t nAdDuration = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest6_test_second_transition");

	ASMTestCreateEventLocator(nLocatorCongig, nLocatorEventID, &hEventLocator);
	ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

	pts_point = i32_to_xint64_t(0, pts_point_low);

	nAdDuration = i32_to_xint64_t(0, ad_duration*90U);

	pts_point = xint64_t_add(&pts_point, &nAdDuration);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(hSession, msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,info.m_EntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(info.m_OutPoint.m_nPTS == nAdDuration);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(hSession, msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == eSecondEntryType);
	if (eSecondEntryType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	}
	else
	{
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	}

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	if (eSecondEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
	{
		ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == pts_point);
	}


	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(hSession, 
		msg.m_nBeforeTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,transition.m_BeforeTransitionEntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);


	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == eSecondEntryType);

	ASM_CHECK_TRUE((transition.m_BeforeTransitionEntryOutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryOutPoint.m_nPTS == nAdDuration);

	if (eSecondEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
	{
		ASM_CHECK_TRUE((transition.m_AfterTransitionEntryInPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == pts_point);
	}

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == pts_point);
	
	asm_test6_add_entry(nSessionEntriesPos, transition.m_BeforeTransitionEntryData.m_nEntryId);
	asm_test6_add_entry(nSessionEntriesPos, transition.m_AfterTransitionEntryData.m_nEntryId);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(hSession, 
		msg.m_nAfterTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,transition.m_BeforeTransitionEntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);


	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == eSecondEntryType);
	if (eSecondEntryType != E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION)
	{
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	}
	else
	{
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	}

	ASM_CHECK_TRUE((transition.m_BeforeTransitionEntryOutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryOutPoint.m_nPTS == nAdDuration);

	if (eSecondEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
	{
		ASM_CHECK_TRUE((transition.m_AfterTransitionEntryInPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == pts_point);
	}

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == pts_point);
	
	ASM_TEST_TRY(SYSTEMLOCATOR_Delete(hEventLocator));

	return;
}


/*===========================================================================*/
static void asmTest6_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest6_0");
	
	ASM_TEST_LOG_FN_ENTRY();
	
	InitAndRegisterMCM();
	InitASMSession();
	ASM_TEST_TRY (ASM_PLAYLIST_Init());
	return;
}

/*===========================================================================*/
static void asmTest6_1(void)
{
	
 
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest6_1");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetPlay1SessionHandle(), ASM_TEST_6_PlaylistUpdateCallback, NULL));
	ASM_TEST_FAILURE(ASM_PLAYLIST_GetStartingEntryID(GetPlay1SessionHandle(), &nEntryID));

	return;
}

/* create and run playback session when index doesn't exist */
static void asmTest6_1a(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest6_1a");
	ASM_TEST_LOG_FN_ENTRY();

	AsmMsmStubsSetMSMIndexReturnStatuses(MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_OK,
		MSM_INDEXER_STATUS_INDEX_DOES_NOT_EXIST,
		MSM_INDEXER_STATUS_OK);

	CreateAndRunPlayback1();
	ASM_CHECK_TRUE(GetPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetPlay1SessionHandle(), ASM_TEST_6_PlaylistUpdateCallback, NULL));
	ASM_TEST_FAILURE(ASM_PLAYLIST_GetStartingEntryID(GetPlay1SessionHandle(), &nEntryID));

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
static void asmTest6_2(void)
{
	DIAG_DECLARE_FUNCTION("asmTest6_2");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetPlay1SessionHandle()));

	StopAndDestroyPlayback1();

	nEntriesCounter[0] = 0U;
	return;
}

/*===========================================================================*/
void ASM_TEST_6_FetchListener(ASM_COMMON_SESSION_HANDLE hSession, 
							  ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus, 
							  SYSTEM_STATUS nStatus,
							  ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
							  const void* pUserData)
{
	ASM_TEST_FETCH_LISTENER_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST_6_FetchListener");

	msg.m_hSession = hSession;
	msg.m_eFetchStatus = eFetchStatus;
	msg.m_nStatus = nStatus;
	msg.m_nCurrentEntryID = nCurrentEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED,(void*)&msg, sizeof(msg)));
}

/*===========================================================================*/
static void ASM_TEST_6_CancellationCallback(ASM_COMMON_SESSION_HANDLE hSession, 
								   SYSTEM_STATUS nStatus, 
								   const void* pUserData)
{
	ASM_TEST_COMPLETION_CLBK_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST_6_CancellationCallback");

	msg.m_hSession = hSession;
	msg.m_nStatus = nStatus;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_CANCELLED,(void*)&msg, sizeof(msg)));
}

/*===========================================================================*/
static void asmTest6_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest6_99");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (ASM_PLAYLIST_Terminate());
	UnregisterAndTermMCM();
	TermASMSession();
	return;
}

/*===========================================================================*/
static void asmTest6_98(void)
{
	DIAG_DECLARE_FUNCTION("asmTest6_98");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_ATM_STUB_CheckAllInstancesReleased());
}

/*===========================================================================*/
static void asmTest6_3(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_3");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(203U, 1U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	asm_test6_add_entry(0U, msg.m_nCurrentEntryID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nCurrentEntryID, &info));

	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nCurrentEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	ASMTestCreateEventLocator(1U, 202U, &hEventLocator);
	ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,info.m_EntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == i64zero);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(info.m_OutPoint.m_nPTS == nDuration);

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_4(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_4");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	/*nDuration = i64zero;*/

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x23, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 1);

	if(nEntriesCounter[0] == 1)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][0],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_Delay(1U);

		asmTest6_test_first_transition(0x058E51C4, 1U, 203U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

		asmTest6_test_second_transition(0x058E51C4, 30000U, 1U, 203U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 3);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		if(nEntriesCounter[0] == 3)
		{
			ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
			ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
			ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
			ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
			ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][0]);
			ASM_CHECK_TRUE(msg.m_pUserData == NULL);

			ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nCreatedEntries[0][1], &info));

			ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nCreatedEntries[0][1]);
			ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
			ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

			ASMTestCreateEventLocator(1U, 203U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

			ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,info.m_EntryData.m_hLocator,&match));
			ASM_CHECK_TRUE(match == true);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
			ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == i64zero);

			nDuration = i32_to_xint64_t(0, 2700000);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
			ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_OutPoint.m_nPTS == nDuration);

			ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nCreatedEntries[0][2], &info));

			ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nCreatedEntries[0][2]);
			ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
			ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
			ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == nPts);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);
		}
	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_5(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	ASM_TEST_STUBS_MSM_TEST_STATUS* pStatuses;

	DIAG_DECLARE_FUNCTION("asmTest6_5");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */

	pStatuses = ASM_MSM_STUBS_GetFuncStatuses();
	pStatuses->MSM_INDEXER_CACHE_GetAssignDataAtTime_Status = MSM_INDEXER_STATUS_DATA_NOT_CACHED;
	pStatuses->MSM_INDEXER_CACHE_GetNextAssignDataByHandle_Status = MSM_INDEXER_STATUS_DATA_NOT_CACHED;

	ASM_CHECK_TRUE(nEntriesCounter[0] == 3);

	if(nEntriesCounter[0] == 3)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_Delay(1U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);
	}

	pStatuses->MSM_INDEXER_CACHE_GetAssignDataAtTime_Status = MSM_INDEXER_STATUS_OK;
	pStatuses->MSM_INDEXER_CACHE_GetNextAssignDataByHandle_Status = MSM_INDEXER_STATUS_OK;

	AsmMsmStubsClearAssignmentData();
	return;
}
/*===========================================================================*/
static void asmTest6_6(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_6");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i64zero;
	nPacket = i64zero;
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 3);

	if(nEntriesCounter[0] == 3)
	{	
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][0],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(201U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_second_transition(0x053BEC04, 30000U, 1U, 201U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

		asmTest6_test_first_transition(0x053BEC04, 1U, 201U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 5);
	}

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_7(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;


	DIAG_DECLARE_FUNCTION("asmTest6_7");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */
	ASM_CHECK_TRUE(nEntriesCounter[0] == 5);

	if(nEntriesCounter[0] == 5)
	{	
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][3],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	}

	return;
}

/*===========================================================================*/
static void asmTest6_8(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_8");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 2 from ASM MDL diagrams for WP410: |--S1--|--Main--curpos--|--S2--| */

	nPts = i32_to_xint64_t(0, 0x4C7E84/*0x3FCA90*/);
	nPositionOffset = i32_to_xint64_t(0, 1000000);
	nPacket = i32_to_xint64_t(0, 50000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 1050000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_Delay(1U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	asm_test6_add_entry(0U, msg.m_nCurrentEntryID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nCurrentEntryID, &info));

	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nCurrentEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == nPts);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_9(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_9");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 2 from ASM MDL diagrams for WP410: |--S1--|--Main--curpos--|--S2--| */
	nPts = i32_to_xint64_t(0, 0x512B924);
	nPositionOffset = i32_to_xint64_t(0, 1899250);
	nPacket = i32_to_xint64_t(0, 94962500);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x2, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/returnAssignHandle,/*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x53BEC04);
	nPositionOffset = i32_to_xint64_t(0, 1929250);
	nPacket = i32_to_xint64_t(0, 96462500);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x2, 0x3, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*5U,*/returnAssignHandle,/*7U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 1);

	if(nEntriesCounter[0] == 1)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][0],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_Delay(1U);

		ASM_ATM_STUB_Notify(2U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_first_transition(0x512B924, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		if(nEntriesCounter[0] == 2)
		{
			ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
			ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
			ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
			ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
			ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][0]);
			ASM_CHECK_TRUE(msg.m_pUserData == NULL);

			ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nCreatedEntries[0][1], &info));

			ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nCreatedEntries[0][1]);
			ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
			ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

			ASMTestCreateEventLocator(1U, 12U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

			ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,info.m_EntryData.m_hLocator,&match));
			ASM_CHECK_TRUE(match == true);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
			ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == i64zero);

			nDuration = i32_to_xint64_t(0, 2700000);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
			ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_OutPoint.m_nPTS == nDuration);
		}
	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_10(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	ASM_TEST_STUBS_MSM_TEST_STATUS* pStatuses;

	DIAG_DECLARE_FUNCTION("asmTest6_10");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: |--S1--|--Main--curpos--|--S2--|--S3 not in MDI buffer */

	pStatuses = ASM_MSM_STUBS_GetFuncStatuses();
	pStatuses->MSM_INDEXER_CACHE_GetAssignDataAtTime_Status = MSM_INDEXER_STATUS_DATA_NOT_CACHED;
	pStatuses->MSM_INDEXER_CACHE_GetNextAssignDataByHandle_Status = MSM_INDEXER_STATUS_DATA_NOT_CACHED;

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_Delay(1U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);
	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_11(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_11");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 2 from ASM MDL diagrams for WP410: Data not in MDI buffer Main--|--S1--|--Main--curpos--|--S2--| */
	nPts = i32_to_xint64_t(0, 0x3ec2e4);
	nPositionOffset = i32_to_xint64_t(0, 990000/*932500*/);
	nPacket = i32_to_xint64_t(0, 49500000/*46625000*/);
	nDuration = i32_to_xint64_t(0, 900000/*67500*/);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x1, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*2U,*/returnAssignHandle,/*4U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][0],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_Delay(1U);

		ASM_ATM_STUB_Notify(1U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_second_transition(0x3ec2e4, 10000U/*750U*/, 1U, 8U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_first_transition(0x3ec2e4, 1U, 8U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 4);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		if(nEntriesCounter[0] == 4)
		{
			ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
			ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
			ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
			ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
			ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][0]);
			ASM_CHECK_TRUE(msg.m_pUserData == NULL);

			ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nCreatedEntries[0][2], &info));

			ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nCreatedEntries[0][2]);
			ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
			ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

			ASMTestCreateEventLocator(1U, 8U, &hEventLocator);
			ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

			ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,info.m_EntryData.m_hLocator,&match));
			ASM_CHECK_TRUE(match == true);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
			ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_InPoint.m_nPTS == i64zero);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
			ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_OutPoint.m_nPTS == nDuration);

			ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nCreatedEntries[0][3], &info));

			ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nCreatedEntries[0][3]);
			ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
			ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) == 0);

			ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
			ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
			ASM_CHECK_TRUE(info.m_OutPoint.m_nPTS == nPts);
		}
	}

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_12(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	xint64_t nPts = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest6_12");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 2 from ASM MDL diagrams for WP410: Data not in MDI buffer Main--|--S1--|--Main--curpos--|--S2--| */
	nPts = i32_to_xint64_t(0, 0x3ec2e4);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4);

	if(nEntriesCounter[0] == 4)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][2], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);

		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nCreatedEntries[0][3]);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

		ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
		ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == nPts);
	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_13(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_13");
	
	ASM_TEST_LOG_FN_ENTRY();

    /* Scenario 3 from ASM MDL diagrams for WP410: |BOF|--Main--curpos--|--S1--| */

    //get BOF
    //returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    //get next from BOF

	/* gets S1_out */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	/* gets S1_out again by handle */
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);


	vfile_end_offset = i32_to_xint64_t(0, 70000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	
	asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
	asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	if(nEntriesCounter[0] == 2)
	{
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
	}
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_14(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_TEST_PLAYLIST_UPDATED_MSG pl_msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_14");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 3 from ASM MDL diagrams for WP410: |BOF|--Main--curpos--|--S1--| */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 1090000);
	nPacket = i32_to_xint64_t(0, 54500000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*1U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 1090000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);


	ASM_CHECK_TRUE(nEntriesCounter[0] == 2U);

	if(nEntriesCounter[0] == 2U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(202U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		/* first message is relevant to BOF/Main transition due to main update */
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(pl_msg), &pl_msg);	
		
		ASM_CHECK_TRUE(nCreatedEntries[0][0] == pl_msg.m_nBeforeTransitionEntryID);
		ASM_CHECK_TRUE(nCreatedEntries[0][1] == pl_msg.m_nAfterTransitionEntryID);

		asmTest6_test_first_transition(0x05651EE4, 1U, 202U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		
		asmTest6_test_second_transition(0x05651EE4, 30000U, 1U, 202U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		/*asmTest6_test_second_transition(0x05651EE4, 30000U, 1U, 202U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_EOF);*/


		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_15(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;

	DIAG_DECLARE_FUNCTION("asmTest6_15");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 3 from ASM MDL diagrams for WP410: |BOF|--Main--curpos--|--S1--| */
	ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);

	if(nEntriesCounter[0] == 4U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_16(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;

	DIAG_DECLARE_FUNCTION("asmTest6_16");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 3 from ASM MDL diagrams for WP410: |BOF|--Main--curpos--|--S1--| */
	ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);

	if(nEntriesCounter[0] == 4U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_17(void)
{
	xint64_t nPositionOffset = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_17");
	
	ASM_TEST_LOG_FN_ENTRY();

	AsmMsmStubsClearAssignmentData();

	/* Scenario: file without Substitution assignments */
	//returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*MSM_INDEXER_NULL_HANDLE,*/MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	/* for get by handle disk=true when trying to find next assignment after BOF */
	//returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 21);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*MSM_INDEXER_NULL_HANDLE,*/MSM_INDEXER_STATUS_END_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);


	vfile_end_offset = i32_to_xint64_t(0, 1000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);
	
	asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
	asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	if(nEntriesCounter[0] == 2)
	{
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
	}
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_17a(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_17a");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario: fetch should not turn to MSM (disabled or open index failed) */
	/* set some return data to ensure we don't get it from MSM */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 1000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);
	
	asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
	asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	if(nEntriesCounter[0] == 2)
	{
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
	}
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}


/*===========================================================================*/
static void asmTest6_18(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_18");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario: file without Substitution assignments */
	//returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 21);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*MSM_INDEXER_NULL_HANDLE,*/MSM_INDEXER_STATUS_END_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 1000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);
	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));

		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_18a(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_18a");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario: fetch should not turn to MSM (disabled or open index failed) */

	/* set some data to ensure we don't use it */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);
	
	vfile_end_offset = i32_to_xint64_t(0, 1000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);
	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

// 		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
// 			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	
// 
// 		ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == nCreatedEntries[0][0]);
// 		ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == nCreatedEntries[0][1]);
// 
// 		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
// 			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	
// 
// 		ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == nCreatedEntries[0][1]);

// 		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
// 		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
// 		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
// 		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
// 		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
// 		ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
// 		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
// 		ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
// 		ASM_CHECK_TRUE(info.m_OutPoint.m_nOffset == vfile_end_offset);
// 		
// 		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
// 		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
// 		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_EOF);
// 		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
// 		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
// 		ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
// 		ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == vfile_end_offset);

// 		asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);
// 
// 		ASM_CHECK_TRUE(nEntriesCounter[0] == 3);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE/*E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE*/);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
// 		if(nEntriesCounter[0] == 3)
// 		{
// 			ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
// 		}
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}


/*===========================================================================*/
static void asmTest6_19(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;

	DIAG_DECLARE_FUNCTION("asmTest6_19");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario: file without Substitution assignments */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2); /* BOF and main */
	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	}

	return;
}


/*===========================================================================*/
static void asmTest6_20(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_COMPLETION_CLBK_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_20");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 1U);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchCancel(GetPlay1SessionHandle(), ASM_TEST_6_CancellationCallback, NULL));

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_CANCELLED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_21(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_COMPLETION_CLBK_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_21");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchCancel(GetPlay1SessionHandle(), ASM_TEST_6_CancellationCallback, NULL));

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_CANCELLED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_22(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_22");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 1 from ASM MDL diagrams for WP410: <BOF|--S1--|--S2--curpos--|--S3--|--main--| */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_FAILURE(ASM_PLAYLIST_FetchCancel(GetPlay1SessionHandle(), ASM_TEST_6_CancellationCallback, NULL));

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_23(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_COMPLETION_CLBK_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_23");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 2 from ASM MDL diagrams for WP410: |--S1--|--Main--curpos--|--S2--| */

	nPts = i32_to_xint64_t(0, 0x3FCA90);
	nPositionOffset = i32_to_xint64_t(0, 1000000);
	nPacket = i32_to_xint64_t(0, 50000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 1U);

	nPositionOffset = i32_to_xint64_t(0, 1050000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchCancel(GetPlay1SessionHandle(), ASM_TEST_6_CancellationCallback, NULL));

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_CANCELLED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_24(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_24");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 2 from ASM MDL diagrams for WP410: |--S1--|--Main--curpos--|--S2--| */

	nPts = i32_to_xint64_t(0, 0x3FCA90);
	nPositionOffset = i32_to_xint64_t(0, 1000000);
	nPacket = i32_to_xint64_t(0, 50000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 1050000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_Delay(1U);

	ASM_TEST_FAILURE(ASM_PLAYLIST_FetchCancel(GetPlay1SessionHandle(), ASM_TEST_6_CancellationCallback, NULL));

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_25(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_25");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 4 from ASM MDL diagrams for WP410: |--S2--|--Main2--|--S3--|--Main3--cur pos--|--S4--| */

	/* Prepare S2 and start of M2 items */
	nPts = i32_to_xint64_t(0, 0x3ec2e4);
	nPositionOffset = i32_to_xint64_t(0, 100000);
	nPacket = i32_to_xint64_t(0, 5000000);
	nDuration = i32_to_xint64_t(0, 900000/*67500*/);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x1000, 0x1, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*2U,*/returnAssignHandle,/*4U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x4C7E84/*0x3FCA90*/);
	nPositionOffset = i32_to_xint64_t(0, 110000/*100750*/);
	nPacket = i32_to_xint64_t(0, 5500000/*5024900*/);//tbd?
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 100000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	asmTest6_test_second_transition(0x3ec2e4, 10000U/*750U*/, 1U, 8U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_26(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_26");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 4 from ASM MDL diagrams for WP410: |--S2--|--Main2--|--S3--|--Main3--cur pos--|--S4--| */

	/* Fetch by position at M3 */
	nPts = i32_to_xint64_t(0, 0x53BEC04);//tbd-compute correct pts point
	nPositionOffset = i32_to_xint64_t(0, 1030000);
	nPacket = i32_to_xint64_t(0, 51500000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x2, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*5U,*/returnAssignHandle,/*7U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 1040000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	asm_test6_add_entry(0U, msg.m_nCurrentEntryID);	

	ASM_CHECK_TRUE(nEntriesCounter[0] == 3U);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_27(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_27");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 4 from ASM MDL diagrams for WP410: |--S2--|--Main2--|--S3--|--Main3--cur pos--|--S4--| */

	/* Fetch next from M3 to S4 */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,7);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*6U,*/ returnAssignHandle, /*8U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 1090000);
	nPacket = i32_to_xint64_t(0, 54500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,8);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*7U,*/ returnAssignHandle, /*9U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 3U);

	if(nEntriesCounter[0] == 3U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(202U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_first_transition(0x05651EE4, 1U, 202U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_28(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_28");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 4 from ASM MDL diagrams for WP410: |--S2--|--Main2--|--S3--|--Main3--cur pos--|--S4--| */

	/* Fetch prev from M3 to S3 */
	nPts = i32_to_xint64_t(0, 0x0512B924);
	nPositionOffset = i32_to_xint64_t(0, 1000000);
	nPacket = i32_to_xint64_t(0, 50000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x2, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/ returnAssignHandle, /*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);

	if(nEntriesCounter[0] == 4U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(2U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_second_transition(0x0512B924, 30000U, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_first_transition(0x0512B924, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 6U);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_29(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_29");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 4 from ASM MDL diagrams for WP410: |--S2--|--Main2--|--S3--|--Main3--cur pos--|--S4--| */

	/* Fetch prev from M2 to S2 */

	nPts = i32_to_xint64_t(0, 0x4C7E84/*0x3FCA90*/);
	nPositionOffset = i32_to_xint64_t(0, 110000/*100750*/);
	nPacket = i32_to_xint64_t(0, 5500000/*5024900*/);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 6U);

	if(nEntriesCounter[0] == 6U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][5],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_second_transition(0x3ec2e4, 10000U/*750U*/, 1U, 8U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][5]);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 6U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][5], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nCreatedEntries[0][0]);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][5]);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][5], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nCreatedEntries[0][5]);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][4]);

	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_30(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_30");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 5 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2-curpos-|--Main2--unknown */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1030000);
	nPacket = i32_to_xint64_t(0, 51500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 1045000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	asmTest6_test_second_transition(0x05651EE4, 30000U, 1U, 202U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2U);

	AsmMsmStubsClearAssignmentData();
}


/*===========================================================================*/
static void asmTest6_31(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_31");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 5 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2--|--Main2--curpos--|--S3--not in buffer */

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 1080000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2U);

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_32(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_32");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 5 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2--|--Main2--curpos--|--S3--not in buffer */

	/* Fetch next from M3 to S4 */
	nPts = i32_to_xint64_t(0, 0x0B82AC24);
	nPositionOffset = i32_to_xint64_t(0, 2170000);
	nPacket = i32_to_xint64_t(0, 108500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x3, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/ returnAssignHandle, /*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x3, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*4U,*/ returnAssignHandle, /*6U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2U);

	if(nEntriesCounter[0] == 2U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(3U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_second_transition(0x05651EE4, 30000U, 1U, 202U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 2U);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_33(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_33");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 6 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2--|--Main2--|--S3--cur pos--|--Main3--> > */

	nPts = i32_to_xint64_t(0, 0x0B82AC24);
	nPositionOffset = i32_to_xint64_t(0, 2170000);
	nPacket = i32_to_xint64_t(0, 108500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x3U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*3U,*/returnAssignHandle,/*5U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x0BABDF04);
	nPositionOffset = i32_to_xint64_t(0, 2200000);
	nPacket = i32_to_xint64_t(0, 110000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x3, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*4U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/
		MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 2190000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	asmTest6_test_first_transition(0x0B82AC24, 1U, 23U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest6_test_second_transition(0x0B82AC24, 30000U, 1U, 23U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);
	if(nEntriesCounter[0] == 5U)
	{
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][3]);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_34(void)
{

	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;

	DIAG_DECLARE_FUNCTION("asmTest6_34");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 6 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2--|--Main2--|--S3--cur pos--|--Main3--> */


	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);

	if(nEntriesCounter[0] == 5U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][3],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][3],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_35(void)
{
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;

	DIAG_DECLARE_FUNCTION("asmTest6_35");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 6 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2--|--Main2--|--S3--cur pos--|--Main3--> */

/*	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, 
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		5U, MSM_INDEXER_NULL_HANDLE, MSM_INDEXER_NULL_HANDLE, MSM_INDEXER_STATUS_OK, 0U);
*/

	/* fetch next from Main3 Item */
	
	vfile_end_offset = i32_to_xint64_t(0, 3000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);

	if(nEntriesCounter[0] == 5U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][4],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_36(void)
{

	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	ASM_TEST_STUBS_MSM_TEST_STATUS* pStatuses;

	DIAG_DECLARE_FUNCTION("asmTest6_36");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 6 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2--|--Main2--|--S3--cur pos--|--Main3--> */

	/* Fetch prev from M2 secons, M2 start not in MDI buffer*/

	pStatuses = ASM_MSM_STUBS_GetFuncStatuses();
	pStatuses->MSM_INDEXER_CACHE_GetAssignDataAtTime_Status = MSM_INDEXER_STATUS_DATA_NOT_CACHED;
	pStatuses->MSM_INDEXER_CACHE_GetPrevAssignDataByHandle_Status = MSM_INDEXER_STATUS_DATA_NOT_CACHED;

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);

	if(nEntriesCounter[0] == 5U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);
	}

	pStatuses->MSM_INDEXER_CACHE_GetAssignDataAtTime_Status = MSM_INDEXER_STATUS_OK;
	pStatuses->MSM_INDEXER_CACHE_GetPrevAssignDataByHandle_Status = MSM_INDEXER_STATUS_OK;
	
	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_37(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_37");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 6 from ASM MDL diagrams for WP410: <BOF|--Main1--|--S1--|--S2--|--Main2--|--S3--cur pos--|--Main3--> */

	nPts = i32_to_xint64_t(0, 0x0B82AC24);
	nPositionOffset = i32_to_xint64_t(0, 2170000);
	nPacket = i32_to_xint64_t(0, 108500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x3U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*3U,*/returnAssignHandle,/*5U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);

	if(nEntriesCounter[0] == 5U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_first_transition(0x0B82AC24, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][1], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nCreatedEntries[0][0]);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][1]);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][1], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][3]);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_38(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_38");

	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 7 from ASM MDL diagrams for WP410: <B<BOF|--M1--|--S1--|--M2-- */
	
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1030000);
	nPacket = i32_to_xint64_t(0, 51500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle,/*2U,*/ MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	/* for FetchNext() after BOF to know which region comes after it */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle,/*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle,/*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*1U,*/returnAssignHandle,/*3U,*/ MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);


	nPositionOffset = i64zero;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
	asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2U);

	if(nEntriesCounter[0] == 2U)
	{
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(202U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == nCreatedEntries[0][0]);
		ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == nCreatedEntries[0][1]);

		asmTest6_test_first_transition(0x05651EE4, 1U, 202U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_second_transition(0x05651EE4, 30000U, 1U, 202U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);
	}

	if(nEntriesCounter[0] == 4U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}


/*===========================================================================*/
static void asmTest6_39(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_39");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 7 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S2--|--M3--> */

	/* S2 out point is inside metatdata buffer. All further data is not in buffer */
	nPts = i32_to_xint64_t(0, 0x0B82AC24);
	nPositionOffset = i32_to_xint64_t(0, 2170000);
	nPacket = i32_to_xint64_t(0, 108500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x3U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*3U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	nPts = i32_to_xint64_t(0, 0x0BABDF04);
	nPositionOffset = i32_to_xint64_t(0, 2200000);
	nPacket = i32_to_xint64_t(0, 110000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x3U, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);

	if(nEntriesCounter[0] == 4U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][3],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(3U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][3], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		AsmMsmStubsCallBufWindowListenerClbk();
	
		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == nCreatedEntries[0][3]);

		asmTest6_test_first_transition(0x0B82AC24, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_second_transition(0x0B82AC24, 30000U, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 6U);

	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_39a(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_39a");

	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 7 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S2--|--M3--> */

	/* S2 out point is inside metatdata buffer. All further data is not recorded yet */
	nPts = i32_to_xint64_t(0, 0x0B82AC24);
	nPositionOffset = i32_to_xint64_t(0, 2170000);
	nPacket = i32_to_xint64_t(0, 108500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x3U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*3U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	nPts = i32_to_xint64_t(0, 0x0BABDF04);
	nPositionOffset = i32_to_xint64_t(0, 2200000);
	nPacket = i32_to_xint64_t(0, 110000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x3U, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);

	if(nEntriesCounter[0] == 4U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][3],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(3U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][3], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		AsmMsmStubsCallAssignStoreListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == nCreatedEntries[0][3]);

		asmTest6_test_first_transition(0x0B82AC24, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_second_transition(0x0B82AC24, 30000U, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 6U);

	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}


/*===========================================================================*/
static void asmTest6_40(void)
{
	DIAG_DECLARE_FUNCTION("asmTest6_40");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 7 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S2--|--M3--> */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 6/*7U*/);
	if(nEntriesCounter[0] == 6/*7U*/)
	{
		/* Look ahead backward */
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][4],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_BACKWARD));

		ASM_TEST_Time_DelayMilli(250U);

		/* Look ahead forward */
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][1],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

		ASM_TEST_Time_DelayMilli(250U);
	}
}

/*===========================================================================*/
static void asmTest6_41(void)
{
	ASM_TEST_COMPLETION_CLBK_MSG msg;

	DIAG_DECLARE_FUNCTION("asmTest6_41");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_LookAheadStop(GetPlay1SessionHandle(), 
		ASM_TEST6_LookAheadStoppedClbk, NULL));

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_LOOK_AHEAD_STOPPED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);
}

/*===========================================================================*/
void ASM_TEST6_LookAheadStoppedClbk(ASM_COMMON_SESSION_HANDLE hSession, 
							   SYSTEM_STATUS nStatus, 
							   const void* pUserData)
{
	ASM_TEST_COMPLETION_CLBK_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST6_LookAheadStoppedClbk");

	msg.m_hSession = hSession;
	msg.m_nStatus = nStatus;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_LOOK_AHEAD_STOPPED,(void*)&msg, sizeof(msg)));
}

/*===========================================================================*/
static void asmTest6_42(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_42");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 8 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S3--|--M3--|--S4--|--M5-cur_pos-|--S5--|> */

	nPts = i32_to_xint64_t(0, 0x107FD544);
	nPositionOffset = i32_to_xint64_t(0, 3100000);
	nPacket = i32_to_xint64_t(0, 155000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x4U, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*5U,*/returnAssignHandle,/*7U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x1056A264);
	nPositionOffset = i32_to_xint64_t(0, 3070000);
	nPacket = i32_to_xint64_t(0, 153500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x4U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/ returnAssignHandle, /*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 3160000);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);
	if(nEntriesCounter[0] == 4U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
			nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		asm_test6_add_entry(0, msg.m_nCurrentEntryID);
		ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);
	}

	if(nEntriesCounter[0] == 5U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][4],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(4U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_second_transition(0x1056A264, 30000U, 1U, 304U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_first_transition(0x1056A264, 1U, 304U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
		ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nCreatedEntries[0][4]);
		ASM_CHECK_TRUE(msg.m_pUserData == NULL);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 7U);
	}

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_43(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_43");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 8 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S3--|--M3--|--S4--|--M5--|--S5--|> */

	/* Look ahead from M2 entry to S3 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*2U,*/ returnAssignHandle, /*4U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	nPts = i32_to_xint64_t(0, 0x0B82AC24);
	nPositionOffset = i32_to_xint64_t(0, 2170000);
	nPacket = i32_to_xint64_t(0, 108500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x3U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*2U,*/returnAssignHandle,/*4U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*3U,*/ returnAssignHandle, /*5U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);


	nPts = i32_to_xint64_t(0, 0x0BABDF04);
	nPositionOffset = i32_to_xint64_t(0, 2200000);
	nPacket = i32_to_xint64_t(0, 110000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x3U, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/ returnAssignHandle, /*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*4U,*/ returnAssignHandle, /*6U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);


	ASM_CHECK_TRUE(nEntriesCounter[0] == 7U);

	if(nEntriesCounter[0] == 7U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][3],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][3], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][3], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		ASM_ATM_STUB_Notify(3U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][3], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == nCreatedEntries[0][3]);

		asmTest6_test_first_transition(0x0B82AC24, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_second_transition(0x0B82AC24, 30000U, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 9U);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_44(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_44");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 8 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S3--|--M3--|--S4--|--M5--|--S5--|> */

	/* Merge M3 */
	nPts = i32_to_xint64_t(0, 0x1056A264);
	nPositionOffset = i32_to_xint64_t(0, 3070000);
	nPacket = i32_to_xint64_t(0, 153500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x4U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/ returnAssignHandle, /*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	/* after merge the Look ahead should go forward to the end of the next playlist part until M5, 
	so expected current metadataID is 7U */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,7);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*6U,*/ returnAssignHandle, /*8U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);


	ASM_CHECK_TRUE(nEntriesCounter[0] == 9U);

	if(nEntriesCounter[0] == 9U)
	{
		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_first_transition(0x1056A264, 1U, 304U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 9U);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_45(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_45");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 8 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S3--|--M3--|--S4--|--M5--|--S5--|> */

	/* M5/S5 transition */
	nPts = i32_to_xint64_t(0, 0x138E9BE4);
	nPositionOffset = i32_to_xint64_t(0, 3670000);
	nPacket = i32_to_xint64_t(0, 183500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,7);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x5U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*6U,*/ returnAssignHandle, /*8U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,8);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*7U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);


	ASM_CHECK_TRUE(nEntriesCounter[0] == 9U);

	if(nEntriesCounter[0] == 9U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(),nCreatedEntries[0][4],&info));
		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);

		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == nCreatedEntries[0][5]);
		ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == nCreatedEntries[0][4]);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(),nCreatedEntries[0][4],&info));
		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][4], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);


	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_46(void)
{
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_46");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 8 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S3--|--M3--|--S4--|--M5--|--S5--|> */

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,8);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*7U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 9U);

	if(nEntriesCounter[0] == 9U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][2],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

		ASM_TEST_Time_DelayMilli(250U);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_47(void)
{
	xint64_t nPositionOffset = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest6_47");
	
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_FAILURE(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));
}

/*===========================================================================*/
static void asmTest6_48(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_48");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 8 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S3--|--M3--|--S4--|--M5--|--S5--|> */

	/* Merge M3 */
	nPts = i32_to_xint64_t(0, 0x13B7CEC4);
	nPositionOffset = i32_to_xint64_t(0, 3700000);
	nPacket = i32_to_xint64_t(0, 185000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,8);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x5U, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*7U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);


	ASM_CHECK_TRUE(nEntriesCounter[0] == 9U);

	if(nEntriesCounter[0] == 9U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][4], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		ASM_ATM_STUB_Notify(5U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][4], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_first_transition(0x138E9BE4, 1U, 405U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_second_transition(0x138E9BE4, 30000U, 1U, 405U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 11U);

	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_49(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_49");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 9 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S2-cur-pos-|--S3--|--M4--|--S4--|--M5--> */
	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1030000);
	nPacket = i32_to_xint64_t(0, 51500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*2U,*/returnAssignHandle,/*4U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*4U,*/returnAssignHandle,/*6U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*1U,*/returnAssignHandle,/*3U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);


	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 1040000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	asmTest6_test_first_transition(0x05651EE4, 1U, 202U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2U);
	if(nEntriesCounter[0] == 2U)
	{
		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][0],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][0]);
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_50(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_50");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 9 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S2--|--S3--|--M4-cur-pos-|--S4--|--M5--> */
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 1090000);
	nPacket = i32_to_xint64_t(0, 54500000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x23,ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/returnAssignHandle,/*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x0B82AC24);
	nPositionOffset = i32_to_xint64_t(0, 2170000);
	nPacket = i32_to_xint64_t(0, 108500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*5U,*/ returnAssignHandle, /*7U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*5U,*/ returnAssignHandle, /*7U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x3U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*5U,*/ returnAssignHandle, /*7U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,7);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*6U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	nPts = i32_to_xint64_t(0, 0x0BABDF04);
	nPositionOffset = i32_to_xint64_t(0, 2200000);
	nPacket = i32_to_xint64_t(0, 110000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,7);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x3U,ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*6U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	nPositionOffset = i32_to_xint64_t(0, 2200000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	asm_test6_add_entry(0, fetch_msg.m_nCurrentEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 3U);

	if(nEntriesCounter[0] == 3U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][2],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

		ASM_TEST_Time_DelayMilli(250U);

		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(3U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_first_transition(0x0B82AC24, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		asmTest6_test_second_transition(0x0B82AC24, 30000U, 1U, 23U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	}

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_51(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_51");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 9 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S2--|--S3--|--M4--|--S4--|--M5-cur-pos-> */
	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*1U,*/ returnAssignHandle, /*3U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);
	if(nEntriesCounter[0] == 5U/*6U*/)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][4],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_BACKWARD));

		ASM_TEST_Time_DelayMilli(250U);

		ASM_ATM_STUB_Notify(203U, 1U);

		ASM_TEST_Time_DelayMilli(250U);

		asmTest6_test_first_transition(0x058E51C4, 1U, 203U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

		asmTest6_test_second_transition(0x058E51C4, 30000U, 1U, 203U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 6/*7U*/);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_52(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_52");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Scenario 9 from ASM MDL diagrams for WP410: <BOF|--M1--|--S1--|--M2--|--S2--|--S3--|--M4--|--S4--|--M5-cur-pos-> */
	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 1000000);
	nPacket = i32_to_xint64_t(0, 50000000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x2, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*1U,*/returnAssignHandle,/*3U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	nPts = i32_to_xint64_t(0, 0x0512b924);
	nPositionOffset = i32_to_xint64_t(0, 970000);
	nPacket = i32_to_xint64_t(0, 48500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x2U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	//returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1); 
    returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x2U, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 3700000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
								vfile_end_offset,
								MSM_MFS_STATUS_OK,
								MSM_MFS_STATUS_OK);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 6/*7U*/);
	if(nEntriesCounter[0] == 6/*7U*/)
	{
		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		/* Main2/S2 Update */
		asmTest6_test_first_transition(0x05651EE4, 1U, 202U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		AsmMsmStubsCallBufWindowListenerClbk();

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		ASM_ATM_STUB_Notify(2U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		/* S1/Main2 Update */
		asmTest6_test_second_transition(0x0512b924, 30000U, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		/* Main1/ S1 Update */
		asmTest6_test_first_transition(0x0512b924, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 8/*9U*/);
	}

	if(nEntriesCounter[0] == 8/*9U*/)
	{
		/* Main1/ S1 Update */
		/* after BOF/Main transition handling the main entry will be notified again from both sides */
		asmTest6_test_first_transition(0x0512b924, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		/* BOF/ Main1 update */
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == nCreatedEntries[0][7/*8*/]);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(),msg.m_nBeforeTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);

		asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 9/*10U*/);
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_53(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_53");
	
	ASM_TEST_LOG_FN_ENTRY();

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 1U);

	nPositionOffset = i32_to_xint64_t(0, 45000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);
}

/*===========================================================================*/
static void asmTest6_54(void)
{
	DIAG_DECLARE_FUNCTION("asmTest6_54");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_Time_Delay(1U);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();
}

/*===========================================================================*/
static void asmTest6_55(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_55");
	
	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 1090000);
	nPacket = i32_to_xint64_t(0, 54500000);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x23,ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/returnAssignHandle,/*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*5U,*/ returnAssignHandle, /*7U,*/ MSM_INDEXER_STATUS_DATA_NOT_CACHED, 0U);

	nPositionOffset = i32_to_xint64_t(0, 1100000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	asm_test6_add_entry(0, fetch_msg.m_nCurrentEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 1U);

	if(nEntriesCounter[0] == 1U)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), nCreatedEntries[0][0],	
			E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

		ASM_TEST_Time_DelayMilli(250U);
	}
}

/*===========================================================================*/
static void asmTest6_56(void)
{
	xint64_t nPositionOffset = i64zero;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest6_56");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* <BOF|--M1--|--S1--|--M2--|--S2--|--S3--|--M4--|--S4--|--M5-cur-pos-|> */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 9/*10*/);

	if(nEntriesCounter[0] == 9/*10U*/)
	{
		nPositionOffset = i64zero;	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][7/*8*/]); /* M1 */

		nPositionOffset = i32_to_xint64_t(0, 30000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][7/*8*/]); /* M1 */

		nPositionOffset = i32_to_xint64_t(0, 969999);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][7/*8*/]); /* M1 */

		nPositionOffset = i32_to_xint64_t(0, 970000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][6/*7*/]); /* S1 */

		nPositionOffset = i32_to_xint64_t(0, 980000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][6/*7*/]); /* S1 */

		nPositionOffset = i32_to_xint64_t(0, 1000000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][0]);

		nPositionOffset = i32_to_xint64_t(0, 1020000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][0]);

		nPositionOffset = i32_to_xint64_t(0, 1030000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][1]);

		nPositionOffset = i32_to_xint64_t(0, 1050000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][1]);

		nPositionOffset = i32_to_xint64_t(0, 1060000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][5/*6*/]);

		nPositionOffset = i32_to_xint64_t(0, 1070000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][5/*6*/]);

		nPositionOffset = i32_to_xint64_t(0, 1089999);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][5/*6*/]);

		nPositionOffset = i32_to_xint64_t(0, 1090000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][2]);

		nPositionOffset = i32_to_xint64_t(0, 1290000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][2]);

		nPositionOffset = i32_to_xint64_t(0, 2170000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][3]);

		nPositionOffset = i32_to_xint64_t(0, 2185000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][3]);

		nPositionOffset = i32_to_xint64_t(0, 2200000);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID));

		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][4]);

		/* since we don't have EOF, the next entry is unknown (main is without end boundary) */
		nPositionOffset = i32_to_xint64_t(0, 3000000);	
		
		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		nPositionOffset = i32_to_xint64_t(0, 3700000);	

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		nPositionOffset = i32_to_xint64_t(0, 3800000);	

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),
			nPositionOffset, &nEntryID) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	}
}

/*===========================================================================*/
static void asmTest6_57(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;

	DIAG_DECLARE_FUNCTION("asmTest6_57");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_LOG_LOW_REPORT_0("ASM FETCH AND LOOK AHEAD TESTS WITH ERROR PARAMS START!!!");

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(ASM_COMMON_SESSION_HANDLE_INVALID,
		i64zero,ASM_TEST_6_FetchListener, &eFetchStatus,&nEntryID,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(27374990U,
		i64zero,ASM_TEST_6_FetchListener, &eFetchStatus,&nEntryID,NULL) == ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		i64zero,NULL, &eFetchStatus,&nEntryID,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		i64zero,ASM_TEST_6_FetchListener, NULL,&nEntryID,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		i64zero,ASM_TEST_6_FetchListener, &eFetchStatus,NULL,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchNextTransition(ASM_COMMON_SESSION_HANDLE_INVALID,
		1U,ASM_TEST_6_FetchListener, &eFetchStatus,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchNextTransition(839304U,
		1U,ASM_TEST_6_FetchListener, &eFetchStatus,NULL) == ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID,
		ASM_TEST_6_FetchListener, &eFetchStatus,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), 1U,
		NULL, &eFetchStatus,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), 1U,
		ASM_TEST_6_FetchListener, NULL, NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), 1U,
		ASM_TEST_6_FetchListener, &eFetchStatus, NULL) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchPrevTransition(ASM_COMMON_SESSION_HANDLE_INVALID,
		1U,ASM_TEST_6_FetchListener, &eFetchStatus,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchPrevTransition(839304U,
		1U,ASM_TEST_6_FetchListener, &eFetchStatus,NULL) == ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID,
		ASM_TEST_6_FetchListener, &eFetchStatus,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), 1U,
		NULL, &eFetchStatus,NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), 1U,
		ASM_TEST_6_FetchListener, NULL, NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), 1U,
		ASM_TEST_6_FetchListener, &eFetchStatus, NULL) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchCancel(ASM_COMMON_SESSION_HANDLE_INVALID, NULL, NULL) == 
		ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_FetchCancel(8348949U, NULL, NULL) == 
		ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAhead(ASM_COMMON_SESSION_HANDLE_INVALID, 1U, 
		E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAhead(7383893U, 1U, 
		E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD) == ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, 
		E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), 1U, 
		E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), 1U, 
		E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_NONE) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAhead(GetPlay1SessionHandle(), 1U, 
		E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_LAST) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAheadStop(ASM_COMMON_SESSION_HANDLE_INVALID,NULL, NULL) == 
		ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_LookAheadStop(3473836U,NULL, NULL) == ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryIDByPosition(ASM_COMMON_SESSION_HANDLE_INVALID/*ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID*/,i64zero, &nEntryID) == 
		ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryIDByPosition(484848U,i64zero, &nEntryID) == 
		ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),i64zero, &nEntryID) == 
		ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryIDByPosition(GetPlay1SessionHandle(),i64zero, NULL) == 
		ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_TEST_LOG_LOW_REPORT_0("ASM FETCH AND LOOK AHEAD TESTS WITH ERROR PARAMS END!!!");
}

/*===========================================================================*/
static void asmTest6_58(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		nMainEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID		nSaEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID		nSecSaEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	ASM_TEST_FETCH_LISTENER_MSG		fetchMsg;
	ASM_COMMON_VIEWING_REPORT_INFO		viewingInfo;
	xint64_t							nPositionOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;
	SYSTEMLOCATOR_Handle sourceLocator=SYSTEMLOCATOR_ILLEGAL_HANDLE;
	uint8_t promoBuffer[PROMO_BUFFER_MAX_LEN];
        uint32_t promoBufferLen = 0;
    bool bSame = false;
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("asmTest6_58");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* Skip scenario : <BOF|--M1--|--S1----|--S2----|--S3-----|---main--|---S4-----|--Main--> */
	/* Skip reason				    missed	 viewed	  0 ads			 	  atm error			  */

	PrepareSkipScenario();

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetPlay1SessionHandle()));

	nPositionOffset = i32_to_xint64_t(0, 20000);

	ASM_TEST_LOG_LOW_REPORT_0("TEST: get first entry");

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
	nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nMainEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetchMsg), &fetchMsg);	

	ASM_CHECK_TRUE(fetchMsg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetchMsg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetchMsg.m_nStatus));

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), fetchMsg.m_nCurrentEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	/*TBD Nurit ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);*/
	nMainEntryID = fetchMsg.m_nCurrentEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nMainEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetchMsg), &fetchMsg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
		fetchMsg.m_nCurrentEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == false);

	nSaEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	memset(&viewingInfo, 0, sizeof(viewingInfo));

	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetPlay1SessionHandle(), nSaEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_SKIPPED, &viewingInfo));

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nSaEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	/* set skipped also as viewed - unexpected, fatal log only */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetPlay1SessionHandle(), nSaEntryID,
						E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo));

	ASMTestCheckMCMSAINotification(GetLive1McConnection(), promoBuffer, promoBufferLen, false);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	/* convert after transition, from <main,SA> to <main, main> */
	ASM_TEST_TRY(ASM_PLAYLIST_ConvertTransition(GetPlay1SessionHandle(), false /* before transition*/,
		nMainEntryID, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET, &transition));

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nMainEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nMainEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == transition.m_StreamPoint.m_nPTS);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nOffset == transition.m_StreamPoint.m_nOffset);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(202U, 1U);

	ASM_TEST_Time_DelayMilli(250U);

	/* get S2 */
	ASM_TEST_LOG_LOW_REPORT_0("TEST: fetch S2 ");
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nSaEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);
	
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetchMsg), &fetchMsg);	
	ASM_TEST_LOG_LOW_REPORT_0("TEST: got completion of S2 ");
	ASM_CHECK_TRUE(fetchMsg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetchMsg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
								fetchMsg.m_nCurrentEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == false);
	ASM_TEST_LOG_LOW_REPORT_0("TEST:  got <S1,S2> transition");
	nSecSaEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSecSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == false);

	ASM_TEST_LOG_LOW_REPORT_0("TEST: set S2 as viewed");

    /*Check for the source locator we retrieved,is corrct or not*/
    ASM_MPL_Session_GetSourceLocatorFromSession(GetPlay1SessionHandle(),&sourceLocator);
    ASM_TEST_TRY(SYSTEMLOCATOR_Compare(sourceLocator,GetCreatedlocator(), &bSame));
    ASM_CHECK_TRUE(bSame);
    
	/* set S2 viewed then as skipped, check that skip of a viewed event is ignored */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetPlay1SessionHandle(), nSecSaEntryID,
						E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo));

	ASMTestCheckMCMSAINotification(GetLive1McConnection(), promoBuffer, promoBufferLen, false);

	ASM_TEST_LOG_LOW_REPORT_0("TEST: set S2 as skipped");

	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetPlay1SessionHandle(), nSecSaEntryID,
						E_ASM_COMMON_VIEWING_EVENT_TYPE_SKIPPED, &viewingInfo));

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSecSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == false);
	
	/* get S3 which is skipped entry because of ads size 0 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nSecSaEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(101U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetchMsg), &fetchMsg);	
	ASM_TEST_LOG_LOW_REPORT_0("TEST: got entry: S3");

	ASM_CHECK_TRUE(fetchMsg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetchMsg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
								fetchMsg.m_nCurrentEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == true);

	nSaEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	/*ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);*/
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	/* convert after transition, from <SA,SA> to <SA, main> */
	ASM_TEST_TRY(ASM_PLAYLIST_ConvertTransition(GetPlay1SessionHandle(), false /* before transition*/,
											ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, 
											E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET, &transition));

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nSecSaEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nSaEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == transition.m_StreamPoint.m_nPTS);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nOffset == transition.m_StreamPoint.m_nOffset);

	/* get next entry - M2 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nSaEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
									nSaEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	nMainEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_LOG_LOW_REPORT_0("TEST: got entry: M2");

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nMainEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	/* convert before transition, from <SA, main> to <main, main> */
	ASM_TEST_TRY(ASM_PLAYLIST_ConvertTransition(GetPlay1SessionHandle(), true /* before transition*/,
											nMainEntryID, 
											E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET, &transition));

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nMainEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nMainEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == transition.m_StreamPoint.m_nPTS);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nOffset == transition.m_StreamPoint.m_nOffset);

	ASM_TEST_LOG_LOW_REPORT_0("TEST: get S4");
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nMainEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	/* check skipped entry because of ATM error */
	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(0U, 0U); /* ATM error */

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetchMsg), &fetchMsg);	
	ASM_TEST_LOG_LOW_REPORT_0("TEST: got entry: S4");

	ASM_CHECK_TRUE(fetchMsg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetchMsg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
									nMainEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == true);
	nSaEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	/*ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);*/
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	ASM_TEST_LOG_FN_EXIT("end");
}

static void	PrepareSkipScenario(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	/* Skip scenario : <BOF|--M1--|--S1----|--S2----|--S3-----|---main--|---S4-----|--Main--> */
	/* Skip reason			 missed    viewed	  0 ads			 	  atm error			  */

	nPositionOffset = i32_to_xint64_t(0, 200000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

	/* M1 */
	//returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*1U,*/MSM_INDEXER_STATUS_BEGINNING_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	/* second time for next call from BOF to determine if its MAin or Skipped after it */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 21);
    returnAssignHandle.bIs_dummy_handle=true;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*1U,*/MSM_INDEXER_STATUS_END_OF_FILE/*MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT*/, 0U);

	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S1 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 1);
     returnAssignHandle.bIs_dummy_handle=false;
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S2 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S3 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 120000);
	nPacket = i32_to_xint64_t(0, 6000000);
	nDuration = i64zero;

	/* M2 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x23, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, nPts, nPositionOffset, nPacket, nDuration,
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 150000);
	nPacket = i32_to_xint64_t(0, 7500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S4 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x24, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/ returnAssignHandle, /*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05E0B784);
	nPositionOffset = i32_to_xint64_t(0, 180000);
	nPacket = i32_to_xint64_t(0, 9000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* Main5 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x24, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*5U,*/ returnAssignHandle, /*7U,*/ MSM_INDEXER_STATUS_OK, 0U);

}
static void asmTest6_59(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest6_59");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 0U;

	ASM_VGV_STUBS_NotifySubscriberConfigUpdate();

	ASM_TEST_Time_DelayMilli(250U);
	
}

static void asmTest6_60(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest6_60");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 1U;

	ASM_VGV_STUBS_NotifySubscriberConfigUpdate();

	ASM_TEST_Time_DelayMilli(250U);

}

/*===========================================================================*/
static void asmTest6_70(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_70");

	ASM_TEST_LOG_FN_ENTRY();

	/* error on fetch by position - error reading from MDI */
	/* playlist should include |BOF|-M- */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_ERROR, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 1080000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
	asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	if(nEntriesCounter[0] == 2)
	{
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
	}
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_70a(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_70a");

	ASM_TEST_LOG_FN_ENTRY();

	/* error on fetch by position - parsing error */
	/* playlist should include |BOF|-M- */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_UNDEF/* to create parsing error */, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 1080000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
	asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	if(nEntriesCounter[0] == 2)
	{
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
	}
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_71(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest6_71");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchNext from BOF after error occured */
	/* Playlist after error reading from MDI: <BOF|--main--| */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][0],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_72(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_72");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchNext from Main after error occured */
	/* Playlist after error reading from MDI: <BOF|--main--| */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_72a(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_72a");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchNext from M2 after error occured */
	/* Playlist after error reading from MDI: <BOF|--M1--|S1|--M2-- */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4);

	if(nEntriesCounter[0] == 4)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][3],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_72b(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_72b");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchNext from M2 after error occured */
	/* Playlist after error reading from MDI: <BOF|--M1--|S1|--M2-|S2|-M3-- */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 6);

	if(nEntriesCounter[0] == 6)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][4],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_72c(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;

	DIAG_DECLARE_FUNCTION("asmTest6_72c");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchPrev from M1 returns BOF */
	/* Playlist after error reading from MDI: <BOF|--M1--|S1|--M2-|S2|-M3-- */

	ASM_CHECK_TRUE(nEntriesCounter[0]==6);

	if(nEntriesCounter[0]==6)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][0],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);

		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][0]);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_72d(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_72d");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchNext from M2 after error occured */
	/* Playlist after error reading from MDI: <BOF|--M1--|S1|--M2-|S2|-M3-- */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5);

	if(nEntriesCounter[0] == 5)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][4],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_72e(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;

	DIAG_DECLARE_FUNCTION("asmTest6_72e");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchPrev from S1 returns BOF */
	/* Playlist after error reading from MDI: <BOF|S1|--M2-|S2|-M3-- */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5);

	if(nEntriesCounter[0] == 5)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][1], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);

		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][1]);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

		ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);

	}

	AsmMsmStubsClearAssignmentData();
	return;
}


/*===========================================================================*/
static void asmTest6_73(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest6_73");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchPrev from Main after error occured */
	/* Playlist after error reading from MDI: <BOF|--main--| */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	if(nEntriesCounter[0] == 2)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(),nCreatedEntries[0][1],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][1], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_74(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_74");

	ASM_TEST_LOG_FN_ENTRY();

	/* S1_out OK, S1_in reading error: |--S1--|--Main--curpos-- */
	/* should create |BOF---Main------ */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*1U,*/ returnAssignHandle, /*MSM_INDEXER_NULL_HANDLE,*/ MSM_INDEXER_STATUS_ERROR, 0U);

	vfile_end_offset = i32_to_xint64_t(0, 1080000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
	asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 2);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

	ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	if(nEntriesCounter[0] == 2)
	{
		ASM_CHECK_TRUE(fetch_msg.m_nCurrentEntryID == nCreatedEntries[0][1]);
	}
	ASM_CHECK_TRUE(fetch_msg.m_pUserData == NULL);

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;

}

/*===========================================================================*/
static void asmTest6_75(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_75");

	ASM_TEST_LOG_FN_ENTRY();

	/* error on fetch next - error reading from MDI */
	/* playlist should include |BOF|-M1-|S1|-M2- */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4);

	if(nEntriesCounter[0] == 4)
	{
		returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

		AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
			ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
			/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_ERROR, 0U);

		vfile_end_offset = i32_to_xint64_t(0, 1080000);
		AsmMsmMfsStubsSetVfileData(vfile_start_offset,
			vfile_end_offset,
			MSM_MFS_STATUS_OK,
			MSM_MFS_STATUS_OK);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][3],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);
	
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_75a(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_75a");

	ASM_TEST_LOG_FN_ENTRY();

	/* error on fetch next - error reading from MDI */
	/* playlist should include -M1-|S1|-M2-|S2|-M3-- */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5);

	if(nEntriesCounter[0] == 5)
	{
		returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

		AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
			ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
			/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_ERROR, 0U);

		vfile_end_offset = i32_to_xint64_t(0, 10000000);
		AsmMsmMfsStubsSetVfileData(vfile_start_offset,
			vfile_end_offset,
			MSM_MFS_STATUS_OK,
			MSM_MFS_STATUS_OK);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][4],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		/* transition BOF|M1 */
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
		ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
		ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
		ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
		asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 6);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_75b(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;


	DIAG_DECLARE_FUNCTION("asmTest6_75b");

	ASM_TEST_LOG_FN_ENTRY();

	/* error on fetch next - error reading from MDI */
	/* playlist should include BOF|S1|-M2-|S2|-M3-- */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5);

	if(nEntriesCounter[0] == 5)
	{
		returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

		AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
			ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
			/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_ERROR, 0U);

		vfile_end_offset = i32_to_xint64_t(0, 10000000);
		AsmMsmMfsStubsSetVfileData(vfile_start_offset,
			vfile_end_offset,
			MSM_MFS_STATUS_OK,
			MSM_MFS_STATUS_OK);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][4],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));
	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_75c(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;
	ASM_TEST_FETCH_LISTENER_MSG fetch_msg;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = true;

	DIAG_DECLARE_FUNCTION("asmTest6_75c");

	ASM_TEST_LOG_FN_ENTRY();

	/* error on fetch next - error reading from MDI */
	/* playlist should include |BOF|-M1-|S1|-M2-|S2|-M3- */

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 1060000);
	nPacket = i32_to_xint64_t(0, 53000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4);

	if(nEntriesCounter[0] == 4)
	{
		returnAssignHandle.position_by_packet=i32_to_xint64_t(0,1);

		AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
			ASMLIB_SD_MATCH_ID_INVALID, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
			/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_ERROR, 0U);

		vfile_end_offset = i32_to_xint64_t(0, 1080000);
		AsmMsmMfsStubsSetVfileData(vfile_start_offset,
			vfile_end_offset,
			MSM_MFS_STATUS_OK,
			MSM_MFS_STATUS_OK);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][3],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_DelayMilli(250U);

		/* transition from M1 to S1 */
		asmTest6_test_first_transition(0x3ec2e4, 1U, 8U/*203U*/, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		/* transition BOF|M1 */
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
		ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
		ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
		ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
		asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 6);

		/* transition from S2 to M3 */
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	
		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
		ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
		ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
		ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
		asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 7);

		/* update transition between M2 and S2 */
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	
		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), msg.m_nAfterTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
		ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
		ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
		ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

		asm_test6_add_entry(0, msg.m_nBeforeTransitionEntryID);
		asm_test6_add_entry(0, msg.m_nAfterTransitionEntryID);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 7);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(fetch_msg), &fetch_msg);	

		ASM_CHECK_TRUE(fetch_msg.m_hSession == GetPlay1SessionHandle());
		ASM_CHECK_TRUE(fetch_msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE); /* M3 */
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(fetch_msg.m_nStatus));

		/* get S2|M3 transition */
		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
			nCreatedEntries[0][3], &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nCreatedEntries[0][3]);
		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), transition.m_AfterTransitionEntryData.m_nEntryId,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == transition.m_AfterTransitionEntryData.m_nEntryId);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

		/* fetch next from M3 returns no data */
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),transition.m_AfterTransitionEntryData.m_nEntryId,
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

		/* fetch by positino with eof offset returns M3 */
		ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
			vfile_end_offset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
		// probably incorrect eof_offset set
		//ASM_CHECK_TRUE(nEntryID == transition.m_AfterTransitionEntryData.m_nEntryId);



	}

	AsmMsmMfsStubsClearVfileData();

	AsmMsmStubsClearAssignmentData();

	return;
}

/*===========================================================================*/
static void asmTest6_76(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest6_76");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchByPosition at EOF position. Should return M2. */
	/* Playlist after error reading from MDI: <BOF|--M1--|S1|--M2-- */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4);

	if(nEntriesCounter[0] == 4)
	{
		nPositionOffset = i32_to_xint64_t(0, 70000);
		
		ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
			nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nEntryID,&info));
		
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
		ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	}

	AsmMsmStubsClearAssignmentData();
	return;
}

/*===========================================================================*/
static void asmTest6_76a(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest6_76a");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchByPosition at EOF position. Should return M3. */
	/* Playlist after error reading from MDI: <BOF|--M1--|S1|--M2--|S2|--M3-- */

	ASM_CHECK_TRUE((nEntriesCounter[0]==6) || (nEntriesCounter[0]==5));

	if((nEntriesCounter[0]==6) || (nEntriesCounter[0]==5))
	{
		nPositionOffset = i32_to_xint64_t(0, 10000000);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
			nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nEntryID,&info));

		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	}

	AsmMsmStubsClearAssignmentData();
	return;
}


/*===========================================================================*/
static void asmTest6_77(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest6_77");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchByPosition(): --M1--|--S2--|-curpos-M2--|--S3--|--M3-- */

	vfile_end_offset = i32_to_xint64_t(0, 10000000);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Prepare S2 and start of M2 items */
	nPts = i32_to_xint64_t(0, 0x3ec2e4);
	nPositionOffset = i32_to_xint64_t(0, 100000);
	nPacket = i32_to_xint64_t(0, 5000000);
	nDuration = i32_to_xint64_t(0, 900000/*67500*/);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x1, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*2U,*/returnAssignHandle,/*4U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x4C7E84/*0x3FCA90*/);
	nPositionOffset = i32_to_xint64_t(0, 110000/*100750*/);
	nPacket = i32_to_xint64_t(0, 5500000/*5024900*/);//tbd?
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 100000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	asmTest6_test_first_transition(0x3ec2e4/*0x058E51C4*/, 1U, 8U/*203U*/, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest6_test_second_transition(0x3ec2e4, 10000U/*750U*/, 1U, 8U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

 	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
 		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
 
 	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
 	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
 	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
 	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
 	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();

}

/*===========================================================================*/
static void asmTest6_77a(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;
	xint64_t vfile_end_offset;
	xint64_t vfile_start_offset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest6_77a");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchByPosition(): BOF|--S2--|-curpos-M2--|--S3--|EOF */

	vfile_start_offset=i32_to_xint64_t(0, 100000);
	vfile_end_offset = i32_to_xint64_t(0, 1929250);
	AsmMsmMfsStubsSetVfileData(vfile_start_offset,
		vfile_end_offset,
		MSM_MFS_STATUS_OK,
		MSM_MFS_STATUS_OK);

	/* Prepare S2 and start of M2 items */
	nPts = i32_to_xint64_t(0, 0x3ec2e4);
	nPositionOffset = i32_to_xint64_t(0, 100000);
	nPacket = i32_to_xint64_t(0, 5000000);
	nDuration = i32_to_xint64_t(0, 900000/*67500*/);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x1, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*2U,*/returnAssignHandle,/*4U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x4C7E84/*0x3FCA90*/);
	nPositionOffset = i32_to_xint64_t(0, 110000/*100750*/);
	nPacket = i32_to_xint64_t(0, 5500000/*5024900*/);
	nDuration = i64zero;

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x1, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPositionOffset = i32_to_xint64_t(0, 100000);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	asmTest6_test_first_transition(0x3ec2e4/*0x058E51C4*/, 1U, 8U/*203U*/, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_BOF);

	asmTest6_test_second_transition(0x3ec2e4, 10000U/*750U*/, 1U, 8U, GetPlay1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	ASM_CHECK_TRUE(msg.m_pUserData == NULL);

	AsmMsmStubsClearAssignmentData();

}

/*===========================================================================*/
static void asmTest6_78(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	ASM_TEST_PLAYLIST_UPDATED_MSG upd_msg;
	SYSTEMLOCATOR_Handle hEventLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	bool match = false;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	DIAG_DECLARE_FUNCTION("asmTest6_78");

	ASM_TEST_LOG_FN_ENTRY();

	/* FetchNext() from M2: --M1--|--S1--|--M2--curpos--|--S2--|--M3-- */

	nPts = i32_to_xint64_t(0, 0x512B924);
	nPositionOffset = i32_to_xint64_t(0, 1899250);
	nPacket = i32_to_xint64_t(0, 94962500);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x2, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/returnAssignHandle,/*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x53BEC04);
	nPositionOffset = i32_to_xint64_t(0, 1929250);
	nPacket = i32_to_xint64_t(0, 96462500);
	nDuration = i32_to_xint64_t(0, 2700000);

	returnAssignHandle.position_by_packet=i32_to_xint64_t(0,6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x2, ASMLIB_SD_MATCH_ID_INVALID, 0U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*5U,*/returnAssignHandle,/*7U,*/ MSM_INDEXER_STATUS_OK, 0U);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 3);

	if(nEntriesCounter[0] == 3)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(),nCreatedEntries[0][2],
			ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

		ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

		ASM_TEST_Time_Delay(1U);

		ASM_ATM_STUB_Notify(2U, 0U);

		ASM_TEST_Time_DelayMilli(250U);

		/* M2 is updated */
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(upd_msg), &upd_msg);	

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), upd_msg.m_nAfterTransitionEntryID,&info));
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == upd_msg.m_nAfterTransitionEntryID);
		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nCreatedEntries[0][2]);
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
		ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
		ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);

		/* transition from M2 to S2 */
		asmTest6_test_first_transition(0x512B924, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 4);

		/* transition from S2 to M3 */
		asmTest6_test_second_transition(0x512B924, 30000U, 1U, 12U, GetPlay1SessionHandle(),0, 
			E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);

		ASM_CHECK_TRUE(nEntriesCounter[0] == 5);
		
	}

	AsmMsmStubsClearAssignmentData();
	return;

}

/*===========================================================================*/
static void asmTest6_80(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		nMainEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID		nSaEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID		nSecSaEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	ASM_TEST_FETCH_LISTENER_MSG		fetchMsg;
	ASM_COMMON_VIEWING_REPORT_INFO		viewingInfo;
	xint64_t							nPositionOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;
	uint32_t nReports = 0U;
	ASM_ATM_STUB_VIEWING_REPORT report;
	int i=0;

	DIAG_DECLARE_FUNCTION("asmTest6_80");

	ASM_TEST_LOG_FN_ENTRY();

	/* Exception on S1, playlist: <BOF|--M1--|--S1----|--M2--> */

	ASM_CHECK_TRUE(nEntriesCounter[0] == 4U);

	memset(&viewingInfo, 0, sizeof(viewingInfo));
	nReports = ASM_ATM_STUB_GetNumOfViewingReports();

	/* pop old reports */
	for (i=0; i<nReports; i++)
	{
		ASM_ATM_STUB_PopNextViewingReport(&report);
	}
	nReports=0;

	nSaEntryID=nCreatedEntries[0][2];

	/* set S1 as viewed */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetPlay1SessionHandle(), nSaEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo));
	
	ASM_CHECK_TRUE((nReports+1) == ASM_ATM_STUB_GetNumOfViewingReports());
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nSaEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == false);
	
	/* report exception */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetPlay1SessionHandle(), nSaEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_FORCED_SKIPPED, &viewingInfo));

	ASM_CHECK_TRUE((nReports+2) == ASM_ATM_STUB_GetNumOfViewingReports());

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetPlay1SessionHandle(), nSaEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nSaEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	memset(&report, 0U, sizeof(report));
	/* POP Report - Pops Next Oldest which should be Start-SA-Playback */
	ASM_ATM_STUB_PopNextViewingReport(&report);

	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_START);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_SA);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	
	memset(&report, 0U, sizeof(report));
	/* POP Report - Pops Next Oldest which should be Exception */
	ASM_ATM_STUB_PopNextViewingReport(&report);

	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_SA);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	
	ASM_TEST_LOG_FN_EXIT("end");

}

static void	PrepareLiveCampaignScenario(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	/*  scenario : <BOF|--M1--|--S1----|--S2----|--S3-----|---main--|---S4-----|--Main--> */
	/* 			live camp	      live camp	 	            live camp		  */
	
	nPositionOffset = i32_to_xint64_t(0, 200000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

// 	/* M1 */
// 	returnAssignHandle.position_by_packet=i32_to_xint64_t(0x7FFFFFFF, 0xFFFFFFFF);
// 	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
// 		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
// 		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*1U,*/MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT, 0U);
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 20);
    returnAssignHandle.bIs_dummy_handle=true;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
        ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, nPts, nPositionOffset, nPacket, nDuration, 
        returnAssignHandle, MSM_INDEXER_STATUS_BEGINNING_OF_FILE, 0U);

    nPts = i32_to_xint64_t(0, 0x053BEC04);
    nPositionOffset = i32_to_xint64_t(0, 30000);
    nPacket = i32_to_xint64_t(0, 1500000);
    nDuration = i32_to_xint64_t(0, 2700000);

    /* S1 - next call from BOF to determine if its MAin or Skipped after it */
    returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 1);
    returnAssignHandle.bIs_dummy_handle=false;
    AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
        ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
        /*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

// 	/* second time for next call from BOF to determine if its MAin or Skipped after it */
// 	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
// 		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false, i64zero, i64zero, i64zero, i64zero, 
// 		/*MSM_INDEXER_NULL_HANDLE,*/returnAssignHandle,/*1U,*/MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT, 0U);

	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S1 - ignored live campaign*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S2 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S3  - ignored live campaign*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x22, 0x23, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*2U,*/returnAssignHandle,/*4U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05B784A4);
	nPositionOffset = i32_to_xint64_t(0, 120000);
	nPacket = i32_to_xint64_t(0, 6000000);
	nDuration = i64zero;

	/* M2 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 4);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[5], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x23, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, nPts, nPositionOffset, nPacket, nDuration,
		/*3U,*/returnAssignHandle,/*5U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05E0B784);
	nPositionOffset = i32_to_xint64_t(0, 150000);
	nPacket = i32_to_xint64_t(0, 7500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S4  - ignored live campaign */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 5);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[6], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		ASMLIB_SD_MATCH_ID_INVALID, 0x24, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*4U,*/ returnAssignHandle, /*6U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x0609EA64);
	nPositionOffset = i32_to_xint64_t(0, 180000);
	nPacket = i32_to_xint64_t(0, 9000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* Main */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 6);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[7], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x24, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*5U,*/ returnAssignHandle, /*7U,*/ MSM_INDEXER_STATUS_OK, 0U);
}

/*===========================================================================*/
static void asmTest6_81(void)
{
	xint64_t nPositionOffset = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	bool						bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO	transition;
	
	DIAG_DECLARE_FUNCTION("asmTest6_81");

	ASM_TEST_LOG_FN_ENTRY();

	PrepareLiveCampaignScenario();

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetPlay1SessionHandle()));
	
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
						nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);
	
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	nEntryID = msg.m_nCurrentEntryID;
		
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), nEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(2001U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* S1 */	
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nEntryID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == true);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), nEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(202U, 1U);

	ASM_TEST_Time_DelayMilli(250U);

	/* S2 */
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nEntryID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == false);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
		
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), nEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(2001U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* S3 */
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == true);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), nEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(2001U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* S4 */
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == true);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetPlay1SessionHandle(), nEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);
	
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
									ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));

	AsmMsmStubsClearAssignmentData();
}

static void	PrepareLiveCampaignBackwardScenario(void)
{
	xint64_t nPts = i64zero;
	xint64_t nPositionOffset = i64zero;
	xint64_t nPacket = i64zero;
	xint64_t nDuration = i64zero;
	MSM_INDEXER_ASSIGN_HANDLE returnAssignHandle;

	/*  scenario : <BOF|--M1--|--S1----|--S2---|--M2 curPos-----> */
	/* 				  	      live camp		     */

	nPositionOffset = i32_to_xint64_t(0, 200000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

	nPts = i32_to_xint64_t(0, 0x058E51C4);
	nPositionOffset = i32_to_xint64_t(0, 90000);
	nPacket = i32_to_xint64_t(0, 4500000);
	nDuration = i32_to_xint64_t(0, 2700000);
	
	/* M2*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 3);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[0], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		0x22, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*5U,*/ returnAssignHandle, /*7U,*/ MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x05651EE4);
	nPositionOffset = i32_to_xint64_t(0, 60000);
	nPacket = i32_to_xint64_t(0, 3000000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S2 -  ignored live campaign*/
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 2);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[1], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE,ASM_INDEX_EVENT_TYPE_RASP_EVENT, 
		0x21, 0x22, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, /*1U,*/returnAssignHandle,/*3U,*/ 
		MSM_INDEXER_STATUS_OK, 0U);

	nPts = i32_to_xint64_t(0, 0x053BEC04);
	nPositionOffset = i32_to_xint64_t(0, 30000);
	nPacket = i32_to_xint64_t(0, 1500000);
	nDuration = i32_to_xint64_t(0, 2700000);

	/* S1 */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[2], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);

	MSM_INDEXER_GetInvalid64(&returnAssignHandle.position_by_packet);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[3], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, ASMLIB_SD_MATCH_ID_INVALID, 0U, false, false,
		nPts, nPositionOffset, nPacket, nDuration, 
		returnAssignHandle, MSM_INDEXER_STATUS_NO_ASSIGN_IN_EFFECT, 0U);
		
	/* S1  again */
	returnAssignHandle.position_by_packet=i32_to_xint64_t(0, 1);
	AsmMsmStubsSetAssignmentData(AsmMsmStubsGlobalBuffer[4], ASM_MSM_STUBS_GLOBAL_BUFFER_SIZE, ASM_INDEX_EVENT_TYPE_RASP_EVENT,
		ASMLIB_SD_MATCH_ID_INVALID, 0x21, 1U, true, true, nPts, nPositionOffset, nPacket, nDuration, 
		/*MSM_INDEXER_NULL_HANDLE,*/ returnAssignHandle, /*2U,*/ MSM_INDEXER_STATUS_OK, 0U);
		
}

/*===========================================================================*/
static void asmTest6_82(void)
{
	xint64_t nPositionOffset = i64zero;
	ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_TEST_FETCH_LISTENER_MSG msg;
	bool						bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO	transition;
	
	DIAG_DECLARE_FUNCTION("asmTest6_82");

	ASM_TEST_LOG_FN_ENTRY();

	PrepareLiveCampaignBackwardScenario();

	nPositionOffset = i32_to_xint64_t(0, 100000);

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetPlay1SessionHandle()));
	
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetPlay1SessionHandle(),
						nPositionOffset, ASM_TEST_6_FetchListener, &eFetchStatus, &nEntryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);
	
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	nEntryID = msg.m_nCurrentEntryID;
		
	ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), nEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(2001U, 0U);

	ASM_TEST_Time_DelayMilli(250U);
	
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nEntryID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_bSkipped == true);
	nEntryID = transition.m_BeforeTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchPrevTransition(GetPlay1SessionHandle(), nEntryID,
												ASM_TEST_6_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_PENDING);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);
	
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED, sizeof(msg), &msg);	
		
	ASM_CHECK_TRUE(msg.m_hSession == GetPlay1SessionHandle());
	ASM_CHECK_TRUE(msg.m_eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(msg.m_nStatus));
	ASM_CHECK_TRUE(msg.m_nCurrentEntryID == nEntryID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_bSkipped == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_bSkipped == false);
	nEntryID = transition.m_BeforeTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetPlay1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	nEntryID = transition.m_BeforeTransitionEntryData.m_nEntryId;

	AsmMsmStubsClearAssignmentData();
}

