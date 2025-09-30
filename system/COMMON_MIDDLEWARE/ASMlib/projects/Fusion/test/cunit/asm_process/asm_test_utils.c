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

#include "asm_test_common.h"
#include "asm_test_utils.h"
#include "systemobject_esi.h"
#include "systemobject_sci.h"
#include "systemobject_sai.h"
#include "asm_deviceman.h"
#include "asm_session.h"
#include "asm_mpl_session.h"
#include "asm_test_debug.h"
#include "asmlib_common.h"
#include "asmlib_mpl_api.h"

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
/*****************************************************************************\
  \Variables
\*****************************************************************************/
ASM_TEST_DEFINE_LOGGING_ID

static char *ShrecPath1 = "shrec_path 1";
static char *ShrecPath2 = "shrec_path 2";

static char *VFile1 = "vfile1";

SYSTEMLOCATOR_Handle RecSrcLocator1 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle RecSrcLocator2 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle RecDestLocator1 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle RecDestLocator2 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle LiveSrcLocator1 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle LiveSrcLocator2 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle LiveDestLocator1 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle LiveDestLocator2 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle PlaySrcLocator1 = SYSTEMLOCATOR_ILLEGAL_HANDLE;
SYSTEMLOCATOR_Handle rbPlaySrcLocator1 = SYSTEMLOCATOR_ILLEGAL_HANDLE;

static ASM_COMMON_SESSION_HANDLE LiveSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE LiveSessionConnection1 = 1U;
static ASM_COMMON_SESSION_HANDLE RecordSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE RecordSessionConnection1 = 2U;
static ASM_COMMON_SESSION_HANDLE LiveSession2 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE LiveSessionConnection2 = 3U;
static ASM_COMMON_SESSION_HANDLE RecordSession2 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE RecordSessionConnection2 = 4U;
static ASM_COMMON_SESSION_HANDLE PlaybackSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE PlaybackSessionConnection1 = 5U;
static ASM_COMMON_SESSION_HANDLE rbPlaybackSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE rbPlaybackSessionConnection1 = 6U;

static SYSTEMOBJECT_HANDLE RecordSciMsoHandle1;
static SYSTEMOBJECT_HANDLE LiveSciMsoHandle1;
static SYSTEMOBJECT_HANDLE RecordSciMsoHandle2;
static SYSTEMOBJECT_HANDLE LiveSciMsoHandle2;

static SYSTEMLOCATOR_Handle created_locator=SYSTEMLOCATOR_NULL_HANDLE;
static uint32_t Live1AsyncDestroyContexts = 0U;
static uint32_t Live1AsyncDestroyCursors = 0U;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void CreateRecordSession(uint32_t serviceLocType,
						 uint32_t pcatEntry,
						 char *pShrecPath,
						 SYSTEMLOCATOR_Handle *pSrcLoc,
						 SYSTEMLOCATOR_Handle *pDestLoc,
						 ASM_COMMON_SESSION_HANDLE *pRecSessionHandle);
						 
static void CreateLiveSession(uint32_t serviceLocType,
						 SYSTEMLOCATOR_Handle *pSrcLoc,
						 SYSTEMLOCATOR_Handle *pDestLoc,
						 ASM_COMMON_SESSION_HANDLE *pLiveSessionHandle);						 

static void CreatePlaySession(char *pVFile,
							  uint32_t pcatEntry,
							  SYSTEMLOCATOR_Handle *pSrcLoc,
							  ASM_COMMON_SESSION_HANDLE *pPlaySessionHandle);

static void CreateRBPlaySession(char *pVFile,
							  uint32_t pcatEntry,
							  SYSTEMLOCATOR_Handle *pSrcLoc,
							  ASM_COMMON_SESSION_HANDLE recSessionHandle,
							  ASM_COMMON_SESSION_HANDLE *pPlaySessionHandle);

static void AttachSessionConnection(MCM_MEDIACONN_HANDLE hMediaCon, 
									ASM_COMMON_SESSION_HANDLE hSessionHandle);						 

static void RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                           ASM_DEVICEMAN_Activity activity);

static void ListenerMSO(MCM_MEDIACONN_HANDLE h_media_connection,
                             SYSTEMOBJECT_TYPE mso_type,
                             SYSTEM_STATUS mso_status,
                             SYSTEMOBJECT_HANDLE mso_handle);	

static void ListenerActivityResponse(MCM_MEDIACONN_HANDLE h_media_connection,
                                                MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                ASM_DEVICEMAN_Activity activity,
                                                SYSTEM_STATUS status);							 
					
static void ASM_TEST_UTILS_SessionDestroyCallback (ASM_COMMON_SESSION_HANDLE hSession, 
												   SYSTEM_STATUS nStatus, 
												   void* pUserData);

static void ASM_TEST_UTILS_CheckAsyncDestroy(ASM_COMMON_SESSION_HANDLE hSession);


static void ASM_TEST_UTILS_SessionSuspendCallback (ASM_COMMON_SESSION_HANDLE hSession, 
	SYSTEM_STATUS nStatus, void* pUserData);

static void ASM_TEST_UTILS_CheckAsyncSuspend(ASM_COMMON_SESSION_HANDLE hSession);

static void ASM_TEST_UTILS_CheckContextAndCursor(ASM_COMMON_SESSION_HANDLE hSession,
	uint32_t nContexts,uint32_t nCursors, ATM_COMMON_CONTEXT_TYPE eType, uint32_t nTypeContexts);

void ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(ASM_COMMON_SESSION_HANDLE hSession, 
	ATM_COMMON_CONTEXT_TYPE eType, uint32_t* pnContexts, uint32_t* pnCursors, uint32_t* pnTypeContexts);

SYSTEMLOCATOR_Handle GetCreatedlocator(void);

/******************************************************************************\
  \Constants
\******************************************************************************/


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* create service locator */
void ASMTestCreateServiceLocator(uint32_t nConfigVersion, 
								 SYSTEMLOCATOR_Handle *phServiceLocator) 
{
	DIAG_DECLARE_FUNCTION("ASMTestCreateServiceLocator");

	ASM_TEST_TRY (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, phServiceLocator));
	switch (nConfigVersion)
	{
	case 1:
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(*phServiceLocator, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, 10));
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(*phServiceLocator, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, 10));
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(*phServiceLocator, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, 10));	 
		break;
	case 2:
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(*phServiceLocator, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, 15));
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(*phServiceLocator, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, 16));
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(*phServiceLocator, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, 17));	 
		break;
	}
}

