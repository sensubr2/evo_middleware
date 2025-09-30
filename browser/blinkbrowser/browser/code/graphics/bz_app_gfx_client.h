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
*material.
*
***********************************************************************
*
* Project Name     : blink
* Task/Module Name :
* File Name        : bz_app_gfx_client.h
* Author           : Prashant
* Description      : Provides blink graphics client calls
*
***********************************************************************/
#ifndef BROWSER_CODE_GRAPHICS_BZ_APP_GFX_CLIENT_H_
#define BROWSER_CODE_GRAPHICS_BZ_APP_GFX_CLIENT_H_

#include "blaze/public/platform/graphics_client.h"

class BzAppGfxClient : public blaze::GraphicsClient {
 public:
  static BzAppGfxClient& Get();

  EGLSurface eglCreateWindowSurface(EGLDisplay display, EGLConfig config,
                                    EGLNativeWindowType window,
                                    const EGLint* attrib_list);

  void Initialize();
  void HideWindow();
  void ShowWindow();
  bool GetWindowVisibility();
  void PlatformScreenResolution(uint16_t* width, uint16_t* height);

  // Get the time of the most recent screen refresh, along with the time
  // between consecutive refreshes.

  virtual VSyncParam GetVSyncParameters() {
    return VSyncParam(1000,  // Last vsync occured
                      vsync_interval_us_);
  }

 private:
  BzAppGfxClient();
  ~BzAppGfxClient();
  int client_id_;
  void* plane_handle_;
  bool initialised_;
  bool visibility_;
  int64_t vsync_interval_us_;
};
#endif  // BROWSER_CODE_GRAPHICS_BZ_APP_GFX_CLIENT_H_
