/*
 * GStreamer
 * Copyright (C) 2005 Thomas Vander Stichele <thomas@apestaart.org>
 * Copyright (C) 2005 Ronald S. Bultje <rbultje@ronald.bitfreak.net>
 * Copyright (C) 2014 ercunnin <<user@hostname.org>>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a
 * copy of this software and associated documentation files (the "Software"),
 * to deal in the Software without restriction, including without limitation
 * the rights to use, copy, modify, merge, publish, distribute, sublicense,
 * and/or sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
 * DEALINGS IN THE SOFTWARE.
 *
 * Alternatively, the contents of this file may be used under the
 * GNU Lesser General Public License Version 2.1 (the "LGPL"), in
 * which case the following provisions apply instead of the ones
 * mentioned above:
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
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
 * The ABR library currently handles all HTTP transactions and is initialized
 * in ABRInitSession.  For ES delivery, the ABRHandleAllPES is registered with the
 * library, and all A/V data flows through this callback. For TS delivery,
 * data flows through the ABRHandleData callback.  TS Delivery can only be enabled
 * for TS based formats (this plugin does NOT perform conversion from ISO to TS).
 *
 * ABRHandleAllPES and ABRHandleData are responsible for copying the data out of
 * the library, allowing the library to free the passed memory after the respective
 * callback returns. The data is copied into a Gstreamer buffer then sent to
 * gst_nds_abr_src_feed_data.
 *
 * gst_nds_abr_src_feed_data attempts to discover the codec of the media contained
 * in the buffer and checks if there is a pad for that media type. if there is no pad,
 * one is created and initialized dynamically.  Caps are assigned to the pad, and
 * the buffer is pushed out. The buffer will be freed by a downstream element
 * (unless we need to discard it for some reason)
 */

/* FIXME:
 * This element is currently written as a 'source', but it does not conform
 * to gstreamer source requirements.  Namely, we handle the http protocol
 * but only URIs that are ABR manifests. A real HTTP source in gstreamer should
 * be able to handle any URI. Really, this plugin should be set up as a demuxer.
 * There are two possible options:
 *      1. (Best option) Write http downloader callbacks that use the gstreamer
 *      http downloader API and pass them into the ABR lfibrary instead
 *      of the curl-based http downloader.
 *      2. (Workaround) Use souphttpsrc to download the MPD and pass it into this
 *      'demux' plugin, then continue to download segments with curl
 *
 * This plugin implements the URI handler interface as a temporary workaround
 * for the problem above - you can set the element rank to GST_RANK_PRIMARY
 * to get playbin to recognize this as an HTTP source. If you do this
 * playbin should work but the pipeline will blow up if you try to give it a URI
 * to something other than an ABR manifest.
 *
 * This plugin works with HEVC, but you need to specify the caps in the pipeline:
 *      gst-launch-1.0 ndsabrsrc location=
 *          http://10.86.61.161/isobmff/HEVC/HeatCelticsGame7_AC_HEVC_DASH_2s_seg_1280x720_5000kbps.mpd
 *          delivery=es name=dem ! video/x-h265, framerate=30000/1001 !
 *          multiqueue use-buffering=true ! libde265dec mode=raw ! queue ! videoconvert
 *          ! videoscale ! autovideosink dem. ! queue max-size-buffers=0 max-size-time=0
 *          max-size-bytes=0 ! aacparse ! avdec_aac ! autoaudiosink
 * You have to specify the caps because at the time of writing the gst typefind
 * functions do not recognize HEVC.  This issue should be resolved by the community or
 * we can contribute the typefind functionality back to the gst community.
 */

#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include "gstndsabrsrc.h"
#include <gst/base/gsttypefindhelper.h>
#include <string.h>


GST_DEBUG_CATEGORY_STATIC (gst_nds_abr_src_debug);
#define GST_CAT_DEFAULT gst_nds_abr_src_debug
#define PLUGIN_NAME(NAME) NAME
#define MAX_BUFFER_SIZE 4096
#define TYPE_FIND_MIN_SIZE 2048
#define PTS_GAP_GUARD (500*1000*1000)

/* Panda Tuning Defaults */
/* (w) Probing additive increase bitrate (bps) */
#define PANDA_PROBE_BANDWIDTH 700000
/* (K) Probing convergence rate */
#define PANDA_PROBE_CONVERGENCE_RATE 0.07
/* (b) Buffer convergence rate */
#define PANDA_BUFFER_CONVERGENCE_RATE 0.2
/* (e) Upshift safety margin */
#define PANDA_UPSHIFT_SAFETY_MARGIN 0.1
/* (a) Smoothing convergence rate */
#define PANDA_SMOOTHING_CONVERGENCE_RATE 0.1
/* (B0) Target buffer duration (ms) */
#define PANDA_TARGET_BUFFER_LEVEL 14000



enum
{
    PROP_0,
    PROP_LOCATION,
    PROP_DELIVERY,
    PROP_ABRDEBUG,
    PROP_ALTAUDIO,
    PROP_OVERRIDE_VIDEO_CAPS,
    PROP_ENABLE_PANDA
};

#define VIDEO_CAPS                      \
        GST_STATIC_CAPS (               \
                "video/x-h264;"         \
                "video/x-h265;"         \
                "video/x-raw;"          \
                "video/mpegts;"         \
        )

