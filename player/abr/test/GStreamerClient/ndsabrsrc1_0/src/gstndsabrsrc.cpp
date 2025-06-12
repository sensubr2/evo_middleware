/*
 * Copyright (c) 2015: Cisco Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in Cisco Limited and
 * may not be used except in accordance with the terms of the license that you
 * have entered into with Cisco Limited. Use of this material without an express
 * license from Cisco Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */

/**
 * SECTION:element-ndsabrsrc
 *
 *
 * <refsect2>
 * <title>Example launch line</title>
 * |[
 * gst-launch-1.0 ndsabrsrc location=http://10.86.61.161/AppleHLS2Seconds/leno_hls.m3u8
 *      delivery=ts ! tsdemux name=dem ! aacparse ! queue max-size-time=0 ! avdec_aac
 *      ! autoaudiosink dem. !  multiqueue use-buffering=true ! h264parse ! queue
 *      ! avdec_h264 ! videoconvert ! videoscale ! autovideosin
 * ]|
 * </refsect2>
 */


/* Data Flow:
 * =========
 * The ABR library currently handles all HTTP transactions and is initialized in
 * ABRInitSession.  For ES delivery, the ABRHandleAllPES is registered with the
 * library, and all A/V data flows through this callback. For TS delivery, data
 * flows through the ABRHandleData callback.  TS Delivery can only be enabled
 * for TS based formats (this plugin does NOT perform conversion from ISO to
 * TS).
 *
 * ABRHandleAllPES and ABRHandleData are responsible for copying the data out of
 * the library, allowing the library to free the passed memory after the
 * respective callback returns. The data is copied into a Gstreamer buffer then
 * sent to gst_nds_abr_src_feed_data.
 *
 * gst_nds_abr_src_feed_data attempts to discover the codec of the media
 * contained in the buffer and checks if there is a pad for that media type. if
 * there is no pad, one is created and initialized dynamically.  Caps are
 * assigned to the pad, and the buffer is pushed out. The buffer will be freed
 * by a downstream element (unless we need to discard it for some reason)
 */

/* FIXME:
 * This element is currently written as a 'source', but it does not conform to
 * gstreamer source requirements.  Namely, we handle the http protocol but only
 * URIs that are ABR manifests. A real HTTP source in gstreamer should be able
 * to handle any URI. Really, this plugin should be set up as a demuxer.  There
 * are two possible options:
 *      1. (Best option) Write http downloader callbacks that use the gstreamer
 *         http downloader API and pass them into the ABR lfibrary instead of
 *         the curl-based http downloader.
 *      2. (Workaround) Use souphttpsrc to download the MPD and pass it into
 *         this 'demux' plugin, then continue to download segments with curl
 *
 * This plugin implements the URI handler interface as a temporary workaround
 * for the problem above - you can set the element rank to GST_RANK_PRIMARY to
 * get playbin to recognize this as an HTTP source. If you do this playbin
 * should work but the pipeline will blow up if you try to give it a URI to
 * something other than an ABR manifest.
 *
 * This plugin works with HEVC, but you need to specify the caps in the pipeline:
 *  One example of a launch command (uses libde265dec)
 *    gst-launch-1.0 ndsabrsrc location=
 *       http://10.86.61.161/isobmff/HEVC/HeatCelticsGame7_AC_HEVC_DASH_2s_seg_1280x720_5000kbps.mpd
 *       delivery=es name=dem ! video/x-h265, framerate=30000/1001 !
 *       multiqueue use-buffering=true ! libde265dec mode=raw ! queue ! videoconvert
 *       ! videoscale ! autovideosink dem. ! queue max-size-buffers=0 max-size-time=0
 *       max-size-bytes=0 ! aacparse ! avdec_aac ! autoaudiosink
 *
 *  Another example of a launch command (uses avdec_h265)
 *    gst-launch-1.0 ndsabrsrc location=
 *       http://hex.uk.nds.com/ABR/dash_iso/HEVC_BigBuckBunnyTrailer_1080p/bbbHEVC.mpd
 *       delivery=es override-video-caps=true name=dem ! aacparse ! queue !
 *       avdec_aac ! autoaudiosink dem. ! video/x-h265,
 *       stream-format=byte-stream, alignment=au, framerate=30000/1001 ! queue !
 *       avdec_h265 "max-threads=4" ! videoconvert ! videoscale ! autovideosink 
 *
 * You have to specify the caps because at the time of writing the gst typefind
 * functions do not recognize HEVC.  This issue should be resolved by the
 * community or we can contribute the typefind functionality back to the gst
 * community.
 */

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include "gstndsabrsrc.h"
#include "gstDecryptor.h"

#include <gst/base/gsttypefindhelper.h>
#include <gst/gststructure.h>
#include <string.h>


GST_DEBUG_CATEGORY_STATIC (gst_nds_abr_src_debug);
#define GST_CAT_DEFAULT gst_nds_abr_src_debug
#define PLUGIN_NAME(NAME) NAME
#define TYPE_FIND_MIN_SIZE 2048
#define PTS_GAP_GUARD (500*1000*1000)

enum
{
    PROP_0,
    PROP_LOCATION,
    PROP_DELIVERY,
    PROP_ABRDEBUG,
    PROP_ALTAUDIO,
    PROP_OVERRIDE_VIDEO_CAPS,
    PROP_ENABLE_PANDA,
    PROP_ASYNC_HTTP,
    PROP_DECRYPT_KEY
};

#define VIDEO_CAPS                      \
        GST_STATIC_CAPS (               \
                "video/x-h265;"         \
                "video/x-h264;"         \
                "video/x-raw;"          \
                "video/mpegts;"         \
        )

static GstStaticPadTemplate audiotemplate =
    GST_STATIC_PAD_TEMPLATE ("asrc",
                             GST_PAD_SRC,
                             GST_PAD_SOMETIMES,
                             GST_STATIC_CAPS("audio/mpeg")
);

static GstStaticPadTemplate videotemplate =
    GST_STATIC_PAD_TEMPLATE ("vsrc",
                             GST_PAD_SRC,
                             GST_PAD_SOMETIMES,
                             VIDEO_CAPS
);

/* These routines manipulate gstreamer */
static void gst_nds_abr_src_set_property (GObject * object, guint prop_id,
        const GValue * value, GParamSpec * pspec);
static void gst_nds_abr_src_get_property (GObject * object, guint prop_id,
        GValue * value, GParamSpec * pspec);
static AbrBuffer gst_nds_abr_src_allocate_buffer (GST_SRC_ELEMENT gstSrc,
        unsigned long dataSize);
static void gst_nds_abr_src_finalize (GObject * gobject);
static gboolean gst_nds_abr_src_set_location (GstNdsAbrSrc * src, const gchar * uri);
static gboolean gst_nds_abr_src_set_delivery_type (GstNdsAbrSrc * src, int deliveryType);
static gboolean gst_nds_abr_src_set_audio (GstNdsAbrSrc * src, const gchar * audio);
static GstStateChangeReturn gst_nds_abr_src_change_state (GstElement * element,
        GstStateChange transition);
static void gst_nds_abr_src_free_buffer (gpointer gstbuf);
static gboolean gst_nds_abr_src_event (GstPad * pad, GstObject *parent, GstEvent * event);
static gboolean gst_nds_abr_src_seek (GstNdsAbrSrc *src, GstEvent *event);
static gboolean gst_nds_abr_src_step (GstNdsAbrSrc *src, GstEvent *event);
void gst_nds_abr_src_feed_data(GST_SRC_ELEMENT gstElement, void* buffer,
        unsigned long long pts, BufferType bufferType);
void gst_nds_abr_src_send_event(GST_SRC_ELEMENT gstElement, AbrStreamSignal signal, GstPad *pad);
static void gst_nds_abr_src_uri_handler_init (gpointer g_iface,
        gpointer iface_data);
gboolean gst_nds_abr_src_init_pad(GstNdsAbrSrc* src, GstPad* pad, GstCaps *caps);
static gboolean gst_nds_abr_src_stop (GstElement * bsrc);

static gboolean gst_nds_abr_src_class_event (GstElement *element, GstEvent *event);
static GstClock* gst_nds_abr_src_class_clock(GstElement *element);


/* These routines manipulate the ABR library */
AbrBuffer ABRNewBufferWithOwner(GstMapInfo info, unsigned long length, GstBuffer* owner);
void ABRHandleData(ABR_SESSION s, const char* const ts, const unsigned long tsLength
#ifdef ABR_USE_STREAM_FLAGS
                  , const unsigned int streamFlags
#endif
);
void ABRHandleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals,
        const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);
void ABRDataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo,
        const int followingFlush, const int followingEcmPsiChange);
void ABRRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams, const int noOfStreams);
void ABRHandleAllPES(ABR_SESSION session, const ABR_PES *const pes
#ifdef ABR_USE_STREAM_FLAGS
                  , const unsigned int streamFlags
#endif
);
void ABRHandleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick);
void ABRCatchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo);
void ABRCatchContentEnd(ABR_SESSION session);
void ABRCatchStatusNotification(ABR_SESSION s, const enum ABR_STATUS status);
int ABRStartSession(ABR_SESSION session, char* url);
ABR_SESSION ABRInitSession(GstNdsAbrSrc *src);
void ABRFinalizeSession(ABR_SESSION session);
void ABRSessionLogger(const char *file, const int line, const int logLevel, const char *entry);

int ABRPreProcessAsync(ABR_SESSION,
                       const ABR_PREPROCESS_INFO *const preProcessInfo,
                       const unsigned char *const sourceData,
                       unsigned char *const intermediateBuffer,
                       unsigned char *const destinationBuffer,
                       const unsigned long dataLength,
                       ABR_PREPROCESS_RESULT *const result);
