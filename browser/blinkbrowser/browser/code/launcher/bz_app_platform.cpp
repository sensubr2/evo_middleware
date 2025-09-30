/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2016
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
* File Name        : bz_app_webview.cpp
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#include "browser/code/launcher/bz_app_webview_client.h"

#include "browser/include/middleware_headers.h"
#include "browser/code/bz_app_browser_config.h"
#include "browser/code/error_page/bz_app_error_page.h"
#include "browser/code/launcher/bz_app_launcher.h"
#include "browser/code/launcher/bz_app_platform.h"
#include "browser/code/log/bz_app_debug.h"

#include "blaze/public/api/webview.h"

BzAppPlatform::BzAppPlatform() {}

// New |MediaPlayer| instance has to be created
// for each call to this method.
blaze::MediaPlayer* BzAppPlatform::CreateMediaPlayer(
      int player_id, const blaze::URL& url,
      blaze::MediaPlaybackEvents* events) {
  blaze::MediaPlayer* player = NULL;
  if (media_controller_)
    player = static_cast<blaze::MediaPlayer*>(
           new BzAppMediaPlayer(player_id, url, events));
  return player;
}

// Create a single-ton instance of |GraphicsClient|.
blaze::GraphicsClient* BzAppPlatform::GetGraphicsClient() {
  return &BzAppGfxClient::Get();
}

blaze::Platform::MimeTypeCodecsMap BzAppPlatform::
                             GetSupportedMediaMimeType() const {
  return BzAppMediaController::GetInstance()->SupportedMediaMimeTypeMap();
}

