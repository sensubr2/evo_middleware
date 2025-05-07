#include <stdafx.h>
#define __wtypes_h__

#include <stdio.h>
#include <stdarg.h>
#include <string.h> 

#include <outBuffer.h>

namespace std {
	ostream &operator << (ostream &os,const OutBufferBe &) {
		return os;
	}
	istream &operator >> (istream &is,OutBufferBe &) {
		return is;
	}
}


void AMS_Memcpy(void *target,void *source,int length)
{
	memcpy(target,source,length);
}

void AMS_Memset(void *target, char c, int length)
{
	memset(target, c, length);
}

int AMS_Sprintf(char *buffer, const char *format, ...)
{
	int result;
	va_list list_t;
	va_start( list_t, format );
	result = vsprintf( buffer, format, list_t );
	va_end( list_t );
	return result;
}
}

/****************************************************
*
****************************************************/
size_t AMS_Strlen(const char *str)
{
	return strlen( str );
}
