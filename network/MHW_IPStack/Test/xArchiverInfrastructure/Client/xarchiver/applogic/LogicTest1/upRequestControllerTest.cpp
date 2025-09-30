#include "stdafx.h"


using namespace xArchiver;


struct UploadRequestController_tester : public ControllerTester {
	UploadRequestController_tester():
		triggerReq(SESSION_ID, MSG_UPLOAD_TRIGGER),
		dlTriggerReq(SESSION_ID, MSG_DOWNLOAD_TRIGGER),
		msgSessionStart(SESSION_ID, MSG_SESSION_START) {
		setTriggerProperties(triggerReq);
		setTriggerProperties(dlTriggerReq);

		BOOST_CHECK_NO_THROW(pCtr = new UploadRequestController(*pModel, *pView));
	}


	~UploadRequestController_tester() {
		BOOST_CHECK_NO_THROW(delete pCtr);
	}

	static void setTriggerProperties(Message& triggerReq) {
		triggerReq.setUShortProp(PROP_CLIENT_REQ, CLIENT_REQ); 
		triggerReq.setULongProp(PROP_NOMINAL_TIME, NOMINAL_TIME);
		triggerReq.setUShortProp(PROP_SERVICE_KEY, SERVICE_KEY);
		triggerReq.setUShortProp(PROP_START_GUARD_TIME, 0);
		triggerReq.setUShortProp(PROP_END_GUARD_TIME, 0);
		triggerReq.setStringProp(PROP_REC_TITLE, Message::strDuplicate(REC_TITLE));
		triggerReq.setStringProp(PROP_LOCAL_FOLDER, Message::strDuplicate(SERVER_FOLDER));
		triggerReq.setULongProp(PROP_CATALOG_HANDLE, CATALOG_HANDLE);
		triggerReq.setUShortProp(PROP_PROGRAM_HANDLE, PROGRAM_HANDLE);
	}
	static const unsigned short CLIENT_REQ = 0x4321;
	static const unsigned long CLIENT_ID = 0x5;
	static const unsigned long NOMINAL_TIME = 0x567890AB;
	static const unsigned short SERVICE_KEY = 0xF0F0;
	static const unsigned char REC_TITLE[];
	static const unsigned char SERVER_FOLDER[];
	static const unsigned long CATALOG_HANDLE = 0xAABBCCDD;
	static const unsigned short PROGRAM_HANDLE = 0xEEFF;

	static const tSessionID SESSION_ID = 0x1234;
	UploadModel* pm;
	UploadView* pv;

	UploadModel* pModel;
	UploadView* pView;
	UploadRequestController* pCtr;

	Message triggerReq;
	Message dlTriggerReq;
	Message msgSessionStart;
};

const unsigned char UploadRequestController_tester::REC_TITLE[] = "Mumu";
const unsigned char UploadRequestController_tester::SERVER_FOLDER[] = "aa/bb/cc";

BMOCK_TEST(UploadRequestController_tester, testUploadRequestController_UploadSequence) {

	BMOCK_EXPECT_RETURN(true, pm->setLocalFolder(SERVER_FOLDER));
	BMOCK_EXPECT(pm->setActiveEntry(CATALOG_HANDLE, PROGRAM_HANDLE));
	BMOCK_EXPECT(pm->setOperation(OP_UPLOAD));
	BMOCK_EXPECT_RETURN(CLIENT_ID, pm->getClientID());
	BOOST_CHECK_NO_THROW(triggerReq.setSessionID(CLIENT_ID));
	BMOCK_EXPECT(pv->sendUploadRequest(triggerReq));
	BMOCK_EXPECT(pm->setSessionID(SESSION_ID));
	BMOCK_EXPECT(pv->sendSessionStartAck());

	BMOCK_REPLAY;

	pCtr->handle(triggerReq);
	pCtr->handle(msgSessionStart);

	BMOCK_VERIFY;
}


BMOCK_TEST(UploadRequestController_tester, testUploadRequestController_DownloadSequence) {


	BMOCK_EXPECT_RETURN(true, pm->setLocalFolder(SERVER_FOLDER));
	BMOCK_EXPECT(pm->setActiveEntry(CATALOG_HANDLE, PROGRAM_HANDLE));
	BMOCK_EXPECT(pm->setOperation(OP_DOWNLOAD));
	BMOCK_EXPECT_RETURN(CLIENT_ID, pm->getClientID());
	BOOST_CHECK_NO_THROW(dlTriggerReq.setSessionID(CLIENT_ID));
	BMOCK_EXPECT(pv->sendDownloadRequest(dlTriggerReq));
	BMOCK_EXPECT(pm->setSessionID(SESSION_ID));
	BMOCK_EXPECT(pv->sendSessionStartAck());

	BMOCK_REPLAY;

	pCtr->handle(dlTriggerReq);
	pCtr->handle(msgSessionStart);

	BMOCK_VERIFY;
}


BMOCK_TEST(UploadRequestController_tester, testUploadRequestController_ErraticSequence) {

	BMOCK_EXPECT_RETURN(true, pm->setLocalFolder(SERVER_FOLDER));
	BMOCK_EXPECT(pm->setActiveEntry(CATALOG_HANDLE, PROGRAM_HANDLE));
	BMOCK_EXPECT(pm->setOperation(OP_UPLOAD));
	BMOCK_EXPECT_RETURN(CLIENT_ID, pm->getClientID());
	BOOST_CHECK_NO_THROW(triggerReq.setSessionID(CLIENT_ID));
	BMOCK_EXPECT(pv->sendUploadRequest(triggerReq));
	BMOCK_EXPECT(pm->setSessionID(SESSION_ID));
	BMOCK_EXPECT(pv->sendSessionStartAck());

	BMOCK_REPLAY;

	pCtr->handle(triggerReq);
	pCtr->handle(triggerReq);
	pCtr->handle(msgSessionStart);
	pCtr->handle(msgSessionStart);
	pCtr->handle(msgSessionStart);

	BMOCK_VERIFY;
}