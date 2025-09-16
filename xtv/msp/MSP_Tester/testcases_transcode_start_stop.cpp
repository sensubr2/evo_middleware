#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;

#define TESTCASES_TRANSCODE_START_STOP

struct msp_test_destroy
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_destroy()
	{
	}

	~msp_test_destroy()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
	}
};

struct msp_test_destroy_queued
{
	MEDIA_SESSION_HANDLE msp_session_handle_active;
	MEDIA_SESSION_HANDLE msp_session_handle_queued;

	msp_test_destroy_queued()
	{

	}

	~msp_test_destroy_queued()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle_active);
	}
};

#ifdef TESTCASES_TRANSCODE_START_STOP
BMOCK_TEST(msp_test_destroy_queued, TestCase_DestroyQueuedSession_OptionRemoveHistory)
{
	MSP_STATUS msp_status = 0;
	unsigned short expected_msp_status = MSP_STATUS_OK;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */

/* Precondition */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase7(); //sets up an active transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle_active);
	//printf("TestCase_DestroyQueuedSession_OptionRemoveHistory active_handle = %x\n", msp_session_handle_active);
	BOOST_CHECK_EQUAL(0, msp_status);
	BMOCK_VERIFY;

/* give session started notification */
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle_active;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_QueueSession(); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams_2(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle_queued);
	BOOST_CHECK_EQUAL(0, msp_status);

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
	BMOCK_VERIFY;
/* Precondition-end */

	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_DestroyQueuedSession_RemoveHistory();

	BMOCK_REPLAY;

	msp_status = MSP_DestroySession(msp_session_handle_queued, E_SESSION_DESTROY_REMOVE_HISTORY);
	BOOST_CHECK_EQUAL(expected_msp_status, msp_status);

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_destroy, TestCase_DestroyActiveSession)
{
	MSP_STATUS msp_status = 0;
	unsigned short expected_msp_status = MSP_STATUS_ASYNC;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */

/* Precondition */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase7(); //sets up an active transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(0, msp_status);
	BMOCK_VERIFY;

/* give session started notification */
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);
/* Precondition-end */

	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_DestroyActiveSession();

	BMOCK_REPLAY;

	msp_status = MSP_DestroySession(msp_session_handle, E_SESSION_DESTROY_NORMAL);
	BOOST_CHECK_EQUAL(expected_msp_status, msp_status);

	BMOCK_VERIFY;
}


BMOCK_TEST(msp_test_destroy, TestCase_SessionCancelBeforeSessionStarted)
{
	MSP_STATUS msp_status = 0;
	unsigned short expected_msp_status = MSP_STATUS_ASYNC;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */

/* create session */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase7(); //sets up an active transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(0, msp_status);
	BMOCK_VERIFY;

/* request for session cancel */
	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_DestroyActiveSession();

	BMOCK_REPLAY;

	msp_status = MSP_DestroySession(msp_session_handle, E_SESSION_DESTROY_NORMAL);
	BOOST_CHECK_EQUAL(expected_msp_status, msp_status);
	BMOCK_VERIFY;

	/* give session started notification */
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(0, msp_status);

}


BMOCK_TEST(msp_test_destroy_queued, TestCase_DestroyQueuedSession_OptionNormal)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_OK;
	XPROGRAM_ID transform_prog_id = 5; //from dest_prog_id in PrepareCreateSessionParams_2()
	XCATALOG_CONFIRM_DELETION_STATUS deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL ;
	XCATALOG_CONFIRM_DELETION_STATUS expected_deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT;
	unsigned short expected_msp_status = MSP_STATUS_OK;

/* Precondition */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase7(); //sets up an active transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle_active);
	BOOST_CHECK_EQUAL(0, msp_status);
	BMOCK_VERIFY;

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_QueueSession(); //sets up a queued transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams_2(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle_queued);
	BOOST_CHECK_EQUAL(0, msp_status);

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
	BMOCK_VERIFY;
/* Precondition-end */

	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_DestroyQueuedSession();

	BMOCK_REPLAY;

	msp_status = MSP_DestroySession(msp_session_handle_queued, E_SESSION_DESTROY_NORMAL);
	BOOST_CHECK_EQUAL(expected_msp_status, msp_status);

	BMOCK_VERIFY;
}



struct msp_test_destroy_stopped_notification
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_destroy_stopped_notification()
	{

	}

	~msp_test_destroy_stopped_notification()
	{

	}
};

