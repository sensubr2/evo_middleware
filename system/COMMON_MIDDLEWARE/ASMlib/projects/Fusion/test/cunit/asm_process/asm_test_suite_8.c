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
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_record_info.h"
#include "asm_test_msm.h"
#include "asm_session.h"
#include "asm_playlist.h"

#include "sysinit_api.h"

/******************************************************************************\
  \Definitions
\******************************************************************************/

ASM_TEST_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static ASM_COMMON_PLAYLIST_ENTRY_ID lastRbPlayEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
static ASM_COMMON_PLAYLIST_ENTRY_ID startLiveEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_8(void);
static int asmTestSuiteCleanup_8(void);

static void ASM_TEST_8_FetchListener(ASM_COMMON_SESSION_HANDLE hSession,
							  ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus,
							  SYSTEM_STATUS nStatus,
							  ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
							  const void* pUserData);

static void ASM_TEST8_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									  const void* pUserData);

static void ASM_TEST8_LookAheadStoppedClbk(ASM_COMMON_SESSION_HANDLE hSession,
											SYSTEM_STATUS nStatus,
											const void* pUserData);

static void asmTest8_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel);


static void asmTest8_0(void);
static void asmTest8_1(void);
static void asmTest8_1a(void);
static void asmTest8_2(void);
static void asmTest8_3(void);
static void asmTest8_4(void);
static void asmTest8_4a(void);
static void asmTest8_4b(void);
static void asmTest8_4c(void);
static void asmTest8_4d(void);
static void asmTest8_4e(void);
static void asmTest8_4f(void);
static void asmTest8_1x(void);
static void asmTest8_4c1(void);
static void asmTest8_4c2(void);
static void asmTest8_4x(void);
static void asmTest8_4y(void);
static void asmTest8_5(void);
static void asmTest8_6(void);
static void asmTest8_6a(void);
static void asmTest8_7(void);
static void asmTest8_8(void);
static void asmTest8_9(void);
static void asmTest8_10(void);
static void asmTest8_11(void);
static void asmTest8_11a(void);
static void asmTest8_12(void);
static void asmTest8_13(void);
static void asmTest8_14(void);
static void asmTest8_14a(void);
static void asmTest8_15(void);
static void asmTest8_16(void);
static void asmTest8_16a(void);
static void asmTest8_16b(void);
static void asmTest8_17(void);
static void asmTest8_18(void);
static void asmTest8_19(void);
static void asmTest8_19a(void);
static void asmTest8_19b(void);
static void asmTest8_20(void);
static void asmTest8_20a(void);
static void asmTest8_21(void);
static void asmTest8_22(void);
static void asmTest8_22a(void);
static void asmTest8_23(void);
static void asmTest8_24(void);
static void asmTest8_25(void);
static void asmTest8_26(void);
static void asmTest8_27(void);
static void asmTest8_27a(void);
static void asmTest8_28(void);

static void asmTest8_60(void);
static void asmTest8_60a(void);
static void asmTest8_60b(void);
static void asmTest8_60c(void);
static void asmTest8_60d(void);
static void asmTest8_61(void);
static void asmTest8_61a(void);
static void asmTest8_61b(void);
static void asmTest8_62(void);
static void asmTest8_62a(void);
static void asmTest8_62b(void);
static void asmTest8_62c(void);
static void asmTest8_63(void);
static void asmTest8_64(void);
static void asmTest8_64a(void);
static void asmTest8_64b(void);
static void asmTest8_65(void);
static void asmTest8_66(void);
static void asmTest8_67(void);
static void asmTest8_68(void);
static void asmTest8_69(void);
static void asmTest8_70(void);
static void asmTest8_70a(void);
static void asmTest8_70b(void);
static void asmTest8_71(void);
static void asmTest8_72(void);
static void asmTest8_73(void);
static void asmTest8_74(void);
static void asmTest8_75(void);
static void asmTest8_76(void);
static void asmTest8_77(void);
static void asmTest8_78(void);
static void asmTest8_79(void);
static void asmTest8_80(void);
static void asmTest8_81(void);
static void asmTest8_82(void);
static void asmTest8_83(void);
static void asmTest8_83a(void);
static void asmTest8_83b(void);
static void asmTest8_84(void);
static void asmTest8_85(void);
static void asmTest8_86(void);
static void asmTest8_87(void);
static void asmTest8_88(void);
static void asmTest8_89(void);
static void asmTest8_90(void);
static void asmTest8_91(void);

static void asmTest8_95(void);
static void asmTest8_96(void);
static void asmTest8_97(void);
static void asmTest8_98(void);
static void asmTest8_99(void);

