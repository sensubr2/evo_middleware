#include "stdafx.h"

using namespace xArchiver;

struct TransferMonitor_tester {
	static const unsigned long TOTAL_SIZE = 1000;
	static const int STEP = 5;
	static const unsigned long CATALOG_HANDLE = 0x12345678;
	static const unsigned short PROGRAM_HANDLE = 0x9ABC;


};


BMOCK_TEST(TransferMonitor_tester, testTransferMonitor_OK) {
	BMOCK_EXPECT_RETURN(true, PscAdapter::setProgress((tXCatalogHandle)CATALOG_HANDLE, PROGRAM_HANDLE, 0));
	BMOCK_EXPECT_RETURN(true, PscAdapter::setProgress((tXCatalogHandle)CATALOG_HANDLE, PROGRAM_HANDLE, 5));
	BMOCK_EXPECT_RETURN(true, PscAdapter::setProgress((tXCatalogHandle)CATALOG_HANDLE, PROGRAM_HANDLE, 95));
	BMOCK_EXPECT_RETURN(true, PscAdapter::setProgress((tXCatalogHandle)CATALOG_HANDLE, PROGRAM_HANDLE, 100));

	BMOCK_REPLAY;
	TransferMonitor* mon;
	BOOST_CHECK_NO_THROW(mon = new TransferMonitor(TOTAL_SIZE, STEP, CATALOG_HANDLE, PROGRAM_HANDLE));
	BOOST_CHECK_NO_THROW(mon->notify(0));
	BOOST_CHECK_NO_THROW(mon->notify(49));
	BOOST_CHECK_NO_THROW(mon->notify(50));
	BOOST_CHECK_NO_THROW(mon->notify(51));
	BOOST_CHECK_NO_THROW(mon->notify(TOTAL_SIZE-1));
	BOOST_CHECK_NO_THROW(mon->notify(TOTAL_SIZE));

	BOOST_CHECK_NO_THROW(delete mon);

	BMOCK_VERIFY;
	
}
