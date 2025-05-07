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
*  Project Name        : DROID
*  Task/Module Name    : Core_TestSuites
*  File Name           : suite_player.h
*  Author              : Manjunath B
*  Originated          : 03/01/2011
*
*  Description         : function prototype and macros defined
*
*
*
**************************************************************************/

#ifndef _SUITE1_PLAYER_H_
#define _SUITE1_PLAYER_H_


#define PLAYER_TESTCASE_1  20501   /* Test case ID for Test case 1  */
#define PLAYER_TESTCASE_2  20502   /* Test case ID for Test case 2  */
#define PLAYER_TESTCASE_3  20503   /* Test case ID for Test case 3  */
#define PLAYER_TESTCASE_4  20504   /* Test case ID for Test case 4  */
#define PLAYER_TESTCASE_5  20505   /* Test case ID for Test case 5  */
#define PLAYER_TESTCASE_6  20506   /* Test case ID for Test case 6  */
#define PLAYER_TESTCASE_7  20507   /* Test case ID for Test case 7  */
#define PLAYER_TESTCASE_8  20508   /* Test case ID for Test case 8  */
#define PLAYER_TESTCASE_9  20509   /* Test case ID for Test case 9  */
#define PLAYER_TESTCASE_10 20510   /* Test case ID for Test case 10 */
#define PLAYER_TESTCASE_11 20511   /* Test case ID for Test case 11 */
#define PLAYER_TESTCASE_12 20512   /* Test case ID for Test case 12 */
#define PLAYER_TESTCASE_13 20513   /* Test case ID for Test case 13 */
#define PLAYER_TESTCASE_14 20514   /* Test case ID for Test case 14 */


STATUS TestSuite_Player(ULONG testcase_id);



/******************************************************************************/
/*!
*  \brief       :   These functions calls the corresponding Core TestCases which
*                   checks for HTTP Player.
*
*  \param[]     :   testcase_id
*  \return      :   STATUS - OK, NOT_OK
*
******************************************************************************/
STATUS Player_TestCase_1(ULONG testcase_id);
STATUS Player_TestCase_2(ULONG testcase_id);
STATUS Player_TestCase_3(ULONG testcase_id);
STATUS Player_TestCase_4(ULONG testcase_id);
STATUS Player_TestCase_5(ULONG testcase_id);
STATUS Player_TestCase_6(ULONG testcase_id);
STATUS Player_TestCase_7(ULONG testcase_id);
STATUS Player_TestCase_8(ULONG testcase_id);
STATUS Player_TestCase_9(ULONG testcase_id);
STATUS Player_TestCase_10(ULONG testcase_id);
STATUS Player_TestCase_11(ULONG testcase_id);
STATUS Player_TestCase_12(ULONG testcase_id);
STATUS Player_TestCase_13(ULONG testcase_id);
STATUS Player_TestCase_14(ULONG testcase_id);

#endif
