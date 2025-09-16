#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

#ifdef __cplusplus
extern "C" {
#endif
#include "ucos.h"
#include "xporting.h"
void *task_sync_sem;
extern STATUS CU_CreateContentIdentifier(_in_ CU_CONTENT_SOURCE source,_in_ CU_CONTENT_TYPE type,
                                  _in_ void *content_data,_out_ unsigned char *content_identifier,
                                  _in_ unsigned long buffer_length);

#ifdef __cplusplus
}
#endif

#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;


struct msp_test_init
{
	msp_test_init()
	{
		OSInit();
	}

	~msp_test_init()
	{
	}
};


void CreateXCatalogMocks()
{
	BMOCK_CREATE_MOCK(*);
}


#ifndef TESTCASES_REBOOT
BMOCK_TEST(msp_test_init, TestCase_Init)
{
	long msp_init_status = 0;
	const long i = 0;
	USHORT stat = 0;
	UBYTE value = TRUE;

	X_NDS_OS_CreateSemaphore(&task_sync_sem, 0);

	MSP_Init();

	stat = (CMediaSessionMgr::GetInstance ())->Init ();
	(CMediaSessionMgr::GetInstance ())->SetProperty (E_MSP_UPDATE_LIST_POSITION_ON_START, &value);
	//X_NDS_OS_RequestSemaphore(task_sync_sem);
	//X_NDS_OS_ReleaseSemaphore(task_sync_sem);

	//(CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_INIT_STATUS, &msp_init_status);
	//BOOST_CHECK_EQUAL(i, msp_init_status);
}
#endif



#define TESTCASES_ADD_TO_QUEUE
#ifdef TESTCASES_ADD_TO_QUEUE


struct msp_test_create
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_create()
	{

	}

	~msp_test_create()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
	
	}
};

BMOCK_TEST(msp_test_create, TestCase_1)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase1();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */

	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}



BMOCK_TEST(msp_test_create, TestCase_2)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase2();

	BMOCK_REPLAY;

	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */

	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_3)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase3();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */

	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}


BMOCK_TEST(msp_test_create, TestCase_4)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase4();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}


BMOCK_TEST(msp_test_create, TestCase_5)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase5();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;
	
	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}


BMOCK_TEST(msp_test_create, TestCase_6)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase6();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}


BMOCK_TEST(msp_test_create, TestCase_7)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase7();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_CAViewedIgnore)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase_CAViewedIgnore();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	session_init_info.type.transcode.config_info = TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED;
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

#if 0
BMOCK_TEST(msp_test_create, TestCase_PartialRecorded)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase_PartialRecorded();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}
#endif

BMOCK_TEST(msp_test_create, TestCase_8)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase8();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_9)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase9();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_10)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase10();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_11)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase11();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_12)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase12();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_13)
{	
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase13();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_create, TestCase_CAViewedIgnore_PDLASset)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase_CAViewedIgnore_PDLASset();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	session_init_info.type.transcode.config_info = TRANSCODE_CONFIG_IGNORE_PPV_CA_VIEWED;
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}

/* MSP_CreateSession for transcode of a recorded event.
	Recording is complete.
	No active sessions, so start transcode session.
*/
BMOCK_TEST(msp_test_create, TestCase_14)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;

	CreateXCatalogMocks();

	SetBMockExpectations_XCatalog_TestCase14();

	BMOCK_REPLAY;
	
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(0, msp_status);

	BMOCK_VERIFY;

	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}
#endif

#ifdef TESTCASES_REBOOT
struct msp_test_reboot
{
	msp_test_reboot()
	{
		OSInit();
	}

	~msp_test_reboot()
	{

	}
};

/* one active transcode session. Now power off, reboot.
   transcoding session must be restored. */
