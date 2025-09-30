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

#include "asm_test_suites.h"
#include "asm_test_utils.h"
#include "asm_test_common.h"
#include "asm_test_msm.h"
#include "asm_playlist.h"

#include "sysinit_api.h"
#include "systemtime.h"
#include "asm_mpl_session.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

#define ASM_TEST4_MAX_ENTRIES       (5U)

#define PROMO_BUFFER_MAX_LEN        (1024u)
#define AMS_TEST4_ASYNC_ABORT_DELAY (200U)

typedef struct _ASM_TEST_PLAYLIST_UPDATE_DATA
{
	uint32_t m_nTestNum;
}ASM_TEST_PLAYLIST_UPDATE_DATA;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ASM_TEST_PLAYLIST_UPDATE_DATA test4_1_data={1U};

static ASM_COMMON_PLAYLIST_ENTRY_ID nCreatedEntries[2U][ASM_TEST4_MAX_ENTRIES];
static unsigned nEntriesCounter[2U] = {0U, 0U};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_4(void);
static int asmTestSuiteCleanup_4(void);

static void asmTest4_0(void);
static void asmTest4_1(void);
static void asmTest4_2(void);
static void asmTest4_3(void);
static void asmTest4_4(void);
static void asmTest4_5(void);
static void asmTest4_6(void);
static void asmTest4_7(void);
static void asmTest4_8(void);
static void asmTest4_9(void);
static void asmTest4_10(void);
static void asmTest4_10a(void);
static void asmTest4_11(void);
static void asmTest4_12(void);
static void asmTest4_13(void);
static void asmTest4_14(void);
static void asmTest4_15(void);
static void asmTest4_16(void);
static void asmTest4_17(void);
static void asmTest4_18(void);
static void asmTest4_18a(void);
static void asmTest4_19(void);
static void asmTest4_20(void);
static void asmTest4_21(void);
static void asmTest4_22(void);
static void asmTest4_23(void);
static void asmTest4_24(void);
static void asmTest4_25(void);
static void asmTest4_26(void);
static void asmTest4_27(void);
static void asmTest4_28(void);
static void asmTest4_29(void);
static void asmTest4_30(void);
static void asmTest4_31(void);
static void asmTest4_32(void);
static void asmTest4_33(void);
static void asmTest4_34(void);
static void asmTest4_35(void);
static void asmTest4_36(void);
static void asmTest4_37(void);
static void asmTest4_38(void);
static void asmTest4_39(void);
static void asmTest4_40(void);
static void asmTest4_41(void);
static void asmTest4_42(void);
static void asmTest4_49(void);
static void asmTest4_50(void);
static void asmTest4_51(void);
static void asmTest4_52(void);
static void asmTest4_53_old(void);
static void asmTest4_53(void);
static void asmTest4_54(void);
static void asmTest4_55(void);
static void asmTest4_56(void);
static void asmTest4_57(void);
static void asmTest4_58(void);
static void asmTest4_59(void);
static void asmTest4_60(void);
static void asmTest4_61(void);
static void asmTest4_62(void);
static void asmTest4_63(void);
static void asmTest4_64(void);
static void asmTest4_65(void);
static void asmTest4_65a(void);
static void asmTest4_66(void);
static void asmTest4_67(void);
static void asmTest4_68(void);
static void asmTest4_68a(void);
static void asmTest4_69(void);
static void asmTest4_70(void);
static void asmTest4_71(void);
static void asmTest4_72(void);
static void asmTest4_73(void);
static void asmTest4_74(void);

static void asmTest4_75(void);
static void asmTest4_76(void);
static void asmTest4_77(void);
static void asmTest4_78(void);
static void asmTest4_79(void);
static void asmTest4_80(void);
static void asmTest4_81(void);
static void asmTest4_82(void);
static void asmTest4_83(void);
static void asmTest4_84(void);
static void asmTest4_85(void);
static void asmTest4_86(void);
static void asmTest4_87(void);
static void asmTest4_88(void);
static void asmTest4_89(void);
static void asmTest4_90(void);
static void asmTest4_91(void);

static void asmTest4_99(void);

void ASM_TEST_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
	ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID, const void* pUserData);

extern SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignal();
extern SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignal();  

static void asmTest4_test_first_transition(uint32_t pts_point_low, uint32_t pts_point_high, 
	uint32_t nLocatorCongig, uint32_t nLocatorEventID, ASM_COMMON_SESSION_HANDLE hSession, 
	uint32_t nSessionEntriesPos,ASM_COMMON_PLAYLIST_ENTRY_TYPE eFirstEntryType);

static void asmTest4_test_second_transition(uint32_t pts_point_low, uint32_t pts_point_high,
	uint32_t ad_duration, uint32_t nLocatorCongig, uint32_t nLocatorEventID, 
	ASM_COMMON_SESSION_HANDLE hSession, uint32_t nSessionEntriesPos, 
	ASM_COMMON_PLAYLIST_ENTRY_TYPE eSecondEntryType);

static void asm_test4_add_entry(uint32_t nPos, ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID);

static void asmTest4_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel);

