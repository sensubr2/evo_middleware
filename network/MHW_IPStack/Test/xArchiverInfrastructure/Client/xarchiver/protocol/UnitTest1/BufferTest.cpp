#include <stdafx.h>

#include "encoding.h"

using namespace xArchiver;

static unsigned char SAMPLE_BUFF[] = "abcdefgh";
static const unsigned int SAMPLE_BUFF_LENGTH = 8;
static unsigned char WRITE_BUFF[SAMPLE_BUFF_LENGTH + 1];

BOOST_AUTO_UNIT_TEST(InputBuff_read_test) {
	InputBuff* pBuff;
	bool eof;
	bool retVal;
	unsigned char nextByte;

	BOOST_CHECK_NO_THROW(pBuff = new InputBuff(SAMPLE_BUFF, SAMPLE_BUFF_LENGTH));

	unsigned char* pData;
	unsigned int buffLength;
	BOOST_CHECK_NO_THROW(pData = pBuff->getBuff());
	BOOST_CHECK_EQUAL(SAMPLE_BUFF, pData);
	BOOST_CHECK_NO_THROW(buffLength = pBuff->getBuffLength());
	BOOST_CHECK_EQUAL(SAMPLE_BUFF_LENGTH, buffLength);

	for(unsigned char c='a'; c <='h'; c++) {
		BOOST_CHECK_NO_THROW(eof = pBuff->isEOF());
		BOOST_CHECK_EQUAL(false, eof);
		BOOST_CHECK_NO_THROW(retVal = pBuff->getByte(nextByte));
		BOOST_CHECK_EQUAL(true, retVal);
		BOOST_CHECK_EQUAL(c, nextByte);
	}
	BOOST_CHECK_NO_THROW(eof = pBuff->isEOF());
	BOOST_CHECK_EQUAL(true, eof);
	BOOST_CHECK_NO_THROW(retVal = pBuff->getByte(nextByte));
	BOOST_CHECK_EQUAL(false, retVal);

	BOOST_CHECK_NO_THROW(delete pBuff);
}


void CanReadTest(InputBuff* pBuff, unsigned int expectedPos) {
	unsigned int currPos;
	unsigned int bytesLeft;
	unsigned int buffLength;

	BOOST_CHECK_NO_THROW(currPos = pBuff->currPos());
	BOOST_CHECK_EQUAL(expectedPos, currPos);

	BOOST_CHECK_NO_THROW(bytesLeft = pBuff->bytesLeft());
	BOOST_CHECK_NO_THROW(buffLength = pBuff->getBuffLength());
	BOOST_CHECK_EQUAL(buffLength, currPos + bytesLeft);

	bool retVal;
	if (bytesLeft > 0) {
		BOOST_CHECK_NO_THROW(retVal = pBuff->canRead(bytesLeft - 1));
		BOOST_CHECK_EQUAL(true, retVal);
	}

	BOOST_CHECK_NO_THROW(retVal = pBuff->canRead(bytesLeft));
	BOOST_CHECK_EQUAL(true, retVal);

    BOOST_CHECK_NO_THROW(retVal = pBuff->canRead(bytesLeft + 1));
	BOOST_CHECK_EQUAL(false, retVal);


}

BOOST_AUTO_UNIT_TEST(InputBuff_canRead_test) {
	static const unsigned int PARTIAL_COUNT = 4;

	InputBuff* pBuff;
	BOOST_CHECK_NO_THROW(pBuff = new InputBuff(SAMPLE_BUFF, SAMPLE_BUFF_LENGTH));
	
	CanReadTest(pBuff, 0);

	unsigned char bt;
	for(int i=0; i<PARTIAL_COUNT; i++)
		BOOST_CHECK_NO_THROW(pBuff->getByte(bt));
	
	CanReadTest(pBuff, PARTIAL_COUNT);
		
	for(int i=0; i < SAMPLE_BUFF_LENGTH - PARTIAL_COUNT; i++)
		BOOST_CHECK_NO_THROW(pBuff->getByte(bt));

	CanReadTest(pBuff, SAMPLE_BUFF_LENGTH);

	BOOST_CHECK_NO_THROW(delete pBuff);
}