void ABRKeyUriChange(ABR_SESSION, const char *const uri);

#define gst_nds_abr_src_parent_class parent_class
G_DEFINE_TYPE_WITH_CODE (GstNdsAbrSrc, gst_nds_abr_src, GST_TYPE_ELEMENT,
        G_IMPLEMENT_INTERFACE (GST_TYPE_URI_HANDLER,
                gst_nds_abr_src_uri_handler_init));


/* Register delivery types as enum */
#define GST_TYPE_NDSABRSRC_DELIVERY (gst_nds_abr_src_delivery_get_type())
static GType
gst_nds_abr_src_delivery_get_type (void)
{
    static GType nds_abr_src_delivery_type = 0;
    static GEnumValue delivery_types[] = {
            { TS_DELIVERY, "TS delivery format (Only valid for TS formats"
                    "This plugin does NOT mux/convert non-TS-based streams",    "ts" },
            { ES_DELIVERY,  "ES deilvery format", "es"  },
            { 0, NULL, NULL },
    };

    if (!nds_abr_src_delivery_type) {
        nds_abr_src_delivery_type =
                g_enum_register_static("GstNdsAbrSrcDelivery",
                                       delivery_types);
    }

    return nds_abr_src_delivery_type;
}


/* initialize gstreamer-related items */
static void
gst_nds_abr_src_class_init (GstNdsAbrSrcClass * klass)
{
    GObjectClass *gobject_class;
    GstElementClass *gstelement_class;

    gobject_class = (GObjectClass *) klass;
    gstelement_class = (GstElementClass *) klass;

    gobject_class->set_property = GST_DEBUG_FUNCPTR (gst_nds_abr_src_set_property);
    gobject_class->get_property = GST_DEBUG_FUNCPTR (gst_nds_abr_src_get_property);
    gobject_class->finalize = GST_DEBUG_FUNCPTR (gst_nds_abr_src_finalize);

    gstelement_class->send_event = GST_DEBUG_FUNCPTR (gst_nds_abr_src_class_event);
    gstelement_class->provide_clock = GST_DEBUG_FUNCPTR (gst_nds_abr_src_class_clock);


    g_object_class_install_property(gobject_class,
                                    PROP_LOCATION,
                                    g_param_spec_string("location", "Location",
                                                        "Location to read from", "",
                                                        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(G_OBJECT_CLASS (klass),
                                    PROP_DELIVERY,
                                    g_param_spec_enum("delivery", "Delivery",
                                                      "Format of the delivered buffers",
                                                      GST_TYPE_NDSABRSRC_DELIVERY, TS_DELIVERY,
                                                      (GParamFlags)G_PARAM_READWRITE));

    g_object_class_install_property(G_OBJECT_CLASS (klass),
                                    PROP_ABRDEBUG,
                                    g_param_spec_boolean("abr-debug", "abrdebug",
                                                         "Print log messages from ABR library (for debug purposes)",
                                                         FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(G_OBJECT_CLASS (klass),
                                    PROP_OVERRIDE_VIDEO_CAPS,
                                    g_param_spec_boolean("override-video-caps", "OverrideVideoCaps",
                                                         "Override caps discovery for video stream.  Use this flag "
                                                         "with a caps filter if you have negotiation problems",
                                                         FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(gobject_class,
                                    PROP_ALTAUDIO,
                                    g_param_spec_string("alt-audio", "AltAudio",
                                                        "Select alternate audio", "",
                                                        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(G_OBJECT_CLASS (klass),
                                    PROP_ENABLE_PANDA,
                                    g_param_spec_boolean("enable-panda", "Panda",
                                                         "Enable/Disable PANDA adaptation algorithm",
                                                         FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    g_object_class_install_property(G_OBJECT_CLASS (klass),
                                    PROP_ASYNC_HTTP,
                                    g_param_spec_boolean("async-http", "AsyncHttp",
                                                         "Enable/Disable Async HttpClient Interface",
                                                         FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));
    
    g_object_class_install_property(G_OBJECT_CLASS (klass),
                                    PROP_DECRYPT_KEY,
                                    g_param_spec_string("decrypt-key", "AsyncHttp",
                                                         "Enable/Disable Async HttpClient Interface",
                                                         FALSE, (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS)));

    gst_element_class_add_pad_template(gstelement_class,
                                       gst_static_pad_template_get(&videotemplate));
    gst_element_class_add_pad_template(gstelement_class,
                                       gst_static_pad_template_get(&audiotemplate));

    gst_element_class_set_static_metadata(gstelement_class,
                                          "Nds Client Library wrapper",
                                          " ",
                                          " ",
                                          "ercunnin <ercunnin@cisco.com>");

    gstelement_class->change_state = GST_DEBUG_FUNCPTR (gst_nds_abr_src_change_state);
}

/* initialize the new element
 * initialize instance structure
 * FIXME: Some of these things should be configurable
 */
static void
gst_nds_abr_src_init (GstNdsAbrSrc * src)
{
    src->resetPtsOffset = TRUE;
    src->ptsOffset = 0;
    src->audioPadInitialized = FALSE;
    src->videoPadInitialized = FALSE;
    src->blockData = FALSE;
    src->seekOffset = 0;
    src->lastPts = 0;
    src->subtitleStreamId = 0;
    src->memoryPoolSize = 26999808;  //divisibe by 16 & 188
    src->livePointGuard = 0;
    src->audioStreamId = -1;
    src->videoStreamId = -1;
    src->lowestLogLevel = ABR_LOG_TRACE;
    src->abrLogging = FALSE;
    src->abrAsyncHttp = FALSE;
    src->audioCaps = gst_caps_from_string("ANY");
    src->videoCaps = gst_caps_from_string("ANY");
    src->altAudioMatch = NULL;
    /* type_find doesn't work well with video AU byte-stream. We'll leave it
     * disabled for video until such time as it's working better
     */
    src->overrideVideoCaps = TRUE;
    src->typeFindAudioBuffer = gst_buffer_new();
    src->typeFindVideoBuffer = gst_buffer_new();
    src->pandaEnabled = TRUE;

    src->myClock = (GstNdsAbrClock*)g_object_new(GSTNDSABR_TYPE_CLOCK, "name", "gstndsabrclock", NULL);

    if(src->myClock == NULL) {
        GST_DEBUG_OBJECT(src, "Failed to construct a GSTNDSABR_CLOCK in NDS ABR SRC");
    } else {
        GST_DEBUG_OBJECT(src, "Created clock");
    }

    src->lastDisplayPts = GST_CLOCK_TIME_NONE;

    GST_OBJECT_FLAG_SET(src, GST_ELEMENT_FLAG_SOURCE);
    GST_OBJECT_FLAG_SET(src, GST_ELEMENT_FLAG_PROVIDE_CLOCK);

    src->decryptIntermediateBufferLen = 4194304; // 4MB
    src->decryptIntermediateBuffer = new unsigned char[src->decryptIntermediateBufferLen];

    src->decryptionThreadPool = g_thread_pool_new(asyncDecryptFunc, src, 3, FALSE, NULL);
    src->decryptKey = g_bytes_new(NULL, 0);
}

static GstClock* gst_nds_abr_src_class_clock(GstElement *element) {
    GstNdsAbrSrc *src = GST_NDSABRSRC(element);
    GST_DEBUG_OBJECT(src, "Providing clock from NDS ABR SRC");
    return GST_CLOCK_CAST(gst_object_ref(GST_CLOCK_CAST(src->myClock)));
}

static void
gst_nds_abr_src_set_property (GObject * object, guint prop_id,
        const GValue * value, GParamSpec * pspec)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC(object);

    switch (prop_id) {
    case PROP_LOCATION:
    {
        const gchar *location;
        location = g_value_get_string(value);
        GST_DEBUG_OBJECT(src,  "Setting location property to %s\n", location);
        if (location == NULL) {
            GST_WARNING("location property cannot be NULL");
            goto done;
        }
        if (!gst_nds_abr_src_set_location(src, location)) {
            GST_WARNING("badly formatted location");
            goto done;
        }
        break;
    }
    case PROP_ALTAUDIO:
    {
        const gchar *altaudio;
        altaudio = g_value_get_string(value);
        GST_DEBUG_OBJECT(src,  "Setting alternative audio selection to %s\n", altaudio);
        if (altaudio == NULL) {
            goto done;
        }
        if (!gst_nds_abr_src_set_audio(src, altaudio)) {
            GST_WARNING("badly formatted audio selection");
            goto done;
        }
        break;
    }
    case PROP_DELIVERY:
    {
        gst_nds_abr_src_set_delivery_type(src, g_value_get_enum(value));
        break;
    }
    case PROP_ABRDEBUG:
    {
        src->abrLogging = g_value_get_boolean(value);
        break;
    }
    case PROP_OVERRIDE_VIDEO_CAPS:
    {
        src->overrideVideoCaps = g_value_get_boolean(value);
        break;
    }
    case PROP_ENABLE_PANDA:
    {
        src->pandaEnabled = g_value_get_boolean(value);
        break;
    }
    case PROP_ASYNC_HTTP:
    {
        src->abrAsyncHttp = g_value_get_boolean(value);
        break;
    }
    case PROP_DECRYPT_KEY:
    {
        const gchar *decryptKey;
        decryptKey = g_value_get_string(value);
        if (decryptKey == NULL) {
            goto done;
        }

        if(src->decryptKey != NULL) {
            g_bytes_unref(src->decryptKey);
            src->decryptKey = NULL;
        }

        int hexLen = strlen(decryptKey);
        GByteArray* byteKey = g_byte_array_new();
        for(int i = 0; i < hexLen; i += 2) {
            if(g_ascii_isxdigit(decryptKey[i]) && g_ascii_isxdigit(decryptKey[i+1])) {
                guint8 digit = g_ascii_xdigit_value(decryptKey[i]) * 16 + g_ascii_xdigit_value(decryptKey[i+1]);
                g_byte_array_append(byteKey, &digit, 1);
            } else {
                g_byte_array_free(byteKey, TRUE);
                byteKey = NULL;
                break;
            }
        }
        if(byteKey != NULL) {
            src->decryptKey = g_byte_array_free_to_bytes(byteKey);
        } else {
            src->decryptKey = g_bytes_new(NULL, 0);
        }
    }
    break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
    done:
    return;
}

static void
gst_nds_abr_src_get_property (GObject * object, guint prop_id,
        GValue * value, GParamSpec * pspec)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC(object);

    switch (prop_id) {
    case PROP_LOCATION:
        g_value_set_string(value, src->location);
        break;
    case PROP_ALTAUDIO:
        g_value_set_string(value, src->altAudioMatch);
        break;
    case PROP_DELIVERY:
        g_value_set_enum(value, src->deliveryType);
        break;
    case PROP_ABRDEBUG:
        g_value_set_boolean(value, src->abrLogging);
        break;
    case PROP_OVERRIDE_VIDEO_CAPS:
        g_value_set_boolean(value, src->overrideVideoCaps);
        break;
    case PROP_ENABLE_PANDA:
        g_value_set_boolean(value, src->pandaEnabled);
        break;
    case PROP_ASYNC_HTTP:
        g_value_set_boolean(value, src->abrAsyncHttp);
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
        break;
    }
}


/* entry point to initialize the plug-in
 * initialize the plug-in itself
 * register the element factories and other features
 */
static gboolean
ndsabrsrc_init (GstPlugin * ndsabrsrc)
{
    GST_DEBUG_CATEGORY_INIT(gst_nds_abr_src_debug, "ndsabrsrc", 0, "Template ndsabrsrc");
    return gst_element_register(ndsabrsrc, "ndsabrsrc", GST_RANK_NONE,
                                GST_TYPE_NDSABRSRC);
}

gboolean gst_nds_abr_src_init_pad(GstNdsAbrSrc* src, GstPad* pad, GstCaps *caps) {
    if (!(gst_pad_set_active(pad, TRUE) && gst_element_add_pad(GST_ELEMENT(src), pad))) {
        GST_ERROR("Dynamic pad creation failed");
        return FALSE;
    }

    /* Downstream elements might need a streamn start to initialize themselves */
    gst_nds_abr_src_send_event(src, ABR_STREAM_STREAM_START, pad);

    /* FIXME: gst_pad_set_caps will return false if caps are not fixed (our defaults
     * are not fixed) */
    gst_pad_set_caps(pad,  caps);
    gst_pad_set_element_private(pad, src);
    gst_pad_set_event_function(pad, &gst_nds_abr_src_event);

    /* Downstream elements might need a new segment to initialize themselves */
    gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, pad);

    return TRUE;
}

/* This is a helper function for gst_nds_abr_src_discover_caps.
 *
 * Use the typefind utility to discover the caps for a pad based on the data in
 * the buffer we are trying to send.  Typefind may fail if the first buffer is
 * too small, so accumulate TYPE_FIND_MIN_SIZE in a scratch buffer before
 * calling typefind.  If more data is needed, the data in gstbuf is merged into
 * the (provided) typefindscratch buffer, and this routine returns false.  The
 * calling routine must continue to call with new data and the same scratch
 * buffer until the scratch buffer size > TYPE_FIND_MIN_SIZE
 *
 * Returning FALSE means we need to accumulate more before calling typefind
 *
 * FIXME This function is rather confusing.  This logic should be refactored.
 */
gboolean gst_nds_abr_src_discover_caps(GstNdsAbrSrc* src,
                                       GstBuffer** gstbuf, /* Buffer currently being processed */
                                       GstBuffer** typefindScratch,
                                       GstCaps** discoveredCaps)
{
    // accumulate step
    if (gst_buffer_get_size(*typefindScratch) < TYPE_FIND_MIN_SIZE) {
        GstClockTime pts = GST_BUFFER_PTS(*gstbuf);
        *typefindScratch = gst_buffer_append(*typefindScratch, *gstbuf);

        if (GST_BUFFER_PTS(*typefindScratch) == GST_CLOCK_TIME_NONE) {
            GST_BUFFER_PTS(*typefindScratch) = pts;
        }

        return FALSE;
    }

    GST_BUFFER_PTS(*gstbuf) = GST_BUFFER_PTS(*typefindScratch);
    *gstbuf = gst_buffer_append(*typefindScratch, *gstbuf);
    *discoveredCaps = gst_type_find_helper_for_buffer(NULL, *gstbuf, NULL);
    if (*discoveredCaps == NULL) {
        GST_DEBUG_OBJECT(src, "Could not autodiscover caps. Defaulting to ANY"
                         " (You need to use a caps filter in your pipeline)");
        *discoveredCaps = gst_caps_from_string("ANY");
    }

    /* For H265 (at least?) the ffmpeg decoder (avdec_h265) wants/needs the
     * alignment field set in the generated caps. For this purpose we'll run
     * some crunchy/grungy code that'll add "alignment=au" to the
     * auto-discovered caps for h265 content.
     */
    gchar *capsStr = gst_caps_to_string(*discoveredCaps);
    if (strstr(capsStr, "h265")) {
        GST_DEBUG_OBJECT(src, "H265 content - adding \"alignment=au\" to the caps");
        GstCaps *capsTmp = NULL;
        capsTmp = gst_caps_from_string("video/x-h265, alignment=au");
        if (capsTmp != NULL) {
            /* gst_caps_append(caps1, caps2) will add caps2 to caps1. Normally
             * we'd want gst_caps_append(*discoveredCaps, capsTmp) but
             * gst_caps_append aborts if caps1 has a refcount greater than
             * 1. Coming out of the type_find routine, caps1 has a refcount of
             * 5, so we'll flip the order and correct the returned data after
             * the call.
             *
             * NOTE that even with this hack, the auto-discovery mechanism still
             * works imperfectly for avdec_h265. The underlying problem relates
             * to the fact that avdec_h265 doesn't cope well with buffer's that
             * are split over multiple buffers. Since typefind builds up two
             * buffers, this breaks the inter-frame referencing employed in
             * avdec_h265 and we see a couple of ERROR's being reported from
             * libav as a result. This *works* in that video comes out, but the
             * initial frame is a bit hammered and there's an ERROR or two
             * generated onto the console.
             */
            gst_caps_append(capsTmp, *discoveredCaps);
            *discoveredCaps = capsTmp;
        }
    }
    g_free(capsStr);
    return TRUE;
}

/* This routine discovers and assigns metadata to gstreamer buffers, creates the
 * appropriate dynamic pads to inject them into the pipeline then pushes the
 * buffers into the pipeline
 */
void gst_nds_abr_src_feed_data(GST_SRC_ELEMENT gstElement, void* buffer,
        unsigned long long pts, BufferType bufferType) {

    GstNdsAbrSrc* src = (GstNdsAbrSrc*)gstElement;
    GstBuffer* gstbuf = (GstBuffer*) buffer;
    GstPad** outputPad = NULL;

    if(src->iframes && GST_BUFFER_FLAG_IS_SET(gstbuf, GST_BUFFER_FLAG_RESYNC)) {
        GST_WARNING_OBJECT(src, "Got discontinuity buffer");
        if(src->audioPadInitialized) {
            GST_INFO_OBJECT(src, "Ending audio for iframe");
            gst_pad_push_event(src->audioPad, gst_event_new_eos());
            gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, src->audioPad);


            GST_INFO_OBJECT(src, "Removing audio pad for iframe");
            gst_pad_set_active(src->audioPad, FALSE);
            if(gst_element_remove_pad(GST_ELEMENT(src), src->audioPad)) {
                GST_INFO_OBJECT(src, "Removing audio pad complete");
                src->audioPad = NULL;
                src->audioPadInitialized = FALSE;
                gst_nds_abr_src_free_buffer(src->typeFindAudioBuffer);
                gst_caps_unref(src->audioCaps);
                src->typeFindAudioBuffer = gst_buffer_new();
                src->audioCaps = gst_caps_from_string("ANY");
            } else {
                GST_INFO_OBJECT(src, "Removing audio pad failed");
            }
        }
        if(src->videoPadInitialized) {
            GST_INFO_OBJECT(src, "Flushing video pad for iframe");
            gst_pad_push_event(src->videoPad, gst_event_new_flush_start());
            gst_pad_push_event(src->videoPad, gst_event_new_flush_stop(TRUE));
            gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, src->videoPad);
        }
        src->iframes = FALSE;
    }

    /* Convert 90KHz PTS to nS. */
    GST_BUFFER_PTS(gstbuf) = (pts * GST_SECOND) / 90000;
    if (src->resetPtsOffset) {
        /* G-Streamer has issues if the initial PTS is too far out of
         * range. We'll try to normalize the PTS down to a SANE range
         * (experimentally determined).
         */
        GstClockTime minGstStartPts = PTS_GAP_GUARD;  /* 500mSec */
        while ((GST_BUFFER_PTS(gstbuf) - src->ptsOffset) > minGstStartPts) {
            src->ptsOffset += minGstStartPts;
        }
        src->resetPtsOffset = FALSE;
    }

    if ((gstbuf != NULL) && (src->blockData == FALSE)) {
        GST_DEBUG_OBJECT(src,  "Buffer received from ABR library. pts %llu\n", pts);
        /* Figure out which pad to send on or create a new pad if we need to */
        switch (bufferType) {
        case AUDIO_BUFFER:
            outputPad = &src->audioPad;
            if (src->audioPadInitialized == FALSE) {
                if (!gst_nds_abr_src_discover_caps(src, &gstbuf,
                                                   &src->typeFindAudioBuffer,
                                                   &src->audioCaps)) {
                    return;
                }
                GST_DEBUG_OBJECT(src, "audio caps are %" GST_PTR_FORMAT, src->audioCaps);
                src->audioPad = gst_pad_new_from_static_template(&audiotemplate, "audio");
                src->audioPadInitialized = gst_nds_abr_src_init_pad(src, src->audioPad, src->audioCaps);
                GST_BUFFER_FLAG_SET(gstbuf, GST_BUFFER_FLAG_RESYNC | GST_BUFFER_FLAG_DISCONT);
            }
            break;
        case VIDEO_BUFFER:
            outputPad = &src->videoPad;
            if (src->videoPadInitialized == FALSE) {
                if (!src->overrideVideoCaps && !gst_nds_abr_src_discover_caps(src,
                                                                              &gstbuf,
                                                                              &src->typeFindVideoBuffer,
                                                                              &src->videoCaps)) {
                    return;
                }
                GST_DEBUG_OBJECT(src, "video caps are %" GST_PTR_FORMAT, src->videoCaps);
                src->videoPad = gst_pad_new_from_static_template(&videotemplate, "video");
                src->videoPadInitialized = gst_nds_abr_src_init_pad(src, src->videoPad, src->videoCaps);
                GST_BUFFER_FLAG_SET(gstbuf, GST_BUFFER_FLAG_RESYNC | GST_BUFFER_FLAG_DISCONT);
            }
            break;
        case TS_BUFFER:
            outputPad = &src->videoPad;
            if (src->videoPadInitialized == FALSE) {
                src->videoCaps = gst_type_find_helper_for_buffer(NULL, gstbuf, NULL);
                if (src->videoCaps == NULL) {
                    GST_DEBUG_OBJECT(src, "Could not autodiscover caps. Defaulting to video/mpegts");
                    src->videoCaps = gst_caps_from_string("video/mpegts");
                }
                GST_DEBUG_OBJECT(src, "ts caps are %" GST_PTR_FORMAT, src->videoCaps);
                src->videoPad = gst_pad_new_from_static_template(&videotemplate, "video");
                src->videoPadInitialized = gst_nds_abr_src_init_pad(src, src->videoPad, src->videoCaps);
                /* We don't need these typefind accumulation buffers for TS*/
                gst_nds_abr_src_free_buffer(src->typeFindAudioBuffer);
                gst_nds_abr_src_free_buffer(src->typeFindVideoBuffer);
                src->typeFindAudioBuffer = NULL;
                src->typeFindVideoBuffer = NULL;
                GST_BUFFER_FLAG_SET(gstbuf, GST_BUFFER_FLAG_RESYNC | GST_BUFFER_FLAG_DISCONT);
            }
            break;
        default: /*Buffer type unknown, buffer will be discarded */
            GST_DEBUG_OBJECT(src, "Buffer type unknown");
            break;
        }

        if (outputPad != NULL && *outputPad != NULL) {
            GST_BUFFER_PTS(gstbuf) = (GST_BUFFER_PTS(gstbuf) - src->ptsOffset)+src->seekOffset;
            
            GST_DEBUG_OBJECT(src, "Buffer of type %d, PTS.raw(%" G_GUINT64_FORMAT "), PTS.adj(%" G_GUINT64_FORMAT ")",
                             bufferType, (guint64)pts, (guint64)((GST_BUFFER_PTS(gstbuf)*90000)/GST_SECOND));
            src->lastPts = GST_BUFFER_PTS(gstbuf);
            gst_pad_push(*outputPad, gstbuf);

        } else {
            GST_DEBUG_OBJECT(src, "Discarding buffer");
            gst_nds_abr_src_free_buffer(gstbuf);
        }

    } else {
        if (gstbuf != NULL) {
            GST_DEBUG_OBJECT(src, "ABR Library sent buffer after blockData was set!\n");

        } else {
            GST_DEBUG_OBJECT(src, "ABR Library sent an empty buffer - calling gst_nds_abr_src_free_buffer()\n");
        }
        gst_nds_abr_src_free_buffer(gstbuf);
        return;
    }

    return;
}

void gst_nds_abr_src_send_event(GST_SRC_ELEMENT gstElement, AbrStreamSignal signal, GstPad *pad) {
    GstNdsAbrSrc *src = (GstNdsAbrSrc*) gstElement;
    GstEvent *event;

    if (src == NULL) {
        return;
    }

    switch (signal) {
    case ABR_STREAM_EOS:
        if (src->videoPad != NULL) {
            event = gst_event_new_eos();
            gst_pad_push_event(src->videoPad, event);
        }
        if (src->audioPad != NULL) {
            event = gst_event_new_eos();
            gst_pad_push_event(src->audioPad, event);
        }
        break;
    case ABR_STREAM_STREAM_START:
        {
            gchar *streamId = gst_pad_create_stream_id(pad, GST_ELEMENT(gstElement), "1");
            event = gst_event_new_stream_start(streamId);
            g_free(streamId);
        }
        gst_pad_push_event(pad, event);
        break;
    case ABR_STREAM_INVALID:
        GST_DEBUG_OBJECT(src, "Could not fetch manifest.  Check URL\n");
        gst_nds_abr_src_change_state(GST_ELEMENT(src), GST_STATE_CHANGE_PAUSED_TO_READY);
        break;
    case ABR_STREAM_NEW_SEGMENT:
        {
            GstSegment *segment = gst_segment_new();
            gst_segment_init(segment, GST_FORMAT_TIME);
            event = gst_event_new_segment(segment);
            gst_segment_free(segment);
        }
        gst_pad_push_event(pad, event);
        break;
    default:
        break;
    }
    return;
}

static gboolean
gst_nds_abr_src_set_location (GstNdsAbrSrc * src, const gchar * uri)
{
    if (src->location) {
        g_free(src->location);
        src->location = NULL;
    }
    src->location = g_strdup(uri);
    return TRUE;
}

static gboolean
gst_nds_abr_src_set_audio (GstNdsAbrSrc * src, const gchar * audio)
{
    if (src->altAudioMatch) {
        g_free(src->altAudioMatch);
        src->altAudioMatch = NULL;
    }
    src->altAudioMatch = g_strdup(audio);
    return TRUE;
}

static gboolean
gst_nds_abr_src_set_delivery_type (GstNdsAbrSrc * src, int deliveryType)
{
    GST_DEBUG_OBJECT(src, "setting delivery type of %d\n", deliveryType);
    src->deliveryType = (DeliveryType)deliveryType;
    return TRUE;
}


static AbrBuffer
gst_nds_abr_src_allocate_buffer (GST_SRC_ELEMENT gstSrc, unsigned long dataSize) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)gstSrc;
    GstBuffer *gstbuf;
    GstMapInfo info;

    AbrBuffer abrBuf = {0};

    gstbuf = gst_buffer_new_and_alloc(dataSize);

    if (G_UNLIKELY(gstbuf == NULL)) {
        GST_DEBUG_OBJECT(src, "problem allocating buffer\n");
        gst_nds_abr_src_stop(&src->element);
        return abrBuf;
    }
    gst_buffer_map(gstbuf, &info, (GstMapFlags)GST_MAP_READWRITE);
    abrBuf = ABRNewBufferWithOwner(info, dataSize, gstbuf);
    return abrBuf;
}


static void
gst_nds_abr_src_free_buffer (gpointer gstbuf)
{
    gst_buffer_unref(GST_BUFFER_CAST(gstbuf));
}


void ABRHandleDeliveryModeChangeCompleteNotification(ABR_SESSION session,
                                                     const enum ABR_DELIVERY_MODE oldDeliveryMode,
                                                     const enum ABR_DELIVERY_MODE newDeliveryMode)
{
    const char *oldMode = "";
    const char *newMode = "";
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    
    switch(oldDeliveryMode) {
    case ABR_DELIVERY_MODE_NOT_DELIVERING:
        oldMode = "Not Delivering";
        break;
    case ABR_DELIVERY_MODE_PAUSED:
        oldMode = "Paused";
        break;
    case ABR_DELIVERY_MODE_DELIVERING:
        oldMode = "Delivering";
        break;
    }

    switch(newDeliveryMode) {
    case ABR_DELIVERY_MODE_NOT_DELIVERING:
        newMode = "Not Delivering";
        break;
    case ABR_DELIVERY_MODE_PAUSED:
        newMode = "Paused";
        break;
    case ABR_DELIVERY_MODE_DELIVERING:
        newMode = "Delivering";
        break;
    }

    GST_DEBUG_OBJECT(src, "Delivery mode changed from \"%s\" to \"%s\"", oldMode, newMode);
}

static GstStateChangeReturn
gst_nds_abr_src_change_state (GstElement * element, GstStateChange transition)
{
    GstNdsAbrSrc *src;
    GstStateChangeReturn ret;

    src = GST_NDSABRSRC(element);

    switch (transition) {
    case GST_STATE_CHANGE_NULL_TO_READY:
        src->_session = ABRInitSession(src);
        src->blockData = FALSE;
        break;

    case GST_STATE_CHANGE_READY_TO_PAUSED:
        /* init some state */
        if (!src->location) {
            GST_DEBUG_OBJECT(src, "No URL set.");
            return GST_STATE_CHANGE_FAILURE;
        }
        ABRStartSession(src->_session, src->location);

        gst_element_post_message (element,
            gst_message_new_clock_provide (GST_OBJECT_CAST (element), GST_CLOCK_CAST(src->myClock), TRUE));
        break;

    case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
        src->blockData = FALSE;
        break;
    default:
        break;
    };
    
    ret = GST_ELEMENT_CLASS(parent_class)->change_state(element, transition);
    if(ret == GST_STATE_CHANGE_FAILURE) {
        return ret;
    }
    
    switch (transition) {
    case GST_STATE_CHANGE_PLAYING_TO_PAUSED:
        /* unblock the tcp tasks and make the loop waiting */
        src->blockData = FALSE;
        break;

    case GST_STATE_CHANGE_PAUSED_TO_READY:
    
        AbrStop(src->_session, ABR_STOP_ASYNCHRONOUS | ABR_STOP_MOSTLY);
        src->blockData = TRUE;

        gst_element_post_message (element,
            gst_message_new_clock_lost (GST_OBJECT_CAST (element), GST_CLOCK_CAST(src->myClock)));
        
        break;

    case GST_STATE_CHANGE_READY_TO_NULL:
        AbrStop(src->_session, ABR_STOP_ASYNCHRONOUS | ABR_STOP_MOSTLY);
        src->blockData = TRUE;
        break;

    default:
        break;
    }
    return ret;
}

static gboolean
gst_nds_abr_src_stop (GstElement * bsrc)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC(bsrc);;
    GST_DEBUG_OBJECT(src,  "calling gst_nds_abr_src_stop\n");
    if (src->loop) {
        g_main_loop_unref(src->loop);
        g_main_context_unref(src->context);
        src->loop = NULL;
        src->context = NULL;
    }
    ABRFinalizeSession(src->_session);
    return TRUE;
}



static gboolean gst_nds_abr_src_event (GstPad * pad, GstObject *parent, GstEvent * event)
{
    gboolean res = FALSE;

    switch (event->type) {
    case GST_EVENT_SEEK:
    {
        GstNdsAbrSrc *src = GST_NDSABRSRC(gst_pad_get_parent(pad));
        GST_INFO_OBJECT(src,"Got seek event\n");
        res = gst_nds_abr_src_seek(src, event);
        gst_object_unref(src);
        gst_event_unref(event);
        return res;
    }
    case GST_EVENT_STEP:
    {
        GstNdsAbrSrc *src = GST_NDSABRSRC(gst_pad_get_parent(pad));
        GST_INFO_OBJECT(src,"Got step event\n");
        res = gst_nds_abr_src_step(src, event);
        gst_object_unref(src);
        gst_event_unref(event);
        return res;
    }
    default:
        break;
    }

    res = gst_pad_event_default(pad, parent, event);
    return res;
}

static gboolean gst_nds_abr_src_class_event (GstElement *element, GstEvent *event) {
    GstNdsAbrSrc *src = GST_NDSABRSRC(element);
    gboolean res = FALSE;

    switch (event->type) {
    case GST_EVENT_SEEK:
    {
        GST_INFO_OBJECT(src,"Got seek event\n");
        res = gst_nds_abr_src_seek(src, event);
        break;
    }
    case GST_EVENT_STEP:
    {
        GST_INFO_OBJECT(src,"Got step event\n");
        res = gst_nds_abr_src_step(src, event);
        break;
    }
    case GST_EVENT_CUSTOM_DOWNSTREAM_OOB:
    {
        const GstStructure *structure = gst_event_get_structure(event);
        if(gst_structure_has_name(structure, "nds-abr-pts")) {
            const GValue *ptsValue = gst_structure_get_value(structure, "pts");
            GST_DEBUG_OBJECT(src, "last display pts = %" G_GUINT64_FORMAT, g_value_get_uint64 (ptsValue));
            src->lastDisplayPts = g_value_get_uint64 (ptsValue);
        }
        break;
    }
    default:
        break;
    }
    gst_event_unref(event);
    return  res;
}

static gboolean gst_nds_abr_src_seek (GstNdsAbrSrc *src, GstEvent *event)
{
    gint position;
    GstFormat format;
    gdouble rate;
    GstSeekFlags flags;
    GstSeekType curType, stopType;
    gint64 cur, stop;

    if (src == NULL) {
        return FALSE;
    }

    gst_event_parse_seek(event, &rate, &format, &flags, &curType, &cur, &stopType, &stop);
    if (format == GST_FORMAT_TIME) {
        position = static_cast<gint>(cur / GST_MSECOND);

        if(src->videoPad != NULL) {
            gst_pad_push_event(src->videoPad, gst_event_new_flush_start());
        }
        if(src->audioPad != NULL) {
            gst_pad_push_event(src->audioPad, gst_event_new_flush_start());
        }
        
        AbrSeek(src->_session, position, ABR_POSITION_START_POINT);
        /* this call blocks until seek completes */
        AbrGetLastSeekPosition(src->_session, NULL);
        src->seekOffset = src->lastPts;
        src->resetPtsOffset = TRUE;
        //src->lastTickPtsRaw = ABR_PTS_90_KHZ_UNDEFINED;
    }

    return TRUE;
}

static gboolean gst_nds_abr_src_step (GstNdsAbrSrc *src, GstEvent *event)
{
    GstFormat format;
    gdouble rate;
    guint64 amount;
    gboolean flush;
    gboolean intermediate;

    if (src == NULL) {
        return FALSE;
    }

    gst_event_parse_step(event, &format, &amount, &rate, &flush, &intermediate);
    if (rate != 1) {
        enum ABR_SET_TRICK_SPEED_RESULT result = AbrSetTrickSpeed(src->_session, ABR_TRICK_MODE_TYPE_IFRAME, (int)(1000 * rate));
        if(result == ABR_SET_TRICK_SPEED_OK) {
            GST_INFO_OBJECT(src,"Set trick speed to %f\n", rate);
            src->iframes = TRUE;
            src->seekOffset = src->lastPts;

            {
                GstClockTime internal = gst_clock_get_internal_time(GST_CLOCK_CAST(src->myClock));
                GstClockTime external = gst_clock_get_time(GST_CLOCK_CAST(src->myClock));
                gst_clock_set_calibration(GST_CLOCK_CAST(src->myClock), internal, external, (GstClockTime)(1000 * rate), 1000);
            }
        } else {
            GST_ERROR_OBJECT(src,"Failed to set trick speed\n");
        }
    } else {
        AbrPause(src->_session);
        GST_INFO_OBJECT(src,"Leaving trick mode\n");
        AbrResume(src->_session);
        src->iframes = FALSE;
        src->seekOffset = src->lastPts;
        //src->resetPtsOffset = TRUE;

        {
            GstClockTime internal = gst_clock_get_internal_time(GST_CLOCK_CAST(src->myClock));
            GstClockTime external = gst_clock_get_time(GST_CLOCK_CAST(src->myClock));
            gst_clock_set_calibration(GST_CLOCK_CAST(src->myClock), internal, external, 1, 1);
        }
    }

        if(src->videoPad != NULL) {
            gst_pad_push_event(src->videoPad, gst_event_new_flush_start());
        }
        if(src->audioPad != NULL) {
            gst_pad_push_event(src->audioPad, gst_event_new_flush_start());
        }

    return TRUE;
}


static void
gst_nds_abr_src_finalize (GObject * gobject)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC(gobject);
    GST_DEBUG_OBJECT(src,  "calling gst_nds_abr_src_finalize\n");
    if (src->_session != NULL)
        ABRFinalizeSession(src->_session);

    if(src->myClock != NULL) {
        gst_object_unref(src->myClock);
        src->myClock = NULL;
    }

    if(src->audioCaps != NULL) {
        gst_caps_unref(src->audioCaps);
        src->audioCaps = NULL;
    }
    if(src->videoCaps != NULL) {
        gst_caps_unref(src->videoCaps);
        src->videoCaps = NULL;
    }

    if(src->typeFindAudioBuffer != NULL) {
        gst_nds_abr_src_free_buffer(src->typeFindAudioBuffer);
        src->typeFindAudioBuffer = NULL;
    }
    if(src->typeFindVideoBuffer != NULL) {
        gst_nds_abr_src_free_buffer(src->typeFindVideoBuffer);
        src->typeFindVideoBuffer = NULL;
    }

    if (src->location) {
        g_free(src->location);
        src->location = NULL;
    }

    if(src->decryptIntermediateBuffer != NULL) {
        delete [] src->decryptIntermediateBuffer;
        src->decryptIntermediateBuffer = NULL;
        src->decryptIntermediateBufferLen = 0;
    }
    if(src->decryptionThreadPool != NULL) {
        // Finish all queued tasks, wait for all threads to be deleted
        // Shouldn't be any queued tasks anyway, since ABR session has been destroyed
        g_thread_pool_free(src->decryptionThreadPool, FALSE, TRUE);
        src->decryptionThreadPool = NULL;
    }
    if(src->decryptKey != NULL) {
        g_bytes_unref(src->decryptKey);
        src->decryptKey = NULL;
    }

    GST_DEBUG_OBJECT(src, "finalize");

    G_OBJECT_CLASS(parent_class)->finalize(gobject);
}


/* This routine is enabled in TS delivery mode and copies TS data from the ABR
 * library into gst buffers and calls nds_abr_src_feed_data to be stuffed down
 * the pipeline
 */
void ABRHandleData(ABR_SESSION s, const char* const ts, const unsigned long tsLength
#ifdef ABR_USE_STREAM_FLAGS
                  , const unsigned int streamFlags
#endif
) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    AbrBuffer abrBuf = gst_nds_abr_src_allocate_buffer(src, tsLength);
    if (abrBuf.data != NULL) {
        memcpy(abrBuf.data, ts, tsLength);
#ifdef ABR_USE_STREAM_FLAGS
    if((streamFlags & ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY) || (streamFlags & ABR_STREAM_INFO_INTERNAL_DISCONTINUITY)) {
        GST_BUFFER_FLAG_SET(abrBuf.owner, GST_BUFFER_FLAG_DISCONT);
        GST_BUFFER_FLAG_SET(abrBuf.owner, GST_BUFFER_FLAG_RESYNC);
    }
#endif
        gst_buffer_unmap(abrBuf.owner, &abrBuf.info);
        gst_nds_abr_src_feed_data(src, abrBuf.owner, 0, TS_BUFFER);

    } else {
        GST_DEBUG_OBJECT(src, "buffer allocation failed, quitting\n");
        AbrStop(s, ABR_STOP_MOSTLY);
    }
}


void ABRHandleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals,
        const unsigned long nalCount,
        const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
        GST_DEBUG_OBJECT(src, "ABRHandleDemuxReady flushing\n");
        if(src->videoPad != NULL) {
            gst_pad_push_event(src->videoPad, gst_event_new_flush_start());
            gst_pad_push_event(src->videoPad, gst_event_new_flush_stop(TRUE));
        }
        if(src->audioPad != NULL) {
            gst_pad_push_event(src->audioPad, gst_event_new_flush_start());
            gst_pad_push_event(src->audioPad, gst_event_new_flush_stop(TRUE));
        }
        GST_DEBUG_OBJECT(src, "ABRHandleDemuxReady starting new segment\n");
        if(src->videoPad != NULL) {
            gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, src->videoPad);
        }
        if(src->audioPad != NULL) {
            gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, src->audioPad);
        }
        
    AbrStart(s);
}



void ABRDataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo,
        const int followingFlush, const int followingEcmPsiChange) {
    AbrStart(s);
}


/* FIXME Crude implementation of alternative language selection.
 *
 * This routine uses basic substring matching to try to match a user-fed audio
 * stream identifier with the audio streams available in the manifest.  Regexp
 * would be useful here, but is not used in order keep the plugin dependencies
 * small.
 */
void ABRRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams,
        const int noOfStreams) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    int video_index = -1;
    int audio_index = -1;
    int text_index = -1;
    int i = 0;
    int audioStreamIndeces[10] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
    int audioStreamCount = 0;

    /* Select last A/V indexes from list of streams */
    /* When a stream has more than one audio or video TS then picking the last
       fakes making a real decision about what we want to use
     */

    for (i = 0; i < noOfStreams; i++) {
    streams[i]._isSelected = IGNORE_STREAM;
        if (streams[i]._type == ABR_STREAM_VIDEO) {
            video_index = i;
            src->videoStreamId = streams[i]._id;

        } else if (streams[i]._type == ABR_STREAM_AUDIO) {
            /* If the user is trying to select alternate audio, look for a match
             * in the string they provided
             * FIXME: Add a function that allows the user to query for available
             * audio streams
             */
            if ((src->altAudioMatch != NULL) && (audioStreamCount < 10)) {
                GST_DEBUG_OBJECT(src,"checking lang index %d\n", i);
                audioStreamIndeces[audioStreamCount++]=i;
                if ((audio_index == -1) && (strstr(streams[i]._lang, src->altAudioMatch) != NULL)) {
                    GST_DEBUG_OBJECT(src, "Selecting alternate audio %s\n", streams[i]._lang);
                    audio_index = i;
                    src->audioStreamId = streams[i]._id;
                }
                GST_DEBUG_OBJECT(src,"done checking lang index %d\n", i);

            } else {
                GST_DEBUG_OBJECT(src,"Selecting default audio\n");
                audio_index = i;
                src->audioStreamId = streams[i]._id;
            }

        } else if (streams[i]._type == ABR_STREAM_SUBTITLE) {
            text_index = i;
            src->subtitleStreamId = streams[i]._id;
        }
    }

    /* If the user-provided string doesn't match any of the _lang codes, we need
     * to try to match the extended language field
     */
    if ((src->altAudioMatch != NULL) && ((audioStreamCount > 0) && (audio_index == -1))) {
        for (i=0; i < audioStreamCount; i++) {
            if ((audio_index == -1) && (streams[audioStreamIndeces[i]]._extendedLang != NULL) &&
                (strstr(streams[audioStreamIndeces[i]]._extendedLang, src->altAudioMatch) != NULL)) {
                GST_DEBUG_OBJECT(src,"Selecting alternate audio %s\n",
                                 streams[audioStreamIndeces[i]]._extendedLang);
                audio_index = audioStreamIndeces[i];
                src->audioStreamId = streams[audioStreamIndeces[i]]._id;
                break;
            }
        }
        /* If we STILL can't match a language, just pick the first audio stream
         * we encountered.
         */
        if (audio_index == -1) {
            GST_DEBUG_OBJECT(src,"Alternate audio not found. Selecting default audio\n");
            audio_index = audioStreamIndeces[0];
            src->audioStreamId = streams[audioStreamIndeces[0]]._id;
        }
    }

    if (audio_index > -1) {
        streams[audio_index]._isSelected = USE_STREAM;
    }
    if (video_index > -1) {
        streams[video_index]._isSelected = USE_STREAM;
    }
    if (text_index > -1) {
        streams[text_index]._isSelected = USE_STREAM;
    }

}

