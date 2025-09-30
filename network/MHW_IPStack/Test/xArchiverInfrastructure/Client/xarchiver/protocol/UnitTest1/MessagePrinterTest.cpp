#include <stdafx.h>

using namespace xArchiver;


static const char EXPECTED_PRINT[]="{ opcode=0, session=10\n\t(1, 2)\n\t(3, 4)\n\t(5, Test)\n}";
static const tSessionID SESSION_ID = 10;
static const unsigned char STR_PROP[] = "Test";
BOOST_AUTO_UNIT_TEST(MessagePrinter_test) {
	Message msg(SESSION_ID, 0);
	msg.setUShortProp(1,2);
	msg.setULongProp(3,4);
	msg.setStringProp(5, Message::strDuplicate(STR_PROP));
	char buff[1024];
	BOOST_CHECK_NO_THROW(MessagePrinter::printMessage(buff, 1024, msg));
	int cmpRes;
	BOOST_CHECK_NO_THROW(cmpRes = strcmp(EXPECTED_PRINT,buff));
	BOOST_CHECK_EQUAL(0, cmpRes);
}

