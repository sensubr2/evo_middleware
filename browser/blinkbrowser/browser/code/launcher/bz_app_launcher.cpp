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
* File Name        : bz_app_launcher.cpp
* Author           : Prashant
* Description      : Provides blink launcher calls
*
***********************************************************************/
#include <algorithm>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>
#include <utility>      // std::pair

#include "blaze/public/api/callback.h"
#include "blaze/public/api/common_types.h"
#include "blaze/public/api/event_loop.h"
#include "blaze/public/api/root_window.h"
#include "blaze/public/api/web_settings.h"
#include "blaze/public/api/web_engine.h"
#include "blaze/public/platform/platform.h"
#include "blaze/version.h"

#include "browser/include/middleware_headers.h"

#include "browser/code/bz_app_browser_config.h"
#include "browser/code/bz_app_selenium_helper.h"
#include "browser/code/launcher/bz_app_launcher.h"
#include "browser/code/launcher/bz_app_webview_client.h"
#include "browser/code/launcher/bz_app_platform.h"
#include "browser/code/launcher/event/bz_app_event.h"
#include "browser/code/log/bz_app_debug.h"
#include "browser/code/memory/bz_app_memory_info_updater.h"

#include "browser/include/bz_config.h"
#include "browser/include/bz_common.h"

// TODO(prashanth): stack_size need to check
#define BZ_APP_THREAD_STACK_SIZE (256 * 1024)
#define BZ_APP_THREAD_PRIORITY (226)
#define BZ_APP_BROWSER_THREAD_NAME "BlazeUIThread"

static ULONG f_stackBaseAddr;

namespace {
std::string GetUserAgentString() {
  std::stringstream user_agent;
  user_agent << "Mozilla/5.0 (Unknown; "
             // Operating system
             << "Linux) "
             // Browser engine type
             << "AppleWebKit (KHTML, like Gecko) "
             // Application string
             << BZ_BROWSER_APP_NAME
             // Adaptation layer CI baseline version
             << " CiscoBrowser/" << getBlinkBrowserVersion()
             // Indicate it is Chromium based browser
             << " Chrome";
#if BZ_BROWSER_SHOW_CHROME_VERSION
  user_agent << "/" << BLAZE_CHROME_VERSION;
#endif
  return user_agent.str();
}

}  // namespace



BzAppLauncher& BzAppLauncher::Get() {
  BZAPP_FUNC_TRACE0();

  static BzAppLauncher* launcher = new BzAppLauncher();
  return *launcher;
}

void* BzAppLauncher::Main(void* param) {
  BZAPP_FUNC_TRACE0();

  std::vector<const char*> args = BzAppLauncher::GetCommandlineFlags();
  blaze::WebEngine* engine =
    blaze::WebEngine::Initialize(args.size(), args.data(), new BzAppPlatform());

  BzAppLauncher::Get().ApplyGlobalSettings();

  /////////////////////////////////////////////////////////////////////////
  // Note: Don't add any code in this block
  BzAppLauncher::Get().UnblockAfterInit();
  engine->Run();
  /////////////////////////////////////////////////////////////////////////
  return NULL;
}

void BzAppLauncher::Init(int width, int height) {
  BZAPP_FUNC_TRACE0();

  if (sem_init(&init_sync_sem_, 0, 0)) {
    BZAPP_ERR() << "sem_init ERROR";
  }

  if (CreateMainThread() == OK) {
    BlockUntilInitDone();
  }

  if (sem_destroy(&init_sync_sem_)) {
    BZAPP_ERR() << "sem_destroy ERROR";
  }

  root_geometry_ = new blaze::Rect(0, 0, width, height);
}

void BzAppLauncher::Create(std::string id) {
  BZAPP_FUNC_TRACE0();

  blaze::WebEngine::Instance()->GetUIEventLoop()->PostTask(
      std::bind(&BzAppLauncher::CreateView, this, id), true);
}

void BzAppLauncher::Show(std::string id, std::string url) {
  BZAPP_FUNC_TRACE0();

  auto search = view_map_.find(id);
  if ( search == view_map_.end() ) {
    BZAPP_LOG() << "A view does not exists for " << id;
    return;
  }

  BZAPP_LOG() << "Launching " << url;

  blaze::WebEngine::Instance()->GetUIEventLoop()->PostTask(
      std::bind(&BzAppLauncher::ShowView, this, id, url), true);
}

void BzAppLauncher::Hide(std::string id) {
  BZAPP_FUNC_TRACE0();

  auto search = view_map_.find(id);
  if (search == view_map_.end()) {
    BZAPP_LOG() << "A view does not exists for " << id;
    return;
  }

  blaze::WebEngine::Instance()->GetUIEventLoop()->PostTask(
      std::bind(&BzAppLauncher::HideView, this, id), true);
}

