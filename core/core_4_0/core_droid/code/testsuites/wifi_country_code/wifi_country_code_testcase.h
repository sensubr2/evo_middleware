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
*  Task/Module Name    : WIFI
*  File Name           : wifi_country_code_testcase.h
*  Author              : Goutamh
*  Originated          : 16/11/2011
*
*  Description         : function prototype and macros defined
*
**************************************************************************/

#ifndef _WIFI_TESTCASE_H_
#define _WIFI_TESTCASE_H_

#define WIFI_CC_TESTCASE_001    (WIFI_CC_TESTCASE_ID_BASE + 1)      /* 29301 */
#define WIFI_CC_TESTCASE_002    (WIFI_CC_TESTCASE_ID_BASE + 2)      /* 29302 */
#define WIFI_CC_TESTCASE_003    (WIFI_CC_TESTCASE_ID_BASE + 3)      /* 29303 */
#define WIFI_CC_TESTCASE_004    (WIFI_CC_TESTCASE_ID_BASE + 4)      /* 29304 */
#define WIFI_CC_TESTCASE_005    (WIFI_CC_TESTCASE_ID_BASE + 5)      /* 29305 */

#define WIFI_DOMAIN_LENGTH 4

STATUS WIFI_CC_001_GetWifiDeviceNum(void);
STATUS WIFI_CC_002_SetCountryCode(void);
STATUS WIFI_CC_003_SetCountryCode(void);
STATUS WIFI_CC_004_SetCountryCode(void);
STATUS WIFI_CC_005_GetCountryCode(void);


#endif /* _WIFI_TESTCASE_H_ */

