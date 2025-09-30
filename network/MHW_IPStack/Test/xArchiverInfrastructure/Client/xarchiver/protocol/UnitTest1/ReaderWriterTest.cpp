#include "stdafx.h"

#include "encoding.h"

using namespace xArchiver;

static unsigned char SAMPLE_BUFF[] = { 0, 1, 2, 3 };
static unsigned int SAMPLE_BUFF_LENGTH = sizeof(SAMPLE_BUFF);

BOOST_AUTO_UNIT_TEST(BuffReader_readUByte_test) {
	InputBuff iBuff(SAMPLE_BUFF, SAMPLE_BUFF_LENGTH);
	BuffReader* pReader;

	BOOST_CHECK_NO_THROW(pReader = new BuffReader(iBuff));

	bool eof;
	BOOST_CHECK_NO_THROW(eof = pReader->isEOF());
	BOOST_CHECK_EQUAL(false, eof);

	BufferStatus st;
	unsigned char bt;
	for(unsigned char i=0; i<SAMPLE_BUFF_LENGTH; i++) {
		
		BOOST_CHECK_NO_THROW(st = pReader->readUByte(bt));
		BOOST_CHECK_EQUAL(BUFFER_OK, st);
		BOOST_CHECK_EQUAL(i, bt);
	}

	BOOST_CHECK_NO_THROW(st = pReader->readUByte(bt));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	BOOST_CHECK_NO_THROW(eof = pReader->isEOF());
	BOOST_CHECK_EQUAL(true, eof);

	BOOST_CHECK_NO_THROW(delete pReader);
}

BOOST_AUTO_UNIT_TEST(BuffReader_readUShort_test) {
	InputBuff iBuff(SAMPLE_BUFF, SAMPLE_BUFF_LENGTH);
	BuffReader* pReader;
	BOOST_CHECK_NO_THROW(pReader = new BuffReader(iBuff));
	
	unsigned short sh;
	BufferStatus st;
	BOOST_CHECK_NO_THROW(st = pReader->readUShort(sh));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);
	BOOST_CHECK_EQUAL(1, sh);

	BOOST_CHECK_NO_THROW(st = pReader->readUShort(sh));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);
	BOOST_CHECK_EQUAL((2<<8)+3, sh);

	BOOST_CHECK_NO_THROW(st = pReader->readUShort(sh));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	BOOST_CHECK_NO_THROW(delete pReader);
}


BOOST_AUTO_UNIT_TEST(BuffReader_readULong_test) {
	InputBuff iBuff(SAMPLE_BUFF, SAMPLE_BUFF_LENGTH);
	BuffReader* pReader;
	BOOST_CHECK_NO_THROW(pReader = new BuffReader(iBuff));
	
	unsigned long v;
	BufferStatus st;
	BOOST_CHECK_NO_THROW(st = pReader->readULong(v));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);
	BOOST_CHECK_EQUAL((1<<16) + (2<<8) + 3, v);

	BOOST_CHECK_NO_THROW(st = pReader->readULong(v));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	BOOST_CHECK_NO_THROW(delete pReader);
}

static unsigned char STRING_BUFF[] = { 0x3, 0x41, 0x42,0x43 };
static unsigned char EXPECTED_STRING[] = "ABC";

BOOST_AUTO_UNIT_TEST(BuffReader_readString_test) {
	InputBuff iBuff(STRING_BUFF, sizeof(STRING_BUFF));
	BuffReader* pReader;
	BOOST_CHECK_NO_THROW(pReader = new BuffReader(iBuff));
	
	const unsigned char* s;
	BufferStatus st;
	BOOST_CHECK_NO_THROW(st = pReader->readString(s));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);
	BOOST_CHECK_EQUAL(0, strcmp((const char*)EXPECTED_STRING, (const char*)s));
	
	BOOST_CHECK_NO_THROW(delete[] s);
	BOOST_CHECK_NO_THROW(delete pReader);
}


static const unsigned int WRITE_BUFF_LENGTH = 5;
static unsigned char WRITE_BUFF[WRITE_BUFF_LENGTH];

static const unsigned char TEST_BUFF[] = {0, 1, 2, 3, 4};


