#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "monitor.h"

#define MONITOR_EXPECTED_SPEED (1000)
#define IS_EMPTY(s) ((s) == NULL || s[0] == '\0')

extern ccl_platform_t *gPlatformIf;
extern ccl_session_t *mGlobalSession;
/* exposed for unit testing */
extern void monitor_poll(void *arg);
extern void ccl_session_app_backgrounded(void);
extern void ccl_session_app_foregrounded(void);

static const char *monitor_get_state_name(ccl_player_state_t state);
static void notifier_log(ccl_notifier_context_t *ctx, const char *message);
void notifier_set_player_state(ccl_notifier_context_t *ctx, ccl_player_state_t new_state);
static void notifier_set_stream(ccl_notifier_context_t *ctx, int bitrateKbps, const char *cdn, const char *resource);
static void notifier_set_error(ccl_notifier_context_t *ctx, const char *error_message, int is_fatal);
static void notifier_set_duration(ccl_notifier_context_t *ctx, int duration);
static void notifier_set_encoded_framerate(ccl_notifier_context_t *ctx, int framerate);
static void notifier_set_seek(ccl_notifier_context_t *ctx, ccl_seek_action_t action, int seektoposition);

void notifier_set_video_size(ccl_notifier_context_t *ctx, int width, int height);
static void notifier_set_CDNServerIP(ccl_notifier_context_t *notifier_context, const char *CDNServerIP);
static void notifier_set_dropped_frame_total(ccl_notifier_context_t *notifier_context, int droped_frame_total);
static void notifier_set_dropped_frame_count(ccl_notifier_context_t *notifier_context, int droped_frame_count);
static void check_content_info_status(ccl_notifier_context_t *monitor);

static void notifier_set_average_bitrate(ccl_notifier_context_t *monitor, int avg_br);

static void notifier_report_langauge_event(ccl_notifier_context_t *notifier_context, ccl_langauge_event_type_t language_event, const char* language_name);
static void notifier_set_app_backgrounded(ccl_notifier_context_t *monitor);
static void notifier_set_app_foregrounded(ccl_notifier_context_t *monitor);


static ccl_notifier_t mCclNotifier = {
    notifier_log,
    notifier_set_player_state,
    notifier_set_stream,
    notifier_set_error,
    notifier_set_duration,
    notifier_set_encoded_framerate,
    notifier_set_video_size,
    notifier_set_seek,
    notifier_set_CDNServerIP,
    notifier_set_dropped_frame_total,
    notifier_set_dropped_frame_count,
    notifier_set_average_bitrate,
    notifier_report_langauge_event,
    notifier_set_app_foregrounded,
    notifier_set_app_backgrounded
};

ccl_notifier_context_t *ccl_monitor_create(ccl_session_t *session)
{
    ccl_notifier_context_t *monitor;

    if (session == NULL) {
        return NULL;
    }
    if(session->monitor_lock == NULL) {
        session->monitor_lock = gPlatformIf->mutex_init();
        if (!session->monitor_lock) {
            ccl_console_log(CCL_LOG_LEVEL_ERROR, "ccl_monitor_create - failed to initialize mutex lock for monitor");
            return NULL;
        }
    }


    if ((monitor = (ccl_notifier_context_t *) gPlatformIf->mem_alloc(
				sizeof(ccl_notifier_context_t))) == NULL) {
        DESTROY_MUTEX(session->monitor_lock);
        return NULL;
    }

    memset(monitor, 0, sizeof(ccl_notifier_context_t));

    if (gSettings && gSettings->enable_player_state_inference) {
        if (gSettings->player_poll_interval > 0) {
            monitor->speed_queue_size = MONITOR_EXPECTED_SPEED / gSettings->player_poll_interval;
        } else {
            monitor->speed_queue_size = 5;
        }
        monitor->speed_queue = ccl_queue_create_size(monitor->speed_queue_size);
    }

    monitor->session = session;
    monitor->is_monitoring = 0;
    if (gPlatformIf->epoch_time_ms) {
        monitor->starttime = gPlatformIf->epoch_time_ms();
    } else {
        monitor->starttime = 0;
    }

    monitor->has_started = 0;

    LOCK_MUTEX(session->monitor_lock);

    monitor->current_state = CCL_PLAYER_STATE_NOTMONITORED;

    UNLOCK_MUTEX(session->monitor_lock);


    monitor->bitrate = -1;
    monitor->average_bitrate = -1;
    monitor->dropped_frame_total = 0;
    monitor->dropped_frame_count = 0;
    monitor->total_framerate = 0.0;
    monitor->count_framerate = 0;
    return monitor;
}

