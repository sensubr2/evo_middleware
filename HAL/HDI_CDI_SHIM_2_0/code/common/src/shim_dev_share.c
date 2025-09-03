/*
/*
    Copyright (c) Synamedia Limited 2019


    P R O P R I E T A R Y & C O N F I D E N T I A L


    The copyright of this code and related documentation together with

    any other associated intellectual property rights are vested in

    Synamedia Limited and may not be used except in accordance with the terms

    of the licence that you have entered into with Synamedia Limited.

    Use of this material without an express license from Synamedia Limited

    shall be an infringement of copyright and any other intellectual

    property rights that may be incorporated with this material.

*/

/******************************************************************************
*  Project Name        :  EVO_CONNECT
*
*  Task/Module Name    :  Control shared devices
*
*  File Name           :  shim_dev_share.c
*
*
*  Description         :  Interfaces to handle CDI device closing and opening
*                         to enable devices sharing between Applications
******************************************************************************/
#ifndef SHIM_DEV_SHARE_H
#define SHIM_DEV_SHARE_H
#include <avmixer.h>
#ifdef SHIM_FFV_SUPPORTED
#include <audiocapture.h>
#endif

#include "shim_dev_share.h"
#include "shim_init.h"
#include "drvvideoout.h"
#include "shim_viewport.h"
#include "shim_surface.h"
#include "shim_denc.h"
#include "shim_avmixer.h"

#include "ucos.h"
#include "type.h"
#include "common.h"
#include "hditype.h"
#include "hdivideo.h"
#include "hdiusrio.h"
#include "device.h"
#include "hdievent.h"
#include "shim_debug.h"
#include "hdishim_av.h"
#include "hdmi.h"
#include "shim_hdmi.h"
//#include "shim_avmixer.h"
#include "shim_debug.h"
#include "hdishim_common.h"
#ifdef SHIM_FFV_SUPPORTED
#include "shim_output.h"
#include "shim_audiomixer.h"
#include "hdishim_transcoder.h"
#include "shim_audiocapture.h"
#endif
#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif
#include <stdio.h>
#include<stdlib.h>
#include "drvinit.h"
#include <nds/xsystem_mode.h>

BOOLEAN g_all_devices_closed = FALSE;

extern SHIM_AVMIXER_t g_SHIM_avmixer;

extern BOOLEAN gIsDeviceShared;

/********************** External Declarations *********************/
extern SHIM_SURFACE_t g_SHIM_surfaces[MAX_NUM_SURFACES];
extern SHIM_VIEWPORT_t g_SHIM_viewports[];
extern SHIM_DENC_t g_SHIM_denc;
extern USHORT g_SHIM_reservedPorts;

extern DECODER_OUTPUT_CAPABILITY g_SHIM_decOpCaps;

extern BOOLEAN IsBoxWakupFromPstandbySuspend;

#ifdef SHIM_HDMI_SUPPORT
extern HDI_STATUS SHIMCloseHDMIDevice(void);
#endif

#ifdef AUDIO_MIXER_SUPPORTED
extern HDI_STATUS SHIMCloseAudioMixerDevice(void);
#endif
extern HDI_STATUS SHIMCloseVideoDecoderDevice(void);
extern HDI_STATUS SHIMCloseAudioDecoderDevice(void);

extern HDI_STATUS SHIM_RemoveViewportsFromBlender(int blender,int surfaceid);
extern HDI_STATUS VoRemoveViewportRefFromSurface(int surface,int viewport);


