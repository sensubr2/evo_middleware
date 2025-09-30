/**********************************************************************
*
* Copyright (c) Cisco Systems Inc. 2015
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
* File Name        : bz_app_platform.h
* Author           : Anbalagan Rajagopal
* Description      :
*
***********************************************************************/
#ifndef BROWSER_CODE_LAUNCHER_BZ_APP_PLATFORM_H_
#define BROWSER_CODE_LAUNCHER_BZ_APP_PLATFORM_H_

#include "blaze/public/api/event_constants.h"
#include "blaze/public/api/keyboard_codes.h"
#include "blaze/public/api/webview_client.h"
#include "blaze/public/platform/platform.h"
#include "blaze/services/api/virtual_keyboard.h"

#include "browser/code/graphics/bz_app_gfx_client.h"
#include "browser/code/media/bz_app_media_player.h"
#include "browser/code/media/bz_app_media_player_controller.h"

class BzAppPlatform : public blaze::Platform {
 public:
  BzAppPlatform();

  blaze::MediaPlayer* CreateMediaPlayer(
      int player_id, const blaze::URL& url,
      blaze::MediaPlaybackEvents* events);

  blaze::GraphicsClient* GetGraphicsClient();

  blaze::Platform::MimeTypeCodecsMap GetSupportedMediaMimeType() const;

 private:
  blaze::GraphicsClient* graphics_client_;
  BzAppMediaController* media_controller_;
};


#endif  // BROWSER_CODE_LAUNCHER_BZ_APP_PLATFORM_H_
