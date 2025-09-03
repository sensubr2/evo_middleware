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
*  File Name           :  shim_spdif.c
*  Author               :  
*  Originated          :  1/11/2008
*
*  Description         :  Implementation of SPDiF module
*
******************************************************************************
*  Modification History  (Ref. CVS for Modification History)
*  ---------------------------------------------------------------------------
*  $Revision:   1.0  $$Author:                             $$Date:                                    $
*  $Revision:   1.1  $$Author:   Sridhar Gaddam  $$Date:   Nov 1 2008 19:09:29   $
*******************************************************************************/
/*
CQ=>ULive00621527 - SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00656712 - NDS- Audio output is not  in Dolby when the STB is connected to AC3 decoder over HDMI - v1.23
CQ=>ULive00675092 - [PACE] - Fault 101645 : AV Synch Delay lost on entering/exiting standby
CQ=>ULive00540491 - CLONE of 664797: [Bugzilla-9442] -Volume changes done on AC3 service in DD mode are not getting reflected in MPEG service v1.41
CQ=>ULive00753926 - TSKY HD PVR Mute Button is not working after Tuning to Enhanced Interactive service v1.44
CQ=>ULive00778651 - When DOLBY TB11 recommendation enabled, SPDIF attenuation parameters are not retained properly--v1.56
CQ=>ULive00778651 - When DOLBY TB11 recommendation enabled, SPDIF attenuation parameters are not retained properly--v1.59
CQ=>ULive00857488-Compilation warnings are observed in SHIM v1.72
CQ=>ULive00870451-Enhance the SHIM2 debugs for more loglevels and support for induvidually enabling more log levels v1.81
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00571323 - Dual SPDIF implementation will not work if spdifID = 1 is returned from ioctl_HDMI_GET_CONNECTION_IDS v1.89
CQ=>ULive00879890 - CDI Issue 15 updates in SHIM 2.0 - v1.91
CQ=>ULive00901205 - No Audio on HDMI and SPDIF upon making the Volume level Full -v1.94
CQ=>ULive00959900 -Renaming the digital audio source enum PASSTHROUGH to PASS_THROUGH_AUDIO in compliant with HDI4 includes -v1.97 (baseline:HDI4_INC_2_Proj_04_07_11.5896@\MHC_HDI4_PROJECTS)
Changing the log level appropriately to avoid un-necessary ERROR prints and Error handling in HDISetDigitalAudioSourceXt - v2.07
CQ=>ULive00983168 - Volume control on HDMI is not working - v2.12
CQ=>ULive00989821-Updation of Digital Audio Source  as part of DD+ changes - v2.14
CQ=>ULive01112879 - Audio Tone fails to play in Signal Lock screen on display of Signal Strength while being in Specific Services - v2.31
CQ=>ULive01120508 - porting to main the linear volume control for all audio output devices v2.35
CQ=>ULive00999855 - [COMPQC-7.3.5] Watch TV Feature Completly Fails after Cancelling Update Task, warning removal - v2.36
CQ=>ULive01137021 - STB will not pass-through the Dolby audio through the optical out v2.45
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01144747 -[Lab] - The audio is not increasing linearly when Volume is increased. v2.70
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01294022 - Xdebug support of Open, Close and IOCTL for SHIM subcomponents - vCI_230
CQ=>ULive01461778 ->Changes to support Dolby TB 11 audio level matching across outputs. CI_252
CQ=>ULive01477495 - CLONE of 1477493: [Oslo][MF][IP]-Audio loss seen for 4 to 5 seconds initially on playing back Live Paused content. - CI_280
CQ=>ULive01267629 - Implement the PIP feature in SHIM CI_284
CQ=>ULive01461778-Changes to support Dolby TB 11 audio level matching across outputs. CI_294
CQ=>ULive01487465 - removing klocwork warnings CI_300
CQ=>ULive01714479 -Changes for providing Volume Control whenever SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING switch is enabled CI_323
CQ=>ULive01714988->Audio delay seen in a particular scenario CI_334
CQ=>ULive01741319 - Initial SHIM transcoding changes CI_373
CQ=>ULive01741115 - DOLBY to stereo.Initially no audio. It is heard after the volume is increased or decreased  through Volume key in RCU CI_374, CI_380
CQ=>ULive01486621- Using this CQ to fix the issue to set attenuation offset when EPG Volume is at Max
CQ=>ULive01941286 - Changes to support boxes with only HDMI and no SPDIF cinch support CI_434
CQ=>"Audio delay for HDMI" value is not retained after reboot(ULive02059567) cq used for checkin ULive02066447- CI_453
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_501
CQ=>ULive02093322-Cdi Issue 21 changes for audio setup CI_505
CQ=>ULive02320519 - To fix the issues in Issue 21 driver support CI_526,CI_528
CQ==>ULive02348132 - Attach / Detach the SPDIF device based on the  state for issue 21 CI_533
CQ==>ULive02348542 - Attaching SPDIF to the correct source on standby out for Issue 21. CI_534
CQ=>ULive02391798 - CLONE of 2366800: [DR#18] STB drops audio on changing preferred audio over HDMI from DD+ to DD and vice versa CI_577
CQ=>CSCux79563-Box crashes at boot up
*/

#include <math.h>
#include "shim_output.h"
#include "shim_debug.h" 
#include "shim_digitaloutlet.h"
#include "shim_decoder.h"
#include "shim_audiodecoder.h"
#include "shim_spdif.h"
#include "shim_proc_hndlr.h"


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(SPDIF_SHIM)
XDEBUG_DEFINE_FILE("shim_spdif.c", SPDIF_SHIM)
static const char *shim_ver = "SPDIF_SHIM 2.0";
SHIM_XDebugLog(spdif,SPDIF_SHIM)
#endif

extern SHIM_DECODER_CONTEXT gSHIMDecoderContext[];
/******************************************************************************
 *  Variable declaration
 *******************************************************************************/
DIGITAL_ATTENUATION_OPTION gSPDIFVolumeControl=FULL_VOLUME_CONTROL; 


/* Currently this is defined in the SHIM makefile */
#ifdef SHIM_CONFIG_SPDIF_CINCH_SUPPORT 
int gSPDIFCinchFD = -1;
#endif
#ifdef SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT
int f_TOSLINK_CinchFd = -1;
#endif

/******************************************************************************
 *  Function Prototypes
 *******************************************************************************/
HDI_STATUS SHIMInitializeSPDIF(void);
HDI_STATUS SHIMAttachSPDIFDevice(int idx,int decoderNumber);
HDI_STATUS SHIMDigitalAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus);
HDI_STATUS SHIMSetDigitalAudioLevels(BYTE left_level, BYTE right_level);
HDI_STATUS HDISetDigitalAudioMute(BOOLEAN mute);
static HDI_STATUS SHIMSetupSPDIFDevice(char *devName, SHIM_SPDIF_FORMATTER *pSpdif); 
static HDI_STATUS SHIMConfigureSPDIFMode(DEVICE_NO decoder, uint8_t digital_index, BOOLEAN reattach);
void spdif_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist);
HDI_STATUS SHIMSetSPDIFAttenuation(int spdif_index, int16_t attenuation);
HDI_STATUS SHIMsetSPDIFDelay(int spdif_index,uint16_t delay);
SHIM_SPDIF_FORMATTER  gSPDIFDevice[SHIM_CONFIG_NUM_SPDIF_DEVICES];
extern HDI_STATUS SHIMGetDecoderXConnection(DEVICE_NO decoder,XCONNECTION *pXConnection);
HDI_STATUS SHIMOperateSPDIFFormatter(int iSPDIFindex,OPERATING_MODES  mode );

extern HDI_STATUS SHIMStopAudioXt(DEVICE_NO decoder);
extern HDI_STATUS SHIMStartAudioXt(DEVICE_NO decoder);
extern HDI_STATUS SHIMConfigureAudioDecoder(int decoder);
extern HDI_STATUS SHIMGetAudioDecoderState(DEVICE_NO decoder, AUDIO_STATE *audioDecState);
extern BOOLEAN GetReceiverAudioSupport(void);
extern HDI_STATUS CORESetDigitalAudioDelayLimit(DIGITAL_AUDIO_OUTPUT output,
USHORT max_delay );
extern HDI_STATUS CORESetIEC958AudioDelayLimit(USHORT max_delay);
extern SHIM_AUDIO_DECODER gAudioDecoder[MAX_NO_AUDIO_DECODER];
 uint8_t SHIM_GetSPDIFIndexbyOutput(DIGITAL_AUDIO_OUTPUT output);
HDI_STATUS SHIM_PostDigitalAudioDelaytoCore(DIGITAL_AUDIO_OUTPUT output);
HDI_STATUS SHIMsetSpdifDefaultAttenuationOffset(int idx,int16_t attenuation_offset);
HDI_STATUS SHIMCloseSPDIFDevice(void);
HDI_STATUS SHIMDeattachSPDIFDevice( int iSPDIFindex,int decoderNumber );
HDI_STATUS SHIMReopenSPDIFDevice(void);
HDI_STATUS SHIM_Configure_SPDIF_Attached_State(DEVICE_NO decoder,uint8_t digital_index, BOOLEAN reattach);

#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
extern bool SHIM_SwtspIsDolbyAudioDecodingSupported (void);
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

#ifdef SPDIF_SUPPORTED
 uint8_t SHIM_GetSPDIFIndexbyOutput(DIGITAL_AUDIO_OUTPUT output)
{
    uint8_t spdiff_index=0;
    for (spdiff_index=0;spdiff_index<SHIM_CONFIG_NUM_SPDIF_DEVICES;spdiff_index++)
    {
        if(gSPDIFDevice[spdiff_index].consumer & (1<< output))
        {
            break;
        }
    }
    return spdiff_index;
}


/******************************************************************************
 * Function:      SHIMInitializeSPDIF()
 * Inputs:         None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  Initialization routine of SPDIF device.
 ******************************************************************************/
HDI_STATUS SHIMInitializeSPDIF(void)
{
    unsigned int uiSPDIFIndex=0;
    HDI_STATUS retval = OK; 
    char device[NDS_MAX_DEV_LENGTH];
    PROC_REGISTRY p = {"spdif", spdif_proc_read_handler,DEFAULT_PROC_BUFFER};
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    /* Register with the proc interface an handler to the spdiff device */  
    retval = proc_register_hndlr(&p);

    for(uiSPDIFIndex = 0; uiSPDIFIndex < SHIM_CONFIG_NUM_SPDIF_DEVICES; uiSPDIFIndex++)
    {
        gSPDIFDevice[uiSPDIFIndex].attachments.audioDecoderId = SPDIF_DECODER_ATTACH_ID;
        gSPDIFDevice[uiSPDIFIndex].attachments.audioMixerId = SPDIF_MIXER_ATTACH_ID;
        gSPDIFDevice[uiSPDIFIndex].audioMode =     DIGITAL_AUDIO_MODE_IEC60958;
        gSPDIFDevice[uiSPDIFIndex].mute = AUDIO_UN_MUTE; /* AUDIO_MUTE : Revisit */
        gSPDIFDevice[uiSPDIFIndex].delayApplied = NO_AUDIO_DELAY;
        gSPDIFDevice[uiSPDIFIndex].bIsRunning=FALSE;
        gSPDIFDevice[uiSPDIFIndex].state = SHIM_DEVICE_CLOSED;
        gSPDIFDevice[uiSPDIFIndex].is_delay_set=FALSE;
        gSPDIFDevice[uiSPDIFIndex].attenuation=0; /*full volume*/
        gSPDIFDevice[uiSPDIFIndex].consumer = SHIM_SPDIFF_NO_ATTACHMENT;
        gSPDIFDevice[uiSPDIFIndex].delayMax=0; /* Initial delay is set to zero */
        gSPDIFDevice[uiSPDIFIndex].attenuation_offset=0;
        gSPDIFDevice[uiSPDIFIndex].sourceName.name = (char *)malloc(NDS_MAX_DEV_LENGTH);
        gSPDIFDevice[uiSPDIFIndex].sourceName.name[0]='\0';
        gSPDIFDevice[uiSPDIFIndex].sourceName.length = NDS_MAX_DEV_LENGTH;
#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
        gSPDIFDevice[uiSPDIFIndex].user_set_mode = DIGITAL_AUDIO_USER_PREF_PCM;
#endif        
    }

    /* Open the SPDIF Cinch Device */
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Opening SPDIF Cinch Device.. ");   

#ifdef SHIM_CONFIG_SPDIF_CINCH_SUPPORT
    /* Open SPDIF cinch  device */
    retval = SHIM_DIGITAL_OUTLET_Open(SPDIFCINCH_DEVICE, &gSPDIFCinchFD);
    if(retval != OK)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_open for SPDIF cinch  returned %u", retval);
    }
