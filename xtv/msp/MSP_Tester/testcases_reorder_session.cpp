#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;

#define TESTCASES_REORDER_SESSION
#ifdef TESTCASES_REORDER_SESSION

void SetupTranscodeQueue(MEDIA_SESSION_HANDLE *msp_session_handle,
					MEDIA_SESSION_HANDLE *msp_session_handle_queued);
void SetupTranscodeQueue_TestCase3(MEDIA_SESSION_HANDLE *session_handles);
void SetupTranscodeQueue_TestCase5(MEDIA_SESSION_HANDLE *session_handles);
void SetupQueue_TestCase_BringActiveOnTop(MEDIA_SESSION_HANDLE *session_handles);

struct msp_reorder_session
{
	MEDIA_SESSION_HANDLE msp_session_handle;
	MEDIA_SESSION_HANDLE msp_session_handle_queued;

	~msp_reorder_session()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle_queued);
	}

};
#if 1
BMOCK_TEST(msp_reorder_session, TestCase_ReorderSession_1)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;
	MEDIA_SESSION_EVENT mspEvent;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;


	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupTranscodeQueue(&msp_session_handle, &msp_session_handle_queued);
	BMOCK_CREATE_MOCK(APIDestroyContext);
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCaseReorderSessions_1();

	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, msp_session_handle_queued, 1, 0); // 1-new_posn; 0-user_data
	expected_status = MSP_STATUS_ASYNC;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
//	//printf("TestCase_ReorderSession_1: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

// Give stopped notification for the active session that was stopped for reordering
	mspEvent.src_handle = 1; //hardcoded in UP stub
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	expected_status = 0;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_1: Reordering TestCase complete\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);
}
#endif
void SetupTranscodeQueue(MEDIA_SESSION_HANDLE *msp_session_handle,
					MEDIA_SESSION_HANDLE *msp_session_handle_queued)
{
	// set up 1 active, 1 queued sessions
	SESSION_INIT_INFO session_init_info;
	MSP_STATUS msp_status , msp_expected_status;
	MEDIA_SESSION_EVENT mspEvent;

//active session
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase3();

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, msp_session_handle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

/* give session started notification, else m_transcodeStatus will not be set to started - 
   this will pose problem when stopping */
	mspEvent.src_handle = 1;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = *msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

//queued session
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_QueueSession(); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams_2(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, msp_session_handle_queued);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	/* Print queue for verification */
	//printf("********************************Before reordering ************\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
	BMOCK_VERIFY;
}

BMOCK_TEST(msp_reorder_session, TestCase_ReorderSession_2)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;
	MEDIA_SESSION_EVENT mspEvent;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;

	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupTranscodeQueue(&msp_session_handle, &msp_session_handle_queued);
	BMOCK_CREATE_MOCK(APIDestroyContext);
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCaseReorderSessions_2();

	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, msp_session_handle, 2, 0); // 2-new_posn; 0-user_data
	expected_status = MSP_STATUS_ASYNC;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_2: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

// Give stopped notification for the active session that was stopped for reordering
	mspEvent.src_handle = 1; //hardcoded in UP stub
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	expected_status = 0;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_2: Reordering TestCase complete \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);
}

struct msp_reorder_session_tc3
{
	MEDIA_SESSION_HANDLE session_handles[4];
	
