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
*  File Name                  :  browser_config.cpp
*  Author                     :
*  Description                :  Browser configuration details
**********************************************************************/
#include "browser/code/bz_app_browser_config.h"

#include <stdlib.h>
#include <vector>

#include "browser/include/bz_config.h"
#include "browser/include/middleware_headers.h"
#include "browser/code/log/bz_app_debug.h"

std::vector<blaze::MemoryMonitorService::MemoryConfiguration>
BzAppBrowserConfig::GetMemoryLimitForAppType(int app_type) {
  blaze::MemoryMonitorService::MemoryConfiguration
      client_config_itv[blaze::MEMORY_TYPE_MAX] =
          BZ_BROWSER_ITV_MEMORY_LIMIT_IN_MB;
  blaze::MemoryMonitorService::MemoryConfiguration
      client_config_epg[blaze::MEMORY_TYPE_MAX] =
          BZ_BROWSER_EPG_MEMORY_LIMIT_IN_MB;
  blaze::MemoryMonitorService::MemoryConfiguration* client_config = NULL;
  std::vector<blaze::MemoryMonitorService::MemoryConfiguration> config_list;
  blaze::MemoryMonitorService::MemoryConfiguration config;

  if (app_type == A_ITV) {
    client_config = &client_config_itv[0];
  } else if (app_type == A_EPG) {
    client_config = &client_config_epg[0];
  }

  if (client_config != NULL) {
    for (int mem_type = 0; mem_type < blaze::MEMORY_TYPE_MAX; mem_type++) {
      if (client_config[mem_type].soft_threshold_min != 0) {
        config.soft_threshold_min =
            client_config[mem_type].soft_threshold_min * 1024 * 1024;
        config.soft_threshold_max =
            client_config[mem_type].soft_threshold_max * 1024 * 1024;
        config.hard_threshold =
            client_config[mem_type].hard_threshold * 1024 * 1024;
        config.type = client_config[mem_type].type;
        config_list.push_back(config);
      }
    }
  }
  return config_list;
}

std::string BzAppBrowserConfig::GetErrorPagePath() {
  return BZ_BROWSER_ERROR_PAGE_PATH;
}

std::string BzAppBrowserConfig::GetCurrentISO639Language() {
  ISO639 lang_from_mw;
  std::string lang("eng");
  if (OK == APPMGRGetISO639Language(&lang_from_mw)) {
    lang = std::string(reinterpret_cast<char*>(&lang_from_mw.lang),
                       3);  //  3 letter code.
  }
  BZAPP_LOG() << "ISO639 lang code:" << lang;
  return lang;
}

size_t BzAppBrowserConfig::GetMaxGpuMemory() {
  blaze::MemoryMonitorService::MemoryConfiguration
      client_config_itv[blaze::MEMORY_TYPE_MAX] =
          BZ_BROWSER_ITV_MEMORY_LIMIT_IN_MB;
  blaze::MemoryMonitorService::MemoryConfiguration
      client_config_epg[blaze::MEMORY_TYPE_MAX] =
          BZ_BROWSER_EPG_MEMORY_LIMIT_IN_MB;
  return std::max(
      client_config_itv[blaze::MEMORY_TYPE_GRAPHICS].hard_threshold,
      client_config_epg[blaze::MEMORY_TYPE_GRAPHICS].hard_threshold);
}

blaze::URL BzAppBrowserConfig::GetVirtualKeyboardPath() {
  const char* kb_url_str = getenv("BZ_APP_KEYBOARD_URL");
  if (!kb_url_str)
    kb_url_str = BZ_BROWSER_VIRTUAL_KEYBOARD_URL;
  return blaze::URL(kb_url_str);
}

void BzAppBrowserConfig::GetGraphicsResolution(uint16_t* width,
                                              uint16_t* height) {
  *width = BZ_BROWSER_GFX_RESOLUTION_WIDTH;
  *height = BZ_BROWSER_GFX_RESOLUTION_HEIGHT;
}

blaze::Rect BzAppBrowserConfig::GetVirtualKeyboardBounds() {
  blaze::Rect bounds(BZ_BROWSER_VIRTUAL_KEYBOARD_BOUNDS);
  return bounds;
}

bool BzAppBrowserConfig::IsTransparent() {
  const char* trans_str = getenv("BZ_APP_TRANSPARENT");
  if (trans_str && trans_str[0] == '0') {
    return false;
  }
  return true;
}