static void asmTest8_100(void);
static void asmTest8_101(void);
static void asmTest8_102(void);
static void asmTest8_103(void);
static void asmTest8_104(void);
static void asmTest8_105(void);
static void asmTest8_106(void);
static void asmTest8_107(void);

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_8[] = {
	{ "[8.0] Init MCM and ASM session", asmTest8_0 },

	{ "[8.1] Create record session", asmTest8_1 },
	{ "[8.2] Set RB support", asmTest8_2 },
	{ "[8.3] Add spot to record session with RASP index, offset > bof offset", asmTest8_4 },
	{ "[8.4] Add another spot with RASP index ", asmTest8_4a },
	{ "[8.5] Add third spot to record session with no RASP index ", asmTest8_4b },
	{ "[8.6] Create RB playback session", asmTest8_3 },
	{ "[8.7] Check RB playback has three entries, main + two SAs and another SA with estimated offset", asmTest8_5 },
	{ "[8.8] Send RASP index for the third SA spot ", asmTest8_6 },
	{ "[8.9] Check the third SA has now the countdown offset ", asmTest8_7 },
	{ "[8.10] Destroy RB session", asmTest8_97 },
	{ "[8.11] Destroy RB playback ", asmTest8_98 },

	/* RB playback inherits only first SA with offset  */
	{ "[8.12] Create live session", asmTest8_8 },
	{ "[8.13] Create shared record session ", asmTest8_1a },
	{ "[8.14] Add spot at bof offset ", asmTest8_10 },
	{ "[8.14a] Destroy RB session", asmTest8_97 },
	{ "[8.14b] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.14c] free first entry, live has S1-M in playlist (with s1 offset)", asmTest8_20a },
	{ "[8.14d] Create shared record session ", asmTest8_1a },
	{ "[8.15] Set RB support", asmTest8_2 },
	{ "[8.16] Destroy live session", asmTest8_9 },
	{ "[8.17] Create RB playback session", asmTest8_3 },
	{ "[8.18] Check RB playback has M-S1 starting at bof offset", asmTest8_11 },
	{ "[8.19] Create another spot without index ", asmTest8_12 },
	{ "[8.20] Check RB playback has new entry with estimated offset", asmTest8_11a },
	{ "[8.21] Send index, transition received for the new entry ", asmTest8_13 },
	{ "[8.22] Destroy RB session", asmTest8_97 },
	{ "[8.23] Destroy RB playback ", asmTest8_98 },

	/* RB playback inherits borderless main, latestKnownPosition is updated upon fetchByPosition */
	{ "[8.24] Create live session", asmTest8_8 },
	{ "[8.25] Create shared record session ", asmTest8_1 },
	{ "[8.26] Create RB playback session", asmTest8_3 },
	{ "[8.27] Destroy live session", asmTest8_9 },
	{ "[8.28] Check RB playback has only M1 starting at bof offset", asmTest8_14 },
	{ "[8.29] Fetch at position > eof offset, LastKnownStreamPosition is updated and M1 returned ", asmTest8_15 },
	{ "[8.30] Add S1 spot with out-in index ", asmTest8_4c},
	{ "[8.31] Check RB playback has now three entries M1-S1-M2", asmTest8_16 },
	{ "[8.32] Add S2 spot without index ", asmTest8_4b },
	{ "[8.33] out index received for S2, M2-S2 transition notified", asmTest8_17 },
	{ "[8.34] Destroy RB session", asmTest8_97 },
	{ "[8.35] Destroy RB playback ", asmTest8_98 },

	/* RB playback as above but simulate MSM sending position just after OUT spot receievd and RBPlayback being created before In spot received */
    /* Need 2 back to back spots - use 201 and 202 */
    
	{ "[8.35.1] Create live session", asmTest8_8 },
	{ "[8.35.2] Create shared record session ", asmTest8_1x },
	{ "[8.35.3] Add S1 spot with out index only ", asmTest8_4c1}, 
    { "[8.35.4] Add S2 spot with out index only ", asmTest8_4c2 }, /* NOTE - The Index out of this SA will also be the Index In of the previous SA */
    { "[8.35.5] Mark spot before last main as skipped ", asmTest8_4y },
	{ "[8.35.6] Create RB playback session", asmTest8_3 },
	{ "[8.35.7] Destroy live session", asmTest8_9 },
    { "[8.35.8] Get the playlist entry at the position following the last SA", asmTest8_4x }, /* This should be the last incomplete main */
	{ "[8.35.9] Destroy RB session", asmTest8_97 },
	{ "[8.35.10] Destroy RB playback ", asmTest8_98 },

	/* RB playback inherits only first main without offset  */
	{ "[8.36] Create live session", asmTest8_8 },
	{ "[8.37] Send spot (no RASP index)", asmTest8_4d },
	{ "[8.38] Check live has M-S1-M in playlist", asmTest8_60 },
	{ "[8.39] Create record session", asmTest8_1 },
	{ "[8.40] Check record has M-S1-M in playlist", asmTest8_61a },
	{ "[8.41] Set RB support", asmTest8_2 },
	{ "[8.41] Destroy live session", asmTest8_9 },
	{ "[8.42] Create RB playback session", asmTest8_3 },
	{ "[8.43] Check RB playback has only main entry, starting at bof offset", asmTest8_14a },
	{ "[8.44] send out-in index for S1, RB playback has M-S1-M ", asmTest8_19a },
	{ "[8.46] Destroy RB session", asmTest8_97 },
	{ "[8.47] Destroy RB playback ", asmTest8_98 },

	/* Record begins in middle of substitution - ensure stream point index is set upon transition to next item */
	{ "[8.47.1] Create live session", asmTest8_8 },
	{ "[8.47.2] Send spot with duration 30 seconds (no RASP index is sent)", asmTest8_4d },
	{ "[8.47.3] Check live has M-S1-M in playlist", asmTest8_60 },
	{ "[8.47.4] Create shared record session ", asmTest8_1 },
	{ "[8.47.5] Check record has M-S1-M in playlist", asmTest8_61a },
	{ "[8.47.6] Set RB support", asmTest8_2 },
	{ "[8.47.7] Destroy live session", asmTest8_9 },
	{ "[8.47.8] Wait for splice in event (30 seconds) and send rasp ", asmTest8_6a },
	{ "[8.47.9] Create RB playback session", asmTest8_3 },
	{ "[8.47.10] Check RB playback has now three entries M1-S1-M2", asmTest8_16a },
	{ "[8.47.11] Destroy RB session", asmTest8_97 },
	{ "[8.47.12] Destroy RB playback ", asmTest8_98 },

	/* WP418 - pause in a middle of substitution, then jump to live in substitution */
	{ "[8.47.13] Create live session", asmTest8_8 },
	{ "[8.47.14] Add spot for live session ", asmTest8_4e },
	{ "[8.47.15] Create shared record session ", asmTest8_1 },
	{ "[8.47.16] Set RB support", asmTest8_2 },
	{ "[8.47.17] Free the first main entry and check live session has S1,M2 entries ", asmTest8_20 },
	{ "[8.47.18] call SynchronizeLivePosition - position is inside S1 ", asmTest8_83a },
	{ "[8.47.19] Destroy live session ", asmTest8_9 },
	{ "[8.47.20] Create RB playback session", asmTest8_3 },
	{ "[8.47.21] Check RB playback entries are M1-S1 and that negative offset was set", asmTest8_16b },
	{ "[8.47.22] Call ASM_PLAYLIST_SetLastViewedOffset() for the substitution", asmTest8_84 },
	{ "[8.47.23] Destroy RB playback ", asmTest8_98 },
	{ "[8.47.24] Create live session again", asmTest8_8 },
	{ "[8.47.25] Call ASM_PLAYLIST_GetLastViewedOffset() and confirmed recevied params", asmTest8_85 },
	{ "[8.47.26] Destroy live session ", asmTest8_9 },
	{ "[8.47.27] Destroy RB session", asmTest8_97 },

	/* WP418 - similar to previous test but testing the race condition where VRM doesn't free the first main entry */
	{ "[8.47.28] Create live session", asmTest8_8 },
	{ "[8.47.29] Add spot for live session ", asmTest8_4d },
	{ "[8.47.30] Create shared record session ", asmTest8_1 },
	{ "[8.47.31] Set RB support", asmTest8_2 },
	{ "[8.47.32] Check record session has M1,S1,M2 entries ", asmTest8_18 },
	{ "[8.47.33] call SynchronizeLivePosition - position is inside S1 ", asmTest8_83 },
	{ "[8.47.34] Destroy live session ", asmTest8_9 },
	{ "[8.47.35] Create RB playback session", asmTest8_3 },
	{ "[8.47.36] Check RB playback entries are M1-S1 and that negative offset was set", asmTest8_16b },
	{ "[8.47.37] Destroy RB playback ", asmTest8_98 },
	{ "[8.47.38] Destroy RB session", asmTest8_97 },


	/* WP418 - test RB Play playlist stops growing after split */
	{ "[8.47.39] Create live session", asmTest8_8 },
	{ "[8.47.40] Create shared record session ", asmTest8_1 },
	{ "[8.47.41] Set RB support", asmTest8_2 },
	{ "[8.47.42] Create RB playback session", asmTest8_3 },
	{ "[8.47.43] Destroy live session ", asmTest8_9 },
	{ "[8.47.44] Add S1 spot with out-in index", asmTest8_4c },
	{ "[8.47.45] Check record has M-S1-M in playlist", asmTest8_61a },
	{ "[8.47.46] Check RB playback has three entries M1-S1-M2", asmTest8_16 },
	{ "[8.47.47] Call ASM_SESSION_DisconnectSourceSession()", asmTest8_86 },
	{ "[8.47.48] Add S2 spot with out-in index", asmTest8_4f },
	{ "[8.47.49] Check RB playback still has (only) three entries M1-S1-M2", asmTest8_16 },
	{ "[8.47.50] Check Record has four entries M1-S1-M2-S2-M3", asmTest8_16 },
	{ "[8.47.51] Destroy RB session", asmTest8_97 },
	{ "[8.47.52] Destroy RB playback ", asmTest8_98 },

	/* Wp418: Live pause while watching substitution, where VRM resumes the playback job and then calls SynchronizeLivePosition() */
    { "[8.47.53] Create live session", asmTest8_8 },
    { "[8.47.54] Add spot for live session ", asmTest8_4e },
	{ "[8.47.55] Free the first main entry and check live session has S1,M2 entries ", asmTest8_20 },
	{ "[8.47.56] Create shared record session ", asmTest8_1 },
	{ "[8.47.57] Set RB support", asmTest8_2 },
	{ "[8.47.59] Create RB playback session - this calls Resume() on the playback", asmTest8_3 },
	{ "[8.47.60] call SynchronizeLivePosition - position is inside S1 ", asmTest8_83a },
	{ "[8.47.61] Destroy live session ", asmTest8_9 },
	{ "[8.47.62] Check RB playback entries are M1-S1 and that negative offset was set", asmTest8_16b },
	{ "[8.47.63] Destroy RB playback ", asmTest8_98 },
	{ "[8.47.64] Destroy RB session", asmTest8_97 },

	/* WP418 - Live pause while watching substitution, where VRM resumes the playback job and then calls SynchronizeLivePosition() but without freeing the main entry*/
	/* note: right now, this test is commented out. The agreement with VRM is that it does free the main entry when there is a splice event.
	 *
	 * The question is whether the scenario in the test can take place in case of a race condition (VRM has not yet call free when a live pause scenraio is on going)
	 */
	/*
	{ "[8.47.65] Create live session", asmTest8_8 },
	{ "[8.47.66] Add spot for live session ", asmTest8_4d },
	{ "[8.47.67] Create shared record session ", asmTest8_1 },
	{ "[8.47.68] Set RB support", asmTest8_2 },
	{ "[8.47.69] Check record session has M1,S1,M2 entries ", asmTest8_18 },
	{ "[8.47.70] Create RB playback session", asmTest8_3 },
	{ "[8.47.71] call SynchronizeLivePosition - position is inside S1 ", asmTest8_83 },
	{ "[8.47.72] Destroy live session ", asmTest8_9 },
	{ "[8.47.73] Check RB playback entries are M1-S1 and that negative offset was set", asmTest8_16b },
    { "[8.47.74] Destroy RB playback ", asmTest8_98 },
	{ "[8.47.75] Destroy RB session", asmTest8_97 },
	*/

	/* WP418 - pause in a middle of substitution, error cases (branch coverage) */
	{ "[8.47.80] Create live session", asmTest8_8 },
	{ "[8.47.81] Add spot for live session ", asmTest8_4e },
	{ "[8.47.82] Free the first main entry and check live session has S1,M2 entries ", asmTest8_20 },
	{ "[8.47.83] Create shared record session ", asmTest8_1 },
	{ "[8.47.84] Set RB support", asmTest8_2 },
	{ "[8.47.85] Create RB playback session", asmTest8_3 },
	{ "[8.47.86] Error cases of SynchronizeLivePosition and SetLastSubstitutionStopOffset ", asmTest8_83b },
	{ "[8.47.87] Destroy live session ", asmTest8_9 },
	{ "[8.47.89] Destroy RB playback ", asmTest8_98 },
	{ "[8.47.90] Destroy RB session", asmTest8_97 },

	/* RB playback inherits only first SA without offset  */
	{ "[8.48] Create live session", asmTest8_8 },
	{ "[8.49] Send spot (no RASP index)", asmTest8_4d },
	{ "[8.50] Check live has M-S1-M in playlist", asmTest8_60 },
	{ "[8.51] free first entry, live has S1-M in playlist", asmTest8_20 },
	{ "[8.52] Create record session", asmTest8_1 },
	{ "[8.53] Check record has S1-M in playlist", asmTest8_21 },
	{ "[8.54] Set RB support", asmTest8_2 },
	{ "[8.55] Destroy live session", asmTest8_9 },
	{ "[8.56] Create RB playback session", asmTest8_3 },
	{ "[8.57] Check RB playback has M-S1 in playlist ", asmTest8_22 },
	{ "[8.58] send in-out index of S1, RB playback has M-S1-M", asmTest8_23 },
	{ "[8.59] Destroy RB session", asmTest8_97 },
	{ "[8.59.0] Destroy RB playback ", asmTest8_98 },

	/* RB playback inherits b2b SA  - spots created on live without record */
	{ "[8.59.1] Create live session", asmTest8_8 },
	{ "[8.59.2] Send S1 without RASP index", asmTest8_4d },
	{ "[8.59.3] Send S2 without RASP index", asmTest8_12 },
	{ "[8.59.4] Check live has M-S1-S2-M in playlist", asmTest8_24 },
	{ "[8.59.5] free first entry, live has S1-S2-M in playlist", asmTest8_25 },
	{ "[8.59.6] Create record session", asmTest8_1 },
	{ "[8.59.7] Check record has S1-S2-M in playlist", asmTest8_26 },
	{ "[8.59.8] Set RB support", asmTest8_2 },
	{ "[8.59.9] Destroy live session", asmTest8_9 },
	{ "[8.59.10] Create RB playback session", asmTest8_3 },
	{ "[8.59.11] Check RB playback has M-S1 in playlist ", asmTest8_27 },
	{ "[8.59.12] send out-in index of S2, RB playback has now M-S1-S2-M in playlist ", asmTest8_28 },
	{ "[8.59.13] Destroy RB session", asmTest8_97 },
	{ "[8.59.14] Destroy RB playback ", asmTest8_98 },

	/* RB playback inherits b2b SA  - spots created on live with record */
	{ "[8.59.15] Create live session", asmTest8_8 },
	{ "[8.59.16] Create record session", asmTest8_1 },
	{ "[8.59.17] Set RB support", asmTest8_2 },
	{ "[8.59.18] Send S1 without RASP index", asmTest8_4d },
	{ "[8.59.19] Send S2 without RASP index", asmTest8_12 },
	{ "[8.59.20] Check live has M-S1-S2-M in playlist", asmTest8_24 },
	{ "[8.59.23] Destroy live session", asmTest8_9 },
	{ "[8.59.24] Create RB playback session", asmTest8_3 },
	{ "[8.59.25] Check RB playback has M-S1-S2 in playlist with estimated offset ", asmTest8_27a },
	{ "[8.59.26] send out-in index of S1 and S2, RB playback has now M-S1-S2-M with real offsets ", asmTest8_28 },
	{ "[8.59.27] Destroy RB session", asmTest8_97 },
	{ "[8.59.28] Destroy RB playback ", asmTest8_98 },

	/* Tests on clear record playlist when RB is off/ shared viewing session is destroyed */
	{ "[8.60] Create live session", asmTest8_8 },
	{ "[8.61] Create shared record session (no RB set)", asmTest8_1 },
	{ "[8.62] Add spot(with RASP)", asmTest8_4a/*asmTest8_10*/ },
	{ "[8.63] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.64] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.64.5] Test ASM_PLAYLIST_FreeUntilEntry()",asmTest8_87},
	{ "[8.65] Destroy live session", asmTest8_9 },
	{ "[8.66] Check that playlist is empty for record session", asmTest8_62 },
	{ "[8.67] Destroy record session", asmTest8_97 },

	{ "[8.68] Create live session", asmTest8_8 },
	{ "[8.69] Create shared record session ", asmTest8_1 },
	{ "[8.70] Set RB support", asmTest8_2 },
	{ "[8.71] Add spot (with RASP)", asmTest8_4a },
	{ "[8.72] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.73] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.74] Destroy live session", asmTest8_9 },
	{ "[8.75] Check record still has M-S-M in playlist", asmTest8_61a },
	{ "[8.76] Remove RB support", asmTest8_63 },
	{ "[8.77] Check that playlist is empty for record session", asmTest8_62 },
	{ "[8.78] Destroy record session", asmTest8_97 },

	{ "[8.79] Create live session", asmTest8_8 },
	{ "[8.80] Create shared record session (no RB set)", asmTest8_1 },
	{ "[8.81] Add spot at bof offset (with RASP)", asmTest8_10 },
	{ "[8.82] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.83] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.84] Destroy live session", asmTest8_9 },
	{ "[8.85] Check that playlist is empty for record session", asmTest8_62 },
	{ "[8.86] Create live session", asmTest8_8 },
	{ "[8.87] Add spot 2 (with RASP)", asmTest8_4a },
	{ "[8.88] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.89] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.90] Destroy live session", asmTest8_9 },
	{ "[8.91] Check that playlist is empty for record session", asmTest8_62 },
	{ "[8.92] Destroy record session", asmTest8_97 },

	/* RB-on */
	{ "[8.93] Create live session", asmTest8_8 },
	{ "[8.94] Create shared record session", asmTest8_1 },
	{ "[8.95] Set RB support", asmTest8_2 },
	{ "[8.96] Add spot at bof offset (with RASP)", asmTest8_10 },
	{ "[8.97] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.98] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.99] Destroy live session", asmTest8_9 },
	{ "[8.100] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.101] Create live session", asmTest8_8 },
	{ "[8.102] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.103] Destroy live session", asmTest8_9 },
	{ "[8.104] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.105] Destroy record session", asmTest8_97 },

	{ "[8.106] Create record session", asmTest8_1 },
	{ "[8.107] Set RB support", asmTest8_2 },
	{ "[8.108] Set RB support", asmTest8_2 }, /* try to set RB support twice */
	{ "[8.109] Add spot at bof offset (with RASP)", asmTest8_10 },
	{ "[8.110] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.111] Remove RB support", asmTest8_63 },
	{ "[8.112] Check that playlist is empty for record session", asmTest8_62 },
	{ "[8.113] Remove RB support", asmTest8_63 }, /* try to remove RB support twice */
	{ "[8.114] Destroy record session", asmTest8_97 },

	/* Tests on trim */

	/* Trim empty playlist */
	{ "[8.115] Create record session", asmTest8_1 },
	{ "[8.116] Try to trim empty record playlist (illegal)", asmTest8_65},
	{ "[8.117] Set RB support", asmTest8_2 },
	{ "[8.118] Check that record  playlist has --M-- (no boundaries) in playlist", asmTest8_62a },
	{ "[8.119] Trim record playlist from offset to offset", asmTest8_64},
	{ "[8.120] Check that record  playlist has --M-- (no boundaries) in playlist", asmTest8_62a },
	{ "[8.121] Trim record playlist from BOL to the EOL (illegal)", asmTest8_66},
	{ "[8.122] Trim record playlist from BOL to some offset", asmTest8_64a},
	{ "[8.123] Check that record  playlist has --M-- (no boundaries) in playlist", asmTest8_62a },
	{ "[8.124] Trim record playlist from some offset to the EOL", asmTest8_64b},
	{ "[8.125] Check that record  playlist has --M-- (no boundaries) in playlist", asmTest8_62a },
	{ "[8.126] Destroy RB session", asmTest8_97 },

 	/* ---M1--|S1|----M2-- */
 	{ "[8.127] Create record session", asmTest8_1 },
 	{ "[8.128] Set RB support", asmTest8_2 },
 	{ "[8.129] Send spot with start offset (0,30000)", asmTest8_4c },
 	{ "[8.130] Check there is M-S-M in the playlist of record", asmTest8_61a },
 	/* trim with illegal parametrs: */
 	{ "[8.131] Trim with illegal hSession", asmTest8_68 },
 	{ "[8.132] Trim with end offset less than start offset (illegal)", asmTest8_69 },
 	{ "[8.133] Trim with start_offset inside M1, end_offset inside S1 (illegal)", asmTest8_70 },
	{ "[8.134] Trim with start_offset inside S1, end_offset inside S1 (illegal)", asmTest8_70a },
	{ "[8.135] Trim with start_offset inside S1, end_offset in M2 (illegal)", asmTest8_70b },
	{ "[8.136] Destroy RB session", asmTest8_97 },

	/* ---M1--|S1|----M2-- */
	{ "[8.137] Create record session", asmTest8_1 },
	{ "[8.138] Set RB support", asmTest8_2 },
	{ "[8.139] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.140] Check there is M-S-M in the playlist of record", asmTest8_61a },
 	/* legal trim */
	// middle of M1 until EOL
	{ "[8.141] Trim with start range inside M1 offset until EOL", asmTest8_64b },
	{ "[8.142] Check that record  playlist has --M1--| (no start boundary) in playlist", asmTest8_62c },
	{ "[8.143] Destroy RB session", asmTest8_97 },

	// S1 start to EOL
	/* ---M1--|S1|----M2-- */
	{ "[8.144] Create record session", asmTest8_1 },
	{ "[8.145] Set RB support", asmTest8_2 },
	{ "[8.146] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.147] Check there is M-S-M in the playlist of record", asmTest8_61a },
	{ "[8.148] Trim with start range=S1 start offset until EOL", asmTest8_73 },
	{ "[8.149] Check that record  playlist has --M1--| (no start boundary) in playlist", asmTest8_62c},
	{ "[8.150] Destroy RB session", asmTest8_97 },

	// S1 end to EOL
	/* ---M1--|S1|----M2-- */
	{ "[8.151] Create record session", asmTest8_1 },
	{ "[8.152] Set RB support", asmTest8_2 },
	{ "[8.153] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.154] Check there is M-S-M in the playlist of record", asmTest8_61a },
	{ "[8.155] Trim with start range=S1 end offset until EOL", asmTest8_74 },
	{ "[8.156] Check that record  playlist has --M1|--S1--|", asmTest8_75 },
	{ "[8.157] Destroy RB session", asmTest8_97 },

	// M2 to EOL
	/* ---M1--|S1|----M2-- */
	{ "[8.158] Create record session", asmTest8_1 },
	{ "[8.159] Set RB support", asmTest8_2 },
	{ "[8.160] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.161] Check there is M-S-M in the playlist of record", asmTest8_61a },
	{ "[8.162] Trim with start range inside M2 until EOL", asmTest8_67 },
	{ "[8.163] Check there is M-S-M in the playlist of record", asmTest8_61a },
	{ "[8.164] Destroy RB session", asmTest8_97 },

	/* ---M1--|S1|----M2-- */
	{ "[8.165] Create record session", asmTest8_1 },
	{ "[8.166] Set RB support", asmTest8_2 },
	{ "[8.167] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.168] Check there is M-S-M in the playlist of record", asmTest8_61a },
	// BOL to middle M1
  	{ "[8.169] Trim record from BOL until middle of M1", asmTest8_64a },
	{ "[8.170] Check there is M-S-M in the playlist of record", asmTest8_61a },
	// range inside M1
	{ "[8.171] Trim record in range inside M1", asmTest8_76 },
	{ "[8.172] Check there is M-S-M in the playlist of record", asmTest8_61a },
	// BOL to S1 start
	{ "[8.173] Trim record from BOL to S1 start", asmTest8_71 },
	{ "[8.174] Check there is S-M in the playlist of record", asmTest8_61 },
	// BOL to middle M2
	{ "[8.175] Trim record from BOL to the middle of M2", asmTest8_77 },
	{ "[8.176] Check that record  playlist has |--M2-- (no end point) in playlist", asmTest8_62b },
	{ "[8.177] Destroy RB session", asmTest8_97 },

	/* ---M1--|S1|----M2-- */
	{ "[8.178] Create record session", asmTest8_1 },
	{ "[8.179] Set RB support", asmTest8_2 },
	{ "[8.180] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.181] Check there is M-S-M in the playlist of record", asmTest8_61a },
	// BOL to S1 end
	{ "[8.182] Trim record from BOL to S1 end", asmTest8_78 },
	{ "[8.183] Check that record  playlist has |--M2-- (no end point) in playlist", asmTest8_62b },
	{ "[8.184] Destroy RB session", asmTest8_97 },

	/* ---M1--|S1|----M2-- */
	{ "[8.185] Create record session", asmTest8_1 },
	{ "[8.186] Set RB support", asmTest8_2 },
	{ "[8.187] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.188] Check there is M-S-M in the playlist of record", asmTest8_61a },
	// BOL to middle M2
	{ "[8.189] Trim record from BOL to middle of M2", asmTest8_79 },
	{ "[8.190] Check that record  playlist has |--M2-- (no end point) in playlist", asmTest8_62b },
	{ "[8.191] Destroy RB session", asmTest8_97 },

	// ---M1--|S1|S2|----M2--
	// trim all
	{ "[8.192] Create record session", asmTest8_1 },
	{ "[8.193] Set RB support", asmTest8_2 },
	{ "[8.194] Add S1", asmTest8_4 },
	{ "[8.195] Add S2 (no last index)", asmTest8_4a },
	{ "[8.195a] Send S2 in index", asmTest8_6 },
	{ "[8.196] Check record playlist has --M1--|S1|S2|--M2-- ", asmTest8_80 },
	{ "[8.197] Trim record playlist from some offset to the EOL", asmTest8_64b},
	{ "[8.198] Check that record  playlist has --M1--| (no start boundary) in playlist", asmTest8_62c },
	{ "[8.199] Destroy RB session", asmTest8_97 },

	// ---M1--|S1|S2|----M2--
	// trim until end of S1
	{ "[8.200] Create record session", asmTest8_1 },
	{ "[8.201] Set RB support", asmTest8_2 },
	{ "[8.202] Add S1", asmTest8_4 },
	{ "[8.203] Add S2 (no last index)", asmTest8_4a },
	{ "[8.203a] Send S2 in index", asmTest8_6 },
	{ "[8.204] Check record playlist has --M1--|S1|S2|--M2-- ", asmTest8_80 },
	{ "[8.205] Trim record from BOL to S1 end", asmTest8_78 },
	{ "[8.206] Check that record  playlist has |S2|-M-", asmTest8_81 },
	{ "[8.207] Destroy RB session", asmTest8_97 },

	// create record, shared RB-playback
	{ "[8.208] Create record session", asmTest8_1 },
	{ "[8.209] Create RB playback session", asmTest8_3 },
	{ "[8.210] Send spot with start offset (0,30000)", asmTest8_4c },
	{ "[8.211] Check there is M-S-M in the playlist of record", asmTest8_61a },
	{ "[8.212] Check there is M-S-M in the playlist of RB-playback", asmTest8_16 },
	{ "[8.213] Trim record from BOL to S1 start", asmTest8_71 },
	{ "[8.215] Check there is S-M in the playlist of record", asmTest8_61 },
	{ "[8.216] Check there is M-S-M in the playlist of RB-playback", asmTest8_16 },
	{ "[8.217] Trim RB-playback from 500 to EOL", asmTest8_82 },
	{ "[8.219] Check there is |--M--| in playlist of RB-playback", asmTest8_14a },
	{ "[8.220] Check there is S-M in the playlist of record", asmTest8_61 },
	{ "[8.221] Trim record 500 to EOL", asmTest8_64b },
	{ "[8.222] Destroy RB session", asmTest8_97 },
	{ "[8.223] Destroy RB playback ", asmTest8_98 },

	/* disable in the middle of spot */
	{ "[8.224] Create record session", asmTest8_1 },
	{ "[8.225] Set RB support", asmTest8_2 },
	{ "[8.226] Create RB playback session", asmTest8_3 },
	{ "[8.227] Send spot out point (with RASP)", asmTest8_4 },
	{ "[8.228] Disable dynamic", asmTest8_96 },
	{ "[8.229] Check RB playback has M-S in playlist", asmTest8_22a},
	{ "[8.230] Check record has M-S1-M in playlist", asmTest8_61a },
	{ "[8.231] Wait for splice in event (30 seconds) and send rasp ", asmTest8_6a },
	{ "[8.232] Check RB playback has M-S-M in playlist", asmTest8_16},
	{ "[8.233] Check record has M-S-M in playlist", asmTest8_61a },
	{ "[8.234] Enable dynamic", asmTest8_95 },
	{ "[8.235] Destroy record session", asmTest8_97 },
	{ "[8.236] Destroy RB playback session", asmTest8_98 },

	/* live enable_strategy=true */
	{ "[8.237] Create live session", asmTest8_8 },
	{ "[8.238] Disable dynamic", asmTest8_96 },
	{ "[8.239] Add spot at bof offset ", asmTest8_10 },
	{ "[8.240] Check live has only M in playlist", asmTest8_60b },
	{ "[8.241] Enable dynamic", asmTest8_95 },
	{ "[8.242] Create another spot without index ", asmTest8_12 },
	{ "[8.243] Check live has M-S1-M in playlist", asmTest8_60 },
	{ "[8.244] Destroy live session", asmTest8_9 },

	/* RB playback with "too close" spot  */
	{ "[8.260] Create live session", asmTest8_8 },
	{ "[8.261] Create shared record session ", asmTest8_1a },
	{ "[8.262] Set RB support", asmTest8_2 },
	{ "[8.263] Send splice 1 (R1, S1, IO1)", asmTest8_88 },
	{ "[8.264] Check live has M-S1-M in playlist, but start entry is S1", asmTest8_60a },
	{ "[8.265] Check record has M-S1-M in playlist", asmTest8_61a },
	{ "[8.266] Send too close splice 2 and splice 1 index in (R2, S2, II1, IO2)", asmTest8_89 },
	{ "[8.267] Check live has M-S1-M in playlist, but start entry is M", asmTest8_60c },
	{ "[8.268] Check record has M-S1-M in playlist", asmTest8_61a },
	{ "[8.269] Send S2 index in (II2)", asmTest8_90 },
	{ "[8.270] Check live has M-S1-M in playlist, but start entry is M", asmTest8_60c },
	{ "[8.271] Check record has M-S1-M in playlist", asmTest8_61a },
	{ "[8.272] Send splice 3 (R3, S3, IO3)", asmTest8_91 },
	{ "[8.273] Check live has M-S1-M-S3-M in playlist, but start entry is S3", asmTest8_60d },
	{ "[8.274] Check record has M-S1-M-S3-M in playlist, but start entry is S3", asmTest8_61b },
	{ "[8.275] Destroy RB session", asmTest8_97 },
	{ "[8.276] Destroy live session", asmTest8_9 },

	/* live enable_strategy=false */
	{ "[8.245] Terminate MCM and ASM session", asmTest8_99 },
	{ "[8.246] Shutdown", asmTest8_102 },
	{ "[8.247] Change config file to enable strategy=0", asmTest8_100 },
	{ "[8.248] init - prepare - run", asmTest8_103 },
	{ "[8.249] Init MCM and ASM session", asmTest8_0 },
	{ "[8.250] Create live session", asmTest8_8 },
	{ "[8.251] Disable dynamic", asmTest8_96 },
	{ "[8.252] Add spot at bof offset ", asmTest8_10 },
	{ "[8.253] Check live has only M in playlist", asmTest8_60b },
	{ "[8.254] Enable dynamic", asmTest8_95 },
	{ "[8.255] Create another spot without index ", asmTest8_12 },
	{ "[8.253] Check live has only M in playlist", asmTest8_60b },
	{ "[8.257] Destroy live session", asmTest8_9 },
	{ "[8.245] Terminate MCM and ASM session", asmTest8_99 },
	{ "[8.246] Shutdown", asmTest8_102 },
	{ "[8.247]  Restore config file", asmTest8_101 },
	{ "[8.248] init - prepare - run", asmTest8_103 },
	{ "[8.249] Init MCM and ASM session", asmTest8_0 },

	{ "[8.250] Terminate MCM and ASM session", asmTest8_99 },

    /* Enable recording adsmart cues =true */
    { "[8.251] Shutdown", asmTest8_102 },
    { "[8.252] Change config file to enable strategy=0", asmTest8_104},
    { "[8.253] init - prepare - run", asmTest8_103 },
    { "[8.254] Init MCM and ASM session", asmTest8_0 },
    { "[8.255] Create live session", asmTest8_8 },
    { "[8.256] Disable dynamic", asmTest8_96 },
    { "[8.257] Add spot at bof offset ", asmTest8_10 },
    { "[8.258] Check live has M-S1-M in playlist", asmTest8_60 },
    { "[8.259] Enable dynamic", asmTest8_95 },
    { "[8.260] Add another spot with RASP index ", asmTest8_4a },
    { "[8.261] Check live has M-S1-S2-M in playlist", asmTest8_106 },
    { "[8.262] Destroy live session", asmTest8_9 },
    // create record, shared RB-playback
    { "[8.263] Create record session", asmTest8_1 },
    { "[8.264] Create RB playback session", asmTest8_3 },
    { "[8.265] Disable dynamic", asmTest8_96 },
    { "[8.266] Send spot with start offset (0,30000)", asmTest8_4c },
    { "[8.267] Check there is M-S-M in the playlist of record", asmTest8_61a },
    { "[8.268] Check there is M-S-M in the playlist of RB-playback", asmTest8_16 },
    { "[8.269] Enable dynamic", asmTest8_95 },
    { "[8.270] Add another spot with RASP index ", asmTest8_4a },
    { "[8.271] Check record has M-S1-S2-M in playlist", asmTest8_107 },
    { "[8.272] Destroy RB session", asmTest8_97 },
    { "[8.273] Destroy RB playback ", asmTest8_98 },
    { "[8.274] Terminate MCM and ASM session", asmTest8_99 },
    { "[8.275] Shutdown", asmTest8_102 },
    { "[8.276]  Restore config file", asmTest8_105},
    { "[8.277] init - prepare - run", asmTest8_103 },
    { "[8.278] Init MCM and ASM session", asmTest8_0 },
    { "[8.279] Terminate MCM and ASM session", asmTest8_99 }
};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/

