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

#ifndef __GST_NDSABRSRC_H__
#define __GST_NDSABRSRC_H__

#include <gst/gst.h>
#include <gst/gstelement.h>
#include <ABR.h>
#include <stdio.h>

#include "gstndsabrclock.h"

G_BEGIN_DECLS

/* #defines don't like whitespacey bits */
#define GST_TYPE_NDSABRSRC \
        (gst_nds_abr_src_get_type())
#define GST_NDSABRSRC(obj) \
        (G_TYPE_CHECK_INSTANCE_CAST((obj),GST_TYPE_NDSABRSRC,GstNdsAbrSrc))
#define GST_NDSABRSRC_CLASS(klass) \
        (G_TYPE_CHECK_CLASS_CAST((klass),GST_TYPE_NDSABRSRC,GstNdsAbrSrcClass))
#define GST_IS_NDSABRSRC(obj) \
        (G_TYPE_CHECK_INSTANCE_TYPE((obj),GST_TYPE_NDSABRSRC))
#define GST_IS_NDSABRSRC_CLASS(klass) \
        (G_TYPE_CHECK_CLASS_TYPE((klass),GST_TYPE_NDSABRSRC))

typedef struct _GstNdsAbrSrc      GstNdsAbrSrc;
typedef struct _GstNdsAbrSrcClass GstNdsAbrSrcClass;

typedef void* GST_SRC_ELEMENT;


typedef enum{
    TS_DELIVERY,
    ES_DELIVERY,
} DeliveryType;

typedef enum{
    UNKNOWN_BUFFER,
    AUDIO_BUFFER,
    VIDEO_BUFFER,
    TS_BUFFER
} BufferType;

typedef struct{
    char* data;
    unsigned long length;
    GstMapInfo info;
    GstBuffer* owner;
} AbrBuffer;

typedef enum{
    ABR_STREAM_EOS,
    ABR_STREAM_STREAM_START,
    ABR_STREAM_INVALID,
    ABR_STREAM_NEW_SEGMENT
} AbrStreamSignal;

struct _GstNdsAbrSrc
{
    /*GstElement element;*/
    GstElement element;
    GstPad *videoPad;
    GstPad *audioPad;
    GstCaps *videoCaps;
    GstCaps *audioCaps;
    GMainContext *context;       /* I/O context. */
    GMainLoop *loop;             /* Event loop. */
    GstFlowReturn ret;           /* Return code from callback. */

    gchar *location;             /* Full URI to the manifest */
    DeliveryType deliveryType;
    gboolean resetPtsOffset;
    unsigned long long ptsOffset;
    unsigned long long lastPts;
    unsigned long long seekOffset;
    gboolean blockData;
    gint subtitleStreamId;
    guint memoryPoolSize;
    gint livePointGuard;
    gint audioStreamId;
    gint videoStreamId;
    gint lowestLogLevel;
    gchar *altAudioMatch;
    gboolean overrideVideoCaps;
    gboolean pandaEnabled;

    gboolean audioPadInitialized;
    gboolean videoPadInitialized;
    gboolean abrLogging;
    gboolean abrAsyncHttp;

    gboolean iframes;

    GstBuffer *typeFindAudioBuffer;
    GstBuffer *typeFindVideoBuffer;

    GstNdsAbrClock* myClock;

    GstClockTime lastDisplayPts;

    ABR_SESSION _session;
    ABR_CALLBACKS _callbacks;

    unsigned char* decryptIntermediateBuffer;
    int decryptIntermediateBufferLen;
    GThreadPool* decryptionThreadPool;

    GBytes* decryptKey;
};

struct _GstNdsAbrSrcClass
{
    GstElementClass parent_class;
};

GType gst_nds_abr_src_get_type (void);

G_END_DECLS

#endif /* __GST_NDSABRSRC_H__ */
