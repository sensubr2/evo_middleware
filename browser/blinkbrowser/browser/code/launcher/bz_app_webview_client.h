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
* File Name        : bz_app_webview_client.h
* Author           : Prashant
* Description      : Gets Notifications from WebView.
*
***********************************************************************/
#ifndef BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_CLIENT_H_
#define BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_CLIENT_H_

#include "blaze/public/api/event_constants.h"
#include "blaze/public/api/keyboard_codes.h"
#include "blaze/public/api/webview_client.h"
#include "blaze/services/api/virtual_keyboard.h"

class BzAppWebViewClient : public blaze::WebViewClient {
 public:
  explicit BzAppWebViewClient(blaze::RootWindow* root_window);
  ~BzAppWebViewClient() override;

 private:
  bool OnUnhandledKeyEvent(blaze::WebView* view, blaze::KeyboardCode key_code,
                           blaze::EventType event_type) override;
  void OnReceivedNetworkError(blaze::WebView* view, int error_code,
                              const blaze::URL& failing_url) override;
  void OnReceivedHttpError(blaze::WebView* view, int http_response_code,
                           int64_t content_length,
                           const blaze::URL& failing_url) override;
  bool OnReceivedSslError(blaze::WebView* view, int error_code,
                          const blaze::URL& failing_url) override;

  static blaze::VirtualKeyboard* virtual_keyboard_;
};

#endif  // BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_CLIENT_H_