/* This routine is enabled in ES delivery mode and copies A/V data from the ABR
 * library into gst buffers and calls nds_abr_src_feed_data to be stuffed down
 * the pipeline
 */
void ABRHandleAllPES(ABR_SESSION session, const ABR_PES *const pes
#ifdef ABR_USE_STREAM_FLAGS
                  , const unsigned int streamFlags
#endif
) {
    GstNdsAbrSrc *src = (GstNdsAbrSrc *)AbrGetUserData(session);
    int   totalBytes = 0;      /* Amount of data being passed to this routine */
    char *gstCursor = NULL;
    BufferType type = UNKNOWN_BUFFER;

    if (pes->_id == src->videoStreamId) {
        type = VIDEO_BUFFER;
    } else if (pes->_id == src->audioStreamId) {
        type = AUDIO_BUFFER;
    } else if (src->videoStreamId == -1) {
        // mising refreshStreams call, assume video?
        GST_DEBUG_OBJECT(src, "Assuming video buffer because RefreshStreams call not made!\n");
        type = VIDEO_BUFFER;
        src->videoStreamId = pes->_id;
    }

#ifdef ABR_USE_STREAM_FLAGS
    if(streamFlags != 0) {
        GST_WARNING_OBJECT(src, "PES has flags %u\n", streamFlags);
    }
#endif

    /* Figure out buffer size for gst buffer allocation */
    const ABR_DATA_PARTICLE *blk = &pes->_data[0];
    for (unsigned long x = 0; x < pes->_dataCount; ++x, ++blk) {
        totalBytes += blk->_dataLength;
    }

    if (totalBytes > 0) {
        /* Allocate a GstBuffer then copy the data into the buffer */
        AbrBuffer abrBuf = gst_nds_abr_src_allocate_buffer(src, totalBytes);
        if (abrBuf.data != NULL) {
            gstCursor = &abrBuf.data[0];
            blk = &pes->_data[0];
            for (unsigned long x = 0; x < pes->_dataCount; ++x, ++blk) {
                memcpy(gstCursor, &blk->_data[0], blk->_dataLength);
                gstCursor += blk->_dataLength;
            }

            /* Create debug output from (up-to) the first 32-bytes of the
             * consolidated buffer. The output will be different for video and
             * audio in that the header bytes (ADTS and start-code respectively)
             * are different length's:
             *     "audio AU PTS:<###> HHHHHHHHHHHHHH <BB up to 25 times>"
             *     "video AU PTS:<###> HHHHHHHH <BB up to 28 times>"
             *     "unknown AU PTS:<###> <BB up to 32 times>"
             */
            if (src->abrLogging) {
                char hdrBuf[(2*7) + 1];
                char bdyBuf[(3*32) + 1];
                int i = 0, ii = 0;
                guint64 pts = (guint64)pes->_pts;

                const char *typeStr = "unknown AU";
                /* Create header-block and setup body creation */
                if (type == AUDIO_BUFFER) {
                    typeStr = "audio AU";
                    i += 7;
                } else if (type == VIDEO_BUFFER) {
                    typeStr = "video AU";
                    i += 4;
                }

                /* Create header string - 0, 4, or 7 bytes */
                for (ii=0; ii<i; ++ii) {
                    sprintf(&hdrBuf[ii*2], "%02X", (guint8)abrBuf.data[ii]);
                }
                hdrBuf[ii*2] = '\0';   /* NULL terminate header-block */

                /* Create body string of any remaining data up-to 32bytes of body */
                int cpyLen = ((abrBuf.length < 32) ? abrBuf.length:32);
                for (ii=0; i < cpyLen; ++i, ++ii) {
                    sprintf(&bdyBuf[ii*3], " %02X", (guint8)abrBuf.data[i]);
                }
                bdyBuf[ii*3] = '\0'; /* NULL terminate body-block */

                /* Generate debug string */
                GST_DEBUG_OBJECT(src, "%s PTS:%lu %s%s\n", typeStr, pts, hdrBuf, bdyBuf);
            }
            GST_DEBUG_OBJECT(src, "feeding buffer of size %lu\n", abrBuf.length);
            /* gst_buffer_map() copies memory. We are done writing so release now */
            gst_buffer_unmap(abrBuf.owner, &abrBuf.info);
#ifdef ABR_USE_STREAM_FLAGS
            if((streamFlags & ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY) || (streamFlags & ABR_STREAM_INFO_INTERNAL_DISCONTINUITY)) {

                GST_WARNING_OBJECT(src, "Marking discontinuity");
                GST_BUFFER_FLAG_SET(abrBuf.owner, GST_BUFFER_FLAG_DISCONT);
                GST_BUFFER_FLAG_SET(abrBuf.owner, GST_BUFFER_FLAG_RESYNC);
            }
            if(streamFlags & ABR_STREAM_INFO_AT_START_OF_CHUNK) {
                GST_BUFFER_FLAG_SET(abrBuf.owner, GST_BUFFER_FLAG_RESYNC);
            }
#endif
            gst_nds_abr_src_feed_data(src, abrBuf.owner, pes->_pts, type);

        } else {
            GST_DEBUG_OBJECT(src, "Gstreamer buffer allocation failed, quitting\n");
            AbrStop(session, ABR_STOP_MOSTLY);
        }
    }
}



void ABRHandleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    GST_DEBUG_OBJECT(src, "Updating last pts to %lu", tick);
    /*if(tick == ABR_PTS_90_KHZ_UNDEFINED) {
    } else {
        GstClockTime lastClockTime = (GST_SECOND * (tick - src->lastTickPtsRaw)) / 27000000;//90000;
    }*/
}

void ABRCatchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
}

void ABRCatchContentEnd(ABR_SESSION session) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    gst_nds_abr_src_send_event(src, ABR_STREAM_EOS, NULL);
}


ABR_PTS_90_KHZ ABRGetLastDisplayPts(ABR_SESSION session) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    if(src != NULL) {
        GST_DEBUG_OBJECT(src, "Getting last displayed PTS: %" G_GUINT64_FORMAT " offset %llu seek %llu\n", src->lastDisplayPts, src->ptsOffset, src->seekOffset);
        if(src->lastDisplayPts != GST_CLOCK_TIME_NONE) {
            return (90000 * (src->lastDisplayPts + src->ptsOffset - src->seekOffset)) / GST_SECOND;
        }
    }
    return ABR_PTS_90_KHZ_UNDEFINED;
}

struct ABR_STATUS_TYPES { int statusType; const gchar * const statusText; };

static const struct ABR_STATUS_TYPES statusTypes[] = {
    {ABR_STATUS_NOT_A_PROBLEM, "OK"},
    {ABR_STATUS_BANDWIDTH_TOO_LOW, "Bandwidth too low"},
    {ABR_STATUS_BANDWIDTH_OK, "Bandwidth OK"},
    {ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT, "Pointer download timeout"},
    {ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION, "No connection"},
    {ABR_STATUS_POINTER_NOT_FOUND, "Pointer not found"},
    {ABR_STATUS_MALFORMED_URI, "Malformed URI"},
    {ABR_STATUS_BUFFER_IS_EMPTY, "Buffer is empty"},
    {ABR_STATUS_BUFFER_HAS_DATA, "Buffer has data"},
    {ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE, "No suitable bitrates available"},
    {ABR_STATUS_CONTENT_NOT_DECRYPTED, "Content not decrypted"},
    {ABR_STATUS_BANDWIDTH_STARVATION, "Bandwidth starvation"},
    {ABR_STATUS_POINTER_FILE_CORRUPT, "Pointer file corrupt"},
    {ABR_STATUS_DOWNLOAD_COMPLETE, "Download complete"},
    {ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST, "Download unable to persist manifest"},
    {ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT, "Manifest file corrupt"},
    {ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT, "Download unable to persist segment"},
    {ABR_STATUS_OBJECT_NOT_AVAILABLE, "Object not available"},
    {ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE, "Download network not available"},
    {ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED, "Pointer proxy authentication failed"},
    {ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED, "Pointer server authentication failed"},
    {ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED, "Object proxy authentication failed"},
    {ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED, "Object server authentication failed"},
    {ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT, "Download object timeout"},
    {ABR_STATUS_EVENT_EXPIRED, "Event expired"},
    {ABR_STATUS_UNSUPPORTED_SEEK_OPERATION, "Unsupported seek operation"},
    {ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY, "Download failed, insufficent memory"},
    {ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA, "Download stalled, buffers full"},
#ifdef NO_SMOOTH_YET
    {ABR_STATUS_SMOOTHSTREAM_STATE_HEARTBEAT, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_TUNING, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_MEDIA_ENDED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_DETUNED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_STREAMING, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_RENDERING, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_UNDERRUN, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_REBUFFER, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_START_END_TIME, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_DRM_STATE_CHANGED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_BITRATE_CHANGED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_DECODER_ERROR, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_CONNECT_HTTP_INVALID, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_NEXT_CHUNK_HTTP_INVALID, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_HTTP_INVALID, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_ERROR, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_AT_WINDOW_EDGE, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_END_OF_LIVE, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_OUTSIDE_WINDOW_EDGE, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_SEGMENT_MANIFEST_ERROR, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_DRM_INIT_ERROR, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_UNKNOWN, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_ALLOCATION_FAILURE, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_SHARED_RECEIVERS, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_PARSE_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_VERSION_UNSUPPORTED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_INVALID, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_HTTP_INVALID_RESULT, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_ALREADY_CLOSED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_READ_ERROR, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_OPEN_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_CONNECT_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_SEND_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_PARSE_RESPONSE_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_INVALID_RESULT, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_TOO_MANY_REDIRECT, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_NOT_ALLOWED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_CREATE_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_CONNECT_HTTP_INVALID_RESULT, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_NEXT_HTTP_INVALID_RESULT, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_HDR_PARSE_FAILED, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_INVALID_DATA, ""},
    {ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_DRM_INIT_FAILED ""},
#endif
    {999999, ""},
};