static void asmTest4_TestAsyncAbortCompletion(void);

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_4[] = {
	{ "[4.0] Init MCM and ASM session", asmTest4_0 },
	{ "[4.1] Create live session1", asmTest4_1 },
	{ "[4.2] Add spot and read information", asmTest4_2 },
	{ "[4.3] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.4] Destroy live session1", asmTest4_4 },
	{ "[4.4a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.5] Create live session1", asmTest4_1 },
	{ "[4.6] Add spot1 and read information", asmTest4_2 },
	{ "[4.7] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.8] Add spot2 and read information", asmTest4_5 },
	{ "[4.9] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.10] Add spot3 and read information", asmTest4_6 },
	{ "[4.11] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.12] Add spot4 and read information", asmTest4_7 },
	{ "[4.13] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.14] Destroy live session1", asmTest4_4 },
	{ "[4.14a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.15] Create live session1", asmTest4_1 },
	{ "[4.16] Add spot1 and read information", asmTest4_2 },
	{ "[4.17] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.18] Add spot2 and read information", asmTest4_5 },
	{ "[4.19] Add spot3 and read information", asmTest4_6 },
	{ "[4.20] Substitution and free spot 2", asmTest4_8 },
	{ "[4.21] Add spot4 and read information", asmTest4_7 },
	{ "[4.22] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.23] Destroy live session1", asmTest4_4 },
	{ "[4.23a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.24] Create live session1 without SCTE", asmTest4_9 },
	{ "[4.25] Destroy live session1", asmTest4_4 },
	{ "[4.25a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.26] Create record session1", asmTest4_10a },
/*	{ "[4.27] Add spot1 and read information", asmTest4_11 },
	{ "[4.28] Substitution and free playlist entries", asmTest4_15},
	{ "[4.29] Add spot2 and read information", asmTest4_12 },
	{ "[4.30] Add spot3 and read information", asmTest4_13 },
	{ "[4.31] Substitution and free spot 2", asmTest4_17 },
	{ "[4.32] Add spot4 and read information", asmTest4_14 },
	{ "[4.33] Substitution and free playlist entries", asmTest4_15 },*/
	{ "[4.34] Destroy record session1", asmTest4_16 },
	{ "[4.34a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.35] Create live session1", asmTest4_1 },
	{ "[4.36] Create record session1 _shared_ with Live1", asmTest4_10 },
	{ "[4.37] Add spot1 and read information", asmTest4_18a },
	{ "[4.38] Substitution and free playlist entries from Live session", asmTest4_3},
	{ "[4.39] Add spot2 and read information", asmTest4_19 },
	{ "[4.40] Substitution and free playlist entries from record session", asmTest4_15},
	{ "[4.41] Add spot3 and read information", asmTest4_20 },
	{ "[4.42] Substitution and free spot 2 only from Live session", asmTest4_8 },
	{ "[4.43] Substitution and free spot 3 only from record session", asmTest4_17 },
	{ "[4.44] Add spot4 and read information", asmTest4_21 },
	{ "[4.45] Substitution and free playlist entries from Live session", asmTest4_3 },
	{ "[4.46] Substitution and free playlist entries from Record session", asmTest4_15 },
	{ "[4.47] Destroy live session1", asmTest4_4 },
	{ "[4.48] Destroy record session1", asmTest4_16 },
	{ "[4.48a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.49] Create live session1", asmTest4_1 },
	{ "[4.50] Add spot1 and read information", asmTest4_2 },
	{ "[4.51] Send rules info for spot 2 and  evaluate it", asmTest4_22 },
	{ "[4.52] Send rules info for spot 3", asmTest4_23 },
	{ "[4.53] Send splice info for spot 4", asmTest4_24 },
	{ "[4.54] Send splice info for spot 2 and immediately destroy session", asmTest4_25 },
	{ "[4.54a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.55] Create live session1", asmTest4_1 },
	{ "[4.56] Send splice info for spot 1", asmTest4_26 },
	{ "[4.57] Send splice info for spot 2", asmTest4_27 },
	{ "[4.58] Send splice info for spot 3", asmTest4_28 },
	{ "[4.59] Send rules info for spot 4", asmTest4_29 },
	{ "[4.60] Evaluate rules 4", asmTest4_35 },
	{ "[4.61] Send rules info for spot 5", asmTest4_30 },
	{ "[4.62] Send rules info for spot 6", asmTest4_31 },
	{ "[4.63] Send splice info for spot 4", asmTest4_32 },
	{ "[4.64] check entries for spot 4", asmTest4_36 },
	{ "[4.65] Substitution and free spot 4 only ", asmTest4_8 },
	{ "[4.66] Send splice info for spot 5", asmTest4_33 },
	{ "[4.67] Evaluate rules 5", asmTest4_37 },
	{ "[4.68] check entries for spot 5", asmTest4_38 },
	{ "[4.69] Send splice info for spot 6", asmTest4_34 },
	{ "[4.70] Evaluate rules 6", asmTest4_39 },
	{ "[4.71] check entries for spot 6", asmTest4_40 },
	{ "[4.72] Substitution and free spots", asmTest4_3 },
	{ "[4.73] Destroy live session1", asmTest4_4 },
	{ "[4.73a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.74] Create live session1", asmTest4_1 },
	{ "[4.75] Add spot1 and read information", asmTest4_2 },
	{ "[4.76] Call to PLAYLIST API without its initialization", asmTest4_41 },
	{ "[4.77] Call to PLAYLIST API with invalid parameters", asmTest4_42 },
	{ "[4.78] Destroy live session1", asmTest4_4 },
	{ "[4.78a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.80] Test Asynchronous Abort Completion", asmTest4_TestAsyncAbortCompletion },
	{ "[4.86] Create live session1", asmTest4_1 },
	{ "[4.87] Add normal spot1 ", asmTest4_2},
	{ "[4.88] Add spot2 with splice out equal to splice out of first spot (can repeat after 26 hours)", asmTest4_49},
	{ "[4.89] Add normal spot 3", asmTest4_6},
	{ "[4.90] Add again spot3 - check it is discarded", asmTest4_50},
	{ "[4.90a] Add spot5 with wrong session handle and check that data is discarded", asmTest4_64},
	{ "[4.91] Add spot5 with empty list returned from ATM", asmTest4_51},
	{ "[4.92] Add spot6 with wrong ads duration returned from ATM", asmTest4_52},
	{ "[4.93] Destroy live session1", asmTest4_4 },
	{ "[4.93a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.94] Create live session1", asmTest4_1 },
	{ "[4.95] Add spot1 and read information", asmTest4_2 },
	{ "[4.96] Suspend session", asmTest4_53},
	{ "[4.97] Send rules info for spot 2", asmTest4_54 },
	{ "[4.98] Send splice info for spot 2", asmTest4_27 },
	{ "[4.99] Check list is not empty", asmTest4_55},
	{ "[4.100] Playlist cleanup", asmTest4_56 },
	{ "[4.100] Send rules info for spot 3", asmTest4_23 },
	{ "[4.101] Send splice info for spot 3", asmTest4_28 },
	{ "[4.99] Check list is not ready", asmTest4_57},
	{ "[4.102] Resume session", asmTest4_58},
	{ "[4.103] Send rules info for spot 4", asmTest4_29 },
	{ "[4.104] Send splice info for spot 4", asmTest4_32 },
	{ "[4.105] Evaluate rules 4", asmTest4_35 },
	{ "[4.106] check entries for spot 4", asmTest4_36 },
	{ "[4.107] Destroy live session1", asmTest4_4 },
	{ "[4.107a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.108] Create live session1", asmTest4_1 },
	{ "[4.109] Check signalling exception", asmTest4_59 },
	{ "[4.110] Destroy live session1", asmTest4_4 },
	{ "[4.110a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.111] Create live session1", asmTest4_1 },
	{ "[4.112] Add spot1 and read information", asmTest4_2 },
	{ "[4.113] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.114] Add spot2 and read information", asmTest4_5 },
	{ "[4.115] Add back to back spot201 and read information", asmTest4_60 },
	{ "[4.116] Add back to back spot202 and read information", asmTest4_61 },
	{ "[4.117] Substitution and free spot 2 ", asmTest4_8 },
	{ "[4.118] Add back to back spot203 and read information", asmTest4_62 },
	{ "[4.119] Substitution and free spot 201 ", asmTest4_63 },
	{ "[4.120] Substitution and free spot 202 ", asmTest4_63 },
	{ "[4.121] Add spot3 and read information", asmTest4_6 },
	{ "[4.122] Substitution and free spot 203 ", asmTest4_63 },
	{ "[4.123] Destroy live session1", asmTest4_4 },
	{ "[4.123a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.124] Create live session1", asmTest4_1 },
	{ "[4.125] Add spot2 with different ATM duration  and read information", asmTest4_68 },
	{ "[4.126] Add back to back spot201 with different ATM duration and read information", asmTest4_65 },
	{ "[4.127] Add back to back spot202 with different ATM duration and read information", asmTest4_66 },
	{ "[4.128] Add back to back spot203 with different ATM duration and read information", asmTest4_67 },
	{ "[4.129] Substitution and free spot 201 ", asmTest4_63 },
	{ "[4.130] Substitution and free spot 202 ", asmTest4_63 },
	{ "[4.131] Add spot3 and read information", asmTest4_6 },
	{ "[4.132] Substitution and free spot 203 ", asmTest4_63 },
	{ "[4.133] Destroy live session1", asmTest4_4 },
	{ "[4.133a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.133b] Terminate MCM and ASM session", asmTest4_99 },
	{ "[4.133c] shutdown ", asmTest4_82 },
	{ "[4.133d] Set config duration difference tolerance to 0 ", asmTest4_84 },
	{ "[4.133e] init - prepare - run ", asmTest4_83 },
	{ "[4.133f] Init MCM and ASM session", asmTest4_0 },
	{ "[4.133g] Create live session1", asmTest4_1 },
	{ "[4.133h] Add spot2 with different ATM duration, confirm no substitution ", asmTest4_68a },
	{ "[4.133i] Add back to back spot201 with different ATM duration, confirm no substitution", asmTest4_65a },
	{ "[4.133j] Destroy live session1", asmTest4_4 },
	{ "[4.133k] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.133l] Terminate MCM and ASM session", asmTest4_99 },
	{ "[4.133m] shutdown ", asmTest4_82 },
	{ "[4.133n] restore original config duration dif tolerance ", asmTest4_85 },
	{ "[4.133o] init - prepare - run ", asmTest4_83 },
	{ "[4.133p] Init MCM and ASM session", asmTest4_0 },
	{ "[4.134] Create live session1", asmTest4_1 },
	{ "[4.135] Add spot7 and read information", asmTest4_69 },
	{ "[4.136] Add spot8 and read information", asmTest4_70 },
	{ "[4.137] Add spot1 and read information", asmTest4_2 },
	{ "[4.138] Check entries order", asmTest4_71 },
	{ "[4.139] Destroy live session1", asmTest4_4 },
	{ "[4.139a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.140] Create live session1", asmTest4_1 },
	{ "[4.141] Add spot1 with Ad pts wrap around and read information", asmTest4_72 },
	{ "[4.142] Add spot7 and read information", asmTest4_69 },
	{ "[4.143] Add spot2 and read information", asmTest4_5 },
	{ "[4.144] Check entries order", asmTest4_71 },
	{ "[4.145] Destroy live session1", asmTest4_4 },
	{ "[4.145a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.146] Create live session1", asmTest4_1 },
	{ "[4.147] Add spot7 and read information", asmTest4_69 },
	{ "[4.148] Add spot8 with Ad pts wrap around and read information", asmTest4_73 },
	{ "[4.149] Add spot1 and read information", asmTest4_2 },
	{ "[4.150] Check entries order", asmTest4_71 },
	{ "[4.151] Destroy live session1", asmTest4_4 },
	{ "[4.151a] Check All instances are destroyed", asmTest4_53_old},

	{ "[4.152]  Terminate MCM and ASM session", asmTest4_99 },
	{ "[4.152a] shutdown ", asmTest4_82 },
	{ "[4.152b] Set config param IsB2BDisabled to true", asmTest4_80 },
	{ "[4.152c] init - prepare - run ", asmTest4_83 },
	{ "[4.152d] Init MCM and ASM session", asmTest4_0 },
	{ "[4.152e] Create live session1", asmTest4_1 },
	{ "[4.153] Add spot1 and read information", asmTest4_2 },
	{ "[4.154] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.155] Add spot2 and read information", asmTest4_5 },
	{ "[4.156] Add back to back spot201  - check not added", asmTest4_75 },
	{ "[4.157] Add back to back spot202 and read information", asmTest4_76 },
	{ "[4.158] Substitution and free spot 2 ", asmTest4_8 },
	{ "[4.159] Add back to back spot203 and check not added", asmTest4_77 },
	{ "[4.160] Add spot3 and read information", asmTest4_6 },
	{ "[4.161] Destroy live session1", asmTest4_4 },
	{ "[4.161a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4.161b] Terminate MCM and ASM session", asmTest4_99 },
	{ "[4.161c] shutdown ", asmTest4_82 },
	{ "[4.161d] Restore IsB2BDisabled to false", asmTest4_81 },
	{ "[4.161e] init - prepare - run ", asmTest4_83 },
	{ "[4.161f] Init MCM and ASM session", asmTest4_0 },

	{ "[4.162] Create live session1", asmTest4_1 },
	{ "[4.163] Add spot and read information", asmTest4_2 },
	{ "[4.164] Viewing report for main and substitution", asmTest4_74 },
	{ "[4.165] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.166] Destroy live session1", asmTest4_4 },
	{ "[4.167] Check All instances are destroyed", asmTest4_53_old},

	/* check new spot after pts warp around is added to end of playlist (CQ1091614) */
	{ "[4.168] Create live session1", asmTest4_1 },
	{ "[4.169] Add spot and read information", asmTest4_5 },
	{ "[4.170] Add earlier spot and read information", asmTest4_2 },
	{ "[4.171] Destroy live session1", asmTest4_4 },
	{ "[4.172] Check All instances are destroyed", asmTest4_53_old},

	/* Shortened spots in live */
	{ "[4.173] Create live session1", asmTest4_1 },
	{ "[4.174] Add spot210 and read information", asmTest4_89 },
	{ "[4.175] Add overlapping/shortened spot201  - check not added", asmTest4_90 },
	{ "[4.176] Add spot202 and read information", asmTest4_76 },
	{ "[4.177] Substitution and free spot 210 ", asmTest4_8 },
	{ "[4.178] Add back to back spot203 and read information", asmTest4_62 },
	{ "[4.179] Substitution and free spot 202 ", asmTest4_63 },
	{ "[4.180] Substitution and free spot 203 ", asmTest4_63 },
	{ "[4.181] Destroy live session1", asmTest4_4 },
	{ "[4.182] Check All instances are destroyed", asmTest4_53_old},

	/* Live compaigns */
	{ "[4.183] Create live session1", asmTest4_1 },
	{ "[4.184] Add live campaign and see no spot added", asmTest4_86 },
	{ "[4.185] Destroy live session1", asmTest4_4 },

	{ "[4.186] Create live session1", asmTest4_1 },
	{ "[4.187] Add b2b, the second is live campaign, see only one spot added", asmTest4_87 },
	{ "[4.188] Destroy live session1", asmTest4_4 },

	{ "[4.189] Create live session1", asmTest4_1 },
	{ "[4.190] Add b2b, the first is live campaign, see only one spot added", asmTest4_88 },
	{ "[4.191] Destroy live session1", asmTest4_4 },
	{ "[4.192] Check All instances are destroyed", asmTest4_53_old},

	/* Main too short in live */
	{ "[4.193] Create live session1", asmTest4_1 },
	{ "[4.194] Add spot1 and read information", asmTest4_2 },
	{ "[4.195] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.196] Signal spot9 which is too close  - check not added", asmTest4_91 },
	{ "[4.197] Add spot2 and read information", asmTest4_5 },
	{ "[4.198] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.199] Add spot3 and read information", asmTest4_6 },
	{ "[4.200] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.201] Add spot4 and read information", asmTest4_7 },
	{ "[4.202] Substitution and free playlist entries", asmTest4_3 },
	{ "[4.203] Destroy live session1", asmTest4_4 },
	{ "[4.204] Check All instances are destroyed", asmTest4_53_old},

	{ "[4.999] Terminate MCM and ASM session", asmTest4_99 }
};

