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
*material.
*
***********************************************************************
*
* Project Name     : blaze
* Task/Module Name :
* File Name        : bz_app_error_page.h
* Author           : Arun
* Description      : Custom error page implementation.
*
***********************************************************************/
#ifndef BROWSER_CODE_ERROR_PAGE_BZ_APP_ERROR_PAGE_H_
#define BROWSER_CODE_ERROR_PAGE_BZ_APP_ERROR_PAGE_H_

#include <stdint.h>
#include <string>

namespace blaze {
class WebView;
class URL;
}

class BzAppErrorPage {
 public:
  static void Show(blaze::WebView* view, int bz_error_code,
                   const blaze::URL& failing_url, bool is_http_error = false,
                   int64_t http_error_body_len = 0);

 private:
  BzAppErrorPage() = delete;
  BzAppErrorPage(const BzAppErrorPage&) = delete;
  BzAppErrorPage& operator=(const BzAppErrorPage&) = delete;
};

#endif  // BROWSER_CODE_ERROR_PAGE_BZ_APP_ERROR_PAGE_H_