void ABRLogStatus(GstNdsAbrSrc* src, const enum ABR_STATUS status, const char *typeStr) {
    
    gchar *unknownMessage = g_strdup_printf("unknown status type %03d", status);
    
    const gchar * message = unknownMessage;

    int i=0;
    while (statusTypes[i].statusType <= 99999) {
        if (status == statusTypes[i].statusType) {
            message = statusTypes[i].statusText;
            break;
        }
        ++i;
    }

    GST_DEBUG("Received %s of \"%s\" from ABR Client", typeStr, message);

    GstStructure *notificationStruct = gst_structure_new("AbrStatus",
        "Type", G_TYPE_STRING, typeStr,
        "Message", G_TYPE_STRING, message,
        NULL);
    gst_element_post_message(GST_ELEMENT_CAST(src),
        gst_message_new_element(GST_OBJECT_CAST(src), notificationStruct));

    g_free(unknownMessage);
}


void ABRCatchStatusNotification(ABR_SESSION s, const enum ABR_STATUS status) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    ABRLogStatus(src, status, "Notification");
}


enum RETRIEVAL_ERROR_ACTION ABRHandleManifestLoadError(ABR_SESSION s, const enum ABR_STATUS abrStatus) {
    enum RETRIEVAL_ERROR_ACTION action = ABR_DONT_RETRY;
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    ABRLogStatus(src, abrStatus, "ManifestLoadError");