static GstStaticPadTemplate audiotemplate = GST_STATIC_PAD_TEMPLATE ("asrc",
        GST_PAD_SRC,
        GST_PAD_SOMETIMES,
        GST_STATIC_CAPS("audio/mpeg")
);

static GstStaticPadTemplate videotemplate = GST_STATIC_PAD_TEMPLATE ("vsrc",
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
static gboolean gst_nds_abr_src_event (GstPad * pad, GstEvent * event);
static gboolean gst_nds_abr_src_seek (GstNdsAbrSrc *src, GstEvent *event);
void gst_nds_abr_src_feed_data(GST_SRC_ELEMENT gstElement, void* buffer,
        unsigned long long pts, BufferType bufferType);
void gst_nds_abr_src_send_event(GST_SRC_ELEMENT gstElement, AbrStreamSignal signal, GstPad *pad);
static void gst_nds_abr_src_uri_handler_init (gpointer g_iface,
        gpointer iface_data);
gboolean gst_nds_abr_src_init_pad(GstNdsAbrSrc* src, GstPad* pad, GstCaps *caps);
static gboolean gst_nds_abr_src_stop (GstElement * bsrc);


/* These routines manipulate the ABR library */
AbrBuffer ABRNewBufferWithOwner(char* data, unsigned long length, GstBuffer* owner);
void ABRHandleData(ABR_SESSION s, const char* const ts, const unsigned long tsLength);
void ABRHandleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals,
        const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);
void ABRDataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo,
        const int followingFlush, const int followingEcmPsiChange);
void ABRRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams, const int noOfStreams);
void ABRHandleAllPES(ABR_SESSION session, const ABR_PES *const pes);
void ABRHandleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick);
void ABRCatchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo);
void ABRCatchContentEnd(ABR_SESSION session);
void ABRCatchStatusNotification(ABR_SESSION s, const enum ABR_STATUS status);
int ABRStartSession(ABR_SESSION session, char* url);
ABR_SESSION ABRInitSession(GstNdsAbrSrc *src);
void ABRFinalizeSession(ABR_SESSION session);
void ABRSessionLogger(const char *file, const int line, const int logLevel, const char *entry);

#define gst_nds_abr_src_parent_class parent_class
G_DEFINE_TYPE_WITH_CODE (GstNdsAbrSrc, gst_nds_abr_src, GST_TYPE_ELEMENT,
        G_IMPLEMENT_INTERFACE (GST_TYPE_URI_HANDLER,
                gst_nds_abr_src_uri_handler_init));


