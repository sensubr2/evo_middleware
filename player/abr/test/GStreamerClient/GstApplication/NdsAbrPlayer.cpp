// Unsupported ABR-Client test application

#include "NdsAbrPlayer.h"
#include <string.h>
#include <stdio.h>

#define G_TIMEOUT_INTERVAL 100
#define DEFAULT_PIPELINE_BUFFER 10000000


static void on_pad_added(GstElement *element, GstPad     *pad, gpointer    data);
static void on_pad_removed(GstElement *element, GstPad     *pad, gpointer    data);
static void on_queue_underrun(GstElement *queue, gpointer user_data);
static gboolean bus_callback(GstBus *bus, GstMessage *message, gpointer *ptr);
int createPipeline(NdsApplication *app, char* url);
gboolean bufferContent(gpointer user_data);
void* gstreamerInstance(void* user_data);
void* checkForInput(gpointer user_data);
void logger(const NdsApplication* const app, LogLevel logLevel, const char* const format, ...);
void finalizeApp(NdsApplication *app);
void ndsAppInit(NdsApplication *app);
void printUsage();
void startBufferContentTimer(NdsApplication* app);


enum { DATETIME, NICK, SEPARATOR, MESG, WINP, };


/* NdsAbrSrc creates pads dynamically. This callback catches the pad-added
 * signal and links the new pad to the rest of the pipeline
 */
static void
on_pad_added (GstElement *element, GstPad *pad, gpointer data)
{
    NdsApplication *app = (NdsApplication *) data;
    GstPad *audioPad;
    GstPad *videoPad;

    videoPad = gst_element_get_compatible_pad(app->videoParser, pad, NULL);
    if(videoPad != NULL) {
        logger(app, LOG_WARN, "Dynamic video pad created, linking...\n");
        gst_pad_link(pad, videoPad);
        gst_object_unref(videoPad);
    } else {
        audioPad = gst_element_get_compatible_pad(app->audioBin, pad, NULL);
        if(audioPad != NULL) {
            (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);
            logger(app, LOG_WARN, "Dynamic audio pad created, linking...\n");
            gst_bin_add(GST_BIN(app->pipeline), app->audioBin);
            gst_pad_link(pad, audioPad);
            gst_object_unref(audioPad);
            app->binInPipeline = TRUE;
            (void)gst_element_set_state(GST_ELEMENT(app->audioBin), GST_STATE_PLAYING);
            (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PLAYING);
        } else {
            logger(app, LOG_ERROR, "Couldn't link dynamic pad\n");
        }
    }
}

static void
on_pad_removed (GstElement *element, GstPad *pad, gpointer data)
{
    NdsApplication *app = (NdsApplication *) data;

    if(app->binInPipeline) {
        logger(app, LOG_TRACE, "Dynamic pad destroyed, refreshing...\n");
        (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);

        (void)gst_element_set_state(GST_ELEMENT(app->audioBin), GST_STATE_NULL);

        gst_object_ref(app->audioBin);
        gst_bin_remove(GST_BIN(app->pipeline), app->audioBin);
        app->binInPipeline = FALSE;

        (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PLAYING);
    }
}


/* This callback catches the underrun signal from the various queues in the
 * pipeline.  Since the A/V may be offset in the stream, we need to keep some
 * data buffered in the pipeline itself. This function tells the pipeline to
 * wait until the buffer (preroll) is full.  We also double the buffer every
 * time this is called to avoid future stalls/stutter.
 */
static void
on_queue_underrun (GstElement *queue, gpointer user_data)
{
    NdsApplication *app = (NdsApplication*)user_data;


    app->pipelineBuffer = app->pipelineBuffer * 2;
    (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);
    startBufferContentTimer(app);

    logger(app, LOG_TRACE, "queue underrun, doubling preroll to %f seconds\n", app->pipelineBuffer / (double)GST_SECOND);
}


