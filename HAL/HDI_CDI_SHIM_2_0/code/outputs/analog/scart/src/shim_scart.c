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
*  File Name           :  shim_scart.c
*  Author              :  
*  Originated          :  20/11/2008
*
*  Description         :  Scart and Remod code
*
*******************************************************************************/
/*
CQ=>ULive00621527--SHIM 2.0:: Feature diversity changes to be implemented in main stream
CQ=>ULive00621471 - CIT feature Implementation - v1.23 
CQ=>ULive00670977-CLONE of 656315:-[Onsite] Unable to control VCR  Volume when STB TV Scart volume in Set to zero on Scart Loop through-version 1.29
CQ=>ULive00758287 - Removal of warnings from SHIM2.0 - v1.66 
CQ=>ULive00792201 - [Clone of 692492] - SCART_SET_SLOW_SWITCHING fails in SCART_Init() because the output mode is not set - v1.76 
CQ=>ULive00884629-Segregation of interface entry/exit logs from internal entry exit logs v1.87
CQ=>ULive00899271-New DENC configuration DENC_SD_YUV_CVBS and DENC_HD_YUV_SD_CVBS needed in SHIM..v1.92
CQ=>ULive00981310 - Scart Set Slow Switching failure v2.11
CQ=>ULive01120508 - porting to main the linear volume control for all audio output devices v2.35
CQ=>ULive01120508 - Warning Removal - v2.36
CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63
CQ=>ULive01274982 - Close funtions needs to be implemenated for CDI devices opened by SHIM - v2.82
CQ=>ULive01281998 - Overiding the STB output with the VCR output on TV scart when VCR is playing v2.93
CQ=>ULive01297363 - While coming out of standby the scart volume is not retained - CI_237,v3.09_CI_238
CQ=>ULive01295024 - [Onsite 3.0] Incorrect Volume level is set on waking up the STB from active standby while SCART is connected CI_240
CQ=>ULive01300518 - SHIM changes to support new denc mode configuration [SHIM_CONFIG_DENC_CONFIG_MODE=DENC_SD_RGB_CVBS] - CI_245
CQ=>ULive01926812 - CLONE of 1921249: configuring scart video format to  CVBS  while going to standby CI_419
CQ=>ULive01502019-Implement the Passive Standby Suspend feature CI_507
*/

#ifndef CDI_IOCTL_DEFINITIONS
#define CDI_IOCTL_DEFINITIONS "ioctl_magic.h"
#endif

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <errno.h>    
#include <fcntl.h>    
#include <unistd.h>   
#include <stdbool.h>  
#include "common.h"
#include "type.h"
#include "hditype.h"
#include "hdiscart.h"
#include "swconfig.h"
#include "scart.h"
#include "ucos.h"
#include "drvinit.h"
#include "drvvideoout.h"
#include "shim_debug.h"
#include "shim_scart.h"
#include "shim_denc.h"
#include "shim_output.h"

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h" 
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(SCART_SHIM)
XDEBUG_DEFINE_FILE("shim_scart.c", SCART_SHIM)
static const char *shim_ver = "SCART_SHIM 2.0";
SHIM_XDebugLog(scart,SCART_SHIM)
#endif


/*********************/
/*  STATIC VARIABLE  */
/*********************/



#ifdef SHIM_CONFIG_NUM_SCART_DEVICES

static SCART_DEVICE ScartDevice[SHIM_CONFIG_NUM_SCART_DEVICES];
static int16_t scart_attenuation;
static OS_EVENT     *scart_sem;

static void SHIM_InitScartDataStructure(int scart);
static HDI_STATUS SHIM_OpenScartDevice(int scart);
static HDI_STATUS SHIM_GetScartCapablity(int scart);
static HDI_STATUS SHIM_GetScartCapablity(int scart);
HDI_STATUS SHIM_SetScartVideoFormat(int scart ,SCART_VIDEO_FORMATS ScartVideoFormat);
static HDI_STATUS SHIM_SetScartPin8(int scart,SCART_PIN8_LEVELS Pin8Level);
HDI_STATUS SHIMCloseScartDevice(void);

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
extern BOOLEAN IsBoxWakupFromPstandbySuspend;
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */

/**************************/
/*  FUNCTION DEFINITIONS  */
/**************************/
static void SHIM_InitScartDataStructure(int scart)
{
    ScartDevice[scart].fd           = INVALID_FD;
    ScartDevice[scart].mode         = AV_SOURCE_MODE;
    ScartDevice[scart].Pin8Level    = PIN_8_INACTIVE;
    ScartDevice[scart].VideoFormat  = SCART_VIDEO_FORMAT_CVBS;
    ScartDevice[scart].ScartState   = SCART_CLOSED;
    ScartDevice[scart].mute_status  = 0;
}

static HDI_STATUS SHIM_OpenScartDevice(int scart)
{
    char        devicename[NDS_MAX_DEV_LENGTH];
    HDI_STATUS  retval=OK;

    memset(devicename, '\0', NDS_MAX_DEV_LENGTH);

    sprintf(devicename, "%s%u", SCART_DEVICE_X, scart);
    ScartDevice[scart].fd = SCART_OPEN(devicename,O_RDWR);
    if(ScartDevice[scart].fd == -1){
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "Unable to open Scart device %s",devicename);
        retval = NOT_OK;
    }
    else{
        ScartDevice[scart].ScartState = SCART_OPENED;
    }
    return retval;
}


