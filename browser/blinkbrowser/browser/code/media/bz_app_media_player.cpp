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
 *  File Name           :  bz_app_media_player.cpp
 *  Author              :  Harisha / Maheshwari
 *
 *  Description         :
 *
 *****************************************************************************/
#include <stdint.h>
#include <string.h>
#include <locale>
#include <sstream>
#include <limits>
#include <map>
#include <string>
// blaze header files
#include "blaze/public/api/web_engine.h"
#include "blaze/public/api/media_playback_events.h"
#include "blaze/public/api/event_loop.h"
// browser header files
#include "browser/code/media/bz_app_media_player.h"
#include "browser/code/log/bz_app_debug.h"
#include "browser/code/media/bz_app_media_player_controller.h"
#include "browser/code/graphics/bz_app_gfx_client.h"

#define DVB_URL_PREFIX ("dvb://")
#define DVB_URL_SCHEME ("dvb")
// TODO(prashanth): In case of unified content identifier, dvb url will
// be LSL:DVB:// , this is temporary declaration. Once we move session
// destruction logic to AppEngine. We should remove this.
#define DVB_URL_SCHEME_2 ("lsl")
#define HTTP_URL_SCHEME ("http")
#define LOCALHOST ("localhost")
#define MEDIA_CONTENT_SERVICE ("/content")
#define MEDIA_CONTENT_URI_QUERYSTRING_PARAM ("uri")
#define DVB_CURRENT_SERVICE_IDENTIFIER ("current")

#define EVO_MEDIAPLAYER_MAX_URL_LENGTH MEDIAPLAYER_MAX_URL_LENGTH
#define PAUSE_SPEED (0)
#define SPEED_CONVERSION_MULTIPLIER (1000)
#define POSITION_CONVERSION_MULTIPLIER (1000)
#define VOLUME_CONVERSION_MULTIPLIER (100.0)
#define TIME_CONVERSION_DIVISOR (1000.0f)
// LocalFunctions
static void PrintUrlDetails(blaze::URL url);
static void PrintState(int player_state);

BzAppMediaPlayer::BzAppMediaPlayer(int player_id, const blaze::URL& url,
                                   blaze::MediaPlaybackEvents* events)
    : blaze::MediaPlayer(player_id, events),
      player_state_(MEDIAPLAYER_STATE_PLAY_STOPPED),
      url_(url),
      duration_(0.0),
      playback_rate_(1.0),
      context_id_(INVALID_CONTEXT_ID),
      session_id_(INVALID_SESSION_ID),
      player_id_(player_id),
      rect_() {
  BZAPP_FUNC_TRACE0();
  // For DVB the playback is expected to start immediately, how ever for
  // non DVB url type the playback should be initiated explicity , hence
  // pauseSession () is called. In non-PVR case calling pauseSession is not
  // an issue. This need to be fixed later.
  StartSession();
}

BzAppMediaPlayer::~BzAppMediaPlayer() {
  BZAPP_FUNC_TRACE0();
  Release();
}

bool BzAppMediaPlayer::CanPause() {
  BZAPP_FUNC_TRACE0();
  return true;
}

bool BzAppMediaPlayer::CanSeekBackward() {
  BZAPP_FUNC_TRACE0();
  return true;
}

bool BzAppMediaPlayer::CanSeekForward() {
  BZAPP_FUNC_TRACE0();
  return true;
}

