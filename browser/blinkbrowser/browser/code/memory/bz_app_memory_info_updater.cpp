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
* material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : Bz_Mem_Info.cpp
* Author           : Anbalagan R
* Description      : Updates the memory consumption info to Application
*
***********************************************************************/
#ifdef BZAPP_IEX_DEBUG

#include "browser/code/memory/bz_app_memory_info_updater.h"

#include <stdio.h>

#include "blaze/public/api/event_loop.h"
#include "blaze/public/api/web_engine.h"
#include "blaze/services/api/memory_monitor_service.h"
#include "browser/code/bz_app_browser_config.h"

void BzAppMemoryInfoUpdater::AddUserScript(int app_id, int app_type,
                                           blaze::WebView::Params* params) {
  const char kScriptToInject[] =
      "(function(){"
      "window.cisco = window.cisco || {};"
      "window.cisco.memoryinfo = {};"
      "window.cisco.memoryinfo.usedSystemHeapSize = 0;"
      "window.cisco.memoryinfo.usedGraphicsHeapSize = 0;"
      "window.cisco.memoryinfo.usedJSHeapSize = 0;"
      "window.cisco.memoryinfo.%s = %d;"
      "window.cisco.memoryinfo.%s = %d;"
      "})();";

  char script[1024];
  int memory_limits[blaze::MEMORY_TYPE_MAX];
  auto mem_cfg_list = BzAppBrowserConfig::GetMemoryLimitForAppType(app_type);
  for (const auto& mem : mem_cfg_list) {
    memory_limits[mem.type] = mem.soft_threshold_min;
  }
  snprintf(script, sizeof script, kScriptToInject, "systemHeapMaxLimit",
           memory_limits[blaze::MEMORY_TYPE_SYSTEM_HEAP],
           "graphicsHeapMaxLimit",
           BzAppBrowserConfig::GetMaxGpuMemory() * 1024 * 1024);
  params->AddUserScript("cisco.memoryinfo", script);
}

BzAppMemoryInfoUpdater::BzAppMemoryInfoUpdater(blaze::WebView* view, int type,
                                               int interval)
    : view_(view),
      requestor_(new blaze::MemoryUsageRequestor(this)),
      interval_(interval),
      request_complete_count_(0) {
  blaze::WebEngine::Instance()->GetUIEventLoop()->PostDelayedTask(
      std::bind(&BzAppMemoryInfoUpdater::RequestAllMemoryUsage, this),
      interval_);
}

void BzAppMemoryInfoUpdater::RequestAllMemoryUsage(void) {
  request_complete_count_ = 0;
  requestor_->RequestMemoryUsage(blaze::MEMORY_TYPE_SYSTEM_HEAP);
  requestor_->RequestMemoryUsage(blaze::MEMORY_TYPE_GRAPHICS);
  requestor_->RequestMemoryUsage(blaze::MEMORY_TYPE_JS_HEAP);
  blaze::WebEngine::Instance()->GetUIEventLoop()->PostDelayedTask(
      std::bind(&BzAppMemoryInfoUpdater::RequestAllMemoryUsage, this), this,
      interval_);
}

void BzAppMemoryInfoUpdater::MemoryRequestComplete(
    const blaze::MemoryInfo& info) {
  request_complete_count_++;
  const auto& renderer_info = info.memory_info_.find(view_->GetRendererPid());
  if (renderer_info != info.memory_info_.end()) {
    memory_consumed_[info.type_] = renderer_info->second.used_memory_;
  }

  if (IsAllRequestsCompleted()) {
    UpdateJSProperties();
  }
}

bool BzAppMemoryInfoUpdater::IsAllRequestsCompleted(void) const {
  return request_complete_count_ == blaze::MEMORY_TYPE_MAX;
}

void BzAppMemoryInfoUpdater::UpdateJSProperties(void) {
  const char kScriptToEvaluate[] =
      "try {"
      "window.cisco.memoryinfo.%s = %d;"
      "window.cisco.memoryinfo.%s = %d;"
      "window.cisco.memoryinfo.%s = %d;"
      "} catch(e) {}";

  char script[512];
  snprintf(script, sizeof script, kScriptToEvaluate, "usedSystemHeapSize",
          memory_consumed_[blaze::MEMORY_TYPE_SYSTEM_HEAP],
          "usedGraphicsHeapSize", memory_consumed_[blaze::MEMORY_TYPE_GRAPHICS],
          "usedJSHeapSize", memory_consumed_[blaze::MEMORY_TYPE_JS_HEAP]);
  view_->EvaluateJavascript(script);
}

#endif
