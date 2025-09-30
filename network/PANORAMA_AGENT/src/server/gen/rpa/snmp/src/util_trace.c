/******************************************************************************
	Copyright 	: NDS 2010. All rights reserved.
	Author 		: Ovidiu BELDIE
	Purpose 	: Trace utilities
	Created		: 22/02/2010
******************************************************************************/
#include <stdio.h>
#include <stdarg.h>
#include "util_trace.h"

static int	s_tracing_level = TRACE_TRACE;

static char* s_trace_map [] = {
	"TRACE",
	"DEBUG",
	"INFO",
	"WARN",
	"ERROR",
	"FATAL"
};

/**
 *
 */
void trace(int level, char* file, int line, char* fmt, ...){
	va_list args;

	if (level < s_tracing_level){
		return;
	}
	printf("[%s] ", s_trace_map[level]);
	printf("[%s:%d] ", file, line);
	va_start(args, fmt);
	vprintf(fmt, args);
	printf("\n");
	va_end(args);
}