/******************************************************************************
 * Function:      SHIMCloseScartDevice
 * Inputs:        None
 * Ouputs:        None
 * Returns:       HDI_STATUS
 *                    OK/NOT_OK
 * Description:  This function will close the Scart device.
 ******************************************************************************/


HDI_STATUS SHIMCloseScartDevice(void)
{
   
    HDI_STATUS usRetVal=OK;
    int i;

    for(i = 0; i < SHIM_CONFIG_NUM_SCART_DEVICES; ++i)
    {    
    
        usRetVal = SCART_CLOSE(ScartDevice[i].fd);
        if(usRetVal != 0)
        {
            SCRT_DBG(ALL_FEATURES,SHIM_LOG_ERROR,"Failed to Close Scart Device ");
            usRetVal = NOT_OK;
            
        }
        else
        {
            ScartDevice[i].fd = -1;
            SCRT_DBG(ALL_FEATURES,SHIM_LOG_DEBUG_HIGH,"CLOSED Scart Device Successfully");    
        }
    }
    return usRetVal;
}



static HDI_STATUS SHIM_GetScartCapablity(int scart)
{
    HDI_STATUS  retval  = OK;
    int         rval    = -1;
    uint32_t    version = 0;
    SCARTCapsEx caps;

    SCRT_DBG(ALL_FEATURES, SCART_NTRY, "scart number = %d", scart);
    
    rval = SCART_IOCTL(ScartDevice[scart].fd, SCART_GET_CAPS_EX_VERSIONS,&version);
    if(rval != INVALID_FD){
        if(version == SCART_CAP_V2){
            caps.version         = version;
            caps.capabilitySize  = sizeof(SCARTCapsV2);
            caps.capability      = NULL;
            if((caps.capability  = SCART_MALLOC(sizeof(SCARTCapsV2))) == NULL){
                SCRT_DBG(ALL_FEATURES, SCART_ERR, "malloc failed for %d",scart);
                retval=NOT_OK;
            }else{
                rval = SCART_IOCTL(ScartDevice[scart].fd, SCART_GET_CAPS_EX, &caps);
                if(rval == INVALID_FD){
                    SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_GET_CAPS_EX failed for scart =%d",scart);
                    retval = NOT_OK;
                }else{
                    memcpy(&ScartDevice[scart].scartCaps,
                           (SCARTCapsV2*)caps.capability,
                           sizeof(SCARTCapsV2));
                    
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "Scart capablity for scart : %d  ",
                        scart);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "videoFormats              = %x",
                        ScartDevice[scart].scartCaps.videoFormats);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "feature                   = %x",
                        ScartDevice[scart].scartCaps.features);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "avmixerID                 = %x",
                        ScartDevice[scart].scartCaps.avMixerId);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "audioAttenuationMin       = %d",
                        ScartDevice[scart].scartCaps.audioAttenuationMin);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "audioAttenuationMax       = %d",
                        ScartDevice[scart].scartCaps.audioAttenuationMax);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "audioAttenuationStep      = %d",
                        ScartDevice[scart].scartCaps.audioAttenuationStep);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "videoRGBOutputLevelMin    = %d",
                        ScartDevice[scart].scartCaps.videoRGBOutputLevelMin);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "videoRGBOutputLevelMax    = %d",
                        ScartDevice[scart].scartCaps.videoRGBOutputLevelMin);
                    SCRT_DBG(ALL_FEATURES, SCART_MSG, "videoRGBOutputLevelStep   = %d",
                        ScartDevice[scart].scartCaps.videoRGBOutputLevelStep);
                }
            }
        }else{
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "Scart device support old capablity for scart %d",scart);
            retval=NOT_OK;
        }
    }else{
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_GET_CAPS_EX_VERSIONS failed for scart=%d",scart);
        retval=NOT_OK;
    }

    SCRT_DBG(ALL_FEATURES, SCART_XIT, "returning %d", retval);
    return retval;
}

HDI_STATUS SHIM_SetScartVideoFormat(int scart ,SCART_VIDEO_FORMATS ScartVideoFormat)
{
    int         rval;
    int         retval = OK;
    uint32_t    videoFormat;

    SCRT_DBG(ALL_FEATURES, SCART_NTRY, "scart = %d, video_format = %d", scart, ScartVideoFormat);
    
    switch (ScartVideoFormat){
        case V_COMPOSITE_AND_RGB :
            videoFormat = SCART_VIDEO_FORMAT_RGB_CVBS;
            break;
        case V_COMPOSITE_ONLY :
            videoFormat = SCART_VIDEO_FORMAT_CVBS;
            break;
        case V_COMPOSITE_AND_Y_C:
        case V_Y_C :
            videoFormat = SCART_VIDEO_FORMAT_YC;
            break;
        default:
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "ScartVideoFormat = %d not supported", ScartVideoFormat);
            retval = HARDWARE_RESTRICTION;
        break;
    }

    if((ScartDevice[scart].fd != INVALID_FD) && (retval==OK) && 
        ((ScartDevice[scart].ScartState == SCART_OPENED) ||
         (ScartDevice[scart].ScartState >= SCART_OPENED))){
        if(ScartDevice[scart].scartCaps.videoFormats & videoFormat){
            rval = SCART_IOCTL(ScartDevice[scart].fd, SCART_CONFIGURE, &videoFormat);
            if( rval == -1){
                SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_CONFIGURE Failed error = %d",errno);
                retval = NOT_OK;
            }else{
                ScartDevice[scart].ScartState= SCART_CONFIGURED;
            }
        }else{
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "Cabality does not support video format %d",videoFormat);
            retval = NOT_OK;
        }

    }else{
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "Failed due to device unavailablity or invalid device state ");
        retval = NOT_OK;
    }

    SCRT_DBG(ALL_FEATURES, SCART_XIT, "Exit val = %d",retval);
    return retval;
}