void ASMTestCreateEventLocator(uint32_t nConfigVersion, 
							   uint32_t nEventID, 
							   SYSTEMLOCATOR_Handle *phEventLocator) 
{
	DIAG_DECLARE_FUNCTION("ASMTestCreateEventLocator");

	ASMTestCreateServiceLocator(nConfigVersion, phEventLocator);
	ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty (*phEventLocator, SYSTEMLOCATOR_PROPID_I_EVENT_ID, nEventID));
}

void ASMTestCreateShrecLocator(uint8_t* path_shrec, 
							   SYSTEMLOCATOR_Handle *phShrecLocator) 
{
	DIAG_DECLARE_FUNCTION("ASMTestCreateShrecLocator");

	ASM_TEST_TRY(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL,
		SYSTEMLOCATOR_TYPE_SHREC, phShrecLocator));

	ASM_TEST_TRY(SYSTEMLOCATOR_SetStringProperty(*phShrecLocator,
		SYSTEMLOCATOR_PROPID_S_SHARED_RECORD, path_shrec));
}

void ASMTestCreateVFileLocator(uint8_t* vfile_path, 
							   SYSTEMLOCATOR_Handle *phVFileLocator) 
{
	DIAG_DECLARE_FUNCTION("ASMTestCreateVFileLocator");

	ASM_TEST_TRY(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL,
		SYSTEMLOCATOR_TYPE_VFILE, phVFileLocator));

	ASM_TEST_TRY(SYSTEMLOCATOR_SetStringProperty(*phVFileLocator,
		SYSTEMLOCATOR_PROPID_S_VIRTUAL_FILE, vfile_path));
}
void ASMTestCreateDecoderLocator(SYSTEMLOCATOR_Handle *phDecoderLocator) 
{
	DIAG_DECLARE_FUNCTION("ASMTestCreateDecoderLocator");

	ASM_TEST_TRY(SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_LOCAL, SYSTEMLOCATOR_TYPE_OUTPUT_CONNECTION, phDecoderLocator));
}

/* Creates MSO object with splice and rules pid */
SYSTEM_STATUS ASMTestCreateSCTEMsoObject(SYSTEMOBJECT_HANDLE *sci_mso_handle,
                          uint32_t rules_pid,
                          uint32_t splice_pid)
{ 
	
    SYSTEM_STATUS mso_status = SYSTEMOBJECT_STATUS_NOT_OK;
    SYSTEMOBJECT_HANDLE esi_mso_handle_rules, esi_mso_handle_splice;

    //Create the parent object
    mso_status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, sci_mso_handle);
    CU_ASSERT_EQUAL(mso_status, SYSTEMOBJECT_STATUS_OK);

	mso_status = SYSTEMOBJECT_SetInteger(*sci_mso_handle, 
							SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, 
                            SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE);
    CU_ASSERT_EQUAL(mso_status, SYSTEMOBJECT_STATUS_OK);

    //Create the rule object and attach it to parent
    if ((mso_status == SYSTEMOBJECT_STATUS_OK) &&
        (rules_pid != SYSTEMOBJECT_ESI_ESTPID_INVALID))
    {
        mso_status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_ESI, &esi_mso_handle_rules);
        CU_ASSERT_EQUAL(mso_status, SYSTEMOBJECT_STATUS_OK);
        
        if (SYSTEMOBJECT_SetInteger(esi_mso_handle_rules, SYSTEMOBJECT_ESI_PROPID_I_TYPE, 
                                    SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_RULES) != SYSTEMOBJECT_STATUS_OK)
        {
            mso_status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
        else if (SYSTEMOBJECT_SetInteger(esi_mso_handle_rules, SYSTEMOBJECT_ESI_PROPID_I_RULES_PID, rules_pid) != SYSTEMOBJECT_STATUS_OK)
        {
            mso_status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
        else
        {
          //Now glue it together into the parent object 
            mso_status = SYSTEMOBJECT_AddChild(*sci_mso_handle, esi_mso_handle_rules);
        }
        CU_ASSERT_EQUAL(mso_status, SYSTEMOBJECT_STATUS_OK);
    }

    //Create the splice object and attach it to parent 
    if ((mso_status == SYSTEMOBJECT_STATUS_OK) &&
        (splice_pid != SYSTEMOBJECT_ESI_ESTPID_INVALID))
    {
        mso_status = SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_ESI, &esi_mso_handle_splice);
        CU_ASSERT_EQUAL(mso_status, SYSTEMOBJECT_STATUS_OK);
        
        if (SYSTEMOBJECT_SetInteger(esi_mso_handle_splice, SYSTEMOBJECT_ESI_PROPID_I_TYPE, 
                                    SYSTEMOBJECT_ESI_STREAM_TYPE_SCTE35_SPLICE_INFO) != SYSTEMOBJECT_STATUS_OK)
        {
            mso_status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
        else if (SYSTEMOBJECT_SetInteger(esi_mso_handle_splice, SYSTEMOBJECT_ESI_PROPID_I_SPLICE_INSERT_PID, splice_pid) != SYSTEMOBJECT_STATUS_OK)
        {
            mso_status = SYSTEMOBJECT_STATUS_NOT_OK;
        }
        else
        {
            /*Now glue it together into the parent object*/
            mso_status = SYSTEMOBJECT_AddChild(*sci_mso_handle, esi_mso_handle_splice);
        }
        CU_ASSERT_EQUAL(mso_status, SYSTEMOBJECT_STATUS_OK);
    }

    return(mso_status);
}

void InitAndRegisterMCM(void)
{
	DIAG_DECLARE_FUNCTION("InitAndRegisterMCM");

	ASM_TEST_TRY(ASM_DEVICEMAN_Init());
	ASM_TEST_TRY(ASM_DEVICEMAN_RegisterListenerMso(ListenerMSO));
	ASM_TEST_TRY(ASM_DEVICEMAN_RegisterActivityResponseListener(ListenerActivityResponse));
}

void UnregisterAndTermMCM(void)
{
	DIAG_DECLARE_FUNCTION("UnregisterAndTermMCM");

	ASM_TEST_TRY(ASM_DEVICEMAN_UnRegisterListenerMso(ListenerMSO));
	ASM_TEST_TRY(ASM_DEVICEMAN_UnRegisterActivityResponseListener(ListenerActivityResponse));
	ASM_TEST_TRY(ASM_DEVICEMAN_Term());
}

void InitASMSession(void)
{
	DIAG_DECLARE_FUNCTION("InitASMSession");

	ASM_TEST_TRY(ASM_SESSION_Init());
}