static void asmTest8_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_0");

	ASM_TEST_LOG_FN_ENTRY();

	InitAndRegisterMCM();
	InitASMSession();
	ASM_PLAYLIST_Init();
	return;
}
/*===========================================================================*/
static void asmTest8_1(void)
{
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_1");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_1*****************");
	printf("*********************************************************");


	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	nPositionOffset = i32_to_xint64_t(0, 30000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);


	printf("*********************************************************");
	printf("****************Ending test asmTest8_1*******************");
	printf("*********************************************************");

	return;
}

static void asmTest8_1x(void)
{
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_1x");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_1x*****************");
	printf("*********************************************************");


	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	nPositionOffset = i32_to_xint64_t(0, 210000);
    
    AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);


	printf("*********************************************************");
	printf("****************Ending test asmTest8_1x*******************");
	printf("*********************************************************");

	return;
}

/*===========================================================================*/
static void asmTest8_1a(void)
{
	xint64_t nBofOffset = i64zero;
	xint64_t nEofOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_1a");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_1a*****************");
	printf("*********************************************************");


	CreateAndRunRecord1();
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	nBofOffset = i32_to_xint64_t(0, 30000);
	nEofOffset = i32_to_xint64_t(0, 120000);
	AsmMsmMfsStubsSetVfileData(nBofOffset, nEofOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);


	printf("*********************************************************");
	printf("****************Ending test asmTest8_1a*******************");
	printf("*********************************************************");

	return;
}

