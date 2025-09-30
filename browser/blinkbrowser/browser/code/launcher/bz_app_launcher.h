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
* File Name        : bz_app_launcher.h
* Author           : Prashant
* Description      : Provides blink launcher calls
*
***********************************************************************/
#ifndef BROWSER_CODE_LAUNCHER_BZ_APP_LAUNCHER_H_
#define BROWSER_CODE_LAUNCHER_BZ_APP_LAUNCHER_H_

#include <stdint.h>
#include <semaphore.h>
#include <string>
#include <vector>
#include <map>

#include "blaze/public/api/root_window.h"
#include "browser/code/launcher/bz_app_webview.h"
#include "browser/code/launcher/bz_app_webview_client.h"

class BzAppLauncher {
 public:
  typedef std::map<std::string, BzAppWebView*> ViewMap;
  static BzAppLauncher& Get();
  static void* Main(void* pdata);

  void Init(int width, int height);
  void Create(std::string id);
  void Show(std::string id, std::string url);
  void Hide(std::string id);
  void Destroy(std::string id);
  std::string getViews();
  bool isVisible(std::string id);
  static std::vector<const char*> GetCommandlineFlags();
  void ApplyGlobalSettings();

 private:
  blaze::Rect *root_geometry_;
  blaze::RootWindow* root_window_;
  BzAppWebViewClient* webview_client_;
  ViewMap view_map_;
  BzAppLauncher();
  ~BzAppLauncher();

  void CreateView(std::string id);
  void ShowView(std::string id, std::string url);
  void HideView(std::string id);
  void DestroyView(std::string id);
  STATUS CreateMainThread();
  void UnblockAfterInit();
  void BlockUntilInitDone();
  sem_t init_sync_sem_;
};
#endif  // BROWSER_CODE_LAUNCHER_BZ_APP_LAUNCHER_H_
