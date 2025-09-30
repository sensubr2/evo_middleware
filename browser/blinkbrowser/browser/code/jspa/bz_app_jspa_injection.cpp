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
* File Name        : bz_jspa_content.cpp
* Author           : Santosh
* Description      : provides jspa handling
*
***********************************************************************/
#include "browser/code/jspa/bz_app_jspa_injection.h"

#include <string>
#include <memory>

#include "browser/code/log/bz_app_debug.h"
#include "browser/code/utils/bz_file_util.h"
#include "browser/include/bz_config.h"

namespace {
struct JSPAConfig {
  const char* module_name;
  const char* file_name;
};

void AddUserScript(const std::string& module_name, const std::string& file_path,
                   blaze::WebView::Params* params) {
  size_t file_size;
  bool status = BzFileUtil::GetFileSize(file_path, &file_size);
  if (status) {
    std::unique_ptr<char> file_data(new char[file_size]);
    status = BzFileUtil::ReadAll(file_path, file_data.get(), file_size);
    if (status) {
      params->AddUserScript(module_name,
                            std::string(file_data.get(), file_size));
    }
  }
}
}  // namespace

void BzAppJSPAInjection::AddUserScript(int app_id, int app_type,
                                       blaze::WebView::Params* params) {
  BZAPP_FUNC_TRACE0();
  const std::string base_dir(BZ_JSPA_DIR);
  JSPAConfig jspa_config_from_proj[] = {BZ_JSPA_INJECTION_CONFIG};
  for (const auto& config : jspa_config_from_proj) {
    const std::string file_path(base_dir + config.file_name);
    ::AddUserScript(config.module_name, file_path, params);
  }

#ifdef BZAPP_IEX_DEBUG
  ::AddUserScript("JSPA_UNITTEST", base_dir + "jspa_unittest.js", params);
#endif  // BZAPP_IEX_DEBUG
}
