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
*  Project Name          : NDS Core Droid
*  Task/Module Name : FFS
*  File Name               : suite_ffs.c
*  Author                   : Manjunath B
*  Originated              : 02/08/2010
*
*  Description             : Gets the test case id and calls the corresponding  
*                                   testcase.                     
*
******************************************************************************/

/* General includes */
#include "type.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"

/* Intramodule includes */
#include "suite_ffs.h"
  

/******************************************************************************
*
*  Function Name    : TestSuite_FFS
*
*  Description         : This function gets the testcase id and calls the   
*                             corresponding testcase.
*
*  Parameters        : [IN] ULONG testcase_id, gives test case id.
*
*  Changes            : None.
*
*  Returns              : status - OK / NOT_OK.
*
******************************************************************************/

STATUS TestSuite_FFS(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    switch(testcase_id)
    {
        case FFS_TESTCASE_1:
        {
            /*  Test to check File creation in O_RDWR mode*/
            status = FFS_TestCase_1(testcase_id);
        }
        break;
        
        case FFS_TESTCASE_2:
        {   
            /*  Test to check File creation in O_WRONLY mode*/
            status = FFS_TestCase_2(testcase_id);
        }
        break;

        case FFS_TESTCASE_3:
        {
            /*Test to check File creation in O_RDONLY mode*/
            status = FFS_TestCase_3(testcase_id);
        }
        break;

        case FFS_TESTCASE_4:
        {
            /* Test to check File read & write using O_RDWR mode*/
            status = FFS_TestCase_4(testcase_id);
        }
        break;

        case FFS_TESTCASE_5:
        {
            /* Test to check File Read and Write using O_WRONLY mode*/
            status = FFS_TestCase_5(testcase_id);
        }
        break;

        
        case FFS_TESTCASE_6:
        {
            /* Test to check File Read using O_RdONLY mode*/
            status = FFS_TestCase_6(testcase_id);
        }
        break;

        case FFS_TESTCASE_7:
        {
            /*  Test to check File Open to the Non existent file*/
            status = FFS_TestCase_7(testcase_id);
        }
        break;
        
        case FFS_TESTCASE_8:
        {
            /*Test to check File creation with size 256MB*/
            status = FFS_TestCase_8(testcase_id);
        }
        break;

        case FFS_TESTCASE_9:
        {
            /*Test to check to Create a file which already exists*/
            status = FFS_TestCase_9(testcase_id);
        }
        break;

        case FFS_TESTCASE_10:
        {
            /*Test to check creating more than 20 files*/
            status = FFS_TestCase_10(testcase_id);
        }
        break;

        case FFS_TESTCASE_11:
        {
            /* Test to check File Open which is already opened*/
            status = FFS_TestCase_11(testcase_id);
        }
        break;

        case FFS_TESTCASE_12:
        {
            /*Test to check Create a file with File Name as NULL*/
            status = FFS_TestCase_12(testcase_id);
        }
        break;

        case FFS_TESTCASE_13:
        {
            /*Test to check Read before writing*/
            status = FFS_TestCase_13(testcase_id);
        }
        break;

        case FFS_TESTCASE_14:
        {
            /*Test to check File write using RDONLY Mode*/
            status = FFS_TestCase_14(testcase_id);
        }
        break;
        
        case FFS_TESTCASE_15:
        {
            /*Test to check File write with offset value greater than length*/
            status = FFS_TestCase_15(testcase_id);
        }
        break;

        case FFS_TESTCASE_16:
        {
            /* Test to check File write with offset value greater than length*/
            status = FFS_TestCase_16(testcase_id);
        }
        break;

        case FFS_TESTCASE_17:
        {
            /* Test to check File write with offset value within the length*/
            status = FFS_TestCase_17(testcase_id);
        }
        break;

        case FFS_TESTCASE_18:
        {
            /*  Test to check File read which doesn't exists*/
            status = FFS_TestCase_18(testcase_id);
        }
        break;

        case FFS_TESTCASE_19:
        {
            /* Test to check Deleting the non existent file*/
            status = FFS_TestCase_19(testcase_id);
        }
        break;

        case FFS_TESTCASE_20:
        {
            /*Test to check Delete a file with File Name as NULL*/
            status = FFS_TestCase_20(testcase_id);
        }
        break;

        case FFS_TESTCASE_21:
        {
            /*Test to check Deleting the file which has closed*/
            status = FFS_TestCase_21(testcase_id);
        }
        break;

        case FFS_TESTCASE_22:
        {
            /* Test to check File Information for Non existing file*/
            status = FFS_TestCase_22(testcase_id);
        }
        break;

        case FFS_TESTCASE_23:
        {
            /* Test to check File information with file name as NULL*/
            status = FFS_TestCase_23(testcase_id);
        }
        break;
        
        case FFS_TESTCASE_24:
        {
            /*Test to check File Size of the file*/
            status = FFS_TestCase_24(testcase_id);
        }
        break;

        case FFS_TESTCASE_25:
        {
            /* Test to check the File Size for Non existing file*/
            status = FFS_TestCase_25(testcase_id);
        }
        break;

        case FFS_TESTCASE_26:
        {
            /* Test to check File Close - After delete.*/
            status = FFS_TestCase_26(testcase_id);
        }
        break;

        case FFS_TESTCASE_27:
        {
            /*Test to check Create a file with File Name exceeds 255 characters*/
            status = FFS_TestCase_27(testcase_id);
        }
        break;

        default:
        break;
    }
    
    return(status);
}