#endif    
#ifdef SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT
    /* Open TOS Link cinch  device */
    retval = SHIM_DIGITAL_OUTLET_Open(TOSLINK_DEVICE, &f_TOSLINK_CinchFd);
    if(retval != OK)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_DIGITAL_OUTLET_open for TOSLink cinch  returned %u", retval);
    }
#endif

    /* Number of spdiff devices used is a configuration option. If volume control is needed on both SPDIF cinch and 
       HDMI device then one has to enable DUAL_SPDIF_SUPPORT in the build, which in turn uses two spdif devices */
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Number of SPDIFF Devices = %d ",SHIM_CONFIG_NUM_SPDIF_DEVICES);
    for(uiSPDIFIndex = 0; uiSPDIFIndex < SHIM_CONFIG_NUM_SPDIF_DEVICES; uiSPDIFIndex++)
    {
        sprintf (device,"%s%d",SPDIF_DEVICE,uiSPDIFIndex);

        if((retval = SHIMSetupSPDIFDevice(device, &gSPDIFDevice[uiSPDIFIndex]))!=OK)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMSetupSPDIFDevice returned error.");
            retval = NOT_OK;
        }
          /* Inform CORE the max delay supported by the SPDIF Device */
        if(((gSPDIFDevice[uiSPDIFIndex].capsEx.version == SPDIF_FORMATTER_CAP_V2) && (!((((SPDIFCapsV2 *)(gSPDIFDevice[uiSPDIFIndex].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL)))
            ||((gSPDIFDevice[uiSPDIFIndex].capsEx.version == SPDIF_FORMATTER_CAP_V3) && (!((((SPDIFCapsV3 *)(gSPDIFDevice[uiSPDIFIndex].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL))) 
        ||((gSPDIFDevice[uiSPDIFIndex].capsEx.version == SPDIF_FORMATTER_CAP_V4) && (!((((SPDIFCapsV4 *)(gSPDIFDevice[uiSPDIFIndex].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL)))

        )
        {
            gSPDIFDevice[uiSPDIFIndex].delayMax=0;
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMSetupSPDIFDevice SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL not supported.");
        }
    }
    
    SHIM_PostDigitalAudioDelaytoCore(IEC958_OUTPUT);
    
#ifdef SHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL
    /* SHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL would be defined to one of the below values in defines.mk (project specific).
    If this is not defined, FULL_VOLUME_CONTROL would be used */
    switch (SHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL)
    {
        case FULL_VOLUME_CONTROL: 
             gSPDIFVolumeControl = FULL_VOLUME_CONTROL;
             break; 
        case PARTIAL_VOLUME_CONTROL:
             gSPDIFVolumeControl = PARTIAL_VOLUME_CONTROL;
             break; 
        case NO_VOLUME_CONTROL:
             gSPDIFVolumeControl = NO_VOLUME_CONTROL;
             break; 
        case NO_VOLUME_CONTROL_ON_SPDIF:    
             gSPDIFVolumeControl = NO_VOLUME_CONTROL_ON_SPDIF;                
             break;    
        default:
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CONFIGURED_DIGITAL_ATTENUATION is defined to an invalid value (%d), using FULL_VOLUME_CONTROL",SHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL);                
             gSPDIFVolumeControl = FULL_VOLUME_CONTROL;
             break; 
    }
#else
#error "Please define SHIM_CONFIG_DIGITAL_ATTENUATION_CONTROL to the required value in shim_config.mk"
#endif

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Digital Attenuation Control is selected as %d",gSPDIFVolumeControl);                

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

/******************************************************************************
 * Function:      SHIMReopenSPDIFDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will open the SPDIF device(SHIM_SPDIFF_HDMI_ATTACHMENT)
 ******************************************************************************/
HDI_STATUS SHIMReopenSPDIFDevice(void)
{
     HDI_STATUS HDIStatus=OK;
     uint8_t  spdiff_index;
     char devName[NDS_MAX_DEV_LENGTH];
     SHIM_SPDIF_FORMATTER *pSpdif = NULL;
    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

     SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");    

    for (spdiff_index = 0;spdiff_index < SHIM_CONFIG_NUM_SPDIF_DEVICES; ++spdiff_index)
     {
    pSpdif = &gSPDIFDevice[spdiff_index];
    sprintf (devName,"%s%d",SPDIF_DEVICE,spdiff_index);

    if((pSpdif->fd = SPDIFF_OPEN(devName, flags)) == -1)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't Re-open %s device, errno = %d ", devName, errno);
        HDIStatus = NOT_OK;
            break;
    }
    else
    {       
            pSpdif->state = SHIM_DEVICE_OPENED;
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIFF formater open sucess for HDMI_OUTPUT");
     }
    }
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %d",HDIStatus);        
     return HDIStatus;
}

/******************************************************************************
 * Function:      SHIMReopenSPDIFDeviceForDevShareMode
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will Re-open the SPDIF device to handle App switch case
 ******************************************************************************/
HDI_STATUS SHIMReopenSPDIFDeviceForDevShareMode(void)
{
    HDI_STATUS HDIStatus=OK;
    uint8_t  spdiff_index;
    char devName[NDS_MAX_DEV_LENGTH];
    SHIM_SPDIF_FORMATTER *pSpdif = NULL;

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY," ");

    for (spdiff_index = 0;spdiff_index < SHIM_CONFIG_NUM_SPDIF_DEVICES; ++spdiff_index)
    {
        if(gSPDIFDevice[spdiff_index].fd == -1)
        {
            pSpdif = &gSPDIFDevice[spdiff_index];
            sprintf (devName,"%s%d",SPDIF_DEVICE,spdiff_index);

            gSPDIFDevice[spdiff_index].audioMode = 1;               /* EVO_2020_Update : Analysis Required */
            gSPDIFDevice[spdiff_index].source = 0;                  /* EVO_2020_Update : Analysis Required */
            gSPDIFDevice[spdiff_index].sourceName.name[0]='\0';     /* EVO_2020_Update : Analysis Required */

            /* EVO_2020_Update : Analysis Required */
            HDIStatus = SHIMSetupSPDIFDevice(devName, &gSPDIFDevice[spdiff_index]);
            if(HDIStatus !=OK)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMSetupSPDIFDevice[%d] Failed retval =%d",spdiff_index,HDIStatus);
                break;
            }

            HDIStatus=SHIMAttachSPDIFDevice(spdiff_index,0);
            if(HDIStatus != OK)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not attach the SPDIF Formatter to the decoder");
                break;
            }

            if(gSPDIFDevice[spdiff_index].is_delay_set)
            {
                HDIStatus=SHIMsetSPDIFDelay(spdiff_index,gSPDIFDevice[spdiff_index].delayApplied);
                if(HDIStatus !=OK)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed setSPDIFDelay[%d]   retval = %d \n",HDIStatus);
                    break;
                }
            }

            HDIStatus= SHIMSetSPDIFAttenuation(spdiff_index, gSPDIFDevice[spdiff_index].attenuation + gSPDIFDevice[spdiff_index].attenuation_offset);
            if(HDIStatus!=OK)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed SHIMSetSPDIFAttenuation [%d] retval =%d",spdiff_index,HDIStatus);
                break;
            }
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIFF formater open sucess for HDMI_OUTPUT");
        }
    }

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %d",HDIStatus);
    return HDIStatus;
}

/******************************************************************************
 * Function:      SHIMCloseSPDIFDeviceForDevShareMode
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the SPDIF device to handle App Switch case
 ******************************************************************************/
HDI_STATUS SHIMCloseSPDIFDeviceForDevShareMode(void)
{
    HDI_STATUS usRetVal=OK;
    int i;

    for(i = 0; i < SHIM_CONFIG_NUM_SPDIF_DEVICES; ++i)
    {
        usRetVal = SPDIFF_CLOSE(gSPDIFDevice[i].fd);
        if(usRetVal != 0)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close SPDIF Device indx %d fd %d", i, gSPDIFDevice[i].fd);
            usRetVal = NOT_OK;
        }
        else
        {
            gSPDIFDevice[i].fd = -1;
            gSPDIFDevice[i].bIsRunning=FALSE;
            gSPDIFDevice[i].sourceName.name[0]='\0';
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED SPDIF Device Successfully indx %d", i);
        }
    }
    return usRetVal;
}

/******************************************************************************
 * Function:      SHIMCloseSPDIFDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the SPDIF device.
 ******************************************************************************/
HDI_STATUS SHIMCloseSPDIFDevice(void)
{
    HDI_STATUS usRetVal=OK;
    int i;

    for(i = 0; i < SHIM_CONFIG_NUM_SPDIF_DEVICES; ++i)
    {   
        usRetVal = SPDIFF_CLOSE(gSPDIFDevice[i].fd);
        if(usRetVal != 0)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close SPDIF Device indx %d fd %d", i, gSPDIFDevice[i].fd);
            usRetVal = NOT_OK;
        }
        else
        {
            gSPDIFDevice[i].fd = -1;
            gSPDIFDevice[i].bIsRunning=FALSE;
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED SPDIF Device Successfully indx %d", i);
        }
    }
    return usRetVal;
}


HDI_STATUS SHIM_PostDigitalAudioDelaytoCore(DIGITAL_AUDIO_OUTPUT output)
{
    HDI_STATUS retval = OK; 

#if defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)
    if(SHIM_CONFIG_NUM_SPDIF_DEVICES < 2)
    {
        if(output == IEC958_OUTPUT)
        {                   
            retval = CORESetIEC958AudioDelayLimit(gSPDIFDevice[0].delayMax);
            if(retval != OK)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"CORESetIEC958AudioDelayLimit returned error. errno = %d", retval);
                retval = NOT_OK;
            }                     
        }
    } 
    else
#endif /* defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)  */
    {
        int spdif_index = 0;
                
        spdif_index = SHIM_GetSPDIFIndexbyOutput(output);
        if (spdif_index == SHIM_CONFIG_NUM_SPDIF_DEVICES)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No proper SPDIF formatter attached to output %d",output);
            return HARDWARE_RESTRICTION;
        }
            
        retval= CORESetDigitalAudioDelayLimit(output,gSPDIFDevice[spdif_index].delayMax);
    
        if(retval != OK)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR," CORESetDigitalAudioDelayLimit  output = %d   max_delay= %d\n", output,((SPDIFCapsV2 *)gSPDIFDevice[spdif_index].capsEx.capability)->delayMax);
            retval = NOT_OK;
        }
    }

    return retval;
 
}

/******************************************************************************
 * Function:      SHIMSetupSPDIFDevice()
 * Inputs:         devName - Identifies the SPDIF device.
 *                    pSpdif - pointer to the SPDIF global data structure
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will open the SPDIF device, retrieves the capabilities and informs the CORE
 *                    maxDelay supported by SPDIF device.
 ******************************************************************************/
