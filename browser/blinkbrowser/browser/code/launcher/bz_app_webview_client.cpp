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
* File Name        : bz_app_webview_client.cpp
* Author           : Prashant
* Description      : Gets Notification from WebView.
*
***********************************************************************/
#include <string>
#include "browser/code/launcher/bz_app_webview_client.h"

#include "browser/include/middleware_headers.h"
#include "browser/code/bz_app_browser_config.h"
#include "browser/code/error_page/bz_app_error_page.h"
#include "browser/code/launcher/bz_app_launcher.h"
#include "browser/code/log/bz_app_debug.h"

#include "blaze/public/api/webview.h"

blaze::VirtualKeyboard* BzAppWebViewClient::virtual_keyboard_;

BzAppWebViewClient::BzAppWebViewClient(blaze::RootWindow* root_window) {
    BZAPP_FUNC_TRACE0();
  // TODO(sramajay): Improve the Keyboard Creation with multi webview changes
  if (!virtual_keyboard_) {
    blaze::URL url(BzAppBrowserConfig::GetVirtualKeyboardPath());
    if (!url.is_empty()) {
      blaze::Rect bounds(BzAppBrowserConfig::GetVirtualKeyboardBounds());
      virtual_keyboard_ =
          blaze::VirtualKeyboard::Create(root_window, url, bounds);
    }
  }
}

BzAppWebViewClient::~BzAppWebViewClient() {
  // Should we maintain multiple instance or we throw error in the constructor?
  if (virtual_keyboard_) {
    delete virtual_keyboard_;
    virtual_keyboard_ = nullptr;
  }
}

bool BzAppWebViewClient::OnUnhandledKeyEvent(blaze::WebView* view,
                                             blaze::KeyboardCode key_code,
                                             blaze::EventType event_type) {
  BZAPP_FUNC_TRACE0();

  bool is_handled = false;
  if (view && event_type == blaze::ET_KEY_PRESSED) {
    switch (key_code) {
      case blaze::VKEY_BACK:
      case blaze::VKEY_BROWSER_BACK:
      case blaze::VKEY_TV_BACK_ACTION:
        if (!view->CanGoBack()) {
          BZAPP_LOG() << "Exiting the Application(ITV only).";
#ifndef FEATURE_CMAF_2_0
          APPMGRApplicationFinished(TRUE);
#endif
          is_handled = true;
        }
        break;
      case blaze::VKEY_RETURN: {
        std::string text;
        blaze::TextInputType type;
        if (view->GetFocusedInputElementAttr(&type, &text)) {
          BZAPP_LOG() << "Showing keyboard.";
          virtual_keyboard_->Show(view);
        }
      } break;
      default:
        break;
    }
  }
  return is_handled;
}

void BzAppWebViewClient::OnReceivedNetworkError(blaze::WebView* view,
                                                int error_code,
                                                const blaze::URL& failing_url) {
  BZAPP_FUNC_TRACE0();
  BZAPP_LOG() << "OnReceivedNetworkError: error_code = " << error_code
              << " failing_url = " << failing_url;
  BzAppErrorPage::Show(view, error_code, failing_url);
}

void BzAppWebViewClient::OnReceivedHttpError(blaze::WebView* view,
                                             int http_response_code,
                                             int64_t content_length,
                                             const blaze::URL& failing_url) {
  BZAPP_FUNC_TRACE0();
  BZAPP_LOG() << "OnReceivedHttpError: http_response_code = "
              << http_response_code << " failing_url = " << failing_url;
  BzAppErrorPage::Show(view, http_response_code, failing_url, true,
                       content_length);
}

bool BzAppWebViewClient::OnReceivedSslError(blaze::WebView* view,
                                            int error_code,
                                            const blaze::URL& failing_url) {
  BZAPP_FUNC_TRACE0();
  BZAPP_LOG() << "OnReceivedSslError: error_code = " << error_code
              << " failing_url = " << failing_url;
  BzAppErrorPage::Show(view, error_code, failing_url);
  return false;
}