static const CU_TestInfo asmTestSuiteTestsArray_4Star[] = {
	{ "[4S.0] Init MCM and ASM session", asmTest4_0 },
	{ "[4S.1] Create live session1", asmTest4_1 },
	{ "[4S.2] Add multiple ads per spot and read information", asmTest4_78 },
	{ "[4S.3] Add B2B multiple ads per spot and read information", asmTest4_79 },
	{ "[4S.4] Substitution and free playlist entries", asmTest4_3 },
	{ "[4S.5] Destroy live session1", asmTest4_4 },
	{ "[4S.5a] Check All instances are destroyed", asmTest4_53_old},
	{ "[4S.6] Terminate MCM and ASM session", asmTest4_99 }//,
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

static void asmTest4_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_0");
	
	ASM_TEST_LOG_FN_ENTRY();
	
	InitAndRegisterMCM();
	InitASMSession();
	ASM_TEST_TRY (ASM_PLAYLIST_Init());
	return;
}
/*===========================================================================*/
static void asmTest4_1(void)
{
	
 
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;

	DIAG_DECLARE_FUNCTION("asmTest4_1");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunLive1();
	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetLive1SessionHandle(), ASM_TEST_PlaylistUpdateCallback, &test4_1_data));
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE);

	return;
}

/*===========================================================================*/
static void asmTest4_2(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_2");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
/* frees all entries besides the last one in the list */
static void asmTest4_3(void)
{
	
	uint32_t i = 0U;
	DIAG_DECLARE_FUNCTION("asmTest4_3");

	ASM_TEST_LOG_FN_ENTRY();

	for(i=0U; i<nEntriesCounter[0]-1U; i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(), nCreatedEntries[0][i]));
	}

	nCreatedEntries[0][0] = nCreatedEntries[0][nEntriesCounter[0]-1U];
	nEntriesCounter[0] = 1U;

	return;
}

/*===========================================================================*/
static void asmTest4_4(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_4");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetLive1SessionHandle()));

	StopAndDestroyLive1();

	nEntriesCounter[0] = 0U;
	return;
}

/*===========================================================================*/
static void asmTest4_5(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_5");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x0512B924U, 0U, 1U, 12U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0512B924U, 0U, 30000U, 1U, 12U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/*===========================================================================*/
static void asmTest4_6(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_6");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x0B82AC24U, 0U, 1U, 23U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0B82AC24U, 0U, 30000U, 1U, 23U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_7(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_7");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(4U));

	ASM_ATM_STUB_Notify(4U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(4U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x1056A264U, 0U, 1U, 304U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x1056A264U, 0U, 30000U, 1U, 304U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
/* frees only one main asset and spot */
static void asmTest4_8(void)
{
	
		
	uint32_t i = 0U;
	DIAG_DECLARE_FUNCTION("asmTest4_8");
	ASM_TEST_LOG_FN_ENTRY();


	ASM_CHECK_TRUE(nEntriesCounter[0]>2U);
	if(nEntriesCounter[0] > 2U)
	for(i=0U; i<2U; i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(), nCreatedEntries[0][i]));
	}
	
	for(i=2U; i<nEntriesCounter[0]; i++)
	{
		nCreatedEntries[0][i-2U] = nCreatedEntries[0][i];
	}
	nEntriesCounter[0] -= 2U;

	return;
}

/*===========================================================================*/
static void asmTest4_9(void)
{
	

	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;

	DIAG_DECLARE_FUNCTION("asmTest4_9");
	
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunLive1NoSCTE();
	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetLive1SessionHandle(), ASM_TEST_PlaylistUpdateCallback, &test4_1_data));
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE);

	return;
}

/*===========================================================================*/
static void asmTest4_10a(void)
{
	

	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
/*	ASM_COMMON_PLAYLIST_ENTRY_INFO info;*/

	DIAG_DECLARE_FUNCTION("asmTest4_10a");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRecord1SessionHandle(), ASM_TEST_PlaylistUpdateCallback, &test4_1_data));
	ASM_TEST_FAILURE(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
/*	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE);
*/
	return;
}
/*===========================================================================*/
static void asmTest4_10(void)
{
	

	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;

	DIAG_DECLARE_FUNCTION("asmTest4_10");
	ASM_TEST_LOG_FN_ENTRY();

	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRecord1SessionHandle(), ASM_TEST_PlaylistUpdateCallback, &test4_1_data));
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE);

	return;
}

/*===========================================================================*/
static void asmTest4_11(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_11");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetRecord1SessionHandle(),1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_12(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_12");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x0512B924U, 0U, 1U, 12U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0512B924U, 0U, 30000U, 1U, 12U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/*===========================================================================*/
static void asmTest4_13(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_13");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x0B82AC24U, 0U, 1U, 23U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0B82AC24U, 0U, 30000U, 1U, 23U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/*===========================================================================*/
static void asmTest4_14(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_14");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(4U));

	ASM_ATM_STUB_Notify(4U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(4U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x1056A264U, 0U, 1U, 304U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x1056A264U, 0U, 30000U, 1U, 304U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
/* frees all entries besides the last one in the list */
static void asmTest4_15(void)
{
	

	uint32_t i = 0U;
	DIAG_DECLARE_FUNCTION("asmTest4_15");

	ASM_TEST_LOG_FN_ENTRY();

	for(i=0U; i<nEntriesCounter[1]-1U; i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetRecord1SessionHandle(), nCreatedEntries[1][i]));
	}

	nCreatedEntries[1][0] = nCreatedEntries[1][nEntriesCounter[1]-1U];
	nEntriesCounter[1] = 1U;

	return;
}

/*===========================================================================*/
static void asmTest4_16(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_16");
	
	ASM_TEST_LOG_FN_ENTRY();


	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetRecord1SessionHandle()));

	StopAndDestroyRecord1();

	nEntriesCounter[1] = 0U;
	return;
}

