// stdafx.h : include file for standard system include files,
// or project specific include files that are used frequently, but
// are changed infrequently
//

#pragma once


#define WIN32_LEAN_AND_MEAN		// Exclude rarely-used stuff from Windows headers

#define _ALL_SOURCE 1

#define _CRT_SECURE_NO_DEPRECATE 
#define _SCL_SECURE_NO_DEPRECATE

#define _USE_32BIT_TIME_T 1

#define PREFIX(f)   _##f
#define strdup    PREFIX(strdup)


#ifdef USE_STD_IO
#include <io.h>

#define open	 PREFIX(open)
#define read	 PREFIX(read)
#define write    PREFIX(write)
#define lseek    PREFIX(lseek)

#else
#define OVERRIDE_STD_CALLS
#include <posix_xtvfs.h>
#endif

#include "config.h"
#include "tftp_hpa.h"
#include "tftpsubs.h"

#ifndef SIGALRM
#define SIGALRM SIGILL
#endif

#ifdef _MSC_VER

#ifndef alarm
#define alarm(X) do {} while(0)
#endif

#endif