/* Handle messages posted to the GST bus */
static gboolean bus_callback(GstBus *bus, GstMessage *message, gpointer *ptr)
{
    NdsApplication *app = (NdsApplication*)ptr;


    switch(GST_MESSAGE_TYPE(message)) {
    case GST_MESSAGE_ERROR:{
        gchar *debug;
        GError *err;

        gst_message_parse_error(message, &err, &debug);
        logger(app, LOG_ERROR, "%s %ld: %s", g_quark_to_string(err->domain), err->code, err->message);
        if(debug != NULL && debug[0] != 0) {
            logger(app, LOG_TRACE, debug);
        }
        
        if(g_error_matches(err, GST_RESOURCE_ERROR, GST_RESOURCE_ERROR_NOT_FOUND)) {
            // window closed
        }
        
        g_error_free(err);
        g_free(debug);
        g_main_loop_quit(app->loop);
    }
    break;
    case GST_MESSAGE_WARNING:{
        gchar *debug;
        GError *err;

        gst_message_parse_warning(message, &err, &debug);
        logger(app, LOG_WARN, "%s %ld: %s", g_quark_to_string(err->domain), err->code, err->message);
        if(debug != NULL && debug[0] != 0) {
            logger(app, LOG_TRACE, debug);
        }
        g_error_free(err);
        g_free(debug);
    }
    break;
    case GST_MESSAGE_INFO:{
        gchar *debug;
        GError *err;

        gst_message_parse_info(message, &err, &debug);
        logger(app, LOG_TRACE, "%s %ld: %s", g_quark_to_string(err->domain), err->code, err->message);
        if(debug != NULL && debug[0] != 0) {
            logger(app, LOG_TRACE, debug);
        }
        g_error_free(err);
        g_free(debug);
    }
    break;

    case GST_MESSAGE_ELEMENT:
        {
            const GstStructure *str = gst_message_get_structure (message);
            if(gst_structure_has_name(str, "AbrStatus")) {
                const GValue *type = gst_structure_get_value(str, "Type");
                const GValue *message = gst_structure_get_value(str, "Message");
                g_print("\nReceived %s of \"%s\" from ABR Client\n", g_value_get_string(type), g_value_get_string(message));
            } else {
                g_print("got message from %s, name %s\n", GST_MESSAGE_SRC_NAME(message),  gst_structure_get_name(str));
            }
        }
        break;
        
    case GST_MESSAGE_BUFFERING:
    {
        gint percent = 0;
        gst_message_parse_buffering (message, &percent);
        g_print("Buffering %d%%\n", percent);
        
        /*if( isVod && PLAYING)*/ {
            if(percent < 100) {
                gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);
            } else {
                gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PLAYING);
            }
        }
    }
    break;
    case GST_MESSAGE_RESET_TIME:
    {
        GstClockTime running_time = GST_CLOCK_TIME_NONE;
        gst_message_parse_reset_time (message, &running_time);
        if(GST_CLOCK_TIME_IS_VALID(running_time)) {
            g_print("Reset Time %" GST_TIME_FORMAT "\n", GST_TIME_ARGS(running_time));
        } else {
            g_print("Reset Time INVALID\n");
        }
    }
    break;
    case GST_MESSAGE_STATE_CHANGED: {
        GstState old_state, new_state;
    
        gst_message_parse_state_changed (message, &old_state, &new_state, NULL);
        g_print ("Element %s changed state from %s to %s.\n",
            GST_OBJECT_NAME (message->src),
            gst_element_state_get_name (old_state),
            gst_element_state_get_name (new_state));
    }
    break;    
    
    case GST_MESSAGE_CLOCK_LOST: {
        logger(app, LOG_TRACE, "Clock lost\n");
        gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);
        gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PLAYING);
    }
    break;

    case GST_MESSAGE_STREAM_STATUS: {
        GstStreamStatusType status;
        GstElement* owner;
        gst_message_parse_stream_status (message, &status, &owner);
        logger(app, LOG_TRACE, "Stream-Status: %d for %s\n", status, GST_OBJECT_NAME (message->src));
    }
    break;

    case GST_MESSAGE_EOS:
        logger(app, LOG_TRACE, "End of stream\n");
        g_print("\nGot end of stream message, exiting...\n");
        g_main_loop_quit(app->loop);
        break;

    default:
        logger(app, LOG_TRACE, "got unhandled message: %s\n", GST_MESSAGE_TYPE_NAME(message));
        break;
    }

    return TRUE;
}