BOOST_AUTO_UNIT_TEST(OutputBuff_write_test) {
	OutputBuff* pBuff;
	bool eof;
	bool retVal;

	BOOST_CHECK_NO_THROW(pBuff = new OutputBuff(WRITE_BUFF, SAMPLE_BUFF_LENGTH));

	unsigned char* pData;
	unsigned int buffLength;
	BOOST_CHECK_NO_THROW(pData = pBuff->getBuff());
	BOOST_CHECK_EQUAL(WRITE_BUFF, pData);
	BOOST_CHECK_NO_THROW(buffLength = pBuff->getBuffLength());
	BOOST_CHECK_EQUAL(SAMPLE_BUFF_LENGTH, buffLength);

	for(unsigned char c='a'; c <='h'; c++) {
		BOOST_CHECK_NO_THROW(eof = pBuff->isEOF());
		BOOST_CHECK_EQUAL(false, eof);
		BOOST_CHECK_NO_THROW(retVal = pBuff->putByte(c));
		BOOST_CHECK_EQUAL(true, retVal);
	}

	BOOST_CHECK_NO_THROW(eof = pBuff->isEOF());
	BOOST_CHECK_EQUAL(true, eof);
	BOOST_CHECK_NO_THROW(retVal = pBuff->putByte(0));
	BOOST_CHECK_EQUAL(false, retVal);

	WRITE_BUFF[SAMPLE_BUFF_LENGTH] = 0;
	BOOST_CHECK_EQUAL(0, strcmp((char*)SAMPLE_BUFF, (char*)WRITE_BUFF));

	BOOST_CHECK_NO_THROW(delete pBuff);
}

void CanWriteTest(OutputBuff* pBuff, unsigned int expectedPos) {
	unsigned int currPos;
	unsigned int bytesLeft;
	unsigned int buffLength;

	BOOST_CHECK_NO_THROW(currPos = pBuff->currPos());
	BOOST_CHECK_EQUAL(expectedPos, currPos);

	BOOST_CHECK_NO_THROW(bytesLeft = pBuff->bytesLeft());
	BOOST_CHECK_NO_THROW(buffLength = pBuff->getBuffLength());
	BOOST_CHECK_EQUAL(buffLength, currPos + bytesLeft);

	bool retVal;
	if (bytesLeft > 0) {
		BOOST_CHECK_NO_THROW(retVal = pBuff->canWrite(bytesLeft - 1));
		BOOST_CHECK_EQUAL(true, retVal);
	}

	BOOST_CHECK_NO_THROW(retVal = pBuff->canWrite(bytesLeft));
	BOOST_CHECK_EQUAL(true, retVal);

    BOOST_CHECK_NO_THROW(retVal = pBuff->canWrite(bytesLeft + 1));
	BOOST_CHECK_EQUAL(false, retVal);

}

BOOST_AUTO_UNIT_TEST(OutputBuff_canWrite_test) {
	static const unsigned int PARTIAL_COUNT = 6;

	OutputBuff* pBuff;
	BOOST_CHECK_NO_THROW(pBuff = new OutputBuff(WRITE_BUFF, SAMPLE_BUFF_LENGTH));
	
	CanWriteTest(pBuff, 0);

	for(int i=0; i<PARTIAL_COUNT; i++)
		BOOST_CHECK_NO_THROW(pBuff->putByte(0));
	
	CanWriteTest(pBuff, PARTIAL_COUNT);
		
	for(int i=0; i < SAMPLE_BUFF_LENGTH - PARTIAL_COUNT; i++)
		BOOST_CHECK_NO_THROW(pBuff->putByte(0));

	CanWriteTest(pBuff, SAMPLE_BUFF_LENGTH);

	BOOST_CHECK_NO_THROW(delete pBuff);
}

