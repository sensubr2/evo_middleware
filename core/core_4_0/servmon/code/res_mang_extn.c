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
*  Project Name        : XTV
*  Task/Module Name    : SERVICE MONITOR
*  File Name           : res_mang_extn.c
*  Author              : Karthickr
*  Originated          :
*
*  Description         :  Implements resource manager extensions
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
/* Supressing PCLint from header file */
/*lint -e19 -e10 -e612 -e49 -e601 -e652 -e129 -e132 -e101 -e132 -e652 -e607*/

#include <string.h>        /* to use memcpy */
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif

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

#if (defined(IP_VOD_PLAYER_USED) && defined(CDI))
#include "play.h"
#endif

#if (defined(ENABLE_JUNGO_USB_SUPPORT))
#include "uw_osw_pnp.h"
#endif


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
#include "tran_cons.h"
#include "svmdiags.h"
#include "servctrl.h"
#ifdef HDTV
#include "svmmain.h"
#endif
#include "nwf_prod.h"
#include "nwplbsi.h"
#ifdef ENABLE_WIFI_SUPPORT
#include "trwifidev.h"
#include "osw_wifi.h"
#include "mwusbif_wifi.h"
#endif /* ENABLE_WIFI_SUPPORT */
#include "context.h"

extern XC_DECODER_CONSUMER xc_decoders[XC_MAX_NUM_CONSUMERS];

#ifdef ENABLE_MEDIA_GATEWAY
extern XC_NETWORK_CONSUMER xc_network_consumers[XC_MAX_NUM_NETWORK_CONSUMERS];
#endif /* ENABLE_MEDIA_GATEWAY */

/*******************************************************************************
 *
 * Function Name : XCGetDecoderConsumer
 * Description   : To get the decoder consumer for a given core connection
 *
 *
 * Parameters    : *pcc - core connection
 *
 * Changes       :
 * Returns       : decoder consumer
 *
 ******************************************************************************/
XC_DECODER_CONSUMER *XCGetDecoderConsumer(CORE_CONNECTION *pcc)
{
    XC_DECODER_CONSUMER *dec_cons = NULL;
    CONSUMER_DEV_TYPE cons_dev_type;

    if ((pcc != NULL)&& (pcc->pcons != NULL))
    {
        ConvertDeviceTypeToSpecficConsType(&(pcc->pcons->cons_device), &cons_dev_type);
        switch (cons_dev_type)
        {
            case CDT_DECODER:
                dec_cons =  (XC_DECODER_CONSUMER *)pcc->pcons;
                break;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
            case CDT_DECODER_TO_DRM_TO_FILE:
            case CDT_DECODER_TO_DRM_TO_NETWORK:
                dec_cons  = XCGetDecoderConsumerbyTranscoder(pcc->pcons->cons_device.dev_no);
                break;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

            default:
                break;
        }
    }

    return dec_cons;
}

/*******************************************************************************
 *
 * Function Name : XCAttachDecoderOutputConsumerDevice
 * Description   : Attaches the decoder device's output consuming
 *                  device to the device chain
 *
 *
 * Parameters    : context_id - context id associated
 *                  pcc       - pointer to the core connection
 *                  decoder_no - decoder device number
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
STATUS XCAttachDecoderOutputConsumerDevice(CONTEXT_ID context_id, CORE_CONNECTION *pcc, DEVICE_NO decoder_no)
{
    STATUS  status = OK;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    DEVICE_NO       transcoder;
    context_id = context_id;
    switch(pcc->conn_type)
    {
        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
        {
            status  = XCGetAvailableTranscoder(&transcoder);
            if (status == OK)
            {
                /* Link the decoder with the transocoder device*/
                status = XCLinkTranscoderToDecoder(transcoder, &xc_decoders[decoder_no]);
                /* Update the transcoder device consumer type based on the xconnection type */
                status = XCSetTranscoderConsumerDevType(transcoder,
                                                (pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                                                    ? DEVICE_TRANSCODER_DRM_TO_NETWORK
                                                    : DEVICE_TRANSCODER_DRM_TO_STORAGE);
            }
        }
            break;

        default:
            status  = OK;
            break;
    }
#else
    context_id = context_id;
    pcc = pcc;
    decoder_no = decoder_no;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

    return status;
}

/*******************************************************************************
 *
 * Function Name : CORENotifyMSDTestResultInfo
 * Description   : This API will be called by SHIM to inform the test results for
 *                 the request made earlier using the API OSWTestPnPMassStorageDevice.
 *
 * Parameters    : context_id - context id associated
 *                  device_no - consumer device number
 *                  pcc       - pointer to the core connection
 *
 * Changes       :
 * Returns       : OK - Success
 *                 NOT_OK - Failure
 ******************************************************************************/
XC_CONSUMER *XCGetContextConsumer(CONTEXT_ID context_id, DEVICE_NO device_no, CORE_CONNECTION *pcc)
{
    USHORT loop_idx;

    XC_CONSUMER *pcons = NULL;
    switch (pcc->conn_type)
    {
        case XCONNTYPE_LIVE_VIEWING:
        case XCONNTYPE_PLAYBACK:
        case XCONNTYPE_VOD_PLAYBACK:
        case XCONNTYPE_NETWORK_FILE_PLAYBACK:
        case XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE:
#ifdef ENABLE_USBCAM_SUPPORT
        case XCONNTYPE_USBCAM_LIVE_VIEWING:
#endif
            pcons = (XC_CONSUMER *)&xc_decoders[device_no].cons;
            break;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
        case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
        case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            xc_decoders[device_no].cons.pcc = pcc;
            (void)XCAttachDecoderOutputConsumerDevice(context_id, pcc, device_no);
            pcons   = XCGetTranscoderCons(device_no);
            break;
#endif /* defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) */

#ifdef ENABLE_MEDIA_GATEWAY
        case XCONNTYPE_LIVE_TO_VERTICAL_DEVICE:
        case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
        case XCONNTYPE_PLAY_DRM_TO_NETWORK:
        case XCONNTYPE_PLAY_TO_VERTICAL_DEVICE:
            pcons = (XC_CONSUMER *)&xc_network_consumers[device_no].cons;
            break;
#endif /* ENABLE_MEDIA_GATEWAY */

        default:
            pcons = NULL;
            break;
    }

    return pcons;
}

