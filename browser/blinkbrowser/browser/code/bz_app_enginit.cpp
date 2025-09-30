/* copyright (c) 2014  : Cisco Systems.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems, without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***********************************************************************
*
*  Project Name               :  Blink Browser
*  Task/Module Name           :  Blink Browser Initialization
*  File Name                  :  bz_app_enginit.cpp
*  Author                     :  prashanth
*  Description                :  Registers Appmgr interfaces for Blink Browser
**********************************************************************/
#include <stdio.h>
#include <string>
#include "blaze/public/api/callback.h"
#include "browser/include/middleware_headers.h"
#include "browser/code/bz_app_selenium_helper.h"
#include "browser/code/launcher/event/bz_app_event.h"
#include "browser/code/log/bz_app_debug.h"
#include "browser/code/launcher/bz_app_launcher.h"
#include "browser/code/graphics/bz_app_gfx_client.h"

namespace {
// Launcher takes ID  which in case of IB is a canonical ID where in EVO we
// are passing a dummy string.
// TODO(rucgupta): When Handling multiple weviews it has to be reviewed
#define APP_ID "EVO_INTERACTIVE_APP"
APP_TAG f_browser_tag = INVALID_APP_TAG;

class BzAppEnginit {
 public:
  static STATUS Version(UBYTE** version) { return OK; }

  static STATUS State(APPMGR_ApplicationHandle app_handle,
                      APPMGR_APPLICATION_STATE* state) {
    return OK;
  }

  static STATUS Redraw(APPMGR_APP_REDRAW_PARAMS* redraw_params) { return OK; }

  static STATUS HandleTrigger(APPMGR_APP_TRIGGER_PARAMS* trigger_params) {
    return OK;
  }

  static STATUS ErrorCode(APPMGR_ApplicationHandle app_handle,
                          APPMGR_APP_ERROR_CODE_PARAMS* errorcode_params) {
    // TODO(hnavilar): This is just completion from browser side.
    // For a multiprocess system, getting the error code is not yet there.
      return OK;
}

  static STATUS Stop(APPMGR_ApplicationHandle app_handle,
                     APPMGR_APP_DESTROY_PARAMS* destroy_params) {
    BZAPP_FUNC_TRACE0();
    BzAppGfxClient::Get().HideWindow();
    BzAppLauncher::Get().Destroy(APP_ID);
    BzAppEvent::Finalize();

    APPMGRHideComplete(app_handle, destroy_params);
    BZAPP_IEX() << "AppMgr_Stop";
    return OK;
}

  static STATUS Start(APPMGR_ApplicationHandle app_handle,
                      APPMGR_START_DATA* start_data) {
    BZAPP_FUNC_TRACE0();

    if (start_data) {
      char* url;
      BzAppLauncher::Get().Create(APP_ID);

      char* dbg_url = getenv("URL");
      if (!dbg_url) {
        url = reinterpret_cast<char*> (start_data->szStartURL);
      } else {
        url = dbg_url;
      }

      BzAppLauncher::Get().Show(APP_ID, url);
      BzAppGfxClient::Get().ShowWindow();
      BzAppEvent::Init(start_data->isItvApp);
    }
    BZAPP_IEX() << "AppMgr_Start";
    return OK;
  }
};

}  // namespace

STATUS AppMgr_WebkitBrowser_Init() {
  BZAPP_FUNC_TRACE0();
  uint16_t width;
  uint16_t height;

  STATUS status = ERROR;
  APPMGR_ENGINE_CALLBACKS callbacks = {NULL};

  callbacks.version = BzAppEnginit::Version;
  callbacks.state = BzAppEnginit::State;
  callbacks.start = BzAppEnginit::Start;
  callbacks.stop = BzAppEnginit::Stop;
  callbacks.redraw = BzAppEnginit::Redraw;
  callbacks.handleTrigger = BzAppEnginit::HandleTrigger;
  callbacks.errorCode = BzAppEnginit::ErrorCode;

  status = APPMGRRegister(APPMGR_CONTENT_TYPE_HTML, APPMGR_ENGINE_TYPE_ADVANCED,
                          &f_browser_tag);
  if (status == OK) {
    status = APPMGRSetCallbacks(f_browser_tag, &callbacks);
    APPMGR_GetCurrentOSDWidth(&width);
    APPMGR_GetCurrentOSDHeight(&height);
    BzAppGfxClient::Get().Initialize();
    BzAppLauncher::Get().Init(width, height);
  } else {
    BZAPP_ERR() << "APPMGRRegister status : [" << status << "]";
  }

#ifdef BZAPP_IEX_DEBUG
  BzAppSeleniumHelper::StartServer();
#endif

  return status;
}
