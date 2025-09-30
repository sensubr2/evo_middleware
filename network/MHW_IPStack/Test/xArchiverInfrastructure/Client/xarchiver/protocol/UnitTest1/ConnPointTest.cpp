#include "stdafx.h"

#include "messaging.h"

using namespace xArchiver;
using namespace std;

static const char TEST_IP_ADDR[] = "1.2.3.4";
static const unsigned short TEST_PORT = 0x506;
static const sockaddr_in EXPECTED_SA = { 
	AF_INET, 
	0x605, 
	{1, 2, 3, 4}, 
	{ 0, 0, 0, 0, 0, 0, 0, 0 }
};

static const sockaddr_in EXPECTED_ANY_SA = { 
	AF_INET, 
	0, 
	{0, 0, 0, 0}, 
	{ 0, 0, 0, 0, 0, 0, 0, 0 }
};


ostream& operator<<(ostream& os, const sockaddr_in& sa) {
	os << "{" << sa.sin_family << "," << sa.sin_port << ", \"" << inet_ntoa(sa.sin_addr) << "\", {";
	for(int i=0; i<8; i++) 
		os << (int)sa.sin_zero[i] << ",";
	return os << "}}";
}

bool operator==(const sockaddr_in& sa1, const sockaddr_in& sa2) {
	return 
		sa1.sin_family == sa2.sin_family &&
		sa1.sin_port == sa2.sin_port &&
		sa1.sin_addr.s_addr == sa2.sin_addr.s_addr &&
		memcmp(sa1.sin_zero, sa2.sin_zero, 8) == 0;
}


BOOST_AUTO_UNIT_TEST(ConnPoint_test) {
	ConnPoint* ppt;
	BOOST_CHECK_NO_THROW(ppt = new ConnPoint(TEST_IP_ADDR, TEST_PORT));
	sockaddr_in sa;
	BOOST_CHECK_NO_THROW(ppt->writeSockAddr((void*)&sa));
	BOOST_CHECK_EQUAL(EXPECTED_SA, sa);
	BOOST_CHECK_NO_THROW(delete ppt);
}


BOOST_AUTO_UNIT_TEST(ConnPoint_noIP_test) {
	ConnPoint* ppt;
	BOOST_CHECK_NO_THROW(ppt = new ConnPoint(NULL, 0));
	sockaddr_in sa;
	BOOST_CHECK_NO_THROW(ppt->writeSockAddr((void*)&sa));
	BOOST_CHECK_EQUAL(EXPECTED_ANY_SA, sa);
	BOOST_CHECK_NO_THROW(delete ppt);
}

BOOST_AUTO_UNIT_TEST(ConnPoint_defaultConstructor_test) {
	ConnPoint* ppt;
	BOOST_CHECK_NO_THROW(ppt = new ConnPoint());
	sockaddr_in sa;
	BOOST_CHECK_NO_THROW(ppt->writeSockAddr((void*)&sa));

	BOOST_CHECK_EQUAL(EXPECTED_ANY_SA, sa);
	BOOST_CHECK_NO_THROW(delete ppt);
}

