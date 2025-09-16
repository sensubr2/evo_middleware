#include "msp.h"
#include "msptypes.h"

#include "cmediasessionmgr.hpp"

extern STATUS CU_CreateContentIdentifier(_in_ CU_CONTENT_SOURCE source,_in_ CU_CONTENT_TYPE type,
                                         _in_ void *content_data,_out_ unsigned char *content_identifier,
                                         _in_ unsigned long buffer_length);


#include "xcatalog_mock.h"
#include "stdafx.h"

using namespace std;
using namespace bmock;

static void PrepareEventParamsForPositionEvent (MEDIA_SESSION_EVENT *event);
static void PrepareEventParamsForPlayErrorEvent (MEDIA_SESSION_EVENT *event);

#define TESTCASES_TRANSFER

void PrepareTransferCreateSessionParams(SESSION_INIT_INFO *session_init_info)
{
	unsigned long src_prog_id = 33;
	unsigned short status = 0;

	status = CU_CreateContentIdentifier (CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_PVR, 
                                 (void*)&src_prog_id,
								 (unsigned char *)session_init_info->type.transfer.src_content_identifier,
                                 sizeof(session_init_info->type.transfer.src_content_identifier));

	session_init_info->session_type = E_TRANSFER_MEDIA_SESSION;
	session_init_info->type.transfer.offset = 0;
	session_init_info->type.transfer.context_id = 100;
}
#ifdef TESTCASES_TRANSFER
struct msp_test_transfer 
{
	MEDIA_SESSION_HANDLE msp_session_handle;
	msp_test_transfer()
	{

	}

	~msp_test_transfer()
	{
		(CMediaSessionMgr::GetInstance ())->DestroySessionAndRemoveEntryFromQueue (msp_session_handle);
	}
};

void PrepareEventParams (MEDIA_SESSION_EVENT *event)
{
	event->src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	event->src_handle = 1;
	event->event = PLAYER_NOTIFY_SESSION_STOPPED;
	event->data = 0;
	event->payload = NULL;
}

BMOCK_TEST(msp_test_transfer, TestCaseTransfer_start)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
		
	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);

	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;
	
		//printf("session handle = 0x%x\n", msp_session_handle);
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;
}

BMOCK_TEST(msp_test_transfer, TestCaseTransfer_PositionEventHandling)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_EVENT msp_event;

	CreateXCatalogMocks();
	

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	PrepareEventParamsForPositionEvent (&msp_event);

	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	
	msp_event.sess_handle = msp_session_handle;

	(CMediaSessionMgr::GetInstance ())->ProcessEvents (&msp_event);

	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	//printf("session handle = 0x%x\n", msp_session_handle);
	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;

	
}

struct msp_test_transfer_stop
{
	MEDIA_SESSION_HANDLE msp_session_handle;

	msp_test_transfer_stop()
	{

	}

	~msp_test_transfer_stop()
	{

	}
};

BMOCK_TEST(msp_test_transfer_stop, TestCaseTransfer_StoppedEventHandling)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_EVENT msp_event;

/* preconditions setup-start */
	CreateXCatalogMocks();
	

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);

/* give position_update event so that player_stop is called */
	PrepareEventParamsForPositionEvent (&msp_event);
	msp_event.sess_handle = msp_session_handle;

	(CMediaSessionMgr::GetInstance ())->ProcessEvents (&msp_event);	
/* preconditions setup-end */
	
	memset(&msp_event, 0, sizeof(msp_event));
	PrepareEventParams (&msp_event);
	msp_event.sess_handle = msp_session_handle;

	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents (&msp_event);
	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;
}

void PrepareEventParamsForPositionEvent (MEDIA_SESSION_EVENT *event)
{
	unsigned long position[2]= {0xffffffff, 0xffffffff};

	event->src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	event->src_handle = 1;
	event->event = PLAYER_NOTIFY_SESSION_POSITION;
	event->data = 0;
	event->payload = (void *)malloc (sizeof (position)); //this mem will be freed inside MSP

	if (event->payload != NULL)
		memcpy (event->payload, position, sizeof (position));

	event->payload_size = sizeof (position);	
}


void PrepareEventParamsForStartErrorEvent (MEDIA_SESSION_EVENT *event)
{
	event->src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	event->src_handle = 1;
	event->event = PLAYER_NOTIFY_SESSION_START_ERROR;
	event->data = 0;
	event->payload = NULL;
	event->payload_size = 0;	

}

BMOCK_TEST(msp_test_transfer, TestCaseTransfer_StartErrorEventHandling)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_EVENT msp_event = {0 };

	CreateXCatalogMocks();

	

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
	BOOST_CHECK_EQUAL (i, msp_status);

	PrepareEventParamsForStartErrorEvent (&msp_event);
	msp_event.sess_handle = msp_session_handle;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents (&msp_event);
	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	//printf("session handle = 0x%x\n", msp_session_handle);

	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;

	
}


void PrepareEventParamsForPlayErrorEvent (MEDIA_SESSION_EVENT *event)
{
	event->src_type = E_EVENT_SRC_TYPE_UNIFIED_PLAYER;
	event->src_handle = 1;
	event->event = PLAYER_NOTIFY_SESSION_PLAY_ERROR;
	event->data = 0;
	event->payload = NULL;
	event->payload_size = 0;	

}

BMOCK_TEST(msp_test_transfer, TestCaseTransfer_PlayErrorEventHandling)
{
	long msp_init_status = 0;
	const long i = 0;
	SESSION_INIT_INFO session_init_info ;
	MSP_STATUS msp_status = MSP_STATUS_ERR;
	MEDIA_SESSION_EVENT msp_event;

/* preconditions setup-start */
	CreateXCatalogMocks();
	

	BMOCK_REPLAY;
	
	PrepareTransferCreateSessionParams(&session_init_info);
	msp_status = MSP_CreateSession(&session_init_info, 0, &msp_session_handle);
/* preconditions setup-end */

	PrepareEventParamsForPlayErrorEvent (&msp_event);
	msp_event.sess_handle = msp_session_handle;
	msp_status = (CMediaSessionMgr::GetInstance ())->ProcessEvents (&msp_event);

	BOOST_CHECK_EQUAL (i, msp_status);

	BMOCK_VERIFY;

	//printf("session handle = 0x%x\n", msp_session_handle);

	(CMediaSessionMgr::GetInstance ())->PrintQueue(E_TRANSFER_MEDIA_SESSION) ;

    

}
#endif