GstPadProbeReturn cb_output_data(GstPad *pad,
                        GstPadProbeInfo *info,
                        gpointer user_data)
{
    NdsApplication* app = (NdsApplication*)user_data;
    GstBuffer *buffer = GST_PAD_PROBE_INFO_BUFFER (info);
    GstClockTime pts = GST_BUFFER_PTS(buffer);

    if(GST_CLOCK_TIME_IS_VALID(pts)) {
        /*GError* err = g_error_new(GST_STREAM_ERROR, GST_STREAM_ERROR_TOO_LAZY, "PTS: %llu", (guint64)(pts/90000));
        gst_bus_post(app->bus, gst_message_new_warning(GST_OBJECT(GST_ELEMENT(app->videoSink)), err, ""));
        g_error_free(err);*/

        GstEvent *event = gst_event_new_custom(GST_EVENT_CUSTOM_DOWNSTREAM_OOB, gst_structure_new("nds-abr-pts", "pts", G_TYPE_UINT64, pts, NULL));
        gst_element_send_event(app->ndsAbrSrc, event);
    }

    return GST_PAD_PROBE_OK;
}

/* Create the GST pipeline */
int createPipeline(NdsApplication *app, char* url) {
    app->pipeline = (GstPipeline*)gst_pipeline_new("NdsPipeline");
    app->bus = gst_pipeline_get_bus(app->pipeline);
    app->busWatchId = gst_bus_add_watch(app->bus, (GstBusFunc)bus_callback, app);
    gst_object_unref(app->bus);
    app->kill = FALSE;

    // Create the elements
    app->ndsAbrSrc    = gst_element_factory_make("ndsabrsrc", "ndsAbrSrc");
    if(!app->ndsAbrSrc) logger(app, LOG_ERROR, "No ndsabrsrc");
    app->audioParser  = gst_element_factory_make("aacparse", "audioParser");
    if(!app->audioParser) logger(app, LOG_ERROR, "No aacparse");
    app->audioQueue   = gst_element_factory_make("queue", "audioQueue");
    if(!app->audioQueue) logger(app, LOG_ERROR, "No audioQueue");
    app->audioDecoder = gst_element_factory_make("avdec_aac", "audioDecoder");
    if(!app->audioDecoder) logger(app, LOG_ERROR, "No avdec_aac");
    app->audioSink    = gst_element_factory_make("autoaudiosink", "audioSink");
    if(!app->audioSink) logger(app, LOG_ERROR, "No autoaudiosink");
    app->videoQueue   = gst_element_factory_make("queue", "videoQueue");
    if(!app->videoQueue) logger(app, LOG_ERROR, "No videoQueue");

    if (app->codec == CODEC_H264) {
        app->videoParser  = gst_element_factory_make("h264parse","videoParser");
        app->videoDecoder = gst_element_factory_make("avdec_h264", "videoDecoder");

    } else if (app->codec == CODEC_H265) {
        app->videoParser  = gst_element_factory_make("capsfilter", "videoParser");
        app->videoDecoder = gst_element_factory_make("avdec_h265", "videoDecoder");
        GstCaps* h265caps;
        h265caps = gst_caps_from_string("video/x-h265, stream-format=byte-stream");
        g_object_set(app->videoParser, "caps", h265caps, NULL);

    } else if (app->codec == CODEC_C265) {
        app->videoParser  = gst_element_factory_make("capsfilter", "videoParser");
        app->videoDecoder = gst_element_factory_make("c265dec", "videoDecoder");
        GstCaps* h265caps;
        if (app->resolution == 720) {
            h265caps = gst_caps_from_string("video/x-raw, format=I420, width=1280, "
                                            "height=720, framerate=30000/1001, aspect-ratio=16/9, "
                                            "pixel-aspect-ratio=1/1");

        } else if (app->resolution == 1080) {
            h265caps = gst_caps_from_string("video/x-raw, format=I420, width=1920, "
                                            "height=1080, framerate=30000/1001, aspect-ratio=16/9, "
                                            "pixel-aspect-ratio=1/1");
        }

        g_object_set(app->videoParser, "caps", h265caps, NULL);
    }

    if(!app->videoParser) logger(app, LOG_ERROR, "No video parser");
    if(!app->videoDecoder) logger(app, LOG_ERROR, "No video decoder");

    app->videoConverter       = gst_element_factory_make("videoconvert", "videoConverter");
    if(!app->videoConverter) logger(app, LOG_ERROR, "No videoconvert");
    app->videoScaler          = gst_element_factory_make("videoscale", "videoScaler");
    if(!app->videoScaler) logger(app, LOG_ERROR, "No videoscale");
    app->videoSink            = gst_element_factory_make("autovideosink", "videoSink");
    if(!app->videoSink) logger(app, LOG_ERROR, "No autovideosink");

    if (!app->pipeline || !app->ndsAbrSrc || !app->audioParser ||
        !app->audioQueue || !app->audioDecoder || !app->audioSink ||
        !app->videoQueue || !app->videoConverter || !app->videoScaler ||
        !app->videoSink || !app->videoParser || !app->videoDecoder) {
        logger(app, LOG_ERROR, "Error creating pipeline\n");
        return -1;
    }

    //Set element properties
    g_object_set(app->ndsAbrSrc, "location", url, NULL);
    g_object_set(app->ndsAbrSrc, "delivery", 1, NULL);
    g_object_set(app->ndsAbrSrc, "abr-debug", app->abrDebug, NULL);
    g_object_set(app->ndsAbrSrc, "async-http", app->abrAsyncHttp, NULL);
    g_object_set(app->videoQueue, "max-size-time", 0,
                 "max-size-bytes", 0, "max-size-buffers", 0, NULL);
    g_object_set(app->audioQueue, "max-size-time", 0,
                 "max-size-bytes", 0, "max-size-buffers", 0, NULL);

    if (app->sinkSync == FALSE) {
        g_object_set(app->videoSink, "sync", FALSE, NULL);
        g_object_set(app->audioSink, "sync", FALSE, NULL);
    }

    g_object_set(app->audioSink, "provide-clock", FALSE, NULL);

    if (app->altAudio != NULL) {
        g_object_set(app->ndsAbrSrc, "alt-audio", app->altAudio, NULL);
    }
    
    g_object_set(app->ndsAbrSrc, "decrypt-key", app->decryptKey, NULL);

    app->audioBin = gst_bin_new("audioBin1");
    gst_bin_add_many(GST_BIN(app->audioBin), app->audioParser, app->audioQueue, app->audioDecoder,
                     app->audioSink, NULL);
    app->binInPipeline = FALSE;


    // Add elements to the pipeline
    gst_bin_add_many(GST_BIN(app->pipeline), app->ndsAbrSrc,
                      app->videoParser, app->videoQueue,
                     app->videoDecoder, app->videoConverter, app->videoScaler,
                     app->videoSink, NULL);

    // Link the pieces we can link now.  NdsAbrSrc will be linked dynamically
    gst_element_link_many(app->audioParser, app->audioQueue,
                          app->audioDecoder, app->audioSink, NULL);

    gst_element_link_many(app->videoParser, app->videoQueue,
                          app->videoDecoder, app->videoConverter, app->videoScaler,
                          app->videoSink, NULL);

    {
        GstPad* innerPad = gst_bin_find_unlinked_pad(GST_BIN(app->audioBin), GST_PAD_SINK);
        gst_element_add_pad(app->audioBin, gst_ghost_pad_new("ghostAudio", innerPad));
    }

    // Connect our signal handlers
    g_signal_connect(app->ndsAbrSrc, "pad-added", G_CALLBACK(on_pad_added), app);
    g_signal_connect(app->ndsAbrSrc, "pad-removed", G_CALLBACK(on_pad_removed), app);
    g_signal_connect(app->audioQueue, "underrun", G_CALLBACK(on_queue_underrun), app);
    g_signal_connect(app->videoQueue, "underrun", G_CALLBACK(on_queue_underrun), app);

    {
        GstPad *pad = gst_element_get_static_pad (app->videoSink, "sink");
        gst_pad_add_probe (pad, GST_PAD_PROBE_TYPE_BUFFER, cb_output_data, app, NULL);
        gst_object_unref (pad);
    }

//gst_pipeline_use_clock(app->pipeline, gst_element_provide_clock(app->ndsAbrSrc));

    return 0;
}


