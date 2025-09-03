/*****************************************************************************
*  Copyright (c) 2008  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  MOR
*  Task/Module Name    :  HDI to CDI Conversion Layer
*  File Name           :  shim_dmx_interface.c
*  Author              :  Srinivas Chandupatla
*  Originated          :  20/09/2008
*
*  Description         :  Implementation of APIs used by MS
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:   srinivasc  $$Date:   Oct 11 2008 19:09:29  $
*
******************************************************************************/
/*
cq 606715 AV freeze on catching up with live after live pause - adressed the sycronisation issue b/w MS task and core task with appropriate semaphore
CQ =>ULive00680153 - Teletext Stop Start Handling not proper v1.31
CQ=>ULive00767817 - Oslo - DVB subtitle are not displayed on selecting it from Language banner if service has DVB and EBU subtitles - v1.53
CQ=>ULive00776707 - CLONE of 776397: During 2 SR if the STB is rebooted, the AV is not available after resolving the live tuner conflict-v1.55
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00865827-Compiltion warnings seen on DBS platforms v1.78
CQ=>ULive01124296 - SHIM2.0 changes to support IP with and without IP FE device - v2.53
CQ=>ULive01268528 - Changes required in SHIM2.0 for supporting Demux Sharing capability - v2.99_CI_227
CQ=>ULive01721838-[PiP]audio loss seen after PiP swap CI_344
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01491540 - issue 19 changes on demux PES injection for nonTS phase-2 CI_377
CQ=> ULive01750533-Implement HTTP Smooth Streaming(HSS) feature support CI_387
CQ=>ULive01506568 - Transcoding support in SHIM CI_397
*/

#include "shim_dmx_interface.h"
#include "shim_decoder.h"
#include "hdishim_transcoder.h"



extern DEVICE_NO gttxt_deviceno;/*Teletext device number passed from upper layer should be stored here*/
extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];

#if defined (FEATURE_SCD_FROM_REMUX) || defined (FEATURE_SCD_FROM_LIVE_REMUX)
extern HDI_STATUS shim_record_device_open(DEVICE_NO vdemux_id,
                                          bool is_remux_reuse,
                                          bool use_cmchannel_lower_path);
extern HDI_STATUS shim_config_remux_tpid(DEVICE_NO device_no,uint32_t tpid);
extern HDI_STATUS shim_get_remux_tpid_config_list(DEVICE_NO demux_no, int* no_components, ESDESC *pid_list);
extern HDI_STATUS shim_record_device_prepare(DEVICE_NO vdemux_id);
extern HDI_STATUS shim_deallocate_record_device(DEVICE_NO demux_no);
extern HDI_STATUS shim_dai_swtsp_remove_remux_tpid (DEVICE_NO device_no, uint32_t tpid);
#endif /* defined (FEATURE_SCD_FROM_REMUX) || defined (FEATURE_SCD_FROM_LIVE_REMUX) */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
extern DEVICE_NO SHIM_GetReservedDemuxForLiveViaSWTSP(void);
extern int SHIM_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff);
extern HDI_STATUS SHIM_RemuxRemoveConfiguredTpid (void);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef FEATURE_DAI_SDK
extern void SHIM_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms ,
                                             bool is_config_descrambler_in_pb_chain,
                                             bool is_config_pcr_baseline );
extern bool IsPidSet(DEVICE_NO device_no, UBYTE decoder);
#endif /*FEATURE_DAI_SDK */

#ifdef SHIM_TRANSCODING_FEATURE
extern SHIM_TRANSCODER_INFO   gTransCodeInfo[MAX_NUM_OF_TRANSCODERS];
#endif /* SHIM_TRANSCODING_FEATURE */

#ifdef SHIM_USBCAM_DEVICE_SUPPORT
extern BOOLEAN SHIM_IsUsbCamPlayback(  XCONNECTION xconn );
#endif

#define TTML_SUBTITLE_DECODER_X "/fifo/pesdatattml"
MDM_DEVICE_PATH mdmDevicePaths[] =
{
/*** DEVICE NAME STRING *************** DEVICE (PARENT) GROUP ***/
    {DEMUX_DEVICE_NAME,                 MDM_DEVICE_UNKNOWN}, /*0*/
    {TS_CHANNEL,                        MDM_DEVICE_DEMUX},/*1*/
    {DESCRAMBLER,                       MDM_DEVICE_DEMUX},/*2*/
    {SECT_FILTER,                       MDM_DEVICE_DEMUX},/*3*/
    {DSS_FRAME_FILTER,                  MDM_DEVICE_DEMUX},/*4*/
    {ES_FILTER,                         MDM_DEVICE_DEMUX},/*5*/
    {CLOCK_FILTER,                      MDM_DEVICE_DEMUX},/*6*/
    {REMUX,                             MDM_DEVICE_DEMUX},/*7*/
    {DEMUX_INPUT,                       MDM_DEVICE_DEMUX},/*8*/
    {DEMUX_OUTPUT,                      MDM_DEVICE_DEMUX},/*9*/
    {DEMUX_CHUNK_INPUT,                 MDM_DEVICE_DEMUX},/*10*/
    {EMM_FILTER,                        MDM_DEVICE_DEMUX},/*11*/
    {ECM_FILTER,                        MDM_DEVICE_DEMUX},/*12*/
    {CAP_FILTER,                        MDM_DEVICE_DEMUX},/*13*/
    {CWP_FILTER,                        MDM_DEVICE_DEMUX},/*14*/
    {A3_ECM_FILTER,                     MDM_DEVICE_DEMUX},/*15*/
    {ECM_CORRUPTOR,                     MDM_DEVICE_DEMUX},/*16*/
    {RASP,                              MDM_DEVICE_DEMUX},/*17*/
    {SMART_CARD_DEVICE_NAME,            MDM_DEVICE_UNKNOWN},/*18*/
    {SECONDARY_SCRAMBLING_CHANNEL,      MDM_DEVICE_SECONDARY_SCRAMBLING_GROUP},/*19*/
    {VIDEO_DECODER_DEVICE_X,            MDM_DEVICE_UNKNOWN},/*20*/
    {AUDIO_DECODER_DEVICE_X,            MDM_DEVICE_UNKNOWN},/*21*/
    {CLOCKSYNC_DEVICE_X,                MDM_DEVICE_UNKNOWN},/*22*/
    {AV_CHIP,                           MDM_DEVICE_UNKNOWN},/*23*/
    {IP_FRONT_END,		                MDM_DEVICE_UNKNOWN},/*24*/
    {IP_DATAGRAM,		                MDM_DEVICE_UNKNOWN},/*25*/
    {SECONDARY_SCRAMBLING_DEVICE_NAME,  MDM_DEVICE_UNKNOWN},/*26*/
    {VIDEO_ENCODER_DEVICE_X,   MDM_DEVICE_UNKNOWN},/*27*/
    {AUDIO_ENCODER_DEVICE_X,   MDM_DEVICE_UNKNOWN},/*28*/
    {MUXER_DEVICE_X,   MDM_DEVICE_UNKNOWN},/*29*/
    {TRANSCODE_OUTPUT_DEVICE_X,   MDM_DEVICE_UNKNOWN},/*30*/
    {TTML_SUBTITLE_DECODER_X,   MDM_DEVICE_UNKNOWN},/*31*/
    {DVBCI_CONTROLLER_DEVICE,   MDM_DEVICE_UNKNOWN}/*32*/

};
#define GET_MDM_DEVICE(deviceType) &mdmDevicePaths[deviceType - 1];
static int shim_get_device_id(XCONNECTION xconn,DEVICE_NO device_id, MDM_DEVICE_TYPE device_type);
HDI_STATUS dmx_IsESFilterRunning(DEVICE_NO  demux_no,
                                 UBYTE      decoder,
                                 bool       *pbIsESFilterRunning);
extern HDI_STATUS dmx_es_filter_get_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS *pcons_run_status);
extern HDI_STATUS dmx_es_filter_set_consumers_run_status(SHIM_DMX_ESFILTER *filter, SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status);
extern void shim_dmx_write_pes_fifo(void);
extern void SHIM_FreePesFilterBuffer(SHIM_DMX_ESFILTER   *pes_filter);
extern SHIM_HDI2MS_SESSION_INFO* MapxConnectionToHdi2MsSession(XCONNECTION xconnection);

#ifdef SHIM_TRANSCODING_FEATURE
extern int  SHIM_GetTranscoderNumber(XCONNECTION xconn);
#endif

static int shim_get_device_name(XCONNECTION xconn,DEVICE_NO device_no,MDM_DEVICE_TYPE deviceType, char *deviceNameBuf)
{
    char *p_deviceNameBuf = deviceNameBuf;
    int device_id = 0;
	MDM_DEVICE_PATH *mdmDevice = GET_MDM_DEVICE(deviceType);

	PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"Deivce Type :%d",deviceType);

    if (
        (mdmDevice->groupDeviceType == MDM_DEVICE_UNKNOWN) ||
        ((p_deviceNameBuf += shim_get_device_name(xconn,device_no, mdmDevice->groupDeviceType, p_deviceNameBuf)) != deviceNameBuf)
    )
    {
        device_id = shim_get_device_id(xconn,device_no, deviceType);
        p_deviceNameBuf += sprintf(p_deviceNameBuf, device_id >= 0 ? "%s%d" : "%s", mdmDevice->deviceName, device_id);
    }

	DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT,"");

    return (device_id == INVALID_DEVICE_ID ? 0 : p_deviceNameBuf - deviceNameBuf);
}

