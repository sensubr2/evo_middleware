#ifndef _TESTUTILS_STREAMTESTER_HPP_
#define _TESTUTILS_STREAMTESTER_HPP_

struct Stream_tester {
	static const int BUFFER_LENGTH = 16;
	char buff_[BUFFER_LENGTH];

	static const char CHAR_VALUE_BIG = 0x7E;
	static const char CHAR_VALUE_SMALL = 0x12;
	static const unsigned char UNSIGNED_CHAR_VALUE_BIG = 0xDA;
	static const unsigned char UNSIGNED_CHAR_VALUE_SMALL = 0x66;
	static const short SHORT_VALUE_BIG = 0x7FEE;
	static const short SHORT_VALUE_SMALL = 0x445;
	static const unsigned short UNSIGNED_SHORT_VALUE_BIG = 0xF678;
	static const unsigned short UNSIGNED_SHORT_VALUE_SMALL = 0x98;
	static const int INT_VALUE_BIG = 0xFFEE4590;
	static const int INT_VALUE_SMALL = 0x864;
	static const unsigned int UNSIGNED_INT_VALUE_BIG = 0xF900A990;
	static const unsigned int UNSIGNED_INT_VALUE_SMALL = 0x567A;
	static const long LONG_VALUE_BIG = 0xFFEE4590;
	static const long LONG_VALUE_SMALL = 0x864;
	static const unsigned long UNSIGNED_LONG_VALUE_BIG = 0xF900A990;
	static const unsigned long UNSIGNED_LONG_VALUE_SMALL = 0x567A;
	static const char STRING[];
	static const char CHAR_SAMPLE[];
	static const char SHORT_SAMPLE[];
	static const char SHORT_SAMPLE_BIG_ENDIAN[];
	static const char INT_SAMPLE[];
	static const char INT_SAMPLE_BIG_ENDIAN[];
	static const char* LONG_SAMPLE;
	static const char* LONG_SAMPLE_BIG_ENDIAN;
};

#endif /* _TESTUTILS_STREAMTESTER_HPP_ */
