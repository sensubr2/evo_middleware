#include "stdafx.h"

using namespace NDS_NS;

const char Stream_tester::STRING[] = "absdt";
const char Stream_tester::CHAR_SAMPLE[] = {
	CHAR_VALUE_BIG, CHAR_VALUE_SMALL,
	UNSIGNED_CHAR_VALUE_BIG, UNSIGNED_CHAR_VALUE_SMALL
};


const char Stream_tester::SHORT_SAMPLE[] = {
	static_cast<const char>(LowByte(SHORT_VALUE_BIG)), 	static_cast<const char>(LowByte(SHORT_VALUE_BIG>>8)),
	static_cast<const char>(LowByte(SHORT_VALUE_SMALL)), static_cast<const char>(LowByte(SHORT_VALUE_SMALL>>8)),
	static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_BIG)), static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_BIG>>8)),
	static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_SMALL)), static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_SMALL>>8))
};

const char Stream_tester::SHORT_SAMPLE_BIG_ENDIAN[] = {
	static_cast<const char>(LowByte(SHORT_VALUE_BIG>>8)), 	static_cast<const char>(LowByte(SHORT_VALUE_BIG)),
	static_cast<const char>(LowByte(SHORT_VALUE_SMALL>>8)), static_cast<const char>(LowByte(SHORT_VALUE_SMALL)),
	static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_BIG>>8)), static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_BIG)),
	static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_SMALL>>8)), static_cast<const char>(LowByte(UNSIGNED_SHORT_VALUE_SMALL))
};

const char Stream_tester::INT_SAMPLE[] = {
	static_cast<const char>(LowByte(LONG_VALUE_BIG)), static_cast<const char>(LowByte(LONG_VALUE_BIG>>8)), static_cast<const char>(LowByte(LONG_VALUE_BIG>>16)), static_cast<const char>(LowByte(LONG_VALUE_BIG>>24)),
	static_cast<const char>(LowByte(LONG_VALUE_SMALL)), static_cast<const char>(LowByte(LONG_VALUE_SMALL>>8)), static_cast<const char>(LowByte(LONG_VALUE_SMALL>>16)), static_cast<const char>(LowByte(LONG_VALUE_SMALL>>24)),
	static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG>>8)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG>>16)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG>>24)),
	static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL>>8)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL>>16)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL>>24))
};

const char Stream_tester::INT_SAMPLE_BIG_ENDIAN[] = {
	static_cast<const char>(LowByte(LONG_VALUE_BIG>>24)), static_cast<const char>(LowByte(LONG_VALUE_BIG>>16)), static_cast<const char>(LowByte(LONG_VALUE_BIG>>8)), static_cast<const char>(LowByte(LONG_VALUE_BIG)),
	static_cast<const char>(LowByte(LONG_VALUE_SMALL>>24)), static_cast<const char>(LowByte(LONG_VALUE_SMALL>>16)), static_cast<const char>(LowByte(LONG_VALUE_SMALL>>8)), static_cast<const char>(LowByte(LONG_VALUE_SMALL)),
	static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG>>24)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG>>16)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG>>8)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_BIG)),
	static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL>>24)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL>>16)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL>>8)), static_cast<const char>(LowByte(UNSIGNED_LONG_VALUE_SMALL))
};


const char* Stream_tester::LONG_SAMPLE = Stream_tester::INT_SAMPLE;
const char* Stream_tester::LONG_SAMPLE_BIG_ENDIAN = Stream_tester::INT_SAMPLE_BIG_ENDIAN;