static HDI_STATUS SHIMSetupSPDIFDevice(char *devName, SHIM_SPDIF_FORMATTER *pSpdif)
{
    HDI_STATUS retval = OK;

    uint32_t    CapsVersions = 0;
    
    int rv,i=0; 

    int flags = O_RDWR;
#if defined(SHIM_OTT_APPS_DEVICE_SHARING_ENABLED) && defined(O_CLOEXEC)
    flags = flags | O_CLOEXEC;
#endif

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"SPDIF device %s",devName);

    do
    {
        /* Open the SPDIF Device */
        if((pSpdif->fd = SPDIFF_OPEN(devName, flags)) == -1)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Can't open %s device, errno = %d ", devName, errno);
            retval = NOT_OK;
            break;
        }

            pSpdif->state = SHIM_DEVICE_OPENED;                  
        if( NULL == pSpdif->capsEx.capability )
        {
            /* Get the supported versions */                     
            rv = SPDIFF_IOCTL(pSpdif->fd, SPDIF_FORMATTER_GET_CAPS_EX_VERSIONS, &CapsVersions);
            if(rv < 0)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_GET_CAPS_EX_VERSIONS returned error. errno = %d ", errno);
                retval = NOT_OK;
                break;
            }
            pSpdif->capsEx.version = CapsVersions; /*Updtaing the Device Version information in the global variable */



            if(CapsVersions & SPDIF_FORMATTER_CAP_V2)
            {
                SPDIFCapsV2 *pSpdifCaps;                
                SPDIFAttachmentIds connIds;
                pSpdif->capsEx.capabilitySize = sizeof(SPDIFCapsV2);
                pSpdif->capsEx.capability = (SPDIFCapsV2 *)MALLOC(sizeof(SPDIFCapsV2));
                
                if (pSpdif->capsEx.capability == NULL)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory (size = %d bytes) to store SPDIF Caps",sizeof(SPDIFCapsV2));
                    retval = NOT_OK;
                    break;
                }
                
                pSpdifCaps=(SPDIFCapsV2 *)pSpdif->capsEx.capability;                
                /* Get the Caps of the SPDIF device */
                rv = SPDIFF_IOCTL(pSpdif->fd, SPDIF_FORMATTER_GET_CAPS_EX, &pSpdif->capsEx);
                if(rv < 0)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_GET_CAPS_EX returned error. errno = %d ", errno);
                    retval = NOT_OK;
                    break;                    
                }

                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF Caps: features = 0x%x, AttenuationMax = %d, AttenuationStep = %d",pSpdifCaps->features,pSpdifCaps->attenuationMax,pSpdifCaps->attenuationStep);
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF Caps: AudioDecoderConns = %d, AudioMixerConns = %d, DelayMax = %d",pSpdifCaps->numAudioDecoderConnections,pSpdifCaps->numAudioMixerConnections,pSpdifCaps->delayMax);
                pSpdif->delayMax = pSpdifCaps->delayMax;
                connIds.audioDecoderIds=MALLOC(pSpdifCaps->numAudioDecoderConnections*sizeof(uint8_t));
                if (connIds.audioDecoderIds == NULL)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory (size = %d bytes) to store SPDIF audioDecoderConnIds",pSpdifCaps->numAudioDecoderConnections*sizeof(uint8_t));                                        
                    retval = NOT_OK;
                    break;                    
                }

                /* SGM: Check if we have to move connIds to the global structure. If we move this to global structure, remove the free below */
                connIds.audioMixerIds=MALLOC(pSpdifCaps->numAudioMixerConnections*sizeof(uint8_t));
                if (connIds.audioMixerIds == NULL)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory (size = %d bytes) to store SPDIF audioMixerIds",pSpdifCaps->numAudioMixerConnections*sizeof(uint8_t));                                        
                    retval = NOT_OK;
                    break;                    
                }

                /* Get the connection ids of audio decoder and mixer to which the SPDIF Device can connect to */ 
                rv = SPDIFF_IOCTL(pSpdif->fd, SPDIF_FORMATTER_GET_CONNECTION_IDS, &connIds);
                if(rv < 0)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_GET_CAPS_EX returned error. errno = %d ", errno);
                    retval = NOT_OK;
                    break;                    
                }

                /* Print the audioDecoders to which SPDIF Device can connect to */
                for(i=0;i<pSpdifCaps->numAudioDecoderConnections;i++)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF can be connected to AudioDecoder %d ",connIds.audioDecoderIds[i]);
                }

                /* Print the audioMixers to which SPDIF Device can connect to */
                for(i=0;i<pSpdifCaps->numAudioMixerConnections;i++)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF can be connected to audio Mixer %d  ",connIds.audioMixerIds[i]);
                }       
                 free(connIds.audioDecoderIds);
                free(connIds.audioMixerIds);

            }

            else if(CapsVersions & SPDIF_FORMATTER_CAP_V3)
            {
                SPDIFCapsV3 *pSpdifCaps;            
                    SPDIFAttachmentIds connIds;
                pSpdif->capsEx.capabilitySize = sizeof(SPDIFCapsV3);
                pSpdif->capsEx.capability = (SPDIFCapsV3 *)MALLOC(sizeof(SPDIFCapsV3));    
                if (pSpdif->capsEx.capability == NULL)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory (size = %d bytes) to store SPDIF Caps",sizeof(SPDIFCapsV3));                                          
                    retval = NOT_OK;
                    break;                    
                }
                
                pSpdifCaps=(SPDIFCapsV3 *)pSpdif->capsEx.capability;
                /* Get the Caps of the SPDIF device */
                rv = SPDIFF_IOCTL(pSpdif->fd, SPDIF_FORMATTER_GET_CAPS_EX, &pSpdif->capsEx);
                if(rv < 0)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_GET_CAPS_EX returned error. errno = %d ", errno);
                    retval = NOT_OK;
                    break;                    
                }

                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF Caps: features = 0x%x, AttenuationMax = %d, AttenuationStep = %d",pSpdifCaps->features,pSpdifCaps->attenuationMax,pSpdifCaps->attenuationStep);
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF Caps: AudioDecoderConns = %d, AudioMixerConns = %d, DelayMax = %d",pSpdifCaps->numAudioDecoderConnections,pSpdifCaps->numAudioMixerConnections,pSpdifCaps->delayMax);
                pSpdif->delayMax = pSpdifCaps->delayMax;
                
                if (pSpdif->capsEx.version == SPDIF_FORMATTER_CAP_V3)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF Caps: decoderOutputSelections = %d ",pSpdifCaps->decoderOutputSelections);
                }

                connIds.audioDecoderIds=MALLOC(pSpdifCaps->numAudioDecoderConnections*sizeof(uint8_t));
                if (connIds.audioDecoderIds == NULL)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory (size = %d bytes) to store SPDIF audioDecoderConnIds",pSpdifCaps->numAudioDecoderConnections*sizeof(uint8_t));                                        
                    retval = NOT_OK;
                    break;                    
                }

                /* SGM: Check if we have to move connIds to the global structure. If we move this to global structure, remove the free below */
                connIds.audioMixerIds=MALLOC(pSpdifCaps->numAudioMixerConnections*sizeof(uint8_t));
                if (connIds.audioMixerIds == NULL)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory (size = %d bytes) to store SPDIF audioMixerIds",pSpdifCaps->numAudioMixerConnections*sizeof(uint8_t));                                        
                    retval = NOT_OK;
                    break;                    
                }

                /* Get the connection ids of audio decoder and mixer to which the SPDIF Device can connect to */ 
                rv = SPDIFF_IOCTL(pSpdif->fd, SPDIF_FORMATTER_GET_CONNECTION_IDS, &connIds);
                if(rv < 0)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_GET_CAPS_EX returned error. errno = %d ", errno);
                    retval = NOT_OK;
                    break;                    
                }

                /* Print the audioDecoders to which SPDIF Device can connect to */
                for(i=0;i<pSpdifCaps->numAudioDecoderConnections;i++)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF can be connected to AudioDecoder %d ",connIds.audioDecoderIds[i]);
                }

                /* Print the audioMixers to which SPDIF Device can connect to */
                for(i=0;i<pSpdifCaps->numAudioMixerConnections;i++)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF can be connected to audio Mixer %d  ",connIds.audioMixerIds[i]);
                }       
                     free(connIds.audioDecoderIds);
                    free(connIds.audioMixerIds);

            }


            else if(CapsVersions & SPDIF_FORMATTER_CAP_V4)
            {
                SPDIFCapsV4 *pSpdifCaps;
                ConnectionName source_device;
                char sourceName[NDS_MAX_DEV_LENGTH];
                pSpdif->capsEx.capabilitySize = sizeof(SPDIFCapsV4);
                pSpdif->capsEx.capability = (SPDIFCapsV4 *)MALLOC(sizeof(SPDIFCapsV4));
                if (pSpdif->capsEx.capability == NULL)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not allocate memory (size = %d bytes) to store SPDIF Caps",sizeof(SPDIFCapsV4));
                    retval = NOT_OK;
                    break;
                }
                pSpdifCaps=(SPDIFCapsV4 *)pSpdif->capsEx.capability;
                     rv = SPDIFF_IOCTL(pSpdif->fd, SPDIF_FORMATTER_GET_CAPS_EX, &pSpdif->capsEx);
                if(rv < 0)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_GET_CAPS_EX returned error. errno = %d ", errno);
                    retval = NOT_OK;
                    break;
                }
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF Caps: features = 0x%x, AttenuationMax = %d, AttenuationStep = %d",pSpdifCaps->features,pSpdifCaps->attenuationMax,pSpdifCaps->attenuationStep);
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF Caps: numSourceConnections = %d, OutputPCMFormat = %d, DelayMax = %d",pSpdifCaps->numSourceConnections,pSpdifCaps->pcmOutputFormats ,pSpdifCaps->delayMax);
                pSpdif->delayMax = pSpdifCaps->delayMax;
                for(i=0;i<pSpdifCaps->numSourceConnections;i++)
                {
                    source_device.connectionIndex = i;
                    source_device.device.name = sourceName;
                    source_device.device.length = NDS_MAX_DEV_LENGTH;
                    rv = SPDIFF_IOCTL(pSpdif->fd, SPDIF_FORMATTER_GET_SOURCE_CONNECTION_NAME, &source_device);
                    if(rv < 0)
                    {
                        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_GET_SOURCE_CONNECTION_NAME returned error. errno = %d ", errno);
                        retval = NOT_OK;
                        break;
                    }
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SOURCE CONNECTION NAMES are %s",source_device.device.name);
                }
            }

            else 
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SPDIF device does not support V2/V3 CAPS. Supported caps = 0x%x ",CapsVersions);
                retval = NOT_OK;
                break;
            }


            /* Free the memory allocated for audioDecoderIds and audioMixerIds */ 
        }
    }while(0);

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));   
    return retval;
}

/******************************************************************************
 * Function:      SHIM_Configure_SPDIF_Attached_State()
 * Inputs:         decoder - decoder number
 *                     digital_index - Spdif formatter number 
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will configure the SPDIF to desired state i.e Attached Decoder or Attached Mixer state
                 These changes are applicable for CDI Issue21 and above
 ******************************************************************************/