void TermASMSession(void)
{
	DIAG_DECLARE_FUNCTION("TermASMSession");

	ASM_TEST_TRY(ASM_SESSION_Terminate());
}

void ASM_TEST_UTILS_CheckContextAndCursor(ASM_COMMON_SESSION_HANDLE hSession,
										  uint32_t nContexts,
										  uint32_t nCursors,
										  ATM_COMMON_CONTEXT_TYPE eType,
										  uint32_t nTypeContexts)
{
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE phSessions[30U];
	uint32_t nSessionsNumber = 30U;
	ASM_MPL_SESSION data;
	bool bFound = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_TEST_UTILS_CheckContextAndCursor");

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession));

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));

	if(nSessionsNumber > 1)
	{
		ASM_CHECK_TRUE(nContexts == ASM_ATM_STUBS_GetNumOfContexts());
		ASM_CHECK_TRUE(nTypeContexts == ASM_ATM_STUBS_GetNumOfContextsByType(eType));
	}
	else
	{
		ASM_CHECK_TRUE(nContexts+1 == ASM_ATM_STUBS_GetNumOfContexts());
		ASM_CHECK_TRUE(nTypeContexts+1 == ASM_ATM_STUBS_GetNumOfContextsByType(eType));
	}

	ASM_TEST_TRY(ASM_MPL_Session_GetData(hSession, &data));

	/* for playback there is always different cursor, so check only record and live sessions */
	if((data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) || (data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
	{
		for(i=0;i<nSessionsNumber;i++)
		{
			if(phSessions[i] != hSession)
			{
				ASM_TEST_TRY(ASM_MPL_Session_GetData(phSessions[i], &data));

				if((data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) || 
					(data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
				{
					bFound = true;
					break;
				}
			}
		}
	}

	if(bFound == true)
	{
		ASM_CHECK_TRUE(nCursors == ASM_ATM_STUBS_GetNumOfCursors());
	}
	else
	{
		ASM_CHECK_TRUE(nCursors+1 == ASM_ATM_STUBS_GetNumOfCursors());
	}
}

void ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(ASM_COMMON_SESSION_HANDLE hSession, 
																   ATM_COMMON_CONTEXT_TYPE eType,
																   uint32_t* pnContexts,
																   uint32_t* pnCursors,
																   uint32_t* pnTypeContexts)
{
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE phSessions[30U];
	uint32_t nSessionsNumber = 30U;
	ASM_MPL_SESSION data;
	bool bFound = false;
	uint32_t i = 0U;

	DIAG_DECLARE_FUNCTION("ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy");

	bool bRecordAndPlayAreShared = false;


	ASM_TEST_TRY(ASM_MPL_Session_GetData(hSession, &data));


	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(hSession, &hSharedSession));

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));


	if(nSessionsNumber > 1)
	{

		/* if session of type Playback or RB Playback is destroyed and shared with record then
		   The LOCAL CONTEXT is supposed to be converted to GLOBAL and therefore the number of local contexts is decreased */
		if (data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_PLAYBACK ||
			data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK) {

			for(i=0;i<nSessionsNumber;i++) {
				if(phSessions[i] != hSession) {
					ASM_TEST_TRY(ASM_MPL_Session_GetData(phSessions[i], &data));

					if (data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD) {
						bRecordAndPlayAreShared = true;
					}
				}
			}
		}

		*pnContexts = ASM_ATM_STUBS_GetNumOfContexts();
		*pnTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(eType);

		if (bRecordAndPlayAreShared) {
			(*pnTypeContexts)--;
		}
	}
	else
	{
		*pnContexts = ASM_ATM_STUBS_GetNumOfContexts() - 1;
		*pnTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(eType) - 1;
	}



	/* for playback there is always different cursor, so check only record and live sessions */
	if((data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) || 
		(data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
	{
		for(i=0;i<nSessionsNumber;i++)
		{
			if(phSessions[i] != hSession)
			{
				ASM_TEST_TRY(ASM_MPL_Session_GetData(phSessions[i], &data));

				if((data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_LIVE) || 
					(data.m_eSessionType == E_ASM_TYPES_SESSION_TYPE_RECORD))
				{
					bFound = true;
					break;
				}
			}
		}
	}

	if(bFound == true)
	{
		*pnCursors = ASM_ATM_STUBS_GetNumOfCursors();
	}
	else
	{
		*pnCursors = ASM_ATM_STUBS_GetNumOfCursors()-1;
	}
}

void CreateAndRunRecord1(void)
{
	uint32_t serviceLocType = 1U;
	uint32_t pcatEntry =5U;
	uint32_t rules_pid = 1003U;
	uint32_t splice_pid = 1004U;	
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("CreateAndRunRecord1");

	nContexts = ASM_ATM_STUBS_GetNumOfContexts();
	nCursors = ASM_ATM_STUBS_GetNumOfCursors();
	nTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL);

	CreateRecordSession(serviceLocType, 
						pcatEntry, 
						ShrecPath1,
						&RecSrcLocator1,
						&RecDestLocator1,
						&RecordSession1);
						
	ASM_TEST_TRY(ASM_DEVICEMAN_Open(RecordSessionConnection1,
		                            MCM_MEDIACONN_HANDLE_INVALID,
									MCM_MEDIACONN_TYPE_RECORDING,
									RecSrcLocator1,
									RecDestLocator1));  	

	AttachSessionConnection(RecordSessionConnection1, RecordSession1);
	
	ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&RecordSciMsoHandle1,  rules_pid, splice_pid));
	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(RecordSessionConnection1, RecordSciMsoHandle1));
	
	ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(RecordSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(RecordSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);													

	ASM_TEST_UTILS_CheckContextAndCursor(RecordSession1, nContexts, nCursors, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL, nTypeContexts); 
}

MCM_MEDIACONN_HANDLE GetRecord1McConnection(void)
{
	return RecordSessionConnection1;
}

/*
void CreateAndRunRecord1WithMPLError(void)
{
	uint32_t serviceLocType = 1U;
	uint32_t pcatEntry =5U;
	uint32_t rules_pid = 1003U;
	uint32_t splice_pid = 1004U;	

	CreateRecordSession(serviceLocType, 
						pcatEntry, 
						ShrecPath1,
						&RecSrcLocator1,
						&RecDestLocator1,
						&RecordSession1);
						
	ASM_TEST_TRY(ASM_DEVICEMAN_Open(RecordSessionConnection1,
		                            MCM_MEDIACONN_HANDLE_INVALID,
									MCM_MEDIACONN_TYPE_RECORDING,
									RecSrcLocator1,
									RecDestLocator1));  	

	AttachSessionConnection(RecordSessionConnection1, RecordSession1);
	
	ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&RecordSciMsoHandle1,  rules_pid, splice_pid));
	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(RecordSessionConnection1, RecordSciMsoHandle1));
	
	ASM_TEST_FAILURE(ASM_DEVICEMAN_Prepare(RecordSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(RecordSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);													
}
*/