void BzAppLauncher::Destroy(std::string id) {
  BZAPP_FUNC_TRACE0();

  auto search = view_map_.find(id);
  if (search == view_map_.end()) {
    BZAPP_LOG() << "A view does not exists for " << id;
    return;
  }
  blaze::WebEngine::Instance()->GetUIEventLoop()->PostTask(
      std::bind(&BzAppLauncher::DestroyView, this, id), true);
}

std::string BzAppLauncher::getViews() {
  BZAPP_FUNC_TRACE0();

  std::string res = "views=";

  if (view_map_.size() != 0) {
    for (auto it = view_map_.cbegin(); it != view_map_.cend(); ++it) {
      res += (*it).first;
      res +=":";
    }
  } else {
    res +="none:";
  }

  BZAPP_LOG() << "BzAppLauncher::getViews: " << res;
  return res;
}

bool BzAppLauncher::isVisible(std::string id) {
  BZAPP_FUNC_TRACE0();

  auto search = view_map_.find(id);
  if (search == view_map_.end()) {
    BZAPP_LOG() << "A view does not exists for " << id;
    return false;
  }

  // TODO(ruchi) Not proper has to be rewritten when handling multiple views
  return BzAppGfxClient::Get().GetWindowVisibility();
}

std::vector<const char*> BzAppLauncher::GetCommandlineFlags() {
  BZAPP_FUNC_TRACE0();

  static std::vector<const char*> args;
  if (args.size())
    return args;

  // |str_args| conatins default args as vector<string>
  // |str_args| must be a static, because |args| just take a pointer,
  // Otherwise |args| would be pointing to a unwinded string variable.
  static std::vector<std::string> str_args;
  str_args.push_back("/NDS/bin/mor_WK_EVOLUTION");
  str_args.push_back("--ozone-platform=blaze");
  str_args.push_back("--enable-spatial-navigation");
#if (defined(DEBUG) || defined(BZAPP_IEX_DEBUG))
  str_args.push_back("--remote-debugging-port=9224");
#endif
  str_args.push_back("--user-agent=" + GetUserAgentString());

  // Fix Crash opengl driver.
  str_args.push_back(
      "--disable-gl-extensions=GL_EXT_multisampled_render_to_texture");

  std::stringstream gpu_memory_cmd_line;
  gpu_memory_cmd_line << "--force-gpu-mem-available-mb="
                      << BzAppBrowserConfig::GetMaxGpuMemory();
  str_args.push_back(gpu_memory_cmd_line.str());

  const char* additional_params = getenv("BZ_APP_LAUNCH_PARAMS");
  std::istringstream iss(additional_params ? additional_params : "");
  // Append the |additional_params| to |str_args|.
  std::copy(std::istream_iterator<std::string>(iss),
            std::istream_iterator<std::string>(), std::back_inserter(str_args));

  // This is to handle a special case where --js-flags has multiple space
  // separated values i.e --js-flags="--expose-gc --expose_debug_as=v8debug"
  // if we spearate by space then it gets split as a spearate argument and
  // not as value for --js-flags so we use
  // --js-flags="--expose-gc@@--expose_debug_as=v8debug"
  // and replace @@ with a space here.
  const std::string search = "@@";
  const std::string replace = " ";
  for (std::vector<std::string>::iterator iter = str_args.begin();
       iter != str_args.end(); ++iter) {
    size_t pos = 0;
    while ((pos = (*iter).find(search, pos)) != std::string::npos) {
      (*iter).replace(pos, search.length(), replace);
      pos += replace.length();
    }
  }

  // Convert vector<string> to vector<const char*>.
  for (size_t i = 0; i < str_args.size(); i++)
    args.push_back(str_args[i].c_str());
  return args;
}

