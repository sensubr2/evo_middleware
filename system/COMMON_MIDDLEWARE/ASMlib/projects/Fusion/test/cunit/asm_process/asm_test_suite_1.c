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
#include <fcntl.h>

#include "sysinit_api.h"
#include "systemobject.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "memman.h"
#include "memman_api.h"
#include "diag.h"
#include "systemobject_esi.h"
#include "asm_test_suites.h"
#include "asm_deviceman.h"
#include "asm_session.h"
#include "asm_mpl_session.h"
#include "asm_test_utils.h"
#include "asmlib_sd.h"
#include "asm_debug.h"
#include "asmlib_sd_debug.h"
#include "asm_test_debug.h"


/******************************************************************************\
  \Definitions
\******************************************************************************/

typedef struct ASM_TEST_UPDATE_MSO_DATA_TAG_
{
    MCM_MEDIACONN_HANDLE            h_media_connection; /*!< @brief Media Connection handle */
    SYSTEMOBJECT_HANDLE             object_handle;      /*!< @brief Handle of update object */
} ASM_TEST_UPDATE_MSO_DATA;

typedef struct ASM_TEST_ACTIVITY_RESPONSE_DATA_TAG_
{
  MCM_MEDIACONN_ACTIVITY_TYPE activity_type;
  ASM_DEVICEMAN_Activity activity;
} ASM_TEST_ACTIVITY_RESPONSE_DATA;

typedef struct ASM_TEST_SIGNAL_ACTIVITY_RESPONSE_DATA_TAG_
{
  ASM_SESSION_EVENT_TYPE signal_type;
  SYSTEM_STATUS return_status;
} ASM_TEST_SIGNAL_ACTIVITY_RESPONSE_DATA;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static SYSTEMLOCATOR_Handle	DestLoc = SYSTEMLOCATOR_ILLEGAL_HANDLE;
static SYSTEMLOCATOR_Handle	SrcLoc = SYSTEMLOCATOR_ILLEGAL_HANDLE;
static MCM_MEDIACONN_HANDLE  H_mc = 0U;
static MCM_MEDIACONN_TYPE MC_Type = MCM_MEDIACONN_TYPE_LIVEVIEWING;
static SYSTEMOBJECT_HANDLE Sci_mso_handle;
static ASM_COMMON_SESSION_HANDLE LiveSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;

static xint64_t EXPECTED_SPLICE_OUT_PTS1; 
static xint64_t EXPECTED_SPLICE_IN_PTS1;
static int EXPECTED_RULES_LEN=56;
static char EXPECTED_RULES_PAYLOAD[56]={ 0x00, 0xf0, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x01, 0x11,0xD8,0x1B,0x09,0x32,0x06,0x01,0xFF,0x00,0x00,0x00,0x01,
		0x01,0x00,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF,0xFF,0x07,0x01,0x00,0x07,
		0x04,0x03,0x00,0x02,0x01,0xFE,0x0C,0xA3,0xDB,0x84,0x02,0xEE,
		0x01, 0xf0, 0x06, 0x01, 0x04, 0x08, 0xff, 0x23, 0xff};

static int EXPECTED_CAMPAIGN_RULES_LEN=62;
static char EXPECTED_CAMPAIGN_RULES_PAYLOAD[62]={ /* data format */ 0x02,
		/* data length */ 0xF0,0x32/*until the end of payload*/,
		/* version */ 0x00,
		/* avail id */0x00,0x00,0x00,0x24,
		/* payload */ 0x00,0x00,0x00,0x00,0x01,0x01,0xf0,0x01,0x00,0x1e,0x00,0x00,0x00,0x80,0xe0,0x01,
		0x01,0x02,0x00,0x00,0x00,0x01,0x00,0xfe,0xf0,0x00,0x00,0x00,0x00,0x00,0x02,0x00,0xfe,
		0xf0,0x00,0x00,0xf0,0x00,0x00,0xf0,0x00,0x00,0xf0,0x00,0x00,
		/* data format */ 0x01,
		/* data length */ 0xF0,0x06,
		/* descriptor tag */ 0x01,
		/* descriptor length */ 0x04,
		/* encoding profile */ 0x08,0xFF,0x23,0xFF};

static ASMLIB_SD_EVENT_EXT *saved_p_event=NULL;


ASM_TEST_DEFINE_LOGGING_ID
ASM_DEFINE_LOGGING_ID
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_1(void);
static int asmTestSuiteCleanup_1(void);

static void asmTest1_0(void);
static void asmTest1_1(void);
static void asmTest1_2(void);
static void asmTest1_3(void);
static void asmTest1_4(void);
static void asmTest1_4a(void);
static void asmTest1_5(void);
static void asmTest1_6(void);
static void asmTest1_7(void);
static void asmTest1_8(void);
static void asmTest1_9(void);
static void asmTest1_9a(void);
static void asmTest1_10(void);
static void asmTest1_10a(void);
static void asmTest1_11(void);
static void asmTest1_11a(void);
static void asmTest1_11b(void);
static void asmTest1_11c(void);
static void asmTest1_11d(void);
static void asmTest1_11e(void);
static void asmTest1_11f(void);
static void asmTest1_11g(void);
static void asmTest1_12(void);
static void asmTest1_13(void);
static void asmTest1_14(void);
static void asmTest1_15(void);
static void asmTest1_16(void);
static void asmTest1_16a(void);
static void asmTest1_17(void);
static void asmTest1_18(void);
static void asmTest1_19(void);
static void asmTest1_20(void);
static void asmTest1_21(void);
static void asmTest1_22(void);
static void asmTest1_99(void);


