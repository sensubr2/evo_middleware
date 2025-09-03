/****************************Copyright (c) 2010  : NDS********************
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
*  Project Name      :   DROID
*  Task/Module Name  :   Frontend
*  File Name         :   frontend_TestCase.c
*  Author            :   abhisgu6
*  Originated        :   18/05/2017
*
*  Description       :   function prototype and macros defined
*
*
**************************************************************************/

#ifndef SUITE_FRONTEND_H
#define SUITE_FRONTEND_H

#include "ucos.h"

#define FRONTEND_TESTCASE_1   30001  /* Test case ID for Test case-1 */
#define FRONTEND_TESTCASE_2   30002  /* Test case ID for Test case-2 */
#define FRONTEND_TESTCASE_3   30003  /* Test case ID for Test case-3 */
#define FRONTEND_TESTCASE_4   30004  /* Test case ID for Test case-4 */
#define FRONTEND_TESTCASE_5   30005  /* Test case ID for Test case-5 */
#define FRONTEND_TESTCASE_6   30006  /* Test case ID for Test case-6 */
#define FRONTEND_TESTCASE_7   30007  /* Test case ID for Test case-7 */
#define FRONTEND_TESTCASE_8   30008  /* Test case ID for Test case-8 */
#define FRONTEND_TESTCASE_9   30009  /* Test case ID for Test case-9 */
#define FRONTEND_TESTCASE_10  30010  /* Test case ID for Test case-10 */
#define FRONTEND_TESTCASE_11  30011  /* Test case ID for Test case-11 */
#define FRONTEND_TESTCASE_12  30012  /* Test case ID for Test case-12 */
#define FRONTEND_TESTCASE_13  30013  /* Test case ID for Test case-13 */

typedef enum
{
   SELECT_LNB_A,
   SELECT_LNB_B,
   SELECT_LNB_C,
   SELECT_LNB_D,
   SELECT_LNB_NONE
} SELECT_LNB_AB;

BOOLEAN DroidEventsTask(void);

STATUS TestSuite_Frontend(ULONG testcase_id);
STATUS Frontend_TestCase_1(ULONG testcase_id);
STATUS Frontend_TestCase_2(ULONG testcase_id);
STATUS Frontend_TestCase_3(ULONG testcase_id);
STATUS Frontend_TestCase_4(ULONG testcase_id);
STATUS Frontend_TestCase_5(ULONG testcase_id);
STATUS Frontend_TestCase_6(ULONG testcase_id);
STATUS Frontend_TestCase_7(ULONG testcase_id);
STATUS Frontend_TestCase_8(ULONG testcase_id);
STATUS Frontend_TestCase_9(ULONG testcase_id);
STATUS Frontend_TestCase_10(ULONG testcase_id);
STATUS Frontend_TestCase_11(ULONG testcase_id);
STATUS Frontend_TestCase_12(ULONG testcase_id);
STATUS Frontend_TestCase_13(ULONG testcase_id);

#endif /* SUITE_FRONTEND_H */