void StopAndDestroyRecord1(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("StopAndDestroyRecord1");

	ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(RecordSession1, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL, 
		&nContexts, &nCursors, &nTypeContexts);	

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(RecordSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
														ASM_DEVICEMAN_UNDEF);

	ASM_TEST_TRY(ASM_DEVICEMAN_Free(RecordSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
														ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Close(RecordSessionConnection1)); 
	
 	ASM_CHECK_TRUE(RecordSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(RecordSession1, ASM_TEST_UTILS_SessionDestroyCallback, NULL));	

	ASM_TEST_UTILS_CheckAsyncDestroy(RecordSession1);

	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (RecSrcLocator1));
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (RecDestLocator1));	

	ASM_CHECK_TRUE(nCursors == ASM_ATM_STUBS_GetNumOfCursors());
	ASM_CHECK_TRUE(nContexts == ASM_ATM_STUBS_GetNumOfContexts());
	ASM_CHECK_TRUE(nTypeContexts == ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL));
}

void StopRecord1(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("StopRecord1");

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(RecordSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP, ASM_DEVICEMAN_UNDEF);

	ASM_TEST_TRY(ASM_DEVICEMAN_Free(RecordSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE, ASM_DEVICEMAN_ActivityPrepareASM);

	AsmMsmStubsCallCloseListenerClbk();
    AsmMsmStubsCallRaspFreeListenerClbk();
}

void PrepareAndRunRecord1(void)
{
	uint32_t serviceLocType = 1U;
	uint32_t pcatEntry =5U;
	uint32_t rules_pid = 1003U;
	uint32_t splice_pid = 1004U;	
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("PrepareAndRunRecord1");

	ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(RecordSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE, ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(RecordSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN, ASM_DEVICEMAN_UNDEF);													
}


void StopAndDestroyRecord1WithMPLError(void)
{
	DIAG_DECLARE_FUNCTION("StopAndDestroyRecord1WithMPLError");

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(RecordSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
														ASM_DEVICEMAN_UNDEF);

	ASM_TEST_TRY(ASM_DEVICEMAN_Free(RecordSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
														ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_Time_DelayMilli(250U);

	ASM_TEST_FAILURE(ASM_DEVICEMAN_Close(RecordSessionConnection1)); 
	
 	ASM_CHECK_TRUE(RecordSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(RecordSession1, ASM_TEST_UTILS_SessionDestroyCallback, NULL));	

	ASM_TEST_UTILS_CheckAsyncDestroy(RecordSession1);

	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (RecSrcLocator1));
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (RecDestLocator1));	

}

void SaveDataWithErrorRecord1(void)
{
	uint8_t dummyData[5u];

	DIAG_DECLARE_FUNCTION("SaveDataWithErrorRecord1");

	ASM_TEST_FAILURE(ASMLIB_MPL_API_SaveData(RecordSession1,
		5,
		dummyData,
		i64zero));
}

void CreateAndRunPlayback1(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	nContexts = ASM_ATM_STUBS_GetNumOfContexts();
	nCursors = ASM_ATM_STUBS_GetNumOfCursors();
	nTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_LOCAL);

	CreatePlaySession(VFile1,6U,&PlaySrcLocator1,&PlaybackSession1);
						
	AttachSessionConnection(PlaybackSessionConnection1, PlaybackSession1);

	ASM_TEST_UTILS_CheckContextAndCursor(PlaybackSession1, nContexts, nCursors, E_ATM_COMMON_CONTEXT_TYPE_LOCAL, nTypeContexts); 
}

void StopAndDestroyPlayback1(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("StopAndDestroyPlayback1");

	ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(PlaybackSession1, E_ATM_COMMON_CONTEXT_TYPE_LOCAL, 
		&nContexts, &nCursors, &nTypeContexts);	

 	ASM_CHECK_TRUE(PlaybackSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(PlaybackSession1, ASM_TEST_UTILS_SessionDestroyCallback, NULL));	

	ASM_TEST_UTILS_CheckAsyncDestroy(PlaybackSession1);

	ASM_TEST_TRY (SYSTEMLOCATOR_Delete(PlaySrcLocator1));

	ASM_CHECK_TRUE(nTypeContexts == ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_LOCAL));
}

void CreateRbPlayback1(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	nContexts = ASM_ATM_STUBS_GetNumOfContexts();
	nCursors = ASM_ATM_STUBS_GetNumOfCursors();
	nTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_LOCAL);

	CreateRBPlaySession(VFile1,6U,&rbPlaySrcLocator1,RecordSession1,&rbPlaybackSession1);
						
	AttachSessionConnection(rbPlaybackSessionConnection1, rbPlaybackSession1);

	ASM_TEST_UTILS_CheckContextAndCursor(rbPlaybackSession1, nContexts, nCursors, 
										 E_ATM_COMMON_CONTEXT_TYPE_LOCAL, nTypeContexts+1); 
}

void StopAndDestroyRbPlayback1(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("StopAndDestroyRbPlayback1");

	ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(rbPlaybackSession1, E_ATM_COMMON_CONTEXT_TYPE_LOCAL, 
		&nContexts, &nCursors, &nTypeContexts);	

 	ASM_CHECK_TRUE(rbPlaybackSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(rbPlaybackSession1, ASM_TEST_UTILS_SessionDestroyCallback, NULL));	

	ASM_TEST_UTILS_CheckAsyncDestroy(rbPlaybackSession1);

	ASM_TEST_TRY (SYSTEMLOCATOR_Delete(rbPlaySrcLocator1));

	ASM_CHECK_TRUE(nTypeContexts == ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_LOCAL));
}