/*===========================================================================*/
static void asmTest8_2(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_2");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_SetRBSupport(GetRecord1SessionHandle(), true));
	return;
}
/*===========================================================================*/
static void asmTest8_63(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_63");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_SetRBSupport(GetRecord1SessionHandle(), false));
	return;
}
/*===========================================================================*/
static void asmTest8_3(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_3");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_3*****************");
	printf("*********************************************************");

	CreateRbPlayback1();
	ASM_CHECK_TRUE(GetRbPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	printf("*********************************************************");
	printf("****************Ending test asmTest8_3*******************");
	printf("*********************************************************");

	return;
}

/*===========================================================================*/
static void asmTest8_95(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest8_95");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 1U;

	ASM_VGV_STUBS_NotifySubscriberConfigUpdate();

	ASM_TEST_Time_DelayMilli(200U);

}

/*===========================================================================*/
static void asmTest8_96(void)
{
	ASM_TEST_STUBS_VGV_TEST_PARAMS* params = NULL;
	DIAG_DECLARE_FUNCTION("asmTest8_96");

	ASM_TEST_LOG_FN_ENTRY();

	params = ASM_VGV_STUBS_GetFuncParams();

	params->SubscriberConfig_RegionBit = 0U;

	ASM_VGV_STUBS_NotifySubscriberConfigUpdate();

	ASM_TEST_Time_DelayMilli(200U);

}

/*===========================================================================*/
static void asmTest8_97(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_97");

	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_97****************");
	printf("*********************************************************");

	AsmMsmStubsResetRecordPosition();
	StopAndDestroyRecord1();
	ASM_TEST_Time_DelayMilli(400U);

	printf("*********************************************************");
	printf("****************Ending test asmTest8_97******************");
	printf("*********************************************************");

	return;
}

/*===========================================================================*/
static void asmTest8_98(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_98");

	ASM_TEST_LOG_FN_ENTRY();

	StopAndDestroyRbPlayback1();

	ASM_TEST_Time_DelayMilli(400U);

	printf("*********************************************************");
	printf("****************Ending test asmTest8_98******************");
	printf("*********************************************************");

	return;
}

/*===========================================================================*/
static void asmTest8_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_99");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_PLAYLIST_Terminate();
	UnregisterAndTermMCM();
	TermASMSession();
	return;
}

/*===========================================================================*/
static void asmTest8_4(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_4");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetAndKeepRecordPosition(22000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);
}

/*===========================================================================*/
static void asmTest8_4a(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_4a");
	ASM_TEST_LOG_FN_ENTRY();


	ASM_TEST_Time_Delay(20U);

	/* spot 2 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetAndKeepRecordPosition(52000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index in_out (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

}


/*===========================================================================*/
static void asmTest8_4b(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_4b");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_4b****************");
	printf("*********************************************************");

	ASM_TEST_Time_Delay(22U);
	
	/* spot 3 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(202U));

	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetAndKeepRecordPosition(82000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(202U));
	ASM_TEST_Time_DelayMilli(400U);

	printf("*********************************************************");
	printf("****************Ending test asmTest8_4b******************");
	printf("*********************************************************");

	return;
}


static void asmTest8_4x(void)
{
    xint64_t							nPositionOffset = 120000;
    ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
    ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
    SYSTEM_STATUS stat = ASM_COMMON_PLAYLIST_STATUS_OK;

	DIAG_DECLARE_FUNCTION("asmTest8_4x");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_4x****************");
	printf("*********************************************************");

	
    /* should fail as it's incomplete - then need to retry getting nearest */
    
    stat = ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL);

    ASM_CHECK_TRUE(stat == ASM_COMMON_PLAYLIST_STATUS_MISSING_DATA);
    ASM_TEST_TRY(ASM_PLAYLIST_GetPrevEntryIDByNearestPosition(GetRbPlay1SessionHandle(), nPositionOffset, &entryID));
    ASM_CHECK_TRUE(entryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
    
	printf("*********************************************************");
	printf("****************Ending test asmTest8_4x******************");
	printf("*********************************************************");

	return;
}

/*===========================================================================*/
static void asmTest8_4c(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_4c");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_Time_Delay(3U);

	/* in index of S1 */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_Time_DelayMilli(200U);
}

static void asmTest8_4y(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	xint64_t							estimatedOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;
    ASM_COMMON_VIEWING_REPORT_INFO		viewingInfo;

	DIAG_DECLARE_FUNCTION("asmTest8_4y");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 30000);

    /* SA 1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRecord1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	/* SA2 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRecord1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	entryID = transition.m_AfterTransitionEntryData.m_nEntryId;


    /* now mark last SA before incomplete main as skipped */
    
    printf("mark SA before last main as skipped\n");
    memset(&viewingInfo, 0, sizeof(viewingInfo));

	ASM_TEST_TRY(ASM_PLAYLIST_ViewingReport(GetRecord1SessionHandle(), entryID,
		E_ASM_COMMON_VIEWING_EVENT_TYPE_SKIPPED, &viewingInfo));

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == entryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_bSkipped == true);

	return;
}