static void ASM_TEST1_SessionDestroyCallback (ASM_COMMON_SESSION_HANDLE hSession, 
									   SYSTEM_STATUS nStatus, 
									   void* pUserData);

static void asmTest1_ListenerMSO(MCM_MEDIACONN_HANDLE h_media_connection,
                             SYSTEMOBJECT_TYPE mso_type,
                             SYSTEM_STATUS mso_status,
                             SYSTEMOBJECT_HANDLE mso_handle);
static void asmTest1_ListenerActivityResponse(MCM_MEDIACONN_HANDLE h_media_connection,
                                                MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                ASM_DEVICEMAN_Activity activity,
                                                SYSTEM_STATUS status);

/*static void asmTest1_RequestMCMMSONotification(void);*/
/*static SYSTEM_STATUS asmTest1_CheckSCTEPIDFromSciObject(SYSTEMOBJECT_HANDLE  mso_handle,
                                                 bool *pSCTERulesfound,
                                                 bool *pSCTESplicefound,
                                                 uint32_t *pSCTERulesPid,
                                                 uint32_t *pSCTESplicePid);*/
void asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity);
static void asmTest1_RequestSignalArrivedNotify(ASM_SESSION_EVENT_TYPE signal_type,
                                                    SYSTEM_STATUS return_status);
													
static void asmTest1_CreateAndAttachLiveSession(void);												
static void asmTest1_TestSignalingCallback(ASMLIB_SD_CLIENT_ID  client_handle,ASMLIB_SD_EVENT_EXT *p_event);
static void asmTest1_TestSignalingCallbackNotReleaseBuffer(ASMLIB_SD_CLIENT_ID  client_handle,ASMLIB_SD_EVENT_EXT *p_event);
static SYSTEM_STATUS ASM_TEST1_ReleaseSDEventBuffer(ASMLIB_SD_EVENT_EXT* p_event);

extern SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignal();
extern SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignal();  
extern SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(uint32_t nTestRulesNumber);
extern SYSTEM_STATUS SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(uint32_t nTestRulesNumber);


