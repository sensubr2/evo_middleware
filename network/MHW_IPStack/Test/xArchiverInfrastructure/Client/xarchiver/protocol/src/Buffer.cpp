#include <stdafx.h>
#include "encoding.h"

using namespace xArchiver;

bool InputBuff::getByte(unsigned char& bt) {
	if (isEOF()) return false;
	bt = *(currPos_++);
	return true;
}

bool OutputBuff::putByte(unsigned char bt) {
	if (isEOF()) return false;
	*(currPos_++) = bt;
	return true;
}
