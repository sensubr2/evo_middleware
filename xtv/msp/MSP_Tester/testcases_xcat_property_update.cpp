#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;

struct msp_test_xcat_prop_update
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_xcat_prop_update()
	{

	}

	~msp_test_xcat_prop_update()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue(msp_session_handle);
	}
};

#define TESTCASES_XCAT_PROPERTY_UPDATE
#ifdef TESTCASES_XCAT_PROPERTY_UPDATE
BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_RecordComplete)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase1(); /* sets up a session in scheduled state - recording is
											   not complete yet*/
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordComplete();

	BMOCK_REPLAY;

#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_EVENT_STATUS; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */
	
		mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);



	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif

	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_EVENT_STATUS;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;

	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);

	//printf("After E_XCATALOG_PROP_EVENT_STATUS property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_RecordOutOfRB)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2(); /* sets up a session in scheduled state - recording still
											   in RB */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB();

	BMOCK_REPLAY;

#if 0
	mspEvent.src_handle = 30; //as set in SetBMockExpectations_XCatalog_TestCase1()
	mspEvent.data =  E_XCATALOG_PROP_REVIEW_BUFFER; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif
	
	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_REVIEW_BUFFER;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;

	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_REVIEW_BUFFER property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_RecordIPPVCAViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase4(); /* sets up a session in scheduled state - recorded IPPV event is not
											   CA viewed yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordIPPVCAViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_CA_VIEWED; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif

	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_CA_VIEWED;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;

	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_CA_VIEWED for recorded IPPV property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_RecordOPPVCAViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase5(); /* sets up a session in scheduled state - recorded OPPV event is not
											   CA viewed yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordOPPVCAViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_CA_VIEWED; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif
	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_CA_VIEWED;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_CA_VIEWED for recorded OPPV property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_PDLIPPVCAViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase10(); /* sets up a session in scheduled state - PDL IPPV event is not
											   CA viewed yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_PDLIPPVCAViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_CA_VIEWED; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif

	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_CA_VIEWED;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_CA_VIEWED for PDL IPPV property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_PDLOPPVCAViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase11(); /* sets up a session in scheduled state - PDL OPPV event is not
											   CA viewed yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_PDLOPPVCAViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_CA_VIEWED; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif
	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_CA_VIEWED;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_CA_VIEWED for PDL OPPV property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_DownloadComplete)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase8(); /* sets up a session in scheduled state - PDL OPPV event is not
											   CA viewed yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif
		list.src_handle = 30;
	list.data = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}


struct msp_test_xcat_prop_update_recFailed
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_xcat_prop_update_recFailed()
	{

	}

	~msp_test_xcat_prop_update_recFailed()
	{

	}
};

#if 0
BMOCK_TEST(msp_test_xcat_prop_update_recFailed, TestCase_XCatalogPropertyUpdate_RecordFailed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase1(); /* sets up a session in scheduled state - recording not
												complete yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordFailed();

	BMOCK_REPLAY;
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_IS_FAILED; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);

	//printf("After E_XCATALOG_PROP_IS_FAILED property update\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}
#endif

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_RecordComplete_SourceInRB)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase1(); /* sets up a session in scheduled state - recording is
											   not complete yet*/
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordComplete_SourceInRB();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_EVENT_STATUS; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif

	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_EVENT_STATUS;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_EVENT_STATUS property update, source still in RB\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_RecordOutOfRB_IPPVNotCAViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;
/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2(); /* sets up a session in scheduled state - recording still
											   in RB */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB_IPPVNotCAViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_REVIEW_BUFFER; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif
	
	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_REVIEW_BUFFER;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_REVIEW_BUFFER property update, IPPV event not CA_VIEWED\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_RecordOutOfRB_OPPVNotCAViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;
/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase2(); /* sets up a session in scheduled state - recording still
											   in RB */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_RecordOutOfRB_OPPVNotCAViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_REVIEW_BUFFER; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif

list.src_handle = 30;
	list.data = E_XCATALOG_PROP_REVIEW_BUFFER;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_REVIEW_BUFFER property update, IPPV event not CA_VIEWED\n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_DownloadComplete_IPPVCANotViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;