#ifdef PCM_PLAYER
extern HDI_STATUS SHIMClosePCMPlayerDevice(void);
#endif
extern HDI_STATUS SHIMCloseSPDIFDevice(void);
extern HDI_STATUS SHIMCloseClocksyncDevice(void);
/*********** Internal Declarations ******************/
static HDI_STATUS SHIMDEVSHARE_ReleaseVoutDevices(void);
static HDI_STATUS SHIMDEVSHARE_SURFACE_DeInit(void);
static HDI_STATUS SHIMDEVSHARE_VIEWPORT_DeInit(void);
static HDI_STATUS SHIMDEVSHARE_AcquireVoutDevices(void);
#ifdef SHIM_OTT_APPS_DEVICE_SHARING_ENABLED
/******************************************************************************
 * Function    :  SHIMDEVSHARE_SURFACE_DeInit
 * Description :  This routine release all the resources of video Surface device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIMDEVSHARE_SURFACE_DeInit(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    /*Surface should be unmapped if it is in mapped state
     which will be done in the osd and decoder module*/

    for (ucDevCnt = 0; ucDevCnt < MAX_NUM_SURFACES; ucDevCnt++)
    {
        if(g_SHIM_surfaces[ucDevCnt].type == VO_SURFACE_VIDEO)
        {
            HdiStatus = SHIM_SURFACE_Device_Close(ucDevCnt);
            if(HdiStatus !=OK)
            {
                SYSTEM_DBG(ALL_FEATURES,LOG_ERROR,"Failed to close Surface Device :%u",ucDevCnt);
                continue;
            }
        }
    }

    if(HdiStatus == OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Released Surface Device successfully");
    }

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIMDEVSHARE_VIEWPORT_DeInit
 * Description :  This routine release all the resources of video viewport device instances
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIMDEVSHARE_VIEWPORT_DeInit(void)
{
    HDI_STATUS HdiStatus =OK;
    uint8_t ucDevCnt;

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    for (ucDevCnt = 0; ucDevCnt < MAX_NUM_VIEWPORT; ucDevCnt++)
    {
        if(g_SHIM_viewports[ucDevCnt].type == VO_VIEWPORT_VIDEO)
        {
            HdiStatus = SHIM_VIEWPORT_Device_Close(ucDevCnt);

            if(HdiStatus !=OK)
            {
                SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to close Viewport Device :%u",ucDevCnt);
                continue;
            }

            g_SHIM_viewports[ucDevCnt].usViewport_Flags =0;
            g_SHIM_viewports[ucDevCnt].is_used = FALSE;

            g_SHIM_viewports[ucDevCnt].windows.output.dimension.height=0;
            g_SHIM_viewports[ucDevCnt].windows.output.dimension.width=0;
            g_SHIM_viewports[ucDevCnt].windows.input.dimension.height=0;
            g_SHIM_viewports[ucDevCnt].windows.input.dimension.width=0;

            g_SHIM_viewports[ucDevCnt].CurrentWindows.output.dimension.height=0;
            g_SHIM_viewports[ucDevCnt].CurrentWindows.output.dimension.width=0;
            g_SHIM_viewports[ucDevCnt].CurrentWindows.input.dimension.height=0;
            g_SHIM_viewports[ucDevCnt].CurrentWindows.input.dimension.width=0;

            /*SHIM_RemoveViewportsFromBlender from Release Blender during Devshare Blender already does
            it, but due to BCM driver not sending frame presented event blender does not record and viewport ref,
            so this specific removal from surface is put*/
            if (g_SHIM_viewports[ucDevCnt].connected_surface_id != -1)
            {
                VoRemoveViewportRefFromSurface(g_SHIM_viewports[ucDevCnt].connected_surface_id,ucDevCnt);
            }
            g_SHIM_viewports[ucDevCnt].connected_surface_id = -1;
        }
    }

    if(HdiStatus == OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Released Viewport Device successfully");
    }

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIMDEVSHARE_ReleaseVoutDevices
 * Description :  This routine has to close all the VideoOut devices and should release resources
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
static HDI_STATUS SHIMDEVSHARE_ReleaseVoutDevices(void)

{
    HDI_STATUS HdiStatus = OK;
    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

#ifdef SHIM_AVMIXER_SUPPORT
    HdiStatus = SHIM_AVMIXER_DeInit();
    if(HdiStatus !=OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Failed to release AVMixer device");
    }
#endif

    HdiStatus = SHIMDEVSHARE_VIEWPORT_DeInit();
    if(HdiStatus !=OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Failed to release Viewport device");
    }

    HdiStatus = SHIMDEVSHARE_SURFACE_DeInit();
    if(HdiStatus !=OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Failed to release Surface device");
    }

#ifdef SHIM_DENC_SUPPORT
    HdiStatus = SHIM_DENC_DeInit();
    if(HdiStatus !=OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Failed to release Denc device");
    }
#endif

#ifdef SHIM_AVMIXER_SUPPORT
    HdiStatus = SHIM_AVMIXER_DeInit();
    if(HdiStatus !=OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Failed to release AVMixer device");
    }
#endif

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIMDEVSHARE_AcquireVoutDevices
 * Description :  This API setup the devices like Surface, Viewport, Blender, DENC, VBI, HDMI and AVMixer
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/

static HDI_STATUS SHIMDEVSHARE_AcquireVoutDevices(void)
{
    HDI_STATUS HdiStatus =OK;
    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"");

    do
    {
        /*Initialize the Data structure of  all  supported devices according to profile*/

        HdiStatus = SHIM_SURFACE_Setup();
        if(HdiStatus != OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Surface Setup failed and status %u", HdiStatus);
            break;
        }

        HdiStatus = SHIM_VIEWPORT_Setup();
        if(HdiStatus != OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Viewport Setup failed and status %u", HdiStatus);
            break;
        }

        if( !IsBoxWakupFromPstandbySuspend )
       {
#ifndef ASPECT_RATIO_REFACTORING
        HdiStatus = SHIM_AspectRatioSetup();
        if(HdiStatus != OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Setup Aspect ratio default configuration %u***", HdiStatus);
            break;
        }
#endif /*ASPECT_RATIO_REFACTORING*/
       }
#ifdef SHIM_HDMI_SUPPORT
#ifndef ENABLE_HDMI_MONITOR_MODE
        HdiStatus =SHIM_HDMI_Setup();
        if(HdiStatus != OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device setup failed status %u***", HdiStatus);
            break;
        }

        g_SHIM_decOpCaps.capability |= HDMI_PORT_BIT;
        HdiStatus = SHIM_HDMI_START_Ext();
        if(HdiStatus != OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"HDMI device start failed status %u***", HdiStatus);
            break;
        }
#else
    HdiStatus = SHIMAttachHDMIDevice();
    if(HdiStatus == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Attach HDMI Device ");
    }
    else
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Attach HDMI Device Successfully");
    }
#endif/*ENABLE_HDMI_MONITOR_MODE */
#endif  /* SHIM_HDMI_SUPPORT */

#ifdef SHIM_AVMIXER_SUPPORT
        HdiStatus = SHIM_AVMIXER_Setup(AVMIXER_DEVICE, &g_SHIM_avmixer);
        if(HdiStatus != OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"AVMixer setup failed status %u***", HdiStatus);
            break;
        }
