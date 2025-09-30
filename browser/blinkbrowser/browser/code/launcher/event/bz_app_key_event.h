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
* File Name        : bz_app_key_event.h
* Author           : Prashant
* Description      : Register blink component for key events
*
***********************************************************************/
#ifndef BROWSER_CODE_LAUNCHER_EVENT_BZ_APP_KEY_EVENT_H_
#define BROWSER_CODE_LAUNCHER_EVENT_BZ_APP_KEY_EVENT_H_

class BzAppKeyHandler {
 public:
  static bool IsKeyConsuming(ULONG key_code);
  static bool SendKey(ULONG key_code, int key_state);
  static bool s_isItvApp;
};
#endif  // BROWSER_CODE_LAUNCHER_EVENT_BZ_APP_KEY_EVENT_H_
