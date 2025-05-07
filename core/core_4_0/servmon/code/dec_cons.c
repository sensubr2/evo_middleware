/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  XTV
*  Task/Module Name    :  Service Monitor
*  File Name           :  dec_cons.c
*  Author              :  D.White
*  Originated          :
*
*  Description         :  Contains functions which implement decoder init, config etc.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.43  $$Author:   dharmendrap  $$Date:   Jul 04 2007 14:52:56  $
*
******************************************************************************/
/*Ansi includes*/
#include <string.h>
#ifdef ENABLE_MHC_SUPPORT
#include "stdint.h"
#include "stdbool.h"
#endif


/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdiscart.h"
#include "hdifront.h"
#include "hdivideo.h"
#include "hdidemux.h"
#ifdef CDI
#include "hdishim_av.h"
#endif
#include "shim_ip.h"
/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "apihdtv.h"
#include "apixdbg.h"
#include "apievent.h"
#include "apicagen.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apicaprv.h"
#ifdef ENABLE_MHC_SUPPORT
#include "apimhc.h"
#endif
#include "apicontext.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "database.h"
#include "sienq.h"
#include "ca_core.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "ca_core.h"
#include "hx_vcr.h"
#include "dfiltbuf.h"
#include "low_spd.h"
#include "plbsvm.h"
#ifdef HDTV
#include "ed_edid.h"
#include "hdtv.h"
#endif
#include "coredbg.h"
#include "xconn.h"

/* Intramodule includes*/

#include "dvb.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "res_mang.h"
#include "dec_cons.h"
#include "compctrl.h"
#include "servctrl.h"
#include "svmvideo.h"
#include "svmopctl.h"
#include "svmsub.h"
#include "svmnvram.h"
#include "cmi_cmm.h"
#include "play.h"
#include "plevent.h"
#include "coredbg.h"
#include "context.h"
#include "svmdrm.h"

#ifdef ENABLE_DAI_SDK_SESSION
#include "api_dai_sdk.h"
#endif

#ifdef ENABLE_IP_ABR_SCRAMBLED
#include "nwplbsi.h"
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

#ifdef ENABLE_PVR_WITH_DRM
#include "file_hdl.h"
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
#include "hnsm_common.h"
#include "svmhnsm.h"
#endif
#include "private_data.h"

#ifdef ENABLE_USBCAM_SUPPORT
#include "usb_cam.h"
#endif

#define MAX_NUM_DESCRIPTOR_INFO (255)
#define COMPONENT_DESCRIPTOR_TAG (0x50)
#define PRIV_DESCRIPTOR                 (0x00006001)

extern USHORT get_f_av_decoder_info();
#ifdef ENABLE_HDCP2_2
STATUS SetHDCPProtocol(CORE_CONNECTION *pcc);
#endif

static STATUS XCDecoderConfig(XC_CONSUMER * pcons);
static void XCDecoderAllocate (XC_CONSUMER * pcons);
static STATUS XCDecoderRun (XC_CONSUMER * pcons);
static STATUS XCDecoderStopRun (XC_CONSUMER * pcons);
static void XCDecoderEnd (XC_CONSUMER * pcons);
static void XCDecoderNotifyNewPmt (XC_CONSUMER * pcons);
static STATUS XCDecoderCARun (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCDecoderCAStop (XC_CONSUMER * pcons, USHORT elementary_pid);
static STATUS XCDecoderGetCompInfo(XC_CONSUMER * pcons, MW_XSTREAM_TYPE    psc_stream_type,
                                        COMPONENT_STATUS *comp_status, USHORT *pid);
static STATUS XCDecoderGetModuleByMwType(XC_CONSUMER * pcons,
                                         MW_XSTREAM_TYPE psc_stream_type,
                                         MODULE ** selected_module);
static void XCDecoderXconnError(XC_CONSUMER *pcons, HDISHIM_FILE_STATUS error);

void UpdateServiceControlState(CORE_CONNECTION *pcc, SERVICE_CONTROL_STATUS new_state);

/*******************************************************************************
 *
 *  Function Name : XCInitializeDecoderClassMethods
 *  Description   : Initialises Function pointers for Decoder
 *
 *  Parameters    :
 *        CONSUMER_CLASS *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCInitializeDecoderClassMethods(CONSUMER_CLASS * cons_class)
{
    /* Initialise internal consumer methods */
    cons_class->config              = XCDecoderConfig;
    cons_class->allocate            = XCDecoderAllocate;
    cons_class->xconn_run           = XCDecoderRun;
    cons_class->xconn_stop          = XCDecoderStopRun;
    cons_class->end                 = XCDecoderEnd;
    cons_class->ca_run              = XCDecoderCARun;
    cons_class->ca_stop             = XCDecoderCAStop;
    cons_class->cons_notify_new_pmt = XCDecoderNotifyNewPmt;
    cons_class->get_comp_info       = XCDecoderGetCompInfo;
    cons_class->xconn_error         = XCDecoderXconnError;
}

/*******************************************************************************
 *
 *  Function Name : XCDecoderInitConstruct
 *  Description   : Initialises pointers to DECODER_CONSUMER structure member
 *                    functions, decoder module member functions and
 *                    decoder-consumer status machine.
 *
 *  Parameters    :
 *        XC_DECODER_CONSUMER *: pointer to the structure to be initialised.
 *  Changes       :
 *        None.
 *  Returns       :
 *        None.
 *
 ******************************************************************************/
void XCDecoderInitConstruct(XC_DECODER_CONSUMER *pdc, DEVICE_NO index)
{
    XCGetLock();

    /* Initialise device number */
    /*CQ:1277469:PIP Enabling multiple decoder based component control*/
    pdc->cons.cons_device.dev_no = index;

    /* Set initial state of this consumer as RES_UNALLOCATED */
    pdc->cons.cons_device.dev_state = DEVICE_UNALLOCATED;

    /* Initialise module pointers to point to this consumer structure */
    GetCompModules(pdc);

    XCFreeLock();

    /* Initialise video output, monitor type, OSD, volume level & UHFVHF output */
    /* This has to be done here in case the application wants to use the OSD
    when the decoder is still not assigned to any xconnection */
    InitialiseVideo((XC_CONSUMER *)pdc);
}

/*******************************************************************************
 *
 *  Function Name : APIDaiSdkSetCAInfo
 *  Description   : Triggers callback to dai-sdk with ca_info_types.
 *
 *  Parameters    :
 *        E_XCONN_DAI_SESSION_CA_INFO_TYPE *: Enum's of different ca_info types.
 *  Changes       :
 *        None.
 *  Returns       :
 *        OK      : For Success
 *        NOT_OK  : For Failure
 *
 ******************************************************************************/
