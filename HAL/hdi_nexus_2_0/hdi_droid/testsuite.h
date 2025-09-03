/************************************************************************
*Copyright (c) 2010    : NDS
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*************************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : hdi_droid
*  File Name           : testsuite.h
*  Author              : abhisgu6
*  Originated          : 22/05/2017
*
*  Description         : function prototype and Macros defined.
*
**************************************************************************/
#ifndef _TEST_SUITE_H_
#define _TEST_SUITE_H_

#include "ucos.h"

/* Test case ID Range for Frontend is 30001 - 30100 */
#define FRONTEND_TESTCASE_ID_START          30001
#define FRONTEND_TESTCASE_ID_END            30100

/* Test case ID Range for AV is 30101 - 30200 */
#define AV_TESTCASE_ID_START          30101
#define AV_TESTCASE_ID_END            30200

/* Test case ID Range for AV is 30101 - 30200 */
#define DEMUX_TESTCASE_ID_START          30201
#define DEMUX_TESTCASE_ID_END            30300

typedef void (*DROID_Callback)(void *ptrCallback);

typedef struct DROID_CallbackParams 
{
    ULONG            event;
    DROID_Callback    callback; /* Function pointer */
    OS_EVENT         *droid_sem;
    int                flag;
    int                ret_value;
    void            *param;
} DROID_CallbackParams;

typedef  DROID_CallbackParams* DROID_CallbackHandle;

STATUS    Droid_Unregister_Function(ULONG event, void (*funcptr)(DROID_CallbackParams *ptrCallback));
DROID_CallbackHandle Droid_Register_Function(ULONG event, void (*funcptr)(DROID_CallbackParams *ptrCallback));

/* Function to trigger the frontend test cases */
STATUS TestSuite_Frontend (ULONG testcase_id);

/* Function to trigger the AV test cases */
STATUS TestSuite_AV (ULONG testcase_id);

/* Function to trigger Demux test cases */
STATUS TestSuite_Demux (ULONG testcase_id);

#endif /* _TEST_SUITE_H_ */