static void asmTest8_4c1(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_4c1");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(400U);
    
    /* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

    ASM_TEST_Time_Delay(3U);
}


static void asmTest8_4c2(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_4c2");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 2 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(202U));
	
	ASM_ATM_STUB_Notify(202U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

    ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(202U));
	ASM_TEST_Time_DelayMilli(400U);

    
	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

    ASM_TEST_Time_Delay(3U);

}


/*===========================================================================*/
static void asmTest8_4f(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_4f");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 120000);
	nPacketNumber = i32_to_xint64_t(0, 6000000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_Time_Delay(3U);

	/* in index of S1 */
	nPosition = i32_to_xint64_t(0, 150000);
	nPacketNumber = i32_to_xint64_t(0, 7500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_Time_DelayMilli(200U);
}




/*===========================================================================*/
static void asmTest8_4d(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_4d");
	ASM_TEST_LOG_FN_ENTRY();


	printf("*********************************************************");
	printf("****************Starting test asmTest8_4d****************");
	printf("*********************************************************");

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetAndKeepRecordPosition(22000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(400U);

	printf("*********************************************************");
	printf("****************Ending test asmTest8_4d******************");
	printf("*********************************************************");
}


/*===========================================================================*/
static void asmTest8_4e(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_4e");
	ASM_TEST_LOG_FN_ENTRY();


	printf("*********************************************************");
	printf("****************Starting test asmTest8_4e****************");
	printf("*********************************************************");

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetRecordPosition(1000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(400U);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(),&startLiveEntryID));

	printf("*********************************************************");
	printf("****************Ending test asmTest8_4e******************");
	printf("*********************************************************");
}



/*===========================================================================*/
static void asmTest8_5(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	xint64_t							estimatedOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;
    SYSTEMLOCATOR_Handle sourceLocator=SYSTEMLOCATOR_ILLEGAL_HANDLE;
	DIAG_DECLARE_FUNCTION("asmTest8_5");
	ASM_TEST_LOG_FN_ENTRY();
    bool bSame = false;
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	nPositionOffset = i32_to_xint64_t(0, 500);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);

	/* SA1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	entryID = transition.m_AfterTransitionEntryData.m_nEntryId;

    /*Check for the source locator we retrieved, is corrct or not*/
    ASM_MPL_Session_GetSourceLocatorFromSession(GetRbPlay1SessionHandle(),&sourceLocator);
    ASM_TEST_TRY(SYSTEMLOCATOR_Compare(sourceLocator,GetCreatedlocator(), &bSame));
    ASM_CHECK_TRUE(bSame);

	/* SA2 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	entryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	/* SA3 with estimated offset (86000 + 4000) */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
	
	estimatedOffset = i32_to_xint64_t(0, 90000);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0);
	ASM_CHECK_TRUE(xint64_t_cmp(&transition.m_StreamPoint.m_nOffset, &estimatedOffset) == 0U);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),lastRbPlayEntryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	return;
}

/*===========================================================================*/
static void asmTest8_6(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_6");
	ASM_TEST_LOG_FN_ENTRY();

	/* send index in_out (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 90000);
	nPacketNumber = i32_to_xint64_t(0, 4500000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);
	return;
}

/*===========================================================================*/
static void asmTest8_6a(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_6a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_Time_Delay(30U);

	/* send index in_out (should be sent after splice_in) */
	nPosition = i32_to_xint64_t(0, 32000);
	nPacketNumber = i32_to_xint64_t(0, 1600000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);
	return;
}


/*===========================================================================*/
static void asmTest8_7(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_7");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),lastRbPlayEntryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetRbPlay1SessionHandle(),
												lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == lastRbPlayEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0U);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0U);
}

/*===========================================================================*/
static void asmTest8_8(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_8");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_8*****************");
	printf("*********************************************************");

	CreateAndRunLive1();
	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);


	printf("*********************************************************");
	printf("****************Ending test asmTest8_8*******************");
	printf("*********************************************************");

}

/*===========================================================================*/
static void asmTest8_9(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_9");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_9*****************");
	printf("*********************************************************");


	StopAndDestroyLive1();

	printf("*********************************************************");
	printf("****************Ending test asmTest8_9*******************");
	printf("*********************************************************");
}

/*===========================================================================*/
static void asmTest8_10(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_10");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(2U));

	ASM_ATM_STUB_Notify(2U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetAndKeepRecordPosition(22000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(2U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);
}

/*===========================================================================*/
static void asmTest8_11(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_11");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 30100);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetRbPlay1SessionHandle(), entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == entryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	lastRbPlayEntryID = entryID;
}


/*===========================================================================*/
static void asmTest8_11a(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	xint64_t							estimatedOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_11a");
	ASM_TEST_LOG_FN_ENTRY();
	
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),lastRbPlayEntryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0U);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0U);
	estimatedOffset = i32_to_xint64_t(0, 60000);
	ASM_CHECK_TRUE(xint64_t_cmp(&transition.m_StreamPoint.m_nOffset, &estimatedOffset) == 0U);

	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;
}

/*===========================================================================*/
static void asmTest8_12(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_12");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 2 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(201U));

	ASM_ATM_STUB_Notify(201U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetAndKeepRecordPosition(52000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(201U));
	ASM_TEST_Time_DelayMilli(400U);
}

/*===========================================================================*/
static void asmTest8_13(void)
{
	xint64_t						nPosition;
	xint64_t						nPacketNumber;
	ASM_COMMON_PLAYLIST_ENTRY_INFO	info;
	ASM_TEST_PLAYLIST_UPDATED_MSG	msg;
	ASM_TEST_COMPLETION_CLBK_MSG   stopMsg;
	bool							bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO		transition;

	DIAG_DECLARE_FUNCTION("asmTest8_13");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), ASM_TEST8_PlaylistUpdateCallback, NULL));
	ASM_TEST_TRY(ASM_PLAYLIST_LookAhead(GetRbPlay1SessionHandle(), lastRbPlayEntryID, E_ASM_COMMON_PLAYLIST_FETCH_DIRECTION_FORWARD));

	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == lastRbPlayEntryID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((info.m_nValidFlags&ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags&ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET)!= 0);
	ASM_CHECK_TRUE(xint64_t_cmp(&transition.m_StreamPoint.m_nOffset, &nPosition) == 0U);

    /* read splice in that is sent immediately after the index_out */
    ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
        ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);
    ASM_CHECK_TRUE(msg.m_nAfterTransitionEntryID == lastRbPlayEntryID);
	
	ASM_TEST_TRY(ASM_PLAYLIST_LookAheadStop(GetRbPlay1SessionHandle(), ASM_TEST8_LookAheadStoppedClbk, NULL));
	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_LOOK_AHEAD_STOPPED, sizeof(stopMsg), &stopMsg);

	ASM_CHECK_TRUE(stopMsg.m_hSession == GetRbPlay1SessionHandle());
	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(stopMsg.m_nStatus));
	ASM_CHECK_TRUE(stopMsg.m_pUserData == NULL);

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetRbPlay1SessionHandle()));
}

/*===========================================================================*/
static void asmTest8_14(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_14");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 500);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_PTS) == 0);

	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
	lastRbPlayEntryID = entryID;
}
/*===========================================================================*/
static void asmTest8_14a(void)
{
	/* |--M--| */
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_14a");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 500);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
		nPositionOffset, ASM_TEST_8_FetchListener,
		&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	lastRbPlayEntryID = entryID;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
		ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
}

/*===========================================================================*/
static void asmTest8_15(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_15");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 40000);
	AsmMsmMfsStubsSetVfileData(i64zero, nPositionOffset, MSM_MFS_STATUS_OK, MSM_MFS_STATUS_OK);

	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);

}


/*===========================================================================*/
static void asmTest8_16(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_16");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_16****************");
	printf("*********************************************************");

	nPositionOffset = i32_to_xint64_t(0, 500);

	/* M1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);


	/* S1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;


	/* M2 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(), lastRbPlayEntryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(), lastRbPlayEntryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);

	printf("*********************************************************");
	printf("****************Ending test asmTest8_16******************");
	printf("*********************************************************");
}


/*===========================================================================*/
static void asmTest8_16a(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_16a");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 500);

	/* M1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															nPositionOffset, ASM_TEST_8_FetchListener,
															&eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);

	/* expect out point offset to be set to rasp in offset - splice duration = 320000 - 300000 = 2000 */
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	nPositionOffset = i32_to_xint64_t(0, 2000);
	ASM_CHECK_TRUE(xint64_t_cmp(&info.m_OutPoint.m_nOffset,&nPositionOffset)==0);

	/* S1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(),entryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	/* M2 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(), lastRbPlayEntryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_FetchNextTransition(GetRbPlay1SessionHandle(), lastRbPlayEntryID,
												ASM_TEST_8_FetchListener, &eFetchStatus, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NOT_AVAILABLE);
}

/*===========================================================================*/
static void asmTest8_16b(void)
{
	ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	xint64_t							zero = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_16b");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 500);

	/* S1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
															 nPositionOffset, ASM_TEST_8_FetchListener,
															 &eFetchStatus, &entryID, NULL));

	ASM_CHECK_TRUE(eFetchStatus == E_ASM_COMMON_PLAYLIST_FETCH_STATUS_AVAILABLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);


	ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetRbPlay1SessionHandle(),entryID,&bTrasitionIsValid,&transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == entryID);
	
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
				
	nPositionOffset = i32_to_xint64_t(0, 5000);
	nPositionOffset = xint64_t_sub(&zero,&nPositionOffset);
	ASM_CHECK_TRUE(xint64_t_cmp(&transition.m_StreamPoint.m_nOffset,&nPositionOffset)==0);
	
	ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),entryID,&bTrasitionIsValid,&transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

}

/*===========================================================================*/
static void asmTest8_17(void)
{
	xint64_t						nPosition;
	xint64_t						nPacketNumber;
	ASM_TEST_PLAYLIST_UPDATED_MSG	msg;
	bool							bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO		transition;

	DIAG_DECLARE_FUNCTION("asmTest8_17");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_17****************");
	printf("*********************************************************");

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), ASM_TEST8_PlaylistUpdateCallback, NULL));

	/* out index of S2 */
	nPosition = i32_to_xint64_t(0, 90000);
	nPacketNumber = i32_to_xint64_t(0, 4500000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == lastRbPlayEntryID);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetRbPlay1SessionHandle()));

	printf("*********************************************************");
	printf("****************Ending test asmTest8_17******************");
	printf("*********************************************************");
}

/*===========================================================================*/
static void asmTest8_18(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	xint64_t							nPositionOffset = i64zero;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_18");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_18****************");
	printf("*********************************************************");

	nPositionOffset = i32_to_xint64_t(0, 500);

	/* M1 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &entryID));

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE(info.m_InPoint.m_nOffset == 0);

	/* S1 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
												entryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	/* M2 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
												lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
												lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);


	printf("*********************************************************");
	printf("****************Ending test asmTest8_18******************");
	printf("*********************************************************");
}

/*===========================================================================*/
static void asmTest8_19(void)
{
	xint64_t						nPosition;
	xint64_t						nPacketNumber;
	ASM_TEST_PLAYLIST_UPDATED_MSG	msg;
	bool							bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO		transition;

	DIAG_DECLARE_FUNCTION("asmTest8_19");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_19****************");
	printf("*********************************************************");

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), ASM_TEST8_PlaylistUpdateCallback, NULL));

	/* out index of S1 */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
												ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);


	ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == lastRbPlayEntryID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	lastRbPlayEntryID = msg.m_nAfterTransitionEntryID;

	ASM_TEST_Time_Delay(3U);

	/* in index of S1 */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);


	ASM_CHECK_TRUE(msg.m_nBeforeTransitionEntryID == lastRbPlayEntryID);
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_Time_DelayMilli(200U);
	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetRbPlay1SessionHandle()));


	printf("*********************************************************");
	printf("****************Ending test asmTest8_19******************");
	printf("*********************************************************");
}

