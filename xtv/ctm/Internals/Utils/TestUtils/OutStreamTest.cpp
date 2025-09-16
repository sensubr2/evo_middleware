#include "stdafx.h"

using namespace NDS_NS;

struct OutStream_tester : public Stream_tester {
	OutStream_tester() {
		outBigEndian_ = new OutStream(buff_, BUFFER_LENGTH, true) ;
		outLittleEndian_ = new OutStream(buff_, BUFFER_LENGTH, false) ;
	}
	~OutStream_tester() {
		delete outBigEndian_;
		delete outLittleEndian_;
	}

	OutStream* outBigEndian_;
	OutStream* outLittleEndian_;
};

BMOCK_TEST(OutStream_tester, OutStream_Char_test) {
	BOOST_CHECK_NO_THROW((*outBigEndian_) << CHAR_VALUE_BIG << CHAR_VALUE_SMALL 
		<< UNSIGNED_CHAR_VALUE_BIG << UNSIGNED_CHAR_VALUE_SMALL);
	BOOST_CHECK(!memcmp(buff_, CHAR_SAMPLE, 4));
}

BMOCK_TEST(OutStream_tester, OutStream_Short_big_endian_test) {
	BOOST_CHECK_NO_THROW((*outBigEndian_) << SHORT_VALUE_BIG << SHORT_VALUE_SMALL 
		<< UNSIGNED_SHORT_VALUE_BIG << UNSIGNED_SHORT_VALUE_SMALL);
	BOOST_CHECK(!memcmp(buff_, SHORT_SAMPLE_BIG_ENDIAN, 8));
}
BMOCK_TEST(OutStream_tester, OutStream_Short_little_endian_test) {
	BOOST_CHECK_NO_THROW((*outLittleEndian_) << SHORT_VALUE_BIG << SHORT_VALUE_SMALL 
		<< UNSIGNED_SHORT_VALUE_BIG << UNSIGNED_SHORT_VALUE_SMALL);
	BOOST_CHECK(!memcmp(buff_, SHORT_SAMPLE, 8));
}

BMOCK_TEST(OutStream_tester, OutStream_Int_big_endian_test) {
	BOOST_CHECK_NO_THROW((*outBigEndian_) << INT_VALUE_BIG << INT_VALUE_SMALL 
		<< UNSIGNED_INT_VALUE_BIG << UNSIGNED_INT_VALUE_SMALL);
	BOOST_CHECK(!memcmp(buff_, INT_SAMPLE_BIG_ENDIAN, 16));
}
BMOCK_TEST(OutStream_tester, OutStream_Int_little_endian_test) {
	BOOST_CHECK_NO_THROW((*outLittleEndian_) << INT_VALUE_BIG << INT_VALUE_SMALL 
		<< UNSIGNED_INT_VALUE_BIG << UNSIGNED_INT_VALUE_SMALL);
	BOOST_CHECK(!memcmp(buff_, INT_SAMPLE, 16));
}

BMOCK_TEST(OutStream_tester, OutStream_Long_big_endian_test) {
	BOOST_CHECK_NO_THROW((*outBigEndian_) << LONG_VALUE_BIG << LONG_VALUE_SMALL 
		<< UNSIGNED_LONG_VALUE_BIG << UNSIGNED_LONG_VALUE_SMALL);
	BOOST_CHECK(!memcmp(buff_, INT_SAMPLE_BIG_ENDIAN, 16));
}
BMOCK_TEST(OutStream_tester, OutStream_Long_little_endian_test) {
	BOOST_CHECK_NO_THROW((*outLittleEndian_) << LONG_VALUE_BIG << LONG_VALUE_SMALL 
		<< UNSIGNED_LONG_VALUE_BIG << UNSIGNED_LONG_VALUE_SMALL);
	BOOST_CHECK(!memcmp(buff_, INT_SAMPLE, 16));
}

BMOCK_TEST(OutStream_tester, OutStream_String_test) {
	BOOST_CHECK_NO_THROW((*outLittleEndian_) << (char*)STRING);
	BOOST_CHECK_EQUAL(buff_[0], strlen(STRING));
	BOOST_CHECK(!memcmp(buff_+1, STRING, strlen(STRING)));
}

BMOCK_TEST(OutStream_tester, OutStream_Pos_test) {
	BOOST_CHECK_NO_THROW((*outLittleEndian_) << LONG_VALUE_BIG << INT_VALUE_SMALL 
		<< UNSIGNED_SHORT_VALUE_BIG << UNSIGNED_CHAR_VALUE_SMALL);
	BOOST_CHECK(sizeof(LONG_VALUE_BIG) +  sizeof(INT_VALUE_SMALL) +
			sizeof(UNSIGNED_SHORT_VALUE_BIG) + sizeof(UNSIGNED_CHAR_VALUE_SMALL) == outLittleEndian_->pos());
}
