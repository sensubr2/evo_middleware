/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             
*  Project Name      :   Droid support for native                            
*  File Name           :   Nativeunittest.h                              
*  Author               :  Ashwin N                                        
*  Originated          :                                                    
*                                                                            
*  Description         :                      
******************************************************************************/
#ifndef _nativeunittest_H
#define _nativeunittest_H


#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#define OFFSETVALUE                                ( 9999 )

#define APPENGINE_TESTCASE_START_ID        ( 1 )
#define APPENGINE_TESTCASE_END_ID           ( APPENGINE_TESTCASE_START_ID + OFFSETVALUE )

#define GIM_TESTCASE_START_ID                   ( APPENGINE_TESTCASE_END_ID + 1 )
#define GIM_TESTCASE_END_ID                      ( GIM_TESTCASE_START_ID + OFFSETVALUE )

#define CORE_TEST_CASE_START_ID               ( GIM_TESTCASE_END_ID + 1 )
#define CORE_TEST_CASE_END_ID                  ( CORE_TEST_CASE_START_ID + OFFSETVALUE )

#define SHIM_TEST_CASE_START_ID               ( CORE_TEST_CASE_END_ID + 1 )
#define SHIM_TEST_CASE_END_ID                  ( SHIM_TEST_CASE_START_ID + OFFSETVALUE )

#define DL_TEST_CASE_START_ID               ( SHIM_TEST_CASE_END_ID + 1 )
#define DL_TEST_CASE_END_ID                  ( DL_TEST_CASE_START_ID + OFFSETVALUE )

#define XTV_TEST_CASE_START_ID               ( DL_TEST_CASE_END_ID + 1 )
#define XTV_TEST_CASE_END_ID                  ( XTV_TEST_CASE_START_ID + OFFSETVALUE )


#define DROID_PARAM_MAX_STR_LEN         ( 128 )
#define PARAM_TYPE_INTEGER              ( 1 )
#define PARAM_TYPE_STRING               ( 2 )

/* PARAMETER FOR NATIVE TESTCASES */
typedef union _VALUE{
    char str_value[DROID_PARAM_MAX_STR_LEN];
    ULONG int_value;
}VALUE;

typedef struct _DROID_PARAM{
    char name[DROID_PARAM_MAX_STR_LEN];
    BYTE type;
    VALUE value;
}DROID_PARAM; 

typedef void
    (*NativeTestCaseStatusClBk)(ULONG testcaseID, ULONG testcaseStatus);



/*************************************************************************
    Function:      ENGAPINativeUnitTest_ExecuteTestCase

    Description:  Method executes the testcase with id "testcase_id"

    Returns:       OK   if test case executed successfully

    Parameters:  _in_ ULONG testcase_id
************************************************************************/
STATUS
    ENGAPINativeUnitTest_ExecuteTestCase(_in_ ULONG testcase_id, _in_ DROID_PARAM *param, _in_ UBYTE size);



/*************************************************************************
    Function:      ENGAPINativeUnitTest_StopTestCase

    Description:  Method stops the testcase with id "testcase_id"

    Returns:

    Parameters:  _in_ ULONG testcase_id
************************************************************************/
void
    ENGAPINativeUnitTest_StopTestCase(_in_ ULONG testcase_id);



/******************************************************************************
Function    :   ENGAPINativeUnitTest_TestCaseStatusRegisterHandler

Description :   Registers the test case status function callback

Parameters  :  _in_ NativeTestCaseStatusClBk clbkFunc -callback function for the test case status

Returns     :  NA
******************************************************************************/

void
    ENGAPINativeUnitTest_TestCaseStatusRegisterHandler(_in_ NativeTestCaseStatusClBk clbkFunc);



STATUS DROID_Event_Handler(_in_ ULONG event, _in_ void *payload);
    

#endif /* _nativeunittest_H */