static int shim_get_device_id(XCONNECTION xconn,DEVICE_NO device_id, MDM_DEVICE_TYPE device_type)
{
    int phy_dev_id;
    int tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL *tschannel = NULL;
    CONSUMER_DEV_TYPE   x_cons_type = 0;

#ifdef PVR_SUPPORTED
    SHIM_DMX_REMUX *remuxDev = NULL;
    SHIM_DMX_OUPUT_DEVICE *output_device = NULL;
    SHIM_RASP_DEVICE *rasp_device = NULL;
    int remux_no = SHIM_INVALID_REMUX_ID;
#endif

/* BEGIN_IRIS_CLIENT */
/* PURPOSE: In case of demux sharing supported where consumer device
 *          type might be changed by sharing xconnection while sharing resources
 *          hence overwrite ts channel consumer type i.e x_cons_type by query
 *          from core by resolving xconnection
 */
#if defined(SHIM_CONFIG_DEMUX_SHARING_SUPPORT) && ( defined(FEATURE_DAI_SDK) || defined(IRIS_CLIENT) )
    DEVICE_NO           device_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    DEVICE_NO           x_cons_dev_no;
    HDI_STATUS          retval = OK;
#endif /* (SHIM_CONFIG_DEMUX_SHARING_SUPPORT) && (defined(FEATURE_DAI_SDK) || defined(IRIS_CLIENT))*/
/* END_IRIS_CLIENT */


    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"Device Type : %d, Device no = %d",device_type,device_id );

    VALIDATE_DMX_TSCHANNEL_NO(device_id);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_id, tschannel_no, dmx_group_no);

    phy_dev_id = shim_vdmx[dmx_group_no].demux_phys_id;
    tschannel = (shim_vdmx[dmx_group_no].ts_channel + tschannel_no);

    if ((device_type == MDM_DEVICE_DEMUX_REMUX) || (device_type == MDM_DEVICE_DEMUX_OUTPUT) || (device_type == MDM_DEVICE_DEMUX_RASP))
    {
#ifdef PVR_SUPPORTED

        remux_no = shim_vdmx[dmx_group_no].ts_channel[tschannel_no].remux_no;


        if (SHIM_INVALID_REMUX_ID == remux_no)
        {
            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"Invalid Remux Id: %d for TSChannel :%d and Demux Group :%d",remux_no,tschannel_no,dmx_group_no);
            return INVALID_DEVICE_ID;
        }

        VALIDATE_DMX_REMUX_NO(dmx_group_no,remux_no);
        PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"Formulated Remux No : %d", remux_no);
        remuxDev = shim_vdmx[dmx_group_no].remux_data + remux_no;
        output_device = shim_vdmx[dmx_group_no].output_device + remux_no;
        rasp_device = shim_vdmx[dmx_group_no].rasp_device + remux_no;
#endif
    }

    x_cons_type = tschannel->cons_type;
/* BEGIN_IRIS_CLIENT */
/* PURPOSE: In case of demux sharing supported where consumer device
    *          type might be changed by sharing xconnection while sharing resources
    *          hence overwrite ts channel consumer type i.e x_cons_type by quriy
    *          from core by resolving xconnection
    */
#if defined(SHIM_CONFIG_DEMUX_SHARING_SUPPORT) && ( defined(FEATURE_DAI_SDK) || defined(IRIS_CLIENT) )
    retval = COREResolveXconnectionXt(xconn, &device_no, &x_prod_type,
                                      &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,SHIM_LOG_ERROR,"COREResolveXconnectionXt failed %u", retval);
    }
#endif /* (SHIM_CONFIG_DEMUX_SHARING_SUPPORT) &&  ( defined(FEATURE_DAI_SDK) || defined(IRIS_CLIENT) ) */
/* END_IRIS_CLIENT */

    switch(device_type)
    {
        case MDM_DEVICE_DEMUX:
	        device_id =	phy_dev_id;
            break;

        case MDM_DEVICE_DEMUX_TS_CHANNEL:
            device_id = tschannel->tschannel_phys_id;
            break;

        /* - removed
        case MDM_DEVICE_DEMUX_TPID_FILTER:
        */

        case MDM_DEVICE_DEMUX_DESCRAMBLER:
        case MDM_DEVICE_DEMUX_SECTION_FILTER:
        case MDM_DEVICE_DEMUX_FRAME_FILTER:
        case MDM_DEVICE_DEMUX_ELEMENTARY_FILTER:
        case MDM_DEVICE_DEMUX_ECM_FILTER:
        case MDM_DEVICE_DEMUX_EMM_FILTER:
        case MDM_DEVICE_DEMUX_CAP_FILTER:
        case MDM_DEVICE_DEMUX_CWP_FILTER:
        case MDM_DEVICE_DEMUX_A3_ECM_FILTER:
        case MDM_DEVICE_DEMUX_ECM_CORRUPTOR:
        case MDM_DEVICE_AVCHIP:
            device_id = UNNUMBERED_DEVICE;
            break;

        case MDM_DEVICE_DEMUX_CLOCK_FILTER:
            device_id = phy_dev_id;
            break;

        case MDM_DEVICE_DEMUX_REMUX:

#ifdef PVR_SUPPORTED
            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"Remux %d",remuxDev->phy_remux_id);
            device_id = remuxDev->phy_remux_id;
#else
            device_id = INVALID_DEVICE_ID;
#endif
            break;

        case MDM_DEVICE_DEMUX_INPUT:
	        /*Not used any more*/
            break;

        case MDM_DEVICE_DEMUX_OUTPUT:
#ifdef PVR_SUPPORTED
            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"Demux Output %d",output_device->output_device_phys_id);
            device_id = output_device->output_device_phys_id;
#else
            device_id = INVALID_DEVICE_ID;
#endif
            break;

        case MDM_DEVICE_DEMUX_RASP:
#ifdef PVR_SUPPORTED
            device_id = rasp_device->rasp_phys_id;
#else
            device_id = INVALID_DEVICE_ID;
#endif
            break;

        case MDM_DEVICE_SECONDARY_SCRAMBLING:
            device_id = phy_dev_id;
            break;

        case MDM_DEVICE_DEMUX_CHUNK_INPUT:
            /*assigining the chunk input phy id which is currenlty connected to the tschannel,
             * Note: if multiple chunkinputs are attached to the same tschannel this logic needs to be revisited
             */
            device_id = tschannel->chunk_input_hw_id;
            break;

        case MDM_DEVICE_SMART_CARD:
            device_id = phy_dev_id;
            break;

        case MDM_DEVICE_VIDEO_DECODER:
			device_id = ((tschannel != NULL) && ((x_cons_type == CDT_DECODER) ||(x_cons_type ==CDT_DECODER_TO_DRM_TO_NETWORK)||(x_cons_type ==CDT_DECODER_TO_DRM_TO_FILE))) ? gSHIMDecoderContext[tschannel->cons_device				].decoderContext.VideoDecoderNr : INVALID_DEVICE_ID;
			PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"video Device Id : %d",device_id);
			break;
        case MDM_DEVICE_AUDIO_DECODER:
			device_id = ((tschannel != NULL) && ((x_cons_type == CDT_DECODER) ||(x_cons_type ==CDT_DECODER_TO_DRM_TO_NETWORK)||(x_cons_type ==CDT_DECODER_TO_DRM_TO_FILE))) ? gSHIMDecoderContext[tschannel->cons_device				].decoderContext.AudioDecoderNr : INVALID_DEVICE_ID;
			PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"audio Device Id : %d",device_id);
			break;
        case MDM_DEVICE_CLOCK_SYNC:
            device_id = ((tschannel != NULL) && ((x_cons_type == CDT_DECODER) ||(x_cons_type ==CDT_DECODER_TO_DRM_TO_NETWORK)||(x_cons_type ==CDT_DECODER_TO_DRM_TO_FILE))) ? gSHIMDecoderContext[tschannel->cons_device].ClockSyncDeviceNr : INVALID_DEVICE_ID;
			PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"clocksync Device Id : %d",device_id);
            break;

        case MDM_DEVICE_TTML_SUBTITLE_DECODER:
            device_id = 0;
            break;

    	case MDM_DEVICE_IP_FRONTEND:
    	case MDM_DEVICE_IP_DGREADER:
    		device_id = 0;
         break;
         case MDM_DEVICE_DVBCI_CONTROLLER:
            device_id = 0;
          break;

#ifdef SHIM_TRANSCODING_FEATURE
     case MDM_DEVICE_MUXER:
         {
            int transcoder;

            transcoder = SHIM_GetTranscoderNumber(xconn);
           device_id =  gTransCodeInfo[transcoder].muxer;
        }
         break;
     case MDM_DEVICE_TRANSCODE_OUTPUT_BUFFER:
          {
            int transcoder;

            transcoder = SHIM_GetTranscoderNumber(xconn);
           device_id =  gTransCodeInfo[transcoder].transcodeoutputbuffer;
       }
         break;
     case MDM_DEVICE_VIDEO_ENCODER:
         {
            int transcoder;

            transcoder = SHIM_GetTranscoderNumber(xconn);
           device_id =  gTransCodeInfo[transcoder].videoencoder;
        }
          break;
     case MDM_DEVICE_AUDIO_ENCODER:
         {
            int transcoder;

            transcoder = SHIM_GetTranscoderNumber(xconn);
           device_id =  gTransCodeInfo[transcoder].audioencoder;
        }
    	break;
#endif /* SHIM_TRANSCODING_FEATURE */
        default:
            device_id = INVALID_DEVICE_ID;
            break;
    }

    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT,"Device Id : %d",device_id);
    return device_id;
}

int iMDM_DEVICE_OpenTtmlDevice(void)
{
    int fd;
    OpenTtmlDevice(&fd);
    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT,"TTMLDevice fd : %d",fd);
    return fd;
}

