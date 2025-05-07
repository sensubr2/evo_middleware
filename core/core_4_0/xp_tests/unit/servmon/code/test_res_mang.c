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
*  Project Name          :  core_4_0
*  Task/Module Name      :  novaprova
*  File Name             :  test_res_mang.c
*  Author                :  vasundhara kamat
*  Originated            :  09/15/2016 16:00
*
*  Description           :  File which have all the tests for res_mang.c apis
*                        :
*
******************************************************************************/

#include <string.h>        /* to use memcpy */
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

#ifdef ENABLE_USB_MEDIAPLAYBACK_SUPPORT
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <stropts.h>
#include <errno.h>
#endif /* ENABLE_USB_MEDIAPLAYBACK_SUPPORT */

    /* General includes */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "ucos.h"

    /* HDI includes */
#include "type.h"
#include "hditype.h"
#include "hdiscart.h"
#include "hdidemux.h"
#include "hdievent.h"
#include "hdiusb.h"
#include "hdiusrio.h"
#include "device.h"
#include "hdiipstr.h"
#include "hx_vcr.h"
#include "hdisectn.h"

#ifdef ENABLE_MR_DVR_CLIENT
#include "hdishim_pvr.h"
#endif

#ifdef CDI
#include "shimip.h"
#include "osw_iface.h"
#include "osw_ether.h"
#include "osw_pnp.h"
#include "hdishim_demux.h"
#include "hdishim_av.h"
#endif

    /* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apisienq.h"
#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
#include "apiplay.h"
#endif
#include "apixdbg.h"
#include "apidev.h"
#include "apievent.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"


    /* Intermodule includes*/
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#endif
#include "ipevent.h"
#include "tv_core.h"
#include "database.h"
#include "xt_t048.h"
#include "sienq.h"
#include "xconn.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "tv_core.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "dvb.h"
#include "pes.h"
#include "svmevent.h"
#include "svmip.h"
#include "pfm.h"
#include "coretask.h"
#include "coredbg.h"
#include "cmi_cmm.h"
#include "drv_adapt.h"
#include "svmhybrid.h"

#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
#include "play.h"
#endif

#if (defined(ENABLE_JUNGO_USB_SUPPORT))
#include "uw_osw_pnp.h"
#endif
#ifdef ENABLE_BLUETOOTH_SUPPORT
#include "btmanager.h"
#endif/*ENABLE_BLUETOOTH_SUPPORT*/

#if defined(ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI) || defined(ENABLE_WIFI_SUPPORT)
#include "osw_ether.h"
#endif /* ENABLE_USB_ETHERNET_SUPPORT_FOR_CDI || ENABLE_WIFI_SUPPORT */

#include "private_data.h"

    /* Intramodule includes*/
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "svmcmpnt.h"
#include "svmerrs.h"
#include "fro_prod.h"
#include "dec_cons.h"
#include "file_hdl.h"
#include "null_con.h"
#ifdef ENABLE_MEDIA_GATEWAY
#include "network_cons.h"
#endif

#include "svmdiags.h"
#include "servctrl.h"
#include "hdwrctrl.h"
#include "svmmain.h"
#include "nwf_prod.h"
#include "nwplbsi.h"
#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#include "osw_wifi.h"
#include "mwusbif_wifi.h"
#endif /* ENABLE_WIFI_SUPPORT */
#include "context.h"
#ifdef ENABLE_NWFILE_PLAYBACK
#include "nwctrl.h"
#endif /*ENABLE_NWFILE_PLAYBACK*/
#include "svmdrm.h"
#include "null_cons_desc.h"
#include "dummy_cons.h"

/* Novaprova framework headers */
#include "np.h"
#include "np_mock_framework.h"

/* Mock includes */
#include "mock_shim_decoder.h"

extern ULONG xc_num_decoders;
extern XC_DECODER_CONSUMER xc_decoders[CORE_MAX_NUM_DECODERS];

static int set_up(void)
{
    int status = -1;

    /* Clean up any previous mock behaviours */
    if (NPF_STATUS_OK == NPF_API_cleanUp())
    {
        /* Assiciate runtime mocks */
        np_mock_by_name("HDISHIMGetDecoderDeviceCapability", &NPM_HDISHIMGetDecoderDeviceCapability);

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
        np_unmock_by_name("HDISHIMGetDecoderDeviceCapability");

        status = 0;
    }
    else
    {
        NPF_ERROR_PRINT(("NPF_API_cleanUp() failed"));
        status = -2;
    }

    return (status);
}

