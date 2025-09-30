/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2015
*
* P R O P R I E T A R Y  &  C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with any other
* associated intellectual property rights are vested in Cisco Systems and may
* not be used except in accordance with the terms of the license that you have
* entered into with Cisco Systems Inc.. Use of this material without an express
* license from Cisco Systems Inc. shall be an infringement of copyright and any
* other intellectual property rights that may be incorporated with this
* material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_app_selenium_helper.h
* Author           : Suraj N
* Description      : Provides Selenium Interface for Robustness Testing.
*
***********************************************************************/
#ifndef BROWSER_CODE_BZ_APP_SELENIUM_HELPER_H_
#define BROWSER_CODE_BZ_APP_SELENIUM_HELPER_H_

class BzAppSeleniumHelper {
 public:
  static void StartServer();

  static const int kMaxCookies;
  static const int kMaxCookiesPerDomain;
};

#endif  //  BROWSER_CODE_BZ_APP_SELENIUM_HELPER_H_