#ifdef FEATURE_DAI_SDK
STATUS APIDaiSdkSetCAInfo(E_XCONN_DAI_SESSION_CA_INFO_TYPE ca_info_type)
{
    STATUS status = OK;
    XCONNECTION live_xconn;
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};

    XCONN_LEVEL1_DBG((CORE_SEVERITY_MILESTONE,INS_FILE_LINE,"APIDaiSdkSetCAInfo","ca_info_type is: %d",ca_info_type));

    live_xconn = XCGetLiveXconnectionValue();
    if(XCONNECTION_INVALID != live_xconn)
    {
        (void)XCONN_GetDAISessionCallback(&callback);
        if(callback != NULL)
        {
            data.xconn = live_xconn;
            data.ca_info_type = ca_info_type;
            callback(E_XCONN_DAI_SESSION_EVENT_ON_CA_INFO, data);
        }
        else
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,"APIDaiSdkSetCAInfo","callback is NULL"));
            status = NOT_OK;
        }
    }
    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : XCDecoderConfig
 *  Description   : Initialise the decoder, including video output, OSD,
 *            UHFVHF output, video stop mode, subtitles, etc. It also changes
 *            the decoder status machine to RES_CONFIGURED. It can be configured
 *            by an active xconnection or by a pending xconnection.
 *
 *  Parameters    :
 *            XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *            None
 *  Returns       :
 *            STATUS: indicate if decoder has been properly initialised.
 *
 ******************************************************************************/

static STATUS XCDecoderConfig (XC_CONSUMER *pcons)
{
    STATUS status = NOT_OK;
    STATUS interstatus = NOT_OK;
#ifdef PLAYER_USED
    PLAYER_CLASS *player_object = NULL;
    PLAYER_SESSION_CLASS *player_session_object = NULL;
    SERVICE_REF service_ref = {0};
    PLAYER_PARAMETER_EVENT_REF player_param_event_ref;
    ULONG player_flags;
#endif

#ifdef ENABLE_IP_ABR_SCRAMBLED
IP_DELIVERY_DESC_EX delivery_params;
SERVICE_REF service_ref_nw = {0};
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

#ifdef CDI
    CONTEXT *pContext = NULL;
    HDI_DECODER_CONTEXT hdi_dec_context  ={0};
#endif
    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderConfig","XCONN_DBG - at[%u] XCDecoderConfig ", OSTimeGet()));

    if(pcons->cons_device.dev_state == DEVICE_UNALLOCATED)
    {

#ifdef CDI
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        if(OK == CONTEXT_GetContextByXconnection(pcons->pcc->xconnection, &pContext))
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderConfig","context_id: %u device_no: %u audio_dec:%u video_dec:%u",
                pContext->context_id,pcons->cons_device.dev_no,pContext->decoder_context.audio_decoder_nr[0],pContext->decoder_context.video_decoder_nr[0]));

            hdi_dec_context.AudioDecoderNr[0] = pContext->decoder_context.audio_decoder_nr[0];
            hdi_dec_context.VideoDecoderNr[0] = pContext->decoder_context.video_decoder_nr[0];
            hdi_dec_context.no_audio_decoders = pContext->decoder_context.no_audio_decoders;
            hdi_dec_context.no_video_decoders = pContext->decoder_context.no_video_decoders;

            /* BEGIN_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */
            /* PURPOSE: Assign current xconn with audio decoder when exit from mosaic iapp */
            /* Xconnection value in audio and video decoder component are not updated when it is dynamically
             * disabled and enabled after component configure.So introduced  a new xconnection variable in
             * context structure to update the current xconnection status when it is enabled using SETDECODERCONTEXT api*/
#if defined (FEATURE_DAI_SDK_SWESP) || defined(IRIS_LIVE_FIX)
            hdi_dec_context.xconnection = pContext->xconn;
