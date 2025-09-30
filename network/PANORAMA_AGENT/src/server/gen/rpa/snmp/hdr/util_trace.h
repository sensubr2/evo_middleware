/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Trace utilities
	Created		: 22/02/2010
******************************************************************************/

#ifndef _UTIL_TRACE_H_
#define _UTIL_TRACE_H_

#ifdef DIAG_DEBUG
#define 	TRACE trace
#define 	SHOW_HEX_DUMP show_hex_dump
#else
#define 	TRACE ;
#define 	SHOW_HEX_DUMP ;
#endif	// _DEBUG_

enum {
	TRACE_TRACE,
	TRACE_DEBUG,
	TRACE_INFO,
	TRACE_WARN,
	TRACE_ERROR,
	TRACE_FATAL,
	TRACE_OFF
};

void trace(int level, char* file, int line, char* fmt, ...);

#endif /* _UTIL_TRACE_H_ */