#endif

#ifdef SHIM_DENC_SUPPORT
        HdiStatus =SHIM_DENC_Setup(DENC_DEVICE, &g_SHIM_denc);
        if(HdiStatus != OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"*Failed to Setup DENC Interface status %u***", HdiStatus);
            break;
        }

        /* Capabilities and Have to be reserved when HDI API is invoked */
        g_SHIM_decOpCaps.capability |= SD_PORT_BIT;
#endif /* SHIM_DENC_SUPPORT */

    }while(FALSE);

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," Returned value HdiStatus=%u",HdiStatus);
    return HdiStatus;
}

/******************************************************************************
 * Function    :  SHIMDEVSHARE_CloseDevices
 * Description :
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int  SHIMDEVSHARE_CloseDevices()
{
     HDI_STATUS ret_val = OK;
#ifdef SHIM_FFV_SUPPORTED
     int count = 0;
#endif
     SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Closing CDI Devices.. Entry !!");

     g_all_devices_closed = TRUE;

/*Sequence is as per closing the device from terminating devices in the device chain*/
     ret_val = SHIMDEVSHARE_ReleaseVoutDevices();
     if(ret_val == NOT_OK)
     {
         SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Release Video out  Devices ");
     }
     else
     {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Released Video out Devices Successfully");
     }


#ifdef SHIM_HDMI_SUPPORT
#ifndef ENABLE_HDMI_MONITOR_MODE
         ret_val = SHIM_HDMI_STOP_Ext();
         if(ret_val == NOT_OK)
         {
             SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to stop HDMI Device ");
         }
         else
         {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"stopped HDMI Device Successfully");
         }

         ret_val = SHIMCloseHDMIDevice();
         if(ret_val == NOT_OK)
         {
             SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close HDMI Device ");
         }
         else
         {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED HDMI Device Successfully");
         }
#else
         ret_val = SHIMDetachHDMIDevice();
         if(ret_val == NOT_OK)
         {
             SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Detach HDMI Device ");
         }
         else
         {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Detach HDMI Device Successfully");
         }
#endif/*ENABLE_HDMI_MONITOR_MODE */
#endif/*SHIM_HDMI_SUPPORT*/

        /*For Alexa playback */
        /* Commented the code related to the Alexa, as capture device is not required to close
          on launching 3rd party apps as per requirement */