/* This callback is installed on the g_main_loop.  Return true to keep
 * buffering, Return false to stop buffering.  See documentation for
 * g_timeout_add
*/
gboolean bufferContent(gpointer user_data) {
    NdsApplication* app = (NdsApplication*)user_data;
    guint64 currentVideoDepth, currentAudioDepth;
    guint pipelineBuffer;

    pipelineBuffer = app->pipelineBuffer;
    g_object_get(app->videoQueue, "current-level-time", &currentVideoDepth, NULL);
    /*if(app->binInPipeline) {
        g_object_get(app->audioQueue, "current-level-time", &currentAudioDepth, NULL);
    } else*/ {
        currentAudioDepth = pipelineBuffer + 1;
    }

    if ((currentVideoDepth <= pipelineBuffer) || (currentAudioDepth <= pipelineBuffer)) {
        return TRUE;
    } else {
        g_print("Unpausing pipeline, buffers full enough\n");
        app->bufferContentId = 0;
        gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PLAYING);
        return FALSE;
    }
}

void startBufferContentTimer(NdsApplication* app) {
    if(app->bufferContentId == 0) {
        app->bufferContentId = g_timeout_add(G_TIMEOUT_INTERVAL, bufferContent, app);
    }
}

gboolean processCommand(NdsApplication* app) {
    gboolean getMore = TRUE;
    if(app->inputCommandStr->len > 0) {
        gchar **cmds = g_strsplit(app->inputCommandStr->str, " ", -1);
        if(g_strcmp0(cmds[0], "seek") == 0) {
            char* value = cmds[1];
            if (value != NULL) {
                guint64 seekTime = g_ascii_strtoull(value, NULL, 10) * GST_SECOND;
                g_print("seeking to %" G_GUINT64_FORMAT " ns from start\n", seekTime);
                gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);
                gst_element_seek(GST_ELEMENT(app->pipeline), 1.0,
                    GST_FORMAT_TIME,
                    GST_SEEK_FLAG_FLUSH,
                    GST_SEEK_TYPE_SET, seekTime,
                    GST_SEEK_TYPE_NONE, GST_CLOCK_TIME_NONE);
                startBufferContentTimer(app);
            } else {
                g_printerr("seek value required\n");
            }
        } else if (g_strcmp0(cmds[0], "pause") == 0) {
            GstStateChangeReturn state_ret = gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);
            if (state_ret == GST_STATE_CHANGE_FAILURE) {
                g_printerr("state change failed\n");
                getMore = FALSE;
            }
        } else if (g_strcmp0(cmds[0], "play") == 0) {
            GstStateChangeReturn state_ret = gst_element_set_state(GST_ELEMENT(app->pipeline),
                GST_STATE_PLAYING);
            if (state_ret == GST_STATE_CHANGE_FAILURE) {
                g_printerr("state change failed\n");
                getMore = FALSE;
            }
        } else if (g_strcmp0(cmds[0], "ffwd") == 0) {
            char* value = cmds[1];
            if (value != NULL) {
                long ffwdRate = strtol(value, NULL, 10);

                g_print("Changing to FFWD rate: %ld\n", ffwdRate);
                GstEvent* stepEvent = gst_event_new_step(GST_FORMAT_TIME, 0, 1.0 * ffwdRate, TRUE, FALSE);
                if(stepEvent) {
                    g_printerr("Created step event\n");
                    if(app->ndsAbrSrc) {
                        (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);

                        if(app->binInPipeline) {
                            // GstEvent *eos = gst_event_new_eos();

                            (void)gst_element_set_state(GST_ELEMENT(app->audioBin), GST_STATE_NULL);

                            gst_object_ref(app->audioBin);
                            gst_bin_remove(GST_BIN(app->pipeline), app->audioBin);
                            app->binInPipeline = FALSE;
                        }


                        if(gst_element_send_event(app->ndsAbrSrc, stepEvent)) {
                            g_printerr("step event handled\n");
                        } else {
                            g_printerr("step event NOT handled\n");
                        }
                        (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PLAYING);
                    } else {
                        g_printerr("No src to send step event to\n");
                        gst_event_unref(stepEvent);
                    }
                } else {
                    g_printerr("creating step event failed\n");
                }
            } else {
                g_printerr("ffwd value required\n");
            }
        } else if (g_strcmp0(cmds[0], "help") == 0) {
            g_print("Commands are:\n"
                "\tseek <time>\t<time> is relative to start of presentation\n"
                "\tpause\n"
                "\tplay\n"
                "\tffwd <speed>\n"
                "\tquit\n");

        } else if (g_strcmp0(cmds[0], "quit") == 0) {
            getMore = FALSE;
        }
        g_strfreev(cmds);
    }
    if(getMore) {
        g_print("gst>> ");
    }
    return getMore;
}

