/****************************Copyright (c) 2010  : NDS*************************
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
*******************************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : Core_Testsuites
*  File Name           : suite_player.c
*  Author              : Manjunath B
*  Originated          : 03/01/2011
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase.
*
******************************************************************************/

/* General includes */
#include "type.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"

/* Intramodule includes */
#include "suite_player.h"


/******************************************************************************
*
*  Function Name :  TestSuite_Player
*
*  Description   :  This function gets the testcase id and calls the
*                   corresponding testcase.
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/

STATUS TestSuite_Player(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    switch(testcase_id)
    {
        case PLAYER_TESTCASE_1:
                                /* Test to check http playback */
                                status = Player_TestCase_1(testcase_id);
                                break;
        case PLAYER_TESTCASE_2:
                                /* Test to create player with invalid parameters */
                                status = Player_TestCase_2(testcase_id);
                                break;
        case PLAYER_TESTCASE_3:
                                /* Test to Destroy player with invalid parameters */
                                status = Player_TestCase_3(testcase_id);
                                break;
        case PLAYER_TESTCASE_4:
                                /* Test to create player session with invalid parameters */
                                status = Player_TestCase_4(testcase_id);
                                break;
        case PLAYER_TESTCASE_5:
                                /* Test to destroy player session which already destroyed */
                                status = Player_TestCase_5(testcase_id);
                                break;
        case PLAYER_TESTCASE_6:
                                /* Test to destroy player session in the destroyed player */
                                status = Player_TestCase_6(testcase_id);
                                break;
        case PLAYER_TESTCASE_7:
                                /* Test to Start Player Session with invalid session_handle */
                                status = Player_TestCase_7(testcase_id);
                                break;
        case PLAYER_TESTCASE_8:
                                /* Test to Start Player Session in the destroyed player */
                                status = Player_TestCase_8(testcase_id);
                                break;
        case PLAYER_TESTCASE_9:
                                /* Test to check the start play with NULL parameter */
                                status = Player_TestCase_9(testcase_id);
                                break;
        case PLAYER_TESTCASE_10:
                                /* Test to start the play in the destroyed session */
                                status = Player_TestCase_10(testcase_id);
                                break;
        case PLAYER_TESTCASE_11:
                                /* Test to check Stop the play multiple times */
                                status = Player_TestCase_11(testcase_id);
                                break;
        case PLAYER_TESTCASE_12:
                                /* Test to create the player multiple times */
                                status = Player_TestCase_12(testcase_id);
                                break;
        case PLAYER_TESTCASE_13:
                                /* Test to create the player session multiple times */
                                status = Player_TestCase_13(testcase_id);
                                break;
        case PLAYER_TESTCASE_14:
                                /* Test to create the Multiple play */
                                status = Player_TestCase_14(testcase_id);
                                break;

        default:
        break;
    }

    return(status);
}