/*===========================================================================*/
static void asmTest8_19a(void)
{
	xint64_t						nPosition;
	xint64_t						nPacketNumber;
	ASM_TEST_PLAYLIST_UPDATED_MSG	msg;
	bool							bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO		transition;

	DIAG_DECLARE_FUNCTION("asmTest8_19a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), ASM_TEST8_PlaylistUpdateCallback, NULL));

	/* out index of S1 */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	printf("m_nBeforeTransitionEntryID %d\n", msg.m_nBeforeTransitionEntryID);
	printf("m_nAfterTransitionEntryID %d\n", msg.m_nAfterTransitionEntryID);
	lastRbPlayEntryID = msg.m_nAfterTransitionEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetRbPlay1SessionHandle(),lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == lastRbPlayEntryID);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	//ASM_TEST_Time_Delay(30U);
    ASM_TEST_Time_Delay(3U);

	/* in index of S1 */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == lastRbPlayEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == msg.m_nBeforeTransitionEntryID);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_nEntryId == msg.m_nAfterTransitionEntryID);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),
												lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_TRY(ASM_PLAYLIST_UnregisterForUpdate(GetRbPlay1SessionHandle()));
}

/*===========================================================================*/
static void asmTest8_19b(void)
{
	bool							bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO		transition;
	xint64_t 						nPositionOffset = i64zero;
	ASM_COMMON_PLAYLIST_ENTRY_ID 	nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO 	info;

	DIAG_DECLARE_FUNCTION("asmTest8_19b");
	ASM_TEST_LOG_FN_ENTRY();

	/* M1 */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRbPlay1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),nEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == true);

	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(transition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	ASM_CHECK_TRUE((transition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0);
	nPositionOffset = i32_to_xint64_t(0, 30000);	
	ASM_CHECK_TRUE(xint64_t_cmp(&transition.m_StreamPoint.m_nOffset, &nPositionOffset) == 0U);
	
	lastRbPlayEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(),lastRbPlayEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}

/*===========================================================================*/
static void asmTest8_20(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_20");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(), startLiveEntryID));

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid, &pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}


/*===========================================================================*/
static void asmTest8_20a(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO prevTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_20a");
	ASM_TEST_LOG_FN_ENTRY();



	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&prevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);

	ASM_CHECK_TRUE(prevTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(prevTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(prevTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(), prevTransition.m_BeforeTransitionEntryData.m_nEntryId));

	return;
}




/*===========================================================================*/
static void asmTest8_21(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_21");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(), nEntryID, &pbTrasitionIsValid, &pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_22(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_22");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRbPlay1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_22a(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_22a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRbPlay1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_23(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO transition;
	bool bTrasitionIsValid=false;
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;

	DIAG_DECLARE_FUNCTION("asmTest8_23");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), ASM_TEST8_PlaylistUpdateCallback, NULL));

	/* out index of S1 */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 1500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_Time_Delay(3U);

	/* in index of S1 */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &bTrasitionIsValid, &transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &bTrasitionIsValid,	&transition));
	ASM_CHECK_TRUE(bTrasitionIsValid==true);
	ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	return;
}

/*===========================================================================*/
static void asmTest8_24(void)
{
	/* check that live playlist contains |M--S1--S2--M--| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_24");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	startLiveEntryID = nEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	/* check that next transition doesn't exist */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_25(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_25");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_FreeEntry(GetLive1SessionHandle(), startLiveEntryID));

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(), nEntryID, &pbTrasitionIsValid, &pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_26(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_26");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);
	ASM_CHECK_TRUE((info.m_InPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(), nEntryID, &pbTrasitionIsValid, &pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_27(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_27");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRbPlay1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	/* commented out until WP418 
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE((info.m_OutPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	*/
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0);
	
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);
	return;
}

/*===========================================================================*/
static void asmTest8_27a(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_27a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRbPlay1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), nEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0);
	
	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) == 0);
	ASM_CHECK_TRUE((pNextTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) != 0);

	nEntryID = pNextTransition.m_AfterTransitionEntryData.m_nEntryId;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid,	&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}


/*===========================================================================*/
static void asmTest8_28(void)
{
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pTransition;
	bool pbTrasitionIsValid=false;
	xint64_t nPosition;
	xint64_t nPacketNumber;
	ASM_TEST_PLAYLIST_UPDATED_MSG	msg;

	DIAG_DECLARE_FUNCTION("asmTest8_28");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_PLAYLIST_RegisterForUpdate(GetRbPlay1SessionHandle(), ASM_TEST8_PlaylistUpdateCallback, NULL));

	/* in index of S1 */
	nPosition = i32_to_xint64_t(0, 60000);
	nPacketNumber = i32_to_xint64_t(0, 3000000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	nEntryID = msg.m_nBeforeTransitionEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid, &pTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE((pTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((pTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0);
	
	ASM_TEST_Time_Delay(26U);

	nPosition = i32_to_xint64_t(0, 90000);
	nPacketNumber = i32_to_xint64_t(0, 4500000);
	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
										ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED, sizeof(msg), &msg);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nBeforeTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRbPlay1SessionHandle(), msg.m_nAfterTransitionEntryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	
	nEntryID = msg.m_nBeforeTransitionEntryID;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid, &pTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE((pTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_TIME_OFFSET) != 0);
	ASM_CHECK_TRUE((pTransition.m_StreamPoint.m_nValidFlags & ASM_COMMON_PLAYLIST_POINT_FLAG_ESTIMATED_OFFSET) == 0);

	nEntryID = msg.m_nAfterTransitionEntryID;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRbPlay1SessionHandle(), nEntryID, &pbTrasitionIsValid, &pTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_60(void)
{
	/* check that live playlist contains |M--S1--M--| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_60");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	startLiveEntryID = nEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	/* check that next transition doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}


/*===========================================================================*/
static void asmTest8_60a(void)
{
	/* check that live playlist contains |M--S1--M--| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	ASM_COMMON_TRANSITION_INFO pPrevTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_60a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	startLiveEntryID = nEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
												nEntryID,
												&pbTrasitionIsValid,
												&pPrevTransition));

	ASM_CHECK_TRUE(pbTrasitionIsValid==true);

	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);


    /* ensure there is no entry before this main */
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
												pPrevTransition.m_BeforeTransitionEntryData.m_nEntryId,
												&pbTrasitionIsValid,
												&pPrevTransition));

	ASM_CHECK_TRUE(pbTrasitionIsValid==false);


	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	/* check that next transition doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}



/*===========================================================================*/
static void asmTest8_60b(void)
{
	/* check that live playlist contains -|-M-|- */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_60b");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	startLiveEntryID = nEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_60c(void)
{
	/* check that live playlist contains |M--S1--M--| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	ASM_COMMON_TRANSITION_INFO pPrevTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_60c");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	startLiveEntryID = nEntryID;

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) == 0);

	/* check that next transition doesn't exist */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	/* Check prev is subst */
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pPrevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	/* Check prev-prev is main */
	nEntryID=pPrevTransition.m_BeforeTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pPrevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	return;
}


/*===========================================================================*/
static void asmTest8_60d(void)
{
	/* check that live playlist contains |M--S1--M--S3--M| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	ASM_COMMON_TRANSITION_INFO pPrevTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_60d");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
	startLiveEntryID = nEntryID;

	/* Check we're in subst */
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	/* Check prev is MAIN */
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
												nEntryID,
												&pbTrasitionIsValid,
												&pPrevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	/* Check prev-prev is subst */
	nEntryID=pPrevTransition.m_BeforeTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pPrevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	/* Check prev-prev-prev is main */
	nEntryID=pPrevTransition.m_BeforeTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pPrevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pPrevTransition.m_AfterTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pPrevTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	/* Check prev-prev-prev-prev doesn't exist */
	nEntryID=pPrevTransition.m_BeforeTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pPrevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	/* Check next is MAIN */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
												startLiveEntryID,
												&pbTrasitionIsValid,
												&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == startLiveEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	/* Check next-next doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pPrevTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}


/*===========================================================================*/
static void asmTest8_61(void)
{
	/* check that record playlist contains |S1--M--| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_61");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	/* check that next transition doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}
/*===========================================================================*/
static void asmTest8_61a(void)
{
	/* check that record playlist contains |M--S1--M--| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_61a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	//ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);

	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

	/* check that next transition doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_61b(void)
{
	/* check that record playlist contains |M--S1--M--S2-M| */

	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_61b");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	//ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);

	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);


	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));

	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);


	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
			nEntryID,
			&pbTrasitionIsValid,
			&pNextTransition));
		ASM_CHECK_TRUE(pbTrasitionIsValid==true);
		ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
		ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);


	/* check that next transition doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
			nEntryID,
			&pbTrasitionIsValid,
			&pNextTransition));


	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/

static void asmTest8_62(void)

{

	/* that that record playlst is empty */

	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;



	DIAG_DECLARE_FUNCTION("asmTest8_62");

	ASM_TEST_LOG_FN_ENTRY();



	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);



	ASM_TEST_FAILURE(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));



	return;

}


/*===========================================================================*/
static void asmTest8_62a(void)
{
	/* that that record playlst contains --M-- (no boundaries) */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_62a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_NONE);


	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);


	return;
}
/*===========================================================================*/
static void asmTest8_62b(void)
{
	/* that that record playlst contains |--M-- (no end boundary) */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;
	xint64_t nPositionOffset;

	DIAG_DECLARE_FUNCTION("asmTest8_62b");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 500);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);


	return;
}
/*===========================================================================*/
static void asmTest8_62c(void)
{
	/* that that record playlst contains --M--| (no start boundary) */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;
	xint64_t nPositionOffset;

	DIAG_DECLARE_FUNCTION("asmTest8_62c");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 30000);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT);
	ASM_CHECK_TRUE(xint64_t_cmp(&info.m_OutPoint.m_nOffset,&nPositionOffset)==0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);


	return;
}
/*===========================================================================*/
static void asmTest8_64(void)
{
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_64");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset = i32_to_xint64_t(0, 500);
	nEndOffset = i32_to_xint64_t(0, 50000);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}
/*===========================================================================*/
static void asmTest8_66(void)
{
	xint64_t nStartOffset=ASM_COMMON_BOL_OFFSET;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_66");
	ASM_TEST_LOG_FN_ENTRY();

	nEndOffset = ASM_COMMON_EOL_OFFSET;

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}
/*===========================================================================*/
static void asmTest8_65(void)
{
	/* try to trim when record playlist is empty */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_65");
	ASM_TEST_LOG_FN_ENTRY();

	nEndOffset = i32_to_xint64_t(0, 500);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}
/*===========================================================================*/
static void asmTest8_67(void)
{
	/* Trim record with start range > S1 end */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_67");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset = i32_to_xint64_t(0, 65000);
	nEndOffset = ASM_COMMON_EOL_OFFSET;
	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}


static void asmTest8_68(void)
{
	/*Trim with illegal hSession*/
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_68");
	ASM_TEST_LOG_FN_ENTRY();

	nEndOffset = i32_to_xint64_t(0, 500);

	ASM_TEST_FAILURE(ASM_PLAYLIST_TrimEntries(ASM_COMMON_SESSION_HANDLE_INVALID,
		nStartOffset,
		nEndOffset));

	return;
}

