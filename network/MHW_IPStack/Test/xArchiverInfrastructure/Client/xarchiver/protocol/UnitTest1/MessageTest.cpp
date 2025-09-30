#include <stdafx.h>

#include "message.h"

using namespace xArchiver;

static const tSessionID SESSION_ID = 11;
static const tOpCode OP_CODE = 11;
static const unsigned char TEST_STR[]="Test string";


BOOST_AUTO_UNIT_TEST(messageCreate_test) {
	Message* pMsg;
	tOpCode opCode;
	tSessionID sessionId;

	BOOST_CHECK_NO_THROW(pMsg = new Message(SESSION_ID, OP_CODE));
	BOOST_CHECK_NO_THROW(opCode = pMsg->getOpCode());
	BOOST_CHECK_NO_THROW(sessionId = pMsg->getSessionID());

	BOOST_CHECK_EQUAL(OP_CODE, opCode);
	BOOST_CHECK_EQUAL(SESSION_ID, sessionId);

	bool status;
	unsigned short sh;
	BOOST_CHECK_NO_THROW(status = pMsg->getUShortProp(1, sh));
	BOOST_CHECK_EQUAL(false, status);

	BOOST_CHECK_NO_THROW(status = pMsg->setUShortProp(1, 60000));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_NO_THROW(status = pMsg->getUShortProp(1, sh));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(60000, sh);

	unsigned long l;

	BOOST_CHECK_NO_THROW(status = pMsg->getULongProp(1, l));
	BOOST_CHECK_EQUAL(false, status);

	BOOST_CHECK_NO_THROW(status = pMsg->getULongProp(2, l));
	BOOST_CHECK_EQUAL(false, status);

	BOOST_CHECK_NO_THROW(status = pMsg->setULongProp(2, 123456));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_NO_THROW(status = pMsg->getULongProp(2, l));
	BOOST_CHECK_EQUAL(true, status);
	BOOST_CHECK_EQUAL(123456, l);

	const unsigned char* pstr;
	BOOST_CHECK_NO_THROW(status = pMsg->getStringProp(1, pstr));
	BOOST_CHECK_EQUAL(false, status);

	BOOST_CHECK_NO_THROW(status = pMsg->setStringProp(1, Message::strDuplicate(TEST_STR)));
	BOOST_CHECK_EQUAL(true, status);

	BOOST_CHECK_NO_THROW(status = pMsg->getStringProp(1, pstr));
	BOOST_CHECK_EQUAL(true, status);
	int cmpRes;
	BOOST_CHECK_NO_THROW(cmpRes = strcmp((char*)pstr, (char*)TEST_STR));
	BOOST_CHECK_EQUAL(0, cmpRes);

	BOOST_CHECK_NO_THROW(delete pMsg);
}