/*===========================================================================*/
/* frees only one main asset and spot */
static void asmTest4_17(void)
{
	

	uint32_t i = 0U;
	DIAG_DECLARE_FUNCTION("asmTest4_17");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(nEntriesCounter[1]>2U);
	if(nEntriesCounter[1] > 2U)
	for(i=0U; i<2U; i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetRecord1SessionHandle(), nCreatedEntries[1][i]));
	}
	
	for(i=2U; i<nEntriesCounter[1]; i++)
	{
		nCreatedEntries[1][i-2U] = nCreatedEntries[1][i];
	}
	nEntriesCounter[1] -= 2U;

	return;
}

/*===========================================================================*/
static void asmTest4_18(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_18");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	
	ASM_ATM_STUB_Notify(1U, 1U);
	ASM_TEST_Time_DelayMilli(250U);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_18a(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_18a");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	AsmMsmStubsSetAndKeepRecordPosition(1000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_19(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_19");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);
	ASM_TEST_Time_DelayMilli(250U);

	AsmMsmStubsSetAndKeepRecordPosition(22000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x0512B924U, 0U, 1U, 12U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_first_transition(0x0512B924U, 0U, 1U, 12U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0512B924U, 0U, 30000U, 1U, 12U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0512B924U, 0U, 30000U, 1U, 12U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/*===========================================================================*/
static void asmTest4_20(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_20");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	AsmMsmStubsSetAndKeepRecordPosition(82000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x0B82AC24U, 0U, 1U, 23U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_first_transition(0x0B82AC24U, 0U, 1U, 23U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0B82AC24U, 0U, 30000U, 1U, 23U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0B82AC24U, 0U, 30000U, 1U, 23U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/*===========================================================================*/
static void asmTest4_21(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_21");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(4U));

	ASM_ATM_STUB_Notify(4U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	AsmMsmStubsSetAndKeepRecordPosition(122000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(4U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x1056A264U, 0U, 1U, 304U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_first_transition(0x1056A264U, 0U, 1U, 304U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x1056A264U, 0U, 30000U, 1U, 304U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x1056A264U, 0U, 30000U, 1U, 304U, GetRecord1SessionHandle(), 1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_22(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_22");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);
	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void asmTest4_23(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_23");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));
	ASM_TEST_Time_Delay(1U);
}

/*===========================================================================*/
static void asmTest4_24(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_24");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(4U));
	ASM_TEST_Time_Delay(1U);
}

/*===========================================================================*/
static void asmTest4_25(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_25");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetLive1SessionHandle()));

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));

	StopAndDestroyLive1();

	nEntriesCounter[0] = 0U;
	return;
}

/*===========================================================================*/
static void asmTest4_26(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_26");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);
}
/*===========================================================================*/
static void asmTest4_27(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_27");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_Delay(1U);
}
/*===========================================================================*/
static void asmTest4_28(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_28");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_Delay(1U);
}

/*===========================================================================*/
static void asmTest4_29(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_29");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(4U));
}

/*===========================================================================*/
static void asmTest4_30(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_30");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(5U));
}
/*===========================================================================*/
static void asmTest4_31(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_31");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(6U));
}

/*===========================================================================*/
static void asmTest4_32(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_32");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(4U));
	ASM_TEST_Time_Delay(1U);
}

/*===========================================================================*/
static void asmTest4_33(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_33");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(5U));
	ASM_TEST_Time_Delay(1U);
}

/*===========================================================================*/
static void asmTest4_34(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_34");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(6U));
	ASM_TEST_Time_Delay(1U);
}


/*===========================================================================*/
static void asmTest4_35(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_35");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_ATM_STUB_Notify(4U, 0U);
	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void asmTest4_36(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_36");
	
	ASM_TEST_LOG_FN_ENTRY();

	asmTest4_test_first_transition(0x1056A264U, 0U, 1U, 304U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x1056A264U, 0U, 30000U, 1U, 304U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}


/*===========================================================================*/
static void asmTest4_37(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_37");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_ATM_STUB_Notify(5U, 0U);
	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void asmTest4_38(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_38");
	
	ASM_TEST_LOG_FN_ENTRY();

	asmTest4_test_first_transition(0x138E9BE4U, 0U, 1U, 405U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x138E9BE4U, 0U, 30000U, 1U, 405U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_39(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_39");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_ATM_STUB_Notify(6U, 1U);
	ASM_TEST_Time_DelayMilli(250U);
}

/*===========================================================================*/
static void asmTest4_40(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_40");
	
	ASM_TEST_LOG_FN_ENTRY();

	asmTest4_test_first_transition(0x152A98A4U, 0U, 1U, 506U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x152A98A4U, 0U, 30000U, 1U, 506U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_41(void)
{

	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_VIEWING_REPORT_INFO viewingInfo;

	DIAG_DECLARE_FUNCTION("asmTest4_41");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_LOG_LOW_REPORT_0("ASM PLAYLIST TESTS WITH ERROR PARAMS START!!!");

	ASM_TEST_TRY (ASM_PLAYLIST_UnregisterForUpdate(GetLive1SessionHandle()));
	/* call APIs with not initialized PLAYLIST API */
	ASM_TEST_TRY (ASM_PLAYLIST_Terminate());

	ASM_CHECK_TRUE(ASM_PLAYLIST_RegisterForUpdate(GetLive1SessionHandle(),
		ASM_TEST_PlaylistUpdateCallback, &test4_1_data) == ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

	ASM_CHECK_TRUE(ASM_PLAYLIST_UnregisterForUpdate(GetLive1SessionHandle()) == 
		ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(),&nEntryID) ==
		ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

	ASM_CHECK_TRUE(nEntriesCounter[0]>2U);
	if(nEntriesCounter[0]>2U)
	{
		memset(&viewingInfo, 0, sizeof(viewingInfo));
		viewingInfo.m_nEventTimeSeconds = 2345U;
		viewingInfo.m_nEventMilli = 6789U;

		ASM_CHECK_TRUE(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
			E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo) == ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),nCreatedEntries[0][0],
			&bTrasitionIsValid, &transition) == ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),nCreatedEntries[0][0],
			&bTrasitionIsValid, &transition) == ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		ASM_CHECK_TRUE(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(),nCreatedEntries[0][0]) == 
			ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(),nCreatedEntries[0][0], &info) == 
			ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

		ASM_CHECK_TRUE(ASM_PLAYLIST_Terminate() == ASM_COMMON_PLAYLIST_STATUS_NOT_READY);

	}

	ASM_TEST_TRY(ASM_PLAYLIST_Init());
}

/*===========================================================================*/
static void asmTest4_42(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_VIEWING_REPORT_INFO viewingInfo;

	DIAG_DECLARE_FUNCTION("asmTest4_42");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(ASM_PLAYLIST_RegisterForUpdate(ASM_COMMON_SESSION_HANDLE_INVALID,
		ASM_TEST_PlaylistUpdateCallback, &test4_1_data) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_RegisterForUpdate(929293U,
		ASM_TEST_PlaylistUpdateCallback, &test4_1_data) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_RegisterForUpdate(929293U,
		ASM_TEST_PlaylistUpdateCallback, &test4_1_data) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_TEST_TRY (ASM_PLAYLIST_RegisterForUpdate(GetLive1SessionHandle(),NULL, NULL));

	ASM_CHECK_TRUE(ASM_PLAYLIST_UnregisterForUpdate(ASM_COMMON_SESSION_HANDLE_INVALID) == 
		ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_UnregisterForUpdate(37838299U) == 
		ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetLive1SessionHandle()));

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetStartingEntryID(ASM_COMMON_SESSION_HANDLE_INVALID,&nEntryID) ==
		ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetStartingEntryID(238929020U,&nEntryID) ==
		ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(),NULL) ==
		ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(),&nEntryID));

	ASM_CHECK_TRUE(nEntriesCounter[0]>2U);
	if(nEntriesCounter[0]>2U)
	{
		ASM_CHECK_TRUE(nEntryID == nCreatedEntries[0][0]);

		memset(&viewingInfo, 0, sizeof(viewingInfo));
		viewingInfo.m_nEventTimeSeconds = 2345U;
		viewingInfo.m_nEventMilli = 6789U;

		/* Invalid Session Handle */
		ASM_CHECK_TRUE(ASM_PLAYLIST_ViewingReport(ASM_COMMON_SESSION_HANDLE_INVALID, nEntryID,
			E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		/* Session Does not exist, No such playlist */
		ASM_CHECK_TRUE(ASM_PLAYLIST_ViewingReport(183894900U, nEntryID,
			E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		/* Invalid Entry ID shall be reported OK as Main event */
		ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID,
			E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo));

		/* Entry ID does not exist */
		ASM_CHECK_TRUE(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), 283947628U,
			E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		/* Event Type None can not be reported */
		ASM_CHECK_TRUE(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
			E_ASM_COMMON_VIEWING_EVENT_TYPE_NONE, &viewingInfo) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		/* Invalid Event Type can not be reported */
		ASM_CHECK_TRUE(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
			237647, &viewingInfo) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		/* Invalid - No Viewing Info */
		ASM_CHECK_TRUE(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
			E_ASM_COMMON_VIEWING_EVENT_TYPE_START, NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(ASM_COMMON_SESSION_HANDLE_INVALID,
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(20340488U,
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
			ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
			84834990U, &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
			nCreatedEntries[0][0], NULL, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
			nCreatedEntries[0][0], &bTrasitionIsValid, NULL) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition));

		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nCreatedEntries[0][0]);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(ASM_COMMON_SESSION_HANDLE_INVALID,
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(20340488U,
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
			ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
			84834990U, &bTrasitionIsValid, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
			nCreatedEntries[0][0], NULL, &transition) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
			nCreatedEntries[0][0], &bTrasitionIsValid, NULL) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
			nCreatedEntries[0][0], &bTrasitionIsValid, &transition));

		ASM_CHECK_TRUE(bTrasitionIsValid == false);

		ASM_CHECK_TRUE(ASM_PLAYLIST_FreeEntry(ASM_COMMON_SESSION_HANDLE_INVALID,
			nCreatedEntries[0][0]) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_FreeEntry(37834490U,
			nCreatedEntries[0][0]) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(),
			ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(),
			3536457U) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryInfo(ASM_COMMON_SESSION_HANDLE_INVALID,
			nCreatedEntries[0][0], &info) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryInfo(7373830U,
			nCreatedEntries[0][0], &info) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(),
			ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID, &info) == 
			ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(),
			23423548U, &info) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(),
			nCreatedEntries[0][0], NULL) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(),
			nCreatedEntries[0][0], &info));

		ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nCreatedEntries[0][0]);
	}

	ASM_TEST_FAILURE(ASM_PLAYLIST_Clear(GetLive1SessionHandle()));

	SuspendLiveSession1();

	ASM_CHECK_TRUE(ASM_PLAYLIST_Clear(ASM_COMMON_SESSION_HANDLE_INVALID) == ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
	ASM_CHECK_TRUE(ASM_PLAYLIST_Clear(72782689U) == ASM_COMMON_PLAYLIST_STATUS_NOT_FOUND);
	ASM_TEST_TRY(ASM_PLAYLIST_Clear(GetLive1SessionHandle()));

	ResumeLiveSession1();

	ASM_TEST_FAILURE(ASM_PLAYLIST_Clear(GetLive1SessionHandle()));

	ASM_TEST_LOG_LOW_REPORT_0("ASM PLAYLIST TESTS WITH ERROR PARAMS END!!!");

}

/*===========================================================================*/
static void asmTest4_TestAsyncAbortCompletion(void)
{
    uint32_t i, nMaxSOObjects = 0U;
    SYSTEMCONFIG_HANDLE cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION(__func__);

    ASM_TEST_LOG_FN_ENTRY();

    /* Open the config file to read the maximum number of substitution objects to create. */
    ASM_TEST_TRY(SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE, &cfg_handle));

    ASM_TEST_TRY(SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_PLAYLIST,
                 ASMLIB_PLAYLIST_MAX_SUBSTITUTION_OBJECTS, &nMaxSOObjects));

    ASM_TEST_LOG_LOW_REPORT_1("Maximum number of substitution objects: %u", nMaxSOObjects);

    ASM_TEST_TRY(SYSTEMCONFIG_CloseFile(cfg_handle));

    /* Allow the test to perform asynchronous Aborts */
    ASM_ATM_STUB_SetAsyncAbortCompletion(true);

    /* Running the scenario more times than the maximum number of substitution objects so that the
     * test fails if we have a leak */
    for (i = 0U; i < nMaxSOObjects + 1U; i++)
    {
        /* Create live session1 */
        asmTest4_1();

        /* Add 3 spots without ATM answer */
        ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));
        ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));
        ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

        /* Destroy live session1 start */
        ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetLive1SessionHandle()));

        StopAndDestroyLive1AsyncPart1();
        nEntriesCounter[0] = 0U;

        /* Notify 3 asynchronous aborts from ATM */
        ASM_TEST_TRY (ASM_ATM_STUB_NotifyAbort());
        ASM_TEST_Time_DelayMilli(AMS_TEST4_ASYNC_ABORT_DELAY);
        ASM_TEST_TRY (ASM_ATM_STUB_NotifyAbort());
        ASM_TEST_Time_DelayMilli(AMS_TEST4_ASYNC_ABORT_DELAY);
        ASM_TEST_TRY (ASM_ATM_STUB_NotifyAbort());
        ASM_TEST_Time_DelayMilli(AMS_TEST4_ASYNC_ABORT_DELAY);

        /* Destroy live session1 check */
        StopAndDestroyLive1AsyncPart2();

        /* Check All instances are destroyed */
        asmTest4_53_old();
    }

    /* Reset the Abort back the the default for testing (synchronous) */
    ASM_ATM_STUB_SetAsyncAbortCompletion(false);

    ASM_TEST_LOG_FN_EXIT("");
}

