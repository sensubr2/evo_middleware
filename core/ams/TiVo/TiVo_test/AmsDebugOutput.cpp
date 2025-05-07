#include "System.h"
#include "amsDebug.h"
#include <Windows.h>

/******************************************************
*
******************************************************/
#ifdef AMS_DEBUG
#include <stdio.h>
#include <stdarg.h>
#include <Windows.h>

AMS_DEBUG_DEFINE_FILE_INFO("AmsDebugOutput.cpp");

char AmsDbgOut::buf_[ AMS_DEBUG_BUF_LEN ];

AmsDbgOut::AmsDbgOut(): componentID_(0xFFu)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsDbgOut::AmsDbgOut");

	AMS_Memset( buf_, 0, sizeof(buf_) );
}

void AmsDbgOut::Init()
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsDbgOut::Init");
	
	AMS_DEBUG_TRACE(("for TiVo OK\n"));
}

#ifdef UNIT_TEST
#pragma warning(disable : 4996)
#endif /* UNIT_TEST */
void AmsDbgOut::Set(const char *format, ...)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsDbgOut::Set");
	size_t  len;

	va_list list_t;
	va_start(list_t, format );
	len = vsprintf(buf_, format, list_t);
	if( len >= AMS_DEBUG_BUF_LEN )
	{
		AMS_Sprintf(&buf_[ AMS_DEBUG_BUF_LEN/2 ], " ERROR!!! BUFFER OWERWRITE!!! \n");
	}
	va_end( list_t );
}
#ifdef UNIT_TEST
#pragma warning(default : 4996)
#endif /* UNIT_TEST */

void AmsDbgOut::Output(unsigned char* file_name,
						unsigned char* func_name,
						int line_no,
						unsigned long level)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsDbgOut::Output");
	size_t  len;

	len = AMS_Strlen( buf_ );
	if( buf_[ len - 1 ] != '\n' )
	{
		buf_[ len ] = '\n';
		buf_[ len + 1 ] = 0;
	}
	OUT_F( "!%s -AMS <F:%s P:%s L:%d >%s",
			(AMS_DEBUG_LEVEL_ERROR==level)?"ERR":((AMS_DEBUG_LEVEL_WARNING==level)?"WRN":"LOW"),
			file_name, func_name, line_no, buf_);
	Sleep(200);
}

#ifdef UNIT_TEST
#pragma warning(disable : 4996)
#endif /* UNIT_TEST */
void AmsDbgOut::AddToBuf(const char *format, ...)
{
	AMS_DEBUG_DEFINE_FUNC_INFO("AmsDbgOut::AddToBuf");

	va_list list_t;
	va_start(list_t, format );
	size_t  len;
	bool fOK;

	len = AMS_Strlen(buf_);
	fOK = ( len < AMS_DEBUG_BUF_LEN );
	if( fOK )
	{
		len += vsprintf(&buf_[ len ], format, list_t);
		fOK = ( len >= AMS_DEBUG_BUF_LEN );
	}
	if( !fOK )
	{
		AMS_Sprintf(&buf_[ AMS_DEBUG_BUF_LEN/2 ], " ERROR!!! BUFFER OWERWRITE!!! \n");
	}
	va_end( list_t );
}
#ifdef UNIT_TEST
#pragma warning(default : 4996)
#endif /* UNIT_TEST */

#endif /* AMS_DEBUG */