void CreateAndRunLive1(void)
{
	uint32_t serviceLocType = 1U;
	uint32_t rules_pid = 1003U;
	uint32_t splice_pid = 1004U;	
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("CreateAndRunLive1");

	nContexts = ASM_ATM_STUBS_GetNumOfContexts();
	nCursors = ASM_ATM_STUBS_GetNumOfCursors();
	nTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL);

	CreateLiveSession(serviceLocType, 
						&LiveSrcLocator1,
						&LiveDestLocator1,
						&LiveSession1);
						
	ASM_TEST_TRY(ASM_DEVICEMAN_Open(LiveSessionConnection1,
		                            MCM_MEDIACONN_HANDLE_INVALID,
									MCM_MEDIACONN_TYPE_LIVEVIEWING,
									LiveSrcLocator1,
									LiveDestLocator1));  	

	AttachSessionConnection(LiveSessionConnection1, LiveSession1);
	
	ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&LiveSciMsoHandle1,  rules_pid, splice_pid));
	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(LiveSessionConnection1, LiveSciMsoHandle1));
	
	ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(LiveSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(LiveSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);													

	ASM_TEST_UTILS_CheckContextAndCursor(LiveSession1, nContexts, nCursors, 
		E_ATM_COMMON_CONTEXT_TYPE_GLOBAL, nTypeContexts); 

}

MCM_MEDIACONN_HANDLE GetLive1McConnection(void)
{
	return LiveSessionConnection1;
}

void CreateAndRunLive1NoSCTE(void)
{
	uint32_t serviceLocType = 1U;
	uint32_t rules_pid = SYSTEMOBJECT_ESI_ESTPID_INVALID;
	uint32_t splice_pid = SYSTEMOBJECT_ESI_ESTPID_INVALID;	
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("CreateAndRunLive1NoSCTE");

	nContexts = ASM_ATM_STUBS_GetNumOfContexts();
	nCursors = ASM_ATM_STUBS_GetNumOfCursors();
	nTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL);

	CreateLiveSession(serviceLocType, 
						&LiveSrcLocator1,
						&LiveDestLocator1,
						&LiveSession1);
						
	ASM_TEST_TRY(ASM_DEVICEMAN_Open(LiveSessionConnection1,
		                            MCM_MEDIACONN_HANDLE_INVALID,
									MCM_MEDIACONN_TYPE_LIVEVIEWING,
									LiveSrcLocator1,
									LiveDestLocator1));  	

	AttachSessionConnection(LiveSessionConnection1, LiveSession1);
	
	ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&LiveSciMsoHandle1,  rules_pid, splice_pid));
	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(LiveSessionConnection1, LiveSciMsoHandle1));
	
	ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(LiveSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(LiveSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);													

	ASM_TEST_UTILS_CheckContextAndCursor(LiveSession1, nContexts, nCursors, 
		E_ATM_COMMON_CONTEXT_TYPE_GLOBAL, nTypeContexts); 

}


void StopAndDestroyLive1(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;
	
	DIAG_DECLARE_FUNCTION("StopAndDestroyLive1");

	ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(LiveSession1, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL,
		&nContexts, &nCursors, &nTypeContexts);	
	ASM_TEST_LOG_LOW_REPORT_1("nTypeContexts %d", nTypeContexts);

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(LiveSessionConnection1));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
														ASM_DEVICEMAN_UNDEF);

	ASM_TEST_TRY(ASM_DEVICEMAN_Free(LiveSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
														ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Close(LiveSessionConnection1)); 
	
 	ASM_CHECK_TRUE(LiveSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(LiveSession1, ASM_TEST_UTILS_SessionDestroyCallback, NULL));	
	
	ASM_TEST_UTILS_CheckAsyncDestroy(LiveSession1);

	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (LiveSrcLocator1));
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (LiveDestLocator1));	

	ASM_CHECK_TRUE(nCursors == ASM_ATM_STUBS_GetNumOfCursors());
	ASM_CHECK_TRUE(nContexts == ASM_ATM_STUBS_GetNumOfContexts());
	ASM_CHECK_TRUE(nTypeContexts == ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL));
}

void StopAndDestroyLive1AsyncPart1(void)
{
    uint32_t nTypeContexts = 0U;

    DIAG_DECLARE_FUNCTION("StopAndDestroyLive1AsyncPart1");
    ASM_TEST_LOG_FN_ENTRY();

    ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(LiveSession1, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL,
        &Live1AsyncDestroyContexts, &Live1AsyncDestroyCursors, &nTypeContexts);

    ASM_TEST_TRY(ASM_DEVICEMAN_Stop(LiveSessionConnection1));
    RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
                                                        ASM_DEVICEMAN_UNDEF);

    ASM_TEST_TRY(ASM_DEVICEMAN_Free(LiveSessionConnection1, ASM_DEVICEMAN_ActivityPrepareASM));
    RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
                                                        ASM_DEVICEMAN_ActivityPrepareASM);

    ASM_TEST_TRY(ASM_DEVICEMAN_Close(LiveSessionConnection1));

    ASM_CHECK_TRUE(LiveSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
    ASM_TEST_TRY(ASM_SESSION_Destroy(LiveSession1, ASM_TEST_UTILS_SessionDestroyCallback, NULL));
}

void StopAndDestroyLive1AsyncPart2(void)
{
    DIAG_DECLARE_FUNCTION("StopAndDestroyLive1AsyncPart2");
    ASM_TEST_LOG_FN_ENTRY();

    ASM_TEST_UTILS_CheckAsyncDestroy(LiveSession1);

    ASM_TEST_TRY (SYSTEMLOCATOR_Delete (LiveSrcLocator1));
    ASM_TEST_TRY (SYSTEMLOCATOR_Delete (LiveDestLocator1));

    ASM_CHECK_TRUE(Live1AsyncDestroyCursors == ASM_ATM_STUBS_GetNumOfCursors());
    ASM_CHECK_TRUE(Live1AsyncDestroyContexts == ASM_ATM_STUBS_GetNumOfContexts());
}

void CreateAndRunRecord2(void)
{
	uint32_t serviceLocType = 2U;
	uint32_t pcatEntry =6U;
	uint32_t rules_pid = 1005U;
	uint32_t splice_pid = 1006U;	
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("CreateAndRunRecord2");

	nContexts = ASM_ATM_STUBS_GetNumOfContexts();
	nCursors = ASM_ATM_STUBS_GetNumOfCursors();
	nTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL);

	CreateRecordSession(serviceLocType, 
						pcatEntry, 
						ShrecPath2,
						&RecSrcLocator2,
						&RecDestLocator2,
						&RecordSession2);
						
	ASM_TEST_TRY(ASM_DEVICEMAN_Open(RecordSessionConnection2,
		                            MCM_MEDIACONN_HANDLE_INVALID,
									MCM_MEDIACONN_TYPE_RECORDING,
									RecSrcLocator2,
									RecDestLocator2));  	

	AttachSessionConnection(RecordSessionConnection2, RecordSession2);
	
	ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&RecordSciMsoHandle2,  rules_pid, splice_pid));
	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(RecordSessionConnection2, RecordSciMsoHandle2));
	
	ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(RecordSessionConnection2, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(RecordSessionConnection2));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);													

	ASM_TEST_UTILS_CheckContextAndCursor(RecordSession2, nContexts, nCursors, 
		E_ATM_COMMON_CONTEXT_TYPE_GLOBAL, nTypeContexts); 

}