static HDI_STATUS SHIM_SetScartPin8(int scart,SCART_PIN8_LEVELS Pin8Level)
{
    int         rval     = 0;
    int         pinLevel = 0;
    HDI_STATUS  retval   = OK;
    /* Set scartpin8 will be called only when the slow switching mode in output and it will be set via HDISetAVRoutingMode */
    SCRT_DBG(ALL_FEATURES, SCART_NTRY, "scart = %d, Pin8Level = %d",scart,Pin8Level);

    if ( ScartDevice[scart].SlowSwitchMode != SCART_SLOW_SWITCHING_MODE_OUTPUT  )
    {
          SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_SLOW_SWITCHING_MODE_OUTPUT is not set ");    
#ifdef SHIM_CONFIG_SCART_VCR_OVERRIDE_STB_OUTPUT
          SCRT_DBG(ALL_FEATURES, SCART_XIT, "Exit val = %d", retval);
          return retval;          
#endif /* SHIM_CONFIG_SCART_VCR_OVERRIDE_STB_OUTPUT */
            }
    switch( Pin8Level){
        case PIN_8_INACTIVE :
            pinLevel = SCART_SLOW_SWITCHING_DISABLED;
            break;
        case ASPECT_RATIO_4_3 :
            pinLevel = SCART_SLOW_SWITCHING_4_3;
            break;
        case ASPECT_RATIO_16_9 :
            pinLevel = SCART_SLOW_SWITCHING_16_9;
            break;
        default :
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "Pin8Level = %d is not valid ",Pin8Level);
            retval=NOT_OK;
        break;
    }
    if((ScartDevice[scart].fd != INVALID_FD) && 
       (retval == OK) && 
       (ScartDevice[scart].ScartState == SCART_CONFIGURED)){
        rval = SCART_IOCTL(ScartDevice[scart].fd, SCART_SET_SLOW_SWITCHING, pinLevel);
        if(rval == -1){
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_SET_SLOW_SWITCHING Failed error = %d",errno);
            retval = NOT_OK;
        }
    }
    else
    {
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "failed may be device is not there or incorrect parameter or invalid state");
        retval = NOT_OK;
    }

    SCRT_DBG(ALL_FEATURES, SCART_XIT, "Exit val = %d", retval);
    return retval;
}

void SHIM_ScartGetMuteStatus(int scart,int *Scart_MuteStatus)
        {
            *Scart_MuteStatus=ScartDevice[scart].mute_status;
            return ;
        }

HDI_STATUS SHIM_SetScartAudioAttenuation(int scart,BYTE left_level,int min_level,int max_level)
{

    int rval = 0;
    HDI_STATUS retval = OK;
    UBYTE os_err;
    /* for LINEAR VOLUME CONTROL*/ 

    SCRT_DBG(ALL_FEATURES, SCART_NTRY,"SHIM_SetScartAudioAttenuation scart=%d and left_level=%d ,min_level=%d , max_level=%d ",scart,left_level,min_level,max_level);
    if(scart >= SHIM_CONFIG_NUM_SCART_DEVICES)
    {
        SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioAttenuation parameter error for scart ");
        return PARAMETER_ERROR;
    }

    if((ScartDevice[scart].scartCaps.features & SCART_FEATURE_AUDIO_ATTENUATION))
    {
        if(left_level == max_level)
        {
            scart_attenuation=0;
        }  
        else if(left_level == min_level)
        {
 
            scart_attenuation=ScartDevice[scart].scartCaps.audioAttenuationMax;
        }
        else
        {

            /* gain=1-((EPG_MAX_VOLUME-left_level)/(EPG_MAX_VOLUME-EPG_MIN_VOLUME));
               attenuation = 20*log(gain)*100*/

            //scart_attenuation=ScartDevice[scart].scartCaps.audioAttenuationMax-(float)(ScartDevice[scart].scartCaps.audioAttenuationMax-ScartDevice[scart].scartCaps.audioAttenuationMin)/(max_level-min_level) * left_level;
            
#ifndef SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL
            scart_attenuation=-(log((left_level*1.0)/(max_level-min_level))/log(10.0))*ScartDevice[scart].scartCaps.audioAttenuationMax;
#else
            scart_attenuation= ScartDevice[scart].scartCaps.audioAttenuationMax - ((float)ScartDevice[scart].scartCaps.audioAttenuationMax/(float)max_level)*left_level;/*This formulae results in linear attenuation as per project requirements*/
#endif/*SHIM_CONFIG_MAX_ATTENUATION_FOR_LINEAR_VOLUME_CONTROL*/


            if(scart_attenuation<=ScartDevice[scart].scartCaps.audioAttenuationMax)
                {
                    scart_attenuation=ScartDevice[scart].scartCaps.audioAttenuationMax; /*If the calculated scart attenuation is more than the max scart attenuation then it is set to max scart attenuation*/         
                }
        }  

    OSSemPend(scart_sem,0, &os_err);
    if(os_err!=OS_NO_ERR)
    {
        SCRT_DBG(ALL_FEATURES, SCART_MSG,"SHIM_SetScartAudioAttenuation unable to pend semaphore %d",os_err);
        retval= NOT_OK;
    }
    else
    {
    if(scart_attenuation >= ScartDevice[scart].scartCaps.audioAttenuationMax && scart_attenuation <= 0)
        {

            if(scart_attenuation % (ScartDevice[scart].scartCaps.audioAttenuationStep))
            {
                SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioAttenuation : Scart attentuation %d is not multiple of step %d ",scart_attenuation,ScartDevice[scart].scartCaps.audioAttenuationStep);
                scart_attenuation -= (scart_attenuation % (ScartDevice[scart].scartCaps.audioAttenuationStep));
            }

        
        if((ScartDevice[scart].fd != INVALID_FD) && (ScartDevice[scart].ScartState == SCART_CONFIGURED)
            && (ScartDevice[scart].mute_status==0) &&(ScartDevice[scart].scartCaps.features & SCART_FEATURE_AUDIO_ATTENUATION)
            && (ScartDevice[scart].mode==AV_SOURCE_MODE))
        {
            rval = SCART_IOCTL(ScartDevice[scart].fd,SCART_AUDIO_SET_ATTENUATION,&scart_attenuation);
            if(rval == -1)
            {
                SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioAttenuation SCART_AUDIO_SET_ATTENUATION Failed error=%d, error message: %s",errno, strerror(errno));
                retval = NOT_OK;
            }

            else
                {
                     SCRT_DBG(ALL_FEATURES, SCART_MSG,"SHIM_SetScartAudioAttenuation SCART_AUDIO_SET_ATTENUATION success with attenuation=%d ",scart_attenuation);
               
                }
        }
        else
        {
            SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioAttenuation INVALID FD or scart is not in proper state current state=%d",ScartDevice[scart].ScartState);
            retval=NOT_OK;
        }
       }
    else
        {
            SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioAttenuation atentuation %d is not in the [%d  0],thus not applying any attenuation",scart_attenuation,ScartDevice[scart].scartCaps.audioAttenuationMax);
            
        }

    OSSemPost(scart_sem);

    }
   }
        else
        {
            SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioAttenuation : Scart attentuation not supported ");
            retval = FEATURE_NOT_SUPPORTED;         
        }
       SCRT_DBG(ALL_FEATURES, SCART_XIT,"SHIM_SetScartAudioAttenuation Exit val=%d",retval);
    return retval;
}


