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
*  Project Name        : Core-DROID
*  Task/Module Name    : dynamic_lite_ngbh testcases
*  File Name           : dynamic_lite_ngbh_testcase.h
*  Author              : Reyna
*  Originated          : 21/05/2013
*
*  Description         : function prototype and macros defined
*
*
**************************************************************************/
#ifndef _DYNAMIC_LITE_NGBH_TESTCASE_H_
#define _DYNAMIC_LITE_NGBH_TESTCASE_H_

#define RPN_CONVERSION_TESTCASE_ID_BASE        	(DYNAMIC_LITE_NGBH_TESTCASE_ID_BASE + 1)
#define RPN_CONVERSION_TESTCASE_ID_END          	(RPN_CONVERSION_TESTCASE_ID_BASE + 7)

#define JSON_CONVERSION_TESTCASE_ID_BASE        	(RPN_CONVERSION_TESTCASE_ID_END + 1)
#define JSON_CONVERSION_TESTCASE_ID_END          	(JSON_CONVERSION_TESTCASE_ID_BASE + 0)

#define SPLASH_SCREEN_TESTCASE_ID_BASE        	(JSON_CONVERSION_TESTCASE_ID_END + 1)
#define SPLASH_SCREEN_TESTCASE_ID_END          	(SPLASH_SCREEN_TESTCASE_ID_BASE + 0)


STATUS TEST_DL_RpnConversionCases(USHORT index);
STATUS TEST_DL_JsonConversionCases(USHORT index);
STATUS TEST_DL_SplashScreenCases(USHORT index);

#endif /* _DYNAMIC_LITE_NGBH_TESTCASE_H_ */
