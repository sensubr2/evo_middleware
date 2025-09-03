/*****************************************************************************
*  Copyright (c) 2005  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  HR16
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  devicedebug.c
*  Author              :  Nigel Parsons
*  Originated          :  04/08/2005
*
*  Description         :  Source file for hdi2cdi debug functions
*
******************************************************************************
*
*  Modification History  (Ref. CVS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   ravis  $$Date:   Jul 24 2006 14:13:50  $
*
******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00875069-Enhance the FEATURE_CONFIG_SIGNAL_SYMMETRY support in SHIM2.0 v1.86
*/

#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <stropts.h>
#include <stdarg.h>
#include <string.h>
#include <stdbool.h>
#include <poll.h>

/* CDI includes */
/* NPPROBLEM - any header files or IOCTLS commented out are due to cdi header file */
/* problems. Ideally, all includes and ioctls would not be commented out */
//#include "atacontrol.h"                  //removed in cdi issue header files
#include "audiodecoder.h"
#include "audiomixer.h"
#include "audiooutput.h"
#include "audiopostprocessor.h"
#include "avmixer.h"
#include "avoutlet.h"
#include "blender.h"
#include "blitter.h"
//#include "ci.h"                    //removed in cdi issue5 header files
#include "clocksync.h"
#include "contiguousmemory.h"
#define PTS VIDEO_PTS
#include "demuxchunkinput.h"
#undef PTS
#include "demuxclockfilter.h"
#include "demuxcommon.h"
#include "demuxcontrol.h"
#include "demuxdescrambler.h"
/* AJB ONLY FOR DSS
#include "demuxdma.h"
AJB */
#include "demuxelementaryfilter.h"
#include "demuxinput.h"
#include "demuxoutput.h"
#include "demuxremux.h"
#include "demuxsectionfilter.h"
#include "demuxtpidfilter.h"
#include "demuxtschannel.h"
#include "denc.h"
#include "digitiser.h"
/* AJB ONLY FOR DSS
#include "dssavchip.h"
AJB */
#ifdef DSS_SUPPORTED
#include "dssdemuxa3ecmfilter.h"
#include "dssdemuxcontrol.h"
#include "dssdemuxcwpfilter.h"
#include "dssdemuxframefilter.h"
#include "dssdemuxpipfilter.h"
#include "dssdemuxrasp.h"
#include "dssdemuxsectionfilter.h"
#include "dssdemuxtschannel.h"
#include "dssdvihdmi.h"
/* AJB ONLY FOR DSS
#include "dssfpindicator.h"
AJB */
#include "dssscreader.h"
#include "dsstuner.h"
#include "dssuserinput.h"
/* AJB ONLY FOR DSS
#include "dssvnm.h"
AJB */
#endif
#include "hdmi.h"
#include "dvihdmi.h"
#include "fpindicator.h"
#include "fpsegmenteddisplay.h"
#include "gpdmachannel.h"
#include "hddac.h"
#include "ieee1394.h"
#include "iframedecoder.h"
#include "irblaster.h"
#include "lnb.h"
#include "mpegencoder.h"
/*#include "networktunnel.h"*/
#include "nvram.h"
#include "raspdemuxraspcontrol.h"
/* CDI issue 15 compatibility issue on this "PTS" macro define and undefine */
#define PTS VIDEO_PTS 
#include "raspdemuxrasp.h"
#undef PTS

#include "raspdemuxraspindexer.h"
#include "relays.h"
#include "remod.h"
#include "resetcontrol.h"
#include "rtc.h"
#include "scart.h"
#include "screader.h"
#include "secondaryscramblingchannel.h"
#include "secondaryscramblingcontrol.h"
#include "serial.h"
#include "spdifformatter.h"
#include "surface.h"
#include "temperaturesensors.h"
#include "tuner.h"
#include "userinput.h"
/* #include "vgdemuxcontrol.h" */
/* #include "vgdemuxdescrambler.h" */
#include "vgdemuxecmcorruptor.h"
#include "vgdemuxicamecmfilter.h"
#include "vgdemuxicamemmfilter.h"
/* AJB only for DSS
#include "vgdemuxicam.h"
AJB */
#include "vgscreader.h"
#define PTS   VIDEO_PTS /* CQ-148249 */
#include "videodecoder.h"
#undef PTS
#include "cdi_proxy.h"

#define MAX_IOCTL_STRING_LEN (50)
#define LOG_TRACE(x) printf x

typedef struct ioctl_names
{
    int  ioctl_value;
    char ioctl_name[MAX_IOCTL_STRING_LEN];
} IOCTL_NAMES;