HDI_STATUS SHIM_SetScartAudioMuteControl(int scart ,uint8_t scart_mute_control)
{
    HDI_STATUS  retval  = OK;
    UBYTE       os_err;

    SCRT_DBG(ALL_FEATURES, SCART_NTRY,"SHIM_SetScartAudioMuteControl scart=%d scart_mute_control=%d",scart,scart_mute_control);
    if(scart >= SHIM_CONFIG_NUM_SCART_DEVICES)
    {
        SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioMuteControl parameter error for scart ");
        return PARAMETER_ERROR;
    }

    OSSemPend(scart_sem,0, &os_err);
    if(os_err!=OS_NO_ERR)
    {
        SCRT_DBG(ALL_FEATURES, SCART_MSG,"SHIM_SetScartAudioMuteControl unable to pend semaphore %d",os_err);
        retval= NOT_OK;
    }
    else
    {
        retval = SHIMScart_AudioMuteControl(scart,scart_mute_control);;
        if(retval ==OK)
            {

        ScartDevice[scart].mute_status=scart_mute_control;
        }
        else
        {
            SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIM_SetScartAudioMuteControl INVALID FD or scart is not in proper state current state=%d",ScartDevice[scart].ScartState);
            retval=NOT_OK;
        }
    OSSemPost(scart_sem);

    }
       SCRT_DBG(ALL_FEATURES, SCART_XIT,"SHIM_SetScartAudioMuteControl Exit val=%d",retval);
    return retval;
}
HDI_STATUS SHIMScart_AudioMuteControl(int scart ,uint8_t scart_mute_control)
    {

    int rval = 0;
    HDI_STATUS retval = OK;

    SCRT_DBG(ALL_FEATURES, SCART_NTRY,"SHIMScart_AudioMuteControl scart=%d scart_mute_control=%d",scart,scart_mute_control);
    if(scart >= SHIM_CONFIG_NUM_SCART_DEVICES)
    {
        SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIMScart_AudioMuteControl parameter error for scart ");
        return PARAMETER_ERROR;
    }


        if((ScartDevice[scart].fd != INVALID_FD) && (ScartDevice[scart].ScartState == SCART_CONFIGURED)
            && (ScartDevice[scart].scartCaps.features& SCART_FEATURE_AUDIO_MUTE_CONTROL &&
                (ScartDevice[scart].mode==AV_SOURCE_MODE)))

        {
            rval = SCART_IOCTL(ScartDevice[scart].fd,SCART_AUDIO_MUTE_CONTROL,&scart_mute_control);
            if(rval == -1)
            {
                SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIMScart_AudioMuteControl SCART_AUDIO_MUTE_CONTROL Failed error=%d, error message: %s",errno, strerror(errno));
                retval = NOT_OK;
            }
            else
            {
                SCRT_DBG(ALL_FEATURES, SCART_MSG,"SHIM_SetScartAudioMuteControl ioctl SCART_AUDIO_MUTE_CONTROL success");
             }

            
        }
        else
        {
            SCRT_DBG(ALL_FEATURES, SCART_ERR,"SHIMScart_AudioMuteControl INVALID FD or scart is not in proper state current state=%d",ScartDevice[scart].ScartState);
            retval=NOT_OK;
        }

    
       SCRT_DBG(ALL_FEATURES, SCART_XIT,"SHIMScart_AudioMuteControl Exit val=%d",retval);
    return retval;
}
HDI_STATUS SHIM_SetScartVideoMuteControl(int scart ,uint8_t scart_mute_control)
{
    int         rval    = 0;
    HDI_STATUS  retval  = OK;
    UBYTE       os_err;

    SCRT_DBG(ALL_FEATURES, SCART_NTRY, "scart = %d, scart_mute_control = %d",
        scart,scart_mute_control);

    if(scart >= SHIM_CONFIG_NUM_SCART_DEVICES){
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "parameter error for scart ");
        return PARAMETER_ERROR;
    }

    OSSemPend(scart_sem,0, &os_err);
    if(os_err!=OS_NO_ERR){
        SCRT_DBG(ALL_FEATURES, SCART_MSG, "unable to pend semaphore %d",os_err);
        retval = NOT_OK;
    }else{
        if((ScartDevice[scart].fd != INVALID_FD) && 
           (ScartDevice[scart].ScartState == SCART_CONFIGURED) && 
           (ScartDevice[scart].scartCaps.features & SCART_FEATURE_VIDEO_MUTE_CONTROL) && 
           (ScartDevice[scart].mode == AV_SOURCE_MODE)){
            rval = SCART_IOCTL(ScartDevice[scart].fd,SCART_VIDEO_MUTE_CONTROL,&scart_mute_control);
            if(rval == -1){
                SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_AUDIO_MUTE_CONTROL Failed error = %d",errno);
                retval = NOT_OK;
            }
        }else{
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "INVALID FD or scart is not in proper state current state = %d",
                ScartDevice[scart].ScartState);
            retval=NOT_OK;
        }

        OSSemPost(scart_sem);
    }
    
    SCRT_DBG(ALL_FEATURES, SCART_XIT, "Exit val = %d", retval);
    return retval;
}
#endif 

