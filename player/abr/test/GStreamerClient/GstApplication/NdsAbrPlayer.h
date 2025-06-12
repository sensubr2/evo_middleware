/*
 * NdsAbrPlayer.h
 *
 * Unsupported ABR-Client test application
 *
 *  Created on: Apr 18, 2014
 *      Author: ercunnin
 */

#ifndef NDSABRPLAYER_H_
#define NDSABRPLAYER_H_

#include <stdio.h>
#include <gst/gst.h>
#include <glib.h>

#include <ctype.h>
#include <stdlib.h>

typedef enum{
    CODEC_H264,
    CODEC_C265,
    CODEC_H265,
} VideoCodec;

typedef enum{
    LOG_SILENT,
    LOG_ERROR,
    LOG_WARN,
    LOG_TRACE
} LogLevel;

typedef struct _NdsApplication NdsApplication;

struct _NdsApplication
{
    //pipeline elements
    GstPipeline *pipeline;
    GstElement *ndsAbrSrc;
    GstElement *audioParser;
    GstElement *audioQueue;
    GstElement *audioDecoder;
    GstElement *audioSink;
    GstElement *videoQueue;
    GstElement *videoParser;
    GstElement *videoDecoder;
    GstElement *videoConverter;
    GstElement *videoScaler;
    GstElement *videoSink;

    GstElement *audioBin;
    gboolean binInPipeline;

    char* altAudio;

    guint pipelineBuffer;
    guint busWatchId;

    GMainLoop *loop;
    GstBus *bus;
    guint sourceid;
    volatile gboolean kill;
    gboolean abrDebug;
    gboolean abrAsyncHttp;
    VideoCodec codec;
    gboolean sinkSync;
    gint resolution;
    LogLevel logLevel;
    
    guint bufferContentId;
    
    GThread *gstThread;
    //GThread *inputThread;

    GString *inputCommandStr;
    
    char* decryptKey;

};

#endif /* NDSABRPLAYER_H_ */
