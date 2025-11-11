#pragma GCC diagnostic ignored "-Wunused-parameter"

/* undef USE_CCL not to support Conviva ccl */
#define USE_CCL

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gst/gst.h>
#include <math.h>
#include <sys/time.h>
#ifdef USE_CCL
#include "ccl.h"
#include "ccl_bidid.h"
#endif

#include "platform.h"

#define POSITION_UPDATE_INTERVAL 500

typedef struct _CclLib CclLib;

/**
 * Player Data Structure
 */
typedef struct _Player Player;
struct _Player {
    CclLib     *ccl;
    GMainLoop  *loop;
    GstElement *playbin;
    gchar      *location;
    gboolean    is_live;
    gboolean    buffering;
    gint64      position;
    gint64      duration;
    guint       playstate_id;
    gint64      playstate_position;
    guint64     playstate_start;
    guint       playstate_count;
    guint       bitrate;
    gdouble     framerate;
};

#ifdef USE_CCL

/**
 * Ccl Library Data Structure
 */
struct _CclLib
{
    ccl_session_t          *session;
    ccl_notifier_t         *notifier;
    ccl_notifier_context_t *notifier_context;
};

/******************************************************************************/
/*                                                                            */
/* Player Interface, which implements ccl_player_t for the ccl library
 * to get the player's data. */
/*                                                                            */
/******************************************************************************/

/**
 * Invoked when the ccl monitoring is started.
 */
static void start_monitoring(void *data,
                             ccl_notifier_t *notifier,
                             ccl_notifier_context_t *context)
{
    Player *player = (Player *) data;
    player->ccl->notifier = notifier;
    player->ccl->notifier_context = context;
}

/**
 * Invoked when the ccl monitoring is stopped.
 */
static void stop_monitoring(void *data)
{
    Player *player = (Player *) data;
    player->ccl->notifier = 0;
    player->ccl->notifier_context = 0;
}

/**
 * Returns the current position of the playback in milliseconds.
 */
static int get_playhead_time(void *data)
{
    Player *player = (Player *) data;
    if (player->position <= 0) return (int) player->position;
    return (int) (player->position / GST_MSECOND);
}

/**
 * Returns the lenght of the data in millisecond present in the buffer.
 */
static int get_buffer_length(void *data)
{
    /* not supported */
    return -1;
}

/**
 * Returns the framerate of the current stream.
 */
static double get_rendered_framerate(void *data)
{
    Player *player = (Player *) data;
    return player->framerate;
}

/**
 * Returns the buffer length threshold (in milliseconds) at which the
 * player will transition from playing to buffering.
 */
static int get_min_buffer_length(void *data)
{
    /* not available */
    return -1;
}

/**
 * Returns an identifier of the player;
 */   
static const char *get_player_type(void *data)
{
    return "SimplePlayer";
}

/**
 * Returns a version of the player.
 */
static const char *get_player_version(void *data)
{
    return "1.0";
}

/**
 * Player inferface, statically allocated.
 */
static ccl_player_t _playerif = {
    start_monitoring,
    stop_monitoring,
    get_playhead_time,
    get_buffer_length,
    get_rendered_framerate,
    get_min_buffer_length,
    get_player_type,
    get_player_version
};

/**
 * Player inferface
 */
ccl_player_t *playerif = &_playerif;


/******************************************************************************/
/*                                                                            */
/* Ccl Library                                                                */
/*                                                                            */
/******************************************************************************/

/**
 * Initializes the ccl library.
 */
static void init_ccl()
{
    const char *key = "b914e177d9f9d20a835cf84915c381affe24f163";
    ccl_settings_t *settings = (ccl_settings_t *) malloc(sizeof(ccl_settings_t));
    ccl_settings_create(settings);
    settings->log_level = CCL_LOG_LEVEL_DEBUG;
    settings->enable_player_state_inference = TRUE;
    ccl_init(key, init_platform(), settings);
    ccl_settings_destroy(settings);
    free(settings);
}

/**
 * Cleans up the ccl library.
 */
static void cleanup_ccl()
{
    ccl_cleanup();
    cleanup_platform();
}

/**
 * Creates the content info.
 */
static ccl_content_info_t *create_contentinfo(char *stream_url)
{
    ccl_content_info_t *info = ccl_content_info_create();
    info->asset_name = g_strdup("Sample player");
    info->viewer_id = g_strdup("1234");
    info->player_name = g_strdup("SAMPLE PLAYER");
    info->default_cdn = g_strdup("OTHER");
    info->default_resource = g_strdup("OTHER");
    info->stream_url = g_strdup(stream_url);
    return info;
}

