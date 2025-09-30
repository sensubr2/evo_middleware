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
* File Name        : bz_app_event.cpp
* Author           : Prashant
* Description      : Register blink component for key events
*
***********************************************************************/
#include "browser/code/launcher/event/bz_app_event.h"

#include <pthread.h>
#include "browser/include/middleware_headers.h"
#include "browser/code/media/bz_app_media_player_controller.h"
#include "browser/code/launcher/event/bz_app_key_event.h"
#include "browser/code/log/bz_app_debug.h"

// TODO(gopbhat): It should be exported using AppMgr headers
#ifndef EV_SVM_MASK_
#define EV_SVM_MASK_ 0xFFFFFF00UL
#endif

namespace {
STATUS KeyEventSyncHandler(ULONG key_event, void* payload) {
  STATUS status = STATUS_DEFER_DEFAULT;

  if (BzAppKeyHandler::IsKeyConsuming(key_event)) {
    status = OK;
  }
  return status;
}

STATUS SvmSyncHandler(ULONG event, void* payload) {
  STATUS status = STATUS_DEFER_DEFAULT;

  switch (event) {
    case EV_COMPONENT_STATUS:
      // status = handleComponentStatus(payload, TRUE);
      return OK;
      break;
    default:
      break;
  }

  return status;
}

STATUS KeyEventHandler(ULONG key_event, void* payload) {
  STATUS status = STATUS_DEFER_DEFAULT;
  APPMGR_KEY_PAYLOAD* key_payload = static_cast<APPMGR_KEY_PAYLOAD*>(payload);

  if (key_payload) {
    if (BzAppKeyHandler::SendKey(key_event, key_payload->state)) {
      status = OK;
    }
  }
  return status;
}

STATUS SvmHandler(ULONG event, void* payload) {
  STATUS status = STATUS_DEFER_DEFAULT;

  switch (event) {
    case EV_COMPONENT_STATUS:
      /* TODO: as of today no boradcast option with sync handler
         change this status once available */
      status = BzAppMediaController::HandleMediaStatus(payload, FALSE);
      break;
    default:
      break;
  }

  return status;
}

EVENTHDL f_handler_list[] = {
  {EV_KEY,              EV_KEY_MASK,     KeyEventHandler, KeyEventSyncHandler},
  {EV_SERVICE_MONITOR,  EV_SVM_MASK_,    SvmHandler,      SvmSyncHandler},
  {EV_NONE,             EVENT_MASK_NONE, NULL,            NULL}};
}  // namespace

bool BzAppKeyHandler::s_isItvApp = true;

void BzAppEvent::Init(bool isItvApp) {
  BZAPP_FUNC_TRACE0();

#ifdef FEATURE_OVERLAY_APP
  APPMGRPushRunHandlerList(f_handler_list);
#else
  APPMGR_SetHandlerList(f_handler_list);
#endif  // FEATURE_OVERLAY_APP
  // Type of application.
  // TODO(hnavilar): Move this along with App Handler.
  BzAppKeyHandler::s_isItvApp = isItvApp;
}

void BzAppEvent::Finalize() {
  BZAPP_FUNC_TRACE0();

#ifdef FEATURE_OVERLAY_APP
  APPMGRPopRunHandlerList();
#endif
}