//#ifdef ENABLE_AVS_SUPPORT
//#ifdef SHIM_CONFIG_DEDICATED_DECODER_MW
//        HDISHIM_PcmPlayerStopInjectingData();
//        VC_SHIM_send_cmd(HDISHIM_VC_COMMAND_AUDIO_STOP);
//#endif /* SHIM_CONFIG_DEDICATED_DECODER_MW */
//#endif /* ENABLE_AVS_SUPPORT */

        /*Note: In HDIEnableDecoderXt this attachment of audiomixer port will happen
        * Also SPDIF formatter detach in the only will happen in this api if it is in
        * attached state otherwise it won't, still the api is added for CDI Sequence purpose*/
        SHIM_AudioMixerAndSPDIFDeatach();

     /* SPDIF Device */
     ret_val = SHIMCloseSPDIFDeviceForDevShareMode();
     if(ret_val == NOT_OK)
     {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close SPDIF Device ");
     }
     else
     {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED SPDIF Device Successfully");
     }

//#if defined(SHIM_FFV_SUPPORTED) && defined(AUDIO_MIXER_SUPPORTED)
/* NOTE: when only bt audio capture is present and OTT is enabled, AUDIO_CAPTURE_SUPPORTED
     macor needs to be handled */
//     ret_val = SHIMTerminateAudioCapture();
//     if(ret_val == NOT_OK)
//     {
//        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Audio Capture Device ");
//     }
//     else
//     {
//        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Audio Capture Device Successfully");
//     }
//#endif
#ifdef SHIM_FFV_SUPPORTED
     for(count=0;count<SHIM_MAX_NUM_OF_AUDIO_CAPTURE; ++count)
     {
         ret_val = SHIMAudioCaptureDetachSource(count);
         if(ret_val == NOT_OK)
         {
             SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Detach Audio Capture Device ");
         }
         else
         {
             SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Detached Audio Capture Device Successfully");
         }
     }
#endif

     /* Audio Mixer */
     ret_val = SHIMCloseAudioMixerDevice();
     if(ret_val == NOT_OK)
     {
         SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close audio mixer  Device ");
     }
     else
     {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED audio mixer Successfully");
     }

     /* Audio Decoder */
     ret_val = SHIMCloseAudioDecoderDevice();
     if(ret_val == NOT_OK)
     {
         SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR," :Failed to Close AudioDecoder Device ");
     }
     else
     {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," :CLOSED AudioDecoder Device Successfully");
     }

/*For Alexa playback */
//#ifdef ENABLE_AVS_SUPPORT
//#ifdef SHIM_CONFIG_DEDICATED_DECODER_MW
//      VC_SHIM_send_cmd(HDISHIM_VC_COMMAND_AUDIO_CLOSE);
//#endif /* SHIM_CONFIG_DEDICATED_DECODER_MW */
//#endif /* ENABLE_AVS_SUPPORT */

#ifdef PCM_PLAYER
      ret_val = SHIMClosePCMPlayerDevice();
      if(ret_val == NOT_OK)
      {
          SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close PCM Player Device ");
      }
      else
      {
         SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED PCM Player Device Successfully");
      }
#endif

     /* Video Decoder */
     ret_val = SHIMCloseVideoDecoderDevice();
     if(ret_val == NOT_OK)
     {
         SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Video Decoder Device ");
     }
     else
     {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH," : CLOSED Video Decoder Device Successfully");
     }

    /* Clock sync */
    ret_val = SHIMCloseClocksyncDevice();
    if(ret_val == NOT_OK)
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Clocksync Device ");
    }
    else
    {
       SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Clocksync Device Successfully");
    }

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Exit.. status =%d",ret_val);

    return ret_val;
}

/******************************************************************************
 * Function    :  SHIMDEVSHARE_ReopenDevices
 * Description :
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
int  SHIMDEVSHARE_ReopenDevices()
{
    HDI_STATUS ret_val = OK;
#ifdef SHIM_FFV_SUPPORTED
    int count = 0;
#endif
    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Reopening CDI Devices.. Entry !!");

    /* Recieved trigger to reopen the CDI Devices.TUTN ON the share mode flag */
    gIsDeviceShared = TRUE;

    ret_val = SHIMInitializeAudioMixer();
    if(ret_val == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to initialize Audio Mixer");
    }
    else
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Mixer initialized Successfully");
    }
#ifdef SHIM_FFV_SUPPORTED
    for(count=0;count<SHIM_MAX_NUM_OF_AUDIO_CAPTURE; ++count)
    {
        ret_val = SHIMAudioCaptureAttachSource(count);
        if(ret_val == NOT_OK)
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to attaching capture device to mixer");
        }
        else
        {
            SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Mixer attched to capture Successfully");
        }
    }
#endif

//#if defined(SHIM_FFV_SUPPORTED) && defined(AUDIO_MIXER_SUPPORTED)
/* NOTE: when only bt audio capture is present and OTT is enabled, AUDIO_CAPTURE_SUPPORTED
     macor needs to be handled */
