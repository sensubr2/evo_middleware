/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2014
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
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_jspa_content.h
* Author           : santosh
* Description      : provides jspa handling
*
***********************************************************************/
#ifndef BROWSER_CODE_JSPA_BZ_APP_JSPA_INJECTION_H_
#define BROWSER_CODE_JSPA_BZ_APP_JSPA_INJECTION_H_

#include "blaze/public/api/webview.h"

class BzAppJSPAInjection {
 public:
  static void AddUserScript(int app_id, int app_type,
                            blaze::WebView::Params* params);
};

#endif  // BROWSER_CODE_JSPA_BZ_APP_JSPA_INJECTION_H_
