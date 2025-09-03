/********
*********************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  

  =======================================
\*****************************************************************************/

static int num_of_devices = 49;
static int num_of_rec_devices = 9;
static int num_of_play_devices = 18;
static int num_of_live_devices = 19;

static char DeviceString[200][200] = {\
"/dev/nds/lnb0",
"/dev/nds/lnb1",
"/dev/nds/tuner0",
"/dev/nds/tuner1",
"/dev/nds/demux0",
"/dev/nds/demux0/control",
"/dev/nds/demux0/tschannel0",
"/dev/nds/demux0/tschannel1",
"/dev/nds/demux0/tpidfilter0",
"/dev/nds/demux0/tpidfilter1",
"/dev/nds/demux0/tpidfilter2",
"/dev/nds/demux0/tpidfilter3",
"/dev/nds/demux0/descrambler",
"/dev/nds/demux0/elementaryfilter",
"/dev/nds/demux0/elementaryfilter",
"/dev/nds/demux0/elementaryfilter",
"/dev/nds/demux0/clockfilter0",
"/dev/nds/demux0/remux0",
"/dev/nds/demux0/remux1",
"/dev/nds/demux0/rasp0",
"/dev/nds/demux0/rasp1",
"/dev/nds/demux0/output0",
"/dev/nds/demux0/output1",
"/dev/nds/demux0/input0",	
"/dev/nds/demux0/chunkinput0",
"/dev/nds/demux0/ecmcorruptor0",
"/dev/nds/demux0/icamemm",
"/dev/nds/demux0/cwpfilter",
"/dev/nds/demux0/a3ecmfilter",
"/dev/nds/demux0/dma0",
"/dev/nds/avchip",
"/dev/nds/screader0",
"/dev/nds/secondaryscrambling0/control",
"/dev/nds/secondaryscrambling0/channel0",
"/dev/nds/videodecoder0",
"/dev/nds/audiodecoder0",
"/dev/nds/clocksync0",
"/dev/nds/surface1",
"/dev/nds/viewport1",
"/dev/nds/blender0",
"/dev/nds/audiomixer0",
"/dev/nds/audiopostprocessor0",
"/dev/nds/avoutput0/denc0",
"/dev/nds/avoutput0/hddac0",
"/dev/nds/avoutput0/audiooutput0",
"/dev/nds/avoutput0/avmixer0",
"/dev/nds/avoutput0/scart0",
"/dev/nds/avoutput0/remod0",
"/dev/nds/avoutput0/stereoaudiocinch0",
"/dev/nds/avoutput0/multichannelaudioinch0",
"/dev/nds/avoutput0/cvbscinch0",
"/dev/nds/avoutput0/yuvcinch0",
"/dev/nds/avoutput0/rgbcinch0",
"/dev/nds/avoutput0/ushiden0",
"/dev/nds/digitaloutput0/spdifformatter0",
"/dev/nds/digitaloutput0/hdmi0",
"/dev/nds/digitaloutput0/IEEE13940",
/*"/dev/nds/demux0/icam0/icamemmfilter",
"/dev/nds/demux0/icam0/icamecmfilter",
"/dev/nds/demux0/icam0/descrambler",
"/dev/nds/demux0/icam0/screader"*/
};

static char *RecordString1[] = {\
"/dev/nds/lnb0",
"/dev/nds/tuner0",
"/dev/nds/demux0/control",
"/dev/nds/demux0/tschannel0",
"/dev/nds/demux0/tpidfilter0",
"/dev/nds/demux0/tpidfilter1",
"/dev/nds/demux0/remux0",
"/dev/nds/demux0/output0",
"/dev/nds/demux0/rasp0"
};

static char *RecordString2[] = {\
"/dev/nds/lnb1",
"/dev/nds/tuner1",
"/dev/nds/demux0/control",
"/dev/nds/demux0/tschannel1",
"/dev/nds/demux0/tpidfilter2",
"/dev/nds/demux0/tpidfilter3",
"/dev/nds/demux0/remux1",
"/dev/nds/demux0/output1",
"/dev/nds/demux0/rasp1"
};

static char *PlaybackString[] = {\
"/dev/nds/demux0/control",
"/dev/nds/demux0/tschannel0",
"/dev/nds/demux0/tpidfilter0",
"/dev/nds/demux0/tpidfilter1",
"/dev/nds/demux0/elementaryfilter",
"/dev/nds/demux0/elementaryfilter",
"/dev/nds/videodecoder0",
"/dev/nds/audiodecoder0",
"/dev/nds/clocksync0",
"/dev/nds/surface1",
"/dev/nds/viewport1",
"/dev/nds/blender0",
"/dev/nds/avoutput0/denc0",
"/dev/nds/avoutput0/audiooutput0",
"/dev/nds/avoutput0/avmixer0",
"/dev/nds/digitaloutput0/hdmi0",
"/dev/nds/avoutput0/hddac0",
"/dev/nds/demux0/chunkinput0"
};

static char *LiveString[] = {\
"/dev/nds/lnb0",
"/dev/nds/tuner0",
"/dev/nds/demux0/control",
"/dev/nds/demux0/tschannel0",
"/dev/nds/demux0/tpidfilter0",
"/dev/nds/demux0/tpidfilter1",
"/dev/nds/demux0/elementaryfilter",
"/dev/nds/demux0/elementaryfilter",
//"/dev/nds/demux0/clockfilter0",
"/dev/nds/videodecoder0",
"/dev/nds/audiodecoder0",
"/dev/nds/clocksync0",
"/dev/nds/surface1",
"/dev/nds/viewport1",
"/dev/nds/blender0",
"/dev/nds/avoutput0/denc0",
"/dev/nds/avoutput0/audiooutput0",
"/dev/nds/avoutput0/avmixer0",
"/dev/nds/digitaloutput0/hdmi0",
"/dev/nds/avoutput0/hddac0"
};

