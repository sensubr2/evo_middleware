/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : systemalarm_tests.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Test cases related to ALARM.
*
******************************************************************************/
#include <string.h>
#include <ctype.h>
#include <stdint.h>
#include "stdbool.h"
#include "system_common.h"
#include "Automated.h"
#include "systemtime.h"
#include "systemalarm.h"

void AlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data);
void test_SYSTEMALARM_SetNullParams(void);
void test_SYSTEMALARM_CancelAlarm(void);
SYSTEM_STATUS add_system_alarm_tests(CU_pSuite pSuite_use_cases_system_alarm);
void test_SYSTEMALARM_Init(void);


/*===========================================================================*/
/**
 * \brief AlarmCallback
 *        try printing handle & user data
 *
 */
/*===========================================================================*/
void AlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data)
{
    printf("!!! Alarm callback is called handle 0x%x user_data %d \n",handle,user_data);
}

/*===========================================================================*/
/**
 * \brief Test the function SYSTEMALARM_Init
 *  TEST CMCF_P0014
 */
/*===========================================================================*/
void test_SYSTEMALARM_Init(void)
{
    SYSTEM_STATUS       status;

    status = SYSTEMTIME_Init();
    CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);

    status = SYSTEMALARM_Init();
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);
}

/*===========================================================================*/
/**
 * \brief Test the function SYSTEMALARM_GetVersionString
 *  TEST CMCF_P0016
 */
/*===========================================================================*/
void test_SYSTEMALARM_GetVersionString(void)
{
    SYSTEM_STATUS   status = SYSTEMALARM_STATUS_OK;
    char            pStaticVersionString[100];

    printf("----------------------- test_SYSTEMALARM_GetVersionString -------------------------------\n");

    status = SYSTEMALARM_GetVersionString(NULL);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_INVALID_PARAMS);

    status = SYSTEMALARM_GetVersionString(pStaticVersionString);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);
}


/*===========================================================================*/
/**
 * \brief Test the function SYSTEMALARM_Term
 *  TEST CMCF_P0015
 */
/*===========================================================================*/
void test_SYSTEMALARM_TerminateAndInit(void)
{
    SYSTEM_STATUS status;

    SYSTEMALARM_ALARM_INFO relAlarm;
    SYSTEMALARM_ALARM_HANDLE relHandle;
    unsigned int sleep_stat;

    printf("----------------------- Start test_SYSTEMALARM_TerminateAndInit test -------------------------------\n");

    relAlarm.is_absolute = false;
    relAlarm.alarm_data.rel_info.callback = AlarmCallback;
    relAlarm.alarm_data.rel_info.is_repeating = false;
    relAlarm.alarm_data.rel_info.timeout = 40U;
    relAlarm.alarm_data.rel_info.user_data = 0U;

    status = SYSTEMALARM_Term();
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);

    sleep_stat = sleep(1U);
    CU_ASSERT_EQUAL(sleep_stat,0U);

    status = SYSTEMALARM_Init();
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);

    status = SYSTEMALARM_Set(&relAlarm,&relHandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);

    sleep_stat = sleep(5U);
    CU_ASSERT_EQUAL(sleep_stat,0U);
}

/*===========================================================================*/
/**
 * \brief Test the functions SYSTEMALARM_Set()& SYSTEMALARM_Cancel()
 *  TEST CMCF_N0001,CMCF_N0002,CMCF_N0009
 */
/*===========================================================================*/
void test_SYSTEMALARM_SetNullParams(void)
{
    SYSTEMALARM_ALARM_INFO* alarm_info = NULL;
    SYSTEM_STATUS status;
    SYSTEMALARM_ALARM_HANDLE handle;
    SYSTEMALARM_ALARM_HANDLE *nullhandle = NULL;

    printf("----------------------- Start test_SYSTEMALARM_SetNullParams test -------------------------------\n");

    status = SYSTEMALARM_Set(alarm_info,&handle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_INVALID_PARAMS);

    status = SYSTEMALARM_Set(alarm_info,nullhandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_INVALID_PARAMS);

    status = SYSTEMALARM_Cancel(handle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_INVALID_HANDLE);

}


/*===========================================================================*/
/**
 * \brief Test the functions SYSTEMALARM_Set()& SYSTEMALARM_Cancel()
 *  TEST CMCF_P0003, CMCF_P0004, CMCF_P0005, CMCF_P0006, CMCF_N0007, CMCF_N0008
 */
