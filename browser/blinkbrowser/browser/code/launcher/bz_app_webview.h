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
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#ifndef BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_H_
#define BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_H_

#include <string>
#include "blaze/public/api/event_constants.h"
#include "blaze/public/api/keyboard_codes.h"
#include "blaze/public/api/webview.h"
#include "blaze/public/api/webview_client.h"
#include "blaze/services/api/virtual_keyboard.h"

#include "browser/code/memory/bz_app_memory_monitor.h"
#include "browser/code/memory/bz_app_memory_info_updater.h"


class BzAppWebView{
 public:
  BzAppWebView(std::string id, blaze::Rect geometry, blaze::WebViewClient *ptr,
                         blaze::RootWindow* window);
  ~BzAppWebView();
  void show();
  void setUrl(std::string url);
  void hide();

 private:
  std::string id_;
  blaze::RootWindow* root_window_;
  blaze::WebView* webview_;

#ifndef FEATURE_CMAF_2_0
  BzAppMemoryMonitor* memory_monitor_;
#ifdef BZAPP_IEX_DEBUG
  BzAppMemoryInfoUpdater* mem_info_updater_;
#endif /* BZAPP_IEX_DEBUG */
#endif
  std::string url_;
};

#endif  // BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_H_