/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_1[] = {
	{ "[1.0] asm deviceman test init", asmTest1_0 },
	{ "[1.1] asm deviceman init (ASM_DEVICEMAN_Init)", asmTest1_1 },
	{ "[1.2] asm deviceman reg listener mso (ASM_DEVICEMAN_RegisterListenerMso)", asmTest1_2 },
	{ "[1.3] asm deviceman reg activity listener (ASM_DEVICEMAN_RegisterActivityResponseListener)", asmTest1_3 },
	{ "[1.4] initialize asm session API", asmTest1_4 },
	{ "[1.5] asm deviceman create/attach session", asmTest1_4a },
	{ "[1.6] asm deviceman open (ASM_DEVICEMAN_Open)", asmTest1_5 },
	{ "[1.7] asm deviceman update mso (ASM_DEVICEMAN_UpdateMediaSelectionObject)", asmTest1_6 },
	{ "[1.8] asm deviceman prepare (ASM_DEVICEMAN_Prepare)", asmTest1_7 },
	{ "[1.9] asm deviceman run (ASM_DEVICEMAN_Run)", asmTest1_8 },
	{ "[1.10] asm deviceman register for signal clbk", asmTest1_9 },
	{ "[1.11] asm deviceman send rules signal", asmTest1_10 },
	{ "[1.11a] asm deviceman send corrupted splice (wrong encoding and version) signal", asmTest1_11a },
	{ "[1.11b] asm deviceman send corrupted rules (wrong data_format) signal", asmTest1_11e },
	{ "[1.11c] asm deviceman send corrupted splice (no avail_id) signal", asmTest1_11f },
	{ "[1.11d] asm deviceman send corrupted splice null (wrong command type) signal", asmTest1_11g },
	{ "[1.13] asm deviceman send splice null signal", asmTest1_11b },
	{ "[1.14] asm deviceman send splice signal", asmTest1_11 },
	{ "[1.15] asm deviceman send campaign rules signal", asmTest1_11d },
	{ "[1.16] asm deviceman unregister for signal clbk", asmTest1_12 },
	/* register for "wrong" callback that will not release buffer */
	{ "[1.17] asm deviceman register for wrong signal clbk", asmTest1_9a},
	{ "[1.18] asm deviceman send rules signal", asmTest1_11c },
	{ "[1.19] asm deviceman unregister for wrong signal clbk", asmTest1_12},
	/* release buffer with wrong NULL parameter */
	{ "[1.20] asm deviceman release signal buffer with error parameter NULL", asmTest1_21 },
	{ "[1.21] asm deviceman stop (ASM_DEVICEMAN_Stop)", asmTest1_13 },
	/* send signal to suspended session */
	{ "[1.21a] asm deviceman register for signal clbk", asmTest1_9},
	{ "[1.21b] asm deviceman send rules signal to suspended session", asmTest1_10a},
	{ "[1.21c] asm deviceman unregister for signal clbk", asmTest1_12},
	{ "[1.22] asm deviceman free (ASM_DEVICEMAN_Free)", asmTest1_14 },
	{ "[1.23] asm deviceman close (ASM_DEVICEMAN_Close)", asmTest1_15 },
	{ "[1.24] asm deviceman destroy session start", asmTest1_16},
	{ "[1.25] asm deviceman destroy session notified", asmTest1_16a},
	/* release signal buffer */
	{ "[1.26] asm deviceman release signal buffer", asmTest1_22 },
	{ "[1.27] asm deviceman unreg listener mso (ASM_DEVICEMAN_UnRegisterListenerMso)", asmTest1_17 },
	{ "[1.28] asm deviceman unreg activity listener (ASM_DEVICEMAN_UnRegisterActivityResponseListener)", asmTest1_18 },
	{ "[1.29] deviceman without session START. asm deviceman reg listener mso (ASM_DEVICEMAN_RegisterListenerMso)", asmTest1_2 },
	{ "[1.30] asm deviceman reg activity listener (ASM_DEVICEMAN_RegisterActivityResponseListener)", asmTest1_3 },
	{ "[1.31] asm deviceman open (ASM_DEVICEMAN_Open)", asmTest1_5 },
	{ "[1.32] asm deviceman update mso (ASM_DEVICEMAN_UpdateMediaSelectionObject)", asmTest1_6 },
	{ "[1.33] asm deviceman prepare (ASM_DEVICEMAN_Prepare)", asmTest1_7 },
	{ "[1.34] asm deviceman run (ASM_DEVICEMAN_Run)", asmTest1_8 },
	{ "[1.35] asm deviceman stop (ASM_DEVICEMAN_Stop)", asmTest1_13 },
	{ "[1.36] asm deviceman free (ASM_DEVICEMAN_Free)", asmTest1_14 },
	{ "[1.37] asm deviceman close (ASM_DEVICEMAN_Close)", asmTest1_15 },
	{ "[1.38] Terminate ASM session API", asmTest1_20},
	{ "[1.39] asm deviceman unreg listener mso (ASM_DEVICEMAN_UnRegisterListenerMso)", asmTest1_17 },
	{ "[1.40] deviceman without session END. asm deviceman unreg activity listener (ASM_DEVICEMAN_UnRegisterActivityResponseListener)", asmTest1_18 },
	{ "[1.41] asm deviceman term (ASM_DEVICEMAN_Term)", asmTest1_19 },
	{ "[1.99] asm deviceman test term", asmTest1_99 }
};
static ASMLIB_SD_CLIENT_ID  test_client_handle;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void asmTest1_0(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_0");

	ASM_TEST_LOG_FN_ENTRY();

	EXPECTED_SPLICE_OUT_PTS1=i32_to_xint64_t(0,4113124);
	EXPECTED_SPLICE_IN_PTS1=i32_to_xint64_t(0,5013124);
	ASM_TEST_TRY(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION, &DestLoc));
  return;
}
/*===========================================================================*/
static void asmTest1_1(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_1");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Init());
  return;
}
/*===========================================================================*/
static void asmTest1_2(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_2");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_RegisterListenerMso(asmTest1_ListenerMSO));
  return;
}
/*===========================================================================*/
static void asmTest1_3(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_3");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_RegisterActivityResponseListener(asmTest1_ListenerActivityResponse));
  return;
}
/*===========================================================================*/
static void asmTest1_4(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_4");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_Init());
  return;
}

static void asmTest1_4a(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_4a");

	ASM_TEST_LOG_FN_ENTRY();

	asmTest1_CreateAndAttachLiveSession(); 
  return;
}

/*===========================================================================*/
static void asmTest1_5(void)
{

	DIAG_DECLARE_FUNCTION("asmTest1_5");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Open(H_mc,
		                             MCM_MEDIACONN_HANDLE_INVALID,
                                 MC_Type,
                                 SrcLoc,
                                 DestLoc));  
  return;
}
/*===========================================================================*/
static void asmTest1_6(void)
{
	uint32_t rules_pid = 1003U;
	uint32_t splice_pid = 1004U;
	
  

  DIAG_DECLARE_FUNCTION("asmTest1_6");
  ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&Sci_mso_handle,  rules_pid, splice_pid));

  ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(H_mc, Sci_mso_handle));
  return;
}
/*===========================================================================*/
static void asmTest1_7(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_7");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(H_mc, ASM_DEVICEMAN_ActivityPrepareASM));
  asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);
  return;
}
/*===========================================================================*/
static void asmTest1_8(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_8");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Run(H_mc));
  asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);
  return;
}

static void asmTest1_9(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_9");

	ASM_TEST_LOG_FN_ENTRY();

    ASM_TEST_TRY(ASMLIB_SD_RegisterSignalingCallback(asmTest1_TestSignalingCallback,
	&test_client_handle));
  return;
}

static void asmTest1_9a(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_9a");

	ASM_TEST_LOG_FN_ENTRY();

    ASM_TEST_TRY(ASMLIB_SD_RegisterSignalingCallback(asmTest1_TestSignalingCallbackNotReleaseBuffer,
	&test_client_handle));
  return;
}

