#include "stdafx.h"

using namespace NDS_NS;

struct InStream_tester : public Stream_tester {
	InStream_tester() {
		inBigEndian_ = new InStream(buff_, BUFFER_LENGTH, true) ;
		inLittleEndian_ = new InStream(buff_, BUFFER_LENGTH, false) ;
	}
	~InStream_tester() {
		delete inBigEndian_;
		delete inLittleEndian_;
	}

	InStream* inBigEndian_;
	InStream* inLittleEndian_;
};

BMOCK_TEST(InStream_tester, InStream_Char_test) {
	char big, small;
	unsigned char ubig, usmall;
	memcpy(buff_, CHAR_SAMPLE, 4);
	BOOST_CHECK_NO_THROW((*inBigEndian_) >> big >> small >> ubig >> usmall);
	BOOST_CHECK_EQUAL(CHAR_VALUE_BIG, big);
	BOOST_CHECK_EQUAL(CHAR_VALUE_SMALL, small);
	BOOST_CHECK_EQUAL(UNSIGNED_CHAR_VALUE_BIG, ubig);
	BOOST_CHECK_EQUAL(UNSIGNED_CHAR_VALUE_SMALL, usmall);
}

BMOCK_TEST(InStream_tester, InStream_Short_big_endian_test) {
	short big, small;
	unsigned short ubig, usmall;
	memcpy(buff_, SHORT_SAMPLE_BIG_ENDIAN, 8);
	BOOST_CHECK_NO_THROW((*inBigEndian_) >> big >> small >> ubig >> usmall);
	BOOST_CHECK(big == SHORT_VALUE_BIG);
	BOOST_CHECK(small == SHORT_VALUE_SMALL);
	BOOST_CHECK(ubig == UNSIGNED_SHORT_VALUE_BIG);
	BOOST_CHECK(usmall == UNSIGNED_SHORT_VALUE_SMALL);
}

BMOCK_TEST(InStream_tester, InStream_Short_little_endian_test) {
	short big, small;
	unsigned short ubig, usmall;
	memcpy(buff_, SHORT_SAMPLE, 8);
	BOOST_CHECK_NO_THROW((*inLittleEndian_) >> big >> small >> ubig >> usmall);
	BOOST_CHECK_EQUAL(SHORT_VALUE_BIG, big);
	BOOST_CHECK_EQUAL(SHORT_VALUE_SMALL, small);
	BOOST_CHECK_EQUAL(UNSIGNED_SHORT_VALUE_BIG, ubig);
	BOOST_CHECK_EQUAL(UNSIGNED_SHORT_VALUE_SMALL, usmall);
}

BMOCK_TEST(InStream_tester, InStream_Int_big_endian_test) {
	int big, small;
	unsigned int ubig, usmall;
	memcpy(buff_, INT_SAMPLE_BIG_ENDIAN, 16);
	BOOST_CHECK_NO_THROW((*inBigEndian_) >> big >> small >> ubig >> usmall);
	BOOST_CHECK(big == INT_VALUE_BIG);
	BOOST_CHECK(small == INT_VALUE_SMALL);
	BOOST_CHECK(ubig == UNSIGNED_INT_VALUE_BIG);
	BOOST_CHECK(usmall == UNSIGNED_INT_VALUE_SMALL);
}
BMOCK_TEST(InStream_tester, InStream_Int_little_endian_test) {
	int big, small;
	unsigned int ubig, usmall;
	memcpy(buff_, INT_SAMPLE, 16);
	BOOST_CHECK_NO_THROW((*inLittleEndian_) >> big >> small >> ubig >> usmall);
	BOOST_CHECK(big == INT_VALUE_BIG);
	BOOST_CHECK(small == INT_VALUE_SMALL);
	BOOST_CHECK(ubig == UNSIGNED_INT_VALUE_BIG);
	BOOST_CHECK(usmall == UNSIGNED_INT_VALUE_SMALL);
}

BMOCK_TEST(InStream_tester, InStream_Long_big_endian_test) {
	int big, small;
	unsigned int ubig, usmall;
	memcpy(buff_, LONG_SAMPLE_BIG_ENDIAN, 16);
	BOOST_CHECK_NO_THROW((*inBigEndian_) >> big >> small >> ubig >> usmall);
	BOOST_CHECK(big == LONG_VALUE_BIG);
	BOOST_CHECK(small == LONG_VALUE_SMALL);
	BOOST_CHECK(ubig == UNSIGNED_LONG_VALUE_BIG);
	BOOST_CHECK(usmall == UNSIGNED_LONG_VALUE_SMALL);
}

BMOCK_TEST(InStream_tester, InStream_Long_little_endian_test) {
	int big, small;
	unsigned int ubig, usmall;
	memcpy(buff_, LONG_SAMPLE, 16);
	BOOST_CHECK_NO_THROW((*inLittleEndian_) >> big >> small >> ubig >> usmall);
	BOOST_CHECK(big == LONG_VALUE_BIG);
	BOOST_CHECK(small == LONG_VALUE_SMALL);
	BOOST_CHECK(ubig == UNSIGNED_LONG_VALUE_BIG);
	BOOST_CHECK(usmall == UNSIGNED_LONG_VALUE_SMALL);
}

BMOCK_TEST(InStream_tester, InStream_String_test) {
	char str[32];
	buff_[0] = strlen(STRING);
	memcpy(buff_+1, STRING, strlen(STRING));
	BOOST_CHECK_NO_THROW((*inLittleEndian_) >> str);
	BOOST_CHECK(!strcmp(str, STRING));
}

BMOCK_TEST(InStream_tester, InStream_Pos_test) {
	char cbig;
	unsigned short subig;
	int ismall;
	memcpy(buff_, LONG_SAMPLE, 16);
	BOOST_CHECK_NO_THROW((*inLittleEndian_) >> cbig >> subig >> ismall);
	BOOST_CHECK(sizeof(cbig) + sizeof(subig) + sizeof(ismall) == inLittleEndian_->pos());
}

