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
*  Project Name         : DROID
*  Task/Module Name     : Parameter Bag
*  File Name            : suite_parambag.c
*  Author               : Manjunath B
*  Originated           : 25/01/2011
*
*  Description          : Gets the testcase id and calls the corresponding testcase.
*
******************************************************************************/

/*ANSI Includes*/
#include <stdio.h>

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "coredbg.h"
#include "suite_parambag.h"


/******************************************************************************
*
*  Function Name    : TestSuite_ParamBag
*
*  Description      : This function gets the testcase id and calls the
*                     corresponding testcase of parameter bag.
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : status - OK / NOT_OK.
*
******************************************************************************/
STATUS TestSuite_ParamBag(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    switch(testcase_id)
    {

        case PARAMBAG_TESTCASE_1:
                                    status = PARAMBAG_TestCase_1(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_2:
                                    status = PARAMBAG_TestCase_2(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_3:
                                    status = PARAMBAG_TestCase_3(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_4:
                                    status = PARAMBAG_TestCase_4(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_5:
                                    status = PARAMBAG_TestCase_5(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_6:
                                    status = PARAMBAG_TestCase_6(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_7:
                                    status = PARAMBAG_TestCase_7(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_8:
                                    status = PARAMBAG_TestCase_8(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_9:
                                    status = PARAMBAG_TestCase_9(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_10:
                                    status = PARAMBAG_TestCase_10(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_11:
                                    status = PARAMBAG_TestCase_11(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_12:
                                    status = PARAMBAG_TestCase_12(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_13:
                                    status = PARAMBAG_TestCase_13(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_14:
                                    status = PARAMBAG_TestCase_14(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_15:
                                    status = PARAMBAG_TestCase_15(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_16:
                                    status = PARAMBAG_TestCase_16(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_17:
                                    status = PARAMBAG_TestCase_17(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_18:
                                    status = PARAMBAG_TestCase_18(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_19:
                                    status = PARAMBAG_TestCase_19(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_20:
                                    status = PARAMBAG_TestCase_20(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_21:
                                    status = PARAMBAG_TestCase_21(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_22:
                                    status = PARAMBAG_TestCase_22(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_23:
                                    status = PARAMBAG_TestCase_23(testcase_id);
                                    break;
        case PARAMBAG_TESTCASE_24:
                                    status = PARAMBAG_TestCase_24(testcase_id);
                                    break;
        default:
                break;
    }

    return(status);
}