static void asmTest8_69(void)
{
	/* Trim with end offset < start offset (illegal) */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_69");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
	nStartOffset = i32_to_xint64_t(0, 500);

	ASM_TEST_FAILURE(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

static void asmTest8_70(void)
{
	/* Trim with start_offset inside M1, end_offset inside S1 (illegal) */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_70");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
	nStartOffset = i32_to_xint64_t(0, 500);
	nEndOffset = i32_to_xint64_t(0, 31000);

	ASM_TEST_FAILURE(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

static void asmTest8_70a(void)
{
	/* Trim with start_offset inside S1, end_offset inside S1 (illegal) */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_70a");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
	nStartOffset = i32_to_xint64_t(0, 31000);
	nEndOffset = i32_to_xint64_t(0, 35000);

	ASM_TEST_FAILURE(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

static void asmTest8_70b(void)
{
	/* Trim with start_offset inside S1, end_offset after S1 end (illegal) */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_70b");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
	nStartOffset = i32_to_xint64_t(0, 31000);
	nEndOffset = i32_to_xint64_t(0, 70000);

	ASM_TEST_FAILURE(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_73(void)
{
	/* Trim with start range=S1 start offset until EOL */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_73");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset = i32_to_xint64_t(0, 30000);
	nEndOffset = ASM_COMMON_EOL_OFFSET;

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_74(void)
{
	/* Trim with start range=S1 end offset until EOL */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_74");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset = i32_to_xint64_t(0, 60000);
	nEndOffset = ASM_COMMON_EOL_OFFSET;

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_64a(void)
{
	/* trim BOL to 500 */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_64a");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=ASM_COMMON_BOL_OFFSET;
	nEndOffset = i32_to_xint64_t(0, 500);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}
/*===========================================================================*/
static void asmTest8_64b(void)
{
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_64b");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=i32_to_xint64_t(0, 500);
	nEndOffset = ASM_COMMON_EOL_OFFSET;

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_71(void)
{
	 /*Trim record from BOL until start of S1 */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_71");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=ASM_COMMON_BOL_OFFSET;
	nEndOffset = i32_to_xint64_t(0, 30000);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_76(void)
{
	/*Trim record in range inside M1*/
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_76");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=i32_to_xint64_t(0, 200);
	nEndOffset = i32_to_xint64_t(0, 500);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}
/*===========================================================================*/
static void asmTest8_77(void)
{
	/*Trim record from BOL until middle of M2 */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_77");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=ASM_COMMON_BOL_OFFSET;
	nEndOffset = i32_to_xint64_t(0, 65000);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_78(void)
{
	/*Trim record from BOL until end of S1 */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_78");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=ASM_COMMON_BOL_OFFSET;
	nEndOffset = i32_to_xint64_t(0, 60000);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}
/*===========================================================================*/
static void asmTest8_79(void)
{
	/*Trim record from BOL until middle of M2 */
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_79");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=ASM_COMMON_BOL_OFFSET;
	nEndOffset = i32_to_xint64_t(0, 65000);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRecord1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_75(void)
{
	/* check that record playlist contains --M1--|--S1--| */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_75");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE(info.m_nValidFlags == ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	/* check that next transition doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}
/*===========================================================================*/
static void asmTest8_80(void)
{
	/* check that record playlist contains --M--|S1|S2|--M-- */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;

	DIAG_DECLARE_FUNCTION("asmTest8_80");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);

	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(),pNextTransition.m_AfterTransitionEntryData.m_nEntryId,&info));
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);

	/* check that next transition doesn't exist */
	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}
/*===========================================================================*/
static void asmTest8_81(void)
{
	/* check that record playlist contains |S2|--M-- */
	ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO info;
	ASM_COMMON_TRANSITION_INFO pNextTransition;
	bool pbTrasitionIsValid=false;
	xint64_t nPositionOffset = i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_81");
	ASM_TEST_LOG_FN_ENTRY();

	nPositionOffset = i32_to_xint64_t(0, 60000);

	ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
	ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
	ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
	ASM_CHECK_TRUE(info.m_EntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);

	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==true);

	ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
	//ASM_CHECK_TRUE(xint64_t_cmp(&pNextTransition.m_StreamPoint.m_nOffset,&nPositionOffset)==0);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
	ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(),pNextTransition.m_AfterTransitionEntryData.m_nEntryId,&info));
	ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_IN_POINT) != 0);

	nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
		nEntryID,
		&pbTrasitionIsValid,
		&pNextTransition));
	ASM_CHECK_TRUE(pbTrasitionIsValid==false);

	return;
}

/*===========================================================================*/
static void asmTest8_82(void)
{
	xint64_t nStartOffset=i64zero;
	xint64_t nEndOffset=i64zero;

	DIAG_DECLARE_FUNCTION("asmTest8_82");
	ASM_TEST_LOG_FN_ENTRY();

	nStartOffset=i32_to_xint64_t(0, 500);
	nEndOffset = ASM_COMMON_EOL_OFFSET;

	ASM_CHECK_TRUE(GetRbPlay1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_PLAYLIST_TrimEntries(GetRbPlay1SessionHandle(),
		nStartOffset,
		nEndOffset));

	return;
}

/*===========================================================================*/
static void asmTest8_100(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest8_100");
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
static void asmTest8_101(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest8_101");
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
static void asmTest8_102(void)
{
	int  rtn;

	DIAG_DECLARE_FUNCTION("asmTest8_102");

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestShutdown, 1234));
	asmTest8_RunLevelRequestNotification(SYSINIT_RunLevelRequestShutdown);
	ASM_TEST_Time_DelayMilli(400U);
}


/*===========================================================================*/
static void asmTest8_103(void)
{
	DIAG_DECLARE_FUNCTION("asmTest8_103");

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestInitialise, 1234));
	asmTest8_RunLevelRequestNotification(SYSINIT_RunLevelRequestInitialise);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestPrepare, 1234));
	asmTest8_RunLevelRequestNotification(SYSINIT_RunLevelRequestPrepare);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestActive, 1234));
	asmTest8_RunLevelRequestNotification(SYSINIT_RunLevelRequestActive);

	ASM_TEST_TRY(ASM_RunLevelRequest(SYSINIT_RunLevelRequestPVR, 1234));
	asmTest8_RunLevelRequestNotification(SYSINIT_RunLevelRequestPVR);
}

/*===========================================================================*/
static void asmTest8_104(void)
{
    int  rtn;
    
    DIAG_DECLARE_FUNCTION("asmTest8_104");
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
static void asmTest8_105(void)
{
    int  rtn;
    
    DIAG_DECLARE_FUNCTION("asmTest8_105");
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
static void asmTest8_106(void)
{
    /* check that live playlist contains |M--S1-S2-M--| */
    ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
    ASM_COMMON_PLAYLIST_ENTRY_INFO info;
    ASM_COMMON_TRANSITION_INFO pNextTransition;
    bool pbTrasitionIsValid=false;
    
    DIAG_DECLARE_FUNCTION("asmTest8_106");
    ASM_TEST_LOG_FN_ENTRY();
    
    ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
    
    ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nEntryID));
    ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
    startLiveEntryID = nEntryID;
    
    ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), nEntryID,&info));
    ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
    ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
    ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
    
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
    nEntryID,
    &pbTrasitionIsValid,
    &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==true);
    ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

    nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
    nEntryID,
    &pbTrasitionIsValid,
    &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==true);
    ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

    nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
    nEntryID,
    &pbTrasitionIsValid,
    &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==true);
    ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
    
    /* check that next transition doesn't exist */
    nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
    nEntryID,
    &pbTrasitionIsValid,
    &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==false);
    
    return;
}

/*===========================================================================*/
static void asmTest8_107(void)
{
    /* check that record playlist contains |M--S1--M--| */
    ASM_COMMON_PLAYLIST_ENTRY_ID nEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
    ASM_COMMON_PLAYLIST_ENTRY_INFO info;
    ASM_COMMON_TRANSITION_INFO pNextTransition;
    bool pbTrasitionIsValid=false;
    
    DIAG_DECLARE_FUNCTION("asmTest8_107");
    ASM_TEST_LOG_FN_ENTRY();
    
    ASM_CHECK_TRUE(GetRecord1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);
    
    ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetRecord1SessionHandle(), &nEntryID));
    ASM_CHECK_TRUE(nEntryID != ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID);
    
    ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetRecord1SessionHandle(), nEntryID,&info));
    //ASM_CHECK_TRUE((info.m_nValidFlags & ASM_COMMON_PLAYLIST_ENTRY_INFO_FLAG_OUT_POINT) != 0);
    ASM_CHECK_TRUE(info.m_EntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
    ASM_CHECK_TRUE(info.m_EntryData.m_hLocator == SYSTEMLOCATOR_NULL_HANDLE);
    
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
                 nEntryID,
                 &pbTrasitionIsValid,
                 &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==true);
    
    ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

    nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
                 nEntryID,
                 &pbTrasitionIsValid,
                 &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==true);
    ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_hLocator != SYSTEMLOCATOR_NULL_HANDLE);

    nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
                 nEntryID,
                 &pbTrasitionIsValid,
                 &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==true);
    ASM_CHECK_TRUE(pNextTransition.m_BeforeTransitionEntryData.m_nEntryId == nEntryID);
    ASM_CHECK_TRUE(pNextTransition.m_AfterTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);
    
    /* check that next transition doesn't exist */
    nEntryID=pNextTransition.m_AfterTransitionEntryData.m_nEntryId;
    ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetRecord1SessionHandle(),
    nEntryID,
    &pbTrasitionIsValid,
    &pNextTransition));
    ASM_CHECK_TRUE(pbTrasitionIsValid==false);
    
    return;
}

/*===========================================================================*/

static void asmTest8_RunLevelRequestNotification(SYSINIT_RunLevelRequest newRunLevel)
{
	SYSINIT_API_RunLevelNotification newRunLevelNotification;

	DIAG_DECLARE_FUNCTION("asmTest8_RunLevelRequestNotification");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SYSINIT_API_NotifyRunLevelChanged_CALLED,
		sizeof(newRunLevelNotification), &newRunLevelNotification);

	CU_ASSERT_EQUAL_FATAL(newRunLevel, newRunLevelNotification);
	ASM_TEST_LOG_LOW_REPORT_2("Received runlevel=%d, requested runlevel=%d", newRunLevelNotification, newRunLevel);
}

/*===========================================================================*/
static void asmTest8_83(void)
{

	ASM_COMMON_PLAYLIST_ENTRY_ID nStartEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	bool bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO transition;
	xint64_t nSAOffset;

	DIAG_DECLARE_FUNCTION("asmTest8_83");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(GetLive1SessionHandle() != ASM_COMMON_SESSION_HANDLE_INVALID);

	/* get the first entry (of type main) ID */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nStartEntryID));

	/* get first transition */
	ASM_TEST_TRY(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),
												nStartEntryID, &bTrasitionIsValid, &transition));



	/* first call for SynchronizeLivePosition is a false call, value will be overriden by the second call 
	/* confirmation for that is that the test  passing because it can only pass with offset=5000 */
	nSAOffset = i32_to_xint64_t(0, 3000);
	ASM_TEST_TRY(ASM_PLAYLIST_SynchronizeLivePosition(GetLive1SessionHandle(),
													  transition.m_AfterTransitionEntryData.m_nEntryId,
													  nSAOffset));

	nSAOffset = i32_to_xint64_t(0, 5000);
	ASM_CHECK_TRUE(ASM_PLAYLIST_SynchronizeLivePosition(GetLive1SessionHandle(),
										  	  	  transition.m_AfterTransitionEntryData.m_nEntryId,
										  	  	  nSAOffset));												  
	return;
}

