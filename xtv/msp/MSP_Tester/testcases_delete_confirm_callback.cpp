#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;
#define TESTCASES_DELETE_CONFIRM_CB
#ifdef TESTCASES_DELETE_CONFIRM_CB
struct msp_test_ConfirmDeleteCB_Test1
{
	msp_test_ConfirmDeleteCB_Test1()
	{

	}

	~msp_test_ConfirmDeleteCB_Test1()
	{

	}
};
#if 0
BMOCK_TEST(msp_test_ConfirmDeleteCB_Test1, TestCase_ConfirmDeleteCB_Test1)
{
	XPROGRAM_ID transform_prog_id = 2; //from dest_prog_id in PrepareCreateSessionParams()
	XCATALOG_CONFIRM_DELETION_STATUS deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL ;
	XCATALOG_CONFIRM_DELETION_STATUS expected_deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_ALLOW;

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_ConfirmDeleteCB_Test1();

	BMOCK_REPLAY;

	deletion_status = CMSPHelper::CatalogConfirmDelete(transform_prog_id);
	BOOST_CHECK_EQUAL(expected_deletion_status, deletion_status);

	BMOCK_VERIFY;
}

#endif

struct msp_test_ConfirmDeleteCB_Test2
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_ConfirmDeleteCB_Test2()
	{

	}

	~msp_test_ConfirmDeleteCB_Test2()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
	}
};
#if 0
//to enable the this test case,..we need to disable post event in callback CMSPHelper::CatalogConfirmDelete
BMOCK_TEST(msp_test_ConfirmDeleteCB_Test2, TestCase_ConfirmDeleteCB_Test2a)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_OK;
	XPROGRAM_ID transform_prog_id = 2; //from dest_prog_id in PrepareCreateSessionParams()
	XCATALOG_CONFIRM_DELETION_STATUS deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL ;
	XCATALOG_CONFIRM_DELETION_STATUS expected_deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT;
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
/* Precondition-end */

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_ConfirmDeleteCB_Test2a();

	BMOCK_REPLAY;
	deletion_status = CMSPHelper::CatalogConfirmDelete(transform_prog_id);
	BOOST_CHECK_EQUAL(expected_deletion_status, deletion_status);
    BMOCK_VERIFY;
}
#endif


/* In the above test, it is tested that MSP gives E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT for a 
delete confirm request for an active transcode session. Now call handler for E_MSP_EVENT_DELETE_CATALOG_ITEM
to start the session stop. We need not test MSP handling the stopped notification from UP as this is tested
earlier */
BMOCK_TEST(msp_test_ConfirmDeleteCB_Test2, TestCase_ConfirmDeleteCB_Test2b)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_OK;
	XPROGRAM_ID transform_prog_id = 2; //from dest_prog_id in PrepareCreateSessionParams()
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */
	MSP_STATUS expected_msp_status ;

/* Precondition */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase7(); //sets up an active transcode session

	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(0, msp_status);
	BMOCK_VERIFY;
/* Precondition-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2b();

	mspEvent.src_type = E_EVENT_SRC_TYPE_INTERNAL;
	mspEvent.sess_handle = INVALID_HANDLE_VALUE;
	mspEvent.event = E_MSP_EVENT_DELETE_CATALOG_ITEM;
	mspEvent.data = transform_prog_id;
	mspEvent.xtra_data = 20; //as set in mock expectations
	mspEvent.payload_size = sizeof (E_TRANSCODE_MEDIA_SESSION);

	mspEvent.payload = malloc(mspEvent.payload_size); // will be freed in MSP
    *((MEDIA_SESSION_TYPE *)mspEvent.payload) = E_TRANSCODE_MEDIA_SESSION;

	BMOCK_REPLAY;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	expected_msp_status = MSP_STATUS_ASYNC;
	BOOST_CHECK_EQUAL(expected_msp_status, msp_status);

	BMOCK_VERIFY;
}

struct msp_test_ConfirmDeleteCB_Test3
{
	MEDIA_SESSION_HANDLE msp_session_handle_active;
	MEDIA_SESSION_HANDLE msp_session_handle_queued;

	msp_test_ConfirmDeleteCB_Test3()
	{

	}

	~msp_test_ConfirmDeleteCB_Test3()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle_active);
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle_queued);
	}
};
#if 0
//to enable the this test case,..we need to disable post event in callback CMSPHelper::CatalogConfirmDelete
/* This tests a ConfirmDeleteCB for a transcode request which has been queued */
BMOCK_TEST(msp_test_ConfirmDeleteCB_Test3, TestCase_ConfirmDeleteCB_Test3a)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_OK;
	XPROGRAM_ID transform_prog_id = 5; //from dest_prog_id in PrepareCreateSessionParams_2()
	XCATALOG_CONFIRM_DELETION_STATUS deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL ;
	XCATALOG_CONFIRM_DELETION_STATUS expected_deletion_status = E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT;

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

	SetBMockExpectations_XCatalog_ConfirmDeleteCB_Test3a();

	BMOCK_REPLAY;
	deletion_status = CMSPHelper::CatalogConfirmDelete(transform_prog_id);
	BOOST_CHECK_EQUAL(expected_deletion_status, deletion_status);
    BMOCK_VERIFY;
}
#endif

struct msp_test_ConfirmDeleteCB_Test3b
{
	MEDIA_SESSION_HANDLE msp_session_handle_active;
	MEDIA_SESSION_HANDLE msp_session_handle_queued;

	msp_test_ConfirmDeleteCB_Test3b()
	{

	}

	~msp_test_ConfirmDeleteCB_Test3b()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle_active);
		// queued_handle would have been already freed by MSP
	}
};

BMOCK_TEST(msp_test_ConfirmDeleteCB_Test3b, TestCase_ConfirmDeleteCB_Test3b)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_OK;
	XPROGRAM_ID transform_prog_id = 5; //from dest_prog_id in PrepareCreateSessionParams_2()
	MEDIA_SESSION_EVENT mspEvent;
	MSP_STATUS expected_msp_status ;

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
	SetBMockExpectations_XCatalog_TestCase3b();

	mspEvent.src_type = E_EVENT_SRC_TYPE_INTERNAL;
	mspEvent.sess_handle = INVALID_HANDLE_VALUE;
	mspEvent.event = E_MSP_EVENT_DELETE_CATALOG_ITEM;
	mspEvent.data = transform_prog_id;
	mspEvent.xtra_data = 50; //prog_handle, as set in mock expectations
	mspEvent.payload_size = sizeof (E_TRANSCODE_MEDIA_SESSION);

	mspEvent.payload = malloc(mspEvent.payload_size); // will be freed in MSP
    *((MEDIA_SESSION_TYPE *)mspEvent.payload) = E_TRANSCODE_MEDIA_SESSION;

	BMOCK_REPLAY;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	expected_msp_status = MSP_STATUS_OK ;
	BOOST_CHECK_EQUAL(expected_msp_status, msp_status);

	BMOCK_VERIFY;
}

#endif