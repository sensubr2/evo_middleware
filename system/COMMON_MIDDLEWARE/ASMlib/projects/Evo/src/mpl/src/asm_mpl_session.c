/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/* Added the define DISABLE_RECORD_PLAYBACK_DEPENDENCY to resolve the record/playback  dependencies  */
#define DISABLE_RECORD_PLAYBACK_DEPENDENCY

/*Added the define DISABLE_SFM_DEPENDENCY to disable SFM dependency*/
//#define DISABLE_SFM_DEPENDENCY /*Moved to asm_libraies.mk*/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>
#include "systemutil_thread.h"
#include "systemobject_esi.h"
#include "systemobject_mssi.h"
#include "systemobject_sci.h"
#include "systemobject_sai.h"
#include "tuner.h"
#include "system_exception.h"

/* project include files */
#include "asm_debug.h"
#include "asm_event.h"
#include "asm_mpl_session.h"
#include "asmlib_mpl_api.h"
#include "asm_mpl_internal.h"
#include "asm_mpl_fsm.h"
#include "asm_mpl_data_storage.h"
#include "asm_mpl_index.h"
#include "asm_mpl_mfs.h"
#ifndef DISABLE_SFM_DEPENDENCY
#include "sfm_api_mpeg.h"
#endif
#include "atm_api.h"
#include "asmlib_common.h"
#ifdef ENABLE_ASM_TEST_TRIGGER
#include "asm_test.h"
#endif /*ENABLE_ASM_TEST_TRIGGER*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define ASM_MPL_SESSION_FLAG_SESSION_TYPE_ON		(0x01U)
#define ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON		(0x02U)
#define ASM_MPL_SESSION_FLAG_PCAT_OBJECT_ON			(0x04U)
#define ASM_MPL_SESSION_FLAG_SHREC_LOCATOR_ON		(0x08U)
#define ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON	(0x10U)
#define ASM_MPL_SESSION_FLAG_SFM_SESSION_ON			(0x20U)
#define ASM_MPL_SESSION_FLAG_RULES_PID_ON			(0x40U)
#define ASM_MPL_SESSION_FLAG_SPLICE_PID_ON			(0x80U)
#define ASM_MPL_SESSION_FLAG_IS_RESUMED				(0x100U)
#define ASM_MPL_SESSION_FLAG_IS_RUNNING				(0x200U)
#define ASM_MPL_SESSION_FLAG_VIDEO_PID_ON			(0x400U)
#define ASM_MPL_SESSION_FLAG_DATA_STORAGE_INDEX_OPEN (0x800U)
#define ASM_MPL_SESSION_FLAG_RB_SOURCE_ON			(0x1000U)
#define ASM_MPL_SESSION_FLAG_REG_INDEX_EVENTS_OPEN	(0x2000U)
#define ASM_MPL_SESSION_FLAG_SCI                    (0x4000U)

#define BITS_IN_BYTE                    ((uint8_t)(8))
#define BYTE_SHIFT                      (BITS_IN_BYTE)
#define SI_LOWER_NIBBLE_MASK		(0x0F)
#define SECTION_LENGTH_OFFSET           (1)
/* maximum length of the section filter configuration that can be set */
#define ASM_MPL_SECT_FILTER_CONFIG_LENGTH       12
/* If this flag is set then the filter would stop filtering after one section has been matched */
#define ASM_MPL_SECT_FILTER_CW_ONE_SHOT         0x01
/* Flag is set for tables where CRC fields are available, so that driver performs the CRC validation */
#define ASM_MPL_SECT_FILTER_CW_IS_CRC_REQUIRED  0x02
/*Rule and splice section request timeout is infinite*/
#define ASM_MPL_SECT_FILTER_REQ_TIMEOUT         0x00
/*Get section length by using section data, which is received from EVO*/
#define GET_SECTION_LENGTH( section ) \
                  ( ( ( section[SECTION_LENGTH_OFFSET] & SI_LOWER_NIBBLE_MASK ) << BYTE_SHIFT ) \
                  | ( section[SECTION_LENGTH_OFFSET + 1 ] ) )

typedef struct ASM_MPL_SESSION_PBAG_
{
    ASM_TYPES_SESSION_PBAG_HANDLE m_hPBag;
    uint32_t m_eFlags;
    ASM_TYPES_SESSION_TYPE m_eSessionType;
    SYSTEMLOCATOR_Handle m_hSourceLocator;
    PCAT_VIEW_OBJECT_ID m_nPCatObjectID;
    SYSTEMLOCATOR_Handle m_hShrecLocator;
    ASM_COMMON_SESSION_HANDLE    m_hRbSourceSession;
    SYSTEMOBJECT_HANDLE          m_hSCI;
}ASM_MPL_SESSION_PBAG;

typedef struct ASM_MPL_SESSION_DATA_
{
	ASM_COMMON_SESSION_HANDLE m_hSession;
	uint32_t m_eFlags;
	ASM_TYPES_SESSION_TYPE m_eSessionType;
	SYSTEMLOCATOR_Handle m_hSourceLocator;
	SYSTEMLOCATOR_Handle m_hServiceLocator; /* Source Locator for playback/RB Playback */
	PCAT_VIEW_OBJECT_ID m_nPCatObjectID;
	SYSTEMLOCATOR_Handle m_hShrecLocator;
	MCM_MEDIACONN_HANDLE m_hMediaConnection;
	ASM_FSM_INSTANCE_HANDLE m_hFsm;              	/* handle of finite state machine */
	ASM_SFM_SESSION_SECTION_LISTENER m_pSfmSectionListener;
	ASM_SFM_SESSION_STATE_LISTENER m_pSfmStateListener;
#ifndef DISABLE_SFM_DEPENDENCY
	ASM_SFM_SESSION_HANDLE m_hSfmSession;
#endif
	uint32_t m_nRulesPID;
	ASM_SFM_MPEG_UserDefinedSectionFilter m_RulesSectionFilter;
	ASM_SFM_SECTION_REQUEST_HANDLE m_hRulesRequest;
	uint32_t m_nSplicePID;
	ASM_SFM_MPEG_UserDefinedSectionFilter m_SpliceSectionFilter;
	ASM_SFM_SECTION_REQUEST_HANDLE m_hSpliceRequest;
	uint32_t m_nVideoPID;
	ASM_COMMON_SESSION_COMPLETION_CALLBACK m_pCallback;
	uint8_t* m_pUserData;
	bool							m_bDestroyIsRequested;
	bool							m_bSuspendRequested;
	bool							m_bStopRequested;
	ASM_INDEX_EVENT_CALLBACK		m_pIndexEventListener;
	ATM_COMMON_HANDLE				m_hEvaluationCursor;
	ASM_COMMON_SESSION_HANDLE		m_hSourceRBRecord;
	ASMLIB_SESSION_EXCEPTION_TYPE	m_eExceptionState;
	bool 							isMarkedSplice;
	xint64_t    					splicePositionMeasurement;  /* relevant only for record session */

}ASM_MPL_SESSION_DATA;

typedef struct ASM_MPL_SHARED_SESSION_
{
	ASM_SHARED_SESSION_HANDLE m_hSharedSession;
	uint32_t m_nSharingSessionsNumber;
	ATM_COMMON_HANDLE m_hContext;
	ATM_COMMON_CONTEXT_TYPE m_eContextType;
	ASM_COMMON_SESSION_HANDLE* m_phSharingSessions;
}ASM_MPL_SHARED_SESSION;

typedef struct ASM_MPL_SECTION_FILTER_REQ_
{
    uint8_t     control;
    uint32_t    timeout;
    uint8_t     value[ASM_MPL_SECT_FILTER_CONFIG_LENGTH];
    uint8_t     mask[ASM_MPL_SECT_FILTER_CONFIG_LENGTH];
    uint8_t     mode[ASM_MPL_SECT_FILTER_CONFIG_LENGTH];
} ASM_MPL_SECTION_FILTER_REQ_PARAMS;

typedef enum _ASM_SFM_INETRACTION_STATE
{
	E_ASM_SFM_INETRACTION_STATE_NONE,
	E_ASM_SFM_INETRACTION_STATE_CREATED,
	E_ASM_SFM_INETRACTION_STATE_ACTIVE,
	E_ASM_SFM_INETRACTION_STATE_SUSPENDED,
	E_ASM_SFM_INETRACTION_STATE_SUSPENDING,
	E_ASM_SFM_INETRACTION_STATE_CLOSING,
	E_ASM_SFM_INETRACTION_STATE_DESTROYING,

	E_ASM_SFM_INETRACTION_STATE_LAST
}ASM_SFM_INETRACTION_STATE;

typedef enum _ASM_SFM_INTERACTION_INPUT
{
	E_ASM_SFM_INTERACTION_INPUT_NONE,

	E_ASM_SFM_INTERACTION_INPUT_CREATE,
	E_ASM_SFM_INTERACTION_INPUT_ASSIGN_CONNECTION,
	E_ASM_SFM_INTERACTION_INPUT_SUSPEND,
	E_ASM_SFM_INTERACTION_INPUT_SUSPENDED,
	E_ASM_SFM_INTERACTION_INPUT_CLOSE,
	E_ASM_SFM_INTERACTION_INPUT_CLOSED,
	E_ASM_SFM_INTERACTION_INPUT_DESTROY,
	E_ASM_SFM_INTERACTION_INPUT_DESTROYED,

	E_ASM_SFM_INTERACTION_INPUT_LAST
}ASM_SFM_INTERACTION_INPUT;

typedef struct ASM_FSM_MSG_{
	ASM_COMMON_SESSION_HANDLE	m_hSession;
	ASM_SFM_INTERACTION_INPUT m_eInput;
}ASM_FSM_MSG;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

#define ASM_MPL_SFM_SESSION_MAX_BUFFER_SIZE (16U) /* Twice of max size of two MPEG-2 sections (for Splice and Rules info) in kilobytes */

/*****************************************************************************\
  \Variables
\*****************************************************************************/

ASM_DEFINE_LOGGING_ID

static SYSTEMUTIL_THR_Mutex_t 		ASM_MPL_Mutex;

static ASM_TYPES_SESSION_PBAG_HANDLE NextSessionHandle = 0U;

static ASM_SHARED_SESSION_HANDLE NextSharedSessionHandle = 0U;

static ASM_FSM_DEFINITION_HANDLE hAsmFsmDefinition;

static MEMMAN_API_MemoryPoolHandle* AsmMplMemoryPool = NULL;

static uint32_t AsmMplMaxSessions = 0U;

static uint32_t AsmMplMaxSharedSessions = 0U;

static uint32_t AsmMplSessionsInSharedSession = 0U;

static uint8_t *AsmMplSessionsPromoBuffer = NULL;

static uint32_t AsmMplSessionsPromoBufferSize = 0U;

static MEMMAN_API_Allocator* AsmMplPBagsAllocator = NULL;

static MEMMAN_API_Allocator* AsmMplSessionsAllocator = NULL;

static MEMMAN_API_Allocator* AsmMplSharedSessionsAllocator = NULL;

static MEMMAN_API_Allocator* AsmMplSessionsInSharedSessionAllocator = NULL;

static MEMMAN_API_Allocator* AsmMplSessionsPromoBufferAllocator = NULL;

static ASM_MPL_SESSION_PBAG* SessionPBags = NULL;

static ASM_MPL_SESSION_DATA* Sessions = NULL;

static ASM_MPL_SHARED_SESSION* SharedSessions = NULL;

static ASMLIB_SUBSCRIPTION_STATUS AsmMplSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;

static bool AsmMplSessionInitialized = false;

static bool enableLiveSessionStrategy = false;  /* this strategy is set by config file */
static bool enableRecordSessionStrategy = false;  /* this strategy is set by config file */
static bool enableRecordingAdsmartCuesOn = false;  /* this is set by config file */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ASM_MPL_Session_PBagGetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
	ASM_TYPES_SESSION_TYPE* peSessionType);

static SYSTEM_STATUS ASM_MPL_Session_PBagGetSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
	SYSTEMLOCATOR_Handle* phSourceLocator);

static SYSTEM_STATUS ASM_MPL_Session_PBagGetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
	PCAT_VIEW_OBJECT_ID* pnPCatObjectID);

static SYSTEM_STATUS ASM_MPL_Session_PBagGetShrec(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
	SYSTEMLOCATOR_Handle* phShrecLocator);

static SYSTEM_STATUS ASM_MPL_Session_PBagGetRbSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
													 ASM_COMMON_SESSION_HANDLE     *phRbRecordSession);

static SYSTEM_STATUS ASM_MPL_Session_FindPBag(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
	ASM_MPL_SESSION_PBAG** ppPBag);

static SYSTEM_STATUS ASM_MPL_Session_Initialize(ASM_MPL_SESSION_DATA* pSessionData);

static SYSTEM_STATUS ASM_MPL_Session_AllocateEntry(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_MPL_SESSION_DATA** ppSessionData);

static SYSTEM_STATUS ASM_MPL_Session_FindEntry(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_MPL_SESSION_DATA** ppSessionData);

static SYSTEM_STATUS ASM_MPL_Session_StoreSharedSessions(const ASM_MPL_SESSION_DATA* pSessionData);

static SYSTEM_STATUS ASM_MPL_Session_InitializeSharedSession(ASM_MPL_SHARED_SESSION* pSharedSession);

static SYSTEM_STATUS ASM_MPL_Session_FindSharedSessionEntry(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_MPL_SHARED_SESSION** ppSharedSession);

static SYSTEM_STATUS ASM_MPL_Session_RemoveFromSharedSession(ASM_COMMON_SESSION_HANDLE hSession,
	ASM_MPL_SHARED_SESSION* pSharedSession);

static SYSTEM_STATUS ASM_MPL_Session_AreShared(const ASM_MPL_SESSION_DATA* pFirstSessionData,
	const ASM_MPL_SESSION_DATA* pSecondSessionData, bool* pbShared);

static SYSTEM_STATUS ASM_MPL_Session_StoreSharedEntry(ASM_MPL_SHARED_SESSION* pSharedSessions,
	ASM_COMMON_SESSION_HANDLE hSession);

#ifndef DISABLE_SFM_DEPENDENCY
static SYSTEM_STATUS ASM_MPL_Session_FindEntryBySfmHandle(ASM_SFM_SESSION_HANDLE hSfmSession,
	ASM_MPL_SESSION_DATA** ppSessionData);
#endif

static SYSTEM_STATUS ASM_MPL_Session_HandleSFMStateChange(const ASM_STATE_CHANGE_DATA* pData);

static SYSTEM_STATUS ASM_MPL_Session_Release(ASM_COMMON_SESSION_HANDLE hSession);

static SYSTEM_STATUS ASM_MPL_SESSION_SendInput(const ASM_MPL_SESSION_DATA* pSessionData,
	ASM_SFM_INTERACTION_INPUT fsm_input, bool is_async,bool is_action );

static SYSTEM_STATUS ASM_MPL_Session_HandleFSMInput(const ASM_FSM_MSG* pMessage);

static SYSTEM_STATUS ASM_MPL_Session_InitFSM(const ASM_MPL_SESSION_DATA* pSessionData);

static SYSTEM_STATUS ASM_MPL_Session_PrepareEvaluationContext(ASM_MPL_SESSION_DATA* pSessionData);