/****************************************************************************/
/*  FUNCTION    :   HDISetAVRoutingMode()                                   */
/*  DESCRIPTION :   This function enables to set the state of the SCART     */
/*                  connector and RF modulator drivers                      */
/*  INPUTS      :   scart_routing_mode : Indicates required state of the    */
/*                                       scart connector driver             */
/*                  rf_routing_mode : Indicates required state of the RF    */
/*                                    modulator driver                      */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                    */
/****************************************************************************/
HDI_STATUS HDISetAVRoutingMode (AV_ROUTING_MODES scart_routing_mode,
                                AV_ROUTING_MODES rf_routing_mode)
{
    HDI_STATUS          retval = OK;
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
    UBYTE               os_err;
    int                 i;
    int                 rval;

    SCART_VIDEO_FORMATS VideoFormat;
    SCART_PIN8_LEVELS   Pin8Level;
    int         scart_mode = 0;    
    #ifdef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL  
    int         tempmode = -1;
    #endif

    SCRT_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "scart_routing_mode = %d, rf_routing_mod = %d",
                scart_routing_mode,
                rf_routing_mode);

    if((scart_routing_mode != AV_LOOPTHROUGH_MODE) && 
       (scart_routing_mode != AV_SOURCE_MODE)     &&
       (scart_routing_mode != AV_BOTH_MODES))
    {
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "Parameter error for scart_routing_mode");
        return PARAMETER_ERROR;
    }
    if((rf_routing_mode != AV_LOOPTHROUGH_MODE) && 
       (rf_routing_mode != AV_SOURCE_MODE)     &&
       (rf_routing_mode != AV_BOTH_MODES))
    {
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "Parameter error for rf_routing_mode");
        return PARAMETER_ERROR;
    }

    OSSemPend(scart_sem, 0, &os_err);
    if(os_err !=OS_NO_ERR)
    {
        SCRT_DBG(ALL_FEATURES, SCART_MSG, "unable to pend semaphore %d",os_err);
        retval = NOT_OK;
    }else
    {
        if((scart_routing_mode == AV_LOOPTHROUGH_MODE) || 
           (scart_routing_mode == AV_BOTH_MODES))
        {

#ifdef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL
            int16_t loopthrough_attenuation=0;

            if(ScartDevice[TV_SCART].mute_status)
            {
                SCRT_DBG(ALL_FEATURES, SCART_MSG," unmuting the TV scart in loop through mode");
                retval=SHIMScart_AudioMuteControl(TV_SCART,0);
                if(retval!=OK)
                {
                    SCRT_DBG(ALL_FEATURES, SCART_ERR,"audio unmute of TV scart failed in loop through mode with retval=%d ",retval);  
                }
            }                                                    
                    
            rval = SCART_IOCTL(ScartDevice[TV_SCART].fd,SCART_AUDIO_SET_ATTENUATION,&loopthrough_attenuation);/*keeping the TV SCART attenuation to zero in loop through mode*/
            if(rval == -1)
            {
                SCRT_DBG(ALL_FEATURES, SCART_ERR," IOCTL to set TV attenuation to zero in loopthrough mode failed with error=%d, error message: %s",errno, strerror(errno));
                retval = NOT_OK;
            }
            else
            {
                SCRT_DBG(ALL_FEATURES, SCART_MSG," SCART_AUDIO_SET_ATTENUATION success thus setting TV attenuation to zero in loopthrough mode ");
            }
#endif

            if (SHIM_CONFIG_NUM_SCART_DEVICES == 1)
            {
                if( SHIM_SetScartVideoFormat(0, V_COMPOSITE_ONLY)!= OK)
                {
                    SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_SetScartVideoFormat failed for scart 0");
                }
            }

            VOEnableAVmixer(ScartDevice[TV_SCART].scartCaps.avMixerId, 0);

            /*In loop through mode only VCR scart will be in slow switching input mode*/    

            for(i=0; i<SHIM_CONFIG_NUM_SCART_DEVICES;++i)
            {
                if ( VCR_SCART == i )
                {
                    if (ScartDevice[i].scartCaps.features & SCART_FEATURE_SLOW_SWITCHING_INPUT)
                    {
                        scart_mode = SCART_SLOW_SWITCHING_MODE_INPUT;           
                        rval = SCART_IOCTL(ScartDevice[i].fd, SCART_SET_SLOW_SWITCHING_MODE,scart_mode);
                        if(rval == -1)
                        {
                            SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_SET_SLOW_SWITCHING_MODE Input mode Failed error = %d",errno);
                            retval = NOT_OK;
                        }   
                        else 
                        {
                            SCRT_DBG(ALL_FEATURES, SCART_MSG, "SCART_SET_SLOW_SWITCHING_MODE Input mode Success");
                        }                    
                    }
                }
                ScartDevice[i].mode = scart_routing_mode;
                ScartDevice[i].SlowSwitchMode = scart_mode;                
            }
        }
        else
        {
            /* handle the source mode
             * there is no need to test here which scart 
             * is tv or vcr because we have to
             * set default mode to each scart device
             */

            if((retval = VOEnableAVmixer(ScartDevice[TV_SCART].scartCaps.avMixerId, 1))!=OK)
            {
                SCRT_DBG(ALL_FEATURES, SCART_ERR, "VOEnableAVmixer failed");
            }
            else
            {            
                for(i = 0; i < SHIM_CONFIG_NUM_SCART_DEVICES; ++i)
                {

#ifdef SHIM_CONFIG_SCART_VCR_OVERRIDE_STB_OUTPUT
                    if ( VCR_SCART != i )
#endif /* SHIM_CONFIG_SCART_VCR_OVERRIDE_STB_OUTPUT */
                    {
                        /*In source mode the slowswitching mode should be set to output mode*/
                        scart_mode = SCART_SLOW_SWITCHING_MODE_OUTPUT;                                        
                    }
#ifdef SHIM_CONFIG_SCART_VCR_OVERRIDE_STB_OUTPUT
                    else
                    {
                       scart_mode = SCART_SLOW_SWITCHING_MODE_INPUT;                                                            
                    }
#endif /* SHIM_CONFIG_SCART_VCR_OVERRIDE_STB_OUTPUT */                                     

                    rval = SCART_IOCTL(ScartDevice[i].fd, SCART_SET_SLOW_SWITCHING_MODE,scart_mode);
                    if(rval == -1)
                    {
                        SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCART_SET_SLOW_SWITCHING_MODE output mode Failed error = %d",errno);
                        retval = NOT_OK;
                    }   
                    else 
                    {
                        SCRT_DBG(ALL_FEATURES, SCART_MSG, "SCART_SET_SLOW_SWITCHING_MODE output mode Success");
                    }

                
   #ifdef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL               
                    if (i == TV_SCART) 
                    {
                        tempmode = ScartDevice[i].mode;
                    }
   #endif
                    ScartDevice[i].mode=scart_routing_mode;                     
                    ScartDevice[i].SlowSwitchMode = scart_mode;
                    
                    VideoFormat = ScartDevice[i].VideoFormat;
                    if((retval = SHIM_SetScartVideoFormat(i, VideoFormat)) != OK)
                    {
                        SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_SetScartVideoFormat failed for scart=%d",i);
                        break;
                    }
                    Pin8Level = ScartDevice[i].Pin8Level;
                    if((retval = SHIM_SetScartPin8(i, Pin8Level))!=OK)
                    {
                        SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_SetScartPin8 failed for scart=%d",i);
                        break;
                    }
                    
#ifdef SHIM_CONFIG_SCART_ANALOG_VOLUME_CONTROL                                        
                            
                    SCRT_DBG(ALL_FEATURES,SCART_MSG," index:%u, tempmode:%u ", i, tempmode);

                    if (i == TV_SCART && tempmode == AV_LOOPTHROUGH_MODE)
                    {

                        SCRT_DBG(ALL_FEATURES,SCART_MSG," Scart Loop through Mode");
                     
                        rval = SCART_IOCTL(ScartDevice[TV_SCART].fd,SCART_AUDIO_SET_ATTENUATION,&scart_attenuation);/*sharan:Restoring the previous attenuation level after loop through*/
                        if(rval == -1)
                        {
                            SCRT_DBG(ALL_FEATURES, SCART_ERR," SCART_AUDIO_SET_ATTENUATION Failed error=%d, error message: %s",errno, strerror(errno));
                            retval = NOT_OK;
                        }
                        else
                        {
                            SCRT_DBG(ALL_FEATURES, SCART_MSG," SCART_AUDIO_SET_ATTENUATION success thus restoring the original audio attenuation of %d,  after loop through ",scart_attenuation);
                   
                        }
                        if(ScartDevice[i].mute_status)
                        {
                            SCRT_DBG(ALL_FEATURES, SCART_MSG,"Restoring the mute status of TV scart");
                            retval = SHIMScart_AudioMuteControl(i,1);
                            SCRT_DBG(ALL_FEATURES, SCART_ERR,"Restoring the mute status of TV scart failed with retval=%d ",retval);                       
                        }
                    }
                    else
                    {
                        if(ScartDevice[i].mute_status)/*sharan:This condition will be true if the  mute status is retained after reboot */
                        {
                            SCRT_DBG(ALL_FEATURES, SCART_MSG,"Restoring the mute status of scart[%d] after reboot",i);
                            retval = SHIMScart_AudioMuteControl(i,1);
                            SCRT_DBG(ALL_FEATURES, SCART_ERR,"Restoring the mute status of scart[%d] failed with retval=%d ",retval);                        
                        }
                         
                    }
#endif                     

                }
            }
        }
#ifdef RF_SUPPORTED
        if((rf_routing_mode ==AV_LOOPTHROUGH_MODE) || 
           (rf_routing_mode== AV_BOTH_MODES))
        {
            /* TODO */
        }
        else
        {
            /* TODO */
        }
#endif /* RF_SUPPORTED */

        OSSemPost(scart_sem);
    }