double BzAppMediaPlayer::GetCurrentTime() {
  BZAPP_FUNC_TRACE0();

  double position = 0.0f;
  STATUS status = ERROR;
  LONG time = 0;
  if (player_state_ != MEDIAPLAYER_STATE_PLAY_STOPPED &&
      player_position_ == MEDIAPLAYER_POSITION_EOF) {
    // To indentify end of playback WebKit will check
    // currentTime >= duration. Last time updated by MW is few
    // milliseconds lesser than duration. So identify the end of the
    // playback in our layer itself and return duration as current time
    // TODO(taken_from_webkit): Check if this can be fixed in MW
    position = duration_;
    BZAPP_LOG() << "Playback in End state, Setting Duration"
                << " as Position [" << position << "]";
  } else {
    status = ENGAPIMEDIAPLAYERGetPosition(session_id_, &time);
    BZAPP_LOG() << "ENGAPIMEDIAPLAYERGetPosition: status[" << status << "]";
    if (status == OK) {
      position = time / TIME_CONVERSION_DIVISOR;
    }
  }
  if (position > duration_ + 1) {
    // TODO(taken_from_webkit) : hack for XTV problem of returning
    // junk valuesduring the start. If we return junk values, then
    // WebKit will pause the playback assuming that play has ended
    position = 0.0f;
  }
  BZAPP_LOG() << "BzAppMediaPlayer::currentTime: position [" << position << "]";
  return position;
}

double BzAppMediaPlayer::GetDuration() {
  BZAPP_FUNC_TRACE0();

  double duration = std::numeric_limits<double>::infinity();
  ULONG time = 0;
  STATUS status = ERROR;
  if (player_state_ != MEDIAPLAYER_STATE_PLAY_STOPPED) {
    status = ENGAPIMEDIAPLAYERGetContentDuration(session_id_, &time);
    BZAPP_LOG() << "ENGAPIMEDIAPLAYERGetContentDuration: status[" << status
                << "]";
    if (status == OK && time != 0)
      duration = time / TIME_CONVERSION_DIVISOR;
  }
  // TODO(hnavilar): should we check for Zero and convert to Infinity?
  BZAPP_LOG() << "Duration [" << duration << "]";
  return duration;
}

blaze::URL BzAppMediaPlayer::GetFirstPartyForCookies() {
  BZAPP_FUNC_TRACE0();
  return blaze::URL();
}

blaze::URL BzAppMediaPlayer::GetUrl() {
  BZAPP_FUNC_TRACE0();
  return url_;
}

int BzAppMediaPlayer::GetVideoHeight() {
  BZAPP_FUNC_TRACE0();
  return video_size_.height_;
}

int BzAppMediaPlayer::GetVideoWidth() {
  BZAPP_FUNC_TRACE0();
  return video_size_.width_;
}

bool BzAppMediaPlayer::IsPlayerReady() {
  BZAPP_FUNC_TRACE0();
  return true;
}

bool BzAppMediaPlayer::IsPlaying() {
  BZAPP_FUNC_TRACE0();
  return true;
}

void BzAppMediaPlayer::Pause(bool is_media_related_action) {
  BZAPP_FUNC_TRACE0();

  if (player_state_ != MEDIAPLAYER_STATE_PLAY_STOPPED &&
      player_state_ != MEDIAPLAYER_STATE_PAUSE) {
    PauseSession();
  }

  BZAPP_LOG() << "Player State [" << player_state_ << "]";
}

void BzAppMediaPlayer::Release() {
  BZAPP_FUNC_TRACE0();
  StopSession();
}

void BzAppMediaPlayer::Start() {
  BZAPP_FUNC_TRACE0();

  BZAPP_LOG() << "BzAppMediaPlayer::Start CurrentPlayer State is :"
              << player_state_ << "]";
  // Just to make sure all the states are considered
  // "switch" statement is added.
  BZAPP_LOG() << "BzAppMediaPlayer::Start CurrentPlayer State is :"
              << player_state_ << "]";
  switch (player_state_) {
    case MEDIAPLAYER_STATE_PLAY_STOPPED:
      StartSession();
      break;

    case MEDIAPLAYER_STATE_PAUSE:
      ResumeSession();
      player_state_ = MEDIAPLAYER_STATE_PLAY_STARTED;
      break;

    case MEDIAPLAYER_STATE_BUFFERING:
    case MEDIAPLAYER_STATE_PLAY_STOPPING:
    case MEDIAPLAYER_STATE_ERROR:
      // FIXME:(hnavilar) handle properly in Error/ Finished case
      break;
  }
}