static SYSTEM_STATUS ASM_MPL_Session_ReleaseEvaluationContext(ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_ProcessSCTE35SectiondataClbk(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest);

/* state machine actions */
static void ASM_MPL_Session_CreateSFMSession(ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_AssignSFMConnection(ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_SuspendSFMConnection(ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_SuspendedSFMConnection(ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_NotifySuspended(ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_CloseSFMConnection(ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_ClosedSFMConnection(const ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_DestroySFMSession(const ASM_MPL_SESSION_DATA* pSessionData);

static void ASM_MPL_Session_ReleaseSFMSession(ASM_MPL_SESSION_DATA* pSessionData);

static SYSTEM_STATUS ASM_MPL_Session_ApplyConfiguration(void);

static SYSTEM_STATUS ASM_MPL_SESSION_SuspendConnections(void);

static SYSTEM_STATUS ASM_MPL_SESSION_ResumeConnections(void);

static SYSTEM_STATUS ASM_MPL_Session_ProcessSciInfo(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMOBJECT_HANDLE hSciObject);

static void ASM_MPL_Session_SectionListener(ASM_SFM_SECTION_REQUEST_HANDLE hRequest,
                                            SYSTEM_STATUS nStatus,
                                            ASM_SFM_UserTag nUserTag,
                                            ASM_SFM_SECTION_HANDLE hSection);

static void ASM_MPL_Session_StateListener(ASM_COMMON_SESSION_HANDLE hSession,
                                          SYSTEM_STATUS nStatus);

static void ASM_MPL_Session_IndexEventListener(ASM_COMMON_SESSION_HANDLE hSession,
                                               ASM_INDEX_EVENT_TYPE eEventType,
                                               xint64_t nIndexTimeOffset,
                                               xint64_t nPacketNumber);

extern SYSTEM_STATUS ASMLIB_MPL_GetCurrentSubscriptionStatus(ASMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);
extern SYSTEM_STATUS ASMLIB_MPL_API_ReleaseInstance(uint32_t ad_instance_id);


/*****************************************************************************\
  \State machine
\*****************************************************************************/

static ASM_FSM_ENTRY ASM_SFM_Interaction[] = {
	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_NONE,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_CREATE,			/* input */
			  E_ASM_SFM_INETRACTION_STATE_CREATED,			/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_CreateSFMSession),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_CREATED,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_ASSIGN_CONNECTION,	/* input */
			  E_ASM_SFM_INETRACTION_STATE_ACTIVE,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_AssignSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_ACTIVE,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_SUSPEND,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_SUSPENDING,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_SuspendSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_ACTIVE,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_DESTROY,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_SUSPENDING,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_SuspendSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_SUSPENDING,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_SUSPENDED,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_SUSPENDED,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_SuspendedSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_SUSPENDED,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_SUSPEND,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_SUSPENDED,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_SuspendedSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_CREATED,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_SUSPEND,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_CREATED,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_NotifySuspended),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_CLOSING,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_SUSPEND,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_CLOSING,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_NotifySuspended),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_DESTROYING,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_SUSPEND,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_DESTROYING,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_NotifySuspended),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_SUSPENDED,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_ASSIGN_CONNECTION,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_ACTIVE,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_AssignSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_SUSPENDED,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_CLOSE,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_CLOSING,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_CloseSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_SUSPENDED,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_DESTROY,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_CLOSING,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_CloseSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_CLOSING,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_CLOSED,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_CREATED,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_ClosedSFMConnection),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_CREATED,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_DESTROY,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_DESTROYING,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_DestroySFMSession),		/* action */

	ASM_FSM_E(E_ASM_SFM_INETRACTION_STATE_DESTROYING,				/* current state */
			  E_ASM_SFM_INTERACTION_INPUT_DESTROYED,				/* input */
			  E_ASM_SFM_INETRACTION_STATE_NONE,				/* new state */
			  (ASM_FSM_ACTION)ASM_MPL_Session_ReleaseSFMSession)		/* action */

};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Init(SYSTEMUTIL_CTX_Context hContext,
								   MEMMAN_API_MemoryPoolHandle* phMemoryPool)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;
	ASM_FSM_DEFINITION_INFO fsm_info;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Init");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		ASM_LOG_LOW_REPORT_0("Initialise ASM MPL Session..");

		NextSessionHandle = 0U;
		NextSharedSessionHandle = 0U;

		status = SYSTEMUTIL_THR_MutexInit (&ASM_MPL_Mutex, NULL, hContext);
		ASM_ERR_OK_GO(status);

		status = ASM_MPL_Lock(&bLocked);
		ASM_ERR_OK_GO(status);

		AsmMplMemoryPool = phMemoryPool;

		status = ASM_MPL_Session_ApplyConfiguration();
		ASM_ERR_OK_GO(status);

		for (i=0U; i<AsmMplMaxSessions; i++)
		{
			SessionPBags[i].m_hPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
			SessionPBags[i].m_eFlags = 0U;
		}

		for (i=0U; i<AsmMplMaxSessions; i++)
		{
			status = ASM_MPL_Session_Initialize(Sessions+i);
			ASM_ERR_OK_GO(status);
		}

		for (i=0U; i<AsmMplMaxSharedSessions; i++)
		{
			status = ASM_MPL_Session_InitializeSharedSession(SharedSessions+i);
			ASM_ERR_OK_GO(status);
		}

		status = ASM_FSM_Init(phMemoryPool);
		ASM_ERR_OK_GO(status);

		/* initialize FSM definition info structure */
		fsm_info.entries = ASM_SFM_Interaction;
		fsm_info.num_entries = (uint16_t) NELEMENTS(ASM_SFM_Interaction);
		fsm_info.timeouts = NULL;
		fsm_info.num_timeouts = 0u;

		status = ASM_FSM_CreateDefinition (&fsm_info, &hAsmFsmDefinition);
		ASM_ERR_OK_GO(status);

#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
		status = ASM_MPL_DATA_STORAGE_Init(hContext,phMemoryPool);
		ASM_ERR_OK_GO(status);

		status = ASM_MPL_INDEX_Init(hContext,phMemoryPool);
		ASM_ERR_OK_GO(status);

		status = ASM_MPL_MFS_Init();
		ASM_ERR_OK_GO(status);
#endif

#ifndef DISABLE_SFM_DEPENDENCY
		status = SFM_API_Init();
		ASM_ERR_OK_GO(status);
#endif

		status = ATM_API_Init();
		ASM_ERR_OK_GO(status);

		AsmMplSubscriptionStatus = E_ASMLIB_SUBSCRIPTION_STATUS_UNKNOWN;
		status = ASMLIB_MPL_GetCurrentSubscriptionStatus(&AsmMplSubscriptionStatus);
		ASM_ERR_OK_GO(status);

		AsmMplSessionInitialized = true;
	}

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Term(void)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Term");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == true)
	{
		ASM_LOG_LOW_REPORT_0("Terminate ASM MPL Session..");
		AsmMplSessionInitialized = false;

		if((AsmMplMemoryPool == NULL) || (AsmMplSessionsInSharedSessionAllocator == NULL) ||
			(AsmMplPBagsAllocator == NULL) || (AsmMplSessionsAllocator == NULL) || (AsmMplSharedSessionsAllocator == NULL) ||
			(SharedSessions == NULL) || (SessionPBags == NULL) || (Sessions == NULL))
		{
			status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		}
		ASM_ERR_OK_GO(status);

		status = ASM_MPL_Lock(&bLocked);

		if(!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_ERROR_1("ASM_MPL_Lock finished with status = 0x%x", status);
		}

		/*free memory and destroy allocators*/
		for(i=0U; i<AsmMplMaxSharedSessions; i++)
		{
			if(SharedSessions[i].m_phSharingSessions== NULL)
			{
				status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
				ASM_ERR_OK_GO(status);
			}
			else
			{
				status = MEMMAN_API_FreeElementP(AsmMplMemoryPool, AsmMplSessionsInSharedSessionAllocator,
					SharedSessions[i].m_phSharingSessions);
				SharedSessions[i].m_phSharingSessions = NULL;
			}
		}
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

		temp_status = MEMMAN_API_DestroyAllocatorP(AsmMplMemoryPool, AsmMplSessionsInSharedSessionAllocator);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		temp_status = MEMMAN_API_FreeElementP(AsmMplMemoryPool, AsmMplSharedSessionsAllocator, SharedSessions);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		temp_status = MEMMAN_API_DestroyAllocatorP(AsmMplMemoryPool, AsmMplSharedSessionsAllocator);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		temp_status = MEMMAN_API_FreeElementP(AsmMplMemoryPool, AsmMplSessionsAllocator, Sessions);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		temp_status = MEMMAN_API_DestroyAllocatorP(AsmMplMemoryPool, AsmMplSessionsAllocator);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		temp_status = MEMMAN_API_FreeElementP(AsmMplMemoryPool, AsmMplPBagsAllocator, SessionPBags);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		temp_status = MEMMAN_API_DestroyAllocatorP(AsmMplMemoryPool, AsmMplPBagsAllocator);
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}


		AsmMplSessionsInSharedSessionAllocator = NULL;
		AsmMplSharedSessionsAllocator = NULL;
		AsmMplSessionsAllocator = NULL;
		AsmMplPBagsAllocator = NULL;
		SharedSessions = NULL;
		Sessions = NULL;
		SessionPBags = NULL;

		temp_status = ATM_API_Term();
		if(!SYSTEM_STATUS_IS_OK(temp_status))
		{
			ASM_LOG_ERROR_1("ATM_API_Term finished with status = 0x%x", temp_status);
		}
#ifndef DISABLE_SFM_DEPENDENCY
/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
		temp_status = SFM_API_Term();
		if(!SYSTEM_STATUS_IS_OK(temp_status))
		{
			ASM_LOG_ERROR_1("SFM_API_Term finished with status = 0x%x", temp_status);
		}
#endif
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
temp_status = ASM_MPL_DATA_STORAGE_Term();
	if(!SYSTEM_STATUS_IS_OK(temp_status))
	{
		ASM_LOG_ERROR_1("ASM_MPL_DATA_STORAGE_Term finished with status = 0x%x", temp_status);
	}

	temp_status = ASM_MPL_INDEX_Term();
	if(!SYSTEM_STATUS_IS_OK(temp_status))
	{
		ASM_LOG_ERROR_1("ASM_MPL_INDEX_Term finished with status = 0x%x", temp_status);
	}

	temp_status = ASM_MPL_MFS_Term();
	if(!SYSTEM_STATUS_IS_OK(temp_status))
	{
		ASM_LOG_ERROR_1("ASM_MPL_MFS_Term finished with status = 0x%x", temp_status);
	}
#endif
		/* destroy the FSM definition */
		temp_status = ASM_FSM_DestroyDefinition(hAsmFsmDefinition);
		if(!SYSTEM_STATUS_IS_OK(temp_status))
		{
			ASM_LOG_ERROR_1("ASM_FSM_DestroyDefinition finished with status = 0x%x", temp_status);
		}

		temp_status = ASM_FSM_Term();
		if(!SYSTEM_STATUS_IS_OK(temp_status))
		{
			ASM_LOG_ERROR_1("ASM_FSM_Term finished with status = 0x%x", temp_status);
		}

		temp_status = ASM_MPL_Unlock(&bLocked, &temp_status);
		if(!SYSTEM_STATUS_IS_OK(temp_status))
		{
			ASM_LOG_ERROR_1("ASM_MPL_Unlock finished with status = 0x%x", temp_status);
		}

		temp_status = SYSTEMUTIL_THR_MutexDestroy(&ASM_MPL_Mutex);
		if(!SYSTEM_STATUS_IS_OK(temp_status))
		{
			ASM_LOG_ERROR_1("SYSTEMUTIL_THR_MutexDestroy finished with status = 0x%x", temp_status);
		}


	}
ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &temp_status);

	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = temp_status;
	}
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagCreate(ASM_TYPES_SESSION_PBAG_HANDLE* phSessionPBag)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagCreate");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(phSessionPBag == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*phSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	status = ASM_MPL_Session_FindPBag(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, &pPBag);
	ASM_ERR_OK_GO(status);

	pPBag->m_hPBag = NextSessionHandle;
	NextSessionHandle++;
	pPBag->m_eFlags = 0U;
	*phSessionPBag = pPBag->m_hPBag;

ASM_EXIT_POINT
	if(phSessionPBag != NULL)
	{
		ASM_LOG_LOW_REPORT_2("created handle = %d, status = 0x%x", *phSessionPBag, status);
	}
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
												 ASM_TYPES_SESSION_TYPE eSessionType)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagSetSessionType");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eSessionType > E_ASM_TYPES_SESSION_TYPE_UNDEF, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(eSessionType < E_ASM_TYPES_SESSION_TYPE_LAST, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	ASM_LOG_LOW_REPORT_2("hSessionPBag=0x%x, session type = %d",hSessionPBag,eSessionType);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	pPBag->m_eSessionType = eSessionType;
	pPBag->m_eFlags |= ASM_MPL_SESSION_FLAG_SESSION_TYPE_ON;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											SYSTEMLOCATOR_Handle hSourceLocator)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;
	SYSTEMLOCATOR_Handle hCloneLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagSetSource");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_LOG_LOW_REPORT_2("hSessionPBag=0x%x, hSourceLocator = 0x%x",hSessionPBag,hSourceLocator);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	status = SYSTEMLOCATOR_Clone(hSourceLocator, &hCloneLocator);
	ASM_ERR_OK_GO(status);

	pPBag->m_hSourceLocator = hCloneLocator;
	pPBag->m_eFlags |= ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											   PCAT_VIEW_OBJECT_ID nPCatObjectID)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagSetPCatEntry");

#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
    ASM_LOG_FN_ENTRY();
	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_LOG_LOW_REPORT_2("hSessionPBag=0x%x, nPCatObjectID = 0x%x",hSessionPBag,nPCatObjectID);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	pPBag->m_nPCatObjectID = nPCatObjectID;
	pPBag->m_eFlags |= ASM_MPL_SESSION_FLAG_PCAT_OBJECT_ON;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetShrec(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										   SYSTEMLOCATOR_Handle hShrecLocator)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;
	SYSTEMLOCATOR_Handle hCloneLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagSetShrec");

#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
	ASM_LOG_FN_ENTRY();
	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hShrecLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	status = SYSTEMLOCATOR_Clone(hShrecLocator, &hCloneLocator);
	ASM_ERR_OK_GO(status);

	pPBag->m_hShrecLocator = hCloneLocator;
	pPBag->m_eFlags |= ASM_MPL_SESSION_FLAG_SHREC_LOCATOR_ON;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetRbSource(ASM_TYPES_SESSION_PBAG_HANDLE  hSessionPBag,
											  ASM_COMMON_SESSION_HANDLE	     hRbRecordSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagSetRbSource");

#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
	ASM_LOG_FN_ENTRY();
	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hRbRecordSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	pPBag->m_hRbSourceSession = hRbRecordSession;
	pPBag->m_eFlags |= ASM_MPL_SESSION_FLAG_RB_SOURCE_ON;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_UpdateLiveSessionSCI(ASM_COMMON_SESSION_HANDLE hSession, SYSTEMOBJECT_HANDLE hSCI)
{
    SYSTEM_STATUS        status = ASM_COMMON_STATUS_OK;
    ASMLIB_SESSION_TYPE  eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

    DIAG_DECLARE_FUNCTION("ASM_SESSION_UpdateLiveSessionSCI");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_2("Update Live Session SCI for hSession=0x%x, hSCI = 0x%x",hSession,hSCI);

    if ((ASM_COMMON_SESSION_STATUS_OK == ASMLIB_MPL_API_GetSessionType(hSession, &eSessionType)) && (E_ASMLIB_SESSION_TYPE_LIVE == eSessionType))
    {
        uint32_t    serviceStatus;

        status = SYSTEMOBJECT_GetInteger(hSCI, SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, &serviceStatus);
        if ((SYSTEM_STATUS_IS_OK(status)) && (SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE == serviceStatus))
        {
            status= ASM_MPL_Session_ProcessSciInfo(hSession,hSCI);
        }
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagSetSCISystemObject(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag, SYSTEMOBJECT_HANDLE hSCI)
{
    SYSTEM_STATUS         status = ASM_COMMON_SESSION_STATUS_OK;
    bool                  bLocked = false;
    ASM_MPL_SESSION_PBAG  *pPBag = NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagSetSCISystemObject");
    ASM_LOG_FN_ENTRY();
    ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
    ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_LOG_LOW_REPORT_2("hSessionPBag=0x%x, hSCI = 0x%x",hSessionPBag,hSCI);

    status = ASM_MPL_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
    ASM_ERR_OK_GO(status);

    status = SYSTEMOBJECT_Clone(hSCI, &pPBag->m_hSCI);
    ASM_ERR_OK_GO(status);

    pPBag->m_eFlags |= ASM_MPL_SESSION_FLAG_SCI;

ASM_EXIT_POINT
    (void)ASM_MPL_Unlock(&bLocked, &status);
    ASM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASM_MPL_Session_PBagGetSCISystemObject(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag, SYSTEMOBJECT_HANDLE *hSCI)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
    ASM_MPL_SESSION_PBAG* pPBag = NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagGetSCISystemObject");
    ASM_LOG_FN_ENTRY();
    ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
    ASM_ERR_CHECK_RAISE(hSCI != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
    ASM_ERR_OK_GO(status);

    if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_SCI)
    {
        *hSCI = pPBag->m_hSCI;
    }
    else
    {
        status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
    }

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return status;
}


/*===========================================================================*/
static SYSTEM_STATUS ASM_MPL_Session_PBagGetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
														ASM_TYPES_SESSION_TYPE* peSessionType)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagGetSessionType");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	if((peSessionType == NULL) || (hSessionPBag == ASM_TYPES_SESSION_PBAG_HANDLE_INVALID))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	*peSessionType = E_ASM_TYPES_SESSION_TYPE_UNDEF;
	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_SESSION_TYPE_ON)
	{
		*peSessionType = pPBag->m_eSessionType;
	}
	else
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASM_MPL_Session_PBagGetSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
												   SYSTEMLOCATOR_Handle* phSourceLocator)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagGetSource");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if((phSourceLocator == NULL) || (hSessionPBag == ASM_TYPES_SESSION_PBAG_HANDLE_INVALID))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	*phSourceLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON)
	{
		*phSourceLocator = pPBag->m_hSourceLocator;
	}
	else
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagGetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											   PCAT_VIEW_OBJECT_ID* pnPCatObjectID)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagGetPCatEntry");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if((pnPCatObjectID == NULL) || (hSessionPBag == ASM_TYPES_SESSION_PBAG_HANDLE_INVALID))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	*pnPCatObjectID = 0U;

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_PCAT_OBJECT_ON)
	{
		*pnPCatObjectID = pPBag->m_nPCatObjectID;
	}
	else
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagGetShrec(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
										   SYSTEMLOCATOR_Handle* phShrecLocator)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagGetShrec");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if((phShrecLocator == NULL) || (hSessionPBag == ASM_TYPES_SESSION_PBAG_HANDLE_INVALID))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	*phShrecLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_SHREC_LOCATOR_ON)
	{
		*phShrecLocator = pPBag->m_hShrecLocator;
	}
	else
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASM_MPL_Session_PBagGetRbSource(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
													 ASM_COMMON_SESSION_HANDLE	   *phRbRecordSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagGetSourceRBRecord");

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(phRbRecordSession != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	*phRbRecordSession = ASM_COMMON_SESSION_HANDLE_INVALID;

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_RB_SOURCE_ON)
	{
		*phRbRecordSession = pPBag->m_hRbSourceSession;
	}
	else
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_PBagDestroy(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_PBAG* pPBag = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PBagDestroy");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(hSessionPBag == ASM_TYPES_SESSION_PBAG_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindPBag(hSessionPBag, &pPBag);
	ASM_ERR_OK_GO(status);

	if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_SHREC_LOCATOR_ON)
	{
		status = SYSTEMLOCATOR_Delete(pPBag->m_hShrecLocator);
	}
	ASM_ERR_OK_GO(status);

	if(pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON)
	{
		status = SYSTEMLOCATOR_Delete(pPBag->m_hSourceLocator);
	}
	ASM_ERR_OK_GO(status);

	if (pPBag->m_eFlags & ASM_MPL_SESSION_FLAG_SCI)
	{
		status = SYSTEMOBJECT_Delete(pPBag->m_hSCI);
	}
	ASM_ERR_OK_GO(status);

	pPBag->m_eFlags = 0U;
	pPBag->m_hPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;

ASM_EXIT_POINT
	ASM_LOG_LOW_REPORT_2("destroyed hSessionPBag = %d, status = 0x%x", hSessionPBag, status);
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Lock(bool *pbLocked)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Lock");

	*pbLocked = false;

	status = SYSTEMUTIL_THR_MutexLock(&ASM_MPL_Mutex);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = true;
	}

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Unlock(bool *pbLocked, SYSTEM_STATUS* pStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Unlock");

	if(true == *pbLocked)
	{
		status = SYSTEMUTIL_THR_MutexUnlock(&ASM_MPL_Mutex);
	}

	if(SYSTEM_STATUS_IS_OK(status))
	{
		*pbLocked = false;
	}

	if((!SYSTEM_STATUS_IS_OK(status)) && SYSTEM_STATUS_IS_OK(*pStatus))
	{
		*pStatus = status;
	}
	return status;
}

static void ASM_MPL_Session_SectionListener (ASM_SFM_SECTION_REQUEST_HANDLE hRequest,
                                             SYSTEM_STATUS nStatus,
                                             ASM_SFM_UserTag nUserTag,
                                             ASM_SFM_SECTION_HANDLE hSection)
{
    ASM_EVENT_DATA eventData;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_SectionListener");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_4("hRequest=%d, nStatus = 0x%x, nUserTag = %lu, hSection = %d", hRequest, nStatus, nUserTag, hSection);

    eventData.sectionData.m_hRequest = hRequest;
    eventData.sectionData.m_nStatus = nStatus;
    eventData.sectionData.m_nUserTag = nUserTag;
    eventData.sectionData.m_hSection = hSection;

    status=ASM_SendMessage(E_ASM_EVENT_TYPE_SECTION_RECEIVED, &eventData, sizeof(eventData));
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return;
}


static void ASM_MPL_Session_StateListener (ASM_COMMON_SESSION_HANDLE hAsmSession,
                                           SYSTEM_STATUS nStatus)
{
    ASM_EVENT_DATA eventData;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_StateListener");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_2("hSession=%d, nStatus = 0x%x", hAsmSession, nStatus);
    eventData.stateData.m_hSession = hAsmSession;
    eventData.stateData.m_nStatus = nStatus;

    status=ASM_SendMessage(E_ASM_EVENT_TYPE_STATE_CHANGE_RECEIVED, &eventData, sizeof(eventData));
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return;
}

static void ASM_MPL_Session_IndexEventListener (ASM_COMMON_SESSION_HANDLE hSession,
                                                ASM_INDEX_EVENT_TYPE eEventType,
                                                xint64_t nIndexTimeOffset,
                                                xint64_t nPacketNumber)
{
    ASM_EVENT_DATA eventData;
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_IndexEventListener");
    ASM_LOG_FN_ENTRY();

    ASM_LOG_LOW_REPORT_6("hSession=%d, eventType=%d nIndexTimeOffset=[%ld,%lu], nPacketNumber=[%ld,%lu]",
                          hSession, eEventType, xint64_t_high(&nIndexTimeOffset), xint64_t_low(&nIndexTimeOffset),
                          xint64_t_high(&nPacketNumber), xint64_t_low(&nPacketNumber));

    eventData.indexData.hSession=hSession;
    eventData.indexData.eEventType=(uint32_t)eEventType;
    eventData.indexData.nIndexTimeOffset=nIndexTimeOffset;
    eventData.indexData.nPacketNumber=nPacketNumber;

    status=ASM_SendMessage(E_ASM_EVENT_TYPE_INDEX_RECEIVED, &eventData, sizeof(eventData));
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
    ASM_LOG_FN_EXIT(status);
    return;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSFMSectionData(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest,
                                                uint32_t *nSfmSectionLength,
                                                uint8_t **pSfmSectionData)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_FAILURE;
    uint16_t SectionLength = 0;
    uint8_t* hSection = NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_GetSFMSectionData");
    ASM_LOG_FN_ENTRY();
#ifndef DISABLE_SFM_DEPENDENCY
/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
    status = SFM_API_MPEG_GetSection(section_handle, nSfmSectionLength, pSfmSectionData);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = ASM_COMMON_SESSION_STATUS_FAILURE;
        ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
    }
    else
    {
        status = ASM_COMMON_SESSION_STATUS_OK;
    }