static void asmTest1_10(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_10");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignal());
	asmTest1_RequestSignalArrivedNotify(ASM_SESSION_EVENT_TYPE_RULES_EVENT,ASM_COMMON_STATUS_OK);
	
  return; 
}

static void asmTest1_11c(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11c");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(3U));
	asmTest1_RequestSignalArrivedNotify(ASM_SESSION_EVENT_TYPE_RULES_EVENT,ASM_COMMON_STATUS_OK);
	
  return; 
}

static void asmTest1_11d(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11d");

	ASM_TEST_LOG_FN_ENTRY();

	/* campaign rules */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(204U));
	asmTest1_RequestSignalArrivedNotify(ASM_SESSION_EVENT_TYPE_RULES_EVENT,ASM_COMMON_STATUS_OK);
	
  return; 
}

static void asmTest1_10a(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_10a");

	ASM_TEST_LOG_FN_ENTRY();
	
	printf("asmTest1_10a: send signal to suspended session");
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignal());
	ASM_TEST_Time_Delay(1U);
	
  return; 
}
static void asmTest1_11(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignal());
	asmTest1_RequestSignalArrivedNotify(ASM_SESSION_EVENT_TYPE_SPLICE_EVENT,ASM_COMMON_STATUS_OK);
	ASM_TEST_Time_Delay(10U);
	asmTest1_RequestSignalArrivedNotify(ASM_SESSION_EVENT_TYPE_SPLICE_EVENT,ASM_COMMON_STATUS_OK);
  return;
}
static void asmTest1_11a(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11a");

	ASM_TEST_LOG_FN_ENTRY();

	/* Send splice information with wrong encoding packet and version */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(53U));
	ASM_TEST_Time_Delay(1U);
  return;
}
static void asmTest1_11b(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11b");

	ASM_TEST_LOG_FN_ENTRY();

	/* Send splice null signal */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(60U));
	ASM_TEST_Time_Delay(1U);
  return;
}
static void asmTest1_11e(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11e");

	ASM_TEST_LOG_FN_ENTRY();

	/* Send rules information with wrong data f0rmat */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingRulesSignalNum(205U));
  return;
}

static void asmTest1_11f(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11f");

	ASM_TEST_LOG_FN_ENTRY();

	/* Send splice information with wrong avail_id */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(204U));
	ASM_TEST_Time_Delay(1U);
  return;
}

static void asmTest1_11g(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_11g");

	ASM_TEST_LOG_FN_ENTRY();

	/* Send splice null information with wrong command type */
	ASM_TEST_TRY (SFM_TEST_API_MPEG_TriggerSendingSpliceSignalNum(61U));
	ASM_TEST_Time_Delay(1U);
  return;
}

static void asmTest1_12(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_12");

	ASM_TEST_LOG_FN_ENTRY();

    ASM_TEST_TRY(ASMLIB_SD_UnRegisterSignalingCallback(test_client_handle));
  return;
}
/*===========================================================================*/
static void asmTest1_13(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_13");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Stop(H_mc));
  asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
                                                    ASM_DEVICEMAN_UNDEF);
  return;
}
/*===========================================================================*/
static void asmTest1_14(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_14");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Free(H_mc, ASM_DEVICEMAN_ActivityPrepareASM));
  asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);
  return;
}
/*===========================================================================*/
static void asmTest1_15(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_15");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Close(H_mc)); 
  return;
}
/*===========================================================================*/
static void asmTest1_16(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_16");

	ASM_TEST_LOG_FN_ENTRY();

 	ASM_CHECK_TRUE(LiveSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(LiveSession1, ASM_TEST1_SessionDestroyCallback, NULL));
  return;
}
/*===========================================================================*/

static void asmTest1_16a(void)
{
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

	DIAG_DECLARE_FUNCTION("asmTest1_16a");

	ASM_TEST_LOG_FN_ENTRY();

	notification.m_nStatus = ASM_COMMON_STATUS_FAILURE;

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,
		sizeof(notification), &notification);	

	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(notification.m_nStatus));

	LiveSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
	H_mc = 0U;
}
static void asmTest1_17(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_17");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_UnRegisterListenerMso(asmTest1_ListenerMSO));
  return;
}
/*===========================================================================*/
static void asmTest1_18(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_18");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_UnRegisterActivityResponseListener(asmTest1_ListenerActivityResponse));
  return;
}
/*===========================================================================*/
static void asmTest1_19(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_19");

	ASM_TEST_LOG_FN_ENTRY();

  ASM_TEST_TRY(ASM_DEVICEMAN_Term());
  return;
}

static void asmTest1_20(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_20");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_Terminate());
}

static void asmTest1_21(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_21");

	ASM_TEST_LOG_FN_ENTRY();

	printf("asmTest1_21: Start.");
	ASM_TEST_FAILURE(ASM_TEST1_ReleaseSDEventBuffer(NULL));
}

static void asmTest1_22(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_22");

	ASM_TEST_LOG_FN_ENTRY();

	printf("asmTest1_22: Start. saved_p_event=0x%p",saved_p_event);
	ASM_TEST_TRY(ASM_TEST1_ReleaseSDEventBuffer(saved_p_event));
	saved_p_event = NULL;
}