/*===========================================================================*/
static void asmTest4_49(void)
{
	SYSTEM_STATUS stat;
	SYSTEMTIME_TIMEDATE systemtime;
	SYSTEMTIME_CLOCK_CALENDAR clockcalendar;
	
	DIAG_DECLARE_FUNCTION("asmTest4_49");

	ASM_TEST_LOG_FN_ENTRY();

	stat = SYSTEMTIME_GetTime(&systemtime);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(stat));
	stat = SYSTEMTIME_AddSeconds(&systemtime, (int32_t) 95443); /* PTS wrap time in seconds */
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(stat));
	stat = SYSTEMTIME_ConvertTimeDateToClockCalendar(systemtime,  &clockcalendar);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(stat));
	stat = SYSTEMTIME_SetTime(&clockcalendar, 0);
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	/* Send splice information with wrong splice out pts equal to splice out of first spot */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(52U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 12U, GetLive1SessionHandle(),1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 30000U, 1U, 12U,  GetLive1SessionHandle(),1, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	
}

/*===========================================================================*/
static void asmTest4_50(void)
{
	uint32_t nRequests = 0U;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	uint32_t i=0U;

	DIAG_DECLARE_FUNCTION("asmTest4_50");

	ASM_TEST_LOG_LOW_REPORT_0("Start");

	nRequests = ASM_ATM_STUB_GetNumOfEvaluateRequests();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	/* the rules, which already processed should not be processed again */
	ASM_CHECK_TRUE(nRequests == ASM_ATM_STUB_GetNumOfEvaluateRequests());

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_Delay(1U);

	/* check that there are no new entries */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	/* now we expect only 6 valid transitions */
	for(i=0U; i<6U;i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
			nEntryID, &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
		nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	}

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_LOW_REPORT_0("End");

}

/*===========================================================================*/
static void asmTest4_51(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	uint32_t i=0U;

	DIAG_DECLARE_FUNCTION("asmTest4_51");

	ASM_TEST_LOG_LOW_REPORT_0("Start");

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(5U));

	ASM_ATM_STUB_Notify(101U, 0U);
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(5U));
	ASM_TEST_Time_Delay(1U);

	/* check that there are no new entries */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	/* now we expect only 6 valid transitions */
	for(i=0U; i<6U;i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
			nEntryID, &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
		nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	}

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_LOW_REPORT_0("End");

}

/*===========================================================================*/
static void asmTest4_52(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	uint32_t i=0U;

	DIAG_DECLARE_FUNCTION("asmTest4_52");

	ASM_TEST_LOG_LOW_REPORT_0("Start");

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(6U));

	ASM_ATM_STUB_Notify(102U, 0U);
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(6U));
	ASM_TEST_Time_Delay(1U);

	/* check that there are no new entries */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	/* now we expect only 6 valid transitions */
	for(i=0U; i<6U;i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
			nEntryID, &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
		nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	}

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_LOW_REPORT_0("End");

}
/*===========================================================================*/
static void asmTest4_53_old(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_53_old");

	ASM_TEST_LOG_LOW_REPORT_0("asmTest4_53_old");

	ASM_TEST_TRY(ASM_ATM_STUB_CheckAllInstancesReleased());
}
/*===========================================================================*/
static void asmTest4_53(void)
{
	SuspendLiveSession1();
}

/*===========================================================================*/
static void asmTest4_54(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_54");

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));
}

/*===========================================================================*/
static void asmTest4_55(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest4_55");

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
}

/*===========================================================================*/
static void asmTest4_56(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_56");

	ASM_TEST_TRY(ASM_PLAYLIST_Clear(GetLive1SessionHandle()));
	nEntriesCounter[0] = 1U;
}

/*===========================================================================*/
static void asmTest4_57(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;

	DIAG_DECLARE_FUNCTION("asmTest4_57");

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID) == ASM_COMMON_PLAYLIST_STATUS_NOT_READY);
}

/*===========================================================================*/
static void asmTest4_58(void)
{
	ResumeLiveSession1();
}