BMOCK_TEST(msp_test_destroy_stopped_notification, TestCase_HandleSessionStoppedNotification_UP)
{
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */
	MSP_STATUS msp_status ;
	unsigned short msp_expected_status = 0;
	SESSION_INIT_INFO session_init_info ;

/* Precondition */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase7(); //sets up an active transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

/* give session started notification */
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(0, msp_status);

/* call session stop */
	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_DestroyActiveSession();

	BMOCK_REPLAY;

	msp_status = MSP_DestroySession(msp_session_handle, E_SESSION_DESTROY_NORMAL);
	msp_expected_status = MSP_STATUS_ASYNC;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;
/* Precondition-end */

	BMOCK_CREATE_MOCK(APIDestroyContext);
	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_HandleSessionStoppedNotification_UP();

	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	BMOCK_REPLAY;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

struct msp_test_start
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_start()
	{

	}

	~msp_test_start()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
	}

};


BMOCK_TEST(msp_test_start, TestCase_HandleSessionPositionEvent_UP)
{
	MSP_STATUS msp_status, msp_expected_status = 0 ;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */
	ULONG position = PLAYER_POSITION_EOF;

/* preconditions setup start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase14();

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

/* give session started notification */
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
/* preconditions setup end */

	memset(&mspEvent, 0, sizeof(mspEvent));
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_POSITION;

	mspEvent.payload_size = 2 * sizeof(ULONG) ;
	mspEvent.payload = malloc(mspEvent.payload_size);  /* this mem is freed inside MSP component in 
													      CMediaSessionMgr::ProcessEvents
														  */
	memcpy(mspEvent.payload, &position, sizeof(position));

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}


struct msp_test_stop
{
	msp_test_stop()
	{
	}

	~msp_test_stop()
	{
	}

	MEDIA_SESSION_HANDLE msp_session_handle;
};

/* HandleSessinStopped notification for player_session_stop during position update */
BMOCK_TEST(msp_test_stop, TestCase_HandleSessionStoppedEvent_UP)
{
	MSP_STATUS msp_status, msp_expected_status = 0 ;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */
	ULONG position = 0xFFFFFFFF;

	/* Set up preconditions for test case */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase14();

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

/* give session started notification */
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
/* preconditions setup-end */

	memset(&mspEvent, 0, sizeof(mspEvent));
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_POSITION;

	mspEvent.payload_size = 2 * sizeof(ULONG) ;
	mspEvent.payload = malloc(mspEvent.payload_size);  /* this mem is freed inside MSP component in 
													      CMediaSessionMgr::ProcessEvents
														  */
	memcpy(mspEvent.payload, &position, sizeof(position));

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	CreateXCatalogMocks();
	SetBMockExpectations_TestCase_HandleSessionStoppedEvent_UP();

	memset(&mspEvent, 0, sizeof(mspEvent));
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	BMOCK_REPLAY;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;
}

#ifdef TEST_DISK_UNAVAILABLE_ERROR
struct msp_test_disk_unavailable
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_disk_unavailable()
	{
	}

	~msp_test_disk_unavailable()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
	}

};

BMOCK_TEST(msp_test_disk_unavailable, TestCase_DiskUnavailableError)
{
	MSP_STATUS msp_stat ; 
	MSP_STATUS msp_expected_stat =  MSP_STATUS_OK;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */
	long msp_init_status = 0;


	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_DiskUnavailableError();

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_stat = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_stat, msp_stat);
	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

}
#endif

struct msp_test_disk_unavailable_notify
{
	msp_test_disk_unavailable_notify()
	{
	}

	~msp_test_disk_unavailable_notify()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
		BOOLEAN enable = TRUE;
		(CMediaSessionMgr::GetInstance ())->SetProperty(E_MSP_PROP_TRANSCODE_SESSIONS_ALLOWED, &enable);
	}

	MEDIA_SESSION_HANDLE msp_session_handle;
};


BMOCK_TEST(msp_test_disk_unavailable_notify, TestCase_DiskUnavailableNotification)
{
	MSP_STATUS msp_status ; 
	MSP_STATUS msp_expected_status =  MSP_STATUS_OK;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */
	long msp_init_status = 0;

/* preconditions setup-start*/
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_DiskUnavailableNotification();
	
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;


/* give session started notification */
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STARTED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
/* preconditions setup-end*/

	memset(&session_init_info, 0, sizeof(session_init_info));
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_START_ERROR;
	mspEvent.data = PLAYER_ERROR_REASON_NO_DISK_SPACE;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	msp_expected_status = 0;/* Player_StopSession would be called in above, give stopped notification */
	memset(&mspEvent, 0, sizeof(mspEvent));
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;

	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;
	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}
#endif
