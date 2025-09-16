#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;

#define TESTCASES_FIND_SESSION
#ifdef TESTCASES_FIND_SESSION
struct msp_test_find_session
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_find_session()
	{

	}

	~msp_test_find_session()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
	}
};

BMOCK_TEST(msp_test_find_session, TestCase_FindTranscodeSession_ByProgId)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;


/* Preconditions setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2();
BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
BMOCK_VERIFY;
/* Preconditions setup-end */

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSCODE_XPROGRAM_ID;
	msp_session_query_info.type.prog_id = 2; //as set in PrepareCreateSessionParams()

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(msp_session_handle, session_handle);
}

BMOCK_TEST(msp_test_find_session, TestCase_FindTranscodeSession_ByProgHandle)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;


/* Preconditions setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2();
BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
BMOCK_VERIFY;
/* Preconditions setup-end */

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSCODE_XPROGHANDLE;
	msp_session_query_info.type.prog_handle = 20; //as set in mocks

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(msp_session_handle, session_handle);
}

BMOCK_TEST(msp_test_find_session, TestCase_FindTranscodeSession_ByProgHandle_Fail)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;


/* Preconditions setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2();
BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
BMOCK_VERIFY;
/* Preconditions setup-end */

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSCODE_XPROGHANDLE;
	msp_session_query_info.type.prog_handle = 400; //as set in mocks

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(0, session_handle);
}

BMOCK_TEST(msp_test_find_session, TestCase_FindTranscodeSession_ByProgId_Fail)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;


/* Preconditions setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2();
BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
BMOCK_VERIFY;
/* Preconditions setup-end */

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSCODE_XPROGRAM_ID;
	msp_session_query_info.type.prog_id = 400; //as set in mocks

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(0, session_handle);
}

BMOCK_TEST(msp_test_find_session, TestCase_FindSessionTransfer_ByProgId)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;

/* Preconditions setup-start*/
	CreateXCatalogMocks();
	//SetBMockExpectations_XCatalog_TestCaseTransfer1();

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	//printf("session handle = 0x%x\n", msp_session_handle);
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;
/* Preconditions setup-end*/

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSFER_XPROGRAM_ID;
	msp_session_query_info.type.prog_id = 33; //as set in PrepareTransferCreateSessionParams()

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(msp_session_handle, session_handle);
}
#if 0
BMOCK_TEST(msp_test_find_session, TestCase_FindSessionTransfer_ByProgHandle)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;

/* Preconditions setup-start*/
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCaseTransfer1();

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	//printf("session handle = 0x%x\n", msp_session_handle);
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;
/* Preconditions setup-end*/

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSFER_XPROGHANDLE;
	msp_session_query_info.type.prog_handle = 330; //as set in SetBMockExpectations_XCatalog_TestCaseTransfer1()

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(msp_session_handle, session_handle);
}
#endif

BMOCK_TEST(msp_test_find_session, TestCase_FindSessionTransfer_ByProgHandle_Fail)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;

/* Preconditions setup-start*/
	CreateXCatalogMocks();
	

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	//printf("session handle = 0x%x\n", msp_session_handle);
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;
/* Preconditions setup-end*/

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSFER_XPROGHANDLE;
	msp_session_query_info.type.prog_handle = 33; //as set in SetBMockExpectations_XCatalog_TestCaseTransfer1()

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(0, session_handle);
}

BMOCK_TEST(msp_test_find_session, TestCase_FindSessionTransfer_ByProgId_Fail)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_QUERY_INFO msp_session_query_info ;
	MEDIA_SESSION_HANDLE session_handle = 0;

/* Preconditions setup-start*/
	CreateXCatalogMocks();
	

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	//printf("session handle = 0x%x\n", msp_session_handle);
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;
/* Preconditions setup-end*/

/* Under test */
	msp_session_query_info.query_type = E_QUERY_BY_TRANSFER_XPROGRAM_ID;
	msp_session_query_info.type.prog_id = 44; //as set in SetBMockExpectations_XCatalog_TestCaseTransfer1()

	MSP_FindSession(msp_session_query_info, &session_handle);
	BOOST_CHECK_EQUAL(0, session_handle);
}
#endif