void StopAndDestroyRecord2(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("StopAndDestroyRecord2");

	ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(RecordSession2, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL,
		&nContexts, &nCursors, &nTypeContexts);	

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(RecordSessionConnection2));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
														ASM_DEVICEMAN_UNDEF);

	ASM_TEST_TRY(ASM_DEVICEMAN_Free(RecordSessionConnection2, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
														ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Close(RecordSessionConnection2)); 
	
 	ASM_CHECK_TRUE(RecordSession2 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(RecordSession2, ASM_TEST_UTILS_SessionDestroyCallback, NULL));	

	ASM_TEST_UTILS_CheckAsyncDestroy(RecordSession2);
	
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (RecSrcLocator2));
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (RecDestLocator2));	

	ASM_CHECK_TRUE(nCursors == ASM_ATM_STUBS_GetNumOfCursors());
	ASM_CHECK_TRUE(nContexts == ASM_ATM_STUBS_GetNumOfContexts());
	ASM_CHECK_TRUE(nTypeContexts == ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL));
}


void CreateAndRunLive2(void)
{
	uint32_t serviceLocType = 2U;
	uint32_t rules_pid = 1005U;
	uint32_t splice_pid = 1006U;	
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("CreateAndRunLive2");

	nContexts = ASM_ATM_STUBS_GetNumOfContexts();
	nCursors = ASM_ATM_STUBS_GetNumOfCursors();
	nTypeContexts = ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL);

	CreateLiveSession(serviceLocType, 
						&LiveSrcLocator2,
						&LiveDestLocator2,
						&LiveSession2);
						
	ASM_TEST_TRY(ASM_DEVICEMAN_Open(LiveSessionConnection2,
		                            MCM_MEDIACONN_HANDLE_INVALID,
									MCM_MEDIACONN_TYPE_LIVEVIEWING,
									LiveSrcLocator2,
									LiveDestLocator2));  	

	AttachSessionConnection(LiveSessionConnection2, LiveSession2);
	
	ASM_TEST_TRY(ASMTestCreateSCTEMsoObject(&LiveSciMsoHandle2,  rules_pid, splice_pid));
	ASM_TEST_TRY(ASM_DEVICEMAN_UpdateMediaSelectionObject(LiveSessionConnection2, LiveSciMsoHandle2));
	
	ASM_TEST_TRY(ASM_DEVICEMAN_Prepare(LiveSessionConnection2, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
                                                    ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Run(LiveSessionConnection2));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
                                                    ASM_DEVICEMAN_UNDEF);													

	ASM_TEST_UTILS_CheckContextAndCursor(LiveSession2, nContexts, nCursors,
		E_ATM_COMMON_CONTEXT_TYPE_GLOBAL, nTypeContexts); 

}

void StopAndDestroyLive2(void)
{
	uint32_t nContexts = 0U;
	uint32_t nCursors = 0U;
	uint32_t nTypeContexts = 0U;

	DIAG_DECLARE_FUNCTION("StopAndDestroyLive2");

	ASM_TEST_UTILS_GetExpectedNumOfContextsAndCursorsAfterDestroy(LiveSession2, E_ATM_COMMON_CONTEXT_TYPE_GLOBAL,
		&nContexts, &nCursors, &nTypeContexts);	

	ASM_TEST_TRY(ASM_DEVICEMAN_Stop(LiveSessionConnection2));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_STOP,
														ASM_DEVICEMAN_UNDEF);

	ASM_TEST_TRY(ASM_DEVICEMAN_Free(LiveSessionConnection2, ASM_DEVICEMAN_ActivityPrepareASM));
	RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE_FREE,
														ASM_DEVICEMAN_ActivityPrepareASM);

	ASM_TEST_TRY(ASM_DEVICEMAN_Close(LiveSessionConnection2)); 
	
 	ASM_CHECK_TRUE(LiveSession2 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(LiveSession2, ASM_TEST_UTILS_SessionDestroyCallback, NULL));	
	
	ASM_TEST_UTILS_CheckAsyncDestroy(LiveSession2);

	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (LiveSrcLocator2));
	ASM_TEST_TRY (SYSTEMLOCATOR_Delete (LiveDestLocator2));	

	ASM_CHECK_TRUE(nCursors == ASM_ATM_STUBS_GetNumOfCursors());
	ASM_CHECK_TRUE(nContexts == ASM_ATM_STUBS_GetNumOfContexts());
	ASM_CHECK_TRUE(nTypeContexts == ASM_ATM_STUBS_GetNumOfContextsByType(E_ATM_COMMON_CONTEXT_TYPE_GLOBAL));
}

void ResumeLiveSession1(void)
{
	DIAG_DECLARE_FUNCTION("ResumeLiveSession1");

	ASM_TEST_TRY(ASM_SESSION_Resume(LiveSession1));
}

void SuspendLiveSession1(void)
{
	DIAG_DECLARE_FUNCTION("SuspendLiveSession1");

	ASM_TEST_TRY(ASM_SESSION_Suspend(LiveSession1, ASM_TEST_UTILS_SessionSuspendCallback, NULL));

	ASM_TEST_UTILS_CheckAsyncSuspend(LiveSession1);
}

static void CreateRecordSession(uint32_t serviceLocType,
						 uint32_t pcatEntry,
						 char *pShrecPath,
						 SYSTEMLOCATOR_Handle *pSrcLoc,
						 SYSTEMLOCATOR_Handle *pDestLoc,
						 ASM_COMMON_SESSION_HANDLE *pRecSessionHandle)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	
	DIAG_DECLARE_FUNCTION("CreateRecordSession");

	*pRecSessionHandle = ASM_COMMON_SESSION_HANDLE_INVALID;

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_RECORD));

	ASMTestCreateServiceLocator(serviceLocType, pSrcLoc);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,*pSrcLoc));

	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,pcatEntry));

	ASMTestCreateShrecLocator((uint8_t*)pShrecPath, pDestLoc);
	ASM_TEST_TRY(ASM_SESSION_PBagSetShrec(hSessionPBag,*pDestLoc));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, pRecSessionHandle));
	ASM_CHECK_TRUE(*pRecSessionHandle != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	ASM_TEST_TRY(ASM_SESSION_Resume(*pRecSessionHandle));

}