	~msp_reorder_session_tc3()
	{
		for(int i=0; i<4; i++)
		{
			(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(session_handles[i]);
		}
	}
};

void SetupTranscodeQueue_TestCase3(MEDIA_SESSION_HANDLE *session_handles)
{
// set up 1 active, 3 queued sessions
	SESSION_INIT_INFO session_init_info;
	MSP_STATUS msp_status , msp_expected_status;
	MEDIA_SESSION_EVENT mspEvent;
	MEDIA_SESSION_HANDLE *ptrSessionHandle = session_handles;
	unsigned short prog_handles[4];
	int progHandleIndex = 0;
	PROGRAM_DETAILS src_prog_details = {0};
	PROGRAM_DETAILS dest_prog_details = {0};

//active session
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase3();

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	prog_handles[progHandleIndex] = 20; //need to remove this later
	progHandleIndex++;
	BMOCK_VERIFY;
/* give session started notification, else m_transcodeStatus will not be set to started - 
   this will pose problem when stopping */
	mspEvent.src_handle = 1;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = *session_handles;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

//queued session 1
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 4;
	src_prog_details.prog_handle = 40;
	dest_prog_details.prog_id = 5;
	dest_prog_details.prog_handle = 50;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupQueuedSession(src_prog_details,
																dest_prog_details,
																2, // list_posn
																2, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

//queued session 2
	ptrSessionHandle++;
	CreateXCatalogMocks();
	memset(&src_prog_details, 0, sizeof(src_prog_details));
	memset(&dest_prog_details, 0, sizeof(dest_prog_details));

	src_prog_details.prog_id = 6;
	src_prog_details.prog_handle = 60;
	dest_prog_details.prog_id = 7;
	dest_prog_details.prog_handle = 70;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupQueuedSession(src_prog_details,
																dest_prog_details,
																3, // list_posn
																3, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

//queued session 3
	ptrSessionHandle++;
	CreateXCatalogMocks();
	memset(&src_prog_details, 0, sizeof(src_prog_details));
	memset(&dest_prog_details, 0, sizeof(dest_prog_details));

	src_prog_details.prog_id = 8;
	src_prog_details.prog_handle = 80;
	dest_prog_details.prog_id = 9;
	dest_prog_details.prog_handle = 90;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupQueuedSession(src_prog_details,
																dest_prog_details,
																4, // list_posn
																4, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;
	/* Print queue for verification */
	//printf("Before reordering \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_reorder_session_tc3, TestCase_ReorderSession_3)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupTranscodeQueue_TestCase3(&session_handles[0]); // [{I1: A}, {I2: Q}, {I3: Q}, {I4: Q}]

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCaseReorderSessions_3();
	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[3], 2, 0); // 2-new_posn-ie move I4 to 2nd posn, 0-user_data
	expected_status = MSP_STATUS_OK;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_3 Complete: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);
}

BMOCK_TEST(msp_reorder_session_tc3, TestCase_ReorderSession_4)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupTranscodeQueue_TestCase3(&session_handles[0]); // [{I1: A}, {I2: Q}, {I3: Q}, {I4: Q}]

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCaseReorderSessions_4();
	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[1], 4, 0); // 4-new_posn-ie move I2 to 4th posn, 0-user_data
	expected_status = MSP_STATUS_OK;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_3 Complete: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);
}

struct msp_reorder_session_tc5
{
	MEDIA_SESSION_HANDLE session_handles[3];

	~msp_reorder_session_tc5()
	{
		for(int i=0; i<3; i++)
		{
			(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(session_handles[i]);
		}
	}
};

BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_5)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupTranscodeQueue_TestCase5(&session_handles[0]);

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_ReorderSession_5();
	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[2], 1, 0); // 1-new_posn-ie move I3 to 2nd posn, 0-user_data
	expected_status = MSP_STATUS_INVALID_REQUEST;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_5 Complete: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);
}

void SetupTranscodeQueue_TestCase5(MEDIA_SESSION_HANDLE *session_handles)
{
// set up 1 active, 2 scheduled sessions
	SESSION_INIT_INFO session_init_info;
	MSP_STATUS msp_status , msp_expected_status;
	MEDIA_SESSION_EVENT mspEvent;
	MEDIA_SESSION_HANDLE *ptrSessionHandle = session_handles;
	unsigned short prog_handles[4];
	int progHandleIndex = 0;
	PROGRAM_DETAILS src_prog_details = {0};
	PROGRAM_DETAILS dest_prog_details = {0};

//active session
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase3();

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	prog_handles[progHandleIndex] = 20; //need to remove this later
	progHandleIndex++;
	BMOCK_VERIFY;
/* give session started notification, else m_transcodeStatus will not be set to started - 
   this will pose problem when stopping */
	mspEvent.src_handle = 1;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = *session_handles;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

//scheduled session 1
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 4;
	src_prog_details.prog_handle = 40;
	dest_prog_details.prog_id = 5;
	dest_prog_details.prog_handle = 50;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																2, // list_posn
																2, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

//scheduled session 2
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 6;
	src_prog_details.prog_handle = 60;
	dest_prog_details.prog_id = 7;
	dest_prog_details.prog_handle = 70;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																3, // list_posn
																3, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("Queue setup \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_6)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupTranscodeQueue_TestCase5(&session_handles[0]);

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_ReorderSession_6();
	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[0], 3, 0); // 3-new_posn-ie move I1 to 3rd posn, 0-user_data
	expected_status = MSP_STATUS_INVALID_REQUEST;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_5 Complete: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);
}