#endif
            /* END_IRIS_LIVE_FIX_MOSAIC_IAPP_AUDIO_LOSS */

            hdi_dec_context.isPrimary = (UBYTE)pContext->b_primary;

            /*Set Decoder context corrsponding to the xconnection to HDI*/
            if(HDISetDecoderContext(pcons->cons_device.dev_no, &hdi_dec_context) == OK)
            {
#ifdef CORE_FIX_FOR_SINGLE_HD_VIEWPORT
                if(pContext->b_primary == TRUE)
                {
                    CONTEXT_SetLastPrimaryDecoder(pcons->cons_device.dev_no);
                }
#endif
#endif
                if(HDIEnableDecoderXt(pcons->pcc->xconnection, pcons->cons_device.dev_no) == OK)
                {
                    XCGetLock();
                    pcons->cons_device.dev_state = DEVICE_CONFIGURED;

                    /* init CA pointer function to notify verifier through CASM */
                    /* ULive01170731-OTT VOD development in CORE */
                    if((pcons->pcc->conn_type == XCONNTYPE_LIVE_VIEWING)||
                       (pcons->pcc->conn_id == GetXconnIdForAbrVod()))
                    {
                        pcons->ca_enable_service = CA_EnableLiveService;
#ifdef PLAYER_USED
                        /* Check if a PLAYER session is ongoing & using the decoder for VOD playback */
                        if((OK == PLAYER_FindSessionByStreamOperation(PLAYER_STREAM_OPERATION_PLAYBACK,
                                                              &player_object,
                                                              &player_session_object))
                                    &&
                        (OK == PLAYER_GetParameter(player_object,
                                               player_session_object,
                                               PLAYER_PRIV_PARAM_TYPE_VOD_EVENT_REF,
                                               (void *)&player_param_event_ref))
                                    &&
                        (OK == PLAYER_GetParameter(player_object,
                                               player_session_object,
                                               PLAYER_PRIV_PARAM_TYPE_FLAGS,
                                               (void *)&player_flags)))
                        {
                            if(!(player_flags & CLEAR_VOD_ASSET))
                            {
                                if((OK == XCGetCurrentServiceRef(pcons->pcc->xconnection, &service_ref)))
                                {
                                    /* Check whether this is the VOD stream's service reference */
                                    if((player_param_event_ref.event_ref.event_ref.dvb_ref.original_network_id == service_ref.original_network_id) &&
                                        (player_param_event_ref.event_ref.event_ref.dvb_ref.transport_stream_id == service_ref.transport_stream_id) &&
                                        (player_param_event_ref.event_ref.event_ref.dvb_ref.service_id == service_ref.service_id)
                                    )
                                    {
                                        pcons->ca_enable_service = CA_EnableServiceVOD;
                                    }
                                }
                            }
                        }
#endif

#ifdef ENABLE_IP_ABR_SCRAMBLED
                        if(pcons->pcc->pprod != NULL)
                        {
                            GetCurrentServiceRef(pcons->pcc, &service_ref_nw);

                            if((service_ref_nw.transport_stream_id != 0) &&
                                (service_ref_nw.original_network_id != 0))
                            {
                               /* CSCva54143 - Hang on FTA search
                               Issue because of dead-lock, GetNwfDeliveryParams()/below call requires DBS_AcquireDBAccess()
                               same point of time DBS_Task() acquired DBS_AcquireDBAccess() and waiting for XCFreeLock()
                               so release the XClock(XCFreeLock()) resolve this dead-lock issue */
                                XCFreeLock();
                                interstatus = GetNwfDeliveryParams(&service_ref_nw,&delivery_params);
                                XCGetLock();
                                if( OK == interstatus )
                                {
                                    /* ULive01170731-OTT VOD development in CORE */
                                    if((HTTP_ABR_PLAYBACK == delivery_params.del_type)||
                                       (HTTP_ABR_VOD_PLAYBACK == delivery_params.del_type))
                                    {
                                        pcons->ca_enable_service = CA_EnableServiceOTT;
                                    }
                                }
                            }
                        }
#endif/*ENABLE_IP_ABR_SCRAMBLED*/
#ifdef ENABLE_DRM_ABR
                        if(VGSS_IsServiceDrmProtected(pcons->pcc) == TRUE)
                        {
                            pcons->ca_enable_service = DRM_EnableServiceOTT;
                        }
#endif /* ENABLE_DRM_ABR */
                    }
                    else if (pcons->pcc->conn_type == XCONNTYPE_VOD_PLAYBACK)
                    {
#ifndef CLEAR_VOD
                            pcons->ca_enable_service = CA_EnableServiceVOD;
#else
                            pcons->ca_enable_service = CA_EnableLiveService;
#endif /*CLEAR_VOD*/
                    }
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
                    else if(pcons->pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
                    {
                        pcons->ca_enable_service = CA_EnableStreamFromVerticalDevice;
                    }
#endif
#ifdef ENABLE_PVR_WITH_DRM
                    else if(pcons->pcc->conn_type == XCONNTYPE_PLAYBACK)
                    {
                        if(XCIsContentDRMProtected(pcons->pcc) == TRUE)
                        {
                            pcons->ca_enable_service = CA_EnableServicePlayDRMContent;
                        }
                        else
                        {
                            pcons->ca_enable_service = CA_EnableServicePlayback;
                        }
                    }
#endif
#ifdef ENABLE_USBCAM_SUPPORT
                    else if(pcons->pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
                    {
                            pcons->ca_enable_service = CA_EnableServiceUsbCam;
                            InitUsbCamPmtStructures();
                    }
#endif
                    else
                    {
                        pcons->ca_enable_service = CA_EnableServicePlayback;
                    }

                    XCFreeLock();
                }
                else
                {

                    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderConfig","HDIEnableDecoderXt returned NOT_OK"));
                }
#ifdef CDI

            }
            else
            {

                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderConfig","HDISetDecoderContext returned NOT_OK"));
            }
        }
        else
        {

            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderConfig","CONTEXT_GetContextByXconnection returned NOT_OK"));
        }
#endif
    }
    if(pcons->cons_device.dev_state >= DEVICE_CONFIGURED)
    {
        status = OK;    /* If it was initialised or it had been already initialised */
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderConfig","Device is already allocated"));
    }

    if ((status != OK) && (pcons->pcc->notify_client))
    {
#ifdef ENABLE_MHC_SUPPORT
        for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
        {
            if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
            {
                (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DECODER_CONFIG_FAIL);
            }
        }
#else
        if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
        {
            (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_ERROR_DECODER_CONFIG_FAIL);
        }
#endif
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderConfig", "Notify error decoder %d", pcons->pcc->xconnection));
    }

    return(status);
}


/*******************************************************************************
 *
 *  Function Name : XCDecoderAllocate
 *  Description   : Change status of the decoder. Now it is assigned to an
 *                    active xconnection (not pending).
 *
 *  Parameters    :
 *            XC_CONSUMER *: pointer to the consumer to be initialised.
 *  Changes       :
 *            None
 *  Returns       :
 *            None
 *
 ******************************************************************************/
static void XCDecoderAllocate (XC_CONSUMER *pcons)
{

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderAllocate","XCONN_DBG - at[%u] XCDecoderAllocate ", OSTimeGet() ));
    XCGetLock();

    if (pcons->cons_device.dev_state == DEVICE_CONFIGURED)
    {
        pcons->cons_device.dev_state = DEVICE_ALLOCATED;
    }

    XCFreeLock();
}

#ifdef ENABLE_HDCP2_2
/*******************************************************************************
 *
 *  Function Name : XCDecoderRun
 *  Description   : It only checks if the state-machine is in the correct
 *                state to be started. If everything is correct, it sends the
 *                notification of xconnection running to PSC.
 *
 *  Parameters    :
 *            XC_CONSUMER *: pointer to the consumer to be started.
 *  Changes       :
 *            None.
 *  Returns       :
 *            STATUS: notifying if decoder has been started properly.
 *
 ******************************************************************************/