void ccl_monitor_destroy(ccl_notifier_context_t *monitor)
{
    if (monitor == NULL) {
        return;
    }
    if (monitor->is_monitoring && monitor->pif->stop_monitoring != NULL) {
        monitor->pif->stop_monitoring(monitor->data);
    }
    if (monitor->timer != NULL) {
        if (gPlatformIf->destroy_timer) {
            gPlatformIf->destroy_timer(monitor->timer);
        }
    }
    if (monitor->speed_queue) {
        ccl_queue_destroy(monitor->speed_queue);
        monitor->speed_queue = NULL;
    }

    DESTROY_MUTEX(monitor->session->monitor_lock);

    if (monitor->cdn) {
        gPlatformIf->mem_free(monitor->cdn);
    }
    if (monitor->resource) {
        gPlatformIf->mem_free(monitor->resource);
    }
    if (monitor->CDNServerIP) {
        gPlatformIf->mem_free(monitor->CDNServerIP);
    }

    gPlatformIf->mem_free(monitor);
}

void ccl_monitor_suspend(ccl_notifier_context_t *monitor)
{
    if (monitor == NULL) {
        return;
    }
    notifier_set_player_state(monitor, CCL_PLAYER_STATE_NOTMONITORED);
    if (monitor->is_monitoring && monitor->pif->stop_monitoring != NULL) {
        monitor->pif->stop_monitoring(monitor->data);
    }
    if (monitor->timer != NULL) {
        if (gPlatformIf->destroy_timer) {
            gPlatformIf->destroy_timer(monitor->timer);
            monitor->timer = NULL;
        }
    }
    monitor->is_monitoring = 0;
    ccl_session_log(monitor->session, "INFO:", "ccl_monitor_suspend");
}

void ccl_monitor_resume(ccl_notifier_context_t *monitor)
{
    if (monitor == NULL || monitor->is_monitoring) {
        return;
    }
    monitor->poll_time = 0;
    monitor->current_time = 0;
    if (monitor->timer == NULL) {
        if (gSettings && gSettings->enable_player_state_inference && gPlatformIf->create_timer) {
            monitor->timer = gPlatformIf->create_timer(monitor_poll,
                                                       monitor,
                                                       0, gSettings->player_poll_interval);
        }
    }
    if (monitor->pif->start_monitoring != NULL ) {
        monitor->is_monitoring = 1;
        notifier_set_player_state(monitor, CCL_PLAYER_STATE_UNKNOWN);
        monitor->pif->start_monitoring(monitor->data, &mCclNotifier, monitor);
    }

    ccl_session_log(monitor->session, "INFO:", "ccl_monitor_resume");
}

void ccl_monitor_start_ad(ccl_notifier_context_t *monitor)
{
    int oldstate;
    if (monitor == NULL) {
        return;
    }
    ccl_session_log(monitor->session, "INFO:", "ccl_monitor_start_ad");
    oldstate = (monitor->ad_starttime > 0) ? 1 : 0;
    if (gPlatformIf->epoch_time_ms) {
        monitor->ad_starttime = gPlatformIf->epoch_time_ms();
    } else {
        monitor->ad_starttime = 0;
    }

    ccl_session_pausejoin_change_event(monitor->session, 1, oldstate);
}

void ccl_monitor_end_ad(ccl_notifier_context_t *monitor)
{
    int oldstate;

    if (monitor == NULL) {
        return;
    }

    ccl_session_log(monitor->session, "INFO:", "ccl_monitor_end_ad");
    oldstate = (monitor->ad_starttime > 0) ? 1 : 0;
    monitor->ad_starttime = 0;
    ccl_session_pausejoin_change_event(monitor->session, 0, oldstate);
}

