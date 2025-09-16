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

OutStream:: OutStream(char* buff, unsigned int length)
: buff_(buff, length) {
#ifdef XTVSER_CONFIG_CPU_BIG_ENDIAN
	bigEndian_ = true;
#else
	bigEndian_ = false;
#endif
}

//For testing - enable testing big and little endian
OutStream:: OutStream(char* buff, unsigned int length, bool bigEndian)
: buff_(buff, length), bigEndian_(bigEndian) {
}

OutStream& OutStream::operator<<(char v) {
	return *this << (unsigned char)v;
}

OutStream& OutStream::operator<<(unsigned char v) {
	buff_.putByte(v);
	return *this;
}

OutStream& OutStream::operator<<(short v) {
	return *this << (unsigned short)v;
}

OutStream& OutStream::operator<<(unsigned short v) {
	static const unsigned int SHORT_SIZE = sizeof(unsigned short);
	union {
		unsigned char ch[SHORT_SIZE];
		unsigned short value;
	} tempBuff;

	tempBuff.value = v;
	writeBytes(tempBuff.ch, SHORT_SIZE);
	return *this;
}

OutStream& OutStream::operator<<(int v) {
	return *this << (unsigned int)v;
}

OutStream& OutStream::operator<<(unsigned int v) {
	static const unsigned int INT_SIZE = sizeof(unsigned int);
	union {
		unsigned char ch[INT_SIZE];
		unsigned long value;
	} tempBuff;

	tempBuff.value = v;
	writeBytes(tempBuff.ch, INT_SIZE);
	return *this;
}

OutStream& OutStream::operator<<(long v) {
	return *this << (unsigned long)v;
}

OutStream& OutStream::operator<<(unsigned long v) {
	static const unsigned int LONG_SIZE = sizeof(unsigned long);
	union {
		unsigned char ch[LONG_SIZE];
		unsigned long value;
	} tempBuff;

	tempBuff.value = v;
	writeBytes(tempBuff.ch, LONG_SIZE);
	return *this;
}

OutStream& OutStream::operator<<(char* v) {
	return *this << (unsigned char*)v;
}

OutStream& OutStream::operator<<(unsigned char* v) {
	int length = (int)strlen((const char*)v);
	*this << (unsigned char)length;
	writeBytes(v, length);
	return *this;
}

void OutStream::writeBytes(const unsigned char* buff, unsigned int count) {
	if (!buff_.canWrite(count)) return;

	if(!bigEndian_)
	{
		for(int i = count-1; i >= 0; i--)
		{
			if (!buff_.putByte(buff[i])) return;
		}
	}
	else
	{
		for(unsigned int i = 0; i < count; i++)
		{
			if (!buff_.putByte(buff[i])) return;
		}
	}
}