void BzAppMediaPlayer::SeekTo(double timestamp) {
  BZAPP_FUNC_TRACE0();

  STATUS status = ERROR;
  MEDIAPLAYER_OFFSET origin = XPOSITION_OFFSET_START;
  status = ENGAPIMEDIAPLAYERSetPosition(
      session_id_, origin, timestamp * POSITION_CONVERSION_MULTIPLIER);
  BZAPP_LOG() << "ENGAPIMEDIAPLAYERSetPosition: Status [" << status << "]";
  if (status == OK)
    manager()->OnSeekComplete(player_id_, timestamp);
}

void BzAppMediaPlayer::SetRate(double rate) {
  BZAPP_FUNC_TRACE0();

  STATUS status = ERROR;
  // TODO(prashanth): handle Infinity and NaN case
  BZAPP_LOG() << "current Playback rate : [" << playback_rate_ << "]"
              << "New playback rate [" << rate << "]";
  status = ENGAPIMEDIAPLAYERSetSpeed(session_id_,
                                     rate * SPEED_CONVERSION_MULTIPLIER);
  BZAPP_LOG() << "ENGAPIMEDIAPLAYERSetSpeed status =[" << status << "]";
  if (status == OK)
    playback_rate_ = rate;
}

void BzAppMediaPlayer::SetVideoSurfaceArea(bool is_request,
                                           const blaze::Rect& rect) {
  BZAPP_FUNC_TRACE0();

  BZAPP_LOG() << "Output Window: rect[" << rect << "]";
  if (rect_ != rect) {
    STATUS status;
    rect_ = rect;
    if (rect_ == video_size_) {
      // Let the full screen mode to be handled by the core based on the
      //  video mode & Aspect reation settings
      BZAPP_LOG() << "output Rect is equal to OSD width";
      ENGAPISystemEnableIOVideoWindows(FALSE, FALSE);
    } else {
      status = ENGAPISystemSetOutputVideoWindow(rect.x_, rect.y_, rect.width_,
                                                rect.height_);
      BZAPP_LOG() << "ENGAPISystemSetOutputVideoWindow: status[" << status
                  << "]";
      status = ENGAPISystemEnableIOVideoWindows(FALSE, TRUE);
      BZAPP_LOG() << "ENGAPISystemEnableIOVideoWindows: status[" << status
                  << "]";
    }
  }
}

void BzAppMediaPlayer::SetVolume(double volume) {
  BZAPP_FUNC_TRACE0();

  STATUS status = ERROR;
  BZAPP_LOG() << "Volume [" << volume << "]";
  status = ENGAPIStorageSetAudioVolume(
      static_cast<USHORT>(volume * VOLUME_CONVERSION_MULTIPLIER), FALSE);
  BZAPP_LOG() << "ENGAPIStorageSetAudioVolume error - status =[" << status
              << "]";
}

void BzAppMediaPlayer::HandleMediaEvents(MEDIAPLAYER_NOTIFY_PAYLOAD& payload) {
  BZAPP_FUNC_TRACE0();
  BZAPP_LOG() << "Received media event [" << payload.event_type << "]";
  if (session_id_ == payload.session_handle) {
    switch (payload.event_type) {
      case MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE:
        UpdateState(payload.event_payload.state_change_data);
        break;
      case MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE:
        UpdatePosition(payload.event_payload.position_change_data);
        break;
      case MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE:
        UpdateSpeed(payload.event_payload.speed_change_data.speed);
        break;
      case MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE:
        UpdateNetworkState(payload.event_payload.network_status.connected);
        break;
      default:
        BZAPP_LOG() << "Unknown State";
        break;
    }
  } else {
    BZAPP_LOG() << "Session IDs are not matching!!"
                << "Current Session ID [" << session_id_
                << "] Event Session id [" << payload.session_handle << "]";
  }
}