void notifier_log(ccl_notifier_context_t *monitor, const char *message)
{
    if (monitor == NULL) {
        return;
    }

    if (message != NULL) {
        ccl_session_log(monitor->session, "INFO:", message);
    }
}

void notifier_set_player_state(ccl_notifier_context_t *monitor, ccl_player_state_t new_state)
{
    int clear_speed_queue = 0;
    char buf[CCL_BUFSIZE] = {0};

    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    LOCK_MUTEX(monitor->session->monitor_lock);

    if (monitor->current_state == new_state) {
        UNLOCK_MUTEX(monitor->session->monitor_lock);
        return;
    }

    if (!((new_state == CCL_PLAYER_STATE_STOPPED) ||
          (new_state == CCL_PLAYER_STATE_PLAYING) ||
          (new_state == CCL_PLAYER_STATE_BUFFERING) ||
          (new_state == CCL_PLAYER_STATE_PAUSED) ||
          (new_state == CCL_PLAYER_STATE_NOTMONITORED) ||
          (new_state == CCL_PLAYER_STATE_UNKNOWN))) {
        UNLOCK_MUTEX(monitor->session->monitor_lock);
        return;
    }

    if (monitor->has_started) {
        if (new_state == CCL_PLAYER_STATE_BUFFERING) {
            clear_speed_queue = 1;
        } else if (new_state == CCL_PLAYER_STATE_STOPPED) {
            clear_speed_queue = 1;
        }
    } else {
        if (new_state == CCL_PLAYER_STATE_PLAYING) {
            if (monitor->ad_starttime > 0) {
                ccl_monitor_end_ad(monitor);
            }
            if ( gPlatformIf->epoch_time_ms &&
                ((int) (gPlatformIf->epoch_time_ms() - monitor->starttime - monitor->ad_starttime) >= 0)) {
                monitor->has_started = 1;
                check_content_info_status(monitor);
            }
            clear_speed_queue = 1;
        }
    }

    if ((monitor->current_state == CCL_PLAYER_STATE_STOPPED ||
         monitor->current_state == CCL_PLAYER_STATE_UNKNOWN) &&
        new_state == CCL_PLAYER_STATE_PLAYING) {
        clear_speed_queue = 1;
    }

    if (monitor->current_state == CCL_PLAYER_STATE_BUFFERING && new_state == CCL_PLAYER_STATE_PLAYING) {
        clear_speed_queue = 1;
    }

    if (clear_speed_queue) {
        ccl_queue_empty(monitor->speed_queue);
    }

    snprintf(buf, sizeof(buf), "change state to %s", monitor_get_state_name(new_state));
    ccl_session_log(monitor->session, "INFO:",  buf);

    ccl_session_playstate_change_event(monitor->session, new_state, monitor->current_state);

    monitor->current_state = new_state;

    UNLOCK_MUTEX(monitor->session->monitor_lock);
}

void notifier_set_stream(ccl_notifier_context_t *monitor, int bitrateKbps, const char *cdn, const char *resource)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (bitrateKbps > 0) {
        if (bitrateKbps != monitor->bitrate) {
            char buf[CCL_BUFSIZE] = {0};
            int old_br = monitor->bitrate;
            monitor->bitrate = bitrateKbps;
            ccl_session_bitrate_change_event(monitor->session, monitor->bitrate, old_br);
            snprintf(buf, sizeof(buf), "Peak Bitrate change requested from the application: %d", bitrateKbps);
            ccl_session_log(monitor->session, "INFO:",  buf);
        }
    }

    if (cdn && *cdn) {
        int has_new_cdn = 1;
        if (monitor->cdn) {
            has_new_cdn = strcmp(cdn, monitor->cdn);
        }
        if (has_new_cdn) {
            ccl_session_cdn_name_change_event(monitor->session, cdn, monitor->cdn);
            if (monitor->cdn) gPlatformIf->mem_free(monitor->cdn);
            monitor->cdn = ccl_strdup(cdn);
        }
    }

    if (resource && *resource) {
        int has_new_resource = 1;
        if (monitor->resource) {
            has_new_resource = strcmp(resource, monitor->resource);
        }
        if (has_new_resource) {
            ccl_session_resource_change_event(monitor->session, resource, monitor->resource);
            if (monitor->resource) gPlatformIf->mem_free(monitor->resource);
            monitor->resource = ccl_strdup(resource);
        }
    }
}

