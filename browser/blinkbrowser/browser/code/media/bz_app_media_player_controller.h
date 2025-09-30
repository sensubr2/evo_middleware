/*****************************************************************************
 *  Copyright (c) 2014  :  Cisco Systems.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Systems. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Blaze Browser
 *  Task/Module Name    :  Blaze Browser Media
 *  File Name           :  bz_app_media_player_controller.h
 *  Author              :  Hairsha / Maheshwari
 *
 *  Description         :
 *
 *****************************************************************************/

#ifndef BROWSER_CODE_MEDIA_BZ_APP_MEDIA_PLAYER_CONTROLLER_H_
#define BROWSER_CODE_MEDIA_BZ_APP_MEDIA_PLAYER_CONTROLLER_H_

#include <map>

extern "C" {
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apievent.h"
#include "apiplay.h"
#include "apiofs.h"
#include "apirtc.h"
#include "apiprov.h"
#include "apidld.h"
#include "locator.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "apierror.h"
/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "appmgr.h"
#include "appbase.h"
#include "dvbsim.h"
#include "player.h"
#include "storage.h"
#include "system.h"
#include "context.h"
#include "streamstate.h"
#include "mediaplayer.h"
}

#include "blaze/public/api/url.h"
#include "blaze/public/platform/media_player.h"
#include "blaze/public/platform/platform.h"

#define INVALID_CONTEXT_ID (0XFFFF)
#define INVALID_SESSION_ID (0xFFFFFFFF)
#define INVALID_PLAYER_INSTANCE (NULL)

class BzAppMediaPlayer;

enum WindowType { MainWindow, SubWindow };

// To store the window type and Player associated with the ContextID
class ContextInfo {
 public:
  ContextInfo() : window_type_(MainWindow), player(NULL) {}
  ~ContextInfo() {}
  WindowType window_type_;
  BzAppMediaPlayer* player;
};

class BzAppMediaController {
 public:
  blaze::MediaPlayer* CreateMediaPlayer(int player_id, const blaze::URL& url,
                                        blaze::MediaPlaybackEvents* events);
  static BzAppMediaController* GetInstance();
  static void NativePlayerCallback(MEDIAPLAYER_CLIENT_HANDLE,
                                   MEDIAPLAYER_NOTIFY_PAYLOAD*);
  static STATUS HandleMediaStatus(void*, bool);

  void AddPlayer(CONTEXT_ID, BzAppMediaPlayer*);
  void RemovePlayer(CONTEXT_ID);
  CONTEXT_ID GetContextId(int context_id);
  blaze::Platform::MimeTypeCodecsMap SupportedMediaMimeTypeMap() const {
    return mime_codecs_map_;
  }
  void CleanNativePlayerResource();
  MEDIAPLAYER_CLIENT_HANDLE GetClientHandle() {
    return client_handle_;
  }

 private:
  static void HandleMediaEvent(MEDIAPLAYER_CLIENT_HANDLE,
                               MEDIAPLAYER_NOTIFY_PAYLOAD&);
  BzAppMediaController();
  ~BzAppMediaController();

  bool InitializeNativePlayer();
  void InitSupportedMimeCodecsMap();

  BzAppMediaPlayer* GetPlayer(CONTEXT_ID);
  std::map<CONTEXT_ID, ContextInfo*> player_info_;
  MEDIAPLAYER_CLIENT_HANDLE client_handle_;
  blaze::Platform::MimeTypeCodecsMap mime_codecs_map_;
};
#endif  //  BROWSER_CODE_MEDIA_BZ_APP_MEDIA_PLAYER_CONTROLLER_H_