/**
 * Destroys the content info.
 */
static void destroy_contentinfo(ccl_content_info_t *info)
{
    if (!info) return;
    g_free(info->asset_name);
    g_free(info->viewer_id);
    g_free(info->player_name);
    g_free(info->default_cdn);
    g_free(info->default_resource);
    g_free(info->stream_url);
    ccl_content_info_destroy(info);
}

/**
 * Creates a session.
 */
static CclLib *create_session(ccl_content_info_t *info)
{
    CclLib *ccl = (CclLib *) g_malloc0 (sizeof(CclLib));
    ccl->session = ccl_session_create(info);
    destroy_contentinfo(info);

    /* Create and associate Conviva Bid Id */
    ccl_bidid_input_info_t input_info;
    char content[] = "Test content";
    char channel[] = "Channel 100";
    input_info.content_id = content;
    input_info.channel_id = channel;
    input_info.stream_type = CCL_BIDID_STREAM_TYPE_VOD;
    ccl_bidid_data_t data = ccl_create_bidid(ccl->session, &input_info);
    printf("CCL [Bid Id Status]: %d, [Bid Id]: %s\n", data.status, data.bidid);

    return ccl;
}

/**
 * Destroys the session.
 */
static void destroy_session(CclLib *ccl)
{
    if (ccl) {
        if (ccl->session) {
            ccl_session_destroy(ccl->session);
        }
        g_free (ccl);
    }
}

/**
 * Attaches to the session.
 */
static void attach_session(CclLib *ccl, Player *player)
{
    if (ccl && ccl->session) {
        ccl_session_player_attach (ccl->session, playerif, player);
    }
}

/**
 * Sends the error message.
 */
static void set_session_error(CclLib *ccl, const char *error, int is_fatal)
{
    if (ccl && ccl->session) {
        ccl_session_report_error (ccl->session, error, is_fatal);
    }
}

/**
 * Sends the duration of the current stream in seconds.
 */
static void set_notifier_duration(CclLib *ccl, uint64_t duration)
{
    if (!ccl || !ccl->session || !ccl->notifier) return;
    if (ccl->notifier) ccl->notifier->set_duration(ccl->notifier_context, (int) duration);
}

/**
 * Sends the bitrate of the current stream in kbps.
 */
static void set_notifier_bitrate(CclLib *ccl, uint64_t bitrate)
{
    if (ccl && ccl->notifier) {
        ccl->notifier->set_stream(ccl->notifier_context, bitrate, NULL, NULL);
    }
}

static void set_notifier_playing(CclLib *ccl)
{
    if (ccl && ccl->notifier) {
        ccl->notifier->set_state(ccl->notifier_context, CCL_PLAYER_STATE_PLAYING);
    }
}

static void set_notifier_buffering(CclLib *ccl)
{
    if (ccl && ccl->notifier) {
        ccl->notifier->set_state(ccl->notifier_context, CCL_PLAYER_STATE_BUFFERING);
    }
}

#endif /* USE_CCL */

/******************************************************************************/
/*                                                                            */
/* GStreamer Player                                                           */
/*                                                                            */
/******************************************************************************/

static gboolean update_position (Player *player)
{
    gst_element_query_position (player->playbin, GST_FORMAT_TIME, &player->position);
    return TRUE;
}

static void warning_cb (GstBus * bus, GstMessage * msg, Player *player)
{
    GError *err = NULL;
    gchar *dbg = NULL;
    gchar *tmp = NULL;
    gst_message_parse_warning (msg, &err, &dbg);
    tmp = g_strdup_printf ("ERROR: %s (%s)", err->message, (dbg) ? dbg : "no details");
    g_printerr ("%s\n", tmp);
#ifdef USE_CCL
    set_session_error (player->ccl, tmp, 1);
#endif
    g_error_free (err);
    g_free (dbg);
    g_free (tmp);
}

static void error_cb (GstBus * bus, GstMessage * msg, Player *player)
{
    GError *err = NULL;
    gchar *dbg = NULL;
    gchar *tmp = NULL;
    gst_message_parse_error (msg, &err, &dbg);
    tmp = g_strdup_printf ("ERROR: %s (%s)", err->message, (dbg) ? dbg : "no details");
    g_printerr ("%s\n", tmp);
#ifdef USE_CCL
    set_session_error (player->ccl, tmp, 1);
#endif
    g_main_loop_quit (player->loop);
    g_error_free (err);
    g_free (dbg);
    g_free (tmp);
}

