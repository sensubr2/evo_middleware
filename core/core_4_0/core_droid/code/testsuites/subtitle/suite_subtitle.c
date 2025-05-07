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
*  File Name           : suite_subtitle.c
*  Author              : Daniel Rex
*  Originated          : 23/06/2010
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
#include "suite_subtitle.h"
  

/******************************************************************************
*
*  Function Name :  TestSuite_Subtitle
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

STATUS TestSuite_Subtitle(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    switch(testcase_id)
    {
        case SUBTITLE_TESTCASE_1:
        {
            /* simple testcase written for testing synchronous testcase */
            status = Subtitle_TestCase_1(testcase_id);
        }
        break;

        case SUBTITLE_TESTCASE_2:
        {
            /* Test for enabling subtitle and testing asynchronous testcase */
            status = Subtitle_TestCase_2(testcase_id);
        }
        break;

		case SUBTITLE_TESTCASE_3:
        {
            /* Test for enabling subtitle and testing asynchronous testcase */
            status = Subtitle_TestCase_3(testcase_id);
        }
        break;

		case SUBTITLE_TESTCASE_4:
        {
            /* Test for enabling subtitle and testing asynchronous testcase */
            status = Subtitle_TestCase_4(testcase_id);
        }
        break;

		case SUBTITLE_TESTCASE_5:
        {
            /* Test for enabling subtitle and testing asynchronous testcase */
            status = Subtitle_TestCase_5(testcase_id);
        }
        break;

		case SUBTITLE_TESTCASE_6:
        {
            /* Test for enabling subtitle and testing asynchronous testcase */
            status = Subtitle_TestCase_6(testcase_id);
        }
        break;

		case SUBTITLE_TESTCASE_7:
        {
            /* Test for enabling subtitle and testing asynchronous testcase */
            status = Subtitle_TestCase_7(testcase_id);
        }
        break;

		case SUBTITLE_TESTCASE_8:
        {
            /* Test for enabling subtitle and testing asynchronous testcase */
            status = Subtitle_TestCase_8(testcase_id);
        }
        break;
		
        default:
        break;
    }
    
    return(status);
}