IOCTL_NAMES name_array[] =
    {//{ATA_CONTROL_SEND_COMMAND, "ATA_CONTROL_SEND_COMMAND"},
    {AUDIO_DECODER_SUBSCRIBE_EVENTS, "AUDIO_DECODER_SUBSCRIBE_EVENTS"},
    {AUDIO_DECODER_GET_EVENTS, "AUDIO_DECODER_GET_EVENTS"},
    {AUDIO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS, "AUDIO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS"},
    {AUDIO_DECODER_GET_CAPS, "AUDIO_DECODER_GET_CAPS"},
    {AUDIO_DECODER_ATTACH_CLOCK_SYNC, "AUDIO_DECODER_ATTACH_CLOCK_SYNC"},
    {AUDIO_DECODER_CONFIGURE, "AUDIO_DECODER_CONFIGURE"},
    {AUDIO_DECODER_START, "AUDIO_DECODER_START"},
    {AUDIO_DECODER_STOP, "AUDIO_DECODER_STOP"},
    {AUDIO_DECODER_FLUSH_RATE_BUFFER, "AUDIO_DECODER_FLUSH_RATE_BUFFER"},
    {AUDIO_DECODER_GET_RATE_BUFFER_STATE, "AUDIO_DECODER_GET_RATE_BUFFER_STATE"},
    {AUDIO_DECODER_SET_LOW_THRESHOLD, "AUDIO_DECODER_SET_LOW_THRESHOLD"},
    {AUDIO_DECODER_START_TONE, "AUDIO_DECODER_START_TONE"},
    {AUDIO_DECODER_STOP_TONE, "AUDIO_DECODER_STOP_TONE"},
    {AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL, "AUDIO_DECODER_HEAVY_COMPRESSION_MODE_CONTROL"},
    {AUDIO_DECODER_DYNAMIC_RANGE_CONTROL, "AUDIO_DECODER_DYNAMIC_RANGE_CONTROL"},
    {AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE, "AUDIO_DECODER_DYNAMIC_RANGE_CONFIGURE"},
    {AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL, "AUDIO_DECODER_DIALOG_NORMALIZATION_CONTROL"},
    {AUDIO_MIXER_GET_AUDIO_DECODER_CONNECTION_IDS, "AUDIO_MIXER_GET_AUDIO_DECODER_CONNECTION_IDS"},
    {AUDIO_MIXER_GET_CAPS, "AUDIO_MIXER_GET_CAPS"},
    {AUDIO_MIXER_ATTACH_AUDIO_DECODER, "AUDIO_MIXER_ATTACH_AUDIO_DECODER"},
    {AUDIO_MIXER_SET_PORT_ATTENUATION, "AUDIO_MIXER_SET_PORT_ATTENUATION"},
    {AUDIO_OUTPUT_GET_CONNECTION_NAME, "AUDIO_OUTPUT_GET_CONNECTION_NAME"},
    {AUDIO_OUTPUT_GET_CAPS, "AUDIO_OUTPUT_GET_CAPS"},
    {AUDIO_OUTPUT_SPEAKERS_CONFIGURE, "AUDIO_OUTPUT_SPEAKERS_CONFIGURE"},
    {AUDIO_OUTPUT_ATTACH_SOURCE, "AUDIO_OUTPUT_ATTACH_SOURCE"},
    {AUDIO_OUTPUT_SET_ATTENUATION, "AUDIO_OUTPUT_SET_ATTENUATION"},
    {AUDIO_OUTPUT_SET_DELAY, "AUDIO_OUTPUT_SET_DELAY"},
    {AUDIO_OUTPUT_MUTE_CONTROL, "AUDIO_OUTPUT_MUTE_CONTROL"},
    {AUDIO_POST_PROCESSOR_GET_CONNECTION_NAME, "AUDIO_POST_PROCESSOR_GET_CONNECTION_NAME"},
    {AUDIO_POST_PROCESSOR_GET_CAPS, "AUDIO_POST_PROCESSOR_GET_CAPS"},
    {AUDIO_POST_PROCESSOR_ATTACH_SOURCE, "AUDIO_POST_PROCESSOR_ATTACH_SOURCE"},
    {AUDIO_POST_PROCESSOR_EFFECT_CONTROL, "AUDIO_POST_PROCESSOR_EFFECT_CONTROL"},
    {AUDIO_POST_PROCESSOR_PROLOGIC_DOWNMIX_CONTROL, "AUDIO_POST_PROCESSOR_PROLOGIC_DOWNMIX_CONTROL"},
    {AUDIO_POST_PROCESSOR_PROLOGIC_DECODE_CONTROL, "AUDIO_POST_PROCESSOR_PROLOGIC_DECODE_CONTROL"},
    {AUDIO_POST_PROCESSOR_CHANNEL_SELECT, "AUDIO_POST_PROCESSOR_CHANNEL_SELECT"},
    {AVMIXER_GET_CAPS, "AVMIXER_GET_CAPS"},
    {AVOUTLET_GET_CAPS, "AVOUTLET_GET_CAPS"},
    {BLENDER_GET_CAPS, "BLENDER_GET_CAPS"},
    {BLENDER_GET_SURFACE_ZLIST_POSITIONS, "BLENDER_GET_SURFACE_ZLIST_POSITIONS"},
    {BLENDER_SET_CANVAS_DIMENSIONS, "BLENDER_SET_CANVAS_DIMENSIONS"},
    {BLENDER_SET_BACKGROUND_COLOUR, "BLENDER_SET_BACKGROUND_COLOUR"},
    {BLENDER_SET_ZLIST, "BLENDER_SET_ZLIST"},
    {BLITTER_GET_CAPS, "BLITTER_GET_CAPS"},
    {BLITTER_GET_FORMAT_CONSTRAINTS, "BLITTER_GET_FORMAT_CONSTRAINTS"},
    {BLITTER_GET_FILL_AREA_CAPS, "BLITTER_GET_FILL_AREA_CAPS"},
    {BLITTER_GET_COPY_AREA_CAPS, "BLITTER_GET_COPY_AREA_CAPS"},
    {BLITTER_GET_RESIZE_AREA_CAPS, "BLITTER_GET_RESIZE_AREA_CAPS"},
    {BLITTER_GET_SHADE_AREA_CAPS, "BLITTER_GET_SHADE_AREA_CAPS"},
    {BLITTER_GET_BLEND_AREA_CAPS, "BLITTER_GET_BLEND_AREA_CAPS"},
    {BLITTER_FILL_AREA, "BLITTER_FILL_AREA"},
    {BLITTER_COPY_AREA, "BLITTER_COPY_AREA"},
    {BLITTER_RESIZE_AREA, "BLITTER_RESIZE_AREA"},
    {BLITTER_SHADE_AREA, "BLITTER_SHADE_AREA"},
    {BLITTER_BLEND_AREA, "BLITTER_BLEND_AREA"},
    //{CI_SUBSCRIBE_EVENTS, "CI_SUBSCRIBE_EVENTS"},
    //{CI_GET_EVENTS, "CI_GET_EVENTS"},
    //{CI_GET_CONNECTION_NAME, "CI_GET_CONNECTION_NAME"},
    //{CI_GET_CAPS, "CI_GET_CAPS"},
    //{CI_ATTACH_SOURCE, "CI_ATTACH_SOURCE"},
    //{CI_CHECK_MODULE_PRESENCE, "CI_CHECK_MODULE_PRESENCE"},
    //{CI_CREATE_TC, "CI_CREATE_TC"},
    //{CI_GET_TC_ID, "CI_GET_TC_ID"},
    //{CI_CREATE_TC_ACK, "CI_CREATE_TC_ACK"},
    //{CI_NEW_TC_REFUSED, "CI_NEW_TC_REFUSED"},
    //{CI_DELETE_TC, "CI_DELETE_TC"},
    //{CI_DELETE_TC_ACK, "CI_DELETE_TC_ACK"},
   // {CI_SEND_SPDU, "CI_SEND_SPDU"},
    //{CI_GET_SPDU_SIZE, "CI_GET_SPDU_SIZE"},
    //{CI_RECEIVE_SPDU, "CI_RECEIVE_SPDU"},
    //{CI_SEND_DATAGRAM, "CI_SEND_DATAGRAM"},
    //{CI_RECEIVE_DATAGRAM, "CI_RECEIVE_DATAGRAM"},
    {CLOCK_SYNC_SUBSCRIBE_EVENTS, "CLOCK_SYNC_SUBSCRIBE_EVENTS"},
    {CLOCK_SYNC_GET_EVENTS, "CLOCK_SYNC_GET_EVENTS"},
    {CLOCK_SYNC_GET_VALUE, "CLOCK_SYNC_GET_VALUE"},
    {CLOCK_SYNC_SET_EVENT_VALUE, "CLOCK_SYNC_SET_EVENT_VALUE"},
    {CLOCK_SYNC_SET_SOURCE, "CLOCK_SYNC_SET_SOURCE"},
    {CONTIGUOUS_MEMORY_SET_BUFFER_SIZE, "CONTIGUOUS_MEMORY_SET_BUFFER_SIZE"},
    {DEMUX_CHUNKINPUT_FLUSH_QUEUE, "DEMUX_CHUNKINPUT_FLUSH_QUEUE"},
  //  {DEMUX_INPUT_GET_STATUS, "DEMUX_INPUT_GET_STATUS"},
    {DEMUX_CHUNKINPUT_CHUNK_READY, "DEMUX_CHUNKINPUT_CHUNK_READY"},
    {DEMUX_CHUNKINPUT_GET_CAPS, "DEMUX_CHUNKINPUT_GET_CAPS"},
    {DEMUX_CLOCKFILTER_GET_CLOCK_SYNC_CONNECTION_IDS, "DEMUX_CLOCKFILTER_GET_CLOCK_SYNC_CONNECTION_IDS"},
    {DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC, "DEMUX_CLOCKFILTER_ATTACH_CLOCK_SYNC"},
    {DEMUX_CLOCKFILTER_GET_CAPS, "DEMUX_CLOCKFILTER_GET_CAPS"},
    {DEMUX_SUBSCRIBE_EVENTS, "DEMUX_SUBSCRIBE_EVENTS"},
    {DEMUX_GET_EVENTS, "DEMUX_GET_EVENTS"},
    {DEMUX_GET_CONNECTION_IDS, "DEMUX_GET_CONNECTION_IDS"},
    {DEMUX_GET_SOURCE_CONNECTION_NAME, "DEMUX_GET_SOURCE_CONNECTION_NAME"},
    {DEMUX_GET_SINK_CONNECTION_NAME, "DEMUX_GET_SINK_CONNECTION_NAME"},
    {DEMUX_START, "DEMUX_START"},
    {DEMUX_STOP, "DEMUX_STOP"},
    {DEMUX_SET_BUFFER_SIZE, "DEMUX_SET_BUFFER_SIZE"},
    {DEMUX_SET_LOW_THRESHOLD, "DEMUX_SET_LOW_THRESHOLD"},
    {DEMUX_SET_HIGH_THRESHOLD, "DEMUX_SET_HIGH_THRESHOLD"},
    {DEMUX_ATTACH_TPIDFILTER, "DEMUX_ATTACH_TPIDFILTER"},
    {DEMUX_ATTACH_TSCHANNEL, "DEMUX_ATTACH_TSCHANNEL"},
    {DEMUX_ATTACH_SOURCE, "DEMUX_ATTACH_SOURCE"},
    {DEMUX_ATTACH_SINK, "DEMUX_ATTACH_SINK"},
    {DEMUX_SET_TS_MODE, "DEMUX_SET_TS_MODE"},
    {DEMUX_CONTROL_GET_CAPS, "DEMUX_CONTROL_GET_CAPS"},
    {DEMUX_DESCRAMBLER_ADD_TPID, "DEMUX_DESCRAMBLER_ADD_TPID"},
    {DEMUX_DESCRAMBLER_REMOVE_TPID, "DEMUX_DESCRAMBLER_REMOVE_TPID"},
    {DEMUX_DESCRAMBLER_SET_CONTROL_WORD, "DEMUX_DESCRAMBLER_SET_CONTROL_WORD"},
/* AJB DSS ONLY    {DEMUX_DMA_GET_CAPS, "DEMUX_DMA_GET_CAPS"},
    {DEMUX_DMA_CONFIGURE, "DEMUX_DMA_CONFIGURE"},
    {DEMUX_DMA_ADD_BLOCK, "DEMUX_DMA_ADD_BLOCK"},
    {DEMUX_DMA_RESET, "DEMUX_DMA_RESET"},
    {DEMUX_DMA_START, "DEMUX_DMA_START"}, */
    {DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE, "DEMUX_ELEMENTARYFILTER_GET_BUFFER_STATE"},
    {DEMUX_ELEMENTARYFILTER_SET_FILTER, "DEMUX_ELEMENTARYFILTER_SET_FILTER"},
    {DEMUX_INPUT_FLUSH_BUFFER, "DEMUX_INPUT_FLUSH_BUFFER"},
    {DEMUX_INPUT_NEXT_CHUNK, "DEMUX_INPUT_NEXT_CHUNK"},
    {DEMUX_INPUT_CHUNK_READY, "DEMUX_INPUT_CHUNK_READY"},
    {DEMUX_INPUT_CONSUME_DATA, "DEMUX_INPUT_CONSUME_DATA"},
    {DEMUX_OUTPUT_NEXT_CHUNK, "DEMUX_OUTPUT_NEXT_CHUNK"},
    {DEMUX_OUTPUT_RELEASE_CHUNK, "DEMUX_OUTPUT_RELEASE_CHUNK"},
    {DEMUX_OUTPUT_GET_CAPS, "DEMUX_OUTPUT_GET_CAPS"},
    {DEMUX_REMUX_ADD_TPID, "DEMUX_REMUX_ADD_TPID"},
    {DEMUX_REMUX_REMOVE_TPID, "DEMUX_REMUX_REMOVE_TPID"},
    {DEMUX_REMUX_GET_CAPS, "DEMUX_REMUX_GET_CAPS"},
    {DEMUX_REMUX_CONFIGURE, "DEMUX_REMUX_CONFIGURE"},
    {DEMUX_REMUX_RESET, "DEMUX_REMUX_RESET"},
    {DEMUX_SECTIONFILTER_SET_FILTER, "DEMUX_SECTIONFILTER_SET_FILTER"},
    {DEMUX_TPIDFILTER_SET_TPID, "DEMUX_TPIDFILTER_SET_TPID"},
    {DEMUX_TSCHANNEL_GET_CAPS, "DEMUX_TSCHANNEL_GET_CAPS"},
    {DENC_GET_BLENDER_CONNECTION_IDS, "DENC_GET_BLENDER_CONNECTION_IDS"},
    {DENC_GET_CAPS, "DENC_GET_CAPS"},
    {DENC_GET_VBI_CAPS, "DENC_GET_VBI_CAPS"},
    {DENC_ATTACH_BLENDER, "DENC_ATTACH_BLENDER"},
    {DENC_GET_DACS_CONFIGURATION, "DENC_GET_DACS_CONFIGURATION"},
    {DENC_SET_DACS_CONFIGURATION, "DENC_SET_DACS_CONFIGURATION"},
    {DENC_SET_STANDARD, "DENC_SET_STANDARD"},
    {DENC_SET_TELETEXT_STANDARD, "DENC_SET_TELETEXT_STANDARD"},
    {DENC_VBI_CONTROL, "DENC_VBI_CONTROL"},
    {DENC_VBI_INSERT_DATA, "DENC_VBI_INSERT_DATA"},
    {DENC_SET_MACROVISION, "DENC_SET_MACROVISION"},
    {DENC_SELF_TEST_CONTROL, "DENC_SELF_TEST_CONTROL"},
    {DENC_GET_OUTPUT_LEVEL_CAPS, "DENC_GET_OUTPUT_LEVEL_CAPS"},
    {DENC_SET_OUTPUT_LEVEL, "DENC_SET_OUTPUT_LEVEL"},
    {DIGITISER_GET_CONNECTION_NAME, "DIGITISER_GET_CONNECTION_NAME"},
    {DIGITISER_GET_CAPS, "DIGITISER_GET_CAPS"},
    {DIGITISER_ATTACH_SOURCE, "DIGITISER_ATTACH_SOURCE"},
    {DIGITISER_START, "DIGITISER_START"},
    {DIGITISER_STOP, "DIGITISER_STOP"},
/* AJB DSS ONLY    {AVCHIP_GET_SECURITY_CHIP_NUMBER, "AVCHIP_GET_SECURITY_CHIP_NUMBER"}, */
  //  {DEMUX_A3ECMFILTER_SET_FILTER, "DEMUX_A3ECMFILTER_SET_FILTER"},
  //  {DEMUX_A3ECMFILTER_GET_ECM, "DEMUX_A3ECMFILTER_GET_ECM"},
  //  {DEMUX_CONTROL_GET_DSS_CAPS, "DEMUX_CONTROL_GET_DSS_CAPS"},
  //  {DEMUX_CWPFILTER_SET_TPID, "DEMUX_CWPFILTER_SET_TPID"},
  //  {DEMUX_CWPFILTER_GET_CWP, "DEMUX_CWPFILTER_GET_CWP"},
  //  {DEMUX_FRAMEFILTER_SET_FILTER, "DEMUX_FRAMEFILTER_SET_FILTER"},
  //  {DEMUX_PIPFILTER_SET_FILTER, "DEMUX_PIPFILTER_SET_FILTER"},
  //  {DEMUX_TSCHANNEL_SET_TS_MODE, "DEMUX_TSCHANNEL_SET_TS_MODE"},
   // {DVIHDMI_GET_HDCP_STATUS, "DVIHDMI_GET_HDCP_STATUS"},
/* AJB DSS ONLY    {FP_GET_PATTERN_MAX_STEPS, "FP_GET_PATTERN_MAX_STEPS"},
    {FP_START_PATTERN, "FP_START_PATTERN"},
    {FP_STOP_PATTERN, "FP_STOP_PATTERN"}, */
/*     {SCREADER_GET_SECURITY_CHIP_NUMBER, "SCREADER_GET_SECURITY_CHIP_NUMBER"}, */
   // {TUNER_GET_DSS_CAPS, "TUNER_GET_DSS_CAPS"},
   // {TUNER_TUNE_DSS, "TUNER_TUNE_DSS"},
    //{TUNER_GET_DSS_STATUS, "TUNER_GET_DSS_STATUS"},
/* AJB DSS ONLY    {USER_INPUT_SET_SYSTEM_CODE, "USER_INPUT_SET_SYSTEM_CODE"}, */
/* AJB DSS ONLY    {VNM_DIAGNOSTICS, "VNM_DIAGNOSTICS"}, */
#ifndef HDMI_DEVICE_SUPPORTED
    {DVIHDMI_SUBSCRIBE_EVENTS, "DVIHDMI_SUBSCRIBE_EVENTS"},
    {DVIHDMI_GET_EVENTS, "DVIHDMI_GET_EVENTS"},
    {DVIHDMI_GET_CAPS, "DVIHDMI_GET_CAPS"},
    {DVIHDMI_GET_CONNECTION_IDS, "DVIHDMI_GET_CONNECTION_IDS"},
    {DVIHDMI_ATTACH_SOURCE, "DVIHDMI_ATTACH_SOURCE"},
    {DVIHDMI_IS_DISPLAY_ATTACHED, "DVIHDMI_IS_DISPLAY_ATTACHED"},
    {DVIHDMI_GET_EEDID_BLOCK, "DVIHDMI_GET_EEDID_BLOCK"},
    {DVIHDMI_CONFIGURE, "DVIHDMI_CONFIGURE"},
    {DVIHDMI_SET_AUDIO_MODE, "DVIHDMI_SET_AUDIO_MODE"},
    {DVIHDMI_START_AV, "DVIHDMI_START_AV"},
    {DVIHDMI_STOP_AV, "DVIHDMI_STOP_AV"},
    {DVIHDMI_HDCP_CONTROL, "DVIHDMI_HDCP_CONTROL"},
    {DVIHDMI_SEND_SRM_LIST, "DVIHDMI_SEND_SRM_LIST"},
#else
    {HDMI_SUBSCRIBE_EVENTS, "HDMI_SUBSCRIBE_EVENTS"},
    {HDMI_GET_EVENTS, "HDMI_GET_EVENTS"},
    {HDMI_GET_CONNECTION_IDS, "HDMI_GET_CONNECTION_IDS"},
    {HDMI_ATTACH_SOURCE, "HDMI_ATTACH_SOURCE"},
    {HDMI_GET_CONNECTION_STATUS,"HDMI_GET_CONNECTION_STATUS"},
    {HDMI_GET_EEDID_BLOCK, "HDMI_GET_EEDID_BLOCK"},
    {HDMI_START, "HDMI_START"},
    {HDMI_STOP, "HDMI_STOP"},
    {HDMI_HDCP_SEND_SRM_LIST, "HDMI_HDCP_SEND_SRM_LIST"},
    {HDMI_GET_CAPS_EX_VERSIONS,"HDMI_GET_CAPS_EX_VERSIONS"},
    {HDMI_GET_CAPS_EX,"HDMI_GET_CAPS_EX"},
    {HDMI_SET_VIDEO_CODE,"HDMI_SET_VIDEO_CODE"},
    {HDMI_SET_PIXEL_FORMAT,"HDMI_SET_PIXEL_FORMAT"},
    {HDMI_SET_ASPECT_RATIO,"HDMI_SET_ASPECT_RATIO"},
    {HDMI_SET_COLORIMETRY,"HDMI_SET_COLORIMETRY"},
    {HDMI_HDCP_GET_BCAPS,"HDMI_HDCP_GET_BCAPS"},
    {HDMI_HDCP_GET_BSTATUS,"HDMI_HDCP_GET_BSTATUS"},
    {HDMI_SET_AVMUTE,"HDMI_SET_AVMUTE"},
    {HDMI_CLEAR_AVMUTE,"HDMI_CLEAR_AVMUTE"},
    {HDMI_HDCP_START_AUTHENTICATION,"HDMI_HDCP_START_AUTHENTICATION"},
    {HDMI_HDCP_STOP_AUTHENTICATION,"HDMI_HDCP_STOP_AUTHENTICATION"},
    {HDMI_HDCP_ENCRYPTION_CONTROL,"HDMI_HDCP_ENCRYPTION_CONTROL"},
    {HDMI_HDCP_GET_STATUS,"HDMI_HDCP_GET_STATUS"},
#endif
    {FP_INDICATOR_GET_COUNT, "FP_INDICATOR_GET_COUNT"},
    {FP_INDICATOR_GET_CAPS, "FP_INDICATOR_GET_CAPS"},
    {FP_INDICATOR_CONTROL, "FP_INDICATOR_CONTROL"},
    {FP_SEGMENTED_DISPLAY_GET_CAPS, "FP_SEGMENTED_DISPLAY_GET_CAPS"},
    {FP_SEGMENTED_DISPLAY_CONTROL, "FP_SEGMENTED_DISPLAY_CONTROL"},
    {FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL, "FP_SEGMENTED_DISPLAY_LUMINOSITY_CONTROL"},
    {GPDMA_CHANNEL_SUBSCRIBE_EVENTS, "GPDMA_CHANNEL_SUBSCRIBE_EVENTS"},
    {GPDMA_CHANNEL_GET_EVENTS, "GPDMA_CHANNEL_GET_EVENTS"},
    {GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME, "GPDMA_CHANNEL_GET_SOURCE_CONNECTION_NAME"},
    {GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME, "GPDMA_CHANNEL_GET_SINK_CONNECTION_NAME"},
    {GPDMA_CHANNEL_GET_CAPS, "GPDMA_CHANNEL_GET_CAPS"},
    {GPDMA_CHANNEL_CONFIGURE, "GPDMA_CHANNEL_CONFIGURE"},
    {GPDMA_CHANNEL_LIST_ADD_BLOCK, "GPDMA_CHANNEL_LIST_ADD_BLOCK"},
    {GPDMA_CHANNEL_LIST_RESET, "GPDMA_CHANNEL_LIST_RESET"},
    {GPDMA_CHANNEL_LIST_START, "GPDMA_CHANNEL_LIST_START"},
/* AJB DSS ONLY    {GPDMA_CHANNEL_LIST_START_PARTIAL, "GPDMA_CHANNEL_LIST_START_PARTIAL"}, */
    {HDDAC_GET_CAPS, "HDDAC_GET_CAPS"},
    {HDDAC_CONFIGURE, "HDDAC_CONFIGURE"},
    {IEEE1394_GET_CAPS, "IEEE1394_GET_CAPS"},
    {IEEE1394_START, "IEEE1394_START"},
    {IEEE1394_STOP, "IEEE1394_STOP"},
    {IEEE1394_CONTROL_DTCP, "IEEE1394_CONTROL_DTCP"},
    {IEEE1394_INSERT_PACKET_DATA, "IEEE1394_INSERT_PACKET_DATA"},
    {IFRAME_DECODER_SUBSCRIBE_EVENTS, "IFRAME_DECODER_SUBSCRIBE_EVENTS"},
    {IFRAME_DECODER_GET_EVENTS, "IFRAME_DECODER_GET_EVENTS"},
    {IFRAME_DECODER_GET_CAPS, "IFRAME_DECODER_GET_CAPS"},
    {IFRAME_DECODER_CONFIGURE, "IFRAME_DECODER_CONFIGURE"},
    {IFRAME_DECODER_START, "IFRAME_DECODER_START"},
    {IFRAME_DECODER_ABORT, "IFRAME_DECODER_ABORT"},
    {IR_BLASTER_GET_CAPS, "IR_BLASTER_GET_CAPS"},
    {IR_BLASTER_CONFIGURE, "IR_BLASTER_CONFIGURE"},
    {IR_BLASTER_SEND, "IR_BLASTER_SEND"},
    {LNB_GET_CAPS, "LNB_GET_CAPS"},
    {LNB_POWER_CONTROL, "LNB_POWER_CONTROL"},
    {LNB_CONFIGURE, "LNB_CONFIGURE"},
    {LNB_SET_SAT_POSITION, "LNB_SET_SAT_POSITION"},
    {MPEG_ENCODER_GET_CONNECTION_NAME, "MPEG_ENCODER_GET_CONNECTION_NAME"},
    {MPEG_ENCODER_GET_CAPS, "MPEG_ENCODER_GET_CAPS"},
    {MPEG_ENCODER_ATTACH_SOURCE, "MPEG_ENCODER_ATTACH_SOURCE"},
    {MPEG_ENCODER_START, "MPEG_ENCODER_START"},
    {MPEG_ENCODER_STOP, "MPEG_ENCODER_STOP"},
    {MPEG_ENCODER_INSERT_PACKETS, "MPEG_ENCODER_INSERT_PACKETS"},
/*    {NETWORK_TUNNEL_GET_INTERFACE, "NETWORK_TUNNEL_GET_INTERFACE"},*/
    {DEMUX_RASP_CONTROL_GET_CAPS, "DEMUX_RASP_CONTROL_GET_CAPS"},
    {DEMUX_RASP_CONTROL_SET_MODE, "DEMUX_RASP_CONTROL_SET_MODE"},
    {DEMUX_RASP_SUBSCRIBE_EVENTS, "DEMUX_RASP_SUBSCRIBE_EVENTS"},
    {DEMUX_RASP_GET_EVENTS, "DEMUX_RASP_GET_EVENTS"},
    {DEMUX_RASP_GET_CONNECTION_IDS, "DEMUX_RASP_GET_CONNECTION_IDS"},
    {DEMUX_RASP_START, "DEMUX_RASP_START"},
    {DEMUX_RASP_STOP, "DEMUX_RASP_STOP"},
    {DEMUX_RASP_GET_CAPS, "DEMUX_RASP_GET_CAPS"},
    {DEMUX_RASP_ATTACH_REMUX, "DEMUX_RASP_ATTACH_REMUX"},
    {DEMUX_RASP_CONFIGURE, "DEMUX_RASP_CONFIGURE"},
    {DEMUX_RASP_SET_TP_MASK, "DEMUX_RASP_SET_TP_MASK"},
    {DEMUX_RASP_GET_TIMER_AND_TP_NUMBER, "DEMUX_RASP_GET_TIMER_AND_TP_NUMBER"},
    {DEMUX_RASP_GET_TP, "DEMUX_RASP_GET_TP"},
    {DEMUX_RASP_REPLACE_TP, "DEMUX_RASP_REPLACE_TP"},
    {DEMUX_RASP_READ, "DEMUX_RASP_READ"},
    {DEMUX_RASP_INDEXER_GET_CAPS, "DEMUX_RASP_INDEXER_GET_CAPS"},
    {DEMUX_RASP_INDEXER_READ, "DEMUX_RASP_INDEXER_READ"},
    {RELAYS_GET_CAPS, "RELAYS_GET_CAPS"},
    {RELAYS_CONTROL, "RELAYS_CONTROL"},
    {REMOD_GET_CAPS, "REMOD_GET_CAPS"},
    {REMOD_CONFIGURE, "REMOD_CONFIGURE"},
    {RESET_CONTROL_RESET, "RESET_CONTROL_RESET"},
    {RESET_CONTROL_GET_CAPS, "RESET_CONTROL_GET_CAPS"},
    {RESET_CONTROL_WATCHDOG_TIMER_START, "RESET_CONTROL_WATCHDOG_TIMER_START"},
    {RESET_CONTROL_WATCHDOG_TIMER_KICK, "RESET_CONTROL_WATCHDOG_TIMER_KICK"},
    {RTC_SET_CLOCK, "RTC_SET_CLOCK"},
    {RTC_GET_CLOCK, "RTC_GET_CLOCK"},
    {SCART_SUBSCRIBE_EVENTS, "SCART_SUBSCRIBE_EVENTS"},
    {SCART_GET_EVENTS, "SCART_GET_EVENTS"},
    {SCART_GET_CAPS, "SCART_GET_CAPS"},
    {SCART_CONFIGURE, "SCART_CONFIGURE"},
    {SCART_SET_SLOW_SWITCHING, "SCART_SET_SLOW_SWITCHING"},
    {SCREADER_SUBSCRIBE_EVENTS, "SCREADER_SUBSCRIBE_EVENTS"},
    {SCREADER_GET_EVENTS, "SCREADER_GET_EVENTS"},
    {SCREADER_GET_CAPS, "SCREADER_GET_CAPS"},
    {SCREADER_CONFIGURE, "SCREADER_CONFIGURE"},
    {SCREADER_CHECK_CARD_PRESENCE, "SCREADER_CHECK_CARD_PRESENCE"},
    {SCREADER_RESET, "SCREADER_RESET"},
    {SCREADER_POWER_OFF, "SCREADER_POWER_OFF"},
    {SCREADER_PPS, "SCREADER_PPS"},
    {SCREADER_TRANSFER, "SCREADER_TRANSFER"},
    {SECONDARY_SCRAMBLING_GET_ENCRYPT_CONNECTION_NAME, "SECONDARY_SCRAMBLING_GET_ENCRYPT_CONNECTION_NAME"},
    {SECONDARY_SCRAMBLING_GET_DECRYPT_CONNECTION_NAME, "SECONDARY_SCRAMBLING_GET_DECRYPT_CONNECTION_NAME"},
    {SECONDARY_SCRAMBLING_GET_CAPS, "SECONDARY_SCRAMBLING_GET_CAPS"},
    {SECONDARY_SCRAMBLING_CONFIGURE, "SECONDARY_SCRAMBLING_CONFIGURE"},
    {SECONDARY_SCRAMBLING_GET_LEGACY_CONFIGURATION, "SECONDARY_SCRAMBLING_GET_LEGACY_CONFIGURATION"},
    {SECONDARY_SCRAMBLING_ATTACH, "SECONDARY_SCRAMBLING_ATTACH"},
    {SECONDARY_SCRAMBLING_DETACH, "SECONDARY_SCRAMBLING_DETACH"},
    {SECONDARY_SCRAMBLING_SET_KEY, "SECONDARY_SCRAMBLING_SET_KEY"},
    {SECONDARY_SCRAMBLING_CHECK_ALGORITHM_PARAMS, "SECONDARY_SCRAMBLING_CHECK_ALGORITHM_PARAMS"},
    {SECONDARY_SCRAMBLING_CONTROL_GET_CAPS, "SECONDARY_SCRAMBLING_CONTROL_GET_CAPS"},
    {SECONDARY_SCRAMBLING_CONTROL_SET_BASE_KEY, "SECONDARY_SCRAMBLING_CONTROL_SET_BASE_KEY"},
    {SERIAL_GET_CAPS, "SERIAL_GET_CAPS"},
    {SERIAL_CONFIGURE, "SERIAL_CONFIGURE"},
    {SERIAL_GET_LINES, "SERIAL_GET_LINES"},
    {SERIAL_SET_LINES, "SERIAL_SET_LINES"},
    {SPDIF_FORMATTER_GET_CAPS, "SPDIF_FORMATTER_GET_CAPS"},
    {SPDIF_FORMATTER_GET_CONNECTION_IDS, "SPDIF_FORMATTER_GET_CONNECTION_IDS"},
    {SPDIF_FORMATTER_ATTACH, "SPDIF_FORMATTER_ATTACH"},
    {SPDIF_FORMATTER_SET_AUDIO_MODE, "SPDIF_FORMATTER_SET_AUDIO_MODE"},
    {SPDIF_FORMATTER_MUTE_CONTROL, "SPDIF_FORMATTER_MUTE_CONTROL"},
    {SURFACE_GET_CAPS, "SURFACE_GET_CAPS"},
    {SURFACE_ATTACH_DECODER, "SURFACE_ATTACH_DECODER"},
    {SURFACE_CONFIGURE, "SURFACE_CONFIGURE"},
    {SURFACE_GET_SCANLINE_INFO, "SURFACE_GET_SCANLINE_INFO"},
    {SURFACE_SET_CLUT, "SURFACE_SET_CLUT"},
    {SURFACE_SET_GLOBAL_ALPHA, "SURFACE_SET_GLOBAL_ALPHA"},
    {SURFACE_GET_WINDOW_ALIGNMENT, "SURFACE_GET_WINDOW_ALIGNMENT"},
    {SURFACE_GET_WINDOW_SCALING_CAPS, "SURFACE_GET_WINDOW_SCALING_CAPS"},
    {SURFACE_SET_WINDOWS, "SURFACE_SET_WINDOWS"},
    {SURFACE_VIDEO_BLANKING_CONTROL, "SURFACE_VIDEO_BLANKING_CONTROL"},
    {SURFACE_SET_DISPLAY_FORMAT, "SURFACE_SET_DISPLAY_FORMAT"},
    {TEMPERATURE_SENSORS_SUBSCRIBE_EVENTS, "TEMPERATURE_SENSORS_SUBSCRIBE_EVENTS"},
    {TEMPERATURE_SENSORS_GET_EVENTS, "TEMPERATURE_SENSORS_GET_EVENTS"},
    {TEMPERATURE_SENSORS_GET_CAPS, "TEMPERATURE_SENSORS_GET_CAPS"},
    {TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE, "TEMPERATURE_SENSORS_GET_TEMPERATURE_RANGE"},
    {TEMPERATURE_SENSORS_GET_TEMPERATURE, "TEMPERATURE_SENSORS_GET_TEMPERATURE"},
    {TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM, "TEMPERATURE_SENSORS_SET_TEMPERATURE_ALARM"},
    {TUNER_SUBSCRIBE_EVENTS, "TUNER_SUBSCRIBE_EVENTS"},
    {TUNER_GET_EVENTS, "TUNER_GET_EVENTS"},
    {TUNER_GET_CONNECTION_IDS, "TUNER_GET_CONNECTION_IDS"},
    {TUNER_GET_MODES, "TUNER_GET_MODES"},
    {TUNER_GET_CAPS, "TUNER_GET_CAPS"},
    {TUNER_ATTACH_LNB, "TUNER_ATTACH_LNB"},
    {TUNER_TUNE, "TUNER_TUNE"},
    {TUNER_GET_STATUS, "TUNER_GET_STATUS"},
    {USER_INPUT_GET_CAPS, "USER_INPUT_GET_CAPS"},
    {USER_INPUT_CONFIGURE, "USER_INPUT_CONFIGURE"},
/*     {DEMUX_CONTROL_VIDEOGUARD_GET_CAPS, "DEMUX_CONTROL_VIDEOGUARD_GET_CAPS"},                 */
/*     {DEMUX_DESCRAMBLER_VIDEOGUARD_SET_CA_VALUE, "DEMUX_DESCRAMBLER_VIDEOGUARD_SET_CA_VALUE"}, */
    {DEMUX_ECM_CORRUPTOR_CONFIGURE, "DEMUX_ECM_CORRUPTOR_CONFIGURE"},
    {DEMUX_ECM_CORRUPTOR_CONTROL, "DEMUX_ECM_CORRUPTOR_CONTROL"},
    {DEMUX_ECM_CORRUPTOR_ATTACH_REMUX, "DEMUX_ECM_CORRUPTOR_ATTACH_REMUX"},
    {DEMUX_ICAMECMFILTER_SET_TPID, "DEMUX_ICAMECMFILTER_SET_TPID"},
    {DEMUX_ICAMECMFILTER_GET_ECM, "DEMUX_ICAMECMFILTER_GET_ECM"},
    {DEMUX_ICAMEMMFILTER_SET_FILTER, "DEMUX_ICAMEMMFILTER_SET_FILTER"},
/* AJB DSS ONLY    {DEMUX_ICAM_SET_CA_VALUE, "DEMUX_ICAM_SET_CA_VALUE"},
    {DEMUX_ICAM_GET_CAPS, "DEMUX_ICAM_GET_CAPS"}, */
    {SCREADER_VIDEOGUARD_SET_VCC_LEVEL, "SCREADER_VIDEOGUARD_SET_VCC_LEVEL"},
    {SCREADER_VIDEOGUARD_SET_CARD_ID, "SCREADER_VIDEOGUARD_SET_CARD_ID"},
    {SCREADER_VIDEOGUARD_SET_IRD_ID, "SCREADER_VIDEOGUARD_SET_IRD_ID"},
    {SCREADER_VIDEOGUARD_SET_UART_COMMAND, "SCREADER_VIDEOGUARD_SET_UART_COMMAND"},
    {SCREADER_VIDEOGUARD_GET_UART_HARDWARE_INFO, "SCREADER_VIDEOGUARD_GET_UART_HARDWARE_INFO"},
    {SCREADER_VIDEOGUARD_GET_UART_PARAMS, "SCREADER_VIDEOGUARD_GET_UART_PARAMS"},
    {SCREADER_VIDEOGUARD_SET_UART_PARAMS, "SCREADER_VIDEOGUARD_SET_UART_PARAMS"},
    {SCREADER_VIDEOGUARD_GET_NEXT_EVENT, "SCREADER_VIDEOGUARD_GET_NEXT_EVENT"},
    {VIDEO_DECODER_SUBSCRIBE_EVENTS, "VIDEO_DECODER_SUBSCRIBE_EVENTS"},
    {VIDEO_DECODER_GET_EVENTS, "VIDEO_DECODER_GET_EVENTS"},
    {VIDEO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS, "VIDEO_DECODER_GET_CLOCK_SYNC_CONNECTION_IDS"},
    {VIDEO_DECODER_GET_CAPS, "VIDEO_DECODER_GET_CAPS"},
    {VIDEO_DECODER_ATTACH_CLOCK_SYNC, "VIDEO_DECODER_ATTACH_CLOCK_SYNC"},
    {VIDEO_DECODER_CONFIGURE, "VIDEO_DECODER_CONFIGURE"},
    {VIDEO_DECODER_SET_DECODING_MODE, "VIDEO_DECODER_SET_DECODING_MODE"},
    {VIDEO_DECODER_SET_DISPLAY_SPEED, "VIDEO_DECODER_SET_DISPLAY_SPEED"},
    {VIDEO_DECODER_STEP, "VIDEO_DECODER_STEP"},
    {VIDEO_DECODER_START, "VIDEO_DECODER_START"},
    {VIDEO_DECODER_STOP, "VIDEO_DECODER_STOP"},
    {VIDEO_DECODER_FLUSH_RATE_BUFFER, "VIDEO_DECODER_FLUSH_RATE_BUFFER"},
    {VIDEO_DECODER_GET_RATE_BUFFER_STATE, "VIDEO_DECODER_GET_RATE_BUFFER_STATE"},
    {VIDEO_DECODER_SET_LOW_THRESHOLD, "VIDEO_DECODER_SET_LOW_THRESHOLD"},
    {VIDEO_DECODER_GET_TIMECODE, "VIDEO_DECODER_GET_TIMECODE"},
    {VIDEO_DECODER_GET_VIDEO_PARAMS, "VIDEO_DECODER_GET_VIDEO_PARAMS"},
    {VIDEO_DECODER_GET_CC_DATA, "VIDEO_DECODER_GET_CC_DATA"},
    {VIDEO_DECODER_INJECTION_DISCONTINUITY, "VIDEO_DECODER_INJECTION_DISCONTINUITY"},
    {0,                                                ""}};