//#define TEST_ACTIVE_ON_TOP
#ifdef TEST_ACTIVE_ON_TOP
struct msp_session
{
	MEDIA_SESSION_HANDLE session_handles[4];

	~msp_session()
	{
		for(int i=0; i<4; i++)
		{
			(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(session_handles[i]);
		}
	}
};
void PrintList(List list);
BMOCK_TEST(msp_session, TestCase_ActiveOnTop)
{
	SESSION_INIT_INFO session_init_info;
	MSP_STATUS msp_status , msp_expected_status;
	MEDIA_SESSION_EVENT mspEvent;
	MEDIA_SESSION_HANDLE *ptrSessionHandle = session_handles;
	unsigned short prog_handles[4];
	int progHandleIndex = 0;
	PROGRAM_DETAILS src_prog_details = {0};
	PROGRAM_DETAILS dest_prog_details = {0};

//scheduled session 1
	CreateXCatalogMocks();

	src_prog_details.prog_id = 4;
	src_prog_details.prog_handle = 40;
	dest_prog_details.prog_id = 5;
	dest_prog_details.prog_handle = 50;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																1, // list_posn
																1, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

//active session
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 3;
	src_prog_details.prog_handle = 30;
	dest_prog_details.prog_id = 2;
	dest_prog_details.prog_handle = 20;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;

	SetBMockExpectations_XCatalog_TestCase_SetupActiveSession(src_prog_details,
																dest_prog_details,
																2, // list_posn
																2, // num-of-sessions created so far
																&prog_handles[0]);

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;
/* give session started notification, else m_transcodeStatus will not be set to started - 
   this will pose problem when stopping */
	mspEvent.src_handle = 1;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = session_handles[1];
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

// scheduled session 2
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 6;
	src_prog_details.prog_handle = 60;
	dest_prog_details.prog_id = 7;
	dest_prog_details.prog_handle = 70;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																3, // list_posn
																3, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

// queued session 1
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 8;
	src_prog_details.prog_handle = 80;
	dest_prog_details.prog_id = 9;
	dest_prog_details.prog_handle = 90;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;

	SetBMockExpectations_XCatalog_TestCase_SetupQueuedSession(src_prog_details,
																dest_prog_details,
																4, // list_posn
																4, // num-of-sessions created so far
																&prog_handles[0]);
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("Queue setup \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;
	List activeOnTopList = NULL ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS_BY_SESSION_TYPE;
	view_params.sess_sort_order = E_SORT_ACTIVE_ON_TOP;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_ActiveOnTop();
	BMOCK_REPLAY;
	activeOnTopList = List_New ();
	stat = MSP_GetSessionList (view_handle, activeOnTopList) ;
	expected_status = 0;
	BOOST_CHECK_EQUAL(expected_status, stat);
	BMOCK_VERIFY;

	PrintList(activeOnTopList);

	List_Delete(activeOnTopList);
	MSP_DestroySessionViewHandle(view_handle);
}

void PrintList(List list)
{
	unsigned long n = 0, i = 0;
	CMediaSession *pSession = NULL;
	MEDIA_SESSION_STATE session_state = E_SESSION_STATE_UNDEF;

	n = 4 ;

	//printf("\n List is now : \n");

	for(i=0; i<n; i++)
	{
		pSession = (CMediaSession *) List_GetDataAtIndex (list, i);
		//pSession->GetProperty(E_SESSION_PROP_STATE, &session_state);

		//printf("Session no : %u, Session = 0x%x\n", i, pSession);
	}

}


struct msp_test_bringActiveOnTop
{
	MEDIA_SESSION_HANDLE session_handles[3];

	~msp_test_bringActiveOnTop()
	{
		for(int i=0; i<3; i++)
		{
			(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(session_handles[i]);
		}
	}	
};

void SetupQueue_TestCase_BringActiveOnTop(MEDIA_SESSION_HANDLE *session_handles);
BMOCK_TEST(msp_test_bringActiveOnTop, TestCase_BringActiveOnTop_1)
{
	SetupQueue_TestCase_BringActiveOnTop(&session_handles[0]);
}

void SetupQueue_TestCase_BringActiveOnTop(MEDIA_SESSION_HANDLE *session_handles)
{
// [{I1: S}, {I2: S}, {I3: A}]

	SESSION_INIT_INFO session_init_info;
	MSP_STATUS msp_status , msp_expected_status;
	MEDIA_SESSION_EVENT mspEvent;
	MEDIA_SESSION_HANDLE *ptrSessionHandle = session_handles;
	unsigned short prog_handles[4];
	int progHandleIndex = 0;
	PROGRAM_DETAILS src_prog_details = {0};
	PROGRAM_DETAILS dest_prog_details = {0};

//scheduled session 1
	CreateXCatalogMocks();

	src_prog_details.prog_id = 4;
	src_prog_details.prog_handle = 40;
	dest_prog_details.prog_id = 5;
	dest_prog_details.prog_handle = 50;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																1, // list_posn
																1, // num-of-sessions created so far
																&prog_handles[0]);

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

// scheduled session 2
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 6;
	src_prog_details.prog_handle = 60;
	dest_prog_details.prog_id = 7;
	dest_prog_details.prog_handle = 70;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																2, // list_posn
																2, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("SetupQueue_TestCase_BringActiveOnTop: Before active session \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

//active session
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 3;
	src_prog_details.prog_handle = 30;
	dest_prog_details.prog_id = 2;
	dest_prog_details.prog_handle = 20;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;

	SetBMockExpectations_XCatalog_TestCase_SetupActiveSession(src_prog_details,
																dest_prog_details,
																3, // list_posn
																3, // num-of-sessions created so far
																&prog_handles[0]);

	prog_handles[0] = 20;
	prog_handles[1] = 50;
	prog_handles[2] = 70;
	SetBMockExpectations_XCatalog_BringActiveOnTop(3, &prog_handles[0]);

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;
/* give session started notification, else m_transcodeStatus will not be set to started - 
   this will pose problem when stopping */
	mspEvent.src_handle = 1;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = session_handles[2];
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

	/* Print queue for verification */
	//printf("SetupQueue_TestCase_BringActiveOnTop: After active session \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

}

void SetupQueue_TestCase_BringActiveOnTop_2(MEDIA_SESSION_HANDLE *session_handles);
BMOCK_TEST(msp_test_bringActiveOnTop, TestCase_BringActiveOnTop_2)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	unsigned short prog_handles[4];

	SetupQueue_TestCase_BringActiveOnTop_2(&session_handles[0]);
	
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordComplete();
	prog_handles[0] = 20;
	prog_handles[1] = 50;
	prog_handles[2] = 70;
	SetBMockExpectations_XCatalog_BringActiveOnTop(3, &prog_handles[0]);

	BMOCK_REPLAY;
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_EVENT_STATUS; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);

	//printf("After E_XCATALOG_PROP_EVENT_STATUS property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

void SetupQueue_TestCase_BringActiveOnTop_2(MEDIA_SESSION_HANDLE *session_handles)
{
// [{I1: S}, {I2: S}, {I3: S}]
	SESSION_INIT_INFO session_init_info;
	MSP_STATUS msp_status , msp_expected_status;
	MEDIA_SESSION_EVENT mspEvent;
	MEDIA_SESSION_HANDLE *ptrSessionHandle = session_handles;
	unsigned short prog_handles[4];
	int progHandleIndex = 0;
	PROGRAM_DETAILS src_prog_details = {0};
	PROGRAM_DETAILS dest_prog_details = {0};

//scheduled session 1
	CreateXCatalogMocks();

	src_prog_details.prog_id = 4;
	src_prog_details.prog_handle = 40;
	dest_prog_details.prog_id = 5;
	dest_prog_details.prog_handle = 50;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																1, // list_posn
																1, // num-of-sessions created so far
																&prog_handles[0]);

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

// scheduled session 2
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 3;
	src_prog_details.prog_handle = 30;
	dest_prog_details.prog_id = 2;
	dest_prog_details.prog_handle = 20;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																2, // list_posn
																2, // num-of-sessions created so far
																&prog_handles[0]);

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

// scheduled session 3
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 6;
	src_prog_details.prog_handle = 60;
	dest_prog_details.prog_id = 7;
	dest_prog_details.prog_handle = 70;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																3, // list_posn
																3, // num-of-sessions created so far
																&prog_handles[0]);

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\nQueue has been setup\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

}
#endif

