// Copyright (c) Cisco Systems Inc. 2015
//
// P R O P R I E T A R Y  &  C O N F I D E N T I A L
//
// The copyright of this code and related documentation together with any other
// associated intellectual property rights are vested in Cisco Systems and may
// not be used except in accordance with the terms of the license that you have
// entered into with Cisco Systems Inc.. Use of this material without an express
// license from Cisco Systems Inc. shall be an infringement of copyright and any
// other intellectual property rights that may be incorporated with this
// material.

#ifndef BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_PARAMS_H_
#define BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_PARAMS_H_

#include "blaze/public/api/webview.h"

// Prepares WebView::Params based on the App type and App id
struct BzAppWebViewParams : public blaze::WebView::Params {
  BzAppWebViewParams(blaze::RootWindow* root_window, int app_id, int app_type);

  BzAppWebViewParams(const BzAppWebViewParams&) = delete;
  BzAppWebViewParams& operator=(const BzAppWebViewParams&) = delete;
};

#endif  // BROWSER_CODE_LAUNCHER_BZ_APP_WEBVIEW_PARAMS_H_