/*===========================================================================*/
static void asmTest4_59(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;

	DIAG_DECLARE_FUNCTION("asmTest4_59");

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_CHECK_TRUE(ASM_ATM_STUB_GetNumOfEvaluateRequests() == 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}

/*===========================================================================*/
static void asmTest4_60(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_60");

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(250U);

	asmTest4_test_first_transition(0x053BEC04U, 0U, 1U, 201U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x053BEC04U, 0U, 30000U, 1U, 201U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/*===========================================================================*/
static void asmTest4_61(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_61");

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(202U));

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(202U));
	ASM_TEST_Time_DelayMilli(250U);
 
	asmTest4_test_first_transition(0x05651EE4U, 0U, 1U, 202U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x05651EE4U, 0U, 30000U, 1U, 202U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}
/*===========================================================================*/
static void asmTest4_62(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_62");

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(203U));

	ASM_ATM_STUB_Notify(203U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(203U));
	ASM_TEST_Time_DelayMilli(250U);

	asmTest4_test_first_transition(0x058E51C4U, 0U, 1U, 203U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x058E51C4U, 0U, 30000U, 1U, 203U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/* Frees only one first item (usually must be a sustitution item in a back to back sequence)*/
static void asmTest4_63(void)
{
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("asmTest4_63");

	ASM_CHECK_TRUE(nEntriesCounter[0]>1U);
	if(nEntriesCounter[0] > 1U)
	ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(), nCreatedEntries[0][0]));
	
	for(i=1U; i<nEntriesCounter[0]; i++)
	{
		nCreatedEntries[0][i-1U] = nCreatedEntries[0][i];
	}
	nEntriesCounter[0] -= 1U;

	return;
}

/*===========================================================================*/
static void asmTest4_64(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	uint32_t i=0U;

	DIAG_DECLARE_FUNCTION("asmTest4_64");

	ASM_TEST_SFM_SetTriggerWithErrorTag(true);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(5U));

	ASM_CHECK_TRUE(0U == ASM_ATM_STUB_GetNumOfEvaluateRequests());


	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(5U));
	ASM_TEST_Time_Delay(1U);


	ASM_TEST_SFM_SetTriggerWithErrorTag(false);

	/* check that there are no new entries */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	/* now we expect only 6 valid transitions */
	for(i=0U; i<6U;i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
			nEntryID, &bTrasitionIsValid, &transition));
		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
		nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	}

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}

