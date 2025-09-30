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
* File Name        : bz_app_gfx_client.cpp
* Author           : Prashant
* Description      : Provides blink graphics client calls
*
***********************************************************************/
#include <stdint.h>
#include <string.h>
#include "xegl.h"
#include "browser/include/middleware_headers.h"
#include "browser/code/bz_app_browser_config.h"
#include "browser/code/graphics/bz_app_gfx_client.h"
#include "browser/code/launcher/event/bz_app_key_event.h"
#include "browser/code/log/bz_app_debug.h"
#include "gfx_clientapi.h"
#include "gfx_clientapi_plane_xegl_stream.h"
#include "gfx_clientapi_plane.h"
#ifdef FEATURE_CMAF_2_0
#include "gfx_clientapi_window.h"
#endif

#ifdef GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS
// GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS == 1 == 50fps == 20 ms.
// GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS == 2 == 25fps == 40 ms.
#define BZ_APP_VSYNC_IN_US \
  (20 * 1000 * GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS)
#else
#define BZ_APP_VSYNC_IN_US (20 * 1000)
#endif

// TODO(prashanth): Rename these
#define EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID (-1)

#ifdef FEATURE_CMAF_2_0
static void GFX_EventCallbackImpl(GFX_WINDOW_EVENT *event) {
  int32_t key_type = 0;

  if (BzAppKeyHandler::s_isItvApp) {
    BzAppKeyHandler::s_isItvApp = false;
  }

  if ((event->type == GFX_EVENT_FP_KEY) || (event->type == GFX_EVENT_IR_KEY)) {
    key_type = (event->e.key.type == GFX_KEY_EVENT_PRESS) ?
                                          APPMGR_KEY_DOWN :
                                          APPMGR_KEY_UP;
    BzAppKeyHandler::SendKey(event->e.key.key_code, key_type);
  }
}
#endif  // FEATURE_CMAF_2_0

BzAppGfxClient::BzAppGfxClient()
    : client_id_(EVO_GRAPHICS_CLIENT_MPF_INVALID_CLIENT_ID),
      plane_handle_(NULL),
      initialised_(false) {
  const char* vsync_int_str = getenv("BZ_APP_VSYNC_IN_US");
  vsync_interval_us_ = vsync_int_str ? atoi(vsync_int_str) : BZ_APP_VSYNC_IN_US;
}

BzAppGfxClient::~BzAppGfxClient() {}

BzAppGfxClient& BzAppGfxClient::Get() {
  static BzAppGfxClient* gfxClient = new BzAppGfxClient();
  return *gfxClient;
}

void BzAppGfxClient::Initialize() {
  BZAPP_FUNC_TRACE0();
  int status = CLIENT_ERROR_OK;
  GraphicsClientParams client_params;

  if (!initialised_) {
    // Temorovarily call xegl directly, it has to be exposed via GFX Client
    // which has some dependecy. Until the GFX API is implemented, we will have
    // egl call directly.
    if (!xeglInitialise()) {
      BZAPP_ERR() << "xeglInitialize Failed!!!";
    }

    client_params.handle = -1;
    client_params.pf_allocate = malloc;
    client_params.pf_free = free;

    status = GFX_createClient(&client_params, &client_id_);
    if (status == CLIENT_ERROR_OK) {
      initialised_ = true;
    } else {
      BZAPP_ERR() << "GFX_createClient status : [" << status << "]";
    }
  }
}

