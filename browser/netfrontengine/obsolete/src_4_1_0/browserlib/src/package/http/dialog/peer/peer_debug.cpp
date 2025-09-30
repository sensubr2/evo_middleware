/*
	peer_debug.cpp
	Copyright(c) 2005-2006 ACCESS CO., LTD.
	All rights are reserved by ACCESS CO., LTD., whether the whole or
	part of the source code including any modifications.
*/

/// @file  peer_debug.cpp
///
/// @brief  Implementation of debug peer functions
///
/// @author  Masayuki Nagamachi <nagamati@access.co.jp>

#include <stdio.h>
#include <windows.h>

#include <slim/libcore.h>

#ifdef SLIM_CONFIG_DEBUG

static void SAppliOutputDebugString(char* pszFormat, ...)
{
	va_list	argp;
	char pszBuf[512];

	va_start(argp, pszFormat);
	vsprintf(pszBuf, pszFormat, argp);
	va_end(argp);

	OutputDebugString(pszBuf);
}

void slimDebugPrintfPeer(char *in_format, ...)
{
	va_list	argp;
	char pszBuf[512];

	va_start(argp, in_format);
	vsprintf(pszBuf, in_format, argp);
	va_end(argp);

	OutputDebugString(pszBuf);
}

void slimDebugPrintfWPeer(char *in_format, ...)
{
	va_list	argp;
	char pszBuf[512];

	va_start(argp, in_format);
	vsprintf(pszBuf, in_format, argp);
	va_end(argp);

	OutputDebugString(pszBuf);
}

void slimDebugAssertFailPeer(char *in_condition, char *in_filename, 
							 int in_lineno, int in_verbosity, char *in_msg)
{
	if (in_msg != slim_nil)
	{
		SAppliOutputDebugString(
			"%s(%d) : %s -- Assertion failed.\t%s",
			in_filename, in_lineno, in_condition, in_msg);
	}
	else
	{
		SAppliOutputDebugString(
			"%s(%d) : %s -- Assertion failed.", 
			in_filename, in_lineno, in_condition);
	}
}

#endif // SLIM_CONFIG_DEBUG