STATUS SetHDCPProtocol(CORE_CONNECTION *pcc)
{
    UBYTE  stream_content, component_type;

    BOOLEAN uhd_content = FALSE;
    HDISHIM_HDCP_VER  hdcp_protocol_list[HDISHIM_HDCP_MAX_VERSIONS];
    UBYTE  hdcp_restrictions[HDISHIM_HDCP_MAX_VERSIONS];
    UBYTE i=0;
    UBYTE service_type;
    STATUS status = OK;

    DESC_INPUT_DATA desc_input = {0};
    UBYTE desc_info[MAX_NUM_DESCRIPTOR_INFO] = {0};
    USHORT info_buffer_length = MAX_NUM_DESCRIPTOR_INFO;
    SERVICE_REF service_ref;

#ifdef ENABLE_XTV_SUPPORT
    XCONN_EXT_INFO xconn_ext_info;
    XSTATUS xstatus = NOT_OK;
    XCONN_EXT_INFO_TYPE xcon_info_type;
#endif /* ENABLE_XTV_SUPPORT */

    switch(pcc->conn_type)
    {
#ifdef ENABLE_XTV_SUPPORT
        case XCONNTYPE_PLAYBACK:

            memset((void*)&xconn_ext_info, 0, sizeof(xconn_ext_info));
            xcon_info_type = PLAYBACK_EXT_INFO;

             if(pcc->pcons->cons_device.dev_type == DEVICE_TYPE_DECODER)
             {
                xstatus = X48_GetXconnExtendedInfo(pcc->xconnection, xcon_info_type, &xconn_ext_info);
                if(xstatus == OK)
                {
                    if((xconn_ext_info.INFO.playback.stream_video_type == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K) ||
                       (xconn_ext_info.INFO.playback.stream_video_type == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10) ||
                       (xconn_ext_info.INFO.playback.stream_video_type == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS) ||
                       (xconn_ext_info.INFO.playback.stream_video_type == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG))
                    {
                        uhd_content = TRUE;
                    }
                }
            }
            break;
#endif /* ENABLE_XTV_SUPPORT */

        case XCONNTYPE_LIVE_VIEWING:

            GetCurrentServiceRef(pcc,&service_ref);

            desc_input.type.service_ref = &service_ref;

            if (GetServiceType(desc_input.type.service_ref ,&service_type) == OK)
            {
                XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetHDCPProtocol","service_type : %#x, service_ref->service_id: %#x\n",service_type,service_ref.service_id ));

                if (service_type == 0x1F)
                {
                    desc_input.tag = (UBYTE)LOCATE_SERVICE_REF;
                    desc_input.desc_num = 1;

                    if (DVBSI_GetDescriptorInfo(DT_COMPONENT, SDT, 0,desc_input,desc_info,&info_buffer_length) == OK)
                    {

                        stream_content = desc_info[0];
                        component_type= desc_info[1];

                        /*
                         * for UHD 4k service, service_type should be 0x09 and component_type should be 0x04.
                         * for UHD HDR service, service_type can be 0x09 or 0x0B and component_type can be 0x04 or 0x05 or 0x07.
                         */
                        if ((stream_content == 0x09 || stream_content == 0x0B) &&
                            (component_type == 0x04 || component_type == 0x05 || component_type == 0x07))
                        {
                            uhd_content = TRUE;
                            XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetHDCPProtocol","UHD Content seen" ));
                        }
                    }
                    else
                    {
                        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetHDCPProtocol","DVBSI_GetDescriptorInfo failed" ));
                        status = NOT_OK;
                    }
                }
                else
                {
                    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetHDCPProtocol","service_type : %#x", service_type ));
                    status = NOT_OK;
                }

            }
            else
            {
                XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetHDCPProtocol","GetServiceType failed" ));
                status = NOT_OK;
            }
            break;

        default:
            break;
    }

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"SetHDCPProtocol","uhd_content : %d", uhd_content ));

    if (uhd_content )
    {
        i=0;
        hdcp_protocol_list[i] = HDISHIM_HDCP_VER_2_2;
        hdcp_restrictions[i]= HDCP_FAILURE_RESTRICT_VIDEO_FULLSCALE;
        i++;
#ifndef CONSTRAIN_VIDEO_ON_HDCP_2_2_FAILURE_FOR_UHD
        hdcp_protocol_list[i] = HDISHIM_HDCP_VER_1_X;
        hdcp_restrictions[i]= HDCP_FAILURE_RESTRICT_VIDEO_DOWNSCALE;
        i++;
#endif
        hdcp_protocol_list[i] = HDISHIM_HDCP_NOT_SUPPORTED;
        hdcp_restrictions[i]= HDCP_FAILURE_RESTRICT_VIDEO_CONSTRAIN;
        i++;

    }
    else
    {
        i=0;
        hdcp_protocol_list[i] = HDISHIM_HDCP_VER_2_2;
        hdcp_restrictions[i]= HDCP_FAILURE_RESTRICT_VIDEO_FULLSCALE;
        i++;
#ifndef CONSTRAIN_VIDEO_ON_HDCP_2_2_FAILURE_FOR_NON_UHD
        hdcp_protocol_list[i] = HDISHIM_HDCP_VER_1_X;
        hdcp_restrictions[i]= HDCP_FAILURE_RESTRICT_VIDEO_FULLSCALE;
        i++;
#endif
        hdcp_protocol_list[i] = HDISHIM_HDCP_NOT_SUPPORTED;
        hdcp_restrictions[i]= HDCP_FAILURE_RESTRICT_VIDEO_CONSTRAIN;
        i++;
    }

    SetHDCProtocolOrder(pcc->xconnection,hdcp_protocol_list, hdcp_restrictions);
    GetHDCPProtocolOrder(hdcp_protocol_list, hdcp_restrictions);
    status = HDISHIM_SetHDCPProtocolOrder(hdcp_protocol_list);
    return status;
}
#endif /*ENABLE_HDCP2_2*/