HDI_STATUS SHIM_Configure_SPDIF_Attached_State(DEVICE_NO decoder,uint8_t digital_index, BOOLEAN reattach)
{
    HDI_STATUS retval = OK;
    int rv;
    char temp[NDS_MAX_DEV_LENGTH];

#ifdef ENABLE_VSTB_PROFILE
    memset(temp, '\0', NDS_MAX_DEV_LENGTH);
#endif
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"digital_index is %d",digital_index);

    if((gSPDIFDevice[digital_index].source  ==PASS_THROUGH_AUDIO )||(gSPDIFDevice[digital_index].source  == TRANSCODED_AC3))
    {
        sprintf(temp, "%s%lu", AUDIO_DECODER_DEVICE_X, decoder);
        if((reattach == TRUE) || (!(strcmp(temp,gSPDIFDevice[digital_index].sourceName.name)==0)))
        {
            strcpy( gSPDIFDevice[digital_index].sourceName.name,temp);
            if( gSPDIFDevice[digital_index].state == SHIM_DEVICE_ATTACHED||gSPDIFDevice[digital_index].state == SHIM_DEVICE_CONFIGURED)
            {
                rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_DETACH,0);
                if(rv!=0)
                {
                     SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SPDIF_FORMATTER_DETACH called but not in CONFIGURED STATE");
                     
                }
            }
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF_FORMATTER_DETACH success");
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%s",gSPDIFDevice[digital_index].sourceName.name);
#ifdef ENABLE_VSTB_PROFILE
            gSPDIFDevice[digital_index].sourceName.length = strlen(gSPDIFDevice[digital_index].sourceName.name) + 1;
#endif
            rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_ATTACH_SOURCE, & gSPDIFDevice[digital_index].sourceName);
            if(rv != 0)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_ATTACH_SOURCE returned error. errno = %d ", errno);
                return NOT_OK;
            }
            gSPDIFDevice[digital_index].state = SHIM_DEVICE_ATTACHED;
        }
    }
    else if(gSPDIFDevice[digital_index].source ==DECODED_PCM)
    {
        int channel = 0;
        sprintf(temp, "%s%d",AUDIO_MIXER_DEVICE_BASE, 0);
        if(!(strcmp(temp,gSPDIFDevice[digital_index].sourceName.name)==0))
        {
            strcpy( gSPDIFDevice[digital_index].sourceName.name,temp);
            if( gSPDIFDevice[digital_index].state == SHIM_DEVICE_ATTACHED||gSPDIFDevice[digital_index].state == SHIM_DEVICE_CONFIGURED)
            {
                rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_DETACH,0);
                if(rv!=0)
                {
                     SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SPDIF_FORMATTER_DETACH called but not in CONFIGURED STATE");
                    
                }
                else
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF_FORMATTER_DETACH success");
                }
            }
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"%s",gSPDIFDevice[digital_index].sourceName.name);
#ifdef ENABLE_VSTB_PROFILE
            gSPDIFDevice[digital_index].sourceName.length = strlen(gSPDIFDevice[digital_index].sourceName.name) + 1;
#endif
            rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_ATTACH_SOURCE, & gSPDIFDevice[digital_index].sourceName);
            if(rv != 0)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_ATTACH_SOURCE returned error. errno = %d ", errno);
                return NOT_OK;
            }
            gSPDIFDevice[digital_index].state = SHIM_DEVICE_ATTACHED;
            channel = SPDIF_FORMATTER_FORMAT_PCM_2CH;

            /*SELECT MIXER OUTPUT should be called here*/
            rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_SELECT_MIXER_OUTPUT, &channel);
            if(rv != 0)
            {
                        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_SELECT_MIXER_OUTPUT returned error. errno = %d ", errno);
                retval = NOT_OK;
            }
        }
    }
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"");
    return retval;
}
/******************************************************************************
 * Function:      SHIMConfigureSPDIFMode()
 * Inputs:         decoder - decoder number
 *                     digital_index - Spdif formatter number 
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will configure the MODE (PCM/AC3) of SPDIF device.
 ******************************************************************************/
static HDI_STATUS SHIMConfigureSPDIFMode(DEVICE_NO decoder, uint8_t digital_index, BOOLEAN reattach)
{
    HDI_STATUS retval = OK;
    int rv;
    
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"decoder[%d] digital_index[%d] audiomode[%d] mute[%d]", 
		decoder, digital_index, gSPDIFDevice[digital_index].audioMode,gSPDIFDevice[digital_index].mute);

    do
    {
        /* If SPDIF is currently running (umuted), we have to mute it before we change the mode */
        if (gSPDIFDevice[digital_index].bIsRunning == TRUE)
        {
            rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_MUTE_CONTROL, AUDIO_MUTE);
            if(rv != 0)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_MUTE_CONTROL returned error. errno = %d ", errno);
                retval = NOT_OK;
                break;
            }

            gSPDIFDevice[digital_index].bIsRunning = FALSE;
            gSPDIFDevice[digital_index].state = SHIM_DEVICE_ATTACHED;
        }

        if( gSPDIFDevice[digital_index].capsEx.version >=SPDIF_FORMATTER_CAP_V4)
        {
            rv=SHIM_Configure_SPDIF_Attached_State(decoder,digital_index, reattach);
            if(rv!=OK)
            {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_Configure_To_Attached_State failed ");
                    retval = NOT_OK;
                    break;
            }
            gSPDIFDevice[digital_index].state = SHIM_DEVICE_CONFIGURED;
        }
        else
        {
            rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_SET_AUDIO_MODE_EX, &gSPDIFDevice[digital_index].audioMode);
            if(rv != 0)
            {
               SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_SET_AUDIO_MODE_EX returned error. errno = %d ", errno);
               retval = NOT_OK;
               break;
           }
        }

        {
            if (((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)&& (gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V3))
            ||((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)&& (gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V4))
                )
            {                               
                uint8_t decodeder_output_selection = 0;
                int i;               
                uint32_t  transcodeOutputFormats = 0;
                int num_transcode_output_formats = 0;

                if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
                {
                    AudioDecoderCapsV4 *audio_caps;
                audio_caps = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
                    transcodeOutputFormats = audio_caps->transcodeOutputFormats;
                }
                else if(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
                {
                    AudioDecoderCapsV5 *audio_caps;
                    audio_caps = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                    transcodeOutputFormats = audio_caps->transcodeOutputFormats;
     
                }
                if((gSPDIFDevice[digital_index].source == TRANSCODED_AC3)
#ifndef HDI_DDPLUS_PASSTHROUGH_SUPPORTED                   
                   || (gSPDIFDevice[digital_index].source == UNDECODED_AC3) 
#endif /* HDI_DDPLUS_PASSTHROUGH_SUPPORTED */                   
                )    
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Checking if Decoder supports transcoding");  
        
                        /* It is assumed that trasnscoding will be from AC3_PLUS to AC3 only */
                        if(((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
                            &&((( AudioDecoderCapsV5 *)(gAudioDecoder[decoder].capsEx.capability))->features &AUDIO_DECODER_FEATURE_INLINE_TRANSCODING))
                            ||(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
                            )
                        {
                            if( transcodeOutputFormats & AUDIO_DECODER_TRANSCODE_OUTPUT_AC3)
                            {
                                uint32_t  transcodeOutputFormats = 0;
                                if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
                                {
                                	transcodeOutputFormats = (AudioDecoderCapsV4 *)gAudioDecoder[decoder].capsEx.capability;
                                }
                                else if (gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
                                {
			 		transcodeOutputFormats = (AudioDecoderCapsV5 *)gAudioDecoder[decoder].capsEx.capability;
                                }
			 	
                                num_transcode_output_formats =  CountTranscodeOutputFormats(transcodeOutputFormats);

                                for(i=0; i < num_transcode_output_formats; i++)
                                {
                                    if(gAudioDecoder[decoder].transcodecapsEx[i].transcodeOutputFormat == AUDIO_DECODER_TRANSCODE_OUTPUT_AC3)
                                    {
                                        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Got the encoded formats for the trancode output ");
                                        if(AUDIO_DECODER_ENCODED_AC3_PLUS & gAudioDecoder[decoder].transcodecapsEx[i].encodedFormats)
                                        {
                                            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_LOW,"  Supports AC3 PLUS --> AC3 transcoding ");
                                        }
                                        else
                                        {
                                            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_WARNING," AC3 PLUS --> AC3 transcoding is NOT Supported.  ");
                                    }
                                    break;
                                    }
                                }
                                decodeder_output_selection = SPDIF_FORMATTER_DECODER_TRANSCODED;
                                retval = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_SELECT_DECODER_OUTPUT, &decodeder_output_selection);
                                if(retval != 0)
                                {
                                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_SELECT_DECODER_OUTPUT returned error. errno = %d ", errno);
                                    retval = NOT_OK;
                                    break;
                                }
                            }
                            else
                            {
                                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR," Decoder doesnt support transcoding to AC3");
                                retval = NOT_OK;
                                break;
                            }
                        }
                        
                    }

#ifdef HDI_DDPLUS_PASSTHROUGH_SUPPORTED
                    if(gSPDIFDevice[digital_index].source == PASS_THROUGH_AUDIO)/*check for the source when encoder is in the picture and
                    decoder capabilities are V5 and spdif capabilities are V4*/
                    {
                        decodeder_output_selection = SPDIF_FORMATTER_DECODER_PASSTHROUGH;
                        retval = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_SELECT_DECODER_OUTPUT, &decodeder_output_selection);
                        if(retval != 0)
                        {
                        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_SELECT_DECODER_OUTPUT returned error. errno = %d ", errno);
                        retval = NOT_OK;
                        break;
                        }
                    }
#endif /* HDI_DDPLUS_PASSTHROUGH_SUPPORTED */
                    }

            gSPDIFDevice[digital_index].state = SHIM_DEVICE_CONFIGURED;
        
            if(!gSPDIFDevice[digital_index].bIsRunning && gSPDIFDevice[digital_index].mute)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR," No need set the Spdif formatter to mute cause its already in muted state \n");

            }
            else
            {
                rv = SPDIFF_IOCTL(gSPDIFDevice[digital_index].fd, SPDIF_FORMATTER_MUTE_CONTROL, gSPDIFDevice[digital_index].mute);
                if(rv != 0)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_MUTE_CONTROL returned error. errno = %d ", errno);
                    retval = NOT_OK;
                    break;
                }
            }
            if(retval==OK)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully configured the SPDIF device to mode %d",gSPDIFDevice[digital_index].audioMode);
                gSPDIFDevice[digital_index].bIsRunning = (gSPDIFDevice[digital_index].mute == 0) ? TRUE : FALSE;
                if (gSPDIFDevice[digital_index].bIsRunning == TRUE)
                {
                    gSPDIFDevice[digital_index].state = SHIM_DEVICE_RUNNING;
                }
            }
        }
    }while(0);

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));           
    return retval;
}

/******************************************************************************
 * Function:      SHIMAttachSPDIFDevice()
 * Inputs:         decoderNumber - decoder number 
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to connect the SPDIFF device to the specified decoder.
 ******************************************************************************/
HDI_STATUS SHIMAttachSPDIFDevice(int iSPDIFindex,int decoderNumber)
{
    HDI_STATUS retval = OK;
    int rval;

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"decoderNumber = %d ",decoderNumber);

    /* SATISH we have to attach both audio decoder and mixer so that we can operate PCM and Passthrough*/
    gSPDIFDevice[iSPDIFindex].attachments.audioDecoderId = decoderNumber;
    /* SATISH TBD find the proper audio mixerId */
    gSPDIFDevice[iSPDIFindex].attachments.audioMixerId=0;

    if( gSPDIFDevice[iSPDIFindex].capsEx.version< SPDIF_FORMATTER_CAP_V4)
    {
    rval = SPDIFF_IOCTL(gSPDIFDevice[iSPDIFindex].fd, SPDIF_FORMATTER_ATTACH_EX, &gSPDIFDevice[iSPDIFindex].attachments);
    if(rval != 0)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_ATTACH_EX returned error. errno = %d ",errno);
        retval = NOT_OK;
    }
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully attached the SPDIF Device to decoder and mixer");
        gSPDIFDevice[iSPDIFindex].state = SHIM_DEVICE_ATTACHED;
    }
        if(retval==OK)
    {                       
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully attached the SPDIF Device to decoder and mixer");        
//removing SHIM_DEVICE_ATTACHED state setting here as for v4 or greater capability it is not done above,
//And causing issue CDI ioctl failure as it is not as per Spec
        retval = SHIMConfigureSPDIFMode(decoderNumber, iSPDIFindex, FALSE);
        if(retval != OK)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not configure the mode of SPDIF device(%d) ",iSPDIFindex);
            retval = NOT_OK;
        }
    }

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));               
    return retval;
}

