
/*
    Copyright (c) NDS Limited 2008

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.

    Description:    This file contains the test code used for SSM Shared Planner test

*************************************************************************/

#ifndef DIAG_RELEASE
#include <stdio.h>
#include <stdarg.h>
#endif
#include "systemutil_common.h"
#include "systemutil_thread.h"
#include "ssm_upnp_test_common.h"


#ifndef DIAG_RELEASE
int SSM_UPNP_TEST_printf(const char* format, ...)
{
    int ret;
    va_list args;

    va_start(args, format);
    ret = vprintf(format, args);

    return ret;
}
#endif

/*  initialise here for clokwork  */
SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
SYSTEMUTIL_THR_Mutex_t g_SSM_UPNP_Client_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
SYSTEMUTIL_THR_Mutex_t f_SSM_UPNP_sysutil_ctx_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER_VALUE;
SYSTEMUTIL_THR_Thread_t f_SSM_UPNP_ClientThread = SYSTEMUTIL_THR_INITIALIZER;
SYSTEMUTIL_THR_Thread_t f_SSM_UPNP_DeviceThread = SYSTEMUTIL_THR_INITIALIZER;

