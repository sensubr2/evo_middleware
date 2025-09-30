/*****************************************************************************
 *  Copyright (c) 2014  : Cisco Systems.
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
 *  File Name           :  bz_app_media_player_controller.cpp
 *  Author              :  Harisha / Maheshwari
 *
 *  Description         :
 *
 ******************************************************************************/
#include <map>
#include <vector>
#include <string>
#include "blaze/public/api/event_loop.h"
#include "blaze/public/api/web_engine.h"
#include "browser/code/media/bz_app_media_player_controller.h"
#include "browser/code/media/bz_app_media_player.h"
#include "browser/code/log/bz_app_debug.h"
#include "browser/include/bz_config.h"

BzAppMediaController::BzAppMediaController() {
  BZAPP_FUNC_TRACE0();
  InitializeNativePlayer();
  InitSupportedMimeCodecsMap();
}

BzAppMediaController::~BzAppMediaController() {
  // Since its a singleton instance and never deleted in life cycle,
  // nothing needs to be done.!!
  BZAPP_FUNC_TRACE0();
}

BzAppMediaController* BzAppMediaController::GetInstance() {
  BZAPP_FUNC_TRACE0();
  static BzAppMediaController* mediaController;
  if (!mediaController) {
    mediaController = new BzAppMediaController;
  }
  return mediaController;
}

blaze::MediaPlayer* BzAppMediaController::CreateMediaPlayer(
    int player_id, const blaze::URL& url, blaze::MediaPlaybackEvents* events) {
  BZAPP_FUNC_TRACE0();

  BZAPP_LOG() << "Created " << player_id << " " << url << " " << events << ""
              << " ";
  return new BzAppMediaPlayer(player_id, url, events);
}

CONTEXT_ID BzAppMediaController::GetContextId(int WindowType) {
  BZAPP_FUNC_TRACE0();

  CONTEXT_ID contextId = INVALID_CONTEXT_ID;
  std::map<CONTEXT_ID, ContextInfo*>::iterator it;

  for (it = player_info_.begin(); it != player_info_.end(); it++) {
    if ((it->second)->window_type_ == WindowType) {
      contextId = it->first;
      break;
    }
  }
  return contextId;
}

void BzAppMediaController::NativePlayerCallback(
    MEDIAPLAYER_CLIENT_HANDLE clientHandle,
    MEDIAPLAYER_NOTIFY_PAYLOAD* payload) {
  BZAPP_FUNC_TRACE0();
  if (payload) {
    MEDIAPLAYER_NOTIFY_PAYLOAD localPayload = *payload;
    blaze::WebEngine::Instance()->GetUIEventLoop()->PostTask(
        std::bind(&BzAppMediaController::HandleMediaEvent, clientHandle,
                    localPayload),
        true);
  }
}

void BzAppMediaController::AddPlayer(CONTEXT_ID contextId,
                                     BzAppMediaPlayer* player) {
  BZAPP_FUNC_TRACE0();

  std::map<CONTEXT_ID, ContextInfo*>::iterator it;
  it = player_info_.find(contextId);
  // The player context is deleted by the upper layer.
  // Hence we maintain only player which are associated with Native player.
  if (it != player_info_.end()) {
    (it->second)->player = player;
  } else {
    BZAPP_ERR() << "Invalid contextId [" << contextId << "]";
  }
}

void BzAppMediaController::RemovePlayer(CONTEXT_ID contextId) {
  BZAPP_FUNC_TRACE0();
  std::map<CONTEXT_ID, ContextInfo*>::iterator it;
  it = player_info_.find(contextId);
  if (it != player_info_.end()) {
    (it->second)->player = NULL;
    BZAPP_LOG() << "Removed Player Contextid [" << contextId << "] mapping";
  } else {
    BZAPP_ERR() << "Context ID is not valid[" << contextId << "]";
  }
}

STATUS BzAppMediaController::HandleMediaStatus(void* payload, bool isSync) {
  // FIXME(hnavilar): We get only PAYLOAD with XCONNECTION detail,
  // there is no direct mapping from Xconnetion to SessionID.
  // Hence send the status to all MediaPlayers
  BZAPP_FUNC_TRACE0();
  STATUS status = STATUS_DEFER_DEFAULT;
  BzAppMediaController* controller = BzAppMediaController::GetInstance();
  std::map<CONTEXT_ID, ContextInfo*>::iterator it;
  for (it = controller->player_info_.begin();
       it != controller->player_info_.end(); it++) {
    BzAppMediaPlayer* player = (it->second)->player;
    if (player) {
      player->HandleMediaStatusUpdate(payload);
      status = OK;
      BZAPP_LOG() << "Mediastatus handled";
    }
  }
  return status;
}