#else
    hSection = CORE_LockSISubTable(hSectionRequest);
    if(hSection != NULL)
    {
        *nSfmSectionLength = GET_SECTION_LENGTH(hSection);
        *pSfmSectionData = hSection;
        status = ASM_COMMON_SESSION_STATUS_OK;
    }
    CORE_UnlockSISubTable(hSectionRequest);
#endif

#ifdef ENABLE_ASM_TEST_TRIGGER
    /*Get Rule and Splice Section data*/
    status = ASM_TEST_SFM_API_MPEG_GetSection(hSectionRequest, nSfmSectionLength, pSfmSectionData);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = ASM_COMMON_SESSION_STATUS_FAILURE;
        ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
    }
    else
    {
        status = ASM_COMMON_SESSION_STATUS_OK;
    }
#endif /*ENABLE_ASM_TEST_TRIGGER*/

    ASM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_DeleteSFMSectionData(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest)
{
    SYSTEM_STATUS status;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_DeleteSFMSectionData");
    ASM_LOG_FN_ENTRY();

    if (hSectionRequest != ASM_SFM_SECTION_REQUEST_HANDLE_INVALID)
    {
#ifndef DISABLE_SFM_DEPENDENCY
 /*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
        status = SFM_API_MPEG_DeleteSection(section_handle);
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            status = ASM_COMMON_SESSION_STATUS_FAILURE;
            ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
        }
        else
        {
            status = ASM_COMMON_SESSION_STATUS_OK;
        }
#else
        if(CORE_FreeSubtableSections(hSectionRequest) != OK)
        {
            status = ASM_COMMON_SESSION_STATUS_FAILURE;
            ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
        }
        else
        {
            status = ASM_COMMON_SESSION_STATUS_OK;
        }
#endif

#ifdef ENABLE_ASM_TEST_TRIGGER
        /*Delete Rule and Splice section data*/
        status = ASM_TEST_SFM_API_MPEG_DeleteSection();
#endif /*ENABLE_ASM_TEST_TRIGGER*/
    }
    else
    {
        status = ASM_COMMON_SESSION_HANDLE_INVALID;
        ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Store_Ex(ASM_COMMON_SESSION_HANDLE hSession,
                                       ASM_TYPES_SESSION_PBAG_HANDLE hPBag)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Store_Ex");
    ASM_LOG_FN_ENTRY();

    status = ASM_MPL_Session_Store(hSession,
                                   hPBag,
                                   ASM_MPL_Session_SectionListener,
                                   ASM_MPL_Session_StateListener,
                                   ASM_MPL_Session_IndexEventListener);
    if(!SYSTEM_STATUS_IS_OK(status))
    {
        status = ASM_COMMON_SESSION_STATUS_FAILURE;
        ASM_LOG_ERROR_1("Failed ASM_MPL_Session_Store_Ex - status=0x%x",status);
    }

    ASM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Store(ASM_COMMON_SESSION_HANDLE hSession,
									ASM_TYPES_SESSION_PBAG_HANDLE hPBag,
									ASM_SFM_SESSION_SECTION_LISTENER pSectionListener,
									ASM_SFM_SESSION_STATE_LISTENER pStateListener,
									ASM_INDEX_EVENT_CALLBACK pIndexEventListener)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS tmpStatus = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	SYSTEMLOCATOR_Handle hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	SYSTEMLOCATOR_Handle hCloneLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	PCAT_VIEW_OBJECT_ID nPCatObjectID = 0U;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Store");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_AllocateEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);

	pSessionData->m_eFlags  = 0U;

	status = ASM_MPL_Session_PBagGetSessionType(hPBag, &pSessionData->m_eSessionType);
			/* session type is a critical parameter for any session */
	ASM_ERR_CHECK_RAISE(status != ASM_COMMON_SESSION_STATUS_NOT_FOUND, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_OK_GO(status);
	pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_SESSION_TYPE_ON;

	status = ASM_MPL_Session_PBagGetSource(hPBag, &hLocator);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMLOCATOR_Clone(hLocator, &hCloneLocator);
		ASM_ERR_OK_GO(status);
		pSessionData->m_hSourceLocator = hCloneLocator;
		pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON;
	}
	else
	{
		if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
		{
			/* source locator is a critical parameter for any live, record or playback session types */
			if((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) ||
				(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK) ||
				(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) ||
				(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
			{
				status = ASM_COMMON_SESSION_STATUS_NOT_READY;
			}
			else
			{
				status = ASM_COMMON_SESSION_STATUS_OK;
			}
		}
	}
	ASM_ERR_OK_GO(status);

	/* RB record source is excpected only for RB playback */
	if (pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK)
	{
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
		status = ASM_MPL_Session_PBagGetRbSource(hPBag, &(pSessionData->m_hSourceRBRecord));
		ASM_ERR_CHECK_RAISE(status != ASM_COMMON_SESSION_STATUS_NOT_FOUND, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
		ASM_ERR_OK_GO(status);
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
	}

	status = ASM_MPL_Session_PBagGetPCatEntry(hPBag,&pSessionData->m_nPCatObjectID);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		pSessionData->m_nPCatObjectID = nPCatObjectID;
		pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_PCAT_OBJECT_ON;
	}
	else
	{
		if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
		{
			/* PCAT entry id is not a critical parameter for now */
			status = ASM_COMMON_SESSION_STATUS_OK;
		}
	}
	ASM_ERR_OK_GO(status);

	hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	hCloneLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	status = ASM_MPL_Session_PBagGetShrec(hPBag, &hLocator);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = SYSTEMLOCATOR_Clone(hLocator, &hCloneLocator);
		ASM_ERR_OK_GO(status);
		pSessionData->m_hShrecLocator = hCloneLocator;
		pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_SHREC_LOCATOR_ON;
	}
	else
	{
		if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
		{
			/* shrec locator is a critical parameter for record session types */
			if(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
			{
				status = ASM_COMMON_SESSION_STATUS_NOT_READY;
			}
			else
			{
				status = ASM_COMMON_SESSION_STATUS_OK;
			}
		}
	}
	ASM_ERR_OK_GO(status);

    if(E_ASM_TYPES_SESSION_TYPE_LIVE == pSessionData->m_eSessionType)
    {
        SYSTEMOBJECT_HANDLE hSCI = SYSTEMOBJECT_HANDLE_INVALID;
        uint32_t    serviceStatus;

        status = ASM_MPL_Session_PBagGetSCISystemObject(hPBag, &hSCI);
        if(SYSTEM_STATUS_IS_OK(status))
        {
            status = SYSTEMOBJECT_GetInteger(hSCI, SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, &serviceStatus);
            if ((SYSTEM_STATUS_IS_OK(status)) && (SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE == serviceStatus))
            {
                status= ASM_MPL_Session_ProcessSciInfo(hSession,hSCI);
            }
        }
        else
        {
            /* The SCI SYSTEMOBJECT will only be present when the ASM session is not created at the time the VRM job was created */
            status= ASM_COMMON_SESSION_STATUS_OK;
        }
    }
    ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_StoreSharedSessions(pSessionData);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_PrepareEvaluationContext(pSessionData);

	/* we need SFM state machine only for Live or Record stream, which can supply SCTE35 information */
	if((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) ||
		(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
	{
		status = ASM_MPL_Session_InitFSM(pSessionData);
		ASM_ERR_OK_GO(status);

		pSessionData->m_pSfmSectionListener = pSectionListener;
		pSessionData->m_pSfmStateListener = pStateListener;
		status = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_CREATE, false,false);
		ASM_ERR_OK_GO(status);
	}

	if(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
	{
		pSessionData->m_pIndexEventListener = pIndexEventListener;
	}


	switch(pSessionData->m_eSessionType)
	{
	case E_ASM_TYPES_SESSION_TYPE_LIVE:
		ASM_LOG_MIL_DYNAMIC_LIVE_SUBST_SESSION_START(hSession);
		break;
	case E_ASM_TYPES_SESSION_TYPE_PLAYBACK:
		ASM_LOG_MIL_DYNAMIC_PLAY_SUBST_SESSION_START(hSession);
		break;
	case E_ASM_TYPES_SESSION_TYPE_RECORD:
		ASM_LOG_MIL_DYNAMIC_RECORD_SUBST_SESSION_START(hSession);
		break;
	case E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK:
		ASM_LOG_MIL_DYNAMIC_RB_PLAY_SUBST_SESSION_START(hSession);
		break;
	default:
		break;
	}

ASM_EXIT_POINT
	if((!SYSTEM_STATUS_IS_OK(status)) && (pSessionData != NULL))
	{
		if(pSessionData->m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE)
		{
			(void)ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_DESTROY, false,false);
		}

		(void)ASM_MPL_Session_FindSharedSessionEntry(hSession, &pSharedSession);

		if(pSharedSession != NULL)
		{
			(void)ASM_MPL_Session_RemoveFromSharedSession(hSession, pSharedSession);
		}

		if ( pSessionData->m_hSourceLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE)
		{
			tmpStatus = SYSTEMLOCATOR_Delete(pSessionData->m_hSourceLocator);
		}

		if ( pSessionData->m_hShrecLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE)
		{
			tmpStatus = SYSTEMLOCATOR_Delete(pSessionData->m_hShrecLocator);
		}
		(void)ASM_MPL_Session_Initialize(pSessionData);
	}

	(void)ASM_MPL_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Attach(ASM_COMMON_SESSION_HANDLE hSession,
									 MCM_MEDIACONN_HANDLE hMediaConnection)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Attach");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_LOG_LOW_REPORT_2("hSession=0x%x, hMediaConnection = 0x%x",hSession,hMediaConnection);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);

	pSessionData->m_hMediaConnection = hMediaConnection;
	pSessionData->m_eFlags |= ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON;

	/* preapre MSM interactions here */
	if (pSessionData->m_eSessionType==E_ASM_TYPES_SESSION_TYPE_PLAYBACK)
	{
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
		ASM_ERR_GO((pSessionData->m_eFlags&ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON)!=0U);
		status=ASM_MPL_DATA_STORAGE_OpenIndex(hSession,pSessionData->m_hMediaConnection);
		ASM_ERR_OK_GO(status);
		pSessionData->m_eFlags |= ASM_MPL_SESSION_FLAG_DATA_STORAGE_INDEX_OPEN;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
	}
	/*end*/

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Destroy(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_COMMON_SESSION_COMPLETION_CALLBACK pCallback,
									  void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Destroy");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_LOG_LOW_REPORT_1("Destroy MPL Session, hSession=0x%x",hSession);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);

	pSessionData->m_pCallback = pCallback;
	pSessionData->m_pUserData = pUserData;

	if((pSessionData->m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE) &&
		((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SFM_SESSION_ON) != 0u)
#ifndef DISABLE_SFM_DEPENDENCY
		&&(pSessionData->m_hSfmSession != ASM_SFM_SESSION_HANDLE_INVALID)
#endif
		)
	{
		pSessionData->m_bDestroyIsRequested = true;

		status  = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_DESTROY, true,false);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_RELEASE, &(pSessionData->m_hSession),sizeof(pSessionData->m_hSession));
		ASM_ERR_OK_GO(status);
	}

	if ((pSessionData->m_eSessionType==E_ASM_TYPES_SESSION_TYPE_PLAYBACK) && (pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_DATA_STORAGE_INDEX_OPEN))
	{
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
		status=ASM_MPL_DATA_STORAGE_CloseIndex(hSession);
		pSessionData->m_eFlags &= (~((uint32_t)ASM_MPL_SESSION_FLAG_DATA_STORAGE_INDEX_OPEN));
		ASM_ERR_OK_GO(status);
#else

             ASM_LOG_WARNING_0("Unsupported API");

#endif

	}


ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Find(MCM_MEDIACONN_HANDLE hMediaConnection,
								   ASM_COMMON_SESSION_HANDLE* phSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Find");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hMediaConnection=0x%x, phSession = %p", hMediaConnection, phSession);

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(phSession != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	*phSession = ASM_COMMON_SESSION_HANDLE_INVALID;

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	for(i = 0U; (i<AsmMplMaxSessions) && (*phSession == ASM_COMMON_SESSION_HANDLE_INVALID); i++)
	{
		if(Sessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			if((Sessions[i].m_eFlags & ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON) > 0U)
			{
				if(Sessions[i].m_hMediaConnection == hMediaConnection)
				{
					*phSession = Sessions[i].m_hSession;
				}
			}
		}
	}

	if(*phSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);

	if(phSession != NULL)
	{
		ASM_LOG_LOW_REPORT_1("Found session hSession = %d", *phSession);
	}

	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_FindMediaConnection(ASM_COMMON_SESSION_HANDLE hSession, MCM_MEDIACONN_HANDLE *phMediaConnection)
{
        SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
        bool bLocked = false;
        uint32_t i = 0U;

        DIAG_DECLARE_FUNCTION("ASM_MPL_Session_FindMediaConnection");

        ASM_LOG_FN_ENTRY();
        ASM_LOG_LOW_REPORT_2("hSession = 0x%x, phMediaConnection = 0x%x", hSession, phMediaConnection);

        ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
        *phMediaConnection = MCM_MEDIACONN_HANDLE_INVALID;
        status = ASM_MPL_Lock(&bLocked);
        ASM_ERR_OK_GO(status);

        for(i = 0U; (i<AsmMplMaxSessions); i++)
        {
                if(Sessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
                {
                        if((Sessions[i].m_eFlags & ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON) > 0U)
                        {
                                if(Sessions[i].m_hSession == hSession)
                                {
                                        *phMediaConnection = Sessions[i].m_hMediaConnection;
                                        break;
                                }
                        }
                }
        }

        if(*phMediaConnection == MCM_MEDIACONN_HANDLE_INVALID)
        {
		ASM_LOG_ERROR_1("MediaConnection not found for session = 0x%x", hSession);
                status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
        }

ASM_EXIT_POINT
        (void)ASM_MPL_Unlock(&bLocked, &status);

        if(phMediaConnection != MCM_MEDIACONN_HANDLE_INVALID)
        {
                ASM_LOG_LOW_REPORT_1("Found session MediaConnection = %d", *phMediaConnection);
        }
       ASM_LOG_FN_EXIT(status);

        return status;
}

/*===========================================================================*/
#ifndef DISABLE_SFM_DEPENDENCY
SYSTEM_STATUS ASM_MPL_Session_FindBySfmHandle(ASM_SFM_SESSION_HANDLE hSfmHandle,
											  ASM_COMMON_SESSION_HANDLE* phSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_FindBySfmHandle");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSfmHandle=0x%x, phSession = %p", hSfmHandle, phSession);

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(phSession != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	*phSession = ASM_COMMON_SESSION_HANDLE_INVALID;

	status = ASM_MPL_Session_FindEntryBySfmHandle(hSfmHandle, &pSessionData);
	ASM_ERR_OK_GO(status);

	*phSession = pSessionData->m_hSession;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);

	if(phSession != NULL)
	{
		ASM_LOG_LOW_REPORT_1("Found session hSession = %d", *phSession);
	}

	ASM_LOG_FN_EXIT(status);

	return status;
}
#endif
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetSharedSessionHandle(ASM_COMMON_SESSION_HANDLE hSession,
													ASMLIB_SHARED_SESSION_HANDLE* phSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_GetSharedSessionHandle");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_2("hSession=%d, phSharedSession = %p", hSession, phSharedSession);

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(phSharedSession != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	*phSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

	status = ASM_MPL_Session_FindSharedSessionEntry(hSession, &pSharedSession);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSharedSession->m_nSharingSessionsNumber > 0U, status, ASM_COMMON_SESSION_STATUS_FAILURE);

	*phSharedSession = pSharedSession->m_hSharedSession;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);

	if(phSharedSession != NULL)
	{
		ASM_LOG_LOW_REPORT_1("Shared session handle = %d", *phSharedSession);
	}

	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetSharedSessions(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
											   ASM_COMMON_SESSION_HANDLE* phSessions,
											   uint32_t* pnSessionsNumber)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	uint32_t i = 0U;
	uint32_t  nMaxSessions = 0U, nDestroyRequestedSessionsNumber=0U;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_GetSharedSessions");

	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_3("hSharedSession=%d, phSessions = %p, pnSessionsNumber =%p", hSharedSession, phSessions, pnSessionsNumber);

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(phSessions != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pnSessionsNumber != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(hSharedSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	nMaxSessions = *pnSessionsNumber;

	*pnSessionsNumber = 0U;
	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	for(i=0U; i<AsmMplMaxSharedSessions; i++)
	{
		if(SharedSessions[i].m_hSharedSession == hSharedSession)
		{
			pSharedSession = (SharedSessions+i);
			break;
		}
	}
	ASM_ERR_CHECK_RAISE_S(pSharedSession != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
	ASM_ERR_CHECK_RAISE(pSharedSession->m_hSharedSession != ASM_SHARED_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE(pSharedSession->m_nSharingSessionsNumber > 0U, status, ASM_COMMON_SESSION_STATUS_FAILURE);
	ASM_ERR_CHECK_RAISE(pSharedSession->m_nSharingSessionsNumber <= nMaxSessions, status, ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION);

	for(i=0U; i<AsmMplSessionsInSharedSession; i++)
	{
		if(pSharedSession->m_phSharingSessions[i] != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			status = ASM_MPL_Session_FindEntry(pSharedSession->m_phSharingSessions[i], &pSessionData);

			if(ASM_COMMON_SESSION_STATUS_OK==status)
			{
				if(true == pSessionData->m_bDestroyIsRequested)
				{
					ASM_LOG_LOW_REPORT_1("Session requested for destroy = %d", pSharedSession->m_phSharingSessions[i]);
					nDestroyRequestedSessionsNumber++;
				}
				else if((*pnSessionsNumber) < nMaxSessions)
				{
					phSessions[*pnSessionsNumber] = pSharedSession->m_phSharingSessions[i];
					(*pnSessionsNumber)++;
				}
				else
				{
					status = ASM_COMMON_PLAYLIST_STATUS_RANGE_VIOLATION;
				}
			}
			else
			{
				ASM_LOG_ERROR_1("ASM_MPL_Session_FindEntry failed with status = 0x%x", status);
			}
		}
	}
	ASM_ERR_OK_GO(status);

	ASM_ASSERT((*pnSessionsNumber+nDestroyRequestedSessionsNumber) == pSharedSession->m_nSharingSessionsNumber);

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);

	if((phSessions != NULL) && (pnSessionsNumber != NULL))
	{
		ASM_LOG_LOW_REPORT_1("Number of found shared sessions = %d", *pnSessionsNumber);

		for(i = 0U; i<*pnSessionsNumber; i++)
		{
			ASM_LOG_LOW_REPORT_1("Found session hSession = %d", phSessions[i]);
		}
	}

	ASM_LOG_FN_EXIT(status);

	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														const xint64_t *offset)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_SetMarkedRecordingPosition");

 #ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
	ASM_ERR_CHECK_RAISE(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	pSessionData->splicePositionMeasurement = *offset;
	pSessionData->isMarkedSplice = true;
	ASM_LOG_LOW_REPORT_2("splicePositionMeasurement =  [high:%u low:%u]",
						 xint64_t_high(offset),xint64_t_low(offset));

	ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SetDestroyIsRequested(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_SetDestroyIsRequested");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	pSessionData->m_bDestroyIsRequested = true;
	ASM_LOG_LOW_REPORT_1("Updates m_bDestroyIsRequested to %d\n",  pSessionData->m_bDestroyIsRequested);

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_CheckSessionDestroyIsRequested(ASM_COMMON_SESSION_HANDLE hSession, bool *isRequested)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;


	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_CheckSessionDestroyIsRequested");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("hSession=%d", hSession);

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(isRequested != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	*isRequested = pSessionData->m_bDestroyIsRequested;
	ASM_LOG_LOW_REPORT_1("isRequested %d\n",  *isRequested);

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_ResetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_ResetMarkedRecordingPosition");

 #ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
	ASM_ERR_CHECK_RAISE(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	pSessionData->isMarkedSplice = false;

	ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetMarkedRecordingPosition(ASM_COMMON_SESSION_HANDLE hSession,
														bool		*pIsMarked,
														xint64_t 	*offset)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_GetMarkedRecordingPosition");

 #ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
	ASM_ERR_CHECK_RAISE(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	*pIsMarked = pSessionData->isMarkedSplice;
	if (pSessionData->isMarkedSplice == true)
	{
		*offset = pSessionData->splicePositionMeasurement;
	}

	ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_EvaluateRulesData(ASM_COMMON_SESSION_HANDLE hSession,
											   uint8_t * rules_payload,
											   uint32_t payload_length,
											   ATM_COMMON_AD_ENTRY_DATA *ad_array,
											   uint16_t max_array_size,
											   ATM_COMMON_EVAL_RULES_CALLBACK callback,
											   ATM_COMMON_HANDLE *playlist_handle)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	bool bLocked = false;
	SYSTEMLOCATOR_Handle source_locator= SYSTEMLOCATOR_NULL_HANDLE;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_EvaluateRulesData");

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (rules_payload == NULL) ||
		(ad_array == NULL)  || (playlist_handle == NULL))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}
	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);

	if(pSessionData->m_hEvaluationCursor == ATM_COMMON_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindSharedSessionEntry(hSession, &pSharedSession);
	ASM_ERR_OK_GO(status);

	if(pSharedSession->m_hContext == ATM_COMMON_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);


	/* Passing the service locator to be reported,incase of failure of substitution during rule evaluation*/
	if((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE )||
		(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD ))
	{
		source_locator=pSessionData->m_hSourceLocator;
	}
	else if((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK)||
			(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK))
	{
		source_locator=pSessionData->m_hServiceLocator;
	}
	else
	{
		ASM_LOG_WARNING_1("Unexpected session type:%d",pSessionData->m_eSessionType);
	}

	ASM_LOG_LOW_REPORT_2("No subst:Source Locator = 0x%x session type:%x",source_locator,pSessionData->m_eSessionType);


	status = ATM_API_EvaluateRulesData(pSharedSession->m_hContext, pSessionData->m_hEvaluationCursor,
							rules_payload, payload_length, ad_array, max_array_size,callback, playlist_handle,source_locator);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_AbortRulesDataEvaluation(ATM_COMMON_HANDLE playlist_handle,
													  bool * is_abort)
{
	return ATM_API_AbortRulesDataEvaluation(playlist_handle, is_abort);
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_ReleaseInstance(uint32_t ad_instance_id)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	status = ATM_API_ReleaseInstance(ad_instance_id);

	if (status == ATM_STATUS_DISABLED)
	{
		/* if dynamic is now disabled in the card, ATM will fail the release request */
		status = ASM_COMMON_PLAYLIST_STATUS_OK;
	}
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_SESSION_SetServiceLocator(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMLOCATOR_Handle service_locator)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	SYSTEMLOCATOR_Handle hCloneLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;

	DIAG_DECLARE_FUNCTION("ASMLIB_SESSION_SetServiceLocator");

 #ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY

	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_ERR_CHECK_RAISE(service_locator != SYSTEMLOCATOR_ILLEGAL_HANDLE, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	/* If service locator having valid value set by some other api,
	*   destroying the same before resetting with the new service_locator */
	if((pSessionData->m_hServiceLocator!=SYSTEMLOCATOR_ILLEGAL_HANDLE) && (pSessionData->m_hServiceLocator!=SYSTEMLOCATOR_NULL_HANDLE))
	{
		ASM_LOG_LOW_REPORT_0("pSessionData->m_hServiceLocator set so destroy");
		(void)SYSTEMLOCATOR_Delete(pSessionData->m_hServiceLocator);
		pSessionData->m_hServiceLocator =SYSTEMLOCATOR_ILLEGAL_HANDLE;
	}

	if (service_locator == SYSTEMLOCATOR_NULL_HANDLE)
	{
		/* will be zero for BDL playback */
		pSessionData->m_hServiceLocator = service_locator;
		ASM_LOG_WARNING_0("service_locator == SYSTEMLOCATOR_NULL_HANDLE");
	}
	else
	{
		status = SYSTEMLOCATOR_Clone(service_locator, &hCloneLocator);
		ASM_ERR_OK_GO(status);
		pSessionData->m_hServiceLocator = hCloneLocator;
	}
	ASM_LOG_LOW_REPORT_1("pSessionData->m_hServiceLocator:%x",pSessionData->m_hServiceLocator);

	ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif

}
/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_ViewingReport( ATM_COMMON_ASSET_TYPE assetType,
									   ASM_COMMON_SESSION_HANDLE hSession,
									   const ATM_COMMON_AD_INFO* pAdInfo,
									   ATM_COMMON_VIEWING_EVENT_TYPE eEventType,
									   const ATM_COMMON_AD_PLAYBACK_INFO* pPlaybackInfo)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS so_status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	ATM_COMMON_REPORT_SESSION_TYPE eAtmSessionType = ATM_COMMON_REPORT_SESSION_TYPE_NONE;
	SYSTEMOBJECT_HANDLE saiHandle = SYSTEMOBJECT_HANDLE_INVALID;
	uint32_t promoDataLen = AsmMplSessionsPromoBufferSize;
	ASM_EVENT_DATA eventData;
	bool sendEmptyPromo = false;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_ViewingReport");

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) ||
		((assetType == ATM_COMMON_ASSET_TYPE_SA) && (pAdInfo == NULL)) ||
		(pPlaybackInfo == NULL) || (eEventType == E_ATM_COMMON_VIEWING_EVENT_TYPE_NONE) ||
		(eEventType >= E_ATM_COMMON_VIEWING_EVENT_TYPE_LAST))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	switch(pSessionData->m_eSessionType)
	{
	case E_ASM_TYPES_SESSION_TYPE_LIVE:
		eAtmSessionType = ATM_COMMON_REPORT_SESSION_TYPE_LIVE;
		if(pAdInfo != NULL) /* NULL means it is MAIN; TSA PROMO SAI should be sent for only substituion */
		{
			ASM_LOG_LOW_REPORT_3("Calling ATM_API_GetPromoData with Campaign_id = 0x%x, Buffer = 0x%x, len = 0x%x",
				pAdInfo->campaign_id, AsmMplSessionsPromoBuffer, promoDataLen);
			so_status = ATM_API_GetPromoData(pAdInfo->campaign_id, AsmMplSessionsPromoBuffer, &promoDataLen);
			if(so_status == ATM_STATUS_NOT_FOUND)
			{
				ASM_LOG_LOW_REPORT_0("No Promo associated with this campaign id");
				sendEmptyPromo = true;
			}
			if((so_status != ATM_STATUS_NOT_FOUND) && (!SYSTEM_STATUS_IS_OK(so_status)))
			{
				ASM_LOG_ERROR_1("ATM_API_GetPromoData failed with status = 0x%x, sending empty promo", so_status);
				sendEmptyPromo = true;
			}
			so_status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SAI, &saiHandle);
			if(!SYSTEM_STATUS_IS_OK(so_status))
			{
				ASM_LOG_ERROR_1("SYSTEMOBJECT_Create of type SAI failed with status=0x%x",so_status);
			}
			else
			{
				ASM_LOG_LOW_REPORT_1("saiHandle = 0x%x created", saiHandle);
 				so_status = SYSTEMOBJECT_SetInteger(saiHandle, SYSTEMOBJECT_SAI_PROPID_I_TYPE, SYSTEMOBJECT_SAI_TYPE_TSA_PROMO);
				if(!SYSTEM_STATUS_IS_OK(so_status))
				{
					ASM_LOG_ERROR_1("SYSTEMOBJECT_SetInteger(SYSTEMOBJECT_SAI_PROPID_I_TYPE) failed with status = 0x%x", so_status);
				}
				else
				{
					if(sendEmptyPromo)
					{
						so_status = SYSTEMOBJECT_SetByteArray(saiHandle, SYSTEMOBJECT_SAI_PROPID_BA_PAYLOAD, NULL, 0);
					}
					else
					{
						so_status = SYSTEMOBJECT_SetByteArray(saiHandle, SYSTEMOBJECT_SAI_PROPID_BA_PAYLOAD, AsmMplSessionsPromoBuffer, promoDataLen);
					}
					if(!SYSTEM_STATUS_IS_OK(so_status))
					{
						ASM_LOG_ERROR_1("SYSTEMOBJECT_SetByteArray(SYSTEMOBJECT_SAI_PROPID_BA_PAYLOAD) failed with status = 0x%x, sending an empty promo", so_status);
						so_status = ASM_COMMON_SESSION_STATUS_OK;
					}

					eventData.promoNotifyEvent.hSession = hSession;
					eventData.promoNotifyEvent.mso_handle = saiHandle;
					ASM_LOG_LOW_REPORT_1("ASM_SendMessage called with E_ASM_EVENT_TYPE_NOTIFY_SUBSTITUTION_START for session = 0x%x", hSession);
					so_status = ASM_SendMessage(E_ASM_EVENT_TYPE_NOTIFY_PROMO_AT_SUBSTITUTION_START, &eventData, sizeof(eventData));
					if(!SYSTEM_STATUS_IS_OK(so_status))
					{
						ASM_LOG_ERROR_1("ASM_SendMessage of E_ASM_EVENT_TYPE_NOTIFY_SUBSTITUTION_START failed with status 0x%x", so_status);
					}
				}
				if(!SYSTEM_STATUS_IS_OK(so_status))
				{
					so_status = SYSTEMOBJECT_Delete(saiHandle);
					if(!SYSTEM_STATUS_IS_OK(so_status))
					{
						ASM_LOG_ERROR_2("SYSTEMOBJECT_Delete of saiHandle = 0x%x returned with status = 0x%x", saiHandle, so_status);
					}
				}
			}
		}
		break;
	case E_ASM_TYPES_SESSION_TYPE_PLAYBACK:
	case E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK:
		eAtmSessionType = ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK;
		break;
	default:
		status = ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED;
		break;
	}
	ASM_ERR_OK_GO(status);

	status = ATM_API_ViewingReport(assetType, pAdInfo, eEventType,eAtmSessionType,pPlaybackInfo);
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	return status;
}



/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SessionReport(ASMLIB_SESSION_EVENT_TYPE sessionEventType,
										   ASMLIB_SESSION_TYPE sessionType,
   										   ASM_COMMON_SESSION_HANDLE sessionHandle)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ATM_COMMON_REPORT_SESSION_TYPE atmSessionType = ATM_COMMON_REPORT_SESSION_TYPE_NONE;
	ATM_COMMON_SESSION_HANDLE atmSessionHandle = (ATM_COMMON_SESSION_HANDLE)sessionHandle;
	ATM_COMMON_REPORT_SESSION_EVENT_TYPE atmSessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_SessionReport");

	if (sessionEventType == E_ASMLIB_SESSION_EVENT_TYPE_STOP)
	{
		atmSessionEventType = E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP;
	}

	switch(sessionType)
	{
		case E_ASMLIB_SESSION_TYPE_LIVE:
			atmSessionType = ATM_COMMON_REPORT_SESSION_TYPE_LIVE;
			break;
		case E_ASMLIB_SESSION_TYPE_PLAYBACK:
		case E_ASMLIB_SESSION_TYPE_RB_PLAYBACK:
			atmSessionType = ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK;
			break;
		default:
			status = ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED;
			ASM_ERR_OK_GO(status);
			break;
	}

	status = ATM_API_SessionReport(atmSessionEventType, atmSessionType, atmSessionHandle);
	ASM_ERR_OK_GO(status);

	status = ASM_COMMON_SESSION_STATUS_OK;

	ASM_EXIT_POINT
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_SetExceptionState(ASM_COMMON_SESSION_HANDLE	  hSession,
											   ASMLIB_SESSION_EXCEPTION_TYPE  exception)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_SetExceptionState");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized == true, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	pSessionData->m_eExceptionState = exception;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASMLIB_MPL_API_GetExceptionState(ASM_COMMON_SESSION_HANDLE		hSession,
											   ASMLIB_SESSION_EXCEPTION_TYPE  *pException)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_SESSION_GetExceptionState");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized == true, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
	ASM_ERR_CHECK_RAISE(pException != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	*pException = pSessionData->m_eExceptionState;

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
static SYSTEM_STATUS ASM_MPL_Session_ProcessSciInfo(ASM_COMMON_SESSION_HANDLE hSession,
													SYSTEMOBJECT_HANDLE hSciObject)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t              nChildObjects = 0U;
	uint32_t              i = 0U;
	SYSTEMOBJECT_HANDLE   hChild = SYSTEMOBJECT_HANDLE_INVALID;
	SYSTEMOBJECT_TYPE     eChildType;
	uint32_t              eStreamType;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ProcessSciInfo");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized == true, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

    ASM_LOG_LOW_REPORT_2("Process SCI Info, hSession=0x%x, hSciObject=0x%x",hSession,hSciObject);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	/* Current implementation does not support PID change for SCTE35 information and video PID */
	ASM_ERR_CHECK_RAISE_S((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_RULES_PID_ON) == 0U, status, ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS);
	ASM_ERR_CHECK_RAISE_S((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SPLICE_PID_ON) == 0U, status, ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS);
	ASM_ERR_CHECK_RAISE_S((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_VIDEO_PID_ON) == 0U, status, ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS);

	status = SYSTEMOBJECT_GetNumChildObjects(hSciObject, &nChildObjects);
	ASM_ERR_OK_GO(status);

	for (i = 0U; i < nChildObjects; i++)
	{
		status = SYSTEMOBJECT_GetChildObjectHandle(hSciObject, i, &hChild);
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(hChild != SYSTEMOBJECT_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

		status = SYSTEMOBJECT_GetType(hChild, &eChildType);
		ASM_ERR_OK_GO(status);

		if (eChildType == SYSTEMOBJECT_TYPE_ESI)
		{
			status = SYSTEMOBJECT_GetInteger(hChild, SYSTEMOBJECT_ESI_PROPID_I_TYPE, &eStreamType);
			ASM_ERR_OK_GO(status);

			switch (eStreamType)
			{
			case SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_RULES:

				ASM_ERR_CHECK_RAISE((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_RULES_PID_ON) == 0U, status, ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS);

				pSessionData->m_nRulesPID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
				pSessionData->m_hRulesRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;

				status = SYSTEMOBJECT_GetInteger(hChild, SYSTEMOBJECT_ESI_PROPID_I_RULES_PID,
					&(pSessionData->m_nRulesPID));
				if(!SYSTEM_STATUS_IS_OK(status))
				{
					pSessionData->m_nRulesPID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
					ASM_ERR_OK_GO(status);
				}
				ASM_ERR_CHECK_RAISE(pSessionData->m_nRulesPID != SYSTEMOBJECT_ESI_ESTPID_INVALID,
					status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

				pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_RULES_PID_ON;
				break;

			case SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_SPLICE_INFO:

				ASM_ERR_CHECK_RAISE((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SPLICE_PID_ON) == 0U, status, ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS);

				pSessionData->m_nSplicePID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
				pSessionData->m_hSpliceRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;

				status = SYSTEMOBJECT_GetInteger(hChild, SYSTEMOBJECT_ESI_PROPID_I_SPLICE_INSERT_PID,
					&(pSessionData->m_nSplicePID));

				if(!SYSTEM_STATUS_IS_OK(status))
				{
					pSessionData->m_nSplicePID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
					ASM_ERR_OK_GO(status);
				}
				ASM_ERR_CHECK_RAISE(pSessionData->m_nSplicePID != SYSTEMOBJECT_ESI_ESTPID_INVALID,
					status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

				pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_SPLICE_PID_ON;
				break;

				/* look for video MPEG2 or MPEG4. MPEG1 ignored. */
			case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_2_VIDEO:
			case SYSTEMOBJECT_ESI_STREAM_TYPE_MPEG_4_VIDEO:

				ASM_ERR_CHECK_RAISE((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_VIDEO_PID_ON) == 0U, status, ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS);

				pSessionData->m_nVideoPID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
				/* get pid */
				status = SYSTEMOBJECT_GetInteger(hChild,
					SYSTEMOBJECT_ESI_PROPID_I_ESTPID,
					&(pSessionData->m_nVideoPID));
				ASM_ERR_CHECK_RAISE(((SYSTEM_STATUS_IS_OK(status)) &&
					(pSessionData->m_nVideoPID!=SYSTEMOBJECT_ESI_ESTPID_INVALID)),status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

				pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_VIDEO_PID_ON;

				break;

			default:
				break;
			}
		}
	}

ASM_EXIT_POINT
	if ((!SYSTEM_STATUS_IS_OK(status)) && (status != ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS))
	{
		if(pSessionData != NULL)
		{
			pSessionData->m_nRulesPID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
			pSessionData->m_hRulesRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;
			pSessionData->m_nSplicePID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
			pSessionData->m_hSpliceRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;
			pSessionData->m_nVideoPID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
			pSessionData->m_eFlags = pSessionData->m_eFlags & (~((uint32_t)ASM_MPL_SESSION_FLAG_RULES_PID_ON|(uint32_t)ASM_MPL_SESSION_FLAG_SPLICE_PID_ON|(uint32_t)ASM_MPL_SESSION_FLAG_VIDEO_PID_ON));
		}
	}

	if(pSessionData != NULL)
	{
		ASM_LOG_MIL_6("hSession=%d, status=0x%x, flags=0x%x, Rules PID=%d, Splice PID=%d Video PID=%d",
				hSession, status, pSessionData->m_eFlags, pSessionData->m_nRulesPID, pSessionData->m_nSplicePID, pSessionData->m_nVideoPID);
	}

	if(status == ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS)
	{
		status = ASM_COMMON_STATUS_OK;
	}

	ASM_LOG_FN_EXIT(status);
	return status;

}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_ProcessStreamInfo(ASM_COMMON_SESSION_HANDLE		hSession,
												 SYSTEMOBJECT_HANDLE			sysObject,
												 ASMLIB_SESSION_EXCEPTION_TYPE *pExceptionType)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool					bLocked = false;
   	ASM_MPL_SESSION_DATA	*pSessionData = NULL;
	SYSTEMOBJECT_TYPE		systemObjType;
	uint32_t				ssiLocked = false;
    uint32_t				streamingStatus;
    uint32_t				streamingException;
	uint32_t				serviceStatus;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ProcessStreamInfo");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized != false, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
    ASM_LOG_LOW_REPORT_2("Process Stream Info, hSession=0x%x, sysObject=0x%x",hSession,sysObject);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	status = SYSTEMOBJECT_GetType(sysObject, &systemObjType);
	ASM_ERR_OK_GO(status);

	switch (systemObjType)
	{
	case SYSTEMOBJECT_TYPE_SSI:

		ASM_LOG_LOW_REPORT_1("SYSTEMOBJECT_TYPE_SSI, session type %d", pSessionData->m_eSessionType);

		if (pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
		{
			status = SYSTEMOBJECT_GetInteger(sysObject, SYSTEMOBJECT_SSI_PROPID_I_LOCKED, &ssiLocked);
			ASM_ERR_OK_GO(status);

			ASM_LOG_LOW_REPORT_1("SYSTEMOBJECT_SSI_PROPID_I_LOCKED 0x%x", ssiLocked);

			if ( ! ((ssiLocked & TUNER_SIGNAL_SYNC) || (ssiLocked & TUNER_SCAN_LOCKED)))
			{
				/* lost signal, raise exception */
				ASM_LOG_LOW_REPORT_0("lost signal");
				pSessionData->m_eExceptionState = E_ASMLIB_SESSION_EXCEPTION_TYPE_SIGNAL_LOSS;
			}
		}
		break;

	case SYSTEMOBJECT_TYPE_MSSI:

		ASM_LOG_LOW_REPORT_1("SYSTEMOBJECT_TYPE_MSSI, session type %d", pSessionData->m_eSessionType);

		if (pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
		{
			status = SYSTEMOBJECT_GetInteger(sysObject,
											SYSTEMOBJECT_MSSI_PROPID_I_TYPE,
											&streamingStatus);
			ASM_ERR_OK_GO(status);

			ASM_LOG_LOW_REPORT_1("SYSTEMOBJECT_MSSI_PROPID_I_TYPE %d", streamingStatus);

			if (streamingStatus == SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED)
			{
	            status = SYSTEMOBJECT_GetInteger(sysObject,
											SYSTEMOBJECT_MSSI_PROPID_I_REASON,
											&streamingException);
				ASM_ERR_OK_GO(status);

				ASM_LOG_LOW_REPORT_1("SYSTEMOBJECT_MSSI_PROPID_I_REASON %d", streamingException);

				if ( (streamingException == SYSTEM_EXCEPTION_TYPE_RASP_OVERFLOW) ||
					 (streamingException == SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW))
				{
					pSessionData->m_eExceptionState = E_ASMLIB_SESSION_EXCEPTION_TYPE_MSSI_OVERFLOW;
				}
			}
		}
		break;

	case SYSTEMOBJECT_TYPE_SCI:

		ASM_LOG_LOW_REPORT_1("SYSTEMOBJECT_TYPE_SCI, session type %d", pSessionData->m_eSessionType);

		status = SYSTEMOBJECT_GetInteger(sysObject, SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, &serviceStatus);
		ASM_ERR_OK_GO(status);

		switch(serviceStatus)
		{
			case SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_PROGRAM_ASSOCIATIONS:		 /* invalid PAT */
			case SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_SERVICE_PROGRAM_ASSOCIATION: /* service missing from PAT */
			case SYSTEMOBJECT_SCI_SERVICE_STATUS_NO_SERVICE_MAP:				 /* invalid PMT */
			case SYSTEMOBJECT_SCI_SERVICE_STATUS_INVALID_TS:					 /* invalid transport stream in PAT */
				ASM_LOG_LOW_REPORT_1("PMT exception %d ", serviceStatus);

				if (pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
				{
					pSessionData->m_eExceptionState = E_ASMLIB_SESSION_EXCEPTION_TYPE_INVALID_SERVICE_COMP;
				}
				break;

			case SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE:

				ASM_LOG_LOW_REPORT_0("PMT available ");

				status = ASM_MPL_Session_ProcessSciInfo(hSession, sysObject);
				ASM_ERR_OK_GO(status);
				break;

			default:
				break;
		}
		break;

	default:
		break;
	}

	*pExceptionType = pSessionData->m_eExceptionState;


ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Prepare(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	int zero=0;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Prepare");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_1("Prepare asm mpl session, hSession=0x%x",hSession);

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	if ((pSessionData->m_eSessionType==E_ASM_TYPES_SESSION_TYPE_LIVE) ||
		(pSessionData->m_eSessionType==E_ASM_TYPES_SESSION_TYPE_RECORD))
	{
		if(((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_RULES_PID_ON) == 0u) ||
			((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SPLICE_PID_ON) == 0u))
		{
			/* If there is not SCTE35 information available for the connection, then just return -  it is not an error*/
			ASM_LOG_LOW_REPORT_1("There are not SCTE35 PIDs available for the stream! Flags = 0x%x", pSessionData->m_eFlags);
			ASM_JMP_GO_S(zero);
		}
	}

	/* preapre MSM interactions here,
	  In case of prepare after record exception, still re-open the index */
	if ( (pSessionData->m_eSessionType==E_ASM_TYPES_SESSION_TYPE_RECORD))
	{
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
		ASM_ERR_GO((pSessionData->m_eFlags&ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON)!=0U);
		status=ASM_MPL_DATA_STORAGE_CreateIndex(hSession,pSessionData->m_hMediaConnection);
		if (SYSTEM_STATUS_IS_OK(status))
		{
			pSessionData->m_eFlags |= ASM_MPL_SESSION_FLAG_DATA_STORAGE_INDEX_OPEN;
		}
		else
		{
				ASM_LOG_ERROR_1("ASM_MPL_DATA_STORAGE_CreateIndex failed! status=0x%x",status);
		}
		/*Always register for rasp event (even after record exception)*/
		ASM_ERR_GO((pSessionData->m_eFlags&ASM_MPL_SESSION_DATA_FLAG_VIDEO_PID_ON)!=0U);
		status=ASM_MPL_INDEX_RegisterForEvents(hSession,pSessionData->m_hMediaConnection,
		pSessionData->m_nVideoPID, pSessionData->m_pIndexEventListener);
		if (SYSTEM_STATUS_IS_OK(status))
		{
			pSessionData->m_eFlags |= ASM_MPL_SESSION_FLAG_REG_INDEX_EVENTS_OPEN;
		}
		else
		{
			ASM_LOG_ERROR_1("ASM_MPL_INDEX_RegisterForEvents failed! status=0x%x",status);
		}

		/* prepare should return status OK even if opening index or register to MSM fails */
		status=ASM_COMMON_SESSION_STATUS_OK;
#else

             ASM_LOG_WARNING_0("Unsupported API");

#endif
	}
	/*end*/

ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Run(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	int zero=0;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Run");
	ASM_LOG_FN_ENTRY();
	ASM_LOG_LOW_REPORT_1("Run asm mpl session, hSession=0x%x",hSession);

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_ERR_CHECK_RAISE((pSessionData->m_eSessionType != E_ASM_TYPES_SESSION_TYPE_PLAYBACK) &&
						(pSessionData->m_eSessionType != E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK),
						 status, ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED);

	if(((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_RULES_PID_ON) == 0u) ||
		((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SPLICE_PID_ON) == 0u))
	{
		/* If there is not SCTE35 information available for the connection, then just return -  it is not an error*/
		ASM_LOG_LOW_REPORT_1("There are not SCTE35 PIDs available for the stream! Flags = 0x%x", pSessionData->m_eFlags);
		ASM_JMP_GO_S(zero);
	}

	if(((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON) == 0u) ||
		(pSessionData->m_hFsm == ASM_FSM_ILLEGAL_INSTANCE_HANDLE))
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if (pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
	{
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
		pSessionData->m_eExceptionState = E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE;

		status = ASM_MPL_INDEX_UpdateLastStartPosition(pSessionData->m_hMediaConnection);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_ERROR_1("ASM_MPL_INDEX_UpdateLastStartPosition failed! status=0x%x",status);
			/* run should return status OK anyway */
			status=ASM_COMMON_SESSION_STATUS_OK;
		}
#else

              ASM_LOG_WARNING_0("Unsupported API");

#endif
	}

	pSessionData->m_eFlags |= ASM_MPL_SESSION_FLAG_IS_RUNNING;

	if( ((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_IS_RESUMED) != 0U) &&
		(AsmMplSubscriptionStatus == E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED) )
	{
		status  = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_ASSIGN_CONNECTION, false,false);
		ASM_ERR_OK_GO(status);
	}



ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Resume(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Resume");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_1("Resume asm mpl session, hSession=0x%x",hSession);

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	pSessionData->m_eFlags |= ASM_MPL_SESSION_FLAG_IS_RESUMED;

	if( ((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_IS_RUNNING) != 0U) &&
		(pSessionData -> m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE) &&
		(AsmMplSubscriptionStatus == E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED) )
	{
		status  = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_ASSIGN_CONNECTION, false,false);
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Suspend(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Suspend");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_1("Suspend asm mpl session, hSession=0x%x",hSession);

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	pSessionData->m_bSuspendRequested = true;
	pSessionData->m_eFlags &= ~((uint32_t)ASM_MPL_SESSION_FLAG_IS_RESUMED);

	if(pSessionData -> m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE)
	{

		status =  ASM_MPL_SESSION_SendInput(pSessionData,E_ASM_SFM_INTERACTION_INPUT_SUSPEND, true, false);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_SUSPENDED,
			(void*)(&(pSessionData->m_hSession)),sizeof(pSessionData->m_hSession));

		pSessionData->m_bSuspendRequested = false;
	}

ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Stop(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Stop");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_1("Stop asm mpl session, hSession=0x%x",hSession);

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_ERR_CHECK_RAISE((pSessionData->m_eSessionType != E_ASM_TYPES_SESSION_TYPE_PLAYBACK) &&
						(pSessionData->m_eSessionType != E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK),
						 status, ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED);

	pSessionData->m_bStopRequested = true;
	pSessionData->m_eFlags &= ~((uint32_t)ASM_MPL_SESSION_FLAG_IS_RUNNING);

	if(pSessionData -> m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE)
	{
		status =  ASM_MPL_SESSION_SendInput(pSessionData,E_ASM_SFM_INTERACTION_INPUT_SUSPEND, true, false);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_STOPPED,
			(void*)(&(pSessionData->m_hSession)),sizeof(pSessionData->m_hSession));

		pSessionData->m_bStopRequested = false;
	}

ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_Free(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Free");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_1("Free asm mpl session, hSession=0x%x",hSession);

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if(hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	if(pSessionData -> m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE)
	{
		status =  ASM_MPL_SESSION_SendInput(pSessionData,E_ASM_SFM_INTERACTION_INPUT_CLOSE, true, false);
		ASM_ERR_OK_GO(status);
	}

	if (pSessionData->m_eSessionType==E_ASM_TYPES_SESSION_TYPE_RECORD)
	{
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
		status=ASM_MPL_INDEX_Unregister(hSession);
		pSessionData->m_eFlags &= (~((uint32_t)ASM_MPL_SESSION_FLAG_REG_INDEX_EVENTS_OPEN));
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_ERROR_1("ASM_MPL_INDEX_Unregister failed! status=0x%x",status);
		}

		status=ASM_MPL_DATA_STORAGE_CloseIndex(hSession);
		pSessionData->m_eFlags &= (~((uint32_t)ASM_MPL_SESSION_FLAG_DATA_STORAGE_INDEX_OPEN));
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ASM_LOG_ERROR_1("ASM_MPL_DATA_STORAGE_CloseIndex failed! status=0x%x",status);
		}
		status=ASM_COMMON_SESSION_STATUS_OK; /* session close must succeed anyway */
#else

             ASM_LOG_WARNING_0("Unsupported API");

#endif
	}


ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetData(ASM_COMMON_SESSION_HANDLE hSession,
									  ASM_MPL_SESSION* pData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_GetData");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (pData == NULL))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	pData->m_eFlags = 0U;

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
	ASM_ERR_CHECK_RAISE((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SESSION_TYPE_ON) != 0u,
		status, ASM_COMMON_SESSION_STATUS_NOT_READY);

	pData->m_eSessionType = pSessionData->m_eSessionType;
	pData->m_eFlags |= ASM_MPL_SESSION_DATA_FLAG_SESSION_TYPE_ON;

	if((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_MEDIA_CONNECTION_ON) != 0u)
	{
		pData->m_hMediaConnection = pSessionData->m_hMediaConnection;
		pData->m_eFlags |= ASM_MPL_SESSION_DATA_FLAG_MCM_HANDLE_ON;
	}
	if((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_VIDEO_PID_ON) != 0u)
	{
		pData->m_nVideoPID = pSessionData->m_nVideoPID;
		pData->m_eFlags |= ASM_MPL_SESSION_DATA_FLAG_VIDEO_PID_ON;
	}

ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*=======================================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSourceLocatorFromSession (ASM_COMMON_SESSION_HANDLE hSession,
									  SYSTEMLOCATOR_Handle* pSourceLocator)
{
    SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
    bool bLocked = false;
    ASM_MPL_SESSION_DATA* pSessionData = NULL;

    DIAG_DECLARE_FUNCTION("ASM_MPL_Session_GetSourceLocatorFromSession");
    ASM_LOG_FN_ENTRY();

    if(AsmMplSessionInitialized == false)
    {
        status = ASM_COMMON_SESSION_STATUS_NOT_READY;
        ASM_ERR_OK_GO(status);
    }

    if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (pSourceLocator == NULL))
    {
        status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
    }
    ASM_ERR_OK_GO(status);

    *pSourceLocator=SYSTEMLOCATOR_ILLEGAL_HANDLE;

    status = ASM_MPL_Lock(&bLocked);
    ASM_ERR_OK_GO(status);

    status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
    ASM_ERR_OK_GO(status);
    ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
    ASM_ERR_CHECK_RAISE((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON) != 0u,
    status, ASM_COMMON_SESSION_STATUS_NOT_READY);

    /* Retrieval of the service locator depending on the session types */
    if(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE  )
    {
        *pSourceLocator= pSessionData->m_hSourceLocator;
    }
    else if((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK)||
           (pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK))
    {
 #ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
        *pSourceLocator= pSessionData->m_hServiceLocator;
 #else
       ASM_LOG_WARNING_0("Unsupported API");
#endif
    }
    else
    {
        ASM_LOG_WARNING_1("Unexpected session type:%d",pSessionData->m_eSessionType);
    }

    ASM_LOG_LOW_REPORT_2("Source Locator = 0x%x  session type:%d",*pSourceLocator,pSessionData->m_eSessionType );
    ASM_EXIT_POINT

    (void)ASM_MPL_Unlock(&bLocked, &status);
    ASM_LOG_FN_EXIT(status);
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSourceLocator(ASM_COMMON_SESSION_HANDLE hSession,
									  SYSTEMLOCATOR_Handle** pSourceLocator)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_GetSourceLocator");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (pSourceLocator == NULL))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	*pSourceLocator=NULL;

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
	ASM_ERR_CHECK_RAISE((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON) != 0u,
		status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	*pSourceLocator=&(pSessionData->m_hSourceLocator);

ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetSectionType(ASM_COMMON_SESSION_HANDLE hSession,
											 ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest,
											 ASM_SESSION_EVENT_TYPE* peAsmEventType)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_SFM_SECTION_REQUEST_HANDLE hASMSectionRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	int zero=0;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_GetSectionType");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if((hSession == ASM_COMMON_SESSION_HANDLE_INVALID) || (hSectionRequest == ASM_SFM_SECTION_REQUEST_HANDLE_INVALID) ||
		(peAsmEventType == NULL))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	if(((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_RULES_PID_ON) == 0u) ||
		((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SPLICE_PID_ON) == 0u))
	{
		ASM_LOG_WARNING_1("There are not SCTE35 PIDs available for the session! Flags = 0x%x", pSessionData->m_eFlags);
		ASM_JMP_GO_S(zero);
	}

	hASMSectionRequest = CORE_GetNormalizedRequestHandle(hSectionRequest);

	if(hASMSectionRequest == pSessionData->m_hRulesRequest)
	{
		*peAsmEventType = ASM_SESSION_EVENT_TYPE_RULES_EVENT;
	}
	else if (hASMSectionRequest == pSessionData->m_hSpliceRequest)
	{
		*peAsmEventType = ASM_SESSION_EVENT_TYPE_SPLICE_EVENT;
	}
	else
	{
		*peAsmEventType = ASM_SESSION_EVENT_TYPE_UNDEF;
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}
	ASM_ERR_OK_GO(status);


ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}


/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_GetLastStartPosition(ASM_COMMON_SESSION_HANDLE hSession,
														  xint64_t *positionTime)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	xint64_t positionPacket = i64zero;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_GetLastStartPosition");
#ifndef DISABLE_RECORD_PLAYBACK_DEPENDENCY
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized == true, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	ASM_ERR_CHECK_RAISE(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD,
						 status, ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED);

	status = ASM_MPL_INDEX_GetLastStartPosition(pSessionData->m_hMediaConnection, positionTime, &positionPacket);
	ASM_ERR_OK_GO(status);

	ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
#else

       ASM_LOG_WARNING_0("Unsupported API");

#endif
}


/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_Session_ReceiveMessage(ASM_EVENT_TYPE eEventType,
											 uint32_t* payload,
											 uint32_t payload_size)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_FSM_MSG* pMessage = NULL;
	ASM_EVENT_DATA* pEventData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ReceiveMessage");
	ASM_LOG_FN_ENTRY();

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	else
	{
		switch (eEventType)
		{
		case E_ASM_EVENT_TYPE_SESSION_FSM_INPUT:
			pMessage = (ASM_FSM_MSG*)(void*)payload;
			status = ASM_MPL_Session_HandleFSMInput(pMessage);
			break;
		case E_ASM_EVENT_TYPE_STATE_CHANGE_RECEIVED:
			pEventData = (ASM_EVENT_DATA*)payload;
			status = ASM_MPL_Session_HandleSFMStateChange(&(pEventData->stateData));
			break;
		case E_ASM_EVENT_TYPE_SESSION_RELEASE:
			status = ASM_MPL_Session_Release(*((ASM_COMMON_SESSION_HANDLE*)(payload)));
			break;
		default:
			break;
		}
	}

	ASM_LOG_FN_EXIT(status);
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ASM_MPL_SESSION_SetStatus(ASMLIB_SUBSCRIPTION_STATUS eNewSubscriptionStatus)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;

	DIAG_DECLARE_FUNCTION("ASM_MPL_SESSION_SetStatus");

	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(AsmMplSessionInitialized, status, ASM_COMMON_SESSION_STATUS_NOT_READY);
	ASM_ERR_CHECK_RAISE((eNewSubscriptionStatus < E_ASMLIB_SUBSCRIPTION_STATUS_LAST), status,
													ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	if (eNewSubscriptionStatus != AsmMplSubscriptionStatus)
	{
		switch (eNewSubscriptionStatus)
		{
		case E_ASMLIB_SUBSCRIPTION_STATUS_DISABLED:
             if(!enableRecordingAdsmartCuesOn)
             {
                 AsmMplSubscriptionStatus = eNewSubscriptionStatus;
                 status = ASM_MPL_SESSION_SuspendConnections();
                 ASM_ERR_OK_GO(status);
             }
             break;

		case E_ASMLIB_SUBSCRIPTION_STATUS_ENABLED:

			AsmMplSubscriptionStatus = eNewSubscriptionStatus;
			if ( (enableLiveSessionStrategy == true) || (enableRecordSessionStrategy == true))
			{
				/* re-enable already opened session only for projects with this strategy ON */
				status = ASM_MPL_SESSION_ResumeConnections();
				ASM_ERR_OK_GO(status);
			}
			break;

		default:
			break;
		}
	}

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_SESSION_SuspendConnections(void)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_SESSION_SuspendConnections");
	ASM_LOG_FN_ENTRY();

	for(i=0U; i<AsmMplMaxSessions; i++)
	{
		if(Sessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			if(Sessions[i].m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE)
			{
				status =  ASM_MPL_SESSION_SendInput((Sessions+i),E_ASM_SFM_INTERACTION_INPUT_SUSPEND, false, false);
				ASM_ERR_OK_GO(status);
			}
		}
	}

ASM_EXIT_POINT
	return status;
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_SESSION_ResumeConnections(void)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_SESSION_ResumeConnections");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(((enableLiveSessionStrategy == true) || (enableRecordSessionStrategy == true)), status, ASM_COMMON_SESSION_STATUS_FAILURE);

	for(i=0U; i<AsmMplMaxSessions; i++)
	{
		ASM_LOG_LOW_REPORT_2("check for SFM interaction, hSession 0x%x,hFsm %p", Sessions[i].m_hSession, Sessions[i].m_hFsm);

		if( (Sessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID) &&
			(Sessions[i].m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE) )
		{
			if(((Sessions[i].m_eSessionType==E_ASM_TYPES_SESSION_TYPE_LIVE) && enableLiveSessionStrategy) ||
				((Sessions[i].m_eSessionType==E_ASM_TYPES_SESSION_TYPE_RECORD) && enableRecordSessionStrategy))
			{
				/* this is an open session with SFM interaction */
				if ( (Sessions[i].m_eFlags & (uint32_t)ASM_MPL_SESSION_FLAG_IS_RUNNING) &&
					(Sessions[i].m_eFlags & ASM_MPL_SESSION_FLAG_IS_RESUMED) )
				{
					ASM_LOG_LOW_REPORT_0("sending SFM input");
					status =  ASM_MPL_SESSION_SendInput((Sessions+i),E_ASM_SFM_INTERACTION_INPUT_ASSIGN_CONNECTION, false, false);
					ASM_ERR_OK_GO(status);
				}
			}
		}
	}

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_FindPBag(ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag,
											  ASM_MPL_SESSION_PBAG** ppPBag)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;
	bool bFound = false;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_FindPBag");

	if(ppPBag == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	for(i=0U; (i<AsmMplMaxSessions) && (bFound == false); i++)
	{
		if(SessionPBags[i].m_hPBag == hSessionPBag)
		{
			*ppPBag = (SessionPBags+i);
			bFound = true;
		}
	}

	if(bFound == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_Initialize(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Initialize");

	if((pSessionData == NULL) || (pSessionData < Sessions) || (pSessionData >(Sessions+(AsmMplMaxSessions-1U)))) /*lint !e946 pointers all from same object */
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}
	ASM_ERR_OK_GO(status);

	pSessionData->m_eFlags = 0U;
	pSessionData->m_hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	pSessionData->m_nRulesPID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
	pSessionData->m_nSplicePID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
	pSessionData->m_nVideoPID = SYSTEMOBJECT_ESI_ESTPID_INVALID;
	pSessionData->m_hFsm = ASM_FSM_ILLEGAL_INSTANCE_HANDLE;
	pSessionData->m_pSfmSectionListener = NULL;
	pSessionData->m_pSfmStateListener = NULL;
#ifndef DISABLE_SFM_DEPENDENCY
	pSessionData->m_hSfmSession = ASM_SFM_SESSION_HANDLE_INVALID;
#endif
	pSessionData->m_hRulesRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;
	pSessionData->m_hSpliceRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;
	pSessionData->m_pCallback = NULL;
	pSessionData->m_pUserData = NULL;
	pSessionData->m_bDestroyIsRequested = false;
	pSessionData->m_bSuspendRequested = false;
	pSessionData->m_bStopRequested = false;
	pSessionData->m_pIndexEventListener = NULL;
	pSessionData->m_hEvaluationCursor = ATM_COMMON_HANDLE_INVALID;
	pSessionData->m_hShrecLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	pSessionData->m_hSourceLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	pSessionData->m_hServiceLocator= SYSTEMLOCATOR_ILLEGAL_HANDLE;
	pSessionData->m_hSourceRBRecord = ASM_COMMON_SESSION_HANDLE_INVALID;
	pSessionData->m_eExceptionState = E_ASMLIB_SESSION_EXCEPTION_TYPE_NONE;
	pSessionData->isMarkedSplice = false;
	pSessionData->splicePositionMeasurement = i64zero;

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_AllocateEntry(ASM_COMMON_SESSION_HANDLE hSession,
												   ASM_MPL_SESSION_DATA** ppSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_AllocateEntry");

	if(ppSessionData == NULL)
	{
		status= ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	/* check if the entry already exists */
	status = ASM_MPL_Session_FindEntry(hSession, ppSessionData);
	if(SYSTEM_STATUS_IS_OK(status))
	{
		status = ASM_COMMON_SESSION_STATUS_ALREADY_EXISTS;
	}
	else if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
	{
		status = ASM_COMMON_SESSION_STATUS_OK;
	}
	else
	{
		/* Do not remove, for Rule 14.10, no 'else' at end of 'if ... else if' chain */
		/* Nothing to do in this case. The error will be checked in ASM_ERR_OK_GO below. */
	}
	ASM_ERR_OK_GO(status);

	/* Find first free entry */
	status = ASM_MPL_Session_FindEntry(ASM_COMMON_SESSION_HANDLE_INVALID, ppSessionData);
	ASM_ERR_OK_GO(status);

	(*ppSessionData)->m_hSession = hSession;

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_FindEntry(ASM_COMMON_SESSION_HANDLE hSession,
											   ASM_MPL_SESSION_DATA** ppSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;
	bool bFound = false;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_FindEntry");

	if(ppSessionData == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	for(i=0U; (i<AsmMplMaxSessions) && (bFound == false); i++)
	{
		if(Sessions[i].m_hSession == hSession)
		{
			*ppSessionData = (Sessions+i);
			bFound = true;
		}
	}

	if(bFound == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_StoreSharedSessions(const ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;
	uint32_t j = 0U;
	bool bShared = false;
	ASM_MPL_SESSION_DATA* pTempSessionData = NULL;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_StoreSharedSessions");

	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	for(i=0U; (i<AsmMplMaxSharedSessions) && (bShared == false); i++)
	{
		if(SharedSessions[i].m_hSharedSession != ASM_SHARED_SESSION_HANDLE_INVALID)
		{
			if(SharedSessions[i].m_nSharingSessionsNumber > 0U)
			{
				/*get session data for first meaningful entry*/
				for(j=0U; j<AsmMplSessionsInSharedSession; j++)
				{
					if(SharedSessions[i].m_phSharingSessions[j] != ASM_COMMON_SESSION_HANDLE_INVALID)
					{
						status = ASM_MPL_Session_FindEntry(SharedSessions[i].m_phSharingSessions[j], &pTempSessionData);
						ASM_ERR_OK_GO(status);

						status = ASM_MPL_Session_AreShared(pSessionData, pTempSessionData, &bShared);
						ASM_ERR_OK_GO(status);

						if(bShared == true)
						{
							status = ASM_MPL_Session_StoreSharedEntry(SharedSessions+i, pSessionData->m_hSession);
							ASM_ERR_OK_GO(status);
							break;
						}
					}
				}
			}
		}
	}

	if(bShared == false)
	{
		pSharedSession = NULL;
		/*then store in the first free shared session*/
		for(i=0U; (i < AsmMplMaxSharedSessions) && (pSharedSession == NULL); i++)
		{
			if(SharedSessions[i].m_hSharedSession == ASM_SHARED_SESSION_HANDLE_INVALID)
			{
				pSharedSession = SharedSessions+i;
			}
		}

		if (pSharedSession != NULL)
		{
			status = ASM_MPL_Session_InitializeSharedSession(pSharedSession);
			ASM_ERR_OK_GO(status);

			pSharedSession->m_hSharedSession = NextSharedSessionHandle;
			NextSharedSessionHandle++;

			status = ASM_MPL_Session_StoreSharedEntry(pSharedSession, pSessionData->m_hSession);
			ASM_ERR_OK_GO(status);
		}
		else
		{
			status = ASM_COMMON_SESSION_STATUS_LIST_IS_FULL;
		}
		ASM_ERR_OK_GO(status);
	}

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_InitializeSharedSession(ASM_MPL_SHARED_SESSION* pSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_InitializeSharedSession");

	if(pSharedSession == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	pSharedSession->m_hSharedSession = ASM_SHARED_SESSION_HANDLE_INVALID;
	pSharedSession->m_nSharingSessionsNumber = 0U;
	pSharedSession->m_hContext = ATM_COMMON_HANDLE_INVALID;
	pSharedSession->m_eContextType = E_ATM_COMMON_CONTEXT_TYPE_INVALID;

	for(i=0U; i<AsmMplSessionsInSharedSession; i++)
	{
		pSharedSession->m_phSharingSessions[i] = ASM_COMMON_SESSION_HANDLE_INVALID;
	}

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_FindSharedSessionEntry(ASM_COMMON_SESSION_HANDLE hSession,
															ASM_MPL_SHARED_SESSION** ppSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;
	uint32_t j = 0U;
	bool bFound = false;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_FindSharedSessionEntry");

	if(ppSharedSession == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	*ppSharedSession = NULL;

	for(i=0U; (i<AsmMplMaxSharedSessions) && (bFound==false); i++)
	{
		if(SharedSessions[i].m_hSharedSession != ASM_SHARED_SESSION_HANDLE_INVALID)
		{
			for(j=0U; (j<AsmMplSessionsInSharedSession) && (bFound==false); j++)
			{
				if(SharedSessions[i].m_phSharingSessions[j] == hSession)
				{
					*ppSharedSession = SharedSessions+i;
					bFound = true;
				}
			}
		}
	}

	if(bFound == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_RemoveFromSharedSession(ASM_COMMON_SESSION_HANDLE hSession,
															 ASM_MPL_SHARED_SESSION* pSharedSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bFound = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_RemoveFromSharedSession");

	if(pSharedSession == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	if((pSharedSession->m_nSharingSessionsNumber == 0U) || (pSharedSession->m_hSharedSession == ASM_SHARED_SESSION_HANDLE_INVALID))
	{
		status = ASM_COMMON_SESSION_STATUS_RANGE_VIOLATION;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}
	ASM_ERR_OK_GO(status);

	for(i=0U; (i < AsmMplSessionsInSharedSession) && (bFound == false); i++)
	{
		if(pSharedSession->m_phSharingSessions[i] == hSession)
		{
			pSharedSession->m_phSharingSessions[i] = ASM_COMMON_SESSION_HANDLE_INVALID;
			pSharedSession->m_nSharingSessionsNumber--;
			bFound = true;
		}
	}

	if(bFound == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}
	ASM_ERR_OK_GO(status);

	if(pSharedSession->m_nSharingSessionsNumber == 0U)
	{
		status = ASM_MPL_Session_InitializeSharedSession(pSharedSession);
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_AreShared(const ASM_MPL_SESSION_DATA* pFirstSessionData,
											   const ASM_MPL_SESSION_DATA* pSecondSessionData,
											   bool* pbShared)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_AreShared");

	if((pFirstSessionData == NULL) || (pSecondSessionData == NULL) || (pbShared == NULL))
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	*pbShared = false;

	if(((pFirstSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SESSION_TYPE_ON) == 0U) ||
		((pSecondSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SESSION_TYPE_ON) == 0U))
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
	}
	ASM_ERR_OK_GO(status);

	if(((pFirstSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) &&
		(pSecondSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)) ||
		((pFirstSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD) &&
		(pSecondSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE)))
	{
		if(((pFirstSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON) == 0U) ||
		((pSecondSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON) == 0U))
		{
			status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		}
		ASM_ERR_OK_GO(status);

		status = SYSTEMLOCATOR_Compare(pFirstSessionData->m_hSourceLocator,
			pSecondSessionData->m_hSourceLocator, pbShared);
		ASM_ERR_OK_GO(status);
	}
	else if(((pFirstSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) &&
		(pSecondSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)) ||
		((pFirstSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD) &&
		(pSecondSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK)))
	{
		if(((pFirstSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) &&
			(pFirstSessionData->m_hSourceRBRecord == pSecondSessionData->m_hSession)) ||
			((pSecondSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) &&
			(pSecondSessionData->m_hSourceRBRecord == pFirstSessionData->m_hSession)))
		{
			*pbShared = true;
		}
	}
	else
	{

		/* Do not remove, for Rule 14.10, no 'else' at end of 'if ... else if' chain */
	}

ASM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_StoreSharedEntry(ASM_MPL_SHARED_SESSION* pSharedSessions,
													  ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;
	bool bFound = false;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_StoreSharedEntry");

	if(pSharedSessions == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	for(i=0U; (i<AsmMplSessionsInSharedSession) && (bFound == false); i++)
	{
		if(pSharedSessions->m_phSharingSessions[i] == ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			pSharedSessions->m_phSharingSessions[i]=hSession;
			pSharedSessions->m_nSharingSessionsNumber++;

			ASM_ASSERT(pSharedSessions->m_nSharingSessionsNumber<=AsmMplSessionsInSharedSession);
			bFound = true;
		}
	}

	if(bFound == false)
	{
		status = ASM_COMMON_SESSION_STATUS_LIST_IS_FULL;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return status;
}

#ifndef DISABLE_SFM_DEPENDENCY
/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_FindEntryBySfmHandle(ASM_SFM_SESSION_HANDLE hSfmSession,
														  ASM_MPL_SESSION_DATA** ppSessionData)

{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_FindEntryBySfmHandle");

	if(ppSessionData == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
	}
	ASM_ERR_OK_GO(status);

	*ppSessionData = NULL;

	for(i = 0U; (i<AsmMplMaxSessions) && (*ppSessionData == NULL); i++)
	{
		if(Sessions[i].m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			if((Sessions[i].m_eFlags & ASM_MPL_SESSION_FLAG_SFM_SESSION_ON) > 0U)
			{
				if(Sessions[i].m_hSfmSession == hSfmSession)
				{
					*ppSessionData = &(Sessions[i]);
				}
			}
		}
	}

	if(*ppSessionData == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_FOUND;
	}
	ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	return status;
}
#endif
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_HandleSFMStateChange(const ASM_STATE_CHANGE_DATA* pData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_HandleSFMStateChange");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pData != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

#ifndef DISABLE_SFM_DEPENDENCY
	status = ASM_MPL_Session_FindEntryBySfmHandle(pData->m_hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);
#else
	status = ASM_MPL_Session_FindEntry(pData->m_hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);
#endif

	switch(pData->m_nStatus)
	{
	case ASM_SFM_STATUS_SESSION_SUSPENDED:
		status = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_SUSPENDED, false, false);
		break;
	case ASM_SFM_STATUS_CANCEL_ALL:
		status = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_CLOSED, false, false);
		break;
	case ASM_SFM_STATUS_SESSION_DESTROYED:
		status = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_DESTROYED, false, false);
		break;
	default:
		status = ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED;
		break;
	}

ASM_EXIT_POINT

	if(status == ASM_COMMON_SESSION_STATUS_NOT_FOUND)
	{
		ASM_LOG_WARNING_1("Unknown SFM session handle=%d is reported!!!", pData->m_hSession);
		status = ASM_COMMON_SESSION_STATUS_OK;
	}
	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_Release(ASM_COMMON_SESSION_HANDLE hSession)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;
	ASM_COMMON_SESSION_COMPLETION_CALLBACK pTempCallBack = NULL;
	uint8_t* pTempUserData = NULL;


	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_Release");

	if (hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	if (pSessionData->m_pUserData == NULL)
	{
		ASM_LOG_WARNING_0("Cannot complete session release as session data is in inconsistant state");
	}
	else
	{
		*((uint32_t*)pSessionData->m_pUserData) = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	}

	pTempCallBack = pSessionData->m_pCallback;
	pTempUserData = pSessionData->m_pUserData;

	if(pSessionData->m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE)
	{
		status = ASM_FSM_DestroyInstance (pSessionData->m_hFsm);
		pSessionData->m_hFsm = ASM_FSM_ILLEGAL_INSTANCE_HANDLE;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	}

	status = ASM_MPL_Session_ReleaseEvaluationContext(pSessionData);

	status = ASM_MPL_Session_FindSharedSessionEntry(hSession, &pSharedSession);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

    if(SYSTEM_STATUS_IS_OK(status) && (pSharedSession != NULL))
    {
        if (pSessionData->m_pUserData != NULL)
        {
            if(pSharedSession->m_nSharingSessionsNumber == 1U)
            {
                /* should destroy also the SO object associated with this shared session */
                *((uint32_t*)pSessionData->m_pUserData) = pSharedSession->m_hSharedSession;
                ASM_LOG_LOW_REPORT_1("single mpl session for shared session handle 0x%x, should free SO object ", *((uint32_t*)pSessionData->m_pUserData) );
            }
        }
        /* At this stage, remove all the shared session from the common session handle.
         * NOTE: There is always a possibility that the common session handle has been released,
         *       hence the need to release the shared session here as the common session handle's
         *       user data might not be available */
        status = ASM_MPL_Session_RemoveFromSharedSession(hSession, pSharedSession);
        ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
    }


	if((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SHREC_LOCATOR_ON) != 0u)
	{
		(void)SYSTEMLOCATOR_Delete(pSessionData->m_hShrecLocator);
	}

	if((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SOURCE_LOCATOR_ON) != 0u)
	{
		(void)SYSTEMLOCATOR_Delete(pSessionData->m_hSourceLocator);
	}

	if ((pSessionData->m_hServiceLocator != SYSTEMLOCATOR_ILLEGAL_HANDLE) && (pSessionData->m_hServiceLocator != SYSTEMLOCATOR_NULL_HANDLE))
	{
		(void) SYSTEMLOCATOR_Delete(pSessionData->m_hServiceLocator);
	}

	switch(pSessionData->m_eSessionType)
	{
	case E_ASM_TYPES_SESSION_TYPE_LIVE:
		ASM_LOG_MIL_DYNAMIC_LIVE_SUBST_SESSION_STOP(hSession);
		break;
	case E_ASM_TYPES_SESSION_TYPE_RECORD:
		ASM_LOG_MIL_DYNAMIC_RECORD_SUBST_SESSION_STOP(hSession);
		break;
	case E_ASM_TYPES_SESSION_TYPE_PLAYBACK:
		ASM_LOG_MIL_DYNAMIC_PLAY_SUBST_SESSION_STOP(hSession);
		break;
	case E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK:
		ASM_LOG_MIL_DYNAMIC_RB_PLAY_SUBST_SESSION_STOP(hSession);
		break;
	default:
		break;
	}

	status = ASM_MPL_Session_Initialize(pSessionData);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	if(pTempCallBack != NULL)
	{
		if (pTempUserData != NULL)
		{
			pTempCallBack(hSession, status, pTempUserData);
		}
	}

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);
	return status;
}

/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_SESSION_SendInput(const ASM_MPL_SESSION_DATA* pSessionData,
											   ASM_SFM_INTERACTION_INPUT fsm_input,
											   bool is_async,
											   bool is_action )
{
	SYSTEM_STATUS stat = ASM_COMMON_SESSION_STATUS_OK;
	ASM_FSM_MSG	msg;     /* message to be sent in case of asynchronous handling */

	DIAG_DECLARE_FUNCTION("ASM_MPL_SESSION_SendInput");
	ASM_LOG_FN_ENTRY();

	if (is_async == true)
	{
		/* send message to handle state transitions */
		msg.m_eInput	=	fsm_input;
		msg.m_hSession    =	pSessionData->m_hSession;
		stat = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_FSM_INPUT, (void*)(&msg),sizeof(msg));
	}
	else
	{
		/* process the input by the FSM immediately */
		if ((pSessionData != NULL) && (pSessionData->m_hSession != ASM_COMMON_SESSION_HANDLE_INVALID))
		{
			if (is_action == false)
			{
				stat = ASM_FSM_Input (pSessionData->m_hFsm, (uint16_t)fsm_input);
			}
			else
			{
				stat = ASM_FSM_SetNextInput (pSessionData->m_hFsm, (uint16_t)fsm_input);
			}
		}
	}

	ASM_ASSERT(SYSTEM_STATUS_IS_OK (stat));
	ASM_LOG_FN_EXIT(stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_HandleFSMInput(const ASM_FSM_MSG* pMessage)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
   	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_HandleFSMInput");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_CHECK_RAISE(pMessage != NULL, status, ASM_COMMON_SESSION_STATUS_INVALID_PARAMS);

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(pMessage->m_hSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	if(pSessionData->m_hFsm != ASM_FSM_ILLEGAL_INSTANCE_HANDLE)
	{
		status = ASM_MPL_SESSION_SendInput(pSessionData, pMessage->m_eInput, false, false);
	}

ASM_EXIT_POINT

	(void)ASM_MPL_Unlock(&bLocked, &status);
	ASM_LOG_FN_EXIT(status);
	return status;
}

/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_InitFSM(const ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS	stat = ASM_COMMON_SESSION_STATUS_OK;
  	ASM_FSM_INIT	init; /* FSM initialization structure */
	int8_t			name_str[20];

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_InitFSM");
	ASM_LOG_FN_ENTRY();
	/* initialize identical values for all fsm instances */
	memset( &init, 0, sizeof(ASM_FSM_INIT));

	init.fsm_definition_handle	= hAsmFsmDefinition;
	init.callback				= NULL;
	init.init_state				= (uint16_t)E_ASM_SFM_INETRACTION_STATE_NONE;
	init.timeout_callback		= NULL;

	/* create an associated finite state machine per item */
  	init.data = (void *)(pSessionData);

	stat = ASM_FSM_CreateInstance (&init, (ASM_FSM_INSTANCE_HANDLE*)(&(pSessionData->m_hFsm)));

	if (SYSTEM_STATUS_IS_OK (stat))
	{
		sprintf ((char *)name_str, "ASM_Ses:0x%08X", pSessionData ->m_hSession);
		stat = ASM_FSM_SetName ((pSessionData->m_hFsm), name_str);
	}

	ASM_LOG_FN_EXIT(stat);

	return stat;
}

static void ASM_MPL_Session_ProcessSCTE35SectiondataClbk(ASM_SFM_SECTION_REQUEST_HANDLE hSectionRequest)
{
	MCM_MEDIACONN_HANDLE hMediaConnection = MCM_MEDIACONN_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE hAsmSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ProcessSCTE35SectiondataClbk");
	ASM_LOG_FN_ENTRY();

	ASM_ERR_GO(hSectionRequest != NULL);

	hMediaConnection = CORE_GetXconnectionBySubTableHandle(hSectionRequest);
	ASM_ERR_GO(hMediaConnection != MCM_MEDIACONN_HANDLE_INVALID);

	status = ASM_MPL_Session_Find(hMediaConnection, &hAsmSession);
	ASM_JMP_GO(SYSTEM_STATUS_IS_OK(status));

	status = ASM_MPL_Session_FindEntry(hAsmSession, &pSessionData);
	ASM_ERR_OK_GO(status);
	ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

	pSessionData->m_pSfmSectionListener(hSectionRequest, status, hAsmSession, ASM_SFM_SECTION_HANDLE_INVALID);

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
}
/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_CreateSFMSession(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_CreateSFMSession");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_MIL_1("Create SFM Session with section callback %p", pSessionData->m_pSfmSectionListener);

#ifndef DISABLE_SFM_DEPENDENCY
/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
	status = SFM_API_SESSION_CreateSession(ASM_MPL_SFM_SESSION_MAX_BUFFER_SIZE,
		&(pSessionData->m_hSfmSession), pSessionData->m_pSfmSectionListener, pSessionData->m_pSfmStateListener);
	ASM_ERR_OK_GO(status);
#endif

	pSessionData->m_eFlags = pSessionData->m_eFlags | ASM_MPL_SESSION_FLAG_SFM_SESSION_ON;

ASM_EXIT_POINT
	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_AssignSFMConnection(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_AssignSFMConnection");
	ASM_LOG_FN_ENTRY();
	ASM_MPL_SECTION_FILTER_REQ_PARAMS   section_filter_req_params = {0};

	ASM_LOG_LOW_REPORT_3("Assign SFM Connection with m_hMediaConnection=0x%x, m_nRulesPID==0x%x  m_nSplicePID==0x%x",
												pSessionData->m_hMediaConnection,
												pSessionData->m_nRulesPID,
												pSessionData->m_nSplicePID);

#ifndef DISABLE_SFM_DEPENDENCY
/*Evo compilation is not working due to this SFM API dependecy,commented code to proceed with compilation for Evo.*/
	status = SFM_API_SESSION_AssignConnection(pSessionData->m_hSfmSession,
		pSessionData->m_hMediaConnection, SFM_API_SESSION_FlowLowRateLargeSections);
	ASM_ERR_OK_GO(status);
#endif
	/* it is possible that the Run of MCM connection occured after stop, so if filter section was already setup it should not be set up again */
	if(pSessionData->m_hRulesRequest == ASM_SFM_SECTION_REQUEST_HANDLE_INVALID)
	{
		pSessionData->m_RulesSectionFilter.tpid = pSessionData->m_nRulesPID;
		pSessionData->m_RulesSectionFilter.control = ASM_SFM_MPEG_COMMON_CONTROL_PRIORITY_LOW; /* Low priority */

		pSessionData->m_RulesSectionFilter.timeout = 0U; /* No timeout */
		pSessionData->m_RulesSectionFilter.usertag = (usWord_t)pSessionData->m_hSession;
		memset(pSessionData->m_RulesSectionFilter.mask,0x00,(uint32_t)ASM_SFM_MPEG_FILTER_LENGTH);
		/* first positive filter for the table id */
		pSessionData->m_RulesSectionFilter.value[0]  = ASMLIB_SCTE_35_TABLE_ID; /* Splice information table id */
		pSessionData->m_RulesSectionFilter.mode[0]=0x00U;
		pSessionData->m_RulesSectionFilter.mask[0]=0xFFU;
		/* second negative filter for the null message */
		pSessionData->m_RulesSectionFilter.value[11] = 0x00U;
		pSessionData->m_RulesSectionFilter.mode[11] = 0xFFU;
		pSessionData->m_RulesSectionFilter.mask[11]=0xFFU;

#ifdef ENABLE_ASM_TEST_TRIGGER
        /*Set Rule request handle*/
        pSessionData->m_hRulesRequest = ASM_TEST_SFM_SECTION_RULE_REQUEST_HANDLE;
#endif /*ENABLE_ASM_TEST_TRIGGER*/

#ifndef DISABLE_SFM_DEPENDENCY
/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
		status = SFM_API_MPEG_UserDefinedSectionRequestEx(pSessionData->m_hSfmSession, &(pSessionData->m_RulesSectionFilter),
				true, &(pSessionData->m_hRulesRequest));
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(pSessionData->m_hRulesRequest != ASM_SFM_SECTION_REQUEST_HANDLE_INVALID,
				status, ASM_COMMON_SESSION_STATUS_FAILURE);

#else
		memset(&section_filter_req_params,0x00,sizeof(ASM_MPL_SECTION_FILTER_REQ_PARAMS));

		section_filter_req_params.control = ASM_MPL_SECT_FILTER_CW_IS_CRC_REQUIRED;
		section_filter_req_params.timeout = ASM_MPL_SECT_FILTER_REQ_TIMEOUT;

		/* first positive filter for the table id */
		section_filter_req_params.value[0]= ASMLIB_SCTE_35_TABLE_ID; /* Splice information table id */
		section_filter_req_params.mode[0]=0x00U;
		section_filter_req_params.mask[0]=0xFFU;

		/* second negative filter for the null message */
		section_filter_req_params.value[11] = 0x00U;
		section_filter_req_params.mode[11] = 0xFFU;
		section_filter_req_params.mask[11]=0xFFU;

		pSessionData->m_hRulesRequest = (ASM_SFM_SECTION_REQUEST_HANDLE) CORE_EnableSISubTableBySectFiltParams(
                                      pSessionData->m_hMediaConnection,
                                      pSessionData->m_nRulesPID,
                                      ASMLIB_SCTE_35_TABLE_ID,
                                      &section_filter_req_params,
                                      ASM_MPL_Session_ProcessSCTE35SectiondataClbk);
		ASM_ERR_CHECK_RAISE(pSessionData->m_hRulesRequest != ASM_SFM_SECTION_REQUEST_HANDLE_INVALID,
                            status, ASM_COMMON_SESSION_STATUS_FAILURE);
#endif
	}

	/* it is possible that the Run of MCM connection occured after stop, so if filter section was already setup it should not be set up again */

	if(pSessionData->m_hSpliceRequest == ASM_SFM_SECTION_REQUEST_HANDLE_INVALID)
	{
		/* The only difference is a PID. The rules are acquired in the private section of the same 0xFC table */
		pSessionData->m_SpliceSectionFilter.tpid = pSessionData->m_nSplicePID;
		pSessionData->m_SpliceSectionFilter.control = ASM_SFM_MPEG_COMMON_CONTROL_PRIORITY_LOW; /* Low priority */

		pSessionData->m_SpliceSectionFilter.timeout = 0U; /* No timeout */
		pSessionData->m_SpliceSectionFilter.usertag = (usWord_t)pSessionData->m_hSession;
		memset(pSessionData->m_SpliceSectionFilter.mask,0x00,(uint32_t)ASM_SFM_MPEG_FILTER_LENGTH);
		/* first positive filter for the table id */
		pSessionData->m_SpliceSectionFilter.value[0]  = ASMLIB_SCTE_35_TABLE_ID; /* Splice information table id */
		pSessionData->m_SpliceSectionFilter.mode[0]=0U;
		pSessionData->m_SpliceSectionFilter.mask[0]=0xFFU;
		/* second negative filter for the null message */
		pSessionData->m_SpliceSectionFilter.value[11] = 0x00U;
		pSessionData->m_SpliceSectionFilter.mode[11] = 0xFFU;
		pSessionData->m_SpliceSectionFilter.mask[11]=0xFFU;

#ifdef ENABLE_ASM_TEST_TRIGGER
        /*Set Splice request handle*/
        pSessionData->m_hSpliceRequest = ASM_TEST_SFM_SECTION_SPLICE_REQUEST_HANDLE;
#endif /*ENABLE_ASM_TEST_TRIGGER*/

#ifndef DISABLE_SFM_DEPENDENCY
		/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
		status = SFM_API_MPEG_UserDefinedSectionRequestEx(pSessionData->m_hSfmSession, &(pSessionData->m_SpliceSectionFilter),
                                                          true, &(pSessionData->m_hSpliceRequest));
		ASM_ERR_OK_GO(status);
		ASM_ERR_CHECK_RAISE(pSessionData->m_hSpliceRequest != ASM_SFM_SECTION_REQUEST_HANDLE_INVALID,
			status, ASM_COMMON_SESSION_STATUS_FAILURE);
#else
		memset(&section_filter_req_params,0x00,sizeof(ASM_MPL_SECTION_FILTER_REQ_PARAMS));

		section_filter_req_params.control = ASM_MPL_SECT_FILTER_CW_IS_CRC_REQUIRED;
		section_filter_req_params.timeout = ASM_MPL_SECT_FILTER_REQ_TIMEOUT;

		/* first positive filter for the table id */
		section_filter_req_params.value[0]= ASMLIB_SCTE_35_TABLE_ID; /* Splice information table id */
		section_filter_req_params.mode[0]=0U;
		section_filter_req_params.mask[0]=0xFFU;

		/* second negative filter for the null message */
		section_filter_req_params.value[11] = 0x00U;
		section_filter_req_params.mode[11] = 0xFFU;
		section_filter_req_params.mask[11]=0xFFU;

		pSessionData->m_hSpliceRequest = (ASM_SFM_SECTION_REQUEST_HANDLE) CORE_EnableSISubTableBySectFiltParams(
                                      pSessionData->m_hMediaConnection,
                                      pSessionData->m_nSplicePID,
                                      ASMLIB_SCTE_35_TABLE_ID,
                                      &section_filter_req_params,
                                      ASM_MPL_Session_ProcessSCTE35SectiondataClbk);
		ASM_ERR_CHECK_RAISE(pSessionData->m_hSpliceRequest != ASM_SFM_SECTION_REQUEST_HANDLE_INVALID,
                            status, ASM_COMMON_SESSION_STATUS_FAILURE);
#endif
        }

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
/*lint -e818 function should corespond to the template for FSM actions */
static void ASM_MPL_Session_SuspendSFMConnection(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_SuspendSFMConnection");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_0("Suspend SFM Connection..");

#ifndef DISABLE_SFM_DEPENDENCY
/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/

	status = SFM_API_SESSION_Suspend(pSessionData->m_hSfmSession);
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}

#endif
	/*Notify Session Suspended to state listener*/
	pSessionData->m_pSfmStateListener(pSessionData->m_hSession,ASM_SFM_STATUS_SESSION_SUSPENDED);

	ASM_LOG_FN_EXIT(status);
}
/*lint +e818 function should corespond to the template for FSM actions */

/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_SuspendedSFMConnection(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_SuspendedSFMConnection");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_3("SFM Connection suspended m_bSuspendRequested=%d,m_bStopRequested=%d,m_bDestroyIsRequested=%d",
												pSessionData->m_bSuspendRequested,
												pSessionData->m_bStopRequested,
												pSessionData->m_bDestroyIsRequested);

	if(pSessionData->m_bSuspendRequested == true)
	{
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_SUSPENDED,
			(void*)(&(pSessionData->m_hSession)),sizeof(pSessionData->m_hSession));

		pSessionData->m_bSuspendRequested = false;
	}

	if(pSessionData->m_bStopRequested == true)
	{
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_STOPPED,
			(void*)(&(pSessionData->m_hSession)),sizeof(pSessionData->m_hSession));

		pSessionData->m_bStopRequested = false;
	}

	if(pSessionData->m_bDestroyIsRequested == true)
	{
		status = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_CLOSE, true, false);
	}

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}

	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_NotifySuspended(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_NotifySuspended");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_2("Notify SFM Session suspended/stopped m_bSuspendRequested=%d,m_bStopRequested=%d",
												pSessionData->m_bSuspendRequested,
												pSessionData->m_bStopRequested);

	if(pSessionData->m_bSuspendRequested == true)
	{
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_SUSPENDED,
			(void*)(&(pSessionData->m_hSession)),sizeof(pSessionData->m_hSession));

		pSessionData->m_bSuspendRequested = false;
	}

	if(pSessionData->m_bStopRequested == true)
	{
		status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_STOPPED,
			(void*)(&(pSessionData->m_hSession)),sizeof(pSessionData->m_hSession));

		pSessionData->m_bStopRequested = false;
	}

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}

	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_CloseSFMConnection(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_CloseSFMConnection");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_0("Close SFM Connection...");

	if(((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SFM_SESSION_ON) != 0u)
#ifndef DISABLE_SFM_DEPENDENCY
        &&(pSessionData->m_hSfmSession != ASM_SFM_SESSION_HANDLE_INVALID)
#endif
        )
	{
#ifndef DISABLE_SFM_DEPENDENCY
/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
		status = SFM_API_SESSION_CancelAllRequests(pSessionData->m_hSfmSession);
		ASM_ERR_OK_GO(status);
#else
		CORE_DisableSISubTable(pSessionData->m_hRulesRequest);
		CORE_DisableSISubTable(pSessionData->m_hSpliceRequest);
#endif
		pSessionData->m_hRulesRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;
		pSessionData->m_hSpliceRequest = ASM_SFM_SECTION_REQUEST_HANDLE_INVALID;

		/*Notify Close SFM connection to state listener*/
		pSessionData->m_pSfmStateListener(pSessionData->m_hSession,ASM_SFM_STATUS_CANCEL_ALL);
	}
	ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_ClosedSFMConnection(const ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ClosedSFMConnection");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_1("SFM Connection closed, m_bDestroyIsRequested=%d",pSessionData->m_bDestroyIsRequested);

	if(pSessionData->m_bDestroyIsRequested == true)
	{
		status = ASM_MPL_SESSION_SendInput(pSessionData, E_ASM_SFM_INTERACTION_INPUT_DESTROY, true, false);
	}

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}
	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_DestroySFMSession(const ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_DestroySFMSession");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_0("Destroy SFM Session..");

	if(((pSessionData->m_eFlags & ASM_MPL_SESSION_FLAG_SFM_SESSION_ON) != 0u)
#ifndef DISABLE_SFM_DEPENDENCY
        &&(pSessionData->m_hSfmSession != ASM_SFM_SESSION_HANDLE_INVALID)
#endif
        )
	{
#ifndef DISABLE_SFM_DEPENDENCY
/*Need to replaced with evo API once ready,commenting the fusion API now to proceed with compilation*/
		status = SFM_API_SESSION_DestroySession(pSessionData->m_hSfmSession);
		ASM_ERR_OK_GO(status);
#endif
		/*Notify SFM Session destroyed to state listener*/
		pSessionData->m_pSfmStateListener(pSessionData->m_hSession,ASM_SFM_STATUS_SESSION_DESTROYED);
	}

ASM_EXIT_POINT

	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
static void ASM_MPL_Session_ReleaseSFMSession(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ReleaseSFMSession");
	ASM_LOG_FN_ENTRY();

	ASM_LOG_LOW_REPORT_0("Release SFM Session..");

#ifndef DISABLE_SFM_DEPENDENCY
	pSessionData->m_hSfmSession = ASM_SFM_SESSION_HANDLE_INVALID;
#endif
	pSessionData->m_eFlags = pSessionData->m_eFlags & (~((uint32_t)ASM_MPL_SESSION_FLAG_SFM_SESSION_ON));

	status = ASM_SendMessage(E_ASM_EVENT_TYPE_SESSION_RELEASE, &(pSessionData->m_hSession),sizeof(pSessionData->m_hSession));

	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_ERROR_1("Failed with status = 0x%x", status);
	}

	ASM_LOG_FN_EXIT(status);
}

/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_ApplyConfiguration(void)
{
	SYSTEM_STATUS cfg_stat = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEMCONFIG_HANDLE		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t i = 0U;
	uint32_t value = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ApplyConfiguration");

	/* Do NOT assert in this function if config variables are missing and we use defaults - just raise a warning */

	if(AsmMplMemoryPool == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	cfg_stat = SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE,&cfg_handle);
	if ((!SYSTEM_STATUS_IS_OK(cfg_stat)) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
	{
		ASM_LOG_FATAL_1 ("Open ASMLIB Config File failed return status 0x%x",cfg_stat);
		cfg_stat = ASM_COMMON_STATUS_FAILURE;
	}

	if(SYSTEM_STATUS_IS_OK(cfg_stat))
	{
		cfg_stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
			ASMLIB_SESSION_MAX_SESSIONS, &AsmMplMaxSessions);
		if (!SYSTEM_STATUS_IS_OK(cfg_stat))
		{
			ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SESSIONS, cfg_stat);

			/* In non debug version we still want to load default values */
			AsmMplMaxSessions = ASMLIB_SESSION_MAX_SESSIONS_DEFAULT;
		}

		cfg_stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
			ASMLIB_SESSION_MAX_SHARED_SESSIONS, &AsmMplMaxSharedSessions);
		if (!SYSTEM_STATUS_IS_OK(cfg_stat))
		{
			ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SHARED_SESSIONS, cfg_stat);

			/* In non debug version we still want to load default values */
			AsmMplMaxSharedSessions = ASMLIB_SESSION_MAX_SHARED_SESSIONS_DEFAULT;
		}

		cfg_stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
			ASMLIB_SESSION_MAX_SESSIONS_IN_SHARED_SESSION, &AsmMplSessionsInSharedSession);
		if (!SYSTEM_STATUS_IS_OK(cfg_stat))
		{
			ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SESSIONS_IN_SHARED_SESSION, cfg_stat);

			/* In non debug version we still want to load default values */
			AsmMplSessionsInSharedSession = ASMLIB_SESSION_MAX_SESSIONS_IN_SHARED_SESSION_DEFAULT;
		}

		cfg_stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
											ASMLIB_ENABLE_SESSION_LIVE_STRATEGY, &value);
		if (!SYSTEM_STATUS_IS_OK(cfg_stat))
		{
			ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_ENABLE_SESSION_LIVE_STRATEGY, cfg_stat);
			value = ASMLIB_ENABLE_SESSION_LIVE_STRATEGY_DEFAULT;
		}
		enableLiveSessionStrategy = ((value == 0U)? false: true);

		cfg_stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
			ASMLIB_ENABLE_SESSION_RECORD_STRATEGY, &value);
		if (!SYSTEM_STATUS_IS_OK(cfg_stat))
		{
			ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_ENABLE_SESSION_RECORD_STRATEGY, cfg_stat);
			value = ASMLIB_ENABLE_SESSION_RECORD_STRATEGY_DEFAULT;
		}
		enableRecordSessionStrategy = ((value == 0U)? false: true);

		cfg_stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
			ASMLIB_SESSION_PROMO_BUFFER_SIZE_MAX, &AsmMplSessionsPromoBufferSize);
		if (!SYSTEM_STATUS_IS_OK(cfg_stat))
		{
			ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
				ASMLIB_SECTION_SESSION, ASMLIB_SESSION_PROMO_BUFFER_SIZE_MAX, cfg_stat);
			AsmMplSessionsPromoBufferSize = ASMLIB_SESSION_PROMO_BUFFER_SIZE_MAX_DEFAULT;
		}

		cfg_stat = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION,
		                                   ASMLIB_ENABLE_SESSION_RECORDING_ADSMART_CUES, &value);
		if (!SYSTEM_STATUS_IS_OK(cfg_stat))
		{
			 ASM_LOG_WARNING_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			                   ASMLIB_SECTION_SESSION, ASMLIB_ENABLE_SESSION_RECORDING_ADSMART_CUES, cfg_stat);
			 value = ASMLIB_ENABLE_SESSION_RECORDING_ADSMART_CUES_DEFAULT;
		}
		enableRecordingAdsmartCuesOn = ((value == 0U) ? false: true);
	}
	else
	{
		AsmMplMaxSessions = ASMLIB_SESSION_MAX_SESSIONS_DEFAULT;
		AsmMplMaxSharedSessions = ASMLIB_SESSION_MAX_SHARED_SESSIONS_DEFAULT;
		AsmMplSessionsInSharedSession = ASMLIB_SESSION_MAX_SESSIONS_IN_SHARED_SESSION_DEFAULT;
		enableLiveSessionStrategy = (ASMLIB_ENABLE_SESSION_LIVE_STRATEGY_DEFAULT==0)?false:true;
		enableRecordSessionStrategy = (ASMLIB_ENABLE_SESSION_RECORD_STRATEGY_DEFAULT==0)?false:true;
		AsmMplSessionsPromoBufferSize = ASMLIB_SESSION_PROMO_BUFFER_SIZE_MAX_DEFAULT;
		enableRecordingAdsmartCuesOn = (ASMLIB_ENABLE_SESSION_RECORDING_ADSMART_CUES_DEFAULT == 0)?false:true;
	}
	/* check that expected number of sessions is less or equal to the define */
	ASM_ASSERT(AsmMplMaxSessions<=ASM_MAX_SESSIONS_NUMBER);

	/*create allocators, allocate memory*/
	AsmMplPBagsAllocator = MEMMAN_API_CreateAllocatorP(AsmMplMemoryPool,(uint32_t)sizeof(ASM_MPL_SESSION_PBAG) * AsmMplMaxSessions, 1U , 0U);
	if(AsmMplPBagsAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ERR_OK_GO(status);
	}

	SessionPBags = MEMMAN_API_AllocElementP(AsmMplMemoryPool,AsmMplPBagsAllocator);
	if(SessionPBags== NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ERR_OK_GO(status);
	}

	AsmMplSessionsAllocator = MEMMAN_API_CreateAllocatorP(AsmMplMemoryPool,(uint32_t)sizeof(ASM_MPL_SESSION_DATA) * AsmMplMaxSessions, 1U , 0U);
	if(AsmMplSessionsAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ERR_OK_GO(status);
	}

	Sessions = MEMMAN_API_AllocElementP(AsmMplMemoryPool,AsmMplSessionsAllocator);
	if(Sessions== NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ERR_OK_GO(status);
	}

	AsmMplSharedSessionsAllocator = MEMMAN_API_CreateAllocatorP(AsmMplMemoryPool,(uint32_t)sizeof(ASM_MPL_SHARED_SESSION) * AsmMplMaxSharedSessions, 1U , 0U);
	if(AsmMplSharedSessionsAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ERR_OK_GO(status);
	}

	SharedSessions = MEMMAN_API_AllocElementP(AsmMplMemoryPool,AsmMplSharedSessionsAllocator);
	if(SharedSessions== NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ERR_OK_GO(status);
	}

	AsmMplSessionsInSharedSessionAllocator = MEMMAN_API_CreateAllocatorP(AsmMplMemoryPool,(uint32_t)sizeof(ASM_COMMON_SESSION_HANDLE) * AsmMplSessionsInSharedSession, AsmMplMaxSharedSessions , 0U);
	if(AsmMplSessionsInSharedSessionAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ERR_OK_GO(status);
	}

	for(i=0U; i<AsmMplMaxSharedSessions; i++)
	{
		SharedSessions[i].m_phSharingSessions = MEMMAN_API_AllocElementP(AsmMplMemoryPool,AsmMplSessionsInSharedSessionAllocator);
		if(SharedSessions[i].m_phSharingSessions== NULL)
		{
			status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ERR_OK_GO(status);
		}
	}

	if(AsmMplSessionsPromoBufferAllocator == NULL)
	{
		AsmMplSessionsPromoBufferAllocator = MEMMAN_API_CreateAllocatorP(AsmMplMemoryPool,(uint32_t)AsmMplSessionsPromoBufferSize, 1U , 0U);
		if(AsmMplSessionsPromoBufferAllocator == NULL)
		{
			status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ERR_OK_GO(status);
		}

	        AsmMplSessionsPromoBuffer = MEMMAN_API_AllocElementP(AsmMplMemoryPool, AsmMplSessionsPromoBufferAllocator);
		if(AsmMplSessionsPromoBuffer == NULL)
		{
			status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
			ASM_ERR_OK_GO(status);
		}
	}

ASM_EXIT_POINT
	if(cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		(void)SYSTEMCONFIG_CloseFile(cfg_handle);
	}
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;
}

/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_PrepareEvaluationContext(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;
	ATM_COMMON_CONTEXT_TYPE eRequiredContextType = E_ATM_COMMON_CONTEXT_TYPE_INVALID;
	ASM_MPL_SESSION_DATA* pTempSessionData = NULL;
	ATM_COMMON_CONTEXT_INFO	contextInfo;
	ATM_COMMON_HANDLE hEvaluationCursor = ATM_COMMON_HANDLE_INVALID;
	ATM_COMMON_CONTEXT_TYPE eOldContextType = E_ATM_COMMON_CONTEXT_TYPE_INVALID;
	ATM_COMMON_HANDLE hOldContext = ATM_COMMON_HANDLE_INVALID;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_PrepareEvaluationContext");

	if(pSessionData == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASM_MPL_Session_FindSharedSessionEntry(pSessionData->m_hSession, &pSharedSession);
	ASM_ERR_OK_GO(status);

	eOldContextType = pSharedSession->m_eContextType;
	hOldContext = pSharedSession->m_hContext;

	for(i=0U; i<pSharedSession->m_nSharingSessionsNumber; i++)
	{
		if(pSharedSession->m_phSharingSessions[i] != ASM_COMMON_SESSION_HANDLE_INVALID)
		{
			status = ASM_MPL_Session_FindEntry(pSharedSession->m_phSharingSessions[i], &pTempSessionData);
			ASM_ERR_OK_GO(status);

			if( (pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK) ||
				(pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) )
			{
				eRequiredContextType = E_ATM_COMMON_CONTEXT_TYPE_LOCAL;
			}
			else
			{
				if((pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) ||
					(pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
				{
					if(pTempSessionData->m_hEvaluationCursor != ATM_COMMON_HANDLE_INVALID)
					{
						hEvaluationCursor = pTempSessionData->m_hEvaluationCursor;
					}
					if(eRequiredContextType == E_ATM_COMMON_CONTEXT_TYPE_INVALID)
					{
						eRequiredContextType = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL;
					}
				}
				else
				{
					status = ASM_COMMON_SESSION_STATUS_NOT_SUPPORTED;
					ASM_ERR_OK_GO(status);
				}
			}
		}
	}

	ASM_LOG_LOW_REPORT_3("MID-6434: pSessionData->m_eSessionType=%d, m_hContext=0x%x, eRequiredContextType=%d",
							pSessionData->m_eSessionType,
							pSharedSession->m_hContext,
							eRequiredContextType);

	if(pSharedSession->m_hContext != ATM_COMMON_HANDLE_INVALID)
	{
		if(pSharedSession->m_eContextType != eRequiredContextType)
		{
			if(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
			{
				status = ATM_API_ChangeContextType(pSharedSession->m_hContext, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD);
				ASM_ERR_OK_GO(status);
			}
			else
			{
				status = ATM_API_ChangeContextType(pSharedSession->m_hContext, eRequiredContextType);
				ASM_ERR_OK_GO(status);
			}

			pSharedSession->m_eContextType = eRequiredContextType;
		}
	}
	else
	{
		memset(&contextInfo, 0, sizeof(contextInfo));
		if(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
		{
			contextInfo.context_type = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD;
		}
		else
		{
			contextInfo.context_type = eRequiredContextType;
		}
		status = ATM_API_CreateContext(&(pSharedSession->m_hContext), &contextInfo);
		ASM_ERR_OK_GO(status);

		pSharedSession->m_eContextType = eRequiredContextType;
	}

	if((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK) ||
		(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) ||
		(hEvaluationCursor == ATM_COMMON_HANDLE_INVALID))
	{
		/* For RB playback - create its own cursor in case in the future it will process metadata rules.
		Currently RB playback can only inherit record entries and can not evalute rules by its own. */
		status = ATM_API_CreateEvaluationCursor(&(pSessionData->m_hEvaluationCursor), pSharedSession->m_hContext);
		ASM_ERR_OK_GO(status);
	}
	else
	{
		pSessionData->m_hEvaluationCursor = hEvaluationCursor;
	}

	ASM_LOG_LOW_REPORT_3("hEvaluationCursor=%d, m_hContext = 0x%x, m_eContextType=%d",
							pSessionData->m_hEvaluationCursor,
							pSharedSession->m_hContext,
							pSharedSession->m_eContextType);

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));

	if((!SYSTEM_STATUS_IS_OK(status)) && (pSessionData != NULL))
	{
		if((pSessionData->m_hEvaluationCursor != ATM_COMMON_HANDLE_INVALID) &&
				((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK) ||
				((pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) ||
				(hEvaluationCursor == ATM_COMMON_HANDLE_INVALID))))
		{
			(void)ATM_API_DestroyEvaluationCursor(pSessionData->m_hEvaluationCursor);
		}

		if(pSharedSession != NULL)
		{
			if(hOldContext != ATM_COMMON_HANDLE_INVALID)
			{
				if(eOldContextType != pSharedSession->m_eContextType)
				{
					if(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
					{
						(void)ATM_API_ChangeContextType(pSharedSession->m_hContext, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD);
					}
					else
					{
						(void)ATM_API_ChangeContextType(pSharedSession->m_hContext, eOldContextType);
					}
					pSharedSession->m_eContextType = eOldContextType;
				}
			}
			else
			{
				if(pSharedSession->m_hContext != ATM_COMMON_HANDLE_INVALID)
				{
					(void)ATM_API_DestroyContext(pSharedSession->m_hContext);
					pSharedSession->m_hContext = ATM_COMMON_HANDLE_INVALID;
					pSharedSession->m_eContextType = E_ATM_COMMON_CONTEXT_TYPE_INVALID;
				}
			}
		}
	}

	return status;
}

/*----------------------------------------------------------------------------*/
static SYSTEM_STATUS ASM_MPL_Session_ReleaseEvaluationContext(ASM_MPL_SESSION_DATA* pSessionData)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	SYSTEM_STATUS temp_status = ASM_COMMON_SESSION_STATUS_OK;
	ASM_MPL_SHARED_SESSION* pSharedSession = NULL;
	ATM_COMMON_CONTEXT_TYPE eRequiredContextType = E_ATM_COMMON_CONTEXT_TYPE_INVALID;
	ASM_MPL_SESSION_DATA* pTempSessionData = NULL;
	bool bSaveCursor = false;
	bool bSaveContext = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_MPL_Session_ReleaseEvaluationContext");

	if(pSessionData == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASM_MPL_Session_FindSharedSessionEntry(pSessionData->m_hSession, &pSharedSession);
	ASM_ERR_OK_GO(status);

	if(pSharedSession->m_nSharingSessionsNumber > 1U)
	{
		bSaveContext = true;

		for(i=0U; i<pSharedSession->m_nSharingSessionsNumber; i++)
		{
			if((pSharedSession->m_phSharingSessions[i] != ASM_COMMON_SESSION_HANDLE_INVALID) &&
				(pSharedSession->m_phSharingSessions[i] != pSessionData->m_hSession))
			{
				temp_status = ASM_MPL_Session_FindEntry(pSharedSession->m_phSharingSessions[i], &pTempSessionData);
				ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
				if(SYSTEM_STATUS_IS_OK(status))
				{
					status = temp_status;
				}

				if(SYSTEM_STATUS_IS_OK(status))
				{
					if((pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK) ||
					   (pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK))
					{
						eRequiredContextType = E_ATM_COMMON_CONTEXT_TYPE_LOCAL;
					}
					else
					{
						if((pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) ||
							(pTempSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
						{
							if(eRequiredContextType == E_ATM_COMMON_CONTEXT_TYPE_INVALID)
							{
								eRequiredContextType = E_ATM_COMMON_CONTEXT_TYPE_GLOBAL;
							}

							if(pTempSessionData->m_hEvaluationCursor == pSessionData->m_hEvaluationCursor)
							{
								bSaveCursor = true;
							}
						}
					}
				}
			}
		}

	}

	if((bSaveCursor == false) && (pSessionData->m_hEvaluationCursor != ATM_COMMON_HANDLE_INVALID))
	{
		temp_status = ATM_API_DestroyEvaluationCursor(pSessionData->m_hEvaluationCursor);

		ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
		if(SYSTEM_STATUS_IS_OK(status))
		{
			status = temp_status;
		}

		pSessionData->m_hEvaluationCursor = ATM_COMMON_HANDLE_INVALID;
	}

	if(pSharedSession->m_hContext != ATM_COMMON_HANDLE_INVALID)
	{
		if(bSaveContext == false)
		{
			temp_status = ATM_API_DestroyContext(pSharedSession->m_hContext);
			if(SYSTEM_STATUS_IS_OK(temp_status))
			{
				pSharedSession->m_hContext = ATM_COMMON_HANDLE_INVALID;
				pSharedSession->m_eContextType = E_ATM_COMMON_CONTEXT_TYPE_INVALID;
			}

			ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
			if(SYSTEM_STATUS_IS_OK(status))
			{
				status = temp_status;
			}
		}
		else
		{
			if((eRequiredContextType != E_ATM_COMMON_CONTEXT_TYPE_INVALID) &&
				(pSharedSession->m_eContextType != eRequiredContextType))
			{
				if(pSessionData->m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD)
				{
					temp_status = ATM_API_ChangeContextType(pSharedSession->m_hContext, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD);
				}
				else
				{
					temp_status = ATM_API_ChangeContextType(pSharedSession->m_hContext, eRequiredContextType);
				}
				if(SYSTEM_STATUS_IS_OK(temp_status))
				{
					pSharedSession->m_eContextType = eRequiredContextType;
				}

				ASM_ASSERT(SYSTEM_STATUS_IS_OK(temp_status));
				if(SYSTEM_STATUS_IS_OK(status))
				{
					status = temp_status;
				}
			}
		}
	}

ASM_EXIT_POINT
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
	return status;
}

SYSTEM_STATUS ASMLIB_MPL_API_GetSessionType(ASM_COMMON_SESSION_HANDLE hSession,
											ASMLIB_SESSION_TYPE *eSessionType)
{
	SYSTEM_STATUS status = ASM_COMMON_SESSION_STATUS_OK;
	bool bLocked = false;
	ASM_MPL_SESSION_DATA* pSessionData = NULL;

	DIAG_DECLARE_FUNCTION("ASMLIB_MPL_API_GetSessionType");

	ASM_LOG_FN_ENTRY();

	*eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;

	if(AsmMplSessionInitialized == false)
	{
		status = ASM_COMMON_SESSION_STATUS_NOT_READY;
		ASM_ERR_OK_GO(status);
	}

	if (hSession == ASM_COMMON_SESSION_HANDLE_INVALID)
	{
		status = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ERR_OK_GO(status);
	}

	status = ASM_MPL_Lock(&bLocked);
	ASM_ERR_OK_GO(status);

	status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
	ASM_ERR_OK_GO(status);

	switch(pSessionData->m_eSessionType) {
	case E_ASM_TYPES_SESSION_TYPE_LIVE:
		*eSessionType = E_ASMLIB_SESSION_TYPE_LIVE;
		break;
	case E_ASM_TYPES_SESSION_TYPE_PLAYBACK:
		*eSessionType = E_ASMLIB_SESSION_TYPE_PLAYBACK;
		break;
	case E_ASM_TYPES_SESSION_TYPE_RECORD:
		*eSessionType = E_ASMLIB_SESSION_TYPE_RECORD;
		break;
	case E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK:
		*eSessionType = E_ASMLIB_SESSION_TYPE_RB_PLAYBACK;
		break;
	default:
		*eSessionType = E_ASMLIB_SESSION_TYPE_UNDEF;
		break;
	}

ASM_EXIT_POINT
	(void)ASM_MPL_Unlock(&bLocked, &status);

	ASM_LOG_FN_EXIT(status);

	return status;

}

#ifdef ENABLE_ASM_TEST_TRIGGER
void ASM_TEST_MPL_Session_ProcessSCTE35SectiondataClbk(ASM_SFM_SECTION_REQUEST_HANDLE SCTE35RequestHandle)
{
    MCM_MEDIACONN_HANDLE        hMediaConnection = MCM_MEDIACONN_HANDLE_INVALID;
    ASM_COMMON_SESSION_HANDLE   hSession         = ASM_COMMON_SESSION_HANDLE_INVALID;
    ASM_MPL_SESSION_DATA*       pSessionData     = NULL;
    SFM_API_SECTION_HANDLE      sectionHandle    = SFM_API_SECTION_HANDLE_INVALID;
    SYSTEM_STATUS               status           = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("ASM_TEST_MPL_Session_ProcessSCTE35SectiondataClbk");
    ASM_LOG_FN_ENTRY();

    hMediaConnection = ASM_TEST_Get_MediaConnection();
    ASM_ERR_CHECK_RAISE(hMediaConnection != MCM_MEDIACONN_HANDLE_INVALID, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

    status = ASM_MPL_Session_Find(hMediaConnection, &hSession);
    ASM_JMP_GO(SYSTEM_STATUS_IS_OK(status));

    status = ASM_MPL_Session_FindEntry(hSession, &pSessionData);
    ASM_ERR_OK_GO(status);
    ASM_ERR_CHECK_RAISE(pSessionData != NULL, status, ASM_COMMON_SESSION_STATUS_NOT_FOUND);

    /*Calling Section Listener*/
    ASM_LOG_LOW_REPORT_4("Calling Section Listener from ASM Test Thread:SCTE35RequestHandle = %d, status = 0x%x, hSession = 0x%x, sectionHandle = 0x%x",
                                                                                SCTE35RequestHandle,
                                                                                status,
                                                                                hSession,
                                                                                sectionHandle);
    pSessionData->m_pSfmSectionListener((ASM_SFM_SECTION_REQUEST_HANDLE)SCTE35RequestHandle, status, hSession, sectionHandle);

    ASM_EXIT_POINT

    ASM_LOG_FN_EXIT(status);
}
#endif /*ENABLE_ASM_TEST_TRIGGER*/