static STATUS XCDecoderRun (XC_CONSUMER *pcons)
{
    XC_DECODER_CONSUMER *pdc = (XC_DECODER_CONSUMER *)pcons;
    USHORT service_id = XCGetServiceId(pcons->pcc);
    CORE_CONNECTION *pcc = pdc->cons.pcc;
#ifdef ENABLE_HDCP2_2
    CONSUMER_DEV_TYPE cons_dev_type;
#endif
#ifdef ENABLE_USBCAM_SUPPORT
    STATUS status = NOT_OK;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderRun","XCONN_DBG - at[%u] XCDecoderRun ", OSTimeGet() ));


#ifdef ENABLE_USBCAM_SUPPORT
    if (pdc->cons.pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
        status = UsbCamHandleOpenandSelectStream(pdc);
        XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderRun","UsbCamHandleOpenandSelectStream Completed", OSTimeGet() ));
    }
#endif

    /* Configure for the first time the PIDs in decoder modules and PCR.
    It also notifies the CA with the list of PIDs to be decrypted. */
    UpdateAllComponentPids(service_id, pdc);
    /* Update the Service Control State Machine */
    UpdateServiceControlState(pcons->pcc, RUNNING_ES_PIDS);


#ifdef HDCP
    /* when STB starts there is no live xconnection and so we can't inform CASM
     * of the resolution. Therefore inform CASM here just as we're starting live
     * video. */
    if (pdc->cons.pcc->conn_type == XCONNTYPE_LIVE_VIEWING
#ifdef ENABLE_USBCAM_SUPPORT
      || (pdc->cons.pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
#endif
	)
    {
        CA_DISPLAY_RESOLUTION analogue_display_resolution;

        /*CQ:1277469:PIP Enabling multiple decoder based component control*/
        analogue_display_resolution = HDTVGetAnalogueResolution(pcons->cons_device.dev_no);

        CA_SetAnalogueDisplayResolution(pdc->cons.pcc->xconnection,
                                        analogue_display_resolution);
    }
#endif /* HDCP */

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCDecoderStopRun
 *  Description   : Stop all the modules in the decoder (video, audio, ttx, etc).
 *
 *  Parameters    :
 *        XC_CONSUMER *: decoder-consumer to be stopped.
 *  Changes       :
 *        None
 *  Returns       :
 *        STATUS: notifing if the decoder has been stopped properly.
 *
 ******************************************************************************/
static STATUS XCDecoderStopRun (XC_CONSUMER *pcons)
{
#ifdef ENABLE_USBCAM_SUPPORT
    XC_DECODER_CONSUMER *pdc = (XC_DECODER_CONSUMER *)pcons;
    STATUS status = NOT_OK;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderStopRun","XCONN_DBG - at[%u] XCDecoderStopRun ", OSTimeGet() ));
    /* Disable decoding of audio, video, txt, etc */
    DisableAllComponents((XC_DECODER_CONSUMER *)pcons);

#ifdef ENABLE_USBCAM_SUPPORT
    if (pdc->cons.pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
         status = UsbCamHandleStopLiveandClose(pdc);
    }
#endif

    return OK;
}


/*******************************************************************************
 *
 *  Function Name : XCDecoderEnd
 *  Description   : Disable the decoder and free the resource. It also changes
 *        the state machine to UNALLOCATED.
 *        Careful, when this fuction is called, the xconnection has been destroyed!!!
 *
 *  Parameters    :
 *            XC_CONSUMER * : pointer to the consumer to be freed.
 *  Changes       :
 *            None.
 *  Returns       :
 *            None.
 *
 ******************************************************************************/
static void XCDecoderEnd (XC_CONSUMER *pcons)
{
    CONTEXT *pContext = NULL;
#ifdef ENABLE_USBCAM_SUPPORT
    XC_DECODER_CONSUMER *pdc = (XC_DECODER_CONSUMER *)pcons;
    STATUS status = NOT_OK;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderEnd","XCONN_DBG - at[%u] XCDecoderEnd ", OSTimeGet() ));

    HDIDisableDecoderXt(pcons->cons_device.dev_no);
    /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
    if(OK == CONTEXT_GetContextByXconnection(pcons->pcc->xconnection, &pContext))
    {
        if(pContext != NULL)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderEnd","Setting xconn to INVALID for context_id:%d",pContext->context_id));

            ClearMVAntiTapingData(pcons->pcc->xconnection);
#ifdef HDTV
            ClearHDCPData(pcons->pcc->xconnection);
#endif
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderEnd","Re-setting av decoder allocations for audio_dec:%d video_dec:%d",pContext->decoder_context.audio_decoder_nr[0],pContext->decoder_context.video_decoder_nr[0]));
            /*Reset corresponding entries in av_decoder_matrix*/
            XCResetDecoderMatrix(pContext->decoder_context.audio_decoder_nr[0],pContext->decoder_context.video_decoder_nr[0]);
        }
    }
    else
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,"XCDecoderEnd","CONTEXT_GetContextByXconnection returned NOT_OK"));
    }
#ifdef ENABLE_USBCAM_SUPPORT
    if (pdc->cons.pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
         UsbCamHandleEnd(pdc);
    }
#endif

    XCGetLock();
    pcons->cons_device.dev_state = DEVICE_UNALLOCATED;
    XCFreeLock();

}


/*******************************************************************************
 *
 *  Function Name : XCDecoderNotifyNewPmt
 *  Description   : It is called when a PMT arrives. If it is the first PMT,
 *            a notification of xconnection established is sent to PSC.
 *
 *  Parameters    :
 *            XC_CONSUMER * : pointer to the consumer to be initialised.
 *  Changes       :
 *            None.
 *  Returns       :
 *            None.
 *
 ******************************************************************************/
static void XCDecoderNotifyNewPmt(XC_CONSUMER *pcons)
{
    XC_DECODER_CONSUMER *pdc = (XC_DECODER_CONSUMER *)pcons;
    USHORT service_id;
    BOOLEAN pmt_valid = TRUE;
    XCONNTYPE curr_xconn_type;
    BOOLEAN dmx_clear_pid_required = FALSE;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif
#ifdef ENABLE_HDCP2_2
    CORE_CONNECTION *pcc = pdc->cons.pcc;
    CONSUMER_DEV_TYPE cons_dev_type;
#endif
#ifdef ENABLE_USBCAM_SUPPORT
    STATUS status = NOT_OK;
#endif

    XCONN_LEVEL3_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderNotifyNewPmt",
                      "xconn:%d; state:%d",pcons->pcc->xconnection, pcons->pcc->state ));
    /*
     * CQ679174: CQ that we observe blank screen if the incoming PMT is empty i.e., that
     * is zero components. Hence before processing the PMT, we validate it & if it fails,
     * we mark the service as unavailable; which in turn sends a notification to App.
     * Further, App puts up the appropriate OSD as applicable for the project.
     * 2. We have handled live viewing case only. Playback is ignored because the
     *    validity is done on recording xconnection during recording itself.
     */
    (void)XCGetXconnType(pcons->pcc->xconnection, &curr_xconn_type);

    if ( curr_xconn_type == XCONNTYPE_LIVE_VIEWING || curr_xconn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderNotifyNewPmt", "ValidComponentInNewPmt called %d", pcons->pcc->xconnection));
        pmt_valid = ValidComponentInNewPmt( pcons->pcc->xconnection, XCGetServiceId(pcons->pcc) );
    }

    if ( pmt_valid == TRUE )
    {
        if (pcons->pcc->state == XC_CONFIGURED) /* 1st PMT in this xconnection */
        {
            XCGetLock();
            pcons->pcc->state = XC_ESTABLISHED;
            XCFreeLock();

            /* Notify to PSC that the xconnection has been established */
            if (pcons->pcc->notify_client)
            {
                IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 14", "calling X48_CONN_Notify_Connected for Xconnection %u", pcons->pcc->xconnection));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderNotifyNewPmt", "Notify Connected %d", pcons->pcc->xconnection));
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_connected)(pcons->pcc->xconnection, XCONN_CONNECT_RESULT_OKAY);
                }