gboolean addCharToInput(NdsApplication* app, gchar ch) {
    gboolean getMore = TRUE;
    switch(ch)
    {
    case '\n':
        getMore = processCommand(app);
        g_string_truncate(app->inputCommandStr, 0);
        break;
    case '\r':
        // ignored
        break;
    case '\t':
        // treat like space
        getMore = addCharToInput(app, ' ');
        break;
    case ' ':
        if(app->inputCommandStr->len == 0) {
            // ignore
        } else {
            g_string_append_c(app->inputCommandStr, ch);
        }
        break;
    default:
        g_string_append_c(app->inputCommandStr, ch);
        break;
    }
    return getMore;
}

gboolean consoleDataReader(GIOChannel *source,
            GIOCondition condition,
            gpointer user_data)
{
    NdsApplication* app = (NdsApplication*)user_data;
    gchar in;
    GError *error = NULL;
    gboolean result = FALSE;
    switch (g_io_channel_read_chars(source, &in, 1, NULL, &error)) {
    case G_IO_STATUS_NORMAL:
        if(!addCharToInput(app, in)) {
            finalizeApp(app);
        } else {
            result = TRUE;
        }
        break;
    case G_IO_STATUS_ERROR:
        g_printerr("IO error: %s\n", error->message);
        g_error_free(error);
        break;
    case G_IO_STATUS_EOF:
        g_warning ("No input data available");
        result = TRUE;
        break;
    case G_IO_STATUS_AGAIN:
        result = TRUE;
        break;
    default:
      g_return_val_if_reached (FALSE);
      break;
    };
    return result;
}

