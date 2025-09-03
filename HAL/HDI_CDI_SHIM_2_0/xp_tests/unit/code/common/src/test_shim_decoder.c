/************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name          :  hdi_cdi_shim_2_0
*  Task/Module Name      :  novaprova
*  File Name             :  test_shim_decoder.c
*  Author                :  vasundhara kamat
*  Originated            :  09/15/2016 16:00
*
*  Description           :  File which have all the tests for shim_decoder.c apis
*                        :
*
******************************************************************************/

#include <stdio.h>
#include <stdarg.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <stropts.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <poll.h>
#include <time.h>

/* CDI Headers */
#include <common.h>
#define PTS   VIDEO_PTS /* CQ-148249 */
#include <videodecoder.h>
#undef PTS
#include <audiodecoder.h>
#include <clocksync.h>
#include <iframedecoder.h>
#include <decoderstreamformat.h>
#include <demuxcommon.h>
#ifdef CDI_ISSUE_10_SUPPORT
#include <pcmplayer.h>
#endif

/* HDI Headers */
#include "ucos.h"
#include "swconfig.h"
#include "type.h"
#include "xtvtypes.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdistill.h"
#include "hdidemux.h"
#include "hdievent.h"
#include "hx_vcr.h"
#include "hdicore.h"

#include "drvinit.h"
#include "drvaudioout.h"
#include "drvvideoout.h"
#include "cdi_proxy.h"
//#include "h2c_av.h"
#include "ms.h"
#include "shim_ip.h"
#ifdef IP_FRONTEND_SUPPORTED
#include "ipfrontend.h"
#endif
#include "shim_mswrapper.h"
//#include "drvdemux.h"
#include "shim_debug.h"
#include "shim_decoder.h"
#include "hdishim_av.h"
#include "shim_videodecoder.h"
#include "shim_dmx_priv.h"
#include "shim_audiodecoder.h"
#include "shim_surface.h"
#include "shim_viewport.h"
#include "shim_blender.h"
#include "swconfig.h"
#include "shim_denc.h"
#include <viewport.h>

#ifdef SHIM_CONFIG_FEATURE_WATERMARKING
#include "shim_watermark.h"
extern WATERMARK_TARGET_DEVICE_TYPE gtargetDeviceType;
#endif /* SHIM_CONFIG_FEATURE_WATERMARKING */

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Mock includes */


extern SHIM_VIDEO_DECODER   gVideoDecoder[MAX_NO_VIDEO_DECODER];

static SetCapabiltyVersion(DEVICE_NO decoder, uint32_t version);

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Init required api's */

        /* Assiciate runtime mocks */


        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}


static int tear_down(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Unmock the function runtime */


        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}

static void test_HDISHIMGetDecoderDeviceCapability_CheckInvalidDecoder(void)
{
    HDI_STATUS status = OK;
    HDISHIM_DECODER_DEVICE_CAP caps;

    status = HDISHIMGetDecoderDeviceCapability (0xFF, &caps);

    NP_ASSERT_EQUAL(status, PARAMETER_ERROR);
}

static void test_HDISHIMGetDecoderDeviceCapability_CheckNullPointer(void)
{
    HDI_STATUS status = OK;
    DEVICE_NO decoder = 1;

    status = HDISHIMGetDecoderDeviceCapability (decoder, NULL);

    NP_ASSERT_EQUAL(status, PARAMETER_ERROR);
}

static void test_HDISHIMGetDecoderDeviceCapability_CheckEncodedFormatsUnavailable(void)
{
    HDI_STATUS status = OK;
    DEVICE_NO decoder = 1;
    HDISHIM_DECODER_DEVICE_CAP caps;

    status = HDISHIMGetDecoderDeviceCapability (decoder, &caps);

    NP_ASSERT_EQUAL(status, NOT_OK);
}


