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
* File Name        : bz_app_webview.cpp
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#include <string>
#include "browser/code/launcher/bz_app_webview_client.h"

#include "browser/include/middleware_headers.h"
#include "browser/code/bz_app_browser_config.h"
#include "browser/code/error_page/bz_app_error_page.h"
#include "browser/code/launcher/bz_app_launcher.h"
#include "browser/code/launcher/bz_app_webview.h"
#include "browser/code/launcher/bz_app_webview_params.h"
#include "browser/code/log/bz_app_debug.h"

#include "blaze/public/api/webview.h"

BzAppWebView::BzAppWebView(std::string id, blaze::Rect geometry,
                        blaze::WebViewClient *client, blaze::RootWindow* window)
  :id_(id), root_window_(window) {
  root_window_->SetTransparent(true);
  root_window_->Hide();
  BzAppWebViewParams webview_param(root_window_, 0, 0);
  webview_ = blaze::WebView::Create(webview_param);
  webview_->SetGeometry(geometry);
  webview_->SetTransparent(BzAppBrowserConfig::IsTransparent());
  webview_->SetWebViewClient(client);
#ifndef FEATURE_CMAF_2_0
  memory_monitor_ = new BzAppMemoryMonitor(webview_, 0);
#ifdef BZAPP_IEX_DEBUG
    mem_info_updater_ = new BzAppMemoryInfoUpdater(webview_, 0);
#endif /* BZAPP_IEX_DEBUG */
#endif
  BZAPP_LOG() << " BzAppWebView "<< id_ << " created ";
}

BzAppWebView::~BzAppWebView() {
  BZAPP_LOG() << "BzAppWebView::~BzAppWebView " << id_;

  hide();
  delete webview_;
#ifndef FEATURE_CMAF_2_0
  delete memory_monitor_;
#ifdef BZAPP_IEX_DEBUG
  delete mem_info_updater_;
#endif /* BZAPP_IEX_DEBUG */
#endif
}

void BzAppWebView::show() {
  BZAPP_LOG() << "BzAppWebView::show " << id_;
  root_window_->Show();
  webview_->LoadURL(blaze::URL(url_));
  webview_->Show();
}

void BzAppWebView::setUrl(std::string url) {
  BZAPP_LOG() << "BzAppWebView::setUrl " << url;
  url_ = url;
}

void BzAppWebView::hide() {
  BZAPP_LOG() << "BzAppWebView::hide " << id_;
  webview_->Hide();
  root_window_->Hide();
}

