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
*  Project Name           : NDS Core Droid
*  Task/Module Name   : FFS
*  File Name                 : Suite_ffs.h
*  Author                     : Manjunath B
*  Originated                : 02/08/2010
*
*  Description              : function prototype
*                           
*                          
*
**************************************************************************/

#ifndef _SUITE1_FFS_H_
#define _SUITE1_FFS_H_

#define FFS_TESTCASE_1  20101 /* Test case ID for Test case 1 */
#define FFS_TESTCASE_2  20102 /* Test case ID for Test case 2 */
#define FFS_TESTCASE_3  20103 /* Test case ID for Test case 3 */ 
#define FFS_TESTCASE_4  20104 /* Test case ID for Test case 4 */
#define FFS_TESTCASE_5  20105 /* Test case ID for Test case 5 */
#define FFS_TESTCASE_6  20106 /* Test case ID for Test case 6 */
#define FFS_TESTCASE_7  20107 /* Test case ID for Test case 7 */
#define FFS_TESTCASE_8  20108 /* Test case ID for Test case 8 */
#define FFS_TESTCASE_9  20109 /* Test case ID for Test case 9 */
#define FFS_TESTCASE_10 20110 /* Test case ID for Test case 10 */
#define FFS_TESTCASE_11 20111 /* Test case ID for Test case 11*/
#define FFS_TESTCASE_12 20112 /* Test case ID for Test case 12 */
#define FFS_TESTCASE_13 20113 /* Test case ID for Test case 13*/
#define FFS_TESTCASE_14 20114 /* Test case ID for Test case 13*/
#define FFS_TESTCASE_15 20115 /* Test case ID for Test case 15*/
#define FFS_TESTCASE_16 20116 /* Test case ID for Test case 16 */
#define FFS_TESTCASE_17 20117 /* Test case ID for Test case 17 */
#define FFS_TESTCASE_18 20118 /* Test case ID for Test case 18 */
#define FFS_TESTCASE_19 20119 /* Test case ID for Test case 19 */
#define FFS_TESTCASE_20 20120 /* Test case ID for Test case 20 */
#define FFS_TESTCASE_21 20121 /* Test case ID for Test case 21 */
#define FFS_TESTCASE_22 20122 /* Test case ID for Test case 22 */
#define FFS_TESTCASE_23 20123 /* Test case ID for Test case 23 */
#define FFS_TESTCASE_24 20124 /* Test case ID for Test case 24 */
#define FFS_TESTCASE_25 20125 /* Test case ID for Test case 25 */
#define FFS_TESTCASE_26 20126 /* Test case ID for Test case 26 */
#define FFS_TESTCASE_27 20127 /* Test case ID for Test case 27 */



/* Flash File System Testcases */
STATUS TestSuite_FFS(ULONG testcase_id);




/****************************************************************************
*
*  Function Name : FFS_TestCase_1
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which creats a file in Read & Write mode.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_1(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_2
*
*****************************************************************************/
/*
*  \brief       This function calls the Test Case to check which creates a file in write mode.
*
*  \param[]   testcase_id
*  \return      STATUS
*                              OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_2(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_3
*
******************************************************************************/
/*
*  \brief       This function calls Test Case to check which creates a file in Read mode.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_3(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_4
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which Read and Write the data 
*                 using Read and Write mode.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_4(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_5
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which File read and write using write mode.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_5(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_6
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which read the File using Read mode.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_6(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_7
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which Opens the non existent file.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_7(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_8
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which Creats a file with size 256MB.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_8(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_9
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which creats a file where already exists. 
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_9(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_10
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which creats 21 files.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_10(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_11
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which opens the file multiple times.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_11(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_12
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which creats a file with file name as NULL
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_12(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_13
*
******************************************************************************/
/*!
*  \brief       This function calls the Test Case which reads the file before writing.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_13(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_14
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which write the file using read mode.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_14(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_15
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which write the file where offset value 
*                 greater than the write length.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_15(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_16
*
******************************************************************************/
/*!
*  \brief       This function calls the Test Case which write to the file where doesnot exists.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_16(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_17
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which write the file where offset value
*                 within the length. 
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_17(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_18
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which reads from the file which doesnot exists
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_18(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_19
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which delete the non existent file.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_19(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_20
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which delete the file
*                 with file name as NULL.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_20(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_21
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which deletes the file which is closed.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_21(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_22
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which get the File information
*                 for the non existent file. 
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_22(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_23
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which get the File information
*                 with file name as NULL. 
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_23(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_24
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which gets the file size.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_24(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_25
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which gets the file size for non existent file.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_25(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : FFS_TestCase_26
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case which closes the file which doesnot exists.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_26(ULONG testcase_id);



/****************************************************************************
*
*  Function Name : Subtitle_TestCase_27
*
******************************************************************************/
/*
*  \brief       This function calls the Test Case where filename more than 255 characters.
*
*  \param[]   testcase_id
*  \return      STATUS
*                             OK, NOT_OK
* 
******************************************************************************/
STATUS FFS_TestCase_27(ULONG testcase_id);



#endif /* _SUITE1_FFS_H_ */