void notifier_set_average_bitrate(ccl_notifier_context_t *monitor, int avg_br)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }
    if (avg_br > 0) {
        if (avg_br != monitor->average_bitrate) {
            char buf[CCL_BUFSIZE] = {0};
            int old_br = monitor->average_bitrate;
            monitor->average_bitrate = avg_br;
            ccl_session_average_bitrate_change_event(monitor->session, monitor->average_bitrate, old_br);
            snprintf(buf, sizeof(buf), "Average Bitrate change requested from the application: %d", avg_br);
            ccl_session_log(monitor->session, "INFO:",  buf);
        }
    }   
}

void notifier_report_langauge_event(ccl_notifier_context_t *monitor, ccl_langauge_event_type_t language_event, const char* language_name)
{
    char buf[CCL_BUFSIZE] = {0};
    const char* value_string  = NULL;
    int updated_data_change = 0;
    ccl_session_t *session = NULL;
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }
    session = monitor->session;
    if (!IS_EMPTY(language_name)) {
        if(language_event == CCL_EVENT_AUDIO_LANGUAGE)
        {
            if(!IS_EMPTY(session->audio_lang)) {
                value_string = session->audio_lang;
            }
            else{
                value_string = "";
            }
            if(strcmp(language_name, value_string)) {
                ccl_session_cal_sl_al_change_event(session, "al", (void *)language_name,(void *)session->audio_lang);
	            gPlatformIf->mem_free(monitor->session->audio_lang);
	            session->audio_lang = ccl_strdup(language_name);
                snprintf(buf, sizeof(buf), "Audio Language change requested from the application");
                updated_data_change = 1;
	        }
        }
        else if(language_event == CCL_EVENT_CLOSED_CAPTIONS_LANGUAGE)
        {
            if(!IS_EMPTY(session->caption_lang)) {
                value_string = session->caption_lang;
            }
            else{
                value_string = "";
            }
            if(strcmp(language_name, value_string)) {
                ccl_session_cal_sl_al_change_event(session, "cal", (void *)language_name, (void *)session->caption_lang);
                gPlatformIf->mem_free(session->caption_lang);
                session->caption_lang = ccl_strdup(language_name);
                // Update the subtitle language to off if its set
                if(!IS_EMPTY(session->subtitle_lang) && strcmp(session->subtitle_lang,"off")){
                    ccl_session_cal_sl_al_change_event(session, "sl", (void *) "off", (void *)session->subtitle_lang);
                    gPlatformIf->mem_free(session->subtitle_lang);
                    session->subtitle_lang = ccl_strdup("off");
                }
            }
            snprintf(buf, sizeof(buf), "Caption Language change requested from the application");
            updated_data_change = 1;
        }
        else if(language_event == CCL_EVENT_SUBTITLES_LANGUAGE)
        {
            if(!IS_EMPTY(session->subtitle_lang)) {
                value_string = session->subtitle_lang;
            }
            else{
                value_string = "";
            }
            if(strcmp(language_name, value_string)) {
                ccl_session_cal_sl_al_change_event(session, "sl", (void *)language_name, (void *)session->subtitle_lang);
                gPlatformIf->mem_free(session->subtitle_lang);
                session->subtitle_lang = ccl_strdup(language_name);
                // Update the caption language to off if its set
                if(!IS_EMPTY(session->caption_lang) && strcmp(session->caption_lang,"off")){
                    ccl_session_cal_sl_al_change_event(session, "cal", (void *) "off", (void *)session->caption_lang);
                    gPlatformIf->mem_free(session->caption_lang);
                    session->caption_lang = ccl_strdup("off");
                }
                snprintf(buf, sizeof(buf), "Subtitle Language change requested from the application");
                updated_data_change = 1;
            }
        }
    }
    if(updated_data_change)
    {
        ccl_session_log(session, "INFO: ",buf);
    }
}