#else
    retval = FEATURE_NOT_SUPPORTED;

#endif /* SHIM_CONFIG_NUM_SCART_DEVICES */
    SCRT_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "Exit retval = %d", retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   HDISetScartPin8()                                       */
/*  DESCRIPTION :   This function enables to set the state of pin8  of the  */
/*                  VCR and TV scart connectors                             */
/*  INPUTS      :   vcr_pin8_level : Indicates required state of pin8 of the*/
/*                                      VCR SCART connector                 */
/*                  tv_pin8_level : Indicates required state of pin8 of the */
/*                                  TV SCART connector                      */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                    */
/****************************************************************************/
HDI_STATUS HDISetScartPin8 (SCART_PIN8_LEVELS vcr_pin8_level,
                            SCART_PIN8_LEVELS tv_pin8_level)
{

    HDI_STATUS          retval = OK;
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
    UBYTE               os_err;
    int                 i;
    SCART_PIN8_LEVELS   pin8Level;

    SCRT_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "Enter vcr_pin8_level = %d, tv_pin8_level = %d",
                vcr_pin8_level,
                tv_pin8_level);

    if((vcr_pin8_level != PIN_8_INACTIVE )   &&
       (vcr_pin8_level != ASPECT_RATIO_4_3 ) && 
       (vcr_pin8_level != ASPECT_RATIO_16_9 )){
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "parameter error for  vcr_pin8_level ");
        return PARAMETER_ERROR;
    }
    if((tv_pin8_level != PIN_8_INACTIVE )    &&
       (tv_pin8_level != ASPECT_RATIO_4_3)   && 
       (tv_pin8_level != ASPECT_RATIO_16_9)){
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "parameter error for tv_pin8_level");
        return PARAMETER_ERROR;
    }
    
    OSSemPend(scart_sem,0, &os_err);
    if(os_err != OS_NO_ERR){
        SCRT_DBG(ALL_FEATURES, SCART_MSG, "unable to pend semaphore %d",os_err);
        retval = NOT_OK;
    }else{
        /* Here we have to make decision which is tv scart and which is vcr scart */
        for(i=0; i<SHIM_CONFIG_NUM_SCART_DEVICES;++i){
            if(i==TV_SCART){
                pin8Level = tv_pin8_level;
            }else{
                pin8Level = vcr_pin8_level;
            }
            if(ScartDevice[i].mode == AV_SOURCE_MODE){
                if((retval=SHIM_SetScartPin8(i,pin8Level))==NOT_OK){
                    SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_SetScartPin8 failed for scart = %d", i);
                    break;
                }else{
                    ScartDevice[i].Pin8Level = pin8Level;
                }
            }else{
                /* store it for later use */
                ScartDevice[i].Pin8Level = pin8Level;
            }
        }        
        OSSemPost(scart_sem);
    }
    
