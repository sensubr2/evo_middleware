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

#include "browser/code/launcher/bz_app_webview_params.h"

#include "browser/code/jspa/bz_app_jspa_injection.h"
#include "browser/code/memory/bz_app_memory_info_updater.h"

BzAppWebViewParams::BzAppWebViewParams(blaze::RootWindow* root_window,
                                       int app_id, int app_type)
    : blaze::WebView::Params(root_window) {
  BzAppJSPAInjection::AddUserScript(app_id, app_type, this);
#ifndef FEATURE_CMAF_2_0
#ifdef BZAPP_IEX_DEBUG
  BzAppMemoryInfoUpdater::AddUserScript(app_id, app_type, this);
#endif  // BZAPP_IEX_DEBUG
#endif
}