#ifdef XTV_HARMONISER_INTEGRATION
	void XTV_Harm_trace(const char *format,...);
#endif
	int DEBUG_open(const char *path, int oflag,...);
	int DEBUG_close(int fildes);
	int DEBUG_ioctl(int fildes, int request, ...);
	int DEBUG_poll(struct pollfd pollfds[], nfds_t num_fd, int to);
	int DEBUG_iCDIP_open(const char *path, int oflag,...);
	int DEBUG_iCDIP_close(int fildes);
	int DEBUG_iCDIP_ioctl_immediate(int fildes, int request, ...);
	int DEBUG_iCDIP_ioctl_wait(int fildes, int request, ...);
	void *DEBUG_malloc(size_t size);
	void DEBUG_free(void *p);
	void *DEBUG_calloc(size_t nobj, size_t size);
	void *DEBUG_realloc(void *p, size_t size);

#ifdef XTV_HARMONISER_INTEGRATION

/* This function is called by the xTV Harmoniser to 
   output debug prints. Generally implemented within drivers, now 
   within Shim, since Shim is the HDI implementor in this case. */

void XTV_Harm_trace(const char *format,...)
{
    char error_buffer[300];
    va_list argptr;

       /* Error message */
    va_start(argptr, format);
    vsprintf(error_buffer, format, argptr);
    va_end(argptr);
         
    printf("%s \n", error_buffer);

}
#endif

