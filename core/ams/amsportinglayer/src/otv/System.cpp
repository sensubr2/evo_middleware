#include <stdio.h>
#include <stdarg.h>
#include <string.h> 

#include <amsportinglayer/inc/System.h>
#include "opentv_sspfunc.h"
#include "amsDebug.h"

AMS_DEBUG_DEFINE_FILE_INFO("system.cpp");
/****************************************************
*
****************************************************/
void AMS_Memset(void *target, char c, int length)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Memset");

	o_memset(target, c, length);
}

/****************************************************
*
****************************************************/
void AMS_Memcpy(void *target, void *source, int length)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Memcpy");

	o_memcpy(target, source,length);
}

/****************************************************
*
****************************************************/
int AMS_Sprintf(char *buffer, const char *format, ...)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AMS_Sprintf");

	int result;
	va_list list_t;
	va_start( list_t, format );
	result = vsprintf( buffer, format, list_t );
	va_end( list_t );
	return result;
}

/****************************************************
*
****************************************************/
size_t AMS_Strlen(const char *str)
{
	return strlen( str );
}