static void test_CORESetDecoderCapabilitiesXt_CheckNullParameterError(void)
{
    STATUS status = NOT_OK;
    DEVICE_NO device_no=0;
    DECODER_CAPABILITY capabilities;

    xc_num_decoders = 0;
    status = CORESetDecoderCapabilitiesXt(device_no,&capabilities);

    NP_ASSERT_EQUAL(status, PARAMETER_ERROR);
}

static void test_CORESetDecoderCapabilitiesXt_CheckPositive(void)
{
    STATUS status = NOT_OK;
    DEVICE_NO device_no=0;
    DECODER_CAPABILITY capabilities;
    HDISHIM_DECODER_DEVICE_CAP decoder_capability;
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    HDI_STATUS return_value = NOT_OK;

    xc_num_decoders = 3;

    capabilities.capability = 0x03;

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("HDISHIMGetDecoderDeviceCapability",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    decoder_capability.features = DECODER_FEATURE_4K;
    npf_status = NPF_API_setParamAlways("HDISHIMGetDecoderDeviceCapability",
                                        2,
                                        &decoder_capability,
                                        sizeof(HDISHIM_DECODER_DEVICE_CAP));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = CORESetDecoderCapabilitiesXt(device_no,&capabilities);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(xc_decoders[device_no].cons.cons_device.dev_sub_type, (DEVICE_DECODER_4K | DEVICE_DECODER_VIDEO | DEVICE_DECODER_AUDIO));
}

static void test_CORESetDecoderCapabilitiesXt_CheckPositivenon4k(void)
{
    STATUS status = NOT_OK;
    DEVICE_NO device_no=0;
    DECODER_CAPABILITY capabilities;
    HDISHIM_DECODER_DEVICE_CAP decoder_capability;
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    HDI_STATUS return_value = NOT_OK;

    xc_num_decoders = 3;

    capabilities.capability = 0x03;

    /* Setup mock behaviour */
    return_value = OK;
    npf_status = NPF_API_returnAlways("HDISHIMGetDecoderDeviceCapability",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    decoder_capability.features = 0;
    npf_status = NPF_API_setParamAlways("HDISHIMGetDecoderDeviceCapability",
                                        2,
                                        &decoder_capability,
                                        sizeof(HDISHIM_DECODER_DEVICE_CAP));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = CORESetDecoderCapabilitiesXt(device_no,&capabilities);

    NP_ASSERT_EQUAL(status, OK);
    NP_ASSERT_EQUAL(xc_decoders[device_no].cons.cons_device.dev_sub_type, (DEVICE_DECODER_VIDEO | DEVICE_DECODER_AUDIO));
}

static void test_CORESetDecoderCapabilitiesXt_CheckNegative(void)
{
    STATUS status = NOT_OK;
    DEVICE_NO device_no=0;
    DECODER_CAPABILITY capabilities;
    HDISHIM_DECODER_DEVICE_CAP decoder_capability;
    NPF_STATUS  npf_status = NPF_STATUS_NOT_OK;
    HDI_STATUS return_value = NOT_OK;

    xc_num_decoders = 3;

    capabilities.capability = 0x03;

    /* Setup mock behaviour */
    return_value = NOT_OK;
    npf_status = NPF_API_returnAlways("HDISHIMGetDecoderDeviceCapability",
                                    &return_value,
                                    sizeof(OS_STATUS));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    decoder_capability.features = 0;
    npf_status = NPF_API_setParamAlways("HDISHIMGetDecoderDeviceCapability",
                                        2,
                                        &decoder_capability,
                                        sizeof(HDISHIM_DECODER_DEVICE_CAP));
    NP_ASSERT_EQUAL(npf_status, NPF_STATUS_OK);

    status = CORESetDecoderCapabilitiesXt(device_no,&capabilities);

    NP_ASSERT_EQUAL(status, NOT_OK);
    NP_ASSERT_EQUAL(xc_decoders[device_no].cons.cons_device.dev_sub_type, (DEVICE_DECODER_VIDEO | DEVICE_DECODER_AUDIO));
}