void notifier_set_error(ccl_notifier_context_t *monitor, const char *error, int is_fatal)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }
    ccl_session_error_event(monitor->session, error, is_fatal);
}

void notifier_set_duration(ccl_notifier_context_t *monitor, int duration)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (duration > 0 && (duration != monitor->session->content_length)) {
        char buf[CCL_BUFSIZE] = {0};
        ccl_session_content_length_change_event(monitor->session, duration, monitor->session->content_length);
        snprintf(buf, sizeof(buf), "set ccl_metadata_duration: duration=%d", duration);
        ccl_session_log(monitor->session, "INFO:", buf);

        monitor->session->content_length = duration;
    }
}

void notifier_set_encoded_framerate(ccl_notifier_context_t *monitor, int framerate)
{
    char buf[CCL_BUFSIZE] = {0};

    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (framerate > 0 && framerate != monitor->session->encoded_fps) {
      ccl_session_efps_change_event(monitor->session, framerate, monitor->session->encoded_fps);
      snprintf(buf, sizeof(buf),"set ccl_metadata_framerate: framerate=%d", framerate);
      ccl_session_log(monitor->session, "INFO:", buf);

      monitor->session->encoded_fps = framerate;
    }
}

void notifier_set_seek(ccl_notifier_context_t *monitor, ccl_seek_action_t action, int seektoposition)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    ccl_session_seek_event(monitor->session, (int)action, seektoposition);
}

void notifier_set_video_size(ccl_notifier_context_t *monitor, int width, int height)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (width >= 0 && width != monitor->session->video_width) {
      ccl_session_video_width_change_event(monitor->session, width, monitor->session->video_width);
      monitor->session->video_width = width;
    }

    if (height >= 0 && height != monitor->session->video_height) {
      ccl_session_video_height_change_event(monitor->session, height, monitor->session->video_height);
      monitor->session->video_height = height;
    }
}

void notifier_set_CDNServerIP(ccl_notifier_context_t *monitor, const char *CDNServerIP)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (CDNServerIP && *CDNServerIP) {
        int has_new_csi = 1;
        if (monitor->CDNServerIP) {
            has_new_csi = strcmp(CDNServerIP, monitor->CDNServerIP);
        }
        if (has_new_csi) {
            ccl_session_CDNServerIP_change_event(monitor->session, CDNServerIP, monitor->CDNServerIP);
            if (monitor->CDNServerIP) gPlatformIf->mem_free(monitor->CDNServerIP);
            monitor->CDNServerIP = ccl_strdup(CDNServerIP);
        }
    }
}

void notifier_set_dropped_frame_total(ccl_notifier_context_t *monitor, int dropped_frame_total)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (dropped_frame_total > monitor->dropped_frame_total) {
        ccl_session_dropped_frame_total_change_event(monitor->session, dropped_frame_total, monitor->dropped_frame_total);
        monitor->dropped_frame_total = dropped_frame_total;
    }
}

void notifier_set_dropped_frame_count(ccl_notifier_context_t *monitor, int dropped_frame_count)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (dropped_frame_count > 0) {
        ccl_session_dropped_frame_count_change_event(monitor->session, dropped_frame_count, monitor->dropped_frame_count);
        monitor->dropped_frame_count = dropped_frame_count;
    }
}

void notifier_set_app_backgrounded(ccl_notifier_context_t *monitor)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    ccl_session_app_backgrounded();
}

void notifier_set_app_foregrounded(ccl_notifier_context_t *monitor)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    ccl_session_app_foregrounded();

}

const char *monitor_get_state_name(ccl_player_state_t state)
{
    if (state == CCL_PLAYER_STATE_PLAYING)
        return "PLAYING";
    else if (state == CCL_PLAYER_STATE_STOPPED)
        return "STOPPED";
    else if (state == CCL_PLAYER_STATE_PAUSED)
        return "PAUSED";
    else if (state == CCL_PLAYER_STATE_BUFFERING)
        return "BUFFERING";
    else if (state == CCL_PLAYER_STATE_NOTMONITORED)
        return "NOTMONITORED";
    else if (state == CCL_PLAYER_STATE_UNKNOWN)
        return "UNKNOWN";
    return "STATENOTKNOWN";
}