static void eos_cb (GstBus * bus, GstMessage * msg, Player *player)
{
#ifdef USE_CCL
    destroy_session (player->ccl);
#endif
    g_main_loop_quit (player->loop);
}

static void new_clock_cb (GstBus * bus, GstMessage * msg, gpointer nothing)
{
    GstClock *clock;
    gst_message_parse_new_clock (msg, &clock);
    g_print ("NEW CLOCK: %s\n", GST_OBJECT_NAME (clock));
}

static void clock_lost_cb (GstBus * bus, GstMessage * msg, Player *player)
{
    GstClock *clock;
    gst_message_parse_clock_lost (msg, &clock);
    gst_element_set_state (player->playbin, GST_STATE_PAUSED);
    gst_element_set_state (player->playbin, GST_STATE_PLAYING);
}

static void buffering_cb (GstBus * bus, GstMessage * msg, Player *player)
{
    gint percent;
    if (player->is_live) return;
    gst_message_parse_buffering (msg, &percent);
    if (percent < 100) {
        if (!player->buffering) {
            player->buffering = FALSE;
#ifdef USE_CCL
            set_notifier_buffering (player->ccl);
#endif
       }
        gst_element_set_state (player->playbin, GST_STATE_PAUSED);
    } else {
        player->buffering = FALSE;
        gst_element_set_state (player->playbin, GST_STATE_PLAYING);
    }
}

static uint64_t epochTimeMs(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (uint64_t) (tv.tv_sec * 1000LL + tv.tv_usec / 1000);
}

static void set_playstate (Player *player, gboolean active);

static gboolean update_playstate (Player *player)
{
    guint64 now;
    guint64 speed;
    if (player->buffering) {
        set_playstate (player, FALSE);
        return TRUE;
    }
    /* calculate the current play head movement */
    now = epochTimeMs ();
    speed = player->position - player->playstate_position;
    speed = ((speed / GST_MSECOND) * 1000) / (now - player->playstate_start);
    player->playstate_start = now;
    player->playstate_position = player->position;
    /* speed is fast enough for playback */
    if (speed >= 1000) {
#ifdef USE_CCL
        set_notifier_playing (player->ccl);
#endif
        set_playstate (player, FALSE);
        return TRUE;
    }
    /* stop monitoring in one second */
    if (!--player->playstate_count) {
        /* position does not move, also buffering is not started. */
        set_playstate (player, FALSE);
    }
    return TRUE;
}

/* starts a new timer to monitor the movement of the play head time. */
static void set_playstate (Player *player, gboolean active)
{
    if (active) {
        if (player->playstate_id == 0) {
            player->playstate_position =
                    (player->position > 0) ? player->position : 0;
            player->playstate_count = 5;
            player->playstate_start = epochTimeMs ();
            player->playstate_id =
                    g_timeout_add (200,(GSourceFunc) update_playstate, player);
        }
    } else {
        if (player->playstate_id) {
            g_source_remove (player->playstate_id);
            player->playstate_id = 0;
        }
    }
}

static void state_changed_cb (GstBus * bus, GstMessage * msg, Player *player)
{
    const GstStructure *s = gst_message_get_structure (msg);
    if (s && GST_MESSAGE_SRC (msg) == GST_OBJECT_CAST (player->playbin)) {
        GstState old_state, new_state;
        gst_message_parse_state_changed (msg, &old_state, &new_state, 0);
        if (new_state == GST_STATE_PLAYING) {
            if (player->buffering) {
#ifdef USE_CCL
                set_notifier_buffering(player->ccl);
#endif
            } else {
                /* notify to the ccl only when the stream is actually
                 * started playing */
                set_playstate (player, TRUE);
            }
        }
    }
}

