#include "System.h"
#include "amsDebug.h"

/******************************************************
*
******************************************************/
#ifdef AMS_DEBUG
#include <stdio.h>
#include <stdarg.h>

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

	XSTATUS stat = XDEBUG_RegisterComp( "AMS",
										&componentID_,
										XTRUE, /* - whether the component should be enabled 
												or disabled by default. Disabled components 
												still output error and warning messages,
												but not trace or anything else */
										AMS_DEBUG_LEVEL,
										NULL,
										XDEBUG_UNIT_TEST_NONE );
	switch( stat )
	{
	case XSTATUS_OK:
		AMS_DEBUG_TRACE(("XDEBUG registration OK\n"));
		break;
	case XSTATUS_ERROR:
		AMS_DEBUG_ERROR(("XDEBUG registeration not support (non debug build)\n"));
		break;
	case XSTATUS_NOT_AVAILABLE:
		AMS_DEBUG_ERROR(("XDEBUG registration not available. Try again later, after XTVServicesMWDebugInit() is called\n"));
		break;
	case XSTATUS_IN_USE:
		AMS_DEBUG_ERROR(("XDEBUG registration - no space for any new components\n"));
		break;
	}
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
#ifdef AMS_R15
	len = vsprintf(buf_, format, list_t);
#else
	len = vsnprintf(buf_, AMS_DEBUG_BUF_LEN, format, list_t);
#endif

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

	XDEBUG_FullPrintf(	componentID_,
						(char*)file_name,
						(char*)func_name,
						line_no,
						level,
						buf_ );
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