bool BzAppMediaPlayer::HandleMediaStatusUpdate(void* payload) {
  BZAPP_FUNC_TRACE0();

  PL_COMPONENT_STATUS* pl = static_cast<PL_COMPONENT_STATUS*>(payload);
  bool status = false;
  // TODO(hnavilar) : Currently handle only for Video. When requred
  // handle for other cases also.
  if (pl && (pl->component == CT_VIDEO) && (pl->status == CS_RUNNING)) {
    BZAPP_LOG() << "Component [" << pl->component << "] Status [" << pl->status
                << "]";
    blaze::WebEngine::Instance()->GetUIEventLoop()->PostTask(
        std::bind(&BzAppMediaPlayer::DispatchMetaDataChanged, this), true);
    status = true;
  }
  return status;
}

void BzAppMediaPlayer::DispatchMetaDataChanged() {
  BZAPP_FUNC_TRACE0();

  double duration = GetDuration();
  BZAPP_LOG() << "Updated with New duration [" << duration << "]";
  duration_ = duration;
  manager()->OnMediaMetadataChanged(player_id_, duration_, video_size_.width_,
                                    video_size_.height_, true);
}

void BzAppMediaPlayer::PauseSession() {
  BZAPP_FUNC_TRACE0();

  STATUS status = ERROR;

  BZAPP_LOG() << "Session ID [" << session_id_ << "]";

  status = ENGAPIMEDIAPLAYERSetSpeed(session_id_, PAUSE_SPEED);

  BZAPP_LOG() << "ENGAPIMEDIAPLAYERSetSpeed Status [" << status << "[";
}

void BzAppMediaPlayer::ResumeSession() {
  BZAPP_FUNC_TRACE0();

  STATUS status = ERROR;
  status = ENGAPIMEDIAPLAYERSetSpeed(
      session_id_, playback_rate_ * SPEED_CONVERSION_MULTIPLIER);
  BZAPP_LOG() << "ENGAPIMEDIAPLAYERSetSpeed Status [" << status << "]";
}

// Helper function just print the details of URL
static void PrintUrlDetails(blaze::URL url) {
  std::map<std::string, std::string> queryList = url.GetParsedQuery();
  BZAPP_LOG() << "Full URL:" << url;
  BZAPP_LOG() << "scheme[" << url.scheme() << "] hasquery[" << url.has_query()
              << "] hasfragment[" << url.has_ref() << "] host[" << url.host()
              << "] path[" << url.path() << "] QuerySize[" << queryList.size()
              << "]";

  BZAPP_LOG() << "key[" << MEDIA_CONTENT_URI_QUERYSTRING_PARAM << "] value["
              << queryList["uri"] << "]";
}

// This function "Sanitizes" the URL, as per the SPEC. URL contains where
// the Video should be played (Main window, sub window..). Also URL can
// be http:// to overcome security issue of multiple domains. As of now
// lower layer doesnt handle all these complexity. Hence taken care here
//
// In case of DVB URL:
// if url is dvb://XX.XX.XX?param=true&param1=false
// then new URL should be dvb://XX.XX.XX
// TODO(prashanth) :  host we are getting NULL and path we are getting as
// //dvb_triplet, this need to be handled.
//
// In case of HTTP:// URL:
// URL Sanitization required for the below formats
// 1. Binding Video tag to current content:
// 2. Linear TV Service Selection
// http://localhost/content?uri=current
// http://localhost/content?uri=
// dvb://<original_network_id>.<transport_stream_id>.<service_id>
//
// TODO(hnavilar): This has to be changed once there is proper
// mechanism for recognizing the Video Window. Currently
// "bindToMain=false" only leads to Sub otherwise, all other cases
// it will be routed to "main window only"