int iMDM_DEVICE_ResolveName ( uint32_t h_media_connection, MDM_DEVICE_TYPE device_type, char *device_name)
{
    int status = NOT_OK;
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bool bIsUsbCamPlay;
#endif

    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;


    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"XConnection : %d, Device Type :%d",h_media_connection, device_type);
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bIsUsbCamPlay = SHIM_IsUsbCamPlayback(h_media_connection);
#endif
    hdi2ms_session_information = MapxConnectionToHdi2MsSession(h_media_connection);

    if ((device_name != NULL) && (device_type != MDM_DEVICE_UNKNOWN) && (device_type < MDM_DEVICE_LAST))
    {
        if(hdi2ms_session_information == NULL)
        {
            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"MapxConnectionToHdi2MsSession failed for xconn %d",h_media_connection);
    	    return NOT_OK;
        }
	else
	{
                DEVICE_NO demux;

                /* BEGIN_IRIS_LIVE_SWTSP */
                /* PURPOSE: To switch swtsp playback demux for iris service */
#if defined (IRIS_LIVE_SWTSP) || defined (SHIM_ENABLE_DAI_SDK_SWTSP)
                if( (device_type == MDM_DEVICE_DEMUX_CHUNK_INPUT ) && (XCIsLiveSubstitutionAvailable (h_media_connection)))
                {
                    /* chunkinput device is attached to the playback demux for live via SWTSP */
                    demux = SHIM_GetReservedDemuxForLiveViaSWTSP();
                }
                else
#endif
                /* END_IRIS_LIVE_SWTSP */
            {
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
                if((device_type == MDM_DEVICE_DEMUX_CHUNK_INPUT)&&(bIsUsbCamPlay == TRUE))
                {
                    demux = hdi2ms_session_information->device_info.demux_usbcamplayback;
                }
                else
#endif
                {
                    demux = hdi2ms_session_information->device_info.demux;
                }
            }
	        if (shim_get_device_name(h_media_connection,demux, device_type, device_name) == 0)
	        {
	            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"iMDM_DEVICE_ResolveName(): failed to resolve device name for device %d, xconnection 0x%x",
	                device_type, h_media_connection);
	        }
	        else
	        {
	            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"iMDM_DEVICE_ResolveName(): resolved device name \"%s\" for device %d on xconnection 0x%x",
	                device_name, device_type, h_media_connection);
	            status = OK;
	        }
	    }
    }

    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"iMDM_DEVICE_ResolveName(): resolved device name \"%s\" for device type %d on xconnection 0x%x",
	                device_name, device_type, h_media_connection);

    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT,"Status  :%d",status);
    return status;
}

/* BEGIN_IRIS_LIVE */
/* PURPOSE: Get device name using xonnection and type  */
#if defined (FEATURE_DAI_SDK) || defined (IRIS_LIVE)
/******************************************************************************
 * Function    : iMDM_DEVICE_ResolveNameByXcon
 * Description : This API allows clients to query the unique name of device by
 *               xconnection and device type.
 *               Note: This API is similar to iMDM_DEVICE_ResolveName with the
 *               difference being this API is not dependent on MS so it can be
 *               used on any xconnection. So iMDM_DEVICE_ResolveName should be
 *               used from mediastreamer and this API from other clients.
 *
 * Inputs      : h_media_connection - xconnection number
 *               device_type - device type to get name for
 *
 * Ouputs      : device_name - full path name of device
 *
 * Returns     : OK on Success
 *               NOT_OK on other failures
 ******************************************************************************/
int iMDM_DEVICE_ResolveNameByXcon(uint32_t h_media_connection,
                                  MDM_DEVICE_TYPE device_type,
                                  char *device_name)
{
    int                 ret_status = NOT_OK;
    HDI_STATUS          call_stat = NOT_OK;
    DEVICE_NO           vdemux_no = INVALID_VDEMUX_ID;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;

    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_FUNCTION_ENTRY,
            "XConnection %u, Device Type %d", h_media_connection, device_type);

#if defined (IRIS_LIVE_SWTSP) || defined (SHIM_ENABLE_DAI_SDK_SWTSP)
    if ((device_type == MDM_DEVICE_DEMUX_CHUNK_INPUT) &&
        (XCIsLiveSubstitutionAvailable (h_media_connection)))
    {
        /* chunkinput device is attached to the playback demux for live via SWTSP */
        vdemux_no = SHIM_GetReservedDemuxForLiveViaSWTSP();
    }
    else
#endif
    {
        call_stat = COREResolveXconnectionXt(h_media_connection, &vdemux_no,
                                             &x_prod_type, &x_prod_dev_no,
                                             &x_cons_type, &x_cons_dev_no);
        if (call_stat != OK)
        {
            DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_ERROR,
                      "COREResolveXconnectionXt returned %u", call_stat);
            return NOT_OK;
        }
    }

    if (MDM_DEVICE_AUDIO_DECODER == device_type)
    {
        if (IsPidSet(vdemux_no, AUDIO_DECODER) != TRUE)
        {
            DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_ERROR, "Audio Pids not set");
            return NO_PID;
        }
    }

    if (MDM_DEVICE_VIDEO_DECODER == device_type)
    {
        if (IsPidSet(vdemux_no, VIDEO_DECODER) != TRUE)
        {
            DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_ERROR, "Video Pids not set");
            return NO_PID;
        }
    }

    if (shim_get_device_name(h_media_connection, vdemux_no, device_type, device_name) == 0)
    {
        PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_ERROR,
                "iMDM_DEVICE_ResolveNameByXcon(): failed for device_type %d, xconnection %u",
                device_type, h_media_connection);
    }
    else
    {
        PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_DEBUG_MSG,
                "iMDM_DEVICE_ResolveNameByXcon(): resolved device name \"%s\" for "
                "device_type %d on xconnection 0x%x",
                device_name, device_type, h_media_connection);
        ret_status = OK;
    }

    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_FUNCTION_EXIT,"ret_status: %d", ret_status);
    return ret_status;
}
#endif /* FEATURE_DAI_SDK | IRIS_LIVE */
/* END_IRIS_LIVE */

/* BEGIN_IRIS_DATA_VIA_REMUX */
/* PURPOSE: Get device name using xonnection, demux number and type  */
#ifdef IRIS_DATA_VIA_REMUX
/******************************************************************************
 * Function    : iMDM_DEVICE_ResolveNameForSCD
 * Description : This API allows clients to query the unique name of device by
 *               xconnection and device type.
 *               Note: This API is similar to iMDM_DEVICE_ResolveName with the
 *               difference being this API is not dependent on MS so it can be
 *               used on any xconnection along with demux number.
 *               So iMDM_DEVICE_ResolveName should be used from mediastreamer
 *               and this API from other clients.
 *
 * Inputs      : h_media_connection - xconnection number
 *               device_type - device type to get name for
 *               vdemux_no   - demux number
 *
 * Ouputs      : device_name - full path name of device
 *
 * Returns     : OK on Success
 *               NOT_OK on other failures
 ******************************************************************************/
int iMDM_DEVICE_ResolveNameForSCD(uint32_t h_media_connection,
                                  DEVICE_NO           vdemux_no,
                                  MDM_DEVICE_TYPE device_type,
                                  char *device_name)
{
    int                 ret_status = NOT_OK;

    if (shim_get_device_name(h_media_connection, vdemux_no, device_type, device_name) == 0)
    {
        PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_ERROR,
                "iMDM_DEVICE_ResolveNameForSCD(): failed for device_type %d, xconnection %u",
                device_type, h_media_connection);
    }
    else
    {
        PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_DEBUG_MSG,
                "iMDM_DEVICE_ResolveNameForSCD(): resolved device name \"%s\" for "
                "device_type %d on xconnection 0x%x",
                device_name, device_type, h_media_connection);
        ret_status = OK;
    }

    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS, LOG_FUNCTION_EXIT,"ret_status: %d", ret_status);
    return ret_status;
}
#endif
/* END_IRIS_DATA_VIA_REMUX */

int iMDM_DEVICE_ResolveID (uint32_t h_media_connection, MDM_DEVICE_TYPE device_type, uint32_t *device_id)
{
    int status = NOT_OK, id;

    SHIM_HDI2MS_SESSION_INFO* hdi2ms_session_information = NULL;


	PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"");

    if (
        (device_id != NULL) && (device_type != MDM_DEVICE_UNKNOWN) && (device_type < MDM_DEVICE_LAST)
    )
    {

		hdi2ms_session_information = MapxConnectionToHdi2MsSession(h_media_connection);
        if(hdi2ms_session_information == NULL)
        {
            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"MapxConnectionToHdi2MsSession failed for xconn %d ",h_media_connection);
    	    return NOT_OK;
        }
        if ((id = shim_get_device_id(h_media_connection,hdi2ms_session_information->device_info.demux, device_type)) > -1)
        {
            *device_id = (uint32_t)id;
            status = OK;
            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_DEBUG_MSG,"iMDM_DEVICE_ResolveID(): succeeded at resolving device id %d, xconnection 0x%x -> %d",
                device_type, h_media_connection, *device_id);
        }
        else
        {
            PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"iMDM_DEVICE_ResolveID(): failed to resolve device id for device type %d on xconnection %x",
                device_type, h_media_connection);
        }
    }

    PVR_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT,"Status : %d",status);
    return status;
}