#endif
            }
        }
        /* Update PIDs if the xconnection is running */
        else if (pcons->pcc->state > XC_ESTABLISHED)
        {
            XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderNotifyNewPmt", "State is XC_ESTABLISHED called"));
            /*** CQ1278956 ***/
            /* This will be used while updating modules with new pids. */
            SET_SERVICE_STATUS_MASK_BIT(pcons->pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_UPDATE);

            dmx_clear_pid_required = GetDemuxClearingPidRequiredFlag(pcons->pcc->pdemux->demux_device.dev_no);
            /* No need to set again if clearing pid required flag is already set. */
            if(FALSE == dmx_clear_pid_required)
            {
                SetClearingPidRequiredFlagForDemux(pcons->pcc->pdemux->demux_device.dev_no);
            }

            service_id = XCGetServiceId(pcons->pcc);

            /* Update PIDs of all decoder modules and PCR. It also notifies the CA */
            UpdateAllComponentPids(service_id, pdc);

            /* Reset the mask which is set earlier to component pids updation.
               Clear pid required flag will be Reset only if previous state is FALSE */
            if(FALSE == dmx_clear_pid_required)
            {
                ResetClearingPidRequiredFlagForDemux(pcons->pcc->pdemux->demux_device.dev_no);
            }
            CLEAR_SERVICE_STATUS_MASK_BIT(pdc->cons.pcc->service_state.serv_status_mask, SERVICE_STATUS_MASK_PMT_UPDATE);

            /* Update the Service Control State Machine */
            UpdateServiceControlState(pcons->pcc, RUNNING_ES_PIDS);

            if(XCIsNWFilePlaybackXConnection(pcons->pcc->xconnection)
                && IsNWFilePbkPMTUpdated(pcons->pcc->xconnection))
            {
                ResetNWFilePbkPMTUpdatedFlag(pcons->pcc->xconnection);
            }

        }
    }
    else
    {
        XCONN_LEVEL1_DBG(( CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderNotifyNewPmt",
                           "Invalid PMT; Xconnection marked SERV_CTRL_PMT_TIME_OUT" ));
        if ( pcons->pcc->state > XC_ESTABLISHED )
        {
            DisableAllComponents( pdc );
        }

        /* CQ 884558  - SERVICE UNAVAILABLE is expanded with sevaral reasons */
        UpdateServiceControlState( pcons->pcc, SERV_CTRL_PMT_TIME_OUT );
    }
}

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT

static void XCDecoderDoStateChangeOnCARun(XC_CONSUMER * pcons)
{
    int client_index;
    STATUS ret_status = NOT_OK;

    if (pcons->pcc->state == XC_WAITING_CA)
    {
        IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 18", "XCDecoderDoStateChangeOnCARun called for Xconnection %u", pcons->pcc->xconnection));

        ret_status = VGSS_SetDRMLicenseId(pcons->pcc->xconnection);
        if(ret_status == OK)
        {
            XCGetLock();
            pcons->pcc->state = XC_RUNNING;
            XCFreeLock();

            /* Notify the PSC that the xconnection is running */
            if (pcons->pcc->notify_client)
            {
                IPC_MILESTONE_CORE_LOG((CORE_SEVERITY_NONE, INS_FILE_LINE, "IPCMSLS START 20", "Calling X48_CONN_Notify_Running for Xconnection %u",pcons->pcc->xconnection));
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderDoStateChangeOnCARun", "Notify running %d", pcons->pcc->xconnection));

#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_OKAY);
                }
#endif
            }
            SetXconnStateToHNSM(pcons->pcc->xconnection, HNSM_XCONN_RUNNING);
        }
    }
}

#endif

/*******************************************************************************
 *
 *  Function Name : XCDecoderCARun
 *  Description   : Called when CASM (Verifier) enable the decoding of some stream.
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer.
 *          USHORT elementary_pid
 *  Changes       :
 *          None.
 *  Returns       :
 *          STATUS.
 *
 ******************************************************************************/