HDI_STATUS SHIMDeattachSPDIFDevice( int iSPDIFindex,int decoderNumber )
{
   HDI_STATUS retval = OK;
   int temp = 0,rv;

   SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"iSPDIFindex:%d decoder:%d state:%d",iSPDIFindex,decoderNumber,gSPDIFDevice[iSPDIFindex].state);

   if ( OK == retval ) 
  {
   if ( gSPDIFDevice[iSPDIFindex].state == SHIM_DEVICE_ATTACHED )
   {
      if ( gSPDIFDevice[iSPDIFindex].attachments.audioDecoderId == decoderNumber )
       {
   /*If running move to configured state before */     
    /* If SPDIF is currently running (umuted), we have to mute it before we change the mode */
    if (gSPDIFDevice[iSPDIFindex].bIsRunning == TRUE)
    {
        rv = SPDIFF_IOCTL(gSPDIFDevice[iSPDIFindex].fd, SPDIF_FORMATTER_MUTE_CONTROL, AUDIO_MUTE);
        if(rv != 0)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_MUTE_CONTROL returned error. errno = %d ", errno);
            retval = NOT_OK;
        }
        gSPDIFDevice[iSPDIFindex].bIsRunning = FALSE;        
        gSPDIFDevice[iSPDIFindex].state = SHIM_DEVICE_ATTACHED;            
    }    

          retval = SPDIFF_IOCTL(gSPDIFDevice[iSPDIFindex].fd, SPDIF_FORMATTER_DETACH, temp);
          if(retval != 0)
          {
              SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_DETACH returned error. errno = %d ",errno);
              retval = NOT_OK;
          }
          else
          {
              gSPDIFDevice[iSPDIFindex].state = SHIM_DEVICE_CONFIGURED;
              SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"IOCTL SPDIF_FORMATTER_DETACH sucess");
          }
      }
      else
      {
         SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"iSPDIFindex:%d is not attached to decoder:%d",iSPDIFindex,decoderNumber);
         retval = NOT_OK;
      }
   }
   else
   {
      SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"iSPDIFF is not in attached state");      
      retval = NOT_OK;
   }
 } 

      SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"retval:%d",retval);
   
   return retval;
}

/******************************************************************************
 * Function:      SHIMDigitalAudioOutputMuteControl()
 * Inputs:         muteStatus - Indicates if device has to be muted or un-muted
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API will either MUTE/UN-MUTE the audio output device.
 ******************************************************************************/
HDI_STATUS SHIMDigitalAudioOutputMuteControl(SHIM_MUTE_STATUS muteStatus)
{
    int rv,iSPDIFindex;
    HDI_STATUS retval = OK;

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_INTERNAL_ENTRY,"muteStatus = %s ",((muteStatus==AUDIO_UN_MUTE)?"UN_MUTE":"MUTE"));

    for(iSPDIFindex = 0; iSPDIFindex < SHIM_CONFIG_NUM_SPDIF_DEVICES; iSPDIFindex++)
    {
        if (muteStatus != gSPDIFDevice[iSPDIFindex].mute)
        {
            if( gSPDIFDevice[iSPDIFindex].state != SHIM_DEVICE_CLOSED && 
                    gSPDIFDevice[iSPDIFindex].fd > 0)
            {
                rv = SPDIFF_IOCTL(gSPDIFDevice[iSPDIFindex].fd, SPDIF_FORMATTER_MUTE_CONTROL, muteStatus);
                if(rv != 0)
                {
                    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"IOCTL SPDIF_FORMATTER_MUTE_CONTROL (mute = %d) returned error. errno = %d",muteStatus,errno);
                    retval = NOT_OK;
                }
                else
                {
                    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_DEBUG_HIGH,"Successfully configured the SPDIF mute control ");
                    
                    gSPDIFDevice[iSPDIFindex].mute = muteStatus;                
                    gSPDIFDevice[iSPDIFindex].bIsRunning = (gSPDIFDevice[iSPDIFindex].mute == AUDIO_UN_MUTE) ? TRUE : FALSE;

                    if (gSPDIFDevice[iSPDIFindex].bIsRunning == TRUE)
                    {
                        gSPDIFDevice[iSPDIFindex].state = SHIM_DEVICE_RUNNING;
                    }
                    else
                    {
                        gSPDIFDevice[iSPDIFindex].state = SHIM_DEVICE_CONFIGURED;
                    }
                }
            }
            else
            {
                retval= NOT_OK;
                SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Can't set the mute control!! SPDIFDevice index[%d] state[%d] fd[%d]",iSPDIFindex, gSPDIFDevice[iSPDIFindex].state, gSPDIFDevice[iSPDIFindex].fd);
            }            
        }
        else
        {
            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_DEBUG_HIGH,"SPDIF Device %d is already in %s state. Skipping the configuration",iSPDIFindex,((muteStatus == AUDIO_UN_MUTE)?"RUNNING(UNMUTED)":"MUTED"));
        }
    }

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));           
    return retval;
}


HDI_STATUS SHIMsetSpdifDefaultAttenuationOffset(int idx,int16_t attenuation_offset)
{
    int status=OK;
    int16_t attenuation;
    if(gSPDIFDevice[idx].fd != -1)
    {
        attenuation=attenuation_offset + gSPDIFDevice[idx].attenuation;/*add the attenuation offset */

        status=SHIMSetSPDIFAttenuation(idx, attenuation);
        if(status==OK)
        {
            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"setSpdifDefaultAttenuation: idx= %d setAudioSpdifAttenuation success\n",idx);
        }
        else
        {
           SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"setSpdifDefaultAttenuation: index= %d setAudioSpdifAttenuation ioctl() failed, status=%d\n", idx,status);

        }
        gSPDIFDevice[idx].attenuation_offset=attenuation_offset;
    }
    else
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"setSpdifDefaultAttenuation:  index = %d spdif fd is -1\n",idx);
        status = NOT_OK;
    }

    return status;
}


HDI_STATUS SHIMSetSPDIFAttenuation(int spdif_index, int16_t attenuation)
{
    int rval;
    HDI_STATUS status=OK;

    int16_t attenuationMax=0;

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"spdif index=%d,total attenuation=%d",spdif_index,attenuation);

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"attenuation offset=%d",gSPDIFDevice[spdif_index].attenuation_offset);
    
    if(gSPDIFDevice[spdif_index].capsEx.version == SPDIF_FORMATTER_CAP_V2)
    {
        attenuationMax = ((SPDIFCapsV2 *)(gSPDIFDevice[spdif_index].capsEx.capability))->attenuationMax; 
    }

    else if(gSPDIFDevice[spdif_index].capsEx.version == SPDIF_FORMATTER_CAP_V3)
    {
        attenuationMax = ((SPDIFCapsV3 *)(gSPDIFDevice[spdif_index].capsEx.capability))->attenuationMax; 
    }


    else if(gSPDIFDevice[spdif_index].capsEx.version == SPDIF_FORMATTER_CAP_V4)
    {
        attenuationMax = ((SPDIFCapsV4 *)(gSPDIFDevice[spdif_index].capsEx.capability))->attenuationMax;
    }          


    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"attenuation MAX=%d",attenuationMax);
    if(attenuation < attenuationMax)
    {
       attenuation = attenuationMax;                      
    }
    if(attenuation > 0)
    {
        attenuation=0;
    }

    rval = SPDIFF_IOCTL(gSPDIFDevice[spdif_index].fd, SPDIF_FORMATTER_SET_ATTENUATION_EX, &attenuation);
    if (rval< 0)
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"setAudioSpdifAttenuation SPDIF_FORMATTER_SET_ATTENUATION_EX ioctl() failed, errno=%d\n", errno);
        status=NOT_OK;
    }
 

   
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"status=%d",status);
    return status;

}
HDI_STATUS SHIMsetSPDIFDelay(int spdif_index,uint16_t delay)
{
    int rval;
    rval = SPDIFF_IOCTL(gSPDIFDevice[spdif_index].fd, SPDIF_FORMATTER_SET_DELAY_EX, &delay);
    if(rval < 0)
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_ERROR," IOCTL SPDIF_FORMATTER_SET_DELAY_EX returned error. errno=%d ", rval);
        return NOT_OK;
    }
    else
    {
        gSPDIFDevice[spdif_index].delayApplied=delay;
    }

    return OK;

}


/******************************************************************************
 * Function:      SHIMSetDigitalAttenuation()
 * Inputs:         left_level - Audio level to be applied on the left channel
 *                    right_level - Audio level to be applied on the right channel
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This API is used to control the volume on the digital devices.
 ******************************************************************************/
HDI_STATUS SHIMSetDigitalAudioLevels(BYTE left_level, BYTE right_level)
{
    int16_t attenuation,attenuationMax,attenuationMultiple;
    HDI_STATUS retval=OK;   
    int32_t iSPDIFindex;

#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
	int32_t hdmi_index;
#endif

#ifdef SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL
    int16_t max_attenuation=-SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL;/*configured maximum attenuation to be applied*/
    int16_t total_max_attenuation=0;/*variable to store total attenuation i.e configured mx attenuation + TB11 attenuation*/
#endif

#if  defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)    
    int32_t iec_index;
#endif /* SHIM_CONFIG_SPDIF_CINCH_SUPPORT || SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT */

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_INTERNAL_ENTRY,"left_level = %d, right_level = %d", left_level, right_level);   

    if (gSPDIFVolumeControl == NO_VOLUME_CONTROL)
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Digital volume control is not enabled");
        return OK;
    }

#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
  hdmi_index = SHIM_GetSPDIFIndexbyOutput(HDMI_OUTPUT);
#endif
            /*choose spdif formatter0 or 1 depending on IEC958_OUTPUT */
#if  defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)
    iec_index = SHIM_GetSPDIFIndexbyOutput(IEC958_OUTPUT);
    if (iec_index == SHIM_CONFIG_NUM_SPDIF_DEVICES)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No proper SPDIFF formatrer for the IEC958_OUTPUT");
        return HARDWARE_RESTRICTION;
    }
#endif /* SHIM_CONFIG_SPDIF_CINCH_SUPPORT || SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT */
    
    for (iSPDIFindex=0;iSPDIFindex<SHIM_CONFIG_NUM_SPDIF_DEVICES;iSPDIFindex++)
    {
#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING    
		gSPDIFDevice[iSPDIFindex].last_set_volume = left_level;
#endif
        
#if  defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)
        if ((iSPDIFindex==iec_index) && (gSPDIFVolumeControl == NO_VOLUME_CONTROL_ON_SPDIF))
        {
            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"NO_VOLUME_CONTROL_ON_SPDIF is enabled, hence skipping volume control on spdiff formatter");                     
            continue;
        }
#endif /* SHIM_CONFIG_SPDIF_CINCH_SUPPORT || SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT */

#ifdef SHIM_CONFIG_DOLBY_TB11_LEVEL_MATCHING
#ifdef SHIM_CONFIG_VOLUME_CONTROL_OFF
        if(((gSPDIFDevice[iSPDIFindex].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3)||(gSPDIFDevice[iSPDIFindex].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3_PLUS))&&(iec_index==iSPDIFindex))
        {
            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"NO_VOLUME_CONTROL_ON SPDIF ");         

            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"LAST SET VOLUME is %d",gSPDIFDevice[iSPDIFindex].last_set_volume);
            continue;
        }
    
        if(((gSPDIFDevice[iSPDIFindex].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3)||(gSPDIFDevice[iSPDIFindex].user_set_mode==DIGITAL_AUDIO_USER_PREF_AC3_PLUS))&&(hdmi_index==iSPDIFindex))
        {
            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"NO_VOLUME_CONTROL_ON HDMI ");         
           
			SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"LAST SET VOLUME is %d",gSPDIFDevice[iSPDIFindex].last_set_volume);
            continue;
        }       