int Demux_StartStopVideoElementryFilter(XCONNECTION xconn, unsigned char mode)
{
    int                 tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;
    SHIM_DMX_TPID_FILTER *tpidfilter=NULL;
    SHIM_DMX_ESFILTER    *es_filter=NULL;
	HDI_STATUS retval=OK;
	DEVICE_NO           demux_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    UBYTE               err;
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bool bIsUsbCamPlay;
#endif
#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) && defined(DEMUX_PES_INJECTION_SUPPORT)
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif/*SHIM_IP_HTTP_NONTS_PLAYBACK && (DEMUX_PES_INJECTION_SUPPORT) */

	DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"[NONTS_SECURE] Xconnection  :%d, start  :%d", xconn, mode);
	retval = COREResolveXconnectionXt(xconn, &demux_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
	if(retval != OK)
    {
	     DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"COREResolveXconnectionXt returned %u", retval);
	     return  NOT_OK;
	}
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bIsUsbCamPlay = SHIM_IsUsbCamPlayback(xconn);
    if (bIsUsbCamPlay == TRUE)
    {
        retval = CoreResolveDemuxUsbCam(xconn, &demux_no);
        if(retval != OK)
        {
             DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"CoreResolveDemuxUsbCam returned %u", retval);
             return  NOT_OK;
        }
    }
#endif
    /* BEGIN_IRIS_LIVE_SWTSP */
    /* PURPOSE: To switch swtsp playback demux for iris service */
#if defined (IRIS_LIVE_SWTSP) || defined (SHIM_ENABLE_DAI_SDK_SWTSP)
     if(XCIsLiveSubstitutionAvailable (xconn))
     {
         /* video elementry filter attached to the playback demux for live via SWTSP */
         demux_no = SHIM_GetReservedDemuxForLiveViaSWTSP();
     }
#endif /* IRIS_LIVE_SWTSP || SHIM_ENABLE_DAI_SDK_SWTSP */
    /* END_IRIS_LIVE_SWTSP */

    VALIDATE_DMX_TSCHANNEL_NO(demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

        OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
      DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
      OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
      return OK;
    }

#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) && defined(DEMUX_PES_INJECTION_SUPPORT)
    retval =  COREGetProducerDevInfo(
                        xconn,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconn %d",xconn);
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    if ((prod_dev_type == PDT_MEMORYFRONTEND)
		&& (prod_sub_type == PRODUCER_DEV_SUB_TYPE_NONTS
			|| prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
			|| prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_MSS_VOD))
    {
	    es_filter = shim_vdmx[dmx_group_no].es_filter_data;
	    retval = dmx_tschannel_get_esFilter_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER, -1, &es_filter);

	    if(retval != OK)
	    {
	       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esFilter_of_consumer_filter() FAILED");
	    }

	    if(es_filter)
	    {
		OSSemPend(tschannel->es_sem, 0, &err);
		retval = dmx_es_filter_start_stop_filter(es_filter, mode);

		if(retval != OK)
		{
			DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_esfilter_start_stop_filter FAILED mode %d",mode);
		}

		OSSemPost(tschannel->es_sem);
	    }
	    else
	    {
	       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Video ES filter found to start/stop (%d)", mode);
	    }
    }
    else
#endif/*SHIM_IP_HTTP_NONTS_PLAYBACK && (DEMUX_PES_INJECTION_SUPPORT) */
    {
	    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
	    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER, -1, &tpidfilter);

	    if(retval != OK)
	    {
	       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
	    }

	    if(tpidfilter)
	    {
		    OSSemPend(tschannel->es_sem, 0, &err);

		      retval = dmx_tpid_get_opened_es_filter(tpidfilter, &es_filter);
		      if(retval != OK)
		      {
		        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
		      }
		      else
		      {
                  retval = dmx_es_filter_start_stop_filter(es_filter, mode);
                  if(retval != OK)
                  {
                      DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_esfilter_start_stop_filter FAILED mode %d",mode);
                  }
              }
             OSSemPost(tschannel->es_sem);
         }
         else
         {
             DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Video ES filter found to start/stop (%d)", mode);
         }
    }

          OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    return retval;
}

int Demux_StartStopAudioElementryFilter(XCONNECTION xconn, unsigned char mode)
{
    int                 tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL  *tschannel = NULL;
    SHIM_DMX_TPID_FILTER *tpidfilter=NULL;
    SHIM_DMX_ESFILTER    *es_filter=NULL;
    HDI_STATUS retval=OK;
    DEVICE_NO           demux_no;
    PRODUCER_DEV_TYPE   x_prod_type;
    DEVICE_NO           x_prod_dev_no;
    CONSUMER_DEV_TYPE   x_cons_type;
    DEVICE_NO           x_cons_dev_no;
    UBYTE               err;
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bool bIsUsbCamPlay;
#endif
#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) && defined(DEMUX_PES_INJECTION_SUPPORT)
    PRODUCER_DEV_TYPE prod_dev_type;
    PRODUCER_DEV_SUB_TYPE prod_sub_type;
#endif/*SHIM_IP_HTTP_NONTS_PLAYBACK && (DEMUX_PES_INJECTION_SUPPORT) */

    DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"Xconnection  :%d, start  :%d",xconn,mode);
    retval = COREResolveXconnectionXt(xconn, &demux_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }
#ifdef SHIM_USBCAM_DEVICE_SUPPORT
    bIsUsbCamPlay = SHIM_IsUsbCamPlayback(xconn);
    if (bIsUsbCamPlay == TRUE)
    {
        retval = CoreResolveDemuxUsbCam(xconn, &demux_no);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"CoreResolveDemuxUsbCam returned %u", retval);
            return  NOT_OK;
        }
    }
#endif
    /* BEGIN_IRIS_LIVE_SWTSP */
    /* PURPOSE: To switch swtsp playback demux for iris service */
#if defined (IRIS_LIVE_SWTSP) || defined (SHIM_ENABLE_DAI_SDK_SWTSP)
    if(XCIsLiveSubstitutionAvailable (xconn))
    {
        /* audio elementry filter attached to the playback demux for live via SWTSP */
        demux_no = SHIM_GetReservedDemuxForLiveViaSWTSP();
    }
#endif /* IRIS_LIVE_SWTSP | SHIM_ENABLE_DAI_SDK_SWTSP */
    /* END_IRIS_LIVE_SWTSP */

    VALIDATE_DMX_TSCHANNEL_NO(demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    if(!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);
    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
      DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
      //arun
      OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
      return OK;
    }

#if defined(SHIM_IP_HTTP_NONTS_PLAYBACK) && defined(DEMUX_PES_INJECTION_SUPPORT)
    retval =  COREGetProducerDevInfo(
                        xconn,
                        &prod_dev_type,
                        &prod_sub_type);

    if (OK != retval )
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL,DMX_ERR," COREGetProducerDevInfo failed xconn %d",xconn);
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;    	/*OK?*/
    }

    if ((prod_dev_type == PDT_MEMORYFRONTEND) &&
		(prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS
		   || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_NONTS_SECURE
		   || prod_sub_type ==  PRODUCER_DEV_SUB_TYPE_MSS_VOD))
    {
	    es_filter = shim_vdmx[dmx_group_no].es_filter_data;
	    retval = dmx_tschannel_get_esFilter_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER, -1, &es_filter);

	    if(retval != OK)
	    {
	       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esFilter_of_consumer_filter() FAILED");
	    }

	    if(es_filter)
	    {
		OSSemPend(tschannel->es_sem, 0, &err);
		retval = dmx_es_filter_start_stop_filter(es_filter, mode);

		if(retval != OK)
		{
			DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_esfilter_start_stop_filter FAILED mode %d",mode);
		}

		OSSemPost(tschannel->es_sem);
	    }
	    else
	    {
	       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Video ES filter found to start/stop (%d)", mode);
	    }
    }
    else
#endif/*SHIM_IP_HTTP_NONTS_PLAYBACK && (DEMUX_PES_INJECTION_SUPPORT) */
    {
	    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
	    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER, -1, &tpidfilter);
	    if(retval != OK)
	    {
	       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
	    }
	    if(tpidfilter)
	    {
	    OSSemPend(tschannel->es_sem, 0, &err);

	      retval = dmx_tpid_get_opened_es_filter(tpidfilter, &es_filter);
	      if(retval != OK)
	      {
	        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
	      }
	      else
	      {
              retval = dmx_es_filter_start_stop_filter(es_filter, mode);
              if(retval != OK)
              {
                  DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_esfilter_start_stop_filter FAILED mode %d",mode);
              }
          }
              OSSemPost(tschannel->es_sem);
          }
          else
          {
              DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Audio ES filter found to start/stop (%d)", mode);
          }
    }
      OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
    return retval;
}

HDI_STATUS dmx_IsESFilterRunning(DEVICE_NO demux_no,UBYTE decoder, bool *pbIsESFilterRunning)
{

    HDI_STATUS            status = OK, retval;

    int                   dmx_group_no=-1, tschannel_no=-1;
    SHIM_DMX_TSCHANNEL                  *tschannel=NULL;
    SHIM_DMX_TPID_FILTER                  *tpidfilter=NULL;
    SHIM_DMX_ESFILTER                  *es_filter=NULL;
    SHIM_DMX_FILTER_CONSUMER_TYPE  filter_cons_type;
    SHIM_DMX_FILTER_STATE  filter_state;


    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "vdemux_id    = %d", demux_no);

    VALIDATE_DMX_TSCHANNEL_NO(demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    if(decoder == VIDEO_DECODER)
    {
      filter_cons_type = SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER;
    }
    else
    {
      filter_cons_type = SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER;
    }
    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &tschannel);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
    }
    tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, filter_cons_type, -1,&tpidfilter);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_tpid_of_consumer_filter() FAILED");
    }
    retval = dmx_tpid_get_opened_es_filter(tpidfilter,&es_filter);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
    }
    retval = dmx_es_filter_get_state(es_filter, &filter_state);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_get_state() FAILED");
    }
    if(retval == OK)
    {
        if(filter_state == SHIM_DMX_FILTER_RUNNING)
        {
            *pbIsESFilterRunning = TRUE ;
        }
        else if (filter_state == SHIM_DMX_FILTER_STOPPED)
        {
            *pbIsESFilterRunning = FALSE;
        }
        else
        {
            *pbIsESFilterRunning = FALSE;
            status = NOT_OK;
        }
    }
    else
    {
      status = NOT_OK;
    }

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "Returning %d", status);
    return status ;
}