/* these need to be inlined to make __FILE__ and __LINE__ work properly */
int DEBUG_open(const char *path, int oflag,...)
{
    int fildes = 0;

    fildes = open(path, oflag);
    if(fildes == -1)
    {
        printf("OPEN error %s fd 0x%x errno=%u\n",
            path, fildes, errno);
    }
    else
    {
        printf("OPEN %s fd 0x%x\n",
            path, fildes);
    }

    return (fildes);
}

int DEBUG_close(int fildes)
{
    int result;

    result = close(fildes);
    if(result == -1)
    {
        printf("CLOSE error fd 0x%x ret %d errno=%u\n",
            fildes, result, errno);
    }
    else
    {
        printf("CLOSE fd 0x%x ret %d\n",
            fildes, result);
    }

    return result;
}

int DEBUG_ioctl(int fildes, int request, ...)
{
    char req_str[MAX_IOCTL_STRING_LEN];
    int result;
    int i = 0;
    bool found_match = false;
    va_list ap;

    va_start(ap, request);
    result = ioctl(fildes, request, va_arg(ap, void*));
    va_end(ap);

    while (name_array[i].ioctl_value != 0)
    {
        if (name_array[i].ioctl_value == request)
        {
            strcpy(req_str, name_array[i].ioctl_name);
            found_match = true;
            break;
        }
        i++;
    }

    if (found_match == false)
    {
        strcpy(req_str, "UNKNOWN IOCTL");
    }

    if(result == -1)
    {
        printf("IOCTL error %s fd 0x%x ret %d errno=%u\n",
            req_str, fildes, result, errno);
    }
    else
    {
        printf("IOCTL %s fd 0x%x ret %d\n",
            req_str, fildes, result);
    }

    return result;
}


