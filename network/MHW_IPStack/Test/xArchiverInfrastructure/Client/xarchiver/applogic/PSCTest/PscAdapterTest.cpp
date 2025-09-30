#include "stdafx.h"

using namespace xArchiver;
using namespace bmock;


BMOCK_VOID_FUNCTION(X_NDS_OS_Time_Delay, 1, (IN(unsigned long, delay)));
BMOCK_FUNCTION(unsigned long, X_NDS_OS_Time_Tick_Per_Sec, 0, ());



struct PscAdapter_tester {
	static unsigned long CAT_HANDLE;
	static XPROGHANDLE PROG_HANDLE;
	static XULONG CLIENT_ID;
	static XULONG START_TIME;
	static unsigned short serviceKey;
	static unsigned short startGuardTime;
	static unsigned short endGuardTime;
	static XULONG temporary;
	static XUCHAR title[MAX_TITLE_LENGTH];
	static XUCHAR DIRECTORY_NAME[MAX_TITLE_LENGTH];
	static unsigned short ARCH_STATUS;
	static optv_message APP_MESSAGE;
	static unsigned char OPCODE;
};

unsigned long PscAdapter_tester::CAT_HANDLE = 0x1234;
XPROGHANDLE PscAdapter_tester::PROG_HANDLE = 0x5678;
XULONG PscAdapter_tester::CLIENT_ID = 0x1212;
XULONG PscAdapter_tester::START_TIME = 0xABCD;
unsigned short PscAdapter_tester::serviceKey = 123;
unsigned short PscAdapter_tester::startGuardTime = 456;
unsigned short PscAdapter_tester::endGuardTime = 789;
XUCHAR PscAdapter_tester::title[] = "klmnopqrst";
XUCHAR PscAdapter_tester::DIRECTORY_NAME[] = "abcdefghij";
XULONG PscAdapter_tester::temporary;
unsigned short PscAdapter_tester::ARCH_STATUS = 23;
optv_message PscAdapter_tester::APP_MESSAGE = 
	{ 256, E_XCATALOG_NOTIFY_PROGRAM_UPDATED, 
	  {E_PROGRESS_UPDATE, 0, 0, 0, 0, 0, 0, 0}
    };
unsigned char PscAdapter_tester::OPCODE = 127;


BMOCK_TEST(PscAdapter_tester, testPscAdapter_getUploadDetails_OK) {
	
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &CLIENT_ID));
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_START_TIME, &START_TIME));
	temporary = serviceKey;
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_LOGICAL_CHANNEL, &temporary));
	//temporary = startGuardTime;
	//BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_START_TIME_EXTENSION, &temporary));
	//temporary = endGuardTime;
	//BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_END_TIME_EXTENSION, &temporary));
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropString((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_EVENT_NAME, out_raw_mem((XUCHAR*)title,sizeof(title))));
	
	BMOCK_REPLAY;

	UploadDetails det;
	bool status;
	BOOST_CHECK_NO_THROW(status = PscAdapter::getUploadDetails((void*)&CAT_HANDLE, PROG_HANDLE, det));
	BOOST_CHECK(status);
	BOOST_CHECK_EQUAL(START_TIME, det.nominalTime);

	BMOCK_VERIFY;
}

BMOCK_TEST(PscAdapter_tester, testPscAdapter_getUploadDetails_Fail) {
	
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &CLIENT_ID));
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_START_TIME, &START_TIME));
	temporary = serviceKey;
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_LOGICAL_CHANNEL, &temporary));
	//temporary = startGuardTime;
	//BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_START_TIME_EXTENSION, &temporary));
	//temporary = endGuardTime;
	//BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_END_TIME_EXTENSION, &temporary));
	BMOCK_EXPECT_RETURN((XSTATUS)1,XCATALOG_GetPropString((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_EVENT_NAME, out_raw_mem((XUCHAR*)title,sizeof(title))));
	
	BMOCK_REPLAY;

	UploadDetails det;
	bool status;
	BOOST_CHECK_NO_THROW(status = PscAdapter::getUploadDetails((void*)&CAT_HANDLE, PROG_HANDLE, det));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}

BMOCK_TEST(PscAdapter_tester, testPscAdapter_getUploadDetails_Fail1) {
	
	BMOCK_EXPECT_RETURN((XSTATUS)1,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &CLIENT_ID));
	
	BMOCK_REPLAY;

	UploadDetails det;
	bool status;
	BOOST_CHECK_NO_THROW(status = PscAdapter::getUploadDetails((void*)&CAT_HANDLE, PROG_HANDLE, det));
	BOOST_CHECK(!status);

	BMOCK_VERIFY;
}


BMOCK_TEST(PscAdapter_tester, testPscAdapter_getDirectory_OK) {
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropString((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_FILE_NAME, out_raw_mem((XUCHAR*)DIRECTORY_NAME,sizeof(DIRECTORY_NAME))));
	
	BMOCK_REPLAY;

	bool status;
	int result;
	XUCHAR dir[MAX_TITLE_LENGTH];
	BOOST_CHECK_NO_THROW(status = PscAdapter::getDirectory((void*)&CAT_HANDLE, PROG_HANDLE, dir));
	BOOST_CHECK(status);
	BOOST_CHECK_NO_THROW(result=strcmp((char*)DIRECTORY_NAME, (char*)dir));
	BOOST_CHECK(!result);

	BMOCK_VERIFY;
}

BMOCK_TEST(PscAdapter_tester, testPscAdapter_setOpCode_OK) {
	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_SetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_GENRE, OPCODE));

	BMOCK_EXPECT_RETURN(0, app_post_message(&APP_MESSAGE));
	
	BMOCK_EXPECT_RETURN((unsigned long)1000, X_NDS_OS_Time_Tick_Per_Sec());
	BMOCK_EXPECT(X_NDS_OS_Time_Delay(10));

	BMOCK_REPLAY;

	bool status;
	BOOST_CHECK_NO_THROW(status = PscAdapter::setOpCode((void*)&CAT_HANDLE, PROG_HANDLE, OPCODE));
	BOOST_CHECK(status);

	BMOCK_VERIFY;
}


//TODO: complete this test when Asher is back
//BMOCK_TEST(PscAdapter_tester, testPscAdapter_getOpCode_OK) {
//	BMOCK_EXPECT_RETURN((XSTATUS)0,XCATALOG_GetPropNumber((void*)&CAT_HANDLE, PROG_HANDLE, E_XCATALOG_PROP_GENRE, (XULONG*)&OPCODE));
//
//	BMOCK_REPLAY;
//
//	bool status;
//	unsigned char opCode;
//	BOOST_CHECK_NO_THROW(status = PscAdapter::getOpCode((void*)&CAT_HANDLE, PROG_HANDLE, &opCode));
//	BOOST_CHECK(status);
//	BOOST_CHECK_EQUAL(OPCODE, opCode);
//
//	BMOCK_VERIFY;
//}