guint startConsoleReader(NdsApplication* app) {
    GIOChannel *ioChannel = NULL;
#ifdef G_OS_WIN32
    ioChannel = g_io_channel_win32_new_fd(_fileno(stdin));
#else
    ioChannel = g_io_channel_unix_new(fileno(stdin));
#endif
    guint readerId = g_io_add_watch(ioChannel, G_IO_IN, consoleDataReader, app);
    g_io_channel_unref(ioChannel);
    g_print("gst>> ");
    return readerId;
}

/* Create a gstreamer instance.  Should be called inside pthread_create */
void* gstreamerInstance(void* user_data) {
    NdsApplication* app = (NdsApplication*)user_data;

    (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_PAUSED);
    app->loop = g_main_loop_new(NULL, FALSE);
    startBufferContentTimer(app);
    startConsoleReader(app);
    g_main_loop_run(app->loop);
    
    g_print("\nShutting down\n");

    // abort input thread
    app->kill = TRUE;
        
    // shutdown playback
    (void)gst_element_set_state(GST_ELEMENT(app->pipeline), GST_STATE_NULL);

    gst_object_unref(app->pipeline);
    if(app->binInPipeline) {
        app->audioBin = NULL;
    } else {
        gst_object_unref(app->audioBin);
    }
    app->binInPipeline = FALSE;

    g_source_remove(app->busWatchId);
    g_main_loop_unref(app->loop);

    g_free(app->altAudio);
    g_free(app->decryptKey);

    return NULL;
}

