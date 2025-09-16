#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE



#include "config.h"

#include "Buffer.hpp"
#include "OutStream.hpp"
#include "InStream.hpp"

#include <string.h>

using namespace NDS_NS;

bool InputBuff::getByte(unsigned char& bt) {
    if (isEOF()) return false;
    bt = *(currPos_++);
    return true;
}

bool InputBuff::skip(unsigned int numOfBytes)
{
	for(unsigned int i=0; i<numOfBytes; i++)
	{
		if (isEOF())
			return false;
		currPos_++;
	}
	return true;
}

bool OutputBuff::putByte(unsigned char bt) {
    if (isEOF()) return false;
    *(currPos_++) = bt;
    return true;
}