static void check_content_info_status(ccl_notifier_context_t *monitor) {
  char buf[CCL_BUFSIZE] = {0};

  if (monitor == NULL)
      return;

  if(IS_EMPTY(monitor->session->asset_name)) {
    snprintf(buf, sizeof(buf), "Missing asset name. Asset name shall be updated before first frame is rendered");
    ccl_session_log(monitor->session, "INFO:",  buf);
  }
  if(IS_EMPTY(monitor->session->viewer_id)) {
    snprintf(buf, sizeof(buf), "Missing viewerId. ViewerId shall be updated before first frame is rendered");
    ccl_session_log(monitor->session, "INFO:",  buf);
  }
  if(IS_EMPTY(monitor->session->player_name)) {
    snprintf(buf, sizeof(buf), "Missing player name. Player name shall be updated before first frame is rendered");
    ccl_session_log(monitor->session, "INFO:",  buf);
  }
  if(monitor->session->is_live == -1) {
    snprintf(buf, sizeof(buf), "Missing stream type. Stream type shall be updated before first frame is rendered");
    ccl_session_log(monitor->session, "INFO:",  buf);
  }
  if(IS_EMPTY(monitor->resource)) {
    snprintf(buf, sizeof(buf), "Missing resources. Resources shall be updated before first frame is rendered");
    ccl_session_log(monitor->session, "INFO:",  buf);
  }
}