void ndsAppInit(NdsApplication *app) {
    app->abrDebug = FALSE;
    app->abrAsyncHttp = TRUE;
    app->codec = CODEC_H264;
    app->sinkSync = TRUE;
    app->resolution = -1;
    app->logLevel = LOG_ERROR;
    app->altAudio = NULL;
    app->pipelineBuffer = DEFAULT_PIPELINE_BUFFER;
    app->bufferContentId = 0;
    app->inputCommandStr = g_string_new(NULL);
    app->decryptKey = NULL;
}


void finalizeApp(NdsApplication *app) {
    g_print("cleaning up...\n");
    g_string_free(app->inputCommandStr, TRUE);
    app->inputCommandStr = NULL;
    g_main_loop_quit(app->loop);
}


void logger(const NdsApplication* const  app, LogLevel logLevel, const char* const format, ...) {
    char message[1024] = "";
    {
        va_list args;
        va_start(args, format);
        vsnprintf(message, 1024, format, args);
        va_end(args);
    }
    if (logLevel <= app->logLevel) {
        g_print("NdsApplication: %s\n", message);
    }
}

gboolean verbose_option_handler (const gchar *option_name,
                   const gchar *value,
                   gpointer data,
                   GError **error)
{
    LogLevel* logLevel = (LogLevel*)data;
    if(*logLevel < LOG_WARN) {
        *logLevel = LOG_WARN;
    } else if(*logLevel < LOG_TRACE) {
        *logLevel = LOG_TRACE;
    } else {
        // already at max log level
    }
    return TRUE;
}