int DEBUG_poll(struct pollfd pollfds[], nfds_t num_fd, int to)
{
    int result;

    printf("POLL called for num fds %d timeout %d ",
        (int)num_fd, to);

    result = poll(pollfds, num_fd, to);
    if(result == -1)
    {
        printf("POLL error returns %d errno=%u\n",
            result, errno);
    }
    else
    {
        printf("POLL returns %d\n",
            result);
    }

    return result;
}

int DEBUG_iCDIP_open(const char *path, int oflag,...)
{
    int fildes = 0;

    fildes = iCDIP_open(path, oflag);
    if(fildes == -1)
    {
        printf("iCDIP_OPEN error %s fd 0x%x errno=%u\n",
            path, fildes, errno);
    }
    else
    {
        printf("iCDIP_OPEN %s fd 0x%x\n",
            path, fildes);
    }

    return (fildes);
}

int DEBUG_iCDIP_close(int fildes)
{
    int result;

    result = iCDIP_close(fildes);
    if(result == -1)
    {
        printf("iCDIP_CLOSE error fd 0x%x ret %d errno=%u\n",
            fildes, result, errno);
    }
    else
    {
        printf("iCDIP_CLOSE fd 0x%x ret %d\n",
            fildes, result);
    }

    return result;
}

int DEBUG_iCDIP_ioctl_immediate(int fildes, int request, ...)
{
    char req_str[MAX_IOCTL_STRING_LEN];
    int result;
    int i = 0;
    bool found_match = false;
    va_list ap;

    va_start(ap, request);
    result = iCDIP_ioctl_immediate(fildes, request, va_arg(ap, void*));
    va_end(ap);

    while (name_array[i].ioctl_value != 0)
    {
        if (name_array[i].ioctl_value == request)
        {
            strcpy(req_str, name_array[i].ioctl_name);
            found_match = true;
            break;
        }
        i++;
    }

    if (found_match == false)
    {
        strcpy(req_str, "UNKNOWN iCDIP_IOCTL_immediate");
    }

    if(result == -1)
    {
        printf("iCDIP_IOCTL_immediate error %s fd 0x%x ret %d errno=%u\n",
            req_str, fildes, result, errno);
    }
    else
    {
        printf("iCDIP_IOCTL_immediate %s fd 0x%x ret %d\n",
            req_str, fildes, result);
    }

    return result;
}