/******************************************************************************
 * Function    :  DemuxStartStopTtxtFilter
 * Description :  This api will be called from the HDI_SetTeletextMode to set the teletext on or off
 *                     From SHIM point of view SHIM will be the consumer when this api is called.
 *                     And the VBI insertion will start happening.
 * Inputs      :  BOOLEAN control
 *
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS  DemuxStartStopTtxtFilter(BOOLEAN control)
{
    SHIM_DMX_ESFILTER *es_filter;
    int device_no = 0,tschannel_no = 0,dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*tschannel=NULL;
    SHIM_DMX_TPID_FILTER                  *tpidfilter=NULL;
    UBYTE os_err;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS  cons_run_status   = SHIM_DMX_ESFILTER_CONSUMER_NOT_RUNNING;
    SHIM_DMX_FILTER_STATE filter_state = SHIM_DMX_FILTER_CLOSED;
    HDI_STATUS            status = OK, retval;


    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_NTRY, "control    = %d", control);

    if ( SHIM_INVALID_TTXT_DEVICE_NO == gttxt_deviceno )
    {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Teletext PID is not set for Demux");
        return NO_PID;
    }
    device_no = gttxt_deviceno;

    VALIDATE_DMX_TSCHANNEL_NO(device_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

    do
    {
        retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
              status = NOT_OK;
            break;
        }

        /* BEGIN_IRIS_LIVE_SWTSP */
        /* PURPOSE: To switch to playback ts channel for iris swtsp live  */
#ifdef IRIS_LIVE_SWTSP
        SHIM_Iris_GetPlaybackTschannel(tschannel->xconn, &tschannel);
#endif /* IRIS_LIVE_SWTSP */
        /* END_IRIS_LIVE_SWTSP */

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
        if (XCIsLiveSubstitutionAvailable (tschannel->xconn))
        {
            /* Reset the value here and retrieve again using playback ts channel */
            tschannel_no = 0;
            dmx_group_no = 0;
            tschannel    = NULL;

            device_no = SHIM_GetReservedDemuxForLiveViaSWTSP();

            /* Validate the retrieve the tschannel ptr again using playback ts channel no */
            VALIDATE_DMX_TSCHANNEL_NO(device_no);
            DMX_MAIN_FORMULATE_TSCHANNEL_NO(device_no, tschannel_no, dmx_group_no);

            status = dmx_tschannel_get_instance(dmx_group_no, tschannel_no,&tschannel);
            if(status != OK)
            {
                DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
                break;
            }
        }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

        tpidfilter = (void *)shim_vdmx[dmx_group_no].tpid_data;
        retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_MW_SHIM, -1, &tpidfilter);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TPID, DMX_ERR, "dmx_tschannel_get_tpid_of_consumer_filter() FAILED");
              status = NOT_OK;
           break;
        }
        retval = dmx_tpid_get_opened_es_filter(tpidfilter, &es_filter);
        if(retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
              status = NOT_OK;
        break;
        }

        OSSemPend(tschannel->es_sem, 0, &os_err);

            if (os_err!=OS_NO_ERR)
            {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR,"Failed to acquire the semaphore for tschannel ");
                    status = NOT_OK;
                break;
            }

        retval = dmx_es_filter_get_consumers_run_status(es_filter,&cons_run_status);
        if ( OK != retval )
        {
              DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR,"Failed to get the consumer run status");
        }

        if(control == false)
        {
            if( cons_run_status & SHIM_DMX_ESFILTER_CONSUMER_CORE_RUNNING )
            {
                cons_run_status &= ( ~SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING);
                retval = dmx_es_filter_set_consumers_run_status(es_filter, cons_run_status);
                if ( OK != retval )
                {
                        DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR,"Failed to set the consumer run status");
                }
            }
            else
            {
                retval = dmx_es_filter_get_state(es_filter, &filter_state);
                if(retval != OK)
                {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_get_state() FAILED");
                      status = NOT_OK;
                      break;
                }

               if(filter_state == SHIM_DMX_FILTER_RUNNING)
               {
                   status = dmx_es_filter_start_stop_filter(es_filter, 0);
                   if( OK == status  )
                   {
                        shim_dmx_write_pes_fifo();

                              SHIM_FreePesFilterBuffer(es_filter );
                             DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG,"Flushed PES buffer for ttxt");

                        cons_run_status &= ( ~SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING);
                          retval = dmx_es_filter_set_consumers_run_status(es_filter, cons_run_status);
                        if ( OK != retval )
                        {
                                DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR,"Failed to set the consumer run status");
                        }
                    }
                   else
                   {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_start_stop_filter() FAILED");
                   }
              }
              else
              {
                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Already stopped");
              }
            }
        }
        else
        {
              retval = dmx_es_filter_get_state(es_filter, &filter_state);
              if(retval != OK)
              {
                      DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_get_state() FAILED");
                      status = NOT_OK;
                      break;
              }
            if(filter_state == SHIM_DMX_FILTER_STOPPED)
            {
                status = dmx_es_filter_start_stop_filter(es_filter, 1);
               if( OK == status  )
               {
                shim_dmx_write_pes_fifo();
                cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING;
                 retval = dmx_es_filter_set_consumers_run_status(es_filter, cons_run_status);
                    if ( OK != retval )
                    {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR,"Failed to set the consumer run status");
                    }

                }
               else
               {
                        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_start_stop_filter() FAILED");
               }
            }
            else
            {
                cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_SHIM_RUNNING;
                 retval = dmx_es_filter_set_consumers_run_status(es_filter, cons_run_status);
                    if ( OK != retval )
                    {
                            DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_ERR,"Failed to set the consumer run status");
                    }

                    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "ESFILTER already started");
            }
        }

        os_err = OSSemPost(tschannel->es_sem);
        if(os_err != OS_NO_ERR)
        {
           DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Semaphore posting failed");
           status = NOT_OK;
        }
    }while(0);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER,DMX_XIT, "status    = %d", status);

    return status;
}

