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
*  Project Name        : CORE DROID
*  Task/Module Name    : FLM Suite
*  File Name           : suite_flm.h
*  Author              : Babu Gowda
*  Originated          : 20/01/2011
*
*  Description         : FLM function prototype and macros defines
*
*
*
**************************************************************************/

#ifndef _SUITE_FLM_H_
#define _SUITE_FLM_H_

 
#define TEST_FLM_INVALID_FLM_HANDLE     ((FLM_Handle) -1)
#define TEST_FLM_MAX_BUFFER_SIZE        (1024)
#define FLM_0001                        (20601)
#define FLM_0002                        (20602)
#define FLM_0003                        (20603)
#define FLM_0004                        (20604)
#define FLM_0005                        (20605)
#define FLM_0006                        (20606)
#define FLM_0007                        (20607)
#define FLM_0008                        (20608)
#define FLM_0009                        (20609)
#define FLM_0010                        (20610)
#define FLM_0011                        (20611)
#define FLM_0012                        (20612)
#define FLM_0013                        (20613)
#define FLM_0014                        (20614)
#define FLM_0015                        (20615)

/* TestSuite module which will be invoked first */
STATUS TestSuite_flm(ULONG testcase_id);

/* Test to check for FLM_Open with valid parameters */
STATUS FLM_0001_OpenWithValidParam(ULONG testcase_id);

/* Test to check for FLM_setopts with valid parameters */
STATUS FLM_0002_SetOptWithValidParam(ULONG testcase_id);

/* Test to check FLM_SetOpt option value list with different options */
STATUS FLM_0003_SetOptWithValueListOpts(ULONG testcase_id);

/* Test to check FLM_Open for mulitple sessions */
STATUS FLM_0004_OpenMultipleSessions(ULONG testcase_id);

/* Test to check FLM_Open and close in Loop */
STATUS FLM_0005_OpenCloseInLoop(ULONG testcase_id);

/* Test to check FLM_ReadData with valid parameters */
STATUS FLM_0006_ReadData(ULONG testcase_id);

/* Test to check FLM_Open with FLM_CallbackObject as NULL */
STATUS FLM_0007_OpenWithCBobjNull(ULONG testcase_id);

/* Test to check FLM_Open with NULL callback  */
STATUS FLM_0008_OpenWithNullCB(ULONG testcase_id);

/* Test to check FLM_GetInfo with optionlist as NULL  */
STATUS FLM_0009_GetInfoWithOptListNull(ULONG testcase_id);

/* Test to check FLM_SetOpt value parameter with NULL value  */
STATUS FLM_0010_SetOptWithValueNull(ULONG testcase_id);

/* Test to check FLM_SetOpt option value list with NULL ptr  */
STATUS FLM_0011_SetOptWithNullPtr(ULONG testcase_id);

/* Test to check FLM_Close with NULL callback  */
STATUS FLM_0012_CloseWithNullCB(ULONG testcase_id);

/* Test to check FLM_ReadData with NULL buffer */
STATUS FLM_0013_ReadDataWithNullBuf(ULONG testcase_id);

/* Test to check FLM_ReadData with HTTP content range */
STATUS FLM_0014_ReadDataRange(ULONG testcase_id);

/* Test to check FLM_ReadData with HTTP content range and content length*/
STATUS FLM_0015_ReadDataRangeContentLength(ULONG testcase_id);


#endif