void BzAppMediaController::HandleMediaEvent(
    MEDIAPLAYER_CLIENT_HANDLE clientHandle,
    MEDIAPLAYER_NOTIFY_PAYLOAD& payload) {
  BZAPP_FUNC_TRACE0();
  BzAppMediaController* controller = BzAppMediaController::GetInstance();

  // Filter events meant for existing client handle
  if (clientHandle == controller->client_handle_) {
    BzAppMediaPlayer* player = controller->GetPlayer(payload.context_id);
    if (player)
      player->HandleMediaEvents(payload);
  } else {
    BZAPP_LOG() << "Platform Not initialzied";
  }
}

/* ***************************************
 *  Private methods
 *  **************************************/

bool BzAppMediaController::InitializeNativePlayer() {
  BZAPP_FUNC_TRACE0();
  STATUS status = ERROR;

  status = ENGAPIMEDIAPLAYERRegisterClient(
      const_cast<char*>("BLAZE"), BzAppMediaController::NativePlayerCallback,
      &client_handle_);
  BZAPP_LOG() << "ENGAPIMEDIAPLAYERRegisterClient status [" << status << "]";
  if (status == OK) {
    USHORT num_contexts = 0;
    MEDIAPLAYER_CONTEXT_INFO platform_context[EPGE_MAX_NUMBER_OF_CONTEXTS];
    status =
        ENGAPIMEDIAPLAYERGetContextInfoList(platform_context, &num_contexts);
    BZAPP_LOG() << "ENGAPIMEDIAPLAYERGetContextInfoList status [" << status
                << "], num_contexts [" << num_contexts << "]";
    if (status == OK && num_contexts != 0) {
      for (int loopCount = 0; loopCount < num_contexts; ++loopCount) {
        BZAPP_LOG() << "BzAppMediaPlayerFactory: contextId ["
                    << platform_context[loopCount].context_id << "], isMain ["
                    << platform_context[loopCount].is_primary_context << "]";
        ContextInfo* ctxInfo = new ContextInfo();
        if (platform_context[loopCount].is_primary_context == TRUE)
          ctxInfo->window_type_ = MainWindow;
        else
          ctxInfo->window_type_ = SubWindow;
        typedef std::map<CONTEXT_ID, ContextInfo*> context_info_map;
        player_info_.insert(context_info_map::value_type(
            platform_context[loopCount].context_id, ctxInfo));
      }
    }
  }
  return (status == OK);
}

BzAppMediaPlayer* BzAppMediaController::GetPlayer(CONTEXT_ID contextId) {
  BZAPP_FUNC_TRACE0();
  BzAppMediaPlayer* player = NULL;
  std::map<CONTEXT_ID, ContextInfo*>::iterator it;

  it = player_info_.find(contextId);
  if (it != player_info_.end()) {
    player = (it->second)->player;
  }
  return player;
}
void BzAppMediaController::InitSupportedMimeCodecsMap() {
  using MediaMimeCodecsVector = std::vector<std::vector<std::string>>;
  const MediaMimeCodecsVector mime_config = {
      BZ_BROWSER_SUPPORTED_MEDIA_MIME_CODECS};

  for (const auto& mime : mime_config) {
    blaze::Platform::CodecSet codec_set(++mime.begin(), mime.end());
    mime_codecs_map_[mime[0]] = codec_set;
  }
}

void BzAppMediaController::CleanNativePlayerResource() {
  BZAPP_FUNC_TRACE0();

  // TODO(prashanth): consider case for Pip also in future.
  CONTEXT_ID context_id = GetContextId(MainWindow);
  BzAppMediaPlayer* player = GetPlayer(context_id);

  if (player) {
    // This was added due to for http content playback we are not going
    // through the streamstate module, so while exiting browser epg may
    // immediately try to tune to some service, but streamstate may be in
    // undefined state, as it doesn't know about http session is on. So to avoid
    // any undefined behaviour we clean up the resources with native player. And
    // then call APPMGRHideComplete.
    player->StopSession();
  }
}