#endif
#endif

        if(gSPDIFDevice[iSPDIFindex].capsEx.version == SPDIF_FORMATTER_CAP_V2)
        {
            SPDIFCapsV2 *pSpdifCaps;
            pSpdifCaps=(SPDIFCapsV2 *)gSPDIFDevice[iSPDIFindex].capsEx.capability;
            attenuationMax = pSpdifCaps->attenuationMax;
            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Spdif->attenuationMax Value is %d",pSpdifCaps->attenuationMax);                     

            /* Check if the spdiff device supports ATTENUATION CONTROL */ 
            if(pSpdifCaps->features & SPDIF_FORMATTER_FEATURE_EXTENDED_ATTENUATION_CONTROL)
            {
                attenuationMultiple=attenuationMax/EPG_MAX_VOLUME;
                if(attenuationMultiple < 0)
                {
                    attenuationMultiple*=-1;  /* AttenuationMultiple should be positive */
                }

                if(left_level == EPG_MAX_VOLUME)
                {
                    attenuation=gSPDIFDevice[iSPDIFindex].attenuation_offset;
                }  
                else if(left_level==EPG_MIN_VOLUME)
                {
                    attenuation=attenuationMax;
                } 
                else
                {
#ifndef SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL
                    attenuation=20*(log((left_level*1.0)/EPG_MAX_VOLUME)/log(10.0))*100;

                    attenuation=attenuation+gSPDIFDevice[iSPDIFindex].attenuation_offset;
#else
                    total_max_attenuation = max_attenuation+gSPDIFDevice[iSPDIFindex].attenuation_offset;

                    if(pSpdifCaps->attenuationMax > total_max_attenuation)
                    {
                        total_max_attenuation=pSpdifCaps->attenuationMax;
                    }
                    attenuation=total_max_attenuation- (total_max_attenuation/EPG_MAX_VOLUME)*left_level;/*This formulae results in linear attenuation as per project requirements*/
#endif/*SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL*/
                }  

                SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Digital attenuation on SPDIFF (%d) calculated is %d ",iSPDIFindex,attenuation);       

                if ((attenuation >= attenuationMax) && (attenuation <= 0))
                {
        
                           
                    /* Attenuation value should always be a multiple of attenuationStep, hence round it off */                  
                    if(attenuation % (pSpdifCaps->attenuationStep))
                    {
                        attenuation -= (attenuation % (pSpdifCaps->attenuationStep));
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Digital attentuation %d is not multiple of step %d  ",attenuation,pSpdifCaps->attenuationStep);
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Digital attenuation rounded off is %d",attenuation);                             
                    }

                    retval= SHIMSetSPDIFAttenuation(iSPDIFindex,attenuation); 
                    if(retval != OK)
                    {
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH," SHIMSetSPDIFAttenuation returned error. errno=%d ", retval);
                        retval=NOT_OK;
                    }
                     else
                    {
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"SHIMSetSPDIFAttenuation SUCCESS");
                        gSPDIFDevice[iSPDIFindex].attenuation=attenuation-gSPDIFDevice[iSPDIFindex].attenuation_offset;/*updating the global digital attenuation parameter*/
                    }
                }
                else
                {
                    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Attenuation calculated %d is not in the valid range [%d to 0]  ",attenuation,attenuationMax);
                }
            }
            else
            {
                SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Digital attentuation not supported");
                retval = FEATURE_NOT_SUPPORTED;     
            }

        }

        else if((gSPDIFDevice[iSPDIFindex].capsEx.version == SPDIF_FORMATTER_CAP_V3)||(gSPDIFDevice[iSPDIFindex].capsEx.version == SPDIF_FORMATTER_CAP_V4))
        {
            uint32_t  features=0;            
            uint16_t  attenuationStep=0;
            if(gSPDIFDevice[iSPDIFindex].capsEx.version == SPDIF_FORMATTER_CAP_V3)
            {
                /*SPDIFCapsV3 *pSpdifCaps;
                pSpdifCaps      =(SPDIFCapsV3 *)gSPDIFDevice[iSPDIFindex].capsEx.capability;*/
                attenuationStep = ((SPDIFCapsV3 *)gSPDIFDevice[iSPDIFindex].capsEx.capability)->attenuationStep;
                attenuationMax  = ((SPDIFCapsV3 *)gSPDIFDevice[iSPDIFindex].capsEx.capability)->attenuationMax;
                features        = ((SPDIFCapsV3 *)gSPDIFDevice[iSPDIFindex].capsEx.capability)->features;
            }
              else if(gSPDIFDevice[iSPDIFindex].capsEx.version == SPDIF_FORMATTER_CAP_V4)
            {
             //   SPDIFCapsV4 *pSpdifCaps;
               // pSpdifCaps      =(SPDIFCapsV4 *)gSPDIFDevice[iSPDIFindex].capsEx.capability;
                attenuationStep = ((SPDIFCapsV4 *)gSPDIFDevice[iSPDIFindex].capsEx.capability)->attenuationStep;
                attenuationMax  = ((SPDIFCapsV4 *)gSPDIFDevice[iSPDIFindex].capsEx.capability)->attenuationMax;
                features        = ((SPDIFCapsV4 *)gSPDIFDevice[iSPDIFindex].capsEx.capability)->features;
            }

            /* Check if the spdiff device supports ATTENUATION CONTROL */ 
            if(features & SPDIF_FORMATTER_FEATURE_EXTENDED_ATTENUATION_CONTROL)
            {
                attenuationMultiple=attenuationMax/EPG_MAX_VOLUME;
                if(attenuationMultiple < 0)
                {
                    attenuationMultiple*=-1;  /* AttenuationMultiple should be positive */
                }

                if(left_level == EPG_MAX_VOLUME)
                {
                    attenuation=gSPDIFDevice[iSPDIFindex].attenuation_offset;
                }  
                else if(left_level==EPG_MIN_VOLUME)
                {
                    attenuation=attenuationMax;
                } 
                else
                {
#ifndef SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL
                    attenuation=20*(log((left_level*1.0)/EPG_MAX_VOLUME)/log(10.0))*100;
                    attenuation=attenuation+gSPDIFDevice[iSPDIFindex].attenuation_offset;
#else
                    total_max_attenuation = max_attenuation+gSPDIFDevice[iSPDIFindex].attenuation_offset;
                    if(attenuationMax > total_max_attenuation)
                    {
                        total_max_attenuation=attenuationMax;
                    }
                    attenuation=total_max_attenuation- (total_max_attenuation/EPG_MAX_VOLUME)*left_level;/*This formulae results in linear attenuation as per project requirements*/
#endif/*SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL*/
                }  

                SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Digital attenuation on SPDIFF (%d) calculated is %d ",iSPDIFindex,attenuation);       

                if ((attenuation >= attenuationMax) && (attenuation <= 0))
                {
                   
                    /* Attenuation value should always be a multiple of attenuationStep, hence round it off */                  
                    if(attenuation % (attenuationStep))
                    {
                        attenuation -= (attenuation % (attenuationStep));
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Digital attentuation %d is not multiple of step %d  ",attenuation,attenuationStep);
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"Digital attenuation rounded off is %d",attenuation);                             
                    }

                     retval= SHIMSetSPDIFAttenuation(iSPDIFindex,attenuation);          

                    if(retval != OK)
                    {
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH," SHIMSetSPDIFAttenuation returned error. errno=%d ", retval);
                        retval=NOT_OK;
                    }
                    else
                    {
                        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_DEBUG_HIGH,"SHIMSetSPDIFAttenuation SUCCESS");
                        /*This is updated outside, as we have case of TB11 where setAudioSpdifAttenuation should not set this valuel*/
                         gSPDIFDevice[iSPDIFindex].attenuation=attenuation -gSPDIFDevice[iSPDIFindex].attenuation_offset;/*updating the global digital attenuation parameter*/
                    }
                }
                else
                {
                    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Attenuation calculated %d is not in the valid range [%d to 0]  ",attenuation,attenuationMax);
                }
            }
            else
            {
                SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_ERROR,"Digital attentuation not supported");
                retval = FEATURE_NOT_SUPPORTED;     
            }
        }        
    }

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_ATTENUATION,SHIM_LOG_INTERNAL_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));
    return retval;
}

HDI_STATUS SHIMOperateSPDIFFormatter(int iSPDIFindex,OPERATING_MODES  mode )
{
    HDI_STATUS retval=OK;
    int decoder=0;
    char spdifDev[NDS_MAX_DEV_LENGTH];

    do
    {
        if(mode == STANDBY_MODE)
        {
            /*close spdif device*/
            if(gSPDIFDevice[iSPDIFindex].state != SHIM_DEVICE_CLOSED)
            {
                retval=close(gSPDIFDevice[iSPDIFindex].fd);
                if(retval != 0 )
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Close of spdif[%d]  failed errno= %d\n",iSPDIFindex,errno);
                    retval=NOT_OK;
                    break;
                }
                else
                {
                    gSPDIFDevice[iSPDIFindex].fd=-1;
                    gSPDIFDevice[iSPDIFindex].bIsRunning=FALSE;
                    gSPDIFDevice[iSPDIFindex].state = SHIM_DEVICE_CLOSED;  
                    gSPDIFDevice[iSPDIFindex].sourceName.name[0]='\0';
                }
            }
            else
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Spdif[%d] fd is already -1\n",iSPDIFindex);
            }
        }      
        else
        {
            if(gSPDIFDevice[iSPDIFindex].state == SHIM_DEVICE_CLOSED)
            {
                if(iSPDIFindex == 0)
                {
                    strcpy(spdifDev,SPDIF_DEVICE_0);
                }
                else
                {
                    strcpy(spdifDev,SPDIF_DEVICE_0);
                }
                retval = SHIMSetupSPDIFDevice(spdifDev, &gSPDIFDevice[iSPDIFindex]);  

                if(retval !=OK)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed SHIMSetupSPDIFDevice[%d] retval =%d",iSPDIFindex,retval);
                    break;
                }

                decoder=0;
                retval=SHIMAttachSPDIFDevice(iSPDIFindex,decoder);
                if(retval != OK) 
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Could not attach the SPDIF Formatter to the decoder");
                    break;
                }                                           
                                             
                if(gSPDIFDevice[iSPDIFindex].is_delay_set)
                {
                    retval=SHIMsetSPDIFDelay(iSPDIFindex,gSPDIFDevice[iSPDIFindex].delayApplied);
                    if(retval !=OK)
                    {
                        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed setSPDIFDelay[%d]   retval = %d \n",retval);
                        break;
                    }
                }                        

                retval= SHIMSetSPDIFAttenuation(iSPDIFindex, gSPDIFDevice[iSPDIFindex].attenuation + gSPDIFDevice[iSPDIFindex].attenuation_offset);
                

                if(retval!=OK)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed SHIMSetSPDIFAttenuation [%d] retval =%d",iSPDIFindex,retval);
                    break;
                }
            }
            else
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDIF[%d] is already turned on \n",iSPDIFindex);
                retval=OK;
                /* break;  */
            }
        }     
    }while(0);

    return retval;

}
#endif
/****************************************************************************
 * Function:      HDISetDigitalAudioDelay()
 * Inputs:         output - IEC 958 digital audio ouput /HDMI output 
 *                    Delay - delay in ms to be applied on the IEC958 (SPDIF) /HDMI device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function allows to set the audio delay to be applied on the IEC958(SPDIF) device                 
 ****************************************************************************/

HDI_STATUS HDISetDigitalAudioDelay( DIGITAL_AUDIO_OUTPUT output, USHORT Delay)
{
    int rval = 0;
    int digital_index =0;

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_ENTRY,"output :%d and Delay = %d ",output, Delay);
#ifdef SPDIF_SUPPORTED
#if defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)
    if(SHIM_CONFIG_NUM_SPDIF_DEVICES < 2)
    {
        return FEATURE_NOT_SUPPORTED;
    }
