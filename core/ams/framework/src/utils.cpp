#include "utils.h"
#include "outBuffer.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("utils.cpp");
/******************************************************
*
******************************************************/
unsigned short SetShort(const char* current)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SetShort");

	unsigned short value = 0;
	char len = sizeof(short);
	while(len--)
		value = value << 8 | (*current++ & 0xff);
	return value;
}
/******************************************************
*
******************************************************/
unsigned long SetLong(const char* current)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("SetLong");

	unsigned long value = 0;
	char len = sizeof(long);

	while(len--)
		value = value << 8 | (*current++ & 0xff);
	return value;
}

/******************************************************
*
******************************************************/
void PutChar(const long value, unsigned char *buf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PutChar(const long,unsigned char*)");

	buf[3] = (char) value          & 0xFF;
	buf[2] = (char) (value >> 8 )  & 0xFF;
	buf[1] = (char) (value >> 16 ) & 0xFF;
	buf[0] = (char) (value >> 24 ) & 0xFF;
	return;
}

/******************************************************
*
******************************************************/
void PutChar(const short value, unsigned char *buf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("PutChar(const short,unsigned char*)");

	buf[1] = value          & 0xFF;
	buf[0] = (value >> 8 )  & 0xFF;
	return;
}

/******************************************************
*
******************************************************/
unsigned char* Char(long value, unsigned char *buf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Char(long,unsigned char*)");

	buf[3] = (char) value          & 0xFF;
	buf[2] = (char) (value >> 8 )  & 0xFF;
	buf[1] = (char) (value >> 16 ) & 0xFF;
	buf[0] = (char) (value >> 24 ) & 0xFF;

	return buf;
}

/******************************************************
*
******************************************************/
unsigned char* Char(short value, unsigned char *buf)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("Char(short,unsigned char*)");

   	buf[1] = value          & 0xFF;
	buf[0] = (value >> 8 )  & 0xFF;

	return buf;
}

/******************************************************
* OutBuffer functions
******************************************************/
unsigned char OutBuffer::GetByte(const unsigned int shift,const unsigned short v) {
	AMS_DEBUG_DEFINE_FUNC_INFO("OutBuffer::GetByte(const unsigned int,const unsigned short)");

	return (unsigned char)(v >> shift);
}

unsigned char OutBuffer::GetByte(const unsigned int shift,const short v) {
	AMS_DEBUG_DEFINE_FUNC_INFO("OutBuffer::GetByte(const unsigned int,const short)");

	return (unsigned char)(v >> shift);
}

unsigned short OutBuffer::GetShort(unsigned int shift,const unsigned long v) {
	AMS_DEBUG_DEFINE_FUNC_INFO("OutBuffer::GetShort(unsigned int,const unsigned long)");

	return (unsigned short)(v >> shift);
}

unsigned short OutBuffer::GetShort(unsigned int shift,const long v) {
	AMS_DEBUG_DEFINE_FUNC_INFO("OutBuffer::GetShort(unsigned int,const long)");

	return (unsigned short)(v >> shift);
}

/******************************************************
*
******************************************************/
unsigned short GetMjdFromGdate(GREGORIAN_DATE *gDate)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("GetMjdFromGdate");

	long                 l = (gDate->month == 0 || gDate->month == 1) ? 1 : 0;
	return (unsigned short)((((gDate->year - 1900 - l) * 36525)/100) + (((gDate->month + 2 + l * 12) * 306001)/10000) + 14956 + gDate->day);
}

/******************************************************
*
******************************************************/
unsigned long  GetUtcFromMjd(unsigned short mjd, unsigned long hour)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("GetUtcFromMjd");

	return (unsigned long)(((mjd - 40587) * 24 * 60 * 60) + hour);
}

/******************************************************
*
******************************************************/
unsigned long  GetUtcFromGdate(GREGORIAN_DATE *gDate)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("GetUtcFromGdate");

	return GetUtcFromMjd(GetMjdFromGdate(gDate), gDate->hour);
}