static void CreatePlaySession(char *pVFile,
							  uint32_t pcatEntry,
							  SYSTEMLOCATOR_Handle *pSrcLoc,
							  ASM_COMMON_SESSION_HANDLE *pPlaySessionHandle)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle service_locator=SYSTEMLOCATOR_NULL_HANDLE;
	
	
	DIAG_DECLARE_FUNCTION("CreatePlaySession");

	*pPlaySessionHandle = ASM_COMMON_SESSION_HANDLE_INVALID;

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_PLAYBACK));

    ASMTestCreateServiceLocator( 1,&service_locator);
    
	ASMTestCreateVFileLocator((uint8_t*)pVFile, pSrcLoc);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,*pSrcLoc));

	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,pcatEntry));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, pPlaySessionHandle));
	ASM_CHECK_TRUE(*pPlaySessionHandle != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_SetServiceLocator(*pPlaySessionHandle,service_locator ));
    created_locator=service_locator;
    
    ASM_TEST_LOG_LOW_REPORT_1("created_locator %x", created_locator);

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	ASM_TEST_TRY(ASM_SESSION_Resume(*pPlaySessionHandle));
}


static void CreateRBPlaySession(char *pVFile,
							  uint32_t pcatEntry,
							  SYSTEMLOCATOR_Handle *pSrcLoc,
							  ASM_COMMON_SESSION_HANDLE recSessionHandle,
							  ASM_COMMON_SESSION_HANDLE *pRbPlaySessionHandle)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle service_locator=SYSTEMLOCATOR_NULL_HANDLE;
	
	DIAG_DECLARE_FUNCTION("CreateRBPlaySession");

	*pRbPlaySessionHandle = ASM_COMMON_SESSION_HANDLE_INVALID;

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_RB_PLAYBACK));

    ASMTestCreateServiceLocator( 1,&service_locator); 
    
	ASMTestCreateVFileLocator((uint8_t*)pVFile, pSrcLoc);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,*pSrcLoc));

	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,pcatEntry));

	ASM_TEST_TRY(ASM_SESSION_PBagSetSourceRecordSession(hSessionPBag, recSessionHandle));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, pRbPlaySessionHandle));
	ASM_CHECK_TRUE(*pRbPlaySessionHandle != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_SetServiceLocator(*pRbPlaySessionHandle,service_locator ));
    created_locator=service_locator;
    ASM_TEST_LOG_LOW_REPORT_1("created_locator %d", created_locator);
	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	ASM_TEST_TRY(ASM_SESSION_Resume(*pRbPlaySessionHandle));
}


static void CreateLiveSession(uint32_t serviceLocType,
						 SYSTEMLOCATOR_Handle *pSrcLoc,
						 SYSTEMLOCATOR_Handle *pDestLoc,
						 ASM_COMMON_SESSION_HANDLE *pLiveSessionHandle)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	
	DIAG_DECLARE_FUNCTION("CreateLiveSession");

	*pLiveSessionHandle = ASM_COMMON_SESSION_HANDLE_INVALID;

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_LIVE));

	ASMTestCreateServiceLocator(serviceLocType, pSrcLoc);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,*pSrcLoc));

	ASMTestCreateDecoderLocator(pDestLoc);

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, pLiveSessionHandle));
	ASM_CHECK_TRUE(*pLiveSessionHandle != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_SetServiceLocator(*pLiveSessionHandle,*pSrcLoc));
    
    
	if(serviceLocType==1)
	{
        created_locator=*pSrcLoc;
        ASM_TEST_LOG_LOW_REPORT_1("created_locator %x", created_locator);
    }
    else
    {
        ASM_TEST_LOG_LOW_REPORT_1("NOT setting created_locator as serviceLocType %d", serviceLocType);
    }
	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	ASM_TEST_TRY(ASM_SESSION_Resume(*pLiveSessionHandle));

}


static void AttachSessionConnection(MCM_MEDIACONN_HANDLE hMediaCon, 
									ASM_COMMON_SESSION_HANDLE hSessionHandle)
{
	DIAG_DECLARE_FUNCTION("AttachSessionConnection");

	ASM_CHECK_TRUE(hSessionHandle != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Attach(hSessionHandle,hMediaCon));
}

static void RequestMCMActivityNotification(MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                    ASM_DEVICEMAN_Activity activity)
{
	ASM_TEST_ACTIVITY_RESPONSE_DATA activity_response_data;
  DIAG_DECLARE_FUNCTION("RequestMCMActivityNotification");
  
	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
		sizeof(activity_response_data), &activity_response_data);
  
	CU_ASSERT_EQUAL_FATAL(activity_response_data.activity,activity);
	CU_ASSERT_EQUAL_FATAL(activity_response_data.activity_type, activity_type);
	ASM_TEST_LOG_LOW_REPORT_2("received notification of activity response. activity_type = %d, activity = %d\n", 
    activity_type, activity);
}

static void ListenerMSO(MCM_MEDIACONN_HANDLE h_media_connection,
                             SYSTEMOBJECT_TYPE mso_type,
                             SYSTEM_STATUS mso_status,
                             SYSTEMOBJECT_HANDLE mso_handle)
{

	SYSTEM_STATUS status;
	ASM_TEST_UPDATE_MSO_DATA update_mso_data;

  DIAG_DECLARE_FUNCTION("ListenerMSO");

	ASM_TEST_LOG_LOW_REPORT_1("ListenerMSO called for event = 0x%x", mso_type);
	update_mso_data.h_media_connection = h_media_connection;
	update_mso_data.object_handle = mso_handle;
  
	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_UpdateMSO_CALLED,
		(void*)&update_mso_data, sizeof(update_mso_data));
	
	if (SYSTEM_STATUS_IS_OK(status)) {
		  ASM_TEST_LOG_LOW_REPORT_1("called with status 0x%x", mso_status);
    status = SYSINIT_STATUS_OK;
	}
	else {
		ASM_TEST_LOG_ERROR_0("ASM_TEST_SYSTEMITC_API_PostEvent failed");
	}

  return;
}

static void ListenerActivityResponse(MCM_MEDIACONN_HANDLE h_media_connection,
                                                MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
                                                ASM_DEVICEMAN_Activity activity,
                                                SYSTEM_STATUS status)
{
	ASM_TEST_ACTIVITY_RESPONSE_DATA activity_response_data;
  
  DIAG_DECLARE_FUNCTION("ListenerActivityResponse");

	activity_response_data.activity = activity;
	activity_response_data.activity_type = activity_type;
  
	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_ActivityResposnse_CALLED,
		(void*)&activity_response_data, sizeof(activity_response_data));
	
	if (SYSTEM_STATUS_IS_OK(status)) {
		  ASM_TEST_LOG_LOW_REPORT_1("ListenerActivityResponse called with status 0x%x", status);
    status = SYSINIT_STATUS_OK;
	}
	else {
		ASM_TEST_LOG_ERROR_0("ASM_TEST_SYSTEMITC_API_PostEvent failed");
	}

  return;
}