std::string BzAppMediaPlayer::SanitizeUrl() {
  BZAPP_FUNC_TRACE0();

  std::string sanitized_url;
  // Check if the URL is within the size limits accepted.
  BZAPP_LOG() << "URL size [" << url_.spec().length() + 1 << "]";
  std::map<std::string, std::string> queryList = url_.GetParsedQuery();
  if ((url_.spec().length() + 1) <= EVO_MEDIAPLAYER_MAX_URL_LENGTH) {
    blaze::URL content_url = url_;
    PrintUrlDetails(content_url);

    // Check which video window to bind
    if (!content_url.has_query()) {
      video_window_ = MainWindow;
    } else {
      if (queryList["bindToMain"] == std::string("false"))
        video_window_ = SubWindow;
      else
        video_window_ = MainWindow;
    }
    if ((content_url.SchemeIs(DVB_URL_SCHEME)) &&
        (content_url.has_query() || content_url.has_ref())) {
      // It is a DVB URL, remove anything after the dvb triplet,
      sanitized_url = std::string(DVB_URL_PREFIX) + content_url.host();
    } else if (content_url.SchemeIs(HTTP_URL_SCHEME) &&
               content_url.host() == LOCALHOST &&
               content_url.path() == MEDIA_CONTENT_SERVICE &&
               content_url.has_query() && queryList.size() &&
               queryList.count(
                   std::string(MEDIA_CONTENT_URI_QUERYSTRING_PARAM)) > 0) {
      if (queryList["uri"] == std::string(DVB_CURRENT_SERVICE_IDENTIFIER)) {
        std::string dvbUrl = BzAppMediaPlayer::GetCurrentDvbUrl();
        if (!dvbUrl.empty())
          sanitized_url = dvbUrl;
      } else {
        sanitized_url = queryList["uri"];
      }
    } else {
      BZAPP_LOG() << "No Sanitization Required";
      sanitized_url = content_url.spec();
    }
  } else {
    BZAPP_LOG() << "URL size limit exceeds!! Hence NULL";
  }
  BZAPP_LOG() << "sanitized url is [" << sanitized_url << "]";
  return sanitized_url;
}

void BzAppMediaPlayer::StartSession() {
  BZAPP_FUNC_TRACE0();

  STATUS status = ERROR;
  MEDIAPLAYER_START_PARAM start_param;
  MEDIAPLAYER_PLAY_REQUEST request_state;
  uint16_t width = 0, height = 0;

  // We always set the Actualvideo size to Platform screen resolution
  // as M/W takes care of scaling.
  BzAppGfxClient::Get().PlatformScreenResolution(&width, &height);
  video_size_.width_ = width;
  video_size_.height_ = height;
  std::string sanitized_url = SanitizeUrl();
  BzAppMediaController* controller = BzAppMediaController::GetInstance();
  context_id_ = controller->GetContextId(video_window_);
  if (context_id_ != INVALID_CONTEXT_ID) {
    if (GetUrl().ToString() != "") {
      snprintf(reinterpret_cast<char*>(start_param.content_id),
               MEDIAPLAYER_MAX_URL_LENGTH, "%s", sanitized_url.c_str());
      start_param.context_id = context_id_;

      GetPlayerConfigurations(&start_param);
#ifdef FEATURE_CMAF_2_0
      status = ENGAPIMEDIAPLAYERStartPlay(&start_param,
                                          controller->GetClientHandle(),
                                          &session_id_,
                                          &request_state);
#else
      status = ENGAPIMEDIAPLAYERStartPlay(&start_param,
                                          &session_id_,
                                          &request_state);
#endif
      BZAPP_LOG() << "ENGAPIMEDIAPLAYERStartPlay : status [" << status << "]";
      BZAPP_LOG() << "session id [" << session_id_ << "], context id ["
                  << context_id_ << "], request_state [" << request_state
                  << "]";
      if (status == OK) {
        // TODO(harishn) : (taken_from_webkit): Need to hande request_state?
        controller->AddPlayer(context_id_, this);
      } else {
        UpdateErrorState(MEDIA_ERROR_NETWORK);
      }
    } else {
      BZAPP_LOG() << "StartSession: Unable to Sanitize URL";
      UpdateErrorState(MEDIA_ERROR_NETWORK);
    }
  } else {
    BZAPP_LOG() << "Invalid Context_id";
    UpdateErrorState(MEDIA_ERROR_NETWORK);
  }
  BZAPP_LOG() << "player state [" << player_state_ << "]";
}

