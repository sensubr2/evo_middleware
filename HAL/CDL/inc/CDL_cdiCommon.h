/******************************************************************************\

  Copyright (C) 2005: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  \Purpose:

  ==============================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\******************************************************************************/
#ifndef _NDS_CDL_CDICOMMON_H_
#define _NDS_CDL_CDICOMMON_H_

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */


/* project include files */


/******************************************************************************\
  \Definitions
\******************************************************************************/


#define CDL_DEVICE_ENTRY_NDS_CDI                 "/dev/nds/"
#define CDL_DEVICE_ENTRY_LNB                     "/dev/nds/lnb%d"
#define CDL_DEVICE_ENTRY_FE_TUNER                "/dev/nds/tuner%d"
#define CDL_DEVICE_ENTRY_DEMUX                   "/dev/nds/demux%d"
#define CDL_DEVICE_ENTRY_DEMUX_CONTROL           "/dev/nds/demux%d/control"
#define CDL_DEVICE_ENTRY_DEMUX_TS_CHANNEL        "/dev/nds/demux%d/tschannel%d"
#define CDL_DEVICE_ENTRY_DEMUX_TPID_FILTER       "/dev/nds/demux%d/tpidfilter%d"
#define CDL_DEVICE_ENTRY_DEMUX_DESCRAMBLER       "/dev/nds/demux%d/descrambler"
#define CDL_DEVICE_ENTRY_DEMUX_ELEMENTRY_FILTER  "/dev/nds/demux%d/elementaryfilter"
#define CDL_DEVICE_ENTRY_DEMUX_CLOCK_FILTER      "/dev/nds/demux%d/clockfilter%d"
#define CDL_DEVICE_ENTRY_DEMUX_REMUX             "/dev/nds/demux%d/remux%d"
#define CDL_DEVICE_ENTRY_DEMUX_RASP              "/dev/nds/demux%d/rasp%d"
#define CDL_DEVICE_ENTRY_DEMUX_OUTPUT            "/dev/nds/demux%d/output%d"
#define CDL_DEVICE_ENTRY_DEMUX_ECM_CORRUPTOR     "/dev/nds/demux%d/ecmcorruptor%d"
#define CDL_DEVICE_ENTRY_DEMUX_ICAMEMM           "/dev/nds/demux%d/icamemm"
#define CDL_DEVICE_ENTRY_DEMUX_CWP_FILTER        "/dev/nds/demux%d/cwpfilter"
#define CDL_DEVICE_ENTRY_DEMUX_A3_ECM_FILTER     "/dev/nds/demux%d/a3ecmfilter"
#define CDL_DEVICE_ENTRY_DEMUX_DMA               "/dev/nds/demux%d/dma%d"
#define CDL_DEVICE_ENTRY_DEMUX_AV_CHIP           "/dev/nds/avchip"
#define CDL_DEVICE_ENTRY_DEMUX_SC_READER         "/dev/nds/screader%d"
#define CDL_DEVICE_ENTRY_SECONDARY_SCRAMBLING_CONTROL "/dev/nds/secondaryscrambling%d/control"
#define CDL_DEVICE_ENTRY_SECONDARY_SCRAMBLING_CHANNEL "/dev/nds/secondaryscrambling%d/channel%d"
#define CDL_DEVICE_ENTRY_VIDEO_DECODER           "/dev/nds/videodecoder%d"
#define CDL_DEVICE_ENTRY_AUDIO_DECODER           "/dev/nds/audiodecoder%d"
#define CDL_DEVICE_ENTRY_CLOCK_SYNC              "/dev/nds/clocksync%d"
#define CDL_DEVICE_ENTRY_SURFACE                 "/dev/nds/surface%d"
#define CDL_DEVICE_ENTRY_VIEWPORT				 "/dev/nds/viewport%d"
#define CDL_DEVICE_ENTRY_BLENDER                 "/dev/nds/blender%d"
#define CDL_DEVICE_ENTRY_AUDIO_MIXER             "/dev/nds/audiomixer%d"
#define CDL_DEVICE_ENTRY_AUDIO_POST_PROCESSOR    "/dev/nds/audiopostprocessor%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_DENC          "/dev/nds/avoutput%d/denc%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_HDDAC         "/dev/nds/avoutput%d/hddac%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_AUDIO_OUTPUT  "/dev/nds/avoutput%d/audiooutput%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_AV_MIXER      "/dev/nds/avoutput%d/avmixer%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_SCART         "/dev/nds/avoutput%d/scart%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_REMOD         "/dev/nds/avoutput%d/remod%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_STERIO_AUDIO_INCH "/dev/nds/avoutput%d/stereoaudiocinch%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_MULTI_CHANNEL_AUDIO_INCH "/dev/nds/avoutput%d/multichannelaudioinch%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_CVBS          "/dev/nds/avoutput%d/cvbscinch%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_YUV           "/dev/nds/avoutput%d/yuvcinch%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_RGB           "/dev/nds/avoutput%d/rgbcinch%d"
#define CDL_DEVICE_ENTRY_AV_OUTPUT_USHIDEN       "/dev/nds/avoutput%d/ushiden%d"
#define CDL_DEVICE_ENTRY_DIGITAL_OUTPUT_SPDIF    "/dev/nds/digitaloutput%d/spdifformatter%d"
#define CDL_DEVICE_ENTRY_DIGITAL_OUTPUT_HDMI     "/dev/nds/digitaloutput%d/hdmi%d"
#define CDL_DEVICE_ENTRY_DIGITAL_OUTPUT_IEEE1394 "/dev/nds/digitaloutput%d/IEEE1394%d"
#define CDL_DEVICE_ENTRY_DEMUX_INPUT			 "/dev/nds/demux%d/input%d"
#define CDL_DEVICE_ENTRY_DEMUX_CHUNK_INPUT		 "/dev/nds/demux%d/chunkinput%d"
/*
#define XTVLITE_CONFIG_PLATFORM_SPINTO 1

#ifdef XTVLITE_CONFIG_PLATFORM_SPINTO
	#define CDL_DEVICE_ENTRY_DEMUX_INPUT         "/dev/nds/demux%d/chunkinput%d"
#else
	#define CDL_DEVICE_ENTRY_DEMUX_INPUT         "/dev/nds/demux%d/input%d"	
#endif
*/

#endif  /* _NDS_CDL_CDICOMMON_H_ */