#ifdef FEATURE_DAI_SCD
#if !defined (FEATURE_SCD_FROM_REMUX) && !defined (FEATURE_SCD_FROM_LIVE_REMUX)
/******************************************************************************
 * Function    : HDISHIM_DEMUX_OpenConfigEsFilter
 * Description : This API will open and configure an CDI elementaryfilter device
 *               instance in buffer output mode with provided params and returns
 *               the posix fd of the esfilter device.
 *               This API is intended to be used by CDI aware clients for which
 *               HDIConfigurePesFilterXt is not suitable.
 *
 * Inputs      : xconnection - xconnection no
 *               p_esfilter_params - params to configure esfilter
 *
 * Ouputs      : p_esfilter_posix_fd - fd of elementary stream filter
 *
 * Returns     : OK on Success
 *               NO_SPACE on failure to set esfilter buffer size
 *               NOT_OK on other failures
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_OpenConfigEsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_ESFILTER_PARAMS *p_esfilter_params,
                                            int *p_esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    SHIM_DMX_ESFILTER*    p_esfilter = NULL;
    OS_EVENT*             filter_sem;
    ULONG                 tempelemfilterbuffsize = 0u;
#ifdef SHIM_USE_MPEG_PRIVATE_STREAM_TYPE_FOR_SCD
    uint32_t streamtype = MPEG_PRIVATE_STREAM_TYPE;
#else
    uint32_t streamtype = DEMUX_STREAM_TYPE_UNDEFINED;
#endif /* SHIM_USE_MPEG_PRIVATE_STREAM_TYPE_FOR_SCD */

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_FUNCTION_ENTRY, "XCONN %u, tpid %u, buffer_size %u",
              xconnection, p_esfilter_params->tpid, p_esfilter_params->buffer_size);

    /* initialize to return -1 incase configuration fails */
    *p_esfilter_posix_fd = -1;

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_ERROR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    /* check if enough freespace available in esfilter pool */

    /* If a platform exposes DemuxControlv2 capability, then MaxelemenfilterBuffPoolsize
     * is not provided by drivers and will be set to 0. In those cases, we keep the value
     * of tempelemfilterbuffsize as 0 so the next buffer size check will not fail */
    if (shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize)
    {
        tempelemfilterbuffsize = shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize +
                                        p_esfilter_params->buffer_size;
    }

    /* Only checking is done for elementary buff size capability */
    if (tempelemfilterbuffsize > shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Trying to allocate more elem buff size:%lu Max;%lu",
                  tempelemfilterbuffsize, shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize);
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NO_SPACE;
    }

    /* open the esfilter */
    retval = dmx_es_filter_open(dmx_group_no, &p_esfilter, SHIM_DMX_FILTER_CONSUMER_MW_CDI_CLIENT);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_open() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    /* pes_data_filter_id and filter_qualifier are unused in this usage so set to -1 */
    if (OK != dmx_es_filter_set_filterId_filterQualifier_vdemuxNo(p_esfilter, -1, -1, vdemux_no))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,
                  "dmx_es_filter_set_filterId_filterQualifier_vdemuxNo() FAILED");
        retval = NOT_OK;
    }
    /* set buffer size */
    else if (OK != dmx_es_filter_set_bufSize(p_esfilter, p_esfilter_params->buffer_size))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_esfilter_setBufSize() FAILED");
        retval = NOT_OK;
    }
    /* open configure tpidfilter and attach to esfilter */
    else if (OK != dmx_tpid_open_to_configure_and_attach_filter(dmx_group_no, tschannel_no,
                                                                p_esfilter_params->tpid,
                                                                SHIM_DMX_FILTER_TYPE_ES_FILTER,
                                                                p_esfilter, NULL,
                                                                xconnection))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_open_to_configure_and_attach_filter() FAILED");
        retval = NOT_OK;
    }
    else
    {
        OSSemPend(filter_sem, 0, &err);

        /* Find the newly configured tpid filter instance */
        if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                         p_tschannel,
                                                         p_esfilter->fd,
                                                         &p_tpidfilter))
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
            retval = NOT_OK;
        }
        /* configure the esfilter in buffer output mode */
        else if (OK != dmx_es_filter_set_filter(p_esfilter, streamtype,
                                                DEMUX_ELEMENTARYFILTER_MODE_PES,
                                                "" /*consumer_device_path */))
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_filter FAILED");
            retval = NOT_OK;
        }
        else
        {
            /* esfilter configured successfully, update pool and return esfilter fd */
            shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize +=
                                                        p_esfilter_params->buffer_size;

            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_IMP_MSG,
                      "ESFILTER MaxPoolSize %u, AllocatedPoolSize is %u after allocating %u bytes",
                      shim_vdmx[dmx_group_no].MaxelemenfilterBuffPoolsize,
                      shim_vdmx[dmx_group_no].AllocatedelemenfilterBuffPoolsize,
                      p_esfilter_params->buffer_size);

            *p_esfilter_posix_fd = p_esfilter->fd;
        }

        OSSemPost(filter_sem);
    }

    /* If there is an error, free up allocated resources */
    if (retval != OK)
    {
        /* If tpidfilter is opened, close tpidfilter and esfilter */
        if (NULL != p_tpidfilter)
        {
            OSSemPend(filter_sem, 0, &err);

            if (OK != dmx_tschannel_remove_tpid(p_tschannel, p_tpidfilter->_tpid_id,
                                                SHIM_DMX_FILTER_TYPE_ES_FILTER))
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_remove_tpid() FAILED");
            }

            OSSemPost(filter_sem);

            /* close the tpidfilter (attached esfilter will be closed internally) */
            if (OK != dmx_tpid_close(p_tpidfilter))
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_close() FAILED");
            }
        }
        else
        {
            if (OK != dmx_es_filter_close(p_esfilter, -1))
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_close() FAILED");
            }
        }
    }

    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u, retval %u, esfilter_posix_fd %d",
              xconnection, retval, *p_esfilter_posix_fd);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StartEsFilter
 * Description  : This API will start the elementary filter with given posix file
 *                descriptor and associated xconnection.
 *                This ensures that SHIM is aware of the current device state.
 *                This API is intended to be used by CDI aware clients for which
 *                HDIConfigurePesFilterXt is not suitable.
 *                Client should not be doing any operations such as ioctl/read on
 *                esfilter_fd when calling this API since CDI requires single
 *                threaded access.
 *
 * Precondition : esfilter configured by HDISHIM_DEMUX_OpenConfigEsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                esfilter_posix_fd - posix fd of elementary stream filter
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StartEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    OS_EVENT*             filter_sem;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, esfilter_posix_fd %d",
              xconnection, esfilter_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "COREResolveXconnectionXt returned %u", retval);
        return NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    OSSemPend(filter_sem, 0, &err);

    /* Find the tpidfilter instance associated with esfilter having given fd */
    if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                     p_tschannel,
                                                     esfilter_posix_fd,
                                                     &p_tpidfilter))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
        retval = NOT_OK;
    }
    /* Start the esfilter. Note that dmx_tschannel_find_tpid_by_esfilter_fd returning
       OK means that p_tpidfilter->es_filter should be valid */
    else if (OK != dmx_es_filter_start_stop_filter(p_tpidfilter->es_filter, 1))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_start_stop_filter() FAILED");
        retval = NOT_OK;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "XCONN %u: Started esfilter with posix_fd %d",
                  xconnection, esfilter_posix_fd);

        /* Update consumer run status to add CORE_RUNNING */
        retval = dmx_es_filter_get_consumers_run_status(p_tpidfilter->es_filter,
                                                        &cons_run_status);
        if (OK != retval)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_get_consumers_run_status() FAILED");
        }
        else
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MSG, "current consumers_run_status 0x%X",
                      cons_run_status);

            cons_run_status |= SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING;
            retval = dmx_es_filter_set_consumers_run_status(p_tpidfilter->es_filter,
                                                            cons_run_status);
            if (OK != retval)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_consumers_run_status FAILED");
            }
        }
    }

    OSSemPost(filter_sem);
    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StopEsFilter
 * Description  : This API will stop the elementary filter with given posix file
 *                descriptor and associated xconnection.
 *                This ensures that SHIM is aware of the current device state.
 *                This API is intended to be used by CDI aware clients for which
 *                HDIConfigurePesFilterXt is not suitable.
 *                Client should not be doing any operations such as ioctl/read on
 *                esfilter_fd when calling this API since CDI requires single
 *                threaded access.
 *
 * Precondition : esfilter started by HDISHIM_DEMUX_StartEsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                esfilter_posix_fd - posix fd of elementary stream filter
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StopEsFilter(XCONNECTION xconnection,
                                      int esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    OS_EVENT*             filter_sem;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, esfilter_posix_fd %d",
              xconnection, esfilter_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    OSSemPend(filter_sem, 0, &err);

    /* Find the tpidfilter instance associated with esfilter having given fd */
    if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                     p_tschannel,
                                                     esfilter_posix_fd,
                                                     &p_tpidfilter))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
        retval = NOT_OK;
    }
    /* Stop the esfilter. Note that dmx_tschannel_find_tpid_by_esfilter_fd returning
       OK means that p_tpidfilter->es_filter should be valid */
    else if (OK != dmx_es_filter_start_stop_filter(p_tpidfilter->es_filter, 0))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_start_stop_filter() FAILED");
        retval = NOT_OK;
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_MIL, "XCONN %u: Stopped esfilter with posix_fd %d",
                  xconnection, esfilter_posix_fd);

        /* Update consumer run status to remove CORE_RUNNING */
        retval = dmx_es_filter_get_consumers_run_status(p_tpidfilter->es_filter,
                                                        &cons_run_status);
        if (OK != retval)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR,"dmx_es_filter_get_consumers_run_status() FAILED");
        }
        else
        {
            /* This interface is currently used only for private PES data filtering so only
               middleware CDI client can start or stop the esfilter no one else uses it */
            if (cons_run_status != SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "unexpected consumers_run_status 0x%X",
                          cons_run_status);
            }

            cons_run_status &= (~SHIM_DMX_ESFILTER_CONSUMER_MW_RUNNING);
            retval = dmx_es_filter_set_consumers_run_status(p_tpidfilter->es_filter,
                                                            cons_run_status);
            if (OK != retval)
            {
                DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_es_filter_set_consumers_run_status FAILED");
            }
        }
    }

    OSSemPost(filter_sem);
    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_CloseEsFilter
 * Description  : This API will close the elementary filter with given posix file
 *                descriptor and associated xconnection.
 *                This will internally free the attached tpidfilter also.
 *                This API is intended to be used by CDI aware clients for which
 *                HDIConfigurePesFilterXt is not suitable.
 *                Client should not be doing any operations such as ioctl/read on
 *                esfilter_fd when calling this API since CDI requires single
 *                threaded access.
 *
 * Precondition : esfilter configured by HDISHIM_DEMUX_OpenConfigEsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                esfilter_posix_fd - posix fd of elementary stream filter
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_CloseEsFilter(XCONNECTION xconnection,
                                       int esfilter_posix_fd)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    OS_EVENT*             filter_sem;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_NTRY, "XCONN %u, esfilter_posix_fd %d",
              xconnection, esfilter_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance(dmx_group_no, tschannel_no, &p_tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    retval = dmx_tschannel_get_sem(p_tschannel, SHIM_DMX_FILTER_TYPE_ES_FILTER, &filter_sem);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_sem() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    OSSemPend(filter_sem, 0, &err);

    /* Find the tpidfilter instance associated with esfilter having given fd */
    if (OK != dmx_tschannel_find_tpid_by_esfilter_fd(&shim_vdmx[dmx_group_no],
                                                     p_tschannel,
                                                     esfilter_posix_fd,
                                                     &p_tpidfilter))
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_find_tpid_by_esfilter_fd() FAILED");
        retval = NOT_OK;
    }
    else if (OK != dmx_tschannel_remove_tpid(p_tschannel, p_tpidfilter->_tpid_id,
                                             SHIM_DMX_FILTER_TYPE_ES_FILTER))
    {
       DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_remove_tpid() FAILED");
       retval = NOT_OK;
    }
    else
    {
        /* close the tpidfilter. Attached esfilter will be closed internally.
           dmx_es_filter_close will also subtract the used buffer size from
           AllocatedelemenfilterBuffPoolsize member variable in shim_vdmx */
        retval = dmx_tpid_close(p_tpidfilter);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "dmx_tpid_close() FAILED");
        }
    }

    OSSemPost(filter_sem);
    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}