#else
        retval = FEATURE_NOT_SUPPORTED;

#endif /* SHIM_CONFIG_NUM_SCART_DEVICES */

    SCRT_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "Exit val = %d",retval);
    return retval;
}

/****************************************************************************/
/*  FUNCTION    :   HDISetScartVideoFormat()                                */
/*  DESCRIPTION :   This function enables to set the video format used by   */
/*                   TV and SCART connectors                                */
/*  INPUTS      :   vcr_video_format : Indicates required video output      */
/*                                      format for the VCR SCART connector  */
/*                  tv_video_format :   Indicates required video output     */
/*                                      format for the TV SCART connector   */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*                  PARAMETER_ERROR                                         */
/*                  HARDWARE_RESTRICTION                                    */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                    */
/****************************************************************************/
HDI_STATUS HDISetScartVideoFormat (SCART_VIDEO_FORMATS vcr_video_format,
                                   SCART_VIDEO_FORMATS tv_video_format)
{
        HDI_STATUS          retval = OK;
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
   UBYTE               os_err;
    int                 i;
    SCART_VIDEO_FORMATS videoFormat;

    SCRT_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_ENTRY, "vcr_video_format = %d, tv_video_format = %d",
        vcr_video_format,tv_video_format);

  if((vcr_video_format != V_COMPOSITE_AND_RGB) && 
       (vcr_video_format != V_COMPOSITE_ONLY)    &&
       (vcr_video_format != V_COMPOSITE_AND_Y_C) &&
       (vcr_video_format != V_Y_C)){
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "parameter error for  vcr_video_format");
        return PARAMETER_ERROR;
    }
    if((tv_video_format != V_COMPOSITE_AND_RGB) &&
       (tv_video_format != V_COMPOSITE_ONLY)    && 
       (tv_video_format != V_COMPOSITE_AND_Y_C) &&
       (tv_video_format != V_Y_C)){
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "parameter error for tv_video_format");
        return PARAMETER_ERROR;
    }
    
    OSSemPend(scart_sem, 0, &os_err);
    if(os_err != OS_NO_ERR){
        SCRT_DBG(ALL_FEATURES, SCART_MSG, "unable to pend semaphore %d", os_err);
        retval = NOT_OK;
    }
    else
    {
        if ((SHIM_CONFIG_DENC_CONFIG_MODE != DENC_SD_RGB_YC_CVBS) && (SHIM_CONFIG_DENC_CONFIG_MODE != DENC_SD_RGB_CVBS))
        {
            if (tv_video_format == V_COMPOSITE_AND_RGB)
            {
                retval = setupSuperDencConfig (DENC_SD_RGB_YC_CVBS);   /* To be revisited to handle the case where YC is not present */
                if(retval !=OK)
                {
                     SCRT_DBG(ALL_FEATURES, SCART_ERR, "Failed to Set the Denc Configuration");
                }                           
            }
            else
            {
                retval = setupSuperDencConfig (SHIM_CONFIG_DENC_CONFIG_MODE);
                if(retval !=OK)
                {
                     SCRT_DBG(ALL_FEATURES, SCART_ERR, "Failed to Set the Denc Configuration");
                }                                               
            }                   
        }
        /* Here we have to make decision which is tv scart and which is vcr scart */
        for(i = 0; i < SHIM_CONFIG_NUM_SCART_DEVICES; ++i){
            if(i==TV_SCART){
                videoFormat = tv_video_format;
            }else{
                videoFormat = vcr_video_format;
            }

            if(ScartDevice[i].mode == AV_SOURCE_MODE){
                if((retval = SHIM_SetScartVideoFormat(i,videoFormat))!=OK){
                    SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_SetScartVideoFormat failed for scart = %d",i);
                    break;
                }else{
                    ScartDevice[i].VideoFormat = videoFormat;
                }
            }else{
                /* store it for later use */
                ScartDevice[i].VideoFormat = videoFormat;
            }
        }
        OSSemPost(scart_sem);
    }

