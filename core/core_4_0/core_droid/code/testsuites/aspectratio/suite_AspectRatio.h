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
*  Project Name         :   DROID
*  Task/Module Name     :   AspectRatio
*  File Name            :   suite_AspectRatio.h
*  Author               :   Manjunath B
*  Originated           :   02/09/2010
*
*  Description          :   function prototype and macros defined
*
*
**************************************************************************/

#ifndef SUITE_ASPECT_RATIO_H
#define SUITE_ASPECT_RATIO_H

#define ASPECT_RATIO_TESTCASE_1  20201 /* Test case ID for Test case-1 */
#define ASPECT_RATIO_TESTCASE_2  20202 /* Test case ID for Test case-2 */
#define ASPECT_RATIO_TESTCASE_3  20203 /* Test case ID for Test case-3 */
#define ASPECT_RATIO_TESTCASE_4  20204 /* Test case ID for Test case-4 */
#define ASPECT_RATIO_TESTCASE_5  20205 /* Test case ID for Test case-5 */
#define ASPECT_RATIO_TESTCASE_6  20206 /* Test case ID for Test case-6 */



STATUS TestSuite_AspectRatio(ULONG testcase_id);


STATUS AspectRatio_TestCase_1(ULONG testcase_id);
STATUS AspectRatio_TestCase_2(ULONG testcase_id);
STATUS AspectRatio_TestCase_3(ULONG testcase_id);
STATUS AspectRatio_TestCase_4(ULONG testcase_id);
STATUS AspectRatio_TestCase_5(ULONG testcase_id);
STATUS AspectRatio_TestCase_6(ULONG testcase_id);


#endif /* SUITE_ASPECT_RATIO_H */

