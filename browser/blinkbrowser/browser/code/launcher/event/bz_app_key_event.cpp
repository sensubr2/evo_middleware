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
* File Name        : bz_app_key_event.cpp
* Author           : Prashant
* Description      : Register blink component for key events
*
***********************************************************************/
#include <stdio.h>
#include "blaze/public/api/keyboard_codes.h"
#include "blaze/public/api/event_loop.h"
#include "blaze/public/api/event_constants.h"
#include "blaze/public/api/web_engine.h"
#include "browser/include/middleware_headers.h"
#include "browser/include/bz_config.h"
#include "browser/code/log/bz_app_debug.h"
#include "browser/code/launcher/event/bz_app_default_keymap.h"
#include "browser/code/launcher/event/bz_app_key_event.h"


namespace blaze {
namespace {

typedef struct _KeyMapper {
  ULONG mw_key;
  KeyboardCode key;
  int unicode;
} KeyMapper;

KeyMapper kKeyMap[] = {BLAZE_APP_DEFAULT_KEY_MAPPING};

}  //  namespace
}  //  namespace blaze

#define BZ_APP_UTIL_ARRAY_SIZE(arrayName) \
  static_cast<int>((sizeof(arrayName) / sizeof(arrayName[0])))

bool BzAppKeyHandler::IsKeyConsuming(ULONG key_code) {
  BZAPP_FUNC_TRACE0();

  bool status = false;
  USHORT key_idx;

  for (key_idx = 0; key_idx < BZ_APP_UTIL_ARRAY_SIZE(blaze::kKeyMap);
       ++key_idx) {
    if (blaze::kKeyMap[key_idx].mw_key == key_code) {
      status = true;
      break;
    }
  }

  return status;
}

bool BzAppKeyHandler::SendKey(ULONG key_code, int key_state) {
  BZAPP_FUNC_TRACE0();

  bool status = false;
  USHORT key_idx = 0;

  for (key_idx = 0; key_idx < BZ_APP_UTIL_ARRAY_SIZE(blaze::kKeyMap);
       ++key_idx) {
    if (blaze::kKeyMap[key_idx].mw_key == key_code) {
      status = true;
      break;
    }
  }

  if (status) {
    if (!BzAppKeyHandler::s_isItvApp) {
      blaze::EventType ev_type = (key_state == APPMGR_KEY_UP)
                                     ? blaze::ET_KEY_RELEASED
                                     : blaze::ET_KEY_PRESSED;
      blaze::WebEngine::Instance()->DispatchKeyEvent(
          ev_type,
          blaze::kKeyMap[key_idx].key,  // KeyBoardCode
          blaze::kKeyMap[key_idx].unicode,
          0);  // flags
    } else {
      // Send Both KEY_PRESS and KEY_RELEASE as in case ITV app, m/w doesnt send
      // those keys
      // Note: Even in case of App type as none, ITV is assumed.

      blaze::WebEngine::Instance()->DispatchKeyEvent(
          blaze::ET_KEY_PRESSED,
          blaze::kKeyMap[key_idx].key,  // KeyBoardCode
          blaze::kKeyMap[key_idx].unicode,
          0);  // flags

      blaze::WebEngine::Instance()->DispatchKeyEvent(
          blaze::ET_KEY_RELEASED,
          blaze::kKeyMap[key_idx].key,  // KeyBoardCode
          blaze::kKeyMap[key_idx].unicode,
          0);  // flags
    }
  }
  return status;
}
