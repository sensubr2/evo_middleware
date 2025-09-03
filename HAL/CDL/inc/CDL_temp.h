/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  XtvLite level interface is an adaptation layer for NDS XTV system drivers testing.
  It provides a simple complication-free interface to the play/record drivers.
  and should be implemented by the platform manufacturer.

  Created by Avi Fruchter May 2005
  ===========================================================================
\*****************************************************************************/
typedef enum CDL_DEVICE_TYPE_TAG
{
    CDL_DEVICE_UNKNOWN, /* Used in DEVICE ownership response if requested device type is invalid */
    CDL_DEVICE_DEMUX,
    CDL_DEVICE_DEMUX_TS_CHANNEL,
    CDL_DEVICE_DEMUX_SECTION_FILTER,
    CDL_DEVICE_DEMUX_FRAME_FILTER,
    CDL_DEVICE_DEMUX_TPID_FILTER,
    CDL_DEVICE_DEMUX_PIP_FILTER,
    CDL_DEVICE_DEMUX_CWP_FILTER,
    CDL_DEVICE_DEMUX_A3_ECM_FILTER,
    CDL_DEVICE_DEMUX_DESCRAMBLER,
    CDL_DEVICE_DEMUX_INPUT,
    CDL_DEVICE_DEMUX_OUTPUT,
    CDL_DEVICE_DEMUX_REMUX,
    CDL_DEVICE_VIDEO_DECODER,
    CDL_DEVICE_AUDIO_DECODER,
    CDL_DEVICE_CLOCK_SYNC
    /* CDL_DEVICE_TBD_ETC */
}CDL_DEVICE_TYPE;

