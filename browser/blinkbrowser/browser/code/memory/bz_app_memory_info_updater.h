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
* File Name        : Bz_Mem_Info.h
* Author           : Anbalagan R
* Description      : Updates the memory consumption info to Application
*
***********************************************************************/
#ifndef BROWSER_CODE_MEMORY_BZ_APP_MEMORY_INFO_UPDATER_H_
#define BROWSER_CODE_MEMORY_BZ_APP_MEMORY_INFO_UPDATER_H_

#include <memory>

#include "blaze/public/api/memory_usage_requestor.h"
#include "blaze/public/api/object.h"
#include "blaze/public/api/webview.h"

namespace blaze {
class WebView;
}  // namespace blaze

class BzAppMemoryInfoUpdater : public blaze::MemoryRequestCallback,
                               public blaze::Object {
 public:
  static void AddUserScript(int app_id, int app_type,
                            blaze::WebView::Params* params);
  BzAppMemoryInfoUpdater(blaze::WebView* view, int app_type, int interval = 2);

 private:
  void MemoryRequestComplete(const blaze::MemoryInfo& info) final;
  bool IsAllRequestsCompleted(void) const;
  void RequestAllMemoryUsage(void);
  void UpdateJSProperties(void);

  blaze::WebView* view_;
  std::unique_ptr<blaze::MemoryUsageRequestor> requestor_;
  const int interval_;
  int request_complete_count_;
  int memory_consumed_[blaze::MEMORY_TYPE_MAX];

  BzAppMemoryInfoUpdater(const BzAppMemoryInfoUpdater&) = delete;
  BzAppMemoryInfoUpdater& operator=(const BzAppMemoryInfoUpdater&) = delete;
};

#endif  // BROWSER_CODE_MEMORY_BZ_APP_MEMORY_INFO_UPDATER_H_
