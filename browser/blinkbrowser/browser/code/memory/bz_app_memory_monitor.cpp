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
* File Name        : bz_app_memory_monitor.cpp
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#include "browser/code/launcher/bz_app_webview_client.h"

#include "browser/include/middleware_headers.h"
#include "browser/code/bz_app_browser_config.h"
#include "browser/code/error_page/bz_app_error_page.h"
#include "browser/code/launcher/bz_app_launcher.h"
#include "browser/code/launcher/bz_app_webview.h"
#include "browser/code/memory/bz_app_memory_monitor.h"
#include "browser/code/log/bz_app_debug.h"

#include "blaze/public/api/webview.h"


BzAppMemoryMonitor::BzAppMemoryMonitor(blaze::WebView* view, int type) {
  BZAPP_FUNC_TRACE0();
  view_ = view;
  config_list_ = BzAppBrowserConfig::GetMemoryLimitForAppType(type);
  Start();
}

BzAppMemoryMonitor::~BzAppMemoryMonitor() {
  BZAPP_FUNC_TRACE0();
  Stop();
}

void BzAppMemoryMonitor::Start(void) {
  BZAPP_FUNC_TRACE0();
  blaze::MemoryMonitorService::GetInstance()->Start(view_, config_list_,
                                                      this);
}

void BzAppMemoryMonitor::Stop(void) {
  BZAPP_FUNC_TRACE0();
  blaze::MemoryMonitorService::GetInstance()->Stop(view_);
}

void BzAppMemoryMonitor::OnMemoryStatusChange(
  blaze::WebView* webview,
  blaze::MemoryMonitorStatusCallback::NotifyStatus status) {
  BZAPP_ERR() << "BZAPP:: MemoryMonitor notified with status: " << status;
  if (status == NOTIFY_STATUS_SOFT_LIMIT_MAX_EXCEEDED) {
    // Add Debug prints
    std::vector<
        blaze::MemoryMonitorService::MemoryConfiguration>::const_iterator it;
    std::vector<blaze::MemoryMonitorService::MemoryConfiguration>
        mem_cfg_list;
    // For now hardcode to iTV - as Memory monitor service is
    // started assuming its iTV
    mem_cfg_list = BzAppBrowserConfig::GetMemoryLimitForAppType(A_ITV);
    BZAPP_ERR() << "Max Memory Limits Reached. Exiting the App";
    for (it = mem_cfg_list.begin(); it < mem_cfg_list.end(); it++) {
      BZAPP_ERR() << "Memory [" << (*it).type
                  << "]: " << (*it).soft_threshold_min;
    }
    // In this case kill the application
    // TODO(hnavilar): Map Error with AppHandle.
    APPMGRApplicationFinished(TRUE);
  }
}