/*===========================================================================*/
static void asmTest4_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_99");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (ASM_PLAYLIST_Terminate());
	UnregisterAndTermMCM();
	TermASMSession();
	return;
}
/*===========================================================================*/
void ASM_TEST_addSuite_4(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_4, asmTestSuiteCleanup_4); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_4)/sizeof(asmTestSuiteTestsArray_4[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_4[i].pName, asmTestSuiteTestsArray_4[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_4[testNumber].pName, asmTestSuiteTestsArray_4[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
void ASM_TEST_addSuite_4Star(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_4, asmTestSuiteCleanup_4); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_4Star)/sizeof(asmTestSuiteTestsArray_4Star[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_4Star[i].pName, asmTestSuiteTestsArray_4Star[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_4Star[testNumber].pName, asmTestSuiteTestsArray_4Star[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}


/*===========================================================================*/
static int asmTestSuiteInit_4(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_4(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/

void ASM_TEST_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									 ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									 const void* pUserData)
{

	ASM_TEST_PLAYLIST_UPDATED_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST_PlaylistUpdateCallback");

	msg.m_hSession = hSession;
	msg.m_nBeforeTransitionEntryID = nBeforeTransitionEntryID;
	msg.m_nAfterTransitionEntryID = nAfterTransitionEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED,(void*)&msg, sizeof(msg)));
}

static void asm_test4_add_entry(uint32_t nPos, ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID)
{
	unsigned int i = 0;
	bool bFound = false;

	for (i=0U; i<nEntriesCounter[nPos]; i++)
	{
		if(nCreatedEntries[nPos][i] == nEntryID)
		{
			bFound = true;

			if(i != nEntriesCounter[nPos]-1)
			{
				/* we support addition only to the end of the list, so if there is an entry in the middle, 
				which should be added, then we expect the next entry should be added after it and all currentries should be removed */
				nEntriesCounter[nPos] = i+1;
			}
			break;
		}
	}

	if(bFound == false)
	{
		nCreatedEntries[nPos][nEntriesCounter[nPos]] = nEntryID;
		nEntriesCounter[nPos]++;
	}
}

static void asmTest4_test_first_transition(uint32_t pts_point_low, 
										   uint32_t pts_point_high, 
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

	DIAG_DECLARE_FUNCTION("asmTest4_test_first_transition");

	pts_point = i32_to_xint64_t(pts_point_high, pts_point_low);

	ASMTestCreateEventLocator(nLocatorCongig, nLocatorEventID, &hEventLocator);
	ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(((ASM_TEST_PLAYLIST_UPDATE_DATA*)(msg.m_pUserData))->m_nTestNum == 1U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(hSession, msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == eFirstEntryType);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	if (eFirstEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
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

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(hSession, 
		msg.m_nBeforeTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == eFirstEntryType);
	if (eFirstEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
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

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == pts_point);
	
	asm_test4_add_entry(nSessionEntriesPos,transition.m_BeforeTransitionEntryData.m_nEntryId);
	asm_test4_add_entry(nSessionEntriesPos,transition.m_AfterTransitionEntryData.m_nEntryId);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(hSession, 
		msg.m_nAfterTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == eFirstEntryType);
	if (eFirstEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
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

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == pts_point);
	
	ASM_TEST_TRY(SYSTEMLOCATOR_Delete(hEventLocator));
	
	return;
}
/*===========================================================================*/
static void asmTest4_test_second_transition(uint32_t pts_point_low, 
											uint32_t pts_point_high,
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
	xint64_t nMaxPts = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest4_test_second_transition");

	ASMTestCreateEventLocator(nLocatorCongig, nLocatorEventID, &hEventLocator);
	ASM_CHECK_TRUE(hEventLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE);

	pts_point = i32_to_xint64_t(pts_point_high, pts_point_low);

	nAdDuration = i32_to_xint64_t(0, ad_duration*90U);

	pts_point = xint64_t_add(&pts_point, &nAdDuration);

	nMaxPts = i32_to_xint64_t(2, 0);
	if(xint64_t_cmp(&pts_point, &nMaxPts)>=0)
	{
		pts_point = xint64_t_sub(&pts_point, &nMaxPts);
	}
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);	

	ASM_CHECK_TRUE(((ASM_TEST_PLAYLIST_UPDATE_DATA*)(msg.m_pUserData))->m_nTestNum == 1U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(hSession, msg.m_nBeforeTransitionEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(SYSTEMLOCATOR_Compare(hEventLocator,info.m_EntryData.m_hLocator,&match));
	ASM_CHECK_TRUE(match == true);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	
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
	
	if (eSecondEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET)
	{
	ASM_CHECK_TRUE((transition.m_AfterTransitionEntryInPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryInPoint.m_nPTS == pts_point);
	}

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(transition.m_StreamPoint.m_nPTS == pts_point);
	
	asm_test4_add_entry(nSessionEntriesPos, transition.m_BeforeTransitionEntryData.m_nEntryId);
	asm_test4_add_entry(nSessionEntriesPos, transition.m_AfterTransitionEntryData.m_nEntryId);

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
static void asmTest4_65(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_65");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(1201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(250U);

	asmTest4_test_first_transition(0x053BEC04U, 0U, 1U, 201U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x053BEC04U, 0U, 30000U, 1U, 201U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_LOG_FN_EXIT("");
}

/*===========================================================================*/
static void asmTest4_65a(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	
	DIAG_DECLARE_FUNCTION("asmTest4_65a");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(1201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
					nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_FN_EXIT("");
}


/*===========================================================================*/
static void asmTest4_66(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_66");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(202U));

	ASM_ATM_STUB_Notify(1202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(202U));
	ASM_TEST_Time_DelayMilli(250U);
 
	asmTest4_test_first_transition(0x05651EE4U, 0U, 1U, 202U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x05651EE4U, 0U, 30000U, 1U, 202U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_LOG_FN_EXIT("");
}
/*===========================================================================*/
static void asmTest4_67(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_67");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(203U));

	ASM_ATM_STUB_Notify(1203U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(203U));
	ASM_TEST_Time_DelayMilli(250U);

	asmTest4_test_first_transition(0x058E51C4U, 0U, 1U, 203U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x058E51C4U, 0U, 30000U, 1U, 203U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_LOG_FN_EXIT("");
}

/*===========================================================================*/
static void asmTest4_68(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_68");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(1002U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x0512B924U, 0U, 1U, 12U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0512B924U, 0U, 30000U, 1U, 12U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_LOG_FN_EXIT("");
}

/*===========================================================================*/
static void asmTest4_68a(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;

	DIAG_DECLARE_FUNCTION("asmTest4_68a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(1002U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_Delay(1U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
					nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_LOG_FN_EXIT("");
}

/*===========================================================================*/
static void asmTest4_69(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_69");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(7U));

	ASM_ATM_STUB_Notify(7U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(7U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x10340000, 1U, 1U, 607U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x10340000, 1U, 30000U, 1U, 607U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_LOG_FN_EXIT("");
}

/*===========================================================================*/
static void asmTest4_70(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_70");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(8U));

	ASM_ATM_STUB_Notify(8U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(8U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0xFFE91CA0, 1U, 1U, 708U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0xFFE91CA0, 1U, 30000U, 1U, 708U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_LOG_FN_EXIT("");
}

/*===========================================================================*/
static void asmTest4_71(void)
{
	int i = 0;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO info;

	DIAG_DECLARE_FUNCTION("asmTest4_71");

	ASM_TEST_LOG_FN_ENTRY();

	for (i=0U; i<(nEntriesCounter[0]-1); i++)
	{
		ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
			nCreatedEntries[0][i], &bTrasitionIsValid, &info));

		ASM_CHECK_TRUE(bTrasitionIsValid == true);
		ASM_CHECK_TRUE(info.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][i+1]);
	}
}

/*===========================================================================*/
static void asmTest4_72(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_72");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1301, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}

/*===========================================================================*/
static void asmTest4_73(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_73");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(8U));

	ASM_ATM_STUB_Notify(1308U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(8U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0xFFE91CA0, 1U, 1U, 708U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0xFFE91CA0, 1U, 30000U, 1U, 708U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
}
/*===========================================================================*/
static void asmTest4_74(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_VIEWING_REPORT_INFO viewingInfo;
	uint32_t nReports = 0U;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	ASM_ATM_STUB_VIEWING_REPORT report;
	xint64_t nPos = i64zero;
	uint32_t nDurationInMs = 0U;
	uint8_t promoBuffer[PROMO_BUFFER_MAX_LEN];
	uint32_t promoBufferLen = 0u;
	int i = 0;
    bool bSame = false;
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
    SYSTEMLOCATOR_Handle sourceLocator=SYSTEMLOCATOR_ILLEGAL_HANDLE;
    SYSTEMLOCATOR_Handle expectedSourceLocator=SYSTEMLOCATOR_ILLEGAL_HANDLE;

	DIAG_DECLARE_FUNCTION("asmTest4_74");
	ASM_TEST_LOG_FN_ENTRY();

	/* check that there are no new entries */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	nReports = ASM_ATM_STUB_GetNumOfViewingReports();

	memset(&viewingInfo, 0, sizeof(viewingInfo));
	viewingInfo.m_nEventTimeSeconds = 2345U;
	viewingInfo.m_nEventMilli = 6789U;

	/* PUSH Stop-Main-Live Report */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_STOP, &viewingInfo));

	ASM_CHECK_TRUE((nReports+1) == ASM_ATM_STUB_GetNumOfViewingReports());

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	memset(&viewingInfo, 0, sizeof(viewingInfo));
	viewingInfo.m_nSpeed = 1000U;
	viewingInfo.m_nPosition = i64zero;
	viewingInfo.m_nEventTimeSeconds = 2345U;
	viewingInfo.m_nEventMilli = 6789U;

	/* PUSH Report Start-SA-Live */
	for(i = 0; i < PROMO_BUFFER_MAX_LEN; i++)
	{
		promoBuffer[i] = i;
	}
	promoBufferLen = PROMO_BUFFER_MAX_LEN;
	ASM_ATM_STUB_SetPromo(promoBuffer, promoBufferLen);

	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo));

	ASMTestCheckMCMSAINotification(GetLive1McConnection(), promoBuffer, promoBufferLen, true);
	ASM_CHECK_TRUE((nReports + 2) == ASM_ATM_STUB_GetNumOfViewingReports());

	memset(&report, 0U, sizeof(report));
	/* POP Report - Pops Oldest which should be Stop-Main-Live */
	ASM_ATM_STUB_PopNextViewingReport(&report);
	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_MAIN);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);

	memset(&report, 0U, sizeof(report));
	/* POP Report - Pops Next Oldest which should be Start-SA-Live */
	ASM_ATM_STUB_PopNextViewingReport(&report);

	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_START);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_SA);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	ASM_CHECK_TRUE(report.m_nCampaignID == 1U);
	ASM_CHECK_TRUE(report.m_nAdID == 1U);
	ASM_CHECK_TRUE(report.m_nInstanceID == 1U);
	ASM_CHECK_TRUE(report.m_nAvailID == 1U);
	ASM_CHECK_TRUE(report.m_nSpeed == 1000U);
	ASM_CHECK_TRUE(report.m_nOffset == i64zero);
	ASM_CHECK_TRUE(report.m_nTime == 2345U);
	ASM_CHECK_TRUE(report.m_nMilli == 6789U);

	ASM_CHECK_TRUE(nReports == ASM_ATM_STUB_GetNumOfViewingReports());

	nDurationInMs = 15000U;
	nPos = i32_to_xint64_t(0, nDurationInMs);

	memset(&viewingInfo, 0, sizeof(viewingInfo));
	viewingInfo.m_nSpeed = 30000U;
	viewingInfo.m_nPosition = nPos;
	viewingInfo.m_nEventTimeSeconds = 2360U;
	viewingInfo.m_nEventMilli = 6780U;

	/* PUSH Report "Speed Change"-SA-Live */
	promoBufferLen = 10;
	ASM_ATM_STUB_SetPromo(promoBuffer, promoBufferLen);
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE, &viewingInfo));

	ASMTestCheckMCMSAINotification(GetLive1McConnection(), promoBuffer, promoBufferLen, true);
	ASM_CHECK_TRUE((nReports + 1) == ASM_ATM_STUB_GetNumOfViewingReports());

	memset(&report, 0U, sizeof(report));
	/* POP Report "Speed Change"-SA-Live */
	ASM_ATM_STUB_PopNextViewingReport(&report);

	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_SA);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	ASM_CHECK_TRUE(report.m_nCampaignID == 1U);
	ASM_CHECK_TRUE(report.m_nAdID == 1U);
	ASM_CHECK_TRUE(report.m_nInstanceID == 1U);
	ASM_CHECK_TRUE(report.m_nAvailID == 1U);
	ASM_CHECK_TRUE(report.m_nSpeed == 30000U);
	ASM_CHECK_TRUE(report.m_nOffset == nPos);
	ASM_CHECK_TRUE(report.m_nTime == 2360U);
	ASM_CHECK_TRUE(report.m_nMilli == 6780U);

	ASM_CHECK_TRUE(nReports == ASM_ATM_STUB_GetNumOfViewingReports());

	nDurationInMs = 30000U;
	nPos = i32_to_xint64_t(0, nDurationInMs);

	memset(&viewingInfo, 0, sizeof(viewingInfo));
	viewingInfo.m_nSpeed = 30000U;
	viewingInfo.m_nPosition = nPos;
	viewingInfo.m_nEventTimeSeconds = 2361U;
	viewingInfo.m_nEventMilli = 1780U;

    /*Check for the source locator we retrieved, is correct or not*/
    ASM_MPL_Session_GetSourceLocatorFromSession(GetLive1SessionHandle(),&sourceLocator);
    expectedSourceLocator = GetCreatedlocator();
    ASM_TEST_LOG_LOW_REPORT_2("sourceLocator %x expectedSourceLocator %x", sourceLocator, expectedSourceLocator);
    ASM_TEST_TRY(SYSTEMLOCATOR_Compare(sourceLocator,expectedSourceLocator, &bSame));
    
    ASM_CHECK_TRUE(bSame);

	/* PUSH Report Stop-SA-Live */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_STOP, &viewingInfo));

	promoBufferLen = 0;
	ASMTestCheckMCMSAINotification(GetLive1McConnection(), promoBuffer, promoBufferLen, true);
	ASM_CHECK_TRUE((nReports + 1) == ASM_ATM_STUB_GetNumOfViewingReports());

	memset(&report, 0U, sizeof(report));
	/* POP Report Stop-SA-Live  */
	ASM_ATM_STUB_PopNextViewingReport(&report);

	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_SA);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	ASM_CHECK_TRUE(report.m_nCampaignID == 1U);
	ASM_CHECK_TRUE(report.m_nAdID == 1U);
	ASM_CHECK_TRUE(report.m_nInstanceID == 1U);
	ASM_CHECK_TRUE(report.m_nAvailID == 1U);
	ASM_CHECK_TRUE(report.m_nSpeed == 30000U);
	ASM_CHECK_TRUE(report.m_nOffset == nPos);
	ASM_CHECK_TRUE(report.m_nTime == 2361U);
	ASM_CHECK_TRUE(report.m_nMilli == 1780U);

	ASM_CHECK_TRUE((nReports) == ASM_ATM_STUB_GetNumOfViewingReports());

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
		nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	nEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	memset(&viewingInfo, 0, sizeof(viewingInfo));
	viewingInfo.m_nEventTimeSeconds = 2361U;
	viewingInfo.m_nEventMilli = 1780U;


	/* PUSH Report Invalid entryId: should result in START-Main-Live */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID,
		E_ATM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo));

	ASM_CHECK_TRUE((nReports + 1) == ASM_ATM_STUB_GetNumOfViewingReports());

	memset(&report, 0U, sizeof(report));
	/* POP Report (Invalid Entry) Start-Main-Live */
	ASM_ATM_STUB_PopNextViewingReport(&report);

	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_START);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_MAIN);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	ASM_CHECK_TRUE(report.m_nTime == 2361U);
	ASM_CHECK_TRUE(report.m_nMilli == 1780U);


	/* PUSH Report Start-Main-Live */
	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetLive1SessionHandle(), nEntryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_START, &viewingInfo));

	memset(&report, 0U, sizeof(report));
	/* POP Report - Pops Oldest which should be Start-Main-Live */
	ASM_ATM_STUB_PopNextViewingReport(&report);
	ASM_CHECK_TRUE(report.m_eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_START);
	ASM_CHECK_TRUE(report.m_eAssetType == ATM_COMMON_ASSET_TYPE_MAIN);
	ASM_CHECK_TRUE(report.m_eSessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);


	ASM_CHECK_TRUE(nReports == ASM_ATM_STUB_GetNumOfViewingReports());
}


