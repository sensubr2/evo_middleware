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
 *  File Name           :  bz_app_media_player.h
 *  Author              :  Harisha / Maheshwari
 *
 *  Description         :
 *
 ******************************************************************************/
#ifndef BROWSER_CODE_MEDIA_BZ_APP_MEDIA_PLAYER_H_
#define BROWSER_CODE_MEDIA_BZ_APP_MEDIA_PLAYER_H_

#include <string>

#include "blaze/public/platform/media_player.h"
#include "blaze/public/api/rect.h"
#include "blaze/public/api/url.h"

#include "browser/code/media/bz_app_media_player_controller.h"

namespace blaze {
class MediaPlaybackEvents;
}

// TODO(hnavilar) GetVolume
// Requirment need to be discussed.
class BzAppMediaPlayer final : public blaze::MediaPlayer {
 public:
  // This will be extended as more Video planes starts coming in
  BzAppMediaPlayer(int player_id, const blaze::URL& url,
                   blaze::MediaPlaybackEvents* events);
  ~BzAppMediaPlayer() override;

  bool CanPause() override;
  bool CanSeekBackward() override;
  bool CanSeekForward() override;
  double GetCurrentTime() override;
  double GetDuration() override;

  blaze::URL GetFirstPartyForCookies() override;
  blaze::URL GetUrl() override;

  int GetVideoHeight() override;
  int GetVideoWidth() override;
  bool IsPlayerReady() override;
  bool IsPlaying() override;
  void Pause(bool is_media_related_action) override;
  void Release() override;
  void Start() override;
  void SeekTo(double timestamp) override;
  void SetRate(double rate) override;
  void SetVideoSurfaceArea(bool is_request, const blaze::Rect& Rect) override;
  void SetVolume(double volume) override;
  // Media Events
  void HandleMediaEvents(MEDIAPLAYER_NOTIFY_PAYLOAD&);
  // Component Status change events
  bool HandleMediaStatusUpdate(void* status);
  MEDIAPLAYER_SESSION_HANDLE GetSessionId();
  void StopSession();

 private:
  void DispatchMetaDataChanged();
  void HandlePlayStateChange();
  void PauseSession();
  void ResumeSession();
  std::string SanitizeUrl();
  void StartSession();
  void UpdateDuration();
  std::string GetCurrentDvbUrl();
  void UpdateState(MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA);
  void UpdatePosition(MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA);
  void UpdateSpeed(int speed);
  void UpdateNetworkState(bool state);
  // Helper function to update the Error state and send event to  App
  void UpdateErrorState(int err);
  void GetPlayerConfigurations(MEDIAPLAYER_START_PARAM* start_param) const;

  int player_state_;
  int player_error_;

  // Properties
  blaze::URL url_;
  double duration_;
  double playback_rate_;
  MEDIAPLAYER_POSITION player_position_;

  // M/W handles
  CONTEXT_ID context_id_;
  MEDIAPLAYER_SESSION_HANDLE session_id_;

  // From renderer
  int player_id_;
  // Displayed Video size
  blaze::Rect rect_;
  // Actual video size
  blaze::Rect video_size_;

  // Store where this is dispalying
  WindowType video_window_;
};
#endif  //  BROWSER_CODE_MEDIA_BZ_APP_MEDIA_PLAYER_H_