#endif  /*defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)*/
    
    if(output != IEC958_OUTPUT && output !=HDMI_OUTPUT)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid output value (%d) passed. ",output);         
        return PARAMETER_ERROR;   
    }

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_ENTRY,"Delay = %d ",Delay);

    /*choose spdif formatter0 or 1 depending on output */
    digital_index = SHIM_GetSPDIFIndexbyOutput(output);
    if (digital_index == SHIM_CONFIG_NUM_SPDIF_DEVICES)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No proper SPDIFF formatrer for the output %d",output);
        return HARDWARE_RESTRICTION;
    }
        
    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_DEBUG_HIGH,"MAX delay supported = %d ", gSPDIFDevice[digital_index].delayMax);

    if(((gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V2) && (!((((SPDIFCapsV2 *)(gSPDIFDevice[digital_index].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL)))

        || ((gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V3) && (!((((SPDIFCapsV3 *)(gSPDIFDevice[digital_index].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL)))


    ||((gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V4)
            && (!((((SPDIFCapsV4 *)(gSPDIFDevice[digital_index].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL)))

    )
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_ERROR,"Audio Delay Feature is not supported ");
        return FEATURE_NOT_SUPPORTED;
    }

    if(Delay > gSPDIFDevice[digital_index].delayMax)
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_ERROR,"Delay (%d) is higher than the MAX (%d) supported",Delay,gSPDIFDevice[digital_index].delayMax);
        return PARAMETER_ERROR;
    }

    ENTER_PROTECTED_AUDIO_OUT();
    
    rval=SHIMsetSPDIFDelay(digital_index,Delay);
    if(rval != OK)
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_ERROR,"SHIMsetSPDIFDelay returned failure ratval = %d ", rval);
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_EXIT,"Status : ERROR");
        LEAVE_PROTECTED_AUDIO_OUT();
        return NOT_OK;
    }
    gSPDIFDevice[digital_index].is_delay_set=TRUE;

    LEAVE_PROTECTED_AUDIO_OUT();
    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_EXIT,"Status : SUCCESS");
    return OK;
#else
    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_EXIT,"Status : FEATURE_NOT_SUPPORTED, define SPDIF_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;

#endif
}
/******************************************************************************
 * Function:      HDISetIEC958AudioDelay()
 * Inputs:         Delay - delay in ms to be applied on the IEC956 (SPDIF) device
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function allows to set the audio delay to be applied on the IEC958(SPDIF) device                 
 ******************************************************************************/
HDI_STATUS HDISetIEC958AudioDelay(USHORT Delay)
{
    int rval = 0;
    int digital_index =0;

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_ENTRY,"Delay = %d ",Delay);

    /*choose spdif formatter0 or 1 depending on output */
    #if  defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)
    digital_index = SHIM_GetSPDIFIndexbyOutput(IEC958_OUTPUT);
    if (digital_index == SHIM_CONFIG_NUM_SPDIF_DEVICES)
    {
        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"No proper SPDIFF formatrer for the IEC958_OUTPUT");
        return HARDWARE_RESTRICTION;
    }
    #endif /* SHIM_CONFIG_SPDIF_CINCH_SUPPORT || SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT*/
#ifdef SPDIF_SUPPORTED

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_DEBUG_HIGH,"MAX delay supported = %d ", gSPDIFDevice[digital_index].delayMax);

    if(((gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V2) 
        && (!((((SPDIFCapsV2 *)(gSPDIFDevice[digital_index].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL)))
        ||((gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V3) 
        && (!((((SPDIFCapsV3 *)(gSPDIFDevice[digital_index].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL))) 

        ||((gSPDIFDevice[digital_index].capsEx.version == SPDIF_FORMATTER_CAP_V4)
        && (!((((SPDIFCapsV4 *)(gSPDIFDevice[digital_index].capsEx.capability))->features) & SPDIF_FORMATTER_FEATURE_EXTENDED_DELAY_CONTROL)))

        )
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_ERROR,"Audio Delay Feature is not supported ");
        return FEATURE_NOT_SUPPORTED;
    }

    if(Delay > gSPDIFDevice[digital_index].delayMax)
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_ERROR,"Delay (%d) is higher than the MAX (%d) supported",Delay,gSPDIFDevice[digital_index].delayMax);
        return PARAMETER_ERROR;
    }

    ENTER_PROTECTED_AUDIO_OUT();
    
    rval=SHIMsetSPDIFDelay(digital_index,Delay);
    if(rval != OK)
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_ERROR,"SHIMsetSPDIFDelay returned failure ratval = %d ", rval);
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_EXIT,"Status : ERROR");
        LEAVE_PROTECTED_AUDIO_OUT();
        return NOT_OK;
    }
    gSPDIFDevice[digital_index].is_delay_set=TRUE;

    LEAVE_PROTECTED_AUDIO_OUT();
    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_EXIT,"Status : SUCCESS");
    return OK;
#else
    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_EXIT,"Status : FEATURE_NOT_SUPPORTED, define SPDIF_SUPPORTED");
    return FEATURE_NOT_SUPPORTED;
#endif
}

/*********************************************************************
 * Function: HDISHIM_IsPassThroughAudioOnHDMI
 *
 * Description    Returns a boolean value - if current HDMI device audio mode is passthrough or not.
 *
 * Returns        TRUE or FALSE
 *
 *********************************************************************/
BOOLEAN HDISHIM_IsPassThroughAudioOnHDMI(void)
{
    BOOLEAN is_pass_through_audio = FALSE;
#ifdef SPDIF_SUPPORTED
    uint8_t digital_index = 0;
    digital_index = SHIM_GetSPDIFIndexbyOutput(HDMI_OUTPUT);
    if( (digital_index != SHIM_CONFIG_NUM_SPDIF_DEVICES) && (gSPDIFDevice[digital_index].audioMode == DIGITAL_AUDIO_MODE_IEC61937))
    {
        is_pass_through_audio = TRUE;
    }
#endif

    return is_pass_through_audio;
}

/******************************************************************************
 * Function:      HDISetDigitalAudioSourceXt()
 * Inputs:         decoder - decoder id used by the digital audio output device
 *                    output - IEC 958 digital audio ouput /HDMI output 
 *                    source - Indicates if SPDIF device has to do a passthrough (UNDECODED_AC3) or 
 *                    decode the audio (DECODED_PCM)
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This allows the core to select the data source for the IEC 958 digital audio output/HDMI output from the ST
 * ******************************************************************************/
HDI_STATUS HDISetDigitalAudioSourceXt(DEVICE_NO decoder,
                                      DIGITAL_AUDIO_OUTPUT output, 
                                      DIGITAL_AUDIO_SOURCES source)
{
    uint8_t digital_index = 0;
    HDI_STATUS retval = OK;
    XCONNECTION xConnection;    
    uint8_t audioMode = 0;    
    uint8_t temp_audioMode = 0;
    DIGITAL_AUDIO_SOURCES temp_source = 0;
    BOOLEAN reattach = FALSE;

    DEVICE_NO audioDecoderNo;

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical decoder = %d, output %d and  source is %d ",
		decoder,output,source);


    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"isPrimary[%d] videodecoder[%d] audiodecoder[%d] ",
	gSHIMDecoderContext[decoder].decoderContext.isPrimary,
	gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr,
	gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr);

#ifdef SPDIF_SUPPORTED
#if defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)
    if(SHIM_CONFIG_NUM_SPDIF_DEVICES < 2)
    {
            retval=FEATURE_NOT_SUPPORTED;
    } 
    else
#endif /* defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)  */    
    {
        do
        {
            if(!IS_VALID_LOGICAL_DECODER(decoder))
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid decoder id (%d) passed. ",decoder);
                retval = PARAMETER_ERROR;
                break;
            }

		audioDecoderNo = gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

		if ( !IS_VALID_AUDO_DECODER(audioDecoderNo))
		{
			AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"isPrimary[%d] logical decoder[%d] audioDecoderNo[%d]",
					gSHIMDecoderContext[decoder].decoderContext.isPrimary, decoder,
					audioDecoderNo );
			return PARAMETER_ERROR;
		}
			
#ifdef SHIM_ENABLE_DAI_SDK_SWTSP
            /* DMT4 platforms doesn't support AC3 decoding. In stereo(DECODED_PCM) user preference,
             * configure the AC3 codec and start the audio decoder causing abnormal states in
             * audio driver. This will lead the macro blocks in video and no audio further channel
             * changes. If set the DD PASS_THROUGH user preference, AV is good in all the channel
             * changes. So always configure the DD PASS_THROUGH for AC3 codec only for AC3
             * decoding not supported platforms.
             */
            if ((gAudioDecoder[audioDecoderNo].config.encodedFormat == AUDIO_DECODER_ENCODED_AC3) &&
               (source == DECODED_PCM) &&
               (FALSE == SHIM_SwtspIsDolbyAudioDecodingSupported()))
            {
                source = PASS_THROUGH_AUDIO;
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,"Forcing DECODED_PCM to PASS_THROUGH_AUDIO source");
            }
#endif /* SHIM_ENABLE_DAI_SDK_SWTSP */

            /* BEGIN_IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH */
            /* PURPOSE: Forced AC3 audio in Pass through mode, configuring in PCM mode causes audio loss on next channel */
#ifdef IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH
            /* DMT4 platforms doesn't support AC3 decoding. In stereo(DECODED_PCM) user preference,
             * configure the AC3 codec and start the audio decoder causing abnormal states in
             * audio driver. This will lead the macro blocks in video and no audio further channel
             * changes. If set the DD PASS_THROUGH user preference, AV is good in all the channel
             * changes. So always configure the DD PASS_THROUGH for AC3 codec only for AC3
             * decoding not supported platforms.
             */
            if ((gAudioDecoder[audioDecoderNo].config.encodedFormat == AUDIO_DECODER_ENCODED_AC3) &&
               (source == DECODED_PCM))
            {
                source = PASS_THROUGH_AUDIO;
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_MILESTONE,"Forcing DECODED_PCM to PASS_THROUGH_AUDIO source");
            }
#endif /* IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH */
        /* END_IRIS_LIVE_SWTSP_FIX_FORCE_DD_PASSTHROUGH */

            if(output != IEC958_OUTPUT && output !=HDMI_OUTPUT)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid output value (%d) passed. ",output);         
                retval= PARAMETER_ERROR;   
                break;
            }
            if((source != DECODED_PCM) && (source != UNDECODED_AC3)
#ifdef HDI_DDPLUS_PASSTHROUGH_SUPPORTED            
               && (source != PASS_THROUGH_AUDIO) && (source != TRANSCODED_AC3)
#endif/* HDI_DDPLUS_PASSTHROUGH_SUPPORTED */               
            )
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid source value (%d) passed. ",source);
                retval = PARAMETER_ERROR;
                break;
            }

	    xConnection = gAudioDecoder[audioDecoderNo].xconnection;

            if (xConnection == XCONNECTION_INVALID)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"No XConnection is associated to the audioDecoderNo (%d)",audioDecoderNo);
                /* break is not required as this is not an Error as per HDI spec */
            }

            ENTER_PROTECTED_AUDIO_OUT();

            /*choose spdif formatter0 or 1 depending on output */
            digital_index = SHIM_GetSPDIFIndexbyOutput(output);
            if (digital_index == SHIM_CONFIG_NUM_SPDIF_DEVICES)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Check if SPDIF/HDMI output is supported : output %d",output);
                retval = NOT_OK;
                LEAVE_PROTECTED_AUDIO_OUT();
                break; 
            }

            if (gSPDIFDevice[digital_index].fd == -1)
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid FD ->  %d",gSPDIFDevice[digital_index].fd);
                retval = NOT_OK;
                LEAVE_PROTECTED_AUDIO_OUT();
                break; 
            }

            if ((source == DECODED_PCM) || (gSPDIFVolumeControl == FULL_VOLUME_CONTROL))
            {
                /* If Audio Configuration is selected as FULL_VOLUME_CONTROL, 
                   we always set the SPDIFF Formatter device to decode PCM data only */
                audioMode=DIGITAL_AUDIO_MODE_IEC60958;
            }

            else if ((source == PASS_THROUGH_AUDIO) || (source == TRANSCODED_AC3))
            {
                audioMode=DIGITAL_AUDIO_MODE_IEC61937;
            }
            if ((audioMode != gSPDIFDevice[digital_index].audioMode) || (gSPDIFDevice[digital_index].source != source))
            {

                if (gSPDIFDevice[digital_index].source != source)
                {
                    reattach = TRUE;
                }
                temp_audioMode = gSPDIFDevice[digital_index].audioMode;
                temp_source = gSPDIFDevice[digital_index].source;
                gSPDIFDevice[digital_index].audioMode = audioMode;
                gSPDIFDevice[digital_index].source = source;
#ifdef HDI_DDPLUS_PASSTHROUGH_SUPPORTED                   
                if(gSPDIFDevice[digital_index].source == PASS_THROUGH_AUDIO)    
                {
                    if(gAudioDecoder[audioDecoderNo].config.encodedFormat == AUDIO_DECODER_ENCODED_AC3_PLUS && output == IEC958_OUTPUT)
                    {
                        SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"On SPDIF AC3_PLUS PASSTHROUGH is not supported");
                        retval = NOT_OK;
                        LEAVE_PROTECTED_AUDIO_OUT();
                        break;
                    }
                }