    switch (abrStatus) {
    case ABR_STATUS_DOWNLOAD_COMPLETE :
        break;

    case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT :
    case ABR_STATUS_POINTER_FILE_CORRUPT : {
        static int retries = 0;
        if (retries < 3) {
            action = ABR_RETRY;
            ++retries;
        } else {
            GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
            gst_nds_abr_src_send_event(src, ABR_STREAM_INVALID, NULL);
            retries = 0;
        }
    }
        break;

    default :
        action = ABR_RETRY;
        break;
    }

    return action;
}


enum RETRIEVAL_ERROR_ACTION ABRHandleContentRetrievalError(ABR_SESSION s, const enum ABR_STATUS abrStatus) {
    enum RETRIEVAL_ERROR_ACTION action = ABR_DONT_RETRY;
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    ABRLogStatus(src, abrStatus, "ContentRetrievalError");

    switch (abrStatus) {
    case ABR_STATUS_MALFORMED_URI:
    case ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION:
    case ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT:
    case ABR_STATUS_POINTER_NOT_FOUND:
    case ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE:
    default : {
        GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
        gst_nds_abr_src_send_event(src, ABR_STREAM_INVALID, NULL);
        break;
    }
    }

    return action;
}

void ABRFlushChunkTokens(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount) {

    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    gboolean flushVideo = FALSE;
    gboolean flushAudio = FALSE;
    if(tokenCount == 0) {
        GST_INFO_OBJECT(src, "Flushing all data");
        flushVideo = TRUE;
        flushAudio = TRUE;
    } else {
        // stream ids
        int i;
        for(i = 0; i < tokenCount; ++i) {
            GST_INFO_OBJECT(src, "Flushing streamId %d", tokens[i].value);
            tokens[i].flushResult = ABR_CHUNK_TOKEN_ENTRY::Flushed;
            if (tokens[i].value == src->videoStreamId) {
                flushVideo = TRUE;
            } else if (tokens[i].value == src->audioStreamId) {
                flushAudio = TRUE;
            } else {
                tokens[i].flushResult = ABR_CHUNK_TOKEN_ENTRY::NotValid;
            }
        }
    }

    if(flushVideo && src->videoPad != NULL) {
        GST_INFO_OBJECT(src, "Flushing video pad");
        gst_pad_push_event(src->videoPad, gst_event_new_flush_start());
    //    gst_pad_push_event(src->videoPad, gst_event_new_flush_stop(TRUE));
    }
    if(flushAudio && src->audioPad != NULL) {
        GST_INFO_OBJECT(src, "Flushing audio pad");
        gst_pad_push_event(src->audioPad, gst_event_new_flush_start());
    //    gst_pad_push_event(src->audioPad, gst_event_new_flush_stop(TRUE));
    }
    /*if(flushVideo && src->videoPad != NULL) {
        gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, src->videoPad);
    }
    if(flushAudio && src->audioPad != NULL) {
        gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, src->audioPad);
    }*/

    src->resetPtsOffset = TRUE;
}

