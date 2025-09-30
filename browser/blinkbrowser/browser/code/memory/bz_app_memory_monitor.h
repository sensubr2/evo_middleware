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
* File Name        : bz_app_memory_monitor.h
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#ifndef BROWSER_CODE_MEMORY_BZ_APP_MEMORY_MONITOR_H_
#define BROWSER_CODE_MEMORY_BZ_APP_MEMORY_MONITOR_H_

#include <vector>

#include "blaze/public/api/event_constants.h"
#include "blaze/public/api/keyboard_codes.h"
#include "blaze/public/api/webview.h"
#include "blaze/public/api/webview_client.h"
#include "blaze/services/api/memory_monitor_service.h"

class BzAppMemoryMonitor : public blaze::MemoryMonitorStatusCallback {
 public:
  BzAppMemoryMonitor(blaze::WebView* view, int type);
  ~BzAppMemoryMonitor();

 private:
  void Start(void);
  void Stop(void);
  void OnMemoryStatusChange(
      blaze::WebView* webview,
      blaze::MemoryMonitorStatusCallback::NotifyStatus status);
  blaze::WebView* view_;
  std::vector<blaze::MemoryMonitorService::MemoryConfiguration> config_list_;
};
#endif  // BROWSER_CODE_MEMORY_BZ_APP_MEMORY_MONITOR_H_