/*===========================================================================*/
static void asmTest1_99(void)
{
	DIAG_DECLARE_FUNCTION("asmTest1_99");
	
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (SrcLoc));
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (DestLoc));
  return;
}

/*===========================================================================*/
void ASM_TEST_addSuite_1(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_1, asmTestSuiteCleanup_1); //== null
    
	if (numOfTests == ALL_SUITE_TESTS){
		for (i=0; i<(sizeof(asmTestSuiteTestsArray_1)/sizeof(asmTestSuiteTestsArray_1[0])); i++){
            CU_add_test(pSuite, asmTestSuiteTestsArray_1[i].pName, asmTestSuiteTestsArray_1[i].pTestFunc);
		}
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_1[testNumber].pName, asmTestSuiteTestsArray_1[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_1(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_1(void)
{
	return 0; /* SUCCESS */
}
/*===========================================================================*/
static void asmTest1_ListenerMSO(MCM_MEDIACONN_HANDLE h_media_connection,
                             SYSTEMOBJECT_TYPE mso_type,
                             SYSTEM_STATUS mso_status,
                             SYSTEMOBJECT_HANDLE mso_handle)
{

	SYSTEM_STATUS status;
  ASM_TEST_UPDATE_MSO_DATA update_mso_data;

  DIAG_DECLARE_FUNCTION("asmTest1_ListenerMSO");

  update_mso_data.h_media_connection = h_media_connection;
  update_mso_data.object_handle = mso_handle;
  
	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_UpdateMSO_CALLED,
		(void*)&update_mso_data, sizeof(update_mso_data));
	
	if (SYSTEM_STATUS_IS_OK(status)) {
		  ASM_TEST_LOG_LOW_REPORT_1("called with status 0x%x\n", mso_status);
    status = SYSINIT_STATUS_OK;
	}
	else {
		ASM_TEST_LOG_ERROR_0("~~~~ ASM_TEST_SYSTEMITC_API_PostEvent failed ~~~~~");
	}

  return;
}
/*===========================================================================*/
static void asmTest1_ListenerActivityResponse(MCM_MEDIACONN_HANDLE h_media_connection,
                                                MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                ASM_DEVICEMAN_Activity activity,
                                                SYSTEM_STATUS status)
{
  ASM_TEST_ACTIVITY_RESPONSE_DATA activity_response_data;

  DIAG_DECLARE_FUNCTION("asmTest1_ListenerActivityResponse");

  activity_response_data.activity = activity;
  activity_response_data.activity_type = activity_type;
  
	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
		(void*)&activity_response_data, sizeof(activity_response_data));
	
	if (SYSTEM_STATUS_IS_OK(status)) {
		  ASM_TEST_LOG_LOW_REPORT_1("called with status 0x%x\n", status);
    status = SYSINIT_STATUS_OK;
	}
	else {
		ASM_TEST_LOG_ERROR_0("~~~~ ASM_TEST_SYSTEMITC_API_PostEvent failed ~~~~~");
	}

  return;
}
/*===========================================================================*/
/*static void asmTest1_RequestMCMMSONotification(void)
{
  ASM_TEST_UPDATE_MSO_DATA update_mso_data;
  bool scteRulesfound = false;
  bool scteSplicefound = false;
  uint32_t scteRulesPid = SYSTEMOBJECT_ESI_ESTPID_INVALID;
  uint32_t scteSplicePid = SYSTEMOBJECT_ESI_ESTPID_INVALID;
  
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_UpdateMSO_CALLED,
		sizeof(update_mso_data), &update_mso_data);


  ASM_TEST_TRY(asmTest1_CheckSCTEPIDFromSciObject(update_mso_data.object_handle,
                                                 &scteRulesfound,
                                                 &scteSplicefound,
                                                 &scteRulesPid,
                                                 &scteSplicePid));
  
  CU_ASSERT_EQUAL_FATAL(update_mso_data.h_media_connection, H_mc);
  CU_ASSERT_EQUAL_FATAL(scteRulesfound, true);
  CU_ASSERT_EQUAL_FATAL(scteSplicefound, true);
  CU_ASSERT_EQUAL_FATAL(scteRulesPid, 1003U);
  CU_ASSERT_EQUAL_FATAL(scteSplicePid, 1004U);
	printf("received notification of mso update. rules pid = %d, splice pid = %d\n", scteRulesPid, scteSplicePid);
}*/
/*===========================================================================*/
/*static SYSTEM_STATUS asmTest1_CheckSCTEPIDFromSciObject(SYSTEMOBJECT_HANDLE  mso_handle,
                                                 bool *pSCTERulesfound,
                                                 bool *pSCTESplicefound,
                                                 uint32_t *pSCTERulesPid,
                                                 uint32_t *pSCTESplicePid)
{
  SYSTEM_STATUS         status = SYSTEMOBJECT_STATUS_NOT_OK;
  uint32_t              num_child_objects = 0;
  uint32_t              i = 0;
  SYSTEMOBJECT_HANDLE   child_handle = SYSTEMOBJECT_HANDLE_INVALID;
  SYSTEMOBJECT_TYPE     child_type;
  uint32_t              stream_type;
    

  *pSCTERulesfound = false;
  *pSCTESplicefound = false;
  *pSCTERulesPid = SYSTEMOBJECT_ESI_ESTPID_INVALID;
  *pSCTESplicePid = SYSTEMOBJECT_ESI_ESTPID_INVALID; 

  // parse SCI obj 
  status = SYSTEMOBJECT_GetNumChildObjects(mso_handle, &num_child_objects);
  if (SYSTEM_STATUS_IS_OK(status))
  {
    //If no child object, we will not return error. just pSCTEfound = false
    for (i = 0; i < num_child_objects; i++)
    {
	    status = SYSTEMOBJECT_GetChildObjectHandle(mso_handle,
						                                       i,
						                                       &child_handle);
	    if ((!SYSTEM_STATUS_IS_OK(status)) ||
	        (child_handle == 0))
	    {
	      printf("failed to get child object. status = 0x%x, child_handle = %d\n",  status, child_handle);
        break;
	    }
      else
      {
	      // look for ESI child objects 
	      status = SYSTEMOBJECT_GetType(child_handle, &child_type);
	      if ((SYSTEM_STATUS_IS_OK(status)) &&
	          (child_type == SYSTEMOBJECT_TYPE_ESI))
	      {
	        //get elementary stream type
	        status = SYSTEMOBJECT_GetInteger(child_handle,
					                                 SYSTEMOBJECT_ESI_PROPID_I_TYPE,
					                                 &stream_type);
	        if (SYSTEM_STATUS_IS_OK(status))
	        {
		        switch (stream_type)
		        {

		          case SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_RULES:

			          *pSCTERulesfound = true;
	
			          status = SYSTEMOBJECT_GetInteger(child_handle,
							             SYSTEMOBJECT_ESI_PROPID_I_RULES_PID,
							             pSCTERulesPid);

			          if ((!SYSTEM_STATUS_IS_OK(status)) ||
			              (*pSCTERulesPid == SYSTEMOBJECT_ESI_ESTPID_INVALID))
			          {
			            printf("Invalid rules pid\n");
			          }
			          break;


		          case SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_SPLICE_INFO:

			          *pSCTESplicefound = true;

			          status = SYSTEMOBJECT_GetInteger(child_handle,
							             SYSTEMOBJECT_ESI_PROPID_I_SPLICE_INSERT_PID,
							             pSCTESplicePid);

			          if ((!SYSTEM_STATUS_IS_OK(status)) ||
			              (*pSCTESplicePid == SYSTEMOBJECT_ESI_ESTPID_INVALID))
			          {
			            printf("Invalid splice pid\n");
			          }
			          break;

		          default:
			          break;
		        } 
	        } 
	      }
      }
    }
  }


  if (!SYSTEM_STATUS_IS_OK(status))
  {
    *pSCTERulesfound = false;
    *pSCTESplicefound = false;
    *pSCTERulesPid = SYSTEMOBJECT_ESI_ESTPID_INVALID;
    *pSCTESplicePid = SYSTEMOBJECT_ESI_ESTPID_INVALID; 
  }
    
  return status;
}*/
/*===========================================================================*/
void asmTest1_RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity)
{
  ASM_TEST_ACTIVITY_RESPONSE_DATA activity_response_data;
  
  DIAG_DECLARE_FUNCTION("asmTest1_RequestMCMActivityNotification");

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
		sizeof(activity_response_data), &activity_response_data);
  
  CU_ASSERT_EQUAL_FATAL(activity_response_data.activity,activity);
  CU_ASSERT_EQUAL_FATAL(activity_response_data.activity_type, activity_type);
	ASM_TEST_LOG_LOW_REPORT_2("received notification of activity response. activity_type = %d, activity = %d", activity_type, activity);
}
static void asmTest1_RequestSignalArrivedNotify(ASM_SESSION_EVENT_TYPE signal_type,
                                                    SYSTEM_STATUS return_status)
{

  ASM_TEST_SIGNAL_ACTIVITY_RESPONSE_DATA signal_activity_response_data;
  DIAG_DECLARE_FUNCTION("asmTest1_RequestSignalArrivedNotify");
  
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SignalArrivedNotify_CALLED,
		sizeof(signal_activity_response_data), &signal_activity_response_data);

	ASM_TEST_LOG_LOW_REPORT_2("received notification of signal arrived. signal_type=%d, return_status=%x\n", 
		signal_activity_response_data.signal_type, signal_activity_response_data.return_status);

  CU_ASSERT_EQUAL_FATAL(signal_activity_response_data.signal_type,signal_type);
  CU_ASSERT_EQUAL_FATAL(signal_activity_response_data.return_status, return_status);
}
/*===========================================================================*/
static void asmTest1_CreateAndAttachLiveSession(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("asmTest1_CreateAndAttachLiveSession");

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_LIVE));

	ASMTestCreateServiceLocator(1, &SrcLoc);
	
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,SrcLoc));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	LiveSession1 = hSession;
	
	H_mc = 1U;

	ASM_CHECK_TRUE(LiveSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Attach(LiveSession1,H_mc ));	
}