/* Register delivery types as enum */
#define GST_TYPE_NDSABRSRC_DELIVERY (gst_nds_abr_src_delivery_get_type ())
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
                g_enum_register_static ("GstNdsAbrSrcDelivery",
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

    gobject_class->set_property = gst_nds_abr_src_set_property;
    gobject_class->get_property = gst_nds_abr_src_get_property;
    gobject_class->finalize = gst_nds_abr_src_finalize;


    g_object_class_install_property (gobject_class, PROP_LOCATION,
            g_param_spec_string ("location", "Location",
                    "Location to read from", "",
                    G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property (G_OBJECT_CLASS (klass), PROP_DELIVERY,
            g_param_spec_enum ("delivery", "Delivery",
                    "Format of the delivered buffers",
                    GST_TYPE_NDSABRSRC_DELIVERY, TS_DELIVERY,
                    G_PARAM_READWRITE));
    g_object_class_install_property (G_OBJECT_CLASS (klass), PROP_ABRDEBUG,
            g_param_spec_boolean ("abr-debug", "AbrDebug",
                    "Print log messages from ABR library (for debug purposes)",
                    FALSE, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property (G_OBJECT_CLASS (klass), PROP_OVERRIDE_VIDEO_CAPS,
            g_param_spec_boolean ("override-video-caps", "OverrideVideoCaps",
                    "Override caps discovery for video stream.  Use this flag "
                    "with a caps filter if you have negotiation problems",
                    FALSE, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property (gobject_class, PROP_ALTAUDIO,
            g_param_spec_string ("alt-audio", "AltAudio",
                    "Select alternate audio", "",
                    G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_property (G_OBJECT_CLASS (klass), PROP_ENABLE_PANDA,
            g_param_spec_boolean ("enable-panda", "Panda",
                    "Enable/Disable PANDA adaptation algorithm",
                    FALSE, G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));

    gst_element_class_add_pad_template (gstelement_class,
            gst_static_pad_template_get (&videotemplate));
    gst_element_class_add_pad_template (gstelement_class,
            gst_static_pad_template_get (&audiotemplate));


    gst_element_class_set_details_simple(gstelement_class,
            "Nds Client Library wrapper",
            "Example/FirstExample",
            "Show the basic structure of the plugin",
            "ercunnin <ercunnin@cisco.com>");

    gstelement_class->change_state = gst_nds_abr_src_change_state;
}

/* initialize the new element
 * initialize instance structure
 * FIXME: Some of these things should be configurable
 */
static void
gst_nds_abr_src_init (GstNdsAbrSrc * src)
{
    src->resetPtsOffset=TRUE;
    src->ptsOffset=0;
    src->audioPadInitialized=FALSE;
    src->videoPadInitialized=FALSE;
    src->blockData=FALSE;
    src->seekOffset=0;
    src->lastPts=0;
    src->subtitleStreamId = 0;
    src->memoryPoolSize = 8999936;  //divisibe by 16 & 188
    src->livePointGuard = 0;
    src->audioStreamId = -1;
    src->videoStreamId = -1;
    src->lowestLogLevel = ABR_LOG_TRACE;
    src->abrLogging=FALSE;
    src->audioCaps=gst_caps_from_string("ANY");
    src->videoCaps=gst_caps_from_string("ANY");
    src->altAudioMatch=NULL;
    src->overrideVideoCaps=FALSE;
    src->typeFindAudioBuffer=gst_buffer_new();
    src->typeFindVideoBuffer=gst_buffer_new();
    src->pandaEnabled=FALSE;
}


static void
gst_nds_abr_src_set_property (GObject * object, guint prop_id,
        const GValue * value, GParamSpec * pspec)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC (object);

    switch (prop_id) {
    case PROP_LOCATION:
    {
        const gchar *location;
        location = g_value_get_string (value);
        GST_DEBUG_OBJECT(src,  "Setting location property to %s\n",location);
        if (location == NULL) {
            GST_WARNING ("location property cannot be NULL");
            goto done;
        }
        if (!gst_nds_abr_src_set_location (src, location)) {
            GST_WARNING ("badly formatted location");
            goto done;
        }
        break;
    }
    case PROP_ALTAUDIO:
    {
        const gchar *altaudio;
        altaudio = g_value_get_string (value);
        GST_DEBUG_OBJECT(src,  "Setting alternative audio selection to %s\n",altaudio);
        if (altaudio == NULL) {
            goto done;
        }
        if (!gst_nds_abr_src_set_audio (src, altaudio)) {
            GST_WARNING ("badly formatted audio selection");
            goto done;
        }
        break;
    }
    case PROP_DELIVERY:
    {
        gst_nds_abr_src_set_delivery_type (src, g_value_get_enum (value));
        break;
    }
    case PROP_ABRDEBUG:
    {
        src->abrLogging = g_value_get_boolean (value);
        break;
    }
    case PROP_OVERRIDE_VIDEO_CAPS:
    {
        src->overrideVideoCaps = g_value_get_boolean (value);
        break;
    }
    case PROP_ENABLE_PANDA:
    {
        src->pandaEnabled = g_value_get_boolean (value);
        break;
    }
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
        break;
    }
    done:
    return;
}

static void
gst_nds_abr_src_get_property (GObject * object, guint prop_id,
        GValue * value, GParamSpec * pspec)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC (object);

    switch (prop_id) {
    case PROP_LOCATION:
        g_value_set_string (value, src->location);
        break;
    case PROP_ALTAUDIO:
        g_value_set_string (value, src->altAudioMatch);
        break;
    case PROP_DELIVERY:
        g_value_set_enum (value, src->deliveryType);
        break;
    case PROP_ABRDEBUG:
        g_value_set_boolean (value, src->abrLogging);
        break;
    case PROP_OVERRIDE_VIDEO_CAPS:
        g_value_set_boolean (value, src->overrideVideoCaps);
        break;
    case PROP_ENABLE_PANDA:
        g_value_set_boolean (value, src->pandaEnabled);
        break;
    default:
        G_OBJECT_WARN_INVALID_PROPERTY_ID (object, prop_id, pspec);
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
    GST_DEBUG_CATEGORY_INIT (gst_nds_abr_src_debug, "ndsabrsrc",
            0, "Template ndsabrsrc");
    return gst_element_register (ndsabrsrc, "ndsabrsrc", GST_RANK_NONE,
            GST_TYPE_NDSABRSRC);
}

gboolean gst_nds_abr_src_init_pad(GstNdsAbrSrc* src, GstPad* pad, GstCaps *caps){
    if(!(gst_pad_set_active (pad, TRUE) && gst_element_add_pad(GST_ELEMENT(src), pad))) {
        GST_ERROR("Dynamic pad creation failed");
        return FALSE;
    }


    /* FIXME: gst_pad_set_caps will return false if caps are not fixed (our defaults
     * are not fixed) */
    gst_pad_set_caps (pad,  caps);
    gst_pad_set_element_private (pad, src);
    gst_pad_set_event_function(pad, &gst_nds_abr_src_event);

    /* Downstream elements might need a new segment to initialize themselves */
    gst_nds_abr_src_send_event(src, ABR_STREAM_NEW_SEGMENT, pad);

    return TRUE;
}

/* This is a helper function for gst_nds_abr_src_feed_data.
 *
 * Use the typefind utility to discover the caps for a pad
 * based on the data in the buffer we are trying to send.
 * Typefind may fail if the first buffer is too small, so accumulate
 * TYPE_FIND_MIN_SIZE in a scratch buffer before calling typefind.
 * If more data is needed, the data in gstbuf is merged into the (provided)
 * typefindscratch buffer, and this routine returns false.  The calling routine
 * must continue to call with new data and the same scratch buffer until
 * the scratch buffer size > TYPE_FIND_MIN_SIZE
 *
 * Returning FALSE means we need to accumulate more before calling typefind
 *
 * FIXME This function is rather confusing.  This logic should be refactored.
 */
gboolean gst_nds_abr_src_discover_caps(
        GstNdsAbrSrc* src,
        GstBuffer** gstbuf, /* Buffer currently being processed */
        GstBuffer** typefindScratch,
        GstCaps** discoveredCaps){

    //accumulate step
    if(GST_BUFFER_SIZE((*typefindScratch)) < TYPE_FIND_MIN_SIZE){
        *typefindScratch = gst_buffer_join(*typefindScratch, *gstbuf);
        if(GST_BUFFER_TIMESTAMP(*typefindScratch)==GST_CLOCK_TIME_NONE)
                GST_BUFFER_TIMESTAMP(*typefindScratch)=GST_BUFFER_TIMESTAMP(*gstbuf);
        return FALSE;
    }

    GST_BUFFER_TIMESTAMP(*gstbuf) = GST_BUFFER_TIMESTAMP(*typefindScratch);
    *gstbuf = gst_buffer_join(*typefindScratch, *gstbuf);
    *discoveredCaps =gst_type_find_helper_for_buffer(NULL, *gstbuf, NULL);
    if(*discoveredCaps==NULL){
        GST_DEBUG_OBJECT(src, "Could not autodiscover caps. Defaulting to ANY"
                "(You need to use a caps filter in your pipeline)");
        *discoveredCaps = gst_caps_from_string("ANY");
    }
    return TRUE;
}

/* This routine discovers and assigns metadata to gstreamer buffers,
 * creates the appropriate dynamic pads to inject them into the pipeline
 * then pushes the buffers into the pipeline
 */
void gst_nds_abr_src_feed_data(GST_SRC_ELEMENT gstElement, void* buffer,
        unsigned long long pts, BufferType bufferType){

    GstNdsAbrSrc* src = (GstNdsAbrSrc*)gstElement;
    GstBuffer* gstbuf = (GstBuffer*) buffer;
    GstPad** outputPad = NULL;

    /* Convert 90KHz PTS to nS. */
    GST_BUFFER_TIMESTAMP(gstbuf) =  (pts * 1000 * 1000) / 90;
    if (src->resetPtsOffset == TRUE) {
        /* G-Streamer has issues if the initial PTS is too far out of
         * range. We'll try to normalize the PTS down to a SANE range
         * (experimentally determined).
         */
        GstClockTime minGstStartPts = PTS_GAP_GUARD;  /* 50mSec */
        while ((GST_BUFFER_TIMESTAMP(gstbuf) - src->ptsOffset) > minGstStartPts) {
            src->ptsOffset += minGstStartPts;
        }
        src->resetPtsOffset = FALSE;
    }

    if ( gstbuf!= NULL && src->blockData==FALSE){
        GST_DEBUG_OBJECT(src,  "Buffer received from ABR library. pts %llu\n", pts);
        /* Figure out which pad to send on or create a new pad if we need to */
        switch (bufferType){
        case AUDIO_BUFFER:
            outputPad = &src->audioPad;
            if (src->audioPadInitialized==FALSE){
                if(!gst_nds_abr_src_discover_caps(src, &gstbuf,
                        &src->typeFindAudioBuffer,&src->audioCaps)){
                    return;
                }
                GST_DEBUG_OBJECT(src, "audio caps are %s\n", gst_caps_to_string(src->audioCaps));
                src->audioPad = gst_pad_new_from_static_template(&audiotemplate,"audio");
                src->audioPadInitialized = gst_nds_abr_src_init_pad(src, src->audioPad, src->audioCaps);
            }
            gst_buffer_set_caps(gstbuf, src->audioCaps);
            break;
        case VIDEO_BUFFER:
            outputPad = &src->videoPad;
            if (src->videoPadInitialized==FALSE){
                if(!src->overrideVideoCaps && !gst_nds_abr_src_discover_caps(src, &gstbuf,
                        &src->typeFindVideoBuffer,&src->videoCaps)){
                    return;
                }
                GST_DEBUG_OBJECT(src, "video caps are %s\n", gst_caps_to_string(src->videoCaps));
                src->videoPad = gst_pad_new_from_static_template(&videotemplate,"video");
                src->videoPadInitialized = gst_nds_abr_src_init_pad(src, src->videoPad, src->videoCaps);
            }
            gst_buffer_set_caps(gstbuf, src->videoCaps);
            break;
        case TS_BUFFER:
            outputPad = &src->videoPad;
            if (src->videoPadInitialized==FALSE){
                src->videoCaps =gst_type_find_helper_for_buffer(NULL, gstbuf, NULL);
                if(src->videoCaps==NULL){
                    GST_DEBUG_OBJECT(src, "Could not autodiscover caps. Defaulting to video/mpegts");
                    src->videoCaps = gst_caps_from_string("video/mpegts");
                }
                GST_DEBUG_OBJECT(src, "ts caps are %s\n", gst_caps_to_string(src->videoCaps));
                src->videoPad = gst_pad_new_from_static_template(&videotemplate,"video");
                src->videoPadInitialized = gst_nds_abr_src_init_pad(src, src->videoPad, src->videoCaps);
                /* We don't need these typefind accumulation buffers for TS*/
                gst_nds_abr_src_free_buffer(src->typeFindAudioBuffer);
                gst_nds_abr_src_free_buffer(src->typeFindVideoBuffer);
            }
            gst_buffer_set_caps(gstbuf, src->videoCaps);
            break;
        default: /*Buffer type unknown, buffer will be discarded */
            GST_DEBUG_OBJECT(src, "Buffer type unknown");
            break;
        }

        if(*outputPad!=NULL){
            GST_BUFFER_TIMESTAMP(gstbuf)= (GST_BUFFER_TIMESTAMP(gstbuf) - src->ptsOffset)+src->seekOffset;
            GST_DEBUG_OBJECT(src, "Buffer of type %d, PTS.raw(%llu), PTS.adj(%llu)",
                             bufferType, pts, GST_BUFFER_TIMESTAMP(gstbuf)/90000);
            src->lastPts=GST_BUFFER_TIMESTAMP(gstbuf);
            gst_pad_push(*outputPad,gstbuf);
        } else{
            GST_DEBUG_OBJECT(src, "Discarding buffer");
            gst_nds_abr_src_free_buffer(gstbuf);
        }
    }
    else{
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

void gst_nds_abr_src_send_event(GST_SRC_ELEMENT gstElement, AbrStreamSignal signal, GstPad *pad){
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
    case ABR_STREAM_INVALID:
        GST_DEBUG_OBJECT(src, "Could not fetch manifest.  Check URL\n");
        gst_nds_abr_src_change_state(GST_ELEMENT(src), GST_STATE_CHANGE_PAUSED_TO_READY);
        break;
    case ABR_STREAM_NEW_SEGMENT:
        event = gst_event_new_new_segment(FALSE,1.0,GST_FORMAT_TIME,0,-1, 0);
        gst_event_ref(event);
        gst_pad_push_event(pad,event);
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
        g_free (src->location);
        src->location = NULL;
    }
    src->location = g_strdup (uri);
    return TRUE;
}

static gboolean
gst_nds_abr_src_set_audio (GstNdsAbrSrc * src, const gchar * audio)
{
    if (src->altAudioMatch) {
        g_free (src->altAudioMatch);
        src->altAudioMatch = NULL;
    }
    src->altAudioMatch = g_strdup (audio);
    return TRUE;
}

static gboolean
gst_nds_abr_src_set_delivery_type (GstNdsAbrSrc * src, int deliveryType)
{
    GST_DEBUG_OBJECT(src, "setting delivery type of %d\n", deliveryType);
    src->deliveryType = deliveryType;
    return TRUE;
}


static AbrBuffer
gst_nds_abr_src_allocate_buffer (GST_SRC_ELEMENT gstSrc, unsigned long dataSize){
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)gstSrc;
    GstBuffer *gstbuf;

    AbrBuffer abrBuf = {.owner=0, .length=0, .data=NULL};


    gstbuf = gst_buffer_try_new_and_alloc(dataSize);

    if (G_UNLIKELY (gstbuf == NULL)) {
        GST_DEBUG_OBJECT(src, "problem allocating buffer\n");
        gst_nds_abr_src_stop((GstElement*) src);
        return abrBuf;
    }

    abrBuf = ABRNewBufferWithOwner((char*) GST_BUFFER_DATA(gstbuf), dataSize, gstbuf);
    return abrBuf;
}


static void
gst_nds_abr_src_free_buffer (gpointer gstbuf)
{
    gst_buffer_unref (GST_BUFFER_CAST (gstbuf));
}


void ABRHandleDeliveryModeChangeCompleteNotification(ABR_SESSION session,
                                                     const int oldDeliveryMode,
                                                     const int newDeliveryMode)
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

    src = GST_NDSABRSRC (element);

    switch (transition) {
    case GST_STATE_CHANGE_NULL_TO_READY:
        src->_session = ABRInitSession(src);
        src->blockData = FALSE;
        break;

    case GST_STATE_CHANGE_READY_TO_PAUSED:
        /* init some state */
        if (!src->location) {
            GST_DEBUG_OBJECT(src, "No URL set.");
            return FALSE;
        }
        ABRStartSession(src->_session, src->location);
        break;

    case GST_STATE_CHANGE_PAUSED_TO_PLAYING:
        src->blockData = FALSE;
        break;

    case GST_STATE_CHANGE_PLAYING_TO_PAUSED:
        /* unblock the tcp tasks and make the loop waiting */
        src->blockData = FALSE;
        break;

    case GST_STATE_CHANGE_PAUSED_TO_READY:
        src->blockData = TRUE;
        break;

    case GST_STATE_CHANGE_READY_TO_NULL:
        src->blockData = TRUE;
        break;

    default:
        break;
    }
    ret = GST_ELEMENT_CLASS (parent_class)->change_state (element, transition);
    return ret;
}

static gboolean
gst_nds_abr_src_stop (GstElement * bsrc)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC (bsrc);;
    GST_DEBUG_OBJECT(src,  "calling gst_nds_abr_src_stop\n");
    if (src->loop) {
        g_main_loop_unref (src->loop);
        g_main_context_unref (src->context);
        src->loop = NULL;
        src->context = NULL;
    }
    ABRFinalizeSession(src->_session);
    return TRUE;
}



static gboolean gst_nds_abr_src_event (GstPad * pad, GstEvent * event)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC (gst_pad_get_parent(pad));
    gboolean res = FALSE;

    switch (event->type)
    {
    case GST_EVENT_SEEK:
    {
        GST_DEBUG_OBJECT(src,"Got seek event\n");
        res = gst_nds_abr_src_seek (src, event);
        gst_event_unref(event);
        return res;
    }
    default:
        break;
    }//end of switch

    return gst_pad_event_default(pad, event);
}

static gboolean gst_nds_abr_src_seek (GstNdsAbrSrc *src, GstEvent *event)
{
    gint position;
    GstFormat format;
    gdouble rate;
    GstSeekFlags flags;
    GstSeekType curType, stopType;
    gint64 cur, stop;

    if ( src == NULL )
    {
        return FALSE;
    }

    gst_event_parse_seek (event, &rate, &format, &flags, &curType, &cur, &stopType, &stop);
    if (format == GST_FORMAT_TIME){
        position = cur / GST_MSECOND;

        AbrSeek(src->_session, position, ABR_POSITION_START_POINT);
        /* this call blocks until seek completes */
        AbrGetLastSeekPosition(src->_session,NULL);
        src->seekOffset=src->lastPts;
        src->resetPtsOffset=TRUE;
    }

    return TRUE;
}


static void
gst_nds_abr_src_finalize (GObject * gobject)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC (gobject);
    GST_DEBUG_OBJECT(src,  "calling gst_nds_abr_src_finalize\n");
    if (src->_session != NULL)
        ABRFinalizeSession(src->_session);

    GST_DEBUG_OBJECT (src, "finalize");

    G_OBJECT_CLASS (parent_class)->finalize (gobject);
}


/* This routine is enabled in TS delivery mode and
 * copies TS data from the ABR library into
 * gst buffers and calls nds_abr_src_feed_data to be stuffed
 * down the pipeline
 */
void ABRHandleData(ABR_SESSION s, const char* const ts, const unsigned long tsLength) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    AbrBuffer abrBuf = gst_nds_abr_src_allocate_buffer(src, tsLength);
    if (abrBuf.data != NULL){
        memcpy(abrBuf.data, ts, tsLength);
        gst_nds_abr_src_feed_data(src, abrBuf.owner, 0, TS_BUFFER);
    }
    else{
        GST_DEBUG_OBJECT(src, "buffer allocation failed, quitting\n");
        AbrStop(s, ABR_STOP_MOSTLY);
    }
}


void ABRHandleDemuxReady(ABR_SESSION s, const ABR_H264_NAL *const nals,
        const unsigned long nalCount,
        const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig) {
    AbrStart(s);
}



void ABRDataIsReady(ABR_SESSION s, const ABR_CHUNK_INFO * const chunkInfo,
        const int followingFlush, const int followingEcmPsiChange) {
    AbrStart(s);
}


/* FIXME Crude implementation of alternative language selection.
 * This routine uses basic substring matching to try to match a user-fed
 * audio stream identifier with the audio streams available in the manifest.
 * Regexp would be useful here, but is not used in order keep the plugin
 * dependencies small.
 */
void ABRRefreshStreams(ABR_SESSION s, ABR_STREAM_DETAIL *streams,
        const int noOfStreams) {
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
    int video_index = -1;
    int audio_index = -1;
    int text_index = -1;
    int i=0;
    int audioStreamIndeces[10] = {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
    int audioStreamCount=0;

    /* Select last A/V indexes from list of streams */
    /* When a stream has more than one audio or video TS then picking the last
       fakes making a real decision about what we want to use
     */

    for (i = 0; i < noOfStreams; i++){
        if (streams[i]._type == ABR_STREAM_VIDEO) {
            video_index = i;
            src->videoStreamId = streams[i]._id;
        } else if (streams[i]._type == ABR_STREAM_AUDIO) {
            /* If the user is trying to select alternate audio, look for a match
             * in the string they provided
             * FIXME: Add a function that allows the user to query for available
             * audio streams
             */
            if(src->altAudioMatch!=NULL && audioStreamCount<10){
                GST_DEBUG_OBJECT(src,"checking lang index %d\n",i);
                audioStreamIndeces[audioStreamCount++]=i;
                if(audio_index==-1 && strstr(streams[i]._lang, src->altAudioMatch) != NULL){
                    GST_DEBUG_OBJECT(src,"Selecting alternate audio %s\n",
                            streams[i]._lang);
                    audio_index=i;
                    src->audioStreamId = streams[i]._id;
                }
                GST_DEBUG_OBJECT(src,"done checking lang index %d\n",i);
            }
            else{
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
    if(src->altAudioMatch!=NULL && audioStreamCount>0 && audio_index==-1){
        for(i=0; i<audioStreamCount; i++){
            if(audio_index==-1 && streams[audioStreamIndeces[i]]._extendedLang != NULL &&
                    strstr(streams[audioStreamIndeces[i]]._extendedLang,
                            src->altAudioMatch) != NULL){
                GST_DEBUG_OBJECT(src,"Selecting alternate audio %s\n",
                        streams[audioStreamIndeces[i]]._extendedLang);
                audio_index=audioStreamIndeces[i];
                src->audioStreamId = streams[audioStreamIndeces[i]]._id;
                break;
            }
        }
        /* If we STILL can't match a language, just pick the first audio
         * stream we encountered.
         */
        if(audio_index==-1){
            GST_DEBUG_OBJECT(src,"Alternate audio not found. Selecting default audio\n");
            audio_index=audioStreamIndeces[0];
            src->audioStreamId = streams[audioStreamIndeces[0]]._id;
        }
    }

    if (audio_index > -1)
        streams[audio_index]._isSelected = USE_STREAM;
    if (video_index > -1)
        streams[video_index]._isSelected = USE_STREAM;
    if (text_index > -1)
        streams[text_index]._isSelected = USE_STREAM;

}

/* This routine is enabled in ES delivery mode and
 * copies A/V data from the ABR library into
 * gst buffers and calls nds_abr_src_feed_data to be stuffed
 * down the pipeline
 */
void ABRHandleAllPES(ABR_SESSION session, const ABR_PES *const pes){
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    unsigned long totalBytesRemaining = 0; /* Amount of data being passed to this routine */
    unsigned long gstBufferOffset = 0; /* Byte offset into the current gstreamer buffer */
    BufferType type = UNKNOWN_BUFFER;
    unsigned long currentPesIndex=0; /* Current PES chunk being examined */
    unsigned long currentPesOffset=0; /* Byte offset into the current PES chunk */
    AbrBuffer abrBuf;

    /* Exit imediately if this is an empty send */
    if (pes->_dataCount == 0) {
        return;
    }

    if (pes->_id == src->videoStreamId) {
        type = VIDEO_BUFFER;
    } else if (pes->_id == src->audioStreamId) {
        type = AUDIO_BUFFER;
    }

    /* Figure out buffer size for gst buffer allocation */
    unsigned long x;
    for (x=0; x<pes->_dataCount; ++x) {
        totalBytesRemaining += pes->_data[x]._dataLength;
    }

    /* Break up the data being passed into buffers of MAX_BUFFER_SIZE or smaller */
    while(totalBytesRemaining > 0){
        if(totalBytesRemaining>MAX_BUFFER_SIZE){
            abrBuf = gst_nds_abr_src_allocate_buffer(src, MAX_BUFFER_SIZE);
        }
        else{
            abrBuf = gst_nds_abr_src_allocate_buffer(src,totalBytesRemaining);
        }

        if (abrBuf.data != NULL) {
            gstBufferOffset=0;
            while (gstBufferOffset<abrBuf.length){
                unsigned long bytesRemainingInPesChunk =
                        pes->_data[currentPesIndex]._dataLength-currentPesOffset;
                unsigned long bufferBytesAvailable = abrBuf.length-gstBufferOffset;
                if(bytesRemainingInPesChunk > bufferBytesAvailable){
                    memcpy(abrBuf.data+gstBufferOffset,
                            pes->_data[currentPesIndex]._data+currentPesOffset,
                            bufferBytesAvailable);
                    totalBytesRemaining-=bufferBytesAvailable;
                    currentPesOffset+=bufferBytesAvailable;
                    gstBufferOffset+=bufferBytesAvailable; /* This buffer is now full, send it */
                }
                else{
                    memcpy(abrBuf.data+gstBufferOffset,
                            pes->_data[currentPesIndex]._data+currentPesOffset,
                            bytesRemainingInPesChunk);
                    totalBytesRemaining-=bytesRemainingInPesChunk;
                    gstBufferOffset+=bytesRemainingInPesChunk;
                    /* Done with this PES chunk, move to the next one for the next iteration */
                    currentPesOffset=0;
                    ++currentPesIndex;
                }
            }
            GST_DEBUG_OBJECT(src,  "feeding buffer of size %lu\n",abrBuf.length);
            /* gst_buffer_map copies memory, We are done writing so release now */
            gst_nds_abr_src_feed_data(src, abrBuf.owner, pes->_pts, type);
        }
        else{
            GST_DEBUG_OBJECT(src,   "Gstreamer buffer allocation failed, quitting\n");
            AbrStop(session, ABR_STOP_MOSTLY);
        }
    }
}



void ABRHandleDemuxTick(ABR_SESSION s, const ABR_PTS_90_KHZ tick) {
}

void ABRCatchStartTransfer(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo) {
}

void ABRCatchContentEnd(ABR_SESSION session){
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    gst_nds_abr_src_send_event(src, ABR_STREAM_EOS, NULL);
}

struct ABR_STATUS_TYPES { int statusType; const char *statusText; };

static struct ABR_STATUS_TYPES statusTypes[] = {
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

static const char *ust = "unknown status type xxxx";
void ABRLogStatus(const enum ABR_STATUS status, const char *typeStr) {
    int ustLen = strlen(ust);
    char unkStatus[ustLen + 1];
    char *message = &unkStatus[0];

    memcpy(message, ust, ustLen);

    sprintf(&message[sizeof("unknown status type")], "%03d", status);
    message[ustLen] = '\0';

    int i=0;
    while (statusTypes[i].statusType <= 99999) {
        if (status == statusTypes[i].statusType) {
            message = statusTypes[i].statusText;
            break;
        }
        ++i;
    }

    GST_DEBUG("Received %s of \"%s\" from ABR Client", typeStr, message);
}


void ABRCatchStatusNotification(ABR_SESSION s, const enum ABR_STATUS status) {
    ABRLogStatus(status, "Notification");
}


int ABRHandleManifestLoadError(ABR_SESSION s, const enum ABR_STATUS abrStatus) {
    int action = ABR_DONT_RETRY;

    ABRLogStatus(abrStatus, "ManifestLoadError");

    switch (abrStatus) {
    case ABR_STATUS_DOWNLOAD_COMPLETE :
        break;

    case ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT :
    case ABR_STATUS_POINTER_FILE_CORRUPT : {
        static uint32_t retries = 0;
        if (retries < 3) {
            action = ABR_RETRY;
            ++retries;

        } else {
            GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(s);
            gst_nds_abr_src_send_event(src, ABR_STREAM_INVALID, NULL);
        }
    }
        break;

    default :
        action = ABR_RETRY;
        break;
    }

    return action;
}


int ABRHandleContentRetrievalError(ABR_SESSION s, const enum ABR_STATUS abrStatus) {
    int action = ABR_DONT_RETRY;

    ABRLogStatus(abrStatus, "ContentRetrievalError");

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

ABR_SESSION ABRInitSession(GstNdsAbrSrc *src) {

    if(src->abrLogging==TRUE){
        AbrSetLogger(&ABRSessionLogger);
    }
    src->_callbacks._refreshStreams= &ABRRefreshStreams;
    src->_callbacks._network._startOfAssetDownload = &ABRCatchStartTransfer;
    src->_callbacks._statusCatcher = &ABRCatchStatusNotification;
    src->_callbacks._handleIndexingRetrievalError = &ABRHandleManifestLoadError;
    src->_callbacks._handleContentRetrievalError = &ABRHandleContentRetrievalError;
    src->_callbacks._handleDeliveryModeChangeCompleteNotification = &ABRHandleDeliveryModeChangeCompleteNotification;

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
    conf._maxDeliveryPerHandleData = 500000;
    conf._livePointGuardMs = src->livePointGuard;


    //enable PANDA
    conf._panda._flags = src->pandaEnabled;
    conf._panda._probeBandwidth = PANDA_PROBE_BANDWIDTH;
    conf._panda._probeConvergenceRate = PANDA_PROBE_CONVERGENCE_RATE * 100;
    conf._panda._bufferConvergenceRate = PANDA_BUFFER_CONVERGENCE_RATE * 100;
    conf._panda._upshiftSafetyMargin = PANDA_UPSHIFT_SAFETY_MARGIN * 100;
    conf._panda._smoothingConvergenceRate = PANDA_SMOOTHING_CONVERGENCE_RATE * 100;
    conf._panda._targetBufferLevel = PANDA_TARGET_BUFFER_LEVEL;

    ABR_SESSION session = AbrCreateSession(src->_callbacks, conf);
    AbrSetUserData(session, (ABR_USER_DATA)src);
    return session;

}

void ABRSessionLogger(const char *file, const int line, const int logLevel,
        const char *entry)
{
    /* If we can, we'll try to strip the trailing CR/LF from the inbound
     * entry. This is just a convenience to prevent the ABR-Client from messing
     * up the GST log output.
     */
    int entryLen = strlen(entry);
    char *str = g_malloc(entryLen + 1);
    if (str == NULL) {
        GST_DEBUG("(%s:%d) %s", file, line, entry);
    } else {

        /* We have a buffer, we can now proceed to strip the CR/LF from the
         * inbound buffer. This'll just clean up the debug output
         */
        memcpy(str, entry, entryLen);
        int i;
        for (i=entryLen; i>(entryLen-3); --i) {
            if ((str[i] == 0xD) || (str[i] == 0xA)) {
                str[i] = '\0';
            }
        }
        GST_DEBUG("(%s:%d) %s", file, line, str);
    }
    g_free(str);
}

AbrBuffer ABRNewBufferWithOwner(char* data, unsigned long length, GstBuffer* owner){
    AbrBuffer ret;
    ret.data = data;
    ret.length = length;
    ret.owner = owner;
    return ret;
}

int ABRStartSession(ABR_SESSION session, char* url){
    GstNdsAbrSrc* src = (GstNdsAbrSrc*)AbrGetUserData(session);
    if (session != 0) {
        if (url == NULL) {
            GST_DEBUG_OBJECT(src, "Empty URI");
        }
        /* Play an asset all the way through */
        AbrSetSourceURI(session, url, ABR_SEEK_LIVE, ABR_POSITION_START_POINT);

        return 1;
    }
    else{
        GST_DEBUG_OBJECT(src, "session undefined\n");
    }
    return 0;
}

void ABRFinalizeSession(ABR_SESSION session){
    AbrStop(session, ABR_STOP_MOSTLY);
    AbrDestroySession(session);
}

static guint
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
    GstNdsAbrSrc *src = GST_NDSABRSRC (handler);

    /* FIXME: make thread-safe */
    return g_strdup (src->location);
}

static gboolean
gst_nds_abr_src_uri_set_uri (GstURIHandler * handler, const gchar * uri,
        GError ** error)
{
    GstNdsAbrSrc *src = GST_NDSABRSRC (handler);

    return gst_nds_abr_src_set_location (src, uri);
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



/* PACKAGE: this is usually set by autotools depending on some _INIT macro
 * in configure.ac and then written into and defined in config.h, but we can
 * just set it ourselves here in case someone doesn't use autotools to
 * compile this code. GST_PLUGIN_DEFINE needs PACKAGE to be defined.
 */
#ifndef PACKAGE
#define PACKAGE "ndsabrsrc"
#endif

/* gstreamer looks for this structure to register ndsabrsrcs
 *
 * exchange the string 'Template ndsabrsrc' with your ndsabrsrc description
 */


GST_PLUGIN_DEFINE (
        GST_VERSION_MAJOR,
        GST_VERSION_MINOR,
        "ndsabrsrc",
        "Wrapper for NDS client Library",
        ndsabrsrc_init,
        VERSION,
        "LGPL",
        "GStreamer",
        "http://gstreamer.net/"
)