/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase11(); /* sets up a session in scheduled state - PDL OPPV event is not
											   CA viewed yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete_IPPVCANotViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif

	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS property update, IPPV not CA_VIEWED \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_DownloadComplete_OPPVCANotViewed)
{
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MSP_STATUS msp_expected_status = 0;
	MEDIA_SESSION_EVENT mspEvent = {0};
	XPROGHANDLE  progHandles[XCATALOG_MAX_TRANS_PROFILE_IDS] = {0};
	MEDIA_SESSION_CATALOG_UPDATE_LIST list;

/* precondition setup-start */
	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase11(); /* sets up a session in scheduled state - PDL OPPV event is not
											   CA viewed yet */
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_status, msp_status);
	BMOCK_VERIFY;

	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;
/* preconditions setup-end */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_DownloadComplete_OPPVCANotViewed();

	BMOCK_REPLAY;
#if 0
	mspEvent.src_handle = 30;
	mspEvent.data =  E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS; //property number 
    mspEvent.event = E_MSP_EVENT_CATALOG_PROPERTY_UPDATE;
    mspEvent.xtra_data = 1; // number of prog handles in payload
	progHandles[0] = 20; /* from SetBMockExpectations_XCatalog_TestCase1() */

	mspEvent.payload = malloc(sizeof(progHandles));   //will be freed inside MSP
	memcpy(mspEvent.payload, progHandles, sizeof(progHandles));
    mspEvent.payload_size = sizeof (progHandles);

	(CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
#endif
	list.src_handle = 30;
	list.data = E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
	list.num_prog_handles = 1;
	list.notify_reason = E_XCATALOG_NOTIFY_PROGRAM_UPDATED;
	list.prog_handles[0] =20;
	(CMediaSessionMgr::GetInstance ())->HandleCatalogPropertyUpdate (&list);
	//printf("After E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS property update, OPPV not CA_VIEWED \n");
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	BMOCK_VERIFY;
}

#if 0
BMOCK_TEST(msp_test_xcat_prop_update, TestCase_XCatalogPropertyUpdate_ProgramDeleted)
{
	MSP_STATUS msp_stat ; 
	MSP_STATUS msp_expected_stat =  MSP_STATUS_OK;
	SESSION_INIT_INFO session_init_info ;
	MEDIA_SESSION_EVENT mspEvent;
	PLAYER_CLIENT_HANDLE player_client_handle = 1; /* hardcoded in UP stub */
	long msp_init_status = 0;

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalog_TestCase_DiskUnavailableNotification();
	
	BMOCK_REPLAY;
	memset(&session_init_info, 0, sizeof(session_init_info));
	PrepareCreateSessionParams(&session_init_info);
	msp_stat = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL(msp_expected_stat, msp_stat);

	//printf("TestCase_DiskUnavailableError MSP_CreateSession returns = %d\n", msp_stat);
	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_START_ERROR;
	mspEvent.data = PLAYER_ERROR_REASON_NO_DISK_SPACE;
	mspEvent.payload = NULL;

	msp_stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(msp_expected_stat, msp_stat);

/* Player_StopSession would be called in above, give stopped notification */
	memset(&mspEvent, 0, sizeof(mspEvent));
	mspEvent.src_handle = player_client_handle;
	mspEvent.src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	mspEvent.sess_handle = msp_session_handle;
	mspEvent.event = PLAYER_NOTIFY_SESSION_STOPPED;
	mspEvent.payload = NULL;

	msp_stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(msp_expected_stat, msp_stat);

	BMOCK_VERIFY;
	/* Print queue for verification */
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSCODE_MEDIA_SESSION) ;

/* program_deleted notification from xcatalog */

	CreateXCatalogMocks();
	SetBMockExpectations_XCatalogPropertyUpdate_ProgramDeleted();

	BMOCK_REPLAY;

	memset(&mspEvent, 0, sizeof(mspEvent));
	mspEvent.event = E_MSP_EVENT_DISK_FREE_SPACE_AVAILABLE;
	msp_stat = (CMediaSessionMgr::GetInstance ())->ProcessEvents(&mspEvent);
	BOOST_CHECK_EQUAL(msp_expected_stat, msp_stat);

	BMOCK_VERIFY;
}
#endif
#endif