/*===========================================================================*/
static void asmTest4_75(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;	
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = false;
	
	DIAG_DECLARE_FUNCTION("asmTest4_75");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), 
		nCreatedEntries[0][nEntriesCounter[0]-2],&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nCreatedEntries[0][nEntriesCounter[0]-2], &bTrasitionIsValid, &transition));
	
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][nEntriesCounter[0]-1]);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(xint64_t_low(&(transition.m_StreamPoint.m_nPTS)) == 0x053BEC04);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nCreatedEntries[0][nEntriesCounter[0]-1], &bTrasitionIsValid, &transition));
	
	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}

/*===========================================================================*/
static void asmTest4_76(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_76");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(202U));

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(202U));
	ASM_TEST_Time_DelayMilli(250U);
 
	asmTest4_test_first_transition(0x05651EE4U, 0U, 1U, 202U, GetLive1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x05651EE4U, 0U, 30000U, 1U, 202U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}
/*===========================================================================*/
static void asmTest4_77(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;	
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = false;

	DIAG_DECLARE_FUNCTION("asmTest4_77");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(203U));

	ASM_ATM_STUB_Notify(203U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(203U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), 
		nCreatedEntries[0][nEntriesCounter[0]-2],&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nCreatedEntries[0][nEntriesCounter[0]-2], &bTrasitionIsValid, &transition));
	
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][nEntriesCounter[0]-1]);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(xint64_t_low(&(transition.m_StreamPoint.m_nPTS)) == 0x058E51C4);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nCreatedEntries[0][nEntriesCounter[0]-1], &bTrasitionIsValid, &transition));
	
	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}


/*===========================================================================*/
static void asmTest4_78(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_78");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(302U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(250U);

	asmTest4_test_first_transition(0x0512B924U, 0U, 1U, 22U, GetLive1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x0512B924U, 0U, 10000U, 1U, 22U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x052074C4U, 0U, 10000U, 1U, 33U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x052E3064U, 0U, 10000U, 1U, 44U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);

}

/*===========================================================================*/
static void asmTest4_79(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_79");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(nEntriesCounter[0] == 5U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(30201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(250U);

	asmTest4_test_first_transition(0x053BEC04U, 0U, 1U, 55U, GetLive1SessionHandle(),0, 
		E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x053BEC04U, 0U, 15000U, 1U, 55U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	asmTest4_test_second_transition(0x05508574U, 0U, 15000U, 1U, 66U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_CHECK_TRUE(nEntriesCounter[0] == 7U);

}


/*===========================================================================*/
static void asmTest4_80(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest4_80");
	ASM_TEST_LOG_FN_ENTRY();

	/* backup current systemcommon config file */
	rtn = rename (STD_CONFIG_NAME, BAK_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_3("backup systemcommon config file %s to %s returned %d ", SYSTEMCOMMON_CFG_FILE, BCK_SYSTEMCOMMON_CONFIG_FILE, rtn);
	ASM_CHECK_TRUE(rtn==0);

	/* take sky systemcommon config file */
	rtn = rename (SKY_SYSTEMCOMMON_CONFIG_NAME, STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_3("rename systemcommon bskyb config %s to %s returned %d ", SKY_SYSTEMCOMMON_CONFIG_FILE, SYSTEMCOMMON_CFG_FILE, rtn);
	ASM_CHECK_TRUE(rtn==0);
}
/*===========================================================================*/
static void asmTest4_81(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest4_81");

	ASM_TEST_LOG_FN_ENTRY();

	rtn = unlink(STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("unlink systemcommon file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

	/* restore backed-up config files */
	rtn = rename(BAK_CONFIG_NAME, STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("restore systemcommon file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);
}

/*===========================================================================*/
static void asmTest4_82(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_82");

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, 1234));
	asmTest4_RunLevelRequestNotification(SYSINIT_RunLevelRequestShutdown);
	ASM_TEST_Time_Delay(1U);
}


/*===========================================================================*/
static void asmTest4_83(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_83");

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, 1234));
	asmTest4_RunLevelRequestNotification(SYSINIT_RunLevelRequestInitialise);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, 1234));
	asmTest4_RunLevelRequestNotification(SYSINIT_RunLevelRequestPrepare);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestActive, 1234));
	asmTest4_RunLevelRequestNotification(SYSINIT_RunLevelRequestActive);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestPVR, 1234));
	asmTest4_RunLevelRequestNotification(SYSINIT_RunLevelRequestPVR);
}


static void asmTest4_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel)
{
	SYSINIT_API_RunLevelNotification newRunLevelNotification;

	DIAG_DECLARE_FUNCTION("asmTest4_RunLevelRequestNotification");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged_CALLED,
										sizeof(newRunLevelNotification), &newRunLevelNotification);

	CU_ASSERT_EQUAL_FATAL(newRunLevel, newRunLevelNotification);
	ASM_TEST_LOG_LOW_REPORT_2("Received runlevel=%d, requested runlevel=%d", newRunLevelNotification, newRunLevel);
}

/*===========================================================================*/
static void asmTest4_84(void)
{
	int  rtn;
	DIAG_DECLARE_FUNCTION("asmTest4_84");
	
	ASM_TEST_LOG_FN_ENTRY();

	/* backup current config files */
	rtn = rename (STD_CONFIG_NAME, BAK_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("backup asmlib config file returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

	(void)unlink(STD_CONFIG_NAME);

	/* set config files with changes*/
	rtn = rename (CHANGE_CONFIG_NAME, STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("rename change asmlib config returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);
}

/*===========================================================================*/
static void asmTest4_85(void)
{
	int  rtn;
	DIAG_DECLARE_FUNCTION("asmTest4_85");
	
	ASM_TEST_LOG_FN_ENTRY();

	(void)unlink(STD_CONFIG_NAME);


	/* restore original config file*/
	rtn = rename (BAK_CONFIG_NAME, STD_CONFIG_NAME);
	ASM_TEST_LOG_LOW_REPORT_1("restore original asmlib config returned %d ", rtn);
	ASM_CHECK_TRUE(rtn==0);

}

/*===========================================================================*/
static void asmTest4_86(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;

	DIAG_DECLARE_FUNCTION("asmTest4_86");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(2001, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);
	
	/* check only main entry exist */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), 
												nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}


/*===========================================================================*/
static void asmTest4_87(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_87");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(2001U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_Delay(1U);

	/* check for only one subsitution */
	asmTest4_test_first_transition(0x3EC2E4U, 0U, 1U, 8U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x3EC2E4U, 0U, 10000U, 1U, 8U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);	
}

/*===========================================================================*/
static void asmTest4_88(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_88");
	
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(2001U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_Delay(1U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_Delay(1U);

	/* check for only one subsitution */
	asmTest4_test_first_transition(0x053BEC04U, 0U, 1U, 201U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x053BEC04U, 0U, 30000U, 1U, 201U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);	
}

/*===========================================================================*/
static void asmTest4_89(void)
{
	DIAG_DECLARE_FUNCTION("asmTest4_89");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(210U));

	ASM_ATM_STUB_Notify(210U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(210U));
	ASM_TEST_Time_Delay(1U);

	asmTest4_test_first_transition(0x052074C4U, 0U, 1U, 210U, GetLive1SessionHandle(),0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	asmTest4_test_second_transition(0x052074C4U, 0U, 30000U, 1U, 210U, GetLive1SessionHandle(), 0, E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

}

/*===========================================================================*/
static void asmTest4_90(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = false;

	DIAG_DECLARE_FUNCTION("asmTest4_90");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(),
		nCreatedEntries[0][nEntriesCounter[0]-2],&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nCreatedEntries[0][nEntriesCounter[0]-2], &bTrasitionIsValid, &transition));

	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == nCreatedEntries[0][nEntriesCounter[0]-1]);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);
	ASM_CHECK_TRUE(xint64_t_low(&(transition.m_StreamPoint.m_nPTS)) == 0x0549a7a4);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nCreatedEntries[0][nEntriesCounter[0]-1], &bTrasitionIsValid, &transition));

	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}

/*===========================================================================*/
static void asmTest4_91(void)
{
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid = false;
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
//#define TEST_FOR_LEAKS
#ifdef TEST_FOR_LEAKS
	int ii;
#endif

	DIAG_DECLARE_FUNCTION("asmTest4_91");

	ASM_TEST_LOG_FN_ENTRY();


#ifdef TEST_FOR_LEAKS
	for (ii = 0; ii < 100; ii++)
	{
#endif

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(9U));

	ASM_ATM_STUB_Notify(9U, 0U);

	ASM_TEST_Time_DelayMilli(100U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(9U));
	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
			nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

#ifdef TEST_FOR_LEAKS
	}
#endif
}