void monitor_poll(void *arg)
{
    const int exp_speed = MONITOR_EXPECTED_SPEED;
    const int exp_min_speed = MONITOR_EXPECTED_SPEED * 2 / 3;
    const int exp_stopped_speed = MONITOR_EXPECTED_SPEED / 10;
    ccl_notifier_context_t *monitor = (ccl_notifier_context_t *) arg;
    int pht;
    uint64_t now = 0;
    int avg_speed;
    int queue_size;
    void **tmp = NULL;

    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    pht = monitor->pif->get_playhead_time ? monitor->pif->get_playhead_time(monitor->data) : -1;
    if (gPlatformIf->epoch_time_ms) {
        now = gPlatformIf->epoch_time_ms();
    }
    if (pht >= 0 && pht >= monitor->current_time && monitor->poll_time > 0 && now > monitor->poll_time) {
        int speed = (int) ((uint64_t) ((pht - monitor->current_time) * exp_speed) / (now - monitor->poll_time));
        /*
        CONSOLE_LOG_INFO("pht=%d, current_time=%d, speed=%d", pht, monitor->current_time, speed);
        */
        ccl_enqueue(monitor->speed_queue, (void*)(intptr_t)(speed));
    }

    monitor->poll_time = now;
    monitor->current_time = pht;

    /* started but somehow the playing state is not set */
    if (!monitor->has_started &&
        monitor->pif->get_rendered_framerate &&
        monitor->pif->get_rendered_framerate(monitor->data) > 0) {
        ccl_session_log(monitor->session, "INFO:",
                        "started but somehow the playing state is not set");
        notifier_set_player_state(monitor, CCL_PLAYER_STATE_PLAYING);
        return;
    }

    if (ccl_queue_size(monitor->speed_queue) < monitor->speed_queue_size) {
        return;
    }

    avg_speed = 0;
    queue_size = 0;

    tmp = ccl_queue_flush(monitor->speed_queue, &queue_size);
    if (tmp != NULL && queue_size > 0) {
        int i;
        for (i = 0; i < queue_size; i++) {
            avg_speed += (int) ((intptr_t) tmp[i]);
        }
        gPlatformIf->mem_free(tmp);
        avg_speed /= queue_size;
    } else {
        return;
    }

    ccl_console_log(CCL_LOG_LEVEL_DEBUG, "AVG:%d \t %d \t %d", avg_speed, queue_size, monitor->current_time);

    /* pht is moving */
    if (avg_speed > exp_min_speed) {
        if (monitor->current_state != CCL_PLAYER_STATE_PLAYING) {
            /* round off the average speed */
            char dtmp[CCL_BUFSIZE] = {0};
            double dspeed, droundspeed;
            dspeed = (double) avg_speed / (double) exp_speed;
            snprintf(dtmp, sizeof(dtmp), "%.*f",0, dspeed); /* avoid linking the math library */
            droundspeed = strtod(dtmp, NULL);
            /* droundspeed must be 1 when the playback moves normally */
            if (droundspeed > 1) {
                ccl_console_log(CCL_LOG_LEVEL_DEBUG, "PHT is moving way fast:%d", (int) (droundspeed*exp_speed));
                return;
            }
            ccl_session_log(monitor->session, "INFO:", "infer: set to playing: pht is moving");
            notifier_set_player_state(monitor, CCL_PLAYER_STATE_PLAYING);
        }
        return;
    }
    /* pht is not moving */
    else if (avg_speed <= exp_stopped_speed) {
        /* state is not claiming stopped */
        if (monitor->current_state != CCL_PLAYER_STATE_STOPPED) {
            ccl_console_log(CCL_LOG_LEVEL_INFO, "monitoring current pht=%d, duration=%d",
                            monitor->current_time, monitor->session->content_length);

            /* pht is not moving from start */
            if (monitor->current_time == 0) {
                /* other than buffering and paused, the state should be stopped */
                if (monitor->current_state != CCL_PLAYER_STATE_UNKNOWN &&
                    monitor->current_state != CCL_PLAYER_STATE_BUFFERING &&
                    monitor->current_state != CCL_PLAYER_STATE_PAUSED) {
                    ccl_session_log(monitor->session, "INFO:",
                                    "infer: set to stopped: pht is not moving at 0");
                    notifier_set_player_state(monitor, CCL_PLAYER_STATE_STOPPED);
                }
            }
            /* pht is not moving most likely because of eos */
            else if (monitor->session->content_length > 0 &&
                     /* considered eos within 1 seconds from the content length */
                     abs(monitor->current_time - monitor->session->content_length) <= 1) {
                ccl_session_log(monitor->session, "INFO:",
                                "infer: set to stopped: pht is not moving at eos");
                notifier_set_player_state(monitor, CCL_PLAYER_STATE_STOPPED);
            }
            /* pht is somewhere in the middle of the stream */
            else {
                /* paused */
                if (monitor->current_state == CCL_PLAYER_STATE_PAUSED) {
                    return;
                }
                if (monitor->current_state == CCL_PLAYER_STATE_PLAYING ||
                    monitor->current_state == CCL_PLAYER_STATE_UNKNOWN) {
                    int buffer_length = -1;
                    if (monitor->pif->get_buffer_length) {
                        buffer_length = monitor->pif->get_buffer_length(monitor->data);
                    }
                    if (buffer_length >= 0) {
                        int min_buffer_length = -1;
                        if (monitor->pif->get_min_buffer_length) {
                            min_buffer_length = monitor->pif->get_min_buffer_length(monitor->data);
                        }
                        if (min_buffer_length > (monitor->session->content_length - monitor->current_time)) {
                            min_buffer_length = monitor->session->content_length - monitor->current_time;
                        }
                        if (buffer_length > min_buffer_length) {
                            ccl_session_log(monitor->session, "INFO:",
                                            "infer: set to buffering: pht is not moving and buffer length is less than minBufferlen");
                            notifier_set_player_state(monitor, CCL_PLAYER_STATE_BUFFERING);
                        } else {
                            ccl_session_log(monitor->session, "INFO:",
                                            "infer: set to paused: pht is not moving and buffer length is not available");
                            notifier_set_player_state(monitor, CCL_PLAYER_STATE_PAUSED);
                        }
                    } else {
                        ccl_session_log(monitor->session, "INFO:",
                                        "infer: set to paused: pht is not moving and buffer events are available");
                        notifier_set_player_state(monitor, CCL_PLAYER_STATE_PAUSED);
                    }
                }
            }
        }
    }
}