/*===========================================================================*/
void test_SYSTEMALARM_CancelAlarm(void)
{
    SYSTEM_STATUS status;
    SYSTEMALARM_ALARM_INFO relAlarm;
    SYSTEMALARM_ALARM_INFO relRepeatAlarm;
    SYSTEMALARM_ALARM_INFO absAlarm;
    SYSTEMALARM_ALARM_INFO absAlarmsetPastTime;
    SYSTEMALARM_ALARM_HANDLE relHandle;
    SYSTEMALARM_ALARM_HANDLE relRepeatHandle;
    SYSTEMALARM_ALARM_HANDLE absHandle;
    SYSTEMALARM_ALARM_HANDLE absPastTimeHanlde;
    SYSTEMTIME_TIMEDATE currTime;
    unsigned int sleep_stat;

    printf("----------------------- Start test_SYSTEMALARM_CancelAlarm test -------------------------------\n");

    relAlarm.is_absolute = false;
    relAlarm.alarm_data.rel_info.callback = AlarmCallback;
    relAlarm.alarm_data.rel_info.is_repeating = false;
    relAlarm.alarm_data.rel_info.timeout = 600U;
    relAlarm.alarm_data.rel_info.user_data = 0U;

    relRepeatAlarm.is_absolute = false;
    relRepeatAlarm.alarm_data.rel_info.callback = AlarmCallback;
    relRepeatAlarm.alarm_data.rel_info.is_repeating = true;
    relRepeatAlarm.alarm_data.rel_info.timeout = 2000U;
    relRepeatAlarm.alarm_data.rel_info.user_data = 2345U;

    status = SYSTEMTIME_GetTime(&currTime);
    CU_ASSERT_EQUAL(status,SYSTEMTIME_STATUS_OK);

    absAlarm.is_absolute = true;
    absAlarm.alarm_data.abs_info.callback = AlarmCallback;
    absAlarm.alarm_data.abs_info.user_data = 1U;
    absAlarm.alarm_data.abs_info.timeout = currTime+2;

    absAlarmsetPastTime.is_absolute = true;
    absAlarmsetPastTime.alarm_data.abs_info.callback = AlarmCallback;
    absAlarmsetPastTime.alarm_data.abs_info.user_data = 55U;
    absAlarmsetPastTime.alarm_data.abs_info.timeout = currTime-4;

    status = SYSTEMALARM_Set(&absAlarm,&absHandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);

    status = SYSTEMALARM_Set(&relAlarm,&relHandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);

    status = SYSTEMALARM_Set(&relRepeatAlarm,&relRepeatHandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);

    status = SYSTEMALARM_Set(&absAlarmsetPastTime,&absPastTimeHanlde);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_FAILED);

    sleep_stat = sleep(4U);
    CU_ASSERT_EQUAL(sleep_stat,0U);

    status = SYSTEMALARM_Cancel(absHandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_INVALID_HANDLE);

    status = SYSTEMALARM_Cancel(relHandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_INVALID_HANDLE);

    status = SYSTEMALARM_Cancel(relRepeatHandle);
    CU_ASSERT_EQUAL(status,SYSTEMALARM_STATUS_OK);
}

/* ========================================================================= */
/*                           TEST REGISTRATION                               */

/**
 * @Brief  Add the tests to the System Time Test Suite
 * @if REQPRO
 *     \xmlonly
 *  <TestDescription name="test_SYSTEMALARM_GetVersionString" function="SYSTEMALARM_GetVersionString"/>
 *  <TestDescription name="SYSTEMALARM_Set_Param_check" function="test_SYSTEMALARM_SetNullParams"/>
 *  <TestDescription name="SYSTEMALARM_Cancel_Basictest" function="test_SYSTEMALARM_CancelAlarm"/>
 *     \endxmlonly
 * @endif
 */
/*===========================================================================*/
SYSTEM_STATUS add_system_alarm_tests(CU_pSuite pSuite_use_cases_system_alarm)
{
    SYSTEM_STATUS status = SYSTEMALARM_STATUS_OK;
    CU_pTest cupTest = NULL;

    cupTest = CU_add_test(pSuite_use_cases_system_alarm,
                            "SYSTEMALARM_Init",
                              test_SYSTEMALARM_Init);
    if(cupTest == NULL){
        status = SYSTEMALARM_STATUS_FAILED;
    }

    cupTest = CU_add_test(pSuite_use_cases_system_alarm,"test_SYSTEMALARM_GetVersionString",
                            test_SYSTEMALARM_GetVersionString);
    if(cupTest == NULL){
        status = SYSTEMALARM_STATUS_FAILED;
    }

    cupTest = CU_add_test(pSuite_use_cases_system_alarm,"SYSTEMALARM_Set - wrong params",
                            test_SYSTEMALARM_SetNullParams);
    if(cupTest == NULL){
            printf("ERROR: add_system_alarm_tests() Failed to add test %s \n", test_SYSTEMALARM_SetNullParams);
            status = SYSTEMALARM_STATUS_FAILED;
    }

    cupTest= CU_add_test(pSuite_use_cases_system_alarm,"SYSTEMALARM_Cancel - Basic test",
                        test_SYSTEMALARM_CancelAlarm);
    if(cupTest == NULL){
            printf("ERROR: add_system_alarm_tests() Failed to add test %s \n", test_SYSTEMALARM_CancelAlarm);
            status = SYSTEMALARM_STATUS_FAILED;
    }
    return (status);
}