// Stop of Media should be called only for non DVB urls. For DVB URLs,
// Media will always be running.
void BzAppMediaPlayer::StopSession() {
  BZAPP_FUNC_TRACE0();

  STATUS status = ERROR;
  BZAPP_LOG() << "StopSession: BzAppMediaPlayer() [" << this << "] session id ["
              << session_id_ << "]";
  if (player_state_ != MEDIAPLAYER_STATE_PLAY_STOPPED) {
    if ((url_.SchemeIs(DVB_URL_SCHEME)) || (url_.SchemeIs(DVB_URL_SCHEME_2))) {
      BZAPP_LOG() << "DVBURL: Hence Stop is not called";
    } else {
      status = ENGAPIMEDIAPLAYERStopPlay(session_id_);
      BZAPP_LOG() << "ENGAPIMEDIAPLAYERStopPlay status [" << status << "]";
    }
    BzAppMediaController* controller = BzAppMediaController::GetInstance();
    controller->RemovePlayer(context_id_);
    // Since player is removed, no way we will get notification. So lets set
    // player_state to stopped here only.
    player_state_ = MEDIAPLAYER_STATE_PLAY_STOPPED;
  }
  BZAPP_LOG() << "player state [" << player_state_ << "]";
}

void BzAppMediaPlayer::GetPlayerConfigurations(
    MEDIAPLAYER_START_PARAM* start_param) const {
  BZAPP_FUNC_TRACE0();

  if (url_.SchemeIs("dvb")) {
    start_param->param_type = MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE;
    start_param->start_param.tune_param.force_tune = TRUE;
  } else {
    start_param->param_type = MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY;
    start_param->start_param.play_control_param.origin = XPOSITION_OFFSET_START;
    start_param->start_param.play_control_param.position = BEGINNING_POSITION;
    start_param->start_param.play_control_param.speed =
        1 * SPEED_CONVERSION_MULTIPLIER;
  }
}

// Private method
std::string BzAppMediaPlayer::GetCurrentDvbUrl() {
  BZAPP_FUNC_TRACE0();

  std::stringstream dvbUrl;
  LOCATOR locator = {0};
  STATUS status = ERROR;

  status = ENGAPIStreamStateGetCurrentDecoderLocator(&locator);
  // Do this only for LIVE only.
  if ((status == OK) && (locator.loc_type == LOCATOR_TYPE_DVB_SERVICE)) {
    SERVICE_REF srv_ref = locator.loc.srv_ref;
    dvbUrl << "dvb://" << std::hex << srv_ref.original_network_id << "."
           << std::hex << srv_ref.transport_stream_id << "." << std::hex
           << srv_ref.service_id << std::dec;
  }
  BZAPP_LOG() << "Current DVB-URL is [" << dvbUrl.str() << "]";
  return dvbUrl.str();
}

void BzAppMediaPlayer::UpdateState(MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA payload) {
  BZAPP_FUNC_TRACE0();

  ULONG old_state = player_state_;

  BZAPP_LOG() << "Old State [" << player_state_ << "]";
  BZAPP_LOG() << "Old Error [" << player_error_ << "]";
  player_state_ = payload.play_state;
  PrintState(player_state_);

  if (player_state_ == MEDIAPLAYER_STATE_PLAY_STARTED &&
      old_state == MEDIAPLAYER_STATE_PLAY_STOPPED) {
    PauseSession();
    DispatchMetaDataChanged();
  }

  if (player_state_ == MEDIAPLAYER_STATE_ERROR) {
    BZAPP_LOG() << "State::Error - MW ERROR ["
                << payload.failure_reason_data.failure_reason << "]";

    switch (payload.failure_reason_data.failure_reason) {
      case MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE:
      case MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE:
        BZAPP_LOG() << "Error::Decode";
        player_error_ = blaze::MediaPlayer::MEDIA_ERROR_DECODE;
        break;
      case MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND:
        BZAPP_LOG() << "Error::NoContent";
        player_error_ = blaze::MediaPlayer::MEDIA_ERROR_NETWORK;
        break;
      case MEDIAPLAYER_ERR_REASON_UNKNOWN:
        BZAPP_LOG() << "Error::System";
        player_error_ = blaze::MediaPlayer::MEDIA_ERROR_NETWORK;
        break;
      case MEDIAPLAYER_ERR_REMOTE_ERROR:
      case MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT:
      case MEDIAPLAYER_ERR_REASON_NETWORK_ERROR:
        BZAPP_LOG() << "Error::Network";
        player_error_ = blaze::MediaPlayer::MEDIA_ERROR_NETWORK;
        break;
      default:
        break;
        player_error_ = blaze::MediaPlayer::MEDIA_ERROR_NETWORK;
        BZAPP_LOG() << "Unknown Error";
    }
    UpdateErrorState(player_error_);
  }
  BZAPP_LOG() << "New State [" << player_state_ << "]";
  BZAPP_LOG() << "New Error [" << player_error_ << "]";
  // TODO(harishan) : EMIT the state change notification
  // Send irrespective of whether there change or not in state/Error.
}

