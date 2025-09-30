/*
Copyright (c) NDS Limited 2005
 
P R O P R I E T A R Y & C O N F I D E N T I A L
 
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <pthread.h>
#include <unistd.h>
#include "mock_UPNP.h"
#include "Automated.h"

/******************************************************************************
 * Details for UpnpInitLog
 *****************************************************************************/
static FUNC_TYPE_UpnpInitLog f_UpnpInitLog = NULL;
void Register_Mock_UpnpInitLog(FUNC_TYPE_UpnpInitLog fn_ptr)
{
    f_UpnpInitLog = fn_ptr;
}

int UpnpInitLog(void)
{
    if (NULL == f_UpnpInitLog)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpInitLog)!");
        return(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpInitLog();
    }
}

/******************************************************************************
 * Details for UpnpSetLogLevel
 *****************************************************************************/
static FUNC_TYPE_UpnpSetLogLevel f_UpnpSetLogLevel = NULL;
void Register_Mock_UpnpSetLogLevel(FUNC_TYPE_UpnpSetLogLevel fn_ptr)
{
    f_UpnpSetLogLevel = fn_ptr;
}

void UpnpSetLogLevel(Upnp_LogLevel ll)
{
    if (NULL == f_UpnpSetLogLevel)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSetLogLevel)!");
    }
    else
    {
        f_UpnpSetLogLevel(ll);
    }
}

/******************************************************************************
 * Details for UpnpCloseLog
 *****************************************************************************/
static FUNC_TYPE_UpnpCloseLog f_UpnpCloseLog = NULL;
void Register_Mock_UpnpCloseLog(FUNC_TYPE_UpnpCloseLog fn_ptr)
{
    f_UpnpCloseLog = fn_ptr;
}

void UpnpCloseLog(void)
{
    if (NULL == f_UpnpCloseLog)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpCloseLog)!");
    }
    else
    {
        f_UpnpCloseLog();
    }
}

/******************************************************************************
 * Details for UpnpSetLogFileNames
 *****************************************************************************/
static FUNC_TYPE_UpnpSetLogFileNames f_UpnpSetLogFileNames = NULL;
void Register_Mock_UpnpSetLogFileNames(FUNC_TYPE_UpnpSetLogFileNames fn_ptr)
{
    f_UpnpSetLogFileNames = fn_ptr;
}

void UpnpSetLogFileNames(const char *ErrFileName,
                         const char *InfoFileName)
{
    if (NULL == f_UpnpSetLogFileNames)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpSetLogFileNames)!");
    }
    else
    {
        f_UpnpSetLogFileNames(ErrFileName,
                              InfoFileName);
    }
}

/******************************************************************************
 * Details for UpnpGetDebugFile
 *****************************************************************************/
static FUNC_TYPE_UpnpGetDebugFile f_UpnpGetDebugFile = NULL;
void Register_Mock_UpnpGetDebugFile(FUNC_TYPE_UpnpGetDebugFile fn_ptr)
{
    f_UpnpGetDebugFile = fn_ptr;
}

FILE * UpnpGetDebugFile(Upnp_LogLevel level,
                        Dbg_Module module)
{
    if (NULL == f_UpnpGetDebugFile)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpGetDebugFile)!");
        return(FILE *)(0xFFFFFFFF);
    }
    else
    {
        return f_UpnpGetDebugFile(level,
                                  module);
    }
}

/******************************************************************************
 * Details for UpnpPrintf
 *****************************************************************************/
static FUNC_TYPE_UpnpPrintf f_UpnpPrintf = NULL;
void Register_Mock_UpnpPrintf(FUNC_TYPE_UpnpPrintf fn_ptr)
{
    f_UpnpPrintf = fn_ptr;
}

void UpnpPrintf(Upnp_LogLevel DLevel,
                Dbg_Module Module,
                const char *DbgFileName,
                int DbgLineNo,
                const char *FmtStr,
                ...)
{
    va_list ap;
    va_start(ap, FmtStr);

    if (NULL == f_UpnpPrintf)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpPrintf)!");
    }
    else
    {
        f_UpnpPrintf(DLevel,
                     Module,
                     DbgFileName,
                     DbgLineNo,
                     FmtStr,
                     ap);
    }
    va_end(ap);
}

/******************************************************************************
 * Details for UpnpDisplayBanner
 *****************************************************************************/
static FUNC_TYPE_UpnpDisplayBanner f_UpnpDisplayBanner = NULL;
void Register_Mock_UpnpDisplayBanner(FUNC_TYPE_UpnpDisplayBanner fn_ptr)
{
    f_UpnpDisplayBanner = fn_ptr;
}

void UpnpDisplayBanner(FILE *fd,
                       const char **lines,
                       size_t size,
                       int starlength)
{
    if (NULL == f_UpnpDisplayBanner)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpDisplayBanner)!");
    }
    else
    {
        f_UpnpDisplayBanner(fd,
                            lines,
                            size,
                            starlength);
    }
}

/******************************************************************************
 * Details for UpnpDisplayFileAndLine
 *****************************************************************************/
static FUNC_TYPE_UpnpDisplayFileAndLine f_UpnpDisplayFileAndLine = NULL;
void Register_Mock_UpnpDisplayFileAndLine(FUNC_TYPE_UpnpDisplayFileAndLine fn_ptr)
{
    f_UpnpDisplayFileAndLine = fn_ptr;
}

void UpnpDisplayFileAndLine(FILE *fd,
                            const char *DbgFileName,
                            int DbgLineNo)
{
    if (NULL == f_UpnpDisplayFileAndLine)
    {
        CU_FAIL("Using an uninitialised mock function (UpnpDisplayFileAndLine)!");
    }
    else
    {
        f_UpnpDisplayFileAndLine(fd,
                                 DbgFileName,
                                 DbgLineNo);
    }
}

/******************************************************************************
 * Common
 *****************************************************************************/
void UnRegister_Mocks_upnpdebug(void)
{
    f_UpnpInitLog = NULL;
    f_UpnpSetLogLevel = NULL;
    f_UpnpCloseLog = NULL;
    f_UpnpSetLogFileNames = NULL;
    f_UpnpGetDebugFile = NULL;
    f_UpnpPrintf = NULL;
    f_UpnpDisplayBanner = NULL;
    f_UpnpDisplayFileAndLine = NULL;
}