static void tag_cb (GstBus * bus, GstMessage * msg, Player *player)
{
    gint i;
    gint n_video;
    g_object_get (player->playbin, "n-video", &n_video, NULL);
    for (i = 0; i < n_video; i++) {
        GstTagList *tags = NULL;
        g_signal_emit_by_name (player->playbin, "get-video-tags", i, &tags);
        if (tags) {
            guint bitrate = 0;
            gst_tag_list_get_uint (tags, GST_TAG_NOMINAL_BITRATE, &bitrate);
            if (!bitrate) {
                gst_tag_list_get_uint (tags, GST_TAG_MAXIMUM_BITRATE, &bitrate);
            }
            bitrate = (guint) ceil (((gdouble) bitrate / (gdouble) 1000));
            if (bitrate && (player->bitrate != bitrate)) {
                player->bitrate = bitrate;
#ifdef USE_CCL
                set_notifier_bitrate (player->ccl, player->bitrate);
#endif
            }
            gst_tag_list_free (tags);
        }

        GstPad *pad = NULL;
        g_signal_emit_by_name (player->playbin, "get-video-pad", i, &pad); 
        if (pad) {
            GstCaps *caps = gst_pad_get_current_caps (pad);
            if (!caps || gst_caps_is_any (caps) || gst_caps_is_empty (caps)) {
                continue;
            }
            GstStructure *structure = gst_caps_get_structure (caps, 0);
            if (gst_structure_has_field (structure, "framerate")) {
                gint fps_n, fps_d; 
                gst_structure_get_fraction (structure, "framerate", &fps_n, &fps_d);
                player->framerate = ceil ((gdouble) fps_n / (gdouble) fps_d);
            }
            gst_caps_unref (caps);
            gst_object_unref (pad);
        }
    }
}

static void stream_start_cb (GstBus * bus, GstMessage * msg, Player *player)
{
    /* gets the duration of the stream and send it to the ccl */
    gst_element_query_duration (player->playbin, GST_FORMAT_TIME, &player->duration);
#ifdef USE_CCL
    set_notifier_duration (player->ccl, player->duration/GST_SECOND);
#endif
    /* starts a timer to update the current playing position */
    g_timeout_add (POSITION_UPDATE_INTERVAL, (GSourceFunc) update_position, player);
}

int main (int argc, char * argv[])
{
    GstStateChangeReturn res;
    GstBus *bus;
    Player _player;
    Player *player = &_player;

    if (argc < 2) {
        g_print ("usage: %s <uri>\n", argv[0]);
        return -1;
    }

    /* initializes the gstreamer */
    gst_init (&argc, &argv);

#ifdef USE_CCL
    /* initialized the ccl library */
    init_ccl();
#endif
    
    /* creates a playbin */
    player->playbin = gst_element_factory_make ("playbin", "player");
    g_assert (player->playbin);

    /* registers the signal callbacks to the gstreamer */
    bus = gst_pipeline_get_bus (GST_PIPELINE (player->playbin));
    gst_bus_add_signal_watch (bus);
    g_signal_connect (bus, "message::eos",
                      G_CALLBACK (eos_cb), player);
    g_signal_connect (bus, "message::error",
                      G_CALLBACK (error_cb), player);
    g_signal_connect (bus, "message::warning",
                      G_CALLBACK (warning_cb), player);
    g_signal_connect (bus, "message::new-clock",
                      G_CALLBACK (new_clock_cb), player);
    g_signal_connect (bus, "message::clock-lost",
                      G_CALLBACK (clock_lost_cb), player);
    g_signal_connect (bus, "message::buffering",
                      G_CALLBACK (buffering_cb), player);
    g_signal_connect (bus, "message::state-changed",
                      G_CALLBACK (state_changed_cb), player);
    g_signal_connect (bus, "message::tag",
                      G_CALLBACK (tag_cb), player);
    g_signal_connect (bus, "message::stream-start",
                      G_CALLBACK (stream_start_cb), player);
    gst_object_unref (bus);

    /* sets the playing streamer url */
    player->location = g_strdup (argv[1]);
    g_object_set (G_OBJECT (player->playbin), "uri", player->location, NULL);

#ifdef USE_CCL
    /* creates a ccl session just before the playback */
    player->ccl = create_session (create_contentinfo(player->location));
    attach_session (player->ccl, player);
#endif

    /* starts the playback */
    res = gst_element_set_state (player->playbin, GST_STATE_PLAYING);
    if (res == GST_STATE_CHANGE_FAILURE) {
        g_print ("could not play\n");
        return -1;
    } else if (res == GST_STATE_CHANGE_NO_PREROLL) {
        player->is_live = TRUE;
    }

    /* runs the main loop */
    player->loop = g_main_loop_new (NULL, TRUE);
    g_main_loop_run (player->loop);

    /* cleans up the gstreamer */
    gst_element_set_state (player->playbin, GST_STATE_NULL);
    gst_object_unref (player->playbin);

    g_main_loop_unref (player->loop);

#ifdef USE_CCL
    /* cleans up the ccl library */
    cleanup_ccl();
#endif

    return 0;
}