void SetupQueue_TestCase_ReorderSession_7(MEDIA_SESSION_HANDLE *session_handles);
BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_7)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;
	MEDIA_SESSION_EVENT mspEvent;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupQueue_TestCase_ReorderSession_7(&session_handles[0]);

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_ReorderSession_7();
	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[0], 3, 0); // 3-new_posn-ie move I1 to 3rd posn, 0-user_data
	expected_status = MSP_STATUS_ASYNC;
	BOOST_CHECK_EQUAL(expected_status, stat);

// Give stopped notification for the active session that was stopped for reordering
	mspEvent.src_handle = 1; //hardcoded in UP stub
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = session_handles[0];
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	expected_status = 0;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_7 Complete: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);

}

void SetupQueue_TestCase_ReorderSession_7(MEDIA_SESSION_HANDLE *session_handles)
{
// [{I1: A}, {I2: Q}, {I3: S}]
	SESSION_INIT_INFO session_init_info;
	MSP_STATUS msp_status , msp_expected_status;
	MEDIA_SESSION_EVENT mspEvent;
	MEDIA_SESSION_HANDLE *ptrSessionHandle = session_handles;
	unsigned short prog_handles[4];
	int progHandleIndex = 0;
	PROGRAM_DETAILS src_prog_details = {0};
	PROGRAM_DETAILS dest_prog_details = {0};

//active session
	CreateXCatalogMocks();

	src_prog_details.prog_id = 3;
	src_prog_details.prog_handle = 30;
	dest_prog_details.prog_id = 2;
	dest_prog_details.prog_handle = 20;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;

	SetBMockExpectations_XCatalog_TestCase_SetupActiveSession(src_prog_details,
																dest_prog_details,
																1, // list_posn
																1, // num-of-sessions created so far
																&prog_handles[0]);

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;
/* give session started notification, else m_transcodeStatus will not be set to started - 
   this will pose problem when stopping */
	mspEvent.src_handle = 1;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = session_handles[0];
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

//queued session
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 4;
	src_prog_details.prog_handle = 40;
	dest_prog_details.prog_id = 5;
	dest_prog_details.prog_handle = 50;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupQueuedSession(src_prog_details,
																dest_prog_details,
																2, // list_posn
																2, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

// scheduled session
	ptrSessionHandle++;
	CreateXCatalogMocks();

	src_prog_details.prog_id = 6;
	src_prog_details.prog_handle = 60;
	dest_prog_details.prog_id = 7;
	dest_prog_details.prog_handle = 70;
	prog_handles[progHandleIndex] = dest_prog_details.prog_handle; //need to remove this later
	progHandleIndex++;
	SetBMockExpectations_XCatalog_TestCase_SetupScheduledSession(src_prog_details,
																dest_prog_details,
																3, // list_posn
																3, // num-of-sessions created so far
																&prog_handles[0]); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParamsEx(src_prog_details.prog_id, 
								dest_prog_details.prog_id,
								&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, ptrSessionHandle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\nSetupQueue_TestCase_ReorderSession_7 \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_ToPositionZero)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupQueue_TestCase_ReorderSession_7(&session_handles[0]);

	stat = MSP_SetSessionPosition(view_handle, session_handles[0], 0, 0); // 0-new_posn, 0-user_data
	expected_status = MSP_STATUS_INVALID_PARAM;
	BOOST_CHECK_EQUAL(expected_status, stat);

	//printf("TestCase_ReorderSession_ToPositionZero Complete\n");
	MSP_DestroySessionViewHandle(view_handle);
}

BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_ToSamePosition)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupQueue_TestCase_ReorderSession_7(&session_handles[0]);

	stat = MSP_SetSessionPosition(view_handle, session_handles[1], 2, 0); // 0-new_posn, 0-user_data
	expected_status = MSP_STATUS_INVALID_PARAM;
	BOOST_CHECK_EQUAL(expected_status, stat);

	//printf("TestCase_ReorderSession_ToSamePosition Complete\n");
	MSP_DestroySessionViewHandle(view_handle);
}