static void ASM_TEST_UTILS_SessionSuspendCallback (ASM_COMMON_SESSION_HANDLE hSession, 
												   SYSTEM_STATUS nStatus, 
												   void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

	notification.m_hSession = hSession;
	notification.m_nStatus = nStatus;
	notification.m_pUserData = pUserData;

	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SESSION_SUSPENDED,(void*)&notification, sizeof(notification));
}


static void ASM_TEST_UTILS_SessionDestroyCallback (ASM_COMMON_SESSION_HANDLE hSession, 
                                                   SYSTEM_STATUS nStatus,
                                                   void* pUserData)
{
    SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
    ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

    DIAG_DECLARE_FUNCTION(__func__);
    ASM_TEST_LOG_FN_ENTRY();

    notification.m_hSession = hSession;
    notification.m_nStatus = nStatus;
    notification.m_pUserData = pUserData;

    status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
    ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,(void*)&notification, sizeof(notification));

    ASM_TEST_LOG_FN_EXIT("");
}

static void ASM_TEST_UTILS_CheckAsyncSuspend(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

    DIAG_DECLARE_FUNCTION(__func__);

    notification.m_nStatus = ASM_COMMON_STATUS_FAILURE;

    ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
        ASM_TEST_ASYNC_EVENT_TYPE_SESSION_SUSPENDED,
        sizeof(notification), &notification);

    ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(notification.m_nStatus));
    ASM_CHECK_TRUE(notification.m_hSession==hSession);
}

static void ASM_TEST_UTILS_CheckAsyncDestroy(ASM_COMMON_SESSION_HANDLE hSession)
{
    ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

    DIAG_DECLARE_FUNCTION(__func__);
    ASM_TEST_LOG_FN_ENTRY();

    notification.m_nStatus = ASM_COMMON_STATUS_FAILURE;

    ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
        ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,
        sizeof(notification), &notification);

    ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(notification.m_nStatus));
    ASM_CHECK_TRUE(notification.m_hSession==hSession);

    if(notification.m_hSession == LiveSession1)
    {
        LiveSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
    }
    if(notification.m_hSession == LiveSession2)
    {
        LiveSession2 = ASM_COMMON_SESSION_HANDLE_INVALID;
    }
    else if(notification.m_hSession == RecordSession1)
    {
        RecordSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
    }
    else if(notification.m_hSession == RecordSession2)
    {
        RecordSession2 = ASM_COMMON_SESSION_HANDLE_INVALID;
    }
    else if(notification.m_hSession == PlaybackSession1)
    {
        PlaybackSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
    }

    ASM_TEST_LOG_FN_EXIT("");
}

void ASMTestCheckMCMSAINotification(MCM_MEDIACONN_HANDLE h_media_connection, 
							uint8_t* expectedPromoBuffer, uint32_t expectedPromoBufferSize, bool expectingPromo)
{
	SYSTEM_STATUS status;
	ASM_TEST_UPDATE_MSO_DATA update_mso_data;
	uint8_t promoBuffer[1024];
	uint32_t promoBufferSize = 1024;
	SYSTEMOBJECT_TYPE mso_type;
	uint32_t type;
	uint32_t i = 0;
	

	DIAG_DECLARE_FUNCTION("ASM_TEST_UTILS_CheckMCMSAINotification");

	status = ASM_TEST_asyncEventQueue_readEventWithTimeout(ASM_TEST_asyncEventQueue_getQueue(),
						ASM_TEST_ASYNC_EVENT_TYPE_UpdateMSO_CALLED,
						sizeof(update_mso_data), (void*)&update_mso_data, ASM_TEST_ASYNC_EVENT_QUEUE_PENDING_TIME);
	if(expectingPromo)
	{
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
		ASM_CHECK_TRUE(update_mso_data.h_media_connection == h_media_connection);

		status = SYSTEMOBJECT_GetType(update_mso_data.object_handle, &mso_type);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
		ASM_CHECK_TRUE(mso_type == SYSTEMOBJECT_TYPE_SAI);

		status = SYSTEMOBJECT_GetInteger(update_mso_data.object_handle, SYSTEMOBJECT_SAI_PROPID_I_TYPE, &type);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
		ASM_CHECK_TRUE(type == SYSTEMOBJECT_SAI_TYPE_TSA_PROMO);

		status = SYSTEMOBJECT_GetByteArray(update_mso_data.object_handle, SYSTEMOBJECT_SAI_PROPID_BA_PAYLOAD, promoBuffer, &promoBufferSize);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
		ASM_CHECK_TRUE(promoBufferSize == expectedPromoBufferSize);
		for(i = 0; i<expectedPromoBufferSize; i++)
		{
			ASM_CHECK_TRUE(expectedPromoBuffer[i] == promoBuffer[i]);
		}

		status = SYSTEMOBJECT_Delete(update_mso_data.object_handle);
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(status));
	}
	else
	{
		ASM_TEST_LOG_LOW_REPORT_0("Expecting timeout as not promo");
		ASM_CHECK_TRUE(status == SYSTEMITC_TIMEOUT);
	}
}		

/*This function is implemented to retrieve the service locator for Live,Playback and RBPlayback*/
SYSTEMLOCATOR_Handle GetCreatedlocator()
{
    DIAG_DECLARE_FUNCTION("GetCreatedlocator");  
    ASM_TEST_LOG_LOW_REPORT_1("returned service_locator %x", created_locator);;
    return created_locator;
}

ASM_COMMON_SESSION_HANDLE GetRecord1SessionHandle(void)
{
	return 	RecordSession1;
}

ASM_COMMON_SESSION_HANDLE GetRecord2SessionHandle(void)
{
	return 	RecordSession2;
}
ASM_COMMON_SESSION_HANDLE GetLive1SessionHandle(void)
{
	return 	LiveSession1;
}
ASM_COMMON_SESSION_HANDLE GetLive2SessionHandle(void)
{
	return 	LiveSession2;
}

ASM_COMMON_SESSION_HANDLE GetPlay1SessionHandle(void)
{
	return 	PlaybackSession1;
}

ASM_COMMON_SESSION_HANDLE GetRbPlay1SessionHandle(void)
{
	return 	rbPlaybackSession1;
}