/*===========================================================================*/
static void asmTest8_83a(void)
{

	ASM_COMMON_PLAYLIST_ENTRY_ID nStartEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	xint64_t nSAOffset;

	DIAG_DECLARE_FUNCTION("asmTest8_83a");
	ASM_TEST_LOG_FN_ENTRY();

	/* get the first entry (of type main) ID */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nStartEntryID));

	/* first call for SynchronizeLivePosition is a false call, value will be overriden by the second call 
	/* confirmation for that is that the test  passing because it can only pass with offset=5000 */

	nSAOffset = i32_to_xint64_t(0, 2000);
	ASM_TEST_TRY(ASM_PLAYLIST_SynchronizeLivePosition(GetLive1SessionHandle(),nStartEntryID,nSAOffset));
	
	nSAOffset = i32_to_xint64_t(0, 5000);
	ASM_CHECK_TRUE(ASM_PLAYLIST_SynchronizeLivePosition(GetLive1SessionHandle(),nStartEntryID,nSAOffset));
	return;
}

/*===========================================================================*/
static void asmTest8_83b(void)
{

	ASM_COMMON_PLAYLIST_ENTRY_ID nStartEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	xint64_t nSAOffset;

	DIAG_DECLARE_FUNCTION("asmTest8_83b");
	ASM_TEST_LOG_FN_ENTRY();

	/* get the first entry (of type main) ID */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(), &nStartEntryID));

	nSAOffset = i32_to_xint64_t(0, 5000);
	ASM_TEST_FAILURE(ASM_PLAYLIST_SynchronizeLivePosition(ASM_COMMON_SESSION_HANDLE_INVALID,nStartEntryID,nSAOffset));
	ASM_TEST_FAILURE(ASM_PLAYLIST_SynchronizeLivePosition(GetLive1SessionHandle(),ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID,nSAOffset));
	ASM_CHECK_TRUE(ASM_PLAYLIST_SynchronizeLivePosition(GetLive1SessionHandle(),nStartEntryID,nSAOffset));
	return;
}

/*===========================================================================*/
static void asmTest8_84(void) {

		ASM_COMMON_PLAYLIST_FETCH_STATUS	eFetchStatus = E_ASM_COMMON_PLAYLIST_FETCH_STATUS_NONE;
		ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
		xint64_t							nPositionOffset = i64zero;
		xint64_t						viewedOffset;

		DIAG_DECLARE_FUNCTION("asmTest8_84");
		ASM_TEST_LOG_FN_ENTRY();


		printf("*********************************************************");
		printf("****************Starting test asmTest8_84****************");
		printf("*********************************************************");


		nPositionOffset = i32_to_xint64_t(0, 500);
		viewedOffset = i32_to_xint64_t(0,2000);

		ASM_TEST_TRY(ASM_PLAYLIST_FetchStartingEntryIDAtPosition(GetRbPlay1SessionHandle(),
																 nPositionOffset, ASM_TEST_8_FetchListener,
																 &eFetchStatus, &entryID, NULL));

		ASM_TEST_TRY(ASM_PLAYLIST_SetLastViewedOffset(GetRbPlay1SessionHandle(),
													  entryID,
													  viewedOffset));
}

/*===========================================================================*/
static void asmTest8_85(void) {

		ASM_COMMON_PLAYLIST_ENTRY_ID		entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
		xint64_t							nPositionOffset = i64zero;
		xint64_t							viewedOffset;
		xint64_t							expectedViewedOffset;
		bool 								bViewedOffsetVald;
		ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
		bool								bTrasitionIsValid = false;
		ASM_COMMON_TRANSITION_INFO			transition;


		DIAG_DECLARE_FUNCTION("asmTest8_85");
		ASM_TEST_LOG_FN_ENTRY();

		printf("*********************************************************");
		printf("****************Starting test asmTest8_85****************");
		printf("*********************************************************");

		nPositionOffset = i32_to_xint64_t(0, 500);

		/* since the the session is of type Live and the first entry is of type main, the expected entry returned is the second one (which is of type substitution) */
		ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(),&entryID));

		ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), entryID, &info));
		ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

		ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),entryID,&bTrasitionIsValid,&transition));
		ASM_CHECK_TRUE(transition.m_BeforeTransitionEntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET);

		ASM_TEST_TRY(ASM_PLAYLIST_GetLastViewedOffset(GetLive1SessionHandle(),
													  transition.m_AfterTransitionEntryData.m_nEntryId,
													  &viewedOffset,
													  &bViewedOffsetVald));
		expectedViewedOffset = i32_to_xint64_t(0, 2000);

		ASM_CHECK_TRUE(bViewedOffsetVald == true);
		ASM_CHECK_TRUE(viewedOffset == expectedViewedOffset);
		ASM_CHECK_TRUE(xint64_t_cmp(&viewedOffset,&expectedViewedOffset)==0);
}


static void asmTest8_86(void) {

	DIAG_DECLARE_FUNCTION("asmTest8_86");
	ASM_TEST_LOG_FN_ENTRY();

	printf("*********************************************************");
	printf("****************Starting test asmTest8_86****************");
	printf("*********************************************************");

	ASM_TEST_TRY(ASM_SESSION_DisconnectSourceSession(GetRbPlay1SessionHandle()));
}


// { "[8.64.5] Test ()",asmTest8_87},
static void asmTest8_87(void) {

	ASM_COMMON_PLAYLIST_ENTRY_ID entryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_ID lastEntryID = ASM_COMMON_PLAYLIST_ENTRY_ID_INVALID;
	ASM_COMMON_PLAYLIST_ENTRY_INFO		info;
	bool								bTrasitionIsValid = false;
	ASM_COMMON_TRANSITION_INFO			transition;

	DIAG_DECLARE_FUNCTION("asmTest8_87");
	ASM_TEST_LOG_FN_ENTRY();

	/* since the the session is of type Live and the first entry is of type main, the expected entry returned is the second one (which is of type substitution) */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(),&entryID));

	ASM_TEST_TRY(ASM_PLAYLIST_GetEntryInfo(GetLive1SessionHandle(), entryID, &info));
	ASM_CHECK_TRUE(info.m_EntryData.m_eEntryType == E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_SUBSTITUTION);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),entryID,&bTrasitionIsValid,&transition));

	lastEntryID = transition.m_AfterTransitionEntryData.m_nEntryId;

    /* try to free until the last entry - this is considered an error case */
	ASM_TEST_FAILURE(ASM_PLAYLIST_FreeUntilEntry(GetLive1SessionHandle(),lastEntryID));

	/* free until S1 */
	ASM_TEST_TRY(ASM_PLAYLIST_FreeUntilEntry(GetLive1SessionHandle(),entryID));

	/* test that live playlist is now left only with last entry */
	ASM_TEST_TRY(ASM_PLAYLIST_GetStartingEntryID(GetLive1SessionHandle(),&entryID));
	ASM_CHECK_TRUE(lastEntryID == entryID);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetNextTransition(GetLive1SessionHandle(),entryID,&bTrasitionIsValid,&transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);

	ASM_CHECK_TRUE(ASM_PLAYLIST_GetPrevTransition(GetLive1SessionHandle(),entryID,&bTrasitionIsValid,&transition));
	ASM_CHECK_TRUE(bTrasitionIsValid == false);
}

/*===========================================================================*/
static void asmTest8_88(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_88");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(1U));

	ASM_ATM_STUB_Notify(1U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	AsmMsmStubsSetAndKeepRecordPosition(22000);
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(1U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 5000);
	nPacketNumber = i32_to_xint64_t(0, 50000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);
}

/*===========================================================================*/
static void asmTest8_89(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_89");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 2 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(9U));

	ASM_ATM_STUB_Notify(9U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(9U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index in (for preceding S1) */
	nPosition = i32_to_xint64_t(0, 15000);
	nPacketNumber = i32_to_xint64_t(0, 150000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 20000);
	nPacketNumber = i32_to_xint64_t(0, 200000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);
}

/*===========================================================================*/
static void asmTest8_90(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_90");
	ASM_TEST_LOG_FN_ENTRY();

	/* send index in for S2 */
	nPosition = i32_to_xint64_t(0, 30000);
	nPacketNumber = i32_to_xint64_t(0, 300000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);

}

/*===========================================================================*/
static void asmTest8_91(void)
{
	xint64_t nPosition;
	xint64_t nPacketNumber;

	DIAG_DECLARE_FUNCTION("asmTest8_91");
	ASM_TEST_LOG_FN_ENTRY();

	/* spot 1 */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));

	ASM_ATM_STUB_Notify(3U, 0U);

	ASM_TEST_Time_DelayMilli(200U);

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(3U));
	ASM_TEST_Time_DelayMilli(400U);

	/* send index out (should be sent before splice_in) */
	nPosition = i32_to_xint64_t(0, 50000);
	nPacketNumber = i32_to_xint64_t(0, 500000);

	AsmMsmStubsSetRaspData(nPosition,nPacketNumber);
	AsmMsmStubsCallRASPListenerClbk();
	ASM_TEST_Time_DelayMilli(200U);
}


SYSTEM_STATUS ASM_PLAYLIST_FreeUntilEntry(ASM_COMMON_SESSION_HANDLE hSession/* \XRPC IN  */,
									      ASM_COMMON_PLAYLIST_ENTRY_ID nEntryId/* \XRPC IN  */);






/*===========================================================================*/
void ASM_TEST_addSuite_8(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_8, asmTestSuiteCleanup_8); //== null

	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_8)/sizeof(asmTestSuiteTestsArray_8[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_8[i].pName, asmTestSuiteTestsArray_8[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_8[testNumber].pName, asmTestSuiteTestsArray_8[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_8(void)
{
	ASM_MSM_STUBS_Init();
	return 0; /* SUCCESS */
}


/*===========================================================================*/
static int asmTestSuiteCleanup_8(void)
{
	return 0; /* SUCCESS */
}

/*===========================================================================*/
static void ASM_TEST_8_FetchListener(ASM_COMMON_SESSION_HANDLE hSession,
							  ASM_COMMON_PLAYLIST_FETCH_STATUS eFetchStatus,
							  SYSTEM_STATUS nStatus,
							  ASM_COMMON_PLAYLIST_ENTRY_ID nCurrentEntryID,
							  const void* pUserData)
{
	ASM_TEST_FETCH_LISTENER_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST_8_FetchListener");

	msg.m_hSession = hSession;
	msg.m_eFetchStatus = eFetchStatus;
	msg.m_nStatus = nStatus;
	msg.m_nCurrentEntryID = nCurrentEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_FETCH_COMPLETED,(void*)&msg, sizeof(msg)));
}

/*===========================================================================*/
static void ASM_TEST8_PlaylistUpdateCallback(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nBeforeTransitionEntryID,
									  ASM_COMMON_PLAYLIST_ENTRY_ID nAfterTransitionEntryID,
									  const void* pUserData)
{
	ASM_TEST_PLAYLIST_UPDATED_MSG msg;


	DIAG_DECLARE_FUNCTION("AASM_TEST_8PlaylistUpdateCallback");

	msg.m_hSession = hSession;
	msg.m_nBeforeTransitionEntryID = nBeforeTransitionEntryID;
	msg.m_nAfterTransitionEntryID = nAfterTransitionEntryID;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_PLAYLIST_UPDATED,(void*)&msg, sizeof(msg)));
}

/*===========================================================================*/
static void ASM_TEST8_LookAheadStoppedClbk(ASM_COMMON_SESSION_HANDLE hSession,
							   SYSTEM_STATUS nStatus,
							   const void* pUserData)
{
	ASM_TEST_COMPLETION_CLBK_MSG msg;

	DIAG_DECLARE_FUNCTION("ASM_TEST8_LookAheadStoppedClbk");

	msg.m_hSession = hSession;
	msg.m_nStatus = nStatus;
	msg.m_pUserData = pUserData;

	ASM_TEST_TRY(ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_LOOK_AHEAD_STOPPED,(void*)&msg, sizeof(msg)));
}