#else
        retval = FEATURE_NOT_SUPPORTED;

#endif /* SHIM_CONFIG_NUM_SCART_DEVICES */

    SCRT_DBG(ALL_FEATURES, SHIM_LOG_INTERFACE_EXIT, "Exit val = %d", retval);
    return retval;
}


/****************************************************************************/
/*  FUNCTION    :   SCARTInit()                                             */
/*  DESCRIPTION :   This function intialises SCART device                   */
/*  INPUTS      :   None                                                    */
/*  VALID RANGE :   None                                                    */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   HDIInit()                                               */
/****************************************************************************/
HDI_STATUS SCARTInit()
{
    HDI_STATUS  rval = OK;
#ifdef SHIM_CONFIG_NUM_SCART_DEVICES
     int         scart_no;

    SCRT_DBG(ALL_FEATURES, SCART_NTRY, "\n");
    
    if((scart_sem = OSSemCreate(1)) == NULL){
        SCRT_DBG(ALL_FEATURES, SCART_ERR, "SCARTInit sem4 creation failed ");
        rval = NOT_OK;
    }

    for(scart_no = 0;scart_no < SHIM_CONFIG_NUM_SCART_DEVICES; scart_no++){

#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
    	   if( FALSE == IsBoxWakupFromPstandbySuspend )
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
    	   {
        SHIM_InitScartDataStructure(scart_no);
        }

        if((rval = SHIM_OpenScartDevice(scart_no))!=OK){
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_OpenScartDevice failed ");
            break;
        }
        
#ifdef SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT
        if(FALSE == IsBoxWakupFromPstandbySuspend )
#endif /* SHIM_PASSIVE_STANDBY_SUSPEND_SUPPORT */
        {
        if((rval = SHIM_GetScartCapablity(scart_no))!=OK){
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_GetScartCapablity failed ");
            break;
	        }
        }
        if((rval = SHIM_SetScartVideoFormat(scart_no,ScartDevice[scart_no].VideoFormat))!=OK){
            SCRT_DBG(ALL_FEATURES, SCART_ERR, "SHIM_SetScartVideoFormat failed ");
            break;
        }
    }
    
#else
        rval = FEATURE_NOT_SUPPORTED;

#endif /* SHIM_CONFIG_NUM_SCART_DEVICES */


    SCRT_DBG(ALL_FEATURES, SCART_XIT, "returning %d", rval);
    return rval;
}

/****************************************************************************/
/*  FUNCTION    :   HDISetIRReceiverPower()                                 */
/*  DESCRIPTION :   This function enables CORE to control the dc power      */
/*                  to the IR Receiver                                      */
/*  INPUTS      :   state : indicates whether to enable or disable DC power */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                    */
/****************************************************************************/
HDI_STATUS HDISetIRReceiverPower (BOOLEAN state)
{
    return(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************/
/*  FUNCTION    :   HDISelectAnalogueOutput()                               */
/*  DESCRIPTION :   This function enables CORE to control the dc power      */
/*                  to the IR Receiver                                      */
/*  INPUTS      :   state : indicates whether to enable or disable DC power */
/*  OUTPUTS     :   None                                                    */
/*  RETURNS     :   HDI_STATUS                                              */
/*                  OK - Success.                                           */
/*                  NOT_OK                                                  */
/*                  FEATURE_NOT_SUPPORTED                                   */
/*                  PARAMETER_ERROR                                         */
/*  NOTES       :   None.                                                   */
/*  Called By   :   Core                                                    */
/****************************************************************************/
HDI_STATUS HDISelectAnalogueOutput(BOOLEAN enabled)
{
    return(FEATURE_NOT_SUPPORTED);
}