//     ret_val = SHIMInitAudioCapture();
//     if(ret_val == NOT_OK)
//    {
//        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to initialize Audio Capture Device");
//    }
//    else
//    {
//        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Capture Device initialized Successfully");
//    }
//#endif

    ret_val = SHIMReopenSPDIFDeviceForDevShareMode();
    if(ret_val == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to setup SPDIF  Devices ");
    }
    else
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF devices setup  Successfully");
    }

    ret_val = SHIMDEVSHARE_AcquireVoutDevices();
    if(ret_val == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to setup Video out  Devices ");
    }
    else
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Video out devices setup  Successfully");
    }

    ret_val = DecodersInit();
    if(ret_val == NOT_OK)
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to initialize decoders");
    }
    else
    {
        SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Decoders initialized Successfully");
    }

    /*For Alexa playback */
//#ifdef ENABLE_AVS_SUPPORT
//#ifdef SHIM_CONFIG_DEDICATED_DECODER_MW
//    VC_SHIM_send_cmd(HDISHIM_VC_COMMAND_AUDIO_OPEN);
//#endif /* SHIM_CONFIG_DEDICATED_DECODER_MW */
//#endif /* ENABLE_AVS_SUPPORT */

    g_all_devices_closed = FALSE;

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Exit Status = %d !!",ret_val);
    return ret_val;
}

/******************************************************************************
 * Function    :  SHIMDEVSHARE_BlenderRelease
 * Inputs      :  None
 * Ouputs      :  status
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS SHIMDEVSHARE_BlenderRelease()
{
    HDI_STATUS status = NOT_OK;
    unsigned int ucDevCnt,surf_idx;
    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Entry..!!");

    /*In the SHIM_BLENDER_Deinit api as of now all the blenders are closed,in future
     if only particular blenders are closed , and others are still in use, handl the
     removeviewports from Blender also accordingly
     Note: We are removing only Video viewort reference here which is maintained by SHIM*/
    for (surf_idx=0;surf_idx<MAX_NUM_SURFACES;surf_idx++)
    {
        for (ucDevCnt = 0; ucDevCnt < MAX_NUM_BLENDERS; ucDevCnt++)
        {
            status = SHIM_RemoveViewportsFromBlender(ucDevCnt,surf_idx);
            if (status != OK)
            {
                SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Remove viewport of surface[%d] from Blender[%d] status:%d",surf_idx,ucDevCnt,status);
            }
        }
    }

    status = SHIM_BLENDER_Deinit();

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status = %d Exit..!!",status);
    return status;
}

/******************************************************************************
 * Function    :  SHIMDEVSHARE_BlenderReInit
 * Inputs      :  None
 * Ouputs      :  status
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
HDI_STATUS  SHIMDEVSHARE_BlenderReInit()
{
    HDI_STATUS status = NOT_OK;
    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"Entry..!!");

    status = SHIM_BLENDER_Setup();

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status = %d Exit..!!",status);
    return status;
}

/******************************************************************************
 * Function    :  Notify_GFX_Device_Release_ToSHIM
 * Description :  Notification from Graphics upon the trigger to release the blender
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
void Notify_GFX_Device_Release_ToSHIM(void)
{
    HDI_STATUS status = NOT_OK;
    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Entry..!!");

    status = SHIMDEVSHARE_BlenderRelease();

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Exit..status = %d!!",status);
}

/******************************************************************************
 * Function    :  Notify_GFX_Device_ReInit_ToSHIM
 * Description :  Notification from Graphics upon the trigger to configure the blender
 * Inputs      :  None
 * Ouputs      :  None
 * Returns     :  OK on Success
 *                NOT_OK on Failure
 ******************************************************************************/
void Notify_GFX_Device_ReInit_ToSHIM(void)
{
    HDI_STATUS status = NOT_OK;
    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"Entry..!!");
    gIsDeviceShared = TRUE;

    status = SHIMDEVSHARE_BlenderReInit();

    SYSTEM_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"status = %d Exit..!!",status);
}
#else

int  SHIMDEVSHARE_CloseDevices()
{
    return OK;
}

int  SHIMDEVSHARE_ReopenDevices()
{
    return OK;
}

HDI_STATUS SHIMDEVSHARE_BlenderRelease()
{
    return OK;
}

HDI_STATUS  SHIMDEVSHARE_BlenderReInit()
{
    return OK;
}

#endif // SHIM_OTT_APPS_DEVICE_SHARING_ENABLED

#endif// SHIM_DEV_SHARE_H