static STATUS XCDecoderCARun (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    MODULE **cons_modules, *module;
    STATUS status = NOT_OK;
    COMPONENT_TYPE mod_num;
    BOOLEAN service_authorised = TRUE;
    CONTEXT *p_context = NULL;
    BOOLEAN b_comp_enable = TRUE;
#ifdef ENABLE_MHC_SUPPORT
    UBYTE client_index;
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderCARun","XCONN_DBG - at[%u] XCDecoderCARun for xconn:%d pcons->pcc->state %d", OSTimeGet(),pcons->pcc->xconnection, pcons->pcc->state ));

    if (pcons->pcc->state > XC_ESTABLISHED)
    {

#ifdef ENABLE_USBCAM_SUPPORT
    if (pcons->pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
        status = UsbCamHandleStartLiveConnection(pcons,elementary_pid);
       XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderCARun","UsbCamHandleStartLiveConnection Completed" ));
    }
#endif

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        if(pcons->pcc->conn_type == XCONNTYPE_STREAM_FROM_VERTICAL_DEVICE)
        {
            XCDecoderDoStateChangeOnCARun(pcons);
        }
#endif
#ifdef ENABLE_PVR_WITH_DRM
        if((FALSE == pcons->pcc->drm_licenseinfo_set)&&
            (XCONNTYPE_PLAYBACK == pcons->pcc->conn_type) &&
            (TRUE == XCIsContentDRMProtected(pcons->pcc)))
        {
            status = VGSS_SetDRMLicenseId(pcons->pcc->xconnection);
            if ((pcons->pcc->notify_client) && (status != OK))
            {
#ifdef ENABLE_MHC_SUPPORT
                for(client_index = 0; client_index < pcons->pcc->client_list.num_clients; client_index++)
                {
                    if(NULL != (pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running))
                    {
                        (void)(*pcons->pcc->client_list.hndlr_list[client_index].xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
                    }
                }
#else
                if(NULL != (pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running))
                {
                    (void)(*pcons->pcc->notification_functions.xconn_notify_handler.xconn_notify_running)(pcons->pcc->xconnection, XCONN_RUN_RESULT_ERROR_FILE_FAILED);
                }
#endif
                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderCARun", "Notify drm device error %d", pcons->pcc->xconnection));
                return (status);
            }
            pcons->pcc->drm_licenseinfo_set = TRUE;
        }
#endif
        /* Look for the module to be started */
        cons_modules = ((XC_DECODER_CONSUMER*)pcons)->modules;
        /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
        status = CONTEXT_GetContextByXconnection(pcons->pcc->xconnection, &p_context);
        if(status == OK)
        {
            for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
            {
                module = cons_modules[mod_num];

#ifdef COMP_ENABLE_NEW_HANDLING
                b_comp_enable = CONTEXT_GetCompEnableByType(p_context, module->type);

                if (IsAppComponentControlAllowed(pcons->pcc->conn_type) == TRUE)
                {
                    b_comp_enable &= module->api_component_enabled;
                }

                /*CQ 1288043:Context implementation in CORE for Picture in Picture*/
                if(b_comp_enable == TRUE)
#endif
                {
                    /*For DD_AND_MPEG if the AC3 audio pid is set , StartAudio() needs to be called */
                    if((module->current_es_pid == elementary_pid) ||
                       ((module->type == CT_AUDIO) && (module->extra_module_data.audio_data->ac3_pid == elementary_pid)))
                    {
                        switch(ComponentState(module))
                        {
                            case CS_NOT_RUNNING:
                                break;
                            case CS_AWAITING_CW_VALID:
                                status = OK;
                                /*
                                 * Module start/stop has been avoided to achieve seamless A/V decoding
                                 * on DASH period change(PMT UPDATE) and there is no codec change has been detected
                                 * for the xconn type-XCONNTYPE_NETWORK_FILE_PLAYBACK.
                                 * Note : For subtitle this is not needed. Because we have faced subtile module
                                 * not able to start issue for following dash multiperiod usecase.
                                 * Period 1 : Audio,Video Period 2 : Audio,Video,Subtitle
                                 */

                                XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCDecoderCARun",
                                                               "[multiperiod_dbg:]Is NW File playback = %d, Is PMT updated = %d, Is Codec Change Detected = %d, pid = %d",
                                                               XCIsNWFilePlaybackXConnection(pcons->pcc->xconnection),
                                                               IsNWFilePbkPMTUpdated(pcons->pcc->xconnection),
                                                               IsNWFilePlaybackCodecChangeDetected(pcons->pcc->xconnection),
                                                               module->current_es_pid));
                                if(!(XCIsNWFilePlaybackXConnection(pcons->pcc->xconnection) && IsNWFilePbkPMTUpdated(pcons->pcc->xconnection)
                                                                      && (module->type != CT_SUBTITLES) && (!IsNWFilePlaybackCodecChangeDetected(pcons->pcc->xconnection))))
                                {
                                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCDecoderCARun",
                                                                       "[multiperiod_dbg:]StartModuleTriggred module[%d] pid[%d] epid[%d] xconn[%d]",
                                                                        module->type,module->current_es_pid,elementary_pid,pcons->pcc->xconnection));
                                    StartModule(module);
                                }
                                else
                                {
                                    XCONN_LEVEL2_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "XCDecoderCARun",
                                                               "[multiperiod_dbg:]StartModuleNotTriggred module[%d] pid[%d] epid[%d] xconn[%d]",
                                                                module->type,module->current_es_pid,elementary_pid,pcons->pcc->xconnection));
                                }
                                break;
                            case CS_WAITING_RUNNING:
                            case CS_RUNNING_TIMEOUT:
                            case CS_RUNNING:
                                break;
                            default:
                                break;
                        }

                        /* BEGIN_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */
                        /* PURPOSE: UpdateCaSystem after SetDemuxPid for subtitle (like AV) */
#if defined(DAI_WA_FOR_DYNAMIC_SUBTITLE_CHANGE) || defined(IRIS_LIVE_FIX_DYNAMIC_SUBT_WA)
                        if ((module->type == CT_SUBTITLES) &&
                            (CS_RUNNING == ComponentState(module)))
                        {
                            HDISHIM_DEMUX_UpdateSubtitleCAEnableStatus(TRUE);
                        }
#endif
                        /* END_IRIS_LIVE_FIX_DYNAMIC_SUBT_WA */

                    }

                    if (ComponentState(module) == CS_AWAITING_CW_VALID)
                    {
                        service_authorised = FALSE;
                    }
                }
#ifdef COMP_ENABLE_NEW_HANDLING
                else
                {
                    /* Module is disable so update the component status as not running. */
                    UpdateComponentStatus(module, CS_NOT_RUNNING);
                }
#endif /* COMP_ENABLE_NEW_HANDLING */
            }
        }
    }

    /* Notify Playback task if all e-streams have been authorised */
    if ((service_authorised == TRUE)
        && ((pcons->pcc->conn_type == XCONNTYPE_PLAYBACK)
            || (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
            || (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE)))
    {
        PlbNewCAServiceStatus(pcons->pcc->xconnection, SERVICE_AUTHORISED);
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCDecoderCAStop
 *  Description   : Called when CASM (Verifier) disable the decoding of some stream.
 *
 *  Parameters    :
 *          XC_CONSUMER * : pointer to the consumer.
 *  Changes       :
 *          None.
 *  Returns       :
 *          None.
 *
 ******************************************************************************/
static STATUS XCDecoderCAStop (XC_CONSUMER * pcons, USHORT elementary_pid)
{
    STATUS status = NOT_OK;
    MODULE **cons_modules, *module;
    COMPONENT_TYPE mod_num;
#ifdef ENABLE_DAI_SDK_SESSION
    XCONN_DAI_SESSION_CLBK callback = NULL;
    XCONN_DAI_SESSION_EVENT_DATA data = {0};
    GCA_STATUS gca_status = GCA_ACTION_FAILED;
    CA_EVENT_INFO_CARD_VIEWING_CONFIG card_viewing_config = {0};
#endif

    XCONN_LEVEL3_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"XCDecoderCAStop","XCONN_DBG - at[%u] XCDecoderCAStop ", OSTimeGet() ));

#ifdef ENABLE_USBCAM_SUPPORT
    if (pcons->pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
        status = UsbCamHandleStopConnection(pcons,elementary_pid);
    }
#endif

    /* Look for the module to be stopped */
    cons_modules = ((XC_DECODER_CONSUMER*)pcons)->modules;
    for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
    {
        module = cons_modules[mod_num];
        if((module->current_es_pid == elementary_pid) ||
              ((module->type == CT_AUDIO) && (module->extra_module_data.audio_data->ac3_pid == elementary_pid)))

        {
            switch(ComponentState(module))
            {
                case CS_NOT_RUNNING:
                    break;
                case CS_AWAITING_CW_VALID:
                    break;
                case CS_WAITING_RUNNING:
                case CS_RUNNING_TIMEOUT:
                case CS_RUNNING:

#ifdef ENABLE_DAI_SDK_SESSION
                    /* Here, blocking failure notification callback to dai-sdk when card is removed
                     * because we are handling card removal exception case in AppEngine itself.
                     */
                    gca_status = APIGetCardViewingConfigInfo(&card_viewing_config);
                    if(gca_status == OK && card_viewing_config.card_id != 0)
                    {
                        (void)XCONN_GetDAISessionCallback(&callback);
                        if((callback != NULL) && (pcons->pcc->conn_type == XCONNTYPE_LIVE_VIEWING) &&
                            (ComponentState(module) >= CS_AWAITING_CW_VALID) && (module->type == CT_VIDEO))
                        {
                            data.xconn = pcons->pcc->xconnection;
                            data.failure_type = E_XCONN_DAI_SESSION_FAILURE_TYPE_CA_ERROR;
                            callback(E_XCONN_DAI_SESSION_EVENT_ON_FAILURE, data);
                        }
                    }
#endif

                    /* BEGIN_IRIS_LIVE */
                    /* PURPOSE: To notify CA_ERROR XCONN event */
#ifdef IRIS_LIVE
                    XCON_IRIS_HandleDecoderCAStop(pcons->pcc, module->type,
                                                ComponentState(module));
#endif
                    /* END_IRIS_LIVE */

                     StopModule(module);

                    /* Notify Playback task if any e-stream is not authorised */
                    if ((pcons->pcc->conn_type == XCONNTYPE_PLAYBACK)
                        || (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK)
                        || (pcons->pcc->conn_type == XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE))
                    {
                        PlbNewCAServiceStatus(pcons->pcc->xconnection, SERVICE_NOT_AUTHORISED);
                    }
                    status = OK;
                    break;
                default:
                    break;
            }
        }
    }

    return(status);
}

