#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers
#define _CRT_SECURE_NO_DEPRECATE
#define _SCL_SECURE_NO_DEPRECATE



#include "config.h"

#include "Buffer.hpp"
#include "OutStream.hpp"
#include "InStream.hpp"

#include "xtvser_common.h"

#include <string.h>

using namespace NDS_NS;

InStream:: InStream(char* buff, unsigned int length)
: buff_(buff, length) {
#ifdef XTVSER_CONFIG_CPU_BIG_ENDIAN
	bigEndian_ = true;
#else
	bigEndian_ = false;
#endif
}

//For testing - enable testing big and little endian
InStream:: InStream(char* buff, unsigned int length, bool bigEndian)
: buff_(buff, length), bigEndian_(bigEndian) {
}

InStream& InStream::operator>>(char& v) {
	return *this >> (unsigned char&)v;
}

InStream& InStream::operator>>(unsigned char& v) {
	buff_.getByte(v);
	return *this;
}

InStream& InStream::operator>>(short& v) {
	return *this >> (unsigned short&)v;
}

InStream& InStream::operator>>(unsigned short& v) {
	static const unsigned int SHORT_SIZE = sizeof(unsigned short);
	union {
		unsigned char ch[SHORT_SIZE];
		unsigned short value;
	} tempBuff;

	readBytes(tempBuff.ch, SHORT_SIZE);
	v = tempBuff.value;
	return *this;
}

InStream& InStream::operator>>(int& v) {
	return *this >> (unsigned int&)v;
}

InStream& InStream::operator>>(unsigned int& v) {
	static const unsigned int LONG_SIZE = sizeof(unsigned long);
	union {
		unsigned char ch[LONG_SIZE];
		unsigned long value;
	} tempBuff;

	readBytes(tempBuff.ch, LONG_SIZE);
	v = tempBuff.value;
	return *this;
}

InStream& InStream::operator>>(long& v) {
	return *this >> (unsigned int&)v;
}

InStream& InStream::operator>>(unsigned long& v) {
	return *this >> (unsigned int&)v;
}

InStream& InStream::operator>>(char* v) {
	return *this >> (unsigned char*)v;
}

InStream& InStream::operator>>(unsigned char* v) {
	unsigned char c;
	*this >> c;
	readBytes(v, c);
	v[c] = 0;
	return *this;
}

void InStream::readBytes(unsigned char* buff, int count) {
	if (!buff_.canRead(count)) return;

	if(!bigEndian_)
	{
		for(int i = count-1; i >= 0; i--)
		{
			if (!buff_.getByte(buff[i])) return;
		}
	}
	else
	{
		for(int i = 0; i < count; i++)
		{
			if (!buff_.getByte(buff[i])) return;
		}
	}
}

bool InStream::skip(unsigned int numOfBytes)
{
	return buff_.skip(numOfBytes);
}