#else
/******************************************************************************
 * Function    : HDISHIM_DEMUX_OpenConfigTsFilter
 * Description : This API will open and configure an CDI remux device
 *               for SCD with provided params and returns
 *               the posix fd remux and dmx output buffer
 *
 * Inputs      : xconnection - xconnection no
 *               p_tsfilter_params - params to configure remux/output buffer
 *
 * Ouputs      : p_dmx_output_posix_fd - fd of dmx output
 *             : p_dmx_remux_posix_fd - fd of remux device
 *
 * Returns     : OK on Success
 *               NO_SPACE on failure to set demux output size
 *               NOT_OK on other failures
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_OpenConfigTsFilter(XCONNECTION xconnection,
                                            HDISHIM_DEMUX_TSFILTER_PARAMS *p_tsfilter_params,
                                            int *p_dmx_output_posix_fd,
                                            int *p_dmx_remux_posix_fd )
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    int                   remux_posix_fd = 0;
    char device_path[NDS_MAX_DEV_LENGTH] = { 0 };
    size_t      tuner_dmxout_buffer_size = 0;

    DEMUX_DBG(FEATURE_PVR_RECORD, LOG_FUNCTION_ENTRY, "XCONN %u, tpid %u, buffer_size %u",
              xconnection, p_tsfilter_params->tpid, p_tsfilter_params->buffer_size);

    /* initialize to return -1 incase configuration fails */
    *p_dmx_output_posix_fd = -1;
    *p_dmx_remux_posix_fd = -1;

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "Tschannel for %d demux id is not initialised, "
                  "Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_PVR_RECORD, LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend(shim_vdmx[dmx_group_no].ts_sem, 0, &err);
    if( (retval = shim_record_device_open(vdemux_no, FALSE, FALSE))!= OK)
    {
        PVR_DBG(FEATURE_PVR_RECORD, SHIM_LOG_ERROR, "Record device open not successfull");
        DEMUX_DBG(FEATURE_PVR_RECORD, LOG_FUNCTION_EXIT, "Returning NOT_OK");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return NOT_OK;
    }

    if (0 != (retval = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_OUTPUT, device_path)))
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
    }
    else
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_MSG, "Demux Output device_path %s", device_path);

        *p_dmx_output_posix_fd = DEMUX_OPEN (device_path, O_RDWR);
        if (*p_dmx_output_posix_fd == -1)
        {
            retval = NOT_OK;
            DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "TUNER_DMXOUT: Device open failed");
        }
    }

    if (0 != (retval = iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_REMUX, device_path)))
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
    }
    else
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_MSG, "ReMuxer device_path %s", device_path);

       /* Remux device opened in shim_record_device_open itself, This extra call to
        * iCDIP_open api will reference count and get remux fd of already opened
        * remux device. To avoid extern fd this extra call is used
        */
        remux_posix_fd = MUXER_OPEN (device_path, O_RDWR);
        if (remux_posix_fd == -1)
        {
            retval = NOT_OK;
            DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "DEMUX_REMUX: device open failed");
        }

        *p_dmx_remux_posix_fd = remux_posix_fd;
    }

    tuner_dmxout_buffer_size = p_tsfilter_params->buffer_size;
    /* set the demux output buffer size */
    if ((DEMUX_CONFIG_IOCTL (*p_dmx_output_posix_fd, DEMUX_SET_BUFFER_SIZE, &tuner_dmxout_buffer_size)) < 0)
    {
        retval = NO_SPACE;
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "TUNER_DMXOUT: DEMUX_SET_BUFFER_SIZE Failed");
    }

    if( (retval = shim_record_device_prepare(vdemux_no))!= OK)
    {
        retval = NOT_OK;
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "shim_record_device_prepare Failed");
    }

    if ((shim_config_remux_tpid (vdemux_no, p_tsfilter_params->tpid)) != OK)
    {
        retval = NOT_OK;
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "shim_config_remux_tpid Failed for pid %d", p_tsfilter_params->tpid );
    }

    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_XIT, "XCONN %u, retval %u, esfilter_posix_fd %d",
              xconnection, retval, *p_dmx_output_posix_fd);
    return retval;
}

HDI_STATUS HDISHIM_DEMUX_RemuxOpen (XCONNECTION xconnection,
                                      int *remux_posix_fd)
{
    HDI_STATUS            retval = OK;
    char device_path[NDS_MAX_DEV_LENGTH] = { 0 };

    if (0 != (iMDM_DEVICE_ResolveNameByXcon (xconnection, MDM_DEVICE_DEMUX_REMUX, device_path)))
    {
        retval = NOT_OK;
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "iMDM_DEVICE_ResolveNameByXcon failed");
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_MSG, "Muxer device_path %s", device_path);

        /* Remux device opened in shim_record_device_open itself, This extra call to
         * iCDIP_open api will reference count and get remux fd of already opened
         * remux device. To avoid extern fd this extra call is used
         */
        *remux_posix_fd = MUXER_OPEN (device_path, O_RDWR);
        if (*remux_posix_fd == -1)
        {
            retval = NOT_OK;
            DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_ERR, "DEMUX_REMUX: device open failed");
        }
    }

    return retval;
}

HDI_STATUS HDISHIM_DEMUX_RemuxClose (int remux_posix_fd)
{
    HDI_STATUS            retval = OK;

    retval = REMUX_CLOSE (remux_posix_fd);
    if (-1 == retval)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "close of remux device returned %u", retval);
    }

    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_AddPid
 * Description  : This API will add the pid into remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux started/configured by
 *                HDISHIM_DEMUX_StartTsFilter/HDISHIM_DEMUX_OpenConfigTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *                tpid - pid to add
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_AddPid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid)
{
    HDI_STATUS            retval;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    retval = iCDIP_ioctl_wait (remux_posix_fd, DEMUX_REMUX_ADD_TPID, &tpid);
    if( retval != 0 )
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX_REMUX_ADD_TPID failed" );
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_RemovePid
 * Description  : This API will remove the added pid from remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : pid added by HDISHIM_DEMUX_AddPid call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *                tpid - pid to remove
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_RemovePid (XCONNECTION xconnection,
                                      int remux_posix_fd,
                                      int tpid)
{
    HDI_STATUS            retval;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    retval = iCDIP_ioctl_wait (remux_posix_fd, DEMUX_REMUX_REMOVE_TPID, &tpid);
    if( retval != 0 )
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"DEMUX_REMUX_REMOVE_TPID failed" );
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StartTsFilter
 * Description  : This API will start the remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux configured by HDISHIM_DEMUX_OpenConfigTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StartTsFilter(XCONNECTION xconnection,
                                       int remux_posix_fd)
{
    HDI_STATUS            retval;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    retval = iCDIP_ioctl_wait(remux_posix_fd, DEMUX_START, NULL);
    if( retval != 0 )
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"remux start failed" );
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_StopTsFilter
 * Description  : This API will stop the remux device with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux started by HDISHIM_DEMUX_StartTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                remux_posix_fd - posix fd of remux
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_StopTsFilter(XCONNECTION xconnection,
                                      int remux_posix_fd)
{
    HDI_STATUS            retval;

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_NTRY, "XCONN %u, remux_posix_fd %d",
              xconnection, remux_posix_fd);

    retval = iCDIP_ioctl_wait(remux_posix_fd, DEMUX_STOP, NULL);
    if( retval != 0 )
    {
        REMUX_DBG(ALL_FEATURES,LOG_ERROR,"shim_config_remux_tpid failed for pid %d", remux_posix_fd);
    }

    DEMUX_DBG(FEATURE_DMX_TSCHANNEL, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}

/******************************************************************************
 * Function     : HDISHIM_DEMUX_CloseTsFilter
 * Description  : This API will close the remux and demx output buffer with given posix file
 *                descriptor and associated xconnection.
 *
 * Precondition : remux configured by HDISHIM_DEMUX_OpenConfigTsFilter call
 *
 * Inputs       : xconnection - xconnection no
 *                dmx_output_posix_fd - posix fd of dmx output
 *                dmx_remux_posix_fd  - posix fd of remux device
 *                scd_pid             - scd pid to remove
 *
 * Returns      : OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS HDISHIM_DEMUX_CloseTsFilter(XCONNECTION xconnection,
                                       int dmx_output_posix_fd,
                                       int dmx_remux_posix_fd,
                                       int scd_pid)
{
    HDI_STATUS            retval;
    UBYTE                 err;
    DEVICE_NO             vdemux_no;
    PRODUCER_DEV_TYPE     x_prod_type;
    DEVICE_NO             x_prod_dev_no;
    CONSUMER_DEV_TYPE     x_cons_type;
    DEVICE_NO             x_cons_dev_no;
    int                   tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL*   p_tschannel = NULL;
    SHIM_DMX_TPID_FILTER* p_tpidfilter = NULL;
    OS_EVENT*             filter_sem;
    int                   posix_retval = -1;
    SHIM_DMX_ESFILTER_CONSUMER_RUN_STATUS cons_run_status;

    DEMUX_DBG(FEATURE_PVR_RECORD, DMX_NTRY, "XCONN %u, dmx_output_posix_fd %d",
              xconnection, dmx_output_posix_fd);

    retval = COREResolveXconnectionXt(xconnection, &vdemux_no, &x_prod_type, &x_prod_dev_no,
                                      &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_TSCHANNEL, LOG_ERROR, "COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(vdemux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(vdemux_no, tschannel_no, dmx_group_no);

    shim_dai_swtsp_remove_remux_tpid(vdemux_no, scd_pid);

    if ((retval = shim_deallocate_record_device(vdemux_no)) != OK)
    {
        DEMUX_DBG(FEATURE_PVR_RECORD, DMX_ERR, "Live Record device deallocate is failed");
    }
    /* Remux close is handled in shim_deallocate_record_device
     * Extra remux close to clear reference count of extra remux
     * opened for to get remux fd
     */
    posix_retval = REMUX_CLOSE(dmx_remux_posix_fd);
    if (0 != posix_retval)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG, DMX_ERR, "REMUX_CLOSE failed err = %d", errno);
        retval = NOT_OK;
    }
    posix_retval = DEMUX_CLOSE(dmx_output_posix_fd);
    if (0 != posix_retval)
    {
        DEMUX_DBG(FEATURE_DMX_CONFIG, DMX_ERR, "DEMUX_CLOSE failed err = %d", errno);
        retval = NOT_OK;
    }
    retval = shim_remux_release (tschannel_no, dmx_group_no);
    if (OK != retval)
    {
        DEMUX_DBG(FEATURE_PVR_RECORD,DMX_ERR,"shim_remux_release failed. tschannel_no:%d dmx_group_no:%d", tschannel_no, dmx_group_no);
    }

    DEMUX_DBG(FEATURE_PVR_RECORD, DMX_XIT, "XCONN %u: retval %u", xconnection, retval);
    return retval;
}
#endif /* !defined (FEATURE_SCD_FROM_REMUX) && !defined (FEATURE_SCD_FROM_LIVE_REMUX) */