struct msp_reorder_test
{
	MEDIA_SESSION_HANDLE msp_session_handle;
	MEDIA_SESSION_HANDLE session_handles[3];

	msp_reorder_test()
	{

	}

	~msp_reorder_test()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
		for(int i=0; i<3; i++)
		{
			(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(session_handles[i]);
		}
	}
};

BMOCK_TEST(msp_reorder_test, TestCase_ReorderSession_InvalidSession)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);
    
//create a session, but do not add to list
	stat =  CMediaSessionFactory::CreateSession (E_TRANSCODE_MEDIA_SESSION, &msp_session_handle);
	//printf("stat = %d, session_handle = 0x%x\n", stat, msp_session_handle);

	SetupQueue_TestCase_ReorderSession_7(&session_handles[0]);

	stat = MSP_SetSessionPosition(view_handle, msp_session_handle, 2, 0); // 0-new_posn, 0-user_data
	expected_status = MSP_STATUS_INVALID_HANDLE;
	BOOST_CHECK_EQUAL(expected_status, stat);

	//printf("TestCase_ReorderSession_InvalidSession Complete\n");
	MSP_DestroySessionViewHandle(view_handle);
}

BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_ToNegativePosition)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupQueue_TestCase_ReorderSession_7(&session_handles[0]);

	SetBMockExpectations_TestCase_ReorderSession_ToNegativePosition();

	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[0], -1, 0); // 0-new_posn, 0-user_data
	expected_status = MSP_STATUS_INVALID_REQUEST;
	BOOST_CHECK_EQUAL(expected_status, stat);
	BMOCK_VERIFY;

	//printf("TestCase_ReorderSession_ToNegativePosition Complete\n");
	MSP_DestroySessionViewHandle(view_handle);
}

BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_PositionOutOfList)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupQueue_TestCase_ReorderSession_7(&session_handles[0]);

	SetBMockExpectations_TestCase_ReorderSession_PositionOutOfList();

	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[0], 4, 0); // 0-new_posn, move I1 to position 4,
																		  // position 4 is out of queue, 0-user_data
	expected_status = MSP_STATUS_INVALID_REQUEST;
	BOOST_CHECK_EQUAL(expected_status, stat);
	BMOCK_VERIFY;

	//printf("TestCase_ReorderSession_PositionOutOfList Complete\n");
	MSP_DestroySessionViewHandle(view_handle);
}


BMOCK_TEST(msp_reorder_session_tc5, TestCase_ReorderSession_ScheduleToQueued)
{
	XCLIENT_ID client_id = 10;
	MSP_VIEW_CREATE_PARAMS	view_params	= {0};
	MSP_STATUS stat, expected_status = 0;
	MSP_VIEW_HANDLE view_handle;
	BOOL is_reordering_allowed ;
	MEDIA_SESSION_EVENT mspEvent;

	view_params.client_id = client_id;
	view_params.session_type = E_TRANSCODE_MEDIA_SESSION;
	view_params.sess_filter = E_FILTER_CLIENT_ALL_SESSIONS;
	view_params.sess_sort_order = E_SORT_LIST_POSN;
	stat = MSP_CreateSessionViewHandle(view_params, &view_handle, &is_reordering_allowed);
	BOOST_CHECK_EQUAL(expected_status, stat);

	SetupQueue_TestCase_ReorderSession_7(&session_handles[0]);

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_ReorderSession_ScheduleToQueued();
	BMOCK_REPLAY;
	stat = MSP_SetSessionPosition(view_handle, session_handles[2], 2, 0); // 2-new_posn-ie move I3 to 2nd posn, 0-user_data
	expected_status = MSP_STATUS_OK;
	BOOST_CHECK_EQUAL(expected_status, stat);

#if 0
// Give stopped notification for the active session that was stopped for reordering
	mspEvent.src_handle = 1; //hardcoded in UP stub
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = session_handles[0];
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	expected_status = 0;
	BOOST_CHECK_EQUAL(expected_status, stat);

	/* Print queue for verification */
	//printf("TestCase_ReorderSession_7 Complete: After MSP_SetSessionPosition\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
#endif
	BMOCK_VERIFY;
	MSP_DestroySessionViewHandle(view_handle);

}
#endif