gboolean parseOpts_glib(int argc, char *argv[], char** url, NdsApplication* app) {
    gboolean parsedSuccessfully = TRUE;
    GOptionContext *context = g_option_context_new ("<url> - NDS ABR GStreamer Client");
    g_option_context_set_summary(context, "<url> = URL to content (mpd, m3u8, ptr)\n"
        "\nOnce initialized the following commands are valid:\n"
        "\tseek <time>\t<time> is relative to start of presentation\n"
        "\tpause\n"
        "\tplay\n"
        "\tffwd <speed>\n"
        "\tquit");
    {
        gdouble bufferLevel = 0;
        gchar *codec = NULL;
        gboolean debug = app->abrDebug;
        gboolean asyncHttp = app->abrAsyncHttp;
        gint resolution = 0;
        gboolean sync = app->sinkSync;
        gchar *language = NULL;
        gchar *key = NULL;
        GOptionEntry entries[] =
        {
            { "bufferLevel", 'b', 0, G_OPTION_ARG_DOUBLE, &bufferLevel, "Pipeline buffer level in seconds", "N" },
            { "codec", 'c', 0, G_OPTION_ARG_STRING, &codec, "set codec={h264,c265,h265}", "codec" },
            { "verbose", 'v', G_OPTION_FLAG_NO_ARG, G_OPTION_ARG_CALLBACK, reinterpret_cast<void*>(static_cast<GOptionArgFunc>(verbose_option_handler)), "Be verbose", NULL },
            { "debug", 'd', 0, G_OPTION_ARG_NONE, &debug, "Enable ABR library debugging", NULL },
            { "asyncHttp", 'a', G_OPTION_FLAG_REVERSE, G_OPTION_ARG_NONE, &asyncHttp, "Turn off Async HttpClient, use synchronous client", NULL },
            { "resolution", 'r', 0, G_OPTION_ARG_INT, &resolution, "Set resolution R=(720 or 1080, required for h265)", "R" },
            { "sync", 's', G_OPTION_FLAG_REVERSE, G_OPTION_ARG_NONE, &sync, "Turn off a/v sink synchronization",NULL },
            { "language", 'l', 0, G_OPTION_ARG_STRING, &language, "Select alternate audio language", "lang" },
            { "decryptKey", 'k', 0, G_OPTION_ARG_STRING, &key, "Provide decryption key", NULL },
            { NULL }
        };
        LogLevel logLevel = app->logLevel;
        
        {
            // verbose_option_handler needs a pointer to be passed in for the data parameter
            // Set it here when we create the group
            GOptionGroup *mainGroup = NULL;
            mainGroup = g_option_group_new (NULL, NULL, NULL, &logLevel, NULL);
            g_option_group_add_entries (mainGroup, entries);
            g_option_context_set_main_group (context, mainGroup);
        }

        {
            GError *error = NULL;
            if (!g_option_context_parse (context, &argc, &argv, &error)) {
                parsedSuccessfully = FALSE;
                g_print ("option parsing failed: %s\n", error->message);
                g_clear_error(&error);
            } else {

                if(bufferLevel != 0) {
                    if (bufferLevel < 0) {
                        bufferLevel = -bufferLevel;
                    }

                    while (bufferLevel < 60000) {
                        bufferLevel *= 1000;
                    }
                    app->pipelineBuffer = bufferLevel;
                }

                if(codec != NULL) {
                    if (strcmp(codec,"h264") == 0) {
                        app->codec = CODEC_H264;

                    } else if (strcmp(codec,"c265") == 0) {
                        app->codec = CODEC_C265;

                    } else if (strcmp(codec,"h265") == 0) {
                        app->codec = CODEC_H265;

                    } else {
                        g_printerr("unknown codec: \"%s\"\n", codec);
                        parsedSuccessfully = FALSE;
                    }
                }

                app->abrDebug = debug;
                app->abrAsyncHttp = asyncHttp;

                if(resolution != 0) {
                    app->resolution = resolution;
                    if ((app->resolution != 720) && (app->resolution != 1080)) {
                        g_printerr("resolution not supported\n");
                        parsedSuccessfully = FALSE;
                    }
                }

                app->sinkSync = sync;

                if(language != NULL) {
                    g_print("Attempting to select alternate audio tag: %s\n", language);
                    app->altAudio = g_strdup(language);
                }
                
                if(key != NULL) {
                    gchar *hexKey = key;
                    if(g_str_has_prefix(key, "0x") || g_str_has_prefix(key, "0X")) {
                        hexKey = key + 2;
                    }
                    if(strlen(hexKey) == 32) {
                        app->decryptKey = g_strdup(hexKey);
                    } else {
                        g_print("Ignoring invalid decryptKey: %s\n", key);
                    }
                }

                app->logLevel = logLevel;

                if(argc >= 2) {
                    *url = argv[1];
                    g_print("Playing URL %s\n", *url);
                } else {
                    g_print("URL not specified\n");
                    parsedSuccessfully = FALSE;
                }

                if ((app->codec == CODEC_C265) && (app->resolution == -1)) {
                    g_printerr("H265 selected without specifying resolution\n");
                    parsedSuccessfully = FALSE;
                }
            }
        }

        g_free(codec);
        g_free(language);
        g_free(key);
    }
    g_option_context_free(context);
    return parsedSuccessfully;
}

int main(int argc, char *argv[])
{
    GError *err = NULL;
    if(gst_init_check(NULL, NULL, &err)) {
        NdsApplication NdsApp;
        NdsApplication *app = &NdsApp;
        char* url = NULL;

        ndsAppInit(app);

        {
            gchar **args;
#ifdef G_OS_WIN32
            args = g_win32_get_command_line ();
#else
            args = g_strdupv(argv);
#endif
            char* argUrl = NULL;
            if(!parseOpts_glib(argc, args, &argUrl, app)) {
                g_strfreev(args);
                exit(1);
            }
            if(argUrl != NULL) {
                url = g_strdup(argUrl);
            }
            g_strfreev(args);
        }

        if(createPipeline(app, url) == 0) {
            gstreamerInstance(app);
        }
        g_free(url);
        g_print("exiting\n");
        return 0;
    } else {
        g_print("ERROR: %s %d: %s", g_quark_to_string(err->domain), err->code, err->message);
        g_clear_error(&err);
        return 1;
    }
}