int DEBUG_iCDIP_ioctl_wait(int fildes, int request, ...)
{
    char req_str[MAX_IOCTL_STRING_LEN];
    int result;
    int i = 0;
    bool found_match = false;
    va_list ap;

    va_start(ap, request);
    result = iCDIP_ioctl_wait(fildes, request, va_arg(ap, void*));
    va_end(ap);

    while (name_array[i].ioctl_value != 0)
    {
        if (name_array[i].ioctl_value == request)
        {
            strcpy(req_str, name_array[i].ioctl_name);
            found_match = true;
            break;
        }
        i++;
    }

    if (found_match == false)
    {
        strcpy(req_str, "UNKNOWN iCDIP_IOCTL_wait");
    }

    if(result == -1)
    {
        printf("iCDIP_IOCTL_wait error %s fd 0x%x ret %d errno=%u\n",
            req_str, fildes, result, errno);
    }
    else
    {
        printf("iCDIP_IOCTL_wait %s fd 0x%x ret %d\n",
            req_str, fildes, result);
    }

    return result;
}

void *DEBUG_malloc(size_t size)
{
    void *pReturn;

    printf("MALLOC called for size %d ",
        size);

    pReturn = malloc(size);
    if(pReturn == NULL)
    {
        printf("MALLOC error returns NULL\n");
    }
    else
    {
        printf("MALLOC returns %p\n", pReturn);
    }

    return pReturn;
}

void DEBUG_free(void *p)
{
    printf("FREE called for p %p \n", p);

    free(p);
}

void *DEBUG_calloc(size_t nobj, size_t size)
{
    void *pReturn;

    printf("CALLOC called for nobj %d, size %d ", nobj, size);

    pReturn = calloc(nobj, size);
    if(pReturn == NULL)
    {
        printf("CALLOC error returns NULL\n");
    }
    else
    {
        printf("CALLOC returns %p\n", pReturn);
    }

    return pReturn;
}

void *DEBUG_realloc(void *p, size_t size)
{
    void *pReturn;

    printf("REALLOC called for p %p, size %d ", p, size);

    pReturn = realloc(p, size);
    if(pReturn == NULL)
    {
        printf("REALLOC error returns NULL\n");
    }
    else
    {
        printf("REALLOC returns %p\n", pReturn);
    }

    return pReturn;
}