static void asmTest1_TestSignalingCallback (ASMLIB_SD_CLIENT_ID  client_handle, ASMLIB_SD_EVENT_EXT *p_event)
{	
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
    ASMLIB_SD_SIGNALING_DATA_EXT       *p_signaling_data;
	bool is_valid_signal=true;
	ASM_TEST_SIGNAL_ACTIVITY_RESPONSE_DATA signal_response_data;
	
	DIAG_DECLARE_FUNCTION("asmTest1_TestSignalingCallback");

	ASM_ASSERT(p_event!=NULL);
	
	hSharedSession = p_event->hSharedSessionHandle;
	p_signaling_data = &(p_event->signaling_data_ext);
	ASM_ASSERT(p_signaling_data!=NULL);
	
	ASM_TEST_LOG_LOW_REPORT_3("Signal arrived. hSharedSession=%lu match_id=%d, type=%d", 
		hSharedSession, p_signaling_data->match_id, p_signaling_data->event_type_mask);
	ASMLIB_SD_PRINT_EXTERNAL_SIGNAL_DATA(p_signaling_data);
	/* check that signal is what we expect */
	switch (p_signaling_data->event_type_mask) {
		
	case ASM_SESSION_EVENT_TYPE_SPLICE_EVENT:
		
		/* splice out */
		if ((p_signaling_data->p_splice_event.point_type) == E_ASMLIB_SD_POINT_OUT_POINT) {
			ASM_TEST_LOG_LOW_REPORT_4("E_ASMLIB_SD_POINT_OUT_POINT splice_point_pts=[%ld, %lu] expected_pts=[%ld, %lu]", 
				xint64_t_high(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_low(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_high(&EXPECTED_SPLICE_OUT_PTS1),
				xint64_t_low(&EXPECTED_SPLICE_OUT_PTS1));
			if(xint64_t_cmp(p_signaling_data->p_splice_event.splice_point_pts,&EXPECTED_SPLICE_OUT_PTS1)!=0)
			{
				is_valid_signal=false;
				ASM_TEST_LOG_ERROR_0("E_ASMLIB_SD_POINT_OUT_POINT: splice_point_pts incorrect");
			}
			/* splice in */
		} else if ((p_signaling_data->p_splice_event.point_type) == E_ASMLIB_SD_POINT_IN_POINT) {
			ASM_TEST_LOG_LOW_REPORT_4("E_ASMLIB_SD_POINT_IN_POINT splice_point_pts=[%ld,%lu] expected_pts=[%ld,%lu]", 
				xint64_t_high(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_low(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_high(&EXPECTED_SPLICE_IN_PTS1),
				xint64_t_low(&EXPECTED_SPLICE_IN_PTS1));
			if(xint64_t_cmp((p_signaling_data->p_splice_event.splice_point_pts),&EXPECTED_SPLICE_IN_PTS1)!=0)
			{
				is_valid_signal=false;
				ASM_TEST_LOG_ERROR_0("E_ASMLIB_SD_POINT_IN_POINT: splice_point_pts incorrect");
			}
		} 
		else 
		{
			is_valid_signal=false;
			ASM_TEST_LOG_ERROR_0("bad signal type");
		}
		break;
		
	case ASM_SESSION_EVENT_TYPE_RULES_EVENT:
		/* rules */
		if((*(p_signaling_data->p_rules_event.payload_length)!=EXPECTED_RULES_LEN) 
			&& (*(p_signaling_data->p_rules_event.payload_length)!=EXPECTED_CAMPAIGN_RULES_LEN))
		{
			is_valid_signal=false;
			ASM_TEST_LOG_ERROR_0("ASM_SESSION_EVENT_TYPE_RULES_EVENT: incorrect payload_length");
		}
		else
		{
			/* direct rules */
			if((*(p_signaling_data->p_rules_event.payload_length))==EXPECTED_RULES_LEN) 
			{
				
				if(memcmp((p_signaling_data->p_rules_event.rules_payload),EXPECTED_RULES_PAYLOAD,*(p_signaling_data->p_rules_event.payload_length))!=0)
				{
					is_valid_signal=false;
					ASM_TEST_LOG_ERROR_0("ASM_SESSION_EVENT_TYPE_RULES_EVENT: incorrect rules payload");
				}
			}
			else	
			{
				/* campaign rules */
				if(memcmp((p_signaling_data->p_rules_event.rules_payload),EXPECTED_CAMPAIGN_RULES_PAYLOAD,*(p_signaling_data->p_rules_event.payload_length))!=0)
				{
					is_valid_signal=false;
					ASM_TEST_LOG_ERROR_0("ASM_SESSION_EVENT_TYPE_RULES_EVENT: incorrect campaign rules payload");
				}
			}
		}
		
	break;
	default:
		ASM_TEST_LOG_ERROR_0("bad signal type");
		break;
	}
	ASM_EXIT_POINT;
	/* notify DSD the we're done using the p_event pointer */
	status = ASMLIB_SD_FreeEvent(p_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));


	if (SYSTEM_STATUS_IS_OK(status)) 
	{
		/* expected status */
		status = ASM_COMMON_STATUS_OK;
	}
		
	if(is_valid_signal==false)
		status = ASM_COMMON_STATUS_FAILURE;
    signal_response_data.return_status = status;
	if(p_signaling_data)
		signal_response_data.signal_type = p_signaling_data->event_type_mask;
	else
		signal_response_data.signal_type = ASM_SESSION_EVENT_TYPE_UNDEF;
		
	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SignalArrivedNotify_CALLED,
		(void*)&signal_response_data, sizeof(signal_response_data));
	
	if (SYSTEM_STATUS_IS_OK(status)) {
		  ASM_TEST_LOG_LOW_REPORT_1("asmTest1_RequestSignalArrivedNotify called with status 0x%x\n", status);
		  status = SYSINIT_STATUS_OK;
	}
	else {
		ASM_TEST_LOG_LOW_REPORT_0("~~~~ ASSERT: ASM_TEST_SYSTEMITC_API_PostEvent failed ~~~~~\n");
	}
}

static void asmTest1_TestSignalingCallbackNotReleaseBuffer (ASMLIB_SD_CLIENT_ID  client_handle, ASMLIB_SD_EVENT_EXT *p_event)
{	
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
    ASMLIB_SD_SIGNALING_DATA_EXT       *p_signaling_data;
	bool is_valid_signal=true;
	ASM_TEST_SIGNAL_ACTIVITY_RESPONSE_DATA signal_response_data;
	
	DIAG_DECLARE_FUNCTION("asmTest1_TestSignalingCallbackNotReleaseBuffer");

	printf("asmTest1_TestSignalingCallbackNotReleaseBuffer: Start."); 

	ASM_ASSERT(p_event!=NULL);
	
	hSharedSession = p_event->hSharedSessionHandle;
	p_signaling_data = &(p_event->signaling_data_ext);
	ASM_ASSERT(p_signaling_data!=NULL);
	
	ASM_TEST_LOG_LOW_REPORT_3("Signal arrived. hSharedSession=%lu match_id=%d, type=%d", 
		hSharedSession, p_signaling_data->match_id, p_signaling_data->event_type_mask);
	ASMLIB_SD_PRINT_EXTERNAL_SIGNAL_DATA(p_signaling_data);
	/* check that signal is what we expect */
	switch (p_signaling_data->event_type_mask) {
		
	case ASM_SESSION_EVENT_TYPE_SPLICE_EVENT:
		
		/* splice out */
		if ((p_signaling_data->p_splice_event.point_type) == E_ASMLIB_SD_POINT_OUT_POINT) {
			ASM_TEST_LOG_LOW_REPORT_4("E_ASMLIB_SD_POINT_OUT_POINT splice_point_pts=[%ld, %lu] expected_pts=[%ld, %lu]", 
				xint64_t_high(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_low(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_high(&EXPECTED_SPLICE_OUT_PTS1),
				xint64_t_low(&EXPECTED_SPLICE_OUT_PTS1));
			/* splice in */
		} else if ((p_signaling_data->p_splice_event.point_type) == E_ASMLIB_SD_POINT_IN_POINT) {
			ASM_TEST_LOG_LOW_REPORT_4("E_ASMLIB_SD_POINT_IN_POINT splice_point_pts=%ld expected_pts=%ld", 
				xint64_t_high(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_low(p_signaling_data->p_splice_event.splice_point_pts),
				xint64_t_high(&EXPECTED_SPLICE_IN_PTS1),
				xint64_t_low(&EXPECTED_SPLICE_IN_PTS1));
		} 
		else 
		{
			is_valid_signal=false;
			ASM_TEST_LOG_ERROR_0("bad signal type");
		}
		break;
		
	case ASM_SESSION_EVENT_TYPE_RULES_EVENT:
		/* rules */
		break;
	default:
		ASM_TEST_LOG_ERROR_0("bad signal type");
		break;
	}
	ASM_EXIT_POINT;
	/* save buffer to release it later*/
	saved_p_event = p_event;
	printf("saved_p_event=0x%p",saved_p_event);

	if (SYSTEM_STATUS_IS_OK(status)) 
	{
		/* expected status */
		status = ASM_COMMON_STATUS_OK;
	}
		
	if(is_valid_signal==false)
		status = ASM_COMMON_STATUS_FAILURE;
    signal_response_data.return_status = status;
	if(p_signaling_data)
		signal_response_data.signal_type = p_signaling_data->event_type_mask;
	else
		signal_response_data.signal_type = ASM_SESSION_EVENT_TYPE_UNDEF;
		
	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SignalArrivedNotify_CALLED,
		(void*)&signal_response_data, sizeof(signal_response_data));
	
	if (SYSTEM_STATUS_IS_OK(status)) {
		  ASM_TEST_LOG_LOW_REPORT_1("asmTest1_RequestSignalArrivedNotify called with status 0x%x\n", status);
		  status = SYSINIT_STATUS_OK;
	}
	else {
		ASM_TEST_LOG_LOW_REPORT_0("~~~~ ASSERT: ASM_TEST_SYSTEMITC_API_PostEvent failed ~~~~~\n");
	}
}

static SYSTEM_STATUS ASM_TEST1_ReleaseSDEventBuffer(ASMLIB_SD_EVENT_EXT* p_event)
{
	return ASMLIB_SD_FreeEvent(p_event);
}

static void ASM_TEST1_SessionDestroyCallback (ASM_COMMON_SESSION_HANDLE hSession, 
									   SYSTEM_STATUS nStatus, 
									   void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

	notification.m_hSession = hSession;
	notification.m_nStatus = nStatus;
	notification.m_pUserData = pUserData;

	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,(void*)&notification, sizeof(notification));
}
