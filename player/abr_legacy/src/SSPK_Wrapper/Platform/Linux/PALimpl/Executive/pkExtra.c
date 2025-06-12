///////////////////////////////////////////////////////////////////////////////
//
//  Copyright (c) Microsoft Corporation.  All Rights Reserved.
//
//  This file is marked as "sample".
//
///////////////////////////////////////////////////////////////////////////////

///////////////////////////////////////////////////////////////////////////////
//
//  pkExtra.c
//
//  Implementation of the methods and data types for the set of functions that
//  make up a portable Executive.
//
///////////////////////////////////////////////////////////////////////////////

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

//=============================================================================
// I N C L U D E     F I L E S
//=============================================================================
#include <pkPAL.h>

#include <stdarg.h> // valist
#include <stdio.h>
#include <string.h>  //strlen


#include "ABR_legacy.h"

extern DEPRECATED_ABR_LOGGER abrLogger;


void pkAPI DebugPrintVaList( const char *pFmt, va_list ap )
{
    static char debug_buffer[1024];
    int len = 0;
    const char *pos = __FILE__ + strlen(__FILE__);

    while (*pos != '/' && *pos != '\\' && pos != __FILE__) {
        --pos;
    }

    if (*pos == '/' || *pos == '\\') {
        ++pos;
    }

    len += vsnprintf(debug_buffer + len, sizeof(debug_buffer)-len-5, pFmt, ap);

    if (debug_buffer[len-1] != '\n')
    {
        debug_buffer[len] = '\n';
        debug_buffer[len+1] = '\0';
    }

    /* This is where we hook back in to the ABR logging method */
    if(abrLogger != 0)
    {
        abrLogger(pos, __LINE__, DEPRECATED_ABR_LOG_MESSAGE, debug_buffer);
    }

    return;
}

void pkAPI DebugPrint( const char *pFmt, ... )
{
    va_list ap;
    va_start(ap, pFmt);
    DebugPrintVaList (pFmt, ap);
    va_end(ap);
}

int pkAPI DebugPrintWithReturn (const char *pFmt, ...) {
    va_list ap;
    va_start(ap, pFmt);
    DebugPrintVaList (pFmt, ap);
    va_end(ap);
    return 1;
}