ABR_SESSION ABRInitSession(GstNdsAbrSrc *src) {

    if (src->abrLogging) {
        GST_INFO_OBJECT(src, "Linking Abr logging");
        AbrSetLogger(&ABRSessionLogger);
    }

    if (src->abrAsyncHttp) {
        AbrSetHttpApiType(ABR_HTTP_ASYNC_TYPE);
    } else {
        AbrSetHttpApiType(ABR_HTTP_SYNC_TYPE);
    }

    src->_callbacks._refreshStreams = &ABRRefreshStreams;
    src->_callbacks._network._startOfAssetDownload = &ABRCatchStartTransfer;
    src->_callbacks._statusCatcher = &ABRCatchStatusNotification;
    src->_callbacks._handleIndexingRetrievalError = &ABRHandleManifestLoadError;
    src->_callbacks._handleContentRetrievalError = &ABRHandleContentRetrievalError;
    src->_callbacks._handleDeliveryModeChangeCompleteNotification = &ABRHandleDeliveryModeChangeCompleteNotification;

    src->_callbacks._getLastDisplayPts = &ABRGetLastDisplayPts;
    src->_callbacks._flushChunkTokens = &ABRFlushChunkTokens;

    if (src->deliveryType == ES_DELIVERY) {
        GST_DEBUG_OBJECT(src, "setting up ES delivery\n");
        src->_callbacks._demux._handleTick = &ABRHandleDemuxTick;
        src->_callbacks._demux._handleAllPes = ABRHandleAllPES;
        src->_callbacks._demux._handleReady = &ABRHandleDemuxReady;

    } else {
        GST_DEBUG_OBJECT(src, "setting up TS delivery\n");
        src->_callbacks._handleData = ABRHandleData;
    }
   
    ABR_SESSION_CONFIG conf;
    memset(&conf, 0, sizeof(conf));

    /* Setup the session and protocol type */
    conf._sessionType = ABR_SESSION_TYPE_PLAYBACK;
    conf._protocolType = ABR_PROTOCOL_TYPE_NDS;
    src->_callbacks._handleStreamingReady = &ABRDataIsReady;
    src->_callbacks._endOfContent = &ABRCatchContentEnd;
    conf._afterChangeTuneTimeMs = 0;
    conf._ptsBurstAdaptationMs = 0;
    conf._delayStartMs = 400;
    conf._reviewBufferExpirationNoticeMs = 150000;
    conf._maximumMemoryPoolSize = src->memoryPoolSize;
    conf._maximumAudioMemoryPoolSize = -1;
    conf._maximumSubtitleMemoryPoolSize = -1;
    conf._maxDeliveryPerHandleData = 500000;
    conf._livePointGuardMs = src->livePointGuard;

    // can flush all media or per-media (need to track streamIds for per-media)
    conf._flushCapabilities = ABR_SESSION_CONFIG::FlushAllMedia;

    //enable PANDA
    conf._strategyType = (src->pandaEnabled ? ABR_STRATEGY_COOPERATIVE : ABR_STRATEGY_SELFISH);

    src->iframes = FALSE;

    // encryption support
    src->_callbacks._network._preProcessAsync = &ABRPreProcessAsync;
    src->_callbacks._network._handleKeyUriChange = &ABRKeyUriChange;
    
    conf._decrypt._drm_decrypt_buffer = src->decryptIntermediateBuffer;
    conf._decrypt._drm_decrypt_buffer_len = src->decryptIntermediateBufferLen;
    conf._decrypt._inPlace = 1;

    ABR_SESSION session = AbrCreateSession(src->_callbacks, conf);
    AbrSetUserData(session, (ABR_USER_DATA)src);
    return session;

}

void GstAbrLogger(const char *file, const int line, const int logLevel,
        const char *entry)
{
    switch(logLevel)
    {
    case ABR_LOG_ERROR:
    GST_ERROR("(%s:%d) %s", file, line, entry);
        break;	
    case ABR_LOG_WARNING:
    GST_WARNING("(%s:%d) %s", file, line, entry);
        break;
    case ABR_LOG_MILESTONE:
    GST_INFO("(%s:%d) %s", file, line, entry);
        break;
    case ABR_LOG_MESSAGE:
    GST_LOG("(%s:%d) %s", file, line, entry);
        break;
    case ABR_LOG_TRACE:
    default:
    GST_DEBUG("(%s:%d) %s", file, line, entry);
        break;	
    };
}

void ABRSessionLogger(const char *file, const int line, const int logLevel,
        const char *entry)
{
    /* If we can, we'll try to strip the trailing CR/LF from the inbound
     * entry. This is just a convenience to prevent the ABR-Client from messing
     * up the GST log output.
     */
    char *str = g_strdup(entry);
    if (str == NULL) {
        GstAbrLogger(file, line, logLevel, entry);

    } else {
        /* We have a buffer, we can now proceed to strip the CR/LF from the
         * inbound buffer. This'll just clean up the debug output
         */
        GstAbrLogger(file, line, logLevel, g_strdelimit(str, "\r\n", '\0'));
    }
    g_free(str);
}

AbrBuffer ABRNewBufferWithOwner(GstMapInfo info, unsigned long length, GstBuffer* owner) {
    AbrBuffer ret;
    ret.info = info;
    ret.data = (char*) info.data;
    ret.length = length;
    ret.owner = owner;
    return ret;
}

int ABRStartSession(ABR_SESSION session, char* url) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    if (session != 0) {
        if (url == NULL) {
            GST_DEBUG_OBJECT(src, "Empty URI");
        }
        /* Play an asset all the way through */
        AbrSetSourceURI(session, url, ABR_SEEK_LIVE, ABR_POSITION_START_POINT);

        return 1;

    } else {
        GST_DEBUG_OBJECT(src, "session undefined\n");
    }
    return 0;
}

void ABRFinalizeSession(ABR_SESSION session) {
    AbrStop(session, ABR_STOP_MOSTLY);
    AbrDestroySession(session);
}

int ABRPreProcessAsync(ABR_SESSION session,
                       const ABR_PREPROCESS_INFO *const preProcessInfo,
                       const unsigned char *const sourceData,
                       unsigned char *const intermediateBuffer,
                       unsigned char *const destinationBuffer,
                       const unsigned long dataLength,
                       ABR_PREPROCESS_RESULT *const result)
{
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    *result = ABR_PREPROCESS_RESULT_PENDING;
    // add to thread pool
    AsyncDecryptData* data = new AsyncDecryptData(*preProcessInfo, destinationBuffer, dataLength);

    data->addKey(src->decryptKey);

    if(g_thread_pool_push(src->decryptionThreadPool, data, NULL)) {
        return PREPROCESSING_SUCCESSFUL;
    } else {
        //PREPROCESSSING_FAILED, PREPROCESSING_NOT_DONE,
        delete data;
        *result = ABR_PREPROCESS_RESULT_FAILED;
        return PREPROCESSING_NOT_DONE;
    }
}

void ABRKeyUriChange(ABR_SESSION session, const char *const uri) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    GST_DEBUG_OBJECT(src, "New Key Uri = '%s'\n", uri);
}

static GstURIType
gst_nds_abr_src_uri_get_type (GType type)
{
    return GST_URI_SRC;
}

static const gchar *const *
gst_nds_abr_src_uri_get_protocols (GType type)
{
    static const gchar *protocols[] = { "http", "https", NULL };

    return protocols;
}

static gchar *
gst_nds_abr_src_uri_get_uri (GstURIHandler * handler)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC(handler);

    /* FIXME: make thread-safe */
    return g_strdup(src->location);
}

static gboolean
gst_nds_abr_src_uri_set_uri (GstURIHandler * handler, const gchar * uri,
        GError ** error)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC(handler);

    return gst_nds_abr_src_set_location(src, uri);
}


static void
gst_nds_abr_src_uri_handler_init (gpointer g_iface, gpointer iface_data)
{
    GstURIHandlerInterface *iface = (GstURIHandlerInterface *) g_iface;

    iface->get_type = gst_nds_abr_src_uri_get_type;
    iface->get_protocols = gst_nds_abr_src_uri_get_protocols;
    iface->get_uri = gst_nds_abr_src_uri_get_uri;
    iface->set_uri = gst_nds_abr_src_uri_set_uri;
}



/* PACKAGE: this is usually set by autotools depending on some _INIT macro in
 * configure.ac and then written into and defined in config.h, but we can just
 * set it ourselves here in case someone doesn't use autotools to compile this
 * code. GST_PLUGIN_DEFINE needs PACKAGE to be defined.
 */
#ifndef PACKAGE
#define PACKAGE "ndsabrsrc"
#endif

/* gstreamer looks for this structure to register ndsabrsrcs
 *
 * exchange the string 'Template ndsabrsrc' with your ndsabrsrc description
 */
#ifndef VERSION
#define VERSION "0.1"
#endif

GST_PLUGIN_DEFINE (
        GST_VERSION_MAJOR,
        GST_VERSION_MINOR,
        ndsabrsrc,
        "Wrapper for NDS client Library",
        ndsabrsrc_init,
        VERSION,
        "Proprietary",
        "Cisco/NDS ABR Client",
        "http://www.cisco.com/"
)
