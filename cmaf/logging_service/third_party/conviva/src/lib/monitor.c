#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "settings.h"
#include "monitor.h"

#define MONITOR_EXPECTED_SPEED (1000)
#define IS_EMPTY(s) ((s) == NULL || s[0] == '\0')

extern ccl_platform_t *gPlatformIf;

/* exposed for unit testing */
extern void monitor_poll(void *arg);
static const char *monitor_get_state_name(ccl_player_state_t state);
static void notifier_log(ccl_notifier_context_t *ctx, const char *message);
static void notifier_set_player_state(ccl_notifier_context_t *ctx, ccl_player_state_t new_state);
static void notifier_set_stream(ccl_notifier_context_t *ctx, int bitrateKbps, const char *cdn, const char *resource);
static void notifier_set_error(ccl_notifier_context_t *ctx, const char *error_message, int is_fatal);
static void notifier_set_duration(ccl_notifier_context_t *ctx, int duration);
static void notifier_set_encoded_framerate(ccl_notifier_context_t *ctx, int framerate);
static void notifier_set_seek(ccl_notifier_context_t *ctx, ccl_seek_action_t action, int seektoposition);

void notifier_set_video_size(ccl_notifier_context_t *ctx, int width, int height);
static void notifier_set_CDNServerIP(ccl_notifier_context_t *notifier_context, const char *CDNServerIP);
static void check_content_info_status(ccl_notifier_context_t *monitor);

static ccl_notifier_t mCclNotifier = {
    notifier_log,
    notifier_set_player_state,
    notifier_set_stream,
    notifier_set_error,
    notifier_set_duration,
    notifier_set_encoded_framerate,
    notifier_set_seek,
    notifier_set_CDNServerIP
};

ccl_notifier_context_t *ccl_monitor_create(ccl_session_t *session)
{
    ccl_notifier_context_t *monitor;

    if (session == NULL) {
        return NULL;
    }

    if ((monitor = (ccl_notifier_context_t *) gPlatformIf->mem_alloc(
				sizeof(ccl_notifier_context_t))) == NULL) {
        return NULL;
    }

    memset(monitor, 0, sizeof(ccl_notifier_context_t));

    if (gSettings->enable_player_state_inference) {
        if (gSettings->player_poll_interval > 0) {
            monitor->speed_queue_size = MONITOR_EXPECTED_SPEED / gSettings->player_poll_interval;
        } else {
            monitor->speed_queue_size = 5;
        }
        monitor->speed_queue = ccl_queue_create_size(monitor->speed_queue_size);
    }

    monitor->session = session;
    monitor->is_monitoring = 0;
    monitor->starttime = gPlatformIf->epoch_time_ms();
    monitor->has_started = 0;
    monitor->current_state = CCL_PLAYER_STATE_NOTMONITORED;
    monitor->bitrate = -1;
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
        if (gSettings->enable_player_state_inference && gPlatformIf->create_timer) {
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
    monitor->ad_starttime = gPlatformIf->epoch_time_ms();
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

    if (monitor->current_state == new_state) {
        return;
    }

    if (!((new_state == CCL_PLAYER_STATE_STOPPED) ||
          (new_state == CCL_PLAYER_STATE_PLAYING) ||
          (new_state == CCL_PLAYER_STATE_BUFFERING) ||
          (new_state == CCL_PLAYER_STATE_PAUSED) ||
          (new_state == CCL_PLAYER_STATE_NOTMONITORED) ||
          (new_state == CCL_PLAYER_STATE_UNKNOWN))) {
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
            if ((int) (gPlatformIf->epoch_time_ms() - monitor->starttime - monitor->ad_starttime) >= 0) {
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
}

void notifier_set_stream(ccl_notifier_context_t *monitor, int bitrateKbps, const char *cdn, const char *resource)
{
    char buf[CCL_BUFSIZE] = {0};
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (bitrateKbps > 0) {
        if (bitrateKbps != monitor->bitrate) {
            ccl_session_bitrate_change_event(monitor->session, bitrateKbps, monitor->bitrate);
            monitor->bitrate = bitrateKbps;
            snprintf(buf, sizeof(buf), "Bitrate change requested from the application: %d", bitrateKbps);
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

void notifier_set_error(ccl_notifier_context_t *monitor, const char *error, int is_fatal)
{
    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }
    ccl_session_error_event(monitor->session, error, is_fatal);
}

void notifier_set_duration(ccl_notifier_context_t *monitor, int duration)
{
    char buf[CCL_BUFSIZE] = {0};

    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    if (duration > 0 && (duration != monitor->session->content_length)) {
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

    ccl_session_seek_event(monitor->session, action, seektoposition);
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
    uint64_t now;
    int avg_speed;
    int queue_size;
    void **tmp = NULL;

    if (monitor == NULL || !monitor->is_monitoring) {
        return;
    }

    pht = monitor->pif->get_playhead_time ? monitor->pif->get_playhead_time(monitor->data) : -1;
    now = gPlatformIf->epoch_time_ms();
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