void BzAppMediaPlayer::UpdatePosition(
    MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA payload) {
  BZAPP_FUNC_TRACE0();

  BZAPP_LOG() << "Payload positon [" << payload.position << "]";
  switch (payload.position_offset) {
    case MEDIAPLAYER_POSITION_BOF:
      BZAPP_LOG() << "Offset: Position::Beginning";
      player_position_ = MEDIAPLAYER_POSITION_BOF;
      break;
    case MEDIAPLAYER_POSITION_EOF:
      BZAPP_LOG() << "Offset: Position::End";
      player_position_ = MEDIAPLAYER_POSITION_EOF;
      manager()->OnPlaybackComplete(player_id_);
      break;
    case MEDIAPLAYER_POSITION_CURRENT:
      BZAPP_LOG() << "Offset: Position::Current";
      player_position_ = MEDIAPLAYER_POSITION_CURRENT;
      manager()->OnTimeUpdate(player_id_, GetCurrentTime());
      break;
    default:
      break;
      BZAPP_LOG() << "Unknown Offset";
  }
  BZAPP_LOG() << "player_position_ [" << player_position_ << "]";
}

void BzAppMediaPlayer::UpdateSpeed(int speed) { BZAPP_FUNC_TRACE0(); }

void BzAppMediaPlayer::UpdateNetworkState(bool connected) {
  BZAPP_FUNC_TRACE0();
  BZAPP_LOG() << "Network connected [" << connected << "]";
  // FIXME (hnavilar) is Application update required?
}

void BzAppMediaPlayer::UpdateErrorState(int error) {
  player_state_ = MEDIAPLAYER_STATE_ERROR;
  player_error_ = error;
  manager()->OnError(player_id_, blaze::MediaPlayer::MEDIA_ERROR_NETWORK);
}

static void PrintState(int player_state) {
  switch (player_state) {
    case MEDIAPLAYER_STATE_PLAY_STARTING:
      BZAPP_LOG() << "MEDIAPLAYER_STATE_PLAY_STARTING";
      break;
    case MEDIAPLAYER_STATE_PLAY_STARTED:
      BZAPP_LOG() << "MEDIAPLAYER_STATE_PLAY_STARTED";
      break;
    case MEDIAPLAYER_STATE_PLAY_STOPPED:
      BZAPP_LOG() << "MEDIAPLAYER_STATE_PLAY_STOPPED";
      break;
    case MEDIAPLAYER_STATE_PLAY_STOPPING:
      BZAPP_LOG() << "MEDIAPLAYER_STATE_PLAY_STOPPING";
      break;
    case MEDIAPLAYER_STATE_BUFFERING:
      BZAPP_LOG() << "MEDIAPLAYER_STATE_BUFFERING";
      break;
    case MEDIAPLAYER_STATE_PAUSE:
      BZAPP_LOG() << "MEDIAPLAYER_STATE_PAUSE";
      break;
    case MEDIAPLAYER_STATE_ERROR:
      BZAPP_LOG() << "MEDIAPLAYER_STATE_ERROR";
      break;
    default:
      BZAPP_LOG() << "Default:";
      break;
  }
}
