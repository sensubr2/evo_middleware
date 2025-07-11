/*****************************************************************************
*  Copyright (c) 2025  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Droid native test to link with qt plugin test IPC API
*  Task/Module Name       :
*  File Name              : droidqtest.c
*  Author                 :
*  Originated             :
*  Description            : IPC Implementation details for droid Qtest framework
*
********************************************************************************/

/* ANSI includes */
#include <stdio.h>
#include <stdbool.h>
#include "type.h"
#include "device.h"
#include "hditype.h"
#include "xtvtypes.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "ucos.h"

#include "applog.h"
/* Intramodule includes */
#include "droidqtest.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define DROIDQTEST_RESULT_RESPONSE_TIMEOUT              (7 * 100)

static DROIDQTEST_CALLBACK_FUNC f_notify_start_test_handler = NULL;
static OS_EVENT *f_result_sync_sem = NULL;
static STATUS f_test_result = ERROR;

void ENGAPIDroidQTestInit(void)
{
    if (NULL == f_result_sync_sem)
    {
        f_result_sync_sem = OSSemCreate(0);
        if (NULL != f_result_sync_sem)
        {
            EPGE_DBG(("ENGAPIDroidQTestInit() OSSemCreate() Sucess"));
        }
        else
        {
            EPGE_DBG(("ENGAPIDroidQTestInit() OSSemCreate() Failed"));
        }
    }
}


STATUS ENGAPIDroidQTestRegisterTestHandler(_in_ DROIDQTEST_CALLBACK_FUNC clbkFunc)
{
    STATUS status = ERROR;
    EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler : ENTRY"));
    if ( NULL == f_notify_start_test_handler )
    {
        f_notify_start_test_handler = clbkFunc;
        status = OK;
    }
    EPGE_DBG(("ENGAPIDroidQTestRegisterTestHandler : EXIT"));

    return status;
}

STATUS ENGAPIDroidQTestDeRegisterTestHandler(void)
{
    STATUS status = OK;

    EPGE_DBG(("ENGAPIDroidQTestDeRegisterTestHandler : ENTER"));
    if ( NULL != f_notify_start_test_handler )
    {
        f_notify_start_test_handler = NULL;
    }
    else
    {
        EPGE_DBG((" ENGAPIDroidQTestDeRegisterTestHandler() Reset Function pointer handler is NULL "));
    }

    EPGE_DBG(("ENGAPIDroidQTestDeRegisterTestHandler : EXIT"));

    return status;
}

STATUS DroidQTestNotifyStartTest(void)
{
    STATUS status = ERROR;
    UBYTE sem_err = OS_NO_ERR;

    EPGE_DBG(("DroidQTestNotifyStartTest : ENTER"));

    if (NULL != f_notify_start_test_handler)
    {
        EPGE_DBG(("DroidQTestNotifyStartTest invoke callback f_notify_start_test_handler"));
        f_test_result = ERROR;
        f_notify_start_test_handler();
        if (NULL != f_result_sync_sem)
        {
            OSSemPend(f_result_sync_sem, DROIDQTEST_RESULT_RESPONSE_TIMEOUT, &sem_err);
            if (OS_NO_ERR == sem_err)
            {
                EPGE_DBG(("DroidQTestNotifyStartTest() OSSemPend() Success with f_test_result:%d ", f_test_result));
                if (f_test_result == OK)
                {
                    status = OK;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DroidQTestNotifyStartTest(): OSSemPend() Failed"));
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DroidQTestNotifyStartTest(): semaphore not created"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DroidQTestNotifyStartTest(): f_notify_start_test_handler not registered"));
    }

    EPGE_DBG(("DroidQTestNotifyStartTest : EXIT with status:%d", status));
    return status;
}

STATUS ENGAPIDroidQTestSetTestResult(_in_ UBYTE test_result)
{
    STATUS status = ERROR;

    EPGE_DBG(("ENGAPIDroidQTestSetTestResult received test_result:%d\n",test_result));

    f_test_result = test_result;
    if (NULL != f_result_sync_sem)
    {
        if(OS_NO_ERR == OSSemPost(f_result_sync_sem))
        {
            EPGE_DBG(("ENGAPIDroidQTestSetTestResult OSSemPost() Sucess "));
            status = OK;
        }
        else
        {
            EPGE_DBG(("ENGAPIDroidQTestSetTestResult OSSemPost() Failed "));
        }
    }
    EPGE_DBG(("ENGAPIDroidQTestSetTestResult: EXIT "));
    return status;

}