BMOCK_TEST(msp_test_reboot, TestCase_Reboot)
{
	long msp_init_status = 0;
	
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_Reboot();
	
	BMOCK_REPLAY;
	
	X_NDS_OS_CreateSemaphore(&task_sync_sem, 0);
	MSP_Init();
#if 1
	X_NDS_OS_RequestSemaphore(task_sync_sem);
	X_NDS_OS_ReleaseSemaphore(task_sync_sem);
#endif

	(CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_INIT_STATUS, &msp_init_status);
	BOOST_CHECK_EQUAL(0, msp_init_status);

	BMOCK_VERIFY;
	/* Print queue for verification */
	//printf("\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
}


BMOCK_TEST()
{
	long msp_init_status = 0;
	
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_Reboot_2();
	
	BMOCK_REPLAY;
	
	X_NDS_OS_CreateSemaphore(&task_sync_sem, 0);
	MSP_Init();
#if 1
	X_NDS_OS_RequestSemaphore(task_sync_sem);
	X_NDS_OS_ReleaseSemaphore(task_sync_sem);
#endif

	(CMediaSessionMgr::GetInstance ())->GetProperty (E_MSP_INIT_STATUS, &msp_init_status);
	BOOST_CHECK_EQUAL(0, msp_init_status);

	BMOCK_VERIFY;
	PrintQueue_Transcode();

}
#endif

void PrepareCreateSessionParams(SESSION_INIT_INFO *session_init_info)
{
	unsigned long src_prog_id = 3;
	unsigned long dest_prog_id = 2;
	unsigned short status = 0;

	status = CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_PVR, 
                                 (void*)&src_prog_id,
								 (unsigned char *)session_init_info->type.transcode.src_content_identifier,
                                 sizeof(session_init_info->type.transcode.src_content_identifier));

	status = 	CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_PVR, 
                                 (void*)&dest_prog_id,
								 (unsigned char *)session_init_info->type.transcode.dest_content_identifier,
                                 sizeof(session_init_info->type.transcode.dest_content_identifier));


	session_init_info->session_type = E_TRANSCODE_MEDIA_SESSION;
	session_init_info->type.transcode.profile_id = 1;
	session_init_info->type.transcode.start_type = E_SESSION_START_TYPE_SCHEDULED;
	session_init_info->type.transcode.queue_option = E_SESSION_ADD_TO_BOTTOM;
}

void PrepareCreateSessionParams_2(SESSION_INIT_INFO *session_init_info)
{
	unsigned long src_prog_id = 4;
	unsigned long dest_prog_id = 5;
	unsigned short status = 0;

	status = CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_PVR, 
                                 (void*)&src_prog_id,
								 (unsigned char *)session_init_info->type.transcode.src_content_identifier,
                                 sizeof(session_init_info->type.transcode.src_content_identifier));

	status = CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_PVR, 
                                 (void*)&dest_prog_id,
								 (unsigned char *)session_init_info->type.transcode.dest_content_identifier,
                                 sizeof(session_init_info->type.transcode.dest_content_identifier));


	session_init_info->session_type = E_TRANSCODE_MEDIA_SESSION;
	session_init_info->type.transcode.profile_id = 1;
	session_init_info->type.transcode.start_type = E_SESSION_START_TYPE_SCHEDULED;
	session_init_info->type.transcode.queue_option = E_SESSION_ADD_TO_BOTTOM;
}

void PrepareCreateSessionParamsEx(unsigned long src_prog_id,
								  unsigned long dest_prog_id,
								  SESSION_INIT_INFO *session_init_info)
{
	unsigned short status = 0;

	status = CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_PVR, 
                                 (void*)&src_prog_id,
								 (unsigned char *)session_init_info->type.transcode.src_content_identifier,
                                 sizeof(session_init_info->type.transcode.src_content_identifier));

	status = CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_PVR, 
                                 (void*)&dest_prog_id,
								 (unsigned char *)session_init_info->type.transcode.dest_content_identifier,
                                 sizeof(session_init_info->type.transcode.dest_content_identifier));


	session_init_info->session_type = E_TRANSCODE_MEDIA_SESSION;
	session_init_info->type.transcode.profile_id = 1;
	session_init_info->type.transcode.start_type = E_SESSION_START_TYPE_SCHEDULED;
	session_init_info->type.transcode.queue_option = E_SESSION_ADD_TO_BOTTOM;
}