void BzAppLauncher::ApplyGlobalSettings() {
  blaze::WebSettings::GlobalSettings().SetDefaultStoragePath(
      BZ_BROWSER_PERSISTENT_STORAGE_ROOT_PATH);
#ifdef BZAPP_IEX_DEBUG
  blaze::WebSettings::GlobalSettings().SetMaxCookies(
      BzAppSeleniumHelper::kMaxCookies);
  blaze::WebSettings::GlobalSettings().SetMaxCookiesPerDomain(
      BzAppSeleniumHelper::kMaxCookiesPerDomain);
  /* value set for testing purpose. */
  blaze::WebSettings::GlobalSettings().SetPersistenceLimitforLocalStorage(
      8 * 1024 * 1024 /* MB */);
  blaze::WebSettings::GlobalSettings().SetLocalStorageQuotaPerOrigin(
      2 * 1024 * 1024 /* MB */);
#else
  blaze::WebSettings::GlobalSettings().SetMaxCookies(
      BZ_BROWSER_MAX_COOKIES_ALLOWED);
  blaze::WebSettings::GlobalSettings().SetMaxCookiesPerDomain(
      BZ_BROWSER_MAX_COOKIES_PER_DOMAIN);

  /* update local storage configurations value */
  blaze::WebSettings::GlobalSettings().SetPersistenceLimitforLocalStorage(
      BZ_BROWSER_PERSISTENCE_STORAGE_LIMIT_FOR_LOCAL_STORAGE);
  blaze::WebSettings::GlobalSettings().SetLocalStorageQuotaPerOrigin(
      BZ_BROWSER_LOCAL_STORAGE_QUOTA_PER_DOMAIN);
#endif
  blaze::WebSettings::GlobalSettings().SetCookieSaveInterval(
      BZ_BROWSER_COOKIE_DISK_SAVE_INTERVAL_IN_MINUTES);

  blaze::WebSettings::GlobalSettings().ShouldShowCustomHTTPErrorPage(
      BZ_BROWSER_SHOULD_SHOW_CUSTOM_ERROR_PAGE);
}

////////////////////////////////////////////////////////////////////////////////
// Private member functions
////////////////////////////////////////////////////////////////////////////////

BzAppLauncher::BzAppLauncher() {
  root_window_    = NULL;
  root_geometry_  = NULL;
  webview_client_ = NULL;
  BZAPP_LOG() << "BzAppLauncher instance created";
}

BzAppLauncher::~BzAppLauncher() {}

void BzAppLauncher::ShowView(std::string id, std::string url) {
  BZAPP_FUNC_TRACE0();

  auto search = view_map_.find(id);
  BzAppWebView* view = search->second;
  view->setUrl(url);
  view->show();
  BzAppGfxClient::Get().ShowWindow();
}

void BzAppLauncher::HideView(std::string id) {
  BZAPP_FUNC_TRACE0();

  auto search = view_map_.find(id);
  BzAppWebView* view = search->second;
  view->hide();
  // TODO(ruchi) Not proper has to be rewritten when handling multiple views
  BzAppGfxClient::Get().HideWindow();
}

void BzAppLauncher::CreateView(std::string id) {
  if (!root_window_) {
    root_window_ = new blaze::RootWindow(*root_geometry_);
  }

// TODO(ruchi)  to verify this during multiple WebView working.

  if (!webview_client_) {
    webview_client_ = new BzAppWebViewClient(root_window_);
  }

  if (view_map_.find(id) != view_map_.end()) {
    BZAPP_LOG() << "Already contains view " << id;
    return;
  }

  view_map_.insert(std::pair<std::string, BzAppWebView*>(
      id,
      new BzAppWebView(id, *root_geometry_, webview_client_, root_window_)));
}

void BzAppLauncher::DestroyView(std::string id) {
  auto search = view_map_.find(id);
  BzAppWebView* view = search->second;
  view_map_.erase(search);
  delete view;
}

STATUS BzAppLauncher::CreateMainThread() {
  BZAPP_FUNC_TRACE0();
  SYSTEM_STATUS status;
  SYSTEMUTIL_THR_Thread_t thread;
  STATUS retStatus = OK;

  status = SYSTEMUTIL_THR_SetPriority(&thread, BZ_APP_THREAD_PRIORITY);
  if (SYSTEMUTIL_STATUS_OK == status) {
    status = SYSTEMUTIL_THR_SetStack(&thread, BZ_APP_THREAD_STACK_SIZE,
                                     &f_stackBaseAddr);
    if (SYSTEMUTIL_STATUS_OK == status) {
      status = SYSTEMUTIL_THR_Create(&thread, BZ_APP_BROWSER_THREAD_NAME,
                                     BzAppLauncher::Main, NULL, NULL);
      if (SYSTEMUTIL_STATUS_OK != status) {
        retStatus = ERROR;
        BZAPP_ERR() << "SYSTEMUTIL_THR_Create failed";
      }
    } else {
      retStatus = ERROR;
      BZAPP_ERR() << "SYSTEMUTIL_THR_SetStack failed";
    }
  } else {
    retStatus = ERROR;
    BZAPP_ERR() << "SYSTEMUTIL_THR_SetPriority failed";
  }
  return retStatus;
}

void BzAppLauncher::BlockUntilInitDone() {
  BZAPP_FUNC_TRACE0();

  if (sem_wait(&init_sync_sem_)) {
    BZAPP_ERR() << "sem_wait ERROR";
  }
}

void BzAppLauncher::UnblockAfterInit() {
  BZAPP_FUNC_TRACE0();

  if (sem_post(&init_sync_sem_)) {
    BZAPP_ERR() << "sem_post ERROR";
  }
}

