#include "stdafx.h"

#include "propbag.h"

using namespace xArchiver;

static const int BAG_SIZE = 10;

typedef PropertyBag<int, unsigned char, BAG_SIZE> tTestBag;

BOOST_AUTO_UNIT_TEST(PropertyBag_setGet_test) {
	tTestBag* pBag;

	BOOST_CHECK_NO_THROW(pBag = new tTestBag());
	
	bool retVal;
	unsigned char v;
	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(1, v));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(1, 'a'));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(1, v));
	BOOST_CHECK_EQUAL(true, retVal);
	BOOST_CHECK_EQUAL('a', v);

	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(10, v));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(10, 'b'));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(1, v));
	BOOST_CHECK_EQUAL(true, retVal);
	BOOST_CHECK_EQUAL('a', v);

	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(10, v));
	BOOST_CHECK_EQUAL(true, retVal);
	BOOST_CHECK_EQUAL('b', v);

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(1, 'z'));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(1, v));
	BOOST_CHECK_EQUAL(true, retVal);
	BOOST_CHECK_EQUAL('z', v);

	BOOST_CHECK_NO_THROW(delete pBag);
}


BOOST_AUTO_UNIT_TEST(PropertyBag_overflow_test) {
	tTestBag* pBag;

	BOOST_CHECK_NO_THROW(pBag = new tTestBag());
	
	bool retVal;
	unsigned char v;
	int i;

	for(i=BAG_SIZE; i > 0; i--) {
		BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(i, 'a' + i));
		BOOST_CHECK_EQUAL(true, retVal);
	}

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(0, '0'));
	BOOST_CHECK_EQUAL(false, retVal);

	for(i=1; i <= BAG_SIZE; i++) {
		BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(i, 'z' - i));
		BOOST_CHECK_EQUAL(true, retVal);
	}

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(0, '0'));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(delete pBag);
}

BOOST_AUTO_UNIT_TEST(PropertyBag_clear_test) {
	tTestBag* pBag;

	BOOST_CHECK_NO_THROW(pBag = new tTestBag());
	
	bool retVal;
	unsigned char v;

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(1, 'a'));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(10, 'b'));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(pBag->clear());

	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(1, v));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->getProperty(10, v));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(delete pBag);
}


BOOST_AUTO_UNIT_TEST(PropertyBag_Iterator_test) {
	tTestBag* pBag;

	BOOST_CHECK_NO_THROW(pBag = new tTestBag());
	
	bool retVal;
	unsigned char v;
	int k;

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(1, 'a'));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(10, 'b'));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(retVal = pBag->setProperty(30, 'b'));
	BOOST_CHECK_EQUAL(true, retVal);

	tTestBag::Iterator* pItr;
	BOOST_CHECK_NO_THROW(pItr = new tTestBag::Iterator(*pBag));
	
	BOOST_CHECK_NO_THROW(retVal = pItr->nextProperty(k, v));
	BOOST_CHECK_EQUAL(true, retVal);

	BOOST_CHECK_NO_THROW(retVal = pItr->nextProperty(k, v));
	BOOST_CHECK_EQUAL(true, retVal);

    BOOST_CHECK_NO_THROW(retVal = pItr->nextProperty(k, v));
	BOOST_CHECK_EQUAL(true, retVal);

    BOOST_CHECK_NO_THROW(retVal = pItr->nextProperty(k, v));
	BOOST_CHECK_EQUAL(false, retVal);

    BOOST_CHECK_NO_THROW(retVal = pItr->nextProperty(k, v));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(delete pItr);

	BOOST_CHECK_NO_THROW(pBag->clear());

	BOOST_CHECK_NO_THROW(pItr = new tTestBag::Iterator(*pBag));

    BOOST_CHECK_NO_THROW(retVal = pItr->nextProperty(k, v));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(delete pItr);

	BOOST_CHECK_NO_THROW(delete pBag);
}