BOOST_AUTO_UNIT_TEST(BuffWriter_writeUByte_test) {
	memset(WRITE_BUFF, 255, WRITE_BUFF_LENGTH);
	OutputBuff oBuff(WRITE_BUFF, WRITE_BUFF_LENGTH);
	BuffWriter* pWriter;

	BOOST_CHECK_NO_THROW(pWriter = new BuffWriter(oBuff));

	bool eof;
	BOOST_CHECK_NO_THROW(eof = pWriter->isEOF());
	BOOST_CHECK_EQUAL(false, eof);

	BufferStatus st;
	unsigned char bt;
	for(unsigned char i=0; i<WRITE_BUFF_LENGTH; i++) {
		BOOST_CHECK_NO_THROW(st = pWriter->writeUByte(i));
		BOOST_CHECK_EQUAL(BUFFER_OK, st);
	}

	BOOST_CHECK_NO_THROW(st = pWriter->writeUByte('0'));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	BOOST_CHECK_NO_THROW(eof = pWriter->isEOF());
	BOOST_CHECK_EQUAL(true, eof);

	BOOST_CHECK_EQUAL(0,memcmp(WRITE_BUFF, TEST_BUFF, WRITE_BUFF_LENGTH));

	BOOST_CHECK_NO_THROW(delete pWriter);
}

BOOST_AUTO_UNIT_TEST(BuffWriter_writeUShort_test) {
	memset(WRITE_BUFF, 255, WRITE_BUFF_LENGTH);
	OutputBuff oBuff(WRITE_BUFF, WRITE_BUFF_LENGTH);
	BuffWriter* pWriter;

	BOOST_CHECK_NO_THROW(pWriter = new BuffWriter(oBuff));
	
	BufferStatus st;
	BOOST_CHECK_NO_THROW(st = pWriter->writeUShort(1));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);

	BOOST_CHECK_NO_THROW(st = pWriter->writeUShort((2<<8)+3));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);

	BOOST_CHECK_NO_THROW(st = pWriter->writeUShort(33));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	bool eof;
	BOOST_CHECK_NO_THROW(eof = pWriter->isEOF());
	BOOST_CHECK_EQUAL(false, eof);

	BOOST_CHECK_NO_THROW(st = pWriter->writeUByte(4));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);

	BOOST_CHECK_NO_THROW(st = pWriter->writeUShort(33));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	BOOST_CHECK_EQUAL(0,memcmp(WRITE_BUFF, TEST_BUFF, WRITE_BUFF_LENGTH));

	BOOST_CHECK_NO_THROW(delete pWriter);
}


BOOST_AUTO_UNIT_TEST(BuffWriter_writeULong_test) {
	memset(WRITE_BUFF, 255, WRITE_BUFF_LENGTH);
	OutputBuff oBuff(WRITE_BUFF, WRITE_BUFF_LENGTH);
	BuffWriter* pWriter;

	BOOST_CHECK_NO_THROW(pWriter = new BuffWriter(oBuff));
	
	BufferStatus st;
	BOOST_CHECK_NO_THROW(st = pWriter->writeULong((1<<16) + (2<<8) + 3));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);

	BOOST_CHECK_NO_THROW(st = pWriter->writeULong(33));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	bool eof;
	BOOST_CHECK_NO_THROW(eof = pWriter->isEOF());
	BOOST_CHECK_EQUAL(false, eof);

	BOOST_CHECK_NO_THROW(st = pWriter->writeUByte(4));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);

	BOOST_CHECK_NO_THROW(st = pWriter->writeULong(33));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);

	BOOST_CHECK_EQUAL(0,memcmp(WRITE_BUFF, TEST_BUFF, WRITE_BUFF_LENGTH));

	BOOST_CHECK_NO_THROW(delete pWriter);
}


static const unsigned int STR_BUFF_LENGTH = 10;
static unsigned char STR_BUFF[STR_BUFF_LENGTH];
static unsigned char TEST_STR[]= "12345";
static const unsigned char STR_TEST_BUFF[] = { 5, '1', '2', '3', '4', '5'};


BOOST_AUTO_UNIT_TEST(BuffWriter_writeString_test) {
	memset(STR_BUFF, 255, STR_BUFF_LENGTH);
	OutputBuff oBuff(STR_BUFF, STR_BUFF_LENGTH);
	BuffWriter* pWriter;

	BOOST_CHECK_NO_THROW(pWriter = new BuffWriter(oBuff));
	
	BufferStatus st;
	BOOST_CHECK_NO_THROW(st = pWriter->writeString(TEST_STR));
	BOOST_CHECK_EQUAL(BUFFER_OK, st);

	bool eof;
	BOOST_CHECK_NO_THROW(eof = pWriter->isEOF());
	BOOST_CHECK_EQUAL(false, eof);

	unsigned int pos;
	BOOST_CHECK_NO_THROW(pos = oBuff.currPos());
	BOOST_CHECK_EQUAL(1+strlen((const char*)TEST_STR), pos);

	BOOST_CHECK_EQUAL(0,memcmp(STR_BUFF, STR_TEST_BUFF, 1+strlen((const char*)TEST_STR)));

	BOOST_CHECK_NO_THROW(st = pWriter->writeString(TEST_STR));
	BOOST_CHECK_EQUAL(BUFFER_EOF, st);


	BOOST_CHECK_NO_THROW(delete pWriter);
}

