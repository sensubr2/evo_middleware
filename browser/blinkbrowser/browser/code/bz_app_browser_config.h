/* copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***********************************************************************
*
*  Project Name               :  Blink Browser Configuration
*  Task/Module Name           :  Blink Browser Configuration
*  File Name                  :  browser_config.h
*  Author                     :
*  Description                :  Browser configuration details
**********************************************************************/
#ifndef BROWSER_CODE_BZ_APP_BROWSER_CONFIG_H_
#define BROWSER_CODE_BZ_APP_BROWSER_CONFIG_H_

#include <string>
#include <vector>

#include "blaze/public/api/common_types.h"
#include "blaze/public/api/rect.h"
#include "blaze/public/api/url.h"
#include "blaze/services/api/memory_monitor_service.h"

class BzAppBrowserConfig {
 public:
  static std::vector<blaze::MemoryMonitorService::MemoryConfiguration>
  GetMemoryLimitForAppType(int type);
  static size_t GetMaxGpuMemory();
  static std::string GetErrorPagePath();
  static std::string GetCurrentISO639Language();
  static blaze::URL GetVirtualKeyboardPath();
  static void GetGraphicsResolution(uint16_t* width, uint16_t* height);
  static blaze::Rect GetVirtualKeyboardBounds();
  static bool IsTransparent();

 private:
  BzAppBrowserConfig() = delete;
  ~BzAppBrowserConfig() = delete;
  // Don't create default constrution and assignment constrution.
  BzAppBrowserConfig(const BzAppBrowserConfig&) = delete;
  BzAppBrowserConfig& operator=(const BzAppBrowserConfig&) = delete;
};
#endif  // BROWSER_CODE_BZ_APP_BROWSER_CONFIG_H_