/*******************************************************************************
 *
 *  Function Name : XCDecoderGetCompInfo
 *  Description   : Get status and PID of given component (XTV only)
 *
 *  Parameters    :
 *            XC_CONSUMER * pcons IN
 *          MW_XSTREAM_TYPE    psc_stream_type IN
 *          COMPONENT_STATUS *comp_status OUT
 *          USHORT *pid OUT
 *  Changes       :
 *            None.
 *  Returns       :
 *
 *
 ******************************************************************************/
static STATUS XCDecoderGetCompInfo(XC_CONSUMER * pcons, MW_XSTREAM_TYPE    psc_stream_type,
                                        COMPONENT_STATUS *comp_status, USHORT *pid)
{
    STATUS status = NOT_OK;
    MODULE *module;

    status = XCDecoderGetModuleByMwType(pcons, psc_stream_type, &module);

    if (status == OK)
    {
        *comp_status = module->running_status;
        *pid = module->current_es_pid;
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : XCDecoderGetModuleByMwType
 *  Description   : Get decoder module by MW_STREAM_TYPE (XTV only)
 *
 *  Parameters    :
 *            XC_CONSUMER * pcons IN
 *          MW_XSTREAM_TYPE    psc_stream_type IN
 *          MODULE ** module OUT
 *  Changes       :
 *            None.
 *  Returns       : NOT_OK/OK
 *
 *
 ******************************************************************************/
static STATUS XCDecoderGetModuleByMwType(XC_CONSUMER * pcons,
                                         MW_XSTREAM_TYPE psc_stream_type,
                                         MODULE ** selected_module)
{
    STATUS status = NOT_OK;
    MODULE **cons_modules, *module;
    COMPONENT_TYPE mod_num;
    COMPONENT_TYPE comp_type;

    *selected_module = NULL;

    /* Map PSC stream type into Core component type */
    switch(psc_stream_type)
    {
        case MW_XSTREAM_PRIMARY_T:
            comp_type = CT_DSMCC;    /* default to lowest priority - dsmcc */
            break;
        case MW_XSTREAM_VIDEO_T:
            comp_type = CT_VIDEO;
            break;
        case MW_XSTREAM_AUDIO_T:
            comp_type = CT_AUDIO;
            break;
        case MW_XSTREAM_DATA_T:
            comp_type = CT_DSMCC;
            break;
        /* DVB values, not supported */
        case MW_XSTREAM_SUBTITLE_T:
        case MW_XSTREAM_PCR_T:
        default:
            return NOT_OK;
    }

    cons_modules = ((XC_DECODER_CONSUMER*)pcons)->modules;

    if (psc_stream_type != MW_XSTREAM_PRIMARY_T)
    {
        for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
        {
            module = cons_modules[mod_num];

            if ((module->type == comp_type) && (module->current_es_pid != NOT_PRESENT))
            {
                *selected_module = module;
                break;
            }
        }
    }
    else
    {
        for (mod_num = CT_VIDEO; mod_num < CT_END; mod_num++)
        {
             module = cons_modules[mod_num];

            if (module->current_es_pid != NOT_PRESENT)
            {
                if (module->type == CT_VIDEO)
                {
                    *selected_module = module;
                    break;  /* don't need to carry on */
                }
                else if (module->type == CT_AUDIO)
                {
                    *selected_module = module;
                    comp_type = CT_AUDIO;
                    /* carry on in case we have video */
                }
                else if ((module->type == CT_DSMCC) && (comp_type == CT_DSMCC))
                {
                    *selected_module = module;
                    /* carry on in case we have video or audio */
                }
            }
        }
    }

    if (*selected_module != NULL)
    {
        status = OK;
    }

    return status;
}

/*******************************************************************************
*  Function Name : XCDecoderXconnError
*  Description: Processes XCONN errors reported by drivers during live/play.
*               Those errors are reported via HDISHIM_EV_ERROR_XT and passed
*               here from ActionXconnError.

*  Parameters:
*  XC_CONSUMER *        IN Pointer to the DECODER consumer
*  HDISHIM_FILE_STATUS  IN Error reported by drivers

*  Returns: void
******************************************************************************/
static void XCDecoderXconnError(XC_CONSUMER *pcons, HDISHIM_FILE_STATUS error)
{
#ifdef ENABLE_USBCAM_SUPPORT
    XCONN_CONNECT_RESULT xconn_result;
    XC_DECODER_CONSUMER *pnc = (XC_DECODER_CONSUMER*)pcons;
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, "XCDecoderXconnError",
                      "XCONN Error (0x%x) not handled for xconn %u with xconn_type %d",
                      error, pcons->pcc->xconnection, pcons->pcc->conn_type));
#ifdef ENABLE_USBCAM_SUPPORT
    if (pcons->pcc->conn_type == XCONNTYPE_USBCAM_LIVE_VIEWING)
    {
          UsbCamHandleXconnError(pcons,error);
    }
#endif

}