#endif/* HDI_DDPLUS_PASSTHROUGH_SUPPORTED */
                retval |= SHIMConfigureSPDIFMode(audioDecoderNo, digital_index, reattach);
                if(retval != OK)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMConfigureSPDIFMode (SPDIF %d) returned error ",digital_index);
                    gSPDIFDevice[digital_index].audioMode = temp_audioMode;
                    gSPDIFDevice[digital_index].source = temp_source;
                    retval = NOT_OK;
                }
                else
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully Configured SPDIF %d to mode %d ",digital_index,source);
                }
            }
            else
            {
                SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"SPDiFF is already configured to the same audio mode. Skipping configuration.");
            }

                    /*Checking if all the spdif outputs are set to DECODED_PCM */
               



                    /* Start the audio decoder */
                    /* Only if SHIM stopped audio decoder to transcode configure, then SHIM has to start it back */
            LEAVE_PROTECTED_AUDIO_OUT();
        }while(0);
    }
#else
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Feature not supported ");
    retval=FEATURE_NOT_SUPPORTED;
#endif
    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_DELAY,SHIM_LOG_INTERFACE_EXIT,"Status : %s",(retval == OK)? "OK" :"NOT_OK");
    return retval;

}
/******************************************************************************
 * Function:      HDISetIEC958AudioSourceXt()
 * Inputs:         decoder - decoder id used by the digital audio output device
 *                    source - Indicates if SPDIF device has to do a passthrough (UNDECODED_AC3) or 
 *                    decode the audio (DECODED_PCM)
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This allows the core to select the data source for the IEC 958 digital audio output from the STB                     
 ******************************************************************************/
HDI_STATUS HDISetIEC958AudioSourceXt(DEVICE_NO decoder, DIGITAL_AUDIO_SOURCES source)
{
    uint8_t iec_index = 0;
    HDI_STATUS retval = OK;
    XCONNECTION xConnection;    
    uint8_t audioMode = 0; 
    uint8_t temp_audioMode = 0;

    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_ENTRY,"logical decoder = %d, source is %d ",
		decoder,source);

	SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"isPrimary[%d] videodecoder[%d] audiodecoder[%d] ",
	gSHIMDecoderContext[decoder].decoderContext.isPrimary,
	gSHIMDecoderContext[decoder].decoderContext.VideoDecoderNr,
	gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr);

#ifdef SPDIF_SUPPORTED
    do
    {
	 decoder = gSHIMDecoderContext[decoder].decoderContext.AudioDecoderNr;

	 if (!IS_VALID_AUDO_DECODER(decoder))
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid logical decoder:%d passed ",decoder);
            retval = PARAMETER_ERROR;
            break;
        }

        if((source != DECODED_PCM) && (source != UNDECODED_AC3))
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid source value (%d) passed. ",source);
            retval = PARAMETER_ERROR;
            break;
        }

#if 0
        if (SHIMGetDecoderXConnection(decoder,&xConnection) != OK)
        {
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SHIMGetDecoderXConnection returned failure");
            retval = NOT_OK;
            break;
        }
#else
	xConnection = gAudioDecoder[decoder].xconnection;
#endif

        if (xConnection == XCONNECTION_INVALID)
        {
            AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_WARNING,"No XConnection is associated to the logical decoder (%d)",decoder);
            /* break is not required as this is not an Error as per HDI spec */
        }

        ENTER_PROTECTED_AUDIO_OUT();

        for(iec_index=0;iec_index<SHIM_CONFIG_NUM_SPDIF_DEVICES;iec_index++)
        {   
            gSPDIFDevice[iec_index].source = source;
            if ((source == DECODED_PCM) || (gSPDIFVolumeControl == FULL_VOLUME_CONTROL))
            {
                /* If Audio Configuration is selected as FULL_VOLUME_CONTROL, 
                     we always set the SPDIFF Formatter device to decode PCM data only */
                audioMode=DIGITAL_AUDIO_MODE_IEC60958;
            }
            else if (source == UNDECODED_AC3)
            {
                    audioMode=DIGITAL_AUDIO_MODE_IEC61937;
            }

            if (audioMode != gSPDIFDevice[iec_index].audioMode)
            {
#ifdef HDI_DDPLUS_PASSTHROUGH_SUPPORTED                   
#if  defined(SHIM_CONFIG_SPDIF_CINCH_SUPPORT) || defined(SHIM_CONFIG_SPDIF_TOSLINK_CINCH_SUPPORT)
                if(gSPDIFDevice[iec_index].source == PASS_THROUGH_AUDIO 
                    && gAudioDecoder[decoder].config.encodedFormat == AUDIO_DECODER_ENCODED_AC3_PLUS)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"On SPDIF AC3_PLUS PASSTHROUGH is not supported");
                    retval = NOT_OK;
                    LEAVE_PROTECTED_AUDIO_OUT();                        
                    break;
                }
#endif    
#endif/* HDI_DDPLUS_PASSTHROUGH_SUPPORTED */
                temp_audioMode = gSPDIFDevice[iec_index].audioMode;
                gSPDIFDevice[iec_index].audioMode = audioMode;
                
                retval |= SHIMConfigureSPDIFMode(decoder, iec_index,FALSE);
                if(retval != OK)
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIMConfigureSPDIFMode (SPDIF %d) returned error ",iec_index);
                    gSPDIFDevice[iec_index].audioMode = temp_audioMode;
                    retval = NOT_OK;
                }
                else
                {
                    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Successfully Configured SPDIF %d to mode %d ",iec_index,source);
                }
            }
            else
            {
                 SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"SPDiFF is already configured to the same audio mode. Skipping configuration. ");
            }
        }

        if((gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V4)
#ifdef AUDIO_DECODER_CAP_V5
            ||(gAudioDecoder[decoder].capsEx.version == AUDIO_DECODER_CAP_V5)
#endif  /*AUDIO_DECODER_CAP_V5*/
        )
        {
            int i;
            AUDIO_STATE audioDecState;    

            for( i = 0 ; i < SHIM_CONFIG_NUM_SPDIF_DEVICES && gSPDIFDevice[i].source == DECODED_PCM ; i++)
            {
                /*Checking if all the spdif outputs are set to DECODED_PCM */
            }
               
            if((i == SHIM_CONFIG_NUM_SPDIF_DEVICES) 
                && (gAudioDecoder[decoder].curr_transcode_output_format != 0))
            {
                gAudioDecoder[decoder].curr_transcode_output_format = 0;
             
                if ((SHIMGetAudioDecoderState(decoder,&audioDecState) == OK ) 
                    && ( audioDecState == AUDIO_RUNNING) )
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"Audio Decoder is currently running, stopping the decoder.");
                    retval = SHIMStopAudioXt(decoder);
                    if(retval != OK)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_StopAudioXt failed");
                        retval=NOT_OK;
                        LEAVE_PROTECTED_AUDIO_OUT();                        
                        break;                                  
                    }                
                }
             
                retval= SHIMConfigureAudioDecoder(decoder);
                if(retval != OK)
                {
                    AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"ConfigureAudioDecoder failed retval %d\n",retval);                
                    retval=NOT_OK;
                    LEAVE_PROTECTED_AUDIO_OUT();                    
                    break;
                }                    
             
                /* Start the audio decoder */
                /* Only if SHIM stopped audio decoder to transcode configure, then SHIM has to start it back */
                if (audioDecState == AUDIO_RUNNING)
                {            
                    retval = SHIMStartAudioXt(decoder);
                    if(retval != OK)
                    {
                        AUDIODECODER_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"SHIM_StartAudioXt failed");
                        retval=NOT_OK;
                        LEAVE_PROTECTED_AUDIO_OUT();                        
                        break;                                  
                    }
                }                
            }
        }

        LEAVE_PROTECTED_AUDIO_OUT();
    }while(0);
#else
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Feature not supported ");
    retval=FEATURE_NOT_SUPPORTED;
#endif
    SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));  
    return retval;
}

/******************************************************************************
 * Function:      HDISetDigitalAudioMute()
 * Inputs:         mute - mute Status indicating whether audio has to be muted or un-muted
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK/FEATURE_NOT_SUPPORTED/PARAMETER_ERROR
 * Description:  This function allows to control muting of the digital audio output for all audio decoders                 
 ******************************************************************************/
HDI_STATUS HDISetDigitalAudioMute(BOOLEAN mute)
{
    HDI_STATUS retval = OK;
    SHIM_MUTE_STATUS muteControl;
    
    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_INTERFACE_ENTRY,"mute = %d",mute);

    if ((mute != TRUE) && (mute != FALSE))
    {
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Invalid parameter passed %d ",mute);
        retval= PARAMETER_ERROR;
    }
    else
    {
        muteControl = (mute == TRUE) ? AUDIO_MUTE:AUDIO_UN_MUTE;

#ifdef SPDIF_SUPPORTED
        ENTER_PROTECTED_AUDIO_OUT();    

        retval = SHIMDigitalAudioOutputMuteControl(muteControl);            
        if (retval != OK)
        {
            SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Failed to configure the mute control");
            retval = NOT_OK;
        }

        LEAVE_PROTECTED_AUDIO_OUT();
#else
        SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_ERROR,"Feature not supported ");
        retval=FEATURE_NOT_SUPPORTED;
#endif
    }

    SPDIFF_DBG(FEATURE_AUDIOOUT_AUDIO_MUTE,SHIM_LOG_INTERFACE_EXIT,"Status : %s",((retval == OK)?"SUCCESS":"ERROR"));   
    return retval;  
}

/******************************************************************************
 * Function:      spdif_proc_read_handler
 * Inputs:         buffer into which the audio decoder details have to be copied
 * Ouputs:        None
 * Returns:       None
 * Description:  This is the registered handler with the proc interface provided in SHIM for spdif formatter device. 
 *                    This would be invoked when the user is interested in the state of the spdif device.
 ******************************************************************************/
void spdif_proc_read_handler(char *buf,unsigned int buffer_size, char *arglist)
{
    int i,buf_len=0;
    UBYTE err;

    for (i=0;i<SHIM_CONFIG_NUM_SPDIF_DEVICES;i++)
    {
       
        OSSemPend(gAudioOutSem, OS_NO_TIMEOUT, &err); 
        if (err != OS_NO_ERR)  
        {   
            SPDIFF_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to acquire the audioout semaphore"); 
            return;  
        }  
        buf_len += sprintf(buf+buf_len,"SPDIF Device: %d \r\n",i);
        buf_len += sprintf(buf+buf_len,"\t State: %s \r\n",audiodevice_state_to_string(gSPDIFDevice[i].state));

        if (SHIM_CONFIG_NUM_SPDIF_DEVICES == 1)
        {
            buf_len += sprintf(buf+buf_len,"\t Connected Devices: SPDiF Cinch, HDMI (if present) \r\n");
        }
        else 
        {
            if (i==0)
                buf_len += sprintf(buf+buf_len,"\t Connected Devices: SPDiF Cinch \r\n");
            else 
                buf_len += sprintf(buf+buf_len,"\t Connected Devices: HDMI \r\n");                
        }
         
        buf_len += sprintf(buf+buf_len,"\t Configured Audio Mode: %s \r\n",(gSPDIFDevice[i].audioMode == DIGITAL_AUDIO_MODE_IEC60958)?"PCM":"AC3");
        buf_len += sprintf(buf+buf_len,"\t DelayApplied: %d ms \r\n",gSPDIFDevice[i].delayApplied);
        buf_len += sprintf(buf+buf_len,"\t Mute Status: %s \r\n", ((gSPDIFDevice[i].mute == AUDIO_MUTE)?"AUDIO_MUTED":"RUNNING"));
    
        OSSemPost(gAudioOutSem);
    }
    return;
}