#endif /* FEATURE_DAI_SCD */


#ifdef FEATURE_DAI_SDK
/******************************************************************************
 * Function    :  Demux_GetElementaryFilterFD
 * Description :  This API will return the audio and video elementary stream filter fd associated with xconnection
 * Inputs      :  xconn - xconnection no
 *
 * Ouputs      :  p_aud_es_fd - fd of audio elementary stream filter
 *             :  p_vid_es_fd - fd of video elementary stream filter
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_GetElementaryFilterFD (XCONNECTION xconn, int *p_aud_es_fd, int *p_vid_es_fd)
{
#if defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP)
    int                  tschannel_no = 0, dmx_group_no = 0;
    SHIM_DMX_TSCHANNEL   *tschannel = NULL;
    SHIM_DMX_TPID_FILTER *tpidfilter=NULL;
    SHIM_DMX_ESFILTER    *es_filter=NULL;
    HDI_STATUS           retval=OK;
    DEVICE_NO            demux_no;
    PRODUCER_DEV_TYPE    x_prod_type;
    DEVICE_NO            x_prod_dev_no;
    CONSUMER_DEV_TYPE    x_cons_type;
    DEVICE_NO            x_cons_dev_no;
    UBYTE                err;

    DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_ENTRY,"Xconnection  :%d ",xconn);

    /* initialize to return -1 incase we do not find VIDEO or AUDIO component */
    *p_aud_es_fd = -1;
    *p_vid_es_fd = -1;

    retval = COREResolveXconnectionXt(xconn, &demux_no, &x_prod_type, &x_prod_dev_no, &x_cons_type, &x_cons_dev_no);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR,"COREResolveXconnectionXt returned %u", retval);
        return  NOT_OK;
    }

    VALIDATE_DMX_TSCHANNEL_NO(demux_no);
    DMX_MAIN_FORMULATE_TSCHANNEL_NO(demux_no, tschannel_no, dmx_group_no);

    if (!shim_vdmx[dmx_group_no].ts_channel)
    {
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_ERROR, "Tschannel for %d demux id is not initialised,\
            Check for initialisation errors", dmx_group_no);
        DEMUX_DBG(FEATURE_PVR_MS_INTERFACE_LOGS,LOG_FUNCTION_EXIT, "Returning NOT_OK");
        return NOT_OK;
    }

    OSSemPend (shim_vdmx[dmx_group_no].ts_sem, 0, &err);

    retval = dmx_tschannel_get_instance (dmx_group_no, tschannel_no, &tschannel);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_instance() FAILED");
        OSSemPost(shim_vdmx[dmx_group_no].ts_sem);
        return OK;
    }

    /* retrieve audio elementary stream filter fd */
    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_AUDIO_DECODER, -1, &tpidfilter);
    if(retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
    }

    if(tpidfilter)
    {
        OSSemPend(tschannel->es_sem, 0, &err);

        retval = dmx_tpid_get_opened_es_filter(tpidfilter, &es_filter);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
        }
        else
        {
            *p_aud_es_fd = es_filter->fd;
        }

        OSSemPost(tschannel->es_sem);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Audio ES filter found");
    }

    /* retrieve video elementary stream filter fd */
    tpidfilter = shim_vdmx[dmx_group_no].tpid_data;
    retval = dmx_tschannel_get_tpid_of_consumer_filter(tschannel, SHIM_DMX_FILTER_CONSUMER_VIDEO_DECODER, -1, &tpidfilter);
    if (retval != OK)
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tschannel_get_esfilter_from_filterId() FAILED");
    }

    if (tpidfilter)
    {
        OSSemPend(tschannel->es_sem, 0, &err);

        retval = dmx_tpid_get_opened_es_filter(tpidfilter, &es_filter);
        if (retval != OK)
        {
            DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "dmx_tpid_get_opened_es_filter() FAILED");
        }
        else
        {
            *p_vid_es_fd = es_filter->fd;
        }

        OSSemPost(tschannel->es_sem);
    }
    else
    {
        DEMUX_DBG(FEATURE_DMX_ES_FILTER, DMX_ERR, "No Video ES filter found");
    }

    OSSemPost(shim_vdmx[dmx_group_no].ts_sem);

    return retval;
#else
    return FEATURE_NOT_SUPPORTED;
#endif /* defined(FEATURE_SWESP) || defined(SHIM_ENABLE_DAI_SDK_SWESP) */
}

/******************************************************************************
 * Function    :  Demux_GetFDByDeviceType
 * Description :  This API will return the fd and mmaped buffer for requested device type.
 * Inputs      :  device_type - type of device
 *
 * Ouputs      :  p_dev_fd - fd of requested device type
 *                p_device_mmap_buff - buffer mmapeed address
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_GetFDByDeviceType (MDM_DEVICE_TYPE device_type, int *p_dev_fd, uint8_t **p_device_mmap_buff)
{
    int ret_stat = NOT_OK;

    *p_dev_fd = -1;
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    ret_stat = SHIM_GetFDByDeviceType (device_type, p_dev_fd, p_device_mmap_buff);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

    return ret_stat;
}

/*************************************************************************************************/
/*  FUNCTION    :   Demux_DaiSdkSetDeviceConfigParams()                                          */
/*  DESCRIPTION :   set the configuration params specific to platform.                           */
/*  INPUTS      :   clock_user_jitter_in_ms - Clock Jitter  in MS                                */
/*                  is_config_descrambler_in_pb_chain -  SWTSP specific device config            */
/*                  is_config_pcr_baseline - SWTSP specific device config                        */
/*  OUTPUTS     :                                                                                */
/*  NOTES       :   None.                                                                        */
/*  RETURN      :   None                                                                         */
/*************************************************************************************************/
 void Demux_DaiSdkSetDeviceConfigParams(uint32_t clock_user_jitter_in_ms,
                                        bool is_config_descrambler_in_pb_chain,
                                        bool is_config_pcr_baseline )
{
    SHIM_DaiSdkSetDeviceConfigParams(clock_user_jitter_in_ms,
                                     is_config_descrambler_in_pb_chain,
                                     is_config_pcr_baseline);
}

/******************************************************************************
 * Function    :  Demux_RemuxRemoveConfiguredTpid
 * Description :  Remove configured tpid in remux device
 * Inputs      :
 *
 * Ouputs      :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_RemuxRemoveConfiguredTpid (void)
{
    int ret_stat = NOT_OK;

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    if ((ret_stat = SHIM_RemuxRemoveConfiguredTpid ()) != OK)
    {
        REMUX_DBG (ALL_FEATURES, SHIM_LOG_ERROR, "SHIM_RemuxRemoveConfiguredTpid() Failed");
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

    return ret_stat;
}

/******************************************************************************
 * Function    :  Demux_RoutePlaybackChain
 * Description :  Configure playback chain of swtsp
 * Inputs      :
 *
 * Ouputs      :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_RoutePlaybackChain (XCONNECTION xconnection,
                              uint32_t *p_chunk_ip_max_queue_size,
                              uint32_t *p_chunk_ip_alignment,
                              uint32_t *p_chunk_ip_max_buffer_size)
{
    int ret_stat = NOT_OK;

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    if ((ret_stat = SHIM_DAIRoutePlaybackChain (xconnection,
                                                p_chunk_ip_max_queue_size,
                                                p_chunk_ip_alignment,
                                                p_chunk_ip_max_buffer_size)) != OK)
    {
        DEMUX_DBG (FEATURE_DMX_TSCHANNEL, SHIM_LOG_ERROR, "SHIM_DAIRoutePlaybackChain() Failed");
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

    return ret_stat;
}

/******************************************************************************
 * Function    :  Demux_UnRoutePlaybackChain
 * Description :  close playback chain of swtsp
 * Inputs      :
 *
 * Ouputs      :
 *
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int Demux_UnRoutePlaybackChain (XCONNECTION xconnection)
{
    int ret_stat = NOT_OK;

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
    if ((ret_stat = SHIM_DAIUnRoutePlaybackChain (xconnection)) != OK)
    {
        DEMUX_DBG (FEATURE_DMX_TSCHANNEL, SHIM_LOG_ERROR, "SHIM_DAIUnRoutePlaybackChain() Failed");
    }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

    return ret_stat;
}


#endif /* FEATURE_DAI_SDK */

/* EOF */