EGLSurface BzAppGfxClient::eglCreateWindowSurface(EGLDisplay display,
                                                  EGLConfig config,
                                                  EGLNativeWindowType window,
                                                  const EGLint* attrib) {
  BZAPP_FUNC_TRACE0();

  int status = CLIENT_ERROR_OK;
  GFXPlaneParams gfx_input_plane_params;
  GFXPlaneDescription gfx_plane_desc;
  uint16_t width = 0, height = 0;
  EGLSurface surface = EGL_NO_SURFACE;
#ifdef FEATURE_CMAF_2_0
  GFXWindowCreateParam window_params;
#endif  // FEATURE_CMAF_2_0

  memset(&gfx_input_plane_params, 0, sizeof(GFXPlaneParams));
  memset(&gfx_plane_desc, 0, sizeof(GFXPlaneDescription));
  PlatformScreenResolution(&width, &height);

  const EGLint producerAttr[] = {EGL_WIDTH, width, EGL_HEIGHT, height,
                                 EGL_NONE};

  // TODO(prashanth) some of the values are hardcoded, get the data from
  // platform instead
  gfx_input_plane_params.type = GFX_IPC_PLANE_TYPE_XEGL_STREAM_SURFACE;
  gfx_input_plane_params.u.xeglStreamParams.area.x = 0;
  gfx_input_plane_params.u.xeglStreamParams.area.y = 0;
  gfx_input_plane_params.u.xeglStreamParams.area.width = width;
  gfx_input_plane_params.u.xeglStreamParams.area.height = height;
  gfx_input_plane_params.u.xeglStreamParams.zOrder = 100;
  gfx_input_plane_params.u.xeglStreamParams.eglDisplay = display;
  gfx_input_plane_params.u.xeglStreamParams.eglConfig = config;
  gfx_input_plane_params.u.xeglStreamParams.eglSurfaceAttrib = producerAttr;

  status = GFX_createPlane(client_id_,
                           &gfx_input_plane_params,  // display and surface prop
                           &plane_handle_,
                           &gfx_plane_desc);  // prop of producer surface
  if (status == CLIENT_ERROR_OK) {
    surface = gfx_plane_desc.u.eglSurfaceInfo.eglSurface;
#ifdef FEATURE_CMAF_2_0
    window_params.event_callback = GFX_EventCallbackImpl;
    window_params.plane_handle = plane_handle_;
    status = GFX_createWindow(client_id_, &window_params);
    if (status == CLIENT_ERROR_OK) {
      BZAPP_LOG() << "GFX_createWindow status : [" << status << "]";
    }
#endif  // FEATURE_CMAF_2_0
  } else {
    BZAPP_LOG() << "GFX_createPlane status : [" << status << "]";
  }

  // Show the window if ShowWindow() is called and surface is created later
  if (visibility_) {
    status = GFX_showPlane(client_id_, plane_handle_);
    if (status != CLIENT_ERROR_OK) {
      BZAPP_ERR() << "GFX_showPlane status : [" << status << "]";
    }
  }

  return surface;
}

void BzAppGfxClient::HideWindow() {
  BZAPP_FUNC_TRACE0();

  // Update the visibility status and return if the plane is not created
  visibility_ = false;

  if (plane_handle_ == NULL) {
    return;
  }

  int status = CLIENT_ERROR_OK;
#ifdef FEATURE_CMAF_2_0
  status = GFX_hideWindow(client_id_);
  if (status != CLIENT_ERROR_OK)
    BZAPP_ERR() << "GFX_hideWindow status : [" << status << "]";
#else
  status = GFX_hidePlane(client_id_, plane_handle_);
  if (status != CLIENT_ERROR_OK)
    BZAPP_ERR() << "GFX_hidePlane status : [" << status << "]";
#endif
}

void BzAppGfxClient::ShowWindow() {
  BZAPP_FUNC_TRACE0();

  // Update the visibility status and return if the plane is not created
  visibility_ = true;

  if (plane_handle_ == NULL) {
    return;
  }

  int status = CLIENT_ERROR_OK;
#ifdef FEATURE_CMAF_2_0
  status = GFX_showWindow(client_id_);
  if (status != CLIENT_ERROR_OK)
    BZAPP_ERR() << "GFX_showWindow status : [" << status << "]";
#else
  status = GFX_showPlane(client_id_, plane_handle_);
  if (status != CLIENT_ERROR_OK)
    BZAPP_ERR() << "GFX_showPlane status : [" << status << "]";
#endif  // FEATURE_CMAF_2_0
}

bool BzAppGfxClient::GetWindowVisibility() {
  BZAPP_FUNC_TRACE0();
  return visibility_;
}

void BzAppGfxClient::PlatformScreenResolution(uint16_t* width,
                                              uint16_t* height) {
  BZAPP_FUNC_TRACE0();

#ifdef FEATURE_CMAF_2_0
  BzAppBrowserConfig::GetGraphicsResolution(width, height);
#else
  STATUS status = ERROR;
  // TODO(prashanth) handle FEATURE_OVERLAY_APP scenario
  status = APPMGR_GetCurrentOSDWidth(width);
  if (status != OK)
    BZAPP_ERR() << "APPMGR_GetCurrentOSDWidth status : [" << status << "]";

  status = APPMGR_GetCurrentOSDHeight(height);
  if (status != OK)
    BZAPP_ERR() << "APPMGR_GetCurrentOSDHeight status : " << status << "]";
#endif  // FEATURE_CMAF_2_0
}
