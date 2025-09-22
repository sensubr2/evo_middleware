/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  Description:
  ~~~~~~~~~~~~
  This is a stub file for external functions needed by XTVLITE and implemented in DevMgr.C.
  This stub is to be used when compiling the FS target.

  Created by Peter Yastrebenetsky April 2005, ver G4

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <string.h>                     /* for memcpy and memset calls */
#include "xtvtypes.h"
#include "xt_t048.h"
#include "devmgr.h"
#include "xhdebug.h"
#include "xtvlite.h"

#define	_GROUP_ID_      XDEBUG_G_HARM
#define	_FILE_NAME_     "devmgrstubs.c"

XL_STATUS HARMONIZER_GetXConStreamConfig(XCONNECTION xconnection, XL_STREAM_CONFIG *xstreamConfig)
{
        /*return invalid values and error */
        xstreamConfig->coding = XL_ENCODING_LAST;
		xstreamConfig->audioType = XL_AUDIO_LAST;
        xstreamConfig->transport = XL_TRANSPORT_LAST;
        xstreamConfig->tuningConfig.FEC = XL_FEC_NONE;
        xstreamConfig->tuningConfig.frequency = 0L;
        xstreamConfig->tuningConfig.polarity = XL_POLARITY_NONE;
	xstreamConfig->tuningConfig.symbol_rate  = 0;
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PIPE,XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_GetXConStreamConfig(xconnection=%d,...) No such xconnection found!", xconnection);
        return XL_ERROR;
}

/*===========================================================================*/
XL_STATUS HARMONIZER_GetXConConfig(XCONNECTION xconnection, XL_XCON_DEVICE_CONFIG *xconDeviceConfig)
{
        /*return invalid values and error */
        xconDeviceConfig->demux = INVALID_VAL;                 /* demux number */
        xconDeviceConfig->prodType = XL_DEVICE_UNSPECIFIED;    /* producer device type */
        xconDeviceConfig->prodDevice = INVALID_VAL;            /* producer device number */
        xconDeviceConfig->consType = XL_DEVICE_UNSPECIFIED;    /* consumer device type */
        xconDeviceConfig->consDevice = INVALID_VAL;            /* consumer device number */
        XDEBUG_FLD_LOG_1_HARM(LOG, DBG_MOD_PIPE, XDEBUG_LEVEL_ERROR | XDEBUG_UART_MSG_FLAG, "HARMONIZER_GetXConConfig(xconnection=%d,...) No such xconnection found!", xconnection);
        return XL_ERROR;
}

